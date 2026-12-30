#pragma once

#include "../platform/Font.h"
#include "CRGBA.h"
#include <string>

namespace sa_ui {

struct Shadow {
    float blur{0.0f};
    float offsetY{0.0f};
    CRGBA color{0, 0, 0, 0};
};

// All visual tokens live here. Every field is overridable and every core/kit
// style resolves through token:: getters at draw time, so a single SetTheme()
// updates core defaults and kit components together.
struct Theme {
    // Background & surfaces
    CRGBA background{9, 9, 11, 240};
    CRGBA foreground{250, 250, 250, 255};
    CRGBA card{24, 24, 27, 255};
    CRGBA cardForeground{250, 250, 250, 255};
    CRGBA popover{24, 24, 27, 255};
    CRGBA popoverForeground{250, 250, 250, 255};

    // Actions
    CRGBA primary{250, 250, 250, 255};
    CRGBA primaryForeground{9, 9, 11, 255};
    CRGBA secondary{39, 39, 42, 255};
    CRGBA secondaryForeground{244, 244, 245, 255};

    // Utility & states
    CRGBA muted{39, 39, 42, 255};
    CRGBA mutedForeground{161, 161, 170, 255};
    CRGBA accent{39, 39, 42, 255};
    CRGBA accentForeground{250, 250, 250, 255};
    CRGBA destructive{239, 68, 68, 255};
    CRGBA destructiveForeground{250, 250, 250, 255};
    CRGBA success{34, 197, 94, 255};
    CRGBA warning{234, 179, 8, 255};

    // Borders & rings
    CRGBA border{39, 39, 42, 255};
    CRGBA input{39, 39, 42, 255};
    CRGBA ring{59, 130, 246, 255};

    // Charts
    CRGBA chart1{239, 68, 68, 255};
    CRGBA chart2{34, 197, 94, 255};
    CRGBA chart3{59, 130, 246, 255};
    CRGBA chart4{234, 179, 8, 255};
    CRGBA chart5{168, 85, 247, 255};

    // Sidebar
    CRGBA sidebar{24, 24, 27, 255};
    CRGBA sidebarForeground{250, 250, 250, 255};
    CRGBA sidebarPrimary{250, 250, 250, 255};
    CRGBA sidebarPrimaryForeground{9, 9, 11, 255};
    CRGBA sidebarAccent{39, 39, 42, 255};
    CRGBA sidebarAccentForeground{250, 250, 250, 255};
    CRGBA sidebarBorder{39, 39, 42, 255};
    CRGBA sidebarRing{59, 130, 246, 255};

    // Spacing scale (px). Index matches token::space names:
    // 0, 0.5, 1, 1.5, 2, 2.5, 3, 3.5, 4, 5, 6, 7, 8, 9, 10, 12, 14, 16, 20
    float space[19] = {
        0.0f, 2.0f, 4.0f, 6.0f, 8.0f, 10.0f, 12.0f, 14.0f, 16.0f,
        20.0f, 24.0f, 28.0f, 32.0f, 36.0f, 40.0f, 48.0f, 56.0f, 64.0f, 80.0f
    };

    // Radius base; the full scale derives from this one token.
    float radius{8.0f};

    // Shadows
    Shadow shadowSm{3.0f, 1.0f, CRGBA{0, 0, 0, 40}};
    Shadow shadowMd{6.0f, 2.0f, CRGBA{0, 0, 0, 70}};
    Shadow shadowLg{14.0f, 4.0f, CRGBA{0, 0, 0, 110}};
    Shadow shadowXl{20.0f, 6.0f, CRGBA{0, 0, 0, 150}};

    // Typography
    std::string fontDefault{"default"};
    std::string fontHeading{"default"};
    std::string fontMono{"default"};
    // Icon font ID registered by platform::IconManager (Lucide default).
    std::string fontIcons{"icons"};
    platform::GameFontStyle fontHeader{platform::GameFontStyle::Pricedown};
    platform::GameFontStyle fontLabel{platform::GameFontStyle::Menu};
    platform::GameFontStyle fontSubtitle{platform::GameFontStyle::Subtitle};
    platform::GameFontStyle fontStyledHeader{platform::GameFontStyle::Gothic};
    int textXs{11};
    int textSm{13};
    int textBase{15};
    int textLg{17};
    int textXl{20};
    int textXl2{24};

    // Motion (ms)
    int motionFast{120};
    int motionNormal{200};
    int motionSlow{320};

