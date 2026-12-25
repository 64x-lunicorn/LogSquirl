<!-- Allow GitHub's presentation markup, a logo before the main heading, and collapsible sections. -->
<!-- markdownlint-configure-file {"MD033": {"allowed_elements": ["div", "img", "details", "summary", "b", "a"]}, "MD041": false} -->

<div align="center">

<img src="src/app/images/logsquirl-logo.png" alt="LogSquirl mascot investigating a log with a magnifying glass" width="112">

# LogSquirl

**Big logs. Clear answers.**

**A fast, open-source log explorer for Windows, macOS, and Linux.**

Search huge files, follow live logs, and turn noisy output into something you can actually work with.

An actively maintained fork of klogg: [what is different](#differences-from-klogg)

LogSquirl is in [maintenance mode](#maintenance-mode): bugs and vulnerabilities are fixed, new features are the exception.

[![Download LogSquirl](https://img.shields.io/badge/Download-LogSquirl-f97316?style=for-the-badge)](https://github.com/64x-lunicorn/LogSquirl/releases/latest)
[![Read the docs](https://img.shields.io/badge/Read_the-Docs-334155?style=for-the-badge)](https://logsquirl.lunicorn-lab.de/docs/)

[![Latest release](https://img.shields.io/github/v/release/64x-lunicorn/LogSquirl?color=f97316)](https://github.com/64x-lunicorn/LogSquirl/releases/latest)
[![Downloads](https://img.shields.io/github/downloads/64x-lunicorn/LogSquirl/total)](https://github.com/64x-lunicorn/LogSquirl/releases)
[![CI Build](https://img.shields.io/github/actions/workflow/status/64x-lunicorn/LogSquirl/ci-build.yml?branch=master&label=build)](https://github.com/64x-lunicorn/LogSquirl/actions/workflows/ci-build.yml)
[![CodeQL](https://img.shields.io/github/actions/workflow/status/64x-lunicorn/LogSquirl/codeql-analysis.yml?branch=master&label=CodeQL)](https://github.com/64x-lunicorn/LogSquirl/actions/workflows/codeql-analysis.yml)
[![OpenSSF Scorecard](https://api.scorecard.dev/projects/github.com/64x-lunicorn/LogSquirl/badge)](https://scorecard.dev/viewer/?uri=github.com/64x-lunicorn/LogSquirl)
[![License: GPL-3.0-or-later](https://img.shields.io/badge/license-GPL--3.0--or--later-blue)](COPYING)

[Why LogSquirl?](#why-logsquirl) · [Get started](#get-started) · [Features](#features) · [Plugins](#plugins) ·
[Building](#building) · [Help](#how-to-get-help) · [Contributing](#contributing) · [About](#about-the-project)

</div>

[![LogSquirl in dark mode showing the fictional Acorn Store incident, highlighted errors, and matching log lines](images/logsquirl-demo.png)](images/logsquirl-demo.png)

*Follow the incident, highlight the clues, and keep matching lines in view.
Captured on macOS with fictional demo data; the local file path is anonymized.*

---

## Why LogSquirl?

Your editor struggles with the file. Your terminal shows the match, but not the whole story.
LogSquirl brings **grep, less, and tail** into one desktop app so you can find what happened
without losing the context.

| Less friction | More insight |
| :--- | :--- |
| **Open the big one.** Work with multi-gigabyte logs without loading the entire file into memory. | **Find the signal.** Combine regex searches with AND, OR, and NOT, then inspect matches alongside the source. |
| **Stay with the action.** Follow growing files and reload automatically when they change. | **See the structure.** Detect supported log formats and switch between raw text and a column-based table view. |
| **Skip the unpacking.** Open compressed logs and tarballs directly. | **Spot the pattern.** Chart numeric values, message rates, and filter frequency over time. |

## Get started

### 1. Install LogSquirl

**[Download the latest release](https://github.com/64x-lunicorn/LogSquirl/releases/latest)**
and choose the package for your platform, or add a package source and let your system keep it up to date.

| Platform | Download | Package source |
| :--- | :--- | :--- |
| Windows | NSIS installer | – |
| macOS (Apple Silicon, macOS 15+) | DMG | Homebrew |
| Ubuntu 24.04 (amd64) | DEB or AppImage | APT repository |
| Fedora 44, Oracle Linux 10 | RPM or AppImage | DNF repository |
| Other Linux | AppImage | – |

From 26.12.1 on, the DEB and RPM packages bring their own Qt, like the AppImage, so they install whatever Qt
your distribution has. On other distributions, use the AppImage.
There is no build for Intel Macs. The release notes have the package details and platform requirements.

<details>
<summary><b>Windows:</b> deploy the installer silently (Intune and similar tools)</summary>

The installer installs silently for all users with `/S`; `/D=<dir>` as the last argument sets the
directory. The [user guide](https://logsquirl.lunicorn-lab.de/docs/getting-started/#installing) says
what it installs and how to detect it.

</details>

<details>
<summary><b>macOS:</b> install with <a href="https://brew.sh/">Homebrew</a></summary>

```sh
brew install --cask 64x-lunicorn/tap/logsquirl
```

Later releases arrive with `brew upgrade`.

</details>

<details>
<summary><b>Ubuntu 24.04:</b> add the APT repository</summary>

```sh
sudo install -d -m 0755 /etc/apt/keyrings
sudo curl -fsSL https://packages.lunicorn-lab.de/logsquirl-packages.asc -o /etc/apt/keyrings/logsquirl.asc
sudo curl -fsSL https://packages.lunicorn-lab.de/logsquirl.sources -o /etc/apt/sources.list.d/logsquirl.sources
sudo apt update
sudo apt install logsquirl
```

Later releases arrive with `apt upgrade`. The repository holds the last three stable releases and no
betas, signed with the key `51ABA6432D0407ED62E8EC403169E5DF85C9A3A3`.

</details>

<details>
<summary><b>Fedora 44 and Oracle Linux 10:</b> add the DNF repository</summary>

```sh
sudo curl -fsSL https://packages.lunicorn-lab.de/logsquirl-fedora.repo -o /etc/yum.repos.d/logsquirl.repo
sudo dnf install logsquirl
```

On Oracle Linux 10 (and EL10 clones), fetch `logsquirl-el10.repo` instead of `logsquirl-fedora.repo`.
Later releases arrive with `sudo dnf upgrade`.

The Fedora package is built on Fedora 44 and supported there. The repositories hold the last three
stable releases and no betas. The repository metadata is signed with the key
`51ABA6432D0407ED62E8EC403169E5DF85C9A3A3` (`repo_gpgcheck=1`); the RPMs themselves are unsigned,
exactly the release assets, and dnf verifies them through the signed metadata.

</details>

<details>
<summary><b>Any platform:</b> verify that a download is genuine</summary>

Every release has a `logsquirl-<version>-sha256.txt` checksum file signed with Sigstore, and every
asset carries a GitHub build provenance attestation. The CycloneDX SBOM
`logsquirl-<version>-sbom.cdx.json` lists the third-party components a release contains.
The **Verifying downloads** section of the release notes has the `cosign verify-blob`,
`sha256sum -c` and `gh attestation verify` commands.

</details>

### 2. Find your first clue

1. **Open a log file** you want to investigate.
2. **Search for a keyword or regex** such as `ERROR|WARN|timeout` with regex mode enabled.
3. **Select a match** to inspect the surrounding lines in the original log.
4. **Enable follow mode** to keep watching as new lines arrive.

Need a log to try? Open the [fictional incident demo](test_data/screenshot_demo.txt)
and follow a service from healthy traffic through timeouts to recovery.
The [user guide](https://logsquirl.lunicorn-lab.de/docs/) covers filters, charts, and keyboard shortcuts.

## Features

- **Fast where it matters.** Multi-threaded, SIMD-optimized search. Persistent index caching for
  reopening files. Automatic encoding detection. Direct support for `.gz`, `.bz2`, `.xz`, `.zst`,
  `.lz4`, and tarballs. Master is measured every week it changed, against its own history and budgets; the
  [performance trend](https://logsquirl.lunicorn-lab.de/performance/) shows each scenario over time.
- **Make the important parts stand out.** Save and group filters, pin them across sessions, and
  switch between color highlighter sets. Browse supported formats as structured tables, or chart
  values and jump from a data point straight to its log line. Reuse chart templates and share
  presets as JSON.
- **Keep your investigation in one place.** Dark mode, configurable shortcuts, and a Command
  Palette (`Ctrl+Shift+P`) for quick access. A Scratchpad for notes, data transformations, and
  JWT decoding.

**Go deeper:** [Log formats](https://logsquirl.lunicorn-lab.de/docs/exploring-log-files/#auto-log-format-detection-table-view) ·
[Chart Panel](https://logsquirl.lunicorn-lab.de/docs/exploring-log-files/#chart-panel) · [Full user guide](https://logsquirl.lunicorn-lab.de/docs/)

## Plugins

**Your logs do not have to start in a file.**
Extend LogSquirl with data sources, format converters, and custom UI actions.

| Plugin | What it brings |
| :--- | :--- |
| [Android Logcat](https://github.com/64x-lunicorn/LogSquirl-Logcat) | Stream logcat output from ADB devices. |
| [Serial Monitor](https://github.com/64x-lunicorn/LogSquirl-Serial) | Stream data from serial ports. |

**Plugins → Plugin Management…** finds, installs, updates and enables them
([Plugins](https://logsquirl.lunicorn-lab.de/docs/plugins/) in the documentation).

Want to build your own? The C ABI supports **DataSource**, **Converter**, and **UI Extension**
plugins.

[Explore the registry](https://github.com/64x-lunicorn/LogSquirl-Plugins) ·
[Read the Plugin SDK guide](docs/plugin-sdk.md) ·
[Publish a plugin](https://github.com/64x-lunicorn/LogSquirl-Plugins/blob/main/CONTRIBUTING.md)

## Building

LogSquirl is built with **C++23** and **Qt6**, using **CMake** and
[CPM](https://github.com/cpm-cmake/CPM.cmake) for dependency management.
You will need a C++23 compiler (GCC 13+, Clang 17+, or MSVC 19.36+), Qt 6.5+,
and CMake 3.16+, along with the platform-specific dependencies.

**[Follow the build guide](BUILD.md)** for setup, build options, and testing instructions.

## How to get help

| Looking for… | Start here |
| :--- | :--- |
| Usage, settings, and shortcuts | [User guide](https://logsquirl.lunicorn-lab.de/docs/) |
| New features and fixes | [Changelog](CHANGELOG.md) |
| A known issue or workaround | [Search existing issues](https://github.com/64x-lunicorn/LogSquirl/issues) |
| A bug report or feature request | [Open an issue](https://github.com/64x-lunicorn/LogSquirl/issues/new/choose) |

## Contributing

Help make the next log investigation a little easier.
Bug reports, fixes, documentation improvements and plugins are all welcome. Feature ideas
are too, but new features are the exception: see [maintenance mode](#maintenance-mode).

Read the [contributing guide](CONTRIBUTING.md) to get started.
If LogSquirl helps you, **give it a star** or share it with someone who spends too much
time scrolling through logs.

## Code signing policy

<!-- TODO(#445): once the SignPath Foundation has accepted LogSquirl, and not before,
replace the status line below with:
Free code signing provided by [SignPath.io](https://signpath.io), certificate by [SignPath Foundation](https://signpath.org).
-->
**Status:** signing of the Windows releases through the SignPath Foundation is being set up
([#445](https://github.com/64x-lunicorn/LogSquirl/issues/445)). Until it is in place, the
Windows releases are not signed.

<details>
<summary>What is signed, and who approves a release</summary>

What is signed: `logsquirl.exe`, `logsquirl_portable.exe`, `logsquirl_grep.exe` and the
Windows installer, built by this repository's GitHub Actions workflows and never on a
developer's computer. The components LogSquirl ships but does not develop (Qt, OpenSSL,
oneTBB, Hyperscan, the Microsoft Visual C++ runtime, the Sentry crash handler) are not signed
with the LogSquirl certificate.

Team roles:

- **Committers and reviewers:** [64x-lunicorn](https://github.com/64x-lunicorn), the maintainer.
  Changes by other contributors are reviewed by the maintainer before they are merged.
- **Approvers:** [64x-lunicorn](https://github.com/64x-lunicorn). A release is signed only
  after an approver has approved its signing request.

</details>

**Privacy:** LogSquirl checks for updates on its own when it starts, at most once a week (at
every start with beta updates on), with a request that carries nothing about you; the
Windows installer and the Options turn it off. Crash reports are sent
only if you agree, for each crash. Nothing else is sent unless you ask for it. See the
[privacy policy](PRIVACY.md).

## About the project

LogSquirl is a fork of [klogg](https://github.com/variar/klogg), which itself started as a fork of
[glogg](https://github.com/nickbnf/glogg) - the fast, smart log explorer.
Since the original klogg project is no longer actively maintained, LogSquirl continues
its work under a new name, building on the excellent foundation laid by both glogg and klogg.
LogSquirl is standing on the shoulders of giants.

### Maintenance mode

LogSquirl is still maintained, with the focus on stability: bugs and vulnerabilities are
fixed, and new features are the exception.

- **Feature requests** go into the backlog and are always reviewed. The review decides
  whether a request belongs in LogSquirl itself, or whether it is useful and important
  enough to become a plugin or part of an existing plugin.
- **Planned releases** come at most once every three months. Betas appear only before a
  planned release.
- **Bug fixes and security patches** ship whenever they are needed, as a patch version of
  the current stable release.

The [contributing guide](CONTRIBUTING.md#maintenance-mode) says what this means for a
contribution.

### Differences from klogg

klogg's last stable release is 22.06, from June 2022. LogSquirl picks up from
there and should still feel like klogg: open, search, filter, follow. New
capabilities are meant to come as optional plugins, so you choose what you add.

**What it adds:**

- Log format detection and a column-based Table View, JSON and logfmt logs included
- The Chart Panel, with format-aware templates
- The Filters Panel and Filter Groups
- Time navigation: go to a timestamp, or limit a search to a time range
- Reading a log from standard input: `journalctl -f | logsquirl -`
- A Team Folder that shares Filter Groups and Highlighter Sets via a repository
- Plugins for data sources, format converters, and UI extensions
- A signed and notarized build for Apple Silicon
- APT and DNF repositories for Ubuntu, Fedora, and Oracle Linux

**What it gives up:**

- Qt 6.5+ and C++23 only; there is no Qt 5 build.
- The macOS build is Apple Silicon only and needs macOS 15 or later.
- There is no Chocolatey package; its unpublished package source was removed.

**Switching:** export your highlighters and predefined filters in klogg, then
use *Import...* in the same dialogs of LogSquirl. Both apps can be installed
side by side.

The [changelog](CHANGELOG.md) has the details.

<details>
<summary><b>Acknowledgements and license</b></summary>

**[LogSquirl](https://github.com/64x-lunicorn/LogSquirl)** is built by
[64x-Lunicorn](https://github.com/64x-lunicorn) on the work of:

- **[klogg](https://github.com/variar/klogg)** by
  [Anton Filimonov](https://github.com/variar) and contributors (GPL-3.0).
- **[glogg](https://github.com/nickbnf/glogg)** by
  [Nicolas Bonnefon](https://github.com/nickbnf) (GPL-3.0).

See [NOTICE](NOTICE) for third-party components and their licenses.

LogSquirl is free and open source under the **GNU General Public License v3.0 or later**.
See [COPYING](COPYING) for the full license.

</details>

---

<div align="center">

**Less scrolling. More investigating.**

[Download LogSquirl](https://github.com/64x-lunicorn/LogSquirl/releases/latest) ·
[Read the docs](https://logsquirl.lunicorn-lab.de/docs/) ·
[Back to top](#logsquirl)

</div>
