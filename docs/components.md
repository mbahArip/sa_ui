# Components

Kit components build on core elements, headless helpers and theme tokens. Each component
is a value builder ending in `.build()`; pass the result to `.child()` or `.render()`.
Interactive components take a stable `.key()` so focus and popup state survive rebuilds.

Screenshots below are the demo plugin running in GTA San Andreas.

## Basics

![Buttons, badges, inputs and prompts in the demo](images/controls.png)

- **Typography**: `H1`–`H4` (weight 600), `P`, `Lead`, `Muted`, `Small`, `Code`, `Kbd`.
- **Button**: variants `Default`, `Destructive`, `Outline`, `Secondary`, `Ghost`, `Link`;
  sizes `Xs`, `Sm`, `Default`, `Lg`, `Icon`, `IconXs`, `IconSm`, `IconLg`. Chain
  `.variant()`, `.size()`, `.disabled()`, `.loading()`, `.full_width()`, `.rounded_full()`,
  `.prefix(Element)`, `.suffix(Element)`, `.on_press(fn)`.
- **ButtonGroup**: horizontal row of buttons.
- **Badge**: variants `Default`, `Secondary`, `Destructive`, `Outline`.
- **Card**: `.header(title, description)`, `.content(Element)`, `.footer(Element)`,
  `.w()`, `.h()`. Uses card surface, border, radius and shadow tokens.
- **Alert**: variants `Default`, `Destructive`, `Success`, `Warning`.
- **Progress**: `.value(0..1)`, `.width()`, `.height()`, `.show_label()`.
- **Avatar**: circular initials, `.size()`.
- **Spinner**: animated 8-dot ring driven by `GetTickCount()`, `Spinner(size, color)`.
- **Label**, **Separator**, **Skeleton**, **AspectRatio**, **Empty** (`.title()`, `.description()`, `.content()`), **Item** (`.prefix()`, `.suffix()`, `.title()`, `.description()`), **CardTitle**, **CardDescription**.

## Forms

![Inputs, selects, radios and toggles in the demo](images/forms.png)

- **Input**: `Input(char* buf, size_t cap)` with `.placeholder()`, `.numeric()`,
  `.password()`, `.on_change(fn)`.
- **Textarea**: `Textarea(buf, cap)` multi-line; `Shift+Enter` newline, `Enter` commits.
- **Field**: `.label()`, `.description()`, `.error()`, `.child(control)`. When `.error()` is
  set it replaces the description line.
- **InputGroup**: `.prefix(Element)`, `.suffix(Element)`, `.child(control)` around an input.
- **Checkbox**, **Switch**: bind a `bool*` with a label.
- **RadioGroup**: vertical options bound to an `int` index.
- **Toggle**, **ToggleGroup**: pressable boolean / segmented index.
- **Slider**: `.range(min, max)`, `.step(v)`, `.percent()`; drag and Left/Right adjust.
- **Select**: `Select(int* index, {"A", "B"})`; needs `.key()`. Opens an anchored menu.
- **NativeSelect**: minimal wrapper around the same skinned select menu.
- **Combobox**: searchable dropdown bound to a filter buffer and index; needs `.key()`.
- **InputOTP**: fixed slots, `.slots(n)`.

## Overlays

![Dialogs, sheets, accordions and alerts in the demo](images/overlays.png)

- **Dialog**: `Dialog(bool* open, "Title").description(...).content(...).footer(...)`.
  Modal, traps focus, dismisses on outside click or ESC/Circle.
- **AlertDialog**: confirmation variant of Dialog.
- **Popover**: `Popover(bool* open).key(triggerKey).width(px)` anchored panel.
- **DropdownMenu**: `DropdownMenu(bool* open).key(triggerKey).action(label, hint, fn)`.
- **ContextMenu**: `ContextMenu(bool* open).key(k).action(label, fn)` opens at the pointer.
- **HoverCard**: `HoverCard(triggerKey).width(px).child(...)`, shown while the trigger is hovered.
- **Tooltip**: `Tooltip(triggerKey, text)`, shown while the trigger is hovered or focused.
- **Sheet** / **Drawer**: edge-docked modal panel, `.side(Placement::Right)`, `.size(px)`;
  Drawer takes only the `bool*` and wraps Sheet.
- **Toast**: `Toast::Show(title, message, variant)` queues a notification; the toast stack
  renders in `EndFrame` via `kit::Toast::Build()`.

## Navigation

- **Tabs**: `Tabs(int* index, {"Core", "Forms", ...})` with arrow-key and Enter support.
- **Collapsible**: single section bound to `bool*`.
- **Accordion**: sections with one open index.
- **Breadcrumb**: `Breadcrumb().item("Home").item("Page")`, chevrons between items.
- **Pagination**: `Pagination(int* page, totalPages)` with prev/next arrows.
- **Menubar**: `Menubar(int* selected).key(k).item("File").item("Edit")` — horizontal
  selection bar.
- **NavigationMenu**: `NavigationMenu(int* selected).key(k).item("Home").item("Docs")` —
  horizontal links with an active index.
- **Sidebar**: `Sidebar("key").width(240).child(SidebarItem("Home").selected().on_press(fn).build())`.
- **SidebarItem**: label, `.selected()`, `.disabled()`, `.on_press()`.
- **Menu** / **MenuItem**: `Menu(width, maxVisible).key(k).title("TRAINER").subtitle("...").banner(color).position(Placement::TopEnd).margin(x, y).item(MenuItem("Label").value(">").on_press(fn).build())` — gamepad-friendly trainer menu with auto-scroll, banner, subtitle and footer.

## Data

- **Table**: `.header(...)`, `.row(...)`, `.striped()`.
- **DataTable**: `.columns({...})`, `.row({...})`, `.search(buffer, capacity)` filter and sortable columns.
- **Calendar**, **DatePicker**: month grid bound to year/month/day ints; DatePicker renders the
  formatted date field and the calendar inline.
- **Command**: command palette with search and `.item(label, shortcut, fn)` entries.
- **LineChart**, **BarChart**: simple onPaint charts. `series(n)` selects the `token::chart(n)` color.
- **CodeBlock**, **Bubble**, **Marker**, **ScrollArea**, **Resizable** (`.total_width()`, `.height()`, `.left()`, `.right()`), **Carousel** (`.slide(Element)`).

## Icons and prompts

![Icon gallery and native text in the demo](images/icons.png)

- **Icon**: `kit::Icon(platform::Icon::Save).size(16.0f).color(token::muted_foreground()).set(IconSet::Tabler).build()`.
  Lucide is the default set; Tabler is optional. Icons inherit text color and opacity.
- **PadPrompt** / **PadHint**: control chips whose labels follow the active device
  (vanilla keyboard, Xbox, or PlayStation through GInput when present).

## Theming

![Theme tokens and presets in the demo](images/tokens.png)

Every component reads `token::` getters at build time. Override tokens through
`sa_ui::Theme` or `sa_ui::ThemeScope`; see [theming.md](theming.md).

## Fonts

Text uses the default font stack unless you set `.font(id)`. See [fonts.md](fonts.md) for
Source Sans Pro, Google Fonts loading, weight/italic and native CFont text.
