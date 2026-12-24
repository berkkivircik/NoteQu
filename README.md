<p align="center">
  <img src="docs/assets/notequ-icon.png" alt="" width="80" height="80">
</p>

<h1 align="center">NoteQu</h1>

<p align="center"><strong>A text and code editor for Windows and macOS</strong></p>

<p align="center">
  Customize your menus, format text in place, and pick up where you left off with session recovery.
</p>

<p align="center">
  <a href="https://github.com/berkkivircik/NoteQu/releases/latest"><img src="https://img.shields.io/github/v/release/berkkivircik/NoteQu?style=flat-square&amp;label=stable&amp;color=176B80" alt="Latest stable release"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-GPLv3-536071?style=flat-square" alt="License: GPLv3"></a>
  <a href="https://www.linkedin.com/in/berkkivircik/"><img src="https://img.shields.io/badge/LinkedIn-Berk%20Kivircik-0A66C2?style=flat-square&amp;logo=data%3Aimage%2Fsvg%2Bxml%3Bbase64%2CPHN2ZyBmaWxsPSIjZmZmIiByb2xlPSJpbWciIHZpZXdCb3g9IjAgMCAyNCAyNCIgeG1sbnM9Imh0dHA6Ly93d3cudzMub3JnLzIwMDAvc3ZnIj48dGl0bGU%2BTGlua2VkSW48L3RpdGxlPjxwYXRoIGQ9Ik0yMC40NDcgMjAuNDUyaC0zLjU1NHYtNS41NjljMC0xLjMyOC0uMDI3LTMuMDM3LTEuODUyLTMuMDM3LTEuODUzIDAtMi4xMzYgMS40NDUtMi4xMzYgMi45Mzl2NS42NjdIOS4zNTFWOWgzLjQxNHYxLjU2MWguMDQ2Yy40NzctLjkgMS42MzctMS44NSAzLjM3LTEuODUgMy42MDEgMCA0LjI2NyAyLjM3IDQuMjY3IDUuNDU1djYuMjg2ek01LjMzNyA3LjQzM2MtMS4xNDQgMC0yLjA2My0uOTI2LTIuMDYzLTIuMDY1IDAtMS4xMzguOTItMi4wNjMgMi4wNjMtMi4wNjMgMS4xNCAwIDIuMDY0LjkyNSAyLjA2NCAyLjA2MyAwIDEuMTM5LS45MjUgMi4wNjUtMi4wNjQgMi4wNjV6bTEuNzgyIDEzLjAxOUgzLjU1NVY5aDMuNTY0djExLjQ1MnpNMjIuMjI1IDBIMS43NzFDLjc5MiAwIDAgLjc3NCAwIDEuNzI5djIwLjU0MkMwIDIzLjIyNy43OTIgMjQgMS43NzEgMjRoMjAuNDUxQzIzLjIgMjQgMjQgMjMuMjI3IDI0IDIyLjI3MVYxLjcyOUMyNCAuNzc0IDIzLjIgMCAyMi4yMjIgMGguMDAzeiIvPjwvc3ZnPg%3D%3D" alt="Berk Kivircik on LinkedIn"></a>
</p>

<p align="center">
  <strong><a href="#download-and-run">Download NoteQu</a></strong> &nbsp;·&nbsp;
  <a href="#features">Features</a> &nbsp;·&nbsp;
  <a href="CHANGELOG.md">Changelog</a> &nbsp;·&nbsp;
  <a href="BUILD.md">Build from source</a>
</p>

## Download and run

