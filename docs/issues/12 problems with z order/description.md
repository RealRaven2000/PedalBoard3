Title:
Improve plugin editor activation and window focus behavior


# Bug: `e` button fails to bring existing plugin windows to the foreground

## Description

Since Pedalboard 2, clicking the `e` button for an already open plugin editor does not bring its window to the foreground.

This appears to be a regression in window Z-order or activation handling.

## Steps to reproduce

1. Click the `e` button to open a plugin editor.
2. Bring the main application window in front of the editor.
3. Click the same `e` button again.

## Actual behavior

The plugin editor remains behind the main application window. The user must use the Windows taskbar to bring it to the foreground.

## Expected behavior

Clicking the E button should:
- Open the plugin editor if it is closed.
- Restore the plugin editor if it is minimized.
- Bring the plugin editor to the foreground if it is already open.
- Give the plugin editor focus.

## Scope of investigation

- Check whether this regression affects all child windows or only plugin editors.
- Review window Z-order and activation handling introduced since Pedalboard 2.
- Verify behavior with multiple plugin editors open simultaneously.

## Potential feature enhancement: Open selected plugin editors

Consider adding a button to the Pedalboard desktop that opens the editors of all currently selected plugins in a single action.

### Proposed behavior

- Allow the user to select multiple plugins on the Pedalboard desktop.
- Provide an "Open Selected Editors" button.
- Open any selected plugin editors that are currently closed.
- Restore any selected plugin editors that are minimized.
- Bring all selected plugin editors to the foreground.
- Preserve existing editor window positions and sizes where possible.
- Avoid creating duplicate editor windows.

This would improve the workflow when configuring or comparing multiple plugins in a signal chain.

The feature could reuse the corrected window activation logic from this bug fix.

## Development notes

- Investigate and reproduce on the Nisha workstation.
- Treat the proposed feature as an optional enhancement, independent of the bug fix.