# PedalBoard3 pre109 · Windows x64 scanner test

**Main question: If a scanner process crashes or hangs, does the board stay usable and does scanning continue?**

Extract the preview ZIP into a fresh folder. Keep both EXEs together for tests 1–4. Save the board before testing. No reboot needed.

## Before each run

- [ ] In Task Manager, open *Details*. Record the main PedalBoard3 PID and any existing PedalBoard processes. A process left over from an earlier run can confuse the results.
- [ ] Open *Help → Open diagnostic log*. Note the start time and PID. The log is `PluginScan.log` in the active profile folder.
- [ ] Note whether the plug-in is already listed or blacklisted in *Options → Plug-in List*. A cached or blacklisted file may be skipped. Look for a fresh `Starting` line to confirm the scanner ran.

## 1. Reproduce the interrupted HALion Sonic scan

- [ ] Drag this file from Explorer into *Options → Plug-in List*.

  `C:\Program Files\Common Files\VST3\Steinberg\HALion Sonic.vst3`

- [ ] Watch for a licensing prompt, a helper exit or a stalled scan. Leave the scan alone for up to 90 seconds. Note any prompt that opens behind PedalBoard.
- [ ] Leave the results open for another minute. The earlier crash occurred after scanning finished.
- [ ] Record whether the original main PID is still running, its window responds and the board remains playable. If anything fails, capture the evidence below before retrying.

## 2. Check recovery in the same session

- [ ] Without restarting the surviving host, drag a known-good, unlisted VST3 into the list. ADPTR MetricAB worked in direct scanner tests.
- [ ] Confirm the log shows a new scanner launch and a nonzero type count. Double-click empty board space and check the picker for the plug-in.
- [ ] If the host closed, record that first. A successful relaunch counts as a separate session.

## 3. Repeat the full VST3 scan

- [ ] Use the same folders as the failing scan. The temporary UR44 exclusion has been removed. Check the log to see which files were actually tested.
- [ ] If a helper fails, check whether the log advances to the next file and the results identify the failed file. Record any newly blacklisted entries.
- [ ] Leave the results open for one minute. Switch away and back, scroll, resize and dismiss the results. Check that the board still responds.

## 4. Check focus, theme and cancellation

- [ ] At 125% scaling, open *Select folders to scan…* in the dark theme. Check the inset folder list, panel border, grouped controls, selection and disabled buttons. Repeat with a light theme.
- [ ] During a scan, switch to another application. Check whether each new helper steals focus or flashes a console. Record any plug-in or licensing dialog separately.
- [ ] Resize the progress window with a long path visible. Check that the filename, percentage and *Cancel* stay separate.
- [ ] Click *Cancel* during a slow check. Verify the helper exits, the board responds and the cancelled file is not newly blacklisted.

## 5. Check one-file deployment

- [ ] Close the test instance. Copy only the main pre109 EXE to a fresh folder and run it there. Leave the original pair together.
- [ ] Repeat a targeted scan with an uncached VST3. Look for `Using a separate host process` in the log. A second host PID should appear briefly without opening a second board window.
- [ ] Verify the worker exits and the original board stays usable. Close PedalBoard normally and check for leftover processes. If using the tray, explicitly quit from the tray too.

## Capture this before rescanning

If the host closes, hangs or disappears, check Task Manager before relaunching. Record any surviving PID, CPU activity and whether a window or tray icon remains. Keep any new dump in `%LOCALAPPDATA%\CrashDumps`. If available, record the application, faulting module and exception code from *Event Viewer → Windows Logs → Application*. The last file checked is a clue, not proof of cause.

Copy this block for each failure or successful recovery.

~~~text
Build / test number / time:
Both EXEs or main EXE alone:
Main PID before and after:
Scanner PID or executable name:
Last plug-in checked / licensing prompt:
What disappeared or froze / delay:
Did scanning continue? Did the board respond?
Results message / blacklist change:
Leftover processes after exit:
Dump filename / Windows error:
Last 15–20 diagnostic log lines:
~~~
