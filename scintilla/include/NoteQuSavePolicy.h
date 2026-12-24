// Copyright (C) 2026 Berk Kivircik. SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <array>
#include <cstdint>

namespace NoteQu {
enum class Version : std::uint8_t { V1 = 1, V2 = 2 };
using DocumentDigest = std::array<std::uint8_t, 32>;
struct DocumentOrigin {
    Version version = Version::V2;
    DocumentDigest digest{};
    bool operator==(const DocumentOrigin &) const = default;
};
enum class PathKind { Untitled, Plain, NativeV1, NativeV2 };
enum class SaveOperation { Save, SaveAs, Copy, Recovery };
enum class SaveDecision { NewNative, SavePlain, OfferNativeAs, KeepV1, ConfirmUpgrade, SaveV2, ExportPlain, Stop };
struct SaveRequest {
    PathKind source;
    SaveOperation operation;
    bool formatted = false;
    bool nativeTarget = true;
    bool compatible = true;
    bool upgradeApproved = false;
    bool conflict = false;
};
SaveDecision decideSave(const SaveRequest &request) noexcept;
}
