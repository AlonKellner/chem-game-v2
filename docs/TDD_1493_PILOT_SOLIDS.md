# TDD 1493: The pilot of the solids: the stoppers and the tripod as solids of real materials (Stage 1493)

**Track:** T-3D-1 (`docs/roadmap/ROADMAP.md`), requirement R-3D-1 (`docs/roadmap/REQUIREMENTS.md`, U13). GAME_SPEC §12.3
(the optical pass: things of the lab, the room's faces), §12.7 (the room flat), §12.8 and §18 SM1, §19 (the budget).
**Status:** prepared on 2026-12-25 (design, this document, failing tests). Nothing is built. The stage opens with a
mock-up picture to the inbox, before any code (below, "Mock-up").

## 1. The request

The user, 2026-12-21 (`~/Library/Caches/chem-game-v2/inbox/user-tracks-2026-12-21.md`, line 10):

> Simp 2D to Realistic 3D: Some game elements are simplified 2D visualizations, for example wires, or some instruments. I
> want to start rendering elements as if they are made of real materials and have full volumetric geometris. For example
> the tripod, or the corks, or many other elements. Instruments in particular should be made of plastic or color coats or
> metal, and simulated accordingly to look relaistic. This might need the stage where pixels get their color from light
> sources, in terms of scattering, but also potentially as reflections if the surface is reflective enough. [...]

(The rest of the line is about wires: their probes, colour codes, routing at 45 degrees, crossings and the user's own
adjustments. That is T-3D-2 and later, not this stage.)

The agreed plan: **build the pilot first, the corks and the tripod, with its look and its frame cost, before anything
more.** The parts go in one small data file that Pack can take over later. Per part there is a shape (a revolved profile,
or a box or cylinder primitive, in cm in the item's frame) and a material by id. Each material has its own row: optical
constants or spectral reflectance, plus roughness and coat. Every number has an entry in `data/sources.json`. Fetched data
is documented in `docs/DATA_SOURCES.md`, with a gate test at the source's conditions. Body kinds stay compile-time
constants. Material rows stay outside the per-pixel source's hand-packed table where possible.

Pack's note (2026-12-22): T-REN-1 (the scene from one description, `REDESIGN.md` §T-REN-1) and T-PACK-11 (rendering
primitives on it) are planned only, and no part or material format exists yet. T-PACK-6 (vessels and instruments as data)
covers the same ground. The format below is written so that Pack can take it over: §3.4.

## 2. How corks and the tripod are drawn today

There is no cork in the game. The "corks" are the **stoppers** (item kind `stopper`): rubber bungs whose kernel material is
latex (`"wall": "latex"`, e.g. `data/benches/triiodide.json`'s `stopper_1`). A crucible's lid is also a stopper (`lid_mm`).

| What | Where | How |
|---|---|---|
| A stopper's box | `native/game/src/ui_geometry.cpp:80-85` (`Ui::Impl::size_of`) | 24 x 16 px (2.04 x 1.36 cm at `PX_PER_CM` 11.75); a lid 44 x 7 |
| A stopper's body | `native/game/src/ui_compose.cpp:2123-2124` (`add`) | one `OpticsBody::Slab` over its box, corners rounded by 4 px, surface `"rubber"` (a lid: `"ground_glass"`) |
| The bell jar's stopper | `native/game/src/ui_compose.cpp:2241-2244` | a slab of `"rubber"` in its neck |
| The tripod, wanted | `native/game/src/ui_compose.cpp:1747-1762` (`supports_follow`) | a burner under a vessel on the bench wants a `Support` (`ui_impl.hpp:1750-1760`): its gauze at the held vessel's foot, or for a crucible a pipeclay triangle a third of the way up |
| The tripod, drawn | `native/game/src/ui_compose.cpp:2883-2911` (gauze :2904, legs :2908-2909) | the gauze (or triangle) is a 3 px `Slab` of `"burner_metal"` (triangle: `"ground_glass"`). Two legs are `bar`s 3 px wide, splayed 10 px, unfolding over `UNFOLD_S` 0.25 s (`part(0.0, 0.45)` the gauze, `part(0.4, 1.0)` the legs; SM1) |
| A slab's and a bar's outline | `native/game/shader/optics_pixel.glsl:448-476` (`thing_at`) | a rounded rectangle's, or a capsule's distance field |
| Their light | `native/game/shader/optics_pixel.glsl:1606-1610` (`layer_of`) | "opaque, lit by the room's light as a heap is": the surface's reflectance times the room's light, **the same at every pixel**. There is no normal and no direction |
| Their reflectance | `data/optics/media.json` `surfaces` (`burner_metal` `{"base": 0.12}`, `rubber` base 0.07 with a 630 nm band); packed into the body's set at `native/game/src/optics_scene.cpp:1450-1500` | calibrated to the colour the screen drew before Stage 22 (not measured: `data/sources.json:699`) |
| The flat room (no pass) | `native/game/src/ui_flat.cpp:322-334` | flat polygons in each surface's colour |
| The body kinds | `native/game/include/lab/optics_scene.hpp:548` | `enum Shape { Item = 0, Slab = 3, Bar = 4, Cone = 5, Grating = 6, Screen = 7, Sensor = 8, Print = 9 }` |

The room's light has no direction. The room's faces are white planes ruled like the wall (GAME_SPEC §12.3, Stage 78,
`room_face` at `optics_pixel.glsl:7058`), and a mirror's ray meets them. No luminaire is modelled. A diffuse solid lit by
such a room would be one colour all over, because a white furnace shows no shape. **So the pilot needs the lab's lights to
have a direction** (§4).

The truth is the same GLSL source compiled as C++ (`shader::` in `native/game/src/optics_reference.cpp`;
`optics_truth` at :2461). A new body kind in the shader is therefore the truth's as well. `optics_area_truth` (64 rays)
stays the independent check.

## 3. The parts file

### 3.1 Where

`data/solids.json` (format `chem-solids-1`), with its schema `data/schema/chem-solids-1.json`. The schema is printed by
`chem_tool schema --write` from `lab/schema.hpp`'s tables, like every other schema (`test_schema.cpp:180`). Neither file
is committed in this preparation. A data file whose numbers have no source fails ctest `data_sources`. A schema file that
`chem_tool` does not print fails `test_schema`. Both come with the build, their numbers fetched first.

Read at build time: `native/datagen` embeds it, as it embeds `data/optics/media.json` (`builtin_optics.cpp`). The lab
never reads JSON at run time for it, and it never calls libm: the build turns each profile into its segments' slopes, so
the shader takes no square root at compose. The Fresnel rows (§4.3) are also made by datagen, from n + k.

### 3.2 Format (the proposal)

```jsonc
{
  "format": "chem-solids-1",
  "note": "...",
  "materials": {                       // each its own row; an id is what a part names
    "<id>": {
      "kind": "diffuse" | "metal" | "coated",
      "reflectance": {"csv": "optics/<file>.csv"} | {"base": 0.07, "bands": [{"centre_nm": 630, "width_nm": 90, "peak": 0.22}]},
                                       // diffuse and coated: the body's (a coat's pigment) diffuse spectral reflectance,
                                       // as media.json's surfaces or a measured CSV (nm, R)
      "nk": "optics/metal_iron.csv",   // metal, and a coated material's "under": its complex index (nm, n, k)
      "under": "<material id>",        // coated: what the coat is on (shows where the coat is worn: not in the pilot)
      "coat": {"index": 1.50},         // coated: a clear coat's index (its Fresnel over the pigment)
      "roughness": 0.35,               // GGX alpha, 0 (a mirror) to 1
      "lwir": {"emissivity": 0.95}     // its long-wave row (GAME_SPEC §12.4): media.json's lwir, by the same id
    }
  },
  "solids": {                          // each the solid of one kind of thing; its parts' names its bodies' roles
    "<id>": {
      "for": {"kind": "stopper"} | {"support": "tripod"} | {"support": "triangle"},
      "lengths": {"height": {"cm": 21.0, "from": "layout"}},  // a length the screen's layout sets (see 3.3)
      "parts": [
        {"name": "<role>", "material": "<id>", "shape": {
           "kind": "lathe",    "profile": [[r_cm, z_cm], ...]            // outer radius against height, from its foot
         | "kind": "cylinder", "from": [x, y, z], "to": [x, y, z], "radius": cm   // in the item's frame, cm
         | "kind": "box",      "at": [x, y, z], "size": [w, h, d], "turn_deg": 0
        }}
      ]
    }
  }
}
```

The item's frame: x across the screen, y up from the item's foot, z toward the eye; the origin is the foot's middle. A
`lathe` has its axis along y. Its profile has 2 to 8 points, heights rising. Its outer radius R(y) is piecewise linear,
and the eye sees its front at depth `sqrt(R(y)^2 - x^2)` (orthographic; closed form, no marching). A torus such as a
tripod's ring is a lathe whose profile is the circle's outer half (R(y) = R0 + sqrt(a^2 - y^2), sampled at 8 points). A
`cylinder` is a rod between two points: its front is a ray-cylinder quadratic's nearer root. A `box` is three slabs' test.
These three cover the pilot, and every instrument case later (T-3D-2).

### 3.3 Worked example

Sizes from real equipment, each marked **to be fetched** (the catalogue named is a candidate; its page is fetched,
archived under `evidence/`, and its numbers go into `data/sources.json` before the file lands):

```jsonc
"materials": {
  "latex_rubber":    {"kind": "diffuse", "reflectance": {"csv": "optics/rubber_natural.csv"}, "roughness": 0.45, "lwir": {"emissivity": 0.94}},
  "cork_natural":    {"kind": "diffuse", "reflectance": {"csv": "optics/cork.csv"},           "roughness": 0.80, "lwir": {"emissivity": 0.93}},
  "steel_enamel":    {"kind": "coated", "under": "iron", "reflectance": {"csv": "optics/black_enamel.csv"}, "coat": {"index": 1.50}, "roughness": 0.30},
  "iron":            {"kind": "metal", "nk": "optics/metal_iron.csv", "roughness": 0.35},
  "pipeclay":        {"kind": "diffuse", "reflectance": {"csv": "optics/kaolinite.csv"},      "roughness": 0.90},
  "gauze_ceramic":   {"kind": "diffuse", "reflectance": {"csv": "optics/kaolinite.csv"},      "roughness": 0.95}
},
"solids": {
  "stopper": {                         // a No. 2 solid rubber stopper: 20 mm top, 16 mm bottom, 25 mm long (to be fetched:
    "for": {"kind": "stopper"},        //   a supplier's size table, e.g. Fisherbrand solid rubber stoppers)
    "parts": [{"name": "body", "material": "latex_rubber",
               "shape": {"kind": "lathe", "profile": [[0.80, 0.0], [0.97, 0.05], [1.00, 2.45], [0.95, 2.50]]}}]
  },
  "tripod": {                          // a steel tripod, 100 mm ring (inside), 6 mm round legs, 210 mm tall (to be fetched:
    "for": {"support": "tripod"},      //   e.g. a school supplier's "tripod stand, 4 in. ring, 8.5 in. high")
    "lengths": {"height": {"cm": 21.0, "from": "layout"}},
    "parts": [
      {"name": "ring", "material": "steel_enamel", "shape": {"kind": "lathe", "profile":
         [[5.30, -0.30], [5.51, -0.21], [5.60, 0.00], [5.51, 0.21], [5.30, 0.30]]}},          // at y = height
      {"name": "leg left",  "material": "steel_enamel", "shape": {"kind": "cylinder", "from": [-5.6, "height", 0.0], "to": [-8.4, 0.0, 0.0],   "radius": 0.30}},
      {"name": "leg right", "material": "steel_enamel", "shape": {"kind": "cylinder", "from": [ 5.6, "height", 0.0], "to": [ 8.4, 0.0, 0.0],   "radius": 0.30}},
      {"name": "leg back",  "material": "steel_enamel", "shape": {"kind": "cylinder", "from": [ 0.0, "height", -5.6], "to": [ 0.0, 0.0, -8.4], "radius": 0.30}},
      {"name": "gauze", "material": "iron", "shape": {"kind": "box", "at": [0, "height", 0], "size": [12.5, 0.05, 12.5]}},      // 125 mm square (to be fetched)
      {"name": "gauze centre", "material": "gauze_ceramic", "shape": {"kind": "lathe", "profile": [[5.0, 0.0], [5.0, 0.15]]}} // 100 mm ceramic centre (to be fetched)
    ]
  },
  "pipeclay_triangle": {               // 50 mm sides, clay tubes 6 mm across on iron wire (to be fetched)
    "for": {"support": "triangle"},
    "parts": [
      {"name": "side front", "material": "pipeclay", "shape": {"kind": "cylinder", "from": [-2.5, 0, 1.44], "to": [2.5, 0, 1.44], "radius": 0.30}},
      {"name": "side left",  "material": "pipeclay", "shape": {"kind": "cylinder", "from": [-2.5, 0, 1.44], "to": [0, 0, -2.89], "radius": 0.30}},
      {"name": "side right", "material": "pipeclay", "shape": {"kind": "cylinder", "from": [ 2.5, 0, 1.44], "to": [0, 0, -2.89], "radius": 0.30}}
    ]
  }
}
```

**A length the layout sets** (`"from": "layout"`). Today the tripod is 94 px over the burner (`OVER_BURNER`,
`ui_impl.hpp:1762`, 8.0 cm at the bench's scale), and the flame's field is solved at the gap that height gives (Stage 320,
"Under a floor"). A real tripod is about 21 cm tall. The pilot draws the parts at their real cross-sections (rods 6 mm, the
ring 100 mm) and takes `height` from the layout, so nothing in the lab and no flame moves. Real heights wait for the user's
answer (Open question 3). The stopper's box stays 24 x 16 px for the same reason: its lathe is scaled along y into the box.

### 3.4 What Pack takes over

The file has no screen pixels, no shader offsets and no body indices. It holds parts in cm and materials by id, so T-PACK-6
can move it into a pack as it stands, and T-REN-1's "one description" can generate the solid's slots from it in place of
this stage's hand-placed ones (§5). Its ids are the open set a pack extends (a pack's own materials, its own solids). The
body kind `Solid` and its three shape kinds are compile-time constants, as the track asks. `"for"` is the only link to the
lab: an item kind, or one of the screen's supports. When T-PACK-6 makes instruments data, `"for"` names an instrument's
entry instead.

## 4. Materials and light

### 4.1 What each material needs, and candidate sources

| Material | Needs | Candidate source (all **to be fetched**) |
|---|---|---|
| Latex rubber (today's stoppers) | diffuse spectral reflectance 380-780 nm; roughness | ECOSTRESS spectral library (Meerdink et al. 2019, JPL; manmade materials: rubber samples). Today's `rubber` surface is calibrated, not measured |
| Cork (if the stoppers become corks, Open question 1) | diffuse spectral reflectance; roughness; the kernel's own data for a cork wall (density, conductivity, heat capacity: GAME_SPEC §13's stopper) | ECOSTRESS (non-photosynthetic vegetation / bark), or a paper measuring *Quercus suber* cork's reflectance or CIELAB colour (cork stopper colour grading). To be searched |
| Iron (bare steel: the gauze's wire) | n + k | **Fetched already:** Johnson and Christy 1974, `data/optics/metal_iron.csv` (Stage 92, `data/sources.json:285`, `docs/DATA_SOURCES.md` "Metals and displacement (Stage 92)") |
| Black enamel on steel (the tripod) | pigment's diffuse reflectance; the coat's index; roughness | ECOSTRESS manmade (black paint); the coat's index: an alkyd or epoxy binder's, n about 1.5 (refractiveindex.info, polymers) |
| Zinc-plated steel (an alternative finish) | n + k | **Fetched already:** Werner et al. 2009, `data/optics/metal_zinc.csv` |
| Pipeclay (the triangle), the gauze's ceramic centre | diffuse spectral reflectance | USGS Spectral Library v7 (Kokaly et al. 2017; public domain): kaolinite (KGa-1 or CM9) |
| Roughness of each | GGX alpha | MERL BRDF database fits (Matusik et al. 2003; fitted parameters in Ngan, Durand and Matusik 2005: e.g. `neoprene-rubber`, `black-oxidized-steel`, `white-paint`). The fitted values are numbers from a paper; MERL's licence of the data itself is to be read before any of it is used |

The gate test for each fetched reflectance is taken at the source's own conditions (its geometry, e.g. 8°/d or
directional-hemispherical; its sample). Each material's row is its reflectance at that geometry, within its resolution.
This is the rule of `docs/DATA_SOURCES.md` and of ctest `data_sources`.

Stage 92's choice for metal pieces in a vessel ("diffuse, no gloss": `docs/DATA_SOURCES.md:2174`) is the user's, and this
stage does not change it. The request asks for reflections "if the surface is reflective enough", so the pilot's solids
have gloss. Open question 4 asks whether the two should meet.

### 4.2 The lab's lights

A solid needs light with a direction. The proposal is a **room light** described by geometry alone. The room's faces are
all one white, so the light's spectrum stays the room's one spectrum, and direction scales it.

- **Luminaires** over the bench: in the pilot, two ceiling panels 60 x 60 cm, 1.2 m over the bench and 0.4 m toward the
  eye (a design, marked "design" in `data/sources.json` like the room's other choices; Open question 2), plus the room's
  faces as the light they send back.
- **Diffuse:** a solid's irradiance by its normal, G(n). Its 9 spherical-harmonic coefficients (one scalar set: the
  geometry's) are made at build time by datagen from the luminaires and the faces. They are normalised so that **G at the
  normal facing the eye is 1**: a face toward the eye is as bright as today's slab, so nothing flat changes colour, and a
  side turned away is darker. The light a pixel sends back is `R(lambda) L(lambda) G(n) (1 - F)` plus the specular term.
- **Specular:** Schlick's Fresnel. Its F0(lambda) row comes from n + k for a metal, or from the coat's index for a coat;
  GGX of the material's roughness. Toward a luminaire the lobe is that panel's, from a small table of (angle to the panel,
  alpha) made by datagen. Elsewhere it is the room's faces, read by `room_face` along the reflected ray when alpha < 0.1,
  and by G's lowest orders when rougher.
- **The lights' level** (Stage 90, the top bar's 100, 30, 10, 3, 1 %) scales all of it, as it scales the room now.

The pilot applies this light to solids alone. Vessels, slabs and the rest keep the room as it is. A follow-on (T-3D-1's
second stage) puts the luminaires into the room's faces for every reflection, which moves the glass's look and its records
(Open question 2).

### 4.3 Material rows outside the hand-packed table

The shader's constants stay as they are. A solid's diffuse reflectance is packed into its body's set, as a surface's is
today (`optics_scene.cpp:1491`). Its F0 row and its metal tint row (two spectral rows a metal, made by datagen from n + k at
the pass's bands) go into the scene's spectral table at compose, the same way. The body's spare vectors (§5) hold only
indices and scalars.

## 5. How a part becomes bodies

- **One body a part**, of a new kind: `OpticsBody::Solid = 10` (`optics_scene.hpp:548`), with `const lab::SolidPart *solid`
  (the generated part) and its placement: the item's foot in pixels, the screen's pixels per cm, its turn (`angle`, a pour's
  tilt), its unfolding share (a support's). The body's rectangle is its part's silhouette, so `optics_cover` and the
  rectangle groups work as they do for every body.
- **Its name** is `<who>/<part name>`: `stopper_1/body`; `burner/flask/leg left`, `.../leg right`, `.../leg back`,
  `.../ring`, `.../gauze`. A body's id is that name's hash (`ui_compose.cpp:1859`; a bar's through `thing`, :1865), so the SM1 walks and `body_of` find it.
- **Packing:** a thing uses only `RECT`, `FORM`, `MORE`, `GLOW`, `IDS` and `SET` of its `BODY_VECS` 13
  (`optics_scene.hpp:101,187`). A solid uses `REFRACT` to 12 (six vectors, a vessel's only until now). Those hold the
  profile's 8 points (r, y) in four vectors, then the material (kind, roughness, coat index, its F0 row's index) and the
  shape's scalars. `BODY_VECS` does not grow, so the table and its upload do not grow. `FORM`: (10, shape kind 0 lathe,
  1 cylinder, 2 box, the part's px per cm).
- **The shader:** `thing_at` (`optics_pixel.glsl:448`) gains form 10, the closed-form outline (a lathe's `|x| < R(y)`, a
  cylinder's quadratic, a box's slabs). Its signed distance at each of the 4 x 4 samples keeps a thin edge right within a
  pixel. `layer_of` (`:1606`) gains its normal and its light (§4.2) for form 10. Three new functions (`solid_at`,
  `solid_normal`, `solid_light`) get rows in `tools/shader_budget.json`.
- **Depth:** the tripod's back leg is behind the ring and the two front legs. Its parts are pushed back first. A part's
  `depth` (pixels from its layer's plane, `OpticsBody::depth`) is its z, so a ray turned back (Stage 114) meets it as a
  solid, in place of the flat thing's "box as deep as it is wide".
- **The flat room** (`ui_flat.cpp`): a solid is a polygon of its silhouette in its material's mean colour at G = 1, so the
  room without the pass looks as it does now.
- **Long-wave** (§12.4): a solid's emissivity is its material's `lwir`, so the thermal camera sees a hot tripod as it sees
  `burner_metal` now.

## 6. SM1: nothing on the bench changes at once

- The tripod unfolds as now (`part(0.0, 0.45)` the ring and the gauze widen, `part(0.4, 1.0)` the legs grow from the
  ring down). The back leg grows with the others. A part at share s is the same solid, cut at s of its length.
- A stopper taken into the hand (layer 1), carried, or tilted with its flask: its shading follows its normals, which do not
  change with its place. A specular reflection of the room's faces moves with it continuously (`room_face` is continuous
  in place).
- The room's lights switched are the player's act and scale everything at once, as today.
- No body changes kind in play. The change from `Slab` to `Solid` happens at the land.

## 7. Invariants (GAME_SPEC §18; each with a self-test that fires on a corrupted input)

| Id (proposed) | Property | Self-test fires on |
|---|---|---|
| O54 | A solid sends back no more than it receives: at every band, `R (1 - F) + F <= 1`, with G within [0, its bound]. Energy (O1's ground) | a material row with R > 1; a G not normalised |
| O55 | White furnace: in a room lit the same from every side, a solid of one diffuse material is one colour across its silhouette, within EYE_VISIBLE / 4 | a normal not unit; G's coefficients for the wrong basis |
| O56 | A solid's front: its normal is unit and faces the eye at every covered sample, and a lathe's cover across a pixel row is 2 R(y) wide within 1/16 px | a profile read with its sign flipped; a radius read at the wrong height |
| SM1 | (kept) the tripod unfolding and a stopper carried, walked frame by frame | (SM1's own) |

## 8. Tests

### 8.1 Written now, failing (`native/tests/game/test_pilot_solids.cpp`; syntax-checked, not built)

| Test | Why it fails today |
|---|---|
| `pilot_solids: the solids file parses: each part a revolved profile, a cylinder or a box in cm, of a material it has (Stage 1493)` | `data/solids.json` does not exist (`REQUIRE` on opening it) |
| `pilot_solids: every number in the solids file has a source, and every measured material its row in DATA_SOURCES (Stage 1493)` | `data/sources.json` has no entry under `solids.json/solids/` or `solids.json/materials/` |
| `pilot_solids: a stopper's drawn body is a solid whose shading varies with the light's angle (Stage 1493)` | `stopper_1/body` is a `Slab` of `rubber`: one colour at every pixel, so its middle and its limb (12 % in) are the same on the eye metric (difference 0, not over EYE_VISIBLE) |
| `pilot_solids: a tripod stands on three legs under its ring, each a solid part of its own (Stage 1493)` | today's tripod has no `burner/flask/leg back` and no `burner/flask/ring`: two bars and a gauze slab (`ui_compose.cpp:2904-2909`) |

### 8.2 Written with the build (they need the `Solid` kind)

| Test | Holds |
|---|---|
| `things: a solid of revolution against the truth's rays, at its edges and its middle (Stage 1493)` | `test_things.cpp`'s `worst_of` over a lathe, a cylinder and a box: under EYE_VISIBLE at every covered pixel |
| `things: O54, O55, O56 and their self-tests (Stage 1493)` | §7 |
| `solids: each measured material reflects its source's spectrum at its source's conditions (Stage 1493)` | the gate tests of §4.1, one per fetched row |
| `solids: a metal's F0 row is Fresnel's at normal incidence from its n + k (Stage 1493)` | datagen's row against `chem::optics`' Fresnel (Stage 92's test extended) |
| `ui: the flat room draws a solid as its silhouette in its mean colour (Stage 1493)` | `ui_flat.cpp` |
| `smooth_screen: the tripod unfolding and a stopper carried change nothing at once (Stage 1493)` | SM1, frame by frame at 1/60 s |
| ctest `shader_budget`, `shader_compiles` | the three new functions within their rows; the compile within its budget |

## 9. Frame cost

The pilot adds at most 1 body a stopper and 6 a tripod (ring, three legs, gauze and its centre). The proposed budget, to be
checked against the mock-up's numbers before code:

- **Per pixel:** only pixels a solid covers pay. A lathe is a loop over at most 7 segments, a square root, a 9-term dot
  for G, a Schlick term and one table read for the panel's lobe. `room_face` is called only below alpha 0.1, and none of
  the pilot's materials is that smooth.
- **Measured** on this Mac, at 1080p, with a flask on a tripod over a lit burner and two stoppered funnels
  (`make pass-cost` on a play made for it): the frame's median grows by no more than **0.2 ms**, about 2.4 % of the user's
  120 Hz frame. The pass's compile (`tools/pass_compile.py`, ctest `shader_compiles`) stays within its budget, and
  `tools/shader_budget.json` gets the three functions' rows (ctest `shader_budget`).
- **If over:** the specular lobe goes first (diffuse only for alpha > 0.6); then the luminaires go into G alone.

## 10. Records it moves

No lab digest moves: nothing in the lab changes (`bench/verify/*.jsonl` untouched). The screen's records that may move,
each re-made and listed (within its resolution, in this TDD; beyond it, for the user by `make approvals`):

- `bench/o4/screenshots.json`: the demo's shots with its flask on the burner's tripod (which of the 15 show it is read
  from the shots at build). Pixels off may change where the GPU and the truth part on the new kind.
- `bench/carry/*_gpu.json` and `bench/carry/carried*.json`: where a play's moves cross a tripod or a stopper (to be
  checked at build; `carried_opaque` and `view_moves` are the candidates).
- `bench/smooth/<id>.json`, the SM1 walks: experiments with a stopper on their bench (demo, vacuum, manometer, vapour,
  dumas, emulsion, separating_funnel, extraction, triiodide, iodine, magnesium_oxide) and those with a burner, whose walks
  heat over a tripod (demo, vacuum, rate, precipitate, boiling, mountain, manometer, hydrate, carbonate, vapour, solubility,
  entropy, quota, boiling_point, heating_curve, antacid, qualitative, flames, mixtures, dumas, iodine, cold_finger,
  cold_flask, layers, sides, copper_cycle, magnesium_oxide, alum, specific_heat). A row moves only where the tripod's
  unfolding was itself a row. The rule is that none is recorded: SM1 rows are made smooth in the stage.
- The pass's times (`make records`' times-record, the Mac's), for §9.

## 11. Mock-up (before code)

Per the track's rule ("the stage opens with a MOCK-UP picture to the inbox before code"), the first thing tomorrow:

1. A script outside the build (`tools/mockup_solids.py`, Python, `-I`, not a gate) renders the stopper and the tripod at
   the bench's scale (11.75 px/cm, and at 4x) by §3.2's closed forms and §4.2's light. Its inputs are the materials'
   **placeholder** spectra (today's `rubber` and `burner_metal` rows; iron's n + k from `metal_iron.csv`, which is real)
   under the room's spectrum, brought to sRGB as the display does.
2. One picture, three columns: today's flat drawing (a screenshot of `make play-ready`'s demo at the tripod), the solid
   in rubber and black enamel, and the solid with a cork stopper and a zinc-plated tripod. Each at 1x and 4x.
3. To the inbox: `make ask KIND=question SUMMARY='Stage 1493 mock-up: stoppers and tripod as solids' QUESTION='...'`,
   with the picture and the questions below. No code until the user answers.

## 12. Where it goes

| File | Function / line | Change |
|---|---|---|
| `data/solids.json` (new), `data/schema/chem-solids-1.json` (new, printed) | — | §3 |
| `data/optics/*.csv` (new: `rubber_natural`, `cork`, `black_enamel`, `kaolinite`) | — | fetched spectra, each with its header, as `metal_iron.csv`'s |
| `data/sources.json`, `docs/DATA_SOURCES.md` | a "Solids of the pilot (Stage 1493)" section | every number; the gate tests |
| `native/game/include/lab/schema.hpp` | its tables | the `chem-solids-1` format |
| `native/datagen/datagen.cpp` | beside the optics' embedding | `data/solids.json` embedded; profiles' slopes; F0 and tint rows from n + k; G's 9 coefficients; the panel lobe table |
| `native/game/include/lab/solids.hpp` (new) | `struct SolidPart`, `struct SolidMaterial`, `const Solid *solid_for(std::string_view kind_or_support)` | the generated parts, read at compose |
| `native/game/include/lab/optics_scene.hpp:548` | `enum Shape` | `Solid = 10`; `OpticsBody` gains `const SolidPart *solid`, `float px_per_cm`, `float share` |
| `native/game/src/optics_scene.cpp:1450-1500` | the thing's set | a solid's diffuse row; its F0 and tint rows into the scene's spectral table |
| `native/game/src/optics_scene.cpp:1547,1659` | accept and `FORM` | form 10; its spare vectors (`REFRACT` to 12) packed |
| `native/game/shader/optics_pixel.glsl:448` | `thing_at` | form 10's outline |
| `native/game/shader/optics_pixel.glsl:1606` | `layer_of` | form 10's normal and light (`solid_at`, `solid_normal`, `solid_light`) |
| `native/game/src/ui_compose.cpp:2123-2124` | `add`, the stopper | its file's parts as `Solid` bodies over its box (a lid: its own solid, later) |
| `native/game/src/ui_compose.cpp:2900-2911` | the supports, the tripod | the tripod's parts (ring, three legs, gauze, centre), or the triangle's, each cut at its unfolding share |
| `native/game/src/ui_flat.cpp:322` | the flat room | a solid's silhouette in its mean colour |
| `native/game/src/lab_report.cpp`, `ui_inspector.cpp` | — | none (what the stopper is made of is the lab's `wall`, unchanged) |
| `tools/shader_budget.json` | — | three rows |
| `native/tests/game/test_pilot_solids.cpp` | — | §8.1, then §8.2's |
| `native/tests/game/test_things.cpp` | — | the solid against the truth; O54 to O56 |
| `GAME_SPEC.md` §12.3 ("A thing of the lab that is a solid"), §18 (O54 to O56) | — | the rules |
| `docs/ARCHITECTURE.md` | the map (`solids.hpp`), the lab's Stage 1493 clause | — |
| `docs/roadmap/ROADMAP.md` T-3D-1, `REQUIREMENTS.md` R-3D-1 | — | "Partly: Stage 1493 (the pilot)" |

## 13. Open questions for the user

1. **Corks or rubber?** Every stopper in the game is a latex rubber bung (`"wall": "latex"`). Should the pilot draw them
   as solid rubber bungs, and add cork as a second stopper (with the kernel data a cork wall needs), or turn them all into
   corks? Recommendation: rubber bungs as solids now; cork as a material ready in the file, a cork stopper later.
2. **The lab's lights.** Two ceiling panels over the bench and slightly toward you, lighting only the new solids in the
   pilot. Or put them into the room for every reflection now (the glassware would show them too, and its records would
   move)? Recommendation: solids only in the pilot, the whole room after your look.
3. **Real heights.** A real tripod is about 21 cm tall; today's stands 8 cm over the burner, and the flame is solved at that
   gap. Keep today's heights for the pilot (only the look changes), or move to real sizes (taller tripod, the flame's gap and
   its records with it)? Recommendation: keep heights in the pilot.
4. **Gloss.** Stage 92 drew metal pieces diffuse at your choice. The pilot's tripod has an enamel's gloss and a highlight
   from the panels. Should the metal pieces in vessels stay diffuse?
5. **The tripod's finish:** black enamel (the usual school tripod), bare or zinc-plated steel? And the gauze with a white
   ceramic centre, or bare wire?
