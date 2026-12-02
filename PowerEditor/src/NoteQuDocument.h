// Copyright (C) 2026 Berk Kivircik.
// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "NoteQuSidecar.h"
#include <cstdio>
#include <memory>

namespace NoteQu
{
// V1: magic, little-endian uint32 text and metadata lengths, exact UTF-8 text,
// versioned range metadata, SHA-256 of everything preceding the digest.
inline constexpr char documentMagic[] = "NOTEQUD1";
inline constexpr char snapshotMagic[] = "\x89NQSB1\r\n";
inline bool isDocumentSnapshot(const wchar_t *path)
{
    std::unique_ptr<FILE, decltype(&fclose)> file(_wfopen(path, L"rb"), &fclose);
    char magic[8]{};
    return file && fread(magic, 1, sizeof(magic), file.get()) == sizeof(magic) &&
           memcmp(magic, snapshotMagic, sizeof(magic)) == 0;
}
inline constexpr size_t maxDocumentText = 256 * 1024 * 1024;
inline constexpr size_t maxDocumentMetadata = 64 * 1024 * 1024;
inline constexpr size_t documentOverhead = 16 + 32;
inline bool isDocumentPath(const wchar_t *path)
{
    const auto ext = path ? wcsrchr(path, L'.') : nullptr;
    return ext && _wcsicmp(ext, L".notequ") == 0;
}

struct DocumentContent
{
    std::string text;
    Restore metadata;
};

inline bool validDocumentText(const std::string &text, const State &state)
{
    if (text.size() > maxDocumentText ||
        (!text.empty() && !MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(),
                                               static_cast<int>(text.size()), nullptr, 0)))
        return false;
    const auto boundary = [&](Position position) {
        if (position < 0 || static_cast<size_t>(position) > text.size()) return false;
        return static_cast<size_t>(position) == text.size() ||
               (static_cast<unsigned char>(text[static_cast<size_t>(position)]) & 0xc0) != 0x80;
    };
    for (const auto &run : state.runs)
        if (!boundary(run.start) || !boundary(run.end)) return false;
    const auto linkBoundary = [&](Position position) {
        if (!boundary(position)) return false;
        const auto index = static_cast<size_t>(position);
        return !index || index == text.size() || text[index - 1] != '\r' || text[index] != '\n';
    };
    for (const auto &link : state.links)
        if (!linkBoundary(link.start) || !linkBoundary(link.end)) return false;
    return true;
}

// Scintilla keeps ANSI documents in the system code page. Convert segments at
// every range boundary so that byte offsets still identify the same characters.
inline bool convertDocumentText(std::string &text, State &state, UINT codePage)
{
    if (codePage == CP_UTF8 || text.empty()) return true;
    if (std::all_of(text.begin(), text.end(), [](unsigned char c) { return c < 128; })) return true;
    std::map<Position, Position> offsets{{0, 0}, {static_cast<Position>(text.size()), 0}};
    for (const auto &r : state.runs) { offsets.emplace(r.start, 0); offsets.emplace(r.end, 0); }
    for (const auto &l : state.links) { offsets.emplace(l.start, 0); offsets.emplace(l.end, 0); }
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
    text = std::move(output);
    return true;
}

enum class DocumentWrite { Replace, CreateNew };
inline bool writeDocumentFile(const wchar_t *path, const std::string &bytes, DocumentWrite mode = DocumentWrite::Replace)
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
        if (mode == DocumentWrite::CreateNew)
            ok = MoveFileExW(temp.c_str(), path, MOVEFILE_WRITE_THROUGH) != 0;
        else
        {
            ok = ReplaceFileW(path, temp.c_str(), nullptr, 0, nullptr, nullptr) != 0;
            if (!ok && GetLastError() == ERROR_FILE_NOT_FOUND)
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
    DocumentContent content;
    return captureDocument(editor, codePage, content, false) && writeDocumentFile(path, content.text);
}

inline bool writeDocument(const wchar_t *path, const DocumentContent &content, bool snapshot = false, DocumentWrite mode = DocumentWrite::Replace)
{
    try
    {
        const auto &state = content.metadata.state;
        const auto &text = content.text;
        auto metadata = encode(state);
        State verified;
        if (metadata.size() > maxDocumentMetadata || !decode(metadata, verified, static_cast<Position>(text.size())))
        { SetLastError(ERROR_INVALID_DATA); return false; }
        std::string bytes(snapshot ? snapshotMagic : documentMagic, 8);
        bytes.reserve(documentOverhead + text.size() + metadata.size());
        for (size_t n : {text.size(), metadata.size()})
            for (unsigned i = 0; i < 4; ++i) bytes.push_back(static_cast<char>(n >> (8 * i)));
        bytes += text;
        bytes += metadata;
        std::array<unsigned char, 32> hash{};
        calc_sha_256(hash.data(), bytes.data(), bytes.size());
        bytes.append(reinterpret_cast<const char *>(hash.data()), hash.size());
        return writeDocumentFile(path, bytes, mode);
    }
    catch (const std::bad_alloc &) { SetLastError(ERROR_NOT_ENOUGH_MEMORY); return false; }
}

inline bool saveDocument(HWND editor, const wchar_t *path, UINT codePage, bool snapshot = false)
{
    DocumentContent content;
    return captureDocument(editor, codePage, content, true) && writeDocument(path, content, snapshot);
}

inline bool readDocument(const wchar_t *path, DocumentContent &content)
{
    try
    {
        std::unique_ptr<FILE, decltype(&fclose)> file(_wfopen(path, L"rb"), &fclose);
        if (!file || _fseeki64(file.get(), 0, SEEK_END)) return false;
        const auto size = _ftelli64(file.get());
        if (size < static_cast<int64_t>(documentOverhead) ||
            size > static_cast<int64_t>(documentOverhead + maxDocumentText + maxDocumentMetadata) ||
            _fseeki64(file.get(), 0, SEEK_SET)) return false;
        unsigned char header[16]{};
        if (fread(header, 1, sizeof(header), file.get()) != sizeof(header) ||
            (memcmp(header, documentMagic, 8) && memcmp(header, snapshotMagic, 8))) return false;
        const auto length = [&](size_t index) {
            uint32_t n = 0;
            for (size_t i = 0; i < 4; ++i) n |= static_cast<uint32_t>(header[index + i]) << (8 * i);
            return n;
        };
        const size_t textSize = length(8), metaSize = length(12);
        if (textSize > maxDocumentText || metaSize > maxDocumentMetadata ||
            documentOverhead + textSize + metaSize != static_cast<size_t>(size)) return false;
        std::string bytes(static_cast<size_t>(size), 0);
        memcpy(bytes.data(), header, sizeof(header));
        const size_t rest = bytes.size() - sizeof(header);
        if (fread(bytes.data() + sizeof(header), 1, rest, file.get()) != rest || fgetc(file.get()) != EOF || ferror(file.get())) return false;
        std::array<unsigned char, 32> hash{};
        calc_sha_256(hash.data(), bytes.data(), bytes.size() - hash.size());
        if (memcmp(bytes.data() + bytes.size() - hash.size(), hash.data(), hash.size())) return false;
        DocumentContent result;
        if (!decode(bytes.substr(sizeof(header) + textSize, metaSize), result.metadata.state, static_cast<Position>(textSize))) return false;
        result.text = bytes.substr(sizeof(header), textSize);
        if (!validDocumentText(result.text, result.metadata.state)) return false;
        content = std::move(result);
        return true;
    }
    catch (const std::bad_alloc &) { return false; }
}
}
