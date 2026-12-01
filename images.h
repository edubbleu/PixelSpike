// images.h - grabbing a box of the screen, comparing pictures, and saving/loading .bmp files.
#pragma once
#include <windows.h>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

// A picture: width x height dots, row by row from the top-left.
// Each dot is one number, 0xRRGGBB (red, green, blue), like the hex colors in the settings.
struct Image {
    int width = 0;
    int height = 0;
    std::vector<uint32_t> pixels;
    bool empty() const { return pixels.empty(); }
};

// A reusable drawing surface that screen boxes get copied into.
struct ScreenGrabber {
    HDC memory = nullptr;
    HBITMAP bitmap = nullptr;
    uint32_t* bits = nullptr;  // points straight at the surface's dots
    int width = 0;
    int height = 0;
};

// Copies the box (corners included) from the screen into `out`.
void Grab(ScreenGrabber& g, HDC screen, const RECT& box, Image& out) {
    int width = box.right - box.left + 1;
    int height = box.bottom - box.top + 1;
    if (g.memory == nullptr || width != g.width || height != g.height) {
        if (g.memory) {  // the box changed size: throw the old surface away
            DeleteDC(g.memory);
            DeleteObject(g.bitmap);
        }
        BITMAPINFO info = {};
        info.bmiHeader.biSize = sizeof(info.bmiHeader);
        info.bmiHeader.biWidth = width;
        info.bmiHeader.biHeight = -height;  // negative means rows go top to bottom
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        g.bitmap = CreateDIBSection(screen, &info, DIB_RGB_COLORS, (void**)&g.bits, nullptr, 0);
        g.memory = CreateCompatibleDC(screen);
        SelectObject(g.memory, g.bitmap);
        g.width = width;
        g.height = height;
    }
    BitBlt(g.memory, 0, 0, width, height, screen, box.left, box.top, SRCCOPY);
    GdiFlush();  // make sure the copy has finished before we read the dots
    out.width = width;
    out.height = height;
    out.pixels.resize((size_t)width * height);
    for (size_t i = 0; i < out.pixels.size(); i++) out.pixels[i] = g.bits[i] & 0xFFFFFF;
}

// Copies a rectangle out of a picture (left/top included, right/bottom not).
Image Crop(const Image& image, RECT area) {
    Image piece;
    area.left = std::max(0L, area.left);
    area.top = std::max(0L, area.top);
    area.right = std::min((LONG)image.width, area.right);
    area.bottom = std::min((LONG)image.height, area.bottom);
    if (area.right <= area.left || area.bottom <= area.top) return piece;
    piece.width = area.right - area.left;
    piece.height = area.bottom - area.top;
    for (int y = area.top; y < area.bottom; y++)
        for (int x = area.left; x < area.right; x++) piece.pixels.push_back(image.pixels[(size_t)y * image.width + x]);
    return piece;
}

// Resizes part of a picture to width x height. Each new dot is the average of the old dots it
// covers (counting part-covered dots partly), which keeps detail when shrinking.
Image Resize(const Image& in, RECT from, int width, int height) {
    Image out;
    out.width = width;
    out.height = height;
    out.pixels.resize((size_t)width * height);
    float fromWidth = float(from.right - from.left), fromHeight = float(from.bottom - from.top);
    for (int dy = 0; dy < height; dy++) {
        float y0 = from.top + dy * fromHeight / height, y1 = from.top + (dy + 1) * fromHeight / height;
        for (int dx = 0; dx < width; dx++) {
            float x0 = from.left + dx * fromWidth / width, x1 = from.left + (dx + 1) * fromWidth / width;
            float sum[3] = {0, 0, 0}, weights = 0;
            for (int y = (int)y0; y < y1; y++) {
                float wy = std::min(y + 1.0f, y1) - std::max((float)y, y0);
                if (wy <= 0 || y < 0 || y >= in.height) continue;
                for (int x = (int)x0; x < x1; x++) {
                    float wx = std::min(x + 1.0f, x1) - std::max((float)x, x0);
                    if (wx <= 0 || x < 0 || x >= in.width) continue;
                    uint32_t dot = in.pixels[(size_t)y * in.width + x];
                    float w = wx * wy;
                    sum[0] += w * ((dot >> 16) & 0xFF);
                    sum[1] += w * ((dot >> 8) & 0xFF);
                    sum[2] += w * (dot & 0xFF);
                    weights += w;
                }
            }
            if (weights <= 0) continue;
            out.pixels[(size_t)dy * width + dx] = ((uint32_t)(sum[0] / weights + 0.5f) << 16) |
                                                  ((uint32_t)(sum[1] / weights + 0.5f) << 8) |
                                                  (uint32_t)(sum[2] / weights + 0.5f);
        }
    }
    return out;
}

// True if two dots' red, green and blue are each within `tolerance` of each other.
bool DotsClose(uint32_t a, uint32_t b, int tolerance) {
    int red = (int)((a >> 16) & 0xFF) - (int)((b >> 16) & 0xFF);
    int green = (int)((a >> 8) & 0xFF) - (int)((b >> 8) & 0xFF);
    int blue = (int)(a & 0xFF) - (int)(b & 0xFF);
    return abs(red) <= tolerance && abs(green) <= tolerance && abs(blue) <= tolerance;
}

