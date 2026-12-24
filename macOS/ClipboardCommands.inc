// Copyright (C) 2026 Berk Kivircik. SPDX-License-Identifier: GPL-3.0-only
// Application-scoped clipboard history and rich paste, added 2026-11-01.
@implementation NXApp (ClipboardCommands)
- (void)cut:(id)sender {NSMenuItem *command=[NSMenuItem new];command.tag=0;[self clipboardCommand:command];}
- (void)copy:(id)sender {NSMenuItem *command=[NSMenuItem new];command.tag=1;[self clipboardCommand:command];}
- (void)paste:(id)sender {NSMenuItem *command=[NSMenuItem new];command.tag=2;[self clipboardCommand:command];}
- (void)clipboardCommand:(id)sender {
    NSInteger action=[sender tag];ScintillaView *view=self.current.editor;
    NSResponder *responder=self.window.firstResponder;BOOL editor=responder==view||([responder isKindOfClass:NSView.class]&&[(NSView *)responder isDescendantOf:view]);
    if(!editor){SEL selector=action==0?@selector(cut:):action==1?@selector(copy:):@selector(paste:);if([responder respondsToSelector:selector])[NSApp sendAction:selector to:responder from:sender];else NSBeep();return;}
    if(action==2) {
        auto policy=NXPastePolicy(self.preferences);
        [self performPaste:policy choosingFields:policy.mode==NoteQu::PasteMode::Special &&
             ![self.preferences[@"rememberPasteFields"] boolValue]];
    } else Send(view,action==0?SCI_CUT:SCI_COPY);
    NSString *text=[NSPasteboard.generalPasteboard stringForType:NSPasteboardTypeString];
    if(text.length&&[text lengthOfBytesUsingEncoding:NSUTF8StringEncoding]<=1024*1024){[self.clipboardHistory removeObject:text];[self.clipboardHistory insertObject:text atIndex:0];if(self.clipboardHistory.count>50)[self.clipboardHistory removeLastObject];}
}
- (void)clipboardHistoryCommand:(id)sender {
    if([sender tag]){[self.clipboardHistory removeAllObjects];return;}
    if(!self.clipboardHistory.count){Alert(@"Clipboard history contains text copied, cut, or pasted in NoteQu during this session.");return;}
    NSMutableArray *titles=[NSMutableArray new];for(NSString *text in self.clipboardHistory)[titles addObject:[[text substringToIndex:MIN((NSUInteger)160,text.length)] stringByReplacingOccurrencesOfString:@"\n" withString:@" ↵ "]];NSInteger index=NXChoose(@"Clipboard History",titles,self.window);if(index>=0)NXReplaceRange(self.current.editor,Send(self.current.editor,SCI_GETSELECTIONSTART),Send(self.current.editor,SCI_GETSELECTIONEND),self.clipboardHistory[index]);
}
- (void)pasteRich:(id)sender {
    ScintillaView *view=self.current.editor;if(Send(view,SCI_GETREADONLY))return;
    if([sender tag]){NSString *html=[NSPasteboard.generalPasteboard stringForType:NSPasteboardTypeHTML];if(html)NXReplaceRange(view,Send(view,SCI_GETSELECTIONSTART),Send(view,SCI_GETSELECTIONEND),html);else NSBeep();return;}
    if (![view pasteRTF]) {
        Alert(@"Select a single insertion point or text range and copy valid RTF text up to 16 MB.");
        return;
    }
    [self tick:nil];
}
- (void)customizeContextMenu:(id)sender {[self.contextLayout customizeForWindow:self.window];}
- (void)buildClipboardMenus {
    NSMenu *edit=[NSApp.mainMenu itemWithTitle:@"Edit"].submenu;
    NSArray *selectors=@[@"cut:",@"copy:",@"paste:"];for(NSMenuItem *item in edit.itemArray){NSUInteger i=[selectors indexOfObject:NSStringFromSelector(item.action) ?: @""];if(i!=NSNotFound){item.target=self;}}
    [self item:edit title:@"Clipboard History…" action:@selector(clipboardHistoryCommand:) key:@"" tag:0];[self item:edit title:@"Clear Clipboard History" action:@selector(clipboardHistoryCommand:) key:@"" tag:1];
    [self item:edit title:@"Paste RTF Formatting" action:@selector(pasteRich:) key:@"" tag:0];[self item:edit title:@"Paste HTML Source" action:@selector(pasteRich:) key:@"" tag:1];
    [self item:[NSApp.mainMenu itemAtIndex:0].submenu title:@"Customize Editor Context Menu…" action:@selector(customizeContextMenu:) key:@"" tag:0];
}
@end
