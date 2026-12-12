# TDD 423: holders: a rack and centrifuge tubes (Stage 423)

T-SEP-2 of the separation track (`docs/roadmap/SEPARATION.md` §6; R-SEP-4). The user, 2026-12-12: "Signed off, land it
and start T-SEP-2". GAME_SPEC §13, the `rack` and "Centrifuge tubes".

**Bit:** no digest, record or session moves. A lab where nothing is held saves exactly as before (the `held` field is
written only for a held vessel), and no bench of the game has a rack yet.

## 1. What was there

- One thing could stand on another: a balance or a spectrophotometer went `under` one vessel (Stage 50, 55). A vessel
  could stand `in` another, a bath (Stage 71).
- Nothing held several vessels. Test tubes stood on the bench's squares by themselves (§20, Stage 85).
- No glassware a centrifuge takes.

## 2. Design

**A kind that holds.** `KindDef::places` (`src/kinds.hpp`): how many vessels a kind holds, one square each along its
foot from its left. The rack has six. The bench centrifuge (T-SEP-3) is the next such kind; its places will be its
rotor's buckets.

**What holds a vessel is where it stands** (the relation as state):
- `Item::held_by` (the holder's index) and `Item::held_at` (its place, from 1).
- A vessel is held exactly while it stands at its place: its holder on the bench, it on the bench, its column the
  place's square and its foot the holder's foot (`Lab::Impl::at_its_place`).
- After every command, `release_held` clears what no longer stands there, as `release_probes` does a viewer's probe.
  A tube placed elsewhere, stowed, trashed or carried onto a balance lets go, and so does everything a rack held once
  the rack leaves the bench. No command has to know about racks to keep the relation true.
- A burst vessel lets go as it bursts.
- A holder's places are read from its held items (`places_of`): one truth, no list kept beside it.

**Commands.**
- `load {rack, item, place?}`: from the bench or the cabinet into the place named, or the first free one.
  - Its foot goes on the bench under the rack's foot. The rack holds no matter and has no foot plate (§20).
  - Refused, with the reason, like the balance's `weigh` (the same reasons where they apply):
    - a vessel wider than the rack's holes (its outside's widest, against `data/instruments.json`'s `hole_mm`);
    - a place taken, or a place the rack has not;
    - a vessel joined, pouring, or with something under it;
    - a rack off the bench;
    - squares taken.
  - A vessel already in the rack moves to the place named.
- `unload {rack, place | item}`: set beside the rack (`set_beside`), refused where there is no room.
- `place` of a rack on the bench is one `move` of it and all it holds; `move` takes what a moving holder holds along.
  Every square is checked as one move's.

**Squares.** `standing_in` takes a second excepted item, so a vessel loading is checked against everything but itself
and its rack. A held vessel's squares overlap its rack's; nothing else may stand on either.

**Save and digest.** `held: [by, at]` on a held item (`src/state_tables.cpp`, since 423, digested: what holds what is
the lab's state). A lab with nothing held saves without the key.

**On the screen.**
- `ui_kinds.cpp`'s `rack` entry is a spectral body of steel wire (`burner_metal`, as a burner's metal). Its two ends
  and its foot's rail stand at the tubes' depth. Its top and middle rails are nearer the eye than the tubes' axes by
  a hole's radius and a wire, so they cross in front of what it holds.
- Its readout lists each place and what stands in it.
- A vessel carried onto a rack is loaded into the place under the pointer (`ui_press.cpp`: a kind with `places`, by
  its lab entry, not by name). Carried off, it is out.

**Centrifuge tubes** (`data/glassware.json`, `centrifuge_tube`):
- Conical, of borosilicate glass, with a screw cap (sealed upright, as a bottle's is).
  - 15 mL: PYREX 8082-15, 17 × 134 mm.
  - 50 mL: KIMAX 0553832C, 29 × 147 mm, rated to 2,980 × g.
- Their profile (`glassware.cpp`): a round tip, a cone to the bore at `cone_mm`, a straight tube to the rim.
- Their brims hold 20.0 and 67.5 mL; the nominal volumes stand at 10.4 and 11.4 cm.
- Graduated every 1 and 5 mL.
- On the bench they take a test tube's footprint: one square wide, six tall.
- Their wall, cone and tip are design values (the listings give none).

**Deferred to T-SEP-3:**
- `Place::Held` (the plan's place for a closed device's contents) and the slot name. A rack's tubes stand on the
  bench, so the rack needs neither. A centrifuge's lid closes over them, and what that hides (drawing, a11y, what can
  be done to them) is the centrifuge's to say.
- The plan's `Item::slot` is `held_at`: `slot` is Storage's already.

## 3. Tests

| Test | What it holds |
|---|---|
| `glassware: a centrifuge tube is its maker's ...` | Each size's diameter and length; a screw cap; its brim over its nominal volume and under half again; narrow at its tip, its bore's above; its cone holding between a fifth and a half of a cylinder's; graduated |
| `rack: a tube loaded stands at its place ...` | The first free place and one named; the rack's places and its report; the world beside one with nothing loaded, the same after a step; every refusal (too wide, a place taken, out of range, not a rack, nothing there, squares taken) changes nothing; saved and loaded the same; the rack carried by `place` and `move` with its tubes; a move refused as one where a tube would leave the grid; a tube set elsewhere lets go; moved to another place; unloaded beside it; the rack stowed lets go of all, which stand where they stood; loaded from the cabinet; a rack off the bench refuses |
| `rack: a lab with nothing held saves as before` | No `held` key until something is held, and none again after |
| `rack: a tube carried onto a rack ...` | On the screen, at a person's pace: carried over the third and the sixth place, each stands there; carried off, out |
| `rack: a picture of tubes in a rack ...` | (Optional, `LAB_PICTURE`) the truth's rays: the rails in front of the tubes |

## 4. Phases

| Phase | What | Status |
|---|---|---|
| 423.1 | GAME_SPEC §13 `rack`, centrifuge tubes; §20 rows | Done |
| 423.2 | The holding relation, `load`, `unload`, the rack carrying, the save | Done |
| 423.3 | Centrifuge tubes: data, profile, sources | Done |
| 423.4 | The screen: the rack's body and readout, a drop loads; palette, about, schema | Done |
| 423.5 | The records: the commit gate's goldens and the sessions unchanged (Bit) | Done |
| 423.6 | Docs: this, CHANGELOG, ARCHITECTURE, the roadmap's rows | Done |
| 423.7 | The user's sign-off | Done (2026-12-12, "Signed off, land it and start T-SEP-5") |

## Open

- **A tube out of a rack stands up by itself** (§20 `no_test_tube`), a cone-floored one too. A real conical tube falls
  over. "Warn, don't refuse" would make it lie down. Left for a stage that lets glassware fall.
- **The rack carries no heat** (§20 `rack_carries_no_heat`).
- **A tube joined on its mouth** (a balloon, a condenser) cannot be carried with its rack: a joined vessel refuses a
  move (the rule every move keeps). A stopper or a screw cap does not join, so a stoppered or capped tube moves.
