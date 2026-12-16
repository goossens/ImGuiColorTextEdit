//	TextEditor - A syntax highlighting text editor for ImGui
//	Copyright (c) 2024-2026 Johan A. Goossens. All rights reserved.
//
//	This work is licensed under the terms of the MIT license.
//	For a copy, see <https://opensource.org/licenses/MIT>.


//
//	Include files
//

#include <exception>
#include <iostream>
#include <filesystem>
#include <functional>
#include <format>
#include <fstream>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifdef APIENTRY
#undef APIENTRY
#endif
#include <shlobj.h>
#include <windows.h>
#else
#include <cstdlib>
#endif

#include "imgui.h"
#include "imgui_internal.h"

#include "FileSelector.h"
#include "Toastr.h"

#include "editor.h"


//
//	Constants
//

#if __APPLE__
#define SHORTCUT "Cmd-"
#else
#define SHORTCUT "Ctrl-"
#endif

static const char* demo = R"(// Demo C++ Code

#include <iostream>
#include <random>
#include <vector>

int main(int, char**) {
	std::random_device rd;
	std::mt19937 gen(rd());
	std::uniform_int_distribution<> distrib(0, 1000);
	std::vector<int> numbers;

	for (auto i = 0; i < 100; i++) {
		numbers.emplace_back(distrib(gen));
	}

	for (auto n : numbers) {
		std::cout << n << std::endl;
	}

	return 0;
}
)";


//
//	Rainbow (dummy language)
//

struct Rainbow {
	static TextEditor::Iterator tokenize(TextEditor::Iterator start, TextEditor::Iterator, TextEditor::Color& color) {
		static size_t offset = static_cast<size_t>(TextEditor::Color::customColor1);
		static size_t token = 0;
		static size_t index = 0;

		color = static_cast<TextEditor::Color>(offset + token);

		if (++index == 2) {
			index = 0;

			if (++token == 9) {
				token = 0;
			}
		}

		return ++start;
	}

	static TextEditor::Language* getDefinition() {
		static bool initialized = false;
		static TextEditor::Language language;

		if (!initialized) {
			language.customTokenizer = tokenize;
			initialized = true;
		}

		return &language;
	}
};


//
//	getDocumentDirectory
//

static std::filesystem::path getDocumentDirectory() {
#ifdef _WIN32
	PWSTR buffer;

	if (SHGetKnownFolderPath(FOLDERID_Documents, 0, NULL, &buffer) == S_OK) {
		std::filesystem::path path(buffer);
		CoTaskMemFree(buffer);
		return path;
	}

#else
	const char* home = std::getenv("HOME");

	if (home) {
		auto path = std::filesystem::path(home) / "Documents";

		if (std::filesystem::exists(path)) {
			return std::filesystem::path(home) / "Documents";
		}
	}

#endif

	return std::filesystem::current_path();
}


//
//	Editor::Editor
//

Editor::Editor() {
	// setup text editor with demo text
	originalText = demo;
	editor.SetText(demo);
	editor.SetLineSpacing(1.25f);
	version = editor.GetUndoIndex();
	filename = "untitled.cpp";

	setLanguageByName("C++");

	editor.RegisterLanguage("Rainbow", Rainbow::getDefinition, {".rainbow"});
	editor.SetLineFoldingEnabled(true);
	editor.SetLineFoldingAutoHideEnabled(true);
	editor.SetShowMiniMapEnabled(true);
	editor.SetFocus();

	// configure line breaker
	lineBreakConfig.lb2 = false;
	lineBreakConfig.lb3 = false;
	lineBreakConfig.lb4 = false;
	lineBreakConfig.lb5 = false;
	lineBreakConfig.lb6 = false;
	lineBreakConfig.lb13 = false;
	lineBreakConfig.lb14 = false;
	lineBreakConfig.lb15d = false;
	lineBreakConfig.lb19a = false;
	lineBreakConfig.lb21a = false;
	lineBreakConfig.lb21b = false;
	lineBreakConfig.lb26 = false;
	lineBreakConfig.lb27 = false;
	lineBreakConfig.lb28a = false;
	lineBreakConfig.lb29 = false;
	lineBreakConfig.lb30 = false;
	lineBreakConfig.lb30a = false;
	lineBreakConfig.lb30b = false;

	try {
		std::filesystem::current_path(getDocumentDirectory());

	} catch (std::exception&) {
	}
}


//
//	Editor::newFile
//

void Editor::newFile() {
	if (isDirty()) {
		showConfirmClose([this]() {
			originalText.clear();
			editor.SetText("");
			version = editor.GetUndoIndex();
			filename = "untitled";
			setLanguage(nullptr);
		});

	} else {
		if (lsp.IsRunning()) {
			lsp.CloseDocument(filename);
		}

		originalText.clear();
		editor.SetText("");
		version = editor.GetUndoIndex();
		filename = "untitled";
		setLanguage(nullptr);
	}
}


//
//	Editor::openFile
//

void Editor::openFile() {
	if (isDirty()) {
		showConfirmClose([this]() {
			showFileOpen();
		});

	} else {
		showFileOpen();
	}
}

void Editor::openFile(const std::filesystem::path& path) {
	try {
		if (lsp.IsRunning()) {
			lsp.CloseDocument(filename);
		}

		std::ifstream stream(path.c_str());
		std::string text;

		stream.seekg(0, std::ios::end);
		text.reserve(stream.tellg());
		stream.seekg(0, std::ios::beg);

		text.assign((std::istreambuf_iterator<char>(stream)), std::istreambuf_iterator<char>());
		stream.close();

		originalText = text;
		editor.SetText(text);
		version = editor.GetUndoIndex();
		filename = path;

		setLanguage(TextEditor::LookupLanguageByExtension(filename.extension().string()));

	} catch (std::exception& e) {
		showError(e.what());
	}
}


//
//	Editor::saveFile
//

void Editor::saveFile() {
	try {
		editor.StripTrailingWhitespaces();
		std::ofstream stream(filename.c_str());
		stream << editor.GetText();
		stream.close();
		version = editor.GetUndoIndex();

	} catch (std::exception& e) {
		showError(e.what());
	}
}


//
//	Editor::render
//

void Editor::render() {
	// support language server bridge
	if (lsp.IsRunning()) {
		lsp.Update(filename);
	}

	// create the outer window
	const ImGuiWindowFlags windowFlags =
		ImGuiWindowFlags_NoDecoration |
		ImGuiWindowFlags_MenuBar |
		ImGuiWindowFlags_NoBringToFrontOnFocus;

	ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
	ImGui::SetNextWindowSize(ImGui::GetMainViewport()->Size);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
	ImGui::Begin("Main Window", nullptr, windowFlags);

	// add a menubar
	renderMenuBar();

	// determine text editor size
	const auto area = ImGui::GetContentRegionAvail();
	const auto& style = ImGui::GetStyle();
	const auto statusBarHeight = ImGui::GetFrameHeight() + 2.0f * style.WindowPadding.y;
	const auto editorSize = ImVec2(0.0f, area.y - style.ItemSpacing.y - statusBarHeight);

	// render the text editor widget
	ImGui::PushFont(nullptr, fontSize);
	editor.Render("Text Editor", editorSize);
	ImGui::PopFont();

	// render a statusbar
	ImGui::Spacing();
	renderStatusBar();

	if (state == State::diff) {
		renderDiff();

	} else if (state == State::openFile) {
		renderFileOpen();

	} else if (state == State::saveFileAs) {
		renderSaveAs();

	} else if (state == State::confirmClose) {
		renderConfirmClose();

	} else if (state == State::confirmQuit) {
		renderConfirmQuit();

	} else if (state == State::confirmError) {
		renderConfirmError();

	} else if (state == State::addSquiggle) {
		renderAddSquiggle();

	} else if (state == State::clearSquiggles) {
		renderClearSquiggle();
	}

	ImGui::End();
	ImGui::PopStyleVar();

	// render debug information (if required)
	if (showDebugInformation) {
		renderDebugInformation();
	}

	// render notifications
	const auto mainWindowSize = ImGui::GetMainViewport()->Size;
	const auto mainWindowPos = ImGui::GetMainViewport()->Pos;
	const float offset = statusBarHeight + style.ItemSpacing.y * 2.0f;

	Toastr::Instance().SetTextWidth(30);

	Toastr::Instance().Render(
		ImVec2(
			mainWindowPos.x + mainWindowSize.x - ImGui::GetStyle().ItemSpacing.x,
			mainWindowPos.y + mainWindowSize.y - ImGui::GetStyle().ItemSpacing.y - offset),
		Toastr::AnchorType::bottomRight);

	// show Dear ImGui metrics (if required)
	if (showDebugWindow) {
		ImGui::ShowMetricsWindow();
	}
}


