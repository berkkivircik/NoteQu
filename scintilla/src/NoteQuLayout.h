// Copyright (C) 2026 Berk Kivircik.
// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace Scintilla::Internal {
class ViewStyle;
class Surface;
class Style;
class ColourRGBA;
class PRectangle;
bool richHighContrast() noexcept;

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
} // namespace Scintilla::Internal
