# Live stereo routing, plug-in insertion, and Quick Unpatch

## Why

Moving an existing cable used to mean deleting it and then drawing a replacement. That forced a gap in playback. Keep the original route live while the user drags so they can audition an effect on the music already playing and take it out again in the same session.

## Workflow

### Connect or reroute a stereo pair

- Drag from **(=)** on either end to connect a stereo pair. These handles use a fixed green colour across all themes. Each channel still has its own semicircular port and ordinary cable. Port labels use **ST**, **L**, and **R** where applicable.
- Hover over a cable to reveal its grip. The side of the midpoint where you grab determines which end comes loose. **Shift-drag** a cable to move both channels of a stereo route together.
- The existing route carries audio during the drag. A compatible drop commits the new route, an empty-board drop disconnects it, and an incompatible drop or cancellation restores the original display.
- Tap or click a cable to raise its stereo pair and select the individual channel. Right-click or hold an audio cable for 500 ms to open the context menu and disconnect either channel or the complete pair.

> Screenshot to add — Stereo handles and the cable grip near the midpoint, with the hover arrow visible.

### Insert an effect while audio plays

Drag from a connected **(=)** to the new plug-in’s **(+)**. The selected branch and compatible insert targets light up in orange. Dropping on **(+)** replaces the original stereo pair with two stereo legs in a single graph update. If several routes share the starting handle, the topmost cable selects the branch. **Ctrl+click** a cable to raise its branch before dragging.

> Screenshot to add — Dragging an existing stereo route onto AMEK EQ 250, with the affected cables and the **(+)** target highlighted in orange.

> Screenshot to add — The resulting chain with AMEK EQ 250 inserted between Pro-Q 4 and ARC 4.

### Quick Unpatch

On a module with one complete main stereo route in and one out, the **(+)** is light pink at rest and becomes a red **×** on hover. Click it to remove the two stereo legs and reconnect the surrounding plug-ins in one graph update. The module stays on the board, and unrelated branches and sidechains stay connected. If the direct stereo route already exists, it is retained without duplicate cables.

The insert control becomes an orange undo arrow after Quick Unpatch. Click it again to restore the original routing before the next connection change.

> Screenshot to add — The light-pink **(+)** at rest and the red **×** on hover.

> Screenshot to add — The direct route after Quick Unpatch, with the unpatched module still on the board.

## Verification

- Studio testing on Windows x64 **3.0.0pre11** confirmed stereo rerouting, live insertion, and Quick Unpatch without an audible interruption in the tested chain.
- Automated checks covered midpoint grabs, topmost-branch selection, insertion into a 24-channel destination, preserving sidechains, avoiding duplicate direct cables, and keeping the original route when an edit is rejected.