    // Behaviour & effects
    bool slowTimeWhenOpen{false};
    float timeScaleOnOpen{0.0f};
    bool showBackdropOverlay{true};
    CRGBA backdropOverlayCol{0, 0, 0, 64};
    bool useGameDefaultCursor{true};

    static Theme ZincDark() {
        return Theme{};
    }

    static Theme ZincLight() {
        Theme t;
        t.background = CRGBA{255, 255, 255, 240};
        t.foreground = CRGBA{9, 9, 11, 255};
        t.card = CRGBA{255, 255, 255, 255};
        t.cardForeground = CRGBA{9, 9, 11, 255};
        t.popover = CRGBA{255, 255, 255, 255};
        t.popoverForeground = CRGBA{9, 9, 11, 255};
        t.primary = CRGBA{24, 24, 27, 255};
        t.primaryForeground = CRGBA{250, 250, 250, 255};
        t.secondary = CRGBA{244, 244, 245, 255};
        t.secondaryForeground = CRGBA{24, 24, 27, 255};
        t.muted = CRGBA{244, 244, 245, 255};
        t.mutedForeground = CRGBA{113, 113, 122, 255};
        t.accent = CRGBA{244, 244, 245, 255};
        t.accentForeground = CRGBA{24, 24, 27, 255};
        t.destructive = CRGBA{239, 68, 68, 255};
        t.destructiveForeground = CRGBA{250, 250, 250, 255};
        t.border = CRGBA{228, 228, 231, 255};
        t.input = CRGBA{228, 228, 231, 255};
        t.ring = CRGBA{59, 130, 246, 255};
        t.sidebar = CRGBA{250, 250, 250, 255};
        t.sidebarForeground = CRGBA{9, 9, 11, 255};
        t.sidebarPrimary = CRGBA{24, 24, 27, 255};
        t.sidebarPrimaryForeground = CRGBA{250, 250, 250, 255};
        t.sidebarAccent = CRGBA{244, 244, 245, 255};
        t.sidebarAccentForeground = CRGBA{24, 24, 27, 255};
        t.sidebarBorder = CRGBA{228, 228, 231, 255};
        t.sidebarRing = CRGBA{59, 130, 246, 255};
        t.backdropOverlayCol = CRGBA{0, 0, 0, 96};
        return t;
    }

    static Theme SlateDark() {
        Theme t;
        t.background = CRGBA{2, 6, 23, 240};
        t.foreground = CRGBA{248, 250, 252, 255};
        t.card = CRGBA{15, 23, 42, 255};
        t.cardForeground = CRGBA{248, 250, 252, 255};
        t.popover = CRGBA{15, 23, 42, 255};
        t.popoverForeground = CRGBA{248, 250, 252, 255};
        t.primary = CRGBA{248, 250, 252, 255};
        t.primaryForeground = CRGBA{15, 23, 42, 255};
        t.secondary = CRGBA{30, 41, 59, 255};
        t.secondaryForeground = CRGBA{248, 250, 252, 255};
        t.muted = CRGBA{30, 41, 59, 255};
        t.mutedForeground = CRGBA{148, 163, 184, 255};
        t.accent = CRGBA{30, 41, 59, 255};
        t.accentForeground = CRGBA{248, 250, 252, 255};
        t.border = CRGBA{30, 41, 59, 255};
        t.input = CRGBA{30, 41, 59, 255};
        t.ring = CRGBA{56, 189, 248, 255};
        t.sidebar = CRGBA{15, 23, 42, 255};
        t.sidebarForeground = CRGBA{248, 250, 252, 255};
        t.sidebarPrimary = CRGBA{56, 189, 248, 255};
        t.sidebarPrimaryForeground = CRGBA{2, 6, 23, 255};
        t.sidebarAccent = CRGBA{30, 41, 59, 255};
        t.sidebarAccentForeground = CRGBA{248, 250, 252, 255};
        t.sidebarBorder = CRGBA{30, 41, 59, 255};
        t.sidebarRing = CRGBA{56, 189, 248, 255};
        return t;
    }

