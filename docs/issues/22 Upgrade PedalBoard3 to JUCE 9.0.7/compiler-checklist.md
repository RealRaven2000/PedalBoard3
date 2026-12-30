# JUCE 9.0.7 compiler checklist for #22

The first isolated x64 Release build with MSVC v143 and C++17 reported 168 errors across 25 files. Repeated header errors and follow-on diagnostics inflate the count. Rebuild after each group and tick items only after verification.

## 1. Build settings

- ☑ Enable `JUCE_MODAL_LOOPS_PERMITTED=1` consistently for the Windows standalone host. Recheck the following calls that depend on modal support.
  - `AlertWindow::showMessageBox`, `showOkCancelBox` and `runModalLoop`
  - `PopupMenu::show` and `showAt`
  - `FileChooser::browseForFileToOpen` and `browseForFileToSave`
  - `FileBasedDocument::loadFromUserSpecifiedFile`, `save`, `saveAsInteractive` and `saveIfNeededAndUserAgrees`
- ☑ Match the VST3-only preview configuration. Disable VST2 hosting and use the VST3 SDK in `juce_audio_processors_headless`.
- ☑ Disable the unused embedded browser in the standalone host.
- ☑ Compile with C++17 and give the MIDI scheduler lock an explicit mutex type and unambiguous variable name for MSVC v143.

## 2. Application API changes

- ☑ Replace `AudioPluginFormatManager::addDefaultFormats()` with `addDefaultFormatsToManager()`.
- ☑ Update `PluginDescription::uid` uses. Custom processors write both `uniqueId` and `deprecatedUid`.
- ☐ Test both current and legacy IDs against saved boards and plug-in lists.
- ☑ Use `createEditorAndMakeActive()` for hosted editors and remove the obsolete `getPlatformSpecificData()` forwarding method.
- ☐ Verify editor ownership when closing and reopening.
- ☑ Replace `MidiInput::getDevices()` with `MidiInput::getAvailableDevices()`.
- ☐ Verify saved MIDI device selection.
- ☑ Switch to `Drawable::createFromSVGString()` and `GlyphArrangement::getStringWidthInt()`.
- ☑ Check icons and label widths at 125% scaling.
- ☑ Return `std::unique_ptr<Component>` from `TreeViewItem::createItemComponent()` in the mappings editor.
- ☑ Move playhead reporting to `PluginField::BoardPlayHead` to implement `AudioPlayHead::getPosition()` without conflicting with `Component::getPosition()`.
- ☐ Verify hosted plug-ins receive tempo and transport changes.
  - 3.3 on the development PC: H-Delay Stereo showed 120 BPM in *Host* mode while the board showed 73.11 BPM. Verify with playback running and compare repeat spacing. Check playhead forwarding after graph preparation and the missing sample position in `BoardPlayHead::getPosition()`.
  - Pre96 confirmed that the repeats also stayed at 120 BPM. JUCE 6 assigned the playhead on node insertion. JUCE 9 supplies it during processing, after the wrapper's setup-time handoff. Pre97 forwards playhead changes to the hosted instance and publishes manual BPM changes atomically.
  - ☑ Pre97 on the development PC: tapping a new tempo reached H-Delay Stereo in *Host* mode. The display showed 69 BPM.
  - ☐ Type 120, 60 and 120 BPM with the same H-Delay instance in *Host* mode. Check dotted eighth repeats at 375, 750 and 375 ms.

## 3. Local JUCE extensions to compare with upstream

- ☑ Audio routing and latency compensation: `canReplaceConnections`, `replaceConnections`, `setLatencyCompensationEnabled`.
- ☑ Development PC, 3.1 and 3.2: dragging windows, swapping effects and bypassing during playback produced no audible artefacts.
- ☐ Repeat window dragging during playback on the DAW.
- ☐ Verify latency compensation with parallel paths and a plug-in that reports latency.
- ☑ Plug-in list: `createMenuForRow`, `getPluginForRow`, `favoriteColumnId`, `setPluginFavoriteColumn`, `setPluginFlagColumn`, `refreshPluginFavorites` and `refreshPluginFlags`.
- ☐ Verify favourites and blacklisting after a rescan.
- ☐ Recheck the pre99 scan display failure in pre100. With a long WaveShell path at 125%, resize the progress window and verify that the path, percentage and *Cancel* stay separate.
- ☐ Recheck the pre99 crash when switching away from the problem list. Scroll and resize the results, switch to another application and back, then dismiss the results. The cause of the crash is unconfirmed.
  - Pre100 on 27 December 2026 at 18:00:16: the scan results rendered correctly, then the process crashed in the background. Windows Application Error 1000, PID 38564, reports `UR44-GA_Classics_CRUNCH.vst3_unloaded` 1.1.1.2 at offset `0x1a5ec6`. The dump shows thread 7564 reading address `0x58` (exception `0xc0000005`). Multiple unloaded modules shared that address range. Recheck with the Steinberg UR plug-ins excluded before attributing the crash to one binary or to focus changes.
