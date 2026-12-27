# Restore built-in help for PedalBoard3

Users should be able to open *Help → Documentation* and follow the manual
offline, even when the development PC and staging NAS are unavailable.

- Bundle the `documentation` folder with the app and open its `index.html`
  in the default browser. Show the file path if the manual is missing or
  fails to open.
- Update the PedalBoard 2 instructions and screenshots for PedalBoard3.
  Include short recordings of stereo and mono patching and cable rerouting.
- Keep the current page highlighted, with previous/next navigation, text
  sizing, light and dark modes, and click-to-enlarge screenshots.

## Release check

Extract the release on a PC without the source tree, disconnect from the
network and open *Help → Documentation*. Check that links, screenshots
and videos work locally.

For development, use `launch-latest-test.ps1 -LocalHelp` to preview edits
directly from the repository without rebuilding.
