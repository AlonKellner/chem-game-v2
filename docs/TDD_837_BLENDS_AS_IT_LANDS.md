# TDD 837: a precipitate a pour makes comes in with the pour

What landed is on the screen alone (below); no behaviour of the lab and no record moves. The mixing law this stage began as was
built, measured, found not to be the jumps' cause and taken out again: its design and its numbers follow, for roadmap row T-Y1-6d.

## What it does

A click's pour runs all its steps in one command, so the screen is handed the finished precipitate. Stage 764 eases in the solids
that came with a pour, but only where they raise the level by what can be seen. A precipitate does not: 36 mg clouds a whole tube.
So a solid that came with a pour is eased in too where it shades: what formed of each solid, its grains' shadows (3 V / d) through
3 cm of the liquid, by 4 % of the light, the two numbers Stage 764 has for a colour. Nothing new is chosen.

| `chem_tool smooth alkaline_earths` (Stage 828's data) | changes at once |
|---|---|
| main | 9 |
| Stage 764 | 6 |
| this stage on it | 0 |

The walker also said "a screen could not be placed ... at another time", on main too. That was the walker's: a step's time is told
after its click has poured, and was compared before the replay is given the click. The next step's time agreed in each case traced (3).
A step whose own input acts is now left to the step after it.

Test: `smooth: a precipitate made by a pour does not cloud its tube at once, but as the pour comes in (Stage 837)`, strontium
sulfate and calcium carbonate: in a frame of 10 ns after the pour, at most 4 samples of a tile may move (the walk's own mark). With
the rule 0 and 0; with it taken out 20 and 19. Its bench is the experiment's 56 by 30: on one half as wide the same solid raises the
level by what is seen and Stage 764's rule eases it already, so a first test there passed with the rule taken out.

| Phase | State |
|---|---|
| The mixing law, prototyped and taken out | done |
| The screen's rule, its test | done |
| Records | none move |

# The mixing law, as it was designed and measured

Inbox requests 442, 443 (A: the pour's own mixing, a prototype first, no tuning; a nucleation
delay for gypsum alone, where an open measurement gives it).

## 1. What happens today (measured)

Stage 828's barium sulfate tube, 2 mL of 0.1 M barium chloride, its reagent poured at full tilt and read every 1/60 s: the reagent
lands in drops of 0.077 g. The tube is one liquid cell. In the step the first drop lands it is mixed through all of it, and the
solid it makes (7.67 µmol, 1.8 mg) stands through 2 mL at once: clear, then 0.9 g/L, in one step. Then the solid grows drop by drop.

- Stage 697's blend law does not reach it: it acts where a vessel is stirred, between layers.
- A layer of its own for what lands was tried there (TDD 697 §3) and merges at once: its fall pays for the mixing in energy.
  How long the mixing takes is asked nowhere.

## 2. The design

A profile in the cell, no new cell (the user's rule: a gradient is one cell with a profile, never many):

- The cell holds all its matter, as now. Beside it, a share of its liquid is **fresh**: what has landed and not yet met the rest,
  with its own composition (a part of the cell's amounts, never added to them: conservation is untouched).
- The cell's fast equilibria are settled for the blended part alone; the fresh part keeps its own balance.
- Each step 1 - exp(-dt / tau) of the fresh part blends in, and its solid forms then. At tau = 0 it is today's law, bit for bit.
- Its cost in the state: one sparse list of amounts a cell, empty where nothing has landed lately.

## 3. To be settled before building

| Question | Known so far |
|---|---|
| tau's law | Read on the page (SRNL-STI-2008-00417, Table 2, p. 16). Best range: Fox and Gex 1956, f h^0.5 D / ((U0 d0)^(4/6) g^(1/6)), 270 < Re < 155,000, its f(Re) not in the table and still to be found; Lane and Rice 1982, 200 < Re < 100,000, its two constants likewise. Grenville and Tilton 1996, 3.0 (L/d0)² (d0/U0), is whole but for 50,000 < Re < 300,000. All are submerged jets in tanks: a pour into a test tube is outside them in size, whichever is taken, and is to be said so |
| Invariant P1 (every cell at its fast equilibria) | must be said of the blended part, with a self-test |
| Readings (pH, a probe) | of the whole, as Stage 697 answered (A) |
| Does the jump go? | unknown: a real barium sulfate tube clouds within the pour. If it stays, back to the inbox with the trace, nothing tuned |

Gypsum (read on the page): *Materials* 2023, 16, 6516: 55 min to the conductivity's fall at SI 2.3 (0.05 mol/dm³ over a solubility of 0.023),
25 ± 1 °C, a 100 mL beaker with a magnetic stirrer; its Table 7 quotes others', 8 to 63 min at SI 2.2 to 2.7 (the two ends read through a
helper). The authors put it down to nucleation on foreign particles, so it goes with the water's dust. No still-solution value found.

## 4. The report owed

All nine tubes of Stage 828, by the click's own path (`pour`, `all`), before and after.

## The mixing time's source (read 2026-12-23)

Fox and Gex 1956, quoted second hand by M. Nordkvist, PhD thesis, DTU, eq. 1.23, p. 23 (the page read as a picture; the
1956 paper itself not opened): t = A T H^0.50 / ((u d)^0.67 g^0.17), SI units, with A = 7.8e5 / Re^1.33 for
250 < Re < 2000 and A = 120 / Re^0.17 for 2000 < Re < 1.6e5.

What it does not cover, to be said in `simplifications.json`:

- its jets were single, inclined and entered at the side, under the liquid; a pour falls from above;
- its tanks were 0.30, 1.52 and 4.27 m across; a test tube is 0.016 m, so the size is extrapolated some twenty times;
- under Re 250 (a drip) it says nothing; no open source found for a pour from above or a vessel under a litre;
- the thesis does not say how nearly mixed "mixed" is, so turning t into the exponential's tau needs a source or a
  stated assumption, chosen before any tube is replayed.

A scratch estimate, not a result: a 16 mm tube with 5 cm of liquid, poured into at 1 to 10 mL/s from 2 to 10 cm, takes
2.7 to 21 s.

## The prototype (2026-12-23, behind `CHEM_FRESH`; no golden, no test yet)

Built in the kernel as section 2 says (`Simulation::fresh_landed`, `settle_blended`). Two choices no source gives, both made on
their own grounds: "mixed" is read as Stage 697's homogeneity (set before any tube was replayed); and each landed parcel keeps its own
blend time, the pool going at their mass-weighted rate (set after the first replay, where the pour's last 0.0015 mL, at Re under 250, had
set the whole tube's time from 2.5 s to 32 s: a trickle does not un-stir a tube). The drops land one a step, each read as a jet of that step's flow.

All nine tubes, `pour` with `all`, every step traced. mg of solid; steps of 1/60 s from the first solid.

| Tube | End | First solid, before | after | Largest step, before | after | 95 % there, before | after |
|---|---|---|---|---|---|---|---|
| sr_so4 | 35.67 | 1.195 | 0.0064 | 1.221 | 0.592 | 28 | 195 |
| ba_so4 | 46.65 | 1.553 | 0.0423 | 1.553 | 0.753 | 28 | 260 |
| mg_co3, x_co3 | 20.39 | 0.098 | 0.0054 | 0.857 | 0.403 | 27 | 125 |
| ca_co3 | 19.91 | 0.653 | 0.0060 | 0.665 | 0.322 | 28 | 257 |
| sr_co3 | 29.42 | 0.971 | 0.0155 | 0.982 | 0.476 | 28 | 259 |
| ba_co3 | 39.27 | 1.284 | 0.0078 | 1.312 | 0.636 | 28 | 258 |
| mg_oh | 5.79 | 0.166 | 0.0035 | 0.194 | 0.094 | 28 | 259 |
| ca_oh | 1.81 | 0.027 | 0.0252 | 0.137 | 0.043 | 29 | 174 |

Every tube ends with today's solid. The blend time is 1.8 to 2.5 s.

Not done: the fresh part is not in the saved state, nor carried when a layer moves; P1 does not yet speak of the blended part; the
invariants' verdict on a run with it on.

## The verdict of the smoothness walk (2026-12-23): the jumps are the screen's, not the chemistry's

`chem_tool smooth alkaline_earths` on Stage 828's data: 9 changes at once today, 7 with the prototype (6 of the nine, and `x_oh` new). The same 7
with the fresh part carried in the save.

Why, by what the renderer was handed (a trace in `optics_scene.cpp`, `sr_so4`): the first solid it ever draws is the finished pour's.

| | Liquid drawn | Solid drawn with it |
|---|---|---|
| today | 2.003 mL, on its way to 4.007 | 35.67 mg, all of it |
| the prototype | 2.003 mL | 11.41 mg, all there is as the pour ends |

The kernel's own first step is 1.19 mg today and 0.0064 mg with the prototype, and no frame shows either. A click's pour runs all its steps
in one command (`cmd_pour`); the liquid's level is then eased on the screen, what is in it is not. In a played-back run the command is simply
done by the next frame (`Ui::Impl::act_beside`); in the live game it runs beside the frames and views in between can be shown: how many a player
sees was not measured. Where the level is eased was not found in the time given.

Flaw found in the prototype: a solid's grains are counted once, by what forms in its first step. The less forms first, the fewer and larger they
end: strontium sulfate's 17.7 um against 3.1. Today's count depends on the first step's length in the same way.
