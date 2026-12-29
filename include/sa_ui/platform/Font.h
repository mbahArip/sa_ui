#pragma once
#include <plugin.h>
#include "CRGBA.h"
#include "CRect.h"
#include "CFont.h"
#include "common.h"
#include "Events.h"
#include "extensions/Paths.h"
#include <d3d9.h>
#include <d3dx9core.h>
#include <string>
#include <unordered_map>
#include <vector>
#include <cstring>
#include <cstdio>

#pragma comment(lib, "gdi32.lib")

namespace sa_ui {
namespace platform {

enum class GameFontStyle {
    Gothic,
    Subtitle,
    Menu,
    Pricedown
};

enum eFontAlign {
    ALIGN_LEFT    = DT_LEFT,
    ALIGN_CENTER  = DT_CENTER,
    ALIGN_RIGHT   = DT_RIGHT,
    ALIGN_VCENTER = DT_VCENTER | DT_SINGLELINE
};

struct FontDef {
    std::string id;
    std::string filePath;
    std::string faceName;
    int height{16};
    int weight{FW_NORMAL};
    ID3DXFont* pD3dFont{nullptr};
    bool isCustomFile{false};
};

class FontManager {
private:
    static inline std::unordered_map<std::string, FontDef> m_fonts;
    static inline std::string m_defaultFontId = "";
    static inline bool m_initialized = false;

    static IDirect3DDevice9* GetDevice() {
        return reinterpret_cast<IDirect3DDevice9*>(GetD3DDevice());
    }

public:
    static constexpr unsigned int kHookD3DLost = 0x5A010011u;
    static constexpr unsigned int kHookD3DReset = 0x5A010012u;
    static constexpr unsigned int kHookShutdownRw = 0x5A010013u;

    static void OnD3DLost() {
        for (auto& [id, def] : m_fonts) {
            if (def.pD3dFont) def.pD3dFont->OnLostDevice();
        }
    }

    static void OnD3DReset() {
        for (auto& [id, def] : m_fonts) {
            if (def.pD3dFont) def.pD3dFont->OnResetDevice();
        }
    }

    static void Init() {
        if (m_initialized) return;
        m_initialized = true;

        // Explicit hook IDs so Shutdown() can unsubscribe before ASI unload.
        plugin::Events::d3dLostEvent.AddAfterAtId(kHookD3DLost, [] { OnD3DLost(); });
        plugin::Events::d3dResetEvent.AddAfterAtId(kHookD3DReset, [] { OnD3DReset(); });
        // Do not unsubscribe inside this callback (it would mutate the list being iterated);
        // ReleaseFonts only frees resources. sa_ui::Shutdown() removes hooks explicitly.
        plugin::Events::shutdownRwEvent.AddAfterAtId(kHookShutdownRw, [] { ReleaseFonts(); });
    }

