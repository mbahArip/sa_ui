#pragma once
#include <plugin.h>
#include <functional>
#include <string>
#include <cmath>
#include <algorithm>
#include "Theme.h"
#include "Token.h"
#include "Style.h"
#include "LayoutContext.h"
#include "Renderer.h"
#include "Font.h"
#include "Input.h"
#include "Image.h"

namespace sa_ui {

// -------------------------------------------------------------
// 1. PRESSABLE (Headless interaction primitive)
// -------------------------------------------------------------
struct InteractionState {
    bool hovered{false};
    bool focused{false};
    bool pressed{false};
    bool clicked{false};
};

inline InteractionState Pressable(unsigned int id, CRect rect, bool disabled = false) {
    if (disabled) return {};

    Input::navList.push_back(id);
    bool focused = (Input::navFocusId == id);
    bool hovered = Input::IsHovered(rect);

    if (hovered) Input::hotId = id;
    if (hovered && Input::mouseLeftDown) Input::activeId = id;

    bool mouseClicked = (Input::activeId == id && Input::mouseLeftUp && hovered);
    if (Input::mouseLeftUp && Input::activeId == id) Input::activeId = 0;

    bool navClicked = focused && Input::navConfirm;
    bool clicked = mouseClicked || navClicked;

    return { hovered, focused, (Input::activeId == id), clicked };
}

// -------------------------------------------------------------
// 2. SURFACE (Clipping container with border, radius, shadow, layout)
// -------------------------------------------------------------
class Surface {
private:
    Style m_style{};
    CRect m_rect{0.0f, 0.0f, 0.0f, 0.0f};
    bool m_hasExplicitRect{false};

public:
    Surface() = default;
    explicit Surface(CRect rect) : m_rect(rect), m_hasExplicitRect(true) {}

    static Surface Make() { return Surface{}; }
    static Surface Make(CRect rect) { return Surface{rect}; }

    Surface& style(const Style& s) { m_style = s; return *this; }

    CRect ResolveRect() const {
        if (m_hasExplicitRect) return m_rect;

        float sW = static_cast<float>(RsGlobal.maximumWidth);
        float sH = static_cast<float>(RsGlobal.maximumHeight);

        if (m_style.position == Position::Absolute) {
            float x1 = m_style.left;
            float y1 = m_style.top;
            float w = m_style.width > 0.0f ? m_style.width : (m_style.right > m_style.left ? (sW - m_style.right - x1) : 200.0f);
            float h = m_style.height > 0.0f ? m_style.height : (m_style.bottom > m_style.top ? (sH - m_style.bottom - y1) : 200.0f);
            return CRect(x1, y1, x1 + w, y1 + h);
        }

        float reqW = m_style.width;
        float reqH = m_style.height;
        if (LayoutContext::HasContext()) {
            return LayoutContext::Next(reqW, reqH);
        }
        return CRect(m_style.left, m_style.top, m_style.left + (reqW > 0.0f ? reqW : 200.0f), m_style.top + (reqH > 0.0f ? reqH : 100.0f));
    }

    void children(const std::function<void()>& content) {
        CRect rc = ResolveRect();

        // 1. Shadow elevation
        if (m_style.shadow.blur > 0.0f) {
            Renderer::DrawShadow(rc, m_style.borderRadius, m_style.shadow.offsetY, m_style.shadow.color, m_style.shadow.blur);
        }

        // 2. Background surface
        if (m_style.backgroundColor.a > 0) {
            Renderer::DrawRoundedRect(rc, m_style.backgroundColor, m_style.borderRadius);
        }

        // 3. Border
        if (m_style.borderWidth > 0.0f && m_style.borderColor.a > 0) {
            Renderer::DrawRoundedBorder(rc, m_style.borderColor, m_style.borderRadius, m_style.borderWidth);
        }

        if (!content) return;

        // Content padding box
        float padX = m_style.GetPaddingX();
        float padY = m_style.GetPaddingY();
        CRect contentRc(rc.left + padX, rc.top + padY, rc.right - padX, rc.bottom - padY);

        if (m_style.overflow == Overflow::Hidden) {
            Renderer::PushClipRect(contentRc);
        }

        FlexProps flex;
        flex.rect = contentRc;
        flex.direction = m_style.flexDirection;
        flex.gap = m_style.gap;
        flex.padding = 0.0f;
        LayoutContext::BeginFlex(flex);

        content();

        LayoutContext::End();

        if (m_style.overflow == Overflow::Hidden) {
            CFont::RenderFontBuffer(); // Flush CFont buffer under active scissor
            Renderer::PopClipRect();
        }
    }
};

// -------------------------------------------------------------
// 3. TEXT (Inline label / heading primitive)
// -------------------------------------------------------------
class Text {
private:
    const char* m_content{""};
    Style m_style{};
    CRect m_rect{0.0f, 0.0f, 0.0f, 0.0f};
    bool m_hasExplicitRect{false};
    bool m_rendered{false};

public:
    Text() = default;
    explicit Text(const char* text) : m_content(text ? text : "") {}
    explicit Text(const char* text, CRect rect) : m_content(text ? text : ""), m_rect(rect), m_hasExplicitRect(true) {}

