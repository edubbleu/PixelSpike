// game_reader.h - reads Guild Wars' own data straight from the running game (Gw.exe).
//
// It only ever READS the game's memory. It never writes to the game and never runs code in it.
//
// How it finds things: the game keeps its data at addresses that change with every game update,
// but the code that uses the data keeps the same shape. So we look for a few short, known pieces
// of that code ("patterns"), and each one holds the address of something we need.
//
// Where the layout comes from (both public):
//   - GWToolbox's published GWCA headers: what is where inside each piece of data.
//   - Py4GW's pattern files: the patterns below.
#pragma once
#include <windows.h>
#include <psapi.h>
#include <tlhelp32.h>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include "util.h"

// ---------------------------------------------------------------- what we read

struct BarSlot {
    int skill = 0;            // the skill's id (0 = empty slot)
    bool recharging = false;
};

// A flag lying on the ground near you.
struct GroundFlag {
    uint32_t id = 0;      // its agent id
    uint32_t item = 0;    // its item number (it keeps it when it's carried and dropped again)
    float distance = 0;
};

struct Foe {
    uint32_t id = 0;          // the game's number for this creature ("agent id")
    int skill = 0;            // the skill it is using right now (0 = none)
    float distance = 0;       // how far it is from you, in the game's units
    bool isTarget = false;
};

// The kinds of map, as the game numbers them.
enum MapType {
    kAllianceBattle = 0, kArena = 1, kExplorable = 2, kGuildBattle = 3, kGuildHall = 4, kMissionOutpost = 5,
    kCoopMission = 6, kCompetitiveMission = 7, kEliteMission = 8, kChallenge = 9, kOutpost = 10,
    kZaishenBattle = 11, kHeroesAscent = 12, kCity = 13, kMissionArea = 14, kHeroBattleOutpost = 15,
    kHeroBattleArea = 16, kEotnMission = 17, kDungeon = 18, kMarketplace = 19
};

// One look at the game.
struct GameState {
    bool inGame = false;       // false while there's no character in a loaded map
    int mapId = 0;
    int mapKind = 2;           // 0 = town or outpost, 1 = a place with foes, 2 = loading
    int mapType = -1;          // a MapType
    uint32_t me = 0;           // your own agent id
    float myX = 0, myY = 0;    // where you are
    uint32_t carrying = 0;     // the item number of what you carry in your hands instead of your weapon (a flag), 0 = nothing
    std::vector<GroundFlag> flags;  // flags lying on the ground near you (within kFlagLookRange)
    bool alive = false;
    int mySkill = 0;           // the skill you're using right now
    uint32_t target = 0;       // your target's agent id (0 = none)
    bool haveBar = false;
    BarSlot bar[8];
    std::vector<Foe> foes;     // living foes
};

// ---------------------------------------------------------------- the connection to the game

struct Section {
    uint32_t start = 0, size = 0;
    bool Holds(uint32_t address) const { return address >= start && address < start + size; }
};

struct GameReader {
    HANDLE process = nullptr;
    DWORD processId = 0;
    uint32_t basePointer = 0;   // leads to the game's main data
    uint32_t agentArray = 0;    // the list of everything alive nearby
    uint32_t myIdAddress = 0;   // where the game keeps your own agent id
    uint32_t areaInfo = 0;      // the table with every map's type
    std::string problem;        // why the game can't be read ("" = it can)
    DWORD lastTry = 0;
};

bool ReadBytes(const GameReader& g, uint32_t address, void* out, size_t size) {
    SIZE_T got = 0;
    return address != 0 && ReadProcessMemory(g.process, (LPCVOID)(uintptr_t)address, out, size, &got) && got == size;
}

uint32_t Read32(const GameReader& g, uint32_t address) {
    uint32_t value = 0;
    ReadBytes(g, address, &value, sizeof value);
    return value;
}

