#pragma once

#include "Common.h"
#include "Basics.h"
#include "Icon.h"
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
/// Trainer menu row: label, value hint, divider, disabled state and press callback.
class MenuItem {
    std::string m_label;
    std::string m_value;
    std::string m_key;
    bool m_disabled{false};
    bool m_divider{false};
    bool m_selected{false};
    std::function<void()> m_onPress;
    std::vector<Element> m_controls;
public:
    explicit MenuItem(const char* label) : m_label(label ? label : "") {}
    MenuItem& key(const char* k) { m_key = k ? k : ""; return *this; }
    MenuItem& value(const char* v) { m_value = v ? v : ""; return *this; }
    MenuItem& disabled(bool v = true) { m_disabled = v; return *this; }
    MenuItem& divider(bool v = true) { m_divider = v; return *this; }
    MenuItem& selected(bool v = true) { m_selected = v; return *this; }
    MenuItem& on_press(std::function<void()> fn) { m_onPress = std::move(fn); return *this; }
    MenuItem& control(Element e) { m_controls.push_back(std::move(e)); return *this; }

    Element build() const {
        const std::string key = m_key.empty() ? LabelKey("menuitem", m_label.c_str()) : m_key;
        Element row = core::div().key(key)
            .flex_row().items_center().justify_between().gap(token::space::_3())
            .h(34.0f).px(token::space::_3())
            .bg(m_selected ? token::accent() : token::with_alpha(token::background(), 0))
            .color(m_selected ? token::accent_foreground() : token::foreground())
            .hover_bg(token::accent()).hover_fg(token::accent_foreground())
            .focus_bg(token::accent()).focus_ring(token::ring(), 2.0f)
            .focusable(!m_disabled);
        if (m_disabled) row.disable(true).opacity(0.45f);
        else if (m_onPress) row.on_press(m_onPress);
        row.child(core::text(m_label).flex_1().truncate().text_size(token::text::sm()).color(m_disabled ? token::muted_foreground() : token::foreground()));
        for (const auto& c : m_controls) row.child(c);
        if (!m_value.empty()) {
            row.child(core::text(m_value).text_size(token::text::xs()).color(token::muted_foreground()));
        }
        if (!m_divider) return row;

        Element wrap = core::div().flex_col().w_full();
        wrap.child(row);
        wrap.child(Separator());
        return wrap;
    }
};

/// Gamepad-friendly vertical trainer menu with auto-scroll, banner, subtitle and footer.
class Menu {
    float m_width{380.0f};
    float m_marginX{40.0f};
    float m_marginY{40.0f};
    int m_maxVisible{8};
    std::string m_title;
    std::string m_subtitle;
    std::string m_key;
    CRGBA m_bannerColor{0, 0, 0, 0};
    core::Placement m_position{core::Placement::TopStart};
    std::vector<Element> m_items;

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
    Menu& item(Element e) { m_items.push_back(std::move(e)); return *this; }

    Element build() const {
        const float screenW = static_cast<float>(RsGlobal.maximumWidth);
        const float screenH = static_cast<float>(RsGlobal.maximumHeight);
        const float headerH = m_title.empty() ? 0.0f : 46.0f;
        const float subtitleH = m_subtitle.empty() ? 0.0f : 26.0f;
        const float listH = static_cast<float>(m_maxVisible) * 34.0f + 8.0f;
        const float totalH = (std::min)(screenH - m_marginY * 2.0f, headerH + subtitleH + listH);

        float x = m_marginX;
        float y = m_marginY;
        switch (m_position) {
        case core::Placement::TopEnd: x = screenW - m_width - m_marginX; break;
        case core::Placement::BottomStart: y = screenH - totalH - m_marginY; break;
        case core::Placement::BottomEnd: x = screenW - m_width - m_marginX; y = screenH - totalH - m_marginY; break;
        case core::Placement::Center: x = (screenW - m_width) * 0.5f; y = (screenH - totalH) * 0.5f; break;
        default: break;
        }

        Element root = core::div().key(m_key.empty() ? "trainer:menu" : m_key)
            .absolute(x, y).w(m_width).h(totalH)
            .flex_col().bg(token::card()).color(token::card_foreground())
            .border(1, token::border()).rounded(token::radius::lg()).shadow(token::shadow::lg())
            .clip();

        if (!m_title.empty()) {
            Element header = core::div().flex_row().items_center().h(headerH).px(token::space::_4())
                .bg(m_bannerColor.a > 0 ? m_bannerColor : token::card());
            header.child(core::text(m_title).font(token::font::heading()).text_size(token::text::lg()).color(token::card_foreground()));
            root.child(header);
        }
        if (!m_subtitle.empty()) {
            Element sub = core::div().flex_row().items_center().h(subtitleH).px(token::space::_4()).bg(token::muted());
            sub.child(core::text(m_subtitle).text_size(token::text::xs()).color(token::muted_foreground()));
            root.child(sub);
        }
        Element list = core::div().key((m_key.empty() ? std::string("trainer:menu") : m_key) + ":list")
            .flex_col().scroll_y().flex_1().min_h(0.0f).p(token::space::_1());
        for (const auto& it : m_items) list.child(it);
        root.child(list);
        return root;
    }
};

} // namespace kit
} // namespace sa_ui