//
//	Editor::tryToQuit
//

void Editor::tryToQuit() {
	if (isDirty()) {
		showConfirmQuit();

	} else {
		done = true;
	}
}


//
//	Editor::renderMenuBar
//

void Editor::renderMenuBar() {
	// create menubar
	if (ImGui::BeginMenuBar()) {
		if (ImGui::BeginMenu("File")) {
			if (ImGui::MenuItem("New", SHORTCUT "N")) { newFile(); }
			if (ImGui::MenuItem("Open...", SHORTCUT "O")) { openFile(); }

			ImGui::Separator();
			if (ImGui::MenuItem("Save", SHORTCUT "S", nullptr, isSavable())) { saveFile(); }
			if (ImGui::MenuItem("Save As...")) { showSaveFileAs(); }

			ImGui::Separator();
			if (ImGui::MenuItem("Quit", SHORTCUT "Q")) { tryToQuit(); }

			ImGui::EndMenu();
		}

		if (ImGui::BeginMenu("Edit")) {
			if (ImGui::MenuItem("Undo", " " SHORTCUT "Z", nullptr, editor.CanUndo())) { editor.Undo(); }
#if __APPLE__
			if (ImGui::MenuItem("Redo", "^" SHORTCUT "Z", nullptr, editor.CanRedo())) { editor.Redo(); }
#else
			if (ImGui::MenuItem("Redo", " " SHORTCUT "Y", nullptr, editor.CanRedo())) { editor.Redo(); }
#endif

			ImGui::Separator();
			if (ImGui::MenuItem("Cut", " " SHORTCUT "X", nullptr, editor.AnyCursorHasSelection())) { editor.Cut(); }
			if (ImGui::MenuItem("Copy", " " SHORTCUT "C", nullptr, editor.AnyCursorHasSelection())) { editor.Copy(); }
			if (ImGui::MenuItem("Paste", " " SHORTCUT "V", nullptr, ImGui::GetClipboardText() != nullptr)) { editor.Paste(); }

			ImGui::Separator();
			bool flag;
			flag = editor.IsInsertSpacesOnTabs(); if (ImGui::MenuItem("Insert Spaces on Tabs", nullptr, &flag)) { editor.SetInsertSpacesOnTabs(flag); };

			if (ImGui::MenuItem("Tabs To Spaces")) { editor.TabsToSpaces(); }
			if (ImGui::MenuItem("Spaces To Tabs", nullptr, nullptr, !editor.IsInsertSpacesOnTabs())) { editor.SpacesToTabs(); }
			if (ImGui::MenuItem("Strip Trailing Whitespaces")) { editor.StripTrailingWhitespaces(); }

			ImGui::EndMenu();
		}

		if (ImGui::BeginMenu("Selection")) {
			if (ImGui::MenuItem("Select All", " " SHORTCUT "A", nullptr, !editor.IsEmpty())) { editor.SelectAll(); }

			ImGui::Separator();
			if (ImGui::MenuItem("Indent Line(s)", " " SHORTCUT "]", nullptr, !editor.IsEmpty())) { editor.IndentLines(); }
			if (ImGui::MenuItem("Deindent Line(s)", " " SHORTCUT "[", nullptr, !editor.IsEmpty())) { editor.DeindentLines(); }
			if (ImGui::MenuItem("Move Line(s) Up", nullptr, nullptr, !editor.IsEmpty())) { editor.MoveUpLines(); }
			if (ImGui::MenuItem("Move Line(s) Down", nullptr, nullptr, !editor.IsEmpty())) { editor.MoveDownLines(); }
			if (ImGui::MenuItem("Toggle Comments", " " SHORTCUT "/", nullptr, editor.HasLanguage())) { editor.ToggleComments(); }

			ImGui::Separator();
			if (ImGui::MenuItem("To Uppercase", nullptr, nullptr, editor.AnyCursorHasSelection())) { editor.SelectionToUpperCase(); }
			if (ImGui::MenuItem("To Lowercase", nullptr, nullptr, editor.AnyCursorHasSelection())) { editor.SelectionToLowerCase(); }

			ImGui::Separator();
			if (ImGui::MenuItem("Add Next Occurrence", " " SHORTCUT "D", nullptr, editor.CurrentCursorHasSelection())) { editor.AddNextOccurrence(); }
			if (ImGui::MenuItem("Select All Occurrences", "^" SHORTCUT "D", nullptr, editor.CurrentCursorHasSelection())) { editor.SelectAllOccurrences(); }

			ImGui::EndMenu();
		}

		if (ImGui::BeginMenu("View")) {
			if (ImGui::MenuItem("Reset Zoom", " " SHORTCUT "0")) { resetFontSize(); }
			if (ImGui::MenuItem("Zoom In", " " SHORTCUT "+")) { increaseFontSize(); }
			if (ImGui::MenuItem("Zoom Out", " " SHORTCUT "-")) { decreaseFontSize(); }

			ImGui::Separator();
			if (ImGui::MenuItem("Show Diff", " " SHORTCUT "I")) { showDiff(); }

			ImGui::EndMenu();
		}

		if (ImGui::BeginMenu("Find")) {
			if (ImGui::MenuItem("Find", " " SHORTCUT "F")) { editor.OpenFindReplaceWindow(); }
			if (ImGui::MenuItem("Find Next", " " SHORTCUT "G", nullptr, editor.HasFindString())) { editor.FindNext(); }
			if (ImGui::MenuItem("Find All", "^" SHORTCUT "G", nullptr, editor.HasFindString())) { editor.FindAll(); }
			ImGui::EndMenu();
		}

		if (ImGui::BeginMenu("Options")) {
			if (ImGui::BeginMenu("Tab Size")) {
				if (ImGui::MenuItem("1")) { editor.SetTabSize(1); }
				if (ImGui::MenuItem("2")) { editor.SetTabSize(2); }
				if (ImGui::MenuItem("4")) { editor.SetTabSize(4); }
				if (ImGui::MenuItem("8")) { editor.SetTabSize(8); }
				ImGui::EndMenu();
			}

			if (ImGui::BeginMenu("Line Spacing")) {
				if (ImGui::MenuItem("1.0")) { editor.SetLineSpacing(1.0f); }
				if (ImGui::MenuItem("1.25")) { editor.SetLineSpacing(1.25f); }
				if (ImGui::MenuItem("1.5")) { editor.SetLineSpacing(1.5f); }
				if (ImGui::MenuItem("1.75")) { editor.SetLineSpacing(1.75f); }
				if (ImGui::MenuItem("2.0")) { editor.SetLineSpacing(2.0f); }
				ImGui::EndMenu();
			}

			if (ImGui::BeginMenu("MiniMap Columns")) {
				int width = static_cast<int>(editor.GetMiniMapColumns());
				if (ImGui::SliderInt("##miniMapColumns", &width, 0, 200)) { editor.SetMiniMapColumns(static_cast<size_t>(width)); }
				ImGui::EndMenu();
			}

			if (ImGui::BeginMenu("Color Palette")) {
				if (ImGui::MenuItem("Dark")) { setDarkPalette(); }
				if (ImGui::MenuItem("Light")) { setLightPalette(); }
				ImGui::EndMenu();
			}

			ImGui::Separator();

			bool flag;
			flag = editor.IsReadOnlyEnabled(); if (ImGui::MenuItem("Read Only", nullptr, &flag)) { editor.SetReadOnlyEnabled(flag); };
			flag = editor.IsCaretsVisible(); if (ImGui::MenuItem("Carets Visible", nullptr, &flag)) { editor.SetCaretsVisible(flag); };
			flag = editor.IsOverwriteEnabled(); if (ImGui::MenuItem("Overwrite", nullptr, &flag)) { editor.SetOverwriteEnabled(flag); };
			flag = editor.IsWordWrapEnabled(); if (ImGui::MenuItem("Word Wrap", nullptr, &flag)) { editor.SetWordWrapEnabled(flag); };
			flag = editor.IsLineFoldingEnabled(); if (ImGui::MenuItem("Line Folding", nullptr, &flag)) { editor.SetLineFoldingEnabled(flag); };
			flag = editor.IsLineFoldingAutoHideEnabled(); if (ImGui::MenuItem("Line Folding Auto Hide", nullptr, &flag)) { editor.SetLineFoldingAutoHideEnabled(flag); };
			flag = editor.IsAutoIndentEnabled(); if (ImGui::MenuItem("Auto Indent", nullptr, &flag)) { editor.SetAutoIndentEnabled(flag); };
			flag = editor.IsInsertSpacesOnTabs(); if (ImGui::MenuItem("Insert Spaces on Tabs", nullptr, &flag)) { editor.SetInsertSpacesOnTabs(flag); };
			flag = editor.IsShowWhitespacesEnabled(); if (ImGui::MenuItem("Show Whitespaces", nullptr, &flag)) { editor.SetShowWhitespacesEnabled(flag); };
			flag = editor.IsShowSpacesEnabled(); if (ImGui::MenuItem("Show Spaces", nullptr, &flag)) { editor.SetShowSpacesEnabled(flag); };
			flag = editor.IsShowTabsEnabled(); if (ImGui::MenuItem("Show Tabs", nullptr, &flag)) { editor.SetShowTabsEnabled(flag); };
			flag = editor.IsShortTabsEnabled(); if (ImGui::MenuItem("Show Short Tabs", nullptr, &flag)) { editor.SetShortTabsEnabled(flag); };
			flag = editor.IsShowLineNumbersEnabled(); if (ImGui::MenuItem("Show Line Numbers", nullptr, &flag)) { editor.SetShowLineNumbersEnabled(flag); };
			flag = editor.IsShowCurrentLineHighlightEnabled(); if (ImGui::MenuItem("Show Current Line Highlight", nullptr, &flag)) { editor.SetShowCurrentLineHighlightEnabled(flag); };
			flag = editor.IsShowingMatchingBrackets(); if (ImGui::MenuItem("Show Matching Brackets", nullptr, &flag)) { editor.SetShowMatchingBrackets(flag); };
			flag = editor.IsShowingCodeBlockLines(); if (ImGui::MenuItem("Show Codeblock Lines", nullptr, &flag)) { editor.SetShowCodeBlockLines(flag); };
			flag = editor.IsCompletingPairedGlyphs(); if (ImGui::MenuItem("Complete Matching Glyphs", nullptr, &flag)) { editor.SetCompletePairedGlyphs(flag); };
			flag = editor.IsShowMiniMapEnabled(); if (ImGui::MenuItem("Show Mini Map", nullptr, &flag)) { editor.SetShowMiniMapEnabled(flag); };
			flag = editor.IsShowScrollbarMiniMapEnabled(); if (ImGui::MenuItem("Show Scrollbar Mini Map", nullptr, &flag)) { editor.SetShowScrollbarMiniMapEnabled(flag); };
			flag = editor.IsShowPanScrollIndicatorEnabled(); if (ImGui::MenuItem("Show Pan/Scroll Indicator", nullptr, &flag)) { editor.SetShowPanScrollIndicatorEnabled(flag); };
			flag = editor.IsSmoothScrollingEnabled(); if (ImGui::MenuItem("Smooth Scrolling", nullptr, &flag)) { editor.SetSmoothScrollingEnabled(flag); };
			flag = editor.IsMiddleMousePanMode(); if (ImGui::MenuItem("Middle Mouse Pan Mode", nullptr, &flag)) { if (flag) editor.SetMiddleMousePanMode(); else editor.SetMiddleMouseScrollMode(); };

			ImGui::Separator();

			if (ImGui::BeginMenu("Left Margin")) {
				int margin = static_cast<int>(editor.GetLeftMargin());
				if (ImGui::SliderInt("##margin", &margin, 0, 4)) { editor.SetLeftMargin(static_cast<size_t>(margin)); }
				ImGui::EndMenu();
			}

			if (ImGui::BeginMenu("Decoration Left Margin")) {
				int margin = static_cast<int>(editor.GetDecorationLeftMargin());
				if (ImGui::SliderInt("##margin", &margin, 0, 4)) { editor.SetDecorationLeftMargin(static_cast<size_t>(margin)); }
				ImGui::EndMenu();
			}

			if (ImGui::BeginMenu("Text Left Margin")) {
				int margin = static_cast<int>(editor.GetTextLeftMargin());
				if (ImGui::SliderInt("##margin", &margin, 0, 4)) { editor.SetTextLeftMargin(static_cast<size_t>(margin)); }
				ImGui::EndMenu();
			}

			ImGui::EndMenu();
		}

		if (ImGui::BeginMenu("Examples")) {
			if (ImGui::MenuItem("Trie-based AutoComplete", nullptr, &demoTrieAutoComplete)) { toggleTrieAutoComplete(); }
			if (ImGui::MenuItem("Language Server Protocol Bridge", nullptr, &demoLspBridge)) { toggleLspBridge(); }
			if (ImGui::MenuItem("Show Word at Mouse", nullptr, &showWordAtMouse)) { toggleShowWordAtMouse(); }
			if (ImGui::MenuItem("Show Qualified Identifier at Mouse", nullptr, &showQualifiedIdentifierAtMouse)) { toggleShowQualifiedIdentifierAtMouse(); }
			if (ImGui::MenuItem("Show DocPos at Mouse", nullptr, &showDocPosAtMouse)) { toggleShowDocPosAtMouse(); }
			if (ImGui::MenuItem("Show Line Markers", nullptr, &showLineMarkers)) { toggleLineMarkers(); }
			if (ImGui::MenuItem("Show Line Decorator", nullptr, &showLineDecorator)) { toggleLineDecorator(); }
			if (ImGui::MenuItem("Show Custom Caret", nullptr, &showCustomCaret)) { toggleCustomCaret(); }
			if (ImGui::MenuItem("Show Custom Line Numbers", nullptr, &showCustomLineNumbers)) { toggleCustomLineNumbers(); }
			if (ImGui::MenuItem("Show Context Menus", nullptr, &showContextMenus)) { toggleContextMenus(); }
			if (ImGui::MenuItem("Disable Built-in Find/Replace", nullptr, &disableFindReplace)) { toggleFindReplace(); }
			if (ImGui::MenuItem("Enable Unicode Line Break Algorithm", nullptr, &enableUnicodeLineBreakAlgorithm)) { toggleLineBreak(); }

			ImGui::Separator();
			if (ImGui::MenuItem("Add Squiggle(s)", nullptr, nullptr, editor.AnyCursorHasSelection())) { showAddSquiggle(); }
			if (ImGui::MenuItem("Clear Squiggles", nullptr, nullptr, editor.HasSquiggles())) { clearSquiggles(); }
			if (ImGui::MenuItem("Clear Squiggles by Type", nullptr, nullptr, editor.HasSquiggles())) { showClearSquiggles(); }

			ImGui::Separator();
			if (ImGui::MenuItem("Insert Simplified Chinese")) { insertSimplifiedChinese(); }
			if (ImGui::MenuItem("Apply Compound Transaction")) { applyCompoundTransaction(); }
			if (ImGui::MenuItem("Apply Validated Compound Transaction")) { applyValidatedCompoundTransaction(); }
			if (ImGui::MenuItem("Apply Transaction Aggregation")) { applyTransactionAggregation(); }

			ImGui::Separator();
			if (ImGui::MenuItem("Load from std::wstring_view", nullptr, nullptr, !isSavable())) { loadWString(); }

#if (defined(_MSVC_LANG) && _MSVC_LANG >= 202002L) || (__cplusplus >= 202002L)
			if (ImGui::MenuItem("Load from std::u8string_view", nullptr, nullptr, !isSavable())) { loadU8String(); }
#endif

			if (ImGui::MenuItem("Load from std::16string_view", nullptr, nullptr, !isSavable())) { loadU16String(); }

#ifdef IMGUI_USE_WCHAR32
			if (ImGui::MenuItem("Load from std::32string_view", nullptr, nullptr, !isSavable())) { loadU32String(); }
#endif

			if (ImGui::MenuItem("Load from std::vector<std::string_view>", nullptr, nullptr, !isSavable())) { loadVectorOfStrings(); }
			if (ImGui::MenuItem("Load from std::vector<std::wstring_view>", nullptr, nullptr, !isSavable())) { loadVectorOfWStrings(); }

#if (defined(_MSVC_LANG) && _MSVC_LANG >= 202002L) || (__cplusplus >= 202002L)
			if (ImGui::MenuItem("Load from std::vector<std::u8string_view>", nullptr, nullptr, !isSavable())) { loadVectorOfU8Strings(); }
#endif

			if (ImGui::MenuItem("Load from std::vector<std::u16string_view>", nullptr, nullptr, !isSavable())) { loadVectorOfU16Strings(); }

#ifdef IMGUI_USE_WCHAR32
			if (ImGui::MenuItem("Load from std::vector<std::u32string_view>", nullptr, nullptr, !isSavable())) { loadVectorOfU32Strings(); }
#endif

			ImGui::Separator();
			bool navigationMode = ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_NavEnableKeyboard;
			if (ImGui::MenuItem("Keyboard/Gamepad Navigation Mode", " " SHORTCUT "Alt-N", &navigationMode)) { toggleNavigationMode(); }
			ImGui::MenuItem("Show Dear ImGui Metrics/Debug Window", " " SHORTCUT "Alt-I", &showDebugWindow);
			ImGui::MenuItem("Show Debug Information", nullptr, &showDebugInformation);
			ImGui::EndMenu();
		}

		ImGui::EndMenuBar();
	}

	// handle keyboard shortcuts
	if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_N)) { newFile(); }
	else if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_O)) { openFile(); }
	else if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_S)) { if (filename == "untitled") { showSaveFileAs(); } else { saveFile(); } }
	else if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_I)) { showDiff(); }
	else if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_0)) { resetFontSize(); }
	else if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_Equal)) { increaseFontSize(); }
	else if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_Minus)) { decreaseFontSize(); }
	else if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiMod_Alt | ImGuiKey_N, ImGuiInputFlags_RouteAlways)) { toggleNavigationMode(); }
	else if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiMod_Alt | ImGuiKey_I, ImGuiInputFlags_RouteAlways)) { showDebugWindow = !showDebugWindow; }
}


