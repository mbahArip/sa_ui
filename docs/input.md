# Input and gamepad

`sa_ui` handles mouse, keyboard and gamepad input for you. While the UI is open it hooks the
game window procedure and suppresses game controls, camera mouse look and the pause menu.
When the UI closes, the hooks restore them. Bind controls through the element callbacks
(`on_press`, `on_drag`, `on_adjust`, `on_change`); see [core.md](core.md#interaction).

## Controls

| Input | Action |
|---|---|
| Mouse move | Hover elements; cursor uses `theme.foreground` or the game cursor when `theme.useGameDefaultCursor` is true |
| Left click | Press the element under the cursor; starts a drag when the element has `on_drag` |
| Wheel | Scroll the hovered `.scroll_y()` container |
| Arrow keys, D-pad, left stick | Move focus |
| Enter, Cross | Activate the focused control, or start editing an `input`/`textarea` |
| Left / Right | Adjust the focused control when it has `on_adjust` (sliders) |
| L1 / R1 (LB / RB on Xbox) | Move focus to the previous/next focusable element |
| Esc, Circle | Close overlays or cancel editing |
| Tab | Leave editing |
| Backspace, Delete | Delete text while editing |
| Left / Right | Move the caret while editing |
| Shift+Enter | Newline in a multi-line `textarea`; Enter commits |
| Typing | Routed into the focused `input`/`textarea` |

Typing accepts characters in the ASCII 32–126 range through the window `WM_CHAR` message.
Focus order, modal focus traps and scroll-into-view behaviour are described in
[core.md](core.md#runtime). Pointer position is available as `core::MouseX()` and
`core::MouseY()`.

## Trainer menu navigation

`kit::Menu` and `kit::MenuItem` use the same unified navigation state, so arrow keys and a
gamepad move focus identically:

- `Enter` and Cross / A trigger row actions, flip toggles and open submenus.
- Left / Right on a focused list, slider or toggle calls `on_adjust` from the runtime, so
  values change with the arrows, D-pad or left stick.
- `navCancel` (Esc or Circle) is the standard Back button. Overlays and editors consume it
  first; a trainer can also check `platform::Input::keyBackspace` for a keyboard-friendly
  Back alternative, as the cheat menu example does.
- Focus is restored by key: when a submenu rebuild replaces the focused row, the runtime
  moves focus to the first focusable element of the new page.

To open a trainer from the gamepad, edge-detect `platform::Input::padState.Select` in
`drawFontsEvent` next to `BeginFrame`. `padState` is refreshed from `CPad` by
`platform::Input::Update` on every frame, even while the UI is closed, so the cached state
from the previous frame is enough for edge detection:

```cpp
const bool padSelect = sa_ui::platform::Input::padState.Select != 0;
if (padSelect && !padSelectDown) menuOpen = !menuOpen;
padSelectDown = padSelect;
```

Keep a keyboard binding next to it (for example `KeyPressed(VK_F1)` edge-detected in
`gameProcessEvent`) so every action stays reachable without a controller.

## Gamepad and XInput

Gamepad polling reads `CPad` and falls back to a direct XInput query when `CPad` reports no
input, so a modern controller works in Mouse+Keys mode without extra configuration. Direct
XInput support is linked through `xinput9_1_0.lib` in `platform/Input.h`.

## GInput integration

[Silent's GInputSA](https://gtaforums.com/topic/787748-ginput/) is optional. Vanilla builds
work without it.

### Enable at compile time

`platform/Gamepad.h` includes `<GInputAPI.h>` only when `__has_include` finds it. To enable
it, add the `ginputAPI` folder to your include directories.

In the demo project `sa_ui.vcxproj`, the `GInputRoot` property controls this path (default
`C:\Users\me\dev\sa_project\ginputAPI`). Override it with `/p:GInputRoot=...` or the
`SA_GINPUT_ROOT` environment variable. Without the header, prompt chips use vanilla labels.

### Runtime detection

GInput loads lazily once `GInputSA.asi` is present in the process, never in DllMain or static
initialization. Loading requires `GetVersion() >= GINPUT_MODVERSION`. A settings-reload
callback keeps the cached values current. `GInput_Release()` runs from `sa_ui::Shutdown()`.

Input polling stays on `CPad` plus the XInput fallback (GInput feeds `CPad`). GInput supplies
metadata only:

- `Gamepad::IsAvailable()`, `IsConnected()`, `HasPadInHands()`
- `Gamepad::UsePlayStationGlyphs()`, `Device()` (`None`, `Xbox`, `PlayStation`)
- `Gamepad::LeftStickDeadzone()`, `RightStickDeadzone()`, `InvertLook()`
- `Gamepad::ActionLabel(PadAction)` for prompt text

### Prompt chips

`kit::PadPrompt(PadAction)` and `kit::PadHint(PadAction, text)` render control chips whose
labels follow the active device:

| `PadAction` | Vanilla | Xbox | PlayStation |
|---|---|---|---|
| `Confirm` | `Enter` | `A` | `Cross` |
| `Cancel` | `Esc` | `B` | `Circle` |
| `TabPrev` | `L1` | `LB` | `L1` |
| `TabNext` | `R1` | `RB` | `R1` |
| `Up`, `Down`, `Left`, `Right`, `AdjustLeft`, `AdjustRight` | `Up`, `Down`, `Left`, `Right` | same | same |

When the player uses keyboard and mouse, or GInput is absent, labels stay vanilla.

```cpp
using sa_ui::platform::PadAction;

row.child(kit::PadPrompt(PadAction::Confirm).build());
row.child(kit::PadHint(PadAction::Cancel, "Cancel").build());
```

```cpp
using sa_ui::platform::Gamepad;

bool ginput = Gamepad::IsAvailable();
bool padActive = Gamepad::HasPadInHands();
```
