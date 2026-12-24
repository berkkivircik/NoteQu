// Copyright (C) 2026 Berk Kivircik. SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "NoteQuCommands.h"
#include "NoteQuTransfer.h"
namespace NoteQu {
template<class Send, class Check>
void testRichCases(Send send, Check check) {
    const auto ptr=[](auto &value) {return reinterpret_cast<intptr_t>(&value);};
    auto state=[&] {State s; send(GetState,0,ptr(s)); return s;};
    send(SCI_SETTEXT,0,reinterpret_cast<intptr_t>("one\ntwo\nthree"));
    send(SCI_SETSELECTION,0,0);
    Restore empty;
    send(SetState,0,ptr(empty));
    send(SCI_EMPTYUNDOBUFFER,0,0);
    BlockChange c{0,8,{},Align|List};
    c.value.align=1; c.value.kind=3; c.value.listId=1;
    check(send(ApplyBlock,0,ptr(c))!=0,"create structural paragraphs");
    check(state().blocks.size()==2 && listLabel(state(),4)=="2.","exclude next paragraph at selection end");
    send(SCI_SETSEL,4,4);
    send(SCI_TAB,0,0);
    check(listLabel(state(),4)=="1.1." && send(SCI_GETLENGTH,0,0)==13,"list tab changes level without a text prefix");
    send(SCI_UNDO,0,0);
    check(listLabel(state(),4)=="2.","undo paragraph edit");
    send(SCI_REDO,0,0);
    check(listLabel(state(),4)=="1.1.","redo paragraph edit");
    send(SCI_SETEOLMODE,SC_EOL_LF,0);
    send(SCI_SETSEL,6,6); send(SCI_NEWLINE,0,0);
    check(listLabel(state(),7)=="1.2.","Enter continues formatting and numbering");
    send(SCI_UNDO,0,0);
    check(state().blocks.size()==2 && send(SCI_GETLENGTH,0,0)==13,"paragraph split undoes with text");
    send(SCI_SETSEL,0,3);
    check(execute(send,Action::Superscript) && !fitsV1(state()),"superscript command");
    check(execute(send,Action::UnderlineWave) && execute(send,Action::Tracking,150),"underline and spacing");
    check(execute(send,Action::ResetCustom,0,{Tracking|Baseline,0,false}),"custom reset");
    SelectionFormat query{0,3,{},0};
    send(GetFormat,0,ptr(query));
    check(query.value.mask==Underline && query.value.underlineStyle==4,"other fields remain");
    send(SCI_UNDO,0,0); send(GetFormat,0,ptr(query));
    check(query.value.tracking==150 && query.value.baseline==1,"custom reset single undo");
    Fragment clip{"test",{},true,true};
    Format pasted;
    pasted.mask=Bold|Back; pasted.bold=true; pasted.back=0xccbb;
    clip.state.formats.push_back(pasted);
    clip.state.runs.push_back({0,4,1});
    clip.state.links.push_back({0,4,"https://example.org/"});
    send(SCI_SETSEL,3,0);
    PastePolicy options{PasteMode::NoColors};
    send(SetPastePolicy,0,ptr(options));
    check(send(InsertFragment,0,ptr(clip)) && send(GetLastPaste,0,0),"receipt on replacement");
    send(GetFormat,0,ptr(query));
    check(query.value.mask==Bold && state().links.size()==1,"paste without colors");
    options.mode=PasteMode::Source;
    check(send(ReapplyPaste,0,ptr(options))!=0,"restore captured source");
    send(GetFormat,0,ptr(query));
    check(query.value.mask==(Bold|Back),"source background restored");
    Fields reset{Back,0,false};
    check(send(ResetPaste,0,ptr(reset))!=0,"reset receipt background");
    send(GetFormat,0,ptr(query));
    check(query.value.mask==Bold && state().links.size()==1,"receipt reset keeps link");
    send(SCI_UNDO,0,0);
    send(GetFormat,0,ptr(query));
    check(query.value.mask==(Bold|Back) && !send(GetLastPaste,0,0),"reset undo invalidates receipt");
    send(SCI_UNDO,0,0); send(SCI_UNDO,0,0);
    check(send(SCI_GETLENGTH,0,0)==13 && state().links.empty(),"replacement undo");
    send(SCI_SETSEL,0,3);
    options.mode=PasteMode::Destination;
    send(SetPastePolicy,0,ptr(options));
    check(send(InsertFragment,0,ptr(clip))!=0,"destination before replace");
    send(GetFormat,0,ptr(query));
    check(query.value.tracking==150 && query.value.baseline==1 && !query.value.bold && state().links.size()==1,"match all destination visuals and retain source URL");
    send(SCI_SETSEL,0,4);
    send(SCI_SETSEL,4,4);
    check(!send(GetLastPaste,0,0),"same caret changed selection invalidates receipt");
    send(SCI_UNDO,0,0);
    send(SCI_SETREADONLY,1,0);
    c.value.align=3;
    check(!send(ApplyBlock,0,ptr(c)) && state().blocks.at(0).align==1,"read only paragraph protection");
    send(SCI_SETREADONLY,0,0);
    options={}; send(SetPastePolicy,0,ptr(options));
    send(SCI_SETTEXT,0,reinterpret_cast<intptr_t>("Axxx\nYYYb"));
    send(SetState,0,ptr(empty));
    BlockChange left{0,0,{},Align}; left.value.align=1;
    BlockChange right{5,5,{},Align}; right.value.align=2;
    send(ApplyBlock,0,ptr(left)); send(ApplyBlock,0,ptr(right));
    send(SCI_SETSEL,1,8);
    Fragment partial{"t\n",{},false,true};
    send(InsertFragment,0,ptr(partial));
    check(paragraphAt(state(),0).align==1 && paragraphAt(state(),3).align==2,"terminal separator preserves suffix paragraph");
    send(SCI_UNDO,0,0);
    check(paragraphAt(state(),5).align==2,"restore original suffix");
    auto contents=[&] {
        std::string value(static_cast<size_t>(send(SCI_GETLENGTH,0,0))+1,'\0');
        send(SCI_GETTEXT,value.size(),reinterpret_cast<intptr_t>(value.data()));
        value.pop_back();
        return value;
    };
    ParagraphStyle item;
    item.listId=1; item.kind=2;
    for (const bool multiple : {false,true}) {
        for (const auto mode : {PasteMode::Text,PasteMode::Special}) {
            send(SCI_SETTEXT,0,reinterpret_cast<intptr_t>(""));
            send(SetState,0,ptr(empty));
            send(SCI_EMPTYUNDOBUFFER,0,0);
            Fragment list{multiple ? "A\nB" : "A",{},true,true};
            list.state.blocks[0]=item;
            if (multiple) list.state.blocks[2]=item;
            check(send(InsertFragment,0,ptr(list)) && state().blocks==list.state.blocks,"paste list-only source");
            PastePolicy filtered{mode,{All,ParagraphFields,true}};
            const auto expected=multiple ? "1. A\n2. B" : "1. A";
            check(send(ReapplyPaste,0,ptr(filtered)) && contents()==expected && state().blocks.empty(),
                "reapply materializes each label once and clears inherited lists");
            send(SCI_UNDO,0,0);
            check(contents()==list.text && state().blocks==list.state.blocks,"undo restores structural list");
            send(SCI_REDO,0,0);
            check(contents()==expected && state().blocks.empty(),"redo restores literal list");
        }
    }
    send(SCI_SETTEXT,0,reinterpret_cast<intptr_t>("tail"));
    send(SetState,0,ptr(empty));
    send(ApplyBlock,0,ptr(left));
    send(SCI_SETSEL,0,0);
    Fragment beforeSuffix{"A\n",{},true,true};
    beforeSuffix.state.blocks[0]=item;
    PastePolicy literal{PasteMode::Text};
    check(send(InsertFragment,0,ptr(beforeSuffix)) && send(ReapplyPaste,0,ptr(literal)) &&
        contents()=="1. A\ntail" && paragraphAt(state(),5).align==1 && !paragraphAt(state(),5).kind,
        "list reapply preserves the suffix block");

#ifdef _WIN32
    const auto previousCharset=send(SCI_STYLEGETCHARACTERSET,STYLE_DEFAULT,0);
    send(SCI_STYLESETCHARACTERSET,STYLE_DEFAULT,SC_CHARSET_ANSI);
    send(SCI_SETCODEPAGE,0,0);
    send(SCI_SETTEXT,0,reinterpret_cast<intptr_t>(""));
    send(SetState,0,ptr(empty));
    Fragment ansi{"A\nB",{},true,true};
    item.kind=1;
    ansi.state.blocks[0]=item;
    item.level=1; ansi.state.blocks[2]=item;
    ansi.state.links={{2,3,"https://example.org/"}};
    ansi.state.formats.push_back(pasted);
    ansi.state.runs={{2,3,1}};
    PastePolicy noList{PasteMode::Special,{All,ParagraphFields,true}};
    send(SetPastePolicy,0,ptr(noList));
    const auto cp1252="\x95 A\n  \x95 B";
    check(send(InsertFragment,0,ptr(ansi)) && contents()==cp1252 &&
        state().links.at(0).start==8 && state().runs.at(0).start==8,
        "ANSI paste special uses single-byte bullets before mapping styles and links");
    options={}; send(SetPastePolicy,0,ptr(options));
    check(send(ReapplyPaste,0,ptr(options)) && contents()==ansi.text &&
        send(ReapplyPaste,0,ptr(literal)) && contents()==cp1252 && state().blocks.empty() && state().links.empty(),
        "ANSI reapply source to text retains document encoding");
    send(SCI_SETCODEPAGE,SC_CP_UTF8,0);
    send(SCI_STYLESETCHARACTERSET,STYLE_DEFAULT,previousCharset);
#endif
    // CR and LF can form one hard break without changing the line count.
    Restore edges;
    edges.state.blocks[0].align=1;
    edges.state.blocks[2].align=2;
    send(SCI_SETTEXT,0,reinterpret_cast<intptr_t>("a\rb"));
    check(send(SetState,0,ptr(edges))!=0,"restore lone CR paragraphs");
    send(SCI_EMPTYUNDOBUFFER,0,0);
    auto followsSecond=[&](Position key) {
        const auto blocks=state().blocks;
        return blocks.size()==2 && blocks.contains(key) && blocks.at(key).align==2 &&
            send(SCI_POSITIONFROMLINE,1,0)==key;
    };
    send(SCI_INSERTTEXT,2,reinterpret_cast<intptr_t>("\n"));
    check(followsSecond(3),"forming CRLF moves following paragraph");
    send(SCI_UNDO,0,0);
    check(followsSecond(2),"undo forming CRLF");
    send(SCI_REDO,0,0);
    check(followsSecond(3),"redo forming CRLF");
    send(SCI_DELETERANGE,2,1);
    check(followsSecond(2),"deleting LF from CRLF preserves following paragraph");
    send(SCI_UNDO,0,0);
    check(followsSecond(3),"undo removing LF");
    send(SCI_REDO,0,0);
    check(followsSecond(2),"redo removing LF");

    send(SCI_SETTEXT,0,reinterpret_cast<intptr_t>("a\rb\nc"));
    edges.state.blocks[4].align=3;
    check(send(SetState,0,ptr(edges))!=0,"restore split CR and LF");
    send(SCI_DELETERANGE,2,1);
    check(!state().blocks.contains(2) && paragraphAt(state(),3).align==3,
          "joining CR and LF removes the absorbed paragraph");

    send(SCI_SETTEXT,0,reinterpret_cast<intptr_t>("a\nb"));
    send(SetState,0,ptr(empty));
    Change boldEdge{0,1,{},Bold};
    boldEdge.value.mask=Bold;
    boldEdge.value.bold=true;
    send(ApplyFormat,0,ptr(boldEdge));
    send(SCI_INSERTTEXT,1,reinterpret_cast<intptr_t>("\r"));
    check(state().runs.size()==1 && state().runs[0].end!=2,"CRLF does not split a styled run");

    send(SCI_SETTEXT,0,reinterpret_cast<intptr_t>("\xc4\xb0zmir\r\n"));
    send(SetState,0,ptr(empty));
    send(SCI_EMPTYUNDOBUFFER,0,0);
    boldEdge.start=1; boldEdge.end=2;
    check(!send(ApplyFormat,0,ptr(boldEdge)) && !send(SCI_CANUNDO,0,0),"reject partial UTF-8 character change");
    Restore invalidEdge;
    invalidEdge.state.formats.push_back(boldEdge.value);
    invalidEdge.state.runs={{0,1,1}};
    check(!send(SetState,0,ptr(invalidEdge)) && state().runs.empty(),"reject partial UTF-8 character restore");
    invalidEdge.state.runs={{0,7,1}};
    check(!send(SetState,0,ptr(invalidEdge)) && state().runs.empty(),"reject partial CRLF restore");
    invalidEdge.state.runs={{0,8,1}};
    check(send(SetState,0,ptr(invalidEdge))!=0 && state().runs.size()==1,"accept complete multibyte and CRLF boundaries");
    send(SCI_SETTEXT,0,reinterpret_cast<intptr_t>(""));
    send(SetState,0,ptr(empty));
    send(SCI_EMPTYUNDOBUFFER,0,0);
}
}
