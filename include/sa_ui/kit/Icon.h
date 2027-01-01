#pragma once

#include "Common.h"
#include "../platform/Icons.h"
#include <string>

namespace sa_ui {
namespace kit {

// Lucide/Tabler icon rendered as a fixed-size glyph that follows the text color
// and opacity of its parent (like text). Draws nothing when the icon font is not
// loaded, keeping layout stable.
//
//   kit::Icon(platform::Icon::Save).size(16.0f).build()
//   kit::Icon(platform::Icon::Save).set(platform::IconSet::Tabler).build()
/// Fluent builder for an icon-font glyph. Use kit::Icon(platform::Icon) to start.
class IconView {
    platform::Icon m_icon;
    platform::IconSet m_set{platform::IconSet::Lucide};
    bool m_hasSet{false};
    float m_size{16.0f};
    CRGBA m_color{0, 0, 0, 0};
    std::string m_key;

public:
    explicit IconView(platform::Icon icon) : m_icon(icon) {}
    IconView& size(float s) { m_size = s > 0.0f ? s : 16.0f; return *this; }
    IconView& color(CRGBA c) { m_color = c; return *this; }
    IconView& set(platform::IconSet s) { m_set = s; m_hasSet = true; return *this; }
    IconView& key(const char* k) { m_key = k ? k : ""; return *this; }

    Element build() const {
        const platform::IconSet set = m_hasSet ? m_set : platform::IconManager::DefaultSet();
        const wchar_t codepoint = platform::IconManager::Codepoint(set, m_icon);
        const std::string fontId = set == platform::IconSet::Tabler
            ? std::string("icons_tabler")
            : token::font::icons();
        Element e = core::text("")
            .glyph(codepoint)
            .font(fontId)
            .text_size(static_cast<int>(m_size + 0.5f))
            .size(m_size, m_size)
            .shrink(0.0f);
        if (m_color.a > 0) e.color(m_color);
        if (!m_key.empty()) e.key(m_key);
        return e;
    }
};

/// Creates an icon view for a curated platform::Icon codepoint.
inline IconView Icon(platform::Icon icon) {
    return IconView(icon);
}

// Draw an icon glyph into an arbitrary paint rect (for components that render
// inside onPaint). Font size defaults to the box's smaller side; pass `size`
// to render the glyph at a different font height inside the same box.
inline void PaintIcon(platform::Icon icon, const core::Rect& box, CRGBA color, float opacity = 1.0f, float size = 0.0f) {
    if (box.empty() || color.a == 0 || opacity <= 0.0f) return;
    const platform::IconSet set = platform::IconManager::DefaultSet();
    const wchar_t codepoint = platform::IconManager::Codepoint(set, icon);
    if (codepoint == 0) return;
    const std::string fontId = set == platform::IconSet::Tabler ? "icons_tabler" : token::font::icons();
    const float glyphSize = size > 0.0f ? size : (std::min)(box.width(), box.height());
    core::draw::Glyph(box, codepoint, fontId, static_cast<int>(glyphSize + 0.5f), color,
        core::draw::TextCenter | core::draw::TextVCenter, opacity);
}

} // namespace kit
} // namespace sa_ui