// How alike two pictures are: the percentage of dots that match (0-100).
// Returns -1 if they're different sizes, or as soon as it's clear they can't reach
// `neededPercent` (this saves a lot of time when checking many abilities).
int Similarity(const Image& a, const Image& b, int tolerance, int neededPercent) {
    if (a.empty() || a.width != b.width || a.height != b.height) return -1;
    int total = (int)a.pixels.size();
    int allowedMisses = total - (total * neededPercent + 99) / 100;
    int misses = 0;
    for (int i = 0; i < total; i++) {
        if (!DotsClose(a.pixels[i], b.pixels[i], tolerance) && ++misses > allowedMisses) return -1;
    }
    return (total - misses) * 100 / total;
}

// Saves a picture as a 24-bit .bmp file, which any picture viewer can open.
bool SaveBmp(const std::string& path, const Image& image) {
    int rowBytes = (image.width * 3 + 3) & ~3;  // each row is padded to a multiple of 4 bytes
    BITMAPFILEHEADER file = {};
    BITMAPINFOHEADER info = {};
    info.biSize = sizeof info;
    info.biWidth = image.width;
    info.biHeight = image.height;  // positive: the file stores the bottom row first
    info.biPlanes = 1;
    info.biBitCount = 24;
    info.biCompression = BI_RGB;
    info.biSizeImage = rowBytes * image.height;
    file.bfType = 0x4D42;  // the letters "BM", which every .bmp file starts with
    file.bfOffBits = sizeof file + sizeof info;
    file.bfSize = file.bfOffBits + info.biSizeImage;

    FILE* out = fopen(path.c_str(), "wb");
    if (!out) return false;
    fwrite(&file, sizeof file, 1, out);
    fwrite(&info, sizeof info, 1, out);
    std::vector<uint8_t> row(rowBytes, 0);
    for (int y = image.height - 1; y >= 0; y--) {
        for (int x = 0; x < image.width; x++) {
            uint32_t dot = image.pixels[(size_t)y * image.width + x];
            row[x * 3 + 0] = dot & 0xFF;          // blue
            row[x * 3 + 1] = (dot >> 8) & 0xFF;   // green
            row[x * 3 + 2] = (dot >> 16) & 0xFF;  // red
        }
        fwrite(row.data(), 1, rowBytes, out);
    }
    return fclose(out) == 0;
}

// Loads a 24-bit .bmp file (the kind SaveBmp writes). Returns false if it can't.
bool LoadBmp(const std::string& path, Image& image) {
    image = Image();
    FILE* in = fopen(path.c_str(), "rb");
    if (!in) return false;
    BITMAPFILEHEADER file;
    BITMAPINFOHEADER info;
    bool ok = fread(&file, sizeof file, 1, in) == 1 && fread(&info, sizeof info, 1, in) == 1 &&
              file.bfType == 0x4D42 && info.biBitCount == 24 && info.biCompression == BI_RGB &&
              info.biWidth > 0 && info.biWidth <= 4096 && info.biHeight != 0 &&
              abs(info.biHeight) <= 4096;
    if (ok) {
        int width = info.biWidth;
        int height = abs(info.biHeight);
        bool bottomRowFirst = info.biHeight > 0;
        int rowBytes = (width * 3 + 3) & ~3;
        std::vector<uint8_t> row(rowBytes);
        image.width = width;
        image.height = height;
        image.pixels.assign((size_t)width * height, 0);
        fseek(in, file.bfOffBits, SEEK_SET);
        for (int r = 0; r < height && ok; r++) {
            ok = fread(row.data(), 1, rowBytes, in) == (size_t)rowBytes;
            int y = bottomRowFirst ? height - 1 - r : r;
            for (int x = 0; x < width; x++)
                image.pixels[(size_t)y * width + x] =
                    row[x * 3] | (row[x * 3 + 1] << 8) | (row[x * 3 + 2] << 16);
        }
    }
    fclose(in);
    if (!ok) image = Image();
    return ok;
}

// Makes a size x size copy of the picture, shrunk or stretched to fit, for the list in the window.
HBITMAP MakeThumbnail(const Image& image, int size) {
    HDC screen = GetDC(nullptr);
    HDC canvas = CreateCompatibleDC(screen);
    HBITMAP thumbnail = CreateCompatibleBitmap(screen, size, size);
    HGDIOBJ previous = SelectObject(canvas, thumbnail);
    RECT all = {0, 0, size, size};
    FillRect(canvas, &all, GetSysColorBrush(COLOR_WINDOW));
    if (!image.empty()) {
        int width = size;
        int height = size;
        if (image.width > image.height) height = size * image.height / image.width;
        else width = size * image.width / image.height;
        if (width < 1) width = 1;
        if (height < 1) height = 1;
        BITMAPINFO info = {};
        info.bmiHeader.biSize = sizeof(info.bmiHeader);
        info.bmiHeader.biWidth = image.width;
        info.bmiHeader.biHeight = -image.height;
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        SetStretchBltMode(canvas, HALFTONE);
        SetBrushOrgEx(canvas, 0, 0, nullptr);
        StretchDIBits(canvas, (size - width) / 2, (size - height) / 2, width, height, 0, 0,
                      image.width, image.height, image.pixels.data(), &info, DIB_RGB_COLORS, SRCCOPY);
    }
    SelectObject(canvas, previous);
    DeleteDC(canvas);
    ReleaseDC(nullptr, screen);
    return thumbnail;
}
