#include <plugin.h>
#include <game_sa/CPlayerPed.h>
#include <sa_ui/sa_ui.h>
#include "CheatMenu.h"

using namespace plugin;

enum eCheatMenuHooks {
    HOOK_GAME_PROCESS = 0x5A030001,
    HOOK_DRAW_FONTS = 0x5A030002,
    HOOK_RW_INIT = 0x5A030003,
    HOOK_RW_SHUTDOWN = 0x5A030004,
};

static bool CheckGameVersion() {
    injector::game_version_manager gvm;
    gvm.PluginName = "sa_ui cheat menu";
    if (!gvm.Detect()) { gvm.RaiseCouldNotDetect(); return false; }
    if (gvm.IsSA() && gvm.IsUS() && gvm.GetMajorVersion() == 1 && gvm.GetMinorVersion() == 0) return true;
    gvm.RaiseIncompatibleVersion();
    return false;
}

class CheatMenuPlugin {
    bool m_open = false;
    bool m_f1Down = false;
    bool m_padSelectDown = false;
    bool m_ready = false;
    CheatMenu m_menu;

public:
    CheatMenuPlugin() {
        if (!CheckGameVersion()) return;

        Events::initRwEvent.AddAfterAtId(HOOK_RW_INIT, [this] {
            sa_ui::Init(sa_ui::Theme::GtaV());
            m_ready = true;
        });

        Events::gameProcessEvent.AddAfterAtId(HOOK_GAME_PROCESS, [this] {
            const bool down = KeyPressed(VK_F1);
            if (down && !m_f1Down) m_open = !m_open;
            m_f1Down = down;
            m_menu.ApplyCheats();
        });

        Events::drawFontsEvent.AddAfterAtId(HOOK_DRAW_FONTS, [this] {
            const bool padSelect = sa_ui::platform::Input::padState.Select != 0;
            if (padSelect && !m_padSelectDown) m_open = !m_open;
            m_padSelectDown = padSelect;

            if (!m_ready) {
                sa_ui::Init(sa_ui::Theme::GtaV());
                m_ready = true;
            }

            sa_ui::BeginFrame(m_open);
            if (m_open) {
                if (sa_ui::platform::Input::navCancel || sa_ui::platform::Input::keyBackspace) {
                    if (!m_menu.Back()) m_open = false;
                }
                if (m_open) m_menu.Build().render();
            }
            sa_ui::EndFrame(m_open);
        });

        Events::shutdownRwEvent.AddAfterAtId(HOOK_RW_SHUTDOWN, [] {
            sa_ui::Shutdown();
        });
    }

    ~CheatMenuPlugin() {
        Events::gameProcessEvent.RemoveAfterById(HOOK_GAME_PROCESS);
        Events::drawFontsEvent.RemoveAfterById(HOOK_DRAW_FONTS);
        Events::initRwEvent.RemoveAfterById(HOOK_RW_INIT);
        Events::shutdownRwEvent.RemoveAfterById(HOOK_RW_SHUTDOWN);
    }
} g_cheatMenuPlugin;

extern "C" __declspec(dllexport) void GtaMcpUnload() {
    Events::gameProcessEvent.RemoveAfterById(HOOK_GAME_PROCESS);
    Events::drawFontsEvent.RemoveAfterById(HOOK_DRAW_FONTS);
    Events::initRwEvent.RemoveAfterById(HOOK_RW_INIT);
    Events::shutdownRwEvent.RemoveAfterById(HOOK_RW_SHUTDOWN);
    sa_ui::Shutdown();
}