    // Load TrueType / OpenType font from .ttf or .otf file on disk.
    // Auto-resolves:
    // 1. Relative to .asi folder (e.g. modloader/MyMod/fonts/Font.ttf)
    // 2. Relative to GTA SA game folder
    // 3. Absolute path
    static bool LoadFromFile(const std::string& fontId, const std::string& filePath, const std::string& faceName, int height = 16, int weight = FW_NORMAL, const std::string& fallbackFace = "") {
        Init();

        std::string resolvedPath = filePath;
        int registered = AddFontResourceExA(resolvedPath.c_str(), FR_PRIVATE, NULL);

        // Try relative to .asi directory (PLUGIN_PATH)
        if (registered <= 0) {
            char pluginRelative[MAX_PATH];
            plugin::paths::GetPluginDirRelativePathA(pluginRelative, filePath.c_str());
            registered = AddFontResourceExA(pluginRelative, FR_PRIVATE, NULL);
            if (registered > 0) {
                resolvedPath = pluginRelative;
            }
        }

        // Try relative to game directory (GAME_PATH)
        if (registered <= 0) {
            char gameRelative[MAX_PATH];
            plugin::paths::GetGameDirRelativePathA(gameRelative, filePath.c_str());
            registered = AddFontResourceExA(gameRelative, FR_PRIVATE, NULL);
            if (registered > 0) {
                resolvedPath = gameRelative;
            }
        }

        ID3DXFont* pFont = nullptr;
        IDirect3DDevice9* dev = GetDevice();
        if (!dev) return false;

        // Prefer ClearType-quality glyph rasterization (subpixel AA) with a
        // graceful fallback to grayscale AA when the device/face rejects it.
        HRESULT hr = D3DXCreateFontA(
            dev,
            height,
            0,
            weight,
            1,
            FALSE,
            DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY,
            DEFAULT_PITCH | FF_DONTCARE,
            faceName.c_str(),
            &pFont
        );

        if (FAILED(hr) || !pFont) {
            hr = D3DXCreateFontA(
                dev,
                height,
                0,
                weight,
                1,
                FALSE,
                DEFAULT_CHARSET,
                OUT_DEFAULT_PRECIS,
                ANTIALIASED_QUALITY,
                DEFAULT_PITCH | FF_DONTCARE,
                faceName.c_str(),
                &pFont
            );
        }

        if ((FAILED(hr) || !pFont) && !fallbackFace.empty()) {
            hr = D3DXCreateFontA(
                dev,
                height,
                0,
                weight,
                1,
                FALSE,
                DEFAULT_CHARSET,
                OUT_DEFAULT_PRECIS,
                CLEARTYPE_QUALITY,
                DEFAULT_PITCH | FF_DONTCARE,
                fallbackFace.c_str(),
                &pFont
            );
        }

        if (FAILED(hr) || !pFont) {
            return false;
        }

        FontDef def;
        def.id = fontId;
        def.filePath = resolvedPath;
        def.faceName = faceName;
        def.height = height;
        def.weight = weight;
        def.pD3dFont = pFont;
        def.isCustomFile = (registered > 0);

        m_fonts[fontId] = def;
        if (m_defaultFontId.empty() || fontId == "default") {
            m_defaultFontId = fontId;
        }

        return true;
    }

    // Load system font (e.g. "Segoe UI", "Arial", "Consolas")
    static bool LoadSystem(const std::string& fontId, const std::string& faceName, int height = 16, int weight = FW_NORMAL) {
        Init();
        ID3DXFont* pFont = nullptr;
        IDirect3DDevice9* dev = GetDevice();
        if (!dev) return false;

        HRESULT hr = D3DXCreateFontA(
            dev,
            height,
            0,
            weight,
            1,
            FALSE,
            DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY,
            DEFAULT_PITCH | FF_DONTCARE,
            faceName.c_str(),
            &pFont
        );
        if (FAILED(hr) || !pFont) {
            hr = D3DXCreateFontA(
                dev,
                height,
                0,
                weight,
                1,
                FALSE,
                DEFAULT_CHARSET,
                OUT_DEFAULT_PRECIS,
                ANTIALIASED_QUALITY,
                DEFAULT_PITCH | FF_DONTCARE,
                faceName.c_str(),
                &pFont
            );
        }

        if (FAILED(hr) || !pFont) {
            return false;
        }

        FontDef def;
        def.id = fontId;
        def.faceName = faceName;
        def.height = height;
        def.weight = weight;
        def.pD3dFont = pFont;
        def.isCustomFile = false;

        m_fonts[fontId] = def;
        if (m_defaultFontId.empty() || fontId == "default") {
            m_defaultFontId = fontId;
        }

        return true;
    }

    static inline bool m_useCustomFont = true;

    static void SetUseCustomFont(bool enabled) {
        m_useCustomFont = enabled;
        if (m_useCustomFont && m_fonts.empty()) {
            EnsureCustomFonts();
        }
    }

    static bool IsUseCustomFont() {
        return m_useCustomFont;
    }

