// Copyright (C) 2026 Berk Kivircik.
// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <string>
#include <string_view>
#include <vector>
#include "NoteQuFormat.h"

namespace Scintilla::Internal {
class ViewStyle;
class Surface;
class Style;
class ColourRGBA;
class PRectangle;
bool richHighContrast() noexcept;
size_t clusterLength(std::string_view text, int codePage) noexcept;

// Styles are realized for a specific view's zoom and device before layout.
struct RunInput {
    std::string_view text;
    const ViewStyle &view;
    unsigned style;
    int codePage;
};
struct GlyphMetrics {
    double ascent, descent, shift;
    std::vector<double> advances; // One trailing edge per source byte.
};
GlyphMetrics measureRun(const RunInput &input, Surface &surface);
void drawRun(const RunInput &input, Surface &surface, PRectangle bounds, double baseline,
             const double *positions, ColourRGBA foreground, bool justify);
void drawDecoration(Surface &surface, PRectangle bounds, ColourRGBA colour, int pattern);

class LineLayout;
class Document;
struct ParagraphInput {
    LineLayout &line;
    const Document &document;
    const ViewStyle &view;
    const NoteQu::ParagraphStyle &style;
    std::string_view label;
    int width;
    double ascent;
    int height, before, after;
    bool wrap;
};
struct ParagraphRow {
    int start, end, origin, height;
    double baseline;
    bool justified;
};
struct ParagraphLayout {
    NoteQu::ParagraphStyle style;
    std::string label;
    int width;
    double labelStart = 0, labelWidth = 0;
    std::vector<ParagraphRow> rows;
};
// Use the line's existing byte advances for drawing, hit testing and wrapping.
// Justification is applied in place, after determining every wrap boundary.
ParagraphLayout layoutParagraph(const ParagraphInput &input, Surface &surface);
} // namespace Scintilla::Internal
