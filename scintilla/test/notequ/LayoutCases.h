// Copyright (C) 2026 Berk Kivircik.
// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <cstdlib>
#include <string>
#include "NoteQuFormat.h"
#include "Scintilla.h"

namespace NoteQu::Tests {
// Use a fresh native editor. The client supplies the native message dispatcher
// and assertion reporter so both hosts exercise the actual view.
template <class Send, class Check>
void LayoutCases(Send send, Check check) {
    send(SCI_SETCODEPAGE, SC_CP_UTF8, 0);
    send(SCI_SETWRAPMODE, SC_WRAP_NONE, 0);
    send(SCI_STYLESETSIZE, STYLE_DEFAULT, 16);
    send(SCI_STYLECLEARALL, 0, 0);
    auto set = [&](const std::string &source, const State &state = {}) {
        send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>(source.c_str()));
        const Restore value{state};
        send(SetState, 0, reinterpret_cast<intptr_t>(&value));
        send(SCI_GOTOPOS, 0, 0);
    };
    auto unchanged = [&](const std::string &source) {
        std::string text(source.size() + 1, 0);
        send(SCI_GETTEXT, text.size(), reinterpret_cast<intptr_t>(text.data()));
        text.pop_back();
        return text == source && send(SCI_GETLENGTH, 0, 0) == static_cast<intptr_t>(source.size());
    };
    auto x = [&](int pos) { return send(SCI_POINTXFROMPOSITION, 0, pos); };
    auto y = [&](int pos) { return send(SCI_POINTYFROMPOSITION, 0, pos); };
    auto roundTrip = [&](int pos) { return send(SCI_POSITIONFROMPOINT, x(pos), y(pos) + 1) == pos; };

    const std::string water = "H2O H\xe2\x82\x82O";
    set(water);
    const auto normal = x(2) - x(1);
    State s;
    s.formats.emplace_back().mask = Baseline;
    s.runs.push_back({1, 2, 1});
    for (const int script : {-1, 1}) {
        s.formats[1].baseline = script;
        set(water, s);
        check(x(2) - x(1) < normal && roundTrip(1) && roundTrip(2) && unchanged(water),
              "baseline_scripts");
    }
    const std::string word = "i\xc4\xb0\xc4\xb1I Stra\xc3\x9f" "e e\xcc\x81";
    set(word);
    const auto initial = x(1) - x(0);
    s.formats[1] = {};
    s.formats[1].mask = SmallCaps;
    s.formats[1].smallCaps = true;
    s.runs[0] = {0, static_cast<Position>(word.size()), 1};
    set(word, s);
    check(unchanged(word) && x(1) - x(0) != initial && roundTrip(1) && roundTrip(3) && roundTrip(5) &&
          roundTrip(11) && roundTrip(13), "small_caps_tr");
    const auto caps = x(6);
    s.formats[1].mask |= Tracking;
    s.formats[1].tracking = 300;
    set(word, s);
    check(x(6) >= caps + 11 && roundTrip(5) && x(16) == x(18), "tracking_clusters");

    const std::string text = "abc\nxyz";
    set(text);
    const auto left = x(0);
    const auto height = y(4);
    State blocks;
    auto &para = blocks.blocks[0];
    para.align = 1;
    set(text, blocks);
    const auto center = x(0);
    check(center > left && roundTrip(0) && roundTrip(2) && unchanged(text), "center_only_no_runs");
    para.align = 2;
    set(text, blocks);
    check(x(0) > center && std::abs(x(0) + left - 2 * center) <= 1 && roundTrip(1), "right_align");
    para = {};
    para.lineSpacing = 150;
    para.before = para.after = 600;
    set(text, blocks);
    check(y(4) >= height * 3 / 2 + 11 && roundTrip(4), "paragraph_spacing");
    const std::string list = "a\nb\nc";
    para = {};
    para.kind = 3;
    para.listId = 1;
    blocks.blocks[2] = para;
    blocks.blocks[2].level = 1;
    blocks.blocks[2].start = 9;
    blocks.blocks[2].restart = true;
    blocks.blocks[4] = blocks.blocks[2];
    blocks.blocks[4].restart = false;
    set(list, blocks);
    check(x(4) > x(2) && x(2) > x(0) && x(0) > left && unchanged(list) &&
          roundTrip(2) && roundTrip(4), "nested_9_to_10");
}
}
