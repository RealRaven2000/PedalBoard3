# PedalBoard connection handling

This specification describes the proposed routing-board behavior. The mockups
illustrate the interaction. The current build supports cable selection and
deletion, plus Shift-drag from an output to connect consecutive channels.

## Ports and cables

- Audio ports show an inward-facing semicircle at the plug-in edge, with or
  without a cable attached.
- The circular hit area extends around the edge. Hovering over the port lights
  up the full circle.
- Committed connections use the original smooth cable style. A cable meets its
  semicircular port visibly at each end.
- A mono drag connects one output channel to one input channel. Audio and
  parameter/MIDI connections retain their existing type rules.

## Stereo connections

- Show a circular **(=)** handle beside the labels for each available stereo
  pair. An unconnected handle is light gray with a dotted outline.
- Start the drag from either an input pair or an output pair. Highlight every
  compatible **(=)** handle on the opposite side of the connection. Give the
  target under the pointer a stronger highlight.
- Use a single preview line while dragging. On a valid drop, connect left to
  left and right to right and display two ordinary cables. Treat the two
  connections as one operation so an invalid channel leaves the entire route
  as it was.
- A stereo handle accepts only a compatible stereo pair. A mono port does not
  highlight or accept the drop. Use an individual channel port to route one
  channel, or an explicit stereo-to-mono processor to combine both channels.
- Use the plug-in or device channel layout to identify pairs. Where the
  layout distinguishes a main stereo bus from a sidechain, each eligible pair
  gets its own handle. Adjacent pins alone do not establish a stereo pair.

![Stereo routing mockup showing idle ports, a drag with eligible targets
highlighted, and the two cables after a drop](mockups/stereo-routing-mockup.png)

## Rerouting and cable order

- Hover over a cable close to its input to reveal a grab area on the cable
  itself, with room between that area and the port. Dragging here identifies
  the cable and moves its input end in the preview. Its output stays fixed.
- If cables overlap at the grab area, pick the topmost cable under the
  pointer. Other cables feeding the same input stay connected.
- **Ctrl+click** an exposed segment to raise that cable above all other cables.
  The new order controls both drawing and hit-testing. Raising a cable changes
  its display order only. A plain click still toggles cable selection.
- During a reroute, keep the original audio route active until a compatible
  drop succeeds. Dropping on empty space or an incompatible port cancels the
  move and restores the original display. Dropping back on the original input
  leaves it in place.
- The existing **Edit → Delete selected connection(s)** command and its
  Delete and Backspace shortcuts remain the way to remove selected cables.

![Cable rerouting mockup showing the grab area near the input and the top cable
being dragged while the other cable stays connected](mockups/cable-reroute-mockup.png)

## Acceptance scenarios

| Action | Expected result |
| --- | --- |
| Hover over an unconnected mono port | The inward semicircle lights up as a full circle. |
| Drag from a stereo output, then try the reverse from a stereo input | Only compatible input pairs light up in the first case, and only compatible output pairs in the second. |
| Drop a stereo drag on a mono input or output | The drop creates no connection. |
| Drop on a stereo pair when either channel fails validation | Neither channel is added. |
| Drop on a compatible stereo pair | The board shows two smooth cables in channel order, with a visible semicircular endpoint on each. |
| Grab where two cables converge on an input | The topmost cable follows the pointer. The other cable stays connected. |
| Ctrl+click the lower cable on an exposed segment, then grab at the overlap | The raised cable is now drawn on top and takes the drag. |
| Release a reroute over an invalid target | The original connection remains in place. |
| Insert Pro-Q 4 between Audio Input and ARC 4 | Reroute the two ARC 4 input ends to Pro-Q 4, then connect Pro-Q 4's stereo output pair to ARC 4. Any unrelated branches from Audio Input remain connected. |

## Open decisions

- How to select and reroute an existing stereo pair in one gesture when
  several routes share its ports. The per-cable grab area remains available
  for individual channels.
- How to reach a cable that is completely obscured and has no exposed segment
  for Ctrl+click.
- Whether to support grabbing near a cable's output to change its source, and
  whether to save cable drawing order with a patch.
