# Updating NoteQu

**Updating the app and converting a document are separate steps.** Installing [NoteQu 1.7.9](https://github.com/berkkivircik/NoteQu/releases/tag/v1.7.9) leaves existing documents in their current formats. You decide when to save a native copy or upgrade an older note.

## Update the app

1. Save important work. Back up your documents, including any matching formatting companions. If you are updating manually, quit normally and back up your profile before replacing application files.
2. For an existing 1.7.8 installation, choose **Help > Check for NoteQu Updates** on Windows or **NoteQu > Check for Updates** on macOS. Approve the verified update and close all instances using that installation normally. For versions before 1.7.0, follow the [manual upgrade steps](#from-notex-to-notequ).
3. After NoteQu restarts, check the version, tabs, unsaved text, and settings. Keep your backup until you have also reopened the documents you converted. For a fresh installation, see [Downloads](DOWNLOADS.md#choose-a-179-download).

The in-app upgrade from 1.7.8 to 1.7.9 passed on Windows, macOS 15, and macOS 26 using the published packages. The tests restored unsaved sessions and preserved custom settings.

## Migrate existing documents

New notes default to a single `.notequ` file on both platforms. Use **File > Open** to open an existing document. **File > Save As** with a new `.notequ` filename creates a native document in the current format. Renaming a file in Explorer or Finder only changes its name.

| Starting point | Recommended action | What happens to the original |
| --- | --- | --- |
| [Older `.notequ` note](#upgrade-an-older-notequ-file) | Save normally, or use **Save As** with another name to preserve a copy for an older release. | Approving an upgrade replaces the contents at the same path. A new filename keeps the original intact. |
| [Text file and formatting companion](#convert-a-file-with-a-formatting-companion) | Keep the pair together, open the text file, verify the styles, and save a native copy. | Both original files remain in place. |
| [Plain text or source code](#convert-plain-text-or-source-code) | Use **Save As** to create a native note, or keep saving unformatted text in the original format. | The suggested `.notequ` copy leaves the source file unchanged. |

### Upgrade an older .notequ file

Both versions of the native format use the same `.notequ` extension. Opening an older note does not upgrade it. An ordinary save keeps the earlier format while it can represent your changes. For example, correcting a spelling mistake can stay compatible. Centering a paragraph, adding a nested list, or applying superscript requires the newer format.

On the first save that needs the newer format, NoteQu warns that earlier releases may no longer open the file.

- **Update this file.** Choose **Yes** on Windows or **Update and Save** on macOS. NoteQu writes the new format under the same name and at the same location. After a successful upgrade, later saves to that file use the new format without repeating the warning. No separate formatting file is created.
- **Keep the old file.** Choose **No** on Windows or **Cancel** on macOS. The saved file stays unchanged and your edits stay open. Choose **File > Save As** and use a different name such as `Plan-revised.notequ`. Keep `Plan.notequ` for the older installation. You can also take this route before the warning appears.

Declining the prompt leaves the edits unsaved. If you use **Save All**, check which tabs still have unsaved changes before closing the app.

### Convert a file with a formatting companion

Earlier releases could store the text and formatting separately. For example, `Meeting.txt` contains the text and `Meeting.txt.notex` contains formatting for that exact text.

1. Back up both files together. Keep the full filenames, including the original extension before `.notex`. Avoid changing the text, encoding, or line endings before opening the pair.
2. Open **`Meeting.txt`** in NoteQu. Leave the companion beside it. NoteQu checks that the companion matches the text before applying its formatting.
3. Inspect a passage with known styles or links. If anything is missing, stop and [check the original pair](#if-something-looks-wrong) before saving a replacement.
4. Choose **File > Save As** and enter `Meeting.notequ`. On Windows, select **NoteQu document**. If that name is already in use, choose an unused name. When NoteQu has loaded formatting, **Save** also offers the native filename.
5. Close the saved note and reopen `Meeting.notequ` from disk. Check the result before archiving the old pair. The new note contains its own formatting. NoteQu leaves the old companion untouched.

### Convert plain text or source code

An existing, unformatted `.txt` or code file continues to save normally. To convert it even without formatting, choose **File > Save As** and enter a new filename ending in `.notequ`.

If you add formatting, even just a paragraph setting or an embedded link, **Save** suggests the same base name with the native extension. For example, accepting `example.notequ` leaves `example.py` on disk. Later edits to the note do not update the source file. Keep the original source file for tools that expect plain text.

On Windows, converting an ANSI file can clear its undo history. If NoteQu displays that warning, finish any undo operations you need or cancel and keep a backup before proceeding.

### Check the result on Windows and macOS

1. Check the full filename. It should end in `.notequ`. A name such as `Meeting.notequ.txt` indicates a text file.
2. Transfer only the saved `.notequ` file and open it in NoteQu 1.7.9 on the other computer. Check accented characters and emoji, text colors, highlights, link labels and destinations, paragraph spacing, and nested list numbering.
3. To check the return trip, edit a copy on the second computer, save it, and reopen it on the first. Keep the original backup until you have checked the returned file.

A missing font can change line wrapping. The document does not transfer your open tabs, themes, or keyboard shortcuts.

Release tests covered Windows ↔ macOS 15 and Windows ↔ macOS 26. Each platform edited a nested list, undid and redid the change, and saved the note. The original platform reopened the returned file and verified the text, formatting, numbering, links, and file bytes.

### If something looks wrong

- **Formatting is missing.** Check the original filename and folder. If the text has changed since the companion was written, restore both files from the same backup into a separate folder. Reopen the text file there. A companion alone cannot restore the original text.
- **Characters look wrong.** Reopen the original with the correct encoding before converting. On macOS, use **Encoding > Open with Legacy Encoding** for older text files. Check the characters again before saving.
- **A file changed outside NoteQu.** Keep the tab open and use **Save As** with an unused name. Compare both copies before replacing anything. Let any file synchronization finish before editing on the other computer.
- **A native file will not open or save.** Verify the app version and use a known-good copy. Keep the original and any open edits. NoteQu checks document integrity and limits native text to 256 MiB of UTF-8 data and formatting metadata to 64 MiB. A session snapshot is a recovery record. Restore the session in NoteQu and save the recovered tab as a document.
- **An older release still needs the file.** Use the pre-upgrade backup for that release. Reinstalling an older app does not downgrade documents. For a readable copy of the latest text, use **File > Save As**, choose a different `.txt` filename, and confirm **Export Plain Text**. The native note stays open. The export keeps visible bullets, numbers, and indentation but drops rich formatting and link destinations. Save the native note separately to keep those edits.

## How update checks work

NoteQu checks only public releases in `berkkivircik/NoteQu`. Checks run outside the editor process, at most once every 24 hours per profile. Use **Check for NoteQu Updates** (Windows Help menu) or **Check for Updates** (macOS NoteQu menu) to check immediately. **Automatic Update Checks** enables or disables background checks. Existing upstream Notepad++ update settings do not control this updater.

The updater selects the newest stable release with a signed manifest for its own operating system and processor architecture. Drafts, prereleases, equal versions, older versions, and other platforms are excluded. A newer macOS-only release does not hide an available Windows release. Network failures leave the editor usable. Public downloads do not require a GitHub account or token. If the release listing returns HTTP 403 or 429, NoteQu checks the public latest-release download for its platform. The fallback uses the same signed manifest and requires a compatible update in that release.

Only standard HTTPS requests for public release metadata and assets are sent. They contain a fixed updater user agent, not document contents, selected text, file paths, session data, or preferences. GitHub and its download infrastructure necessarily receive connection information such as the client's IP address. General Run commands, plugin tools, and links that the user explicitly invokes remain separate network-capable features.

## Authentication and installation

An Ed25519 public verification key is compiled into the updater. Each platform manifest is signed by the offline release key and binds the repository, numeric version, source revision, platform, architecture, package URL, and the hash and size of every application-owned file. ZIP contents are verified against that authenticated inventory. SHA-256 checksum files are also published for manual checks, but are not the updater's trust anchor.

After download and verification, approve installation and close NoteQu normally. The helper waits for the process to exit; it does not terminate the editor. If another instance still uses the installation, the staged update is retained. Reopen NoteQu and check again after closing the other instance. Installation requires write access to the application directory. The updater never silently elevates privileges.

Windows updates replace only the application executable, updater executable, and the explicitly inventoried distribution documents and licenses. They never overlay configuration files, themes, language customizations, recovery snapshots, documents, or plugin directories. New default files are available in the separate clean portable package. Keeping plugin files does not prove compatibility with every new editor version; plugin API compatibility must be tested separately.

macOS updates operate on the inventoried files inside NoteQu.app. Profiles are outside the bundle. NoteQu uses `~/Library/Application Support/NoteQu` for new profiles and opens the existing `~/Library/Application Support/NoteX` profile if a NoteQu profile does not already exist. Update receipts and recovery state are stored beside the bundle, outside its code signature. Signed update manifests do not replace Apple Developer ID signing or notarization.

## Recovery

Before modifying application files, the helper writes durable backups and a transaction journal. It removes an obsolete owned file only when its contents still match the previous authenticated inventory. Unknown files and modified obsolete files are retained. Recovery restores application files only; it never restores an old copy of user documents or settings.

The new application must start and confirm its version before the transaction is committed. If startup fails and the process has exited, the helper attempts to roll back the application. A running application is never killed to force a rollback. Interrupted updates retain their recovery helper and journal in `.notequ-update` on Windows or `.NoteQu.app-update` beside the macOS bundle. On the next launch, the updater offers recovery before checking for another update. If the executable itself cannot start, run the retained helper in recovery mode with the installation path, profile path, current version, and the PID of an existing process that you will close normally. Keep recovery records until the updated application has been verified.

<a name="from-notex-to-notequ"></a>

## Manual upgrade from versions before 1.7.0

These releases require a manual transition. Earlier updaters check a different repository identity and executable names, so their update checks may fail. Download the [1.7.9 package for your system](DOWNLOADS.md#choose-a-179-download), verify it, and close the editor normally.

- **Windows.** Back up the entire portable folder and any separate profile directory. Extract the clean ZIP elsewhere. Put `NoteQu.exe` and `NoteQuUpdater.exe` in the existing installation directory and point your shortcuts to `NoteQu.exe`. Preserve `config.xml`, `session.xml`, `backup/`, custom menus, themes, shortcuts, plugins, and formatting companions. Use the same `-settingsDir` option if you already use one. Verify your session before retiring the old executables.
- **macOS.** Back up your Application Support profile and install `NoteQu.app`. If no current profile exists, NoteQu can open the earlier profile in place. If both profiles exist, back up both before moving or merging anything.
- **Both platforms.** Retain any old updater recovery files with your backup. NoteQu uses its own update receipts. Follow the [document migration steps](#migrate-existing-documents) after you have checked your session.

<a name="earlier-notex-releases"></a>

### Versions before 1.6.0

These builds have no in-app updater. Install the first updater-enabled release manually as described above. Its first check authenticates the installed version against the signed inventory from that exact GitHub release before applying a later release.

## Release signing

Build and test the exact committed source. Apply platform code signatures before creating file inventories. On Windows, `PowerEditor/Packaging/NoteQu/sign-windows.ps1` supports a trusted code signing identity in the current user's certificate store. It requires successful trust, publisher, and timestamp verification. Do not pass certificate passwords or private keys in command-line arguments.

The independent update signing tool is `updater/sign_release.py` (Python with `cryptography`). Initialize the key once with `--init-key`. The private Ed25519 key is stored outside the repository under the current Windows account's local application data, encrypted with DPAPI and restricted to that account. Back up the account's protected key material through an approved secure backup process. Losing the key requires a separately installed trust-anchor transition; never silently generate a replacement for an existing embedded key. CI does not receive this key. After reviewing CI artifacts, sign each platform's update inventory offline using `--root`, `--output`, `--platform`, `--architecture`, `--version`, and `--source`.

Publish application packages, update ZIPs, the matching JSON manifests and detached `.sig` files, checksums, licenses, and the exact source archive together. Do not replace historical release assets with a different build. Download the public assets again and verify their signatures, inventories, and checksums.

## Integration tests

Updater unit tests run with `cd updater && go test ./...` on Windows and macOS. Real-release integration tests start the actual native application in a synthetic temporary profile. Supply two published NoteQu versions, with the target set to the latest compatible release. Test consent automation requires an explicitly named `test-update-*` profile under the operating system's temporary directory, an `allow-update-test` marker, and an exact `NOTEX_TEST_UPDATE_PROFILE` match. It answers consent dialogs only. It does not alter the release source, version comparison, signature verification, platform validation, shutdown wait, or installation checks. The macOS test can run a candidate updater with `--candidate-updater`, leaving the starting bundle intact and downloading the same public signed release assets.

## Platform signing status

The manifest signature authenticates NoteQu updates to an already trusted NoteQu installation. It is not a Windows Authenticode certificate and does not establish SmartScreen publisher reputation. Windows releases remain unsigned until a public-trust signing provider is approved and configured. Newly signed binaries can still trigger reputation warnings. macOS ad-hoc signatures verify bundle consistency but do not provide Apple notarization. Neither protection should be disabled to install an update.
