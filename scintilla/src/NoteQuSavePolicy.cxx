// Copyright (C) 2026 Berk Kivircik. SPDX-License-Identifier: GPL-3.0-only
#include "NoteQuSavePolicy.h"

namespace NoteQu {
SaveDecision decideSave(const SaveRequest &request) noexcept {
    using enum PathKind;
    using enum SaveOperation;
    using enum SaveDecision;
    if (request.conflict) return Stop;
    if (request.operation == Recovery) return SaveV2;
    if (request.operation != Save) {
        if (request.nativeTarget) return NewNative;
        return request.formatted || request.source == NativeV1 || request.source == NativeV2
            ? ExportPlain : SavePlain;
    }
    switch (request.source) {
    case Untitled: return NewNative;
    case Plain: return request.formatted ? OfferNativeAs : SavePlain;
    case NativeV1:
        if (request.compatible) return KeepV1;
        return request.upgradeApproved ? SaveV2 : ConfirmUpgrade;
    case NativeV2: return SaveV2;
    }
    return Stop;
}
}
