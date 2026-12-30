# PedalBoard UI style guide

## Actions that replace the current state

Use the checkbox colors to highlight an action that replaces what the user
is working with, such as loading a patch or overwriting saved colors.
Reserve this treatment for the action itself. Keep ordinary selection,
editing and navigation in the standard dialog colors.

On hover, press or keyboard focus, use the theme's *Accent Color* for the
fill and *Active Checkmark Color* for the text and 2 px outline. The defaults
are yellow (#FFDC80) and brown (#634204). Use the dialog palette so custom
schemes retain readable contrast.

In the [patch manager](mockups/patch-manager.html), a faint divider marks
the action column. Center *Activate* and *Active* in the same space with
identical font size and weight. Use the focus color for *Active* so the
current patch stays visible even when another row is selected for editing.
