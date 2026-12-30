#!/usr/bin/env python3
"""Fails when a C++ file of the application grows too long (#1084).

A ratchet instead of a hard limit: a file under src/ has at most 1,000 lines.
The files that were longer when the check was introduced are listed in
.github/source-file-sizes.json with their size and may only shrink:

- "limits" maps such a file to its recorded number of lines. A file that grew
  beyond it fails. So does one that shrank, until its entry is lowered, or
  removed at 1,000 lines or fewer; otherwise it could grow back.
- "exceptions" maps a file that may be longer and may grow to the reason why.

--update lowers and removes the entries of files that shrank or are gone. It
never raises or adds one: that is a decision, made by hand and reviewed.

Lines are counted as `wc -l` does, plus a last line without a line feed.
Comments and blank lines count. Tests are not checked.
"""

from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path

SOURCES = "src"
SUFFIXES = {".c", ".cc", ".cpp", ".cxx", ".h", ".hh", ".hpp", ".hxx", ".mm"}
SIZES = ".github/source-file-sizes.json"
SCRIPT = ".github/scripts/check-source-file-size.py"
LIMIT = 1000


def line_count(content: bytes) -> int:
    """The number of lines, a last one without a line feed included."""
    return content.count(b"\n") + (1 if content and not content.endswith(b"\n") else 0)


def source_sizes(root: Path) -> dict[str, int]:
    """The number of lines of every C++ file under root's src/."""
    return {path.relative_to(root).as_posix(): line_count(path.read_bytes())
            for path in sorted((root / SOURCES).rglob("*"))
            if path.suffix in SUFFIXES and path.is_file()}


def read_lists(root: Path) -> tuple[dict[str, int], dict[str, str]]:
    """The recorded limits and exceptions. Raises ValueError if an entry is malformed."""
    lists = json.loads((root / SIZES).read_text(encoding="utf-8"))
    if not isinstance(lists, dict) or set(lists) != {"limits", "exceptions"} \
            or not all(isinstance(entries, dict) for entries in lists.values()):
        raise ValueError('it must hold the two objects "limits" and "exceptions"')
    limits, exceptions = lists["limits"], lists["exceptions"]
    for name, lines in limits.items():
        if type(lines) is not int or lines <= LIMIT:
            raise ValueError(f"the limit of {name} must be a whole number above {LIMIT}")
    for name, reason in exceptions.items():
        if not isinstance(reason, str) or not reason.strip():
            raise ValueError(f"the exception for {name} needs a reason")
    if both := sorted(limits.keys() & exceptions.keys()):
        raise ValueError(f"{both[0]} is both a limit and an exception")
    return limits, exceptions


def problems(sizes: dict[str, int], limits: dict[str, int], exceptions: dict[str, str]) -> list[str]:
    """What is wrong with the sizes, as GitHub annotations naming the file."""
    found = []

    def report(file: str, message: str) -> None:
        found.append(f"::error file={file}::{message}")

    for name, lines in sizes.items():
        limit = limits.get(name, LIMIT)
        if name not in exceptions and lines > limit:
            report(name, f"{name} has {lines} lines, its limit is {limit}. Split it by responsibility: move "
                         "something it does into a file of its own (CONTRIBUTING.md, File size)")

    for name, limit in limits.items():
        lines = sizes.get(name)
        if lines is None:
            report(SIZES, f"{name} does not exist any more. Remove its entry from {SIZES}: {SCRIPT} --update")
        elif lines <= LIMIT:
            report(SIZES, f"{name} shrank to {lines} lines, within the limit of {LIMIT} for every file. "
                          f"Remove its entry from {SIZES}: {SCRIPT} --update")
        elif lines < limit:
            report(SIZES, f"{name} shrank to {lines} lines, its recorded size is {limit}. "
                          f"Lower it in {SIZES}: {SCRIPT} --update")

    for name in exceptions:
        lines = sizes.get(name)
        if lines is None or lines <= LIMIT:
            state = "does not exist any more" if lines is None else f"has only {lines} lines"
            report(SIZES, f"{name} {state} and needs no exception. "
                          f"Remove its entry from {SIZES}: {SCRIPT} --update")
    return found


def lowered(sizes: dict[str, int], limits: dict[str, int],
            exceptions: dict[str, str]) -> tuple[dict[str, int], dict[str, str]]:
    """The lists with every entry lowered to its file's size, and without the
    entries no longer needed. No entry is raised or added."""
    return ({name: min(limit, sizes[name]) for name, limit in limits.items() if sizes.get(name, 0) > LIMIT},
            {name: reason for name, reason in exceptions.items() if sizes.get(name, 0) > LIMIT})


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--root", type=Path, default=Path("."), help="the repository root")
    parser.add_argument("--update", action="store_true",
                        help="lower or remove the entries of files that shrank, then check")
    args = parser.parse_args(argv)

    sizes = source_sizes(args.root)
    if not sizes:
        print(f"::error::no C++ file found under {args.root / SOURCES}; run this from the repository root")
        return 1
    try:
        limits, exceptions = read_lists(args.root)
    except (OSError, ValueError) as error:
        print(f"::error file={SIZES}::cannot read {SIZES}: {error}")
        return 1

    if args.update:
        limits, exceptions = lowered(sizes, limits, exceptions)
        text = json.dumps({"limits": limits, "exceptions": exceptions}, indent=2, ensure_ascii=False)
        (args.root / SIZES).write_text(text + "\n", encoding="utf-8")

    found = problems(sizes, limits, exceptions)
    for problem in found:
        print(problem)
    if found:
        return 1
    print(f"No C++ file under {SOURCES}/ is longer than its limit "
          f"({len(sizes)} files, {len(limits)} above {LIMIT} lines, {len(exceptions)} exceptions).")
    return 0


if __name__ == "__main__":
    sys.exit(main())
