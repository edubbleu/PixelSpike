// PixelSpike - presses your answer when a foe near you uses a skill on your list.
//
// It reads Guild Wars' own data straight from the running game (no screen reading, nothing to
// mark): the foes near you and the skill each one is using, your skill bar and what's recharged,
// and your target. When a foe uses a listed skill, PixelSpike targets that foe with the game's
// next-foe key and presses the first of that skill's keys that's recharged. It can also pick up
// a flag lying right next to you (Settings: Pick up).
//
// The code is split by topic:
//   util.h         small helpers and the log
//   keys.h         key names, pressing keys
//   images.h       pictures (for the skill icons)
//   skills.h       your skill list file
//   skilldb.h      every Guild Wars skill's id, name, icon and details (from the data folder)
//   encyclopedia.h what the skill details mean, and searching them
//   game_reader.h  reading the game's data (foes, your skill bar, flags on the ground)
//   app.h          everything the program knows, and the .ini settings file
//   reactions.h    deciding what to press (answers, and picking up flags)
//   theme.h        the Aero glass look, in the colour chosen in Settings
//   window.h       the PixelSpike window, its tabs and the Settings page
//   item_test.h    only in a test copy (built with -DITEM_TEST): writes down the items near you
//   PixelSpike.cpp (this file) the main loop that ties it all together

#define WINVER 0x0A00  // Windows 10 or newer
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include "util.h"
#include "keys.h"
#include "images.h"
#include "skills.h"
#include "skilldb.h"
#include "encyclopedia.h"
#include "game_reader.h"
#include "app.h"
#include "reactions.h"
#include "window.h"
#ifdef ITEM_TEST
#include "item_test.h"
#endif

// ---------------------------------------------------------------- choosing keys in the window

// Saves the keys chosen for the skills being set (an empty list = no key: their use is only logged).
void FinishChoosingKeys(App& app, ControlPanel& panel) {
    std::vector<int> rows;
    for (int row : app.choosingRows)
        if (row >= 0 && row < (int)app.skills.skills.size()) rows.push_back(row);
    app.choosingKeyFor = KeyTarget::None;
    app.ignoreKeysUntilReleased = true;  // so the last key doesn't also work as a hotkey
    if (rows.empty()) return;
    std::string who = rows.size() == 1 ? app.skills.skills[rows[0]].name : std::to_string(rows.size()) + " skills";
    std::string keys = KeyListName(app.chosenKeys);
    SetSkillKeys(app.skills, rows, app.chosenKeys);
    app.listChanged = true;
    FillList(panel);
    // A skill without a priority tier isn't reacted to yet, so say what's left to do.
    int noTier = 0;
    for (int row : rows) noTier += app.skills.skills[row].tier == 0 ? 1 : 0;
    std::string next = noTier == 0 ? "" : std::string(" Now give ") +
                                              (rows.size() == 1 ? "it" : "them") + " a priority on My list.";
    if (keys.empty()) ShowNotice(panel, who + (rows.size() == 1 ? " now presses" : " now press") + " nothing (only shown in the log)." + next);
    else ShowNotice(panel, who + (rows.size() == 1 ? " now uses " : " now use ") + keys + "." + next);
    if (rows.size() > 1) Log("Skill list: %s set to %s.", who.c_str(), keys.empty() ? "no key" : keys.c_str());
}

