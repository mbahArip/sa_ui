#pragma once

#include "Common.h"
#include "Basics.h"
#include "Icon.h"
#include "Forms.h"
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace sa_ui {
namespace kit {

// -------------------------------------------------------------
// Dialog / AlertDialog
// -------------------------------------------------------------
/// Modal dialog bound to a bool open flag; optional title, description, content and footer.
class Dialog {
    bool* m_open;
    std::string m_key;
    std::string m_title;
    std::string m_description;
    std::vector<Element> m_content;
    std::vector<Element> m_footer;
    float m_width{440.0f};
    bool m_isAlert{false};
    bool m_showClose{true};
    float m_backdropBlur{0.0f};

public:
    Dialog(bool* open, const char* title = "") : m_open(open), m_title(title ? title : "") {}
    Dialog& key(const char* k) { m_key = k ? k : ""; return *this; }
    Dialog& title(const char* t) { m_title = t ? t : ""; return *this; }
    Dialog& description(const char* d) { m_description = d ? d : ""; return *this; }
    Dialog& content(Element e) { m_content.push_back(std::move(e)); return *this; }
    Dialog& child(Element e) { return content(std::move(e)); }
    Dialog& footer(Element e) { m_footer.push_back(std::move(e)); return *this; }
    Dialog& width(float w) { m_width = w; return *this; }
    Dialog& alert(bool v = true) { m_isAlert = v; return *this; }
    Dialog& show_close(bool v = true) { m_showClose = v; return *this; }
    // Blur the screen behind the dialog (weight 0 = off, default off).
    Dialog& backdropBlur(float weight = 1.5f) { m_backdropBlur = weight; return *this; }

    Element build() const {
        const std::string key = m_key.empty() ? LabelKey("dialog", m_title.c_str()) : m_key;
        const std::string openKey = key + ":open";
        bool* openPtr = m_open;
        const bool isOpen = m_open ? *m_open : core::state::GetBool(openKey);
        if (!isOpen) return core::div().key(key + ":wrap").hidden();

        auto close = [openPtr, openKey]() {
            if (openPtr) *openPtr = false;
            core::state::SetBool(openKey, false);
        };

        Element panel = core::div()
            .w(m_width)
            .flex_col().gap(token::space::_4())
            .bg(token::popover()).border(1, token::border())
            .rounded(token::radius::xl()).shadow(token::shadow::md())
            .p(token::space::_6())
            .color(token::popover_foreground());

        const bool showClose = m_showClose && !m_isAlert;
        if (!m_title.empty() || !m_description.empty() || showClose) {
            Element header = core::div().flex_row().items_start().justify_between().gap(token::space::_3()).w_full();
            Element headerText = core::div().flex_col().gap(token::space::_1_5()).flex_1();
            if (!m_title.empty()) {
                headerText.child(core::text(m_title).font(token::font::heading()).text_size(token::text::lg()).color(token::popover_foreground()));
            }
            if (!m_description.empty()) {
                headerText.child(core::text(m_description).text_size(token::text::sm()).color(token::muted_foreground()).wrap());
            }
            header.child(headerText);
            if (showClose) {
                Element closeBtn = core::div().key(key + ":close")
                    .size(28.0f, 28.0f).shrink(0.0f)
                    .flex_row().items_center().justify_center()
                    .rounded(token::radius::sm())
                    .hover_bg(token::accent())
                    .focus_ring(token::ring(), 2.0f)
                    .focusable(true)
                    .on_press(close)
                    .child(Icon(platform::Icon::X).size(14.0f).color(token::muted_foreground()).build());
                header.child(closeBtn);
            }
            panel.child(header);
        }
        for (const auto& c : m_content) panel.child(c);

        if (!m_footer.empty()) {
            Element row = core::div().flex_row().items_center().justify_end().gap(token::space::_2()).w_full();
            for (const auto& f : m_footer) row.child(f);
            if (m_isAlert) {
                // AlertDialog expects cancel + action buttons; footer supplied by caller.
                panel.child(row);
            } else {
                panel.child(row);
            }
        }

        Element ov = core::overlay().key(key)
            .as_modal(true, token::with_alpha(CRGBA{0, 0, 0, 255}, 150))
            .dismiss_escape(true)
            .dismiss_outside(!m_isAlert)
            .backdropBlur(m_backdropBlur)
            .z(1000)
            .on_dismiss(close);
        ov.child(panel);
        return ov;
    }
};

/// Confirmation dialog variant (same API as Dialog, alert styling).
class AlertDialog {
    Dialog m_inner;
public:
    AlertDialog(bool* open, const char* title = "") : m_inner(open, title) { m_inner.alert(true); }
    AlertDialog& key(const char* k) { m_inner.key(k); return *this; }
    AlertDialog& title(const char* t) { m_inner.title(t); return *this; }
    AlertDialog& description(const char* d) { m_inner.description(d); return *this; }
    AlertDialog& content(Element e) { m_inner.content(std::move(e)); return *this; }
    AlertDialog& footer(Element e) { m_inner.footer(std::move(e)); return *this; }
    AlertDialog& width(float w) { m_inner.width(w); return *this; }
    AlertDialog& backdropBlur(float weight = 1.5f) { m_inner.backdropBlur(weight); return *this; }
    Element build() const { return m_inner.build(); }
};

// -------------------------------------------------------------
// Popover / HoverCard / Tooltip
// -------------------------------------------------------------
/// Anchored non-modal panel bound to a bool open flag and trigger key.
class Popover {
    bool* m_open;
    std::string m_key;
    std::vector<Element> m_children;
    float m_width{260.0f};
    core::Placement m_placement{core::Placement::Bottom};
public:
    Popover(bool* open) : m_open(open) {}
    Popover& key(const char* k) { m_key = k ? k : ""; return *this; }
    Popover& placement(core::Placement p) { m_placement = p; return *this; }
    Popover& width(float w) { m_width = w; return *this; }
    Popover& child(Element e) { m_children.push_back(std::move(e)); return *this; }
    Element build() const {
        const std::string key = m_key.empty() ? PtrKey("pop", m_open) : m_key;
        if (!m_open || !*m_open) return core::div().key(key + ":wrap").hidden();
        bool* openPtr = m_open;
        auto close = [openPtr]() { if (openPtr) *openPtr = false; };
        Element panel = core::overlay().key(key + ":popover")
            .anchor(key.c_str(), m_placement, 6.0f)
            .w(m_width).flex_col().gap(token::space::_3())
            .bg(token::popover()).border(1, token::border())
            .rounded(token::radius::lg()).shadow(token::shadow::md())
            .p(token::space::_4()).color(token::popover_foreground())
            .dismiss_outside(true).dismiss_escape(true)
            .z(900)
            .on_dismiss(close);
        for (const auto& c : m_children) panel.child(c);
        return panel;
    }
};

/// Anchored card shown while the trigger key is hovered.
class HoverCard {
    std::string m_key;
    float m_width{280.0f};
    std::vector<Element> m_children;
    core::Placement m_placement{core::Placement::Bottom};
public:
    explicit HoverCard(const char* key) : m_key(key ? key : "") {}
    HoverCard& width(float w) { m_width = w; return *this; }
    HoverCard& placement(core::Placement p) { m_placement = p; return *this; }
    HoverCard& child(Element e) { m_children.push_back(std::move(e)); return *this; }
    Element build() const {
        if (m_key.empty()) return core::div().hidden();
        const std::string hoverKey = m_key + ":hover";
        const bool hovered = core::Runtime::Get().LastHoveredId() == core::HashKey(m_key);
        core::state::SetBool(hoverKey, hovered);
        if (!hovered) return core::div().key(m_key + ":wrap").hidden();

        Element panel = core::overlay().key(m_key + ":card")
            .anchor(m_key.c_str(), m_placement, 6.0f)
            .w(m_width).flex_col().gap(token::space::_2())
            .bg(token::popover()).border(1, token::border())
            .rounded(token::radius::lg()).shadow(token::shadow::md())
            .p(token::space::_4()).color(token::popover_foreground())
            .dismiss_outside(false).dismiss_escape(false)
            .z(1200);
        for (const auto& c : m_children) panel.child(c);
        return panel;
    }
};

/// Small hover/focus hint anchored to a trigger key.
class Tooltip {
    std::string m_key;
    std::string m_text;
public:
    Tooltip(const char* anchorKey, const char* text) : m_key(anchorKey ? anchorKey : ""), m_text(text ? text : "") {}
    Element build() const {
        if (m_key.empty() || m_text.empty()) return core::div().hidden();
        const std::string hoverKey = m_key + ":tooltip";
        const bool hovered = core::Runtime::Get().LastHoveredId() == core::HashKey(m_key);
        const bool focused = core::Runtime::Get().FocusedId() == core::HashKey(m_key);
        core::state::SetBool(hoverKey, hovered || focused);
        if (!hovered && !focused) return core::div().hidden();
        return core::overlay().key(m_key + ":tip")
            .anchor(m_key.c_str(), core::Placement::Top, 6.0f)
            .bg(token::primary()).rounded(token::radius::sm())
            .px(token::space::_2()).py(token::space::_1())
            .dismiss_outside(false).dismiss_escape(false)
            .z(1300)
            .child(core::text(m_text).text_size(token::text::xs()).color(token::primary_foreground()));
    }
};

// -------------------------------------------------------------
// DropdownMenu / ContextMenu (keyed menu lists)
// -------------------------------------------------------------
/// One action-menu entry: label, optional shortcut hint and select callback.
struct MenuAction {
    std::string label;
    std::string shortcut;
    std::function<void()> onSelect;
    int actionId{0};
    std::vector<MenuAction> children;
};

inline Element BuildMenuItems(const std::string& keyPrefix, const std::vector<MenuAction>& actions, std::function<void()> close) {
    Element col = core::div().flex_col().gap(token::space::_0_5()).w_full();
    for (size_t i = 0; i < actions.size(); ++i) {
        const MenuAction& a = actions[i];
        Element item = core::div().key(keyPrefix + ":" + std::to_string(i))
            .flex_row().items_center().justify_between().gap(token::space::_3())
            .h(32.0f).px(token::space::_2()).rounded(token::radius::sm())
            .hover_bg(token::accent()).hover_fg(token::accent_foreground())
            .focus_bg(token::accent()).focus_ring(token::ring(), 1.5f)
            .focusable(true);
        if (a.onSelect || !a.children.empty()) {
            item.on_press([a, close]() {
                if (a.onSelect) a.onSelect();
                if (close) close();
            });
        }
        item.child(core::text(a.label).text_size(token::text::sm()).color(token::popover_foreground()));
        if (!a.shortcut.empty()) {
            item.child(core::text(a.shortcut).text_size(token::text::xs()).color(token::muted_foreground()));
        }
        col.child(item);
    }
    return col;
}

/// Anchored action menu bound to a bool open flag and trigger key.
class DropdownMenu {
    bool* m_open;
    std::string m_key;
    std::vector<MenuAction> m_actions;
    core::Placement m_placement{core::Placement::BottomStart};
    float m_width{200.0f};
public:
    DropdownMenu(bool* open) : m_open(open) {}
    DropdownMenu& key(const char* k) { m_key = k ? k : ""; return *this; }
    DropdownMenu& placement(core::Placement p) { m_placement = p; return *this; }
    DropdownMenu& width(float w) { m_width = w; return *this; }
    DropdownMenu& action(const char* label, std::function<void()> onSelect = nullptr) {
        m_actions.push_back(MenuAction{label ? label : "", "", std::move(onSelect)});
        return *this;
    }
    DropdownMenu& action(const char* label, const char* shortcut, std::function<void()> onSelect) {
        m_actions.push_back(MenuAction{label ? label : "", shortcut ? shortcut : "", std::move(onSelect)});
        return *this;
    }
    Element build() const {
        const std::string key = m_key.empty() ? PtrKey("dropdown", m_open) : m_key;
        if (!m_open || !*m_open) return core::div().key(key + ":wrap").hidden();
        bool* openPtr = m_open;
        auto close = [openPtr]() { if (openPtr) *openPtr = false; };
        Element panel = core::overlay().key(key + ":menu")
            .anchor(key.c_str(), m_placement, 4.0f)
            .w(m_width).flex_col().gap(token::space::_2())
            .bg(token::popover()).border(1, token::border())
            .rounded(token::radius::md()).shadow(token::shadow::md())
            .p(token::space::_1_5()).color(token::popover_foreground())
            .dismiss_outside(true).dismiss_escape(true)
            .z(1100)
            .on_dismiss(close);
        panel.child(BuildMenuItems(key, m_actions, close));
        return panel;
    }
};

/// Action menu opened at an explicit screen position.
class ContextMenu {
    bool* m_open;
    std::string m_key;
    std::vector<MenuAction> m_actions;
    float m_width{200.0f};
public:
    ContextMenu(bool* open) : m_open(open) {}
    ContextMenu& key(const char* k) { m_key = k ? k : ""; return *this; }
    ContextMenu& width(float w) { m_width = w; return *this; }
    ContextMenu& action(const char* label, std::function<void()> onSelect = nullptr) {
        m_actions.push_back(MenuAction{label ? label : "", "", std::move(onSelect)});
        return *this;
    }
    Element build() const {
        const std::string key = m_key.empty() ? PtrKey("ctxmenu", m_open) : m_key;
        if (!m_open || !*m_open) return core::div().key(key + ":wrap").hidden();
        bool* openPtr = m_open;
        auto close = [openPtr]() { if (openPtr) *openPtr = false; };
        // Positioned at the pointer on screen (explicit overlay rect).
        const float px = platform::Input::mousePos.x;
        const float py = platform::Input::mousePos.y;
        Element panel = core::overlay().key(key)
            .absolute(px, py)
            .w(m_width).flex_col().gap(token::space::_2())
            .bg(token::popover()).border(1, token::border())
            .rounded(token::radius::md()).shadow(token::shadow::md())
            .p(token::space::_1_5()).color(token::popover_foreground())
            .dismiss_outside(true).dismiss_escape(true)
            .z(1100)
            .on_dismiss(close);
        panel.child(BuildMenuItems(key, m_actions, close));
        return panel;
    }
};

// -------------------------------------------------------------
// Sheet / Drawer (edge-docked modal panels)
// -------------------------------------------------------------
/// Edge-docked modal panel (side + size).
class Sheet {
    bool* m_open;
    std::string m_key;
    std::string m_title;
    std::string m_description;
    std::vector<Element> m_children;
    core::Placement m_side{core::Placement::Right};
    float m_size{360.0f};
    float m_backdropBlur{0.0f};
public:
    Sheet(bool* open, const char* title = "") : m_open(open), m_title(title ? title : "") {}
    Sheet& key(const char* k) { m_key = k ? k : ""; return *this; }
    Sheet& side(core::Placement p) { m_side = p; return *this; }
    Sheet& size(float s) { m_size = s; return *this; }
    Sheet& description(const char* d) { m_description = d ? d : ""; return *this; }
    Sheet& child(Element e) { m_children.push_back(std::move(e)); return *this; }
    // Blur the screen behind the sheet (weight 0 = off, default off).
    Sheet& backdropBlur(float weight = 1.5f) { m_backdropBlur = weight; return *this; }

    Element build(bool isDrawer = false) const {
        const std::string key = m_key.empty() ? LabelKey(isDrawer ? "drawer" : "sheet", m_title.c_str()) : m_key;
        if (!m_open || !*m_open) return core::div().key(key + ":wrap").hidden();
        bool* openPtr = m_open;
        auto close = [openPtr]() { if (openPtr) *openPtr = false; };

        const float screenH = static_cast<float>(RsGlobal.maximumHeight);

        Element panel = core::overlay().key(key)
            .as_modal(true, token::with_alpha(CRGBA{0, 0, 0, 255}, 140))
            .dismiss_outside(true).dismiss_escape(true).on_dismiss(close)
            .backdropBlur(m_backdropBlur)
            .z(1000)
            .flex_col().gap(token::space::_4())
            .bg(token::popover()).color(token::popover_foreground())
            .p(token::space::_6());
        if (m_side == core::Placement::Left) {
            panel.absolute().left(0.0f).top(0.0f).bottom(0.0f).w(m_size).border(0, token::border()).border_color(token::border());
        } else if (m_side == core::Placement::Top) {
            panel.absolute().top(0.0f).left(0.0f).right(0.0f).h(isDrawer ? 220.0f : m_size);
        } else if (m_side == core::Placement::Bottom) {
            panel.absolute().bottom(0.0f).left(0.0f).right(0.0f).h(isDrawer ? 260.0f : m_size).rounded(token::radius::xl());
        } else {
            panel.absolute().right(0.0f).top(0.0f).bottom(0.0f).w(m_size).h(screenH);
        }
        if (!m_title.empty()) panel.child(core::text(m_title).font(token::font::heading()).text_size(token::text::lg()).color(token::popover_foreground()));
        if (!m_description.empty()) panel.child(core::text(m_description).text_size(token::text::sm()).color(token::muted_foreground()).wrap());
        for (const auto& c : m_children) panel.child(c);
        return panel;
    }
};

/// Side drawer built on the same modal panel behaviour as Sheet.
class Drawer {
    Sheet m_inner;
public:
    Drawer(bool* open) : m_inner(open) {}
    Drawer& key(const char* k) { m_inner.key(k); return *this; }
    Drawer& side(core::Placement p) { m_inner.side(p); return *this; }
    Drawer& size(float s) { m_inner.size(s); return *this; }
    Drawer& child(Element e) { m_inner.child(std::move(e)); return *this; }
    Drawer& backdropBlur(float weight = 1.5f) { m_inner.backdropBlur(weight); return *this; }
    Element build() const { return m_inner.build(true); }
};

// -------------------------------------------------------------
// Toast
// -------------------------------------------------------------
/// Toast visual variants.
enum class ToastVariant { Default, Success, Warning, Destructive };

struct ToastItem {
    std::string id;
    std::string title;
    std::string description;
    ToastVariant variant{ToastVariant::Default};
    unsigned int startTime{0};
    unsigned int durationMs{3500};
};

/// Transient notifications. Show() queues one (max 4); the stack renders in EndFrame.
class Toast {
public:
    static std::vector<ToastItem>& Items() {
        static std::vector<ToastItem> items;
        return items;
    }

    static void Show(const char* title, const char* description = nullptr, ToastVariant variant = ToastVariant::Default, unsigned int durationMs = 3500) {
        auto& items = Items();
        if (items.size() >= 4) items.erase(items.begin());
        ToastItem item;
        item.id = "toast:" + std::to_string(GetTickCount()) + ":" + std::to_string(items.size());
        item.title = title ? title : "";
        item.description = description ? description : "";
        item.variant = variant;
        item.startTime = GetTickCount();
        item.durationMs = durationMs;
        items.push_back(std::move(item));
    }

    // Build toast entries plus the shared region frame; call every frame so
    // the Toaster can animate and expire entries.
    static void Build() {
        auto& items = Items();
        const unsigned int now = GetTickCount();
        items.erase(std::remove_if(items.begin(), items.end(), [now](const ToastItem& t) {
            return (now - t.startTime) >= t.durationMs;
        }), items.end());

        for (size_t i = 0; i < items.size(); ++i) {
            const ToastItem& item = items[i];
            const unsigned int elapsed = now - item.startTime;
            const float slide = elapsed < 200u ? (static_cast<float>(elapsed) / 200.0f) : 1.0f;
            Element toast = core::overlay().key(item.id.c_str())
                .absolute((static_cast<float>(RsGlobal.maximumWidth) - 340.0f - 24.0f) + (1.0f - slide) * 360.0f, 20.0f + static_cast<float>(i) * 70.0f)
                .w(340.0f).flex_row().items_start().gap(token::space::_3())
                .bg(token::popover()).border(1, token::border())
                .rounded(token::radius::lg()).shadow(token::shadow::lg())
                .p(token::space::_3())
                .z(2000);
            CRGBA accent = token::primary();
            platform::Icon glyph = platform::Icon::Info;
            switch (item.variant) {
            case ToastVariant::Success: accent = token::success(); glyph = platform::Icon::CircleCheck; break;
            case ToastVariant::Warning: accent = token::warning(); glyph = platform::Icon::AlertTriangle; break;
            case ToastVariant::Destructive: accent = token::destructive(); glyph = platform::Icon::CircleX; break;
            default: glyph = platform::Icon::Info; break;
            }
            toast.child(core::div().w(3.0f).min_h(28.0f).bg(accent).rounded(token::radius::full()));
            toast.child(Icon(glyph).size(18.0f).color(accent).build());
            Element body = core::div().flex_col().gap(token::space::_0_5()).flex_1();
            if (!item.title.empty()) body.child(core::text(item.title).text_size(token::text::sm()).color(token::popover_foreground()));
            if (!item.description.empty()) body.child(core::text(item.description).text_size(token::text::xs()).color(token::muted_foreground()).wrap());
            toast.child(body);
            toast.render();
        }
    }
};

using Toaster = Toast;

} // namespace kit
} // namespace sa_ui
