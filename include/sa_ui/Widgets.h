#pragma once
#include <plugin.h>
#include <functional>
#include <string>
#include <vector>
#include <unordered_map>
#include <algorithm>
#include <cstdio>
#include "Theme.h"
#include "Token.h"
#include "Style.h"
#include "LayoutContext.h"
#include "Renderer.h"
#include "Font.h"
#include "Input.h"
#include "Image.h"
#include "Primitives.h"
#include "Components.h"

// This header is the canonical implementation surface. It deliberately calls the
// legacy free functions in Components.h (kept as the tested drawing core); those
// are deprecated for callers, not for internal reuse.
#pragma warning(push)
#pragma warning(disable: 4996)

namespace sa_ui {
namespace ui {

// -------------------------------------------------------------
// Shared builder plumbing
// -------------------------------------------------------------
using Variant = ButtonVariant;
using Size = ButtonSize;

// Style is honoured for box geometry only (width/height/absolute position).
// Visual overrides live on the primitives (Surface/Text/Paragraph/Image) and on
// theme tokens; components keep their variant styling so states stay consistent.
// ponytail: per-component color override, add when a real screen needs it.
inline CRect StyleRect(const Style& s, float defaultWidth, float defaultHeight) {
    if (s.position == Position::Absolute) {
        const float w = s.width > 0.0f ? s.width : defaultWidth;
        const float h = s.height > 0.0f ? s.height : defaultHeight;
        return CRect(s.left, s.top, s.left + w, s.top + h);
    }
    return LayoutContext::Next(s.width, s.height > 0.0f ? s.height : defaultHeight);
}

inline float SizeHeight(Size size) {
    switch (size) {
    case Size::Sm: return 28.0f;
    case Size::Lg: return 44.0f;
    default:       return 36.0f;
    }
}

inline bool IsHovered(const CRect& rc) { return sa_ui::Input::IsHovered(rc); }

// -------------------------------------------------------------
// Button
// -------------------------------------------------------------
class Button {
    const char* m_label{""};
    Style m_style{};
    Variant m_variant{Variant::Default};
    Size m_size{Size::Md};
    bool m_disabled{false};
    bool m_loading{false};
    CRect m_rect{};
    bool m_hasRect{false};
    bool m_done{false};
    bool m_clicked{false};

public:
    static Button Make(const char* label) { Button b; b.m_label = label; return b; }
    static Button Make(CRect rect, const char* label) { Button b; b.m_label = label; b.m_rect = rect; b.m_hasRect = true; return b; }

    Button& variant(Variant v) { m_variant = v; return *this; }
    Button& size(Size s) { m_size = s; return *this; }
    Button& disabled(bool d = true) { m_disabled = d; return *this; }
    Button& loading(bool l = true) { m_loading = l; return *this; }
    Button& style(const Style& s) { m_style = s; return *this; }

    bool Evaluate() {
        if (m_done) return m_clicked;
        m_done = true;
        const CRect rc = m_hasRect ? m_rect : StyleRect(m_style, 0.0f, SizeHeight(m_size));
        m_clicked = sa_ui::Button(m_label, rc, m_variant, m_size, m_disabled, m_loading);
        return m_clicked;
    }

    operator bool() { return Evaluate(); }
};

// -------------------------------------------------------------
// Checkbox
// -------------------------------------------------------------
class Checkbox {
    const char* m_label{""};
    bool* m_value{nullptr};
    Style m_style{};
    bool m_done{false};
    bool m_changed{false};

public:
    static Checkbox Make(const char* label, bool* value) { Checkbox c; c.m_label = label; c.m_value = value; return c; }

    Checkbox& style(const Style& s) { m_style = s; return *this; }

    bool Evaluate() {
        if (m_done || !m_value) return m_changed;
        m_done = true;
        const CRect rc = StyleRect(m_style, 0.0f, 22.0f);
        m_changed = sa_ui::Checkbox(m_label, m_value, CVector2D{rc.left, rc.top});
        return m_changed;
    }

    operator bool() { return Evaluate(); }
};

// -------------------------------------------------------------
// Radio (single option) + RadioGroup
// -------------------------------------------------------------
class Radio {
    const char* m_label{""};
    int* m_selection{nullptr};
    int m_value{0};
    Style m_style{};
    bool m_done{false};
    bool m_changed{false};

public:
    static Radio Make(const char* label, int* selection, int value) {
        Radio r; r.m_label = label; r.m_selection = selection; r.m_value = value; return r;
    }

    Radio& style(const Style& s) { m_style = s; return *this; }

    bool Evaluate() {
        if (m_done || !m_selection) return m_changed;
        m_done = true;
        const CRect rc = StyleRect(m_style, 0.0f, 22.0f);
        m_changed = sa_ui::RadioButton(m_label, m_selection, m_value, CVector2D{rc.left, rc.top});
        return m_changed;
    }

    operator bool() { return Evaluate(); }
};

class RadioGroup {
    const char* m_label{""};
    int* m_selection{nullptr};
    std::vector<std::string> m_items{};
    Style m_style{};
    bool m_done{false};
    bool m_changed{false};

public:
    static RadioGroup Make(const char* label, int* selection, std::initializer_list<const char*> items) {
        RadioGroup g; g.m_label = label; g.m_selection = selection;
        for (const char* it : items) g.m_items.emplace_back(it ? it : "");
        return g;
    }

    static RadioGroup Make(const char* label, int* selection, const std::vector<std::string>& items) {
        RadioGroup g; g.m_label = label; g.m_selection = selection; g.m_items = items;
        return g;
    }

    RadioGroup& style(const Style& s) { m_style = s; return *this; }

    bool Evaluate() {
        if (m_done || !m_selection) return m_changed;
        m_done = true;
        const Theme& t = GetTheme();
        if (m_label && m_label[0]) {
            const CRect labelRc = StyleRect(m_style, 0.0f, 16.0f);
            FontManager::DrawGameFont(t.fontSubtitle, m_label, labelRc, t.mutedForeground, 0.28f, 0.82f, ALIGN_LEFT);
        }
        for (size_t i = 0; i < m_items.size(); ++i) {
            const CRect rc = LayoutContext::Next(0.0f, 22.0f);
            if (sa_ui::RadioButton(m_items[i].c_str(), m_selection, static_cast<int>(i), CVector2D{rc.left, rc.top})) {
                m_changed = true;
            }
        }
        return m_changed;
    }

