//	TextEditor - A syntax highlighting text editor for Dear ImGui.
//	Copyright (c) 2024-2026 Johan A. Goossens. All rights reserved.
//
//	This work is licensed under the terms of the MIT license.
//	For a copy, see <https://opensource.org/licenses/MIT>.


#pragma once


//
//	Include files
//

#include <algorithm>
#include <array>
#include <chrono>
#include <functional>
#include <iterator>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "imgui.h"


//
//	TextEditor
//

#ifndef TEXTEDITOR_API
#define TEXTEDITOR_API IMGUI_API
#endif

class TEXTEDITOR_API TextEditor {
public:
	// constructor
	TextEditor();

	//
	// Below is the public API
	// Public member functions start with an uppercase letter to be consistent with Dear ImGui
	//

	struct DocPos {
		// represents the logical position of a glyph in a document expressed as a line number and glyph index (both zero-based)
		// many API calls use these document positions and the user must ensure they are correct
		// to avid problems caused by invalid positions, they are normalized (brought into range) before use
		// this avoids crashes but most certainly does not have the desired effect
		DocPos() = default;
		DocPos(size_t line, size_t index) : line(line), index(index) {}

		inline bool operator ==(const DocPos& rhs) const { return line == rhs.line && index == rhs.index; }
		inline bool operator !=(const DocPos& rhs) const { return line != rhs.line || index != rhs.index; }
		inline bool operator <(const DocPos& rhs) const { return line != rhs.line ? line < rhs.line : index < rhs.index; }
		inline bool operator >(const DocPos& rhs) const { return line != rhs.line ? line > rhs.line : index > rhs.index; }
		inline bool operator <=(const DocPos& rhs) const { return line != rhs.line ? line < rhs.line : index <= rhs.index; }
		inline bool operator >=(const DocPos& rhs) const { return line != rhs.line ? line > rhs.line : index >= rhs.index; }

		inline DocPos operator -(const DocPos& rhs) const { return DocPos(line - rhs.line, index - rhs.index); }
		inline DocPos operator +(const DocPos& rhs) const { return DocPos(line + rhs.line, index + rhs.index); }

		size_t line = 0;
		size_t index = 0;
	};

	struct DocSelection {
		// represents a range of glyphs from a starting position to an end position
		DocSelection() = default;
		DocSelection(DocPos start, DocPos end) : start(start), end(end) {}
		DocPos start;
		DocPos end;
	};

	struct VisPos {
		// represents the visual position of a glyph expressed as a visible row and column number (both zero-based)
		// this is not necessarily the same as the document position
		// tabs create a horizontal offset between index and column
		// word-wrapping creates a vertical offset between line and row
		VisPos() = default;
		VisPos(size_t row, size_t column) : row(row), column(column) {}

		inline bool operator ==(const VisPos& rhs) const { return row == rhs.row && column == rhs.column; }
		inline bool operator !=(const VisPos& rhs) const { return row != rhs.row || column != rhs.column; }
		inline bool operator <(const VisPos& rhs) const { return row != rhs.row ? row < rhs.row : column < rhs.column; }
		inline bool operator >(const VisPos& rhs) const { return row != rhs.row ? row > rhs.row : column > rhs.column; }
		inline bool operator <=(const VisPos& rhs) const { return row != rhs.row ? row < rhs.row : column <= rhs.column; }
		inline bool operator >=(const VisPos& rhs) const { return row != rhs.row ? row > rhs.row : column >= rhs.column; }

		inline VisPos operator -(const VisPos& rhs) const { return VisPos(row - rhs.row, column - rhs.column); }
		inline VisPos operator +(const VisPos& rhs) const { return VisPos(row + rhs.row, column + rhs.column); }

		size_t row = 0;
		size_t column = 0;
	};

	// access editor's configuration options
	inline void SetTabSize(size_t value) { config.tabSize = value; }
	inline size_t GetTabSize() const { return config.tabSize; }
	inline void SetInsertSpacesOnTabs(bool value) { config.insertSpacesOnTabs = value; }
	inline bool IsInsertSpacesOnTabs() const { return config.insertSpacesOnTabs; }
	inline void SetLineSpacing(float value) { config.lineSpacing = std::max(1.0f, std::min(2.0f, value)); }
	inline float GetLineSpacing() const { return config.lineSpacing; }
	inline void SetWordWrapEnabled(bool value) { config.wordWrap = value; }
	inline bool IsWordWrapEnabled() const { return config.wordWrap; }
	inline void SetReadOnlyEnabled(bool value) { config.readOnly = value; }
	inline bool IsReadOnlyEnabled() const { return config.readOnly; }
	inline void SetCaretsVisible(bool value) { config.caretsVisible = value; }
	inline bool IsCaretsVisible() const { return config.caretsVisible; }
	inline void SetAutoIndentEnabled(bool value) { config.autoIndent = value; }
	inline bool IsAutoIndentEnabled() const { return config.autoIndent; }
	inline void SetShowWhitespacesEnabled(bool value) { config.showSpaces = value; config.showTabs = value; }
	inline bool IsShowWhitespacesEnabled() const { return config.showSpaces && config.showTabs; }
	inline void SetShowSpacesEnabled(bool value) { config.showSpaces = value; }
	inline bool IsShowSpacesEnabled() const { return config.showSpaces; }
	inline void SetShowTabsEnabled(bool value) { config.showTabs = value; }
	inline bool IsShowTabsEnabled() const { return config.showTabs; }
	inline void SetShortTabsEnabled(bool value) { config.showShortTabs = value; }
	inline bool IsShortTabsEnabled() const { return config.showShortTabs; }
	inline void SetShowLineNumbersEnabled(bool value) { config.showLineNumbers = value; }
	inline bool IsShowLineNumbersEnabled() const { return config.showLineNumbers; }
	inline void SetShowMiniMapEnabled(bool value) { config.showMiniMap = value; }
	inline bool IsShowMiniMapEnabled() const { return config.showMiniMap; }
	inline void SetMiniMapColumns(size_t value) { config.miniMapColumns = value; }
	inline size_t GetMiniMapColumns() const { return config.miniMapColumns; }
	inline void SetShowScrollbarMiniMapEnabled(bool value) { config.showScrollbarMiniMap = value; }
	inline bool IsShowScrollbarMiniMapEnabled() const { return config.showScrollbarMiniMap; }
	inline void SetShowPanScrollIndicatorEnabled(bool value) { config.showPanScrollIndicator = value; }
	inline bool IsShowPanScrollIndicatorEnabled() const { return config.showPanScrollIndicator; }
	inline void SetMiddleMousePanMode() { config.panMode = true; }
	inline void SetMiddleMouseScrollMode() { config.panMode = false; }
	inline bool IsMiddleMousePanMode() const { return config.panMode; }
	inline void SetSmoothScrollingEnabled(bool value) { config.smoothScrolling = value; } // ScrollToLine() glides there
	inline bool IsSmoothScrollingEnabled() const { return config.smoothScrolling; }
	inline void SetShowCurrentLineHighlightEnabled(bool value) { config.showCurrentLineHighlight = value; }
	inline bool IsShowCurrentLineHighlightEnabled() const { return config.showCurrentLineHighlight; }
	inline void SetShowMatchingBrackets(bool value) { config.showMatchingBrackets = value; }
	inline bool IsShowingMatchingBrackets() const { return config.showMatchingBrackets; }
	inline void SetShowCodeBlockLines(bool value) { config.showCodeBlockLines = value; }
	inline bool IsShowingCodeBlockLines() const { return config.showCodeBlockLines; }
	inline void SetCompletePairedGlyphs(bool value) { config.completePairedGlyphs = value; }
	inline bool IsCompletingPairedGlyphs() const { return config.completePairedGlyphs; }
	inline void SetLineFoldingEnabled(bool value) { config.lineFolding = value; }
	inline bool IsLineFoldingEnabled() const { return config.lineFolding; }
	inline void SetLineFoldingAutoHideEnabled(bool value) { config.lineFoldingAutoHide = value; }
	inline bool IsLineFoldingAutoHideEnabled() const { return config.lineFoldingAutoHide; }
	inline void SetOverwriteEnabled(bool value) { config.overwrite = value; }
	inline bool IsOverwriteEnabled() const { return config.overwrite; }
	inline void SetLeftMargin(size_t value) { config.leftMargin = value; } // margins are expressed in glyphs
	inline size_t GetLeftMargin() const { return config.leftMargin; }
	inline void SetDecorationLeftMargin(size_t value) { config.decorationMargin = value; }
	inline size_t GetDecorationLeftMargin() const { return config.decorationMargin; }
	inline void SetTextLeftMargin(size_t value) { config.textMargin = value; }
	inline size_t GetTextLeftMargin() const { return config.textMargin; }

	// DEPRECATED in release 1.93.1:
	//
	// void SetFindReplaceEnabled(bool value);
	// bool IsFindReplaceEnabled() const;
	//
	// these have been replaced with configurable key mappings (see docs/keyMappings.md for details)

	// load new text into editor (see note below on cursor and scroll manipulation after setting new text)
	// none of the SetText create transactions or call configured change callbacks
	// in fact, the SetText functions do a full reset of the entire editors state
	// if you want it to be transactional and/or have callbacks, use the ReplaceAllText or ReplaceSectionText API calls instead
	//
	// API calls to set/get text are available for all standard C++ UTF-8 and unicode string formats to support fast file en/de-coding
	// other API calls use UTF-8 encoded std::strings
	// Dear ImGui also uses UTF-8 encoding across the board for all internal string processing, text rendering, and widgets

	// load UTF-8 encoded string(s)
	inline void SetText(const std::string_view& text) { reset(); document.setUtf8Text(config, text); }
	inline void SetText(const std::vector<std::string_view>& lines) { reset(); document.setUtf8Text(config, lines); }

#if (defined(_MSVC_LANG) && _MSVC_LANG >= 202002L) || (__cplusplus >= 202002L)
	inline void SetText(const std::u8string_view& text) { reset(); document.setUtf8Text(config, text); }
	inline void SetText(const std::vector<std::u8string_view>& lines) { reset(); document.setUtf8Text(config, lines); }
#endif

	// load unicode encoded string(s)
	inline void SetText(const std::wstring_view& text) { reset(); document.setUnicodeText(config, text); }
	inline void SetText(const std::vector<std::wstring_view>& lines) { reset(); document.setUnicodeText(config, lines); }

	inline void SetText(const std::u16string_view& text) { reset(); document.setUnicodeText(config, text); }
	inline void SetText(const std::vector<std::u16string_view>& lines) { reset(); document.setUnicodeText(config, lines); }

#ifdef IMGUI_USE_WCHAR32
	inline void SetText(const std::u32string_view& text) { reset(); document.setUnicodeText(config, text); }
	inline void SetText(const std::vector<std::u32string_view>& lines) { reset(); document.setUnicodeText(config, lines); }
#endif

	// get text from editor as UTF-8 encoded strings
	inline std::string GetText() const { return document.getUtf8Text<char>(); }

#if (defined(_MSVC_LANG) && _MSVC_LANG >= 202002L) || (__cplusplus >= 202002L)
	inline std::u8string GetTextAsU8String() const { return document.getUtf8Text<char8_t>(); }
#endif

	// get text from editor as unicode strings
	inline std::wstring GetTextAsWstring() const { return document.getUnicodeText<wchar_t>(); }
	inline std::u16string GetTextAsU16String() const { return document.getUnicodeText<char16_t>(); }

#ifdef IMGUI_USE_WCHAR32
	inline std::u32string GetTextAsU32String() const { return document.getUnicodeText<char32_t>(); }
#endif

	// get part of the editor's text as UTF-8 encoded strings
 	inline std::string GetSectionText(DocPos start, DocPos end) const { return document.getSectionText(normalizePos(start), normalizePos(end)); }
	inline std::string GetSectionText(const DocSelection& selection) const { return document.getSectionText(selection); }
	inline std::string GetCursorText(size_t cursor) const { return cursor < cursors.size() ? document.getSectionText(cursors[cursor].getSelectionStart(), cursors[cursor].getSelectionEnd()) : ""; }
	inline std::string GetLineText(size_t line) const { return line < document.size() ? document.getSectionText(DocPos(line, 0), document.getEndOfLine(DocPos(line, 0))) : ""; }
	inline std::vector<ImWchar> GetLineCodePoints(size_t line) const { return line < document.size() ? document.getLineCodePoints(line) : std::vector<ImWchar>(); }
	inline ImWchar GetCodePoint(DocPos pos) const { return document.getCodePoint(normalizePos(pos)); }

	// replace text in editor (new text must be UTF-8 encoded)
	// replace and insert functions create undoable transactions and execute configured callbacks
	// after any of these calls, the cursor is set to the end of the action, made visible and additional cursors are cancelled
	inline void ReplaceAllText(const std::string_view& text) { if (!config.readOnly) replaceSectionText(document.getTop(), document.getBottom(), text); }
	inline void ReplaceSectionText(DocPos start, DocPos end, const std::string_view& text) { if (!config.readOnly) replaceSectionText(normalizePos(start), normalizePos(end), text); }
	inline void ReplaceSectionText(const DocSelection& selection, const std::string_view& text) { if (!config.readOnly) ReplaceSectionText(selection.start, selection.end, text); }
	inline void InsertSectionText(DocPos pos, const std::string_view& text) { if (!config.readOnly) insertSectionText(normalizePos(pos), text); }

