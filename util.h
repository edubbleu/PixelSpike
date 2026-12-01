// util.h - small helpers used all over PixelSpike.
#pragma once
#include <windows.h>
#include <cctype>
#include <cstdarg>
#include <cstdio>
#include <deque>
#include <string>

// ---------------------------------------------------------------- the log
// Everything PixelSpike does is written to "PixelSpike log.txt" (with the time), and the newest
// lines are also shown at the bottom of the window.

std::string g_logPath;                // set once at the start
std::deque<std::string> g_recentLog;  // the newest lines, for the window
int g_logCount = 0;                   // goes up with every line, so the window knows to redraw
const size_t kRecentLogLines = 6;

// (The "format" attribute asks the compiler to check the %d and %s codes like it does for printf.)
__attribute__((format(printf, 1, 2))) void Log(const char* format, ...) {
    char text[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof text, format, args);
    va_end(args);

    SYSTEMTIME now;
    GetLocalTime(&now);
    char stamp[16];
    snprintf(stamp, sizeof stamp, "%02d:%02d:%02d", now.wHour, now.wMinute, now.wSecond);
    g_recentLog.push_back(std::string(stamp) + "  " + text);
    if (g_recentLog.size() > kRecentLogLines) g_recentLog.pop_front();
    g_logCount++;

    if (g_logPath.empty()) return;
    FILE* file = fopen(g_logPath.c_str(), "ab");
    if (!file) return;
    fprintf(file, "%04d-%02d-%02d %s  %s\r\n", now.wYear, now.wMonth, now.wDay, stamp, text);
    fclose(file);
}

// Starts the log file. A log that has grown past 1 MB is started fresh.
void StartLog(const std::string& path) {
    g_logPath = path;
    WIN32_FILE_ATTRIBUTE_DATA info = {};
    if (GetFileAttributesExA(path.c_str(), GetFileExInfoStandard, &info) && info.nFileSizeLow > 1000000)
        DeleteFileA(path.c_str());
}

std::string Upper(std::string text) {
    for (char& c : text) c = (char)toupper((unsigned char)c);
    return text;
}

// Removes spaces, tabs and line breaks from both ends.
std::string Trim(const std::string& text) {
    size_t start = text.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = text.find_last_not_of(" \t\r\n");
    return text.substr(start, end - start + 1);
}

// UTF-16 text (what Windows uses) -> UTF-8 text (what the rest of PixelSpike uses).
std::string ToUtf8(const wchar_t* text, int length = -1) {
    if (!text || length == 0) return "";
    int size = WideCharToMultiByte(CP_UTF8, 0, text, length, nullptr, 0, nullptr, nullptr);
    if (size <= 0) return "";
    std::string out(size, '\0');
    WideCharToMultiByte(CP_UTF8, 0, text, length, &out[0], size, nullptr, nullptr);
    if (length < 0) out.pop_back();  // drop the end-of-text marker
    return out;
}

// When a file was last changed (used to notice when you save an edited file).
FILETIME LastWriteTime(const std::string& path) {
    WIN32_FILE_ATTRIBUTE_DATA info = {};
    GetFileAttributesExA(path.c_str(), GetFileExInfoStandard, &info);
    return info.ftLastWriteTime;
}
