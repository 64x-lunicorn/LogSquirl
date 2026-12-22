---
title: "klogg alternative: LogSquirl, an actively maintained fork"
description: Looking for a klogg alternative? LogSquirl is an actively maintained fork for Windows, macOS and Linux. See what is new, what is missing and how to switch.
---

LogSquirl is a free, open source fork of [klogg](https://github.com/variar/klogg) for Windows, macOS and Linux.
It opens, searches, filters and follows log files the way you know it from klogg, and it still gets releases,
bug fixes and security updates. New features are the exception: LogSquirl is in
[maintenance mode](/getting-involved/#maintenance-mode).

klogg is a great tool, and LogSquirl would not exist without it. But its last stable release, 22.06, is from
June 2022, and the last commit on its main branch is from November 2024.

[Install LogSquirl](/install/) · [Release notes](/news/) · [Source code](https://github.com/64x-lunicorn/LogSquirl)

## LogSquirl and klogg compared

| | LogSquirl | klogg |
| :--- | :--- | :--- |
| Stable releases | At most every three months, fixes [when needed](/getting-involved/#maintenance-mode); see the [latest](/news/) | Last one: 22.06, June 2022 |
| License | GPL-3.0 | GPL-3.0 |
| Files larger than memory | Yes | Yes |
| Fast regular expressions, combined with `and`, `or`, `not` | Yes | Yes |
| Highlighters and predefined filters | Yes, in groups you can share with a team | Yes |
| [Table view](/docs/exploring-log-files/#auto-log-format-detection-table-view) for recognized formats, JSON and logfmt | Yes | No |
| [Charts](/docs/exploring-log-files/#chart-panel) of values over time | Yes | No |
| Go to a timestamp, search within a time range | Yes | No |
| Merge several log files | Yes | No |
| Read standard input, as in `journalctl -f \| logsquirl -` | Yes | No |
| [Plugins](/docs/plugins/), such as Android Logcat and serial ports | Yes | No |
| Command palette and tab groups | Yes | No |
| Interface languages | 9 | 3 |
| Mac with Apple Silicon | Native, signed and notarized | Stable: Intel app (Rosetta 2); native only as a testing build |
| Mac with Intel | No | Yes |

The klogg column describes 22.06 and the source code of its main branch, as of December 2026.

## Switch from klogg

LogSquirl installs beside klogg and keeps its own settings, so you can try it without giving anything up.

1. [Install LogSquirl](/install/).
2. In klogg, open the highlighters and the predefined filters dialogs and export each to a `.conf` file.
3. In LogSquirl, choose **Import...** in the *Highlighters* and *Predefined Filters* dialogs and pick those files.

Your highlighter sets keep their names, and your predefined filters arrive together in one filter group. If
LogSquirl asks because the group *Default* already exists, choose *Keep both*. Other settings, such as the font and
your own shortcuts, are not taken over.

## What LogSquirl does not have

- **No build for Intel Macs.** LogSquirl needs Apple Silicon and macOS 15 or later.
- **No Qt 5 build**, so very old Linux distributions are left out. The AppImage runs on Ubuntu 22.04 and newer.
- **The Windows downloads are not code-signed yet**, so SmartScreen may ask before the first start.
- **No winget, Chocolatey or Scoop package.** On Windows, use the installer or the portable ZIP.

## Questions

### Is klogg still maintained?

There has been no stable release since June 2022 and no commit on the main branch since November 2024 (as of
December 2026).

### Is LogSquirl the official successor of klogg?

No. LogSquirl is an independent fork, and there are others. It continues the work of klogg, and of
[glogg](https://github.com/nickbnf/glogg) before it, under a name of its own.

### Is LogSquirl free?

Yes. It is free and open source under the GPL-3.0, without ads, accounts or usage statistics. See the
[privacy policy](/privacy-policy/).

Something from klogg you are missing?
[Tell us in the discussions](https://github.com/64x-lunicorn/LogSquirl/discussions).