    static void EnsureCustomFonts() {
        if (!m_fonts.empty()) return;
        IDirect3DDevice9* dev = GetDevice();
        if (!dev) return;

        static const std::vector<std::string> artCondFiles = {
            "6hud\\fonts\\art_condensed.ttf",
            "6hud/fonts/art_condensed.ttf",
            "6hud\\assets\\fonts\\art_condensed.ttf",
            "6hud/assets/fonts/art_condensed.ttf",
            "assets\\fonts\\art_condensed.ttf",
            "assets/fonts/art_condensed.ttf"
        };
        static const std::vector<std::string> pricedownFiles = {
            "6hud\\fonts\\pricedown.ttf",
            "6hud/fonts/pricedown.ttf",
            "6hud\\assets\\fonts\\pricedown.ttf",
            "6hud/assets/fonts/pricedown.ttf",
            "assets\\fonts\\pricedown.ttf",
            "assets/fonts/pricedown.ttf"
        };
        static const std::vector<std::string> artFiles = {
            "6hud\\fonts\\art.ttf",
            "6hud/fonts/art.ttf",
            "6hud\\assets\\fonts\\art.ttf",
            "6hud/assets/fonts/art.ttf",
            "assets\\fonts\\art.ttf",
            "assets/fonts/art.ttf"
        };

        // 1. Menu font -> art.ttf regular (16px) for relaxed, open kerning
        for (const auto& path : artFiles) {
            if (LoadFromFile("menu", path, "GTAArtDeco", 16, FW_NORMAL, "GTAArtDeco Condensed Heavy")) break;
        }
        for (const auto& path : artFiles) {
            if (LoadFromFile("default", path, "GTAArtDeco", 16, FW_NORMAL, "GTAArtDeco Condensed Heavy")) break;
        }

        // 2. Section font -> art.ttf bold (16px)
        for (const auto& path : artFiles) {
            if (LoadFromFile("section", path, "GTAArtDeco", 16, FW_BOLD, "GTAArtDeco Condensed Heavy")) break;
        }

        // 3. Title font -> art.ttf bold (24px) | Pricedown font -> pricedown.ttf (24px)
        for (const auto& path : artFiles) {
            if (LoadFromFile("title", path, "GTAArtDeco", 24, FW_BOLD, "GTAArtDeco Condensed Heavy")) break;
        }
        for (const auto& path : pricedownFiles) {
            if (LoadFromFile("pricedown", path, "PricedownGTAVInt", 24, FW_BOLD, "Pricedown")) break;
        }

        // 4. Small / Body / Else font -> art.ttf (small: 14px, body: 16px)
        for (const auto& path : artFiles) {
            if (LoadFromFile("small", path, "GTAArtDeco", 14, FW_NORMAL, "GTAArtDeco Condensed Heavy")) break;
        }
        for (const auto& path : artFiles) {
            if (LoadFromFile("body", path, "GTAArtDeco", 16, FW_NORMAL, "GTAArtDeco Condensed Heavy")) break;
        }
    }

    static void EnsureDefaultFonts() {
        EnsureCustomFonts();
    }

    static void SetDefault(const std::string& fontId) {
        m_defaultFontId = fontId;
    }

    // Return a font resource at a specific pixel height, creating it on demand
    // from the base font's face. Falls back to the base font (or nullptr).
    static FontDef* GetSized(const std::string& fontId, int height) {
        if (!m_useCustomFont) return nullptr;
        if (height <= 0) return Get(fontId);
        if (m_fonts.empty()) EnsureCustomFonts();
        const std::string& baseId = fontId.empty() ? m_defaultFontId : fontId;
        FontDef* base = Get(baseId);
        if (!base) return nullptr;
        if (base->height == height) return base;

        const std::string sizedId = baseId + "#" + std::to_string(height);
        auto it = m_fonts.find(sizedId);
        if (it != m_fonts.end()) return &it->second;

        IDirect3DDevice9* dev = GetDevice();
        if (!dev) return base;

        ID3DXFont* pFont = nullptr;
        HRESULT hr = D3DXCreateFontA(
            dev, height, 0, base->weight, 1, FALSE, DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
            base->faceName.c_str(), &pFont);
        if (FAILED(hr) || !pFont) {
            hr = D3DXCreateFontA(
                dev, height, 0, base->weight, 1, FALSE, DEFAULT_CHARSET,
                OUT_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
                base->faceName.c_str(), &pFont);
        }
        if (FAILED(hr) || !pFont) return base;

        FontDef def = *base;
        def.id = sizedId;
        def.height = height;
        def.pD3dFont = pFont;
        def.isCustomFile = false; // the face resource is owned by the base entry
        m_fonts[sizedId] = def;
        return &m_fonts[sizedId];
    }

