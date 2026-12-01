// encyclopedia.h - the Top 20 meta skill encyclopedia: loading the CSV, what the numbers in
// the skill data mean, the words shown for a skill, and searching. (The Encyclopedia tab
// itself is drawn in window.h.)
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include "skilldb.h"
#include "util.h"

// The numbers are the ones the gw-skilldata project uses (its SkillType list).
const char* SkillTypeName(int type) {
    static const char* names[] = {
        "",               "Skill",          "Bow Attack",      "Melee Attack",   "Axe Attack",
        "Lead Attack",    "Off-Hand Attack", "Dual Attack",    "Hammer Attack",  "Scythe Attack",
        "Sword Attack",   "Pet Attack",     "Spear Attack",    "Chant",          "Echo",
        "Form",           "Glyph",          "Preparation",     "Binding Ritual", "Nature Ritual",
        "Shout",          "Signet",         "Spell",           "Enchantment Spell", "Hex Spell",
        "Item Spell",     "Ward Spell",     "Weapon Spell",    "Well Spell",     "Stance",
        "Trap",           "Ranged Attack",  "Ebon Vanguard Ritual", "Flash Enchantment Spell"};
    return type >= 1 && type <= 33 ? names[type] : "";
}
const int kSkillTypeCount = 33;

// Attacks have no cast time of their own: they take as long as a swing or shot of the weapon.
bool IsAttackType(int type) {
    return (type >= 2 && type <= 12) || type == 31;
}

// The Encyclopedia's type choice groups the 33 skill types into a few kinds:
//   Spells   every kind of spell (hex, enchantment, item, ward, weapon, well, flash enchantment)
//   Attacks  every kind of attack
//   Signets, Glyphs
//   Other    shouts and stances (they can't be interrupted)
//   Skills   everything else that takes time to use: plain skills, chants, echoes, forms,
//            preparations, rituals and traps
enum SkillGroup { GroupAll = 0, GroupSpells, GroupAttacks, GroupSignets, GroupGlyphs, GroupSkills, GroupOther, kSkillGroupCount };

const char* SkillGroupName(int group) {
    static const char* names[] = {"All types", "Spells", "Attacks", "Signets", "Glyphs", "Skills", "Other"};
    return group >= 0 && group < kSkillGroupCount ? names[group] : "";
}

// Which group a skill type belongs to (GroupAll = the type isn't known, so it fits no group).
int SkillGroupOf(int type) {
    if (type < 1 || type > kSkillTypeCount) return GroupAll;
    if (IsAttackType(type)) return GroupAttacks;
    if ((type >= 22 && type <= 28) || type == 33) return GroupSpells;
    if (type == 21) return GroupSignets;
    if (type == 16) return GroupGlyphs;
    if (type == 20 || type == 29) return GroupOther;  // shouts and stances
    return GroupSkills;
}

// 0 to 44 are the professions' attributes. 101 means "no attribute", and 102 to 109 are the
// titles some skills grow with.
const char* AttributeName(int attribute) {
    static const char* names[] = {
        "Fast Casting",    "Illusion Magic",    "Domination Magic",  "Inspiration Magic", "Blood Magic",
        "Death Magic",     "Soul Reaping",      "Curses",            "Air Magic",         "Earth Magic",
        "Fire Magic",      "Water Magic",       "Energy Storage",    "Healing Prayers",   "Smiting Prayers",
        "Protection Prayers", "Divine Favor",   "Strength",          "Axe Mastery",       "Hammer Mastery",
        "Swordsmanship",   "Tactics",           "Beast Mastery",     "Expertise",         "Wilderness Survival",
        "Marksmanship",    "",                  "",                  "",                  "Dagger Mastery",
        "Deadly Arts",     "Shadow Arts",       "Communing",         "Restoration Magic", "Channeling Magic",
        "Critical Strikes", "Spawning Power",   "Spear Mastery",     "Command",           "Motivation",
        "Leadership",      "Scythe Mastery",    "Wind Prayers",      "Earth Prayers",     "Mysticism"};
    static const char* titles[] = {"Sunspear rank",  "Lightbringer rank", "Luxon rank",         "Kurzick rank",
                                   "Asura rank",     "Deldrimor rank",    "Ebon Vanguard rank", "Norn rank"};
    if (attribute >= 0 && attribute <= 44) return names[attribute];
    if (attribute >= 102 && attribute <= 109) return titles[attribute - 102];
    return "";
}

const char* CampaignName(int campaign) {
    static const char* names[] = {"Core", "Prophecies", "Factions", "Nightfall", "Eye of the North"};
    return campaign >= 0 && campaign <= 4 ? names[campaign] : "";
}

int ProfessionFromName(const std::string& name) {
    std::string u = Upper(Trim(name));
    for (int p = 1; p <= 10; p++)
        if (u == Upper(ProfessionName(p))) return p;
    return -1;
}

