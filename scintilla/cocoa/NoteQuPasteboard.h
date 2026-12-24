// Copyright (C) 2026 Berk Kivircik.
// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#import <Cocoa/Cocoa.h>
#include "NoteQuTransfer.h"
#include "NoteQuRTF.h"

namespace NoteQu::MacClipboard {
inline NSString *const nativeType = @"com.berkkivircik.notequ.rich-text-v2";

inline std::string bytes(NSData *data, size_t limit) {
	if (!data.length || data.length > limit)
		return {};
	return std::string(static_cast<const char *>(data.bytes),data.length);
}

inline NSData *payload(const std::string &value) {
	return [NSData dataWithBytes:value.data() length:value.size()];
}

inline bool snapshot(NSPasteboard *board, ClipboardData &data, bool rtfOnly) {
	const NSInteger revision = board.changeCount;
	data.rtf = bytes([board dataForType:NSPasteboardTypeRTF],clipboardExternalLimit);
	if (!rtfOnly) {
		data.native = bytes([board dataForType:nativeType],clipboardNativeLimit);
		NSString *plain = [board stringForType:NSPasteboardTypeString];
		NSData *text = [plain dataUsingEncoding:NSUTF8StringEncoding];
		data.plain = bytes(text,(std::numeric_limits<size_t>::max)());
		NSData *source = [board dataForType:NSPasteboardTypeHTML];
		if (source.length && source.length <= clipboardExternalLimit) {
			// Office can supply UTF-16. Use the pasteboard's decoder before
			// passing the immutable snapshot to the inert HTML tokenizer.
			NSString *markup = [board stringForType:NSPasteboardTypeHTML];
			data.html = bytes([markup dataUsingEncoding:NSUTF8StringEncoding],clipboardExternalLimit);
		}
		NSData *legacy = [board dataForType:@"com.berkkivircik.notex.rich-text"];
		if (legacy.length && legacy.length <= clipboardNativeLimit) {
			id old = [NSPropertyListSerialization propertyListWithData:legacy
				options:NSPropertyListImmutable format:nil error:nil];
			if ([old isKindOfClass:NSDictionary.class] && [old[@"text"] isKindOfClass:NSData.class] &&
				[old[@"format"] isKindOfClass:NSData.class] && [old[@"text"] isEqual:text])
				data.legacy = bytes(old[@"format"],clipboardNativeLimit);
		}
	}
	return revision == board.changeCount;
}

inline bool write(NSPasteboard *board, const ClipboardData &data, bool requireNative) {
	NSPasteboardItem *item = [NSPasteboardItem new];
	NSString *plain = [[NSString alloc] initWithBytes:data.plain.data() length:data.plain.size()
		encoding:NSUTF8StringEncoding];
	if (!plain || ![item setString:plain forType:NSPasteboardTypeString])
		return false;
	const bool native = !data.native.empty() && [item setData:payload(data.native) forType:nativeType];
	if (!data.html.empty()) [item setData:payload(data.html) forType:NSPasteboardTypeHTML];
	if (!data.rtf.empty()) [item setData:payload(data.rtf) forType:NSPasteboardTypeRTF];
	[board clearContents];
	return [board writeObjects:@[item]] && (!requireNative || native);
}
} // namespace NoteQu::MacClipboard