    static void DrawSized(const std::string& fontId, int height, const char* text, CRect rect, CRGBA color, DWORD alignFlags = ALIGN_LEFT | DT_NOCLIP) {
        if (!text || !text[0]) return;
        if (m_useCustomFont) {
            FontDef* f = GetSized(fontId, height);
            if (f && f->pD3dFont) {
                IDirect3DDevice9* dev = GetDevice();
                if (dev) {
                    dev->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
                    dev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
                }
                RECT rc = { static_cast<LONG>(rect.left), static_cast<LONG>(rect.top), static_cast<LONG>(rect.right), static_cast<LONG>(rect.bottom) };
                DWORD d3dFlags = alignFlags;
                if ((d3dFlags & DT_VCENTER) && !(d3dFlags & DT_WORDBREAK)) d3dFlags |= DT_SINGLELINE;
                f->pD3dFont->DrawTextA(nullptr, text, -1, &rc, d3dFlags, D3DCOLOR_RGBA(color.r, color.g, color.b, color.a));
                return;
            }
        }
        Draw(fontId, text, rect, color, alignFlags);
    }

    static void MeasureSized(const std::string& fontId, int height, const char* text, float* outW, float* outH, float maxWidth = 0.0f, bool wrap = false) {
        if (!text || !text[0]) {
            if (outW) *outW = 0.0f;
            if (outH) *outH = 0.0f;
            return;
        }
        if (m_useCustomFont) {
            FontDef* f = GetSized(fontId, height);
            if (f && f->pD3dFont) {
                RECT rc = { 0, 0, maxWidth > 0.0f ? static_cast<LONG>(maxWidth) : 0L, 0 };
                DWORD flags = DT_CALCRECT;
                if (wrap && maxWidth > 0.0f) flags |= DT_WORDBREAK;
                f->pD3dFont->DrawTextA(nullptr, text, -1, &rc, flags, 0);
                if (outW) *outW = static_cast<float>(rc.right - rc.left);
                if (outH) *outH = static_cast<float>(rc.bottom - rc.top);
                return;
            }
        }
        Measure(fontId, text, outW, outH, maxWidth, wrap);
    }

    static FontDef* Get(const std::string& fontId = "") {
        if (!m_useCustomFont) return nullptr;
        if (m_fonts.empty()) {
            EnsureCustomFonts();
        }
        const std::string& target = fontId.empty() ? m_defaultFontId : fontId;
        auto it = m_fonts.find(target);
        if (it != m_fonts.end()) return &it->second;

        if ((target == "menu" || target == "default" || target.empty()) && m_fonts.find("default") != m_fonts.end()) {
            return &m_fonts["default"];
        }
        if ((target == "title" || target == "pricedown") && m_fonts.find("pricedown") != m_fonts.end()) {
            return &m_fonts["pricedown"];
        }
        if (m_fonts.find("small") != m_fonts.end()) {
            return &m_fonts["small"];
        }
        if (m_fonts.find("default") != m_fonts.end()) {
            return &m_fonts["default"];
        }
        return nullptr;
    }

