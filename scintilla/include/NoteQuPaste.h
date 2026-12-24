// Copyright (C) 2026 Berk Kivircik. SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "NoteQuFormat.h"

namespace NoteQu {
enum class PasteMode { Source, Destination, Text, NoColors, Special };
struct Fields {
    unsigned characters = All, paragraphs = BlockFields;
    bool links = true;
    bool operator==(const Fields &) const = default;
};
struct PastePolicy {
    PasteMode mode = PasteMode::Source;
    bool operator==(const PastePolicy &) const = default;
    Fields customFields{};
};
struct PastePreferences {
    PasteMode defaultMode = PasteMode::Source;
    bool rememberCustom = false;
    Fields customFields{};
};
constexpr unsigned SetPastePolicy = 51011, GetLastPaste = 51012, DismissPaste = 51013;
constexpr unsigned InsertFragment = 51017;
constexpr unsigned ReapplyPaste = 51014, ResetPaste = 51015;
} // namespace NoteQu