// Called every time around the main loop while keys are being chosen. Keys can be pressed, or
// (for skills) picked by clicking the skills on your skill bar in the window.
// "Set keys for selected" (KeyTarget::Selected) ends with Confirm or Enter, or Cancel or Esc; the
// skills themselves are picked by clicking them in the window (see window.h). The other choices
// end with Enter or a click anywhere else.
void HandleKeyChoice(App& app, ControlPanel& panel) {
    bool picking = app.choosingKeyFor == KeyTarget::Selected;
    bool several = picking;  // skills can have several keys
    if (picking) {  // Ctrl+A picks every skill (or none again, if they're all picked)
        bool ctrlA = IsDown(VK_CONTROL) && IsDown('A');
        if (ctrlA && !panel.selectAllHeld) PickAll(panel);
        panel.selectAllHeld = ctrlA;
    }
    if (!picking && GetTickCount() - app.keyChoiceStart > 15000) {  // nothing pressed for a while
        if (several && !app.chosenKeys.empty()) {
            FinishChoosingKeys(app, panel);
        } else {
            ShowNotice(panel, "No key was pressed, so nothing changed.");
            app.choosingKeyFor = KeyTarget::None;
        }
        return;
    }
    WORD code = FirstKeyDown();
    if (!app.keyChoiceReady) {  // wait until everything is let go (the click on the button, the last key)
        if (code == 0) app.keyChoiceReady = true;
        return;
    }
    if (code == 0) return;
    app.keyChoiceReady = false;  // this key must be let go before the next one counts

    POINT mouse;
    GetCursorPos(&mouse);
    if (IsMouseButton(code) && GetAncestor(WindowFromPoint(mouse), GA_ROOT) == panel.window) {
        POINT at = mouse;
        ScreenToClient(panel.window, &at);
        int slot = several ? BarSlotAt(at) : -1;
        if (slot >= 0 && slot < (int)app.settings.barKeys.size()) {  // a skill on your bar: its key (again takes it away)
            WORD key = app.settings.barKeys[slot];
            auto had = std::find(app.chosenKeys.begin(), app.chosenKeys.end(), key);
            if (had != app.chosenKeys.end()) app.chosenKeys.erase(had);
            else app.chosenKeys.push_back(key);
            app.keyChoiceStart = GetTickCount();
            if (picking) ShowPickNotice(panel);
            else
                ShowNotice(panel, app.chosenKeys.empty()
                                      ? "No keys yet. Click your skills above or press keys, then Enter."
                                      : "Keys so far: " + KeyListName(app.chosenKeys) + ". Add another, or press Enter (or click anywhere else) when done.");
            return;
        }
        if (picking) return;  // (clicks on skills, Confirm and Cancel are handled by the window)
        if (several && !app.chosenKeys.empty()) {  // a click anywhere else: done
            FinishChoosingKeys(app, panel);
            return;
        }
        app.choosingKeyFor = KeyTarget::None;
        app.ignoreKeysUntilReleased = true;
        ShowNotice(panel, "Cancelled.");
        return;
    }
    if (picking) {
        bool modifier = code == VK_SHIFT || code == VK_CONTROL || code == VK_MENU || (code >= VK_LSHIFT && code <= VK_RMENU);
        // (Clicks outside PixelSpike, and Ctrl of Ctrl+A, aren't keys here.)
        if (code == VK_LBUTTON || code == VK_RBUTTON || code == VK_MBUTTON || modifier) return;
        if (code == VK_ESCAPE) {
            CancelSelectKeys(panel);
            return;
        }
        if (code == VK_RETURN) {
            ConfirmSelectKeys(panel);
            return;
        }
        if (std::find(app.chosenKeys.begin(), app.chosenKeys.end(), code) == app.chosenKeys.end()) app.chosenKeys.push_back(code);
        ShowPickNotice(panel);
        return;
    }
    if (several) {
        if (code == VK_ESCAPE) app.chosenKeys.clear();  // Esc = no key
        if (code == VK_ESCAPE || code == VK_RETURN) {
            FinishChoosingKeys(app, panel);
            return;
        }
        bool already = false;
        for (WORD k : app.chosenKeys) already |= k == code;
        if (!already) app.chosenKeys.push_back(code);
        app.keyChoiceStart = GetTickCount();  // more time for the next key
        ShowNotice(panel, "Keys so far: " + KeyListName(app.chosenKeys) + ". Add another, or press Enter (or click anywhere else) when done.");
        return;
    }

    // One key (Settings): the next-foe key, the pause key, or one of the game's keys for picking up a flag.
    KeyTarget target = app.choosingKeyFor;
    app.choosingKeyFor = KeyTarget::None;
    app.ignoreKeysUntilReleased = true;
    if (code == VK_ESCAPE) {
        ShowNotice(panel, "Nothing was changed.");
        return;
    }
    if (target == KeyTarget::NextFoe) {
        app.settings.nextFoe = {KeyName(code), code};
        WriteIni(app, "Game", "NextFoeKey", app.settings.nextFoe.name);
        ShowNotice(panel, "The next-foe key is now " + app.settings.nextFoe.name + ".");
    } else if (target == KeyTarget::Pause) {
        app.settings.pause = {KeyName(code), code};
        WriteIni(app, "Hotkeys", "Pause", app.settings.pause.name);
        ShowNotice(panel, "The pause key is now " + app.settings.pause.name + ".");
    } else if (target == KeyTarget::NearestItem || target == KeyTarget::NextItem || target == KeyTarget::Interact) {
        int which = target == KeyTarget::NearestItem ? 0 : target == KeyTarget::NextItem ? 1 : 2;
        Hotkey& key = which == 0 ? app.settings.nearestItem : which == 1 ? app.settings.nextItem : app.settings.interact;
        key = {KeyName(code), code};
        const char* names[] = {"NearestItemKey", "NextItemKey", "InteractKey"};
        const char* game[] = {"Item - Nearest", "Item - Next", "Attack/Interact"};
        WriteIni(app, "Pickup", names[which], key.name);
        ShowNotice(panel, std::string("Your game's \"") + game[which] + "\" key is now " + key.name + ".");
    }
}
// ---------------------------------------------------------------- what the window says

