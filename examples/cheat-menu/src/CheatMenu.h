#pragma once

#include "sa_ui/sa_ui.h"
#include "Cheats.h"
#include <cstdio>
#include <algorithm>
#include <string>
#include <vector>

class CheatMenu {
public:
    enum class Page { Root, Player, Vehicle, Weapons, Teleport, World };

private:
    std::vector<Page> m_stack{Page::Root};

    bool m_godMode{false};
    bool m_neverWanted{false};
    bool m_vehicleGod{false};
    bool m_infiniteAmmo{false};
    bool m_freezeTime{false};
    float m_timeOfDay{12.0f};
    int m_weather{0};
    int m_vehicleModel{0};
    bool m_spawnRequested{false};
    int m_spawnModel{0};
    std::string m_spawnName;

    static const char* PageTitle(Page page) {
        switch (page) {
        case Page::Player: return "PLAYER";
        case Page::Vehicle: return "VEHICLE";
        case Page::Weapons: return "WEAPONS";
        case Page::Teleport: return "TELEPORT";
        case Page::World: return "WORLD";
        default: return "MAIN MENU";
        }
    }

    void AddPlayerItems(sa_ui::kit::Menu& menu);
    void AddVehicleItems(sa_ui::kit::Menu& menu);
    void AddWeaponsItems(sa_ui::kit::Menu& menu);
    void AddTeleportItems(sa_ui::kit::Menu& menu);
    void AddWorldItems(sa_ui::kit::Menu& menu);

public:
    // Runs on the game process tick: periodic cheats plus deferred actions such as
    // vehicle spawning, which needs the streaming system outside the draw phase.
    void ApplyCheats() {
        cheats::ApplyFrame(m_godMode, m_neverWanted, m_vehicleGod, m_infiniteAmmo,
            m_freezeTime, static_cast<int>(m_timeOfDay));
        if (m_spawnRequested) {
            m_spawnRequested = false;
            const bool spawned = cheats::SpawnVehicle(m_spawnModel);
            sa_ui::kit::Toast::Show("Vehicle", spawned ? m_spawnName.c_str() : "Spawn failed",
                spawned ? sa_ui::kit::ToastVariant::Success : sa_ui::kit::ToastVariant::Destructive);
        }
    }

    // Returns true when the menu stays open, false when Back was pressed at root.
    bool Back() {
        if (m_stack.size() > 1) {
            m_stack.pop_back();
            return true;
        }
        return false;
    }

    sa_ui::core::Element Build();
};

inline sa_ui::core::Element CheatMenu::Build() {
    using sa_ui::core::Element;
    using sa_ui::kit::Menu;
    const Page page = m_stack.back();
    Menu menu(360.0f, 8);
    menu.key("cheat:menu").position(sa_ui::core::Placement::TopStart).margin(80.0f, 100.0f)
        .title("CHEAT MENU").subtitle(PageTitle(page)).banner(CRGBA{0, 0, 0, 255}).footer();
    switch (page) {
    case Page::Player: AddPlayerItems(menu); break;
    case Page::Vehicle: AddVehicleItems(menu); break;
    case Page::Weapons: AddWeaponsItems(menu); break;
    case Page::Teleport: AddTeleportItems(menu); break;
    case Page::World: AddWorldItems(menu); break;
    default:
        menu.item(sa_ui::kit::MenuItem("Player").description("Health, armor, money and wanted level.")
            .submenu([this] { m_stack.push_back(Page::Player); }));
        menu.item(sa_ui::kit::MenuItem("Vehicle").description("Spawn and repair vehicles.")
            .submenu([this] { m_stack.push_back(Page::Vehicle); }));
        menu.item(sa_ui::kit::MenuItem("Weapons").description("Give weapons and ammo cheats.")
            .submenu([this] { m_stack.push_back(Page::Weapons); }));
        menu.item(sa_ui::kit::MenuItem("Teleport").description("Teleport to fixed San Andreas locations.")
            .submenu([this] { m_stack.push_back(Page::Teleport); }));
        menu.item(sa_ui::kit::MenuItem("World").description("Time of day and weather.")
            .submenu([this] { m_stack.push_back(Page::World); }));
        break;
    }
    return menu.build();
}