    static Theme NeutralDark() {
        Theme t;
        t.background = CRGBA{10, 10, 10, 245};
        t.foreground = CRGBA{250, 250, 250, 255};
        t.card = CRGBA{23, 23, 23, 255};
        t.cardForeground = CRGBA{250, 250, 250, 255};
        t.popover = CRGBA{23, 23, 23, 255};
        t.popoverForeground = CRGBA{250, 250, 250, 255};
        t.primary = CRGBA{229, 229, 229, 255};
        t.primaryForeground = CRGBA{23, 23, 23, 255};
        t.secondary = CRGBA{38, 38, 38, 255};
        t.secondaryForeground = CRGBA{250, 250, 250, 255};
        t.muted = CRGBA{38, 38, 38, 255};
        t.mutedForeground = CRGBA{161, 161, 161, 255};
        t.accent = CRGBA{38, 38, 38, 255};
        t.accentForeground = CRGBA{250, 250, 250, 255};
        t.destructive = CRGBA{255, 100, 103, 255};
        t.destructiveForeground = CRGBA{250, 250, 250, 255};
        t.border = CRGBA{255, 255, 255, 26};
        t.input = CRGBA{255, 255, 255, 38};
        t.ring = CRGBA{115, 115, 115, 255};
        t.radius = 10.0f;
        return t;
    }

    static Theme Cyberpunk() {
        Theme t;
        t.background = CRGBA{10, 10, 20, 245};
        t.foreground = CRGBA{254, 240, 138, 255};
        t.card = CRGBA{18, 18, 36, 255};
        t.cardForeground = CRGBA{254, 240, 138, 255};
        t.popover = CRGBA{18, 18, 36, 255};
        t.popoverForeground = CRGBA{254, 240, 138, 255};
        t.primary = CRGBA{254, 226, 0, 255};
        t.primaryForeground = CRGBA{0, 0, 0, 255};
        t.secondary = CRGBA{0, 240, 255, 255};
        t.secondaryForeground = CRGBA{0, 0, 0, 255};
        t.muted = CRGBA{35, 35, 60, 255};
        t.mutedForeground = CRGBA{160, 160, 190, 255};
        t.accent = CRGBA{35, 35, 60, 255};
        t.accentForeground = CRGBA{254, 240, 138, 255};
        t.border = CRGBA{254, 226, 0, 180};
        t.input = CRGBA{35, 35, 60, 255};
        t.ring = CRGBA{0, 240, 255, 255};
        t.radius = 0.0f;
        t.chart1 = CRGBA{254, 226, 0, 255};
        t.chart2 = CRGBA{0, 240, 255, 255};
        t.chart3 = CRGBA{255, 0, 128, 255};
        t.chart4 = CRGBA{0, 255, 128, 255};
        t.chart5 = CRGBA{180, 0, 255, 255};
        return t;
    }

    // Menyoo-style GTA V menu preset: square corners, translucent black panels,
    // white selected row with black text.
    static Theme GtaV() {
        Theme t;
        t.background = CRGBA{0, 0, 0, 190};
        t.foreground = CRGBA{255, 255, 255, 255};
        t.card = CRGBA{12, 12, 12, 235};
        t.cardForeground = CRGBA{255, 255, 255, 255};
        t.popover = CRGBA{12, 12, 12, 245};
        t.popoverForeground = CRGBA{255, 255, 255, 255};
        t.primary = CRGBA{255, 255, 255, 255};
        t.primaryForeground = CRGBA{0, 0, 0, 255};
        t.secondary = CRGBA{38, 38, 38, 255};
        t.secondaryForeground = CRGBA{255, 255, 255, 255};
        t.muted = CRGBA{24, 24, 24, 255};
        t.mutedForeground = CRGBA{185, 185, 185, 255};
        t.accent = CRGBA{58, 58, 58, 255};
        t.accentForeground = CRGBA{255, 255, 255, 255};
        t.destructive = CRGBA{224, 49, 49, 255};
        t.destructiveForeground = CRGBA{255, 255, 255, 255};
        t.success = CRGBA{34, 197, 94, 255};
        t.warning = CRGBA{255, 184, 0, 255};
        t.border = CRGBA{36, 36, 36, 255};
        t.input = CRGBA{36, 36, 36, 255};
        t.ring = CRGBA{255, 255, 255, 255};
        t.radius = 0.0f;
        t.textBase = 16;
        t.textSm = 14;
        t.backdropOverlayCol = CRGBA{0, 0, 0, 90};
        t.slowTimeWhenOpen = false;
        return t;
    }
};

inline Theme currentTheme = Theme::ZincDark();

inline void SetTheme(const Theme& theme) {
    currentTheme = theme;
}

inline const Theme& GetTheme() {
    return currentTheme;
}

// Scoped token override, restored when the scope leaves scope.
class ThemeScope {
    Theme m_previous;
public:
    explicit ThemeScope(const Theme& theme) : m_previous(currentTheme) {
        currentTheme = theme;
    }
    ~ThemeScope() {
        currentTheme = m_previous;
    }
    ThemeScope(const ThemeScope&) = delete;
    ThemeScope& operator=(const ThemeScope&) = delete;
};

} // namespace sa_ui
