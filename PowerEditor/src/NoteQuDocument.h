// Copyright (C) 2026 Berk Kivircik.
// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "NoteQuSidecar.h"
#include "NoteQuTransfer.h"
#include <cstdio>
#include <memory>

namespace NoteQu
{
inline bool isDocumentSnapshot(const wchar_t *path)
{
    std::unique_ptr<FILE, decltype(&fclose)> file(_wfopen(path, L"rb"), &fclose);
    char magic[8]{};
    if (!file || fread(magic, 1, sizeof(magic), file.get()) != sizeof(magic)) return false;
    const std::string_view header(magic, sizeof(magic));
    return header == snapshotV1 || header == snapshotV2;
}
inline bool isDocumentPath(const wchar_t *path)
{
    const auto ext = path ? wcsrchr(path, L'.') : nullptr;
    return ext && _wcsicmp(ext, L".notequ") == 0;
}

struct DocumentContent
{
    std::string text;
    Restore metadata;
    DocumentOrigin origin;
};

// Scintilla keeps ANSI documents in the system code page. Convert segments at
// every range boundary so that byte offsets still identify the same characters.
inline bool convertDocumentText(std::string &text, State &state, UINT codePage)
{
    if (codePage == CP_UTF8 || text.empty()) return true;
    if (std::all_of(text.begin(), text.end(), [](unsigned char c) { return c < 128; })) return true;
    std::map<Position, Position> offsets{{0, 0}, {static_cast<Position>(text.size()), 0}};
    for (const auto &r : state.runs) { offsets.emplace(r.start, 0); offsets.emplace(r.end, 0); }
    for (const auto &l : state.links) { offsets.emplace(l.start, 0); offsets.emplace(l.end, 0); }
    for (const auto &block : state.blocks) offsets.emplace(block.first, 0);
    std::string output;
    size_t previous = 0;
    for (auto &[end, mapped] : offsets)
    {
        if (end < 0 || static_cast<size_t>(end) > text.size()) return false;
        auto count = static_cast<int>(static_cast<size_t>(end) - previous);
        if (count)
        {
            const char *segment = text.data() + previous;
            int units = MultiByteToWideChar(codePage, MB_ERR_INVALID_CHARS, segment, count, nullptr, 0);
            if (!units) return false;
            std::wstring wide(static_cast<size_t>(units), 0);
            if (!MultiByteToWideChar(codePage, MB_ERR_INVALID_CHARS, segment, count, wide.data(), units))
                return false;
            int bytes = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wide.data(), units, nullptr, 0, nullptr, nullptr);
            if (!bytes || static_cast<size_t>(bytes) > maxDocumentText - output.size()) return false;
            auto start = output.size();
            output.resize(start + bytes);
            if (!WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wide.data(), units, output.data() + start, bytes, nullptr, nullptr))
                return false;
        }
        mapped = static_cast<Position>(output.size());
        previous = static_cast<size_t>(end);
    }
    for (auto &r : state.runs) { r.start = offsets.at(r.start); r.end = offsets.at(r.end); }
    for (auto &l : state.links) { l.start = offsets.at(l.start); l.end = offsets.at(l.end); }
    Blocks converted;
    for (const auto &[pos, block] : state.blocks) converted.emplace(offsets.at(pos), block);
    state.blocks = std::move(converted);
    text = std::move(output);
    return true;
}

