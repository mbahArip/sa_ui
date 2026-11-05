#pragma once
#include <plugin.h>
#include "CRGBA.h"
#include "Theme.h"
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

#pragma comment(lib, "gdi32.lib")

namespace sa_ui {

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
    static void Init() {
        if (m_initialized) return;
        m_initialized = true;

        plugin::Events::d3dLostEvent += [] {
            for (auto& [id, def] : m_fonts) {
                if (def.pD3dFont) {
                    def.pD3dFont->OnLostDevice();
                }
            }
        };

        plugin::Events::d3dResetEvent += [] {
            for (auto& [id, def] : m_fonts) {
                if (def.pD3dFont) {
                    def.pD3dFont->OnResetDevice();
                }
            }
        };

        plugin::Events::shutdownRwEvent += [] {
            Shutdown();
        };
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

        HRESULT hr = D3DXCreateFontA(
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
                ANTIALIASED_QUALITY,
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
            ANTIALIASED_QUALITY,
            DEFAULT_PITCH | FF_DONTCARE,
            faceName.c_str(),
            &pFont
        );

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

    static void Measure(const std::string& fontId, const char* text, float* outW, float* outH) {
        if (!text || !text[0]) {
            if (outW) *outW = 0.0f;
            if (outH) *outH = 0.0f;
            return;
        }

        FontDef* f = Get(fontId);
        if (f && f->pD3dFont) {
            RECT rc = { 0, 0, 0, 0 };
            f->pD3dFont->DrawTextA(nullptr, text, -1, &rc, DT_CALCRECT, 0);
            if (outW) *outW = static_cast<float>(rc.right - rc.left);
            if (outH) *outH = static_cast<float>(rc.bottom - rc.top);
            return;
        }

        if (outW) *outW = static_cast<float>(strlen(text) * 8.0f);
        if (outH) *outH = 14.0f;
    }

    static void Shutdown() {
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
};

} // namespace sa_ui
