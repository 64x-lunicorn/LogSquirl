"""Tests for check-source-file-size.py (#1084), whose docstring holds the rule.
No build, no Qt."""

from __future__ import annotations

import importlib.util
import json
import sys
from pathlib import Path

import pytest

_SPEC = importlib.util.spec_from_file_location(
    "check_source_file_size", Path(__file__).with_name("check-source-file-size.py"))
fs = importlib.util.module_from_spec(_SPEC)
sys.modules["check_source_file_size"] = fs
_SPEC.loader.exec_module(fs)

BIG = "src/ui/src/big.cpp"


def tree(root: Path, files: dict[str, int], limits: dict | None = None, exceptions: dict | None = None) -> Path:
    """A repository with files of the given numbers of lines, and the lists."""
    for name, lines in files.items():
        path = root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text("x\n" * lines, encoding="utf-8")
    write_lists(root, {"limits": limits or {}, "exceptions": exceptions or {}})
    return root


def write_lists(root: Path, lists: object) -> None:
    path = root / fs.SIZES
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(lists), encoding="utf-8")


def read_lists(root: Path) -> dict:
    return json.loads((root / fs.SIZES).read_text(encoding="utf-8"))


def check(root: Path, *arguments: str) -> int:
    return fs.main(["--root", str(root), *arguments])


# -- counting ------------------------------------------------------------------

@pytest.mark.parametrize("content, lines", [
    (b"", 0), (b"a\n", 1), (b"a\nb", 2), (b"a\r\nb\r\n", 2), (b"\n\n", 2), (b"\xff\n", 1)])
def test_lines_are_counted_with_a_last_one_that_has_no_line_feed(content, lines):
    assert fs.line_count(content) == lines


# -- files that are not listed ----------------------------------------------------

@pytest.mark.parametrize("name", ["src/ui/src/a.cpp", "src/ui/include/a.h", "src/a.hpp", "src/app/a.mm"])
def test_an_unlisted_file_may_have_1000_lines_and_no_more(tmp_path, name):
    assert check(tree(tmp_path, {name: 1000})) == 0
    assert check(tree(tmp_path, {name: 1001})) == 1


def test_the_failure_names_the_file_its_size_its_limit_and_the_way_out(tmp_path, capsys):
    assert check(tree(tmp_path, {BIG: 1001})) == 1
    out = capsys.readouterr().out
    assert out.startswith(f"::error file={BIG}::{BIG} has 1001 lines, its limit is 1000. ")
    assert "Split it by responsibility" in out


def test_tests_and_files_that_are_not_cpp_are_not_checked(tmp_path):
    assert check(tree(tmp_path, {"src/a.cpp": 1, "tests/ui/a_test.cpp": 5000, "src/app/i18n/de.ts": 5000})) == 0


# -- listed files -------------------------------------------------------------------

def test_a_listed_file_passes_at_its_recorded_size_and_fails_beyond_it(tmp_path, capsys):
    assert check(tree(tmp_path, {BIG: 2000}, limits={BIG: 2000})) == 0
    capsys.readouterr()
    assert check(tree(tmp_path, {BIG: 2001}, limits={BIG: 2000})) == 1
    assert f"{BIG} has 2001 lines, its limit is 2000. " in capsys.readouterr().out


def test_a_listed_file_that_shrank_asks_for_its_size_to_be_lowered(tmp_path, capsys):
    assert check(tree(tmp_path, {BIG: 1500}, limits={BIG: 2000})) == 1
    out = capsys.readouterr().out
    assert f"{BIG} shrank to 1500 lines, its recorded size is 2000. Lower it" in out
    assert out.count("::error") == 1


def test_a_listed_file_within_the_limit_for_every_file_asks_for_its_entry_to_be_removed(tmp_path, capsys):
    assert check(tree(tmp_path, {BIG: 1000}, limits={BIG: 2000})) == 1
    out = capsys.readouterr().out
    assert f"{BIG} shrank to 1000 lines" in out and "Remove its entry" in out


def test_an_entry_whose_file_is_gone_asks_to_be_removed(tmp_path, capsys):
    root = tree(tmp_path, {"src/a.cpp": 1}, limits={BIG: 2000}, exceptions={"src/b.h": "Because."})
    assert check(root) == 1
    out = capsys.readouterr().out
    assert f"{BIG} does not exist any more" in out
    assert "src/b.h does not exist any more" in out


# -- exceptions ---------------------------------------------------------------------

def test_a_file_with_an_exception_may_be_long_and_grow(tmp_path):
    assert check(tree(tmp_path, {BIG: 1001}, exceptions={BIG: "A table."})) == 0
    assert check(tree(tmp_path, {BIG: 9000}, exceptions={BIG: "A table."})) == 0


def test_an_exception_no_longer_needed_asks_to_be_removed(tmp_path, capsys):
    assert check(tree(tmp_path, {BIG: 1000}, exceptions={BIG: "A table."})) == 1
    assert f"{BIG} has only 1000 lines and needs no exception" in capsys.readouterr().out


# -- malformed lists ------------------------------------------------------------------

@pytest.mark.parametrize("lists, message", [
    ({"limits": {}, "exceptions": {BIG: " "}}, "needs a reason"),
    ({"limits": {BIG: "2000"}, "exceptions": {}}, "must be a whole number above 1000"),
    ({"limits": {BIG: 900}, "exceptions": {}}, "must be a whole number above 1000"),
    ({"limits": {BIG: 2000}, "exceptions": {BIG: "A table."}}, "both a limit and an exception"),
    ({"limits": {}}, "two objects"),
    ([], "two objects")])
def test_a_malformed_list_fails(tmp_path, capsys, lists, message):
    root = tree(tmp_path, {BIG: 2000})
    write_lists(root, lists)
    assert check(root) == 1
    assert message in capsys.readouterr().out


def test_a_wrong_root_fails_instead_of_checking_nothing(tmp_path, capsys):
    assert check(tmp_path) == 1
    assert "run this from the repository root" in capsys.readouterr().out


# -- --update -----------------------------------------------------------------------

def test_update_lowers_and_removes_entries_and_the_check_then_passes(tmp_path):
    root = tree(tmp_path, {BIG: 1500, "src/small.cpp": 1000, "src/table.cpp": 1200, "src/short.h": 10},
                limits={BIG: 2000, "src/small.cpp": 1100, "src/gone.cpp": 1300},
                exceptions={"src/table.cpp": "A table.", "src/short.h": "Was long."})
    assert check(root, "--update") == 0
    assert read_lists(root) == {"limits": {BIG: 1500}, "exceptions": {"src/table.cpp": "A table."}}
    assert check(root) == 0


def test_update_neither_raises_nor_adds_an_entry(tmp_path):
    root = tree(tmp_path, {BIG: 2001, "src/new.cpp": 1001}, limits={BIG: 2000})
    assert check(root, "--update") == 1
    assert read_lists(root) == {"limits": {BIG: 2000}, "exceptions": {}}
