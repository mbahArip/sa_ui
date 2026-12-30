#pragma once

// sa_ui — HTML-like native UI core, overridable shadcn-style tokens, and kit.
//
// Layers:
//   platform/  RenderWare/D3D9 renderer, fonts, images, input
//   token/     Theme (every token overridable) + token:: getters
//   core/      Element tree, flex layout, interaction runtime, overlays
//   kit/       shadcn-style components built on core + token + headless

#include "platform/Renderer.h"
#include "platform/Font.h"
#include "platform/Image.h"
#include "platform/Input.h"
#include "platform/Gamepad.h"
#include "platform/Icons.h"

#include "token/Theme.h"
#include "token/Token.h"

#include "core/Types.h"
#include "core/Element.h"
#include "core/Layout.h"
#include "core/Draw.h"
#include "core/Runtime.h"
#include "core/Headless.h"

#include "kit/Common.h"
#include "kit/Basics.h"
#include "kit/Icon.h"
#include "kit/Prompts.h"
#include "kit/Forms.h"
#include "kit/Overlays.h"
#include "kit/Navigation.h"
#include "kit/Data.h"

#include "CTimer.h"
#include "CCamera.h"

namespace sa_ui {

inline bool s_wasUiOpen = false;
inline float s_originalTimeScale = 1.0f;
inline bool s_initialized = false;

/// Initialize the library: applies the theme, starts the renderer, input hooks and
/// default font stack (Source Sans Pro from cache/Google Fonts, else Segoe UI/Arial/CFont),
/// and loads bundled icon fonts. Call once from initRwEvent.
inline void Init(const Theme& theme = Theme::ZincDark()) {
    SetTheme(theme);
    platform::Renderer::Init();
    platform::FontManager::Init();
    platform::Input::Init();

    // Default D3DX font: Source Sans Pro (downloaded/cached from Google Fonts),
    // else Segoe UI -> Arial -> native CFont fallback.
    platform::FontManager::LoadDefaultFont();

    // Optional bundled icon fonts (resolve relative to .asi / game dir).
    // Missing files are ignored; kit::Icon simply renders nothing.
    platform::IconManager::LoadLucide();
    platform::IconManager::LoadTabler();
    s_initialized = true;
}

/// Start a frame: polls pending font downloads, updates input, handles open/close
/// transitions (time scale, cursor recenter) and draws the backdrop overlay when open.
/// Build and render your element roots between BeginFrame and EndFrame.
inline void BeginFrame(bool uiOpen) {
    // Hot-reloaded plugins never see initRwEvent again; initialize lazily.
    if (!s_initialized) Init(GetTheme());
    platform::FontManager::PollPendingFonts();
    const Theme& theme = GetTheme();
    core::Runtime::Get().BeginFrame(uiOpen);

    // Time scale slowing / pausing management
    if (uiOpen && !s_wasUiOpen) {
        s_originalTimeScale = CTimer::ms_fTimeScale;
        if (theme.slowTimeWhenOpen) {
            CTimer::ms_fTimeScale = theme.timeScaleOnOpen;
        }
    } else if (!uiOpen && s_wasUiOpen) {
        if (theme.slowTimeWhenOpen) {
            CTimer::ms_fTimeScale = (s_originalTimeScale > 0.0f) ? s_originalTimeScale : 1.0f;
        }
        TheCamera.m_nMotionBlur = 0;
        TheCamera.m_nMotionBlurAddAlpha = 0;

        // Recenter cursor to protect flight/driving mouse look from snapping.
        if (platform::Input::gameHwnd && RsGlobal.maximumWidth > 0 && RsGlobal.maximumHeight > 0) {
            POINT pt{ RsGlobal.maximumWidth / 2, RsGlobal.maximumHeight / 2 };
            ClientToScreen(platform::Input::gameHwnd, &pt);
            SetCursorPos(pt.x, pt.y);
            platform::Input::mousePos = { static_cast<float>(pt.x), static_cast<float>(pt.y) };
            platform::Input::mouseDelta = { 0.0f, 0.0f };
        }
    }
    s_wasUiOpen = uiOpen;

    if (uiOpen && theme.showBackdropOverlay) {
        const float sW = static_cast<float>(RsGlobal.maximumWidth);
        const float sH = static_cast<float>(RsGlobal.maximumHeight);
        platform::Renderer::DrawBackdropOverlay(CRect(0.0f, 0.0f, sW, sH), theme.backdropOverlayCol);
    }
}

/// Finish a frame: builds toasts, lays out and paints submitted trees, flushes native
/// CFont text and draws the cursor when the UI is open.
inline void EndFrame(bool uiOpen) {
    if (uiOpen) {
        kit::Toast::Build();
    }
    core::Runtime::Get().EndFrame(uiOpen);
    platform::FontManager::RenderNativePending();
    if (uiOpen) {
        platform::Input::DrawCursor(GetTheme().foreground, GetTheme().useGameDefaultCursor);
    }
}

/// Restore time scale and motion blur, cancel pending font downloads, and release
/// renderer/input/font/image resources plus the library's event hooks. Safe to call
/// from shutdownRwEvent and unload paths.
inline void Shutdown() {
    if (s_wasUiOpen && GetTheme().slowTimeWhenOpen) {
        CTimer::ms_fTimeScale = 1.0f;
    }
    TheCamera.m_nMotionBlur = 0;
    TheCamera.m_nMotionBlurAddAlpha = 0;
    platform::Renderer::Shutdown();
    platform::Input::Shutdown();
    platform::Gamepad::Shutdown();
    platform::IconManager::Shutdown();
    platform::FontManager::Shutdown();
    platform::ImageManager::Shutdown();
    s_initialized = false;
}

} // namespace sa_ui
