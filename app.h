// app.h - everything the running program knows, and the PixelSpike.ini settings file.
#pragma once
#include <windows.h>
#include <string>
#include <unordered_map>
#include <vector>
#include "encyclopedia.h"
#include "game_reader.h"
#include "keys.h"
#include "skilldb.h"
#include "skills.h"
#include "util.h"

struct Hotkey {
    std::string name;  // as written in the .ini, e.g. "Num2"
    WORD code = 0;
};

struct Settings {
    int holdMs = 50;                      // how long each key is held down
    Hotkey pause = {"Num2", VK_NUMPAD2};  // 2 on the number pad (Num Lock must be on)
    Hotkey nextFoe = {"Tab", VK_TAB};     // the game's "target next foe" key
    std::vector<WORD> barKeys;            // the keys of your 8 skill slots, in order
    std::string barKeyNames = "1, 2, 3, 4, 5, 6, 7, 8";
    int range = 1248;                     // only react to foes this close (1248 = spell range)
    std::string list;                     // which saved skill list is loaded ("" = the Default list)
    int delayMin = 0, delayMax = 0;       // each answer waits a random time between these first (milliseconds). 0 = no wait
    int missPercent = 0;                  // this many answers in 100 are pressed too late, on purpose (never a Rez skill)

    bool haveWindowPlace = false;         // the window was moved before: open it where it was left
    int windowX = 0, windowY = 0;
    int windowWidth = 0, windowHeight = 0;  // its size, if it was resized (0 = the usual size)
    bool gridView = false;                // My list shows its skills as a board (a row for each priority) instead of a list
    // The look (Settings): the glass colour and its intensity (0 to 100), and how solid the whole
    // window is (40 to 100 %).
    COLORREF glassColor = RGB(0x96, 0x50, 0xD7);  // Amethyst
    int glassIntensity = 60;
    int opacity = 100;
    bool beep = true;                     // beep when PixelSpike is paused (low) or runs again (high)
    int openOn = 0;                       // the tab it opens on: 0 Equipped, 1 My list, 2 Encyclopedia, 3 the one used last
    int lastTab = 0;
    // Pick up (Settings): a flag on the ground is picked up by itself when you're this close to
    // it. PixelSpike selects it with the game's item keys, then presses Interact (see reactions.h).
    bool pickFlags = true;
    int pickHalfMetres = 4;                 // within this many half metres: 2 to 16 (1 to 8 m). 4 = 2 m
    Hotkey nearestItem = {";", VK_OEM_1};   // the game's "Item - Nearest" key
    Hotkey nextItem = {"[", VK_OEM_4};      // the game's "Item - Next" key
    Hotkey interact = {"Space", VK_SPACE};  // the game's "Attack/Interact" key
};

const char* const kDefaultListName = "Default";

// What a key is being chosen for, after a button is clicked in the window.
// (Selected = "Set keys for selected": skills are picked in the window, then Confirm.
// The others are one key each, on the Settings page: Pause = the pause key, NearestItem, NextItem
// and Interact = the game's keys for picking up a flag.)
enum class KeyTarget { None, Selected, NextFoe, Pause, NearestItem, NextItem, Interact };

const int kMostDelayMs = 5000;
const int kMostMissPercent = 90;

// Everything the main loop and the window share.
struct SessionStats {
    int reacted = 0;
    int missedEnded = 0;
    int missedCooldown = 0;
    int missedUnreachable = 0;
    int lateOnPurpose = 0;    // pressed too late on purpose (see Settings::missPercent)
};

struct App {
    std::string ini;          // full path of the settings file
    Settings settings;
    FILETIME iniTime = {};    // the settings file's time when we last read or wrote it

