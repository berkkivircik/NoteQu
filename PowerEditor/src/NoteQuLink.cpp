// Copyright (C) 2026 Berk Kivircik.
// SPDX-License-Identifier: GPL-3.0-only
#include "NoteQuLink.h"

#include <shellapi.h>
#include <wininet.h>
#include <algorithm>
#include <cwctype>
#include "Common.h"
#include "NoteQuDialogLanguage.h"
#include "NppDarkMode.h"
#include "Parameters.h"
#include "ScintillaEditView.h"
#include "menuCmdID.h"

namespace NoteQuLink {
namespace {
bool webAddress(const std::wstring &address) {
    if ((_wcsnicmp(address.c_str(), L"https://", 8) && _wcsnicmp(address.c_str(), L"http://", 7)) ||
        std::any_of(address.begin(), address.end(), [](wchar_t c) {
            return std::iswspace(c) || std::iswcntrl(c) || c == L'\\' || c == L'"' || c == L'<' || c == L'>';
        }))
        return false;
    URL_COMPONENTSW parts{};
    parts.dwStructSize = sizeof(parts);
    parts.dwHostNameLength = 1;  // request a span into the original address
    return InternetCrackUrlW(address.data(), static_cast<DWORD>(address.size()), 0, &parts) &&
        (parts.nScheme == INTERNET_SCHEME_HTTP || parts.nScheme == INTERNET_SCHEME_HTTPS) &&
        parts.dwHostNameLength != 0;
}

struct AddressDialog {
    const NativeLangSpeaker &language;
    std::string target;
};

INT_PTR CALLBACK dialogProc(HWND dialog, UINT message, WPARAM wp, LPARAM lp) {
    auto *state = reinterpret_cast<AddressDialog *>(GetWindowLongPtrW(dialog, DWLP_USER));
    switch (message) {
    case WM_INITDIALOG: {
        state = reinterpret_cast<AddressDialog *>(lp);
        SetWindowLongPtrW(dialog, DWLP_USER, reinterpret_cast<LONG_PTR>(state));
        state->language.changeDlgLang(dialog, "NoteQuLink");
        if (!state->target.empty())
            SetWindowTextW(dialog, state->language.getLocalizedStrFromID("notequ-link-edit-title", L"Edit Link").c_str());
        const HWND address = GetDlgItem(dialog, IDC_NOTEQU_LINK_ADDRESS);
        SendMessageW(address, EM_SETLIMITTEXT, NoteQu::maxLinkTargetBytes, 0);
        SetWindowTextW(address, string2wstring(state->target).c_str());
        NppDarkMode::autoSubclassAndThemeChildControls(dialog);
        NppDarkMode::setDarkTitleBar(dialog);
        SendMessageW(address, EM_SETSEL, 0, -1);
        SetFocus(address);
        return FALSE;
    }
    case WM_COMMAND:
        if (LOWORD(wp) == IDOK && state) {
            const HWND field = GetDlgItem(dialog, IDC_NOTEQU_LINK_ADDRESS);
            const int size = GetWindowTextLengthW(field);
            std::wstring address(static_cast<size_t>(size) + 1, L'\0');
            address.resize(GetWindowTextW(field, address.data(), size + 1));
            auto target = wstring2string(address);
            if (!NoteQu::validLinkTarget(target) || !webAddress(address)) {
                const auto error = state->language.getLocalizedStrFromID("notequ-link-invalid", L"Enter a full http:// or https:// address.");
                SetDlgItemTextW(dialog, IDC_NOTEQU_LINK_ERROR, error.c_str());
                SetFocus(field);
                return TRUE;
            }
            state->target = std::move(target);
            EndDialog(dialog, IDOK);
            return TRUE;
        }
        if (LOWORD(wp) == IDCANCEL) {
            EndDialog(dialog, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    case WM_CTLCOLOREDIT:
        return NppDarkMode::onCtlColorCtrl(reinterpret_cast<HDC>(wp));
    case WM_CTLCOLORDLG:
    case WM_CTLCOLORSTATIC:
        return NppDarkMode::onCtlColorDlg(reinterpret_cast<HDC>(wp));
    }
    return FALSE;
}
} // namespace

std::optional<NoteQu::Link> at(const ScintillaEditView &view, intptr_t position) {
    NoteQu::Link link;
    if (position >= 0 && view.execute(NoteQu::GetLink, position, reinterpret_cast<LPARAM>(&link)))
        return link;
    return std::nullopt;
}

std::optional<NoteQu::Link> selection(const ScintillaEditView &view) {
    if (view.execute(SCI_GETSELECTIONS) != 1 || view.execute(SCI_GETSELECTIONMODE) != SC_SEL_STREAM)
        return std::nullopt;
    const auto range = view.getSelection();
    if (range.cpMin == range.cpMax)
        return at(view, range.cpMin);

    NoteQu::Link next;
    if (!view.execute(NoteQu::GetNextLink, range.cpMin, reinterpret_cast<LPARAM>(&next)) || next.start >= range.cpMax)
        return NoteQu::Link{range.cpMin, range.cpMax, {}};
    if (next.start <= range.cpMin && next.end >= range.cpMax)
        return next;
    return std::nullopt;
}

void run(ScintillaEditView &view, const NativeLangSpeaker &language, int command, std::optional<NoteQu::Link> link) {
    if (view.execute(SCI_GETREADONLY))
        return;
    NppXml::NewDocument document;
    NativeLangSpeaker bundled;
    const auto &text = noteQuDialogLanguage(language, view.getHinst(), "NoteQuLink", document, bundled);
    if (!link || (command != IDM_EDIT_NOTEQU_LINK && link->target.empty())) {
        if (command == IDM_EDIT_NOTEQU_LINK) {
            const auto message = text.getLocalizedStrFromID("notequ-link-selection", L"Select text for a new link, or place the caret inside an existing link.");
            MessageBoxW(view.getHParent(), message.c_str(), L"NoteQu", MB_OK | MB_ICONINFORMATION);
        }
        return;
    }
    if (command == IDM_EDIT_NOTEQU_LINK_REMOVE) {
        link->target.clear();
    } else {
        const auto buffer = view.getCurrentBufferID();
        AddressDialog state{text, link->target};
        if (DialogBoxParamW(view.getHinst(), MAKEINTRESOURCEW(IDD_NOTEQU_LINK), view.getHParent(),
                dialogProc, reinterpret_cast<LPARAM>(&state)) != IDOK ||
            view.getCurrentBufferID() != buffer || view.execute(SCI_GETREADONLY) || state.target == link->target)
            return;
        link->target = std::move(state.target);
    }
    view.execute(NoteQu::ApplyLink, 0, reinterpret_cast<LPARAM>(&*link));
}

void appendContextCommands(HMENU menu, HINSTANCE instance, const NativeLangSpeaker &language) {
    NppXml::NewDocument document;
    NativeLangSpeaker bundled;
    const auto &text = noteQuDialogLanguage(language, instance, "NoteQuLink", document, bundled);
    const auto edit = text.getNativeLangMenuString(IDM_EDIT_NOTEQU_LINK_EDIT, L"Edit Link...");
    const auto remove = text.getNativeLangMenuString(IDM_EDIT_NOTEQU_LINK_REMOVE, L"Remove Link");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, IDM_EDIT_NOTEQU_LINK_EDIT, edit.c_str());
    AppendMenuW(menu, MF_STRING, IDM_EDIT_NOTEQU_LINK_REMOVE, remove.c_str());
}

void open(const ScintillaEditView &view, const NoteQu::Link &link) {
    const auto address = string2wstring(link.target);
    const bool valid = NoteQu::validLinkTarget(link.target) && webAddress(address);
    if (valid && reinterpret_cast<INT_PTR>(ShellExecuteW(view.getHParent(), L"open", address.c_str(), nullptr, nullptr, SW_SHOWNORMAL)) > 32)
        return;
    NppXml::NewDocument document;
    NativeLangSpeaker bundled;
    const auto &active = *NppParameters::getInstance().getNativeLangSpeaker();
    const auto &text = noteQuDialogLanguage(active, view.getHinst(), "NoteQuLink", document, bundled);
    const auto error = valid
        ? text.getLocalizedStrFromID("notequ-link-open-error", L"Windows could not open this link.")
        : text.getLocalizedStrFromID("notequ-link-invalid", L"Enter a full http:// or https:// address.");
    MessageBoxW(view.getHParent(), error.c_str(), L"NoteQu", MB_OK | MB_ICONWARNING);
}
} // namespace NoteQuLink