	// change description for:
	//	a) requesting multiple document changes in a single transaction
	//		the insert flag determines if the change is an insert (true) or a delete (false)
	//		the start parameter refers to the insert point or the start of the delete
	//		the end parameters refer to the end of the deleted text or the end of the inserted text
	//		the text parameter contains the inserted text (UTF-8 encoded) (has no meaning for deletes)
	//	b) receiving change reports through the notification callback
	//		the insert flag determines if the change was an insert (true) or a delete (false)
	//		the start parameters refer to the insert point or the start of the delete
	//		the end parameters refer to the end of the deleted text or the end of the inserted text
	//		the text parameter contains the inserted or deleted text (UTF-8 encoded)
	struct Change {
		// constructors
		Change() = default;
		Change(DocPos pos, const std::string_view& text) : insert(true), start(pos), end(adjustPosForInsert(pos, text)), text(text) {}
		Change(DocPos start, DocPos end) : insert(false), start(start), end(end) {}

		// properties
		bool insert;
		DocPos start;
		DocPos end;
		std::string text;
	};

	// list of changes to be applied by ApplyChanges or reported through the SetTransactionCallback
	struct Changes : public std::vector<Change> {
		// add changes
		inline void insertText(DocPos pos, const std::string_view& text) { emplace_back(pos, text); }
		inline void deleteText(DocPos start, DocPos end) { emplace_back(start, end); }

		// validate list of changes and sort changes bottom to top so coordinates are not effected by previous changes
		// returns a new list on success or std::nullopt if coordinates are not valid or ranges are overlapping
		std::optional<Changes> validateAndOrder(const TextEditor& editor) const;

		// apply list of changes to specified document position and return new position after all changes are applied
		DocPos applyChangesToPosition(const TextEditor& editor, DocPos pos) const;
	};

	// apply list of changes to the document as a single undoable transaction
	// changes are executed in order and caller must insure that document coordinates are valid
	// best strategy is to provide changes from bottom to top so coordinates are not effected by previous changes
	// if you like to express changes in any order, use the validateAndOrder helper in the Changes struct
	// document coordinates are normalized before applying each change (ensuring there is no crash caused by out-of-range positions)
	// if there is a mistake, the outcome will not be as expected just like all other postion related API calls
	// the optional cursor parameters sets the cursor at the end of the transaction
	// if optional cursor is not specified, the cursor will be placed at the end of the last change
	// in both cases, the cursor is made visible
	// note: configured callbacks are executed
	inline void ApplyChanges(const Changes& changes, std::optional<DocPos> cursor=std::nullopt) { if (!config.readOnly) applyChanges(changes, cursor); }

	// clear the editor
	inline void ClearText() { SetText(""); }

	// get editor status
	inline bool IsEmpty() const { return document.isEmpty(); }
	inline size_t GetLineCount() const { return document.size(); }

	// render the text editor in a Dear ImGui context and handle keyboard and mouse interactions
	// note: if you overwrite windowFlags to for instance add ImGuiWindowFlags_NoSavedSettings
	// ensure you keep the defaults as they are required by the editor
	// - ImGuiWindowFlags_NoMove to ensure mouse drag event are passed to the editor
	// - ImGuiWindowFlags_HorizontalScrollbar to ensure a horizontal scrollbar is rendered when required
	inline bool Render(const char* title, const ImVec2& size=ImVec2(), ImGuiChildFlags childFlags=ImGuiChildFlags_None, ImGuiWindowFlags windowFlags=ImGuiWindowFlags_NoMove | ImGuiWindowFlags_HorizontalScrollbar) { return render(title, size, childFlags, windowFlags); }

	// programmatically set focus on the editor
	inline void SetFocus() { focusOnEditor = true; }

	// clipboard actions
	inline void Cut() { if (!config.readOnly) cut(); }
	inline void Copy() const { copy(); }
	inline void Paste() { if (!config.readOnly) paste(); }
	inline void Undo() { if (!config.readOnly) undo(); }
	inline void Redo() { if (!config.readOnly) redo(); }
	inline bool CanUndo() const { return !config.readOnly && transactions.canUndo(); };
	inline bool CanRedo() const { return !config.readOnly && transactions.canRedo(); };
	inline size_t GetUndoIndex() const { return transactions.getUndoIndex(); };

	// transaction aggregation support
	inline void StartTransactionAggregation() { transactions.startAggregation(cursors); }
	inline void EndTransactionAggregation() { transactions.endAggregation(); }

	// manipulate cursors and selections (line numbers are zero-based)
	inline void SelectAll() { selectAll(); }
	inline void SelectLine(size_t line) { selectLine(normalizeLine(line)); }
	inline void SelectLines(size_t start, size_t end) { if (end < document.size() && start <= end) { selectLines(start, end); }}
	inline void SelectRegion(DocPos start, DocPos end) { selectRegion(normalizePos(start), normalizePos(end)); }
	inline void SelectToBrackets(bool includeBrackets=true) { selectToBrackets(includeBrackets); }
	inline void GrowSelections() { growSelections(); }
	inline void ShrinkSelections() { shrinkSelections(); }
	inline void AddNextOccurrence(bool wholeWord=false) { addNextOccurrence(wholeWord); }
	inline void SelectAllOccurrences(bool wholeWord=false) { selectAllOccurrences(wholeWord); }
	inline bool AnyCursorHasSelection() const { return cursors.anyHasSelection(); }
	inline bool AllCursorsHaveSelection() const { return cursors.allHaveSelection(); }
	inline bool CursorHasSelection(size_t cursor) const { return cursors.cursorHasSelection(cursor); }
	inline bool MainCursorHasSelection() const { return cursors.mainCursorHasSelection(); }
	inline bool CurrentCursorHasSelection() const { return cursors.currentCursorHasSelection(); }
	inline void ClearCursors() { cursors.clearAll(); }

	// get cursor positions (the meaning of main and current is explained in README.md)
	inline size_t GetNumberOfCursors() const { return cursors.size(); }
	inline DocPos GetCursorPosition(size_t cursor) const { return getCursorPosition(cursor); }
	inline DocPos GetMainCursorPosition() const { return getCursorPosition(cursors.getMainIndex()); }
	inline DocPos GetCurrentCursorPosition() const { return getCursorPosition(cursors.getCurrentIndex()); }
	inline DocSelection GetCursorSelection(size_t cursor) const { return getCursorSelection(cursor); }
	inline DocSelection GetMainCursorSelection() const { return getCursorSelection(cursors.getMainIndex()); }
	inline DocSelection GetCurrentCursorSelection() const { return getCursorSelection(cursors.getCurrentIndex()); }

	// get information at mouse position (e.g. from ImGui::GetMousePos())
	inline bool IsMousePosOverGlyph(const ImVec2& mousePos) const { return isMousePosOverGlyph(mousePos); }
	inline bool IsMousePosOverTextArea(const ImVec2& mousePos) const { return isMousePosOverTextArea(mousePos); }
	inline DocPos GetDocPosAtMousePos(const ImVec2& mousePos) const { return  getDocPosAtMousePos(mousePos); }
	inline std::string GetWordAtMousePos(const ImVec2& mousePos) const { return getWordAtMousePos(mousePos); }

	// get information about a codepoint at a specified location (as determined by the current language definition)
	inline bool IsWord(DocPos pos) const { return document.isWord(document.getCodePoint(normalizePos(pos))); }
	inline bool IsKeyword(DocPos pos) const { return document.getColor(normalizePos(pos)) == Color::keyword; }
	inline bool IsDeclaration(DocPos pos) const { return document.getColor(normalizePos(pos)) == Color::declaration; }
	inline bool IsIdentifier(DocPos pos) const { return document.getColor(normalizePos(pos)) == Color::identifier; }
	inline bool IsNumber(DocPos pos) const { return document.getColor(normalizePos(pos)) == Color::number; }
	inline bool IsString(DocPos pos) const { return document.getColor(normalizePos(pos)) == Color::string; }
	inline bool IsWhiteSpace(DocPos pos) const { return document.getColor(normalizePos(pos)) == Color::whitespace; }
	inline bool IsPunctuation(DocPos pos) const { return document.getColor(normalizePos(pos)) == Color::punctuation; }
	inline bool IsComment(DocPos pos) const { return document.getColor(normalizePos(pos)) == Color::comment; }

	// get text at specified location based on category
	// returns empty string if codepoint at location is of different category or if language is not specified
	inline std::string GetWord(DocPos pos) const { return document.getSectionText(document.getWholeWord(normalizePos(pos))); }
	inline std::string GetKeyword(DocPos pos) const { return document.getTextByLanguageToken(normalizePos(pos), Color::keyword); }
	inline std::string GetDeclaration(DocPos pos) const  { return document.getTextByLanguageToken(normalizePos(pos), Color::declaration); }
	inline std::string GetIdentifier(DocPos pos) const { return document.getTextByLanguageToken(normalizePos(pos), Color::identifier); }
	inline std::string GetNumber(DocPos pos) const { return document.getTextByLanguageToken(normalizePos(pos), Color::number); }
	inline std::string GetString(DocPos pos) const { return document.getTextByLanguageToken(normalizePos(pos), Color::string); }
	inline std::string GetWhiteSpace(DocPos pos) const { return document.getTextByLanguageToken(normalizePos(pos), Color::whitespace); }
	inline std::string GetPunctuation(DocPos pos) const { return document.getTextByLanguageToken(normalizePos(pos), Color::punctuation); }
	inline std::string GetComment(DocPos pos) const { return document.getTextByLanguageToken(normalizePos(pos), Color::comment); }
	inline std::string GetQualifiedIdentifier(DocPos pos) const { return document.getQualifiedIdentifier(normalizePos(pos)); }

	// scrolling support
	enum class Scroll : char {
		alignTop,
		alignMiddle,
		alignBottom
	};

	inline void ScrollToLine(size_t line, Scroll alignment=Scroll::alignMiddle) { scrollToLine(normalizeLine(line), alignment); }
	inline size_t GetFirstVisibleRow() const { return firstVisibleRow; }
	inline size_t GetLastVisibleRow() const { return lastVisibleRow; }
	inline size_t GetFirstVisibleColumn() const { return firstVisibleColumn; }
	inline size_t GetLastVisibleColumn() const { return lastVisibleColumn; }

	// specify a new cursor position and scroll to it (if required)
	// if the new position is currently in a folded region, it will be automatically unfolded
	inline void SetCursor(DocPos pos) { setCursor(normalizePos(pos)); }

	// note on setting scrolling and cursor position
	//
	// calling SetCursor or ScrollToLine has no effect until the next call to Render
	// this is because we can only do layout calculations when we are in a Dear ImGui drawing context
	// as a result, SetCursor or ScrollToLine just mark the request and let Render execute it
	//
	// the order of the calls is therefore important as they can interfere with each other
	// so if you call any API that changes the text, SetCursor and/or ScrollToLine before Render, the order should be:
	//
	// * call text changing APIs first as they update the editor state including cursors and scrolling
	// * then call SetCursor as it sets the cursor and requests that we make the cursor visible (i.e. scroll to it)
	// * then call ScrollToLine to mark the exact scroll location (it cancels the possible SetCursor scroll request)
	// * call Render to properly update the entire state
	//
	// this works while opening the editor for the first time as well as later

	// get glyph size in pixels
	// (width is for single width glyphs, double width glyphs are twice as wide)
	inline float GetLineHeight() const { return glyphSize.y; }
	inline float GetGlyphWidth() const { return glyphSize.x; }

	// coordinate validation
	inline DocPos NormalizePos(DocPos pos) const { return normalizePos(pos); }
	inline VisPos NormalizePos(VisPos pos) const { return normalizePos(pos); }

	// coordinate normalization
	inline bool IsValidPos(DocPos pos) const { return isValidPos(pos); }
	inline bool IsValidPos(VisPos pos) const { return isValidPos(pos); }

	// coordinate transformation
	inline VisPos DocPos2VisPos(DocPos pos) const { return docPos2VisPos(normalizePos(pos)); }
	inline DocPos VisPos2DocPos(VisPos pos) const { return visPos2DocPos(normalizePos(pos)); }

	// get the screen position of the top left corner of a glyph
	// only valid after a call to Render that drew the editor (its window was visible: see ImGui::IsItemVisible)
	inline ImVec2 DocPos2ScreenPos(DocPos pos) const { return visPos2ScreenPos(docPos2VisPos(normalizePos(pos))); }

	// see if a specified document location is visible (not folded and currently on screen)
	inline bool IsDocPosVisible(DocPos pos) const { return isDocPosVisible(normalizePos(pos)); }

	// see if a visual position covers a glyph
	inline bool IsVisPosOverGlyph(VisPos pos) const { return typeSetter.isVisPosOverGlyph(normalizePos(pos)); }

	// find start or end of word from provided position
	inline DocPos FindWordStart(DocPos pos) const { return document.findWordStart(normalizePos(pos)); }
	inline DocPos FindWordEnd(DocPos pos) const { return document.findWordEnd(normalizePos(pos)); }

