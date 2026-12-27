# LogSquirl documentation

## Table of Contents

1. [Getting started](#Getting-started)
   - [Installing](#installing)
   - [The Dashboard](#the-dashboard)
1. [Exploring log files](#Exploring-log-files)
   - [Value Names](#value-names)
   - [Auto Log Format Detection (Table View)](#auto-log-format-detection-table-view)
   - [Chart Panel](#chart-panel)
   - [Tab groups](#tab-groups)
   - [Session files](#session-files)
1. [The menu bar](#the-menu-bar)
1. [Plugins](#Plugins)
1. [Settings](#Settings)
1. [Keyboard commands](#Keyboard-commands)
1. [Command line options](#Command-line-options)
1. [The command line tool](#The-command-line-tool)


## Getting started

*logsquirl* can be started from the command line, optionally passing the
file to open as an argument, or via the desktop environment's menu or
file association. If no file name is passed, *logsquirl* will initially open
the most recent file.

The main window is divided into three parts: the top displays the log
file. The bottom part, called the "filtered view", displays the results of
the search. The line separating the two contains the regular expression
used as a filter.

Entering a new regular expression or a simple search term will update
the bottom view, displaying the results of the search. The lines
matching the search criteria are listed in order in the results, and are
marked with a red circle in both windows.

### Installing

Download the package for your platform from the
[release page](https://github.com/64x-lunicorn/LogSquirl/releases/latest):
the NSIS installer for Windows, the DMG for macOS (Apple Silicon, macOS 15 or
later) or an AppImage, DEB or RPM for Linux. Two package managers keep
*logsquirl* up to date for you:

- On a Mac, with [Homebrew](https://brew.sh/):
  `brew install --cask 64x-lunicorn/tap/logsquirl`, then `brew upgrade`.
- On Ubuntu 24.04 (amd64), with the LogSquirl APT repository, which holds the
  last three stable releases and no betas, then `apt upgrade`. The commands
  that add the repository are in the
  [README](https://github.com/64x-lunicorn/LogSquirl#readme).

On Windows, administrators can deploy the installer without any dialog, for
example wrapped into an `.intunewin` package for Microsoft Intune:

- `logsquirl-win-x64-setup.exe /S` installs for all users of the machine into
  `C:\Program Files\logsquirl`, with the Start menu shortcut and the default
  file types (`.log` and the Logcat traces open in *logsquirl*, see
  [Opening files](#opening-files)), and exits with 0. `/D=C:\Some Dir` as the
  last argument, without quotes even with spaces, installs into another
  directory. Run over an older version, it upgrades that in place.
- It needs administrator rights, which the SYSTEM account Intune installs with
  has. Started without them, Windows asks for elevation or refuses to start it;
  it never installs half.
- The installed version is the `DisplayVersion` value of
  `HKLM\SOFTWARE\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall\logsquirl`.
  The installer is a 32-bit program, so its key is in the 32-bit view of the
  registry: in an Intune detection rule, choose *Associated with a 32-bit app
  on 64-bit clients*.
- `"C:\Program Files\logsquirl\Uninstall.exe" /S` uninstalls silently. It
  returns at once and finishes in the background within a few seconds.
- The *Send to* shortcut goes to the profile of the account that installs, so
  after an install as SYSTEM, users have no *Send to* entry for *logsquirl*.

CI checks all of this, except the elevation prompt itself, on every build of
the installer.

For Windows there is also a portable package, `logsquirl-<version>-win-x64-portable.zip`
(for example `logsquirl-26.12.0-win-x64-portable.zip`):
unpack it anywhere and start `logsquirl_portable.exe`. It keeps everything it
stores beside the executable instead of in the user profile; any *logsquirl*
does so when it finds a `logsquirl.conf` beside itself:

| Beside the executable      | What it holds                                    |
|----------------------------|--------------------------------------------------|
| `logsquirl.conf`           | the settings                                     |
| `logsquirl_session.conf`   | the session                                      |
| `formats\`                 | your own log formats                             |
| `plugins\`                 | the plugins it comes with and those you install  |
| `plugin_config\`           | the plugins' own configuration                   |
| `teamfolder\`              | the Team Folder's clone of the team's repository |
| `teamfolder-sync.ini`      | when the Team Folder last synced                 |
| `themes\`                  | your own theme stylesheets                       |
| `logsquirl_dump\`          | crash dumps                                      |
| `logsquirl_taken_over.txt` | what it took over from an earlier package        |

Earlier portable packages kept your log formats, plugins, plugin configuration,
Team Folder and themes in `%APPDATA%\logsquirl_portable\` and
`%LOCALAPPDATA%\logsquirl_portable\`. On its first start, a portable
*logsquirl* with none of that beside its executable yet copies what it finds
there beside itself, once, and notes it in `logsquirl_taken_over.txt`. A plugin
it comes with is kept rather than replaced by the older copy. The old folders
are left as they are; delete them once you no longer need them. Nothing is
copied when your own formats, plugin configuration, Team Folder or themes
already sit beside the executable.

Only the index cache stays in the user profile; a log file written with
logging turned on goes to `logs` beside the executable. Unpack the package
where you may write, not under `Program Files`. Since the plugins you install
share the `plugins` folder with those it comes with, updating one from the
catalog replaces the copy it came with.

### The Dashboard

When *Show dashboard on startup* is enabled (on the *General* tab of
*Tools → Preferences...*, it is by default), the first tab is the Dashboard, which cannot be closed. It shows the
buttons *Open File* and *Load Session*, cards for your recent files, your
favorites and the status of your plugins, a line with the keys of
`File->Open...`, `File->Close`, `Edit->Find...` and `View->Reload` as the
Shortcuts list sets them (one without a key is left out), and the hint that
log files can be dropped on it to open them. Selecting a file in a card opens
it.

A quiet line at its bottom edge links to the project: *GitHub* opens
LogSquirl's repository, *Report an Issue* does what `Help->Report Issue...`
does, and *Documentation* shows this documentation, as
`Help->Documentation...` does. Once LogSquirl has been used for at least two
weeks and 20 starts, a line above it asks once for a star on GitHub; following
its link or closing it with its close button hides it for good, and the dates
and starts it counts stay in your settings.

## Exploring log files

Regular expressions are a powerful way to extract the information you
want from the log file. *logsquirl* uses *extended regular
expressions*.

One of the most useful regexp features when exploring logs is the
*alternation* feature, using parentheses and the | operator. It searches for
several alternatives and displays several line types in the
filtered window, in the same order they appear in the log file.

For example, to verify that every connection opened is also closed, one
can use an expression similar to:

`Entering (Open|Close)Connection`

Any 'open' call without a matching 'close' will immediately stand out
in the filtered window. The alternation also works with the whole search
line. If you would like to know what kind of connection has
been opened:

`Entering (Open|Close)Connection|Created a .* connection`

`.*` will match any sequence of characters on a single line, but *logsquirl*
will only display lines with a space and the word `connection` somewhere
after `Created a`

Sometimes alternation using regular expression syntax is cumbersome.
For such cases *logsquirl* can do logical search pattern combinations using
`and`, `or`, and `not` operators. This mode can be enabled using button
from search input panel. In this mode all patterns must be enclosed in `"`.
Following logic operations are supported:

|Operator        |Actions                                                                   |
|----------------|--------------------------------------------------------------------------|
|`and`           |Logical AND, True only if x and y both match input line. (eg: `"x" and "y"`)|
|`or`            |Logical OR, True if either x or y match input line. (eg: `"x" or "y"`)      |
|`&`             |Similar to AND but with left to right expression short circuiting optimization  |
|`\|`             |Similar to OR but with left to right expression short circuiting optimization   |
|`not`           |Logical NOT, Negate the logical sense of the input. Input must be enclosed in `()` (eg: `not("x")`)|
|`Name:"x"`      |A **field term**: `x` is matched against the field `Name` of the tab's log format only, not the whole line (eg: `Protocol:"DNS" and not(Source:"10\.0\.0\.5")`)|

A field term narrows a sub-pattern to one field of the [log format](#auto-log-format-detection-table-view)
recognized for the file: write the column's name as the table view's header
shows it, a colon and the quoted pattern, as in `Protocol:"DNS"`. The
quoted part is read like every other sub-pattern, as a regular expression or
as text and with or without case as the buttons say, and matches anywhere in
the field's text (`Protocol:"DNS"` also matches `MDNS`; anchor it with `^`
and `$` when the whole field must match). Sub-patterns without a field keep
matching the whole line, so `level:"ERROR" and "timed out"` finds the ERROR
lines that say *timed out* anywhere. A line the log format does not parse
has no fields: no field term matches it, and `not(level:"ERROR")` does. The
Δt column is no field. A field term naming a field the log format lacks, or
any field term in a tab without a recognized log format, is a pattern error
shown in the search line, naming the field; the search does not run. A
reload that recognizes another log format reads the search again under it.
A field whose name has a space, a colon, a quote, a parenthesis or an
operator character (`! & |`) cannot be named in a field term. Outside the
logical combination a colon is text: `a:b` finds `a:b`.

#### The search bar

The buttons left of the search line switch, for the next search:

- *Match case*, whether upper and lower case must match (`4`);
- *Use regex*, a regular expression or the text as written (`5`); it starts
  as *Main search type* on the *Search* tab of *Tools → Preferences...* says;
- *Inverse match*, which shows the lines that do *not* match (`6`);
- the logical combining described above (`7`);
- *Auto-refresh*, which runs the search again as the file grows (`8`).

*Search* runs it, and the stop button, shown while a search runs, cancels it.
*Keep Results* (`9`) keeps the current results: the next search opens its
results in a new tab of the filtered view, beside the kept ones, so several
searches of one file can be compared. The keys are the defaults and can be
changed in the shortcut settings.

*Open in Regex Lab...* in the context menu of the search text box opens the
pattern in the [Regex Lab](#regex-lab), to try it out on the Log Lines of the
tab, and *Add as Predefined Filter...* there saves it as a
[predefined filter](#predefined-filters).

*logsquirl* keeps track of used search patterns and provides autocomplete
for them. This history can be edited or cleared from the search text box context menu.
Autocomplete is case-sensitive if this option is selected for matching 
regular expressions. The size of autocomplete history is *Search history size* on
the *Search* tab of *Tools → Preferences...*.

In addition to the filtered window, the match overview on the right-hand
side of the screen offers a view of the position of matches in the log
file. Matches are shown as small red lines.

In addition to regexp matches, *logsquirl* enables its users to mark any
interesting line in the log. To do this, click on the round bullet in
the left margin in front of the line that needs to be marked. Or, select
the line and press the `'m'` hotkey.
To mark several lines at once select them and use the `'m'` hotkey or context menu.

By default, the filtered view shows the marked lines as well as the matches.
The list at the left of the search line switches it between *Marks and
matches*, *Marks, matches + breadcrumbs*, *Matches + breadcrumbs*, *Marks* and
*Matches*; `v` and `Shift+V` go through them, and `1`, `2` and `3` pick
*Marks and matches*, *Marks* and *Matches*.

Marks also appear as blue lines in the match overview.

It is possible to quickly jump to a specific line using `Ctrl+L` shortcut.

#### The context menu of the lines

Right-clicking the lines of the main view, the filtered view or the table view
opens the same menu, grouped by what you want to do, one block for each:

- Take the selection elsewhere: *Copy*, *Copy as shown* (in the main and the
  filtered view), *Send to scratchpad* and *Replace scratchpad*.
- Search with it: *Replace search*, *Add to search*, *Exclude from search*
  and, in the table view, *Search this value in* the column.
- Label the lines: *Mark* and *Color labels*.
- Make a lasting rule of it, in the main and the filtered view: *Add as
  Predefined Filter...*, *Highlight this...* and *Name this value...* (see
  [Value Names](#value-names)).
- How the view looks: *Highlighters* and *Value Names* (see
  [Value Names](#value-names)).
- **More** holds the rest: *Chart this value...* (in the main and the filtered
  view, see [Charting a number of a line](#charting-a-number-of-a-line)),
  *Copy with line numbers*, *Find next* and *Find previous*, the search
  limits, *Set selection start* and *Set selection end*, *Save selected to
  file*, *Save to file*, *Export as CSV...* and *Save splitter position*.
- The entries plugins add come last, below a separator.

#### Breadcrumbs

The breadcrumbs are the lines around each match and mark, shown dimmed in the
filtered view, so that it shows what happened around a match without going back
to the main view: 5 lines before and after by default. *Context lines around
matches* on the *Search* tab of *Tools → Preferences...* sets the number, and 0 turns them off. Where the
lines around two matches overlap, each line is shown once.

#### Exporting the filtered view as CSV

When the log file's format was recognized (see
[Auto Log Format Detection](#auto-log-format-detection-table-view)), the
filtered view's context menu offers **Export as CSV...** under *More* too. It writes the
lines the filtered view shows, split into the columns of the table view, with
the same dialog, file format and background export as
[the table view's export](#exporting-as-csv). Without a recognized format the
entry is absent. The dialog differs in these points:

- **Rows**: *All shown lines*, in the filtered view's order under its current
  mode (matches, marks or both), or *Selected lines*, the selected ones in
  that order.
- **Include Context Lines**: whether the context lines around matches and
  marks, the [breadcrumbs](#breadcrumbs), are written as well. It is off at
  first, and can only be checked while the filtered view shows them;
  unchecked, only matches and marks are written.
- **Columns**: *Line* and **Type** (both unchecked at first), then every
  column of the table view, **Δt** included. *Type* holds `Match`, `Mark`,
  `Match+Mark` or `Context`, always in English, so a spreadsheet can filter
  on it in any language.

Every value is what the table view shows for that line: **Δt** is the time
since the nearest earlier line of the log file with a timestamp, not since the
previous line exported.

#### QuickFind

QuickFind searches the view you are in, the main view or the filtered view,
without changing the search results, and jumps from one occurrence to the next.
`Ctrl+F` opens its bar, and so do `'` and `"`, which search forward and
backward. The bar has the text to find, *Ignore case*, and *Previous* and *Next*;
`Enter` finds the next occurrence, `Esc` closes the bar. `F3` and `n` find the
next occurrence, `Shift+F3` and `N` the previous one (`Cmd+G` and
`Cmd+Shift+G` on macOS). When the regex engine gave up on some Log Lines,
the notice at the end or the beginning of the file says how many: they may
match. With *Incremental QuickFind* (on the *Search* tab of
*Tools → Preferences...*, on by default) it searches as you type.

#### Go to timestamp

`Edit->Go to Timestamp...` (`Ctrl+Shift+L`, configurable) jumps to a point in
time instead of a line number. Type a time such as `14:02` or `14:02:30.250`,
optionally after a date (`2026-09-23 14:02`); without a date, the date of the
line you are at is used. The view goes to the first line whose timestamp is at
or after that time. If the time is before the first or after the last
timestamp, it goes to the first or last line and tells you so.

The action needs a Log File with a recognized Log Format that has a timestamp
field (see [Auto Log Format Detection](#auto-log-format-detection-table-view));
otherwise it is disabled and its tooltip says why. Lines without a timestamp,
such as stack traces, are skipped. A time zone offset written in the log
(`+02:00`, `Z`) is honoured: the timestamp counts as the instant it names, in
UTC. A timestamp without one is compared as written, so type the time as it
appears in the file. A timestamp without a year (syslog) takes the year of the
file's modification date, or the year before when its month and day lie later
in the year. The search assumes the file is in time order; if it is not, the
line found is only approximate, and the status bar says so when the timestamps
around it are out of order.

#### Search limits by time

Two more `Edit` actions set the search limits from times instead of from log
lines, for when you know the window of an incident but not its first and last
line:

- `Set Search Limits to Time Range...` (`Ctrl+Alt+T`, configurable) asks for a
  start and an end time, typed as for *Go to Timestamp*. The search is limited
  to the lines from the first one at or after the start up to, but not
  including, the first one at or after the end.
- `Set Search Limits Around Current Line...` (`Ctrl+Alt+W`, configurable)
  limits the search to N minutes before and after the line you are at. You
  choose N; it is remembered for the next time.

The times are turned into line numbers once, when you set the limits. From then
on they are ordinary search limits, exactly as if you had set them by hand
with *Set search start* and *Set search end*: they do not move when the file
grows or is reloaded, and *Clear search limits* removes them. Lines without a
timestamp, such as stack traces, stay with the line before them. If the time
range lies entirely before or after the log file, or holds no line, you are
told so and the limits stay as they were. Like *Go to Timestamp*, the actions
need a Log File with a recognized Log Format that has a timestamp field and are
disabled, with a tooltip saying why, otherwise.

*logsquirl* uses Hyperscan library to perform regular expressions search. Hyperscan is very
fast, but it doesn't support some patterns, most notably any lookahead is not supported 
(check [hyperscan documentation](https://intel.github.io/hyperscan/dev-reference/compilation.html#pattern-support) for 
supported syntax). To overcome this *logsquirl* will switch to Qt regular expression engine with full PCRE syntax support
if Hyperscan can't handle the search pattern. However, in this case search will be significantly slower.

A Log Line too long to read is shown as `LOGSQUIRL WARNING: this line is too
long`. A Log Line whose tabs would expand past a million columns is shown cut
there, its last columns reading `LOGSQUIRL WARNING: tab expansion cut here`;
ordinary Log Lines expand as before.

### Opening files

*logsquirl* provides several options for opening files:

* using dedicated open file item in `File` menu or toolbar
* dragging files from the file manager
* downloading files from a provided url
* providing one or many files via the command line
* piping a stream into `logsquirl -` (see [Reading standard input](#Reading-standard-input))
* running a command and following its output (see [Command output](#Command-output))
* using recent files or favorite menu items.

Only regular files, and links to them, can be opened. A named pipe, a device or a folder, or what a
shell passes for `<(command)`, is refused with a message: *logsquirl* reads a Log File at any position,
which a stream does not allow. Pipe a stream into `logsquirl -` instead. `logsquirl_grep` refuses them as
well, with a message and a non-zero exit code; save the stream to a file for it first.

On Windows, the installer has a page *File types* that chooses which files open in *logsquirl* on a
double-click: *General log files* (`.log`) and *Android Logcat traces* (`.adb`, `.adb0` to `.adb9`) are
checked, *Program output* (`.out`, `.err`), *Trace files* (`.trace`) and *Text files* (`.txt`) are not.
The checked types show the *logsquirl* document icon, a sheet with the squirrel. Explorer offers
*logsquirl* under *Open with* for all of them, checked or not, and for `.gz` and `.zip` files. A type
you chose to open with another application in Explorer stays with it: Windows does not let an installer
override that choice. Uninstalling removes all of *logsquirl*'s entries and gives each type back to the
application that opened it before. It also removes what the *File Associations* page registered for the
user who uninstalls, where that opens the installation being removed; other users' registrations and
those of a portable *logsquirl* stay. The page also offers *Open with LogSquirl in the context menu of every
file*, checked: right-clicking any file in Explorer then offers *Open with LogSquirl* (on Windows 11 under
*Show more options*), also for files whose type *logsquirl* does not open on a double-click, such as
rotated logs like `app.log.1`, whose extension Windows sees as `.1`. The *File Associations* tab of
*Tools → Preferences...* chooses the types and the context menu entry later, for your user (see
[File Associations](#File-Associations)).

On macOS, the app declares the file types it opens: `.log`, the Android Logcat traces (`.adb0` to `.adb9`
are the type *Android Logcat trace*; macOS keeps calling `.adb` Ada source), `.out`/`.err`, `.trace`,
`.txt` and every other plain text file, and the compressed `.gz` and `.zip`. Finder offers *logsquirl*
under *Open with* for all of them, and installing it makes it the default for none. To open a type with
*logsquirl* by double-click, check it on the *File Associations* tab of *Tools → Preferences...* (see
[File Associations](#File-Associations)), or choose *Get Info*, *Open with*, *logsquirl* and *Change
All...*: its files then show the *logsquirl* document icon, a sheet with the squirrel. Logcat traces
show it anyway.

On Linux, the DEB and RPM packages make Android Logcat traces (`.adb` and `.adb0` to `.adb9`) a file
type of their own, *Android Logcat trace* (`application/x-logcat`), and `.out`/`.err` (*Program output*)
and `.trace` (*Trace file*) as well. The Logcat type wins over Ada source, which claims `.adb` too, so
with the package installed every `.adb` file is a Logcat trace for the whole system, Ada source files
included. `.log` files, the Logcat traces and these optional types show the
*logsquirl* document icon, a sheet with the squirrel, and the file manager offers *logsquirl* under
*Open with* for them, for `.txt` and for the compressed `.gz` and `.zip` files it opens. The packages do
not make *logsquirl* the default application for any of them. The AppImage registers no file types.

#### Reading standard input

`logsquirl -` opens what arrives on standard input, for example
`journalctl -f | logsquirl -`. It can be combined with files
(`… | logsquirl - other.log`): they open in the same window.

* When *logsquirl* is already running, what is piped in opens as a `stdin` tab
  in the running window, with the files given beside it. The `logsquirl`
  process at the end of the pipe keeps reading until the pipe closes, or its
  tab is closed, and then exits; `Ctrl+C` ends it early, and the tab keeps what
  arrived until then. Every `… | logsquirl -` opens a tab of its own. If the
  running *logsquirl* cannot be reached, or does not take standard input over
  within 5 s (one of another version does not), it says so, exits with a
  non-zero status and leaves nothing behind. With `--multi`, `-` opens in a
  window of its own instead.
* What arrives is kept in a temporary file in the application's temporary
  directory, and the tab (named `stdin`) follows it like any growing Log File:
  Search and Marks work as they do for a file on disk.
* The temporary file grows without bound for as long as the stream runs. It is
  removed when its tab or the window closes, or *logsquirl* exits; the data is
  not kept and there is no "save as" for it. On Windows, a file the piping
  process still writes is removed when *logsquirl* exits.
* When the writing end closes, following stops, every received byte is in the
  Log File (including a last line without a trailing newline) and the status bar
  says `Standard input closed`.
* `logsquirl -` started from a terminal with nothing piped in prints an error
  and exits with a non-zero status, without opening a window.
* Windows: reading standard input redirected into the GUI executable has not
  been verified. If it cannot be read, the window stays empty.

#### Command output

`File->Open Command Output...` runs a command and opens what it writes in a new
tab that follows it, like standard input. This covers remote and container logs
without anything else to install: `ssh host tail -f /var/log/syslog`,
`docker logs -f web`, `kubectl logs -f deploy/api`, `journalctl -f`.

* The dialog asks for the **Command** line, the **Working folder** it runs in
  (empty: your home folder) and whether to **Include standard error** (on by
  default). The last 10 commands are offered in the command's list, the most
  recent first; choosing one fills in its working folder and standard error
  choice too.
* The command line runs through your shell, as in a terminal, so pipes and
  quoting work (`kubectl logs -f api | grep ERROR`): on macOS and Linux as a
  login shell (`$SHELL -l -c "…"`, `/bin/sh` when `SHELL` is not set), so that
  the programs of your `PATH` are found even when *logsquirl* was started from
  the Finder or the Dock; on Windows through `cmd.exe /d /s /c "…"`.
* csh and tcsh do not take `-l` together with `-c`: with either of them as
  your shell the command line runs as `$SHELL -c "…"`, not as a login shell.
  `~/.tcshrc` or `~/.cshrc` is read, `~/.login` and `/etc/csh.login` are not,
  so set your `PATH` in `~/.tcshrc` or `~/.cshrc`.
* The tab is named after the command line, shortened in the middle to 40
  characters; its tooltip shows the whole command line, the working folder and
  the temporary file the output is kept in.
* On Windows, console programs such as `dir` write in the OEM code page of the
  console (CP850 on a German Windows, CP437 on a US one). The tab reads the
  output as UTF-8 when it is valid UTF-8, otherwise in that code page; the
  first output with more than plain ASCII decides. `View->Encoding` in the menu
  changes it as for any file.
* When the command ends, the tab stays with everything it received and is no
  longer followed: the file does not grow any more. Its name gets ` [exit N]`
  with the command's exit code, or ` [stopped]` when it was killed by a signal
  or crashed, and the status bar says so. Exit code 127 (9009 on Windows) is a
  command the shell did not find: the status bar says *command not found*.
* A working folder that does not exist, or a shell that cannot be started, is
  reported and no tab opens.
* Closing the tab, its window or *logsquirl* stops the command and every
  process it started: on macOS and Linux they get `SIGTERM`, and `SIGKILL` 2 s
  later if they are still there; on Windows they are ended together. Whatever
  the command left running is stopped when it ends, too. One tab is one run:
  run the command again from the dialog.
* The tab is not saved with the session: a start never runs a command by
  itself. Its temporary file is removed when the tab closes.
* The command does not run in a terminal, and many programs then keep their
  output in a buffer instead of writing each line at once (Python, for
  example): lines arrive late and in bursts. Ask the program to write each
  line: `python -u script.py`, `stdbuf -oL some-tool` (Linux),
  `grep --line-buffered ERROR`.
* Any number of commands and standard input can be followed side by side in
  one window. `File->Open Command Output...` can be given a key on the
  *Shortcuts* tab of *Tools → Preferences...*, and it is in the command palette.

#### Archives

*logsquirl* can open archives (`zip`, `7z`, and `tar`). The archive is extracted
to a temporary directory and standard open file dialog is presented to
select files. The type of archive is determined automatically by file
content or extension.

*logsquirl* can open compressed files (`gzip`, `bzip2`, `xz`, `lzma`). Such files are
decompressed to a temporary folder and then opened. The compression type is
determined automatically by file content or extension.

A file opened from an archive or a compressed file comes back with the session:
on the next start *logsquirl* extracts the archive again, without asking, and
opens the same file where it stood. If the archive is gone by then, its tab is
left out. Its tab keeps the name you gave it and its tab group, and the recent
files list the archive, which asks for the file again when you open it from
there.

#### Remote URLs

*logsquirl* can open files from remote URLs. In that case, *logsquirl* will
download the file to a temporary directory and open it from there.
A downloaded file is not restored with the session: a start never downloads
anything you did not ask for.

#### Recent files

*logsquirl* saves a history of recent opened files, available from the `File`
menu: 5 by default, up to 25 as set on the *File* tab of *Tools → Preferences...*. Standard input, a
command's output, a merged tab, what a data source writes and text opened from
the clipboard exist only while *logsquirl* runs, so they are not added to it.

#### Favorites

Opened files can be added to the `Favorites` menu either from
`Favorites->Add to Favorites` or from the toolbar.

This menu is used to provide fast access to files that are opened less
often and don't end up in the recent files section.

#### Clipboard

Pasting text from the clipboard to *logsquirl* also works. In this case, *logsquirl*
will save pasted text to a temporary file and open that file for
exploring.

#### Switching between opened files

Switching from one opened file to another can be done from the
`View->Opened Files` menu or by using the `Ctrl+Shift+O` shortcut 
which displays special dialogue to choose between opened files.

### Encodings

*logsquirl* tries to guess the encoding of an opened file. If that guess happens to
be wrong, then the desired encoding can be selected from the `View->Encoding` menu.

### Predefined filters

If some search patterns are used very often they can be saved as predefined filters.
Predefined filters are configured from the `Tools` menu.

A predefined filter has a name, a pattern and a setting to treat the pattern as
a regular expression or as plain text. The filters are listed in the Filters
tab of the [Filters Panel](#filters-panel): checking filters there makes the
checked ones the search pattern, as alternatives of each other, and
double-clicking a filter or a group checks only that one (*Show only this*,
see [Filters Panel](#filters-panel)).

Text selected within a line of the main or the filtered view becomes a
predefined filter with *Add as Predefined Filter...* in the context menu of the
lines. The dialog shows, from top to bottom, what is added, the filter group it
goes into, *Also highlight it*, a preview and the buttons. It proposes the selection, on one line and cut short when long,
as the name, numbered `(2)`, `(3)` and so on when the group has a filter of
that name, and the selection as the pattern, as plain text: the filter finds
the selected text as it is whether *Use regex* of the search line is on or off.
Checking *Regular expression* turns the pattern into the selection escaped as
a regular expression, `a\.b\[1\]` for `a.b[1]`, to edit into one; the dialog
then checks that it is valid. Both name and pattern can be edited.

*Filter Group* lists your own groups under *My Filter Groups* and, with the
Team Folder on, the Team groups under *Team Filter Groups*, followed by *New
Filter Group...* and *New Team Filter Group...*, which add a group of the name
typed below the choice on OK. A filter added to a Team group is shared with the
team on OK; when someone else changed that group meanwhile, you are asked as in
the *Predefined Filters* dialog. The group chosen last is proposed the next
time, the Default group when it is gone. *OK* is disabled, with the reason
below the fields, while the name or the pattern is empty, the pattern is no
valid regular expression,
while the group has a filter of the name, or while a new group has no name or
one that is taken.

The preview searches the Log File of the tab with the pattern as the filter
will, says how many Log Lines it finds and shows the first one, its matches
marked. With *Search with it now* checked, OK also makes the filter the search
pattern of the tab and runs the search at once.

*Add as Predefined Filter...* in the context menu of the search line opens the
same dialog for the search line's pattern; it is disabled while the search line
is empty. The pattern is read as the search line's *Use regex* reads it: a
regular expression is saved as one, so that the filter finds what the search
found. A predefined filter keeps a name, a pattern and whether it is a regular
expression, nothing more, so the dialog says what it does not keep: with *Match
case* on, that the filter matches as the search it is used in says; with
*Inverse match* on, that it finds the matching lines, not the others; with
*Boolean combining* on and a pattern without field terms, that the filter
searches for the pattern as one string and will not find what the search line
found. OK stays enabled all the same.

With *Also highlight it* checked, OK also adds a highlighter with the same
pattern, so that what the filter finds is colored while you search for
something else. The dialog then shows the colors, whether the whole line or
only the matched text is colored, and the highlighter set it goes into: one of
your own, a Team highlighter set, or a new one of either. A pattern of plain text is
escaped for the highlighter, which always reads a regular expression; the
highlighter is a copy that later changes to the filter leave as it is. The
preview shows its line in the chosen colors, and the set is activated at once;
a Team highlighter set is shared with the team. *OK* is disabled while a new
set has no name or one that is taken, and while the pattern has field terms,
which a highlighter cannot read. The dialog opens with the check as you left
it, and proposes the set you used last.

Predefined filters are kept in filter groups. The dialog lists the groups
(*New Filter Group*, *Delete Filter Group*, *Move Filter Group Up* and *Move
Filter Group Down*); the Default group always exists and cannot be deleted.

The *Predefined Filters*, *Highlighters* and *Value Names* dialogs list their
groups the same way, in one list on the left: your own under *My Filter
Groups* (*My Highlighter Sets*, *My Naming Groups*), the team's under *Team
Filter Groups* when the Team Folder is on, and those of enabled plugins under
*Plugin Filter Groups*, read-only, with the plugin as their source; disabling
the plugin removes them. The bar below the list holds icon buttons, each naming
its action when you point at it: *New Filter Group* (+) adds a group of your
own; when the Team groups can be changed, the arrow beside it offers *New Team
Filter Group*. *Delete*, *Move Up* and *Move Down* act on the selected group
(*Delete* asks first for a Team group: it goes for the whole team). *More*
(...), at the right end of the bar, opens a menu: *Share with team* publishes a
copy of a group of your own, *Copy to my groups* copies a Team or plugin group
into your own, and *Export...* and *Import...* exchange groups as files. A
right-click on a group offers all of these; off the groups, only *New* and
*Import...*.

The list of what the selected group holds, its filters (its highlighters, its
Naming Rules), has the same bar below it: *Add Filter* (+), *Remove Filter*
(-), *Move Filter Up* and *Move Filter Down* (*Add Highlighter*, *Remove
Naming Rule* and so on), each named when you point at it.

Groups are exchanged
the same way as highlighter sets: *Export...* writes the selected group only, to a
file named `<name>_filter.conf` by default, and *Import...* reads every group of
the selected files, asking *Replace*, *Keep both* or *Skip* when a group of the
same id or name exists (see [Using highlighters](#using-highlighters)). A group
that carries the id of the Default group never replaces your Default group; it
arrives as a group of its own.

*Test...* below the filters opens the [Regex Lab](#regex-lab) with the
pattern of the selected filter, on the Log Lines of the tab in front (or on
pasted text while no file is open). The Lab reads the pattern exactly as the search
line of the tab in front reads it once the filter is used there: with the
search engine and that search line's *Match case*, as one pattern, not a
logical combination. A filter written with field terms (`level:"ERROR" and
not("retry")`) is a logical combination of its own: used from the Filters
Panel it switches the search line's logical combination on and joins the
pattern as written, in parentheses, its sub-patterns read as the search
line's buttons say; it needs the tab's log format to have the fields it
names. A search line with *Use regex* on reads the filter as a
regular expression or as plain text, as the filter says; one with *Use regex*
off reads every filter as plain text. So *Use regex* can be changed in the Lab
only while the search line uses regular expressions; *Match case*, which a
filter does not keep, is shown fixed. *Apply* writes the pattern, and the
*Regex* setting where the Lab offered it, back into the filter, as if you had
typed them in the table; *Cancel* or closing the Lab changes nothing. The
dialog waits while the Lab is open. For a filter of a Team group that cannot be
changed, the Lab only shows what the pattern matches, with *Close*.

### Importing filters from Chipmunk

*logsquirl* can import filters and highlighters from Chipmunk JSON export files.
This is available from the `Tools` menu. The imported filters are converted to
*logsquirl* predefined filters and highlighter sets.

### Regex Lab

The *Regex Lab* (`Tools` → `Regex Lab...`) shows what a pattern does on real
Log Lines before you use it in a search, a highlighter or a predefined filter.
It is a window of its own that stays open beside the main window, tied to the
tab that was in front when it was opened; choosing the menu entry again brings
it to the front and ties it to the tab in front then. Once that tab is closed,
only pasted text is a sample. When the search engine is changed in the
settings, the Lab matches with the new one.

The pattern is read with the same options as the search line: *Match case*,
*Use regex* (a regular expression, or else plain text), *Inverse match* and
*Boolean combining* (a logical combination such as `"error" and not("retry")`).
It is matched by the same engine as a search, so the lines the Lab counts as
matching are exactly the lines a search with the same pattern and options
selects, decided on the whole line. With *Inverse match* the lines counted and
shaded are those the pattern does not match, while the marks still show where
the pattern matches. *Copy pattern* puts the pattern on the clipboard.

The *Sample* is one of:

- *Selected Log Lines*: the lines selected in the tab, in the main view or the
  filtered view, whichever you were in last;
- *Lines around the current line*: up to 1000 of the lines that view shows,
  around its current line;
- *Pasted text*: text you paste or type into the sample, one line per line (a
  final line feed adds no empty line). It is the only sample while no file is
  open.

A sample from the file is taken when you choose it and when you click *Refresh
sample*, not continuously, so a followed file does not move under you.

While you type, the Lab shows after a short pause:

- every line of the sample, the matching ones shaded and the matched text
  marked; for a logical combination each sub-pattern's matches in one of the
  theme's four match colors, a fifth sub-pattern and beyond reusing them in
  turn. At most 100 matches of a line and 10000 in all are marked, and the
  Lab says so when there are more;
- for a logical combination, its sub-patterns, numbered in the order written
  and in their colors, and beside each line the numbers of those that match
  it -- a negated one included, since it is its match that `not(...)` turns
  round. Whether the line matches is the combination's verdict, as a search
  decides it. Hovering the numbers says them in words. A field term is listed
  with its field (`level:"ERROR"`), matches against the field's text alone,
  and is marked where the line shows the field (a JSON or logfmt log format
  places its fields nowhere in the line, so nothing is marked for it);
- for the line with the cursor, the capture groups of its first match,
  numbered and with their names (`(?<name>...)`); for a logical combination
  they are numbered *sub-pattern.group*, as in `2.1`;
- how many lines of the sample match;
- an error in the pattern, with the character of the pattern where it is,
  marked with a caret under the pattern;
- a warning when evaluating the sample took unusually long, or a single line
  took more than 20 ms, which hints at a pattern that backtracks excessively.
  On such a line the engine may give up and report no match -- a search does
  the same.

The sample is read and the pattern evaluated in the background, and what the
window shows is bounded, so it stays responsive. The Lab evaluates up to 1000
lines and stops after two seconds, saying at which line it stopped. A line
longer than 10000 characters is shown and marked only that far; whether it
matches is still decided on the whole line. Typing starts a new evaluation that
replaces the one running, and closing the window stops it. The Lab never
changes a search, a highlighter or a filter by itself: opened with *Test...* from
the editor of a [highlighter](#using-highlighters) or a [predefined
filter](#predefined-filters), it writes the pattern back only on *Apply*.

*Open in Regex Lab...* in the context menu of a tab's search line opens the
Lab with the search line's pattern and every option it reads it with: *Match
case*, *Use regex* -- a search line set to *Wildcard* or *Fixed String* reads
the pattern as plain text, and so does the Lab --, *Inverse match* and
*Boolean combining*. The Lab is tied to that tab and matches with the engine
its searches run on, and it closes with the tab. Choosing the entry again
brings it to the front; while you have not edited the pattern in the Lab, it
takes the search line's pattern and options of then. *Apply* fills the search
line with the pattern and sets its buttons. It runs the search only when
*Auto-refresh* is on; otherwise the search runs when you start it. *Cancel*
or closing the Lab changes nothing.

A plugin can open the Lab as well, to have you test one of its patterns: the
Lab then reads the pattern as a regular expression, lets you change it and
*Match case*, and matches as Qt's regular expressions do, whatever engine your
searches run on. *Apply* hands the pattern back to the plugin, *Cancel* or
closing the Lab leaves the plugin's pattern as it was. When the plugin is
disabled, its Lab closes.

### Using highlighters

*Highlighters* can colorize some lines of the log being displayed
to draw attention to lines indicating an error, or to associate
a color with a certain type of event. 

Highlighters are grouped into sets. Several sets can be active at once; they
are switched on and off in the context menu or the `Tools->Highlighters` menu, where
*None* switches them all off.

To color some text of a line, select it in the main or the filtered view and
choose *Highlight this...* in the context menu. The dialog proposes a
highlighter whose pattern matches the selected text as it is (its special
characters escaped) and shows the line as the highlighter colors it. Pick the
colors, whether the whole line or only the matched text is colored, and the set
it goes into: the active one by default, another of yours or a new one. *OK*
adds the highlighter at the end of the set, switches the set on if it was off,
and the views show it at once.

Any number of highlighters can be defined in a single set.
Highlighter configuration includes a regular expression to match
as well as color options. Another option is to use plain text patterns
in cases when complex regular expression are unnecessary.
Highlighters don't have support for logical search pattern combinations.

Each highlighter can be configured to apply foreground and 
background colors either to the whole line that matched its regular
expression or only to matching parts of the line. In the latter case,
if the regular expression contains capture groups then only the captured
parts of the matching line are highlighted.

It is possible to set a color variance. In that case different strings
that match the same regular expression will have slightly different color.

*Test...* next to a highlighter's pattern opens the [Regex Lab](#regex-lab) with
that pattern, on the Log Lines of the tab in front (or on pasted text while no
file is open). The Lab marks what the highlighter would color, in its text and
background colors: each whole matching line for a highlighter that colors the
whole line, only the matched text -- or what its capture groups took --
otherwise (the color variance is not shown). It decides as the highlighter
does, too: a line where no capture group takes part in the match -- `(foo)?bar`
on `bar` -- is not colored, and a line longer than 1,000,000 characters never
is. It matches the way a highlighter
does, with Qt's regular expressions whatever the search engine, and offers
only the options a highlighter has: *Match case* (the opposite of *Ignore
case*) and *Use regex* (*Extended Regexp* or *Fixed Strings*). *Apply* writes
the pattern and these options back into the editor, as if you had entered them
there; *Cancel* or closing the Lab changes nothing. The dialog waits while the
Lab is open. A pattern that is no valid regular expression is reported in the
Lab; the highlighter itself colors such a pattern as plain text.

Any number of highlighters set can be applied to opened file using either 
the context menu or the main menu.

The order of highlighters in the set and the order of sets in configuration is important.
For each line all highlighters are tried from bottom to top. Each new matching 
highlighter overrides colors for the current line. 

The highlighter editor offers 20 ready-made color pairs, 12 soft pastels with
dark text and 8 strong colors with white text; one click sets both the text
and the background color.

A highlighter set can be handed to someone else: select it in the
`Highlighters` dialog and use *Export...* in the *More* menu below the list, which writes that one set to a file
and proposes a file name from the set's name (`<name>_highlighter.conf`). Keep
the `.conf` extension so that *logsquirl* can import the file. *Import...* reads
every set in the selected files. Each set is identified by a unique id. When a
set with the same id, or just the same name, already exists you choose
*Replace* (the existing set keeps its position and id, so an active set stays
active), *Keep both* (the new set gets the first free name `<name> (n)`) or
*Skip*, for that set or for all remaining conflicts. A file that cannot be
read or holds no set is reported. Nothing takes effect before OK or Apply.

### Color labels

In addition to predefined highlighters sets it is possible to create quick highlight rules
from selected text. These are called color labels. By default, *logsquirl* has 9
color labels enabled. Adding color label to selected text is done either
via context menu or with shortcuts `Ctrl+Shift+1-9`. Any number of 
strings can be marked with a single color label. Also the is `Ctrl+D` shortcut
that applies the next color label to selected text.

To remove color label from selected text either select the text and use 
context menu to set color label to `None` or use `Ctrl+Shift+0` shortcut that
will remove all color labels.

The colors that are used for text highlight can be configured from the color labels
tab of highlighters configuration dialog.

### Value Names

**Naming a value from its Log Line.** Select a value in the main view or a
filtered view -- `EsimState=9`, or just the `9` -- or right-click on it without
selecting anything, and choose *Name this value...* in the context menu. The
value can be a number, a word, an id such as a UUID, or any text you select.
The dialog it opens is laid out as *Add as Predefined Filter...*: what is
added, where it goes, a preview and the buttons. It proposes everything from
the Log Line, and all of it can be changed:

- the **Value**: the value as the key of a row of the Name Table, and beside it
  the name it is shown with, waiting for you to type it. *More rows...* shows
  every row of the Name Table instead, to add and remove rows;
- the **Naming Rule**: a regex of the text around the value, with the value as
  its capture group -- `EsimState=(\d+)` for `EsimState=9`. Hexadecimal
  values (`0x1F`), negative ones (`-5`) and values with a fraction (`3.25`) are
  captured as such, and regex characters in the text around them are escaped.
  A text value is captured up to the separator after it -- `user=([^,]+)` for
  the `alice` of `user=alice, role=admin` -- so that the rule captures the
  other values in the same place, and the new row names exactly the value you
  chose;
- the **Template**: `{name} ({value})`;
- the **Naming Group**: one of your own under *My Naming Groups* or, with the
  Team Folder on, a Team Naming Group under *Team Naming Groups*, or a new one
  of either with *New Naming Group...* and *New Team Naming Group...*, named
  below the choice. A value named into a Team Naming Group is shared with the
  team on OK. The group chosen last is proposed again;
- the **Name Table**: a new one named after the text before the value
  (`EsimState`), or one the Naming Group already has.

The preview shows the message of the Log Line you clicked as it will look,
with the value marked, and warns when the regex does not match it -- OK is
possible all the same. *OK* adds the Naming Rule and the Name Table to the
group, checks the group, and turns *Show Value Names* on in the tab, so the
Log Line shows the name at once.

On a value that a Naming Rule captures already, the context menu offers
*Name 4 in EsimState...* instead, and on a Named Value *Rename EsimState
9...*. Both open the same dialog on that rule's Name Table: the rule, its
group and its table stay as they are, and OK adds the row for the value, or
changes its name, there. On a rule of a Team Naming Group, which is
read-only there, the entry is disabled and says *(Team group, read-only)*. Everything else -- several capture groups, key regexes, CSV
import, sharing -- is done in the *Value Names* dialog described below.

Value Names show the raw values of a Log Line -- an ECU address, an error
code, an ID -- with a name from a table, while the Log File itself is never
changed. A **Naming Rule** says which Log Lines and which values: a regex whose
capture groups are looked up, each in the **Name Table** given for it; a Name
Table lists key regexes with the name each gives a value. Rules and tables are
kept in **Naming Groups**.

```
Naming Rule:  BAP << ECU (0x[0-9A-F]{2}) (0x[0-9A-F]{2})
              group 1 -> Name Table "ECU", group 2 -> Name Table "Function"
Name Table "ECU":  0x0*15 -> Beispiel

BAP << ECU 0x15 0x14 sonstiges  is shown as  BAP << ECU Beispiel(0x15) Sample(0x14) sonstiges
regenbogen 0x15                 is shown as it is: no Naming Rule matches it
```

The main view and the filtered view show Value Names; the Table View shows
the Log Lines as they are. A named value is underlined with fine dots in the
color of the text, and hovering over it tells where its name came from, as in
`0x15 → Beispiel · table ECU · rule BAP ECU · group BAP`.

**Showing and hiding them.** *View → Show Value Names* (`Ctrl+Shift+N`,
`Cmd+Shift+N` on macOS) shows or hides them in the main view and every
filtered view of the current tab, the way *Wrap Text* does; every tab keeps its
own. A tab starts as *Show Value Names on file open* says, in the *View* tab of
*Tools → Preferences...* (see [View](#view) under [Settings](#settings)). With Value Names hidden, or no Naming Group checked,
nothing is looked up, and the views are as fast as without them.

**Search, filters and highlighters** work on the raw text. A match or a
highlight that covers part of a named value covers the whole name shown in its
place; a search for a name finds nothing.

**Selecting and copying.** A double-click on a named value selects the whole
value. *Copy* copies the raw text, and a selection that takes in part of a
named value copies its whole raw value, never half of it. *Copy as shown*, in
the context menu of the view and as *Copy as Shown* in the *Edit* menu,
copies the text as it is shown, with the names.

**Saving.** *Save to file* and *Save selected to file* ask for the file with
the check *With Value Names*: checked, the Log Lines are saved as shown. It is
off at first, and can only be checked while the tab shows Value Names. *Export
as CSV...* always writes the raw values.

**The Value Names submenu.** *Value Names*, in the context menu of the main
view, the filtered view and the table view right after *Highlighters*, and in
the *Tools* menu next to *Highlighters*, switches them:

- *Show Value Names*, the tab's own switch, the same as *View → Show Value
  Names*;
- the Naming Groups, one check each, the Team groups last, after a
  separator;
- *Edit Value Names...*, which opens the *Value Names* dialog.

A Naming Group is switched on or off as a whole: a checked group names with
all its Naming Rules, an unchecked one with none. The checks hold for every
tab and every window at once and are kept across restarts. The submenu lists
the groups as they are when it opens, so a group added, imported or shared by
the team shows without a restart. When two rules name the same text, the one
higher in the *Value Names* dialog wins: the groups in the order of the
submenu, the rules of a group in their order.

**Editing Naming Groups.** *Edit Value Names...* in the submenu, or *Tools →
Value Names...*, opens the *Value Names* dialog. On the left are the Naming Groups,
which can be added, deleted and moved up or down (see
[Predefined filters](#predefined-filters) for the list all three group dialogs
share); every group needs a name of
its own. On the right, for the
selected group, in the order they are filled in:

- **Name Tables**, with the rows of the selected one: a *Key regex*, which has
  to match the whole value, and the *Name* it gives. The first row that matches
  wins; keys ignore case unless *Keys are case-sensitive* is checked. The name
  can use the key's capture groups as `{1}`, `{2}`, ...: the key `0x2([0-9A-F])`
  with the name `Door{1}` shows `0x23` as `Door3(0x23)`. The selected table's
  *Name* field renames it, and the rules using it follow; a new table is called
  *Name Table 1*, *Name Table 2*, ..., with its name field ready for typing.
  Removed, the rules use no table where they used it. A rule only uses the
  tables of its own group. *Used by*, beside *Keys are case-sensitive*, lists
  each rule and capture group that uses the selected table (`State, group 2`);
  clicking one selects that rule.
- **Naming Rules**, each listed with its name and its regex; a rule that one of
  the warnings below names shows a warning sign, with the warning as its
  tooltip. The selected rule has its *Name* and the three steps a rule takes,
  numbered, each with a hint:
  1. **Find:** the regex, with *Test...* beside it to try it in the Regex Lab.
     Each capture group is marked in the field in a color of its own, which
     the Theme sets: the colors also differ in lightness, so they are told
     apart in every Theme.
  2. **Look up:** a row per capture group -- its number and its text, in the
     same color as in the regex -- and its Name Table, chosen from the group's
     tables, or *(none)* to leave it as it is: unnamed groups by their number,
     named groups such as `(?<ecu>...)` by their name. *Edit table* selects the
     chosen table, so that its rows can be edited. *New Name Table...* at the
     end of the choice creates a table named after the capture group
     (`(?<state>\d+)` gives `state`), assigns it and selects it, so that its
     rows can be filled in at once. A regex without capture groups looks up its
     whole match. When the regex changes, a table stays with its capture group:
     a named group renamed keeps it, the whole match's moves to the first
     capture group added, and that of a group removed goes.
  3. **Show as:** the template, which says how a named value is shown:
     `{name}` is the name and `{value}` the raw value; `{name}({value})` unless
     changed. The buttons `{value}` and `{name}` beside it put that placeholder
     at the cursor. Below it, the first value the sample Log Line of the
     preview gives for the rule, and what it becomes (`2 becomes 2 (EXPIRING)`),
     following the sample and the template as they change.

  A rule's name is unique in its group.
- **Preview**: paste a sample Log Line and see it as the group shows it, with
  all its rules, whether the group is checked or not. Below it the dialog warns of what is wrong: a regex or key
  that is not valid, a key already in an earlier row (that row is never used),
  a name using a key group the key does not have, a capture group given a
  table its regex or its group does not have, a line break in a template or a
  name.

*OK* and *Apply* take the changes over for every tab, *Cancel* drops them.

**Name Tables from CSV.** *Import CSV...* reads a CSV file into a new Name
Table named after the file, or, when a table is selected and that is chosen,
replaces the selected table's rows or appends to them. The separator --
comma, semicolon or tab -- is detected and shown; the key and the name
columns are chosen (the first and the second unless changed, never the same
one), and the first line can be marked as a header. A file in UTF-8 or, with
its byte order mark, UTF-16 is read as such; any other is read in the code
page a spreadsheet saves CSV in (Windows' ANSI code page, windows-1252 on
macOS and Linux). Lines starting
with `#` are skipped. When a key is there twice the first wins, and the
warnings name the line. *Export CSV...* writes the selected table's rows,
key first. *Paste* adds the rows copied from a spreadsheet, key then name, to
the selected table.

**Sharing Naming Groups.** Naming Groups are exchanged the same way as filter
groups and highlighter sets. *Export...*, in the *More* menu below the groups,
writes the selected group with its Name Tables, and without its checks, to a
file named `<name>_valuenames.conf` by default; *Import...* reads the Naming
Groups of the selected files, asking *Replace*, *Keep both* or *Skip* when a
group of the same id or name exists
(see [Using highlighters](#using-highlighters)). An imported group arrives
checked. A
Value Names file says in itself that it holds a Naming Group: it is never
imported as a filter group or highlighter set, and their files never as a
Naming Group.

With the Team Folder on, the team's Naming Groups are listed below your own in
the dialog, under *Team Naming Groups*, and last in the *Value Names* submenu,
marked *(Team)*; their checks are yours alone. *Share with team*, in the
*More* menu, publishes a copy of the selected group of your own, *New Team
Naming Group*, behind the arrow beside *New Naming Group*, adds one, and changes to a Team group are published on *OK* or
*Apply*; *Copy to my groups* copies a Team group into your own, and *Delete*
deletes the selected Team group for everyone, after asking. When the Team Folder cannot
publish, the Team groups are shown and previewed but not changed. When someone
else changed the same group meanwhile, you choose *Keep mine*, *Take theirs*
or *Save mine as a copy*, as for filter groups.

### Auto Log Format Detection (Table View)

*logsquirl* can automatically detect the format of a log file and display it
in a structured **table view** with separate columns for each field (timestamp,
level, body, and any custom fields defined by the format).

#### Enabling the feature

Enable auto-detection with *Auto-detect log format (table view)* on the *Log
Formats* tab of *Tools → Preferences...*. The same tab shows a scrollable list of all available format
definitions and provides an "Open Formats Folder..." button to quickly access
the user formats directory. The list's *Source* column tells where each
format comes from: *Built-in* for one shipped with *logsquirl*, *User* for a
file in your formats folder, or the name of the plugin that ships it.

A plugin can ship format definitions of its own; they are available while the
plugin is enabled in Plugin Management, whether or not it is loaded. Formats
are read in the order built-in, then enabled plugins, then your formats
folder, and the later one wins by name: a plugin's format replaces a built-in
one of the same name, and one of yours replaces a plugin's. Should two
enabled plugins ship a format of the same name, the plugin whose id sorts
first wins, and the log says so. A format file of a plugin that cannot be
read is skipped; the plugin still loads, and its card in Plugin Management
shows what was wrong. Plugins are discovered shortly after *logsquirl* has
started, so a file opened before that -- one restored from the last session,
say -- is recognized without the plugins' formats and keeps the format it was
recognized with until it is reloaded.

When enabled, *logsquirl* samples the first lines of each
opened file and matches them against its library of format definitions. If a
format matches, a table-view toggle button appears in the toolbar. Click it
to switch between the classic text view and the table view.

#### The elapsed-time column

When the format has a timestamp field, the table view shows one more column,
**Δt**, right after the timestamp. It holds the time since the nearest earlier
log line that has a timestamp, for example `+0.004s`, `+12.3s`, `+5m02s`,
`+1h05m` or `+2d03h`; a negative value (lines out of time order) keeps its
`-`. Continuation lines such as stack traces are skipped when looking back,
and their own cell is empty, so the line after a trace is compared with the
one before it. The first timestamped line, and a line with no timestamped line
within the 100 lines before it, have an empty cell. Formats without a
timestamp field have no such column. The column is not free: on a
10-million-line file a page of scrolling takes about 5.3 ms instead of 4.7 ms.

#### Format definitions

Format definitions are JSON files compatible with the
[lnav](https://lnav.org/) log format specification. Each file describes one
or more formats with:

- **File type** — `"file-type": "json"` marks a format for log files whose
  lines are JSON objects (NDJSON, Bunyan, Pino). Its fields are the members
  named by the `value` definitions, one column each in that order; a name can
  address a nested member by path (`src/file`). A line that is not a JSON
  object still gets a row, with empty fields, and the text view keeps the raw
  line. No JSON format is shipped, bring your own. A format without it is a
  regex format.
- **Regex patterns** — for regex formats, named capture groups define the fields
  (e.g. `(?<timestamp>...)`, `(?<level>...)`, `(?<body>...)`).
- **Value definitions** — metadata for custom fields (kind, hidden flag,
  identifier flag).
- **Timestamp format** — strftime-style pattern for parsing the timestamp
  field. An epoch timestamp (`%s`) is divided by the format's
  `timestamp-divisor` to get seconds (for example 1000 for milliseconds).
- **Level mapping** — maps format-specific level strings to standard
  severity levels.

*logsquirl* ships with 22 built-in format definitions. Additional user-defined
formats can be placed in the platform data directory:

| Platform  | Path                                                     |
|-----------|----------------------------------------------------------|
| Linux     | `~/.local/share/logsquirl/formats/`                      |
| macOS     | `~/Library/Application Support/logsquirl/formats/`       |
| Windows   | `%APPDATA%/logsquirl/formats/`                           |

A portable *logsquirl* reads them from the `formats` folder beside its
executable instead (see [Installing](#installing)).

Format definitions are read when *logsquirl* starts and again whenever
*Tools → Preferences...* is applied with OK or Apply. A file that is already open keeps the format it
was recognized with; reload it (or reopen it) to have an added or edited
user format picked up. The one exception is a file that was too short to be
recognized: while it has fewer than 50 lines and no format matched them, it
is matched again after each load that brings more lines, so a file opened
with only a header line gets its table view once its first log lines arrive.
Once a format is recognized it stays, and a file whose first 50 lines matched
nothing is not matched again as it grows.

#### Column order

Columns appear in the order their corresponding named capture groups are
defined in the format's regex pattern. This means the table layout matches
the structure of the original log line. If no explicit order can be
determined, columns fall back to alphabetical order. The elapsed-time column
**Δt** follows the timestamp.

#### The header menu and the Column Layout

Right-click a column header for the header menu. It starts with [*Matches
Only*](#matches-only), then *Count values*, which counts the values of that
column's field (not offered for the Δt column, which is no field), then lists
every column with a check mark, the
Δt column among them: uncheck a column to hide it, check it to show it again.
One column always stays shown, so the last checked entry is disabled. Drag a
column header to move the column to another place. *Reset columns* restores
the format's order, shows every column and drops the saved widths, so the
default widths apply again.

Which columns are shown, in which order and how wide is the **Column
Layout**. It is kept per log format in your own settings and applied to every
file that format opens, also after a restart. When a format's columns change
(a field added, removed or renamed), the layout is dropped and the defaults
apply. A layout does not travel with the format, a Team Folder or a plugin: a
plugin that wants a default order declares its fields in that order.

A row is unchanged by its layout: *Copy* copies every cell of the row, hidden
ones included, a row stays a match or a mark when the matched text sits in a
hidden column, *Count values* counts the field of the column clicked wherever
it is placed, and selecting text in a cell works on the shown columns in the
shown order. The *Export as CSV* dialog, in the table view and in the
filtered view, lists the columns in the shown order with the hidden ones
unchecked; check one to export it anyway.

#### Sorting the rows

Click a column header to sort the rows by that column, ascending; click it
again for descending, and a third time for the order of the file again. The
header shows the sort indicator. Fields the format declares `integer` or
`float` sort by their number, the timestamp field by its timestamp, the
**Δt** column by its duration, and every other field by its text, ignoring
case. Rows with the same value keep their order in the file, and rows without
a value in that column, the lines the format does not match among them, come
last in both directions.

The sort reads the column of every line in the background: the header reads
*sorting* with the progress meanwhile, the rows stay as they are, and they
switch to the new order at once when it is done. Click the header again or
press Esc to stop a sort under way and keep the previous order. There is no
limit on the size of the file; the time grows with it.

A row stays its line of the file, sorted or not: the selection, marks,
matches, *Go to Line*, *Go to Timestamp*, QuickFind and the chart's *Show
this line* all land on the same line. `[` and `]` go to the previous and
the next marked row in the order shown, that is up and down the table, and
`{` and `}` to the previous and the next matching row. *Copy*
copies the selected rows in the order shown, and so does the CSV export's
*Selected rows*. A followed file keeps its sort order: appended lines are
placed where they belong, keyed alone, and follow sticks to the last row of
the sorted table. A reload or a truncation sorts the rows again once the file
has loaded. The sort order lives with the tab while it is open: it is not
kept per format or in the session, a new tab of the same format opens in
file order, and it is not part of the Column Layout. Hiding the sorted
column keeps the sort order; the indicator comes back with the column.

#### Matches Only

*Matches Only*, in the *View* menu and in the header menu, narrows the table
to the rows whose line is a match of the current search: a marked line or a
context line has a row only when it is a match. It follows the search as it
runs, as *Auto-refresh* finds matches in a growing file and as another search
replaces it, and it turns itself off when the search is cleared; without a
search there is nothing to narrow to, and it stays off. It composes with the
sort order: Matches Only decides which rows there are, the sort order their
order, and switching either does not touch the other. A row stays its line
of the file: the selection, *Go to Line*, QuickFind, *Copy* and the next and
previous match (and mark) address the lines shown. Matches Only belongs to
the table view of the tab, for as long as the tab is open: it is not kept
per format or in the session, and switching it on from the *View* menu shows
the table view.

#### Search this value in a column

Right-click a cell that shows a value of a field for *Search this value in
<column>* (not offered on the Δt column, or on an empty cell). It appends
`and <column>:"<value>"` to the search pattern as a
[field term](#exploring-log-files), the value escaped when the search line
reads regular expressions, switches the logical combination on if it was off,
and runs the search: the quickest way to narrow a search to the lines whose
field has the value under the cursor. *Add to search* on selected text stays
as it is.

#### Column sizing

Columns are auto-sized by measuring the actual text content of up to 2000
rows using the view's font metrics. This ensures that cell content — including
very long body messages — is never clipped. When the total column width is
narrower than the viewport, the last shown column stretches to fill the
remaining space. A horizontal scrollbar appears automatically when columns
exceed the viewport width. A width you set is part of the Column Layout and
kept for the format.

#### Highlighting in the table view

The table view renders the same highlighting as the main text view:

- **Search matches and marks** — matched/marked rows receive tinted
  backgrounds.
- **Highlighter sets** — the active highlighter set is applied per cell,
  coloring matching text segments with the configured foreground and
  background colors.
- **Color labels** — quick highlight rules are rendered in each cell.
- **QuickFind** — interactive search results are highlighted in real time.

#### Non-matching lines

Lines that do not match the detected format's regex are displayed in the
**body** column with all other columns empty. This ensures no data is lost
in the table view. A Log Line longer than a million characters is not parsed
and shows the same way.

#### Exporting as CSV

Right-click the table and choose **More > Export as CSV...**, or choose
**File > Export as CSV...**, to write the table to a
file for a spreadsheet, pandas and the like. The main text view has no such
entry; the filtered view has one
([Exporting the filtered view as CSV](#exporting-the-filtered-view-as-csv)).
Without a recognized format there is no table view and no export. A dialog
chooses what is written:

- **Rows**: *All rows*, every row the table shows, in its order, or
  *Selected rows*, the selected ones in the order shown. *Selected rows* can
  only be chosen while rows are selected, and is then chosen at first.
- **Columns**: *Line*, the 1-based line number as *Copy with line numbers*
  writes it (unchecked at first), then every column of the table, **Δt**
  included (all checked). At least one column must be checked.
- **Separator**: *Comma*, *Semicolon* or *Tab*.
- **Write column names as the first row**: the header row.

**Export...** then asks for the file, proposing the log file's name with
`.csv` added, and adds `.csv` to a name without it, asking first when a file
of that name exists. The separator and the header row are remembered for the
next export; the rows and columns are not.

Every value is exactly what the table shows, the elapsed time and the raw
text of a non-matching line included. The file is UTF-8 with a byte order
mark, so that Excel reads accented characters correctly when the file is
double-clicked (pandas reads it with `encoding="utf-8-sig"`), and its lines
end with CR LF. A field is quoted with `"` when it holds the separator, a
`"`, or a line break, and a `"` inside it is doubled (RFC 4180). A field
starting with `=`, `+`, `-` or `@`, or with a tab or a carriage return followed
by one of them, is written with an apostrophe before it, so that a spreadsheet
shows it as text instead of running it as a formula; a negative number such as
`-5` gets the apostrophe too. The dialog says so.

The export runs in the background with a progress dialog. Cancelling it, or
a failed write, leaves an existing file as it was and creates no new one.

### Chart Panel

The Chart Panel lets you plot numeric values extracted from log lines using
regex capture groups.  Toggle it from the **View** menu or the toolbar.

#### Format-aware templates

When a log format is auto-detected the Chart Panel shows a
**Templates** button.  Clicking it opens a menu with pre-configured series
that can be added with a single click:

- **Log Level Distribution** — one count-mode series per known log level
  (error, warning, notice, …) with selectable time buckets (1 s, 5 s, 1 min).
- **Message Rate** — count all matching lines over time (per second, 5 s,
  10 s, or minute).
- **Numeric Fields** — extract integer or float fields defined in the
  format as value series.
- **Field Occurrence** — count-mode series for each non-hidden custom field.

All templates automatically configure the X-axis with the format's
timestamp regex and parse format, so you get a time-based chart without
any manual configuration.

The **Add Series (+) dialog** also pre-fills the X-axis timestamp fields
when a format is detected, making manual series creation easier.

Templates work in both **text view and table view** — format detection
feeds the chart panel regardless of which view mode is active.  They
support all built-in and user-defined format definitions.

#### Manual series

You can still create custom series with the **Add Series** (+) button beside the series list, which
opens the *Chart Series* dialog:

- *Name*, shown in the series list above the chart and in the tooltip of a
  point.
- *Regex pattern (Y)* chooses the lines to plot, and *Capture group (Y)* the
  group whose number is the Y value. Capture group 0 counts: every matching
  line adds a point with Y = 1, as does a line whose group holds no number.
- *Color* of the series. A new series is proposed the next color of the
  theme's series palette, ten colors picked to show on the chart in that
  theme, the eleventh series starting again with the first. A series keeps
  its color, the one proposed or the one you chose: switching the theme or
  opening a saved chart under another theme does not change it.

#### Charting a number of a line

Select a number in a line of the main or the filtered view, for example the
`125` of `GET /api took 125 ms`, and choose *Chart this value...* under *More*
in the context menu. It is enabled when the selection is a number and nothing
else: whole or with a fraction, negative or not, not hexadecimal. It opens the
*Chart Series* dialog, which proposes:

- a *Regex pattern (Y)* of the text before the number and any number in its
  place, `took (-?\d+(?:\.\d+)?)`, so that it captures the number in every
  line like the one you clicked; where that text comes earlier in the line,
  the pattern takes more of the line, so that it captures the number you
  selected, with any other number it takes in as any number too: for the `2`
  of `a=1 b=7 a=2`, `(?:-?\d+(?:\.\d+)?) a=(-?\d+(?:\.\d+)?)`, which captures
  the `3` of `a=1 b=8 a=3` as well;
- *Capture group (Y)* 1, the number;
- the word before the number as the *Name*, `took`.

The X axis is set up as for *Add Series*. Edit what you like, and *OK* adds
the series to the chart like any other and opens the chart panel; *Cancel*
leaves the chart panel as it was.

#### The X axis and time buckets

The X axis is the line number unless *X-Axis (custom)* is checked. Then a
second *Pattern* and *Capture group* take the X value from each line. With
*Parse as timestamp* and a *Format* in Qt's date and time tokens (`yyyy`, `MM`,
`dd`, `HH`, `mm`, `ss`, `zzz`, for example `yyyy-MM-dd HH:mm:ss.zzz`) the X value
is a time; without them, a number. A line whose X value cannot be read is left
out. The axis shows the times in UTC.

*Aggregate*, available with *Parse as timestamp*, groups the points into time
buckets of 100 ms, 500 ms, 1, 5, 10 or 30 seconds, or 1 or 5 minutes, and adds
up their Y values. With capture group 0 that is the number of matching lines per
bucket, for example errors per minute:

|Field                |Value                               |
|---------------------|------------------------------------|
|Regex pattern (Y)    |`ERROR`                             |
|Capture group (Y)    |0                                   |
|Pattern (X)          |`^(\d{2}:\d{2}:\d{2})`              |
|Capture group (X)    |1                                   |
|Parse as timestamp   |checked, format `HH:mm:ss`          |
|Aggregate            |1 minute                            |

#### Working with the chart

The mouse wheel zooms in and out around the pointer, dragging with the middle
or the right mouse button moves the view, and *Fit* shows all points again.
Hovering over a point shows its series, its line or time and its value;
clicking a point goes to its line in the log. *Edit Series* and *Remove Series*,
the buttons beside the series list, act on the series chosen in it. `View->Show Filter Frequency` adds one
counting series for every alternative of the current search.

The series of a file, and whether the panel is shown, are kept in the session
with the file and restored with it.

#### Presets

The presets, *Export...* and *Import...* are in the *More* menu (...) beside
the series list. *Save Preset...* keeps the current series under a name, for every file; a preset
of the same name is replaced. *Load Preset...* replaces the series of the chart
with those of a preset, and *Delete Preset...* deletes one without asking.

*Export...* writes the current series to a JSON file and *Import...* adds the
series of such a file to the chart, so a set of series can be shared. The file
is a list of series:

```json
[
  {
    "name": "Errors per minute",
    "color": "#e53935",
    "pattern": "ERROR",
    "captureGroup": 0,
    "visible": true,
    "xPattern": "^(\\d{2}:\\d{2}:\\d{2})",
    "xCaptureGroup": 1,
    "xTimestampFormat": "HH:mm:ss",
    "bucketSizeMs": 60000
  }
]
```

The `x…` fields are the custom X axis and `bucketSizeMs` the bucket in
milliseconds. A field left out takes its default: capture group 1, blue, and
visible; `"matchCase": false` makes the pattern ignore case. An exported file
also gives each series an `id`; an imported series without one gets a new one.

### Browsing changing log files

*logsquirl* can display and search through logs while they are written to
a disk. This might be the case when debugging a running program or
server. The log is automatically updated when it grows, but the
'Auto-refresh' option must be enabled if you want the search results to
be automatically refreshed.

The `'f'` key may be used to follow the end of the file as it grows (a
la `tail -f`).

*logsquirl* detects if new lines have been appended to the file or if the file has
been overwritten. In the former case, search results will be updated as new
matching lines appear in the file. If the file is overwritten, then
search results will be cleared. 

*logsquirl* has two options to distinguish appends from overwrites.
The general and more stable option is to recalculate the hash of the 
indexed part of the file and check if it matches current file on disk. 
This is reliable but can be slow for large files and for slow file systems
(e.g. network shares). The other option is to check hashes for only the 
first and last parts of the file. This usually works quickly 
but can skip over changes in the middle of the file. You can choose your 
preferred option on the *File* tab of *Tools → Preferences...*.

The following file mode requires monitoring of the file system for any changes.
If native monitoring or polling are both disabled in settings, then the 
following file mode is also disabled.

### Merging Log Files

Right-click a tab and choose *Merge...*, or choose *File > Merge Log Files...*
(either offered while at least two files are open), to combine files into one merged tab. The dialog *Merge Log Files* lists
every open file -- standard input, another merged tab and command output
included -- in tab order, all checked. Each row shows a drag grip, the
checkbox, the file's position among the checked files (a dash when it is
unchecked), its name, shortened in the middle when it is long, and below it
its folder -- or for standard input, command output or a merged tab the kind
of source -- and its line count; the file size is on the right. An unchecked
row is dimmed, and the tooltip holds the full name and path. Uncheck the files
to leave out, and put the others in the order they are written in: drag a file
within the list, or select it and use the arrow buttons below the list
(*Move Up* and *Move Down*) or `Alt+Up` and `Alt+Down`. *Drop duplicate lines*
(off by default) leaves out a line identical to one already written, from any
of the files. The button names the count, for example *Merge 3 Log Files*, and
is enabled while at least two files are checked; next to it the dialog shows
the total line count and size of the checked files. It opens the merged tab,
named "Merged" or "Merged (dedup)". The sources are written one after the
other, in the order of the dialog; lines are not sorted by time. The dialog
remembers nothing: it opens in the current tab order every time.

Dropping two or more files at once on the window or on the Dashboard opens the
same dialog, with a choice at the top. *Merge*, preselected, makes one merged
tab in the order of the list: the dropped files come first, checked and marked
*New*, in the order the drop delivered them, followed by the files already open,
unchecked, so they can be added. *Also open the Log Files separately* (off by
default) opens each dropped file in its own tab next to the merged tab.
*Open separately* opens every dropped file in its own tab, as a drop does
without the dialog; the list and the options are hidden while it is chosen, and
the button reads, for example, *Open 3 Tabs*. *Cancel* or `Escape` opens
nothing. A drop of a single file opens it directly, and a dropped folder is
handled as before. A dropped compressed file or archive is never offered for
the merge: it opens in its own tab as before, and the dialog appears only when
at least two other files came with it. The dialog is offered while *Offer to merge when several Log
Files are dropped* is checked on the *File* tab of *Tools → Preferences...* (it
is by default); unchecked, a drop of several files opens each in its own tab.
The dropped files are counted when they are opened, so the dialog shows their
size but no line count.

The merged tab follows its sources. When a source changes, the merged file is
rebuilt after a short pause (300 ms) and the tab reloads. The rebuild always
starts from what the sources contain at that moment: if a source is truncated
or overwritten, its old lines disappear from the merged tab and the lines of
the other sources stay. A source that is deleted contributes nothing until it
exists again and changes. The merged file is a temporary file, removed when
its tab or the window closes; it is not restored with the session.

### Tabs

Every file opens in a tab of its own. Its context menu closes it, the others,
those to its left or right, or all, copies the file's full path and opens its
folder. *Rename Tab...* gives the tab a name of your own instead of the file name;
the name belongs to the file's path and comes back whenever that file is opened,
until *Reset Tab Name*. The tab of a file that exists only while *logsquirl*
runs -- standard input, a command's output, a merged tab, a data source, the
clipboard -- keeps its name until it closes. The icon of a tab shows when its
file has new lines, and when those lines hold new matches.

`Ctrl+Tab` and `Ctrl+Shift+Tab` (or `Ctrl+PgDown` and `Ctrl+PgUp`) go to the
next and the previous tab, `Ctrl+1` to `Ctrl+8` to the first eight and `Ctrl+9`
to the last, and `Ctrl+W` closes the current one.

### Tab groups

Open tabs can be organized into named, colored groups. Right-click a tab and
choose `Add to Group` to put it into an existing group or into a `New Group...`
(you are asked for a name and a color). A grouped tab shows a colored bullet
before its name and its text is tinted in the group's color. `Remove from Group`
takes a tab out again. For a grouped tab the context menu also has a `Group:`
submenu with `Rename Group...`, `Change Group Color...`, `Close All in Group`
and `Ungroup All`.

`Tools->Manage Tab Groups...` opens a dialog listing the groups with their
color, name and number of tabs, to rename, recolor or delete them without going
through a tab. Group membership is remembered by the file's path and restored
with the session; the tab of a file that exists only while *logsquirl* runs
stays in its group until it closes.

### Session files

*logsquirl* restores the files of every window on the next start by itself
(see [Session options](#session-options)). A window's session can also be kept
in a file of its own, to come back to an investigation later or to hand it to
a colleague.

`File->Save Session As...` writes the current window's session to a file with
the extension `.logsquirl-session` (its content is JSON). It holds:

- the open files in tab order, and which tab was in front;
- each tab's view state: the splitter position, its searches -- every kept
  search with its pattern and buttons, and which one is current --, `follow`
  mode, the marked lines, the charts, the line the view stands on and the
  filters checked in the [Filters Panel](#filters-panel);
- the custom tab names and the [tab groups](#tab-groups) (name and color) of
  these files;
- for a file opened from an archive, the archive and the member taken from it.

It does not hold the window's size and position or the sidebar width, which
depend on the screen, nor the search results, which are searched again once
the file has loaded, nor the search limits. A file that exists only while *logsquirl* runs -- standard input, a
merged tab, text pasted from the clipboard, a file downloaded from a URL, the
output of a converter plugin or a data source -- is not written.

`File->Open Session...` opens a session file in a **new window**: the files in
their saved order, the saved tab in front, each with its view state, tab name
and group. A file from an archive is decompressed again. A group with the same
name as one you already have is that group and keeps its color; any other is
created. A file that is missing, or already open in another window, is left
out (it stays where it is open), and a notice names it; the others open. When
none of them can be opened, only the notice is shown. A file that is not a
session file, or one saved by a newer *logsquirl*, is refused with a message
and no window opens.

Every file is stored with its absolute path and with its path relative to the
folder of the session file. Opening tries the absolute path first, then the
relative one. So a folder holding the logs and the session file beside or above
them can be moved, or zipped and unpacked on another machine, and still opens.

Both entries have no key by default; one can be given in the shortcut settings,
and both are in the Command Palette.

### Filters Panel

The Filters Panel is a right sidebar dock that provides quick access to filters
and the Scratchpad. It contains two tabs:

*   **Filters tab** -- checks Predefined Filters to search the tab in front
    with. Each tab keeps its own checks: a tab brought to the front shows the
    filters checked in it, and switching runs no search; a new tab and the
    Dashboard show none. The checks are saved with the Session and come back
    with their tab after a restart, without running its search again; a check
    whose filter is gone is dropped, and one of a plugin's or a Team group is
    checked again once the plugins have loaded and the Team Folder has synced.
    Toggling a filter changes the Search Line of the tab in front. The
    Filter Groups are listed under the headings of the *Predefined Filters*
    dialog: *My Filter Groups*, *Team Filter Groups* and *Plugin Filter
    Groups*, in that order. A heading without groups is left out, has no
    check of its own and can be collapsed like a group.
    A Filter Group opens collapsed unless one of its filters is checked, in
    a newly opened Log File and in every tab after a restart; checking a
    filter in a collapsed group expands it, unchecking collapses nothing.
    What you expand or collapse stays so in its tab while LogSquirl runs: a
    tab brought to the front shows its groups as you left them, and a change
    to the filter list keeps them. It is not saved; the Dashboard has no
    state of its own.
*   **Scratchpad tab** -- the same Scratchpad tool described below, accessible
    from the sidebar for convenience.

Docked, the sidebar has no title row: its tabs start at the top, and two
buttons right of the tabs float it (*Float*) and close it (*Close*). When
the tabs do not fit, the tab bar scrolls them with its arrows, which stay
before the two buttons. Floating, the sidebar is a window with the title
*Sidebar*: drag it by its title onto the left or the right of the main
window to dock it there, or click the same button, now named *Dock*, or
double-click its title to dock it where it was. Closing it unchecks
*View > Sidebar* and the toolbar button, and it opens again at the width it
had.

The Naming Groups of Value Names are switched in the *Value Names* submenu of
the context menu and the *Tools* menu (see [Value Names](#value-names)).

A search box above the Filters tab's list narrows it to the groups and
entries whose name or pattern contains the text, and leaves out a heading
whose groups it all hides; it only changes what is listed, so the filters it
hides keep their checks and come back checked when the search is cleared.
While searching, every group listed is expanded; clearing the search brings
back what was expanded before.
*Uncheck All*, below the list, unchecks every filter checked in the tab in
front: those the search hides, those in collapsed groups, and those of
plugin and Team groups that have not loaded yet. It runs one
search of the tab in front, with no filters, and changes no other tab; it is
disabled while nothing is checked, and on the Dashboard. To check every
filter of a group, use the group's own check. *Edit...*, at the right, opens
the *Predefined Filters* dialog.

*Show only this*, in the context menu of a filter, checks only that one and unchecks every other, in every group, the ones the search
hides included; on a Filter Group, it checks only that group's filters. A
double-click on a filter or a group does the same, and their tool tips
say so; on a heading, neither does anything. *Restore previous selection*, in
the same context menu, brings back the checks as they were before the last
*Show only this* or *Uncheck All*, once, and searches with them; it is
disabled when there is nothing to restore.
Bringing another tab to the front forgets what could be restored.

*Hide from sidebar*, in the context menu of a Filter Group, moves the whole
group to a heading *Hidden (n)* at the bottom of the Filters tab, collapsed;
the heading is there only while a group is hidden. *Show in sidebar*, in the
context menu of a hidden group, puts it back in its usual place. Your own,
Team and plugin groups can all be hidden. Hiding is a setting of yours on
this computer: it changes neither the group nor its Team Folder file nor the
plugin, and nobody else of the Team sees it; a hidden group that is gone is
forgotten. A hidden group keeps its checks in every tab and runs no search;
when one of its filters is checked in the tab in front, the *Hidden*
heading is expanded. *Uncheck All* and the search box take in the hidden
groups too, which the search lists under *Hidden*. The *Predefined Filters*
dialog lists every group, hidden or not.

The Filters Panel can be toggled using the filter icon in the toolbar.

### Scratchpad

Sometimes in log files there are text in base64 encoding, unformatted
xml/json, etc. For such cases *logsquirl* provides Scratchpad tool. Text can
be copied to this window and transformed to human-readable form.
*Send to scratchpad* and *Replace scratchpad* in the context menu either add
the selected text to the current scratchpad tab or replace its content with it. There are shortcuts `Ctrl+Z` and `Ctrl+Shift+Z` for these actions.

New tabs can be opened in Scratchpad using the `Ctrl+N` hotkey.

The buttons above the text transform the selected text, or all of it when
nothing is selected: `From base64`, `To base64`, `From hex`, `To hex`,
`Decode url`, `Decode JWT`, `Format json` and `Format xml`. The result replaces
the text and is copied to the clipboard, which a tooltip at the button confirms;
a transformation that gives nothing leaves the text as it is and says
`Empty transformation` there instead. `Format json` starts at
the first `{` or `[`, so a JSON object can be formatted straight from a log
line; text that is not valid XML stays unchanged.

Beside the text, and updated as you type or select, the Scratchpad shows the
same text read as numbers: `CRC32 hex` and `CRC32 dec` (its checksum),
`File time` (a Windows FILETIME as a UTC date), `Dec->Hex`, `Hex->Dec`, and
`Time`, which reads Unix seconds as a date in the time zone chosen below it.
The splitter between the text and these fields gives either side more width;
the fields never get narrower than their rows need, and every Scratchpad tab
keeps the splitter where it was last left until LogSquirl is closed.

#### JWT token decoder

The Scratchpad includes a JWT (JSON Web Token) decoder. `Decode JWT` finds the
token in the text, so a whole log line such as
`Authorization: Bearer eyJhbGciOi…` can be pasted as it is; it takes the first
token it finds, looking line by line. It decodes the Base64URL-encoded header
and payload, formats the JSON with indentation, and annotates epoch timestamp
fields (`iat`, `exp`, `nbf`, `auth_time`) with human-readable UTC dates, as in
`"exp": 1705316222  // 2024-01-15T10:57:02Z`. The signature follows as hex
bytes.

## The menu bar

Most of the menu bar is described where its feature is explained; this is the
whole list, with what the entries not explained elsewhere do.

The menus are ordered by task: the file in **File**, the lines in **Edit**,
what the window shows in **View**, settings and dialogs in **Tools**.

- **File**: `New Window`, `Open...`, `Open from Clipboard`,
  `Open Command Output...` (see [Command output](#command-output)) and
  `Open from URL...` (see [Opening files](#opening-files)), `Open Recent`
  with `Clear List`, `Open Session...` and `Save Session As...` (see
  [Session files](#session-files)), then what is done with the current file:
  `Copy Full Path` (of the current file to the clipboard),
  `Open Containing Folder`, `Open in Editor` (in the default editor of the
  system) and `Clear File...`, which asks first and then empties the file on
  disk; this cannot be undone. Then `Merge Log Files...` (see
  [Merging Log Files](#merging-log-files); enabled while at least two files
  are open) and `Export as CSV...`, which exports the current tab as its
  context menu's entry does: the filtered view's lines when the filtered view
  had the focus last, else the table view's rows (see
  [Exporting as CSV](#exporting-as-csv); enabled while the current file has a
  recognized format). Then `Close`, `Close All` and `Exit`.
- **Edit**: `Copy`, `Copy as Shown` (see [Value Names](#value-names)),
  `Select All`, `Find...` (the QuickFind bar), `Go to Line...` and
  `Go to Timestamp...`, and the search limits
  `Set Search Limits to Time Range...` and
  `Set Search Limits Around Current Line...` (see
  [Search limits by time](#search-limits-by-time)).
- **View**: `Opened Files` (see
  [Switching between opened files](#switching-between-opened-files)), then
  the sidebar and the panels: `Sidebar` (checked while the sidebar shows;
  the toolbar's sidebar button is the same entry), `Filters Panel`, `Scratchpad` (see
  [Scratchpad](#scratchpad)), `Chart Panel` (see
  [Chart Panel](#chart-panel)) and `Show Filter Frequency`, which charts how
  often the current search matched, one series for every alternative of the
  search pattern (it does nothing while the search line is empty). Then
  `Matches Overview`, `Line Numbers in Main View`,
  `Line Numbers in Filtered View`, `Wrap Text`, `Show Value Names` (see
  [Value Names](#value-names)), `Matches Only`, the `Encoding` submenu (see
  [Encodings](#encodings)), `Follow File` and `Reload`.
- **Tools**: the `Highlighters` submenu, with the list of highlighter sets to
  activate and `Configure Highlighters...` (see
  [Using highlighters](#using-highlighters)), the `Value Names` submenu (see
  [Value Names](#value-names)), `Predefined Filters...`,
  `Import Chipmunk Filters...`, `Value Names...` (see
  [Value Names](#value-names)), `Regex Lab...` (see [Regex Lab](#regex-lab)),
  `Manage Tab Groups...` (see [Tab groups](#tab-groups)) and
  `Command Palette...` (`Ctrl+Shift+P`, `Cmd+Shift+P` on macOS), which lists
  every enabled menu command: type to filter, `Enter` runs the selected one.
  The key can be changed in the shortcut settings. Then `Preferences...`
  (see [Settings](#settings); on macOS it is in the application menu).
- **Favorites**: `Add to Favorites` and `Remove from Favorites...`, followed by
  the favorite files, which open when chosen.
- **Plugins**: the `Data Sources` submenu, the items plugins add and
  `Plugin Management...` (see [Plugins](#plugins)).
- **Help**: `Documentation...` (this guide), `LogSquirl on GitHub` (opens the
  project's page on GitHub), `What's New in <YY.MM>...`, named with the month
  of the running version, for example `What's New in 26.12...` (opens that
  month's release page on the LogSquirl website; a build of your own opens
  the list of all releases on GitHub), `Report Issue...` (opens a bug report
  on GitHub), `Generate Crash Dump` (after a confirmation, shuts
  *logsquirl* down and produces a diagnostic crash dump, see
  [Crash reporting](#crash-reporting)), `About Qt` and `About`.

The toolbar has the buttons `Open`, `Reload`, `Follow File` and
`Add to Favorites`, the information about the current file (size, modification
date, encoding and the line number of the selection), `Stop` to stop a running
load, and a button that shows or hides the sidebar.

## Plugins

Plugins extend *logsquirl*. There are three kinds: *data source* plugins stream
log lines into a tab, *converter* plugins turn a file format into plain text
before it is shown, and *UI extension* plugins add menu items, status bar
widgets or panels. How to write one is described in the
[Plugin SDK guide](https://github.com/64x-lunicorn/LogSquirl/blob/master/docs/plugin-sdk.md).

A file a converter plugin turns into text is opened from a temporary copy of
that text. It is not restored with the session; the recent files keep the file
you opened, which is converted again when you open it from there. The
conversion runs in the background: the window stays usable, and one that takes
a while shows a progress dialog beside the window, named after the file and
the plugin, with a *Cancel* button. A plugin converts one file at a time, so
a second file for the same plugin waits its turn; files for different plugins
convert at the same time. A cancelled conversion opens no tab, and a failed
one tells you which plugin could not convert which file. Any plugin that
offers a converter converts, whatever its kind. A converter is chosen by the
file's extension; for a file whose extension no converter lists -- a `.log`,
a `.bin` or a capture without an extension --, a converter can also claim the
file by its first bytes, and the first one, by plugin id, that does converts
it. When two converters list the same extension, the one with the smallest
plugin id converts the file.

`Plugins->Plugin Management...` opens the Plugin Management dialog. It lists the
plugins in the catalog and the ones installed on your machine under the tabs
*All*, *Installed* and *Updates*, and can be searched. Each plugin offers
*Install* (or *Update*) and *Enable* or *Disable*; an installed plugin also has
*Configure...*, which opens the plugin's own settings and works only while the
plugin is enabled and has settings. With *Auto-load enabled
plugins on startup* the enabled plugins are loaded when *logsquirl* starts, and
*Plugin Folder* opens the user plugin directory. The catalog
is fetched when the dialog opens; if that fails, the error is shown in the
status line at the bottom. A plugin is installed from the catalog only when
its catalog entry carries a SHA-256 checksum the download matches and its
addresses are https; one that fails either is listed as not installable,
with the reason. On the first start the plugins found are enabled once; from
then on a plugin that appears in a plugin folder is listed but not loaded until
you enable it, and disabling every plugin leaves them all disabled. A plugin
built against a newer Qt than the one *logsquirl* runs on, or another Qt major
version, is not loaded, and its card says why. Menu items that a UI extension plugin adds appear
in the `Plugins` menu, above `Plugin Management...`. A UI extension plugin can
also go to a line of the tab in front -- it is selected and scrolled into view
as with *Go to Line* -- and read the lines you selected there; a selection
within a line counts as the whole line.

The official plugins are [Android Logcat](https://github.com/64x-lunicorn/LogSquirl-Logcat),
which streams logcat output from devices connected through ADB, and
[Serial Monitor](https://github.com/64x-lunicorn/LogSquirl-Serial), which shows
the output of serial ports. Both are in the catalog.

A plugin is a folder with a `plugin.json` manifest and a shared library.
*Install* and *Update* put a plugin from the catalog into the user plugin
directory, the one *Plugin Folder* opens. One that is not in the catalog is
installed by copying its folder there and restarting *logsquirl*:

| Platform  | Path                                                     |
|-----------|----------------------------------------------------------|
| Linux     | `~/.local/share/logsquirl/plugins/`                      |
| macOS     | `~/Library/Application Support/logsquirl/plugins/`       |
| Windows   | `%APPDATA%/logsquirl/plugins/`                           |

Plugins that come with *logsquirl* itself sit in the application folder
(`Contents/PlugIns` in the macOS app, the `plugins` folder next to the program
elsewhere) and are never changed. Updating one from the catalog puts the new
version into the user plugin directory, and a plugin there is used instead of
the one with the same id in the application folder. To go back to the version
that came with *logsquirl*, delete the plugin's folder in the user plugin
directory and restart *logsquirl*.

A portable *logsquirl* has one plugin folder, `plugins` beside its executable:
it holds the plugins it came with and is its user plugin directory too, so
*Install* and *Update* put plugins there, and an update replaces the copy it
came with.

`Plugins` → `Data Sources` lists the installed data source plugins. Choosing one loads
the plugin if needed and starts it; the stream opens as a new tab in the window
you chose it in. Without a data source plugin the menu says
"(no data source plugins)".

## Settings

*Tools → Preferences...* (on macOS, the entry is in the application menu)
opens the settings. Its tabs are *General*, *Search*,
*View*, *File*, *File Associations*, *Shortcuts*, *Advanced*, *Team Folder* and
*Log Formats*; a tab whose content is taller than the dialog scrolls. *OK* and
*Apply* take the changes over, *Cancel* drops them.

### General

#### Session options

*   Load last session -- if enabled, *logsquirl* will reopen files that were
    opened when *logsquirl* was closed. Each file gets back its view state as
    a [session file](#session-files) keeps it: its searches, marked lines,
    `follow` mode and the filters checked in the Filters Panel.
*   Follow file on load -- if enabled, *logsquirl* will enter `follow` mode
    for for all new opened files.
*   Minimize to tray -- if enabled, *logsquirl* will minimize to tray instead
    of closing main window. Use tray icon context menu of `File->Exit`
    to exit application. This option is not available on Mac OS.
*   Show splash screen on startup -- if enabled, a splash screen with the
    application icon and version is shown while *logsquirl* starts.
*   Show dashboard on startup -- if enabled, the [Dashboard](#the-dashboard)
    is the first tab.
*   Confirm before closing tabs -- if enabled, closing one tab or several asks
    first. The question has a "Don't ask again" box; this option turns it back
    on.
*   Enable multiple windows -- if enabled *logsquirl* will allow opening
    more than one main window using `File->New Window`. In this mode last
    closed windows will be saved to open session on next *logsquirl* start.
    When exiting *logsquirl* using `File->Exit` all windows are saved and
    will be reopened.

#### Version checking options

If version checking is enabled then *logsquirl* will try to grab a version
information file from the GitHub repository and see if a new version has been released
once per week.

Stable builds will check if a new stable version is available and pop a dialogue about it.
Testing builds will check for new testing versions.

There is also an opt-in beta update channel. When "Check for beta updates" is enabled,
*logsquirl* checks for beta versions on every startup (bypassing the 7-day interval)
and shows notifications with a "(Beta)" label.

The Windows installer can turn the check off for the whole installation: untick the
component "Check for updates automatically". It leaves an empty file named
`logsquirl_no_update_check` beside the executable, and while that file is there the check
stays off and "Check for new version" is greyed out. Any other installation can be set up
the same way by creating that file. A silent install (`/S`) leaves the file as it finds it,
so an opt-out an administrator created survives silent upgrades. What the check sends is described in the
[privacy policy](https://github.com/64x-lunicorn/LogSquirl/blob/master/PRIVACY.md).

### Search

The *Search* tab holds every setting of Search, QuickFind and indexing.

#### Search options

Determines which type of regular expression *logsquirl* will use when
filtering lines for the bottom window, and when using QuickFind.

*   Extended Regexp. The default, uses regular expressions similar to
    those used by Perl
*   Fixed Strings. Searches for the text exactly as it is written, no
    character is special

If incremental quickfind is selected, *logsquirl* will automatically restart
quickfind search when the search pattern changes.

Turning on highlight of matched text will cause the text that matched the
search pattern to be highlighted in both main view and filtered view.
Enabling color variation will cause the highlight color of different strings
that match the same pattern be slightly different.

Search size history controls the number of patterns that are saved for autocompletion
in the search input box.

Turning on option to run search on add or replace pattern will cause *logsquirl* to
immediately perform search when pattern is update from context menu.

*Context lines around matches* sets the number of [breadcrumbs](#breadcrumbs)
shown before and after each match (5 by default, 0 turns them off).

#### Indexing and search

These options refer to the customization of performance related settings.

*Regular expressions engine* chooses between Vectorscan, the default and the
fastest, and Qt's engine, which understands every pattern, lookahead included,
but is slower. Even with Vectorscan, a pattern it cannot handle is searched
with Qt's engine.

If parallel search is enabled, *logsquirl* will try to use several CPU cores
for regular expression matching. This does not work with quickfind.

*logsquirl* has several strategies for regular expression search based on file 
encoding. By default, it is optimized for files with UTF8 or single-byte
encodings. If most of the files are in multi-byte encodings then enabling
search optimization for non-latin encodings could improve performance.

#### Caching

If search results cache is enabled, *logsquirl* will store numbers of lines
that matched the search pattern in its memory. Repeating searches for the same
pattern will not go through all files but will use cached line numbers
instead.

### View

#### Font

The font used to display the log file. A clear, monospace font (like the
free, open source, [DejaVu Mono](http://www.dejavu-fonts.org) for
example, is recommended.

Font antialiasing can be forced if auto-detected options result in low-quality
text rendering.

Font size can be changed from either main or filtered view using `Ctrl+Mouse wheel`
to zoom in/out.

#### ANSI color sequences

Some log files contain ANSI color codes to be displayed by terminals with
color support: the output of `ls --color`, of a test runner or of a colored
logger. *ANSI color sequences*, in the *Text* group, says what *logsquirl*
does with them:

- *Show as text* (the default) shows the escape sequences as characters, as
  the file holds them.
- *Hide* removes them from every line: the main and the filtered view show the
  text without them, and Search, QuickFind, selection and copy work on that
  text.
- *Show colors* removes them as *Hide* does and paints the lines in the colors
  they ask for, in the main and the filtered view. Foreground and background
  colors are shown (the 16 basic colors, the 256-color palette and truecolor);
  bold, underline and the other attributes are not. Each line starts in its
  own colors. The 16 basic colors are the Theme's: Smyck and Smyck Light use
  the SMYCK scheme's, the other Themes xterm's, and a foreground too faint to
  read on its background is moved toward the Theme's text color. Text with
  only a background color, where the Theme's text color is too faint to read
  on it, is moved toward black or white instead. Highlighters, the search
  highlight, Color Labels, QuickFind and the selection paint over the ANSI
  colors. Search, QuickFind, selection and copy work exactly as under
  *Hide*, and switching between the two reloads nothing and runs no search
  again. The table view shows the text as under *Hide*, without ANSI colors.

*Hide* and *Show colors* make regular expression search slower: every line is
read without its sequences first.

#### Style

The theme *logsquirl* is drawn in. Choosing one applies it at once, in every
open window:

- **Light** and **Dark**, the two everyday themes.
- **High Contrast**, for maximum contrast: pure colors, thick borders, yellow
  for selection and focus.
- **Smyck**, a dark theme in the colors of the
  [SMYCK terminal color scheme](https://color.smyck.org/).
- **Smyck Light**, the same scheme on light surfaces, with the same color
  labels as Smyck.
- **System**, which becomes Light or Dark from the operating system's color
  scheme and follows it while *logsquirl* runs.

Icons follow the theme, dark or light. The colors of the nine color labels
follow it too: a color label you have not picked a color for yourself takes the
colors of the theme you choose, and keeps them when you choose another.

A theme can be extended with a stylesheet of your own: put a `.qss` file named
after the theme (`fusion-light.qss`, `dark.qss`, `high-contrast.qss`,
`smyck.qss` or `smyck-light.qss`) into the `themes` directory of the
configuration directory (`~/.config/logsquirl` on Linux,
`~/Library/Preferences/logsquirl` on macOS, `%LOCALAPPDATA%\logsquirl` on
Windows, the executable's folder for a portable *logsquirl*), and it is
appended to the theme's stylesheet.

#### Language

*logsquirl* is translated into English, German (Deutsch), Spanish (Español),
French (Français), Brazilian Portuguese (Português (Brasil)), European
Portuguese (Português (Portugal)), Ukrainian (Українська), Simplified Chinese
(中文 (简体)) and Traditional Chinese (中文 (繁體)). Choose the language under
*Language* on the *View* tab of *Tools → Preferences...*. When you press OK or Apply with another language,
*logsquirl* tells you that it needs to be restarted to apply the change, so
restart it to have every part of the interface in the new language.

#### High DPI

Options in this group can be used in case *logsquirl* window looks 
bad on High DPI monitors. Usually, Qt detects the correct settings.
However, these options may be useful, especially for non-integer
scale factors manual overrides.

#### Scrolling

With *Enable fast scrolling with Alt key*, on by default, the mouse wheel
scrolls *Fast scroll multiplier* times (5) as far while `Alt` is held.

### File

#### File change monitoring

If file change monitoring is enabled, *logsquirl* will use facilities
provided by the operating system to reload the file when data is changed on the
disk.

Sometimes this kind of monitoring is unreliable on
network shares or directories mounted via sftp. In that case, polling can
be enabled to make *logsquirl* check for changes, every 2000 ms by default
(*Polling interval*). Monitoring is on by default; polling only on Windows.

*logsquirl* tries to detect if the file was changed in the already indexed
area. This mechanism involves hash recalculation and can be slow for
large files and network filesystems. If fast modification detection
is enabled *logsquirl* will check hash for the first and last parts of
changed files. This is faster but can skip over changes in the middle of
the file. This feature should be used with caution.

It is possible to enable follow file mode by scrolling past the end of file.
This behavior can be disabled.

#### Drag and drop

*Offer to merge when several Log Files are dropped*, on by default: a drop of
two or more files on the window or on the Dashboard opens the *Merge Log
Files* dialog, which offers to merge them or to open them separately (see
[Merging Log Files](#merging-log-files)). Unchecked, each of the dropped files
opens in its own tab without the dialog. It has no effect on *Merge...* and
*File > Merge Log Files...*.

#### Encoding

*logsquirl* tries to detect file encoding automatically. If encoding detection
is not required then it is possible to specify the encoding that will be
used for all new opened files.

#### Archives

If extract archives is selected then *logsquirl* will detect if opened file
is of one of supported archives type or a single compressed file and
will ask user permission to extract archives content to a temporary folder.

If you do not want *logsquirl* to ask for permission, check 
"extract archives without confirmation" option.

*Decompress at most (MB)* bounds how far a compressed file, or an archive as
a whole, is decompressed: 16384 MB (16 GiB) by default. A file that would
expand past the bound is not opened, and *logsquirl* tells you so; raise it
here if one of your log files is larger than that. The bound keeps a small
file crafted to expand a thousandfold and more from filling the disk.

#### File download

By default, *logsquirl* will not download files using HTTPS if certificates
can't be checked. In some development environments self-signed 
certificates are used. In this case, *logsquirl* can be instructed to ignore
SSL errors.

### File Associations

The *File Associations* page chooses the file types LogSquirl opens when you
double-click a file of them. It lists them in two groups: *Log files* (`.log`;
Android Logcat traces `.adb` and `.adb0` to `.adb9`) and *More (optional)*
(`.out` and `.err`, `.trace`, `.txt`). Each type shows where it stands:

- *Default*: LogSquirl opens it.
- *Registered*: LogSquirl is offered under *Open with*, but another
  application opens it.
- *Not confirmed* (Windows only): you applied LogSquirl for it, but another
  application opens it until you choose LogSquirl on the *Default apps* page.
- *Not registered*: LogSquirl is not offered for it.

A type is checked where LogSquirl is its default, or not confirmed yet.
*Apply* or *OK* makes LogSquirl the default for every checked type and gives
back every type you unchecked. A check you changed stays as you set it while
the page follows the states, until you apply. Giving a type back only removes what LogSquirl set; it does not
choose another application, so the desktop's own choice opens it again.

On the first start, once the main window shows, LogSquirl asks *Make
LogSquirl the default app* with the same list: `.log` and the Android Logcat
traces are checked, and so is every type LogSquirl already opens, for example
one chosen in the Windows installer. *Apply* applies the choice as the page
does, *Later* asks again at the next start, and *Don't ask again* never asks
again; the page stays where it is either way. The question does not appear
where LogSquirl cannot choose the file types it opens (an AppImage), when
LogSquirl already opens `.log` and the Logcat traces, after you applied a
choice on the page, or when LogSquirl starts to open a file, from the command
line or by a double-click.

LogSquirl remembers the types you chose on the page or in that question;
until you choose, the types it opens when it first looks count as chosen, for
example those of the Windows installer. At every start it compares them with
what the system says. When a chosen type that opened in LogSquirl since you
chose it no longer does, because another application or a Windows update
took it over, a hint in the status bar names it: *Restore* makes LogSquirl
its default again (on Windows through the *Default apps* page), and *Dismiss*
stops the hint for that loss until you apply a choice again. A type you
unchecked never counts, and neither does one LogSquirl never opened, such as
one you applied on Windows but never chose LogSquirl for on the *Default
apps* page. When the portable build on Windows was moved, the hint says that
the associations point at its old location, and *Restore* points them at the
new one.

LogSquirl does not learn what you chose in the Windows installer, only what
opens in LogSquirl when it first starts. A type you checked there that
another application opens by then, because you had chosen that application
in Windows before or it took the type over before the first start, does not
count as chosen, and no hint names it.

On Linux, the deb and rpm packages offer LogSquirl for these types, and the
page makes it the default with `xdg-mime default`, for your user only. An
AppImage cannot register file types, so there the page is disabled and says
why; so it is when LogSquirl's desktop entry or `xdg-mime` (from
`xdg-utils`) is missing.

On Windows, in the installed and in the portable build, *Apply* registers
LogSquirl for the checked types for your user only, so it needs no
administrator: the same file types the installer registers, with the document
icon, opened by the LogSquirl you run. Windows does not let an application make
itself the default, so LogSquirl then opens the *Default apps* page of the
Windows settings, where you choose LogSquirl for each file type; the page says
so before you apply. Until you do, a type shows as *Not confirmed* and stays
checked, and once you did, as *Default*. Unchecking a type, confirmed or not,
removes your user's registration; what
the installer registered for every user of the computer stays, and if
LogSquirl still opens the type then, the page says so and you choose another
app on the *Default apps* page. In the portable build the page warns that the
associations stop working if you move LogSquirl: they point at the
executable where it was when you applied them.

On Windows, the page also has the check box *Offer Open with LogSquirl in the
context menu of every file*. Checked, right-clicking any file in Explorer
offers *Open with LogSquirl* (on Windows 11 under *Show more options*), which
opens the file as a double-click on a `.log` file would, also for rotated logs
like `app.log.1`. *Apply* adds or removes the entry for your user, in the
installed and in the portable build. Where the installer added it for every
user, unchecking does not remove it: it hides it for your user only, and the
other users of the computer keep it.

On macOS, the page makes LogSquirl the default for the content type of each
type: the system's log type for `.log`, LogSquirl's own *Android Logcat
trace* for `.adb0` to `.adb9`, and plain text for `.txt`. macOS keeps calling
`.adb` Ada source, so for the Logcat traces the page makes LogSquirl the
default for Ada source too, and the type shows as *Default* only while both
open in LogSquirl: every Ada source file then opens in LogSquirl. macOS asks
you to confirm every change in a dialog of its own, so the states follow once
you answered; a change you decline leaves the type as it was. macOS cannot
take a default away, only give it to another application: unchecking a type
gives each of its content types back to the application that opened it
before LogSquirl took it, which macOS asks you to confirm too. LogSquirl keeps
those applications with its settings, beside the executable for a portable
run. If LogSquirl
does not know that application, because you made LogSquirl the default in the
Finder or that application is gone, the page says so; choose another one in
the Finder with *Get Info*, *Open with* and *Change All...*. The page is
available in LogSquirl.app only, not in a run of the executable outside it.

### Advanced options

In case there is an issue with *logsquirl*, logging can be enabled with
a desired level of verbosity. Log files are saved to the `logs` folder of the
application data, readable by you alone:

| Platform  | Location                                                 |
|-----------|----------------------------------------------------------|
| Linux     | `~/.local/share/logsquirl/logs/`                         |
| macOS     | `~/Library/Application Support/logsquirl/logs/`          |
| Windows   | `%APPDATA%/logsquirl/logs/`                              |

A portable *logsquirl* keeps them in `logs` beside its executable.
A log level of 4 or 5 is usually enough. Enabling logging can slow down 
regular expressions search.

## Crash reporting

*logsquirl* uses Crashpad crash handler to collect minidump files in case of 
unexpected crashes. At startup, *logsquirl* checks for new minidumps and asks  the user
if these files should be sent to developers.

Crash report provides information about:

* operating system: name, version, architecture, cpu features, system memory
* Qt version
* modules that were loaded into *logsquirl* process: filename, size and hashes for symbols
* stacktraces for all running threads in *logsquirl* process

These minidumps do not include the full content of *logsquirl* process memory during the crash.

## Keyboard commands

*logsquirl* keyboard commands try to approximately emulate the default
bindings used by the classic Unix utilities *vi* and *less*.

The main commands are:

|Keys            |Actions                                                           |
|----------------|------------------------------------------------------------------|
|arrows          |move the selection one line up/down or scroll left/right          |
|j or k          |move the selection one line down/up                               |
|h or l          |scroll left/right                                                 |
|\^ or \$        |scroll to beginning or end of selected line                       |
|Ctrl+Home       |jump to the first line of the file (selecting it)                 |
|Ctrl+End        |jump to the last line of the file (selecting it)                  |
|Shift+G         |jump to the last line of the file (selecting it)                  |
|Ctrl+L          |show the go to line dialog                                        |
|Ctrl+Shift+L    |show the go to timestamp dialog                                   |
|' or "          |start a quickfind search in the current screen                    |
|                |(forward and backward)                                            |
|n or N          |repeat the previous quickfind search forward/backward             |
|\* or .         |search for the next occurrence of the currently selected text      |
|/ or ,          |search for the previous occurrence of the currently selected text  |
|f               |activate 'follow' mode, which keep the display as the tail of the |
|                |file (like "tail -f")                                             |
|m               |put a mark on current selected line                               |
|\[ or \]        |jump to previous or next marked line                              |
|{ or }          |jump to previous or next matching line                            |
|+ or -          |increase/decrease main view size                                  |
|v or Shift+V    |switch filtered view visibility mode, forward or backward          |
|                |(see [Breadcrumbs](#breadcrumbs))                                 |
|F5              |reload current file                                               |
|Ctrl+S          |Set focus to search string edit box                               |
|Ctrl+Shift+O    |Open dialog to switch to another file                             |
|Ctrl+Shift+N    |show or hide Value Names in the current tab                       |
|                |(see [Value Names](#value-names))                                 |

Every key in this table is a default and can be changed on the *Shortcuts* tab
of *Tools → Preferences...*, where the commands without a default key, such as
*Scratchpad* or *Full Screen*, can be given one as well.

A count before a command repeats it, as in *vi*: type `0`, the number, then
the command. `05j` moves the selection five lines down, `012k` twelve lines up,
and the arrow keys take a count as `j` and `k` do; *Jump to line number* goes to
the line of the number typed, to the first line after a lone `0`, and stays
where it is when no number was typed. The count starts with `0` because `1` to `9` on
their own are the shortcuts of the filtered view's visibility and of the search
buttons. Once `0` has started a count, the digits after it belong to the count
until the command, or until two seconds pass without a key. `0` also scrolls to
the beginning of the line, with or without a count after it.

## Mouse navigation

Holding `Alt` while scrolling scrolls faster, by the *Fast scroll multiplier*
on the *View* tab of *Tools → Preferences...*. Holding `Shift` while scrolling scrolls a page at a time.
Scrolling sideways, on a trackpad or a tilting wheel, scrolls horizontally.

## Command line options

|Switch             |Actions                                                   |
|-------------------|----------------------------------------------------------|
|-h, --help         |print help message and exit                               |
|-v, --version      |print version information                                 |
|-m,--multi         |allow multiple instance of logsquirl to run simultaneously (use together with -s)|                                    |
|-s,--load-session  |load the previous session (default when no file is passed)|
|-n,--new-session   |do not load the previous session (default when a file is passed) |
|-l,--log           |save the log to a file in the `logs` folder of the application data |
|-f,--follow        |follow initial opened files                               |
|-                 |read a Log File from standard input, in the running *logsquirl* if there is one (in a window of its own with -m); can be combined with files |
|-d,--debug         |output more debug (include multiple times for more verbosity e.g. -dddd) |

## The command line tool

Beside the application, every package ships *logsquirl_grep*, a command line
tool that searches a log file with the same engine as *logsquirl* and prints
the lines it matched. It reads the log file once, the way it is on disk: it
does not follow the file, recognizes no log format and hides no ANSI color
sequences.

The matching lines are written to standard output, in the order they appear in
the file and with nothing else mixed in, so the output can be piped into
another tool. Everything else goes to standard error: the log messages, and
the reason a log file could not be loaded or a pattern was not a valid regular
expression, prefixed with `logsquirl_grep:`.

In the deb, the rpm and the Windows packages the tool is installed beside
*logsquirl*, so it is found wherever *logsquirl* is. On macOS it is a helper
inside the application bundle, and in the AppImage it sits in the image's own
`usr/bin`, which a shell only sees once the image is extracted
(`LogSquirl.AppImage --appimage-extract`):

|Platform|Command                                                                       |
|--------|------------------------------------------------------------------------------|
|Linux   |`logsquirl_grep -e 'ERROR' app.log`                                           |
|Windows |`logsquirl_grep.exe -e "ERROR" app.log`                                       |
|macOS   |`/Applications/LogSquirl.app/Contents/MacOS/logsquirl_grep -e 'ERROR' app.log`|

To call it by name on macOS, link it into a directory on the `PATH`:

```sh
ln -s /Applications/LogSquirl.app/Contents/MacOS/logsquirl_grep /usr/local/bin/logsquirl_grep
```

The pattern is the regular expression the Search Line of *logsquirl* takes,
and the file to search is passed as an argument:

|Switch             |Actions                                                   |
|-------------------|----------------------------------------------------------|
|-h, --help         |print help message and exit                               |
|-v, --version      |print version information                                 |
|-e, --pattern      |pattern to search for                                     |
|-d, --debug <level>|output more debug, a higher level is more verbose (default 0)|

A search that matched nothing is not a failure: the tool exits with 0 and
prints nothing. It exits with a non-zero code when no log file was passed, the
log file could not be loaded, or the pattern is not a valid regular
expression.

*logsquirl_grep* is always portable: it reads its settings from a
`logsquirl.conf` beside its own executable and not from the application's, and
honors a default Encoding pinned there over the one it detects.