//
//	Editor::renderStatusBar
//

void Editor::renderStatusBar() {
	// create a statusbar window
	ImGui::PushStyleColor(ImGuiCol_ChildBg, editor.GetPalette().get(TextEditor::Color::background));
	ImGui::BeginChild("Status Bar", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders);
	ImGui::SetNextItemWidth(120.0f);

	auto currentLanguage = editor.GetLanguageName();

	auto languageSelector = [this, currentLanguage](const std::string language) {
		bool selected = (language == currentLanguage);

		if (ImGui::Selectable(language.c_str(), selected)) {
			setLanguageByName(language);
		}

		if (selected) {
			ImGui::SetItemDefaultFocus();
		}
	};

	// allow user to select language for colorizing
	if (ImGui::BeginCombo("##LanguageSelector", currentLanguage.c_str())) {
		languageSelector("None");

		for (auto language : editor.GetRegisteredLanguages()) {
			languageSelector(language);
		}

		ImGui::EndCombo();
	}

	// support show docpos at mouse
	std::string docPosStatus;

	if (showDocPosAtMouse) {
		const auto mousePos = ImGui::GetMousePos();

		if (editor.IsMousePosOverTextArea(mousePos)) {
			if (editor.IsMousePosOverGlyph(mousePos) || ImGui::IsKeyDown(ImGuiMod_Shift)) {
				auto docPos = editor.GetDocPosAtMousePos(mousePos);

				docPosStatus = std::format(
					"MousePos: {}, {}. DocPos: {}, {}  ",
					mousePos.x,
					mousePos.x,
					docPos.line,
					docPos.index);
			}
		}
	}

	// support show word at mouse
	std::string atMouseStatus;

	if (showWordAtMouse) {
		auto word = editor.GetWordAtMousePos(ImGui::GetMousePos());

		if (word.size()) {
			atMouseStatus = std::format("Word: {}  ", word);
		}

	} else if (showQualifiedIdentifierAtMouse) {
		const auto name = editor.GetQualifiedIdentifier(editor.GetDocPosAtMousePos(ImGui::GetMousePos()));

		if (name.size()) {
			atMouseStatus = std::format("Qualified name: {}  ", name);
		}
	}

	// determine status message
	auto tabSize = editor.GetTabSize();
	auto cursorPos = editor.DocPos2VisPos(editor.GetCurrentCursorPosition());
	auto fn = std::filesystem::path(filename).filename().string();

	auto status = std::format(
		"{}{}Ln {}, Col {}  Tab Size: {}  File: {}",
		docPosStatus,
		atMouseStatus,
		cursorPos.row + 1,
		cursorPos.column + 1,
		tabSize,
		fn
	);

	// determine horizontal gap so the rest is right aligned
	ImGui::SameLine(0.0f, 0.0f);
	auto availableSpace = ImGui::GetContentRegionAvail().x;
	auto messageWidth = ImGui::CalcTextSize(status.c_str()).x;
	auto dirtyWidth = ImGui::CalcTextSize("#").x * 3.0f;
	ImGui::SameLine(0.0f, availableSpace - messageWidth - dirtyWidth);

	// render status text
	ImGui::AlignTextToFramePadding();
	ImGui::TextUnformatted(status.c_str());

	// render "text dirty" indicator
	ImGui::SameLine(0.0f, ImGui::CalcTextSize("#").x * 1.0f);
	auto drawlist = ImGui::GetWindowDrawList();
	const auto pos = ImGui::GetCursorScreenPos();
	const auto offset = ImGui::GetFrameHeight() * 0.5f;
	const auto radius = offset * 0.6f;
	const auto color = isDirty() ? IM_COL32(164, 0, 0, 255) : IM_COL32(164, 164, 164, 255);
	drawlist->AddCircleFilled(ImVec2(pos.x + offset, pos.y + offset), radius, color);

	ImGui::EndChild();
	ImGui::PopStyleColor();
}


