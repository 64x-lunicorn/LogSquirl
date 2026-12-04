# LogSquirl

A desktop log file explorer: it opens very large log files, indexes them, and lets a
user search, filter, colorize and structure them interactively. This glossary fixes
the language used across the codebase and in design discussions.

Spelling follows the product documentation and the existing code: **color**, not colour.

## Language

### The log file

**Log File**:
The file being explored. May be plain, compressed, remote, or produced by a converter
plugin — once opened, all of these behave identically.
_Avoid_: document, source, input

**Log Line**:
One line of a Log File, addressed by its number in the file. Its text — what is displayed,
what a Search matches and what the grep CLI prints — is the line decoded, without its line
feed, a carriage return that ends it or a byte order mark that starts it.
A Log Line of a gibibyte or more (`MaxLogLineLength`) is never read: wherever Log Lines are
read — a block for the view or a Search, a sparse read for the Filtered View — it costs
nothing but its line feed and reads as the too-long warning, so reading N Log Lines costs at
most N times that bound plus a constant, and a Search's block is bounded by its bytes as
well as by its Log Lines, however long the Log File's lines are (#825).
_Avoid_: record, entry, row (row belongs to the Table View)

**Log Line Reader**:
What every read of Log Lines goes through -- the views', the Search's, the plugins' and the
grep CLI's -- built from a snapshot of the Log File, its Index and its decoder. It applies the
rules of a Log Line's text once: the too-long Log Line, the carriage return and byte order
mark trimmed, UTF-8 passed through. It reads on the thread of whoever made it.
_Avoid_: line reader, file reader

**Index**:
The mapping from line numbers to byte offsets that makes a Log File navigable without
reading it end to end. Built once per file and cached across sessions.
_Avoid_: offset table, line map

**Index Cache**:
The Indexes of earlier sessions, kept on disk so a Log File opened again need not be
indexed again. It hands out an Index only while that Index still fits its Log File, and
it decides for itself what it keeps and what it lets go.
_Avoid_: index store, cache file

**Open Log File**:
A Log File from the moment it is opened until it is closed, together with what follows it
as it changes on disk: its Index, its Searches and their auto-refresh, its Marks, and its
Log Format. It decides what growing, truncation and reloading mean — a Search continues over
lines that were added and starts again when the Log File was truncated or reloaded, Marks do
not survive a truncation or a reload, and Format Recognition is taken again after either. The
Marks saved with the Session are handed to it when the Log File is opened and applied once,
after the first load; saving them stays with the user interface. A Search requested before
the Log File has first loaded waits for that load and then runs over the whole Log File, a
kept one as well as the current one.
It hears of changes on disk through the File Watch Port handed to it when it is built.
It is the way in to its Log File: it takes every Policy, adds, toggles and clears the Marks,
owns the Search Limits and tells the View Set when they change, and answers what is known of
the Log File — its Log Lines, its size, when it was last written; nothing reaches past it
but to read Log Lines.
The desktop application and the command line tool follow a Log File the same way because
both use it.
_Avoid_: document, loaded file, file session

**Load Rule**:
What a load, a change on disk and a reload mean for an Open Log File, decided in one place and without reading the Log File: whether the load that finishes brings only lines that were added, whether the Marks are cleared and the Log Format is recognized again, whether the Marks saved with the Session are applied, how the Search Limits settle on the Log File's new end and whether a continuing Search has Log Lines to run over, and, once the Log File is to be watched no longer, whether it is checked again or watching has stopped. Whether a Search continues or starts again after a truncation it asks the Search's auto-refresh, which keeps deciding that; whether a Search waits for the first load, and runs once it has, the Search Set decides. The Open Log File carries out what it decides.
_Avoid_: follow rule (follow is the view following the end of the Log File), change tracker

**File Watch Port**:
Everything an Open Log File needs from file watching: to have its Log File watched from its
first load until it is closed, and to hear that a watched file changed on disk. It does not
say what changed — the log data checks the file for growth, truncation or replacement. The
efsw watcher, which follows the Watch Policy, is the adapter the application hands over; the
tests hand over a fake that reports a change when they say so. Nothing in the engine looks a
watcher up by itself.
_Avoid_: file watcher singleton, watch service

