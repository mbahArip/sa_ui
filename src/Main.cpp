#include <plugin.h>
#include <game_sa/CStreaming.h>
#include <game_sa/CWorld.h>
#include <game_sa/CAutomobile.h>
#include <game_sa/CPlayerPed.h>
#include <game_sa/CPad.h>
#include "sa_ui/sa_ui.h"

using namespace plugin;

namespace core = sa_ui::core;
namespace kit = sa_ui::kit;
namespace token = sa_ui::token;

enum eDemoHookIds {
    HOOK_GAME_PROCESS = 0x5A020001,
    HOOK_DRAW_FONTS = 0x5A020002,
    HOOK_RW_INIT = 0x5A020003,
    HOOK_RW_SHUTDOWN = 0x5A020004,
};

static bool CheckGameVersion() {
    injector::game_version_manager gvm;
    gvm.PluginName = "sa_ui demo";
    if (!gvm.Detect()) { gvm.RaiseCouldNotDetect(); return false; }
    if (gvm.IsSA() && gvm.IsUS() && gvm.GetMajorVersion() == 1 && gvm.GetMinorVersion() == 0) return true;
    gvm.RaiseIncompatibleVersion();
    return false;
}

class SaUiDemoPlugin {
    bool m_showDashboard = false;
    bool m_showTrainer = false;
    int m_tab = 0;
    bool m_uiReady = false;

    bool m_f4WasDown = false;
    bool m_f5WasDown = false;

    sa_ui::Theme m_baseTheme = sa_ui::Theme::ZincDark();
    float m_radiusOverride = 8.0f;
    bool m_emeraldPrimary = false;
    bool m_tablerIcons = false;

    bool m_godMode = false;
    bool m_infiniteAmmo = true;
    int m_vehicle = 0;
    float m_speed = 1.0f;
    float m_radarOpacity = 0.85f;
    int m_weather = 0;
    int m_driveStyle = 0;
    bool m_toggleOn = true;
    int m_toggleGroup = 0;
    char m_playerName[64] = "Carl Johnson";
    char m_notes[256] = "Welcome to San Andreas UI!";
    char m_search[64] = "";
    char m_otp[8] = "12";
    char m_comboboxSearch[64] = "";
    int m_comboboxIndex = 0;
    bool m_collapsibleOpen = true;
    int m_accordionOpen = 0;

    bool m_dialogOpen = false;
    bool m_sheetOpen = false;
    bool m_popoverOpen = false;
    bool m_dropdownOpen = false;
    bool m_alertOpen = false;
    bool m_dialogBlur = false;

