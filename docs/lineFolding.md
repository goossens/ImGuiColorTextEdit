# Line Folding

Line folding is an optional feature in TextEditor and it is based on a number of different block types
which are driven by rules specified in the Language object. Below is a description of each block type:

## Bracket-based Blocks

Bracket-based blocks are enclosed with parenthesis like (), square brackets like [] or curly braces like {}.
These are constructs typically seen in C-derived languages but the editor also applies them to other languages
since they may be used for data definition (e.g. JSON) or in expressions. Brackets can also be colored
hierarchically (3 colors changing in round-robin fashion based on level).

## Indentation-based Blocks

Some language (e.g. Python) use indentation to mark codeblock levels. The editor supports this through
a flag in the language definition.

## Keyword-based Blocks

Some languages (e.g. Lua) use keywords to mark the start and end of a codeblock. The editor supports
this through the language definition where keyword combination articulate the block start and end.

## Preprocessor-based Blocks

Some C-derived languages support preprocessing before compiling. The preprocessor has directives for
conditional compilation and the editor has an option to recognize preprocessor blocks through a flag
in the language definition.

## Comment Blocks

Multiline comments or subsequent single-line comments that stretch two or more lines are also
recognized as foldable blocks by the editor. Rules for comments are in the language definition.

## Section Blocks

In rare cases (e.g. Markdown), section markers (headings in the case of Markdown), can also be used
to fold text sections. This also needs to be setup in the Language object.

## Notes

Bracket, indentation, keyword and preprocessor block are also used to show codeblock lines on
the left side of the text to easily visualize the start and end of a codeblock.

Line folding markers optionally have an auto-hide feature (just like Visual Studio Code) that
hides the markers when the cursor is not over the marker area or line number (default is off).
