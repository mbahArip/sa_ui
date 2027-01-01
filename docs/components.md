# Components

Kit components build on core elements, headless helpers and theme tokens. Each kit
component is a value builder ending in `.build()`; typography helpers such as `H1`, `P` and
`Label` return a `core::Element` directly.

## Use a kit component

Pass your state to the builder, chain options, call `.build()`, then add the element to a
parent or call `.render()` on it directly. Kit components read theme tokens at build time.
Give interactive components a stable `.key()` so focus and popup state survive rebuilds.

```cpp
kit::Card().key("mod:panel").w(360.0f)
    .header("MY MOD", "Settings")
    .content(kit::Checkbox(&enabled, "Enable").build())
    .content(kit::Button("Apply").on_press(applyFn).build())
    .build();
```

Screenshots below show the demo plugin in GTA San Andreas.

## Basics

![Buttons, badges, inputs and prompts in the demo](images/controls.png)

- **Typography**: `H1`–`H4` (weight 600), `P`, `Lead`, `Muted`, `Small`, `Code`, `Kbd`,
  `Label`.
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
- **Label**, **Separator**, **Skeleton**, **AspectRatio**, **Empty** (`.title()`,
  `.description()`, `.content()`), **Item** (`.prefix()`, `.suffix()`, `.title()`,
  `.description()`), **CardTitle**, **CardDescription**.

## Forms

![Inputs, selects, radios and toggles in the demo](images/forms.png)

- **Input**: `Input(char* buf, size_t cap)` with `.placeholder()`, `.numeric()`,
  `.password()`, `.disabled()`, `.on_change(fn)`.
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
  Modal, traps focus, dismisses on outside click or ESC/Circle. `.backdropBlur(weight)`
  blurs the screen behind the dialog (off by default); `.z(1000)` by default.
- **AlertDialog**: confirmation variant of Dialog (outside click does not dismiss);
  `.backdropBlur(weight)` and `.z(1000)` match Dialog.
- **Popover**: `Popover(bool* open).key(triggerKey).width(px)` anchored panel, default
  `z(900)`.
- **DropdownMenu**: `DropdownMenu(bool* open).key(triggerKey).action(label, hint, fn)`;
  default `z(1100)`.
- **ContextMenu**: `ContextMenu(bool* open).key(k).action(label, fn)` opens at the pointer,
  default `z(1100)`.
- **HoverCard**: `HoverCard(triggerKey).width(px).child(...)`, shown while the trigger is
  hovered; default `z(1200)`.
- **Tooltip**: `Tooltip(triggerKey, text)`, shown while the trigger is hovered or focused;
  default `z(1300)`.
- **Sheet** / **Drawer**: edge-docked modal panel, `.side(Placement::Right)`, `.size(px)`;
  Drawer takes only the `bool*` and wraps Sheet. Both accept `.backdropBlur(weight)` and
  default to `z(1000)`.
- **Toast**: `Toast::Show(title, description, variant)` queues a notification (max 4); the
  toast stack renders in `EndFrame` via `kit::Toast::Build()`, default `z(2000)` so it stays
  above dialogs and other overlays.
- **Select** / **Combobox** popups default to `z(1100)`.
- Every kit overlay's default `z` can be overridden with `.z(v)`. Kit dialogs use
  `shadow::md()` for their default shadow.

## Navigation

- **Tabs**: `Tabs(int* index, {"Core", "Forms", ...})` with arrow-key and Enter support.
- **Collapsible**: `Collapsible("Title").open(&boolOpen).child(...)`, single section bound to
  a `bool*`.
- **Accordion**: `Accordion("key").open(&intOpenIndex).item("Title", child)`, sections with
  one open index.
- **Breadcrumb**: `Breadcrumb().item("Home").item("Page")`, chevrons between items.
- **Pagination**: `Pagination(int* page, totalPages)` with prev/next arrows.
- **Menubar**: `Menubar(int* selected).key(k).item("File").item("Edit")` — horizontal
  selection bar.
- **NavigationMenu**: `NavigationMenu(int* selected).key(k).item("Home").item("Docs")` —
  horizontal links with an active index.
