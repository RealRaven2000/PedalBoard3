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
- Shorten the words **Stereo**, **Left**, and **Right** in supplied port names
  to **ST**, **L**, and **R**. Keep the rest of the name, so **Stereo In** becomes
  **ST In** and **Stereo Side Chain** becomes **ST Side Chain**. Show the full
  supplied name on hover. The **(=)** and **(+)** handles use their symbols
  alone.

## Stereo connections

- Show a circular **(=)** handle beside the labels for each available stereo
  pair. Use a fixed green fill, outline and symbol across all colour schemes,
  including disconnected pairs, with stronger highlighting for active targets.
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

Today, moving a cable to another input requires deleting it and then drawing a
replacement. Audio stops flowing through that route between those two actions.
Keeping the original route live during the drag removes that forced gap.

- Hover anywhere along the exposed cable to reveal the grip. Each half of the
  cable pulls out the nearer end, so the two grab zones meet at the midpoint.
  An exact tie picks the left end. The other end stays fixed.
- The elongated grip has one to three ridges according to the available space
  and an even border. A triangle inside the grip shows the pull direction on
  hover and disappears when the drag begins.
- If cables overlap at the grab area, pick the topmost cable under the
  pointer. Other cables feeding the same input stay connected.
- Click or tap an exposed segment to raise its stereo pair and toggle selection
  of the clicked channel. **Ctrl+click** raises the pair without changing its
  selection. The new order controls both drawing and hit-testing and leaves
  the graph and signal-path colour priorities unchanged.
- Pulling a cable out of its input moves the loose end visually. The original
  route continues carrying audio until the drop is resolved, even when the
  pointer crosses empty space or an incompatible port.
- Highlight the live cable while it is being pulled, or both live cables when
  moving a stereo pair. Starting a new drag from **(=)** highlights the cables
  already attached to that pair to show the routing context.
- Dropping the loose end on a compatible input replaces the route in one audio
  graph update, with no intermediate state where the cable is disconnected.
  The goal is continuous playback through the edit.
- Releasing the loose end over empty space commits the disconnection. Dropping
  on an incompatible port, cancelling the drag, or returning to the original
  input leaves the original route active and restores the cable there.
- The existing **Edit → Delete selected connection(s)** command and its
  Delete and Backspace shortcuts remain the way to remove selected cables.

## Cable context menu

- Right-click an audio cable or hold it for 500 ms on a touchscreen to open a
  compact popup. Show source and destination plugin names in a purple caption
  bar with white text, and left-align the actions.
- Offer *Disconnect stereo pair*, *Disconnect left channel* and
  *Disconnect right channel*. Disable unavailable channels or pairs. A cable
  without stereo grouping can be disconnected individually.
- Apply the chosen disconnection in one audio graph edit. Escape or clicking
  outside dismisses the menu. A touch hold consumes the original tap.
- Keep caption-only plugin dragging, with enlarged touch targets for the
  grouped stereo routing and insert controls.

![Cable rerouting mockup showing the grab area near the input and the top cable
being dragged while the other cable stays connected](mockups/cable-reroute-mockup.png)

## Inserting a plug-in into a stereo route

- Place the stereo input **(=)** just inside the left edge and the stereo
  output **(=)** just inside the right edge, beside their channel pairs. Keep
  the individual semicircular mono ports on the edges for channel-by-channel
  routing. Centre the **(+)** insert handle beneath the title of a plug-in with
  a main stereo bus in both directions. Let the top of the handle slightly
  overlap the lower edge of the caption bar.
- Shift-drag either ordinary cable of an existing L/R route near its input or
  output to grab both channels. A plain cable drag moves one channel.
  Stereo is a routing gesture. The patch stores and draws two
  ordinary cables for each stereo leg.
- Show **(+)** dimmed at rest. Activate it when a stereo lead is pulled loose,
  or when a drag starts from an **(=)** handle with a complete stereo
  route. Highlight compatible insert targets, with a stronger highlight under
  the pointer. Dropping on another **(=)** still creates a direct connection.
- Colour the stereo branch being considered for insertion and its compatible
  **(+)** targets orange during the drag. The preview also turns orange over a
  valid **(+)** target. Committed cables use the normal audio colour.
- If a handle has several complete stereo routes, the topmost cable in the
  drawing order selects its stereo route. Highlight the two cables on that
  branch. Ctrl+click a cable to raise its branch for the next insert, or
  Shift-drag a cable on the desired branch to select it directly. Skip mono
  cables that have no matching partner on the same route.
- An existing route can lead to two distinct mono ports on the same plug-in.
  If the other end declares no matching stereo bus, use the existing cables
  when there is exactly one matching companion cable. Keep ambiguous or split
  routes intact. The Event Log reports rejected insert drops while logging is on.
