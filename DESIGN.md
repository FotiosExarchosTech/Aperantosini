# Aperantosini design decisions

Architecture for walkable planets with a seamless transition to space, caves, diggable
terrain and extractable resources. Agreed 2026-12-01. This file is the record; update it
when a decision changes rather than deciding the same thing twice.

## Rules

- **Aim for the biggest planet radius that does not cost performance.** Radius is not a
  taste choice, it is pushed as high as the current stage can carry. Each stage below
  states its own ceiling.
- Prefer the simplest construct that does the job. See `AGENTS.md` for code style.

## Planet shape and feel

1. **Planets are always real spheres.** No curved-world vertex shader fake. That trick
   bends a flat mesh in the vertex shader and leaves physics flat, which is cheap and
   looks good on the ground, but there is no sphere anywhere in the scene, so there is
   nothing to transition to in space.
2. **"Feels flat" is a function of radius, not a trick.** Horizon distance is roughly
   `sqrt(2 * radius * eye_height)`. At eye height 1.7 m: a 1 km radius gives a 58 m
   horizon, 10 km gives 185 m, 100 km gives 585 m, Earth gives 4.7 km.
3. **Fake the flatness, not the sphere.** Near the surface, movement and collision run
   against a local tangent plane: a flat east/north/up frame touching the sphere under
   the creator's feet. Above a threshold altitude, switch to spherical and orbital
   physics. Over a few hundred metres a tangent plane and the true sphere differ by
   centimetres, so the creator cannot feel it, and nothing breaks on leaving because the
   thing being left was always a sphere.

## Movement

4. **Gravity is radial.** Direction is `normalize(gravity_center - position)`. There is no
   fixed world up.
5. **Orientation is stored as a basis, never as two Euler angles.** Two angles cannot
   describe orientation on a sphere without gimbal problems at the poles. The body's
   forward vector is flattened into the tangent plane against the current up every frame,
   and looking up and down is a separate clamped angle applied to the camera only, so the
   body never tips over.

## Coordinates and rendering

6. **`double` world positions with a floating origin.** `float` carries about seven
   significant digits: roughly 1 cm of resolution at 100 km, and 0.75 m at Earth radius,
   which shows as visible jitter. Narrow to `float` relative to the camera only at the
   render boundary.
7. **Logarithmic depth buffer**, so a nearby rock and a distant planet can share a frame.
   A 24-bit buffer with logarithmic distribution reaches planetary range; linear does not.
8. **Two surface representations that agree by construction.**
   - Far and space: a cube-sphere (six squares, every vertex normalised and scaled by the
     radius) with a per-face quadtree, meshed from `terrain_height(direction, seed)`.
   - Near the surface: a voxel shell, only about the top 200 m. Memory is then radius
     squared times thickness instead of radius cubed. **This is what makes the project
     possible at all.**
   - Density: `(radius + terrain_height(direction)) - distance_from_center`, minus cave
     noise, plus dig edits. Both representations read the same `terrain_height`, so the
     space view and the voxel surface line up with no seam to hide.
9. **Mesher: dual contouring over an octree, not marching cubes plus Transvoxel.** Dual
   contouring is crack-free across LOD levels by construction, because it meshes
   different-sized octree leaves directly. Its cost is that voxels must carry gradients
   or normals, not just density. Transvoxel needs explicit transition cells and has
   reported Z-fighting trouble.

## Terrain

10. **Terrain is layered 3D noise sampled at the direction vector**, never a 2D
    heightmap wrapped around the sphere. 3D noise on a sphere has no seam and no polar
    pinching.
    | Layer | Frequency | Job |
    |---|---|---|
    | continent shape | very low | land against ocean |
    | mountain mask | low | where ranges are allowed |
    | ridged noise, `1 - abs(noise)` | mid | the ranges themselves |
    | detail | high | roughness and hills |
    Plains are where the mountain mask is near zero.
11. **Oceans are a separate translucent sphere** at `radius + sea_level`. Terrain height
    is not clamped to sea level; real sea floor stays below it. Clamping gives flat fake
    sea beds and loses coastlines, which otherwise fall out for free wherever terrain
    height crosses sea level.