	// find/replace support (strings must be UTF-8 encoded)
	inline void SelectFirstOccurrenceOf(const std::string_view& text, bool caseSensitive=true, bool wholeWord=false) { selectFirstOccurrenceOf(text, caseSensitive, wholeWord); }
	inline void SelectNextOccurrenceOf(const std::string_view& text, bool caseSensitive=true, bool wholeWord=false) { selectNextOccurrenceOf(text, caseSensitive, wholeWord); }
	inline void SelectAllOccurrencesOf(const std::string_view& text, bool caseSensitive=true, bool wholeWord=false) { selectAllOccurrencesOf(text, caseSensitive, wholeWord); }
	inline void ReplaceTextInCurrentCursor(const std::string_view& text) { if (!config.readOnly) replaceTextInCurrentCursor(text); }
	inline void ReplaceTextInAllCursors(const std::string_view& text) { if (!config.readOnly) replaceTextInAllCursors(text); }

	// the built-in find/replace window can be disabled (see SetFindReplaceEnabled) when the application provides its own search
	// the editor then ignores Ctrl-F, Ctrl-Shift-F and Ctrl-G, so they reach the application's windows
	inline void OpenFindReplaceWindow() { openFindReplace(); }
	inline void CloseFindReplaceWindow() { closeFindReplace(); }
	inline bool HasFindString() const { return findText.size(); }
	inline void FindNext() { findNext(); }
	inline void FindAll() { findAll(); }

	// internationalize find window labels (strings must be UTF-8 encoded)
	inline void SetFindButtonLabel(const std::string_view& label) { findButtonLabel = label; }
	inline void SetFindAllButtonLabel(const std::string_view& label) { findAllButtonLabel = label; }
	inline void SetFindCapsButtonLabel(const std::string_view& label) { findCapsButtonLabel = label; }
	inline void SetFindWholeWordButtonLabel(const std::string_view& label) { findWholeWordButtonLabel = label; }
	inline void SetFindCloseButtonLabel(const std::string_view& label) { findCloseButtonLabel = label; }
	inline void SetReplaceButtonLabel(const std::string_view& label) { replaceButtonLabel = label; }
	inline void SetReplaceAllButtonLabel(const std::string_view& label) { replaceAllButtonLabel = label; }

	// access markers (line numbers are zero-based)
	// markers are attached to lines and are not effected by inserts or deletes before that line
	// if a line with a marker is deleted, undo doesn't restore it
	// tooltips must be UTF-8 encoded
	inline void AddMarker(size_t line, ImU32 lineNumberColor, ImU32 textColor, const std::string_view& lineNumberTooltip, const std::string_view& textTooltip) { addMarker(normalizeLine(line), lineNumberColor, textColor, lineNumberTooltip, textTooltip); }
	inline void ClearMarkers() { clearMarkers(); }
	inline bool HasMarkers() const { return markers.size() != 0; }

	// access squiggly underlines
	// squiggles are attached to glyphs and are not effected  by inserts or deletes before that glyph
	// if a glyph with a squiggle is deleted, undo doesn't restore it
	// a squiggle is drawn as a wavy underline or as a background behind the text (e.g. to highlight search results)
	// tooltips must be UTF-8 encoded
	enum class SquiggleStyle : char {
		wave,
		background
	};

	inline void AddSquiggle(DocPos start, DocPos end, size_t type, ImU32 color, const std::string_view& tooltip = std::string_view(), SquiggleStyle style = SquiggleStyle::wave) { addSquiggle(normalizePos(start), normalizePos(end), type, color, tooltip, style); }
	inline void ClearSquiggles(DocPos start, DocPos end) { clearSquiggles(normalizePos(start), normalizePos(end)); }
	inline void ClearSquiggles(size_t type) { clearSquiggles(type); }
	inline void ClearSquiggles() { clearSquiggles(); }
	inline bool HasSquiggles() const { return squiggles.size() != 0; }

	// specify a change callback (called when changes are made (including undo/redo))
	// the delay parameter specifies a time in miliseconds that the editor will wait for before calling
	// which helps in case you don't need to track every keystroke
	inline void SetChangeCallback(std::function<void()> callback, int delay=0) {
		delayedChangeCallback = std::move(callback);
		delayedChangeDelay = std::chrono::milliseconds(delay);
	}

	inline void ClearChangeCallback() { SetChangeCallback(nullptr); }
	inline bool HasChangeCallback() const { return delayedChangeCallback != nullptr; }

	// specify a transaction callback (live document changes in great detail)
	// this callback is different from the one above as it reports every change (not just a summary) and is very detailed
	// it provides a list of changes made to the document in a single transaction (in the right order)
	// be carefull with this callback as it gets very verbose (called on every keystroke, delete, cut, paste, undo and redo)
	inline void SetTransactionCallback(std::function<void(const Changes&)> callback) { transactions.setCallback(std::move(callback)); }
	inline void ClearTransactionCallback() { SetTransactionCallback(nullptr); }
	inline bool HasTransactionCallback() const { return transactions.hasCallback(); }

	// line-based callbacks (line numbers are zero-based)
	// insertor callback is called for each line inserted and the result is used as the new line specific user data
	// deletor callback is called for each line deleted (line specific user data is passed to callback)
	inline void SetInsertor(std::function<void*(size_t line)> callback) { document.setInsertor(std::move(callback)); }
	inline void ClearInsertor() { SetInsertor(nullptr); }
	inline bool HasInsertor() const { return document.hasInsertor(); }

	inline void SetDeletor(std::function<void(size_t line, void* data)> callback) { document.setDeletor(std::move(callback)); }
	inline void ClearDeletor() { SetDeletor(nullptr); }
	inline bool HasDeletor() const { return document.hasDeletor(); }

	// line-based user data (line numbers are zero-based)
	// allowing integrators to associate external data with select lines
	// user data is an opaque void* that must be managed externally
	// user data is also passed to the decorator and popup callbacks (see below)
	// user data is attached to a line and insertions/deletions don't effect this
	// if a line with user data is removed, it won't come back on a redo
	// the deletor callback (if specified) is called when a line is deleted (see above)
	inline void SetUserData(size_t line, void* data) { document.setUserData(normalizeLine(line), data); }
	inline void* GetUserData(size_t line) const { return document.getUserData(normalizeLine(line)); }
	inline void IterateUserData(std::function<void(size_t line, void* data)> callback) const { document.iterateUserData(std::move(callback)); }

	// line-based decoration
	struct Decorator {
		size_t line; // zero-based
		float width;
		float height;
		ImVec2 glyphSize;
		void* userData;
	};

	// setup a line decorator (width is number of glyphs)
	inline void SetLineDecorator(size_t width, std::function<void(Decorator& decorator)> callback) {
		decoratorWidth = width;
		decoratorCallback = std::move(callback);
	}

	inline void ClearLineDecorator() { SetLineDecorator(0, nullptr); }
	inline bool HasLineDecorator() const { return decoratorWidth != 0 && decoratorCallback != nullptr; }

	// custom text cursor (caret) rendering
	struct CustomCaret {
		// draw list to submit rendering commands to
		ImDrawList* drawList;

		// top left corner of glyph where cursor is (in screen coordinates)
		// can be used directly to submit drawing commands
		ImVec2 glyphPos;

		// visible size of glyph
		ImVec2 glyphSize;

		// flag indicating if cursor is visible (based on configuration and standard blinking algorithm)
		// this can be ignored if the custom caret has its own animation algorithm
		bool caretVisible;

		// color of cursor caret as per the current palette
		// this can also be ignored if custom caret has its own palette or animation
		ImU32 caretColor;

		// index of the cursor being rendered (in case additional cursor information is required)
		size_t cursorIndex;
	};

	inline void SetCustomCaretRenderer(std::function<void(const CustomCaret& data)> callback) { customCaretCallback = std::move(callback); }
	inline void ClearCustomCaretRenderer() { customCaretCallback = nullptr; }
	inline bool HasCustomCaretRenderer() const { return customCaretCallback != nullptr; }

	// custom line number renderer
	struct CustomLineNumber {
		// draw list to submit rendering commands to
		ImDrawList* drawList;

		// top left corner of line number box
		// can be used directly to submit drawing commands
		ImVec2 pos;

		// visible size of line number box in pixels
		ImVec2 size;

		// width of line number box in glyphs (this is variable)
		// the editor calculates the number of digits required for the highest line number
		size_t digits;

		// line number to be rendered (zero-based)
		size_t lineNumber;

		// line number for current cursor (zero-based)
		size_t cursorLineNumber;

		// line number color from current palette
		// this can be ignored if custom renderer has its own palette or animation
		ImU32 color;
	};

	inline void SetCustomLineNumberRenderer(std::function<void(const CustomLineNumber& data)> callback) { customLineNumberCallback = std::move(callback); }
	inline void ClearCustomLineNumberRenderer() { customLineNumberCallback = nullptr; }
	inline bool HasCustomLineNumberRenderer() const { return customLineNumberCallback != nullptr; }

	// setup right click or hover callbacks
	// the editor sets up a popup menu in the right location
	// the callback has to populate it
	// context callbacks activate on a right click
	// hover callbacks active when mouse is over a glyph (no mouse buttons required)
	struct PopupData {
		DocPos pos;
		void* userData;
	};

	inline void SetLineNumberContextMenuCallback(std::function<void(PopupData& data)> callback) { lineNumberContextMenuCallback = std::move(callback); }
	inline void ClearLineNumberContextMenuCallback() { SetLineNumberContextMenuCallback(nullptr); }
	inline bool HasLineNumberContextMenuCallback() const { return lineNumberContextMenuCallback != nullptr; }

	inline void SetTextContextMenuCallback(std::function<void(PopupData& data)> callback) { textContextMenuCallback = std::move(callback); }
	inline void ClearTextContextMenuCallback() { SetTextContextMenuCallback(nullptr); }
	inline bool HasTextContextMenuCallback() const { return textContextMenuCallback != nullptr; }

	inline void SetTextHoverCallback(std::function<void(PopupData& data)> callback) { textHoverCallback = std::move(callback); }
	inline void ClearTextHoverCallback() { SetTextHoverCallback(nullptr); }
	inline bool HasTextHoverCallback() const { return textHoverCallback != nullptr; }

	// line folding support (only works when line folding is activated)
	inline void FoldAroundLine(size_t line) { if (config.lineFolding) { lineFold.foldAroundLine(document, normalizeLine(line)); } }
	inline void UnfoldAroundLine(size_t line) { if (config.lineFolding) { lineFold.unfoldAroundLine(document, normalizeLine(line)); } }
	inline void ToggleAtLine(size_t line) { if (config.lineFolding) { lineFold.toggleAtLine(document, normalizeLine(line)); } }
	inline void UnfoldAll() { if (config.lineFolding) { lineFold.unfoldAll(document); } }

	inline bool IsLineFoldable(size_t line) const { return isLineFoldable(normalizeLine(line)); }
	inline bool IsLineFolded(size_t line) const { return isLineFolded(normalizeLine(line)); }
	inline bool IsLineVisible(size_t line) const { return isLineVisible(normalizeLine(line)); }
	inline bool IsLineHidden(size_t line) const { return isLineHidden(normalizeLine(line)); }

	// useful functions to work on selections
	// NOTE: functions provided to FilterSelections or FilterLines should accept and return UTF-8 encoded strings
	inline void IndentLines() { if (!config.readOnly) indentLines(); }
	inline void DeindentLines() { if (!config.readOnly) deindentLines(); }
	inline void MoveUpLines() { if (!config.readOnly) moveUpLines(); }
	inline void MoveDownLines() { if (!config.readOnly) moveDownLines(); }
	inline void ToggleComments() { if (!config.readOnly && config.language) toggleComments(); }
	inline void FilterSelections(std::function<std::string(std::string_view)> filter) { if (!config.readOnly) filterSelections(std::move(filter)); }
	inline void SelectionToLowerCase() { if (!config.readOnly) selectionToLowerCase(); }
	inline void SelectionToUpperCase() { if (!config.readOnly) selectionToUpperCase(); }

	// useful functions to work on entire text
	inline void StripTrailingWhitespaces() { if (!config.readOnly) stripTrailingWhitespaces(); }
	inline void FilterLines(std::function<std::string(std::string_view)> filter) { if (!config.readOnly) filterLines(std::move(filter)); }
	inline void TabsToSpaces() { if (!config.readOnly) tabsToSpaces(); }
	inline void SpacesToTabs() { if (!config.readOnly) spacesToTabs(); }

	// key mapping support
	enum class Function : char {
		moveUp,
		moveUpAndSelect,
		moveDown,
		moveDownAndSelect,
		shrinkSelections,
		growSelections,
		moveLeft,
		moveLeftAndSelect,
		moveLeftFast,
		moveLeftFastAndSelect,
		moveRight,
		moveRightAndSelect,
		moveRightFast,
		moveRightFastAndSelect,
		movePageUp,
		movePageUpAndSelect,
		movePageDown,
		movePageDownAndSelect,
		moveToTop,
		moveToTopAndSelect,
		moveToBottom,
		moveToBottomAndSelect,
		moveToStartOfLine,
		moveToStartOfLineAndSelect,
		moveToEndOfLine,
		moveToEndOfLineAndSelect,
		selectAll,
		addNextOccurrence,
		addNextWholeWordOccurrence,
		selectAllOccurrence,
		selectAllWholeWordOccurrence,
		cut,
		copy,
		paste,
		undo,
		redo,
		handleDelete,
		handleDeleteWholeWord,
		handleBackspace,
		handleBackspaceWholeWord,
		triggerAutoComplete,
		removeSelectedLines,
		deindentLines,
		indentLines,
		moveUpLines,
		moveDownLines,
		toggleComments,
		openFindReplace,
		findAll,
		findNext,
		toggleInsertMode,
		handleEnter,
		insertLineBelow,
		insertLineAbove,
		handleTab,
		handleEscape,
		custom
	};

