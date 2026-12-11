# Terrain preview build validation

Build date: 2026-12-11

## Release 1.2.1 offline build

- Configuration: Release, MSVC 19.50.35729.0 (Visual Studio 2026 toolset 14.50.35717), CMake 4.2.3-msvc3.
- CommonLibSSE-NG: v11.0.0, commit `94faaed0c60eddd8347767f2d4d29a97c93bde8c`.
- `ASSET_DOCTOR_DEPLOY=OFF`; `SKYRIM_FOLDER` and `SKYRIM_MODS_FOLDER` were unset.
- Full DLL compile and link passed. All four standalone Release tests passed with assertions active: `ray_math_tests`, `terrain_math_tests`, `terrain_state_tests`, and `terrain_blend_tests`.
- Generated DLL size: 1,950,208 bytes.
- SHA-256: `EAE6C22440A022C7362B8A54B37B8FDAA055001F6AAA4541E8221577AF029472`.
- Exports `SKSEPlugin_Load`, `SKSEPlugin_Query`, and `SKSEPlugin_Version` were verified.
- Project preview version: `1.2.1`. Binary metadata reports `dataVersion=1`, packed plugin version `0x01020010`, `versionIndependenceEx=0x3` (Address Library v5 and structure independence), `versionIndependence=0x1` (Address Library), and `xseMinimum=0`.

The `xseMinimum=0` field is not a runtime test claim. The inherited runtime
compatibility evidence uses Skyrim 1.7.104.0 with SKSE 2.3.1 and its matching
format-5 Address Library; see [1.7.104-validation.md](1.7.104-validation.md).

## Estimate and runtime limits

The 1.2.1 overlay can display compact diffuse-path rows with an experimental
local painted-weight estimate. `*` marks the largest estimate and `~` marks
estimated percentages. Equal diffuse paths are combined. This is not a GPU
pixel measurement: shader behavior, including PBR height blending, can change
the final visible dominance. If estimates cannot be resolved, the overlay shows
the engine-selected diffuse path; F5 toggles candidate paths for the hit
quadrant. F3 continues to control regular mesh texture slots.

No Skyrim launch, new-game test, save-load test, or live MO2 deployment was
performed. The screenshots supplied during the UI revision show the previous
1.2.0 overlay and do not independently validate the new estimate display.
Runtime validation remains pending. The inherited 1.7.104 smoke test validates
plugin load and overlay initialization only, not terrain selection or weights.

The expected local preview archive path is
`build/package/AssetDoctor-Terrain-1.2.1-preview.zip`, containing the DLL,
configuration, font, and documentation. No release has been published.
