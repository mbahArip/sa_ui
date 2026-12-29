#pragma once

#include <windows.h>
#include <string>

// Optional Silent's GInputSA binding.
// The header is detected with __has_include so consumers without the ginputAPI
// include directory still compile against the vanilla CPad/XInput path.
#if !defined(SA_UI_HAS_GINPUT)
#  if defined(__has_include)
#    if __has_include(<GInputAPI.h>)
#      define SA_UI_HAS_GINPUT 1
#    else
#      define SA_UI_HAS_GINPUT 0
#    endif
#  else
#    define SA_UI_HAS_GINPUT 0
#  endif
#endif

#if SA_UI_HAS_GINPUT
#  ifndef GINPUT_COMPILE_SA_VERSION
#    define GINPUT_COMPILE_SA_VERSION
#  endif
#  include <GInputAPI.h>
#endif

namespace sa_ui {
namespace platform {

enum class PadDevice {
    None,        // GInput absent or player is on keyboard/mouse -> vanilla labels
    Vanilla,     // explicit vanilla gamepad/CPad labels
    Xbox,
    PlayStation
};

enum class PadAction {
    Confirm,
    Cancel,
    Up,
    Down,
    Left,
    Right,
    AdjustLeft,
    AdjustRight,
    TabPrev,
    TabNext
};

class Gamepad {
public:
    // Call once per frame from Input::Update. Loading is deferred until the UI is
    // active and GInputSA.asi is actually loaded, so ASI load order is safe.
    static void Update(bool uiActive) {
#if SA_UI_HAS_GINPUT
        if (!uiActive) {
            s_connected = false;
            s_inHands = false;
            return;
        }
        EnsureLoaded();
        if (!s_available || !s_pad) {
            s_connected = false;
            s_inHands = false;
            return;
        }
        if (s_settingsDirty) FetchSettings();
        s_connected = s_pad->IsPadConnected();
        s_inHands = s_pad->HasPadInHands();
#else
        (void)uiActive;
        s_connected = false;
        s_inHands = false;
#endif
    }

    static void Shutdown() {
#if SA_UI_HAS_GINPUT
        if (s_loadAttempted && !s_released) {
            GInput_Release();
            s_released = true;
        }
        s_pad = nullptr;
#endif
        s_available = false;
        s_connected = false;
        s_inHands = false;
        s_playStationGlyphs = false;
        s_settingsDirty = false;
        s_version = -1;
        s_leftDeadzone = 0.0f;
        s_rightDeadzone = 0.0f;
        s_invertLook = false;
    }

    static bool IsAvailable() { return s_available; }
    static bool IsConnected() { return s_available && s_connected; }
    static bool HasPadInHands() { return s_available && s_connected && s_inHands; }
    static bool UsePlayStationGlyphs() { return s_available && s_playStationGlyphs; }
    static int Version() { return s_version; }
    static float LeftStickDeadzone() { return s_leftDeadzone; }
    static float RightStickDeadzone() { return s_rightDeadzone; }
    static bool InvertLook() { return s_invertLook; }

    // Xbox/PlayStation only while GInput is available and the player is actively
    // using the pad; keyboard/mouse or absent GInput -> None (vanilla labels).
    static PadDevice Device() {
        if (!s_available || !s_connected || !s_inHands) return PadDevice::None;
        return s_playStationGlyphs ? PadDevice::PlayStation : PadDevice::Xbox;
    }

    static const char* ActionLabel(PadAction action, PadDevice device) {
        if (device == PadDevice::PlayStation) {
            switch (action) {
            case PadAction::Confirm: return "Cross";
            case PadAction::Cancel: return "Circle";
            case PadAction::TabPrev: return "L1";
            case PadAction::TabNext: return "R1";
            default: break;
            }
            return DirectionLabel(action);
        }
        if (device == PadDevice::Xbox) {
            switch (action) {
            case PadAction::Confirm: return "A";
            case PadAction::Cancel: return "B";
            case PadAction::TabPrev: return "LB";
            case PadAction::TabNext: return "RB";
            default: break;
            }
            return DirectionLabel(action);
        }
        // Vanilla / None fallback labels.
        switch (action) {
        case PadAction::Confirm: return "Enter";
        case PadAction::Cancel: return "Esc";
        case PadAction::TabPrev: return "L1";
        case PadAction::TabNext: return "R1";
        default: break;
        }
        return DirectionLabel(action);
    }

    static const char* ActionLabel(PadAction action) {
        return ActionLabel(action, Device());
    }

private:
    static const char* DirectionLabel(PadAction action) {
        switch (action) {
        case PadAction::Up: return "Up";
        case PadAction::Down: return "Down";
        case PadAction::Left: case PadAction::AdjustLeft: return "Left";
        case PadAction::Right: case PadAction::AdjustRight: return "Right";
        default: return "";
        }
    }

#if SA_UI_HAS_GINPUT
    static void OnSettingsReload() {
        s_settingsDirty = true;
    }

    static void EnsureLoaded() {
        if (s_loadAttempted || s_released) return;
        // GInput_Load caches failure internally, so only call it once the ASI is
        // present in the process (ASI load order can vary).
        if (GetModuleHandleA("GInputSA.asi") == nullptr) return;

        s_loadAttempted = true;
        IGInputPad* padPtr = nullptr;
        if (!GInput_Load(&padPtr) || padPtr == nullptr) {
            s_available = false;
            s_pad = nullptr;
            return;
        }
        s_pad = padPtr;
        s_version = s_pad->GetVersion();
        if (s_version < GINPUT_MODVERSION) {
            s_available = false;
            s_pad = nullptr;
            return;
        }
        s_available = true;
        s_pad->SendEvent(GINPUT_EVENT_REGISTER_SETTINGS_RELOAD_CALLBACK, reinterpret_cast<void*>(&OnSettingsReload));
        s_settingsDirty = true;
    }

    static void FetchSettings() {
        if (!s_pad || !s_available) return;
        s_settingsDirty = false;

        GINPUT_GENERAL_SETTINGS general{};
        general.cbSize = sizeof(GINPUT_GENERAL_SETTINGS);
        s_pad->SendConstEvent(GINPUT_EVENT_FETCH_GENERAL_SETTINGS, &general);
        s_playStationGlyphs = general.PlayStationButtons;

        GINPUT_PAD_SETTINGS padSettings{};
        padSettings.cbSize = sizeof(GINPUT_PAD_SETTINGS);
        s_pad->SendConstEvent(GINPUT_EVENT_FETCH_PAD_SETTINGS, &padSettings);
        s_leftDeadzone = padSettings.LeftStickDeadzone;
        s_rightDeadzone = padSettings.RightStickDeadzone;
        s_invertLook = padSettings.InvertLook;
    }

    static inline IGInputPad* s_pad = nullptr;
#endif
    static inline bool s_loadAttempted{false};
    static inline bool s_released{false};
    static inline bool s_available{false};
    static inline bool s_connected{false};
    static inline bool s_inHands{false};
    static inline bool s_playStationGlyphs{false};
    static inline bool s_settingsDirty{false};
    static inline int s_version{-1};
    static inline float s_leftDeadzone{0.0f};
    static inline float s_rightDeadzone{0.0f};
    static inline bool s_invertLook{false};
};

} // namespace platform
} // namespace sa_ui
