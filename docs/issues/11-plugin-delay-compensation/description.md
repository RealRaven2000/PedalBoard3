# Automatic plugin delay compensation for parallel audio paths

## Problem and motivation

When parallel audio paths are summed, the processing latency of a plugin can
cause comb filtering and cancellation. This was particularly audible with an
AMEK EQ 200 in a parallel branch, where vocals sounded hollow around 250–400 Hz
even with the EQ bands flat.

## Scope

- Forward the latency reported by hosted plugins to the JUCE audio graph.
- Automatically delay faster branches to align with the slowest incoming path
  when cables merge, accounting for cumulative plugin latency.
- Keep the dry signal time-aligned during host bypass.
- Display reported latency in samples and milliseconds in the plugin context
  menu.
- Add *Automatic plugin delay compensation* to the general preferences,
  enabled by default and persisted across sessions. Apply the toggle to the
  active audio graph immediately.

## Acceptance criteria

- A direct path and a parallel path containing a plugin with a known sample
  delay sum at the same sample with compensation enabled. With compensation
  disabled, both original arrival times are preserved.
- Verify alignment both when loading a patch and when inserting and connecting
  a plugin during playback, including initially bypassed plugins.
- Toggle compensation off and on without reopening the patch or restarting the
  audio device.
- Verify the preference persists and defaults to enabled in a new profile.
- Repeat the AMEK EQ 200 parallel-routing listening test.

## Implementation and validation

- 3.0pre40 introduced compensation at plugin initialization and patch loading.
  The AMEK listening test confirmed that the hollow, phasing sound disappeared.
- 3.0pre41 adds the default-on global preference.
- Further work can monitor live latency changes after plugin parameter edits.

## Issue URL

https://github.com/RealRaven2000/PedalBoard3/issues/11
