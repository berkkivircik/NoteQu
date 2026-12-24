// Copyright (C) 2026 Berk Kivircik. SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "NoteQuDocumentCodec.h"
#include "NoteQuSavePolicy.h"

namespace NoteQu {
template<class Check>
void storageCases(Check check, DigestFunction digest) {
    // Golden trailers computed independently from the little-endian schema.
    auto trailer = [](const std::string &bytes) {
        if (bytes.size() < 32) return std::string{};
        const char *hex = "0123456789abcdef";
        std::string result;
        for (unsigned char c : bytes.substr(bytes.size()-32)) {
            result += hex[c >> 4];
            result += hex[c & 15];
        }
        return result;
    };
    RichDocument doc;
    doc.utf8 = "\xc4\xb0zmir \xf0\x9f\x91\xa9\xe2\x80\x8d\xf0\x9f\x92\xbb e\xcc\x81\r\nHeading\r\n\r\nSection\r\n";
    Format title;
    title.mask = Bold | Back | Highlight;
    title.bold = true;
    title.back = 0x345678;
    title.highlight = 0xffdd11;
    doc.state.formats.push_back(title);
    doc.state.runs = {{0, 6, 1}, {24, 31, 1}};
    doc.state.links = {{0, 6, "https://example.test/izmir"}};
    ParagraphStyle style;
    style.kind = 3; style.listId = 5; style.restart = true; style.start = 2; style.first = -800; style.left = 1600;
    doc.state.blocks[24] = style;
    doc.state.blocks[33].align = 1;
    doc.state.blocks[35] = style;
    doc.state.blocks[44].after = 140;
    auto packed = encodeDocument(doc, digest);
    check(packed && packed.value.starts_with("NOTEQUD2"), "encode_shared_v2");
    check(trailer(packed.value) == "710614b713a2991c2c8f1474615abfb788e838219f186da2690385c08703c3a9", "golden_full_v2");
    auto restored = decodeDocument(packed.value, digest);
    check(restored && restored.value.version == Version::V2 && restored.value.utf8 == doc.utf8 &&
          restored.value.state.formats == doc.state.formats && restored.value.state.runs == doc.state.runs &&
          restored.value.state.links == doc.state.links && restored.value.state.blocks == doc.state.blocks,
          "decode_shared_v2");
    check(encodeDocument(restored.value, digest).value == packed.value, "deterministic_v2");
    auto signedCorruption = [&](size_t offset, char value) {
        auto bytes = packed.value;
        bytes.at(offset) = value;
        DocumentDigest hash;
        digest(hash.data(), bytes.data(), bytes.size() - hash.size());
        std::memcpy(bytes.data() + bytes.size() - hash.size(), hash.data(), hash.size());
        return !decodeDocument(bytes, digest);
    };
    const size_t section = 16 + doc.utf8.size();
    check(signedCorruption(section, 9), "unknown_section_type");
    check(signedCorruption(section + 4, 7), "unknown_section_version");
    check(signedCorruption(section + 8, 0), "invalid_section_size");
    check(signedCorruption(section + 12, 1), "invalid_section_count");
    check(signedCorruption(section + 16 + 8, 0), "invalid_format_count");
    check(signedCorruption(11, 24), "oversized_text");
    check(signedCorruption(15, 8), "oversized_metadata");
    check(signedCorruption(16, '\xc0'), "invalid_utf8_with_valid_digest");
    doc.origin = {Version::V1, restored.value.origin.digest};
    auto snapshot = encodeDocument(doc, digest, true);
    auto recovery = decodeDocument(snapshot.value, digest, true);
    check(snapshot && recovery && recovery.value.origin == doc.origin &&
          recovery.value.state.blocks == doc.state.blocks && !decodeDocument(snapshot.value, digest),
          "private_recovery_retains_original_version");
    auto damaged = packed.value;
    damaged[7] = '9';
    check(decodeDocument(damaged, digest).error == DocumentError::UnsupportedVersion, "future_document");
    damaged[7] = '2'; damaged[16] ^= 1;
    check(!decodeDocument(damaged, digest), "corrupt_document");
    check(!decodeDocument(packed.value.substr(0, packed.value.size()-1), digest), "truncated_document");
    auto invalid = doc;
    invalid.state.blocks[23] = style;
    check(!encodeDocument(invalid, digest), "block_inside_crlf");
    invalid = doc; invalid.state.runs[0].end = 23;
    check(!encodeDocument(invalid, digest), "run_inside_crlf");
    invalid = doc; invalid.state.links[0].start = 1;
    check(!encodeDocument(invalid, digest), "link_inside_utf8");
    invalid = doc; invalid.utf8[0] = '\xc0';
    check(!encodeDocument(invalid, digest), "invalid_utf8");
    doc.version = Version::V1;
    check(!encodeDocument(doc, digest), "never_drop_v2_fields");
    doc.state.blocks.clear();
    packed = encodeDocument(doc, digest);
    check(packed && packed.value.starts_with("NOTEQUD1") && decodeDocument(packed.value, digest).value.state.links == doc.state.links,
          "legacy_windows_v1");
    check(trailer(packed.value) == "43bd3461da32f40ff539d381c0734631979c66c3e19b8a9c8168868207b8116c", "golden_v1");
    doc.version = Version::V2;
    doc.state.links.clear();
    check(trailer(encodeDocument(doc, digest).value) == "0022ba00ac1e61126a2a9623753ae3a3bcd853886f35db7d3d00f0483e91383a",
          "golden_format_only_v2");
    auto empty = encodeDocument({}, digest);
    check(trailer(empty.value) == "f88c5f046c6958a12c796b3867a97ce8c3b958dc61d468642f9d249462cdc23b", "golden_empty_v2");
    check(empty && decodeDocument(empty.value, digest) && decodeDocument(empty.value, digest).value.utf8.empty(), "empty_v2");

    using enum SaveDecision;
    using enum PathKind;
    using enum SaveOperation;
    const struct { SaveRequest request; SaveDecision expected; } cases[] = {
        {{Untitled, Save}, NewNative}, {{Untitled, SaveAs, false, false}, SavePlain},
        {{Plain, Save}, SavePlain}, {{Plain, Save, true}, OfferNativeAs},
        {{Plain, SaveAs, true, true}, NewNative}, {{Plain, Copy, true, false}, ExportPlain},
        {{NativeV1, Save}, KeepV1}, {{NativeV1, Save, true, true, false}, ConfirmUpgrade},
        {{NativeV1, Save, true, true, false, true}, SaveV2},
        {{NativeV1, Recovery, true, true, false}, SaveV2},
        {{NativeV2, Save}, SaveV2}, {{NativeV2, SaveAs, false, false}, ExportPlain},
        {{NativeV2, Save, false, true, true, false, true}, Stop},
    };
    for (auto &test : cases) check(decideSave(test.request) == test.expected, "save policy");
}
}
