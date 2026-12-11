# Terrain texture identification and display: implementation plan

Status: stages 1 and 2 implemented; stage 3 local painted-weight estimates are experimental in 1.2.1. Release build and offline checks passed; runtime validation remains pending. Exact shader/GPU pixel dominance is deferred. See [terrain build validation](terrain-build-validation.md).

Prepared: 2026-12-11.

Implementation status (2026-12-11): terrain inspection resolves the
engine-selected LTEX/TXST texture, lists default/painted quadrant records as
candidates, and computes experimental local painted-weight estimates for
diffuse paths. Equal paths are aggregated; the compact overlay marks the top
estimate with `*` and percentages with `~`. F5 toggles candidate paths only
when estimates cannot be resolved; F3 remains for regular mesh texture slots.
The Release 1.2.1 DLL build and all four standalone tests passed with
assertions active. No game launch or terrain runtime validation has been
performed. The estimate is not an exact final-pixel or GPU measurement: shader
behavior such as PBR height blending can change visible dominance. Runtime
acceptance for stage 3 remains pending.

## Goal

When the player points at nearby, loaded exterior ground, Asset Doctor should
identify the landscape texture records and display their texture paths in game.
Objects in front of the ground must continue to be inspected as objects. The
display must distinguish the engine-selected landscape texture, the quadrant's
painted layers, and any separately inspected rendering resources.

The initial implementation targets Steam Skyrim 1.7.104.0, SKSE 2.3.1, and its
matching format-5 Address Library. Other runtimes require separate verification.

## Repository and compatibility baseline

