// Copyright (C) 2026 Berk Kivircik.
// SPDX-License-Identifier: GPL-3.0-only
// Created for NoteQu; publication date: 2026-10-28.

#define NOMINMAX
#include "NoteQuFormat.h"
#include "NoteQuDocument.h"
#include "../../../scintilla/test/notequ/StorageCases.h"
#include "../../../scintilla/test/notequ/TransferCases.h"
#include "../../../scintilla/test/notequ/RichCases.h"
#include "NoteQuToolbarLayout.h"
#include "MISC/Common/NppConstants.h"
#include "Scintilla.h"
#include <iostream>
#include <filesystem>
#include <fstream>
#include <random>
#include <stdexcept>
#include <windows.h>
int checks = 0;
int formatNotifications = 0;
LRESULT CALLBACK trackFormatNotifications(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
  if (message == WM_NOTIFY) {
    const auto *notification = reinterpret_cast<const SCNotification *>(lParam);
    if (notification->nmhdr.code == SCN_MODIFIED &&
        (notification->modificationType & SC_MOD_CHANGESTYLE) &&
        notification->token == 0x4e505046)
      ++formatNotifications;
  }
  return DefWindowProcW(hwnd, message, wParam, lParam);
}
void check(bool condition, const char *name) {
  ++checks;
  if (!condition)
    throw std::runtime_error(name);
  std::cout << "PASS " << name << std::endl;
}
// Capture the native editor into a display-compatible bitmap and check the
// underline spans exactly the label, leaving both adjacent glyphs untouched.
bool hasLinkUnderline(HWND editor, int start, int end) {
  const int left = static_cast<int>(SendMessage(editor, SCI_POINTXFROMPOSITION, 0, start));
  const int right = static_cast<int>(SendMessage(editor, SCI_POINTXFROMPOSITION, 0, end));
  const int height = static_cast<int>(SendMessage(editor, SCI_TEXTHEIGHT, 0, 0));
  RECT bounds{};
  GetClientRect(editor, &bounds);
  HDC window = GetDC(editor);
  HDC dc = CreateCompatibleDC(window);
  HBITMAP image = CreateCompatibleBitmap(window, bounds.right, bounds.bottom);
  auto previous = SelectObject(dc, image);
  SendMessage(editor, WM_PRINTCLIENT, reinterpret_cast<WPARAM>(dc), PRF_CLIENT);
  const COLORREF blue = RGB(5, 99, 193);
  bool found = false;
  for (int y = 0; y < height && !found; ++y) {
    bool row = right > left && GetPixel(dc, left - 1, y) != blue && GetPixel(dc, right, y) != blue;
    for (int x = left; row && x < right; ++x)
      row = GetPixel(dc, x, y) == blue;
    found = row;
  }
  SelectObject(dc, previous);
  DeleteObject(image);
  DeleteDC(dc);
  ReleaseDC(editor, window);
  return found;
}
void testToolbarLayout(const std::filesystem::path &path) {
  using namespace NoteQuToolbar;
  const auto original = defaults();
  check(load(path) == original, "missing toolbar preference uses defaults");
  auto customized = original;
  std::rotate(customized.begin(), customized.end() - 1, customized.end());
  customized[1].visible = false;
  check(save(path, customized) && load(path) == customized,
        "toolbar item order and visibility round trip");
  for (auto &choice : customized)
    choice.visible = false;
  check(save(path, customized) && load(path) == customized,
        "toolbar allows every item to be hidden");
  {
    std::ofstream out(path);
    out << "NOTEQUTOOLBAR1\n0 bold\n1 future-button\n0 bold\n";
  }
  check(load(path) == original, "duplicate toolbar items fall back to defaults");
  {
    std::ofstream out(path);
    out << "NOTEQUTOOLBAR1\n0 bold\n1 future-button\n";
  }
  const auto updated = load(path);
  check(updated.front() == Choice{Bold, false} && updated[1] == Choice{Family, true},
        "toolbar retains saved items and appends any missing ones");
  check(save(path, original) && load(path) == original,
        "restoring the toolbar defaults persists");
  std::filesystem::remove(path);
}
int main() {
  try {
    wchar_t executable[MAX_PATH]{};
    GetModuleFileNameW(nullptr, executable, MAX_PATH);
    std::wstring fixture = executable;
    fixture.resize(fixture.find_last_of(L"\\/") + 1);
    testToolbarLayout(fixture + L"toolbar-layout-" +
                      std::to_wstring(GetCurrentProcessId()) + L".cfg");
    NoteQu::storageCases(check, calc_sha_256);
    NoteQu::testTransferCases();
    check(true,"portable clipboard cases");
    fixture += L"native-sidecar-fixture-" + std::to_wstring(GetCurrentProcessId()) + L".txt";
    auto instance = GetModuleHandle(nullptr);
    check(Scintilla_RegisterClasses(instance) != 0,
          "register native Scintilla");
    HWND parent = CreateWindowExW(0, L"STATIC", L"NoteQu integration tests",
                                  WS_OVERLAPPEDWINDOW, 0, 0, 900, 500, nullptr,
                                  nullptr, instance, nullptr);
    HWND editor =
        CreateWindowExW(0, L"Scintilla", L"", WS_CHILD | WS_VISIBLE, 0, 0, 900,
                        450, parent, nullptr, instance, nullptr);
    check(editor != nullptr, "create editor");
    SetWindowLongPtrW(parent, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(trackFormatNotifications));
    auto send = [&](UINT m, WPARAM w = 0, LPARAM l = 0) {
      return SendMessage(editor, m, w, l);
    };
    send(SCI_SETCODEPAGE,SC_CP_UTF8);
    NoteQu::testRichCases(send,check);
    send(SCI_SETEOLMODE,SC_EOL_CRLF);
    auto text = [&]() {
      std::string s(static_cast<size_t>(send(SCI_GETLENGTH)) + 1, 0);
      send(SCI_GETTEXT, s.size(), reinterpret_cast<LPARAM>(s.data()));
      s.pop_back();
      return s;
    };
    auto query = [&](int a, int b) {
      NoteQu::SelectionFormat q;
      q.start = a;
      q.end = b;
      send(NoteQu::GetFormat, 0, reinterpret_cast<LPARAM>(&q));
      return q;
    };
    auto apply = [&](int a, int b, NoteQu::Format f, unsigned fields) {
      NoteQu::Change c;
      c.start = a;
      c.end = b;
      c.value = f;
      c.fields = fields;
      return send(NoteQu::ApplyFormat, 0, reinterpret_cast<LPARAM>(&c));
    };
    auto reset = [&](const char *s) {
      send(SCI_SETREADONLY, 0);
      send(SCI_SETTEXT, 0, reinterpret_cast<LPARAM>(s));
      NoteQu::Restore r;
      send(NoteQu::SetState, 0, reinterpret_cast<LPARAM>(&r));
      send(SCI_EMPTYUNDOBUFFER);
      send(SCI_SETSAVEPOINT);
    };
    send(SCI_SETCODEPAGE, SC_CP_UTF8);
    send(SCI_SETMODEVENTMASK, NPP_SCINTILLA_MODEVENTMASK);
    {
      auto pasteExternal = [&](const std::wstring &plain, const wchar_t *flavor, const std::string &data) {
        if (!OpenClipboard(parent))
          throw std::runtime_error("open external clipboard");
        EmptyClipboard();
        auto put = [](UINT type, const void *bytes, size_t length) {
          auto handle = GlobalAlloc(GMEM_MOVEABLE, length);
          memcpy(GlobalLock(handle), bytes, length);
          GlobalUnlock(handle);
          SetClipboardData(type, handle);
        };
        put(CF_UNICODETEXT, plain.c_str(), (plain.size() + 1) * sizeof(wchar_t));
        put(RegisterClipboardFormatW(flavor), data.c_str(), data.size() + 1);
        CloseClipboard();
        send(SCI_PASTE);
      };
      reset("xy");
      send(SCI_SETSEL, 1, 2);
      send(SCI_SETEOLMODE, SC_EOL_LF);
      pasteExternal(L"\u015e&\U0001f600\r\nLink", L"HTML Format",
          "Version:1.0\r\nStartHTML:-1\r\nEndHTML:-1\r\n<html><body><!--StartFragment-->"
          "<span style=\"font:italic bold 24px 'Segoe UI';color:rgb(12, 34, 56);"
          "background-color:#fed\"><u>&#350;&amp;</u><s>&#x1f600;</s></span><br>"
          "<a href='https://example.org/?a=1&amp;b=2'>Link</a><!--EndFragment--></body></html>");
      auto first = query(1, 4).value;
      check(text() == "x\xc5\x9e&\xf0\x9f\x98\x80\nLink" && first.bold && first.italic &&
            first.underline && !first.strike && first.family == "Segoe UI" && first.size == 1800 &&
            first.fore == RGB(12, 34, 56) && first.back == RGB(255, 238, 221),
            "web clipboard keeps nested styles and Unicode text");
      NoteQu::Link webLink;
      send(NoteQu::GetLink, 9, reinterpret_cast<LPARAM>(&webLink));
      check(query(4, 8).value.strike && !query(4, 8).value.underline &&
            webLink == NoteQu::Link{9, 13, "https://example.org/?a=1&b=2"},
            "HTML link and strike follow UTF-8 and LF conversion");
      send(SCI_UNDO);
      check(text() == "xy" && !send(NoteQu::HasLinks), "one undo reverses the entire web paste");
      send(SCI_REDO);
      check(query(1, 4).value == first && send(NoteQu::HasLinks), "redo restores web styles and link");
      reset("");
      pasteExternal(L"A\tB\r\nC\tD\r\n", L"HTML Format",
          "<html><head><style><!--td {font-family:Calibri; font-size:11.0pt;}"
          ".xl65 {color:#ff0000; background:yellow; font-weight:700;}--></style></head>"
          "<body><table><!--StartFragment--><tr><td class=xl65>A</td><td>B</td></tr>\r\n"
          "<tr><td>C</td><td class=xl65>D</td></tr><!--EndFragment--></table></body></html>");
      check(text() == "A\tB\nC\tD\n" && query(0, 1).value.bold && !query(2, 3).value.bold &&
            query(2, 3).value.family == "Calibri" && query(6, 7).value.size == 1100 &&
            query(6, 7).value.fore == RGB(255, 0, 0) && query(6, 7).value.back == RGB(255, 255, 0),
            "Excel style sheet and cell formats follow tab-separated values");
      reset("");
      pasteExternal(L"Word test", L"Rich Text Format",
          R"({\rtf1\ansi{\fonttbl{\f0 Arial;}}{\colortbl;\red16\green32\blue48;\red255\green255\blue0;}\f0\fs33\b\i\ul\cf1\highlight2 Word\b0\i0\ulnone\highlight0\strike  test})");
      first = query(0, 4).value;
      check(text() == "Word test" && first.family == "Arial" && first.size == 1650 &&
            first.bold && first.italic && first.underline && first.fore == RGB(16, 32, 48) &&
            (first.back == RGB(255, 255, 0) || first.highlight == RGB(255, 255, 0)) &&
            query(5, 9).value.strike && !query(5, 9).value.bold, "RTF clipboard keeps Word character runs");
      reset("");
      pasteExternal(L"safe", L"HTML Format", "<b>something else</b>");
      check(text() == "safe" && !query(0, 4).value.mask, "mismatched HTML falls back to original text");
      reset("");
      pasteExternal(L"Top\r\nNext", L"HTML Format",
          "<b>Top\r</b><a href='javascript:alert(1)'><i>Next</i></a>");
      check(text() == "Top\nNext" && query(0, 3).value.bold && query(4, 8).value.italic &&
            !send(NoteQu::HasLinks), "CRLF boundaries preserve later styles and ignore non-web links");
      reset("");
      pasteExternal(L"Title", L"HTML Format",
          "<h2><mark style='background-color:#ff7700'><em>Title</em></mark></h2>");
      first = query(0, 5).value;
      check(first.bold && first.italic && first.size == 1800 &&
            first.back == RGB(255, 119, 0) && !(first.mask & NoteQu::Highlight),
            "heading and custom mark background preserve the supplied color without tinting");
      reset("");
      pasteExternal(L"A B", L"HTML Format",
          "<span style='font-family:&quot;Times New Roman&quot;;color:#123456'>"
          "<b>A</b>&nbsp;<i>B</i></span>");
      check(query(0, 1).value.family == "Times New Roman" && query(2, 3).value.italic &&
            query(2, 3).value.fore == RGB(18, 52, 86), "inherited web font and nonbreaking space");
      send(SCI_SETEOLMODE, SC_EOL_CRLF);
    }
    {
      reset("ab\xc3\xa9" "cdef");
      const NoteQu::Link link{2, 6, "https://example.test/%2F?q=\xc3\xa9#part"};
      auto applyLink = [&](const NoteQu::Link &value) {
        return send(NoteQu::ApplyLink, 0, reinterpret_cast<LPARAM>(&value));
      };
      auto linkAt = [&](int pos) {
        NoteQu::Link result;
        send(NoteQu::GetLink, pos, reinterpret_cast<LPARAM>(&result));
        return result;
      };
      check(!applyLink({3, 5, link.target}), "partial UTF-8 code point cannot be linked");
      check(applyLink(link) && send(SCI_GETMODIFY) && text() == "ab\xc3\xa9" "cdef",
            "link-only action marks the unmodified display text dirty");
      check(linkAt(2) == link && linkAt(5) == link && linkAt(6).target.empty() &&
            query(2, 6).value == NoteQu::Format{}, "link leaves the underlying character format intact");
      check(hasLinkUnderline(editor, 2, 6), "GDI paints a blue underline only beneath the linked label");
      send(SCI_UNDO);
      check(!send(NoteQu::HasLinks) && !send(SCI_GETMODIFY), "undo link creation reaches savepoint");
      send(SCI_REDO);
      check(linkAt(3) == link, "redo restores exact URL and byte range");
      send(SCI_INSERTTEXT, 2, reinterpret_cast<LPARAM>("X"));
      send(SCI_INSERTTEXT, 7, reinterpret_cast<LPARAM>("Y"));
      check(linkAt(2).target.empty() && linkAt(7).target.empty() &&
            linkAt(3) == NoteQu::Link{3, 7, link.target}, "text typed at either boundary stays outside");
      send(SCI_INSERTTEXT, 5, reinterpret_cast<LPARAM>("Z"));
      check(linkAt(5) == NoteQu::Link{3, 8, link.target}, "typing inside extends the link");
      send(SCI_DELETERANGE, 1, 4);
      check(linkAt(1) == NoteQu::Link{1, 4, link.target}, "partial deletion clips and shifts the link");
      send(SCI_DELETERANGE, 1, 3);
      check(!send(NoteQu::HasLinks), "deleting the full label removes its target");
      send(SCI_UNDO);
      check(linkAt(2) == NoteQu::Link{1, 4, link.target}, "undo label deletion restores target");
      check(applyLink({1, 4, "https://example.test/edited"}), "edit target without changing label");
      send(SCI_UNDO);
      check(linkAt(1).target == link.target, "undo target edit restores exact original URL");
      check(applyLink({1, 4, {}}) && !send(NoteQu::HasLinks) && !send(SCI_CANREDO),
            "removing a link creates a new undo branch");
      send(SCI_UNDO);
      send(SCI_SETREADONLY, 1);
      check(!applyLink({1, 4, {}}), "read-only document rejects link edits");
      send(SCI_SETREADONLY, 0);
      NoteQu::State linked;
      send(NoteQu::GetState, 0, reinterpret_cast<LPARAM>(&linked));
      auto encoded = NoteQu::encode(linked);
      NoteQu::State parsedLinks;
      check(NoteQu::decode(encoded, parsedLinks, text().size()) && parsedLinks.links == linked.links,
            "serialized links preserve UTF-8 targets and byte ranges");
      check(!NoteQu::decode(encoded.substr(0, encoded.size()-1), parsedLinks, text().size()) &&
            !NoteQu::decode(encoded, parsedLinks, 1), "invalid link payload and range are rejected");
      send(SCI_SETSEL, 1, 4);
      send(SCI_COPY);
      reset("\xc3\xa9");
      send(SCI_SETSEL, 2, 2);
      send(SCI_PASTE);
      check(linkAt(2) == NoteQu::Link{2, 5, link.target}, "private clipboard preserves link metadata");
      send(SCI_UNDO);
      check(text() == "\xc3\xa9" && !send(NoteQu::HasLinks), "undo link paste is one action");
    }
    reset("alpha beta\r\ngamma");
    NoteQu::Format f;
    f.mask = NoteQu::LegacyAll;
    f.bold = true;
    f.italic = true;
    f.underline = true;
    f.strike = true;
    f.family = "Arial";
    f.size = 2400;
    f.fore = RGB(30, 140, 240);
    f.back = RGB(50, 60, 70);
    f.highlight = RGB(160, 120, 20);
    check(apply(0, 5, f, NoteQu::All), "apply complete combined format");
    check(query(0, 5).value == f, "all nine attributes round trip");
    check(text() == "alpha beta\r\ngamma", "formatting leaves text unchanged");
    check(send(SCI_GETMODIFY), "format action marks document dirty");
    check(formatNotifications > 0,
          "application event mask delivers format changes to snapshot tracking");
    auto color = f;
    color.fore = RGB(180, 20, 40);
    apply(0, 5, color, NoteQu::Fore);
    auto got = query(0, 5).value;
    f.fore = color.fore;
    check(got == f, "color preserves font and other styles");
    check(query(0, 10).mixed != 0, "mixed selection reported");
    send(SCI_UNDO);
    check(query(0, 5).value.fore == RGB(30, 140, 240), "undo color");
    send(SCI_REDO);
    check(query(0, 5).value == f, "redo color");
    send(SCI_INSERTTEXT, 2, reinterpret_cast<LPARAM>("XYZ"));
    check(query(2, 5).value == f, "insert inherits format");
    check(query(7, 8).value == f, "format shifts on insert");
    send(SCI_UNDO);
    check(text() == "alpha beta\r\ngamma" && query(0, 5).value == f,
          "undo text restores spans");
    send(SCI_REDO);
    check(query(0, 8).value == f, "redo text restores spans");
    send(SCI_UNDO);
    send(SCI_SETSEL, 1, 4);
    send(SCI_REPLACESEL, 0, reinterpret_cast<LPARAM>("Q"));
    send(SCI_UNDO);
    check(text() == "alpha beta\r\ngamma" && query(0, 5).value == f,
          "undo replacement restores formatting");
    send(SCI_BEGINUNDOACTION);
    apply(6, 10, f, NoteQu::All);
    apply(12, 17, f, NoteQu::All);
    send(SCI_ENDUNDOACTION);
    send(SCI_UNDO);
    check(query(6, 10).value.mask == 0 && query(12, 17).value.mask == 0,
          "grouped format undo");
    send(SCI_REDO);
    check(query(6, 10).value == f && query(12, 17).value == f,
          "grouped format redo");
    send(SCI_SETREADONLY, 1);
    check(!apply(0, 5, NoteQu::Format{}, NoteQu::All),
          "read-only format rejected");
    send(SCI_SETREADONLY, 0);
    NoteQu::Restore empty;
    const auto newCompanion = NoteQu::sidecarPath(fixture.c_str());
    const auto oldCompanion = NoteQu::previousSidecarPath(fixture.c_str());
    auto readBytes = [](const std::wstring &path) {
      std::ifstream stream(std::filesystem::path(path), std::ios::binary);
      return std::string(std::istreambuf_iterator<char>(stream), {});
    };
    auto writeBytes = [](const std::wstring &path, const std::string &bytes) {
      std::ofstream stream(std::filesystem::path(path), std::ios::binary | std::ios::trunc);
      stream.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
      stream.close();
      return static_cast<bool>(stream);
    };
    NoteQu::State companionState;
    send(NoteQu::GetState, 0, reinterpret_cast<LPARAM>(&companionState));
    const auto originalDigest = NoteQu::textDigest(editor);
    const auto companionBytes = [&](const NoteQu::State &current) {
      std::string bytes = "NOTEXSC1";
      bytes.append(reinterpret_cast<const char *>(originalDigest.data()), originalDigest.size());
      return bytes + NoteQu::encode(current);
    };
    check(writeBytes(newCompanion, companionBytes(companionState)), "seed historical Windows companion");
    send(NoteQu::SetState, 0, reinterpret_cast<LPARAM>(&empty));
    NoteQu::loadSidecar(editor, fixture.c_str());
    check(query(0, 5).value == f, "sidecar restores combined format");
    check(NoteQu::isLegacyCompanion(newCompanion.c_str()) && !NoteQu::isLegacyCompanion(fixture.c_str()),
          "rename protects a legacy companion target but permits ordinary names");
    {
      const auto path = fixture + L".notequ";
      const auto exported = fixture + L".export.txt";
      const NoteQu::Link link{0, 5, "https://example.test/destination"};
      const int notificationsBefore = formatNotifications;
      check(send(NoteQu::ApplyLink, 0, reinterpret_cast<LPARAM>(&link)) && formatNotifications > notificationsBefore,
            "metadata-only link edits notify snapshot tracking");
      check(NoteQu::saveDocument(editor, path.c_str(), CP_UTF8), "save a self-contained linked document");
      NoteQu::DocumentContent reopened;
      check(NoteQu::readDocument(path.c_str(), reopened) && reopened.text == text() &&
            reopened.metadata.state.links == std::vector<NoteQu::Link>{link} && !reopened.metadata.state.runs.empty() &&
            !std::filesystem::exists(NoteQu::sidecarPath(path.c_str())), "single file restores visible text, links and ordinary styles");
      auto original = readBytes(path);
      HANDLE locked = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
      check(locked != INVALID_HANDLE_VALUE, "hold original linked file open");
      check(!NoteQu::saveDocument(editor, path.c_str(), CP_UTF8) && readBytes(path) == original,
            "failed replacement preserves the original document");
      CloseHandle(locked);
      check(NoteQu::saveDocument(editor, path.c_str(), CP_UTF8), "replace an existing linked document");
      check(NoteQu::exportPlainText(editor, exported.c_str(), CP_UTF8) && readBytes(exported) == text() &&
            !std::filesystem::exists(NoteQu::sidecarPath(exported.c_str())) && send(NoteQu::HasLinks),
            "plain export writes only visible text and keeps the linked editor intact");
      check(!NoteQu::writeDocument(path.c_str(), {}, false, NoteQu::DocumentWrite::CreateNew) && readBytes(path) == original,
            "create-empty never replaces an existing native document");
      check(NoteQu::saveDocument(editor, exported.c_str(), CP_UTF8, true) && NoteQu::isDocumentSnapshot(exported.c_str()) &&
            NoteQu::readDocument(exported.c_str(), reopened, true) && reopened.metadata.state.links.front() == link,
            "upgraded recovery keeps its existing session filename and restores links");
      const auto stale = reopened.origin;
      check(!NoteQu::writeDocumentFile(path.c_str(), "bad", NoteQu::DocumentWrite::Replace, &stale) &&
            GetLastError() == ERROR_REVISION_MISMATCH && readBytes(path) == original,
            "changed destination blocks atomic replacement");
      original[16] ^= 1;
      check(writeBytes(path, original) && !NoteQu::readDocument(path.c_str(), reopened),
            "document integrity check rejects corrupted text");
      original.resize(15);
      check(writeBytes(path, original) && !NoteQu::readDocument(path.c_str(), reopened),
            "truncated document header rejected");
      std::string ansi = "caf\xe9!";
      NoteQu::State mapped;
      mapped.links = {{3, 4, link.target}};
      check(NoteQu::convertDocumentText(ansi, mapped, 1252) && ansi == "caf\xc3\xa9!" &&
            mapped.links[0].start == 3 && mapped.links[0].end == 5,
            "ANSI conversion preserves multibyte label boundaries");
      mapped.links[0].start = 4;
      check(!NoteQu::validDocumentText(ansi, mapped), "reject range splitting a UTF-8 character");
      mapped.links[0] = {0, 2, link.target};
      check(!NoteQu::validDocumentText("x\r\ny", mapped), "reject link splitting a CRLF pair");
      std::string paragraph = "caf\xe9\r\nx";
      NoteQu::State blocks;
      blocks.blocks[6].align = 2;
      check(NoteQu::convertDocumentText(paragraph, blocks, 1252) && blocks.blocks.at(7).align == 2 &&
            NoteQu::validDocumentText(paragraph, blocks), "ANSI conversion maps paragraph starts");
      send(SCI_UNDO);
      check(!send(NoteQu::HasLinks), "restore original test state after document checks");
      DeleteFileW(path.c_str());
      DeleteFileW(exported.c_str());
    }
    auto oldBytes = readBytes(newCompanion);
    check(oldBytes.substr(0, 8) == "NOTEXSC1" && oldBytes.substr(40, 8) == std::string("NOTEX01\0", 8),
          "legacy Windows fixture uses its original signatures");
    oldBytes.replace(0, 8, "NPPSIDE1");
    oldBytes.replace(40, 8, std::string(NoteQu::previousWireMagic, 8));
    check(writeBytes(oldCompanion, oldBytes) && DeleteFileW(newCompanion.c_str()),
          "prepare a previous-release companion fixture");
    send(NoteQu::SetState, 0, reinterpret_cast<LPARAM>(&empty));
    NoteQu::loadSidecar(editor, fixture.c_str());
    check(NoteQu::isLegacyCompanion(oldCompanion.c_str()), "rename also protects the older companion signature");
    check(query(0, 5).value == f && readBytes(oldCompanion) == oldBytes && !std::filesystem::exists(newCompanion),
          "previous companion restores all attributes without renaming");
    companionState.links = {{0, 5, "https://example.test/legacy"}};
    const auto macBytes = companionBytes(companionState);
    check(writeBytes(newCompanion, macBytes), "seed historical Mac companion");
    NoteQu::loadSidecar(editor, fixture.c_str());
    check(query(0, 5).value == f && send(NoteQu::HasLinks) && readBytes(oldCompanion) == oldBytes &&
          readBytes(newCompanion) == macBytes, "legacy_mac_companion_link");
    auto mismatched = macBytes;
    mismatched[8] ^= 1;
    check(writeBytes(newCompanion, mismatched), "seed mismatched digest");
    NoteQu::loadSidecar(editor, fixture.c_str());
    check(!send(NoteQu::HasLinks) && !query(0, 5).value.mask && readBytes(newCompanion) == mismatched,
          "legacy_digest_mismatch");
    DeleteFileW(newCompanion.c_str());
    NoteQu::loadSidecar(editor, fixture.c_str());
    DeleteFileW(oldCompanion.c_str());
    NoteQu::State state;
    send(NoteQu::GetState, 0, reinterpret_cast<LPARAM>(&state));
    auto packed = NoteQu::encode(state);
    NoteQu::State parsed;
    check(NoteQu::decode(packed, parsed, 17) && parsed.runs == state.runs,
          "wire roundtrip");
    auto previousPacked = packed;
    previousPacked.replace(0, 8, std::string(NoteQu::previousWireMagic, 8));
    check(NoteQu::decode(previousPacked, parsed, 17) && parsed.runs == state.runs,
          "previous wire version remains readable after the rename");
    check(!NoteQu::decode(packed.substr(0, packed.size() - 1), parsed, 17),
          "truncated sidecar rejected");
    packed[8] = static_cast<char>(255);
    check(!NoteQu::decode(packed, parsed, 17), "invalid format count rejected");
    send(SCI_SETSEL, 0, 5);
    send(SCI_COPY);
    send(SCI_SETSEL, 17, 17);
    send(SCI_PASTE);
    check(text() == "alpha beta\r\ngammaalpha", "clipboard text paste");
    check(query(17, 22).value == f, "clipboard combined styles paste");
    send(SCI_UNDO);
    check(text() == "alpha beta\r\ngamma", "paste undo is one action");
    send(SCI_REDO);
    check(query(17, 22).value == f, "paste redo restores formatting");
    NoteQu::State oldClipboardState;
    oldClipboardState.formats.push_back(f);
    oldClipboardState.runs.push_back({0, 5, 1});
    auto oldClipboardPayload = NoteQu::encode(oldClipboardState);
    oldClipboardPayload.replace(0, 8, std::string(NoteQu::previousWireMagic, 8));
    check(OpenClipboard(editor) != FALSE, "open clipboard for previous-version fixture");
    EmptyClipboard();
    auto oldTextHandle = GlobalAlloc(GMEM_MOVEABLE, 6 * sizeof(wchar_t));
    auto oldFormatHandle = GlobalAlloc(GMEM_MOVEABLE, oldClipboardPayload.size() + 8);
    check(oldTextHandle && oldFormatHandle, "allocate previous clipboard fixture");
    auto oldText = GlobalLock(oldTextHandle);
    memcpy(oldText, L"alpha", 6 * sizeof(wchar_t));
    GlobalUnlock(oldTextHandle);
    auto oldFormatData = static_cast<char *>(GlobalLock(oldFormatHandle));
    const auto oldPayloadSize = static_cast<std::uint64_t>(oldClipboardPayload.size());
    memcpy(oldFormatData, &oldPayloadSize, 8);
    memcpy(oldFormatData + 8, oldClipboardPayload.data(), oldClipboardPayload.size());
    GlobalUnlock(oldFormatHandle);
    SetClipboardData(CF_UNICODETEXT, oldTextHandle);
    SetClipboardData(RegisterClipboardFormatW(NoteQu::previousClipboardName().c_str()), oldFormatHandle);
    CloseClipboard();
    reset("");
    send(SCI_PASTE);
    check(text() == "alpha" && query(0, 5).value == f,
          "previous-release rich clipboard preserves text and all formatting");
    reset("\xC4\xB0\xC4\x9F\xC3\xBC hello");
    apply(0, 6, f, NoteQu::All);
    send(SCI_SETSEL, 0, 6);
    send(SCI_COPY);
    send(SCI_SETSEL, 12, 12);
    send(SCI_PASTE);
    check(query(12, 18).value == f, "Unicode byte positions survive clipboard");
    reset("one\r\ntwo");
    apply(5, 8, f, NoteQu::All);
    send(SCI_SETSEL, 0, 8);
    send(SCI_COPY);
    reset("");
    send(SCI_SETEOLMODE, SC_EOL_LF);
    send(SCI_PASTE);
    check(text() == "one\ntwo" && query(4, 7).value == f,
          "clipboard EOL conversion maps format positions");
    reset("abc");
    apply(0, 3, f, NoteQu::All);
    send(SCI_UNDO);
    auto italic = f;
    italic.bold = false;
    apply(0, 3, italic, NoteQu::Italic);
    check(!send(SCI_CANREDO), "new format invalidates redo branch");
    check(query(0, 3).value.mask == NoteQu::Italic,
          "branch does not resurrect previous style");
    // Exercise real layout and both rendering paths, including wrapping and
    // large fonts.
    send(SCI_SETTECHNOLOGY, SC_TECHNOLOGY_DIRECTWRITE);
    send(SCI_SETWRAPMODE, SC_WRAP_WORD);
    send(SCI_STYLESETFONT, STYLE_DEFAULT, reinterpret_cast<LPARAM>("Consolas"));
    apply(0, 3, f, NoteQu::All);
    ShowWindow(parent, SW_SHOWNOACTIVATE);
    UpdateWindow(parent);
    UpdateWindow(editor);
    check(send(SCI_TEXTHEIGHT, 0) > 20,
          "rich font contributes to layout height");
    send(SCI_SETTECHNOLOGY, SC_TECHNOLOGY_DEFAULT);
    InvalidateRect(editor, nullptr, TRUE);
    UpdateWindow(editor);
    check(send(SCI_GETSTATUS) == 0, "GDI and DirectWrite rendering complete");
    auto largeHeight = send(SCI_TEXTHEIGHT, 0);
    apply(0, 3, NoteQu::Format{}, NoteQu::All);
    check(send(SCI_TEXTHEIGHT, 0) < largeHeight,
          "clear format restores line height");
    reset("small\nBIG\nsmall\ntiny");
    send(SCI_SETWRAPMODE, SC_WRAP_NONE);
    send(SCI_STYLESETSIZE, STYLE_DEFAULT, 10);
    send(SCI_STYLECLEARALL);
    NoteQu::Format sized;
    sized.mask = NoteQu::Size;
    sized.size = 3000;
    apply(6, 9, sized, NoteQu::Size);
    sized.size = 600;
    apply(16, 20, sized, NoteQu::Size);
    auto heightSmall = send(SCI_TEXTHEIGHT, 0);
    auto heightBig = send(SCI_TEXTHEIGHT, 1);
    check(heightBig > heightSmall * 2 && send(SCI_TEXTHEIGHT, 2) == heightSmall,
          "large font changes only its own row height");
    check(send(SCI_TEXTHEIGHT, 3) < heightSmall,
          "smaller than default font has smaller row height");
    send(SCI_GRABFOCUS);
    auto caretHeight = [&](int pos) {
      send(SCI_GOTOPOS, pos);
      InvalidateRect(editor, nullptr, FALSE);
      UpdateWindow(editor);
      MSG msg{};
      while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
      }
      GUITHREADINFO info{sizeof(info)};
      return GetGUIThreadInfo(GetCurrentThreadId(), &info)
                 ? info.rcCaret.bottom - info.rcCaret.top
                 : -1;
    };
    const auto smallCaret = caretHeight(1), bigCaret = caretHeight(7),
               tinyCaret = caretHeight(17);
    std::cout << "CARET " << smallCaret << " " << bigCaret << " " << tinyCaret
              << std::endl;
    check(smallCaret > 0 && bigCaret > smallCaret * 2 && tinyCaret < smallCaret,
          "native caret height follows current character font");
    auto y = [&](int pos) { return send(SCI_POINTYFROMPOSITION, 0, pos); };
    check(y(6) - y(0) == heightSmall && y(10) - y(6) == heightBig,
          "document positions use variable row heights");
    auto x = send(SCI_POINTXFROMPOSITION, 0, 11);
    check(send(SCI_POSITIONFROMPOINTCLOSE, x, y(10) + heightSmall / 2) == 11,
          "mouse hit testing matches variable row positions");
    send(SCI_GOTOPOS, 1);
    send(SCI_LINEDOWN);
    check(send(SCI_LINEFROMPOSITION, send(SCI_GETCURRENTPOS)) == 1,
          "down arrow enters large row");
    send(SCI_LINEDOWN);
    check(send(SCI_LINEFROMPOSITION, send(SCI_GETCURRENTPOS)) == 2,
          "down arrow leaves large row in one step");
    send(SCI_LINEUP);
    check(send(SCI_LINEFROMPOSITION, send(SCI_GETCURRENTPOS)) == 1,
          "up arrow enters large row in one step");
    send(SCI_HIDELINES, 1, 1);
    check(y(10) - y(0) == heightSmall,
          "hidden large row contributes no vertical space");
    send(SCI_SHOWLINES, 1, 1);
    check(y(10) - y(6) == heightBig,
          "showing large row restores vertical space");
    send(SCI_UNDO);
    send(SCI_UNDO);
    check(send(SCI_TEXTHEIGHT, 1) == heightSmall && y(10) == heightSmall * 2,
          "undo restores row metrics and coordinates");
    send(SCI_REDO);
    check(send(SCI_TEXTHEIGHT, 1) == heightBig,
          "redo restores local row height");
    reset("small BIG small");
    sized.size=3000;apply(6,9,sized,NoteQu::Size);
    const auto mixedSmallCaret=caretHeight(1), mixedBigCaret=caretHeight(7);
    check(mixedBigCaret>mixedSmallCaret*2, "caret follows character font within one mixed-size row");
    reset("small\nBIG\nsmall");apply(6,9,sized,NoteQu::Size);
    send(SCI_INSERTTEXT,0,reinterpret_cast<LPARAM>("prefix\n"));
    check(send(SCI_TEXTHEIGHT,2)>send(SCI_TEXTHEIGHT,1)*2, "inserting a line shifts local font metrics");
    send(SCI_UNDO);
    check(send(SCI_TEXTHEIGHT,1)>send(SCI_TEXTHEIGHT,2)*2, "undo line insertion restores local font metrics");
    std::string wrapped(90, 'W');
    wrapped += "\nsmall";
    reset(wrapped.c_str());
    sized.size = 3000;
    apply(0, 90, sized, NoteQu::Size);
    MoveWindow(editor, 0, 0, 220, 250, TRUE);
    send(SCI_SETWRAPMODE, SC_WRAP_CHAR);
    InvalidateRect(editor, nullptr, FALSE);
    UpdateWindow(editor);
    const auto wrappedRows = send(SCI_WRAPCOUNT, 0);
    const auto wrappedHeight = send(SCI_TEXTHEIGHT, 0);
    check(wrappedRows > 1 && y(91) - y(0) == wrappedRows * wrappedHeight,
          "wrapped rows use their document line font height");
    send(SCI_GOTOPOS, 94);
    send(SCI_SCROLLCARET);
    check(y(94) >= 0 && y(94) + send(SCI_TEXTHEIGHT, 1) <= 250,
          "caret scroll keeps small row visible after wrapped large row");
    x = send(SCI_POINTXFROMPOSITION, 0, 93);
    check(send(SCI_POSITIONFROMPOINTCLOSE, x, y(93) + 5) == 93,
          "scrolled hit testing uses the same variable height origin");
    send(SCI_SETWRAPMODE, SC_WRAP_NONE);
    MoveWindow(editor, 0, 0, 900, 450, TRUE);
    reset("abcdef");
    send(SCI_STARTSTYLING, 0);
    send(SCI_SETSTYLING, 6, 7);
    apply(0, 6, f, NoteQu::All);
    check(send(SCI_GETSTYLEAT, 2) == 7, "formatting preserves lexer style IDs");
    send(SCI_EMPTYUNDOBUFFER);
    send(SCI_INSERTTEXT, 3, reinterpret_cast<LPARAM>("X"));
    send(SCI_UNDO);
    check(query(0, 6).value == f,
          "undo after clearing history preserves restored spans");
    auto invalid = f;
    invalid.size = 1000000;
    check(!apply(0, 6, invalid, NoteQu::Size), "invalid font size rejected");
    reset("one two");
    apply(0, 3, f, NoteQu::All);
    send(SCI_SETSEL, 0, 3);
    send(SCI_COPY);
    send(SCI_SETSEL, 4, 7);
    send(SCI_PASTE);
    check(text() == "one one" && query(4, 7).value == f,
          "formatted paste replaces unformatted target");
    send(SCI_UNDO);
    check(text() == "one two" && query(4, 7).value.mask == 0,
          "paste undo restores unformatted target");
    reset("abcd");
    send(SCI_BEGINUNDOACTION);
    send(SCI_INSERTTEXT, 0, reinterpret_cast<LPARAM>("A"));
    apply(0, 1, f, NoteQu::All);
    send(SCI_INSERTTEXT, 5, reinterpret_cast<LPARAM>("Z"));
    send(SCI_ENDUNDOACTION);
    send(SCI_UNDO);
    check(text() == "abcd" && query(0, 4).value.mask == 0,
          "mixed text and format transaction undo");
    send(SCI_REDO);
    check(text() == "AabcdZ" && query(0, 1).value == f,
          "mixed transaction redo");
    send(SCI_SETSAVEPOINT);
    apply(1, 3, f, NoteQu::Bold);
    check(send(SCI_GETMODIFY), "format-only edit leaves save point");
    send(SCI_UNDO);
    check(!send(SCI_GETMODIFY), "undo format reaches save point");
    send(SCI_REDO);
    check(send(SCI_GETMODIFY), "redo format leaves save point");
    HWND second = CreateWindowExW(0, L"Scintilla", L"", WS_CHILD, 0, 0, 100,
                                  100, parent, nullptr, instance, nullptr);
    SendMessage(second, SCI_SETDOCPOINTER, 0, send(SCI_GETDOCPOINTER));
    NoteQu::SelectionFormat shared;
    shared.start = 0;
    shared.end = 1;
    SendMessage(second, NoteQu::GetFormat, 0,
                reinterpret_cast<LPARAM>(&shared));
    check(shared.value == f, "split views share formatting");
    SendMessage(second, SCI_UNDO, 0, 0);
    check(!send(SCI_GETMODIFY), "undo from split view updates shared document");
    DestroyWindow(second);
    reset("left");
    send(SCI_GOTOPOS, 4);
    NoteQu::Format typing;
    typing.mask = NoteQu::All;
    typing.bold = true; typing.size = 2800; typing.fore = RGB(130, 70, 190);
    typing.family = "Arial"; typing.underline = true; typing.strike = true;
    typing.back = RGB(40, 48, 54); typing.highlight = RGB(100, 90, 30);
    check(apply(4, 4, typing, typing.mask), "choose typing format without selection");
    check(!send(SCI_GETMODIFY) && !send(SCI_CANUNDO) && query(0, 4).value.mask == 0,
          "typing choice neither edits existing text nor creates undo action");
    NoteQu::Format italicTyping;
    italicTyping.mask = NoteQu::Italic; italicTyping.italic = true;
    apply(4, 4, italicTyping, NoteQu::Italic);
    typing.merge(italicTyping, NoteQu::Italic);
    check(query(4, 4).value == typing, "pending typing attributes merge and round trip");
    send(WM_CHAR, 'X'); send(WM_CHAR, 'Y');
    check(text() == "leftXY" && query(4, 6).value == typing && query(0, 4).value.mask == 0,
          "typed characters use pending format without changing preceding text");
    send(SCI_UNDO);
    check(text() == "left" && !send(SCI_GETMODIFY), "one undo removes typed text and its format");
    send(SCI_REDO);
    check(text() == "leftXY" && query(4, 6).value == typing, "redo restores typed formatting");
    send(SCI_GOTOPOS, 6);
    check(query(6, 6).value == typing, "end of line controls inherit preceding character");
    apply(6, 6, NoteQu::Format{}, NoteQu::All);
    send(WM_CHAR, 'Z');
    check(query(6, 7).value.mask == 0 && query(4, 6).value == typing,
          "clear typing style leaves preceding formatted text intact");
    apply(7, 7, typing, NoteQu::All);
    send(SCI_GOTOPOS, 0); send(SCI_GOTOPOS, 7);
    check(query(7, 7).value.mask == 0, "moving caret clears pending typing choice");
    reset(""); send(SCI_GOTOPOS, 0);
    apply(0, 0, typing, NoteQu::All);
    send(WM_CHAR, 0x011f); // Turkish g-breve, encoded as two UTF-8 bytes
    check(text() == "\xc4\x9f" && query(0, 2).value == typing,
          "typing style supports empty documents and Unicode characters");
    send(SCI_NEWLINE); send(WM_CHAR, 'B');
    check(query(static_cast<int>(send(SCI_GETLENGTH)) - 1, static_cast<int>(send(SCI_GETLENGTH))).value == typing,
          "typing choice continues across Enter");
    send(SCI_SETREADONLY, 1);
    const auto caret = static_cast<int>(send(SCI_GETCURRENTPOS));
    check(!apply(caret, caret, NoteQu::Format{}, NoteQu::All), "read-only document rejects pending format");
    reset("ab"); send(SCI_GOTOPOS, 2);
    apply(2, 2, typing, NoteQu::All);
    send(SCI_REPLACESEL, 0, reinterpret_cast<LPARAM>("paste"));
    check(text() == "abpaste" && query(2, 7).value == typing,
          "replacement at empty caret uses typing choice");
    reset("plain "); send(SCI_GOTOPOS, 6);
    apply(6, 6, typing, NoteQu::All);
    check(OpenClipboard(parent) != 0, "open clipboard for external plain text fixture");
    EmptyClipboard();
    auto plainHandle = GlobalAlloc(GMEM_MOVEABLE, 12 * sizeof(wchar_t));
    auto plainPointer = static_cast<wchar_t *>(GlobalLock(plainHandle));
    wcscpy_s(plainPointer, 12, L"external");
    GlobalUnlock(plainHandle);
    SetClipboardData(CF_UNICODETEXT, plainHandle); CloseClipboard();
    send(SCI_PASTE);
    check(text() == "plain external" && query(6, 14).value == typing,
          "external plain paste uses chosen insertion formatting");
    send(SCI_UNDO);
    check(text() == "plain " && query(0, 6).value.mask == 0,
          "plain paste and insertion format undo together");
    reset("fresh"); send(SCI_GOTOPOS, 5);
    check(query(5, 5).value.mask == 0, "restoring document state clears typing choice");

    reset("snapshot text");
    check(NoteQu::saveDocument(editor, fixture.c_str(), CP_UTF8, true), "save initial unformatted snapshot");
    auto formatEvents = formatNotifications;
    apply(0, 8, f, NoteQu::All);
    check(formatNotifications > formatEvents,
          "format-only change after snapshot emits backup notification");
    check(NoteQu::saveDocument(editor, fixture.c_str(), CP_UTF8, true), "save format-only snapshot update");
    formatEvents = formatNotifications;
    send(SCI_UNDO);
    check(formatNotifications > formatEvents && query(0, 8).value.mask == 0,
          "format-only undo emits backup notification");
    formatEvents = formatNotifications;
    send(SCI_REDO);
    check(formatNotifications > formatEvents && query(0, 8).value == f,
          "format-only redo emits backup notification");
    reset("snapshot text");
    NoteQu::DocumentContent snapshot;
    check(NoteQu::readDocument(fixture.c_str(), snapshot, true) && snapshot.text == text() &&
          send(NoteQu::SetState, 0, reinterpret_cast<LPARAM>(&snapshot.metadata)) &&
          query(0, 8).value == f && !std::filesystem::exists(newCompanion),
          "snapshot reload restores format without text edits or a companion");
    DeleteFileW(fixture.c_str());
    formatEvents = formatNotifications;
    send(SCI_STARTSTYLING, 0);
    send(SCI_SETSTYLING, 8, 7);
    check(formatNotifications == formatEvents,
          "ordinary lexer styling is not a persistent format change");

    NoteQu::Formatting model;
    std::vector<NoteQu::Format> reference(30);
    std::mt19937 random(7301);
    bool matches = true;
    for (int step = 0; step < 500; ++step) {
      size_t pos = random() % (reference.size() + 1);
      int op = random() % 3;
      if (op == 0) {
        auto inherited =
            reference.empty() ? NoteQu::Format{} : reference[pos ? pos - 1 : 0];
        model.insert(pos, 1);
        reference.insert(reference.begin() + pos, inherited);
      } else if (op == 1 && pos < reference.size()) {
        model.erase(pos, 1);
        reference.erase(reference.begin() + pos);
      } else if (pos < reference.size()) {
        size_t end = pos + 1 + random() % (reference.size() - pos);
        NoteQu::Change c;
        c.start = pos;
        c.end = end;
        c.fields = (random() % 2) ? NoteQu::Bold : NoteQu::Fore;
        c.value.mask = c.fields;
        c.value.bold = true;
        c.value.fore = RGB(10, 40, 170);
        model.apply(c);
        for (size_t i = pos; i < end; ++i) {
          reference[i].mask |= c.fields;
          if (c.fields == NoteQu::Bold)
            reference[i].bold = true;
          else
            reference[i].fore = c.value.fore;
        }
      }
      for (size_t i = 0; i < reference.size(); ++i)
        matches &= model.state.formats[model.at(i)] == reference[i];
    }
    check(matches,
          "500 deterministic span edits match per-character reference");
    DestroyWindow(parent);
    Scintilla_ReleaseResources();
    std::cout << "TOTAL " << checks << " passed" << std::endl;
    return 0;
  } catch (const std::exception &e) {
    std::cerr << "FAIL " << e.what() << std::endl;
    return 1;
  }
}
