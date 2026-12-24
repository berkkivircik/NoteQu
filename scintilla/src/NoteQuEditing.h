// Copyright (C) 2026 Berk Kivircik. SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "NoteQuPaste.h"
#include "NoteQuTransfer.h"

namespace NoteQu {
struct Destination {
    Format typing;
    ParagraphStyle paragraph, trailing;
    bool startsLine=false, endsLine=false;
    int firstListId=1;
};
struct PasteReceipt {
    Fragment source;
    Destination destination;
    PastePolicy active;
    Position start=0, end=0;
    std::uint64_t revision=0;
    unsigned token=0;
};
inline bool validPolicy(const PastePolicy &p) {
    return p.mode>=PasteMode::Source && p.mode<=PasteMode::Special &&
        p.customFields.characters<=All && p.customFields.paragraphs<=BlockFields;
}
inline Fragment adapt(const Fragment &source, const Destination &dest, const PastePolicy &policy,
                      bool replace, std::string_view bullet) {
    const auto mode=policy.mode;
    const auto custom=mode==PasteMode::Special;
    auto result=(mode==PasteMode::Text || (custom && !(policy.customFields.paragraphs & List)))
        ? materializeLabels(source,bullet) : source;
    auto &s=result.state;
    if (mode==PasteMode::Text || (custom && !policy.customFields.links)) s.links.clear();
    const bool plain=!hasUserFormatting(source.state);
    if (mode==PasteMode::Destination || mode==PasteMode::Text || plain) {
        s.formats={Format{}};
        s.runs.clear();
        if (dest.typing.mask) {
            s.formats.push_back(dest.typing);
            s.runs.push_back({0,static_cast<Position>(result.text.size()),1});
        }
    } else if (custom || mode==PasteMode::NoColors) {
        const unsigned clear=custom ? All & ~policy.customFields.characters : Fore|Back|Highlight;
        for (auto &f : s.formats) f.merge({},clear);
        std::erase_if(s.runs,[&](const Run &r){return !s.formats[r.style].mask;});
    }
    std::map<int,int> identities;
    int nextId=dest.firstListId;
    // Only complete, independent paragraphs get source layout. Keep the
    // surrounding paragraphs when either end is joined to existing text.
    // Erasing a previous paste keeps its first block. InsertString can then
    // propagate that block to every newly inserted paragraph. Explicit
    // defaults clear this inheritance even when only a list was removed.
    const bool resetInherited=replace && dest.startsLine && source.state.blocks.contains(0);
    const auto &text=result.text;
    for (size_t start=0;start<text.size();) {
        const auto end=text.find_first_of("\r\n",start);
        const bool last=end==std::string::npos;
        const auto pos=static_cast<Position>(start);
        const auto sourceBlock=paragraphAt(s,pos);
        auto p=dest.paragraph;
        if (start && last && !dest.endsLine) p=dest.trailing;
        if ((start || (dest.startsLine && source.firstComplete)) &&
            (!last || (dest.endsLine && source.lastComplete)) && mode!=PasteMode::Text && !plain) {
            unsigned fields=custom ? policy.customFields.paragraphs : BlockFields;
            if (mode==PasteMode::Destination) fields=List;
            mergeBlock(p,sourceBlock,fields);
            if (p.kind && (fields&List)) {
                auto &id=identities[p.listId];
                if (!id && nextId<INT32_MAX) id=nextId++;
                if (id) p.listId=id;
                else mergeBlock(p,{},List);
            }
        }
        if (resetInherited || p!=ParagraphStyle{} || sourceBlock!=ParagraphStyle{} || dest.paragraph!=ParagraphStyle{})
            s.blocks[pos]=p;
        if (last) break;
        start=end+1;
        if (text[end]=='\r' && start<text.size() && text[start]=='\n') ++start;
    }
    if ((!dest.endsLine || resetInherited) && !text.empty() && (text.back()=='\n' || text.back()=='\r'))
        s.blocks[static_cast<Position>(text.size())]=dest.trailing;
    return result;
}
} // namespace NoteQu
