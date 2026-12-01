// skills.h - your skill list: a text file of foe skill names and the keys to answer them with.
#pragma once
#include <windows.h>
#include <algorithm>
#include <cctype>
#include <string>
#include <vector>
#include "keys.h"
#include "util.h"

struct Skill {
    std::string name;        // as written in the list, e.g. "Frost Nova"
    std::string keyName;     // the keys as text, e.g. "1, 2, 3". "" = no key: it's only reported
    std::vector<WORD> keys;  // the keys it may use, in the order to try them
    bool enabled = true;  // a line starting with "(off)" is switched off
    int tier = 0;         // its priority: 1 = rez, 2 = high, 3 = medium, 4 = low. 0 = none: it isn't reacted to
    std::string simple;   // the name boiled down for matching, e.g. "frostnova"
    int line = -1;        // which line of the file it's on
};

// ---------------------------------------------------------------- priority tiers
// A skill is only reacted to once it has a tier. When several foes use listed skills at the same
// moment, the highest tier is answered first. Each tier holds a few skills at most, so the list
// stays a short, deliberate choice. The top tier, Rez, is for resurrection skills only and holds
// just two (the window and app.h see to the "resurrection skills only").
const int kTierCount = 4;
const int kTierRez = 1;
const int kMostActive = 17;  // every tier full: 2 + 5 + 5 + 5

// The most skills a tier can hold.
int TierSize(int tier) {
    return tier == kTierRez ? 2 : 5;
}

// "Rez", "High", "Medium" or "Low" ("" for no tier).
const char* TierName(int tier) {
    static const char* names[] = {"", "Rez", "High", "Medium", "Low"};
    return tier >= 1 && tier <= kTierCount ? names[tier] : "";
}

struct SkillList {
    std::string path;                // the list file
    std::vector<std::string> lines;  // every line of the file, notes included
    std::vector<Skill> skills;
    FILETIME time = {};              // the file's time when we last read or wrote it
    bool utf8Mark = false;           // the file starts with the invisible "this is UTF-8" mark
};

// ---------------------------------------------------------------- matching names

// Boils text down so small reading mistakes don't matter: only letters and numbers, all lowercase,
// and characters that look alike when read from a screen (1 l i I |, 0 O, 5 S, 8 B) made the same.
std::string Simplify(const std::string& text) {
    std::string out;
    for (unsigned char c : text) {
        if (c >= 0x80 || !isalnum(c)) continue;
        c = (unsigned char)tolower(c);
        if (c == '1' || c == 'i') c = 'l';
        else if (c == '0') c = 'o';
        else if (c == '5') c = 's';
        else if (c == '8') c = 'b';
        out += (char)c;
    }
    return out;
}

// The fewest letters that must be changed, added or removed for `name` to appear somewhere in `text`.
// 0 means it's there exactly. ("Edit distance", searching anywhere in the text.)
int Distance(const std::string& name, const std::string& text) {
    std::vector<int> previous(text.size() + 1, 0), current(text.size() + 1);
    for (size_t i = 1; i <= name.size(); i++) {
        current[0] = (int)i;
        for (size_t j = 1; j <= text.size(); j++) {
            int change = name[i - 1] == text[j - 1] ? 0 : 1;
            current[j] = std::min({previous[j] + 1, current[j - 1] + 1, previous[j - 1] + change});
        }
        std::swap(previous, current);
    }
    return *std::min_element(previous.begin(), previous.end());
}

// How many mistakes a name may have and still count: none for short names, 1 per 6 letters.
int AllowedMistakes(const std::string& simpleName) {
    return (int)simpleName.size() / 6;
}

// Which switched-on skill appears in the text, or -1 for none. Longer names win,
// so "Greater Fireball" beats "Fireball" when the text says "Greater Fireball".
int FindSkill(const SkillList& list, const std::string& text) {
    std::string simpleText = Simplify(text);
    int best = -1;
    for (int i = 0; i < (int)list.skills.size(); i++) {
        const Skill& s = list.skills[i];
        if (!s.enabled || s.simple.empty()) continue;
        if (Distance(s.simple, simpleText) > AllowedMistakes(s.simple)) continue;
        if (best < 0 || s.simple.size() > list.skills[best].simple.size()) best = i;
    }
    return best;
}

