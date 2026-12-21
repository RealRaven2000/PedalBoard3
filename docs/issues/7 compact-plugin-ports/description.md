# Compact plugin ports and optional stereo grouping

GitHub issue: https://github.com/RealRaven2000/PedalBoard3/issues/7

Multichannel plugins and instruments may expose many inputs and outputs, making
otherwise simple stereo patches unnecessarily large. For example, Youlean
Loudness Meter exposes 24 inputs and 24 outputs even when measuring stereo.

## Desired behaviour

- Initially show the main stereo bus, or the first two channels of a discrete
  multichannel bus. Keep connected channels and their stereo partners visible.
- Provide separate *In +N* and *Out +N* menus to reveal individual channels or
  declared stereo buses. Include *Show all* and *Hide unused*.
- Display these controls as plain text with an underline on hover, aligned
  just above the bottom plugin controls.
- Add a per-plugin *Treat channels 1+2 as stereo* option for plugins that do
  not declare a main stereo bus. This enables grouped stereo routing and the
  insert and Quick Unpatch controls where both input and output pairs exist.
- Persist the visibility selections and optional stereo grouping in the patch.
  Existing connections and audio processing must be preserved.

![Compact multichannel plugin boxes with optional stereo grouping](compact-ports.png)

## Acceptance criteria

- A 24-channel meter opens in a compact two-channel view.
- Additional sidechain or instrument output buses can be revealed independently.
- Connected channels remain accessible after collapsing unused ports.
- Stereo patching, insertion, Quick Unpatch and saved-patch restoration work
  with forced stereo groups.

Activation of additional disabled VST3 buses can be investigated separately.