    operator bool() { return Evaluate(); }
};

// -------------------------------------------------------------
// Input (text / number)
// -------------------------------------------------------------
class Input {
    const char* m_label{""};
    char* m_buffer{nullptr};
    size_t m_bufferSize{0};
    const char* m_placeholder{""};
    bool m_numeric{false};
    Style m_style{};
    bool m_done{false};
    bool m_focused{false};

public:
    static Input Make(const char* label, char* buffer, size_t bufferSize) {
        Input i; i.m_label = label; i.m_buffer = buffer; i.m_bufferSize = bufferSize; return i;
    }

    Input& placeholder(const char* p) { m_placeholder = p ? p : ""; return *this; }
    Input& numeric(bool n = true) { m_numeric = n; return *this; }
    Input& style(const Style& s) { m_style = s; return *this; }

    bool Evaluate() {
        if (m_done || !m_buffer || m_bufferSize == 0) return m_focused;
        m_done = true;
        const CRect rc = StyleRect(m_style, 0.0f, 36.0f);
        m_focused = sa_ui::InputText(m_label, m_buffer, m_bufferSize, rc, m_placeholder);
        if (m_numeric) {
            // Strip anything that is not a digit, '-', '.' or a leading '+'
            size_t w = 0;
            for (size_t r = 0; m_buffer[r] != '\0'; ++r) {
                const char c = m_buffer[r];
                const bool keep = (c >= '0' && c <= '9') || c == '-' || c == '.' || (c == '+' && w == 0);
                if (keep) m_buffer[w++] = c;
            }
            m_buffer[w] = '\0';
        }
        return m_focused;
    }

    operator bool() { return Evaluate(); }
};

// -------------------------------------------------------------
// Textarea
// -------------------------------------------------------------
class Textarea {
    const char* m_label{""};
    char* m_buffer{nullptr};
    size_t m_bufferSize{0};
    const char* m_placeholder{""};
    Style m_style{};
    bool m_done{false};
    bool m_focused{false};

public:
    static Textarea Make(const char* label, char* buffer, size_t bufferSize) {
        Textarea a; a.m_label = label; a.m_buffer = buffer; a.m_bufferSize = bufferSize; return a;
    }

    Textarea& placeholder(const char* p) { m_placeholder = p ? p : ""; return *this; }
    Textarea& style(const Style& s) { m_style = s; return *this; }

    bool Evaluate() {
        if (m_done || !m_buffer || m_bufferSize == 0) return m_focused;
        m_done = true;
        const CRect rc = StyleRect(m_style, 0.0f, 96.0f);
        m_focused = sa_ui::Textarea(m_label, m_buffer, m_bufferSize, rc, m_placeholder);
        return m_focused;
    }

    operator bool() { return Evaluate(); }
};

// -------------------------------------------------------------
// Slider
// -------------------------------------------------------------
class Slider {
    const char* m_label{""};
    float* m_value{nullptr};
    SliderProps m_props{};
    Style m_style{};
    bool m_done{false};
    bool m_dragging{false};

public:
    static Slider Make(const char* label, float* value) {
        Slider s; s.m_label = label; s.m_value = value; return s;
    }

    Slider& range(float minValue, float maxValue) { m_props.min = minValue; m_props.max = maxValue; return *this; }
    Slider& step(float s) { m_props.step = s; return *this; }
    Slider& percent() { m_props.type = SliderType::Percent; return *this; }
    Slider& defaultValue(float v) { m_props.defaultValue = v; m_props.hasDefault = true; return *this; }
    Slider& showValue(bool s) { m_props.showValue = s; return *this; }
    Slider& format(const char* f) { m_props.format = f; return *this; }
    Slider& style(const Style& s) { m_style = s; return *this; }

    bool Evaluate() {
        if (m_done || !m_value) return m_dragging;
        m_done = true;
        const CRect rc = StyleRect(m_style, 0.0f, 36.0f);
        m_dragging = sa_ui::Slider(m_label, m_value, m_props, rc);
        return m_dragging;
    }

    operator bool() { return Evaluate(); }
};

// -------------------------------------------------------------
// EnumSelect (arrows + value + dot indicators, loops)
// -------------------------------------------------------------
class EnumSelect {
    const char* m_label{""};
    int* m_index{nullptr};
    std::vector<std::string> m_items{};
    bool m_loop{true};
    bool m_showIndicators{true};
    bool m_disabled{false};
    Style m_style{};
    bool m_done{false};
    bool m_changed{false};

public:
    static EnumSelect Make(const char* label, int* index, std::initializer_list<const char*> items) {
        EnumSelect e; e.m_label = label; e.m_index = index;
        for (const char* it : items) e.m_items.emplace_back(it ? it : "");
        return e;
    }

    static EnumSelect Make(const char* label, int* index, const std::vector<std::string>& items) {
        EnumSelect e; e.m_label = label; e.m_index = index; e.m_items = items;
        return e;
    }

    EnumSelect& loop(bool l = true) { m_loop = l; return *this; }
    EnumSelect& showIndicators(bool s = true) { m_showIndicators = s; return *this; }
    EnumSelect& disabled(bool d = true) { m_disabled = d; return *this; }
    EnumSelect& style(const Style& s) { m_style = s; return *this; }

