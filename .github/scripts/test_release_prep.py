"""Tests for release-prep.py (#312, #314, #1083): whether a pull request brings its
CHANGELOG entry, and whether a release preparation is complete. No network."""

from __future__ import annotations

import importlib.util
import json
import sys
from pathlib import Path

import pytest

_SPEC = importlib.util.spec_from_file_location(
    "release_prep", Path(__file__).with_name("release-prep.py"))
rp = importlib.util.module_from_spec(_SPEC)
sys.modules["release_prep"] = rp
_SPEC.loader.exec_module(rp)

RELEASED = """\
# v26.10.0-beta1 (2026-09-17)

## Changes

- **System theme**: Follows the operating system.
"""

WITH_ENTRY = """\
# Unreleased

## Bug fixes

- **Zoom**: Keeps the font.

---

""" + RELEASED


# ── CHANGELOG entry of a pull request ─────────────────────────────────────

def test_a_pull_request_that_adds_an_unreleased_entry_passes():
    assert rp.changelog_entry_problem(base=RELEASED, head=WITH_ENTRY, labels=[], author="someone") is None


def test_a_pull_request_that_adds_to_an_existing_unreleased_section_passes():
    more = WITH_ENTRY.replace("- **Zoom**: Keeps the font.", "- **Zoom**: Keeps the font.\n- **Marks**: Stay.")
    assert rp.changelog_entry_problem(base=WITH_ENTRY, head=more, labels=[], author="someone") is None


def test_a_pull_request_without_an_entry_is_told_both_ways_to_pass():
    problem = rp.changelog_entry_problem(base=WITH_ENTRY, head=WITH_ENTRY, labels=["ui"], author="someone")
    assert problem == ("CHANGELOG.md: add an entry under '# Unreleased' for this change, "
                       "or add the 'no-changelog' label if it needs none.")


def test_a_change_to_a_released_section_is_not_an_entry():
    edited = RELEASED.replace("Follows", "Now follows")
    assert rp.changelog_entry_problem(base=RELEASED, head=edited, labels=[], author="someone") is not None


def test_the_no_changelog_label_passes():
    assert rp.changelog_entry_problem(base=RELEASED, head=RELEASED, labels=["no-changelog"], author="someone") is None


@pytest.mark.parametrize("bot", ["dependabot[bot]", "renovate[bot]"])
def test_dependency_bots_pass_without_an_entry(bot):
    assert rp.changelog_entry_problem(base=RELEASED, head=RELEASED, labels=[], author=bot) is None


def test_the_update_feed_pull_request_of_a_release_passes_without_an_entry():
    assert rp.changelog_entry_problem(base=RELEASED, head=RELEASED, labels=[], author="someone",
                                      branch="feed/v26.10.0-beta1") is None


def test_merging_master_into_dev_passes_without_an_entry():
    assert rp.changelog_entry_problem(base=RELEASED, head=RELEASED, labels=[], author="someone",
                                      branch="sync/master") is None


@pytest.mark.parametrize("branch", ["feature/feed", "dev", "master", "synchronize", ""])
def test_another_branch_still_needs_an_entry(branch):
    assert rp.changelog_entry_problem(base=RELEASED, head=RELEASED, labels=[], author="someone",
                                      branch=branch) is not None


def test_a_release_preparation_that_turns_unreleased_into_the_release_passes():
    prepared = WITH_ENTRY.replace("# Unreleased", "# v26.10.0-beta2 (2026-10-01)")
    assert rp.changelog_entry_problem(base=WITH_ENTRY, head=prepared, labels=[], author="someone") is None


def test_a_new_top_heading_that_is_not_a_release_is_not_an_entry():
    stray = "# Notes\n\nSomething.\n\n---\n\n" + RELEASED
    assert rp.changelog_entry_problem(base=RELEASED, head=stray, labels=[], author="someone") is not None


# ── between a release preparation and the release (#338) ─────────────────
#
# The top section is then the prepared release and there is no Unreleased
# section. A pull request starts a new one above it; the two checks have to
# agree that this is right, so each is covered for that state.

def test_a_pull_request_after_a_release_preparation_starts_a_new_unreleased_section():
    assert rp.changelog_entry_problem(base=RELEASED, head=WITH_ENTRY, labels=[],
                                      author="someone") is None


def test_a_pull_request_after_a_release_preparation_is_told_to_start_one():
    problem = rp.changelog_entry_problem(base=RELEASED, head=RELEASED, labels=[], author="someone")
    assert problem == ("CHANGELOG.md: the top section is the prepared release "
                       "'# v26.10.0-beta1 (2026-09-17)', so this change goes under a new "
                       "'# Unreleased' section above it, or add the 'no-changelog' label "
                       "if it needs none.")