- Remember the original source and destination of the lead regardless of which
  end was pulled loose. Inserting a plug-in uses the same signal order in both
  cases.
- On a valid drop onto **(+)**, connect the lead's original source to the
  insert plug-in's main stereo input. Connect the insert plug-in's main stereo
  output to the original destination. Preserve left and right on both legs.
- Keep the original route live while dragging and until both new stereo legs
  are validated and ready. Replace the original route with both legs in one
  audio graph update. If either leg fails validation or the drag is cancelled,
  keep the original route. Unrelated branches and sidechain routes stay in place.

![Stereo insert mockup showing the inactive insert handle, a drag from each
end of the original stereo lead, and the final routing](mockups/stereo-insert-mockup.png)

## Quick Unpatch

- When the main stereo input and main stereo output each carry exactly one
  complete route, the **(+)** is light pink at rest. On hover it shows a red
  **×** and a red outline. Dragging a lead still shows the normal insert targets.
- Click the **×** to remove the module's two main stereo legs and reconnect
  the upstream source directly to the downstream destination. Apply the edit in
  one graph update, preserve any direct cables that are already present, and
  leave the module and its unrelated connections in place.
- Immediately after Quick Unpatch, show an orange curved undo arrow (SVG) on
  that module's insert control. Click it again to restore the original stereo
  legs in one graph update, removing only the direct connections added by the
  Quick Unpatch. A subsequent routing edit invalidates the undo.
- A module whose main stereo ports are branched or partly connected has no
  quick-unpatch action. The existing **b** button bypasses processing with the
  wiring in place.

## Acceptance scenarios

| Action | Expected result |
| --- | --- |
| Hover over an unconnected mono port | The inward semicircle lights up as a full circle. |
| Connect a single channel on a plug-in with stereo handles | The edge mono port is still available. The inset **(=)** handle is a separate target. |
| Drag from a stereo output, then try the reverse from a stereo input | Only compatible input pairs light up in the first case, and only compatible output pairs in the second. |
| Drop a stereo drag on a mono input or output | The drop creates no connection. |
| Drop on a stereo pair when either channel fails validation | Neither channel is added. |
| Drop on a compatible stereo pair | The board shows two smooth cables in channel order, with a visible semicircular endpoint on each. |
| Grab where two cables converge on an input | The topmost cable follows the pointer. The other cable stays connected. |
| Ctrl+click the lower cable on an exposed segment, then grab at the overlap | The raised cable is now drawn on top and takes the drag. |
| Pull a cable loose and hold it over empty space | The loose end follows the pointer and audio continues through the original route while the drag is held. |
| Release the loose end over empty space | The original route disconnects on release. |
| Drop a loose end on a compatible input | The old route is replaced by the new route in a single graph update. Other routes continue to carry audio. |
| Drop a loose end on an incompatible port or cancel the drag | The original connection remains active and the cable returns to its input. |
| Drag from an unconnected **(=)** handle to start a new stereo lead | The **(+)** insert handles stay inactive. |
| Drag from a connected **(=)** handle with exactly one complete route and drop on **(+)** | Both old cables are replaced with four ordinary cables in one graph update. |
| Drag from an **(=)** handle with several complete routes | The branch containing the topmost stereo cable is highlighted. Dropping on **(+)** replaces only that branch. |
| Ctrl+click a cable on a different stereo branch, then drag from the shared **(=)** handle | The raised cable selects its branch for the insert. |
| Pull the stereo lead loose at ARC 4's input and drop it onto Pro-Q 4's **(+)** handle | Audio Input feeds Pro-Q 4's main stereo input and Pro-Q 4's main output feeds ARC 4. Both legs take effect together. Any unrelated branches from Audio Input remain connected. |
| Pull the same lead loose at its Audio Input output and drop it onto Pro-Q 4's **(+)** handle | The lead inserts the plug-in in the same source-to-destination order. |
| Try an insert whose output cannot feed the original destination | The **(+)** handle does not accept the drop. The direct stereo route stays active. |
| Click the red **×** on an eligible module | The four main stereo cables are replaced with a direct stereo pair. The module stays on the board. |
| Click the orange undo arrow on the just-unpatched module | Its original stereo legs are restored. Existing direct cables and unrelated branches are preserved. |
| Hover over **(+)** on a module with several branches on its main stereo input or output | The quick-unpatch **×** stays unavailable. |

## Open decisions

- How to select and reroute an existing stereo pair in one gesture when
  several routes share its ports. The per-cable grab area remains available
  for individual channels.
- How to reach a cable that is completely obscured and has no exposed segment
  for Ctrl+click.
- Whether to save cable drawing order with a patch.
