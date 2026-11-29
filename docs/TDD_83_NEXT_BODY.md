# TDD 83: A ray's next body (Stage 83)

## The request

The user, at Stage 71's sign-off (2026-11-27), kept as Stage 77's second item and moved to a stage of its own: "when a
vessel is inside a vessel - rays should be rendered as entering the outer vessel, and then proceeding to hit any
surface along the way and reacting accordingly, including the inner vessel. For example, a ray may enter the outer
vessel, then enter the inner vessel, then exit the inner vessel, and then exit the outer vessel, and only then reach
a wall. It should be correctly simulated." Asked again on 2026-11-28 ("it doesn't look like the inner vessel is inside
the outer one ... Is that simulated?").

Stage 83 was chem-game-v2-8d's in the tubing plan approved on 2026-11-28 (94 -> 95 -> 83 -> 96). On 2026-11-28 the
user approved its handover to chem-game-v2-a7, by 8d's counter-proposal: 83 now, while 8d builds 95; clear-surface
reflection (branch `reflection-branches-wip`) after it as Stage 109, by the same hands, so the kept beam's record is
designed once. What 8d's Stage 96 (bent cylinders) needs of it:

1. a ray leaving a body meets the nearest body in 3D wherever it stands: beside it on its own layer, behind it, or
   inside its liquid;
2. a body has a depth of its own, a Z offset within its layer, in both tracers;
3. held on new scenes by O9, O15 and O16: a test tube in a beaker of water seen through the beaker, and two cylinders
   crossing at different depths;
4. nothing in the next-body search assumes a body's axis is upright (96 gives each patch a frame of its own; a tube
   is a chain of patches split into bodies of at most 64 patches, seen through each other);
5. the pass's cost reported (`make pass-cost`): a bench will hold ten tubes.

## What was there (a survey, 2026-11-28)

- Both tracers have two levels: a body's own tracer over its own patches in its own frame (the pass's `trace_shape`
  and `trace_body`, `native/game/shader/optics_pixel.glsl`; the truth's `trace::trace` and `exact_body`,
  `native/game/src/optics_trace.cpp`, `optics_reference.cpp`), and a world's loop layer by layer (`ray_met`,
  `exact_ray`): in each layer the bending body whose rows hold where the arriving line crosses the layer's plane and
  which the line meets first is traced, then the layer's flat things at that crossing, then the layer behind.
- A ray leaving a body heading away from the eye never met another body of its own layer. A ray turned back toward
  the eye or sideways met the nearest of every body in 3D (Stage 78.5: `box_meet`).
