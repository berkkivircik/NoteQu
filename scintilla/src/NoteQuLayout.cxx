// Copyright (C) 2026 Berk Kivircik.
// SPDX-License-Identifier: GPL-3.0-only
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>
#include "ScintillaTypes.h"
#include "Geometry.h"
#include "Platform.h"
#include "CharacterCategoryMap.h"
#include "CaseConvert.h"
#include "DBCS.h"
#include "UniConversion.h"
#include "Position.h"
#include "UniqueString.h"
#include "Indicator.h"
#include "XPM.h"
#include "LineMarker.h"
#include "Style.h"
#include "ViewStyle.h"
#include "NoteQuLayout.h"

namespace Scintilla::Internal {
namespace {
bool regional(int c) noexcept {
    return c >= 0x1f1e6 && c <= 0x1f1ff;
}

// Never apply tracking inside a multibyte character, combining sequence,
// flag, emoji modifier or joined emoji. Treat malformed bytes individually.
size_t clusterLength(std::string_view text, int codePage) noexcept {
    if (codePage != CpUtf8)
        return text.size() >= 2 && IsDBCSCodePage(codePage) && DBCSIsLeadByte(codePage, text[0]) &&
            DBCSIsTrailByte(codePage, text[1]) ? 2 : 1;
    size_t n = UTF8DrawBytes(text.data(), text.size());
    if (n >= text.size() || UTF8IsAscii(text[n])) return n;
    int previous = UnicodeFromUTF8(text.substr(0, n));
    bool flag = regional(previous);
    while (n < text.size()) {
        const int width = UTF8DrawBytes(text.data() + n, text.size() - n);
        const int ch = UnicodeFromUTF8(text.substr(n, width));
        const auto category = CategoriseCharacter(ch);
        if (!(category == ccMn || category == ccMc || category == ccMe ||
              (ch >= 0x1f3fb && ch <= 0x1f3ff) || (ch >= 0xe0020 && ch <= 0xe007f) ||
              ch == 0x200d || previous == 0x200d || (flag && regional(ch)))) break;
        flag = false;
        previous = ch;
        n += width;
    }
    return n;
}

// Keep expansions such as ß -> SS associated with a single source cluster.
// The conversion buffer never enters the line cache or document.
struct DisplayCluster {
    size_t length;
    const Style *style;
    std::string converted;
    std::string_view text;

    DisplayCluster(const RunInput &input, size_t start, bool words) :
        style(&input.view.RenderStyle(input.style)) {
        const auto source = input.text.substr(start);
        if (words) {
            // Only spaces receive extra justification. Preserve shaping within words.
            length = source.front() == ' ' ? 1 : std::min(source.size(), source.find(' '));
        } else {
            length = clusterLength(source, input.codePage);
        }
        text = source.substr(0, length);
        if (input.view.RunFormat(input.style).smallCaps && (input.codePage == CpUtf8 || UTF8IsAscii(text[0]))) {
            const size_t first = UTF8DrawBytes(text.data(), text.size());
            if (const char *upper = CaseConvert(UnicodeFromUTF8(text.substr(0, first)), CaseConversion::upper)) {
                converted = upper;
                converted += text.substr(first);
                text = converted;
                style = &input.view.CapStyle(input.style);
            }
        }
    }
};
} // namespace

GlyphMetrics measureRun(const RunInput &input, Surface &surface) {
    const Style &style = input.view.RenderStyle(input.style);
    const auto &format = input.view.RunFormat(input.style);
    const double shift = input.view.BaselineShift(input.style);
    GlyphMetrics result{style.ascent - shift, style.descent + shift, shift, {}};
    result.advances.resize(input.text.size());
    const double spacing = format.tracking * input.view.pointScale;
    double x = 0;
    for (size_t pos = 0; pos < input.text.size();) {
        const DisplayCluster glyph(input, pos, false);
        const auto width = surface.WidthText(glyph.style->font.get(), glyph.text);
        // A negative tracking request must not reverse caret order.
        if (width > 0) x += std::max(1.0, width + spacing);
        std::fill_n(result.advances.data() + pos, glyph.length, x);
        pos += glyph.length;
    }
    return result;
}

void drawRun(const RunInput &input, Surface &surface, PRectangle bounds, double baseline,
             const double *positions, ColourRGBA foreground, bool justify) {
    const auto &format = input.view.RunFormat(input.style);
    const bool words = justify && !format.smallCaps && !format.tracking;
    const double origin = bounds.left - positions[0];
    for (size_t pos = 0; pos < input.text.size();) {
        const DisplayCluster glyph(input, pos, words);
        bounds.left = origin + positions[pos];
        pos += glyph.length;
        bounds.right = origin + positions[pos];
        surface.DrawTextTransparent(bounds, glyph.style->font.get(), baseline, glyph.text, foreground);
    }
}

void drawDecoration(Surface &surface, PRectangle bounds, ColourRGBA colour, int pattern) {
    if (bounds.Empty()) return;
    const double thickness = bounds.Height();
    if (pattern < 2) {
        surface.FillRectangleAligned(bounds, colour);
        if (pattern == 1) {
            bounds.top += 2 * thickness;
            bounds.bottom += 2 * thickness;
            surface.FillRectangleAligned(bounds, colour);
        }
        return;
    }
    // Continue the phase across selection/indicator breaks and bound the work
    // to the visible segment (the caller intersects with the viewport).
    const double period = (pattern == 2 ? 2 : pattern == 3 ? 6 : 4) * thickness;
    const double span = (pattern == 3 ? 4 : 1) * thickness;
    for (double x = std::floor(bounds.left / period) * period; x < bounds.right; x += period) {
        const int steps = pattern == 4 ? 4 : 1;
        for (int i = 0; i < steps; ++i) {
            const double y = bounds.top + std::min(i, 4 - i) * thickness;
            const double left = x + i * thickness;
            const PRectangle mark(std::max(bounds.left, left), y, std::min(bounds.right, left + span), y + thickness);
            if (!mark.Empty()) surface.FillRectangleAligned(mark, colour);
        }
    }
}
} // namespace Scintilla::Internal
