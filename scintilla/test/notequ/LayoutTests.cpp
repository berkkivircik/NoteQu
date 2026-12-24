// Copyright (C) 2026 Berk Kivircik.
// SPDX-License-Identifier: GPL-3.0-only
#define NOMINMAX
#include <windows.h>
#include <iostream>
#include <vector>
#include "LayoutCases.h"

int main() {
    const auto instance = GetModuleHandleW(nullptr);
    if (!Scintilla_RegisterClasses(instance)) return 2;
    HWND parent = CreateWindowExW(0, L"STATIC", L"", WS_OVERLAPPEDWINDOW, 0, 0, 900, 500,
                                  nullptr, nullptr, instance, nullptr);
    const auto editor = [&](int width) {
        return CreateWindowExW(0, L"Scintilla", L"", WS_CHILD | WS_VISIBLE, 0, 0, width, 450,
                               parent, nullptr, instance, nullptr);
    };
    HWND first = editor(800), second = editor(500);
    if (!first || !second) return 2;
    int failures = 0;
    auto check = [&](bool ok, const char *name) {
        if (!ok) ++failures;
        std::cout << (ok ? "PASS " : "FAIL ") << name << std::endl;
    };
    auto send = [first](UINT m, WPARAM w = 0, LPARAM l = 0) { return SendMessageW(first, m, w, l); };
    NoteQu::Tests::LayoutCases(send, check);

    send(SCI_SETTEXT, 0, reinterpret_cast<LPARAM>("abc def ghi"));
    NoteQu::Restore restore;
    // Capture the real GDI output. Compare identical text painted at the same
    // position so a dropped decoration or two identical variants fail.
    auto bitmap = [&] {
        HDC screen = GetDC(first), memory = CreateCompatibleDC(screen);
        auto image = CreateCompatibleBitmap(screen, 800, 450);
        auto old = SelectObject(memory, image);
        SendMessageW(first, WM_PRINTCLIENT, reinterpret_cast<WPARAM>(memory), PRF_CLIENT);
        std::vector<COLORREF> pixels;
        for (int y = 0; y < 45; ++y)
            for (int x = 0; x < 200; ++x) pixels.push_back(GetPixel(memory, x, y));
        SelectObject(memory, old);
        DeleteObject(image);
        DeleteDC(memory);
        ReleaseDC(first, screen);
        return pixels;
    };
    restore = {};
    restore.state.runs.push_back({0, 11, 1});
    auto &fmt = restore.state.formats.emplace_back();
    fmt.mask = NoteQu::Underline | NoteQu::Strike;
    std::vector<std::vector<COLORREF>> pictures;
    for (int i = 0; i < 7; ++i) {
        fmt.underline = i < 5;
        fmt.underlineStyle = fmt.underline ? i : 0;
        fmt.strike = i >= 5;
        fmt.doubleStrike = i == 6;
        send(NoteQu::SetState, 0, reinterpret_cast<LPARAM>(&restore));
        const auto now = bitmap();
        if (std::find(pictures.begin(), pictures.end(), now) == pictures.end()) pictures.push_back(now);
    }
    check(pictures.size() == 7, "decorations");
    fmt = {};
    fmt.mask = NoteQu::Back | NoteQu::Highlight;
    fmt.back = RGB(210, 185, 123);
    fmt.highlight = RGB(40, 210, 220);
    send(NoteQu::SetState, 0, reinterpret_cast<LPARAM>(&restore));
    const auto coloured = bitmap();
    HIGHCONTRASTW contrast{sizeof(HIGHCONTRASTW)};
    SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(contrast), &contrast, 0);
    const bool highContrast = contrast.dwFlags & HCF_HIGHCONTRASTON;
    auto contains = [&](COLORREF color) {
        return std::find(coloured.begin(), coloured.end(), color) != coloured.end();
    };
    check(contains(fmt.back) == !highContrast && contains(fmt.highlight) == !highContrast,
          "background_and_highlight");
    DestroyWindow(parent);
    Scintilla_ReleaseResources();
    return failures ? 1 : 0;
}
