// theme.h - the look of the PixelSpike window: Aero glass, in the colour of your choice.
//
// Everything is worked out from one glass colour and its intensity (see ChooseGlass), like the
// "window color" of Windows Vista: the glass frame and title bar, the caption buttons (gear,
// minimize, close), and the colours of the buttons, tabs and lists inside. The glass is painted:
// it looks the same wherever the window is. (The whole window can be made see-through with the
// opacity setting instead; see window.h.) The app icon is Shatter Enchantment as a glossy tile.
#pragma once
#include <windows.h>
#include <commctrl.h>
#include <objidl.h>
#include <gdiplus.h>
#include <shlwapi.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include "images.h"

// ---------------------------------------------------------------- colours
// All set by ChooseGlass. Dark and low-glare inside, with a faint tint of the glass colour.
COLORREF kOutside;     // round the window's rounded corners
COLORREF kPanel;       // the inside of the window
COLORREF kListBack;    // the lists
COLORREF kText, kTextDim, kDisabled;
COLORREF kAccent;      // a light version of the glass colour: messages, focus edges, picked skills
COLORREF kInk;         // dark words on an accent-coloured label
COLORREF kButton, kButtonHot, kButtonDown;  // buttons: normal, under the mouse, pressed
COLORREF kEdge, kEdgeHot;
COLORREF kHover;       // the back of a skill under the mouse
COLORREF kMenuBack;    // the small menu
// The glass itself, from the top of the title bar down to the bottom edge; and the gear and
// minimize buttons at rest, under the mouse and pressed (the close button is always red).
COLORREF gGlassTop, gGlassMid, gGlassSide, gGlassBottom;  // the glass: title bar (top, bottom of it), sides, bottom edge
COLORREF gCapTop, gCapBottom, gCapHotTop, gCapHotBottom, gCapDownTop, gCapDownBottom;
bool gGlassLight = false;  // very light glass (Frost): the title is written dark, as on Vista

// The ready-made glass colours (Settings shows them as swatches).
struct GlassSwatch {
    const char* name;
    COLORREF color;
};
const GlassSwatch kSwatches[] = {
    {"Smoke", RGB(0x71, 0x86, 0xA8)},    {"Sky", RGB(0x40, 0x8C, 0xE6)},     {"Midnight", RGB(0x34, 0x48, 0xAA)},
    {"Teal", RGB(0x24, 0xA0, 0xAA)},     {"Emerald", RGB(0x2E, 0xA8, 0x62)}, {"Amethyst", RGB(0x96, 0x50, 0xD7)},
    {"Rose", RGB(0xD7, 0x55, 0xA0)},     {"Crimson", RGB(0xC8, 0x34, 0x3C)}, {"Amber", RGB(0xE1, 0x82, 0x2D)},
    {"Gold", RGB(0xCD, 0xA5, 0x46)},     {"Graphite", RGB(0x80, 0x80, 0x80)}, {"Frost", RGB(0xDC, 0xE8, 0xF5)}};
const int kSwatchCount = sizeof kSwatches / sizeof kSwatches[0];
const COLORREF kDefaultGlass = RGB(0x96, 0x50, 0xD7);  // Amethyst: the colour of the icon
const int kDefaultIntensity = 60;