    bool Evaluate() {
        if (m_done || !m_index || m_items.empty()) return m_changed;
        m_done = true;

        const Theme& t = GetTheme();
        const int count = static_cast<int>(m_items.size());
        if (*m_index < 0) *m_index = 0;
        if (*m_index >= count) *m_index = count - 1;

        const float dotsH = m_showIndicators ? 8.0f : 0.0f;
        const CRect rc = StyleRect(m_style, 0.0f, 30.0f + dotsH);
        const bool hasLabel = (m_label && m_label[0] != '\0');
        const float totalW = rc.right - rc.left;
        const float boxW = hasLabel ? (std::min)(totalW * 0.55f, 240.0f) : totalW;

        if (hasLabel) {
            const CRect labelRc(rc.left, rc.top, rc.right - boxW - 8.0f, rc.top + 30.0f);
            FontManager::Draw("", m_label, labelRc, m_disabled ? t.mutedForeground : t.foreground, ALIGN_LEFT | ALIGN_VCENTER);
        }

        const CRect boxRc(rc.right - boxW, rc.top, rc.right, rc.top + 30.0f);
        const CRect leftRc(boxRc.left, boxRc.top, boxRc.left + 24.0f, boxRc.bottom);
        const CRect rightRc(boxRc.right - 24.0f, boxRc.top, boxRc.right, boxRc.bottom);

        const bool hoveredBox = !m_disabled && IsHovered(boxRc);
        const bool hoveredLeft = !m_disabled && IsHovered(leftRc);
        const bool hoveredRight = !m_disabled && IsHovered(rightRc);

        Renderer::DrawRoundedRect(boxRc, t.card, t.radiusMd);
        Renderer::DrawRoundedBorder(boxRc, t.input, t.radiusMd, 1.0f);

        if (hoveredLeft) Renderer::DrawRoundedRect(leftRc, t.accent, t.radiusMd);
        if (hoveredRight) Renderer::DrawRoundedRect(rightRc, t.accent, t.radiusMd);

        FontManager::Draw("", "<", leftRc, m_disabled ? t.mutedForeground : t.foreground, ALIGN_CENTER | ALIGN_VCENTER);
        FontManager::Draw("", ">", rightRc, m_disabled ? t.mutedForeground : t.foreground, ALIGN_CENTER | ALIGN_VCENTER);

        const CRect valueRc(leftRc.right, boxRc.top, rightRc.left, boxRc.bottom);
        FontManager::Draw("", m_items[*m_index].c_str(), valueRc, m_disabled ? t.mutedForeground : t.foreground, ALIGN_CENTER | ALIGN_VCENTER);

        // D-pad / keyboard cycling
        unsigned int id = HashId(m_label ? m_label : "EnumSelect");
        sa_ui::Input::navList.push_back(id);
        const bool focused = (sa_ui::Input::navFocusId == id);
        if (focused && !m_disabled) {
            Renderer::DrawRoundedBorder(boxRc, t.ring, t.radiusMd, 1.5f);
        }

        const int oldIndex = *m_index;
        if (!m_disabled) {
            if ((hoveredLeft && sa_ui::Input::mouseLeftUp) || (focused && sa_ui::Input::navLeft)) {
                if (m_loop) *m_index = (*m_index - 1 + count) % count;
                else if (*m_index > 0) *m_index -= 1;
            } else if ((hoveredRight && sa_ui::Input::mouseLeftUp) || (focused && sa_ui::Input::navRight)) {
                if (m_loop) *m_index = (*m_index + 1) % count;
                else if (*m_index < count - 1) *m_index += 1;
            }
        }
        m_changed = (*m_index != oldIndex);

        if (m_showIndicators) {
            const float dotR = 2.0f;
            const float gap = 8.0f;
            const float totalDotsW = count * (dotR * 2.0f) + (count - 1) * (gap - dotR * 2.0f);
            float x = boxRc.left + (boxW - totalDotsW) * 0.5f;
            const float y = rc.top + 34.0f;
            for (int i = 0; i < count; ++i) {
                const CRGBA col = (i == *m_index) ? t.primary : t.muted;
                Renderer::DrawDot(CVector2D{x + dotR, y}, dotR, col);
                x += gap;
            }
        }

        return m_changed;
    }

    operator bool() { return Evaluate(); }
};

// -------------------------------------------------------------
// Switch (pill toggle)
// -------------------------------------------------------------
class Switch {
    const char* m_label{""};
    bool* m_value{nullptr};
    bool m_disabled{false};
    Style m_style{};
    bool m_done{false};
    bool m_changed{false};

public:
    static Switch Make(const char* label, bool* value) { Switch s; s.m_label = label; s.m_value = value; return s; }

    Switch& disabled(bool d = true) { m_disabled = d; return *this; }
    Switch& style(const Style& s) { m_style = s; return *this; }

    bool Evaluate() {
        if (m_done || !m_value) return m_changed;
        m_done = true;

        const Theme& t = GetTheme();
        const CRect rc = StyleRect(m_style, 0.0f, 24.0f);
        const float trackW = 40.0f;
        const float trackH = 22.0f;
        const CRect trackRc(rc.right - trackW, rc.top + (rc.bottom - rc.top - trackH) * 0.5f,
                            rc.right, rc.top + (rc.bottom - rc.top - trackH) * 0.5f + trackH);

        if (m_label && m_label[0]) {
            const CRect labelRc(rc.left, rc.top, trackRc.left - 10.0f, rc.bottom);
            FontManager::Draw("", m_label, labelRc, m_disabled ? t.mutedForeground : t.foreground, ALIGN_LEFT | ALIGN_VCENTER);
        }

        unsigned int id = HashId(m_label ? m_label : "Switch");
        sa_ui::Input::navList.push_back(id);
        const bool focused = (sa_ui::Input::navFocusId == id);
        const bool hovered = !m_disabled && IsHovered(trackRc);

        const bool on = *m_value;
        Renderer::DrawRoundedRect(trackRc, on ? t.primary : t.input, trackH * 0.5f);

        const float knobR = trackH * 0.5f - 3.0f;
        const float knobX = on ? (trackRc.right - knobR - 3.0f) : (trackRc.left + knobR + 3.0f);
        Renderer::DrawDot(CVector2D{knobX, trackRc.top + trackH * 0.5f}, knobR,
                          on ? t.primaryForeground : t.mutedForeground);

        if (focused) {
            Renderer::DrawRoundedBorder(trackRc, t.ring, trackH * 0.5f, 1.5f);
        }

        bool toggle = false;
        if (!m_disabled) {
            toggle = (hovered && sa_ui::Input::mouseLeftUp) || (focused && sa_ui::Input::navConfirm);
        }
        if (toggle) {
            *m_value = !*m_value;
            m_changed = true;
        }
        return m_changed;
    }

