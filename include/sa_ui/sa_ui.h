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

inline void Init(const Theme& theme = Theme::ZincDark()) {
    SetTheme(theme);
    platform::Renderer::Init();
    platform::FontManager::Init();
    platform::Input::Init();

    // Optional bundled icon fonts (resolve relative to .asi / game dir).
    // Missing files are ignored; kit::Icon simply renders nothing.
    platform::IconManager::LoadLucide();
    platform::IconManager::LoadTabler();
    s_initialized = true;
}

inline void BeginFrame(bool uiOpen) {
    // Hot-reloaded plugins never see initRwEvent again; initialize lazily.
    if (!s_initialized) Init(GetTheme());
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
