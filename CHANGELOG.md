# Unreleased

## Bug fixes

- **A named pipe no longer freezes LogSquirl or opens as an empty Log File**:
  Opening something that is not a regular file, such as a named pipe, a
  device, a folder or a shell's `<(command)`, ends with a message that says
  so. `logsquirl_grep` prints it and exits with a non-zero code. To read a
  stream, pipe it into `logsquirl -`. (#1086)

## Documentation

- **LogSquirl is in maintenance mode**: Bugs and vulnerabilities are still
  fixed, as a patch version whenever needed. New features are the exception:
  requests go into the backlog and are always reviewed. Planned releases come
  at most once every three months, and betas only before a planned release.
  The README, the contribution guide, the build guide, the website and the
  feature request form say so. (#1079)
- **The website says what LogSquirl offers as a klogg alternative**: A new
  page, *Coming from klogg*, compares the two, names what LogSquirl does not
  have and tells how to bring highlighters and predefined filters along. The
  home page's title and description say what LogSquirl is.
- **The README shows the differences from klogg openly**: The section is no
  longer folded, lists what the stable releases have today and is linked from
  the top.
- **The security policy names the current stable release again**: 26.12 is the
  supported version. (#1083)

# v27.01.0-beta1 (2026-12-09)

## Changes

- **The Predefined Filters, Highlighters and Value Names dialogs have one
  bar under the group list instead of four rows of buttons**: New, with an
  arrow for *New Team ...* while the Team groups can be changed, Delete,
  Move Up, Move Down and, at the right end, More. More opens a menu with
  *Share with team*, *Copy to my groups*, *Export...* and *Import...*; each
  item is enabled and shown as its button was. Every bar button names its
  action in a tooltip. A right-click on a group offers all of these, and off
  the groups only New and *Import...*. (#1003)
- **The filters, Highlighters and Naming Rules of a group get the same bar**:
  under the list of the selected group's entries sit Add, Remove, Move Up
  and Move Down as icon buttons, each naming the entry it acts on ("Add
  Filter", "Remove Highlighter", "Move Naming Rule Up"). A filter's *Test...*
  is a push button beside its pattern instead of sitting among the list
  buttons. (#1004)
- **Every dialog uses only the four button kinds and one spacing scale**:
  dialogs have 16 px margins, 12 px between groups and 8 px between
  controls. Merge's Move Up / Move Down, Name This Value's Add Row / Remove
  Row and Manage Tab Groups' Rename and Delete are icon buttons in a bar
  under their list; Manage Tab Groups has *Change Color...* in that bar's
  More menu, the same actions in the table's context menu, and Close at the
  bottom right. The Highlighter editor's color buttons read *Text...* and
  *Background...* with the color as their icon. The Plugin dialog's All,
  Installed and Updates are tabs, Close is its one default button, and its
  cards' buttons no longer cut off a longer translation. The chart panel has
  Add, Edit and Remove Series as icon buttons beside the series list, with
  the presets, Export and Import in their More menu, and *Wizard...*,
  *Templates* and *Fit* as plain buttons, so nothing hides in an overflow
  menu any more. The color button of the Chart Wizard and the Chart Series
  dialog shows the color as a swatch. The Dashboard's file links take their
  look from the Theme. (#1005)
- **The Plugin dialog takes its look from the Theme and the font size**: its
  cards, status badges, secondary text and warnings change color at once
  when the Theme is switched with the dialog open. Version, author, license
  and the status line are drawn smaller than the application font and grow
  with it, and a card is exactly as tall as its content. Every badge text
  reaches 4.5:1 on its badge in every Theme, and so do the warnings: Light
  has darker status colors, Dark has dark text on its badges, and Smyck
  Light has dark badges with light text. (#1006)
- **The Command Palette looks like a popup of the Theme**: its frame has the
  popup border, rounded corners and menu fill of the active Theme, its input
  and list draw no frame of their own, a line in the Theme's border color
  sits under the input, and the selected command is highlighted like a menu
  item. A Theme switch recolors an open palette. (#1007)
- **The Regex Lab marks sub-pattern matches in colors of the Theme**: Light
  keeps its four colors, while Dark, High Contrast, Smyck and Smyck Light
  mark matches in colors of their own, each with its text readable at
  4.5:1, in the sample, the numbered slots and the legend. The error text
  takes the Theme's error color, and a Theme switch recolors an open Lab at
  once. (#1008)
- **A new chart series gets its color from the Theme's series palette**:
  every Theme carries ten series colors that show on its chart background,
  instead of one fixed list where some colors hardly showed on a light chart
  and others on a dark one. A series added after n others gets color n,
  starting again after ten. A series keeps the color it was given or that
  you picked: switching the Theme or opening a saved chart under another
  Theme does not change it. (#1009)
- **The docked sidebar has no title row**: its tabs start at the top of the
  dock, and Float and Close are two bar buttons right of the tabs, after the
  tab bar's scroll arrows, so they stay in view however many tabs there
  are. Floating, the sidebar is a window titled "Sidebar"; drag it by its
  title onto the left or the right of the window to dock it there, or click
  Dock or double-click the title to dock it where it was. Close, View >
  Sidebar and the toolbar button stay in step, and the sidebar keeps its
  width. (#1010)
- **Hints, notes and headings have one size everywhere**: hints and notes
  in Options, the chart dialogs, the Plugin dialog and the Command Palette
  are drawn in one smaller size and the same subdued color, and the
  headings of Options, the first start file associations dialog and the
  Welcome dashboard in one larger, semibold size. Both are sized from the
  application font, so they grow with a larger system font, and zooming
  the Log Font leaves every dialog and the sidebar as it is. The Command
  Palette's input is in the application font. (#1012)
- **The Highlighters and Predefined Filters dialogs show three columns side
  by side**: the list of groups on the left, the selected group's name above
  its entries and their bar in the middle, and the selected entry's settings
  in a framed panel on the right, as tall as the dialog. The Highlighter's
  options sit in two equal columns; every field is there and works as
  before. A filter is no longer edited in a table cell: its row shows its
  name and, below it in the Log Font, its pattern, and the panel holds its
  *Name:*, its *Matching Pattern:* with *Test...* beside it, and *Regex*.
  What is typed there shows in the row at once, and Enter in it closes
  nothing. Team and plugin Filter
  Groups that cannot be changed show the panel read-only. (#1013, #1014)
- **The Value Names dialog shows each Naming Rule and Name Table once**:
  instead of three boxes stacked on top of each other, the selected Naming
  Group's Naming Rules (name and regex) and Name Tables (name and row count)
  are two lists with their bars in the middle, and the rule or table
  selected in either is edited in the panel on the right: a rule's *Name:*,
  *Regex:* with a new *Test...* that opens the Regex Lab, the Name Table of
  each capture group and *Template:*; a table's *Name:*, *Keys are
  case-sensitive* and its rows, with Add and Remove in the bar under them
  and *Paste rows*, *Import CSV...* and *Export CSV...* in its More menu;
  *Paste rows* and *Import CSV...* are in the More menu under the Name
  Tables too, where they make a new table while none is selected.
  The preview of a sample Log Line and the group's warnings stay visible
  below either. The rules table with editable cells and the Name Table list
  that renamed a table in place are gone. (#1015)
- **The Naming Rule editor reads as three numbered steps: Find, Look up and
  Show as**: each capture group is marked in the regex in a color of the
  Theme and its Look up row shows the group in the same color, beside its
  Name Table and *Edit table*, which selects that table. The template has
  buttons that insert `{value}` and `{name}` at the cursor and a live
  example of what the first value of the sample Log Line becomes. A rule
  that one of the group's warnings names shows a warning sign with the
  warning as its tooltip, and a Name Table lists under *Used by* the rules
  and capture groups that use it, each a link to the rule. (#1016)
- **The Merge dialog shows each Log File clearly, and dropping several Log
  Files offers to merge them**: each row shows its position among the
  checked files, the name elided in the middle, its folder or kind of
  source, its line count and size; Move Up and Move Down are arrow buttons
  under the list and Alt+Up / Alt+Down, and the button reads "Merge 3 Log
  Files" beside the total lines and size. A drop of two or more files onto
  the window or the Welcome dashboard opens the dialog with the dropped
  files first and checked, and a choice between *Merge* and *Open
  separately*. A dropped compressed file or archive is never merged and
  opens in its own tab. *Offer to merge when several Log Files are dropped*
  in Preferences > File, on by default, turns this off. (#1021)

## Bug fixes

- **Closing Plugin Management while the plugin list is still loading stops
  the download cleanly**: the request for the plugin index, and any release,
  icon or plugin download still running, is aborted before the dialog's
  network connection goes, without an error. Before, the open request was
  torn down at the same time as Qt's network thread, which ThreadSanitizer
  reported as a data race. The tests that show the dialog no longer fetch the
  plugin index from the internet. (#1067)
- **A long command name in the Command Palette ends with "..." before its
  category and shortcut**: it ran under the category badge and through the
  shortcut. It now ends before the leftmost of the two, with the gap that lies
  between them, or at the row's edge in a row with neither. (#1042)
- **A disabled icon is clearly dimmer than an enabled one in every Theme**:
  in a dark Theme a disabled button's white icon stayed almost white, so the
  disabled Delete and Move Up of the Predefined Filters dialog looked like the
  enabled New and Move Down. Every icon is now drawn in the Theme's disabled
  button text color when disabled, as the button's text is. (#1043)
- **A chart template added to a chart with series takes the next colors of
  the series palette**: its series repeated the colors already in use,
  starting at the first. They now get color n after n series, as *Add
  Series* and the wizard do; on an empty chart the level templates keep
  their color per level. (#1045)
- **Enter in a field of the Highlighters dialog no longer closes it**: it
  pressed OK and stored everything changed so far. Enter in the Matching
  Pattern, the color variance, the Highlighter Set's name or a Quick
  Highlighter's name now ends the typing only, as in the Predefined Filters
  and Value Names dialogs. (#1053)
- **The capture group marks of a Naming Rule sit exactly under their
  characters**: they could be one pixel off, and they relied on a hidden Qt
  offset that a Qt update or another style could change. They now cover
  the same columns as a selection of the group, also in a scrolled regex.
  (#1056)
- **Go to line in the Table View selects just that row right after a
  shortcut with Ctrl or Shift**: a Go to line, a plugin's go-to, a Find
  result or Ctrl+Home/End could select no row or every row from the last
  one, because the Table View read the modifiers of the last key pressed.
  (#1054)
- **Enter in the name of a Filter Group or a Naming Group no longer closes
  the dialog**: it pressed OK and stored everything changed so far. Enter in
  the name in Predefined Filters and Value Names now ends the typing only, as
  in the Highlighters dialog; in Value Names it still makes the name unique.
  (#1060)
- **A plugin's go-to reports a Log Line the view in front does not show**:
  with Matches Only in the Table View, a go-to to a Log Line that is no Match
  selected nothing and still returned `LOGSQUIRL_LOG_LINES_OK`, and it moved
  the Filtered View's selection. It now returns the new
  `LOGSQUIRL_LOG_LINES_NOT_SHOWN` and changes neither view. (#1061)
- **A Log File opened while the splash screen shows opens in the start's
  window**: LogSquirl came up with two windows, the Log File in one and
  nothing in the other. A Log File or standard input that arrives during the
  start, from a double-click on macOS or from a second LogSquirl on any
  platform, now waits for the windows of the start and opens in one of them,
  in the order it arrived. (#1063)

## Build and packaging

- **The APT and DNF repositories get 26.12.1**: Publish Packages checked the
  upgrade in Fedora 44 from 26.10.0, which requires the distribution's Qt
  6.11.3 and does not install there, so the whole package site stayed at
  26.10.0. The check now upgrades from the oldest older release that
  installs, and installs the newest when none does.
- **bzip2 comes from its release tarball**: CI jobs without cached third-party
  sources failed when sourceware.org refused a runner the git clone. bzip2
  1.0.8 is now downloaded as its release tarball, checked against its
  SHA-256, with a Debian mirror as fallback. The SBOM keeps naming the same
  commit and tag, and lists the SHA-256 as bzip2's checksum; Renovate
  follows the tarball. (#1058)

## Internal

- **The instruction counts comment no longer reports a fourfold peak heap
  rise by chance**: the session restore benchmark that stops once the current
  tab has loaded counts 1,441,408 or 6,210,216 bytes peak heap for the same
  code, as the other tabs' indexing happens to go. Its allocations and peak
  heap are now marked noisy in the whole table and not listed as a
  difference. (#1049)
- **A test checks that small secondary text follows an application font
  changed at runtime**: an open dialog's hint grows with a larger
  application font, as the Theme's font follower of #1012 makes it. (#1044)
- **Every UI test case starts with no keyboard modifier held down**: a test
  that pressed Ctrl could leave it set for the next one, so a test's outcome
  depended on the random order the cases ran in. (#1062)
- **The Regex Lab's length-bound test no longer stops at the time limit on a
  loaded machine**: it sets its own generous time limit, as it checks only
  the length bound. (#1064)

# v26.12.1 (2026-12-03)

A patch release of 26.12. The deb and rpm packages bring their own Qt, so the
APT and DNF repositories, which kept 26.10.0 when 26.12.0 came out, offer
26.12 to Ubuntu 24.04, Fedora 44 and Oracle Linux 10, and the Homebrew cask,
which stopped at 26.10.0 too, follows again. The Filters tab keeps what you
expand per tab, hides Filter Groups you do not need, and *Uncheck All*
replaces *Select All* and *Deselect All*; every button is one of four kinds
at one height. What 26.12 brings compared to 26.10.0 is summarized at
https://logsquirl.lunicorn-lab.de/news/release-26-12/.

## Changes

- **The Filters tab expands only the Filter Groups with a checked filter, and
  keeps what you expand per tab**: a newly opened Log File, and every tab
  after a restart, shows the groups without a checked filter collapsed.
  Checking a filter in a collapsed group expands it. What you expand or
  collapse in a tab stays so while LogSquirl runs, across tab switches and
  changes to the filter list; while the tab's search has text, every group
  it lists is expanded, and clearing it brings back what was expanded
  before. A *My*, *Team* or *Plugin Filter Groups* heading collapsed by hand
  stays so in its tab only. Before, every group was expanded again on every
  tab switch and every change to the filter list. (#999)
- **Filter Groups can be hidden from the sidebar and shown again**: *Hide
  from sidebar* in a group's context menu in the Filters tab moves it to a
  collapsed *Hidden* section at the bottom, and *Show in sidebar* there puts
  it back. My, Team and plugin groups can all be hidden; it is a setting of
  this user on this machine and changes neither the group nor its Team
  Folder file. Hiding keeps the checks of the group, the search of the tab
  also finds filters of hidden groups, and the Edit dialog still lists
  them. (#1000)
- **Select All is gone from the Filters tab, and Deselect All is now Uncheck
  All**: it clears every check of the tab in front, including filters the
  search hides and those in collapsed or hidden groups, and starts one
  Search. It is enabled only while a filter is checked, and *Restore
  previous selection* in the context menu undoes it. (#1001)
- **Every button is one of four kinds, at one height**: bar buttons, push
  buttons, the default button and split buttons are each styled one way in
  every Theme. Push, default and split buttons, line edits and combo boxes
  are now all 26 px high, so a row of them lines up. A disabled button keeps
  its frame and fill and only dims its text (High Contrast keeps its dashed
  border). A split button such as *New* shows one frame with a thin line
  before its arrow. (#1002)

## Build and packaging

- **The deb and rpm packages bring their own Qt**: like the AppImage, the
  Windows installer and the macOS app, they bundle the Qt LogSquirl is built
  with, so they install on Ubuntu 24.04, Fedora 44 and Oracle Linux 10 whatever
  Qt the distribution has. LogSquirl and its Qt live in `/usr/lib/logsquirl`,
  with `logsquirl` and `logsquirl_grep` linked into `/usr/bin`; the packages
  depend on the system libraries Qt needs instead of the distribution's Qt.
  Before, they required the distribution's Qt in at least the version they were
  built with: Ubuntu 24.04, with Qt 6.4, could not install them from the APT
  repository, and since Qt 6.12.1 neither could Fedora 44, so the APT and DNF
  repositories did not get 26.12.0. The release SBOM lists the Qt of the deb and
  the rpm. (#1034)
- **The Homebrew cask follows the releases again**: CI Release trusts the
  cask before it audits it, which Homebrew 7 requires. With 26.12.0 the
  cask update stopped there, so the cask still offered 26.10.0.

# v26.12.0 (2026-12-01)

The stable release of 26.12, and the first since 26.10.0: there was no stable
26.11. It contains everything from
[26.11.0-beta1](https://github.com/64x-lunicorn/LogSquirl/releases/tag/v26.11.0-beta1),
[26.12.0-beta1](https://github.com/64x-lunicorn/LogSquirl/releases/tag/v26.12.0-beta1),
[26.12.0-beta2](https://github.com/64x-lunicorn/LogSquirl/releases/tag/v26.12.0-beta2)
and [26.12.0-beta3](https://github.com/64x-lunicorn/LogSquirl/releases/tag/v26.12.0-beta3),
whose release notes list those changes, and the changes below, made since
beta3. What 26.12 brings compared to 26.10.0 is summarized at
https://logsquirl.lunicorn-lab.de/news/release-26-12/.

## Changes

- **The Filters tab groups its Filter Groups as the Edit dialog does**: under
  *My Filter Groups*, *Team Filter Groups* and *Plugin Filter Groups*, in that
  order, as in the *Predefined Filters* dialog. A heading has no check, can be
  collapsed like a group, stays collapsed when another tab comes to the front,
  and is left out while it has no groups, or while the
  tab's search hides all of them. Team groups lose their *(Team)* suffix: the
  heading says it. Before, all groups were listed at one level, the plugins'
  before the Team's. (#998)
- **Value Names moved from the sidebar to the context menu and the Tools
  menu**: a *Value Names* submenu, right after *Highlighters* in the context
  menu of the main view, the filtered view and the table view, and next to
  *Highlighters* in the *Tools* menu, holds *Show Value Names* (the tab's own
  switch, in step with *View → Show Value Names*), one check per Naming
  Group with the Team groups last, and *Edit Value Names...*. A check
  changed there reaches every open tab at once and is kept across restarts;
  a group added, imported or shared by the team shows the next time the
  submenu opens. The sidebar's Value Names tab and *View → Value Names Tab*
  are gone. (#997)
- **Add as Predefined Filter... of the Search Line**: the Search Line's
  context menu offers *Add as Predefined Filter...* instead of *Save as
  Filter*, and it opens the dialog a selection in the Text View opens: a
  proposed name, the choice of Filter Group, the Team groups among them, a
  preview in the Log File and *Search with it now*. The pattern is the
  Search Line's, read as its regex button reads it: a regular expression is
  saved as one, and the Predefined Filter finds what the Search found.
  *Save as Filter* put a regular expression into the Default Filter Group as
  plain text, and the filter found something else. The entry is disabled
  while the Search Line is empty. (#982)
- **Add as Predefined Filter... tells what the filter does not keep**: a
  Predefined Filter keeps a name, a pattern and whether it is a regular
  expression, nothing more. Opened from the Search Line, the dialog says so
  below *Regular expression* when *Match case* or *Inverse match* is on: the
  filter matches as the Search it is used in says, and finds the matching
  Log Lines. With *Boolean combining* on and a pattern without Field Terms,
  it says the filter searches for the pattern as one string and will not
  find what the Search Line found; OK stays enabled. Opened for a selection,
  it says nothing of the sort. (#983)
- **Add as Predefined Filter... can also highlight what the filter finds**:
  *Also highlight it*, between the Filter Group and the preview, makes OK
  add a Highlighter with the same pattern too, so that what the filter finds
  is colored while the filter is not searched with. Checked, it shows the
  colors and the choice between the whole Log Line and only the matched text,
  as *Highlight this...* has them, and the Highlighter Set: one of your own, a
  Team Highlighter Set, or a new one of either. A pattern of plain text is escaped for
  the Highlighter, which always reads a regular expression, so that both find
  the same text; the Highlighter is a copy that changing the filter later
  does not change. The preview colors its Log Line as the Highlighter will.
  OK is disabled while the new set has no name or one that is taken, or while
  the pattern has Field Terms, which a Highlighter cannot read. The set is
  activated and colors the Log File at once; a Team Highlighter Set is
  shared with the team. The dialog opens with the check as it was last, and proposes the set
  used last. (#986)
- **Each tab keeps its own checks in the Filters panel**: the Predefined
  Filters checked in the sidebar's Filters panel belong to the tab they were
  checked in, as its Search Line does. A tab brought to the front shows its
  own checks, and the switch runs no Search; a new tab and the dashboard
  show none. The panel held one set of checks for the whole window and kept
  it after a restart: a tab showed filters as checked it never searched
  with, and the next check added them to its Search. Checked filters no
  longer come back after a restart; they will, per tab, with a later
  change. (#984)
- **A tab's filter checks come back after a restart**: the Predefined
  Filters checked in a tab are saved with it in the Session, and the Filters
  panel shows them again once the restored tab is in front, a tab whose Log
  File loads later included. Restoring them runs no Search: the restored
  Search already is what they built. A check whose filter is gone is
  dropped, and one of a Plugin group or Team group is kept until the
  plugins have loaded and the Team Folder has synced, and checked then. A
  Session saved by an older release restores without checks. A refresh of the filter list, after a filter was added or the plugins
  loaded, no longer runs the Search of the tab in front again when none of
  its checked filters changed. (#985)
- **A Naming Group is switched on or off as a whole**: the sidebar's Value
  Names tab lists the Naming Groups only, one check each, the Team groups
  last; a checked group names with all its Naming Rules. Naming Rules can no
  longer be switched off one by one: a rule that was switched off applies
  again while its group is on. The checks of single rules are removed from
  the settings at the first start; the checks of the groups are kept.
  (#993)
- **The context menu of the lines is grouped by what you want to do**: in
  the main view, the filtered view and the table view the entries come in
  blocks, separated from each other: copying the selection and sending it to
  the scratchpad, then the search entries, then *Mark* and *Color labels*,
  then the rules made from the selection (*Add as Predefined Filter...*,
  *Highlight this...*, *Name this value...*), then *Highlighters*, then
  *More*. *Send to scratchpad* and *Replace scratchpad* moved from *More* to
  the top level. (#994)

## Bug fixes

- **The Scratchpad's bar of transformations keeps its height**: in a tall
  sidebar, the bar with *From base64* to *Format xml* no longer grows into a
  wide empty band with its buttons in the middle; the text and the fields
  below take all the height. It came with the splitter of 26.12.0-beta3.
  (#974)
- **Scrolling up by a few lines on Windows**: built with the newer Visual
  Studio compiler, a move up by an odd number of Visual Lines, such as one
  press of the up arrow, left the view where it was. (#980)
- **Exclude from search needs a selection**: in the context menu of the Text
  View, the Filtered View and the Table View, *Exclude from search* is
  disabled unless text within a Log Line is selected, as *Replace search* and
  *Add to search* already were. Before, it was always enabled and did nothing
  without such a selection. (#995)

## Build and packaging

- **Qt 6.12.1**: All packages are built with Qt 6.12.1 instead of 6.11.3, and
  the Windows, macOS and AppImage packages bundle it; the release SBOM names
  it. It fixes CVE-2026-116337 in Qt Network, where a malicious or
  compromised HTTP server could make the downloader or the plugin repository
  run out of memory, and CVE-2026-15037 in Qt XML, which was accepted until
  this upgrade. The vulnerability scan reads the wording of CVE-2026-116337's
  affected versions and no longer reports it as unconfirmed. (#980)
- **The build images no longer install soupsieve**: beautifulsoup4's CSS
  selector engine came in through aqtinstall, which installs Qt into the
  Linux build images and never runs a CSS selector. soupsieve 2.9.2 has two
  denial-of-service advisories (GHSA-4j63-6c4x-wfg4, GHSA-mmhr-3c5m-f64f),
  whose fix needs a newer Python than Ubuntu 22.04 has; the aqtinstall lock
  leaves it out and the images install that lock with `--no-deps`. LogSquirl
  itself never contained it.

## Documentation

- **The website's feature cards name what 26.12 can do**: the landing page's
  Team Folder line names Naming Groups beside Filter Groups and Highlighter
  Sets, *Understand* has a line for Value Names and one for the Table View's
  Sort Order and Column Layout, and *Search fast* one for Field Terms. (#988)
- **The user guide describes what 26.12 changed**: it documents *Show only
  this*, *Restore previous selection* and the double-click of the sidebar's
  Filters and Value Names tabs, and *Add as Predefined Filter...* of the
  Search Line with what the filter does not keep. Add as Predefined Filter
  and Name This Value choose Team and new groups and preview the Log Line;
  *Name this value...* names text values, and *Name 4 in EsimState...* and
  *Rename EsimState 9...* name a further value. The Value Names dialog shows
  the Name Tables first and offers *New Name Table...*. The guide also tells
  how converters claim a file by its content, which plugins are installed and
  loaded, and why the CSV export writes an apostrophe before formula
  characters. It names the settings by the tabs of *Tools →
  Preferences...*, the search settings on the *Search* tab, and says that a
  Session File keeps a tab's Searches and filter checks. (#989)

# v26.12.0-beta3 (2026-11-13)

## Changes

- **The Help menu opens LogSquirl on GitHub and the release notes**: after
  *Documentation...*, *LogSquirl on GitHub* opens the project's page, and
  *What's New in*, followed by the month of the running version (for
  example *What's New in 26.12...*), opens that month's release page on the
  LogSquirl website; a build of your own opens the list of all releases on
  GitHub. Both can be
  given keys in the Shortcuts list. (#932)
- **The Dashboard has a footer with links to the project**: a quiet line at
  the bottom edge of the Dashboard, in the Theme's secondary text color,
  links to LogSquirl on GitHub, to reporting an issue and to the
  documentation. It stays at the bottom when the window is resized. (#933)
- **The Dashboard asks once for a star on GitHub**: after at least two weeks
  and 20 starts of LogSquirl, a line above the Dashboard's footer asks for a
  star on GitHub, with a link to the repository and a close button. Following
  the link or closing the line hides it for good, also after an update. The
  first start and the number of starts are kept in your settings only and are
  never sent anywhere. (#934)
- **Add as Predefined Filter chooses Team and new groups**: the Filter Group
  choice lists your own groups and, with the Team Folder on, the Team groups
  under their own headings, plus *New Filter Group...* and *New Team Filter
  Group...*. A filter added to a Team group is shared with the team on OK,
  with the same question as the Predefined Filters dialog when someone else
  changed the group meanwhile, and the group chosen last is proposed next
  time. (#955)
- **Name This Value chooses its Naming Group like Add as Predefined
  Filter**: it lists your own and, with the Team Folder on, the Team Naming
  Groups, plus *New Naming Group...* and *New Team Naming Group...*; a value
  named into a Team Naming Group is shared with the team, and the group
  chosen last is proposed again. (#956)
- **Name This Value names text values**: *Name this value...* is offered on
  a word, an id such as a UUID, or any selection, not only on a number. The
  proposed rule captures the text up to the separator after it, and the new
  row names exactly that value. (#957)
- **Add as Predefined Filter and Name This Value share one layout**: both
  dialogs show what is added, where it goes, a one-line preview, the warning
  and the buttons in the same order and width. Add as Predefined Filter
  previews how many Log Lines the filter finds and the first one; Name This
  Value shows one row for the value and its name, with *More rows...* for the
  whole Name Table, and previews the Log Line's message with the value
  marked. (#958)
- **Plugins have their menu in the menu bar again**: the *Plugins* menu sits
  between *Favorites* and *Help* and holds everything plugins bring: the
  *Data Sources* submenu (the former *Sources* menu), the items plugins add
  and *Plugin Management...*. In 26.12.0-beta2 it was a submenu of *Tools*.
  A plugin's `menu_path` works as before. (#970)

## Bug fixes

- **The crash handler ends with LogSquirl on macOS**: a process LogSquirl
  started that keeps running, such as the adb server of the Android Logcat
  plugin, no longer keeps LogSquirl's crash handler running after LogSquirl
  has quit; that process's own crashes are left to macOS's crash reporter.
  (#953)
- **Auto-refresh follows each kept Search**: after switching to another kept
  Search, a growing or truncated Log File no longer restarts or continues it
  with the auto-refresh of the Search shown before; each Search keeps its
  own, and a Search you stopped stays stopped. (#954)
- **The group list of the Predefined Filters, Highlighters and Value Names
  dialogs is narrow again**: its buttons wrap onto short rows (New, Delete,
  Move up and Move down; Share with team and Copy to my groups; Export... and
  Import...), so the list no longer needs about 510 px and the selected
  group's side gets the rest of the dialog. (#922)
- **The Value Names dialog keeps its group list visible**: dragging the
  splitter stops at the group list's minimum width, as in the Predefined
  Filters and Highlighters dialogs, instead of hiding the list. (#926)
- **The Value Names tab of the sidebar looks like the Filters tab again**:
  its rows are as tall as those of the Filters tab, and it is built on the
  same sidebar tab module, so the two share their search field, tree and
  buttons. Its search now matches a Naming Rule's name and regex, and shows
  a rule named like its regex by the regex alone, as the Filters tab does.
  (#924)
- **Typing in the Filters tab's search no longer re-sends the checked
  filters**: with filters checked, every key typed into the search field of
  the Filters tab set the Search pattern again from them, moving the focus to
  the Search line and, with the Search run on a change of its pattern,
  starting the Search again. The search only shows other filters now;
  checking or unchecking one still updates the Search at once. (#928)
- **The Scratchpad's text and fields share the width by a splitter**: the
  splitter between the text and the conversion fields (CRC32, File time,
  Dec->Hex, Hex->Dec, Time) gives either side more width, the fields keep the
  width their rows need, and every Scratchpad tab keeps the position until
  LogSquirl is closed. The empty bar with a size grip below is gone; *Copied
  to clipboard* or *Empty transformation* shows as a tooltip at the button.
  The Scratchpad's buttons, field labels, messages and tab names are
  translated. (#925)
- **The Scratchpad's Time and TimeZone labels are translated**: they showed
  English in every language although their translations existed. (#930)
- **The Welcome Dashboard follows a language change**: after switching the
  language in Preferences, its buttons, card titles, empty lists, drop hint,
  footer links and star request are shown in the new language at once,
  without a restart. (#935)
- **The Welcome Dashboard's shortcut line names your keys, in your
  language**: it was a fixed English line. It now names *Open*, *Close*,
  *Find* and *Reload* as their menu entries do, with the key each has in the
  Shortcuts list, in the platform's notation (⌘O on macOS); a command without
  a key is left out. It follows a change of keys in Preferences and a change
  of language at once. (#936)
- **The Command Palette names its entries without mnemonic leftovers**: in
  Chinese it showed a stray *(O)* after a name, and an ampersand written
  `&&` in a menu entry disappeared. It now names its entries as the
  Shortcuts list does, without the mnemonic in any form, with the ampersand
  kept and without the dots of an entry that opens a dialog (*Open* instead
  of *Open...*). (#937)
- **A Highlighter Set or Predefined Filter changed in one window shows in
  every window**: with two windows open, the other window's Highlighters
  menu and Filters panel no longer keep the old state until a restart. (#942)
- **A truncated Log File restarts the Search in front with its own
  pattern**: after switching between Filtered View tabs, a Log File that was
  truncated under an auto-refreshing Search restarted the Search in front
  with the pattern of the tab shown before. Each Search now keeps its own
  pattern. (#941)
- **Stop and Reload are not offered on the Welcome Dashboard**: with no Log
  File in front, the toolbar's Stop and Reload were enabled, and Matches
  Only, Go to timestamp and the time Search Limits kept the state of the tab
  shown last. They are now disabled and unchecked until a Log File is in
  front. (#946)

## Build and packaging

- **The portable packages name their version**: the Windows portable zip and
  the macOS app archive of a release are called, for example,
  `logsquirl-26.12.0-beta3-win-x64-portable.zip` and
  `logsquirl-26.12.0-beta3-arm64.app.tar.gz`, so several downloaded or
  unpacked ones can be told apart. The installer and the DMG keep their
  names, and the website's *Portable ZIP* button opens the release page.
  (#969)

## Internal

- **The Filters tab of the sidebar is built on a shared sidebar tab module**:
  `SidebarTab` lays out the search field, the tree of groups with their
  checks and the Select All, Deselect All and Edit... buttons, and owns the
  search, Show only this and the "(Team)" and plugin names; the Filters tab
  hands it its groups and turns the checks into the Search's filters. It
  lays its rows out again when shown, so rows filled before the tab was
  placed in the sidebar get the Theme's padding. The Value Names tab follows.
  (#923)
- **The Searches of an Open Log File are kept in one Search Set**: it
  decides whether a Search waits for the first load or is held by a restored
  Session, runs them once that load has finished or they are released, and
  hands the Search Policy to each of them. The log data keeps no list of its
  Searches any longer; each one hears of changed Log Lines through a signal
  it connects itself to. (#941)
- **The Session hears the Team Folder and the plugin groups once**: it
  writes each Collection once per Team sync or plugin change and tells every
  window, instead of every window hearing them and writing the same
  Collection again. (#943)
- **A CrawlerWidget is observed through its State only**: its State also
  says how many Log Lines the Log File has, which Log Format was recognized,
  and how many Filtered View tabs there are and which one is in front. The
  getters that repeated the State are gone. A test that needs a Table View
  opens a Log File its Session's Log Format Catalog recognizes, instead of
  planting a Log Format in the widget. (#944)
- **Tests drive a tab's child widgets by their object names**: the Search
  line, Text View, Table View, Filtered Views and chart panel are found as a
  user finds them, not through the tab's private members. (#945)
- **The tab in front decides the window's actions in one function and one
  binding**: `frontTabActions()` works out from the state of the tab in front
  alone (none for the Welcome Dashboard) what the Encoding, Follow, Text
  Wrap, Show Value Names, Matches Only, Export as CSV..., Go to timestamp,
  the time Search Limits, Stop, Reload and the actions that need a Log File
  show, and is tested without a window. A front-tab binding owns the
  connections to that tab and its place in the QuickFind mux. (#946)
- **One rule decides how a changed Encoding takes effect**: which Encoding a
  Log File is shown in, and whether a change indexes it again or only decodes
  its Log Lines again, is one pure function tested without files. (#947)
- **An index job tells which Log Lines it changed**: the Searches are told
  the first changed Log Line from the job's outcome instead of one worked out
  from the job queue's state. One rule, tested without Log Files, says how
  much of a Log File is read to tell whether its Index still fits it (#277,
  #337). (#948)
- **One decision gives the order of the steps that open a Log File**: wait
  for the plugins, show the tab of one already open, convert it by its
  extension, have the converter plugins claim it by its content, decompress
  it, open it. It is tested without a window; the main window only carries
  out its steps. (#949)
- **The window's actions come from one table**: their names, translations
  and shortcuts are set from one table instead of three lists that repeated
  each other. (#950)
- **Every read of Log Lines goes through one Log Line Reader**: the views',
  the Search's, the plugins' and `logsquirl_grep`'s reads apply the rules of a
  read once -- a too-long Log Line, carriage return and byte order mark
  trimming, UTF-8 passed through -- and the reader is tested against bytes in
  memory. Who reads on which thread is unchanged. (#951)
- **The Open Log File tests leave to the Search Set tests what those
  cover**: waiting for the first load, holding and releasing, and making a
  waiting Search current are tested with fake Searches; each is wired once
  end to end. (#952)

# v26.12.0-beta2 (2026-11-06)

## Changes

- **The menu bar is ordered by task, seven menus instead of ten**: the file
  actions (Copy full path, Open containing folder, Open in editor, Clear
  file) are in *File*, the Search Limits in *Edit*, the panels, the sidebar
  and *Encoding* in *View*, and *Highlighters*, the plugins' items with
  *Plugin Management* and *Preferences* in *Tools*; *Favorites*, *Sources* and
  *Help* stay. Every action keeps its shortcut. A plugin's menu path now
  resolves under *Tools → Plugins*; the plugin SDK guide says so. (#892)
- **The context menu of the lines is shorter**: right-clicking the lines of
  the Text View, the Filtered View or the Table View shows what you do with
  the selection first (Copy, Copy as shown, the search entries, Mark), then
  Highlighters and Color labels, and keeps the rarely used entries
  (scratchpad, Find next and previous, search limits, Save to file, Export as
  CSV, Save splitter position and more) under *More*; plugin items stay at
  the end. (#894)
- **Filter Groups, Highlighter Sets and Naming Groups share one group list**:
  the Predefined Filters, Highlighters and Value Names dialogs list the
  user's own, the Team and the Plugin groups as sections of one list, with
  the same buttons (New, Delete, Move, Share with team, Copy to my groups,
  Export..., Import...) named for the kind of group. Deleting a Team group
  asks first, as before. (#893)
- **The Preferences dialog fits on a laptop screen**: it opens at a height
  that fits a 1366 x 768 screen, every tab scrolls when its content is taller
  than the dialog, and the *Search options* on the General tab show one
  setting per row with labelled color buttons. (#888)
- **Show only this in the sidebar is visible and can be undone**: the
  Filters and Value Names tabs offer *Show only this* and *Restore previous
  selection* in the context menu of a filter or Naming Rule, and their tool
  tips name the double-click that shows only one. (#889)
- **A value is named from its Log Line**: select a value in the Text View or
  a Filtered View, or right-click on it, and choose *Name this value...*. A
  compact dialog proposes a Naming Rule with the value as its capture group
  (`EsimState=9` gives `EsimState=(\d+)`), a Name Table named after the text
  before the value with the value entered as a key, the template
  `{name} ({value})` and a Naming Group; all can be edited, and a preview
  shows the Log Line as it will look, warning when the regex does not match
  it. OK adds the rule and the table to the group and turns *Show Value
  Names* on in the tab. (#883)
- **The Value Names dialog shows its parts in the order they are filled
  in**: the Name Tables come before the Naming Rules; the selected Name Table
  has a name field, and a new one is called *Name Table 1*, *Name Table 2*,
  ... with its name field focused; the selected rule's name, regex and
  template have fields of their own; every column of the rules can be
  resized and *Template* shows `{name}({value})` in full; the capture groups
  say their Name Table is a choice, and *Keys are case-sensitive* is no
  longer cut off. (#884)
- **Merge Log Files, Export as CSV and the Sidebar are in the menu bar**:
  *File → Merge Log Files...* opens the Merge dialog of the tab bar, *File →
  Export as CSV...* exports the current tab as its context menu does, and
  *View → Sidebar* is checked while the sidebar shows, like the toolbar
  button. All three can be given keys in the Shortcuts list. (#890)
- **The Highlighters dialog shows the Highlighter list beside its form**:
  below the set name, a set's Highlighters are listed on the left and the
  selected Highlighter's fields on the right, instead of stacked under each
  other, and both fit the dialog without scrolling. (#895)
- **Preferences has one Search tab**: every search and indexing setting,
  split between General and Advanced before, is on the new *Search* tab, and
  the View tab's *Miscellaneous* box is gone: the context lines join the
  search options, the ANSI color sequences the *Text* group and fast
  scrolling a new *Scrolling* group. (#899)
- **A further value of a Naming Rule is named from its Log Line**: on a
  value an existing Naming Rule captures, the context menu of the Text View
  and the Filtered View offers *Name 4 in EsimState...*, and on a Named
  Value *Rename EsimState 9...*; both open the compact dialog on that rule's
  Name Table, and OK adds or changes the row there instead of creating a new
  rule. A Team group's rule shows the entry disabled and says why. (#885)
- **A Name Table is created from a capture group's choice**: in the Value
  Names dialog the Name Table choice of each capture group ends with *New
  Name Table...*, which creates a table named after the capture group
  (`(?<state>\d+)` gives `state`), assigns it and selects it, so its rows can
  be filled in at once. (#886)
- **Highlight this... turns a selection into a Highlighter**: the context
  menu of the Text View and the Filtered View offers *Highlight this...* for
  a selection; a compact dialog proposes the selected text, escaped, as the
  pattern, lets you pick the colors, the whole line or only the match and
  the Highlighter Set (the active one, or a new one), and previews the Log
  Line; OK adds the Highlighter and the views recolor at once. (#896)
- **The Highlighters dialog names a new set New Highlighter Set**: the
  default name is translated and spelled as everywhere else, and the set
  list's buttons and the Highlighter list's buttons no longer share a
  tooltip. (#887)
- **Menu entries are named one way**: the menu bar and the tab bar menu use
  title case and three dots for every entry that opens a dialog, each
  command in the Shortcuts list is named as in its menu (*Go to Line*
  instead of *Jump to line*), the Sources menu and the Highlighters and
  Plugins submenus have a mnemonic, and the Predefined Filters editor says
  *Filter Group* instead of filter set. (#891)
- **A selection becomes a Predefined Filter**: the context menu of the Text
  View and the Filtered View offers *Add as Predefined Filter...* for text
  selected in a Log Line; a compact dialog proposes a name no filter of the
  group has and the selection as the pattern, as plain text, so the filter
  finds it with *Use regex* on or off (*Regular expression* turns it into
  the escaped regex), adds it to the Default Filter Group or another of
  yours, and can search with it at once. (#897)
- **A number becomes a chart series**: select a number in the Text View or
  the Filtered View and choose *More → Chart this value...*; the Chart
  Series dialog proposes a pattern that captures the number in Log Lines
  like this one, taking any earlier number it includes as any number, and
  the word before it as the series name; OK adds the series and shows the
  Chart Panel, Cancel leaves it as it was. *+ Add Series* starts a series in
  the next color of the palette. (#898)

## Bug fixes

- **OK in Preferences keeps the default shortcuts**: pressing OK or Apply no
  longer stores every shortcut, which gave menu actions empty extra
  shortcuts, dropped a third default key (Copy on macOS) and kept later
  changes of the default shortcuts from taking effect. Shortcuts stored this
  way by an earlier version are cleaned up on the next OK. (#906)
- **Closing the Value Names dialog with a name field in focus**: it no
  longer finishes that field's editing after the dialog's groups are gone,
  which read freed memory. (#908)
- **Searching the Filters tab keeps the checks**: the filters the search
  hides keep their check and stay active, and come back checked when the
  search is cleared. (#901)
- **A Highlighter added to a set that has colored lines colors at once**: a
  Highlighter Set no longer keeps the pattern it compiled before the
  Highlighter was added, which ignored the new one and read past the end of
  its match results. (#910)
- **The context menu of the lines is translated**: the entries of the Text
  View, Filtered View and Table View context menu (Copy, Mark, More, the
  search entries and the rest) showed English in every language, because
  their strings never reached the translation files. (#911)
- **Every menu follows a language change**: the Plugins, Sources and
  Encoding menus, *File → Open Recent*, *Manage Tab Groups...*, *Plugin
  Management...*, the *None* entry of Highlighters and the empty Sources menu
  kept the previous language until a restart; the Encoding families and the
  *Auto* encoding in Preferences are translated now. (#913, #915)
- **Refreshing the Filters panel keeps the Search pattern**: OK in the
  Predefined Filters editor, or any other refresh of the panel with no
  filter checked, cleared the pattern in the Search Line. (#914)
- **The Encoding menu is no longer leaked**: it is deleted with its
  window. (#916)

## Build and packaging

- **LogSquirl builds with Qt 6.12**: it no longer uses `Q_OS_MAC` and the
  `QDragEnterEvent` constructor taking a `QPoint`, which Qt 6.12 deprecates.
  (#900)

## Internal

- **Instruction counts and Benchmarks build the after side's dialogs**: moc
  and uic run in a build of their own before the code, so a pull request that
  changes a `.ui` file no longer links objects built against the before side's
  header, which failed the link with an ODR error. (#909)
- **The Ubuntu build images update their base packages**: they run
  `apt-get upgrade`, as the Fedora and Oracle images run `dnf update`, so a
  refresh no longer keeps the base image's apt 2.4.14 (CVE-2026-109518). The
  vulnerability scan reads "Affected status is unknown for versions before
  Qt X" like "Affected status unknown before Qt X" and no longer reports Qt
  6.11.3 as possibly affected by CVE-2026-107479, which it fixes. (#919)

## Documentation

- **The user guide lists Name this value...** among the top-level entries
  of the context menu. (#917)

# v26.12.0-beta1 (2026-11-02)

## Changes

- **LogSquirl refuses a plugin built against a Qt it cannot serve**: a
  plugin's manifest may name the Qt it was built against in the new optional
  field `qt_version` (`"6.8"`). A plugin built against a newer Qt 6 minor than
  the one LogSquirl runs on, or against another Qt major, is not loaded, and
  its card in Plugin Management says why, instead of the plugin failing on a
  missing symbol or crashing inside a widget. A plugin without the field loads
  as before; a `qt_version` that is not `major.minor` makes the manifest
  invalid. The plugin SDK guide says when to set it and how to let CMake write
  it. (#862)
- **A plugin learns which text encoding LogSquirl reads a log file in**: the
  new host function `get_log_file_encoding` returns the encoding of the tab in
  front's log file, or of an open log file the plugin names by path, by its
  IANA name (`UTF-8`, `UTF-16LE`, `windows-1252`, ...): the one chosen in the
  *Encoding* menu, else the one detected, a UTF-16 file without a byte order
  mark included. `register_encoding_callback` tells a plugin whenever a log
  file is read in another encoding, chosen by the user or detected by a load.
  A plugin that reads the file itself reads it as the views show it, with the
  same line numbers. Plugins detect both with `LOGSQUIRL_HOST_API_HAS`, like
  the 26.11 functions; older plugins are unaffected. The plugin SDK guide and
  its example plugin show them. (#803)
- **A search narrows by column with field terms, and the table view shows
  Matches Only**: in the logical combination a sub-pattern written
  `Protocol:"DNS"` matches the text of that field of the tab's log format
  alone, not the whole line; it is read as the *Use regex* and *Match case*
  buttons say, matches anywhere in the field, and combines with plain
  sub-patterns and `not(...)`. A line the log format does not parse has no
  fields and matches no field term. A field the log format lacks, or a field
  term in a tab without a recognized log format, is a pattern error in the
  search line naming the field. Field terms work in Predefined Filters and in
  the Regex Lab, which lists them with their field and marks what they
  matched in the field. The table view's cell menu offers *Search this value
  in <column>*, which appends the field term and runs the search. *Matches
  Only* in the *View* menu and the header menu narrows the table to the rows
  of the current search's matches; it follows the search, composes with the
  sort order and turns off when the search is cleared. A search without field
  terms runs as fast as before; the benchmark mode's `search` scenario gets
  the options `logical` and `format` and two Budgets for field term Searches
  (ADR 0018). (#798)
- **A converter plugin runs in the background with progress and Cancel**:
  opening a file a converter plugin handles no longer freezes the window
  while it converts. A conversion that takes a while shows a non-modal
  progress dialog beside the window, named after the file and the plugin,
  with a *Cancel* button; cancelling opens no tab, and a failed conversion
  says which plugin could not convert which file instead of opening the raw
  file. A plugin converts one file at a time, files for different plugins
  convert at the same time, and disabling a plugin cancels its conversions.
  For plugin authors: the new optional entry point
  `logsquirl_converter_convert_ex` gets a `LogSquirlConvertControl` to report
  progress and poll for cancellation, both convert entry points run on a host
  worker thread, and any plugin exporting the converter entry points converts,
  whatever its manifest `type`. (#795)
- **The Table View sorts its Rows by a column (Sort Order)**: a click on a
  column header sorts the Rows by that column, a second click the other way
  round, a third restores Log Line order; the header shows the indicator.
  Fields the Log Format declares `integer` or `float` sort by number, the
  timestamp field by its Timestamp, the Δt column by its duration, every
  other field by its text ignoring case; ties keep Log Line order and Rows
  without a value come last in both directions. The sort reads the column
  off the UI thread, the header showing its progress; a second click or Esc
  stops it and keeps the previous order. A Row stays its Log Line: the
  selection, Marks, Matches, Go to line, Go to timestamp and QuickFind land
  on the same Log Lines, and `[` and `]` go to the previous and next Mark up
  and down the sorted table. *Copy* and the CSV export's *Selected rows*
  follow the order shown. A followed Log File keeps its Sort Order, appended
  Log Lines merged in at their place and follow sticking to the last Row; a
  reload or truncation sorts again. The Sort Order lives with the tab: it is
  not saved per Log Format, in the Session or in the Column Layout, and
  hiding the sorted column keeps it. The benchmark mode's new `sort` scenario
  times a sort of the 100 MB scroll Log File by a text, a numeric and a
  timestamp column, with Budgets proposed in ADR 0018. (#797)
- **A log file too short to be recognized is recognized as it grows**: while
  a file has fewer than 50 lines and no log format matched them,
  auto-detection runs again after each load that brings more lines,
  until a format is recognized or 50 lines have been seen. A file opened with
  only a header line shows its table view once its first log lines arrive. A
  recognized format stays as before; a file whose first 50 lines matched
  nothing is not matched again until it is reloaded or truncated. (#794)
- **The Table View hides and reorders its columns, kept per Log Format (Column
  Layout)**: the header's context menu lists every column with a check mark,
  the Δt column among them; unchecking hides a column, checking shows it
  again, and one column always stays shown. A column header dragged to
  another place moves the column, and *Reset columns* restores the Log
  Format's order, shows every column and drops the saved widths. Which columns
  are shown, in which order and how wide is kept per Log Format beside the
  widths and applied to every Log File of that Log Format, also after a
  restart; a Log Format whose columns changed gets the defaults. A Row is
  unchanged by its layout: *Copy* copies every cell, a Row stays a Match or
  Mark when the matched text sits in a hidden column, and *Count values*
  counts the field of the column clicked. The *Export as CSV* dialog of the
  Table View and of the Filtered View lists the columns in the shown order
  with the hidden ones unchecked. (#792)

- **A plugin ships Log Formats**: a plugin names Log Format files in its
  manifest (`"formats": ["formats/tcpdump_log.json"]`), and they are part of
  the Log Format Catalog while the plugin is enabled in Plugin Management,
  loaded or not. The Catalog reads the built-in formats, then the enabled
  plugins', then your formats folder, and the later one wins by name; between
  two plugins shipping one format, the plugin whose id sorts first wins and
  the log says so. A format file that cannot be read is skipped, the plugin
  still loads, and its card in Plugin Management shows what was wrong. The
  Options dialog's Log Formats page gets a *Source* column reading
  *Built-in*, *User* or the plugin's name. A file opened before the plugins
  were discovered keeps the format it was recognized with until it is
  reloaded. (#793)

- **Next and previous Match**: `}` jumps to the next matching line and `{` to
  the previous one, in the text view, the filtered view and the table view,
  where they move by the rows shown, sorted or not. They skip marks and
  context lines that are no match; the keys can be changed in the shortcut
  settings.
- **A Log Line whose tab expansion is cut says so**: a Log Line whose tabs
  would expand past the maximum expanded length of a million columns is shown
  cut there, with its last columns reading `LOGSQUIRL WARNING: tab expansion
  cut here` instead of being truncated silently, the way a line too long to
  read reads as a warning. Ordinary Log Lines expand as before. (#848)
- **A plugin removes the menu items it added, and the strings LogSquirl hands
  a plugin stay valid**: the new host function `register_menu_action_ex` adds
  a Plugins menu item as `register_menu_action` does and returns its id, and
  `unregister_menu_action` removes that item from every window again, along
  with a submenu nothing is left in; a click still pending when it is removed
  no longer reaches the plugin. The path `get_active_file_path` returns now
  stays valid until the same plugin asks again, instead of being overwritten
  when any other plugin asks. The plugin SDK guide states, for every host
  function, whether a second registration replaces or adds and how it is
  removed, and how long a returned string lives. Plugins detect both functions
  with `LOGSQUIRL_HOST_API_HAS`; older plugins are unaffected. (#857)
- **A data source plugin learns when its stream starts and stops**: the
  optional `logsquirl_datasource_start` runs before the stream counts as
  started and may refuse or cancel it, and `logsquirl_datasource_stop` runs
  once for every stream it let run, before the stream ends, also when the
  plugin is unloaded or LogSquirl quits. A plugin tells such a host by
  `LOGSQUIRL_HOST_CALLS_DATASOURCE_START`. (#855)
- **A plugin reads the Log Lines of any Open Log File, on any thread, and hears
  when they change**: the new host functions `get_log_line_count` and
  `get_log_lines` count and read the Log Lines of a Log File open in any tab of
  any window, named by its path, numbered as the views number them and decoded
  as they show them, a converted or decompressed Log File included; one call
  returns at most 1000 lines or 1 MiB, and says when there are more. Both may
  be called on a thread of the plugin's own and never wait for the user
  interface; a tab closed during a read answers that there is no Log File.
  `register_log_lines_callback` tells a plugin when Log Lines were appended, or
  when the Log File was replaced: reloaded, truncated, or read in another
  Encoding. Plugins detect them with `LOGSQUIRL_HOST_API_HAS`; older plugins
  are unaffected. The plugin SDK guide and its example plugin show them.
  (#858)
- **A plugin adds items to the context menu of the Log Lines**: the new host
  function `register_context_menu_action` adds an item below a separator at
  the end of the context menu of the Text View, the Table View and the
  Filtered View, in every tab of every window, optionally in submenus, and
  returns its id; `unregister_context_menu_action` removes it again. When the
  user chooses it, the plugin is told the Log File, the view, the numbers of
  the selected lines as the Log File numbers them (at most 1000, and how many
  were selected) and any word selected within a line or table cell; a
  right-click outside the selection selects the line under the pointer first.
  Plugins detect both with `LOGSQUIRL_HOST_API_HAS`; older plugins are
  unaffected. The plugin SDK guide and its example plugin show them. (#859)
- **A plugin sets, removes and reads Marks**: the new host functions
  `add_marks` and `remove_marks` mark and unmark Log Lines of an Open Log File,
  named by its path, in every tab that shows it; they may be called from any
  thread, take at most 10000 lines per call and skip lines past the end.
  `get_marks` reads the Marks of the Log File on the user interface thread. A
  Mark a plugin sets is an ordinary Mark: the bullet margin shows it, Next
  Mark visits it and the Session keeps it. Plugins detect the functions with
  `LOGSQUIRL_HOST_API_HAS`; older plugins are unaffected. (#866)
- **A plugin reads the fields of Log Lines as the Table View shows them**: the
  new host functions `get_log_format_fields` and `get_log_line_fields` name
  the Log Format of an Open Log File, by its path, with its fields in the
  order of the Table View's columns, and read the field values of up to 1000
  Log Lines per call, UTF-8 with their lengths, on any thread. A Log Line the
  Log Format does not parse is marked and has no fields; a Log File without a
  Log Format answers `LOGSQUIRL_LOG_LINES_NO_LOG_FORMAT`. When Format
  Recognition finds another Log Format for a Log File, the log lines callback
  reports `LOGSQUIRL_LOG_LINES_REPLACED`. The plugin SDK guide and its example
  plugin show how. (#867)
- **A converter plugin claims a file by its content**: a converter may export
  the optional `logsquirl_converter_claims`, which is handed the path and the
  first 4096 bytes of a file no converter's extensions match, and returns
  whether it converts the file: a `.log`, `.bin` or extensionless capture
  included, and a compressed file by its own head, before it is decompressed.
  The converters are asked on a worker thread, one after the other by plugin
  id, and the first that claims the file converts it in the background as for
  an extension; the window stays in use meanwhile, and a file none claims
  opens as before. When two converters list the same extension, the one with
  the smallest plugin id converts the file, and an extension always wins over
  a claim by content. Without a converter that exports the check, opening a
  file is unchanged; older plugins are unaffected. The plugin SDK guide shows
  how. (#861)
- **A plugin ships Predefined Filters and Highlighter Sets**: the manifest
  keys `predefined_filters` and `highlighter_sets` name files as the dialogs
  export them, and LogSquirl lists them next to your own with the plugin as
  Source, read-only and never saved with your settings; disabling the plugin
  removes them. The plugin SDK guide shows how. (#865)

## Security

- **Archive extraction stays in its folder**: a member of a compressed Log File
  or a downloaded Plugin archive never writes outside the extraction folder, a
  symbolic link entry is skipped, and a member that is a link is not opened.
  (#815)
- **Decompression budget**: a compressed Log File or an archive is decompressed
  to at most 16 GiB by default, set under Preferences > File > Archives; one
  that would expand past it is not opened and the message names the limit, and
  the tar reader no longer copies a whole tarball into a temporary file first.
  (#816)
- **Plugin downloads are verified**: a plugin is installed only when its catalog
  entry carries a well-formed SHA-256 the downloaded archive matches, and every
  catalog, release and icon URL must be https; an entry that fails either is
  listed as not installable with the reason. (#817, #818)
- **A plugin id is a plain name, never a path**: an id from the plugin catalog
  or a plugin manifest is accepted only when it consists of letters, digits,
  dots, dashes and underscores and does not start with a dot; any other entry is
  skipped with a warning, and an install, its backup and their removal only ever
  touch a folder directly in the user plugin folder. (#819)
- **Disabling every plugin stays disabled**: the first start enables the
  discovered plugins once; from then on a user who disabled them all finds none
  loaded at the next start, and a plugin that appears in the plugin folder later
  is listed but not loaded until it is enabled. (#820)
- **Streaming plugin shut down before its stream ends**: disabling or unloading
  a data source plugin, stopping its stream, or closing LogSquirl while its
  lines arrive first shuts the plugin down and waits for it, then ends the
  stream; a push meanwhile finds a live stream, never a freed one. (#821)
- **Open containing folder is safe for any file name**: a Log File is revealed
  in Finder through open -R and in Explorer by its absolute path under the
  system folder; its path is passed as an argument, never composed into script
  or command text. (#822)
- **Programs start by their absolute path**: Git for the Team Folder and the
  shell for Open Command Output are looked up on the PATH, or under the Windows
  system folder for cmd.exe, and never in the working directory or the
  application folder, so a program planted beside a Log File is not run. (#823)
- **A corrupted Index Cache entry is dropped, never served**: an Index Cache
  entry whose content was edited or damaged on disk is found out by a digest and
  by checking every line position before it is used; it is deleted and the Log
  File indexed again, and reading Log Lines over a bad Index shows warnings
  instead of ending the application. Entries written before this version are
  indexed again once. (#824)
- **An overlong Log Line is bounded everywhere it is read**: a Log Line of a
  gibibyte or more costs no more than its line feed when the view paints it, the
  Filtered View reads it or a Search runs over it, and reads as the too-long
  warning; a Search's block is bounded by bytes (64 MiB) as well as by lines;
  tab expansion and the decoder's length cannot overflow or abort within the
  allowed line length. (#825)
- **Long and pathological Log Lines no longer stall the views**: Format
  Recognition, the Table View's field extraction, Timestamp reading and Quick
  Find cap a Log Line at a million characters like the Highlighters, Format
  Recognition runs within a time budget, a Row the regex engine gave up on says
  so instead of showing as not matching, and Quick Find reports the Log Lines
  the engine gave up on. (#826)
- **Single instance on shared hosts**: the lock and socket that keep LogSquirl a
  single instance live in a folder only the user can reach (the runtime folder
  on Linux, the user's temporary folder on macOS), and when nothing answers for
  a held lock LogSquirl opens a window of its own instead of handing its Log
  Files to whoever listens. (#827)
- **Update notice shows feed strings as text**: the version name and changelog
  entries from the update feed are shown as plain text, so the only link in the
  notice is the validated release page; the feed request times out after 30
  seconds and a reply larger than 1 MiB is discarded. (#828)
- **Debug log and merged Log File are private**: the log written with logging
  enabled goes to `logs` under the application data (beside the executable in a
  portable run), readable by the user alone, and a merged Log File is written
  into the window's own temporary folder, never the shared temporary folder.
  (#829)
- **Plain text everywhere untrusted text shows**: a file name, a Log Line, a
  Named Value, an archive member or a plugin catalog string shown in a label, a
  tool tip or a message box reads literally; markup in it never changes the
  layout, hides content or inserts an image. (#830)
- **CSV export neutralises formula characters**: a field starting with =, +, -
  or @, or with a tab or carriage return and one of those, is written with an
  apostrophe before it so a spreadsheet shows it as text instead of running it;
  the export dialog says so. A negative number like -5 gets the apostrophe too.
  (#831)
- **A Search job never outlives its Log File**: a Search whose block read
  outlasts the Background Run's shutdown timeout (a hung network mount) holds
  what it reads and writes through shared handles, so closing the tab meanwhile
  no longer leaves it on freed memory. (#832)

## Bug fixes

- **A plugin opens a file from any thread**: `open_file` called from a
  plugin's worker thread now opens the file on the UI thread once its event
  loop turns, instead of opening a tab off the UI thread, and a call a plugin
  queued before it was unloaded is dropped. `get_active_file_path` is UI-thread
  only, like `open_regex_lab`, `go_to_log_line` and `get_selected_log_lines`:
  called elsewhere it logs a warning and answers an empty string, as without a
  file. The plugin SDK guide and the header state the same thread rules. (#796)
- **A plugin hears the Regex Lab answer that came while it was being
  disabled**: a Regex Lab the user applied or cancelled while the
  plugin's disabling waited for one of its calls to return, no longer loses its
  answer when the plugin is enabled again before that call returns; the plugin
  gets the answer right after, exactly once and in the order the answers
  came. A plugin that is disabled after all still gets no call after
  its shutdown. (#801)
- **A UTF-16 log file no longer breaks a line inside two characters**: a
  `0x0A` or `0x09` byte that is the high byte of one code unit and, with the
  zero byte next to it, straddles two characters (U+0A00 followed by U+0100 in
  UTF-16LE, say) no longer counts as a line feed or a tab. Lines break only at
  whole line feed code units, in UTF-16LE and UTF-16BE alike, so line numbers
  and line text match the file; UTF-8 and single-byte files index as before.
  A UTF-16 or UTF-32 file whose index an earlier version cached is indexed
  once more; the cached indexes of other files are kept. (#804)

- **Sentry log messages**: the crash handler's logger for Sentry's own messages
  fills the placeholders before logging, instead of handing the argument list to
  Qt's variadic logger. (#833)
- **A tar.zst or tar.lz4 archive extracts its members whole**: the tar reader
  can now seek over the zstd and lz4 decompressors as it does over gzip, so such
  archives no longer parse an entry's data as headers. (#838)
- **Plugin card button recovers after a failed install**: when installing or
  updating a Plugin from the repository fails, for any reason, the card's
  Install or Update button is usable again right away instead of staying
  disabled as "Installing..." until the dialog is reopened. (#839)
- **Single instance from a deep temporary folder**: the single-instance socket
  is placed where its path fits the platform's limit (104 bytes on macOS, 108 on
  Linux), falling back to an owner-only folder under /tmp and, as a last resort,
  a socket name without the login session id, so a second LogSquirl still hands
  its Log Files over instead of opening a window of its own; the lock file
  follows, and the log names the folder when it is not the first choice. (#841)
- **A failed plugin install leaves no archive behind**: when installing a
  Plugin from the repository fails after the download, or the install is
  refused, the downloaded archive goes from the plugin folder as it does after
  a successful install, so the folder holds no archive of that attempt. (#842)
- **A data source's end of stream is heard on the host's thread**: when a
  Plugin ends its own stream by signalling end of stream, the rest of the
  application hears that the data source stopped on the plugin host's thread,
  as it does whenever a data source stops, whichever thread the Plugin signals
  from; an end signalled by a Plugin unloaded meanwhile is dropped. (#843)
- **logsquirl -v ends cleanly**: printing the version ends the application
  the way a normal quit does, so the single-instance lock file and socket of
  that run go with it instead of staying in the user's folder until a later
  start recovers them; the version and the exit code are as before, and the
  build's smoke test checks that nothing is left behind. (#844)
- **Every read of a log file checks its seek**: a sparse read for the filtered
  view and the read of the selected lines' prefixes no longer read from
  wherever the file stands when seeking to a Log Line fails; the Log Lines
  concerned read as the file-read-failed warning instead of another line's
  bytes. An Index Cache entry that is refused while loading leaves no
  half-filled line positions behind. (#845)
- **Quick Find's notices are translated**: the notices Quick Find shows when
  it reaches the end or the beginning of the log file, including what they say
  of the Log Lines the regex engine gave up on, read in the chosen language
  like the Search Line's notices. (#846)
- **A file picked from an extraction folder opens only as a regular file**:
  a file the user picks in the file dialog from an archive's extraction folder
  opens only when it is a regular file inside that folder, with the check a
  member chosen by name gets; a link planted there is refused and logged, so
  the file it leads to never opens. A file picked beside the folder opens as
  a log file of its own, as before. (#847)
- **A plugin that registers or removes its active-file or encoding callback
  from a worker thread no longer races with the notifications**: each one
  calls the callback with its own user data, and none comes after it is
  removed. (#869)
- **Two menu items of one plugin with the same label in different submenus
  both show**: before, the second, such as Report > Export next to Tools >
  Export, was dropped without notice. `register_menu_action_ex` now refuses an
  item only when its menu path and label both match one the plugin already
  has. (#870)
- **A data source plugin that ends its own stream can be started again**: it
  is stopped like any other data source (it is told through
  `logsquirl_datasource_stop`), its tab keeps the captured lines, and the user
  can start it again from the Sources menu, which opens a new tab. (#871)
- **The Highlighters dialog no longer crashes when it is closed with OK**
  while one of your own Highlighter Sets is selected. (#872)
- **The Predefined Filters dialog no longer reaches into itself after it is
  gone**: selecting, removing or moving a group right before the dialog closes
  queued work that ran on the destroyed dialog once the event loop turned. That
  work is now dropped with the dialog, as is the main window's minimize to tray
  and the focus of the switch to file dialog. (#875)

## Build and packaging

- **The fuzzers and the CodeQL analysis take Qt from the build image**: the
  ClusterFuzzLite image copies Qt out of the Ubuntu 24.04 build image and the
  CodeQL C++ job copies it onto the runner, both from the image of the
  checkout's docker/ files, verified by signature and pulled by digest like
  every Linux build, instead of downloading Qt from download.qt.io, which
  failed both jobs while Qt 6.11.3 was republished without its checksums; a
  change to that image's inputs now runs the fuzzers too. (#850)
- **The build images trust no compromised emSign certificate**: the Linux
  build images and the fuzzing image install certifi 2026.10.19 next to
  aqtinstall, which downloads Qt into them, instead of 2026.7.22. The older
  certifi trusted the emSign ECC Root CA - G3, and eight intermediate
  certificates below it have compromised private keys (GHSA-6q48-6c7w-9gw2).
  LogSquirl itself does not use certifi.
- **Current sentry-native and KArchive**: the crash reporter is sentry-native
  0.17.4 with its crashpad, and archives are read by KDE's KArchive 6.31.0 built
  from source with zlib 1.3.2, bzip2 1.0.8 and xz 5.8.4, in place of the 2022
  klogg_karchive fork and its bundled copies. (#834)
- **The macOS main executable alone disables library validation**: the release
  signs `logsquirl` and the app bundle with
  `packaging/osx/entitlements-app.plist`, the one file carrying
  `com.apple.security.cs.disable-library-validation`, because it is the process
  that loads Plugins from the user plugin directory; the Qt frameworks, the
  bundled dylibs and Qt plug-ins and the helpers are signed with the hardened
  runtime and no entitlement, and the signing step fails when the entitlement is
  missing on the main executable or present anywhere else. (#835)

## Internal

- **The single-instance hand-over tests run on Windows too**: the two unit
  tests in which a secondary instance hands its message to a primary instance
  in the same process now send from a thread of their own while the test runs
  the event loop. On Windows Qt's named pipe has no buffer, so the send waited
  for a read in its own thread and timed out with NotSent; the connect, which
  the tests were skipped for, always succeeded. A failed connect attempt of a
  secondary instance is now logged once per kind of error. (#849)
- **The vulnerability scan reads Qt's newest advisory wording**: an affected
  versions text that adds "Affected status unknown before Qt X" counts those
  versions as affected, and a range narrowed to "(64-bit platforms only)" is
  read for every platform; the scan no longer reports Qt 6.11.3 as possibly
  affected by CVE-2026-16762, CVE-2026-105946 and CVE-2026-107157, which it
  fixes. `vuln-ignore.yml` accepts zlib's CVE-2026-76844 and CVE-2026-85091,
  which are in the gzopen() file API LogSquirl does not build, and
  OSV-2022-1174, a 2022 liblzma crash OSV files under KArchive. The build
  images install brotli 1.2.1 and brotlicffi 1.2.1.0 with aqtinstall
  (PYSEC-2026-4322, PYSEC-2026-4323).

## Documentation

- **Security policy**: SECURITY.md names 26.10 as the supported release, and the
  unused appimage-builder recipe with plain http package sources at the repo
  root is gone; the AppImage is built by
  packaging/linux/appimage/generate_appimage.sh as before. (#836)

# v26.11.0-beta1 (2026-10-09)

## Changes

- **Values in a Log Line are shown with names from Name Tables (Value
  Names)**: a Naming Rule picks the values of a Log Line by the capture groups
  of its regex and looks each up in a Name Table, and the main view and the
  filtered view show `BAP << ECU 0x15` as `BAP << ECU Beispiel(0x15)`. The Log
  File is never changed, the Table View shows the raw text, and search,
  filters, QuickFind and highlighters match the raw text -- a match inside a
  value covers its whole name. A named value is underlined with fine dots and
  its tooltip tells the table, rule and group the name came from. *View → Show
  Value Names* (`Ctrl+Shift+N`) shows or hides them per tab, starting from the
  new setting *Show Value Names on file open*. *Copy* copies the raw text --
  a whole value, never half of one --, the new *Copy as Shown* copies what is
  shown, and *Save to file* can save *With Value Names*. With them hidden or
  no rule enabled, nothing is looked up. The new sidebar tab *Value Names*
  checks Naming Rules and Naming Groups for every tab, like the Filters tab,
  and keeps the checks across restarts. Its *Edit...* dialog, also in *Tools →
  Value Names...*, edits the rules and which Name Table each capture group
  uses. It edits the Name Tables too: they can be imported from CSV, exported
  to CSV and pasted from a spreadsheet. A preview line shows a sample Log Line
  named and warns of what is wrong. A Naming Group is shared like a filter
  group: *Export...* writes it to `<name>_valuenames.conf`, *Import...* asks
  *Replace*, *Keep both* or *Skip* for a group already there, and the Team
  Folder shares Naming Groups as Team groups, listed last in the tab. A Value
  Names file says what it holds and is never read as a filter group or
  highlighter set; their files load as before. (#647)
- **The Regex Lab tests a pattern on Log Lines**: *Tools → Regex Lab…* opens a
  window beside the main window where a pattern, with the search line's
  options, is matched live against the selected Log Lines of the tab in front,
  up to 1000 lines around its current line, or pasted text. It marks the
  matching lines and the matched text, lists the numbered and named capture
  groups of the line with the cursor, counts the matching lines -- exactly
  those a search with the same pattern and options selects -- and shows a
  pattern error with its position. The sample is read and evaluated in the
  background within bounds of time, lines, line length and marks, the Lab
  warns of a pattern that takes unusually long on the sample or on a line,
  and *Copy pattern* puts the pattern on the clipboard. (#659)
- **Highlighters and Predefined Filters are tested in the Regex Lab**: *Test…*
  next to a highlighter's pattern, and next to the buttons of a filter group,
  opens the Regex Lab over the editor with the pattern, on the Log Lines of the
  tab in front. For a highlighter the Lab marks what it would color -- the
  whole line, or only the matched text and its capture groups -- in its colors,
  and offers *Match case* and *Use regex*; for a filter it matches exactly
  as the search line of the tab in front would with the filter, and offers
  *Use regex* where that search line reads it. *Apply* writes the pattern and
  the options changed back into the editor, *Cancel* leaves it as it was.
  (#660)
- **The search line opens its pattern in the Regex Lab**: *Open in Regex
  Lab...* in the search line's context menu opens the Lab with the pattern and
  every option the search line reads it with -- *Match case*, *Use regex* (a
  *Wildcard* or *Fixed String* search comes as plain text), *Inverse match*,
  *Boolean combining* -- on the Log Lines of the tab and with the engine its
  searches run on. *Apply* fills the search line with the pattern and sets its
  options; it runs the search only when *Auto-refresh* is on. *Cancel* leaves
  the search line as it was. For a logical combination the Lab lists
  its sub-patterns and shows beside each line which of them match it, the
  line's verdict being exactly the search's. (#661)
- **Plugins open the Regex Lab (plugin API)**: a plugin calls the new host
  function `open_regex_lab` with a pattern; the Regex Lab opens over the
  window, on the Log Lines of the tab in front, and the plugin's callback gets
  the pattern the user applied -- and whether it matches case -- or hears that
  the user cancelled, once, on the UI thread. A plugin that is unloaded while
  its Lab is open is never called back. The plugin API grows compatibly
  (ADR 0017): new host functions are appended to `LogSquirlHostApi`, a plugin
  exports `logsquirl_plugin_init_ex` to be told the size of the host's table
  and checks a function with `LOGSQUIRL_HOST_API_HAS` before calling it, and
  degrades on an older LogSquirl. `LOGSQUIRL_PLUGIN_API_VERSION` stays 1;
  plugins built against the earlier header load and run unchanged. The plugin
  developer guide and its example show both. (#662)
- **Plugins go to a Log Line and read the selected Log Lines (plugin API)**:
  two new host functions work on the tab in front of the most recently active
  window, on the UI thread only. `go_to_log_line` selects the line of a
  number -- counted from 1, as LogSquirl shows them -- and scrolls it into
  view, as *Go to line* does; it returns `LOGSQUIRL_LOG_LINES_OUT_OF_RANGE`
  for 0 or a number past the end. `get_selected_log_lines` returns the text
  of the selected Log Lines in UTF-8, joined by line feeds, a selection within
  a line counting as the whole line: at most 1000 lines and 1 MiB, whole lines
  but a longer first one, with `LOGSQUIRL_LOG_LINES_TRUNCATED` when that is
  fewer than are selected. The host keeps the text until the plugin's next
  call. Both return `LOGSQUIRL_LOG_LINES_NO_LOG_FILE` without an open Log
  File, `LOGSQUIRL_LOG_LINES_NOT_ON_UI_THREAD` off the UI thread and
  `LOGSQUIRL_LOG_LINES_NO_SELECTION` without a selection; a plugin checks for
  them with `LOGSQUIRL_HOST_API_HAS`. The plugin developer guide and its
  example show both. (#663)
- **A session saves to and opens from a file**: *File → Save Session As…*
  writes the window's open files, their order, the tab in front, each tab's
  view state, tab names and groups to a `.logsquirl-session` file, and
  *File → Open Session…* opens it in a new window. Files are found by their
  absolute path or by their path relative to the session file, so a folder of
  logs and its session still opens after it is moved to another machine; a
  missing file, or one already open in another window, is left out and named.
  (#576)
- **The Table View exports as CSV**: *Export as CSV...* in the Table View's
  context menu writes all rows or the selected ones, with the chosen columns
  (an optional *Line* column, and the elapsed time), a comma, semicolon or tab
  as separator and an optional header row, exactly as the table shows them. The
  file is UTF-8 with a byte order mark and CR LF line ends, written in the
  background with progress; a cancelled export leaves the target file as it
  was. The separator and the header row are remembered. (#572)
- **Merge… picks and orders the files to merge**: the tab context menu has one
  *Merge…* entry instead of *Merge All Left*, *Merge All Right* and their
  *(dedup)* variants. Its dialog lists every open file in tab order, all
  checked: uncheck the files to leave out, drag them or use *Move Up* / *Move
  Down* to set the order they are written in, and check *Drop duplicate lines*
  to drop duplicates. The merged tab and its rebuild on changes stay as before.
  (#571)
- **The Filtered View exports as CSV**: for a Log File with a recognized Log
  Format, *Export as CSV...* in the Filtered View's context menu writes the
  Log Lines it shows, or the selected ones, split into the Table View's columns
  with the values the Table View shows, Δt included. Context Lines are written
  only when *Include Context Lines* is checked, and an optional *Type* column
  says whether each line is a `Match`, `Mark`, `Match+Mark` or `Context`.
  (#577)
- **A command's output opens as a followed Log File**: File → Open Command
  Output… runs a command line through your login shell -- `ssh host tail -f
  /var/log/syslog`, `docker logs -f web`, `kubectl logs -f deploy/api` -- and
  follows what it writes in a new tab named after it. When the command ends,
  the tab keeps its output and is no longer followed, shows ` [exit N]`, and
  the status bar says how it ended; closing the tab stops the command and
  every process it started. The last 10 commands are
  offered again, each with its working folder and whether standard error is
  included. The tab is not saved with the session (#575).
- **ANSI color sequences can be shown as colors**: *Hide ANSI Colors* in
  *Settings → View → Miscellaneous* becomes *ANSI color sequences* with three
  values. *Show as text* (the default) and *Hide* work as the checkbox did off
  and on; *Show colors* hides the sequences and paints the lines of the main
  and the Filtered View in the foreground and background colors they ask for —
  16 basic colors from the Theme, the 256-color palette and truecolor — with
  Highlighters, Search, Color Labels, QuickFind and the selection painted over
  them. Search, QuickFind, selection and copy work as under *Hide*, and the
  Table View shows no ANSI colors. A ticked checkbox from an earlier version
  opens as *Hide*. (#573)
- **The performance trend is on the website**: the new *Performance* page
  shows each Benchmark Scenario's benchmarks night by night from the
  `perf-data` branch, the wall-clock medians with one line per runner CPU
  model and the instruction counts per benchmark binary, for the last 120
  days. Each Budget of ADR 0018 is drawn as a dashed line and each release is
  marked; hovering a point shows its date, version, commit and runner. The
  charts are SVG drawn when the site is built, with nothing loaded in the
  browser. After each nightly run of master, the Performance workflow
  dispatches Deploy Website, which rebuilds the last published release's site
  with the new run, so no unreleased website change goes live with it.
  Without the branch the page says it has no runs and the site still builds.
  BUILD.md and the README link to it. (#678)
- **The Team Folder tab shows a structured status instead of a block of Git
  output**: *Settings → Team Folder* has a *Repository* group and a *Status*
  group. The status shows an icon for its state and a heading that names the
  step that failed, such as *Clone failed*, *Pull failed* or *Push refused*,
  followed by the groups not published, the Team groups being read-only and
  the files skipped. Git's own output, untranslated, is in *Details from Git*:
  collapsed at first, in a monospace font with Git's line breaks and no added
  wrapping, selectable, and with a *Copy* button. *Sync Now* sits in the
  *Status* group, the explanatory note is at the bottom of the tab, smaller
  and subdued, and the check box names Filter Groups, Highlighter Sets and
  Naming Groups. (#711)
- **The Options Dialog has a File Associations page, working on Linux**: it
  lists the file types LogSquirl opens, *Log files* (`.log`, Android Logcat
  traces `.adb` and `.adb0` to `.adb9`) and *More (optional)* (`.out`/`.err`,
  `.trace`, `.txt`), each checked where LogSquirl is its default and with its
  state: *Default*, *Registered* (offered, but another application opens it)
  or *Not registered*. *Apply* makes LogSquirl the default for the checked
  types with `xdg-mime default` and gives the unchecked ones back by removing
  only LogSquirl's entry from the user's `mimeapps.list`. An AppImage run, or
  one without LogSquirl's desktop entry or `xdg-mime`, shows the page
  disabled and says why; macOS and Windows follow. The states are read with
  a short time limit per `xdg-mime` query, and once a query gets no answer
  the other types are not asked, so a hanging desktop tool cannot hold up
  the start for long. The application reads the same list of types as the
  packages, generated from `cmake/FileTypes.cmake`, and each platform
  implements one interface that tells a type's state and applies a choice,
  with a test implementation for the page's tests. (#720)
- **The File Associations page works on macOS**: *Apply* makes LogSquirl the
  default for the content type of each checked type (the system's log type
  for `.log`, LogSquirl's own Logcat type, plain text for `.txt`) through
  NSWorkspace. macOS asks the user to confirm every change, so the page says
  so before *Apply* and shows the states once the confirmations are answered;
  a declined one leaves the type as it was. A type is *Default* only where
  every extension of it opens in LogSquirl, so the Logcat traces also take
  `.adb`, which macOS keeps calling Ada source (`public.ada-source`), and
  *Apply* asks for both. Unchecking a type gives it back to the application
  that opened it before LogSquirl took it, which LogSquirl keeps in its
  settings, beside the executable for a portable run; where it does not know
  one, the page says that macOS cannot unset a default and how to choose
  another application in the Finder. A run outside LogSquirl.app shows the
  page disabled. (#721)
- **The File Associations page works on Windows, installed and portable**:
  *Apply* registers LogSquirl for the checked types for the current user,
  under `HKEY_CURRENT_USER\Software\Classes`, so it needs no administrator:
  the installer's ProgIDs `LogSquirl.<id>` with the document icon and the
  running executable, LogSquirl under each extension's `OpenWithProgids`, and
  its capabilities under `RegisteredApplications`. Windows does not let an
  application make itself the default, so LogSquirl then opens the *Default
  apps* page of the Windows settings for LogSquirl, says so before *Apply*,
  and follows the user's choice there: the state column reads the user's
  actual choice (`UserChoice`), so a type registered but not confirmed shows
  as *Not confirmed* and stays checked, and a check the user changed stays
  while the page follows. Unchecking a type, confirmed or not, removes the
  current user's registration and leaves the machine-wide one the installer
  made, and says so when LogSquirl still opens the type. The portable build registers its own executable and
  warns that moving it stops the associations working. (#722)
- **On Windows, every file offers Open with LogSquirl in the context menu**:
  right-clicking any file in Explorer offers *Open with LogSquirl* (on
  Windows 11 under *Show more options*), which opens it as a double-click on
  a `.log` file does, so rotated logs like `app.log.1`, whose extension
  Windows sees as `.1`, open in LogSquirl too. The installer offers it on its
  file type page, checked by default, and the uninstaller removes it; the
  File Associations page has the same check box, applied for the current
  user in the installed and the portable build, and hides the installer's
  entry for the current user when unchecked. (#724)
- **On the first start, LogSquirl asks which file types it should open**: once
  the main window shows, a dialog *Make LogSquirl the default app* lists the
  types of the File Associations page with `.log` and the Logcat traces
  checked, and every type LogSquirl already opens, such as one chosen in the
  installer, checked too. *Apply* applies the choice as the page does,
  *Later* asks again at the next start, *Don't ask again* never asks again,
  and the dialog says in one line that the page stays reachable. It shows
  what applying leads to on the platform, in the portable build of Windows
  with the warning about moving LogSquirl. It does not appear where the
  platform cannot associate (an AppImage), when every suggested type is
  LogSquirl's already, after a choice was applied on the page, or when the
  start opens a file from the command line or by a double-click. The
  application keeps one file associations object for the run, which every
  window's Options Dialog uses too. (#723)
- **LogSquirl says when a chosen file association was lost, and restores it**:
  LogSquirl keeps the file types chosen on the File Associations page or in
  the first-start dialog, and before either the types it opens when it first
  looks, as the installer chose them. At every start it compares them with
  what the system says. When a chosen type LogSquirl opened since it was
  chosen no longer opens in LogSquirl, as after another application or a
  Windows update took it over, a quiet hint in the status bar names it and
  offers *Restore*, which applies the choice again (on Windows through the
  *Default apps* page), and *Dismiss*, which stops the hint for that loss
  until a choice is applied again. A type the user unchecked never counts,
  and neither does one LogSquirl never opened, such as one applied on Windows
  but never confirmed on the *Default apps* page. A moved portable build on
  Windows says instead that the associations point at its old location, and
  *Restore* points them at the new one. The installer's choice is not
  recorded as such: a type it chose that LogSquirl does not open by the first
  start, because the user's own choice in Windows wins or another application
  took it first, does not count as chosen. (#725)
- **Sync Now syncs the Team Folder the fields show**: in *Settings → Team
  Folder*, *Sync Now* used to sync the repository last applied, so a newly
  typed Repository URL showed the old one's result until *Apply*. When the
  check box, Repository URL or Subfolder differ from the applied settings,
  *Sync Now* now applies these three settings, and only these, then syncs,
  so it doubles as the connection test. *Cancel* afterwards keeps them; the
  other tabs' changes still wait for *OK* or *Apply*. *Sync Now* is available
  as soon as the check box is on and a URL is entered, before the first
  *Apply*. (#712)
- **A failed Team Folder sync says what to do**: the status in *Settings →
  Team Folder* adds a short hint under its heading for common failures:
  *Sign-in failed*, *Organization requires SSO authorization* (GitHub's SAML
  SSO), *Repository not found*, *Server unreachable* and *Git is not
  installed*, each saying what to check or do. LogSquirl recognises them by
  Git's fixed English sentences as whole lines of its output, so a URL or
  path that holds the same words triggers nothing. *Git is not installed* is
  shown only when there is no Git program to start, not for one that is
  there and does not start. Any other failure shows the heading and Git's
  details only, and Git's output in the details stays unchanged. ADR-0008 is
  amended to allow these hints. (#713)
- **The Team Folder shows when it last synced, and opens its folder**: the
  status in *Settings → Team Folder* shows *Last synced:* with the date and
  time, in the user's locale, of the last sync that reached the repository,
  or *never*. A failed sync leaves the time as it was; it survives a restart,
  kept in `teamfolder-sync.ini` beside the clone, and starts again from
  *never* when the Repository URL or Subfolder changes. *Open Folder* in the
  *Status* group opens the clone in the file manager, and is disabled while
  there is no clone. (#714)
- **The Session keeps the Kept Searches of each tab**: a restored tab, from
  the last Session or from a Session File, gets back every Search it had, in
  the same order, each in its own Filtered View, with its pattern and its
  flags (Match case, regular expression, Inverse match, logical combination),
  and the same one current, which carries the Marks. Every Search runs again
  once the Log File has loaded; a restored tab still waiting for its turn
  keeps them when the Session is saved again. Results are not saved: the
  Searches are run, not cached. A Search typed before a Log File has loaded
  and kept with *Keep results* now runs too, once it has. A Session saved
  by an earlier version restores as before, each tab with one empty Search.
  The benchmark scenario `session-restore` saves three Kept Searches with
  each tab (option `searches`) and reports `tab_searches_finished` and
  `all_tabs_restored`. As those Searches run beside the Indexes of the tabs
  still loading, the `gui_session_restore_*` benchmarks measure more than
  before and their numbers move. (#704)
- **A restore runs its Kept Searches once every Log File has loaded, the tab
  in front's first**: the Searches of a restored Session no longer run beside
  the Indexes of the tabs still loading. Once the last Log File has loaded,
  the tab in front's Searches run, then each other tab's once the tab before
  has finished, in the order their Log Files loaded. The tab in front is
  usable and every tab indexed as fast as in a restore without Searches; the
  Searches of the tabs behind finish later. (#780)
- **What the user does during a restore comes first**: a tab activated while
  a restore holds its Kept Searches loads at once, as before, and its Searches
  run as soon as it has loaded, ahead of every tab still waiting; a Search the
  user starts or changes in any tab runs at once; a closed tab's waiting
  Searches are dropped, and the tabs after it are not held up. (#781)
- **A restored tab with Kept Searches registers its shortcuts once**: restoring
  a tab with Kept Searches no longer deletes and registers again every shortcut
  of the tab and of its views while the Session's Log Files index; each kept
  Search's Filtered View brings its own. A tab with three Kept Searches builds
  in 2.1 ms instead of 2.3 ms on an M-series Mac, and the new
  `logsquirl_crawlerwidget_restore_benchmark` counts what a restored tab costs
  before any Log File loads. (#786)
- **A Session File opened into a new window, and a tab decompressed after the
  restore, hold their Kept Searches as the restore at start does**: the window's
  tab in front first, once its queued Log Files have loaded; a Log File from an
  archive that opens after the restore joins the order where it arrives, in
  front or behind. A Log File opened by hand runs its Kept Searches once it has
  loaded, as before. (#782)

## Bug fixes

- **A click, a drag and scrolling to a Selection inside a tab keep their
  place in the tab with Value Names shown**: with Value Names shown, on a
  Log Line with a Named Value, a click or drag inside a tab put the end of
  the selection at the start of the tab, and scrolling to a Selection that
  ended inside a tab scrolled to the end of the tab. Both now keep their
  place in the tab, as with Value Names hidden. (#742, #743)
- **QuickFind scrolls sideways to the match it finds the first time**: in a
  view without text wrap, a match beyond the right edge of a long Log Line
  was selected but stayed out of view until it was found a second time; the
  view scrolled to the end of the previous selection instead. (#749)
- ***Copy as Shown* of a selection inside a tab copies only the columns
  selected**: with Value Names shown, *Copy as Shown* of a selection within
  one Log Line that started or ended inside a tab copied the whole tab, even
  on a Log Line without any Named Value, so it held more spaces than *Copy*
  with Value Names hidden. An end outside every Named Value now keeps its
  place inside its tab, cut to the width the tab has in the text shown; an
  end inside a Named Value still takes the whole value as shown. (#748)
- **A selection that starts or ends inside a tab keeps its width with Value
  Names shown**: on a Log Line with a Named Value, a selection that started
  or ended inside a tab grew to the whole tab, though it touched no Named
  Value, so *Copy* copied more spaces than were selected and the length of
  the selection counted them. Only an end on a Named Value now grows, to the
  edge of that value. (#747)
- **The dashboard lists a plugin installed while it is shown**: a plugin
  installed, enabled or disabled in *Plugins* while the dashboard was open
  did not show on its Plugins card, which kept saying *No plugins installed*
  until the dashboard was shown again. The card now follows at once, in every
  window. (#710)
- **A plugin disabled while one of its dialogs is open no longer crashes
  LogSquirl**: a plugin whose menu action, configuration, converter, Regex Lab
  answer or active-file callback shows a modal dialog could be disabled in
  *Plugins* meanwhile, and was shut down under its own running code. It now
  counts as disabled at once, gets no further calls, and is shut down once
  that callback has returned. Enabled again before that, it simply stays
  loaded. (#691)
- **A Search says when the regex engine gave up on Log Lines**: with the
  QRegularExpression engine, a pattern that backtracks too much -- such as
  `(a|aa)+$` on a long Log Line -- makes PCRE2 give up on that Log Line, and
  the Search counted it as no Match without a word. The Search Line now adds
  how many Log Lines the engine gave up on to the Matches found, for example
  *3 matches found (the regex engine gave up on 2 Log Lines: they may match)*,
  and `logsquirl_grep` says so on stderr. The Regex Lab marks such a Log Line
  as slow however fast the engine gave up. Vectorscan never gives up on a Log
  Line. (#689)

- **An exported Team group imported again is a group of your own**: a filter
  group or highlighter set exported from the Team groups and imported into
  your own kept the Team group's id, so checking or activating one did the same
  to the other. It now arrives under an id of its own. (#693) An import of a
  file of another kind of group, or of one written by a newer version, now
  says so instead of reporting no group. (#647)

- **A tab brought to the front shows its selected Log Line**: switching to a
  tab whose Log File had loaded showed `Ln:1` beside the info line instead of
  the Log Line selected in it. (#692)
- **A Predefined Filter's Regex box is kept**: checking or unchecking only the
  *Regex* box of a filter in *Predefined Filters…* was lost on *OK* or *Apply*
  unless another cell of the table was edited as well. (#660)
- **A command's output on Windows shows its umlauts**: console programs such
  as `dir` or `ping` write in the OEM code page of the console, CP850 on a
  German Windows, and their output opened by *Open Command Output* showed `ä`
  as `„`. A command's tab is now read as UTF-8 when its output is valid UTF-8,
  otherwise in the OEM code page, as soon as the output holds more than ASCII.
  The Encoding menu still changes it, and offers IBM437, the OEM code page of
  a US Windows. (#655)
- **A growing Log File that starts with ASCII shows its umlauts**: the
  Encoding was detected from the first bytes only, so a followed Log File,
  a standard input tab or a spool file whose first Log Lines were plain ASCII
  showed later UTF-8 lines as `GrÃ¶Ãe`, while the same file opened afresh
  read `Größe`. Plain ASCII is now taken for UTF-8, and the first bytes beyond
  ASCII appended to such a Log File decide its Encoding, a Latin one included;
  the status line and the *Auto* Encoding follow. An Encoding chosen in the
  menu or forced by the settings stays as it is. (#657)
- **Open Command Output runs commands in csh and tcsh**: with csh or tcsh as
  the login shell, every command ended at once with exit code 1 and the
  shell's `Unknown option: '-l'` in its tab. The command line now runs in
  them as `$SHELL -c "…"`: `~/.tcshrc` or `~/.cshrc` is read, `~/.login` and
  `/etc/csh.login` are not. (#632)
- **A Windows plugin loads with the libraries it ships**: a plugin that brings
  a library LogSquirl does not have, such as a Qt module, in its own plugin
  directory loads; before, Windows did not look there and the plugin failed to
  load with error 126.
- **One Return runs one Search**: pressing Return in the Search line ran the
  Search twice; with *Keep Results* checked, the second run went into the tab
  the first one had just opened. It now runs once. (#648)
- **A Log Line reads the same after a cut-short character**: when a Log Line
  ended in the middle of a multibyte character, the first character of the
  next Log Line was shown as a replacement character in the views, though
  the same Log Line read on its own was right. It now shows as written. (#649)
- **A Log File that grows while it first loads shows all of it**: lines written
  while a tab was still loading, such as the whole output of a short command,
  no longer stay missing until the file grows again (#629).
- **Piping into `logsquirl -` while LogSquirl runs opens a tab**: what is piped
  in opens as a `stdin` tab in the running window, together with any files
  given, and follows as it arrives; the piping process exits when the pipe
  closes or the tab does. Each pipe gets a tab of its own, and closing the tab
  removes its temporary file. A running LogSquirl that does not take the input
  over, such as one of another version, is reported instead. Before, the input
  was lost. (#623)

## Build and packaging

- **LogSquirl has a document icon**: a sheet with log lines, one of them
  highlighted, a folded corner in the mane's purple and yellow, and the
  squirrel in an orange ring. From 48 px down the sheet carries no squirrel,
  so it stays recognisable at 16 px on light and dark backgrounds. The master
  is `src/app/images/hicolor/scalable/logsquirl-document.svg`, the small sizes
  have their own SVGs in `src/app/images/document-icon/`, and
  `scripts/make_document_icon.py` derives `Resources/logsquirl-document.ico`
  (16 to 256 px), `Resources/logsquirl-document.icns` (16 to 1024 px, with
  @2x) and the hicolor PNGs (16 to 512 px) from them. File types use it once
  each platform declares them (#717, #718, #719). (#726)
- **The Windows installer chooses which file types LogSquirl opens and sets
  the document icon**: its new page *File types* replaces the single
  unchecked *Associate with .log files* box and lists *General log files*
  (`.log`) and *Android Logcat traces* (`.adb`, `.adb0` to `.adb9`), checked,
  and *Program output* (`.out`, `.err`), *Trace files* (`.trace`) and *Text
  files* (`.txt`), unchecked; a silent install (`/S`) takes these defaults.
  Every type gets a ProgID, `LogSquirl.<type>`, whose icon is the document
  icon, now the second icon of `logsquirl.exe`, and LogSquirl is listed under
  each extension's `OpenWithProgids`; the checked types get LogSquirl as their
  handler, as far as Windows lets an installer. `.gz` and `.zip` only get the
  *Open with* entry. The uninstaller removes the ProgIDs and the *Open with*
  entries and gives each extension back to the ProgID it had before; an
  extension another application took since keeps it. It also removes what
  the File Associations page registered for the uninstalling user where that
  opens this installation, and leaves a portable LogSquirl's registration. The installer's types,
  sections and ProgIDs are generated from `cmake/FileTypes.cmake`, the names
  the application will register too, and CI's installer check covers them.
  (#719)
- **On macOS, the app bundle declares Logcat traces and logs with the
  document icon**: it exports the type *Android Logcat trace*
  (`io.github.logsquirl.logcat`, `.adb` and `.adb0` to `.adb9` one by one;
  macOS keeps calling `.adb` Ada source), imports types for `.out`/`.err` and
  `.trace`, and views the system's log type, plain text and, without the
  icon, `.gz` and `.zip`, all with the Alternate rank. Finder offers
  LogSquirl under *Open with* for each of them, a new build makes it the
  default for none, and after *Change All* their files show the document
  icon. The types LogSquirl declares itself are opened through the plain text
  entry, which has the document icon now: LaunchServices makes the only
  application that names a type its default, whatever the rank. (#718)
- **On Linux, Logcat traces and logs are file types with the LogSquirl
  document icon**: the deb and rpm install a shared-mime-info package that
  declares the Android Logcat trace (`application/x-logcat`, `.adb` and
  `.adb0` to `.adb9`) and the optional types `.out`/`.err` and `.trace`, and gives them and
  `text/x-log` the document icon, which goes into the hicolor theme. The
  desktop entry lists these types, `.txt` and the compressed `.gz` and `.zip`,
  so the file manager offers LogSquirl under *Open with* without making it the
  default; the package scripts refresh the MIME database and the icon cache
  after an install and an uninstall, and the package check covers the new
  files. The file types are declared once, in `cmake/FileTypes.cmake`, for
  every platform's packaging; the AppImage, built with
  `-DLOGSQUIRL_FILE_TYPES=OFF`, registers none. The Logcat globs weigh more
  than the Ada source type's, which also claims `*.adb`, so once the package
  is installed every `.adb` file on the machine is a Logcat trace, Ada source
  included. (#717)
- **Release builds can use profile-guided optimization, and BOLT on Linux,
  per platform once the numbers show a gain**: `-DLOGSQUIRL_PGO=GENERATE`
  builds instrumented binaries, which the benchmark mode's scenarios train,
  and `-DLOGSQUIRL_PGO=USE` builds optimized for that profile, with Clang,
  AppleClang, GCC and MSVC; `-DLOGSQUIRL_BOLT=ON` links a Linux build for
  `llvm-bolt`. A USE build without its profile stops at configure time and
  says what to run, and its warnings still fail it, but for two diagnostics
  of the profile itself that it reports as warnings. The PGO workflow
  builds each platform without and with, from scratch, and measures the
  micro-benchmarks and the e2e performance suite of all of them on one runner,
  with the build time each took. No profile is checked in. Every release build
  keeps building as before: its platform's switch in CI Build stays off until
  those numbers show a clear gain there. (#682)

## Internal

- **A pull request's changed C++ files are compiled with GCC within
  minutes**: the new CI job *GCC / changed files* compiles the sources under
  `src/` and `tests/` a pull request changes in the Ubuntu 24.04 container,
  each with the compile command of the release build, before any dependency
  is built; a diagnostic only GCC reports fails the pull request about two
  minutes after the run starts instead of a quarter of an hour in. (#759,
  #760)

- **A Portion past the end of a Log Line covers no Named Value**: the
  whole-value covering cut a Portion lying wholly after the end of a Log Line
  to its last character, so on a Log Line ending in a Named Value it took in
  that value. No path of the view builds such a Portion today -- a drag past
  the end of a line with Value Names shown selects the whole Log Line -- so
  nobody saw it; the covering now gives such a Portion back as it is. (#746)

- **The Text View and the Filtered View convert columns for Value Names in
  one module**: `ShownColumns` takes a Log Line and gives, in display
  columns with tabs before, inside and after a Named Value, a Portion grown
  to whole Named Values, its text shown, the Named Value at a column, and
  the columns between raw and shown text. Click and drag, *Copy*, *Copy as
  Shown*, double-click, scrolling to the Selection and the Named Value
  tooltip all go through it, and the view builds it in one place, the only
  one that decides whether a Log Line is read and named: with Value Names
  hidden it is the identity and reads no Log Line. A Log Line on screen is
  taken as shown from the Viewport instead of read and named again on every
  event: in the new `logsquirl_textview_valuenames_benchmark`, 200 mouse
  moves of a drag went from 4.52 ms to 0.66 ms and 20 double-clicks from
  1.02 ms to 0.12 ms. Table-driven tests check the module without a widget.
  (#740, #741, #742, #743, #744, #745)

- **The Kept Searches test of an interrupted first load holds the load until
  it is interrupted**: the scenario that drops the Searches a Session saved
  when the first load does not succeed opened a Log File and asked the load
  to be interrupted right after, so a load that finished first made it fail
  now and then. It now holds the Index's lock, through a test seam of the
  Log Data, while it opens the Log File and asks for the interruption: the
  index run cannot finish before, and the load ends interrupted every time.
  (#751)

- **The text view tests that show a view one column wide wait until its
  window is exposed**: the helper that shows such a view processed events
  once after showing it, which on macOS does not always expose the window. A
  view not exposed yet paints nothing on `repaint()`, so the scenario that
  counts the Log Lines a change and the paint after it read with and without
  an overview counted no paint for one of the two views now and then. The
  helper now waits with `QTest::qWaitForWindowExposed()`, as other tests do.
  (#750)

- **The Open Log File's test runner joins oneTBB's workers before it exits,
  as the other runners do**: the mimalloc assertion that once stopped a
  logdata test process at exit in a Debug build most likely came from a
  oneTBB worker left to end on its own while mimalloc's process teardown ran,
  which #702 dealt with in the application, `logsquirl_grep` and the logdata,
  unit and UI test runners. The Open Log File's runner indexes Log Files with
  oneTBB too, and was the one #702 left out; it now joins the workers as
  well. (#665)

- **A pull request that touches a hot path gets the benchmark comparison by
  itself**: a pull request that changes reading and indexing, Search,
  QuickFind, the Line Decorator or the paint path of the Text View or Table
  View, or carries the `performance` label, runs the Benchmarks workflow
  against master and shows the result as one comment that each run updates. It
  is a report, never a gate. A benchmark binary that runs longer than 30
  minutes is stopped instead of using up the whole run. (#674)

- **The application has a benchmark mode**: `logsquirl --benchmark
  open-and-index <Log File>` opens the Log File as a start from the command
  line does, and writes one JSON object with the times its first Log Line was
  displayed and its Index finished -- since the process started and since the
  open, taken from those events -- and the peak RSS, then exits. It runs
  offscreen and keeps its settings, Session and data in a temporary directory
  of its own, so it reads and writes nothing of yours. The report format is
  versioned and documented in BUILD.md, *Benchmark mode*; Search, QuickFind,
  scrolling, follow and Session restore follow as further scenarios. (#666)

- **The benchmark mode times a Search, QuickFind, scrolling, following a Log
  File, a Session restore and reading while indexing**: `search` reports when
  the first Match is displayed and when the Search is finished, in GB/s;
  `quickfind` the time from each keystroke until the Matches on screen are
  marked; `scroll` every frame of a scripted scroll through the Text View and
  the Table View, with and without Highlighters and ANSI colors, as p50, p99,
  max and the frames over 16.7 ms; `follow` the time from an append to the Log
  Line displayed and charted, at two append rates; `session-restore` when the
  current tab is usable and when every tab is indexed; `read-while-indexing`
  the latency of reads from the UI thread while a Log File is indexed, and the
  indexing's wall and CPU time and their ratio. `logsquirl_grep
  --benchmark-output` reports a Search's throughput without the process start.
  (#668, #669, #670, #686, #667)

- **The e2e performance suite measures events, not sleeps and process
  startup**: its GUI cases run the benchmark mode's scenarios, its grep cases
  report MB/s without the process start, and it measures generated 100 MB and
  1 GB Log Files next to the small ones. (#667)

- **A pull request that costs more instructions turns CI red**: a benchmark
  that counts more than its threshold (+2 % unless a noisier one has its own)
  more instructions than on the merge base, or that is missing on the pull
  request's side, fails the *Instruction counts gate*, which *CI passed* needs.
  A maintainer accepts an intended cost with the `perf-accepted` label; the
  comment then lists what was accepted. The comment also shows each
  benchmark's heap allocations and peak heap, before and after, as a report.
  (#672, #673)

- **Master's performance is measured every night, and a regression files an
  issue**: the Performance workflow runs nightly instead of weekly, and next to
  the e2e performance suite's wall-clock it counts the instructions of every
  benchmark under Callgrind on larger generated Log Files. A regression is a
  change point in a benchmark's series of runs, not one run against the median
  of the last six: the reference is the level before it, so a lasting
  regression no longer heals itself after a few weeks. A change point in the
  instruction counts, a broken Budget of ADR 0018 (once the maintainer accepts
  the Budgets; until then they are only reported) or a benchmark that went
  missing opens a `needs-triage` issue per scenario that names the commit range
  from the last good run to the first bad one, or updates the open one;
  wall-clock change points are the trend for now. A run dispatched from a
  branch files nothing and shows its findings in the job summary. (#677)

- **The nightly wall-clock is compared within the runner's CPU model and
  against the last release**: a median compares only with earlier runs on the
  same CPU model, where medians vary by about 1.4 % instead of up to 24 %, and
  the job summary names the model and how many runs of it came before. On the
  same runner, the Performance workflow also builds the last release tag
  (cached per release) and runs the same suite on it, and records each
  benchmark's ratio to it, the trend line that does not depend on which
  hardware a run gets; `trend.csv` has the ratio columns. A run whose median
  within-run CV is above 20 % is recorded but not compared. `perf-history.py
  spread` measures the spread of the medians within one CPU model, which is
  posted on #675 after eight weeks of nightly runs to re-decide a dedicated
  benchmark runner. (#685)

- **The instruction counts gate does not turn red on a count that a waiting
  thread inflated**: counted, the benchmarks run oneTBB's flow graphs on the
  thread that waits for them alone, so no idle TBB worker spins into a count,
  which once added 9 % to a 20-tab Session restore that cost nothing more. A
  benchmark over its threshold is counted once more on the pull request's
  side and fails the gate only when both counts are over; the comment lists
  both counts. (#708)

- **Widgets built while the File Watcher polls do not race its poll thread**:
  the application creates Qt's gesture manager before the poll thread starts,
  instead of when the first scroll area of a window is built. That thread reads
  it for every timer event it receives, and the ThreadSanitizer job reported
  the race whenever a window was built while polling ran. (#698)

- **Indexing a Log File that starts with ASCII reads its bytes once**: while
  its Encoding is still taken for UTF-8 from ASCII alone (#657), the search
  for line feeds and tabs also sees whether a block goes beyond ASCII, and
  only a block that does is read again, up to its first byte beyond ASCII.
  Before, every block was read a second time, which cost indexing up to
  4.5 % more instructions. The search itself loops over whole 16-byte chunks
  more tightly. (#701)

- **The instruction counts gate catches smaller regressions in four
  benchmarks**: with no idle oneTBB worker spinning into a count any more
  (#708), 17 counts of the same code from the CI runs since then were measured
  again. Indexing a Log File with tabs and long lines, scrolling the text view
  with the wheel and restoring a Session until every tab has loaded now repeat
  within 0.01 %, 0.71 % and 0.04 % respectively and are judged by the default
  threshold of +2 % instead of +6 %, +3 % and +3 %, and dragging the text
  view's scrollbar fails the gate at +4 % instead of +5 %. The other three benchmarks keep their thresholds, which the
  new counts still need. (#727)

- **The PGO workflow runs the release path's PGO and BOLT actions**: it builds
  its PGO variants through `.github/actions/pgo-profile` and its BOLT variant
  through `.github/actions/bolt`, which a release job runs behind its `pgo` and
  `bolt` switches, instead of its own copy of their steps. A pull request that
  changes those actions, `pgo.py` and its scripts, `prepare-workspace-env`,
  `docker-pull-or-build`, the PGO CMake module or the Linux build container
  runs the workflow too: it builds the Linux PGO and BOLT variant and the
  macOS PGO variant through the actions and fails when one does, without
  measuring. Before, nothing in CI ran the actions while every switch was off,
  so a broken one would only have failed the first release build with its
  switch on. The actions take the build directory and the training runs as
  inputs and no longer read the job's matrix; the release jobs build as
  before. The first runs found two faults that had kept every build with
  them from working: `pgo-profile` stopped at once on macOS, whose bash 3.2
  takes the empty list of BOLT options for an unset variable, and BOLT could
  not instrument on Linux, as Ubuntu's `bolt-18` leaves out its
  instrumentation runtime and `llvm-bolt-18` looked for it in the wrong
  directory. The `bolt` action now installs `libbolt-18-dev`, and `pgo.py`
  instruments with the real `llvm-bolt`, beside which the runtime is. (#732)

- **The PGO workflow reports Windows and Linux**: a Windows build with
  `-DLOGSQUIRL_PGO=USE` failed to link its first micro-benchmark, as MSVC
  looked for a profile of that executable, which only the trained executables
  `logsquirl` and `logsquirl_grep` have (LNK1266). Their links alone read a
  profile now, and the micro-benchmarks are built as without PGO, which on
  Windows is what they get from it: MSVC optimizes each binary from its own
  profile. On Linux, every benchmark ran, but the comparison could not write
  its report into the results the build container had left read-only, so the
  `pgo-report` said "Not measured" for Linux; the container leaves them
  writable now. (#730)

- **The benchmark mode saves the Filtered View, and the PGO training with
  it**: the new scenario `save` searches a loaded Log File, marks 200 of its
  Log Lines one at a time with the Text View's Mark action, saves the Filtered
  View's Matches and Marks with *Save selected to file* and removes the Marks
  again. The e2e performance suite times each step on the 100 MB Log File
  (`gui_save_log_100mb_marks_added`, `_saved`, `_marks_removed`), and so the
  training of a profile-guided build now runs Marks and saving displayed
  lines, which no scenario reached before: under Clang, code the training
  never runs is laid out as cold, and the micro-benchmark that saves displayed
  lines was 45 % slower with the profile on macOS. (#730)

- **Merged branches are cleaned up**: GitHub now deletes a pull request's
  branch when it is merged, and `repo-settings.sh` keeps it that way. The new
  `.github/scripts/stale-branches.sh` lists every worktree, local branch and
  branch on origin with its pull request, calls one merged only when its tip
  is the head that was merged, and prints the commands that remove those; it
  deletes nothing itself. (#773)

- **The session-restore Budgets measure the restore without Kept Searches,
  and a case of its own measures them**: since #736 the scenario saved 3 Kept
  Searches per tab, which run beside the Indexes of the tabs still loading,
  and the nightly run reported `gui_session_restore_log_220mb_all_tabs_indexed`
  at 0.32 s against its Budget of 0.26 s, which was derived without them. The
  restore itself had not changed. The budgeted cases run without Kept
  Searches again, and `gui_session_restore_log_220mb_kept_searches_*` measures
  the restore with them, with Budgets of its own (ADR 0018). (#776)

- **A test shows a widget and waits until it is exposed, and CI rejects a new
  test that does not wait**: a test that measures painting or geometry right
  after `show()` reads what Qt defers until the window is exposed, and fails
  now and then (#750). Every unit test, UI test and benchmark that shows a
  widget now waits, mostly with `showUntilExposed()` from
  `tests/helpers/shown_widget.h`, and the Format job's
  `.github/scripts/check-shown-widget-wait.py` names the file and line of any
  `show()` under `tests/` that no checked wait follows. (#754, #758)

- **CI checks the website's lockfile for known vulnerabilities**: twice a
  transitive npm package of the website carried an advisory that only
  Scorecard reported, without naming the package (#738, #768). CI's Website
  job now asks OSV about every package in `website/package-lock.json` and
  fails on any advisory not accepted in `scripts/sbom/vuln-ignore.yml`, naming
  the package, its version and the advisory. (#772)

## Documentation

- **The README is easier to skim**: a platform table says which package and
  package source each platform has, and the long parts -- the install commands
  for Homebrew, APT and DNF, the silent Windows install, verifying a download,
  the signing details, the differences from klogg and the acknowledgements --
  are collapsible, so the page shows the overview first and the detail on
  request. Nothing was removed.

# v26.10.0 (2026-09-29)

The stable release of 26.10. It contains everything from
[26.10.0-beta2](https://github.com/64x-lunicorn/LogSquirl/releases/tag/v26.10.0-beta2)
and [26.10.0-beta3](https://github.com/64x-lunicorn/LogSquirl/releases/tag/v26.10.0-beta3),
whose release notes list those changes, and the changes below, made since
beta3. What 26.10 brings compared to 26.07.0 is summarized at
https://logsquirl.lunicorn-lab.de/news/release-26-10/.

## Changes

- **The portable package keeps its data beside the executable**: its Log
  Formats, plugins, plugin configuration, Team Folder and theme stylesheets sit
  beside `logsquirl_portable.exe`, next to its settings and crash dumps, instead
  of in `%APPDATA%\logsquirl_portable`. Any LogSquirl that finds a
  `logsquirl.conf` beside itself does the same (#602). On its first start it
  copies what an earlier portable package kept in the old place beside the
  executable, once, and leaves the old folders as they are (#613).
- **A plugin installed from the catalog goes into the user plugin folder**:
  installs and updates from Plugins → Plugin Management… go into the user
  plugin directory, the one *Plugin Folder* opens, instead of the application's
  folder, which is not writable on Windows and is inside the signed app bundle
  on macOS. An updated copy of a plugin shipped with LogSquirl wins over the
  shipped one (#595).
- **A count before a command starts with 0**: type `0` and the number, then the
  command (`05j` moves five lines down, `012k` twelve up). The digits `1`–`9` on
  their own still switch the Filtered View's visibility and the search buttons
  (#600).
- **Plugin Management opens a plugin's configuration**: *Configure…* opens a
  loaded plugin's own settings, when it offers any (#604).
- **A plugin's menu action goes into the menu it names**: its `menu_path`
  becomes submenus of the Plugins menu (`My Plugin/Sub`), and submenus left
  empty when a plugin is unloaded go away (#603).
- **Restoring a Session no longer waits for its archives**: the other tabs can
  be used at once, and a Log File from an archive comes back where it stood,
  with its view state, once the archive is decompressed again (#610).

## Documentation

- **The user guide names only keys, menus and paths the app has**, and a test
  checks every key of its keyboard table against the shortcut defaults (#599).
- **The plugin developer guide matches the plugin API again**; its example
  plugin is built and loaded by the tests, and a check fails when guide and
  header drift apart (#598).
- **The documentation is on the website, and its search finds it**: the
  website has a Documentation section, one page per topic of the user guide
  (`DOCUMENTATION.md`, the one the app shows under Help → Documentation), at
  https://logsquirl.lunicorn-lab.de/docs/. The README and the release notes
  link there; the GitHub wiki, which had fallen behind, only points to it. The
  guide now also covers the search bar's buttons and Keep Results, the
  breadcrumbs, QuickFind, tabs, the Chart Panel's series dialog, time buckets
  and preset files, the Scratchpad's transformations, where plugins go, and the
  portable Windows package (#587).

## Bug fixes

- **The visibility shortcuts show what their names say**: *Change visibility to
  Marks* and *Change visibility to Matches* (`2` and `3`) switch the Filtered
  View to "Marks" and "Matches" instead of to a breadcrumbs mode (#594).
- **A restored Session reopens a Log File from its archive, and leaves out a
  download**: LogSquirl decompresses the archive again and opens the same file
  with its view state, and skips the tab quietly if the archive is gone. A Log
  File downloaded from a URL is not saved, so a start never downloads anything
  unasked (#596).
- **A Transient Log File leaves no trace**: standard input, a merged tab, a data
  source, the clipboard and a converter plugin's output are not added to the
  recent files, and renaming or grouping their tab stores nothing (#597, #605).
- **Jump to line number can be bound to a key** in the shortcut settings
  (#601), and *Select lines up* and *Select lines down* are named after what
  they do (#611).
- **A tab keeps the title it opened with**: "stdin" and a data source's name
  stay after grouping or renaming tabs, and *Rename tab* offers the name without
  the group's bullet (#606, #612).
- **Closing a window right after it opened a followed Log File no longer reads
  the freed tab** (#607).
- **A Log File from an archive is known by its archive**: Recent Files lists
  the archive instead of a temporary path, and its tab keeps its name and tab
  group across a restart (#609).
- **Jump to line number without a typed number stays where it is** instead of
  jumping to the last line, and `0` goes to the first line (#614).
- **Opening a converted Log File again shows its open tab** instead of
  converting it into a second one (#615).
- **A reload interrupted by a newer one leaves the tab open**: a merged tab
  rebuilt twice in quick succession no longer closes by itself (#621).
- **The Table View colors Matches and Marks in the Theme's colors**: the Row
  of a Match, a Mark and a Mark that is a Match is a subdued tint of red, blue
  and violet that fits the Theme, instead of pure red, blue and violet in every
  Theme. The text on it stays readable in every Theme, and a Theme switch
  recolors the Rows at once. The Text View's gutter bullets and the overview
  keep their colors (#590).
- **spdlog Log Files are recognized as spdlog**: a Log File written by spdlog
  opens with the spdlog Log Format, with logger, level and body in their own
  Table View columns, instead of as an Apache error log. When several Log
  Formats match the same Log Lines, the more specific one wins, and the choice
  no longer changes from one start of LogSquirl to the next; CUPS logs and
  Java logs that could be taken for syslog are recognized correctly too (#589).
- **A restored Session opens no tab whose source is gone**: a tab of standard
  input, a merged tab, a data source's tab and a tab pasted from the clipboard
  read a temporary file that is gone once LogSquirl quits. The Session no longer
  saves them, so the next start neither reopens them nor shows an error; Log
  Files opened from disk are restored as before (#570).

# v26.10.0-beta3 (2026-09-28)

## Changes

- **A restored Log File stands where it stood**: when LogSquirl restores its
  Session, each Log File opens on the Log Line that was at the top of its view
  when it was saved, once it has loaded, instead of at the start. A tab that
  follows the end of its Log File still follows it; Sessions saved by earlier
  versions open at the top as before (#559).
- **Closing tabs asks once and remembers only what you closed**: Close all
  asks one question for all its tabs instead of one per tab. Only Log Files
  you close yourself are added to the recent files; tabs the application
  closes, for example when the window closes, no longer are. Closing one tab
  asks as before, naming its Log File (#536).
- **Every view of a Log File agrees on follow**: leaving follow in the Text
  View, the Table View or any Filtered View leaves it in all of them, also when
  the Log File's tab is not in front, and the Follow action shows the state of
  the Log File in front after a tab switch. A Filtered View opened while the
  Log File is followed follows too (#558).
- **The Windows installer shows the privacy policy and can turn the update
  check off**: A page before the components shows the privacy policy, and the
  new component *Check for updates automatically*, ticked by default, turns the
  weekly update check off for the whole installation when it is unticked. The
  Options then show *Check for new version* greyed out with the reason;
  running the installer again with the component ticked turns it back on. Any
  installation can do the same with an empty file named
  `logsquirl_no_update_check` beside the executable (#445).
- **The update notice sends package manager installs to their package manager**:
  When a newer release is found, an install from the Homebrew cask, the
  LogSquirl APT repository or the LogSquirl DNF repository is told to run
  `brew upgrade --cask logsquirl`, `sudo apt update && sudo apt upgrade` or
  `sudo dnf upgrade` instead of following a link to the release page. The app
  checks on the machine how it was installed; a dragged DMG, an AppImage, the
  Windows builds and a package installed by hand keep the link (#382).
- **Elapsed time in the Table View**: a log format with a timestamp field gets
  a **Δt** column after the timestamp, with the time since the previous line
  that has a timestamp (`+0.004s`, `+12.3s`, `+5m02s`). Stack traces are
  skipped, the look-back is bounded to 100 lines, and it reads the same
  Timestamps as Go to timestamp (#462). The Table View also measures the text
  of a cell only when it needs its width, which makes scrolling faster than
  before, column included: on a 10-million-line Log File (optimized build,
  offscreen, 50 Rows visible) a scroll step costs about 3.7 ms instead of
  4.8 ms. Painting the Δt column accounts for about 0.3 ms of that; computing
  it is not measurable.
- **Time lookups no longer block the window**: Go to timestamp and the time
  search limits look the time up on a worker thread while the status bar says
  so. A reload, a truncation or a change of Log Format cancels the lookup, and
  the end of a time range is searched from the line the start was found on
  instead of from the top (#486).
- **Time lookups honour time zones and years**: a time zone offset written in a
  log (`+02:00`, `Z`) now counts in Go to timestamp and the time search
  limits, a timestamp without a year (syslog) takes it from the Log File's
  modification date so a file across New Year stays in order, and the status
  bar says when the timestamps around the found line are not in time order
  (#485, ADR 0010).
- **The user guide covers the features the app has**: `DOCUMENTATION.md`, the
  guide behind Help->Documentation, now describes installing with Homebrew or
  apt, the Dashboard, Tab groups, Plugins (linking the Plugin SDK guide) and
  the Sources menu, the language setting and its restart, every entry of the
  menu bar, Filter Group and Highlighter Set exchange, the Highlighter color
  presets and JSON Log Formats. The Highlighters menu is a menu of its own,
  not part of Tools (#433).
- **Search limits by time**: `Edit->Set search limits to time range...`
  (`Ctrl+Alt+T`) limits a search to the lines between a start and an end time,
  and `Edit->Set search limits around current line...` (`Ctrl+Alt+W`) to N
  minutes before and after the line you are at; N is remembered. The times are
  turned into line limits once, so the search runs exactly as with limits set
  by hand. Both need a Log File with a recognized Log Format that has a
  timestamp field, and say why they are disabled otherwise (#461).
- **LogSquirl reads a Log File from standard input**: `journalctl -f |
  logsquirl -` opens what arrives on a pipe in a window of its own (as
  `--multi`), named `stdin`, and follows it like a growing Log File. When the
  writing end closes, following stops with every byte received and the status
  bar says so. Started from a terminal with nothing piped in, `logsquirl -`
  prints an error and exits non-zero. The received data lives in a temporary
  file that grows without bound and is removed at exit. On Windows, reading
  standard input redirected into the GUI executable is unverified (#436).
- **Count the values of a field**: The context menu of a column header in the
  Table View offers "Count values", and the context menu of the Search line
  offers "Count values of capture group". The Value Count opens as a tab in
  the Chart Panel: each value with its count and share, most frequent first.
  Clicking a value searches for it as literal text. Counting runs in the
  background with progress, can be stopped, and is a snapshot ("Count again"
  takes a new one). Beyond 100 000 distinct values it stops and says so
  instead of showing a partial list (#438).
- **Groups are shared with the team, copied back, and deleted for the team**:
  "Share with team" in the Predefined Filters and Highlighters dialogs adds a
  Team copy of your own group under a fresh id and, on a name clash, the first
  free `<name> (n)`; your group stays. "Copy to my groups" does the reverse. A
  Team group can be deleted for everyone after the question "This deletes the
  group for the whole team"; it disappears at everyone's next sync, and a
  deleted Team Highlighter Set that was active is switched off (#474).
- **Publishing asks what to do when someone else changed the same Team
  group**: A Team group's file remembers the revision it had when you started
  editing. If it changed after the sync that comes before publishing, nothing
  is pushed and you choose: keep mine (overwrites theirs), take theirs (drops
  your change) or save mine as a copy (a new Team group with a fresh id and a
  free name, theirs untouched). A change to a different group never asks
  (#473).
- **A changed Team group is published to the team**: The Team sections of the
  Predefined Filters and Highlighters dialogs are editable, and a new Team
  group can be created in them. OK or Apply commits only the changed group's
  file under your own Git identity, with a message such as `Change filter
  group "Network"`, and pushes it; everyone else has it at their next sync. A
  rename keeps the group's id and file, a push rejected because the branch
  moved is retried once after a sync, and offline the change stays pending
  ("not synced") until the server can be reached. A server that refuses the
  push switches the Team sections to read-only, with its message (#472).
- **Team Highlighter Sets**: The Highlighter Sets in the Team Folder show in
  their own read-only section of the Highlighters dialog and in the
  Highlighters menu. Switching one on or off is each user's own, stored only
  locally; a set the team changes re-colors every open Log File at the next
  sync without reopening it, and one the team removes is switched off and
  disappears (#471).
- **Team Folder**: In the options, name a Git repository (and optionally a
  subfolder) and LogSquirl clones it with the installed `git`, using Git's own
  authentication, and keeps it current at startup, every five minutes and with
  "Sync now", without blocking the window. The Filter Groups in it arrive as
  Team groups in their own read-only section of the Predefined Filters dialog
  and in the Filters panel. A file that cannot be read is skipped and
  reported; a quiet indicator shows synced, not synced or error, with Git's
  own message, and never opens a dialog (#470).
- **JSON Log Files get a Table View**: Log Formats now understand
  `"file-type": "json"` (the lnav schema): a Log File whose Log Lines are JSON
  objects (NDJSON, Bunyan, Pino) is recognized and shown with one column per
  `value` field, in the order of the format. A field name can address a nested
  member by path (`src/file`), and an epoch `timestamp-field` is converted with
  `timestamp-divisor`. A Log Line that is not a JSON object is still a Row,
  with empty fields. The Text View keeps the raw line. No JSON Log Format is
  shipped; bring your own (#460).
- **logfmt Log Files get a Table View**: Log Formats now understand
  `"file-type": "logfmt"` (our own extension of the lnav schema): a Log File
  whose Log Lines are key/value pairs (`time=... level=info msg="started"`) is
  recognized and shown with one column per `value` key, whatever the order of
  the keys in a line. Quoted values may hold spaces and escaped quotes; a
  missing key is an empty cell, and a key the format does not declare is
  ignored. A regex or JSON Log Format that would be recognized keeps
  precedence. No logfmt Log Format is shipped; bring your own (#464).
- **Go to timestamp**: `Edit->Go to timestamp...` (`Ctrl+Shift+L`) jumps to the
  first line at or after a time, such as `14:02` or `2026-09-23 14:02:30`,
  instead of a line number. It works for Log Files with a recognized Log
  Format that has a timestamp field, finds the line in milliseconds even in a
  file of ten million lines, and says why it is disabled otherwise. Log
  Formats can now declare `timestamp-divisor` for epoch timestamps (#435).
- **Parsers of untrusted files are fuzzed**: The indexing of a Log File's
  bytes in blocks, the Log Format parser and field extractor, and the ANSI
  color filter now have fuzz targets that ClusterFuzzLite runs on pull
  requests that change code and every week, to find crashes and memory errors
  in what an arbitrary file can make them read (#477).
- **Ubuntu users install and update LogSquirl with apt**: After every stable
  release, a signed APT repository at `https://packages.lunicorn-lab.de` is
  rebuilt with the `.deb` of the last three stable releases, exactly as
  published on the release page, so LogSquirl updates with `apt upgrade`
  and an older release can be pinned. Betas are not published. The README and
  the website show the two-file setup (#380).
- **Fedora and Oracle Linux users install and update LogSquirl with dnf**: The
  same deploy builds two DNF repositories, for Fedora 44 and for Oracle Linux 10,
  from the RPMs of the last three stable releases, exactly as published on the
  release page. The repository metadata is signed with the same key as the APT
  repository; dnf checks each package through it. The README and the website
  show the one-file setup (#381).
- **Import asks what to do with a group that already exists**: Import in the
  Predefined Filters and the Highlighters dialog brings each group of a file
  in as a group of its own. When a group of the same id or name already
  exists you choose Replace (it keeps its position and id, so an active
  Highlighter Set stays active), Keep both (the new one gets the first free
  name `<name> (n)`) or Skip, once or for all remaining conflicts across all
  selected files. A group carrying the Default group's id never replaces your
  Default group. A file that cannot be read or holds no group is reported.
  Nothing takes effect before OK / Apply (#469).
- **Export writes one group**: Export in the Predefined Filters and the
  Highlighters dialog now writes only the Filter Group or Highlighter Set
  selected in the list, and proposes a file name from its name
  (`<name>_filter.conf`, `<name>_highlighter.conf`). The save dialog opens in
  the folder last exported to. A Highlighter Set file no longer carries your
  Color Labels or your active sets. Export is disabled while nothing is
  selected. Earlier versions still import the files (#468).
- **Color presets for Highlighters**: The Highlighter editor offers 20
  ready-made color pairs, 12 soft pastels with dark text and 8 strong colors
  with white text; one click sets both the text and the background color.
  Every pair stays readable and stands out from the Log Lines in every
  Theme. The color dialog's basic colors are the same hues in tonal scales
  instead of Qt's stock set, and a new Highlighter takes the next soft preset
  instead of black on white. Existing Highlighters keep their colors (#423).
- **Every language is translated throughout**: More than half of the
  application's text had never reached the translations, so the charts, the
  plugins, the Presentation menu and parts of the Options Dialog stayed
  English in every language. All nine languages are now complete, the crash
  report and issue report dialogs included. Traditional Chinese, offered but
  never built, now works; Simplified Chinese, half English until now, is
  complete too (#448).
- **The dashboard setting says when it applies**: The Options Dialog now
  says beside the dashboard checkbox that turning it on or off applies to
  windows opened from now on; the windows already open keep theirs (#562).

## Bug fixes

- **A chart's time axis reads Timestamps the way the Log File does**: a series
  over the Log Format's timestamp field reads it like Go to timestamp and the
  Table View, so a year-less syslog chart no longer jumps back a year at New
  Year, and Log Lines written with `+02:00` and with `Z` plot the same instant
  at the same place. A hand-typed timestamp format keeps Qt's parser; a value
  a series cannot read is left out instead of being plotted at its line
  number, and the axis shows its times in UTC (#560).
- **The overview and Mark navigation follow what a wrapped view shows**: with
  text wrapping on, the overview's current-position marker covers only the Log
  Lines actually on screen, and next/previous Mark without a selection starts
  from a Log Line that is on screen (#545).
- **A click on the overview shows the Log Line clicked, with text wrapping on**:
  The Log Line lands in the middle of the view, its first Visual Line shown,
  also when a long wrapped Log Line sits just above it; before, that Log Line
  could push the one clicked out of the view (#544).
- **Search Limits stay as set when the Log File changes**: Limits narrowed by
  hand, by a time range or around the current line no longer turn into the
  whole Log File after the next load -- when the Log File grows, is reloaded,
  is read anew in another Encoding or is truncated. The Log Lines outside them
  stay subdued and an auto-refreshed Search keeps to them; a truncation cuts
  them back to the new end, and only when nothing of them is left are they the
  whole Log File. Limits that are the whole Log File still reach its new end
  (#555).
- **Scrolling up in the Table View leaves follow**: with follow on, moving
  the Table View away from its last Row -- with the wheel, by dragging the
  scrollbar, with Page Up or Ctrl+Home -- turns follow off, as it does in the
  Text View, so the next lines written to the Log File no longer snap the
  table back to the bottom. Turning follow on while the Table View is shown
  scrolls it to the last Row, and while following it stays there when it is
  made shorter or its font grows; a key that moves nothing, such as Shift,
  leaves follow on (#543).
- **QuickFind no longer crashes when its view closes during a search**: a
  QuickFind message still on its way -- the search's progress, or that it was
  interrupted -- is dropped when the view it belongs to is closed first,
  instead of reaching the closed view and crashing the app (#565).
- **QuickFind in the Table View goes on from the selected characters**: Find
  next and previous start from the characters selected in a cell, as they
  start from the selection in the Text View, so a second match in another
  column of the same Row is no longer skipped, and a match is shown selected
  in the cell that holds it rather than in the first cell the pattern
  matches. A match that runs across two columns, or lies in text no column
  shows, selects its Row (#547).
- **A double-click selects the same word in the Table View as in the Text
  View**: a word is letters, numbers and connector punctuation in both, so
  `foo‿bar` is one word in the Table View too, and a double-click on a space
  or another separator selects nothing instead of that one character (#546).
- **The Table View shows the Marks and Matches of the Search in front**: After
  another Filtered View tab is brought to the front, or a Search is kept and a
  new one started, the Table View shows that Search's Marks and Matches instead
  of those of the Search before it, and closing a tab no longer leaves the
  Table View or the tab's Search behind in memory (#518).
- **A Search matches a Log Line as it is displayed**: in a Log File with CRLF
  line ends, `foo$` now finds `foo` at the end of a Log Line, and `^alpha`
  finds the first Log Line of a UTF-8 Log File that starts with a byte order
  mark, in the application and in `logsquirl_grep`, in every Encoding. The
  display, the Search and `logsquirl_grep` read a Log Line as the same text:
  without its line feed, the carriage return that ends it or byte order marks
  that start it (#522).
- **The same Search finds what the Log File reads now**: after choosing
  another Encoding or turning the hiding of ANSI color sequences on or off,
  running the same Search again searches the Log File anew instead of showing
  the Matches it found before, in the current Search and in every kept one.
  A Search repeated on an unchanged Log File is still answered from the cache
  (#520).
- **QuickFind searches the Table View when it is shown**: With the Table View
  shown, the QuickFind bar searched the hidden Text View, and the Table View
  did not move. It now selects the Row of each match in turn, from the current
  Row, forward, backward and while typing; the Filtered View is still searched
  when it had the focus, and leaving QuickFind gives the focus back to the
  Table View. "Find next / previous" from the Table View's context menu and
  the QuickFind bar share the pattern and the direction (#523).
- **Uninstalling on Windows leaves nothing behind**: the uninstaller left
  empty `platforms` and `styles` folders, and so the `logsquirl` folder
  itself, under Program Files, and the installing user's *Send to* shortcut.
  It now removes all three (#506).
- **A merged view on Windows keeps lines written right after the merge**:
  lines written to a source in the moment its merge began (within the same
  ~15 ms modification time tick) now appear in the merged view. Windows only
  reports a change when the modification time moves, so they could stay out
  until the next write; the merge now checks each source's size and
  modification time once more shortly after it starts watching it (#500).
- **The Command Palette opens**: `Ctrl+Shift+P` (`Cmd+Shift+P` on macOS) and
  the new `Tools->Command Palette...` entry open it. Nothing was bound to the
  shortcut before, although the shortcut settings listed it. Rebinding it in
  the shortcut settings changes the key that opens it (#484).
- **An unknown default encoding in the settings is reset**: a stored
  encoding the application does not know (for example `encodingMib=2013`) is
  set back to Auto at startup, saved, and named once in the log. Attaching a
  Log File falls back to the locale encoding, with a warning, as opening one
  already did (#488).
- **Bunyan and Pino formats removed**: Both were listed as built-in Log Formats
  but could never be recognized, because Format Recognition only understands
  regular expressions and neither had one. LogSquirl now ships 22 built-in
  formats, all recognizable. JSON Log Lines are tracked separately (#460).
- **A merged Log File follows its sources**: The merged tab was a one-time
  snapshot that went stale while its sources kept growing. It is now rebuilt
  when a source changes (lines of a truncated source leave it), and the tab is
  named "Merged" or "Merged (dedup)" instead of after the temporary file
  (#432).
- **Selecting a Log Line no longer hangs on large Log Files on macOS**: With
  the Table View of a large Log File and an app on the Mac that uses the
  accessibility features, every click, double click or dragged selection in
  any view took seconds. The Table View no longer tells the accessibility
  clients which Row is selected, because Qt then rebuilt an accessibility
  element for every Row. A click takes milliseconds again (#425).
- **The close button of a tab is square again**: The red fill under the mouse
  was 14x20 pixels around a 16-pixel icon, taller than it was wide and larger
  than the button it belongs to. Its right margin was taken off the drawn box
  without anything taking off as much above and below (#418).
- **Menu icons on macOS**: macOS draws the menu bar's menus in the system's
  appearance, not the Theme's, so a dark Theme's white icons sat on a light
  menu and were hard to make out (and a light Theme's dark ones on a dark
  menu). Those menus now carry no icons on macOS, the way macOS menus usually
  look; the toolbar keeps its icons (#421).
- **Check marks on Windows**: A checked box was an empty filled square in
  the Windows build. The Themes draw check marks, arrows and close buttons
  from SVG files, and the Windows packages lacked Qt's SVG support; the
  installer and the portable zip now ship `Qt6Svg.dll` and its plugins (#427).
- **A Log File that failed to load in a background tab says so**: When a Log
  File failed to load while another tab was in front, showing its tab showed
  an empty Log File as loaded. It now offers to report the failure and closes
  the tab, as a failure in the tab in front does; a tab still loading shows
  as loading, not as loaded (#540).
- **A restored Session opens on the tab that was in front**: The Session now
  remembers which tab of a window was in front, and restoring it shows that
  tab and loads its Log File first, instead of the last tab. A Session saved
  by an earlier version still opens on its last tab (#542).
- **One click in the Filters panel runs one Search**: Choosing filters in the
  Filters panel ran the Search twice, the first one thrown away. It now runs
  once, and only when *Run search on add or replace pattern* is on, as for
  adding a word to the Search; otherwise the pattern waits in the Search line
  for Enter (#538).
- **Closing every tab reaches the first Log File when the dashboard is off**:
  With the dashboard turned off the first tab holds a Log File, and Close
  all, Close others, Close to the left, Close all in group, Merge All Left,
  a middle click on the first tab and closing the window all skipped it: it
  stayed open, and a Session with several windows still listed it as open
  after its window had closed. Every one of them now reaches it; with the
  dashboard on, none closes the dashboard (#535).
- **A closed merged tab stops its rebuild**: A merged Log File is rebuilt
  when one of its sources changes. Closing its tab now stops watching the
  sources and removes the merged temporary file, which before stayed on disk
  and kept being rewritten until the window closed (#537).

## Build and packaging

- **Qt 6.11.3**: All packages are built with Qt 6.11.3 instead of 6.11.2, and
  the Windows, macOS and AppImage packages bundle it; the release SBOM names
  it. It fixes CVE-2026-79680, an authentication bypass in the password check
  of the Qt VNC Server platform plugin. LogSquirl never used that plugin, and
  no package carries it: the AppImage bundles only the xcb platform plugin, and
  its build now fails if any other platform plugin, VNC above all, ends up in
  it (#514).
- **The Windows programs and the installer are called LogSquirl**: The version
  resource of `logsquirl.exe`, `logsquirl_portable.exe` and
  `logsquirl_grep.exe` gives LogSquirl as the product name instead of
  "logsquirl log viewer", and the installer now has a version resource too,
  with the same product name, version, company and copyright (#445).
- **`logsquirl_grep` ships with LogSquirl**: Every build built the command line
  tool and no package carried it. It is now installed beside the application in
  the deb, the rpm, the AppImage, the Windows installer and the portable zip,
  and on macOS it sits in the app bundle, where it is called as
  `/Applications/LogSquirl.app/Contents/MacOS/logsquirl_grep`. The user guide
  documents the tool and its options, including that matches go to stdout and
  log messages to stderr (#430).
- **No library is named twice on the link line**: A macOS build of every target
  ended in `ld: warning: ignoring duplicate libraries`, fourteen archives across
  four executables, because a library that already arrives transitively was
  named a second time. Those mentions are gone. `src/app` keeps the TBB
  dependency `main.cpp` really uses, now through an interface target that
  carries TBB's headers and definitions without naming its archive again.
  Linux and Windows link unchanged (#450).

- **LogSquirl no longer ships Qt5Compat**: The engine decoded and detected text
  through `QTextCodec`, which forced the deprecated Qt5Compat module onto every
  package. It now uses Qt 6's own converters through a small `TextEncoding`
  type, so the deb no longer depends on `libqt6core5compat6` and the Windows
  installer and portable zip no longer carry `Qt6Core5Compat.dll`. The
  Encoding menu offers the same Encodings, and the Encodings the settings and
  the Index cache store by name or MIB enum still resolve. Legacy Encodings
  (Windows code pages, ISO-8859, CJK) are read through the ICU or iconv of the
  Qt in use; the Qt packages for macOS have neither, so there they are read
  through the iconv of macOS (#442).

## Internal

- **The Open Log File is the one way into a Log File**: Marks, the Search
  Limits and every Policy reach a Log File through its Open Log File; the views
  follow the Search Limits it announces, and the Kept Searches pass on its
  report of the current Search instead of filtering reports themselves. The
  Crawler Widget reaches past it only to read Log Lines (#556, #557).
- **The index job queue is tested on its own**: the queue takes the index
  worker through a port, so a unit test drives it with a fake runner, without
  files, threads or polling waits (#550).
- **Loading progress follows the tab in front** is now pinned by a window test
  (#541; the behaviour came with #540).
- **An unknown default Encoding is resolved in one place**: a default
  Encoding in the settings that this build does not know (for example
  `encodingMib=2013`) is taken as the locale's where the Policies are derived,
  instead of by the log data, the index worker and the Open Log File each on
  their own. `logsquirl_grep` reads such a Log File in the locale's Encoding
  and exits with 0 as before, now pinned by a test. The text Encodings moved
  into a library of their own, so the settings no longer link the engine
  (#552).
- **A performance regression turns a run red**: a weekly `Performance`
  workflow builds master as it ships (RelWithDebInfo with LTO) on a
  GitHub-hosted runner and runs the whole e2e performance suite, the 10, 50
  and 100 MB files included. Each benchmark is compared with its median over
  the last six runs, so the check moves with the runners instead of with a
  baseline recorded on one machine; more than 30 % and 10 ms slower fails the
  run, and until six runs exist it only reports. Every result is committed to
  the `perf-data` branch, with a `trend.csv` for the trend over releases. The
  suite no longer passes a benchmark silently when `baseline.json` has no
  entry for it: it is skipped with the measured value (#441).
- **ThreadSanitizer runs in CI and blocks**: a `Sanitizers / tsan` job builds
  the tests with `-DENABLE_SANITIZER_THREAD=ON` and runs them next to the
  ASan/UBSan job, for every pull request and push to master, and fails the run
  like it (#439, #482). Its first runs reported about 1000 races and turned 80
  of about 780 test cases red. Nearly all were Qt, GLib and glibc racing with
  themselves: they are not built with TSan, so it cannot see their locks. The
  ctest runner now leaves out a report only when both racing accesses were made
  inside such a library (listed in `cmake/tsan.supp`, each with its reason);
  every report with an access in LogSquirl's code fails the case. oneTBB is
  built with TSan in a TSan build, and the suppression file lost its `race:`
  entries, which hid about 2200 reports from the Search and indexing flow
  graphs. Fixed in the code: a runnable queued to a pool thread now publishes
  its captures, which TSan could not see QThreadPool hand over (42 reports in
  the Search worker), a time lookup's worker shares the job whose cancel flag
  it reads, and the Team Folder no longer starts a Git that is not there, the
  path on which Qt's wait for the child hung under TSan. One race inside the
  oneTBB fork, fixed upstream, is suppressed by its own frame. No test case is
  excluded, and the TSan tests run in about 7 minutes instead of 19. See ADR
  0007. A canary test, `tsan_canary`, races on purpose in LogSquirl's code and
  checks on every TSan run that the ctest runner fails the case for it.
- **The TSan job runs against a Qt built with ThreadSanitizer**: a new CI
  image, `logsquirl-ubuntu-noble-tsan`, builds Qt from source with TSan, so
  TSan sees Qt's own locks and a race inside Qt, or on an object LogSquirl
  shares with Qt, fails the case instead of being left out. Only glibc is still
  left out. The image follows Qt's version with the others (#510). What it
  showed: the file watcher's poll thread kept running while the application
  object was destroyed at exit; it now ends first. A TSan build also builds
  mimalloc with TSan, which hid how a freed block passes between threads, and
  one lock-order inversion inside QtNetwork's TLS backends is suppressed by
  its own frame.
- **Coverage is measured, and the modules without tests got them**: `cmake
  --build <dir> --target coverage` in a build made with `-DENABLE_COVERAGE=ON`
  runs the tests and prints the line coverage of each module, from
  `scripts/coverage_report.py` (standard library only; `GCOV="xcrun llvm-cov
  gcov"` on macOS). A `Coverage` job does the same on master and on request and
  puts the table in its summary; it sets no threshold and is not part of `CI
  passed`. The Plugin Loader (every way a library fails to load, and the
  converter entry points), the Scratchpad (encodings, JSON and XML formatting,
  the number boxes, and the XML cases the accepted CVE-2026-15037 rests on),
  the compressed line storage (including its damaged disk cache) and the regex
  wrapper have tests of their own. (#444)
- **clang-tidy finds bugs, not only names, and runs in CI**: `.clang-tidy` now
  enables the `bugprone-*`, `clang-analyzer-*` and `performance-*` checks
  instead of only the naming check, with the reason for every excluded check
  written next to it. A new Tidy job in CI Build runs them over the C++ sources
  under `src/` that a pull request changes (a changed header selects its whole
  module) and fails on any finding; a manual run analyses every source, and
  `.github/scripts/run-clang-tidy.sh` does the same locally. The findings that
  existed are fixed: a use after move in the Highlighter editor, unchecked
  optional accesses, string views passed without their size, a thrown type
  outside `std::exception`, floating-point loop counters in the chart axes,
  dead stores and a few missing moves. The naming check stays configured but
  off, because about 400 existing names break it (#440).
- **The tests run on Catch2 v3**: Catch2 v2 is end of life. v3 is pinned by
  commit like every other dependency, Renovate keeps tracking it, and the 135
  test files include only the Catch2 headers they use instead of the one big
  `catch.hpp`. A clean build of the test targets takes about 14 % less CPU time
  than before. The 622 tests are the same, with the same names, and the test
  case discovery lists them with v3's `--list-tests --verbosity quiet` (#443).
- **Third-party code no longer drowns the project's own warnings**: The CPM
  packages were compiled with whatever warnings the project sets for itself, and
  a Windows build printed 1210 warnings out of them plus 394 command line
  warnings on top, so a new warning in LogSquirl's own code was one line among
  sixteen hundred. Third-party code is built without warnings now and its
  headers are system headers, and the three packages that turned warnings back
  on for themselves -- streamvbyte's `/Wall`, uchardet's `-ffloat-store` and the
  hyperscan fork's `-fpermissive` -- are asked not to. A new test fails if the
  flag that does it ever reaches LogSquirl's own targets, or stops reaching a
  third-party one (#452).
- **A warning from the link step fails the build**: LogSquirl builds with link
  time optimization, so the compiler generates code a second time at the link
  step -- and `-Werror` never reached that command line, because CMake puts a
  target's compile options on its compile lines only. GCC 12 and 13 printed
  `-Wstringop-overflow` on every appimage and noble run with everything staying
  green -- and so, it turned out, did GCC 14 on a fourth job nobody had looked
  at. The link step now fails on a warning too, on GCC and Clang. That one
  diagnostic is a GCC bug rather than a finding about this code, and is recorded
  as accepted with the versions it applies to and a guard that takes it back at
  GCC 16 (#454, `docs/adr/0009`).
- **Every source file of the project is built with the project's warnings**: Two
  MODULE libraries the tests load, the Plugin UI Port probe and the slow
  converter plugin, linked neither `project_warnings` nor `project_options`, so
  nothing checked their code at all and MSVC's C4996 on `getenv` was neither
  warned about nor suppressed the way the rest of the project does it. Both are
  built with the project's warnings and options now, and a new test fails if any
  target under `src/` or `tests/` compiles the project's code without them (#451).
- **The ctest discovery script sets the policies it relies on**: Every Linux CI
  run printed a CMP0007 developer warning eight times while ctest read its test
  list -- the only CMake warning that came from this project's own code. The
  script runs with `cmake -P` and inherits no policy from the project, so it now
  sets the two it relies on itself. Test discovery finds the same tests (#453).

## Documentation

- **Silent install for administrators**: the user guide says how to deploy the
  Windows installer without a dialog, for example through Intune: `/S`, `/D=`
  for another directory, the Uninstall key to detect the version (in the
  32-bit view of the registry), `Uninstall.exe /S`, and what an install as
  SYSTEM means for the *Send to* shortcut. CI installs, upgrades and
  uninstalls the installer this way on every build (#506).
- **A privacy policy that says what LogSquirl sends**: `PRIVACY.md` and the
  website's privacy policy list the update check (what it downloads, when, and
  how to turn it off), the crash reports sent only with consent and what they
  contain, and what uses the network only when asked: plugins, Open from URL
  and the Team Folder. The crash dialog's *Privacy policy* link opens it
  instead of `SECURITY.md` (#445).
- **A code signing policy**: The README, the website and the release notes say
  which Windows files are to be signed through the SignPath Foundation, who
  approves a signature, and link the privacy policy (#445).
- **A first bug report has a form to follow**: A report from outside arrives
  through an issue form that asks for the version, the operating system, how
  LogSquirl was installed and the size and kind of the Log File, the fields the
  crash reporter already pre-fills. The feature form asks what the reporter is
  trying to find out in their logs rather than what the app should do, and
  questions are pointed at the Q&A discussions, vulnerabilities at a private
  security advisory (#447).
- **The README says how LogSquirl differs from klogg**: A short section under
  "About the project" names klogg's last stable release (22.06, June 2022),
  lists what LogSquirl adds in its stable releases and in the next release, and
  what it gives up: Qt 5, Intel Macs and macOS before 15, and a Chocolatey
  package (#503).

# v26.10.0-beta2 (2026-09-23)

## Changes

- **Homebrew**: On a Mac, `brew install --cask 64x-lunicorn/tap/logsquirl`
  installs LogSquirl from its own Homebrew tap, and `brew upgrade` updates
  it. The cask installs the same signed and notarized DMG as the release
  page, for Apple Silicon and macOS 15 or later; `brew uninstall --zap`
  also removes settings, caches, formats and plugins (#377).
- **Homebrew cask follows every stable release**: CI Release sets the cask to
  each stable release as soon as it is published, after checking that it
  installs, so `brew upgrade` offers it right away; betas stay out of the
  cask (#378).
- **Windows Search uses AVX2 where the CPU has it**: The release build ships
  Hyperscan twice, as `hs.dll` for SSE4.2 and `hs_avx2.dll` built with
  `/arch:AVX2`, and loads the one the CPU supports at the first Search;
  MSVC has no equivalent of Vectorscan's Linux fat runtime, so this is a
  run-time choice between two DLLs instead. A CPU without AVX2 still gets the
  SSE4.2 build it always had (#281).
- **mimalloc, process-wide**: A `LOGSQUIRL_MIMALLOC_OVERRIDE` option lets
  mimalloc serve `malloc`/`operator new` for the whole process, Qt included,
  where its override mechanism actually works. Wired for Linux and Windows;
  refused on macOS, where both of mimalloc's documented override mechanisms
  were measured and found broken (one never reaches Qt's allocations, the
  other crashes AppKit at startup) (#282).
- **Smyck theme**: A fourth theme, after the SMYCK terminal color scheme
  (https://color.smyck.org/): a dark theme in its background, its grays and its
  ANSI colors, with the same sizes and shapes as Dark. Choosing it also colors
  the nine color labels in SMYCK's colors, and choosing another theme colors
  them back; a color label you picked a color for yourself is left alone
  (#353).
- **Smyck Light theme**: The same scheme on light surfaces, for a bright room:
  SMYCK's light white as the window color, its background as the text color,
  its selection color as the accent and its ANSI colors for status, errors and
  links. It carries the same color labels as Smyck, so switching between the
  two leaves them alone (#353).
- **Themes differ in color only**: Light and High Contrast use Dark's sizes
  and shapes (combo box arrow, menu item padding and icon offset, tab add
  button); High Contrast keeps only its thicker borders and outlines. The tab
  close button is neutral in every Theme and red only on hover, the toolbar
  path field reads as a read-only field with a visible edge, and combo box
  popups highlight their current item the same way in every Theme (#264).
- **Flatter look**: Within the same layout, panes, header cells, tool bars and
  the status bar have no boxes; areas are separated by surface colors, and
  group boxes are bold section titles. Inputs and buttons have 4 px corners,
  menus, popups and tooltips 6 px. Tabs are flat with the selected one
  underlined, and their close button shows on the selected tab and under the
  mouse. A dialog's default button is filled in the accent color. Scroll bars
  are 8 px wide. Dark uses five steps of gray, and a Dark palette saved by an
  earlier version no longer keeps the old, darker window color. High Contrast
  keeps square corners and every border; its default button is not filled but
  shows yellow text, and focus in yellow like every button (#265).
- **Dashboard**: The dashboard uses the application font instead of fixed
  small sizes, shows Recent Files, Favorites and Plugins as cards in one
  column, and emphasizes Open File as the primary action (#266).
- **Less work per line**: Logging does not flush after every message; encoding
  detection reads a 256 KB sample instead of the whole 5 MB block; expanding
  tabs, painting ASCII text and line numbers, and extracting Log Format fields
  do less work per line; Sentry's debug output is on only in debug builds
  (#304).


- **Themes are token sets**: Light, Dark and High Contrast are each defined
  by one set of named tokens, from which both the Qt palette and the
  application stylesheet are generated (one stylesheet template replaces the
  three hand-written `.qss` files). Their look is unchanged.
- **System theme**: The new "System" style follows the operating system's
  light or dark color scheme, also when it changes while LogSquirl runs.
- **Theme changes without a restart**: Choosing a theme in the Options dialog
  applies it at once to every open window, including icons, tab bars, dialogs
  and a floating sidebar; only a language change still asks for a restart.
- **User stylesheets apply on top**: A `dark.qss`, `fusion-light.qss` or
  `high-contrast.qss` in `<AppConfigDir>/themes/` is now added after the
  built-in stylesheet instead of replacing it, so it only needs the rules it
  changes. The `[dark]` settings group can override any Dark token by name.
- **Widgets follow the theme**: High Contrast and System (on a dark operating
  system) now show the light icons in the toolbar, the tab close buttons and
  the sidebar title bar, like Dark does. The tab close-button hover color, the
  plugin status badges and the welcome page's plugin status come from the
  theme's tokens (`CloseButtonHover`, `StatusOk`, `StatusWarning`,
  `StatusInactive`, `StatusInfo`, `StatusText`), so High Contrast gets its own
  colors for them.

- **Grown Log Files index only what was added**: With the index cache on,
  reopening a Log File that has grown since its Index was cached indexes
  only the appended part, starting from the last cached Log Line, as long as
  the start and the cached end of the file are unchanged. Progress starts at
  the cached share and never goes backwards; any other change to the file
  still indexes it in full.
- **Index Cache housekeeping**: The index cache now removes the entries it
  lets go of least recently opened first, not least recently written. An
  Index larger than the whole cache size limit is not written, so it no
  longer pushes existing entries out, and the entry just written is never the
  one removed. A Log File under the temporary directory is not cached also
  when it is reached through a symbolic link (such as `/var` and
  `/private/var` on macOS), and a Log File that is only locked for the moment
  keeps its cached Index.
- **One context menu for both Presentations**: The Text View and the Table
  View offer the same context menu entries in the same order. The Table View
  gains Find next, Find previous, Set search start, Set search end and Clear
  search limits; only Set selection start and end stay with the Text View. In
  the Table View, the search entries, Color Labels and the scratchpad act on
  the selection (a double-clicked word, or the selected Rows as tab-separated
  cells) instead of the text of the cell that was right-clicked. Mark, Copy,
  Copy with line numbers, the scratchpad entries and Save selected to file
  are disabled while nothing is selected.
- **Reload recognizes the Log Format again**: Reloading a Log File runs
  Format Recognition again, so an edited user-defined Log Format is picked up
  by a reload.
- **Recording shortcuts**: In the Options dialog's shortcuts table, a
  shortcut is recorded by clicking its cell or pressing Enter on it; the
  "..." button beside each cell is gone. Escape or Tab cancels the recording,
  and Backspace, Delete or the clear icon clears the shortcut. A recording
  holds one key combination: shortcuts made of several key combinations can
  no longer be recorded, but existing ones are kept. Shortcuts are stored as
  portable text such as `Ctrl+O`; shortcuts stored in the native form still
  load.
- **Search line and sidebar width**: The Search line keeps room for about 20
  characters while the sidebar is open; when the Search row runs out of
  width, the visibility box shrinks and the match count is shortened first
  (the whole count is in its tool tip). The sidebar opens at about a quarter
  of the window instead of almost half, and the width it is left at is saved
  with the window in the Session and used the next time it opens.
- **Line numbers and bullets follow the Theme**: The bullet zone and line
  numbers of the Text View and the Filtered View take their colors from the
  Theme (Tokens `ViewportMargin`, `ViewportMarginBorder`, `LineNumberText`,
  `Bullet`, `BulletOutline`) instead of a fixed dark gray with white numbers.
  In Light the margin is now light gray with dark line numbers; Match and
  Mark bullets keep their own colors.
- **Readable controls in every Theme**: Radio buttons and sliders are drawn
  from the Theme's Tokens, so they no longer vanish in Dark and High
  Contrast. Check boxes are 16px in every Theme (the Options dialog no longer
  changes height with the Theme), show a muted check mark when disabled and
  a dash when partly checked. The Command Palette's category badges and
  shortcuts stay readable in every Theme, also on a selected row, and Matches
  and Marks standing for few Log Lines stay visible in the overview on dark
  backgrounds.
- **High Contrast states**: A checked button in the Search row shows a dark
  icon on its yellow background, a progress bar's filled part is black with
  a yellow outline so its label stays readable, a hovered push button shows
  its text in yellow, and a disabled push button has a dashed border.
- **Theme colors for the remaining widgets**: The pull-to-follow bar, the
  chart tooltip, a conflicting shortcut, an invalid or failed Search and the
  overview's highlight frame are drawn in Theme colors (new Tokens
  `PullToFollowStripe`, `ErrorBackground`, `ErrorText`), and the hints on the
  welcome page and in the Plugins dialog use the secondary text color.

- **Scrolling through wrapped Log Lines**: With text wrapping on, the mouse
  wheel (also with Alt), the arrow keys, Page Up/Down and selection
  autoscroll move by Visual Lines, so a Log Line taller than the Viewport can
  be scrolled through to its end. Page Up/Down move by one Viewport height.
  The scrollbar still counts Log Lines. When the view starts partway through
  a Log Line, its upper rows show no bullet and no line number.
- **Bottom of a wrapped view**: At the bottom of the scrollbar, with the
  arrow keys, the wheel, Page Down and follow mode, the last Visual Line of
  the Log File sits exactly on the last row, also when the last Log Line is
  taller than the Viewport. A short Log File whose Log Lines wrap past the
  Viewport can now be scrolled.
- **Reading position kept on re-wrap**: Resizing the window, changing the
  font or showing line numbers keeps the text that was on the top row at the
  top, also partway through a wrapped Log Line. A view at the bottom stays at
  the bottom.
- **Jumps move the view only when needed**: Going to a line, to the next
  Match or Mark, to a QuickFind result, or selecting a Log Line in the
  Filtered View leaves the view where it is when the target is already fully
  visible. Otherwise the target is put on the top row instead of in the
  middle. A click on the overview strip still centres its Log Line.
- **Mark and Match rows in the Table View**: The Table View colors the
  background of a Row that is a Match, a Mark or both, in the colors of the
  Text View's bullets. Whole-line Highlighters and Search Limits take
  precedence, and Context Lines are dimmed.
- **Table View colors like the Text View**: A whole-line Highlighter colors
  the whole Row, Matches of the Search are highlighted in their cells, Rows
  outside the Search Limits are subdued, and a partly selected Row keeps its
  Highlighter colors outside the selection. A Context Line stays dimmed when
  it is selected as a whole.
- **QuickFind matches the Log Line as written**: QuickFind looks at the Log
  Line's own characters instead of the text with tabs expanded, so a pattern
  for a tab finds tabs, and a pattern for spaces no longer finds the spaces
  a tab is drawn as.
- **Saving lines to a file**: While the lines are saved, the progress dialog
  keeps updating and Cancel stops the save at once. A cancelled or failed
  save leaves the destination file untouched. A save from the Filtered View
  writes the Log Lines shown when it started, even if a Search or Mark change
  arrives during it.
- **Copying**: Copying with nothing selected leaves the clipboard as it was,
  and both Presentations copy a null character in a Log Line as a space.
- **Filtered View navigation**: Jump to bottom in the Filtered View selects
  the last Log Line it shows. With nothing shown, jump to top and Mark
  navigation do nothing.
- **Saved Marks applied once**: The Marks saved with the Session are applied
  when the Log File is first loaded. Reloading the Log File clears the Marks
  and no longer brings the saved ones back.
- **Failed Search**: A Search that fails shows "Search failed" and offers to
  report the problem; it used to stay running forever.
- **Faster Searches**: A Search prepares its pattern once instead of twice,
  and a Search with few Matches finishes about a third faster (measured on a
  Log File of 2 million Log Lines).
- **Faster indexing**: Log File blocks are parsed on several cores with one
  scan for line feeds and tabs, and reading Log Lines no longer waits for the
  indexer. The longest-line width of lines with tabs is now the real tab-stop
  width, so the horizontal scroll range fits them exactly.
- **Following a Log File reads only what was added**: a growing Log File is
  checked from its start and end instead of being read in full on every
  change.
- **Faster reads**: Quick Find, the Filtered View, saving displayed lines and
  the grep command line tool read Log Lines in batches; hiding ANSI color
  sequences, patterns Vectorscan rejects and Log Files in UTF-16 or Latin-1
  no longer decode or compile per Log Line.
- **Smoother views**: scrolling redraws only the Visual Lines it uncovers,
  Quick Find typing, Highlighter changes and Search progress repaint without
  reading the Log Lines again, a running Search updates the displayed lines
  and the overview by what changed, and the Table View decides a row's colors
  once per row.
- **Charts with millions of points**: a chart follows a growing Log File by
  extracting only the new Log Lines, draws only the visible range and finds
  the point under the mouse by binary search.
- **Faster startup**: a restored Session loads the current tab first,
  settings are read once, plugins load once after the first window shows,
  and a second instance hands its Log Files over at once.
- **Release builds**: Windows and Linux releases are built with full
  optimization, link-time optimization covers every LogSquirl library, and
  mimalloc is updated to 2.5.2.
- **Benchmarks against master**: a manually started CI workflow builds a
  branch and master optimized and reports their benchmarks side by side.

## Bug fixes

- **A reload is not lost to a change on disk**: A reload asked for while the
  Log File was still being indexed or checked waited in a slot the next change
  on disk overwrote with a check, and when that check found nothing changed in
  what the Index covers, the reload never ran -- a rewrite in place went
  unseen, and an Encoding chosen meanwhile was dropped. The log data now
  decides which of two index jobs waits by one rule, strongest first: Attach,
  explicit reload, automatic full reindex, check, partial reindex; an Attach
  takes the Encoding a reload forces. The "truncated" state the log data kept
  so a truncation would not be lost the same way is gone (#395).
- **Filter frequency follows the Search's Match case and regexp groups**:
  With Match case off, Show Filter Frequency counts a word in any case, so a
  Search for `error` charts the `Error` and `ERROR` lines too; the series
  keeps this across a restart. A regexp Search is split only at a top-level
  `|`: `(a|b)c` is charted as one series instead of nothing, a `|` inside a
  character class, escaped or inside `\Q...\E` stays part of its
  alternative, and `x|y` is still charted as two series.
  Other chart series match case as before (#411).
- **Filter frequency counts what a logical Search matches**: Show Filter
  Frequency reads the sub-patterns of a logical Search the way the Search
  does, with the same parser: an escaped quote `\"` and the backslashes
  before a quote are unescaped, `"a or b"` stays one sub-pattern, and
  sub-patterns joined with `and` or `not(...)` are charted too, each on its
  own, the excluded one included. With regular expressions off the
  sub-patterns are counted as fixed strings, not as regexps. Plain and
  non-logical regexp Searches are charted as before (#410).
- **Adding a word to a plain Search keeps both words searchable**: With
  neither regular expression nor logical combination on, adding a word to a
  non-empty Search, or combining several Predefined Filters, switches the
  logical combination on and gives `"alpha" or "beta"` instead of
  `alphabeta`, which matched neither word's Log Lines. Adding a word to an
  empty Search, or using a single Predefined Filter, stays plain; the
  regexp and logical combination modes are unchanged (#408).
- **Excluding a word from an empty Search gives not("word")**: Excluding a
  word from an empty Search Line in plain text or regexp mode gives
  `not("word")` instead of `"" and not("word")`, and switches the logical
  combination on as before (#407).
- **Stopping a Search says how many Matches it found**: After Stop, the
  Search Line says how many Matches the Filtered View holds, "1 match found"
  or "7 matches found", instead of always "0 match found". The same after a
  reload, a Log File truncated on disk or switching auto-refresh (#406).
- **A word ending in a backslash keeps a logical Search valid**: In the
  logical combination mode a run of backslashes right before a quote of a
  sub-pattern is now written and read doubled: adding a word such as
  `C:\temp\` to the Search, excluding it or replacing the Search with it
  writes `"C:\temp\\"`, and a regexp Predefined Filter ending in `\\`
  combines the same way, so the Search matches instead of failing with
  "Pattern has unmatched quotes". A
  backslash anywhere else is read as written, so `"\d+"` still matches digits;
  only a hand-written pattern with two or more backslashes right before a
  quote is read differently (#405).
- **A word with quotes keeps a logical Search valid**: Adding a word that
  contains a `"` to the Search, excluding it, replacing the Search with it or
  combining Predefined Filters with it in the logical combination mode writes
  the inner quote as `\"`, so the Search runs and matches the word with its
  quotes instead of failing with an error in the expression. Excluding a word
  from a Search that is not a logical combination and contains a quote gives a
  valid one too (#398).
- **File watch polling stops stalling the UI**: The poll tick now runs on a
  thread of its own and stats each watched file with no lock held, instead of
  holding the file watcher's lock across every `QFileInfo` stat on the thread
  that owns the UI. With many open Log Files, or files on a slow or network
  drive, adding or removing a watch as a Log File is opened or closed no
  longer waits behind the poll (#322).
- **A local build knows its own version**: A build made without a version in
  the environment -- every build a developer makes -- called itself 26.7.0
  while the release it was cut from is 26.07.0: CMake dropped the leading zero
  of a version component below `cmake_minimum_required(VERSION 3.16)`, where
  policy CMP0096 keeps it. The project now asks for 3.16, so `--version`, the
  Windows resource and the handshake between two instances all spell the
  version the way `CMakeLists.txt` does. Releases, which are handed their
  version, were never affected (#372).
- **`--version` says which version it is**: Asking either binary for its
  version printed only its own name. The desktop application on macOS was the
  one place it worked, and by accident: Qt fell back to the application
  bundle's property list. Both binaries now report the version, the build date
  and the commit they were built from (#368).
- **Backreferences in a pattern**: A pattern that refers back to one of its own
  groups, such as `(ERROR) \1`, now finds the Log Lines that repeat the
  captured text. A Search with one was refused as invalid, complaining about a
  group that is plainly there, and a Color Label with one quietly colored
  nothing: every pattern was compiled without capturing groups, which leaves a
  backreference with nothing to refer to. Only a pattern that uses a
  backreference now captures, so every other pattern keeps the faster
  capture-free path (#336).
- **Reloading a Log File reads it again**: A Log File rewritten in place with
  the same size was still shown as it was indexed when its modification time
  had not changed -- on a file system with coarse timestamps, or one that
  writes the time late. Reloading it now compares every byte the Index was
  built from, and reads the Log File again where they differ. Opening and
  following a Log File are unchanged, and so is what following a growing one
  costs (#337).
- **`logsquirl_grep -d` prints its debug output**: Asking the command line
  tool for debug output aborted it instead. Reading the settings looked up the
  main font in the font database, which only the desktop application has, and
  the log line that does so is written only once `-d` raises the log level --
  so the flag had apparently never worked (#345).
- **Log Lines are drawn in the font you chose**: At startup the main view drew
  its Log Lines in the system UI font, in rows laid out for another font, so
  each row painted over the descenders of the row above it. The view now draws
  in the font it was given, whatever a Theme's stylesheet does to the widget's
  own font (#354).
- **The Viewport shows every column that fits**: A Log Line now runs to the
  right edge of the Viewport instead of stopping a few characters short of it,
  and a click lands on the character under the pointer however far right it
  sits. Columns are measured with the advance the text is painted with, which
  Qt counts in fractions of a pixel; measuring them in whole pixels lost a
  fraction per column and whole characters across a Viewport (#352).
- **Multi-frame .lz4 files**: A `.lz4` Log File made of several frames
  (block-streamed output, concatenated files) opens completely instead of
  stopping after the first frame, and a truncated or corrupt one reports an
  error instead of loading partially (#325).
- **A last Log Line that stopped matching**: When a Log File grows, its last
  Log Line may have been incomplete when it was searched. If it matched then
  and does not any more once it is complete — with an exclude pattern, say —
  the Search drops its Match when it searches that Log Line again, and the
  match count and the Filtered View follow instead of keeping a line that no
  longer matches (#330).
- **A Search superseded before it started**: A new Search that was superseded
  before it got to run — several patterns typed in quick succession, say — left
  the results of the Search before it in place. A Search continued right after
  it, as one following a growing Log File is, then went on from those results
  and showed the previous pattern's Matches beside its own; it now starts from
  nothing and shows only the Matches of the pattern it runs (#331).
- **Log Lines beyond 4 GiB within one block**: A Log File in which 128
  consecutive Log Lines span 4 GiB or more (one very long Log Line is enough)
  shows the right Log Lines; their positions in the Index are no longer
  truncated to 32 bits, which showed wrong Log Lines in a Release build and
  aborted a Debug build. The Index Cache format changes with it, so each Log
  File is indexed once more after the update (#321).
- **Main font**: Every Configuration uses the fixed-pitch main font style, not
  only the first one created, so the saved font does not depend on which
  settings were read first (#229).
- **A chart keeps its zoom**: A chart that follows a growing Log File keeps the
  view you zoomed or panned to instead of fitting the whole data again on every
  append. It fits the view again when a series is added, edited or removed, a
  preset is loaded, or you press Fit; a chart you never zoomed keeps following
  the data as before (#329).
- **Encoding in the grep command line tool**: `logsquirl_grep` reads its Log
  File in the Encoding the application detects for it, or in the one the
  settings force, instead of always reading it as ISO-8859-1. A UTF-8 Log Line
  with non-ASCII text prints as it is in the Log File rather than
  double-encoded, a UTF-16 or Latin-1 Log File prints as UTF-8 text, and a
  pattern with non-ASCII text finds its matches (#326).
- **Warnings of the grep command line tool**: `logsquirl_grep` writes its log
  messages to stderr instead of stdout, so a warning such as "Non LF
  terminated file" no longer lands between the matches. Its stdout carries
  only the Log Lines the Search matched and can be piped into another tool;
  the warnings are still shown, and `-d`/`--debug` writes its messages to
  stderr too (#327).


- **Multi-frame .zst files**: A `.zst` Log File made of several frames opens completely, and a truncated
  one reports an error.
- **Match count**: The match count stays exact while a Search follows a growing Log File.
- **Portable arm64 builds**: Apple Silicon and Linux arm64 builds target a portable CPU.
- **Plugins in every window**: Converter plugins handle the file extensions they declare, and plugin menu
  entries show in every window.
- **Marks of restored tabs**: A restored tab that had not loaded yet keeps its Marks when the Session is
  saved.
- **Search Limits in the Table View**: The Table View subdues exactly the Log
  Lines outside the Search Limits, like the Text View; it used to leave the
  Log Line right after the end of the limits unsubdued. The Filtered View no
  longer draws a Log Line shown before the start of the Search Limits as
  inside them.
- **Next and previous Mark**: In the Filtered View, "next Mark" now moves down
  and "previous Mark" up, as in the main view; they were swapped. In the main
  view, "previous Mark" no longer skips a Mark when the selected Log Line has
  none.
- **Kept Searches**: Color Labels, Search Limits and shortcut changes now reach
  the Filtered Views of kept Searches, not only the current one, and a
  Filtered View built for a newly kept Search starts with the current Color
  Labels and Search Limits.
- **Highlighter Set changes in every Log File**: Changing the Highlighter Sets
  re-colors the Color Labels of every open Log File, in every window, not only
  the current tab.
- **Zoom and settings reach every Log File**: A zoom changes the font of every
  open Log File and nothing else, and a changed font or shortcut in the
  Options reaches Log Files in background tabs without switching to them.
- **QuickFind on a whole-line selection**: A Table View Row selected as a
  whole now shows its QuickFind matches, as the Text View does.
- **Searching while loading**: A Search requested while a Log File is first
  loading now runs over the whole Log File once loading has finished.
- **logsquirl_grep failures**: The command line tool prints an invalid
  pattern, a failed load or a failed Search to stderr and exits with a
  non-zero code instead of hanging, and reports a missing Log File argument
  instead of crashing.
- **Plugin widgets at exit**: A status or footer widget a plugin had removed
  was still deleted with the main window. That could crash LogSquirl on exit
  when the plugin deleted the widget itself or its library was already
  unloaded, and each disable/enable of a plugin left a toolbar entry behind.
- **Widgets of a disabled plugin**: A widget or menu action a plugin
  registered from a background thread just before it was disabled no longer
  shows up after it is gone.

- **Crash with native file watching**: Closing and opening Log Files in the
  same directory with native file watching could corrupt memory and crash
  LogSquirl later, often during a Search. File watching now uses efsw 1.7.2,
  which fixes this on Windows and Linux.
- **Crash in QuickFind in the Filtered View**: QuickFind in the Filtered View
  could crash while a Search was adding Matches or Marks changed. It could
  also select a different Log Line than the one that matched when Marks
  changed during the QuickFind; it now goes on to the next displayed match
  instead.
- **Crash when logging from several threads**: Log messages written from
  several threads at once, as a running Search does, could corrupt memory and
  crash LogSquirl.
- **Search stalls**: A Search could stop making progress, most likely on a
  machine with few processor cores, and wait until another Search replaced
  it. It now always runs to completion.
- **Saving drops lines**: Saving a Log File or a selection whose line count is
  a multiple of 5,000 left out the last 5,000 Log Lines; a save of exactly
  5,000 lines wrote an empty file.
- **Cleared Marks in the Filtered View**: Clearing the Marks removes them from
  the Filtered View; they used to stay displayed.
- **Search results from another mode**: A Search could in rare cases show the
  cached results of the same pattern run as an exclude, boolean or plain-text
  Search.
- **Stale Context Lines**: Repeating an earlier Search shows the Context Lines
  of its own Matches instead of those of the Search before it, and clearing a
  Search removes its Context Lines.
- **Stopped Search**: A stopped Search no longer reports itself as complete,
  and its partial results are not reused for the next identical Search.
- **Search state after switching tabs**: Switching away from a tab while its
  Search runs no longer puts that Search's buttons, progress or a stale status
  line onto the newly shown tab.
- **Search settings reach every Log File**: A changed Search setting, such as
  the number of Context Lines, reaches every open Log File and the Filtered
  Views of kept Searches, not only the current tab. Changing a Highlighter Set
  no longer restarts file watching or rebuilds Context Lines.
- **Options applied during a run**: Applying the Options while a Log File is
  indexed or searched no longer changes that run partway through; the new
  settings take effect on the next one.
- **Fonts that are not fixed-pitch**: If the font chosen for Log Lines turns
  out not to be fixed-pitch on this system, for example because it is not
  installed and another one is substituted, the view uses a fixed-pitch font
  that is actually installed instead of drawing misaligned text. The Options
  still show the font that was chosen.
- **Clicks before the first paint**: A click or hover in a text view before
  it was first drawn is placed correctly; a click in the bullet zone could
  toggle a Mark by accident or fail to toggle one.

- **Search highlight colors are kept**: The main Search and QuickFind
  background colors chosen in the Options were saved but never loaded, so
  they fell back to their defaults on the next start.
- **Settings reach every open Log File**: Changing a main Search or QuickFind
  color re-colors every open Log File, and the View menu's line number and
  overview toggles change every open Log File, not only the current tab. A
  Log File being opened draws in the configured colors and font from its
  first frame.
- **Zoom keeps bold and antialiasing**: Zooming no longer drops a bold font
  or forced antialiasing, and zooming from a font size that is not in the
  offered list (such as one set in the settings file) steps to the nearest
  offered size instead of an arbitrary one.
- **Hiding ANSI color sequences**: Switching "Hide ANSI color sequences"
  updates the Presentations and Filtered Views of every open Log File at
  once, background tabs included, instead of only once something else
  repainted them.
- **Table View column widths**: Column widths saved for a Log Format survive
  reopening the Log File; they used to be overwritten by automatic sizing
  right after being restored.
- **Save selected to file in the Table View**: Saves the Log Lines of the
  selected Rows, independent of the Text View's selection.
- **Searching from the Table View**: Text sent to the Search from the Table
  View's context menu is no longer escaped twice.
- **Views after a Theme switch**: An open Text View repaints in the new
  Theme at once instead of keeping the previous Theme's colors until
  something else repainted it.
- **Theme details**: The spin box's up arrow points up in Light and High
  Contrast, and Dark no longer draws bright lines under the toolbar and above
  the tabs.
- **Shortcut conflicts**: A conflict in the first row of the shortcuts table
  no longer marks every shortcut cell once another shortcut is edited.

- **Update notifications**: A LogSquirl installed from a release is offered
  the newer stable release, and with "check for beta versions" also a newer
  beta; a LogSquirl running a beta is offered the next beta or the stable
  release. The option used to have no effect, and every notification linked
  to a "continuous" build page that does not exist. The notification lists
  the changes up to the offered release.

## Security

- **OpenSSL on Windows**: The Windows installer and portable zip ship OpenSSL
  3.5.8 LTS, which has no known vulnerabilities. LogSquirl 26.07.0 for Windows
  bundles OpenSSL 3.6.2, with 28 known vulnerabilities, three of them
  critical: CVE-2026-63073 (CVSS 9.8), CVE-2026-34182 (9.1) and
  CVE-2026-75803 (9.1); Windows users of 26.07.0 should update (#225, #199).
- **Update offers**: The update check offers a release only when its link in
  the update feed points to a LogSquirl release page on GitHub; any other
  link is ignored and logged (#222).
- **Crash report tool**: The crash report dialog's minidump tool is
  rust-minidump's `minidump-stackwalk`, downloaded at build time from a pinned
  release, checked against its SHA-256 and listed in the release SBOM. It
  replaces Breakpad executables of unknown origin that were committed to the
  repository; the dialog shows a readable crash report with the stack of each
  thread (#318).
- **SBOM of the AppImage**: The release SBOM lists the Ubuntu packages of the
  system libraries the AppImage bundles, with `pkg:deb` purls, so the
  vulnerability scan covers them (#227).


- **Qt 6.11.2**: All packages are built with Qt 6.11.2 instead of 6.10.3,
  and the Windows, macOS and AppImage packages bundle it. It fixes
  CVE-2026-9499 (Qt5Compat), CVE-2026-19248 (Qt XML), CVE-2026-76151 (Qt
  Network) and CVE-2026-6210 (Qt SVG).
  CVE-2026-15037 (Qt XML, QDom serialization, CVSS 2.9) is fixed only in Qt
  6.12.0 and is accepted as a known risk until then: LogSquirl re-serializes
  XML only to show it back to the user.
- **OpenSSL 3.5.8 LTS on Windows**: The Windows packages ship the OpenSSL
  DLLs from a pinned, SHA-256-verified OpenSSL 3.5.8 build, OpenSSL's
  long-term support line. They used to come from whatever Chocolatey offered
  when the build cache was filled; LogSquirl 26.07.0 shipped OpenSSL 3.6.2.
- **Signed checksums and build provenance**: Every release asset is listed in
  `logsquirl-<version>-sha256.txt`, which now covers all Windows, macOS and
  Linux packages, debug symbols and dependency archives, and uses plain file
  names so `sha256sum -c` works in a download folder. The checksum file is
  signed keyless with Sigstore
  (`logsquirl-<version>-sha256.txt.sigstore.json`), and every asset carries
  a GitHub build provenance attestation. The release notes have a
  "Verifying downloads" section with the `cosign verify-blob`, `sha256sum -c`
  and `gh attestation verify` commands.
- **SBOM**: Every release publishes a CycloneDX 1.6 SBOM,
  `logsquirl-<version>-sbom.cdx.json`. It lists the pinned dependencies of
  the released commit and the Qt, OpenSSL and ICU versions found inside the
  AppImage, the Windows zip and the macOS app, and is attested as the SBOM of
  every other asset.
- **Vulnerability scan before release**: The release SBOM is scanned for known
  vulnerabilities with grype, OSV and Qt's own list of security advisories.
  A critical finding, or a Qt advisory that NVD has not scored yet, stops the
  release until it is fixed or accepted with a reason and an expiry date.
  Master's dependencies are also scanned daily.
- **A release ships the tested build**: A release tag no longer rebuilds. The
  release takes the packages that passed CI on master for the tagged commit
  and checks that they belong to that commit and carry the tag's version.
  Only then are the macOS app and DMG signed, notarized and stapled, in a
  protected release environment; builds of pull requests and branches are
  never signed.
- **Pinned build inputs**: Every dependency fetched by CMake is pinned to a
  full commit, and the build tools downloaded in CI (among them linuxdeploy
  for the AppImage, NSIS, create-dmg, Boost and sentry-cli) are pinned to
  exact versions and refused when their SHA-256 does not match. The Linux
  build images are pinned by base image digest, scanned, and signed; CI
  verifies their signature before building with them.
- **Hardened CI**: Every GitHub Action is pinned to a commit, limited to an
  allowlist and audited with zizmor and CodeQL on every change; workflows run
  with a read-only token and the repository is rated weekly by OpenSSF
  Scorecard. The website is deployed over FTPS.

## Removed

- **Chocolatey package removed**: The Chocolatey package source is gone.
  LogSquirl was never published on Chocolatey: no workflow built the package,
  and its install script pointed to a download that no longer exists.

- **Lua plugin support**: The optional Lua scripting layer
  (`LOGSQUIRL_USE_LUA`) has been removed together with its Lua and sol2
  dependencies. It was off by default and its data-source and converter entry
  points were never called. Plugins are native shared libraries using the C
  ABI; a manifest whose `library` ends in `.lua` is now loaded like any other
  library and fails with the normal load error.

## Build and packaging

- **macOS releases carry line info**: The macOS release build now uses
  RelWithDebInfo, same as Windows and Linux since #280, so its dSYM resolves
  a symbolicated crash to a file and line instead of just a function; the
  build stays at full optimization, with the intermediate link-time
  optimization object kept for `dsymutil` to read (#340).
- **Linux packages declare Qt**: The DEB and RPM packages depend on the
  distribution's Qt 6 packages, with the Qt version LogSquirl is built with as
  the minimum. On a distribution with an older Qt the package manager refuses
  the install instead of LogSquirl failing to start; use the AppImage there.
  The packages no longer ship CRoaring's static library and headers (#226).
- **No fast math**: The build no longer uses `-ffast-math` / `/fp:fast`, so
  chart aggregation follows IEEE floating point rules (#304).
- **Packaging recipes pass options that exist**: The Arch recipe builds
  `RelWithDebInfo` instead of the misspelled `RelWithDebugInfo`, which CMake
  took as a build type of its own and so built without optimization and
  without debug information; the Gentoo ebuild passes
  `-DLOGSQUIRL_MIMALLOC_OVERRIDE=OFF` instead of the long-removed
  `-DLOGSQUIRL_USE_MIMALLOC=OFF`. A test compares every `-D` option under
  `packaging/` with the options the project declares, and every build type
  with the ones CMake knows (#333).
- **Hash-pinned Python tools**: Every pip install in CI and the build images
  uses hash-locked requirements with `--require-hashes`, and aqtinstall runs
  from a throwaway directory, so no stale Python packages (setuptools,
  msgpack) stay in the images. Renovate keeps the requirements and their
  hashes current (#317).


- **Fedora 44**: The installation of the Fedora RPM is now tested on
  Fedora 44, the release it is built on, instead of on Fedora 43.
- **Qt 6.11 build requirements**: Building with Qt 6.11 needs the
  qtdeclarative module installed as well, because Qt's `lrelease` links
  Qt Qml when it generates the translations.
- **Dependency updates**: Renovate keeps the CMake dependencies, Qt and the
  pinned tool versions current and recomputes their SHA-256 checksums;
  Dependabot covers the actions, build images, Python test packages and the
  website, which now builds with Astro 7.
- **Faster and stricter CI**: Builds on all platforms use sccache, the Windows,
  macOS and end-to-end jobs run in parallel, and one "CI passed" check gates
  merges. A clang-format check, an AddressSanitizer/UndefinedBehaviorSanitizer
  test run, one CTest test per Catch2 test case with JUnit reports, and job
  timeouts were added.

- **Release notes from the changelog**: The notes of a GitHub release are
  its section of this changelog, followed by how to verify the downloads. A
  release without a changelog section is stopped before anything is signed;
  26.07.0 was published with empty notes.

- **Release checks before merge**: A pull request is checked before merge
  for a valid update feed, a website that builds without broken links, a
  CHANGELOG entry (or the `no-changelog` label) and, when it changes the
  version, a complete release preparation. Every pull request now reports
  the required CI check, also one that changes only the website or the feed.
- **Website release pages**: The release overview, the home page and the
  sidebar are generated from the release pages, and a release's page goes
  live once its GitHub release is published. The 26.06 page names the
  published release, 26.06.1.

## Internal

- **The Search Session hands the Displayed Lines a matches delta**: With
  every state change the Search Session calls one callback, synchronously and
  right before it reports the change, with what changed in its Matches: the
  outcome (discarded, arrived or completed), the Matches added (none when they
  were replaced) and those removed, pointing into its own bitmaps for the
  length of that call. The Displayed Lines apply it in one call. The two
  getters that were valid only while the state change was being reported, and
  the switch over the Search's phase in the log filtered data, are gone; no
  bitmap is copied and the callback runs on the thread the state change
  always did (#400).
- **The Displayed Lines keep the length of every Mark**: A Mark is added with
  the length of its Log Line, and when Log Lines change from some line on the
  Displayed Lines read the lengths of the Marks from there again through a
  length function they are handed. The separate Mark length structure the log
  filtered data kept in step by hand in every Mark operation is gone; the
  Filtered View is as wide as before (#401).
- **The FileWatcher runs clean under TSan**: The Watch Policy's polling
  half reaches the poll thread through a queued signal wired once, before
  that thread starts, instead of a lambda queued per change. TSan reported
  the lambda, built on the UI thread and run on the poll thread, because it
  cannot see Qt's event queue hand it over; nothing it carried was ever
  written again, so it was no race, and the FileWatcher itests now run
  clean under TSan without a suppression. Behaviour is unchanged (#409).
- **Index jobs as values**: The log data hands its worker one index job as a
  value -- Attach, Full, Partial or Check, the `IndexJob` variant the job
  rule already decides over -- and the worker runs it with `run()`. The four
  job classes that only called the worker method of the same name are gone,
  and the worker's finished notifications reach the log data without slots
  that only sent them again. Behaviour is unchanged (#397).
- **The Load Rule**: What a load, a change on disk and a reload mean for an
  Open Log File -- only Log Lines added, the Marks cleared, the Log Format
  recognized again, the Marks saved with the Session applied, a Search
  waiting for the first load run -- is decided by one Qt-free class,
  `LoadRule`, which holds every flag the Open Log File kept for it and asks
  the Search's auto-refresh whether a Search continues or starts again. The
  Open Log File carries out its decisions; behaviour is unchanged, and two
  oddities are kept as commented table rows: a check that finds the Log File
  unchanged reports it grew, and a load with no Log Lines leaves Format
  Recognition to the next one. Table tests cover the sequences without a Log
  File, a thread or an event loop (#396).
- **The Search Line is a model without widgets**: How adding a word to the
  Search, excluding one, replacing the Search or combining Predefined Filters
  edits the pattern, that excluding switches the logical combination on, and
  what the line says about the Search that runs (progress with its plural and
  gauge, the Matches found, a truncated Log File, an error in the expression,
  the Search / Stop / Clear buttons) moved out of the Crawler Widget into
  `SearchLine`, in a library of its own that the
  `searchline_no_qt_widgets` check keeps free of Qt Widgets. The Crawler
  Widget hands it every event and mirrors its flags, pattern and display;
  the search history, the Theme's palettes and refreshing the views stay in
  the widget. Its texts keep the `CrawlerWidget` translation context, so the
  translations still match. Table tests cover it without a widget (#399).
- **A TSan baseline**: `cmake/tsan.supp` suppresses the findings a
  `-DENABLE_SANITIZER_THREAD=ON` build reports in code TSan cannot instrument
  (oneTBB's flow graph, and a `QThreadPoolThread::run()` finding on
  `LogFilteredDataWorker::search()`'s `shared_ptr<const RegularExpression>`
  judged safe rather than just suppressed); `ctest` picks it up automatically
  and BUILD.md documents it for a standalone TSan run. See
  `docs/adr/0007-tsan-suppresses-onetbb-and-uninstrumented-qt-internals.md`
  (#347).
- **GUI e2e tests run isolated on Windows too**: The isolated-instance test
  harness no longer skips on Windows. `APPDATA`/`LOCALAPPDATA`/`TEMP`/`TMP`
  point into the instance's own temp directory, and the single-instance
  named pipe is scoped per instance, so a test run cannot touch a real
  install's settings, Session, cache or plugins, and cannot reach (or be
  reached by) a LogSquirl the user is actually running. `e2e-windows` now
  runs the ~13 previously-skipped GUI tests instead of skipping them (#348).
- **Smaller indexing parse blocks**: The blocks indexing reads and parses a
  Log File in are now 1 MiB, down from 5 MiB, so a 16 MiB read buffer keeps
  about 16 of them in flight instead of 3 and more cores parse in parallel.
  The 5 MiB size stays as the encoding-detection sample, the header and tail
  digest and the Index Cache resume check, unaffected by the parse block
  size and unchanged in what they read, so a cached Index still resumes.
  Measured on the indexing benchmark (1 GB generated Log Files,
  `RelWithDebInfo`, 10 samples each, before and after run back to back
  under the same otherwise-idle machine): short lines 109.5 ms -> 99.8 ms
  (~9% faster), tabs and long lines 163.3 ms -> 114.2 ms (~30% faster)
  (#339).
- **Sentry release job**: Without a Sentry token the release's Sentry job
  skips its steps and stays green; with one, a failing upload shows as a red
  job (#228).
- **CI hardening**: The install-check containers are digest-pinned and kept
  current by Renovate, a weekly GHCR Cleanup workflow deletes build image
  versions no CI run uses, and the website deploy verifies the FTPS server
  certificate (#230).


- **Plugin Catalog and Plugin Host**: The former plugin manager class is split
  in two. `PluginCatalog` finds the installed plugins from their manifests
  without loading a library and needs Qt Core only; `PluginHost` loads the
  enabled plugins from the catalog and serves their host callbacks. The plugin
  ABI is unchanged, so published plugins work as before.

- **Settings Policies for the widget layer**: A Presentation Policy, a
  QuickFind Policy and a Decoration Policy declare the settings the
  Presentations, the Filtered Views and QuickFind read, and reach the views
  of every open Log File. The Mark and Match colors and the Line Decorator's
  setup are defined once for both Presentations. A build-time check fails
  when a widget file outside a short, justified allowlist reads the settings
  store directly.
- **One declaration per setting**: Each stored setting is declared once with
  its key and default, and that list drives defaults, loading and saving.
  Setting keys are unchanged, so existing settings files need no migration.
- **Table View and Log Format Catalog**: The Table View is its own widget
  behind one Presentation interface shared with the Text View, and one
  builder creates the context menu for both. The Log Format registry becomes
  the Log Format Catalog, and Format Recognition owns its sample size and a
  Recognition Policy.
- **Index Cache owns its rules**: Validity, exclusion, size budget and
  eviction are decided by the Index Cache instead of the indexing run.
  Indexing reads its blocks through its own flow graph, so a pass completes
  even when no worker thread is free.
- **Libraries without Qt Widgets**: Decompression moves into its own
  `logsquirl_compression` library, and the plugin layer shows plugin widgets
  through a Plugin UI Port, so neither links Qt Widgets; build-time checks
  keep it that way. TBB no longer appears in the log data library's public
  headers.
- **Theme screenshots**: A hidden UI test renders every Theme to comparison
  screenshots of the main window, menus, dialogs and a widget gallery.

- **Line Decorator**: Highlighters, Highlighter Sets and QuickFind matching
  moved into their own library without Qt Widgets. One Line Decorator decides
  the colors of every Log Line for both Presentations, and a benchmark covers
  it.
- **Search Session and Displayed Lines**: A Search Session owns the pattern,
  the run in flight, its Matches, its progress and the results cache; each
  run has an identity so a replaced run's results are dropped. Displayed
  Lines own the Marks and Context Lines and are rebuilt only when these
  change. A Search reads its blocks through a small interface that tests can
  fill from memory, and failures are reported as results.
- **Settings Policies**: Indexing, searching, file watching and file access
  are handed Settings Policies instead of reading the settings store, which
  their libraries no longer link. The regex engine is chosen by the caller.
  The Session applies every settings, Highlighter Set and font change to all
  Log Files and windows through one entry point.
- **Text view scrolling**: Where each Log Line is drawn is one Viewport layout
  value, built once and read by painting and hit testing alike. The Scroll
  Position and every scrolling rule live in a library without Qt Widgets, and
  the text view maps between the Filtered View and Log Lines in one place.
- **Open Log File and View Set**: An Open Log File, in its own library,
  decides what growing, truncation and reloading mean for Searches and
  Marks, and hears of file changes through a File Watch Port with a fake for
  tests; `logsquirl_grep` uses it too. A View Set hands fonts, Color Labels,
  Search Limits and Policies to every view of a Log File.
- **Tests**: The text view's painting is compared pixel for pixel against
  golden images, the Table View's cell hit test is checked against what it
  paints, the Index Cache is built with its directory, and the sanitizer job
  gates merges.

## Documentation

- **README refresh**: Add a branded introduction, prominent download links, a
  short getting-started workflow, and concise, benefit-focused feature sections
  while preserving the project's origin statement and attribution. Replace the
  outdated screenshot with a fresh macOS capture using a fictional incident log,
  with the personal file path removed from the image.

- **Domain glossary and decision records**: `CONTEXT.md` defines the terms the
  code and issues use (Log File, Search, Filtered View, Mark, Highlighter,
  Presentation, View Set and more), and `docs/adr/` records architecture
  decisions, such as why scrolling counts Log Lines when text wraps.

---

# v26.07.0 (2026-07-13)

## Bug fixes:
 - **Windows dark mode: checkbox and combobox icons not rendered**: Under
   Windows dark mode the checkmark in checkboxes and the dropdown arrow in
   comboboxes were invisible or incorrectly drawn.  Root causes: the indicator
   size was only 12 px (with a 2 px border leaving just 8 px for the SVG image,
   too small for Windows DPI scaling) and no explicit `image: none` was set for
   the unchecked state, so Qt6's Fusion style bled through its native indicator
   drawing on Windows.  Indicators are now 16 px (matching the menu indicator),
   unchecked states explicitly suppress the image, and the combobox arrow size
   was bumped from 10 px to 12 px for better hi-DPI visibility.
 - **SpinBox up-arrow used the down-arrow icon**: `QSpinBox::up-arrow` and
   `QDoubleSpinBox::up-arrow` incorrectly referenced `arrow-down-dark.svg`.
   A new `arrow-up-dark.svg` was created and wired up.
 - **AppImage now runs on Ubuntu 22.04 (jammy) and other older distributions**:
   The Linux AppImage was built on Ubuntu 24.04, so it required glibc 2.39 and a
   GCC 13 `libstdc++`, neither of which ships on Ubuntu 22.04 (glibc 2.35).  The
   AppImage failed to launch there with `version 'GLIBC_2.38' not found`.  It is
   now built on a dedicated Ubuntu 22.04 image using GCC 12.  Because
   `linuxdeploy` intentionally never bundles glibc or libstdc++ (they come from
   the host), building on jammy pins the compatibility floor to glibc 2.35 and
   `GLIBCXX_3.4.30`, so a single AppImage runs on Ubuntu 22.04 and every newer
   distribution.  See `BUILD.md` → "Docker Build Containers" for details.
 - **Release binaries now carry the correct version number**: The CI version
   helper (`.github/actions/logsquirl-version`) hard-coded the base version
   `26.03.0`, so every release — regardless of its Git tag — attached binaries
   reporting `26.03.0.<build>`. For example, release `v26.06.1` shipped
   artifacts versioned `26.03.0.0740`. The action now derives `YY.MM.PATCH`
   from the release tag (falling back to the `CMakeLists.txt` project version
   for untagged builds), so binaries match the published release
   (e.g. `v26.06.1` → `26.06.1.<build>`). See `BUILD.md` → "Version Numbering".
 - **Update notifications now fire after a stable release**: When publishing a
   stable release, the CI pipeline updated the unused `stable_version` field in
   `latest.json` instead of the `stable` field the application actually reads,
   so stable users were never notified of new stable versions. The pipeline now
   updates `stable` (and keeps `stable_version` in sync).

---

# v26.06.1 (2026-06-18)

## New features:
 - **FiltersPanel — Double-click to solo-activate**: Double-clicking a filter
   item unchecks all other filters and activates only that single filter.
   Double-clicking a group item activates all filters in that group exclusively
   while unchecking every filter in all other groups.
 - **FiltersPanel — Persistent pinned state**: The set of checked (active)
   filters is now saved to and restored from QSettings so the selection
   survives application restarts.  Writes are debounced (500 ms) to avoid
   synchronous disk I/O on every checkbox click.
 - **Chart Panel — Format-Aware Templates**: When a log format is auto-detected,
   the Chart Panel now shows a **Templates** button in the toolbar with
   pre-configured chart series that can be added with a single click:
   - **Log Level Distribution**: One count-mode series per known log level
     (error, warning, notice, …) with configurable time buckets (1 s, 5 s, 1 min).
   - **Message Rate**: Count all matching lines over time (per second, per 5 s,
     per 10 s, or per minute).
   - **Numeric Fields**: Automatically extract integer/float fields defined in
     the format as value series.
   - **Field Occurrence**: Count-mode series for each non-hidden field.
   - The **X-axis is automatically configured** with the format's timestamp regex
     and timestamp format — no manual regex input needed.
   - The **"+ Add Series" dialog** also pre-fills X-axis timestamp fields when
     a format is detected, so manually created series get timestamp support
     for free.
   - Works in both **text view and table view** — format detection feeds the
     chart panel regardless of which view mode is active.
   - Supports all built-in and user-defined format definitions.
   - strftime/lnav timestamp formats are automatically converted to Qt format
     strings (`%Y-%m-%d` → `yyyy-MM-dd`, `%L` → `zzz`, etc.).
 - **Auto Log Format Detection**: Automatically detect log formats (lnav-compatible)
   and display logs in a structured table view with columns for timestamp, level,
   and other fields. Supports 24 built-in format definitions. Toggle between
   text and table view with a toolbar button. User-defined format files can be
   placed in the platform data directory
   (`~/.local/share/logsquirl/formats/` on Linux,
   `~/Library/Application Support/LogSquirl/formats/` on macOS,
   `%APPDATA%/LogSquirl/formats/` on Windows). Enable via Options → Log Formats →
   "Auto-detect log format (table view)". Available formats are listed in the
   same tab, and the user formats folder can be opened directly from there.
   - Columns are auto-sized by sampling up to 2000 rows to ensure all cell
     content is fully visible without clipping.
   - Column order matches the order capture groups appear in the format's regex,
     so columns reflect the original log line layout.
   - Full-fidelity highlighting: search matches, marks, highlighter sets, quickfind
     results, and color labels are rendered in the table view using a custom
     `LogTableHighlightDelegate`.
   - Pixel-level horizontal scrolling with a smooth scroll step.
   - The last column stretches to fill the viewport when content is narrower
     than the view, and shrinks back when scrolling is needed.
 - **Native title bar theming**: The OS window chrome (macOS traffic lights,
   Windows title bar) now matches the active theme.  Uses
   `QStyleHints::setColorScheme()` (Qt 6.8+) for cross-platform support.
 - **Startup Splash Screen**: A splash screen with the LogSquirl app icon and
   version is now shown while the application initialises (plugin discovery,
   session restore).  Can be disabled via Options → General →
   "Show splash screen on startup".
 - **Welcome Dashboard**: A permanent "Home" tab (pinned at position 0)
   displays the app icon, recent files, favorites, quick action buttons
   (Open File, Load Session), loaded plugin status, and keyboard shortcut
   hints.  Files can also be dropped onto the dashboard.  The Home tab
   cannot be closed and is always available.
 - **Zstd/LZ4 Decompression**: Transparently open `.zst` and `.lz4`
   compressed log files.  The file is streamed through a decompressor to a
   temporary file before indexing, so the original compressed file is never
   modified.
 - **Index Cache**: File indexes are persisted to disk so re-opening a
   previously indexed file skips the full indexing pass.  Enable/disable and
   configure the maximum cache size (MB) in Options → Performance.  The
   cache is keyed by file path and size; stale entries are evicted
   automatically.
 - **Command Palette**: VS Code-style quick-command dialog
   (Ctrl+Shift+P / Cmd+Shift+P or Tools → "Command Palette…").  Fuzzy-search
   all menu actions, recent files, favorites, highlighter sets, and plugin
   commands from a single input field.
 - **German, Ukrainian, Spanish, French, Brazilian Portuguese, European Portuguese translations**: 
   Added full UI translations for German (de), Ukrainian (uk), and Spanish (es), 
   French (fr), Brazilian Portuguese (pt_BR), and European Portuguese (pt_PT).  
   Selectable in Options → View → Language.
 - **Dashboard toggle**: The welcome dashboard can now be disabled via
   Options → General → "Show dashboard on startup" (enabled by default).
 - **Splash screen disabled by default**: The startup splash screen is now
   off by default.  Users who want it can re-enable it in
   Options → General → "Show splash screen on startup".
 - **Index cache disabled by default**: The index cache is now disabled by
   default to avoid unexpected disk usage.  Users can opt in via
   Options → Performance → "Use index cache".

## UI/UX improvements:
 - **Theme rename**: "Fusion" theme renamed to "Light" for clarity.
   Existing user settings are migrated automatically.
 - **Complete theme overhaul**: All three themes (Light, Dark, High Contrast)
   have been fully rewritten with consistent color palettes based on the
   PRD design specs (Fusion Refined, Modern Slate, Accessibility First).
 - **Checkbox and indicator visibility**: Tree widget checkboxes
   (`QTreeWidget::indicator`) now have explicit styling in all themes with
   2px borders, proper indeterminate/disabled states, and hover feedback.
   Menu and standalone checkboxes updated to match.
 - **Tree item spacing**: Added 3px vertical padding to all tree, list, and
   table view items for improved readability.
 - **Container background consistency**: `QSplitter`, `QScrollArea`,
   `QDockWidget`, `QDialog`, and `QMainWindow::separator` now have explicit
   backgrounds matching each theme's surface color.
 - **Dark theme softened**: Checkbox contrast in the dark theme reduced from
   harsh `#888888`-on-`#1E1E1E` to a softer `#777777`-on-`#2D2D30`.
 - **Light theme white surface fix**: Replaced pure white (`#FFFFFF`)
   container backgrounds with off-white (`#F8F9FA`) for `QTabWidget::pane`,
   `QTabBar::tab:selected`, splitters, and dock widgets.  Pure white is now
   reserved for content/input areas only.
 - **Toggle button visibility**: Checkable toolbar buttons (filter bar: match
   case, regex, inverse, boolean, auto-refresh; and main toolbar: follow,
   text wrap) now clearly show their checked/active state across all themes
   (Dark, Fusion, macOS, Windows).
 - **Light/Fusion theme**: Added a proper light palette and baseline QSS
   stylesheet for the Fusion style covering buttons, tab bar, scroll bars,
   tooltips, menus, group boxes, and dock widgets.  Text contrast is now
   consistent and widgets no longer look washed out.
 - **Platform themes (macOS, Windows)**: Common QSS for checked-state
   buttons is now applied to all platform-native themes so toggle buttons
   are always visually distinguishable.
 - **Tab close buttons**: Increased tab height from 24px to 28px and close
   button size from 12px to 14px to prevent clipping.
 - **Dark theme tab close**: The tab close (X) button now shows a red
   background (#C42B1C) on hover for clear affordance.
 - **High-res logo**: Splash screen and dashboard now use a 1024×1024
   logo image for crisp rendering on all display densities.
 - **Toolbar icon size**: Increased default toolbar icon size from 16×16 to
   24×24 for better visibility on modern displays.  Configurable via
   `toolbarIconSize` setting.
 - **Dark theme contrast**: Improved disabled text contrast from #808080 to
   #A0A0A0 (~4.6:1 ratio on dark background, meeting WCAG AA).  Changed
   highlighted text from dark #212121 to white for better readability on
   the blue selection highlight.
 - **Dark theme stylesheet**: Added a baseline QSS stylesheet for the dark
   theme covering buttons, tab bar, scroll bars, tooltips, menus, group
   boxes, and dock widgets for a more polished appearance.
 - **External QSS theme system**: Theme stylesheets are now loaded from
   external `.qss` files instead of inline C++.  Built-in themes (Dark,
   Fusion Light, High Contrast) are embedded as Qt resources.  Users can
   override any theme by placing a `.qss` file in
   `<AppConfigDir>/themes/`.
 - **High Contrast theme**: New "High Contrast" style option for users
   who need maximum contrast — bold borders, high-visibility focus
   indicators, and a black-on-white palette.
 - **Dashboard title bar**: The title bar now shows "Dashboard" instead
   of "Untitled" when the dashboard tab is active.
 - **Dashboard tab label**: The dashboard tab is now labelled "Dashboard"
   instead of "Home" for consistency.

## Accessibility:
 - **Keyboard focus on filter buttons**: The five search filter buttons
   (Match case, Regex, Inverse, Boolean, Auto-refresh) are now keyboard-
   focusable via Tab.  Previously they were set to `NoFocus`.
 - **Tab order**: Added explicit tab order for the search bar and filter
   buttons so keyboard navigation follows a logical left-to-right sequence.
 - **Accessible names**: Added `setAccessibleName()` to the main window,
   tab widget, search input, and all filter buttons for screen reader
   compatibility.
 - **Focus indicators**: All themes now include `:focus` styles for
   buttons, combo boxes, and line edits so the currently focused widget
   is always visible.
 - **Tab bar styling**: Tabs now have rounded top corners, a blue bottom
   border on the active tab, and distinct hover states.
 - **Toolbar layout**: Added separator between action buttons and the path
   info line.  Info fields (size, date, encoding, line count) now have
   consistent horizontal padding.
 - **Scroll bars**: Dark-mode scroll bars are now clearly visible with
   rounded handles and hover highlighting.

## Bug fixes:
 - **Viewport text clipping and overflow**: Corrected rendering bugs in the
   log view that caused text to be clipped at the right edge of the viewport
   and scroll offsets to be miscalculated on wide log lines.

## Tests:
 - Stabilized the `logfiltereddata_test` search helper by draining queued Qt
   events after asynchronous searches complete, preventing Windows teardown
   races in the integration test suite.
 - **Table view extremely slow on large files**: `populateTableModel()` read ALL
   lines into a `QStringList` and then regex-extracted every row upfront, making
   the table view unusable on files with hundreds of thousands of lines.
   The model is now virtual/lazy — it stores a pointer to `AbstractLogData` and
   extracts fields on demand in `data()` with an LRU cache (2000 rows).
 - **Table view column order ignored JSON definition**: Value field columns were
   always sorted alphabetically, ignoring the order defined in the format JSON.
   Column order is now derived from the regex capture group order, which is
   deterministic and matches the order fields appear in the log line.
   Alphabetical sort is used as a fallback when no explicit order is defined.
 - **Table view missing highlighting**: Search matches, marks, highlighter sets,
   quickfind results, and color labels were not rendered in the table view.
   Added a custom `LogTableHighlightDelegate` that paints row-level match/mark
   backgrounds and cell-level text highlighting consistent with the main log view.
 - **Table view missing horizontal scrollbar**: The table view had no horizontal
   scrollbar, making it impossible to see columns that extended beyond the viewport.
   Added `ScrollBarAsNeeded` policy with pixel-level horizontal scrolling and a
   controlled single-step of 10 px per scroll tick.
 - **Table view horizontal scroll too fast**: `ScrollPerPixel` mode with the default
   single step caused the table to scroll much faster horizontally than other views.
   Set `horizontalScrollBar()->setSingleStep(10)` for consistent scroll speed.
 - **Table view columns clipped after reopening file**: Programmatic column width
   changes (auto-sizing, last-column stretching) triggered `saveTableColumnWidths()`,
   persisting inflated widths. On next load these stale widths were restored,
   causing content to be clipped. Added a `programmaticColumnResize_` guard so only
   user-initiated resizes are persisted. Column widths are now always auto-sized
   from actual data on load.
 - **Table view column order non-deterministic**: `LogFieldExtractor::columnNames()`
   iterated over a `QHash` which has random iteration order in Qt 6, causing
   column layout to change between restarts and breaking saved column widths.
   Value definition columns are now sorted alphabetically.
 - **Table view recompiled regex per row**: `LogFormatTableModel::extractRow()`
   created a new `LogFieldExtractor` on every call, recompiling all regex patterns.
   Now reuses the member extractor for significantly better performance on large files.
 - **Hidden fields shown as table columns**: Fields marked `hidden: true` in lnav
   format definitions were still displayed as table columns. They are now excluded
   from `columnNames()` but remain extractable via `extractFields()`.
 - **opid-field missing from table columns**: Formats defining an `opid-field`
   (e.g. syslog's `log_syslog_tag`) never had that field appear in the table view.
   The operation-id field is now included in `columnNames()` alongside `thread-id`.
 - **Text clipping in log view**: `getNbVisibleCols()` double-subtracted the
   vertical scrollbar width from the viewport, causing text to be clipped
   too early on the right side.  Qt's `viewport()->width()` already excludes
   the scrollbar; the redundant subtraction has been removed.
 - **Sidebar opens on startup when plugins register tabs**: The sidebar dock
   was automatically shown whenever a plugin registered a sidebar tab via
   `handlePluginSidebarTab()`.  The sidebar now stays closed by default and
   only opens on explicit user action.
 - Fixed bright green (`#54c01a`) background on input fields in the Light
   theme caused by a corrupted QSS replace.
 - Fixed SIGSEGV crash in `MainWindow::closeTab()` when tab widget returns a
   null widget pointer.  Added null-check guard before casting.
 - Hardened `Session::close()` against double-close scenarios.
 - Removed hardcoded colors from `WelcomeDashboard` — link buttons, hint
   text, and version labels now use `palette()` functions.
 - **Memory leaks on indexing/search interrupt**: `IndexOperation::readFileInBlocks`
   and `FullSearchOperation::run` leaked their per-block buffers when the operation
   was interrupted while a block was awaiting capacity in the TBB flow graph, and
   the indexer additionally leaked on the `read` error and end-of-stream paths.
   The owning paths now release the buffers explicitly when the block is never
   published or accepted.
 - **Potential double-free in `AbstractLogView` destructor**: if `quickFind_->stopSearch()`
   threw, the catch handler deleted the same pointer the `try` block had already
   freed. Restructured to guarantee exactly one delete and reset the pointer to
   `nullptr` afterwards.
 - **Trailing quote not stripped in logical-combining filter**: the
   predefined-filters combobox stripped only the leading `"` before splitting on
   `" or "`, leaving the trailing `"` attached to the last token. The wrapping
   quotes are now stripped symmetrically (with a length guard).
 - **Edge-case underflow in `AbstractLogView::convertViewportPosition`**: when the
   data was cleared while a viewport conversion was in flight, `getNbLine()` could
   return `0` and `LineNumber{0} - 1_lcount` would underflow. Added an explicit
   early return for the empty case.
 - **`endOfLines.back()` on empty result in `LogData::doGetLinesRaw`**: a concurrent
   index truncation could yield an empty offset vector, making the `back()` call
   undefined behavior. The function now returns the partially-populated raw lines
   instead.
 - **`refreshOverview` could crash in release builds**: the function relied on a
   plain `assert(overviewWidget_)` which is stripped in release. Replaced with an
   explicit null guard and a warning log.
 - **`hs_scan` return code was discarded**: the Hyperscan single- and multi-matchers
   ignored the return value, silently producing false negatives on `HS_*` errors.
   Both matchers now log non-success codes.
 - **Empty `catch(...)` in `MainWindow::loadFile` lost diagnostics**: the
   exception type and `what()` are now captured separately for `std::exception` and
   the unknown-exception path.
 - **Chart preset export ignored write failures**: `chartpanel.cpp` now reports
   short writes from `QFile::write` to the user instead of silently producing a
   truncated JSON file.
 - **Index cache crash on empty/truncated files**:
   `CompressedLinePositionStorage::serialize()` invoked `QDataStream::writeRawData`
   with a null buffer pointer when no lines were stored, which is undefined
   behavior (memcpy from nullptr).  ASAN reproduced the crash on the integration
   suite as soon as `perf.useIndexCache=true` was set.  Guarded against zero-size
   and null buffer.
 - **Empty index cache files were created and re-tried on every reindex**:
   `FullIndexOperation::run` now skips `IndexCache::trySave` when the resulting
   index has zero lines so we never write a useless cache entry.
 - **Decompressor silently truncated output on short writes**: the gzip /
   zstd / lz4 decompression worker treated a short `QFile::write` as success.
   It now logs the underlying error and aborts with `success=false` so the user
   sees the dialog error rather than a corrupted temporary file.
 - **`Ctrl+W` on a dashboard-only window did nothing**: when the Welcome
   Dashboard was the only open tab, the close-tab handler short-circuited
   without closing the window.  It now closes the main window in that
   scenario, matching user expectation.
 - **Command Palette could dereference a dangling `QAction`**: the lambda
   stored in each command captured a raw `QAction*` and `triggered()` it on
   accept.  If the source menu rebuilt before the user pressed Enter the
   pointer was already deleted.  Wrapped each capture in `QPointer<QAction>`
   and made `acceptCurrent()` copy the action callback before
   `close()` so the surrounding palette state cannot be invalidated mid-call.
 - **`WelcomeDashboard` HTML-injected plugin name and version**: rich-text
   formatting was applied to plugin metadata strings without escaping, so a
   malicious `plugin.json` could inject markup or links.  Names and versions
   are now passed through `QString::toHtmlEscaped` and the rich-text label
   has `Qt::NoTextInteraction`.
 - **Undefined behavior in `AbstractLogView::lineNumberToVerticalScroll`**:
   for a sentinel `LineNumber` (max `UnderlyingType`), the multiplied double
   exceeded `INT_MAX`, making the `static_cast<int>` undefined behavior
   (caught by UBSan: "1.84467e+19 is outside the range of representable
   values of type 'int'").  The result is now clamped to `[INT_MIN, INT_MAX]`
   before the cast.
 - **`Session::close()` undefined behavior on unknown view**: calling
   `openFiles_.erase( openFiles_.find( view ) )` without checking whether
   `find()` returned `end()` caused undefined behavior when the view was
   not in the map.  Now guarded with an `end()` check.
 - **`Lz4Device::readData()` missing `finished_` check**: after a
   decompression error or end-of-stream, subsequent `readData()` calls
   could re-enter the decompression loop with an invalid context.  Added
   `finished_` guard consistent with `ZstdDevice`.
 - **`Lz4Device` / `ZstdDevice` decompression context leaked on error**:
   when `LZ4F_decompress()` or `ZSTD_decompressStream()` returned an error
   the decompression context was left allocated in an invalid state.  Now
   freed and set to `nullptr` on error.
 - **`Lz4Device::open()` did not clear `dctx_` on failure**: if
   `LZ4F_createDecompressionContext()` failed, the potentially non-null
   pointer was left dangling.  Now explicitly set to `nullptr`.
 - **`ZstdDevice::open()` leaked context on double-open**: calling `open()`
   twice without `close()` overwrote the existing `ZSTD_DCtx*`, leaking it.
   Now frees the old context before creating a new one.
 - **Decompressor infinite loop on stalled device**: if the decompression
   `QIODevice` returned an empty buffer while `atEnd()` was `false`, the
   read loop spun forever.  Now breaks and logs the error.
 - **`indexCacheMaxSizeMb` overflow**: no bounds validation on the
   QSettings value meant a negative or excessively large integer caused
   overflow when multiplied by `1024 * 1024`.  Clamped to `[0, 8 000 000]`.
 - **`IndexCache::evict()` silently ignored failed file removals**:
   `QFile::remove()` return value was not checked, and `totalSize` was
   decremented even when the deletion failed, breaking the eviction
   accounting.  Now checks the return value and logs failures.
 - **`IndexCache::trySave()` ignored `QDir::mkpath()` failure**: the cache
   directory creation was not checked, producing a confusing "cannot open
   for writing" error.  Now returns early with a descriptive warning.
 - **Crash in `MainWindow::openFileByName` on foreign window cast**: the
   `qobject_cast<MainWindow*>(existing_crawler->window())` result was
   dereferenced without a null check; if the crawler widget was reparented
   into a non-`MainWindow` top-level, the cast returned `nullptr` and the
   subsequent method calls crashed.  Added a null guard.
 - **Crash in `MainWindow::updateInfoLine` on null crawler**: three
   consecutive calls to `currentCrawlerWidget()` were made without a null
   check.  When no tab was open, `encodingField->setText(nullptr->…)` caused
   a segfault.  The result is now stored once and guarded at the top of the
   function.
 - **Out-of-bounds access in `updateRecentFileActions`**: the loop condition
   checked `j < recent_files_max_items` but not `j < recent_files.size()`,
   so a stale config with a higher display count than the actual list size
   would read past the end.  Added the missing size guard.
 - **Invalid highlighter regex caused silent match failures**:
   `Highlighter::compile()` never checked `QRegularExpression::isValid()`
   after construction, so a malformed user regex was silently passed to
   `globalMatch()` which returned zero matches.  Now validates and falls
   back to an escaped literal with a warning log.
 - **`LogFilteredData::doGetLineString` passed sentinel to source data**:
   when `findLogDataLine()` returned `maxValue<LineNumber>()` (out-of-bounds
   sentinel), it was forwarded to `sourceLogData_->getLineString()`, which
   eventually fell through to a warning-string path but did unnecessary work.
   Both `doGetLineString` and `doGetExpandedLineString` now return an empty
   `QString` immediately on sentinel.

## Build / internal:
 - Fixed broken header guard in `src/utils/include/dispatch_to.h` (missing
   `#define` after `#ifndef`); the header was effectively re-included in every
   translation unit that pulled it in.
 - Renamed the misspelled struct `WatchedDirecotry` → `WatchedDirectory` in
   `src/filewatch/src/filewatcher.cpp`.

## Tests:
 - Added `tests/e2e/test_audit_regressions.py` with 11 regression tests covering
   the bug fixes above (empty/tiny files, repeated grep cycles, GUI clean
   shutdown, quote-strip specification, missing-file diagnostics, regex
   correctness).
 - Extended the audit regression suite with coverage for the round-2 fixes
   (dashboard-only close behaviour, command-palette safety smoke test, and a
   placeholder for the gzip short-write path which is GUI-only).
 - Refreshed `tests/e2e/baseline.json` to reflect the updated grep startup
   cost introduced upstream by the compression-dashboard feature work
   (PR #53).  All performance tests pass within the 5 % tolerance again.

## CI/CD:
 - **Sequential build pipeline**: Restructured GitHub Actions to run builds
   sequentially by runner cost (Linux → Windows → macOS) instead of in
   parallel.  A failure in a cheaper stage prevents burning expensive
   runner minutes (Linux 1×, Windows 2×, macOS 10×).
 - **E2E artifact name alignment**: Fixed E2E test failures caused by stale
   artifact names that no longer matched the build matrix (`jammy` → `noble`,
   `macos` → `mac-arm64`, `windows` → `windows-x64`).
 - **Windows E2E compression tools**: Removed non-existent `lz4` Chocolatey
   package from the Windows E2E install step.  LZ4 decompression tests are
   skipped gracefully on Windows.

---

# 26.04.2 (2026-04-19):

## Bug fixes:
 - Fixed "Clear File" (Ctrl+X) not clearing the file.  `QMessageBox::warning()`
   only shows an OK button, so the `== QMessageBox::Yes` check always failed.
   Replaced with `QMessageBox::question()` using explicit Yes/No buttons
   (No as default).  (Fixes [#44](https://github.com/64x-lunicorn/LogSquirl/issues/44))
 - Fixed SIGSEGV crash during `LogFilteredData` destruction on Windows CI.
   The `KDSignalThrottler` member could emit a pending signal during teardown,
   invoking a slot on the partially-destroyed object.  Added an explicit
   destructor that disconnects all signals before member destruction.

---

# 26.04.1 (2026-04-19):

## New features:
 - **Tab Group Manager dialog**: Tools → "Manage Tab Groups…" opens a
   dedicated dialog to rename, recolor, and delete tab groups without
   navigating the per-tab context menu.
 - **Log Merge**: right-click a tab → "Merge All Left" / "Merge All Right"
   to concatenate logs from neighboring tabs into a virtual merged tab.
   Supports optional exact-line deduplication and live-updates when source
   files change (300 ms debounce).
 - **Breadcrumbs (Context Lines)**: configurable ±N context lines around
   matches/marks in the filtered view.  Set via Options → View →
   "Context lines around matches" (QSpinBox, 0–50, default 0 = off).
   Context lines are dimmed (50 % opacity) and include the `Context`
   line-type flag.  Overlapping contexts merge automatically.
 - **Chart Panel (Chipmunk-style)**: View → "Chart Panel" toggles an
   interactive chart pane below the filtered view.  Define regex-based
   series with numeric capture groups to extract and plot values across the
   log file.  Features: line/scatter chart with zoom (mouse wheel), pan
   (middle-drag), click-to-navigate (left click jumps to the source line),
   hover tooltips, multiple series with independent colors, and automatic
   data refresh on file reload.  No external dependencies — uses a custom
   QPainter-based rendering engine.
 - **Chart X-Axis Extraction**: chart series can now use a custom regex to
   extract X-axis values from log lines (timestamp or numeric).  Configure
   via the "X-Axis" group in the series dialog.
 - **Timestamp X-Axis**: parse timestamps with configurable QDateTime format
   (e.g. `MM-dd HH:mm:ss.zzz`).  Auto-defaults to current year for formats
   without a year component.
 - **Time Aggregation / Bucketing**: group data points into configurable time
   buckets (100 ms, 500 ms, 1 s, 5 s, 10 s, 30 s, 1 min, 5 min) and sum
   Y values per bucket — ideal for spotting activity peaks.
 - **Per-Document Chart Persistence**: chart series and panel visibility are
   automatically saved and restored when reopening a file.  Stored in the
   existing session context (JSON keys `CS` and `CV`).
 - **App-Level Chart Presets**: save named chart configurations via
   Save Preset / Load Preset / Delete Preset toolbar actions.  Presets
   persist across sessions in the application settings.
 - **Chart Export / Import**: export current series to a JSON file and import
   from JSON files — share chart configurations between machines or users.
 - **Filter Frequency Chart**: View → "Show Filter Frequency" creates
   count-mode chart series (one per search sub-pattern) from the active
   search text and auto-shows the chart panel.
 - **JWT Decoder improvements**: `extractToken()` now uses regex-based
   extraction to find JWTs in arbitrary text.  Fixed multi-line input
   handling and added support for tokens embedded in log lines.
 - Replaced Hyperscan with Vectorscan as the SIMD regex backend on Linux
   and macOS.  Vectorscan is a maintained, API-compatible fork of Intel
   Hyperscan with native ARM/NEON support.  On Windows the MSVC-compatible
   variar/hyperscan fork is used (same hs_* API as Vectorscan).
 - Enabled Vectorscan FAT_RUNTIME: the binary now auto-selects the fastest
   SIMD path at runtime (SSE2 → SSE4.2 → AVX2 → AVX512).
 - Enabled AVX2 and AVX512 code generation in Vectorscan for higher
   throughput on modern CPUs.
 - Overhauled E2E performance benchmark infrastructure:
   - Increased default runs from 5 to 21 with 3 warmup iterations
   - Added IQR-based outlier filtering for stable measurements
   - Full statistical analysis: median, mean, std, CV%, P5/P95, IQR
   - Welch's t-test for statistically significant regression detection
   - Auto-generated benchmark report (Markdown or JSON) with throughput
     metrics (MB/s, lines/sec), stability analysis, and system info
   - 8 new benchmarks: case-insensitive, alternation, no-match overhead,
     10/50/100 MB large-file tests, and UTF-16 at scale (14 total)
   - Configurable via --bench-runs, --bench-warmup, --bench-report
 - Added generate_test_data.py script for creating large test files
   (10/50/100 MB) from existing 1 MB test data
 - Tab Grouping: organize open tabs into named, colored groups via the tab
   context menu.  Grouped tabs display a colored bullet prefix (●) and tinted
   text.  Groups support rename, recolor, close-all-in-group, and ungroup-all
   operations.  Group membership persists across sessions.
 - Tab Close Confirmation: optional confirmation dialog when closing tabs
   (single or bulk).  Includes a "Don't ask again" checkbox; the preference
   can be re-enabled under Options > General > Session options.

## Performance:
 - Windows: enabled MSVC `/arch:AVX2` code generation for local builds
   (non-generic CPU).  This allows the compiler to emit AVX2 instructions
   for hot loops in the log parser and search engine.
 - Windows: enabled Hyperscan `BUILD_AVX2` for regex pattern matching with
   AVX2 SIMD instructions on non-generic builds.
 - Added Windows-specific performance baselines (`baseline-windows.json`)
   and OS-aware baseline loading in E2E tests.

## Bug fixes:
 - Fixed ambiguous `Roaring64Map::contains()` / `add()` overload on
   GCC/Linux where `unsigned long long` differs from `uint64_t`.
 - Windows: embedded application manifest (`asInvoker`) to eliminate
   SmartScreen "unknown publisher" security warnings on first launch.
   Manifest also enables per-monitor DPI v2, long-path awareness, and
   Windows Segment Heap for improved memory performance.
 - Windows portable: fixed TLS/HTTPS errors when connecting to the GitHub
   plugin repository or checking for updates.  The Qt TLS backend plugins
   (`qopensslbackend.dll`, `qschannelbackend.dll`) are now included in
   both the portable ZIP and NSIS installer distributions.
 - Fixed missing assert_performance call in UTF-16 1MB benchmark
 - Fixed typo in Configuration::setRegexpEnging → setRegexpEngine
 - Fixed typo in Vectorscan CMake option names (BUIlD_AVX2 → BUILD_AVX2)
 - Plugin Management dialog now displays the SPDX license identifier for
   each plugin (read from plugin.json metadata and remote catalog)
 - Added license field to CatalogEntry and RepositoryEntry structs
 - Added license field to plugins.json registries (v1 and v2 schemas)

## Build:
 - Replaced legacy `codesign_client.exe` CI hooks with `signtool.exe`-based
   code signing.  Signing is now opt-in via `sign-cert-pfx` and
   `sign-cert-password` inputs to the Windows packaging action.
 - Bulk tab close operations (close others / left / right / all) now present
   a single confirmation dialog instead of per-tab prompts.

## Website:
 - Migrated website from Hugo to Starlight (Astro 6). Modern documentation
   site with full-text search, responsive design, and sitemap generation.
 - Updated deploy workflow for Node.js/npm build pipeline.

## Refactoring:
 - Removed LOGSQUIRL_USE_HYPERSCAN CMake option (replaced by LOGSQUIRL_USE_VECTORSCAN)
 - Removed cmake/Findhyperscan.cmake find module
 - Removed Hyperscan CPM dependency (variar/hyperscan fork)
 - Renamed RegexpEngine::Hyperscan enum to RegexpEngine::Vectorscan
 - Updated UI options dialog label from "Hyperscan" to "Vectorscan"
 - Updated NOTICE attribution for Vectorscan
 - Updated Gentoo ebuild dependency from hyperscan to vectorscan
 - Updated CI workflows to remove explicit Hyperscan flags
 - Upgraded baseline.json to schema v2 with system info and raw run data

---


# 26.03.2-beta (2026-03):

## New features:
 - Unified Plugin Management dialog: replaced separate "Manage Plugins" and
   "Browse Plugins" dialogs with a single card-based "Plugin Management" dialog.
   Shows installed, available, and updatable plugins with icons, status badges,
   and one-click install/update/enable/disable actions.
 - Decentralized plugin registry (schema v2): the central plugins.json now contains
   only lightweight catalog entries.  Per-plugin releases.json files hosted in each
   plugin repository provide version and platform details.
 - Plugin icon support: plugins can specify an "icon" field in plugin.json.
   Icons are fetched from the registry and displayed in the management dialog.
 - Schema v1 backward compatibility: the host gracefully falls back to the
   legacy flat plugins.json format when schema_version is 1.
 - Added Plugin Sidebar Tabs: plugins can now register sidebar tabs via
   `register_sidebar_tab()` / `unregister_sidebar_tab()` in the Host API.
   Tabs appear in a dockable sidebar panel next to the main view.

## Bug fixes:
 - Fixed "Help → Report Issue" opening GitHub with percent-encoded body text
   (e.g. `Details%20for%20the%20issue`) instead of readable content

---

# 26.03.1-beta (2026-03):

## New features:
 - Added Plugin Infrastructure: C ABI-based plugin system supporting data source,
   converter, and UI extension plugins. Includes plugin discovery, loading,
   lifecycle management, and a host API for plugins to interact with the application.
   See `docs/plugin-sdk.md` for the developer guide.
 - Added Plugins menu in the menu bar with "Manage Plugins..." dialog
 - Added Sources menu: start data source plugins directly from the menu bar;
   streamed log lines appear in a follow-mode tab backed by a temp file
 - Added converter plugin support: file extensions registered by converter plugins
   are shown in the Open File dialog; files are converted to a temp file before display
 - Added Plugin Repository: "Browse Plugins..." dialog fetches a remote plugins.json
   index, displays available plugins, and downloads archives with SHA-256 verification
 - Automatic plugin installation: "Browse Plugins..." now downloads, extracts,
   discovers, and loads plugins in a single click — no manual extraction or
   restart required. Updates unload the existing version before overwriting.
   Failed extractions are rolled back automatically.
 - Added optional Lua scripting layer (LOGSQUIRL_USE_LUA=ON): write plugins as Lua
   scripts using sol2; supports DataSource, Converter, and UI Extension plugin types
 - Added plugin auto-load: enabled plugins are automatically loaded on startup
   based on persisted configuration; toggle via "Manage Plugins..." dialog
 - Improved "Manage Plugins..." dialog: now uses checkboxes per plugin with
   auto-load toggle; plugin enable/disable state persists across restarts
 - DataSource menu entries now auto-load the plugin on first use if not loaded

## Build:
 - Upgraded C++ standard from C++17 to C++23
 - Dropped Qt5 support — Qt6 is now the only supported version
 - Removed all `QT_VERSION_MAJOR` conditionals and Qt5 compatibility code paths
 - Updated minimum compiler requirements: GCC 13, Clang 17, MSVC 19.36

## Continuous integration:
 - Upgraded macOS CI runner from macos-15 to macos-26
 - Dropped macOS Intel build — now ARM64 only
 - Updated macOS deployment target to 15.0
 - Upgraded Windows CI runner to windows-2025

## Tests:
 - Added E2E integration test suite (pytest-based, 40 tests covering search correctness, encoding handling, edge cases, GUI smoke tests, and performance regression detection)

---

# 26.03.0 (2026-03):

This is the first release of LogSquirl, a GPL-3.0 fork of [klogg](https://github.com/variar/klogg).

## New features:
 - Added Filter Groups: organize predefined filters into named groups (like highlighter groups) with a redesigned management dialog, expandable tree sidebar with tri-state checkboxes, and group-aware Chipmunk import
 - Rebranded project from klogg to LogSquirl with new bundle identifier `io.github.logsquirl`
 - Added JWT token decoder to Scratchpad: decodes Base64URL header/payload, formats JSON with indentation, and annotates epoch timestamps (iat, exp, nbf, auth_time) with human-readable UTC dates
 - Added Filters Panel: right sidebar dock with tabbed Filters and Scratchpad panels, toolbar filter icon, auto-search on toggle, and pinned filters that persist across sessions
 - Added Chipmunk filter import: import filters and highlighters from Chipmunk JSON export files via Tools menu
 - Added opt-in beta update channel: new "Check for beta updates" checkbox in Settings > General. When enabled, the app checks for beta versions on every startup (bypassing the 7-day interval) and shows notifications with "(Beta)" label
 - Replaced toolbar Filter/Scratchpad buttons with a single Sidebar toggle button

## Bug fixes:
 - Fixed crash on shutdown with Qt 6.10 on Windows (QThreadPool::waitForDone SEGFAULT) — resolved mutex deadlock in LogDataWorker and LogFilteredDataWorker destructors where waitForDone() was called while holding operationsMutex_, preventing pool threads from completing
 - Fixed LogData destructor not disconnecting FileWatcher before shutdown, preventing late fileChanged signals from enqueuing operations during teardown
 - Fixed BOM not written when saving search results to file for UTF-16 encoded logs
 - Fixed OpenSSL upgraded from 1.1.x to 3.x (CVE-2022-1292)
 - Fixed Float (undock) button icon not visible in dark mode

## Build system:
 - Upgraded to Qt 6.10.3 as primary build target (Qt 5 still supported)
 - Bumped minimum CMake version guidance; added CPM dependency management
 - Added Fedora 43 and Oracle Linux 10 build targets
 - Upgraded robin_hood to 3.11.5 with GCC 14 compatibility patch
 - Patched KArchive for Qt 6.10 `.arg()` compatibility
 - Replaced unreliable AppleScript DMG layout with pre-built DS_Store file
 - Fixed ragel being shadowed by CI workspace mount on Oracle Linux 10

## Continuous integration:
 - Upgraded deprecated GitHub Actions to latest versions (actions/checkout v4, etc.)
 - Upgraded CodeQL to v4
 - Upgraded CI runners: macOS 15 (ARM + Intel), Windows 2025, Ubuntu 24.04
 - Fixed Windows packaging: removed stale Qt/TBB DLLs, updated NSIS installer - Fixed release workflow triggering on tags from non-master branches - Added `FORCE_JAVASCRIPT_ACTIONS_TO_NODE24` to suppress Node.js 20 deprecation warnings
 - Fixed macOS DMG appearing empty by replacing CPack DragNDrop with create-dmg (proper Applications symlink and icon layout)
 - Fixed macOS Gatekeeper rejection by signing each nested component individually with hardened-runtime entitlements instead of --deep
 - Added entitlements.plist for hardened runtime code signing
 - Added LSMinimumSystemVersion to Info.plist for deployment target correctness
 - Added notarization status validation — CI now fails when notarization is rejected
 - Modernized CI/CD pipeline: pre-built Docker images on GHCR, tag-based releases (stable + beta), concurrency groups, CPM dependency caching, non-blocking clang-tidy lint job, reusable build workflow via workflow_call
 - Replaced deprecated `marvinpinto/action-automatic-releases` with `softprops/action-gh-release@v2` — single release per tag with all platforms bundled
 - Replaced `mathrix-education/setup-sentry-cli` with direct sentry-cli install; Sentry jobs now run as non-blocking (`continue-on-error`) and are guarded by token presence
 - Split release workflow into separate jobs: build, prepare, sentry, release, update-metadata
 - Dropped Qt5 from CI: Jammy Dockerfile upgraded to Qt6, removed Qt5 logic from prepare-workspace-env
 - Removed dead CI files: docker/ubuntu20.04, docker/ubuntu20.04_qt5.15, docker/oracle7, docker/oracle8, test_env.yml
 - Extracted macOS framework symlink repair into standalone script (`scripts/fix_macos_frameworks.sh`)
 - Added auto-changelog generation in release workflow using `scripts/gen_changelog.py`

## Tests:
 - Added unit tests for regex, encoding, line types, and configuration modules

---

# 2022-06:
## Documentation:
 - [d711ddeb](https://github.com/variar/klogg/commit/d711ddeb): update build documentation [skip ci] (Anton Filimonov)
## Code refactoring:
 - [cf3947a2](https://github.com/variar/klogg/commit/cf3947a2): move io thread for regex matching outside of TBB (Anton Filimonov)
 - [35772f81](https://github.com/variar/klogg/commit/35772f81): simplify operations queue (Anton Filimonov)
## Build system:
 - [f61a2dc4](https://github.com/variar/klogg/commit/f61a2dc4): fix qt6 windows build (Anton Filimonov)
 - [12b36c62](https://github.com/variar/klogg/commit/12b36c62): use host version for osx deployment target by default (#481) (Anton Filimonov)
 - [d1ecc595](https://github.com/variar/klogg/commit/d1ecc595): fix deprecated QFontDatabase use (#481) (Anton Filimonov)
 - [29b40f99](https://github.com/variar/klogg/commit/29b40f99): use osx target 10.15 for Qt6 on Mac [skip ci] (#451) (Anton Filimonov)
## Continuous integration workflow:
 - [cca81764](https://github.com/variar/klogg/commit/cca81764): build packages for ubuntu 22.04 and fixes for Qt6 packaging (Anton Filimonov)
 - [af4ef1c3](https://github.com/variar/klogg/commit/af4ef1c3): install qt5compat for qt6 build on windows (Anton Filimonov)
 - [b55fde62](https://github.com/variar/klogg/commit/b55fde62): add qt6 packages for windows (Anton Filimonov)
 - [e3e9b246](https://github.com/variar/klogg/commit/e3e9b246): split workflow to smaller actions (Anton Filimonov)
 - [56d08c2c](https://github.com/variar/klogg/commit/56d08c2c): fix macos artifacts publishing [skip ci] (Anton Filimonov)
 - [043e864d](https://github.com/variar/klogg/commit/043e864d): use correct paths for Qt6 on mac (Anton Filimonov)
 - [de85fe7f](https://github.com/variar/klogg/commit/de85fe7f): switch for Qt6 LTS release for mac qt6 build (Anton Filimonov)
 - [8b522407](https://github.com/variar/klogg/commit/8b522407): install qt5compat for mac qt6 build (Anton Filimonov)
 - [3fe69f1c](https://github.com/variar/klogg/commit/3fe69f1c): try building with Qt6 on Mac (Anton Filimonov)
 - [ec58a1d3](https://github.com/variar/klogg/commit/ec58a1d3): fix sed for mac distribution.xml (Anton Filimonov)
 - [32c34b10](https://github.com/variar/klogg/commit/32c34b10): make better macos pkg (Anton Filimonov)
 - [6503e127](https://github.com/variar/klogg/commit/6503e127): fix mac pkg code sign (Anton Filimonov)
 - [553d2937](https://github.com/variar/klogg/commit/553d2937): import mac certs in one action (Anton Filimonov)
 - [0632e2fc](https://github.com/variar/klogg/commit/0632e2fc): let dpkg figure out dependencies for deb package (Anton Filimonov)
 - [e41b3353](https://github.com/variar/klogg/commit/e41b3353): add mac keys to same keychain (Anton Filimonov)
 - [91d5844b](https://github.com/variar/klogg/commit/91d5844b): try make better RPM deps (Anton Filimonov)
 - [51617738](https://github.com/variar/klogg/commit/51617738): add install cert to separate keychain (Anton Filimonov)
 - [d8e244a3](https://github.com/variar/klogg/commit/d8e244a3): make better deb packages (Anton Filimonov)
 - [6b50bf92](https://github.com/variar/klogg/commit/6b50bf92): fix mac codesign (Anton Filimonov)
 - [e6ac5502](https://github.com/variar/klogg/commit/e6ac5502): build pkg for mac (Anton Filimonov)
 - [789ad321](https://github.com/variar/klogg/commit/789ad321): use native compilers for each linux container (#480) (Anton Filimonov)
 - [b11582b9](https://github.com/variar/klogg/commit/b11582b9): fix path for macdeployqt (Anton Filimonov)
 - [cf41e9db](https://github.com/variar/klogg/commit/cf41e9db): fix mac build in CI (Anton Filimonov)
 - [a852c8e4](https://github.com/variar/klogg/commit/a852c8e4): add 3rdparty sources snapshot to release artifacts (Anton Filimonov)
 - [d4f7b34f](https://github.com/variar/klogg/commit/d4f7b34f): add 3rdparty sources snapshot to release artifacts (Anton Filimonov)
 - [e83ace65](https://github.com/variar/klogg/commit/e83ace65): don't depend on tests libs if not building tests (Anton Filimonov)
## Code refactoring:
 - [f88365f5](https://github.com/variar/klogg/commit/f88365f5): Code refactor, utilize unique_ptr and unused vars, lower scope code and using std::move() (#478) (Herman Semenov)
# 2022-05:
## Documentation:
 - [fb645849](https://github.com/variar/klogg/commit/fb645849): add AppImage to readme [skip ci] (Anton Filimonov)
## Tests:
 - [d92cae8d](https://github.com/variar/klogg/commit/d92cae8d): fix tests (Anton Filimonov)
 - [d759c438](https://github.com/variar/klogg/commit/d759c438): fix tests (Anton Filimonov)
## Build system:
 - [4f03e86a](https://github.com/variar/klogg/commit/4f03e86a): fix mac build (Anton Filimonov)
 - [17a87941](https://github.com/variar/klogg/commit/17a87941): fix build containers (Anton Filimonov)
 - [78a79c87](https://github.com/variar/klogg/commit/78a79c87): fix build containers (Anton Filimonov)
 - [3008f573](https://github.com/variar/klogg/commit/3008f573): add missing dep (Anton Filimonov)
## Continuous integration workflow:
 - [9d9215ee](https://github.com/variar/klogg/commit/9d9215ee): upload all artifacts to releases [skip ci] (Anton Filimonov)
 - [a86c5dba](https://github.com/variar/klogg/commit/a86c5dba): make different names for linux packages (Anton Filimonov)
 - [f5dc701f](https://github.com/variar/klogg/commit/f5dc701f): fix appimage packaging (Anton Filimonov)
 - [f0b6325b](https://github.com/variar/klogg/commit/f0b6325b): remove jammy, add oracle linux 8 (Anton Filimonov)
 - [9203ec54](https://github.com/variar/klogg/commit/9203ec54): build packages for more platforms (Anton Filimonov)
# 2022-04:
## New features:
 - [bcb71b50](https://github.com/variar/klogg/commit/bcb71b50): add a replace data in scratchpad action (#408) (Anton Filimonov)
## Documentation:
 - [156f4c77](https://github.com/variar/klogg/commit/156f4c77): update documentation for new release (Anton Filimonov)
## Build system:
 - [97189cf2](https://github.com/variar/klogg/commit/97189cf2): update tbb sha (Anton Filimonov)
 - [9d401a57](https://github.com/variar/klogg/commit/9d401a57): macdeployqtfix still uses python2 (Anton Filimonov)
 - [d40e78f4](https://github.com/variar/klogg/commit/d40e78f4): use absolute path for macdeployqtfix (Anton Filimonov)
 - [057dfd0e](https://github.com/variar/klogg/commit/057dfd0e): copy tbb libs from new location (Anton Filimonov)
 - [05aaadc2](https://github.com/variar/klogg/commit/05aaadc2): use python to call macdeployqt script (Anton Filimonov)
 - [8121e34a](https://github.com/variar/klogg/commit/8121e34a): use logsquirl fork of tbb for static build (Anton Filimonov)
 - [05d9a867](https://github.com/variar/klogg/commit/05d9a867): fix macdeployqtfix path (Anton Filimonov)
 - [0d6f9f13](https://github.com/variar/klogg/commit/0d6f9f13): copy tbb shared lib for win32 (Anton Filimonov)
 - [c5efb31f](https://github.com/variar/klogg/commit/c5efb31f): use shared tbb only for Win (Anton Filimonov)
 - [96d8b6aa](https://github.com/variar/klogg/commit/96d8b6aa): fix hyperscan includes (Anton Filimonov)
 - [286e78cc](https://github.com/variar/klogg/commit/286e78cc): don't use deprecated method (Anton Filimonov)
 - [8ba6b304](https://github.com/variar/klogg/commit/8ba6b304): fix uchardet include (Anton Filimonov)
 - [4cb6a1a6](https://github.com/variar/klogg/commit/4cb6a1a6): add git to build containters (Anton Filimonov)
 - [0c0fde02](https://github.com/variar/klogg/commit/0c0fde02): use own fork of hyperscan (Anton Filimonov)
 - [8d8ef200](https://github.com/variar/klogg/commit/8d8ef200): fix uchardet (Anton Filimonov)
 - [0ae6d42a](https://github.com/variar/klogg/commit/0ae6d42a): use CPM to get external dependencies (Anton Filimonov)
## Continuous integration workflow:
 - [2e3ee10c](https://github.com/variar/klogg/commit/2e3ee10c): workaround for Github broken elastic index for workflow runs [skip ci] (Anton Filimonov)
 - [45dc0279](https://github.com/variar/klogg/commit/45dc0279): add more tracing to debug failing test (Anton Filimonov)
 - [d7d890bb](https://github.com/variar/klogg/commit/d7d890bb): copy tbb only on win32 (Anton Filimonov)
# 2022-03:
## New features:
 - [fed53dee](https://github.com/variar/klogg/commit/fed53dee): show scratchpad when send data to it (#408) (Anton Filimonov)
## Documentation:
 - [901e4ade](https://github.com/variar/klogg/commit/901e4ade): update list of sponsors and contributors [skip ci] (Anton Filimonov)
## Build system:
 - [4c39210f](https://github.com/variar/klogg/commit/4c39210f): fix qt6 build on windows (Anton Filimonov)
 - [8b66d11a](https://github.com/variar/klogg/commit/8b66d11a): fix crashpad build on windows (Anton Filimonov)
 - [c5c70229](https://github.com/variar/klogg/commit/c5c70229): don't include 3rdparty readme into packages (Anton Filimonov)
 - [16225288](https://github.com/variar/klogg/commit/16225288): fix build for qt 5.9 (Anton Filimonov)
## Continuous integration workflow:
 - [ef8456bc](https://github.com/variar/klogg/commit/ef8456bc): add ts to codesign requests (Anton Filimonov)
 - [683c1c35](https://github.com/variar/klogg/commit/683c1c35): revert to windows 2019 runner (Anton Filimonov)
 - [b855c762](https://github.com/variar/klogg/commit/b855c762): update vcredist paths (Anton Filimonov)
 - [5aa5f8ce](https://github.com/variar/klogg/commit/5aa5f8ce): check new paths on windows [skip ci] (Anton Filimonov)
## Other commits:
 - [400da159](https://github.com/variar/klogg/commit/400da159): Revert "chore: update sentry to 0.4.15" (Anton Filimonov)
# 2022-02:
## Build system:
 - [8002ed8a](https://github.com/variar/klogg/commit/8002ed8a): fix build on old Qt (Anton Filimonov)
## Continuous integration workflow:
 - [4e403031](https://github.com/variar/klogg/commit/4e403031): remove rpm check for now as centos is obsolete (Anton Filimonov)
 - [243b958f](https://github.com/variar/klogg/commit/243b958f): use rhel8 to check rpm (Anton Filimonov)
 - [8fe1b1d6](https://github.com/variar/klogg/commit/8fe1b1d6): update centos8 docker to point to vault.centos.org (Anton Filimonov)
# 2022-01:
## Continuous integration workflow:
 - [aff1f1ce](https://github.com/variar/klogg/commit/aff1f1ce): sign uninstaller (Anton Filimonov)
## Other commits:
 - [3a561a2a](https://github.com/variar/klogg/commit/3a561a2a): [skip ci] update latest version (Anton Filimonov)
# 2021-12:
## New features:
 - [e874eb12](https://github.com/variar/klogg/commit/e874eb12): add more shortcuts (#407, #408) (Anton Filimonov)
 - [fb478e62](https://github.com/variar/klogg/commit/fb478e62): quick send selection to scratchpad (#408) (Anton Filimonov)
 - [80771eeb](https://github.com/variar/klogg/commit/80771eeb): reset color labeling cycle when clearing all labels (#270) (Anton Filimonov)
 - [f48dda65](https://github.com/variar/klogg/commit/f48dda65): allow to configure dark palette (#430) (Anton Filimonov)
 - [7bb565a3](https://github.com/variar/klogg/commit/7bb565a3): allow to set default encoding (#431) (Anton Filimonov)
## Continuous integration workflow:
 - [5a07c58e](https://github.com/variar/klogg/commit/5a07c58e): add win codesigning back (Anton Filimonov)
 - [a8a4eb06](https://github.com/variar/klogg/commit/a8a4eb06): add verbose output for macos notarize actions (Anton Filimonov)
## Build system:
 - [1a7a5a4d](https://github.com/variar/klogg/commit/1a7a5a4d): Revert "fix: fix link order for new tbb" (Anton Filimonov)
# 2021-11:
## Bug fixes:
 - [e75f29ab](https://github.com/variar/klogg/commit/e75f29ab): Set preferences dialog for Mac (#428) (Anton Filimonov)
## Continuous integration workflow:
 - [f1380935](https://github.com/variar/klogg/commit/f1380935): Remove codesign on windows (Anton Filimonov)
 - [94408bb7](https://github.com/variar/klogg/commit/94408bb7): Fix openssl link (Anton Filimonov)
# 2021-10:
## Build system:
 - [6d4535cd](https://github.com/variar/klogg/commit/6d4535cd): Use Qt6 if available (Stephan Vedder)
# 2021-09:
## New features:
 - [5c6c4008](https://github.com/variar/klogg/commit/5c6c4008): use better color labels (#270) (Anton Filimonov)
 - [01d942b8](https://github.com/variar/klogg/commit/01d942b8): add colors to context menu on win (Anton Filimonov)
## Code refactoring:
 - [6f503b99](https://github.com/variar/klogg/commit/6f503b99): make serial graph node explicit (Anton Filimonov)
 - [72cfdc8c](https://github.com/variar/klogg/commit/72cfdc8c): make indexing graph more readable and add traces (Anton Filimonov)
## Continuous integration workflow:
 - [d7f39db6](https://github.com/variar/klogg/commit/d7f39db6): add manual release actions (#380)[skip ci] (Anton Filimonov)
## Other commits:
 - [a7cf50f5](https://github.com/variar/klogg/commit/a7cf50f5): Fixing typo in README (#400)  (by @Lightjohn) (Jonathan)
# 2021-08:
## New features:
 - [5ba7ba91](https://github.com/variar/klogg/commit/5ba7ba91): add manifest for scoop installer [skip ci] (Anton Filimonov)
 - [9c30baa3](https://github.com/variar/klogg/commit/9c30baa3): improve boolean expression error messages (#389) (Anton Filimonov)
 - [b9ded7d9](https://github.com/variar/klogg/commit/b9ded7d9): add dark style based on windows qt style (#394) [ci release] (Anton Filimonov)
 - [cfe29e6d](https://github.com/variar/klogg/commit/cfe29e6d): allow to activate multiple highlighter sets (#360) (Anton Filimonov)
 - [c2422374](https://github.com/variar/klogg/commit/c2422374): allow to edit color label names (Anton Filimonov)
 - [939e1121](https://github.com/variar/klogg/commit/939e1121): remove single line selection fill (#385) (Anton Filimonov)
 - [4963c2c0](https://github.com/variar/klogg/commit/4963c2c0): allow to select cycling color labels (#270) (Anton Filimonov)
 - [c104fd24](https://github.com/variar/klogg/commit/c104fd24): add context menu for color labels (#270) (Anton Filimonov)
 - [0aa6f8cf](https://github.com/variar/klogg/commit/0aa6f8cf): allow to turn off quick highlight with cycle key (#270) (Anton Filimonov)
 - [4331885b](https://github.com/variar/klogg/commit/4331885b): allow to hide ansi color sequences in displayed text (#338) (Anton Filimonov)
 - [857ddf8a](https://github.com/variar/klogg/commit/857ddf8a): better copy text handling for path line (Anton Filimonov)
 - [355412ac](https://github.com/variar/klogg/commit/355412ac): allow to configure quick highlighters (#270) (Anton Filimonov)
## Documentation:
 - [f2a42b98](https://github.com/variar/klogg/commit/f2a42b98): add section about docs to contributing guide [skip ci] (Anton Filimonov)
 - [1b727814](https://github.com/variar/klogg/commit/1b727814): merge changes from lilventi/logsquirl [skip ci] (Anton Filimonov)
 - [c483723d](https://github.com/variar/klogg/commit/c483723d): fix typos (Anton Filimonov)
## Code refactoring:
 - [567df0c9](https://github.com/variar/klogg/commit/567df0c9): add logsquirl_ prefix to all logsquirl libs (Anton Filimonov)
 - [8f9feef1](https://github.com/variar/klogg/commit/8f9feef1): move logdata headers to top (Anton Filimonov)
 - [c8e011ea](https://github.com/variar/klogg/commit/c8e011ea): move regex wrappers to its own library (Anton Filimonov)
 - [9fc68073](https://github.com/variar/klogg/commit/9fc68073): fix unneeded initialization (Anton Filimonov)
 - [cfd4ed0c](https://github.com/variar/klogg/commit/cfd4ed0c): make parseDataBlock code more readable (Anton Filimonov)
## Build system:
 - [b3e7d673](https://github.com/variar/klogg/commit/b3e7d673): try to disable lto to fix build error on centos (Anton Filimonov)
## Continuous integration workflow:
 - [1e46c9c2](https://github.com/variar/klogg/commit/1e46c9c2): test discord webhook (#380)[skip ci] (Anton Filimonov)
 - [f9bec82a](https://github.com/variar/klogg/commit/f9bec82a): move release flow to manual workflow (#380)[skip ci] (Anton Filimonov)
 - [88665c19](https://github.com/variar/klogg/commit/88665c19): put version into separate artifact (#380) (Anton Filimonov)
 - [33e7f616](https://github.com/variar/klogg/commit/33e7f616): extract version from artifacts (#380) [skip ci] (Anton Filimonov)
 - [c1d18dea](https://github.com/variar/klogg/commit/c1d18dea): add draft for ci release workflow (#380) [skip ci] (Anton Filimonov)
 - [1502489c](https://github.com/variar/klogg/commit/1502489c): move cmake lto def to other action (Anton Filimonov)
 - [b06efccd](https://github.com/variar/klogg/commit/b06efccd): diagnose lto error (Anton Filimonov)
 - [a45ad09e](https://github.com/variar/klogg/commit/a45ad09e): disable lto only for centos (Anton Filimonov)
 - [ccf71c21](https://github.com/variar/klogg/commit/ccf71c21): try to avoid gcc lto bug [ci release] (Anton Filimonov)
 - [63a26634](https://github.com/variar/klogg/commit/63a26634): try building in containers for linux (Anton Filimonov)
 - [003f3d37](https://github.com/variar/klogg/commit/003f3d37): simplify boost preparation (Anton Filimonov)
 - [fa2a4053](https://github.com/variar/klogg/commit/fa2a4053): remove old workflows (Anton Filimonov)
 - [7e14983c](https://github.com/variar/klogg/commit/7e14983c): actually disable tests in build action (Anton Filimonov)
 - [1b472d72](https://github.com/variar/klogg/commit/1b472d72): move test to separate action (Anton Filimonov)
# 2021-07:
## New features:
 - [ccbd0b28](https://github.com/variar/klogg/commit/ccbd0b28): allow to edit search history (#309) (Anton Filimonov)
 - [1707ef8c](https://github.com/variar/klogg/commit/1707ef8c): add file to recent files list on manual close (#131) (Anton Filimonov)
 - [d7ccfe31](https://github.com/variar/klogg/commit/d7ccfe31): adjust horizontal scroll page step (#163) (Anton Filimonov)
 - [7b5feec4](https://github.com/variar/klogg/commit/7b5feec4): add more search and follow settings (#283, #363) (Anton Filimonov)
 - [09419c54](https://github.com/variar/klogg/commit/09419c54): allow to configure search history (#364) (Anton Filimonov)
 - [cac0afef](https://github.com/variar/klogg/commit/cac0afef): deselect quick highlighters on same shortcut (#270) (Anton Filimonov)
 - [ac36a09e](https://github.com/variar/klogg/commit/ac36a09e): allow to change font size with mouse wheel (#359) (Anton Filimonov)
## Documentation:
 - [02bf08ea](https://github.com/variar/klogg/commit/02bf08ea): document commit message prefixes (Anton Filimonov)
## Build system:
 - [3987a4e5](https://github.com/variar/klogg/commit/3987a4e5): fix build on older Qt (Anton Filimonov)
## Other commits:
 - [38084e32](https://github.com/variar/klogg/commit/38084e32): [skip ci] chore: update minimal required compilers (Anton Filimonov)
# 2021-06:
## New features:
 - [e84ad461](https://github.com/variar/klogg/commit/e84ad461): allow alpha-channel for highlighters (#337) (Anton Filimonov)
 - [cd6efb9e](https://github.com/variar/klogg/commit/cd6efb9e): [ci release] feature: add experimental color labels (#270) (Anton Filimonov)
 - [aee7244d](https://github.com/variar/klogg/commit/aee7244d): add list of prominent  features in dev builds (Anton Filimonov)
 - [be2d40d9](https://github.com/variar/klogg/commit/be2d40d9): allow files with more than 2147483647 lines (#339, #341) (Anton Filimonov)
 - [4657f4ae](https://github.com/variar/klogg/commit/4657f4ae): add runtime cpu check (#343) (#344) (Anton Filimonov)
 - [4c29f49f](https://github.com/variar/klogg/commit/4c29f49f): [ci release] feature: Add go to line action in menu (#334) (Anton Filimonov)
 - [406e4ba4](https://github.com/variar/klogg/commit/406e4ba4): Allow to configure main window shortcuts (#26) (Anton Filimonov)
 - [9d5f252d](https://github.com/variar/klogg/commit/9d5f252d): improve shortcuts edit dialog (#26) (Anton Filimonov)
 - [9f89d3b9](https://github.com/variar/klogg/commit/9f89d3b9): allow to set predefined filters pattern mode (#243, #305) (Anton Filimonov)
 - [6ed90ee3](https://github.com/variar/klogg/commit/6ed90ee3): allow to change predefined filters order (#243) (Anton Filimonov)
 - [564bd1db](https://github.com/variar/klogg/commit/564bd1db): Add links to Discord and Telegram groups (Anton Filimonov)
 - [f63ad53c](https://github.com/variar/klogg/commit/f63ad53c): [ci release] Allow to configure main search highlight jitter (Anton Filimonov)
 - [b9b25ff0](https://github.com/variar/klogg/commit/b9b25ff0): [ci release] Add option to variate highlight colors (Anton Filimonov)
## Bug fixes:
 - [bb2d9faa](https://github.com/variar/klogg/commit/bb2d9faa): [ci release] fix: save settings from View menu (#349) (Anton Filimonov)
 - [9711a68a](https://github.com/variar/klogg/commit/9711a68a): [ci release] fix: initialize regex checkbox (#342) (Anton Filimonov)
 - [c5482ffd](https://github.com/variar/klogg/commit/c5482ffd): Remove unintentional variance for main match (Anton Filimonov)
 - [854e9b00](https://github.com/variar/klogg/commit/854e9b00): Update SingleApplication from upstream (#228, #329) (Anton Filimonov)
## Documentation:
 - [d73edf10](https://github.com/variar/klogg/commit/d73edf10): [skip ci] add links to chats (Anton Filimonov)
 - [6cff6e9b](https://github.com/variar/klogg/commit/6cff6e9b): [skip ci] profreading (Anton Filimonov)
 - [eae77815](https://github.com/variar/klogg/commit/eae77815): [skip ci] Add article for boolean expressions (Anton Filimonov)
 - [2246de3c](https://github.com/variar/klogg/commit/2246de3c): Add mimalloc to notice (Anton Filimonov)
## Performance:
 - [24cc11b6](https://github.com/variar/klogg/commit/24cc11b6): Use more direct access to variables in boolean evaluator (Anton Filimonov)
 - [d89b561a](https://github.com/variar/klogg/commit/d89b561a): Switch to robinhoog sets in exrptk (Anton Filimonov)
## Code refactoring:
 - [f5f24395](https://github.com/variar/klogg/commit/f5f24395): [ci release] Move boolean evaluator to its own TU (Anton Filimonov)
## Build system:
 - [30c9ee8a](https://github.com/variar/klogg/commit/30c9ee8a): fix build (Anton Filimonov)
## Other commits:
 - [afec3cbf](https://github.com/variar/klogg/commit/afec3cbf): [skip ci] chore: update latest version (Anton Filimonov)
# 2021-05:
## New feature:
 - [154b8994](https://github.com/variar/klogg/commit/154b8994): [ci release] Add user-configurable shortcuts (wip) (Anton Filimonov)
 - [4acfd7bc](https://github.com/variar/klogg/commit/4acfd7bc): Add highlight for matching patterns (Anton Filimonov)
 - [c687f271](https://github.com/variar/klogg/commit/c687f271): [ci release] Add/Replace/Exclude for combination mode (Anton Filimonov)
 - [0aae3b02](https://github.com/variar/klogg/commit/0aae3b02): [ci release] Add boolean pattern combination (Anton Filimonov)
 - [cf1b8456](https://github.com/variar/klogg/commit/cf1b8456): Allow to cancel archives extraction (Anton Filimonov)
## Bug fixes:
 - [70799af6](https://github.com/variar/klogg/commit/70799af6): [ci release] Adapt shortcuts to older Qt (Anton Filimonov)
 - [7228c9b5](https://github.com/variar/klogg/commit/7228c9b5): [ci release] Fix leading zeroes count on msvc (Anton Filimonov)
 - [2a0eb5e6](https://github.com/variar/klogg/commit/2a0eb5e6): Do not touch config too frequently (Anton Filimonov)
 - [f64d8461](https://github.com/variar/klogg/commit/f64d8461): Fix crash on reloading file during search (Anton Filimonov)
 - [b0c00418](https://github.com/variar/klogg/commit/b0c00418): [ci release] Fix lifetime issues and code style (Anton Filimonov)
 - [2e25c222](https://github.com/variar/klogg/commit/2e25c222): Try use mimalloc v2 (#323) (Anton Filimonov)
 - [b4df7404](https://github.com/variar/klogg/commit/b4df7404): [ci release] Handle more error cases when copy to clipboard (Anton Filimonov)
 - [24012d20](https://github.com/variar/klogg/commit/24012d20): Make matches overview usable for a lot of matches (Anton Filimonov)
 - [283e9fc5](https://github.com/variar/klogg/commit/283e9fc5): Use proper throttling for search progress (Anton Filimonov)
 - [b3a3c100](https://github.com/variar/klogg/commit/b3a3c100): Capture exceptions in tbb threads (Anton Filimonov)
 - [51f6eb80](https://github.com/variar/klogg/commit/51f6eb80): Fix plog and QString (Anton Filimonov)
 - [60fd9a46](https://github.com/variar/klogg/commit/60fd9a46): [skip ci] fix discord link (Anton Filimonov)
 - [402a6975](https://github.com/variar/klogg/commit/402a6975): Try use Qt command line parser (#223) (Anton Filimonov)
 - [f3dd91da](https://github.com/variar/klogg/commit/f3dd91da): [ci release] Enabled crash reporting back (Anton Filimonov)
 - [ba058366](https://github.com/variar/klogg/commit/ba058366): Allow incremental quickfind mode for regex (Anton Filimonov)
 - [f2b1b998](https://github.com/variar/klogg/commit/f2b1b998): Do not break selection on Punctuation_Connector (Anton Filimonov)
 - [b39641f6](https://github.com/variar/klogg/commit/b39641f6): [ci release] Fix crash on last line (Anton Filimonov)
 - [c09d0cc7](https://github.com/variar/klogg/commit/c09d0cc7): [ci release] disable malloc override on mac (Anton Filimonov)
 - [cbcdc4ce](https://github.com/variar/klogg/commit/cbcdc4ce): Switch back to TBB malloc (Anton Filimonov)
 - [886e0de9](https://github.com/variar/klogg/commit/886e0de9): [ci release] Make Esc reset focus to main view (#168) (Anton Filimonov)
 - [8ce767af](https://github.com/variar/klogg/commit/8ce767af): Close QuickFind by Esc (#168) (Anton Filimonov)
 - [50c27808](https://github.com/variar/klogg/commit/50c27808): Refuse to index files with too long lines (Anton Filimonov)
 - [fadb25fb](https://github.com/variar/klogg/commit/fadb25fb): Fix matching with parentheses (#303) (Anton Filimonov)
 - [385c7dce](https://github.com/variar/klogg/commit/385c7dce): [skip ci] Fix latest version (Anton Filimonov)
 - [3d725b3d](https://github.com/variar/klogg/commit/3d725b3d): Set bearer timeout to very large value (Anton Filimonov)
 - [94925d40](https://github.com/variar/klogg/commit/94925d40): Fix typo (#295) (Anton Filimonov)
 - [96ba60f5](https://github.com/variar/klogg/commit/96ba60f5): Do not allow character height to be zero (Anton Filimonov)
 - [a22c7f9a](https://github.com/variar/klogg/commit/a22c7f9a): Add back option to select preferred regex engine (Anton Filimonov)
 - [9826b628](https://github.com/variar/klogg/commit/9826b628): Fix crash when enqueing new operation in worker destructor (Anton Filimonov)
 - [0baf9546](https://github.com/variar/klogg/commit/0baf9546): Actually save default splitter to config (#174) (Anton Filimonov)
 - [7e839891](https://github.com/variar/klogg/commit/7e839891): Start new window session for file from command line (Anton Filimonov)
## Documentation:
 - [c6701beb](https://github.com/variar/klogg/commit/c6701beb): [ci release] Add documentation for logical patern combination (Anton Filimonov)
 - [a354c71c](https://github.com/variar/klogg/commit/a354c71c): update notice (Anton Filimonov)
 - [51f53772](https://github.com/variar/klogg/commit/51f53772): [skip ci] try add image to readme (Anton Filimonov)
 - [ec6028ee](https://github.com/variar/klogg/commit/ec6028ee): Add Gitter badge (#317) (The Gitter Badger)
 - [3d8deb10](https://github.com/variar/klogg/commit/3d8deb10): [skip ci] Add post about memory allocation (Anton Filimonov)
 - [fc6324a6](https://github.com/variar/klogg/commit/fc6324a6): [skip ci] add KO FI link (Anton Filimonov)
 - [59816030](https://github.com/variar/klogg/commit/59816030): [skip ci] add patreon link (Anton Filimonov)
 - [6105d627](https://github.com/variar/klogg/commit/6105d627): [skip ci] provide list of fixed glogg issues on separate page (Anton Filimonov)
 - [4337ac51](https://github.com/variar/klogg/commit/4337ac51): [skip ci] add c++17 in build requirements (Anton Filimonov)
 - [27d75262](https://github.com/variar/klogg/commit/27d75262): [skip ci] fix video comment (Anton Filimonov)
 - [fc8d5699](https://github.com/variar/klogg/commit/fc8d5699): [skip ci] add list of fixed glogg issues and perf comparison (Anton Filimonov)
 - [11233a00](https://github.com/variar/klogg/commit/11233a00): [skip ci] add visible link to github releases (Anton Filimonov)
## Performance:
 - [7e80d4ac](https://github.com/variar/klogg/commit/7e80d4ac): Use faster digits count (Anton Filimonov)
 - [6aa7ee43](https://github.com/variar/klogg/commit/6aa7ee43): [ci release] Make fast path for regex matching (Anton Filimonov)
 - [dcbc65a8](https://github.com/variar/klogg/commit/dcbc65a8): Switch exprtk to robin_hood maps (Anton Filimonov)
 - [229daec3](https://github.com/variar/klogg/commit/229daec3): Decode whole search block at once (Anton Filimonov)
 - [8de8cdad](https://github.com/variar/klogg/commit/8de8cdad): Replace tbb malloc with mimalloc (Anton Filimonov)
 - [50bae545](https://github.com/variar/klogg/commit/50bae545): Using roaring bitmaps to store marks and matches (Anton Filimonov)
## Code refactoring:
 - [6c4262c8](https://github.com/variar/klogg/commit/6c4262c8): More code cleanup (Anton Filimonov)
 - [b2e5b1cf](https://github.com/variar/klogg/commit/b2e5b1cf): Add back memory stats (Anton Filimonov)
 - [58aed568](https://github.com/variar/klogg/commit/58aed568): Code cleanup (Anton Filimonov)
 - [cd5ced3b](https://github.com/variar/klogg/commit/cd5ced3b): Remove unused operations (Anton Filimonov)
 - [f00725b5](https://github.com/variar/klogg/commit/f00725b5): Reduce nesting (Anton Filimonov)
 - [6054d5ff](https://github.com/variar/klogg/commit/6054d5ff): More QtConcurrent cleanup (Anton Filimonov)
 - [9616e63f](https://github.com/variar/klogg/commit/9616e63f): [ci release] Replace some QtConcurrent uses with TBB (Anton Filimonov)
 - [10ba5fed](https://github.com/variar/klogg/commit/10ba5fed): Add more accurate resource wrapper (Anton Filimonov)
 - [ed982634](https://github.com/variar/klogg/commit/ed982634): Remove abseil dependency (Anton Filimonov)
 - [c7b86edb](https://github.com/variar/klogg/commit/c7b86edb): Use standard mutext (Anton Filimonov)
 - [469a3b8b](https://github.com/variar/klogg/commit/469a3b8b): Code cleanup (Anton Filimonov)
 - [33760b0c](https://github.com/variar/klogg/commit/33760b0c): Code cleanup (Anton Filimonov)
 - [95472955](https://github.com/variar/klogg/commit/95472955): Fixes for C++ 17 (Anton Filimonov)
 - [d5ea5954](https://github.com/variar/klogg/commit/d5ea5954): Switch to C++ 17 (Anton Filimonov)
 - [1e8c20ac](https://github.com/variar/klogg/commit/1e8c20ac): Remove immer after switching to roaring bitmaps (Anton Filimonov)
 - [c962ba93](https://github.com/variar/klogg/commit/c962ba93): Code cleanup (Anton Filimonov)
 - [881a67ec](https://github.com/variar/klogg/commit/881a67ec): Use string_view for safety and clarity (Anton Filimonov)
## Tests:
 - [a27f0ae6](https://github.com/variar/klogg/commit/a27f0ae6): Fix tests (Anton Filimonov)
 - [6736068f](https://github.com/variar/klogg/commit/6736068f): [ci release] fix tests (Anton Filimonov)
 - [72425357](https://github.com/variar/klogg/commit/72425357): [ci release] Fix test on mac (Anton Filimonov)
 - [5cdfd91f](https://github.com/variar/klogg/commit/5cdfd91f): [ci release] Fix test on mac (Anton Filimonov)
 - [cb3710f1](https://github.com/variar/klogg/commit/cb3710f1): Enable polling on Mac for tests (Anton Filimonov)
 - [d4840a9b](https://github.com/variar/klogg/commit/d4840a9b): Try wait for ui state (Anton Filimonov)
 - [dcee04ef](https://github.com/variar/klogg/commit/dcee04ef): Revert "bypass flaky tests" (Anton Filimonov)
 - [96aec79f](https://github.com/variar/klogg/commit/96aec79f): [ci release] bypass flaky tests (Anton Filimonov)
 - [305a4944](https://github.com/variar/klogg/commit/305a4944): More flaky tests (Anton Filimonov)
 - [892bda7f](https://github.com/variar/klogg/commit/892bda7f): Try fix flaky test (Anton Filimonov)

## Build system:
 - [0480506a](https://github.com/variar/klogg/commit/0480506a): Fix build (Anton Filimonov)
 - [ffe73be3](https://github.com/variar/klogg/commit/ffe73be3): [ci release] fix build (Anton Filimonov)
 - [c8ea47dd](https://github.com/variar/klogg/commit/c8ea47dd): [WIP] fix build (Anton Filimonov)
 - [c93241b6](https://github.com/variar/klogg/commit/c93241b6): Fix x86 build (Anton Filimonov)
 - [663998f4](https://github.com/variar/klogg/commit/663998f4): Fix mac build (Anton Filimonov)
 - [c03488bf](https://github.com/variar/klogg/commit/c03488bf): Use system KArchive if available (Anton Filimonov)
 - [f8286785](https://github.com/variar/klogg/commit/f8286785): Allow to use system abseil (#300) (Anton Filimonov)
 - [d5d2107c](https://github.com/variar/klogg/commit/d5d2107c): [skip ci] logsquirl will try to use system libraries (Anton Filimonov)
 - [a1c4c8f9](https://github.com/variar/klogg/commit/a1c4c8f9): Try using system provided libraries (#300) (Anton Filimonov)
 - [b5b00ded](https://github.com/variar/klogg/commit/b5b00ded): [ci release] fix mac build (Anton Filimonov)
 - [1793ba7b](https://github.com/variar/klogg/commit/1793ba7b): Fix x86 builds (Anton Filimonov)
## Continuous integration workflow:
 - [7fddde58](https://github.com/variar/klogg/commit/7fddde58): Build portable version only on Windows (Anton Filimonov)
 - [dbe45f7d](https://github.com/variar/klogg/commit/dbe45f7d): Use same version of boost for all CI builds (Anton Filimonov)
 - [12aa6196](https://github.com/variar/klogg/commit/12aa6196): Better visibility for Centos build (Anton Filimonov)
 - [95295ae0](https://github.com/variar/klogg/commit/95295ae0): Revert "Try to reduce pre-release notification" (Anton Filimonov)
 - [1a0e9a2c](https://github.com/variar/klogg/commit/1a0e9a2c): Try to reduce pre-release notification (Anton Filimonov)
 - [a77bf323](https://github.com/variar/klogg/commit/a77bf323): Simplify CI workflows (Anton Filimonov)
 - [3ceff618](https://github.com/variar/klogg/commit/3ceff618): Add openssl to centos build container (Anton Filimonov)
 - [cee1f57f](https://github.com/variar/klogg/commit/cee1f57f): Try to build rpm in centos docker container (Anton Filimonov)
 - [93818b11](https://github.com/variar/klogg/commit/93818b11): Try use gcc-8 to stay centos-compatible (Anton Filimonov) 
 - [eba242cc](https://github.com/variar/klogg/commit/eba242cc): Use recent appimage (Anton Filimonov)
 - [52971526](https://github.com/variar/klogg/commit/52971526): Disable rpm verification on CI builds (Anton Filimonov)
 - [0d864dfd](https://github.com/variar/klogg/commit/0d864dfd): Switch to Ubuntu 18.04 (Anton Filimonov)
 - [50fcd2f9](https://github.com/variar/klogg/commit/50fcd2f9): Do not use hyperscan on 32 bit Win builds (Anton Filimonov)
## Other commits:
 - [c16f41db](https://github.com/variar/klogg/commit/c16f41db): Add console grep-like utility (Anton Filimonov)
 - [633f177d](https://github.com/variar/klogg/commit/633f177d): Update minidump_dump (Anton Filimonov)
 - [b221456f](https://github.com/variar/klogg/commit/b221456f): [ci release] Add more memory stats to crashdumps (Anton Filimonov)
# 2021-04:
## New features:
 - [d4825701](https://github.com/variar/klogg/commit/d4825701): Move from PCRE to Hyperscan (Anton Filimonov)
 - [ae9a80b3](https://github.com/variar/klogg/commit/ae9a80b3): Add intel hyperscan (Anton Filimonov)
 - [59284807](https://github.com/variar/klogg/commit/59284807): Use automatic fallback to Qt regular expressions (Anton Filimonov)
 - [74187cd3](https://github.com/variar/klogg/commit/74187cd3): Add patch for hyperscan fat runtime build (#291) (Anton Filimonov)
 - [8e26da80](https://github.com/variar/klogg/commit/8e26da80): Switch to more simple dark style and require restart (Anton Filimonov)
 - [198f7ebe](https://github.com/variar/klogg/commit/198f7ebe): Relax add|replace search (Anton Filimonov)
 - [bf1b710e](https://github.com/variar/klogg/commit/bf1b710e): Add context menu item to search with the current selection (#285) (Dan Berindei)
 - [806b2b0d](https://github.com/variar/klogg/commit/806b2b0d): Add button to treat pattern as exclude filter (#22) (Anton Filimonov)
 - [aee2fe84](https://github.com/variar/klogg/commit/aee2fe84): Prepare for excluding patterns (Anton Filimonov)
## Bug fixes:
 - [1c686a43](https://github.com/variar/klogg/commit/1c686a43): Add KDAB to NOTICE and reduce debounce timeout (Anton Filimonov)
 - [8bbd446b](https://github.com/variar/klogg/commit/8bbd446b): Try more sofisticated signal debouncer (#286) (Anton Filimonov)
 - [8da81f49](https://github.com/variar/klogg/commit/8da81f49): Add custom tab close icons for Fusion style on Windows (#288) (Anton Filimonov)
 - [fe210507](https://github.com/variar/klogg/commit/fe210507): Fix non-monospace highlight and selection (#246) (Anton Filimonov)
 - [60267121](https://github.com/variar/klogg/commit/60267121): Fix line number area rendering (#249) (Anton Filimonov)
 - [3e7a413f](https://github.com/variar/klogg/commit/3e7a413f): Don't prevent horizontal scroll in follow mode (#247) (Anton Filimonov)
 - [1f1801d5](https://github.com/variar/klogg/commit/1f1801d5): Disable FSEvents backed (Anton Filimonov)
 - [22bdbbd2](https://github.com/variar/klogg/commit/22bdbbd2): Use common dispatch to threads (Anton Filimonov)
 - [97886ac7](https://github.com/variar/klogg/commit/97886ac7): Get rid of cmake warning (Anton Filimonov)
 - [0c77863f](https://github.com/variar/klogg/commit/0c77863f): Fix 0 for goto line (#244) (Anton Filimonov)
 - [85ac7605](https://github.com/variar/klogg/commit/85ac7605): Update selection on right click (#281) (Anton Filimonov)
 - [80f332da](https://github.com/variar/klogg/commit/80f332da): Add some bad_alloc catching (#235) (Anton Filimonov)
 - [18747786](https://github.com/variar/klogg/commit/18747786): Fix file monitor notifications spam (#286) (Anton Filimonov)
 - [b340f25e](https://github.com/variar/klogg/commit/b340f25e): Fix passing list of files to primary instance (Anton Filimonov)
 - [892494a4](https://github.com/variar/klogg/commit/892494a4): Fix command line help (Anton Filimonov)
 - [48b32815](https://github.com/variar/klogg/commit/48b32815): Made regex error text readable (#264) (Anton Filimonov)
 - [e627e1e2](https://github.com/variar/klogg/commit/e627e1e2): Fix icon reloading for dark theme (#264) (Anton Filimonov)
 - [10ce9b10](https://github.com/variar/klogg/commit/10ce9b10): Track context menu positon (#242) (Anton Filimonov)
 - [8ff6d7d8](https://github.com/variar/klogg/commit/8ff6d7d8): Fix deadlock on indexing (Anton Filimonov)
 - [30015015](https://github.com/variar/klogg/commit/30015015): Fix some dataraces from tsan (Anton Filimonov)
 - [9b0c3611](https://github.com/variar/klogg/commit/9b0c3611): Allow to set selection start and end (#242) (Anton Filimonov)
 - [6567a138](https://github.com/variar/klogg/commit/6567a138): Calculate head/tail hash after all indexing is done (Anton Filimonov)
 - [05241283](https://github.com/variar/klogg/commit/05241283): Create dump dir if not exist (Anton Filimonov)
 - [63474a05](https://github.com/variar/klogg/commit/63474a05): Replace null chars with spaces for clipboard (#227) (Anton Filimonov)
 - [c64da293](https://github.com/variar/klogg/commit/c64da293): Fix single line copy to clipboard (Anton Filimonov)
 - [a7fa2ada](https://github.com/variar/klogg/commit/a7fa2ada): Add retry to get data from clipboard (Anton Filimonov)
 - [4934d720](https://github.com/variar/klogg/commit/4934d720): Allow some time to upload dumps (Anton Filimonov)
 - [d58d5255](https://github.com/variar/klogg/commit/d58d5255): Try to recover from bad_alloc (Anton Filimonov)
 - [82cb0104](https://github.com/variar/klogg/commit/82cb0104): Enforce limit on line length (Anton Filimonov)
 - [b8865b6c](https://github.com/variar/klogg/commit/b8865b6c): Strict check for raw buffer length (#268) (Anton Filimonov)
 - [be27b07c](https://github.com/variar/klogg/commit/be27b07c): Check for bytes read from file (Anton Filimonov)
 - [4ff11665](https://github.com/variar/klogg/commit/4ff11665): Check for not full read from file (Anton Filimonov)
 - [947ebb0a](https://github.com/variar/klogg/commit/947ebb0a): Check for too long lines (Anton Filimonov)
 - [2d1d5c47](https://github.com/variar/klogg/commit/2d1d5c47): Fix race when file changes during being indexed (Anton Filimonov)
 - [88f06e7a](https://github.com/variar/klogg/commit/88f06e7a): Try fix race during encoding change (Anton Filimonov)
 - [a6b0481b](https://github.com/variar/klogg/commit/a6b0481b): Use QPlainTextEdit for crash reports (#245) (Anton Filimonov)
## Documentation:
 - [d5b372d3](https://github.com/variar/klogg/commit/d5b372d3): [skip ci] Mention options to disable Hyperscan (Anton Filimonov)
 - [d7da0341](https://github.com/variar/klogg/commit/d7da0341): [skip ci] Add link to repositories in linux install section (Anton Filimonov)
 - [76882034](https://github.com/variar/klogg/commit/76882034): [skip ci] Add current milestone badges (Anton Filimonov)
 - [230f1adf](https://github.com/variar/klogg/commit/230f1adf): Add badge from repology (Anton Filimonov)
 - [554d7215](https://github.com/variar/klogg/commit/554d7215): add more badges (Anton Filimonov)
 - [49a0f1d3](https://github.com/variar/klogg/commit/49a0f1d3): Add hyperscan to Notice file (Anton Filimonov)
 - [8c0a49c0](https://github.com/variar/klogg/commit/8c0a49c0): [skip ci] Update build instructions (Anton Filimonov)
## Performance:
 - [7480b18e](https://github.com/variar/klogg/commit/7480b18e): Move conversion to ucs to worker threads (Anton Filimonov)
 - [3b8a581e](https://github.com/variar/klogg/commit/3b8a581e): Reduce allocation on indexing (Anton Filimonov)
## Code refactoring:
 - [e921e726](https://github.com/variar/klogg/commit/e921e726): Use structure for raw lines (Anton Filimonov)
 - [e573bdc0](https://github.com/variar/klogg/commit/e573bdc0): Simplify valid regex check (Anton Filimonov)
 - [3b8454ec](https://github.com/variar/klogg/commit/3b8454ec): User smart pointers for Hyperscan RAII (Anton Filimonov)
 - [cb2838cb](https://github.com/variar/klogg/commit/cb2838cb): Allow to select regexp engine in runtime and compile time (#280) (Anton Filimonov)
 - [28161da2](https://github.com/variar/klogg/commit/28161da2): Try simplify indexing operations enPqueing (Anton Filimonov)
 - [dd87888b](https://github.com/variar/klogg/commit/dd87888b): Remove some includes (Anton Filimonov)
 - [bd32d8e9](https://github.com/variar/klogg/commit/bd32d8e9): Simplify logging macros (Anton Filimonov)
## Build system:
 - [088b9598](https://github.com/variar/klogg/commit/088b9598): Fix build without hyperscan (Anton Filimonov)
 - [678481b7](https://github.com/variar/klogg/commit/678481b7): Make cmake better (Anton Filimonov)
 - [12a93e22](https://github.com/variar/klogg/commit/12a93e22): Fix some install paths (Anton Filimonov)
 - [7440d6ad](https://github.com/variar/klogg/commit/7440d6ad): Remove some additional hyperscan targets (Anton Filimonov)
 - [32238c8d](https://github.com/variar/klogg/commit/32238c8d): Update mac target to 10.13 (Anton Filimonov)
 - [282eaf9c](https://github.com/variar/klogg/commit/282eaf9c): Try fix build (Anton Filimonov)
 - [4df167ae](https://github.com/variar/klogg/commit/4df167ae): Try use fat runtime for hyperscan (Anton Filimonov)
 - [324a3c73](https://github.com/variar/klogg/commit/324a3c73): Remove unneeded installed libs (Anton Filimonov)
 - [4bb9f388](https://github.com/variar/klogg/commit/4bb9f388): Switch to oneAPI TBB version (Anton Filimonov)
 - [25d0cb45](https://github.com/variar/klogg/commit/25d0cb45): Do not install abseil files (Anton Filimonov)
 - [f4a24b8e](https://github.com/variar/klogg/commit/f4a24b8e): Try fix build (Anton Filimonov)
 - [8e6077ea](https://github.com/variar/klogg/commit/8e6077ea): [skip ci] add ebuild for Gentoo (Anton Filimonov)
 - [22818236](https://github.com/variar/klogg/commit/22818236): Do not install efsw files (Anton Filimonov)
## Continuous integration workflow:
 - [bd87f20c](https://github.com/variar/klogg/commit/bd87f20c): Try fix win ci (Anton Filimonov)
 - [a03bfd26](https://github.com/variar/klogg/commit/a03bfd26): Switch to notarize action with longer timeout (Anton Filimonov)
 - [ca106b7b](https://github.com/variar/klogg/commit/ca106b7b): Restructure workflow (Anton Filimonov)
 - [e9d3c1d8](https://github.com/variar/klogg/commit/e9d3c1d8): Add hyperscan deps to workflow (Anton Filimonov)
 - [565a44f3](https://github.com/variar/klogg/commit/565a44f3): [skip ci] fix codeql build (Anton Filimonov)
 - [9aa74db7](https://github.com/variar/klogg/commit/9aa74db7): Build releases for more generic cpu (#290) (Anton Filimonov)
 - [72afe6a7](https://github.com/variar/klogg/commit/72afe6a7): [skip ci] Fix codeql build (Anton Filimonov)
 - [0525c6e7](https://github.com/variar/klogg/commit/0525c6e7): Revert "Move build number to patch version position after bintray incident" (Anton Filimonov)
 - [801d4471](https://github.com/variar/klogg/commit/801d4471): Move build number to patch version position after bintray incident (Anton Filimonov)
 - [dbbb4c88](https://github.com/variar/klogg/commit/dbbb4c88): Simplify codeql build (Anton Filimonov)
## Other commits:
 - [86666e73](https://github.com/variar/klogg/commit/86666e73): update site (Anton Filimonov)
 - [336529f4](https://github.com/variar/klogg/commit/336529f4): [skip ci] News about Hyperscan (Anton Filimonov)
 - [d006bca4](https://github.com/variar/klogg/commit/d006bca4): Update qdarkstyle to 3.0.2 (Anton Filimonov)
 - [9f1f8762](https://github.com/variar/klogg/commit/9f1f8762): Collect current vm use in dumps (Anton Filimonov)
# 2021-03:
## New features:
 - [1c8ad2b4](https://github.com/variar/klogg/commit/1c8ad2b4): Add context menu to save current search as filter (#253) (Marcin Twardak)
## Bug fixes:
 - [7ad885fd](https://github.com/variar/klogg/commit/7ad885fd): Some fixes for predefined filters (Anton Filimonov)
# 2021-02:
## New features:
 - [1a13b4be](https://github.com/variar/klogg/commit/1a13b4be): Add import/export feature to predefined filters (#248) (Marcin Twardak)
  - [e1af31ef](https://github.com/variar/klogg/commit/e1af31ef): Do not codesign on pull request checks (Anton Filimonov)
## Bug fixes:
 - [6b5a6e69](https://github.com/variar/klogg/commit/6b5a6e69): Sync data before reading and check window ptr (#255) (Anton Filimonov)
 - [b4c8548f](https://github.com/variar/klogg/commit/b4c8548f): Add safety check for qChecksum (#228) (Anton Filimonov)
## Continuous integration workflow:
 - [5bd5a7ed](https://github.com/variar/klogg/commit/5bd5a7ed): Update codesign action (Anton Filimonov)
 - [18a66e9e](https://github.com/variar/klogg/commit/18a66e9e): Remove more codsign from PR validation builds (Anton Filimonov)

 - [0974b578](https://github.com/variar/klogg/commit/0974b578): Make predefined filters dialog more similar to highlighters (Anton Filimonov)
# 2021-01:
## New features:
 - [be9bb39b](https://github.com/variar/klogg/commit/be9bb39b): Refactor predefined filters (#191) (Anton Filimonov)
 - [869a09a5](https://github.com/variar/klogg/commit/869a09a5): Add drop-down menu with predefined filters (#241) (Marcin Twardak)
## Build:
 - [d6a78a41](https://github.com/variar/klogg/commit/d6a78a41): Add std::hash<QString> for older Qt versions (Anton Filimonov)
## Documentation:
 - [2b27b1f9](https://github.com/variar/klogg/commit/2b27b1f9): [skip ci] Add a screenshot to readme (Anton Filimonov)
 - [83a94380](https://github.com/variar/klogg/commit/83a94380): [skip ci] Add some screenshots (Anton Filimonov)
 - [4ef7f145](https://github.com/variar/klogg/commit/4ef7f145): Update DOCUMENTATION.md (lilventi)
## Continuous integration workflow:
 - [04333561](https://github.com/variar/klogg/commit/04333561): Another codesign fix (Anton Filimonov)
 - [6f880565](https://github.com/variar/klogg/commit/6f880565): Fix codesign (Anton Filimonov)
 - [00f4d90a](https://github.com/variar/klogg/commit/00f4d90a): Fix codeql workflow (Anton Filimonov)

# 2020-12:
## Other commits:
 - [e6a2c422](https://github.com/variar/klogg/commit/e6a2c422): Add build arch to crash report (Anton Filimonov)