    SkillDB skillDB;                       // every Guild Wars skill: id, name, icon (the data folder)
    std::vector<TopSkillEntry> topSkills;  // Top 20 skills per profession (data\top20_skills.csv)
    std::vector<std::string> dbSimple;     // each skill's name boiled down for comparing (see Simplify)
    SkillList skills;                      // the loaded skill list: its file and what's in it
    std::string defaultListPath;           // the Default list's file ("PixelSpike skills.txt")
    std::string listsFolder;               // where the other saved lists are kept (the "lists" folder)
    std::unordered_map<int, int> listed;   // skill id -> its place on your list
    bool listChanged = true;               // the list changed: work out `listed` again

    GameReader reader;        // the connection to Guild Wars
    GameState game;           // the newest look at the game
    SessionStats stats;       // hit/miss counters for this session
    bool gameInFront = false;
    bool paused = false;
    std::string status, detail;  // the two lines at the top of the window

    // Choosing keys in the window.
    KeyTarget choosingKeyFor = KeyTarget::None;
    std::vector<int> choosingRows;      // which skills on the list (they all get the same keys)
    std::vector<WORD> chosenKeys;       // keys pressed so far
    DWORD keyChoiceStart = 0;
    bool keyChoiceReady = false;        // everything was let go, so the next key down counts
    bool ignoreKeysUntilReleased = false;
};

// ---------------------------------------------------------------- small helpers

std::string FolderOf(const std::string& path) {
    size_t slash = path.find_last_of("\\/");
    return slash == std::string::npos ? "." : path.substr(0, slash);
}

// "C:\Games\PixelSpike.ini" -> "PixelSpike"
std::string FileStem(const std::string& path) {
    size_t slash = path.find_last_of("\\/");
    std::string name = slash == std::string::npos ? path : path.substr(slash + 1);
    return name.substr(0, name.find_last_of('.'));
}

// Windows looks for a bare "PixelSpike.ini" in C:\Windows, so always use the full path.
std::string FullPath(const std::string& path) {
    char full[MAX_PATH];
    DWORD length = GetFullPathNameA(path.c_str(), MAX_PATH, full, nullptr);
    return (length > 0 && length < MAX_PATH) ? std::string(full) : path;
}

std::string DefaultIniPath() {
    char exe[MAX_PATH];
    GetModuleFileNameA(nullptr, exe, MAX_PATH);
    std::string path = exe;
    return path.substr(0, path.find_last_of('.')) + ".ini";  // PixelSpike.exe -> PixelSpike.ini
}

// A skill's name from its id, e.g. 25 -> "Power Spike". Unknown ids give "skill 1234".
std::string SkillName(const App& app, int id) {
    auto found = app.skillDB.byId.find(id);
    if (found == app.skillDB.byId.end()) return "skill " + std::to_string(id);
    return BaseName(app.skillDB.skills[found->second].name);
}

// Which skill slot (0 to 7) a key belongs to, or -1 if it isn't one of your skill bar keys.
int SlotOfKey(const Settings& s, WORD key) {
    for (int slot = 0; slot < (int)s.barKeys.size() && slot < 8; slot++)
        if (s.barKeys[slot] == key) return slot;
    return -1;
}

// ---------------------------------------------------------------- the .ini file

std::string ReadIni(const std::string& ini, const char* section, const char* key, const char* fallback) {
    char value[512];
    GetPrivateProfileStringA(section, key, fallback, value, sizeof value, ini.c_str());
    return value;
}

int ReadIniInt(const std::string& ini, const char* section, const char* key, int fallback) {
    std::string text = ReadIni(ini, section, key, "");
    return text.empty() ? fallback : atoi(text.c_str());
}

// Reads a key setting like "Pause=Num2". Keeps the starting value if the name isn't a key.
void ReadKeySetting(const std::string& ini, const char* section, const char* setting, Hotkey& key) {
    std::string text = ReadIni(ini, section, setting, key.name.c_str());
    WORD parsed = ParseKey(text);
    if (parsed == 0) {
        Log("Warning: in [%s], %s=%s isn't a key name, so using %s.", section, setting, text.c_str(), key.name.c_str());
    } else {
        key = {text, parsed};
    }
}

