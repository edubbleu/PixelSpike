// window.h - the PixelSpike window: what it's doing, your skill bar as the game reports it, and
// three tabs. "Equipped" shows the skills that are reacted to, tier by tier, without anything
// else. "My list" has your skill list, grouped by priority (as a list or as a board), with its
// saved lists, an "Add a skill" box and the newest lines of the log. "Encyclopedia" has the
// skills to look up and add. Keys are given to skills one way everywhere: "Set keys for selected"
// (pick the skills, choose the keys, Confirm).
// The window draws its own dark, Guild Wars style frame and title bar (see theme.h).
#pragma once
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <shellapi.h>
#include <uxtheme.h>
#include <string>
#include "app.h"
#include "encyclopedia.h"
#include "theme.h"

enum ControlId {
    IdPause = 100,
    IdNextFoeKey,
    IdAddSkill,
    IdSuggestions,
    IdDelete,
    IdTabList,
    IdTabBook,
    IdListChoice,
    IdSaveListAs,
    IdDeleteList,
    IdBookSearch,
    IdBookProfession,
    IdBookType,
    IdBookList,
    IdBookAdd,
    IdMinDelay,    // the random wait before an answer: from...
    IdMaxDelay,    // ...to, in milliseconds
    IdMissPct,     // how many answers in 100 are pressed too late on purpose
    IdTabEquip,
    IdViewList,    // My list as a list grouped by priority...
    IdViewBoard,   // ...or as a board with a row for each priority
    IdSetKeys,     // "Set keys for selected", which is "Confirm" while skills are being picked
    IdCancelKeys,  // ...and its Cancel
    IdBack,        // Settings: back to the tabs
    IdPauseKey,    // Settings: the pause key...
    IdRange,       // ...range, key hold, beep, the tab to open on, any colour, reset
    IdHoldMs,
    IdBeep,
    IdOpenOn,
    IdCustomColor,
    IdResetSettings,
    IdPickFlags,       // Settings, Pick up: flags on or off...
    IdNearestItemKey,  // ...and the game's three keys it uses
    IdNextItemKey,
    IdInteractKey,
};
enum PanelTab { TabEquipped = 0, TabList, TabBook, TabSettings };  // (Settings: opened with the gear)

// ---------------------------------------------------------------- where things go
// Sizes are "logical" dots: Windows scales the whole window up when display scaling is on.
//
// The window can be resized by dragging its bottom right corner (the grip on the frame). Text
// and buttons keep their size and the lists take up or give up the room: more or fewer rows,
// wider or narrower columns, more or fewer lines of the log. The places that "follow the size"
// are worked out again by LayOut whenever the size changes. (They kept their k names from when
// the window had a single size.)
const int kUsualWidth = 560, kUsualHeight = 800;        // the size it starts at
const int kSmallestWidth = 460, kSmallestHeight = 640;  // it can't be made smaller than this
const int kGripSize = 30;                // the bottom right corner that resizes the window
int kWindowWidth = kUsualWidth;          // follows the size
int kWindowHeight = kUsualHeight;        // follows the size
const int kLeft = 26;                    // left edge of the contents
int kRight = kUsualWidth - 26;           // right edge of the contents (follows the size)
const int kTitleHeight = 40;             // drag the window by this strip
RECT kStatusLine, kDetailLine;           // follow the size
const int kBarY = 112;                   // your skill bar: 8 icons with their keys underneath
int kBarIcon = 40, kBarGap = 5;          // (smaller in a narrow window)
RECT kBarArea;
// Under the skill bar: "Delay [min] - [max] ms" and "Miss [ ] %".
const int kSettingsY = 186;
RECT kDelayLabel, kMinDelayBox, kDelayTo, kMaxDelayBox, kDelayUnit, kMissLabel, kMissBox, kMissUnit;
const int kTabsY = 226, kTabHeight = 30;  // the three tabs, with a line under them
const int kPageTop = kTabsY + kTabHeight;
// The Settings page (opened with the gear) takes over the whole window under the title bar.
const int kSettingsHeadY = 52;                             // its Back button and its name
const int kSettingsTop = kSettingsHeadY + kTabHeight + 12;  // where the settings start
RECT kSettingsArea;                                         // all of it (follows the size)
// The My list tab:
const RECT kListChoiceLabel = {kLeft, 264, 70, 296};  // "List:" in front of the saved lists
RECT kAddBox;       // the frame around the Add a skill box
RECT kListHeader;   // the column names, on top of the list
RECT kListArea;
int kActionRowY;    // Set keys for selected (Confirm and Cancel while picking) and Delete
RECT kLogLabel, kLogArea;
// The Encyclopedia tab (it also uses the space where the log is on the My list tab):
RECT kBookSearchBox;  // the frame around the search box
RECT kBookHeader;     // the column names, on top of the list
RECT kBookListArea;
RECT kBookDetail;     // the skill that's selected: icon, facts, description
RECT kBookCount;      // next to the Add to my list button
RECT kPageArea;       // everything that changes with the tab
RECT kNoticeArea;
const int kSuggestionHeight = 36;
const int kMostSuggestions = 7;
// The Equipped tab: a line of words, then one row of slots for each tier.
RECT kEquipWords;
const int kEquipRowsTop = 294;
int kEquipRowHeight = 112;               // follows the size
int kEquipLabelWidth = 78;               // the tier's name, in front of its slots
int kEquipCell = 86;                     // follows the size
int kEquipIcon = 44;
bool kEquipCompact = false;              // a short window: smaller icons, names on one line

// The columns of the two lists. (The widths leave room for the scroll bar, and follow the size.)
struct HeaderColumn {
    const char* title;
    int width;
};
enum ListColumn { ListColSkill = 0, ListColTier, ListColKeys, kListColumnCount };
HeaderColumn kListColumns[kListColumnCount] = {{"When a foe uses", 286}, {"Priority", 104}, {"Press", 110}};
HeaderColumn kBookColumns[kBookColumnCount] = {
    {"Skill", 170}, {"Rank", 60}, {"Profession", 114}, {"Used in builds", 146}};
// My list (see "My list" below): the list has a line for each group's name, each skill and each
// empty group; the board a row for each priority, with its name on the left.
const int kGroupHeight = 28, kRowHeight = 34, kEmptyRowHeight = 28;
const int kBoardRowHeight = 62, kBoardLabelWidth = 84, kBoardIcon = 32;
const DWORD kResetConfirmMs = 5000;  // a row's Reset button waits this long for its second click

// Works out where everything goes in a window of this size (never smaller than the smallest;
// 0 = the usual size).
void LayOut(int width, int height) {
    kWindowWidth = std::max(width > 0 ? width : kUsualWidth, kSmallestWidth);
    kWindowHeight = std::max(height > 0 ? height : kUsualHeight, kSmallestHeight);
    int wider = kWindowWidth - kUsualWidth, taller = kWindowHeight - kUsualHeight;  // (below 0 = narrower, shorter)
    int narrower = std::max(0, -wider);  // 0 to 100
    kRight = kWindowWidth - 26;
    kStatusLine = {kLeft, 48, kRight, 80};
    kDetailLine = {kLeft, 80, kRight, 104};

    // The skill bar's icons shrink a little in a narrow window, so the Pause button keeps its room.
    kBarIcon = 40 - narrower * 8 / 100;
    kBarGap = narrower > 50 ? 4 : 5;
    kBarArea = {kLeft, kBarY, kLeft + 8 * (kBarIcon + kBarGap), kBarY + kBarIcon + 22};

    // The row under the skill bar: the delay boxes on the left, the miss box on the right.
    int x = kLeft, box = 52 - narrower * 4 / 100;
    kDelayLabel = {x, kSettingsY, x + 42, kSettingsY + 34};
    kMinDelayBox = {x + 42, kSettingsY + 1, x + 42 + box, kSettingsY + 33};
    kDelayTo = {x + 42 + box, kSettingsY, x + 54 + box, kSettingsY + 34};
    kMaxDelayBox = {x + 54 + box, kSettingsY + 1, x + 54 + 2 * box, kSettingsY + 33};
    kDelayUnit = {x + 58 + 2 * box, kSettingsY, x + 82 + 2 * box, kSettingsY + 34};
    kMissLabel = {kRight - 88, kSettingsY, kRight - 54, kSettingsY + 34};
    kMissBox = {kRight - 54, kSettingsY + 1, kRight - 14, kSettingsY + 33};
    kMissUnit = {kRight - 11, kSettingsY, kRight, kSettingsY + 34};

    // My list. A taller window: the log grows first, from 4 lines to all 6 it keeps, then the
    // list takes the rest. A shorter one: the log goes down to 1 line first, then the list shrinks.
    int logTaller = taller >= 0 ? std::min(taller, 40) : std::max(taller, -60);
    int listBottom = 582 + taller - logTaller;  // (down to the row of buttons under it)
    kAddBox = {kLeft, 302, kRight - 122, 334};  // (then the List / Board switch)
    kListHeader = {kLeft, 340, kRight, 366};
    kListArea = {kLeft, 366, kRight, listBottom};
    kActionRowY = listBottom + 8;
    kLogLabel = {kLeft, kActionRowY + 40, kRight, kActionRowY + 62};
    kLogArea = {kLeft, kActionRowY + 64, kRight, 740 + taller};
    if (wider >= 0) {
        kListColumns[ListColSkill].width = 286 + wider / 2;
        kListColumns[ListColTier].width = 104 + wider / 4;
        kListColumns[ListColKeys].width = 110 + wider - wider / 2 - wider / 4;
    } else {
        kListColumns[ListColSkill].width = 286 - narrower * 66 / 100;
        kListColumns[ListColTier].width = 104 - narrower * 14 / 100;
        kListColumns[ListColKeys].width = 110 - narrower * 20 / 100;
    }

    // Encyclopedia. Taller: the list takes it. Shorter: the list goes down to two rows first,
    // then the details under it get shorter (and leave their "Rank #2..." line out).
    int bookListTaller = taller >= 0 ? taller : std::max(taller, -104);
    kBookSearchBox = {kLeft, 264, 216 + wider / 2, 296};
    kBookHeader = {kLeft, 302, kRight, 328};
    kBookListArea = {kLeft, 328, kRight, 500 + bookListTaller};
    kBookDetail = {kLeft, 506 + bookListTaller, kRight, 696 + taller};
    kBookCount = {206, 700 + taller, kRight, 734 + taller};
    if (wider >= 0) {
        kBookColumns[BookColSkill].width = 170 + wider / 2;
        kBookColumns[BookColRank].width = 60;
        kBookColumns[BookColProfession].width = 114 + wider / 4;
        kBookColumns[BookColUsed].width = 146 + wider - wider / 2 - wider / 4;
    } else {  // (the last column then shows the share only, without the counts)
        kBookColumns[BookColSkill].width = 170 - narrower * 20 / 100;
        kBookColumns[BookColRank].width = 60 - narrower * 8 / 100;
        kBookColumns[BookColProfession].width = 114 - narrower * 10 / 100;
        kBookColumns[BookColUsed].width = 146 - narrower * 62 / 100;
    }

    // Equipped: the four rows of slots share the page.
    kEquipWords = {kLeft, 262, kRight, 286};
    kEquipLabelWidth = wider < 0 ? 66 : 78;
    kEquipCell = (kRight - kLeft - kEquipLabelWidth) / 5;
    kEquipRowHeight = (744 + taller - kEquipRowsTop - 2) / 4;
    kEquipCompact = kEquipRowHeight < 104;
    kEquipIcon = kEquipCompact ? 34 : 44;

    kPageArea = {0, kPageTop, kWindowWidth, 744 + taller};
    kNoticeArea = {kLeft, 746 + taller, kRight, kWindowHeight - 12};
    kSettingsArea = {0, kTitleHeight, kWindowWidth, 744 + taller};
}
// The colour of each priority tier: high = ember, medium = gold, low = steel blue.
COLORREF TierColor(int tier) {
    return tier == 1   ? RGB(190, 160, 236)   // rez = violet
           : tier == 2 ? RGB(226, 124, 96)
           : tier == 3 ? RGB(214, 186, 120)  // (gold, whatever the glass colour)
           : tier == 4 ? RGB(134, 172, 192)
                       : kTextDim;
}

// A small menu drawn over the window: a skill's priority menu, or its right-click menu.
enum PopupAction { ActTier = 1, ActKeys, ActClearKeys, ActToggle, ActDelete };
struct PopupItem {
    std::string text, note;  // e.g. "High" and "3/5"
    int action = 0;          // a PopupAction (0 = a line between groups of items)
    int tier = 0;            // for ActTier: which priority
    bool enabled = true, checked = false;
    COLORREF color = 0;      // the text's colour (0 = the usual)
};
struct Popup {
    bool open = false;
    std::vector<int> places;  // the skills it works on (places in the skill list)
    std::vector<PopupItem> items;
    RECT area = {};
    int hot = -1;             // the item under the mouse
};
const int kPopupItemHeight = 26, kPopupLineHeight = 9, kPopupWidth = 220;

struct ControlPanel {
    App* app = nullptr;
    HWND window = nullptr;
    HWND pause = nullptr, nextFoeKey = nullptr;
    HWND addSkill = nullptr, suggestions = nullptr;
    HWND setKeys = nullptr, cancelKeys = nullptr;  // "Set keys for selected" ("Confirm" while picking) and Cancel
    int tab = TabEquipped;           // the PanelTab that's showing
    HWND tabEquip = nullptr, tabList = nullptr, tabBook = nullptr;
    int hotSlot = -1;                // the equipped skill under the mouse (its place in the skill list)
    HWND minDelay = nullptr, maxDelay = nullptr, missPct = nullptr;  // the random wait, and the misses on purpose
    int shownChoosing = 0;           // (to redraw the skill bar while keys are being picked on it)
    // Dragging skills on My list onto another priority.
    bool dragArmed = false;          // the mouse went down on a skill
    bool dragging = false;           // ...and has moved since: the selected skills are being dragged
    POINT dragFrom = {}, dragAt = {};
    int dropTier = -1;               // the priority they'd get if let go now (0 = none, -1 = nowhere)
    int dropSwap = -1;               // ...or the skill they'd swap priorities with (its place in the skill list)
    int dragPending = -1;            // the skill that was pressed, if it only gets selected when let go
    std::vector<HWND> listPage, bookPage;  // the buttons, boxes and lists of each tab
    HWND listChoice = nullptr;       // the saved lists
    HWND saveAs = nullptr, deleteList = nullptr, deleteSkill = nullptr;
    HWND bookAdd = nullptr;
    HWND viewList = nullptr, viewBoard = nullptr;  // the List / Board switch
    std::vector<HWND> equipPage;     // the Equipped tab's buttons
    std::vector<std::string> selected;  // the selected skills on My list (their boiled down names)
    std::string anchor;              // the one clicked last (Shift+click selects from it)
    std::vector<int> infoOf;         // each skill on the list: its place in the skill data (-1 = not a skill)
    int listScroll = 0;              // how far My list is scrolled down (dots)
    bool collapsed[kTierCount + 1] = {};  // the list's groups that are folded away (0 = no priority)
    int hotItem = -1;                // the skill under the mouse on My list (its place)
    bool hotChip = false;            // ...and whether it's over that skill's priority
    int hotTier = -1;                // the group or row name under the mouse (My list) or row name (Equipped)
    int hotReset = -1;               // My list: the priority whose Reset button is under the mouse
    int resetTier = -1;              // ...a priority whose Reset was clicked once (click again to confirm)
    DWORD resetTierAt = 0;
    bool handCursor = false;         // the mouse is over something that can be clicked
    Popup popup;                     // the small menu that's open
    HWND popupWindow = nullptr;      // ...shown in a window of its own, over the buttons and boxes
    bool selectAllHeld = false;      // (Ctrl+A while picking skills for their keys)
    int shownMode = -1;              // (to re-place the Set keys buttons when that changes)
    // The Settings page: its buttons and boxes, how far it's scrolled, and what's being changed.
    HWND back = nullptr, pauseKey = nullptr, rangeBox = nullptr, holdBox = nullptr;
    HWND beepBox = nullptr, openOnBox = nullptr, customColor = nullptr, resetSettings = nullptr;
    std::vector<HWND> settingsPage;
    int settingsScroll = 0;
    int tabBeforeSettings = TabEquipped;
    int sliderDrag = -1;             // the slider being dragged: 0 = intensity, 1 = opacity (-1 = none)
    int hotSwatch = -1;              // the glass colour swatch under the mouse
    DWORD resetAskedAt = 0;          // Reset to defaults was clicked once at this time: click again to confirm
    HWND pickFlagsBox = nullptr;     // Pick up: flags on or off...
    HWND nearestItemKey = nullptr, nextItemKey = nullptr, interactKey = nullptr;  // ...and the game's keys for it
    int listSort = ListColTier;      // the column My list is sorted by
    bool listSortDown = false;       // ...the other way round
    int bookSort = -1;               // the column the encyclopedia is sorted by (-1 = its usual order)
    bool bookSortDown = false;
    int hotHeader = -1;              // the column name under the mouse (-1 = none)
    HWND bookSearch = nullptr, bookProfession = nullptr, bookType = nullptr, bookList = nullptr;
    HIMAGELIST bookIcons = nullptr;  // every skill icon, in the skill data's order, then the "?" picture
    int bookNoIcon = 0;
    std::vector<std::string> bookTexts;  // what the search looks through, for each skill
    std::vector<int> bookRows;       // the skills the encyclopedia shows now (places in the skill data)
    int bookShown = -1;              // the skill whose details are drawn (-1 = none)

    HFONT font = nullptr, smallFont = nullptr, bigFont = nullptr, titleFont = nullptr;
    HBRUSH listBrush = nullptr;
    WindowLook look;
    int capHot = -1, capDown = -1;   // the caption button under the mouse, and the one the mouse went down on (CapGear...)
    bool resizing = false;           // the corner grip is being dragged
    POINT resizeFrom = {};           // where the mouse was on the screen when the drag began
    SIZE resizeStart = {};           // ...and how big the window was
    HWND hot = nullptr;              // the button under the mouse
    bool filling = false;            // true while we fill the list ourselves, so tick changes are ignored
    std::string title, status, detail, notice;  // the words drawn in the window
    DWORD noticeTime = 0;
    std::vector<int> deleteRows;     // Delete was clicked once with these rows selected: click again to confirm
    DWORD deleteAskedAt = 0;
    std::string deleteListName;      // the same for Delete list
    DWORD deleteListAskedAt = 0;
    BarSlot shownBar[8];             // the skill bar as drawn right now
    bool shownHaveBar = false;
    int shownLog = -1;               // the log line count when the log was last drawn
    int shownReacted = -1, shownMissed = -1, shownCooldown = -1;
};

// Whether skills are being picked for their keys ("Set keys for selected"), and whether this one is.
bool PickingSkills(const ControlPanel& p) {
    return p.app->choosingKeyFor == KeyTarget::Selected;
}
bool IsPicked(const ControlPanel& p, int place) {
    const std::vector<int>& rows = p.app->choosingRows;
    return std::find(rows.begin(), rows.end(), place) != rows.end();
}
void UpdateKeyButtons(ControlPanel& p);
void ShowTab(ControlPanel& p, int tab);
void ToggleSettings(ControlPanel& p);
void EndSliderDrag(ControlPanel& p);
void ApplyLook(ControlPanel& p);
void ApplyOpacity(ControlPanel& p);
void SetGlass(ControlPanel& p, COLORREF color);
void ResetSettings(ControlPanel& p);
void PlaceSettings(ControlPanel& p);

void ShowNotice(ControlPanel& p, const std::string& text) {
    p.notice = text;
    p.noticeTime = GetTickCount();
    InvalidateRect(p.window, &kNoticeArea, FALSE);
}

// Only changes a control's text when it's different, so the window doesn't flicker.
void SetTextIfChanged(HWND control, const std::string& text) {
    char current[1024];
    GetWindowTextA(control, current, sizeof current);
    if (text != current) SetWindowTextA(control, text.c_str());
}

// ---------------------------------------------------------------- finding skills in the skill data

// The skill with this name in the skill data (ignoring "(PvP)" and small differences), or -1.
// The normal version is preferred over the PvP one.
int FindSkillInfo(const App& app, const std::string& name) {
    std::string wanted = Simplify(BaseName(name));
    int found = -1;
    for (int i = 0; i < (int)app.skillDB.skills.size(); i++) {
        if (app.dbSimple[i] != wanted) continue;
        if (!app.skillDB.skills[i].pvp) return i;
        if (found < 0) found = i;
    }
    return found;
}

// Skills whose names fit what's been typed: names starting with it first, then names with a word
// starting with it, then names containing it. PvP versions are left out (a skill on your list
// matches its PvP version anyway).
std::vector<int> SuggestSkills(const SkillDB& db, const std::string& typed, size_t most) {
    std::string want = Upper(Trim(typed));
    std::vector<int> found[3];
    if (want.size() < 2) return {};
    for (int i = 0; i < (int)db.skills.size(); i++) {
        const SkillInfo& s = db.skills[i];
        if (s.pvp || s.profession < 0) continue;
        std::string name = Upper(s.name);
        size_t at = name.find(want);
        if (at == std::string::npos) continue;
        int rank = at == 0 ? 0 : (name[at - 1] == ' ' || name[at - 1] == '"') ? 1 : 2;
        found[rank].push_back(i);
    }
    std::vector<int> result;
    for (auto& group : found) {
        std::sort(group.begin(), group.end(), [&](int a, int b) { return db.skills[a].name < db.skills[b].name; });
        for (int i : group)
            if (result.size() < most) result.push_back(i);
    }
    return result;
}

// ---------------------------------------------------------------- the list

// The rows that are selected in a list (hold Ctrl or Shift and click to select several).
std::vector<int> SelectedRowsOf(HWND list) {
    std::vector<int> rows;
    for (int row = ListView_GetNextItem(list, -1, LVNI_SELECTED); row >= 0; row = ListView_GetNextItem(list, row, LVNI_SELECTED))
        rows.push_back(row);
    return rows;
}

// The selected skills on My list, as places in the skill list (in the list's order). Skills are
// kept selected by name, so the selection survives the list being sorted or read again.
std::vector<int> SelectedRows(const ControlPanel& p) {
    std::vector<int> places;
    const std::vector<Skill>& skills = p.app->skills.skills;
    for (int i = 0; i < (int)skills.size(); i++)
        if (std::find(p.selected.begin(), p.selected.end(), skills[i].simple) != p.selected.end()) places.push_back(i);
    return places;
}

bool IsSelected(const ControlPanel& p, int place) {
    return place >= 0 && place < (int)p.app->skills.skills.size() &&
           std::find(p.selected.begin(), p.selected.end(), p.app->skills.skills[place].simple) != p.selected.end();
}