    static Text Make(const char* text = "") { return Text{text}; }
    static Text Make(const char* text, CRect rect) { return Text{text, rect}; }

    Text& style(const Style& s) { m_style = s; return *this; }

    void Render() {
        if (m_rendered) return;
        m_rendered = true;
        if (!m_content || m_content[0] == '\0') return;
        const Theme& t = GetTheme();
        CRect rc = m_hasExplicitRect ? m_rect : (m_style.position == Position::Absolute ?
            CRect(m_style.left, m_style.top, m_style.left + (m_style.width > 0.0f ? m_style.width : 200.0f), m_style.top + (m_style.height > 0.0f ? m_style.height : 24.0f)) :
            LayoutContext::Next(m_style.width, m_style.height > 0.0f ? m_style.height : 22.0f));

        CRGBA col = m_style.textColor.a > 0 ? m_style.textColor : t.foreground;
        DWORD align = (m_style.textAlign == TextAlign::Center) ? ALIGN_CENTER : (m_style.textAlign == TextAlign::Right) ? ALIGN_RIGHT : ALIGN_LEFT;

        FontManager::DrawGameFont(t.fontLabel, m_content, rc, col, 0.35f, 0.95f, align);
    }

    operator bool() { Render(); return true; }

    ~Text() {
        if (!m_rendered) Render();
    }
};

// -------------------------------------------------------------
// 4. PARAGRAPH (Wrapped multi-line block text primitive)
// -------------------------------------------------------------
class Paragraph {
private:
    const char* m_content{""};
    Style m_style{};
    CRect m_rect{0.0f, 0.0f, 0.0f, 0.0f};
    bool m_hasExplicitRect{false};
    bool m_rendered{false};

public:
    Paragraph() = default;
    explicit Paragraph(const char* text) : m_content(text ? text : "") {}
    explicit Paragraph(const char* text, CRect rect) : m_content(text ? text : ""), m_rect(rect), m_hasExplicitRect(true) {}

    static Paragraph Make(const char* text = "") { return Paragraph{text}; }
    static Paragraph Make(const char* text, CRect rect) { return Paragraph{text, rect}; }

    Paragraph& style(const Style& s) { m_style = s; return *this; }

    void Render() {
        if (m_rendered) return;
        m_rendered = true;
        if (!m_content || m_content[0] == '\0') return;
        const Theme& t = GetTheme();
        CRect rc = m_hasExplicitRect ? m_rect : (m_style.position == Position::Absolute ?
            CRect(m_style.left, m_style.top, m_style.left + (m_style.width > 0.0f ? m_style.width : 300.0f), m_style.top + (m_style.height > 0.0f ? m_style.height : 60.0f)) :
            LayoutContext::Next(m_style.width, m_style.height > 0.0f ? m_style.height : 48.0f));

        CRGBA col = m_style.textColor.a > 0 ? m_style.textColor : t.mutedForeground;
        CFont::SetWrapx(rc.right);
        FontManager::DrawGameFont(GameFontStyle::Subtitle, m_content, rc, col, 0.28f, 0.82f, ALIGN_LEFT);
    }

