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
//	TextEditorShell
//

//	Contributed by Pascal Thomet (https://github.com/pthom)

struct TextEditorShell {
	static bool isNameStart(ImWchar c) {
		return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
	}

	static bool isNameChar(ImWchar c) {
		return isNameStart(c) || (c >= '0' && c <= '9');
	}

	static bool isSpecialParameter(ImWchar c) {
		// $0-$9, $@, $*, $#, $?, $$, $!, $-
		return (c >= '0' && c <= '9') || c == '@' || c == '*' || c == '#' || c == '?' || c == '$' || c == '!' ||
			c == '-';
	}

	static bool isWordJoiner(ImWchar c) {
		// codepoints that don't end a word when a name follows (for-each-ref, configure.in, /usr/bin, a#b)
		return c == '-' || c == '.' || c == '/' || c == '#';
	}

	static TextEditor::Iterator skipWord(TextEditor::Iterator i, TextEditor::Iterator end) {
		while (i < end) {
			if (isNameChar(*i)) {
				i++;

			} else if (isWordJoiner(*i)) {
				auto next = i;

				if (++next < end && isNameChar(*next)) {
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

	static TextEditor::Iterator tokenize(TextEditor::Iterator start, TextEditor::Iterator end, TextEditor::Color& color) {
		TextEditor::Iterator i = start;
		const auto c = *i;
		i++;

		if (c == '\\') {
			// an escaped codepoint never starts a string, a comment or a variable (it\'s, \#, \$)
			if (i < end) {
				i++;
			}

			color = TextEditor::Color::punctuation;
			return i;

		} else if (c == '$' && i < end) {
			if (*i == '{') {
				// parameter expansion (${name}, ${#name}, ${name:-${other}})
				int depth = 0;

				while (i < end) {
					if (*i == '{') {
						depth++;

					} else if (*i == '}') {
						depth--;
					}

					i++;

					if (depth == 0) {
						break;
					}
				}

				color = TextEditor::Color::preprocessor;
				return i;

			} else if (isNameStart(*i)) {
				// variable ($name)
				while (i < end && isNameChar(*i)) {
					i++;
				}

				color = TextEditor::Color::preprocessor;
				return i;

			} else if (isSpecialParameter(*i)) {
				// positional or special parameter ($1, $@, $#)
				i++;
				color = TextEditor::Color::preprocessor;
				return i;
			}

		} else if (c == '-' && i < end && (*i == '-' || isNameStart(*i))) {
			// option (-n, --in-place)
			while (i < end && *i == '-') {
				i++;
			}

			color = TextEditor::Color::identifier;
			return skipWord(i, end);

		} else if (c >= '0' && c <= '9') {
			// number in another base (16#ff, 2#1010)
			while (i < end && *i >= '0' && *i <= '9') {
				i++;
			}

			auto next = i;

			if (i < end && *i == '#' && ++next < end && isNameChar(*next)) {
				while (next < end && isNameChar(*next)) {
					next++;
				}

				color = TextEditor::Color::number;
				return next;
			}

		} else if (isNameStart(c)) {
			// a word that continues after a name (for-each-ref) is not a keyword
			auto nameEnd = i;

			while (nameEnd < end && isNameChar(*nameEnd)) {
				nameEnd++;
			}

			auto wordEnd = skipWord(nameEnd, end);

			if (wordEnd != nameEnd) {
				color = TextEditor::Color::identifier;
				return wordEnd;
			}
		}

		// command substitution, arithmetic expansion, ANSI-C quoting ($(, $((, $')
		// and plain names are left to the other rules
		return start;
	}

	static TextEditor::Language* getDefinition() {
		static bool initialized = false;
		static TextEditor::Language language;

		if (!initialized) {
			language.singleLineComment = "#";
			language.hasSingleQuotedStrings = true;
			language.hasDoubleQuotedStrings = true;
			language.stringEscape = '\\';

			static const char* const keywords[] = {
				"break", "case", "continue", "do", "done", "elif", "else", "esac", "exit", "fi", "for", "if", "in",
				"return", "select", "then", "time", "until", "while"
			};

			static const char* const declarations[] = {
				"alias", "declare", "export", "function", "let", "local", "readonly", "typeset", "unset"
			};

			for (auto& keyword : keywords) { language.keywords.insert(keyword); }
			for (auto& declaration : declarations) { language.declarations.insert(declaration); }

			language.keywordBlocks.emplace_back("if", "fi");
			language.keywordBlocks.emplace_back("if", "elif");
			language.keywordBlocks.emplace_back("if", "else");
			language.keywordBlocks.emplace_back("elif", "fi");
			language.keywordBlocks.emplace_back("elif", "else");
			language.keywordBlocks.emplace_back("else", "fi");
			language.keywordBlocks.emplace_back("for", "done");
			language.keywordBlocks.emplace_back("while", "done");

			language.isPunctuation = TextEditorC::isPunctuation;
			language.getIdentifier = TextEditorC::getIdentifier;
			language.getNumber = TextEditorC::getNumber;
			language.customTokenizer = tokenize;
			initialized = true;
		}

		return &language;
	}
};
