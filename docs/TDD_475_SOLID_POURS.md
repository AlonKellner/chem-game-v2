# TDD 475: solids poured by hand as liquids are (Stage 475)

GAME_SPEC §13 ("To a mark", "A hand's pace", decanting), §12.3 (a powder's stream), §20 (`sediment_one_bed`).

The user, 2026-12-14:

> For some reason, hand pouring with solids is very broken. First of all, pouring doesn't count solids in the volume,
> and planning the pouring of solid volumes is not possible with the hand pouring visualization. [...] Solids should
> be pourable just like liquids. When pouring, they should pour last, after all liquid layers, and then the solid
> layers in their order. Also, the pouring animation should look similar for now, perhaps a future iteration will
> change the animation for dry/wet solids when compared with a pure liquid, but for now make it the same.

**Why it was broken.** The lab's pour law already moved sediment: it is decanted, and runs once its flat section
stands over the lip. The screen's hand counted only liquid:
- The pour bar, its target and its stops, the plan's `pour_means`, and the target bar's `into0` all read
  `ItemView::liquid_ml`. The bar left out the vessel's solids, and its target was clamped to its liquid.
- A powder alone had no bar (GAME_SPEC: "a powder alone shows none"). It went down a slow-creep path of its own
  (`tilt_pace`, `TILT_SLOW`), with no five-second plan and no target.
- `Lab::pour_tilt` searched only the liquid's rate, so no plan could aim at a rate of solids.
- A powder's stream was a straight column dropped beside the lip, not a stream leaving it.

**The user's choices (2026-12-14), asked before the plan:**
- **A solid counts as it stands**, as the vessel's marks would read it: a dry bed its full height, gaps between the
  grains included; a wet bed with liquid in its gaps.
- **One bed for now.** A vessel's settled solids pour as one layer after its liquids. Strata of solids are a later
  stage.
- **Strict order.** Settled solids do not run while any liquid runs over the lip. Solids held up in the liquid
  still go with it.
- **The same animation** for now.

## Phases

| Phase | What | Status |
|---|---|---|
| 475.1 | The lab: the bed waits while liquid runs (`by_hand`); the head of what runs (`ByHand::runs_head_cm`, the view's `head_cm`, a bit's in the air); `pour_tilt` searches the rate as it stands; `ItemView::bed_ml`, `held_ml` | Done |
| 475.2 | The screen: one hand for whatever a vessel holds (the bar, its stops, the plan, the let-go, the target bar by `held_ml`); the powder's own pace gone | Done |
| 475.3 | The bars draw the bed: its band at its foot in its sediment's colour, the liquids over it less its gaps, its top a boundary; `pourbar:bed`, `intobar:bed` | Done |
| 475.4 | A powder's stream along a liquid's path from the lip, its grains a cloud through it | Done |
| 475.5 | Tests; records; docs | Done |
| 475.6 | The user's look and sign-off | Done (2026-12-14: "Approved, land it") |

## 1. What a vessel holds, as it stands (475.1)

- `ItemView::bed_ml()`: its settled solids, `(1 − suspended) × solid_ml`, over `bed_share`, the share of its bed they
  fill. That is a heap's packing, 0.5, or a sludge's looser share (Stage 316), and it is what the picture draws.
- `ItemView::held_ml()`:
  - With no solids: its `liquid_ml`. Every liquid's bar, target and plan are therefore the same as before, bit for
    bit.
  - With solids: `max(liquid + solid, bed + held-up solids)`. Under water that is its liquid and its solids' own
    volume. Dry, it is its heap. Partly wet, it is its bed.
- **Why not `condensed_ml`.** A solution's condensed volume is its liquid's plus its solutes' volume. Using it would
  have moved every hand pour of a solution, which this stage does not mean to change.

## 2. The order: the liquids, then the bed (475.1)

`by_hand` gives the sediment's rate only where no liquid runs: `p.liquid` is none, or so thin that a lip's film holds
it (`film_holds`).
- `set_pours`, `pour_starts` and `pour_tilt` all ask `by_hand`, so they agree.
- While the bed runs alone, its head is the one that leaves. It is the view's `head_cm`, and the head of each of its
  bits in the air, so its stream's path and fall are a liquid's from that head.

**What the order does to a wet bed.** The liquid drains first, until what is left stands in the bed's gaps. Then the
bed slides. As it goes, the liquid in its gaps stands over what is left and runs again before the bed goes on. The
vessel empties from the top.

## 3. The plan (475.2)

The hand pours `held_ml` to its target as it poured `liquid_ml`. `pour_tilt` is asked for the rate as it stands: the
liquid's `runs_ml_s` plus the bed's solids over `contents::PACKING`, the bulk the pour law's geometry gives them.
`back_ml_s` (the let-go's die-away) and `pours_now` (the stream's rate) count the bed's run the same way.

Removed: `tilt_pace`, `TILT_FAST`, `TILT_SLOW`.

**The target bar** stays simple addition: what it held at the press as it stands, plus what the pour moves. It no
longer adds the target's solids apart, since `into0` counts them. A dry powder poured into water fills its gaps, so
the target ends a little under the line. This is Open.

## 4. The bars (475.3)

- `paint_bar` draws the bed first, from the foot to `bed_ml`, in its colour. `bar_capture` takes that colour as
  `reflected_code` of the body's `SOLID_ROW`, the flat picture's sediment colour.
- Over the bed come the liquid layers:
  - the liquid in the bed's gaps is taken from the lowest layers up;
  - the rest is scaled to `held_ml − bed`, which also takes in what the liquid holds up.
- The bed's top is a boundary like the others, so it gets an "N mL" note.

## 5. The stream (475.4)

A powder's bits in the air (`Aloft::solid`) are drawn as a liquid's length is:
- one path body, from the lip at its head and turn (leaving still: the lip as it is now);
- as wide as its rate as it stands;
- from its last bit to its first.

Its body is the powder's own (`of_stream` with `powder`), held up through the stream's volume (`suspended = 1`). Its
grains are therefore a cloud of their own colour through it, and its index is air's, since it holds no liquid.

The old straight column (`column`) is gone; nothing else drew one.

## Tests

| Test | File | What it shows |
|---|---|---|
| The liquid first, then its bed | `test_pour.cpp` | at the full tilt no oxide leaves while water runs; when the bed begins, under 5 % of the water is left; all the oxide out |
| A dry powder's tilt for a rate | `test_pour.cpp` | `pour_tilt` for 0.25, 0.5 and 2 mL/s as it stands gives a tilt that runs that rate within 1 % |
| What a vessel holds | `test_pour.cpp` | a dry powder: its heap (`solid / 0.5`); under water: liquid and solid; a liquid alone: its liquid, exactly |
| A dry powder's bar and pour | `test_ui.cpp` | its bed band to its height; nothing runs in the approach and the bar's second; its stream a path body from its lip; all of it poured; all of it in the empty beaker |
| To a mark over the bed | `test_ui.cpp` | to the 50 mark: within 1 % of the beaker's brim; no oxide moved |
| To a target in the bed | `test_ui.cpp` | the bed begins with under 15 % of the water left; what is left ends at the target within 1 % of the brim; every invariant |
| The target bar's bed | `test_ui.cpp` | the beaker poured into: its bed's band; its line at what both hold |

## Records

- **Sessions:** every session reproduces its record, digest for digest.
- **Experiments' golden records** (`make verify-check` on the runners, then `make verify-record` here):
  - every experiment's readings within their resolution of the records';
  - one digest moved: `freezing_ideal`, one reading by 6.1e-5 of its resolution, its record made again;
  - `alum`'s kept sample points no longer held its shares (point 2), so they were chosen again. They are sample
    points, not readings.
- **Times at a person's pace** (`make times-check` on the runners): every experiment's time as recorded.
- **Goldens:** unchanged (the commit gate).

## Open

- **Strata.** A vessel's settled solids are one bed: two powders put in one after the other lie mixed, and pour
  together. Strata, each addition on the one before and poured from the top down, are a stage of their own
  (`sediment_one_bed`, §20).
- **A solid's own look.** A dry or a wet powder's stream is a liquid's in shape, its grains a cloud through it. The
  user asked for the same animation for now.
- **The target bar's addition** for a dry powder poured into a liquid: the liquid fills the powder's gaps, so the
  vessel ends under the line by up to the powder's gaps.
- **A wet bed slides with liquid on it.** In a real vessel the bed and the last of the liquid go together. Here the
  bed waits until no liquid runs (the user's strict order).