inline void CheatMenu::AddPlayerItems(sa_ui::kit::Menu& menu) {
    using sa_ui::kit::MenuItem;
    using sa_ui::kit::Toast;
    menu.item(MenuItem("God Mode").description("Keeps your health at maximum.")
        .toggle(&m_godMode));
    menu.item(MenuItem("Never Wanted").description("Clears your wanted level and resets the pursuit.")
        .toggle(&m_neverWanted));
    menu.item(MenuItem("Refill Health & Armor").description("Restores health and armor to full.")
        .on_press([] { cheats::RefillHealthAndArmor(); Toast::Show("Player", "Health and armor restored", sa_ui::kit::ToastVariant::Success); }));
    menu.item(MenuItem("Give $100,000").description("Adds $100,000 to your cash.")
        .on_press([] { cheats::GiveMoney(100000); Toast::Show("Player", "Added $100,000", sa_ui::kit::ToastVariant::Success); }));
}

inline void CheatMenu::AddVehicleItems(sa_ui::kit::Menu& menu) {
    using sa_ui::kit::MenuItem;
    using sa_ui::kit::Toast;
    std::vector<std::string> names;
    for (const auto& model : cheats::VehicleModels()) names.push_back(model.name);
    menu.item(MenuItem("Vehicle Model").description("Model used by Spawn Vehicle.")
        .list(&m_vehicleModel, std::move(names)));
    menu.item(MenuItem("Spawn Vehicle").description("Spawns the selected model in front of you.")
        .on_press([this] {
            const auto& models = cheats::VehicleModels();
            const int index = (std::max)(0, (std::min)(m_vehicleModel, static_cast<int>(models.size()) - 1));
            m_spawnModel = models[static_cast<size_t>(index)].id;
            m_spawnName = models[static_cast<size_t>(index)].name;
            m_spawnRequested = true;
        }));
    menu.item(MenuItem("Repair Vehicle").description("Repairs your current vehicle.")
        .on_press([] { cheats::RepairVehicle(); Toast::Show("Vehicle", "Repaired", sa_ui::kit::ToastVariant::Success); }));
    menu.item(MenuItem("Vehicle God Mode").description("Keeps your current vehicle at full health.")
        .toggle(&m_vehicleGod));
}

inline void CheatMenu::AddWeaponsItems(sa_ui::kit::Menu& menu) {
    using sa_ui::kit::MenuItem;
    using sa_ui::kit::Toast;
    menu.item(MenuItem("Give All Weapons").description("Gives every main weapon with 9999 rounds.")
        .on_press([] { cheats::GiveAllWeapons(); Toast::Show("Weapons", "All weapons given", sa_ui::kit::ToastVariant::Success); }));
    menu.item(MenuItem("Give Minigun").description("Gives the minigun with 9999 rounds.")
        .on_press([] { cheats::GiveMinigun(); Toast::Show("Weapons", "Minigun given", sa_ui::kit::ToastVariant::Success); }));
    menu.item(MenuItem("Infinite Ammo").description("Keeps total ammo topped up for every carried weapon.")
        .toggle(&m_infiniteAmmo));
    menu.item(MenuItem("Remove All Weapons").description("Clears all weapons.")
        .on_press([] { cheats::RemoveWeapons(); Toast::Show("Weapons", "Weapons removed", sa_ui::kit::ToastVariant::Default); }));
}

inline void CheatMenu::AddTeleportItems(sa_ui::kit::Menu& menu) {
    using sa_ui::kit::MenuItem;
    using sa_ui::kit::Toast;
    for (const auto& spot : cheats::TeleportSpots()) {
        const CVector pos = spot.pos;
        const std::string name = spot.name;
        menu.item(MenuItem(spot.name).description(spot.description)
            .on_press([pos, name] {
                cheats::TeleportTo(pos);
                Toast::Show("Teleport", name.c_str(), sa_ui::kit::ToastVariant::Success);
            }));
    }
}

inline void CheatMenu::AddWorldItems(sa_ui::kit::Menu& menu) {
    using sa_ui::kit::MenuItem;
    menu.item(MenuItem("Time of Day").description("Sets the game clock hour.")
        .slider(&m_timeOfDay, 0.0f, 23.0f, 1.0f,
            [this] { cheats::SetHour(static_cast<int>(m_timeOfDay)); },
            [](float v) {
                char buf[16];
                snprintf(buf, sizeof(buf), "%02d:00", static_cast<int>(v));
                return std::string(buf);
            }));
    menu.item(MenuItem("Freeze Time").description("Keeps the clock at the selected hour.")
        .toggle(&m_freezeTime));
    std::vector<std::string> names;
    for (const auto& type : cheats::WeatherTypes()) names.push_back(type.name);
    menu.item(MenuItem("Weather").description("Forces the selected weather type.")
        .list(&m_weather, std::move(names), [this] { cheats::ApplyWeather(m_weather); }));
}