DWORD FindGameProcess() {
    HANDLE list = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (list == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32 entry = {};
    entry.dwSize = sizeof entry;
    DWORD id = 0;
    for (BOOL ok = Process32First(list, &entry); ok; ok = Process32Next(list, &entry))
        if (_stricmp(entry.szExeFile, "Gw.exe") == 0) id = entry.th32ProcessID;
    CloseHandle(list);
    return id;
}

void Detach(GameReader& g) {
    if (g.process) CloseHandle(g.process);
    g.process = nullptr;
    g.processId = 0;
}

// Looks for a piece of code. In `mask`, 'x' means "this byte must match" and '?' means "any byte".
// Returns the address `offset` bytes from where it was found, or 0 unless it's found exactly once.
uint32_t FindPattern(const std::vector<uint8_t>& code, uint32_t codeStart, const char* pattern, const char* mask,
                     int offset) {
    size_t length = strlen(mask);
    uint32_t found = 0;
    int times = 0;
    for (size_t i = 0; i + length <= code.size(); i++) {
        size_t k = 0;
        while (k < length && (mask[k] == '?' || code[i + k] == (uint8_t)pattern[k])) k++;
        if (k == length) {
            found = codeStart + (uint32_t)i + offset;
            times++;
        }
    }
    return times == 1 ? found : 0;
}

// Connects to a running Guild Wars. Sets g.problem (in plain words) if it can't.
bool Attach(GameReader& g) {
    Detach(g);
    DWORD id = FindGameProcess();
    if (!id) {
        g.problem = "Guild Wars isn't running.";
        return false;
    }
    g.process = OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION | SYNCHRONIZE, FALSE, id);
    if (!g.process) {
        g.problem = GetLastError() == ERROR_ACCESS_DENIED
                        ? "Can't read Guild Wars: it's running as administrator. Start PixelSpike as administrator too."
                        : "Can't open Guild Wars (Windows error " + std::to_string(GetLastError()) + ").";
        return false;
    }
    g.processId = id;

    HMODULE modules[1];
    DWORD needed = 0;
    if (!EnumProcessModulesEx(g.process, modules, sizeof modules, &needed, LIST_MODULES_32BIT)) {
        g.problem = "Guild Wars is still starting...";
        Detach(g);
        return false;
    }
    uint32_t base = (uint32_t)(uintptr_t)modules[0];

    // The program file's header says where its code and its data are.
    IMAGE_DOS_HEADER dos = {};
    IMAGE_NT_HEADERS32 header = {};
    Section text, data, rdata;
    if (ReadBytes(g, base, &dos, sizeof dos) && ReadBytes(g, base + dos.e_lfanew, &header, sizeof header)) {
        uint32_t at = base + dos.e_lfanew + 4 + sizeof(IMAGE_FILE_HEADER) + header.FileHeader.SizeOfOptionalHeader;
        for (int i = 0; i < header.FileHeader.NumberOfSections && i < 32; i++) {
            IMAGE_SECTION_HEADER section = {};
            if (!ReadBytes(g, at + i * sizeof section, &section, sizeof section)) break;
            Section found = {base + section.VirtualAddress, section.Misc.VirtualSize};
            if (!strncmp((const char*)section.Name, ".text", 8)) text = found;
            if (!strncmp((const char*)section.Name, ".data", 8)) data = found;
            if (!strncmp((const char*)section.Name, ".rdata", 8)) rdata = found;
        }
    }
    std::vector<uint8_t> code(text.size);
    if (text.size == 0 || text.size > 64000000 || !ReadBytes(g, text.start, code.data(), code.size())) {
        g.problem = "Guild Wars is still starting...";
        Detach(g);
        return false;
    }

    g.basePointer = Read32(g, FindPattern(code, text.start, "\x50\x6A\x0F\x6A\x00\xFF\x35", "xxxxxxx", 7));
    g.agentArray = Read32(g, FindPattern(code, text.start, "\x8B\x0C\x90\x85\xC9\x74\x19", "xxxxxxx", -4));
    g.myIdAddress = Read32(g, FindPattern(code, text.start, "\x5D\xE9\x00\x00\x00\x00\x55\x8B\xEC\x56\x57\x8B\x7D",
                                          "xx????xxxxxxx", -0xE));
    g.areaInfo = Read32(g, FindPattern(code, text.start, "\x6B\xC6\x7C\x5E\x05", "xxxxx", 5));

    std::string missing;
    if (!data.Holds(g.basePointer)) missing += " main data,";
    if (!data.Holds(g.agentArray)) missing += " creature list,";
    if (!data.Holds(g.myIdAddress)) missing += " your character,";
    if (!rdata.Holds(g.areaInfo)) missing += " map table,";
    if (!missing.empty()) {
        missing.pop_back();
        g.problem = "This version of Guild Wars isn't recognised (the game was probably updated). "
                    "PixelSpike needs an update. Couldn't find:" + missing + ".";
        Log("%s Game build %08lX.", g.problem.c_str(), header.FileHeader.TimeDateStamp);
        Detach(g);
        return false;
    }
    g.problem.clear();
    Log("Connected to Guild Wars (game build %08lX).", header.FileHeader.TimeDateStamp);
    return true;
}

