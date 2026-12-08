# A right-click selects the word under the pointer

A right-click in the Text View or the Filtered View does not select the word
under the pointer, and the context menu's Search entries do not fall back to
that word. A right-click outside the selection selects the Log Line under the
pointer (#859), as a left-click does, and the menu opens on that.

## Why this is out of scope

The request was to select the word under the pointer on a right-click when
nothing is selected, so that Replace/Add to/Exclude from search, Highlight
this... and Add as Predefined Filter... can be used at once. Those entries need
text within a Log Line; a whole selected Log Line leaves them greyed out.

As asked, it would hardly ever apply: a left-click selects a Log Line, and so
does a right-click outside the selection, so "nothing selected" is mostly the
moment right after a Log File opens. Its other rule, that an existing selection
stays wherever the right-click lands, reverses #859. Copy, Mark and the plugins'
context-menu entries act on the Log Lines selected when the menu opens, and
they rely on the right-click selecting the Log Line under the pointer.

Triage weighed two other shapes:

- The selection stays as #859 has it, and the Search entries name and use the
  word under the pointer when no text is selected, as Name this value...
  already takes the value under the pointer.
- A right-click on a word outside the selection selects the word instead of
  the Log Line, as macOS text views do. Copy after a right-click would then copy
  the word, not the Log Line.

The maintainer's call was wontfix. Selecting text first, with a double-click
on the word or a drag, already enables these entries; the gain did not carry
the cost of changing how the right-click selects. If that changes, delete this
record; the first shape above is the one that keeps #859.

## Prior requests

- #996: "Text View: a right-click without a selection selects the word under the cursor"
