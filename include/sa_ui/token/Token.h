#pragma once

#include "Theme.h"
#include "CRGBA.h"
#include <algorithm>
#include <string>

namespace sa_ui {
namespace token {

inline CRGBA with_alpha(CRGBA c, unsigned char a) {
    c.a = a;
    return c;
}

inline CRGBA mix(CRGBA a, CRGBA b, float t) {
    t = (std::max)(0.0f, (std::min)(1.0f, t));
    return CRGBA{
        static_cast<unsigned char>(a.r + (b.r - a.r) * t),
        static_cast<unsigned char>(a.g + (b.g - a.g) * t),
        static_cast<unsigned char>(a.b + (b.b - a.b) * t),
        static_cast<unsigned char>(a.a + (b.a - a.a) * t)
    };
}

// -------------------------------------------------------------
// Semantic colours (background / foreground pairs)
// -------------------------------------------------------------
inline CRGBA background() { return GetTheme().background; }
inline CRGBA foreground() { return GetTheme().foreground; }
inline CRGBA card() { return GetTheme().card; }
inline CRGBA card_foreground() { return GetTheme().cardForeground; }
inline CRGBA popover() { return GetTheme().popover; }
inline CRGBA popover_foreground() { return GetTheme().popoverForeground; }
inline CRGBA primary() { return GetTheme().primary; }
inline CRGBA primary_foreground() { return GetTheme().primaryForeground; }
inline CRGBA secondary() { return GetTheme().secondary; }
inline CRGBA secondary_foreground() { return GetTheme().secondaryForeground; }
inline CRGBA muted() { return GetTheme().muted; }
inline CRGBA muted_foreground() { return GetTheme().mutedForeground; }
inline CRGBA accent() { return GetTheme().accent; }
inline CRGBA accent_foreground() { return GetTheme().accentForeground; }
inline CRGBA destructive() { return GetTheme().destructive; }
inline CRGBA destructive_foreground() { return GetTheme().destructiveForeground; }
inline CRGBA success() { return GetTheme().success; }
inline CRGBA warning() { return GetTheme().warning; }
inline CRGBA border() { return GetTheme().border; }
inline CRGBA input() { return GetTheme().input; }
inline CRGBA ring() { return GetTheme().ring; }

inline CRGBA chart(int index) {
    const Theme& t = GetTheme();
    switch (index) {
    case 1: return t.chart1;
    case 2: return t.chart2;
    case 3: return t.chart3;
    case 4: return t.chart4;
    default: return t.chart5;
    }
}

inline CRGBA sidebar() { return GetTheme().sidebar; }
inline CRGBA sidebar_foreground() { return GetTheme().sidebarForeground; }
inline CRGBA sidebar_primary() { return GetTheme().sidebarPrimary; }
inline CRGBA sidebar_primary_foreground() { return GetTheme().sidebarPrimaryForeground; }
inline CRGBA sidebar_accent() { return GetTheme().sidebarAccent; }
inline CRGBA sidebar_accent_foreground() { return GetTheme().sidebarAccentForeground; }
inline CRGBA sidebar_border() { return GetTheme().sidebarBorder; }
inline CRGBA sidebar_ring() { return GetTheme().sidebarRing; }

// -------------------------------------------------------------
// Radius scale derived from the single `radius` base token
// -------------------------------------------------------------
namespace radius {
    inline float base() { return GetTheme().radius; }
    inline float none() { return 0.0f; }
    inline float sm() { return GetTheme().radius * 0.6f; }
    inline float md() { return GetTheme().radius * 0.8f; }
    inline float lg() { return GetTheme().radius; }
    inline float xl() { return GetTheme().radius * 1.4f; }
    inline float r2xl() { return GetTheme().radius * 1.8f; }
    inline float r3xl() { return GetTheme().radius * 2.2f; }
    inline float r4xl() { return GetTheme().radius * 2.6f; }
    inline float full() { return 9999.0f; }
}

// -------------------------------------------------------------
// Spacing scale (overridable array)
// -------------------------------------------------------------
namespace space {
    inline float _0() { return GetTheme().space[0]; }
    inline float _0_5() { return GetTheme().space[1]; }
    inline float _1() { return GetTheme().space[2]; }
    inline float _1_5() { return GetTheme().space[3]; }
    inline float _2() { return GetTheme().space[4]; }
    inline float _2_5() { return GetTheme().space[5]; }
    inline float _3() { return GetTheme().space[6]; }
    inline float _3_5() { return GetTheme().space[7]; }
    inline float _4() { return GetTheme().space[8]; }
    inline float _5() { return GetTheme().space[9]; }
    inline float _6() { return GetTheme().space[10]; }
    inline float _7() { return GetTheme().space[11]; }
    inline float _8() { return GetTheme().space[12]; }
    inline float _9() { return GetTheme().space[13]; }
    inline float _10() { return GetTheme().space[14]; }
    inline float _12() { return GetTheme().space[15]; }
    inline float _14() { return GetTheme().space[16]; }
    inline float _16() { return GetTheme().space[17]; }
    inline float _20() { return GetTheme().space[18]; }
    inline float unit(float n) { return n * 4.0f; }
}

// -------------------------------------------------------------
// Shadows
// -------------------------------------------------------------
namespace shadow {
    inline Shadow none() { return Shadow{0.0f, 0.0f, CRGBA{0, 0, 0, 0}}; }
    inline Shadow sm() { return GetTheme().shadowSm; }
    inline Shadow md() { return GetTheme().shadowMd; }
    inline Shadow lg() { return GetTheme().shadowLg; }
    inline Shadow xl() { return GetTheme().shadowXl; }
}

// -------------------------------------------------------------
// Typography
// -------------------------------------------------------------
namespace font {
    inline const std::string& body() { return GetTheme().fontDefault; }
    inline const std::string& heading() { return GetTheme().fontHeading; }
    inline const std::string& mono() { return GetTheme().fontMono; }
    inline const std::string& icons() { return GetTheme().fontIcons; }
    inline platform::GameFontStyle header() { return GetTheme().fontHeader; }
    inline platform::GameFontStyle label() { return GetTheme().fontLabel; }
    inline platform::GameFontStyle subtitle() { return GetTheme().fontSubtitle; }
    inline platform::GameFontStyle styled_header() { return GetTheme().fontStyledHeader; }
}

namespace text {
    inline int xs() { return GetTheme().textXs; }
    inline int sm() { return GetTheme().textSm; }
    inline int base() { return GetTheme().textBase; }
    inline int lg() { return GetTheme().textLg; }
    inline int xl() { return GetTheme().textXl; }
    inline int xl2() { return GetTheme().textXl2; }
}

namespace motion {
    inline int fast() { return GetTheme().motionFast; }
    inline int normal() { return GetTheme().motionNormal; }
    inline int slow() { return GetTheme().motionSlow; }
}

} // namespace token
} // namespace sa_ui
