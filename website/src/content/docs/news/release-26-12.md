---
title: Version 26.12.1
description: Value Names, the Regex Lab, Sort Order and Column Layout in the Table View, Field Terms in a Search, rules made from a selection, a menu bar ordered by task, File Associations, Open Command Output, Session files, Qt 6.12.1, 17 security fixes, 61 bug fixes.
release:
  version: 26.12.1
  date: 2026-12-03
  channel: stable
---

The first stable release since 26.10.0. LogSquirl now shows the values of a Log Line by name, tests a
pattern live in the Regex Lab, sorts and arranges the Table View, and searches a single field of a Log
Line. A value or a selection becomes a Named Value, a Highlighter, a Predefined Filter or a chart series in
one compact dialog, and the menus are ordered by task. LogSquirl becomes the app for your log files on
Windows, macOS and Linux, follows the output of any command, and saves Sessions to files that bring their
Searches back. Plugins can do much more, a security review brought 17 fixes, and 61 bug fixes.

There was no stable 26.11. These changes were tried out in 26.11.0-beta1 and in 26.12.0-beta1 to beta3
first; 26.12.0 contains everything from all four betas.

### New in 26.12.1

- **The deb and rpm bring their own Qt**: Like the AppImage, the Windows installer and the macOS app, the
  packages bundle the Qt LogSquirl is built with, in `/usr/lib/logsquirl`. They install on Ubuntu 24.04,
  Fedora 44 and Oracle Linux 10 whatever Qt the distribution has, and the APT and DNF repositories, which
  kept 26.10.0 when 26.12.0 came out, offer 26.12 from now on.
- **Homebrew**: `brew upgrade` offers 26.12 again; with 26.12.0 the cask stopped at 26.10.0.
- **The Filters tab keeps what you expand per tab**: Filter Groups without a checked filter start collapsed,
  and what you expand or collapse in a tab stays so across tab switches.
- **Hidden Filter Groups**: *Hide from sidebar* moves a group you do not need to a collapsed *Hidden*
  section; *Show in sidebar* brings it back.
- **Uncheck All** replaces *Select All* and *Deselect All*, and *Restore previous selection* undoes it.
- **Buttons in four kinds at one height**: bar buttons, push buttons, the default button and split buttons
  each look one way in every Theme, and line up with line edits and combo boxes.

### Value Names

- **Values shown by name**: A Naming Rule picks values out of a Log Line by the capture groups of its regex
  and looks each one up in a Name Table, so `BAP << ECU 0x15` shows as `BAP << ECU Beispiel(0x15)`. The Log
  File is never changed, and Search, filters, QuickFind and Highlighters still match the raw text.
- **Turned on per tab**: *View → Show Value Names* (`Ctrl+Shift+N`). *Copy* copies the raw text, *Copy as
  Shown* what you see, and *Save to file* can save *With Value Names*.
- **Switched by Naming Group**: The *Value Names* submenu of the context menu and of the *Tools* menu holds
  *Show Value Names*, one check per Naming Group, the Team groups last, and *Edit Value Names...*. A check
  reaches every open tab at once and is kept across restarts.
- **Edited in one place**: *Edit Value Names...* lists the Name Tables before the Naming Rules. Tables
  import from and export to CSV, and can be pasted from a spreadsheet. Naming Groups export and import like
  Filter Groups, and the Team Folder shares them.

### From a selection

- **Name this value...**: Select or right-click a value, a number, a word, an id such as a UUID, in the Text
  View or a Filtered View. A compact dialog proposes a Naming Rule that captures it, a Name Table with the
  value as a key, a template and a Naming Group, and previews the Log Line. On a value an existing Naming
  Rule captures, the menu offers to name or rename it in that rule's Name Table instead.
- **Highlight this...**: Turns a selection into a Highlighter, with its colors, the whole line or only the
  Match, and the Highlighter Set to add it to; the views recolor at once.
- **Add as Predefined Filter...**: Turns a selection, or the Search Line's pattern, into a Predefined Filter
  of the Filter Group you choose, previews how many Log Lines it finds, and can search with it right away.
  Opened from the Search Line, it says what the filter does not keep, such as *Match case*. *Also highlight
  it* adds a Highlighter with the same pattern.