def test_the_command_line_reads_both_changelogs(tmp_path, capsys):
    base, head = tmp_path / "base.md", tmp_path / "head.md"
    base.write_text(WITH_ENTRY, encoding="utf-8")
    head.write_text(WITH_ENTRY, encoding="utf-8")
    args = ["changelog-entry", "--base", str(base), "--head", str(head), "--author", "someone"]
    assert rp.main([*args, "--labels", '["ui"]']) == 1
    assert capsys.readouterr().out.startswith("::error::CHANGELOG.md: add an entry")
    assert rp.main([*args, "--labels", '["no-changelog"]']) == 0


# ── consistency of a release preparation ──────────────────────────────────

def cmake(version):
    return f"project(\n  logsquirl\n  VERSION {version}\n  LANGUAGES C CXX ASM\n)\n"


def news(tmp_path, **pages):
    directory = tmp_path / "news"
    directory.mkdir()
    for name, version in pages.items():
        (directory / f"{name}.md").write_text(
            f"---\ntitle: T\nrelease:\n  version: {version}\n  date: 2026-09-17\n  channel: beta\n---\n",
            encoding="utf-8")
    (directory / "index.mdx").write_text("---\ntitle: Releases\n---\n", encoding="utf-8")
    return directory


FEED = {"changelog": [{"version": "26.07.0", "description": "Fixes"},
                      {"version": "26.10.0-beta1", "description": "Crash fixes"}]}


def test_a_complete_beta_preparation_passes(tmp_path):
    assert rp.release_preparation_problems(
        base_cmake=cmake("26.07.0"), head_cmake=cmake("26.10.0"), changelog=RELEASED, feed=FEED,
        news_dir=news(tmp_path, **{"release-26-10": "26.10.0-beta1"})) == []


def test_a_pull_request_that_keeps_the_version_is_not_a_release_preparation(tmp_path):
    assert rp.release_preparation_problems(
        base_cmake=cmake("26.10.0"), head_cmake=cmake("26.10.0"), changelog=WITH_ENTRY, feed={},
        news_dir=news(tmp_path)) == []


def test_a_new_unreleased_section_above_a_release_is_no_release_preparation(tmp_path):
    # The other half of the pair above (#338): the same CHANGELOG, seen by the
    # release-preparation check. It says nothing, because the pull request does
    # not change the project version -- so no `no-changelog` label is needed.
    assert rp.release_preparation_problems(
        base_cmake=cmake("26.10.0"), head_cmake=cmake("26.10.0"), changelog=WITH_ENTRY, feed={},
        news_dir=news(tmp_path)) == []


def test_a_pull_request_that_lowers_the_version_takes_a_preparation_back(tmp_path):
    # The version goes back because the release it named was never published.
    # There is no release to find named anywhere, and the CHANGELOG section
    # that named it is gone on purpose, so the check says nothing (#338).
    assert rp.release_preparation_problems(
        base_cmake=cmake("26.10.0"), head_cmake=cmake("26.07.0"), changelog=WITH_ENTRY, feed={},
        news_dir=news(tmp_path)) == []


def test_a_preparation_is_still_checked_when_the_version_rises(tmp_path):
    # The guard above must not excuse a real preparation: 26.10.0 over 26.07.0
    # is one, and an Unreleased section at the top is incomplete.
    assert rp.release_preparation_problems(
        base_cmake=cmake("26.07.0"), head_cmake=cmake("26.10.0"), changelog=WITH_ENTRY, feed={},
        news_dir=news(tmp_path)) != []


def test_every_missing_piece_is_named_with_the_expected_release(tmp_path):
    assert rp.release_preparation_problems(
        base_cmake=cmake("26.10.0"), head_cmake=cmake("26.11.0"), changelog=WITH_ENTRY, feed=FEED,
        news_dir=news(tmp_path, **{"release-26-10": "26.10.0-beta1"})) == [
        "CHANGELOG.md: the version is now 26.11.0, but the top section is '# Unreleased'; "
        "turn it into '# v26.11.0 (YYYY-MM-DD)' or a pre-release such as '# v26.11.0-beta1 (YYYY-MM-DD)'",
        "latest.json: no changelog entry for 26.11.0 or a pre-release of it",
        "website: no release page with 'version: 26.11.0' or a pre-release of it",
    ]


def test_the_release_named_by_the_changelog_is_the_one_expected_elsewhere(tmp_path):
    prepared = RELEASED.replace("v26.10.0-beta1", "v26.10.0-beta2")
    assert rp.release_preparation_problems(
        base_cmake=cmake("26.07.0"), head_cmake=cmake("26.10.0"), changelog=prepared, feed=FEED,
        news_dir=news(tmp_path, **{"release-26-10": "26.10.0-beta1"})) == [
        "latest.json: no changelog entry for 26.10.0-beta2",
        "website: no release page with 'version: 26.10.0-beta2'",
    ]


