---
title: Version 27.01.0-beta1
description: Predefined Filters, Highlighters and Value Names dialogs in three columns, a Naming Rule editor in three steps, one bar under every list, one spacing scale, a Merge dialog that drops several Log Files in, Theme colors for the Plugin dialog, Command Palette, Regex Lab and charts, a sidebar without title row, 10 bug fixes.
release:
  version: 27.01.0-beta1
  date: 2026-12-09
  channel: beta
---

The dialogs where you keep your rules are rebuilt. Predefined Filters, Highlighters and Value Names show
their groups, the entries of the selected group and the selected entry's settings in three columns side by
side, and the Naming Rule editor reads as three steps: Find, Look up, Show as. Every list has one bar of icon
buttons under it, every dialog spaces its controls on one scale, and the Plugin dialog, the Command Palette,
the Regex Lab and the charts take their colors from the Theme. Several Log Files dropped at once can be
merged in one step. 10 bug fixes.

This is a beta. Install it next to a stable version only if you want to try these changes early.

### Dialogs in three columns

- **Predefined Filters and Highlighters**: the list of groups on the left, the selected group's name above
  its entries and their bar in the middle, and the selected entry's settings in a framed panel on the right.
  A filter is no longer edited in a table cell: its row shows its name and its pattern in the Log Font, and
  the panel holds *Name:*, *Matching Pattern:* with *Test...* beside it, and *Regex*. Team and plugin Filter
  Groups that cannot be changed show the panel read-only.
- **Value Names**: the Naming Rules and Name Tables of the selected Naming Group are two lists, and the rule
  or table selected in either is edited in the panel on the right, with the preview of a sample Log Line and
  the group's warnings below. A Naming Rule's regex has a *Test...* that opens the Regex Lab; a Name Table's
  rows are edited in the panel, with *Paste rows*, *Import CSV...* and *Export CSV...* in its More menu.
- **The Naming Rule editor in three steps**: *Find* marks each capture group in the regex in a color of the
  Theme, *Look up* shows the group in the same color beside its Name Table, and *Show as* has buttons that
  insert `{value}` and `{name}` and a live example of what the first value of the sample Log Line becomes. A
  Name Table lists under *Used by* the rules that use it.
- **Enter ends the typing**: Enter in a field of the Highlighters dialog or in the name of a Filter Group or
  Naming Group no longer presses OK and stores everything changed so far.

### Buttons and spacing

- **One bar under every list**: the groups of Predefined Filters, Highlighters and Value Names have New,
  Delete, Move Up, Move Down and More in one bar, with *Share with team*, *Copy to my groups*, *Export...* and
  *Import...* in More and in the context menu. The entries of a group get Add, Remove, Move Up and Move Down,
  each naming the entry it acts on.
- **One spacing scale**: every dialog has 16 px margins, 12 px between groups and 8 px between controls, and
  uses only the four button kinds. Merge, Name This Value, Manage Tab Groups and the chart panel move their
  buttons into a bar under their list, so nothing hides in an overflow menu any more.
- **Hints and headings in one size**: hints and notes are drawn smaller and subdued, headings larger and
  semibold, both sized from the application font; zooming the Log Font leaves the dialogs as they are.
- **The docked sidebar has no title row**: its tabs start at the top of the dock, with Float and Close right
  of them. Floating, the sidebar is a window titled "Sidebar" that docks again by dragging or double-clicking
  its title.

### Theme colors

- **The Plugin dialog**: cards, status badges, secondary text and warnings follow the Theme, also when it is
  switched with the dialog open, and every badge text and warning reaches 4.5:1 in every Theme.
- **The Command Palette** has the popup border, rounded corners and menu fill of the active Theme.
- **The Regex Lab** marks sub-pattern matches in colors of each Theme, each readable at 4.5:1.
- **Chart series**: every Theme carries ten series colors that show on its chart background. A new series,
  and the series of a chart template, take the next of them; a series keeps the color it was given when the
  Theme changes.

### Merge

- **A clearer Merge dialog**: each row shows its position, the name, its folder or kind of source, its line
  count and size; Move Up and Move Down are arrow buttons and Alt+Up / Alt+Down, and the button reads "Merge
  3 Log Files".
- **Drop several Log Files to merge them**: a drop of two or more files onto the window or the Welcome
  dashboard offers *Merge* or *Open separately*. A compressed file or archive always opens in its own tab.
  *Offer to merge when several Log Files are dropped* in Preferences > File turns this off.

### Plugins

- **A go-to that the view in front does not show** returns the new `LOGSQUIRL_LOG_LINES_NOT_SHOWN` instead of
  `LOGSQUIRL_LOG_LINES_OK`, and changes neither view, for example under Matches Only in the Table View.

### Bug fixes

10 fixes, among them: a Log File opened while the splash screen shows opens in the start's window instead of
a second one, Go to line in the Table View selects just that row right after a shortcut with Ctrl or Shift, a
disabled icon is clearly dimmer than an enabled one in every Theme, a long command name in the Command
Palette ends with "..." before its category and shortcut, and the capture group marks of a Naming Rule sit
exactly under their characters. Closing Plugin Management while the plugin list is
still loading stops the download cleanly.

The APT and DNF repositories serve 26.12.1, and bzip2 is built from its release tarball.

The complete list is in the release notes on GitHub.
