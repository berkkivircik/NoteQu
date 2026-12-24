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
    restore.state.blocks[0].align = 1;
    send(NoteQu::SetState, 0, reinterpret_cast<LPARAM>(&restore));
    SendMessageW(second, SCI_SETDOCPOINTER, 0, send(SCI_GETDOCPOINTER));
    SendMessageW(second, SCI_STYLESETSIZE, STYLE_DEFAULT, 16);
    SendMessageW(second, SCI_STYLECLEARALL, 0, 0);
    auto left = send(SCI_POINTXFROMPOSITION, 0, 0);
    auto other = SendMessageW(second, SCI_POINTXFROMPOSITION, 0, 0);
    check(std::abs(left - other - 150) <= 1, "same_doc_two_widths");
    SendMessageW(second, SCI_SETZOOM, 3, 0);
    check(SendMessageW(second, SCI_POINTXFROMPOSITION, 0, 0) < other &&
          send(SCI_POINTXFROMPOSITION, 0, 0) == left, "independent_zoom");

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
    const std::string para = "alpha beta gamma delta epsilon zeta eta theta iota kappa lambda mu nu xi omicron pi rho sigma tau upsilon phi chi psi omega\nnext";
    send(SCI_SETTEXT, 0, reinterpret_cast<LPARAM>(para.c_str()));
    send(SCI_SETWRAPMODE, SC_WRAP_WORD);
    auto getX = [&](int offset) { return send(SCI_POINTXFROMPOSITION, 0, offset); };
    auto getY = [&](int offset) { return send(SCI_POINTYFROMPOSITION, 0, offset); };
    restore = {};
    send(NoteQu::SetState, 0, reinterpret_cast<LPARAM>(&restore));
    bitmap();
    const auto x0 = getX(0);
    const auto plainWraps = send(SCI_WRAPCOUNT, 0);
    auto &paragraph = restore.state.blocks[0];
    paragraph.left = 6000;
    paragraph.right = 18000;
    paragraph.first = -1500;
    paragraph.lineSpacing = 150;
    paragraph.before = 750;
    paragraph.after = 1200;
    paragraph.align = 3;
    send(NoteQu::SetState, 0, reinterpret_cast<LPARAM>(&restore));
    bitmap();
    const int end = static_cast<int>(para.find('\n'));
    const auto wraps = send(SCI_WRAPCOUNT, 0);
    const auto rowHeight = send(SCI_TEXTHEIGHT, 0);
    check(wraps > plainWraps && getX(0) > x0, "indents_reduce_wrap_width");
    bool mapped = true;
    int rows = 1, lastRow = 0;
    for (int p = 0; p < end; ++p) {
        const auto px = getX(p), py = getY(p);
        if (p && py != getY(p - 1)) {
            ++rows;
            lastRow = p;
            mapped &= (px > getX(0)) && (py - getY(p - 1) == rowHeight);
        }
        mapped &= send(SCI_POSITIONFROMPOINT, px, py + 1) == p;
    }
    check(rows == wraps && mapped && getY(end + 1) > rowHeight * wraps, "wrapped_caret_and_spacing");
    const auto before = getX(6) - getX(5);
    const auto endWidth = getX(end) - getX(lastRow);
    paragraph.align = 0;
    send(NoteQu::SetState, 0, reinterpret_cast<LPARAM>(&restore));
    bitmap();
    check(before > getX(6) - getX(5) && getX(end) - getX(lastRow) == endWidth,
          "justify_skips_last_row");
    // A row narrower than one cluster still has to consume the full cluster.
    const std::string joined = "\xf0\x9f\x91\xa9\xe2\x80\x8d\xf0\x9f\x92\xbb" "e\xcc\x81";
    send(SCI_SETTEXT, 0, reinterpret_cast<LPARAM>(joined.c_str()));
    restore = {};
    restore.state.blocks[0].right = 100000;
    restore.state.formats.emplace_back().mask = NoteQu::Tracking;
    restore.state.formats[1].tracking = 100;
    restore.state.runs.push_back({0, static_cast<int>(joined.size()), 1});
    send(NoteQu::SetState, 0, reinterpret_cast<LPARAM>(&restore));
    bitmap();
    check(send(SCI_WRAPCOUNT, 0) == 2 && getY(0) == getY(4) && getY(0) == getY(7) &&
          getY(11) > getY(7) && getY(11) == getY(12), "narrow_cluster_wrap");

    send(SCI_SETWRAPMODE, SC_WRAP_NONE);
    send(SCI_SETTEXT, 0, reinterpret_cast<LPARAM>("2026. Report\n- example\n"));
    restore = {};
    restore.state.blocks[13].before = 1200;
    restore.state.blocks[13].after = 500;
    restore.state.blocks[23].align = 1;
    send(NoteQu::SetState, 0, reinterpret_cast<LPARAM>(&restore));
    bitmap();
    const auto bottom = getY(23);
    send(SCI_HIDELINES, 1, 1);
    check(getY(23) == send(SCI_TEXTHEIGHT, 0) && getX(23) > getX(0), "fold_and_empty_final_block");
    send(SCI_SHOWLINES, 1, 1);
    check(getY(23) == bottom && getX(13) == getX(0), "unfold_spacing_literal_prefixes");
    DestroyWindow(parent);
    Scintilla_ReleaseResources();
    return failures ? 1 : 0;
}
