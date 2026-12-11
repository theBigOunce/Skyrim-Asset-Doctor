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

The same helper's triangle selection block at RVA range `0x2AF1BF`–`0x2AF244`
selects checkerboard triangles on a 17-by-17 vertex grid at 128-unit spacing.
Even grid cells use the BL-to-TR diagonal: `xFraction <= yFraction` chooses
BL/TL/TR, otherwise BL/BR/TR. Odd cells use the BR-to-TL diagonal:
`xFraction + yFraction <= 1` chooses BL/BR/TL, otherwise BR/TL/TR. The
barycentric coefficients follow the selected triangle's fractional grid
coordinates. Exact 128-unit gridlines may use the
preceding triangle, which produces the same interpolated value on the shared
edge. Blend sampling uses actual floating hit coordinates: a fractional point
such as 128.5 remains just inside the next triangle instead of being clamped to
the previous vertex. A point outside the resolved quadrant cannot be sampled
and falls back to the engine-selected diffuse path.

The pinned `LoadedLandData` declarations place `defQuadTextures[4]` at `+0x4890`
and `quadTextures[4][6]` at `+0x48B0`. Although six painted entries are
allocated, the checked engine helper reads only the first five. It treats the
bytes as unsigned and scales each by the float constant at RVA `0x1B5BDC8`
(`1/255`); the sixth entry is not active in that calculation. The default layer gets the per-vertex residual
`(255 - sum(first five bytes))/255`. A vertex sum above 255 makes the local
estimate unresolved; no byte-rounding correction is guessed.

The backend interpolates all five painted weights and the default residual
across the selected triangle, aggregates records that resolve to the same
canonical diffuse path, then filters contributions below a `0.00001` floating
point noise floor. Results sort by descending estimated weight. Tied results
within that epsilon share the dominant marker. Expanded quadrant candidates
remain separate from the local estimate and preserve record identity and source
slot order; their presence does not imply a non-zero contribution.

The local ranking is distinct from the engine-selected record. It estimates
interpolated landscape paint weights, not guaranteed final shader dominance.
Community Shaders' Extended Materials terrain code
[`ProcessTerrainHeightWeights`](https://github.com/community-shaders/skyrim-community-shaders/blob/dev/features/Extended%20Materials/Shaders/ExtendedMaterials/ExtendedMaterialsTerrain.hlsli)
reweights the vertex values using sampled heights. Its
[`Lighting.hlsl` terrain path](https://github.com/community-shaders/skyrim-community-shaders/blob/dev/package/Shaders/Lighting.hlsl)
normalizes terrain contributions and can borrow neighboring layers at seams.
PBR, height blending, other shader replacements, and seam borrowing can change
visual dominance. The overlay labels local weights as estimates and keeps the
engine-selected diffuse path available separately.

## Evidence limits

Static disassembly and CommonLib declarations support the target-specific
addresses and access layout above. They do not prove all collision-filter
behaviors, terrain interpolation details, shader replacement behavior, or
streaming safety under every game state. First/third-person alignment, quadrant
seams, negative cell transitions, painted-layer correctness, resource statuses,
long-session stability, and performance remain unverified at runtime. Live
testing requires separate authorization and is outside this offline work.
