// reactions.h - the part that decides what to press.
//
// Each time around the main loop it looks at the newest GameState (see game_reader.h):
//   0. Is a flag lying on the ground right by you (Settings: Pick up)? Then that comes first.
//   1. Is a foe near you using a skill that's ticked on your list and has a priority tier?
//      With several at once, the highest tier wins.
//   2. Which of that skill's keys is recharged on your skill bar?
//   3. If that foe isn't your target, press the next-foe key until it is.
//   4. Press the key, once the random delay for this use of the skill is over (see Plan).
// Each use of a skill is reacted to once.
#pragma once
#include <algorithm>
#include <random>
#include <unordered_map>
#include "app.h"

const DWORD kNextFoeWaitMs = 150;    // how long to wait for the target to change after a next-foe press
const DWORD kSameKeyGapMs = 1000;    // a key just pressed isn't pressed again this soon
const int kMostNextFoePresses = 16;

// Key presses go through this, so the tests can catch them instead of really pressing.
void (*g_pressKey)(WORD key, int holdMs) = PressKey;
void (*g_tapKey)(WORD key, int holdMs) = TapKey;  // (picking up a flag: a press that doesn't wait)
bool (*g_keyDown)(WORD key) = IsDown;              // (the tests fake these too)

// Getting to a foe that isn't your target yet.
struct Chase {
    bool active = false;
    uint32_t foe = 0;       // who we want as the target
    int skill = 0;          // what it's using
    int presses = 0;        // next-foe presses so far
    DWORD lastPress = 0;
    uint32_t targetAtPress = 0;
};

// What was decided about one use of a listed skill by a foe, the moment it was first seen.
// So that answers don't always land at the same point of a skill:
//   - each one waits a random time first (between DelayMin and DelayMax milliseconds). The wait
//     doesn't look at how long the skill takes, so a short skill can end before it's over;
//   - a share of them (MissPercent) is pressed too late on purpose: the foe is targeted as
//     usual, but the key is only pressed once the skill has ended. Rez skills are never missed.
struct Plan {
    int skill = 0;
    DWORD since = 0;      // when this use was first seen
    DWORD pressAt = 0;    // when to answer: `since` plus the random wait
    bool miss = false;    // answer it too late, on purpose
    bool armed = false;   // (for a miss) the foe was targeted: press as soon as its skill has ended
    bool waiting = false; // the foe is targeted and its answer is waiting for the delay to be over
};

// Picking up a flag (see "picking up flags" further down).
enum class GrabStep { None, Selecting, PickingUp, Retargeting };
struct FlagGrab {
    GrabStep step = GrabStep::None;
    uint32_t flag = 0, item = 0;  // the flag being picked up: its agent id and its item number
    uint32_t foeBefore = 0;       // the foe you had targeted, to target again afterwards (0 = none)
    int presses = 0;              // key presses in this step
    DWORD started = 0, lastPress = 0, goneSince = 0;
    uint32_t targetAtPress = 0;
    uint32_t heldBefore = 0;      // what you carried last time around (an item number, 0 = nothing)
    uint32_t dropped = 0;         // a flag you dropped yourself (its item number): left alone for now
    bool droppedSeen = false;     // ...and it has been seen on the ground since
    DWORD droppedAt = 0;
    DWORD dropKeyAt = 0;          // when F3 was last seen held down (0 = not yet)
    std::unordered_map<uint32_t, DWORD> restUntil;  // a flag it couldn't get (item number) -> left alone until then
};

struct Reactor {
    std::unordered_map<uint32_t, int> handled;  // foe -> the skill use we've already dealt with
    std::unordered_map<WORD, DWORD> pressedAt;  // key -> when we last pressed it
    std::unordered_map<uint32_t, Plan> plans;   // foe -> what was decided about the skill it's using
    std::vector<uint32_t> endedWaiting;         // foes whose skill ended this time around while its answer waited
    Chase chase;
    FlagGrab grab;          // picking up a flag
    std::string doing;  // what it's in the middle of, for the window ("" = nothing)
    std::mt19937 dice{std::random_device{}()};
};

// Works out which skills are on your list: skill id -> place on the list. A skill's PvP version
// has its own id but the same name, so both ids lead to the same line of the list.
void FindListedSkills(App& app) {
    app.listed.clear();
    for (int i = 0; i < (int)app.skills.skills.size(); i++)
        for (int j = 0; j < (int)app.skillDB.skills.size(); j++)
            if (app.dbSimple[j] == app.skills.skills[i].simple) app.listed[app.skillDB.skills[j].id] = i;
    app.listChanged = false;
}

