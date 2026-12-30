#pragma once

#include "Common.h"
#include "../platform/Gamepad.h"
#include <string>

namespace sa_ui {
namespace kit {

using platform::PadAction;
using platform::PadDevice;

// Token-styled key/glyph chip for a game action. While GInput is available and
// the player is using a pad, the label follows the GInput device/glyph setting
// (A/B on Xbox, Cross/Circle on PlayStation). Otherwise it falls back to the
// vanilla keyboard/CPad labels.
/// Control prompt chip for one pad action; label follows the active device (vanilla/Xbox/PlayStation).
class PadPrompt {
    PadAction m_action;
    std::string m_key;
    PadDevice m_override{PadDevice::None};
    bool m_hasOverride{false};

public:
    explicit PadPrompt(PadAction action) : m_action(action) {}
    PadPrompt& key(const char* k) { m_key = k ? k : ""; return *this; }
    PadPrompt& device(PadDevice d) { m_override = d; m_hasOverride = true; return *this; }

    Element build() const {
        const PadDevice activeDevice = m_hasOverride ? m_override : platform::Gamepad::Device();
        const char* label = platform::Gamepad::ActionLabel(m_action, activeDevice);
        Element e = core::span(label)
            .font(token::font::mono())
            .text_size(token::text::xs())
            .color(token::muted_foreground())
            .bg(token::muted())
            .border(1, token::border())
            .rounded(token::radius::sm())
            .px(token::space::_1_5())
            .py(token::space::_0_5());
        if (!m_key.empty()) e.key(m_key);
        return e;
    }
};

// Convenience row: prompt chip followed by an action description.
/// Prompt chip with a pad action glyph plus a custom text label.
class PadHint {
    PadAction m_action;
    std::string m_text;
public:
    PadHint(PadAction action, const char* text) : m_action(action), m_text(text ? text : "") {}
    Element build() const {
        Element row = core::div().flex_row().items_center().gap(token::space::_2());
        row.child(PadPrompt(m_action).build());
        if (!m_text.empty()) {
            row.child(core::text(m_text).text_size(token::text::sm()).color(token::muted_foreground()));
        }
        return row;
    }
};

} // namespace kit
} // namespace sa_ui
