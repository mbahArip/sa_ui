# Core elements, layout and runtime

`sa_ui::core` is the unstyled layer. Elements paint nothing you did not set: no background,
border, radius, shadow or padding. Text color falls back to the inherited color, then
`token::foreground()`. Every element is a value-type builder (`core::div()...`); call
`.render()` on each root between `sa_ui::BeginFrame` and `sa_ui::EndFrame`. `.render()` moves
the tree into the frame, so do not use the element after calling it.

![Core primitives in the demo](images/core.png)

## Build and render a screen

1. Call `sa_ui::Init(theme)` once from `initRwEvent`.
2. In `drawFontsEvent`, call `sa_ui::BeginFrame(open)`.
3. Build your element trees and call `.render()` on each root.
4. Call `sa_ui::EndFrame(open)`.

```cpp
Events::initRwEvent += [] { sa_ui::Init(sa_ui::Theme::ZincDark()); };

Events::drawFontsEvent += [] {
    const bool open = true;
    sa_ui::BeginFrame(open);
    if (open) {
        core::div().size_full().p(60.0f).flex_row().items_start()
            .child(core::text("Hello").color(token::foreground()))
            .render();
    }
    sa_ui::EndFrame(open);
};
```

## Lifecycle

| Event | Call | Notes |
|---|---|---|
| `initRwEvent` | `sa_ui::Init(theme)` | Applies the theme; starts the renderer, input hooks, default font stack and bundled icon fonts. |
| `drawFontsEvent` | `sa_ui::BeginFrame(open)` → build and `.render()` → `sa_ui::EndFrame(open)` | Submits trees for layout and paint. Runs after GTA's HUD and font pass, so plugin UI paints above native HUD text such as the ammo counter. |
| `shutdownRwEvent` | `sa_ui::Shutdown()` | Restores time scale, cancels font downloads, frees resources and removes hooks. |

`BeginFrame` lazily calls `Init(GetTheme())` if `Init` has not run in this module, so a
hot-reloaded plugin still works. It polls pending font downloads, updates input, applies the
theme's time-scale setting on open/close, recenters the cursor on close, and draws the
backdrop overlay when open.

`EndFrame` builds toasts, lays out submitted roots and overlays, processes editing and
navigation input, updates interaction state, invokes press callbacks, paints, flushes native
CFont text, and draws the cursor.

## Factories

| Factory | HTML analog | Notes |
|---|---|---|
| `core::div()` | `<div>` | Flex container, column flow by default |
| `core::span()` | `<span>` | Flex container, row flow, `alignItems = Start` |
| `core::span("text")` | inline text | Shorthand for a text run with inline defaults |
| `core::text("...")` | text run | D3DX text; `.wrap()`, `.truncate()`, `.weight()`, `.bold()`, `.italic()` |
| `core::native_text("...", style)` | text run | GTA `CFont` text: `Pricedown`, `Menu` (default), `Subtitle`, `Gothic` |
| `core::image("id", fit)` | `<img>` | TXD texture, `ImageFit::Stretch/Contain/Cover` |
| `core::input(buf, cap)` | `<input>` | Single-line edit bound to a char buffer |
| `core::textarea(buf, cap)` | `<textarea>` | Multi-line edit; `Shift+Enter` newline, `Enter` commits |
| `core::overlay()` | `<dialog>` + Popover | Top-layer container; configure with `anchor()`, `as_modal()`, ... |

## Builder reference

### Identity

- `.key("stable-id")` — keeps focus, scroll and overlay state across frames. Give every
  repeated or dynamic widget a key; without one the id comes from tree position.
- `.id(unsigned)` — explicit numeric id.

### Layout

- Direction: `.flex_row()`, `.flex_col()`.
- Wrap: `.flex_wrap()`, `.no_wrap()` — row wrap only; column wrap is not supported.
- Alignment: `.justify_start/center/end/between/around/evenly()`,
  `.items_start/center/end/stretch()`, `.self_start/center/end/stretch()`, `.center()`.
- Sizing: `.w(v)`, `.h(v)`, `.size(w, h)` — `> 0` fixed pixels, `0` hugs content, `< 0` fills
  the parent. `.w_full()`, `.h_full()`, `.size_full()` set fill. Min/max:
  `.min_w()`, `.max_w()`, `.min_h()`, `.max_h()`.
- Flex: `.grow(v)`, `.shrink(v)`, `.basis(v)`, `.flex_1()` (grow + shrink + basis 0 + min 0).
- Spacing: `.gap(v)`, `.p/px/py/pt/pr/pb/pl(v)`, `.m/mx/my/mt/mr/mb/ml(v)`, `.p(Edges)`,
  `.m(Edges)`.
- Position: `.relative()`, `.absolute()`, `.absolute(left, top)`, `.top/right/bottom/left(v)`.
  Absolute children position against the parent's padding box.
- `.hidden()`, `.shown(bool)` — `display: none`; skipped by layout and focus.
- `.clip()` — `overflow: hidden`; `.scroll_y()` — vertical wheel scroll plus clipping.
- `.z(v)` (alias `.z_index(v)`) — stacking order: higher paints in front and wins
  hit-testing; focus traversal follows paint order. Reorders siblings within a container,
  roots, and overlays; equal `z` keeps tree order. Overlays always paint above non-overlay
  roots, and nested overlays always sit above their parent.

### Visuals

- `.bg(CRGBA)`, `.border(width)`, `.border(width, color)`, `.border_color(color)`,
  `.rounded(radius)`, `.shadow(Shadow)`, `.opacity(v)`.
- `.blur(weight = 1.5f)` — blurs this element's own rendered content (backgrounds, text,
  children) by capturing it to an offscreen target and compositing it back through the blur
  kernel. Off by default.