bool IsGameInFront(const App& app) {
    DWORD processId = 0;
    HWND front = GetForegroundWindow();
    return front && GetWindowThreadProcessId(front, &processId) && processId == app.reader.processId;
}

// Whether PixelSpike may press keys right now. Also fills in the two lines at the top of the
// window, which say what it's doing or why it's waiting.
bool MayReact(App& app, const Reactor& reactor) {
    const GameState& game = app.game;
    if (!app.reader.process) {
        bool notRunning = app.reader.problem == "Guild Wars isn't running.";
        app.status = notRunning ? "Guild Wars isn't running" : "Can't read Guild Wars";
        app.detail = notRunning ? "Start the game and PixelSpike connects by itself." : app.reader.problem;
        return false;
    }
    if (app.paused) {
        app.status = "Paused";
        app.detail = "Press " + app.settings.pause.name + " or click Resume to carry on.";
        return false;
    }
    if (!game.inGame) {
        app.status = "Waiting for your character";
        app.detail = "Connected to Guild Wars. Log in and enter a map.";
        return false;
    }
    if (game.mapKind != 1) {
        app.status = "In a town or outpost";
        app.detail = "Nothing to do here. PixelSpike starts when you enter an area with foes.";
        return false;
    }
    if (!game.alive) {
        app.status = "Your character is dead";
        app.detail = "Waiting until you're back up.";
        return false;
    }

    int ticked = 0, inRange = 0;  // (ticked = ticked and in a priority tier: the skills reacted to)
    for (const Skill& s : app.skills.skills) ticked += s.enabled && s.tier > 0 ? 1 : 0;
    for (const Foe& foe : game.foes) inRange += foe.distance <= app.settings.range ? 1 : 0;
    app.status = "Watching " + std::to_string(game.foes.size()) + (game.foes.size() == 1 ? " foe" : " foes") +
                 " (" + std::to_string(inRange) + " in range)";
    if (!app.gameInFront) {
        app.detail = "Guild Wars isn't the window in front, so no keys are pressed.";
        return false;
    }
    if (ticked == 0) app.detail = "No skill on your list is ticked and has a priority, so there's nothing to react to.";
    else if (!reactor.doing.empty()) app.detail = reactor.doing;
    else app.detail = "Reacting to " + std::to_string(ticked) + (ticked == 1 ? " skill" : " skills") + " on your list.";
    return true;
}

// ---------------------------------------------------------------- the main loop

int main(int argc, char** argv) {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);  // needed for opening Notepad

    App app;
    app.ini = FullPath(argc > 1 ? argv[1] : DefaultIniPath());
    std::string folder = FolderOf(app.ini), stem = FileStem(app.ini);
    StartLog(folder + "\\" + stem + " log.txt");
    Log("PixelSpike started.");
    if (GetFileAttributesA(app.ini.c_str()) == INVALID_FILE_ATTRIBUTES) CreateDefaultIni(app.ini);
    app.settings = LoadSettings(app.ini);
    app.iniTime = LastWriteTime(app.ini);

    // The skill data sits in the "data" folder next to PixelSpike.exe.
    std::string dataFolder = FolderOf(DefaultIniPath()) + "\\data";
    if (!LoadSkillDB(app.skillDB, dataFolder))
        Log("Couldn't find the skill data (the data folder next to PixelSpike.exe). PixelSpike can't work without it.");
    if (!LoadTopSkills(dataFolder + "\\top20_skills.csv", app.skillDB, app.topSkills))
        Log("Couldn't find data\\top20_skills.csv; the Encyclopedia tab will be empty.");
    for (const SkillInfo& s : app.skillDB.skills) app.dbSimple.push_back(Simplify(BaseName(s.name)));
    app.defaultListPath = folder + "\\" + stem + " skills.txt";
    app.listsFolder = folder + "\\lists";
    if (!app.settings.list.empty() && !ListExists(app, app.settings.list))
        Log("The saved list \"%s\" wasn't found, so the Default list is loaded.", app.settings.list.c_str());
    OpenList(app, app.settings.list);

    timeBeginPeriod(1);  // makes Sleep(1) accurate to about 1 ms
    ControlPanel panel;
    OpenPanelWindow(panel, app);

    Reactor reactor;
    bool pauseWasDown = false;
