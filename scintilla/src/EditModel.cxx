// NoteQu modifications: Copyright (C) 2026 Berk Kivircik.
// Modified for NoteQu; latest publication changes: 2026-10-28.
// See MODIFICATIONS.md. Original copyright and license notices are preserved.

// Scintilla source code edit control
/** @file EditModel.cxx
 ** Defines the editor state that must be visible to EditorView.
 **/
// Copyright 1998-2014 by Neil Hodgson <neilh@scintilla.org>
// The License.txt file describes the conditions under which this software may be distributed.

#include <cstddef>
#include <cstdlib>
#include <cstdint>
#include <cassert>
#include <cstring>
#include <cmath>

#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>
#include <map>
#include <set>
#include <optional>
#include <algorithm>
#include <memory>

#include "ScintillaTypes.h"
#include "ILoader.h"
#include "ILexer.h"

#include "Debugging.h"
#include "Geometry.h"
#include "Platform.h"

#include "CharacterCategoryMap.h"

#include "Position.h"
#include "UniqueString.h"
#include "SplitVector.h"
#include "Partitioning.h"
#include "RunStyles.h"
#include "ContractionState.h"
#include "CellBuffer.h"
#include "Indicator.h"
#include "LineMarker.h"
#include "Style.h"
#include "ViewStyle.h"
#include "CharClassify.h"
#include "Decoration.h"
#include "CaseFolder.h"
#include "Document.h"
#include "UniConversion.h"
#include "Selection.h"
#include "PositionCache.h"
#include "EditModel.h"
#include "NoteQuBlocks.h"

using namespace Scintilla;
using namespace Scintilla::Internal;

void ModelState::RememberSelectionForUndo(int index, const Selection &sel) {
	historyForUndo.indexCurrent = index;
	historyForUndo.ssCurrent = sel.ToString();
}

void ModelState::ForgetSelectionForUndo() noexcept {
	historyForUndo.indexCurrent = -1;
}

void ModelState::RememberSelectionOntoStack(int index, Sci::Line topLine) {
	if ((historyForUndo.indexCurrent >= 0) && (index == historyForUndo.indexCurrent + 1)) {
		// Don't overwrite initial selection save if most recent action was coalesced
		historyForUndo.stack[index] = { historyForUndo.ssCurrent, topLine };
	}
}

void ModelState::RememberSelectionForRedoOntoStack(int index, const Selection &sel, Sci::Line topLine) {
	historyForRedo.stack[index] = { sel.ToString(), topLine };
}

SelectionWithScroll ModelState::SelectionFromStack(int index, UndoRedo history) const {
	const SelectionHistory &sh = history == UndoRedo::undo ? historyForUndo : historyForRedo;
	const SelectionStack::const_iterator it = sh.stack.find(index);
	if (it != sh.stack.end()) {
		return it->second;
	}
	return {};
}

void ModelState::TruncateUndo(int index) {
	const SelectionStack::const_iterator itUndo = historyForUndo.stack.find(index);
	historyForUndo.stack.erase(itUndo, historyForUndo.stack.end());
	const SelectionStack::const_iterator itRedo = historyForRedo.stack.find(index);
	historyForRedo.stack.erase(itRedo, historyForRedo.stack.end());
}

EditModel::EditModel() : braces{} {
	inOverstrike = false;
	xOffset = 0;
	trackLineWidth = false;
	posDrag = SelectionPosition(Sci::invalidPosition);
	braces[0] = Sci::invalidPosition;
	braces[1] = Sci::invalidPosition;
	bracesMatchStyle = StyleBraceBad;
	highlightGuideColumn = 0;
	hasFocus = false;
	primarySelection = true;
	imeInteraction = IMEInteraction::Windowed;
	bidirectional = Bidirectional::Disabled;
	foldFlags = FoldFlag::None;
	foldDisplayTextStyle = FoldDisplayTextStyle::Hidden;
	hotspot = Range(Sci::invalidPosition);
	hotspotSingleLine = true;
	hoverIndicatorPos = Sci::invalidPosition;
	wrapWidth = LineLayout::wrapWidthInfinite;
	reprs = std::make_unique<SpecialRepresentations>();
	pdoc = new Document(DocumentOption::Default);
	pdoc->AddRef();
	pcs = ContractionStateCreate(pdoc->IsLarge());
}

