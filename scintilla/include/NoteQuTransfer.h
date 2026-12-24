// Copyright (C) 2026 Berk Kivircik.
// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "NoteQuFormat.h"
#include <optional>
#include <string_view>

namespace NoteQu {

// Byte offsets refer to logical UTF-8 text until the native editor adapter
// converts a complete fragment to its destination code page and line endings.
struct Fragment {
	std::string text;
	State state;
	bool firstComplete = false;
	bool lastComplete = false;
};

struct ClipboardData {
	std::string native, html, rtf, plain;
	// Earlier macOS payloads use UTF-8 offsets. Earlier Windows payloads
	// count UTF-16 code units in CF_UNICODETEXT.
	std::string legacy;
	bool legacyUTF16 = false;
};

inline constexpr size_t clipboardExternalLimit = 16 * 1024 * 1024;
inline constexpr size_t clipboardNativeLimit = 64 * 1024 * 1024;

std::optional<Fragment> importFragment(const ClipboardData &data);
std::optional<ClipboardData> exportFragment(const Fragment &fragment);
std::string plainProjection(const Fragment &fragment);
inline constexpr std::string_view utf8Bullet = "\xe2\x80\xa2";
Fragment materializeLabels(const Fragment &fragment, std::string_view bullet = utf8Bullet);
std::string windowsHTML(std::string_view html);

// Transform independent, complete character spans once. A position common to
// several attributes must receive exactly the same destination offset.
template <typename Convert>
bool convertFragment(Fragment &fragment, Convert convert) {
	std::vector<Position> offsets{0, static_cast<Position>(fragment.text.size())};
	for (const auto &run : fragment.state.runs) {
		offsets.push_back(run.start);
		offsets.push_back(run.end);
	}
	for (const auto &link : fragment.state.links) {
		offsets.push_back(link.start);
		offsets.push_back(link.end);
	}
	for (const auto &block : fragment.state.blocks)
		offsets.push_back(block.first);
	std::sort(offsets.begin(), offsets.end());
	offsets.erase(std::unique(offsets.begin(), offsets.end()), offsets.end());
	if (offsets.front() < 0 || static_cast<size_t>(offsets.back()) > fragment.text.size())
		return false;
	std::vector<Position> mapped{0};
	std::string text;
	text.reserve(fragment.text.size());
	for (size_t i = 1; i < offsets.size(); ++i) {
		const auto part = std::string_view(fragment.text).substr(static_cast<size_t>(offsets[i-1]),
			static_cast<size_t>(offsets[i] - offsets[i-1]));
		const auto result = convert(part);
		if (result.empty())
			return false;
		text += result;
		mapped.push_back(static_cast<Position>(text.size()));
	}
	auto remap = [&](Position pos) {
		return mapped[std::lower_bound(offsets.begin(), offsets.end(), pos) - offsets.begin()];
	};
	for (auto &run : fragment.state.runs) {
		run.start = remap(run.start);
		run.end = remap(run.end);
	}
	for (auto &link : fragment.state.links) {
		link.start = remap(link.start);
		link.end = remap(link.end);
	}
	Blocks blocks;
	for (const auto &block : fragment.state.blocks)
		blocks.emplace(remap(block.first), block.second);
	fragment.state.blocks = std::move(blocks);
	fragment.text = std::move(text);
	return true;
}
} // namespace NoteQu
