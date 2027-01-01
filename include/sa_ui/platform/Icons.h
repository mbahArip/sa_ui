#pragma once

#include <plugin.h>
#include "Font.h"
#include "extensions/Paths.h"
#include <string>
#include <unordered_map>

namespace sa_ui {
namespace platform {

// Icon set identifiers. Lucide is the default (shadcn's icon pairing);
// Tabler is an optional second set behind the same API.
enum class IconSet {
    Lucide,
    Tabler
};

// Curated semantic icon table. Each icon resolves to a different PUA codepoint
// per set; codepoints are extracted from the pinned lucide-static 1.96 /
// @tabler/icons-webfont 3.63 CSS, never hand-guessed.
enum class Icon {
    Check,
    ChevronDown,
    ChevronUp,
    ChevronLeft,
    ChevronRight,
    ChevronsUpDown,
    X,
    Plus,
    Minus,
    Search,
    Settings,
    User,
    Users,
    Heart,
    Star,
    Info,
    AlertTriangle,
    AlertCircle,
    CircleCheck,
    CircleX,
    Trash,
    Save,
    Play,
    Pause,
    Volume,
    Gamepad,
    Keyboard,
    Mouse,
    Wifi,
    Battery,
    Sun,
    Moon,
    Home,
    Menu,
    Grid,
    ArrowLeft,
    ArrowRight,
    ArrowUp,
    ArrowDown,
    Copy,
    Edit,
    Download,
    Upload,
    Refresh,
    Filter,
    Sliders,
    List,
    MoreHorizontal,
    MoreVertical,
    Lock,
    Unlock,
    Eye,
    EyeOff,
    Bell,
    Calendar,
    Clock,
    MapPin,
    Car,
    Shield,
    Sword,
    Rocket,
    Zap,
    Terminal,
    Code,
    Folder,
    File,
    ExternalLink,
    Loader,
    Count
};

struct IconCode {
    Icon icon;
    const char* lucideName;
    wchar_t lucide;
    const char* tablerName;
    wchar_t tabler;
};

// Codepoints verified against lucide-static@1.96.0/font/lucide.css and
// @tabler/icons-webfont@3.63.0/dist/tabler-icons.css.
inline const IconCode* IconTable() {
    static const IconCode kIcons[] = {
        { Icon::Check,          "check",           0xe06c, "check",            0xea5e },
        { Icon::ChevronDown,    "chevron-down",    0xe06d, "chevron-down",     0xea5f },
        { Icon::ChevronUp,      "chevron-up",      0xe070, "chevron-up",       0xea62 },
        { Icon::ChevronLeft,    "chevron-left",    0xe06e, "chevron-left",     0xea60 },
        { Icon::ChevronRight,   "chevron-right",   0xe06f, "chevron-right",    0xea61 },
        { Icon::ChevronsUpDown, "chevrons-up-down", 0xe211, "selector",        0xeb1d },
        { Icon::X,              "x",               0xe1b2, "x",                0xeb55 },
        { Icon::Plus,           "plus",            0xe13d, "plus",             0xeb0b },
        { Icon::Minus,          "minus",           0xe11c, "minus",            0xeaf2 },
        { Icon::Search,         "search",          0xe151, "search",           0xeb1c },
        { Icon::Settings,       "settings",        0xe154, "settings",         0xeb20 },
        { Icon::User,           "user",            0xe19f, "user",             0xeb4d },
        { Icon::Users,          "users",           0xe1a4, "users",            0xebf2 },
        { Icon::Heart,          "heart",           0xe0f2, "heart",            0xeabe },
        { Icon::Star,           "star",            0xe176, "star",             0xeb2e },
        { Icon::Info,           "info",            0xe0f9, "info-circle",      0xeac5 },
        { Icon::AlertTriangle,  "alert-triangle",  0xe193, "alert-triangle",   0xea06 },
        { Icon::AlertCircle,    "alert-circle",    0xe077, "alert-circle",     0xea05 },
        { Icon::CircleCheck,    "circle-check",    0xe226, "circle-check",     0xea67 },
        { Icon::CircleX,        "circle-x",        0xe084, "circle-x",         0xea6a },
        { Icon::Trash,          "trash-2",         0xe18e, "trash",            0xeb41 },
        { Icon::Save,           "save",            0xe14d, "device-floppy",    0xeb62 },
        { Icon::Play,           "play",            0xe13c, "player-play",      0xed46 },
        { Icon::Pause,          "pause",           0xe12e, "player-pause",     0xed45 },
        { Icon::Volume,         "volume-2",        0xe1ab, "volume-2",         0xeb4f },
        { Icon::Gamepad,        "gamepad-2",       0xe0df, "device-gamepad",   0xeb63 },
        { Icon::Keyboard,       "keyboard",        0xe284, "keyboard",         0xebd6 },
        { Icon::Mouse,          "mouse",           0xe28e, "mouse",            0xeaf9 },
        { Icon::Wifi,           "wifi",            0xe1ae, "wifi",             0xeb52 },
        { Icon::Battery,        "battery",         0xe053, "battery",          0xea34 },
        { Icon::Sun,            "sun",             0xe178, "sun",              0xeb30 },
        { Icon::Moon,           "moon",            0xe11e, "moon",             0xeaf8 },
        { Icon::Home,           "home",            0xe0f5, "home",             0xeac1 },
        { Icon::Menu,           "menu",            0xe115, "menu-2",           0xec42 },
        { Icon::Grid,           "grid-3x3",        0xe0e9, "grid-dots",        0xeaba },
        { Icon::ArrowLeft,      "arrow-left",      0xe048, "arrow-left",       0xea19 },
        { Icon::ArrowRight,     "arrow-right",     0xe049, "arrow-right",      0xea1f },
        { Icon::ArrowUp,        "arrow-up",        0xe04a, "arrow-up",         0xea25 },
        { Icon::ArrowDown,      "arrow-down",      0xe042, "arrow-down",       0xea16 },
        { Icon::Copy,           "copy",            0xe09e, "copy",             0xea7a },
        { Icon::Edit,           "edit",            0xe172, "pencil",           0xeb04 },
        { Icon::Download,       "download",        0xe0b2, "download",         0xea96 },
        { Icon::Upload,         "upload",          0xe19e, "upload",           0xeb47 },
        { Icon::Refresh,        "refresh-cw",      0xe145, "refresh",          0xeb13 },
        { Icon::Filter,         "filter",          0xe0dc, "filter",           0xeaa5 },
        { Icon::Sliders,        "sliders-horizontal", 0xe29a, "adjustments-horizontal", 0xec38 },
        { Icon::List,           "list",            0xe106, "list",             0xeb6b },
        { Icon::MoreHorizontal, "more-horizontal", 0xe0b6, "dots",             0xea95 },
        { Icon::MoreVertical,   "more-vertical",   0xe0b7, "dots-vertical",    0xea94 },
        { Icon::Lock,           "lock",            0xe10b, "lock",             0xeae2 },
        { Icon::Unlock,         "unlock",          0xe10c, "lock-open",        0xeae1 },
        { Icon::Eye,            "eye",             0xe0ba, "eye",              0xea9a },
        { Icon::EyeOff,         "eye-off",         0xe0bb, "eye-off",          0xecf0 },
        { Icon::Bell,           "bell",            0xe059, "bell",             0xea35 },
        { Icon::Calendar,       "calendar",        0xe063, "calendar",         0xea53 },
        { Icon::Clock,          "clock",           0xe087, "clock",            0xea70 },
        { Icon::MapPin,         "map-pin",         0xe111, "map-pin",          0xeae8 },
        { Icon::Car,            "car",             0xe1d5, "car",              0xebbb },
        { Icon::Shield,         "shield",          0xe158, "shield",           0xeb24 },
        { Icon::Sword,          "sword",           0xe2b3, "sword",            0xf030 },
        { Icon::Rocket,         "rocket",          0xe286, "rocket",           0xec45 },
        { Icon::Zap,            "zap",             0xe1b4, "bolt",             0xea38 },
        { Icon::Terminal,       "terminal",        0xe181, "terminal",         0xebdc },
        { Icon::Code,           "code",            0xe093, "code",             0xea77 },
        { Icon::Folder,         "folder",          0xe0d7, "folder",           0xeaad },
        { Icon::File,           "file",            0xe0c0, "file",             0xeaa4 },
        { Icon::ExternalLink,   "external-link",   0xe0b9, "external-link",    0xea99 },
        { Icon::Loader,         "loader-circle",   0xe10a, "loader-2",         0xf226 },
    };
    return kIcons;
}

class IconManager {
public:
    static constexpr int kFontSize = 24;       // icon fonts are authored at 24px
    static constexpr int kDefaultHeight = 24;
    // Load a bundled TTF by set. Resolves relative to the .asi dir, game dir,
    // or an absolute path (same order as FontManager::LoadFromFile).
    // Returns false if the file could not be registered; kit::Icon then renders
    // nothing so layout stays intact.
    static bool Load(IconSet set, const std::string& filePath, const std::string& faceName) {
        if (IsSetLoaded(set)) return true;
        if (!ResolveExists(filePath)) return false;
        const char* id = set == IconSet::Tabler ? "icons_tabler" : "icons";
        if (!FontManager::LoadFromFile(id, filePath, faceName, kDefaultHeight, FW_NORMAL)) return false;
        if (set == IconSet::Tabler) s_loadedTabler = true;
        else s_loadedLucide = true;
        return true;
    }

