# Terrain texture inspection

Terrain inspection is available in texture label mode. It uses the nearest
camera-ray hit, so a rock, bridge, or other object in front of the ground
remains authoritative. A compact list beside the crosshair shows diffuse paths
contributing at the hit. Experimental estimate rows use approximate
percentages; `*` marks the largest estimated contribution. Repeated records
with the same diffuse path are combined.

The percentages estimate local painted-layer weights. Shader behavior such as
PBR height blending can change which texture appears dominant in the final
pixel, so these values are not GPU pixel measurements. The estimate display
has not been validated in game. If local weights cannot
be resolved, the overlay shows the engine-selected diffuse path. Press **F5**
to toggle the optional candidate diffuse paths for the hit quadrant in that
fallback case. **F3** continues cycling texture slots for regular mesh
inspection; terrain labels always use the diffuse path. **F4** changes label
mode, **F6** toggles labels, and **F7** toggles the GUI. Change `Cycle Terrain
Layer` in `[Hotkeys]` to remap the F5 fallback toggle; its default key code is
63.

Settings are in `Data/SKSE/Plugins/Asset_Doctor/Settings.ini`:

```ini
[Terrain]
Enabled = true
Expanded Layer List = false
Inspection Interval Seconds = 0.1
```

The interval is clamped to 0.05–1.0 seconds. Terrain access is intended for
the verified Steam Skyrim 1.7.104.0 runtime, SKSE 2.3.1, and matching format-5
Address Library. Other runtimes are not verified. No game launch or live
profile deployment is part of this implementation work. See
[`1.7.104-validation.md`](1.7.104-validation.md) for the inherited validation
evidence and its limits.
