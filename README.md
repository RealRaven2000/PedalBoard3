# PedalBoard3

**First public preview · Windows x64 · Standalone VST3 host**

PedalBoard3 lets you draw an audio signal path, open each effect's editor
and save the whole board as a patch. Run it as a Windows application. It
hosts VST3 plug-ins and does not load into a DAW as a plug-in itself.

I started this fork because some of the tools I use for mix reviews had
moved to VST3. Keeping an old version of Tonal Balance Control around just
to use it in Pedalboard2 was getting awkward. The Windows VST3 hosting
milestone closed on December 25, 2026. See #1.

## Try it with a separate profile

1. Download the Windows x64 preview ZIP from [Releases](https://github.com/RealRaven2000/PedalBoard3/releases).
   Choose the Windows binary archive, typically named
   `PedalBoard3.0preNN-windows-x64.zip`.
2. Close any running copy of PedalBoard3. Extract **all** files into a new
   folder you can write to.
3. Run **Start-Isolated.bat**. The first launch creates a fresh
   `TestProfile` beside the executable. Later launches with the same batch
   file reuse its audio settings, plug-in list and startup board
   (`default.pdl`). Running the EXE directly uses your regular profile.
4. In *Audio Settings*, select your input and output devices. Start with
   the volume low. Connect the left and right inputs directly to the
   corresponding outputs and check that you hear both channels.
5. Open *Plugin List* and scan your VST3 folders. Add an effect to the
   board, route both channels through it and click *e* to open its editor.
   Use *Scan for new or updated* for subsequent scans.
6. Save the patch under a new name, reopen it and check the connections
   and plug-in settings. Work on copies of existing `.pdl` files. Profile
   isolation still lets you overwrite files you open yourself.

This package supports Windows Audio (WASAPI) and DirectSound. ASIO and
VST2 hosting are disabled. Keep your existing setup handy for boards
that depend on VST2 effects.

## How I monitor everything I listen to

I set **CABLE Input** on VB-Audio Hi-Fi Cable as the Windows playback
device, then select the cable's recording end (**CABLE Output**) as
PedalBoard3's input. I send the board's output to my physical audio
interface. That puts YouTube, Spotify and creative apps using the Windows
default output through the same room correction.

My usual monitoring chain runs in this order:

1. **Youlean Loudness Meter** measures the incoming programme.
2. **FabFilter Pro-Q 4** lets me try EQ changes during a mix review.
   I normally leave it bypassed. If I hear a problem, I can test whether
   a small cut or boost helps.
3. **iZotope Tonal Balance Control 2** helps me identify why a mix sounds
   muddy, boomy, thin or overhyped.
4. **FabFilter Pro-DS** tames excessive sibilance when needed.
5. **Plugin Alliance bx_solo** lets me switch to mono for a compatibility
   check.
6. **IK Multimedia ARC 3** applies room correction just before the audio
   reaches my interface.

These are my own plug-ins. You can start with a single effect. Once the
board passes audio, switch Windows playback to the cable. To take the
board out of the signal path, switch playback back to your interface.

## What works in the preview

- **VST3 hosting.** Scan and load 64-bit VST3 plug-ins, bypass effects
  and open native editors. A generic parameter editor is available when
  a plug-in has no native editor.
- **Plug-in management.** Filter the list, blacklist individual variants
  or change several entries at once.
- **Routing and layout.** Reorder connected effects, work with stereo
  pairs or individual mono channels, and align or space selected nodes.
- **Patches.** Select and organise boards. A `.pdl` file stores plug-in
  descriptions, processor state and connections. The host also supports
  MIDI and Open Sound Control mappings.

### Compare two signal chains

Click *Copy patch* beside the patch name in the bottom bar. The copy
includes your current routing and plug-in settings, including unsaved edits.
Open the gear, enter a name such as “Compression first” in *Patch name*
and press Enter.

![Monitoring board with a blue playback path and yellow metering branch](documentation/images/Pedalboard-Main-bright.png)

In the board above, follow the blue cables from *Audio Input* to *Pro-Q 4*
and then *Pro-C 2*. Click the left arrow on *Pro-C 2* to put the compressor
before the EQ. The right arrow moves it back. The yellow cables feed a
separate metering branch. To line up several effects, select them together
and use the alignment and spacing buttons in the top toolbar.

### Find and manage patches

Click the patch name in the bottom bar and type part of a name. Use ↑ and ↓
to highlight a match, then press Enter to load it. Press Esc to cancel
and keep working on the current board.

![Patch manager showing the active patch and a second mono patch](documentation/images/patch-manager.png)

The gear opens *Patch manager*. Select a row to rename it while the patch
marked *Active* keeps playing. Confirm the new name with *OK* or Enter.
Use the bottom selector to switch boards. The four buttons across the top
create an empty patch, duplicate the active patch, delete a patch or make
a copy of the startup default. Save the patch set to keep your changes.

### What we tested

The VST3 milestone build compiled and linked from a clean source export
at [d0d8e83](https://github.com/RealRaven2000/PedalBoard3/commit/d0d8e8342c5e91ca313afd17c0aab16efc9ade77).
A development scan found **895 plug-in descriptions across 390 module
paths**, including ARC 4 and Waves plug-ins. Some modules requested
authorisation or failed to load. **Waves OVox Stereo** loaded and opened
its native editor.

ARC 4 correction-profile recall, parameter mappings and state recall
across a wider range of effects and instruments still need testing.
The full Hi-Fi Cable to UR44C route at 48 kHz also needs a repeat test.

### Planned enhancements

Automatic delay compensation for parallel paths (#11), ASIO support,
better handling of device clock drift and recovery after sleep or an
audio service restart are follow-up work.

[Report a problem](https://github.com/RealRaven2000/PedalBoard3/issues)
with the exact preview version from *About*, Windows version, audio
devices, driver mode, sample rate and plug-in version. Include the steps
to reproduce it and whether it happens with a fresh isolated profile.

## Public release checklist

- [ ] Commit all build inputs, including local JUCE and build-script
      changes. Check `git status --short`, record the full `git rev-parse HEAD`
      and tag that revision. Publish the matching source with the binary.
- [ ] Build Windows x64 from a fresh checkout of the tag. Run
      `bundle-prerelease.bat 3.0preNN` with the actual preview number.
      The packager checks the EXE product version but takes an existing
      binary from `Release-amd64\releases`. Verify its origin separately.
- [ ] Extract the ZIP into a clean folder. Check the licences and *About*
      version, then test isolated startup, scanning, stereo playback,
      editor opening and patch recall. Publish the ZIP checksum and full
      source commit in the release notes.

## Credits and licence

PedalBoard3 is maintained by **Axel Grude**. It builds on
[Niall Moody's Pedalboard2](https://www.niallmoody.com/work/pedalboard2/)
and [Michael Smith's JUCE 6 groundwork](https://github.com/gunpowder-milkshake/PedalBoard2).
It includes code from the JUCE AudioPluginHost example and uses JUCE 6.0.7.

PedalBoard3 is distributed under the GNU GPL version 3 or later, without
warranty. The preview includes `GPL-3.0.txt`, `JUCE-LICENSE.md` and
`VST3-LICENSE.txt`.
