// Copyright (C) 2026 Berk Kivircik.
// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "localization.h"
#include "resource.h"

// An existing portable profile can still have an older nativeLang.xml.
// Use the installed locale's bundled resources for newly added dialogs.
inline const NativeLangSpeaker &noteQuDialogLanguage(const NativeLangSpeaker &language, HINSTANCE instance,
    const char *dialogName, NppXml::NewDocument &document, NativeLangSpeaker &bundled) {
    const auto dialog = NppXml::firstChildElement(language.getNativeLang(), "Dialog");
    if (dialog && NativeLangSpeaker::searchDlgNode(dialog, dialogName))
        return language;
    const char *file = language.getFileName();
    if (!file)
        return language;
    int resourceId;
    if (_stricmp(file, "turkish.xml") == 0)
        resourceId = IDR_NOTEQU_TOOLBAR_TURKISH;
    else if (_stricmp(file, "spanish.xml") == 0)
        resourceId = IDR_NOTEQU_TOOLBAR_SPANISH;
    else
        return language;
    const auto resource = FindResourceW(instance, MAKEINTRESOURCEW(resourceId), RT_RCDATA);
    const auto data = resource ? LockResource(LoadResource(instance, resource)) : nullptr;
    if (!data || !document.load_buffer(data, SizeofResource(instance, resource)))
        return language;
    bundled.init(&document);
    return bundled;
}
