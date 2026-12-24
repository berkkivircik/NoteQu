// Copyright (C) 2026 Berk Kivircik.
// SPDX-License-Identifier: GPL-3.0-only
// Created for NoteQu; publication date: 2026-10-28.

#pragma once
#include <windows.h>
#include "MISC/sha2/sha-256.h"
#include "NoteQuDocumentCodec.h"
#include "Scintilla.h"
#include <array>
#include <atomic>

namespace NoteQu
{
inline std::array<unsigned char, 32> textDigest(HWND editor)
{
    auto length = static_cast<size_t>(SendMessage(editor, SCI_GETLENGTH, 0, 0));
    auto text = reinterpret_cast<const char *>(SendMessage(editor, SCI_GETCHARACTERPOINTER, 0, 0));
    std::array<unsigned char, 32> hash{};
    calc_sha_256(hash.data(), text, length);
    return hash;
}
inline std::wstring sidecarPath(const wchar_t *file) { return std::wstring(file) + L".notex"; }
inline std::wstring previousSidecarPath(const wchar_t *file) { return std::wstring(file) + previousSidecarExtension(); }
inline bool validSidecarMagic(const char *magic) { return memcmp(magic, "NOTEXSC1", 8) == 0 || memcmp(magic, "NPPSIDE1", 8) == 0; }
inline bool isLegacyCompanion(const wchar_t *file)
{
    const auto extension = wcsrchr(file, L'.');
    if (!extension || (_wcsicmp(extension, L".notex") && _wcsicmp(extension, previousSidecarExtension().c_str())))
        return false;
    HANDLE h = CreateFileW(file, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    char magic[8]{};
    DWORD count = 0;
    const bool owned = ReadFile(h, magic, sizeof(magic), &count, nullptr) && count == sizeof(magic) && validSidecarMagic(magic);
    CloseHandle(h);
    return owned;
}
// Legacy companions are read-only, including older names and unrelated files.
inline void loadSidecar(HWND editor, const wchar_t *file)
{
    Restore restore;
    SendMessage(editor, SetState, 0, reinterpret_cast<LPARAM>(&restore));
    const auto currentPath = sidecarPath(file);
    auto path = currentPath;
    if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES) {
        path = previousSidecarPath(file);
    }
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE)
        return;
    LARGE_INTEGER size{};
    bool ok = GetFileSizeEx(h, &size) && size.QuadPart >= 64 && size.QuadPart <= 64 * 1024 * 1024;
    std::string bytes;
    if (ok)
    {
        bytes.resize(static_cast<size_t>(size.QuadPart));
        DWORD read = 0;
        ok = ReadFile(h, bytes.data(), static_cast<DWORD>(bytes.size()), &read, nullptr) &&
             read == bytes.size();
    }
    CloseHandle(h);
    auto hash = textDigest(editor);
    ok = ok && validSidecarMagic(bytes.data()) && memcmp(bytes.data() + 8, hash.data(), 32) == 0;
    if (ok)
        ok = decode(bytes.substr(40), restore.state, SendMessage(editor, SCI_GETLENGTH, 0, 0));
    if (ok && SendMessage(editor, SCI_GETCODEPAGE, 0, 0) == SC_CP_UTF8)
    {
        const auto length = static_cast<size_t>(SendMessage(editor, SCI_GETLENGTH, 0, 0));
        const auto text = reinterpret_cast<const char *>(SendMessage(editor, SCI_GETCHARACTERPOINTER, 0, 0));
        ok = (text || !length) && validDocumentText({text ? text : "", length}, restore.state);
    }
    if (ok) SendMessage(editor, SetState, 0, reinterpret_cast<LPARAM>(&restore));
}
} // namespace NoteQu
