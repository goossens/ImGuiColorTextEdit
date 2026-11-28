# Key Mappings

## Background

From the start, the text editor had a fixed set of key mappings as described in the [README File](../README.md).
As more people integrated the editor in their projects, issues and pull requests were raised to fix one aspect
of the mappings to suite the integrator's needs. This led to a messy mix of approaches that needed to be
simplified and harmonized. As a result, key mappings are now configurable per TextEditor instance and below
are some use cases. The default key mappings are still the same as before.

## Add New Key Mappings

As an example, you want F13. F14 and F15 to also perform the cut, copy, paste functions. This can be achieved using:

```c++
	auto keyMappings = editor.GetKeyMappings();
	keyMappings.insertMapping(ImGuiKey_F13, false, TextEditor::Function::cut);
	keyMappings.insertMapping(ImGuiKey_F14, false, TextEditor::Function::copy);
	keyMappings.insertMapping(ImGuiKey_F15, true, TextEditor::Function::paste);
	editor.SetKeyMappings(keyMappings);
```

The parameters to the insertMapping member function are:
- The Dear ImGui style keychord you want to map (see imgui.h for details).
- A boolean flag that indicates if the keychord repeats using the standard Dear ImGui logic.
- A function to be performed in the editor (see the TextEditor::Function enum for available options).

The insertMapping will override previous keychord mappings if they are the same.

## Permanently Disable Key Mappings

As an example, you want to disable the built-in find/replace dialog and use your own solution. This can be achieved using:

```c++
	auto keyMappings = editor.GetKeyMappings();
	keyMappings.deleteMapping(ImGuiMod_Ctrl | ImGuiKey_F);
	keyMappings.deleteMapping(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_F);
	keyMappings.deleteMapping(ImGuiMod_Ctrl | ImGuiKey_G);
	editor.SetKeyMappings(keyMappings);
```

This does prevent the OpenFindReplaceWindow, CloseFindReplaceWindow, HasFindString, FindNext and FindAll
member functions from being called but I'm pretty sure integrators, who don't want to use the built-in
find/replace dialog, are smart enough to not call these functions.

The previous SetFindReplaceEnabled and IsFindReplaceEnabled member functions have been removed in
favor of the more generic key mapping mechanism.

## Temporarily Disable Key Mappings

As an example, you want to implement your own autocomplete UI and you need to temporarily
take away key mappings from the text editor. Theoretically this can be achieved using Dear ImGui's
ImGui::ShortCut and/or ImGui::SetItemKeyOwner mechanisms but you can also do it by temporarily adjusting
key mappings.

First you need to disable the autocomplete trigger and you only have to do this once.
```c++
	auto keyMappings = editor.GetKeyMappings();
	keyMappings.deleteMapping((ImGui::GetIO().ConfigMacOSXBehaviors ? ImGuiMod_Super : ImGuiMod_Ctrl) | ImGuiKey_Space);
	editor.SetKeyMappings(keyMappings);
```

Then every frame you want to temporarily disable some bindings, you do something like this:

```c++
	auto oldKeyMappings = editor.GetKeyMappings();

	auto newKeyMappings = oldKeyMappings;
	keyMappings.deleteMapping(ImGuiKey_Tab);
	keyMappings.deleteMapping(ImGuiKey_Enter);
	keyMappings.deleteMapping(ImGuiKey_KeypadEnter);
	keyMappings.deleteMapping(ImGuiKey_UpArrow);
	keyMappings.deleteMapping(ImGuiKey_DownArrow);

	editor.SetKeyMappings(newKeyMappings);
	editor.Render(...);
	editor.SetKeyMappings(oldKeyMappings);
```

## Key Mappings to Custom Functions

In case you want to map keychords to functions that are not predefined in TextEditor::Function,
you can mark them as custom functions and you need to register a callback to handle them.

```c++
	auto keyMappings = editor.GetKeyMappings();
	keyMappings.insertMapping(ImGuiKey_F13, false, TextEditor::Function::custom);
	keyMappings.insertMapping(ImGuiKey_F14, false, TextEditor::Function::custom);
	keyMappings.insertMapping(ImGuiKey_F15, false, TextEditor::Function::custom);
	editor.SetKeyMappings(keyMappings);

	editor.SetCustomFunctionCallback(std::function<[](ImGuiKeyChord keychord)> {
		if (keychord == ImGuiKey_F13) {
			// do something

		} else if (keychord == ImGuiKey_F14) {
			// do something

		} else if (keychord == ImGuiKey_F15) {
			// do something
		}

	});
```

Marking mappings as TextEditor::Function::custom without providing a custom function callback
has no effect.

## Gotchas

Note for emscripten/wasm/WebGPU users:

- If you instantiate a TextEditor BEFORE Dear ImGui is initialized, you will get COMPILE TIME shortcut definitions for some (non) MacOS specific modifier keys.
- To rectify this, call editor.ResetKeyMappings() after you initialize Dear ImGui to get RUNTIME shortcut definitions based on the current browser.
- If you instantiate a TextEditor AFTER Dear ImGui is initialized, there is no issue.
