# TDD 281: A later branch's light from beyond, as its geometry (Stage 281)

GAME_SPEC §12.3, §18 (O12). The roadmap's T-REN-3, its last part: Stage 169's Open, and Stage 253's (`docs/TDD_253_REKEYED_FRAMES.md`
§5). Claimed 2026-12-07; the shader's part waits for peer 69's Stage 287 (T-REN-LEAN-4, the same source), which lands
first.

## 1. What is there

Stage 169 kept a later branch (a ray's third leg, walked from inside the body whose surface turned it) as geometry where
it meets that body, and as light past it: `bbeyond`, what it brings from beyond its own body (the wall where it lands,
and the bodies it meets after: `ray_shade_from`), at each of a kept beam's four nodes, for each of its two records
(`bbeyond0/1`, the beam's vec4s 33 and 39). A body's colours were then left out of its own shape tag, but the colours of
the bodies its branches may meet past it stayed in its key two ways (`optics_scene.cpp`, "what stands behind"):

- **the beam key** (the body's `lie[29]`, the shader's `q.shape.y`): every body on another layer, where the body's
  complex is clear (`mirrored`), puts its colour tag in. A colour change of any of them traces every beam of the body again.
- **the history key** (`SET` z, the shader's `key.w`): the same bodies' colour tags. A pixel's history (the corrections'
  light) starts again. This one stays until the corrections are geometry too (Stage 170, unlanded).

A body of the same layer (tubes standing in their bath: one complex, one layer) is in neither: what a later branch meets
of it is light kept as it was.

## 2. What was measured (2026-12-07, main at edd5f4630)

**O12 does not hold on main in Le Chatelier's tubes** (`data/plays/tubes.json`, the CPU's frames at every eighth pixel,
the lab at 1/120 s a frame, O12 every fifteenth frame): it fails at 75 of 82 checks, from the `settled` mark on. The
value apart is always `bbeyond0` (x, once z): kept 0.00524999 against 0.00524984 traced afresh, once 0.005250 against
0.005265: the tubes' colours as they change (warm and cool tubes, their equilibria), met by a later branch of the bath.

| Mark | pixels apart, kept and with nothing kept (of 32,400) | the worst on the eye metric |
|---|---|---|
| settled | 8 | 0.43 |
| close (zoomed 1.25) | 384 to 499 | 1.80 |
| whole, carried, set down | 446 to 503 | 0.73 |

Nothing visible (8 is), but a kept beam stands as long as its shapes do, so the error grows with the change of colour.

**What the colours in the beam key cost** (`chem_tool study pass --build double`, every play, beams traced at each mark;
the colours left out of `lie[29]` against as it is):

| Play | beams traced | rays | where |
|---|---|---|---|
| bench | 48,605 → 48,471 | -0.4 % | the pour (5,090 → 4,956) |
| tubes | 20,339 → 19,924 | -2.9 % | set down (1,221 → 806) |
| the other eleven | the same | 0 | |

Left out without a fix, the stale light moved 2 pixels by 5 at most (bench) and 1 by 0.7 (tubes).

**The hand-made case** (`test_kept.cpp`, Stage 281): the tubes at the `zoom` mark, every liquid eight times as dark and
nothing else: no beam is traced again, and 19 of the 341 pixels that hold kept beams keep them as they were.

## 3. Design (the user chose (b), 2026-12-07)

A later branch meets no body past its own in all but 1 % of them, and in 14 % where tubes stand in a bath (Stage 169's
§2); one to three then. Two ways:

- **(a) Geometry.** Each body a branch meets past its own kept with its slot, pass and chord, and the wall where it
  lands, at each node; coloured where it is read, as the body's own meeting is. Nothing traced again at any change of
  colour. Up to three bodies at four nodes for two records: some 20 vec4s more a beam (41 to about 61, half as much
  again on every kept beam's read and pool), for the 1 to 14 % of branches that need them.
- **(b) A guard, general.** A beam keeps, for each record, a signature of the colours of every body any of its legs met
  past its own (the bodies' `IDS` y, as Stage 169's guard keeps its own body's for a branch that met it again), and is
  traced again where it differs. One float a record. Every body's colour is then out of the beam key (`lie[29]`): a beam
  is traced again only where a body its rays met changed colour, not every beam of a body at a change of any body
  behind it. O12 holds by construction; the cost falls where (a) saves it all.

**Chosen: (b)** (the user, 2026-12-07: "go with (b)"). It holds O12 for every body (the same layer's too, which no key had) and costs one float. It
traces fewer beams than main where a body on another layer changes colour (§2: what the key's colours cost), and more
where one of the same layer does, whose beams main keeps as they were: not yet measured, the first thing 281.1
measures. (a)'s saving over it is those re-traces, at the cost of every beam's record half as large again.

## 4. The invariant

O12 as it stands (GAME_SPEC §18): a kept beam is the beam. New, its case: `test_kept.cpp`, "after a change of colour
alone of the bodies a kept beam's later branch meets beyond its own, the kept beams are the beams traced afresh (O12),
and none is traced again (Stage 281)", marked `should_fail` until the stage makes it hold (it fails on main: 19 pixels).
The stage adds O12 through the tubes play (§2's run: the long tier) and its self-test.

## 5. The guard, built (commit e43f0ce3), and what it costs

- **Built**: `RayMet`'s and `Beam`'s `gset` (the bodies whose light a beam's legs brought as light, up to four; Stage 169's
  one body met again folded in), kept in the record's vec4s 20 y, 21 w, 22 w (no larger: its layers and ways now share 20
  x); each body's light's tag made by the scene's composing (`BUBBLES_DRAWN` w: its rows exactly, its temperatures, its
  glow and bubbles); the colours behind a body out of its beam key. `kept_fresh` (O12) takes a record whose guard has
  moved as not kept (a pixel not read at a frame keeps its record until its next read, which traces it).
- **O12 holds**: the hand-made case (34 beams of 341 pixels traced again, none stale; its self-test, the tags left as
  they were, fires) and the tubes played on (82 checks, 70,280 pixels holding kept beams).
- **What it costs** (`chem_tool study pass --build double`, against main): the bench 0.45 % fewer rays (the pour), the
  nested bench 1.7 % more, **Le Chatelier's tubes 53 % more** (beams traced 20,339 to 70,503; at `close`, zoomed on the
  bath, 15,258 to 62,457): the tubes' colours move at every step of the lab, and an exact tag moves with them, so every
  beam of the bath whose branch meets a tube is traced at nearly every read. And each such pixel's history starts again
  (a beam traced again counts as its rays having moved): at `close` 21 to 25 pixels of 32,400 are visibly apart from
  main's (the worst 20 on the eye metric), against 1.8 at most for the light main kept stale.
- **Tried, not kept**: a beam traced again for its guard alone held as a held one is for its history (`beam_relit`):
  33 pixels went 160 apart on the eye metric (`wip/stage-281/relit.patch`; not understood).

## 6. The hybrid (the user chose it, 2026-12-07), built (commit ba726fce), and what it costs

- **Why**: §5's cost is the tubes' colours moving at every step; a beam's later branch in the bath meets a tube next
  past the bath's own surface. The user chose the hybrid: the body a beam's later branch meets **next** past its own is
  kept as geometry too (which body, its kind, where, its pass, its chord, what it absorbed), coloured where the beam is
  read, as its own body is (Stage 169); what comes from beyond that one is kept as light, and the guard (§5) holds it.
- **Built**: `RayMet`'s `bnext`/`bnwhere` (the next body's slot; where, what it absorbed, the light from beyond it);
  the beam's `nhas`/`npass`/`nchord`/`nabs` (by each way's share) and `nat` (where, the body and its kind, the record),
  kept in the record's vec4s 41-45 (`KEPT_GEOMETRY` 41 to 46, `KEPT_VECS` and `CG_OPTICS_KEPT_VECS` 59 to 64, 16 % more
  pool per bending pixel); `branch_light` composes the next body then its own in one loop, one `slot_does` call (a third
  call grew the step's pass written out by 9 %). A way whose next body is another than the beam's first way's (or none
  of a way that has one) puts that body in the guard. A body's light's tag counts its temperatures only where they show
  (the long-wave view, or a body at 500 K or more: as the pixel's key does).
- **O12 holds**: the hand-made case, 8 beams of 341 pixels traced again (§5's guard alone: 34), none stale; its
  self-test fires; the tubes played on, 82 checks, some 70,400 pixels holding kept beams.
- **What it costs** (`chem_tool study pass --build double`, against main edd5f4630): rays the bench 0.45 % fewer, the
  nested bench 0.14 % more, **Le Chatelier's tubes 6.1 % more** (§5's guard alone: 53 %), the other ten plays the same;
  at `close` (zoomed on the bath) 21,917 beams traced against 15,258. The pictures against the reference with nothing
  kept (`LAB_281_NOKEEP`): at the tubes' marks main 10 to 21 pixels visibly apart, the hybrid 7 to 19 (the zoomed mark's
  noise, both); elsewhere the bench 2 to 3 pixels within 5 on the eye metric, mercury one at 2.5, tubing 1.6 at most.