12. **Noise must be a pure function of world position and seed.** Never a per-chunk RNG
    or chunk-local coordinates. If two LOD levels disagree about the height at one point,
    the terrain pops and cracks at every transition. This is the most common bug in
    planet renderers.
13. **Per-planet variety is a parameter struct plus a seed**: radius, sea level, and the
    frequency and amplitude of each noise layer. An ocean world is a high sea level; a
    desert is a sea level below the lowest terrain.
14. **FastNoiseLite** (single header, permissive licence) for noise. Raylib has none.

## Editing and resources

15. **Procedural base plus a sparse edit layer.** `final = noise + edit_offset`. Only
    edits are stored, so a save file is a seed plus an edit list and an untouched planet
    costs nothing.
16. **Edits live in sphere space at one fixed resolution**, independent of LOD, and are
    sampled like noise. Chunk-space edits would not survive LOD changes; edits stored per
    LOD level would vanish at coarser levels.
17. **Resources are a separate sparse map** (`position -> type + amount`), not values in
    the density field, so digging and extraction do not fight each other. Ore veins come
    from thresholded 3D ridged noise, gated by depth so rarer metals sit deeper.
18. **God-mode editing**: raycast to the surface, add a falloff brush into the edit map,
    mark the affected chunks dirty, remesh only those.

## What raylib does not give us

`Vector3` is float-only, there is no scene graph, and `DrawSphere` and `DrawSphereWires`
are fixed-tessellation helpers that cannot do LOD. The world layer, the floating origin,
the meshing and the log-depth shader are all hand-written.

## Build order

Each stage is playable on its own.

| # | Stage | Delivers | Radius ceiling |
|---|---|---|---|
| 1 | Radial gravity and a tangent-plane basis controller on one sphere, drawn with `DrawSphere` | walkable | ~100 km, where `float` still gives about 1 cm |
| 2 | `double` world positions and a floating origin | no jitter at distance | effectively none |
| 3 | Logarithmic depth | near rock and far planet in one frame | - |
| 4 | One flat voxel chunk that can be dug | digging | - |
| 5 | Dual contouring with octree LOD on that chunk | caves at scale | - |
| 6 | Wrap the voxel shell around a sphere | the real thing | - |
| 7 | Resource layer | extraction | - |

Stage 1 is days of work. Stages 5 and 6 are the hard part: planet-scale voxels with LOD
and runtime editing is one of the hardest things in game development, and at hobby pace
this is a multi-year project.

## Implemented so far

Stage 1 is done, plus the far-view half of decision 8 without its quadtree.

- Radial gravity and a tangent-plane basis controller (`CreatorMovement`), walking and a
  god mode that steers with the head and scales speed on the mouse wheel.
- `AstralBody` with `Planet`, `Star` and `Asteroid` deriving from it. Bodies are solid:
  `get_surface_distance_from_center` is virtual, so terrain raises the ground and walking
  follows the hills.
- A star that lights the system, through a Lambert shader with a softened terminator, an
  ambient floor and distance falloff (`Lighting`).
- `TerrainNoise`, the layered noise of decision 10, built on FastNoiseLite which is
  vendored at `src/third_party/FastNoiseLite.h` (MIT).
- A cube-sphere terrain mesh with per-vertex ground colours, and an ocean sphere at sea
  level. **No quadtree and no LOD yet**: it is one fixed resolution, 160 quads along each
  cube face edge. Raylib indices are 16 bit, so each of the six faces is its own mesh
  inside one model.
- Surface normals are read from the height field rather than from the triangles, so
  lighting stays smooth across the cube seams.
- A `Forest` of trees placed by the same noise, kept out of the sea and off the peaks, and
  distance-culled.
- Sky colour and star visibility driven by altitude (`Sky`).

Still to do from the list above: the floating origin, logarithmic depth, the quadtree LOD,
and everything voxel.

## Open

- The shipped planet radius. The rule says push it as high as performance allows, which
  means the ceiling rises stage by stage. Stage 1 runs at a deliberately small radius so
  the curvature and the wireframe are visible while the controller is being verified.
- Outer Wilds was named as a reference for the transition, but its planets are only a few
  hundred metres across with deliberately obvious curvature, which is the opposite of
  Earth-like flatness. The architecture is the same either way; only the radius differs.