    operator bool() { return Evaluate(); }
};

// -------------------------------------------------------------
// Progress (UI / menu stat bar)
// -------------------------------------------------------------
class Progress {
    float m_value{0.0f};
    const char* m_label{nullptr};
    bool m_showPercent{true};
    CRGBA m_fill{0, 0, 0, 0};
    Style m_style{};
    bool m_done{false};

public:
    static Progress Make(float value) { Progress p; p.m_value = value; return p; }

    Progress& label(const char* l) { m_label = l; return *this; }
    Progress& showPercent(bool s = true) { m_showPercent = s; return *this; }
    Progress& color(CRGBA c) { m_fill = c; return *this; }
    Progress& style(const Style& s) { m_style = s; return *this; }

    bool Evaluate() {
        if (m_done) return true;
        m_done = true;

        const Theme& t = GetTheme();
        const float clamped = (std::max)(0.0f, (std::min)(1.0f, m_value));

        if (m_label && m_label[0]) {
            const CRect labelRc = StyleRect(m_style, 0.0f, 16.0f);
            FontManager::Draw("", m_label, labelRc, t.mutedForeground, ALIGN_LEFT | ALIGN_VCENTER);
            if (m_showPercent) {
                char buf[16];
                snprintf(buf, sizeof(buf), "%d%%", static_cast<int>(clamped * 100.0f + 0.5f));
                FontManager::Draw("", buf, labelRc, t.mutedForeground, ALIGN_RIGHT | ALIGN_VCENTER);
            }
        }

        const CRect trackRc = StyleRect(m_style, 0.0f, 8.0f);
        Renderer::DrawRoundedRect(trackRc, t.muted, trackRc.bottom - trackRc.top);
        if (clamped > 0.0f) {
            const CRect fillRc(trackRc.left, trackRc.top,
                               trackRc.left + (trackRc.right - trackRc.left) * clamped, trackRc.bottom);
            Renderer::DrawRoundedRect(fillRc, m_fill.a > 0 ? m_fill : t.primary, fillRc.bottom - fillRc.top);
        }
        return true;
    }

    operator bool() { return Evaluate(); }
};

// -------------------------------------------------------------
// Badge
// -------------------------------------------------------------
class Badge {
    const char* m_label{""};
    BadgeVariant m_variant{BadgeVariant::Default};
    Style m_style{};
    bool m_done{false};

public:
    static Badge Make(const char* label) { Badge b; b.m_label = label; return b; }

    Badge& variant(BadgeVariant v) { m_variant = v; return *this; }
    Badge& style(const Style& s) { m_style = s; return *this; }

    bool Evaluate() {
        if (m_done) return true;
        m_done = true;
        const CRect rc = StyleRect(m_style, 0.0f, 20.0f);
        sa_ui::Badge(m_label, rc, m_variant);
        return true;
    }

    operator bool() { return Evaluate(); }
};

// -------------------------------------------------------------
// Tabs (segmented switcher)
// -------------------------------------------------------------
class Tabs {
    std::vector<std::string> m_items{};
    int* m_index{nullptr};
    int m_current{0};
    Style m_style{};
    bool m_done{false};
    int m_result{0};

public:
    static Tabs Make(int* index, std::initializer_list<const char*> items) {
        Tabs t; t.m_index = index;
        for (const char* it : items) t.m_items.emplace_back(it ? it : "");
        return t;
    }

    static Tabs Make(int* index, const std::vector<std::string>& items) {
        Tabs t; t.m_index = index; t.m_items = items; return t;
    }

    Tabs& style(const Style& s) { m_style = s; return *this; }

    int Evaluate() {
        if (m_done) return m_result;
        m_done = true;
        const CRect rc = StyleRect(m_style, 0.0f, 35.0f);
        m_result = sa_ui::Tabs(m_items, m_index ? *m_index : m_current, rc);
        if (m_index) *m_index = m_result;
        return m_result;
    }

    operator int() { return Evaluate(); }
};

// -------------------------------------------------------------
// Collapsible
// -------------------------------------------------------------
class Collapsible {
    const char* m_title{""};
    bool* m_open{nullptr};
    Style m_style{};
    bool m_done{false};
    bool m_clicked{false};

public:
    static Collapsible Make(const char* title, bool* isOpen) {
        Collapsible c; c.m_title = title; c.m_open = isOpen; return c;
    }

    Collapsible& style(const Style& s) { m_style = s; return *this; }

    bool Evaluate() {
        if (m_done || !m_open) return m_clicked;
        m_done = true;
        const CRect rc = StyleRect(m_style, 0.0f, 34.0f);
        m_clicked = sa_ui::Collapsible(m_title, m_open, rc);
        return m_clicked;
    }

    operator bool() { return Evaluate(); }
};

// -------------------------------------------------------------
// Select (dropdown, optional search filter)
// -------------------------------------------------------------
struct SelectState {
    bool open{false};
    int scroll{0};
    bool searchActive{false};
    char search[64]{};
};

inline std::unordered_map<unsigned int, SelectState>& SelectStates() {
    static std::unordered_map<unsigned int, SelectState> s_states;
    return s_states;
}

class Select {
    const char* m_label{""};
    std::vector<std::string> m_items{};
    int* m_index{nullptr};
    const char* m_placeholder{"Select option..."};
    bool m_searchable{false};
    bool m_disabled{false};
    Style m_style{};
    bool m_done{false};
    bool m_changed{false};

public:
    static Select Make(const char* label, int* index, std::initializer_list<const char*> items) {
        Select s; s.m_label = label; s.m_index = index;
        for (const char* it : items) s.m_items.emplace_back(it ? it : "");
        return s;
    }

    static Select Make(const char* label, int* index, const std::vector<std::string>& items) {
        Select s; s.m_label = label; s.m_index = index; s.m_items = items; return s;
    }

    Select& searchable(bool v = true) { m_searchable = v; return *this; }
    Select& placeholder(const char* p) { m_placeholder = p ? p : ""; return *this; }
    Select& disabled(bool d = true) { m_disabled = d; return *this; }
    Select& style(const Style& s) { m_style = s; return *this; }

