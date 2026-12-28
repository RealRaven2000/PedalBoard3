Upgrade PedalBoard3 from JUCE 6.0.7 to 9.0.7. Newer JUCE versions improve Windows handling of fractional display scaling and may resolve the sticking and jumping we see when dragging windows between monitors.

## Acceptance criteria

- Build a clean x64 Release with C++17 and update obsolete JUCE API calls.
- Review local JUCE patches and retain any fixes still needed for plug-in scanning, VST3 editor resizing and custom dialogs.
- Verify smooth caption dragging in both directions across vertically stacked and side-by-side monitors at 100%, 125%, 150% and mixed scaling. Check that playback continues uninterrupted and other windows stay open.
- Verify saved window positions recover when a monitor is disconnected.
- Review JUCE 9 licensing and update release notices before distribution.
