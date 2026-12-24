// Copyright (C) 2026 Berk Kivircik.
// SPDX-License-Identifier: GPL-3.0-only
// Created for NoteQu; publication date: 2026-10-28.

// NoteQu per-range formatting. Independent of lexer styles and file encoding.
#pragma once
#include <algorithm>
#include <bit>
#include <cstdint>
#include <cstring>
#include <limits>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace NoteQu
{
// Previous release identifiers are read-only compatibility data, not output names.
inline constexpr char previousWireMagic[8] = {78, 80, 80, 80, 82, 79, 49, 0};
inline std::wstring previousBrand() { return {78, 112, 112, 80, 114, 111}; }
inline std::wstring previousSidecarExtension() {
    auto name = previousBrand();
    for (auto &c : name) if (c >= L'A' && c <= L'Z') c = static_cast<wchar_t>(c + L'a' - L'A');
    return L"." + name;
}
inline std::wstring previousClipboardName() { return previousBrand() + L".RichText.v1"; }
using Position = std::int64_t;
enum Field : unsigned
{
    Bold = 1,
    Italic = 2,
    Underline = 4,
    Strike = 8,
    Family = 16,
    Size = 32,
    Fore = 64,
    Back = 128,
    Highlight = 256,
    LegacyAll = 511,
    Baseline = 512,
    Tracking = 1024,
    SmallCaps = 2048,
    All = LegacyAll | Baseline | Tracking | SmallCaps
};
constexpr unsigned HasFormatting = 51016;
constexpr unsigned GetFormat = 51001, ApplyFormat = 51002, GetState = 51003, SetState = 51004;
constexpr unsigned GetLink = 51005, ApplyLink = 51006, GetNextLink = 51007, HasLinks = 51008;
constexpr size_t maxLinkTargetBytes = 8192;
struct Format
{
    unsigned mask = 0;
    bool bold = false, italic = false, underline = false, strike = false;
    std::string family;
    int size = 1300; // hundredths of a point, matching Scintilla fractional font sizes
    std::uint32_t fore = 0, back = 0, highlight = 0;
    int baseline = 0, tracking = 0, underlineStyle = 0;
    bool smallCaps = false, doubleStrike = false;
    bool operator==(const Format &b) const
    {
        return mask == b.mask && bold == b.bold && italic == b.italic && underline == b.underline &&
               strike == b.strike && family == b.family && size == b.size && fore == b.fore &&
               back == b.back && highlight == b.highlight && baseline == b.baseline &&
               tracking == b.tracking && underlineStyle == b.underlineStyle &&
               smallCaps == b.smallCaps && doubleStrike == b.doubleStrike;
    }
    void merge(const Format &b, unsigned fields)
    {
        mask = (mask & ~fields) | (b.mask & fields);
        if (fields & Bold)
            bold = (b.mask & Bold) ? b.bold : false;
        if (fields & Italic)
            italic = (b.mask & Italic) ? b.italic : false;
        if (fields & Underline)
            underline = (b.mask & Underline) ? b.underline : false;
        if (fields & Strike)
            strike = (b.mask & Strike) ? b.strike : false;
        if (fields & Underline)
            underlineStyle = underline ? b.underlineStyle : 0;
        if (fields & Strike)
            doubleStrike = strike && b.doubleStrike;
        if (fields & Baseline)
            baseline = (b.mask & Baseline) ? b.baseline : 0;
        if (fields & Tracking)
            tracking = (b.mask & Tracking) ? b.tracking : 0;
        if (fields & SmallCaps)
            smallCaps = (b.mask & SmallCaps) && b.smallCaps;
        if (fields & Family)
            family = (b.mask & Family) ? b.family : "";
        if (fields & Size)
            size = (b.mask & Size) ? b.size : 1300;
        if (fields & Fore)
            fore = (b.mask & Fore) ? b.fore : 0;
        if (fields & Back)
            back = (b.mask & Back) ? b.back : 0;
        if (fields & Highlight)
            highlight = (b.mask & Highlight) ? b.highlight : 0;
    }
};
struct Run
{
    Position start = 0, end = 0;
    unsigned style = 0;
    bool operator==(const Run &b) const { return start == b.start && end == b.end && style == b.style; }
};
struct Link
{
    Position start = 0, end = 0;
    std::string target;
    bool operator==(const Link &other) const {
        return start == other.start && end == other.end && target == other.target;
    }
};

// Stored as UTF-8 independently of the document encoding. Opening a target
// also requires the application's URL scheme and authority checks.
inline bool validLinkTarget(const std::string &target) noexcept
{
    if (target.empty() || target.size() > maxLinkTargetBytes)
        return false;
    for (size_t i = 0; i < target.size();)
    {
        const auto ch = static_cast<unsigned char>(target[i++]);
        if (ch < 0x20 || ch == 0x7f)
            return false;
        if (ch < 0x80)
            continue;
        if (ch < 0xc2 || ch > 0xf4)
            return false;
        const size_t trailing = ch < 0xe0 ? 1 : (ch < 0xf0 ? 2 : 3);
        if (target.size() - i < trailing)
            return false;
        const auto first = static_cast<unsigned char>(target[i]);
        if ((ch == 0xe0 && first < 0xa0) || (ch == 0xed && first >= 0xa0) ||
            (ch == 0xf0 && first < 0x90) || (ch == 0xf4 && first >= 0x90))
            return false;
        for (size_t n = 0; n < trailing; ++n)
            if ((static_cast<unsigned char>(target[i++]) & 0xc0) != 0x80)
                return false;
    }
    return true;
}
// Paragraph offsets, like run and link endpoints, are document byte offsets.
// Indents and spacing use hundredths of a point, except lineSpacing (percent).
struct ParagraphStyle
{
    int align = 0, left = 0, right = 0, first = 0, before = 0, after = 0;
    int lineSpacing = 100;
    int listId = 0, level = 0, kind = 0, start = 1;
    bool restart = false;
    std::vector<int> ancestors{}; // Parent counters for an excerpt starting inside a nested list.
    bool operator==(const ParagraphStyle &) const = default;
};
using Blocks = std::map<Position, ParagraphStyle>;
struct State
{
    std::vector<Format> formats{Format{}};
    std::vector<Run> runs;
    std::vector<Link> links;
    Blocks blocks;
};
inline bool validFormat(const Format &f) {
    return f.mask<=All && f.family.size()<=256 && f.size>=600 && f.size<=9600 &&
           f.baseline>=-1 && f.baseline<=1 && f.tracking>=-9600 && f.tracking<=9600 &&
           f.underlineStyle>=0 && f.underlineStyle<=4;
}
inline bool hasUserFormatting(const State &s) noexcept
{
    return !s.runs.empty() || !s.links.empty() || !s.blocks.empty();
}
inline bool fitsV1(const State &s) noexcept
{
    if (!s.blocks.empty()) return false;
    for (const auto &r : s.runs) {
        if (r.style >= s.formats.size()) return false;
        const auto &f = s.formats[r.style];
        if ((f.mask & ~LegacyAll) || f.underlineStyle || f.doubleStrike) return false;
    }
    return true;
}
inline ParagraphStyle paragraphAt(const State &s, Position start)
{
    const auto it = s.blocks.find(start);
    return it == s.blocks.end() ? ParagraphStyle{} : it->second;
}
inline bool validParagraph(const ParagraphStyle &v) noexcept;
inline std::string listLabel(const State &s, Position pos);
struct SelectionFormat
{
    Position start = 0, end = 0;
    Format value;
    unsigned mixed = 0;
};
struct Change
{
    Position start = 0, end = 0;
    Format value;
    unsigned fields = All;
};
struct Restore
{
    State state;
    bool undoable = false;
};

// Versioned bounded wire format shared by sidecars and the private clipboard type.
inline std::string encode(const State &s)
{
    const bool rich = !fitsV1(s);
    if (!rich && std::any_of(s.formats.begin(), s.formats.end(), [](const Format &f) {
        return (f.mask & ~LegacyAll) || f.doubleStrike || f.underlineStyle;
    })) {
        // Undo may still reference advanced styles which are no longer in use.
        State compact;
        compact.links = s.links;
        std::vector<unsigned> map(s.formats.size());
        for (auto run : s.runs) {
            if (!run.style || run.style >= map.size()) return {};
            if (!map[run.style]) {
                map[run.style] = static_cast<unsigned>(compact.formats.size());
                compact.formats.push_back(s.formats[run.style]);
            }
            run.style = map[run.style];
            compact.runs.push_back(run);
        }
        return encode(compact);
    }
    std::string out(rich ? "NQSTATE2" : s.links.empty() ? "NOTEX01\0" : "NOTEX02\0", 8);
    auto number = [&](std::uint64_t n)
    {
        for (int i = 0; i < 8; ++i)
            out.push_back(static_cast<char>(n >> (i * 8)));
    };
    number(s.formats.size());
    number(s.runs.size());
    for (const auto &f : s.formats)
    {
        number(f.mask);
        number((f.bold ? 1 : 0) | (f.italic ? 2 : 0) | (f.underline ? 4 : 0) | (f.strike ? 8 : 0));
        number(f.size);
        number(f.fore);
        number(f.back);
        number(f.highlight);
        number(f.family.size());
        out += f.family;
        if (rich) {
            number(f.baseline); number(f.tracking); number(f.underlineStyle);
            number((f.smallCaps ? 1 : 0) | (f.doubleStrike ? 2 : 0));
        }
    }
    for (auto r : s.runs)
    {
        number(r.start);
        number(r.end);
        number(r.style);
    }
    if (rich || !s.links.empty())
    {
        number(s.links.size());
        for (const auto &link : s.links)
        {
            number(link.start);
            number(link.end);
            number(link.target.size());
            out += link.target;
        }
    }
    if (rich) {
        number(s.blocks.size());
        for (const auto &[at, v] : s.blocks) {
            number(at);
            for (int n : {v.align, v.left, v.right, v.first, v.before, v.after, v.lineSpacing,
                          v.listId, v.level, v.kind, v.start, static_cast<int>(v.restart) + 2*static_cast<int>(v.ancestors.size())}) number(n);
            for (int n : v.ancestors) number(n);
        }
    }
    return out;
}
inline bool decode(const std::string &in, State &result, Position length)
{
    const bool rich = in.compare(0, 8, "NQSTATE2", 8) == 0;
    const bool withLinks = rich || in.compare(0, 8, "NOTEX02\0", 8) == 0;
    if (length < 0 || in.size() < 24 || (!withLinks && in.compare(0, 8, std::string("NOTEX01\0", 8)) &&
        in.compare(0, 8, std::string(previousWireMagic, 8))))
        return false;
    size_t p = 8;
    bool ok = true;
    auto number = [&]()
    {
        std::uint64_t n = 0;
        if (p + 8 > in.size())
        {
            ok = false;
            return n;
        }
        for (int i = 0; i < 8; ++i)
            n |= std::uint64_t(static_cast<unsigned char>(in[p++])) << (i * 8);
        return n;
    };
    auto integer = [&]() {
        const auto value = std::bit_cast<std::int64_t>(number());
        if (value < (std::numeric_limits<int>::min)() || value > (std::numeric_limits<int>::max)()) {
            ok = false;
            return 0;
        }
        return static_cast<int>(value);
    };
    auto nf = number(), nr = number();
    if (!nf || nf > 4096 || nr > 1000000 || nf * 56 + nr * 24 > in.size() - 24)
        return false;
    State s;
    s.formats.clear();
    for (size_t i = 0; i < nf; ++i)
    {
        Format f;
        auto mask = number(), flags = number(), size = number(), fore = number(), back = number(),
             highlight = number(), n = number();
        if (!ok || mask > (rich ? All : LegacyAll) || flags > 15 || size < 600 || size > 9600 || fore > 0xffffff ||
            back > 0xffffff || highlight > 0xffffff || n > 256 || n > in.size() - p)
            return false;
        f.mask = static_cast<unsigned>(mask);
        f.bold = flags & 1;
        f.italic = flags & 2;
        f.underline = flags & 4;
        f.strike = flags & 8;
        f.size = static_cast<int>(size);
        f.fore = static_cast<unsigned>(fore);
        f.back = static_cast<unsigned>(back);
        f.highlight = static_cast<unsigned>(highlight);
        f.family = in.substr(p, static_cast<size_t>(n));
        p += static_cast<size_t>(n);
        if (f.family.find('\0') != std::string::npos)
            return false;
        if (rich) {
            f.baseline = integer(); f.tracking = integer(); f.underlineStyle = integer();
            const auto extra = number();
            if (!ok || f.baseline < -1 || f.baseline > 1 || f.tracking < -9600 || f.tracking > 9600 ||
                f.underlineStyle < 0 || f.underlineStyle > 4 || extra > 3) return false;
            f.smallCaps = (extra & 1) != 0;
            f.doubleStrike = (extra & 2) != 0;
        }
        s.formats.push_back(f);
    }
    if (!(s.formats[0] == Format{}))
        return false;
    Position previous = 0;
    for (size_t i = 0; i < nr; ++i)
    {
        auto a = number(), b = number(), id = number();
        if (!ok || a < static_cast<std::uint64_t>(previous) || b <= a ||
            b > static_cast<std::uint64_t>(length) || !id || id >= nf)
            return false;
        s.runs.push_back({static_cast<Position>(a), static_cast<Position>(b), static_cast<unsigned>(id)});
        previous = static_cast<Position>(b);
    }
    if (withLinks)
    {
        const auto count = number();
        if (!ok || (!rich && count == 0) || count > 1000000 || count > (in.size() - p) / 25)
            return false;
        previous = 0;
        for (std::uint64_t i = 0; i < count; ++i)
        {
            const auto start = number(), end = number(), size = number();
            if (!ok || start < static_cast<std::uint64_t>(previous) || end <= start ||
                end > static_cast<std::uint64_t>(length) || size > maxLinkTargetBytes || size > in.size() - p)
                return false;
            auto target = in.substr(p, static_cast<size_t>(size));
            if (!validLinkTarget(target))
                return false;
            p += static_cast<size_t>(size);
            s.links.push_back({static_cast<Position>(start), static_cast<Position>(end), std::move(target)});
            previous = static_cast<Position>(end);
        }
    }
    if (rich) {
        const auto count = number();
        if (!ok || count > 1000000 || count > (in.size() - p) / (13 * 8)) return false;
        previous = -1;
        for (std::uint64_t i=0; i<count; ++i) {
            const auto offset = number();
            ParagraphStyle v;
            v.align = integer(); v.left = integer(); v.right = integer(); v.first = integer();
            v.before = integer(); v.after = integer(); v.lineSpacing = integer();
            v.listId = integer(); v.level = integer(); v.kind = integer(); v.start = integer();
            const auto flags = number();
            if (!ok || flags>17 || offset > static_cast<std::uint64_t>(length) ||
                static_cast<Position>(offset) <= previous) return false;
            v.restart = (flags&1)!=0;
            for (std::uint64_t n=0; n<(flags>>1); ++n) v.ancestors.push_back(integer());
            if (!ok || !validParagraph(v)) return false;
            previous = static_cast<Position>(offset);
            s.blocks.emplace_hint(s.blocks.end(), previous, v);
        }
    }
    if (!ok || p != in.size())
        return false;
    result = std::move(s);
    return true;
}

class Formatting
{
  public:
    State state;
    std::uint64_t revision = 0;
    struct Snapshot
    {
        std::vector<Run> runs;
        std::vector<Link> links;
        Blocks blocks;
        // A same-paragraph edit shifts one suffix. Reference the last complete
        // block snapshot instead of copying thousands of paragraphs per key.
        std::optional<int> blockBase{};
        Position boundary = 0, displacement = 0;
    };
    std::map<int, Snapshot> history;
    const Link *nextLink(Position pos) const noexcept
    {
        const auto i = std::upper_bound(state.links.begin(), state.links.end(), pos,
            [](Position p, const Link &link) { return p < link.end; });
        return i == state.links.end() ? nullptr : &*i;
    }
    const Link *linkAt(Position pos) const noexcept
    {
        const auto *link = nextLink(pos);
        return link && link->start <= pos ? link : nullptr;
    }
    bool applyLink(const Link &change)
    {
        if (change.start < 0 || change.end <= change.start ||
            (!change.target.empty() && !validLinkTarget(change.target)))
            return false;
        std::vector<Link> next;
        for (const auto &link : state.links)
        {
            if (link.end <= change.start || link.start >= change.end)
                next.push_back(link);
            else
            {
                if (link.start < change.start)
                    next.push_back({link.start, change.start, link.target});
                if (change.end < link.end)
                    next.push_back({change.end, link.end, link.target});
            }
        }
        if (!change.target.empty())
        {
            auto at = std::lower_bound(next.begin(), next.end(), change.start,
                [](const Link &link, Position p) { return link.start < p; });
            next.insert(at, change);
        }
        if (next == state.links)
            return false;
        state.links = std::move(next);
        ++revision;
        return true;
    }
    unsigned at(Position pos) const
    {
        auto i = std::upper_bound(state.runs.begin(), state.runs.end(), pos,
                                  [](Position p, const Run &r) { return p < r.start; });
        if (i == state.runs.begin())
            return 0;
        --i;
        return pos < i->end ? i->style : 0;
    }
    unsigned intern(const Format &f)
    {
        auto i = std::find(state.formats.begin(), state.formats.end(), f);
        if (i != state.formats.end())
            return static_cast<unsigned>(i - state.formats.begin());
        state.formats.push_back(f);
        return static_cast<unsigned>(state.formats.size() - 1);
    }
    void normalize()
    {
        std::vector<Run> out;
        for (auto r : state.runs)
        {
            if (r.end <= r.start || !r.style)
                continue;
            if (!out.empty() && out.back().end == r.start && out.back().style == r.style)
                out.back().end = r.end;
            else
                out.push_back(r);
        }
        state.runs = std::move(out);
        ++revision;
    }
    void checkpoint(int action, bool truncate = false)
    {
        if (!hasUserFormatting(state) && history.empty())
            return;
        if (truncate) {
            history.erase(history.upper_bound(action), history.end());
            if (history.contains(action)) return;
        }
        history[action] = {state.runs, state.links, state.blocks};
    }
    void checkpointText(int action, Position pos, Position delta, bool changedLines)
    {
        if (changedLines || state.blocks.empty() || history.empty() || history.rbegin()->first>=action) {
            checkpoint(action);
            return;
        }
        const auto &[key, previous] = *history.rbegin();
        const auto next=state.blocks.upper_bound(pos);
        const Position boundary=next==state.blocks.begin() ? -1 : std::prev(next)->first;
        if (previous.blockBase && previous.boundary!=boundary) {
            checkpoint(action);
            return;
        }
        Snapshot snap{state.runs,state.links,{}};
        snap.blockBase=previous.blockBase.value_or(key);
        snap.boundary=boundary;
        snap.displacement=previous.displacement+delta;
        history.emplace(action,std::move(snap));
    }
    void restoreHistory(int action)
    {
        if (history.empty())
            return;
        auto i = history.upper_bound(action);
        if (i == history.begin())
        {
            state.runs.clear();
            state.links.clear();
            state.blocks.clear();
        }
        else
        {
            --i;
            state.runs = i->second.runs;
            state.links = i->second.links;
            const auto &snapshot=i->second;
            if (!snapshot.blockBase) state.blocks=snapshot.blocks;
            else {
                state.blocks.clear();
                const auto &base=history.at(*snapshot.blockBase).blocks;
                for (const auto &[pos,style] : base)
                    state.blocks.emplace_hint(state.blocks.end(),pos+(pos>snapshot.boundary ? snapshot.displacement : 0),style);
            }
        }
        ++revision;
    }
    void clearHistory() noexcept { history.clear(); }
    bool apply(const Change &c)
    {
        if (c.start < 0 || c.end <= c.start)
            return false;
        std::vector<Position> cuts{c.start, c.end};
        for (auto r : state.runs)
        {
            cuts.push_back(r.start);
            cuts.push_back(r.end);
        }
        std::sort(cuts.begin(), cuts.end());
        cuts.erase(std::unique(cuts.begin(), cuts.end()), cuts.end());
        std::vector<Run> next;
        for (size_t n = 1; n < cuts.size(); ++n)
        {
            auto a = cuts[n - 1], b = cuts[n];
            unsigned id = at(a);
            if (a >= c.start && b <= c.end)
            {
                Format f = state.formats[id];
                f.merge(c.value, c.fields);
                id = intern(f);
            }
            if (id)
                next.push_back({a, b, id});
        }
        auto old = state.runs;
        state.runs = std::move(next);
        normalize();
        if (old == state.runs) { --revision; return false; }
        return true;
    }
    void insert(Position pos, Position count)
    {
        if (count <= 0)
            return;
        if (state.blocks.upper_bound(pos) != state.blocks.end()) {
            for (auto it = state.blocks.end(); it != state.blocks.begin();) {
                --it;
                if (it->first <= pos) break;
                auto node = state.blocks.extract(it++);
                node.key() += count;
                it = state.blocks.insert(std::move(node)).position;
            }
            ++revision;
        }
        // Characters typed at either boundary remain outside the link.
        for (auto &link : state.links)
        {
            if (pos <= link.start)
                link.start += count;
            if (pos < link.end)
                link.end += count;
        }
        if (state.runs.empty())
            return;
        unsigned inherited = at(pos > 0 ? pos - 1 : pos);
        std::vector<Run> next;
        for (auto r : state.runs)
        {
            if (r.end <= pos)
                next.push_back(r);
            else if (r.start >= pos)
                next.push_back({r.start + count, r.end + count, r.style});
            else
            {
                next.push_back({r.start, pos, r.style});
                next.push_back({pos + count, r.end + count, r.style});
            }
        }
        if (inherited)
            next.push_back({pos, pos + count, inherited});
        std::sort(next.begin(), next.end(), [](const Run &a, const Run &b) { return a.start < b.start; });
        state.runs = std::move(next);
        normalize();
    }
    void erase(Position pos, Position count)
    {
        if (count <= 0)
            return;
        if (state.blocks.upper_bound(pos) != state.blocks.end()) {
            state.blocks.erase(state.blocks.upper_bound(pos), state.blocks.upper_bound(pos + count));
            auto it = state.blocks.upper_bound(pos + count);
            while (it != state.blocks.end()) {
                auto node = state.blocks.extract(it++);
                node.key() -= count;
                state.blocks.insert(std::move(node));
            }
            ++revision;
        }
        auto afterDeletion = [pos, count](Position endpoint) {
            return endpoint - std::clamp(endpoint - pos, Position{0}, count);
        };
        for (auto &link : state.links)
        {
            link.start = afterDeletion(link.start);
            link.end = afterDeletion(link.end);
        }
        state.links.erase(std::remove_if(state.links.begin(), state.links.end(),
            [](const Link &link) { return link.start == link.end; }), state.links.end());
        if (state.runs.empty())
            return;
        std::vector<Run> next;
        for (auto r : state.runs)
        {
            if (r.end <= pos)
                next.push_back(r);
            else if (r.start >= pos + count)
                next.push_back({r.start - count, r.end - count, r.style});
            else
            {
                if (r.start < pos)
                    next.push_back({r.start, pos, r.style});
                if (r.end > pos + count)
                    next.push_back({pos, r.end - count, r.style});
            }
        }
        state.runs = std::move(next);
        normalize();
    }
    SelectionFormat query(Position start, Position end) const
    {
        SelectionFormat q;
        q.start = start;
        q.end = end;
        q.value = state.formats[at(start)];
        std::vector<Position> points{start};
        for (auto r : state.runs)
        {
            if (r.start > start && r.start < end)
                points.push_back(r.start);
            if (r.end > start && r.end < end)
                points.push_back(r.end);
        }
        for (auto p : points)
            for (unsigned bit = 1; bit <= All; bit <<= 1)
            {
                Format a, b;
                a.merge(q.value, bit);
                b.merge(state.formats[at(p)], bit);
                if (!(a == b))
                    q.mixed |= bit;
            }
        return q;
    }
};
} // namespace NoteQu

#include "NoteQuBlocks.h"
