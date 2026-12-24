// Copyright (C) 2026 Berk Kivircik.
// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "NoteQuTransfer.h"
#include "UniConversion.h"

namespace NoteQu::ClipboardExport {
using View = std::string_view;
using std::to_string;

inline std::string escaped(View text) {
	std::string out;
	for (char c : text) {
		switch (c) {
		case '&': out += "&amp;"; break;
		case '<': out += "&lt;"; break;
		case '>': out += "&gt;"; break;
		case '"': out += "&quot;"; break;
		case '\'': out += "&#39;"; break;
		default: out += c; break;
		}
	}
	return out;
}

inline std::string rtfText(View text) {
	std::string out;
	while (!text.empty()) {
		const auto c = static_cast<unsigned char>(text.front());
		if (c < 128) {
			if (c == '\t')
				out += "\\tab ";
			else if (c < 32)
				out += "\\u"+to_string(c)+"?";
			else {
				if (c == '{' || c == '}' || c == '\\')
					out += '\\';
				out += static_cast<char>(c);
			}
			text.remove_prefix(1);
		} else {
			const auto scalar = Scintilla::Internal::UnicodeFromUTF8(text);
			wchar_t units[2]{};
			const auto count = Scintilla::Internal::UTF16FromUTF32Character(scalar,units);
			for (unsigned i = 0; i < count; ++i)
				out += "\\u" + to_string(static_cast<std::int16_t>(units[i])) + "?";
			text.remove_prefix(Scintilla::Internal::UTF8BytesOfLead[c]);
		}
	}
	return out;
}

inline std::string hex(unsigned value) {
	constexpr char digits[] = "0123456789abcdef";
	return {digits[(value>>4)&15], digits[value&15]};
}

inline std::string rgb(unsigned value) {
	return "#" + hex(value) + hex(value>>8) + hex(value>>16);
}

inline std::string points(int hundredths) {
	const auto magnitude = std::abs(hundredths);
	return std::string(hundredths < 0 ? "-" : "") + to_string(magnitude/100) + "." +
		(magnitude%100 < 10 ? "0" : "") + to_string(magnitude%100) + "pt";
}

inline std::string characterCSS(const Format &f) {
	std::string result;
	if ((f.mask & Family) && f.family.find_first_of("'\"\\;{}") == std::string::npos)
		result += "font-family:'" + f.family + "';";
	if (f.mask & Size) result += "font-size:"+points(f.size)+";";
	if (f.mask & Fore) result += "color:"+rgb(f.fore)+";";
	if (f.mask & Back) result += "background-color:"+rgb(f.back)+";";
	if (f.mask & Highlight) {
		if (!(f.mask & Back)) result += "background-color:"+rgb(f.highlight)+";";
		result += "mso-highlight:"+rgb(f.highlight)+";";
	}
	if (f.mask & Bold) result += f.bold ? "font-weight:bold;" : "font-weight:normal;";
	if (f.mask & Italic) result += f.italic ? "font-style:italic;" : "font-style:normal;";
	if (f.mask & SmallCaps) result += f.smallCaps ? "font-variant:small-caps;" : "font-variant:normal;";
	if (f.mask & Baseline) result += f.baseline < 0 ? "vertical-align:sub;" :
		f.baseline > 0 ? "vertical-align:super;" : "vertical-align:baseline;";
	if (f.mask & Tracking) result += "letter-spacing:"+points(f.tracking)+";";
	if (f.mask & (Underline|Strike)) {
		constexpr const char *patterns[]{"solid","double","dotted","dashed","wavy"};
		result += "text-decoration-line:";
		if (f.underline) result += "underline ";
		if (f.strike) result += "line-through";
		if (!f.underline && !f.strike) result += "none";
		result += ";text-decoration-style:";
		result += patterns[f.underlineStyle];
		result += ';';
		if (f.doubleStrike) result += "mso-style-textline-through:double;";
	}
	return result;
}

inline std::string blockCSS(const ParagraphStyle &p) {
	constexpr const char *align[]{"left","center","right","justify"};
	return std::string("white-space:pre-wrap;text-align:")+align[p.align]+";margin-left:"+points(p.left)+
		";margin-right:"+points(p.right)+";text-indent:"+points(p.first)+";margin-top:"+points(p.before)+
		";margin-bottom:"+points(p.after)+";line-height:"+to_string(p.lineSpacing)+"%;";
}

struct Tables {
	std::string colors = "{\\colortbl;", fonts = "{\\fonttbl{\\f0\\fnil Arial;}";
	std::map<unsigned, int> colorIndices;
	std::map<std::string, int> fontIndices;
	std::map<int, std::array<ParagraphStyle,9>> lists;
	std::map<int, int> overrides;