**Encoding**:
The character encoding a Log File is interpreted with, either detected or chosen by the user.
The Open Log File settles it after every load and whenever one is chosen: the one chosen, else
the one detected, else the locale's. An Encoding the settings force is chosen from the start.
The one detected is UTF-8 for plain ASCII or an empty Log File, and provisional while every byte
indexed is ASCII: the first bytes beyond ASCII detect it again from their Log Line, once (#657).
The engine names one by a `TextEncoding`, an interned, immutable value found by name or IANA MIB enum;
null means none chosen or unknown. It wraps Qt 6's `QStringConverter`; the engine has no
`QTextCodec` and links no Qt5Compat.

### Displaying

**Presentation**:
The way the upper pane shows the Log Lines of a Log File: either the Text View or the
Table View. A Presentation owns its own selection.
_Avoid_: view mode, renderer, display

**Text View**:
The Presentation that paints Log Lines as Visual Lines of plain text. The Filtered View is
drawn the same way.
_Avoid_: plain view, painted view, main view

**Viewport**:
The visible area of a text view of a Log File — the main view or the Filtered View — with
its margins: the bullet zone, the optional line numbers and the text. One layout decides
where every Log Line is drawn in it and what sits under any point of it, before anything
has been painted.
_Avoid_: screen, canvas, page

**View Set**:
Every view of one Log File: its Presentations and its Filtered Views, those of kept
Searches included. Whatever all of them must show alike — the Policies, the font, the Color
Labels, the Search Limits — is handed to the View Set, which hands it to every view, and a
view added later starts with all of it. It owns whether the Log File is followed: a view
that leaves or engages follow asks the View Set, which hands the outcome to every view, and
the window's follow action shows what it holds. Which Search is current reaches every
Presentation, the Overview and that Search's Filtered View through it too, as the Kept
Searches make one current, and so does the pattern of the current Search; a kept Search's
Filtered View keeps coloring the pattern it ran with.
_Avoid_: views, panes, tabs

**Visual Line**:
One line of text as drawn in the Viewport. Without text wrapping a Visual Line shows a
whole Log Line; with text wrapping a long Log Line is drawn as several Visual Lines.
_Avoid_: row (row belongs to the Table View), wrapped row, fragment, screen line

**Scroll Position**:
Where a text view stands in its Log File: the Log Line at the top of the Viewport together
with which of its Visual Lines is shown first. Scrolling moves it; nothing else does.
_Avoid_: first line, top line, anchor

### Searching and filtering

**Search**:
A pattern applied to a whole Log File, producing the set of lines shown in the Filtered View.
_Avoid_: query, grep

**Field Term**:
A sub-pattern of a Search's logical combination restricted to one field of the tab's Log
Format, written as the field's name, a colon and the quoted pattern (`Protocol:"DNS"`). It
is read like any other sub-pattern and applied to that field's text only; a Log Line the Log
Format does not parse has no fields and matches no Field Term. In a tab whose Log Format
lacks the field, or has no Log Format, a Field Term is a pattern error.
_Avoid_: column filter, field filter, qualified search

**Background Run**:
The one way a Search or an index job runs off the UI thread: one run at a time on a
thread of its own. Starting a run supersedes the one in flight; each run gets a copy of
the Policy taken as it starts, keeps the Log File's reader attached for as long as it
lasts, and is reported finished exactly once — returned, superseded or failed. Shutting
it down stops the run in flight, waits up to a shutdown timeout (10 s) for it, and reports
nothing more; a run still going after that is left to itself, with its thread, its reader
attached and shared handles to what it reads and writes, so that closing never hangs and
the run never touches what its owner freed. The job it runs is plain code;
which run supersedes which is still up to whoever starts them (the Search Session for a
Search; for index jobs the job rule, which starts the next one only once the one before
is reported finished).
_Avoid_: background task, async job

**Search Session**:
The owner of everything whose correctness depends on the ordering of a Search: the current
pattern, the run in flight, its results, its progress and its cached results. A new request
supersedes the one in flight rather than waiting for it. Told that the Log Lines changed from
one on — indexed again, cut short, or read in another Encoding or Decoding Policy — it drops
the cached results and the continuation point they no longer describe, so the same Search
repeated finds the Matches of the new reading; every Search of the Log File is told, kept or
current.
_Avoid_: search manager, search controller, search engine

**Search Set**:
Every Search of an Open Log File, the current one and the kept ones, each waiting for the
first load, held by the Session, or running. A Search requested before the Log File has
first loaded waits for that load and then runs over the whole Log File, each with the
pattern it was requested with; a load that does not succeed drops what waits. A restored
Session holds the waiting Searches beyond the first load until it releases them; what the
user asks for after that is never held. It makes every Search the Kept Searches hold, and
the Search Policy reaches each one through it; each is requested with its pattern prepared
for the Log Format's fields. A Search that only previews what a pattern finds, such as Add
as Predefined Filter's, is none of these: made outside it and not followed, it is
requested with its pattern prepared the same way. Each Search keeps its own auto-refresh in
it — followed, suspended, or truncated under — while the wish for auto-refresh, the Search
Line's one button, is the Log File's; switching to another Search leaves each as it was,
and a reload follows none of them until it is requested again.
_Avoid_: search list, pending searches

**Kept Searches**:
The owner of every Search of one Log File, each shown in a Filtered View of its own: the
current Search, which runs, follows the Log File and takes the Marks, and those whose results
the user kept to start another. A Search is added, made current and dropped there alone.
Making one current tells the Open Log File and hands it to the View Set, so no view is left
showing the Marks and Matches of another; only the current Search's progress is reported —
the Open Log File reports it, and the Kept Searches pass it on. A Search dropped goes with its
Filtered View, and a Log File always keeps one.
_Avoid_: search tabs, filtered views data

**Filtered View**:
The lower pane, showing only the Log Lines a Search selected. Its selection, Marks and
Search Limits are Log Lines like the main view's; only its Scroll Position counts places
among the Log Lines it shows.
_Avoid_: results pane, filter window

**Search Line**:
The line above the Filtered View where a Search is typed: its pattern, the buttons that say how the pattern is read (case, regular expression, inverse, logical combination, auto-refresh), and what it says about the Search that runs — progress, the Matches found, an error in the pattern, a truncated Log File. Adding a word to the Search, excluding one or combining Predefined Filters edits its pattern. The search history offered while typing is not part of it.
_Avoid_: search bar, search box

**Regex Lab**:
The window that shows what a pattern matches in sample Log Lines, with the Search's engine and options: which lines match, where, and the capture groups of a line. Its samples are the selected Log Lines of a tab, the Log Lines around the current line of the view last in focus, or pasted text. It never changes a Search, a Highlighter or a filter by itself; opened with Test... from the Highlighter or Predefined Filter editor, it reads the pattern as that one does, marks what a Highlighter colors — the whole Log Line or the matched text — and writes the pattern back only on Apply. Opened from the Search Line, it takes the pattern with all its options as the Search Line requests the Search, shows for a logical combination which sub-patterns match each Log Line, and on Apply writes both back; an auto-refreshed Search then runs. Opened by a plugin, it reads the pattern as a regular expression that may match case, and on Apply hands the pattern back to the plugin.
_Avoid_: regex tester, pattern playground

**QuickFind**:
Interactive incremental search within the currently displayed lines. Distinct from Search:
it navigates, it does not filter. The window's QuickFind bar searches the Filtered View when
that has or had the focus, else the Presentation shown — the Text View or the Table View,
which shows a match as its Row, selected; the Presentation not shown is never searched.
_Avoid_: find, incremental search

**Predefined Filter**:
A saved, named search pattern the user can apply without retyping it. The user's own, a
Team group's, or one an enabled plugin ships (see Plugin group).
_Avoid_: saved search, bookmark

**Filter Group**:
A named group of Predefined Filters, the counterpart of a Highlighter Set. The non-deletable
Default Filter Group always exists and carries the same id for every user. A Filter Group, like
a Highlighter Set, is handed to someone else as a file of its own: the Group Exchange proposes
its file name from the group's name and writes exactly that one group. Import reads every
group of a file as a group of its own. A group of the same id is a conflict, and so is one of
only the same name; the user answers Replace (the existing group keeps its position and id),
Keep both (the imported group gets a fresh id and the first free name `<name> (n)`) or Skip,
once or for all remaining conflicts of the import. An imported group with the Default Filter
Group's id never replaces the recipient's Default group: it arrives as a new group.
_Avoid_: filter set, filter list, folder

**Team Folder**:
A Git repository a team shares its Filter Groups, Highlighter Sets and Naming Groups through. LogSquirl clones
it into its own data folder with the installed `git` and keeps it current: at startup, every
five minutes and on "Sync now", never blocking the user interface. It is the only part of the
application that runs Git, and Git's own authentication applies unchanged. Turning it off, or
pointing it at another repository, leaves the user's own groups alone. "Sync now" in the Options
Dialog syncs the repository its fields show: when the check box, Repository URL or Subfolder
differ from the applied ones, it applies these three Team Folder settings first, and only these.
That is real: Cancel afterwards does not undo them, while the other tabs' changes still wait for
OK or Apply.
_Avoid_: shared folder, team repository, sync folder

**Team group**:
A Filter Group, Highlighter Set or Naming Group that lives in the Team Folder, one file each.
Team groups show in their own section of the dialogs, sorted alphabetically, and are never
written into the user's own settings. Changing a Team group and pressing OK or Apply publishes that one file
to the team; when someone else changed the same group meanwhile the user chooses keep mine,
take theirs or save mine as a copy. Nothing is locked (ADR-0008). A personal group is shared
as a Team copy, a Team group is copied back into the personal groups, each with a fresh id.
_Avoid_: shared group, remote group

**Plugin group**:
A Filter Group or Highlighter Set an enabled plugin ships: a file as the dialogs export it,
named in the plugin's manifest. Read for every enabled plugin, loaded or not, after the
plugins are discovered and whenever one is enabled or disabled. Listed after the user's own
groups with its Source, the plugin's name, so that one of the same name as the user's is told
apart; applied like the user's own, read-only, copied into the personal groups with a fresh
id, and never written into the user's settings. Whether a plugin's Highlighter Set is active
is the user's and kept; disabling the plugin removes its groups and switches its sets off
(ADR 0029).
_Avoid_: shipped filter, bundled set

**Group List**:
The one list the Predefined Filters, Highlighters and Value Names dialogs show their groups
in: the user's own, the Team groups and, for Filter Groups and Highlighter Sets, the Plugin
groups as sections, a Button Bar below it: New, with an arrow for New Team ... while the Team
groups can be changed, Delete, Move Up, Move Down and, at the right end, More, whose menu holds
Share with team, Copy to my groups, Export... and Import.... The bar buttons' tooltips name the
kind ("New Filter Group"). A right-click on a group offers the same, off the groups only New and
Import.... It needs no more width than its widest group name or the bar. The dialog holds the groups and
hands the list their names; the list says what the user asked for and changes no group itself.
_Avoid_: set list, group panel

**Entry List**:
The list of a group's entries in a group dialog: the filters of a Filter Group, the
Highlighters of a Highlighter Set, the Naming Rules of a Naming Group. It stands in the middle
column, under the group's name, with a Button Bar of its own (Add, Remove, Move Up, Move Down).
_Avoid_: item list, rule list

**Entry Editor**:
The panel of a group dialog that edits the one entry selected in the Entry List, in a frame of
its own on the right, beside the Entry List; with no entry selected it is empty and disabled. Its
form follows one style (ADR 0030): labels end with a colon, a pattern field has its label above
it and *Test...* beside it, options and their values sit in two equal columns.
_Avoid_: property pane, details form

**Group Chooser**:
Where a dialog that adds one thing from the Log Line to a group, Add as Predefined Filter...
and Name This Value, lets the user choose that group; Add as Predefined Filter's Also highlight
it chooses the Highlighter Set of its Highlighter with one too (#986): one choice listing the user's own groups
and, when the Team Folder is on, the Team groups under the Group List's section headings, then
New ... and New Team .... A new group gets a name field below the choice, filled with the first
free name, and is made only on OK. A Team group chosen, a line says OK shares it with the team,
and OK publishes it as the dialogs do. Plugin groups are not offered. The group chosen last is
proposed the next time, the dialog's default group (the Default Filter Group; for a Naming Group
and a Highlighter Set the first of the user's own) when it is gone. Name This Value chooses the group that has a Name
Table of the name it proposes before the one chosen last, and keeps the group of the rule when
the value is one a rule captures already (Rename, Name ... in ...).
_Avoid_: group picker, group combo

**Search Limits**:
An optional line range a Search is restricted to. Lines outside it are shown but visually
subdued. Half-open everywhere: from the first Log Line searched up to, not including, its
end — the Log Line after the last one searched. No Presentation converts the end.
They can be given as a time range, or as N minutes around the current Log Line: the times
are converted to Log Lines once, where the Limits are decided (the start is the first Log
Line with a Timestamp at or after the start time, the end the first at or after the end
time), and from then on they are ordinary line Limits. They do not follow the Log File as it
grows or is reloaded: narrowed Limits stay as set, cut back to its end when it shrinks, and
become the whole Log File only when nothing of them is left; Limits that are the whole Log
File follow its end. Times are not converted a second time. They belong to the Open Log
File, which tells the View Set whenever they change.
_Avoid_: search range, scope

**Match**:
A Log Line selected by the current Search.

**Mark**:
A Log Line flagged by the user, or by a plugin on the user's behalf. Independent of Match: a
line can be either, both, or neither. Each tab keeps its own; a plugin sets and removes them
in every tab showing the Log File, and its Marks are the user's to remove like any other.
_Avoid_: bookmark, flag, pin

**Context Line**:
A Log Line shown in the Filtered View only because it neighbours a Match or a Mark, not
because it matched itself.

**Displayed Lines**:
The Log Lines the Filtered View shows, in order: the Matches, the Marks, and — while they
are shown — the Context Lines around them. The Search Session owns the Matches; the Displayed
Lines own the Marks and the Context Lines and combine all three, so the Filtered View asks
them which Log Line sits at which position.
_Avoid_: filtered lines, results, visible lines

### Color

**Highlighter**:
One user-configured rule: a pattern plus the foreground and background color to paint what
it selects. A Highlighter colors either just the text it matched, or the entire Log Line.
_Avoid_: rule, colorizer, style

**Highlighter Set**:
A named group of Highlighters. Exactly one set is active at a time, so switching sets
re-colors the whole view at once. The user's own, a Team group, or one an enabled plugin
ships (a Plugin group); when the active one goes with its plugin, the Log Lines show as with
no set chosen.
_Avoid_: theme, profile, palette

**Color Label**:
A color the user assigns to a specific word on the fly, without editing a Highlighter Set.
Shorter-lived and more ad hoc than a Highlighter. There are nine of them, and their colors
follow the Theme: a Color Label whose colors are a built-in Theme's takes the colors of the
Theme applied, one the user colored keeps them (ADR-0006).
_Avoid_: quick highlighter, tag

**Decoration**:
The finished visual result for a piece of displayed text: an ordered, non-overlapping
sequence of colored spans that covers the whole text, where text no source colors carries
the line's own colors. What every source of color — ANSI colors, Highlighter Set, Search,
QuickFind, Color Label, selection, Line Verdict — is resolved *into*. Both Presentations draw a
Decoration as it is; neither decides a color for itself.
_Avoid_: styling, formatting, markup

**Line Verdict**:
The facts about a whole Log Line that affect how any part of it looks: whether a
whole-line Highlighter applies, whether the line is a Match, Mark or Context Line, whether
it falls outside the Search Limits, and whether it is selected as a whole. A line selected
as a whole shows the selection colors with only its QuickFind matches on top, in either
Presentation. Decided once per line.
_Avoid_: line state, line flags

**Line Decorator**:
The single owner of the precedence rule that turns a Line Verdict plus a piece of text
into a Decoration. It decides which color wins where; it does not draw. From low to high:
ANSI colors, whole-line Highlighter, main Search, Color Labels, QuickFind, selection. A line
a whole-line Highlighter matches, one outside the Search Limits and one selected as a whole
show no ANSI colors.
_Avoid_: renderer, painter, highlighter (a Highlighter is a user's rule, not this)

**ANSI colors**:
The foreground and background colors a Log Line's ANSI color sequences ask for, painted by
the Text View (main and Filtered View) when the setting *ANSI color sequences* is *Show
colors*. The lowest source of a Decoration. The sequences themselves are hidden as under
*Hide*, so the text every Search, QuickFind, selection and copy works on is the same under
both; each Log Line starts in its own colors. The 16 basic colors are the Theme's.
_Avoid_: terminal colors, escape codes (those are the sequences, not their colors)

### Value Names

**Value Names**:
The feature that shows values captured in a Log Line as a name from a Name Table, in the Text
View and the Filtered View. Display only: the Log File is never changed, and every Search,
filter, QuickFind and Highlighter works on the raw text.
_Avoid_: replace, rewrite, lookup (taken by the timestamp lookup of the Time Navigation)

**Naming Rule**:
A regex plus, per capture group, the Name Table it uses, plus a display template with the
placeholders `{name}` and `{value}`. Only its capture groups are looked up, a rule without
any looks up its whole match. Every Naming Rule sees the raw text; on overlap the earlier
one wins, in the order of the groups in the Value Names submenu and of the rules in
their group. A rule has no check of its own: it applies while its Naming Group
is checked.

**Name Table**:
Rows of key regex → name. A key matches the whole captured value, never part of it; the first
row that matches wins, ignoring case unless the table is case-sensitive. The name may use the
key's capture groups as `{1}`, `{2}`, … A value no row matches stays as it is.

**Naming Group**:
A named group of Naming Rules and the Name Tables they use; the unit that is enabled, exported
and shared. It is checked as a whole, one check in the Value Names submenu of the
context menu and the Tools menu (#997). A rule only uses the Name Tables of its own group. The Group Exchange hands it on
as `<name>_valuenames.conf` with the same conflict answers as a Filter Group; the file names
its kind (`kind=valuenames`), and only a file that does is read as a Naming Group, while a
file with a kind entry is never read as a Filter Group or Highlighter Set. Its check stays
with the user.

**Named Value**:
One value of a Log Line that a Naming Rule captured and a Name Table named. The Text View and
the Filtered View show the rule's template in its place, underlined, and treat it as a whole:
a Search, a Highlighter or the selection over part of it covers all of it, a copy takes its
whole raw text, a double-click selects it. *Copy as Shown* copies the text shown instead. Each
tab shows Value Names or not, by its own switch (View → Show Value Names).
_Avoid_: replacement, substitution (the Log File is never changed)

### Appearance

**Theme**:
The look of the application around the Log Lines: Light, Dark, High Contrast, Smyck or Smyck
Light, or System, which becomes Light or Dark from the operating system's color scheme and
follows it while the application runs. Choosing a Theme takes effect at once, in every open
window. A Theme is exactly one set of Tokens, and it carries the colors of the Color Labels;
the application's palette and stylesheet are both derived from it. Beyond the Color Labels and
the Row colors of a Match, a Mark and a Mark that is a Match in the Table View (ADR-0013) and
the 16 basic ANSI colors, a Theme does not color Log Lines — Highlighters and Highlighter Sets are the user's alone.
It also carries the four match colors the Regex Lab marks the sub-patterns of a logical combination in,
and the series palette of charts: the ten colors a new chart series gets in turn (a series keeps its color).
_Avoid_: style, skin, palette (a palette is derived from a Theme)

**Token**:
One named value of a Theme — a color such as the border or hover color, or a size or icon
used by the stylesheet. Every Theme sets every Token; the colors of the Color Labels are not
Tokens, because they color Log Lines rather than the application around them and the user can
color them. The Table View's Row colors are Tokens (`MatchRow`, `MarkRow`, `MarkedMatchRow`):
no user colors them, and the Row's text reaches 4.5:1 on each. A user can override Dark Tokens by
name in the settings, and add a stylesheet of their own on top.
_Avoid_: variable, constant, design value

**Button Bar**:
The bar attached to the bottom of a list that holds the list's icon actions (new, delete, up,
down, more) as bar buttons: icon only, no frame, the action as tooltip and accessible name, in
groups parted by thin separators. The list's border continues around it, it is filled with the
Panel color and rounded only at the bottom, so list and bar read as one box. A bar button is one
of the four kinds of button, beside the push button, the default button and the split button;
every button is one of them (ADR 0030). `ButtonBar` builds every one alike. The Group List has
one (New, Delete, Move Up, Move Down, More), and so has the list of the selected group's entries
beside it (its filters, Highlighters or Naming Rules): Add, Remove, Move Up, Move Down, each named
for the entry ("Add Filter", "Remove Highlighter"). A bar button outside a Button Bar, such as Float
and Close beside the sidebar's tabs, carries the `barButton` property and looks the same.
_Avoid_: toolbar, button row, action strip

**Text role**:
One of the three sizes text in a dialog or panel comes in, set by the Theme: **secondary**
(hints, notes, versions, shortcuts, chart previews and tooltips; smaller than the application
font by one factor, in the `SecondaryText` color), **normal** (the application font, unchanged)
and **heading** (the heading of a dialog or the Welcome dashboard; larger by one factor,
semibold). A label takes its role from the Theme's stylesheet; painted text, such as a chart
tooltip or a Command Palette shortcut, takes the same font from the Theme. Every role is
relative to the application font, never in pixels, so all of them grow with a larger system
font; none follows the Log Font of the Text View and the Filtered View or its zoom. No dialog
or panel scales a font of its own. Group List section headings stay bold at normal size.
_Avoid_: font size, small text, caption

### Structure

**Log Format**:
A description of how a Log Line is composed of named fields, used to present the file as
columns. Built in, supplied by the user or supplied by an enabled plugin (its Source); which
one applies to a Log File is decided by Format Recognition. A Log Format is of one kind: **regex**, whose fields are the named
capture groups of its patterns, **JSON** (`"file-type": "json"`), for Log Files whose Log
Lines are JSON objects and whose fields are members addressed by path (`src/file`), or
**logfmt** (`"file-type": "logfmt"`, our own extension of the lnav schema), for Log Files
whose Log Lines are key/value pairs (`time=... level=info msg="started"`) and whose fields
are the declared keys, in any order; an undeclared key is ignored, a missing one is an empty
cell.
_Avoid_: schema, parser, layout

**Log Format Catalog**:
Every Log Format available to choose from, built in, supplied by enabled plugins and
supplied by the user. By name, a user's Log Format replaces a plugin's, and a plugin's a
built-in one. One Catalog serves the whole application.
_Avoid_: registry, library

**Source** (of a Log Format):
Where a Log Format in the Catalog came from: **Built-in**, shipped with LogSquirl; **User**,
a file in the user's Log Formats folder; or **Plugin**, a file an enabled plugin names in its
manifest, shown with the plugin's name. A Log File knows only its Log Format, not its Source.
_Avoid_: origin, provider, owner

**Format Recognition**:
The decision which Log Format, if any, applies to a Log File, taken from its first Log
Lines against the Log Format Catalog. Taken when a Log File has loaded, and again after it
is reloaded or truncated; while nothing was recognized from fewer than 50 Log Lines, taken
again after each load that brings more, until a Log Format is recognized or 50 Log Lines have
been seen. In between, the Log File keeps the Log Format it was recognized with, even when the
Catalog changes. The Log Format matching the most of those Log Lines
wins; among equals, the more specific one (a rival accepts the example lines it carries, it
accepts none of the rival's), then the one capturing more fields of the Log Lines, then the first by name
(ADR-0011). The kinds of Log Format are scored apart: a sample Log
Line that is a JSON object counts only for JSON Log Formats, every other one only for regex
Log Formats. A logfmt Log Format counts a Log Line that reads completely as key/value pairs
and holds its timestamp field as a key; it never wins over a regex or JSON Log Format that
would have been recognized.
_Avoid_: detection, sniffing

**Timestamp**:
The point in time a Log Line carries, read through its Log Format's timestamp field
(its timestamp format, and for epoch values its divisor). Continuation lines, such as a
stack trace, have none. A written offset (`+02:00`, `Z`) makes it the UTC instant it names;
one without a time zone is taken as written, and a year-less one gets its year from the Log
File's modification date (ADR-0010). Only what a Log Format declares or a common format covers can be
read; a Log File without a Log Format that has a timestamp field has no Timestamps.
_Avoid_: date, time (both name only a part of it)

**Time Navigation**:
Go to timestamp and the Search Limits given as a time range or as minutes around the current
Log Line, for one Log File. It finds the Log Line of a time through the Timestamps, and asks
and tells the user through a prompt; after every prompt it reads the Log File and its Log
Format anew, as either may have changed while the prompt was open. A reload, a load that did
not only append, a truncation and a new or forgotten Log Format cancel a lookup under way,
which then says nothing. What it finds is the Log Line shown, or the Search Limits of the
Open Log File.
_Avoid_: time search, time jump

**Table View**:
The Presentation of a Log File as one column per Log Format field, as an alternative to
the Text View.
_Avoid_: grid, structured view

**Row**:
One Log Line as shown in the Table View. A Row is always addressed through its Log Line,
never through its position in the table.
_Avoid_: record, entry

**Column Layout**:
Which columns of the Table View are shown, in which order and how wide, kept per Log
Format in the user's own settings and applied to every Log File that Log Format opens.
The elapsed-time column is a column like any other in it. A Column Layout changes
nothing about a Row: a hidden column's text is still part of the Log Line a Copy copies
and a Search matches.
_Avoid_: column settings, view layout, column config

**Sort Order**:
The column and direction the Table View orders its Rows by; none means Log Line order. A
Row keeps being its Log Line whatever the Sort Order, so Marks, Matches, the selection and
Go to Log Line point at the same Log Line sorted or not. Kept for the tab while it is open,
not per Log Format and not in the Session.
_Avoid_: sorting mode, sort state, ordering

**Matches Only**:
The Table View showing only the Rows whose Log Line is a Match of the current Search; Marks
and Context Lines appear only when they are Matches. The Table View's alone, per tab, for as
long as it is open, and off once the Search is cleared. Composes with the Sort Order.
_Avoid_: filtered table, table filter, match mode

**Chart Preset**:
A saved configuration of which Log Format fields to plot and how.

**Value Count**:
How often each value of one Log Format field, or of one capture group of the Search,
occurs: value, count and share, most frequent first. A snapshot taken on request, not
followed as the Log File grows.
_Avoid_: summary, statistics, histogram

### Plugins

**Plugin Catalog**:
Which plugins are installed: the metadata read from the `plugin.json` manifests found in
the plugin directories, one entry per plugin id. The catalog never loads a plugin library;
it is what the plugin dialog and the welcome dashboard list, and where the Plugin Host
looks a plugin up by id.
_Avoid_: plugin manager, plugin registry, plugin list

**Plugin Host**:
Loads and initialises the plugins the Plugin Catalog lists, shuts them down again, and
answers what a loaded plugin calls back: its data-source stream, its converter, the active
file, opening files, notifications, the Regex Lab, and the Log Lines of the tab in front:
going to one and reading the selected ones. It also lets a plugin read the Log Lines of
any open Log File by its path, on any thread, and tells it when they are appended or
replaced (ADR 0024): the UI adds every tab's Log File to the host's open Log Files and
takes it away when the tab closes. A plugin sets and removes Marks of an open Log File by
its path from any thread, carried out on the UI thread in every tab showing it, and reads
them on the UI thread (ADR 0026). It names the Log Format of an open Log File and reads
the fields of its Log Lines as the Table View shows them, on any thread; another Log
Format, or none, counts as replaced Log Lines (ADR 0027). The host functions a plugin can
call only grow, appended to one table whose size tells a plugin which the running LogSquirl
offers (ADR 0017). What a plugin shows goes through the Plugin UI Port.
A data source plugin may refuse its stream as it starts, and is stopped once for every
stream it let run, before that stream ends and before the plugin is shut down (ADR 0023).
A plugin is loaded when the host has initialised it, and enabled when the configuration
says to load it. The first start enables every discovered plugin once and the
configuration keeps that choice; from then on only the enabled plugins are loaded, none
when the user disabled them all, and a plugin that appears in a plugin directory later is
listed but not loaded until the user enables it.
_Avoid_: plugin manager, plugin loader (the loader only opens one library)

**Application Plugins**:
The one Plugin Catalog and the one Plugin Host of the application, shared by every window.
The plugins are discovered and loaded once, after the first window is on screen; a window
opened later neither rescans nor loads them again. What depends on a loaded plugin, such as
opening a Log File a converter plugin handles, waits until they have loaded.
_Avoid_: plugin registry, per-window plugins

**Plugin UI Port**:
Everything the plugin layer needs from the user interface to show what a plugin
contributes — status widgets, sidebar tabs, footer widgets, menu actions, context menu
items, the parent of its configuration dialog, a Regex Lab it opens, and the tab in front, where it goes to a
Log Line and reads the selected Log Lines for a plugin. The plugin layer calls it and knows no widgets; every main
window implements it. The Application Plugins hand each contribution on to every window: a
menu action shows in all of them, a widget, which exists once, in the most recently active
window, and it moves to another window when that one closes; a Regex Lab opens in the most
recently active window too, whose tab in front is the one a plugin goes to a Log Line of. A
context menu item stays with the Application Plugins: the Text View, the Table View and the
Filtered View of every tab ask for the items each time their context menu opens and end it
with them, and a chosen one is called from the event loop with the Log Lines selected as the
menu opened (ADR 0025). Every contribution belongs to
one plugin, and all of them are taken away again when that plugin is unloaded; the plugin
takes a widget away earlier by the widget, a menu action or a context menu item it registered
with an id by that id, from every window (ADR 0022).
_Avoid_: plugin UI bridge, widget signals, UI host

**Conversion**:
A converter plugin turning a file the user opened, by one of the extensions the plugin
claims, into the Transient Log File that is shown. It runs in the background with progress
and Cancel; the user sees the Log File it was converted from, never the conversion's output
path. A cancelled or failed Conversion opens no tab. A plugin converts one file at a time;
different plugins convert at the same time. Any plugin that exports the converter entry
points converts, whatever its kind. A file no converter's extensions match may be claimed
by its content instead: a converter that exports the check is asked, on a worker thread and
before the file is decompressed, whether it takes the file by its first bytes. Of several
converters, by extension or by content, the one with the smallest plugin id converts it
(ADR 0028).
_Avoid_: import, transcoding, pre-processing

### Updates

**Update Feed**:
`latest.json` on master: the latest stable and beta release, the build each was published
from, every release name and its notes. The release workflow proposes a change to it through
a pull request; the application downloads it to decide whether to announce a newer release.
_Avoid_: version file, update manifest, metadata

**Release Page**:
The GitHub page of one LogSquirl release, below
`https://github.com/64x-lunicorn/LogSquirl/releases/`. It is where a user downloads a
release, its attestations and its signed checksum file.
_Avoid_: download link, release URL

**Update Offer**:
The newer release the update check announces to the user, with the notes of the releases
they skip. A release is only offered when the Update Feed points at its Release Page.
_Avoid_: update notification, new version

**Install Source**:
How the running LogSquirl was installed, as far as the Update Offer cares: Homebrew cask, the
LogSquirl APT repository, the LogSquirl DNF repository, or unknown. It is decided at run time
from what is on the machine, never at build time, because a cask and a dragged DMG (or a
repository and a hand-installed package) are the same bytes. Only positive evidence counts;
for an unknown source, and for every AppImage and Windows build, the Update Offer links to
its Release Page, and for a known one it names the package manager's upgrade command.
_Avoid_: distribution channel

### The desktop

**File Type**:
One kind of file LogSquirl opens, as the user chooses it: one or more extensions under one
label (*Android Logcat traces*: `.adb`, `.adb0` to `.adb9`), with the MIME type, uniform type
identifier and ProgID each platform knows it by. The list is declared once, in
`cmake/FileTypes.cmake`, and every platform's packaging and the application read it.
_Avoid_: extension (a File Type may have several), format (that is a Log Format)

**File Association**:
Whether the system opens a File Type with LogSquirl: *Default* (it does), *Registered*
(LogSquirl is offered under *Open with*, another application opens it), *Not confirmed*
(on Windows, LogSquirl applied the user's choice, and another application opens it until
the user confirms it on the *Default apps* page) or *Not registered*. It is always what the
system says, never what LogSquirl asked for; the user chooses it on the File Associations
page, in the first-start question or in the Windows installer.
_Avoid_: file binding, default app setting

### Session and settings

**Settings Policy**:
The small set of settings one part of the application actually needs, taken as a snapshot
and handed to it when it is built — an Indexing Policy, a Search Policy, a Watch Policy, a
File Access Policy, a Recognition Policy, a Decoding Policy, a Decoration Policy, a
Presentation Policy, a QuickFind Policy. A part that holds a Policy cannot reach for a
setting it did not declare.

How that is held differs by half. An engine library that consumes a Policy links the
Policy types and not the settings store, so reaching for an undeclared setting there is a
link error. The widget layer cannot be held that way — the Options Dialog, the Theme
wiring, the Shortcuts and the Highlighter Set collection all live in it and all
legitimately need the store — so its half is held by a build-time check that `ctest` runs:
only an allowlisted file, each entry carrying its reason, may name the settings store, and
the check names every other one that does. The allowlist is meant to shrink as the
remaining Axes get Policies, but not to zero. Besides the writers (the Options Dialog among
them) and window chrome with one consumer each, some Axes deliberately keep a direct read:
the Shortcuts, a keyed table of actions with a codec of its own rather than a flat snapshot,
registered by each widget that owns them; logging, which configures the process's logger
outside the lifetime of any Log File; follow-file-on-load, which the main window alone reads
once as a file is opened; the font, assembled in one place by the Crawler Widget and handed
to its own views; and SSL peer verification, one value read by the downloader alone, which
fetches a new release; the version checker does not read it.
_Avoid_: config object, options, preferences

**Decoration Policy**:
The Settings Policy that coloring Log Lines needs: whether what the main Search matched is
colored at all, whether each distinct match gets a shade of its own, and the backgrounds a
main-search and a QuickFind match are painted in. Held by the one module that builds a
Decoration's sources, so that neither Presentation reads those settings for itself and that
module can be exercised without a settings store. The Highlighter Set, the Color Labels and
the QuickFind pattern are not part of it: they are the user's current coloring, not settings
this Policy carries.
_Avoid_: highlight settings, color config, theme (a Theme does not color Log Lines)

**Presentation Policy**:
The Settings Policy a Presentation needs to show and scroll a Log File: whether text is
wrapped, whether fast scrolling is on and by what multiplier, whether scrolling may engage
follow, whether a recognized Log Format opens as a Table View, whether line numbers are
drawn in the Text View and, separately, in the Filtered View, and whether the overview is
shown. The View menu's toggles for the last three write the setting and take the same
re-derive the Options Dialog does, so a toggle reaches every open Log File, not only the
active tab. What a Log Line is colored in is not part of it — that is the Decoration
Policy.
_Avoid_: view settings, display config, scroll options

**QuickFind Policy**:
The Settings Policy searching interactively needs: how a QuickFind pattern and a pattern
typed into the Search line are read, whether case is ignored, whether QuickFind is
incremental, and whether changing the pattern runs the Search. It also carries the state a
Search's button row starts in: whether case is ignored, whether the Search auto-refreshes,
and whether the pattern is read as a logical combination. Those are starting state, not live
state — they seed the buttons when a Log File is opened, and a Policy arriving later does not
set a button the user has since changed by hand. It carries how typed text is read, not how
a Search runs — that is the Search Policy. The QuickFind bar belongs to a window, not to a
Log File, so the window takes this Policy from its session: the same one whichever tab or
Filtered View is in front, and taken again whenever a setting changes.
_Avoid_: find settings, search options

**Axis**:
One Settings Policy, seen as the unit a change travels in. A changed setting is re-derived
into Policies and handed down one axis at a time, so changing a Highlighter Set does not
restart file watching, and changing the poll interval does not disturb a Search. Every change
travels through the Session: a writer only says that the settings, or the Highlighter Sets,
changed; the Session re-derives the Policies and hands each changed Axis to the file watcher,
every window and every open Log File, and tells every open Log File to read what has no
Policy — the font, the shortcuts — again. Bringing a tab to the front applies nothing.
_Avoid_: category, group, domain

**Session**:
The set of Log Files currently open, their tabs, and the position and view state restored
for each on the next start. The position is part of the view state: the Log Line of the text
view's Scroll Position, where the Log File stands again once its first load is done. So
are the tab's Searches: every one its Kept Searches hold, in their order, with its pattern and
how the Search Line read it, and which one is current. A restore rebuilds them, each in its
Filtered View, and runs every one with a pattern again once no first load the restore queued
is waiting or loading any longer: the tab in front's first, then each other tab's once the
tab before has finished its own, in the order their Log Files were queued. What the user does
meanwhile comes first: a tab they activate loads at once and runs its Searches as soon as it
has loaded, a Search they start runs at once, and a closed tab's waiting Searches are dropped.
A Session File opened into a new window, and a Log File from an archive opened after the
restore, join that order as the restore at start does; a Log File opened by hand waits for
nothing but its own first load. Their results are never saved.
It builds the views of every Log File it opens in one call, from one value: the Open Log
File, the QuickFind pattern, the Policies, the saved Searches and the view state to restore,
if any — opening a Log File by hand and restoring it on start take the same path. After that
it hands the views only what changed, one change per open Log File, and asks for their view
state when it is saved. It saves only Ordinary Log Files: a Transient Log File is left out.
A Log File decompressed from an archive is saved with the archive and the member taken from
it, not with the temporary file it is read from; a restore decompresses the archive again,
and leaves the tab out, without an error, when the archive is gone. The recent files, the
tab names and the tab groups know such a Log File by its archive and member too, never by
its temporary file.
_Avoid_: workspace, project, layout

**Session File**:
One window's Session saved to a file the user picks (`.logsquirl-session`, JSON) and opened
again in a new window: its Log Files in tab order, the tab in front, each one's view state,
and their tab names and groups — the same window snapshot the automatic Session saves and
restores, plus the names and groups. Transient Log Files are not in it; one decompressed
from an archive is, with its archive and member. Every Log File is written with its absolute
path and its path relative to the Session File's folder, and opening tries both, so a
folder of logs and its Session File still opens once moved. A Log File that is missing or
already open in another window is left out and named. Each tab's Searches come with its view
state; window geometry and the search history are not part of it.
_Avoid_: workspace file, project file, saved layout

**Transient Log File**:
A Log File that exists only while the application runs: the spool of standard input, the
file of a merged tab, what a data source writes, the text pasted from the clipboard, a file
downloaded from a URL — a start never fetches anything unasked — what a converter plugin
writes for a Log File it converts, and the output of a command run for it (see Command
Source). Whoever opens it says it is transient; it is then shown and
followed like any other, but the Session does not save it, so a restart neither opens a
file that is gone nor reports an error for it. Every other Log File is an Ordinary one,
saved and restored with its view state. A converted Log File is not converted again on
restore, as the Session is restored before the plugins load; the recent files keep the
Log File it was converted from, when that one is Ordinary.
_Avoid_: temporary tab, temp file, volatile source

**Command Source**:
What feeds the Transient Log File of one tab, and its owner: a command line run through
the user's login shell (`$SHELL -l -c`; `$SHELL -c` for csh and tcsh, which take `-l` only
alone; `cmd.exe /d /s /c` on Windows), standard input, or
a spool file another process writes and hands over -- a `logsquirl -` started while
LogSquirl runs reads standard input for the running one. It writes what arrives to the tab's
spool file and tells how its command ended -- an exit code, or stopped by a signal. On
Windows, a command's first output beyond ASCII decides the Encoding its tab is read in:
UTF-8 when that is valid UTF-8, else the OEM code page console programs write in. The
window keeps one per tab and destroys it with the tab: that stops the command with every
process it started (its own process group, a Job Object on Windows) and removes the spool
file, or, while the file is still held open, removes it when the application exits. One
tab is one run; a command is never run again by itself, not even when the Session is
restored.
_Avoid_: process tab, command tab, stream source

**Ordinary Log File**:
A Log File that is not a Transient Log File: a file on disk the user opened, or one
decompressed from an archive on disk, which the Session saves and restores with its view
state.
_Avoid_: persistent tab, normal file

**Portable Run**:
A run of LogSquirl that keeps everything it stores beside its executable: its settings and
Session in `logsquirl.conf` and `logsquirl_session.conf`, and its Log Formats, plugins,
plugin configuration, Team Folder, theme stylesheets, crash dumps and debug logs in its data directory,
which is the executable's directory. A run is portable when its build says so (the portable
package, the command line tool, the test binaries) or when it finds `logsquirl.conf` beside
its executable; every other run is installed and keeps them in the user profile. One place
decides it for the whole run (ADR 0015). Only the Index Cache stays in the user profile.
_Avoid_: portable mode, portable build (the build is one way a run becomes portable)

**Benchmark Run**:
A run of the application started with `--benchmark <scenario>`: it runs one scenario, such
as opening and indexing a Log File, writes what happened as a report and exits. It is a
Portable Run whose directory is a temporary one of its own instead of the executable's, so
its settings, Session and data start empty and go when it ends; it takes nothing over, loads
no plugins, checks for no new version, uses no Index Cache and has a single-instance lock of
its own. It reads and writes nothing of the user's (#666).
_Avoid_: benchmark build, test run

**Benchmark Scenario**:
What one Benchmark Run does, named by `--benchmark <scenario>`: `open-and-index`, `search`,
`quickfind`, `scroll`, `follow`, `session-restore`, `read-while-indexing`; the command line
tool's `grep` and the startup are measured the same way. A scenario times the events a user
waits for and reports them; the e2e suite turns each into benchmarks, a median over runs.
_Avoid_: test case, benchmark (a benchmark is one number a scenario reports)

**Budget**:
The slowest value a Benchmark Scenario's headline benchmark may have on one Log File size and
one machine class, derived from measured runs with its headroom stated, and broken only
beyond its noise margin. The Budgets are in `tests/e2e/budgets.json`, which ADR 0018 points
to; changing one changes the ADR. A Budget is not a baseline: the baseline and the history
ask whether LogSquirl got slower, a Budget whether it is still fast. The 16.7 ms a scroll
frame is counted against (*Frames Over Budget*) and the chart's 1 s are bounds per frame or
per Log Line inside one run, not Budgets.
_Avoid_: threshold, limit, target
