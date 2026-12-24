// Copyright (C) 2026 Berk Kivircik.
// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "NoteQuTransfer.h"
#include <stdexcept>

namespace NoteQu {
inline void testTransferCases() {
	auto check = [](bool valid, const char *name) {
		if (!valid)
			throw std::runtime_error(name);
	};
	ClipboardData data;
	data.native = "corrupt";
	data.plain = "Go";
	data.html = "<b>Go</b>";
	auto paste = importFragment(data);
	check(paste && paste->state.runs.size() == 1 && paste->state.formats[1].bold, "bad_native_good_html");
	data.plain = "No";
	paste = importFragment(data);
	check(paste && paste->text == "No" && paste->state.runs.empty(), "different_plain_text");
	data = {};
	data.html = "<p style='text-align:right'><em>before<!--StartFragment-->middle<!--EndFragment-->after</em></p>";
	paste = importFragment(data);
	check(paste && paste->text == "middle" && !paste->firstComplete && !paste->lastComplete &&
		paste->state.blocks.empty() && paste->state.formats.at(1).italic, "word_fragment_middle");
	data = {};
	data.rtf = R"({\rtf1\ansi{\fonttbl{\f0 Arial;}}{\colortbl;\red16\green32\blue48;\red255\green255\blue0;}\f0\fs33\b\i\ul\cf1\highlight2 Word\b0\i0\ulnone\highlight0\strike  test})";
	paste = importFragment(data);
	check(paste && paste->text == "Word test" && paste->state.runs.size() == 2 &&
		paste->state.formats[1].family == "Arial" && paste->state.formats[1].size == 1650 &&
		paste->state.formats[1].fore == 0x302010 && paste->state.formats[1].highlight == 0xffff &&
		paste->state.formats[2].strike && !paste->state.formats[2].bold, "rtf_only");
	data.html = "<b>conflict</b>";
	data.plain = "Word test";
	paste = importFragment(data);
	check(paste && paste->state.runs.size() == 2 && paste->state.formats[1].italic, "html_conflict_good_rtf");
	data = {};
	data.html = "<table><tr><td>A</td><td></td><td><i>B</i></td></tr><tr><td>C</td><td>D</td><td></td></tr></table>";
	paste = importFragment(data);
	check(paste && paste->text == "A\t\tB\nC\tD\t" && paste->state.runs.at(0).start == 3, "empty_cells");
	data = {};
	data.html = "<ol start='2'><li>Top<ol start='3'><li style='margin-left:12pt;text-indent:-4pt'>Scope</li></ol></li></ol>";
	paste = importFragment(data);
	check(paste && paste->text == "Top\nScope" && paste->state.blocks.size() == 2 &&
		paste->state.blocks.at(4).level == 1 && paste->state.blocks.at(4).first == -400, "html_nested_list");
	Fragment source;
	source.text = "\xc4\xb0\xf0\x9f\x98\x80<a>\r\nScope";
	source.firstComplete = source.lastComplete = true;
	const auto scope = static_cast<Position>(source.text.find("Scope"));
	ParagraphStyle p;
	p.listId = 2; p.kind = 3; p.start = 2; p.restart = true; p.align = 1;
	source.state.blocks[0] = p;
	p.level = 1; p.start = 3; p.first = -400; p.left = 1200;
	source.state.blocks[scope] = p;
	source.state.links.push_back({scope, scope + 5, "https://example.org/?a=1&b=2"});
	Format f;
	f.mask = Bold | Underline | Strike | Fore | Back | Highlight | Baseline | Tracking | SmallCaps | Size | Family;
	f.bold = f.underline = f.strike = f.smallCaps = f.doubleStrike = true;
	f.underlineStyle = 4; f.fore = 0x123456; f.back = 0x776655; f.highlight = 0xffff;
	f.baseline = -1; f.tracking = 50; f.family = "Arial"; f.size = 1200;
	source.state.formats.push_back(f);
	source.state.runs.push_back({scope,scope+5,1});
	const auto copy = exportFragment(source);
	check(copy && !copy->native.empty() && !copy->html.empty() && !copy->rtf.empty() &&
		copy->plain == "2. \xc4\xb0\xf0\x9f\x98\x80<a>\r\n2.3. Scope", "four_formats_one_copy");
	check(copy->html.find("&lt;a&gt;") != std::string::npos && copy->html.find("<ol") != std::string::npos &&
		copy->rtf.find("\\listtable") != std::string::npos && copy->rtf.find("HYPERLINK") != std::string::npos, "escaped_semantic_export");
	for (int repeat = 0; repeat < 2; ++repeat) {
		paste = importFragment(*exportFragment(source));
		check(paste && paste->text == source.text && paste->state.links == source.state.links &&
			plainProjection(*paste) == copy->plain, "no_double_number");
		source = *paste;
	}
	Fragment nested{"top\nsub\ndeep",{},true,true};
	ParagraphStyle bullet;
	bullet.kind=1; bullet.listId=1;
	nested.state.blocks[0]=bullet;
	bullet.level=1;
	nested.state.blocks[4]=bullet;
	bullet.level=2; bullet.kind=4;
	nested.state.blocks[8]=bullet;
	const auto indented=plainProjection(nested);
	check(indented=="\xe2\x80\xa2 top\n  \xe2\x80\xa2 sub\n    a. deep" &&
		materializeLabels(nested).text==indented, "indent_bullets_and_flat_numbering");
	nested.state.blocks[8].kind=3;
	check(plainProjection(nested).ends_with("\n1.1.1. deep"), "hierarchical_numbers_stay_compact");
	auto literal = materializeLabels(source);
	check(literal.text == copy->plain && literal.state.links.front().start == static_cast<Position>(copy->plain.find("Scope")) &&
		plainProjection(literal) == literal.text, "materialize_once");
	for (int type = 0; type < 2; ++type) {
		data = {};
		if (type == 0) data.html = windowsHTML(copy->html);
		else data.rtf = copy->rtf;
		paste = importFragment(data);
		check(paste && paste->text == "\xc4\xb0\xf0\x9f\x98\x80<a>\nScope" && paste->state.links.at(0).target == source.state.links[0].target &&
			paste->state.links[0].start == scope-1 && paste->state.blocks.at(scope-1).level == 1,
			type ? "rtf_round_trip" : "cf_html_round_trip");
		const auto &style = paste->state.formats.at(paste->state.runs.back().style);
		check(style.bold && style.back == f.back && style.highlight == f.highlight && style.fore == f.fore &&
			style.baseline == -1 && style.underlineStyle == 4 && style.smallCaps && style.doubleStrike &&
			style.tracking == 50, type ? "rtf_decorations" : "html_decorations");
	}
	data = *copy;
	data.plain = "mismatched";
	paste = importFragment(data);
	check(paste && paste->text == data.plain && paste->state.links.empty(), "reject_stale_native");
	source = {};
	source.text = "cop";
	source.state.links.push_back({0,3,"https://example.org/"});
	paste = importFragment(*exportFragment(source));
	check(paste && paste->text == "cop" && !paste->firstComplete && plainProjection(*paste) == "cop" &&
		paste->state.links == source.state.links, "copy_partial_link");
	data = {};
	data.rtf = R"({\rtf1 {\object\objdata bad}hostile})";
	data.html = "<object>bad</object>";
	check(!importFragment(data), "reject_active_content");
	data.html = "<a href='javascript:alert(1)'>safe</a>";
	paste = importFragment(data);
	check(paste && paste->text == "safe" && paste->state.links.empty(), "no_active_links");
	data.html = std::string(16 * 1024 * 1024 + 1, 'z');
	check(!importFragment(data), "bounded_import");
	data = {};
	data.plain = "\xc5\x9e&\xf0\x9f\x98\x80\r\nLink";
	data.html = "Version:1.0\r\nStartHTML:-1\r\nEndHTML:-1\r\n<html><body><!--StartFragment-->"
		"<span style=\"font:italic bold 24px 'Segoe UI';color:rgb(12, 34, 56);"
		"background-color:#fed\"><u>&#350;&amp;</u><s>&#x1f600;</s></span><br>"
		"<a href='https://example.org/?a=1&amp;b=2'>Link</a><!--EndFragment--></body></html>";
	paste = importFragment(data);
	check(paste && paste->text == data.plain && paste->state.runs.size() == 2 &&
		paste->state.links.at(0).start == 9 && paste->state.formats.at(1).family == "Segoe UI", "unicode_cf_html");
	data.plain = "A\tB\r\nC\tD\r\n";
	data.html = "<html><head><style><!--td {font-family:Calibri; font-size:11.0pt;}"
		".xl65 {color:#ff0000; background:yellow; font-weight:700;}--></style></head>"
		"<body><table><!--StartFragment--><tr><td class=xl65>A</td><td>B</td></tr>\r\n"
		"<tr><td>C</td><td class=xl65>D</td></tr><!--EndFragment--></table></body></html>";
	paste = importFragment(data);
	check(paste && paste->text == data.plain && paste->state.runs.size() == 4 &&
		paste->state.runs.back().start == 7 && paste->state.formats.at(1).bold, "excel_with_crlf");
	data = {};
	data.plain = "NoteQu\tsample\r\n";
	data.html = "<html><head><style>.xl65 {font-family:Calibri;font-size:11pt;font-weight:700;"
		"font-style:italic;color:#ff0000}</style></head><body><table><tr><td class=xl65>NoteQu</td>"
		"<td class=xl65><a href='https://example.org/'>sample</a></td></tr></table></body></html>";
	paste = importFragment(data);
	check(paste && paste->state.runs.size() == 2 && paste->state.links.size() == 1, "excel_import_cell_runs");
	const auto excel = exportFragment(*paste);
	check(excel && excel->html.find("<table") != std::string::npos &&
		excel->html.find("<td style=\"") != std::string::npos &&
		excel->html.find("font-weight:bold") < excel->html.find(">NoteQu") &&
		excel->html.find(">NoteQu</td><td style=\"") != std::string::npos &&
		excel->html.find("</tr></table>") != std::string::npos &&
		excel->html.find("</tr>") == excel->html.rfind("</tr>") &&
		excel->html.find("</p>") == std::string::npos && excel->html.find('\t') == std::string::npos &&
		excel->rtf.find("\\trowd") != std::string::npos && excel->rtf.find("\\cellx") != std::string::npos,
		"excel_publish_two_real_cells");
	const auto original = *paste;
	for (const bool html : {true,false}) {
		data = {};
		data.plain = excel->plain;
		if (html) data.html = windowsHTML(excel->html);
		else data.rtf = excel->rtf;
		paste = importFragment(data);
		check(paste && paste->text == original.text && paste->state.links == original.state.links &&
			paste->state.runs.size()==2 && paste->state.formats.at(paste->state.runs.front().style).bold &&
			paste->state.formats.at(paste->state.runs.back().style).italic,
			html ? "excel_html_links_and_styles" : "excel_rtf_links_and_styles");
	}
	Fragment cells{"\tMixed\t\t\nA\tB\tC\t",{},true,true};
	cells.state.formats = original.state.formats;
	cells.state.runs = {{2,4,1},{9,10,1}};
	const auto grid = exportFragment(cells);
	check(grid && grid->html.find("<td></td>") != std::string::npos &&
		grid->html.find("<span style=") != std::string::npos, "mixed_cell_and_empty_cells");
	for (const bool html : {true,false}) {
		data = {};
		if (html) data.html = windowsHTML(grid->html);
		else data.rtf = grid->rtf;
		paste = importFragment(data);
		check(paste && paste->text == cells.text && paste->state.runs.size()==2 && paste->state.runs.front().start==2,
			html ? "excel_html_rows" : "excel_rtf_rows");
	}
	data = {};
	data.plain = "Top\r\nNext";
	data.html = "<b>Top\r</b><a href='javascript:alert(1)'><i>Next</i></a>";
	paste = importFragment(data);
	check(paste && paste->state.runs.size() == 2 && paste->state.runs.back().start == 5, "plain_crlf_remap");
	data = {};
	data.plain = "A\xf0\x9f\x98\x80\r\nB";
	State old;
	old.formats.push_back({});
	old.formats[1].mask = Bold;
	old.formats[1].bold = true;
	old.runs.push_back({1,3,1});
	data.legacy = encode(old);
	data.legacyUTF16 = true;
	paste = importFragment(data);
	check(paste && paste->state.runs.at(0).end == 5, "legacy_utf16_range");
	for (const auto invalid : {2,4}) {
		old.runs[0].end = invalid;
		data.legacy = encode(old);
		paste = importFragment(data);
		check(paste && paste->state.runs.empty(), "reject_split_surrogate_or_crlf");
	}
	data = {};
	data.html = "<p style='mso-list:l0 level1 lfo1'><span style='mso-list:Ignore'>1. </span>Word</p>";
	data.plain = "1.\tWord";
	paste = importFragment(data);
	check(paste && paste->text == "Word" && paste->state.blocks.at(0).kind == 2, "office_list_no_duplicate");
	data = {};
	data.html = copy->html;
	data.plain = copy->plain;
	paste = importFragment(data);
	check(paste && paste->text == "\xc4\xb0\xf0\x9f\x98\x80<a>\nScope", "nested_html_with_plain");
	data.html.clear();
	data.rtf = copy->rtf;
	paste = importFragment(data);
	check(paste && paste->text == "\xc4\xb0\xf0\x9f\x98\x80<a>\nScope", "nested_rtf_with_plain");
	data = {};
	data.rtf = R"({\rtf1\ansi\pard\qc\b Title\b0\par})";
	data.plain = "Title";
	paste = importFragment(data);
	check(paste && paste->text == "Title" && paste->state.runs.size() == 1 && paste->state.runs.front().end == 5 &&
		paste->state.formats.at(1).bold, "word_trailing_paragraph_sentinel");
	data = {};
	data.rtf = "{\\rtf1\\ansi\\ansicpg1254 \\'ddzmir \\u-10179?\\u-8704?}";
	paste = importFragment(data);
	check(paste && paste->text == "\xc4\xb0zmir \xf0\x9f\x98\x80", "rtf_cp1254_and_surrogate");
	data = {};
	data.html = "<p>before</p><p>A</p><p>B</p>";
	data.html = windowsHTML(data.html);
	const auto selected = data.html.find("A</p>");
	auto decimal10 = [](size_t n) { auto digits = std::to_string(n); return std::string(10-digits.size(),'0')+digits; };
	data.html.replace(data.html.find("StartFragment:")+14,10,decimal10(selected));
	data.html.replace(data.html.find("EndFragment:")+12,10,decimal10(selected+1));
	paste = importFragment(data);
	check(paste && paste->text == "A" && !paste->firstComplete && !paste->lastComplete, "html_fragment_offsets");
}
} // namespace NoteQu
