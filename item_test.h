// item_test.h - only in the item test copy (built with -DITEM_TEST). It writes down every item and
// object near you in "item test.txt" next to the program, so we can learn how the game marks a
// flag and a repair kit, and how it shows that you're carrying one. Like the rest of PixelSpike it
// only reads the game, and it never presses a key itself.
//
//   - An item or object coming within 1500 (a little past spell range), or going away: one entry.
//   - Your target changing: one entry (to check the "Item - Nearest" and "Item - Next" keys).
//   - Every pause or resume (key or button): a snapshot of everything near you, and of you.
#pragma once
#include <cmath>
#include <map>
#include "game_reader.h"

const float kItemTestRange = 1500;
const uint32_t kItemContextSlot = 0x40;  // game context -> items (from GWCA's headers: this test checks it)
const uint32_t kItemArrayAt = 0xB8;      // items -> the list of every item the game knows about (likewise)
const uint32_t kThingBytes = 0xE0;       // how much of an item's or object's own data to write down
const uint32_t kItemRecordBytes = 0x54;

struct ItemTest {
    std::string path;               // item test.txt
    std::map<uint32_t, bool> nearby;  // the items and objects within range now (id -> it's an item)
    uint32_t lastTarget = 0;
    int snapshots = 0;
    DWORD lastLook = 0;
};

void TestWrite(const ItemTest& t, const std::string& text) {
    FILE* file = fopen(t.path.c_str(), "ab");
    if (!file) return;
    SYSTEMTIME now;
    GetLocalTime(&now);
    fprintf(file, "%02d:%02d:%02d.%03d  %s\r\n", now.wHour, now.wMinute, now.wSecond, now.wMilliseconds, text.c_str());
    fclose(file);
}

// Bytes as hex, 16 to a line, each on a new line starting with its offset.
std::string HexLines(const uint8_t* bytes, uint32_t from, uint32_t to) {
    std::string out;
    char piece[16];
    for (uint32_t line = from; line < to; line += 16) {
        snprintf(piece, sizeof piece, "+%03X ", line);
        out += "\r\n          ";
        out += piece;
        for (uint32_t i = line; i < line + 16 && i < to; i++) {
            snprintf(piece, sizeof piece, " %02X", bytes[i]);
            out += piece;
        }
    }
    return out;
}

bool ReadAgentList(const GameReader& g, std::vector<uint32_t>& addresses) {
    uint32_t listAt = Read32(g, g.agentArray), count = Read32(g, g.agentArray + 8);
    if (!listAt || count == 0 || count > 8192) return false;
    addresses.resize(count);
    return ReadBytes(g, listAt, addresses.data(), count * 4);
}

// The start of an agent (the part every agent has): false if it can't be read or it's alive.
bool ReadThingHead(const GameReader& g, uint32_t address, uint8_t* head) {
    return address && ReadBytes(g, address, head, 0xC4) && !(At<uint32_t>(head, kAgentType) & 0xDB);
}

float DistanceTo(const uint8_t* head, const GameState& game) {
    float dx = At<float>(head, kAgentX) - game.myX, dy = At<float>(head, kAgentY) - game.myY;
    return std::sqrt(dx * dx + dy * dy);
}

// One item or object: what it is, how far, and its raw data (and an item's record).
std::string DescribeThing(const GameReader& g, uint32_t id, uint32_t address, const GameState& game, bool full) {
    uint8_t bytes[kThingBytes] = {};
    uint32_t got = kThingBytes;
    if (!ReadBytes(g, address, bytes, got)) {
        got = 0xD4;
        if (!ReadBytes(g, address, bytes, got)) {
            got = 0xC4;
            if (!ReadBytes(g, address, bytes, got)) return "#" + std::to_string(id) + " (couldn't be read)";
        }
    }
    uint32_t type = At<uint32_t>(bytes, kAgentType);
    float distance = DistanceTo(bytes, game);
    char line[256];
    snprintf(line, sizeof line, "#%u %s (type %X), %.0f away (about %.1f m), at %.0f, %.0f", id,
             type == 0x400 ? "ITEM" : type == 0x200 ? "object" : "other", type, distance, distance / 39.37f,
             At<float>(bytes, kAgentX), At<float>(bytes, kAgentY));
    std::string text = line;
    text += HexLines(bytes, 0xC4, got);
    if (full) text += "\r\n          (its start:)" + HexLines(bytes, 0, 0xC4);
    if (type != 0x400) return text;

    uint32_t itemId = At<uint32_t>(bytes, 0xC8);
    snprintf(line, sizeof line, "\r\n        owner #%u, item number %u", At<uint32_t>(bytes, 0xC4), itemId);
    text += line;
    uint32_t context = Read32(g, Read32(g, g.basePointer) + kGameContextSlot);
    uint32_t items = context ? Read32(g, context + kItemContextSlot) : 0;
    uint32_t list = items ? Read32(g, items + kItemArrayAt) : 0, size = items ? Read32(g, items + kItemArrayAt + 8) : 0;
    if (!list || !itemId || itemId >= size || size > 200000) {
        snprintf(line, sizeof line, "\r\n        (no item record: list %X, size %u)", list, size);
        return text + line;
    }
    uint32_t record = Read32(g, list + itemId * 4);
    uint8_t item[kItemRecordBytes] = {};
    if (!record || !ReadBytes(g, record, item, sizeof item)) return text + "\r\n        (item record unreadable)";
    snprintf(line, sizeof line, "\r\n        item record: number %u, agent #%u, model %u (if the layout is right)",
             At<uint32_t>(item, 0), At<uint32_t>(item, 4), At<uint32_t>(item, 0x2C));
    return text + line + HexLines(item, 0, kItemRecordBytes);
}

