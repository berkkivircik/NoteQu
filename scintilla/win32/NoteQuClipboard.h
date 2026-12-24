// Copyright (C) 2026 Berk Kivircik.
// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "NoteQuClipboardImport.h"
#include <windows.h>
#include <richedit.h>

namespace NoteQu::ClipboardImport {
inline std::string utf8(std::wstring_view v) {
	const int count = WideCharToMultiByte(CP_UTF8, 0, v.data(), static_cast<int>(v.size()), nullptr, 0, nullptr, nullptr);
	std::string out(count, 0);
	if (count)
		WideCharToMultiByte(CP_UTF8, 0, v.data(), static_cast<int>(v.size()), out.data(), count, nullptr, nullptr);
	return out;
}

// Use the Windows RichEdit reader for RTF code pages, Unicode escapes and font tables.
inline DWORD CALLBACK readRtf(DWORD_PTR cookie, LPBYTE buffer, LONG requested, LONG *read) {
	auto &data = *reinterpret_cast<View *>(cookie);
	*read = static_cast<LONG>(std::min(data.size(), static_cast<size_t>(requested)));
	memcpy(buffer, data.data(), *read);
	data.remove_prefix(*read);
	return 0;
}

inline bool readRange(HWND edit, std::wstring_view text, LONG begin, LONG end, Builder &builder) {
	CHARRANGE range{begin, end};
	SendMessageW(edit, EM_EXSETSEL, 0, reinterpret_cast<LPARAM>(&range));
	CHARFORMAT2W cf{};
	cf.cbSize = sizeof(cf);
	SendMessageW(edit, EM_GETCHARFORMAT, SCF_SELECTION, reinterpret_cast<LPARAM>(&cf));
	constexpr DWORD fields = CFM_FACE | CFM_SIZE | CFM_COLOR | CFM_BACKCOLOR |
		CFM_BOLD | CFM_ITALIC | CFM_UNDERLINE | CFM_STRIKEOUT;
	// A mixed selection reports only its common fields. Split until the run is uniform.
	if ((cf.dwMask & fields) != fields && end - begin > 1) {
		LONG mid = begin + (end-begin)/2;
		if (IS_LOW_SURROGATE(text[mid]))
			++mid;
		if (mid < end)
			return readRange(edit, text, begin, mid, builder) && readRange(edit, text, mid, end, builder);
	}
	Format f;
	f.mask = Bold | Italic | Underline | Strike;
	f.bold = (cf.dwEffects & CFE_BOLD) != 0;
	f.italic = (cf.dwEffects & CFE_ITALIC) != 0;
	f.underline = (cf.dwEffects & CFE_UNDERLINE) != 0;
	f.strike = (cf.dwEffects & CFE_STRIKEOUT) != 0;
	if (cf.dwMask & CFM_SIZE) {
		f.mask |= Size;
		f.size = std::clamp<LONG>(cf.yHeight,120,1920) * 5;
	}
	if (cf.dwMask & CFM_FACE)
		family(f, utf8(cf.szFaceName));
	if ((cf.dwMask & CFM_COLOR) && !(cf.dwEffects & CFE_AUTOCOLOR)) {
		f.mask |= Fore;
		f.fore = cf.crTextColor & 0xffffff;
	}
	if ((cf.dwMask & CFM_BACKCOLOR) && !(cf.dwEffects & CFE_AUTOBACKCOLOR)) {
		f.mask |= Back;
		f.back = cf.crBackColor & 0xffffff;
	}
	return builder.append(text.substr(begin, end-begin), f);
}

inline bool rtf(View data, std::wstring_view plain, State &state) {
	if (data.substr(0,5) != "{\\rtf" || data.find("\\object") != View::npos)
		return false;
	static const HMODULE module = LoadLibraryExW(L"msftedit.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
	if (!module)
		return false;
	const auto edit = CreateWindowExW(0, MSFTEDIT_CLASS, L"", WS_POPUP | ES_MULTILINE,
		0, 0, 0, 0, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
	if (!edit)
		return false;
	const std::unique_ptr<std::remove_pointer_t<HWND>, decltype(&DestroyWindow)> window(edit, DestroyWindow);
	SendMessageW(edit, EM_EXLIMITTEXT, 0, maxBytes);
	EDITSTREAM stream{reinterpret_cast<DWORD_PTR>(&data), 0, readRtf};
	SendMessageW(edit, EM_STREAMIN, SF_RTF, reinterpret_cast<LPARAM>(&stream));
	if (stream.dwError)
		return false;
	GETTEXTLENGTHEX lengthInfo{GTL_NUMCHARS | GTL_PRECISE, 1200};
	const auto length = SendMessageW(edit, EM_GETTEXTLENGTHEX, reinterpret_cast<WPARAM>(&lengthInfo), 0);
	if (length <= 0 || length > static_cast<LRESULT>(maxBytes))
		return false;
	std::wstring text(length+1, 0);
	GETTEXTEX info{static_cast<DWORD>(text.size()*sizeof(wchar_t)), GT_DEFAULT, 1200, nullptr, nullptr};
	const auto count = SendMessageW(edit, EM_GETTEXTEX, reinterpret_cast<WPARAM>(&info),
		reinterpret_cast<LPARAM>(text.data()));
	if (count <= 0 || count > length)
		return false;
	text.resize(count);
	Builder builder(plain);
	return readRange(edit, text, 0, static_cast<LONG>(count), builder) && builder.finish(state);
}
} // namespace NoteQu::ClipboardImport
