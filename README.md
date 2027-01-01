![sa_ui — HTML-like native UI for GTA San Andreas mods](docs/images/banner.png)

# sa_ui

Header-only, in-game UI library for **Grand Theft Auto: San Andreas 1.0 US**. It lets ASI
plugins draw HTML-like layouts and themeable components inside GTA's own RenderWare 2D and
Direct3D 9 draw pipeline.

![Demo dashboard with kit components](docs/images/controls.png)

## Requirements

- GTA San Andreas 1.0 US and [plugin-sdk-sa](https://github.com/Dryxio/plugin-sdk-sa).
- Visual Studio 2022 or 2026, Win32 (x86) toolset, C++20 (`/std:c++latest`).
- Link `Plugin.lib`, `d3dx9.lib`, `gdi32.lib` and `user32.lib`.
- `wininet.lib` (Google Fonts) and `xinput9_1_0.lib` (XInput fallback) are linked through
  header pragmas.

## Install

Add `include` to your project's include directories:

```xml
<AdditionalIncludeDirectories>$(YourSaUiPath)\include;$(AdditionalIncludeDirectories)</AdditionalIncludeDirectories>
```

```cpp
#include <plugin.h>
#include <sa_ui/sa_ui.h>
```

## Quick start

```cpp
#include <plugin.h>
#include <game_sa/CPlayerPed.h>
#include <sa_ui/sa_ui.h>

using namespace plugin;
namespace core = sa_ui::core;
namespace kit = sa_ui::kit;

class MyModPlugin {
    bool showPanel = false, f4Down = false, godMode = false;

public:
    MyModPlugin() {
        Events::initRwEvent += [] { sa_ui::Init(sa_ui::Theme::ZincDark()); };
        Events::gameProcessEvent += [this] {
            const bool down = KeyPressed(VK_F4);
            if (down && !f4Down) showPanel = !showPanel;
            f4Down = down;
        };
        Events::drawFontsEvent += [this] {
            sa_ui::BeginFrame(showPanel);
            if (showPanel) {
                core::div().size_full().p(60.0f).flex_row().items_start()
                    .child(kit::Card().key("mod:panel").w(360.0f)
                        .header("MY MOD", "Quick start")
                        .content(kit::Checkbox(&godMode, "God Mode").build())
                        .content(kit::Button("Heal").on_press([] {
                            if (CPlayerPed* p = FindPlayerPed(0)) p->m_fHealth = 1000.0f;
                        }).build())
                        .build())
                    .render();
            }
            sa_ui::EndFrame(showPanel);
        };
        Events::shutdownRwEvent += [] { sa_ui::Shutdown(); };
    }
} myModPlugin;
```

## Demo

`src/Main.cpp` builds a demo `.asi`. Press `F4` for the dashboard (Core, Controls, Forms,
Overlays, Tokens, Icons tabs) and `F5` for the trainer menu.

```powershell
& "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe" sa_ui.vcxproj /p:Configuration=Release /p:Platform=Win32
```

Copy `bin\Release\sa_ui.asi` and the `bin\Release\fonts` folder into your GTA San Andreas
directory, next to `gta_sa.exe`.

## Examples

- [Cheat Menu](examples/cheat-menu/README.md): a Menyoo-style trainer built on the `GtaV`
  theme, with toggle, list, slider and submenu rows, a description footer with control
  hints, keyboard and gamepad controls, and working player, vehicle, weapon, teleport and
  world cheats.

![Cheat menu example](examples/cheat-menu/screenshots/vehicle.jpg)

## Documentation

| Doc | Covers |
|---|---|
| [docs/core.md](docs/core.md) | Lifecycle, element builder, layout, overlays, runtime and headless helpers |
| [docs/components.md](docs/components.md) | Kit components, icons and prompts, with demo screenshots |
| [docs/fonts.md](docs/fonts.md) | Default font stack, Google Fonts, weight and italic, native CFont text, images |
| [docs/theming.md](docs/theming.md) | Tokens, presets, overrides and `ThemeScope` |
| [docs/input.md](docs/input.md) | Mouse, keyboard and gamepad bindings, GInput integration |
| [docs/licenses.md](docs/licenses.md) | Third-party font and icon licenses |
| [Cheat Menu example](examples/cheat-menu/README.md) | Full trainer: `Menu` rows, `GtaV` theme, gamepad and cheats |

## License and credits

- **Source Sans Pro** (default text font): SIL OFL 1.1, by Paul D. Hunt for Adobe.
  Downloaded at runtime from Google Fonts.
- **Lucide** icon font: ISC. **Tabler Icons** optional icon font: MIT.

License files and notes: [docs/licenses.md](docs/licenses.md).

- SDK: [Dryxio/plugin-sdk-sa](https://github.com/Dryxio/plugin-sdk-sa) and the Plugin-SDK community.
- Design references: [GPUI](https://github.com/zed-industries/gpui), [Rune](https://github.com/anomalyco/rune), [shadcn/ui](https://ui.shadcn.com/docs/components), Tailwind CSS.
