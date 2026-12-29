Title:
T-Racks 5 plugins generated without Input / Output channels

When adding new Plugins from IK Multimedia's T-Racks5 collection, these are generated without any input or output nodes:

<img width="650" height="243" alt="image" src="https://github.com/user-attachments/assets/9c97faa8-bfc8-4f03-b895-54c68c3ab6fb" />


Opening the edit panel did not show the plug-in in bypass or indicate that its inputs were disabled.

## Cause

The pre118 log showed that the TR5 Brickwall Limiter and TR5 TASCAM 388 each declared one stereo input bus and one stereo output bus. Both buses were disabled when PedalBoard copied the plug-in's bus layout. The limiter still reported zero inputs and outputs after `prepareToPlay`, leaving no channels to connect.

## Fixed in 3.0pre120

When a plug-in has exactly one input bus and one output bus and both are disabled, PedalBoard now asks the plug-in to enable both together using their last enabled layouts before copying the layout. The *Event Log* records the plug-in's response and the channel counts after audio setup.

## Verification

Loading a saved patch restored the stereo connectors on the TR5 Brickwall Limiter and TR5 TASCAM 388. A newly added TR5 Brickwall Limiter also showed stereo connectors. The *Event Log* confirmed that the limiter accepted the request and retained both channels on each side after audio setup.

```text
[Audio buses] TR5 Brickwall Limiter at wrapper creation inputs=0 outputs=0 in0=Stereo (disabled) out0=Stereo (disabled)
[Audio buses] TR5 Brickwall Limiter enabled main buses inputs=2 outputs=2 in0=Stereo (enabled) out0=Stereo (enabled)
[Audio buses] TR5 Brickwall Limiter after prepareToPlay inputs=2 outputs=2 in0=Stereo (enabled) out0=Stereo (enabled)
```
