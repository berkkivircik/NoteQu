// Copyright (C) 2026 Berk Kivircik.
// SPDX-License-Identifier: GPL-3.0-only
#include "NoteQuTransfer.h"
#include "NoteQuClipboardImport.h"
#include "NoteQuTransferRTF.h"
#include "NoteQuTransferExport.h"

namespace NoteQu {
namespace {
using View = std::string_view;
constexpr View nativeMagic = "NQCLIP02";

bool validFragment(const Fragment &fragment) {
	const auto &text = fragment.text;
	const auto &state = fragment.state;
	if (text.empty() || text.find('\0') != View::npos || !Scintilla::Internal::UTF8IsValid(text) ||
		!ClipboardImport::validBoundaries(state, text))
		return false;
	for (const auto &format : state.formats)
		if (!Scintilla::Internal::UTF8IsValid(format.family))
			return false;
	for (const auto &link : state.links)
		if (!ClipboardImport::webTarget(link.target))
			return false;
	for (const auto &entry : state.blocks) {
		const size_t start = static_cast<size_t>(entry.first);
		if (start > text.size() || !validParagraph(entry.second) ||
			(start && text[start-1] != '\n' && !(text[start-1] == '\r' &&
				(start == text.size() || text[start] != '\n'))))
			return false;
	}
	return true;
}

void putSize(std::string &out, size_t value) {
	for (size_t i=0; i<4; ++i)
		out.push_back(static_cast<char>(value >> (8*i)));
}

size_t readSize(View data) {
	size_t value = 0;
	for (size_t i=0; i<4; ++i)
		value |= static_cast<size_t>(static_cast<unsigned char>(data[i])) << (8*i);
	return value;
}

std::optional<Fragment> readNative(View data, View plain) {
	if (data.size() < 17 || data.size() > clipboardNativeLimit || data.substr(0,8) != nativeMagic)
		return {};
	const auto textLength = readSize(data.substr(8));
	const auto stateLength = readSize(data.substr(12));
	const unsigned flags = static_cast<unsigned char>(data[16]);
	data.remove_prefix(17);
	if (flags > 3 || textLength > data.size() || stateLength != data.size()-textLength)
		return {};
	Fragment result;
	result.firstComplete = (flags & 1) != 0;
	result.lastComplete = (flags & 2) != 0;
	result.text = data.substr(0,textLength);
	if (!decode(std::string(data.substr(textLength)), result.state, static_cast<Position>(textLength)) ||
		!validFragment(result) || (!plain.empty() && plainProjection(result) != plain))
		return {};
	return result;
}

// External representations may use LF or CR for a CRLF, a nonbreaking
// space for a space and optional trailing row delimiters. Never match on
// substrings or strip literal numeric prefixes from user text.
bool equivalent(View source, View plain) {
	auto next = [](View &s) {
		char c = s.front();
		s.remove_prefix(1);
		if (c == '\r') {
			if (!s.empty() && s.front() == '\n')
				s.remove_prefix(1);
			return '\n';
		}
		if (c == '\xc2' && !s.empty() && s.front() == '\xa0') {
			s.remove_prefix(1);
			return ' ';
		}
		return c;
	};
	while (!source.empty() && !plain.empty()) {
		const char a = next(source), b = next(plain);
		if (a != b && !(a == ' ' && b == '\t'))
			return false;
	}
	return (source.empty() && (plain.empty() || plain == "\n" || plain == "\r\n" || plain == "\r")) ||
		(plain.empty() && (source == "\n" || source == "\r\n" || source == "\r"));
}

bool matchPlain(Fragment &fragment, View plain) {
	if (plain.empty() || fragment.text == plain)
		return true;
	// Some RTF generators close their last paragraph with \par while
	// omitting that terminator from the Unicode flavor. Clip this single
	// sentinel before remapping spans. A trailing styled span must not
	// create a zero-length transformation or discard the earlier styles.
	if (!fragment.text.empty() && fragment.text.back()=='\n' && plain.back()!='\n' && plain.back()!='\r') {
		fragment.text.pop_back();
		if (!fragment.text.empty() && fragment.text.back()=='\r')
			fragment.text.pop_back();
		if (fragment.text.empty())
			return false;
		const auto end = static_cast<Position>(fragment.text.size());
		auto clip = [end](auto &ranges) {
			while (!ranges.empty() && ranges.back().start >= end)
				ranges.pop_back();
			if (!ranges.empty())
				ranges.back().end = std::min(end, ranges.back().end);
		};
		clip(fragment.state.runs);
		clip(fragment.state.links);
		fragment.state.blocks.erase(fragment.state.blocks.upper_bound(end),fragment.state.blocks.end());
	}
	const bool lists = std::any_of(fragment.state.blocks.begin(), fragment.state.blocks.end(),
		[](const auto &item) { return item.second.kind != 0; });
	if (lists)
		return equivalent(plainProjection(fragment), plain) || equivalent(fragment.text, plain);
	if (!equivalent(fragment.text, plain))
		return false;
	// Preserve the exact plain bytes while moving all ranges together.
	size_t cursor = 0;
	const bool ok = convertFragment(fragment, [&](View part) {
		const size_t start = cursor;
		for (size_t i = 0; i < part.size() && cursor < plain.size(); ++i) {
			if ((part[i] == '\xc2' && part.substr(i,2) == "\xc2\xa0") || part.substr(i,2) == "\r\n")
				++i;
			cursor += plain.substr(cursor,2) == "\xc2\xa0" || plain.substr(cursor,2) == "\r\n" ? 2 : 1;
		}
		return plain.substr(start, cursor-start);
	});
	if (ok)
		fragment.text = plain;
	return ok;
}

struct Marker {
	Position start;
	std::string label;
};
std::vector<Marker> markers(const Fragment &fragment, View bullet) {
	std::map<int,ListSequence> sequences;
	std::vector<Marker> result;
	for (const auto &entry : fragment.state.blocks) {
		const auto &p = entry.second;
		if (p.kind && entry.first >= 0 && static_cast<size_t>(entry.first) <= fragment.text.size()) {
			auto label = sequences[p.listId].next(p);
			if (p.kind == 1) label = bullet;
			if (p.kind != 3 && p.level > 0 && p.level <= 8)
				label.insert(0,static_cast<size_t>(p.level)*2,' ');
			result.push_back({entry.first, label + ' '});
		}
	}
	return result;
}

std::string insertMarkers(View text, const std::vector<Marker> &labels) {
	std::string result;
	result.reserve(text.size());
	size_t from = 0;
	for (const auto &item : labels) {
		const auto pos = static_cast<size_t>(item.start);
		result += text.substr(from, pos-from);
		result += item.label;
		from = pos;
	}
	result += text.substr(from);
	return result;
}
} // namespace

std::string plainProjection(const Fragment &fragment) {
	return insertMarkers(fragment.text, markers(fragment, utf8Bullet));
}

Fragment materializeLabels(const Fragment &fragment, View bullet) {
	const auto labels = markers(fragment, bullet);
	if (labels.empty())
		return fragment;
	Fragment result;
	result.firstComplete = fragment.firstComplete;
	result.lastComplete = fragment.lastComplete;
	result.text = insertMarkers(fragment.text, labels);
	result.state.formats = fragment.state.formats;
	// Split spans crossing a generated marker. Invented characters must not
	// extend a hyperlink or acquire a selected character's formatting.
	auto project = [&](const auto &input, auto &output) {
		size_t i = 0;
		Position added = 0;
		for (auto span : input) {
			while (i < labels.size() && labels[i].start <= span.start)
				added += static_cast<Position>(labels[i++].label.size());
			while (i < labels.size() && labels[i].start < span.end) {
				auto part = span;
				part.start += added;
				part.end = labels[i].start + added;
				output.push_back(part);
				span.start = labels[i].start;
				added += static_cast<Position>(labels[i++].label.size());
			}
			span.start += added;
			span.end += added;
			output.push_back(std::move(span));
		}
	};
	project(fragment.state.runs, result.state.runs);
	project(fragment.state.links, result.state.links);
	size_t i = 0;
	Position added = 0;
	for (const auto &entry : fragment.state.blocks) {
		while (i < labels.size() && labels[i].start < entry.first)
			added += static_cast<Position>(labels[i++].label.size());
		auto p = entry.second;
		mergeBlock(p, {}, List);
		if (p != ParagraphStyle{})
			result.state.blocks.emplace(entry.first + added, p);
	}
	return result;
}

std::optional<Fragment> importFragment(const ClipboardData &data) {
	if (auto native = readNative(data.native, data.plain))
		return native;
	if (!data.legacy.empty() && data.legacy.size() <= clipboardNativeLimit && !data.plain.empty()) {
		Fragment fragment;
		fragment.text = data.plain;
		const size_t limit = data.legacyUTF16 ? Scintilla::Internal::UTF16Length(data.plain) : data.plain.size();
		if (decode(data.legacy, fragment.state, static_cast<Position>(limit)) && fitsV1(fragment.state) &&
			(!data.legacyUTF16 || ClipboardImport::toUtf8Offsets(fragment.state, data.plain)) &&
			validFragment(fragment))
			return fragment;
	}
	for (const bool html : {true, false}) {
		const View input = html ? data.html : data.rtf;
		if (input.empty() || input.size() > clipboardExternalLimit || input.find('\0') != View::npos)
			continue;
		Fragment fragment;
		if ((html ? ClipboardImport::parseHTML(input, fragment) : ClipboardImport::parseRTF(input, fragment)) &&
			matchPlain(fragment, data.plain) && validFragment(fragment) &&
			(hasUserFormatting(fragment.state) || data.plain.empty()))
			return fragment;
	}
	if (data.plain.empty() || data.plain.find('\0') != View::npos || !Scintilla::Internal::UTF8IsValid(data.plain))
		return {};
	return Fragment{data.plain, {}, false, false};
}

std::optional<ClipboardData> exportFragment(const Fragment &fragment) {
	if (!validFragment(fragment))
		return {};
	ClipboardData data;
	data.plain = plainProjection(fragment);
	if (fragment.text.size() <= clipboardNativeLimit) {
		const auto metadata = encode(fragment.state);
		State checked;
		if (metadata.empty() || !decode(metadata, checked, static_cast<Position>(fragment.text.size())))
			return {};
		if (metadata.size()+fragment.text.size()+17 <= clipboardNativeLimit) {
			data.native = nativeMagic;
			putSize(data.native, fragment.text.size());
			putSize(data.native, metadata.size());
			data.native.push_back(static_cast<char>((fragment.firstComplete ? 1 : 0) | (fragment.lastComplete ? 2 : 0)));
			data.native += fragment.text;
			data.native += metadata;
		}
		if (fragment.text.size() <= clipboardExternalLimit && checked.runs.size() + checked.links.size() <= ClipboardImport::maxRuns)
			ClipboardExport::write(fragment.text, checked, fragment.firstComplete, fragment.lastComplete, data);
	}
	return data;
}

std::string windowsHTML(std::string_view html) {
	if (html.empty())
		return {};
	std::string result = "Version:1.0\r\nStartHTML:0000000000\r\nEndHTML:0000000000\r\nStartFragment:0000000000\r\nEndFragment:0000000000\r\n";
	const auto start = result.size();
	result += html;
	constexpr std::string_view marker = "<!--StartFragment-->";
	auto first = result.find(marker, start);
	first = first == std::string::npos ? start : first + marker.size();
	auto last = result.find("<!--EndFragment-->", first);
	if (last == std::string::npos)
		last = result.size();
	auto field = [&](std::string_view key, size_t offset) {
		const auto value = std::to_string(offset);
		result.replace(result.find(key)+key.size()+10-value.size(), value.size(), value);
	};
	field("StartHTML:", start);
	field("EndHTML:", result.size());
	field("StartFragment:", first);
	field("EndFragment:", last);
	return result;
}
} // namespace NoteQu
