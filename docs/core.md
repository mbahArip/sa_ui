# Core elements, layout and runtime

`sa_ui::core` is the unstyled layer. Every element is a value-type builder
(`core::div()...`); call `.render()` on each root between `sa_ui::BeginFrame` and
`sa_ui::EndFrame`. `.render()` moves the tree into the frame, so don't use the element
after that.

Core elements paint nothing you didn't ask for: no background, border, radius, shadow or
padding. Text color falls back to the inherited color, then `token::foreground()`.

![Core primitives in the demo](images/core.png)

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
- Spacing: `.gap(v)`, `.p/px/py/pt/pr/pb/pl(v)`, `.m/mx/my/mt/mr/mb/ml(v)`, `.p(Edges)`.
- Position: `.relative()`, `.absolute()`, `.absolute(left, top)`, `.top/right/bottom/left(v)`.
  Absolute children position against the parent's padding box.
- `.hidden()`, `.shown(bool)` — `display: none`; skipped by layout and focus.
- `.clip()` — `overflow: hidden`; `.scroll_y()` — vertical wheel scroll plus clipping.
- `.z(v)` is stored on the style but does not change paint order; elements paint in tree
  order.

### Visuals

- `.bg(CRGBA)`, `.border(width)`, `.border(width, color)`, `.border_color(color)`,
  `.rounded(radius)`, `.shadow(Shadow)`, `.opacity(v)`.
- Rounded corners use a pixel shader with 1px edge AA; radius clamps to half the smaller side.

### Text

- `.color(CRGBA)` / `.text_color(...)`, `.font(id)`, `.text_size(px)`,
  `.text_left()/.text_center()/.text_right()`, `.wrap(bool)`, `.truncate(bool)`.
  `truncate()` keeps the text on one line and clips at the rect edge; the D3DX path strips
  `DT_END_ELLIPSIS`, so no ellipsis character is drawn.
- `.weight(100..900)`, `.bold()` (700), `.italic(bool)`. Default is weight 400, upright.
  Source Sans Pro snaps to its available weights (200/300/400/600/700/900). Native CFont
  text ignores weight and italic.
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

## Layout rules

- Flexbox subset: row/column, row wrap, gap, grow/shrink, min/max, padding/margin, justify,
  align, align-self, absolute positioning, clipping, vertical scroll.
- `flexShrink` defaults to `0`. Use `.flex_1()` or `.shrink()` in tight rows so children can
  shrink. `.flex_1()` also sets basis 0 and min size 0.
- Text is single-line unless `.wrap()`; wrapping uses the container width.
- `.z()` is stored but paint order follows tree order.
- Layout uses real screen pixels from `RsGlobal.maximumWidth/Height`. Sizes you pass are
  pixels, not 640×448 grid units. For resolution-independent layouts use `w_full`, `flex_1`
  and `justify_center`/`items_center`.

## Runtime

`core::Runtime` drives each frame between `BeginFrame` and `EndFrame`:

- Layout → navigation → hover/press → paint → cursor.
- Focus order is tree traversal; modal overlays restrict focus to their subtree; open
  anchored overlays keep arrow navigation inside their items.
- Keyboard/gamepad: D-pad/arrows move focus; Enter/Cross activates or starts editing;
  Left/Right adjusts focused `on_adjust` controls; L1/R1 jumps focus; Esc/Circle closes
  overlays or cancels editing; wheel scrolls the hovered `.scroll_y()` ancestor and focused
  items scroll into view.
- State store: `core::state::GetBool/SetBool/GetFloat/SetFloat/GetInt/SetInt/ToggleBool(key, ...)`.
- `core::Runtime::Get().RectOfKey(key, rect)` — previous frame's rect for a key.
- `core::Runtime::Get().RequestFocus(key)` — move roving focus.
- `core::MouseX()`, `core::MouseY()` — pointer position.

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
