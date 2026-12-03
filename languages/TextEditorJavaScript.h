//	TextEditor - A syntax highlighting text editor for Dear ImGui.
//	Copyright (c) 2024-2026 Johan A. Goossens. All rights reserved.
//
//	This work is licensed under the terms of the MIT license.
//	For a copy, see <https://opensource.org/licenses/MIT>.


#pragma once


//
//	Include files
//

#include "TextEditorC.h"


//
//	TextEditorJavaScript
//

//	Contributed by Pascal Thomet (https://github.com/pthom)

struct TextEditorJavaScript {
	static bool isIdentifierChar(ImWchar c) {
		// JavaScript identifiers may contain dollar signs (e.g. $element)
		return TextEditor::CodePoint::isXidContinue(c) || c == '$';
	}

	static TextEditor::Iterator getIdentifier(TextEditor::Iterator start, TextEditor::Iterator end) {
		TextEditor::Iterator i = start;

		if (i < end && (TextEditor::CodePoint::isXidStart(*i) || *i == '$')) {
			i++;

			while (i < end && isIdentifierChar(*i)) {
				i++;
			}
		}

		return i;
	}

	static bool isDigit(ImWchar c, int base) {
		if (base == 16) {
			return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');

		} else {
			return c >= '0' && c < static_cast<ImWchar>('0' + base);
		}
	}

	static TextEditor::Iterator skipDigits(TextEditor::Iterator i, TextEditor::Iterator end, int base) {
		// underscores are allowed between digits (1_000_000)
		while (i < end) {
			if (isDigit(*i, base)) {
				i++;

			} else if (*i == '_') {
				auto next = i;

				if (++next < end && isDigit(*next, base)) {
					i = next;

				} else {
					break;
				}

			} else {
				break;
			}
		}

		return i;
	}

	static TextEditor::Iterator getNumber(TextEditor::Iterator start, TextEditor::Iterator end) {
		TextEditor::Iterator i = start;
		auto next = i;
		next++;

		if (*i == '0' && next < end && (*next == 'x' || *next == 'X' || *next == 'o' || *next == 'O' || *next == 'b' || *next == 'B')) {
			// 0xff, 0o17 or 0b101
			const int base = (*next == 'x' || *next == 'X') ? 16 : ((*next == 'o' || *next == 'O') ? 8 : 2);
			auto digits = next;
			digits++;

			if (digits < end && isDigit(*digits, base)) {
				i = skipDigits(digits, end, base);

			} else {
				return next;
			}

		} else {
			// 12, 1.5, .5 or 1.
			if (isDigit(*i, 10)) {
				i = skipDigits(i, end, 10);
			}

			if (i < end && *i == '.') {
				auto fraction = i;
				fraction++;

				if (fraction < end && isDigit(*fraction, 10)) {
					i = skipDigits(fraction, end, 10);

				} else if (i != start) {
					i = fraction;
				}
			}

			if (i == start) {
				return start;
			}

			// exponent is only consumed if digits follow (1e3, 1.5e-3)
			if (i < end && (*i == 'e' || *i == 'E')) {
				auto exponent = i;
				exponent++;

				if (exponent < end && (*exponent == '+' || *exponent == '-')) {
					exponent++;
				}

				if (exponent < end && isDigit(*exponent, 10)) {
					i = skipDigits(exponent, end, 10);
				}
			}
		}

		// BigInt suffix (123n)
		if (i < end && *i == 'n') {
			i++;
		}

		return i;
	}

	static TextEditor::Iterator getQualifiedSeparator(TextEditor::Iterator start, TextEditor::Iterator end) {
		// member access (a.b) and optional chaining (a?.b, but not the conditional a?.5:1)
		TextEditor::Iterator i = start;

		if (*i == '?') {
			i++;

			if (i >= end || *i != '.') {
				return start;
			}

			auto next = i;
			next++;

			if (next < end && isDigit(*next, 10)) {
				return start;
			}
		}

		if (*i != '.') {
			return start;
		}

		i++;
		return i;
	}

	static TextEditor::Iterator tokenize(TextEditor::Iterator start, TextEditor::Iterator end, TextEditor::Color& color) {
		// regular expressions (comments starting with a slash are already handled)
		if (*start != '/') {
			return start;
		}

		TextEditor::Iterator i = start;
		i++;

		if (i >= end) {
			return start;
		}

		// a slash after an operand is a division (a/b), and so is a slash between spaces (a / b)
		if (start.hasPrevious()) {
			const auto previous = start.previous();

			if (isIdentifierChar(previous) || previous == ')' || previous == ']' || previous == '}') {
				return start;
			}

			if (TextEditor::CodePoint::isWhiteSpace(previous) && TextEditor::CodePoint::isWhiteSpace(*i)) {
				return start;
			}
		}

		// find the closing slash on this line (skipping escaped codepoints and character classes)
		bool inClass = false;

		while (i < end) {
			const auto c = *i;
			i++;

			if (c == '\\') {
				if (i < end) {
					i++;
				}

			} else if (c == '[') {
				inClass = true;

			} else if (c == ']') {
				inClass = false;

			} else if (c == '/' && !inClass) {
				// flags (e.g. /x/gi)
				while (i < end && isIdentifierChar(*i)) {
					i++;
				}

				color = TextEditor::Color::string;
				return i;
			}
		}

		// no closing slash: this is a division
		return start;
	}

	static const TextEditor::Language* getDefinition() {
		static bool initialized = false;
		static TextEditor::Language language;

		if (!initialized) {
			language.name = "JavaScript";
			language.singleLineComment = "//";
			language.commentStart = "/*";
			language.commentEnd = "*/";
			language.hasSingleQuotedStrings = true;
			language.hasDoubleQuotedStrings = true;
			language.otherStringStart = "`";
			language.otherStringEnd = "`";
			language.stringEscape = '\\';

			static const char* const keywords[] = {
				"async", "await", "break", "case", "catch", "continue", "debugger", "default", "delete", "do", "else",
				"export", "extends", "false", "finally", "for", "if", "import", "in", "instanceof", "new", "null",
				"return", "super", "switch", "this", "throw", "true", "try", "typeof", "undefined", "void", "while",
				"with", "yield"
			};

			static const char* const declarations[] = {
				"class", "const", "enum", "function", "let", "static", "var"
			};

			for (auto& keyword : keywords) { language.keywords.insert(keyword); }
			for (auto& declaration : declarations) { language.declarations.insert(declaration); }

			language.isWord = isIdentifierChar;
			language.isPunctuation = TextEditorC::isPunctuation;
			language.getIdentifier = getIdentifier;
			language.getNumber = getNumber;
			language.getQualifiedSeparator = getQualifiedSeparator;
			language.customTokenizer = tokenize;
			initialized = true;
		}

		return &language;
	}
};
