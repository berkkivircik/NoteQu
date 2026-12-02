# Copyright (C) 2026 Berk Kivircik. SPDX-License-Identifier: GPL-3.0-only
"""Exercise link creation, editing, portable save and removal using isolated Windows profiles."""
import argparse
import ctypes as c
from ctypes import wintypes as wt
from pathlib import Path
import shutil
import subprocess
import tempfile

from windows_parity import Callback, bind, find_child, same_process, u, wait_until
from windows_driver import wait_window

LINK, REMOVE, SAVE = 49952, 49954, 41006
ADDRESS = 61132
TARGET = "https://example.org/guide"
UPDATED = "https://example.org/revised"
bind(u, "IsWindow", wt.BOOL, [wt.HWND])


def modal(process, control):
    found = []

    @Callback
    def visit(window, _):
        if same_process(window, process) and u.IsWindowVisible(window) and control(window):
            found.append(window)
        return True

    u.EnumWindows(visit, 0)
    return found[0] if found else None


def press(window, command):
    assert u.PostMessageW(window, 0x111, command, 0)


def field_text(window):
    data = c.create_unicode_buffer(32768)
    u.SendMessageW(window, 0xD, len(data), c.addressof(data))
    return data.value


def set_text(window, value):
    data = c.create_unicode_buffer(value)
    assert u.SendMessageW(window, 0xC, 0, c.addressof(data))


def fixture_editor(main):
    def ready(child):
        return u.IsWindowVisible(child) and u.SendMessageW(child, 2006, 0, 0) == len("Project guide")
    return wait_until(lambda: find_child(main, "Scintilla", ready), "fixture open in editor")


def exercise(executable, document, destination=None):
    process = subprocess.Popen([str(executable), "-multiInst", "-nosession", "-noPlugin",
                                str(document)], cwd=executable.parent)
    try:
        pid, main = wait_window(executable)
        assert pid == process.pid
        editor = fixture_editor(main)
        u.SendMessageW(editor, 2160, 0, 7)
        press(main, LINK)
        dialog = wait_until(lambda: modal(process, lambda w: u.GetDlgItem(w, ADDRESS)), "link dialog")
        field = u.GetDlgItem(dialog, ADDRESS)
        assert field_text(field) == ("" if destination else TARGET)
        set_text(field, TARGET if destination else UPDATED)
        press(dialog, 1)
        wait_until(lambda: not u.IsWindow(dialog), "link confirmation")
        if destination:
            press(main, SAVE)
            def filename_field(window):
                return find_child(window, "Edit", lambda field: field_text(field) in (destination.name, destination.stem))
            save = wait_until(lambda: destination.is_file() or modal(process, filename_field),
                              "Save As with a .notequ filename")
            if not destination.is_file():
                filename = filename_field(save)
                assert filename and field_text(filename) in (destination.name, destination.stem)
                set_text(filename, str(destination))
                press(save, 1)
                wait_until(lambda: destination.is_file() and not u.IsWindow(save), "native save")
            assert document.read_bytes() == b"Project guide"
        else:
            press(main, SAVE)
            wait_until(lambda: UPDATED.encode() in document.read_bytes(), "address-only save")
            u.SendMessageW(editor, 2160, 2, 4)
            press(main, REMOVE)
            press(main, SAVE)
            wait_until(lambda: UPDATED.encode() not in document.read_bytes(), "remove and save")
            assert u.SendMessageW(editor, 2006, 0, 0) == len("Project guide")
        u.PostMessageW(main, 0x10, 0, 0)
        assert process.wait(15) == 0
    finally:
        if process.poll() is None:
            process.terminate()
            process.wait(10)


def recovery(executable, document):
    app = executable.parent
    config = app / "config.xml"
    config.write_text('<NotepadPlus><GUIConfigs>'
                      '<GUIConfig name="RememberLastSession">yes</GUIConfig>'
                      '<GUIConfig name="Backup" action="0" isSnapshotMode="yes" snapshotBackupTiming="1000"/>'
                      '</GUIConfigs></NotepadPlus>', encoding="utf-8")
    for restore in (False, True):
        args = [str(executable), "-multiInst", "-noPlugin"]
        if not restore:
            args.append(str(document))
        process = subprocess.Popen(args, cwd=app)
        try:
            pid, main_window = wait_window(executable)
            assert pid == process.pid
            editor = fixture_editor(main_window)
            u.SendMessageW(editor, 2160, 0, 7)
            press(main_window, LINK)
            dialog = wait_until(lambda: modal(process, lambda w: u.GetDlgItem(w, ADDRESS)), "recovery link")
            field = u.GetDlgItem(dialog, ADDRESS)
            if restore:
                assert field_text(field) == TARGET
                press(dialog, 2)
                wait_until(lambda: not u.IsWindow(dialog), "cancel link edit")
                u.PostMessageW(main_window, 0x10, 0, 0)
                assert process.wait(15) == 0
            else:
                set_text(field, TARGET)
                press(dialog, 1)
                wait_until(lambda: any((app / "backup").glob("*.notequ")) and
                           ".notequ" in (app / "session.xml").read_text(encoding="utf-8-sig"),
                           "session snapshot referencing the linked document")
            assert document.read_bytes() == b"Project guide"
        finally:
            # In the first pass this simulates a crash after the snapshot reaches disk.
            if process.poll() is None:
                process.terminate()
                process.wait(10)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    args = parser.parse_args()
    repo = Path(__file__).resolve().parents[3]
    with tempfile.TemporaryDirectory(prefix="notequ-link-test-") as temp:
        root = Path(temp)
        original = root / "guide.txt"
        original.write_bytes(b"Project guide")
        for number in (1, 2, 3):
            app = root / f"profile-{number}"
            app.mkdir()
            executable = app / "NoteQu.exe"
            shutil.copy2(args.binary, executable)
            (app / "doLocalConf.xml").touch()
            for name in ("langs.model.xml", "stylers.model.xml"):
                shutil.copy2(repo / "PowerEditor/src" / name, app / name)
            if number == 1:
                saved = root / "guide.notequ"
                exercise(executable, original, saved)
            elif number == 3:
                recovery(executable, original)
            else:
                moved = app / "portable.notequ"
                shutil.copy2(saved, moved)
                exercise(executable, moved)
    print("PASS: add link, save as NoteQu, copy one file, edit target, remove, save and recover a linked session.")


if __name__ == "__main__":
    main()