Settings LoadSettings(const std::string& ini) {
    Settings s;
    s.holdMs = std::clamp(ReadIniInt(ini, "General", "HoldMs", s.holdMs), 10, 500);
    ReadKeySetting(ini, "Hotkeys", "Pause", s.pause);
    ReadKeySetting(ini, "Game", "NextFoeKey", s.nextFoe);
    s.range = std::clamp(ReadIniInt(ini, "Game", "Range", s.range), 100, 5000);
    s.delayMin = std::clamp(ReadIniInt(ini, "Game", "DelayMin", 0), 0, kMostDelayMs);
    s.delayMax = std::clamp(ReadIniInt(ini, "Game", "DelayMax", 0), 0, kMostDelayMs);
    s.missPercent = std::clamp(ReadIniInt(ini, "Game", "MissPercent", 0), 0, kMostMissPercent);

    std::string windowX = Trim(ReadIni(ini, "Window", "X", "")), windowY = Trim(ReadIni(ini, "Window", "Y", ""));
    s.haveWindowPlace = !windowX.empty() && !windowY.empty();
    s.windowX = atoi(windowX.c_str());
    s.windowY = atoi(windowY.c_str());
    s.windowWidth = ReadIniInt(ini, "Window", "Width", 0);
    s.windowHeight = ReadIniInt(ini, "Window", "Height", 0);
    std::string view = Upper(Trim(ReadIni(ini, "Window", "ListView", "")));
    s.gridView = view == "BOARD" || view == "GRID";
    std::string glass = Trim(ReadIni(ini, "Look", "GlassColor", ""));
    if (glass.size() == 6 && glass.find_first_not_of("0123456789abcdefABCDEF") == std::string::npos) {
        long value = strtol(glass.c_str(), nullptr, 16);
        s.glassColor = RGB((value >> 16) & 0xFF, (value >> 8) & 0xFF, value & 0xFF);
    }
    s.glassIntensity = std::clamp(ReadIniInt(ini, "Look", "Intensity", s.glassIntensity), 0, 100);
    s.opacity = std::clamp(ReadIniInt(ini, "Look", "Opacity", s.opacity), 40, 100);
    s.beep = ReadIniInt(ini, "General", "Beep", 1) != 0;
    std::string openOn = Upper(Trim(ReadIni(ini, "General", "OpenOn", "")));
    s.openOn = openOn == "MY LIST" ? 1 : openOn == "ENCYCLOPEDIA" ? 2 : openOn == "LAST" ? 3 : 0;
    s.lastTab = std::clamp(ReadIniInt(ini, "General", "LastTab", 0), 0, 2);
    s.pickFlags = ReadIniInt(ini, "Pickup", "Flags", 1) != 0;
    double metres = atof(ReadIni(ini, "Pickup", "Distance", "2").c_str());
    s.pickHalfMetres = std::clamp((int)std::lround(metres * 2), 2, 16);
    ReadKeySetting(ini, "Pickup", "NearestItemKey", s.nearestItem);
    ReadKeySetting(ini, "Pickup", "NextItemKey", s.nextItem);
    ReadKeySetting(ini, "Pickup", "InteractKey", s.interact);
    s.list = Trim(ReadIni(ini, "General", "List", ""));
    if (Upper(s.list) == Upper(kDefaultListName)) s.list.clear();
    std::string keys = ReadIni(ini, "SkillBar", "Keys", s.barKeyNames.c_str());
    s.barKeys = ParseKeyList(keys);
    if (s.barKeys.size() != 8) {
        Log("Warning: in [SkillBar], Keys= needs exactly 8 keys, so using 1 to 8.");
        s.barKeys = ParseKeyList(s.barKeyNames);
    } else {
        s.barKeyNames = keys;
    }
    return s;
}

void WriteIni(App& app, const char* section, const char* key, const std::string& value) {
    WritePrivateProfileStringA(section, key, value.c_str(), app.ini.c_str());
    app.iniTime = LastWriteTime(app.ini);  // our own change shouldn't look like someone edited it
}

