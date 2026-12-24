// Copyright (C) 2026 Berk Kivircik.
// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#import <Cocoa/Cocoa.h>
#include "NoteQuClipboardImport.h"
#include "NoteQuRTF.h"

namespace NoteQu::ClipboardImport {

inline std::optional<unsigned> pasteColor(NSColor *input) {
	// AppKit labels unprofiled RTF table entries as generic RGB. Converting
	// those entries to sRGB would change the original 8-bit channel values.
	NSColor *color = [input.colorSpace isEqual:NSColorSpace.genericRGBColorSpace] ?
		input : [input colorUsingColorSpace:NSColorSpace.sRGBColorSpace];
	if (!color || color.alphaComponent <= 0)
		return {};
	auto channel = [](CGFloat value) {
		return static_cast<unsigned>(std::lround(std::clamp<CGFloat>(value, 0, 1) * 255));
	};
	return channel(color.redComponent) | (channel(color.greenComponent) << 8) |
		(channel(color.blueComponent) << 16);
}

inline Format characterFormat(NSDictionary<NSAttributedStringKey, id> *attrs) {
	Format f;
	f.mask = Underline | Strike;
	f.underline = [attrs[NSUnderlineStyleAttributeName] integerValue] != 0;
	f.strike = [attrs[NSStrikethroughStyleAttributeName] integerValue] != 0;
	NSFont *font = attrs[NSFontAttributeName];
	if (font) {
		const auto traits = [NSFontManager.sharedFontManager traitsOfFont:font];
		f.mask |= Bold | Italic | Size;
		f.bold = (traits & NSBoldFontMask) != 0;
		f.italic = (traits & NSItalicFontMask) != 0;
		f.size = static_cast<int>(std::lround(std::clamp<CGFloat>(font.pointSize, 6, 96) * 100));
		if (const char *name = font.familyName.UTF8String)
			family(f, name);
	}
	if (const auto fore = pasteColor(attrs[NSForegroundColorAttributeName])) {
		f.mask |= Fore;
		f.fore = *fore;
	}
	if (const auto back = pasteColor(attrs[NSBackgroundColorAttributeName])) {
		f.mask |= Back;
		f.back = *back;
	}
	return f;
}

inline std::string webLink(id value) {
	NSString *target = [value isKindOfClass:NSURL.class] ? [value absoluteString] : value;
	if (![target isKindOfClass:NSString.class] || !target.length || target.length > maxLinkTargetBytes)
		return {};
	NSURL *url = [NSURL URLWithString:target];
	NSString *scheme = url.scheme.lowercaseString;
	if (!url.host.length || (![scheme isEqual:@"https"] && ![scheme isEqual:@"http"]))
		return {};
	std::string link(target.UTF8String, [target lengthOfBytesUsingEncoding:NSUTF8StringEncoding]);
	return validLinkTarget(link) ? link : std::string{};
}

inline bool readRTF(NSPasteboard *board, std::string &text, State &state) {
	NSData *data = [board dataForType:NSPasteboardTypeRTF];
	if (!data.length || data.length > maxBytes)
		return false;
	@try {
		const View raw(static_cast<const char *>(data.bytes), data.length);
		if (raw.find("\\highlight") != View::npos) {
			const auto mapped = appKitRTF(raw);
			if (mapped.empty())
				return false;
			data = [NSData dataWithBytes:mapped.data() length:mapped.size()];
		}
		NSAttributedString *rich = [[NSAttributedString alloc] initWithRTF:data documentAttributes:nil];
		if (!rich.length || rich.length > maxBytes)
			return false;
		NSData *encoded = [rich.string dataUsingEncoding:NSUTF8StringEncoding];
		if (!encoded.length || encoded.length > maxBytes)
			return false;
		std::string source(static_cast<const char *>(encoded.bytes), encoded.length);
		const auto units = wide(source);
		if (units.size() != rich.length || source.find('\0') != std::string::npos)
			return false;
		const auto plain = text.empty() ? units : wide(text);
		Builder builder(plain);
		for (NSUInteger pos = 0; pos < rich.length;) {
			@autoreleasepool {
				NSRange range;
				NSDictionary *attrs = [rich attributesAtIndex:pos effectiveRange:&range];
				if (attrs[NSAttachmentAttributeName] || range.location != pos || !range.length)
					return false;
				if (!builder.append(std::wstring_view(units).substr(pos, range.length),
						characterFormat(attrs), webLink(attrs[NSLinkAttributeName])))
					return false;
				pos = NSMaxRange(range);
			}
		}
		State imported;
		if (!builder.finish(imported) || !toUtf8Offsets(imported, text.empty() ? source : text))
			return false;
		if (text.empty())
			text = std::move(source);
		state = std::move(imported);
		return true;
	} @catch (NSException *) {
		return false;
	}
}

inline bool readHTML(NSPasteboard *board, std::string &text, State &state) {
	NSData *data = [board dataForType:NSPasteboardTypeHTML];
	if (!data.length || data.length > maxBytes)
		return false;
	// Use the pasteboard's string decoder for UTF-16 HTML from Office.
	NSString *markup = [board stringForType:NSPasteboardTypeHTML];
	NSData *encoded = [markup dataUsingEncoding:NSUTF8StringEncoding];
	if (!encoded.length || encoded.length > maxBytes)
		return false;
	View source(static_cast<const char *>(encoded.bytes), encoded.length);
	if (text.empty())
		return htmlOnly(source, text, state);
	State imported;
	if (!html(source, wide(text), imported) || !toUtf8Offsets(imported, text))
		return false;
	state = std::move(imported);
	return true;
}
} // namespace NoteQu::ClipboardImport