struct Hsl {
    float h, s, l;
};
Hsl ToHsl(COLORREF c) {
    float r = GetRValue(c) / 255.0f, g = GetGValue(c) / 255.0f, b = GetBValue(c) / 255.0f;
    float high = std::max({r, g, b}), low = std::min({r, g, b}), h = 0, s = 0, l = (high + low) / 2;
    if (high != low) {
        float d = high - low;
        s = l > 0.5f ? d / (2 - high - low) : d / (high + low);
        h = high == r ? (g - b) / d + (g < b ? 6 : 0) : high == g ? (b - r) / d + 2 : (r - g) / d + 4;
        h /= 6;
    }
    return {h, s, l};
}
COLORREF FromHsl(float h, float s, float l) {
    s = std::clamp(s, 0.0f, 1.0f), l = std::clamp(l, 0.0f, 1.0f);
    auto part = [](float p, float q, float t) {
        if (t < 0) t += 1;
        if (t > 1) t -= 1;
        if (t < 1 / 6.0f) return p + (q - p) * 6 * t;
        if (t < 0.5f) return q;
        if (t < 2 / 3.0f) return p + (q - p) * (2 / 3.0f - t) * 6;
        return p;
    };
    float q = l < 0.5f ? l * (1 + s) : l + s - l * s, p = 2 * l - q;
    return RGB((int)(part(p, q, h + 1 / 3.0f) * 255 + 0.5f), (int)(part(p, q, h) * 255 + 0.5f), (int)(part(p, q, h - 1 / 3.0f) * 255 + 0.5f));
}

COLORREF Shade(COLORREF c, int by) {
    return RGB(std::clamp(GetRValue(c) + by, 0, 255), std::clamp(GetGValue(c) + by, 0, 255), std::clamp(GetBValue(c) + by, 0, 255));
}

// Colours the whole window from one glass colour: the glass takes the colour (more of it the
// higher `intensity`, 0 to 100), the inside gets a very dark, faintly tinted grey, and the
// accent a light version of the colour. The glass edges round the inside are always a little
// darker than the inside.
void ChooseGlass(COLORREF tint, int intensity) {
    Hsl c = ToHsl(tint);
    float k = std::clamp(intensity, 0, 100) / 100.0f;
    float glassSat = std::min(1.0f, c.s * (0.08f + 0.92f * k));
    float top = std::clamp(0.17f + 0.30f * k + (c.l - 0.5f) * 0.7f, 0.12f, 0.78f);
    float tinge = std::min(c.s, 1.0f);
    const float panelLight = 0.135f;
#ifdef VARIANT_B  // (comparison only: the whole frame, title bar too, darker than the inside)
    top = panelLight * 0.9f;
#endif
    gGlassLight = top > 0.5f;
    gGlassTop = FromHsl(c.h, glassSat, top);
    gGlassMid = FromHsl(c.h, glassSat, top * (gGlassLight ? 0.82f : 0.62f));
#ifdef VARIANT_B
    gGlassMid = FromHsl(c.h, glassSat, panelLight * 0.84f);
#endif
    // The glass around the sides and bottom is always a shade darker than the inside of the
    // window, whatever the colour, intensity or opacity (opacity changes both alike).
    gGlassSide = FromHsl(c.h, glassSat * 0.9f, panelLight * 0.78f);
    gGlassBottom = FromHsl(c.h, glassSat * 0.9f, panelLight * 0.62f);
    kOutside = FromHsl(c.h, tinge * 0.10f, 0.06f);
    kPanel = FromHsl(c.h, tinge * 0.14f, panelLight);
    kListBack = FromHsl(c.h, tinge * 0.12f, 0.09f);
    kButton = FromHsl(c.h, tinge * 0.16f, 0.235f);
    kButtonHot = FromHsl(c.h, tinge * 0.18f, 0.29f);
    kButtonDown = FromHsl(c.h, tinge * 0.14f, 0.17f);
    kEdge = FromHsl(c.h, tinge * 0.18f, 0.38f);
    kText = FromHsl(c.h, tinge * 0.12f, 0.91f);
    kTextDim = FromHsl(c.h, tinge * 0.12f, 0.64f);
    kDisabled = FromHsl(c.h, tinge * 0.10f, 0.40f);
    kHover = FromHsl(c.h, tinge * 0.14f, 0.155f);
    kMenuBack = FromHsl(c.h, tinge * 0.14f, 0.12f);
    kInk = FromHsl(c.h, tinge * 0.20f, 0.08f);
    kAccent = c.s < 0.08f ? RGB(204, 208, 214) : FromHsl(c.h, std::max(c.s, 0.55f), 0.72f);
    kEdgeHot = kAccent;
    Hsl a = ToHsl(kAccent);
    gCapTop = FromHsl(c.h, glassSat, std::min(top + 0.10f, 0.85f));
    gCapBottom = FromHsl(c.h, glassSat, top * 0.55f);
    gCapHotTop = FromHsl(a.h, a.s, 0.68f), gCapHotBottom = FromHsl(a.h, a.s, 0.34f);
    gCapDownTop = FromHsl(a.h, a.s * 0.8f, 0.30f), gCapDownBottom = FromHsl(a.h, a.s * 0.8f, 0.20f);
}

