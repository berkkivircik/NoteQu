// Copyright (C) 2026 Berk Kivircik.
// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "NoteQuClipboardImport.h"

namespace NoteQu::ClipboardImport {

// Inert RTF subset. Only text, paragraph/list definitions and HTTP(S)
// hyperlink results are exposed. No OLE objects, pictures or field actions
// are handed to an application or an external document reader.
class RTFReader {
	enum class Destination { body, ignore, font, color, instruction, listTable, listLevel, levelPattern, overrideTable };
	struct Group {
		Destination dest = Destination::body;
		Format format;
		ParagraphStyle paragraph;
		int font = -1, fallback = 1, spacing = 0;
		bool optional = false, hidden = false;
		std::string link;
	};
	struct Level { int kind = 2, start = 1; };
	using Levels = std::array<Level,9>;
	std::vector<Group> groups;
	Builder builder;
	std::vector<unsigned> colors;
	std::map<int, std::string> fonts;
	std::map<int,Levels> lists;
	std::map<int,int> overrides;
	Levels levels;
	std::map<std::pair<int,int>,bool> seen;
	int currentLevel = -1, currentList = 0, patternBytes = 0;
	unsigned color = 0;
	int codepage = 1252, skip = 0, high = 0;
	bool terminalCell = false, terminalRow = false;
	Position lineStart = 0;
	std::string pending, buffer;

	Group &group() { return groups.back(); }
	bool flush() {
		if (pending.empty())
			return true;
		const bool ok = builder.append(pending,group().format,group().link);
		pending.clear();
		return ok;
	}
	bool finishParagraph(bool full) {
		auto p = group().paragraph;
		if (p.listId) {
			const auto overrideIt = overrides.find(p.listId);
			const auto id = overrideIt == overrides.end() ? p.listId : overrideIt->second;
			if (auto it = lists.find(id); it != lists.end()) {
				const auto &level = it->second[p.level];
				p.kind = level.kind;
				p.start = level.start;
			} else p.kind = 2;
			p.restart = seen.emplace(std::make_pair(p.listId,p.level),true).second;
		}
		if (full || p.kind || lineStart > 0)
			return builder.block(lineStart,p);
		return true;
	}
	bool endLine() {
		if (!finishParagraph(true) || !builder.append("\n",{}))
			return false;
		lineStart = builder.position();
		return true;
	}
	bool emit(int scalar) {
		auto &g = group();
		if (g.dest == Destination::ignore || g.hidden || g.dest == Destination::listTable ||
			g.dest == Destination::listLevel || g.dest == Destination::levelPattern || g.dest == Destination::overrideTable)
			return true;
		if (scalar >= 0xd800 && scalar <= 0xdbff) {
			if (high) return false;
			high = scalar;
			return true;
		}
		if (high) {
			if (scalar < 0xdc00 || scalar > 0xdfff)
				return false;
			scalar = 0x10000 + ((high-0xd800)<<10) + scalar-0xdc00;
			high = 0;
		} else if (scalar <= 0 || (scalar >= 0xdc00 && scalar <= 0xdfff)) {
			return false;
		}
		char utf8[5]{};
		Scintilla::Internal::UTF8FromUTF32Character(scalar,utf8);
		if (g.dest == Destination::color) {
			if (scalar == ';') {
				if (colors.size() >= 16384) return false;
				colors.push_back(color);
				color = 0;
			}
		} else if (g.dest == Destination::font) {
			if (scalar == ';') {
				if (fonts.size() >= 4096) return false;
				if (g.font >= 0 && !trim(buffer).empty()) fonts[g.font] = trim(buffer);
				buffer.clear();
			} else if (buffer.size() < 256) buffer += utf8;
		} else if (g.dest == Destination::instruction) {
			if (buffer.size() > maxLinkTargetBytes + 80) return false;
			buffer += utf8;
		} else {
			if (terminalCell) {
				if (!builder.append("\t",{})) return false;
				terminalCell = false;
			}
			pending += utf8;
		}
		return true;
	}