void CreateDefaultIni(const std::string& ini) {
    FILE* file = fopen(ini.c_str(), "wb");
    if (!file) return;
    fputs("; PixelSpike settings. Save this file while PixelSpike is running and the change takes effect.\r\n"
          "\r\n"
          "[General]\r\n"
          "; How long each key is held down, in milliseconds.\r\n"
          "HoldMs=50\r\n"
          "; Which saved skill list is loaded (pick one in the window). Empty = the Default list.\r\n"
          "List=\r\n"

          "; Beep when PixelSpike is paused or runs again: 1 = yes, 0 = no.\r\n"
          "Beep=1\r\n"
          "; The tab PixelSpike opens on: Equipped, My list, Encyclopedia, or Last (the one used last).\r\n"
          "OpenOn=Equipped\r\n"
          "\r\n"
          "[Hotkeys]\r\n"
          "; Pauses and resumes PixelSpike. Num2 is 2 on the number pad (Num Lock must be on).\r\n"
          "Pause=Num2\r\n"
          "\r\n"
          "[Game]\r\n"
          "; The game's \"target next foe\" key. PixelSpike presses it to target a foe that's using a\r\n"
          "; skill on your list.\r\n"
          "NextFoeKey=Tab\r\n"
          "; Only foes this close are reacted to. 1248 is spell range (the big circle on the compass is 5000).\r\n"
          "Range=1248\r\n"
          "; Each answer waits a random time between these two first (in milliseconds), so answers don't\r\n"
          "; always land at the same moment. Empty = no wait. A skill that ends before the wait is over is missed.\r\n"
          "DelayMin=\r\n"
          "DelayMax=\r\n"
          "; This many answers in 100 are pressed too late on purpose. Empty = none. Rez skills are never missed.\r\n"
          "MissPercent=\r\n"
          "\r\n"
          "[Look]\r\n"
          "; The glass colour (as RRGGBB, like 9650D7), how strong it is (0 to 100), and how solid the\r\n"
          "; whole window is (40 to 100 %). The Settings page (the gear) sets these.\r\n"
          "GlassColor=9650D7\r\n"
          "Intensity=60\r\n"
          "Opacity=100\r\n"
          "\r\n"
          "[Pickup]\r\n"
          "; A flag on the ground is picked up by itself when you're this close to it (Distance, in metres:\r\n"
          "; 1 to 8). Flags: 1 = on, 0 = off. The three keys are the game's own (Options > Controls):\r\n"
          "; Item - Nearest, Item - Next and Attack/Interact.\r\n"
          "Flags=1\r\n"
          "Distance=2\r\n"
          "NearestItemKey=;\r\n"
          "NextItemKey=[\r\n"
          "InteractKey=Space\r\n"
          "\r\n"
          "[SkillBar]\r\n"
          "; The keys of your 8 skill slots, from left to right.\r\n"
          "Keys=1, 2, 3, 4, 5, 6, 7, 8\r\n",
          file);
    fclose(file);
}

// ---------------------------------------------------------------- resurrection skills
// The Rez tier is for resurrection skills only: the skills that bring a dead party member back
// when they're used. (The skill data doesn't mark them, so they're named here. Skills that
// resurrect later or only pets, like Restoration or Comfort Animal, don't count.)

bool IsResurrectionSkill(const std::string& name) {
    static const char* names[] = {"Resurrection Signet", "Resurrect",          "Rebirth",          "Restore Life",
                                  "Vengeance",           "Light of Dwayna",    "Unyielding Aura",  "Flesh of My Flesh",
                                  "Resurrection Chant",  "Renew Life",         "Death Pact Signet", "Signet of Return",
                                  "Sunspear Rebirth Signet"};
    std::string simple = Simplify(BaseName(name));
    for (const char* rez : names)
        if (simple == Simplify(rez)) return true;
    return false;
}