- `.backdropBlur(weight = 1.5f)` — frosted-glass backdrop blur behind the element, drawn
  before its own background so a translucent `.bg()` shows the blurred scene through it. Off
  by default.
- Rounded corners use a pixel shader with 1px edge AA; radius clamps to half the smaller side.

### Text

- `.color(CRGBA)` / `.text_color(...)`, `.font(id)`, `.text_size(px)`,
  `.text_left()/.text_center()/.text_right()`, `.wrap(bool)`, `.truncate(bool)`.
  `truncate()` keeps the text on one line and clips at the rect edge; the D3DX path strips
  `DT_END_ELLIPSIS`, so no ellipsis character is drawn.
- `.weight(100..900)`, `.bold()` (700), `.italic(bool)`. Default is weight 400, upright.
  Source Sans Pro snaps to its available weights (200/300/400/600/700/900). Native CFont
  text ignores weight and italic. See [fonts.md](fonts.md).
- `.glyph(wchar_t)` — one icon-font codepoint through the wide D3DX path.
- `.game_font(GameFontStyle)` / `.native()` — force GTA CFont; `.custom()` — force D3DX.

### Interaction

- `.focusable(bool)`, `.disable(bool)`.
- `.on_press(fn)` / `.on_click(fn)`, `.on_hover(fn)`, `.on_focus(fn)`, `.on_blur(fn)`,
  `.on_change(fn)`, `.on_drag(fn(localX, localY, rect))`, `.on_adjust(fn(delta))`
  (Left/Right while focused).
- `.paint(fn(const Rect& content, const InteractionState&))` — custom drawing after the
  element's own visuals.
- `.is_default()` — reserved, no runtime behaviour yet.

### State styles

Visual overrides applied in order base → hover → active → focus. They never re-layout.

- `.hover_bg/.hover_fg/.hover_border/.hover_border_width/.hover_opacity(...)`
- `.active_bg/.active_fg/.active_border/.active_opacity(...)`
- `.focus_bg/.focus_border/.focus_border_width(...)`, `.focus_ring(color, width = 2)`

### Children

- `.child(Element)`, `.append(std::vector<Element>)`, `.when(bool, fn(Element&))`.

### Overlays

- `.anchor("trigger-key", Placement::BottomStart, gap)` — anchored top-layer element.
- `.place(Placement, gap)` — `Top/Bottom/Left/Right` with `Start/End/Center` variants;
  flips and clamps at screen edges.
- `.match_anchor_width(bool)` — width follows the anchor (Select, Combobox, menus).
- `.as_modal(bool, backdropColor)` — centers, traps focus and hit testing, optional backdrop.
- `.dismiss_outside(bool)`, `.dismiss_escape(bool)`, `.on_dismiss(fn)`.
- `.absolute(x, y).w(w)` on an overlay positions it at a fixed screen rect.
- `.z(v)` orders overlays (higher in front, equal keeps order); nested overlays always paint
  above their parent regardless of their own `z`.
- `.backdropBlur(weight = 1.5f)` — blur what is behind the overlay before its backdrop
  color and content. Modal overlays blur the full screen; non-modal overlays blur their own
  rect. Off by default. Kit overlays expose it as `.backdropBlur(weight)`.

## Layout rules

- Flexbox subset: row/column, row wrap, gap, grow/shrink, min/max, padding/margin, justify,
  align, align-self, absolute positioning, clipping, vertical scroll.
- `flexShrink` defaults to `0`. Use `.flex_1()` or `.shrink()` in tight rows so children can
  shrink. `.flex_1()` also sets basis 0 and min size 0.
- Text is single-line unless `.wrap()`; wrapping uses the container width.
- Layout uses real screen pixels from `RsGlobal.maximumWidth/Height`. Sizes you pass are
  pixels, not 640×448 grid units. For resolution-independent layouts use `w_full`, `flex_1`
  and `justify_center`/`items_center`.

## Runtime

`core::Runtime` drives each frame between `BeginFrame` and `EndFrame`. It resolves element
ids, lays out roots and overlays, handles editing, mouse and navigation input, updates
interaction state, runs press callbacks and paints. Input bindings are listed in
[input.md](input.md).

- Focus order follows paint order (ascending `.z()`, tree order within equal `z`). Modal
  overlays restrict focus to their subtree; open anchored overlays keep arrow navigation
  inside their items.
- State store: `core::state::GetBool/SetBool/GetFloat/SetFloat/GetInt/SetInt/ToggleBool(key, ...)`.
- `core::Runtime::Get().RectOfKey(key, rect)` — previous frame's rect for a key.
- `core::Runtime::Get().RequestFocus(key)` — move roving focus.

## Headless helpers

```cpp
core::headless::Pressable(content, onPress, disabled, focusable); // press + focus wrapper
core::headless::Disclosure disclosure(&open);  // isOpen() / toggle() / set()
core::headless::RovingFocus::Set("key");       // request focus
core::headless::Dismiss::Apply(overlay, onDismiss, outside, escape);
core::headless::FormScope scope("form-key", onSubmit); // reserved, no runtime effect
```

## Example

```cpp
core::div()
    .key("row")
    .flex_row().items_center().gap(token::space::_2())
    .p(token::space::_3())
    .bg(token::card()).border(1, token::border()).rounded(token::radius::lg())
    .shadow(token::shadow::sm())
    .child(core::text("Hello").color(token::card_foreground()).weight(600))
    .on_press([] { /* ... */ })
    .hover_bg(token::accent())
    .focus_ring(token::ring(), 2.0f)
    .render();
```