	std::string color(unsigned value) {
		auto &id = colorIndices[value];
		if (!id) {
			id = static_cast<int>(colorIndices.size());
			colors += "\\red"+to_string(value&255)+"\\green"+to_string((value>>8)&255)+"\\blue"+to_string(value>>16)+";";
		}
		return to_string(id);
	}

	std::string character(const Format &f) {
		std::string out;
		if ((f.mask & Family) && f.family.find(';') == std::string::npos) {
			auto &id = fontIndices[f.family];
			if (!id) {
				id = static_cast<int>(fontIndices.size());
				fonts += "{\\f"+to_string(id)+"\\fnil "+rtfText(f.family)+";}";
			}
			out += "\\f"+to_string(id);
		}
		if (f.mask & Size) out += "\\fs"+to_string((f.size+25)/50);
		if (f.mask & Fore) out += "\\cf"+color(f.fore);
		if (f.mask & Back) out += "\\cb"+color(f.back);
		if (f.mask & Highlight) out += "\\highlight"+color(f.highlight);
		if (f.mask & Bold) out += f.bold ? "\\b" : "\\b0";
		if (f.mask & Italic) out += f.italic ? "\\i" : "\\i0";
		if (f.mask & SmallCaps) out += f.smallCaps ? "\\scaps" : "\\scaps0";
		if (f.mask & Underline) {
			constexpr const char *styles[]{"\\ul","\\uldb","\\uld","\\uldash","\\ulwave"};
			out += f.underline ? styles[f.underlineStyle] : "\\ulnone";
		}
		if (f.mask & Strike) out += f.strike ? (f.doubleStrike ? "\\striked1" : "\\strike") : "\\strike0";
		if (f.mask & Baseline) out += f.baseline < 0 ? "\\sub" : f.baseline > 0 ? "\\super" : "\\nosupersub";
		if (f.mask & Tracking) out += "\\expndtw"+to_string(f.tracking/5);
		return out;
	}

	std::string paragraph(const ParagraphStyle &p, View marker) {
		constexpr const char *align[]{"\\ql","\\qc","\\qr","\\qj"};
		std::string out = std::string("\\pard")+align[p.align]+"\\li"+to_string(p.left/5)+"\\ri"+to_string(p.right/5)+
			"\\fi"+to_string(p.first/5)+"\\sb"+to_string(p.before/5)+"\\sa"+to_string(p.after/5)+
			"\\sl"+to_string(p.lineSpacing*240/100)+"\\slmult1";
		if (p.kind) {
			auto &id = overrides[p.listId];
			if (!id) id = static_cast<int>(overrides.size());
			auto &level = lists[id][p.level];
			if (!level.kind)
				level = p;
			out += "\\ls"+to_string(id)+"\\ilvl"+to_string(p.level)+"{\\listtext "+rtfText(marker)+"\\tab}";
		} else {
			out += ' ';
		}
		return out;
	}