//
//	Editor::showDiff
//

void Editor::showDiff() {
	diff.SetText(originalText, editor.GetText());
	state = State::diff;
	popup = true;
}


//
//	Editor::showFileOpen
//

void Editor::showFileOpen() {
	// open a file selector dialog
	if (FileSelector::Instance().OpenFile()) {
		state = State::openFile;
	}
}


//
//	Editor::showSaveFileAs
//

void Editor::showSaveFileAs() {
	if (FileSelector::Instance().SaveAs()) {
		state = State::saveFileAs;
	}
}


//
//	Editor::showConfirmClose
//

void Editor::showConfirmClose(std::function<void()> callback) {
	onConfirmClose = callback;
	state = State::confirmClose;
	popup = true;
}


//
//	Editor::showConfirmQuit
//

void Editor::showConfirmQuit() {
	state = State::confirmQuit;
	popup = true;
}


//
//	Editor::showError
//

void Editor::showError(const std::string &message) {
	errorMessage = message;
	state = State::confirmError;
	popup = true;
}


//
//	Editor::showAddSquiggle
//

void Editor::showAddSquiggle() {
	state = State::addSquiggle;
	popup = true;
}


//
//	Editor::showClearSquiggles
//

void Editor::showClearSquiggles() {
	state = State::clearSquiggles;
	popup = true;
}


//
//	Editor::renderDiff
//

