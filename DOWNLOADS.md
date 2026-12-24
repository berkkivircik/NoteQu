# Download NoteQu

[NoteQu 1.7.9](https://github.com/berkkivircik/NoteQu/releases/tag/v1.7.9) lets you edit the same `.notequ` document on Windows and macOS. One file holds the text, formatting, lists, and embedded links.

NoteQu is an independent text and code editor with recovery for unsaved documents. The Windows edition is based on Notepad++. The native Apple Silicon edition uses AppKit and Cocoa Scintilla.

**Already using NoteQu?** Use **Help > Check for NoteQu Updates** on Windows or **NoteQu > Check for Updates** on macOS. The in-app upgrade from 1.7.8 to 1.7.9 was tested on Windows, macOS 15, and macOS 26. For an installation older than 1.7.0, follow the [manual upgrade steps](UPDATING.md#from-notex-to-notequ).

## Choose a 1.7.9 download

| System | Download | Install |
| --- | --- | --- |
| Windows x64 | [Portable ZIP](https://github.com/berkkivircik/NoteQu/releases/download/v1.7.9/NoteQu-1.7.9-portable-x64.zip) | Extract the entire ZIP to a new, writable folder and run `NoteQu.exe`. |
| Apple Silicon, macOS 14 or later | [DMG](https://github.com/berkkivircik/NoteQu/releases/download/v1.7.9/NoteQu-1.7.9-macos-arm64.dmg) or [ZIP](https://github.com/berkkivircik/NoteQu/releases/download/v1.7.9/NoteQu-1.7.9-macos-arm64.zip) | Open the DMG or extract the ZIP, then copy `NoteQu.app` to Applications. Both downloads contain the same app. |

The portable ZIP includes default settings. Extracting it over an existing Windows installation can overwrite your profile. On macOS, quit NoteQu normally before replacing the app and keep your Application Support folder. See [Updating NoteQu](UPDATING.md) for profile and session precautions.

Files ending in `-update.zip`, the JSON inventories, and their `.sig` files are for the in-app updater. To build from the [matching 1.7.9 source archive](https://github.com/berkkivircik/NoteQu/releases/download/v1.7.9/NoteQu-1.7.9-source.zip), follow the [Windows build instructions](BUILD.md) or the [macOS guide](macOS/README.md#build). You can also browse [all releases](https://github.com/berkkivircik/NoteQu/releases) or get the [latest stable version](https://github.com/berkkivircik/NoteQu/releases/latest).

## Verify a download

Download [SHA256SUMS.txt](https://github.com/berkkivircik/NoteQu/releases/download/v1.7.9/SHA256SUMS.txt). In the folder containing your package, run the command for that file.

**Windows PowerShell**

```powershell
Get-FileHash -Algorithm SHA256 -LiteralPath .\NoteQu-1.7.9-portable-x64.zip
```

**macOS Terminal** (use the ZIP filename if you downloaded the ZIP)

```sh
shasum -a 256 NoteQu-1.7.9-macos-arm64.dmg
```

Compare all 64 hexadecimal characters with the line for the exact filename. Uppercase and lowercase letters are equivalent. If the values differ, discard that download and get a fresh copy from the release page.

## Open older documents in 1.7.9

Installing the app leaves your documents in their existing formats. **Make a backup before converting an important file.** If a note has a separate formatting file, back up the pair together.

| What you have | What to do |
| --- | --- |
| An older `.notequ` file | Open it normally. Compatible edits can still use the earlier format. If NoteQu asks to upgrade the file, approve only when you are ready to update it in place. To keep the original, decline and use **File > Save As** with a different `.notequ` name. |
| `Meeting.txt` and `Meeting.txt.notex` | Keep both names intact in one folder. Open `Meeting.txt`, check the formatting, then choose **File > Save As** and save `Meeting.notequ`. The original pair stays in place. |
| A plain-text or source file | You can keep working in its original format. To make a native note, use **File > Save As** and enter a new filename ending in `.notequ`. NoteQu suggests this when you save formatted text. |

Changing an extension in Explorer or Finder does not convert a file. Reopen the saved `.notequ` file and check its text, highlights, links, and list numbering before relying on it. Transfer only that verified file to the other computer. Use NoteQu 1.7.9 on both ends. An earlier release may be unable to open the updated format.

See [Migrate existing documents](UPDATING.md#migrate-existing-documents) for the upgrade prompt, missing formatting, encoding issues, and how to keep a copy for an older installation.

## Code signing policy

The Windows executables are unsigned and may trigger SmartScreen warnings. The macOS app is ad hoc signed and has no Apple notarization. The updater verifies signed inventories separately from the operating system's publisher checks. See the [code signing policy](CODE_SIGNING.md).

NoteQu is preparing an application to SignPath Foundation for free open-source Windows signing. The project has not been approved, and no current release is represented as signed by SignPath Foundation. Required provider attribution will be added only after approval and actual signing.

Read the [privacy policy](PRIVACY.md) before first launch. Automatic GitHub update checks are enabled by default. Use **Automatic Update Checks** to turn them off.

## Remove NoteQu

Save your work and close the app. On Windows, move personal files and back up your portable profile before removing the application folder. On macOS, removing `NoteQu.app` leaves the separate Application Support profile in place. See [removal and questions](PRIVACY.md#removal-and-questions) for details.
