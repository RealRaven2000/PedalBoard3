# Bring an open plugin editor to the foreground when clicking `e`

When a plugin editor disappears behind the main PedalBoard window or another editor, clicking `e` on its module does nothing. On Windows I have to find the editor on the taskbar to bring it back. This has been a problem since PedalBoard 2.

## Steps to reproduce

1. Turn off *Windows on Top* and open a board with two plugins.
2. Click `e` on the first plugin and position its editor over part of the board.
3. Click the main window so it covers the editor, keeping the module's `e` button accessible.
4. Click `e` again. The editor stays behind the main window.
5. Repeat with the second editor covering the first, then with the first editor minimized.

## Expected behavior

Clicking `e` should open a closed editor or restore and activate the existing one. The editor should come to the foreground and receive keyboard focus without another click. Repeated clicks should preserve its position and size and never create a second instance.

With *Windows on Top* off, clicking another window should let it cover the editor again.

## Investigation and testing

The `e` handler in `PluginComponent::buttonClicked` skips the editor branch when `pluginWindow` already exists. The *Available Plugins* command in `MainPanel::perform` also brings its window forward only on creation. Check both paths on Windows.

Alternate between two editors and verify that the last one requested receives focus. Test a native VST3 editor and a generic editor, including keyboard input, minimize and restore, and closing and reopening each window.

## Separate enhancement

An *Open Selected Editors* command could reuse the existing multi-selection to open or restore all selected editors. Handle that separately from the single-editor fix.