// ---------------------------------------------------------------- reading the list

// Turns one line of a list into a skill. Accepts "Fireball = 1", "Fireball, 1", "Fireball: 1",
// "Fireball<tab>1" or just "Fireball", and ignores bullets or numbers in front ("- ", "3. ").
// Returns false for blank lines and notes (lines starting with # or ;).
bool ParseSkillLine(std::string line, Skill& skill) {
    line = Trim(line);
    if (line.empty() || line[0] == '#' || line[0] == ';') return false;
    skill = Skill();
    // "(off)" and a tier, "(rez)", "(high)", "(medium)" or "(low)", may stand in front, in either order.
    for (bool again = true; again;) {
        again = false;
        if (Upper(line.substr(0, 5)) == "(OFF)") {
            skill.enabled = false;
            line = Trim(line.substr(5));
            again = true;
        }
        for (int tier = 1; tier <= kTierCount; tier++) {
            std::string mark = "(" + Upper(TierName(tier)) + ")";
            if (Upper(line.substr(0, mark.size())) != mark) continue;
            skill.tier = tier;
            line = Trim(line.substr(mark.size()));
            again = true;
        }
    }
    // Drop a bullet or number in front, as pasted lists often have.
    if (line.rfind("\xE2\x80\xA2", 0) == 0) line = Trim(line.substr(3));  // the "•" bullet
    else if (!line.empty() && (line[0] == '-' || line[0] == '*')) line = Trim(line.substr(1));
    size_t digits = line.find_first_not_of("0123456789");
    if (digits > 0 && digits != std::string::npos && (line[digits] == '.' || line[digits] == ')'))
        line = Trim(line.substr(digits + 1));

    std::string name = line;
    size_t equals = line.rfind('=');
    if (equals != std::string::npos) {  // "name = 1, 2, 3": the keys must be real key names
        name = Trim(line.substr(0, equals));
        std::string keys = Trim(line.substr(equals + 1));
        if (!keys.empty()) skill.keys = ParseKeyList(keys);  // (warns about any that aren't keys)
    } else if (line.find('\t') != std::string::npos) {  // a table pasted from a web page: use the first column
        name = Trim(line.substr(0, line.find('\t')));
    } else {
        // "name, 1, 2" or "name: 1": split at the first comma or colon that has only key names
        // after it. "Soul Rend: Overload" stays a name, because "Overload" isn't a key.
        for (size_t split = line.find_first_of(",:"); split != std::string::npos;
             split = line.find_first_of(",:", split + 1)) {
            std::vector<WORD> keys;
            if (TryParseKeyList(line.substr(split + 1), keys)) {
                name = Trim(line.substr(0, split));
                skill.keys = keys;
                break;
            }
        }
    }
    skill.keyName = KeyListName(skill.keys);
    if (name.size() >= 2 && name.front() == '"' && name.back() == '"') name = name.substr(1, name.size() - 2);
    skill.name = Trim(name);
    skill.simple = Simplify(skill.name);
    return !skill.simple.empty();
}

// Splits text into lines. Handles the invisible marks some editors put at the start of a file.
std::vector<std::string> SplitLines(std::string text, bool* utf8Mark = nullptr) {
    if (utf8Mark) *utf8Mark = false;
    if (text.size() >= 2 && (unsigned char)text[0] == 0xFF && (unsigned char)text[1] == 0xFE) {
        // Saved as "Unicode" (UTF-16): convert it
        text = ToUtf8((const wchar_t*)(text.data() + 2), (int)(text.size() - 2) / 2);
    } else if (text.rfind("\xEF\xBB\xBF", 0) == 0) {
        text.erase(0, 3);
        if (utf8Mark) *utf8Mark = true;
    }
    std::vector<std::string> lines;
    size_t start = 0;
    while (start <= text.size()) {
        size_t end = text.find('\n', start);
        if (end == std::string::npos) end = text.size();
        std::string line = text.substr(start, end - start);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        lines.push_back(line);
        start = end + 1;
    }
    while (!lines.empty() && lines.back().empty()) lines.pop_back();
    return lines;
}