    int m_page = 0;
    int m_year = 2026;
    int m_month = 12;
    int m_day = 28;
    float m_split = 180.0f;

public:
    SaUiDemoPlugin() {
        if (!CheckGameVersion()) return;

        Events::initRwEvent.AddAfterAtId(HOOK_RW_INIT, [this] {
            sa_ui::Init(m_baseTheme);
            // Generic Google Fonts family: github.com/google/fonts ofl/lato,
            // requesting only Regular, Bold and Italic faces.
            sa_ui::platform::FontManager::LoadGoogleFamily("lato", "demo:lato",
                {{400, false}, {700, false}, {400, true}}, 16);
            m_uiReady = true;
        });

        Events::gameProcessEvent.AddAfterAtId(HOOK_GAME_PROCESS, [this] {
            // Edge-detect the toggle keys; KeyPressed() is level-triggered, so a
            // single held tap would otherwise flip the UI once per frame.
            const bool f4Down = KeyPressed(VK_F4);
            if (f4Down && !m_f4WasDown) m_showDashboard = !m_showDashboard;
            m_f4WasDown = f4Down;
            const bool f5Down = KeyPressed(VK_F5);
            if (f5Down && !m_f5WasDown) m_showTrainer = !m_showTrainer;
            m_f5WasDown = f5Down;
        });

        Events::drawFontsEvent.AddAfterAtId(HOOK_DRAW_FONTS, [this] {
            // Live token overrides: every change applies to core and kit together.
            sa_ui::Theme effective = m_baseTheme;
            effective.radius = m_radiusOverride;
            if (m_emeraldPrimary) {
                effective.primary = CRGBA{16, 185, 129, 255};
                effective.primaryForeground = CRGBA{0, 0, 0, 255};
                effective.ring = CRGBA{52, 211, 153, 255};
            }
            sa_ui::SetTheme(effective);

            const bool uiOpen = m_showDashboard || m_showTrainer;
            if (!m_uiReady) {
                // First open after a hot reload (initRwEvent already passed).
                sa_ui::Init(m_baseTheme);
                sa_ui::platform::FontManager::LoadGoogleFamily("lato", "demo:lato",
                    {{400, false}, {700, false}, {400, true}}, 16);
                m_uiReady = true;
            }
            sa_ui::BeginFrame(uiOpen);

            if (m_showDashboard) {
                BuildDashboard().render();
            }
            if (m_showTrainer) {
                BuildTrainer().render();
            }

            sa_ui::EndFrame(uiOpen);
        });

        Events::shutdownRwEvent.AddAfterAtId(HOOK_RW_SHUTDOWN, [] {
            sa_ui::Shutdown();
        });
    }

private:
    core::Element BuildDashboard() {
        std::vector<core::Element> body;

        body.push_back(kit::Tabs(&m_tab, {"Core", "Controls", "Forms", "Overlays", "Tokens", "Icons"}).key("demo:tabs").build());

        if (m_tab == 0) {
            // Unstyled core primitives: only what is explicitly styled is painted.
            body.push_back(core::text("Core primitives (HTML-like, unstyled by default)").text_size(token::text::sm()).color(token::muted_foreground()));
            core::Element bare = core::div().flex_col().gap(token::space::_2()).w_full()
                .p(token::space::_3()).border(1, token::border()).rounded(token::radius::md());
            bare.child(core::text("div() + text(): no background, border or radius unless set.").wrap().color(token::foreground()));
            bare.child(core::span().gap(token::space::_2()).items_center()
                .child(core::div().px(token::space::_2()).py(token::space::_1()).bg(token::primary()).rounded(token::radius::sm())
                    .child(core::text("div").text_size(token::text::xs()).color(token::primary_foreground())))
                .child(core::span("span: inline row by default").text_size(token::text::xs()).color(token::muted_foreground())));
            body.push_back(std::move(bare));

            body.push_back(core::div().flex_row().flex_wrap().items_center().gap(token::space::_3()).w_full()
                .child(core::text("Regular 400").text_size(16).color(token::foreground()))
                .child(core::text("SemiBold 600").text_size(16).weight(600).color(token::foreground()))
                .child(core::text("Bold 700").text_size(16).bold().color(token::foreground()))
                .child(core::text("Weight 800").text_size(16).weight(800).color(token::foreground()))
                .child(core::text("Italic 400").text_size(16).italic().color(token::foreground()))
                .child(core::text("SemiBold Italic").text_size(16).weight(600).italic().color(token::foreground()))
                .child(core::text("Bold Italic").text_size(16).weight(700).italic().color(token::foreground())));

            body.push_back(core::div().flex_row().flex_wrap().items_center().gap(token::space::_3()).w_full()
                .child(core::text("Lato 400 (Google Fonts ofl/lato)").font("demo:lato").text_size(16).color(token::foreground()))
                .child(core::text("Lato 700").font("demo:lato").weight(700).text_size(16).color(token::foreground()))
                .child(core::text("Lato Italic").font("demo:lato").italic().text_size(16).color(token::foreground())));

            body.push_back(kit::Field().label("Core input() — caret, typing, gamepad Enter to edit").description("Focusable, editable, no chrome beyond what the style sets.")
                .child(core::input(m_playerName, sizeof(m_playerName)).key("core:input").placeholder("Name...")
                    .h(34.0f).px(token::space::_2()).bg(token::card()).border(1, token::input()).rounded(token::radius::md()).focus_ring(token::ring(), 2.0f))
                .build());
            body.push_back(kit::Field().label("Core textarea()").child(core::textarea(m_notes, sizeof(m_notes)).key("core:textarea")
                .h(72.0f).px(token::space::_2()).py(token::space::_1()).bg(token::card()).border(1, token::input()).rounded(token::radius::md()).focus_ring(token::ring(), 2.0f)).build());
        } else if (m_tab == 1) {
            body.push_back(core::div().flex_row().items_center().gap(token::space::_2())
                .child(kit::Button("Heal Player").variant(kit::ButtonVariant::Default).prefix(kit::Icon(sa_ui::platform::Icon::Heart).size(14.0f).build()).on_press([]() {
                    CPlayerPed* player = FindPlayerPed(0);
                    if (player) player->m_fHealth = 1000.0f;
                }).build())
                .child(kit::Button("Repair").variant(kit::ButtonVariant::Secondary).on_press([]() {
                    if (CVehicle* veh = FindPlayerVehicle(0, false)) veh->m_fHealth = 1000.0f;
                }).build())
                .child(kit::Button("Delete").variant(kit::ButtonVariant::Destructive).prefix(kit::Icon(sa_ui::platform::Icon::Trash).size(14.0f).build()).build())
                .child(kit::Button("Outline").variant(kit::ButtonVariant::Outline).build())
                .child(kit::Button("Ghost").variant(kit::ButtonVariant::Ghost).build()));

            body.push_back(core::div().flex_row().items_center().gap(token::space::_2())
                .child(kit::Button("XS").size(kit::ButtonSize::Xs).build())
                .child(kit::Button("SM").size(kit::ButtonSize::Sm).build())
                .child(kit::Button("Default").size(kit::ButtonSize::Default).build())
                .child(kit::Button("LG").size(kit::ButtonSize::Lg).build())
                .child(kit::Button("").size(kit::ButtonSize::Icon).prefix(kit::Spinner(14.0f)).build())
                .child(kit::Button("").size(kit::ButtonSize::Icon).variant(kit::ButtonVariant::Outline)
                    .prefix(kit::Icon(sa_ui::platform::Icon::Settings).size(16.0f).build()).build())
                .child(kit::Button("Saving").loading(true).build()));

            body.push_back(core::div().flex_row().items_center().gap(token::space::_2())
                .child(kit::Badge("Default").build())
                .child(kit::Badge("Secondary").variant(kit::BadgeVariant::Secondary).build())
                .child(kit::Badge("Destructive").variant(kit::BadgeVariant::Destructive).build())
                .child(kit::Badge("Outline").variant(kit::BadgeVariant::Outline).build())
                .child(kit::Spinner(18.0f))
                .child(kit::Avatar("CJ").size(32.0f).build())
                .child(kit::Kbd("F4")));

            body.push_back(kit::Checkbox(&m_godMode, "God Mode").build());
            body.push_back(kit::Switch(&m_infiniteAmmo, "Infinite Ammo").build());

            body.push_back(kit::Field().label("Move Speed").description("Slider drag + Left/Right keyboard/gamepad adjust.")
                .child(kit::Slider(&m_speed).range(0.5f, 3.0f).step(0.1f).key("demo:speed").build()).build());
            body.push_back(kit::Field().label("Radar Opacity")
                .child(kit::Slider(&m_radarOpacity).percent().key("demo:opacity").build()).build());
            body.push_back(kit::Progress((m_speed - 0.5f) / 2.5f).width(420.0f).show_label().build());

            auto tip = kit::Button("Hover for Tooltip").variant(kit::ButtonVariant::Outline).key("demo:tip-btn").build();
            body.push_back(core::div().flex_row().gap(token::space::_2()).items_center()
                .child(tip).child(kit::Tooltip("demo:tip-btn", "Tooltip anchored to the hovered/focused key").build()));

            // Optional GInput prompts: live-switch between vanilla / Xbox / PlayStation labels.
            const char* padStatus = "GInput not detected — showing vanilla control prompts";
            if (sa_ui::platform::Gamepad::IsAvailable()) {
                if (sa_ui::platform::Gamepad::HasPadInHands()) padStatus = "GInput detected — pad in hands: prompts follow GInput glyph mode";
                else if (sa_ui::platform::Gamepad::IsConnected()) padStatus = "GInput detected — keyboard/mouse active: showing vanilla prompts";
                else padStatus = "GInput detected — no pad connected: showing vanilla prompts";
            }
            body.push_back(core::div().flex_col().gap(token::space::_2())
                .child(core::text(padStatus).text_size(token::text::xs()).color(token::muted_foreground()).wrap())
                .child(core::div().flex_row().items_center().gap(token::space::_3())
                    .child(kit::PadHint(kit::PadAction::Confirm, "Confirm").build())
                    .child(kit::PadHint(kit::PadAction::Cancel, "Cancel").build())
                    .child(kit::PadHint(kit::PadAction::TabPrev, "Prev tab").build()))
                .child(core::div().flex_row().items_center().gap(token::space::_3())
                    .child(kit::PadHint(kit::PadAction::TabNext, "Next tab").build())
                    .child(kit::PadHint(kit::PadAction::AdjustLeft, "Decrease").build())
                    .child(kit::PadHint(kit::PadAction::AdjustRight, "Increase").build())));
        } else if (m_tab == 2) {
            body.push_back(kit::Field().label("Player Name").description("Reusable Input component")
                .child(kit::Input(m_playerName, sizeof(m_playerName)).placeholder("Enter name...").on_change([this]() {
                    kit::Toast::Show("Input", m_playerName, kit::ToastVariant::Default);
                }).build()).build());
            body.push_back(kit::Field().label("Vehicle")
                .child(kit::Select(&m_vehicle, {"Infernus", "Turismo", "Bullet", "NRG-500", "Hydra"}).placeholder("Choose vehicle...").key("demo:vehicle").build()).build());
            body.push_back(kit::Field().label("Weather")
                .child(kit::RadioGroup(&m_weather, {"Sunny", "Cloudy", "Rainy", "Foggy"}).key("demo:weather").build()).build());
            body.push_back(kit::Field().label("Driving Style")
                .child(kit::RadioGroup(&m_driveStyle, {"Normal", "Aggressive"}).key("demo:driving").build()).build());
            body.push_back(kit::Field().label("Toggle").child(kit::Toggle(&m_toggleOn, "Enabled").build()).build());
            body.push_back(kit::Field().label("Toggle Group").child(kit::ToggleGroup(&m_toggleGroup, {"Low", "Medium", "High"}).build()).build());
            body.push_back(kit::Field().label("Notes").child(kit::Textarea(m_notes, sizeof(m_notes)).placeholder("Write here...").build()).build());
            body.push_back(kit::Field().label("One-time code").child(kit::InputOTP(m_otp, sizeof(m_otp)).slots(6).build()).build());
            body.push_back(kit::Field().label("Searchable Combobox")
                .child(kit::Combobox(m_comboboxSearch, sizeof(m_comboboxSearch), &m_comboboxIndex, {"Infernus", "Turismo", "Bullet", "NRG-500", "Hydra"}).key("demo:combo").build()).build());
        } else if (m_tab == 3) {
            body.push_back(core::div().flex_row().items_center().gap(token::space::_2())
                .child(kit::Button("Open Dialog").variant(kit::ButtonVariant::Outline).key("demo:dialog-btn").on_press([this]() { m_dialogOpen = true; }).build())
                .child(kit::Button("Open Sheet").variant(kit::ButtonVariant::Outline).on_press([this]() { m_sheetOpen = true; }).build())
                .child(kit::Button("Open Alert").variant(kit::ButtonVariant::Destructive).on_press([this]() { m_alertOpen = true; }).build())
                .child(kit::Button("Toggle Popover").variant(kit::ButtonVariant::Secondary).key("demo:pop-btn").on_press([this]() { m_popoverOpen = !m_popoverOpen; }).build())
                .child(kit::Button("Toggle Menu").variant(kit::ButtonVariant::Secondary).key("demo:dd-btn").on_press([this]() { m_dropdownOpen = !m_dropdownOpen; }).build()));

            body.push_back(kit::Popover(&m_popoverOpen).key("demo:pop-btn").width(260.0f)
                .child(core::text("Popover content anchored to its trigger.").text_size(token::text::sm()).wrap()).build());
            body.push_back(kit::DropdownMenu(&m_dropdownOpen).key("demo:dd-btn")
                .action("Duplicate", "Ctrl+D", [this]() { kit::Toast::Show("Menu", "Duplicate selected"); })
                .action("Rename", "F2", [this]() { kit::Toast::Show("Menu", "Rename selected"); })
                .action("Delete", "Del", [this]() { kit::Toast::Show("Menu", "Deleted", kit::ToastVariant::Destructive); })
                .build());

            body.push_back(kit::Collapsible("Advanced Options").open(&m_collapsibleOpen)
                .child(kit::Muted("Disclosure built from core Pressable/RovingFocus.")).build());
            body.push_back(kit::Accordion("demo:accordion").open(&m_accordionOpen)
                .item("What is this?", kit::Muted("A rewrite of sa_ui around an HTML-like core."))
                .item("Tokens", kit::Muted("Every token is overridable through sa_ui::Theme."))
                .build());
            body.push_back(kit::Alert().variant(kit::AlertVariant::Warning).title("Heads up")
                .description("Overlays support ESC / Circle and click-outside dismissal.").build());
            body.push_back(kit::Checkbox(&m_dialogBlur, "Blur dialog backdrop").build());

            body.push_back(kit::Dialog(&m_dialogOpen, "Confirm Action").description("Apply the selected changes?")
                .backdropBlur(m_dialogBlur ? 1.5f : 0.0f)
                .content(kit::Muted("Dialogs are modal overlays with focus handling."))
                .footer(kit::Button("Cancel").variant(kit::ButtonVariant::Outline).on_press([this]() { m_dialogOpen = false; }).build())
                .footer(kit::Button("Confirm").variant(kit::ButtonVariant::Default).on_press([this]() {
                    m_dialogOpen = false;
                    kit::Toast::Show("Confirmed", "Action applied", kit::ToastVariant::Success);
                }).build())
                .build());
            body.push_back(kit::Dialog(&m_alertOpen, "Delete Save?").alert(true).width(400.0f)
                .description("This cannot be undone.")
                .footer(kit::Button("Cancel").variant(kit::ButtonVariant::Outline).on_press([this]() { m_alertOpen = false; }).build())
                .footer(kit::Button("Delete").variant(kit::ButtonVariant::Destructive).on_press([this]() { m_alertOpen = false; }).build())
                .build());
            body.push_back(kit::Sheet(&m_sheetOpen, "Settings Sheet").description("Right-docked modal panel")
                .child(kit::Muted("Sheet/Drawer content goes here."))
                .child(kit::Button("Close").variant(kit::ButtonVariant::Outline).on_press([this]() { m_sheetOpen = false; }).build())
                .build());
        } else if (m_tab == 4) {
            body.push_back(core::text("Every token is overridable on sa_ui::Theme and affects core defaults and kit components together.").text_size(token::text::sm()).color(token::muted_foreground()).wrap());
            body.push_back(kit::Field().label("Radius base token").description("Derives sm/md/lg/xl/2xl/3xl/4xl across all components.")
                .child(kit::Slider(&m_radiusOverride).range(0.0f, 24.0f).step(1.0f).key("demo:radius").build()).build());
            body.push_back(kit::Checkbox(&m_emeraldPrimary, "Override primary / ring tokens (emerald)").build());
            body.push_back(kit::Muted("Theme presets:"));
            auto setPreset = [this](const sa_ui::Theme& preset, const char* label) {
                m_baseTheme = preset;
                m_radiusOverride = preset.radius;
                kit::Toast::Show("Theme", label);
            };
            body.push_back(core::div().flex_row().items_center().gap(token::space::_2())
                .child(kit::Button("Zinc Dark").variant(kit::ButtonVariant::Outline).size(kit::ButtonSize::Sm).on_press([setPreset]() { setPreset(sa_ui::Theme::ZincDark(), "Zinc Dark"); }).build())
                .child(kit::Button("Zinc Light").variant(kit::ButtonVariant::Outline).size(kit::ButtonSize::Sm).on_press([setPreset]() { setPreset(sa_ui::Theme::ZincLight(), "Zinc Light"); }).build())
                .child(kit::Button("Slate Dark").variant(kit::ButtonVariant::Outline).size(kit::ButtonSize::Sm).on_press([setPreset]() { setPreset(sa_ui::Theme::SlateDark(), "Slate Dark"); }).build())
                .child(kit::Button("Neutral Dark").variant(kit::ButtonVariant::Outline).size(kit::ButtonSize::Sm).on_press([setPreset]() { setPreset(sa_ui::Theme::NeutralDark(), "Neutral Dark"); }).build())
                .child(kit::Button("Cyberpunk").variant(kit::ButtonVariant::Outline).size(kit::ButtonSize::Sm).on_press([setPreset]() { setPreset(sa_ui::Theme::Cyberpunk(), "Cyberpunk"); }).build()));

            body.push_back(kit::Card().header("Scoped theme preview", "ThemeScope overrides tokens for a subtree").w(360.0f).build());
        } else if (m_tab == 5) {
            const auto set = m_tablerIcons ? sa_ui::platform::IconSet::Tabler : sa_ui::platform::IconSet::Lucide;
            const bool loaded = sa_ui::platform::IconManager::IsSetLoaded(set);
            const int total = static_cast<int>(sa_ui::platform::Icon::Count);

            body.push_back(core::text("Lucide icons (default). Drop fonts/lucide.ttf next to the .asi; Tabler is optional.")
                .text_size(token::text::sm()).color(token::muted_foreground()).wrap());
            body.push_back(core::div().flex_row().items_center().gap(token::space::_3())
                .child(kit::Checkbox(&m_tablerIcons, "Use Tabler set (optional)").build())
                .child(core::text(loaded ? (m_tablerIcons ? "Tabler font loaded" : "Lucide font loaded") : "icon font missing — glyphs render blank")
                    .text_size(token::text::xs()).color(loaded ? token::muted_foreground() : token::destructive())));

            // Flex-wrap gallery: cells wrap automatically at the card width.
            core::Element gallery = core::div().key("demo:icon-gallery")
                .flex_row().flex_wrap().items_start().gap(token::space::_1()).w_full();
            for (int i = 0; i < total; ++i) {
                const auto icon = static_cast<sa_ui::platform::Icon>(i);
                gallery.child(core::div().size(38.0f, 38.0f).shrink(0.0f)
                    .flex_row().items_center().justify_center()
                    .rounded(token::radius::md())
                    .bg(token::muted())
                    .child(kit::Icon(icon).set(set).size(18.0f).color(token::muted_foreground()).build()));
            }
            body.push_back(gallery);

            body.push_back(core::div().flex_row().items_center().gap(token::space::_2())
                .child(kit::Button("Save").prefix(kit::Icon(sa_ui::platform::Icon::Save).set(set).size(14.0f).build()).build())
                .child(kit::Button("Search").variant(kit::ButtonVariant::Outline).prefix(kit::Icon(sa_ui::platform::Icon::Search).set(set).size(14.0f).build()).build())
                .child(kit::Button("Delete").variant(kit::ButtonVariant::Destructive).prefix(kit::Icon(sa_ui::platform::Icon::Trash).set(set).size(14.0f).build()).build()));

            // Native GTA CFont text (Pricedown / Menu / Subtitle / Gothic) vs custom ID3DXFont text.
            body.push_back(core::div().flex_col().gap(token::space::_1()).w_full()
                .child(core::text("Native CFont styles vs custom font").text_size(token::text::xs()).color(token::muted_foreground()))
                .child(core::native_text("Pricedown Header", sa_ui::platform::GameFontStyle::Pricedown).text_size(24).color(token::foreground()))
                .child(core::native_text("Menu style text", sa_ui::platform::GameFontStyle::Menu).text_size(16).color(token::foreground()))
                .child(core::native_text("Subtitle style text", sa_ui::platform::GameFontStyle::Subtitle).text_size(16).color(token::muted_foreground()))
                .child(core::native_text("Gothic style text", sa_ui::platform::GameFontStyle::Gothic).text_size(18).color(token::foreground()))
                .child(core::native_text("This native CFont sentence wraps to the card width and is measured for its wrapped line count.", sa_ui::platform::GameFontStyle::Menu).text_size(14).color(token::muted_foreground()).wrap()));
        }

        kit::Card card;
        card.key("demo:dashboard").w(480.0f)
            .header("SAN ANDREAS UI", "HTML-like core + overridable tokens + shadcn kit");
        for (auto& b : body) card.content(std::move(b));
        card.footer(kit::Button("Close").variant(kit::ButtonVariant::Ghost).on_press([this]() { m_showDashboard = false; }).build());

        core::Element root = core::div().size_full().flex_row().items_start().justify_start().p(60.0f);
        root.child(card.build());
        return root;
    }