- **Sidebar**: `Sidebar("key").width(240).child(SidebarItem("Home").selected().on_press(fn).build())`.
- **SidebarItem**: label, `.selected()`, `.disabled()`, `.on_press()`.
- **Menu** / **MenuItem**: `Menu(width, maxVisible).key(k).title("TRAINER").subtitle("...").banner(color).footer().position(Placement::TopEnd).margin(x, y)`
  — gamepad-friendly trainer menu with banner, subtitle, auto-scroll and focus inversion
  (`focus_bg` / `focus_fg`). Rows are `MenuItem` builders (or plain `Element`s):
  - Action: `.on_press(fn)`, optional `.value(...)` on the right.
  - Toggle: `.toggle(&bool, onChange)` shows a checkbox; Confirm or Left/Right flips it.
  - List: `.list(&index, {"A", "B"}, onChange)` shows `< option >`; Confirm cycles forward,
    Left/Right steps either way.
  - Slider: `.slider(&float, min, max, step, onChange, format)` draws a bar and formatted
    value; Left/Right steps it.
  - Submenu: `.submenu(fn)` shows a chevron and calls `fn` on Confirm.
  - Each row can set `.description("...")`, `.disabled()`, `.divider()`, `.control(Element)`.
  - `.footer()` adds the focused row description, `PadHint` control chips and an `N / M`
    item counter. See [../examples/cheat-menu](../examples/cheat-menu/README.md) for a full
    trainer.

## Data

- **Table**: `.header(...)`, `.row(...)`, `.striped()`.
- **DataTable**: `.columns({...})`, `.row({...})`, `.search(buffer, capacity)` filter and
  sortable columns.
- **Calendar**, **DatePicker**: month grid bound to year/month/day ints; DatePicker renders
  the formatted date field and the calendar inline.
- **Command**: command palette with search and `.item(label, shortcut, fn)` entries.
- **LineChart**, **BarChart**: simple onPaint charts. `series(n)` selects the
  `token::chart(n)` color.
- **CodeBlock**, **Bubble**, **Marker**, **ScrollArea**, **Resizable** (`.total_width()`,
  `.height()`, `.left()`, `.right()`), **Carousel** (`.slide(Element)`).

## Icons and prompts

![Icon gallery and native text in the demo](images/icons.png)

`fonts/lucide.ttf` (and optional `fonts/tabler-icons.ttf`) ship with the repository. The
build copies them to `bin\<Configuration>\fonts`, next to the built `.asi`. `sa_ui::Init()`
loads them automatically when present; missing files are ignored and `kit::Icon` renders
nothing (layout stays stable).

```cpp
using sa_ui::platform::Icon;
using sa_ui::platform::IconSet;

kit::Icon(Icon::Save).size(16.0f).build();                 // Lucide (default)
kit::Icon(Icon::Search).size(14.0f).color(token::muted_foreground()).build();
kit::Icon(Icon::Save).set(IconSet::Tabler).build();        // optional Tabler set
```

- **Icon**: `kit::Icon(platform::Icon).size(px).color(opt).set(IconSet).build()`. Lucide is
  the default set; Tabler is optional. Icons inherit text color and opacity.
- 67 curated icons: `Icon::Check`, `ChevronDown/Up/Left/Right`, `X`, `Plus`, `Minus`,
  `Search`, `Settings`, `User`, `Users`, `Heart`, `Star`, `Info`, `AlertTriangle`,
  `AlertCircle`, `CircleCheck`, `CircleX`, `Trash`, `Save`, `Play`, `Pause`, `Volume`,
  `Gamepad`, `Keyboard`, `Mouse`, `Wifi`, `Battery`, `Sun`, `Moon`, `Home`, `Menu`, `Grid`,
  `ArrowLeft/Right/Up/Down`, `Copy`, `Edit`, `Download`, `Upload`, `Refresh`, `Filter`,
  `Sliders`, `List`, `MoreHorizontal`, `MoreVertical`, `Lock`, `Unlock`, `Eye`, `EyeOff`,
  `Bell`, `Calendar`, `Clock`, `MapPin`, `Car`, `Shield`, `Sword`, `Rocket`, `Zap`,
  `Terminal`, `Code`, `Folder`, `File`, `ExternalLink`, `Loader`.
- Glyphs are drawn through the wide `ID3DXFont` path (`FontManager::DrawGlyphW/MeasureGlyphW`).
  `core::Element::glyph(codepoint)` lets custom text nodes draw icon-font glyphs too. Wide
  glyph details: [fonts.md](fonts.md#wide-glyphs).
- `Theme::fontIcons` (`token::font::icons()`, default `"icons"`) selects the Lucide font ID.
- Codepoints come from lucide-static 1.96.0 and @tabler/icons-webfont 3.63.0.
- **PadPrompt** / **PadHint**: control chips whose labels follow the active device (vanilla
  keyboard, Xbox, or PlayStation through GInput when present). See
  [input.md](input.md#ginput-integration).

## Theming

![Theme tokens and presets in the demo](images/tokens.png)

Every component reads `token::` getters at build time. Override tokens through
`sa_ui::Theme` or `sa_ui::ThemeScope`; see [theming.md](theming.md).

## Fonts

Text uses the default font stack unless you set `.font(id)`. See [fonts.md](fonts.md) for
Source Sans Pro, Google Fonts loading, weight and italic, and native CFont text.