// ---------------------------------------------------------------- buttons and tabs

void DrawRounded(HDC dc, RECT r, COLORREF fill, COLORREF edge, int roundness) {
    HBRUSH brush = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, 1, edge);
    HGDIOBJ oldBrush = SelectObject(dc, brush), oldPen = SelectObject(dc, pen);
    RoundRect(dc, r.left, r.top, r.right, r.bottom, roundness, roundness);
    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
    DeleteObject(brush);
    DeleteObject(pen);
}

// Fills a rounded box with a colour fading from top to bottom.
void FillRoundGradient(HDC dc, RECT r, int roundness, COLORREF top, COLORREF bottom) {
    HRGN clip = CreateRoundRectRgn(r.left, r.top, r.right + 1, r.bottom + 1, roundness, roundness);
    int saved = SaveDC(dc);
    ExtSelectClipRgn(dc, clip, RGN_AND);
    TRIVERTEX v[2] = {{r.left, r.top, (COLOR16)(GetRValue(top) << 8), (COLOR16)(GetGValue(top) << 8), (COLOR16)(GetBValue(top) << 8), 0},
                      {r.right, r.bottom, (COLOR16)(GetRValue(bottom) << 8), (COLOR16)(GetGValue(bottom) << 8),
                       (COLOR16)(GetBValue(bottom) << 8), 0}};
    GRADIENT_RECT part = {0, 1};
    GradientFill(dc, v, 2, &part, 1, GRADIENT_FILL_RECT_V);
    RestoreDC(dc, saved);
    DeleteObject(clip);
}

void DrawRoundEdge(HDC dc, RECT r, COLORREF edge, int roundness) {
    HPEN pen = CreatePen(PS_SOLID, 1, edge);
    HGDIOBJ oldPen = SelectObject(dc, pen), oldBrush = SelectObject(dc, GetStockObject(NULL_BRUSH));
    RoundRect(dc, r.left, r.top, r.right, r.bottom, roundness, roundness);
    SelectObject(dc, oldPen);
    SelectObject(dc, oldBrush);
    DeleteObject(pen);
}

// Draws text that may have special characters (like "½" or an arrow) in it. PixelSpike keeps
// text as UTF-8, so it's converted to the form Windows' drawing functions want first.
void DrawWide(HDC dc, const std::string& utf8, RECT area, UINT how) {
    int size = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, nullptr, 0);
    std::wstring wide(size > 0 ? size : 1, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, &wide[0], size);
    DrawTextW(dc, wide.c_str(), -1, &area, how);
}

