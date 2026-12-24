// Copyright (C) 2026 Berk Kivircik. SPDX-License-Identifier: GPL-3.0-only
// Behavioral regression tests, added 2026-11-01.
#include "NoteQuRTF.h"
static NSData *Sample();
@implementation NXApp (ParityTests)
- (void)parityTests {
    if(self.secondaryVisible)[self closeSecondary:nil];NXDocument *doc=[self newDocument:nil];ScintillaView *view=doc.editor;
    for(NSArray *entry in @[@[@"• first",@"• first\n• "],@[@"- first",@"- first\n- "],@[@"* first",@"* first\n* "],@[@"  9. café",@"  9. café\n  10. "],@[@"99. item",@"99. item\n100. "],@[@"  • ",@"  "],@[@"1. \t",@""],@[@"  text",@"  text\n  "]]) {
        SetText(view,[entry[0] dataUsingEncoding:NSUTF8StringEncoding]);Send(view,SCI_SETEOLMODE,SC_EOL_LF);Send(view,SCI_GOTOPOS,Send(view,SCI_GETLENGTH));
        NSEvent *event=[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil characters:@"\r" charactersIgnoringModifiers:@"\r" isARepeat:NO keyCode:36];
        [[view content] keyDown:event];Check([view.string isEqual:entry[1]],"Return continues or exits a typed list through native key handling");
        Send(view,SCI_UNDO);Check([view.string isEqual:entry[0]],"Return and list prefix undo together");Send(view,SCI_REDO);Check([view.string isEqual:entry[1]],"redo list continuation");
    }
    for(NSNumber *mode in @[@(SC_EOL_CRLF),@(SC_EOL_CR)]){SetText(view,[@"1. abc" dataUsingEncoding:NSUTF8StringEncoding]);Send(view,SCI_SETEOLMODE,mode.intValue);Send(view,SCI_GOTOPOS,4);[self insertEditorNewline:view];Check([view.string isEqual:mode.intValue==SC_EOL_CR?@"1. a\r2. bc":@"1. a\r\n2. bc"],"split a list item preserves suffix and line endings");}
    SetText(view,[@"  • one\n  • two\nkeep" dataUsingEncoding:NSUTF8StringEncoding]);
    Send(view,SCI_SETSEL,0,20);
    [self makeList:TestCommand(1)];
    Check(NoteQu::paragraphAt(State(view),0).kind==2 && [view.string isEqual:@"  • one\n  • two\nkeep"],
          "numbering does not overwrite literal bullet prefixes");
    [self makeList:TestCommand(1)];
    Check(State(view).blocks.empty() && [view.string isEqual:@"  • one\n  • two\nkeep"],
          "removing numbering preserves typed prefixes");
    SetText(view,[@"1. a\n1. b" dataUsingEncoding:NSUTF8StringEncoding]);Send(view,SCI_SETEOLMODE,SC_EOL_LF);Send(view,SCI_SETSELECTION,4,4);Send(view,SCI_ADDSELECTION,9,9);[self insertEditorNewline:view];Check([view.string isEqual:@"1. a\n2. \n1. b\n2. "]&&Send(view,SCI_GETSELECTIONS)==2,"independent list continuation at multiple carets");
    Send(view,SCI_SETREADONLY,1);NSData *before=Text(view);[self insertEditorNewline:view];[self makeList:TestCommand(0)];Check([Text(view) isEqual:before],"read-only documents reject list edits");Send(view,SCI_SETREADONLY,0);
    SetText(view,[@"a\nb\nc" dataUsingEncoding:NSUTF8StringEncoding]);Send(view,SCI_SETSEL,0,0);[self lineOperation:TestCommand(4)];Check([view.string isEqual:@"c\nb\na"],"reverse lines command");Send(view,SCI_UNDO);Check([view.string isEqual:@"a\nb\nc"],"line operation is one undo action");
    Send(view,SCI_MARKERADD,1,0);[self bookmarkLines:TestCommand(2)];Check([view.string isEqual:@"a\nc"],"remove bookmarked line retains neighboring lines");
    SetText(view,[@"AbC" dataUsingEncoding:NSUTF8StringEncoding]);Send(view,SCI_SETSEL,0,3);[self caseOperation:TestCommand(2)];Check([view.string isEqual:@"aBc"],"invert selected case");
    SetText(view,[@"abc" dataUsingEncoding:NSUTF8StringEncoding]);Send(view,SCI_SETSEL,0,3);[self hashCommand:TestCommand(2)];Check([[NSPasteboard.generalPasteboard stringForType:NSPasteboardTypeString] isEqual:@"ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"],"SHA-256 selection matches published test vector");
    Check(NXCompareNumber(NXParseNumber("9999999999999999999999999999999999999999",0),NXParseNumber("10000000000000000000000000000000000000000",0))<0,"integer sorting preserves arbitrary precision");
    Check(NXCompareNumber(NXParseNumber("-1,20",','),NXParseNumber("-1,19",','))<0&&!NXParseNumber("bad",'.').valid,"decimal sorting handles signs, commas, and invalid input");
    Check(NXAPI(@"python").count>100,"bundled function completion definitions load");
    NSMutableDictionary *syntaxStyle=[NXDefaultStyle() mutableCopy];syntaxStyle[@"lexer"]=@"cpp";syntaxStyle[@"style"]=@5;syntaxStyle[@"fontSize"]=@17;syntaxStyle[@"foreground"]=@"FF0000";
    Check(NXValidateStyles(@[syntaxStyle]),"syntax style overrides validate");NXApplyStyleOverrides(view,@[syntaxStyle],@"cpp");Check(Send(view,SCI_STYLEGETFORE,5)==255&&Send(view,SCI_STYLEGETSIZEFRACTIONAL,5)==1700,"syntax style overrides apply color and fractional font size");
    NSMutableDictionary *advanced=[NXDefaultLanguage() mutableCopy];[advanced addEntriesFromDictionary:NXAdvancedLanguageDefaults()];advanced[@"advancedRules"]=@YES;advanced[@"keywords1"]=@"begin end";advanced[@"prefixKeywords1"]=@YES;
    Check(NXValidateAdvancedLanguage(advanced),"advanced native UDL rules validate");SetText(view,[@"beginning \"quoted\" // comment\n{\nend\n}\n" dataUsingEncoding:NSUTF8StringEncoding]);Send(view,SCI_SETILEXER,0,reinterpret_cast<sptr_t>(CreateLexer("user")));NXConfigureUserLanguage(view,advanced,doc.identifier);
    Check(Send(view,SCI_GETSTYLEAT,0)==SCE_USER_STYLE_KEYWORD1&&Send(view,SCI_GETSTYLEAT,10)==SCE_USER_STYLE_DELIMITER1,"shared UDL engine supports prefix keywords and delimiters");
    [self configureLexer:doc];
    NSError *error=nil;
    NSArray *boost=NXSearchMatches(@"café 12 📝\nnext 34",@{@"query":@"([0-9]+)",@"replacement":@"<$1>",@"regex":@YES,@"engine":@"boost",@"matchCase":@YES},&error);
    Check(boost.count==2&&[boost[0][@"position"] integerValue]==6&&[boost[0][@"replacement"] isEqual:@"<12>"],"Boost regex preserves UTF-8 positions and capture replacements");
    Check(NXSearchMatches(@"text",@{@"query":@"[",@"regex":@YES,@"engine":@"boost"},&error)==nil,"invalid Boost regex fails before editing");
    SetText(view,[@"one two one" dataUsingEncoding:NSUTF8StringEncoding]);self.findText.stringValue=@"one";self.replaceText.stringValue=@"three";[self searchReplace:TestCommand(1)];Check([view.string isEqual:@"three two three"],"replace all applies the computed document search plan");Send(view,SCI_UNDO);Check([view.string isEqual:@"one two one"],"replace all undoes in one action");
    Check(NXLanguageCatalog().count>=90,"shared catalog includes Windows language definitions");
    for(NSDictionary *language in NXLanguageCatalog()){auto *lexer=CreateLexer([language[@"lexer"] UTF8String]);Check(lexer!=nullptr,"shared language has a linked native lexer");if(lexer)lexer->Release();}
    Check(NXLegacyEncodings().count>=20,"native legacy encoding choices are available");
    NSStringEncoding turkish=CFStringConvertEncodingToNSStringEncoding(CFStringConvertWindowsCodepageToEncoding(1254));NSData *encoded=[@"Türkçe İstanbul" dataUsingEncoding:turkish allowLossyConversion:NO];Check([[[NSString alloc]initWithData:encoded encoding:turkish] isEqual:@"Türkçe İstanbul"],"Turkish legacy encoding round trip is lossless");
    Check([@"📝" dataUsingEncoding:turkish allowLossyConversion:NO]==nil,"unrepresentable legacy characters reject conversion");
    SetText(view,[@"Rich café" dataUsingEncoding:NSUTF8StringEncoding]);Bold24(view);Send(view,SCI_SETSEL,0,Send(view,SCI_GETLENGTH));[self copyRichText:nil];SetText(view,NSData.data);[self pasteRich:TestCommand(0)];Check([view.string isEqual:@"Rich café"]&&!State(view).runs.empty(),"RTF paste preserves Unicode and inline formatting");Send(view,SCI_UNDO);Check(Text(view).length==0,"RTF text and formatting undo together");
    {
        NSPasteboard *board = NSPasteboard.generalPasteboard;
        auto external = [&](NSString *text, NSString *markup) {
            [board clearContents];
            if (text) [board setString:text forType:NSPasteboardTypeString];
            if (markup) [board setString:markup forType:NSPasteboardTypeHTML];
        };
        Send(view, SCI_SETEOLMODE, SC_EOL_LF);
        SetText(view, [@"xy" dataUsingEncoding:NSUTF8StringEncoding]);
        Send(view, SCI_SETSEL, 1, 2);
        external(@"Ş&😀\r\nLink", @"<span style=\"font:italic bold 24px Helvetica;color:rgb(12,34,56);"
            "background-color:#fed\"><u>&#350;&amp;</u><s>&#x1f600;</s></span><br>"
            "<a href='https://example.org/?a=1&amp;b=2'>Link</a>");
        [self.window makeFirstResponder:view.content];
        [self paste:nil];
        auto pasted = State(view);
        Check([view.string isEqual:@"xŞ&😀\nLink"] && pasted.runs.size() == 2,
              "standard Paste keeps web Unicode and replaces selection");
        auto first = pasted.formats[pasted.runs.front().style];
        Check(first.bold && first.italic && first.underline && first.family == "Helvetica" &&
              first.size == 1800 && first.fore == 0x38220c && first.back == 0xddeeff &&
              pasted.runs[0].start == 1 && pasted.runs[0].end == 4 && pasted.runs[1].end == 8 &&
              pasted.formats[pasted.runs[1].style].strike, "HTML styles use UTF-8 byte ranges");
        Check(pasted.links.size() == 1 && pasted.links[0] == NoteQu::Link{9,13,"https://example.org/?a=1&b=2"},
              "pasted web links follow line ending conversion");
        NoteQu::State saved;
        Check(NXReadCompanion(NXCompanion(Text(view), pasted), Text(view), saved) &&
              saved.links == pasted.links && saved.runs.size() == 2, "paste survives session and companion encoding");
        Send(view, SCI_UNDO);
        Check([view.string isEqual:@"xy"] && State(view).runs.empty() && State(view).links.empty(),
              "one undo restores the original selection text and formatting");
        Send(view, SCI_REDO);
        Check(State(view).links == pasted.links && State(view).runs == pasted.runs, "redo restores all pasted ranges");
        Send(view, SCI_SELECTALL);
        Send(view, SCI_COPY);
        [board setString:@"<b>xŞ&amp;😀<br>Link</b>" forType:NSPasteboardTypeHTML];
        SetText(view, NSData.data);
        Send(view, SCI_PASTE);
        Check(State(view).links == pasted.links && State(view).runs.size() == 2, "native copy takes precedence over HTML");
        SetText(view, NSData.data);
        external(@"A\tB\r\nC\tD\r\n", @"<style>td{font-family:Helvetica;font-size:11pt;}"
            ".xl65{color:#f00;background:yellow;font-weight:700}</style><table>"
            "<tr><td class=xl65>A</td><td>B</td></tr><tr><td>C</td><td class=xl65>D</td></tr></table>");
        Send(view, SCI_PASTE);
        auto cells = State(view);
        Check([view.string isEqual:@"A\tB\nC\tD\n"] && cells.runs.size() == 4 && cells.runs[3].start == 6 &&
              cells.formats[cells.runs[3].style].back == 0xffff && cells.formats[cells.runs[0].style].bold &&
              !cells.formats[cells.runs[1].style].bold, "Excel cell styles preserve tabs and rows");
        SetText(view, NSData.data);
        external(@"Word", @"<b>incorrect</b>");
        NSData *rtf = [@"{\\rtf1\\ansi{\\fonttbl{\\f0 Helvetica;}}{\\colortbl;\\red16\\green32\\blue48;"
            "\\red255\\green255\\blue0;\\red192\\green224\\blue255;}"
            "\\f0\\fs33\\b\\i\\ul\\strike\\cf1\\cb3\\highlight2 Word}" dataUsingEncoding:NSASCIIStringEncoding];
        [board setData:rtf forType:NSPasteboardTypeRTF];
        Send(view, SCI_PASTE);
        auto word = State(view);
        Check([view.string isEqual:@"Word"] && !word.runs.empty(), "RTF fallback after conflicting HTML");
        auto wf = word.formats[word.runs.front().style];
        Check(wf.bold && wf.italic && wf.underline && wf.strike, "RTF keeps bold, italic, underline and strikethrough");
        Check(wf.size == 1650, "RTF keeps half-point sizes");
        Check(wf.fore == 0x302010, "RTF keeps text color");
        Check((wf.mask & NoteQu::Back) && wf.back == 0xffe0c0, "RTF keeps background color");
        Check((wf.mask & NoteQu::Highlight) && wf.highlight == 0xffff, "RTF keeps highlight color");
        for (auto field : {NoteQu::Back, NoteQu::Highlight}) {
            NoteQu::Change reset{};
            reset.end = Send(view, SCI_GETLENGTH);
            reset.fields = field;
            Send(view, NoteQu::ApplyFormat, 0, reinterpret_cast<sptr_t>(&reset));
            NoteQu::SelectionFormat actual{};
            actual.end = reset.end;
            Send(view, NoteQu::GetFormat, 0, reinterpret_cast<sptr_t>(&actual));
            Check(actual.value.mask == (wf.mask & ~field) && actual.value.fore == wf.fore &&
                  (field == NoteQu::Back ? actual.value.highlight == wf.highlight : actual.value.back == wf.back),
                  "Reset only the selected RTF color");
            Send(view, SCI_UNDO);
        }
        using NoteQu::ClipboardImport::appKitRTF;
        Check(appKitRTF(R"({\rtf1 \\highlight2 \highlight2 a\highlight0 b\bin11 \highlight4})") ==
              R"({\rtf1 \\highlight2 \cb2 a\cb0 b\bin11 \highlight4})",
              "RTF highlighting leaves escaped text and binary data intact");
        Check(appKitRTF(R"({\bin99 \highlight4})").empty(), "reject truncated RTF binary data");
        SetText(view, NSData.data);
        external(nil, nil);
        [board setData:rtf forType:NSPasteboardTypeRTF];
        Check(Send(view, SCI_CANPASTE), "RTF-only paste is enabled");
        Send(view, SCI_PASTE);
        Check([view.string isEqual:@"Word"] && !State(view).runs.empty(), "paste directly from RTF-only clipboard");
        SetText(view, NSData.data);
        external(@"", nil);
        [board setData:rtf forType:NSPasteboardTypeRTF];
        Send(view, SCI_PASTE);
        Check([view.string isEqual:@"Word"] && !State(view).runs.empty(), "empty text flavor falls through to RTF");
        SetText(view, NSData.data);
        external(@"Go", @"<a href='https://example.org/'>Go</a>");
        [board setData:[@"invalid" dataUsingEncoding:NSUTF8StringEncoding] forType:@"com.berkkivircik.notex.rich-text"];
        Send(view, SCI_PASTE);
        Check(State(view).runs.empty() && State(view).links.size() == 1 &&
              NXReadCompanion(NXCompanion(Text(view), State(view)), Text(view), saved) && saved.links == State(view).links,
              "invalid native clipboard falls through to a link-only HTML label");
        SetText(view, NSData.data);
        external(@"A\r\nB", @"<b>A</b><br><i>B</i>");
        NoteQu::State split;
        NoteQu::Format strong;
        strong.mask = NoteQu::Bold;
        strong.bold = true;
        split.formats.push_back(strong);
        split.runs.push_back({0, 2, 1});
        const auto bytes = NoteQu::encode(split);
        NSDictionary *invalid = @{@"text": [@"A\r\nB" dataUsingEncoding:NSUTF8StringEncoding],
                                  @"format": [NSData dataWithBytes:bytes.data() length:bytes.size()]};
        [board setData:[NSPropertyListSerialization dataWithPropertyList:invalid
                 format:NSPropertyListBinaryFormat_v1_0 options:0 error:nil] forType:@"com.berkkivircik.notex.rich-text"];
        Send(view, SCI_PASTE);
        auto safe = State(view);
        Check([view.string isEqual:@"A\nB"] && safe.runs.size() == 2 && safe.runs[1].start == 2 &&
              safe.formats[safe.runs[1].style].italic, "native range splitting CRLF falls back to aligned HTML");
        SetText(view, NSData.data);
        external(nil, @"<div><b>Only</b><br><i>HTML</i></div>");
        Check(Send(view, SCI_CANPASTE), "HTML-only paste is enabled");
        Send(view, SCI_PASTE);
        Check([view.string isEqual:@"Only\nHTML"] && State(view).runs.size() == 2,
              "HTML-only paste extracts visible text without loading resources");
        SetText(view, NSData.data);
        external(@"safe", @"<b>conflict</b>");
        Send(view, SCI_PASTE);
        Check([view.string isEqual:@"safe"] && State(view).runs.empty(), "conflicting markup falls back to plain text");
        Send(view, SCI_SETREADONLY, 1);
        external(@"blocked", @"<u>blocked</u>");
        Send(view, SCI_PASTE);
        Check([view.string isEqual:@"safe"] && State(view).runs.empty(), "read-only editor rejects formatted paste");
        Send(view, SCI_SETREADONLY, 0);
        SetText(view, [@"ab" dataUsingEncoding:NSUTF8StringEncoding]);
        Send(view, SCI_SETSELECTION, 0, 0);
        Send(view, SCI_ADDSELECTION, 2, 2);
        external(@"X", @"<i>X</i>");
        Send(view, SCI_PASTE);
        Check([view.string isEqual:@"XabX"] && State(view).runs.empty(),
              "multi-caret paste uses plain text at each insertion point");
        Send(view, SCI_SETSEL, 0, 0);
        SetText(view, NSData.data);
    }
    NXRunTool *runner=[NXRunTool new];
    Check([runner launchCommand:@"printf '%s|%s' \"$NOTEQU_SELECTION\" \"$NOTEX_SELECTION\""
                    environment:@{@"NOTEQU_SELECTION":@"$(not-a-command); café"} error:&error],
          "launch explicit synthetic native command");
    NSTimeInterval deadline=NSProcessInfo.processInfo.systemUptime+5;while((runner.task.running||!runner.output.length)&&NSProcessInfo.processInfo.systemUptime<deadline)[NSRunLoop.currentRunLoop runUntilDate:[NSDate dateWithTimeIntervalSinceNow:0.02]];
    Check([runner.output isEqual:@"$(not-a-command); café|$(not-a-command); café"],"current and legacy document variables are passed as data without shell interpolation");
    // Every defined byte in the shipped legacy code-page maps must round trip.
    for(NSDictionary *codec in NXSingleByteEncodings())for(unsigned i=0;i<256;++i){unsigned char byte=i;NSData *bytes=[NSData dataWithBytes:&byte length:1];NSStringEncoding encoding=[codec[@"encoding"] unsignedLongLongValue];NSString *text=NXDecodeEncoding(bytes,encoding);if([codec[@"mapping"][i] integerValue]<0)Check(text==nil,"undefined legacy byte rejects decoding");else Check([NXDecodeEncoding(NXEncodeText(text,encoding),encoding) isEqual:text],"legacy code page scalar round trip");}
    std::vector<std::string> sequence;Check(NXColumnNumbers(-2,2,2,16,3,5,sequence)&&sequence==std::vector<std::string>({"-002","-002","000","000","002"}),"numeric columns preserve sign, base, width, and repeat");Check(!NXColumnNumbers(INT64_MAX,1,1,10,0,2,sequence)&&sequence.empty(),"numeric column overflow rejects the complete edit");
    SetText(view,[@"one\nkeep one\none" dataUsingEncoding:NSUTF8StringEncoding]);self.findText.stringValue=@"one";self.searchOptions=[@{@"selection":@YES,@"engine":@"boost"} mutableCopy];self.searchScopeRecord=@{@"id":doc.identifier,@"hash":NXDigest(Text(view)),@"start":@4,@"end":@12};NSArray *scopeMatches=[self documentMatches];Check(scopeMatches.count==1&&[scopeMatches[0][@"position"] integerValue]==9&&[scopeMatches[0][@"line"] integerValue]==2,"selection search preserves document byte position and line");
    [self searchUtility:TestCommand(1)];Check([[(NSArray *)[self.fileSearch valueForKey:@"results"] firstObject][@"position"] integerValue]==9&&[(NSArray *)[self.fileSearch valueForKey:@"results"] count]==1,"Find All displays the captured selection without widening scope");[self.fileSearch.window orderOut:nil];self.searchOptions=[@{@"selection":@NO,@"engine":@"boost"} mutableCopy];
    [self moveOtherView:nil];Check(doc.secondaryOnly&&self.secondaryFocused&&self.secondaryDocument==doc&&Send(self.secondaryEditor,SCI_GETDOCPOINTER)==Send(doc.primaryEditor,SCI_GETDOCPOINTER),"move to other view retains the same live document");
    Check([((NXTabView *)self.tabs).hiddenDocuments containsObject:doc.identifier],"moved document leaves the primary tab strip");[self moveOtherView:nil];Check(!doc.secondaryOnly&&self.current==doc&&!self.secondaryFocused,"move back restores the primary document");
    [self cloneView:nil];[self readOnly:TestCommand(1)];Check(Send(doc.primaryEditor,SCI_GETREADONLY)&&Send(self.secondaryEditor,SCI_GETREADONLY),"read-only applies to both clones");[self readOnly:TestCommand(2)];[self closeSecondary:nil];
    Check([runner launchCommand:@"sleep 30" environment:@{} error:&error],"start isolated stoppable command");[runner.task terminate];deadline=NSProcessInfo.processInfo.systemUptime+5;while(runner.task.running&&NSProcessInfo.processInfo.systemUptime<deadline)[NSRunLoop.currentRunLoop runUntilDate:[NSDate dateWithTimeIntervalSinceNow:0.02]];Check(!runner.task.running,"stop terminates the launched process group");
    SetText(view,Sample());Bold24(view);NSTask *instance=[self launchInstanceWithDocument:doc testMode:YES error:&error];Check(instance!=nil,"launch separate native instance with an isolated recovery profile");deadline=NSProcessInfo.processInfo.systemUptime+10;while(instance.running&&NSProcessInfo.processInfo.systemUptime<deadline)[NSRunLoop.currentRunLoop runUntilDate:[NSDate dateWithTimeIntervalSinceNow:0.02]];if(instance.running)[instance terminate];Check(!instance.running&&instance.terminationStatus==0,"second native process verifies Unicode and formatting recovery");
    self.preferences[@"autoPairs"]=@YES;SetText(view,[@"word" dataUsingEncoding:NSUTF8StringEncoding]);Send(view,SCI_SETSEL,0,4);Check([self pairedInput:view key:@"("]&&[view.string isEqual:@"(word)"]&&Send(view,SCI_GETSELECTIONSTART)==1&&Send(view,SCI_GETSELECTIONEND)==5,"automatic brackets wrap a selection and retain its range");Send(view,SCI_UNDO);Check([view.string isEqual:@"word"],"automatic pair is one undo action");self.preferences[@"autoPairs"]=@NO;
    SetText(view,[@"base" dataUsingEncoding:NSUTF8StringEncoding]);Send(view,SCI_GOTOPOS,4);Send(view,SCI_ADDTEXT,1,reinterpret_cast<sptr_t>("!"));[self changeHistory:TestCommand(0)];Check([view.string isEqual:@"base!"]&&self.current.dirty&&!Send(view,SCI_CANUNDO),"clear change history preserves unsaved text and its dirty status");Send(view,SCI_ADDTEXT,1,reinterpret_cast<sptr_t>("!"));Check(Send(view,SCI_MARKERGET,0)&SC_MASK_HISTORY,"change tracking continues after clearing undo history");
    NSUInteger first=self.documents.count;for(NSUInteger i=0;i<100;++i){NXDocument *extra=[self newDocument:nil];extra.title=[NSString stringWithFormat:@"Document %lu",(unsigned long)i];}
    [self tick:nil];[self.window.contentView layoutSubtreeIfNeeded];NXTabView *tabs=(NXTabView *)self.tabs;[tabs refreshTabs];
    Check(tabs.tabViewType==NSNoTabsNoBorder&&tabs.headerHeight<=116&&tabs.tabCanvas.frame.size.height>tabs.tabScroll.frame.size.height,"100 documents wrap into a bounded scrolling tab strip");
    NSSize originalSize=tabs.frame.size;[tabs setFrameSize:NSMakeSize(originalSize.width,200)];Check(tabs.headerHeight<=50,"short windows keep tabs within one quarter of available height");[tabs setFrameSize:originalSize];
    NSRect header=[tabs.tabScroll convertRect:tabs.tabScroll.bounds toView:nil],editor=[tabs.selectedTabViewItem.view convertRect:tabs.selectedTabViewItem.view.bounds toView:nil];Check(NSMinY(header)>=NSMaxY(editor)-1,"document tabs stay above the editor in AppKit flipped coordinates");
    NSView *firstButton=tabs.tabCanvas.subviews.firstObject;Check(firstButton.frame.origin.x==0,"first document tab is left aligned");
    NXDocument *last=self.documents.lastObject;[self moveTabFrom:self.documents.count-1 to:0];Check(self.documents.firstObject==last&&self.tabs.selectedTabViewItem==last.tab,"moving a tab preserves document identity and selection");
    [self tabCommand:TestCommand(4)];Check(last.pinned&&[last.record[@"pinned"] boolValue],"tab pin is included in recovery record");
    [self nextTab:TestCommand(-1)];Check(self.tabs.selectedTabViewItem==self.documents.lastObject.tab,"previous tab wraps around");
    // Remove only synthetic extra documents; keep the existing suite's documents intact.
    for(NXDocument *extra in self.documents.copy)if([extra.title hasPrefix:@"Document "]){[self.documents removeObject:extra];[self.tabs removeTabViewItem:extra.tab];}
    Check(self.documents.count==first,"tab stress fixture cleans up its own documents");[self.tabs selectTabViewItem:doc.tab];[self tick:nil];
}
@end