std::string ReadWholeFile(const std::string& path) {
    std::string text;
    FILE* file = fopen(path.c_str(), "rb");
    if (!file) return text;
    char chunk[4096];
    size_t got;
    while ((got = fread(chunk, 1, sizeof chunk, file)) > 0) text.append(chunk, got);
    fclose(file);
    return text;
}

std::string SkillLine(const Skill& s);

// How many skills on the list are in this tier.
int TierUsed(const SkillList& list, int tier) {
    int used = 0;
    for (const Skill& s : list.skills) used += s.tier == tier ? 1 : 0;
    return used;
}

void FindSkillsInLines(SkillList& list) {
    list.skills.clear();
    int used[kTierCount + 1] = {};
    for (int i = 0; i < (int)list.lines.size(); i++) {
        Skill skill;
        if (!ParseSkillLine(list.lines[i], skill)) continue;
        skill.line = i;
        // A tier that's already full (the file was edited by hand): the extra skill gets no tier.
        if (skill.tier > 0 && ++used[skill.tier] > TierSize(skill.tier)) {
            skill.tier = 0;
            list.lines[i] = SkillLine(skill);
        }
        list.skills.push_back(skill);
    }
}

void LoadSkillList(SkillList& list) {
    list.lines = SplitLines(ReadWholeFile(list.path), &list.utf8Mark);
    FindSkillsInLines(list);
    list.time = LastWriteTime(list.path);
}

// ---------------------------------------------------------------- writing the list

const char* kSkillListNotes[] = {
    "# PixelSpike skill list",
    "# When a foe near you uses a skill on this list, PixelSpike targets that foe and presses",
    "# the skill's key. Skills that aren't listed are ignored.",
    "#",
    "# One skill per line:   (tier) Foe's skill = key   or several keys:   (tier) Foe's skill = 1, 2, 3",
    "# The tier is the skill's priority: (rez), (high), (medium) or (low). When several foes use",
    "# listed skills at once, the highest tier is answered first. (rez) comes before everything, is",
    "# for resurrection skills only and holds 2 skills. The other tiers hold 5 skills each. A skill",
    "# without a tier is not reacted to.",
    "# The keys are your own skill bar keys. With several keys, PixelSpike uses the first one",
    "# whose skill is recharged.",
    "# A skill with just a name (no key) is shown in the log, but nothing is pressed.",
    "# Put (off) in front of a line to switch that skill off without deleting it.",
    "# Lines starting with # are notes. Save this file and PixelSpike picks up the changes.",
    "#",
    "# For example:",
    "#   (rez) Resurrection Signet = 1",
    "#   (high) Backfire = 1, 2",
    "#   (medium) Meteor Shower = 2",
    "#   (off) (low) Healing Breeze = 3",
    "",
};

std::string SkillLine(const Skill& s) {
    std::string line = s.enabled ? "" : "(off) ";
    static const char* marks[] = {"", "(rez) ", "(high) ", "(medium) ", "(low) "};
    if (s.tier >= 1 && s.tier <= kTierCount) line += marks[s.tier];
    line += s.name;
    if (!s.keyName.empty()) line += " = " + s.keyName;
    return line;
}

bool SaveSkillList(SkillList& list) {
    if (list.lines.empty())
        for (const char* note : kSkillListNotes) list.lines.push_back(note);
    FILE* file = fopen(list.path.c_str(), "wb");
    if (!file) return false;
    if (list.utf8Mark) fputs("\xEF\xBB\xBF", file);
    for (const std::string& line : list.lines) {
        fputs(line.c_str(), file);
        fputs("\r\n", file);
    }
    bool ok = fclose(file) == 0;
    FindSkillsInLines(list);
    list.time = LastWriteTime(list.path);  // our own change shouldn't look like someone edited it
    return ok;
}