    static void Draw(const std::string& fontId, const char* text, CRect rect, CRGBA color, DWORD alignFlags = ALIGN_LEFT | DT_NOCLIP) {
        if (!text || !text[0]) return;

        if (m_useCustomFont) {
            FontDef* f = Get(fontId);
            if (f && f->pD3dFont) {
                IDirect3DDevice9* dev = GetDevice();
                if (dev) {
                    dev->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
                    dev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
                }
                RECT rc = { static_cast<LONG>(rect.left), static_cast<LONG>(rect.top), static_cast<LONG>(rect.right), static_cast<LONG>(rect.bottom) };
                D3DCOLOR d3dCol = D3DCOLOR_RGBA(color.r, color.g, color.b, color.a);
                DWORD d3dFlags = alignFlags;
                if ((d3dFlags & DT_VCENTER) && !(d3dFlags & DT_WORDBREAK)) {
                    d3dFlags |= DT_SINGLELINE;
                }
                f->pD3dFont->DrawTextA(nullptr, text, -1, &rc, d3dFlags, d3dCol);
                return;
            }
        }

        // Native GTA SA CFont fallback (when custom fonts disabled or unavailable)
        CFont::SetColor(color);
        CFont::SetBackground(false, false);
        CFont::SetProportional(true);
        CFont::SetDropShadowPosition(0);
        CFont::SetEdge(0);
        if (fontId == "title" || fontId == "pricedown") {
            CFont::SetFontStyle(FONT_PRICEDOWN);
            CFont::SetScale(0.58f, 1.38f);
        } else {
            CFont::SetFontStyle(FONT_MENU);
            if (fontId == "small") {
                CFont::SetScale(0.30f, 0.82f);
            } else {
                CFont::SetScale(0.36f, 0.96f);
            }
        }
        CFont::SetWrapx(static_cast<float>(RsGlobal.maximumWidth));
        CFont::SetCentreSize(static_cast<float>(RsGlobal.maximumWidth));
        CFont::SetRightJustifyWrap(0.0f);
        float textY = (alignFlags & DT_VCENTER) ? (rect.top + std::max(0.0f, (rect.bottom - rect.top - 12.0f) * 0.5f)) : rect.top;
        if (alignFlags & DT_CENTER) {
            CFont::SetOrientation(eFontAlignment::ALIGN_CENTER);
            CFont::PrintString(rect.left + (rect.right - rect.left) * 0.5f, textY, const_cast<char*>(text));
        } else if (alignFlags & DT_RIGHT) {
            CFont::SetOrientation(eFontAlignment::ALIGN_RIGHT);
            CFont::PrintString(rect.right, textY, const_cast<char*>(text));
        } else {
            CFont::SetOrientation(eFontAlignment::ALIGN_LEFT);
            CFont::PrintString(rect.left, textY, const_cast<char*>(text));
        }
    }

    static void DrawGameFont(GameFontStyle style, const char* text, CRect rect, CRGBA color, float scaleX = 0.35f, float scaleY = 0.95f, DWORD alignFlags = ALIGN_LEFT) {
        if (!text || !text[0]) return;

        CFont::SetScale(scaleX, scaleY);
        CFont::SetColor(color);
        CFont::SetBackground(false, false);
        CFont::SetProportional(true);
        CFont::SetDropShadowPosition(0);
        CFont::SetEdge(0);
        CFont::SetFontStyle(style == GameFontStyle::Gothic ? FONT_GOTHIC :
                            style == GameFontStyle::Subtitle ? FONT_SUBTITLES :
                            style == GameFontStyle::Menu ? FONT_MENU : FONT_PRICEDOWN);
        CFont::SetWrapx(static_cast<float>(RsGlobal.maximumWidth));
        CFont::SetCentreSize(static_cast<float>(RsGlobal.maximumWidth));
        CFont::SetRightJustifyWrap(0.0f);

        float textY = (alignFlags & DT_VCENTER) ? (rect.top + std::max(0.0f, (rect.bottom - rect.top - (14.0f * (scaleY / 0.95f))) * 0.5f)) : rect.top;
        if (alignFlags & DT_CENTER) {
            CFont::SetOrientation(eFontAlignment::ALIGN_CENTER);
            CFont::PrintString(rect.left + (rect.right - rect.left) * 0.5f, textY, const_cast<char*>(text));
        } else if (alignFlags & DT_RIGHT) {
            CFont::SetOrientation(eFontAlignment::ALIGN_RIGHT);
            CFont::PrintString(rect.right, textY, const_cast<char*>(text));
        } else {
            CFont::SetOrientation(eFontAlignment::ALIGN_LEFT);
            CFont::PrintString(rect.left, textY, const_cast<char*>(text));
        }
    }