// Selects exactly these skills (places in the skill list).
void SelectSkills(ControlPanel& p, const std::vector<int>& places) {
    p.selected.clear();
    for (int place : places)
        if (place >= 0 && place < (int)p.app->skills.skills.size()) p.selected.push_back(p.app->skills.skills[place].simple);
    p.anchor = p.selected.empty() ? "" : p.selected.back();
    InvalidateRect(p.window, &kPageArea, FALSE);
}
// A small "?" picture for names that aren't a Guild Wars skill (so can never be seen in the game).
HBITMAP MakeUnknownIcon(int size) {
    HDC screen = GetDC(nullptr);
    HDC canvas = CreateCompatibleDC(screen);
    HBITMAP icon = CreateCompatibleBitmap(screen, size, size);
    HGDIOBJ previous = SelectObject(canvas, icon);
    RECT all = {0, 0, size, size};
    HBRUSH back = CreateSolidBrush(kListBack);
    FillRect(canvas, &all, back);
    DeleteObject(back);
    HFONT font = CreateFontA(-size * 3 / 4, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0,
                             "Segoe UI");
    HGDIOBJ previousFont = SelectObject(canvas, font);
    SetBkMode(canvas, TRANSPARENT);
    SetTextColor(canvas, kAccent);
    DrawTextA(canvas, "?", -1, &all, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(canvas, previousFont);
    DeleteObject(font);
    SelectObject(canvas, previous);
    DeleteDC(canvas);
    ReleaseDC(nullptr, screen);
    return icon;
}

// The list changed (or was read again): forget selected skills that are gone, look each skill up
// in the skill data once (for its icon), and draw My list and the Equipped tab again.
void FillList(ControlPanel& p) {
    const App& app = *p.app;
    const std::vector<Skill>& skills = app.skills.skills;
    std::vector<std::string> still;
    for (const std::string& name : p.selected)
        for (const Skill& s : skills)
            if (s.simple == name) {
                still.push_back(name);
                break;
            }
    p.selected = still;
    p.infoOf.assign(skills.size(), -1);
    for (int i = 0; i < (int)skills.size(); i++) p.infoOf[i] = FindSkillInfo(app, skills[i].name);
    InvalidateRect(p.window, &kPageArea, FALSE);
}
// Fills the saved lists box: Default, then the lists in the "lists" folder. The loaded one is chosen.
void FillListChoices(ControlPanel& p) {
    SendMessageA(p.listChoice, CB_RESETCONTENT, 0, 0);
    SendMessageA(p.listChoice, CB_ADDSTRING, 0, (LPARAM)kDefaultListName);
    for (const std::string& name : SavedListNames(*p.app)) SendMessageA(p.listChoice, CB_ADDSTRING, 0, (LPARAM)name.c_str());
    LRESULT at = SendMessageA(p.listChoice, CB_FINDSTRINGEXACT, (WPARAM)-1, (LPARAM)ListName(*p.app).c_str());
    SendMessageA(p.listChoice, CB_SETCURSEL, at == CB_ERR ? 0 : at, 0);
    InvalidateRect(p.window, &kBookCount, FALSE);  // the Encyclopedia tab names the loaded list
}

// ---------------------------------------------------------------- the words in the window

// Redraws whatever changed. Called about 10 times a second.
void UpdatePanelTexts(ControlPanel& p) {
    const App& app = *p.app;

#ifdef ITEM_TEST
    std::string title = app.paused ? "PixelSpike ITEM TEST - PAUSED" : "PixelSpike ITEM TEST";
#else
    std::string title = app.paused ? "PixelSpike - PAUSED" : "PixelSpike";
#endif
    if (title != p.title) {
        p.title = title;
        SetWindowTextA(p.window, title.c_str());  // the name in the taskbar
        RECT titleBand = {0, 0, kWindowWidth, kTitleHeight};
        InvalidateRect(p.window, &titleBand, FALSE);
    }
    if (app.status != p.status || app.detail != p.detail) {
        p.status = app.status;
        p.detail = app.detail;
        RECT both = {kStatusLine.left, kStatusLine.top, kDetailLine.right, kDetailLine.bottom};
        InvalidateRect(p.window, &both, FALSE);
    }
    // (A narrow window leaves the key's name off the Pause button.)
    std::string pauseKey = kWindowWidth < kUsualWidth - 40 ? "" : " (" + app.settings.pause.name + ")";
    SetTextIfChanged(p.pause, (app.paused ? "Resume" : "Pause") + pauseKey);
    SetTextIfChanged(p.nextFoeKey, app.choosingKeyFor == KeyTarget::NextFoe ? "Press a key..." : app.settings.nextFoe.name);
    SetTextIfChanged(p.pauseKey, app.choosingKeyFor == KeyTarget::Pause ? "Press a key..." : app.settings.pause.name);
    SetTextIfChanged(p.nearestItemKey, app.choosingKeyFor == KeyTarget::NearestItem ? "Press a key..." : app.settings.nearestItem.name);
    SetTextIfChanged(p.nextItemKey, app.choosingKeyFor == KeyTarget::NextItem ? "Press a key..." : app.settings.nextItem.name);
    SetTextIfChanged(p.interactKey, app.choosingKeyFor == KeyTarget::Interact ? "Press a key..." : app.settings.interact.name);


    if (p.resetTier >= 0 && GetTickCount() - p.resetTierAt > kResetConfirmMs) {  // a row's Reset wasn't clicked again in time
        p.resetTier = -1;
        InvalidateRect(p.window, &kPageArea, FALSE);
    }
    // While keys are being picked, the skill bar shows which ones: redraw it as they change.
    int choosing = (int)app.choosingKeyFor * 1000;
    for (WORD key : app.chosenKeys) choosing = choosing * 31 + key;
    for (WORD key : app.settings.barKeys) choosing = choosing * 37 + key;  // (and when the skill bar keys change in the settings file)
    if (choosing != p.shownChoosing) {
        p.shownChoosing = choosing;
        InvalidateRect(p.window, &kBarArea, FALSE);
    }
    UpdateKeyButtons(p);  // "Set keys for selected", or "Confirm (3)" and Cancel while skills are picked
    // The delay and miss boxes follow the settings (unless you're typing in one right now).
    HWND numberBoxes[] = {p.minDelay, p.maxDelay, p.missPct, p.rangeBox, p.holdBox};
    int numbers[] = {app.settings.delayMin, app.settings.delayMax, app.settings.missPercent, app.settings.range, app.settings.holdMs};
    for (int i = 0; i < 5; i++) {
        if (!numberBoxes[i]) continue;
        char typed[32];
        GetWindowTextA(numberBoxes[i], typed, sizeof typed);
        if (GetFocus() == numberBoxes[i] || atoi(typed) == numbers[i]) continue;
        p.filling = true;
        SetWindowTextA(numberBoxes[i], numbers[i] > 0 ? std::to_string(numbers[i]).c_str() : "");
        p.filling = false;
    }
    // Your skill bar: redraw it when a skill changes or starts or stops recharging.
    bool barChanged = app.game.haveBar != p.shownHaveBar;
    for (int i = 0; i < 8; i++) {
        barChanged |= app.game.bar[i].skill != p.shownBar[i].skill || app.game.bar[i].recharging != p.shownBar[i].recharging;
        p.shownBar[i] = app.game.bar[i];
    }
    p.shownHaveBar = app.game.haveBar;
    if (barChanged) InvalidateRect(p.window, &kBarArea, FALSE);

    int missed = app.stats.missedEnded + app.stats.missedUnreachable;
    if (app.stats.reacted != p.shownReacted || missed != p.shownMissed || app.stats.missedCooldown != p.shownCooldown) {
        p.shownReacted = app.stats.reacted;
        p.shownMissed = missed;
        p.shownCooldown = app.stats.missedCooldown;
        InvalidateRect(p.window, &kLogLabel, FALSE);
    }
    if (g_logCount != p.shownLog) {
        p.shownLog = g_logCount;
        InvalidateRect(p.window, &kLogArea, FALSE);
    }
    if (!p.notice.empty() && GetTickCount() - p.noticeTime >= 8000 && !PickingSkills(p)) {  // the message's time is up
        p.notice.clear();
        InvalidateRect(p.window, &kNoticeArea, FALSE);
    }
}

void DrawWords(HDC dc, HFONT font, COLORREF color, const std::string& text, RECT area, UINT how) {
    SelectObject(dc, font);
    SetTextColor(dc, color);
    DrawWide(dc, text, area, how);
}

// Darkens part of the picture (for a skill that's recharging).
void Darken(HDC dc, RECT area) {
    HDC dark = CreateCompatibleDC(dc);
    HBITMAP dot = CreateCompatibleBitmap(dc, 1, 1);
    HGDIOBJ previous = SelectObject(dark, dot);
    SetPixel(dark, 0, 0, RGB(0, 0, 0));
    BLENDFUNCTION blend = {AC_SRC_OVER, 0, 170, 0};  // 170 of 255 = two thirds black
    AlphaBlend(dc, area.left, area.top, area.right - area.left, area.bottom - area.top, dark, 0, 0, 1, 1, blend);
    SelectObject(dark, previous);
    DeleteObject(dot);
    DeleteDC(dark);
}

// Which slot of your skill bar (0 to 7) is at this point of the window, or -1.
int BarSlotAt(POINT point) {
    if (point.x < kBarArea.left || point.x >= kBarArea.right || point.y < kBarY || point.y >= kBarY + kBarIcon) return -1;
    int slot = (point.x - kLeft) / (kBarIcon + kBarGap);
    return slot >= 0 && slot < 8 ? slot : -1;
}

// Your skill bar as the game reports it: each skill's icon (dark while it recharges), with the
// key of that slot underneath. While keys are being chosen for a skill, the icons can be clicked
// to pick their keys: they get a bright edge, and the picked ones a gold edge and their turn.
void DrawSkillBar(ControlPanel& p, HDC dc) {
    const App& app = *p.app;
    bool picking = app.choosingKeyFor == KeyTarget::Selected;
    HBRUSH empty = CreateSolidBrush(kListBack);
    HBRUSH edge = CreateSolidBrush(picking ? kEdgeHot : kEdge), gold = CreateSolidBrush(kAccent);
    for (int slot = 0; slot < 8; slot++) {
        int x = kLeft + slot * (kBarIcon + kBarGap);
        RECT area = {x, kBarY, x + kBarIcon, kBarY + kBarIcon};
        FillRect(dc, &area, empty);
        auto found = app.skillDB.byId.find(app.game.bar[slot].skill);
        if (app.game.haveBar && found != app.skillDB.byId.end() && app.skillDB.skills[found->second].icon >= 0) {
            DrawImage(dc, app.skillDB.icons[app.skillDB.skills[found->second].icon], area);
            if (app.game.bar[slot].recharging && !picking) Darken(dc, area);
        }
        FrameRect(dc, &area, edge);
        int turn = 0;  // the place of this slot's key among the keys picked so far (0 = not picked)
        for (int i = 0; picking && slot < (int)app.settings.barKeys.size() && i < (int)app.chosenKeys.size(); i++)
            if (app.chosenKeys[i] == app.settings.barKeys[slot]) turn = i + 1;
        if (turn > 0) {
            RECT inner = area;
            FrameRect(dc, &inner, gold);
            InflateRect(&inner, -1, -1);
            FrameRect(dc, &inner, gold);
            RECT badge = {area.left, area.top, area.left + 16, area.top + 16};
            FillRect(dc, &badge, gold);
            DrawWords(dc, p.smallFont, kInk, std::to_string(turn), badge, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }
        RECT keyArea = {x, kBarY + kBarIcon + 2, x + kBarIcon, kBarY + kBarIcon + 22};
        std::string key = slot < (int)app.settings.barKeys.size() ? KeyName(app.settings.barKeys[slot]) : "";
        DrawWords(dc, p.smallFont, turn > 0 ? kAccent : kTextDim, key, keyArea, DT_CENTER | DT_SINGLELINE);
    }
    DeleteObject(empty);
    DeleteObject(edge);
    DeleteObject(gold);
}
// A dark box with a thin edge, behind a list or a typing box.
void DrawBox(HDC dc, RECT area, bool fill) {
    HBRUSH back = CreateSolidBrush(kListBack), edge = CreateSolidBrush(kEdge);
    if (fill) FillRect(dc, &area, back);
    FrameRect(dc, &area, edge);
    DeleteObject(back);
    DeleteObject(edge);
}

// The row of column names on top of a list. The column the list is sorted by is brighter and has
// a small arrow (up = A to Z, down = Z to A); the name under the mouse lights up.
void DrawHeader(HDC dc, HFONT font, RECT area, const HeaderColumn* columns, int count, int sortColumn, bool sortDown,
                int hotColumn) {
    HBRUSH back = CreateSolidBrush(kButtonDown), hot = CreateSolidBrush(kButton), line = CreateSolidBrush(kButton);
    FillRect(dc, &area, back);
    SelectObject(dc, font);
    int x = area.left;
    for (int i = 0; i < count; i++) {
        RECT cell = {x, area.top, i == count - 1 ? area.right : x + columns[i].width, area.bottom};
        if (i == hotColumn) FillRect(dc, &cell, hot);
        if (i > 0) {  // a short line between two names
            RECT divider = {cell.left, cell.top + 6, cell.left + 1, cell.bottom - 6};
            FillRect(dc, &divider, line);
        }
        bool sorted = i == sortColumn;
        RECT words = {cell.left + 8, cell.top, cell.right - (sorted ? 18 : 4), cell.bottom};
        SetTextColor(dc, sorted ? kText : i == hotColumn ? kText : kTextDim);
        DrawTextA(dc, columns[i].title, -1, &words, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        if (sorted) {
            SIZE size;
            GetTextExtentPoint32A(dc, columns[i].title, lstrlenA(columns[i].title), &size);
            int ax = std::min((int)words.left + (int)size.cx + 6, (int)cell.right - 14), ay = (cell.top + cell.bottom) / 2;
            POINT up[] = {{ax, ay + 2}, {ax + 8, ay + 2}, {ax + 4, ay - 3}};
            POINT down[] = {{ax, ay - 2}, {ax + 8, ay - 2}, {ax + 4, ay + 3}};
            HBRUSH arrow = CreateSolidBrush(kAccent);
            HPEN pen = CreatePen(PS_SOLID, 1, kAccent);
            HGDIOBJ oldBrush = SelectObject(dc, arrow), oldPen = SelectObject(dc, pen);
            Polygon(dc, sortDown ? down : up, 3);
            SelectObject(dc, oldBrush);
            SelectObject(dc, oldPen);
            DeleteObject(arrow);
            DeleteObject(pen);
        }
        x += columns[i].width;
    }
    RECT under = {area.left, area.bottom - 1, area.right, area.bottom};
    FillRect(dc, &under, line);
    DeleteObject(back);
    DeleteObject(hot);
    DeleteObject(line);
}

// Which column name of a header the point is on, or -1.
int HeaderColumnAt(RECT area, const HeaderColumn* columns, int count, POINT point) {
    if (!PtInRect(&area, point)) return -1;
    int x = area.left;
    for (int i = 0; i < count; i++) {
        x += columns[i].width;
        if (point.x < x || i == count - 1) return i;
    }
    return -1;
}

// ---------------------------------------------------------------- My list
// Your skills, grouped by priority, in one of two views:
//   List   a group for each priority (Rez, High, Medium, Low, then the skills without one), with a
//          line for each skill: its tick box (on / off), icon, name, priority and keys. Clicking a
//          group's name folds it away. The column names on top sort the skills inside each group.
//   Board  a row for each priority with a slot for every skill it can hold, then the "bench":
//          the skills without a priority. Each skill shows its icon, name and keys.
// In both: click a skill to select it (Ctrl or Shift for several). Click a skill's priority (the
// list) or right-click a skill for a small menu. Drag skills onto another group or row to give
// them that priority, or onto a skill of a full one to swap the two. On the board, click a row's
// name or a free slot to move the selected skills there. Keys 1 to 4 give the selected skills Rez
// to Low, 0 takes their priority away. Double-click a skill to set its keys.

// Something drawn on My list that can be clicked.
enum ListBoxKind { BoxSkill = 1, BoxGroup, BoxEmpty, BoxLabel, BoxFree, BoxBand, BoxReset };  // (BoxReset: a row's Reset button)
struct ListBox {
    int kind = 0;     // a ListBoxKind (0 = nothing)
    int place = -1;   // BoxSkill: the skill (its place in the skill list)
    int tier = 0;     // the priority it belongs to (0 = none)
    RECT area = {};
};

bool BoardView(const ControlPanel& p) {
    return p.app->settings.gridView;
}

// A skill's place in the skill data (for its icon), or -1.
int InfoOf(const ControlPanel& p, int place) {
    if (place >= 0 && place < (int)p.infoOf.size()) return p.infoOf[place];
    return place >= 0 && place < (int)p.app->skills.skills.size() ? FindSkillInfo(*p.app, p.app->skills.skills[place].name) : -1;
}

// The order of the groups: Rez, High, Medium, Low, then the skills without a priority (the other
// way round after a second click on the Priority column).
std::vector<int> GroupOrder(const ControlPanel& p) {
    std::vector<int> order = {1, 2, 3, 4, 0};
    if (!BoardView(p) && p.listSort == ListColTier && p.listSortDown) std::reverse(order.begin(), order.end());
    return order;
}

// The skills with this priority, as places in the skill list: in the list's order, or (in the
// list) sorted by the column that was clicked.
std::vector<int> GroupPlaces(const ControlPanel& p, int tier) {
    const std::vector<Skill>& skills = p.app->skills.skills;
    std::vector<int> places;
    for (int i = 0; i < (int)skills.size(); i++)
        if (skills[i].tier == tier) places.push_back(i);
    if (BoardView(p) || p.listSort == ListColTier) return places;
    std::stable_sort(places.begin(), places.end(), [&](int a, int b) {
        std::string x = p.listSort == ListColSkill ? Upper(skills[a].name) : skills[a].keyName;
        std::string y = p.listSort == ListColSkill ? Upper(skills[b].name) : skills[b].keyName;
        return p.listSortDown ? x > y : x < y;
    });
    return places;
}

// Where My list's skills are drawn: under the column names (the list), or the whole box (the board).
RECT ListContent(const ControlPanel& p) {
    return {kListArea.left, BoardView(p) ? kListHeader.top : kListArea.top, kListArea.right, kListArea.bottom};
}

// Everything on My list that can be clicked, where it is now (scrolled), top to bottom. `height`
// gets the height of all of it, to know how far it can be scrolled.
std::vector<ListBox> LayOutList(const ControlPanel& p, int& height) {
    std::vector<ListBox> boxes;
    RECT area = ListContent(p);
    int left = area.left + 1, right = area.right - 10;  // (room for the scroll bar on the right)
    int y = area.top - p.listScroll;
    bool resets = !PickingSkills(p);  // (each priority with skills in it has a Reset button, except while picking skills)
    if (!BoardView(p)) {
        for (int tier : GroupOrder(p)) {
            std::vector<int> places = GroupPlaces(p, tier);
            boxes.push_back({BoxGroup, -1, tier, {left, y, right, y + kGroupHeight}});
            if (resets && tier > 0 && !places.empty())  // at the right end of the group's name line
                boxes.push_back({BoxReset, -1, tier, {right - 66, y + 5, right - 8, y + kGroupHeight - 5}});
            y += kGroupHeight;
            if (p.collapsed[tier]) continue;
            if (places.empty()) {
                boxes.push_back({BoxEmpty, -1, tier, {left, y, right, y + kEmptyRowHeight}});
                y += kEmptyRowHeight;
            }
            for (int place : places) {
                boxes.push_back({BoxSkill, place, tier, {left, y, right, y + kRowHeight}});
                y += kRowHeight;
            }
        }
    } else {
        int cell = (right - left - kBoardLabelWidth) / 5;
        for (int tier : {1, 2, 3, 4, 0}) {
            std::vector<int> places = GroupPlaces(p, tier);
            int slots = tier > 0 ? TierSize(tier) : std::max(5, ((int)places.size() + 4) / 5 * 5);
            int rows = (slots + 4) / 5, top = y;
            boxes.push_back({BoxLabel, -1, tier, {left, y, left + kBoardLabelWidth, y + rows * kBoardRowHeight}});
            if (resets && tier > 0 && !places.empty())  // under the row's name and how full it is
                boxes.push_back({BoxReset, -1, tier, {left + 10, y + 40, left + 66, y + 58}});
            for (int i = 0; i < slots; i++) {
                int x = left + kBoardLabelWidth + (i % 5) * cell, tileTop = y + (i / 5) * kBoardRowHeight;
                RECT tile = {x, tileTop, x + cell, tileTop + kBoardRowHeight};
                if (i < (int)places.size()) boxes.push_back({BoxSkill, places[i], tier, tile});
                else if (tier > 0) boxes.push_back({BoxFree, -1, tier, tile});
            }
            y += rows * kBoardRowHeight;
            boxes.push_back({BoxBand, -1, tier, {left, top, right, y}});  // (the whole row: dropping anywhere on it)
        }
    }
    height = y + p.listScroll - area.top;
    return boxes;
}

int MostListScroll(const ControlPanel& p) {
    int height = 0;
    LayOutList(p, height);
    RECT area = ListContent(p);
    return std::max(0, height - (int)(area.bottom - area.top));
}

// What's at this point of My list (kind 0 = nothing). A skill, slot or name wins over its row.
ListBox ListBoxAt(const ControlPanel& p, POINT point) {
    RECT area = ListContent(p);
    if (p.tab != TabList || !PtInRect(&area, point)) return {};
    int height = 0, bestRank = 0;
    ListBox best;
    for (const ListBox& box : LayOutList(p, height)) {
        if (!PtInRect(&box.area, point)) continue;
        int rank = box.kind == BoxBand ? 1 : box.kind == BoxReset ? 3 : 2;
        if (rank > bestRank) {
            best = box;
            bestRank = rank;
        }
    }
    return best;
}

// The skills as they're shown, top to bottom (for Shift+click).
std::vector<int> ShownPlaces(const ControlPanel& p) {
    int height = 0;
    std::vector<int> places;
    for (const ListBox& box : LayOutList(p, height))
        if (box.kind == BoxSkill) places.push_back(box.place);
    return places;
}

int ListColumnX(int column) {
    int x = kListArea.left + 1;
    for (int i = 0; i < column; i++) x += kListColumns[i].width;
    return x;
}
// On the list: whether a point of a skill's line is on its priority, or on its tick box.
bool OnChip(const ControlPanel& p, const ListBox& box, POINT point) {
    return !BoardView(p) && box.kind == BoxSkill && point.x >= ListColumnX(ListColTier) && point.x < ListColumnX(ListColKeys);
}
bool OnTick(const ControlPanel& p, const ListBox& box, POINT point) {
    return !BoardView(p) && box.kind == BoxSkill && point.x < box.area.left + 30;
}

// How wide some text is in this font.
int TextWidth(HDC dc, HFONT font, const std::string& utf8) {
    SelectObject(dc, font);
    int size = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, nullptr, 0);
    std::wstring wide(size > 0 ? size : 1, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, &wide[0], size);
    SIZE extent = {};
    GetTextExtentPoint32W(dc, wide.c_str(), (int)wcslen(wide.c_str()), &extent);
    return extent.cx;
}

// A frame `thickness` dots thick, inside `area`.
void DrawFrame(HDC dc, RECT area, COLORREF color, int thickness) {
    HBRUSH brush = CreateSolidBrush(color);
    for (int i = 0; i < thickness; i++) {
        FrameRect(dc, &area, brush);
        InflateRect(&area, -1, -1);
    }
    DeleteObject(brush);
}

// A small tick box: a dark square, with a tick when it's ticked.
void DrawSmallTick(HDC dc, RECT box, bool ticked, COLORREF tick, COLORREF edge) {
    DrawRounded(dc, box, kListBack, edge, 5);
    if (!ticked) return;
    HPEN pen = CreatePen(PS_SOLID, 2, tick);
    HGDIOBJ old = SelectObject(dc, pen);
    MoveToEx(dc, box.left + 4, box.top + 9, nullptr);
    LineTo(dc, box.left + 7, box.top + 12);
    LineTo(dc, box.left + 13, box.top + 5);
    SelectObject(dc, old);
    DeleteObject(pen);
}

// A skill's icon (a "?" for a name that isn't a Guild Wars skill), darker while it's switched off.
void DrawSkillIcon(const ControlPanel& p, HDC dc, int place, RECT area) {
    const App& app = *p.app;
    int info = InfoOf(p, place);
    DrawBox(dc, area, true);
    if (info >= 0 && app.skillDB.skills[info].icon >= 0) DrawImage(dc, app.skillDB.icons[app.skillDB.skills[info].icon], area);
    else DrawWords(dc, p.font, kAccent, "?", area, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    if (!app.skills.skills[place].enabled) Darken(dc, area);
}

// The highlight behind a skill: picked for its keys (gold), selected, or under the mouse.
void DrawSkillBack(ControlPanel& p, HDC dc, int place, RECT inner) {
    if (PickingSkills(p) && IsPicked(p, place)) DrawRounded(dc, inner, kButton, kAccent, 8);
    else if (!PickingSkills(p) && IsSelected(p, place)) DrawRounded(dc, inner, kButton, kEdgeHot, 8);
    else if (p.hotItem == place) DrawRounded(dc, inner, kHover, kHover, 8);
    if (p.dragging && p.dropSwap == place) DrawFrame(dc, inner, kAccent, 2);  // "let go to swap with this one"
}

// A skill's line on the list: tick box (or, while picking skills for their keys, a gold tick),
// icon, name, its priority as a small coloured label that opens the priority menu, and its keys.
void PaintListLine(ControlPanel& p, HDC dc, const ListBox& box) {
    const Skill& s = p.app->skills.skills[box.place];
    RECT r = box.area;
    bool picking = PickingSkills(p), active = s.enabled && s.tier > 0;
    DrawSkillBack(p, dc, box.place, {r.left + 2, r.top + 1, r.right - 2, r.bottom - 1});
    int middle = (r.top + r.bottom) / 2;
    RECT tick = {r.left + 8, middle - 9, r.left + 26, middle + 9};
    if (picking) DrawSmallTick(dc, tick, IsPicked(p, box.place), kAccent, IsPicked(p, box.place) ? kAccent : kButtonHot);
    else DrawSmallTick(dc, tick, s.enabled, kAccent, kEdge);
    DrawSkillIcon(p, dc, box.place, {r.left + 34, r.top + 4, r.left + 60, r.top + 30});
    int tierX = ListColumnX(ListColTier), keysX = ListColumnX(ListColKeys);
    DrawWords(dc, p.font, active ? kText : kTextDim, s.name, {r.left + 68, r.top, tierX - 6, r.bottom},
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
    std::string tierText = s.tier > 0 ? TierName(s.tier) : "None";
    COLORREF tierColor = s.tier > 0 ? TierColor(s.tier) : kTextDim;
    int chipWidth = std::min(TextWidth(dc, p.smallFont, tierText) + 30, keysX - tierX - 10);
    RECT chip = {tierX + 4, r.top + 6, tierX + 4 + chipWidth, r.bottom - 6};
    bool chipHot = p.hotItem == box.place && p.hotChip && !picking;
    DrawRounded(dc, chip, chipHot ? kButtonHot : kButtonDown, s.tier > 0 ? tierColor : kButtonHot, 12);
    DrawWords(dc, p.smallFont, tierColor, tierText, {chip.left + 10, chip.top, chip.right - 16, chip.bottom},
              DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    DrawWords(dc, p.smallFont, kTextDim, "\xE2\x96\xBE", {chip.right - 17, chip.top, chip.right - 5, chip.bottom},
              DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    std::string keys = s.keyName.empty() ? "no key" : s.keyName;
    DrawWords(dc, p.font, s.keyName.empty() ? kAccent : active ? kText : kTextDim, keys, {keysX + 4, r.top, r.right - 4, r.bottom},
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
}

// A skill on the board: icon (with an edge in its priority's colour and its keys on the corner)
// and its name underneath.
void PaintBoardTile(ControlPanel& p, HDC dc, const ListBox& box) {
    const Skill& s = p.app->skills.skills[box.place];
    RECT r = box.area;
    bool active = s.enabled && s.tier > 0;
    DrawSkillBack(p, dc, box.place, {r.left + 3, r.top + 3, r.right - 3, r.bottom - 3});
    int x = (r.left + r.right - kBoardIcon) / 2;
    RECT icon = {x, r.top + 7, x + kBoardIcon, r.top + 7 + kBoardIcon};
    DrawSkillIcon(p, dc, box.place, icon);
    DrawFrame(dc, {icon.left - 1, icon.top - 1, icon.right + 1, icon.bottom + 1}, s.tier > 0 ? TierColor(s.tier) : kButtonHot, 1);
    if (!s.keyName.empty()) {  // the keys, on a small dark label on the icon's corner
        int right = std::min((int)icon.right + 10, (int)r.right - 4);
        int width = std::min(TextWidth(dc, p.smallFont, s.keyName) + 8, right - (int)r.left - 4);
        RECT label = {right - width, icon.bottom - 9, right, icon.bottom + 7};
        HBRUSH dark = CreateSolidBrush(kOutside);
        FillRect(dc, &label, dark);
        DeleteObject(dark);
        DrawWords(dc, p.smallFont, kAccent, s.keyName, label, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    }
    if (PickingSkills(p) && IsPicked(p, box.place)) {  // a gold tick on the other corner
        RECT tick = {icon.left - 8, icon.top - 5, icon.left + 10, icon.top + 13};
        DrawSmallTick(dc, tick, true, kAccent, kAccent);
    }
    DrawWords(dc, p.smallFont, active ? kText : kTextDim, s.name, {r.left + 4, icon.bottom + 7, r.right - 4, icon.bottom + 24},
              DT_CENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
}

void PaintMyList(ControlPanel& p, HDC canvas) {
    RECT area = ListContent(p);
    HBRUSH back = CreateSolidBrush(kListBack);
    FillRect(canvas, &area, back);
    DeleteObject(back);
    int most = MostListScroll(p);
    p.listScroll = std::max(0, std::min(p.listScroll, most));
    int height = 0;
    std::vector<ListBox> boxes = LayOutList(p, height);
    bool picking = PickingSkills(p), board = BoardView(p);
    int saved = SaveDC(canvas);
    IntersectClipRect(canvas, area.left, area.top, area.right, area.bottom);
    SetBkMode(canvas, TRANSPARENT);
    HBRUSH line = CreateSolidBrush(kButtonDown);
    for (const ListBox& box : boxes) {
        RECT r = box.area;
        if (r.bottom <= area.top || r.top >= area.bottom) continue;
        bool dropHere = p.dragging && p.dropSwap < 0 && p.dropTier == box.tier;
        COLORREF tierColor = box.tier > 0 ? TierColor(box.tier) : kTextDim;
        int count = box.kind == BoxGroup || box.kind == BoxLabel ? (int)GroupPlaces(p, box.tier).size() : 0;
        switch (box.kind) {
        case BoxGroup: {  // a group's name: the fold arrow, the name in its colour, how full it is
            FillRect(canvas, &r, line);
            if (p.hotTier == box.tier) DrawFrame(canvas, r, kButtonHot, 1);
            if (dropHere) DrawFrame(canvas, r, box.tier > 0 ? tierColor : kEdgeHot, 2);
            DrawWords(canvas, p.font, kTextDim, p.collapsed[box.tier] ? "\xE2\x96\xB8" : "\xE2\x96\xBE", {r.left + 6, r.top, r.left + 24, r.bottom},
                      DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            std::string name = box.tier > 0 ? TierName(box.tier) : "No priority";
            DrawWords(canvas, p.titleFont, tierColor, name, {r.left + 26, r.top, r.right, r.bottom}, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            std::string note = box.tier > 0 ? std::to_string(count) + "/" + std::to_string(TierSize(box.tier)) +
                                                  (count >= TierSize(box.tier) ? "   full" : "")
                                            : std::to_string(count) + "   not reacted to";
            int noteX = r.left + 36 + TextWidth(canvas, p.titleFont, name);
            DrawWords(canvas, p.smallFont, kTextDim, note, {noteX, r.top, r.right - 8, r.bottom}, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            if (picking && count > 0)
                DrawWords(canvas, p.smallFont, kAccent, "click to pick all", {noteX, r.top, r.right - 10, r.bottom},
                          DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
            break;
        }
        case BoxEmpty:
            DrawWords(canvas, p.smallFont, kTextDim, "Empty: drag skills here, or use a skill's priority menu.",
                      {r.left + 34, r.top, r.right - 8, r.bottom}, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            break;
        case BoxSkill:
            if (board) PaintBoardTile(p, canvas, box);
            else PaintListLine(p, canvas, box);
            if (!board) {
                RECT under = {r.left + 34, r.bottom - 1, r.right - 4, r.bottom};
                FillRect(canvas, &under, line);
            }
            break;
        case BoxLabel: {  // a board row's name and how full it is (click it to move the selected skills there)
            bool canMove = picking ? count > 0 : !p.selected.empty();
            RECT inner = {r.left + 3, r.top + 6, r.right - 3, r.top + kBoardRowHeight - 6};
            if (p.hotTier == box.tier && canMove) DrawRounded(canvas, inner, kButton, kEdgeHot, 8);
            DrawWords(canvas, p.titleFont, tierColor, box.tier > 0 ? TierName(box.tier) : "Bench", {r.left + 10, r.top + 4, r.right, r.top + 24},
                      DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            std::string note = box.tier > 0 ? std::to_string(count) + "/" + std::to_string(TierSize(box.tier)) : std::to_string(count);
            DrawWords(canvas, p.smallFont, kTextDim, note, {r.left + 10, r.top + 23, r.right, r.top + 38}, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            break;
        }
        case BoxReset: {  // a row's Reset button: "Sure?" after the first click
            bool armed = p.resetTier == box.tier && GetTickCount() - p.resetTierAt <= kResetConfirmMs;
            COLORREF base = p.hotReset == box.tier ? kButtonHot : kButton;
            FillRoundGradient(canvas, r, 8, Shade(base, 22), base);
            DrawRoundEdge(canvas, r, armed ? kAccent : p.hotReset == box.tier ? kEdgeHot : kEdge, 8);
            DrawWords(canvas, p.smallFont, armed ? kAccent : kText, armed ? "Sure?" : "Reset", r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            break;
        }
        case BoxFree: {  // a free slot of a priority (click it to move the selected skills there)
            int x = (r.left + r.right - kBoardIcon) / 2;
            RECT slot = {x, r.top + 7, x + kBoardIcon, r.top + 7 + kBoardIcon};
            DrawRounded(canvas, slot, kListBack, kButtonHot, 8);
            if (!picking && !p.selected.empty())
                DrawWords(canvas, p.font, p.hotTier == box.tier ? kText : kTextDim, "+", slot, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            break;
        }
        case BoxBand: {  // a whole board row: a line on top, and its edge while skills are dragged onto it
            if (box.tier != 1) {
                RECT top = {r.left, r.top, r.right, r.top + 1};
                FillRect(canvas, &top, line);
            }
            if (dropHere) DrawFrame(canvas, {r.left + 1, r.top + 1, r.right - 1, r.bottom - 1}, box.tier > 0 ? tierColor : kEdgeHot, 2);
            if (box.tier == 0 && GroupPlaces(p, 0).empty())
                DrawWords(canvas, p.smallFont, kTextDim, "Skills without a priority wait here.", {r.left + kBoardLabelWidth + 8, r.top, r.right - 8, r.bottom},
                          DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            break;
        }
        }
    }
    DeleteObject(line);
    if (most > 0) {  // a thin bar on the right shows where you are
        int track = area.bottom - area.top - 8, length = std::max(24, track * (int)(area.bottom - area.top) / std::max(1, height));
        int top = area.top + 4 + (track - length) * p.listScroll / most;
        RECT bar = {area.right - 7, top, area.right - 3, top + length};
        HBRUSH thumb = CreateSolidBrush(kButtonHot);
        FillRect(canvas, &bar, thumb);
        DeleteObject(thumb);
    }
    RestoreDC(canvas, saved);
}

// The small menu. It's drawn in a window of its own (so it shows over the buttons and boxes it
// covers), but with the main window's coordinates, like everything else.
void PaintPopup(ControlPanel& p, HDC canvas) {
    if (!p.popup.open) return;
    RECT r = p.popup.area;
    HBRUSH back = CreateSolidBrush(kPanel);
    FillRect(canvas, &r, back);
    DeleteObject(back);
    DrawRounded(canvas, r, kMenuBack, kEdge, 8);
    SetBkMode(canvas, TRANSPARENT);
    int y = r.top + 4;
    for (int i = 0; i < (int)p.popup.items.size(); i++) {
        const PopupItem& item = p.popup.items[i];
        if (item.action == 0) {  // a line between groups of items
            RECT between = {r.left + 8, y + 4, r.right - 8, y + 5};
            HBRUSH edge = CreateSolidBrush(kButtonHot);
            FillRect(canvas, &between, edge);
            DeleteObject(edge);
            y += kPopupLineHeight;
            continue;
        }
        RECT row = {r.left + 4, y, r.right - 4, y + kPopupItemHeight};
        if (i == p.popup.hot && item.enabled) DrawRounded(canvas, row, kButtonHot, kButtonHot, 6);
        if (item.checked) DrawWords(canvas, p.font, kAccent, "\xE2\x9C\x93", {row.left + 4, row.top, row.left + 22, row.bottom}, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        COLORREF color = !item.enabled ? kDisabled : item.color ? item.color : kText;
        DrawWords(canvas, p.font, color, item.text, {row.left + 26, row.top, row.right - 8, row.bottom}, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        DrawWords(canvas, p.smallFont, item.enabled ? kTextDim : kDisabled, item.note, {row.left + 26, row.top, row.right - 8, row.bottom},
                  DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
        y += kPopupItemHeight;
    }
}

// The My list tab: the saved lists, the Add a skill box, the column names (the list), the skills
// and the log.
void PaintListPage(ControlPanel& p, HDC canvas) {
    DrawWords(canvas, p.font, kText, "List:", kListChoiceLabel, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    DrawBox(canvas, kAddBox, true);
    RECT around = {kListHeader.left, kListHeader.top, kListArea.right, kListArea.bottom};
    InflateRect(&around, 1, 1);
    if (!BoardView(p))
        DrawHeader(canvas, p.smallFont, kListHeader, kListColumns, kListColumnCount, p.listSort, p.listSortDown,
                   p.tab == TabList ? p.hotHeader : -1);
    PaintMyList(p, canvas);
    DrawBox(canvas, around, false);

    RECT logTitleArea = {kLogLabel.left, kLogLabel.top, kLogLabel.right - 250, kLogLabel.bottom};
    DrawWords(canvas, p.font, kTextDim, "What PixelSpike did (log.txt):", logTitleArea, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
    const SessionStats& st = p.app->stats;
    std::string statsText = "Hits: " + std::to_string(st.reacted) + "  Missed: " +
                            std::to_string(st.missedEnded + st.missedUnreachable) +
                            "  CD: " + std::to_string(st.missedCooldown) + "  Late: " + std::to_string(st.lateOnPurpose);
    RECT statsArea = {kLogLabel.right - 250, kLogLabel.top, kLogLabel.right, kLogLabel.bottom};
    DrawWords(canvas, p.smallFont, kAccent, statsText, statsArea, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
    // The newest lines that fit.
    size_t fit = (size_t)(kLogArea.bottom - kLogArea.top) / 20;
    int y = kLogArea.top;
    for (size_t i = g_recentLog.size() > fit ? g_recentLog.size() - fit : 0; i < g_recentLog.size(); i++) {
        RECT area = {kLogArea.left, y, kLogArea.right, y + 20};
        DrawWords(canvas, p.smallFont, kText, g_recentLog[i], area, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
        y += 20;
    }
}
// The place on your list of the skill with this name (ignoring "(PvP)"), or -1.
int ListRowOfSkill(const App& app, const std::string& skillName) {
    std::string simple = Simplify(BaseName(skillName));
    for (int i = 0; i < (int)app.skills.skills.size(); i++)
        if (app.skills.skills[i].simple == simple) return i;
    return -1;
}

// The Encyclopedia tab: the search box's frame, and everything about the selected skill.
void PaintBookPage(ControlPanel& p, HDC canvas) {
    const App& app = *p.app;
    DrawBox(canvas, kBookSearchBox, true);
    DrawHeader(canvas, p.smallFont, kBookHeader, kBookColumns, kBookColumnCount, p.bookSort, p.bookSortDown,
               p.tab == TabBook ? p.hotHeader : -1);
    RECT around = {kBookHeader.left, kBookHeader.top, kBookListArea.right, kBookListArea.bottom};
    InflateRect(&around, 1, 1);
    DrawBox(canvas, around, false);

    std::string count = std::to_string(p.bookRows.size()) + (p.bookRows.size() == 1 ? " skill" : " skills") +
                        " shown. Adds to the list \"" + ListName(app) + "\".";
    DrawWords(canvas, p.smallFont, kTextDim, count, kBookCount, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

    int top = kBookDetail.top;
    if (p.bookShown < 0 || p.bookShown >= (int)app.topSkills.size()) {
        RECT area = {kLeft, top, kRight, top + 48};
        DrawWords(canvas, p.font, kTextDim, "No skill fits. Clear the search box, or pick \"All professions\" and \"All types\".",
                  area, DT_LEFT | DT_WORDBREAK);
        return;
    }
    const TopSkillEntry& e = app.topSkills[p.bookShown];
    const SkillInfo* s = (e.dbIndex >= 0 && e.dbIndex < (int)app.skillDB.skills.size()) ? &app.skillDB.skills[e.dbIndex] : nullptr;
    RECT iconArea = {kLeft, top, kLeft + 44, top + 44};
    DrawBox(canvas, iconArea, true);
    if (s && s->icon >= 0) DrawImage(canvas, app.skillDB.icons[s->icon], iconArea);
    RECT nameArea = {kLeft + 54, top, kRight, top + 24};
    DrawWords(canvas, p.titleFont, (s && s->elite) ? kAccent : kText, e.skillName, nameArea,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    int row = ListRowOfSkill(app, e.skillName);
    std::string onList = "Not on your list.";
    if (row >= 0) {
        const Skill& listed = app.skills.skills[row];
        onList = "On your list: " + (listed.keyName.empty() ? std::string("no key") : "presses " + listed.keyName) +
                 (listed.enabled ? "." : " (switched off).");
    }
    RECT onListArea = {kLeft + 54, top + 24, kRight, top + 44};
    DrawWords(canvas, p.smallFont, kTextDim, onList, onListArea, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    int up = kBookDetail.bottom - kBookDetail.top < 170 ? 20 : 0;  // a short window leaves the "Rank #2..." line out
    RECT metaArea = {kLeft, top + 46, kRight, top + 66};
    if (!up) DrawWords(canvas, p.smallFont, kAccent, SkillMetaLine(e), metaArea, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    RECT kindArea = {kLeft, top + 66 - up, kRight, top + 86 - up};
    DrawWords(canvas, p.font, kText, s ? SkillKindLine(*s) : std::string(ProfessionName(e.profession)), kindArea,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    RECT costArea = {kLeft, top + 86 - up, kRight, top + 106 - up};
    DrawWords(canvas, p.font, kAccent, s ? SkillCostLine(*s) : "", costArea,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    // The description: in the normal letters if it fits, in the smaller ones if it's long.
    std::string desc = s ? s->description : "";
    RECT textArea = {kLeft, top + 110 - up, kRight, kBookDetail.bottom};
    RECT needed = textArea;
    std::wstring wide(desc.begin(), desc.end());
    SelectObject(canvas, p.font);
    DrawTextW(canvas, wide.c_str(), -1, &needed, DT_LEFT | DT_WORDBREAK | DT_CALCRECT);
    bool fits = needed.bottom <= textArea.bottom;
    DrawWords(canvas, fits ? p.font : p.smallFont, kText, desc, textArea, DT_LEFT | DT_WORDBREAK);
}

// ---------------------------------------------------------------- the Equipped tab
// Your loadout at a glance: one row per tier, with a slot for every skill the tier can hold.
// A filled slot shows the skill's icon, its name and the keys that answer it; a free slot is a
// faint outline. Nothing is changed here except keys: click a skill (or "Set keys for selected")
// to pick skills and give them keys. Priorities are set on the My list tab.

// The skills in a tier, as places in the skill list, in the list's order.
std::vector<int> TierPlaces(const App& app, int tier) {
    std::vector<int> places;
    for (int i = 0; i < (int)app.skills.skills.size(); i++)
        if (app.skills.skills[i].tier == tier) places.push_back(i);
    return places;
}

// Where a tier's slot is: the whole cell, and the icon inside it.
RECT EquipCell(int tier, int index) {
    int x = kLeft + kEquipLabelWidth + index * kEquipCell, y = kEquipRowsTop + (tier - 1) * kEquipRowHeight;
    return {x, y, x + kEquipCell, y + kEquipRowHeight - 6};
}
RECT EquipIconArea(RECT cell) {
    int x = (cell.left + cell.right - kEquipIcon) / 2;
    int top = cell.top + (kEquipCompact ? 1 : 4);
    return {x, top, x + kEquipIcon, top + kEquipIcon};
}

// The equipped skill at this point of the window (its place in the skill list), or -1.
int EquipSkillAt(const ControlPanel& p, POINT point) {
    if (p.tab != TabEquipped) return -1;
    for (int tier = 1; tier <= kTierCount; tier++) {
        std::vector<int> places = TierPlaces(*p.app, tier);
        for (int i = 0; i < (int)places.size() && i < TierSize(tier); i++) {
            RECT cell = EquipCell(tier, i);
            if (PtInRect(&cell, point)) return places[i];
        }
    }
    return -1;
}

// The row whose name is at this point of the Equipped tab (1 to 4), or -1. While skills are being
// picked for their keys, clicking a row's name picks the whole row.
int EquipLabelAt(const ControlPanel& p, POINT point) {
    if (p.tab != TabEquipped || point.x < kLeft || point.x >= kLeft + kEquipLabelWidth) return -1;
    for (int tier = 1; tier <= kTierCount; tier++) {
        int top = kEquipRowsTop + (tier - 1) * kEquipRowHeight;
        if (point.y >= top && point.y < top + kEquipRowHeight - 6) return tier;
    }
    return -1;
}

void PaintEquippedPage(ControlPanel& p, HDC canvas) {
    const App& app = *p.app;
    const std::vector<Skill>& skills = app.skills.skills;
    int active = 0;
    for (const Skill& s : skills) active += s.enabled && s.tier > 0 ? 1 : 0;
    std::string count = std::to_string(active) + " of " + std::to_string(kMostActive) + " equipped";
    DrawWords(canvas, p.font, kAccent, count, kEquipWords, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    SIZE countSize;
    SelectObject(canvas, p.font);
    GetTextExtentPoint32A(canvas, count.c_str(), (int)count.size(), &countSize);
    RECT hintArea = {kEquipWords.left + (int)countSize.cx + 14, kEquipWords.top, kRight - (PickingSkills(p) ? 224 : 200), kEquipWords.bottom};
    std::string hint = PickingSkills(p) ? "Click skills to pick them."
                       : active == 0    ? "Give skills a priority on My list."
                                        : "Click a skill to set its keys.";
    if (hintArea.right - hintArea.left > 120 && !PickingSkills(p))  // (no room for it in a narrow window; while picking the line at the bottom says it)
        DrawWords(canvas, p.smallFont, PickingSkills(p) ? kAccent : kTextDim, hint, hintArea,
                  DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

    HBRUSH line = CreateSolidBrush(kButton), edge = CreateSolidBrush(kEdge), hotEdge = CreateSolidBrush(kEdgeHot);
    for (int tier = 1; tier <= kTierCount; tier++) {
        int top = kEquipRowsTop + (tier - 1) * kEquipRowHeight;
        RECT divider = {kLeft, top - 5, kRight, top - 4};
        FillRect(canvas, &divider, line);
        std::vector<int> places = TierPlaces(app, tier);

        // The tier's name in its colour, with how full it is underneath.
        int labelTop = kEquipCompact ? top + 2 : top + 8;
        if (PickingSkills(p) && p.hotTier == tier && !places.empty()) {  // "click to pick this row"
            RECT label = {kLeft - 4, labelTop - 4, kLeft + kEquipLabelWidth - 6, labelTop + 46};
            DrawRounded(canvas, label, kButton, kEdgeHot, 8);
        }
        RECT nameArea = {kLeft, labelTop, kLeft + kEquipLabelWidth, labelTop + 24};
        DrawWords(canvas, p.titleFont, TierColor(tier), TierName(tier), nameArea, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        RECT countArea = {kLeft, labelTop + 24, kLeft + kEquipLabelWidth, labelTop + 42};
        DrawWords(canvas, p.smallFont, kTextDim, std::to_string(places.size()) + "/" + std::to_string(TierSize(tier)),
                  countArea, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        for (int i = 0; i < TierSize(tier); i++) {
            RECT cell = EquipCell(tier, i), iconArea = EquipIconArea(cell);
            if (i >= (int)places.size()) {  // a free slot
                DrawRounded(canvas, iconArea, kPanel, kButtonHot, 8);
                continue;
            }
            const Skill& s = skills[places[i]];
            int info = FindSkillInfo(app, s.name);
            DrawBox(canvas, iconArea, true);
            if (info >= 0 && app.skillDB.skills[info].icon >= 0) {
                DrawImage(canvas, app.skillDB.icons[app.skillDB.skills[info].icon], iconArea);
            } else {
                DrawWords(canvas, p.bigFont, kAccent, "?", iconArea, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            }
            if (!s.enabled) Darken(canvas, iconArea);  // switched off: it holds its slot, but isn't reacted to
            bool hot = places[i] == p.hotSlot;
            FrameRect(canvas, &iconArea, hot ? hotEdge : edge);
            if (hot) {  // a second line, so the skill under the mouse stands out
                RECT outer = iconArea;
                InflateRect(&outer, 1, 1);
                FrameRect(canvas, &outer, hotEdge);
            }
            if (PickingSkills(p) && IsPicked(p, places[i])) {  // picked for its keys: a gold frame and tick
                DrawFrame(canvas, {iconArea.left - 3, iconArea.top - 3, iconArea.right + 3, iconArea.bottom + 3}, kAccent, 2);
                DrawSmallTick(canvas, {iconArea.left - 9, iconArea.top - 9, iconArea.left + 9, iconArea.top + 9}, true, kAccent, kAccent);
            }
            // The name: two lines, or one cut short with "..." in a short window.
            int wordsHeight = kEquipCompact ? 17 : 38;
            RECT wordsArea = {cell.left + 2, iconArea.bottom + (kEquipCompact ? 1 : 3), cell.right - 2, 0};
            wordsArea.bottom = wordsArea.top + wordsHeight;
            DrawWords(canvas, p.smallFont, s.enabled ? kText : kTextDim, s.name, wordsArea,
                      kEquipCompact ? DT_CENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX
                                    : DT_CENTER | DT_WORDBREAK | DT_NOPREFIX);
            std::string keys = !s.enabled ? (kEquipCompact ? "off" : "switched off") : s.keyName.empty() ? "no key" : s.keyName;
            RECT keysArea = {cell.left + 2, wordsArea.bottom, cell.right - 2, wordsArea.bottom + 17};
            DrawWords(canvas, p.smallFont, s.enabled && !s.keyName.empty() ? kTextDim : kAccent, keys, keysArea,
                      DT_CENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
        }
    }
    DeleteObject(line);
    DeleteObject(edge);
    DeleteObject(hotEdge);
}

// While skills on My list are dragged: the first one's icon follows the mouse (with how many
// there are, for several).
void PaintDragGhost(ControlPanel& p, HDC canvas) {
    std::vector<int> rows = SelectedRows(p);
    if (rows.empty()) return;
    const App& app = *p.app;
    RECT area = {p.dragAt.x + 10, p.dragAt.y + 10, p.dragAt.x + 42, p.dragAt.y + 42};
    int info = FindSkillInfo(app, app.skills.skills[rows[0]].name);
    DrawBox(canvas, area, true);
    if (info >= 0 && app.skillDB.skills[info].icon >= 0) DrawImage(canvas, app.skillDB.icons[app.skillDB.skills[info].icon], area);
    HBRUSH edge = CreateSolidBrush(kAccent);
    FrameRect(canvas, &area, edge);
    if (rows.size() > 1) {
        RECT badge = {area.right - 14, area.bottom - 14, area.right + 6, area.bottom + 6};
        FillRect(canvas, &badge, edge);
        DrawWords(canvas, p.smallFont, kInk, std::to_string(rows.size()), badge, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
    DeleteObject(edge);
}
// ---------------------------------------------------------------- the Settings page
// Opened with the gear in the title bar, in the place of the tabs; Back (or the gear again, or
// Esc) goes back. Everything takes effect at once and is saved in PixelSpike.ini.
//   Appearance  the glass colour (12 ready-made ones, or any colour), how strong it is, and how
//               solid the whole window is (40 to 100 %)
//   Reacting    the range foes are answered in, and how long each key is held down
//   Keys        the pause key, the game's next-foe key, and the keys of your 8 skill bar slots
//   Other       beeps on pause, the tab PixelSpike opens on, and Reset to defaults
// The page scrolls (mouse wheel) when the window is too short for all of it.

const int kSettingsLabel = 112;  // the labels' column; the controls start after it

// Where everything on the page goes, scrolled.
struct SettingsPlaces {
    RECT content = {};  // the part of the page that scrolls
    int height = 0;     // all of it, not scrolled
    int x0 = 0, x1 = 0, label1 = 0;  // the controls' first and second column, and the second column's labels
    int appearance = 0, swatches = 0, columns = 1, rows = 1, colourName = 0, intensity = 0, opacity = 0;
    int reacting = 0, range = 0, keys = 0, pause = 0, bar = 0, other = 0, otherRow = 0, openRow = 0, reset = 0;
    int pickup = 0, pickTicks = 0, pickRange = 0, pickKeys = 0, pickInteract = 0;
    bool narrow = false;  // a narrow window: "Open on" gets a row of its own
};

SettingsPlaces PlaceSettingsPage(const ControlPanel& p) {
    SettingsPlaces s;
    s.content = {kLeft, kSettingsTop, kRight, kSettingsArea.bottom - 2};
    int half = (kRight - kLeft) / 2;
    s.x0 = kLeft + kSettingsLabel;
    s.label1 = kLeft + half + 6;
    s.x1 = kLeft + half + 100;
    int y = s.content.top - p.settingsScroll;
    s.appearance = y, y += 28;
    s.columns = std::max(1, (kRight - s.x0 + 6) / 32);
    s.rows = (kSwatchCount + s.columns - 1) / s.columns;
    s.swatches = y, y += s.rows * 32;
    s.colourName = y, y += 36;
    s.intensity = y, y += 34;
    s.opacity = y, y += 40;
    s.reacting = y, y += 28;
    s.range = y, y += 40;
    s.keys = y, y += 28;
    s.pause = y, y += 40;
    s.pickup = y, y += 28;
    s.pickTicks = y, y += 38;
    s.pickRange = y, y += 38;
    s.pickKeys = y, y += 40;
    s.pickInteract = y, y += 42;
    s.other = y, y += 28;
    s.narrow = kRight - kLeft < 470;
    s.otherRow = y, y += s.narrow ? 38 : 40;
    s.openRow = s.narrow ? y : s.otherRow;
    if (s.narrow) y += 42;
    s.reset = y, y += 40;
    s.height = y + p.settingsScroll - s.content.top;
    return s;
}

RECT SwatchRect(const SettingsPlaces& s, int i) {
    int x = s.x0 + (i % s.columns) * 32, y = s.swatches + (i / s.columns) * 32 + 2;
    return {x, y, x + 26, y + 26};
}
// A slider's track: 0 = intensity, 1 = opacity.
RECT SliderTrack(const SettingsPlaces& s, int which) {
    int y = which == 0 ? s.intensity : which == 1 ? s.opacity : s.pickRange;
    return {s.x0 + 8, y + 15, kRight - 62, y + 19};
}
int SliderHigh(int which) {
    return which == 2 ? 16 : 100;
}
int SliderLow(int which) {
    return which == 0 ? 0 : which == 1 ? 40 : 2;
}
int SliderValue(const ControlPanel& p, int which) {
    return which == 0 ? p.app->settings.glassIntensity : which == 1 ? p.app->settings.opacity : p.app->settings.pickHalfMetres;
}
RECT RangeBoxFrame(const SettingsPlaces& s) {
    return {s.x0, s.range + 1, s.x0 + 80, s.range + 33};
}
RECT HoldBoxFrame(const SettingsPlaces& s) {
    return {s.x1, s.range + 1, s.x1 + 60, s.range + 33};
}

// The colour swatch, or the slider, at this point of the window (-1 = none).
int SwatchAt(const ControlPanel& p, POINT point) {
    if (p.tab != TabSettings) return -1;
    SettingsPlaces s = PlaceSettingsPage(p);
    if (!PtInRect(&s.content, point)) return -1;
    for (int i = 0; i < kSwatchCount; i++) {
        RECT r = SwatchRect(s, i);
        InflateRect(&r, 3, 3);
        if (PtInRect(&r, point)) return i;
    }
    return -1;
}
int SliderAt(const ControlPanel& p, POINT point) {
    if (p.tab != TabSettings) return -1;
    SettingsPlaces s = PlaceSettingsPage(p);
    if (!PtInRect(&s.content, point)) return -1;
    for (int which = 0; which < 3; which++) {
        RECT r = SliderTrack(s, which);
        InflateRect(&r, 10, 12);
        if (PtInRect(&r, point)) return which;
    }
    return -1;
}

// "Amethyst", or "Your own colour (#9650D7)".
std::string GlassName(COLORREF color) {
    for (const GlassSwatch& swatch : kSwatches)
        if (swatch.color == color) return swatch.name;
    char hex[16];
    snprintf(hex, sizeof hex, "#%02X%02X%02X", GetRValue(color), GetGValue(color), GetBValue(color));
    return std::string("Your own colour (") + hex + ")";
}

void PaintSlider(ControlPanel& p, HDC dc, const SettingsPlaces& s, int which) {
    RECT track = SliderTrack(s, which);
    int low = SliderLow(which), value = SliderValue(p, which);
    int x = track.left + (track.right - track.left) * (value - low) / (SliderHigh(which) - low);
    DrawRounded(dc, {track.left, track.top - 1, track.right, track.bottom + 1}, kListBack, kEdge, 6);
    if (x > track.left + 3) FillRoundGradient(dc, {track.left + 1, track.top, x, track.bottom}, 4, Shade(kAccent, 24), kAccent);
    RECT thumb = {x - 8, track.top - 7, x + 8, track.bottom + 7};
    FillRoundGradient(dc, thumb, 16, Shade(kButtonHot, 44), kButton);
    DrawRoundEdge(dc, thumb, p.sliderDrag == which ? kAccent : kEdgeHot, 16);
    char metres[16];
    snprintf(metres, sizeof metres, "%.1f m", value / 2.0);
    std::string text = which == 2 ? std::string(metres) : std::to_string(value) + (which == 1 ? " %" : "");
    DrawWords(dc, p.font, kText, text, {track.right + 14, track.top - 14, kRight, track.bottom + 14}, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
}

void PaintSettingsPage(ControlPanel& p, HDC canvas) {
    const Settings& set = p.app->settings;
    DrawWords(canvas, p.titleFont, kText, "Settings", {kLeft + 106, kSettingsHeadY, kRight, kSettingsHeadY + kTabHeight}, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    RECT headLine = {kLeft, kSettingsTop - 6, kRight, kSettingsTop - 5};  // the line under Back and the name
    HBRUSH headEdge = CreateSolidBrush(kEdge);
    FillRect(canvas, &headLine, headEdge);
    DeleteObject(headEdge);
    SettingsPlaces s = PlaceSettingsPage(p);
    int saved = SaveDC(canvas);
    IntersectClipRect(canvas, s.content.left, s.content.top, s.content.right, s.content.bottom);
    auto heading = [&](int y, const char* name, const char* note) {  // a section's name, a line, and maybe a note on the right
        DrawWords(canvas, p.titleFont, kAccent, name, {kLeft, y, kRight, y + 24}, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        int noteWidth = *note ? TextWidth(canvas, p.smallFont, note) + 10 : 0;
        RECT line = {kLeft + TextWidth(canvas, p.titleFont, name) + 12, y + 12, kRight - noteWidth, y + 13};
        HBRUSH brush = CreateSolidBrush(kEdge);
        FillRect(canvas, &line, brush);
        DeleteObject(brush);
        if (*note) DrawWords(canvas, p.smallFont, kTextDim, note, {kLeft, y, kRight, y + 24}, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
    };
    auto label = [&](int x, int y, const char* text) {
        DrawWords(canvas, p.font, kText, text, {x, y, x + 200, y + 34}, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    };
    heading(s.appearance, "Appearance", "");
    label(kLeft + 8, s.swatches, "Glass colour");
    for (int i = 0; i < kSwatchCount; i++) {  // each swatch a small piece of its glass
        RECT r = SwatchRect(s, i);
        Hsl c = ToHsl(kSwatches[i].color);
        FillRoundGradient(canvas, r, 8, FromHsl(c.h, c.s, std::min(c.l + 0.12f, 0.92f)), FromHsl(c.h, c.s, c.l * 0.6f));
        bool chosen = kSwatches[i].color == set.glassColor;
        DrawRoundEdge(canvas, r, chosen ? kText : i == p.hotSwatch ? kEdgeHot : Shade(kOutside, -4), 8);
        if (chosen) {
            RECT ring = r;
            InflateRect(&ring, 3, 3);
            DrawRoundEdge(canvas, ring, kAccent, 12);
        }
    }
    std::string name = p.hotSwatch >= 0 ? kSwatches[p.hotSwatch].name : GlassName(set.glassColor);
    DrawWords(canvas, p.font, kTextDim, name, {s.x0 + 140, s.colourName, kRight, s.colourName + 34},
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    label(kLeft + 8, s.intensity, "Intensity");
    PaintSlider(p, canvas, s, 0);
    label(kLeft + 8, s.opacity, "Opacity");
    PaintSlider(p, canvas, s, 1);
    heading(s.reacting, "Reacting", "1248 = spell range");
    label(kLeft + 8, s.range, "Range");
    DrawBox(canvas, RangeBoxFrame(s), true);
    label(s.label1, s.range, "Key hold");
    DrawBox(canvas, HoldBoxFrame(s), true);
    RECT hold = HoldBoxFrame(s);
    DrawWords(canvas, p.font, kText, "ms", {hold.right + 6, s.range, kRight, s.range + 34}, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    heading(s.keys, "Keys", "click one, then press the new key");
    label(kLeft + 8, s.pause, "Pause key");
    label(s.label1, s.pause, "Next foe key");
    heading(s.pickup, "Pick up", "1 m = about 39 in game units");
    label(kLeft + 8, s.pickRange, "Within");
    PaintSlider(p, canvas, s, 2);
    label(kLeft + 8, s.pickKeys, "Item - Nearest");
    label(s.label1, s.pickKeys, "Item - Next");
    label(kLeft + 8, s.pickInteract, "Attack/Interact");
    heading(s.other, "Other", "");
    label(s.narrow ? kLeft + 8 : s.label1, s.openRow, "Open on");
    RestoreDC(canvas, saved);
    int area = s.content.bottom - s.content.top;
    if (s.height > area) {  // a thin bar on the right shows where you are
        int most = s.height - area, length = std::max(24, area * area / s.height);
        int top = s.content.top + (area - length) * p.settingsScroll / most;
        RECT bar = {kRight + 6, top, kRight + 10, top + length};
        HBRUSH thumb = CreateSolidBrush(kButtonHot);
        FillRect(canvas, &bar, thumb);
        DeleteObject(thumb);
    }
}

// Draws the whole window (except its buttons, boxes and list, which draw themselves).
// Everything is drawn on a hidden canvas first and then copied at once, so nothing flickers.
void PaintPanel(ControlPanel& p, HDC screen) {
    HDC canvas = CreateCompatibleDC(screen);
    HBITMAP buffer = CreateCompatibleBitmap(screen, kWindowWidth, kWindowHeight);
    HGDIOBJ oldBuffer = SelectObject(canvas, buffer);
    int states[3];  // the caption buttons: under the mouse (1), or pressed (2: the mouse went down on it and is still over it)
    for (int i = 0; i < 3; i++) states[i] = i == p.capHot ? (i == p.capDown ? 2 : 1) : 0;
    PaintWindowLook(canvas, p.look, kWindowWidth, kWindowHeight, states);

    SetBkMode(canvas, TRANSPARENT);
    RECT t = p.look.titleArea;  // the title, with a soft glow round it so it reads on the glass (the icon is part of the frame)
    for (int dx = -1; dx <= 1; dx++)
        for (int dy = -1; dy <= 1; dy++)
            if (dx || dy)
                DrawWords(canvas, p.titleFont, p.look.titleGlowColor, p.title, {t.left + dx, t.top + dy, t.right + dx, t.bottom + dy},
                          DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    DrawWords(canvas, p.titleFont, p.look.titleColor, p.title, t, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    if (p.tab == TabSettings) {  // Settings has the whole window to itself
        PaintSettingsPage(p, canvas);
    } else {
        DrawWords(canvas, p.bigFont, kAccent, p.status, kStatusLine, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        DrawWords(canvas, p.font, kText, p.detail, kDetailLine, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        DrawSkillBar(p, canvas);

        HBRUSH edge = CreateSolidBrush(kEdge);
        RECT tabLine = {kLeft, kPageTop, kRight, kPageTop + 1};  // the line the tabs stand on
        FillRect(canvas, &tabLine, edge);
        DeleteObject(edge);
        if (p.tab == TabEquipped) PaintEquippedPage(p, canvas);
        else if (p.tab == TabList) PaintListPage(p, canvas);
        else PaintBookPage(p, canvas);
        DrawBox(canvas, kMinDelayBox, true);
        DrawBox(canvas, kMaxDelayBox, true);
        DrawBox(canvas, kMissBox, true);
        DrawWords(canvas, p.font, kText, "Delay", kDelayLabel, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        DrawWords(canvas, p.font, kText, "-", kDelayTo, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        DrawWords(canvas, p.font, kText, "ms", kDelayUnit, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        DrawWords(canvas, p.font, kText, "Miss", kMissLabel, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        DrawWords(canvas, p.font, kText, "%", kMissUnit, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    }
    DrawWords(canvas, p.font, kAccent, p.notice, kNoticeArea, DT_LEFT | DT_WORDBREAK);
    if (p.dragging) PaintDragGhost(p, canvas);

    BitBlt(screen, 0, 0, kWindowWidth, kWindowHeight, canvas, 0, 0, SRCCOPY);
    SelectObject(canvas, oldBuffer);
    DeleteObject(buffer);
    DeleteDC(canvas);
}

// One suggestion under the Add a skill box: icon, name, profession and cast time.
void DrawSuggestion(const App& app, DRAWITEMSTRUCT* item, HFONT font, HFONT smallFont) {
    bool highlighted = (item->itemState & ODS_SELECTED) != 0;
    HBRUSH back = CreateSolidBrush(highlighted ? kButtonHot : kListBack);
    FillRect(item->hDC, &item->rcItem, back);
    DeleteObject(back);
    if ((int)item->itemID < 0) return;
    int skill = (int)item->itemData;
    if (skill < 0 || skill >= (int)app.skillDB.skills.size()) return;
    const SkillInfo& s = app.skillDB.skills[skill];
    RECT r = item->rcItem;
    RECT iconArea = {r.left + 4, r.top + 3, r.left + 34, r.top + 33};
    if (s.icon >= 0) DrawImage(item->hDC, app.skillDB.icons[s.icon], iconArea);
    SetBkMode(item->hDC, TRANSPARENT);
    RECT nameArea = {r.left + 42, r.top, r.right - 180, r.bottom};
    SelectObject(item->hDC, font);
    SetTextColor(item->hDC, kText);
    DrawWide(item->hDC, s.name, nameArea, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    RECT detailArea = {r.right - 178, r.top, r.right - 8, r.bottom};
    SelectObject(item->hDC, smallFont);
    SetTextColor(item->hDC, kTextDim);
    std::string detail = std::string(ProfessionName(s.profession)) + ", " + CastText(s.cast);
    DrawWide(item->hDC, detail, detailArea, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
}

// ---------------------------------------------------------------- buttons and clicks

void NeedSelection(ControlPanel& p) {
    ShowNotice(p, "Click a skill in the list first. Hold Ctrl or Shift and click to select several, or press Ctrl+A for all.");
    MessageBeep(MB_ICONWARNING);
}

// Starts waiting for the keys some skills should press (or the next-foe key). With several rows,
// they all get the same keys. The main loop does the waiting, in HandleKeyChoice.
void StartChoosingKey(ControlPanel& p, KeyTarget kind, const std::vector<int>& rows) {
    p.app->choosingKeyFor = kind;
    p.app->choosingRows = rows;
    p.app->chosenKeys.clear();
    p.app->keyChoiceStart = GetTickCount();
    p.app->keyChoiceReady = false;
    SetFocus(p.window);  // so the keys pressed don't also click buttons or type into a box
    ShowNotice(p, kind == KeyTarget::Pause ? "Press the key that should pause and resume PixelSpike. Esc = no change."

                  : kind == KeyTarget::NearestItem ? "Press the key your game uses for \"Item - Nearest\". Esc = no change."
                  : kind == KeyTarget::NextItem    ? "Press the key your game uses for \"Item - Next\". Esc = no change."
                  : kind == KeyTarget::Interact    ? "Press the key your game uses for \"Attack/Interact\". Esc = no change."
                                              : "Press the key your game uses for \"target next foe\". Esc = no change.");
}

// "Backfire", or "5 skills" for several rows.
std::string RowsName(const ControlPanel& p, const std::vector<int>& rows) {
    return rows.size() == 1 ? "\"" + p.app->skills.skills[rows[0]].name + "\"" : std::to_string(rows.size()) + " skills";
}


// Deleting takes two clicks on Delete (or two presses of the Delete key), so nothing is
// removed by accident, without a bright pop-up box.
void DeleteSelected(ControlPanel& p) {
    std::vector<int> rows = SelectedRows(p);
    if (rows.empty()) {
        NeedSelection(p);
        return;
    }
    std::string name = RowsName(p, rows);
    if (p.deleteRows != rows || GetTickCount() - p.deleteAskedAt > 5000) {
        p.deleteRows = rows;
        p.deleteAskedAt = GetTickCount();
        ShowNotice(p, "Click Delete again to remove " + name + " from the list \"" + ListName(*p.app) + "\".");
        return;
    }
    p.deleteRows.clear();
    DeleteSkills(p.app->skills, rows);
    p.app->listChanged = true;
    p.selected.clear();
    FillList(p);
    ShowNotice(p, "Deleted " + name + ".");
}

// Gives the selected skills a priority (0 = none: not reacted to). A tier
// holds TierSize skills, so the ones that don't fit keep the priority they had. Only resurrection
// skills go into the Rez tier.
void AssignTier(ControlPanel& p, int tier) {
    std::vector<int> rows = SelectedRows(p);
    if (rows.empty()) {
        NeedSelection(p);
        return;
    }
    if (tier == kTierRez) {
        std::vector<int> allowed;
        for (int row : rows)
            if (IsResurrectionSkill(p.app->skills.skills[row].name)) allowed.push_back(row);
        if (allowed.size() < rows.size()) {
            std::string who = rows.size() == 1 ? RowsName(p, rows) + " isn't one."
                              : allowed.empty() ? "None of the selected skills is one."
                                                : std::to_string(rows.size() - allowed.size()) + " of the selected aren't.";
            ShowNotice(p, "Rez priority is for resurrection skills only. " + who);
            MessageBeep(MB_ICONWARNING);
            if (allowed.empty()) return;
            int leftOut = SetSkillsTier(p.app->skills, allowed, tier);
            p.app->listChanged = true;
            FillList(p);
            SelectSkills(p, rows);
            if (leftOut > 0) ShowNotice(p, "Rez priority is for resurrection skills only, and it holds 2 skills.");
            return;
        }
    }
    std::string name = RowsName(p, rows);
    int leftOut = SetSkillsTier(p.app->skills, rows, tier);
    p.app->listChanged = true;
    FillList(p);
    SelectSkills(p, rows);
    std::string is = rows.size() == 1 ? " is" : " are";
    if (tier == 0) {
        ShowNotice(p, name + " now" + (rows.size() == 1 ? " has" : " have") + " no priority, so " +
                          (rows.size() == 1 ? "it isn't" : "they aren't") + " reacted to.");
    } else if (leftOut == 0) {
        ShowNotice(p, name + is + " now " + TierName(tier) + " priority.");
    } else {
        std::string full = std::string(TierName(tier)) + " priority is full (" + std::to_string(TierSize(tier)) + " skills). ";
        ShowNotice(p, full + (leftOut == (int)rows.size() ? "Move one out of it first."
                                                          : std::to_string(leftOut) + " of the selected didn't fit."));
        MessageBeep(MB_ICONWARNING);
    }
}

// A column name on top of a list was clicked: sort by that column.
void FillBook(ControlPanel& p);
void SortByHeader(ControlPanel& p, int column) {
    if (p.tab == TabList) {  // My list: click again for the other way round
        p.listSortDown = column == p.listSort && !p.listSortDown;
        p.listSort = column;
        FillList(p);
        InvalidateRect(p.window, &kListHeader, FALSE);
    } else {  // the encyclopedia: a third click goes back to its usual order
        if (column != p.bookSort) {
            p.bookSort = column;
            p.bookSortDown = false;
        } else if (!p.bookSortDown) {
            p.bookSortDown = true;
        } else {
            p.bookSort = -1;
            p.bookSortDown = false;
        }
        FillBook(p);
        InvalidateRect(p.window, &kBookHeader, FALSE);
    }
}

// The column name under this point of the window, on the tab that's showing (-1 = none).
int HeaderAt(const ControlPanel& p, POINT point) {
    if (p.tab == TabList && BoardView(p)) return -1;  // (the board has no column names)
    return p.tab == TabList   ? HeaderColumnAt(kListHeader, kListColumns, kListColumnCount, point)
           : p.tab == TabBook ? HeaderColumnAt(kBookHeader, kBookColumns, kBookColumnCount, point)
                              : -1;
}

void SetHotHeader(ControlPanel& p, int column) {
    if (column == p.hotHeader) return;
    p.hotHeader = column;
    InvalidateRect(p.window, p.tab == TabList ? &kListHeader : &kBookHeader, FALSE);
}

void SetHotSlot(ControlPanel& p, int place) {
    if (place == p.hotSlot) return;
    p.hotSlot = place;
    InvalidateRect(p.window, &kPageArea, FALSE);
}


// ---------------------------------------------------------------- Set keys for selected
// The one way to give skills their keys, on the Equipped and My list tabs: click "Set keys for
// selected" (or a skill on the Equipped tab, or double-click one on My list), click the skills
// (they get a gold tick; a group's or row's name picks all of it, Ctrl+A picks everything), press
// their keys or click your skills on the skill bar, then Confirm (or Enter). The keys replace the
// ones those skills had. Cancel (or Esc) leaves everything as it was.
// The clicks on skills are handled here; the keys are read by the main loop (HandleKeyChoice in
// PixelSpike.cpp), like every other choice of keys.

void FinishChoosingKeys(App& app, ControlPanel& panel);  // (in PixelSpike.cpp)

// The line under the window that says what's picked so far.
void ShowPickNotice(ControlPanel& p) {
    const App& app = *p.app;
    size_t count = app.choosingRows.size();
    std::string picked = count == 0 ? "Click the skills to set" : std::to_string(count) + (count == 1 ? " skill picked" : " skills picked");
    std::string keys = app.chosenKeys.empty() ? "then press their keys or click your skills above"
                                              : "keys: " + KeyListName(app.chosenKeys);
    std::string end = count > 0 && !app.chosenKeys.empty() ? ". Confirm to save, Esc to cancel." : ". Esc cancels.";
    ShowNotice(p, picked + kDot + keys + end);
}

void StartSelectKeys(ControlPanel& p, const std::vector<int>& places) {
    App& app = *p.app;
    p.popup.open = false;
    app.choosingKeyFor = KeyTarget::Selected;
    app.choosingRows = places;
    app.chosenKeys.clear();
    app.keyChoiceStart = GetTickCount();
    app.keyChoiceReady = false;
    SetFocus(p.window);  // so the keys pressed don't also click buttons or type into a box
    ShowPickNotice(p);
    UpdateKeyButtons(p);
    InvalidateRect(p.window, nullptr, FALSE);
}

// A skill was clicked while picking: picked, or not picked any more.
void TogglePicked(ControlPanel& p, int place) {
    std::vector<int>& rows = p.app->choosingRows;
    auto at = std::find(rows.begin(), rows.end(), place);
    if (at != rows.end()) rows.erase(at);
    else rows.push_back(place);
    ShowPickNotice(p);
    UpdateKeyButtons(p);
    InvalidateRect(p.window, &kPageArea, FALSE);
}

// Picks all of these skills (or none of them again, if they're all picked already).
void TogglePickedGroup(ControlPanel& p, const std::vector<int>& places) {
    std::vector<int>& rows = p.app->choosingRows;
    bool all = !places.empty();
    for (int place : places) all &= std::find(rows.begin(), rows.end(), place) != rows.end();
    for (int place : places) {
        auto at = std::find(rows.begin(), rows.end(), place);
        if (all && at != rows.end()) rows.erase(at);
        if (!all && at == rows.end()) rows.push_back(place);
    }
    ShowPickNotice(p);
    UpdateKeyButtons(p);
    InvalidateRect(p.window, &kPageArea, FALSE);
}

// Ctrl+A while picking: every skill on the tab (the Equipped tab: every equipped one).
void PickAll(ControlPanel& p) {
    std::vector<int> places;
    for (int i = 0; i < (int)p.app->skills.skills.size(); i++)
        if (p.tab != TabEquipped || p.app->skills.skills[i].tier > 0) places.push_back(i);
    TogglePickedGroup(p, places);
}

void ConfirmSelectKeys(ControlPanel& p) {
    App& app = *p.app;
    if (app.choosingRows.empty()) {
        ShowNotice(p, "Click at least one skill first, then Confirm.");
        MessageBeep(MB_ICONWARNING);
        return;
    }
    if (app.chosenKeys.empty()) {
        ShowNotice(p, "Press at least one key (or click a skill on your skill bar above) first, then Confirm.");
        MessageBeep(MB_ICONWARNING);
        return;
    }
    std::vector<int> rows = app.choosingRows;
    FinishChoosingKeys(app, p);
    if (p.tab == TabList) SelectSkills(p, rows);
    UpdateKeyButtons(p);
    InvalidateRect(p.window, nullptr, FALSE);
}

void CancelSelectKeys(ControlPanel& p) {
    p.app->choosingKeyFor = KeyTarget::None;
    p.app->ignoreKeysUntilReleased = true;
    ShowNotice(p, "Cancelled: no keys were changed.");
    UpdateKeyButtons(p);
    InvalidateRect(p.window, nullptr, FALSE);
}

// ---------------------------------------------------------------- My list: clicks, the menu, dragging

// A skill on My list was clicked: Ctrl adds or removes it, Shift selects from the one clicked last
// to it (as they're shown), and a plain click selects just it.
void ClickSkill(ControlPanel& p, int place) {
    const std::vector<Skill>& skills = p.app->skills.skills;
    bool ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0, shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
    const std::string& name = skills[place].simple;
    if (shift && !p.anchor.empty()) {
        std::vector<int> shown = ShownPlaces(p);
        int from = -1, to = -1;
        for (int i = 0; i < (int)shown.size(); i++) {
            if (skills[shown[i]].simple == p.anchor) from = i;
            if (shown[i] == place) to = i;
        }
        if (from >= 0 && to >= 0) {
            p.selected.clear();
            for (int i = std::min(from, to); i <= std::max(from, to); i++) p.selected.push_back(skills[shown[i]].simple);
            InvalidateRect(p.window, &kPageArea, FALSE);
            return;
        }
    }
    if (ctrl) {
        auto at = std::find(p.selected.begin(), p.selected.end(), name);
        if (at != p.selected.end()) p.selected.erase(at);
        else p.selected.push_back(name);
    } else {
        p.selected = {name};
    }
    p.anchor = name;
    InvalidateRect(p.window, &kPageArea, FALSE);
}

// The skills a click on this one works on: all the selected ones if it's one of them, or just it.
std::vector<int> ClickedSkills(ControlPanel& p, int place) {
    if (!IsSelected(p, place)) SelectSkills(p, {place});
    return SelectedRows(p);
}

// The tick box: switches the skill (and the other selected ones with it) on or off.
void ToggleSkillsOn(ControlPanel& p, int place) {
    App& app = *p.app;
    std::vector<int> places = IsSelected(p, place) ? SelectedRows(p) : std::vector<int>{place};
    bool on = !app.skills.skills[place].enabled;
    std::string name = RowsName(p, places);
    SetSkillsEnabled(app.skills, places, on);
    app.listChanged = true;
    FillList(p);
    ShowNotice(p, name + (places.size() == 1 ? " is" : " are") + (on ? " switched on." : " switched off (they keep their priority)."));
}

// Swaps the priorities of two skills: one dragged onto the other in a full group. A skill that
// can't go into Rez (it isn't a resurrection skill) gets no priority instead.
void SwapSkills(ControlPanel& p, int dragged, int onto) {
    App& app = *p.app;
    int from = app.skills.skills[dragged].tier, to = app.skills.skills[onto].tier;
    std::string draggedName = app.skills.skills[dragged].name, ontoName = app.skills.skills[onto].name;
    if (to == kTierRez && !IsResurrectionSkill(draggedName)) {
        ShowNotice(p, "Rez priority is for resurrection skills only. \"" + draggedName + "\" isn't one.");
        MessageBeep(MB_ICONWARNING);
        return;
    }
    bool ontoToNone = from == kTierRez && !IsResurrectionSkill(ontoName);
    SetSkillsTier(app.skills, {dragged}, 0);  // (making room, so both fit)
    SetSkillsTier(app.skills, {onto}, ontoToNone ? 0 : from);
    SetSkillsTier(app.skills, {dragged}, to);
    app.listChanged = true;
    FillList(p);
    SelectSkills(p, {dragged});
    std::string ontoNow = ontoToNone || from == 0 ? " has no priority now" : " is " + std::string(TierName(from)) + " now";
    ShowNotice(p, "Swapped: \"" + draggedName + "\" is " + TierName(to) + " now, and \"" + ontoName + "\"" + ontoNow + ".");
}

// While skills are dragged: works out what letting go here would do, and says so.
void UpdateDrop(ControlPanel& p, POINT point) {
    const App& app = *p.app;
    std::vector<int> moving = SelectedRows(p);
    ListBox box = ListBoxAt(p, point);
    int tier = box.kind ? box.tier : -1, swap = -1;
    if (box.kind == BoxSkill && moving.size() == 1 && box.place != moving[0] && tier > 0 &&
        app.skills.skills[moving[0]].tier != tier && TierUsed(app.skills, tier) >= TierSize(tier))
        swap = box.place;
    if (tier == p.dropTier && swap == p.dropSwap) return;
    p.dropTier = tier;
    p.dropSwap = swap;
    bool already = !moving.empty();
    for (int place : moving) already &= app.skills.skills[place].tier == tier;
    std::string them = moving.size() == 1 ? "it" : "them";
    if (swap >= 0) ShowNotice(p, "Let go to swap with \"" + app.skills.skills[swap].name + "\".");
    else if (tier < 0) ShowNotice(p, "Drag onto a priority to move " + them + " there.");
    else if (already) ShowNotice(p, "Already " + std::string(tier > 0 ? TierName(tier) : "without a priority") + ".");
    else if (tier == 0) ShowNotice(p, "Let go to take " + std::string(moving.size() == 1 ? "its" : "their") + " priority away.");
    else if (TierUsed(app.skills, tier) >= TierSize(tier))
        ShowNotice(p, std::string(TierName(tier)) + " is full: drop onto one of its skills to swap" +
                          (moving.size() == 1 ? "." : " (one skill at a time)."));
    else ShowNotice(p, "Let go to give " + them + " " + TierName(tier) + " priority.");
}

// The dragged skills were let go.
void DropSkills(ControlPanel& p) {
    std::vector<int> moving = SelectedRows(p);
    if (p.dropSwap >= 0 && moving.size() == 1) {
        SwapSkills(p, moving[0], p.dropSwap);
    } else if (p.dropTier >= 0) {
        bool already = true;
        for (int place : moving) already &= p.app->skills.skills[place].tier == p.dropTier;
        if (!already) AssignTier(p, p.dropTier);
        else ShowNotice(p, "Nothing changed.");
    } else {
        ShowNotice(p, "Nothing changed. Drop onto a priority to move skills there.");
    }
}

// Closes the small menu. (While it's open the main window holds the mouse, so a click anywhere
// either picks an item or closes it, and doesn't press a button underneath.)
void ClosePopup(ControlPanel& p) {
    if (!p.popup.open) return;
    p.popup.open = false;  // (first: letting go of the mouse below tells the window, which closes it too)
    ShowWindow(p.popupWindow, SW_HIDE);
    if (GetCapture() == p.window && !p.dragArmed && !p.resizing) ReleaseCapture();
    InvalidateRect(p.window, &kPageArea, FALSE);
}

// Opens the small menu for these skills at this point: the priorities (a full one can't be picked,
// and Rez only for resurrection skills), and for the right-click menu also keys, on / off and
// Delete.
void OpenPopup(ControlPanel& p, const std::vector<int>& places, POINT at, bool everything) {
    const App& app = *p.app;
    if (places.empty()) return;
    Popup& menu = p.popup;
    menu = Popup();
    menu.places = places;
    bool allRez = true, allOn = true;
    int same = app.skills.skills[places[0]].tier;
    for (int place : places) {
        const Skill& s = app.skills.skills[place];
        allRez &= IsResurrectionSkill(s.name);
        allOn &= s.enabled;
        if (s.tier != same) same = -1;
    }
    for (int tier : {1, 2, 3, 4, 0}) {
        PopupItem item;
        item.action = ActTier;
        item.tier = tier;
        item.text = tier > 0 ? TierName(tier) : "None";
        item.color = tier > 0 ? TierColor(tier) : kTextDim;
        item.checked = same == tier;
        int used = tier > 0 ? TierUsed(app.skills, tier) : 0;
        item.note = tier > 0 ? std::to_string(used) + "/" + std::to_string(TierSize(tier)) : "not reacted to";
        if (tier == kTierRez && !allRez) {
            item.enabled = false;
            item.note = "rez skills only";
        } else if (tier > 0 && used >= TierSize(tier) && same != tier) {
            item.enabled = false;
            item.note = "full";
        }
        menu.items.push_back(item);
    }
    if (everything) {
        PopupItem between, keys, clear, onOff, remove;
        keys.action = ActKeys, keys.text = "Set keys...";
        clear.action = ActClearKeys, clear.text = "Clear keys";
        onOff.action = ActToggle, onOff.text = allOn ? "Switch off" : "Switch on", onOff.note = allOn ? "keeps its priority" : "";
        remove.action = ActDelete, remove.text = "Delete", remove.color = RGB(226, 124, 96);
        menu.items.insert(menu.items.end(), {between, keys, clear, onOff, between, remove});
    }
    int height = 8;
    for (const PopupItem& item : menu.items) height += item.action ? kPopupItemHeight : kPopupLineHeight;
    int x = std::min((int)at.x, kWindowWidth - kPopupWidth - 14), y = at.y;
    if (y + height > kWindowHeight - 14) y = std::max(kTitleHeight, (int)at.y - height);
    menu.area = {x, y, x + kPopupWidth, y + height};
    menu.open = true;
    POINT corner = {x, y};
    ClientToScreen(p.window, &corner);
    HRGN shape = CreateRoundRectRgn(0, 0, kPopupWidth + 1, height + 1, 8, 8);
    SetWindowRgn(p.popupWindow, shape, FALSE);  // (Windows owns the shape from here on)
    SetWindowPos(p.popupWindow, HWND_TOP, corner.x, corner.y, kPopupWidth, height, SWP_SHOWWINDOW | SWP_NOACTIVATE);
    InvalidateRect(p.popupWindow, nullptr, FALSE);
    SetCapture(p.window);
}

// The item of the open menu at this point (-1 = none, or a line between items).
int PopupItemAt(const ControlPanel& p, POINT point) {
    if (!p.popup.open || !PtInRect(&p.popup.area, point)) return -1;
    int y = p.popup.area.top + 4;
    for (int i = 0; i < (int)p.popup.items.size(); i++) {
        int height = p.popup.items[i].action ? kPopupItemHeight : kPopupLineHeight;
        if (point.y >= y && point.y < y + height) return p.popup.items[i].action ? i : -1;
        y += height;
    }
    return -1;
}

void RunPopupItem(ControlPanel& p, int index) {
    App& app = *p.app;
    PopupItem item = p.popup.items[index];
    std::vector<int> places = p.popup.places;
    ClosePopup(p);
    if (!item.enabled) return;
    SelectSkills(p, places);
    std::string name = RowsName(p, places);
    switch (item.action) {
    case ActTier:
        AssignTier(p, item.tier);
        break;
    case ActKeys:
        StartSelectKeys(p, places);
        break;
    case ActClearKeys:
        SetSkillKeys(app.skills, places, {});
        app.listChanged = true;
        FillList(p);
        ShowNotice(p, name + (places.size() == 1 ? " has" : " have") + " no keys now: only shown in the log.");
        break;
    case ActToggle:
        ToggleSkillsOn(p, places[0]);
        break;
    case ActDelete:  // (picking Delete in the menu is the confirmation: it doesn't ask again)
        p.deleteRows = places;
        p.deleteAskedAt = GetTickCount();
        DeleteSelected(p);
        break;
    }
}

// Keys pressed in the window (not in a box). Returns true for the ones it used.
//   My list: 1-4 = Rez, High, Medium, Low; 0 = no priority; Delete; Ctrl+A = select all;
//            Enter = set keys for the selected skills; Esc = select none.
//   Everywhere: Esc closes the small menu.
bool HandlePanelKey(ControlPanel& p, WPARAM key) {
    if (p.popup.open && key == VK_ESCAPE) {
        ClosePopup(p);
        return true;
    }
    if (p.tab == TabSettings && key == VK_ESCAPE && p.app->choosingKeyFor == KeyTarget::None) {
        ToggleSettings(p);
        return true;
    }
    if (p.tab != TabList || GetFocus() != p.window || p.app->choosingKeyFor != KeyTarget::None) return false;
    if (key == 'A' && (GetKeyState(VK_CONTROL) & 0x8000)) {
        std::vector<int> all;
        for (int i = 0; i < (int)p.app->skills.skills.size(); i++) all.push_back(i);
        SelectSkills(p, all);
        return true;
    }
    if (key >= '0' && key <= '4') {
        ClosePopup(p);
        AssignTier(p, (int)(key - '0'));
        return true;
    }
    if (key == VK_DELETE) {
        DeleteSelected(p);
        return true;
    }
    if (key == VK_RETURN && !p.selected.empty()) {
        StartSelectKeys(p, SelectedRows(p));
        return true;
    }
    if (key == VK_ESCAPE && !p.selected.empty()) {
        SelectSkills(p, {});
        return true;
    }
    return false;
}
// ---------------------------------------------------------------- the tabs

void ShowTab(ControlPanel& p, int tab) {
    p.tab = tab;
    p.hotHeader = -1;
    p.hotSlot = -1;
    p.hotItem = p.hotTier = p.hotReset = p.resetTier = -1;
    p.popup.open = false;
    ShowWindow(p.suggestions, SW_HIDE);
    for (HWND control : p.equipPage) ShowWindow(control, tab == TabEquipped ? SW_SHOW : SW_HIDE);
    for (HWND control : p.listPage) ShowWindow(control, tab == TabList ? SW_SHOW : SW_HIDE);
    for (HWND control : p.bookPage) ShowWindow(control, tab == TabBook ? SW_SHOW : SW_HIDE);
    bool settings = tab == TabSettings;  // (Settings takes over the whole window: the top part and the tabs go away)
    bool wasSettings = !IsWindowVisible(p.tabEquip) && IsWindowVisible(p.window);
    for (HWND control : {p.tabEquip, p.tabList, p.tabBook, p.pause, p.minDelay, p.maxDelay, p.missPct})
        ShowWindow(control, settings ? SW_HIDE : SW_SHOW);
    if (settings != wasSettings) InvalidateRect(p.window, nullptr, FALSE);
    p.hotSwatch = -1;
    PlaceSettings(p);
    if (tab <= TabBook && tab != p.app->settings.lastTab) {  // (for "open on the tab used last")
        p.app->settings.lastTab = tab;
        WriteIni(*p.app, "General", "LastTab", std::to_string(tab));
    }
    p.shownMode = -1;
    UpdateKeyButtons(p);  // (Set keys for selected is on the Equipped and My list tabs, in different places)

    InvalidateRect(p.tabEquip, nullptr, FALSE);
    InvalidateRect(p.tabList, nullptr, FALSE);
    InvalidateRect(p.tabBook, nullptr, FALSE);
    InvalidateRect(p.window, &kPageArea, FALSE);
}

// ---------------------------------------------------------------- saved lists

std::string TextOf(HWND control) {
    char text[256];
    GetWindowTextA(control, text, sizeof text);
    return text;
}

// After another list was loaded: show it everywhere.
void ShowLoadedList(ControlPanel& p) {
    p.selected.clear();
    p.listScroll = 0;
    FillListChoices(p);
    FillList(p);
}

void LoadChosenList(ControlPanel& p, const std::string& name) {
    OpenList(*p.app, name);
    ShowLoadedList(p);
    ShowNotice(p, "Loaded the list \"" + ListName(*p.app) + "\" (" + std::to_string(p.app->skills.skills.size()) + " skills).");
    Log("Skill list \"%s\" loaded: %d skills.", ListName(*p.app).c_str(), (int)p.app->skills.skills.size());
}

// Save as: the name typed in the saved lists box becomes a new list, holding a copy of this one.
void SaveListAsTyped(ControlPanel& p) {
    App& app = *p.app;
    std::string name = CleanListName(TextOf(p.listChoice));
    if (name.empty()) {
        ShowNotice(p, "Type a name for the new list in the List box first, then click Save as.");
    } else if (Upper(name) == Upper(ListName(app))) {
        ShowNotice(p, "\"" + ListName(app) + "\" is the loaded list, and changes are saved into it as you make them. "
                      "To save a copy, type a new name in the List box, then click Save as.");
    } else if (ListExists(app, name)) {  // an existing list's name was typed: load it (never overwrite it)
        LoadChosenList(p, name);
    } else if (SaveListAs(app, name)) {
        ShowLoadedList(p);
        ShowNotice(p, "Saved a copy as \"" + name + "\". It's now the loaded list, and changes are saved into it as you make them.");
        Log("Skill list saved as \"%s\".", name.c_str());
    } else {
        ShowNotice(p, "Couldn't save \"" + name + "\" in the lists folder.");
    }
}

// Delete list takes two clicks, like Delete.
void DeleteLoadedList(ControlPanel& p) {
    App& app = *p.app;
    std::string name = app.settings.list;
    if (name.empty()) {
        ShowNotice(p, "The Default list can't be deleted. (Pick a saved list first to delete that one.)");
        return;
    }
    if (p.deleteListName != name || GetTickCount() - p.deleteListAskedAt > 5000) {
        p.deleteListName = name;
        p.deleteListAskedAt = GetTickCount();
        ShowNotice(p, "Click Delete list again to delete the saved list \"" + name + "\" for good.");
        return;
    }
    p.deleteListName.clear();
    if (DeleteList(app, name)) {
        ShowLoadedList(p);
        ShowNotice(p, "Deleted the list \"" + name + "\". The Default list is loaded.");
        Log("Skill list \"%s\" deleted.", name.c_str());
    } else {
        ShowNotice(p, "Couldn't delete the list \"" + name + "\".");
    }
}

// ---------------------------------------------------------------- the encyclopedia

int ChosenData(HWND box) {
    LRESULT at = SendMessageA(box, CB_GETCURSEL, 0, 0);
    return at == CB_ERR ? 0 : (int)SendMessageA(box, CB_GETITEMDATA, at, 0);
}

// Shows the details of the skill that was clicked last (or the first selected one).
void UpdateBookDetail(ControlPanel& p) {
    int row = ListView_GetNextItem(p.bookList, -1, LVNI_FOCUSED);
    if (row < 0) row = ListView_GetNextItem(p.bookList, -1, LVNI_SELECTED);
    int skill = row >= 0 && row < (int)p.bookRows.size() ? p.bookRows[row] : -1;
    if (skill == p.bookShown) return;
    p.bookShown = skill;
    InvalidateRect(p.window, &kBookDetail, FALSE);
}

// Fills the encyclopedia with the skills that fit the search box and the two choices next to it.
void FillBook(ControlPanel& p) {
    BookFilter filter;
    filter.search = TextOf(p.bookSearch);
    filter.profession = ChosenData(p.bookProfession);
    filter.group = ChosenData(p.bookType);
    filter.sortColumn = p.bookSort;
    filter.sortDown = p.bookSortDown;
    p.bookRows = FindBookSkills(p.app->topSkills, p.app->skillDB, p.bookTexts, filter);
    ListView_SetItemState(p.bookList, -1, 0, LVIS_SELECTED | LVIS_FOCUSED);
    ListView_SetItemCountEx(p.bookList, (int)p.bookRows.size(), 0);
    if (!p.bookRows.empty()) {
        ListView_SetItemState(p.bookList, 0, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
        ListView_EnsureVisible(p.bookList, 0, FALSE);
    }
    p.bookShown = -2;  // (so the details are drawn again)
    UpdateBookDetail(p);
    InvalidateRect(p.bookList, nullptr, FALSE);
    InvalidateRect(p.window, &kBookCount, FALSE);
}

// Add to my list: the selected encyclopedia skills go onto the loaded list, and the new ones are
// then picked for their keys (the same keys for all of them).
void AddBookSelection(ControlPanel& p) {
    App& app = *p.app;
    std::vector<std::string> names;
    for (int row : SelectedRowsOf(p.bookList)) {
        if (row >= (int)p.bookRows.size()) continue;
        std::string name = BaseName(app.topSkills[p.bookRows[row]].skillName);
        bool twice = false;  // (a skill and its PvP version are one line on the list)
        for (const std::string& other : names) twice |= Simplify(other) == Simplify(name);
        if (!twice) names.push_back(name);
    }
    if (names.empty()) {
        ShowNotice(p, "Click a skill in the encyclopedia first. Hold Ctrl or Shift and click to select several.");
        MessageBeep(MB_ICONWARNING);
        return;
    }
    std::string fresh;
    int already = 0;
    for (const std::string& name : names) {
        if (ListRowOfSkill(app, name) >= 0) already++;
        else fresh += name + "\n";
    }
    int added = 0, updated = 0;
    if (!fresh.empty()) ImportSkills(app.skills, fresh, added, updated);
    app.listChanged = true;
    FillList(p);
    std::vector<int> rows, freshRows;
    int before = (int)app.skills.skills.size() - added;
    for (const std::string& name : names) {
        int row = ListRowOfSkill(app, name);
        if (row < 0) continue;
        rows.push_back(row);
        if (row >= before) freshRows.push_back(row);
    }
    ShowTab(p, TabList);
    SelectSkills(p, rows);
    std::string alreadyText = already == 0 ? "" : " (" + std::to_string(already) + " already on the list)";
    if (freshRows.empty()) {
        ShowNotice(p, names.size() == 1 ? names[0] + " is already on your list." : "Those skills are already on your list.");
        return;
    }
    Log("Skill list \"%s\": added %d from the encyclopedia.", ListName(app).c_str(), added);

    StartSelectKeys(p, freshRows);
    ShowNotice(p, "Added " + std::string(added == 1 ? names.size() == 1 ? names[0] : "1 skill" : std::to_string(added) + " skills") +
                      alreadyText + ". Now press " + (added == 1 ? "its" : "their") +
                      " keys or click your skills above, then Confirm (Esc = later).");
}

LRESULT HandleBookNotice(ControlPanel& p, NMHDR* notice) {
    const App& app = *p.app;
    switch (notice->code) {
    case LVN_GETDISPINFOA: {  // the list asks what to show in a row
        LVITEMA& item = ((NMLVDISPINFOA*)notice)->item;
        if (item.iItem < 0 || item.iItem >= (int)p.bookRows.size()) return 0;
        const TopSkillEntry& e = app.topSkills[p.bookRows[item.iItem]];
        const SkillInfo* s = (e.dbIndex >= 0 && e.dbIndex < (int)app.skillDB.skills.size()) ? &app.skillDB.skills[e.dbIndex] : nullptr;
        if (item.mask & LVIF_TEXT) {
            std::string text = item.iSubItem == BookColSkill        ? e.skillName
                               : item.iSubItem == BookColRank       ? "#" + std::to_string(e.rank)
                               : item.iSubItem == BookColProfession ? std::string(ProfessionName(e.profession))
                               : kBookColumns[BookColUsed].width < 130 ? e.pctText + "%"  // (a narrow window: the share only)
                                                                    : e.pctText + "% (" + std::to_string(e.buildsUsing) + "/" +
                                                                          std::to_string(e.professionBuilds) + ")";
            lstrcpynA(item.pszText, text.c_str(), item.cchTextMax);
        }
        if (item.mask & LVIF_IMAGE) item.iImage = (s && s->icon >= 0) ? s->icon : p.bookNoIcon;
        return 0;
    }
    case NM_CUSTOMDRAW: {  // elite skills are written in gold
        NMLVCUSTOMDRAW* draw = (NMLVCUSTOMDRAW*)notice;
        if (draw->nmcd.dwDrawStage == CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW;
        if (draw->nmcd.dwDrawStage == CDDS_ITEMPREPAINT) {
            size_t row = (size_t)draw->nmcd.dwItemSpec;
            bool elite = false;
            if (row < p.bookRows.size()) {
                int idx = app.topSkills[p.bookRows[row]].dbIndex;
                elite = idx >= 0 && idx < (int)app.skillDB.skills.size() && app.skillDB.skills[idx].elite;
            }
            draw->clrText = elite ? kAccent : kText;
            draw->clrTextBk = kListBack;
        }
        return CDRF_DODEFAULT;
    }
    case LVN_ITEMCHANGED:
    case LVN_ODSTATECHANGED:
        UpdateBookDetail(p);
        return 0;
    case NM_DBLCLK:
        if (((NMITEMACTIVATE*)notice)->iItem >= 0 && app.choosingKeyFor == KeyTarget::None) AddBookSelection(p);
        return 0;
    case LVN_KEYDOWN:
        if (((NMLVKEYDOWN*)notice)->wVKey == 'A' && (GetKeyState(VK_CONTROL) & 0x8000))
            ListView_SetItemState(p.bookList, -1, LVIS_SELECTED, LVIS_SELECTED);
        return 0;
    }
    return 0;
}

// ---------------------------------------------------------------- the Add a skill box

void HideSuggestions(ControlPanel& p) {
    ShowWindow(p.suggestions, SW_HIDE);
}

// Fills the suggestions under the Add a skill box with skills that fit what's been typed.
void UpdateSuggestions(ControlPanel& p) {
    char typed[128];
    GetWindowTextA(p.addSkill, typed, sizeof typed);
    std::vector<int> fits = SuggestSkills(p.app->skillDB, typed, kMostSuggestions);
    SendMessageA(p.suggestions, LB_RESETCONTENT, 0, 0);
    if (fits.empty()) {
        HideSuggestions(p);
        return;
    }
    for (int skill : fits) SendMessageA(p.suggestions, LB_ADDSTRING, 0, (LPARAM)skill);
    SendMessageA(p.suggestions, LB_SETCURSEL, 0, 0);
    SetWindowPos(p.suggestions, HWND_TOP, kLeft, kAddBox.bottom + 2, kRight - kLeft,
                 (int)fits.size() * kSuggestionHeight + 4, SWP_SHOWWINDOW | SWP_NOACTIVATE);
}


// Adds a skill from the suggestions to the skill list, then waits for its keys.
void AddSuggestedSkill(ControlPanel& p, int skill) {
    App& app = *p.app;
    if (skill < 0 || skill >= (int)app.skillDB.skills.size()) return;
    std::string name = BaseName(app.skillDB.skills[skill].name);
    SetWindowTextA(p.addSkill, "");
    HideSuggestions(p);
    for (int i = 0; i < (int)app.skills.skills.size(); i++) {
        if (app.skills.skills[i].simple == Simplify(name)) {  // already there: just select it
            SelectSkills(p, {i});
            ShowNotice(p, name + " is already on your list.");
            return;
        }
    }
    int added = 0, updated = 0;
    ImportSkills(app.skills, name, added, updated);
    app.listChanged = true;
    FillList(p);
    int row = (int)app.skills.skills.size() - 1;  // (its place in the skill list: new skills go at the end)
    SelectSkills(p, {row});

    StartSelectKeys(p, {row});  // next: its keys
    ShowNotice(p, "Added " + name + ". Now press its keys or click your skills above, then Confirm (Esc = later).");
}

void AddTopSuggestion(ControlPanel& p) {
    int chosen = (int)SendMessageA(p.suggestions, LB_GETCURSEL, 0, 0);
    if (!IsWindowVisible(p.suggestions) || chosen < 0) {
        ShowNotice(p, "Type at least 2 letters of a skill's name, then pick it from the list.");
        return;
    }
    AddSuggestedSkill(p, (int)SendMessageA(p.suggestions, LB_GETITEMDATA, chosen, 0));
}

// The Add a skill box: Up and Down move through the suggestions, Enter adds one, Esc clears.
LRESULT CALLBACK AddSkillProc(HWND edit, UINT message, WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR data) {
    ControlPanel* p = (ControlPanel*)data;
    if (message == WM_GETDLGCODE) {  // ask to get these keys, instead of the window using them
        LRESULT code = DefSubclassProc(edit, message, wParam, lParam);
        MSG* m = (MSG*)lParam;
        if (m && m->message == WM_KEYDOWN &&
            (m->wParam == VK_RETURN || m->wParam == VK_ESCAPE || m->wParam == VK_UP || m->wParam == VK_DOWN))
            code |= DLGC_WANTMESSAGE;
        return code;
    }
    if (message == WM_KEYDOWN) {
        int count = (int)SendMessageA(p->suggestions, LB_GETCOUNT, 0, 0);
        int at = (int)SendMessageA(p->suggestions, LB_GETCURSEL, 0, 0);
        if (wParam == VK_DOWN && count > 0) {
            SendMessageA(p->suggestions, LB_SETCURSEL, std::min(at + 1, count - 1), 0);
            return 0;
        }
        if (wParam == VK_UP && count > 0) {
            SendMessageA(p->suggestions, LB_SETCURSEL, std::max(at - 1, 0), 0);
            return 0;
        }
        if (wParam == VK_RETURN) {
            AddTopSuggestion(*p);
            return 0;
        }
        if (wParam == VK_ESCAPE) {
            SetWindowTextA(edit, "");
            HideSuggestions(*p);
            return 0;
        }
    }
    if (message == WM_CHAR && (wParam == '\r' || wParam == 27)) return 0;  // no beep for Enter and Esc
    if (message == WM_KILLFOCUS && (HWND)wParam != p->suggestions) HideSuggestions(*p);
    return DefSubclassProc(edit, message, wParam, lParam);
}

// The suggestions: the one under the mouse lights up, and clicking it adds it.
LRESULT CALLBACK SuggestionsProc(HWND box, UINT message, WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR data) {
    ControlPanel* p = (ControlPanel*)data;
    if (message == WM_MOUSEMOVE || message == WM_LBUTTONUP) {
        LRESULT at = SendMessageA(box, LB_ITEMFROMPOINT, 0, lParam);
        bool inside = HIWORD(at) == 0;
        int item = LOWORD(at);
        if (inside && message == WM_MOUSEMOVE && SendMessageA(box, LB_GETCURSEL, 0, 0) != item)
            SendMessageA(box, LB_SETCURSEL, item, 0);
        if (inside && message == WM_LBUTTONUP) {
            AddSuggestedSkill(*p, (int)SendMessageA(box, LB_GETITEMDATA, item, 0));
            return 0;
        }
        if (message == WM_MOUSEMOVE) return 0;
    }
    if (message == WM_LBUTTONDOWN) return 0;  // (keeps the typing in the Add a skill box)
    return DefSubclassProc(box, message, wParam, lParam);
}



void HandleCommand(ControlPanel& p, int id, int code) {
    App& app = *p.app;
    ClosePopup(p);
    if (app.choosingKeyFor != KeyTarget::None) {  // keys pressed now are being chosen, not commands...
        if (app.choosingKeyFor != KeyTarget::Selected) return;
        if (id == IdSetKeys) ConfirmSelectKeys(p);  // ...but picking skills ends with Confirm or Cancel,
        if (id == IdCancelKeys) CancelSelectKeys(p);
        if (id != IdTabEquip && id != IdTabList && id != IdTabBook) return;
        CancelSelectKeys(p);  // ...or by going to another tab
    }
    if (id == IdAddSkill) {
        if (code == EN_CHANGE) UpdateSuggestions(p);
        return;
    }
    if (id == IdSuggestions) return;  // clicks on a suggestion are handled in SuggestionsProc
    if (id == IdMinDelay || id == IdMaxDelay || id == IdMissPct) {  // a delay or the miss share was typed
        if (code != EN_CHANGE || p.filling) return;
        HWND box = id == IdMinDelay ? p.minDelay : id == IdMaxDelay ? p.maxDelay : p.missPct;
        int& setting = id == IdMinDelay ? app.settings.delayMin : id == IdMaxDelay ? app.settings.delayMax : app.settings.missPercent;
        int value = std::max(0, std::min(atoi(TextOf(box).c_str()), id == IdMissPct ? kMostMissPercent : kMostDelayMs));
        if (value == setting) return;
        setting = value;
        WriteIni(app, "Game", id == IdMinDelay ? "DelayMin" : id == IdMaxDelay ? "DelayMax" : "MissPercent",
                 value > 0 ? std::to_string(value) : "");
        int low = std::min(app.settings.delayMin, app.settings.delayMax), high = std::max(app.settings.delayMin, app.settings.delayMax);
        if (id == IdMissPct)
            ShowNotice(p, value == 0 ? "No misses on purpose."
                                     : "About " + std::to_string(value) + " answers in 100 are pressed too late on purpose. Never a Rez skill.");
        else
            ShowNotice(p, high == 0 ? "No delay: skills are answered the moment they're seen."
                                    : "Each answer waits a random " + std::to_string(low) + " to " + std::to_string(high) +
                                          " ms first. A skill that ends sooner is missed.");
        return;
    }    if (id == IdRange || id == IdHoldMs) {  // Settings: Range or Key hold was typed
        if (code != EN_CHANGE || p.filling) return;
        bool range = id == IdRange;
        int value = atoi(TextOf(range ? p.rangeBox : p.holdBox).c_str()), low = range ? 100 : 10, high = range ? 5000 : 500;
        if (value < low || value > high) {
            ShowNotice(p, range ? "Range: from 100 to 5000 (1248 is spell range; the big circle on the compass is 5000)."
                                : "Key hold: from 10 to 500 ms.");
            return;
        }
        (range ? app.settings.range : app.settings.holdMs) = value;
        WriteIni(app, range ? "Game" : "General", range ? "Range" : "HoldMs", std::to_string(value));
        return;
    }
    if (id == IdOpenOn) {  // Settings: the tab PixelSpike opens on
        if (code != CBN_SELCHANGE) return;
        const char* names[] = {"Equipped", "My list", "Encyclopedia", "Last"};
        app.settings.openOn = std::clamp((int)SendMessageA(p.openOnBox, CB_GETCURSEL, 0, 0), 0, 3);
        WriteIni(app, "General", "OpenOn", names[app.settings.openOn]);
        return;
    }

    if (id == IdBookSearch) {
        if (code == EN_CHANGE) FillBook(p);
        return;
    }
    if (id == IdBookProfession || id == IdBookType) {
        if (code == CBN_SELCHANGE) FillBook(p);
        return;
    }
    if (id == IdListChoice) {  // a saved list was picked
        if (code != CBN_SELCHANGE) return;
        char name[256] = "";
        LRESULT at = SendMessageA(p.listChoice, CB_GETCURSEL, 0, 0);
        if (at != CB_ERR && SendMessageA(p.listChoice, CB_GETLBTEXTLEN, at, 0) < (LRESULT)sizeof name) {
            SendMessageA(p.listChoice, CB_GETLBTEXT, at, (LPARAM)name);
            if (Upper(name) != Upper(ListName(app))) LoadChosenList(p, name);
        }
        return;
    }
    if (id != IdDelete) p.deleteRows.clear();  // anything else cancels a half-done delete
    if (id != IdResetSettings) p.resetAskedAt = 0;
    if (id != IdDeleteList) p.deleteListName.clear();
    switch (id) {
    case IdTabEquip:
        ShowTab(p, TabEquipped);
        break;
    case IdTabList:
        ShowTab(p, TabList);
        break;
    case IdTabBook:
        ShowTab(p, TabBook);
        SetFocus(p.bookSearch);
        break;
    case IdSaveListAs:
        SaveListAsTyped(p);
        break;
    case IdDeleteList:
        DeleteLoadedList(p);
        break;
    case IdBookAdd:
        AddBookSelection(p);
        break;
    case IdPause:
        app.paused = !app.paused;
        Log(app.paused ? "Paused." : "Running again.");
        break;
    case IdNextFoeKey:
        StartChoosingKey(p, KeyTarget::NextFoe, {});
        break;
    case IdPauseKey:
        StartChoosingKey(p, KeyTarget::Pause, {});
        break;
    case IdBack:
        ToggleSettings(p);
        break;
    case IdBeep:
        app.settings.beep = !app.settings.beep;
        WriteIni(app, "General", "Beep", app.settings.beep ? "1" : "0");
        InvalidateRect(p.beepBox, nullptr, FALSE);
        break;
    case IdCustomColor: {  // any colour, from Windows' colour picker
        static COLORREF custom[16] = {};
        for (int i = 0; i < 16; i++)
            if (!custom[i]) custom[i] = i < kSwatchCount ? kSwatches[i].color : RGB(255, 255, 255);
        CHOOSECOLORA pick = {};
        pick.lStructSize = sizeof pick;
        pick.hwndOwner = p.window;
        pick.rgbResult = app.settings.glassColor;
        pick.lpCustColors = custom;
        pick.Flags = CC_FULLOPEN | CC_RGBINIT;
        if (ChooseColorA(&pick)) {
            SetGlass(p, pick.rgbResult);
            ShowNotice(p, "Glass colour: " + GlassName(pick.rgbResult) + ".");
        }
        break;
    }
    case IdResetSettings:
        ResetSettings(p);
        break;
    case IdPickFlags:
        app.settings.pickFlags = !app.settings.pickFlags;
        WriteIni(app, "Pickup", "Flags", app.settings.pickFlags ? "1" : "0");
        InvalidateRect(p.pickFlagsBox, nullptr, FALSE);
        break;
    case IdNearestItemKey:
        StartChoosingKey(p, KeyTarget::NearestItem, {});
        break;
    case IdNextItemKey:
        StartChoosingKey(p, KeyTarget::NextItem, {});
        break;
    case IdInteractKey:
        StartChoosingKey(p, KeyTarget::Interact, {});
        break;
    case IdSetKeys:  // pick skills for their keys: on My list, starting with the selected ones
        StartSelectKeys(p, p.tab == TabList ? SelectedRows(p) : std::vector<int>());
        break;
    case IDOK: {  // Enter
        HWND focus = GetFocus();
        if (focus == p.bookList || focus == p.bookSearch) AddBookSelection(p);
        else if (focus && GetParent(focus) == p.listChoice) SaveListAsTyped(p);  // typing in the List box
        break;
    }
    case IdViewList:
    case IdViewBoard:  // My list as a list grouped by priority, or as a board
        if (app.settings.gridView == (id == IdViewBoard)) break;
        app.settings.gridView = id == IdViewBoard;
        WriteIni(app, "Window", "ListView", app.settings.gridView ? "board" : "list");
        p.listScroll = 0;
        ShowTab(p, TabList);
        InvalidateRect(p.viewList, nullptr, FALSE);
        InvalidateRect(p.viewBoard, nullptr, FALSE);
        break;

    case IdDelete:
        DeleteSelected(p);
        break;
    }
}
// Lights up a button while the mouse is over it.
LRESULT CALLBACK ButtonHoverProc(HWND control, UINT message, WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR data) {
    HWND* hot = (HWND*)data;
    if (message == WM_MOUSEMOVE && *hot != control) {
        HWND previous = *hot;
        *hot = control;
        if (previous) InvalidateRect(previous, nullptr, FALSE);
        InvalidateRect(control, nullptr, FALSE);
        TRACKMOUSEEVENT track = {sizeof track, TME_LEAVE, control, 0};
        TrackMouseEvent(&track);  // ask Windows to tell us when the mouse leaves
    } else if (message == WM_MOUSELEAVE && *hot == control) {
        *hot = nullptr;
        InvalidateRect(control, nullptr, FALSE);
    }
    return DefSubclassProc(control, message, wParam, lParam);
}

// The caption button at this point of the window (CapGear, CapMin, CapClose), or -1.
int CaptionAt(const ControlPanel& p, POINT point) {
    for (int i = 0; i < 3; i++)
        if (PtInRect(&p.look.buttonHit[i], point)) return i;
    return -1;
}

// Which caption button is under the mouse, and which one the mouse went down on (-1 = none).
void SetCaptionLook(ControlPanel& p, int hot, int down) {
    if (hot == p.capHot && down == p.capDown) return;
    for (int i = 0; i < 3; i++)
        if (i == hot || i == down || i == p.capHot || i == p.capDown) InvalidateRect(p.window, &p.look.buttonArea[i], FALSE);
    p.capHot = hot;
    p.capDown = down;
}

// Remembers where the window is, so it opens there next time.
void SaveWindowPlace(ControlPanel& p) {
    if (IsIconic(p.window)) return;  // (a minimized window has no place)
    RECT area;
    GetWindowRect(p.window, &area);
    Settings& s = p.app->settings;
    if (!s.haveWindowPlace || s.windowX != area.left || s.windowY != area.top) {
        s.haveWindowPlace = true;
        s.windowX = area.left;
        s.windowY = area.top;
        WriteIni(*p.app, "Window", "X", std::to_string(area.left));
        WriteIni(*p.app, "Window", "Y", std::to_string(area.top));
    }
    if (s.windowWidth != kWindowWidth || s.windowHeight != kWindowHeight) {  // ...and how big it is
        s.windowWidth = kWindowWidth;
        s.windowHeight = kWindowHeight;
        WriteIni(*p.app, "Window", "Width", std::to_string(kWindowWidth));
        WriteIni(*p.app, "Window", "Height", std::to_string(kWindowHeight));
    }
}

// ---------------------------------------------------------------- resizing
// Puts every button, box and list where LayOut says it goes.

void Place(HWND control, int x, int y, int width, int height) {
    SetWindowPos(control, nullptr, x, y, width, height, SWP_NOZORDER | SWP_NOACTIVATE);
}

void PlaceTypingBox(HWND box, RECT frame) {
    Place(box, frame.left + 8, frame.top + 6, frame.right - frame.left - 16, 22);
}

// A row of buttons spreads out with the window: `x` is a place in the smallest window, and the
// row, which ran from `from` to the right edge there, now runs from `newFrom`.
int Across(int x, int from, int newFrom) {
    return newFrom + (x - from) * (kRight - newFrom) / (kUsualWidth - 26 - from);
}

void PlaceControls(ControlPanel& p) {
    int wider = kWindowWidth - kUsualWidth;
    int afterBar = kBarArea.right + 10;
    Place(p.pause, afterBar, kBarY, kRight - afterBar, kBarIcon);

    PlaceTypingBox(p.minDelay, kMinDelayBox);
    PlaceTypingBox(p.maxDelay, kMaxDelayBox);
    PlaceTypingBox(p.missPct, kMissBox);

    // The My list tab.
    Place(p.listChoice, 70, 266, 250 + wider, 420);
    Place(p.saveAs, 326 + wider, 264, 96, 32);
    Place(p.deleteList, 428 + wider, 264, 106, 32);
    PlaceTypingBox(p.addSkill, kAddBox);
    bool narrow = wider < -40;  // (shorter hints in the boxes when they're narrow)
    SendMessageW(p.addSkill, EM_SETCUEBANNER, TRUE, (LPARAM)(narrow ? L"Add a skill" : L"Add a skill: type its name"));
    SendMessageW(p.bookSearch, EM_SETCUEBANNER, TRUE, (LPARAM)(narrow ? L"Search" : L"Search name or text"));
    Place(p.viewList, kRight - 116, 302, 56, 32);
    Place(p.viewBoard, kRight - 56, 302, 56, 32);
    Place(p.deleteSkill, kRight - 110, kActionRowY, 110, 32);
    p.shownMode = -1;
    UpdateKeyButtons(p);  // (Set keys for selected and Cancel)

    // The Encyclopedia tab.
    PlaceTypingBox(p.bookSearch, kBookSearchBox);
    int professionX = kBookSearchBox.right + 6, professionWidth = wider >= 0 ? 144 + wider / 4 : 144 + wider / 10;
    Place(p.bookProfession, professionX, 266, professionWidth, 420);
    Place(p.bookType, professionX + professionWidth + 6, 266, kRight - (professionX + professionWidth + 6), 420);
    Place(p.bookList, kBookListArea.left, kBookListArea.top, kBookListArea.right - kBookListArea.left,
          kBookListArea.bottom - kBookListArea.top);
    for (int i = 0; i < kBookColumnCount; i++) ListView_SetColumnWidth(p.bookList, i, kBookColumns[i].width);
    Place(p.bookAdd, kLeft, kBookCount.top, 170, 34);
    PlaceSettings(p);
}
// "Set keys for selected" and Cancel: at the top right of the Equipped tab, and at the bottom
// left of My list. While skills are being picked it says "Confirm (3)" (with a gold edge once
// skills and keys are picked) and Cancel shows next to it.
void UpdateKeyButtons(ControlPanel& p) {
    if (!p.setKeys) return;
    const App& app = *p.app;
    bool picking = PickingSkills(p), onTab = p.tab == TabEquipped || p.tab == TabList;
    bool ready = picking && !app.choosingRows.empty() && !app.chosenKeys.empty();
    SetTextIfChanged(p.setKeys, picking ? "Confirm (" + std::to_string(app.choosingRows.size()) + ")" : "Set keys for selected");
    int mode = (picking ? 1 : 0) + (ready ? 2 : 0) + p.tab * 4;
    if (mode == p.shownMode) return;
    bool moved = (mode & ~2) != (p.shownMode & ~2) || p.shownMode < 0;
    p.shownMode = mode;
    InvalidateRect(p.setKeys, nullptr, FALSE);  // (its gold edge)
    if (!moved) return;
    if (p.tab == TabEquipped) {
        if (picking) {
            Place(p.setKeys, kRight - 220, 258, 126, 30);
            Place(p.cancelKeys, kRight - 88, 258, 88, 30);
        } else {
            Place(p.setKeys, kRight - 190, 258, 190, 30);
        }
    } else {
        Place(p.setKeys, kLeft, kActionRowY, picking ? 150 : 200, 32);
        Place(p.cancelKeys, kLeft + 156, kActionRowY, 100, 32);
    }
    ShowWindow(p.setKeys, onTab ? SW_SHOW : SW_HIDE);
    ShowWindow(p.cancelKeys, onTab && picking ? SW_SHOW : SW_HIDE);
}

// The window was dragged to a new size: lay everything out again and redraw its frame to fit.
void ResizePanel(ControlPanel& p, int width, int height) {
    width = std::max(width, kSmallestWidth);
    height = std::max(height, kSmallestHeight);
    if (width == kWindowWidth && height == kWindowHeight) return;
    LayOut(width, height);
    BuildWindowLook(p.look, kWindowWidth, kWindowHeight);
    SetWindowRgn(p.window, p.look.shape, TRUE);
    ShowWindow(p.suggestions, SW_HIDE);
    p.popup.open = false;
    PlaceControls(p);
    InvalidateRect(p.window, nullptr, FALSE);
}

// ---------------------------------------------------------------- the Settings page: placing and changing

void PlaceTypingBox(HWND box, RECT frame);

// Puts the page's buttons and boxes where they go (scrolled), showing the ones that fit in view
// (and none of them when the page isn't open).
void PlaceSettings(ControlPanel& p) {
    if (!p.back) return;
    bool open = p.tab == TabSettings;
    Place(p.back, kLeft + 4, kSettingsHeadY, 92, kTabHeight);
    ShowWindow(p.back, open ? SW_SHOW : SW_HIDE);
    SettingsPlaces s = PlaceSettingsPage(p);
    struct Spot {
        HWND control;
        RECT where;
        bool typing;
    };
    std::vector<Spot> spots = {
        {p.customColor, {s.x0, s.colourName + 2, s.x0 + 130, s.colourName + 32}, false},
        {p.rangeBox, RangeBoxFrame(s), true},
        {p.holdBox, HoldBoxFrame(s), true},
        {p.pauseKey, {s.x0, s.pause + 2, s.x0 + std::min(110, s.label1 - 10 - s.x0), s.pause + 34}, false},
        {p.nextFoeKey, {s.x1, s.pause + 2, std::min(s.x1 + 100, (int)kRight), s.pause + 34}, false},
        {p.beepBox, {kLeft + 8, s.otherRow + 2, s.narrow ? kRight : s.label1 - 8, s.otherRow + 34}, false},
        {p.openOnBox, {s.narrow ? s.x0 : s.x1, s.openRow + 4, s.narrow ? std::min((int)kRight, s.x0 + 200) : kRight, s.openRow + 34}, false},
        {p.resetSettings, {kLeft + 8, s.reset + 2, kLeft + 180, s.reset + 34}, false},
        {p.pickFlagsBox, {kLeft + 8, s.pickTicks + 2, kRight, s.pickTicks + 34}, false},
        {p.nearestItemKey, {s.x0, s.pickKeys + 2, s.x0 + std::min(110, s.label1 - 10 - s.x0), s.pickKeys + 34}, false},
        {p.nextItemKey, {s.x1, s.pickKeys + 2, std::min(s.x1 + 100, (int)kRight), s.pickKeys + 34}, false},
        {p.interactKey, {s.x0, s.pickInteract + 2, s.x0 + std::min(110, s.label1 - 10 - s.x0), s.pickInteract + 34}, false}};

    for (const Spot& spot : spots) {
        RECT r = spot.where;
        if (spot.typing) PlaceTypingBox(spot.control, r);
        else if (spot.control == p.openOnBox) Place(spot.control, r.left, r.top, r.right - r.left, 420);
        else Place(spot.control, r.left, r.top, r.right - r.left, r.bottom - r.top);
        bool fits = r.top >= s.content.top && r.bottom <= s.content.bottom;
        ShowWindow(spot.control, open && fits ? SW_SHOW : SW_HIDE);
    }
}

void ScrollSettings(ControlPanel& p, int by) {
    SettingsPlaces s = PlaceSettingsPage(p);
    int most = std::max(0, s.height - (int)(s.content.bottom - s.content.top));
    int scroll = std::clamp(p.settingsScroll + by, 0, most);
    if (scroll == p.settingsScroll) return;
    p.settingsScroll = scroll;
    PlaceSettings(p);
    InvalidateRect(p.window, &kSettingsArea, FALSE);
}

// How solid the whole window (and the small menu) is: 40 to 100 %. Below 100 the game shows through.
void ApplyOpacity(ControlPanel& p) {
    int opacity = std::clamp(p.app->settings.opacity, 40, 100);
    for (HWND window : {p.window, p.popupWindow}) {
        if (!window) continue;
        LONG_PTR style = GetWindowLongPtrA(window, GWL_EXSTYLE);
        if (opacity >= 100) {
            if (style & WS_EX_LAYERED) {
                SetWindowLongPtrA(window, GWL_EXSTYLE, style & ~WS_EX_LAYERED);
                RedrawWindow(window, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_FRAME);
            }
        } else {
            if (!(style & WS_EX_LAYERED)) SetWindowLongPtrA(window, GWL_EXSTYLE, style | WS_EX_LAYERED);
            SetLayeredWindowAttributes(window, 0, (BYTE)(opacity * 255 / 100), LWA_ALPHA);
        }
    }
}

// The glass colour or its intensity changed (or the settings file was edited): colour everything again.
void ApplyLook(ControlPanel& p) {
    const Settings& s = p.app->settings;
    ChooseGlass(s.glassColor, s.glassIntensity);
    BuildWindowLook(p.look, kWindowWidth, kWindowHeight);
    SetWindowRgn(p.window, p.look.shape, TRUE);
    if (p.listBrush) DeleteObject(p.listBrush);
    p.listBrush = CreateSolidBrush(kListBack);
    if (p.bookList) {
        ListView_SetBkColor(p.bookList, kListBack);
        ListView_SetTextBkColor(p.bookList, kListBack);
        ListView_SetTextColor(p.bookList, kText);
    }
    ApplyOpacity(p);
    RedrawWindow(p.window, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN);
}

void SaveLook(ControlPanel& p) {
    const Settings& s = p.app->settings;
    char hex[8];
    snprintf(hex, sizeof hex, "%02X%02X%02X", GetRValue(s.glassColor), GetGValue(s.glassColor), GetBValue(s.glassColor));
    WriteIni(*p.app, "Look", "GlassColor", hex);
    WriteIni(*p.app, "Look", "Intensity", std::to_string(s.glassIntensity));
    WriteIni(*p.app, "Look", "Opacity", std::to_string(s.opacity));
}

void SetGlass(ControlPanel& p, COLORREF color) {
    p.app->settings.glassColor = color;
    ApplyLook(p);
    SaveLook(p);
}

// A slider is dragged to this point: its value follows the mouse, and the window changes at once.
void DragSlider(ControlPanel& p, int x) {
    SettingsPlaces s = PlaceSettingsPage(p);
    RECT track = SliderTrack(s, p.sliderDrag);
    int low = SliderLow(p.sliderDrag), high = SliderHigh(p.sliderDrag);
    int value = low + (int)std::lround((double)(std::clamp(x, (int)track.left, (int)track.right) - track.left) * (high - low) /
                                       std::max(1, (int)(track.right - track.left)));
    Settings& set = p.app->settings;
    if (p.sliderDrag == 0 && value != set.glassIntensity) {
        set.glassIntensity = value;
        ApplyLook(p);
    } else if (p.sliderDrag == 1 && value != set.opacity) {
        set.opacity = value;
        ApplyOpacity(p);
        InvalidateRect(p.window, &kSettingsArea, FALSE);
    } else if (p.sliderDrag == 2 && value != set.pickHalfMetres) {
        set.pickHalfMetres = value;
        InvalidateRect(p.window, &kSettingsArea, FALSE);
    }
}

void SavePickDistance(ControlPanel& p) {
    char metres[16];
    snprintf(metres, sizeof metres, "%.1f", p.app->settings.pickHalfMetres / 2.0);
    WriteIni(*p.app, "Pickup", "Distance", metres);
}

void EndSliderDrag(ControlPanel& p) {
    if (p.sliderDrag < 0) return;
    int which = p.sliderDrag;
    p.sliderDrag = -1;
    if (GetCapture() == p.window) ReleaseCapture();
    if (which == 2) SavePickDistance(p);
    else SaveLook(p);
    InvalidateRect(p.window, &kSettingsArea, FALSE);
}

// A click (the left button going down) on the Settings page: a swatch, or a slider.
void ClickSettings(ControlPanel& p, POINT point) {
    SetFocus(p.window);
    int swatch = SwatchAt(p, point);
    if (swatch >= 0) {
        SetGlass(p, kSwatches[swatch].color);
        ShowNotice(p, std::string("Glass colour: ") + kSwatches[swatch].name + ".");
        return;
    }
    int slider = SliderAt(p, point);
    if (slider >= 0) {
        p.sliderDrag = slider;
        SetCapture(p.window);
        DragSlider(p, point.x);
    }
}

// The gear: opens Settings, or goes back to the tab you were on.
void ToggleSettings(ControlPanel& p) {
    if (p.tab == TabSettings) {
        ShowTab(p, p.tabBeforeSettings);
        return;
    }
    if (PickingSkills(p)) CancelSelectKeys(p);
    if (p.app->choosingKeyFor != KeyTarget::None) return;
    p.tabBeforeSettings = p.tab;
    p.settingsScroll = 0;
    ShowTab(p, TabSettings);
}

// Reset to defaults takes two clicks, like Delete. It puts back everything on the Settings page
// (not your lists, Delay or Miss).
void ResetSettings(ControlPanel& p) {
    if (GetTickCount() - p.resetAskedAt > 5000) {
        p.resetAskedAt = GetTickCount();
        ShowNotice(p, "Click Reset to defaults again to put everything on this page back as it was at first.");
        return;
    }
    p.resetAskedAt = 0;
    App& app = *p.app;
    Settings& s = app.settings;
    s.glassColor = kDefaultGlass, s.glassIntensity = kDefaultIntensity, s.opacity = 100;
    s.range = 1248, s.holdMs = 50, s.beep = true, s.openOn = 0;
    s.pause = {"Num2", VK_NUMPAD2};
    s.nextFoe = {"Tab", VK_TAB};
    s.pickFlags = true, s.pickHalfMetres = 4;
    s.nearestItem = {";", VK_OEM_1}, s.nextItem = {"[", VK_OEM_4}, s.interact = {"Space", VK_SPACE};
    SaveLook(p);
    SavePickDistance(p);
    WriteIni(app, "Pickup", "Flags", "1");
    WriteIni(app, "Pickup", "NearestItemKey", ";");
    WriteIni(app, "Pickup", "NextItemKey", "[");
    WriteIni(app, "Pickup", "InteractKey", "Space");
    WriteIni(app, "Game", "Range", "1248");
    WriteIni(app, "General", "HoldMs", "50");
    WriteIni(app, "General", "Beep", "1");
    WriteIni(app, "General", "OpenOn", "Equipped");
    WriteIni(app, "Hotkeys", "Pause", "Num2");
    WriteIni(app, "Game", "NextFoeKey", "Tab");
    SendMessageA(p.openOnBox, CB_SETCURSEL, 0, 0);
    ApplyLook(p);
    FillList(p);
    ShowNotice(p, "Everything on this page is back as it was at first.");
}

// A click on the Equipped tab: a skill starts picking skills for their keys (with it picked);
// while picking, a skill is picked (or not any more), and a row's name picks the whole row.
void ClickEquipped(ControlPanel& p, POINT point) {
    int place = EquipSkillAt(p, point);
    if (!PickingSkills(p)) {
        if (place >= 0) StartSelectKeys(p, {place});
        return;
    }
    if (place >= 0) TogglePicked(p, place);
    else if (EquipLabelAt(p, point) > 0) TogglePickedGroup(p, TierPlaces(*p.app, EquipLabelAt(p, point)));
}

bool PointOnMyList(const ControlPanel& p, POINT point) {
    RECT area = ListContent(p);
    return PtInRect(&area, point) != 0;
}

// A click (the left button going down) on My list.
// A row's Reset button on My list: takes the priority away from every skill in that row. It
// takes two clicks, like Delete. The skills stay on the list, with their keys (on the bench, or
// under "No priority").
void ResetTierRow(ControlPanel& p, int tier) {
    std::vector<int> places = GroupPlaces(p, tier);
    if (tier <= 0 || places.empty()) return;
    std::string name = TierName(tier);
    std::string count = places.size() == 1 ? "1 skill" : std::to_string(places.size()) + " skills";
    if (p.resetTier != tier || GetTickCount() - p.resetTierAt > kResetConfirmMs) {
        p.resetTier = tier;
        p.resetTierAt = GetTickCount();
        ShowNotice(p, "Click Reset again to take the priority away from the " + count + " in " + name + ". " +
                          (places.size() == 1 ? "It stays" : "They stay") + " on your list, with " +
                          (places.size() == 1 ? "its" : "their") + " keys.");
        InvalidateRect(p.window, &kPageArea, FALSE);
        return;
    }
    p.resetTier = -1;
    SetSkillsTier(p.app->skills, places, 0);
    p.app->listChanged = true;
    FillList(p);
    Log("Skill list: %s reset (%s without a priority now).", name.c_str(), count.c_str());
    ShowNotice(p, name + " is empty now. The " + count + (places.size() == 1 ? " has" : " have") +
                      " no priority, so " + (places.size() == 1 ? "it isn't" : "they aren't") + " reacted to (still on your list).");
}

void ClickMyList(ControlPanel& p, POINT point) {
    ListBox box = ListBoxAt(p, point);
    SetFocus(p.window);  // (so the keys 0 to 4, Delete and Ctrl+A work)
    if (box.kind != BoxReset && p.resetTier >= 0) {  // anything else cancels a half-done Reset
        p.resetTier = -1;
        InvalidateRect(p.window, &kPageArea, FALSE);
    }
    if (PickingSkills(p)) {  // picking skills for their keys: a skill, or a whole group or row
        if (box.kind == BoxSkill) TogglePicked(p, box.place);
        else if (box.kind == BoxGroup || box.kind == BoxLabel) TogglePickedGroup(p, GroupPlaces(p, box.tier));
        return;
    }
    switch (box.kind) {
    case BoxSkill: {
        if (OnTick(p, box, point)) {
            ToggleSkillsOn(p, box.place);
            return;
        }
        if (OnChip(p, box, point)) {
            std::vector<int> places = ClickedSkills(p, box.place);
            RECT chip = box.area;
            OpenPopup(p, places, {ListColumnX(ListColTier) + 4, chip.bottom - 4}, false);
            return;
        }
        // Select it, and get ready to drag. A skill that's selected already (with others) keeps
        // the selection until the mouse is let go, so several can be dragged together.
        bool modifier = (GetKeyState(VK_CONTROL) & 0x8000) || (GetKeyState(VK_SHIFT) & 0x8000);
        p.dragPending = IsSelected(p, box.place) && !modifier ? box.place : -1;
        if (p.dragPending < 0) ClickSkill(p, box.place);
        p.dragArmed = true;
        p.dragFrom = point;
        p.dropTier = p.dropSwap = -1;
        SetCapture(p.window);
        return;
    }
    case BoxReset:  // a row's Reset button
        ResetTierRow(p, box.tier);
        return;
    case BoxGroup:  // fold the group away, or open it again
        p.collapsed[box.tier] = !p.collapsed[box.tier];
        InvalidateRect(p.window, &kPageArea, FALSE);
        return;
    case BoxLabel:
    case BoxFree:  // the board: move the selected skills to this row
        if (p.selected.empty()) ShowNotice(p, "Select skills first (click them), then click a row's name or a free slot to move them there.");
        else AssignTier(p, box.tier);
        return;
    default:  // empty space: select nothing
        if (!(GetKeyState(VK_CONTROL) & 0x8000) && !(GetKeyState(VK_SHIFT) & 0x8000)) SelectSkills(p, {});
        return;
    }
}
// Whether a point of the window is on the grip in its bottom right corner.
bool InGrip(POINT point) {
    return point.x >= kWindowWidth - kGripSize && point.y >= kWindowHeight - kGripSize && point.x < kWindowWidth &&
           point.y < kWindowHeight;
}



// Windows calls this whenever something happens to the window: a click, a key, closing it...
LRESULT CALLBACK PanelProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    ControlPanel* p = (ControlPanel*)GetWindowLongPtrA(window, GWLP_USERDATA);
    if (!p) return DefWindowProcA(window, message, wParam, lParam);
    switch (message) {
    case WM_COMMAND:
        HandleCommand(*p, LOWORD(wParam), HIWORD(wParam));
        return 0;
    case WM_NOTIFY:
        if (((NMHDR*)lParam)->hwndFrom == p->bookList) return HandleBookNotice(*p, (NMHDR*)lParam);
        return 0;
    case WM_MEASUREITEM:  // how tall each suggestion is
        ((MEASUREITEMSTRUCT*)lParam)->itemHeight = kSuggestionHeight;
        return TRUE;
    case WM_DRAWITEM: {  // a button or a suggestion needs drawing
        DRAWITEMSTRUCT* item = (DRAWITEMSTRUCT*)lParam;
        if (item->CtlID == IdSuggestions) {
            DrawSuggestion(*p->app, item, p->font, p->smallFont);
            return TRUE;
        }
        char text[256];
        GetWindowTextA(item->hwndItem, text, sizeof text);
        if (item->CtlID == IdTabEquip || item->CtlID == IdTabList || item->CtlID == IdTabBook) {
            int tab = item->CtlID == IdTabEquip ? TabEquipped : item->CtlID == IdTabList ? TabList : TabBook;
            DrawTabLook(item->hDC, item->rcItem, text, p->tab == tab,
                        p->hot == item->hwndItem, (item->itemState & ODS_FOCUS) != 0, p->font);
            return TRUE;
        }
        if (item->CtlID == IdViewList || item->CtlID == IdViewBoard) {  // the chosen view is lit, the other dark
            bool chosen = p->app->settings.gridView == (item->CtlID == IdViewBoard);
            HBRUSH panel = CreateSolidBrush(kPanel);
            FillRect(item->hDC, &item->rcItem, panel);
            DeleteObject(panel);
            DrawRounded(item->hDC, item->rcItem, chosen ? kButtonHot : p->hot == item->hwndItem ? kButton : kButtonDown,
                        chosen ? kEdgeHot : kEdge, 10);
            SelectObject(item->hDC, p->smallFont);
            SetBkMode(item->hDC, TRANSPARENT);
            SetTextColor(item->hDC, chosen ? kText : kTextDim);
            DrawTextA(item->hDC, text, -1, &item->rcItem, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            return TRUE;
        }
        if (item->CtlID == IdBeep || item->CtlID == IdPickFlags) {  // Settings: a tick box
            bool on = item->CtlID == IdBeep ? p->app->settings.beep : p->app->settings.pickFlags;
            DrawTickBoxLook(item->hDC, item->rcItem, text, on, p->hot == item->hwndItem,
                            (item->itemState & ODS_FOCUS) != 0, p->font);
            return TRUE;
        }
        DrawButtonLook(item->hDC, item->rcItem, item->CtlID == IdBack ? std::string("\xE2\x86\x90  Back") : std::string(text),
                       p->hot == item->hwndItem, (item->itemState & ODS_SELECTED) != 0, (item->itemState & ODS_FOCUS) != 0, p->font);
        if (item->CtlID == IdSetKeys && PickingSkills(*p) && !p->app->choosingRows.empty() && !p->app->chosenKeys.empty()) {
            // Confirm, once there are skills and keys picked: a gold edge.
            HPEN pen = CreatePen(PS_SOLID, 2, kAccent);
            HGDIOBJ oldPen = SelectObject(item->hDC, pen), oldBrush = SelectObject(item->hDC, GetStockObject(NULL_BRUSH));
            RoundRect(item->hDC, item->rcItem.left + 1, item->rcItem.top + 1, item->rcItem.right, item->rcItem.bottom, 10, 10);
            SelectObject(item->hDC, oldPen);
            SelectObject(item->hDC, oldBrush);
            DeleteObject(pen);
        }
        return TRUE;
    }
    case WM_LBUTTONDBLCLK: {  // double-click a skill on My list: set its keys. Elsewhere it's just another click.
        POINT point = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
        ListBox box = ListBoxAt(*p, point);
        if (box.kind == BoxSkill && !OnTick(*p, box, point) && !OnChip(*p, box, point) && !PickingSkills(*p) && !p->popup.open) {
            StartSelectKeys(*p, ClickedSkills(*p, box.place));
            return 0;
        }
        return SendMessageA(window, WM_LBUTTONDOWN, wParam, lParam);
    }
    case WM_MOUSEWHEEL:  // My list scrolls
        if (p->tab == TabList) {
            ClosePopup(*p);
            p->listScroll = std::max(0, std::min(MostListScroll(*p), p->listScroll - GET_WHEEL_DELTA_WPARAM(wParam) * 54 / WHEEL_DELTA));
            InvalidateRect(window, &kPageArea, FALSE);
        } else if (p->tab == TabSettings) {  // the Settings page scrolls
            ScrollSettings(*p, -GET_WHEEL_DELTA_WPARAM(wParam) * 48 / WHEEL_DELTA);
        }
        return 0;
    case WM_CAPTURECHANGED:  // (something else took the mouse in the middle of a drag, or while the menu is open)
        if (p->capDown >= 0 && (HWND)lParam != window) SetCaptionLook(*p, -1, -1);
        if (p->sliderDrag >= 0 && (HWND)lParam != window) EndSliderDrag(*p);
        if (p->popup.open && (HWND)lParam != window) {
            p->popup.open = false;
            ShowWindow(p->popupWindow, SW_HIDE);
            InvalidateRect(window, &kPageArea, FALSE);
        }
        if (p->resizing && (HWND)lParam != window) {
            p->resizing = false;
            SaveWindowPlace(*p);
        }
        if (p->dragArmed && (HWND)lParam != window) {
            p->dragArmed = p->dragging = false;
            p->dropTier = p->dropSwap = p->dragPending = -1;
            InvalidateRect(window, &kPageArea, FALSE);
        }
        return 0;
    case WM_SETCURSOR:  // a diagonal arrow over the corner grip; a hand over things that can be clicked
        if ((HWND)wParam == window && LOWORD(lParam) == HTCLIENT) {
            POINT at;
            GetCursorPos(&at);
            ScreenToClient(window, &at);
            if (p->resizing || InGrip(at)) {
                SetCursor(LoadCursor(nullptr, IDC_SIZENWSE));
                return TRUE;
            }
            if (p->handCursor || p->dragging) {
                SetCursor(LoadCursor(nullptr, IDC_HAND));
                return TRUE;
            }
        }
        break;
    case WM_CTLCOLOREDIT:  // the Add a skill box
    case WM_CTLCOLORLISTBOX:
        SetTextColor((HDC)wParam, kText);
        SetBkColor((HDC)wParam, kListBack);
        return (LRESULT)p->listBrush;
    case WM_NCHITTEST: {  // dragging the title bar moves the window
        POINT point = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
        ScreenToClient(window, &point);
        if (point.y < kTitleHeight && CaptionAt(*p, point) < 0) return HTCAPTION;
        return HTCLIENT;
    }
    case WM_MOUSEMOVE: {
        POINT point = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
        if (p->resizing) {  // the corner grip is being dragged: the window follows the mouse
            POINT now;
            GetCursorPos(&now);
            SetWindowPos(window, nullptr, 0, 0, p->resizeStart.cx + (now.x - p->resizeFrom.x),
                         p->resizeStart.cy + (now.y - p->resizeFrom.y), SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
            UpdateWindow(window);
            return 0;
        }
        if (p->sliderDrag >= 0) {  // a slider on the Settings page is being dragged
            DragSlider(*p, point.x);
            return 0;
        }
        if (p->dragArmed) {  // the mouse is down on a skill of My list: once it moves, the selected skills are dragged
            if (!p->dragging && (abs(point.x - p->dragFrom.x) > 5 || abs(point.y - p->dragFrom.y) > 5)) {
                p->dragging = true;
                if (p->dragPending >= 0 && !IsSelected(*p, p->dragPending)) ClickSkill(*p, p->dragPending);
                p->dropTier = p->dropSwap = -2;  // (so the first UpdateDrop says what letting go would do)
            }
            if (p->dragging) {
                p->dragAt = point;
                RECT area = ListContent(*p);  // near the top or bottom edge: scroll
                if (point.y < area.top + 18) p->listScroll = std::max(0, p->listScroll - 14);
                else if (point.y > area.bottom - 18) p->listScroll = std::min(MostListScroll(*p), p->listScroll + 14);
                UpdateDrop(*p, point);
                InvalidateRect(window, &kPageArea, FALSE);
            }
            return 0;
        }
        if (p->popup.open) {  // the item under the mouse lights up
            int item = PopupItemAt(*p, point);
            if (item != p->popup.hot) {
                p->popup.hot = item;
                InvalidateRect(p->popupWindow, nullptr, FALSE);
            }
        }
        int caption = CaptionAt(*p, point);
        SetCaptionLook(*p, caption, p->capDown);
        bool over = caption >= 0;
        SetHotHeader(*p, HeaderAt(*p, point));
        SetHotSlot(*p, EquipSkillAt(*p, point));
        // What's under the mouse on My list (or a row's name on the Equipped tab).
        int item = -1, tier = -1, reset = -1;
        bool chip = false, hand = p->hotHeader >= 0 || p->hotSlot >= 0 || (p->popup.open && PopupItemAt(*p, point) >= 0);
        if (p->tab == TabList && !p->popup.open) {
            ListBox box = ListBoxAt(*p, point);
            if (box.kind == BoxSkill) {
                item = box.place;
                chip = OnChip(*p, box, point);
                hand |= chip || OnTick(*p, box, point) || PickingSkills(*p);
            } else if (box.kind == BoxReset) {
                reset = box.tier;
                hand = true;
            } else if (box.kind == BoxGroup || box.kind == BoxLabel || (box.kind == BoxFree && !p->selected.empty())) {
                tier = box.tier;
                hand = true;
            }
        }
        if (p->tab == TabEquipped && PickingSkills(*p) && EquipLabelAt(*p, point) > 0) {
            tier = EquipLabelAt(*p, point);
            hand = true;
        }
        if (p->tab == TabSettings) {  // a colour swatch lights up (and its name shows); swatches and sliders can be clicked
            int swatch = SwatchAt(*p, point);
            if (swatch != p->hotSwatch) {
                p->hotSwatch = swatch;
                InvalidateRect(window, &kSettingsArea, FALSE);
            }
            hand |= swatch >= 0 || SliderAt(*p, point) >= 0;
        }
        if (item != p->hotItem || chip != p->hotChip || tier != p->hotTier || reset != p->hotReset) {
            p->hotItem = item;
            p->hotChip = chip;
            p->hotTier = tier;
            p->hotReset = reset;
            InvalidateRect(window, &kPageArea, FALSE);
        }
        p->handCursor = hand;
        if (over || hand || item >= 0 || tier >= 0) {
            TRACKMOUSEEVENT track = {sizeof track, TME_LEAVE, window, 0};
            TrackMouseEvent(&track);
        }
        return 0;
    }
    case WM_MOUSELEAVE:
        SetCaptionLook(*p, -1, p->capDown);
        if (p->hotSwatch >= 0) {
            p->hotSwatch = -1;
            InvalidateRect(window, &kSettingsArea, FALSE);
        }
        SetHotHeader(*p, -1);
        SetHotSlot(*p, -1);
        if (p->hotItem >= 0 || p->hotTier >= 0 || p->hotReset >= 0) {
            p->hotItem = p->hotTier = p->hotReset = -1;
            InvalidateRect(window, &kPageArea, FALSE);
        }
        p->handCursor = false;
        return 0;
    case WM_LBUTTONDOWN: {
        POINT point = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
        HideSuggestions(*p);
        if (p->popup.open) {  // the small menu: an item, or a click anywhere else closes it
            int item = PopupItemAt(*p, point);
            if (item >= 0) RunPopupItem(*p, item);
            else ClosePopup(*p);
            return 0;
        }
        if (InGrip(point)) {  // start dragging the corner grip (Windows doesn't resize a window without a border itself)
            p->resizing = true;
            GetCursorPos(&p->resizeFrom);
            p->resizeStart = {kWindowWidth, kWindowHeight};
            SetCapture(window);
        } else if (CaptionAt(*p, point) >= 0) {  // a caption button: it's pressed when the mouse is let go over it
            SetCapture(window);
            SetCaptionLook(*p, CaptionAt(*p, point), CaptionAt(*p, point));
        } else if (HeaderAt(*p, point) >= 0 && !PickingSkills(*p)) {
            SortByHeader(*p, HeaderAt(*p, point));
        } else if (p->tab == TabList && ListBoxAt(*p, point).kind >= 0 && PointOnMyList(*p, point)) {
            ClickMyList(*p, point);
        } else if (p->tab == TabSettings) {
            ClickSettings(*p, point);
        } else if (p->tab == TabEquipped) {
            ClickEquipped(*p, point);
        }
        return 0;
    }
    case WM_RBUTTONDOWN: {  // a skill on My list: its menu
        POINT point = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
        ClosePopup(*p);
        ListBox box = ListBoxAt(*p, point);
        if (box.kind == BoxSkill && !PickingSkills(*p)) {
            SetFocus(window);
            OpenPopup(*p, ClickedSkills(*p, box.place), point, true);
        }
        return 0;
    }
    case WM_LBUTTONUP: {
        POINT point = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
        // (A drag or a resize is ended before the mouse is let go of: letting go of it tells the
        // window "something else took the mouse", which would otherwise cancel them.)
        if (p->resizing) {  // the grip was let go: remember the new size
            p->resizing = false;
            ReleaseCapture();
            SaveWindowPlace(*p);
            return 0;
        }
        if (p->sliderDrag >= 0) {  // a slider was let go: save its value
            EndSliderDrag(*p);
            return 0;
        }
        if (p->dragArmed) {  // a skill was let go: onto a priority (drop), or where it was (just select it)
            bool dragged = p->dragging;
            int pending = p->dragPending;
            p->dragArmed = p->dragging = false;
            p->dragPending = -1;
            ReleaseCapture();
            if (dragged) DropSkills(*p);
            else if (pending >= 0) ClickSkill(*p, pending);
            p->dropTier = p->dropSwap = -1;
            InvalidateRect(window, &kPageArea, FALSE);
            return 0;
        }
        if (p->popup.open) return 0;  // (the click that opened the menu: it keeps the mouse while it's open)
        int down = p->capDown, caption = CaptionAt(*p, point);
        SetCaptionLook(*p, caption, -1);  // (before letting go of the mouse, which would forget which button it went down on)
        ReleaseCapture();
        if (down < 0 || caption != down) return 0;
        if (down == CapClose) PostMessageA(window, WM_CLOSE, 0, 0);
        if (down == CapGear) ToggleSettings(*p);
        if (down == CapMin) {  // down to the taskbar, like any window
            SetCaptionLook(*p, -1, -1);
            ShowWindow(window, SW_MINIMIZE);
        }
        return 0;
    }    case WM_ERASEBKGND:
        return 1;  // PaintPanel draws everything
    case WM_PAINT: {
        PAINTSTRUCT paint;
        HDC dc = BeginPaint(window, &paint);
        PaintPanel(*p, dc);
        EndPaint(window, &paint);
        return 0;
    }
    case WM_GETMINMAXINFO:  // it can't be made smaller than the size everything fits in
        ((MINMAXINFO*)lParam)->ptMinTrackSize = {kSmallestWidth, kSmallestHeight};
        return 0;
    case WM_WINDOWPOSCHANGING: {  // (the same limit, for every way of resizing)
        WINDOWPOS* place = (WINDOWPOS*)lParam;
        if (!(place->flags & SWP_NOSIZE) && !IsIconic(window)) {
            place->cx = std::max(place->cx, kSmallestWidth);
            place->cy = std::max(place->cy, kSmallestHeight);
        }
        return 0;
    }
    case WM_SIZE:
        if (wParam != SIZE_MINIMIZED) ResizePanel(*p, LOWORD(lParam), HIWORD(lParam));
        return 0;
    case WM_EXITSIZEMOVE:  // the window was dragged somewhere, or to a new size
        SaveWindowPlace(*p);
        return 0;
    case WM_CLOSE:
        SaveWindowPlace(*p);
        DestroyWindow(window);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);  // closing the window quits PixelSpike
        return 0;
    }
    return DefWindowProcA(window, message, wParam, lParam);
}

// The small menu's own window: it only draws the menu (the main window handles the mouse).
LRESULT CALLBACK PopupProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    ControlPanel* p = (ControlPanel*)GetWindowLongPtrA(window, GWLP_USERDATA);
    if (message == WM_NCHITTEST) return HTTRANSPARENT;
    if (message == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
    if (message == WM_ERASEBKGND) return 1;
    if (message == WM_PAINT && p) {
        PAINTSTRUCT paint;
        HDC dc = BeginPaint(window, &paint);
        RECT r = p->popup.area;
        int width = r.right - r.left, height = r.bottom - r.top;
        HDC canvas = CreateCompatibleDC(dc);
        HBITMAP buffer = CreateCompatibleBitmap(dc, std::max(1, width), std::max(1, height));
        HGDIOBJ old = SelectObject(canvas, buffer);
        SetViewportOrgEx(canvas, -r.left, -r.top, nullptr);  // (the menu draws in the main window's coordinates)
        PaintPopup(*p, canvas);
        SetViewportOrgEx(canvas, 0, 0, nullptr);
        BitBlt(dc, 0, 0, width, height, canvas, 0, 0, SRCCOPY);
        SelectObject(canvas, old);
        DeleteObject(buffer);
        DeleteDC(canvas);
        EndPaint(window, &paint);
        return 0;
    }
    return DefWindowProcA(window, message, wParam, lParam);
}

// ---------------------------------------------------------------- building the window

HWND AddButton(ControlPanel& p, const char* text, int id, int x, int y, int width, int height = 34) {
    HWND button = CreateWindowExA(0, "BUTTON", text, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, x, y,
                                  width, height, p.window, (HMENU)(INT_PTR)id, GetModuleHandleA(nullptr), nullptr);
    SetWindowSubclass(button, ButtonHoverProc, 0, (DWORD_PTR)&p.hot);
    return button;
}

// A typing box without a border of its own (PaintPanel draws a frame around it).
HWND AddTypingBox(ControlPanel& p, int id, RECT frame, const wchar_t* hint) {
    HWND box = CreateWindowExA(0, "EDIT", "", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, frame.left + 8,
                               frame.top + 6, frame.right - frame.left - 16, 22, p.window, (HMENU)(INT_PTR)id,
                               GetModuleHandleA(nullptr), nullptr);
    SendMessageA(box, WM_SETFONT, (WPARAM)p.font, TRUE);
    SendMessageW(box, EM_SETCUEBANNER, TRUE, (LPARAM)hint);
    return box;
}

// A box that drops down a list of choices. `typing` = a name can also be typed into it.
HWND AddChoiceBox(ControlPanel& p, int id, int x, int y, int width, bool typing) {
    HWND box = CreateWindowExA(0, "COMBOBOX", "",
                               WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | CBS_HASSTRINGS |
                                   (typing ? CBS_DROPDOWN | CBS_AUTOHSCROLL : CBS_DROPDOWNLIST),
                               x, y, width, 420, p.window, (HMENU)(INT_PTR)id, GetModuleHandleA(nullptr), nullptr);
    SendMessageA(box, WM_SETFONT, (WPARAM)p.font, TRUE);
    SetWindowTheme(box, L"DarkMode_CFD", nullptr);  // the dark look
    SendMessageA(box, CB_SETITEMHEIGHT, (WPARAM)-1, 24);
    SendMessageA(box, CB_SETITEMHEIGHT, 0, 24);
    return box;
}

void AddChoice(HWND box, const char* text, int data) {
    LRESULT at = SendMessageA(box, CB_ADDSTRING, 0, (LPARAM)text);
    SendMessageA(box, CB_SETITEMDATA, at, data);
}

// Makes a dark list of skills with their icons.
void StyleSkillList(HWND list, HFONT font, HIMAGELIST icons) {
    SendMessageA(list, WM_SETFONT, (WPARAM)font, TRUE);
    SetWindowTheme(list, L"DarkMode_Explorer", nullptr);  // dark scroll bar and selection
    ListView_SetBkColor(list, kListBack);
    ListView_SetTextBkColor(list, kListBack);
    ListView_SetTextColor(list, kText);
    ListView_SetImageList(list, icons, LVSIL_SMALL);
}

void AddColumns(HWND list, std::initializer_list<int> widths) {
    int i = 0;
    for (int width : widths) {
        LVCOLUMNA column = {};
        column.mask = LVCF_WIDTH;
        column.cx = width;
        ListView_InsertColumn(list, i++, &column);
    }
}

// Builds the Encyclopedia tab: a search box, a profession and a type to narrow it down, the
// skills that fit, and the Add to my list button. (The selected skill's details are drawn by
// PaintBookPage.)
void BuildBookPage(ControlPanel& p) {
    const SkillDB& db = p.app->skillDB;
    HINSTANCE program = GetModuleHandleA(nullptr);
    for (const TopSkillEntry& e : p.app->topSkills) p.bookTexts.push_back(TopSkillSearchText(e, db));

    p.bookSearch = AddTypingBox(p, IdBookSearch, kBookSearchBox, L"Search name or text");
    p.bookProfession = AddChoiceBox(p, IdBookProfession, 222, 266, 144, false);
    AddChoice(p.bookProfession, "All professions", -2);
    for (int profession = 1; profession <= 10; profession++) AddChoice(p.bookProfession, ProfessionName(profession), profession);
    SendMessageA(p.bookProfession, CB_SETCURSEL, 0, 0);
    p.bookType = AddChoiceBox(p, IdBookType, 372, 266, kRight - 372, false);
    // The kinds of skill: All types, Spells, Attacks, Signets, Glyphs, Skills, Other (see SkillGroupOf).
    for (int group = GroupAll; group < kSkillGroupCount; group++) AddChoice(p.bookType, SkillGroupName(group), group);
    SendMessageA(p.bookType, CB_SETCURSEL, 0, 0);

    // Every skill icon once, in the skill data's order, so a row's picture is just the icon's number.
    p.bookIcons = ImageList_Create(32, 32, ILC_COLOR24, (int)db.icons.size() + 1, 8);
    for (const Image& icon : db.icons) {
        HBITMAP picture = MakeThumbnail(icon, 32);
        ImageList_Add(p.bookIcons, picture, nullptr);
        DeleteObject(picture);
    }
    HBITMAP unknown = MakeUnknownIcon(32);
    p.bookNoIcon = ImageList_Add(p.bookIcons, unknown, nullptr);
    DeleteObject(unknown);

    // The list asks for each row as it's shown (LVS_OWNERDATA), so 1,500 skills cost nothing.
    p.bookList = CreateWindowExA(0, WC_LISTVIEWA, "",
                                 WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_CLIPSIBLINGS | LVS_REPORT | LVS_OWNERDATA |
                                     LVS_SHOWSELALWAYS | LVS_NOCOLUMNHEADER,
                                 kBookListArea.left, kBookListArea.top, kBookListArea.right - kBookListArea.left,
                                 kBookListArea.bottom - kBookListArea.top, p.window, (HMENU)(INT_PTR)IdBookList, program,
                                 nullptr);
    StyleSkillList(p.bookList, p.font, p.bookIcons);
    ListView_SetExtendedListViewStyle(p.bookList, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    AddColumns(p.bookList, {kBookColumns[0].width, kBookColumns[1].width, kBookColumns[2].width, kBookColumns[3].width});

    HWND add = AddButton(p, "Add to my list", IdBookAdd, kLeft, 700, 170);
    p.bookAdd = add;
    p.bookPage = {p.bookSearch, p.bookProfession, p.bookType, p.bookList, add};
    FillBook(p);
}

void MakeFonts(HFONT& font, HFONT& smallFont, HFONT& bigFont, HFONT& titleFont) {
    NONCLIENTMETRICSA metrics = {};
    metrics.cbSize = sizeof metrics;
    SystemParametersInfoA(SPI_GETNONCLIENTMETRICS, sizeof metrics, &metrics, 0);
    metrics.lfMessageFont.lfHeight = -16;  // bigger than usual, to be easy to read
    font = CreateFontIndirectA(&metrics.lfMessageFont);
    metrics.lfMessageFont.lfHeight = -14;
    smallFont = CreateFontIndirectA(&metrics.lfMessageFont);
    metrics.lfMessageFont.lfHeight = -22;
    metrics.lfMessageFont.lfWeight = FW_BOLD;
    bigFont = CreateFontIndirectA(&metrics.lfMessageFont);
    metrics.lfMessageFont.lfHeight = -17;
    titleFont = CreateFontIndirectA(&metrics.lfMessageFont);
}

// Builds the Settings page's buttons and boxes (PlaceSettings puts them where they go).
void BuildSettingsPage(ControlPanel& p) {
    p.back = AddButton(p, "Back", IdBack, kLeft + 4, kSettingsHeadY, 92, kTabHeight);
    p.customColor = AddButton(p, "Any colour...", IdCustomColor, 0, 0, 130, 30);
    p.rangeBox = AddTypingBox(p, IdRange, {0, 0, 80, 32}, L"1248");
    p.holdBox = AddTypingBox(p, IdHoldMs, {0, 0, 60, 32}, L"50");
    for (HWND box : {p.rangeBox, p.holdBox}) SetWindowLongA(box, GWL_STYLE, GetWindowLongA(box, GWL_STYLE) | ES_NUMBER);
    SendMessageA(p.rangeBox, EM_SETLIMITTEXT, 4, 0);
    SendMessageA(p.holdBox, EM_SETLIMITTEXT, 3, 0);
    p.pauseKey = AddButton(p, "", IdPauseKey, 0, 0, 110, 32);
    p.nextFoeKey = AddButton(p, "", IdNextFoeKey, 0, 0, 100, 32);
    p.beepBox = AddButton(p, "Beep on pause and resume", IdBeep, 0, 0, 220, 32);
    p.openOnBox = AddChoiceBox(p, IdOpenOn, 0, 0, 150, false);
    for (const char* name : {"Equipped", "My list", "Encyclopedia", "The tab used last"}) SendMessageA(p.openOnBox, CB_ADDSTRING, 0, (LPARAM)name);
    SendMessageA(p.openOnBox, CB_SETCURSEL, p.app->settings.openOn, 0);
    p.resetSettings = AddButton(p, "Reset to defaults", IdResetSettings, 0, 0, 170, 32);
    p.pickFlagsBox = AddButton(p, "Pick up flags", IdPickFlags, 0, 0, 200, 32);
    p.nearestItemKey = AddButton(p, "", IdNearestItemKey, 0, 0, 110, 32);
    p.nextItemKey = AddButton(p, "", IdNextItemKey, 0, 0, 100, 32);
    p.interactKey = AddButton(p, "", IdInteractKey, 0, 0, 110, 32);
    p.settingsPage = {p.customColor, p.rangeBox, p.holdBox, p.pauseKey, p.nextFoeKey, p.beepBox, p.openOnBox, p.resetSettings,
                      p.pickFlagsBox, p.nearestItemKey, p.nextItemKey, p.interactKey};
    for (HWND control : p.settingsPage) ShowWindow(control, SW_HIDE);
    ShowWindow(p.back, SW_HIDE);
}

void OpenPanelWindow(ControlPanel& p, App& app) {
    p.app = &app;
    ChooseGlass(app.settings.glassColor, app.settings.glassIntensity);  // (every colour comes from the glass colour)
    INITCOMMONCONTROLSEX controls = {sizeof controls, ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES};  // (the encyclopedia is a list view)
    InitCommonControlsEx(&controls);

    // The window is built in "scaled" mode, so Windows makes it bigger when display scaling
    // (125%, 150%...) is on, like normal windows.
    DPI_AWARENESS_CONTEXT previous = SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_UNAWARE_GDISCALED);

    HINSTANCE program = GetModuleHandleA(nullptr);
    WNDCLASSEXA type = {};
    type.cbSize = sizeof type;
    type.style = CS_DBLCLKS;  // (My list uses double-clicks)
    type.lpfnWndProc = PanelProc;
    type.hInstance = program;
    type.hCursor = LoadCursor(nullptr, IDC_ARROW);
    type.hIcon = (HICON)LoadImageA(program, MAKEINTRESOURCEA(1), IMAGE_ICON, 32, 32, 0);
    type.hIconSm = (HICON)LoadImageA(program, MAKEINTRESOURCEA(1), IMAGE_ICON, 16, 16, 0);
    type.lpszClassName = "PixelSpikePanel";
    RegisterClassExA(&type);
    WNDCLASSEXA menuType = {};
    menuType.cbSize = sizeof menuType;
    menuType.lpfnWndProc = PopupProc;
    menuType.hInstance = program;
    menuType.hCursor = LoadCursor(nullptr, IDC_HAND);
    menuType.lpszClassName = "PixelSpikeMenu";
    RegisterClassExA(&menuType);

    // The size it was left at last time (never bigger than the screen it's on), and where it
    // was left, if its title bar would still be on a screen there.
    POINT grip = {app.settings.windowX + kSmallestWidth / 2, app.settings.windowY + kTitleHeight / 2};
    HMONITOR screen = app.settings.haveWindowPlace ? MonitorFromPoint(grip, MONITOR_DEFAULTTONULL) : nullptr;
    MONITORINFO screenInfo = {};
    screenInfo.cbSize = sizeof screenInfo;
    GetMonitorInfoA(screen ? screen : MonitorFromPoint({0, 0}, MONITOR_DEFAULTTOPRIMARY), &screenInfo);
    LayOut(std::min(app.settings.windowWidth, (int)(screenInfo.rcWork.right - screenInfo.rcWork.left)),
           std::min(app.settings.windowHeight, (int)(screenInfo.rcWork.bottom - screenInfo.rcWork.top)));
    int x = std::max(0, (GetSystemMetrics(SM_CXSCREEN) - kWindowWidth) / 2);
    int y = std::max(0, (GetSystemMetrics(SM_CYSCREEN) - kWindowHeight) / 2 - 20);
    if (screen) {
        x = app.settings.windowX;
        y = app.settings.windowY;
    }
    p.window = CreateWindowExA(WS_EX_CONTROLPARENT | WS_EX_APPWINDOW, "PixelSpikePanel", "PixelSpike",
                               WS_POPUP | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN, x, y, kWindowWidth,
                               kWindowHeight, nullptr, nullptr, program, nullptr);
    SetWindowLongPtrA(p.window, GWLP_USERDATA, (LONG_PTR)&p);
    p.popupWindow = CreateWindowExA(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, "PixelSpikeMenu", "", WS_POPUP, 0, 0, 10, 10,
                                    p.window, nullptr, program, nullptr);  // (owned by the window: it stays on top of it)
    SetWindowLongPtrA(p.popupWindow, GWLP_USERDATA, (LONG_PTR)&p);
    BuildWindowLook(p.look, kWindowWidth, kWindowHeight);
    // Cut the window to the frame's shape, so nothing dark shows around its curved edges.
    // (Windows owns the shape from here on.)
    SetWindowRgn(p.window, p.look.shape, FALSE);
    MakeFonts(p.font, p.smallFont, p.bigFont, p.titleFont);
    p.listBrush = CreateSolidBrush(kListBack);

    int afterBar = kBarArea.right + 10;
    p.pause = AddButton(p, "", IdPause, afterBar, kBarY, kRight - afterBar, kBarIcon);
    p.minDelay = AddTypingBox(p, IdMinDelay, kMinDelayBox, L"min");
    p.maxDelay = AddTypingBox(p, IdMaxDelay, kMaxDelayBox, L"max");
    p.missPct = AddTypingBox(p, IdMissPct, kMissBox, L"0");
    for (HWND box : {p.minDelay, p.maxDelay, p.missPct})  // numbers only
        SetWindowLongA(box, GWL_STYLE, GetWindowLongA(box, GWL_STYLE) | ES_NUMBER);
    SendMessageA(p.minDelay, EM_SETLIMITTEXT, 4, 0);
    SendMessageA(p.maxDelay, EM_SETLIMITTEXT, 4, 0);
    SendMessageA(p.missPct, EM_SETLIMITTEXT, 2, 0);
    p.tabEquip = AddButton(p, "Equipped", IdTabEquip, kLeft + 8, kTabsY, 112, kTabHeight);
    p.tabList = AddButton(p, "My list", IdTabList, kLeft + 124, kTabsY, 100, kTabHeight);
    p.tabBook = AddButton(p, "Encyclopedia", IdTabBook, kLeft + 228, kTabsY, 140, kTabHeight);

    // ---- the My list tab
    p.listChoice = AddChoiceBox(p, IdListChoice, 70, 266, 250, true);
    SendMessageA(p.listChoice, CB_LIMITTEXT, 60, 0);
    HWND saveAs = AddButton(p, "Save as", IdSaveListAs, 326, 264, 96, 32);
    HWND deleteList = AddButton(p, "Delete list", IdDeleteList, 428, 264, kRight - 428, 32);

    p.addSkill = AddTypingBox(p, IdAddSkill, kAddBox, L"Add a skill: type its name");
    SetWindowSubclass(p.addSkill, AddSkillProc, 0, (DWORD_PTR)&p);
    p.viewList = AddButton(p, "List", IdViewList, kRight - 116, 302, 56, 32);
    p.viewBoard = AddButton(p, "Board", IdViewBoard, kRight - 56, 302, 56, 32);

    // (My list's skills are drawn by PaintMyList, and the small menu by PaintPopup.)
    // The suggestions open over the list, so they're made after it (on top of it).
    p.suggestions = CreateWindowExA(0, "LISTBOX", "",
                                    WS_CHILD | WS_BORDER | WS_CLIPSIBLINGS | LBS_OWNERDRAWFIXED | LBS_NOTIFY |
                                        LBS_NOINTEGRALHEIGHT,
                                    kLeft, kAddBox.bottom + 2, kRight - kLeft, 100, p.window,
                                    (HMENU)(INT_PTR)IdSuggestions, program, nullptr);
    SetWindowSubclass(p.suggestions, SuggestionsProc, 0, (DWORD_PTR)&p);

    // Set keys for selected and its Cancel (on the Equipped and My list tabs), and Delete.
    p.setKeys = AddButton(p, "Set keys for selected", IdSetKeys, kLeft, kActionRowY, 200, 32);
    p.cancelKeys = AddButton(p, "Cancel", IdCancelKeys, kLeft + 156, kActionRowY, 100, 32);
    ShowWindow(p.cancelKeys, SW_HIDE);
    HWND deleteSkill = AddButton(p, "Delete", IdDelete, kRight - 110, kActionRowY, 110, 32);
    p.listPage = {p.viewList, p.viewBoard, p.listChoice, saveAs, deleteList, p.addSkill, deleteSkill};
    p.equipPage = {};
    p.saveAs = saveAs, p.deleteList = deleteList, p.deleteSkill = deleteSkill;
    BuildBookPage(p);
    BuildSettingsPage(p);
    PlaceControls(p);
    ShowTab(p, app.settings.openOn == 3 ? app.settings.lastTab : std::min(app.settings.openOn, 2));

    SetThreadDpiAwarenessContext(previous);
    FillListChoices(p);
    FillList(p);
    UpdatePanelTexts(p);
    ApplyOpacity(p);
    ShowWindow(p.window, SW_SHOWNORMAL);
}

// Hands waiting clicks, keys and redraws to the window. Returns false once the window is closed.
bool PumpMessages(ControlPanel& p) {
    MSG message;
    while (PeekMessageA(&message, nullptr, 0, 0, PM_REMOVE)) {
        if (message.message == WM_QUIT) return false;
        // While keys are being chosen, the window ignores the keyboard (the main loop reads the keys).
        bool keyboard = message.message >= WM_KEYFIRST && message.message <= WM_KEYLAST;
        if (keyboard && p.app->choosingKeyFor != KeyTarget::None) continue;
        if (message.message == WM_KEYDOWN && HandlePanelKey(p, message.wParam)) continue;  // (My list's keys, Esc for the menu)
        if (IsDialogMessageA(p.window, &message)) continue;  // makes Tab move between the controls
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }
    return true;
}