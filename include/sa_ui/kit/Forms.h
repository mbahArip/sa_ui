#pragma once

#include "Common.h"
#include "Basics.h"
#include "Icon.h"
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace sa_ui {
namespace kit {

// -------------------------------------------------------------
// Input / Textarea
// -------------------------------------------------------------
inline void StyleInputShell(Element& e) {
    e.h(36.0f)
        .px(token::space::_3())
        .bg(token::card())
        .color(token::foreground())
        .border(1, token::input())
        .rounded(token::radius::md())
        .hover_border(token::muted_foreground())
        .focus_border(token::ring())
        .focus_border_width(2.0f)
        .text_size(token::text::base());
}

/// Single-line text input wrapping core::input with theme styling.
class Input {
    char* m_buffer;
    size_t m_capacity;
    std::string m_key;
    std::string m_placeholder;
    bool m_numeric{false};
    bool m_password{false};
    bool m_disabled{false};
    std::function<void()> m_onChange;

public:
    Input(char* buffer, size_t capacity) : m_buffer(buffer), m_capacity(capacity) {}
    Input& placeholder(const char* v) { m_placeholder = v ? v : ""; return *this; }
    Input& numeric(bool v = true) { m_numeric = v; return *this; }
    Input& password(bool v = true) { m_password = v; return *this; }
    Input& disabled(bool v = true) { m_disabled = v; return *this; }
    Input& key(const char* k) { m_key = k ? k : ""; return *this; }
    Input& on_change(std::function<void()> fn) { m_onChange = std::move(fn); return *this; }
    Element build() const {
        const std::string key = m_key.empty() ? PtrKey("input", m_buffer) : m_key;
        Element e = core::input(m_buffer, m_capacity)
            .key(key)
            .placeholder(m_placeholder.c_str())
            .numeric(m_numeric)
            .password(m_password);
        StyleInputShell(e);
        if (m_disabled) e.disable(true).opacity(0.5f);
        else if (m_onChange) e.on_change(m_onChange);
        return e;
    }
};

/// Multi-line text area wrapping core::textarea.
class Textarea {
    char* m_buffer;
    size_t m_capacity;
    std::string m_key;
    std::string m_placeholder;
    bool m_disabled{false};
    std::function<void()> m_onChange;

public:
    Textarea(char* buffer, size_t capacity) : m_buffer(buffer), m_capacity(capacity) {}
    Textarea& placeholder(const char* v) { m_placeholder = v ? v : ""; return *this; }
    Textarea& disabled(bool v = true) { m_disabled = v; return *this; }
    Textarea& key(const char* k) { m_key = k ? k : ""; return *this; }
    Textarea& on_change(std::function<void()> fn) { m_onChange = std::move(fn); return *this; }
    Element build() const {
        const std::string key = m_key.empty() ? PtrKey("textarea", m_buffer) : m_key;
        Element e = core::textarea(m_buffer, m_capacity).key(key).placeholder(m_placeholder.c_str());
        e.h(96.0f).px(token::space::_3()).py(token::space::_2())
            .bg(token::card()).color(token::foreground())
            .border(1, token::input()).rounded(token::radius::md())
            .hover_border(token::muted_foreground())
            .focus_border(token::ring()).focus_border_width(2.0f)
            .text_size(token::text::base());
        if (m_disabled) e.disable(true).opacity(0.5f);
        else if (m_onChange) e.on_change(m_onChange);
        return e;
    }
};

// -------------------------------------------------------------
// Field
// -------------------------------------------------------------
/// Form field wrapper: label + optional description around one control.
class Field {
    std::string m_label;
    std::string m_description;
    std::string m_error;
    std::vector<Element> m_children;

public:
    Field& label(const char* v) { m_label = v ? v : ""; return *this; }
    Field& description(const char* v) { m_description = v ? v : ""; return *this; }
    Field& error(const char* v) { m_error = v ? v : ""; return *this; }
    Field& child(Element e) { m_children.push_back(std::move(e)); return *this; }
    Element build() const {
        Element col = core::div().flex_col().gap(token::space::_2()).w_full();
        if (!m_label.empty()) col.child(Label(m_label.c_str()));
        for (const auto& c : m_children) col.child(c);
        if (!m_error.empty()) {
            col.child(core::text(m_error).text_size(token::text::sm()).color(token::destructive()).wrap());
        } else if (!m_description.empty()) {
            col.child(core::text(m_description).text_size(token::text::sm()).color(token::muted_foreground()).wrap());
        }
        return col;
    }
};

// -------------------------------------------------------------
// InputGroup
// -------------------------------------------------------------
/// Input with leading/trailing addon elements (icons, units, buttons).
class InputGroup {
    std::vector<Element> m_prefix;
    std::vector<Element> m_suffix;
    std::vector<Element> m_children;

public:
    InputGroup& prefix(Element e) { m_prefix.push_back(std::move(e)); return *this; }
    InputGroup& suffix(Element e) { m_suffix.push_back(std::move(e)); return *this; }
    InputGroup& child(Element e) { e.flex_1(); m_children.push_back(std::move(e)); return *this; }
    Element build() const {
        Element row = core::div().flex_row().items_center().gap(token::space::_2()).w_full();
        for (const auto& p : m_prefix) row.child(p);
        for (const auto& c : m_children) row.child(c);
        for (const auto& s : m_suffix) row.child(s);
        return row;
    }
};

// -------------------------------------------------------------
// Checkbox
// -------------------------------------------------------------
/// Checkbox with label bound to a bool.
class Checkbox {
    bool* m_value;
    std::string m_label;
    std::string m_key;
    bool m_disabled{false};
    std::function<void()> m_onChange;

public:
    Checkbox(bool* value, const char* label = "") : m_value(value), m_label(label ? label : "") {}
    Checkbox& key(const char* k) { m_key = k ? k : ""; return *this; }
    Checkbox& disabled(bool v = true) { m_disabled = v; return *this; }
    Checkbox& on_change(std::function<void()> fn) { m_onChange = std::move(fn); return *this; }

    Element build() const {
        const std::string key = m_key.empty() ? PtrLabelKey("chk", m_value, m_label.c_str()) : m_key;
        bool* value = m_value;
        auto onChange = m_onChange;
        const bool disabled = m_disabled;

        Element row = core::div().key(key).flex_row().items_center().py(token::space::_1()).self_start()
            .focusable(!disabled)
            .paint([value, disabled](const core::Rect& rc, const core::InteractionState& st) {
                const core::Rect box{rc.left, rc.centerY() - 8.0f, rc.left + 16.0f, rc.centerY() + 8.0f};
                const bool checked = value && *value;
                const float opacity = disabled ? 0.5f : 1.0f;
                if (checked) {
                    core::draw::RoundedRect(box, token::primary(), token::radius::sm(), opacity);
                }
                const CRGBA borderCol = st.focused ? token::ring() : (st.hovered ? token::muted_foreground() : token::input());
                core::draw::RoundedBorder(box, borderCol, token::radius::sm(), st.focused ? 2.0f : 1.0f, opacity);
                if (checked) PaintIcon(platform::Icon::Check, box, token::primary_foreground(), opacity, 13.0f);
            });
        if (disabled) {
            row.disable(true).opacity(0.5f);
        } else {
            row.on_press([value, onChange]() {
                if (!value) return;
                *value = !*value;
                if (onChange) onChange();
            });
        }
        if (!m_label.empty()) {
            row.child(core::text(m_label).ml(24.0f).text_size(token::text::sm()).color(token::foreground()));
        }
        return row;
    }
};

// -------------------------------------------------------------
// Switch
// -------------------------------------------------------------
/// Toggle switch with label bound to a bool.
class Switch {
    bool* m_value;
    std::string m_label;
    std::string m_key;
    bool m_disabled{false};
    std::function<void()> m_onChange;

public:
    Switch(bool* value, const char* label = "") : m_value(value), m_label(label ? label : "") {}
    Switch& key(const char* k) { m_key = k ? k : ""; return *this; }
    Switch& disabled(bool v = true) { m_disabled = v; return *this; }
    Switch& on_change(std::function<void()> fn) { m_onChange = std::move(fn); return *this; }

    Element build() const {
        const std::string key = m_key.empty() ? PtrLabelKey("sw", m_value, m_label.c_str()) : m_key;
        bool* value = m_value;
        auto onChange = m_onChange;
        const bool disabled = m_disabled;

        Element row = core::div().key(key).flex_row().items_center().py(token::space::_1()).self_start()
            .focusable(!disabled)
            .paint([value, disabled](const core::Rect& rc, const core::InteractionState& st) {
                const bool on = value && *value;
                const float opacity = disabled ? 0.5f : 1.0f;
                const core::Rect track{rc.left, rc.centerY() - 10.0f, rc.left + 36.0f, rc.centerY() + 10.0f};
                const CRGBA trackCol = on ? token::primary() : token::input();
                core::draw::RoundedRect(track, trackCol, token::radius::full(), opacity);
                if (st.focused) {
                    core::draw::RoundedBorder(track, token::ring(), token::radius::full(), 2.0f, opacity);
                }
                const float thumbX = on ? track.right - 10.0f : track.left + 10.0f;
                core::draw::Dot(thumbX, track.centerY(), 7.5f, on ? token::primary_foreground() : token::muted_foreground(), opacity);
            });
        if (disabled) {
            row.disable(true).opacity(0.5f);
        } else {
            row.on_press([value, onChange]() {
                if (!value) return;
                *value = !*value;
                if (onChange) onChange();
            });
        }
        if (!m_label.empty()) {
            row.child(core::text(m_label).ml(44.0f).text_size(token::text::sm()).color(token::foreground()));
        }
        return row;
    }
};

// -------------------------------------------------------------
// RadioGroup
// -------------------------------------------------------------
/// Vertical radio list bound to an int index.
class RadioGroup {
    int* m_value;
    std::vector<std::string> m_options;
    std::string m_key;
    bool m_disabled{false};
    std::function<void()> m_onChange;

public:
    RadioGroup(int* value, std::vector<std::string> options) : m_value(value), m_options(std::move(options)) {}
    RadioGroup& key(const char* k) { m_key = k ? k : ""; return *this; }
    RadioGroup& disabled(bool v = true) { m_disabled = v; return *this; }
    RadioGroup& on_change(std::function<void()> fn) { m_onChange = std::move(fn); return *this; }

    Element build() const {
        const std::string baseKey = m_key.empty() ? PtrKey("radio", m_value) : m_key;
        int* value = m_value;
        auto onChange = m_onChange;
        const bool disabled = m_disabled;

        Element col = core::div().key(baseKey).flex_col().gap(token::space::_1()).w_full();
        for (size_t i = 0; i < m_options.size(); ++i) {
            const int index = static_cast<int>(i);
            Element row = core::div().key(baseKey + ":" + std::to_string(i))
                .flex_row().items_center().py(token::space::_1()).self_start()
                .focusable(!disabled)
                .paint([value, index, disabled](const core::Rect& rc, const core::InteractionState& st) {
                    const float cx = rc.left + 8.0f;
                    const float cy = rc.centerY();
                    const float opacity = disabled ? 0.5f : 1.0f;
                    const bool selected = value && *value == index;
                    const CRGBA ringCol = st.focused ? token::ring() : (st.hovered ? token::muted_foreground() : token::input());
                    core::draw::Dot(cx, cy, 8.0f, ringCol, opacity);
                    core::draw::Dot(cx, cy, 6.5f, token::card(), opacity);
                    if (selected) core::draw::Dot(cx, cy, 4.0f, token::primary(), opacity);
                });
            if (disabled) {
                row.disable(true).opacity(0.5f);
            } else {
                row.on_press([value, index, onChange]() {
                    if (!value || *value == index) return;
                    *value = index;
                    if (onChange) onChange();
                });
            }
            row.child(core::text(m_options[i]).ml(24.0f).text_size(token::text::sm()).color(token::foreground()));
            col.child(row);
        }
        return col;
    }
};

// -------------------------------------------------------------
// Toggle / ToggleGroup
// -------------------------------------------------------------
/// Two-state pressable button with label.
class Toggle {
    bool* m_value;
    std::string m_label;
    std::string m_key;
    bool m_disabled{false};
    std::function<void()> m_onChange;

public:
    Toggle(bool* value, const char* label = "") : m_value(value), m_label(label ? label : "") {}
    Toggle& key(const char* k) { m_key = k ? k : ""; return *this; }
    Toggle& disabled(bool v = true) { m_disabled = v; return *this; }
    Toggle& on_change(std::function<void()> fn) { m_onChange = std::move(fn); return *this; }

    Element build() const {
        const std::string key = m_key.empty() ? PtrLabelKey("tgl", m_value, m_label.c_str()) : m_key;
        bool* value = m_value;
        auto onChange = m_onChange;
        const bool on = value && *value;
        Element e = core::div().key(key).flex_row().items_center().justify_center()
            .h(32.0f).px(token::space::_3()).rounded(token::radius::md())
            .border(1, token::border())
            .text_size(token::text::sm())
            .bg(on ? token::accent() : token::with_alpha(token::background(), 0))
            .color(on ? token::accent_foreground() : token::foreground())
            .hover_bg(token::accent()).hover_fg(token::accent_foreground())
            .focus_ring(token::ring(), 2.0f)
            .focusable(!m_disabled);
        if (m_disabled) {
            e.disable(true).opacity(0.5f);
        } else {
            e.on_press([value, onChange]() {
                if (!value) return;
                *value = !*value;
                if (onChange) onChange();
            });
        }
        if (!m_label.empty()) e.child(core::text(m_label));
        return e;
    }
};

/// Horizontal segmented buttons bound to an int index.
class ToggleGroup {
    int* m_value;
    std::vector<std::string> m_options;
    std::string m_key;
    bool m_disabled{false};
    std::function<void()> m_onChange;

public:
    ToggleGroup(int* value, std::vector<std::string> options) : m_value(value), m_options(std::move(options)) {}
    ToggleGroup& key(const char* k) { m_key = k ? k : ""; return *this; }
    ToggleGroup& disabled(bool v = true) { m_disabled = v; return *this; }
    ToggleGroup& on_change(std::function<void()> fn) { m_onChange = std::move(fn); return *this; }

    Element build() const {
        const std::string baseKey = m_key.empty() ? PtrKey("tglgrp", m_value) : m_key;
        int* value = m_value;
        auto onChange = m_onChange;
        const bool disabled = m_disabled;
        Element row = core::div().key(baseKey).flex_row().items_center().gap(token::space::_1()).self_start();
        for (size_t i = 0; i < m_options.size(); ++i) {
            const int index = static_cast<int>(i);
            const bool on = value && *value == index;
            Element e = core::div().key(baseKey + ":" + std::to_string(i))
                .flex_row().items_center().justify_center()
                .h(32.0f).px(token::space::_3()).rounded(token::radius::md())
                .border(1, token::border()).text_size(token::text::sm())
                .bg(on ? token::accent() : token::with_alpha(token::background(), 0))
                .color(on ? token::accent_foreground() : token::foreground())
                .hover_bg(token::accent()).hover_fg(token::accent_foreground())
                .focus_ring(token::ring(), 2.0f)
                .focusable(!disabled);
            if (disabled) {
                e.disable(true).opacity(0.5f);
            } else {
                e.on_press([value, index, onChange]() {
                    if (!value || *value == index) return;
                    *value = index;
                    if (onChange) onChange();
                });
            }
            e.child(core::text(m_options[i]));
            row.child(e);
        }
        return row;
    }
};

// -------------------------------------------------------------
// Slider
// -------------------------------------------------------------
/// Horizontal slider (range/percent/step) with drag and Left/Right adjust.
class Slider {
    float* m_value;
    float m_min{0.0f};
    float m_max{100.0f};
    float m_step{1.0f};
    std::string m_key;
    bool m_disabled{false};
    std::function<void()> m_onChange;

public:
    Slider(float* value, float min = 0.0f, float max = 100.0f, float step = 1.0f)
        : m_value(value), m_min(min), m_max(max), m_step(step) {}
    Slider& percent() { m_min = 0.0f; m_max = 1.0f; m_step = 0.05f; return *this; }
    Slider& range(float min, float max) { m_min = min; m_max = max; return *this; }
    Slider& step(float s) { m_step = s; return *this; }
    Slider& key(const char* k) { m_key = k ? k : ""; return *this; }
    Slider& disabled(bool v = true) { m_disabled = v; return *this; }
    Slider& on_change(std::function<void()> fn) { m_onChange = std::move(fn); return *this; }

    Element build() const {
        const std::string key = m_key.empty() ? PtrKey("slider", m_value) : m_key;
        float* value = m_value;
        const float minV = m_min;
        const float maxV = m_max;
        const float stepV = m_step > 0.0f ? m_step : 1.0f;
        auto onChange = m_onChange;
        const bool disabled = m_disabled;

        auto setSnapped = [value, minV, maxV, stepV, onChange](float raw) {
            if (!value) return;
            float clamped = (std::max)(minV, (std::min)(maxV, raw));
            float snapped = minV + std::round((clamped - minV) / stepV) * stepV;
            snapped = (std::max)(minV, (std::min)(maxV, snapped));
            if (*value != snapped) {
                *value = snapped;
                if (onChange) onChange();
            }
        };

        Element track = core::div().key(key).w_full().h(20.0f).shrink(0.0f).focusable(!disabled)
            .on_drag([setSnapped, minV, maxV](float lx, float, const core::Rect& rc) {
                const float usable = (std::max)(1.0f, rc.width() - 16.0f);
                const float ratio = (std::max)(0.0f, (std::min)(1.0f, (lx - 8.0f) / usable));
                setSnapped(minV + ratio * (maxV - minV));
            })
            .on_adjust([setSnapped, value, stepV](float dir) {
                if (!value) return;
                setSnapped(*value + dir * stepV);
            });
        track.paint([value, minV, maxV, disabled](const core::Rect& rc, const core::InteractionState& st) {
            const float span = maxV - minV;
            const float ratio = (span > 0.0f && value) ? (std::max)(0.0f, (std::min)(1.0f, (*value - minV) / span)) : 0.0f;
            const float opacity = disabled ? 0.5f : 1.0f;
            const float trackLeft = rc.left + 8.0f;
            const float trackRight = rc.right - 8.0f;
            const float trackW = (std::max)(1.0f, trackRight - trackLeft);
            const float cy = rc.centerY();
            core::draw::RoundedRect(core::Rect{trackLeft, cy - 2.5f, trackRight, cy + 2.5f}, token::muted(), token::radius::full(), opacity);
            const float fillRight = trackLeft + trackW * ratio;
            if (ratio > 0.0f) {
                core::draw::RoundedRect(core::Rect{trackLeft, cy - 2.5f, fillRight, cy + 2.5f}, token::primary(), token::radius::full(), opacity);
            }
            if (st.focused) {
                core::draw::Dot(fillRight, cy, 10.5f, token::ring(), opacity);
            }
            core::draw::Dot(fillRight, cy, 8.0f, token::primary(), opacity);
            core::draw::Dot(fillRight, cy, 5.0f, token::background(), opacity);
        });
        if (disabled) track.disable(true).opacity(0.5f);
        return track;
    }
};

// -------------------------------------------------------------
// Select / NativeSelect / Combobox
// -------------------------------------------------------------
/// Skinned dropdown select bound to an int index. Give it a stable key().
class Select {
    int* m_value;
    std::vector<std::string> m_options;
    std::string m_key;
    std::string m_placeholder;
    bool m_disabled{false};
    bool m_searchable{false};
    std::function<void()> m_onChange;

public:
    Select(int* value, std::vector<std::string> options) : m_value(value), m_options(std::move(options)) {}
    Select& placeholder(const char* v) { m_placeholder = v ? v : ""; return *this; }
    Select& key(const char* k) { m_key = k ? k : ""; return *this; }
    Select& disabled(bool v = true) { m_disabled = v; return *this; }
    Select& searchable(bool v = true) { m_searchable = v; return *this; }
    Select& on_change(std::function<void()> fn) { m_onChange = std::move(fn); return *this; }

    Element build() const {
        const std::string key = m_key.empty() ? PtrKey("select", m_value) : m_key;
        const std::string openKey = key + ":open";
        int* value = m_value;
        auto onChange = m_onChange;
        const bool disabled = m_disabled;
        const bool open = !disabled && core::state::GetBool(openKey);

        const bool hasSelection = value && *value >= 0 && *value < static_cast<int>(m_options.size());
        Element trigger = core::div().key(key)
            .flex_row().items_center().justify_between()
            .h(36.0f).px(token::space::_3())
            .bg(token::card()).border(1, token::input()).rounded(token::radius::md())
            .hover_border(token::muted_foreground())
            .focus_ring(token::ring(), 2.0f)
            .focusable(!disabled)
            .paint([](const core::Rect& rc, const core::InteractionState&) {
                const core::Rect glyph{rc.right - 10.0f, rc.centerY() - 8.0f, rc.right + 6.0f, rc.centerY() + 8.0f};
                PaintIcon(platform::Icon::ChevronsUpDown, glyph, token::muted_foreground(), 1.0f, 16.0f);
            });
        if (disabled) {
            trigger.disable(true).opacity(0.5f);
        } else {
            trigger.on_press([openKey]() { core::state::ToggleBool(openKey); });
        }
        trigger.child(core::text(hasSelection ? m_options[*value] : m_placeholder)
            .mr(token::space::_5()).flex_1().text_size(token::text::base())
            .color(hasSelection ? token::foreground() : token::muted_foreground()));

        if (open) {
            Element popup = core::overlay()
                .key(key + ":pop")
                .anchor(key.c_str(), core::Placement::BottomStart, 4.0f)
                .match_anchor_width(true)
                .min_w(160.0f)
                .max_h(240.0f)
                .bg(token::popover()).border(1, token::border()).rounded(token::radius::md())
                .shadow(token::shadow::md()).p(token::space::_1())
                .scroll_y()
                .dismiss_outside(true).dismiss_escape(true)
                .z(1100)
                .on_dismiss([openKey]() { core::state::SetBool(openKey, false); });

            for (size_t i = 0; i < m_options.size(); ++i) {
                const int index = static_cast<int>(i);
                const bool selected = hasSelection && *value == index;
                Element item = core::div().key(key + ":opt:" + std::to_string(i))
                    .flex_row().items_center().justify_between().gap(token::space::_2())
                    .h(32.0f).px(token::space::_2()).rounded(token::radius::sm())
                    .hover_bg(token::accent()).focus_bg(token::accent())
                    .focusable(true)
                    .on_press([value, index, openKey, onChange, key]() {
                        if (value) *value = index;
                        core::state::SetBool(openKey, false);
                        core::Runtime::Get().RequestFocus(key);
                        if (onChange) onChange();
                    });
                item.child(core::text(m_options[i]).text_size(token::text::sm()).color(token::popover_foreground()));
                if (selected) {
                    item.child(Icon(platform::Icon::Check).size(14.0f).color(token::popover_foreground()).build());
                }
                popup.child(item);
            }
            trigger.child(popup);
        }
        return trigger;
    }
};

/// Minimal select variant that reuses the skinned Select menu.
class NativeSelect {
    Select m_inner;
public:
    NativeSelect(int* value, std::vector<std::string> options) : m_inner(value, std::move(options)) {}
    NativeSelect& key(const char* k) { m_inner.key(k); return *this; }
    NativeSelect& disabled(bool v = true) { m_inner.disabled(v); return *this; }
    NativeSelect& placeholder(const char* v) { m_inner.placeholder(v); return *this; }
    NativeSelect& on_change(std::function<void()> fn) { m_inner.on_change(std::move(fn)); return *this; }
    Element build() const { return m_inner.build(); }
};

/// Searchable dropdown bound to a text filter buffer and an int index. Give it a key().
class Combobox {
    char* m_searchBuffer;
    size_t m_searchCapacity;
    int* m_value;
    std::vector<std::string> m_options;
    std::string m_key;
    bool m_disabled{false};
    std::function<void()> m_onChange;

public:
    Combobox(char* searchBuffer, size_t searchCapacity, int* value, std::vector<std::string> options)
        : m_searchBuffer(searchBuffer), m_searchCapacity(searchCapacity), m_value(value), m_options(std::move(options)) {}
    Combobox& key(const char* k) { m_key = k ? k : ""; return *this; }
    Combobox& disabled(bool v = true) { m_disabled = v; return *this; }
    Combobox& on_change(std::function<void()> fn) { m_onChange = std::move(fn); return *this; }

    Element build() const {
        const std::string key = m_key.empty() ? PtrKey("combobox", m_value) : m_key;
        const std::string openKey = key + ":open";
        int* value = m_value;
        auto onChange = m_onChange;
        const bool disabled = m_disabled;
        const bool open = !disabled && core::state::GetBool(openKey);

        Element col = core::div().key(key + ":wrap").flex_col().w_full();
        Element trigger = core::div().key(key)
            .flex_row().items_center().justify_between()
            .h(36.0f).px(token::space::_3())
            .bg(token::card()).border(1, token::input()).rounded(token::radius::md())
            .hover_border(token::muted_foreground())
            .focus_ring(token::ring(), 2.0f)
            .focusable(!disabled)
            .paint([](const core::Rect& rc, const core::InteractionState&) {
                const core::Rect glyph{rc.right - 10.0f, rc.centerY() - 8.0f, rc.right + 6.0f, rc.centerY() + 8.0f};
                PaintIcon(platform::Icon::ChevronsUpDown, glyph, token::muted_foreground(), 1.0f, 16.0f);
            });
        if (disabled) trigger.disable(true).opacity(0.5f);
        else trigger.on_press([openKey]() { core::state::ToggleBool(openKey); });

        const bool hasSelection = value && *value >= 0 && *value < static_cast<int>(m_options.size());
        trigger.child(core::text(hasSelection ? m_options[*value] : "Select...")
            .mr(token::space::_5()).flex_1().text_size(token::text::base())
            .color(hasSelection ? token::foreground() : token::muted_foreground()));

        if (open) {
            Element popup = core::overlay()
                .key(key + ":pop")
                .anchor(key.c_str(), core::Placement::BottomStart, 4.0f)
                .match_anchor_width(true)
                .min_w(200.0f).max_h(260.0f)
                .bg(token::popover()).border(1, token::border()).rounded(token::radius::md())
                .shadow(token::shadow::md()).p(token::space::_1())
                .flex_col().gap(token::space::_1())
                .dismiss_outside(true).dismiss_escape(true)
                .z(1100)
                .on_dismiss([openKey]() { core::state::SetBool(openKey, false); });

            Element search = core::input(m_searchBuffer, m_searchCapacity)
                .key(key + ":search").placeholder("Search...")
                .h(32.0f).px(token::space::_2()).w_full()
                .bg(token::card()).border(1, token::input()).rounded(token::radius::sm())
                .text_size(token::text::sm());
            popup.child(search);

            Element list = core::div().flex_col().scroll_y().max_h(200.0f);
            const char* filter = (m_searchBuffer && m_searchBuffer[0]) ? m_searchBuffer : nullptr;
            int visibleCount = 0;
            for (size_t i = 0; i < m_options.size(); ++i) {
                if (filter) {
                    std::string lower = m_options[i];
                    std::string needle = filter;
                    for (auto& ch : lower) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
                    for (auto& ch : needle) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
                    if (lower.find(needle) == std::string::npos) continue;
                }
                const int index = static_cast<int>(i);
                const bool selected = hasSelection && *value == index;
                Element item = core::div().key(key + ":opt:" + std::to_string(i))
                    .flex_row().items_center().justify_between()
                    .h(30.0f).px(token::space::_2()).rounded(token::radius::sm())
                    .hover_bg(token::accent()).focus_bg(token::accent())
                    .focusable(true)
                    .on_press([value, index, openKey, onChange, key]() {
                        if (value) *value = index;
                        core::state::SetBool(openKey, false);
                        core::Runtime::Get().RequestFocus(key);
                        if (onChange) onChange();
                    });
                item.child(core::text(m_options[i]).text_size(token::text::sm()).color(token::popover_foreground()));
                if (selected) item.child(Icon(platform::Icon::Check).size(12.0f).color(token::popover_foreground()).build());
                list.child(item);
                ++visibleCount;
            }
            if (visibleCount == 0) {
                list.child(core::text("No results").text_size(token::text::sm()).color(token::muted_foreground()).p(token::space::_2()));
            }
            popup.child(list);
            trigger.child(popup);
        }

        col.child(trigger);
        return col;
    }
};

// -------------------------------------------------------------
// InputOTP
// -------------------------------------------------------------
/// Fixed-slot one-time-code input; digits fill slots left to right.
class InputOTP {
    char* m_buffer;
    size_t m_capacity;
    std::string m_key;
    bool m_disabled{false};
    int m_slots{6};

public:
    InputOTP(char* buffer, size_t capacity) : m_buffer(buffer), m_capacity(capacity) {}
    InputOTP& slots(int n) { m_slots = (std::max)(1, n); return *this; }
    InputOTP& key(const char* k) { m_key = k ? k : ""; return *this; }
    InputOTP& disabled(bool v = true) { m_disabled = v; return *this; }
    Element build() const {
        const std::string key = m_key.empty() ? PtrKey("otp", m_buffer) : m_key;
        const int slots = m_slots;
        const float cell = 34.0f;
        char* buffer = m_buffer;
        Element e = core::input(m_buffer, m_capacity).key(key)
            .numeric(true).hide_text(true)
            .w(cell * static_cast<float>(slots) + 4.0f).h(40.0f).px(2.0f)
            .bg(token::with_alpha(token::background(), 0)).border(0)
            .focusable(!m_disabled);
        if (m_disabled) e.disable(true).opacity(0.5f);
        e.paint([slots, cell, buffer](const core::Rect& rc, const core::InteractionState& st) {
            const char* buf = buffer ? buffer : "";
            for (int i = 0; i < slots; ++i) {
                const core::Rect box{rc.left + static_cast<float>(i) * cell + 2.0f, rc.top + 2.0f,
                                     rc.left + static_cast<float>(i) * cell + cell - 2.0f, rc.bottom - 2.0f};
                core::draw::RoundedRect(box, token::card(), token::radius::md());
                core::draw::RoundedBorder(box, st.focused ? token::ring() : token::input(), token::radius::md(), st.focused ? 2.0f : 1.0f);
                if (buf[i] && i < slots) {
                    const char ch[2] = {buf[i], '\0'};
                    core::draw::Text(box, ch, token::font::body(), token::text::base(), token::foreground(),
                        core::draw::TextCenter | core::draw::TextVCenter);
                }
            }
        });
        return e;
    }
};

} // namespace kit
} // namespace sa_ui
