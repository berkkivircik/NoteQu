// Copyright (C) 2026 Berk Kivircik. SPDX-License-Identifier: GPL-3.0-only
#include "NoteQuDocumentCodec.h"

namespace NoteQu {
namespace {
bool validText(std::string_view text) noexcept {
    for (size_t i = 0; i < text.size();) {
        const auto c = static_cast<unsigned char>(text[i++]);
        if (c < 0x80) continue;
        if (c < 0xc2 || c > 0xf4) return false;
        const size_t count = c < 0xe0 ? 1 : c < 0xf0 ? 2 : 3;
        if (count > text.size() - i) return false;
        const auto first = static_cast<unsigned char>(text[i]);
        if ((c == 0xe0 && first < 0xa0) || (c == 0xed && first >= 0xa0) ||
            (c == 0xf0 && first < 0x90) || (c == 0xf4 && first >= 0x90)) return false;
        for (size_t n = 0; n < count; ++n)
            if ((static_cast<unsigned char>(text[i++]) & 0xc0) != 0x80) return false;
    }
    return true;
}

DocumentError validate(std::string_view text, const State &state) noexcept {
    if (text.size() > maxDocumentText || state.runs.size() > 1000000 ||
        state.links.size() > 1000000 || state.blocks.size() > 1000000)
        return DocumentError::LimitExceeded;
    if (!validText(text)) return DocumentError::InvalidEncoding;
    for (const auto &format : state.formats)
        if (format.family.size() > 256 || !validText(format.family)) return DocumentError::InvalidEncoding;
    const auto boundary = [&](Position p) {
        if (p < 0 || static_cast<size_t>(p) > text.size()) return false;
        const size_t i = static_cast<size_t>(p);
        return i == text.size() || ((static_cast<unsigned char>(text[i]) & 0xc0) != 0x80 &&
               !(i && text[i-1] == '\r' && text[i] == '\n'));
    };
    const auto ordered = [&](const auto &ranges) {
        Position end = 0;
        for (const auto &r : ranges) {
            if (r.start < end || r.end <= r.start || !boundary(r.start) || !boundary(r.end)) return false;
            end = r.end;
        }
        return true;
    };
    if (!ordered(state.runs) || !ordered(state.links)) return DocumentError::InvalidRange;
    for (const auto &[pos, style] : state.blocks) {
        if (!boundary(pos)) return DocumentError::InvalidRange;
        if (pos && text[static_cast<size_t>(pos) - 1] != '\r' && text[static_cast<size_t>(pos) - 1] != '\n')
            return DocumentError::InvalidRange;
    }
    return DocumentError::Ok;
}

void append32(std::string &out, size_t n) {
    for (unsigned i = 0; i < 4; ++i) out.push_back(static_cast<char>(n >> (8 * i)));
}
size_t get32(std::string_view bytes, size_t index) noexcept {
    size_t n = 0;
    for (size_t i = 0; i < 4; ++i) n |= static_cast<size_t>(static_cast<unsigned char>(bytes[index+i])) << (8*i);
    return n;
}
// One required section holds the shared, versioned state. Its record count
// covers styles, runs, links and sparse paragraph entries.
size_t recordCount(const State &s) noexcept {
    return s.formats.size() + s.runs.size() + s.links.size() + s.blocks.size();
}
constexpr size_t sectionSize = 16;
constexpr size_t originSize = 33;
}

bool compactStyles(State &state) {
    if (state.formats.empty() || state.formats.front() != Format{}) return false;
    std::vector<unsigned> mapped(state.formats.size());
    std::vector<Format> formats{Format{}};
    for (auto &run : state.runs) {
        if (!run.style || run.style >= mapped.size()) return false;
        auto &id = mapped[run.style];
        if (!id) {
            if (formats.size() >= 4096) return false;
            id = static_cast<unsigned>(formats.size());
            formats.push_back(state.formats[run.style]);
        }
        run.style = id;
    }
    state.formats = std::move(formats);
    return true;
}
bool validDocumentText(std::string_view text, const State &state) noexcept {
    return validate(text, state) == DocumentError::Ok;
}

DocumentResult<std::string> encodeDocument(const RichDocument &doc, DigestFunction digest, bool snapshot) {
    if (doc.version != Version::V1 && doc.version != Version::V2) return {{}, DocumentError::UnsupportedVersion};
    if (doc.utf8.size() > maxDocumentText || doc.state.runs.size() > 1000000 ||
        doc.state.links.size() > 1000000 || doc.state.blocks.size() > 1000000)
        return {{}, DocumentError::LimitExceeded};
    State state = doc.state;
    if (!compactStyles(state)) return {{}, DocumentError::InvalidRange};
    const bool v2 = snapshot || doc.version == Version::V2;
    if (!v2 && !fitsV1(state)) return {{}, DocumentError::UnsupportedVersion};
    const auto error = validate(doc.utf8, state);
    if (error != DocumentError::Ok) return {{}, error};
    size_t minimum = state.runs.size() * 24 + state.links.size() * 24 + state.blocks.size() * 104;
    if (minimum > maxDocumentMetadata) return {{}, DocumentError::LimitExceeded};
    for (const auto &link : state.links) {
        if (!validLinkTarget(link.target)) return {{}, DocumentError::InvalidRange};
        minimum += link.target.size();
        if (minimum > maxDocumentMetadata) return {{}, DocumentError::LimitExceeded};
    }
    const auto metadata = encode(state);
    const size_t metadataSize = metadata.size() + (v2 ? sectionSize : 0) + (snapshot ? originSize : 0);
    if (metadataSize > maxDocumentMetadata) return {{}, DocumentError::LimitExceeded};
    State verified;
    if (!decode(metadata, verified, static_cast<Position>(doc.utf8.size())) ||
        verified.formats != state.formats || verified.runs != state.runs ||
        verified.links != state.links || verified.blocks != state.blocks) return {{}, DocumentError::Corrupt};

    std::string bytes(snapshot ? snapshotV2 : v2 ? "NOTEQUD2" : "NOTEQUD1");
    bytes.reserve(documentOverhead + doc.utf8.size() + metadataSize);
    append32(bytes, doc.utf8.size());
    append32(bytes, metadataSize);
    bytes += doc.utf8;
    if (snapshot) {
        bytes.push_back(static_cast<char>(doc.origin.version));
        bytes.append(reinterpret_cast<const char *>(doc.origin.digest.data()), doc.origin.digest.size());
    }
    if (v2) {
        append32(bytes, 1); // type = document state
        append32(bytes, 1); // section version
        append32(bytes, metadata.size());
        append32(bytes, recordCount(state));
    }
    bytes += metadata;
    DocumentDigest hash;
    digest(hash.data(), bytes.data(), bytes.size());
    bytes.append(reinterpret_cast<const char *>(hash.data()), hash.size());
    return {std::move(bytes)};
}

DocumentResult<RichDocument> decodeDocument(std::string_view bytes, DigestFunction digest, bool allowSnapshot) {
    const auto magic = bytes.substr(0, 8);
    const bool snapshot = allowSnapshot && (magic == snapshotV1 || magic == snapshotV2);
    const bool v2 = magic == "NOTEQUD2" || (snapshot && magic == snapshotV2);
    if (!snapshot && magic != "NOTEQUD1" && !v2) return {{}, DocumentError::UnsupportedVersion};
    if (bytes.size() < documentOverhead) return {{}, DocumentError::Corrupt};
    const size_t textSize = get32(bytes, 8), metaSize = get32(bytes, 12);
    if (textSize > maxDocumentText || metaSize > maxDocumentMetadata) return {{}, DocumentError::LimitExceeded};
    if (documentOverhead + textSize + metaSize != bytes.size()) return {{}, DocumentError::Corrupt};
    DocumentDigest hash;
    digest(hash.data(), bytes.data(), bytes.size() - hash.size());
    if (std::memcmp(hash.data(), bytes.data() + bytes.size() - hash.size(), hash.size())) return {{}, DocumentError::Corrupt};
    RichDocument doc;
    doc.version = v2 ? Version::V2 : Version::V1;
    doc.origin = {doc.version, snapshot ? DocumentDigest{} : hash};
    auto metadata = bytes.substr(16 + textSize, metaSize);
    if (snapshot && v2) {
        if (metadata.size() < originSize || (metadata[0] != 1 && metadata[0] != 2)) return {{}, DocumentError::Corrupt};
        doc.origin.version = static_cast<Version>(metadata[0]);
        std::memcpy(doc.origin.digest.data(), metadata.data() + 1, doc.origin.digest.size());
        metadata.remove_prefix(originSize);
    }
    size_t records = 0;
    if (v2) {
        if (metadata.size() < sectionSize || get32(metadata, 8) != metadata.size() - sectionSize)
            return {{}, DocumentError::Corrupt};
        if (get32(metadata, 0) != 1 || get32(metadata, 4) != 1) return {{}, DocumentError::UnsupportedVersion};
        records = get32(metadata, 12);
        metadata.remove_prefix(sectionSize);
    } else if (metadata.substr(0,8) != std::string_view("NOTEX01\0",8) &&
               metadata.substr(0,8) != std::string_view("NOTEX02\0",8) &&
               metadata.substr(0,8) != std::string_view(previousWireMagic,8)) return {{}, DocumentError::UnsupportedVersion};
    if (!decode(std::string(metadata), doc.state, static_cast<Position>(textSize)) ||
        (v2 && records != recordCount(doc.state)) || (!v2 && !fitsV1(doc.state))) return {{}, DocumentError::Corrupt};
    const auto text = bytes.substr(16, textSize);
    const auto error = validate(text, doc.state);
    if (error != DocumentError::Ok) return {{}, error};
    doc.utf8.assign(text);
    return {std::move(doc)};
}
}