    static void Measure(const std::string& fontId, const char* text, float* outW, float* outH, float maxWidth = 0.0f, bool wrap = false) {
        if (!text || !text[0]) {
            if (outW) *outW = 0.0f;
            if (outH) *outH = 0.0f;
            return;
        }

        FontDef* f = Get(fontId);
        if (f && f->pD3dFont) {
            RECT rc = { 0, 0, maxWidth > 0.0f ? static_cast<LONG>(maxWidth) : 0L, 0 };
            DWORD flags = DT_CALCRECT;
            if (wrap && maxWidth > 0.0f) flags |= DT_WORDBREAK;
            f->pD3dFont->DrawTextA(nullptr, text, -1, &rc, flags, 0);
            if (outW) *outW = static_cast<float>(rc.right - rc.left);
            if (outH) *outH = static_cast<float>(rc.bottom - rc.top);
            return;
        }

        // Approximate native CFont metrics (native text is drawn at ~0.36 scale, ~14px line).
        const float lineHeight = 15.0f;
        if (wrap && maxWidth > 0.0f) {
            float lineWidth = 0.0f;
            float bestWidth = 0.0f;
            int lines = 1;
            for (const char* p = text; *p; ++p) {
                if (*p == '\n') {
                    bestWidth = (std::max)(bestWidth, lineWidth);
                    lineWidth = 0.0f;
                    ++lines;
                    continue;
                }
                const float cw = 7.0f;
                if (lineWidth + cw > maxWidth && lineWidth > 0.0f) {
                    bestWidth = (std::max)(bestWidth, lineWidth);
                    lineWidth = 0.0f;
                    ++lines;
                }
                lineWidth += cw;
            }
            bestWidth = (std::max)(bestWidth, lineWidth);
            if (outW) *outW = (std::min)(bestWidth, maxWidth);
            if (outH) *outH = static_cast<float>(lines) * lineHeight;
            return;
        }

        if (outW) *outW = static_cast<float>(strlen(text) * 7.0f);
        if (outH) *outH = lineHeight;
    }

    static float LineHeight(const std::string& fontId) {
        float w = 0.0f, h = 0.0f;
        Measure(fontId, "Ag", &w, &h);
        return h > 0.0f ? h : 15.0f;
    }

    // Draw a single Unicode glyph (e.g. a Lucide/Tabler icon-font codepoint in
    // the Private Use Area). Uses the wide ID3DXFont path; ANSI DrawTextA would
    // mangle PUA codepoints. No CFont fallback for PUA glyphs (draws nothing).
    static bool DrawGlyphW(const std::string& fontId, int height, wchar_t glyph, CRect rect, CRGBA color, DWORD alignFlags = ALIGN_CENTER | ALIGN_VCENTER) {
        if (glyph == 0 || !m_useCustomFont) return false;
        FontDef* f = GetSized(fontId, height);
        if (!f || !f->pD3dFont) return false;
        IDirect3DDevice9* dev = GetDevice();
        if (dev) {
            dev->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
            dev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
        }
        RECT rc = { static_cast<LONG>(rect.left), static_cast<LONG>(rect.top), static_cast<LONG>(rect.right), static_cast<LONG>(rect.bottom) };
        DWORD flags = alignFlags;
        if (flags & DT_VCENTER) flags |= DT_SINGLELINE;
        const wchar_t str[2] = { glyph, 0 };
        f->pD3dFont->DrawTextW(nullptr, str, 1, &rc, flags, D3DCOLOR_RGBA(color.r, color.g, color.b, color.a));
        return true;
    }

    static bool MeasureGlyphW(const std::string& fontId, int height, wchar_t glyph, float* outW, float* outH) {
        if (glyph == 0 || !m_useCustomFont) {
            if (outW) *outW = static_cast<float>(height);
            if (outH) *outH = static_cast<float>(height);
            return false;
        }
        FontDef* f = GetSized(fontId, height);
        if (!f || !f->pD3dFont) {
            if (outW) *outW = static_cast<float>(height);
            if (outH) *outH = static_cast<float>(height);
            return false;
        }
        RECT rc = { 0, 0, 0, 0 };
        const wchar_t str[2] = { glyph, 0 };
        f->pD3dFont->DrawTextW(nullptr, str, 1, &rc, DT_CALCRECT | DT_SINGLELINE, 0);
        if (outW) *outW = static_cast<float>(rc.right - rc.left);
        if (outH) *outH = static_cast<float>(rc.bottom - rc.top);
        return true;
    }

