#pragma once

#include "Common.h"
#include "Basics.h"
#include "Icon.h"
#include "Prompts.h"
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace sa_ui {
namespace kit {

// -------------------------------------------------------------
// Tabs
// -------------------------------------------------------------
/// Horizontal tab bar bound to an int index; supports arrow keys and Enter.
class Tabs {
    int* m_value;
    std::vector<std::string> m_items;
    std::string m_key;
    bool m_disabled{false};
    std::function<void()> m_onChange;

public:
    Tabs(int* value, std::vector<std::string> items) : m_value(value), m_items(std::move(items)) {}
    Tabs& key(const char* k) { m_key = k ? k : ""; return *this; }
    Tabs& disabled(bool v = true) { m_disabled = v; return *this; }
    Tabs& on_change(std::function<void()> fn) { m_onChange = std::move(fn); return *this; }

    Element build() const {
        const std::string key = m_key.empty() ? PtrKey("tabs", m_value) : m_key;
        int* value = m_value;
        auto onChange = m_onChange;
        const bool disabled = m_disabled;
        Element bar = core::div().key(key)
            .flex_row().items_center().gap(token::space::_1())
            .w_full().bg(token::muted()).rounded(token::radius::lg()).p(token::space::_1_5());
        for (size_t i = 0; i < m_items.size(); ++i) {
            const int index = static_cast<int>(i);
            const bool selected = value && *value == index;
            Element tab = core::div().key(key + ":" + std::to_string(i))
                .flex_row().items_center().justify_center().flex_1()
                .h(30.0f).px(token::space::_3()).rounded(token::radius::md())
                .focusable(!disabled)
                .bg(selected ? token::background() : token::with_alpha(token::background(), 0))
                .color(selected ? token::foreground() : token::muted_foreground())
                .hover_bg(selected ? token::background() : token::accent())
                .hover_fg(token::foreground())
                .focus_ring(token::ring(), 2.0f);
            if (selected) tab.shadow(token::shadow::sm());
            if (disabled) {
                tab.disable(true).opacity(0.5f);
            } else {
                tab.on_press([value, index, onChange]() {
                    if (!value || *value == index) return;
                    *value = index;
                    if (onChange) onChange();
                });
            }
            tab.child(core::text(m_items[i]).text_size(token::text::sm()));
            bar.child(tab);
        }
        return bar;
    }
};

// -------------------------------------------------------------
// Collapsible / Accordion
// -------------------------------------------------------------
/// Single disclosure section bound to a bool open flag.
class Collapsible {
    std::string m_title;
    std::string m_key;
    std::vector<Element> m_content;
    bool* m_open{nullptr};
    bool m_disabled{false};

public:
    explicit Collapsible(const char* title) : m_title(title ? title : "") {}
    Collapsible& key(const char* k) { m_key = k ? k : ""; return *this; }
    Collapsible& open(bool* value) { m_open = value; return *this; }
    Collapsible& disabled(bool v = true) { m_disabled = v; return *this; }
    Collapsible& child(Element e) { m_content.push_back(std::move(e)); return *this; }

    Element build() const {
        const std::string key = m_key.empty() ? LabelKey("collapse", m_title.c_str()) : m_key;
        const std::string openKey = key + ":open";
        const bool open = m_open ? *m_open : core::state::GetBool(openKey);
        bool* openPtr = m_open;
        auto toggle = [openPtr, openKey]() {
            if (openPtr) *openPtr = !*openPtr;
            else core::state::SetBool(openKey, !core::state::GetBool(openKey, false));
        };

        Element col = core::div().key(key + ":wrap").flex_col().w_full();
        Element header = core::div().key(key)
            .flex_row().items_center().justify_between()
            .h(36.0f).px(token::space::_3())
            .rounded(token::radius::md())
            .hover_bg(token::accent())
            .focus_ring(token::ring(), 2.0f)
            .focusable(!m_disabled)
            .paint([open](const core::Rect& rc, const core::InteractionState&) {
                core::draw::ChevronIcon(rc.right - 6.0f, rc.centerY(), 12.0f,
                    open ? core::draw::Chevron::Down : core::draw::Chevron::Right, token::muted_foreground(), 1.6f);
            });
        if (m_disabled) header.disable(true).opacity(0.5f);
        else header.on_press(toggle);
        header.child(core::text(m_title).mr(token::space::_5()).text_size(token::text::sm()).color(token::foreground()));
        col.child(header);
        if (open) {
            Element body = core::div().key(key + ":body").flex_col().gap(token::space::_2())
                .px(token::space::_3()).pt(token::space::_2()).pb(token::space::_3());
            for (const auto& c : m_content) body.child(c);
            col.child(body);
        }
        return col;
    }
};

struct AccordionItemDef {
    std::string title;
    std::vector<Element> content;
};

/// Group of collapsible sections with one open index.
class Accordion {
    std::string m_key;
    int* m_openIndex{nullptr};
    std::vector<AccordionItemDef> m_items;
    bool m_disabled{false};

public:
    explicit Accordion(const char* key = "accordion") : m_key(key ? key : "") {}
    Accordion& key(const char* k) { m_key = k ? k : ""; return *this; }
    Accordion& open(int* index) { m_openIndex = index; return *this; }
    Accordion& disabled(bool v = true) { m_disabled = v; return *this; }
    Accordion& item(const char* title, Element content) {
        AccordionItemDef d;
        d.title = title ? title : "";
        d.content.push_back(std::move(content));
        m_items.push_back(std::move(d));
        return *this;
    }
    Accordion& item(const char* title, std::vector<Element> content) {
        AccordionItemDef d;
        d.title = title ? title : "";
        d.content = std::move(content);
        m_items.push_back(std::move(d));
        return *this;
    }

    Element build() const {
        const std::string baseKey = m_key.empty() ? "accordion" : m_key;
        const std::string stateKey = baseKey + ":openIndex";
        Element col = core::div().flex_col().w_full();
        for (size_t i = 0; i < m_items.size(); ++i) {
            const int index = static_cast<int>(i);
            const bool open = m_openIndex ? (*m_openIndex == index) : (core::state::GetInt(stateKey, -1) == index);
            int* openIndexPtr = m_openIndex;
            Element header = core::div().key(baseKey + ":" + std::to_string(i))
                .flex_row().items_center().justify_between()
                .h(38.0f).px(token::space::_3())
                .hover_bg(token::accent())
                .focus_ring(token::ring(), 2.0f)
                .focusable(!m_disabled)
                .paint([open](const core::Rect& rc, const core::InteractionState&) {
                    core::draw::ChevronIcon(rc.right - 6.0f, rc.centerY(), 12.0f,
                        open ? core::draw::Chevron::Down : core::draw::Chevron::Right, token::muted_foreground(), 1.6f);
                });
            if (m_disabled) header.disable(true).opacity(0.5f);
            else {
                header.on_press([openIndexPtr, stateKey, index, open]() {
                    if (openIndexPtr) *openIndexPtr = open ? -1 : index;
                    else core::state::SetInt(stateKey, core::state::GetInt(stateKey, -1) == index ? -1 : index);
                });
            }
            header.child(core::text(m_items[i].title).mr(token::space::_5()).text_size(token::text::sm()).color(token::foreground()));
            col.child(header);
            if (open) {
                Element body = core::div().flex_col().gap(token::space::_2())
                    .px(token::space::_3()).pb(token::space::_3());
                for (const auto& c : m_items[i].content) body.child(c);
                col.child(body);
            }
            if (i + 1 < m_items.size()) col.child(Separator());
        }
        return col;
    }
};

// -------------------------------------------------------------
// Breadcrumb / Pagination
// -------------------------------------------------------------
/// Breadcrumb trail of labels separated by chevrons.
class Breadcrumb {
    std::vector<std::string> m_items;
public:
    Breadcrumb& item(const char* label) { m_items.push_back(label ? label : ""); return *this; }
    Element build() const {
        Element row = core::div().flex_row().items_center().gap(token::space::_2());
        for (size_t i = 0; i < m_items.size(); ++i) {
            if (i > 0) {
                row.child(core::div().size(10.0f, 10.0f).paint([](const core::Rect& rc, const core::InteractionState&) {
                    core::draw::ChevronIcon(rc.centerX(), rc.centerY(), 10.0f, core::draw::Chevron::Right, token::muted_foreground(), 1.4f);
                }));
            }
            const bool last = (i + 1 == m_items.size());
            row.child(core::text(m_items[i]).text_size(token::text::sm())
                .color(last ? token::foreground() : token::muted_foreground()));
        }
        return row;
    }
};

/// Page navigation bound to an int page index.
class Pagination {
    int* m_page;
    int m_totalPages{1};
    std::string m_key;
    std::function<void()> m_onChange;
public:
    Pagination(int* page, int totalPages) : m_page(page), m_totalPages((std::max)(1, totalPages)) {}
    Pagination& key(const char* k) { m_key = k ? k : ""; return *this; }
    Pagination& on_change(std::function<void()> fn) { m_onChange = std::move(fn); return *this; }

    Element build() const {
        const std::string key = m_key.empty() ? PtrKey("pagination", m_page) : m_key;
        int* page = m_page;
        auto onChange = m_onChange;
        const int total = m_totalPages;
        Element row = core::div().key(key).flex_row().items_center().gap(token::space::_1());
        auto addButton = [&](const char* label, int target, bool active, bool disabled) {
            Element b = core::div().key(key + ":" + label)
                .flex_row().items_center().justify_center().h(32.0f).min_w(32.0f).px(token::space::_2())
                .rounded(token::radius::md()).border(1, token::border()).text_size(token::text::sm())
                .bg(active ? token::primary() : token::with_alpha(token::background(), 0))
                .color(active ? token::primary_foreground() : token::foreground())
                .hover_bg(active ? token::primary() : token::accent())
                .focus_ring(token::ring(), 2.0f)
                .focusable(!disabled);
            if (disabled) {
                b.disable(true).opacity(0.4f);
            } else {
                b.on_press([page, target, onChange]() {
                    if (!page || *page == target) return;
                    *page = target;
                    if (onChange) onChange();
                });
            }
            b.child(core::text(label));
            row.child(b);
        };
        auto addArrow = [&](const char* keySuffix, platform::Icon glyph, int target, bool disabled) {
            Element b = core::div().key(key + ":" + keySuffix)
                .flex_row().items_center().justify_center().size(32.0f, 32.0f).shrink(0.0f)
                .rounded(token::radius::md()).border(1, token::border())
                .hover_bg(token::accent())
                .focus_ring(token::ring(), 2.0f)
                .focusable(!disabled);
            if (disabled) {
                b.disable(true).opacity(0.4f);
            } else {
                b.on_press([page, target, onChange]() {
                    if (!page || *page == target) return;
                    *page = target;
                    if (onChange) onChange();
                });
            }
            b.child(Icon(glyph).size(14.0f).color(token::foreground()).build());
            row.child(b);
        };
        const int current = page ? *page : 0;
        addArrow("prev", platform::Icon::ChevronLeft, current - 1 >= 0 ? current - 1 : 0, current <= 0);
        for (int i = 0; i < total; ++i) {
            const std::string label = std::to_string(i + 1);
            addButton(label.c_str(), i, i == current, false);
        }
        addArrow("next", platform::Icon::ChevronRight, current + 1 < total ? current + 1 : total - 1, current >= total - 1);
        return row;
    }
};

// -------------------------------------------------------------
// Menubar / NavigationMenu / Sidebar
// -------------------------------------------------------------
/// Horizontal selection bar bound to an int index.
class Menubar {
    std::vector<std::string> m_items;
    int* m_selected;
    std::string m_key;
public:
    Menubar(int* selected) : m_selected(selected) {}
    Menubar& key(const char* k) { m_key = k ? k : ""; return *this; }
    Menubar& item(const char* label) { m_items.push_back(label ? label : ""); return *this; }
    Element build() const {
        const std::string key = m_key.empty() ? PtrKey("menubar", m_selected) : m_key;
        int* selected = m_selected;
        Element row = core::div().key(key).flex_row().items_center().gap(token::space::_1())
            .bg(token::card()).border(1, token::border()).rounded(token::radius::md()).p(token::space::_1());
        for (size_t i = 0; i < m_items.size(); ++i) {
            const int index = static_cast<int>(i);
            const bool on = selected && *selected == index;
            Element b = core::div().key(key + ":" + std::to_string(i))
                .flex_row().items_center().justify_center().h(30.0f).px(token::space::_3())
                .rounded(token::radius::sm()).text_size(token::text::sm())
                .bg(on ? token::accent() : token::with_alpha(token::background(), 0))
                .color(on ? token::accent_foreground() : token::foreground())
                .hover_bg(token::accent()).focus_ring(token::ring(), 2.0f).focusable(true);
            b.on_press([selected, index]() { if (selected) *selected = index; });
            b.child(core::text(m_items[i]));
            row.child(b);
        }
        return row;
    }
};

/// Horizontal navigation items bound to an int selected index.
class NavigationMenu {
    std::vector<std::string> m_items;
    int* m_selected;
    std::string m_key;
public:
    NavigationMenu(int* selected) : m_selected(selected) {}
    NavigationMenu& key(const char* k) { m_key = k ? k : ""; return *this; }
    NavigationMenu& item(const char* label) { m_items.push_back(label ? label : ""); return *this; }
    Element build() const {
        const std::string key = m_key.empty() ? PtrKey("navmenu", m_selected) : m_key;
        int* selected = m_selected;
        Element row = core::div().key(key).flex_row().items_center().gap(token::space::_2());
        for (size_t i = 0; i < m_items.size(); ++i) {
            const int index = static_cast<int>(i);
            const bool on = selected && *selected == index;
            Element b = core::div().key(key + ":" + std::to_string(i))
                .flex_row().items_center().justify_center().h(34.0f).px(token::space::_3())
                .rounded(token::radius::md()).text_size(token::text::sm())
                .bg(on ? token::accent() : token::with_alpha(token::background(), 0))
                .color(on ? token::accent_foreground() : token::muted_foreground())
                .hover_bg(token::accent()).hover_fg(token::accent_foreground())
                .focus_ring(token::ring(), 2.0f).focusable(true);
            b.on_press([selected, index]() { if (selected) *selected = index; });
            b.child(core::text(m_items[i]));
            row.child(b);
        }
        return row;
    }
};

/// Vertical sidebar container with a fixed width.
class Sidebar {
    std::string m_key;
    float m_width{240.0f};
    std::vector<Element> m_children;
public:
    explicit Sidebar(const char* key = "sidebar") : m_key(key ? key : "") {}
    Sidebar& width(float w) { m_width = w; return *this; }
    Sidebar& child(Element e) { m_children.push_back(std::move(e)); return *this; }
    Element build() const {
        Element col = core::div().key(m_key)
            .flex_col().gap(token::space::_2())
            .w(m_width).h_full()
            .bg(token::sidebar()).color(token::sidebar_foreground())
            .border(1, token::sidebar_border()).rounded(token::radius::lg())
            .p(token::space::_3());
        for (const auto& c : m_children) col.child(c);
        return col;
    }
};

/// Single sidebar row with label, selected/disabled state and press callback.
class SidebarItem {
    std::string m_label;
    std::string m_key;
    bool m_selected{false};
    bool m_disabled{false};
    std::function<void()> m_onPress;
    std::function<void()> m_onChange;
public:
    explicit SidebarItem(const char* label) : m_label(label ? label : "") {}
    SidebarItem& key(const char* k) { m_key = k ? k : ""; return *this; }
    SidebarItem& selected(bool v = true) { m_selected = v; return *this; }
    SidebarItem& disabled(bool v = true) { m_disabled = v; return *this; }
    SidebarItem& on_press(std::function<void()> fn) { m_onPress = std::move(fn); return *this; }
    Element build() const {
        Element row = core::div().key(m_key.empty() ? LabelKey("sidebar-item", m_label.c_str()) : m_key)
            .flex_row().items_center().h(32.0f).px(token::space::_2()).rounded(token::radius::md())
            .bg(m_selected ? token::sidebar_accent() : token::with_alpha(token::background(), 0))
            .color(m_selected ? token::sidebar_accent_foreground() : token::sidebar_foreground())
            .hover_bg(token::sidebar_accent()).hover_fg(token::sidebar_accent_foreground())
            .focus_ring(token::sidebar_ring(), 2.0f).focusable(!m_disabled);
        if (m_disabled) row.disable(true).opacity(0.5f);
        else if (m_onPress) row.on_press(m_onPress);
        row.child(core::text(m_label).text_size(token::text::sm()));
        return row;
    }
};

// -------------------------------------------------------------
// Game-native trainer Menu / MenuItem
// -------------------------------------------------------------
/// Trainer menu row: action, toggle, list, slider or submenu entry.
class MenuItem {
public:
    enum class RowKind { Action, Toggle, List, Slider, Submenu };

private:
    std::string m_label;
    std::string m_value;
    std::string m_key;
    std::string m_description;
    bool m_disabled{false};
    bool m_divider{false};
    bool m_selected{false};
    RowKind m_kind{RowKind::Action};
    bool* m_toggle{nullptr};
    int* m_listIndex{nullptr};
    std::vector<std::string> m_options;
    float* m_sliderValue{nullptr};
    float m_sliderMin{0.0f};
    float m_sliderMax{1.0f};
    float m_sliderStep{0.1f};
    std::function<std::string(float)> m_sliderText;
    std::function<void()> m_onPress;
    std::function<void()> m_onChange;
    std::vector<Element> m_controls;

public:
    explicit MenuItem(const char* label = "") : m_label(label ? label : "") {}
    MenuItem& key(const char* k) { m_key = k ? k : ""; return *this; }
    MenuItem& value(const char* v) { m_value = v ? v : ""; return *this; }
    MenuItem& description(const char* d) { m_description = d ? d : ""; return *this; }
    MenuItem& disabled(bool v = true) { m_disabled = v; return *this; }
    MenuItem& divider(bool v = true) { m_divider = v; return *this; }
    MenuItem& selected(bool v = true) { m_selected = v; return *this; }
    MenuItem& on_press(std::function<void()> fn) { m_onPress = std::move(fn); return *this; }
    MenuItem& on_change(std::function<void()> fn) { m_onChange = std::move(fn); return *this; }
    MenuItem& control(Element e) { m_controls.push_back(std::move(e)); return *this; }

    // Toggle row: shows a checkbox; Select or Left/Right flips the bool.
    MenuItem& toggle(bool* value, std::function<void()> onChange = nullptr) {
        m_kind = RowKind::Toggle;
        m_toggle = value;
        m_onChange = std::move(onChange);
        return *this;
    }
    // List row: shows "< option >"; Left/Right or Select cycles the int index.
    MenuItem& list(int* index, std::vector<std::string> options, std::function<void()> onChange = nullptr) {
        m_kind = RowKind::List;
        m_listIndex = index;
        m_options = std::move(options);
        m_onChange = std::move(onChange);
        return *this;
    }
    // Slider row: shows a bar and formatted value; Left/Right steps the float.
    MenuItem& slider(float* value, float minValue, float maxValue, float step,
        std::function<void()> onChange = nullptr, std::function<std::string(float)> valueText = nullptr) {
        m_kind = RowKind::Slider;
        m_sliderValue = value;
        m_sliderMin = minValue;
        m_sliderMax = maxValue;
        m_sliderStep = step;
        m_onChange = std::move(onChange);
        m_sliderText = std::move(valueText);
        return *this;
    }
    // Submenu row: shows a ">" arrow; Select opens the submenu via onOpen.
    MenuItem& submenu(std::function<void()> onOpen) {
        m_kind = RowKind::Submenu;
        m_onPress = std::move(onOpen);
        return *this;
    }

    std::string resolved_key() const {
        return m_key.empty() ? LabelKey("menuitem", m_label.c_str()) : m_key;
    }
    const std::string& description_text() const { return m_description; }

    Element build() const {
        const std::string key = resolved_key();
        Element row = core::div().key(key.c_str())
            .flex_row().items_center().justify_between().gap(token::space::_3())
            .h(34.0f).px(token::space::_3())
            .color(m_disabled ? token::muted_foreground() : token::foreground())
            .hover_bg(token::accent()).hover_fg(token::accent_foreground())
            .focus_bg(token::primary()).focus_fg(token::primary_foreground())
            .focus_ring(token::ring(), 2.0f)
            .focusable(!m_disabled);
        if (m_selected) row.bg(token::accent()).color(token::accent_foreground());
        if (m_disabled) row.disable(true).opacity(0.45f);

        Element labelEl = core::text(m_label).flex_1().truncate().text_size(token::text::base());
        if (m_kind == RowKind::Toggle) labelEl.mr(28.0f);
        row.child(std::move(labelEl));

        for (const auto& c : m_controls) row.child(c);

        switch (m_kind) {
        case RowKind::Toggle: {
            const bool enabled = m_toggle && *m_toggle;
            row.paint([enabled](const core::Rect& rc, const core::InteractionState& st) {
                const CRGBA col = st.focused ? token::primary_foreground() : token::foreground();
                const core::Rect box{rc.right - 18.0f, rc.centerY() - 9.0f, rc.right, rc.centerY() + 9.0f};
                core::draw::RoundedBorder(box, col, 2.0f, 1.0f);
                if (enabled) core::draw::Checkmark(box, col, 2.0f);
            });
            if (!m_disabled) {
                bool* value = m_toggle;
                auto change = m_onChange;
                row.on_press([value, change]() {
                    if (!value) return;
                    *value = !*value;
                    if (change) change();
                });
                row.on_adjust([value, change](float) {
                    if (!value) return;
                    *value = !*value;
                    if (change) change();
                });
            }
            break;
        }
        case RowKind::List: {
            const int count = static_cast<int>(m_options.size());
            const int selected = (m_listIndex && count > 0) ? ((*m_listIndex % count) + count) % count : 0;
            const std::string text = count > 0 ? m_options[static_cast<size_t>(selected)] : std::string();
            Element cluster = core::div().flex_row().items_center().gap(token::space::_2()).shrink(0.0f);
            cluster.child(Icon(platform::Icon::ChevronLeft).size(12.0f).build());
            cluster.child(core::text(text).text_size(token::text::sm()).opacity(0.85f));
            cluster.child(Icon(platform::Icon::ChevronRight).size(12.0f).build());
            row.child(std::move(cluster));
            if (!m_disabled && count > 0) {
                int* index = m_listIndex;
                auto change = m_onChange;
                auto step = [index, count, change](int delta) {
                    if (!index) return;
                    *index = ((*index + delta) % count + count) % count;
                    if (change) change();
                };
                row.on_adjust([step](float dir) { step(dir > 0.0f ? 1 : -1); });
                row.on_press([step]() { step(1); });
            }
            break;
        }
        case RowKind::Slider: {
            const float range = m_sliderMax - m_sliderMin;
            const float raw = m_sliderValue ? *m_sliderValue : m_sliderMin;
            const float value = (std::max)(m_sliderMin, (std::min)(m_sliderMax, raw));
            const float ratio = range > 0.0001f ? (value - m_sliderMin) / range : 0.0f;
            std::string valueText;
            if (m_sliderText) {
                valueText = m_sliderText(value);
            } else {
                char buf[32];
                snprintf(buf, sizeof(buf), "%.2f", value);
                valueText = buf;
            }
            // Right cluster reserves an 80px bar area and a 52px value box.
            Element cluster = core::div().flex_row().items_center().gap(token::space::_2()).shrink(0.0f);
            cluster.child(core::div().size(80.0f, 6.0f));
            cluster.child(core::div().w(52.0f).flex_row().justify_end()
                .child(core::text(valueText).text_size(token::text::sm()).opacity(0.85f)));
            row.child(std::move(cluster));
            float* valuePtr = m_sliderValue;
            const float minV = m_sliderMin;
            const float maxV = m_sliderMax;
            const float stepV = m_sliderStep;
            const float r = ratio;
            row.paint([r](const core::Rect& rc, const core::InteractionState& st) {
                const CRGBA col = st.focused ? token::primary_foreground() : token::foreground();
                const float barRight = rc.right - 52.0f - token::space::_2();
                const float barLeft = barRight - 80.0f;
                const float y0 = rc.centerY() - 3.0f;
                core::draw::RoundedRect(core::Rect{barLeft, y0, barRight, y0 + 6.0f}, token::with_alpha(col, 70), 3.0f);
                if (r > 0.0f) {
                    core::draw::RoundedRect(core::Rect{barLeft, y0, barLeft + 80.0f * r, y0 + 6.0f}, col, 3.0f);
                }
            });
            if (!m_disabled && valuePtr && stepV > 0.0f) {
                auto change = m_onChange;
                row.on_adjust([valuePtr, minV, maxV, stepV, change](float dir) {
                    const float next = *valuePtr + (dir > 0.0f ? stepV : -stepV);
                    *valuePtr = (std::max)(minV, (std::min)(maxV, next));
                    if (change) change();
                });
            }
            break;
        }
        case RowKind::Submenu: {
            Element cluster = core::div().flex_row().items_center().gap(token::space::_2()).shrink(0.0f);
            if (!m_value.empty()) cluster.child(core::text(m_value).text_size(token::text::sm()).opacity(0.85f));
            cluster.child(Icon(platform::Icon::ChevronRight).size(12.0f).build());
            row.child(std::move(cluster));
            if (!m_disabled && m_onPress) row.on_press(m_onPress);
            break;
        }
        default: {
            if (!m_value.empty()) {
                row.child(core::text(m_value).text_size(token::text::xs()).opacity(0.85f));
            }
            if (!m_disabled && m_onPress) row.on_press(m_onPress);
            break;
        }
        }

        if (!m_divider) return row;

        Element wrap = core::div().flex_col().w_full();
        wrap.child(row);
        wrap.child(Separator());
        return wrap;
    }
};

/// Gamepad-friendly vertical trainer menu with banner, subtitle, scrollable rows,
/// item counter and an optional footer (focused row description + control hints).
class Menu {
    struct Entry {
        bool isDef{false};
        MenuItem def;
        Element el;
    };

    float m_width{380.0f};
    float m_marginX{40.0f};
    float m_marginY{40.0f};
    int m_maxVisible{8};
    std::string m_title;
    std::string m_subtitle;
    std::string m_key;
    CRGBA m_bannerColor{0, 0, 0, 0};
    core::Placement m_position{core::Placement::TopStart};
    bool m_footer{false};
    std::vector<Entry> m_entries;

public:
    Menu(float width = 380.0f, int maxVisible = 8) : m_width(width), m_maxVisible(maxVisible) {}
    Menu& key(const char* k) { m_key = k ? k : ""; return *this; }
    Menu& width(float w) { m_width = w; return *this; }
    Menu& margin(float x, float y) { m_marginX = x; m_marginY = y; return *this; }
    Menu& max_visible(int n) { m_maxVisible = (std::max)(1, n); return *this; }
    Menu& title(const char* t) { m_title = t ? t : ""; return *this; }
    Menu& subtitle(const char* s) { m_subtitle = s ? s : ""; return *this; }
    Menu& banner(CRGBA color) { m_bannerColor = color; return *this; }
    Menu& position(core::Placement p) { m_position = p; return *this; }
    Menu& footer(bool v = true) { m_footer = v; return *this; }
    Menu& item(Element e) {
        Entry entry;
        entry.el = std::move(e);
        m_entries.push_back(std::move(entry));
        return *this;
    }
    Menu& item(MenuItem item) {
        Entry entry;
        entry.isDef = true;
        entry.def = std::move(item);
        m_entries.push_back(std::move(entry));
        return *this;
    }

    Element build() const {
        const float screenW = static_cast<float>(RsGlobal.maximumWidth);
        const float screenH = static_cast<float>(RsGlobal.maximumHeight);
        const float headerH = m_title.empty() ? 0.0f : 46.0f;
        const float subtitleH = (!m_subtitle.empty() || m_footer) ? 26.0f : 0.0f;
        const float footerH = m_footer ? 72.0f : 0.0f;
        const int visibleRows = (std::max)(1, (std::min)(m_maxVisible, static_cast<int>(m_entries.size())));
        const float listH = static_cast<float>(visibleRows) * 34.0f + 8.0f;
        const float totalH = (std::min)(screenH - m_marginY * 2.0f, headerH + subtitleH + listH + footerH);

        float x = m_marginX;
        float y = m_marginY;
        switch (m_position) {
        case core::Placement::TopEnd: x = screenW - m_width - m_marginX; break;
        case core::Placement::BottomStart: y = screenH - totalH - m_marginY; break;
        case core::Placement::BottomEnd: x = screenW - m_width - m_marginX; y = screenH - totalH - m_marginY; break;
        case core::Placement::Center: x = (screenW - m_width) * 0.5f; y = (screenH - totalH) * 0.5f; break;
        default: break;
        }

        const std::string baseKey = m_key.empty() ? "trainer:menu" : m_key;
        Element root = core::div().key(baseKey.c_str())
            .absolute(x, y).w(m_width).h(totalH)
            .flex_col().bg(token::card()).color(token::card_foreground())
            .border(1, token::border()).rounded(token::radius::lg()).shadow(token::shadow::lg())
            .clip();

        if (!m_title.empty()) {
            Element header = core::div().flex_row().items_center().h(headerH).px(token::space::_4())
                .bg(m_bannerColor.a > 0 ? m_bannerColor : token::card());
            header.child(core::text(m_title).font(token::font::heading()).text_size(token::text::lg()).weight(600).color(token::card_foreground()));
            root.child(std::move(header));
        }

        const unsigned int focusedId = core::Runtime::Get().FocusedId();
        int focusedIndex = -1;
        std::string focusedDescription;
        Element list = core::div().key((baseKey + ":list").c_str())
            .flex_col().scroll_y().flex_1().min_h(0.0f).p(token::space::_1());
        for (size_t i = 0; i < m_entries.size(); ++i) {
            const Entry& entry = m_entries[i];
            Element row = entry.isDef ? entry.def.build() : entry.el;
            if (entry.isDef && core::HashKey(entry.def.resolved_key()) == focusedId) {
                focusedIndex = static_cast<int>(i);
                focusedDescription = entry.def.description_text();
            }
            list.child(std::move(row));
        }
        if (focusedIndex < 0 && !m_entries.empty()) {
            focusedIndex = 0;
            if (m_entries[0].isDef) focusedDescription = m_entries[0].def.description_text();
        }
        const int total = static_cast<int>(m_entries.size());

        if (!m_subtitle.empty() || m_footer) {
            Element sub = core::div().flex_row().items_center().justify_between().h(subtitleH)
                .px(token::space::_4()).bg(token::muted());
            sub.child(core::text(m_subtitle).text_size(token::text::xs()).color(token::muted_foreground()));
            if (m_footer && total > 0) {
                const std::string counter = std::to_string(focusedIndex + 1) + " / " + std::to_string(total);
                sub.child(core::text(counter).text_size(token::text::xs()).color(token::muted_foreground()));
            }
            root.child(std::move(sub));
        }

        root.child(std::move(list));

        if (m_footer) {
            Element descBox = core::div().w_full().h(44.0f).px(token::space::_4()).py(token::space::_2())
                .bg(token::background()).border(1, token::border());
            if (!focusedDescription.empty()) {
                descBox.child(core::text(focusedDescription).text_size(token::text::sm()).color(token::foreground()).wrap());
            }
            root.child(std::move(descBox));

            Element hints = core::div().flex_row().items_center().gap(token::space::_3())
                .px(token::space::_4()).h(28.0f);
            hints.child(PadHint(PadAction::Confirm, "Select").build());
            hints.child(PadHint(PadAction::Cancel, "Back").build());
            hints.child(PadHint(PadAction::AdjustLeft, "Change").build());
            root.child(std::move(hints));
        }

        return root;
    }
};
} // namespace kit
} // namespace sa_ui
