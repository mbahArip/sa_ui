#pragma once

#include "Runtime.h"
#include <functional>
#include <string>

namespace sa_ui {
namespace core {
namespace headless {

// Headless behaviour helpers. These are functions/structs, not renderable
// elements: they configure core elements or orchestrate persistent state.

// Attaches press behaviour, focusability and disabled blocking to a box.
inline Element Pressable(Element content, std::function<void()> onPress, bool disabled = false, bool focusable = true) {
    content.focusable(focusable).on_press(std::move(onPress));
    if (disabled) content.disable(true);
    return content;
}

// Open/close state machine for disclosure widgets (Accordion, Collapsible).
// Wraps a caller-owned bool; toggle()/set() mutate it directly.
struct Disclosure {
    bool* open{nullptr};
    explicit Disclosure(bool* value) : open(value) {}
    bool isOpen() const { return open && *open; }
    void toggle() const { if (open) *open = !*open; }
    void set(bool value) const { if (open) *open = value; }
};

// Focus movement onto a keyed element. Core runtime performs roving focus
// traversal automatically for every focusable element; this exposes an explicit
// request for overlays and custom list controls.
struct RovingFocus {
    static void Set(const std::string& key) { Runtime::Get().RequestFocus(key); }
};

// Configures an overlay element for escape/outside dismissal.
struct Dismiss {
    static Element Apply(Element overlayContent, std::function<void()> onDismiss, bool outside = true, bool escape = true) {
        overlayContent.dismiss_outside(outside).dismiss_escape(escape).on_dismiss(std::move(onDismiss));
        return overlayContent;
    }
};

// Reserved: submit-on-Enter scope marker. No runtime behaviour yet; the kit
// wraps forms without relying on it.
struct FormScope {
    std::string key;
    std::function<void()> onSubmit;
    FormScope(const char* scopeKey, std::function<void()> submit = nullptr)
        : key(scopeKey ? scopeKey : ""), onSubmit(std::move(submit)) {}
};

} // namespace headless
} // namespace core
} // namespace sa_ui