- ☐ Minor startup issue after a scan crash. The main window disappears for about two seconds and returns when the default board finishes loading. Compare with a normal restart using the same board. The link to the scan crash is unconfirmed.
- ☑ Plug-in list colours: alternate and selected rows, selection edge, secondary and blacklisted text, toolbar and footer.
- ☑ Colour selector: `flatLayout`, `outlineColourId` and `panelColourId`.

## 4. After compilation

### 3.0pre95 on the development PC

- ☑ Slow downward caption dragging near the top of the lower display worked without the previous minimization.
- ☑ The main window and *Colour Schemes* crossed the vertical monitor boundary slowly. The cursor retained its horizontal and vertical grab position. The earlier lag away from the seam was gone.
- ☑ Compared top-edge behaviour. The main window briefly caught at the seam, consistent with Windows snapping. *Colour Schemes* moved freely there.
- ☐ Repeat on the DAW with the mirrored lower displays and extended upper display at 125% scaling.

### Remaining checks and build results

- ☑ Resize a plug-in editor on the development PC.
- ☐ Investigate intermittent blank dialogs on Windows. Leave another child window
  such as the *Event Log* open in the background, then open *Misc Settings*.
  Check whether the contents appear on first open and reflow during resize.
  Compare with the child window closed and with logging stopped. A similar
  *Application Mappings* failure left a black strip after resizing and cleared
  on reopening. The trigger is unconfirmed.
- ☑ Replace the pre95 minimum-coordinate clamp with a per-display caption check. The standalone placement tests passed for negative X and Y, monitor gaps, partial visibility and invalid saved coordinates.
- ☑ Pre99 passed on the development PC. Saved plug-in editors reopened at their original positions, including on the upper monitor. This resolves the pre95 failure where the caption straddled the seam.
- ☐ Disconnect the upper monitor and reopen the saved board. Verify that the editors have reachable title bars on the remaining display.
- ☑ *Colour Schemes* retained its size and upper-monitor position after closing, reopening and restarting PedalBoard3.
- ☐ During deployment, verify the 680 × 500 default for *Colour Schemes* with a fresh profile.
- ☐ Check that *Colour Schemes* remains accessible when its saved monitor is unavailable.

- ☑ Check remaining secondary errors such as `jmax` and uninitialized widths, then verify a clean link with the JUCE 9 module sources.
- ☐ Test VST3 scanning, saved boards, editor resizing and multi-monitor dragging. A successful build alone cannot verify the local DPI fixes.
- ☐ Check the audio device channel list, plug-in list colours and colour selector at 125% scaling.
- ☐ Review JUCE 9 distribution terms before publishing the preview.

### Temporary scan diagnostics

- ☐ Before publishing #22, remove the hard-coded *Help → Skip UR44- files during plug-in scans* option, its `SkipURScan` setting and the filename filter in `ScanDiagnostics`. Keep the diagnostic log.
- ☐ Compare the first board load and a repeat load in the same Windows session. Pre107 opened successfully with the UR44 filter off. Record the PID and whether a scan ran before each failure. The first plug-in load and licensing behaviour remain unconfirmed.

### Windows scanner isolation

- ☑ Pre109 removed the temporary UR44 exclusion and added a separate VST3 scanner with a one-file fallback.
- ☐ Check for surviving host and scanner processes after cancellation, a worker crash and normal exit. On 28 December the isolated pre108 UI test (PID 23988) remained after two window close requests. It was terminated manually. Distinguish tray behaviour and hidden dialogs from crashes by checking the PID and shutdown log.