    operator bool() { Render(); return true; }

    ~Paragraph() {
        if (!m_rendered) Render();
    }
};

// -------------------------------------------------------------
// 5. SEPARATOR (Divider line primitive)
// -------------------------------------------------------------
class Separator {
private:
    Style m_style{};
    CRect m_rect{0.0f, 0.0f, 0.0f, 0.0f};
    bool m_hasExplicitRect{false};
    bool m_rendered{false};

public:
    Separator() = default;
    explicit Separator(CRect rect) : m_rect(rect), m_hasExplicitRect(true) {}
    Separator(CVector2D startPos, float width, CRGBA col = {0, 0, 0, 0}, float thickness = 1.0f)
        : m_rect(startPos.x, startPos.y, startPos.x + width, startPos.y + thickness), m_hasExplicitRect(true) {
        if (col.a > 0) m_style.borderColor = col;
    }

    static Separator Make() { return Separator{}; }
    static Separator Make(CRect rect) { return Separator{rect}; }

    Separator& style(const Style& s) { m_style = s; return *this; }

    void Render() {
        if (m_rendered) return;
        m_rendered = true;
        const Theme& t = GetTheme();
        CRect rc = m_hasExplicitRect ? m_rect : (m_style.position == Position::Absolute ?
            CRect(m_style.left, m_style.top, m_style.left + (m_style.width > 0.0f ? m_style.width : 200.0f), m_style.top + (m_style.height > 0.0f ? m_style.height : 1.0f)) :
            LayoutContext::Next(m_style.width, m_style.height > 0.0f ? m_style.height : 1.0f));

        CRGBA col = m_style.borderColor.a > 0 ? m_style.borderColor : t.border;
        Renderer::DrawRect(rc, col);
    }

    operator bool() { Render(); return true; }

    ~Separator() {
        if (!m_rendered) Render();
    }
};

// -------------------------------------------------------------
// 6. IMAGE (Texture render with fit & radius clipping)
// -------------------------------------------------------------
class Image {
private:
    std::string m_imageId{};
    CRect m_rect{0.0f, 0.0f, 0.0f, 0.0f};
    bool m_hasExplicitRect{false};
    CRGBA m_tint{255, 255, 255, 255};
    ImageFit m_fit{ImageFit::Stretch};
    Style m_style{};
    bool m_rendered{false};

    void DoRender() {
        if (m_rendered) return;
        m_rendered = true;
        if (m_imageId.empty()) return;
        CRect rc = m_hasExplicitRect ? m_rect : (m_style.position == Position::Absolute ?
            CRect(m_style.left, m_style.top, m_style.left + (m_style.width > 0.0f ? m_style.width : 64.0f), m_style.top + (m_style.height > 0.0f ? m_style.height : 64.0f)) :
            LayoutContext::Next(m_style.width > 0.0f ? m_style.width : 64.0f, m_style.height > 0.0f ? m_style.height : 64.0f));

        if (m_style.borderRadius > 0.0f) {
            Renderer::PushClipRect(rc);
        }
        DrawImage(m_imageId, rc, m_tint, m_fit);
        if (m_style.borderRadius > 0.0f) {
            Renderer::PopClipRect();
        }
    }

public:
    Image() = default;
    Image(const std::string& imageId, CRect rect, CRGBA tint = {255, 255, 255, 255}, ImageFit fit = ImageFit::Stretch)
        : m_imageId(imageId), m_rect(rect), m_hasExplicitRect(true), m_tint(tint), m_fit(fit) {}

    static Image Make(const std::string& imageId = "") {
        Image img;
        img.m_imageId = imageId;
        return img;
    }

    Image& rect(CRect r)           { m_rect = r; m_hasExplicitRect = true; return *this; }
    Image& tint(CRGBA t)           { m_tint = t; return *this; }
    Image& fit(ImageFit f)         { m_fit = f; return *this; }
    Image& style(const Style& s)   { m_style = s; return *this; }

    operator bool() { DoRender(); return true; }
    ~Image() { if (!m_rendered) DoRender(); }
};

} // namespace sa_ui
