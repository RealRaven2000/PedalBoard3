# Add a searchable, grouped plug-in selector

## Objective

Make it faster to find and add a plug-in from the pedalboard canvas, even when the scanned catalog contains hundreds of entries. Give frequently used plug-ins a simple, persistent favorites mechanism.

## Problem and motivation

The current add-plug-in popup requires extensive scrolling with a large catalog. Grouping by manufacturer helps, but a vendor such as Waves can expose hundreds of variants. Nesting semantic categories under each manufacturer makes those groups easier to browse.

## Browsing and search

- Use a single compact header directly above the results. From left to right, place the small pedalboard pulse icon, the flexible-width search field, the *M / C* slider toggle, and the independent favorites star switch. Make all three controls the same height (28 logical pixels in the prototype), with minimal vertical padding around the header.
- Match the scan-results mockup's compact, substantial outline buttons for the header controls. Use a gold fill and bold outline for the active favorites filter, and a single bold outline around a focused search field. In the results, display outlined or filled star symbols directly, revealing the square button frame on hover or keyboard focus.
- The grouping toggle has a sliding thumb labeled *M* in its left position for manufacturer grouping and *C* in its right position for category grouping. Click anywhere on the control to switch modes. Give the control a short tooltip with the full grouping names and an accessible name. Start in *Manufacturer* on first use.
- *Manufacturer* shows expandable manufacturer headings. Expanding one reveals its categories. Expanding a category shows its plug-ins in a grid directly below the heading.
- *Category* starts at the semantic category headings. Expanding a category shows matching plug-ins across manufacturers.
- Use category metadata supplied by the plug-in, such as VST3 `Fx|Bass` shown as *Bass*. Put entries without a usable category under *Other*.
- Focus the search field when the chooser opens so users can type immediately. Update the display on every edit. Match against plug-in names, manufacturers, and categories. Hide non-matching plug-ins, then hide any category or manufacturer with no matching plug-ins left. Reveal matching results within collapsed groups while filtering.
- Use compact, readable type, sort plug-ins alphabetically within their group, and adapt the grid to the available width.
- When opening the chooser or switching browsing modes without a search filter, automatically expand collapsed groups when their immediate contents fit within the results area. Prefer opening manufacturer headings before their category groups. Respect manual expansion and collapse choices. While searching or filtering favorites, reveal all matching groups even when they require scrolling.
- Keep the existing per-profile plug-in blacklist in effect in both browsing modes and during favorites filtering.
- Remember the selected browsing mode across chooser openings and application restarts.

## Popup sizing and placement

- Double-clicking an empty work area at `(canvasX, canvasY)` immediately creates an empty plug-in silhouette with a neutral gray dashed outline and header divider, and opens the chooser beside it. Preserve the original canvas position and avoid automatic canvas panning.
- Use the available work area of the monitor containing the cursor, accounting for its display scale and taskbar reservations. Coordinates in the following rules are relative to that work area. Use a 12-logical-pixel safe margin around the work area. On first use, make the preferred popup width one-third of the available work area, with a preferred minimum of 420 logical pixels and maximum of 900 logical pixels. Fit the resulting width beside the pending node.
- Scale the initial popup height with the monitor work area. Let `availableHeight = viewportHeight - 24px` and use `min(availableHeight, max(420px, round(availableHeight * 0.75)))`. Keep the size and position stable when search results, favorites, grouping or expanded groups change.
- Allow the user to resize the popup by dragging any edge or corner. Keep the opposite edge fixed, maintain the safe screen margins and leave the pending node visible when resizing from the contextual position. Use minimum dimensions of 300 × 220 logical pixels when space permits. Reflow the grid as the width changes and remember the explicitly resized dimensions as the preferred size for future openings. Adapt them to the work area of the monitor used next time.
- Use the pulse icon at the left of the header as a drag handle with a grabber cursor. Dragging it moves the entire selector freely within the monitor's safe work area, preserving its size, grouping, filters and original pending node position. After manual movement, allow edges and corners to resize within the full safe work area. Each new opening still uses contextual placement next to its pending node.
- Anchor the popup's top-left corner 8 pixels to the right of the pending plug-in silhouette and 8 pixels below its top edge by default, keeping the entire silhouette visible.
- If the preferred width does not fit to the right, flip horizontally so the right edge is at `cursorX - 8px` if it fits on the left. When neither side can fit the preferred width, use the side with more horizontal space and reduce the popup width to fit there. Preserve the 8-pixel separation from the silhouette and 12-pixel screen margin. Adapt the grid columns to the resulting width.
- If `cursorY + 8px + height > viewportHeight - 12px`, shift upward so the bottom edge is at `max(cursorY - 8px, viewportHeight - 12px)`, bounded by the safe margin. Clamp the top edge to at least `12px`.
- Only the results area scrolls. The entire *Search | M / C | ★* header stays pinned to the top of the popup, including when its position shifts upward.
- Hide the optional status bar by default to maximize the results area. When enabled in the user's preferences, show the result count and compact *Expand all* and *Collapse all* controls.
- Selecting a plug-in replaces the placeholder with the selected node at the original canvas position. An outside click or Escape with an empty search field closes the popup and removes the uncommitted placeholder. Escape with a non-empty search field clears the search and keeps the popup open.

