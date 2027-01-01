# Cheat Menu example

![Cheat menu in GTA San Andreas](screenshots/vehicle.jpg)

A Menyoo-style trainer built on `sa_ui`. The menu opens with `F1` or the gamepad Back/Select
button, and every cheat calls the real `plugin-sdk-sa` game APIs.

## Controls

| Action | Keyboard | Gamepad (GInput or XInput) |
|---|---|---|
| Open / close the menu | `F1` | Back / Select |
| Move focus | Arrow keys | D-pad or left stick |
| Press a row, toggle or submenu | `Enter` | Cross / A |
| Cycle a list or toggle | Left / Right, or `Enter` | Left / Right, or Cross / A |
| Adjust a slider | Left / Right | Left / Right |
| Go back | `Esc` or `Backspace` | Circle / B |

`Esc`, `Backspace` or Circle/B closes a submenu and returns to the previous page; on the
root page it closes the menu.

## Pages

| Page | Rows |
|---|---|
| Player | God Mode, Never Wanted, Refill Health & Armor, Give $100,000 |
| Vehicle | Vehicle Model list, Spawn Vehicle, Repair Vehicle, Vehicle God Mode |
| Weapons | Give All Weapons, Give Minigun, Infinite Ammo, Remove All Weapons |
| Teleport | Grove Street, Los Santos Airport, San Fierro, Las Venturas, Angel Pine |
| World | Time of Day slider, Freeze Time, Weather list |

![Root menu](screenshots/root.jpg)

| Player | Weapons |
|---|---|
| ![Player page with toggles](screenshots/player.jpg) | ![Weapons page with toast](screenshots/weapons.jpg) |
| **Teleport** | **World** |
| ![Teleport spots](screenshots/teleport.jpg) | ![World time and weather](screenshots/world.jpg) |

## Build

`cheat-menu.vcxproj` uses the same `SdkRoot` and `GInputRoot` properties as `sa_ui.vcxproj`.
Override them with `/p:SdkRoot=...`, `/p:GInputRoot=...` or the `SA_SDK_ROOT` and
`SA_GINPUT_ROOT` environment variables.

```powershell
& "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe" cheat-menu.vcxproj /p:Configuration=Release /p:Platform=Win32
```

Copy `bin\Release\cheat-menu.asi` and `bin\Release\fonts` into your GTA San Andreas folder,
next to `gta_sa.exe`.

## How it works

- `src/CheatMenu.h` builds one `kit::Menu` per page from `MenuItem` rows: toggles, lists,
  a slider, submenus and actions. The root page opens submenus by pushing onto a page stack.
- `src/Cheats.h` holds the cheat implementations: player health, armor and wanted level,
  weapon give/remove, vehicle spawn and repair, teleport targets, clock and weather.
- `src/Main.cpp` wires the plugin lifecycle. Cheats that run every tick (god mode, infinite
  ammo, frozen time) and the deferred vehicle spawn run on `gameProcessEvent`; the menu is
  drawn on `drawFontsEvent`.

The example uses `sa_ui::Theme::GtaV()` for the translucent black panels, square corners and
white selected row.