    bool Evaluate() {
        if (m_done || !m_index) return m_changed;
        m_done = true;

        const Theme& t = GetTheme();
        const CRect rc = StyleRect(m_style, 0.0f, 36.0f);
        unsigned int id = HashId(m_label ? m_label : "Select");
        SelectState& state = SelectStates()[id];

        if (*m_index < 0 || *m_index >= static_cast<int>(m_items.size())) *m_index = -1;

        const bool hovered = !m_disabled && IsHovered(rc);
        Renderer::DrawRoundedRect(rc, t.card, t.radiusMd);
        Renderer::DrawRoundedBorder(rc, hovered ? t.ring : t.input, t.radiusMd, 1.0f);

        const float padX = 12.0f;
        if (m_label && m_label[0]) {
            const CRect labelRc(rc.left + padX, rc.top, rc.left + 140.0f, rc.bottom);
            FontManager::Draw("", m_label, labelRc, t.mutedForeground, ALIGN_LEFT | ALIGN_VCENTER);
        }
        const char* shown = (*m_index >= 0) ? m_items[*m_index].c_str() : m_placeholder;
        const CRGBA shownCol = (*m_index >= 0) ? t.foreground : t.mutedForeground;
        const CRect valueRc(rc.left + 148.0f, rc.top, rc.right - 28.0f, rc.bottom);
        FontManager::Draw("", shown, valueRc, shownCol, ALIGN_LEFT | ALIGN_VCENTER);
        FontManager::Draw("", "v", CRect(rc.right - 24.0f, rc.top, rc.right - 8.0f, rc.bottom), t.mutedForeground, ALIGN_CENTER | ALIGN_VCENTER);

        if (hovered && sa_ui::Input::mouseLeftUp) {
            state.open = !state.open;
            state.scroll = 0;
            if (!state.open) {
                state.search[0] = '\0';
                state.searchActive = false;
            }
        }

        if (state.open) {
            // Filtered view for searchable mode
            std::vector<int> visible;
            const bool filtering = m_searchable && state.search[0] != '\0';
            for (size_t i = 0; i < m_items.size(); ++i) {
                if (!filtering || m_items[i].find(state.search) != std::string::npos) {
                    visible.push_back(static_cast<int>(i));
                }
            }

            const float rowH = 26.0f;
            const int maxRows = 6;
            const float searchH = m_searchable ? 30.0f : 0.0f;
            const int shownRows = (std::min)(maxRows, static_cast<int>(visible.size()));
            const float popH = searchH + 8.0f + rowH * static_cast<float>(shownRows > 0 ? shownRows : 1) + 8.0f;
            const float popTop = rc.bottom + 4.0f;
            const CRect popRc(rc.left, popTop, rc.right, popTop + popH);

            CRect searchRc(popRc.left + 8.0f, popTop + 4.0f, popRc.right - 8.0f, popTop + 4.0f + searchH);

            PushOverlay([this, popRc, searchRc, rowH, maxRows, visible, id, searchH]() {
                const Theme& th = GetTheme();
                Renderer::DrawShadow(popRc, th.radiusMd, 2.0f, CRGBA{0, 0, 0, 120}, 8.0f);
                Renderer::DrawRoundedRect(popRc, th.popover, th.radiusMd);
                Renderer::DrawRoundedBorder(popRc, th.border, th.radiusMd, 1.0f);

                SelectState& st = SelectStates()[id];

                if (searchH > 0.0f) {
                    sa_ui::InputText("##select_search", st.search, sizeof(st.search), searchRc, "Search...");
                }

                const float listTop = popRc.top + (searchH > 0.0f ? searchH + 8.0f : 8.0f);
                const int start = st.scroll;
                const int end = (std::min)(static_cast<int>(visible.size()), start + maxRows);

                if (sa_ui::Input::mouseWheel != 0 && IsHovered(popRc)) {
                    st.scroll -= sa_ui::Input::mouseWheel;
                    if (st.scroll < 0) st.scroll = 0;
                    if (st.scroll > (std::max)(0, static_cast<int>(visible.size()) - maxRows)) {
                        st.scroll = (std::max)(0, static_cast<int>(visible.size()) - maxRows);
                    }
                }

                for (int r = start; r < end; ++r) {
                    const int optionIndex = visible[static_cast<size_t>(r)];
                    const float y = listTop + static_cast<float>(r - start) * rowH;
                    const CRect rowRc(popRc.left + 4.0f, y, popRc.right - 4.0f, y + rowH);
                    const bool rowHovered = IsHovered(rowRc);
                    if (rowHovered) Renderer::DrawRoundedRect(rowRc, th.accent, th.radiusSm);
                    if (m_index && optionIndex == *m_index) {
                        Renderer::DrawRoundedBorder(rowRc, th.ring, th.radiusSm, 1.0f);
                    }
                    FontManager::Draw("", m_items[static_cast<size_t>(optionIndex)].c_str(),
                                      CRect(rowRc.left + 8.0f, rowRc.top, rowRc.right - 8.0f, rowRc.bottom),
                                      th.foreground, ALIGN_LEFT | ALIGN_VCENTER);

                    if (rowHovered && sa_ui::Input::mouseLeftUp && m_index) {
                        *m_index = optionIndex;
                        m_changed = true;
                        st.open = false;
                        st.search[0] = '\0';
                    }
                }
            });
        }

        return m_changed;
    }

    operator bool() { return Evaluate(); }
};

// -------------------------------------------------------------
// Multiselect (dropdown with checkable rows)
// -------------------------------------------------------------
class Multiselect {
    const char* m_label{""};
    std::vector<std::string> m_items{};
    std::vector<bool>* m_selected{nullptr};
    const char* m_placeholder{"Select options..."};
    bool m_searchable{false};
    bool m_disabled{false};
    Style m_style{};
    bool m_done{false};
    bool m_changed{false};

public:
    static Multiselect Make(const char* label, std::vector<bool>* selected, std::initializer_list<const char*> items) {
        Multiselect m; m.m_label = label; m.m_selected = selected;
        for (const char* it : items) m.m_items.emplace_back(it ? it : "");
        return m;
    }

    static Multiselect Make(const char* label, std::vector<bool>* selected, const std::vector<std::string>& items) {
        Multiselect m; m.m_label = label; m.m_selected = selected; m.m_items = items; return m;
    }

    Multiselect& searchable(bool v = true) { m_searchable = v; return *this; }
    Multiselect& placeholder(const char* p) { m_placeholder = p ? p : ""; return *this; }
    Multiselect& disabled(bool d = true) { m_disabled = d; return *this; }
    Multiselect& style(const Style& s) { m_style = s; return *this; }

