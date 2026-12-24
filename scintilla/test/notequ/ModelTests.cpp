// Copyright (C) 2026 Berk Kivircik. SPDX-License-Identifier: GPL-3.0-only
#include "NoteQuFormat.h"
#include <cassert>
#include <iostream>
using namespace NoteQu;
int main() {
    Formatting doc;
    Format a;
    a.mask = Fore|Back|Highlight|Bold|Baseline|Tracking|SmallCaps|Underline|Strike;
    a.fore=31; a.back=17; a.highlight=24; a.bold=true;
    a.baseline=-1; a.tracking=-20; a.underline=true; a.underlineStyle=4;
    a.smallCaps=true; a.strike=true; a.doubleStrike=true;
    doc.apply({0,3,a});
    a.fore=77; a.back=50; a.baseline=1;
    doc.apply({3,6,a});
    doc.applyLink({1,5,"https://example.org/"});
    assert(doc.query(0,6).mixed == (Fore|Back|Baseline));
    doc.checkpoint(1);
    assert(doc.apply({1,5,{},Back|Fore}));
    assert(!doc.apply({1,5,{},Back|Fore}));
    assert(doc.query(1,5).value.back==0 && doc.query(1,5).value.highlight==24);
    assert(doc.query(0,1).value.back==17 && doc.query(5,6).value.back==50);
    assert(doc.linkAt(2) && doc.query(1,5).value.bold);
    ParagraphStyle p; p.kind=3; p.listId=7; p.first=-1200; p.before=200;
    doc.state.blocks[0]=p;
    p.level=1;
    doc.state.blocks[3]=p; doc.state.blocks[5]=p;
    assert(listLabel(doc.state,5)=="1.2.");
    doc.checkpoint(2);
    assert(!fitsV1(doc.state));
    const auto bytes=encode(doc.state);
    State copy;
    assert(decode(bytes,copy,6));
    assert(copy.blocks==doc.state.blocks && copy.links==doc.state.links);
    assert(encode(copy)==bytes);
    for (size_t i=0;i<bytes.size();++i) assert(!decode(bytes.substr(0,i),copy,6));
    assert(!decode(bytes+"!",copy,6));
    doc.restoreHistory(1);
    assert(doc.state.blocks.empty() && doc.query(3,5).value.fore==77);
    doc.restoreHistory(2);
    assert(doc.state.blocks.size()==3);
    doc.erase(1,3);
    assert(doc.state.blocks.size()==2 && doc.state.blocks.contains(2));
    doc.insert(1,4);
    assert(doc.state.blocks.contains(6));
    doc.state.blocks.clear(); doc.apply({0,8,{}}); doc.applyLink({0,8,{}});
    assert(fitsV1(doc.state) && !hasUserFormatting(doc.state));
    assert(decode(encode(doc.state),copy,8) && copy.runs.empty());
    ParagraphStyle detached;
    detached.kind=3; detached.level=1; detached.listId=6; detached.start=3;
    detached.ancestors={2};
    doc.state.blocks.emplace(0,detached);
    assert(decode(encode(doc.state),copy,8) && listLabel(copy,0)=="2.3.");
    doc.state.blocks.emplace(5,detached);
    doc.checkpoint(10);
    doc.insert(2,3);
    doc.checkpointText(11,2,3,false);
    doc.insert(3,2);
    doc.checkpointText(12,3,2,false);
    doc.restoreHistory(11);
    assert(doc.state.blocks.contains(8));
    doc.restoreHistory(12);
    assert(doc.state.blocks.contains(10));
    std::cout << "Rich formatting, undo, blocks and codec checks passed\n";
}