    // Convenience loaders for the bundled files.
    static bool LoadLucide(const std::string& path = "fonts/lucide.ttf") {
        return Load(IconSet::Lucide, path, "lucide");
    }
    static bool LoadTabler(const std::string& path = "fonts/tabler-icons.ttf") {
        return Load(IconSet::Tabler, path, "tabler-icons");
    }

    static bool IsLoaded() { return s_loadedLucide || s_loadedTabler; }
    static bool IsSetLoaded(IconSet set) {
        return set == IconSet::Lucide ? s_loadedLucide : s_loadedTabler;
    }

    static IconSet DefaultSet() {
        if (s_loadedLucide) return IconSet::Lucide;
        if (s_loadedTabler) return IconSet::Tabler;
        return IconSet::Lucide;
    }

    static wchar_t Codepoint(IconSet set, Icon code) {
        const IconCode* table = IconTable();
        for (int i = 0; i < static_cast<int>(Icon::Count); ++i) {
            if (table[i].icon == code) {
                return set == IconSet::Tabler ? table[i].tabler : table[i].lucide;
            }
        }
        return 0;
    }

    static const char* Name(IconSet set, Icon code) {
        const IconCode* table = IconTable();
        for (int i = 0; i < static_cast<int>(Icon::Count); ++i) {
            if (table[i].icon == code) {
                return set == IconSet::Tabler ? table[i].tablerName : table[i].lucideName;
            }
        }
        return "";
    }

    static void Shutdown() {
        // FontManager owns the underlying ID3DXFont entries; nothing extra here.
        s_loadedLucide = false;
        s_loadedTabler = false;
    }

private:
    static bool FileExists(const std::string& path) {
        return !path.empty() && GetFileAttributesA(path.c_str()) != INVALID_FILE_ATTRIBUTES;
    }

    // Resolve like FontManager::LoadFromFile: as given, plugin dir, game dir.
    static bool ResolveExists(const std::string& filePath) {
        if (FileExists(filePath)) return true;
        char buf[MAX_PATH] = {};
        plugin::paths::GetPluginDirRelativePathA(buf, filePath.c_str());
        if (FileExists(buf)) return true;
        buf[0] = 0;
        plugin::paths::GetGameDirRelativePathA(buf, filePath.c_str());
        return FileExists(buf);
    }

    static inline bool s_loadedLucide{false};
    static inline bool s_loadedTabler{false};
};

} // namespace platform
} // namespace sa_ui
