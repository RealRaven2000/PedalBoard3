# Reorder Plugins in the Signal Chain

## Objective

Make it quick to audition two processing orders while audio is playing,
without manually disconnecting and reconnecting either plugin.

[Approved interactive cable-routing prototype](https://realraven2000.github.io/PedalBoard3/cable-routing/)

## Controls

- Add flat left and right arrow buttons between the MIDI mappings and bypass
  controls. Use the existing SVG-based flat button style from #9.
- The left arrow exchanges the plugin with a connected upstream processor.
  The right arrow exchanges it with a connected downstream processor. The
  arrows are purple when available and grey when no valid exchange exists.
- Hide both exchange arrows on processors without audio outputs, such as the
  built-in VU Meter. Centre the remaining MIDI mappings control between the
  editor and bypass controls.
- When several processors are connected in the same direction, prefer the
  valid neighbour whose connection is closest to horizontal. Use the distance
  between their centres as the tie-breaker.
- Show a dashed selection border around the plugin while its arrow is pressed.
  After the exchange, the border follows that plugin to its new position and
  remains visible briefly. A cancelled press leaves the graph untouched.

## Routing behaviour

- An exchange requires a complete stereo connection between the two processors'
  main stereo buses. Audio input and output devices are unavailable as exchange
  partners. Respect the optional stereo grouping from #7.
- Apply the new routing in a single validated audio graph update, retaining
  each processor's identity, parameters, presets, mappings and bypass state.
- Swap the two processors' positions on the canvas and persist the new positions
  with the patch. Recalculate cable routes using the existing #6 logic.
- Incoming connections to either processor's main stereo input follow the new
  first processor. Outgoing connections from either processor's main stereo
  output follow the new last processor. Preserve their original channel
  assignments, including any individually connected channels.
- Preserve unrelated connections, auxiliary buses, sidechains and MIDI or
  parameter mappings. Disable exchanges that would create a feedback loop or
  collapse distinct connections into one.

### Branch example

Before exchanging A and B:

```text
Input → A → B → Output
        └──→ C
```

After exchanging them:

```text
Input → B → A → Output
            └──→ C
```

The branch to C leaves the last processor of the exchanged pair. If it
originally leaves B, it moves to A after the exchange.

## Acceptance criteria

- Exchange two adjacent stereo processors in both directions while audio plays.
- Confirm the physical positions and dashed outline follow the exchange.
- Confirm the available arrows update when routing or plugin positions change.
- Verify lateral neighbour preference in a branched chain, incoming and outgoing
  branch handling, preserved channel assignments and unrelated connections.
- Reject an incomplete stereo connection, duplicate routes or a feedback loop
  without altering the patch.
- Save and reopen the patch with the exchanged signal flow and layout.