	struct KeyMapping {
		// constructors
		KeyMapping() = default;
		KeyMapping(ImGuiKeyChord keychord, ImGuiInputFlags flags, Function function) : keychord(keychord), flags(flags), function(function) {}

		// properties
		ImGuiKeyChord keychord;
		ImGuiInputFlags flags;
		Function function;
	};

	class KeyMappings : public std::vector<KeyMapping> {
	public:
		// set default key mappings
		void setDefaults();

		// manage key mappings
		void insertMapping(ImGuiKeyChord keychord, bool repeat, Function function);
		void deleteMapping(ImGuiKeyChord keychord);

	private:
		// keychord index
		std::unordered_set<ImGuiKeyChord> keychords;
	};

	// access key mappings
	//
	// note for emscripten/wasm/WebGPU users:
	// if you instantiate a TextEditor BEFORE Dear ImGui is initialized,
	// you will get compile time shortcut definitions for some (non) MacOS specific modifier keys
	//
	// to rectify this, call editor.ResetKeyMappings() after you initialize Dear ImGui
	// to get runtime shortcut definitions based on the current browser
	inline void SetKeyMappings(const KeyMappings& mapping) { keyMappings = mapping; }
	inline void ResetKeyMappings() { keyMappings.setDefaults(); }
	inline const KeyMappings& GetKeyMappings() const { return keyMappings; }
	inline void SetCustomFunctionCallback(std::function<void(ImGuiKeyChord)> callback) { customFunctionCallback = std::move(callback); }

	// color palette support
	enum class Color : char {
		text,
		keyword,
		declaration,
		number,
		string,
		punctuation,
		preprocessor,
		identifier,
		qualifiedSeparator,
		comment,
		background,
		cursor,
		selection,
		whitespace,
		matchingBracketBackground,
		matchingBracketActive,
		matchingBracketLevel1,
		matchingBracketLevel2,
		matchingBracketLevel3,
		matchingBracketError,
		lineNumber,
		currentLineNumber,
		currentLineHighlight,
		currentLineHighlightBorder,
		section,
		customColor1,
		customColor2,
		customColor3,
		customColor4,
		customColor5,
		customColor6,
		customColor7,
		customColor8,
		customColor9,
		count
	};

	struct Palette : public std::array<ImU32, static_cast<size_t>(Color::count)> {
		inline ImU32 get(Color color) const { return at(static_cast<size_t>(color)); }
	};

	inline void SetPalette(const Palette& newPalette) { paletteBase = newPalette; paletteAlpha = -1.0f; }
	inline const Palette& GetPalette() const { return paletteBase; }
	static inline void SetDefaultPalette(const Palette& aValue) { defaultPalette = aValue; }
	static inline Palette& GetDefaultPalette() { return defaultPalette; }

	static const Palette& GetDarkPalette();
	static const Palette& GetLightPalette();

	inline std::vector<Color> GetLineColors(size_t line) const { return line < document.size() ? document.getLineColors(line) : std::vector<Color>(); }
	inline Color GetColor(DocPos pos) const { return document.getColor(normalizePos(pos)); }

	// line break options
	enum class BreakOption : char {
		mustBreak,
		allowBreak,
		noBreak,
		undefined
	};

	// a single colored character (a glyph)
	struct Glyph {
		// constructors
		Glyph() = default;
		Glyph(ImWchar cp) : codepoint(cp) {}
		Glyph(ImWchar cp, Color col) : codepoint(cp), color(col) {}

		// unicode codepoint for this glyph
		ImWchar codepoint = 0;

		// color for this glyph if a language is specified
		// maintained by the Colorizer and the Bracketeer overlays
		Color color = Color::text;

		// maintained by CodeBlocks overlay
		uint8_t blockMarker = 0;

		// maintained by the TypeSetter overlay
		BreakOption breakOption = BreakOption::undefined;
		uint8_t columns = 1;

		// squiggle reference
		uint32_t squiggle = 0;
	};

	// iterator used in language-specific tokenizers
	// this iterator points to unicode codepoints
	class Iterator {
	public:
		// constructors
		Iterator() = default;
		Iterator(Glyph* glyph) : glyph(glyph) {}
		Iterator(Glyph* glyph, Glyph* start) : glyph(glyph), lineStart(start) {}

		using iterator_category = std::forward_iterator_tag;
		using difference_type = std::ptrdiff_t;
		using value_type = ImWchar;
		using pointer = ImWchar*;
		using reference = ImWchar&;

		inline reference operator*() const { return glyph->codepoint; }
		inline pointer operator->() const { return &(glyph->codepoint); }
		inline Iterator& operator++() { glyph++; return *this; }
		inline Iterator operator++(int) { Iterator tmp = *this; glyph++; return tmp; }
		inline size_t operator-(const Iterator& a) { return static_cast<size_t>(glyph - a.glyph); }
		inline friend bool operator==(const Iterator& a, const Iterator& b) { return a.glyph == b.glyph; };
		inline friend bool operator!=(const Iterator& a, const Iterator& b) { return !(a.glyph == b.glyph); };
		inline friend bool operator<(const Iterator& a, const Iterator& b) { return a.glyph < b.glyph; };
		inline friend bool operator<=(const Iterator& a, const Iterator& b) { return a.glyph <= b.glyph; };
		inline friend bool operator>(const Iterator& a, const Iterator& b) { return a.glyph > b.glyph; };
		inline friend bool operator>=(const Iterator& a, const Iterator& b) { return a.glyph >= b.glyph; };

		// codepoint before the iterator on the same line (only call previous() if hasPrevious() is true)
		inline bool hasPrevious() const { return lineStart && glyph > lineStart; }
		inline ImWchar previous() const { return (glyph - 1)->codepoint; }

	private:
		// properties
		Glyph* glyph;
		Glyph* lineStart = nullptr;
	};

	// language support
	struct Language {
		// name of the language
		std::string name;

		// file extensions associated with language
		std::vector<std::string> extensions;

		// flag to describe if keywords and identifiers are case sensitive (which is the default)
		bool caseSensitive = true;

		// flag to mark that language has section markers
		bool sections = false;

		// the codepoint that starts a preprocessor directive (can be 0 if language doesn't have this feature)
		ImWchar preprocess = 0;

		// a codepoint sequence that starts a single line comment (can be empty if language doesn't have this feature)
		std::string singleLineComment;

		// an alternate single line comment codepoint sequence (can be empty if language doesn't have this feature)
		std::string singleLineCommentAlt;

		// the start and end codepoint sequence for multiline comments (can be empty language doesn't have this feature)
		std::string commentStart;
		std::string commentEnd;

		// flag to specify whether multiline comments can be nested (up to 8 levels, can't be combined with commentLevelStart/End)
		bool nestedComments = false;

		// functions to help tokenize multilevel, multiline comments (can be nullptr if language doesn't have this feature)
		// start and end refer to the codepoints being tokenized
		// functions should return an iterator to the codepoint after the detected token and set level
		// returning start means no token was found
		std::function<Iterator(Iterator start, Iterator end, size_t& level)> commentLevelStart;
		std::function<Iterator(Iterator start, Iterator end, size_t& level)> commentLevelEnd;

		// flags specifying whether language supports single quoted ['] and/or double quoted [""] strings
		bool hasSingleQuotedStrings = false;
		bool hasDoubleQuotedStrings = false;

		// other codepoint sequences that start and end strings (can be blank if language doesn't have this feature)
		std::string otherStringStart;
		std::string otherStringEnd;

		// alternate codepoint sequences that start and end strings (can be blank if language doesn't have this feature)
		std::string otherStringAltStart;
		std::string otherStringAltEnd;

		// codepoint inside string used to escape the next codepoint (can be 0 if language doesn't have this feature)
		ImWchar stringEscape = 0;

		// functions to help tokenize multilevel, multiline strings (can be nullptr if language doesn't have this feature)
		// start and end refer to the codepoints being tokenized
		// functions should return an iterator to the codepoints after the detected token and set level
		// returning start means no token was found
		std::function<Iterator(Iterator start, Iterator end, size_t& level)> stringLevelStart;
		std::function<Iterator(Iterator start, Iterator end, size_t& level)> stringLevelEnd;

		// does the language use indentation for blocks (e.g Python)
		bool indentationForBlocks = false;

		// keyword pairs that mark start and end of a block (for languages that don't use brackets or indentation)
		std::vector<std::pair<std::string, std::string>> keywordBlocks;

		// set of keywords, declarations, identifiers used in the language (can be blank if language doesn't have these features)
		// if language is not case sensitive, all entries should be in lower case

		// guidance for these categories
		// 1. these categories refer to different colors in the color palette
		// 2. keywords are typically used to highlight control/reserved words in a language (palette color keyword)
		// 3. declarations are used in strongly typed languages to highlight builtin types or the keywords to create a type (palette color declaration)
		// 4. identifiers are used to color variables (palette color identifier)
		std::unordered_set<std::string> keywords;
		std::unordered_set<std::string> declarations;
		std::unordered_set<std::string> identifiers;

		// function to determine if a specified codepoint is part of a word
		// this is not used coloring but for editor actions like select word on double click
		// if this is not specified, the default rule applies: a word is a sequence of letter, numbers and undescores
		std::function<bool(ImWchar)> isWord;

		// function to determine if a specified codepoint is considered punctuation
		std::function<bool(ImWchar)> isPunctuation;

		// functions to tokenize identifiers and numbers (can be nullptr if language doesn't have this feature)
		// start and end refer to the codepoints being tokenized
		// functions should return an iterator to the codepoint after the detected token
		// returning start means no token was found
		// note: qualified separators generate fully qualified names (e.g. operators like  namespace(::), member(.) and pointer(->) in C++)
		std::function<Iterator(Iterator start, Iterator end)> getIdentifier;
		std::function<Iterator(Iterator start, Iterator end)> getNumber;
		std::function<Iterator(Iterator start, Iterator end)> getQualifiedSeparator;

		// function to implement custom tokenizer (can be nullptr if language doesn't have this feature)
		// if a token is found, function should return an iterator to the codepoint after the token and set the color
		std::function<Iterator(Iterator start, Iterator end, Color& color)> customTokenizer;

		// don't touch the following properties (they are for internal optimizations only)
		std::unordered_map<std::string, uint8_t> preprocessorMarker2Index;
		std::unordered_map<uint8_t, std::string> preprocessorIndex2Marker;
		std::unordered_map<uint8_t, std::unordered_set<uint8_t>> preprocessorStart2End;

		std::unordered_map<std::string, uint8_t> codeblockMarker2Id;
		std::unordered_map<uint8_t, std::unordered_set<uint8_t>> codeblockStart2End;

		// DEPRECATED in release 1.93.1:
		//
		// static const Language* C();
		// static const Language* Cpp();
		// static const Language* Cs();
		// static const Language* AngelScript();
		// static const Language* Lua();
		// static const Language* Python();
		// static const Language* Julia();
		// static const Language* Glsl();
		// static const Language* Hlsl();
		// static const Language* Json();
		// static const Language* Markdown();
		// static const Language* Sql();
		//
		// use the new language registry instead: TextEditor::LookupLanguage("Language Name");
		// available default languages: AngelScript, C, C++, C#, G-code, GLSL, HLSL, JavaScript, JSON, Julia, Lua, Markdown, Python, Shell, SQL, WGSL
		// integrators can adjust this list by editing the TextEditorLanguages.h file
	};

	void SetLanguage(const Language* language);
	inline const Language* GetLanguage() const { return config.language; };
	inline bool HasLanguage() const { return config.language != nullptr; }
	inline std::string GetLanguageName() const { return config.language == nullptr ? "None" : config.language->name; }
	inline void SetLanguageChangedCallback(std::function<void()> callback) { languageChangedCallback = std::move(callback); }

	// access language registry

	// add a language definition to the registry
	static void RegisterLanguage(const std::string& name, std::function<Language*()> creator, const std::vector<std::string> extensions);

	// return the named language definition or nullptr if name is unknown
	static const Language* LookupLanguage(const std::string& name);

	// return the language definition based on a file extension or nullptr if the extension is unknown
	static const Language* LookupLanguageByExtension(const std::string& extension);

	// get sorted list of registered language names
	static const std::vector<std::string> GetRegisteredLanguages();

	// iterate through identifiers identified by the colorizer (based on current language)
	// this call is deprecated and will be removed in version 1.92.3
	// please use IterateTokens(callback, TextEditor::Color::identifier) instead
	inline void IterateIdentifiers(std::function<void(const std::string& identifier)> callback) const { document.iterateTokens(std::move(callback), Color::identifier); }

	// iterate through specified tokens identified by the colorizer (based on current language)
	inline void IterateTokens(std::function<void(const std::string& identifier)> callback, Color color) const { document.iterateTokens(std::move(callback), color); }

	// autocomplete state (acts as API between editor and outer application)
	struct AutoCompleteState {
		// current context
		std::string searchTerm;
		DocPos searchTermStart;
		DocPos searchTermEnd;

		// section replaced by a picked suggestion (defaults to the search term start and the end of the word at the cursor)
		// the callback can move these on the same line (start not after and end not before the cursor)
		// e.g. back to a backslash for LaTeX-like completions or to the cursor to keep the text after it
		DocPos replacementStart;
		DocPos replacementEnd;

		bool inIdentifier;
		bool inNumber;
		bool inComment;
		bool inString;

