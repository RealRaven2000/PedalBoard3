## Plugin List blacklist and filtering implemented

This is now on `main` in [6353954](https://github.com/RealRaven2000/PedalBoard3/commit/6353954572910518483466baf9c72e7c89569a5c). A Waves WaveShell can expose mono, mono/stereo, stereo, and surround versions of the same effect. The Plugin List now lets you keep the variants you use in the add-plugin menu and hide the others across rescans and restarts.

### Using the Plugin List

- Open **Options → Plugin List**. Check **BL** beside a plugin variant to hide it from the add-plugin menu. Uncheck it to restore it. The row stays available in the Plugin List when **Include blacklisted** is checked.
- To update several plugins at once, use **Shift-click** for a range or **Ctrl-click** for individual rows. Right-click inside the selection and choose **Blacklist selected plug-ins** or **Remove selected plug-ins from Blacklist**. A mixed selection offers both commands. Each command sets the whole selection to the chosen state.
- Type into **Filter plug-ins** to narrow the list by name, manufacturer, format, or category. Search is case-insensitive and accepts multiple terms, such as `Waves mono` or `ARC 4`. Use **Clear** to reset the search.
- **Include blacklisted** starts checked. Uncheck it to hide excluded rows while you review what's available. Check it again when you want to inspect or undo an exclusion.

<!-- Insert a screenshot here showing the filter bar, BL column, and Include blacklisted checkbox. -->

<!-- Insert a screenshot here showing a multi-selection and its blacklist popup commands. -->

### What is saved

The active profile stores variant exclusions separately from the scan results. A rescan can refresh the catalog while keeping the exclusion for the same variant. An update that installs a variant under a different WaveShell filename can create a new identity, which can be excluded separately.

The **BL** controls affect the add-plugin menu. Saved pedalboards still use their stored plugin descriptions when loading. JUCE's scan-crash blacklist continues to apply to an entire module. **Include blacklisted** can hide both kinds of entries in the Plugin List.

### Verification

The Windows x64 Release build linked. Automated checks covered bulk changes and undo, persistence after settings reload, correct action targets in the filtered list, and combining text search with blacklist visibility. Manual testing confirmed that the filter works and that **Waves OVox Stereo** can be added and opened with **e**. Reopening a saved board that uses a now-excluded variant is still an end-to-end check to run.