void Editor::renderDiff() {
	const auto viewport = ImGui::GetMainViewport();

	if (popup) {
		ImGui::OpenPopup("Changes since Opening File##diff");
		ImGui::SetNextWindowPos(viewport->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
		diff.SetFocus();
		popup = false;
	}

	if (ImGui::BeginPopupModal("Changes since Opening File##diff")) {
		diff.Render("diff", viewport->Size * 0.8f, ImGuiChildFlags_Borders);

		ImGui::Separator();
		static constexpr float buttonWidth = 80.0f;
		const auto buttonOffset = ImGui::GetContentRegionAvail().x - buttonWidth;
		bool sideBySide = diff.GetSideBySideMode();
		bool wordWrap = diff.IsWordWrapEnabled();

		if (ImGui::Checkbox("Side-by-Side", &sideBySide)) {
			diff.SetSideBySideMode(sideBySide);
		}

		ImGui::SameLine();

		if (ImGui::Checkbox("Word Wrap", &wordWrap)) {
			diff.SetWordWrapEnabled(wordWrap);
		}

		ImGui::SameLine();
		ImGui::Indent(buttonOffset);

		if (ImGui::Button("OK", ImVec2(buttonWidth, 0.0f)) || ImGui::Shortcut(ImGuiKey_Escape)) {
			ImGui::CloseCurrentPopup();
			state = State::edit;
		}

		ImGui::EndPopup();
	}
}


//
//	Editor::renderFileOpen
//

void Editor::renderFileOpen() {
	// handle file open dialog
	auto& dialog = FileSelector::Instance();

	if (dialog.Render()) {
		// open selected file if required
		if (dialog.SelectedOpenFile()) {
			openFile(dialog.GetSelectedPath());
		}

		state = State::edit;
	}
}


//
//	Editor::renderSaveAs
//

void Editor::renderSaveAs() {
	// handle saveas dialog
	auto& dialog = FileSelector::Instance();

	if (dialog.Render()) {
		// open selected file if required
		if (dialog.SelectedSaveAs()) {
			filename = dialog.GetSelectedPath();

			auto language = editor.GetLanguage();

			if (language && language->extensions.size()) {
				filename.replace_extension(language->extensions[0]);
			}

			saveFile();
			state = State::edit;
		}
	}
}


//
//	Editor::renderConfirmClose
//

void Editor::renderConfirmClose() {
	if (popup) {
		ImGui::OpenPopup("Confirm Close");
		ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
		popup = false;
	}

	if (ImGui::BeginPopupModal("Confirm Close", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
		ImGui::Text("This file has changed!\nDo you really want to delete it?\n\n");
		ImGui::Separator();

		static constexpr float buttonWidth = 80.0f;
		ImGui::Indent(ImGui::GetContentRegionAvail().x - buttonWidth * 2.0f - ImGui::GetStyle().ItemSpacing.x);

		if (ImGui::Button("OK", ImVec2(buttonWidth, 0.0f))) {
			state = State::edit;
			onConfirmClose();
			ImGui::CloseCurrentPopup();
		}

		ImGui::SameLine();

		if (ImGui::Button("Cancel", ImVec2(buttonWidth, 0.0f)) || ImGui::Shortcut(ImGuiKey_Escape)) {
			state = State::edit;
			ImGui::CloseCurrentPopup();
		}

		ImGui::EndPopup();
	}
}


//
//	Editor::renderConfirmQuit
//

void Editor::renderConfirmQuit() {
	if (popup) {
		ImGui::OpenPopup("Quit Editor?");
		ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
		popup = false;
	}

	if (ImGui::BeginPopupModal("Quit Editor?")) {
		ImGui::Text("Your text has changed and is not saved!\nDo you really want to quit?\n\n");
		ImGui::Separator();

		static constexpr float buttonWidth = 80.0f;
		ImGui::Indent(ImGui::GetContentRegionAvail().x - buttonWidth * 2.0f - ImGui::GetStyle().ItemSpacing.x);

		if (ImGui::Button("OK", ImVec2(buttonWidth, 0.0f))) {
			done = true;
			state = State::edit;
			ImGui::CloseCurrentPopup();
		}

		ImGui::SameLine();

		if (ImGui::Button("Cancel", ImVec2(buttonWidth, 0.0f)) || ImGui::Shortcut(ImGuiKey_Escape)) {
			state = State::edit;
			ImGui::CloseCurrentPopup();
		}

		ImGui::EndPopup();
	}
}


//
//	Editor::renderConfirmError
//

void Editor::renderConfirmError() {
	if (popup) {
		ImGui::OpenPopup("Error");
		ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
		popup = false;
	}

	if (ImGui::BeginPopupModal("Error")) {
		ImGui::Text("%s\n", errorMessage.c_str());
		ImGui::Separator();

		static constexpr float buttonWidth = 80.0f;
		ImGui::Indent(ImGui::GetContentRegionAvail().x - buttonWidth);

		if (ImGui::Button("OK", ImVec2(buttonWidth, 0.0f)) || ImGui::Shortcut(ImGuiKey_Escape)) {
			errorMessage.clear();
			state = State::edit;
			ImGui::CloseCurrentPopup();
		}

		ImGui::EndPopup();
	}
}


//
//	Editor::renderAddSquiggle
//

void Editor::renderAddSquiggle() {
	if (popup) {
		ImGui::OpenPopup("Add Squiggle");
		ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
		popup = false;
	}

	if (ImGui::BeginPopupModal("Add Squiggle", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
		auto type = static_cast<int>(squiggleType);
		if (ImGui::SliderInt("Type", &type, 1, 5)) { squiggleType = static_cast<size_t>(type); }
		ImGui::ColorEdit4("Color", (float*) &squiggleColor);
		ImGui::InputText("Tool Tip", squiggleToolTip, sizeof(squiggleToolTip));

		static constexpr const char* stylesNames[] = { "Wave", "Background" };
		static constexpr size_t styleCount = sizeof(stylesNames) / sizeof(stylesNames[0]);

		if (ImGui::BeginCombo("Style", stylesNames[static_cast<size_t>(squiggleStyle)])) {
			for (size_t i = 0; i < styleCount; i++) {
				const auto currentStyle = static_cast<TextEditor::SquiggleStyle>(i);
				const auto isSelected = (squiggleStyle == currentStyle);

				if (ImGui::Selectable(stylesNames[i], isSelected)) {
					squiggleStyle = currentStyle;
				}

				if (isSelected) {
					ImGui::SetItemDefaultFocus();
				}
			}

			ImGui::EndCombo();
		}

		ImGui::Separator();

		static constexpr float buttonWidth = 80.0f;
		ImGui::Indent(ImGui::GetContentRegionAvail().x - buttonWidth * 2.0f - 5.0f);

		if (ImGui::Button("OK", ImVec2(buttonWidth, 0.0f))) {
			const ImU32 color = squiggleColor;

			for (size_t i = 0; i < editor.GetNumberOfCursors(); i++) {
				auto selection = editor.GetCursorSelection(i);

				if (selection.start != selection.end) {
					editor.AddSquiggle(selection.start, selection.end, squiggleType, color, squiggleToolTip, squiggleStyle);
				}
			}

			state = State::edit;
			ImGui::CloseCurrentPopup();
		}

		ImGui::SameLine(0.0f, 5.0f);

		if (ImGui::Button("Cancel", ImVec2(buttonWidth, 0.0f)) || ImGui::Shortcut(ImGuiKey_Escape)) {
			state = State::edit;
			ImGui::CloseCurrentPopup();
		}

		ImGui::EndPopup();
	}
}


//
//	Editor::renderClearSquiggle
//

void Editor::renderClearSquiggle() {
	if (popup) {
		ImGui::OpenPopup("Clear Squiggles");
		ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
		popup = false;
	}

	if (ImGui::BeginPopupModal("Clear Squiggles", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
		auto type = static_cast<int>(squiggleType);
		if (ImGui::SliderInt("Type", &type, 1, 5)) { squiggleType = static_cast<size_t>(type); }
		ImGui::Separator();

		static constexpr float buttonWidth = 80.0f;
		ImGui::Indent(ImGui::GetContentRegionAvail().x - buttonWidth * 2.0f - 5.0f);

		if (ImGui::Button("OK", ImVec2(buttonWidth, 0.0f))) {
			editor.ClearSquiggles(squiggleType);
			state = State::edit;
			ImGui::CloseCurrentPopup();
		}

		ImGui::SameLine(0.0f, 5.0f);

		if (ImGui::Button("Cancel", ImVec2(buttonWidth, 0.0f)) || ImGui::Shortcut(ImGuiKey_Escape)) {
			state = State::edit;
			ImGui::CloseCurrentPopup();
		}

		ImGui::EndPopup();
	}
}


//
//	renderDebugInformation
//

void Editor::renderDebugInformation() {
	if (showDebugInformation) {
		std::string information;

		if (getBackendDebugInformation) {
			information = getBackendDebugInformation();
		}

		const auto& io = ImGui::GetIO();
		const auto& style = ImGui::GetStyle();

		information += "Dear ImGui:\n";
		information += std::format("io.DisplaySize: {}, {}\n", io.DisplaySize.x, io.DisplaySize.y);
		information += std::format("io.DisplayFramebufferScale: {}, {}\n", io.DisplayFramebufferScale.x, io.DisplayFramebufferScale.y);
		information += std::format("style.FontSizeBase: {}\n", style.FontSizeBase);
		information += std::format("style.FontScaleMain: {}\n", style.FontScaleMain);
		information += std::format("style.FontScaleDpi: {}\n", style.FontScaleDpi);
		information += std::format("GetLineHeight: {}\n", editor.GetLineHeight());
		information += std::format("GetGlyphWidth: {}", editor.GetGlyphWidth());

		ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

		const ImGuiWindowFlags flags =
			ImGuiWindowFlags_NoDecoration |
			ImGuiWindowFlags_NoNav |
			ImGuiWindowFlags_NoBringToFrontOnFocus |
			ImGuiWindowFlags_NoFocusOnAppearing;

		ImGui::Begin("Debug Information", nullptr, flags);
		ImGui::BringWindowToDisplayFront(ImGui::GetCurrentWindow());
		ImGui::TextUnformatted(information.c_str());
		ImGui::End();
	}
}


//
//	Editor::setLanguage
//

void Editor::setLanguage(const TextEditor::Language* language) {
	if (editor.GetLanguage() != language) {
		editor.SetLanguage(language);
		diff.SetLanguage(language);

		if (lsp.IsRunning()) {
			lsp.CloseDocument(filename);

			if (language->name == "C++") {
				lsp.OpenDocument(filename, editor, lspOptions);
			}
		}
	}
}


//
//	Editor::setLanguageByName
//

void Editor::setLanguageByName(const std::string& name) {
	setLanguage(TextEditor::LookupLanguage(name));
}


//
//	Editor::toggleNavigationMode
//

void Editor::toggleNavigationMode() {
	auto& io = ImGui::GetIO();

	if (io.ConfigFlags & ImGuiConfigFlags_NavEnableKeyboard) {
		io.ConfigFlags &= ~ImGuiConfigFlags_NavEnableKeyboard;
		io.ConfigFlags &= ~ImGuiConfigFlags_NavEnableGamepad;
		io.ConfigNavCursorVisibleAuto = true;
		io.ConfigNavCursorVisibleAlways = false;
		Toastr::Instance().Info("Keyboard/gamepad navigation mode deactivated");

	} else {
		io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
		io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
		io.ConfigNavCursorVisibleAuto = false;
		io.ConfigNavCursorVisibleAlways = true;
		Toastr::Instance().Info("Keyboard/gamepad navigation mode activated");
	}
}


//
//	Editor::toggleTrieAutoComplete
//

void Editor::toggleTrieAutoComplete() {
	// see if we are turning it on or off
	if (demoTrieAutoComplete) {
		// deactivate language server demo (if required)
		if (demoLspBridge) {
			demoLspBridge = false;
			toggleLspBridge();
		}

		// connect autocomplete helper to editor
		trieAutoComplete.Connect(&editor);
		Toastr::Instance().Info("Autocomplete activated");

	} else {
		// disconnect autocomplete helper from editor
		trieAutoComplete.Disconnect();
		Toastr::Instance().Info("Autocomplete deactivated");
	}
}


//
//	Editor::toggleLspBridge
//

void Editor::toggleLspBridge() {
	// see if we are turning it on or off
	if (demoLspBridge) {
		// deactivate trie autocomplete (if required)
		if (demoTrieAutoComplete) {
			demoTrieAutoComplete = false;
			toggleTrieAutoComplete();
		}

		// start the language server
		if (lsp.Start(std::filesystem::current_path().string(), "clangd", {"--log=error"})) {
			Toastr::Instance().Info("Started language server");

			if (editor.GetLanguageName() == "C++") {
				lsp.OpenDocument(filename, editor, lspOptions);
			}

		} else {
			// report possible errors
			Toastr::Instance().Error(lsp.GetError(), 6000);
			demoLspBridge = false;
		}

	} else {
		// stop the language server
		lsp.Stop();
		Toastr::Instance().Info("Stopped language server");
	}
}


//
//	Editor::toggleShowWordAtMouse
//

void Editor::toggleShowWordAtMouse() {
	// word and qualified name at mouse are mutually exclusive
	if (showQualifiedIdentifierAtMouse) {
		showQualifiedIdentifierAtMouse = false;
		Toastr::Instance().Info("Show qualified identifier at mouse deactivated");
	}

	// see if we are turning it on or off
	if (showWordAtMouse) {
		Toastr::Instance().Info("Show word at mouse activated");

	} else {
		Toastr::Instance().Info("Show word at mouse deactivated");
	}
}


//
//	Editor::toggleShowQualifiedIdentifierAtMouse
//

void Editor::toggleShowQualifiedIdentifierAtMouse() {
	// word and qualified name at mouse are mutually exclusive
	if (showWordAtMouse) {
		showWordAtMouse = false;
		Toastr::Instance().Info("Show word at mouse deactivated");
	}

	// see if we are turning it on or off
	if (showQualifiedIdentifierAtMouse) {
		Toastr::Instance().Info("Show qualified identifier at mouse activated");

	} else {
		Toastr::Instance().Info("Show qualified identifier at mouse deactivated");
	}
}


//
//	Editor::toggleShowDocPosAtMouse
//

void Editor::toggleShowDocPosAtMouse() {
	// see if we are turning it on or off
	if (showDocPosAtMouse) {
		Toastr::Instance().Info("Show DocPos at mouse activated");

	} else {
		Toastr::Instance().Info("Show DocPos at mouse deactivated");
	}
}


//
//	Editor::toggleLineMarkers
//

void Editor::toggleLineMarkers() {
	// see if we are turning it on or off
	if (showLineMarkers) {
		const size_t errorlineNumber = 7;
		const size_t breakPointLineNumber = 9;
		const size_t justBecauseLineNumber = 12;
		editor.AddMarker(errorlineNumber, 0, IM_COL32(128, 0, 32, 128), "", "Error detected on this line");
		editor.AddMarker(breakPointLineNumber, IM_COL32(0, 255, 32, 100), 0, "", "");
		editor.AddMarker(breakPointLineNumber, IM_COL32(0, 255, 32, 100), 0, "", "");
		editor.AddMarker(justBecauseLineNumber, IM_COL32(255, 224, 32, 100), IM_COL32(255, 224, 32, 100), "Just Because", "Just Because");
		Toastr::Instance().Info("Line markers activated");

	} else {
		editor.ClearMarkers();
		Toastr::Instance().Info("Line markers deactivated");
	}
}


//
//	Editor::toggleLineDecorator
//

void Editor::toggleLineDecorator() {
	// see if we are turning it on or off
	if (showLineDecorator) {
		editor.SetLineDecorator(3, [](const TextEditor::Decorator& decorator) {
			if (decorator.line == 10 || decorator.line == 15|| decorator.line == 16) {
				auto size = decorator.height - 1.0f;

				if (decorator.line == 15) {
					if (ImGui::Button("^", ImVec2(size, size))) {
						// performing some useful action
					}

					if (ImGui::IsItemHovered()) {
						ImGui::SetTooltip("Perform useful action");
					}

				} else {
					ImGui::Dummy(ImVec2(size, size));
				}

				ImGui::SameLine(0.0f, 1.0f);

				auto pos = ImGui::GetCursorScreenPos();
				auto drawlist = ImGui::GetWindowDrawList();

				drawlist->AddCircleFilled(
					ImVec2(pos.x + size * 0.5f, pos.y + size * 0.5f),
					(size - 6.0f) * 0.5f,
					IM_COL32(128, 0, 0, 255));

				ImGui::InvisibleButton("Invisible", ImVec2(size, size));

				if (ImGui::BeginPopupContextItem()) {
					if (ImGui::MenuItem("Call Something")) { /* handle click */ }
					if (ImGui::MenuItem("Call Something Else")) { /* handle click */ }
					ImGui::EndPopup();
				}
			}
		});

		Toastr::Instance().Info("line decorator activated");

	} else {
		editor.ClearLineDecorator();
		Toastr::Instance().Info("line decorator deactivated");
	}
}


//
//	Editor::toggleCustomCaret
//

void Editor::toggleCustomCaret() {
	if (showCustomCaret) {
		editor.SetCustomCaretRenderer([](const TextEditor::CustomCaret& caret) {
			if (caret.caretVisible) {
				auto color = ImGui::GetColorU32(caret.caretColor, 0.5f);
				caret.drawList->AddRectFilled(caret.glyphPos, caret.glyphPos + caret.glyphSize, color);
			}
		});

		Toastr::Instance().Info("custom caret activated");

	} else {
		editor.ClearCustomCaretRenderer();
		Toastr::Instance().Info("custom caret deactivated");
	}
}


//
//	Editor::toggleCustomLineNumbers
//

void Editor::toggleCustomLineNumbers() {
	if (showCustomLineNumbers) {
		editor.SetCustomLineNumberRenderer([](const TextEditor::CustomLineNumber& data) {
			std::string buffer;
			auto lineNo = data.lineNumber + 1;

			if ((data.lineNumber == data.cursorLineNumber) || ((lineNo % 10) == 0)) {
				buffer = std::to_string(data.lineNumber + 1);

			} else if ((lineNo % 5) == 0) {
				buffer = "-";

			} else {
				buffer = " .";
			}

			data.drawList->AddText(data.pos, data.color, buffer.c_str());
		});

		Toastr::Instance().Info("custom line number activated");

	} else {
		editor.ClearCustomLineNumberRenderer();
		Toastr::Instance().Info("custom line number deactivated");
	}
}


//
//	Editor::toggleContextMenus
//

void Editor::toggleContextMenus() {
	// see if we are turning it on or off
	if (showContextMenus) {
		editor.SetLineNumberContextMenuCallback([]([[maybe_unused]] TextEditor::PopupData& data) {
			if (ImGui::MenuItem("Set Breakpoint")) { /* handle click */ }
			if (ImGui::MenuItem("Remove Breakpoint")) { /* handle click */ }
		});

		editor.SetTextContextMenuCallback([](const TextEditor::PopupData& data) {
			ImGui::Text("Line %zu, index %zu", data.pos.line + 1, data.pos.index + 1);
		});

		Toastr::Instance().Info("Context menus activated");

	} else {
		editor.ClearLineNumberContextMenuCallback();
		editor.ClearTextContextMenuCallback();
		Toastr::Instance().Info("Context menus deactivated");
	}
}


//
//	Editor::toggleFindReplace
//

void Editor::toggleFindReplace() {
	// see if we are disabling or not
	if (disableFindReplace) {
		auto keyMappings = editor.GetKeyMappings();
		keyMappings.deleteMapping(ImGuiMod_Ctrl | ImGuiKey_F);
		keyMappings.deleteMapping(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_F);
		keyMappings.deleteMapping(ImGuiMod_Ctrl | ImGuiKey_G);
		editor.SetKeyMappings(keyMappings);
		Toastr::Instance().Info("Built-in Find/Replace disabled");

	} else {
		auto keyMappings = editor.GetKeyMappings();
		keyMappings.insertMapping(ImGuiMod_Ctrl | ImGuiKey_F, false, TextEditor::Function::openFindReplace);
		keyMappings.insertMapping(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_F, false, TextEditor::Function::findAll);
		keyMappings.insertMapping(ImGuiMod_Ctrl | ImGuiKey_G, false, TextEditor::Function::findNext);
		editor.SetKeyMappings(keyMappings);
		Toastr::Instance().Info("Built-in Find/Replace enabled");
	}

}


//
//	Editor::toggleLineBreak
//

void Editor::toggleLineBreak() {
	// see if we are turning it on or off
	if (enableUnicodeLineBreakAlgorithm) {
		Toastr::Instance().Info("Switched line break algorithm to unicode annex 14 mode");

	} else{
		Toastr::Instance().Info("Switched line break algorithm to simple mode");
	}

	lineBreakConfig.useUnicodeAnnex14 = enableUnicodeLineBreakAlgorithm;
	editor.SetWordWrapEnabled(true);
	editor.SetLineBreakConfig(lineBreakConfig);
}


//
//	Editor::clearSquiggles
//

void Editor::clearSquiggles() {
	if (editor.AnyCursorHasSelection()) {
		for (size_t i = 0; i < editor.GetNumberOfCursors(); i++) {
			auto selection = editor.GetCursorSelection(i);

			if (selection.start != selection.end) {
				editor.ClearSquiggles(selection.start, selection.end);
			}
		}

	} else {
		editor.ClearSquiggles();
	}
}


//
//	Editor::insertSimplifiedChinese
//

void Editor::insertSimplifiedChinese() {
	ImGui::SetClipboardText((const char*) u8"宽敞");
	editor.Paste();
}


//
//	Editor::applyCompoundTransaction
//

void Editor::applyCompoundTransaction() {
	TextEditor::Changes changes;

	for (size_t i = 0; i < 64; i++) {
		changes.deleteText(TextEditor::DocPos(i, 0), TextEditor::DocPos(i + 1, 0));
	};

	changes.insertText(TextEditor::DocPos(0, 0), "insert at top\n");
	changes.insertText(TextEditor::DocPos(1024, 0), "insert past bottom");
	editor.ApplyChanges(changes, TextEditor::DocPos(1, 0));
}


//
//	Editor::applyValidatedCompoundTransaction
//

void Editor::applyValidatedCompoundTransaction() {
	TextEditor::Changes changes;

	for (size_t i = 0; i < editor.GetLineCount() - 2; i += 2) {
		changes.deleteText(TextEditor::DocPos(i, 0), TextEditor::DocPos(i + 1, 0));
	};

	changes.insertText(TextEditor::DocPos(0, 0), "insert at top\n");
	const auto validatedChanges = changes.validateAndOrder(editor);

	if (validatedChanges) {
		editor.ApplyChanges(
			validatedChanges.value(),
			validatedChanges.value().applyChangesToPosition(editor, TextEditor::DocPos(16, 0)));
	}
}


//
//	Editor::applyTransactionAggregation
//

void Editor::applyTransactionAggregation() {
	editor.StartTransactionAggregation();
	editor.SelectRegion(TextEditor::DocPos(0, 0), TextEditor::DocPos(4, 0));
	editor.IndentLines();
	editor.SelectRegion(TextEditor::DocPos(4, 0), TextEditor::DocPos(6, 0));
	editor.ToggleComments();
	editor.SelectRegion(TextEditor::DocPos(6, 0), TextEditor::DocPos(8, 0));
	editor.SelectionToUpperCase();
	editor.InsertSectionText(TextEditor::DocPos(0, 0), "Insert Some Text\n");
	editor.EndTransactionAggregation();
}


//
//	Editor::loadWString
//

void Editor::loadWString() {
	static const std::wstring text = LR"(// Demo C++ Code

// loaded from std::wstring

// €€€€€€€
// äÄöÖüÜß

#include <iostream>
#include <random>
#include <vector>

int main(int, char**) {
	std::random_device rd;
	std::mt19937 gen(rd());
	std::uniform_int_distribution<> distrib(0, 1000);
	std::vector<int> numbers;

	for (auto i = 0; i < 100; i++) {
		numbers.emplace_back(distrib(gen));
	}

	for (auto n : numbers) {
		std::cout << n << std::endl;
	}

	return 0;
}
)";

	editor.SetText(text);
}


//
//	Editor::loadU8String
//

#if (defined(_MSVC_LANG) && _MSVC_LANG >= 202002L) || (__cplusplus >= 202002L)

void Editor::loadU8String() {
	static const std::u8string text = u8R"(// Demo C++ Code

// loaded from std::u8string

// €€€€€€€
// äÄöÖüÜß

#include <iostream>
#include <random>
#include <vector>

int main(int, char**) {
	std::random_device rd;
	std::mt19937 gen(rd());
	std::uniform_int_distribution<> distrib(0, 1000);
	std::vector<int> numbers;

	for (auto i = 0; i < 100; i++) {
		numbers.emplace_back(distrib(gen));
	}

	for (auto n : numbers) {
		std::cout << n << std::endl;
	}

	return 0;
}
)";

	editor.SetText(text);
}

#endif


//
//	Editor::loadU16String
//

void Editor::loadU16String() {
	static const std::u16string text = uR"(// Demo C++ Code

// loaded from std::u16string

// €€€€€€€
// äÄöÖüÜß

#include <iostream>
#include <random>
#include <vector>

int main(int, char**) {
	std::random_device rd;
	std::mt19937 gen(rd());
	std::uniform_int_distribution<> distrib(0, 1000);
	std::vector<int> numbers;

	for (auto i = 0; i < 100; i++) {
		numbers.emplace_back(distrib(gen));
	}

	for (auto n : numbers) {
		std::cout << n << std::endl;
	}

	return 0;
}
)";

	editor.SetText(text);
}


//
//	Editor::loadU32String
//

#ifdef IMGUI_USE_WCHAR32

void Editor::loadU32String() {
	static const std::u32string text = UR"(// Demo C++ Code

// loaded from std::u32string

// €€€€€€€
// äÄöÖüÜß

#include <iostream>
#include <random>
#include <vector>

int main(int, char**) {
	std::random_device rd;
	std::mt19937 gen(rd());
	std::uniform_int_distribution<> distrib(0, 1000);
	std::vector<int> numbers;

	for (auto i = 0; i < 100; i++) {
		numbers.emplace_back(distrib(gen));
	}

	for (auto n : numbers) {
		std::cout << n << std::endl;
	}

	return 0;
}
)";

	editor.SetText(text);
}

