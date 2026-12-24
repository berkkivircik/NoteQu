// Copyright (C) 2026 Berk Kivircik. SPDX-License-Identifier: GPL-3.0-only
// Native input customization, added 2026-11-01.
#import "NativeEditor.h"
#include "NoteQuFormat.h"

NSURL *NXWebURL(NSString *address) {
    if (!address.length || address.length>NoteQu::maxLinkTargetBytes ||
        [address rangeOfCharacterFromSet:NSCharacterSet.whitespaceAndNewlineCharacterSet].location!=NSNotFound ||
        [address rangeOfCharacterFromSet:[NSCharacterSet characterSetWithCharactersInString:@"\"<>\\"]].location!=NSNotFound)
        return nil;
    NSData *bytes=[address dataUsingEncoding:NSUTF8StringEncoding];
    if (!bytes.length || !NoteQu::validLinkTarget(std::string(static_cast<const char *>(bytes.bytes),bytes.length)))
        return nil;
    NSURL *url=[NSURL URLWithString:address];
    NSString *scheme=url.scheme.lowercaseString;
    return url.host.length && ([scheme isEqual:@"http"] || [scheme isEqual:@"https"]) ? url : nil;
}

@interface NXContent : SCIContentView
@property BOOL consumedLink;
@end
@implementation NXContent
- (BOOL)openLinkForClick:(NSEvent *)event {
    if (!(event.modifierFlags & NSEventModifierFlagControl) || event.clickCount!=1) return NO;
    NSView *view=self;
    while (view && ![view isKindOfClass:NXEditor.class]) view=view.superview;
    NXEditor *editor=(NXEditor *)view;
    if (!editor) return NO;
    NSPoint point=[self convertPoint:event.locationInWindow fromView:nil];
    point.x-=NSMinX(self.visibleRect);
    point.y-=NSMinY(self.visibleRect);
    if (point.x<0 || point.y<0) return NO;
    const auto position=[editor message:SCI_CHARPOSITIONFROMPOINTCLOSE wParam:static_cast<uptr_t>(point.x)
                                 lParam:static_cast<sptr_t>(point.y)];
    NoteQu::Link link;
    if (position<0 || ![editor message:NoteQu::GetLink wParam:position lParam:reinterpret_cast<sptr_t>(&link)]) return NO;
    NSURL *url=NXWebURL(@(link.target.c_str()));
    if (!url || ![NSWorkspace.sharedWorkspace openURL:url]) NSBeep();
    return YES;
}
- (void)mouseDown:(NSEvent *)event {
    self.consumedLink=[self openLinkForClick:event];
    if (!self.consumedLink) [super mouseDown:event];
}
- (void)mouseDragged:(NSEvent *)event {
    if (!self.consumedLink) [super mouseDragged:event];
}
- (void)mouseUp:(NSEvent *)event {
    if (!self.consumedLink) [super mouseUp:event];
    self.consumedLink=NO;
}
- (void)rightMouseDown:(NSEvent *)event {
    // AppKit can translate Control-click to a secondary mouse event.
    if (![self openLinkForClick:event]) [super rightMouseDown:event];
}
- (NSMenu *)menuForEvent:(NSEvent *)event {
    NSView *view=self;while(view&&![view isKindOfClass:NXEditor.class])view=view.superview;
    [self.window makeFirstResponder:self];NXEditor *editor=(NXEditor *)view;return editor.editorContextMenu?editor.editorContextMenu():[super menuForEvent:event];
}
- (void)keyDown:(NSEvent *)event {
    if (![self hasMarkedText] && (event.keyCode == 36 || event.keyCode == 76) &&
        !(event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl | NSEventModifierFlagOption | NSEventModifierFlagShift))) {
        NSView *view = self;
        while (view && ![view isKindOfClass:NXEditor.class]) view = view.superview;
        NXEditor *editor = (NXEditor *)view;
        if (editor.newline && editor.newline(editor)) return;
    }
    if(![self hasMarkedText]&&!(event.modifierFlags&(NSEventModifierFlagCommand|NSEventModifierFlagControl|NSEventModifierFlagOption))){NSView *view=self;while(view&&![view isKindOfClass:NXEditor.class])view=view.superview;NXEditor *editor=(NXEditor *)view;if(editor.typedKey&&editor.typedKey(editor,event.characters))return;}
    [super keyDown:event];
}
@end
@implementation NXEditor
+ (Class)contentViewClass { return NXContent.class; }
@end
