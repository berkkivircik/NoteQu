# NoteQu 1.7.9 on Windows and macOS

[NoteQu 1.7.9](https://github.com/berkkivircik/NoteQu/releases/tag/v1.7.9) shares its text formatting engine and `.notequ` document format across Windows x64 and Apple Silicon Macs running macOS 14 or later. Windows uses Win32 and GDI. The Mac app uses AppKit and Cocoa Scintilla.

For a command-by-command lookup, open [WINDOWS_COMMANDS.csv](WINDOWS_COMMANDS.csv). For a walkthrough, see the [Mac user guide](README.md#rich-editing-in-notequ-179) or [document migration guide](../UPDATING.md#migrate-existing-documents).

## Where to find the commands

The paths below use the default English menus. Custom layouts and shortcut assignments are local to each installation.

| Task | Windows | macOS |
| --- | --- | --- |
| Format the selection | **Edit > Formatting**, the **A▾** toolbar button, or **Formatting** in the editor context menu | **Format**, the **Aa ▾** toolbar button, or **Format** in the editor context menu |
| Change a color | Use the font color, background, or highlight button. Open its dropdown for **Automatic** or **No color**. | Choose **Text Color**, **Background Color**, or **Highlight Color** under **Format**. **Aa ▾ > Colors** also offers **Automatic** and **No color**. |
| Copy a style without copying text | **Copy formatting**, then **Apply copied formatting** on the toolbar | **Format > Copy Formatting**, then **Format > Paste Formatting** |
| Set a shortcut | **Settings > Shortcut Mapper** | **NoteQu > Shortcut Editor** |
| Customize controls | Use **View > Customize Main Toolbar** for the main toolbar. Use the ellipsis on the formatting toolbar to reorder or hide its controls. | **NoteQu > Customize Menus** and **Customize Editor Context Menu** change menus. Mac toolbar layouts are fixed. |
| Assign or edit a web link | Select text and press **Ctrl+K** or choose **Edit > Insert or Edit Link**. | **Format > Add or Edit Link**. Assign a shortcut if desired. There is no default key for this command. |
| Open or remove a link | **Ctrl+click** opens the target. Right-click linked text for **Edit Link** or **Remove Link**. | **Control-click** opens the target. Use **Format > Add or Edit Link** to change the address or **Format > Remove Link** to keep just the label. |

### Character, paragraph, and list commands

Both platforms group the 57 shared formatting commands into four submenus. For example, **Edit > Formatting > Character > Superscript** on Windows maps to **Format > Character > Superscript** on Mac. With a selection, character commands style the selected text. With one empty caret, they can set the style for subsequent typing.

| Group | Available actions and behavior |
| --- | --- |
| **Character** | Toggle superscript, subscript, or small caps. Superscript and subscript share one baseline setting. Small caps preserve the underlying letters. Set character spacing from −96 to 96 pt. |
| **Character** decorations | Choose single, double, dotted, dashed, or wavy underline and single or double strikethrough. The toolbar buttons toggle underline and strike. The submenu applies a particular style. |
| **Paragraph** alignment | Align left, center, align right, or justify. Justification leaves the final row of a wrapped paragraph unstretched. A selection ending at the start of the next paragraph leaves that paragraph unchanged. |
| **Paragraph** spacing | Set left and right indents and space before or after a paragraph from 0 to 1,440 pt. A positive first-line indent moves the first line inward. A negative value creates a hanging indent. Line spacing accepts 25% to 1,000%, with 100% for single spacing. |
| **Lists** | Use bullets, decimal or multilevel numbering, lowercase or uppercase letters, and lowercase or uppercase Roman numerals. Restart at a number from 1 to 1,000,000 or continue a preceding list. |
| **Lists** levels | **Enter** on Windows or **Return** on Mac continues the list. **Tab** and **Shift+Tab** change a structured item's level. Generated labels follow the list structure. A manually typed prefix remains part of the text. |

Windows starts the numeric fields at 0 pt for spacing and indents, 100% for line spacing, and 1 for a numbering restart. Mac dialogs show the current character or paragraph value and use the system's decimal format. Both toolbar font size controls accept 6 to 96 pt. On Mac, **Command+B**, **Command+I**, and **Command+U** toggle bold, italic, and underline.

### Reset only what you select

Open **Edit > Formatting > Reset Formatting** on Windows or **Format > Reset Formatting** on Mac. If a passage has blue text, a gray background, and yellow highlighting, **Background color** removes the gray while leaving blue text and yellow highlights in place. **Highlight** removes the yellow independently.

| Reset group | Properties affected |
| --- | --- |
| Individual character resets | Bold, italic, underline, strikethrough, font, size, text color, background, highlight, superscript and subscript, character spacing, or small caps |
| Individual paragraph and list resets | Alignment, left indent, right indent, first-line or hanging indent, space before, space after, line spacing, or list structure |
| **All colors** / **Font and size** | Clear all three color properties together, or reset the font family and size together. |
| **Paragraph formatting** | Reset alignment, indents, and spacing. Use **List structure** to remove list metadata separately. |
| **Custom reset** | Choose multiple properties. One Undo restores all changes made by the reset. |
| **Clear all formatting** | Clear character, paragraph, and list formatting. Text and link destinations remain intact. Use **Remove Link** separately. |

## Copy and paste

| Task | Windows | macOS |
| --- | --- | --- |
| Standard copy and paste | **Ctrl+C** and **Ctrl+V** | **Command+C** and **Command+V** |
| Choose a mode before pasting | **Edit > Formatting > Paste Options** when no recent paste is active | **Edit > Paste As** |
| Change the most recent rich paste | Use the temporary **Paste Options** button or **Edit > Formatting > Paste Options**. | Use the temporary button or **Edit > Paste Options**. The menu item requires an eligible recent paste. |
| Set a default or remember a custom selection | **Settings > Paste** in the Windows profile | **NoteQu > Settings > Paste** in Mac preferences |
| Inspect clipboard HTML | **Edit > Paste Special > Paste HTML Content** inserts the source. | **Edit > Paste HTML Source** inserts the source. |
| Use the dedicated RTF command | **Edit > Paste Special > Paste RTF Content** inserts raw RTF text. | **Edit > Paste RTF Formatting** imports styled text. For consistent rich paste across platforms, use the standard Paste command. |

Both editors offer five modes. A one-time choice leaves the saved default unchanged.

| Mode | Result |
| --- | --- |
| **Keep Source Formatting** | The default. Keep supported styles and links. Whole paragraphs can carry their layout. A phrase pasted into a sentence follows the surrounding paragraph's layout. |
| **Match Destination** | Use the destination's character and paragraph appearance. Keep link targets and list structure for independent list items. |
| **Text Only** | Strip source styles and live links. List numbers, bullets, and indentation become text. The typing style at the destination can still apply. |
| **Paste Without Colors** | Drop text color, background, and highlight while retaining other supported properties. |
| **Paste Special** | Choose which character styles, paragraph properties, list structure, and links to keep. The reset checklist instead selects what to remove. |

While **Paste Options** is available, change the mode or use its **Reset Formatting** submenu on the inserted range. Moving the caret away, changing the selection, editing, or undoing invalidates that range. **Esc** dismisses the options. Use a single ordinary selection for rich paste. Multiple carets use the plain-text path.

A supported selection can offer native NoteQu data, HTML, RTF, and plain text to other apps. The receiving app chooses a format. Plain-text copies include visible list markers. Spreadsheet cells transfer with tabs between columns and line breaks between rows. Formulas, images, cell borders, and page layout are outside the text transfer.

## Documents and platform differences

- **Shared file.** New notes default to one `.notequ` document. It carries Unicode text, character formatting, paragraphs, nested list levels and numbering, and HTTP or HTTPS link labels and destinations. Send just that file. Font substitution and platform rendering can change line breaks.
- **Earlier native files.** A normal save keeps the earlier format when compatible. On the first incompatible save, **Yes** on Windows or **Update and Save** on Mac upgrades the same file. Choose **No** or **Cancel** to leave it unchanged and keep the edits open. Older versions may be unable to open the upgraded file. Use **Save As** with a new filename to keep the original.
- **Text and code.** Saving a formatted plain file suggests a native copy with the same base name. Save the copy to preserve the original. Both apps read matching legacy formatting companions and leave them in place. **Export Plain Text** writes visible list markers and link labels without the formatting or link targets. An ANSI conversion on Windows can clear undo history and prompts first. macOS offers **Encoding > Open with Legacy Encoding** for older text files.
- **Local state.** Windows portable profiles and Mac Application Support profiles remain separate. Sharing a document does not move open tabs, Windows session paths, shortcuts, plugins, or preferences. Mac session exports may include unsaved text and should be kept private.

## Reading the command inventory

The [CSV](WINDOWS_COMMANDS.csv) has **565 entries**. Several controls can invoke the same action. Each row maps a Windows entry to a Mac control, substitute, or limitation. Behavioral checks are listed separately below.

| Windows entry | Rows | How to read the mapping |
| --- | ---: | --- |
| Main menu resource | 481 | Distinct `IDM_*` symbols from `IDR_M30_MENU` in [Notepad_plus.rc](../PowerEditor/src/Notepad_plus.rc). This excludes the separate system tray menu. |
| Shared formatting actions | 57 | Numeric Windows IDs from `IDM_NOTEQU_RICH` (49800) plus the zero-based index in [NoteQuCommands.h](../scintilla/include/NoteQuCommands.h). Mac entries show the menu path and the `notequ.` identifier assigned in [RichCommands.inc](RichCommands.inc). |
| Paste options and preferences | 2 | `IDM_NOTEQU_PASTE_OPTIONS` (49870) and `IDM_NOTEQU_PASTE_SETTINGS` (49871) are separately assignable in the Windows shortcut mapper. |
| Paste mode choices | 5 | 49880–49884 are Windows popup choices in [NoteQuRichTools.h](../PowerEditor/src/NoteQuRichTools.h). The Mac app offers five **Paste As** commands and the same choices for a recent paste. |
| Link context actions and automatic updates | 3 | Two context commands edit and remove links. A separate Help menu command controls background update checks. |
| Formatting toolbar | 17 | The 15 [toolbar items](../PowerEditor/src/NoteQuToolbarLayout.h) plus the Customize and Advanced controls. The `NoteQuToolbar::` and `NoteQuTools::` names distinguish local controls from global menu IDs. |

Filter the numeric rows by range for **Character** (49800–49810), **Paragraph** (49811–49820), **Lists** (49821–49831), and **Reset Formatting** (49832–49856). The last group has 20 individual resets, three presets, a custom reset, and a full reset. For example, 49839 is **Reset Formatting > Background color**. The toolbar's **Text background color** picker sets a color instead.

The **disposition** column describes the Mac equivalent. **Native implementation** (543) means the Mac app provides the action, sometimes through a different menu. **Native substitute** (10) covers a related Mac workflow with different behavior. **Windows-only integration** (4) has no direct Mac equivalent. **Excluded by scope** (7) covers macros and Windows plugins. **Intentionally disabled** (1) refers to the upstream updater proxy.

## Feature and verification matrix

| Windows capability | Native macOS implementation | Behavioral verification |
| --- | --- | --- |
| Character styles, paragraph layout, and lists | Shared Scintilla editing and layout with native controls | [RichCases.h](../scintilla/test/notequ/RichCases.h) checks selection boundaries, list levels, and grouped undo. [LayoutCases.h](../scintilla/test/notequ/LayoutCases.h) covers baseline changes, small caps, spacing, wrapping, and caret positions. |
| Individual and combined resets | The Format menu, editor context menu, toolbar, and shortcut editor route to the shared commands. | [FeatureTests.inc](FeatureTests.inc) exercises background reset through all four routes and checks that highlight and bold survive. Custom reset and undo have separate engine tests. |
| Rich paste and temporary options | Native pasteboard, shared HTML and RTF import and export, editable paste choices | [ParityTests.inc](ParityTests.inc) checks Unicode ranges, Word colors, Excel cells, invalid data, and multiple carets. [TransferCases.h](../scintilla/test/notequ/TransferCases.h) covers clipboard conversion. |
| Native documents and legacy files | Shared document codec with native file dialogs and storage | [StorageCases.h](../scintilla/test/notequ/StorageCases.h) checks file versions, integrity, legacy metadata, and save decisions. [Windows integration tests](../PowerEditor/Test/NoteQu/rich_editing_smoke.py) exercise native save prompts. |
| Typed list prefixes | Native Return handling for literal bullets and numbers | Tests include empty items, indentation, splitting a line, LF/CRLF/CR, multiple carets, read-only behavior, undo, and redo. |
| Many open documents | Left-aligned wrapping tabs, at most four visible rows, vertical scrolling, previous/next, Control-Tab, searchable picker, drag order, pins, colors, group close | 100-document layout, selection preservation, wraparound, pin records; real AppKit screenshots |
| File operations and recovery | Save/copy/rename/reload/all-save, Trash, recent/reopen, native session export/load, atomic snapshots outside the app | Collision protection, stale disk checks, encoding/format preservation, previous snapshot fallback, restart, replacement, forced termination after a completed snapshot |
| Split/clone/move to another view | Shared Scintilla document; independent selection, scroll and zoom; horizontal/vertical splits; separate axis synchronization | Shared text/format/undo, focused editor commands, pane transfer and read-only clones in WorkbenchTests and ParityTests |
| Independent instance | Separate process and recoverable profile; original document remains open; reopen saved instance | Child process verifies exact unsaved Unicode text and formatting; profile locking tests prevent concurrent writers |
| Find/replace, selection scope, mark, brace navigation | Boost.Regex or ICU, case/whole-word flags, incremental search, captured selection, results window, six mark styles | UTF-8 offsets, captures, invalid expressions, scoped results, grouped replacement undo; stale captured selections fail closed |
| Find/replace in files | Folder/open-document/project/current-document scopes, filters, preview, cancellation, backups, stale checks | Unicode and UTF-16 searches, exclusions, replacement plans, changed-file rejection, backup manifests, real editor saves and undo in WorkbenchTests |
| Line, case, comment and selection operations | Native commands plus shared Scintilla actions | Representative line reversal/removal/case operations and grouped undo; numeric parser tests include very large integers and signed decimals |
| Column mode and editor | Rectangular selection, text columns, checked signed numeric sequences with repeat/base/width | Numeric formatting, repeats, negative values, overflow rejection; editing stays in the focused document |
| Bookmarks and change navigation | Shared markers; next/previous, copy/cut/replace/delete/invert; change markers | Bookmark persistence and line operations; shared engine behavior retained |
| Syntax and completion | 95 shared language definitions, linked Lexilla engines, bundled API definitions, word/function/path completion and parameter hints | Every catalog lexer is instantiated; representative Python API loading and actual lexer styling tested; not every language grammar or API overload is exhaustively tested |
| User-defined languages | Native editor with legacy-compatible rules and optional shared UDL lexer rules: keywords/prefixes, comments, operators, numbers, delimiters/nesting and folding | Validation, Unicode custom styling, prefix keywords and delimiter styling, native configuration round trips |
| Themes and syntax styles | Native theme editor plus per-lexer style colors, fonts, sizes and traits | Draft validation/cancel, theme application, fractional sizes and actual syntax style application |
| Preferences and shortcuts | Compact grouped preferences; native shortcut editor with conflicts and reset; native JSON settings | Real editor settings, cancel behavior, fractional fonts, conflict rejection, persistence; screenshots of the actual dialogs |
| Menu and context menu customization | Stable command IDs, visibility/order, independent reset and protected recovery commands | Existing menu persistence/reset tests; native command catalog and context configuration validation |
| Function List and project panels | Shared parser rules and Boost.Regex; three project panels plus folder workspace | Parser fixtures, asynchronous outline population, symbol navigation, XML workspace round trips, stale workspace protection |
| Encoding and EOL | UTF-8/BOM, UTF-16 LE/BE, explicit single/multibyte legacy encodings, CR/LF/CRLF | All 256 entries in each of 42 shipped single-byte maps are checked for defined-scalar round trips or rejection; representative native legacy conversion and Unicode save tests |
| Clipboard and text tools | RTF/HTML paste, binary clipboard, app-scoped history, redaction, dates, native Character Viewer | RTF Unicode/formatting and grouped undo; history is session-local and limited to NoteQu clipboard actions |
| Document map and display | Clickable line overview; folding levels, whitespace/EOL/Unicode representations, RTL/LTR, fullscreen, focus and floating modes | Native document-map/tab screenshots; editor display preferences and layout tests |
| Run and hashes | Explicit zsh command runner, native environment variables, stop/output limits, saved commands; MD5/SHA-1/SHA-256/SHA-512 | Literal Unicode environment values cannot become shell source; process-group stop; standard SHA-256 vector |
| OS integration | Finder, Terminal, Trash, installed macOS browsers, AppKit print dialog/print-now | Source-reviewed native API paths; physical printers and third-party browser installations are environment-dependent and not exercised by hosted CI |

## Platform substitutions and boundaries

- **Interface.** The Windows distribution offers English, Turkish, and Spanish. The new formatting and paste controls on Mac include all three languages. Some other Mac menus and dialogs use US English. Menu layout, font metrics, and keyboard shortcuts vary by platform.
- **System integration.** Windows DLLs, plugin management, file attributes, Internet Explorer, shell commands, and Windows-specific command-line options have no direct Mac implementation. The Mac app uses Finder, Terminal, Trash, AppKit printing, and installed browsers. Macro parity is outside this comparison. Earlier native macro records remain readable.
- **Preferences.** The Mac app uses validated JSON for native settings. Windows configuration files are not automatically imported. Compatible project XML remains supported. The Mac document map is a line overview and clipboard history records only NoteQu actions.
- **Editing.** Optional bracket and quote pairing applies to one selection. With multiple selections the editor uses normal Scintilla typing. Typed list continuation can work at multiple carets.
- **Search and encoding.** Search and Function List input is bounded to 16 MB per document. File searches allow up to 10,000 files and 20,000 matches. Complex expressions have execution limits. NoteQu rejects incomplete replacement plans, undefined encoding bytes, and lossy conversions. Boost and ICU expressions must match the selected engine.
- **Updates.** Windows uses **Help > Check for NoteQu Updates** and macOS uses **NoteQu > Check for Updates**. Both offer **Automatic Update Checks**. Windows reuses the `IDM_UPDATE_NPP` menu slot for the NoteQu updater. The upstream updater remains disabled.

## Release verification

The following results apply to [v1.7.9](https://github.com/berkkivircik/NoteQu/tree/v1.7.9), built from `b5d5688aa1b70d9ed0dcf1672f51d936314073cd`. Tests used synthetic documents and isolated profiles.

| Check | Recorded result |
| --- | --- |
| [Windows validation](https://github.com/berkkivircik/NoteQu/actions/runs/51567020046) | 254 native checks and 22 menu checks passed. Tests covered the same reset through the menu, toolbar, context menu, and Shortcut Mapper, as well as update confirmation, cancellation, reopening, and external file changes. |
| [Native Mac tests](https://github.com/berkkivircik/NoteQu/actions/runs/51567020060) | The same Apple Silicon build passed 12,040 checks on macOS 15.8.3 and 12,040 on macOS 26.7.3. Tests included RTF background and highlight resets, all five paste menu choices, a reassigned reset shortcut, and session recovery. |
| [Document exchange](../scintilla/test/notequ/Exchange.h) | Windows and each Mac opened and edited each other's single-file notes. Tests inserted a nested item, checked renumbering, undid and redid the edit, saved twice, and reopened the returned files. Unicode text, styles, paragraph data, link targets, list labels, and file bytes matched in both directions. |
| [In-app upgrade](https://github.com/berkkivircik/NoteQu/actions/runs/51598140701) | The published 1.7.8 installation upgraded to 1.7.9 on Windows, macOS 15, and macOS 26. Tests verified signatures, normal shutdown, launch of the updated app, unsaved session recovery, and preservation of custom settings. |

[Mac integration tests](test.py) also cover normal restart, app replacement, recovery after process termination, and profiles created by versions 1.3.2, 1.3.3, 1.4.0, and 1.4.1. The tests check each older download against a pinned SHA-256 digest. The workflow verifies the ad hoc signature, mounts the DMG read-only, compares the app with the ZIP build input, and checks the Applications shortcut. The app is ad hoc signed and has no Apple notarization.

These results cover the tested systems and fixtures. Each suite reports its own checks. A command mapping alone does not establish that a separate end-to-end test exercised it. Hosted tests do not establish behavior on every physical Mac, font set, language, theme, keyboard layout, external app, printer, or plugin.