#endif


//
//	Editor::loadVectorOfStrings
//

void Editor::loadVectorOfStrings() {
	static const std::vector<std::string_view> text = {
		"// Demo C++ Code",
		"#include <iostream>",
		"#include <random>",
		"#include <vector>",
		"",
		"int main(int, char**) {",
		"	std::random_device rd;",
		"	std::mt19937 gen(rd());",
		"	std::uniform_int_distribution<> distrib(0, 1000);",
		"	std::vector<int> numbers;",
		"",
		"	for (auto i = 0; i < 100; i++) {",
		"		numbers.emplace_back(distrib(gen));",
		"	}",
		"",
		"	for (auto n : numbers) {",
		"		std::cout << n << std::endl;",
		"	}",
		"",
		"	return 0;",
		"}"
	};

	editor.SetText(text);
}


//
//	Editor::loadVectorOfWStrings
//

void Editor::loadVectorOfWStrings() {
	static const std::vector<std::wstring_view> text = {
		L"// Demo C++ Code",
		L"",
		L"// loaded from std::vector<std::wstring_view>",
		L"",
		L"// €€€€€€€",
		L"// äÄöÖüÜß",
		L"",
		L"#include <iostream>",
		L"#include <random>",
		L"#include <vector>",
		L"",
		L"int main(int, char**) {",
		L"	std::random_device rd;",
		L"	std::mt19937 gen(rd());",
		L"	std::uniform_int_distribution<> distrib(0, 1000);",
		L"	std::vector<int> numbers;",
		L"",
		L"	for (auto i = 0; i < 100; i++) {",
		L"		numbers.emplace_back(distrib(gen));",
		L"	}",
		L"",
		L"	for (auto n : numbers) {",
		L"		std::cout << n << std::endl;",
		L"	}",
		L"",
		L"	return 0;",
		L"}"
	};

	editor.SetText(text);
}


