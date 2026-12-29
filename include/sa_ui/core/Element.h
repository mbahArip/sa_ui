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
    Element& key(const char* k) {
        keyName = k ? k : "";
        keyId = keyName.empty() ? 0u : HashKey(keyName);
        return *this;
    }
    Element& key(const std::string& k) { return key(k.c_str()); }
    Element& id(unsigned int value) {
        keyId = value;
        return *this;
    }

    // ---------------------------------------------------------
    // Layout
    // ---------------------------------------------------------
    Element& flex_row() { style.direction = FlexDirection::Row; return *this; }
    Element& flex_col() { style.direction = FlexDirection::Column; return *this; }
    Element& flex_wrap() { style.wrap = FlexWrap::Wrap; return *this; }
    Element& no_wrap() { style.wrap = FlexWrap::NoWrap; return *this; }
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
    Element& grow(float v = 1.0f) { style.flexGrow = v; return *this; }
    Element& shrink(float v = 1.0f) { style.flexShrink = v; return *this; }
    Element& basis(float v) { style.flexBasis = v; return *this; }
    Element& flex_1() { style.flexGrow = 1.0f; style.flexShrink = 1.0f; style.flexBasisZero = true; style.minWidth = 0.0f; style.minHeight = 0.0f; return *this; }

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
    Element& z(int v) { style.zIndex = v; return *this; }
    Element& hidden() { style.display = Display::None; return *this; }
    Element& shown(bool visible) { style.display = visible ? Display::Flex : Display::None; return *this; }

    // ---------------------------------------------------------
    // Visuals (no implicit paint unless set)
    // ---------------------------------------------------------
    Element& bg(CRGBA c) { style.background = c; return *this; }
    Element& border(float width = 1.0f) { style.borderWidth = width; return *this; }
    Element& border(float width, CRGBA c) { style.borderWidth = width; style.borderColor = c; return *this; }
    Element& border_color(CRGBA c) { style.borderColor = c; return *this; }
    Element& rounded(float r) { style.radius = r; return *this; }
    Element& shadow(const Shadow& s) { style.shadow = s; return *this; }
    Element& opacity(float v) { style.opacity = v; return *this; }
    Element& clip() { style.overflow = Overflow::Hidden; return *this; }
    Element& scroll_y() { style.scrollY = true; style.overflow = Overflow::Hidden; return *this; }

    // ---------------------------------------------------------
    // Text
    // ---------------------------------------------------------
    Element& color(CRGBA c) { style.textColor = c; return *this; }
    Element& text_color(CRGBA c) { style.textColor = c; return *this; }
    Element& font(const std::string& id) { style.fontId = id; return *this; }
    Element& text_size(int size) { style.fontSize = size; return *this; }
    Element& text_center() { style.textAlign = TextAlign::Center; return *this; }
    Element& text_right() { style.textAlign = TextAlign::Right; return *this; }
    Element& text_left() { style.textAlign = TextAlign::Left; return *this; }
    Element& wrap(bool v = true) { style.wrapText = v; return *this; }
    Element& truncate(bool v = true) { style.truncate = v; return *this; }
    Element& glyph(wchar_t codepoint) { glyphCodepoint = codepoint; return *this; }
    // Force the native GTA CFont backend with a specific game font style.
    Element& game_font(platform::GameFontStyle fontStyle) { style.gameFont = fontStyle; style.textSource = TextSource::Native; return *this; }
    Element& native() { style.textSource = TextSource::Native; return *this; }
    Element& custom() { style.textSource = TextSource::Custom; return *this; }

    // ---------------------------------------------------------
    // Interaction
    // ---------------------------------------------------------
    Element& focusable(bool v = true) { canFocus = v; return *this; }
    Element& disable(bool v = true) { disabled = v; return *this; }
    Element& placeholder(const char* v) { placeholderText = v ? v : ""; return *this; }
    Element& numeric(bool v = true) { numericOnly = v; return *this; }
    Element& password(bool v = true) { passwordMask = v; return *this; }
    Element& hide_text(bool v = true) { hideText = v; return *this; }
    Element& on_press(std::function<void()> fn) { onPress = std::move(fn); return *this; }
    Element& on_click(std::function<void()> fn) { onPress = std::move(fn); return *this; }
    Element& on_hover(std::function<void()> fn) { onHover = std::move(fn); return *this; }
    Element& on_focus(std::function<void()> fn) { onFocus = std::move(fn); return *this; }
    Element& on_blur(std::function<void()> fn) { onBlur = std::move(fn); return *this; }
    Element& on_change(std::function<void()> fn) { onChange = std::move(fn); return *this; }
    Element& on_drag(std::function<void(float, float, const Rect&)> fn) { onDrag = std::move(fn); return *this; }
    Element& on_adjust(std::function<void(float)> fn) { onAdjust = std::move(fn); return *this; }
    Element& is_default(bool v = true) { defaultAction = v; return *this; }
    Element& paint(std::function<void(const Rect&, const InteractionState&)> fn) { onPaint = std::move(fn); return *this; }

    Element& textarea_mode(bool v = true) { multiline = v; return *this; }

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
    Element& focus_ring(CRGBA c, float width = 2.0f) {
        focusStyle.borderColor = c;
        focusStyle.borderWidth = width;
        return *this;
    }

    // ---------------------------------------------------------
    // Children
    // ---------------------------------------------------------
    Element& child(Element e) { children.push_back(std::move(e)); return *this; }
    Element& append(std::vector<Element> list) {
        for (auto& e : list) children.push_back(std::move(e));
        return *this;
    }
    Element& when(bool condition, const std::function<void(Element&)>& fn) {
        if (condition) fn(*this);
        return *this;
    }

    // ---------------------------------------------------------
    // Overlay
    // ---------------------------------------------------------
    Element& anchor(const char* keyName, Placement p = Placement::Bottom, float gapPx = 6.0f) {
        isOverlay = true;
        anchorKey = keyName ? keyName : "";
        placement = p;
        overlayGap = gapPx;
        return *this;
    }
    Element& place(Placement p, float gapPx = 6.0f) { placement = p; overlayGap = gapPx; return *this; }
    Element& as_modal(bool v = true, CRGBA backdrop = CRGBA{0, 0, 0, 0}) {
        modal = v;
        backdropColor = backdrop;
        return *this;
    }
    Element& dismiss_outside(bool v = true) { dismissOnOutside = v; return *this; }
    Element& dismiss_escape(bool v = true) { dismissOnEscape = v; return *this; }
    Element& match_anchor_width(bool v = true) { matchAnchorWidth = v; return *this; }
    Element& on_dismiss(std::function<void()> fn) { onDismiss = std::move(fn); return *this; }

    // Mount as a frame root. Defined in Runtime.h.
    void render();
};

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

inline Element image(const char* imageId, platform::ImageFit fit = platform::ImageFit::Stretch) {
    Element e;
    e.kind = Kind::Image;
    e.imageId = imageId ? imageId : "";
    e.imageFit = fit;
    return e;
}

inline Element input(char* buffer, size_t capacity) {
    Element e;
    e.kind = Kind::Input;
    e.editBuffer = buffer;
    e.editCapacity = capacity;
    e.multiline = false;
    e.canFocus = true;
    return e;
}

inline Element textarea(char* buffer, size_t capacity) {
    Element e = input(buffer, capacity);
    e.multiline = true;
    return e;
}

inline Element overlay() {
    Element e = div();
    e.isOverlay = true;
    return e;
}

} // namespace core
} // namespace sa_ui
