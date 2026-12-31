# Introduction

Thank you for considering contributing to LogSquirl.
It's people like you that make LogSquirl such a great tool.

Following these guidelines helps to communicate that you respect 
the time of the developers managing and developing this open source project.
In return, they should reciprocate that respect in addressing your issue,
assessing changes, and helping you finalize your pull requests.

There are many ways to contribute, from writing tutorials or blog posts,
improving the documentation, submitting bug reports and feature requests
to writing code which can be incorporated into LogSquirl itself.

# Maintenance mode

LogSquirl is in maintenance mode. It is still maintained: bugs and vulnerabilities are fixed.
The focus is on stability, new features are the exception, and releases become rarer.

 * **Feature requests go into the backlog and are always reviewed.** The review decides whether
   a request belongs in LogSquirl itself, or whether it is useful and important enough to become
   a plugin or part of an existing plugin.
 * **Planned releases come at most once every three months.**
 * **Bug fixes and security patches ship whenever they are needed**, as a patch version of the
   current stable release (27.03.1, 27.03.2, ...).
 * **Betas appear only before a planned release**, not before a patch release.

Fixes, tests, documentation and translations are welcome at any time. Before you write code for a
new feature, open a feature request and wait until the maintainer has accepted it.

# Ground Rules

 * Keep pull requests and issues as small as possible, preferably one new feature or bug description per request.
 * Ensure cross-platform compatibility for every code change: Windows, Mac, Ubuntu Linux.
 * Create issues for any major changes and enhancements that you wish to make. Discuss things transparently and get community feedback.
 * Be welcoming to newcomers and encourage diverse new contributors from all backgrounds.
  See the [Code of Conduct](CODE_OF_CONDUCT.md).

# How to suggest a feature or enhancement

LogSquirl is intended to be a log *viewing* tool with additional features that help
navigate through text files, extract information and reconstruct chain of events.