- Fork the original [Monitor221hz/Skyrim-Asset-Doctor](https://github.com/Monitor221hz/Skyrim-Asset-Doctor)
  into `theBigOunce/Skyrim-Asset-Doctor` to retain the direct upstream relationship.
- Preserve the reviewed 1.7 update with its original commit and attribution:
  `a155b28c18dd9611be345371fc345e33a5c58182` from
  [cewillis001's compatibility branch](https://github.com/cewillis001/Skyrim-Asset-Doctor/tree/codex/1-7-104-address-library).
- Use that commit as the feature branch's parent baseline. Keep the inherited
  compatibility work separate from terrain implementation commits.
- Develop on `terrain-texture-scanning`. Put this plan on that branch first.
- Keep the fork's `main` as the original upstream baseline initially. Merge the
  reviewed compatibility and terrain changes into our own `main` when ready.
  Do not open an upstream pull request or publish a binary as part of planning.
- Retain the current exact CommonLibSSE-NG v11.0.0 pin during the first feature
  iteration. Evaluate a newer pin in a separate compatibility change, rather
  than mixing a library migration into terrain identification.

This source baseline identifies itself as Asset Doctor 1.1.1. It does not contain
all features advertised for Nexus v2.0.0, including its revised labels, configurable
fonts, startup visibility setting, and tint exclusions. Do not describe our work
as a complete v2.0.0 port. Reconcile those differences separately if their source
becomes available. Existing v2.0.0 installations also use different font packaging;
the eventual package must include the fonts and configuration its DLL expects.

## Evidence and remaining uncertainty

The inherited [1.7.104 validation report](1.7.104-validation.md) records the exact
executable/database hashes, two inline call sites, and three vtable hook slots.
The planning review independently reproduced those input hashes and static
addresses. The report's startup smoke test is inherited evidence, not a new test
performed for this feature. It does not validate landscape inspection.

The pinned CommonLib already exposes `TES::GetLandTexture(position)` through AE
relocation ID 13348. In the checked executable it resolves to RVA `0x1A5860` and
calls into landscape selection code at RVA `0x2AAA70`. That code compares terrain
weights and chooses a default or painted texture. It accesses LAND's loaded-data
pointer at `+0x40` and the texture arrays at `+0x4890` and `+0x48B0`, consistent
with the inspected CommonLib declarations.

These observations support the proposed approach. They do not independently
establish every terrain layout, collision classification, interpolation rule,
or shader replacement's behavior. The engine helper also caches results using
128-unit grid buckets; its result must not be advertised as an exact per-pixel
blend calculation.

## Scope and delivery stages

| Stage | User-visible result | Completion boundary |
| --- | --- | --- |
| 1: selected texture | Point at loaded ground and see the engine-selected LTEX/TXST and its diffuse/normal paths | Confirmed terrain hit; correct paths and resource status; safe transitions |
| 2: layer list | Expand the display to the default texture and painted layers in the hit quadrant | Verified quadrant mapping and bounded layer enumeration; no exact blend claim |
| 3: local weights | Optionally rank layers by estimated contribution near the hit | Verified weight encoding, triangle selection, interpolation, and default-layer calculation |
| Later: rendering resources | Inspect landscape material textures, overlay/noise, and supported shader extensions | Runtime-specific material handling and separate validation |

Stages 1 and 2 are the intended initial feature. Stage 3 must remain optional
until its calculations have evidence. Distant terrain LOD, the world-map menu,
automatic inspection of every landscape cell, texture thumbnails, GPU pixel
debugging, and MO2 texture-provider attribution are outside the initial scope.

## Current limitations to address

`Interface::DrawLabels` currently chooses a crosshair reference or falls back to
`CastMeshRayFromCamera`. The fallback returns a `NiAVObject*`, discarding a useful
physics hit if it cannot be represented as a scene object. Landscape is not an
ordinary placed `TESObjectREFR`, although it has collision.

`DrawLabelTexturePath` and `ValidateLightingShaderProperty` inspect a regular
material texture set. Landscape materials hold additional texture arrays, while
LAND/LTEX/TXST records describe the painted layers. Selecting a terrain scene
object alone therefore does not provide complete landscape inspection.

The camera ray helper also has an existing hit-position bug: it uses
`rayDir - rayStart` in interpolation, mixes coordinate scales, and shadows its
`hitPos` output parameter without assigning it. Correct this before relying on
world coordinates to select a landscape cell.

## Proposed data flow

1. Capture the active world camera ray and inspection settings.
2. On the game thread, obtain the nearest relevant physics hit and preserve its
   world-space position, distance, and hit classification.
3. Route a confirmed object hit through object inspection. Route a confirmed
   landscape hit through the landscape resolver. Report unknown/unavailable
   results explicitly instead of querying ground beneath an unrelated object.
4. Resolve copied terrain record information and texture paths.
5. Publish an immutable display snapshot to the existing ImGui overlay.

No new inline or shader hook is planned for stages 1 and 2. Use existing SKSE
task dispatch and the existing overlay. If implementation shows that another
hook is essential, document and verify its ABI and site before adding it.

### Picking and classification

- Replace the mesh-only ray return contract with a structured hit result that
  distinguishes no hit, object, landscape, and unknown collision.
- Interpolate along the actual ray segment in one coordinate system, converting
  between world and Havok units exactly once at each boundary. Return distance
  in world units and populate all requested outputs.
- Verify camera direction and crosshair alignment in first and third person.
- Validate the collision filter against terrain, static meshes, actors, and the
  player. Do not assume the current filter's comment proves its behavior.
- Establish landscape identity from verified collision/scene relationships for
  the target runtime. A null reference is not sufficient proof of terrain.
- Keep nearest-hit occlusion authoritative. Do not cast through a rock or bridge
  solely to obtain a landscape texture. Any future through-object mode needs an
  explicit user option and clear labeling.
- If collision-to-landscape mapping is inconclusive, return unavailable. A
  bounded intersection with loaded terrain geometry can be investigated later;
  querying terrain height under every arbitrary hit is not an acceptable fallback.

### Selected texture resolver: stage 1

- Check the runtime, worldspace, attached exterior cell, and loaded terrain.
- Use the terrain hit position with `TES::GetLandTexture` on the game thread.
- Read the returned `TESLandTexture::textureSet` and its declared paths. Preserve
  LTEX and TXST identity separately; do not assume they share an owning plugin.
- Copy form IDs, available editor IDs, record-origin filenames, cell coordinates,
  and path strings into the snapshot. Avoid claiming the origin filename is the
  winning override provider unless that distinction has been verified.
- Distinguish a missing path, an empty optional slot, no texture set, unloaded
  terrain, unsupported runtime, and an unsupported material.
- Show the result as "Engine-selected landscape texture". It is useful terrain
  identification, not a statement that no other textures contribute visually.

### Quadrant layers and weights: stages 2 and 3

- Resolve the cell containing the hit, not simply the player's parent cell.
- Derive cell and quadrant coordinates using floor-based handling for negative
  positions. Validate exact boundaries and parent-worldspace behavior.
- Read `TESObjectLAND::loadedData`, `defQuadTextures[4]`, and
  `quadTextures[4][6]` through verified runtime access. Enumerate bounded arrays,
  retaining layer identity even when paths are duplicated.
- A layer listed for a quadrant is a candidate for that area. It may contribute
  zero at the exact hit; label this distinction until weights are implemented.
- Verify the `percents[4][289][6]` representation against the engine. The header
  declares signed bytes, but the inspected selection code reads weight bytes as
  unsigned. Array capacity does not establish how many layers are active.
- Do not infer normalization, an implicit default weight, or the active slot
  count solely from array dimensions. Confirm the engine's behavior, including
  unused/null entries and repeated textures.
- For optional local contributions, verify quadrant orientation, the 17-by-17
  vertex layout, terrain triangle diagonal, and barycentric interpolation.
  Validate seams and ties before showing percentages or a dominant-layer label.
- Keep an engine-selected result and any calculated result separately labeled.

### Display behavior

- Add landscape information to texture inspection mode while preserving the
  existing texture-slot and visibility hotkeys.
- Show a compact panel near the crosshair/hit with terrain identity, the selected
  path, and resource status. An expanded mode lists the quadrant layers.
- Use readable status text in addition to colors. An empty optional texture slot
  must not be counted as a missing file.
- Reuse path validation only after checking its locking and side effects. It may
  normalize paths, update missing-asset collections, and flush the report logger.
  Do not perform that work on every rendered frame.
- Keep inspection logging deduplicated and opt-in for detailed terrain context.
  Report textures using worldspace/cell/LAND/LTEX/TXST context rather than a
  fabricated reference or NIF path.
- Display "Generated landscape geometry" where an ordinary NIF path would be
  misleading. Do not claim MO2 mod-folder ownership from the texture path alone.

### Threading, lifetime, and performance

- Perform camera/world/physics/record queries in a verified safe game-thread
  context; ImGui rendering consumes copied data only.
- Start with a configurable 10 Hz inspection interval while labels are enabled.
  Permit at most one queued/in-flight request. Attach a generation token so a
  result from a previous save, worldspace, or request cannot replace newer data.
- Confirm physics query locking requirements for 1.7.104. Do not introduce nested
  locks or retain a collision pointer beyond the query's protected lifetime.
- Never store raw cell, LAND, layer, material, or texture pointers in the display
  snapshot. Record IDs do not make a previously captured raw pointer safe.
- Invalidate snapshots on pre-load/new-game resets, worldspace changes, and
  detached/unavailable terrain. Do not force-load cells or call terrain-loading
  functions to satisfy an inspection request.
- Cache resource status by normalized path, bound the cache, and provide explicit
  invalidation on session reset/manual refresh. Do not cache "unloaded" as a
  permanent missing asset.
- Bound the layer count, string lengths, query frequency, and work queue. Pause
  queries while inspection is disabled or the game is in an inappropriate menu.
- The existing overlay rebuilds its font resources repeatedly. Measure that
  separately and change it only if needed, in its own commit; terrain polling
  must not add another per-frame resource rebuild.

## Expected source changes

Names for new files are provisional until implementation.

| Area | Planned responsibility |
| --- | --- |
| `src/raycast.h` | Correct hit math and return a structured hit with conservative classification |
| New terrain inspection module | Resolve selected texture, cell/quadrant layers, and copied display results |
| `src/gui.cpp`, `src/gui.h` | Render terrain snapshots and integrate with texture inspection controls |
| `src/settings.h`, `config/Settings.ini` | Terrain enablement, expansion mode, polling interval, and bounded distance |
| `src/plugin.cpp` | Session-generation/reset lifecycle and task coordination |
| `src/validator.cpp`, `src/validator.h` | Reusable, synchronized resource checks and terrain report context where necessary |
| `cmake/headerlist.cmake`, `cmake/sourcelist.cmake` | Include any new source files explicitly |
| `docs/` and README | Compatibility scope, evidence, configuration, and limitations |

Do not change legacy SE/AE/VR behavior incidentally. Disable the new feature on
unverified runtimes before attempting terrain-specific relocations or access.
Avoid advertising future 1.7.x compatibility based on Address Library alone.

## Implementation sequence

1. Preserve the compatibility baseline and this plan in our fork; add provenance.
2. Correct ray math and establish a verified terrain-hit classification. Review
   this independently before adding texture queries.
3. Implement stage 1 as game-thread resolution plus immutable UI snapshots.
4. Add safe, deduplicated resource checks and session invalidation.
5. Implement stage 2 quadrant layers after validating cell and quadrant mapping.
6. Complete offline checks, document unresolved assumptions, and prepare a package
   in an isolated output directory. Suppress CMake's optional game/MO2 deployment.
7. Obtain separate authorization before any game launch or live-profile testing.
   Only then run the runtime checks below. The earlier offline-only constraint
   remains in effect; this plan does not authorize testing or deployment.
8. Consider stage 3 and shader-resource support only after the initial feature's
   evidence is adequate. Merge into our fork's main when reviewed and validated.

## Verification and acceptance

### Offline checks

- Build Release against the pinned dependency in an isolated directory. Record
  the commit, toolchain, runtime scope, DLL hash, exports, and packaged assets.
- Recheck new relocation IDs and touched layouts against the exact executable
  and database identified by the inherited validation document.
- Add focused tests for ray interpolation and unit conversion, negative cell
  coordinates, quadrant boundaries, and stale-generation result rejection.
- Test layer enumeration with null entries, repeated textures, and unsigned
  weight bytes. Add interpolation tests only when stage 3 is implemented.
- Verify empty optional slots, missing resources, and loose/archive resources
  have distinct outcomes. Check concurrent cache access and reset behavior.
- Verify unsupported runtimes cannot enter terrain-specific access paths.
- Review the diff to ensure that original mesh/effect inspection, unrelated
  renderer hooks, and the inherited compatibility pin remain understandable.

### Runtime checks requiring later authorization

| Scenario | Expected result |
| --- | --- |
| Ground with one known texture | LTEX/TXST and diffuse/normal paths agree with independent record inspection |
| Painted blend | Stage 2 lists the correct quadrant layers; no unverified percentage claims |
| Cell/quadrant seams and negative coordinates | Correct neighboring terrain; no off-by-one selection or crashes |
| Rock, bridge, actor, or grass in front of ground | Target policy is consistent; no silent inspection through solid objects |
| Water, interior, absent collision, or distant LOD | Clear unavailable/unsupported result where appropriate |
| Cell unloading, fast travel, save load, and new game | Old snapshots disappear; stale jobs do not dereference unloaded state |
| Loose, archived, and missing texture resources | Correct resource classification and deduplicated reports |
| First/third person and supported camera configurations | Selection matches the visible aim point |
| PBR/parallax or other shader replacement | Record paths remain labeled as record paths; unsupported additions are explicit |
| Existing mesh/effect inspection and hotkeys | No regression in the inherited behavior |

Measure query time and frame-time impact with inspection enabled and disabled.
Record actual results and limitations; a successful build or startup alone must
not be recorded as successful terrain validation.

Initial-feature acceptance requires reliable nearby terrain selection, useful
selected-texture and quadrant-layer paths, correct optional/missing statuses,
bounded work, safe streaming transitions, preserved object inspection, and an
honest statement of the exact runtime and shader configurations tested.
