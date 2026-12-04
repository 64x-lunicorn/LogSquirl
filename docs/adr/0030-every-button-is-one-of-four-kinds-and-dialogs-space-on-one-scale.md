# Every button is one of four kinds, and dialogs space their controls on one scale

A single row of a LogSquirl dialog could mix framed push buttons, frameless tool buttons and a split button whose arrow sat in a box of its own, each at a height of its own, and a disabled push button changed its frame and fill, so it looked like another kind of control. Each dialog chose its margins and spacings by itself, so no two dialogs lined up alike (#1002).

## Decision

- **Every button is one of four kinds**, styled once in `Resources/themes/theme.qss` from Theme Tokens:

  | Kind | Used for | Look |
  |---|---|---|
  | **Bar button** | The icon actions of a list (new, delete, up, down, more) | A `QToolButton` in a Button Bar: icon only, no frame, a fill only when hovered or pressed; its tooltip and accessible name are the action |
  | **Push button** | An action with text that has an effect | A framed `QPushButton` |
  | **Default button** | The one action Enter triggers | `QPushButton:default`, or `primaryAction` set, filled in the accent color; at most one per dialog |
  | **Split button** | An action with variants (New / New Team ...) | A `QToolButton` with a menu in `MenuButtonPopup` mode: one frame, the arrow parted from the label by a thin line inside it, not a box of its own |

  New UI picks one of the four instead of styling a button of its own; a widget stylesheet that restyles a button is a fifth kind and needs an ADR. A link that opens something, such as a file on the Dashboard's cards, is not a button kind: it is a `QPushButton` with the `linkButton` property, drawn by `theme.qss` as text in the `Link` color, underlined while hovered, as a link in a label is (#1005).
- **One height.** The Style Token `ControlHeight` (26px in every built-in Theme) is the height of push, default and split buttons, line edits and combo boxes, so a row of them lines up. A stylesheet `min-height` counts inside the border and the padding, so these controls have no vertical padding and the template's `@ControlContentHeight@` is `ControlHeight` inside `BorderWidth`; `Theme` works it out, as a stylesheet cannot. A line edit inside an editable combo box, a spin box or an item view takes the height its parent gives it.
- **Disabled dims only the text.** A disabled push, default or split button keeps the frame and fill of an enabled push button; its text and icon are drawn in `DisabledButtonText`. Its border is the Color Token `DisabledButtonBorder`, which is the `InputBorder` in every Theme but High Contrast, where it is gray and dashed (`DisabledBorderStyle`), so that a disabled button differs by more than a gray text there. A disabled icon from `IconLoader`, on any widget (bar and push buttons, the toolbar, menus), is its shape and alpha drawn in `DisabledButtonText`, because Qt's Fusion style lightens a disabled icon instead of dimming it, which barely shows on the inverted icons of the dark Themes (#1043).
- **A Button Bar** is the bar attached to the bottom of a list that holds its bar buttons. `ButtonBar` (`src/ui/include/buttonbar.h`) builds it, so every list gets the same one: a `QFrame` with the `buttonBar` property, filled with `Panel`, rounded only at the bottom, the list's box border continued around it and no top border of its own, so the list's bottom border is the one line between the two. Its buttons are 28x24, with no spacing between them and a thin separator, 16 px high, between groups; 4 px (`Spacing::XSmall`) part the buttons from the bar's ends and from a separator, and 2 px above and below them leave room for a hover fill. The 2 px and the separator's 16 px are fixed sizes of the bar, not layout spacing, so they are not on the scale below. `ButtonBar::attach` puts the list and the bar in one column with no gap. In a bar, a button with variants (the Group List's New / New Team ...) stays a bar button: no frame, its arrow 14 px wide beside the icon with no divider (`ButtonBar::setSplitMenu`), not the framed split button; the list's actions that have no button of their own go into the menu of a More bar button (`...`) at the bar's right end (`ButtonBar::addMenuButton`), which shows no arrow (#1003).
- **The spacing scale** is 4 / 8 / 12 / 16 / 24 px, as the constants of `src/ui/include/spacing.h`, because Qt cannot set a layout's margins or spacing from the stylesheet. The rules:
  - a dialog has 16 px margins (`Spacing::DialogMargin`);
  - groups of controls are 12 px apart (`Spacing::GroupSpacing`);
  - controls in a row, and a label and its control, are 8 px apart (`Spacing::ControlSpacing`);
  - the buttons of a Button Bar are 0 px apart (`Spacing::ButtonBarSpacing`), parted by separators.

  A layout takes its margins and spacings from these constants, not from a number of its own.
- **The form style of an Entry Editor** (#1013), the panel of a group dialog that edits the selected entry: a label ends with a colon; a pattern field has its label above it and *Test...* beside it as a push button; options and their values sit in two equal columns (a check box beside a check box, a label beside its control); its spacings are those of the scale above, the panel itself 16 px inside its frame. A hint in it is secondary text, the text role of #1012. `GroupDialogColumns` (`src/ui/include/groupdialogcolumns.h`) lays out the three columns of a group dialog around it: the Group List, the group's name above its Entry List with its Button Bar, and the Entry Editor in a frame filled with `Panel`.

## Considered Options

- **A `ControlHeight` that is the height inside the border.** The stylesheet could use it as it is, but its value would differ between Themes with different borders (24px in Light, 22px in High Contrast), while the height a row needs is the same in all of them.
- **A fixed height set in C++ on each control.** It reaches what the stylesheet cannot, but every dialog would have to remember it, and a Theme could not change it.
- **Keeping the disabled push button's own fill and border.** It tells a disabled button apart at a glance, but it looks like another kind of control; dimmed text is how the platforms show a disabled button. High Contrast keeps a border of its own for accessibility.
- **Spacings as Style Tokens.** A Theme could set them, but Qt reads no layout spacing from a stylesheet, so every layout would read the Token in C++, and the Themes differ in color only (#264).

## Consequences

- Push buttons, line edits and combo boxes are 26px high everywhere, a little higher than before; dialogs whose layouts squeezed them may grow by a few pixels.
- A split button is styled by its popup mode, which a stylesheet reads only when it polishes the button: a button whose popup mode changes is polished again, as the Group List's New button is.
- Whoever adds a Theme sets `ControlHeight` and `DisabledButtonBorder`; `theme_test` checks every Token is set and holds the height to 26px.
- No dialog changes its layout with this decision; #1003 and the tickets after it move the dialogs onto the four kinds, the Button Bar and the spacing scale (#1005).