		// currently selected language (could be nullptr if no language is selected)
		const Language* language;

		// optional opaque void* provided by app when autocomplete was setup
		void* userData;

		// auto complete suggestions te be provided by app callback (the app is responsible for sorting)

		// the editor does not automatically include language specific keywords or identifiers in the suggestion list
		// this is left to the application so it can be context specific in case a language server is used
		// a pointer to the current language definition is provided so callbacks have easy access
		std::vector<std::string> suggestions;

		// optional labels (UTF-8) shown in the popup instead of the suggestions (e.g. "\lambda  λ" for suggestion "λ")
		// labels are only used if there is one for each suggestion and are cleared before each callback call
		std::vector<std::string> labels;

		// set this to true if you are building the suggestion list asynchronously and provide it later
		// this way autocomplete is not cancelled if the suggestion list is empty and the user hits tab or enter
		bool suggestionsPromise = false;
	};

	// autocomplete configuration (defaults are like Visual Studio Code)
	struct AutoCompleteConfig {
		// specifies whether typing by the user triggers autocomplete
		bool triggerOnTyping = true;

		// specifies whether the specified shortcut triggers autocomplete
		bool triggerOnShortcut = true;

		// specifies whether typing (or using a shortcut) in comments or strings triggers autocomplete
		bool triggerInComments = false;
		bool triggerInStrings = false;

		// codepoints (UTF-8) that trigger autocomplete when typed in addition to shortcuts (e.g. "\\" or ".")
		std::string triggerCodePoints;

		// codepoints (UTF-8) that are part of a search term in addition to word codepoints (e.g. "\\^:" for LaTeX-like completions)
		std::string extraWordCodePoints;

		// see if single suggestions are automatically inserted
		// this only works when triggered manually
		bool autoInsertSingleSuggestions = false;

		// delay in milliseconds between autocomplete trigger and suggestions popup
		std::chrono::milliseconds triggerDelay{200};

		// text label (UTF-8) used when no suggestions are available (this allows for internationalization)
		std::string noSuggestionsLabel = "No suggestions";

		// width of suggestion popup expressed in number of glyphs
		size_t suggestionWidth = 30;

		// called when autocomplete is configured, active and the editor needs an updated suggestions list
		// callback must populate and order suggestions in state object
		// suggestion list is not cleared by editor between callbacks
		// callback is called during the rendering loop (so don't take too long)

		// if it takes too long, applications should do search in separate thread and
		// use API to report results (see SetAutoCompleteSuggestions)
		// callback should set suggestionsPromise to true in this case
		std::function<void(AutoCompleteState&)> callback;

		// opaque void* that must be managed externally but passed to callback
		void* userData = nullptr;
	};

	// configure and activate autocomplete (passing nullptr deactivates it)
	inline void SetAutoCompleteConfig(const AutoCompleteConfig* autoCompleteConfig) { autocomplete.setConfig(autoCompleteConfig); }

	// provide autocomplete suggestions asynchronously (in case a callback takes to long and lookup is handled in a separate thread/process)
	// this call is not threadsafe and must be called from the rendering thread (you must synchronize with your lookup thread yourself)
	inline void SetAutoCompleteSuggestions(const std::vector<std::string>& suggestions, const std::vector<std::string>& labels={}) { autocomplete.setSuggestions(suggestions, labels); }

	// support functions for unicode codepoints
	struct CodePoint {
		static std::string_view::const_iterator skipBOM(std::string_view::const_iterator i, std::string_view::const_iterator end);
		static std::string_view::const_iterator read(std::string_view::const_iterator i, std::string_view::const_iterator end, ImWchar* codepoint);
		static size_t write(char* i, ImWchar codepoint); // must point to buffer of 4 bytes (returns number of bytes written)
		static bool isLetter(ImWchar codepoint);
		static bool isNumber(ImWchar codepoint);
		static bool isWord(ImWchar codepoint);
		static bool isWhiteSpace(ImWchar codepoint);
		static bool isXidStart(ImWchar codepoint);
		static bool isXidContinue(ImWchar codepoint);
		static bool isLower(ImWchar codepoint);
		static bool isUpper(ImWchar codepoint);
		static bool isEastAsian(ImWchar codepoint);
		static size_t getGlyphWidth(ImWchar codepoint);
		static ImWchar toUpper(ImWchar codepoint);
		static ImWchar toLower(ImWchar codepoint);

		static constexpr ImWchar singleQuote = '\'';
		static constexpr ImWchar doubleQuote = '"';
		static constexpr ImWchar openCurlyBracket = '{';
		static constexpr ImWchar closeCurlyBracket = '}';
		static constexpr ImWchar openSquareBracket = '[';
		static constexpr ImWchar closeSquareBracket = ']';
		static constexpr ImWchar openParenthesis = '(';
		static constexpr ImWchar closeParenthesis = ')';

		static inline bool isPairOpener(ImWchar ch) {
			return
				ch == openCurlyBracket ||
				ch == openSquareBracket ||
				ch == openParenthesis ||
				ch == singleQuote ||
				ch == doubleQuote;
		}

		static inline bool isPairCloser(ImWchar ch) {
			return
				ch == closeCurlyBracket ||
				ch == closeSquareBracket ||
				ch == closeParenthesis ||
				ch == singleQuote ||
				ch == doubleQuote;
		}

		static inline ImWchar toPairCloser(ImWchar ch) {
			return
				(ch == openCurlyBracket) ? closeCurlyBracket :
				(ch == openSquareBracket) ? closeSquareBracket :
				(ch == openParenthesis) ? closeParenthesis:
				ch;
		}

		static inline ImWchar toPairOpener(ImWchar ch) {
			return
				(ch == closeCurlyBracket) ? openCurlyBracket :
				(ch == closeSquareBracket) ? openSquareBracket :
				(ch == closeParenthesis) ? openParenthesis:
				ch;
		}

		static inline bool isMatchingPair(ImWchar open, ImWchar close) {
			return isPairOpener(open) && close == toPairCloser(open);
		}

		static inline bool isBracketOpener(ImWchar ch) {
			return
				ch == openCurlyBracket ||
				ch == openSquareBracket ||
				ch == openParenthesis;
		}

		static inline bool isBracketCloser(ImWchar ch) {
			return
				ch == closeCurlyBracket ||
				ch == closeSquareBracket ||
				ch == closeParenthesis;
		}

		static inline bool isMatchingBrackets(ImWchar open, ImWchar close) {
			return isBracketOpener(open) && close == toPairCloser(open);
		}
	};

	// configuration for line break algorithm used when word wrap is active
	struct LineBreakConfig {
		// wrap mode (false = simple mode, true = unicode line break mode)
		bool useUnicodeAnnex14 = false;

		// simple mode options (strings of UTF-8 encoded glyphs)
		std::string breakAfter = " \t{[(";
		std::string breakBefore = ".";

		// unicode line breaking options
		// based on the unicode standard annex #14 which identifies break
		// opportunities expressed as rules which can be (de)activated below
		// see https://www.unicode.org/reports/tr14 for details
		bool lb2 = true;
		bool lb3 = true;
		bool lb4 = true;
		bool lb5 = true;
		bool lb6 = true;
		bool lb7 = true;
		bool lb8 = true;
		bool lb8a = true;
		bool lb9 = true;
		bool lb10 = true;
		bool lb11 = true;
		bool lb12 = true;
		bool lb12a = true;
		bool lb13 = true;
		bool lb14 = true;
		bool lb15a = true;
		bool lb15b = true;
		bool lb15c = true;
		bool lb15d = true;
		bool lb16 = true;
		bool lb17 = true;
		bool lb18 = true;
		bool lb19 = true;
		bool lb19a = true;
		bool lb20 = true;
		bool lb20a = true;
		bool lb21 = true;
		bool lb21a = true;
		bool lb21b = true;
		bool lb22 = true;
		bool lb23 = true;
		bool lb23a = true;
		bool lb24 = true;
		bool lb25 = true;
		bool lb26 = true;
		bool lb27 = true;
		bool lb28 = true;
		bool lb28a = true;
		bool lb29 = true;
		bool lb30 = true;
		bool lb30a = true;
		bool lb30b = true;
	};

	// set the line break configuration
	inline void SetLineBreakConfig(LineBreakConfig& newConfig) { typeSetter.setLineBreakConfig(newConfig); }

	// set the current ImGui context
	//
	// this is ONLY necessary if you are compiling this widget as a DLL (which is NOT recommended)
	// it sets the global variable GImGui, which is not shared across DLL boundaries
	// see GImGui documentation in imgui.cpp for more details
	static inline void SetImGuiContext(ImGuiContext* ctx) { ImGui::SetCurrentContext(ctx); }

protected:
	//
	// below is the private API
	// private members (functions and variables) start with a lowercase letters
	// private type names start with a uppercase letters
	//
	// although items below are called "private", they are actually define "protected" so derived classes have access
	//

	// everybody needs a friend
	friend class TextDiff;

	// editor configuration
	struct Config {
		// options
		size_t tabSize = 4;
		bool insertSpacesOnTabs = false;
		float lineSpacing = 1.0f;
		bool wordWrap = false;
		bool readOnly = false;
		bool caretsVisible = true;
		bool autoIndent = true;
		bool showSpaces = true;
		bool showTabs = true;
		bool showShortTabs = true;
		bool showLineNumbers = true;
		bool showMiniMap = false;
		size_t miniMapColumns = 0;
		bool showScrollbarMiniMap = true;
		bool showCurrentLineHighlight = true;
		bool showMatchingBrackets = true;
		bool showCodeBlockLines = true;
		bool completePairedGlyphs = true;
		bool lineFolding = false;
		bool lineFoldingAutoHide = false;
		bool overwrite = false;
		bool panMode = true;
		bool showPanScrollIndicator = true;
		bool smoothScrolling = false;
		size_t leftMargin = 1; // margins are expressed in number of glyphs
		size_t decorationMargin = 1;
		size_t textMargin = 2;

		// language support
		const Language* language = nullptr;

		// word wrap limits
		size_t wordWrapColumns = 0;
	} config;

	// colorizer/tokenizer state
	enum class LineState : char {
		inText,
		inComment,
		inCommentLevel1,
		inCommentLevel2,
		inCommentLevel3,
		inCommentLevel4,
		inCommentLevel5,
		inCommentLevel6,
		inCommentLevel7,
		inSingleQuotedString,
		inDoubleQuotedString,
		inOtherString,
		inOtherStringAlt,
		inStringLevel0,
		inStringLevel1,
		inStringLevel2,
		inStringLevel3,
		inStringLevel4,
		inStringLevel5,
		inStringLevel6,
		inStringLevel7
	};

	static inline bool lineStateInComment(LineState state) { return state >= LineState::inComment && state <= LineState::inCommentLevel7; }
	static inline bool lineStateInString(LineState state) { return state >= LineState::inSingleQuotedString && state <= LineState::inStringLevel7; }
	static inline bool lineStateInStringLevel(LineState state) { return state >= LineState::inStringLevel0 && state <= LineState::inStringLevel7; }
	static inline LineState commentLevelToLineState(size_t level) { return static_cast<LineState>(static_cast<int>(LineState::inComment) + level); }
	static inline LineState stringLevelToLineState(size_t level) { return static_cast<LineState>(static_cast<int>(LineState::inStringLevel0) + level); }
	static constexpr size_t maxCommentLevel = static_cast<int>(LineState::inCommentLevel7) - static_cast<int>(LineState::inComment);
	static constexpr size_t maxStringLevel = static_cast<int>(LineState::inStringLevel7) - static_cast<int>(LineState::inStringLevel0);

	// line folding state
	enum class FoldingState : char {
		foldable,
		folded,
		visible,
		hidden
	};

	// information for wrapped lines
	struct LineSection {
		LineSection() = default;

		LineSection(size_t startIndex, size_t endIndex, size_t columns, size_t indent) :
			startIndex(startIndex),endIndex(endIndex), columns(columns), indent(indent) {}

		size_t startIndex;
		size_t endIndex;
		size_t columns;
		size_t indent;
	};

	using LineSections = std::vector<LineSection>;

	// a single line in a document
	struct Line : public std::vector<Glyph> {
		// line indent in number of columns maintained by Document
		size_t indent = 0;

		// color state maintained by the Colorizer overlay
		bool needsColorizing = true;
		LineState state = LineState::inText;

		// line folding state maintained by the LineFold overlay
		FoldingState foldingState = FoldingState::visible;

		// typesetting state maintained by the TypeSetter overlay
		bool needsTypeSetting = true;
		size_t row = 0;
		size_t rows = 0;
		size_t columns = 0;
		std::shared_ptr<LineSections> sections;

		// marker reference (0 means no marker for this line)
		size_t marker = 0;

		// user data associated with this line
		void* userData = nullptr;
	};

	// the document being edited (Lines of Glyphs)
	class Document : public std::vector<Line> {
	public:
		// constructor
		Document() { emplace_back(); }