inline bool readDocument(const wchar_t *path, DocumentContent &content, bool allowSnapshot = false)
{
    try
    {
        std::unique_ptr<FILE, decltype(&fclose)> file(_wfopen(path, L"rb"), &fclose);
        if (!file || _fseeki64(file.get(), 0, SEEK_END)) return false;
        const auto size = _ftelli64(file.get());
        if (size < static_cast<int64_t>(documentOverhead) || size > static_cast<int64_t>(maxDocumentBytes) ||
            _fseeki64(file.get(), 0, SEEK_SET)) return false;
        std::string bytes(static_cast<size_t>(size), 0);
        if (fread(bytes.data(), 1, bytes.size(), file.get()) != bytes.size() ||
            fgetc(file.get()) != EOF || ferror(file.get())) return false;
        auto result = decodeDocument(bytes, calc_sha_256, allowSnapshot);
        if (!result) return false;
        content = {std::move(result.value.utf8), {std::move(result.value.state), false}, result.value.origin};
        return true;
    }
    catch (const std::bad_alloc &) { SetLastError(ERROR_NOT_ENOUGH_MEMORY); return false; }
}

inline bool currentSnapshot(const wchar_t *path, const DocumentContent &content)
{
    DocumentContent disk;
    if (!isDocumentSnapshot(path) || !readDocument(path, disk, true) || !compactStyles(disk.metadata.state))
        return false;
    const auto &a = disk.metadata.state, &b = content.metadata.state;
    return disk.text == content.text && a.formats == b.formats && a.runs == b.runs &&
           a.links == b.links && a.blocks == b.blocks;
}

