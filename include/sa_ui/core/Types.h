#pragma once

#include "CRGBA.h"
#include "CRect.h"
#include "../token/Theme.h"
#include <algorithm>
#include <optional>
#include <string>
#include <vector>

namespace sa_ui {
namespace core {

struct Rect {
    float left{0.0f};
    float top{0.0f};
    float right{0.0f};
    float bottom{0.0f};
    // Screen-pixel rectangle (left/top/right/bottom). Used for layout and paint rects.

    float width() const { return right - left; }
    float height() const { return bottom - top; }
    float centerX() const { return (left + right) * 0.5f; }
    float centerY() const { return (top + bottom) * 0.5f; }

    bool contains(float x, float y) const {
        return x >= left && x <= right && y >= top && y <= bottom;
    }

    Rect inset(float dx, float dy) const {
        return Rect{left + dx, top + dy, right - dx, bottom - dy};
    }
    Rect inset(float l, float t, float r, float b) const {
        return Rect{left + l, top + t, right - r, bottom - b};
    }
    Rect translated(float dx, float dy) const {
        return Rect{left + dx, top + dy, right + dx, bottom + dy};
    }
    Rect intersect(const Rect& o) const {
        return Rect{
            (std::max)(left, o.left),
            (std::max)(top, o.top),
            (std::min)(right, o.right),
            (std::min)(bottom, o.bottom)
        };
    }
    bool empty() const { return right <= left || bottom <= top; }

    CRect toCRect() const { return CRect(left, top, right, bottom); }
    static Rect fromCRect(const CRect& r) { return Rect{r.left, r.top, r.right, r.bottom}; }
};

// Per-edge pixel insets for padding and margin.
struct Edges {
    float left{0.0f};
    float top{0.0f};
    float right{0.0f};
    float bottom{0.0f};
    static Edges all(float v) { return Edges{v, v, v, v}; }
    static Edges xy(float x, float y) { return Edges{x, y, x, y}; }
};

// Layout enums. Style defaults: Display::Flex, FlexDirection::Column,
// FlexWrap::NoWrap, Justify::Start, Align::Stretch, Position::Relative.
enum class Display { Flex, None };
enum class FlexDirection { Row, Column };
enum class FlexWrap { NoWrap, Wrap };
enum class Justify { Start, Center, End, Between, Around, Evenly };
enum class Align { Start, Center, End, Stretch };
enum class AlignSelf { Auto, Start, Center, End, Stretch };
enum class Position { Relative, Absolute };
enum class Overflow { Visible, Hidden };
enum class TextAlign { Left, Center, Right };
// Auto: custom ID3DXFont first, CFont fallback. Custom/Native force the backend.
enum class TextSource { Auto, Custom, Native };

// Overlay anchor placement relative to the anchor element or screen edge.
enum class Placement {
    Top, Bottom, Left, Right,
    TopStart, TopEnd, BottomStart, BottomEnd,
    LeftStart, LeftEnd, RightStart, RightEnd,
    Center
};

// Interaction flags for the current frame, exposed to paint() callbacks.
struct InteractionState {
    bool hovered{false};
    bool pressed{false};
    bool focused{false};
    bool clicked{false};
};

struct Style {
    // Layout
    Display display{Display::Flex};
    FlexDirection direction{FlexDirection::Column};
    FlexWrap wrap{FlexWrap::NoWrap};
    Justify justify{Justify::Start};
    Align alignItems{Align::Stretch};
    AlignSelf alignSelf{AlignSelf::Auto};

    // Sizing: 0 = auto/hug, >0 = fixed px, <0 = fill parent
    float width{0.0f};
    float height{0.0f};
    float minWidth{0.0f};
    float maxWidth{0.0f};
    float minHeight{0.0f};
    float maxHeight{0.0f};
    float flexGrow{0.0f};
    float flexShrink{0.0f};
    float flexBasis{0.0f};
    bool flexBasisZero{false};
    float gap{0.0f};

    Edges padding{};
    Edges margin{};

    // Positioning
    Position position{Position::Relative};
    float insetTop{0.0f};
    float insetRight{0.0f};
    float insetBottom{0.0f};
    float insetLeft{0.0f};
    bool hasTop{false};
    bool hasRight{false};
    bool hasBottom{false};
    bool hasLeft{false};
    int zIndex{0};

    // Visuals (core defaults paint nothing)
    CRGBA background{0, 0, 0, 0};
    float borderWidth{0.0f};
    CRGBA borderColor{0, 0, 0, 0};
    float radius{0.0f};
    Shadow shadow{};
    float backdropBlur{0.0f}; // frosted backdrop blur behind this element's rect (0 = off)
    float blur{0.0f}; // blur this element's own rendered content (0 = off)
    float opacity{1.0f};
    Overflow overflow{Overflow::Visible};
    bool scrollY{false};

    // Text (textColor alpha 0 resolves to token::foreground())
    CRGBA textColor{0, 0, 0, 0};
    int fontSize{0}; // 0 resolves to token::text::base()
    std::string fontId; // empty resolves to token::font::body()
    int fontWeight{0}; // 0 resolves to the loaded font's base weight (regular = 400)
    bool italic{false};
    TextAlign textAlign{TextAlign::Left};
    TextSource textSource{TextSource::Auto};
    platform::GameFontStyle gameFont{platform::GameFontStyle::Menu}; // used when textSource == Native
    bool wrapText{false};
    bool truncate{false};

    bool isFillWidth() const { return width < 0.0f; }
    bool isFillHeight() const { return height < 0.0f; }
    bool isAutoWidth() const { return width == 0.0f; }
    bool isAutoHeight() const { return height == 0.0f; }
};

// Visual-only overrides applied when an interaction state is active.
// Kept separate from layout so hover/press/focus never trigger re-layout.
struct InteractionStyle {
    std::optional<CRGBA> background;
    std::optional<CRGBA> textColor;
    std::optional<CRGBA> borderColor;
    std::optional<float> borderWidth;
    std::optional<float> radius;
    std::optional<float> opacity;
    std::optional<Shadow> shadow;
};

} // namespace core
} // namespace sa_ui
