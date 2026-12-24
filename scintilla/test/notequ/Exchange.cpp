// Copyright (C) 2026 Berk Kivircik. SPDX-License-Identifier: GPL-3.0-only
#define NOMINMAX
#include "NoteQuDocument.h"
#include "Exchange.h"
#include <filesystem>
#include <fstream>

int wmain(int argc, wchar_t **argv) {
    using namespace NoteQu;
    if (argc != 3) return 1;
    const std::wstring_view stage(argv[1]);
    const bool seed = stage == L"seed", edit = stage == L"edit", verify = stage == L"check";
    const std::filesystem::path directory(argv[2]);
    if ((!seed && !edit && !verify) || !directory.is_absolute() || directory.filename() != L"test-exchange")
        return 2;
    const auto path = directory / L"files" / L"Exchange.notequ";
    const auto report = directory / L"report.json";
    if (std::filesystem::exists(report) || (seed && std::filesystem::exists(path))) return 3;

    const auto module = GetModuleHandleW(nullptr);
    if (!Scintilla_RegisterClasses(module)) return 4;
    HWND parent = CreateWindowExW(0,L"STATIC",L"NoteQu exchange",WS_OVERLAPPEDWINDOW,0,0,900,500,nullptr,nullptr,module,nullptr);
    HWND view = CreateWindowExW(0,L"Scintilla",L"",WS_CHILD,0,0,900,450,parent,nullptr,module,nullptr);
    if (!view) return 5;
    const auto send = [&](unsigned msg, WPARAM w, LPARAM l) { return SendMessageW(view,msg,w,l); };
    DocumentContent doc;
    if (seed) {
        const auto sample = Exchange::fixture(false);
        doc.text = sample.utf8;
        doc.metadata.state = sample.state;
    } else if (!readDocument(path.c_str(), doc) || doc.origin.version != Version::V2) return 6;
    send(SCI_SETCODEPAGE,SC_CP_UTF8,0);
    send(SCI_APPENDTEXT,doc.text.size(),reinterpret_cast<LPARAM>(doc.text.data()));
    if (!send(SetState,0,reinterpret_cast<LPARAM>(&doc.metadata))) return 7;
    send(SCI_EMPTYUNDOBUFFER,0,0);
    send(SCI_SETSAVEPOINT,0,0);
    if (!Exchange::exercise(send,edit,verify)) return 8;
    if (!verify) {
        if (!saveDocument(view,path.c_str(),CP_UTF8,false,{},seed ? DocumentWrite::CreateNew : DocumentWrite::Replace))
            return 9;
        if (!saveDocument(view,path.c_str(),CP_UTF8)) return 10;
    }
    DocumentContent saved;
    if (!readDocument(path.c_str(),saved)) return 11;
    RichDocument note{std::move(saved.text),std::move(saved.metadata.state),saved.origin.version};
    if (!Exchange::matches(note,!seed)) return 12;
    std::ofstream stream(report,std::ios::binary);
    stream << Exchange::manifest(note);
    stream.close();
    DestroyWindow(parent);
    Scintilla_ReleaseResources();
    return stream ? 0 : 13;
}
