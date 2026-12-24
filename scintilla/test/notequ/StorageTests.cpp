// Copyright (C) 2026 Berk Kivircik. SPDX-License-Identifier: GPL-3.0-only
#define NOMINMAX
#include "StorageCases.h"
#ifdef _WIN32
#include "NoteQuDocument.h"
#include <filesystem>
#endif
#include "MISC/sha2/sha-256.h"
#include <cstdio>
int main() {
    int failures = 0, total = 0;
    auto check = [&](bool ok, const char *name) {
        ++total;
        if (!ok) { ++failures; std::fprintf(stderr, "FAILED %s\n", name); }
    };
    using namespace NoteQu;
    storageCases(check, calc_sha_256);
#ifdef _WIN32
    const auto folder = std::filesystem::current_path() / (L"storage-" + std::to_wstring(GetCurrentProcessId()));
    if (!std::filesystem::create_directory(folder)) return 1;
    const auto path = folder / L"original.notequ";
    DocumentContent before, current;
    before.text = "initial";
    check(writeDocument(path.c_str(), before, false, DocumentWrite::CreateNew) &&
          readDocument(path.c_str(), current), "write_and_read");
    const auto origin = current.origin;
    before.text = "external";
    check(!writeDocument(path.c_str(), before, false, DocumentWrite::CreateNew), "target_appears_during_save");
    check(writeDocument(path.c_str(), before) && !writeDocumentFile(path.c_str(), "bad", DocumentWrite::Replace, &origin) &&
          GetLastError() == ERROR_REVISION_MISMATCH && readDocument(path.c_str(), current) &&
          current.text == "external", "external_modification");
    const auto stamp = targetStamp(path.c_str());
    const auto approved = approvalFor(stamp, current.origin.digest);
    check(writeDocument(path.c_str(), before) && targetStamp(path.c_str()) != stamp &&
          approvalFor(targetStamp(path.c_str()), current.origin.digest) != approved &&
          !writeDocumentFile(path.c_str(), "bad", DocumentWrite::Replace, &current.origin, &stamp) &&
          GetLastError() == ERROR_REVISION_MISMATCH, "replacing identical bytes invalidates approval");
    const auto backup = folder / L"recovery.notequ";
    before.origin = current.origin;
    before.metadata.state.blocks[0].align = 1;
    check(writeDocument(backup.c_str(), before, true) && currentSnapshot(backup.c_str(), before),
          "private snapshot retains unsaved blocks and source identity");
    before.metadata.state.blocks[0].align = 2;
    check(!currentSnapshot(backup.c_str(), before) && !currentSnapshot(path.c_str(), current),
          "stale or non-recovery data cannot satisfy close");
    check(DeleteFileW(backup.c_str()), "remove private synthetic snapshot");
    HANDLE held = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    check(held != INVALID_HANDLE_VALUE && !writeDocumentFile(path.c_str(), "bad") &&
          readDocument(path.c_str(), current) && current.text == "external", "failed_write_keeps_original");
    if (held != INVALID_HANDLE_VALUE) CloseHandle(held);
    check(DeleteFileW(path.c_str()) && std::filesystem::is_empty(folder), "no_companions_or_temporaries");
    std::filesystem::remove(folder);
    State mapped;
    mapped.blocks[6].align = 2;
    mapped.links = {{3,4,"https://example.test/cafe"}};
    std::string text = "caf\xe9\r\nx";
    check(convertDocumentText(text, mapped, 1252) && mapped.blocks.at(7).align == 2 &&
          mapped.links[0].end == 5 && validDocumentText(text, mapped), "ansi_map");
#endif
    std::printf("%d of %d storage checks passed\n", total - failures, total);
    return failures != 0;
}
