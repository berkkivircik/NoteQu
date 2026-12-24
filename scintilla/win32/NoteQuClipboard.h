// Copyright (C) 2026 Berk Kivircik.
// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "NoteQuTransfer.h"
#include <windows.h>
#include <memory>

namespace NoteQu::WinClipboard {
inline constexpr wchar_t nativeType[] = L"NoteQu.RichText.v2";
inline constexpr wchar_t htmlType[] = L"HTML Format";
inline constexpr wchar_t rtfType[] = L"Rich Text Format";

inline bool available(const wchar_t *name) noexcept {
	const UINT type = RegisterClipboardFormatW(name);
	return type && IsClipboardFormatAvailable(type);
}

inline std::string read(const wchar_t *name, bool framed) {
	const UINT type = RegisterClipboardFormatW(name);
	if (!type || !IsClipboardFormatAvailable(type))
		return {};
	const auto handle = GetClipboardData(type);
	if (!handle)
		return {};
	const size_t length = GlobalSize(handle);
	const size_t limit = framed ? clipboardNativeLimit : clipboardExternalLimit;
	// The allocator can round up the requested size. Native data has an
	// explicit byte count. Standard text formats end at a NUL, if present.
	if (!length || length > limit+64)
		return {};
	const auto ptr = static_cast<const char *>(GlobalLock(handle));
	if (!ptr)
		return {};
	const std::unique_ptr<void, decltype(&GlobalUnlock)> lock(handle, GlobalUnlock);
	if (framed) {
		std::uint64_t count = 0;
		if (length < sizeof(count)) return {};
		memcpy(&count,ptr,sizeof(count));
		if (count > limit || count > length-sizeof(count)) return {};
		return std::string(ptr+sizeof(count),static_cast<size_t>(count));
	}
	const size_t count = strnlen(ptr,length);
	return count <= limit ? std::string(ptr,count) : std::string{};
}

// Call only while holding the clipboard open. A malformed preferred flavor
// must not suppress capture of the independent fallbacks.
inline void snapshot(ClipboardData &data) {
	data.native = read(nativeType,true);
	data.legacy = read(L"NoteX.RichText.v1",true);
	if (data.legacy.empty())
		data.legacy = read(previousClipboardName().c_str(),true);
	data.legacyUTF16 = true;
	data.html = read(htmlType,false);
	data.rtf = read(rtfType,false);
}

inline bool publish(const wchar_t *name, std::string_view data, bool framed) {
	if (data.empty())
		return false;
	const UINT type = RegisterClipboardFormatW(name);
	if (!type) return false;
	const std::uint64_t count = data.size();
	const size_t prefix = framed ? sizeof(count) : 0;
	const auto handle = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, prefix+data.size()+(framed ? 0 : 1));
	if (!handle) return false;
	if (auto dest = static_cast<char *>(GlobalLock(handle))) {
		if (framed) memcpy(dest,&count,prefix);
		memcpy(dest+prefix,data.data(),data.size());
		GlobalUnlock(handle);
		if (SetClipboardData(type,handle)) return true;
	}
	GlobalFree(handle);
	return false;
}
} // namespace NoteQu::WinClipboard
