Current Patch Selector

<img width="343" height="136" alt="image" src="https://github.com/user-attachments/assets/2eb02fa3-6560-4b52-8efc-f29c33ea732a" />

Current Patch Organizer

<img width="512" height="456" alt="image" src="https://github.com/user-attachments/assets/ce39154e-d69c-4b6e-b8e8-a08e778c5cec" />


## Search and switch patches

Place the searchable patch selector in the bottom bar of the main editor, followed by the *Copy patch* icon and the *Manage patches* gear. Show the active patch name when the selector is closed. Move the old *+* and *−* commands into the manager and remove the redundant *<new patch>* entry.

- Click the selector to select the full name and open the complete patch list above it. Highlight the active patch.
- Filter by typing any part of a name, ignoring case. Show *No matching patches* when the result list is empty.
- Use ↑ and ↓ to move the highlight. Typing and moving the highlight leave the active board and its edits intact.
- Click a result or press Enter on a highlighted match to activate it and close the list. Enter with no matches leaves the active patch intact.
- Press Esc or click away to cancel the search and restore the active name.

## Manage patches

Click the gear to open the *Patch manager* above the bottom bar, anchored to the gear so the board stays visible. Highlight the active patch and show its name in the *Patch name* field below the list. Selecting a row activates that patch and updates the selector and name field. Click *Done* or the gear to close the panel.

Use four icon-only buttons across the top of the panel, in the following order. Give each a tooltip and accessible name.

1. *New empty patch* creates and selects a blank board.
2. *Copy patch* duplicates the active board, including unsaved edits, routing and plug-in settings. Give the copy a distinct name and select it in the same patch set. The shortcut beside the selector performs the same action in one click.
3. *Delete patch* asks for confirmation before removing the selected patch. Disable it when only one patch remains.
4. *Copy from default* creates and selects a separate patch from the startup default, preserving the working board and its edits.

## Rename the active patch

1. Click the gear. The active patch is already selected.
2. Click the *Patch name* field to select the full name. Type to replace it, or press ← or → to clear the selection and position the caret for a partial edit.
3. Keep the proposed name in the field until confirmed. Enable *OK* to its right only for a changed, nonblank name.
4. Click *OK* or press Enter to update the selected row and main selector together. Keep the same patch active and the manager open.
5. Esc in the field restores the original name and clears the text selection. A second Esc closes the manager. Closing with *Done* discards any unconfirmed rename.

## Create and edit Board B

Start with the default board. Click *Copy patch*, rename the selected copy *Board B* and confirm with *OK*. Close the manager and choose *Board B* from the bottom selector. Change a connection and adjust a plug-in setting. Switch back to the original and verify that its routing and settings are intact. Return to *Board B* and verify that both edits persist. Both patches must be available in the same patch set without opening another file.

[Interactive mockup](https://realraven2000.github.io/PedalBoard3/patch-selector/)