- A body's trace knows only its own surfaces and air around them (medium 0 has index 1).
- A vessel standing in another (`ItemView::stands_in`, Stage 71) was drawn on layer 1 (`ui.cpp`: "standing in a
  vessel, drawn before it: Open"): in front of the bath's glass and liquid, the bath's liquid never seen through it.
- The shapes' head (SHAPE_BLOCK 10 vec4s a body) has two numbers free: lie[38] and lie[39].
- The kept beam (KEPT_BEAM 25 vec4s) records the first two bodies that bent a ray.

## The design (GAME_SPEC §12.3, "A ray's next body")

- **Depth**: `OpticsBody::depth` (pixels), the head's lie[38]; a body's axis at `-layer * gap + depth`, a flat thing's
  plane there.
- **Within**: `OpticsBody::within` (a body's index, -1 none), the head's lie[39] (its index + 1). A group: a body
  that stands in none, and those standing in it and in them, at most four, ordered by how deep they stand.
- **A group traced at once** (both tracers, written apart): the ray's place and way in the outermost one's frame; each
  member's patches met in its own (its offset, turn and scale from the outermost's); a member's medium state kept
  for each; the medium where the ray is, the innermost member's whose state is not outside. A member's surface met
  inside a member that stands deeper is no meeting (its state alone changes). Leaving a member, the ray is in what of
  the next one out is there, asked at the place (`inside_medium`: its liquid, the air over it, its sediment).
  Fresnel and Snell between the two media's indices; absorption by the medium the ray is in; each member's own
  passing, turned share, absorption, chord and route; the first meeting's distance, the order of the slots.
- **The next body**: in a layer, after the group the arriving ray meets first, a ray heading away goes on to the
  nearest group of the same layer whose box it reaches with its own surfaces ahead (not the one it left), within the
  four bodies; flat things are read where the arriving line crosses their plane, as before. Candidates are groups'
  outermost bodies.
- **Signatures**: a body's signature of what its rays can reach takes in the bodies of its own layer that share its
  rows (a group's members among them).
- **The lab**: a vessel standing in another is on that one's layer, at its depth, within it.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 83.1 | Spec (§12.3 "A ray's next body", §18 O29, §20), this TDD | done |
| 83.2 | The scene: `depth`, `within`, the head's lie[38], lie[39]; a group's bodies laid together (each after the one it stands in, by how deep it stands); signatures | done |
| 83.3 | The truth: `trace::trace_group`, `exact_group`, `exact_ray`'s next body; O29's closed form | done |
| 83.4 | The pass: `trace_group` (`trace_shape` its one-body case), `trace_body`'s group, `ray_met`'s next body, `trace_passage` (O15 on a group); O9, O29, O15 and O16 on the new scenes; every optics test as it was | done |
| 83.5 | The lab: a vessel standing in another within it (`Ui::compose`), the view scaling a depth; the freezing point's bath on the CPU against the truth | done |
| 83.6 | The GPU: the cost play against main's back to back, the walk in phases (below); `data/plays/nested.json`'s pictures; the user's eye | done but the user's eye |
| 83.7 | CHANGELOG, `make gates` (passed, 2026-11-29: core, 1,078 ctest entries, ASan+UBSan, the Godot suite 13 of 13, goldens unchanged, the step's cost +0.0 % against main's), the user's sign-off | gates passed |

## The pass's cost on the GPU (83.6)

Measured with `tools/play.gd` on the cost play (the M3 Pro), Stage 83's build against main's (709dd1a, its own worktree)
back to back, while the machine's load average stood at 20 to 60 from other sessions:

- **First built, the pass cost 20 to 60 % more a frame and took 8.5 minutes to compile** (main's: about 85 s). The GPU's
  compiler writes every call of a function out where it is made: the first walk traced a body from three places of
  `ray_met` (a layer's first group, the chain, a ray turned back), each now with two tracers (one body's loop, the
  group's), at every place `ray_met` is itself written out. A loop with a bound the compiler cannot know (not
  unrolled) changed nothing; a group's members read from the scene where needed (not held) and a group's size and
  mirror on its first body's head (one read) a little.
- **The walk in phases** (`WALK_LAYER` ... `WALK_TURNED`, a step of one loop each): a body traced in one place of it.
  The compile 512 s to about 180 s; a frame as main's or less in most runs.
- **One tracer** (a body alone traced by the group's loop) compiles in less, and costs more a frame (from the cache:
  36.9 ms settled against main's 23.5): kept as two, a body alone by its own loop (`trace_one`).
- **The runs are bimodal**: one build's runs alternate between about 9 and 33 ms a frame settled (main's: 23, and 10
  in the run after its compile); the run after a compile is not the runs from Godot's cache. Under the load the
  comparison is not settled: to measure again on a quiet machine before the merge.

## What was found on the way

- **A body made to no standard has no ends.** A vessel drawn as no glassware (the pour's stream, the test scenes'
  vessels) is a cylinder without caps: only its rows bound it. Found by its box (2 pixels round its rectangle), a ray
  met it beyond its rows: `layers.4` showed it against the truth, and O12 (`kept.2`) as beams kept for a stream's
  segment that a ray met past its end. Such a body is found as before, where the line crosses its plane within its
  rows (`reaches_group`; the truth's `reaches`); glassware by its box.
- **What a ray turned back meets is what its pixels follow.** Stage 78 let a ray turned back toward the eye or
  sideways meet every body, and a mirror's pixels follow every body; a clear rim's pixels follow only those behind
  them and of their layer, sharing their rows. The old pass skipped a body whose loose box held the place the ray left
  from (the truth did not), which hid it; with groups found by their own boxes a rim's ray of the flask met the bottle
  carried over it, which its pixels did not follow (O12, `kept.1`). Now (both tracers, and the signature in
  `optics_compose`): a mirror's turned-back ray meets every body; another's, those on its layer and behind it that
  share its group's rows; the forward chain likewise. Widening every body's signature instead would read every bench
  vessel's pixels again while anything is carried at its height (their histories begun again: grainy rims while
  carrying).
- **A body's rectangle is the scene's in single precision**: a tube standing at a beaker's axis is a float's rounding
  off it (2e-6 px) and of its scale; O29 holds its chords to 1e-7 of themselves.
- **A body's entry** is now how far the ray went before it met any surface of its group (both tracers); before, all
  its way through air, re-entering rays too.

## Open

- A tube in a coloured bath shows its own glints and haze a little darker than they are: each body's light is gathered
  as one, the outer one first (§20).
- A ray turned back by a clear surface meets only what is on its layer and behind it, in its rows (above); a mirror's
  meets everything.
- The crushed ice of an ice bath is its sediment (Stage 71's floating solid drawn on the floor): it ends a ray before
  the tube standing in it.

- **Le Chatelier's bench runs slower than real time at any speed** (the user, 2026-11-29, during 83's playtest; not of
  Stage 83: the lab's step is untouched, +0.0 % against main's). The host gives the lab's steps 3 ms of a frame
  (`LAB_STEP_BUDGET_MS`, Stage 36); this bench's step costs 3.3 to 4.9 ms on the loaded machine (the free lab's 0.04,
  the freezing point's 1.1), so a frame holds one step at most and no speed adds any. Taken apart (the bench's items
  removed in turn, `Lab::advance` timed): its seven empty test tubes about 0.35 ms a step each (the bath with them
  2.8 ms, the bath alone 0.3), its six small solutions about 1 ms between them; not the 80 C bath, not the room's
  carbon dioxide (4.3 ms without it, 4.9 with: within the noise). Sampled (`sample` on the timed advance), the step is
  the chemistry's: `mix_of` (a cell's mixture for the activity model) about a third, `stands`, `feasible_extent`,
  allocation (`memset`, `memmove`), then the invariants' checks (the tests' build checks them; the game's does not).
  An empty test tube's equilibria seem solved again every step though nothing in it changes; the free lab's empty
  beakers and flask cost almost nothing. A stage of its own (the user's agreement, 2026-11-29): find why, keep a
  settled cell settled, a test holding this bench's step under the budget. **Found in Stage 113** (`docs/TDD_113_CHECKED_STEP.md`): the
  account above measured the tests' build, which checks every step; in the game the frame's first step is checked, and
  that check (P1) cost the whole budget. Fixed there.
- **The pass's cost on a bench of many vessels** (requirement 5, measured after the merge, 2026-11-29): Le Chatelier's
  bench (15 vessels, its 7 test tubes filled, 3 stood in its water bath; a play of it, `tools/play.gd`), main before
  Stage 83 (94b4bb4) and after (536aa94), back to back, three runs each, the load 13 to 35: at the room's whole view a
  frame 28.8 ms before, 52.8 after (+83 %; carried +51 %); at a closer view of the bath alone the same (11.0 and 10.5).
  On the CPU the two do the same work (61,320 rays over 30 settled frames, no beam traced again, the same time), so it
  is the GPU's: neither the signatures (the old ones: no better) nor the chain's search (3 to 4 ms) nor a body's
  record held once less (2 ms) is most of it. Most likely divergence in the walk's phases (the threads of a group in
  different phases run every phase's code at each turn of the loop; a bench of many vessels mixes them most) and the
  registers a body's group record takes. A renderer stage of its own, before tubing's benches.