	bool byte(unsigned c) {
		if (skip > 0) {
			--skip;
			return true;
		}
		if (group().dest == Destination::levelPattern) {
			// The first byte is the template size. Multiple following numeric
			// placeholders reference parent counters in a multilevel label.
			if (patternBytes++ && c < 9 && static_cast<int>(c) < currentLevel &&
					levels[currentLevel].kind == 2)
				levels[currentLevel].kind = 3;
			return true;
		}
		if (c < 128 || group().dest == Destination::ignore || group().dest == Destination::listLevel)
			return emit(static_cast<int>(c));
		// CP1254 differs from CP1252 only in these letters and reserved entries.
		if (codepage == 1254) {
			constexpr unsigned turkish[]{0xd0,0xdd,0xde,0xf0,0xfd,0xfe};
			constexpr int unicode[]{0x11e,0x130,0x15e,0x11f,0x131,0x15f};
			for (int i=0;i<6;++i) if (c == turkish[i]) return emit(unicode[i]);
		} else if (codepage != 1252) {
			return false;
		}
		constexpr int windows[]{0x20ac,0,0x201a,0x192,0x201e,0x2026,0x2020,0x2021,
			0x2c6,0x2030,0x160,0x2039,0x152,0,0x17d,0,0,0x2018,0x2019,0x201c,
			0x201d,0x2022,0x2013,0x2014,0x2dc,0x2122,0x161,0x203a,0x153,0,0x17e,0x178};
		return emit(c < 160 ? windows[c-128] : static_cast<int>(c));
	}

