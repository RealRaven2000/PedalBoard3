# Improve cable routing and signal-path coloring

GitHub issue: https://github.com/RealRaven2000/PedalBoard3/issues/6

## Problem

In vertically stacked patches, the existing Bézier cables can run behind plugin
boxes for much of their length. This makes it difficult to trace a signal path
visually and to grab the desired cable for unplugging or rerouting. Parallel
branches also look identical when every audio cable uses the same color.

![Existing vertically stacked cables obscured by plugin boxes](plugin-overlaps.png)

## Proposed behaviour

- Preserve the compact, flowing appearance of the existing splines. Cable
  crossings and partial overlap are acceptable, including overlap between the
  channels of a stereo pair. Let paired cables touch on vertical legs and keep
  the horizontal clearance from plugin edges compact.
- Adjust the route when a plugin rectangle obscures a substantial part of a
  cable. Prefer the shortest smooth spline and add bends only when needed to
  pass around a plugin. Centre stereo pairs in the gap between boxes where
  both channels fit.
- Keep both channels of a stereo connection the same hue. When a stereo
  output splits into parallel branches, retain the established path's
  color and give each additional branch a distinguishable color. Propagate
  the branch color through subsequent plugins until it reaches an input
  belonging to an already established path. Give the longest connected
  processing chain leading to *Audio Output* priority for the configured
  default cable color, measured by signal-flow connections so moving plugin
  boxes does not change color priority.
- Use the topmost cable's color for the connection point at a shared pin.
  An isolated crossing or normal convergence at shared pins requires no
  additional color change.
- During dragging, update cables attached to connected plugins in real time.
  When moving an unconnected plugin, keep the existing cables stationary
  and recalculate their routes only when the plugin is dropped.

## Example

The compiled test layout contains three stereo signal paths and an unconnected
plugin that can be dragged over the cables to test obstacle avoidance. It uses
stand-in stereo processors for the illustrated patch.

![Three colored parallel stereo paths and an unconnected plugin](cable-routing-example.png)

The interactive [HTML prototype](preview.html) demonstrates routing changes,
signal-path colors, stereo pin colors and unplugging.

## Acceptance criteria

- Verify the existing default patch with Pro-Q 4, AMEK EQ 200, ARC 4, the
  Tonal Balance Control 2/Youlean monitoring branch, and the vertically
  stacked bx_solo box.
- Verify that inserting or moving connected plugins, rerouting and unplugging
  cables, and dragging a disconnected plugin remain responsive.
- Check parallel stereo branches, a merge into a shared input, and cable
  crossings. Both stereo channels should retain their branch color and
  connection points should show the visible cable's color.
- Verify that saved patches and existing audio connections work as before.
  Moving a plugin or recomputing a visual route must not modify the audio
  graph.


