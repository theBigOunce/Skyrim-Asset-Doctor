# Terrain texture inspection

Terrain inspection is available in texture label mode. It uses the nearest
camera-ray hit, so a rock, bridge, or other object in front of the ground
remains authoritative. The compact overlay identifies the engine-selected
landscape texture and its LTEX/TXST records and texture paths. The expanded
view lists default and painted layer records for the hit quadrant as candidates.

Press **F5** to page through the engine-selected texture and the candidate
layers. **F3** continues to cycle the texture slot shown for each page. Change
`Cycle Terrain Layer` in `[Hotkeys]` to remap F5; its default key code is 63.

Candidate layers do not imply that every listed layer contributes at the exact
aim point. Percentages, dominant-layer ranking, and exact pixel blending are
not implemented. Paths describe record textures; they do not identify which
mod supplied a winning override or all shader-added rendering resources.

Settings are in `Data/SKSE/Plugins/Asset_Doctor/Settings.ini`:

```ini
[Terrain]
Enabled = true
Expanded Layer List = true
Inspection Interval Seconds = 0.1
```

The interval is clamped to 0.05–1.0 seconds. Terrain access is intended for
the verified Steam Skyrim 1.7.104.0 runtime, SKSE 2.3.1, and matching format-5
Address Library. Other runtimes are not verified. No game launch or live
profile deployment is part of this implementation work. See
[`1.7.104-validation.md`](1.7.104-validation.md) for the inherited validation
evidence and its limits.
