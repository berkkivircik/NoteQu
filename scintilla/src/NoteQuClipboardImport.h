// Copyright (C) 2026 Berk Kivircik.
// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "NoteQuTransfer.h"
#include <charconv>
#include <cmath>
#include <memory>
#include <optional>
#include <string_view>
#include "UniConversion.h"

namespace NoteQu::ClipboardImport {
using View = std::string_view;
constexpr size_t maxBytes = clipboardExternalLimit;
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

inline bool webTarget(const std::string &target) {
	if (!validLinkTarget(target) || target.find_first_of(" \"<>\\") != View::npos)
		return false;
	const auto scheme = lower(View(target).substr(0,8));
	const size_t prefix = scheme == "https://" ? 8 : scheme.substr(0,7) == "http://" ? 7 : 0;
	const auto authority = View(target).substr(prefix);
	return prefix && !authority.empty() && authority.find_first_of("/?#:") != 0;
}

// Accumulate UTF-8 offsets at emission time. No text from one representation
// is paired with positions computed against another representation.
class Builder {
	Formatting result;
	size_t linkBytes = 0;
public:
	std::string text;
	Position position() const noexcept { return static_cast<Position>(text.size()); }
	bool block(Position start, const ParagraphStyle &paragraph) {
		if (paragraph == ParagraphStyle{})
			return true;
		if (!validParagraph(paragraph) || result.state.blocks.size() >= maxRuns)
			return false;
		result.state.blocks[start] = paragraph;
		return true;
	}
	bool append(View value, const Format &format, const std::string &link = {}) {
		if (value.empty())
			return true;
		if (value.size() > maxBytes-text.size())
			return false;
		auto &state = result.state;
		const auto start = position();
		text += value;
		const auto end = position();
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
			else {
				linkBytes += link.size();
				if (linkBytes > maxBytes)
					return false;
				state.links.push_back({start, end, link});
			}
		}
		return state.formats.size() <= 4096 && state.runs.size() + state.links.size() <= maxRuns;
	}
	bool finish(Fragment &fragment) {
		if (text.empty())
			return false;
		fragment.text = std::move(text);
		fragment.state = std::move(result.state);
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

inline int cssLength(View value, const Format &font) {
	double n = 0;
	if (!decimal(value,n))
		return 0;
	if (value == "px") n *= 75;
	else if (value == "pt") n *= 100;
	else if (value == "cm") n *= 7200/2.54;
	else if (value == "in") n *= 7200;
	else if (value == "mm") n *= 720/2.54;
	else if (value == "em") n *= font.mask & Size ? font.size : 1200;
	else return 0;
	return static_cast<int>(std::round(std::clamp(n,-144000.,144000.)));
}

inline int number(View raw, int fallback=1) {
	int n = 0;
	if (raw.empty() || std::from_chars(raw.data(),raw.data()+raw.size(),n).ec != std::errc{})
		return fallback;
	return std::clamp(n,1,1000000);
}

struct Element {
	std::string tag;
	Format format;
	std::string link;
	ParagraphStyle paragraph;
	bool hidden = false, pre = false, firstItem = true, complete = false;
	int listKind = 0;
};

inline void declarations(Element &element, View css) {
	auto &f = element.format;
	auto &p = element.paragraph;
	while (!css.empty()) {
		auto v = take(css, ';');
		const auto key = lower(take(v, ':'));
		v = trim(v.substr(0, v.find('!')));
		if (v.empty())
			continue;
		const auto value = lower(v);
		if (key == "vertical-align") {
			f.mask |= Baseline;
			f.baseline = value == "super" ? 1 : value == "sub" ? -1 : 0;
		} else if (key == "font-variant" || key == "font-variant-caps") {
			f.mask |= SmallCaps;
			f.smallCaps = value == "small-caps";
		} else if (key == "letter-spacing") {
			f.mask |= Tracking;
			f.tracking = std::clamp(cssLength(value,f), -9600, 9600);
		} else if (key == "text-decoration-style") {
			f.underlineStyle = value == "double" ? 1 : value == "dotted" ? 2 :
				value == "dashed" ? 3 : value == "wavy" ? 4 : 0;
		} else if (key == "mso-style-textline-through" || key == "mso-double-strike") {
			f.doubleStrike = value == "double" || value == "yes";
			if (f.doubleStrike) {
				f.mask |= Strike;
				f.strike = true;
			}
		} else if (key == "text-align") {
			p.align = value == "center" ? 1 : value == "right" ? 2 : value == "justify" ? 3 : 0;
		} else if (key == "margin-left" || key == "padding-left") {
			p.left = std::max(0,cssLength(value,f));
		} else if (key == "margin-right" || key == "padding-right") {
			p.right = std::max(0,cssLength(value,f));
		} else if (key == "text-indent") {
			p.first = cssLength(value,f);
		} else if (key == "margin-top") {
			p.before = std::max(0,cssLength(value,f));
		} else if (key == "margin-bottom") {
			p.after = std::max(0,cssLength(value,f));
		} else if (key == "line-height") {
			View unit = value;
			double spacing = 0;
			if (decimal(unit, spacing) && spacing > 0) {
				if (unit.empty()) spacing *= 100;
				else if (unit != "%") spacing = cssLength(value,f)*100.0 / (f.mask & Size ? f.size : 1200);
				if (spacing > 0)
					p.lineSpacing = static_cast<int>(std::round(std::clamp(spacing,25.,1000.)));
			}
		} else if (key == "white-space") {
			element.pre = value.substr(0,3) == "pre";
		} else if (key == "list-style-type") {
			element.listKind = value == "lower-alpha" || value == "lower-latin" ? 4 :
				value == "upper-alpha" || value == "upper-latin" ? 5 :
				value == "lower-roman" ? 6 : value == "upper-roman" ? 7 : value == "decimal" ? 2 : 1;
		} else if ((key == "display" && value == "none") || (key == "mso-list" && value == "ignore")) {
			element.hidden = true;
		} else if (key == "mso-list" && value[0] == 'l') {
			const auto level = value.find("level");
			const auto lfo = value.find("lfo");
			if (level != View::npos) {
				p.listId = 1000001 + number(View(value).substr(lfo == View::npos ? 1 : lfo+3));
				p.level = std::min(8, number(View(value).substr(level+5))-1);
				p.kind = 2;
			}
		} else if (key == "font-family") {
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
			if (value.find("double") != View::npos) f.underlineStyle = 1;
			if (value.find("dotted") != View::npos) f.underlineStyle = 2;
			if (value.find("dashed") != View::npos) f.underlineStyle = 3;
			if (value.find("wavy") != View::npos) f.underlineStyle = 4;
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
	} else if (tag == "sub" || tag == "sup") {
		f.mask |= Baseline;
		f.baseline = tag == "sup" ? 1 : -1;
	} else if (tag == "mark") {
		f.mask |= Back;
		f.back = 0x00ffff;
	} else if (tag == "a") {
		const auto &href = attrs["href"];
		if (webTarget(href))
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
			declarations(e, it->second);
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
	if (!attrs["align"].empty())
		declarations(e, "text-align:" + attrs["align"]);
	declarations(e, attrs["style"]);
	return true;
}

// Read CF_HTML without creating a browser, loading referenced resources or running scripts.
inline bool parseHTML(View data, Fragment &out) {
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
	const auto selected = offset("StartSelection:");
	const auto selectionEnd = offset("EndSelection:");
	if (selected != View::npos || selectionEnd != View::npos) {
		if (selected == View::npos || selectionEnd == View::npos || selected < begin || selectionEnd > end)
			return false;
		begin = selected;
		end = selectionEnd;
	}
	if (begin < start || begin >= end || end > data.size())
		return false;
	Builder builder;
	size_t nodes = 0;
	bool hasParagraph = false, firstCell = true, pendingBreak = false;
	int listId = 0;
	auto newParagraph = [&](const Element &e) {
		if ((hasParagraph || !builder.text.empty()) && !builder.append("\n",{}))
			return false;
		if (builder.text.empty())
			out.firstComplete = e.complete;
		out.lastComplete = false;
		hasParagraph = true;
		pendingBreak = false;
		return !e.complete || builder.block(builder.position(),e.paragraph);
	};
	std::vector<Element> stack(1);
	Rules rules;
	// Bound repeated expansion of shared style rules in large spreadsheets.
	size_t remainingCss = 4 * maxBytes;
	const auto folded = lower(data);
	for (size_t pos = start; pos < end;) {
		if (++nodes > 4 * maxRuns)
			return false;
		if (data[pos] != '<') {
			const auto next = std::min(end, data.find('<', pos));
			const auto from = std::max(pos, begin);
			if (next > from && !stack.back().hidden) {
				auto decoded = entities(data.substr(from, next-from));
				const auto &element = stack.back();
				if (!element.pre && trim(decoded).empty() &&
					(decoded.find_first_of("\r\n\t") != View::npos || pendingBreak || builder.text.empty()))
					decoded.clear();
				if (!decoded.empty()) {
					if (pendingBreak && !newParagraph(Element{}))
						return false;
					if (!builder.append(decoded, element.format, element.link))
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
		const bool visible = open > begin && !stack.back().hidden;
		const bool paragraph = name == "p" || name == "div" || name == "li" || name == "tr" ||
			name == "pre" || (name.size() == 2 && name[0] == 'h' && name[1] >= '1' && name[1] <= '6');
		if (closing) {
			for (size_t n = stack.size()-1; n > 0; --n) {
				if (stack[n].tag == name) {
					if (visible && paragraph && !stack[n].hidden) {
						pendingBreak = true;
						out.lastComplete = stack[n].complete;
					}
					stack.resize(n);
					break;
				}
			}
			continue;
		}
		if (name == "object" || name == "embed" || name == "iframe" || name == "script")
			return false;
		if (name == "style" || name == "title" || name == "xml") {
			const auto close = folded.find("</" + name, pos);
			if (close == View::npos)
				return false;
			if (name == "style")
				readRules(rules, data.substr(pos,close-pos));
			pos = close;
			continue;
		}
		if (visible && name == "br" && !builder.append("\n",{}))
			return false;
		if (name == "br" || name == "hr" || name == "img" || name == "input" ||
			name == "meta" || name == "link" || name == "col" || name == "wbr" ||
			name == "base" || tag.back() == '/')
			continue;
		if (stack.size() >= 128 || name.size() > 128)
			return false;
		auto attrs = attributes(tag.substr(name.size()));
		Element element = stack.back();
		element.tag = name;
		element.complete = visible && (name == "li" || name == "p" || attrs["data-nq-block"] == "full");
		element.pre = element.pre || name == "pre";
		element.listKind = 0;
		if (!style(element, attrs, rules, remainingCss))
			return false;
		if (name == "ol" || name == "ul") {
			auto &p = element.paragraph;
			if (p.listId) {
				if (++p.level > 8)
					return false;
			} else {
				p.listId = ++listId;
				p.level = 0;
			}
			const auto &type = attrs["type"];
			p.kind = element.listKind ? element.listKind : name == "ul" ? 1 : type == "a" ? 4 : type == "A" ? 5 :
				type == "i" ? 6 : type == "I" ? 7 : type == "1" && attrs["data-nq-nested"] == "1" ? 3 : 2;
			p.start = number(attrs["start"]);
			element.firstItem = true;
		}
		if (name == "li" && element.paragraph.listId) {
			element.paragraph.restart = stack.back().firstItem || !attrs["value"].empty();
			stack.back().firstItem = false;
			if (!attrs["value"].empty())
				element.paragraph.start = number(attrs["value"]);
		}
		if (visible && !element.hidden) {
			if (paragraph) {
				if (name == "tr")
					firstCell = true;
				// A div often contains a p or a list with no intervening text.
				if (!(builder.text.empty() && !stack.back().complete && stack.back().tag == "div") &&
					!newParagraph(element))
					return false;
				if (builder.text.empty() && element.complete) {
					out.firstComplete = true;
					if (!builder.block(0,element.paragraph))
						return false;
				}
			} else if (name == "td" || name == "th") {
				if (!firstCell && !builder.append("\t",{}))
					return false;
				firstCell = false;
			}
		}
		stack.push_back(std::move(element));
	}
	return builder.finish(out);
}

} // namespace NoteQu::ClipboardImport