// The place on your list of the skill with this id, if it's reacted to (ticked, and in a
// priority tier), or -1.
int ListedSkill(const App& app, int skillId) {
    auto found = app.listed.find(skillId);
    if (found == app.listed.end() || found->second >= (int)app.skills.skills.size()) return -1;
    const Skill& s = app.skills.skills[found->second];
    return s.enabled && s.tier > 0 ? found->second : -1;
}

// The priority tier of the skill with this id (1 = rez, 2 = high ... 4 = low), or 0 if it isn't reacted to.
int TierOfSkill(const App& app, int skillId) {
    int place = ListedSkill(app, skillId);
    return place < 0 ? 0 : app.skills.skills[place].tier;
}

// The first of these keys whose skill is recharged (0 = none). `why` says what was skipped.
WORD FirstReadyKey(const App& app, const Reactor& r, const std::vector<WORD>& keys, DWORD now, std::string& why) {
    why.clear();
    for (WORD key : keys) {
        std::string reason;
        auto pressed = r.pressedAt.find(key);
        int slot = SlotOfKey(app.settings, key);
        if (pressed != r.pressedAt.end() && now - pressed->second < kSameKeyGapMs) reason = "just pressed";
        else if (slot >= 0 && app.game.haveBar && app.game.bar[slot].skill == 0) reason = "empty slot";
        else if (slot >= 0 && app.game.haveBar && app.game.bar[slot].recharging) reason = "recharging";
        if (reason.empty()) return key;
        why += (why.empty() ? "" : ", ") + KeyName(key) + " " + reason;
    }
    return 0;
}

// "1 (Power Spike)" for a skill bar key, or just the key's name.
std::string KeyAndSkill(const App& app, WORD key) {
    int slot = SlotOfKey(app.settings, key);
    if (slot < 0 || !app.game.haveBar || app.game.bar[slot].skill == 0) return KeyName(key);
    return KeyName(key) + " (" + SkillName(app, app.game.bar[slot].skill) + ")";
}

const Foe* FindFoe(const GameState& game, uint32_t id) {
    for (const Foe& foe : game.foes)
        if (foe.id == id) return &foe;
    return nullptr;
}

// The random wait before an answer, in milliseconds: somewhere between DelayMin and DelayMax,
// more often near the middle than at the ends (the average of two throws of the dice).
int RandomDelay(const Settings& settings, std::mt19937& dice) {
    int low = std::min(settings.delayMin, settings.delayMax), high = std::max(settings.delayMin, settings.delayMax);
    if (high <= 0) return 0;
    std::uniform_int_distribution<int> roll(low, high);
    return (roll(dice) + roll(dice)) / 2;
}

// Presses the answer to a skill that has just ended: a miss on purpose.
void PressLate(App& app, Reactor& r, int skillId, DWORD now) {
    int place = ListedSkill(app, skillId);
    if (place < 0) return;
    const Skill& listed = app.skills.skills[place];
    std::string why;
    WORD key = FirstReadyKey(app, r, listed.keys, now, why);
    if (!key) return;
    g_pressKey(key, app.settings.holdMs);
    r.pressedAt[key] = now;
    app.stats.lateOnPurpose++;
    Log("%s: pressed %s too late, on purpose.", listed.name.c_str(), KeyAndSkill(app, key).c_str());
}

// Keeps the plans up to date: a skill use that has ended is forgotten (after its late press, if
// it was a miss on purpose and the foe is still there), and every listed skill a foe has just
// started gets its plan.
void UpdatePlans(App& app, Reactor& r, DWORD now) {
    r.endedWaiting.clear();
    for (auto it = r.plans.begin(); it != r.plans.end();) {
        const Foe* foe = FindFoe(app.game, it->first);
        if (foe && foe->skill == it->second.skill) {
            ++it;
            continue;
        }
        if (it->second.armed && foe) PressLate(app, r, it->second.skill, now);
        if (it->second.waiting) {  // the skill ended while its answer waited for the delay: missed
            r.endedWaiting.push_back(it->first);
            if (!r.chase.active || r.chase.foe != it->first) {  // (a chase says so itself)
                app.stats.missedEnded++;
                Log("%s: it ended during the delay (%lu ms in).", SkillName(app, it->second.skill).c_str(),
                    (unsigned long)(now - it->second.since));
            }
        }
        it = r.plans.erase(it);
    }
    for (const Foe& foe : app.game.foes) {
        if (foe.skill == 0 || r.plans.count(foe.id)) continue;
        int tier = TierOfSkill(app, foe.skill);
        if (tier == 0) continue;
        Plan plan;
        plan.skill = foe.skill;
        plan.since = now;
        plan.pressAt = now + (DWORD)RandomDelay(app.settings, r.dice);
        plan.miss = tier != kTierRez && app.settings.missPercent > 0 &&
                    (int)(r.dice() % 100) < app.settings.missPercent;
        r.plans[foe.id] = plan;
    }
}