// ---------------------------------------------------------------- one look at the game

// Where things are inside the game's data. (From GWCA's headers; see the top of this file.)
const uint32_t kGameContextSlot = 0x18;   // main data -> game context
const uint32_t kWorldContext = 0x2C;      // game context -> world (holds the skill bars)
const uint32_t kCharContext = 0x44;       // game context -> character (holds the map)
const uint32_t kCurrentMapId = 0x238;
const uint32_t kCurrentMapKind = 0x240;
const uint32_t kSkillBars = 0x6F0;        // world -> list of skill bars (yours and your heroes')
const uint32_t kSkillBarSize = 0xBC;
const uint32_t kAreaInfoSize = 0x7C;      // one map's entry in the map table
const uint32_t kAreaType = 0x0C;

// The start of every creature's data.
const uint32_t kAgentNameFlags = 0x58;    // bit 0x80 (or 0x100) = it's your target
const uint32_t kAgentX = 0x74, kAgentY = 0x78;
const uint32_t kAgentType = 0x9C;         // bits 0xDB = something alive (not an item or a signpost)
const uint32_t kAgentHealth = 0x134;      // 1.0 = full
const uint32_t kAgentEffects = 0x13C;     // bit 0x10 = dead
const uint32_t kAgentAllegiance = 0x1B5;  // 3 = foe
const uint32_t kAgentSkill = 0x1B8;       // the skill being used right now (0 = none)
const uint32_t kAgentHeldItem = 0x1BE;    // the item in its hands: its item number (16 bits)
const uint32_t kAgentSize = 0x1C4;

// Items on the ground, and the game's list of every item. (Checked with the item test: see item_test.h.)
const uint32_t kAgentTypeItem = 0x400;    // an agent that's an item on the ground
const uint32_t kAgentItemNumber = 0xC8;   // (an item on the ground) its item number
const uint32_t kItemContext = 0x40;       // game context -> items
const uint32_t kItemList = 0xB8;          // items -> the list of every item, by item number
const uint32_t kItemType = 0x20;          // (an item) what kind of item it is: 8 bits...
const uint32_t kBundle = 6;               // ...6 = one that's carried in your hands instead of a weapon
const uint32_t kItemModel = 0x2C;         // (an item) which item it is...
const uint32_t kFlagModel = 493;          // ...493 = a flag (seen in the item test, 1 December 2026)
const float kFlagLookRange = 400;         // flags are looked for this close (about 10 m)

// The record of the item with this number, from the game's list of items (0 = not found).
uint32_t ItemRecord(const GameReader& g, uint32_t context, uint32_t number) {
    uint32_t items = Read32(g, context + kItemContext);
    uint32_t list = items ? Read32(g, items + kItemList) : 0, size = items ? Read32(g, items + kItemList + 8) : 0;
    if (!list || number == 0 || number >= size || size > 200000) return 0;
    return Read32(g, list + number * 4);
}

template <typename T>
T At(const uint8_t* bytes, uint32_t offset) {
    T value;
    memcpy(&value, bytes + offset, sizeof value);
    return value;
}

