# 2026 style refresh

GitHub issue: https://github.com/RealRaven2000/PedalBoard3/issues/9

## Flat controls and compact layout

- Use thinner, flat scrollbars without arrow buttons. Show a scrollbar only
  when the plugin rectangles extend beyond the available canvas area, and
  reclaim the unused space when plugins move back into view.
- Replace the raised plugin buttons with a bold, borderless *e*, a small
  five-pin MIDI socket and a bypass symbol that lights up yellow when engaged.
  Retain their existing editor, mapping and bypass functions.
- Persist each plug-in instance's host bypass state when saving ordinary patches
  or using *File > Save As Default*. Restore both the audio bypass and the yellow
  indicator when loading a patch or starting Pedalboard. Older patches without
  a stored bypass state open with their plug-ins enabled.
- Reduce the vertical gap between the insert control and the audio I/O rows
  by 14 pixels. Keep additional channel links clear of the parameter input.
- Place *Return to zero* to the left of *Play*, with square hover areas and
  thick outlines on hover. Narrow the editable patch selector by about 20%,
  retain its dropdown arrow, and display the BPM value in a wider, bold field.
- Increase CPU meter contrast against light or dark window backgrounds.
- Update the window caption and tray tooltip to *Pedalboard 3*.

[Interactive approved style prototype](https://realraven2000.github.io/PedalBoard3/style-refresh/)

![Refreshed native plugin controls in 3.0pre30](flat-controls.png)

## Audio Settings dialog

- Fit the initial window width to the selected interface names, within the
  available screen area. Remember a width chosen by resizing the dialog.
- Use a light blue background, rounded flat controls and amber square
  checkboxes for enabled audio and MIDI channels.
- Display input activity as twelve rectangular LEDs in a green, yellow and red
  progression. Keep the meter compact and aligned with the *Test* button.

[Approved interactive Audio Settings prototype](audio-settings-prototype.html)

![Audio Settings prototype](audio-settings-prototype.png)

## Misc Settings dialog

- Use the light blue surface, flat text fields and amber checkboxes from
  *Audio Settings*.
- Arrange the settings in six compact groups, including *Visible Endpoints*,
  *Plug-in workflow* and *Audio processing*.
- Keep all existing settings accessible, including the default-on automatic
  plugin delay compensation from #11.
- Expose *Dialog Face* in the colour scheme editor for both *Misc Settings*
  and *Audio Settings*. Older schemes use the existing light blue by default.
  Section surfaces, controls and text adapt to light or dark face colours.
- Keep popup menu text and the BPM editor readable when switching themes.
- Apply the *Dialog Face* palette to *Available Plugins* and
  *User Preset Management*, including list rows, filter controls, preset tree
  selection and flat action buttons.

[Approved interactive Misc Settings prototype](misc-settings-prototype.html)

![Misc Settings prototype](misc-settings-prototype.png)

## Colour Schemes dialog

- Preserve the selected colour's swatch and mark it with a dashed outline.
- Centre the swatch labels vertically and use white text on strongly saturated
  colours when suitable, with a subtle dark shadow for contrast.
- Use flat preset controls, colour picker panels and RGB/alpha slider handles.
- *New colour scheme* saves the current colours using the entered preset name
  in the application's profile folder, with a unique name when needed.

[Approved interactive Colour Schemes prototype](colour-schemes-prototype.html)

![Colour Schemes prototype](colour-schemes-prototype.png)

## Acceptance criteria

- Scrollbars disappear when all plugin rectangles fit, including after moving,
  deleting or collapsing a plugin and after resizing the application window.
- Plugin controls remain usable with existing patches and colour schemes.
- Save a mixture of enabled and bypassed plug-ins as the default patch, restart
  Pedalboard and verify that each instance restores its saved state. Repeat with
  an ordinary patch and with bypass changes made via MIDI or OSC mappings.
- Compact, expanded and forced-stereo port layouts retain accessible pins,
  insert controls and channel links.
- Transport, patch selection and tempo editing continue to work with the
  refreshed controls.
- Device selection, audio and MIDI channel selection, input metering, sample
  rate and buffer size remain functional in the wider *Audio Settings* dialog.
- With no saved width, select long interface names and reopen the dialog.
  Verify that the initial width accommodates them. Resize manually and verify
  that the chosen width is restored on subsequent openings.

## Shared plug-in category colors (future extension)

### Objective

Use the same visual language for plug-in categories in the chooser, plug-in instances on the pedalboard and the user's color-coded hardware controller. This should make the role of each processor recognizable at a glance and help identify comparable processors when experimenting with alternative signal chains.

### Initial color vocabulary

The user's Panorama CS controller uses 16 basic colors for encoder categorization. Use an editable palette with 16 color slots and start with the following established associations.

| Color | Processing role |
| --- | --- |
| White | Input/output gain staging |
| Red | Compression and dynamics |
| Green | EQ, high-pass and low-pass filters |
| Orange | Saturation |
| Purple | Time-domain effects and parameters (reverb, delay, pre-delay) |

The remaining colors and category assignments are open for future discussion. Keep unassigned categories visually neutral until the mappings are defined.

### Interface concept

- In the [plug-in selector](<../../5-plugin-selector/description.md>), show a compact category color cue on the category heading and beside each plug-in, consistent in both browsing modes and when showing favorites.
- On the pedalboard, apply the same color to the plug-in node's title bar or a prominent accent strip. Keep the plug-in name readable and give white or very light colors a visible outline where needed.
- Keep category colors distinct from selection, bypass and connection indicators. Category labels and plug-in names remain available as textual cues.
- Make category-to-color assignments configurable at application level. A common mapping should supply both interfaces, so changing a category color updates the chooser and existing instances consistently.
- Use normalized plug-in category metadata as the default processing role. Allow a user-defined role for plug-ins whose metadata is missing, ambiguous or does not reflect how the plug-in is used. Consider a per-instance override for multifunction plug-ins used in different roles in a particular pedalboard.

### Implementation considerations

- Reuse the chooser's category normalization and the application's existing `ColourScheme` support. `PluginComponent::paint` already draws the node's header and border, providing a natural place for a role color cue.
- Keep role classification independent of the displayed color so a palette change can update existing nodes and preserve user preferences.
- Persist category and plug-in role overrides. If instance-level overrides are included, save those with the pedalboard and use the plug-in's default role for older saved boards.
- Review the 16-color palette and placement of the cues in a visual prototype before implementing this extension.

## Favorite indicator color

- Consider adding the filled favorite star's color to the configurable appearance preferences. Use one setting shared by the chooser and canvas instances, with a contrasting stroke around the filled SVG shape for legibility on different node colors.
- The chooser prototype uses yellow (`#ffda44`) with a dark golden-brown outline (`#70500e`) as an initial visual trial.