    bool Evaluate() {
        if (m_done || !m_selected) return m_changed;
        m_done = true;

        const Theme& t = GetTheme();
        if (m_selected->size() != m_items.size()) m_selected->assign(m_items.size(), false);

        const CRect rc = StyleRect(m_style, 0.0f, 36.0f);
        unsigned int id = HashId(m_label ? m_label : "Multiselect");
        SelectState& state = SelectStates()[id];

        const bool hovered = !m_disabled && IsHovered(rc);
        Renderer::DrawRoundedRect(rc, t.card, t.radiusMd);
        Renderer::DrawRoundedBorder(rc, hovered ? t.ring : t.input, t.radiusMd, 1.0f);

        int count = 0;
        for (size_t i = 0; i < m_selected->size(); ++i) if ((*m_selected)[i]) count++;

        if (m_label && m_label[0]) {
            const CRect labelRc(rc.left + 12.0f, rc.top, rc.left + 140.0f, rc.bottom);
            FontManager::Draw("", m_label, labelRc, t.mutedForeground, ALIGN_LEFT | ALIGN_VCENTER);
        }

        char summary[32];
        if (count == 0) snprintf(summary, sizeof(summary), "%s", m_placeholder);
        else snprintf(summary, sizeof(summary), "%d selected", count);

        const CRect valueRc(rc.left + 148.0f, rc.top, rc.right - 28.0f, rc.bottom);
        FontManager::Draw("", summary, valueRc, count > 0 ? t.foreground : t.mutedForeground, ALIGN_LEFT | ALIGN_VCENTER);
        FontManager::Draw("", "v", CRect(rc.right - 24.0f, rc.top, rc.right - 8.0f, rc.bottom), t.mutedForeground, ALIGN_CENTER | ALIGN_VCENTER);

        if (hovered && sa_ui::Input::mouseLeftUp) {
            state.open = !state.open;
            state.scroll = 0;
            if (!state.open) {
                state.search[0] = '\0';
                state.searchActive = false;
            }
        }

        if (state.open) {
            std::vector<int> visible;
            const bool filtering = m_searchable && state.search[0] != '\0';
            for (size_t i = 0; i < m_items.size(); ++i) {
                if (!filtering || m_items[i].find(state.search) != std::string::npos) {
                    visible.push_back(static_cast<int>(i));
                }
            }

            const float rowH = 26.0f;
            const int maxRows = 6;
            const float searchH = m_searchable ? 30.0f : 0.0f;
            const int shownRows = (std::min)(maxRows, static_cast<int>(visible.size()));
            const float popH = searchH + 8.0f + rowH * static_cast<float>(shownRows > 0 ? shownRows : 1) + 8.0f;
            const float popTop = rc.bottom + 4.0f;
            const CRect popRc(rc.left, popTop, rc.right, popTop + popH);
            CRect searchRc(popRc.left + 8.0f, popTop + 4.0f, popRc.right - 8.0f, popTop + 4.0f + searchH);

            PushOverlay([this, popRc, searchRc, rowH, maxRows, visible, id, searchH]() {
                const Theme& th = GetTheme();
                Renderer::DrawShadow(popRc, th.radiusMd, 2.0f, CRGBA{0, 0, 0, 120}, 8.0f);
                Renderer::DrawRoundedRect(popRc, th.popover, th.radiusMd);
                Renderer::DrawRoundedBorder(popRc, th.border, th.radiusMd, 1.0f);

                SelectState& st = SelectStates()[id];
                if (searchH > 0.0f) {
                    sa_ui::InputText("##multi_search", st.search, sizeof(st.search), searchRc, "Search...");
                }

                const float listTop = popRc.top + (searchH > 0.0f ? searchH + 8.0f : 8.0f);
                const int start = st.scroll;
                const int end = (std::min)(static_cast<int>(visible.size()), start + maxRows);

                if (sa_ui::Input::mouseWheel != 0 && IsHovered(popRc)) {
                    st.scroll -= sa_ui::Input::mouseWheel;
                    if (st.scroll < 0) st.scroll = 0;
                    if (st.scroll > (std::max)(0, static_cast<int>(visible.size()) - maxRows)) {
                        st.scroll = (std::max)(0, static_cast<int>(visible.size()) - maxRows);
                    }
                }

                for (int r = start; r < end; ++r) {
                    const int optionIndex = visible[static_cast<size_t>(r)];
                    const float y = listTop + static_cast<float>(r - start) * rowH;
                    const CRect rowRc(popRc.left + 4.0f, y, popRc.right - 4.0f, y + rowH);
                    const bool rowHovered = IsHovered(rowRc);
                    if (rowHovered) Renderer::DrawRoundedRect(rowRc, th.accent, th.radiusSm);

                    const CRect boxRc(rowRc.left + 8.0f, rowRc.top + 5.0f, rowRc.left + 24.0f, rowRc.top + 21.0f);
                    const bool checked = (*m_selected)[static_cast<size_t>(optionIndex)];
                    Renderer::DrawRoundedRect(boxRc, checked ? th.primary : th.card, th.radiusSm);
                    Renderer::DrawRoundedBorder(boxRc, checked ? th.primary : th.input, th.radiusSm, 1.0f);
                    if (checked) {
                        Renderer::DrawCheckmark(CVector2D{boxRc.left + 3.0f, boxRc.top + 3.0f}, 10.0f, th.primaryForeground);
                    }

                    FontManager::Draw("", m_items[static_cast<size_t>(optionIndex)].c_str(),
                                      CRect(boxRc.right + 8.0f, rowRc.top, rowRc.right - 8.0f, rowRc.bottom),
                                      th.foreground, ALIGN_LEFT | ALIGN_VCENTER);

                    if (rowHovered && sa_ui::Input::mouseLeftUp) {
                        (*m_selected)[static_cast<size_t>(optionIndex)] = !checked;
                        m_changed = true;
                    }
                }
            });
        }

        return m_changed;
    }