    // -----------------------------------------------------------------
    // Native GTA CFont text (Pricedown / Menu / Subtitle / Gothic).
    // Text is queued by CFont::PrintString and drawn when the caller flushes
    // (RenderNativePending) or the game flushes its own buffer.
    // -----------------------------------------------------------------
    static inline bool m_nativePending = false;

    static short NativeStyleId(GameFontStyle style) {
        switch (style) {
        case GameFontStyle::Gothic: return FONT_GOTHIC;
        case GameFontStyle::Subtitle: return FONT_SUBTITLES;
        case GameFontStyle::Menu: return FONT_MENU;
        case GameFontStyle::Pricedown: return FONT_PRICEDOWN;
        }
        return FONT_MENU;
    }

    static void ApplyNativeStyle(GameFontStyle style) {
        CFont::SetFontStyle(NativeStyleId(style));
        CFont::SetProportional(true);
        CFont::SetBackground(false, false);
        CFont::SetDropShadowPosition(0);
        CFont::SetEdge(0);
        // SetColor multiplies alpha by the global AlphaFade; keep it neutral so
        // element opacity is the only alpha multiplier.
        CFont::SetAlphaFade(255.0f);
        CFont::SetDropColor(CRGBA{0, 0, 0, 255});
    }

    // CFont draws glyphs into a cell Scale.y * 20 tall and advances lines by
    // Scale.y * 18. Calibrate Y so text_size(px) gives a px-tall glyph cell,
    // then derive X from the game's vanilla per-style SetScale X:Y ratios,
    // aspect-corrected to the resolution (same factor as StretchX/StretchY vs
    // the 640x448 canvas). Non-uniform X keeps Pricedown/Gothic cells from
    // overlapping.
    static void NativeScaleForPx(GameFontStyle style, int px, float& outSx, float& outSy) {
        const int targetPx = px > 0 ? px : 15;
        float baseRatio = 0.42f / 0.95f; // Menu
        switch (style) {
        case GameFontStyle::Pricedown: baseRatio = 0.60f / 0.80f; break;
        case GameFontStyle::Gothic: baseRatio = 0.90f / 1.70f; break;
        case GameFontStyle::Subtitle: baseRatio = 0.40f / 0.80f; break;
        default: baseRatio = 0.42f / 0.95f; break;
        }
        const float sw = static_cast<float>(RsGlobal.maximumWidth > 0 ? RsGlobal.maximumWidth : 1600);
        const float sh = static_cast<float>(RsGlobal.maximumHeight > 0 ? RsGlobal.maximumHeight : 900);
        const float aspectFactor = (sw / 640.0f) / (sh / 448.0f);

        outSy = static_cast<float>(targetPx) / 20.0f;
        outSx = outSy * baseRatio * aspectFactor;
    }

    // Visual height of `lines` CFont lines: first line cell is 20*sy tall, each
    // following line advances 18*sy.
    static float NativeTextHeight(float sy, short lines) {
        const float n = static_cast<float>(lines < 1 ? 1 : lines);
        return sy * (18.0f * n + 2.0f);
    }

