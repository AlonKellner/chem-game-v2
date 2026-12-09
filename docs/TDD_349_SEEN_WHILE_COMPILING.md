# TDD 349: every body is seen while the pass compiles (Stage 349)

The user, 2026-12-09:

> at early stages of the shaders compilation I can see the flat lab, but when it gets to around shader 7 I can see
> nothing. Then until stage 13 I get something visual at every stage, but some actions will not render at all or make
> vessels invisible until all shaders compile. I'd want to have some sort of invariant which states that regardless of
> the situation, all vessels and lab animations/elements must be visualized in some manner, if the shader isn't ready -
> it's fine to fall back to the flat lab visualization. The worst thing is for the player to not be able to see the
> elements they need to play.

GAME_SPEC §12.7 "Seen while compiling", §18 O38.

**Bit:** no behaviour of the lab changes, so every digest, record and session stays as it was. What changes is what
the screen draws while the host's passes compile.

## 1. What was found

The pass has 13 shaders, compiled on two threads when the game starts (`OpticsCompute::open`). A cold compile on the
M3 Pro takes 243 to 294 s in all (TDD 259 §3).

| Pass | Cold compile |
|---|---|
| BEAMS_GROUPS | 205–255 s |
| BEAMS | 152–172 s |
| CORRECT_GROUPS | 17–23 s |
| SCREEN | 17–18.5 s |
| All others | under 10 s each |

What was drawn while they compiled:

1. **The flat room went all at once.** The host set the screen flat while `ready()` was false, and `ready()` turns
   true once the four passes over the whole screen (SCREEN, RESAMPLE, METER, EXPOSE) are compiled. In the compile
   order, SCREEN is about the seventh to finish.
2. **The screen's pass hides clear glass.** From then on, until a rectangle's corners, beams and lean beams were
   compiled (BEAMS: about 160 s), `run()` left every rectangle to the screen's pass (`plain`). That pass does not
   read a pixel by its own rays, so clear glass shows nothing, and every vessel, tube and stream vanished. This is the
   "nothing at shader 7" the user saw.
3. **Groups hid everything else.** Where a body stands in another (a stream in the flask it pours into, a tube or a
   thermometer stood in a vessel), its rectangle needs the passes compiled with OPTICS_GROUPS, and BEAMS_GROUPS is
   the last to compile (205–255 s). One grouped rectangle left every rectangle plain, so pouring or standing a tube
   made every vessel vanish until the last pass. This is the "some actions make vessels invisible".
4. **A pass compiled mid-frame lost its frame.** A pass compiled between `upload()`, which makes a uniform set for
   each compiled pass, and `run()` was dispatched with no set.

## 2. The design

- The host tells the screen whether the passes over the bodies read by their own rays are ready:
  - `OpticsCompute::rays_built(groups)` is true when CORNERS, BEAMS and BEAMS_LEAN are compiled (LAB_LEAN; the
    `_GROUPS` ones with `groups`);
  - `cg_ui_set_passes_ready(ui, rays, groups)` passes it on, beside `cg_ui_set_flat`, for the lab's screen and for
    each side screen.
- The screen decides it as the host's pass does (`Ui::Impl::rays_unready`): if any rectangle's passes are not ready
  (with groups where the scene has groups and the rectangle may reach one), the pass leaves them all plain. Each body
  with a rectangle is then painted flat (`paint_flat(true)`, the same painting as the room flat) as the first commands
  over the pass's picture, at `above`. Those commands sit over the pass and are no part of the wall the room's pictures
  read. The bodies drawn flat are copied at the view each frame, including while the view moves (`compose`).
- The rest stays as it was:
  - the room is drawn flat until the screen's passes are ready (`set_flat`);
  - once every pass is ready, nothing is painted flat;
  - the per-pixel source and the passes, their order and their bindings, are unchanged.
- `run()`'s `plain` asks for a pass that is `usable` (compiled, and its set made), so a pass compiled since
  `upload()` waits a frame instead of losing one.

**O38** (`lab::check_O38`), the invariant: with the passes ready or not, every body with a rectangle has a command of
its own painted flat over the pass where they are not, and none does where they are. `Ui::flat_painted` gives each
body's commands. It is held:

- on every bench, with all four combinations of the two ready or not, and with no pass at all, where every body
  composed must be painted (`test_flat.cpp`, in 4 parts);
- on every fifth frame of the cost play at a person's pace (filled, carried, poured into, which stands a stream in
  the flask as a group, and stirred), with neither ready and with the groups' passes alone not ready;
- by its self-test, which fires on a rectangle's body left unpainted and on bodies painted over passes that are ready.

## 3. Phases

| Phase | What | State |
|---|---|---|
| 1 | the lab: `set_passes_ready`, `rays_unready`, `paint_flat(only_rays)` over the pass, `flat_painted`, `rays_flat`; `compose`'s bodies at the view | done |
| 2 | the C API `cg_ui_set_passes_ready`; the host's `rays_built`, `usable`, `lean_on`; both screens told | done |
| 3 | O38 (`check_O38`), its self-test, the benches, the play; GAME_SPEC §12.7, §18 | done |
| 4 | the game, looked at with the passes compiling cold (the user) | |

## 4. Open

1. **The compile time itself.** A cold start takes about 4.5 minutes. About 100 s of BEAMS is the corrections code it
   carries for when CORRECT is not compiled yet (TDD 259 §4). Now that a missing pass leaves nothing unseen, that code
   can go, which is a separate stage. Stage 347 (FPS) is measuring the passes' GPU work, so that stage is to be
   coordinated with it.
2. **Tubes and streams are drawn flat as their rectangle's outline** (TDD 244, Open). They are seen, but not
   shaped.