// Reads the game's state. Returns false if the game has gone (closed or crashed).
bool ReadGame(GameReader& g, GameState& out) {
    out = GameState();
    if (!g.process || WaitForSingleObject(g.process, 0) == WAIT_OBJECT_0) {
        if (g.process) Log("Guild Wars closed.");
        Detach(g);
        g.problem = "Guild Wars isn't running.";
        return false;
    }
    uint32_t context = Read32(g, Read32(g, g.basePointer) + kGameContextSlot);
    uint32_t world = Read32(g, context + kWorldContext);
    uint32_t character = Read32(g, context + kCharContext);
    if (!context || !world || !character) return true;  // at the login or character screen

    out.mapId = (int)Read32(g, character + kCurrentMapId);
    out.mapKind = (int)Read32(g, character + kCurrentMapKind);
    if (out.mapId <= 0 || out.mapId > 2000 || out.mapKind == 2) return true;  // loading
    out.mapType = (int)Read32(g, g.areaInfo + out.mapId * kAreaInfoSize + kAreaType);
    out.me = Read32(g, g.myIdAddress);

    // Everything alive nearby. The game keeps a list of addresses, one per agent id.
    uint32_t listAt = Read32(g, g.agentArray), count = Read32(g, g.agentArray + 8);
    if (!listAt || count == 0 || count > 8192 || out.me == 0 || out.me >= count) return true;
    std::vector<uint32_t> addresses(count);
    if (!ReadBytes(g, listAt, addresses.data(), count * 4)) return true;

    uint8_t agent[kAgentSize];
    float myX = 0, myY = 0;
    if (!ReadBytes(g, addresses[out.me], agent, kAgentSize)) return true;
    myX = At<float>(agent, kAgentX);
    myY = At<float>(agent, kAgentY);
    out.myX = myX, out.myY = myY;
    out.alive = At<float>(agent, kAgentHealth) > 0 && !(At<uint32_t>(agent, kAgentEffects) & 0x10);
    out.mySkill = At<uint16_t>(agent, kAgentSkill);
    uint32_t held = At<uint16_t>(agent, kAgentHeldItem);  // your weapon, or something carried instead (a flag)
    uint8_t heldKind = 0;
    uint32_t heldRecord = held ? ItemRecord(g, context, held) : 0;
    if (heldRecord && ReadBytes(g, heldRecord + kItemType, &heldKind, 1) && heldKind == kBundle) out.carrying = held;
    out.inGame = true;

    uint32_t manualTarget = 0;
    for (uint32_t id = 1; id < count; id++) {
        if (!addresses[id]) continue;
        // Items and signposts are smaller than creatures, so read the shared start first.
        if (!ReadBytes(g, addresses[id], agent, 0xC4)) continue;
        uint32_t flags = At<uint32_t>(agent, kAgentNameFlags);
        if (flags & 0x80) out.target = id;
        if (flags & 0x100) manualTarget = id;
        uint32_t type = At<uint32_t>(agent, kAgentType);
        if (type == kAgentTypeItem) {  // an item on the ground: is it a flag near you?
            float dx = At<float>(agent, kAgentX) - myX, dy = At<float>(agent, kAgentY) - myY;
            float distance = std::sqrt(dx * dx + dy * dy);
            uint32_t number = 0, model = 0;
            if (distance <= kFlagLookRange && ReadBytes(g, addresses[id] + kAgentItemNumber, &number, 4)) {
                uint32_t record = ItemRecord(g, context, number);
                if (record && ReadBytes(g, record + kItemModel, &model, 4) && model == kFlagModel)
                    out.flags.push_back({id, number, distance});
            }
            continue;
        }
        if (!(type & 0xDB)) continue;
        if (!ReadBytes(g, addresses[id] + 0xC4, agent + 0xC4, kAgentSize - 0xC4)) continue;
        if (At<uint8_t>(agent, kAgentAllegiance) != 3) continue;
        if (At<float>(agent, kAgentHealth) <= 0 || (At<uint32_t>(agent, kAgentEffects) & 0x10)) continue;  // dead
        Foe foe;
        foe.id = id;
        foe.skill = At<uint16_t>(agent, kAgentSkill);
        float dx = At<float>(agent, kAgentX) - myX, dy = At<float>(agent, kAgentY) - myY;
        foe.distance = std::sqrt(dx * dx + dy * dy);
        out.foes.push_back(foe);
    }
    if (!out.target) out.target = manualTarget;
    for (Foe& foe : out.foes) foe.isTarget = foe.id == out.target;

    // Your skill bar: the one in the list that belongs to you.
    uint32_t bars = Read32(g, world + kSkillBars), barCount = Read32(g, world + kSkillBars + 8);
    for (uint32_t b = 0; bars && b < barCount && b < 16; b++) {
        uint8_t bar[kSkillBarSize];
        if (!ReadBytes(g, bars + b * kSkillBarSize, bar, sizeof bar) || At<uint32_t>(bar, 0) != out.me) continue;
        for (int slot = 0; slot < 8; slot++) {
            const uint32_t skillAt = 4 + slot * 0x14;  // each skill: 20 bytes, starting 4 bytes in
            out.bar[slot].recharging = At<uint32_t>(bar, skillAt + 8) != 0;
            out.bar[slot].skill = (int)At<uint32_t>(bar, skillAt + 0xC);
        }
        out.haveBar = true;
        break;
    }
    return true;
}