    core::Element BuildTrainer() {
        kit::Menu menu(380.0f, 8);
        menu.key("demo:trainer").position(core::Placement::TopEnd).title("TRAINER").subtitle("TELEPORT DESTINATIONS")
            .banner(CRGBA{20, 110, 70, 255}).margin(40.0f, 40.0f);

        const char* destinations[] = {
            "Los Santos International Airport",
            "Grove Street Cul-de-Sac",
            "Mount Chiliad Peak Viewpoint",
            "Las Venturas The Strip Casino",
            "San Fierro Pier 69 Esplanade",
            "Bayside Marina Lighthouse",
            "Verdant Meadows Aircraft Graveyard",
            "Chilliad Mountain State Wilderness Park",
            "Santa Maria Beach Boardwalk Pier",
        };
        for (const char* dest : destinations) {
            menu.item(kit::MenuItem(dest).value(">").divider().on_press([dest]() {
                kit::Toast::Show("Teleport", dest, kit::ToastVariant::Default);
            }).build());
        }
        menu.item(kit::MenuItem("Area 69 Restricted Military Research Base").value("LOCKED").disabled().build());
        return menu.build();
    }

public:
    ~SaUiDemoPlugin() {
        Events::gameProcessEvent.RemoveAfterById(HOOK_GAME_PROCESS);
        Events::drawFontsEvent.RemoveAfterById(HOOK_DRAW_FONTS);
        Events::initRwEvent.RemoveAfterById(HOOK_RW_INIT);
        Events::shutdownRwEvent.RemoveAfterById(HOOK_RW_SHUTDOWN);
    }
} saUiDemoPlugin;

extern "C" __declspec(dllexport) void GtaMcpUnload() {
    Events::gameProcessEvent.RemoveAfterById(HOOK_GAME_PROCESS);
    Events::drawFontsEvent.RemoveAfterById(HOOK_DRAW_FONTS);
    Events::initRwEvent.RemoveAfterById(HOOK_RW_INIT);
    Events::shutdownRwEvent.RemoveAfterById(HOOK_RW_SHUTDOWN);
    sa_ui::Shutdown();
}