#ifdef ITEM_TEST
    ItemTest itemTest;
    itemTest.path = folder + "\\item test.txt";
    TestWrite(itemTest, "==== Item test started.");
    Log("This is the item test copy: it writes down the items and objects near you in \"item test.txt\".");
    bool testWasPaused = app.paused;
#endif
    DWORD lastWindowUpdate = 0, lastFileCheck = 0;

    while (PumpMessages(panel)) {
        DWORD now = GetTickCount();
        ReleaseKeys(false);  // (keys pressed without waiting: let them go when their time is up)

        // --- the pause hotkey (or, while a key is being chosen in the window, that instead)
        if (app.choosingKeyFor != KeyTarget::None) {
            HandleKeyChoice(app, panel);
        } else if (app.ignoreKeysUntilReleased) {
            if (FirstKeyDown() == 0) app.ignoreKeysUntilReleased = false;
            pauseWasDown = true;
        } else if (JustPressed(app.settings.pause.code, pauseWasDown)) {
            app.paused = !app.paused;
            Log(app.paused ? "Paused." : "Running again.");
            if (app.settings.beep) Beep(app.paused ? 400 : 800, 80);  // low beep = paused, high beep = running
        }

        // --- files edited while running: pick up the changes
        if (now - lastFileCheck >= 500) {
            lastFileCheck = now;
            FILETIME listTime = LastWriteTime(app.skills.path), iniTime = LastWriteTime(app.ini);
            if (CompareFileTime(&listTime, &app.skills.time) != 0) {
                LoadSkillList(app.skills);
                EnforceRezTier(app);
                app.listChanged = true;
                FillList(panel);
                Log("Skill list read again: %d skills.", (int)app.skills.skills.size());
            }
            if (CompareFileTime(&iniTime, &app.iniTime) != 0) {
                std::string listBefore = app.settings.list;
                app.settings = LoadSettings(app.ini);
                app.iniTime = iniTime;
                ApplyLook(panel);  // (the glass colour or opacity may have changed)
                if (Upper(app.settings.list) != Upper(listBefore)) {  // List= was changed in the file
                    OpenList(app, app.settings.list);
                    FillListChoices(panel);
                }
                FillList(panel);
                Log("Settings read again.");
            }
        }
        if (app.listChanged) FindListedSkills(app);

        // --- look at the game (connecting first, if needed: tried every 2 seconds)
        if (!app.reader.process && (app.reader.lastTry == 0 || now - app.reader.lastTry >= 2000)) {
            app.reader.lastTry = now ? now : 1;
            Attach(app.reader);
        }
        if (app.reader.process) ReadGame(app.reader, app.game);
        else app.game = GameState();
        WatchFlags(app, reactor, now);  // (you dropping a flag: noticed while paused too)
#ifdef ITEM_TEST
        if (app.reader.process) TestWatch(app.reader, app.game, itemTest, now);
        if (app.paused != testWasPaused) {  // (the pause key or the button: a snapshot either way)
            testWasPaused = app.paused;
            TestSnapshot(app.reader, app.game, itemTest, app.paused);
        }
#endif
        app.gameInFront = IsGameInFront(app);

        // --- react
        bool choosing = app.choosingKeyFor != KeyTarget::None;
        if (MayReact(app, reactor) && !choosing) {
            StepReactions(app, reactor, now);
        } else {
            reactor.chase.active = false;
            reactor.grab.step = GrabStep::None;
            reactor.doing.clear();
            ReleaseKeys(true);
        }

        if (now - lastWindowUpdate >= 100) {
            lastWindowUpdate = now;
            UpdatePanelTexts(panel);
        }
        bool flagNear = reactor.grab.step != GrabStep::None || !app.game.flags.empty();
        Sleep(!app.reader.process ? 30 : flagNear ? 1 : 4);  // (every millisecond counts for a flag)
    }

    ReleaseKeys(true);
    Log("PixelSpike closed.");
    Detach(app.reader);
    timeEndPeriod(1);
    return 0;
}