Get the latest stable version from [GitHub Releases](https://github.com/berkkivircik/NoteQu/releases/latest).
See the [download guide](DOWNLOADS.md) for package details and checksums.
If you're upgrading from NoteX, follow the [manual transition guide](UPDATING.md#from-notex-to-notequ)
to preserve your profile and formatting companions.

### Windows portable

On Windows x64, extract the ZIP to a writable folder and run `NoteQu.exe`. A clean
package starts with a fresh profile. The Windows binaries are unsigned.

### Native macOS

On Apple Silicon Macs running macOS 14 or later, open the DMG or extract the ZIP,
then copy `NoteQu.app` to Applications. The native app uses AppKit and Cocoa
Scintilla. It is ad hoc signed and has no Apple notarization. See the [macOS guide](macOS/README.md)
for native features and [compatibility limits](macOS/README.md#compatibility-limits).

## Features

### Paste with formatting on Windows and macOS

Starting with NoteQu 1.7.8, the standard Paste command preserves text formatting.
Copy text from a website, Word, or Excel. In NoteQu, press **Ctrl+V** on Windows
or **Command+V** on macOS.

When the source app provides HTML or RTF, NoteQu keeps fonts, sizes, text and
background colors, bold, italic, underline, strikethrough, and supported web links.
For spreadsheets, NoteQu puts tabs between cells and line breaks between rows.
You can undo the entire paste in one step. If the clipboard contains only plain
text, NoteQu pastes it as is.

### Rich editing in the development build

The new commands are under **Edit > Formatting** on Windows and **Format** on
macOS. Select part of a paragraph to change the selected characters. Paragraph
commands affect every paragraph the selection touches. A selection ending at
the start of the next paragraph leaves that paragraph alone.

- **Reset Formatting** can remove just the text color, background, or highlight.
  Pick **Custom reset** for any combination. One Undo restores all selected
  properties. **Clear all formatting** keeps the text and link addresses.
- Set superscript, subscript, small caps, character spacing, underline style,
  or double strikethrough. Paragraph controls include alignment, indents,
  line spacing, and space before and after a paragraph.
- Create bulleted, numbered, and multilevel lists. Enter continues an item.
  Tab and Shift+Tab adjust its level. Pasting into a plain-text app includes
  the visible markers. Literal text such as "1. Introduction" stays editable.

**Settings > Paste** selects the default. **Keep Source Formatting** is the
initial setting. **Match Destination** uses local appearance and keeps link
addresses and list structure. **Text Only** removes live links and writes list
markers as text. **Paste Without Colors** drops text color, background, and
highlight. **Paste Special** lets you pick individual properties.

Use **Paste Options** beside a recent rich paste to change that insertion.
Escape dismisses it. Copy publishes HTML, RTF, plain text, and NoteQu data
when supported. The receiving application chooses a format and may substitute
fonts or ignore unsupported styles. Spreadsheet transfers carry cell text and
supported styles. Formulas, images, and spreadsheet layout are outside this
feature.

### Windows portable features

The Windows portable edition includes a redesigned toolbar and the following editing features. See the [macOS guide](macOS/README.md) for native workflows and settings.

- Apply fonts, sizes, bold, italic, underline, strikethrough, and colors to text ranges.
- Select text and press **Ctrl+K** to attach an HTTP or HTTPS link. Ctrl+click
  opens the address. Right-click the linked text to edit or remove its link.
  You can reassign **Insert or Edit Link** in **Settings > Shortcut Mapper**.
- Set the format for text you type next, copy formatting, and create lists.
- Use line and caret heights that follow the formatting on each line.
- Reorder and hide menu items with persistent menu customization.
- On Windows, use the ellipsis on the formatting toolbar to show, hide, reorder,
  or restore its items. NoteQu saves the layout in your profile.
- Recover unsaved text and formatting through session snapshots.
- Use English, Turkish, or Spanish interface translations; syntax highlighting
  support is independent of the interface language.

### Single-file documents in the development build

New notes default to a single `.notequ` file. If you format a plain-text or
code file, Save As suggests a native file with the same base name. The source
stays intact. A plain-text export leaves the native document open.

NoteQu can read older documents and matching legacy formatting companions.
It leaves existing companions untouched and creates no new formatting file.
An older native document keeps its version while its features fit. Its first
incompatible save asks for approval before updating the same file. Cancel
leaves the disk copy and open edits intact. Older releases may be unable to
open the updated file.

The Windows package uses GDI rendering and ships with the NoteQu updater. The upstream Notepad++ updater and optional third-party plugins are excluded from the clean package.

## Source and build

NoteQu is an independent fork of Notepad++ 8.9.8.1 maintained by Berk Kivircik.
This is the active repository for development, issues, signing preparation, and
releases. See [source provenance](SOURCE_PROVENANCE.md) for the upstream base
and verification steps.

The repository includes the modified editor, Scintilla, Lexilla, Boost.Regex,
build scripts, tests, and portable packaging inputs. See [BUILD.md](BUILD.md).
Each public release identifies its matching source tag and archive. Use the exact source revision for any binary you redistribute.

## License and attribution

NoteQu is distributed under the **GNU General Public License, version 3**.
See [LICENSE](LICENSE) for the complete license. The original Notepad++ license
and copyright notice are preserved in [LICENSES/Notepad-plus-plus-LICENSE.txt](LICENSES/Notepad-plus-plus-LICENSE.txt).
NoteQu modifications: Copyright (C) 2026 Berk Kivircik.
Original Notepad++ copyrights, including Don HO's, are preserved.
See [MODIFICATIONS.md](MODIFICATIONS.md), [CHANGELOG.md](CHANGELOG.md),
and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

You may use NoteQu commercially, study and modify its source, and redistribute
it under the applicable license terms. No additional license fee or permission
from the NoteQu maintainer is required. The software is provided without warranty.
Separate components and fonts retain their own license terms.

NoteQu is not an official Notepad++ release and is not endorsed by the upstream
project. Report NoteQu issues in the [canonical issue tracker](https://github.com/berkkivircik/NoteQu/issues). Upstream documentation is
retained in the `UPSTREAM_*.md` files for reference.

## Upgrading an existing portable installation

The first upgrade from NoteX (before 1.7.0) is manual on both platforms. See [From NoteX to NoteQu](UPDATING.md#from-notex-to-notequ) for the platform-specific steps.

On Windows, follow these steps to preserve your existing portable profile.

Close the application normally and back up the complete existing directory.
Keep the same installation path. Preserve `config.xml`, `session.xml*`, `backup/`,
`.notex` companions, menu settings, user shortcuts, translations, and customized
syntax/theme files. Replace application files without deleting the profile.
The fresh-install ZIP contains default configuration; do not overwrite a user's
configuration with those defaults. Keep any legacy companions with their original
files until you have checked your saved native documents.

If an existing Windows shortcut still shows the old name, rename it to `NoteQu`
and confirm that it points to the current `NoteQu.exe`.

## Updates and code signing

NoteQu checks GitHub for updates automatically by default. Use **Automatic Update Checks** in the Windows Help menu or macOS NoteQu menu to turn off background checks. Manual checks remain available on both platforms.

The updater verifies a signed inventory before installing application files and preserves user profiles and documents. See [Updating NoteQu](UPDATING.md) for installation and recovery, the [code signing policy](CODE_SIGNING.md) for platform signing status, and the [privacy policy](PRIVACY.md) for network and local storage behavior.