// Writes a changed skill back to its line in the file. (It takes a copy of the skill, because
// saving rebuilds the list and any reference into the old list would stop being valid.)
void SaveSkill(SkillList& list, const Skill skill) {
    if (skill.line < 0 || skill.line >= (int)list.lines.size()) return;
    list.lines[skill.line] = SkillLine(skill);
    SaveSkillList(list);
}

void DeleteSkill(SkillList& list, int index) {
    int line = list.skills[index].line;
    list.lines.erase(list.lines.begin() + line);
    SaveSkillList(list);
}

// The next three change several skills at once (`rows` are places in list.skills) and save once.

void SetSkillKeys(SkillList& list, const std::vector<int>& rows, const std::vector<WORD>& keys) {
    for (int row : rows) {
        if (row < 0 || row >= (int)list.skills.size()) continue;
        Skill& s = list.skills[row];
        s.keys = keys;
        s.keyName = KeyListName(keys);
        if (s.line >= 0 && s.line < (int)list.lines.size()) list.lines[s.line] = SkillLine(s);
    }
    SaveSkillList(list);
}

void SetSkillsEnabled(SkillList& list, const std::vector<int>& rows, bool enabled) {
    for (int row : rows) {
        if (row < 0 || row >= (int)list.skills.size()) continue;
        Skill& s = list.skills[row];
        s.enabled = enabled;
        if (s.line >= 0 && s.line < (int)list.lines.size()) list.lines[s.line] = SkillLine(s);
    }
    SaveSkillList(list);
}

void DeleteSkills(SkillList& list, const std::vector<int>& rows) {
    std::vector<int> lines;
    for (int row : rows)
        if (row >= 0 && row < (int)list.skills.size()) lines.push_back(list.skills[row].line);
    std::sort(lines.rbegin(), lines.rend());  // from the bottom up, so the line numbers above stay right
    for (int line : lines)
        if (line >= 0 && line < (int)list.lines.size()) list.lines.erase(list.lines.begin() + line);
    SaveSkillList(list);
}

// Adds the skills found in some text (a pasted or loaded list) to the skill list. A skill that's
// already on the list gets the new key, if the text gives one.
void ImportSkills(SkillList& list, const std::string& text, int& added, int& updated) {
    added = updated = 0;
    if (list.lines.empty())
        for (const char* note : kSkillListNotes) list.lines.push_back(note);
    for (const std::string& line : SplitLines(text)) {
        Skill incoming;
        if (!ParseSkillLine(line, incoming)) continue;
        bool found = false;
        for (Skill& existing : list.skills) {
            if (existing.simple != incoming.simple) continue;
            found = true;
            if (!incoming.keys.empty() && incoming.keys != existing.keys) {
                existing.keys = incoming.keys;
                existing.keyName = incoming.keyName;
                list.lines[existing.line] = SkillLine(existing);
                updated++;
            }
            break;
        }
        if (!found) {
            if (incoming.tier > 0 && TierUsed(list, incoming.tier) >= TierSize(incoming.tier)) incoming.tier = 0;  // that tier is full
            incoming.line = (int)list.lines.size();
            list.lines.push_back(SkillLine(incoming));
            list.skills.push_back(incoming);
            added++;
        }
    }
    SaveSkillList(list);
}

// Puts skills into a priority tier (1 = rez, 2 = high, 3 = medium, 4 = low), or takes their tier
// away (0). A tier holds TierSize skills at most: the selected skills fill the free places from the
// top of the selection, and the rest keep the tier they had. Returns how many didn't fit.
int SetSkillsTier(SkillList& list, const std::vector<int>& rows, int tier) {
    int room = tier > 0 ? TierSize(tier) - TierUsed(list, tier) : (int)rows.size();
    int leftOut = 0;
    for (int row : rows) {
        if (row < 0 || row >= (int)list.skills.size()) continue;
        Skill& s = list.skills[row];
        if (s.tier == tier) continue;
        if (tier > 0 && room <= 0) {
            leftOut++;
            continue;
        }
        room--;
        s.tier = tier;
        if (s.line >= 0 && s.line < (int)list.lines.size()) list.lines[s.line] = SkillLine(s);
    }
    SaveSkillList(list);
    return leftOut;
}