- **Chart this value...**: Under *More*, turns a selected number into a chart series that captures the
  number in Log Lines like this one, and shows the Chart Panel.
- **Your groups and the Team's**: Each of these dialogs lists your own groups and, with the Team Folder on,
  the Team groups, plus a new group of either kind. What you add to a Team group is shared with the team,
  and the group chosen last is proposed next time.

### Menus and the Welcome Dashboard

- **The menu bar is ordered by task**: The file actions are in *File*, the Search Limits in *Edit*, the
  panels, the sidebar and *Encoding* in *View*, *Highlighters*, *Value Names* and *Preferences* in *Tools*,
  and the Data Sources, the plugins' items and *Plugin Management...* in *Plugins*. Every action keeps its
  shortcut. *File → Merge Log Files...*, *File → Export as CSV...* and *View → Sidebar* are new in the menu
  bar.
- **The context menu of the Log Lines is grouped by what you want to do**: Copying and the Scratchpad, the
  Search entries, *Mark* and Color Labels, the rules made from a selection, *Highlighters* and *Value
  Names*, then *More* for the rarely used entries. *Exclude from search* is offered only with a selection.
- **Named one way, translated throughout**: Entries that open a dialog end in three dots, menus use title
  case, each command in the Shortcuts list is named as in its menu, and every menu follows the chosen
  language at once.
- **Help links to the project**: *LogSquirl on GitHub* and *What's New in 26.12...*, which opens this page.
- **The Welcome Dashboard** follows your language and your own keys, and a quiet footer links to the
  project, to reporting an issue and to the documentation.

### Filters and dialogs

- **Each tab keeps its own filter checks**: The Predefined Filters checked in the sidebar's Filters tab
  belong to the tab they were checked in, are saved with it in the Session, and come back after a restart.
  Switching tabs runs no Search.
- **My, Team and Plugin groups**: The Filters tab lists its Filter Groups under *My Filter Groups*, *Team
  Filter Groups* and *Plugin Filter Groups*, as the Predefined Filters, Highlighters and Value Names dialogs
  do with their one Group List.
- **Show only this** in the Filters tab's context menu, with *Restore previous selection* to undo it.
- **One Search tab in Preferences**: Every Search and indexing setting is on the *Search* tab, and the
  dialog fits a 1366 x 768 screen.
- **The Scratchpad has a splitter** between the text and the conversion fields, and is translated.

### Table View and Search

- **Sort Order**: A click on a column header sorts the Rows by that column, a second click the other way
  round, a third restores Log Line order. Numbers sort as numbers, the timestamp by its Timestamp. The sort
  runs off the UI thread; Esc stops it. Selection, Marks, Matches, Go to line and QuickFind stay on their
  Log Lines, and a followed Log File keeps its Sort Order.
- **Column Layout**: Hide, show, move and reset columns from the header. The layout is kept per Log Format,
  also after a restart.
- **Field Terms**: `Protocol:"DNS"` matches that field of the tab's Log Format alone, combines with plain
  sub-patterns and `not(...)`, and works in Predefined Filters and the Regex Lab. The Table View's cell menu
  searches a value in its column.
- **Matches Only**: *View → Matches Only* narrows the Table View to the Rows of the current Search.
- **Next and previous Match**: `}` and `{` jump between matching Log Lines in every view.
- **Recognized as it grows**: A Log File too short to be recognized is tried again as more Log Lines
  arrive.

### Regex Lab

- **A pattern tested on your Log Lines**: *Tools → Regex Lab…* matches a pattern live against the selected
  Log Lines, the lines around the current one, or pasted text. It marks the Matches, lists the capture
  groups, counts the matching lines exactly as a Search would, and warns of a slow pattern.
- **From where the pattern is**: *Test…* next to a Highlighter or a Filter Group, and *Open in Regex
  Lab...* in the Search Line's context menu, open the Lab with the pattern; *Apply* writes it back.

### Opening and saving

