// Copyright (C) 2026 Berk Kivircik. SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "NoteQuDocumentCodec.h"
#include "NoteQuBlocks.h"
#include "Scintilla.h"
#include "../../../PowerEditor/src/json/json.hpp"

namespace NoteQu::Exchange {
inline RichDocument fixture(bool edited) {
    RichDocument note;
    note.utf8 = "\xc4\xb0zmir \xf0\x9f\x91\xa9\xe2\x80\x8d\xf0\x9f\x92\xbb e\xcc\x81\r\nH2O\r\nScope";
    if (edited) note.utf8 += "\r\nInserted";
    note.utf8 += "\r\nTail\r\n\r\n";
    auto &s = note.state;
    Format title;
    title.mask = Bold | Family | Size | Fore | Back | Highlight | Tracking | SmallCaps | Underline;
    title.bold = true;
    title.family = "Arial";
    title.size = 1825;
    title.fore = 0x250055;
    title.back = 0x776655;
    title.highlight = 0x0055ff;
    title.tracking = 125;
    title.smallCaps = true;
    title.underline = true;
    title.underlineStyle = 4;
    Format sub;
    sub.mask = Baseline;
    sub.baseline = -1;
    Format struck;
    struck.mask = Strike;
    struck.doubleStrike = struck.strike = true;
    s.formats = {Format{}, title, sub, struck};
    const Position tail = edited ? 46 : 36;
    s.runs = {{0,22,1}, {25,26,2}, {tail,tail+4,3}};
    s.links = {{29,34,"https://example.test/scope"}};
    s.blocks[0].align = 1;
    ParagraphStyle item;
    item.kind = 3; item.listId = 41; item.first = -900; item.left = 1800;
    item.lineSpacing = 125; item.start = 2; item.restart = true;
    s.blocks[24] = item;
    item.level = 1; item.left = 3600; item.start = 3;
    s.blocks[29] = item;
    item.restart = false;
    if (edited) s.blocks[36] = item;
    s.blocks[tail] = item;
    s.blocks[tail+6].before = 200;
    s.blocks[tail+8].after = 150;
    return note;
}
inline bool matches(const RichDocument &actual, bool edited) {
    const auto expected = fixture(edited);
    return actual.version == Version::V2 && expected.utf8 == actual.utf8 &&
        expected.state.formats == actual.state.formats && expected.state.runs == actual.state.runs &&
        expected.state.blocks == actual.state.blocks && expected.state.links == actual.state.links &&
        listLabel(actual.state, 29) == "2.3." && listLabel(actual.state, 36) == "2.4." &&
        (!edited || listLabel(actual.state, 46) == "2.5.");
}

template<class SendMessageToView>
bool exercise(SendMessageToView send, bool edit, bool alreadyEdited) {
    auto check = [&](bool edited) {
        RichDocument note;
        const auto length = static_cast<size_t>(send(SCI_GETLENGTH, 0, 0));
        if (length > 64) return false;
        const auto ptr = reinterpret_cast<const char *>(send(SCI_GETCHARACTERPOINTER, 0, 0));
        if (!ptr || !send(GetState, 0, reinterpret_cast<intptr_t>(&note.state))) return false;
        note.utf8.assign(ptr, length);
        return matches(note, edited);
    };
    if (!check(alreadyEdited)) return false;
    // Insert into the second-level list at the end of "Scope". The editor
    // must inherit the list, leave the hyperlink intact and renumber "Tail".
    if (edit) {
        send(SCI_INSERTTEXT, 34, reinterpret_cast<intptr_t>("\r\nInserted"));
        if (!check(true)) return false;
        send(SCI_UNDO, 0, 0);
        if (!check(false)) return false;
        send(SCI_REDO, 0, 0);
        return check(true);
    }
    send(SCI_INSERTTEXT, 0, reinterpret_cast<intptr_t>("!"));
    send(SCI_UNDO, 0, 0);
    return check(alreadyEdited);
}

inline std::string manifest(const RichDocument &note) {
    using Json = nlohmann::json;
    Json result = {{"version", static_cast<int>(note.version)}, {"text", note.utf8},
                   {"formats", Json::array()}, {"runs", Json::array()},
                   {"blocks", Json::array()}, {"links", Json::array()}};
    const auto &s = note.state;
    for (const auto &f : s.formats)
        result["formats"].push_back({{"mask", f.mask}, {"bold", f.bold}, {"italic", f.italic},
            {"underline", f.underline}, {"strike", f.strike}, {"family", f.family}, {"size", f.size},
            {"fore", f.fore}, {"back", f.back}, {"highlight", f.highlight}, {"baseline", f.baseline},
            {"tracking", f.tracking}, {"underlineStyle", f.underlineStyle}, {"smallCaps", f.smallCaps},
            {"doubleStrike", f.doubleStrike}});
    for (const auto &r : s.runs)
        result["runs"].push_back({{"start",r.start},{"end",r.end},{"style",r.style}});
    for (const auto &link : s.links)
        result["links"].push_back({{"start",link.start},{"end",link.end},{"target",link.target}});
    for (const auto &[offset, p] : s.blocks)
        result["blocks"].push_back({{"offset",offset},{"align",p.align},{"left",p.left},{"right",p.right},
            {"first",p.first},{"before",p.before},{"after",p.after},{"lineSpacing",p.lineSpacing},
            {"listId",p.listId},{"level",p.level},{"kind",p.kind},{"start",p.start},{"restart",p.restart},
            {"label",listLabel(s,offset)}});
    return result.dump();
}
}