## JUCE implementation approach

- Use a custom selector `Component` inside a resizable `juce::CallOutBox` subclass, following the asynchronous ownership and dismissal lifecycle of `CallOutBox::launchAsynchronously`. Suppress the callout's automatic anchor repositioning during each manual resize while applying the final bounds, avoiding transient layout jumps.
- Convert the canvas position to screen coordinates with `localPointToGlobal` (or `getLocalArea` when anchoring to a parent component). Keep the original local position separately for node creation.
- Account for the callout's border and arrow when sizing the outer popup to its computed height. Verify the default callout placement against the specified cursor offset, flip and clamp rules. Use `CallOutBox::updatePosition` with the inset monitor work area and customize placement if necessary to match the prototype.
- Handle Escape in the chooser before the callout's own Escape dismissal. Tie placeholder cleanup to the asynchronous popup lifecycle so every cancellation path releases the pending node and a successful selection commits it only once.

## Favorites

- Place a small star immediately to the left of each plug-in name in the grid. Use the same SVG star shape across the selector and canvas controls, with the result stars lifted 2 logical pixels for optical alignment with the plug-in name. An outlined star indicates a regular plug-in and a yellow-filled star (`#ffda44`) with a dark golden-brown outline (`#70500e`) indicates a favorite. Clicking the star toggles the favorite immediately and keeps the selector open. Clicking the plug-in name adds it to the board.
- Store favorites in the current user's application settings, using the exact plug-in variant identifier. Mono, stereo and other variants can be favorited independently. A favorite remains available after restarting the application or rescanning the catalog, provided the variant is still installed and eligible for display.
- On Windows, catalog records for the same plug-in UID and absolute path differing only in letter case share a favorite identity. Migrate favorite IDs from earlier test builds accordingly. Blacklist entries remain independent catalog records, and blacklisting an instantiated plug-in does not remove it from an existing pedalboard.
- Display a passive yellow star in the title bar of a favorited plug-in on the main pedalboard, without a button frame. Regular plug-ins display their names without a star. Favorite changes are made in the selector and update the indicator on every instance of that exact variant immediately. Keep node sizes and connections stable when the indicator appears or disappears.
- Place a star switch to the right of the *M / C* slider. Enable it to show only favorites within the currently selected browsing mode. Apply the same grouping and text search to those results. Reveal matching groups automatically so favorites are immediately accessible.
- Let a standalone `*` token in the search box activate the same favorites filter. For example, `*` shows all favorites and `* reverb` shows favorites matching `reverb`. An asterisk embedded in another search term has no special behavior.
- Keep the star switch and the search token synchronized. Switching favorites on inserts `*` into the search, and switching off removes that token while preserving the other search terms. Typing or deleting the token updates the switch. Clearing the search resets both filters.
- Removing a favorite while the favorites filter is active removes that plug-in from the results immediately. Provide a clear empty state if no favorites exist or none match the current search.
- Keep favorite status when a plug-in is blacklisted, while hiding the plug-in from all chooser results. If the variant is subsequently unblacklisted, its favorite status is restored in the chooser.

## Initial concept

