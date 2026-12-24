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
For versions before 1.7.0, follow the [manual upgrade guide](UPDATING.md#from-notex-to-notequ)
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

### Rich editing in NoteQu 1.7.9

You can now [edit the same document on Windows and macOS](#moving-documents-between-windows-and-macos).
Save a single `.notequ` file to keep the text, links, character styles, paragraphs,
and lists together. For installation and update details, see the
[1.7.9 release notes](https://github.com/berkkivircik/NoteQu/releases/tag/v1.7.9).

| Task | Windows | macOS |
| --- | --- | --- |
| Edit character styles, paragraphs, or lists | **Edit > Formatting** | **Format** |
| Reset selected properties | **Edit > Formatting > Reset Formatting** | **Format > Reset Formatting** |
| Set the default paste mode | **Settings > Paste** | **NoteQu > Settings > Paste** |
| Assign shortcuts | **Settings > Shortcut Mapper** | **NoteQu > Shortcut Editor** |

Formatting commands are also available from the toolbar and the editor's
context menu. Select text to style individual characters. Paragraph commands
apply to the paragraphs you select. Ending the selection at the start of the
next paragraph leaves that paragraph unchanged.

#### Remove a background without losing the rest

Suppose a passage copied from Word has blue text, a gray background, and a
yellow highlight. Select the passage and choose
**Reset Formatting > Background color**. The gray background disappears.
The blue text, yellow highlight, bold words, and links stay in place.
Choose **Text color** to restore the default
foreground, or **Highlight** to remove only the highlight.

- Reset a single property, such as font size, underline, alignment, or list structure.
- Use **All colors**, **Font and size**, or **Paragraph formatting** for common
  combinations. **Custom reset** lets you pick several properties and undo the
  whole change in one step.
- **Clear all formatting** keeps the text and link destinations. Remove a link
  separately to keep its label without the address.

#### Style text, paragraphs, and lists

- **Character** — Mix fonts, sizes, bold, italic, and colors. Apply superscript
  or subscript, small caps, and character spacing. Choose single, double, dotted,
  dashed, or wavy underlines and single or double strikethrough.
- **Paragraph** — Align left, center, align right, or justify. Set left, right,
  first-line, and hanging indents, line spacing, and space before or after a paragraph.
- **Lists** — Use bullets, numbers, nested numbering, letters, or Roman numerals.
  Restart at a chosen number or continue an earlier sequence. Press **Enter**
  (**Return** on Mac) to continue, then **Tab** or **Shift+Tab** to change levels.

### Paste with formatting on Windows and macOS

Copy text from a website, Word, Excel, or another NoteQu document. Press
**Ctrl+V** on Windows or **Command+V** on macOS. Use **Paste Options** beside
a recent rich paste to change that insertion without copying again. Press **Esc**
to dismiss the menu. You can undo a paste and its formatting in one step.

| Paste mode | What you get |
| --- | --- |
| **Keep Source Formatting** (default) | Supported source styles and links. Complete paragraphs can carry their alignment, spacing, indents, and list structure. |
| **Match Destination** | The surrounding text and paragraph appearance, with link targets and list structure preserved. |
| **Text Only** | Text without source styling or live links. List numbers, bullets, and indentation become ordinary text. |
| **Paste Without Colors** | Other supported styles and links, with text colors, backgrounds, and highlights removed. |
| **Paste Special** | Your choice of character properties, paragraph properties, list structure, and links. You can remember these choices in paste settings. |

Pasting a few words into a sentence keeps the surrounding paragraph's layout.
When a paste spans several paragraphs, complete paragraphs in the middle can
keep their own layout even if the first or last line joins existing text.

Copying out of NoteQu offers native data, HTML, Rich Text Format (RTF), and
plain text when available. The receiving app chooses a format. Plain-text
apps get visible list markers and indentation. Spreadsheet cells transfer as
text with tabs between cells and line breaks between rows. Supported cell text
styles can travel with the text. Formulas, images, borders, and page layout
are outside the text transfer.

### Moving documents between Windows and macOS

1. Save your note as `.notequ` in NoteQu 1.7.9. New notes use this format by default.
2. Copy just that file to the other computer and open it in NoteQu 1.7.9.
3. Edit and save there. Move the updated file back to continue on the first computer.

The file carries Unicode text, character and paragraph formatting, nested list
levels and numbering, and HTTP or HTTPS link labels and destinations. Fonts
are referenced by name. If a font is missing, substitution can change line
breaks. Session tabs, application preferences, and shortcuts stay on each computer.

| Starting point | What happens when you save |
| --- | --- |
| A formatted text or source code file | NoteQu suggests a `.notequ` copy with the same base name. For example, saving a formatted `notes.txt` as `notes.notequ` preserves the original `notes.txt`. |
| An older native note | NoteQu keeps its current format when possible. The first incompatible save asks before upgrading the same file in place. Cancel keeps the file on disk and the edits in the editor. Older versions may be unable to open the upgraded file. |
| A file with a matching legacy formatting companion | NoteQu reads the existing formatting and leaves the companion in place. Saving a native copy puts the formatting inside the document. |
| A native note exported as plain text | The native note stays open. The export includes visible list markers and indentation, without rich styles or active links. |

The 1.7.9 release tests moved documents in both directions between Windows
and **macOS 15** and **macOS 26**. Each editor inserted a nested list item,
undid and redid the edit, and saved the file. Reopening it on the original
platform confirmed the expected text, styles, link targets, numbering, and file
bytes. See the [macOS guide](macOS/README.md#sharing-documents-with-windows)
for a walkthrough.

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
- Use English, Turkish, or Spanish interface translations. Syntax highlighting
  works independently of the interface language.

The Windows package uses GDI rendering and ships with the NoteQu updater.
The clean package excludes the upstream Notepad++ updater and optional
third-party plugins.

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

For an existing 1.7.8 installation, choose **Help > Check for NoteQu Updates**
on Windows or **NoteQu > Check for Updates** on macOS. The in-app upgrade to
1.7.9 passed on Windows, macOS 15, and macOS 26 with unsaved sessions and
custom settings. Versions before 1.7.0 require a [manual upgrade](UPDATING.md#from-notex-to-notequ).

For a manual Windows upgrade, close NoteQu normally and back up the entire folder.
Keep the same installation path. Preserve `config.xml`, `session.xml*`, `backup/`,
legacy formatting companions, menu settings, user shortcuts, translations,
and customized syntax and theme files. Keep your settings when extracting the
fresh-install ZIP, which includes default configuration files. Keep any legacy
companions with their original files until you have checked the saved native notes.

If an existing Windows shortcut still shows the old name, rename it to `NoteQu`
and confirm that it points to the current `NoteQu.exe`.

## Updates and code signing

NoteQu checks GitHub for updates automatically by default. Use **Automatic Update Checks** in the Windows Help menu or macOS NoteQu menu to turn off background checks. Manual checks remain available on both platforms.

The updater verifies a signed inventory before installing application files and preserves user profiles and documents. See [Updating NoteQu](UPDATING.md) for installation and recovery, the [code signing policy](CODE_SIGNING.md) for platform signing status, and the [privacy policy](PRIVACY.md) for network and local storage behavior.
