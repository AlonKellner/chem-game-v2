# TDD 244: The room flat, with no optical pass (Stage 244)

The roadmap's T-GPU-1, the GPU quality knob's OFF tier (`docs/roadmap/GPU_QUALITY.md` §3.1; R-GPU-2, R-GPU-3, and
R-TEACH-7's no-compute paths). It is the second part of the community area's T-COM-DEPLOY, in the order the user
chose on 2026-12-06: installers (Stage 239), then OFF, then a web build at OFF.

Until now the screen drew the room only through the optical pass (compute shaders on a RenderingDevice). On a
machine with no compute (Godot's Compatibility renderer, a browser, a Windows machine without Vulkan or D3D12, a
headless run) the bench was blank: no vessel, no liquid, no flame. The instruments that read the room (the spectral
viewer, the thermal camera) read only inside `compose()`, which only the pass called, so they read nothing. The
same was true for the minutes while the pass's shaders first compile.

**Every digest, record and session is as it was**: the lab is not touched, and a screen with a pass draws as before.

## The design

- **`Ui::set_flat(bool)`** (`cg_ui_set_flat`): the screen has no pass. Its `draw()` then:
  - **composes the room itself**, once a frame (a host paints twice a frame, under and over the pass);
  - **reads the probes there**, as `optics()` would. So every instrument reads, with the same rays and the same
    budget as with a pass. With a clock that stands, a flat probe's counts equal a passed one's exactly (R-GPU-3);
  - **paints every body flat** (`ui_flat.cpp`), spliced into the draw list at `above`: after what is under the pass,
    before what is over it. Every other command is as it was.
- **The flat painter** walks the bodies `compose()` gives the pass (`OpticsBody`), each in one flat colour:
  - a **slab** or a **grating**: a rectangle in its surface's colour in the room's light; lit (a lamp), its light's;
  - a **bar**: a line; a **cone** (a flame): a triangle in its emitter's colour;
  - a **screen**: its picture (a `DrawImage`), or a dark rectangle; a **sensor**: a dark rectangle;
  - a **vessel**: its glass's outside as lines, its base, turned about its pivot by its angle. Inside it:
    - each layer (`BANDS_ROW`) as a polygon between its heights, or the whole liquid as one. The colour is the
      room's light through one chord of the layer (the absorption row at 1 nm, `exp(-row * chord)`, through
      `shown()`, the screen's gamut mapping);
    - the liquid's surface as a line, so a clear liquid reads as one;
    - the sediment in its reflectance's colour;
  - a **balloon**: an ellipse in its rubber's colour.
  - Where its contents' rows are is a body's set (`OpticsScene::body_slot`, new: each body's slot in the packed
    table).
- **The host** (`chem_lab.cpp`) sets the screen flat whenever its pass is not ready: no RenderingDevice, or its
  shaders still compiling. The project falls back to OpenGL (`rendering_device/fallback_to_opengl3=true`) on a
  machine without Vulkan, D3D12 or Metal, where it showed nothing before.
- **A supply's picture is the visible's** (a fix of Stage 61's, found here). A picture is captured on the CPU ahead
  of need and kept by the host under its supply's key, in its user folder, which every worktree shares. Captured
  while the debug infrared view was on, it was the long-wave range's: a room at 20 C, one dark purple. The play of
  the screenshots captured one at its `4_infrared` step, in a tree with no pictures built, and every run after
  showed it, the GPU's too. `capture_one` now composes in the visible range, whatever the view. Two such pictures
  (`554e762913c56f35`, `3289a76859c78321`) were taken out of `user://pictures.json`; a backup is in the session's
  scratch.
- **The flat bodies are no part of the wall.** `compose()` reads the wall as painted from the draw list's commands
  under the pass (`room_drawn`, which a supply's picture is captured against where no body is). A flat screen's list
  holds the frame before's flat bodies there: `compose()` passes over them (`flat_from`, `flat_count`).

## Measured

| What | Value |
|---|---|
| The screenshots' play under Godot's Compatibility renderer (`--rendering-method gl_compatibility`, M3 Pro) | every step drawn flat: the flask's blue copper sulfate solution, the glass, the burner's flame, the balloon, the wires, the parts; the instruments' readings in their panels |

## Tests

`native/tests/game/test_flat.cpp`:
- with no pass, the instruments read from the screen's own draw (no `optics()` called); a plain screen's do not;
- every placed body is painted; the commands under and over the pass are unchanged and `above` moves by what was
  added; points and images are only appended; `set_flat(false)` gives the list back as it was;
- a copper sulfate solution's liquid is blue;
- a flat probe reads exactly what a passed probe reads, frame for frame, with a clock that stands (R-GPU-3);
- a supply's picture captured with the infrared view on, flat or with a pass, is the visible's, the plain screen's
  (without the fix: one dark purple, on both).

`make run FLAT=1` opens the game under Godot's Compatibility renderer: the room flat, as a machine without compute
sees it.

The screenshots (`make screenshots`) take flat pictures when the pass is off, and hold none to the truth (O4 needs
the pass).

## Phases

| Phase | What | State |
|---|---|---|
| 1 | `body_slot`; `set_flat`, the flat painter; the host flat until its pass is ready; the OpenGL fallback | done |
| 2 | The probes read when flat (R-GPU-3); its test | done |
| 3 | A supply's picture in the visible range; the wall without the flat bodies; a liquid's surface's line | done |
| 4 | Docs | done |

## Open

- **A thermal camera's screen and a sensor** are dark rectangles. Their readings show in their panels, but there is
  no CPU long-wave picture (GPU_QUALITY §3.1's optional 80×60 picture).
- **A tube's stretch**, and anything of glass with no shape here, is its rectangle's outline.
- **Replays** (`shown_scene`) are not drawn flat: a replay's room needs the pass.
- **A tilted vessel's liquid** turns with the vessel (no level surface while pouring).
- **No refraction, reflection or haze**: what OFF is, by design.
- **The web build** at OFF: the next part of T-COM-DEPLOY.