    operator bool() { return Evaluate(); }
};

// -------------------------------------------------------------
// Tooltip (hover hint, drawn as overlay)
// -------------------------------------------------------------
class Tooltip {
    const char* m_text{""};
    CRect m_anchor{};
    Style m_style{};
    bool m_done{false};

public:
    static Tooltip Make(const char* text, CRect anchor) {
        Tooltip t; t.m_text = text; t.m_anchor = anchor; return t;
    }

    static Tooltip Make(const char* text) {
        Tooltip t; t.m_text = text; return t;
    }

    Tooltip& style(const Style& s) { m_style = s; return *this; }

    bool Evaluate() {
        if (m_done) return true;
        m_done = true;
        if (!m_text || !m_text[0]) return true;

        CRect anchor = m_anchor;
        if (!(anchor.right > anchor.left)) anchor = StyleRect(m_style, 120.0f, 20.0f);
        if (!IsHovered(anchor)) return true;

        const Theme& t = GetTheme();
        const CRect tipRc(anchor.left, anchor.bottom + 6.0f, anchor.left + 220.0f, anchor.bottom + 6.0f + 26.0f);
        PushOverlay([tipRc, text = m_text]() {
            const Theme& th = GetTheme();
            Renderer::DrawShadow(tipRc, th.radiusMd, 2.0f, CRGBA{0, 0, 0, 110}, 6.0f);
            Renderer::DrawRoundedRect(tipRc, th.popover, th.radiusMd);
            Renderer::DrawRoundedBorder(tipRc, th.border, th.radiusMd, 1.0f);
            FontManager::Draw("", text, CRect(tipRc.left + 8.0f, tipRc.top, tipRc.right - 8.0f, tipRc.bottom),
                              th.popoverForeground, ALIGN_LEFT | ALIGN_VCENTER);
        });
        return true;
    }

    operator bool() { return Evaluate(); }
};

// -------------------------------------------------------------
// ColorPicker (RGB channel sliders + preview swatch)
// -------------------------------------------------------------
class ColorPicker {
    const char* m_label{"Color"};
    CRGBA* m_value{nullptr};
    Style m_style{};
    bool m_done{false};
    bool m_changed{false};

public:
    static ColorPicker Make(const char* label, CRGBA* value) {
        ColorPicker c; c.m_label = label; c.m_value = value; return c;
    }

    ColorPicker& style(const Style& s) { m_style = s; return *this; }

    bool Evaluate() {
        if (m_done || !m_value) return m_changed;
        m_done = true;

        const Theme& t = GetTheme();
        if (m_label && m_label[0]) {
            const CRect headerRc = StyleRect(m_style, 0.0f, 18.0f);
            FontManager::Draw("", m_label, headerRc, t.mutedForeground, ALIGN_LEFT | ALIGN_VCENTER);
        }

        float channels[3] = {
            static_cast<float>(m_value->r),
            static_cast<float>(m_value->g),
            static_cast<float>(m_value->b)
        };
        const char* names[3] = { "R", "G", "B" };

        for (int i = 0; i < 3; ++i) {
            char id[32];
            snprintf(id, sizeof(id), "##%s_%s", m_label ? m_label : "color", names[i]);
            const CRect rc = LayoutContext::Next(0.0f, 26.0f);
            if (sa_ui::Slider(id, &channels[i], 0.0f, 255.0f, rc)) {
                m_changed = true;
            }
        }

        m_value->r = static_cast<unsigned char>(channels[0] + 0.5f);
        m_value->g = static_cast<unsigned char>(channels[1] + 0.5f);
        m_value->b = static_cast<unsigned char>(channels[2] + 0.5f);

        const CRect swatchRc = StyleRect(m_style, 0.0f, 24.0f);
        Renderer::DrawRoundedRect(swatchRc, *m_value, t.radiusMd);
        Renderer::DrawRoundedBorder(swatchRc, t.border, t.radiusMd, 1.0f);

        return m_changed;
    }

    operator bool() { return Evaluate(); }
};

// -------------------------------------------------------------
// MenuItem (full-width row; inside Menu it auto-positions)
// -------------------------------------------------------------
class MenuItem {
    const char* m_label{""};
    const char* m_valueText{nullptr};
    MenuItemProps m_props{};
    std::function<void(CRect)> m_control{nullptr};
    CRect m_rect{};
    bool m_hasRect{false};
    bool m_done{false};
    bool m_clicked{false};

public:
    static MenuItem Make(const char* label) { MenuItem m; m.m_label = label; return m; }
    static MenuItem Make(CRect rect, const char* label) {
        MenuItem m; m.m_label = label; m.m_rect = rect; m.m_hasRect = true; return m;
    }

    MenuItem& value(const char* text) { m_valueText = text; m_props.valueText = text; return *this; }
    MenuItem& control(const std::function<void(CRect)>& fn) { m_control = fn; return *this; }
    MenuItem& disabled(bool d = true) { m_props.disabled = d; return *this; }
    MenuItem& wrap(bool w = true) { m_props.wrap = w; return *this; }
    MenuItem& divider(bool d = true) { m_props.showDivider = d; return *this; }
    MenuItem& height(float h) { m_props.height = h; return *this; }
    MenuItem& width(float w) { m_props.width = w; return *this; }

    bool Evaluate() {
        if (m_done) return m_clicked;
        m_done = true;
        CRect rc = m_rect;
        if (!m_hasRect && !g_activeMenu) {
            rc = LayoutContext::Next(m_props.width, m_props.height);
        }
        m_clicked = sa_ui::MenuItem(m_label, rc, m_props, m_control);
        return m_clicked;
    }

    operator bool() { return Evaluate(); }
};

// -------------------------------------------------------------
// Dialog (modal overlay)
// -------------------------------------------------------------
class Dialog {
    const char* m_title{""};
    bool* m_open{nullptr};
    std::function<void(CRect)> m_content{nullptr};
    float m_width{420.0f};
    float m_height{280.0f};
    bool m_done{false};

public:
    static Dialog Make(const char* title, bool* isOpen) {
        Dialog d; d.m_title = title; d.m_open = isOpen; return d;
    }

    Dialog& size(float width, float height) { m_width = width; m_height = height; return *this; }
    Dialog& children(const std::function<void(CRect)>& content) { m_content = content; return *this; }