EditModel::~EditModel() {
	try {
		// Erasing the view state won't throw even though SetViewState
		// and the resulting map::erase aren't marked noexcept.
		pdoc->SetViewState(this, {});
		// This never throws but isn't marked noexcept for compatibility
		pdoc->Release();
	} catch (...) {
		// Ignore any exception
	}
	pdoc = nullptr;
}

bool EditModel::BidirectionalEnabled() const noexcept {
	return (bidirectional != Bidirectional::Disabled) &&
		(CpUtf8 == pdoc->dbcsCodePage);
}

bool EditModel::BidirectionalR2L() const noexcept {
	return bidirectional == Bidirectional::R2L;
}

SurfaceMode EditModel::CurrentSurfaceMode() const noexcept {
	return SurfaceMode(pdoc->dbcsCodePage, BidirectionalR2L());
}

void EditModel::SetDefaultFoldDisplayText(const char *text) {
	defaultFoldDisplayText = IsNullOrEmpty(text) ? UniqueString() : UniqueStringCopy(text);
}

const char *EditModel::GetDefaultFoldDisplayText() const noexcept {
	return defaultFoldDisplayText.get();
}

const char *EditModel::GetFoldDisplayText(Sci::Line lineDoc) const noexcept {
	if (foldDisplayTextStyle == FoldDisplayTextStyle::Hidden || pcs->GetExpanded(lineDoc)) {
		return nullptr;
	}

	const char *text = pcs->GetFoldDisplayText(lineDoc);
	return text ? text : defaultFoldDisplayText.get();
}

InSelection EditModel::LineEndInSelection(Sci::Line lineDoc) const {
	const Sci::Position posAfterLineEnd = pdoc->LineStart(lineDoc + 1);
	return sel.InSelectionForEOL(posAfterLineEnd);
}

Sci::Position EditModel::VirtualSpaceForLine(Sci::Line lineDoc) const {
	return sel.VirtualSpaceFor(pdoc->LineEnd(lineDoc));
}

int EditModel::GetMark(Sci::Line line) const {
	return pdoc->GetMark(line, FlagSet(changeHistoryOption, ChangeHistoryOption::Markers));
}

void EditModel::EnsureModelState() {
	if (!modelState && (undoSelectionHistoryOption != UndoSelectionHistoryOption::Disabled)) {
		if (ViewStateShared vss = pdoc->GetViewState(this)) {
			modelState = std::dynamic_pointer_cast<ModelState>(vss);
		} else {
			modelState = std::make_shared<ModelState>();
			pdoc->SetViewState(this, std::static_pointer_cast<ViewState>(modelState));
		}
	}
}

void EditModel::ChangeUndoSelectionHistory(Scintilla::UndoSelectionHistoryOption undoSelectionHistoryOptionNew) {
	undoSelectionHistoryOption = undoSelectionHistoryOptionNew;
	if (undoSelectionHistoryOption == UndoSelectionHistoryOption::Disabled) {
		modelState.reset();
		pdoc->SetViewState(this, {});
	}
}