// File identity and write time are local to an attempt and never serialized.
using TargetStamp = std::array<std::uint64_t, 4>;
inline TargetStamp targetStamp(const wchar_t *path)
{
    HANDLE file = CreateFileW(path, 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                              nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return {};
    BY_HANDLE_FILE_INFORMATION info{};
    const bool valid = GetFileInformationByHandle(file, &info) != 0;
    CloseHandle(file);
    if (!valid) return {};
    const auto combine = [](DWORD high, DWORD low) { return (std::uint64_t{high} << 32) | low; };
    return {info.dwVolumeSerialNumber, combine(info.nFileIndexHigh, info.nFileIndexLow),
            combine(info.ftLastWriteTime.dwHighDateTime, info.ftLastWriteTime.dwLowDateTime),
            combine(info.nFileSizeHigh, info.nFileSizeLow)};
}
inline DocumentDigest approvalFor(const TargetStamp &file, const DocumentDigest &revision)
{
    std::array<std::uint8_t, sizeof(file) + sizeof(revision)> bytes{};
    std::memcpy(bytes.data(), file.data(), sizeof(file));
    std::memcpy(bytes.data() + sizeof(file), revision.data(), revision.size());
    DocumentDigest key;
    calc_sha_256(key.data(), bytes.data(), bytes.size());
    return key;
}

enum class DocumentWrite { Replace, CreateNew };
inline bool writeDocumentFile(const wchar_t *path, const std::string &bytes, DocumentWrite mode = DocumentWrite::Replace,
                              const DocumentOrigin *expected = nullptr, const TargetStamp *stamp = nullptr)
{
    static std::atomic<unsigned> serial{0};
    const auto temp = std::wstring(path) + L".tmp-" + std::to_wstring(GetCurrentProcessId()) +
                      L"-" + std::to_wstring(++serial);
    HANDLE h = CreateFileW(temp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD written = 0;
    bool ok = WriteFile(h, bytes.data(), static_cast<DWORD>(bytes.size()), &written, nullptr) &&
              written == bytes.size() && FlushFileBuffers(h);
    DWORD error = GetLastError();
    if (!CloseHandle(h) && ok) { ok = false; error = GetLastError(); }
    if (ok)
    {
        // ReplaceFile preserves the existing file's ACL. If the destination
        // did not exist, refuse to overwrite a file created during this save.
        DocumentContent current;
        if ((expected && (!readDocument(path, current) || current.origin != *expected)) ||
            (stamp && targetStamp(path) != *stamp))
        {
            SetLastError(ERROR_REVISION_MISMATCH);
            ok = false;
        }
        else if (mode == DocumentWrite::CreateNew)
            ok = MoveFileExW(temp.c_str(), path, MOVEFILE_WRITE_THROUGH) != 0;
        else
        {
            ok = ReplaceFileW(path, temp.c_str(), nullptr, 0, nullptr, nullptr) != 0;
            if (!stamp && !expected && !ok && GetLastError() == ERROR_FILE_NOT_FOUND)
                ok = MoveFileExW(temp.c_str(), path, MOVEFILE_WRITE_THROUGH) != 0;
        }
        error = GetLastError();
    }
    if (!ok) { DeleteFileW(temp.c_str()); SetLastError(error ? error : ERROR_WRITE_FAULT); }
    return ok;
}

inline bool captureDocument(HWND editor, UINT codePage, DocumentContent &content, bool includeMetadata)
{
    try
    {
        const auto length = static_cast<size_t>(SendMessage(editor, SCI_GETLENGTH, 0, 0));
        if (length > maxDocumentText) { SetLastError(ERROR_FILE_TOO_LARGE); return false; }
        auto &state = content.metadata.state;
        if (includeMetadata && (!SendMessage(editor, GetState, 0, reinterpret_cast<LPARAM>(&state)) || !compactStyles(state)))
        { SetLastError(ERROR_INVALID_DATA); return false; }
        auto ptr = reinterpret_cast<const char *>(SendMessage(editor, SCI_GETCHARACTERPOINTER, 0, 0));
        if (!ptr && length) { SetLastError(ERROR_NOT_ENOUGH_MEMORY); return false; }
        content.text.assign(ptr ? ptr : "", length);
        if (!convertDocumentText(content.text, state, codePage) || !validDocumentText(content.text, state))
        { SetLastError(ERROR_NO_UNICODE_TRANSLATION); return false; }
        return true;
    }
    catch (const std::bad_alloc &) { SetLastError(ERROR_NOT_ENOUGH_MEMORY); return false; }
}

inline bool exportPlainText(HWND editor, const wchar_t *path, UINT codePage)
{
    const auto stamp = targetStamp(path);
    DocumentContent content;
    if (!captureDocument(editor, codePage, content, true)) return false;
    try
    {
        const auto text = plainProjection({std::move(content.text), std::move(content.metadata.state), true, true});
        if (text.size() > maxDocumentText) { SetLastError(ERROR_FILE_TOO_LARGE); return false; }
        return writeDocumentFile(path, text, stamp == TargetStamp{} ? DocumentWrite::CreateNew : DocumentWrite::Replace,
                                 nullptr, &stamp);
    }
    catch (const std::bad_alloc &) { SetLastError(ERROR_NOT_ENOUGH_MEMORY); return false; }
}

inline bool prepareDocument(DocumentContent &&content, Version version, bool snapshot, std::string &bytes)
{
    try
    {
        auto encoded = encodeDocument({std::move(content.text), std::move(content.metadata.state), version, content.origin},
                                      calc_sha_256, snapshot);
        if (!encoded)
        {
            SetLastError(encoded.error == DocumentError::LimitExceeded ? ERROR_FILE_TOO_LARGE : ERROR_INVALID_DATA);
            return false;
        }
        bytes = std::move(encoded.value);
        return true;
    }
    catch (const std::bad_alloc &) { SetLastError(ERROR_NOT_ENOUGH_MEMORY); return false; }
}

inline bool writeDocument(const wchar_t *path, DocumentContent content, bool snapshot = false,
                          DocumentWrite mode = DocumentWrite::Replace)
{
    std::string bytes;
    return prepareDocument(std::move(content), Version::V2, snapshot, bytes) && writeDocumentFile(path, bytes, mode);
}

inline bool saveDocument(HWND editor, const wchar_t *path, UINT codePage, bool snapshot = false,
                         DocumentOrigin origin = {}, DocumentWrite mode = DocumentWrite::Replace)
{
    DocumentContent content;
    content.origin = origin;
    return captureDocument(editor, codePage, content, true) && writeDocument(path, std::move(content), snapshot, mode);
}
}