The [interactive HTML prototype](plugin-chooser-prototype.html) includes sample plug-ins, persistent favorites reflected by passive indicators on canvas nodes, the browsing switch, adaptive group expansion and contextual popup placement. Close it and double-click the mock pedalboard at different positions to try the proposed sizing and edge behavior. Use the mock application's *Show chooser status bar* checkbox to compare the optional footer.

The original concept illustrates the expandable groups and compact plug-in grid.

![Original manufacturer mode with Waves expanded and the Bass plug-ins shown in a three-column grid below the Bass heading](plugin-chooser-concept.png)

## Future extension

The planned 2026 style refresh explores shared category colors for the selector and pedalboard nodes, aligned with the user's color-coded Panorama CS controller. The selector's normalized category data can also supply this visual classification.

The planned Available Plugins management window refresh will extend the existing flat, sortable catalog with the same favorite data and updated controls.

## Acceptance criteria

- Double-click an empty area of the board and type immediately. Results update without pressing Enter or starting a rescan.
- The search box, *M / C* slider and favorites switch sit on one line directly above the results and remain visible while scrolling. The slider's label and position indicate the current browsing mode.
- Double-click near each edge and corner of the board. A placeholder appears at the click position, the canvas keeps its current position, and the chooser flips or shifts as required to remain within the display's safe margins. The added plug-in replaces the placeholder at the original board position.
- Test at different display heights and scale factors. The chooser grows to approximately 75% of the available height on larger displays, uses a preferred minimum of 420 logical pixels when space permits, and fits within the 12-pixel safe margins on smaller displays.
- Open the selector on a 2560-pixel-wide display. Its initial width is approximately a third of the usable work area. Drag each edge and corner, verify that results reflow and stay inside the work area without covering the placeholder, then reopen the selector and verify the preferred dimensions are remembered.
- Drag only a horizontal edge back and forth. The selector's top, bottom and height remain stable throughout the drag, including intermediate frames.
- Hover over the pulse icon and verify that the pointer becomes a grabber. Drag the selector across the display, verify that its size and filters stay stable, then resize it from its new position. Selecting a plug-in still places the node at the original double-click position.
- Filter a large catalog down to one result and clear the search. The chooser stays the same size and position, and the header remains accessible.
- With the optional status bar hidden, the results occupy the remaining height beneath the header. Enabling the status bar reveals its count and tree controls without changing the popup's outer size.
- Open the chooser on displays with different available heights. Groups expand when their contents fit without adding scrolling. Manually collapse a group and verify that it stays collapsed when returning to the same unfiltered browsing mode.
- Press Escape with search text present to clear the search. Press Escape again or click outside to dismiss the chooser and remove the placeholder.
- Switch between *Manufacturer* and *Category* while a search or favorites filter is active. Each view reflects the same filters.
- In *Manufacturer* mode, expand *Waves → Bass*. The Bass plug-ins appear directly below the heading in a compact grid, and the other Waves categories can stay collapsed.
- Narrow the search to one plug-in. Every unrelated row and empty group disappears, including manufacturers with no matching categories. Clearing the search restores the available catalog.
- Click the star beside a plug-in. Its appearance changes without adding the plug-in or closing the chooser. Its favorite status survives closing the chooser and restarting the application.
- Favorite the stereo variant of a plug-in. Its mono variant retains its own favorite status.
- Add two instances of the same plug-in variant to the pedalboard. Toggle the star in the selector. Both node headers display the unframed yellow indicator when favorited, and hide it when unfavorited. The nodes remain in place and the indicator has no click action.
- Enable the star switch or type `*`. Only favorites appear in expanded, matching groups. Type `* reverb` to narrow those results further. Disable the switch or delete `*` to return to the text-only search.
- Remove a favorite while the favorites filter is active. It disappears immediately, and groups that become empty also disappear.
- Choose a result to add that exact plug-in variant. Variants blacklisted in #2 remain absent from the chooser and its search results.
- With the same ARC 4 variant recorded under differently capitalized Windows paths, favorite the visible catalog entry and confirm that the loaded instance shows the same star, even if its own catalog entry is blacklisted. Unfavoriting the entry removes the star from the loaded instance.

## Issue URL

_Pending GitHub issue URL._