// "20" -> "20", "0.25" -> "¼", "1.5" -> "1½"
std::string SecondsText(float seconds) {
    int whole = (int)seconds;
    float part = seconds - whole;
    std::string fraction;
    if (std::fabs(part - 0.25f) < 0.01f) fraction = "\xC2\xBC";       // ¼
    else if (std::fabs(part - 0.5f) < 0.01f) fraction = "\xC2\xBD";   // ½
    else if (std::fabs(part - 0.75f) < 0.01f) fraction = "\xC2\xBE";  // ¾
    return (whole > 0 || fraction.empty() ? std::to_string(whole) : "") + fraction;
}

const char* const kDot = "  \xC2\xB7  ";  // a small dot between facts

// One row from data\top20_skills.csv, linked to SkillDB by skill_id.
struct TopSkillEntry {
    int profession = -1;       // 1..10
    int rank = 0;              // 1..20
    std::string skillName;
    int skillId = 0;
    int buildsUsing = 0;
    int professionBuilds = 0;
    std::string pctText;
    int matchesSeen = 0;
    int dbIndex = -1;          // place in SkillDB::skills (-1 if not in skills.txt)
};

// Splits one CSV line, handling "..." quotes and "" escaped quotes.
std::vector<std::string> ParseCsvLine(const std::string& line) {
    std::vector<std::string> fields;
    std::string cur;
    bool inQuotes = false;
    for (size_t i = 0; i < line.size(); i++) {
        char c = line[i];
        if (inQuotes) {
            if (c == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    cur += '"';
                    i++;
                } else {
                    inQuotes = false;
                }
            } else {
                cur += c;
            }
        } else if (c == '"') {
            inQuotes = true;
        } else if (c == ',') {
            fields.push_back(cur);
            cur.clear();
        } else {
            cur += c;
        }
    }
    fields.push_back(cur);
    return fields;
}

bool LoadTopSkills(const std::string& csvPath, const SkillDB& db, std::vector<TopSkillEntry>& out) {
    out.clear();
    FILE* file = fopen(csvPath.c_str(), "rb");
    if (!file) return false;
    char buf[4096];
    bool first = true;
    while (fgets(buf, sizeof buf, file)) {
        std::string line = buf;
        while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
        if (line.empty()) continue;
        if (first) {
            first = false;
            if (line.rfind("\xEF\xBB\xBF", 0) == 0) line.erase(0, 3);
            if (Upper(line).rfind("PROFESSION,", 0) == 0) continue;  // header row
        }
        std::vector<std::string> cols = ParseCsvLine(line);
        if (cols.size() < 8) continue;
        TopSkillEntry e;
        e.profession = ProfessionFromName(cols[0]);
        e.rank = atoi(cols[1].c_str());
        e.skillName = Trim(cols[2]);
        e.skillId = atoi(cols[3].c_str());
        e.buildsUsing = atoi(cols[4].c_str());
        e.professionBuilds = atoi(cols[5].c_str());
        e.pctText = Trim(cols[6]);
        e.matchesSeen = atoi(cols[7].c_str());
        auto found = db.byId.find(e.skillId);
        if (found != db.byId.end()) e.dbIndex = found->second;
        out.push_back(e);
    }
    fclose(file);
    return !out.empty();
}

// "Rank #2 Warrior  ·  84.0% of builds (474/564)  ·  259 matches"
std::string SkillMetaLine(const TopSkillEntry& e) {
    return "Rank #" + std::to_string(e.rank) + " " + ProfessionName(e.profession) + kDot + e.pctText + "% of builds (" +
           std::to_string(e.buildsUsing) + "/" + std::to_string(e.professionBuilds) + ")" + kDot +
           std::to_string(e.matchesSeen) + " matches";
}

// "Elite Hex Spell  ·  Mesmer  ·  Domination Magic  ·  Prophecies"
std::string SkillKindLine(const SkillInfo& s) {
    if (s.type < 0) return "Not in the skill data (it only has a name and an icon).";
    std::string line = s.elite ? "Elite " : "";
    line += SkillTypeName(s.type);
    line += std::string(kDot) + ProfessionName(s.profession);
    if (*AttributeName(s.attribute)) line += std::string(kDot) + AttributeName(s.attribute);
    if (*CampaignName(s.campaign)) line += std::string(kDot) + CampaignName(s.campaign);
    if (s.pvp) line += std::string(kDot) + "PvP version";
    return line;
}

// "15 energy  ·  3 s cast  ·  20 s recharge"
std::string SkillCostLine(const SkillInfo& s) {
    if (s.type < 0) return "";
    std::vector<std::string> parts;
    if (s.energy > 0) parts.push_back(std::to_string(s.energy) + " energy");
    if (s.adrenaline > 0) parts.push_back(std::to_string(s.adrenaline) + " adrenaline");
    if (s.sacrifice > 0) parts.push_back(std::to_string(s.sacrifice) + "% health sacrifice");
    if (s.overcast > 0) parts.push_back(std::to_string(s.overcast) + " overcast");
    if (s.upkeep < 0) parts.push_back("1 energy pip upkeep");
    if (s.cast > 0) parts.push_back(SecondsText(s.cast) + " s cast");
    else if (s.cast == 0 && !IsAttackType(s.type)) parts.push_back("instant");
    if (s.recharge > 0) parts.push_back(SecondsText(s.recharge) + " s recharge");
    std::string line;
    for (const std::string& part : parts) line += (line.empty() ? "" : kDot) + part;
    return line;
}