//
//	Editor::loadVectorOfU8Strings
//

#if (defined(_MSVC_LANG) && _MSVC_LANG >= 202002L) || (__cplusplus >= 202002L)

void Editor::loadVectorOfU8Strings() {
	static const std::vector<std::u8string_view> text = {
		u8R"(// Demo C++ Code)",
		u8R"()",
		u8R"(// loaded from std::vector<std::u8string_view>)",
		u8R"()",
		u8R"(// €€€€€€€)",
		u8R"(// äÄöÖüÜß)",
		u8R"()",
		u8R"(#include <iostream>)",
		u8R"(#include <random>)",
		u8R"(#include <vector>)",
		u8R"()",
		u8R"(int main(int, char**) {)",
		u8R"(	std::random_device rd;)",
		u8R"(	std::mt19937 gen(rd());)",
		u8R"(	std::uniform_int_distribution<> distrib(0, 1000);)",
		u8R"(	std::vector<int> numbers;)",
		u8R"()",
		u8R"(	for (auto i = 0; i < 100; i++) {)",
		u8R"(		numbers.emplace_back(distrib(gen));)",
		u8R"(	})",
		u8R"()",
		u8R"(	for (auto n : numbers) {)",
		u8R"(		std::cout << n << std::endl;)",
		u8R"(	})",
		u8R"()",
		u8R"(	return 0;)",
		u8R"(})"
	};

	editor.SetText(text);
}

