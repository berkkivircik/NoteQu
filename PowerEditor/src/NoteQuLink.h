// Copyright (C) 2026 Berk Kivircik.
// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <windows.h>
#include <optional>
#include "NoteQuFormat.h"

class NativeLangSpeaker;
class ScintillaEditView;

namespace NoteQuLink {
std::optional<NoteQu::Link> at(const ScintillaEditView &view, intptr_t position);
std::optional<NoteQu::Link> selection(const ScintillaEditView &view);
void run(ScintillaEditView &view, const NativeLangSpeaker &language, int command, std::optional<NoteQu::Link> link);
void appendContextCommands(HMENU menu, HINSTANCE instance, const NativeLangSpeaker &language);
void open(const ScintillaEditView &view, const NoteQu::Link &link);
}
