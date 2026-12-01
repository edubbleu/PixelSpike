// skilldb.h - every Guild Wars skill: its name, profession, costs and description (data\skills.txt), and its
// icon (data\icons.bin). Both files are made by tools\make-skill-data.ps1 from GWObserver's data.
// Used to suggest skill names as you type, show skill icons, and recognise a skill by its icon.
#pragma once
#include <windows.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>
#include "images.h"
#include "util.h"

struct SkillInfo {
    int id = 0;
    std::string name;      // e.g. "Shadowsong (PvP)"
    int profession = -1;   // 0 none, 1 Warrior ... 10 Dervish; -1 = unknown
    float cast = -1;       // seconds; 0 = instant; -1 = unknown
    float recharge = -1;
    bool elite = false;
    bool pvp = false;      // the separate PvP version of a skill
    int icon = -1;         // its place in SkillDB::icons, -1 = no icon
    // The rest is for the encyclopedia. -1 = unknown (a skill that only has an icon).
    int campaign = -1;     // 0 Core, 1 Prophecies, 2 Factions, 3 Nightfall, 4 Eye of the North
    int attribute = -1;    // see AttributeName in encyclopedia.h
    int type = -1;         // see SkillTypeName in encyclopedia.h
    int energy = 0, adrenaline = 0, sacrifice = 0, overcast = 0;
    int upkeep = 0;        // -1 = costs one energy pip while it is kept up
    std::string description;
};

const int kIconPatternSize = 20;  // icons are compared at 20 x 20 dots

// An icon match counts on its own only when it's this alike, and this far ahead of the closest
// look-alike with a different name. (From the user's screenshot: Shadowsong scored 0.87, ahead of
// the closest look-alike by 0.10.)
const float kIconSure = 0.80f;
const float kIconMargin = 0.05f;

struct SkillDB {
    std::vector<SkillInfo> skills;
    std::unordered_map<int, int> byId;  // skill id -> place in `skills`
    std::vector<Image> icons;           // 32 x 32 icons
    std::vector<std::vector<float>> patterns;  // each icon's middle, ready for comparing
    std::vector<int> iconSkill;         // which skill each icon belongs to
};

const char* ProfessionName(int profession) {
    static const char* names[] = {"No profession", "Warrior", "Ranger", "Monk", "Necromancer", "Mesmer",
                                  "Elementalist", "Assassin", "Ritualist", "Paragon", "Dervish"};
    return profession >= 0 && profession <= 10 ? names[profession] : "";
}

// "Shadowsong (PvP)" -> "Shadowsong"
std::string BaseName(const std::string& name) {
    const std::string suffix = " (PvP)";
    if (name.size() > suffix.size() && name.compare(name.size() - suffix.size(), suffix.size(), suffix) == 0)
        return name.substr(0, name.size() - suffix.size());
    return name;
}

// "1.5" -> "1½ s cast", "0" -> "instant"
std::string CastText(float cast) {
    if (cast < 0) return "";
    if (cast == 0) return "instant";
    int whole = (int)cast;
    float part = cast - whole;
    std::string text = whole > 0 ? std::to_string(whole) : "";
    if (std::fabs(part - 0.25f) < 0.01f) text += "\xC2\xBC";       // ¼
    else if (std::fabs(part - 0.5f) < 0.01f) text += "\xC2\xBD";   // ½
    else if (std::fabs(part - 0.75f) < 0.01f) text += "\xC2\xBE";  // ¾
    return text + " s cast";
}

// The pattern of light and dark in part of a picture: shrunk to 20 x 20, with its average taken
// away and its contrast evened out. Two pictures of the same icon have nearly the same pattern
// even if one is lighter, darker or more washed out.
std::vector<float> IconPattern(const Image& picture, RECT area) {
    Image small = Resize(picture, area, kIconPatternSize, kIconPatternSize);
    std::vector<float> v;
    v.reserve(small.pixels.size() * 3);
    for (uint32_t dot : small.pixels) {
        v.push_back((float)((dot >> 16) & 0xFF));
        v.push_back((float)((dot >> 8) & 0xFF));
        v.push_back((float)(dot & 0xFF));
    }
    double mean = 0, spread = 0;
    for (float f : v) mean += f;
    mean /= v.size();
    for (float f : v) spread += (f - mean) * (f - mean);
    spread = std::sqrt(spread / v.size()) + 1e-6;
    for (float& f : v) f = (float)((f - mean) / spread);
    return v;
}

// How alike two patterns are: 1 = the same, 0 = unrelated (it's a "correlation").
float PatternAlike(const std::vector<float>& a, const std::vector<float>& b) {
    if (a.size() != b.size() || a.empty()) return -1;
    double sum = 0;
    for (size_t i = 0; i < a.size(); i++) sum += a[i] * b[i];
    return (float)(sum / a.size());
}