// Returns true if foe `a` (using a skill of tier `tierA`) should be chosen over foe `b` (`tierB`):
// the higher tier first. Inside one tier, your target wins, then the nearest foe.
bool BetterFoe(const Foe& a, int tierA, const Foe& b, int tierB) {
    if (tierA != tierB) return tierA < tierB;
    if (a.isTarget != b.isTarget) return a.isTarget;
    return a.distance < b.distance;
}

// Best unhandled foe in range that has a ready key (used for higher-tier chase preemption).
const Foe* FindBestReadyFoe(const App& app, const Reactor& r, DWORD now) {
    const Foe* best = nullptr;
    int bestTier = 0;
    std::string why;
    for (const Foe& foe : app.game.foes) {
        if (foe.skill == 0 || foe.distance > app.settings.range) continue;
        int place = ListedSkill(app, foe.skill);
        if (place < 0 || r.handled.count(foe.id)) continue;
        const Skill& listed = app.skills.skills[place];
        if (listed.keys.empty() || !FirstReadyKey(app, r, listed.keys, now, why)) continue;
        if (!best || BetterFoe(foe, listed.tier, *best, bestTier)) {
            best = &foe;
            bestTier = listed.tier;
        }
    }
    return best;
}

// Presses the answer to a foe's skill. The foe must be your target already.
void Answer(App& app, Reactor& r, const Foe& foe, DWORD now, int nextFoePresses) {
    r.handled[foe.id] = foe.skill;
    int place = ListedSkill(app, foe.skill);
    if (place < 0) return;
    const Skill& listed = app.skills.skills[place];
    std::string why;
    WORD key = FirstReadyKey(app, r, listed.keys, now, why);
    if (!key) {
        app.stats.missedCooldown++;
        Log("%s: nothing pressed (%s).", listed.name.c_str(), why.c_str());
        return;
    }
    g_pressKey(key, app.settings.holdMs);
    r.pressedAt[key] = now;
    app.stats.reacted++;
    std::string how = nextFoePresses > 0 ? " after " + std::to_string(nextFoePresses) + " x " + app.settings.nextFoe.name : "";
    auto plan = r.plans.find(foe.id);
    unsigned long into = plan != r.plans.end() ? (unsigned long)(now - plan->second.since) : 0;
    Log("%s: pressed %s%s, %lu ms in.", listed.name.c_str(), KeyAndSkill(app, key).c_str(), how.c_str(), into);
}

// Answers a foe that is your target, if it's time. Returns false while its random wait isn't
// over yet. A miss on purpose isn't pressed here at all: it's pressed once the skill has ended
// (see UpdatePlans).
bool AnswerWhenDue(App& app, Reactor& r, const Foe& foe, DWORD now, int nextFoePresses) {
    auto plan = r.plans.find(foe.id);
    if (plan != r.plans.end() && plan->second.skill == foe.skill) {
        if (plan->second.miss) {
            plan->second.armed = true;
            r.handled[foe.id] = foe.skill;
            return true;
        }
        if ((int)(now - plan->second.pressAt) < 0) {
            plan->second.waiting = true;
            return false;
        }
    }
    Answer(app, r, foe, now, nextFoePresses);
    return true;
}

void PressNextFoe(App& app, Reactor& r, DWORD now) {
    g_pressKey(app.settings.nextFoe.code, app.settings.holdMs);
    r.chase.presses++;
    r.chase.lastPress = now;
    r.chase.targetAtPress = app.game.target;
}

