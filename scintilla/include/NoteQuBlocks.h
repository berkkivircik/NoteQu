// Copyright (C) 2026 Berk Kivircik. SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <array>
#include "NoteQuFormat.h"

namespace NoteQu {
inline bool validParagraph(const ParagraphStyle &v) noexcept {
    return v.align >= 0 && v.align <= 3 && v.left >= 0 && v.left <= 144000 &&
        v.right >= 0 && v.right <= 144000 && v.first >= -144000 && v.first <= 144000 &&
        v.before >= 0 && v.before <= 144000 && v.after >= 0 && v.after <= 144000 &&
        v.lineSpacing >= 25 && v.lineSpacing <= 1000 && v.listId >= 0 &&
        v.level >= 0 && v.level < 9 && v.kind >= 0 && v.kind <= 7 &&
        v.ancestors.size()<=static_cast<size_t>(v.level) &&
        std::all_of(v.ancestors.begin(),v.ancestors.end(),[](int n){return n>=1 && n<=2000000;}) &&
        (v.kind == 0) == (v.listId == 0) && v.start >= 1 && v.start <= 1000000;
}

inline std::string ordinal(int value, int kind) {
    if (kind == 4 || kind == 5) {
        std::string result;
        while (value > 0) {
            --value;
            result.insert(result.begin(), static_cast<char>((kind == 4 ? 'a' : 'A') + value % 26));
            value /= 26;
        }
        return result;
    }
    if ((kind == 6 || kind == 7) && value < 4000) {
        static constexpr int values[]{1000,900,500,400,100,90,50,40,10,9,5,4,1};
        static constexpr const char *letters[]{"M","CM","D","CD","C","XC","L","XL","X","IX","V","IV","I"};
        std::string result;
        for (size_t i=0; i<std::size(values); ++i) {
            while (value >= values[i]) {
                result += letters[i];
                value -= values[i];
            }
        }
        if (kind == 6) for (auto &c : result) c += 'a'-'A';
        return result;
    }
    return std::to_string(value);
}

struct ListSequence {
    std::array<int,9> counter{};
    std::string next(const ParagraphStyle &item) {
        if (item.kind == 0 || item.level < 0 || item.level > 8) return {};
        for (size_t i=0; i<item.ancestors.size() && i<counter.size(); ++i)
            if (!counter[i]) counter[i]=item.ancestors[i];
        auto &n = counter[item.level];
        if (!n || item.restart) n = item.start;
        else ++n;
        std::fill(counter.begin()+item.level+1, counter.end(), 0);
        if (item.kind == 1) return "\xe2\x80\xa2";
        std::string result;
        if (item.kind == 3) {
            for (int i = 0; i < item.level; ++i)
                result += std::to_string(counter[i] ? counter[i] : 1) + ".";
        }
        return result + ordinal(n, item.kind) + ".";
    }
};
inline std::string listLabel(const State &s, Position pos) {
    const auto target = s.blocks.find(pos);
    if (target==s.blocks.end() || !target->second.kind) return {};
    ListSequence sequence;
    for (auto it = s.blocks.begin(); it != target; ++it)
        if (it->second.listId == target->second.listId) sequence.next(it->second);
    return sequence.next(target->second);
}

enum BlockField : unsigned {
    Align = 1, LeftIndent = 2, RightIndent = 4, FirstIndent = 8,
    SpaceBefore = 16, SpaceAfter = 32, LineSpacing = 64, List = 128,
    ParagraphFields = 127, BlockFields = 255
};
inline void mergeBlock(ParagraphStyle &p, const ParagraphStyle &v, unsigned fields) {
    if (fields & Align) p.align = v.align;
    if (fields & LeftIndent) p.left = v.left;
    if (fields & RightIndent) p.right = v.right;
    if (fields & FirstIndent) p.first = v.first;
    if (fields & SpaceBefore) p.before = v.before;
    if (fields & SpaceAfter) p.after = v.after;
    if (fields & LineSpacing) p.lineSpacing = v.lineSpacing;
    if (fields & List) {
        p.listId = v.listId; p.level = v.level; p.kind = v.kind;
        p.start = v.start; p.restart = v.restart; p.ancestors = v.ancestors;
    }
}
struct BlockChange {
    Position start = 0, end = 0;
    ParagraphStyle value;
    unsigned fields = 0;
    int levelDelta = 0;
};
constexpr unsigned GetBlock = 51009, ApplyBlock = 51010;
} // namespace NoteQu
