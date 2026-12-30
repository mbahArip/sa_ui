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

} // namespace kit
} // namespace sa_ui
