# Copyright (C) 2026 Berk Kivircik. SPDX-License-Identifier: GPL-3.0-only
"""Native rich editing, first incompatible save and isolated preference tests."""
import argparse
import ctypes as c
import hashlib
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile
from contextlib import contextmanager

from embedded_links_smoke import (SAVE, field_text, fixture_editor, modal, press, set_text,
                                  u, wait_until, wait_window)
from windows_parity import find_child
from windows_driver import menus

TEXT = b"Project guide"
HAS_FORMATTING, SELECT, UNDO = 51016, 2160, 2176
SETTINGS, MODE = 49871, 61142


def legacy():
    # The historical metadata token is part of the released binary format.
    metadata = b"NOTEX01\0" + struct.pack("<9Q", 1, 0, 0, 0, 1300, 0, 0, 0, 0)
    payload = b"NOTEQUD1" + struct.pack("<II", len(TEXT), len(metadata)) + TEXT + metadata
    return payload + hashlib.sha256(payload).digest()


def checked(path, version):
    data = path.read_bytes()
    assert data[:8] == version and data[16:16 + len(TEXT)] == TEXT
    assert data[-32:] == hashlib.sha256(data[:-32]).digest()
    return data


@contextmanager
def running(executable, path, *, interrupt=False):
    proc = subprocess.Popen([str(executable), "-multiInst", "-nosession", "-noPlugin", str(path)],
                            cwd=executable.parent)
    try:
        pid, main = wait_window(executable)
        assert pid == proc.pid
        editor = fixture_editor(main)
        yield proc, main, editor, menus(main)
        if interrupt:
            return
        u.PostMessageW(main, 0x10, 0, 0)
        assert proc.wait(12) == 0
    finally:
        if proc.poll() is None:
            proc.terminate()
            proc.wait(10)


def dialog(proc, control):
    return wait_until(lambda: modal(proc, lambda w: u.GetDlgItem(w, control)), f"dialog {control}")


def save_as(proc, main, target):
    press(main, SAVE)
    def edit(w):
        return find_child(w, "Edit", lambda f: field_text(f) in (target.stem, target.name))
    save = wait_until(lambda: modal(proc, edit), "suggest original stem in Save As")
    set_text(edit(save), str(target))
    press(save, 1)
    wait_until(lambda: target.exists() and not u.IsWindow(save), "save new native note")


def command_routes(proc, main, editor, items):
    reset_id = items["Background color"]
    assert 49800 < reset_id < 49870
    press(main, 48009)  # Shortcut Mapper
    mapper = dialog(proc, 2608)
    search = u.GetDlgItem(mapper, 2608)
    grid = u.GetDlgItem(mapper, 2601)
    for term in ("Reset Background color", "Superscript", "Paste Options"):
        set_text(search, term)
        rows = u.SendMessageW(grid, 0x400 + 7000 + 23, 0, 0)
        # Superscript also matches the independent baseline reset.
        assert rows == (2 if term == "Superscript" else 1), (term, rows)
    press(mapper, 2)
    wait_until(lambda: not u.IsWindow(mapper), "close shortcut mapper")

    def popup(w):
        cls = c.create_unicode_buffer(100)
        u.GetClassNameW(w, cls, len(cls))
        return cls.value == "#32768"

    def check_popup():
        menu_window = wait_until(lambda: modal(proc, popup), "open formatting popup")
        menu = u.SendMessageW(menu_window, 0x01E1, 0, 0)  # MN_GETHMENU
        assert menu and u.GetMenuState(menu, reset_id, 0) != 0xFFFFFFFF
        u.PostMessageW(main, 0x001F, 0, 0)  # WM_CANCELMODE
        wait_until(lambda: not u.IsWindowVisible(menu_window), "dismiss formatting popup")

    toolbar = find_child(main, "NoteQuFormattingToolbar")
    assert toolbar and u.GetDlgItem(toolbar, 17)
    u.PostMessageW(u.GetDlgItem(toolbar, 17), 0x00F5, 0, 0)
    check_popup()
    u.PostMessageW(main, 0x007B, editor, -1)
    check_popup()
    print("PASS same reset in main menu, formatting toolbar, editor context and Shortcut Mapper")


def edit_legacy(app, docs):
    note = docs / "old.notequ"
    original = legacy()
    note.write_bytes(original)
    with running(app, note) as (proc, main, editor, items):
        command_routes(proc, main, editor, items)
        assert items["Superscript"] == 49800 and items["Paste Options"] == 49870
        assert items["Custom reset…"] != items["Clear all formatting"]
        u.SendMessageW(editor, SELECT, 0, 7)
        u.SendMessageW(main, 0x111, items["Superscript"], 0)
        assert u.SendMessageW(editor, HAS_FORMATTING, 0, 0)
        u.SendMessageW(editor, UNDO, 0, 0)
        assert not u.SendMessageW(editor, HAS_FORMATTING, 0, 0)
        u.SendMessageW(main, 0x111, items["Center"], 0)
        assert u.SendMessageW(editor, HAS_FORMATTING, 0, 0)
        press(main, SAVE)
        ask = dialog(proc, 6)
        assert "Update NoteQu" in field_text(ask), field_text(ask)
        press(ask, 7)
        wait_until(lambda: not u.IsWindow(ask), "cancel upgrade")
        assert note.read_bytes() == original and u.SendMessageW(editor, HAS_FORMATTING, 0, 0)
        press(main, SAVE)
        ask = dialog(proc, 6)
        press(ask, 6)
        wait_until(lambda: note.read_bytes().startswith(b"NOTEQUD2"), "upgrade in place")
        first = checked(note, b"NOTEQUD2")
        press(main, items["Align right"])
        press(main, SAVE)
        wait_until(lambda: note.read_bytes() != first, "repeat save without warning")
        saved = checked(note, b"NOTEQUD2")
        assert set(docs.iterdir()) == {note}
        press(main, SETTINGS)
        settings = dialog(proc, MODE)
        assert u.SendMessageW(u.GetDlgItem(settings, MODE), 0x14E, 3, 0) == 3
        press(settings, 1)
        wait_until(lambda: not u.IsWindow(settings), "save paste preferences")
    with running(app, note) as (proc, main, editor, items):
        assert u.SendMessageW(editor, HAS_FORMATTING, 0, 0)
        press(main, SETTINGS)
        settings = dialog(proc, MODE)
        assert u.SendMessageW(u.GetDlgItem(settings, MODE), 0x147, 0, 0) == 3
        press(settings, 2)
        wait_until(lambda: not u.IsWindow(settings), "close paste preferences")
        press(main, items["Clear all formatting"])
        press(main, SAVE)
        wait_until(lambda: note.read_bytes() != saved, "no upgrade prompt after reopening")
        checked(note, b"NOTEQUD2")
        assert not u.SendMessageW(editor, HAS_FORMATTING, 0, 0)
    assert set(docs.iterdir()) == {note}
    print("PASS upgrade cancel, same-path approval, repeated save, reopen, settings and reset")