bool LoadSkillDB(SkillDB& db, const std::string& folder) {
    db = SkillDB();
    FILE* text = fopen((folder + "\\skills.txt").c_str(), "rb");
    if (!text) return false;
    char line[4096];
    while (fgets(line, sizeof line, text)) {
        if (line[0] == '#' || line[0] == '\r' || line[0] == '\n') continue;
        std::vector<std::string> parts;
        std::string current;
        for (const char* c = line; *c && *c != '\r' && *c != '\n'; c++) {
            if (*c == '\t') {
                parts.push_back(current);
                current.clear();
            } else {
                current += *c;
            }
        }
        parts.push_back(current);
        if (parts.size() < 7) continue;
        SkillInfo s;
        s.id = atoi(parts[0].c_str());
        s.name = parts[1];
        s.profession = atoi(parts[2].c_str());
        s.cast = (float)atof(parts[3].c_str());
        s.recharge = (float)atof(parts[4].c_str());
        s.elite = parts[5] == "1";
        s.pvp = parts[6] == "1";
        if (parts.size() >= 16) {  // the encyclopedia columns
            s.campaign = atoi(parts[7].c_str());
            s.attribute = atoi(parts[8].c_str());
            s.type = atoi(parts[9].c_str());
            s.energy = atoi(parts[10].c_str());
            s.adrenaline = atoi(parts[11].c_str());
            s.sacrifice = atoi(parts[12].c_str());
            s.overcast = atoi(parts[13].c_str());
            s.upkeep = atoi(parts[14].c_str());
            s.description = parts[15];
        }
        db.byId[s.id] = (int)db.skills.size();
        db.skills.push_back(s);
    }
    fclose(text);

    FILE* bin = fopen((folder + "\\icons.bin").c_str(), "rb");
    if (bin) {
        char magic[4];
        uint32_t count = 0, size = 0;
        if (fread(magic, 1, 4, bin) == 4 && memcmp(magic, "PSIC", 4) == 0 && fread(&count, 4, 1, bin) == 1 &&
            fread(&size, 4, 1, bin) == 1 && size > 0 && size <= 128) {
            std::vector<uint8_t> rgb(size * size * 3);
            int inset = (int)size * 3 / 32;  // the icon files have a frame: compare only the inside
            RECT inside = {inset, inset, (LONG)size - inset, (LONG)size - inset};
            for (uint32_t i = 0; i < count; i++) {
                uint32_t id = 0;
                if (fread(&id, 4, 1, bin) != 1 || fread(rgb.data(), 1, rgb.size(), bin) != rgb.size()) break;
                Image icon;
                icon.width = icon.height = (int)size;
                for (size_t p = 0; p < size * size; p++)
                    icon.pixels.push_back((rgb[p * 3] << 16) | (rgb[p * 3 + 1] << 8) | rgb[p * 3 + 2]);
                auto found = db.byId.find((int)id);
                if (found == db.byId.end()) continue;
                db.skills[found->second].icon = (int)db.icons.size();
                db.patterns.push_back(IconPattern(icon, inside));
                db.iconSkill.push_back(found->second);
                db.icons.push_back(icon);
            }
        }
        fclose(bin);
    }
    return !db.skills.empty();
}

// The best guess of which skill an icon shows, from a picture of it (the area inside its frame).
struct IconGuess {
    int skill = -1;      // place in SkillDB::skills, -1 = no guess
    float score = -1;    // how alike: 1 = the same
    float margin = 0;    // how much better it is than the best skill with a different name
    RECT area = {};      // the exact area that matched best (remembered for next time)
};

// Tries the area moved by up to `wiggle` dots each way and made up to `wiggle` dots bigger or
// smaller, in case the box isn't exactly on the icon.
IconGuess GuessIcon(const SkillDB& db, const Image& picture, RECT inside, int wiggle = 2) {
    IconGuess guess;
    if (db.patterns.empty()) return guess;
    std::vector<std::vector<float>> tries;
    std::vector<RECT> areas;
    for (int ds = -wiggle; ds <= wiggle; ds++)
        for (int dy = -wiggle; dy <= wiggle; dy++)
            for (int dx = -wiggle; dx <= wiggle; dx++) {
                RECT r = {inside.left + dx, inside.top + dy, inside.right + dx + ds, inside.bottom + dy + ds};
                if (r.left < 0 || r.top < 0 || r.right > picture.width || r.bottom > picture.height) continue;
                if (r.right - r.left < 8) continue;
                tries.push_back(IconPattern(picture, r));
                areas.push_back(r);
            }
    if (tries.empty()) return guess;
    std::vector<float> scores(db.patterns.size(), -1);
    std::vector<int> bestTry(db.patterns.size(), 0);
    for (size_t i = 0; i < db.patterns.size(); i++)
        for (size_t t = 0; t < tries.size(); t++) {
            float s = PatternAlike(tries[t], db.patterns[i]);
            if (s > scores[i]) {
                scores[i] = s;
                bestTry[i] = (int)t;
            }
        }
    size_t best = 0;
    for (size_t i = 1; i < scores.size(); i++)
        if (scores[i] > scores[best]) best = i;
    guess.skill = db.iconSkill[best];
    guess.score = scores[best];
    guess.area = areas[bestTry[best]];
    std::string bestName = BaseName(db.skills[guess.skill].name);
    float runnerUp = -1;  // skills sharing the name (like "Shadowsong" and "Shadowsong (PvP)") don't count
    for (size_t i = 0; i < scores.size(); i++)
        if (BaseName(db.skills[db.iconSkill[i]].name) != bestName) runnerUp = std::max(runnerUp, scores[i]);
    guess.margin = guess.score - runnerUp;
    return guess;
}

// Where the skill's icon is in a picture of the ability box: a square at the left end, as tall as
// the box (the icon is the tallest thing there), without its frame.
bool IconArea(const Image& box, RECT& inside) {
    int side = box.height;
    if (side < 12 || box.width < side * 2) return false;  // too small, or no room for icon + name
    int inset = std::max(2, side * 2 / 21);
    inside = {inset, inset, side - inset, side - inset};
    return true;
}