		// manipulate document text
		template <typename T>
		void setUtf8Text(const Config& config, const std::basic_string_view<T>& text) {
			// reset document
			clearDocument();
			appendLine();

			// process UTF-8 and generate lines of glyphs
			const auto sv = std::string_view(reinterpret_cast<const char*>(text.data()), text.size());
			auto i = sv.begin();
			const auto end = sv.end();

			while (i < end) {
				ImWchar codepoint;
				i = CodePoint::read(i, end, &codepoint);

				if (codepoint == '\n') {
					appendLine();

				} else if (config.insertSpacesOnTabs && codepoint == '\t') {
					const auto spaces = getSpacesToTab(config, back(), back().size());

					for (size_t s = 0; s < spaces; s++) {
						back().emplace_back(Glyph(' ', Color::text));
					}

				} else if (codepoint != '\r') {
					back().emplace_back(Glyph(codepoint, Color::text));
				}
			}

			// calculate line indents
			updateIndents(config, 0, size() - 1);
			updated = true;
		}

		template <typename T>
		void setUtf8Text(const Config& config, const std::vector<std::basic_string_view<T>>& lines) {
			// reset document
			clearDocument();

			if (lines.size()) {
				// process input UTF-8 and generate lines of glyphs
				for (const auto& line : lines) {
					appendLine();

					const auto sv = std::string_view(reinterpret_cast<const char*>(line.data()), line.size());
					auto i = sv.begin();
					const auto end = sv.end();

					while (i < end) {
						ImWchar codepoint;
						i = CodePoint::read(i, end, &codepoint);

						if (config.insertSpacesOnTabs && codepoint == '\t') {
							const auto spaces = getSpacesToTab(config, back(), back().size());

							for (size_t s = 0; s < spaces; s++) {
								back().emplace_back(Glyph(' ', Color::text));
							}

						} else if (codepoint != '\r') {
							back().emplace_back(Glyph(codepoint, Color::text));
						}
					}
				}

			} else {
				appendLine();
			}

			// calculate line indents
			updateIndents(config, 0, size() - 1);
			updated = true;
		}

		template <typename T>
		void setUnicodeText(const Config& config, const std::basic_string_view<T>& text) {
			// reset document
			clearDocument();
			appendLine();

			// process all glyphs
			for (auto i = text.begin(); i < text.end(); i++) {
				const auto codepoint = static_cast<ImWchar>(*i);

				if (codepoint == '\n') {
					appendLine();

				} else if (config.insertSpacesOnTabs && codepoint == '\t') {
					const auto spaces = getSpacesToTab(config, back(), back().size());

					for (size_t s = 0; s < spaces; s++) {
						back().emplace_back(Glyph(' ', Color::text));
					}

				} else if (codepoint != '\r') {
					back().emplace_back(Glyph(codepoint, Color::text));
				}
			}

			// calculate line indents
			updateIndents(config, 0, size() - 1);
			updated = true;
		}

		template <typename T>
		void setUnicodeText(const Config& config, const std::vector<std::basic_string_view<T>>& lines) {
			// reset document
			clearDocument();

			if (lines.size()) {
				// process input UTF-8 and generate lines of glyphs
				for (const auto& line : lines) {
					appendLine();

					// process all glyphs
					for (auto i = line.begin(); i < line.end(); i++) {
						const auto codepoint = static_cast<ImWchar>(*i);

						if (config.insertSpacesOnTabs && codepoint == '\t') {
							const auto spaces = getSpacesToTab(config, back(), back().size());

							for (size_t s = 0; s < spaces; s++) {
								back().emplace_back(Glyph(' ', Color::text));
							}

						} else if (codepoint != '\r') {
							back().emplace_back(Glyph(codepoint, Color::text));
						}
					}
				}

			} else {
				appendLine();
			}

			// calculate line indents
			updateIndents(config, 0, size() - 1);
			updated = true;
		}

		// insert/delete part of the document's text (strings are UTF-8 encoded)
		DocPos insertText(const Config& config, DocPos start, const std::string_view& text);
		void deleteText(const Config& config, DocPos start, DocPos end);

		// get document text as UTF-8
		template <typename T>
		std::basic_string<T> getUtf8Text() const {
			std::basic_string<T> text;
			char utf8[4];

			for (auto line = begin(); line < end(); line++) {
				for (auto glyph = line->begin(); glyph < line->end(); glyph++) {
					text.append(std::basic_string_view<T>(
						reinterpret_cast<const T*>(utf8),
						CodePoint::write(utf8, glyph->codepoint)));
				}

				if (line != std::prev(end()) || line->size()) {
					text += static_cast<T>('\n');
				}
			}

			return text;
		}

		// get document text as unicode
		template <typename T>
		std::basic_string<T> getUnicodeText() const {
			std::basic_string<T> text;

			for (auto line = begin(); line < end(); line++) {
				for (auto glyph = line->begin(); glyph < line->end(); glyph++) {
					text += static_cast<T>(glyph->codepoint);
				}

				if (line != std::prev(end()) || line->size()) {
					text += static_cast<T>('\n');
				}
			}

			return text;

		}

		// get part of document text (returned strings are UTF-8 encoded)
		std::string getSectionText(DocPos start, DocPos end) const;
		inline std::string getSectionText(DocSelection selection) const { return getSectionText(selection.start, selection.end); }
		inline std::string getLineText(size_t line) const { return getSectionText(DocPos(line, 0), DocPos(line, getLineSize(line))); }
		std::vector<ImWchar> getLineCodePoints(size_t line) const;
		ImWchar getCodePoint(DocPos location) const;

		// iterate through glyphs between two positions
		void iterateGlyphs(DocPos start, DocPos end, std::function<void(Glyph& glyph)> callback);

		// get line or color state
		inline size_t getLineSize(size_t line) const { return at(line).size(); }
		inline LineState getLineState(size_t line) const { return at(line).state; }
		std::vector<Color> getLineColors(size_t line) const;
		Color getColor(DocPos location) const;

		// see if document is empty
		inline bool isEmpty() const { return size() == 1 && at(0).size() == 0; }

		// coordinate operations in context of document
		DocPos getLeft(DocPos from, bool fast=false) const;
		DocPos getRight(DocPos from, bool fast=false) const;
		inline DocPos getTop() const { return DocPos(0, 0); }
		inline DocPos getBottom() const { return DocPos(size() - 1, getLineSize(size() - 1)); }
		inline DocPos getStartOfLine(DocPos from) const { return DocPos(from.line, 0); }
		inline DocPos getEndOfLine(DocPos from) const { return DocPos(from.line, getLineSize(from.line)); }
		inline DocPos getNextLine(DocPos from) const { return getRight(getEndOfLine(from)); }

		// search in document
		DocPos findWordStart(DocPos from) const;
		DocPos findWordEnd(DocPos from) const;
		bool findText(DocPos from, const std::string_view& text, bool caseSensitive, bool wholeWord, DocPos& start, DocPos& end) const;

		// see if document was updated this frame
		inline bool isUpdated() const { return updated; }
		inline void resetUpdated() { updated = false; }

		// set word codepoint validator callback
		inline void setWordCodePointValidator(std::function<bool(ImWchar codepoint)> callback) { wordCodePointValidator = std::move(callback); }

		// line-based callbacks
		inline void setInsertor(std::function<void*(size_t line)> callback) { insertor = std::move(callback); }
		inline bool hasInsertor() const { return insertor != nullptr; }

		inline void setDeletor(std::function<void(size_t line, void* data)> callback) { deletor = std::move(callback); }
		inline bool hasDeletor() const { return deletor != nullptr; }

		// access line user data
		void setUserData(size_t line, void* data);
		void* getUserData(size_t line) const;
		void iterateUserData(std::function<void(size_t line, void* data)> callback) const;

		// iterate through document to find specified tokens
		void iterateTokens(std::function<void(const std::string& identifier)> callback, Color color) const;

		// utility functions
		bool isWord(ImWchar codepoint) const;
		bool isWordStart(DocPos pos) const;
		bool isWordEnd(DocPos pos) const;
		bool isWholeWord(DocPos start, DocPos end) const;
		DocSelection getWholeWord(DocPos pos) const;
		DocSelection getGlyphRangeByCategory(DocPos pos) const;
		std::string getTextByLanguageToken(DocPos pos, Color color) const;
		std::string getQualifiedIdentifier(DocPos pos) const;
		inline bool isStartOfLine(DocPos from) const { return from.index == 0; }
		inline bool isEndOfLine(DocPos from) const { return from.index == at(from.line).size(); }
		inline bool isLastLine(size_t line) const { return line == size() - 1; }
		DocPos findPreviousNonWhiteSpace(DocPos from) const;
		DocPos findNextNonWhiteSpace(DocPos from) const;
		DocPos findEndOfToken(DocPos from, Color color) const;
		inline bool isValidPos(DocPos pos) const { return pos.line < size() && pos.index <= at(pos.line).size(); }
		DocPos normalizePos(DocPos pos) const;
		inline size_t normalizeLine(size_t line) const { return line >= size() ? size() - 1 : line; }

	private:
		bool updated = false;

		std::function<bool(ImWchar)> wordCodePointValidator;
		std::function<void*(size_t)> insertor;
		std::function<void(size_t, void*)> deletor;

		void appendLine();
		void insertLine(size_t offset);
		void deleteLines(size_t start, size_t end);
		void clearDocument();
		void updateIndents(const Config& config, size_t start, size_t end);
		size_t getSpacesToTab(const Config& config, const Line& line, size_t index);
	} document;

	// a single cursor
	class Cursor {
	public:
		// constructors
		Cursor() = default;
		Cursor(DocPos position) : start(position), end(position) {}
		Cursor(DocPos start, DocPos end) : start(start), end(end) {}

		// update the cursor
		inline void update(DocPos position) { end = position; updated = true; }
		inline void update(DocPos s, DocPos e) { start = s; end = e; updated = true; }
		inline void update(DocPos position, bool keep) { if (keep) update(position); else update(position, position); updated = true; }

		// grow the cursor either to the left or the right
		void grow(DocPos position);

		// adjust cursor for insert/delete operations
		// (these functions assume that insert or delete points are before the cursor)
		void adjustForInsert(DocPos insertStart, DocPos insertEnd);
		void adjustForDelete(DocPos deleteStart, DocPos deleteEnd);

		// ensure cursor is not on hidden line
		void ensureNotHidden(const Document& document);

		// access cursor properties
		inline DocPos getInteractiveStart() const { return start; }
		inline DocPos getInteractiveEnd() const { return end; }
		inline DocPos getSelectionStart() const { return start < end ? start : end; }
		inline DocPos getSelectionEnd() const { return start > end ? start : end; }
		inline bool hasSelection() const { return start != end; }

		inline void resetToStart() { update(getSelectionStart(), getSelectionStart()); }
		inline void resetToEnd() { update(getSelectionEnd(), getSelectionEnd()); }

		inline void setMain(bool value) { main = value; }
		inline bool isMain() const { return main; }

		inline void setCurrent(bool value) { current = value; }
		inline bool isCurrent() const { return current; }

		inline void setUpdated(bool value) { updated = value; }
		inline bool isUpdated() const { return updated; }

		inline void setPreferredColumn(size_t column) { preferredColumn = column; }
		inline size_t getPreferredColumn() const { return preferredColumn; }

	private:
		// properties
		DocPos start;
		DocPos end;
		bool main = false;
		bool current = true;
		bool updated = true;

		// only used during up/down keyboard navigation
		size_t preferredColumn = 0;
	};

	// overlay to track the current list of cursors
	class Cursors : public std::vector<Cursor> {
	public:
		// constructor
		Cursors() { clearAll(); }

		// reset the cursors
		void reset();

		// erase all cursors and specify a new one
		inline void setCursor(DocPos position) { setCursor(position, position); }
		void setCursor(DocPos start, DocPos end);

		// add a cursor to the list
		inline void addCursor(DocPos c) { addCursor(c, c); }
		void addCursor(DocPos cursorStart, DocPos cursorEnd);

		// update the current cursor (the one added last)
		inline void updateCurrentCursor(DocPos position) { at(current).update(position); }
		inline void updateCurrentCursor(DocPos start, DocPos end) { at(current).update(start, end); }
		inline void updateCurrentCursor(DocPos position, bool keep) { at(current).update(position, keep); }

		// grow the current cursor either to the left or the right
		inline void growCurrentCursor(DocPos position) { at(current).grow(position); }

		// check cursor status
		inline bool hasMultiple() const { return size() > 1; }
		bool anyHasSelection() const;
		bool allHaveSelection() const;
		inline bool cursorHasSelection(size_t cursor) const { return cursor < size() ? at(cursor).hasSelection() : false; }
		inline bool mainCursorHasSelection() const { return at(main).hasSelection(); }
		inline bool currentCursorHasSelection() const { return at(current).hasSelection(); }
		inline bool mainHasUpdate() const { return at(main).isUpdated(); }
		bool anyHasUpdate() const;

		// clear the selections and create the default cursor
		void clearAll();

		// clear all additional cursors
		void clearAdditional(bool reset=false);

		// clear all updated flags
		void clearUpdated();

		// get main/current cursor
		inline Cursor& getMain() { return at(main); }
		inline size_t getMainIndex() const { return main; }
		inline Cursor& getCurrent() { return at(current); }
		inline size_t getCurrentIndex() const { return current; }
		inline iterator getMainAsIterator() { return begin() + static_cast<Iterator::difference_type>(main); }
		inline iterator getCurrentAsIterator() { return begin() + static_cast<Iterator::difference_type>(current); }

		// update cursors
		void update(const Document& document);

		// adjust cursors for insert/delete operations
		void adjustForInsert(iterator start, DocPos insertStart, DocPos insertEnd, bool includeCurrent=false);
		void adjustForDelete(iterator start, DocPos deleteStart, DocPos deleteEnd, bool includeCurrent=false);