def test_the_preparation_of_this_repository_passes():
    root = Path(__file__).parents[2]
    head_cmake = (root / "CMakeLists.txt").read_text(encoding="utf-8")
    changelog = (root / "CHANGELOG.md").read_text(encoding="utf-8")
    # The entries of pull requests after the last preparation sit above it
    # under Unreleased; the preparation itself is the release section below.
    if changelog.startswith(rp.UNRELEASED + "\n"):
        changelog = changelog[changelog.index("\n# v"):].lstrip("\n")
    assert rp.release_preparation_problems(
        base_cmake=cmake("26.07.0"), head_cmake=head_cmake,
        changelog=changelog,
        feed=json.loads((root / "latest.json").read_text(encoding="utf-8")),
        news_dir=root / "website/src/content/docs/news") == []


# ── supported version in the security policy (#1083) ──────────────────────

def policy(line, below=None):
    return ("# Security Policy\n\n## Supported Versions\n\n"
            "| Version | Supported          |\n| ------- | ------------------ |\n"
            f"| {line}   | :white_check_mark: |\n| < {below or line} | :x:                |\n")


BETA = "# v26.12.0-beta3 (2026-11-13)\n\n- Beta.\n"
STABLE = "# v26.12.0 (2026-12-01)\n\n- Stable.\n\n---\n\n" + BETA


def policy_problems(*, base="26.12.0", head="26.12.0", base_changelog=BETA, changelog=STABLE, security):
    return rp.security_policy_problems(
        base_cmake=cmake(base), head_cmake=cmake(head), base_changelog=base_changelog,
        changelog=changelog, security=security)


def test_a_stable_release_after_its_betas_needs_its_line_in_the_security_policy():
    # The betas already set the project version, so only the CHANGELOG says
    # that this pull request prepares a release.
    assert policy_problems(security=policy("26.10")) == [
        "SECURITY.md: the supported version is 26.10, but this pull request prepares the stable "
        "release 26.12.0; under 'Supported Versions', mark only 26.12 as supported and < 26.12 as not"]


def test_a_stable_release_that_raises_the_version_needs_its_line_too():
    assert policy_problems(base="26.10.0", security=policy("26.10")) != []


def test_a_stable_release_whose_line_the_security_policy_names_passes():
    assert policy_problems(security=policy("26.12")) == []


def test_a_patch_release_keeps_the_supported_line():
    patch = "# v26.12.1 (2026-12-03)\n\n- Fix.\n\n---\n\n" + STABLE
    assert policy_problems(head="26.12.1", base_changelog=STABLE, changelog=patch,
                           security=policy("26.12")) == []


def test_a_beta_leaves_the_last_stable_release_supported():
    assert policy_problems(base="26.10.0", base_changelog="", changelog=BETA,
                           security=policy("26.10")) == []


def test_a_pull_request_after_a_stable_release_does_not_check_the_policy():
    assert policy_problems(base_changelog=STABLE, security=policy("26.10")) == []
    assert policy_problems(base_changelog=STABLE, changelog="# Unreleased\n\n- New.\n\n---\n\n" + STABLE,
                           security=policy("26.10")) == []


def test_taking_a_preparation_back_does_not_check_the_policy():
    older = "# v26.10.0 (2026-10-01)\n\n- Older, reworded.\n"
    assert policy_problems(head="26.10.0", base_changelog=STABLE, changelog=older,
                           security=policy("26.12")) == []


@pytest.mark.parametrize("security", [
    "# Security Policy\n",
    policy("26.12", below="26.10"),
    policy("26.12") + "| 26.10 | :white_check_mark: |\n",
    policy("26.12").replace(":white_check_mark:", ":x:"),
])
def test_a_table_that_does_not_say_the_line_alone_is_supported_fails(security):
    assert len(policy_problems(security=security)) == 1


def test_the_command_line_checks_the_security_policy(tmp_path, capsys):
    files = {"base.txt": cmake("26.12.0"), "head.txt": cmake("26.12.0"), "base.md": BETA,
             "head.md": STABLE, "feed.json": "{}", "SECURITY.md": policy("26.10")}
    for name, text in files.items():
        (tmp_path / name).write_text(text, encoding="utf-8")
    args = ["release-preparation", "--base-cmakelists", str(tmp_path / "base.txt"),
            "--cmakelists", str(tmp_path / "head.txt"), "--base-changelog", str(tmp_path / "base.md"),
            "--changelog", str(tmp_path / "head.md"), "--feed", str(tmp_path / "feed.json"),
            "--news-dir", str(tmp_path), "--security-policy", str(tmp_path / "SECURITY.md")]
    assert rp.main(args) == 1
    assert capsys.readouterr().out.startswith("::error::SECURITY.md: the supported version is 26.10")
    (tmp_path / "SECURITY.md").write_text(policy("26.12"), encoding="utf-8")
    assert rp.main(args) == 0


def test_the_security_policy_of_this_repository_names_its_latest_stable_release():
    root = Path(__file__).parents[2]
    released = [rp.release_heading(heading) for heading, _ in
                rp.sections((root / "CHANGELOG.md").read_text(encoding="utf-8"))]
    stable = next(name for name in released if name and "-" not in name)
    assert rp.supported_version_problem((root / "SECURITY.md").read_text(encoding="utf-8"), stable) is None