    static void MeasureNative(GameFontStyle style, const char* text, int px, float maxWidth, bool wrap, float* outW, float* outH) {
        if (outW) *outW = 0.0f;
        if (outH) *outH = 0.0f;
        if (!text || !text[0]) return;
        float sx = 0.0f, sy = 0.0f;
        NativeScaleForPx(style, px, sx, sy);
        ApplyNativeStyle(style);
        CFont::SetOrientation(eFontAlignment::ALIGN_LEFT);
        CFont::SetScale(sx, sy);
        const float wrapW = (wrap && maxWidth > 0.0f) ? maxWidth : 4096.0f;
        CFont::SetWrapx(wrapW);
        CFont::SetCentreSize(wrapW);
        CFont::SetRightJustifyWrap(0.0f);

        // GetTextRect reports the wrap box width, not the string width; measure
        // the full string and the wrapped line count separately.
        float w = CFont::GetStringWidth(text, true, false);
        if (w < 0.0f) w = -w;
        if (wrap && maxWidth > 0.0f && w > maxWidth) w = maxWidth;
        const short lines = CFont::GetNumberLines(0.0f, 0.0f, text);
        float h = NativeTextHeight(sy, lines);

        if (w <= 0.0f) w = static_cast<float>(strlen(text)) * static_cast<float>(px > 0 ? px : 15) * 0.5f;
        if (h <= 0.0f) h = static_cast<float>(px > 0 ? px : 15);
        if (outW) *outW = w;
        if (outH) *outH = h;
    }

    static void DrawNative(GameFontStyle style, int px, const char* text, CRect rect, CRGBA color, DWORD alignFlags = ALIGN_LEFT) {
        if (!text || !text[0]) return;
        float sx = 0.0f, sy = 0.0f;
        NativeScaleForPx(style, px, sx, sy);
        ApplyNativeStyle(style);
        CFont::SetScale(sx, sy);
        CFont::SetColor(color);

        const bool center = (alignFlags & DT_CENTER) != 0;
        const bool right = (alignFlags & DT_RIGHT) != 0;
        const bool vcenter = (alignFlags & DT_VCENTER) != 0;
        const bool wrap = (alignFlags & DT_WORDBREAK) != 0;
        const float wrapW = (wrap && rect.right > rect.left) ? (rect.right - rect.left) : 4096.0f;

        // Measure while left-aligned so line count uses the same wrap width.
        CFont::SetOrientation(eFontAlignment::ALIGN_LEFT);
        CFont::SetWrapx(wrapW);
        CFont::SetCentreSize(wrapW);
        CFont::SetRightJustifyWrap(0.0f);
        const short lines = CFont::GetNumberLines(0.0f, 0.0f, text);
        float th = NativeTextHeight(sy, lines);
        if (th <= 0.0f) th = static_cast<float>(px > 0 ? px : 15);

        float y = rect.top;
        if (vcenter) {
            y = rect.top + (rect.bottom - rect.top - th) * 0.5f;
            if (y < rect.top) y = rect.top;
        }

        CFont::SetOrientation(center ? eFontAlignment::ALIGN_CENTER : (right ? eFontAlignment::ALIGN_RIGHT : eFontAlignment::ALIGN_LEFT));
        const float x = center ? ((rect.left + rect.right) * 0.5f) : (right ? rect.right : rect.left);
        CFont::PrintString(x, y, text);
        m_nativePending = true;
    }

    // Draw queued native CFont text immediately so it lands in UI paint order.
    static void RenderNativePending() {
        if (!m_nativePending) return;
        m_nativePending = false;
        CFont::RenderFontBuffer();
    }

    // Release D3D fonts + face resources only (safe to call from inside the
    // shutdownRwEvent callback without mutating the hook list being iterated).
    static void ReleaseFonts() {
        for (auto& [id, def] : m_fonts) {
            if (def.pD3dFont) {
                def.pD3dFont->Release();
                def.pD3dFont = nullptr;
            }
            if (def.isCustomFile && !def.filePath.empty()) {
                RemoveFontResourceExA(def.filePath.c_str(), FR_PRIVATE, NULL);
            }
        }
        m_fonts.clear();
        m_initialized = false;
    }

    static void UnsubscribeHooks() {
        plugin::Events::d3dLostEvent.RemoveAfterById(kHookD3DLost);
        plugin::Events::d3dResetEvent.RemoveAfterById(kHookD3DReset);
        plugin::Events::shutdownRwEvent.RemoveAfterById(kHookShutdownRw);
    }

    static void Shutdown() {
        UnsubscribeHooks();
        ReleaseFonts();
    }
};

} // namespace platform
} // namespace sa_ui
