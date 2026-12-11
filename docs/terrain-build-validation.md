# Terrain preview build validation

Build date: 2026-12-11

## Offline build

- Configuration: Release, MSVC 19.50.35729.0 (Visual Studio 2026 toolset 14.50.35717).
- CommonLibSSE-NG: v11.0.0, commit `94faaed0c60eddd8347767f2d4d29a97c93bde8c`.
- `ASSET_DOCTOR_DEPLOY=OFF`; `SKYRIM_FOLDER` and `SKYRIM_MODS_FOLDER` were unset.
- Full DLL compile and link passed. Added backend, GUI, plugin, and event sources passed syntax checks.
- The three standalone Release tests passed with assertions active: `ray_math_tests`, `terrain_math_tests`, and `terrain_state_tests`.
- Generated DLL size: 1,931,264 bytes.
- SHA-256: `EA8EF517C981F494831A1447063071C1C961D3870BFC7DE925B16BFFD107E254`.
- Exports: `SKSEPlugin_Load`, `SKSEPlugin_Query`, and `SKSEPlugin_Version`.
- Generated plugin version: `1.2.0.0`. The binary reports `dataVersion=1`, packed plugin version `0x01020000`, `versionIndependenceEx=0x3` (Address Library v5 and structure independence), `versionIndependence=0x1` (Address Library), and `xseMinimum=0`.
- CMake: 4.2.3-msvc3. The inherited runtime compatibility evidence is described in [1.7.104-validation.md](1.7.104-validation.md).

The `xseMinimum=0` metadata value is not a runtime test claim. The inherited
validation evidence uses Skyrim 1.7.104.0 with SKSE 2.3.1 and its matching
format-5 Address Library; terrain runtime checks remain unperformed.

## Runtime and package scope

No Skyrim launch, new-game test, save-load test, live MO2 deployment, or terrain
runtime validation was performed. The successful compile and offline tests do
not establish in-game picking, streaming safety, or displayed record agreement.
Runtime validation remains pending and requires separate authorization.

The intended local preview archive path is
`build/package/AssetDoctor-Terrain-1.2.0-preview.zip`, containing the DLL,
configuration, font, and documentation. No release has been published.

Default controls are F3 for texture slots, F4 for label mode, F5 for terrain
layer paging, F6 for labels, and F7 for the GUI. Terrain statuses are displayed
in the overlay; terrain inspection does not update the legacy global missing
asset counters or write terrain entries to the report log. Candidate records
are not exact contribution weights; that calculation remains deferred.