    void Evaluate() {
        if (m_done || !m_open || !m_content) return;
        m_done = true;
        sa_ui::Dialog(m_title, m_open, m_content, m_width, m_height);
    }
};

// -------------------------------------------------------------
// Separator
// -------------------------------------------------------------
class Separator {
    Style m_style{};
    bool m_done{false};

public:
    static Separator Make() { return Separator{}; }

    Separator& style(const Style& s) { m_style = s; return *this; }

    bool Evaluate() {
        if (m_done) return true;
        m_done = true;
        const CRect rc = StyleRect(m_style, 0.0f, 1.0f);
        Renderer::DrawRect(rc, m_style.borderColor.a > 0 ? m_style.borderColor : GetTheme().border);
        return true;
    }

    operator bool() { return Evaluate(); }
};

// -------------------------------------------------------------
// Card (surface + optional banner, children in a flex column)
// -------------------------------------------------------------
class Card {
    CardPosition m_position{CardPosition::TopLeft};
    float m_marginX{40.0f};
    float m_marginY{40.0f};
    float m_width{400.0f};
    float m_height{300.0f};
    float m_padding{12.0f};
    float m_gap{10.0f};
    const char* m_title{nullptr};
    CardBannerProps m_banner{};
    Style m_style{};
    bool m_done{false};

public:
    static Card Make(float width, float height) {
        Card c; c.m_width = width; c.m_height = height; return c;
    }

    static Card Make(CardPosition position, float width, float height) {
        Card c; c.m_position = position; c.m_width = width; c.m_height = height; return c;
    }

    Card& position(CardPosition p) { m_position = p; return *this; }
    Card& margin(float x, float y) { m_marginX = x; m_marginY = y; return *this; }
    Card& padding(float p) { m_padding = p; return *this; }
    Card& gap(float g) { m_gap = g; return *this; }
    Card& title(const char* t) { m_title = t; return *this; }
    Card& banner(const CardBannerProps& b) { m_banner = b; return *this; }
    Card& style(const Style& s) { m_style = s; return *this; }

    void children(const std::function<void()>& content) {
        if (m_done || !content) return;
        m_done = true;

        const Theme& t = GetTheme();
        CRect rc;
        if (m_style.position == Position::Absolute) {
            rc = CRect(m_style.left, m_style.top, m_style.left + m_width, m_style.top + m_height);
        } else {
            rc = ResolveCardRect(m_position, m_width, m_height, m_marginX, m_marginY);
        }

        Renderer::DrawShadow(rc, t.radiusLg, 6.0f, CRGBA{0, 0, 0, 80});
        Renderer::DrawRoundedRect(rc, m_style.backgroundColor.a > 0 ? m_style.backgroundColor : t.card, t.radiusLg);
        Renderer::DrawRoundedBorder(rc, t.border, t.radiusLg, 1.0f);

        float bannerOffset = 0.0f;
        if (m_banner.height > 0.0f && (m_banner.imageId || m_banner.color.a > 0)) {
            const CRect bannerRc(rc.left, rc.top, rc.right, rc.top + m_banner.height);
            if (m_banner.color.a > 0) Renderer::DrawRoundedRect(bannerRc, m_banner.color, t.radiusLg);
            if (m_banner.imageId && m_banner.imageId[0]) {
                sa_ui::DrawImage(m_banner.imageId, bannerRc, CRGBA{255, 255, 255, 255}, ImageFit::Cover);
            }
            Renderer::DrawRect(CRect(bannerRc.left, bannerRc.bottom - 1.0f, bannerRc.right, bannerRc.bottom), t.border);
            if (m_title && m_title[0]) {
                const DWORD align = (m_banner.align == CardHeaderAlign::Center) ? ALIGN_CENTER :
                                    (m_banner.align == CardHeaderAlign::Right) ? ALIGN_RIGHT : ALIGN_LEFT;
                const CRect titleRc(bannerRc.left + 16.0f, bannerRc.top, bannerRc.right - 16.0f, bannerRc.bottom);
                FontManager::DrawGameFont(t.fontHeader, m_title, titleRc, CRGBA{255, 255, 255, 255}, 0.55f, 1.4f, align);
            }
            bannerOffset = m_banner.height;
        }

        if (m_style.overflow == Overflow::Hidden) {
            Renderer::PushClipRect(rc);
        }

        FlexProps inner;
        inner.rect = CRect(rc.left + m_padding, rc.top + m_padding + bannerOffset,
                           rc.right - m_padding, rc.bottom - m_padding);
        inner.direction = FlexDirection::Column;
        inner.gap = m_gap;
        LayoutContext::BeginFlex(inner);
        content();
        LayoutContext::End();

        if (m_style.overflow == Overflow::Hidden) {
            CFont::RenderFontBuffer();
            Renderer::PopClipRect();
        }
    }

    void Evaluate() {}
};

// -------------------------------------------------------------
// Menu (trainer list manager)
// -------------------------------------------------------------
class Menu {
    MenuProps m_props{};
    bool m_done{false};

public:
    static Menu Make(float width = 380.0f, int maxVisible = 8) {
        Menu m; m.m_props.width = width; m.m_props.maxVisible = maxVisible; return m;
    }

    static Menu Make(const MenuProps& props) { Menu m; m.m_props = props; return m; }

    Menu& position(CardPosition p) { m_props.position = p; return *this; }
    Menu& margin(float x, float y) { m_props.marginX = x; m_props.marginY = y; return *this; }
    Menu& title(const char* t) { m_props.title = t; return *this; }
    Menu& subtitle(const char* s) { m_props.subtitle = s; return *this; }
    Menu& banner(const CardBannerProps& b) { m_props.banner = b; return *this; }
    Menu& maxVisible(int n) { m_props.maxVisible = n; return *this; }
    Menu& footer(bool show = true) { m_props.showFooter = show; return *this; }

    void children(const std::function<void()>& content) {
        if (m_done || !content) return;
        m_done = true;
        sa_ui::Menu(m_props, content);
    }

    void Evaluate() {}
};

// Primitives are already builder-shaped; expose them in this namespace too.
using Surface = sa_ui::Surface;
using Text = sa_ui::Text;
using Paragraph = sa_ui::Paragraph;
using Image = sa_ui::Image;

} // namespace ui
} // namespace sa_ui

#pragma warning(pop)