// ---------------------------------------------------------------- picking up flags
// Settings, Pick up: a flag lying on the ground within the distance you set is picked up by
// itself. PixelSpike selects it with the game's "Item - Nearest" key (then "Item - Next" until
// the flag is selected), presses "Attack/Interact", and afterwards targets the foe you had again
// with the next-foe key. A flag comes before everything else, even a cast you're in the middle of
// (targeting your foe again afterwards gives way to an interrupt, though).
//   - Never while you're carrying something already (a flag is carried instead of your weapon).
//   - A flag you dropped yourself is left alone until you've been out of range of it, so you can
//     drop it and fight where you stand. (One that fell because you died isn't "dropped", and
//     neither is one you dropped with F3: those are picked up again at once.)
// It's done as fast as the game allows: its keys don't wait to come up before PixelSpike looks at
// the game again (g_tapKey), Attack/Interact goes down the moment the flag shows as selected, and
// while a flag is near, the main loop looks at the game every millisecond.
//   - A flag it couldn't get is left alone for a few seconds, so keys are never pressed over and over.
const float kUnitsPerMetre = 39.37f;   // the game's distances are about an inch each
const DWORD kItemKeyWaitMs = 150;      // how long to wait for the target to change after an item key
const DWORD kPickWaitMs = 2500;        // how long picking it up may take
const DWORD kFlagRestMs = 3000;        // a flag it couldn't get is left alone this long
const int kMostItemPresses = 8;
const WORD kDropKey = VK_F3;           // a flag dropped with this key is picked up again at once
const DWORD kDropKeyMs = 1000;         // ...if it leaves your hands this soon after the key was down

float PickRange(const Settings& s) {
    return s.pickHalfMetres * 0.5f * kUnitsPerMetre;
}

const GroundFlag* FindFlag(const GameState& game, uint32_t item) {
    for (const GroundFlag& flag : game.flags)
        if (flag.item == item) return &flag;
    return nullptr;
}

// Every time around the main loop (paused too): notices you dropping a flag.
void WatchFlags(App& app, Reactor& r, DWORD now) {
    FlagGrab& g = r.grab;
    const GameState& game = app.game;
    if (!game.inGame) {
        g.heldBefore = g.dropped = 0;
        return;
    }
    if (g_keyDown(kDropKey)) g.dropKeyAt = now ? now : 1;
    bool withDropKey = g.dropKeyAt && now - g.dropKeyAt <= kDropKeyMs;
    if (g.heldBefore && game.carrying != g.heldBefore && game.alive && !withDropKey) {  // you let go of what you carried
        g.dropped = g.heldBefore;
        g.droppedSeen = false;
        g.droppedAt = now;
    }
    g.heldBefore = game.carrying;
    if (!g.dropped) return;
    const GroundFlag* flag = FindFlag(game, g.dropped);
    if (flag) {
        g.droppedSeen = true;
        if (flag->distance > PickRange(app.settings) + 20) g.dropped = 0;  // you've moved away from it: it counts again
    } else if (g.droppedSeen || now - g.droppedAt > 3000) {
        g.dropped = 0;  // someone took it (or what you let go of wasn't a flag on the ground)
    }
}

void PressGrabKey(App& app, FlagGrab& g, WORD key, DWORD now) {
    g_tapKey(key, app.settings.holdMs);
    g.presses++;
    g.lastPress = now;
    g.targetAtPress = app.game.target;
}

// The flag is done with (picked up or not): next, target the foe you had again, if it's still there.
void EndGrab(App& app, FlagGrab& g) {
    g.step = g.foeBefore && FindFoe(app.game, g.foeBefore) ? GrabStep::Retargeting : GrabStep::None;
    g.presses = 0;
    g.lastPress = 0;  // (so the first next-foe press comes at once)
}

