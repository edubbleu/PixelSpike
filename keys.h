// keys.h - key names, pressing keys and mouse buttons, and noticing hotkeys.
#pragma once
#include <windows.h>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include "util.h"

#ifndef MAPVK_VK_TO_VSC_EX
#define MAPVK_VK_TO_VSC_EX 4
#endif

// Keys whose names aren't just a letter, a number, an F-key or a numpad key.
struct NamedKey {
    const char* name;
    WORD code;  // the Windows "virtual key" code
};
const NamedKey kNamedKeys[] = {
    {"Space", VK_SPACE},      {"Enter", VK_RETURN},         {"Tab", VK_TAB},
    {"Esc", VK_ESCAPE},       {"Backspace", VK_BACK},       {"Shift", VK_SHIFT},
    {"Ctrl", VK_CONTROL},     {"Alt", VK_MENU},             {"Up", VK_UP},
    {"Down", VK_DOWN},        {"Left", VK_LEFT},            {"Right", VK_RIGHT},
    {"Insert", VK_INSERT},    {"Delete", VK_DELETE},        {"Home", VK_HOME},
    {"End", VK_END},          {"PageUp", VK_PRIOR},         {"PageDown", VK_NEXT},
    {"CapsLock", VK_CAPITAL}, {"LeftClick", VK_LBUTTON},    {"RightClick", VK_RBUTTON},
    {"MiddleClick", VK_MBUTTON}, {"Mouse4", VK_XBUTTON1},   {"Mouse5", VK_XBUTTON2},
    {"[", VK_OEM_4},          {"]", VK_OEM_6},              {"Pause", VK_PAUSE},
    {"ScrollLock", VK_SCROLL}, {";", VK_OEM_1},
};

// "E", "F5", "Num3", "Space", "LeftClick", "0x45" -> a Windows key code. 0 = not a key name.
WORD ParseKey(const std::string& name) {
    std::string n = Upper(name);
    if (n.size() == 1 && isalnum((unsigned char)n[0])) return (WORD)n[0];  // A-Z, 0-9
    if (n.size() >= 2 && n[0] == 'F' && isdigit((unsigned char)n[1])) {
        int number = atoi(n.c_str() + 1);
        if (number >= 1 && number <= 24) return (WORD)(VK_F1 + number - 1);
    }
    if (n.size() == 4 && n.rfind("NUM", 0) == 0 && isdigit((unsigned char)n[3]))
        return (WORD)(VK_NUMPAD0 + (n[3] - '0'));
    if (n.size() > 2 && n.rfind("0X", 0) == 0) return (WORD)strtoul(n.c_str() + 2, nullptr, 16);
    for (const NamedKey& k : kNamedKeys)
        if (n == Upper(k.name)) return k.code;
    return 0;
}

// The opposite of ParseKey: a Windows key code -> the name used in the settings file.
std::string KeyName(WORD code) {
    if ((code >= 'A' && code <= 'Z') || (code >= '0' && code <= '9')) return std::string(1, (char)code);
    if (code >= VK_F1 && code <= VK_F24) return "F" + std::to_string(code - VK_F1 + 1);
    if (code >= VK_NUMPAD0 && code <= VK_NUMPAD9) return "Num" + std::to_string(code - VK_NUMPAD0);
    for (const NamedKey& k : kNamedKeys)
        if (k.code == code) return k.name;
    char hex[8];
    snprintf(hex, sizeof hex, "0x%02X", code);
    return hex;
}

bool IsMouseButton(WORD code) {
    return code == VK_LBUTTON || code == VK_RBUTTON || code == VK_MBUTTON ||
           code == VK_XBUTTON1 || code == VK_XBUTTON2;
}

// A key or mouse button going down, or coming up.
// Keys are sent as the keyboard's hardware "scan code", because many games only listen for those.
void SendKeyEvent(WORD key, bool up) {
    INPUT event = {};
    if (IsMouseButton(key)) {
        event.type = INPUT_MOUSE;  // clicks wherever the mouse pointer is
        if (key == VK_LBUTTON) event.mi.dwFlags = up ? MOUSEEVENTF_LEFTUP : MOUSEEVENTF_LEFTDOWN;
        else if (key == VK_RBUTTON) event.mi.dwFlags = up ? MOUSEEVENTF_RIGHTUP : MOUSEEVENTF_RIGHTDOWN;
        else if (key == VK_MBUTTON) event.mi.dwFlags = up ? MOUSEEVENTF_MIDDLEUP : MOUSEEVENTF_MIDDLEDOWN;
        else {  // the side buttons
            event.mi.dwFlags = up ? MOUSEEVENTF_XUP : MOUSEEVENTF_XDOWN;
            event.mi.mouseData = (key == VK_XBUTTON1) ? XBUTTON1 : XBUTTON2;
        }
    } else {
        event.type = INPUT_KEYBOARD;
        UINT scan = MapVirtualKeyA(key, MAPVK_VK_TO_VSC_EX);
        if ((scan & 0xFF) == 0) {  // a key with no scan code: send its key code instead
            event.ki.wVk = key;
            event.ki.dwFlags = up ? KEYEVENTF_KEYUP : 0;
        } else {
            event.ki.wScan = (WORD)(scan & 0xFF);
            event.ki.dwFlags = KEYEVENTF_SCANCODE;
            if (scan & 0xFF00) event.ki.dwFlags |= KEYEVENTF_EXTENDEDKEY;  // arrows, Insert, Home...
            if (up) event.ki.dwFlags |= KEYEVENTF_KEYUP;
        }
    }
    SendInput(1, &event, sizeof(INPUT));
}