// Every pause or resume: everything near you, and your own character's data.
void TestSnapshot(const GameReader& g, const GameState& game, ItemTest& t, bool paused) {
    t.snapshots++;
    std::string text = "==== Snapshot " + std::to_string(t.snapshots) + " (now " + (paused ? "paused" : "running") +
                       "). Map " + std::to_string(game.mapId) + ", map type " + std::to_string(game.mapType) +
                       ". Your target: #" + std::to_string(game.target) + ".";
    std::vector<uint32_t> addresses;
    if (!game.inGame || !ReadAgentList(g, addresses) || game.me >= addresses.size()) {
        TestWrite(t, text + " (Not in a map, so nothing to write down.)");
        Log("Item test: snapshot %d: not in a map.", t.snapshots);
        return;
    }
    uint8_t me[kAgentSize];
    if (ReadBytes(g, addresses[game.me], me, kAgentSize))
        text += "\r\n      You (#" + std::to_string(game.me) + "), skill in use: " + std::to_string(game.mySkill) + HexLines(me, 0, kAgentSize);
    int found = 0;
    for (uint32_t id = 1; id < addresses.size(); id++) {
        uint8_t head[0xC4];
        if (id == game.me || !ReadThingHead(g, addresses[id], head) || DistanceTo(head, game) > kItemTestRange) continue;
        text += "\r\n      " + DescribeThing(g, id, addresses[id], game, true);
        found++;
    }
    text += "\r\n      " + std::to_string(found) + " items and objects within 1500.";
    TestWrite(t, text);
    Log("Item test: snapshot %d written (%d items and objects near you).", t.snapshots, found);
}

// Four times a second: items and objects coming near or going, and your target changing.
void TestWatch(const GameReader& g, const GameState& game, ItemTest& t, DWORD now) {
    if (now - t.lastLook < 250) return;
    t.lastLook = now;
    std::vector<uint32_t> addresses;
    if (!game.inGame || !ReadAgentList(g, addresses)) {
        t.nearby.clear();
        t.lastTarget = 0;
        return;
    }
    std::map<uint32_t, bool> nowNear;
    for (uint32_t id = 1; id < addresses.size(); id++) {
        uint8_t head[0xC4];
        if (id == game.me || !ReadThingHead(g, addresses[id], head)) continue;
        float distance = DistanceTo(head, game);
        if (distance > kItemTestRange) continue;
        bool item = At<uint32_t>(head, kAgentType) == 0x400;
        nowNear[id] = item;
        if (t.nearby.count(id)) continue;
        TestWrite(t, "Came near: " + DescribeThing(g, id, addresses[id], game, false));
        if (item) Log("Item test: an item came near (#%u, %.0f away).", id, distance);
    }
    for (const auto& [id, item] : t.nearby) {
        if (nowNear.count(id)) continue;
        bool still = id < addresses.size() && addresses[id];
        TestWrite(t, "#" + std::to_string(id) + (item ? " item" : " object") +
                         (still ? " went out of range." : " is gone (picked up, or it vanished)."));
        if (item) Log("Item test: item #%u %s", id, still ? "went out of range." : "is gone.");
    }
    t.nearby = nowNear;

    if (game.target == t.lastTarget) return;
    t.lastTarget = game.target;
    uint8_t head[0xC4];
    if (!game.target || game.target >= addresses.size()) {
        TestWrite(t, "You have no target now.");
    } else if (ReadThingHead(g, addresses[game.target], head)) {
        TestWrite(t, "Your target is now: " + DescribeThing(g, game.target, addresses[game.target], game, false));
        Log("Item test: you targeted item or object #%u (%.0f away).", game.target, DistanceTo(head, game));
    } else {
        TestWrite(t, "Your target is now #" + std::to_string(game.target) + " (a creature).");
    }
}