// One coordinate model is shared by text, margins, hit testing and caret navigation.
void EditModel::UpdateRichMetrics(const ViewStyle &vs) {
    baseLineMetrics = {vs.maxAscent, vs.maxDescent, vs.lineHeight};
    const bool annotations=vs.annotationVisible != AnnotationVisible::Hidden;
    if(metricsAnnotations != annotations) measuredContractionRevision=size_t(-1);
    metricsAnnotations=annotations;
    if (measuredDocument == pdoc && measuredRichRevision == pdoc->rich.revision && editedLine < 0)
        return;
    const auto count = pdoc->LinesTotal();
    const bool local = editedLine >= 0 && editedLine < count && measuredDocument == pdoc &&
        static_cast<size_t>(count) == richLineMetrics.size();
    measuredDocument = pdoc;
    measuredRichRevision = pdoc->rich.revision;
    const auto &state = pdoc->rich.state;
    const auto measure = [&](Sci::Line line) {
        const auto start = pdoc->LineStart(line), end = pdoc->LineEnd(line);
        auto run = std::upper_bound(state.runs.begin(), state.runs.end(), start,
            [](NoteQu::Position pos, const NoteQu::Run &item) { return pos < item.end; });
        if (run == state.runs.end() || run->start >= end) return baseLineMetrics;
        XYPOSITION ascent = 1, descent = 0;
        unsigned previous = ~0u;
        for (auto p = start; p < end; ++p) {
            if (run != state.runs.end() && p >= run->end) ++run;
            const auto rich = run != state.runs.end() && p >= run->start ? run->style : 0;
            const auto index = vs.RenderIndex(pdoc->StyleIndexAt(p), rich);
            if (index == previous) continue;
            previous = index;
            const auto &style = vs.RenderStyle(index);
            const auto shift = vs.BaselineShift(index);
            const auto &format = vs.RunFormat(index);
            ascent = std::max(ascent, style.ascent - shift);
            descent = std::max(descent, style.descent + shift);
            if (style.underline && format.underlineStyle)
                descent = std::max(descent, shift + 1 + 3 * vs.DecorationThickness(index));
        }
        ascent = std::max(1.0, ascent + vs.extraAscent);
        descent = std::max(0.0, descent + vs.extraDescent);
        return LineMetrics{ascent, descent, std::max(1, static_cast<int>(std::ceil(ascent + descent)))};
    };
    const auto pixels = [&vs](int n) { return static_cast<int>(std::lround(n * vs.pointScale)); };
    const auto applyParagraph = [&](LineMetrics &metrics, const NoteQu::ParagraphStyle &style) {
        if (style.kind) {
            metrics.ascent = std::max(metrics.ascent, baseLineMetrics.ascent);
            metrics.descent = std::max(metrics.descent, baseLineMetrics.descent);
            metrics.height = static_cast<int>(std::ceil(metrics.ascent + metrics.descent));
        }
        const int height = std::max(1, static_cast<int>(std::round(metrics.height * style.lineSpacing / 100.0)));
        const int top = (height - metrics.height) / 2;
        metrics.ascent += top;
        metrics.descent += height - metrics.height - top;
        metrics.height = height;
        metrics.before = pixels(style.before);
        metrics.after = pixels(style.after);
    };
    if (local && (!state.runs.empty() || !state.blocks.empty())) {
        // Edits within a single hard line can shift byte offsets but do not
        // renumber lists. Keep other lines and the prefix sums when possible.
        auto metrics = measure(editedLine);
        const auto block = state.blocks.find(pdoc->LineStart(editedLine));
        if (block != state.blocks.end()) applyParagraph(metrics, block->second);
        const auto &old = richLineMetrics[editedLine];
        if (metrics.height != old.height || metrics.before != old.before || metrics.after != old.after)
            measuredContractionRevision = size_t(-1);
        richLineMetrics[editedLine] = metrics;
        editedLine = -1;
        return;
    }
    editedLine = -1;
    measuredContractionRevision = size_t(-1);
    richLineY.clear();
    richLineMetrics.clear();
    listLabels.clear();
    if (state.runs.empty() && state.blocks.empty()) return;
    richLineMetrics.assign(static_cast<size_t>(count), baseLineMetrics);
    Sci::Line measured = -1;
    for (const auto &run : state.runs) {
        const auto first = std::max(measured + 1, pdoc->SciLineFromPosition(run.start));
        const auto last = pdoc->SciLineFromPosition(run.end - 1);
        for (auto line = first; line <= last; ++line) richLineMetrics[line] = measure(line);
        measured = last;
    }
    // Number all lists in document order, independent of folds or soft wraps.
    std::map<int, NoteQu::ListSequence> sequences;
    for (const auto &[pos, style] : state.blocks) {
        const auto line = pdoc->SciLineFromPosition(pos);
        if (style.kind)
            listLabels.emplace_hint(listLabels.end(), line, sequences[style.listId].next(style));
        applyParagraph(richLineMetrics[line], style);
    }
}
std::string_view EditModel::LabelForLine(Sci::Line line) const noexcept {
    const auto found = listLabels.find(line);
    return found == listLabels.end() ? std::string_view{} : std::string_view(found->second);
}
EditModel::LineMetrics EditModel::MetricsForLine(Sci::Line line) const noexcept {
    return line >= 0 && static_cast<size_t>(line) < richLineMetrics.size() ? richLineMetrics[line] : baseLineMetrics;
}
void EditModel::EnsureRichLineY() const {
    if (richLineMetrics.empty()) return;
    if (measuredContraction == pcs.get() && measuredContractionRevision == pcs->revision && !richLineY.empty()) return;
    measuredContraction = pcs.get();
    measuredContractionRevision = pcs->revision;
    richLineY.assign(richLineMetrics.size() + 1, 0);
    for (size_t line = 0; line < richLineMetrics.size(); ++line) {
        const int rows = pcs->GetVisible(line) ? pcs->GetHeight(line) : 0;
        const int annotations = rows && metricsAnnotations ? std::min(rows, pdoc->AnnotationLines(line)) : 0;
        const auto &metrics = richLineMetrics[line];
        richLineY[line + 1] = richLineY[line] + static_cast<double>(rows - annotations) * metrics.height +
            (rows > annotations ? metrics.before + metrics.after : 0) + static_cast<double>(annotations) * baseLineMetrics.height;
    }
}
double EditModel::DisplayY(Sci::Line displayLine) const {
    const int base = std::max(1, baseLineMetrics.height);
    if (richLineMetrics.empty() || displayLine < 0) return static_cast<double>(displayLine) * base;
    EnsureRichLineY();
    if (displayLine >= pcs->LinesDisplayed()) return richLineY.back() + (displayLine - pcs->LinesDisplayed()) * base;
    const auto doc = pcs->DocFromDisplay(displayLine);
    const auto sub = displayLine - pcs->DisplayFromDoc(doc);
    const auto rows = pcs->GetHeight(doc) - (metricsAnnotations ? pdoc->AnnotationLines(doc) : 0);
    const auto metrics = MetricsForLine(doc);
    return richLineY[doc] + static_cast<double>(std::min(sub, static_cast<Sci::Line>(rows))) * metrics.height +
        (sub > 0 ? metrics.before : 0) + (sub >= rows && rows > 0 ? metrics.after : 0) +
        static_cast<double>(std::max<Sci::Line>(0, sub - rows)) * base;
}
Sci::Line EditModel::DisplayLineFromY(double y) const {
    const int base = std::max(1, baseLineMetrics.height);
    if (richLineMetrics.empty() || y < 0) return static_cast<Sci::Line>(std::floor(y / base));
    EnsureRichLineY();
    if (y >= richLineY.back()) return pcs->LinesDisplayed() + static_cast<Sci::Line>((y - richLineY.back()) / base);
    const auto doc = static_cast<Sci::Line>(std::upper_bound(richLineY.begin(), richLineY.end(), y) - richLineY.begin() - 1);
    const auto metrics = MetricsForLine(doc);
    const int rows = pcs->GetHeight(doc) - (metricsAnnotations ? pdoc->AnnotationLines(doc) : 0);
    const double offset = y - richLineY[doc] - metrics.before;
    const double textEnd = static_cast<double>(rows) * metrics.height + metrics.after;
    const auto sub = offset < textEnd ? std::clamp<Sci::Line>(static_cast<Sci::Line>(offset / metrics.height), 0, std::max(0, rows - 1))
        : rows + static_cast<Sci::Line>((offset - textEnd) / base);
    return pcs->DisplayFromDoc(doc) + sub;
}
int EditModel::DisplayHeight(Sci::Line displayLine) const {
    return std::max(1, static_cast<int>(DisplayY(displayLine + 1) - DisplayY(displayLine)));
}
int EditModel::MaximumLineHeight() const noexcept {
    int height = baseLineMetrics.height;
    for (const auto &metrics : richLineMetrics) height = std::max(height, metrics.height + metrics.before + metrics.after);
    return height;
}

unsigned EditModel::StyleIndexAtCaret(Sci::Position position, const ViewStyle &vs) const noexcept {
    const auto line = pdoc->SciLineFromPosition(position);
    if (position > pdoc->LineStart(line) && position >= pdoc->LineEnd(line)) --position;
    return vs.RenderIndex(pdoc->StyleIndexAt(position), pdoc->rich.at(position));
}

const Style &EditModel::StyleAtCaret(Sci::Position position, const ViewStyle &vs) const noexcept {
    return vs.RenderStyle(StyleIndexAtCaret(position, vs));
}

XYPOSITION EditModel::CaretTopOffset(Sci::Position position, const ViewStyle &vs) const noexcept {
    const auto index = StyleIndexAtCaret(position, vs);
    const auto metrics = MetricsForLine(pdoc->SciLineFromPosition(position));
    return std::max(0.0, metrics.ascent + vs.BaselineShift(index) - vs.RenderStyle(index).ascent);
}