	bool control(View name, int n, bool parameter) {
		auto &g = group();
		const bool optional = g.optional;
		g.optional = false;
		if (name == "object" || name == "objdata" || name == "bin" || name == "filetbl" ||
			name == "datastore" || name == "pict" || name == "shppict" || name == "nonshppict")
			return false;
		if (g.dest == Destination::ignore) return true;
		if (name == "fonttbl") { g.dest = Destination::font; buffer.clear(); }
		else if (name == "colortbl") { g.dest = Destination::color; color = 0; }
		else if (name == "fldinst") { g.dest = Destination::instruction; buffer.clear(); }
		else if (name == "listtable") g.dest = Destination::listTable;
		else if (name == "listoverridetable") g.dest = Destination::overrideTable;
		else if (name == "leveltext" && g.dest == Destination::listLevel) {
			g.dest = Destination::levelPattern;
			patternBytes = 0;
		} else if (optional || name == "info" || name == "stylesheet" || name == "generator" ||
			name == "listtext" || name == "pntext" || name == "levelnumbers" || name == "leveltext" ||
			name == "header" || name == "footer" || name == "footnote" || name == "annotation" ||
			name == "xmlnstbl" || name == "themedata" || name == "colorschememapping") {
			g.dest = Destination::ignore;
		} else if (name == "uc") {
			if (n < 0 || n > 16) return false;
			g.fallback = n;
		} else if (name == "u") {
			if (!parameter || n < -32768 || n > 65535) return false;
			skip = g.fallback;
			return emit(n & 0xffff);
		} else if (g.dest == Destination::color) {
			if (n < 0 || n > 255) return false;
			if (name == "red") color |= n;
			else if (name == "green") color |= n << 8;
			else if (name == "blue") color |= n << 16;
		} else if (g.dest == Destination::font) {
			if (name == "f") { g.font = n; buffer.clear(); }
		} else if (g.dest == Destination::listTable) {
			if (name == "list") { currentLevel = -1; levels = {}; }
			if (name == "listlevel") {
				if (++currentLevel > 8) return false;
				g.dest = Destination::listLevel;
			}
			if (name == "listid") {
				if (lists.size() >= 4096) return false;
				lists[n] = levels;
			}
		} else if (g.dest == Destination::listLevel) {
			auto &level = levels[currentLevel];
			if (name == "levelstartat") level.start = std::clamp(n,1,1000000);
			if (name == "levelnfc")
				level.kind = n == 23 ? 1 : n == 1 ? 7 : n == 2 ? 6 : n == 3 ? 5 : n == 4 ? 4 : 2;
		} else if (g.dest == Destination::overrideTable) {
			if (name == "listid") currentList = n;
			if (name == "ls") {
				if (overrides.size() >= 4096) return false;
				overrides[n] = currentList;
			}
		} else if (g.dest == Destination::body) {
			auto &f = g.format;
			auto &p = g.paragraph;
			const bool on = !parameter || n != 0;
			if (name == "ansicpg") codepage = n;
			else if (name == "pard") { p = {}; g.spacing = 0; }
			else if (name == "plain") { f = {}; g.hidden = false; }
			else if (name == "v") g.hidden = on;
			else if (name == "par" || name == "row") {
				terminalCell = false;
				terminalRow = name == "row";
				return endLine();
			} else if (name == "cell") {
				if (terminalCell && !builder.append("\t",{})) return false;
				terminalCell = true;
			} else if (name == "line") return builder.append("\n",{});
			else if (name == "tab") return emit('\t');
			else if (name == "bullet") return emit(0x2022);
			else if (name == "endash") return emit(0x2013);
			else if (name == "emdash") return emit(0x2014);
			else if (name == "lquote") return emit(0x2018);
			else if (name == "rquote") return emit(0x2019);
			else if (name == "ldblquote") return emit(0x201c);
			else if (name == "rdblquote") return emit(0x201d);
			else if (name == "qc") p.align = 1;
			else if (name == "qr") p.align = 2;
			else if (name == "qj") p.align = 3;
			else if (name == "ql") p.align = 0;
			else if (name == "li" || name == "lin") p.left = std::clamp(n,0,28800)*5;
			else if (name == "ri" || name == "rin") p.right = std::clamp(n,0,28800)*5;
			else if (name == "fi") p.first = std::clamp(n,-28800,28800)*5;
			else if (name == "sa") p.after = std::clamp(n,0,28800)*5;
			else if (name == "sb") p.before = std::clamp(n,0,28800)*5;
			else if (name == "sl") g.spacing = std::clamp(n,0,2400);
			else if (name == "slmult" && n == 1 && g.spacing) p.lineSpacing = std::max(25,(g.spacing*100+120)/240);
			else if (name == "ls") p.listId = std::max(0,n);
			else if (name == "ilvl") p.level = std::clamp(n,0,8);
			else if (name == "b") { f.mask |= Bold; f.bold = on; }
			else if (name == "i") { f.mask |= Italic; f.italic = on; }
			else if (name == "scaps") { f.mask |= SmallCaps; f.smallCaps = on; }
			else if (name == "strike" || name == "striked") {
				f.mask |= Strike; f.strike = on; f.doubleStrike = on && name == "striked";
			} else if (name == "ul" || name == "ulnone" || name == "uldb" || name == "uld" || name == "uldash" ||
				name == "ulwave" || name == "ulw" || name == "ulth") {
				f.mask |= Underline; f.underline = on && name != "ulnone";
				f.underlineStyle = name == "uldb" ? 1 : name == "uld" ? 2 : name == "uldash" ? 3 : name == "ulwave" ? 4 : 0;
			} else if (name == "super" || name == "sub" || name == "nosupersub") {
				f.mask |= Baseline; f.baseline = name == "super" ? 1 : name == "sub" ? -1 : 0;
			} else if (name == "expndtw") { f.mask |= Tracking; f.tracking = std::clamp(n,-1920,1920)*5; }
			else if (name == "f" && fonts.count(n)) family(f,fonts[n]);
			else if (name == "fs") { f.mask |= Size; f.size = std::clamp(n,12,192)*50; }
			else if (name == "cf" || name == "cb" || name == "chcbpat" || name == "highlight") {
				const auto field = name == "cf" ? Fore : name == "highlight" ? Highlight : Back;
				if (!n) f.merge({},field);
				else if (n > 0 && static_cast<size_t>(n) < colors.size()) {
					f.mask |= field;
					if (field == Fore) f.fore = colors[n];
					else if (field == Highlight) f.highlight = colors[n];
					else f.back = colors[n];
				}
			}
		}
		return true;
	}

public:
	bool read(View input, Fragment &out) {
		if (input.substr(0,6) != "{\\rtf1") return false;
		size_t tokens = 0;
		while (!input.empty()) {
			const auto c = static_cast<unsigned char>(input.front());
			input.remove_prefix(1);
			if (c == '\r' || c == '\n') continue;
			if (c == '{') {
				if (++tokens > 8*maxRuns || groups.size() >= 128 || !flush()) return false;
				groups.push_back(groups.empty() ? Group{} : group());
				continue;
			}
			if (groups.empty()) return false;
			if (c == '}') {
				if (!flush()) return false;
				if (groups.size() == 1) {
					if (!trim(input).empty() || high) return false;
					// A final row delimiter closes its table, not an extra empty row.
					if (terminalRow && !builder.text.empty() && builder.position()==lineStart)
						builder.text.pop_back();
					else if (!finishParagraph(false)) return false;
					out.firstComplete = lineStart != 0 || group().paragraph.listId != 0;
					out.lastComplete = group().paragraph.listId != 0 && builder.position() != lineStart;
					return builder.finish(out);
				}
				const bool instruction = group().dest == Destination::instruction;
				groups.pop_back();
				if (instruction && group().dest == Destination::body) {
					View target = trim(buffer);
					if (lower(target.substr(0,9)) == "hyperlink") {
						target = trim(target.substr(9));
						if (!target.empty() && target.front() == '"') {
							target.remove_prefix(1);
							target = target.substr(0,target.find('"'));
						}
						if (webTarget(std::string(target))) group().link = target;
					}
					buffer.clear();
				}
				continue;
			}
			if (c != '\\') {
				if (!byte(c)) return false;
				continue;
			}
			if (++tokens > 8*maxRuns || input.empty()) return false;
			const auto symbol = input.front();
			input.remove_prefix(1);
			if (symbol == '\'') {
				if (input.size() < 2) return false;
				unsigned value = 0;
				const auto decoded = std::from_chars(input.data(),input.data()+2,value,16);
				if (decoded.ec != std::errc{} || decoded.ptr != input.data()+2 || !byte(value)) return false;
				input.remove_prefix(2);
			} else if (symbol == '\\' || symbol == '{' || symbol == '}') {
				if (!byte(symbol)) return false;
			} else if (symbol == '*') {
				group().optional = true;
			} else if (symbol == '~') {
				if (!byte(160)) return false;
			} else if ((symbol >= 'a' && symbol <= 'z') || (symbol >= 'A' && symbol <= 'Z')) {
				if (!flush()) return false;
				size_t length = 0;
				while (length < input.size() && ((input[length] >= 'a' && input[length] <= 'z') ||
					(input[length] >= 'A' && input[length] <= 'Z'))) ++length;
				if (length >= 64) return false;
				const View word(input.data()-1,length+1);
				input.remove_prefix(length);
				int value = 0;
				const bool parameter = !input.empty() && ((input[0] >= '0' && input[0] <= '9') || input[0] == '-');
				if (parameter) {
					const auto n = std::from_chars(input.data(),input.data()+input.size(),value);
					if (n.ec != std::errc{}) return false;
					input.remove_prefix(n.ptr-input.data());
				}
				if (!input.empty() && input[0] == ' ') input.remove_prefix(1);
				if (!control(word,value,parameter)) return false;
			}
		}
		return false;
	}
};

inline bool parseRTF(View input, Fragment &out) {
	return RTFReader{}.read(input,out);
}

} // namespace NoteQu::ClipboardImport
