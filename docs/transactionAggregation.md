# Transaction Aggregation

In the TextEditor, every change made to a document creates a transaction that is placed on a stack allowing do/undo/redo to work. This in itself works great but sometimes you need to aggregate a number of transactions into a single one so it can be undone and redone in one step. The editor offers two mechanisms to achieve this.

## ApplyChanges

The ApplyChanges API call enables developers to provide a list of insert and delete changes that are executed as a single undoable transaction. The ApplyChanges expects an Changes object and an optional cursor position. It uses the following logic:

- A single change is expressed in a Change object and a list of changes in a Changes object.
- By default, ApplyChanges expects coordinates to be absolute as of the end of the previous change.
- ApplyChanges normalizes coordinates before executing each change. This might not have the desired effect but at least you don't get out-of-range crashes.
- To use absolute change coordinates that are all referring to the state before any changes are made, a helper member function is available in Changes (validateAndOrder) which validates coordinates, sorts them back to front and ensures changes don’t overlap. validateAndOrder returns a new list (ready to be used in ApplyChanges) on success or std::nullopt if coordinates are not valid or ranges are overlapping.
- ApplyChanges has an optional next cursor position which will be part of the total transaction. ApplyChanges expects this to be absolute after all changes are made. To use a before changes coordinate, a second helper function (applyChangesToPosition) is available in Changes to convert absolute before coordinates to absolute after coordinates.

Here’s code from the example app to test ApplyChanges by itself. It uses coordinates that are absolute after the preview change. It also demonstrates coordinate normalization (e.g. insert past bottom of document),

```c++
	TextEditor::Changes changes;

	for (size_t i = 0; i < 64; i++) {
		changes.deleteText(TextEditor::DocPos(i, 0), TextEditor::DocPos(i + 1, 0));
	};

	changes.insertText(TextEditor::DocPos(0, 0), "insert at top\n");
	changes.insertText(TextEditor::DocPos(1024, 0), "insert past bottom");
	editor.ApplyChanges(changes, TextEditor::DocPos(1, 0));
```

Here’s code from the example app to test ApplyChanges with absolute coordinates as of the start of the transaction. It uses the two helper functions mentioned above.

```c++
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
```

## StartTransactionAggregation and EndTransactionAggregation

The ApplyChanges mechanism is powerful but it limits the transactions to simple inserts and deletes. As the editor also offers higher level document change APIs like (de)indenting lines, moving lines, toggling comments and applying filters, a second mechanism was required to support aggregating any transactions into a single undoable transaction as well.

Developers can enclose a series of TextEditor API calls with StartTransactionAggregation and EndTransactionAggregation calls ensuring everything between them becomes a single transaction. Here's an example:

```c++
	editor.StartTransactionAggregation();
	editor.SelectRegion(TextEditor::DocPos(0, 0), TextEditor::DocPos(4, 0));
	editor.IndentLines();
	editor.SelectRegion(TextEditor::DocPos(4, 0), TextEditor::DocPos(6, 0));
	editor.ToggleComments();
	editor.SelectRegion(TextEditor::DocPos(6, 0), TextEditor::DocPos(8, 0));
	editor.SelectionToUpperCase();
	editor.InsertSectionText(TextEditor::DocPos(0, 0), "Insert Some Text\n");
	editor.EndTransactionAggregation();
```

The transaction aggregation engine enforces the following rules:

- Aggregated transactions must be entirely before or after calling the Render function.
- Aggregated transactions can also be entirely in application callbacks.
- If StartTransactionAggregation is called after a previous StartTransactionAggregation but before an EndTransactionAggregation, the aggregation is ignored (individual transactions will still be applied).
- If EndTransactionAggregation is called before StartTransactionAggregation, the aggregation is ignored (individual transactions will still be applied).
- If an aggregated transaction is still open at the start of Render, the aggregation is ignored (individual transactions will still be applied).
- If an aggregated transaction is still open at the end of Render, the aggregation is ignored (individual transactions will still be applied).
- If no transactions were executed at the time of EndTransactionAggregation, the aggregation is ignored.
- If calls to editor.Undo during the transaction aggregation block move the undo stack to before StartTransactionAggregation, the aggregation is ignored (individual transactions will still be applied).
