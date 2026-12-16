# Add a Blacklist command to the Plugin List popup menu

## Objective

Let users persistently exclude a selected plugin variant from the add-plugin menu.

## Problem and motivation

The Plugin List popup menu can remove a plugin, but a later scan can add it again. A single Waves VST3 WaveShell can expose mono, mono/stereo, stereo, and surround variants of the same effect. Users who only need stereo currently have to remove unwanted variants again after they are rediscovered.

## Scope

Add a **Blacklist** command to the popup menu for a plugin row, with a way to undo it in the Plugin List. Save the exclusion in the active profile and match it to the individual plugin variant using its plugin identity. JUCE's scan-crash blacklist applies to an entire file, which can contain several wanted and unwanted variants.

## Acceptance criteria

- Blacklist a Waves mono variant and confirm it disappears from the add-plugin menu while the stereo variant from the same WaveShell remains available.
- Restart Pedalboard2 and rescan the WaveShell. Confirm the mono variant stays excluded from the menu.
- Undo the exclusion and confirm the variant can be added again.
- Open a saved pedalboard that already uses the excluded variant and confirm its plugin and state still load.
- Verify that the existing scan-crash blacklist still skips a WaveShell flagged after a crash.

## Dependencies

Use the Windows x64 VST3 test build and a WaveShell with multiple channel variants to verify the behavior.

## Issue URL

https://github.com/RealRaven2000/PedalBoard3/issues/2
