# Camera picking evidence

Scope: offline implementation for the Steam Skyrim Special Edition 1.7.104.0
runtime. No game launch or MO2 deployment was performed for this change.

## Ray calculation and hit result

`CastCameraRay` uses the existing camera world-rotation first-column direction.
The target executable's `WindowPointToRay` (AE Address Library ID 70630, RVA
`0xEF0050`) constructs a perspective ray from camera matrix columns 2, 1, and
0. At centered coordinates in a symmetric frustum, the column 1 and 2 terms
are zero and column 0 is the ray direction, supporting the code's choice.
First/third-person live aim correspondence remains unverified.

The function validates finite origin, direction, scale, range, and computed
endpoints; rejects a zero direction; normalizes once; builds the segment in
world units; converts both endpoints to Havok units; interpolates between those
endpoints by the physics hit fraction; converts the hit back to world units; and
reports distance in world units. Invalid/missing hits leave the structured
result initialized to `NoHit`. An unrepresentable nearest collision is
`Unknown`, and keeps its hit position/distance. The legacy mesh wrapper copies
outputs deterministically and returns only the object pointer.

`tests/ray_math_tests.cpp` is dependency-free and covers zero/non-finite vector
inputs, segment endpoints and midpoint, fractional interpolation, and a
world/Havok/world conversion round trip including distance.

## Terrain marker

The target executable is `SkyrimSE.exe` at
`S:\SteamLibrary\steamapps\common\Skyrim Special Edition\SkyrimSE.exe`;
its SHA-256 is
`846EFCCF0C1374D71F892907F46549560F2FCB0A75CB87A3EED438BAA0F1402F`.
The matching Address Library format-5 file is
`S:\SkyrimModding\VibeCodeProjects\1.7Updates\addresslibrary\versionlib-1-7-104-0.bin`.

In the target executable's `TESHavokUtilities::FindCollidableObject` (AE
Address Library ID 15870, RVA `0x2236D0`), the collision-filter word at
collidable offset `+0x2C` is masked with `0xFFFF0000` and compared to `0x10000`
before the terrain object mapping branch. CommonLib's pinned
`hkpCollidable::kBelongsTo` is `0xFFFF0000`; `hkpCollidable::kTerrain` is
`1 << 16`; the low-seven-bit `CFilter` layer `COL_LAYER::kTerrain` is 13.
Classification therefore uses only the verified belongs-to terrain marker,
and only when the runtime is exactly 1.7.104. Other runtimes retain the
`FindCollidableObject` mapping used by the legacy path; if that cannot represent
a hit, the result remains `Unknown` and retains position/distance. An absent
`TESObjectREFR` or scene object alone is not treated as terrain.

## Locking and runtime limits

Queries are intended for the existing game-thread task path. In the target
executable, `bhkWorld` vtable AE Address Library ID 238918 resolves to RVA
`0x1A7CDA8`; virtual slot `0x33` resolves to `0x104BE80`. Its `PickObject`
implementation adds the owning `bhkWorld` offset `+0xC598` and conditionally
calls RVA `0xCE3250`; its cleanup path at `0x104C242` uses the same lock field
and calls `0xCE3510`. Address Library IDs 68233 and 68239 identify those
lock-for-read and unlock routines. This is evidence that `PickObject` manages
its read-lock path internally. The caller does not add a surrounding world
lock. The collision pointer is not stored in the result; the scene object
pointer is explicitly immediate-use only. Worker-thread calling remains
unsupported by this implementation's contract.

The first/third person aim correspondence and live nearest-hit occlusion remain
unverified until separately authorized runtime checks. The engine perspective
ray supports the centered direction, not every camera mode or screen offset.
Classification evidence is specific to 1.7.104.0 and must not be generalized to
other executables.
