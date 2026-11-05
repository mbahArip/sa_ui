#pragma once
#include <plugin.h>
#include "CRGBA.h"
#include "Theme.h"
#include <algorithm>

namespace sa_ui {

namespace token {

// -------------------------------------------------------------
// 1. Semantic Color Tokens (dynamically resolved from active Theme)
// -------------------------------------------------------------
inline CRGBA background()             { return GetTheme().background; }
inline CRGBA foreground()             { return GetTheme().foreground; }
inline CRGBA card()                   { return GetTheme().card; }
inline CRGBA card_foreground()        { return GetTheme().cardForeground; }
inline CRGBA popover()                { return GetTheme().popover; }
inline CRGBA popover_foreground()     { return GetTheme().popoverForeground; }

inline CRGBA primary()                { return GetTheme().primary; }
inline CRGBA primary_foreground()     { return GetTheme().primaryForeground; }
inline CRGBA secondary()              { return GetTheme().secondary; }
inline CRGBA secondary_foreground()   { return GetTheme().secondaryForeground; }
inline CRGBA destructive()            { return GetTheme().destructive; }
inline CRGBA destructive_foreground() { return GetTheme().destructiveForeground; }

inline CRGBA muted()                  { return GetTheme().muted; }
inline CRGBA muted_foreground()       { return GetTheme().mutedForeground; }
inline CRGBA accent()                 { return GetTheme().accent; }
inline CRGBA accent_foreground()      { return GetTheme().accentForeground; }

inline CRGBA border()                 { return GetTheme().border; }
inline CRGBA input()                  { return GetTheme().input; }
inline CRGBA ring()                   { return GetTheme().ring; }

// -------------------------------------------------------------
// 2. Radius Tokens
// -------------------------------------------------------------
namespace radius {
    inline float base() { return GetTheme().radiusLg; }
    inline float none() { return 0.0f; }
    inline float sm()   { return GetTheme().radiusSm; }
    inline float md()   { return GetTheme().radiusMd; }
    inline float lg()   { return GetTheme().radiusLg; }
    inline float xl()   { return GetTheme().radiusLg + 4.0f; }
    inline float full() { return 9999.0f; }
}

// -------------------------------------------------------------
// 3. Spacing Tokens (Tailwind 4px grid)
// -------------------------------------------------------------
namespace space {
    constexpr float _0   = 0.0f;
    constexpr float _0_5 = 2.0f;
    constexpr float _1   = 4.0f;
    constexpr float _1_5 = 6.0f;
    constexpr float _2   = 8.0f;
    constexpr float _2_5 = 10.0f;
    constexpr float _3   = 12.0f;
    constexpr float _3_5 = 14.0f;
    constexpr float _4   = 16.0f;
    constexpr float _5   = 20.0f;
    constexpr float _6   = 24.0f;
    constexpr float _7   = 28.0f;
    constexpr float _8   = 32.0f;
    constexpr float _9   = 36.0f;
    constexpr float _10  = 40.0f;
    constexpr float _12  = 48.0f;
    constexpr float _14  = 56.0f;
    constexpr float _16  = 64.0f;

    constexpr inline float unit(float n) { return n * 4.0f; }
}

// -------------------------------------------------------------
// 4. Shadow Tokens
// -------------------------------------------------------------
struct Shadow {
    float blur{0.0f};
    float offsetY{0.0f};
    CRGBA color{0, 0, 0, 0};
};

namespace shadow {
    inline Shadow none() { return { 0.0f, 0.0f, CRGBA{0, 0, 0, 0} }; }
    inline Shadow sm()   { return { 3.0f, 1.0f, CRGBA{0, 0, 0, 40} }; }
    inline Shadow md()   { return { 6.0f, 2.0f, CRGBA{0, 0, 0, 70} }; }
    inline Shadow lg()   { return { 14.0f, 4.0f, CRGBA{0, 0, 0, 110} }; }
    inline Shadow xl()   { return { 20.0f, 6.0f, CRGBA{0, 0, 0, 150} }; }
}

} // namespace token

} // namespace sa_ui