// Holds a key or mouse button down for holdMs, then lets go (waiting meanwhile).
void PressKey(WORD key, int holdMs) {
    SendKeyEvent(key, false);
    Sleep(holdMs);
    SendKeyEvent(key, true);
}

// The same without waiting, where every millisecond counts (picking up a flag): the key goes down
// now and ReleaseKeys, called every time around the main loop, lets it go holdMs later. So
// PixelSpike keeps watching the game meanwhile and can press the next key the moment it's needed.
struct HeldKey {
    WORD key;
    DWORD upAt;
};
std::vector<HeldKey> g_heldKeys;

void ReleaseKeys(bool all) {
    DWORD now = GetTickCount();
    for (size_t i = 0; i < g_heldKeys.size();) {
        if (all || (int)(now - g_heldKeys[i].upAt) >= 0) {
            SendKeyEvent(g_heldKeys[i].key, true);
            g_heldKeys.erase(g_heldKeys.begin() + i);
        } else {
            i++;
        }
    }
}

void TapKey(WORD key, int holdMs) {
    for (size_t i = 0; i < g_heldKeys.size(); i++) {
        if (g_heldKeys[i].key != key) continue;
        SendKeyEvent(key, true);  // still down from before: let it go first, so this is a new press
        g_heldKeys.erase(g_heldKeys.begin() + i);
        break;
    }
    SendKeyEvent(key, false);
    g_heldKeys.push_back({key, GetTickCount() + (DWORD)holdMs});
}

bool IsDown(WORD key) {
    return key != 0 && (GetAsyncKeyState(key) & 0x8000) != 0;
}

// True only at the moment a key goes down, not for the whole time it is held.
bool JustPressed(WORD key, bool& wasDown) {
    bool isDown = IsDown(key);
    bool pressed = isDown && !wasDown;
    wasDown = isDown;
    return pressed;
}

// Reads a list of key names like "W, A, S, D" into key codes.
std::vector<WORD> ParseKeyList(const std::string& text) {
    std::vector<WORD> keys;
    size_t start = 0;
    while (start <= text.size()) {
        size_t comma = text.find(',', start);
        if (comma == std::string::npos) comma = text.size();
        std::string name = Trim(text.substr(start, comma - start));
        if (!name.empty()) {
            WORD code = ParseKey(name);
            if (code) keys.push_back(code);
            else Log("Warning: \"%s\" in a key list isn't a key name, so it's skipped.", name.c_str());
        }
        start = comma + 1;
    }
    return keys;
}

// Like ParseKeyList, but only succeeds if every part is a real key name (and there's at least one).
// Used to tell "Fireball, 1, 2" (a name and two keys) from "Soul Rend: Overload" (just a name).
bool TryParseKeyList(const std::string& text, std::vector<WORD>& keys) {
    keys.clear();
    size_t start = 0;
    while (start <= text.size()) {
        size_t comma = text.find(',', start);
        if (comma == std::string::npos) comma = text.size();
        WORD code = ParseKey(Trim(text.substr(start, comma - start)));
        if (code == 0) {
            keys.clear();
            return false;
        }
        keys.push_back(code);
        start = comma + 1;
    }
    return !keys.empty();
}

// Key codes -> "1, 2, 3" (the way key lists are written in the files).
std::string KeyListName(const std::vector<WORD>& keys) {
    std::string text;
    for (WORD k : keys) text += (text.empty() ? "" : ", ") + KeyName(k);
    return text;
}

// The first key or mouse button you're holding down, apart from the ones in `ignore`. 0 = none.
WORD KeyDownExcept(const std::vector<WORD>& ignore) {
    for (int code = 1; code < 255; code++) {
        if (code >= VK_LSHIFT && code <= VK_RMENU) continue;  // left/right Shift, Ctrl, Alt repeat Shift, Ctrl, Alt
        if (!IsDown((WORD)code)) continue;
        bool ignored = false;
        for (WORD k : ignore) ignored |= k == code;
        if (!ignored) return (WORD)code;
    }
    return 0;
}

// The first key or mouse button being held down right now, or 0 if none.
// (Codes are checked in order, so plain "Shift" is found before "left Shift".)
WORD FirstKeyDown() {
    for (int code = 1; code < 255; code++)
        if (IsDown((WORD)code)) return (WORD)code;
    return 0;
}
