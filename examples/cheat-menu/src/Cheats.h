#pragma once

#include <plugin.h>
#include <game_sa/CAutomobile.h>
#include <game_sa/CClock.h>
#include <game_sa/CPlayerPed.h>
#include <game_sa/CTheScripts.h>
#include <game_sa/CStreaming.h>
#include <game_sa/CVehicle.h>
#include <game_sa/CWanted.h>
#include <game_sa/CWeather.h>
#include <game_sa/CWorld.h>
#include <string>
#include <vector>

namespace cheats {

struct TeleportSpot {
    const char* name;
    const char* description;
    CVector pos;
};

inline const std::vector<TeleportSpot>& TeleportSpots() {
    static const std::vector<TeleportSpot> spots = {
        {"Grove Street", "CJ's house on Grove Street, Los Santos.", CVector{2494.6f, -1687.0f, 13.5f}},
        {"Los Santos Airport", "Forecourt of Los Santos International.", CVector{1685.0f, -2335.0f, 13.5f}},
        {"San Fierro", "Downtown San Fierro.", CVector{-1980.0f, 300.0f, 35.0f}},
        {"Las Venturas", "The Strip in Las Venturas.", CVector{2140.0f, 1400.0f, 10.8f}},
        {"Angel Pine", "Small town in Whetstone, near Mount Chiliad.", CVector{-2199.0f, -2308.0f, 30.6f}},
    };
    return spots;
}

struct VehicleModel {
    const char* name;
    int id;
};

inline const std::vector<VehicleModel>& VehicleModels() {
    static const std::vector<VehicleModel> models = {
        {"Infernus", 411},
        {"Turismo", 451},
        {"Banshee", 429},
        {"Cheetah", 415},
        {"Sultan", 560},
        {"Comet", 480},
    };
    return models;
}

struct WeatherType {
    const char* name;
    short id;
};

inline const std::vector<WeatherType>& WeatherTypes() {
    static const std::vector<WeatherType> types = {
        {"Extra Sunny", WEATHER_EXTRASUNNY_LA},
        {"Sunny", WEATHER_SUNNY_LA},
        {"Cloudy", WEATHER_CLOUDY_LA},
        {"Rainy", WEATHER_RAINY_SF},
        {"Foggy", WEATHER_FOGGY_SF},
        {"Sandstorm", WEATHER_SANDSTORM_DESERT},
    };
    return types;
}

inline void RefillHealthAndArmor() {
    if (CPlayerPed* p = FindPlayerPed(0)) {
        p->m_fHealth = p->m_fMaxHealth;
        p->m_fArmour = 100.0f;
    }
}

inline void GiveMoney(int amount) {
    CWorld::Players[0].m_nMoney += amount;
}

inline void GiveAllWeapons() {
    if (CPlayerPed* p = FindPlayerPed(0)) {
        const eWeaponType weapons[] = {
            WEAPONTYPE_PISTOL, WEAPONTYPE_SHOTGUN, WEAPONTYPE_MP5, WEAPONTYPE_AK47,
            WEAPONTYPE_M4, WEAPONTYPE_SNIPERRIFLE, WEAPONTYPE_RLAUNCHER,
        };
        for (eWeaponType w : weapons) p->GiveWeapon(w, 9999, true);
    }
}

inline void GiveMinigun() {
    if (CPlayerPed* p = FindPlayerPed(0)) p->GiveWeapon(WEAPONTYPE_MINIGUN, 9999, true);
}

inline void RemoveWeapons() {
    if (CPlayerPed* p = FindPlayerPed(0)) p->ClearWeapons();
}

inline void RepairVehicle() {
    if (CVehicle* v = FindPlayerVehicle(0, false)) v->m_fHealth = 1000.0f;
}

inline void TeleportTo(const CVector& pos) {
    if (CVehicle* v = FindPlayerVehicle(0, false)) {
        v->Teleport(pos);
        return;
    }
    if (CPlayerPed* p = FindPlayerPed(0)) p->Teleport(pos);
}

inline void SetHour(int hour) {
    CClock::ms_nGameClockHours = static_cast<unsigned char>(hour);
    CClock::ms_nGameClockMinutes = 0;
    CClock::ms_nGameClockSeconds = 0;
}

inline void ApplyWeather(int index) {
    const auto& types = WeatherTypes();
    if (index < 0 || index >= static_cast<int>(types.size())) return;
    CWeather::ForceWeatherNow(types[static_cast<size_t>(index)].id);
}

inline bool SpawnVehicle(int modelId) {
    CPlayerPed* p = FindPlayerPed(0);
    if (!p) return false;
    CStreamingInfo& info = CStreamingInfo::ms_pArrayBase[modelId];
    if (info.m_nLoadState != LOADSTATE_LOADED) {
        CStreaming::RequestModel(modelId, GAME_REQUIRED);
        CStreaming::LoadAllRequestedModels(false);
    }
    if (info.m_nLoadState != LOADSTATE_LOADED) return false;
    CVector pos = p->TransformFromObjectSpace(CVector{0.0f, 5.0f, -1.0f});
    CAutomobile* car = new CAutomobile(modelId, eVehicleCreatedBy::RANDOM_VEHICLE, true);
    if (!car) return false;
    pos.z += car->GetHeightAboveRoad();
    car->SetOrientation(0.0f, 0.0f, p->GetHeading());
    car->Teleport(pos);
    car->m_nStatus = eEntityStatus::STATUS_ABANDONED;
    car->bEngineOn = false;
    car->m_eDoorLock = DOORLOCK_UNLOCKED;
    car->PlaceOnRoadProperly();
    car->UpdateRwMatrix();
    CTheScripts::ClearSpaceForMissionEntity(car->GetPosition(), car);
    car->ProcessControl();
    return true;
}

inline void ApplyFrame(bool godMode, bool neverWanted, bool vehicleGod, bool infiniteAmmo, bool freezeTime, int hour) {
    CPlayerPed* p = FindPlayerPed(0);
    if (!p) return;
    if (godMode) p->m_fHealth = p->m_fMaxHealth;
    if (neverWanted) {
        if (p->GetWantedLevel() > 0) p->SetWantedLevel(0);
        if (CWanted* w = p->GetWanted()) {
            w->m_nWantedLevel = 0;
            w->m_nChaosLevel = 0;
        }
    }
    if (infiniteAmmo) {
        for (auto& w : p->m_aWeapons) {
            if (w.m_nAmmoTotal > 0) w.m_nAmmoTotal = 9999;
        }
    }
    if (vehicleGod) {
        if (CVehicle* v = FindPlayerVehicle(0, false)) v->m_fHealth = 1000.0f;
    }
    if (freezeTime) SetHour(hour);
}

} // namespace cheats