// Everything about a Top 20 entry that the search box looks through, in capitals.
std::string TopSkillSearchText(const TopSkillEntry& e, const SkillDB& db) {
    std::string text = e.skillName + " " + ProfessionName(e.profession);
    if (e.dbIndex >= 0 && e.dbIndex < (int)db.skills.size()) {
        const SkillInfo& s = db.skills[e.dbIndex];
        if (s.type >= 0) {
            text += std::string(" | ") + (s.elite ? "ELITE " : "") + SkillTypeName(s.type) + " " +
                    AttributeName(s.attribute) + " " + CampaignName(s.campaign) + " " + s.description;
        }
    }
    return Upper(text);
}

// The Encyclopedia's columns, which it can be sorted by.
enum BookColumn { BookColSkill = 0, BookColRank, BookColProfession, BookColUsed, kBookColumnCount };

// What the Encyclopedia tab is showing.
struct BookFilter {
    std::string search;    // every word typed must be somewhere in the skill
    int profession = -2;   // -2 = all, 1 to 10 = profession
    int group = GroupAll;  // GroupAll, or one SkillGroup
    int sortColumn = -1;   // -1 = the usual order (see below), or a BookColumn
    bool sortDown = false; // the other way round: Z to A, biggest first
};

// The Top 20 entries that fit the filter.
// In the usual order they stay as the CSV has them (profession, then rank 1 to 20); while
// searching, skills whose name starts with what was typed come first, then names containing it,
// then the rest. Clicking a column's header sorts by that column instead.
std::vector<int> FindBookSkills(const std::vector<TopSkillEntry>& entries, const SkillDB& db,
                                const std::vector<std::string>& searchTexts, const BookFilter& filter) {
    std::string typed = Upper(Trim(filter.search));
    std::vector<std::string> words;
    for (size_t start = 0; start < typed.size();) {
        size_t end = typed.find(' ', start);
        if (end == std::string::npos) end = typed.size();
        if (end > start) words.push_back(typed.substr(start, end - start));
        start = end + 1;
    }
    std::vector<int> groups[3];
    for (int i = 0; i < (int)entries.size() && i < (int)searchTexts.size(); i++) {
        const TopSkillEntry& e = entries[i];
        if (filter.profession != -2 && e.profession != filter.profession) continue;
        if (filter.group != GroupAll) {
            int skillType = (e.dbIndex >= 0 && e.dbIndex < (int)db.skills.size()) ? db.skills[e.dbIndex].type : -1;
            if (SkillGroupOf(skillType) != filter.group) continue;
        }
        bool fits = true;
        for (const std::string& word : words) fits = fits && searchTexts[i].find(word) != std::string::npos;
        if (!fits) continue;
        if (typed.empty()) {
            groups[0].push_back(i);
        } else {
            size_t at = Upper(e.skillName).find(typed);
            groups[at == 0 ? 0 : at != std::string::npos ? 1 : 2].push_back(i);
        }
    }
    std::vector<int> result;
    for (auto& group : groups) {
        if (!typed.empty()) {
            std::sort(group.begin(), group.end(), [&](int a, int b) {
                if (entries[a].rank != entries[b].rank) return entries[a].rank < entries[b].rank;
                return entries[a].skillName < entries[b].skillName;
            });
        }
        result.insert(result.end(), group.begin(), group.end());
    }
    if (filter.sortColumn < 0) return result;

    // Sorted by a column. Rows that are equal there keep the order: profession, rank, name.
    auto compare = [&](int a, int b) {
        const TopSkillEntry& x = entries[a];
        const TopSkillEntry& y = entries[b];
        switch (filter.sortColumn) {
        case BookColSkill: {
            std::string nameX = Upper(x.skillName), nameY = Upper(y.skillName);
            return nameX < nameY ? -1 : nameX > nameY ? 1 : 0;
        }
        case BookColRank:
            return x.rank - y.rank;
        case BookColProfession: {
            std::string nameX = ProfessionName(x.profession), nameY = ProfessionName(y.profession);
            return nameX < nameY ? -1 : nameX > nameY ? 1 : 0;
        }
        case BookColUsed: {
            double pctX = atof(x.pctText.c_str()), pctY = atof(y.pctText.c_str());
            return pctX < pctY ? -1 : pctX > pctY ? 1 : 0;
        }
        }
        return 0;
    };
    std::stable_sort(result.begin(), result.end(), [&](int a, int b) {
        int order = compare(a, b);
        if (order != 0) return filter.sortDown ? order > 0 : order < 0;
        if (entries[a].profession != entries[b].profession) return entries[a].profession < entries[b].profession;
        if (entries[a].rank != entries[b].rank) return entries[a].rank < entries[b].rank;
        return entries[a].skillName < entries[b].skillName;
    });
    return result;
}