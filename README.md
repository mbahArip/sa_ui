# sa_ui — HTML-like Native UI Core for GTA San Andreas

> [!WARNING]
> Header-only, in-game UI library for **Grand Theft Auto: San Andreas (1.0 US)** built on RenderWare 2D (`RwIm2D`) & Direct3D 9. Lives inside the game's own draw pipeline.

`sa_ui` is split into four layers:

| Layer | Path | Role |
|---|---|---|
| **platform** | `include/sa_ui/platform/` | RenderWare/D3D9 renderer, `ID3DXFont`/`CFont` fonts, TXD images, mouse/keyboard/gamepad input, optional GInput, Lucide/Tabler icon fonts |
| **token** | `include/sa_ui/token/` | `Theme` struct — every token overridable — and `token::` getters |
| **core** | `include/sa_ui/core/` | HTML-like element tree (`div/span/text/image/input/textarea/overlay`), flexbox layout, interaction runtime, headless behaviour |
| **kit** | `include/sa_ui/kit/` | shadcn-style components built only from core + headless + tokens |

No AI components, no brand themes bundled.

## Requirements

- GTA SA 1.0 US, [Dryxio/plugin-sdk-sa](https://github.com/Dryxio/plugin-sdk-sa), Visual Studio 2022/2026, Win32 x86, C++20 (`/std:c++latest`).
- Link: `gdi32.lib`, `user32.lib`, `d3dx9.lib`, `Plugin.lib`.

## Installation

```xml
<AdditionalIncludeDirectories>$(YourSaUiPath)\include;$(AdditionalIncludeDirectories)</AdditionalIncludeDirectories>
```

```cpp
#include <plugin.h>
#include <sa_ui/sa_ui.h>
```

## Quick Start

```cpp
#include <plugin.h>
#include <sa_ui/sa_ui.h>

using namespace plugin;
namespace core = sa_ui::core;
namespace kit  = sa_ui::kit;
namespace token = sa_ui::token;

class MyModPlugin {
    bool showMenu = false;
    bool godMode = false;

public:
    MyModPlugin() {
        Events::initRwEvent += [] {
            sa_ui::Init(sa_ui::Theme::ZincDark());
            sa_ui::platform::FontManager::LoadSystem("default", "Segoe UI", 16, FW_SEMIBOLD);
        };

        Events::gameProcessEvent += [this] {
            if (KeyPressed(VK_F4)) showMenu = !showMenu;
        };

        Events::drawHudEvent += [this] {
            sa_ui::BeginFrame(showMenu);
            if (showMenu) {
                core::div().size_full().p(60.0f).flex_row().items_start().justify_start()
                    .child(kit::Card()
                        .key("mod:panel").w(420.0f)
                        .header("TRAINER", "Built with core elements + kit components")
                        .content(kit::Checkbox(&godMode, "God Mode").build())
                        .content(kit::Button("Heal CJ")
                            .variant(kit::ButtonVariant::Default)
                            .on_press([] {
                                if (CPlayerPed* p = FindPlayerPed(0)) p->m_fHealth = 1000.0f;
                            })
                            .build())
                        .build())
                    .render();
            }
            sa_ui::EndFrame(showMenu);
        };

        Events::shutdownRwEvent += [] { sa_ui::Shutdown(); };
    }
} myModPlugin;
```

### Lifecycle

| Event | Call | Notes |
|---|---|---|
| `initRwEvent` | `sa_ui::Init(theme)` | Sets theme, initialises renderer/fonts/input. |
| `drawHudEvent` | `sa_ui::BeginFrame(open)` → build elements → `EndFrame(open)` | Call `.render()` on each root element between the two. |
| `shutdownRwEvent` | `sa_ui::Shutdown()` | Frees fonts, images, shader/input hooks. |

`BeginFrame` pauses time-scale (if configured), installs the backdrop overlay and updates input. `EndFrame` lays out the submitted tree, handles interaction/navigation/overlays, paints, renders toasts and the cursor.

## Core (HTML-like, unstyled)

Core elements paint **nothing** they were not explicitly told to paint: no default background, border, radius, shadow or padding. Text/caret defaults resolve from the active theme tokens.

| Primitive | HTML analog | Notes |
|---|---|---|
| `core::div()` | `<div>` | Block/flex column container |
| `core::span()` | `<span>` | Inline row container (also text shorthand `core::span("text")`) |
| `core::text("...")` | text run | Single styled run, `.wrap()`, `.truncate()` |
| `core::native_text("...", style)` | text run | GTA `CFont` text: `Pricedown`, `Menu` (default), `Subtitle`, `Gothic` |
| `core::image("id", fit)` | `<img>` | TXD texture with `Stretch/Contain/Cover` |
| `core::input(buf, size)` | `<input>` | Single-line edit: caret, selection, typing, gamepad Enter to edit |
| `core::textarea(buf, size)` | `<textarea>` | Multi-line edit (`Shift+Enter` newline, `Enter` commit) |
| `core::overlay()` | `<dialog>` + Popover API | Top layer, anchored/modal, flip/clamp, light/ESC dismiss |

Headless helpers (`core::headless`): `Pressable`, `Disclosure`, `RovingFocus`, `Dismiss`, `FormScope`.

### Layout

`Element` is a value-type builder:

```cpp
core::div()
    .key("row")
    .flex_row().items_center().gap(token::space::_2())
    .p(token::space::_3())
    .bg(token::card()).border(1, token::border()).rounded(token::radius::lg())
    .shadow(token::shadow::sm())
    .child(core::text("Hello").color(token::card_foreground()))
    .on_press([] { /* ... */ })
    .hover_bg(token::accent())
    .focus_ring(token::ring(), 2.0f)
    .render();
```

Supported: `flex_row/flex_col`, `flex_wrap/no_wrap` (row wrap; column wrap is unsupported), `gap`, `justify_*`, `items_*`, `self_*`, `w/h/min_w/max_w/min_h/max_h`, `w_full/h_full/size_full`, `grow/shrink/basis/flex_1`, `p/px/py/pt/pr/pb/pl`, `m/mx/my/mt/mr/mb/ml`, `absolute/top/right/bottom/left/z`, `hidden()`, `clip()`, `scroll_y()`, visual props (`bg`, `border`, `border_color`, `rounded`, `shadow`, `opacity`), interaction props (`focusable`, `disable`, `on_press`, `on_hover`, `on_change`, `on_drag`, `on_adjust`, `hover_*`, `active_*`, `focus_*`, state patches `hover_bg`, `active_bg`, `focus_ring`, ...), and overlay config (`anchor`, `place`, `as_modal`, `dismiss_outside`, `dismiss_escape`, `match_anchor_width`, `on_dismiss`).

Keys: `.key("stable-id")` keeps focus/scroll/state stable across frames. Auto IDs are derived from tree position when omitted.

### Runtime

`core::Runtime` (used internally by `BeginFrame/EndFrame`):

- Per-frame build → layout → paint, no per-widget heap churn beyond the element tree.
- Hit testing in paint order, modal scopes, light-dismiss overlays.
- Roving keyboard/gamepad focus: arrows move focus (or inside an open anchored overlay), Enter/Cross activates, ESC/Circle dismisses, Left/Right adjusts focused sliders/toggles, L1/R1 jumps, holding a direction in a list scrolls focused items into view.
- Wheel scrolling on any `.scroll_y()` container.
- Per-key state store: `core::state::GetBool/SetBool`, `GetFloat/SetFloat`, `GetInt/SetInt`, `ToggleBool`.
- `core::Runtime::Get().RectOfKey("key", rect)` exposes the previous frame's rect.

## Tokens — every token overridable

`sa_ui::Theme` holds every token; `token::` getters read the active theme at call time, so one change affects core defaults and kit components together.

```cpp
sa_ui::Theme t = sa_ui::Theme::ZincDark();
t.radius = 10.0f;                 // derives radius sm/md/lg/xl/2xl/3xl/4xl
t.primary = CRGBA{16, 185, 129, 255};
t.space[2] = 5.0f;                // space_1 (index map below)
t.shadowMd.blur = 10.0f;
t.textBase = 16;
sa_ui::SetTheme(t);
```

Scoped override:

```cpp
{
    sa_ui::ThemeScope scope(sa_ui::Theme::ZincLight());
    // all core/kit elements rendered inside use the light theme
}
```

### Token groups

| Group | Tokens |
|---|---|
| Surfaces | `background/foreground`, `card/cardForeground`, `popover/popoverForeground` |
| Actions | `primary/primaryForeground`, `secondary/secondaryForeground` |
| Utility | `muted/mutedForeground`, `accent/accentForeground`, `destructive/destructiveForeground`, `success`, `warning` |
| Borders | `border`, `input`, `ring` |
| Charts | `chart1..chart5` (via `token::chart(n)`) |
| Sidebar | `sidebar/sidebarForeground/sidebarPrimary/sidebarPrimaryForeground/sidebarAccent/sidebarAccentForeground/sidebarBorder/sidebarRing` |
| Radius | `radius` → `none/sm(0.6)/md(0.8)/lg(1.0)/xl(1.4)/2xl(1.8)/3xl(2.2)/4xl(2.6)/full` |
| Spacing | `space[19]` (`_0,_0_5,_1,_1_5,_2,_2_5,_3,_3_5,_4,_5,_6,_7,_8,_9,_10,_12,_14,_16,_20`) + `unit(n)` |
| Shadow | `shadowSm/Md/Lg/Xl` (`blur`, `offsetY`, `color`) |
| Typography | `fontDefault/Heading/Mono`, `fontHeader/Label/Subtitle/StyledHeader`, `textXs/Sm/Base/Lg/Xl/Xl2` |
| Motion | `motionFast/Normal/Slow` (ms) |
| Behaviour | `slowTimeWhenOpen`, `timeScaleOnOpen`, `showBackdropOverlay`, `backdropOverlayCol`, `useGameDefaultCursor` |

Presets: `Theme::ZincDark()`, `ZincLight()`, `SlateDark()`, `NeutralDark()`, `Cyberpunk()`.

## Kit components

All kit components are value builders ending in `.build()` and render through core + tokens only.

**Basics** (`kit/Basics.h`): `Button` (Default/Destructive/Outline/Secondary/Ghost/Link × Default/Xs/Sm/Lg/Icon/IconXs/IconSm/IconLg, loading, disabled, prefix/suffix, `ButtonGroup`), `Badge`, `Label`, `Kbd`, `Code`, `Separator`, `Skeleton`, `Spinner`, `Progress`, `Avatar`, `Card` (+`CardTitle`/`CardDescription`), `Alert`, `AspectRatio`, `Empty`, `Item`, typography `H1–H4/P/Lead/Muted/Small/Code/Kbd`.

**Prompts** (`kit/Prompts.h`): `PadPrompt(PadAction)` / `PadHint(action, text)` — token-styled control chips that switch labels between vanilla (`Enter`/`Esc`/`L1`/`R1`), Xbox (`A`/`B`/`LB`/`RB`) and PlayStation (`Cross`/`Circle`/`L1`/`R1`) according to GInput device state.

**Icons** (`kit/Icon.h`): `kit::Icon(platform::Icon).size(px).color(opt).set(IconSet).build()` — 67 curated Lucide icons (default) with an optional Tabler set, rendered as font glyphs that inherit text color/opacity. Used by `Dialog` close, `Toast` variants and `Pagination` arrows.

**Forms** (`kit/Forms.h`): `Input`, `Textarea`, `Field`, `InputGroup`, `Checkbox`, `Switch`, `RadioGroup`, `Toggle`, `ToggleGroup`, `Slider` (range/percent/step), `Select`, `NativeSelect`, `Combobox`, `InputOTP`.

**Overlays** (`kit/Overlays.h`): `Dialog`, `AlertDialog`, `Popover`, `DropdownMenu`, `ContextMenu`, `HoverCard`, `Tooltip`, `Sheet`, `Drawer`, `Toast`/`Toaster`.

**Navigation** (`kit/Navigation.h`): `Tabs`, `Collapsible`, `Accordion`, `Breadcrumb`, `Pagination`, `Menubar`, `NavigationMenu`, `Sidebar`/`SidebarItem`, trainer `Menu`/`MenuItem` (auto-scroll, banner, footer, D-pad focus).

**Data / complex** (`kit/Data.h`): `Table`, `DataTable` (search/sort), `Calendar`, `DatePicker`, `Command`, `LineChart`, `BarChart`, `CodeBlock`, `Bubble`, `Marker`, `ScrollArea`, `Resizable`, `Carousel`.

Every interactive element is focusable via keyboard/gamepad and exposes hover/active/focus visuals driven by tokens.

## Fonts & Images

- `sa_ui::platform::FontManager::LoadSystem(id, face, height, weight)` / `LoadFromFile(...)`; falls back to native GTA `CFont` roles.
- `ID3DXFont` creation requests `CLEARTYPE_QUALITY` with `ANTIALIASED_QUALITY` fallback so custom/system text stays smooth at UI sizes.
- `sa_ui::platform::FontManager::SetUseCustomFont(false)` to force native fonts.
- Native GTA text in elements: `core::native_text("HEADER", platform::GameFontStyle::Pricedown)` (default `Menu`), or `.native()` / `.custom()` to force a backend, `.game_font(style)` to force CFont with a style. Native text is measured and drawn through `CFont` with per-style scale calibration so it matches GameFontStyle heights; colors/opacity/wrap/align follow the normal element props. Custom/system fonts stay on `core::text(...)`.
- `sa_ui::platform::ImageManager::LoadFromCurrentTxd("logo", "my_logo")` then `core::image("logo", platform::ImageFit::Contain)`.
- Sizing: `FontManager::DrawSized/MeasureSized` create per-height fonts on demand from the base font face.
- `sa_ui::BeginFrame()` lazily initializes the library if `Init()` has not run in this module (e.g. after a hot reload), so UI still comes up with the default theme.

### Icons (Lucide default, Tabler optional)

`fonts/lucide.ttf` (and optional `fonts/tabler-icons.ttf`) ship with the repo and are copied beside
the built `.asi`. `sa_ui::Init()` loads them automatically when present; missing files are ignored
and `kit::Icon` renders nothing (layout stays stable).

```cpp
using sa_ui::platform::Icon;
using sa_ui::platform::IconSet;

kit::Icon(Icon::Save).size(16.0f).build();                 // Lucide (default)
kit::Icon(Icon::Search).size(14.0f).color(token::muted_foreground()).build();
kit::Icon(Icon::Save).set(IconSet::Tabler).build();        // optional Tabler set
```

- Glyphs are drawn through the wide `ID3DXFont` path (`FontManager::DrawGlyphW/MeasureGlyphW`), and
  `core::Element::glyph(codepoint)` lets custom text nodes draw icon-font glyphs too.
- `Theme::fontIcons` (`token::font::icons()`, default `"icons"`) selects the Lucide font ID.
- Codepoints come from lucide-static 1.96.0 / @tabler/icons-webfont 3.63.0. Curated icon names:
  `Icon::Check`, `ChevronDown/Up/Left/Right`, `X`, `Plus`, `Minus`, `Search`, `Settings`, `User`,
  `Users`, `Heart`, `Star`, `Info`, `AlertTriangle`, `AlertCircle`, `CircleCheck`, `CircleX`,
  `Trash`, `Save`, `Play`, `Pause`, `Volume`, `Gamepad`, `Keyboard`, `Mouse`, `Wifi`, `Battery`,
  `Sun`, `Moon`, `Home`, `Menu`, `Grid`, `ArrowLeft/Right/Up/Down`, `Copy`, `Edit`, `Download`,
  `Upload`, `Refresh`, `Filter`, `Sliders`, `List`, `MoreHorizontal`, `MoreVertical`, `Lock`,
  `Unlock`, `Eye`, `EyeOff`, `Bell`, `Calendar`, `Clock`, `MapPin`, `Car`, `Shield`, `Sword`,
  `Rocket`, `Zap`, `Terminal`, `Code`, `Folder`, `File`, `ExternalLink`, `Loader`.

## Input & Gamepad

While the UI is open the plugin hooks the window proc and suppresses game controls/camera look. Mouse: move/hover/click/wheel/drag. Keyboard/gamepad: D-pad/Left Stick/arrows move focus; Enter/Cross activates or enters edit mode; Left/Right adjusts sliders; L1/R1 moves focus; ESC/Circle closes overlays or editing; typing routes into the focused `input/textarea`.

### Optional GInput integration

[Silent's GInputSA](https://gtaforums.com/topic/787748-ginput/) is detected at runtime and compile time; nothing is required for vanilla builds.

- Header detection: `platform/Gamepad.h` includes `<GInputAPI.h>` only when `__has_include` finds it. Add `C:\path\to\ginputAPI` as `GInputRoot` in the `.vcxproj` (or `/p:GInputRoot=...`, `SA_GINPUT_ROOT`) to enable it. Without it, prompts use vanilla labels.
- Runtime detection: GInput is loaded lazily once `GInputSA.asi` is present in the process (safe with ASI load order, never in DllMain). `GInput_Release()` runs in `sa_ui::Shutdown()`.
- Input polling stays on `CPad` + XInput fallback (GInput feeds `CPad`); GInput is used for glyphs/origin metadata only: `IsPadConnected()`, `HasPadInHands()`, `PlayStationButtons`.
- Prompt labels switch per device: vanilla (`Enter`/`Esc`), Xbox (`A`/`B`/`LB`/`RB`), PlayStation (`Cross`/`Circle`/`L1`/`R1`). Keyboard/mouse activity or missing GInput falls back to vanilla.

```cpp
using sa_ui::platform::PadAction;

row.child(kit::PadPrompt(PadAction::Confirm).build());
row.child(kit::PadHint(PadAction::Cancel, "Cancel").build());
```

## Demo

`src/Main.cpp` is a standalone `.asi` (`F4` dashboard with Core/Controls/Forms/Overlays/Tokens/Icons tabs, `F5` trainer menu). It guards for SA 1.0 US, registers hooks with explicit IDs and exports `GtaMcpUnload()` for hot reload.

```powershell
& "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe" sa_ui.vcxproj /p:Configuration=Release /p:Platform=Win32
```

Copy `bin\Release\sa_ui.asi` into the GTA SA directory.

## Repo Layout

```text
sa_ui/
├── PLAN.md
├── fonts/                   ; lucide.ttf (ISC), tabler-icons.ttf (MIT) + licenses
├── include/sa_ui/
│   ├── sa_ui.h              ; Init / BeginFrame / EndFrame / Shutdown / umbrella include
│   ├── platform/            ; Renderer, Font, Image, Input, Gamepad, Icons
│   ├── token/               ; Theme, Token getters
│   ├── core/                ; Types, Element, Layout, Draw, Runtime, Headless
│   └── kit/                 ; Common, Basics, Icon, Prompts, Forms, Overlays, Navigation, Data
├── src/Main.cpp             ; Demo plugin
├── tests/shadow_sdf_check.cpp
└── sa_ui.vcxproj
```

## Credits

- SDK: [Dryxio/plugin-sdk-sa](https://github.com/Dryxio/plugin-sdk-sa) and the Plugin-SDK community.
- Design references: [GPUI](https://github.com/zed-industries/gpui), [Rune](https://github.com/anomalyco/rune), [shadcn/ui](https://ui.shadcn.com/docs/components), Tailwind CSS.
- Icon fonts: [Lucide](https://lucide.dev) (ISC), [Tabler Icons](https://tabler.io/icons) (MIT).