	std::string header() const {
		std::string out = "{\\rtf1\\ansi\\ansicpg1252\\deff0\\uc1"+fonts+"}"+colors+"}";
		if (lists.empty()) return out;
		out += "{\\*\\listtable";
		std::string overridesTable = "{\\*\\listoverridetable";
		for (const auto &entry : lists) {
			const auto id = to_string(entry.first);
			out += "{\\list\\listtemplateid"+id;
			for (int i=0; i<9; ++i) {
				const auto &level = entry.second[i];
				constexpr int nfc[]{0,23,0,0,4,3,2,1};
				out += "{\\listlevel\\levelnfc"+to_string(nfc[level.kind])+"\\leveljc0\\levelstartat"+
					to_string(level.start)+"\\levelfollow0";
				if (level.kind == 1) {
					out += "{\\leveltext\\'01\\u8226 ?;}{\\levelnumbers;}";
				} else {
					const int first = level.kind == 3 ? 0 : i;
					out += "{\\leveltext\\'"+hex((i-first+1)*2);
					for (int j=first; j<=i; ++j) out += "\\'"+hex(j)+".";
					out += ";}{\\levelnumbers";
					for (int j=first; j<=i; ++j) out += "\\'"+hex(1+(j-first)*2);
					out += ";}";
				}
				out += "\\fi-360\\li"+to_string(720*(i+1))+"}";
			}
			out += "\\listid"+id+"}";
			overridesTable += "{\\listoverride\\listid"+id+"\\listoverridecount0\\ls"+id+"}";
		}
		return out+"}"+overridesTable+"}";
	}
};

// HTML and RTF walk one partition of the text, including unstyled gaps.
// Omit an oversized external format as a whole, never publish a truncated one.
inline void write(View text, const State &state, bool firstComplete, bool lastComplete, ClipboardData &data) {
	std::string html = "<html><head><meta charset=\"utf-8\"></head><body><!--StartFragment-->";
	std::string rtf;
	Tables tables;
	std::map<int,ListSequence> sequences;
	std::vector<ParagraphStyle> openLists;
	auto closeLists = [&](size_t depth) {
		while (openLists.size() > depth) {
			html += openLists.back().kind == 1 ? "</li></ul>" : "</li></ol>";
			openLists.pop_back();
		}
	};
	size_t run = 0, link = 0;
	bool tableOpen = false;
	for (size_t start=0;;) {
		const auto end = std::min(text.size(),text.find_first_of("\r\n",start));
		const auto p = paragraphAt(state,static_cast<Position>(start));
		const bool complete = (start || firstComplete) && (end != text.size() || lastComplete);
		const auto label = p.kind ? sequences[p.listId].next(p) : std::string{};
		const auto style = blockCSS(p);
		// Spreadsheet consumers use cell boundaries, not text tabs inside
		// paragraphs. Keep neighboring rows together and lists structural.
		const auto row = text.substr(start,end-start);
		const bool tabular = !p.kind && row.find('\t') != View::npos;
		if (tableOpen && !tabular) {
			html += "</table>";
			tableOpen = false;
		}
		if (tabular) {
			closeLists(0);
			if (!tableOpen) html += "<table>";
			tableOpen = true;
			html += "<tr>";
			const size_t cells = static_cast<size_t>(std::count(row.begin(),row.end(),'\t')) + 1;
			if (cells > 16384) return;
			const size_t width = std::min<size_t>(1800,31000/cells);
			rtf += "\\trowd\\trgaph108";
			for (size_t i=1;i<=cells;++i) rtf += "\\cellx"+to_string(width*i);
		} else if (p.kind) {
			const auto depth = static_cast<size_t>(p.level+1);
			if (!openLists.empty() && openLists.front().listId != p.listId)
				closeLists(0);
			closeLists(depth);
			if (openLists.size() == depth && openLists.back().kind != p.kind)
				closeLists(depth-1);
			if (openLists.size() == depth)
				html += "</li>";
			while (openLists.size() < depth) {
				constexpr char type[] = "1111aAiI";
				if (p.kind == 1) html += "<ul>";
				else {
					html += std::string("<ol type=\"")+type[p.kind]+"\" start=\""+to_string(p.start)+"\"";
					if (p.kind == 3) html += " data-nq-nested=\"1\"";
					html += ">";
				}
				openLists.push_back(p);
				if (openLists.size() < depth) html += "<li style=\"list-style:none;display:contents\">";
			}
			html += "<li";
			if (p.restart && p.kind != 1) html += " value=\""+to_string(p.start)+"\"";
			html += " style=\""+style+"\">";
		} else {
			closeLists(0);
			html += complete ? "<p style=\""+style+"\">" : "<div style=\"white-space:pre-wrap\">";
		}
		rtf += tables.paragraph(p,label);
		if (tables.lists.size() > 4096) return;
		if (tabular) rtf += "\\intbl ";
		for (size_t cell=start;;) {
			const auto cellEnd = tabular ? std::min(end,text.find('\t',cell)) : end;
			unsigned cellStyle = 0;
			if (tabular) {
				while (run < state.runs.size() && static_cast<size_t>(state.runs[run].end) <= cell) ++run;
				if (cell < cellEnd && run < state.runs.size() &&
					static_cast<size_t>(state.runs[run].start) <= cell && static_cast<size_t>(state.runs[run].end) >= cellEnd)
					cellStyle = state.runs[run].style;
				// Excel imports uniform fonts, colors and emphasis from td.
				// Retain spans for individually formatted parts of a cell.
				html += cellStyle ? "<td style=\""+escaped(characterCSS(state.formats[cellStyle]))+"\">" : "<td>";
			}
			for (size_t pos=cell; pos<cellEnd;) {
				while (run < state.runs.size() && static_cast<size_t>(state.runs[run].end) <= pos) ++run;
				while (link < state.links.size() && static_cast<size_t>(state.links[link].end) <= pos) ++link;
				auto stop = cellEnd;
				unsigned id = 0;
				const Link *target = nullptr;
				if (run < state.runs.size()) {
					const auto &r = state.runs[run];
					if (static_cast<size_t>(r.start) <= pos) {
						id = r.style;
						stop = std::min(stop,static_cast<size_t>(r.end));
					} else stop = std::min(stop,static_cast<size_t>(r.start));
				}
				if (link < state.links.size()) {
					const auto &l = state.links[link];
					if (static_cast<size_t>(l.start) <= pos) {
						target = &l;
						stop = std::min(stop,static_cast<size_t>(l.end));
					} else stop = std::min(stop,static_cast<size_t>(l.start));
				}
				const auto part = text.substr(pos,stop-pos);
				if (target) {
					html += "<a href=\""+escaped(target->target)+"\">";
					rtf += "{\\field{\\*\\fldinst HYPERLINK \""+rtfText(target->target)+"\"}{\\fldrslt ";
				}
				if (id) {
					if (!cellStyle) html += "<span style=\""+escaped(characterCSS(state.formats[id]))+"\">";
					rtf += "{"+tables.character(state.formats[id])+" ";
				}
				html += escaped(part);
				rtf += rtfText(part);
				if (id) { if (!cellStyle) html += "</span>"; rtf += '}'; }
				if (target) { html += "</a>"; rtf += "}}"; }
				if (html.size() > clipboardExternalLimit || rtf.size() > clipboardExternalLimit) return;
				pos = stop;
			}
			if (!tabular) break;
			html += "</td>";
			rtf += "\\cell ";
			if (cellEnd == end) break;
			cell = cellEnd+1;
		}
		if (tabular) {
			html += "</tr>";
			rtf += "\\row\n";
		} else if (!p.kind) html += complete ? "</p>" : "</div>";
		if (end == text.size()) break;
		if (!tabular) rtf += "\\par\n";
		start = end + (text.substr(end,2) == "\r\n" ? 2 : 1);
		if (tabular && start == text.size()) break;
		if (html.size() > clipboardExternalLimit || rtf.size() > clipboardExternalLimit) return;
	}
	closeLists(0);
	if (tableOpen) html += "</table>";
	html += "<!--EndFragment--></body></html>";
	if (html.size() <= clipboardExternalLimit) data.html = std::move(html);
	const auto header = tables.header();
	if (header.size()+rtf.size()+1 <= clipboardExternalLimit) data.rtf = header+rtf+"}";
}
} // namespace NoteQu::ClipboardExport
