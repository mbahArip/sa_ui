#pragma once

#include "Common.h"
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace sa_ui {
namespace kit {

// -------------------------------------------------------------
// Typography
// -------------------------------------------------------------
/// Heading level 1: largest heading, weight 600.
inline Element H1(const char* value) {
    return core::text(value).font(token::font::heading()).text_size(token::text::xl2()).weight(600).color(token::foreground());
}
/// Heading level 2, weight 600.
inline Element H2(const char* value) {
    return core::text(value).font(token::font::heading()).text_size(token::text::xl()).weight(600).color(token::foreground());
}
/// Heading level 3, weight 600.
inline Element H3(const char* value) {
    return core::text(value).font(token::font::heading()).text_size(token::text::lg()).weight(600).color(token::foreground());
}
/// Heading level 4, weight 600.
inline Element H4(const char* value) {
    return core::text(value).font(token::font::heading()).text_size(token::text::base()).weight(600).color(token::foreground());
}
/// Paragraph body text; wraps to the available width.
inline Element P(const char* value) {
    return core::text(value).font(token::font::body()).text_size(token::text::base()).color(token::foreground()).wrap();
}
/// Larger muted paragraph for introductions.
inline Element Lead(const char* value) {
    return core::text(value).font(token::font::body()).text_size(token::text::lg()).color(token::muted_foreground()).wrap();
}
/// Small muted text for hints and secondary labels.
inline Element Muted(const char* value) {
    return core::text(value).font(token::font::body()).text_size(token::text::sm()).color(token::muted_foreground()).wrap();
}
/// Small foreground text.
inline Element Small(const char* value) {
    return core::text(value).font(token::font::body()).text_size(token::text::sm()).color(token::foreground());
}
/// Inline code chip in the mono font.
inline Element Code(const char* value) {
    return core::span(value)
        .font(token::font::mono())
        .text_size(token::text::sm())
        .color(token::foreground())
        .bg(token::muted())
        .rounded(token::radius::sm())
        .px(token::space::_1_5())
        .py(token::space::_0_5());
}
/// Inline keyboard keycap.
inline Element Kbd(const char* value) {
    return core::span(value)
        .font(token::font::mono())
        .text_size(token::text::xs())
        .color(token::muted_foreground())
        .bg(token::muted())
        .border(1, token::border())
        .rounded(token::radius::sm())
        .px(token::space::_1_5())
        .py(token::space::_0_5());
}

// -------------------------------------------------------------
// Label / Separator / Skeleton / Spinner / Progress / Avatar
// -------------------------------------------------------------
/// Form field label text.
inline Element Label(const char* value) {
    return core::text(value).font(token::font::body()).text_size(token::text::sm()).color(token::foreground());
}

/// 1px divider line; pass true for vertical.
inline Element Separator(bool vertical = false) {
    if (vertical) return core::div().w(1.0f).h_full().min_h(1.0f).bg(token::border());
    return core::div().w_full().h(1.0f).min_h(1.0f).bg(token::border());
}

/// Muted rounded placeholder block for loading states.
inline Element Skeleton(float width, float height) {
    return core::div().size(width, height).bg(token::muted()).rounded(token::radius::md());
}

/// Animated 8-dot ring loader driven by GetTickCount().
inline Element Spinner(float size = 16.0f, CRGBA color = CRGBA{0, 0, 0, 0}) {
    const CRGBA c = color.a > 0 ? color : token::muted_foreground();
    return core::div().size(size, size).shrink(0.0f).paint([size, c](const core::Rect& rc, const core::InteractionState&) {
        const float cx = rc.centerX();
        const float cy = rc.centerY();
        const float orbit = size * 0.32f;
        const float dotR = (std::max)(1.5f, size * 0.09f);
        const float t = static_cast<float>(GetTickCount() % 900u) / 900.0f;
        for (int i = 0; i < 8; ++i) {
            const float a = 6.2831853f * (static_cast<float>(i) / 8.0f) + t * 6.2831853f;
            const float x = cx + std::cos(a) * orbit;
            const float y = cy + std::sin(a) * orbit;
            const unsigned char alpha = static_cast<unsigned char>(60 + 195 * ((i + static_cast<int>(t * 8.0f)) % 8) / 7);
            core::draw::Dot(x, y, dotR, token::with_alpha(c, alpha));
        }
    });
}

/// Horizontal progress bar (0..1). Optional label row via show_label().
class Progress {
    float m_value{0.0f};
    float m_width{200.0f};
    float m_height{8.0f};
    std::string m_key;
    bool m_showLabel{false};
public:
    explicit Progress(float value = 0.0f) : m_value(value) {}
    Progress& value(float v) { m_value = v; return *this; }
    Progress& width(float w) { m_width = w; return *this; }
    Progress& height(float h) { m_height = h; return *this; }
    Progress& key(const char* k) { m_key = k ? k : ""; return *this; }
    Progress& show_label(bool v = true) { m_showLabel = v; return *this; }
    Element build() const {
        const float ratio = (std::max)(0.0f, (std::min)(1.0f, m_value));
        Element bar = core::div()
            .key(m_key.empty() ? nullptr : m_key.c_str())
            .w(m_width).h(m_height)
            .bg(token::muted()).rounded(token::radius::full()).clip();
        if (ratio > 0.0f) {
            bar.child(core::div().h_full().w((std::max)(m_height, m_width * ratio)).rounded(token::radius::full()).bg(token::primary()));
        }
        if (m_showLabel) {
            const char* pct = "0%";
            char buf[16];
            snprintf(buf, sizeof(buf), "%d%%", static_cast<int>(ratio * 100.0f + 0.5f));
            (void)pct;
            return core::div().flex_col().gap(token::space::_1()).w(m_width)
                .child(core::div().flex_row().justify_between().w_full()
                    .child(core::text("Progress").text_size(token::text::sm()).color(token::muted_foreground()))
                    .child(core::text(buf).text_size(token::text::sm()).color(token::foreground())))
                .child(bar);
        }
        return bar;
    }
};

/// Circular initials avatar; shows up to two characters.
class Avatar {
    std::string m_fallback;
    std::string m_key;
    float m_size{40.0f};
public:
    explicit Avatar(const char* fallback) : m_fallback(fallback ? fallback : "") {}
    Avatar& key(const char* k) { m_key = k ? k : ""; return *this; }
    Avatar& size(float s) { m_size = s; return *this; }
    Element build() const {
        std::string initials = m_fallback;
        if (initials.size() > 2) initials = initials.substr(0, 2);
        return core::div()
            .key(m_key.empty() ? nullptr : m_key.c_str())
            .size(m_size, m_size)
            .bg(token::muted()).rounded(token::radius::full())
            .center().shrink(0.0f)
            .child(core::text(initials).text_size(token::text::sm()).color(token::muted_foreground()));
    }
};

// -------------------------------------------------------------
// Badge
// -------------------------------------------------------------
/// Badge colour variants.
enum class BadgeVariant { Default, Secondary, Destructive, Outline };

/// Small pill label with variant colours.
class Badge {
    std::string m_label;
    BadgeVariant m_variant{BadgeVariant::Default};
public:
    explicit Badge(const char* label) : m_label(label ? label : "") {}
    Badge& variant(BadgeVariant v) { m_variant = v; return *this; }
    Element build() const {
        Element e = core::span(m_label)
            .items_center()
            .px(token::space::_2()).py(token::space::_0_5())
            .rounded(token::radius::md())
            .text_size(token::text::xs());
        switch (m_variant) {
        case BadgeVariant::Secondary: e.bg(token::secondary()).color(token::secondary_foreground()); break;
        case BadgeVariant::Destructive: e.bg(token::destructive()).color(token::destructive_foreground()); break;
        case BadgeVariant::Outline: e.border(1, token::border()).color(token::foreground()); break;
        default: e.bg(token::primary()).color(token::primary_foreground()); break;
        }
        return e;
    }
};

// -------------------------------------------------------------
// Button (shadcn variants Ã— sizes)
// -------------------------------------------------------------
/// Button visual variants (shadcn set).
enum class ButtonVariant { Default, Destructive, Outline, Secondary, Ghost, Link };
/// Button sizes; Icon* variants are square icon-only buttons.
enum class ButtonSize { Default, Xs, Sm, Lg, Icon, IconXs, IconSm, IconLg };

inline float ButtonHeight(ButtonSize size) {
    switch (size) {
    case ButtonSize::Xs: case ButtonSize::IconXs: return 24.0f;
    case ButtonSize::Sm: case ButtonSize::IconSm: return 32.0f;
    case ButtonSize::Lg: case ButtonSize::IconLg: return 40.0f;
    case ButtonSize::Icon: return 36.0f;
    default: return 36.0f;
    }
}

inline float ButtonPaddingX(ButtonSize size) {
    switch (size) {
    case ButtonSize::Xs: return token::space::_2();
    case ButtonSize::Sm: return token::space::_3();
    case ButtonSize::Lg: return token::space::_6();
    case ButtonSize::Icon: case ButtonSize::IconXs: case ButtonSize::IconSm: case ButtonSize::IconLg: return 0.0f;
    default: return token::space::_4();
    }
}

inline int ButtonTextSize(ButtonSize size) {
    switch (size) {
    case ButtonSize::Xs: return token::text::xs();
    case ButtonSize::Sm: return token::text::sm();
    default: return token::text::base();
    }
}

inline bool IsIconSize(ButtonSize size) {
    return size == ButtonSize::Icon || size == ButtonSize::IconXs || size == ButtonSize::IconSm || size == ButtonSize::IconLg;
}

/// Token-styled button with variants, sizes, loading state and prefix/suffix children.
class Button {    std::string m_label;
    std::string m_key;
    ButtonVariant m_variant{ButtonVariant::Default};
    ButtonSize m_size{ButtonSize::Default};
    bool m_disabled{false};
    bool m_loading{false};
    bool m_fullWidth{false};
    bool m_roundedFull{false};
    std::function<void()> m_onPress;
    std::vector<Element> m_prefix;
    std::vector<Element> m_suffix;

public:
    explicit Button(const char* label = "") : m_label(label ? label : "") {}
    Button& variant(ButtonVariant v) { m_variant = v; return *this; }
    Button& size(ButtonSize s) { m_size = s; return *this; }
    Button& disabled(bool v = true) { m_disabled = v; return *this; }
    Button& loading(bool v = true) { m_loading = v; return *this; }
    Button& key(const char* k) { m_key = k ? k : ""; return *this; }
    Button& on_press(std::function<void()> fn) { m_onPress = std::move(fn); return *this; }
    Button& full_width(bool v = true) { m_fullWidth = v; return *this; }
    Button& rounded_full(bool v = true) { m_roundedFull = v; return *this; }
    Button& prefix(Element e) { m_prefix.push_back(std::move(e)); return *this; }
    Button& suffix(Element e) { m_suffix.push_back(std::move(e)); return *this; }

    Element build() const {
        const bool icon = IsIconSize(m_size);
        const float height = ButtonHeight(m_size);
        const float padX = ButtonPaddingX(m_size);

        Element e = core::div()
            .key(m_key.empty() ? LabelKey("btn", m_label.c_str()) : m_key)
            .flex_row().items_center().justify_center()
            .gap(token::space::_2())
            .h(height)
            .rounded(m_roundedFull ? token::radius::full() : token::radius::md())
            .text_size(ButtonTextSize(m_size));
        if (m_fullWidth) e.w_full();
        if (icon) e.w(height); else e.px(padX);
        e.py(0.0f).shrink(0.0f);

        CRGBA bg{0, 0, 0, 0};
        CRGBA fg = token::primary_foreground();
        bool hasBorder = false;
        CRGBA borderCol = token::border();
        CRGBA hoverBg = bg;
        CRGBA activeBg = bg;
        CRGBA hoverFg = fg;

        switch (m_variant) {
        case ButtonVariant::Destructive:
            bg = token::destructive();
            fg = token::destructive_foreground();
            hoverBg = token::mix(bg, token::background(), 0.15f);
            activeBg = token::mix(bg, token::background(), 0.28f);
            break;
        case ButtonVariant::Outline:
            bg = token::with_alpha(token::background(), 0);
            fg = token::foreground();
            hasBorder = true;
            hoverBg = token::accent();
            activeBg = token::mix(token::accent(), token::foreground(), 0.08f);
            break;
        case ButtonVariant::Secondary:
            bg = token::secondary();
            fg = token::secondary_foreground();
            hoverBg = token::mix(bg, token::foreground(), 0.10f);
            activeBg = token::mix(bg, token::foreground(), 0.18f);
            break;
        case ButtonVariant::Ghost:
            bg = token::with_alpha(token::background(), 0);
            fg = token::foreground();
            hoverBg = token::accent();
            activeBg = token::mix(token::accent(), token::foreground(), 0.08f);
            break;
        case ButtonVariant::Link:
            bg = token::with_alpha(token::background(), 0);
            fg = token::primary();
            hoverFg = token::mix(token::primary(), token::foreground(), 0.2f);
            break;
        default:
            bg = token::primary();
            fg = token::primary_foreground();
            hoverBg = token::mix(bg, token::background(), 0.12f);
            activeBg = token::mix(bg, token::background(), 0.24f);
            break;
        }

        if (bg.a > 0) e.bg(bg);
        e.color(fg);
        if (m_variant == ButtonVariant::Link) e.px(0.0f);
        if (hasBorder) e.border(1, borderCol);
        if (m_variant != ButtonVariant::Link) e.hover_bg(hoverBg).active_bg(activeBg);
        if (m_variant == ButtonVariant::Link) e.hover_fg(hoverFg);
        e.focus_ring(token::ring(), 2.0f);

        if (m_disabled || m_loading) {
            e.disable(true).opacity(0.5f);
        } else if (m_onPress) {
            e.on_press(m_onPress);
        }
        e.focusable(!m_disabled);

        if (m_loading) {
            e.child(Spinner((std::max)(12.0f, height * 0.42f)));
        }
        for (const auto& p : m_prefix) e.child(p);
        if (!m_label.empty()) {
            e.child(core::text(m_label).text_size(ButtonTextSize(m_size)).font(token::font::body()));
        }
        for (const auto& s : m_suffix) e.child(s);
        if (m_loading && m_label.empty()) {
            e.child(core::text("Loading").text_size(ButtonTextSize(m_size)).opacity(0.001f));
        }
        return e;
    }
};

/// Horizontal row grouping related buttons.
inline Element ButtonGroup(std::vector<Element> buttons) {
    Element row = core::div().flex_row().items_center();
    for (auto& b : buttons) row.child(std::move(b));
    return row;
}

// -------------------------------------------------------------
// Card
// -------------------------------------------------------------
/// Surface container (card background, border, radius, shadow) with header/content/footer.
class Card {
    std::string m_key;
    float m_width{0.0f};
    float m_height{0.0f};
    bool m_hasWidth{false};
    bool m_hasHeight{false};
    std::string m_title;
    std::string m_description;
    std::vector<Element> m_header;
    std::vector<Element> m_content;
    std::vector<Element> m_footer;

public:
    Card& key(const char* k) { m_key = k ? k : ""; return *this; }
    Card& w(float v) { m_width = v; m_hasWidth = true; return *this; }
    Card& h(float v) { m_height = v; m_hasHeight = true; return *this; }
    Card& size(float w, float h) { return this->w(w).h(h); }
    Card& title(const char* t) { m_title = t ? t : ""; return *this; }
    Card& description(const char* d) { m_description = d ? d : ""; return *this; }
    Card& header(const char* t, const char* d = nullptr) { return title(t).description(d); }
    Card& header(Element e) { m_header.push_back(std::move(e)); return *this; }
    Card& content(Element e) { m_content.push_back(std::move(e)); return *this; }
    Card& child(Element e) { return content(std::move(e)); }
    Card& footer(Element e) { m_footer.push_back(std::move(e)); return *this; }

    Element build() const {
        Element card = core::div()
            .key(m_key.empty() ? nullptr : m_key.c_str())
            .bg(token::card())
            .border(1, token::border())
            .rounded(token::radius::xl())
            .shadow(token::shadow::sm())
            .color(token::card_foreground());
        if (m_hasWidth) card.w(m_width);
        if (m_hasHeight) card.h(m_height);

        const bool hasHeader = !m_title.empty() || !m_description.empty() || !m_header.empty();
        if (hasHeader) {
            Element h = core::div().flex_col().gap(token::space::_1_5()).p(token::space::_6());
            if (!m_title.empty()) {
                h.child(core::text(m_title).font(token::font::heading()).text_size(token::text::lg()).color(token::card_foreground()));
            }
            if (!m_description.empty()) {
                h.child(core::text(m_description).text_size(token::text::sm()).color(token::muted_foreground()).wrap());
            }
            for (const auto& e : m_header) h.child(e);
            card.child(h);
        }
        if (!m_content.empty()) {
            Element c = core::div().flex_col().gap(token::space::_3()).p(token::space::_6());
            if (hasHeader) c.pt(0.0f);
            for (const auto& e : m_content) c.child(e);
            card.child(c);
        }
        if (!m_footer.empty()) {
            Element f = core::div().flex_row().items_center().gap(token::space::_2()).px(token::space::_6()).pb(token::space::_6());
            for (const auto& e : m_footer) f.child(e);
            card.child(f);
        }
        return card;
    }
};

/// Card heading text (weight 600).
inline Element CardTitle(const char* value) {
    return core::text(value).font(token::font::heading()).text_size(token::text::lg()).weight(600).color(token::card_foreground());
}
/// Card subtitle/description text.
inline Element CardDescription(const char* value) {
    return core::text(value).text_size(token::text::sm()).color(token::muted_foreground()).wrap();
}

// -------------------------------------------------------------
// Alert
// -------------------------------------------------------------
/// Alert callout variants.
enum class AlertVariant { Default, Destructive, Success, Warning };

/// Callout banner with title, description and variant styling.
class Alert {
    AlertVariant m_variant{AlertVariant::Default};
    std::string m_title;
    std::string m_description;
    std::vector<Element> m_children;
public:
    Alert& variant(AlertVariant v) { m_variant = v; return *this; }
    Alert& title(const char* t) { m_title = t ? t : ""; return *this; }
    Alert& description(const char* d) { m_description = d ? d : ""; return *this; }
    Alert& child(Element e) { m_children.push_back(std::move(e)); return *this; }
    Element build() const {
        CRGBA accent = token::card_foreground();
        CRGBA bg = token::card();
        CRGBA borderCol = token::border();
        switch (m_variant) {
        case AlertVariant::Destructive:
            accent = token::destructive();
            bg = token::mix(token::card(), token::destructive(), 0.10f);
            break;
        case AlertVariant::Success:
            accent = token::success();
            bg = token::mix(token::card(), token::success(), 0.10f);
            break;
        case AlertVariant::Warning:
            accent = token::warning();
            bg = token::mix(token::card(), token::warning(), 0.10f);
            break;
        default: break;
        }
        Element a = core::div().flex_row().items_start().gap(token::space::_3())
            .w_full().bg(bg).border(1, borderCol).rounded(token::radius::lg()).p(token::space::_4());
        a.child(core::div().w(2.0f).min_h(16.0f).bg(accent).rounded(token::radius::full()));
        Element body = core::div().flex_col().gap(token::space::_1()).flex_1();
        if (!m_title.empty()) body.child(core::text(m_title).text_size(token::text::base()).color(token::card_foreground()));
        if (!m_description.empty()) body.child(core::text(m_description).text_size(token::text::sm()).color(token::muted_foreground()).wrap());
        for (const auto& c : m_children) body.child(c);
        a.child(body);
        return a;
    }
};

// -------------------------------------------------------------
// AspectRatio / Empty / Item
// -------------------------------------------------------------
/// Reserves a fixed aspect ratio (default 16:9) for a child at a given width.
inline Element AspectRatio(Element child, float ratio = 16.0f / 9.0f, float width = 320.0f) {
    Element box = core::div().w(width).h(width / ratio).clip().rounded(token::radius::md());
    box.child(std::move(child));
    return box;
}

/// Empty-state block: centered title, description and optional content.
class Empty {
    std::string m_title;
    std::string m_description;
    std::vector<Element> m_content;
public:
    Empty& title(const char* t) { m_title = t ? t : ""; return *this; }
    Empty& description(const char* d) { m_description = d ? d : ""; return *this; }
    Empty& content(Element e) { m_content.push_back(std::move(e)); return *this; }
    Element build() const {
        Element e = core::div().flex_col().items_center().justify_center().gap(token::space::_2())
            .w_full().p(token::space::_6());
        if (!m_title.empty()) e.child(core::text(m_title).text_size(token::text::lg()).color(token::foreground()));
        if (!m_description.empty()) e.child(core::text(m_description).text_size(token::text::sm()).color(token::muted_foreground()).wrap());
        for (const auto& c : m_content) e.child(c);
        return e;
    }
};

/// List row with optional prefix/suffix elements, title and description.
class Item {
    std::vector<Element> m_prefix;
    std::vector<Element> m_suffix;
    std::string m_title;
    std::string m_description;
public:
    Item& prefix(Element e) { m_prefix.push_back(std::move(e)); return *this; }
    Item& suffix(Element e) { m_suffix.push_back(std::move(e)); return *this; }
    Item& title(const char* t) { m_title = t ? t : ""; return *this; }
    Item& description(const char* d) { m_description = d ? d : ""; return *this; }
    Element build() const {
        Element row = core::div().flex_row().items_center().gap(token::space::_3()).w_full()
            .rounded(token::radius::md()).p(token::space::_2());
        for (const auto& p : m_prefix) row.child(p);
        Element textCol = core::div().flex_col().gap(token::space::_0_5()).flex_1();
        if (!m_title.empty()) textCol.child(core::text(m_title).text_size(token::text::base()).color(token::foreground()));
        if (!m_description.empty()) textCol.child(core::text(m_description).text_size(token::text::sm()).color(token::muted_foreground()).wrap());
        row.child(textCol);
        for (const auto& s : m_suffix) row.child(s);
        return row;
    }
};

} // namespace kit
} // namespace sa_ui
