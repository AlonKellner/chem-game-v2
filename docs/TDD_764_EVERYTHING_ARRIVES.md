# Stage 764: everything a vessel gains or loses at once arrives

GAME_SPEC §12, §18 SM1. The drawing alone changes; no digest and no session's records move.

## 1. Why

The user, 2026-12-22, through the inbox: "I don't like exceptions to smoothness, they should be rare and deliberate, only
when we want something to not be smooth, never by mistake." The rows that came at once were let past: Stage 691's
(a filter's cake, a funnel drained), 719's (glassware's receiver emptied), 752's four (metal_unknown's lumps). Then
triiodide 29 turned main's daily smooth check red (Wall's bisect, on Stage 664): flask_1 went from iodine's yellow to
starch-iodine's blue-black in one frame as the stir mixed the starch in. The inbox asked for one general mechanism, ahead
of U14.

## 2. The decisions (inbox q302, q319; the inbox's split with Stage 720)

| Question | Decision |
|---|---|
| How a solid arrives | Grows in place from the floor (Stage 666's smoothstep), the floor wherever no fall is drawn. A lump's fall from the mouth is Stage 720's (Artifact's: a tip's stream, a lump one large grain). 720 draws the giver's loss and the taker's gain where it pairs them, and adds its skip when it merges onto this. |
| What leaves | The same way: a heap sinking, a vessel emptying. |
| Where it lives | The screen. The lab's transfer stays at once. The lab's own timed transfer is roadmap row T-REN-ARRIVE ("simulationist everywhere"). |
| A colour turning at once | Eased over the same 0.3 s, the iodine clock's too: a real turn mixes through in a fraction of a second, so this is faithful, not a declared exception. It is a floor under Stage 697's blend: it acts only where one step changes a species by a tenth of itself. |

## 3. The mechanism (ui_compose.cpp, ui_impl.hpp)

Stage 666 notes each vessel's liquid at each step (`note_flows`), and draws a layer gained or lost at once coming
(`Flowing::arriving`). This stage adds:

- **Solids** (`Flowing::changes`). A step's change of `solid_ml` beyond what was running is one change, where it moves
  the level visibly. It is drawn by `scale_solids` on every solid amount together: `solid_ml`, `strata` (cm3, species,
  grains), `slabs`, `held_sizes`, `off_ml`, `flocs_per_ml`, the solid species, and the level. The amount alone would
  be wrong, because the heap is drawn from its strata. A vessel left with no solids is drawn from what it last held
  (`take_solids`).
- **A liquid emptied at once.** Stage 666 drew this as it was, at once. Now it is drawn from what the vessel last held,
  going (`take_liquid`: its layers, species, volume of mixing and surface).
- **What a liquid is** (`Flowing::tint`). A step that changes its liquid or dissolved species so that its colour through 3 cm changes by 4 % of the light at some wavelength (`TINT_PATH_CM`, `TINT_SEEN`, by each species' own molar absorptivity) starts a tint. The species are drawn from what was drawn then to what they are, a
  share of the way (`mixed`), for the item and for each layer where the layer count held. With an arrival as well
  (an indicator poured in), both go over the same time. One that starts during another starts from what is drawn.

All three use `ARRIVE_S` (0.3 s of the screen's clock) and a smoothstep, as Stage 666 does. `arriving()` keeps the
frames coming while any of them goes on.

**Their time** (`Flowing::Eased`, `eased_u`). A change and a tint are timed by what the view shows, not by when a
frame was composed. Each keeps the lab's ticks when it was seen, the clock's speed then, and the screen's seconds spent
paused (`paused_s`: paused, held by a guided step, or failed). Its share of the way is the lab's seconds since, at that
speed, plus the paused seconds since, over `ARRIVE_S`. A threaded screen composes a frame from the view its steps began
from (Stage 164/502) and the plain one after them. Both draw a view alike, and a change goes on while the lab stands
(paused), as Stage 666's arrivals do.

## 4. Tests

| Test | Result |
|---|---|
| `test_smooth_screen.cpp`: "a solid tipped in at once rises from the vessel's floor ..." (Stage 764). Three subcases on lab.json's vessels: 20 g of soda tipped in; a beaker emptied at once; 5 mL of phenolphthalein in base. Each counts the samples about the beaker that moved, frame by frame | heap: at most 6 of 10 in a frame (at once: all in one); emptied: 6 of 64; turned pink: 100 of 561 (at once: 104 of 115) |
| Stage 666's four | pass |
| Threaded (Stage 164's pair and frame-after-frame) | pass. The second test now has both screens compose one scene of the view they start from (a frame of no time, then the scene) before its frames. A scene is made against the last one: Stage 431 holds a heap until it moves a 64th of a pixel. A threaded screen's first frame is made, under its painting, of the view its steps began from, which the plain screen never composes. The bench's malachite, tipped from the jar into the flask at once before the first frame, is drawn coming, so the jar's heap moves less than that hold in the first frame (11.0332 px against 11.0244). |
| Strata (Stages 476, 487, 500) | pass. Each now lets the screen settle (paused, half a second of frames) before reading the picture: a solid's change is now drawn coming over 0.3 s |

## 5. Walks

Under the user's rule of 2026-12-22 (about 17:30 UTC, "reduce the amount of jobs which need to run per stage and move
them to be on main"), no walk before the ask (the inbox: land 764 without one). Main's walk attributes its rows to this
land. What it shows of the rows this stage is for (691's crucibles and funnels, 719's glassware, 752's metal_unknown once
it lands, triiodide 29, copper_cycle 7), and of Stage 588's that remain (quota 6, alum 18), is fixed forward under Stage
700's number (the inbox: 700's own code dropped, nothing lands from it).

## 6. Main merged: the heap's subcase known wrong (inbox q547)

Main merged at da4eaf800 (with Stages 679, 793 and others). Stage 679's first view is closer (2.04x where it was 1.22x),
and the subcase "tipped in" then moved 22 of its 23 samples in the tip's frame (it holds at most 0.6 of them). Traced:

| What | Found |
|---|---|
| The heap's ease | right: 0.00001 mL drawn in the first frame. Eased by its volume, the first frame's cone is a fifth of its width; eased by its size (the cube root), 0.2 px. Neither changes the 22 |
| The 22 | the floor's rows (y 906 to 914 about the beaker at 2x): the sediment's first grain draws a white sheet over the whole inner floor (the scene says "holds sediment" from the first grain, at a level a hair over the floor). Pictures were made before and after the tip's frame |
| A residue | an emptied vessel's drawn volume kept a residue (`condensed_ml -= before - solid_ml` by float), which a lying read as a film of liquid on its floor: fixed, the condensed volume now kept exact (`ui_compose.cpp`, `scale_each`) |

The inbox (q547, as q419): main is worse at the same moment (the whole heap at once), so 764 lands with the residue's fix;
the subcase is printed (WARN, with its numbers), never held nor recorded, and named in `data/simplifications.json`
(`heap_first_grain`, GAME_SPEC §20). The sheet is the flaw Artifact named after Stage 720 (fizz 2, freezing_point 3,
freezing_ideal 2) as its next renderer stage; this case goes to it. After that stage lands, a follow-up of mine eases a
heap by its size and turns the check back on.
