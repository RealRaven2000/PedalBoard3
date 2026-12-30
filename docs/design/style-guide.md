# PedalBoard UI style guide

## Caption font

Planned for the next build. Use **Source Sans 3 Semibold (600)** for plugin
titles, section headings and column headings.

| Window or dialog | Caption elements |
|---|---|
| *Main Window* | Plugin titles on the board, including renamed plugins and built-in processors |
| *Main Window* | Source and destination names shown when inspecting a connection |
| *Patch Manager* | The *Patch Manager* heading, *Active* status and highlighted *Activate* button |
| *Color Schemes* | All five collapsible category headings |
| *Application Mappings* | Collapsible category headings such as *File*, *Edit*, *Options* and *Help* |
| *Plugin Selector* | Expandable group names above the plugin results |
| *Scan Results* | Column headings *Plug-in*, *Scan result* and *Next scan* |
| *User Preset Management* | Plugin names that group the presets underneath |
| *Misc Settings* | All six section headings, including *Visible Endpoints*, *MIDI & patches* and *Plug-in workflow* |
| *About* | Product title and description |

Keep swatch names, patch names, preset names, form labels, help text and the
dashed *Activate?* prompt in regular weight. Keep the existing type for the
*e* icon, *C/M* toggle, meter readings and tempo displays.

When a caption determines a control's width, measure it with the same font,
size and weight used to draw it.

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