def save_conflict(app, docs):
    note = docs / "change.notequ"
    note.write_bytes(legacy())
    with running(app, note, interrupt=True) as (proc, main, editor, items):
        u.SendMessageW(main, 0x111, items["Center"], 0)
        press(main, 41007)  # Save All
        ask = dialog(proc, 6)
        assert "Update NoteQu" in field_text(ask)
        press(ask, 7)
        wait_until(lambda: not u.IsWindow(ask), "cancel Save All")
        assert note.read_bytes() == legacy() and u.SendMessageW(editor, 2159, 0, 0)
        press(main, SAVE)
        ask = dialog(proc, 6)
        external = legacy().replace(b"Project guide", b"Other project", 1)[:-32]
        external += hashlib.sha256(external).digest()
        note.write_bytes(external)
        press(ask, 6)
        failure = wait_until(lambda: modal(proc, lambda w: "Save Failed" in field_text(w)), "changed file rejected")
        # Verify the dirty, formatted tab while the warning is still open.
        # Simulate interruption here to avoid accepting a separate external reload.
        assert u.IsWindow(failure) and note.read_bytes() == external
        assert u.SendMessageW(editor, 2159, 0, 0) and u.SendMessageW(editor, HAS_FORMATTING, 0, 0)
    assert note.read_bytes() == external
    print("PASS cancel Save All and protect an externally modified upgrade target")


def protect_rename(app, docs):
    source = docs / "formatted.txt"
    source.write_bytes(b"\xef\xbb\xbf" + TEXT)
    companion = Path(str(source) + ".notex")
    # One ordinary style, one bold style and a single formatted text run.
    state = b"NOTEX01\0" + struct.pack("<19Q", 2, 1, 0, 0, 1300, 0, 0, 0, 0,
                                       1, 1, 1300, 0, 0, 0, 0, 0, len(TEXT), 1)
    companion.write_bytes(b"NOTEXSC1" + hashlib.sha256(TEXT).digest() + state)
    inventory = {item: item.read_bytes() for item in docs.iterdir()}
    with running(app, source) as (proc, main, editor, _):
        assert u.SendMessageW(editor, HAS_FORMATTING, 0, 0) and not u.SendMessageW(editor, 2159, 0, 0)
        press(main, 41017)  # Rename
        warning = wait_until(lambda: modal(proc, lambda w: "Cannot Rename File" in field_text(w)),
                             "refuse rename of clean formatted plain document")
        assert find_child(warning, "Static", lambda w: "Save As" in field_text(w))
        confirm = find_child(warning, "Button", lambda w: u.IsWindowVisible(w) and bool(field_text(w)))
        assert confirm
        u.PostMessageW(confirm, 0x00F5, 0, 0)
        wait_until(lambda: not u.IsWindowVisible(warning), "dismiss rename warning")
    assert {item: item.read_bytes() for item in docs.iterdir()} == inventory
    print("PASS rename preserves a clean formatted text file and its matched legacy companion")


def plain(app, docs):
    source = docs / "guide.txt"
    source.write_bytes(b"\xef\xbb\xbf" + TEXT)
    target = source.with_suffix(".notequ")
    companion = Path(str(source) + ".notex")
    companion.write_bytes(b"unrelated legacy data")
    inventory = {item: item.read_bytes() for item in docs.iterdir()}
    with running(app, source) as (proc, main, editor, items):
        press(main, items["Center"])
        wait_until(lambda: u.SendMessageW(editor, HAS_FORMATTING, 0, 0), "paragraph-only edit")
        save_as(proc, main, target)
        checked(target, b"NOTEQUD2")
    assert {item: item.read_bytes() for item in docs.iterdir() if item != target} == inventory
    print("PASS paragraph-only native suggestion, original and unrelated companion unchanged")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="notequ-rich-test-") as temp:
        root = Path(temp)
        docs = root / "notes"
        docs.mkdir()
        app = root / "NoteQu.exe"
        shutil.copy2(args.binary, app)
        (root / "doLocalConf.xml").touch()
        for name in ("langs.model.xml", "stylers.model.xml"):
            shutil.copy2(Path(__file__).resolve().parents[2] / "src" / name, root / name)
        edit_legacy(app, docs)
        save_conflict(app, docs)
        protect_rename(app, docs)
        plain(app, docs)


if __name__ == "__main__":
    main()
