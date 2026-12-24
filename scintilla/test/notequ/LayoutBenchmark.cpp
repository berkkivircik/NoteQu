// Copyright (C) 2026 Berk Kivircik.
// SPDX-License-Identifier: GPL-3.0-only
// Link LayoutTests.cpp dependencies and the Windows document SHA-256 source. Define
// NOTEQU_BASELINE only when compiling with the 1.7.8 headers and library.
// Run one process per workload. The first sample is warm-up.
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#include <algorithm>
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>
#include "NoteQuFormat.h"
#ifndef NOTEQU_BASELINE
#include "NoteQuTransfer.h"
#include "NoteQuPaste.h"
#endif
#include "Scintilla.h"
#include "NoteQuDocument.h"

namespace {
using Clock = std::chrono::steady_clock;
template<class Fn>
double elapsed(Fn fn) {
    const auto start = Clock::now();
    fn();
    GdiFlush();
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}
void require(bool ok, const char *message) {
    if (!ok) throw std::runtime_error(message);
}
struct Fixture {
    std::string text;
    NoteQu::Restore restore;
    int lines;
    std::wstring file;
    Fixture(std::string_view workload, bool legacy) {
        const bool plain = workload == "plain";
        const bool nested = workload == "nested";
        require(plain || nested || workload == "paragraphs", "unknown workload");
        lines = plain ? 100000 : nested ? 1000 : 10000;
        if (!plain) {
            auto &format = restore.state.formats.emplace_back();
            format.mask = NoteQu::Bold;
            format.bold = true;
        }
        for (int line = 0; line < lines; ++line) {
            if (line) text += "\r\n";
            const auto start = static_cast<NoteQu::Position>(text.size());
            if (!plain) {
                restore.state.runs.push_back({start, start + 5, 1});
#ifndef NOTEQU_BASELINE
                if (!legacy) {
                    auto &block = restore.state.blocks[start];
                    if (nested) {
                        block.listId = 1;
                        block.kind = 3;
                        block.level = line % 3;
                    } else {
                        block.left = 600;
                        block.lineSpacing = 125;
                        block.align = line % 4;
                    }
                }
#endif
            }
            text += "Scope " + std::to_string(line) +
                " | Synthetic editor benchmark. Initialize, edit and wrap a paragraph with a fixed sequence of words.";
        }
        wchar_t exe[MAX_PATH]{};
        const auto length = GetModuleFileNameW(nullptr, exe, MAX_PATH);
        require(length && length < MAX_PATH, "fixture directory");
        file = std::wstring(exe) + L"." + std::to_wstring(GetCurrentProcessId()) + L".notequ";
#ifndef NOTEQU_BASELINE
        if (legacy) {
            std::string bytes;
            require(NoteQu::prepareDocument({text, restore}, NoteQu::Version::V1, false, bytes) &&
                    NoteQu::writeDocumentFile(file.c_str(), bytes, NoteQu::DocumentWrite::CreateNew),
                    "write matched V1 document");
            return;
        }
#else
        (void)legacy;
#endif
        require(NoteQu::writeDocument(file.c_str(), {text, restore}, false, NoteQu::DocumentWrite::CreateNew),
                "write synthetic document");
    }
    ~Fixture() { DeleteFileW(file.c_str()); }
};
struct EditorWindow {
    HWND host = nullptr, editor = nullptr;
    HDC memory = nullptr;
    HBITMAP image = nullptr;
    HGDIOBJ previous = nullptr;
    explicit EditorWindow(HINSTANCE instance) {
        host = CreateWindowExW(0, L"STATIC", L"", WS_OVERLAPPEDWINDOW, 0, 0, 900, 500,
                               nullptr, nullptr, instance, nullptr);
        editor = CreateWindowExW(0, L"Scintilla", L"", WS_CHILD | WS_VISIBLE, 0, 0, 800, 450,
                                 host, nullptr, instance, nullptr);
        require(editor != nullptr, "editor creation");
        HDC window = GetDC(editor);
        memory = CreateCompatibleDC(window);
        image = CreateCompatibleBitmap(window, 800, 450);
        previous = SelectObject(memory, image);
        ReleaseDC(editor, window);
        require(memory && image && previous, "native bitmap");
        send(SCI_SETCODEPAGE, SC_CP_UTF8);
        send(SCI_STYLESETSIZE, STYLE_DEFAULT, 13);
        send(SCI_STYLECLEARALL);
        send(SCI_SETWRAPMODE, SC_WRAP_NONE);
        send(SCI_SETIDLESTYLING, SC_IDLESTYLING_NONE);
        paint();
    }
    EditorWindow(const EditorWindow &) = delete;
    EditorWindow &operator=(const EditorWindow &) = delete;
    ~EditorWindow() {
        SelectObject(memory, previous);
        DeleteObject(image);
        DeleteDC(memory);
        DestroyWindow(host);
    }
    LRESULT send(UINT m, WPARAM w = 0, LPARAM l = 0) const { return SendMessageW(editor, m, w, l); }
    void paint() const { send(WM_PRINTCLIENT, reinterpret_cast<WPARAM>(memory), PRF_CLIENT); }
    void verify(const Fixture &input) const {
        require(send(SCI_GETLENGTH) == static_cast<LRESULT>(input.text.size()), "text length");
        require(send(SCI_GETLINECOUNT) == input.lines, "line count");
        NoteQu::State state;
        send(NoteQu::GetState, 0, reinterpret_cast<LPARAM>(&state));
        require(state.runs.size() == input.restore.state.runs.size(), "run count");
#ifndef NOTEQU_BASELINE
        require(state.blocks.size() == input.restore.state.blocks.size(), "block count");
#endif
    }
};
void runSample(const Fixture &input, int sample, HINSTANCE instance) {
    EditorWindow view(instance);
    const auto open = elapsed([&] {
        NoteQu::DocumentContent content;
        require(NoteQu::readDocument(input.file.c_str(), content), "read synthetic document");
        view.send(SCI_SETTEXT, 0, reinterpret_cast<LPARAM>(content.text.c_str()));
        view.send(NoteQu::SetState, 0, reinterpret_cast<LPARAM>(&content.metadata));
        view.paint();
    });
    view.verify(input);
    const auto middle = view.send(SCI_POSITIONFROMLINE, input.lines / 2);
    view.send(SCI_GOTOPOS, middle + 20);
    view.paint();
    const auto typing = elapsed([&] {
        view.send(WM_CHAR, 'x', 1);
        view.paint();
    });
    require(view.send(SCI_GETLENGTH) == static_cast<LRESULT>(input.text.size()) + 1, "typing");
    require(view.send(SCI_GETCHARAT, middle + 20) == 'x', "typed character");
    // Use exactly one real bold reset also in the otherwise plain fixture.
    if (input.restore.state.runs.empty()) {
        NoteQu::Change set;
        set.end = 5;
        set.fields = set.value.mask = NoteQu::Bold;
        set.value.bold = true;
        view.send(NoteQu::ApplyFormat, 0, reinterpret_cast<LPARAM>(&set));
        view.paint();
    }
    NoteQu::Change clear;
    clear.end = 5;
    clear.fields = NoteQu::Bold;
    const auto reset = elapsed([&] {
        require(view.send(NoteQu::ApplyFormat, 0, reinterpret_cast<LPARAM>(&clear)), "effective reset");
        view.paint();
    });
    const auto wrap = elapsed([&] {
        view.send(SCI_SETWRAPMODE, SC_WRAP_WORD);
        view.paint();
    });
    require(view.send(SCI_WRAPCOUNT, 0) > 1, "wrapped text");
    const auto scroll = elapsed([&] {
        for (int i = 1; i <= 10; ++i) {
            view.send(SCI_SETFIRSTVISIBLELINE, input.lines * i / 10);
            view.paint();
        }
    });
    require(view.send(SCI_GETFIRSTVISIBLELINE) > 0, "scroll");
    EditorWindow dest(instance);
    // A repeatable insertion comparison, without reading the system clipboard.
    // Both builds use the same public messages in the same fresh editor.
    const auto insert = elapsed([&] {
        dest.send(SCI_REPLACESEL, 0, reinterpret_cast<LPARAM>(input.text.c_str()));
        dest.send(NoteQu::SetState, 0, reinterpret_cast<LPARAM>(&input.restore));
        dest.paint();
    });
    dest.verify(input);
    PROCESS_MEMORY_COUNTERS usage{sizeof(PROCESS_MEMORY_COUNTERS)};
    require(GetProcessMemoryInfo(GetCurrentProcess(), &usage, sizeof(usage)), "memory counters");
    std::cout << sample << ',' << open << ',' << insert << ',' << reset << ',' <<
        typing << ',' << wrap << ',' << scroll << ',' << usage.PeakWorkingSetSize << std::endl;
}
#ifndef NOTEQU_BASELINE
// Use a separate process so this additional window cannot affect common
// memory measurements. The input is already decoded. No clipboard access.
void runPaste(const Fixture &input, int sample, HINSTANCE instance) {
    EditorWindow target(instance);
    const NoteQu::Fragment fragment{input.text, input.restore.state, true, true};
    const auto paste = elapsed([&] {
        require(target.send(NoteQu::InsertFragment, 0, reinterpret_cast<LPARAM>(&fragment)), "paste");
        target.paint();
    });
    target.verify(input);
    std::cout << sample << ',' << paste << std::endl;
}
#endif
}
int main(int argc, char **argv) {
    try {
        require(argc == 2 || argc == 3, "Specify plain, paragraphs or nested with optional paste or legacy");
        const auto instance = GetModuleHandleW(nullptr);
        require(Scintilla_RegisterClasses(instance), "Scintilla registration");
        const bool legacy = argc == 3 && std::string_view(argv[2]) == "legacy";
        const Fixture input(argv[1], legacy);
        if (argc == 2 || legacy) {
            std::cout << "sample,open_ms,insert_ms,reset_ms,typing_ms,wrap_ms,scroll_10_ms,peak_bytes\n";
            for (int i = 0; i <= 5; ++i) runSample(input, i, instance);
        } else {
#ifndef NOTEQU_BASELINE
            require(std::string_view(argv[2]) == "paste", "unknown operation");
            std::cout << "sample,paste_ms\n";
            for (int i = 0; i <= 5; ++i) runPaste(input, i, instance);
#else
            throw std::runtime_error("1.7.8 lacks an in-memory paste command");
#endif
        }
        Scintilla_ReleaseResources();
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << std::endl;
        return 1;
    }
}
