#pragma once

#include "Types.h"
#include "../platform/Font.h"
#include "../platform/Renderer.h"
#include "../token/Token.h"

namespace sa_ui {
namespace core {

// Paint helpers used by core and kit onPaint callbacks. Kit components call
// these instead of touching platform headers directly.
namespace draw {

enum TextFlags : unsigned {
    TextLeft = 0,
    TextCenter = DT_CENTER,
    TextRight = DT_RIGHT,
    TextVCenter = DT_VCENTER,
    TextWrap = DT_WORDBREAK,
    TextEllipsis = DT_END_ELLIPSIS
};

inline CRGBA Premultiply(CRGBA c, float opacity) {
    if (opacity >= 1.0f) return c;
    c.a = static_cast<unsigned char>((std::max)(0.0f, (std::min)(1.0f, opacity)) * c.a);
    return c;
}

inline void Rect(const core::Rect& rc, CRGBA col, float opacity = 1.0f) {
    if (rc.empty() || col.a == 0) return;
    platform::Renderer::DrawRect(rc.toCRect(), Premultiply(col, opacity));
}

inline void RoundedRect(const core::Rect& rc, CRGBA col, float radius, float opacity = 1.0f) {
    if (rc.empty() || col.a == 0) return;
    platform::Renderer::DrawRoundedRect(rc.toCRect(), Premultiply(col, opacity), radius);
}

inline void RoundedBorder(const core::Rect& rc, CRGBA col, float radius, float width = 1.0f, float opacity = 1.0f) {
    if (rc.empty() || col.a == 0 || width <= 0.0f) return;
    platform::Renderer::DrawRoundedBorder(rc.toCRect(), Premultiply(col, opacity), radius, width);
}

inline void Shadow(const core::Rect& rc, float radius, float offsetY, CRGBA color, float blur, float opacity = 1.0f) {
    if (rc.empty() || color.a == 0 || blur <= 0.0f) return;
    platform::Renderer::DrawShadow(rc.toCRect(), radius, offsetY, Premultiply(color, opacity), blur);
}

inline void Dot(float cx, float cy, float radius, CRGBA col, float opacity = 1.0f) {
    if (radius <= 0.0f || col.a == 0) return;
    platform::Renderer::DrawDot(CVector2D{cx, cy}, radius, Premultiply(col, opacity));
}

inline void Line(float x1, float y1, float x2, float y2, CRGBA col, float thickness = 1.0f) {
    if (col.a == 0) return;
    platform::Renderer::DrawLine(CVector2D{x1, y1}, CVector2D{x2, y2}, col, thickness);
}

inline void Checkmark(const core::Rect& box, CRGBA col, float thickness = 2.0f) {
    if (box.empty() || col.a == 0) return;
    const float size = (std::min)(box.width(), box.height());
    const float ox = box.left + (box.width() - size) * 0.5f;
    const float oy = box.top + (box.height() - size) * 0.5f;
    platform::Renderer::DrawCheckmark(CVector2D{ox, oy}, size, col, thickness);
}

enum class Chevron { Up, Down, Left, Right };

inline void ChevronIcon(float cx, float cy, float size, Chevron dir, CRGBA col, float thickness = 1.6f) {
    if (col.a == 0) return;
    platform::Renderer::ChevronDir d = platform::Renderer::ChevronDir::Right;
    switch (dir) {
    case Chevron::Up: d = platform::Renderer::ChevronDir::Up; break;
    case Chevron::Down: d = platform::Renderer::ChevronDir::Down; break;
    case Chevron::Left: d = platform::Renderer::ChevronDir::Left; break;
    case Chevron::Right: d = platform::Renderer::ChevronDir::Right; break;
    }
    platform::Renderer::DrawChevron(CVector2D{cx, cy}, size, d, col, thickness);
}

inline float MeasureText(const std::string& fontId, int fontSize, const char* text, float maxWidth = 0.0f, bool wrap = false, float* outH = nullptr, int weight = 0, bool italic = false) {
    float w = 0.0f, h = 0.0f;
    platform::FontManager::MeasureSized(fontId, fontSize, text ? text : "", &w, &h, maxWidth, wrap, weight, italic);
    if (outH) *outH = h;
    return w;
}

inline void Text(const core::Rect& rc, const char* text, const std::string& fontId, int fontSize, CRGBA col, unsigned flags = TextLeft, float opacity = 1.0f, int weight = 0, bool italic = false) {
    if (rc.empty() || !text || !text[0] || col.a == 0) return;
    // ID3DXFont rejects DT_NOPREFIX / DT_END_ELLIPSIS (draws nothing), so keep
    // them out of the D3DX9 path; the rect still clips via DT_NOCLIP being unset.
    const unsigned safeFlags = flags & ~static_cast<unsigned>(DT_NOPREFIX | DT_END_ELLIPSIS);
    platform::FontManager::DrawSized(fontId, fontSize, text, rc.toCRect(), Premultiply(col, opacity), safeFlags, weight, italic);
}

// Draw a single wide glyph (icon-font codepoint) centered/positioned in rc.
inline void Glyph(const core::Rect& rc, wchar_t codepoint, const std::string& fontId, int fontSize, CRGBA col, unsigned flags = TextCenter | TextVCenter, float opacity = 1.0f) {
    if (rc.empty() || codepoint == 0 || col.a == 0) return;
    const unsigned safeFlags = flags & ~static_cast<unsigned>(DT_NOPREFIX | DT_END_ELLIPSIS);
    platform::FontManager::DrawGlyphW(fontId, fontSize, codepoint, rc.toCRect(), Premultiply(col, opacity), safeFlags);
}

// Draw text through the native GTA CFont (Pricedown / Menu / Subtitle / Gothic).
// The glyphs are queued by CFont::PrintString; call
// platform::FontManager::RenderNativePending() to flush them in paint order.
inline void NativeText(const core::Rect& rc, const char* text, platform::GameFontStyle style, int fontSize, CRGBA col, unsigned flags = TextLeft, float opacity = 1.0f) {
    if (rc.empty() || !text || !text[0] || col.a == 0) return;
    const unsigned safeFlags = flags & ~static_cast<unsigned>(DT_NOPREFIX | DT_END_ELLIPSIS);
    platform::FontManager::DrawNative(style, fontSize, text, rc.toCRect(), Premultiply(col, opacity), safeFlags);
}

inline void PushClip(const core::Rect& rc) {
    platform::Renderer::PushClipRect(rc.toCRect());
}

inline void PopClip() {
    platform::Renderer::PopClipRect();
}

} // namespace draw
} // namespace core
} // namespace sa_ui
