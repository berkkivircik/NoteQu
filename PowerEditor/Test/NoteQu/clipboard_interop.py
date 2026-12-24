# Copyright (C) 2026 Berk Kivircik. SPDX-License-Identifier: GPL-3.0-only
"""Bridge the synthetic Office or browser selection through a disposable Windows editor."""
import ctypes as c
from ctypes import wintypes as wt
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from embedded_links_smoke import fixture_editor, u, wait_until, wait_window
from windows_parity import bind

bind(u, "RegisterClipboardFormatW", wt.UINT, [wt.LPCWSTR])
bind(u, "IsClipboardFormatAvailable", wt.BOOL, [wt.UINT])


def main(executable):
    with tempfile.TemporaryDirectory(prefix="notequ-clipboard-") as temp:
        root = Path(temp)
        app = root / "NoteQu.exe"
        shutil.copy2(executable, app)
        (root / "doLocalConf.xml").touch()
        for name in ("langs.model.xml", "stylers.model.xml"):
            shutil.copy2(Path(__file__).resolve().parents[2] / "src" / name, root / name)
        note = root / "fixture.txt"
        note.write_bytes(b"\xef\xbb\xbfProject guide")
        proc = subprocess.Popen([str(app), "-multiInst", "-nosession", "-noPlugin", str(note)], cwd=root)
        try:
            pid, main_window = wait_window(app)
            assert proc.pid == pid
            editor = fixture_editor(main_window)
            flavors = {name: u.RegisterClipboardFormatW(name) for name in
                       ("HTML Format", "Rich Text Format", "NoteQu.RichText.v2")}
            incoming = [name for name, fmt in flavors.items() if u.IsClipboardFormatAvailable(fmt)]
            print("Source flavors", incoming, flush=True)
            assert incoming and "NoteQu.RichText.v2" not in incoming
            u.SendMessageW(editor, 2013, 0, 0)  # SCI_SELECTALL
            u.SendMessageW(editor, 2179, 0, 0)  # SCI_PASTE
            assert u.SendMessageW(editor, 51016, 0, 0), "source lost all formatting"
            assert u.SendMessageW(editor, 51012, 0, 0), "missing paste receipt"
            options = u.GetDlgItem(main_window, 49870)
            wait_until(lambda: options and u.IsWindowVisible(options), "paste options visible")
            u.SendMessageW(editor, 0x100, 27, 0)
            assert not u.SendMessageW(editor, 51012, 0, 0), "Escape did not dismiss"
            u.SendMessageW(editor, 2013, 0, 0)
            u.SendMessageW(editor, 2178, 0, 0)  # SCI_COPY
            assert all(u.IsClipboardFormatAvailable(fmt) for fmt in [13, *flavors.values()])
            print("PASS four clipboard formats, receipt and Escape", flush=True)
        finally:
            if proc.poll() is None:
                proc.terminate()
                proc.wait(10)


if __name__ == "__main__":
    main(sys.argv[1])