- **File Associations**: A page in the options makes LogSquirl the default for `.log`, Android Logcat traces
  and other file types on Windows, macOS and Linux, asked once on the first start and restored when another
  application takes a type over. On Windows, any file offers *Open with LogSquirl*.
- **Open Command Output**: *File → Open Command Output…* runs a command such as `ssh host tail -f
  /var/log/syslog`, `docker logs -f web` or `kubectl logs -f deploy/api` and follows its output in a new
  tab. `… | logsquirl -` opens a tab in the window already running.
- **Session files**: *File → Save Session As…* and *File → Open Session…* save and open a window's files,
  tabs, view states and filter checks. A restored tab gets back every Search it kept, without slowing the
  restore.
- **CSV export** of the Table View and the Filtered View, and one *Merge…* dialog that picks and orders the
  files.
- **ANSI colors**: Color sequences can be shown as colors, with Highlighters, Search and the selection
  painted over them.
- **Portable packages name their version**, for example `logsquirl-26.12.0-win-x64-portable.zip`.

### Team Folder

- **A status you can read**: The Team Folder tab names the step that failed, says what to do about common
  failures, shows when it last synced and opens its folder. *Sync Now* tests the connection before the
  first *Apply*.
- **Naming Groups** are shared like Filter Groups and Highlighter Sets.

### Plugins

- **Context menu items** in the Text View, the Table View and the Filtered View, which learn the Log File,
  the selected lines and any selected word.
- **Log Lines, fields and Marks**: A plugin reads the Log Lines and field values of any open Log File on a
  thread of its own, hears when Log Lines are appended, and sets and reads Marks. It learns a Log File's
  text encoding and can open the Regex Lab.
- **Converters run in the background** with a progress dialog and *Cancel*, and can claim a file by its
  first bytes.
- **Shipped with a plugin**: Log Formats, Predefined Filters and Highlighter Sets, listed with the plugin as
  Source.
- **Built for the right Qt**: A plugin built against a Qt LogSquirl cannot serve is not loaded, and Plugin
  Management says why.
- **Compatible**: The plugin API grows compatibly; plugins built for 26.10 load unchanged.

### Performance

- **Measured in every pull request and every night**: A pull request that costs more instructions than
  master fails CI, and master is measured nightly against its Budgets. The trend is on the
  [Performance](/performance/) page.
- **Faster indexing**: A Log File that starts with ASCII is read once instead of twice while it is indexed.
- **As fast as before**: A Search without Field Terms runs at its old speed.

### Security

A security review of LogSquirl brought 17 fixes:

- **Archives**: Extracting a compressed Log File or a plugin archive never writes outside its folder and
  skips symbolic links, and decompression stops at a limit, 16 GiB by default, set under *Preferences >
  File > Archives*.
- **Plugins**: A plugin download is installed only when it matches the SHA-256 of its catalog entry, every
  catalog URL must be https, and a plugin id can never be a path.
- **Untrusted text and files**: File names, Log Lines and update notices show as plain text, the CSV export
  neutralises formula characters, programs start by their absolute path, and the debug log and merged Log
  Files are private.
- **Robustness**: Overlong and pathological Log Lines are bounded, a corrupted Index Cache entry is dropped,
  and a Search never outlives its Log File.

LogSquirl is built with Qt 6.12.1, which fixes CVE-2026-116337 in Qt Network and CVE-2026-15037 in Qt XML.
The crash reporter is sentry-native 0.17.4 and archives are read by KArchive 6.31.0.

### Bug fixes

61 fixes, among them: a Search says when the regex engine gave up on Log Lines, a UTF-16 Log File no longer
breaks a line inside two characters, a growing Log File that starts with ASCII shows later UTF-8 correctly,
a truncated Log File restarts each Search with its own pattern, typing in the Filters tab's search no longer
restarts the Search, a Highlighter Set or Predefined Filter changed in one window shows in every window, OK
in Preferences keeps the default shortcuts, scrolling up by one line works again on Windows, and the
Highlighters and Predefined Filters dialogs no longer crash when they close.

The complete lists are in the release notes of 26.12.0 and its betas on GitHub.