	private:
		size_t main = 0;
		size_t current = 0;
	} cursors;

	// single action to be performed on the document as part of a larger transaction
	struct Action {
		// action types
		enum class Type : char {
			insertText,
			deleteText
		};

		// constructors
		Action() = default;
		Action(Type type, DocPos start, DocPos end, const std::string_view& text) : type(type), start(start), end(end), text(text) {}

		// properties
		Type type;
		DocPos start;
		DocPos end;
		std::string text;
	};

	// a collection of actions for a complete transaction
	class Transaction : public std::vector<Action> {
	public:
		// access state before/after transactions
		inline void setBeforeState(const Cursors& cursors) { before = cursors; }
		inline const Cursors& getBeforeState() const { return before; }
		inline void setAfterState(const Cursors& cursors) { after = cursors; }
		inline const Cursors& getAfterState() const { return after; }

		// add actions by type
		void addInsert(DocPos start, DocPos end, std::string_view text) { emplace_back(Action::Type::insertText, start, end, text); };
		void addDelete(DocPos start, DocPos end, std::string_view text) { emplace_back(Action::Type::deleteText, start, end, text); };

	private:
		// properties
		Cursors before;
		Cursors after;
	};

	// overlay for managing the transaction list to support do/undo/redo
	class Transactions : public std::vector<std::shared_ptr<Transaction>> {
	public:
		// reset the transactions
		void reset();

		// create a new transaction
		static inline std::shared_ptr<Transaction> create() { return std::make_shared<Transaction>(); }

		// add a transaction to the list and make it undoable
		void add(const std::shared_ptr<Transaction>& transaction);

		// undo the last transaction
		void undo(const Config& config, Document& document, Cursors& cursors);

		// redo the last undone transaction;
		void redo(const Config& config, Document& document, Cursors& cursors);

		// get status information
		inline size_t getUndoIndex() const { return undoIndex; }
		inline bool canUndo() const { return undoIndex > 0; }
		inline bool canRedo() const { return undoIndex < size(); }
		inline size_t getVersion() const { return version; }

		void startAggregation(const Cursors& cursors);
		void endAggregation();
		void cancelAggregation();
		inline bool isAggregating() const { return aggregating; }

		// set transaction callback
		inline void setCallback(std::function<void(const Changes&)> cb) { callback = std::move(cb); }
		inline bool hasCallback() const { return callback != nullptr; }

	private:
		size_t undoIndex = 0;
		size_t version = 0;
		bool aggregating = false;
		size_t aggregationIndex;
		Cursors aggregationBefore;
		std::function<void(Changes&)> callback;
	} transactions;

	// overlay to colorizer text (based on language tokenizing)
	class Colorizer {
	public:
		// update state (if required)
		bool update(const Config& config, Document& document);

	private:
		// update color in a single line
		LineState updateLine(Line& line);

		// see if string matches part of line
		static bool matches(Line::iterator start, Line::iterator end, const std::string_view& text);

		// set color for specified range of glyphs
		static inline void setColor(Line::iterator start, Line::iterator end, Color color) {
			while (start < end) {
				start->blockMarker = 0;
				(start++)->color = color;
			}
		}

		// current state
		const Language* language = nullptr;
	} colorizer;

	// overlay to manage details about bracketed text
	struct BracketPair {
		BracketPair(ImWchar startChar, DocPos start, ImWchar endChar, DocPos end, size_t level, size_t previousPair) :
			startChar(startChar), start(start), endChar(endChar), end(end), level(level), previousPair(previousPair) {}

		ImWchar startChar;
		DocPos start;
		ImWchar endChar;
		DocPos end;
		size_t level;
		size_t previousPair;

		inline bool isAfter(DocPos location) const { return start > location; }
		inline bool isAround(DocPos location) const { return start < location && end >= location; }

		inline bool operator ==(const BracketPair& rhs) const { return start == rhs.start && end == rhs.end; }
	};

	// overlay for matching brackets
	class Bracketeer : public std::vector<BracketPair> {
	public:
		// update state (if required)
		void update(const Config& config, Document& document);

		// find relevant brackets
		const_iterator getEnclosingBrackets(DocPos location) const;
		const_iterator getEnclosingBrackets(DocPos first, DocPos last) const;
		const_iterator getInnerBrackets(DocPos first, DocPos last) const;

		// see if bracketeer was updated this frame
		inline bool isUpdated() const { return updated; }
		inline void resetUpdated() { updated = false; }

		// utility functions
		static inline bool isBracketCandidate(const Glyph& glyph) {
			return glyph.color == Color::punctuation ||
				glyph.color == Color::matchingBracketLevel1 ||
				glyph.color == Color::matchingBracketLevel2 ||
				glyph.color == Color::matchingBracketLevel3 ||
				glyph.color == Color::matchingBracketError;
		}

	private:
		// properties
		bool showMatchingBrackets = false;
		bool showCodeBlockLines = false;
		bool lineFolding = true;
		const Language* language = nullptr;
		bool updated = false;
	} bracketeer;

	// overlay for non-bracket code blocks
	struct Block {
		Block(uint8_t type, DocPos start, DocPos end, size_t level) : type(type), start(start), end(end), level(level) {}

		uint8_t type; // zero is indentation block, other values are directive or keyword based blocks
		DocPos start;
		DocPos end;
		size_t level;

		inline bool isAfter(DocPos location) const { return start > location; }
		inline bool isAround(DocPos location) const { return start < location && end >= location; }

		inline bool operator ==(const Block& rhs) const { return type == rhs.type && start == rhs.start && end == rhs.end; }
	};

	struct CodeBlocks : public std::vector<Block> {
		// update state (if required)
		void update(const Config& config, const Document& document);

		// find relevant blocks
		const_iterator getEnclosingBlock(DocPos location) const;
		const_iterator getEnclosingBlock(DocPos first, DocPos last) const;
		const_iterator getInnerBlock(DocPos first, DocPos last) const;

		// see if blocks were updated this frame
		inline bool isUpdated() const { return updated; }
		inline void resetUpdated() { updated = false; }

	private:
		// properties
		bool showCodeBlockLines = false;
		bool lineFolding = true;
		const Language* language = nullptr;
		bool updated = false;

		// utility functions
		void processIndentBasedBlocks(const Document& document);
		void processKeywordBasedBlocks(const Document& document);
		void processPreprocessorBlocks(const Document& document);
	} codeBlocks;

	// captured a single line fold opportunity
	struct Fold {
		Fold() = default;
		Fold(size_t start, size_t end) : start(start), end(end) {}
		size_t start;
		size_t end;
	};

	// overlay for managing line folding
	class LineFold : public std::vector<Fold> {
	public:
		// update state (if required)
		bool update(const Config& config, Document& document, const Bracketeer& bracketeer, const CodeBlocks& codeBlocks);

		// (un)fold line
		void foldAroundLine(Document& document, size_t line);
		void unfoldAroundLine(Document& document, size_t line);
		void toggleAtLine(Document& document, size_t line);
		void unfoldAll(Document& document);

		static inline bool isFoldable(const Document& document, size_t line) { return document[line].foldingState == FoldingState::foldable; }
		static inline bool isFolded(const Document& document, size_t line) { return document[line].foldingState == FoldingState::folded; }
		static inline bool isVisible(const Document& document, size_t line) { return document[line].foldingState == FoldingState::visible; }
		static inline bool isHidden(const Document& document, size_t line) { return document[line].foldingState == FoldingState::hidden; }

		// see if line folding was updated this frame
		inline bool isUpdated() const { return updated; }
		inline void resetUpdated() { updated = false; }

	private:
		// properties
		bool lineFolding = false;
		const Language* language = nullptr;
		bool updated = false;
		bool forceUpdate = true;

		// utility functions
		void processBrackets(const Document& document, const Bracketeer& bracketeer);
		void processCodeBlocks(const Document& document, const CodeBlocks& codeBlocks);
		void processComments(const Document& document);
		void processSections(const Document& document);

		DocPos findPrevious(const Document& document, DocPos from) const;
		DocPos findNext(const Document& document, DocPos from) const;
	} lineFold;

	// break lines when word wrap is active
	struct LineBreak {
		// classify glyphs on a line by applying line breaking rule
		void classify(Line& line);

		// configuration
		LineBreakConfig config;
		bool updateSets = true;
		std::unordered_set<ImWchar> breakAfter;
		std::unordered_set<ImWchar> breakBefore;
		static void updateSet(std::unordered_set<ImWchar>& set, std::string_view text);
	};

	// class representing a single visible row
	struct Row {
		Row() = default;
		Row(size_t line, size_t section, size_t columns) : line(line), section(section), columns(columns) {}
		size_t line;
		size_t section;
		size_t columns;
	};

	// overlay for mapping a logical document structure to a visual layout
	class TypeSetter : public std::vector<Row> {
	public:
		// update state (if required)
		bool update(const Config& config, Document& document, const LineFold& lineFold);

		// convert coordinates
		VisPos docPos2VisPos(const Document& document, DocPos pos) const;
		DocPos visPos2DocPos(const Document& document, VisPos pos) const;
		void screenPos2DocPos(const Document& document, ImVec2 screenPos, DocPos& glyphPos, DocPos& cursorPos) const;

		// normalize and validate positions
		size_t normalizeRow(size_t row) const;
		VisPos normalizePos(VisPos pos) const;
		inline bool isValidPos(VisPos pos) const { return pos.row < totalRows && pos.column < at(pos.row).columns; }

		// see if position is over text
		bool isVisPosOverGlyph(VisPos pos) const;

		// get information
		inline size_t getRowCount() const { return totalRows; }
		inline size_t getColumnCount() const { return totalColumns; }

		// set line break configuration
		inline void setLineBreakConfig(LineBreakConfig& lineBreakConfig) {
			lineBreak.config = lineBreakConfig;
			lineBreak.updateSets = true;
		}

		// see if type setter was updated this frame
		inline bool isUpdated() const { return updated; }
		inline void resetUpdated() { updated = false; }

	private:
		// update layout of specified line
		void updateLine(Line& line);

		// wrap line and count number of visible rows
		void wrapLine(Line& line);

		// current state
		size_t tabSize = 0;
		bool wordWrap = false;
		size_t wordWrapColumns = 0;
		bool updated = false;

		size_t totalRows = 0;
		size_t totalColumns = 0;

		// support for line break calculations
		LineBreak lineBreak;
	} typeSetter;

	// overlay with layout details for a full minimap
	struct MiniMap {
		// update state (if required)
		bool update(const Config& config, const Document& document, const TypeSetter& typeSetter);

		// properties
		struct Section {
			Section(size_t start, size_t end, Color color) : start(start), end(end), color(color) {}
			size_t start;
			size_t end;
			Color color;
		};

		struct Row {
			std::vector<Section> sections;
			ImU32 color = 0;
		};

		std::vector<Row> rows;
		bool showMiniMap = false;

		// support functions
		void processLine(const Line& line, size_t index, size_t column, size_t endColumn);
	} miniMap;

	// list of text markers
	struct Marker {
		Marker(ImU32 lineNumberColor, ImU32 textColor, const std::string_view& lineNumberTooltip, const std::string_view& textTooltip) :
			lineNumberColor(lineNumberColor), textColor(textColor), lineNumberTooltip(lineNumberTooltip), textTooltip(textTooltip) {}

		ImU32 lineNumberColor;
		ImU32 textColor;
		std::string lineNumberTooltip;
		std::string textTooltip;
	};

	using Markers = std::vector<Marker>;
	Markers markers;

	// list of squiggles
	struct Squiggle {
		Squiggle(size_t type, ImU32 color, const std::string_view& tooltip, SquiggleStyle style) : type(type), color(color), tooltip(tooltip), style(style) {}
		size_t type;
		ImU32 color;
		std::string tooltip;
		SquiggleStyle style;
	};

	using Squiggles = std::vector<Squiggle>;
	Squiggles squiggles;

	// autocomplete support
	class AutoComplete {
	public:
		// set the autocomplete configuration
		void setConfig(const AutoCompleteConfig* config);

		// request autocomplete mode based on triggers (and if allowed by current state)
		// return value indicates whether autocomplete was initiated
		bool startOnShortcut(Cursors& cursors);
		bool startOnCodePoint(Cursors& cursors, ImWchar codepoint);

		// cancel autocomplete mode (if required)
		void cancel();

		// update autocomplete state and render (if required)
		bool render(Document& document, Cursors& cursors, TypeSetter& typesetter, const Language* language, float textOffset, ImVec2 glyphSize);

		// specify a new set of suggestions (labels are optional)
		void setSuggestions(const std::vector<std::string>& suggestions, const std::vector<std::string>& labels);

		// get information
		inline bool isConfigured() const { return configured; }
		inline bool isActive() const { return active; }
		inline bool hasSuggestions() const { return state.suggestions.size() > 0 || state.suggestionsPromise; }
		static bool isSpecialKeyPressed();
		bool isTriggerCodePoint(ImWchar codepoint) const;
		DocPos getReplacementStart() const;
		DocPos getReplacementEnd(const Document& document) const;
		inline std::string getReplacement() { return currentSelection < state.suggestions.size() ? state.suggestions[currentSelection] : ""; }

	private:
		// properties
		bool configured = false;
		bool active = false;
		bool requestActivation = false;
		bool requestDeactivation = false;
		DocPos currentLocation;
		DocPos startLocation;
		std::chrono::system_clock::time_point activationTime;
		AutoCompleteConfig configuration;
		AutoCompleteState state;
		bool triggeredManually = false;
		size_t currentSelection = 0;
		std::vector<ImWchar> triggerCodepoints;
		std::vector<ImWchar> wordCodepoints;

