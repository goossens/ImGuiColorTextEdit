//	TextEditor - A syntax highlighting text editor for Dear ImGui.
//	Copyright (c) 2024-2026 Johan A. Goossens. All rights reserved.
//
//	This work is licensed under the terms of the MIT license.
//	For a copy, see <https://opensource.org/licenses/MIT>.


#pragma once


//
//	TextEditorGcode
//

//	Contributed by Nathan Hartman (https://github.com/hartmannathan)

struct TextEditorGcode {
	static TextEditor::Iterator skipPosInteger(TextEditor::Iterator i, TextEditor::Iterator end) {
		while ((i < end) && TextEditor::CodePoint::isNumber(*i)) {
			i++;
		}

		return i;
	}

	static TextEditor::Iterator skipInteger(TextEditor::Iterator i, TextEditor::Iterator end) {
		if (i < end) {
			if (*i == '-') {
				i++;
			}

			i = skipPosInteger(i, end);
		}

		return i;
	}

	static TextEditor::Iterator skipReal(TextEditor::Iterator i, TextEditor::Iterator end) {
		i = skipInteger(i, end);

		if (i < end) {
			if (*i == '.') {
				i++;
			}

			i = skipPosInteger(i, end);
		}

		return i;
	}

	static TextEditor::Iterator tokenize(TextEditor::Iterator start, TextEditor::Iterator end, TextEditor::Color& color) {
		static constexpr auto colorGcode = TextEditor::Color::keyword;
		static constexpr auto colorMcode = TextEditor::Color::keyword;
		static constexpr auto colorXIcode = TextEditor::Color::customColor1;
		static constexpr auto colorYJcode = TextEditor::Color::customColor4;
		static constexpr auto colorZKcode = TextEditor::Color::customColor7;
		static constexpr auto colorTFScode = TextEditor::Color::customColor5;
		static constexpr auto colorOther = TextEditor::Color::customColor9;

		TextEditor::Iterator i = start;
		bool integerOnly = false;

		if (i >= end) {
			return end;
		}

		switch (*i) {
			case 'G':
				color = colorGcode;
				integerOnly = true;
				break;

			case 'M':
				color = colorMcode;
				integerOnly = true;
				break;

			case 'T':
				color = colorTFScode;
				integerOnly = true;
				break;

			case 'F': case 'S':
				color = colorTFScode;
				break;

			case 'X': case 'I': case 'U':
				color = colorXIcode;
				break;

			case 'Y': case 'J': case 'V':
				color = colorYJcode;
				break;

			case 'Z': case 'K': case 'W':
				color = colorZKcode;
				break;

			default:
				color = colorOther;
				break;
		}

		i++;

		if (integerOnly) {
			i = skipInteger(i, end);
		}
		else {
			i = skipReal(i, end);
		}

		return i;
	}

	static const TextEditor::Language* getDefinition() {
		static bool initialized = false;
		static TextEditor::Language language;

		if (!initialized) {
			language.name = "Gcode";
			language.commentStart = "(";
			language.commentEnd = ")";
			language.singleLineComment = ";";

			language.customTokenizer = tokenize;
			initialized = true;
		}

		return &language;
	}
};
