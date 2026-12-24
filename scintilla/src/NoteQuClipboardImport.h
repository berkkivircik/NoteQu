// Copyright (C) 2026 Berk Kivircik.
// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "NoteQuFormat.h"
#include <charconv>
#include <cmath>
#include <memory>
#include <optional>
#include <string_view>
#include "UniConversion.h"

namespace NoteQu::ClipboardImport {
using View = std::string_view;
constexpr size_t maxBytes = 16 * 1024 * 1024;
constexpr size_t maxRuns = 100000;

inline View trim(View v) {
	constexpr View space = " \t\r\n\f";
	const auto start = v.find_first_not_of(space);
	return start == View::npos ? View{} : v.substr(start, v.find_last_not_of(space) - start + 1);
}

inline std::string lower(View v) {
	std::string result(v);
	for (auto &c : result)
		if (c >= 'A' && c <= 'Z')
			c += 'a' - 'A';
	return result;
}

inline View take(View &v, char delimiter) {
	const auto end = v.find(delimiter);
	const View first = v.substr(0, end);
	v.remove_prefix(end == View::npos ? v.size() : end + 1);
	return trim(first);
}

// Keep UTF-16 indices even where wchar_t is 32 bits. AppKit NSRange and
// the Windows clipboard both count surrogate pairs as two positions.
inline std::wstring wide(View v) {
	using namespace Scintilla::Internal;
	if (!UTF8IsValid(v))
		return {};
	std::wstring out(UTF16Length(v), 0);
	UTF16FromUTF8(v, out.data(), out.size());
	return out;
}

// A range cannot split a code point or the two bytes of one CRLF.
// Otherwise converting line endings per range would count one break twice.
inline bool validBoundaries(const State &state, View text) {
	auto boundary = [text](Position offset) {
		if (offset < 0 || static_cast<size_t>(offset) > text.size())
			return false;
		const auto pos = static_cast<size_t>(offset);
		return !pos || pos == text.size() ||
			(!Scintilla::Internal::UTF8IsTrailByte(static_cast<unsigned char>(text[pos])) &&
			 !(text[pos - 1] == '\r' && text[pos] == '\n'));
	};
	auto valid = [&](const auto &range) { return boundary(range.start) && boundary(range.end); };
	return std::all_of(state.runs.begin(), state.runs.end(), valid) &&
		std::all_of(state.links.begin(), state.links.end(), valid);
}

inline bool toUtf8Offsets(State &state, View text) {
	using namespace Scintilla::Internal;
	auto convert = [text](auto &ranges) {
		size_t bytes = 0;
		Position units = 0;
		auto advance = [&](Position &offset) {
			if (offset < units)
				return false;
			while (units < offset && bytes < text.size()) {
				const auto width = UTF8BytesOfLead[static_cast<unsigned char>(text[bytes])];
				units += width == 4 ? 2 : 1;
				bytes += width;
			}
			if (units != offset || bytes > text.size())
				return false;
			offset = static_cast<Position>(bytes);
			return true;
		};
		for (auto &range : ranges)
			if (!advance(range.start) || !advance(range.end))
				return false;
		return true;
	};
	return UTF8IsValid(text) && convert(state.runs) && convert(state.links);
}

// The Unicode clipboard flavor owns the text. Match visible characters in order,
// allowing Office table delimiters and browser whitespace to differ from markup.
class Builder {
	std::wstring_view plain;
	size_t cursor = 0;
	Formatting result;
	static bool space(wchar_t c) noexcept {
		return c == 160 || c == ' ' || (c >= '\t' && c <= '\r') || (c >= 0x2000 && c <= 0x200a);
	}
public:
	explicit Builder(std::wstring_view text) : plain(text) {}
	bool append(std::wstring_view text, const Format &format, const std::string &link = {}) {
		size_t first = plain.size();
		for (const auto c : text) {
			if (space(c)) {
				// Leave line and cell separators to the source text. A style must never split CRLF.
				if (c == '\r' || c == '\n' || c == '\t')
					continue;
				if (cursor < plain.size() && (plain[cursor] == c ||
					((plain[cursor] == ' ' || plain[cursor] == 160) && (c == ' ' || c == 160)))) {
					first = std::min(first, cursor);
					++cursor;
				}
				continue;
			}
			while (cursor < plain.size() && space(plain[cursor]))
				++cursor;
			if (cursor == plain.size() || plain[cursor] != c)
				return false;
			first = std::min(first, cursor++);
		}
		if (first == plain.size())
			return true;
		auto &state = result.state;
		const auto start = static_cast<Position>(first);
		const auto end = static_cast<Position>(cursor);
		if (format.mask) {
			const unsigned id = result.intern(format);
			if (!state.runs.empty() && state.runs.back().end == start && state.runs.back().style == id)
				state.runs.back().end = end;
			else
				state.runs.push_back({start, end, id});
		}
		if (!link.empty()) {
			if (!state.links.empty() && state.links.back().end == start && state.links.back().target == link)
				state.links.back().end = end;
			else
				state.links.push_back({start, end, link});
		}
		return state.formats.size() <= 4096 && state.runs.size() + state.links.size() <= maxRuns;
	}
	bool finish(State &state) {
		while (cursor < plain.size() && space(plain[cursor]))
			++cursor;
		if (cursor != plain.size() || (result.state.runs.empty() && result.state.links.empty()))
			return false;
		state = std::move(result.state);
		return true;
	}
};

inline std::string entities(View text) {
	static const std::map<View, unsigned> names = {
		{"amp",38},{"lt",60},{"gt",62},{"quot",34},{"apos",39},{"nbsp",160},{"copy",169},
		{"reg",174},{"trade",8482},{"hellip",8230},{"ndash",8211},{"mdash",8212},{"bull",8226},
		{"lsquo",8216},{"rsquo",8217},{"ldquo",8220},{"rdquo",8221},{"euro",8364},{"middot",183}
	};
	std::string result;
	while (!text.empty()) {
		const auto amp = text.find('&');
		result += text.substr(0, amp);
		if (amp == View::npos)
			break;
		text.remove_prefix(amp + 1);
		const auto semicolon = text.substr(0, 24).find(';');
		unsigned code = 0;
		if (semicolon != View::npos) {
			auto key = text.substr(0, semicolon);
			if (!key.empty() && key.front() == '#') {
				key.remove_prefix(1);
				const bool hex = !key.empty() && (key.front() == 'x' || key.front() == 'X');
				if (hex)
					key.remove_prefix(1);
				auto parsed = std::from_chars(key.data(), key.data()+key.size(), code, hex ? 16 : 10);
				if (parsed.ec != std::errc{} || parsed.ptr != key.data()+key.size())
					code = 0;
			} else if (auto it = names.find(key); it != names.end()) {
				code = it->second;
			}
		}
		if (!code || code > 0x10ffff || (code >= 0xd800 && code <= 0xdfff)) {
			result += '&';
			continue;
		}
		char bytes[5]{};
		Scintilla::Internal::UTF8FromUTF32Character(static_cast<int>(code), bytes);
		result += bytes;
		text.remove_prefix(semicolon+1);
	}
	return result;
}

// CSS decimals use a period regardless of the current system locale.
// Floating-point from_chars is unavailable on older Apple deployment targets.
inline bool decimal(View &v, double &number) {
	size_t n = 0;
	if (!v.empty() && (v[0] == '+' || v[0] == '-'))
		++n;
	bool digit = false;
	double scale = 0;
	number = 0;
	for (; n < v.size(); ++n) {
		if (v[n] == '.' && !scale) {
			scale = 0.1;
			continue;
		}
		if (v[n] < '0' || v[n] > '9')
			break;
		digit = true;
		if (scale) {
			number += (v[n] - '0') * scale;
			scale *= 0.1;
		} else {
			number = number * 10 + (v[n] - '0');
		}
	}
	if (!digit || !std::isfinite(number))
		return false;
	if (v[0] == '-')
		number = -number;
	v.remove_prefix(n);
	return true;
}

inline std::optional<unsigned> color(View raw) {
	const auto normalized = lower(trim(raw));
	View v(normalized);
	static const std::map<View, unsigned> named = {
		{"black",0},{"white",0xffffff},{"red",0xff0000},{"blue",0xff},{"green",0x008000},
		{"yellow",0xffff00},{"lime",0x00ff00},{"navy",0x80},{"maroon",0x800000},{"purple",0x800080},
		{"aqua",0xffff},{"cyan",0xffff},{"teal",0x8080},{"silver",0xc0c0c0},{"gray",0x808080},
		{"grey",0x808080},{"magenta",0xff00ff},{"fuchsia",0xff00ff},{"orange",0xffa500},
		{"pink",0xffc0cb},{"olive",0x808000},{"gold",0xffd700},{"rebeccapurple",0x663399}
	};
	unsigned rgb = 0;
	if (auto it = named.find(v); it != named.end()) {
		rgb = it->second;
	} else if (!v.empty() && v.front() == '#') {
		v.remove_prefix(1);
		if (v.size() == 8 && v.substr(6) == "ff")
			v = v.substr(0, 6);
		if (v.size() != 3 && v.size() != 6)
			return {};
		auto parsed = std::from_chars(v.data(), v.data()+v.size(), rgb, 16);
		if (parsed.ec != std::errc{} || parsed.ptr != v.data()+v.size())
			return {};
		if (v.size() == 3)
			rgb = ((rgb & 0xf00) << 8 | (rgb & 0xf0) << 4 | (rgb & 0xf)) * 17;
	} else if (v.substr(0,4) == "rgb(" || v.substr(0,5) == "rgba(") {
		v.remove_prefix(v.find('(')+1);
		for (int i = 0; i < 3; ++i) {
			v = trim(v);
			if (v.empty())
				return {};
			double channel = 0;
			if (!decimal(v, channel))
				return {};
			if (v.substr(0,1) == "%") {
				channel *= 2.55;
				v.remove_prefix(1);
			}
			rgb = (rgb << 8) | static_cast<unsigned>(std::clamp(channel, 0., 255.) + 0.5);
			v = trim(v);
			if (v.substr(0,1) == "," || v.substr(0,1) == "/")
				v.remove_prefix(1);
		}
		v = trim(v);
		if (v != ")" && v != "1)" && v != "1.0)" && v != "100%)")
			return {};
	} else {
		return {};
	}
	return (rgb >> 16) | (rgb & 0xff00) | ((rgb & 255) << 16);
}

inline void family(Format &f, View value) {
	auto name = take(value, ',');
	if (name.size() >= 2 && (name.front() == '"' || name.front() == '\'') && name.back() == name.front())
		name = trim(name.substr(1, name.size()-2));
	if (!name.empty() && name.size() <= 256) {
		f.mask |= Family;
		f.family = name;
	}
}

inline bool fontSize(Format &f, View v) {
	if (v.empty())
		return false;
	double size = 0;
	if (!decimal(v, size) || size <= 0)
		return false;
	const auto unit = lower(trim(v));
	if (unit == "pt")
		size *= 100;
	else if (unit == "px")
		size *= 75;
	else if (unit == "em" || unit == "%")
		size *= (f.mask & Size ? f.size : 1200) / (unit == "%" ? 100. : 1.);
	else if (unit == "rem")
		size *= 1200;
	else
		return false;
	f.mask |= Size;
	f.size = static_cast<int>(std::clamp(size, 600., 9600.) + 0.5);
	return true;
}

inline void declarations(Format &f, View css) {
	while (!css.empty()) {
		auto v = take(css, ';');
		const auto key = lower(take(v, ':'));
		v = trim(v.substr(0, v.find('!')));
		if (v.empty())
			continue;
		const auto value = lower(v);
		if (key == "font-family") {
			family(f, v);
		} else if (key == "font-size") {
			fontSize(f, v);
		} else if (key == "font-weight") {
			int weight = 0;
			std::from_chars(v.data(), v.data()+v.size(), weight);
			f.mask |= Bold;
			f.bold = value == "bold" || value == "bolder" || weight >= 600;
		} else if (key == "font-style") {
			f.mask |= Italic;
			f.italic = value == "italic" || value == "oblique";
		} else if (key == "text-decoration" || key == "text-decoration-line") {
			f.mask |= Underline | Strike;
			f.underline = value.find("underline") != std::string::npos;
			f.strike = value.find("line-through") != std::string::npos;
		} else if (key == "font") {
			while (!v.empty()) {
				auto token = take(v, ' ');
				v = trim(v);
				if (fontSize(f, token.substr(0,token.find('/')))) {
					family(f, v);
					break;
				}
				const auto word = lower(token);
				if (word == "bold" || word == "700") {
					f.mask |= Bold;
					f.bold = true;
				} else if (word == "italic" || word == "oblique") {
					f.mask |= Italic;
					f.italic = true;
				}
			}
		} else if (key == "color" || key == "background-color" || key == "background" || key == "mso-highlight") {
			if (const auto rgb = color(v)) {
				if (key == "color") {
					f.mask |= Fore;
					f.fore = *rgb;
				} else if (key == "mso-highlight") {
					f.mask |= Highlight;
					f.highlight = *rgb;
				} else {
					f.mask |= Back;
					f.back = *rgb;
				}
			}
		}
	}
}

using Attributes = std::map<std::string, std::string>;
inline Attributes attributes(View tag) {
	Attributes attrs;
	while (!(tag = trim(tag)).empty()) {
		const auto n = tag.find_first_of(" \t\r\n=/");
		if (n == 0 || n == View::npos)
			break;
		const auto name = lower(tag.substr(0, n));
		tag = trim(tag.substr(n));
		if (tag.empty() || tag.front() != '=')
			continue;
		tag = trim(tag.substr(1));
		if (tag.empty())
			break;
		if (tag.front() == '"' || tag.front() == '\'') {
			const char quote = tag.front();
			tag.remove_prefix(1);
			attrs[name] = entities(take(tag, quote));
		} else {
			const auto end = tag.find_first_of(" \r\n\t");
			attrs[name] = entities(tag.substr(0, end));
			tag.remove_prefix(end == View::npos ? tag.size() : end);
		}
	}
	return attrs;
}

using Rules = std::map<std::string, std::string>;
inline void readRules(Rules &rules, View sheet) {
	while (!sheet.empty()) {
		auto selectors = take(sheet, '{');
		auto body = take(sheet, '}');
		if (selectors.substr(0,4) == "<!--")
			selectors = trim(selectors.substr(4));
		const auto comment = selectors.rfind("*/");
		if (comment != View::npos)
			selectors = trim(selectors.substr(comment+2));
		while (!selectors.empty()) {
			const auto key = take(selectors, ',');
			if (!key.empty() && key.size() < 128 && body.size() < 8192 && rules.size() < 8192) {
				auto &rule = rules[lower(key)];
				if (rule.size() + body.size() <= 8192) {
					rule += body;
					rule += ';';
				}
			}
		}
	}
}

struct Element {
	std::string tag;
	Format format;
	std::string link;
};

inline bool style(Element &e, Attributes &attrs, const Rules &rules, size_t &remainingCss) {
	auto &f = e.format;
	const auto &tag = e.tag;
	if (tag.size() == 2 && tag[0] == 'h' && tag[1] >= '1' && tag[1] <= '6') {
		constexpr double scales[] = {2., 1.5, 1.17, 1., 0.83, 0.67};
		const int base = f.mask & Size ? f.size : 1200;
		f.size = std::clamp(static_cast<int>(base * scales[tag[1]-'1'] + 0.5), 600, 9600);
		f.mask |= Bold | Size;
		f.bold = true;
	} else if (tag == "b" || tag == "strong" || tag == "th") {
		f.mask |= Bold;
		f.bold = true;
	} else if (tag == "i" || tag == "em") {
		f.mask |= Italic;
		f.italic = true;
	} else if (tag == "u" || tag == "ins") {
		f.mask |= Underline;
		f.underline = true;
	} else if (tag == "del" || tag == "s" || tag == "strike") {
		f.mask |= Strike;
		f.strike = true;
	} else if (tag == "mark") {
		f.mask |= Back;
		f.back = 0x00ffff;
	} else if (tag == "a") {
		const auto &href = attrs["href"];
		const auto scheme = lower(View(href).substr(0, 8));
		if ((scheme == "https://" || scheme.substr(0, 7) == "http://") && validLinkTarget(href))
			e.link = href;
	} else if (tag == "font") {
		family(f, attrs["face"]);
		if (const auto rgb = color(attrs["color"])) {
			f.mask |= Fore;
			f.fore = *rgb;
		}
		const auto &size = attrs["size"];
		if (size.size() == 1 && size[0] >= '1' && size[0] <= '7') {
			constexpr int sizes[] = {800,1000,1200,1400,1800,2400,3600};
			f.mask |= Size;
			f.size = sizes[size[0]-'1'];
		}
	}
	if (const auto rgb = color(attrs["bgcolor"])) {
		f.mask |= Back;
		f.back = *rgb;
	}
	auto apply = [&](const std::string &selector) {
		if (const auto it = rules.find(selector); it != rules.end()) {
			if (it->second.size() > remainingCss)
				return false;
			remainingCss -= it->second.size();
			declarations(f, it->second);
		}
		return true;
	};
	if (!apply(tag))
		return false;
	View classes = attrs["class"];
	while (!classes.empty()) {
		const auto name = "." + lower(take(classes, ' '));
		if (!apply(name) || !apply(tag + name))
			return false;
	}
	declarations(f, attrs["style"]);
	return true;
}

// Read CF_HTML without creating a browser, loading referenced resources or running scripts.
inline bool html(View data, std::wstring_view plain, State &state, std::string *extract = nullptr) {
	const auto start = data.find('<');
	if (start == View::npos)
		return false;
	const auto header = data.substr(0, start);
	auto offset = [&](View key) {
		size_t n = View::npos;
		const auto p = header.find(key);
		if (p != View::npos) {
			const View value = trim(header.substr(p + key.size()));
			if (!value.empty())
				std::from_chars(value.data(), value.data()+value.size(), n);
		}
		return n;
	};
	size_t begin = offset("StartFragment:");
	size_t end = offset("EndFragment:");
	if (begin == View::npos || end == View::npos) {
		constexpr View markerText = "<!--StartFragment-->";
		const auto marker = data.find(markerText);
		begin = marker == View::npos ? start : marker + markerText.size();
		end = data.find("<!--EndFragment-->", begin);
		if (end == View::npos)
			end = data.size();
	}
	if (begin >= end || end > data.size())
		return false;
	Builder builder(plain);
	std::vector<Element> stack(1);
	Rules rules;
	// Bound repeated expansion of shared style rules in large spreadsheets.
	size_t remainingCss = 4 * maxBytes;
	const auto folded = lower(data);
	for (size_t pos = start; pos < end;) {
		if (data[pos] != '<') {
			const auto next = std::min(end, data.find('<', pos));
			const auto from = std::max(pos, begin);
			if (next > from) {
				const auto decoded = entities(data.substr(from, next-from));
				if (extract) {
					if (!trim(decoded).empty() || decoded.find_first_of("\r\n\t") == View::npos)
						extract->append(decoded);
				} else {
					const auto text = wide(decoded);
					if (text.empty() || !builder.append(text, stack.back().format, stack.back().link))
						return false;
				}
			}
			pos = next;
			continue;
		}
		if (data.substr(pos,4) == "<!--") {
			const auto close = data.find("-->",pos+4);
			if (close == View::npos)
				return false;
			pos = close+3;
			continue;
		}
		const auto open = ++pos;
		char quote = 0;
		for (; pos < data.size(); ++pos) {
			const char c = data[pos];
			if (quote) {
				if (c == quote)
					quote = 0;
			} else if (c == '"' || c == '\'') {
				quote = c;
			} else if (c == '>') {
				break;
			}
		}
		if (pos == data.size() || pos-open > 65536)
			return false;
		auto tag = trim(data.substr(open, pos-open));
		++pos;
		if (tag.empty() || tag.front() == '!' || tag.front() == '?')
			continue;
		const bool closing = tag.front() == '/';
		if (closing)
			tag.remove_prefix(1);
		const auto name = lower(tag.substr(0, tag.find_first_of(" \t\r\n/")));
		if (extract && open > begin) {
			if (!closing && name == "br") {
				*extract += '\n';
			} else if (closing && (name == "td" || name == "th")) {
				*extract += '\t';
			} else if (closing && (name == "tr" || name == "div" || name == "p" || name == "li")) {
				if (name == "tr" && !extract->empty() && extract->back() == '\t')
					extract->pop_back();
				if (!extract->empty() && extract->back() != '\n')
					*extract += '\n';
			}
		}
		if (closing) {
			for (size_t n = stack.size()-1; n > 0; --n) {
				if (stack[n].tag == name) {
					stack.resize(n);
					break;
				}
			}
			continue;
		}
		if (name == "style" || name == "script" || name == "title" || name == "xml") {
			const auto close = folded.find("</" + name, pos);
			if (close == View::npos)
				return false;
			if (name == "style")
				readRules(rules, data.substr(pos,close-pos));
			pos = close;
			continue;
		}
		if (name == "br" || name == "hr" || name == "img" || name == "input" ||
			name == "meta" || name == "link" || name == "col" || name == "wbr" ||
			name == "base" || tag.back() == '/')
			continue;
		if (stack.size() >= 128 || name.size() > 128)
			return false;
		auto attrs = attributes(tag.substr(name.size()));
		Element element{name, stack.back().format, stack.back().link};
		if (!style(element, attrs, rules, remainingCss))
			return false;
		stack.push_back(std::move(element));
	}
	if (extract) {
		if (!extract->empty() && extract->back() == '\n')
			extract->pop_back();
		return !extract->empty() && extract->find('\0') == std::string::npos &&
			Scintilla::Internal::UTF8IsValid(*extract);
	}
	return builder.finish(state);
}

// A pasteboard without a plain-text flavor needs its own visible text first.
// Reuse the same inert tokenizer for extraction and for matching attributes.
inline bool htmlOnly(View source, std::string &text, State &state) {
	std::string extracted;
	if (!html(source, {}, state, &extracted))
		return false;
	State imported;
	if (html(source, wide(extracted), imported) && !toUtf8Offsets(imported, extracted))
		return false;
	state = std::move(imported);
	text = std::move(extracted);
	return true;
}

} // namespace NoteQu::ClipboardImport