		// support functions
		void start(Cursors& cursors);
		void updateState(Document& document, const Language* language);
		void refreshSuggestions();
		bool isWord(ImWchar codepoint) const;
		DocPos findStart(const Document& document, DocPos from) const;
		DocPos findEnd(const Document& document, DocPos from) const;
	} autocomplete;

	// reset the editor's state
	void reset();

	// render (parts of) the text editor
	bool render(const char* title, const ImVec2& size, ImGuiChildFlags childFlags, ImGuiWindowFlags windowFlags);
	void renderCurrentLineHighlight();
	void renderActiveBracketBackground();
	void renderSelections();
	void renderTextMarkers();
	void renderCodeBlockLines();
	void renderSquiggles();
	void renderText();
	void renderCursorCarets();
	void renderLineNumberMarkers();
	void renderLineNumbers();
	void renderDecorations();
	void renderFoldIndicators();
	void renderMiniMap();
	void renderScrollbarMiniMap();
	void renderPanScrollIndicator();
	void renderFindReplace();
	void renderPopups();

	// update editor state after changes caused by API calls or user interactions
	bool updateState();

	// keyboard and mouse interactions
	void handleKeyboardInputs();
	void handleMouseInteractions();

	// perform predefined function
	void performFunction(Function function, ImGuiKeyChord keychord);

	// check visibility of a document position
	bool isDocPosVisible(DocPos pos) const;

	// coordinate validation
	inline bool isValidPos(DocPos pos) const { return document.isValidPos(pos); }
	inline bool isValidPos(VisPos pos) const { return typeSetter.isValidPos(pos); }

	// coordinate normalization
	inline size_t normalizeLine(size_t line) const { return document.normalizeLine(line); }
	inline DocPos normalizePos(DocPos pos) const { return document.normalizePos(pos); }
	inline size_t normalizeRow(size_t row) const { return typeSetter.normalizeRow(row); }
	inline VisPos normalizePos(VisPos pos) const { return typeSetter.normalizePos(pos); }

	// coordinate transformation
	inline VisPos docPos2VisPos(DocPos pos) const { return typeSetter.docPos2VisPos(document, pos); }
	inline DocPos visPos2DocPos(VisPos pos) const { return typeSetter.visPos2DocPos(document, pos); }
	inline ImVec2 visPos2ScreenPos(VisPos pos) const { return ImVec2(cursorScreenPos.x + textLeftOffset + pos.column * glyphSize.x, cursorScreenPos.y + pos.row * glyphSize.y); }

	// adjust document positions for insert and delete operations
	static DocPos adjustPosForInsert(DocPos pos, const std::string_view& text);
	static DocPos adjustPosForInsert(DocPos pos, DocPos start, DocPos end);
	static DocPos adjustPosForDelete(DocPos pos, DocPos start, DocPos end);

	// manipulate selections/cursors
	void selectAll();
	void selectLine(size_t line);
	void selectLines(size_t startLine, size_t endLine);
	void selectRegion(DocPos start, DocPos end);
	void selectToBrackets(bool includeBrackets);
	void growSelections();
	void shrinkSelections();
	void selectColumn(ImVec2 mousePos);

	// clipboard actions
	void cut();
	void copy() const;
	void paste();
	void undo();
	void redo();

	// autocomplete support
	void triggerAutoComplete();

	// access cursor locations
	DocPos getCursorPosition(size_t cursor) const;
	DocSelection getCursorSelection(size_t cursor) const;

	// get information at mouse position (e.g. from ImGui::GetMousePos())
	bool isMousePosOverGlyph(const ImVec2& mousePos) const;
	bool isMousePosOverTextArea(const ImVec2& mousePos) const;
	DocPos getDocPosAtMousePos(const ImVec2& mousePos) const;
	std::string getWordAtMousePos(const ImVec2& mousePos) const;

	// scrolling support
	void setCursor(DocPos pos);
	void scrollToLine(size_t line, Scroll alignment, float fraction=0.0f);
	void preserveScrolling();
	void handlePossibleScrolling();
	void makeCursorVisible();
	void resetScrolling();

	// find/replace support
	void selectFirstOccurrenceOf(const std::string_view& text, bool caseSensitive, bool wholeWord);
	void selectNextOccurrenceOf(const std::string_view& text, bool caseSensitive, bool wholeWord);
	void selectAllOccurrencesOf(const std::string_view& text, bool caseSensitive, bool wholeWord);
	void addNextOccurrence(bool wholeWord);
	void selectAllOccurrences(bool wholeWord);

	void replaceTextInCurrentCursor(const std::string_view& text);
	void replaceTextInAllCursors(const std::string_view& text);
	void replaceSectionText(const DocPos& start, const DocPos& end, const std::string_view& text);
	void insertSectionText(DocPos pos, const std::string_view& text);
	void applyChanges(const Changes& changes, std::optional<DocPos> cursor=std::nullopt);

	void openFindReplace();
	void closeFindReplace();
	void find();
	void findNext();
	void findAll();
	void replace();
	void replaceAll();

	// marker support
	void addMarker(size_t line, ImU32 lineNumberColor, ImU32 textColor, const std::string_view& lineNumberTooltip, const std::string_view& textTooltip);
	void clearMarkers();
	void compressMarkers();

	// squiggle support
	void addSquiggle(DocPos start, DocPos end, size_t type, ImU32 color, const std::string_view& tooltip, SquiggleStyle style);
	void clearSquiggles(size_t type);
	void clearSquiggles(DocPos start, DocPos end);
	void clearSquiggles();
	void compressSquiggles();

	// cursor/selection functions
	void moveUp(size_t rows, bool select);
	void moveDown(size_t rows, bool select);
	void moveLeft(bool select, bool fast);
	void moveRight(bool select, bool fast);
	inline void moveToTop(bool select) { moveTo(document.getTop(), select); }
	inline void moveToBottom(bool select) { moveTo(document.getBottom(), select); }
	inline void moveToStartOfLine(bool select) { moveTo(document.getStartOfLine(cursors.getCurrent().getInteractiveEnd()), select); }
	inline void moveToEndOfLine(bool select) { moveTo(document.getEndOfLine(cursors.getCurrent().getInteractiveEnd()), select); }
	void moveTo(DocPos pos, bool select);

	// helper functions
	DocPos getVisibleLeft(DocPos from, bool fast=false) const;
	DocPos getVisibleRight(DocPos from, bool fast=false) const;
	DocPos getLeftBeforeHiddenLines(DocPos pos) const;
	DocPos getRightAfterHiddenLines(DocPos pos) const;

	// add/delete characters
	void handleCharacter(ImWchar codepoint);
	void handleBackspace(bool wordMode);
	void handleDelete(bool wordMode);

	// handle special keys
	void handleTab();
	void handleEscape();

	// add/delete lines
	void removeSelectedLines();
	void insertLineAbove();
	void insertLineBelow();

	// transform selected lines
	void indentLines();
	void deindentLines();
	void moveUpLines();
	void moveDownLines();
	void toggleComments();

	// transform selections (filter function should accept and return UTF-8 encoded strings)
	void filterSelections(std::function<std::string(std::string_view)> filter);
	void selectionToLowerCase();
	void selectionToUpperCase();

	// transform entire document (filter function should accept and return UTF-8 encoded strings)
	void stripTrailingWhitespaces();
	void filterLines(std::function<std::string(std::string_view)> filter);
	void tabsToSpaces();
	void spacesToTabs();

	// transaction functions
	// note that strings must be UTF-8 encoded
	std::shared_ptr<Transaction> startTransaction(bool cancelsAutoComplete=true);
	bool endTransaction(const std::shared_ptr<Transaction>& transaction);

	void insertTextIntoAllCursors(const std::shared_ptr<Transaction>& transaction, const std::string_view& text);
	void deleteTextFromAllCursors(const std::shared_ptr<Transaction>& transaction);
	void autoIndentAllCursors(const std::shared_ptr<Transaction>& transaction);
	DocPos insertText(const std::shared_ptr<Transaction>& transaction, DocPos start, const std::string_view& text);
	void deleteText(const std::shared_ptr<Transaction>& transaction, DocPos start, DocPos end);

	// folding support
	inline bool isLineFoldable(size_t line) const { return lineFold.isFoldable(document, line); }
	inline bool isLineFolded(size_t line) const { return lineFold.isFolded(document, line); }
	inline bool isLineVisible(size_t line) const { return lineFold.isVisible(document, line); }
	inline bool isLineHidden(size_t line) const { return lineFold.isHidden(document, line); }

	inline void resetCursorAnimationTimer() { cursorAnimationTimer = -0.3f; }

	// invalid index (used internally to mark size_t type indices as invalid)
	static constexpr size_t invalidIndex = std::numeric_limits<size_t>::max();

	// rendering context
	bool firstFrame = true;
	float cursorWidth;
	ImVec2 cursorScreenPos;
	ImVec2 visibleSize;
	ImDrawList* drawList;

	ImFont* font;
	float fontSize;
	float fontScaleDpi;
	ImVec2 glyphSize;

	float foldIndicatorLeftOffset;
	float foldIndicatorRightOffset;
	float lineNumberLeftOffset;
	float lineNumberRightOffset;
	float decorationOffset;
	float textLeftOffset;
	float textRightOffset;
	float miniMapOffset;

	ImVec2 textSize;
	ImVec2 totalSize;
	size_t firstVisibleRow = 0;
	size_t lastVisibleRow = 0;
	size_t firstVisibleColumn = 0;
	size_t lastVisibleColumn = 0;

	float miniMapWidth;
	size_t firstMiniMapRow;
	size_t lastMiniMapRow;
	bool miniMapIsScrollbar = false;
	float miniMapScrollStart;
	float miniMapScrollY;

	float miniMapRowHeight;
	float miniMapColumnHeight;
	float miniMapColumnWidth;
	static constexpr float miniMapAlpha = 0.45f;
	static constexpr float miniMapViewPortAlpha = 0.15f;
	static constexpr float miniMapViewPortActiveAlpha = 0.3f;

	float cursorAnimationTimer = -0.3f;
	size_t scrollToLineNumber = invalidIndex;
	Scroll scrollToAlignment = Scroll::alignMiddle;
	float scrollToFraction = 0.0f;
	DocPos scrollToDocPos{invalidIndex, 0};
	float smoothScrollTargetY = -1.0f;
	float smoothScrollTime = 0.0f;
	static constexpr float smoothScrollDuration = 0.3f;
	bool oldLineFolding = false;
	bool oldWordWrap = false;
	size_t oldWordWrapColumns = 0;
	bool resetDearImGuiScrolling = false;

	size_t decoratorWidth = 0;
	std::function<void(Decorator&)> decoratorCallback;

	std::function<void(const CustomCaret&)> customCaretCallback;
	std::function<void(const CustomLineNumber&)> customLineNumberCallback;

	std::function<void(PopupData& data)> lineNumberContextMenuCallback;
	std::function<void(PopupData& data)> textContextMenuCallback;
	std::function<void(PopupData& data)> textHoverCallback;
	ImVec2 popupWindowPos;
	DocPos popupDocPos;

	// custom key mapping support
	KeyMappings keyMappings;
	std::function<void(ImGuiKeyChord)> customFunctionCallback;

	// find and replace context
	std::string findButtonLabel = "Find";
	std::string findAllButtonLabel = "Find All";
	std::string replaceButtonLabel = "Replace";
	std::string replaceAllButtonLabel = "Replace All";
	std::string findCapsButtonLabel = "Aa";
	std::string findWholeWordButtonLabel = "[]";
	std::string findCloseButtonLabel = "x";

	bool findReplaceVisible = false;
	bool focusOnEditor = false;
	bool focusOnFind = false;
	bool findCancelledAutoComplete = false;
	std::string findText;
	std::string replaceText;
	bool caseSensitiveFind = false;
	bool wholeWordFind = false;

	// interaction context
	bool navigatingVertically = false;
	float lastClickTime = -1.0f;
	ImWchar completePairCloser = 0;
	DocPos completePairLocation;
	bool panning = false;
	bool scrolling = false;
	ImVec2 scrollStart;
	bool selectingText = false;
	bool selectingColumn = false;
	bool deletesHappened = false;
	float lineFoldAlpha = 0.0f;
	static constexpr float lineFoldAlphaDuration = 0.6f;
	std::function<void()> delayedChangeCallback;
	std::chrono::milliseconds delayedChangeDelay;
	std::chrono::system_clock::time_point delayedChangeReportTime;
	bool delayedChangeDetected = false;
	std::function<void()> languageChangedCallback;

	// buildin language support
	struct LanguageRegistration {
		std::string name;
		std::function<Language*()> creator;
		std::vector<std::string> extensions;
	};

	static inline std::vector<LanguageRegistration> builtinLanguages;
	static inline std::unordered_map<std::string, size_t> builtinLanguageNameIndex;
	static inline std::unordered_map<std::string, size_t> builtinLanguageExtensionIndex;
	static inline std::vector<std::string> builtinLanguageNames;
	static inline bool languagesRegistered = false;

	// color palette support
	void updatePalettes();
	static Palette defaultPalette;
	Palette paletteBase;
	Palette palette;
	Palette miniMapPalette;
	float paletteAlpha;
};
