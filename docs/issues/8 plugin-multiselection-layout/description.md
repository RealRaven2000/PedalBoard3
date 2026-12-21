# Plugin multiselection and layout tools

GitHub issue: https://github.com/RealRaven2000/PedalBoard3/issues/8

Large pedalboards are easier to arrange when several plugins can be selected,
moved, aligned and evenly spaced together.

## Multiselection (implemented in 3.0pre28)

- Drag a thin dashed rectangle over the background to select every plugin that
  intersects it, including partially enclosed plugins.
- Shift-click a plugin to add it to or remove it from the selection.
- Indicate selected plugins with a thick dashed border.
- Drag the title of any selected plugin to move the entire selection, preserving
  the relative positions of all selected plugins.
- Click the background or press Escape to clear the selection.
- Recalculate cable routes during movement where needed and save the new plugin
  positions in the patch.

![Rubber-band selection of two plugins](multiselection.png)

## Proposed layout commands

- Align selected plugins by their left, right, top or bottom edges.
- Align selected plugins by their horizontal or vertical centres.
- Distribute three or more selected plugins with equal horizontal or vertical
  spacing between their edges.
- Make these commands available from a *Layout* menu or toolbar when the required
  number of plugins is selected.

## Acceptance criteria

- Any intersection with the rubber-band rectangle selects a plugin.
- Group dragging keeps the selection's spacing intact, including at the canvas
  boundaries.
- Alignment and distribution act on the current selection and preserve existing
  audio connections.
- Cable routing updates automatically after each layout operation.
