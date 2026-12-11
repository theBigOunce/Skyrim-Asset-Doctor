# Terrain inspection runtime evidence

Date: 2026-12-11

This note records static evidence used by terrain stages 1 and 2. It does not
claim that terrain inspection has been exercised in a running game.

## Target and inherited validation inputs

The feature is gated to Steam Skyrim 1.7.104.0, SKSE 2.3.1, and the matching
Address Library format-5 database. The inherited validation report
[`1.7.104-validation.md`](1.7.104-validation.md) identifies the executable
SHA-256 as
`846EFCCF0C1374D71F892907F46549560F2FCB0A75CB87A3EED438BAA0F1402F` and the
Address Library SHA-256 as
`8AAB3DD251D135B849BD983F86A4A205C920FA3E81F8E30C0E63CCFEF9423842`. Those
hashes and the report's startup smoke test are inherited evidence; this feature
work did not launch Skyrim or validate terrain output in-game.

The implementation is built around pinned CommonLibSSE-NG commit
`94faaed0c60eddd8347767f2d4d29a97c93bde8c`.

## Selected landscape texture and safe loaded-cell access

CommonLib exposes `TES::GetLandTexture(position)` through relocation ID `13348`.
In the checked 1.7.104 executable it resolves to RVA `0x1A5860` and calls the
landscape selection helper at RVA `0x2AAA70`. The selection helper uses a
128-unit grid cache; its result is labeled as engine-selected and is not an
exact per-pixel blend calculation.

The checked CommonLib layout places `TESObjectCELL`'s runtime `cellLand` pointer
at offset `+0x70`, and `TESObjectLAND::loadedData` at `+0x40`. Before calling
`GetLandTexture`, the backend requires an attached exterior cell, a non-null
`cellLand`, matching `LAND::parentCell`, and non-null `loadedData`. The called
cell helper at RVA `0x2BCBF0` can follow a loading path when no LAND is present;
the preconditions avoid calling it in that case. The backend does not invoke
terrain loading functions.

## Quadrant and candidate-layer mapping

The helper at RVA `0x2AEEF0` derives local X/Y by subtracting cell origin
coordinates scaled by 4096. It scales local coordinates by 1/2048, truncates the
two quadrant coordinates, and combines them as `qx + 2*qy`.

The helper has an exact boundary adjustment: when the integer-truncated local
coordinate is a non-zero multiple of 2048, it decrements that axis's quadrant
index. Thus 2048 and values such as 2048.9 stay in the lower quadrant; 2049 is
in the upper quadrant. At 4096, the index is adjusted back to 1. Positions
outside the resolved cell bounds are not assigned a quadrant. The backend uses
the hit cell's exterior coordinates and this verified mapping.

The pinned `LoadedLandData` declarations place `defQuadTextures[4]` at `+0x4890`
and `quadTextures[4][6]` at `+0x48B0`. The expanded snapshot lists a non-null
default record first and then the non-null painted records in their source slot
order, retaining each source slot index. These are candidate records associated
with the quadrant. The list does not assert that every candidate contributes at
the hit point, and it does not display percentages or infer weights from the
signed-byte declaration.

## Evidence limits

Static disassembly and CommonLib declarations support the target-specific
addresses and access layout above. They do not prove all collision-filter
behaviors, terrain interpolation details, shader replacement behavior, or
streaming safety under every game state. First/third-person alignment, quadrant
seams, negative cell transitions, painted-layer correctness, resource statuses,
long-session stability, and performance remain unverified at runtime. Live
testing requires separate authorization and is outside this offline work.
