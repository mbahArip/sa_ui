#pragma once
#include <plugin.h>
#include "CRGBA.h"
#include "CRect.h"
#include "Token.h"
#include "LayoutContext.h"
#include <algorithm>

namespace sa_ui {

enum class Position {
    Relative,
    Absolute
};

enum class Justify {
    Start,
    Center,
    End,
    Between,
    Around
};

enum class Align {
    Start,
    Center,
    End,
    Stretch
};

enum class TextAlign {
    Left,
    Center,
    Right
};

enum class Overflow {
    Visible,
    Hidden
};

struct Style {
    // Sizing
    float width{0.0f};          // 0.0f = auto / content / flex-1
    float height{0.0f};         // 0.0f = auto content height
    float minWidth{0.0f};
    float maxWidth{0.0f};
    float minHeight{0.0f};
    float maxHeight{0.0f};

    // Spacing
    float padding{0.0f};        // Shorthand for all sides
    float paddingX{0.0f};
    float paddingY{0.0f};
    float margin{0.0f};         // Shorthand for all margins
    float marginX{0.0f};
    float marginY{0.0f};

    // Flex layout
    FlexDirection flexDirection{FlexDirection::Column};
    float gap{0.0f};
    Justify justify{Justify::Start};
    Align align{Align::Start};
    float flexGrow{0.0f};

    // Positioning
    Position position{Position::Relative};
    float top{0.0f};
    float left{0.0f};
    float right{0.0f};
    float bottom{0.0f};
    int zIndex{0};

    // Appearance & Border
    CRGBA backgroundColor{0, 0, 0, 0};
    CRGBA borderColor{0, 0, 0, 0};
    float borderWidth{0.0f};
    float borderRadius{0.0f};

    // Elevation & Visual
    token::Shadow shadow{0.0f, 0.0f, {0, 0, 0, 0}};
    float opacity{1.0f};
    Overflow overflow{Overflow::Visible};

    // Typography
    CRGBA textColor{0, 0, 0, 0};
    TextAlign textAlign{TextAlign::Left};
    bool wrap{false};
    bool truncate{false};

    // Helpers
    float GetPaddingX() const {
        return paddingX > 0.0f ? paddingX : padding;
    }
    float GetPaddingY() const {
        return paddingY > 0.0f ? paddingY : padding;
    }
    float GetMarginX() const {
        return marginX > 0.0f ? marginX : margin;
    }
    float GetMarginY() const {
        return marginY > 0.0f ? marginY : margin;
    }
};

} // namespace sa_ui