If you find yourself wishing for a feature that doesn't exist in LogSquirl,
you are probably not alone. There are bound to be others out there with similar needs.
Many of the features that LogSquirl has today have been added because our users saw the need.
New features are now the exception (see *Maintenance mode*), but every request is reviewed: it goes
into the backlog, and the review decides whether it belongs in LogSquirl itself or in a plugin.
Open an issue on GitHub with the **Feature request** form, which asks what you are trying
to find out in your logs, how you answer that question today, and where LogSquirl stops
being able to help. Start there rather than with the feature you had in mind: the question
tells us whether LogSquirl can already answer it, and what the best answer would be.
Would you rather talk an idea through first? Use the
[Ideas discussions](https://github.com/64x-lunicorn/LogSquirl/discussions/categories/ideas).

# How to report a bug

If you find a security vulnerability, do **NOT** open an issue. 

In order to determine whether you are dealing with a security issue, ask yourself these two questions:
 * Can I access something that's not mine, or something I shouldn't have access to?
 * Can I disable something for other people?

 If the answer to either of those two questions are "yes", then you're probably dealing with a security issue.
 Note that even if you answer "no" to both questions, you may still be dealing with a security issue,
 so if you're unsure, open a
 [security advisory](https://github.com/64x-lunicorn/LogSquirl/security/advisories/new)
 rather than an issue, as [SECURITY.md](SECURITY.md) asks.

The **Bug report** form asks these five questions, so filling it in answers them all:

1. What version of LogSquirl are you using (version is listed in window title and about dialog)?
1. What operating system are you using?
1. What did you do?
1. What did you expect to see?
1. What did you see instead?

It also asks how you installed LogSquirl, and the size and kind of the Log File, because a
bug in a 2 GB compressed log rarely shows up in a small plain one. If
LogSquirl crashed and offered to create an issue for you, it has already pre-filled the
version, the platform and the crash id — submit that report and the form's remaining
questions can be answered in a comment.

General questions do not need to follow this checklist.
Feel free to ask anything about using, developing or distributing LogSquirl in the
[Q&A discussions](https://github.com/64x-lunicorn/LogSquirl/discussions/categories/q-a).
Such questions often help to improve project documentation.

# Documentation

LogSquirl has become a quite complex tool with many features. Any time spent fixing
typos or clarifying sections in the documentation is greatly appreciated.
Features that need better documentation can be found in this 
[list](https://github.com/64x-lunicorn/LogSquirl/issues?q=is%3Aissue+label%3A%22status%3A+need+documentation%22+). 
Both open and closed issues marked with label `status: need documentation`
require some work with documentation.

# How to contribute code

Unsure where to begin contributing to LogSquirl? 
You can start by looking through these issues:
- [Good first issues](https://github.com/64x-lunicorn/LogSquirl/issues?q=is%3Aissue+is%3Aopen+label%3A%22good+first+issue%22+sort%3Acomments-desc) -
 issues which should only require a few lines of code.
- [Help wanted issues](https://github.com/64x-lunicorn/LogSquirl/issues?q=is%3Aissue+is%3Aopen+sort%3Acomments-desc+label%3A%22help+wanted%22) -
 issues which should be a bit more involved, required some discussion.

Both issue lists are sorted by total number of comments. While not perfect, number of comments is a reasonable proxy for impact a given change will have.

Working on your first Pull Request? You can learn how from this free series, [How to Contribute to an Open Source Project on GitHub](https://egghead.io/series/how-to-contribute-to-an-open-source-project-on-github).

At this point, you're ready to make your changes! Feel free to ask for help; everyone is a beginner at first :smile_cat:

For something that is bigger than a ten line fix:

1. Create an issue to discuss you idea. It's generally best if you get confirmation
 of your bug fix or approval for your feature
 request this way before starting to code.
1. Create your own fork of the code
1. Do the changes in your fork, on a branch that starts from `dev` (see *Which branch* below)
1. If you like the change and think the project could use it:
    * Be sure you have followed the code style for the project (.clang-format file is provided; CI checks it with clang-format 23, the same version documented in BUILD.md, so format locally with a matching major version before pushing)
    * Note the [Code of Conduct](CODE_OF_CONDUCT.md).
    * **Run the test suites before creating a pull request** (see below)
    * Create a pull request against `dev`

## Which branch

`dev` holds the work on the next milestone, `master` the released state (#1097). Open a pull
request against **`dev`**, which GitHub does not preselect. Against **`master`** go only urgent bug
fixes and security patches for the current release, changes to CI only, and documentation of the
released state; the maintainer merges them into `dev` afterwards. If you picked the wrong one,
the base can be changed on the pull request. An issue is closed once the
change that resolves it is merged; its milestone says which release brings it. BUILD.md,
*Branches*, has the details.

## Tests for new functionality

A change that adds a feature or fixes a bug **comes with a test** that fails without the
change: a Catch2 case under `tests/unit` or `tests/ui`, or an end-to-end test under
`tests/e2e`. A change that cannot be tested automatically (documentation, packaging,
pure refactoring covered by existing tests) says so in the pull request description.
CI runs the suites on every pull request; BUILD.md, section "Running tests", shows how to
run them locally.

## Coding standard and warnings

The code is C++23 and follows the `.clang-format` file at the repository root. `.clang-tidy`
enables the `bugprone`, `clang-analyzer` and `performance` checks (the reason for each
exclusion is in the file), and CI's Tidy job runs them over the sources under `src/` that a pull
request changes; run the same locally (CI uses clang-tidy 19, hash-locked in `.github/requirements/clang-tidy.txt`) with `.github/scripts/run-clang-tidy.sh <build-dir>` on a
Ninja build, or with `-DENABLE_CLANG_TIDY=ON`. A finding is fixed; when it is wrong, silence it
at the line with `// NOLINT(<check>)` and say why. The build enables `-Wall -Wextra -Wpedantic` (and the MSVC equivalents) and treats
warnings as errors (`WARNINGS_AS_ERRORS`, `cmake/CompilerWarnings.cmake`), so a pull request
that adds a compiler warning does not build in CI; the *GCC / changed files* job compiles the
files a pull request changes with GCC first, so a diagnostic only GCC reports is on the pull
request within about two minutes (BUILD.md, *Workflows*). Static analysis (CodeQL) runs on every
pull request, and CI builds the test suites with AddressSanitizer and UndefinedBehaviorSanitizer,
and with ThreadSanitizer. Findings of these tools are fixed rather than suppressed. The
exceptions are TSan's view of a library CI cannot build with it (glibc; Qt is built with TSan for
that job): a report whose two racing accesses are both inside such a library is left out; and a
finding inside oneTBB, mimalloc or Qt themselves that calls no code of LogSquirl's, suppressed by its own
frame (`race_top:`, `deadlock:`). Every entry says why and how it goes away (`cmake/tsan.supp`,
ADR 0007).

## File size

A C++ source or header file under `src/` has at most **1,000 lines**. The files that were already
longer are listed with their size in `.github/source-file-sizes.json` and may only shrink. CI's
Format job checks both; run the same locally, without a build:

```bash
.github/scripts/check-source-file-size.py
```

- **A file is too long**: split it by responsibility, that is, move one thing it does into a class
  or file of its own. Cutting it into numbered parts only hides the problem. Do not raise the
  recorded size of a listed file.
- **A listed file shrank**: run the script with `--update` and commit the result. It lowers the
  recorded size, or removes the entry at 1,000 lines or fewer, so the file cannot grow back.
- **A file is long for a good reason**, like the plugin API header or the Theme definitions: add
  it under `exceptions` with that reason. It may then grow, so this is for files that a split would
  make worse, and the pull request says why.

Tests are not checked.

## Changelog entry

A pull request with a change users, packagers or plugin authors notice adds an entry to
`CHANGELOG.md`, under a `# Unreleased` heading at the top (add the heading if it is not
there), in the section that fits (`## Changes`, `## Bug fixes`, `## Security`, `## Removed`,
`## Build and packaging`, `## Internal`, `## Documentation`):

```markdown
- **Short title**: What users now see, in present tense.
```

A pull request that needs no entry (CI, tests, refactoring without a visible change, typos)
gets the `no-changelog` label. The **Changelog** check fails until one of the two is done;
Dependabot and Renovate pull requests need neither. The CHANGELOG section of a release
becomes that release's notes on GitHub.

Between a release preparation and the release itself the top section is no longer
`# Unreleased` but the prepared release, for example `# v26.10.0-beta1 (2026-09-17)`. An
entry then goes under a **new `# Unreleased` heading above** that release section — never
into the release section, which is the notes of a release that is being published. The
release-preparation check does not object: it only looks at a pull request that changes the
project version or adds a release section, which an ordinary one does not, so the
`no-changelog` label is not needed for this (#338).

## Translations

Every `src/app/i18n/<code>.ts` is built into the application and offered in the Options
Dialog through `src/app/i18n/Languages.xml`. A language is offered only while at least
95 % of its strings are finished; the `translations_shipped` test fails otherwise and
reports the share of unfinished strings for every language (#448).

A pull request that adds, rewords or removes user-visible text runs

```bash
cmake --build <build dir> --target lupdate
```

and commits the updated `.ts` files. The same test runs lupdate on copies of them and
fails when the committed files are behind the source. To add a language, add its `.ts`
and a `Languages.xml` entry; to drop one, remove both.

## Testing checklist

Every pull request **must** pass all tests before being merged. Run these locally:

```bash
# 1. C++ unit tests
cd build_root && ctest --build-config RelWithDebInfo --verbose

# 2. E2E integration tests (Python / pytest)
cd tests/e2e
source .venv/bin/activate   # create venv first if not done — see BUILD.md
pytest -v --binary-dir=../../build/output
```

**Performance rule ("Safari Rule"):** LogSquirl must never get slower. The E2E suite
includes performance benchmarks; if your change causes a regression beyond 5 %, the
tests will fail. If you intentionally improve performance, update the baseline:

```bash
pytest -m performance --update-baseline
```

Commit the updated `tests/e2e/baseline.json` with your PR.

Pull request CI does not run the performance suite. A pull request that changes a hot path
(reading and indexing, Search, QuickFind, the Line Decorator, the Text View or Table View
paint path) or carries the `performance` label gets a before/after comparison of the
benchmarks and the performance suite as a comment instead, from the **Benchmarks** workflow;
it reports and never fails the pull request (`tests/benchmarks/README.md`, *Before and after
in CI*). The weekly **Performance** workflow measures master on GitHub-hosted runners,
wall-clock and instruction counts, and checks the Budgets of ADR 0018; when the instruction
counts of a benchmark step up from one run on, or a Budget breaks, it opens a `needs-triage`
issue naming the scenario and the commit range it happened in (BUILD.md, *Weekly
performance*).

**Instruction count gate.** Every pull request that CI builds counts the instructions of each
Catch2 benchmark (`tests/benchmarks`) before and after the change, under Callgrind, and shows
them in one comment (BUILD.md, *Instruction counts*). The **CI passed** check turns red when

- a benchmark costs more than its threshold more instructions than on the base: **+2 %** by
  default, more for the few benchmarks whose counts vary more between runs of the same code;
  all thresholds live in `THRESHOLD_PERCENT` in `.github/scripts/instruction-counts.py`, each
  twice the widest spread measured, rounded up to a whole percent. A benchmark over its
  threshold is counted once more on the pull request's side, and fails only when both counts
  are over it (#708). Judging the lower of two counts against the base's one count lets a real
  regression smaller than a benchmark's spread pass; that is accepted, since the gate must never
  be falsely red (#672); the thresholds were measured again with the recount in place (#727), or
- a benchmark that was counted on the base is not counted on the pull request (it was removed,
  fails or no longer runs).

A cost that is intended, the price of a feature or of correctness, is accepted with the label
**`perf-accepted`**: a maintainer adds it, and the pull request description says which
benchmarks cost more and why. Adding or removing the label runs the gate again (for a pull
request from a fork, re-run the failed jobs of the CI Build run), and the comment then lists
the accepted benchmarks. The label never accepts a missing benchmark: a benchmark that is
removed on purpose leaves both sides, since both build the pull request's benchmark sources.
The comment also shows each benchmark's allocations and peak heap before and after (#673).
They are reported only and never turn **CI passed** red; a change in them is worth a sentence
in the pull request description, a per-Log-Line allocation above all.
A change of a threshold goes in its own commit, with the measurement that justifies it.

## Commit message format
If possible commit message should be like `prefix: message`, where prefix is one of
```
  feat = 'Features',
  fix = 'Bug Fixes',
  docs = 'Documentation',
  style = 'Styles',
  refactor = 'Code Refactoring',
  perf = 'Performance Improvements',
  test = 'Tests',
  build = 'Builds',
  ci = 'Continuous Integration',
  chore = 'Chores',
  revert = 'Reverts',
  tr = 'Translations'
```
    