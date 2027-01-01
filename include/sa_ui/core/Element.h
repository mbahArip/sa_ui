#pragma once

#include "Types.h"
#include "../platform/Image.h"
#include "../token/Token.h"
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace sa_ui {
namespace core {

inline unsigned int HashKey(const std::string& s) {
    unsigned int hash = 2166136261u;
    for (char c : s) {
        hash ^= static_cast<unsigned char>(c);
        hash *= 16777619u;
    }
    return hash;
}

enum class Kind { Box, Text, Image, Input };

// Value-type UI node. Chain builder methods, then call render() to mount it
// as a frame root between BeginFrame() and EndFrame().
struct Element {
    Kind kind{Kind::Box};
    std::string keyName;
    unsigned int keyId{0};

    Style style;

    // Text content (Kind::Text)
    std::string text;
    // Optional single wide glyph (icon font codepoint, PUA). When non-zero the
    // text node draws this glyph through the wide ID3DXFont path instead of text.
    wchar_t glyphCodepoint{0};

    // Edit binding (Kind::Input)
    char* editBuffer{nullptr};
    size_t editCapacity{0};
    bool multiline{false};
    bool numericOnly{false};
    bool passwordMask{false};
    bool hideText{false};
    std::string placeholderText;

    // Image binding (Kind::Image)
    std::string imageId;
    platform::ImageFit imageFit{platform::ImageFit::Stretch};
    CRGBA imageTint{255, 255, 255, 255};

    // Children & painting
    std::vector<Element> children;
    std::function<void(const Rect&, const InteractionState&)> onPaint;

    // Interaction
    bool canFocus{false};
    bool disabled{false};
    bool defaultAction{false};
    std::function<void()> onPress;
    std::function<void()> onHover;
    std::function<void()> onFocus;
    std::function<void()> onBlur;
    std::function<void()> onChange;
    std::function<void(float, float, const Rect&)> onDrag; // local coords inside the element rect
    std::function<void(float)> onAdjust; // keyboard/gamepad left-right step when focused (delta direction)

    InteractionStyle hoverStyle;
    InteractionStyle activeStyle;
    InteractionStyle focusStyle;

    // Overlay configuration (Kind::Box with isOverlay)
    bool isOverlay{false};
    std::string anchorKey;
    Placement placement{Placement::Bottom};
    float overlayGap{6.0f};
    bool modal{false};
    CRGBA backdropColor{0, 0, 0, 0};
    bool dismissOnOutside{false};
    bool dismissOnEscape{true};
    bool matchAnchorWidth{false};
    std::function<void()> onDismiss;

    // Computed during frame pass (valid for the current frame only)
    Rect rect{};
    Rect clipRect{};
    float measuredWidth{0.0f};
    float measuredHeight{0.0f};
    unsigned int resolvedId{0};
    InteractionState interaction{};
    float scrollContentHeight{0.0f};
    float scrollMax{0.0f};

    // ---------------------------------------------------------
    // Identity
    // ---------------------------------------------------------
    // Stable id for focus, scroll and overlay state across frames. Use for
    // every repeated or dynamic widget; without it the id is derived from tree position.
    Element& key(const char* k) {
        keyName = k ? k : "";
        keyId = keyName.empty() ? 0u : HashKey(keyName);
        return *this;
    }
    Element& key(const std::string& k) { return key(k.c_str()); }
    // Explicit numeric id, for when a string key is not convenient.
    Element& id(unsigned int value) {
        keyId = value;
        return *this;
    }

    // ---------------------------------------------------------
    // Layout
    // ---------------------------------------------------------
    // Main axis. div() defaults to column, span() to row.
    Element& flex_row() { style.direction = FlexDirection::Row; return *this; }
    Element& flex_col() { style.direction = FlexDirection::Column; return *this; }
    // Row wrap: children pack into lines at the container width. Column wrap is unsupported.
    Element& flex_wrap() { style.wrap = FlexWrap::Wrap; return *this; }
    Element& no_wrap() { style.wrap = FlexWrap::NoWrap; return *this; }
    // Gap between children (also between wrapped lines).
    Element& gap(float v) { style.gap = v; return *this; }
    Element& justify(Justify v) { style.justify = v; return *this; }
    Element& items(Align v) { style.alignItems = v; return *this; }
    Element& self(AlignSelf v) { style.alignSelf = v; return *this; }
    Element& justify_start() { style.justify = Justify::Start; return *this; }
    Element& justify_center() { style.justify = Justify::Center; return *this; }
    Element& justify_end() { style.justify = Justify::End; return *this; }
    Element& justify_between() { style.justify = Justify::Between; return *this; }
    Element& justify_around() { style.justify = Justify::Around; return *this; }
    Element& justify_evenly() { style.justify = Justify::Evenly; return *this; }
    Element& items_start() { style.alignItems = Align::Start; return *this; }
    Element& items_center() { style.alignItems = Align::Center; return *this; }
    Element& items_end() { style.alignItems = Align::End; return *this; }
    Element& items_stretch() { style.alignItems = Align::Stretch; return *this; }
    Element& self_center() { style.alignSelf = AlignSelf::Center; return *this; }
    Element& self_start() { style.alignSelf = AlignSelf::Start; return *this; }
    Element& self_end() { style.alignSelf = AlignSelf::End; return *this; }
    Element& self_stretch() { style.alignSelf = AlignSelf::Stretch; return *this; }
    Element& center() { return justify_center().items_center(); }

    // Sizing: 0 = hug content, >0 = fixed px, <0 = fill parent.
    Element& w(float v) { style.width = v; return *this; }
    Element& h(float v) { style.height = v; return *this; }
    Element& size(float w, float h) { style.width = w; style.height = h; return *this; }
    Element& w_full() { style.width = -1.0f; return *this; }
    Element& h_full() { style.height = -1.0f; return *this; }
    Element& size_full() { style.width = -1.0f; style.height = -1.0f; return *this; }
    Element& min_w(float v) { style.minWidth = v; return *this; }
    Element& max_w(float v) { style.maxWidth = v; return *this; }
    Element& min_h(float v) { style.minHeight = v; return *this; }
    Element& max_h(float v) { style.maxHeight = v; return *this; }
    // Flex grow/shrink factors and basis. flex_1() = grow 1, shrink 1, basis 0, min size 0.
    Element& grow(float v = 1.0f) { style.flexGrow = v; return *this; }
    Element& shrink(float v = 1.0f) { style.flexShrink = v; return *this; }
    Element& basis(float v) { style.flexBasis = v; return *this; }
    Element& flex_1() { style.flexGrow = 1.0f; style.flexShrink = 1.0f; style.flexBasisZero = true; style.minWidth = 0.0f; style.minHeight = 0.0f; return *this; }

    // Padding and margin in screen pixels.
    Element& p(float v) { style.padding = {v, v, v, v}; return *this; }
    Element& px(float v) { style.padding.left = v; style.padding.right = v; return *this; }
    Element& py(float v) { style.padding.top = v; style.padding.bottom = v; return *this; }
    Element& pt(float v) { style.padding.top = v; return *this; }
    Element& pr(float v) { style.padding.right = v; return *this; }
    Element& pb(float v) { style.padding.bottom = v; return *this; }
    Element& pl(float v) { style.padding.left = v; return *this; }
    Element& p(Edges e) { style.padding = e; return *this; }
    Element& m(float v) { style.margin = {v, v, v, v}; return *this; }
    Element& mx(float v) { style.margin.left = v; style.margin.right = v; return *this; }
    Element& my(float v) { style.margin.top = v; style.margin.bottom = v; return *this; }
    Element& mt(float v) { style.margin.top = v; return *this; }
    Element& mr(float v) { style.margin.right = v; return *this; }
    Element& mb(float v) { style.margin.bottom = v; return *this; }
    Element& ml(float v) { style.margin.left = v; return *this; }
    Element& m(Edges e) { style.margin = e; return *this; }

    // Absolute children are positioned against the parent's padding box.
    Element& relative() { style.position = Position::Relative; return *this; }
    Element& absolute() { style.position = Position::Absolute; return *this; }
    Element& absolute(float left, float top) {
        style.position = Position::Absolute;
        style.insetLeft = left; style.hasLeft = true;
        style.insetTop = top; style.hasTop = true;
        return *this;
    }
    Element& top(float v) { style.insetTop = v; style.hasTop = true; return *this; }
    Element& right(float v) { style.insetRight = v; style.hasRight = true; return *this; }
    Element& bottom(float v) { style.insetBottom = v; style.hasBottom = true; return *this; }
    Element& left(float v) { style.insetLeft = v; style.hasLeft = true; return *this; }
    // Stacking order within siblings, roots and the overlay layer: higher
    // paints on top and wins hit-testing. Equal z keeps tree order. Focus
    // traversal follows paint order (ascending z). Overlays always paint above
    // non-overlay roots.
    Element& z(int v) { style.zIndex = v; return *this; }
    Element& z_index(int v) { style.zIndex = v; return *this; }
    // display: none — skipped by layout and focus, not painted.
    Element& hidden() { style.display = Display::None; return *this; }
    Element& shown(bool visible) { style.display = visible ? Display::Flex : Display::None; return *this; }

    // ---------------------------------------------------------
    // Visuals (no implicit paint unless set)
    // ---------------------------------------------------------
    // Background fill; alpha 0 leaves the element transparent.
    Element& bg(CRGBA c) { style.background = c; return *this; }
    Element& border(float width = 1.0f) { style.borderWidth = width; return *this; }
    Element& border(float width, CRGBA c) { style.borderWidth = width; style.borderColor = c; return *this; }
    Element& border_color(CRGBA c) { style.borderColor = c; return *this; }
    // Corner radius in pixels; clamped to half the smaller side.
    Element& rounded(float r) { style.radius = r; return *this; }
    Element& shadow(const Shadow& s) { style.shadow = s; return *this; }
    // Frosted-glass blur of what is behind this element's rect (0 = off).
    // On overlays: modal blurs the full screen, non-modal blurs the overlay's own rect.
    Element& backdropBlur(float weight = 1.5f) { style.backdropBlur = weight; return *this; }
    // Blur this element's own content (children and background) instead of what is behind it.
    Element& blur(float weight = 1.5f) { style.blur = weight; return *this; }
    Element& opacity(float v) { style.opacity = v; return *this; }
    // overflow: hidden — children are clipped to the padding box.
    Element& clip() { style.overflow = Overflow::Hidden; return *this; }
    // Vertical wheel scroll + clipping; focused children scroll into view.
    Element& scroll_y() { style.scrollY = true; style.overflow = Overflow::Hidden; return *this; }

    // ---------------------------------------------------------
    // Text
    // ---------------------------------------------------------
    // Text color; alpha 0 falls back to the inherited color, then token::foreground().
    Element& color(CRGBA c) { style.textColor = c; return *this; }
    Element& text_color(CRGBA c) { style.textColor = c; return *this; }
    // Font id from FontManager ("default", "display", "icons", ...).
    Element& font(const std::string& id) { style.fontId = id; return *this; }
    // Pixel size; 0 uses token::text::base().
    Element& text_size(int size) { style.fontSize = size; return *this; }
    // CSS-like weight (100..900); 0 uses the loaded face's default. Source Sans Pro
    // snaps to its available weights (200/300/400/600/700/900).
    Element& weight(int value) { style.fontWeight = value; return *this; }
    Element& bold(bool enabled = true) { style.fontWeight = enabled ? 700 : 0; return *this; }
    Element& italic(bool enabled = true) { style.italic = enabled; return *this; }
    Element& text_center() { style.textAlign = TextAlign::Center; return *this; }
    Element& text_right() { style.textAlign = TextAlign::Right; return *this; }
    Element& text_left() { style.textAlign = TextAlign::Left; return *this; }
    // Word-wrap within the available width. Single-line unless enabled.
    Element& wrap(bool v = true) { style.wrapText = v; return *this; }
    // Single line that clips at the rect edge. The D3DX path strips
    // DT_END_ELLIPSIS, so there is no visible ellipsis character.
    Element& truncate(bool v = true) { style.truncate = v; return *this; }
    // Draw a single wide glyph from an icon font (PUA codepoint).
    Element& glyph(wchar_t codepoint) { glyphCodepoint = codepoint; return *this; }
    // Draw through GTA's native CFont with a specific style (Pricedown/Menu/Subtitle/Gothic).
    Element& game_font(platform::GameFontStyle fontStyle) { style.gameFont = fontStyle; style.textSource = TextSource::Native; return *this; }
    // Force the native CFont backend (same as game_font, keeps current style).
    Element& native() { style.textSource = TextSource::Native; return *this; }
    // Force the D3DX font backend (custom/system fonts).
    Element& custom() { style.textSource = TextSource::Custom; return *this; }

    // ---------------------------------------------------------
    // Interaction
    // ---------------------------------------------------------
    // Can receive keyboard/gamepad focus. Pair with on_press to activate on Enter/Cross.
    Element& focusable(bool v = true) { canFocus = v; return *this; }
    // Disabled: skipped by focus, press and adjust handling. Kit components dim it.
    Element& disable(bool v = true) { disabled = v; return *this; }
    // Input placeholder shown while the bound buffer is empty.
    Element& placeholder(const char* v) { placeholderText = v ? v : ""; return *this; }
    // Input accepts digits, '-', '.' only.
    Element& numeric(bool v = true) { numericOnly = v; return *this; }
    // Input renders its buffer as '*' characters.
    Element& password(bool v = true) { passwordMask = v; return *this; }
    // Input hides the text entirely (still focusable; used by OTP-style widgets).
    Element& hide_text(bool v = true) { hideText = v; return *this; }
    // Callbacks. on_press fires on click or Enter/Cross while focused.
    Element& on_press(std::function<void()> fn) { onPress = std::move(fn); return *this; }
    Element& on_click(std::function<void()> fn) { onPress = std::move(fn); return *this; }
    Element& on_hover(std::function<void()> fn) { onHover = std::move(fn); return *this; }
    Element& on_focus(std::function<void()> fn) { onFocus = std::move(fn); return *this; }
    Element& on_blur(std::function<void()> fn) { onBlur = std::move(fn); return *this; }
    Element& on_change(std::function<void()> fn) { onChange = std::move(fn); return *this; }
    // Drag callback: local x/y inside the element rect plus the rect itself.
    Element& on_drag(std::function<void(float, float, const Rect&)> fn) { onDrag = std::move(fn); return *this; }
    // Left/Right step while focused (sliders, steppers). Argument is the direction delta.
    Element& on_adjust(std::function<void(float)> fn) { onAdjust = std::move(fn); return *this; }
    // Reserved: no implicit Enter default action yet.
    Element& is_default(bool v = true) { defaultAction = v; return *this; }
    // Custom painting hook, called after the element's own visuals with the content rect.
    Element& paint(std::function<void(const Rect&, const InteractionState&)> fn) { onPaint = std::move(fn); return *this; }

    // Input becomes multi-line (textarea). Same as core::textarea().
    Element& textarea_mode(bool v = true) { multiline = v; return *this; }

    // Visual-only state overrides; they never trigger layout.
    Element& hover_bg(CRGBA c) { hoverStyle.background = c; return *this; }
    Element& hover_fg(CRGBA c) { hoverStyle.textColor = c; return *this; }
    Element& hover_border(CRGBA c) { hoverStyle.borderColor = c; return *this; }
    Element& hover_border_width(float v) { hoverStyle.borderWidth = v; return *this; }
    Element& hover_opacity(float v) { hoverStyle.opacity = v; return *this; }
    Element& active_bg(CRGBA c) { activeStyle.background = c; return *this; }
    Element& active_fg(CRGBA c) { activeStyle.textColor = c; return *this; }
    Element& active_border(CRGBA c) { activeStyle.borderColor = c; return *this; }
    Element& active_opacity(float v) { activeStyle.opacity = v; return *this; }
    Element& focus_border(CRGBA c) { focusStyle.borderColor = c; return *this; }
    Element& focus_border_width(float v) { focusStyle.borderWidth = v; return *this; }
    Element& focus_bg(CRGBA c) { focusStyle.background = c; return *this; }
    Element& focus_fg(CRGBA c) { focusStyle.textColor = c; return *this; }
    // Focus ring: sets focus border color and width (default 2px).
    Element& focus_ring(CRGBA c, float width = 2.0f) {
        focusStyle.borderColor = c;
        focusStyle.borderWidth = width;
        return *this;
    }

    // ---------------------------------------------------------
    // Children
    // ---------------------------------------------------------
    // Move a child element into this container. Children render in insertion order.
    Element& child(Element e) { children.push_back(std::move(e)); return *this; }
    Element& append(std::vector<Element> list) {
        for (auto& e : list) children.push_back(std::move(e));
        return *this;
    }
    // Conditional builder: runs fn(*this) only when condition is true.
    Element& when(bool condition, const std::function<void(Element&)>& fn) {
        if (condition) fn(*this);
        return *this;
    }

    // ---------------------------------------------------------
    // Overlay
    // ---------------------------------------------------------
    // Top-layer element anchored to another element's key (or a screen edge via place()).
    Element& anchor(const char* keyName, Placement p = Placement::Bottom, float gapPx = 6.0f) {
        isOverlay = true;
        anchorKey = keyName ? keyName : "";
        placement = p;
        overlayGap = gapPx;
        return *this;
    }
    // Placement relative to the anchor; flips and clamps at screen edges.
    Element& place(Placement p, float gapPx = 6.0f) { placement = p; overlayGap = gapPx; return *this; }
    // Modal overlay: centers, traps focus/hit testing, optional backdrop tint.
    Element& as_modal(bool v = true, CRGBA backdrop = CRGBA{0, 0, 0, 0}) {
        modal = v;
        backdropColor = backdrop;
        return *this;
    }
    // Light dismiss on click outside / ESC or Circle.
    Element& dismiss_outside(bool v = true) { dismissOnOutside = v; return *this; }
    Element& dismiss_escape(bool v = true) { dismissOnEscape = v; return *this; }
    // Popup width follows the anchor element's width (Select, Combobox, DropdownMenu).
    Element& match_anchor_width(bool v = true) { matchAnchorWidth = v; return *this; }
    // Called when the overlay is dismissed; clear your open flag here.
    Element& on_dismiss(std::function<void()> fn) { onDismiss = std::move(fn); return *this; }

    // Mount as a frame root. Defined in Runtime.h.
    void render();
};

// Block/flex container; defaults to column flow.
inline Element div() {
    Element e;
    e.kind = Kind::Box;
    e.style.direction = FlexDirection::Column;
    return e;
}

// Inline-level box: same engine as div(), row flow by default.
inline Element span() {
    Element e;
    e.kind = Kind::Box;
    e.style.direction = FlexDirection::Row;
    e.style.alignItems = Align::Start;
    return e;
}

// Text run drawn with the D3DX font backend. Unstyled until you set color/size/weight.
inline Element text(std::string value) {
    Element e;
    e.kind = Kind::Text;
    e.text = std::move(value);
    return e;
}

// Native GTA CFont text. `fontStyle` picks the game font: Pricedown (display),
// Menu, Subtitle, or Gothic. Defaults to Menu when omitted.
inline Element native_text(std::string value, platform::GameFontStyle fontStyle = platform::GameFontStyle::Menu) {
    Element e = text(std::move(value));
    e.style.gameFont = fontStyle;
    e.style.textSource = TextSource::Native;
    return e;
}

// Inline text shorthand: a text run with inline flow defaults.
inline Element span(std::string value) {
    Element e = text(std::move(value));
    e.style.direction = FlexDirection::Row;
    e.style.alignItems = Align::Start;
    return e;
}

// TXD image; fit is Stretch (default), Contain or Cover.
inline Element image(const char* imageId, platform::ImageFit fit = platform::ImageFit::Stretch) {
    Element e;
    e.kind = Kind::Image;
    e.imageId = imageId ? imageId : "";
    e.imageFit = fit;
    return e;
}

// Single-line editable input bound to a caller buffer (null-terminated). Focusable.
inline Element input(char* buffer, size_t capacity) {
    Element e;
    e.kind = Kind::Input;
    e.editBuffer = buffer;
    e.editCapacity = capacity;
    e.multiline = false;
    e.canFocus = true;
    return e;
}

// Multi-line editable input: Shift+Enter inserts a newline, Enter commits.
inline Element textarea(char* buffer, size_t capacity) {
    Element e = input(buffer, capacity);
    e.multiline = true;
    return e;
}

// Top-layer container. Configure with anchor()/as_modal()/dismiss_* before adding children.
inline Element overlay() {
    Element e = div();
    e.isOverlay = true;
    return e;
}

} // namespace core
} // namespace sa_ui