// A glossy Aero button: a lighter top half, and an edge in the accent colour under the mouse.
void DrawButtonLook(HDC dc, RECT r, const std::string& text, bool hot, bool down, bool focus, HFONT font) {
    HBRUSH panel = CreateSolidBrush(kPanel);
    FillRect(dc, &r, panel);
    DeleteObject(panel);
    COLORREF base = down ? kButtonDown : hot ? kButtonHot : kButton;
    FillRoundGradient(dc, r, 10, Shade(base, 10), Shade(base, -8));
    RECT gloss = {r.left + 1, r.top + 1, r.right - 1, (r.top + r.bottom) / 2 + 1};
    FillRoundGradient(dc, gloss, 8, Shade(base, 34), Shade(base, 14));
    DrawRoundEdge(dc, r, hot || focus ? kEdgeHot : Shade(kOutside, -4), 10);
    SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, kText);
    if (down) OffsetRect(&r, 0, 1);
    DrawWide(dc, text, r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

// A tab: like a button with a flat bottom. The chosen tab is lighter and has an accent edge.
void DrawTabLook(HDC dc, RECT r, const std::string& text, bool chosen, bool hot, bool focus, HFONT font) {
    HBRUSH panel = CreateSolidBrush(kPanel);
    FillRect(dc, &r, panel);
    DeleteObject(panel);
    RECT shape = r;
    shape.bottom += 12;  // the rounded bottom is drawn below the tab, where it can't be seen
    if (!chosen) shape.top += 3;
    COLORREF base = chosen ? kButton : hot ? kButtonHot : kButtonDown;
    FillRoundGradient(dc, shape, 12, Shade(base, 22), Shade(base, -4));
    DrawRoundEdge(dc, shape, chosen || hot || focus ? kEdgeHot : kEdge, 12);
    SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, chosen ? kText : kTextDim);
    if (!chosen) r.top += 3;
    DrawWide(dc, text, r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

// A tick box: a dark square (with an accent tick when ticked), then its words.
void DrawTickBoxLook(HDC dc, RECT r, const std::string& text, bool ticked, bool hot, bool focus, HFONT font) {
    HBRUSH panel = CreateSolidBrush(kPanel);
    FillRect(dc, &r, panel);
    DeleteObject(panel);
    int size = 20;
    RECT box = {r.left, (r.top + r.bottom - size) / 2, r.left + size, (r.top + r.bottom + size) / 2};
    DrawRounded(dc, box, kListBack, hot || focus ? kEdgeHot : kEdge, 6);
    if (ticked) {
        HPEN pen = CreatePen(PS_SOLID, 3, kAccent);
        HGDIOBJ old = SelectObject(dc, pen);
        MoveToEx(dc, box.left + 5, box.top + 10, nullptr);
        LineTo(dc, box.left + 9, box.top + 14);
        LineTo(dc, box.left + 15, box.top + 6);
        SelectObject(dc, old);
        DeleteObject(pen);
    }
    RECT words = r;
    words.left = box.right + 10;
    SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, kText);
    DrawWide(dc, text, words, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
}

// Draws a picture (like a skill icon) at `area`, resized to fit.
void DrawImage(HDC dc, const Image& picture, RECT area) {
    if (picture.empty()) return;
    BITMAPINFO info = {};
    info.bmiHeader.biSize = sizeof(info.bmiHeader);
    info.bmiHeader.biWidth = picture.width;
    info.bmiHeader.biHeight = -picture.height;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    SetStretchBltMode(dc, HALFTONE);
    SetBrushOrgEx(dc, 0, 0, nullptr);
    StretchDIBits(dc, area.left, area.top, area.right - area.left, area.bottom - area.top, 0, 0, picture.width,
                  picture.height, picture.pixels.data(), &info, DIB_RGB_COLORS, SRCCOPY);
}

// ---------------------------------------------------------------- the frame
// Drawn with GDI+ (smooth edges): smoked glass with a reflection and Aero's faint diagonal
// streaks; glossy caption buttons hanging from the top edge (the close button red, the gear and
// minimize buttons glowing in the accent colour under the mouse); the icon in the top left.

namespace G = Gdiplus;

enum CaptionButton { CapGear = 0, CapMin, CapClose };

// A window's look: the frame drawn once at its size, and each caption button in three looks
// (normal, under the mouse, pressed).
struct WindowLook {
    HBITMAP background = nullptr;
    HBITMAP buttonLooks[3][3] = {};  // [CaptionButton][look]
    RECT buttonArea[3] = {};         // where each button's picture goes
    RECT buttonHit[3] = {};          // where clicking it counts (a bit bigger, to be easy to hit)
    RECT iconArea = {}, titleArea = {};
    COLORREF titleColor = 0, titleGlowColor = 0;
    HRGN shape = nullptr;            // the window's outline: rounded corners
};

G::Color Col(COLORREF c, int alpha = 255) {
    return G::Color((BYTE)alpha, GetRValue(c), GetGValue(c), GetBValue(c));
}

// A rounded box as a path, with its own roundness for each corner (top left, top right, bottom
// right, bottom left).
void AddRoundedBox(G::GraphicsPath& path, G::RectF r, float tl, float tr, float br, float bl) {
    path.StartFigure();
    if (tl > 0.4f) path.AddArc(r.X, r.Y, tl * 2, tl * 2, 180, 90);
    else path.AddLine(r.X, r.Y, r.X, r.Y);
    if (tr > 0.4f) path.AddArc(r.X + r.Width - tr * 2, r.Y, tr * 2, tr * 2, 270, 90);
    else path.AddLine(r.X + r.Width, r.Y, r.X + r.Width, r.Y);
    if (br > 0.4f) path.AddArc(r.X + r.Width - br * 2, r.Y + r.Height - br * 2, br * 2, br * 2, 0, 90);
    else path.AddLine(r.X + r.Width, r.Y + r.Height, r.X + r.Width, r.Y + r.Height);
    if (bl > 0.4f) path.AddArc(r.X, r.Y + r.Height - bl * 2, bl * 2, bl * 2, 90, 90);
    else path.AddLine(r.X, r.Y + r.Height, r.X, r.Y + r.Height);
    path.CloseFigure();
}

// Fills a path with colours fading from top to bottom: `colors` at the `stops` (0 = top of
// `area`, 1 = bottom).
void FillFade(G::Graphics& g, G::GraphicsPath& path, G::RectF area, std::vector<G::Color> colors, std::vector<float> stops) {
    G::LinearGradientBrush brush(G::PointF(0, area.Y - 1), G::PointF(0, area.Y + area.Height + 1), colors.front(), colors.back());
    brush.SetInterpolationColors(colors.data(), stops.data(), (INT)colors.size());
    g.FillPath(&brush, &path);
}

// The app icon (Shatter Enchantment, built into the .exe as icon.jpg), as a small glossy tile.
void DrawAppIcon(G::Graphics& g, RECT area) {
    HRSRC found = FindResourceA(nullptr, MAKEINTRESOURCEA(104), MAKEINTRESOURCEA(10));  // 10 = RCDATA
    if (!found) return;
    const BYTE* bytes = (const BYTE*)LockResource(LoadResource(nullptr, found));
    IStream* stream = SHCreateMemStream(bytes, SizeofResource(nullptr, found));
    if (!stream) return;
    G::Bitmap* art = G::Bitmap::FromStream(stream);
    float x = (float)area.left, y = (float)area.top, s = (float)(area.right - area.left);
    if (art && art->GetLastStatus() == G::Ok) {
        G::GraphicsPath tile;
        AddRoundedBox(tile, G::RectF(x, y, s, s), s * 0.18f, s * 0.18f, s * 0.18f, s * 0.18f);
        g.SetClip(&tile);
        g.SetInterpolationMode(G::InterpolationModeHighQualityBicubic);
        g.DrawImage(art, G::RectF(x, y, s, s));
        G::RectF upper(x, y, s, s * 0.5f);
        G::LinearGradientBrush gloss(upper, G::Color(70, 255, 255, 255), G::Color(8, 255, 255, 255), G::LinearGradientModeVertical);
        g.FillRectangle(&gloss, upper);
        g.ResetClip();
        G::Pen edge(G::Color(200, 6, 8, 12), 1);
        g.DrawPath(&edge, &tile);
    }
    delete art;
    stream->Release();
}

// The frame and title bar (everything but the caption buttons), and where things go.
void PaintFrame(G::Graphics& g, WindowLook& look, int width, int height) {
    float W = (float)width, H = (float)height;
    G::RectF all(0.5f, 0.5f, W - 1, H - 1);
    G::GraphicsPath shape;
    AddRoundedBox(shape, all, 8, 8, 4, 4);
    FillFade(g, shape, all, {Col(gGlassTop), Col(gGlassMid), Col(gGlassSide), Col(gGlassBottom)}, {0, 30 / H, 40 / H, 1});
    g.SetClip(&shape);
    g.IntersectClip(G::RectF(0, 0, W, 40));  // (only in the title bar: the sides stay darker than the inside)
    for (int i = -2; i < width / 70 + 4; i++) {  // the faint diagonal streaks of Aero glass
        float x = i * 70.0f + (i % 2) * 18;
        G::PointF band[] = {{x, 0}, {x + 26, 0}, {x + 26 - H * 0.55f, H}, {x - H * 0.55f, H}};
        G::SolidBrush streak(G::Color(i % 3 == 0 ? 14 : 8, 255, 255, 255));
        g.FillPolygon(&streak, band, 4);
    }
    G::RectF shine(0, 0, W, 20);  // the reflection along the top
#ifdef VARIANT_B
    G::LinearGradientBrush reflection(shine, G::Color(22, 255, 255, 255), G::Color(2, 255, 255, 255), G::LinearGradientModeVertical);
#else
    G::LinearGradientBrush reflection(shine, G::Color(52, 255, 255, 255), G::Color(4, 255, 255, 255), G::LinearGradientModeVertical);
#endif
    g.FillRectangle(&reflection, shine);
    g.ResetClip();
    G::RectF well(7, 40, W - 14, H - 47);  // the inside: a dark pane set into the glass
    G::Pen glint(G::Color(22, 255, 255, 255), 1);
    g.DrawRectangle(&glint, well.X - 1, well.Y - 1, well.Width + 1, well.Height + 1);
    G::SolidBrush panel(Col(kPanel));
    g.FillRectangle(&panel, well);
    G::Pen line(Col(Shade(kOutside, -6)), 1);
    g.DrawRectangle(&line, well.X, well.Y, well.Width - 1, well.Height - 1);
    G::Pen outline(G::Color(255, 6, 8, 11), 1);
    g.DrawPath(&outline, &shape);
    G::GraphicsPath inner;
    AddRoundedBox(inner, G::RectF(1.5f, 1.5f, W - 3, H - 3), 7, 7, 3, 3);
    G::LinearGradientBrush gleam(G::PointF(0, -1), G::PointF(0, H + 1), G::Color(46, 255, 255, 255), G::Color(10, 255, 255, 255));
    G::Color gleams[] = {G::Color(46, 255, 255, 255), G::Color(46, 255, 255, 255), G::Color(12, 255, 255, 255), G::Color(10, 255, 255, 255)};
    float gleamStops[] = {0, 36 / H, 60 / H, 1};
    gleam.SetInterpolationColors(gleams, gleamStops, 4);
    G::Pen highlight(&gleam, 1);  // the glass's bright inner edge: strong along the title bar, faint down the sides
    g.DrawPath(&highlight, &inner);

    // The caption buttons hang from the top edge in a group: gear, minimize, close (wider).
    look.buttonArea[CapClose] = {width - 8 - 44, 1, width - 8, 21};
    look.buttonArea[CapMin] = {width - 8 - 44 - 28, 1, width - 8 - 44, 21};
    look.buttonArea[CapGear] = {width - 8 - 44 - 56, 1, width - 8 - 44 - 28, 21};
    for (int i = 0; i < 3; i++) {
        look.buttonHit[i] = look.buttonArea[i];
        look.buttonHit[i].top = 0;
        look.buttonHit[i].bottom += 4;
    }
    look.iconArea = {11, 9, 33, 31};
    look.titleArea = {42, 4, width - 150, 36};
    look.titleColor = gGlassLight ? RGB(16, 20, 26) : RGB(242, 246, 250);  // (light glass: dark words with a light glow, like Vista)
    look.titleGlowColor = gGlassLight ? RGB(236, 242, 250) : RGB(8, 12, 18);
}

// One caption button in one of its looks: 0 = normal, 1 = under the mouse, 2 = pressed.
void PaintCaptionButton(G::Graphics& g, RECT a, int which, int state) {
    float x = (float)a.left, y = (float)a.top, w = (float)(a.right - a.left), h = (float)(a.bottom - a.top);
    float cx = x + w / 2, cy = y + h / 2;
    bool close = which == CapClose;
    G::GraphicsPath shape;
    AddRoundedBox(shape, G::RectF(x + 0.5f, y, w - 1, h - 0.5f), 0, 0, close ? 4.0f : 0, which == CapGear ? 4.0f : 0);
    COLORREF top = close ? (state == 1 ? RGB(240, 132, 104) : state == 2 ? RGB(150, 52, 38) : RGB(206, 104, 86))
                         : (state == 1 ? gCapHotTop : state == 2 ? gCapDownTop : gCapTop);
    COLORREF bottom = close ? (state == 1 ? RGB(196, 50, 30) : state == 2 ? RGB(110, 24, 16) : RGB(150, 38, 26))
                            : (state == 1 ? gCapHotBottom : state == 2 ? gCapDownBottom : gCapBottom);
    FillFade(g, shape, G::RectF(x, y, w, h), {Col(top), Col(bottom)}, {0, 1});
    g.SetClip(&shape);
    G::RectF upper(x, y, w, h / 2);
    G::LinearGradientBrush gloss(upper, G::Color(state == 1 ? 96 : 70, 255, 255, 255), G::Color(16, 255, 255, 255), G::LinearGradientModeVertical);
    g.FillRectangle(&gloss, upper);
    if (state == 1) {  // a soft glow from below, under the mouse
        G::GraphicsPath spot;
        spot.AddEllipse(x - w * 0.1f, y + h * 0.35f, w * 1.2f, h * 1.1f);
        G::PathGradientBrush glow(&spot);
        glow.SetCenterColor(close ? G::Color(150, 255, 190, 140) : Col(Shade(kAccent, 30), 150));
        G::Color none(0, 255, 255, 255);
        INT count = 1;
        glow.SetSurroundColors(&none, &count);
        g.FillPath(&glow, &spot);
    }
    g.ResetClip();
    G::Pen outline(G::Color(255, 8, 10, 14), 1);
    g.DrawPath(&outline, &shape);
    // The sign on it, white with a dark shadow: a cross, a line, or a gear.
    for (int pass = 0; pass < 2; pass++) {
        float dy = pass == 0 ? 1.0f : 0.0f;
        G::Color color = pass == 0 ? G::Color(150, 0, 0, 0) : G::Color(255, 255, 255, 255);
        if (which == CapGear) {
            G::GraphicsPath gear;
            gear.SetFillMode(G::FillModeAlternate);
            std::vector<G::PointF> points;
            for (int tooth = 0; tooth < 8; tooth++) {
                float angle = tooth * 3.14159265f / 4;
                float at[4][2] = {{angle - 0.30f, 3.9f}, {angle - 0.18f, 5.6f}, {angle + 0.18f, 5.6f}, {angle + 0.30f, 3.9f}};
                for (auto& p : at) points.push_back(G::PointF(cx + std::cos(p[0]) * p[1], cy + dy + std::sin(p[0]) * p[1]));
            }
            gear.AddPolygon(points.data(), (INT)points.size());
            gear.AddEllipse(cx - 1.8f, cy + dy - 1.8f, 3.6f, 3.6f);
            G::SolidBrush brush(color);
            g.FillPath(&brush, &gear);
            continue;
        }
        G::Pen mark(color, 2.4f);
        mark.SetStartCap(G::LineCapRound), mark.SetEndCap(G::LineCapRound);
        if (close) {
            g.DrawLine(&mark, cx - 4.5f, cy - 4.5f + dy, cx + 4.5f, cy + 4.5f + dy);
            g.DrawLine(&mark, cx - 4.5f, cy + 4.5f + dy, cx + 4.5f, cy - 4.5f + dy);
        } else {
            g.DrawLine(&mark, cx - 5, cy + 3 + dy, cx + 5, cy + 3 + dy);
        }
    }
}

HBITMAP ToHBitmap(G::Bitmap& picture) {
    HBITMAP out = nullptr;
    picture.GetHBITMAP(G::Color(255, 0, 0, 0), &out);
    return out;
}

// The window's outline: rounded corners (top and bottom roundness can differ).
HRGN RoundedShape(int width, int height, int top, int bottom) {
    HRGN upper = CreateRoundRectRgn(0, 0, width + 1, height + 1, top * 2, top * 2);
    HRGN lower = CreateRoundRectRgn(0, 0, width + 1, height + 1, bottom * 2, bottom * 2);
    HRGN half = CreateRectRgn(0, 0, width, height / 2);
    CombineRgn(upper, upper, half, RGN_AND);
    SetRectRgn(half, 0, height / 2, width, height);
    CombineRgn(lower, lower, half, RGN_AND);
    CombineRgn(upper, upper, lower, RGN_OR);
    DeleteObject(lower);
    DeleteObject(half);
    return upper;
}

// Builds the look for a window of this size, in the current glass colour. It's called again
// whenever the window is resized or the colour changes. (The window's old shape isn't deleted
// here: Windows owns a shape once the window has been cut to it.)
void BuildWindowLook(WindowLook& look, int width, int height) {
    if (look.background) DeleteObject(look.background);
    for (auto& button : look.buttonLooks)
        for (HBITMAP& picture : button)
            if (picture) DeleteObject(picture), picture = nullptr;
    G::GdiplusStartupInput startup;
    ULONG_PTR token = 0;
    G::GdiplusStartup(&token, &startup, nullptr);
    {
        G::Bitmap canvas(width, height, PixelFormat32bppARGB);
        G::Graphics g(&canvas);
        g.SetSmoothingMode(G::SmoothingModeAntiAlias);
        g.SetPixelOffsetMode(G::PixelOffsetModeHalf);
        g.Clear(Col(kOutside));
        PaintFrame(g, look, width, height);
        DrawAppIcon(g, look.iconArea);
        look.background = ToHBitmap(canvas);
        for (int which = 0; which < 3; which++)
            for (int state = 0; state < 3; state++) {  // each button drawn over the frame behind it
                RECT a = look.buttonArea[which];
                int w = a.right - a.left, h = a.bottom - a.top;
                G::Bitmap piece(w, h, PixelFormat32bppARGB);
                G::Graphics pg(&piece);
                pg.SetInterpolationMode(G::InterpolationModeNearestNeighbor);
                pg.DrawImage(&canvas, G::Rect(0, 0, w, h), a.left, a.top, w, h, G::UnitPixel);
                pg.SetSmoothingMode(G::SmoothingModeAntiAlias);
                pg.SetPixelOffsetMode(G::PixelOffsetModeHalf);
                pg.TranslateTransform((G::REAL)-a.left, (G::REAL)-a.top);
                PaintCaptionButton(pg, a, which, state);
                look.buttonLooks[which][state] = ToHBitmap(piece);
            }
    }
    G::GdiplusShutdown(token);
    look.shape = RoundedShape(width, height, 8, 4);
}

// Draws the window's look (frame, title bar and caption buttons) onto a canvas. `states` are the
// buttons' looks: 0 = normal, 1 = under the mouse, 2 = pressed.
void PaintWindowLook(HDC canvas, const WindowLook& look, int width, int height, const int states[3]) {
    HDC source = CreateCompatibleDC(canvas);
    HGDIOBJ old = SelectObject(source, look.background);
    BitBlt(canvas, 0, 0, width, height, source, 0, 0, SRCCOPY);
    for (int which = 0; which < 3; which++) {
        RECT a = look.buttonArea[which];
        SelectObject(source, look.buttonLooks[which][std::clamp(states[which], 0, 2)]);
        BitBlt(canvas, a.left, a.top, a.right - a.left, a.bottom - a.top, source, 0, 0, SRCCOPY);
    }
    SelectObject(source, old);
    DeleteDC(source);
}
