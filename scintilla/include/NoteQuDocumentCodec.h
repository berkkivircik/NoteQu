// Copyright (C) 2026 Berk Kivircik. SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "NoteQuFormat.h"
#include "NoteQuSavePolicy.h"
#include <string_view>

namespace NoteQu {
inline constexpr size_t maxDocumentText = 256 * 1024 * 1024;
inline constexpr size_t maxDocumentMetadata = 64 * 1024 * 1024;
inline constexpr size_t documentOverhead = 16 + 32;
inline constexpr size_t maxDocumentBytes = documentOverhead + maxDocumentText + maxDocumentMetadata;
inline constexpr std::string_view snapshotV1 = "\x89NQSB1\r\n";
inline constexpr std::string_view snapshotV2 = "\x89NQSB2\r\n";

using DigestFunction = void (*)(std::uint8_t *, const void *, size_t);
enum class DocumentError { Ok, UnsupportedVersion, InvalidEncoding, InvalidRange, LimitExceeded, Corrupt };
template<class T>
struct DocumentResult {
    T value{};
    DocumentError error = DocumentError::Ok;
    explicit operator bool() const noexcept { return error == DocumentError::Ok; }
};
struct RichDocument {
    std::string utf8;
    State state;
    Version version = Version::V2;
    // Only private recovery records carry a separate saved-file identity.
    DocumentOrigin origin{};
};
bool compactStyles(State &state);
bool validDocumentText(std::string_view text, const State &state) noexcept;
DocumentResult<std::string> encodeDocument(const RichDocument &doc, DigestFunction digest, bool snapshot = false);
DocumentResult<RichDocument> decodeDocument(std::string_view bytes, DigestFunction digest, bool allowSnapshot = false);
}