// Called first by StepReactions. Returns true while it's busy with a flag (nothing else is pressed then).
bool StepGrab(App& app, Reactor& r, DWORD now) {
    FlagGrab& g = r.grab;
    const GameState& game = app.game;
    const Settings& s = app.settings;

    if (g.step == GrabStep::None) {  // a flag to pick up?
        if (!s.pickFlags || game.carrying) return false;
        const GroundFlag* best = nullptr;
        for (const GroundFlag& flag : game.flags) {
            if (flag.distance > PickRange(s) || flag.item == g.dropped) continue;
            auto rest = g.restUntil.find(flag.item);
            if (rest != g.restUntil.end() && (int)(now - rest->second) < 0) continue;
            if (!best || flag.distance < best->distance) best = &flag;
        }
        if (!best) return false;
        if (r.chase.active) {
            Log("%s: put aside for a flag.", SkillName(app, r.chase.skill).c_str());
            r.chase = Chase();
        }
        g.step = GrabStep::Selecting;
        g.flag = best->id, g.item = best->item;
        g.foeBefore = FindFoe(game, game.target) ? game.target : 0;
        g.presses = 0, g.started = now, g.goneSince = 0;
        Log("A flag %.1f m away: picking it up.", best->distance / kUnitsPerMetre);
        if (game.target != g.flag) {
            PressGrabKey(app, g, s.nearestItem.code, now);
            r.doing = "Picking up a flag...";
            return true;
        }
    }

    if (g.step == GrabStep::Selecting) {  // getting the flag selected
        r.doing = "Picking up a flag...";
        const GroundFlag* flag = FindFlag(game, g.item);
        if (!flag || flag->id != g.flag) {
            Log("The flag was gone before it could be picked up.");
            EndGrab(app, g);
        } else if (game.target == g.flag) {
            g_tapKey(s.interact.code, s.holdMs);
            g.step = GrabStep::PickingUp;
            g.lastPress = now;
        } else if ((game.target != g.targetAtPress && now - g.lastPress >= 20) || now - g.lastPress >= kItemKeyWaitMs) {
            if (g.presses >= kMostItemPresses) {
                Log("Couldn't select the flag with %s and %s (%d tries).", s.nearestItem.name.c_str(), s.nextItem.name.c_str(),
                    g.presses);
                g.restUntil[g.item] = now + kFlagRestMs;
                EndGrab(app, g);
            } else {
                PressGrabKey(app, g, s.nextItem.code, now);
            }
        }
        return true;
    }

    if (g.step == GrabStep::PickingUp) {  // Attack/Interact was pressed: is it in your hands?
        r.doing = "Picking up a flag...";
        if (game.carrying == g.item) {
            Log("Picked up the flag (%lu ms).", (unsigned long)(now - g.started));
            EndGrab(app, g);
        } else if (!FindFlag(game, g.item)) {
            if (!g.goneSince) {
                g.goneSince = now ? now : 1;
            } else if (now - g.goneSince > 500) {  // gone from the ground, and not in your hands
                Log("The flag was gone before it could be picked up.");
                EndGrab(app, g);
            }
        } else if (now - g.lastPress >= kPickWaitMs) {
            Log("Couldn't pick up the flag (%s didn't get it).", s.interact.name.c_str());
            g.restUntil[g.item] = now + kFlagRestMs;
            EndGrab(app, g);
        }
        return true;
    }

    if (g.step == GrabStep::Retargeting) {  // targeting the foe you had again
        const Foe* foe = FindFoe(game, g.foeBefore);
        const Foe* urgent = FindBestReadyFoe(app, r, now);
        if (!foe || foe->isTarget || (urgent && urgent->id != g.foeBefore)) {  // done (or an interrupt comes first)
            if (foe && foe->isTarget && g.presses > 0)
                Log("Targeted your foe again (%d x %s).", g.presses, s.nextFoe.name.c_str());
            g.step = GrabStep::None;
            return false;
        }
        r.doing = "Targeting your foe again...";
        if ((game.target != g.targetAtPress && now - g.lastPress >= 20) || now - g.lastPress >= kNextFoeWaitMs) {
            if (g.presses >= std::min(kMostNextFoePresses, (int)game.foes.size() + 2)) {
                Log("Couldn't target your foe again with %s (%d tries).", s.nextFoe.name.c_str(), g.presses);
                g.step = GrabStep::None;
                return false;
            }
            PressGrabKey(app, g, s.nextFoe.code, now);
        }
        return true;
    }
    return false;
}

