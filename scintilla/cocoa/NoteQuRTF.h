// Copyright (C) 2026 Berk Kivircik.
// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <charconv>
#include <string>
#include <string_view>

namespace NoteQu::ClipboardImport {

// AppKit reads character backgrounds as \cbN. Map Word's \highlightN
// without interpreting escaped backslashes or the payload of a \binN.
inline std::string appKitRTF(std::string_view data) {
	std::string result;
	result.reserve(data.size());
	size_t start = 0;
	for (size_t pos = 0; (pos = data.find('\\', pos)) != std::string_view::npos;) {
		const size_t slash = pos++;
		if (pos == data.size())
			break;
		if (data[pos] == '\\') {
			++pos;
			continue;
		}
		const auto word = data.substr(pos);
		if (word.starts_with("highlight") && word.size() > 9 && word[9] >= '0' && word[9] <= '9') {
			result.append(data.substr(start, slash - start));
			result.append("\\cb");
			pos += 9;
			start = pos;
		} else if (word.starts_with("bin")) {
			size_t bytes = 0;
			const auto number = std::from_chars(data.data() + pos + 3, data.data() + data.size(), bytes);
			if (number.ec != std::errc{})
				return {};
			pos = number.ptr - data.data();
			if (pos < data.size() && data[pos] == ' ')
				++pos;
			if (bytes > data.size() - pos)
				return {};
			pos += bytes;
		}
	}
	result.append(data.substr(start));
	return result;
}

} // namespace NoteQu::ClipboardImport