#endif


//
//	Editor::loadVectorOfU16Strings
//

void Editor::loadVectorOfU16Strings() {
	static const std::vector<std::u16string_view> text = {
		uR"(// Demo C++ Code)",
		uR"()",
		uR"(// loaded from std::vector<std::u16string_view>)",
		uR"()",
		uR"(// €€€€€€€)",
		uR"(// äÄöÖüÜß)",
		uR"()",
		uR"(#include <iostream>)",
		uR"(#include <random>)",
		uR"(#include <vector>)",
		uR"()",
		uR"(int main(int, char**) {)",
		uR"(	std::random_device rd;)",
		uR"(	std::mt19937 gen(rd());)",
		uR"(	std::uniform_int_distribution<> distrib(0, 1000);)",
		uR"(	std::vector<int> numbers;)",
		uR"()",
		uR"(	for (auto i = 0; i < 100; i++) {)",
		uR"(		numbers.emplace_back(distrib(gen));)",
		uR"(	})",
		uR"()",
		uR"(	for (auto n : numbers) {)",
		uR"(		std::cout << n << std::endl;)",
		uR"(	})",
		uR"()",
		uR"(	return 0;)",
		uR"(})"
	};

	editor.SetText(text);
}


//
//	Editor::loadVectorOfU32Strings
//

#ifdef IMGUI_USE_WCHAR32

void Editor::loadVectorOfU32Strings() {
	static const std::vector<std::u32string_view> text = {
		UR"(// Demo C++ Code)",
		UR"()",
		UR"(// loaded from std::vector<std::u16string_view>)",
		UR"()",
		UR"(// €€€€€€€)",
		UR"(// äÄöÖüÜß)",
		UR"()",
		UR"(#include <iostream>)",
		UR"(#include <random>)",
		UR"(#include <vector>)",
		UR"()",
		UR"(int main(int, char**) {)",
		UR"(	std::random_device rd;)",
		UR"(	std::mt19937 gen(rd());)",
		UR"(	std::uniform_int_distribution<> distrib(0, 1000);)",
		UR"(	std::vector<int> numbers;)",
		UR"()",
		UR"(	for (auto i = 0; i < 100; i++) {)",
		UR"(		numbers.emplace_back(distrib(gen));)",
		UR"(	})",
		UR"()",
		UR"(	for (auto n : numbers) {)",
		UR"(		std::cout << n << std::endl;)",
		UR"(	})",
		UR"()",
		UR"(	return 0;)",
		UR"(})"
	};

	editor.SetText(text);
}

#endif
