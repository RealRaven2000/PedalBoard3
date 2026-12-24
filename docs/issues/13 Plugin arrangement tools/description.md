# Align and distribute selected plugins

GitHub issue #13

On a crowded pedalboard, I’d like to select a few plugins and line them up or even out the gaps between them. The order I click them in should make no difference.

Reuse the rubber-band and Shift-click selection from #8. Keep this enhancement separate from the style refresh in #9 and the editor commands in #12.

## Toolbar concept

![Alignment toolbar with Equal Horizontal Gaps highlighted above three selected plugins](alignment-tools-preview.png)

The overall design is approved. On Windows and Linux, use the spare space to the right of *Help* on the menu bar so the canvas keeps its full height. The icons and spacing can still be refined. Try slightly narrower buttons by trimming the horizontal padding. Keep thin separators between groups.

When the buttons no longer fit, replace them with a single *Layout* dropdown containing all eight commands. On macOS, offer the same commands in the system menu bar under *Edit > Layout*.

Keep *Open Selected Editors* separate from the layout controls. A quick command at the bottom of the window is the preferred placement for #12.

The mockup shows three selected plugins with muted dashed outlines. Hovering over *Equal Horizontal Gaps* highlights the button in teal and shows its tooltip.

## Align

Offer six buttons for selections of two or more plugins. Use the bounding rectangle of the selection as the reference.

- *Left*, *Horizontal centre* and *Right* line up the corresponding edges or centres without changing vertical positions.
- *Top*, *Vertical centre* and *Bottom* do the same without changing horizontal positions.

## Distribute

With three or more plugins selected, *Distribute horizontally* keeps the leftmost and rightmost plugins fixed and moves the others along the horizontal axis until the gaps between adjacent edges are equal. *Distribute vertically* does the same between the topmost and bottommost plugins.

For example, if the gaps in a row of three plugins are 20 and 60 pixels, horizontal distribution moves only the middle plugin, leaving two 40-pixel gaps. Each plugin keeps its original vertical position.

Allow overlap. If the plugins need more space than the fixed endpoints provide, distribute the shortfall evenly with no minimum gap. For example, if three 100-pixel-wide plugins span 260 pixels, the middle plugin overlaps each neighbour by 20 pixels. Keep the existing cable visibility behaviour when plugins overlap.

## Selection feedback and undo

- Give every selected plugin a muted dashed outline. Keep active swap targets and post-swap feedback visually stronger and easy to distinguish. Show the selection outline again when swap feedback ends.
- Disable commands when too few plugins are selected. Keep the selection active after each operation so commands can be combined.
- Move only selected plugins. Preserve all connections, update cable routes and save the resulting positions with the patch.
- Undo each command in one step, restoring all affected positions together.

