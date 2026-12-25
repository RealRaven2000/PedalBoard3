# Warn users before destructive actions

One click on *Reset Default* could delete the saved default board while the current setup stayed on screen. The loss only became obvious after restarting PedalBoard. In the colour scheme editor, clicking the × beside *Save* immediately deleted the selected scheme.

Use this issue to track commands that can erase or overwrite saved work without an easy way to undo the change. Add further cases below as we find them.

## Implemented in 3.0pre60 — ready to test

- [ ] *File → Clear Default Board…* replaces *Reset Default*. Check that the warning explains what happens on the next launch and shows the planned backup folder. Cancelling must leave the default intact. Confirming should move the saved default to a backup that can be opened and restored with *File → Save As Default*.
- [ ] *File → Save As Default* should back up the previous default before replacing it. If the backup fails, the original must remain intact.
- [ ] *Delete selected colour scheme* should name the scheme and warn that deletion is permanent. Verify that *Cancel*, Escape, Enter and closing the dialog preserve the scheme. Only *Delete* should remove it.

## Further cases to investigate

- [ ] Open a board with missing plugins, then try to save over the original. Check whether PedalBoard warns before losing the missing plugins’ settings and connections.

For each new case, record the command, what can be lost, and how to reproduce it with a disposable copy.