- **At a change of what lies in a tube** (`test_rekey.cpp`, the bath seen close, 20 frames with a change): 1,668 beams
  traced again of 48,040 read (3.5 %, the test's bound 8 %), 1,293 of them by their guard (a branch that met the tube
  past the next body); the test held every one to the tube's rows (Stage 248) and now takes the guard's too (CI's
  commit gate caught it, `lab_tests.rekey.2`).
- **The compile** (`tools/pass_compile.py`, each pass written out against main edd5f4630): first built, the full passes
  grew 6 to 17 % (CORNERS 16.5 %); `ray_met`, written out five times, composed the branch's light twice (from the next
  body, then from the one after it), and `beam_took` called `beam_next` once per record. One walk now gives both
  (`ray_shade_split`) and `beam_next` is called once, after the loop: every pass within 0.5 % of main's (BEAMS 0.4 %,
  CORNERS 0.5 %, SCREEN 0.2 %, the lean passes 0.5 %), the same bits (the tests' counts as they were).

## 7. The GPU and the records (2026-12-07, 40bc4184)

- **O4 on the GPU** (`make screenshots`): every picture's visible pixels as Stages 169 and 172 recorded them, at the
  same places (3_pour_panel 8, 6_monitor_editor 4, 4_boiling 3, 4_infrared 1, 5_crystals, 10_notices and 13_debug 3,
  14_held 5, 7_chosen 1, the rest 0; the worst 14): in O4's open range as before.
- **The frames' cost** (`make pass-cost`): settled 7.6 ms, carry 8.8, pour 28.5, rest 29.2, stir 9.3, fast 8.0,
  infrared 9.6 a frame; the GPU shared with another Godot outside the lock, and main's own runs of the day from 7 to
  20 ms settled: no difference of 281's is within what it resolves. The cost play's rays on the CPU are 0.45 % fewer
  (§6), its passes written out within 0.5 % of main's.
- **Records**: every session reproduces its record, digest for digest (`make sessions-check`); every experiment's
  golden record within resolution (`make verify-check` on Linux's runners, 25.7 min). No record or picture made again.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 281.0 | The study (§2), the case (§4), the design (§3: (b), the user's) | done |
| 281.1 | The kept record's guard: `ray_met`, `keep_beam`/`kept_beam`, `beam_trace` (69: none of it in 287's diff) | built (§5) |
| 281.2 | The colours out of the beam key (`optics_scene.cpp`), the history key as it is | built (§5) |
| 281.3 | O12 through the tubes play (done); its cost in the tubes (§5: the user chose the hybrid) | done |
| 281.4 | The hybrid (§6): the next body past its own as geometry | built (§6) |
| 281.5 | The GPU: O4, the frames' cost; the records (§7) | done |

The study's switches (the colours left out of the beam key, the beams counted at each mark, the field apart in O12) are
not in the tree: `~/Library/Caches/chem-game-v2/wip/stage-281/study.patch`.

## Open

- The history key keeps the colours of the bodies on other layers (§1) until the corrections' light is geometry (Stage 170).