// Called every time around the main loop while PixelSpike is allowed to press keys.
void StepReactions(App& app, Reactor& r, DWORD now) {
    const GameState& game = app.game;
    r.doing.clear();

    // Forget skill uses that have ended, so the next use of the same skill counts again.
    for (auto it = r.handled.begin(); it != r.handled.end();) {
        const Foe* foe = FindFoe(game, it->first);
        if (!foe || foe->skill != it->second) it = r.handled.erase(it);
        else ++it;
    }
    UpdatePlans(app, r, now);
    if (StepGrab(app, r, now)) return;  // a flag comes first

    // In the middle of getting to a foe?
    if (r.chase.active) {
        // Preempt if a skill of a strictly higher tier, with a ready key, starts casting on another foe.
        const Foe* urgent = FindBestReadyFoe(app, r, now);
        int chaseTier = TierOfSkill(app, r.chase.skill);
        int urgentTier = urgent ? TierOfSkill(app, urgent->skill) : 0;
        if (urgent && urgent->id != r.chase.foe && urgentTier > 0 && (chaseTier == 0 || urgentTier < chaseTier)) {
            Log("%s: switching to higher-priority %s.", SkillName(app, r.chase.skill).c_str(),
                SkillName(app, urgent->skill).c_str());
            r.chase = Chase();
            if (!urgent->isTarget) {  // (a foe that's your target already is answered the next time around)
                r.chase.active = true;
                r.chase.foe = urgent->id;
                r.chase.skill = urgent->skill;
                r.doing = "Targeting the foe using " + SkillName(app, urgent->skill) + "...";
                PressNextFoe(app, r, now);
            }
            return;
        }

        const Foe* foe = FindFoe(game, r.chase.foe);
        std::string name = SkillName(app, r.chase.skill);
        if (!foe || foe->skill != r.chase.skill) {
            app.stats.missedEnded++;
            if (std::find(r.endedWaiting.begin(), r.endedWaiting.end(), r.chase.foe) != r.endedWaiting.end())
                Log("%s: it ended during the delay, after %d x %s.", name.c_str(), r.chase.presses,
                    app.settings.nextFoe.name.c_str());
            else
                Log("%s: it ended before the foe was targeted (%d x %s).", name.c_str(), r.chase.presses,
                    app.settings.nextFoe.name.c_str());
            r.chase.active = false;
        } else if (foe->isTarget) {
            if (AnswerWhenDue(app, r, *foe, now, r.chase.presses)) r.chase.active = false;
            else r.doing = "Answering " + name + " in a moment...";
        } else {
            r.doing = "Targeting the foe using " + name + "...";
            bool targetMoved = game.target != r.chase.targetAtPress && now - r.chase.lastPress >= 20;
            if (targetMoved || now - r.chase.lastPress >= kNextFoeWaitMs) {
                int most = std::min(kMostNextFoePresses, (int)game.foes.size() + 2);
                if (r.chase.presses >= most) {
                    app.stats.missedUnreachable++;
                    Log("%s: couldn't reach that foe with %s (%d tries).", name.c_str(),
                        app.settings.nextFoe.name.c_str(), r.chase.presses);
                    r.handled[foe->id] = foe->skill;
                    r.chase.active = false;
                } else {
                    PressNextFoe(app, r, now);
                }
            }
        }
        return;
    }

    // Is a foe in range using a skill we react to and haven't dealt with? The highest tier wins.
    const Foe* chosen = nullptr;
    int chosenPlace = -1, chosenTier = 0;
    for (const Foe& foe : game.foes) {
        if (foe.skill == 0 || foe.distance > app.settings.range) continue;
        int place = ListedSkill(app, foe.skill);
        if (place < 0 || r.handled.count(foe.id)) continue;
        int tier = app.skills.skills[place].tier;
        if (!chosen || BetterFoe(foe, tier, *chosen, chosenTier)) {
            chosen = &foe;
            chosenPlace = place;
            chosenTier = tier;
        }
    }
    if (!chosen) return;

    const Skill& listed = app.skills.skills[chosenPlace];
    std::string why;
    if (listed.keys.empty()) {
        Log("%s: a foe is using it (no key chosen, so nothing pressed).", listed.name.c_str());
        r.handled[chosen->id] = chosen->skill;
    } else if (!FirstReadyKey(app, r, listed.keys, now, why)) {
        app.stats.missedCooldown++;
        Log("%s: nothing pressed (%s).", listed.name.c_str(), why.c_str());
        r.handled[chosen->id] = chosen->skill;
    } else if (chosen->isTarget) {
        if (!AnswerWhenDue(app, r, *chosen, now, 0)) r.doing = "Answering " + listed.name + " in a moment...";
    } else {
        r.chase = Chase();
        r.chase.active = true;
        r.chase.foe = chosen->id;
        r.chase.skill = chosen->skill;
        PressNextFoe(app, r, now);
    }
}