// Takes the Rez tier away from skills on the list that aren't resurrection skills (the list's
// file was edited by hand, or a list was pasted). Returns how many lost it.
int EnforceRezTier(App& app) {
    std::vector<int> wrong;
    for (int i = 0; i < (int)app.skills.skills.size(); i++)
        if (app.skills.skills[i].tier == kTierRez && !IsResurrectionSkill(app.skills.skills[i].name)) wrong.push_back(i);
    if (wrong.empty()) return 0;
    SetSkillsTier(app.skills, wrong, 0);
    app.listChanged = true;
    Log("Skill list: %d skill%s lost the Rez priority, which is for resurrection skills only.", (int)wrong.size(),
        wrong.size() == 1 ? "" : "s");
    return (int)wrong.size();
}

// ---------------------------------------------------------------- saved skill lists
// The Default list is "PixelSpike skills.txt". Every other saved list is a file of the same kind
// in the "lists" folder, named after the list: lists\Mesmer interrupts.txt. Changes always go
// straight into the file of the list that's loaded.

// The name shown for the loaded list.
std::string ListName(const App& app) {
    return app.settings.list.empty() ? kDefaultListName : app.settings.list;
}

std::string ListPath(const App& app, const std::string& name) {
    if (name.empty() || Upper(name) == Upper(kDefaultListName)) return app.defaultListPath;
    return app.listsFolder + "\\" + name + ".txt";
}

bool ListExists(const App& app, const std::string& name) {
    return GetFileAttributesA(ListPath(app, name).c_str()) != INVALID_FILE_ATTRIBUTES;
}

// The names of the saved lists (without Default), in alphabetical order.
std::vector<std::string> SavedListNames(const App& app) {
    std::vector<std::string> names;
    WIN32_FIND_DATAA found;
    HANDLE search = FindFirstFileA((app.listsFolder + "\\*.txt").c_str(), &found);
    if (search == INVALID_HANDLE_VALUE) return names;
    do {
        std::string file = found.cFileName;
        if (!(found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && file.size() > 4)
            names.push_back(file.substr(0, file.size() - 4));
    } while (FindNextFileA(search, &found));
    FindClose(search);
    std::sort(names.begin(), names.end(), [](const std::string& a, const std::string& b) { return Upper(a) < Upper(b); });
    return names;
}

// Makes typed text usable as a list's name: without the characters a file name can't have.
std::string CleanListName(const std::string& typed) {
    std::string name;
    for (unsigned char c : typed)
        if (c >= 32 && !strchr("\\/:*?\"<>|", c)) name += (char)c;
    name = Trim(name);
    while (!name.empty() && name.back() == '.') name.pop_back();
    return name.substr(0, 60);
}

// Loads a saved list ("" or "Default" = the Default list) and remembers it in the .ini.
// A list whose file is gone gives the Default list instead.
void OpenList(App& app, std::string name) {
    if (Upper(name) == Upper(kDefaultListName) || !ListExists(app, name)) name.clear();
    app.settings.list = name;
    app.skills = SkillList();
    app.skills.path = ListPath(app, name);
    LoadSkillList(app.skills);
    EnforceRezTier(app);
    app.listChanged = true;
    if (Trim(ReadIni(app.ini, "General", "List", "")) != name) WriteIni(app, "General", "List", name);
}

// Saves a copy of the loaded list under a new name and switches to it.
bool SaveListAs(App& app, const std::string& name) {
    CreateDirectoryA(app.listsFolder.c_str(), nullptr);
    SkillList copy = app.skills;
    copy.path = ListPath(app, name);
    if (!SaveSkillList(copy)) return false;
    OpenList(app, name);
    return true;
}

// Deletes a saved list's file (never the Default list) and goes back to the Default list.
bool DeleteList(App& app, const std::string& name) {
    if (name.empty() || Upper(name) == Upper(kDefaultListName)) return false;
    if (!DeleteFileA(ListPath(app, name).c_str())) return false;
    OpenList(app, "");
    return true;
}