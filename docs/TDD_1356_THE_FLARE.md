# Stage 1356: the flare -- a reacting surface has a temperature of its own

T-MISHAP, after Stage 924. GAME_SPEC §13.25 and the invariant catalogue (§18). The inbox's question 1369, answered A1,
B1, C1, D, E with six conditions, on the user's behalf; the user's own q1247 before it ("Land 924 now ... Mishap flare
stage (real ignition) mends them and the three vacuous converge tests").

## What is wrong today

`data/reactions.json`'s `magnesium_oxidation` already has the law and the heat -- a surface law, 148 kJ/mol of
activation, a 1.018e6 prefactor, 602 kJ given per mole of oxide -- and its own text already describes ignition as
something that ought to *emerge*: "the heat it gives heats it further, until it bursts into a white flame and burns as
fast as air reaches it". It does not emerge, because that heat is given to the whole cell that holds the metal --
crucible, contents and air together -- so the ribbon's own surface never runs away. Stage 924 measured the
consequence: after the lid is lifted, 0.00452 mol of metal is left where the row asks for under 0.00051, and main
passes only by standing 60 K hotter. Chem's three `converge` tests are named for a flare and check no burning at all.

## The figures this stage is held to, written before it is built

Condition (3) of q1369: the sourced figures A1 should predict, and the limits, **before** anything runs. If the model
lands outside them it is reported, not pulled to them.

### Ignition: 510 C, and it is not the 650 C this track has been repeating

The number I asserted in my own question, and that Stage 924's TDD and the reaction's own text repeat, is **wrong for
a ribbon**. 650 C is the figure for *massive* magnesium, where ignition sits near its melting point; it comes from
torch-flame testing of commercial bulk metal. What `crucible_lab` burns is a **ribbon**, and for a ribbon the figure is
some 140 K lower.

NOAA's CAMEO Chemicals datasheet for magnesium (Office of Response and Restoration, National Ocean Service, NOAA;
CAMEO Chemicals version 3.1.0 rev 1; read 25 December 2026), under Hazards, Air & Water Reactions, citing
[Magnesium Standard 1967 p. 4]:

> "Magnesium ribbon and fine magnesium shavings can be ignited at air temperatures of about 950°F and very finely
> divided powder has been ignited at air temperatures below 900°F."

950 °F is **510 °C**. The same page's Physical Properties gives "Autoignition Temperature: 883°F (USCG, 1999)", 473 °C,
attributed to no particular form. Note what the 950 °F figure measures: the temperature of the **air** that will ignite
a ribbon, not the metal's own surface. That is the right shape for this model, whose question is exactly what the
surrounding gas has to be doing before a surface runs away.

**The limit.** A ribbon in air, warmed slowly, flares at an air temperature between **470 and 560 C** -- CAMEO's two
figures as the bracket, 473 C to 510 C, with 50 K of room above for a model that is not a rising-temperature
apparatus. Below 450 C it must not flare; above 600 C it must.

### The flame: no single measured figure exists, so no limit is set for it

I looked for one and will not invent it. Published values for burning magnesium disagree by method and by form: about
1340 C from a nineteenth-century measurement, 2740 K from a multiwavelength pyrometer on a powder explosion (a
particle's temperature, not a flame's), 3100 K as a thermodynamic adiabatic limit, and 3900 K as a colour temperature
whose authors attribute the gap to non-equilibrium and unknown emissivity. A commonly quoted 3100 C is the adiabatic
calculation, not a measurement of a ribbon.

So the flame's temperature is this model's **output**, not its input, and the TDD will print what it gives. What the
stage does hold it to is arithmetic from numbers the game already cites: the surface may not pass the adiabatic limit
its own enthalpy and heat capacities allow, and it must stand far enough above the ignition figure that the flame
carries itself when the burner is taken away. "Over 2000 C", which Stage 924's TDD and the reaction's text both claim,
is **not** a sourced figure and this stage stops repeating it.

### What else the model must satisfy

- (1) The surface temperature is a few-parameter profile on the solid's own cell -- the cells-and-profiles rule -- and
  **every** surface-law reaction gains it, not magnesium alone.
- Its heat is inside the cell's conserved energy: no new sink, no new source. A named check in the catalogue with a
  self-test that fires on a corrupted trace.
- (2) The oxygen reaching the surface comes from the gas cell's own transfer law, so a shut crucible and an open one
  differ by physics and not by a rule: the shut one eats its oxygen and goes on to nitrogen, which `crucible_lab`
  already tests.
- (5) Stage 924's three rows go back live at their old limits.
- (6) The profile is evaluated only where a surface law runs, and pace is held.

## Order of work

1. This document, with the figures above. (Done first, as condition 3 asks.)
2. The citation: CAMEO added to `data/references.json`, the ignition figure to `data/sources.json` with a gate test at
   the source's own conditions, and a row in `docs/DATA_SOURCES.md`.
3. A failing test for the flare: a ribbon in air at 600 C flares and burns away; at 400 C it does not.
4. The profile in the kernel, then the invariant and its self-test.
5. 924's three rows live again; Chem asked before its `converge` tests gain their "the metal burned" rows.
6. Records, pace, the ask.

## What the approved mechanism predicts, worked out before it was built

Condition 3 asks for the figures A1 should predict, before anything runs. Working them out on paper, rather than
waiting for the model to say them, turned up something that changes the stage: **a surface temperature alone does not
reach the sourced figure, and cannot.** The arithmetic below is the game's own cited numbers and nothing else.

A1 makes the surface's temperature a balance: the heat its own reaction gives against what the surrounding gas carries
away. Generation, per square metre of ribbon, is the reaction's rate times its heat:

	gen(Ts) = A exp(-Ea/R Ts) (p_O2/P0) * dH,   A = 1.018e6 mol/m^2/s, Ea = 148 kJ/mol, dH = 602 kJ/mol
	        (data/reactions.json, magnesium_oxidation, calibrated to Wu et al. 2022's bulk magnesium)

Loss is the heat conduction the transport step already assumes -- Nusselt 2 on a body d across, the exact companion of
the Sherwood 2 the surface law's own transport uses, so it brings in no new assumption and no new number -- plus
radiation at an emittance of 0.3:

	loss(Ts) = (2 k_air / d)(Ts - Ta) + e sigma (Ts^4 - Ta^4),   k_air from data/walls.json's table

The surface settles at the first Ts above the air's Ta where loss catches gen. Where no such Ts exists, it runs away:
that is ignition, and it is emergent, exactly as A1 intends. Solving it over a ribbon's plausible thicknesses:

| ribbon | h at 800 K, W/m^2 K | flares at (air) |
| --- | --- | --- |
| 0.15 mm | 764 | 836 C |
| 0.30 mm | 382 | 789 C |
| **0.45 mm** (the game's own grains) | 255 | **765 C** |
| 1.00 mm | 115 | 725 C |
| 3.00 mm | 38 | 686 C |

**Every one of these is far outside the limit written above** (470 to 560 C), and above even the 650 C of a massive
piece. Thinner ribbon is worse, not better, because conduction away goes as 1/d faster than anything else.

(These are the corrected figures. The table first written here read 895, 844, 775 and 734 C, because I took the
reaction's heat as 602 kJ per mole of oxide while the law's extent is **per reaction**, which makes two of them: 1204
kJ. It is the same halving Chem had already caught in the rate, and I made it twice. Chem's independent sum gives 764 C
at 0.45 mm against my 765 -- the two agree to a degree once the heat is right.)

### Why, and why it is not a bug in the arithmetic

The measured rate itself forbids it. At 500 C Wu et al. found bulk magnesium gaining 5.49 mg/cm^2 of oxygen in 22
hours, a mean 4.3e-5 mol/m^2/s of metal; the game's law gives **4.28e-5** there, so the calibration is not merely sound,
it is exact. (I first wrote "2.1e-5, sound to a factor of two". Chem corrected it: 2.1e-5 is per reaction, and the
reaction takes 2 Mg. There is no factor of two.) 4.3e-5 mol/m^2/s of metal is **24 W/m^2** of heat (Chem gets 26). Against any plausible conduction that is a rise of a quarter of
a degree. A ribbon oxidising at the rate somebody measured cannot warm itself to ignition, and no rearrangement of the
heat balance will make it.

What is missing is not heat but **the state of the oxide**. MgO's Pilling-Bedworth ratio is 0.81: under one, so the
film it makes is in tension, porous and not protective, and the "rate constant" fitted to a 22-hour bulk sample is the
rate through a thick film of it, not the rate of bare metal. Wu's own law is `9.43e-3 t^2.06` mg/cm^2 -- faster than
linear, a surface getting worse with time, not a protective film thickening. A fresh ribbon and a 22-hour bulk coupon
are two different surfaces, and one Arrhenius constant is being asked to be both. Ignition is governed by the fresh
one; the game has only the aged one.

So the honest prediction, recorded before the model is built: **A1 as approved will flare between about 730 and 900 C,
not at 510 C, and Stage 924's three rows will still fail.** It is reported, not pulled to the limit, as condition 3
requires. What followed was a question to the inbox (1373), and the answer went one way and then back: the film was approved,
then put on hold the same hour, and it should have been. **The film was my mistake, and Wu's own exponent says so.**
A film that thickens and throttles the reaction gives *fast first, slower later*; Wu's gain goes as t^2.06, so the rate
goes as t^1.06 and *speeds up* -- by their fit a fresh surface is slower than the 22-hour mean, not faster. Chem, who
owns the entry, said it plainly and is right; I had quoted the same exponent in the question without following it
through. And a Pilling-Bedworth ratio under one argues that the oxide does **not** hold the gas back, which is an
argument against a throttling film, not for one.

So the surface temperature profile goes in, since it stands whichever mechanism lights the ribbon, and the mechanism
itself is being worked out with Chem from cited numbers before any of it is built. Chem's lead, which needs no fitted
constant: **magnesium's vapour burning beside the metal**. Magnesium boils at 1363 K, below MgO's melting point, so the
vapour-phase flame is the real thing rather than a refinement. Evaporation limited by diffusion, burned entirely,
against conduction at Nusselt 2, runs away near 600 C on Chem's rough sum -- and the thickness cancels there, because
the heat and the vapour cross the same layer. That is still some 90 C above CAMEO's figure and 40 C above the limit
written here; it is being checked on sourced numbers, and if it misses, it is reported and the limits stay.

## The mechanism, found with Chem: magnesium's vapour

The film was wrong (above). What replaces it came from Chem and was tested on sourced numbers before any of it was
built, as the inbox required: **magnesium's vapour burning beside the metal.** Magnesium boils at 1363 K, below MgO's
melting point, so a vapour-phase flame is what magnesium actually has, not a refinement of a surface one. Evaporation
limited by diffusion, the vapour burned as it goes, against conduction at Nusselt 2 -- and the body's thickness
*cancels*, because the heat and the vapour cross the same layer. No fitted constant anywhere in it.

### What it predicts, on sourced numbers

Chem's sum, method written down before the diffusivity was read, at the game's own 0.45 mm grains in air:
**586 to 624 C** over the emittance range. Mine agrees with theirs to a degree on the surface-only part (765 against
764 C) after I corrected my halved heat. Both are **outside the limits written at the top of this document** (470 to
560 C, fail above 600), and the limits stay as written. **Recorded as a miss**, not pulled.

The numbers it rests on, all measured rather than estimated, as the inbox asked before any record is made:

- **Diffusivity, measured**: Aref'ev et al. 1987, magnesium in argon, `P D = 15.7 +- 1.7 N/s` at 1030 K, going as
  `(T/1030)^1.73`, from about 920 to 1200 K (below that, extrapolated) -- 1.55 cm^2/s at 1 atm. For nitrogen, a
  stand-in factor of 7.8/6.8 from the same authors' cadmium pairs at 780 K. This replaces Svehla's Chapman-Enskog
  estimate, which was itself an estimate of an estimate.
- **Vapour pressure**: Alcock, Itkin and Horrigan 1984 over solid magnesium, about 5 per cent. **Not an input.** The
  game derives such pressures from thermochemistry -- `mercury_vaporization` is a metal doing exactly this, and
  `iodine_sublimation` the solid case -- so Mg(s) -> Mg(g) carries no number of its own and Alcock becomes a **gate
  test at the source's own conditions**. If the thermochemical table and Alcock disagree, that is a finding about the
  data, not a fit nobody can check.
- **Emittance of MgO**: 0.55 at 227 C falling to 0.20 at 826 C, linear between, from a maker's table -- **weak**, and
  said to be weak. `data/walls.json`'s `emittance` cites Lienhard and Lienhard's Table 10.1, which lists metals, but the
  book could not be downloaded. Radiation is about 13 per cent of the loss at 0.45 mm, some 20 K of the answer, so the
  weakness does not carry the result.

### Measured ignition, as predictions and never as inputs

From Han et al. 2020's review (J. Magnes. Alloys 8, 329), with the original method for the first found: Manakari et al.
2017 (PMC5615652), a 2x2x1 mm piece, TGA at 10 C/min in purified air at 50 mL/min, ignition taken at a sudden mass
gain, the mean of four runs: **590 C**. A 2x2x2 mm piece: **609 C**. Elsewhere 630 to 640 C. Chem's sum gives 589 to
658 C and 589 to 675 C for those two sizes. These are the figures a model can be held to, because they come with a
specimen, a size, a heating rate and an atmosphere -- which CAMEO's does not.

### What the pressure test does and does not show

Chem first offered Fassell et al. 1951 (ignition temperature *rising* with oxygen pressure, 0.166 to 10 atm) as a sign
test the surface law gets backwards and the vapour gets right, and I agreed it was the strongest evidence either of us
had. **Chem then withdrew it, and was right to.** Those figures were surface-alone against vapour-alone; with both
together, as the game will have them, a 2 mm piece in pure oxygen gives 528, 569 and 496 C at 0.166, 1 and 10 atm --
the right direction to 1 atm and the **wrong** direction at 10, because the surface law is first order in oxygen and
that order is "design, none read" in the reaction's own entry.

So the Fassell test was to go in **expected to fail at 10 atm**, with all three pressures, the 10 atm point not dropped,
and `driver_order` untouched.

### Why it is not in this stage after all (written last, and it is a correction of the above)

**It cannot be.** Everything above was agreed while this stage was still expected to say when magnesium lights. It no
longer does: every ignition figure in it was withdrawn (§"Everything withdrawn"), and the vapour mechanism that would
set one is held until the oxide's resistance to magnesium vapour has a measured source. Fassell's measurement is of an
**ignition temperature** against oxygen pressure, so a test of it must read an ignition temperature out of the model --
and this stage deliberately produces none.

What this stage *could* assert instead is the temperature at which the balance folds, since the fold is the model's own
ignition. I have not written that either, and the reason is worth stating plainly rather than leaving as an omission:
**with the surface law alone the fold moves the wrong way at every pressure, not only at 10 atm.** The law is first
order in oxygen, so more oxygen makes more heat and folds the surface sooner, where Fassell measured ignition getting
*harder* as the pressure rose. A gate test written to fail is worth more than one written around the failure -- but a
gate test written against a figure this stage has withdrawn is worth less than neither, because it would read as
evidence about ignition from a stage that says nothing about ignition.

**So the Fassell test belongs to the ignition stage**, beside the vapour, where there is an ignition temperature to hold
it to and both mechanisms to hold it with. It is written down here so that the stage which lands the vapour inherits it
as a condition and not as a good idea somebody had: *all three pressures, the 10 atm point not dropped, driver_order not
touched, and expected to fail until a measured oxygen order exists.*

## The limit the user set, and what CAMEO's miss now means

The limits at the top of this document were missed, were reported as missed, and were **not** moved by me or by Chem:
replacing a limit after seeing a result is the one thing "limits are set before numbers" forbids, so neither of us
could do it. It went to the user as what it was -- that I had chosen a weak source and the model misses it -- and the
user's own word, through the inbox on 2026-12-25 at 11:25, was **"Switch, recommendation approved"**.

So the gate is now held to a measured specimen at its own conditions, in the project's usual shape:

**Manakari, Gupta and co-workers 2017** (PMC5615652; through Han et al. 2020's review, J. Magnes. Alloys 8, 329):
a **2 x 2 x 1 mm** piece of pure magnesium in a thermogravimetric analyser, **10 C/min**, **purified air at 50
mL/min**, ignition taken at the sudden mass gain, **590 C** as the **mean of four runs**. A 2 x 2 x 2 mm piece gives
**609 C**.

**The tolerance, written before the built model is run** (the user's condition 1). The paper gives one. Table 1, pure
magnesium, **590 +- 1.2 C**, four replicates, the specimen 99.9 per cent turnings melted, cast and extruded, 2.1 per
cent porous; the paper does not say whether the +- is a standard deviation, an error or a range, so it is quoted as
printed and read as none of the three. Condition 1 says the tolerance comes from the source's own spread, so the limit
is **590 +- 1.2 C**, and if the model misses it the row is held known-wrong with its figure printed.

I first wrote "590 C within 25 K" here, reasoning from the 19 K between the review's two specimens. **That was me
widening a limit on my own authority, which is the one thing this document exists to prevent**, and Chem caught it
within the hour. 1.2 C is what the source says; a wider figure would be a new decision, and a new decision belongs to
the inbox and the user, asked **before** the run and never after a miss. It has been asked (q1377), with the reason
that argues for it: 1.2 C is how well one instrument repeats itself, not how well a model can know the quantity --
Chem's diffusivity alone carries 11 per cent, worth some 5 C, the constant heat capacity about 5 C more, and the oxide
skin is left out entirely -- while different laboratories' pure magnesium spreads from 590 to about 640 C in Han's own
review. Until that is answered the limit stands at the source's 1.2 C.

For the 609 C specimen (2 x 2 x 2 mm) Han's review gives the number alone and no spread, so none is claimed.

**The figure the model is expected to give is not written here yet, and deliberately so.** The sheet's heat split
between metal and gas is derived from the two conduction paths (below); that derivation goes in this document *before*
it is evaluated, so that knowing 590 cannot steer it. For scale only, and not as a prediction: Chem's sum with the
measured diffusivity and the emittance table, at 1 mm, gives 589 C if all the flame's heat returns to the metal and
618 to 623 C if half does. Where the derived split lands inside or outside that range is the stage's own result.

**Two conditions of the measurement the sum does not reproduce**, to be said plainly beside whatever the model gives:
the air **flows** at 50 mL/min and the piece sits in a pan, so Nusselt 2 for a body in still gas is an approximation
there; and the instrument reads the temperature **beside the pan**, so the figure compared is the **gas's**, never the
metal's.

**CAMEO's 510 C is not deleted** (condition 3). It stays in `docs/DATA_SOURCES.md` and at the top of this document, as
a known miss with the model's own figure beside it. What changed is its standing, and the honest statement of why: a
safety datasheet that gives no method, no specimen, no heating rate and no atmosphere, whose sentence is "can be
ignited at" -- which may mean an igniter was applied -- is not a figure a model can be held to, and I should not have
chosen it as the limit in the first place. Manakari's is. The difference between them, 80 K, is itself worth recording:
it is what "the same quantity" means across two sources, one of which states its conditions.

Fassell's pressure test stays as agreed, held known-wrong until a measured oxygen order exists (condition 5), and
Manakari 2017 and Han 2020 go in the registry (condition 4).

## The sheet's heat split, derived before it is evaluated

Chem's point, which settles the design: a gas-cell reaction cannot light anything. If the vapour leaves into the cell
and burns there, the heat warms the room's air, and evaporation on its own *takes* 147 kJ/mol from the metal -- so that
path makes a ribbon **colder**, not hotter. The flame has to sit in the metal's own boundary layer: oxygen in, vapour
out, meeting at a sheet, and the sheet's heat dividing between the metal and the gas by the two conduction paths. The
share is **derived here, before it is put to any number**, so that knowing the 590 C the model is to be held to cannot
steer it. This is the classical flame-sheet account of a burning droplet (Godsave and Spalding), applied to a grain the
kernel already treats as a sphere of diameter d = 2a.

**Where the sheet stands.** The vapour leaving the surface and the oxygen arriving from the gas meet where their fluxes
are in the reaction's own proportion. Through a spherical shell from a to r, diffusion carries

	n_Mg  = 4 pi D_Mg C_sat (a r_f) / (r_f - a)      outward, from the surface to the sheet
	n_O2  = 4 pi D_O2 C_O2 r_f                        inward, from the far gas to the sheet

and the reaction takes two of magnesium for each of oxygen, `n_Mg = 2 n_O2`, which fixes `r_f / a`. Nothing here is
chosen: `C_sat` is the vapour pressure the thermochemistry gives at the surface's own temperature, `C_O2` is the gas
cell's own oxygen, and both diffusivities are the measured ones.

**How its heat divides.** The sheet is a source between two sinks -- the surface at its temperature and the far gas at
its own -- so its heat goes each way in inverse proportion to the conduction resistance of that way. For spherical
shells of the same gas,

	R_in  = (1 / 4 pi k) (1/a - 1/r_f) = (1 / 4 pi k) (r_f - a) / (a r_f)
	R_out = (1 / 4 pi k) (1 / r_f)

and the share returning to the metal is `(1/R_in) / (1/R_in + 1/R_out)`, which reduces to

	**share back to the metal = a / r_f**

That is the whole split: the grain's radius over the sheet's. It carries no constant to fit and no number to source,
and it has the right behaviour at both ends without being told to. Plenty of oxygen and little vapour puts the sheet
close in, `r_f -> a`, and nearly all the heat returns to the metal. A hot metal pouring out vapour pushes the sheet
out, `r_f / a` grows, and less of the flame's heat comes back -- so the flame limits its own feedback. Neither of
Chem's bracketing assumptions (all the heat back, or half) is taken; both are special cases of `a / r_f`, which is why
the stage's answer may fall outside the 589 to 623 C their sum brackets.

**What the oxygen limit becomes.** No more vapour burns than oxygen reaches the sheet, and `n_Mg = 2 n_O2` is exactly
that statement, so the limit is in the geometry rather than bolted on beside it. A shut crucible, whose gas cell runs
out of oxygen, has `C_O2` fall, the sheet move inward and the flame die -- by the same equation, with no rule for
"shut" anywhere. That is condition 2 of q1369 met in the shape the design asked for.

**What the model is expected to give is still not written here**, and will not be until this is in the kernel and run.
That is the point of writing the derivation first.

## Two things the derivation settles, which were not meant to be its doing

**The gas's conductivity need not be fetched at all.** The split `a / r_f` has `k` in both resistances, so it cancels;
`k` survives only in the heat the surface loses, and there it can be had from what the kernel already carries. For a
gas the thermal and the mass diffusivity are nearly the same number -- the Lewis number is near one, which is the
footing of the classical flame-sheet account this derivation comes from -- and that is checkable here rather than
assumed. At 800 K and one atmosphere, from the game's **own** sourced rows: `data/walls.json`'s air table gives
k = 0.0573 W/m K and c_p = 1099 J/kg K, which with the ideal density 0.4412 kg/m^3 is a thermal diffusivity of
**1.182e-4 m^2/s**; Chem's measured row for magnesium vapour in air, 0.208 cm^2/s at 298 K going as T^1.73, gives
**1.147e-4 m^2/s** at the same temperature. **Le = 1.03.** So the heat path can be written with the diffusivity the
species table already holds, to three per cent, with no gas conductivity added to `data/` and no per-cell field for the
lab to fill each step -- which, after what the vent cost in Stage 1280, is a cost I would rather not invite twice.

**The vapour must leave only through the sheet**, which Chem reached from the other end: with a free evaporation
running in the cell as well, the solid keeps no clean surface to hang the sheet on, and their first run of the vapour
rows shows it -- Wu's 22-hour coupon gains 43.3 mg/cm^2 of oxygen against the measured 5.49, where free evaporation
from that lump alone would give about 2.5. Two paths to the same vapour are being counted at once.

The derivation says the same thing and says what to do about it. The sheet is **not a second reaction**: it is the
sublimation's own **transport step**, with the sheet's geometry in place of the far gas's. Iodine's sublimation already
carries vapour away as `2 D / d` times its gap (`rate_surface.cpp:216`); the sheet replaces that gap's far end, because
at `r_f` the vapour's concentration is nothing -- it burns there -- so the shell factor becomes `(a r_f)/(r_f - a)`
instead of `a`. One reaction, one flux, no double count.

And it degenerates correctly, which is the test of whether a mechanism is general or a special case dressed up. As the
gas's oxygen falls, `r_f` runs out to infinity, the shell factor returns to `a`, the share coming back to the metal
`a / r_f` goes to nothing, and what is left is free sublimation into an inert gas at exactly the rate iodine's law
would give. **Sublimation in nitrogen and a flame in air are the same equation at two ends of its range**, with no rule
anywhere that asks which case it is in.

## Withdrawn: every ignition figure above, and why the derivation is not enough

**Nothing in this document's figures for where magnesium lights now stands.** Chem took the derivation to its
conclusion and it fails, and their own estimate falls with it. Both are withdrawn here rather than quietly dropped.

**The derivation's algebra is right and its consequence is absurd.** `n_Mg = 2 n_O2` and `share = a / r_f` both hold,
and the sheet's position has a closed form, `r_f / a = 1 + D_Mg C_sat / (2 D_O2 C_O2)`. Put that back into the heat
returned to the metal and it comes to `dH * 4 pi a * 2 D_O2 C_O2`: **`C_sat` cancels**. The heat the flame sends back
does not depend on the metal's temperature at all, only on the oxygen reaching it. So at 300 K in air a 1 mm piece
already has `r_f / a = 1.000000` -- the sheet lying on the surface, an endlessly steep gradient drawing all the vapour
it asks for -- and some 4e5 W/m^2 coming back. **It lights magnesium at room temperature**, and Chem's search for a
lighting temperature hit the bottom of its range at 17 C.

Chem also corrected the degeneracy I claimed: in a shut crucible `C_O2` falls and the sheet moves **out**, not in
(`r_f / a` grows). The flame still dies, but because the heat coming back falls with the oxygen, not because the sheet
retreats to the surface. The equation is still one equation at two ends of its range; I had the end backwards.

**Withdrawn, with what they were:**

- My 836 / 789 / 765 / 725 / 686 C for the surface law alone over 0.15 to 3 mm. Not wrong arithmetic -- that sum is
  still what a bare surface law gives -- but it describes a mechanism now known to be incomplete, so it predicts
  nothing about where magnesium lights.
- Chem's 586 to 624 C, and the 589 to 658 C at Manakari's own specimen that sat so near the measured 590. **Wrong in
  kind**, in Chem's words: the sum let the vapour thin out over the whole gas layer and yet burned all of it beside the
  metal, and those two cannot both hold, since burning close by is what steepens the gradient. Its nearness to 590 C
  was luck and supports nothing.
- The pressure figures 528, 569 and 496 C at 0.166, 1 and 10 atm fall with it. The **sign** test behind Fassell stands
  as a question worth asking of whatever replaces this; the numbers do not.

**What is actually missing is a limit on how fast the metal can give up vapour**, and we both left it out. With bare
metal evaporating at Hertz-Knudsen's rate and nothing sticking in the way, the model lights at 370 C (0.45 mm) and
352 C (1 mm) -- far too low, and from the other side Wu's measured 4.3e-5 mol/m^2/s at 500 C is some **7,000 times**
less than bare metal could give. Something holds the vapour back by a large factor, and the oxide skin is the obvious
candidate.

**It will not be fitted.** A sticking coefficient near 1e-3 would land the model on 590 C, and that is precisely the
constant nobody here may choose: it would be the written limit reached by picking a number, which is what this whole
document exists to prevent. The skin's resistance needs a measurement of its own -- magnesium evaporating through its
own oxide -- and until one is found the vapour is **held**. The surface temperature profile, which stands whatever
lights the metal, goes on; the flame does not.

**A note on the film, which may be coming back in the other direction.** Earlier in this stage I proposed an oxide film
that throttles the *oxidation*, and Chem refuted it with Wu's own exponent: the measured gain goes as t^2.06, speeding
up, so a throttling film cannot give it. That refutation holds. But the skin now wanted throttles the *evaporation*,
which is a different flux, and the two are not in conflict: a film under one in Pilling-Bedworth ratio is porous and
lets oxygen through, while a solid layer of oxide still stands physically in the way of metal atoms leaving. Porous to
the gas coming in and resistant to the metal going out is a coherent picture, not the one Wu refuted. It still needs
its own measurement, and it gets one or it does not go in.

## What radiates, and whose finding it was

Radiation is in this stage, and it is in it because **Chem showed it had to be**, not because I put it there. I had
written the balance with conduction alone: a surface makes heat and the gas around it carries that heat away at Nusselt
2 on the grain. That is the whole of it for a powder, where the grains are tens of microns and conduction is fierce.

Chem took the same balance to Wu's specimen -- a single lump 17.5 mm across, which is the shape their Stage 111 test
holds the law to -- and found what a lump does to it. Conduction falls as one over the diameter, so a lump four hundred
times a grain's width carries away four hundred times less per unit area, and the surface runs away with the heat. The
figure was **+14.7 per cent on the rate, against a limit of 3 per cent**: the stage would have broken their test, and
broken it in the direction of making the game's magnesium burn faster than Wu's.

The answer is not a wider limit and not a smaller rise. It is that a surface at 500 C in air loses most of its heat by
**radiating**, and the balance had only one of its two terms. With radiation in, the same lump comes out about **1.7 per
cent fast** by Chem's sum, inside its limit, with the rest of the gap being real physics still left out (below).

So the balance is now

    heat made = h (Ts - T) + e sigma (Ts^4 - T^4),     h = 2 k / d

with `k` the gas's conductivity, `d` the grain or lump's diameter, `e` the solid's emittance, and the derivative of both
losses in Newton's step. Over a 45 micron grain the radiation term is a few per cent of the conduction; over Wu's lump it
is some three quarters of the total. One law, and the shape of the thing decides which term rules it -- which is the
reason not to have written two.

### The emittance, and how weak it is

The rows are magnesium oxide's, from **Transmetra's emittance table** (0.55 at 227 C falling to 0.20 at 826 C, read
linearly between). Chem found it, wrote the rows and wrote its source entry. It is **weak data and marked so**: the table
names three sources for all of itself (the CRC Handbook, Battelle DMIC 177, and a Honeywell survey) and does not say
which of them gave this row, so no measurement can be traced behind the number.

Two further choices, both Chem's and both declared:

- **A burning ribbon carries its OXIDE's emittance, not the metal's.** Hot in air, magnesium wears a white skin, and it
  is that skin which radiates. So both `magnesium` and `magnesium_oxide` hold the same rows.
- **No figure for bare magnesium was found.** A clean metal's emittance would be *lower* than its oxide's, so a fresh
  surface really stands hotter than this model has it. That error is in the direction of the game being cooler and
  slower than life, and it is written here rather than guessed at.

And one number that was deliberately **not** used, since it was sitting ready to hand: `data/optics/media.json` holds a
long-wave emissivity of 0.9 for magnesium oxide, for the infrared camera. It is a band value at ten microns, marked
"none read" in its own source entry, and magnesium oxide is a poor emitter at the short wavelengths where a hot surface
sends out most of its heat. Using the camera's number would have radiated two to four times too much heat away.

### What is still left out

- **Natural convection.** A lump at 500 C in still air sets up a plume of its own, which carries heat away beside the
  conduction. Leaving it out leaves every surface hotter than it should be, lumps most of all, and is part of what
  remains of Wu's 1.7 per cent.
- **The cooling of an endothermic surface** (`data/simplifications.json`, `surface_warms_but_does_not_cool`), which
  **Stage 1366** closes.

## What it comes to, in numbers

The check passed every shard on the runners (32 runner-minutes, run 51772817484), so the tests' own figures are not in
any log: doctest prints a `MESSAGE` only when a case fails. A local run to read them back was refused by the machine's
own rule -- `chem_tests` would have taken 5.0 minutes against a 300 s limit -- so the figures below are **computed
again, outside the kernel**, from `data/species.json`'s and `data/reactions.json`'s own rows with the same balance:
oxygen's diffusion in NIST's form, air's molar heat capacity at 29 J/mol K, the oxide's emittance read between its two
rows, and the fold found by walking up from the gas's temperature.

They agree with Chem's independent sum to a few thousandths of a per cent, which is the point of writing them twice.

**In air at 500 C** (the conditions of Wu's measurement, 21 % oxygen, 1 atm; k_gas 0.05335 W/m K, emittance 0.3905):

| the piece | its width | the surface stands over its gas | its rate |
| --- | --- | --- | --- |
| a grain of the game's own powder | 0.045 mm | 0.011 K | +0.03 % |
| Chem's Stage 111 grain | 1.64 mm | 0.248 K | +0.74 % |
| Wu's specimen | 17.5 mm | 0.565 K | +1.69 % |

Wu's lump is the one that matters, because Stage 111 holds the law to that measurement within 3 %: **+1.69 % is inside
it**, where **without radiation it was +14.7 % and outside it**. Chem forecast 1.7 % and said to trust the run rather
than the forecast; the run and the forecast agree.

**And the fold** -- the gas temperature above which no steady surface stands, which is this model's own ignition -- for
a 45 micron grain in air:

| the gas | the surface stands over it | its rate |
| --- | --- | --- |
| 400 C | 0.0004 K | +0.002 % |
| 600 C | 0.14 K | +0.32 % |
| 700 C | 1.04 K | +1.97 % |
| 800 C | 5.66 K | +9.09 % |
| 900 C | 28.3 K | +43.0 % |
| 1000 C | *no steady surface* | the oxygen's arrival alone |

**This is the gap, and it is why no ignition figure is claimed.** The fold sits between 900 and 1000 C for a grain in
air, where a magnesium ribbon really goes at **about 510 C** (CAMEO's figure, §"When a magnesium ribbon flares"). The
surface law alone lights magnesium some four hundred degrees too late, and radiation -- rightly added -- pushes the
fold *further up*, not down. No tuning of this stage closes that: the heat that lights a ribbon does not come from the
surface reaction, which is what the withdrawn vapour mechanism was trying to say and what the stage after this one has
to establish with a measured source.

What this stage does claim is narrower and holds: that a reacting surface is hotter than its gas, by a balance that is
solved rather than stored, by an amount that rises with the piece and with the temperature, and that at 500 C over a
17.5 mm lump that amount is 0.565 K and worth 1.69 % of the rate.

## What moved in the one experiment it touches

`make records` passed (exit 0) and moved exactly one golden record of the 103: `records_fan: 1/1 magnesium_oxide`, the
one experiment whose rate this surface touches. `shares pending: no golden record moved past its shares`.

348 readings moved, and they are two findings, not 348:

| what | recorded | now | resolutions |
| --- | --- | --- | --- |
| the crucible's temperature, steps 10 and 11 | 1200.203 C | **1370.481 C** | 1703 |
| the four warnings' first second, steps 17 to 20 | 1047.345 s | 1015.037 s | 32.31 |
| the four warnings' second second, steps 17 to 20 | 1052.756 s | 1020.511 s | 32.25 |

**The crucible is 170 K hotter, and that is the stage.** The fold -- the gas temperature above which no steady surface
stands -- sits between 900 and 1000 C for a grain in air (the table above). This experiment takes its crucible to 1200
C, which is *past the fold*: there the surface has no steady temperature to sit at, the rate goes to what the oxygen's
arrival alone allows, and the heat that releases carries the crucible with it. 1200 C becomes 1370 C.

That is the flare this stage is named for, showing up unbidden in an experiment written long before it. A burning
magnesium ribbon really reaches some 2200 C, so 1370 is still well short of life -- but it moves the right way, for the
right reason, and by an amount the balance predicts rather than one I chose.

The warnings arriving 32 s earlier follow from the same thing: a hotter crucible dries and reaches its marks sooner.

**These are beyond their resolution, so they are listed for the user and not quietly recorded** (`make approvals`; the
tool said "listed for the user: the stage goes on"). Per the standing rule the stage lands first and the approval
follows. A reading that moved by 1703 times its resolution is exactly the kind the user should see, and I would rather
it were seen than averaged into a sentence about the rate being "a little faster".

## The balance case was wrong, and the kernel was right (2026-12-25)

`test_surface_heat.cpp`'s invariant — that the surface's heat is a balance and not a store, so the
heat it makes equals what it conducts away plus what it radiates — **reported a 64.7 % residual at
661.85 C against its own 5 % limit**. The limit was set before any of these numbers were seen and has
not been touched; what was wrong was the case.

Two faults, both the test's, found by printing the three terms at every temperature instead of
reasoning about them:

- **The emittance was pinned at the first row.** Magnesium's falls with heat (0.55 at 500.15 K to
  0.20 at 1099.15 K, `data/species.json`), and the kernel reads the rows straight, held flat past
  their ends (`emittance_at`, `rate_surface.cpp:108-131`). At 935 K the kernel reads 0.296 where the
  case used 0.55, so the case radiated nearly twice over. The arithmetic checks out exactly: the
  emissivity needed to balance is 0.537 of the first row's and the interpolated one is 0.538, the same
  to three digits.
- **The gas's heat capacity was air's flat 29 J/mol K**, where the kernel takes the cell's own gases
  (`cp_gas / gas_mol`, `rate_surface.cpp:234-251`).

Mended, the residual falls 64.72 % -> 5.60 % -> 5.45 % -> **0.27 %**, and all seven of the stage's
cases pass, 493 assertions. **The kernel's solve closes**; it was the case's independent arithmetic
that did not.

This branch had never been gated — no CI run exists for it at all — which is how an invariant case
failed on it unnoticed. I had it recorded as "check and records both passed, ready to gate"; that was
wrong, and the only reason I looked is that `-tc="*Stage 1356*"` matched **0 cases** against
`lab_tests` (they live in `chem_tests`), and a filter that matches nothing reports a pass.

It is not main's doing: the residual is **64.71841864262619 %, identical to sixteen digits** before
and after main was merged (491 commits, cleanly). I had assumed the merge until I measured it.

### What the emittance is read at

The kernel reads the emittance at the CELL's temperature (`rate_surface.cpp:256` passes
`temperature`), while its own comment beside it says "its emittance is the solid's own, by its
temperature". The surface stands up to 38 K hotter than its gas here, and magnesium's emittance falls
with heat, so `e(gas) > e(surface)`: **the solve lets a little more heat go than a surface at its own
temperature would, and the surface therefore stands slightly cooler than the physics asks.** At the
top of the range that is about 8 % of the radiated term.

Left as it stands, deliberately, and said here rather than mended quietly: `emit` is computed once
before a fixed four-step Newton (`R-CORE-3` wants every machine to walk it the same way), so moving it
inside the loop changes both the iteration and the run-away fold, and would move `magnesium_oxide`'s
records. That is the stage's call to put to the user with its records, not a thing for a test to force.

## The step count still owed, and how it gets measured rather than argued (2026-12-26)

The gate of 9138ddc2d failed on `verify_golden.magnesium_oxide` and on pace, and the pace part is still open. Step 10
took **1083 steps against the record's 555**, and the whole run 7256 against 6336, work 1.27x with a worst sample of
2.07. My reading is that those extra steps are the restored flare's own price -- fast chemistry costs substeps -- which
would make the pace figure owed **dearer, not cheaper**. That is the opposite of convenient and it is **unmeasured**.

**What is now ruled out, by Critic, on two readings.** Stage 1456 changes `surface_steps`' search for C_eq (a near/far
bracket around the Newton steps, 40 rounds where there were 8), and this stage changes the same function, so the first
question was whether the two are entangled. They are not, on main's side of it:

- *Measured.* 1456's records check on the runners (run 51861619878, every record, on its merge with main) moved four
  digests -- ammine, buffer, sulfate, capillary -- and `magnesium_oxide`'s **stood to the bit**. So its trajectory and
  its step count are main's, not 1456's.
- *By the code.* `magnesium_oxidation`'s carried species is its driver, O2(g). The search is Newton in ln n of the
  carried species, and for a gas the affinity is of the first degree in ln n (RT per e-fold), so the first step lands
  on the root and the second round ends at once. Nothing is refused, and the 40 rounds are never reached: the loop
  bound is `halved ? 40 : 8`, and `halved` only becomes true after a refusal. A refusal needs a slope that TURNS -- a
  hydrate by its own composition, or an activity that bends. An igniting ribbon's oxygen has neither.

**What that does not settle, and what will.** This stage changes `surface_steps` and `carried_as` itself, so on this
branch the search may be fed something the argument above does not cover.

**The sentence that stood here was wrong, and finding out why removed the probe altogether.** It read: "The instrument
is already in the function: `halved`. One counter where it is set true, printed at the run's end, answers it with a 0
or a number and costs nothing." `halved` IS NOT IN THIS FUNCTION. It is not in `rate_surface.cpp` on this branch and it
is not on main: `grep -n halved native/core/src/rate_surface.cpp` finds nothing, the loop here is
`for (int step = 0; step < 4; ++step)` -- four rounds, not eight and not forty -- and the `halved ? 40 : 8` bound I
quoted is Critic's own, inside Stage 1456, which has landed nowhere yet. I had taken a peer's description of THEIR
code and written it down as a fact about MINE.

Correcting it showed that two different questions had been folded into one:

1. *Does 1456's C_eq bracket entangle with this stage?* That is what `halved` would answer, and it is Critic's
   instrument in Critic's function. It is already settled twice over, above, and nothing here can add to it.
2. *Does this stage take more SUBSTEPS, and are they the flare's own price?* That is the open question, and it is
   about the adaptive stepper, not the C_eq search at all. 1083 against 555 is a count of simulation substeps.

**And the instrument for question 2 is already in the tool**, with nothing to add and nothing to revert:
`native/hosts/headless/pace.cpp:444` keeps `most_steps = std::max(most_steps, s.steps)` -- the pace run counts the
steps of every experiment step and reports the worst. So `make pace-hold ONLY='magnesium_oxide'` answers it directly,
against the record, without a line of probe code entering the tree.

The safest probe is the one you find you do not need. The paragraph below was written to keep a probe from costing what
one cost Stage 1280 tonight; it is kept because its rule still holds for the next probe, but this stage no longer has
one to govern.

**And it is a probe, so it goes nowhere near a commit of this stage.** Tonight a four-line probe of mine -- an edge set
to 0.0 -- was swept into a merge by `git commit -a`, sat in the build for four hours, and cost Stage 1280 its records:
every session record made in that window was of a bench that does not exist, and the gate found it at command 0. The
counter is to be added, run, read, and reverted before anything is committed, with `git diff` read before every commit
while it is in the tree. The lesson of 1280 is not "probes are bad"; it is that a probe which changes no number can
still change a record, so it must never be in the tree when a record is made.

## What the trace must show, written down before the trace is run (2026-12-26)

Chem's objection to the measurement above is the right one and it is not answered by any number already in it:
**"charged to step 10" says where the cost is, not why.** A real flare is short and dear; a stepper hunting between two
states is long and dear; in a total of 1083 substeps over 60 s -- 0.055 s a step on average -- the two look alike. One
is this stage's physics being right. The other is a bug of mine, and it would be a bug I asked the user to accept as
a cost.

So the trace is one line per substep of step 10: time, dt, which guide set dt, the surface's temperature, the metal
left, and the rate. **The verdict rule is set here, before the trace exists**, because a rule written afterwards is
only a description of what was found:

- **The flare's own price** -- small steps ONLY while the metal burns, dt wide again once it is gone, and the surface
  temperature rising and falling ONCE. Then the cost is the chemistry's and the figure goes to the Inbox.
- **Hunting** -- small steps continuing after the metal is gone, or dt, the surface temperature or the rate going up
  and down step by step rather than once. Then it is mine to mend inside 1356, and the figure is counted again after.

**"After the burn" is defined now, not later: the metal under 1 % of what it started with, or its rate under 1 % of its
peak** (Chem's own suggestion, taken as written so the threshold is not mine to tune once I have seen the numbers).

The trace is a print to stderr. It does not enter a commit, by the rule this document already carries.

### And the baseline was not what I first reported

I compared against the row's recorded figures and said 1.28x and 2.17x. The row also carries an **`owed`** block --
`work_all` 16.54 G, `work_most` 1.22 G, x100 8.69 G and 1.14 G, "since Stage 591; Wall owes the fix" -- an allowance
already accepted above the record, for a cost that is Wall's to mend and not this stage's. Chem named it; I had looked
only at `work_why` and missed a field beside it. Both comparisons belong in the ask, because only one of them is this
stage's own doing:

| work_most | against the record (0.945 G) | against what is already owed (1.22 G) |
|---|---|---|
| now 2.05 G | 2.17x | **1.68x** |
| at 100x's cap, now 1.99 G | 2.25x | **1.75x** |

The whole run: 17.98 G against the record's 14.10 G is 1.28x, and against the owed 16.54 G it is **1.087x**. The figure
this stage is answerable for is the right-hand column; the left-hand one includes a debt someone else owes.

## The trace, read against the rule set before it (2026-12-26)

**And it needed no probe either, which is twice I have been wrong about that in one night.** The instrument is in the
tool: `CHEM_PACE_SERIES=<reading> CHEM_PACE_SERIES_ITEM=<item> chem_tool pace magnesium_oxide --converge 1 --to 11`
prints a line per substep carrying the step's name, the time, **dt**, a reading, the item's celsius, and
`guide_reason()` -- which is the "which guide set dt" column I had just told Chem was not recorded anywhere. It is
`pace.cpp:320`, behind an env var, and it lives in the `--converge` path only, which is why two runs printed nothing
before I read the enclosing loop. 50,358 lines, 3,624 of them step 10's.

| what the rule asked | what the trace says | |
|---|---|---|
| small steps ONLY while the metal burns | dt about 0.008 s for all 3,623 burning substeps, **0.352 s** at the one after | met |
| the temperature rising and falling ONCE | 600.0 -> 630.5 C, **4 direction changes in 3,622** (0.11 %) | rises once; the fall is outside the window |
| dt, temperature or rate up and down step by step | dt turns in 0.2 % of substeps, temperature in 0.11 % | **no hunting** |
| small steps AFTER the metal is gone | the oxygen is still falling when the window ends | not reached |

The step lengths: **66.2 % at the 0.004 s floor, 33.1 % between 0.005 and 0.01, and 0.6 % over 0.25 s** -- a long
stretch of tiny steps and then a release, not a sawtooth. The guide's reason is `crucible T` in **3,390 of 3,624**
substeps, with `crucible magnesium_oxide` 114, `crucible magnesium_nitride` 105 and `crucible oxygen` 15. So the
binding limit is the crucible's TEMPERATURE, which is what an exothermic burn climbing 30 K in ten seconds should
bind, and the moment the oxygen's fall slows the step opens out about 44-fold.

**What this does NOT show, said plainly.** The sample is ten seconds beginning at +60 s of step 10, and the burn
outlasts it: the oxygen falls 1.7 % across the window and is still falling at its end. So I have not watched the metal
run out and the steps stay small afterwards, which is the sharpest form of Chem's hunting test. What I have is the
negative -- nothing oscillates, at either column, anywhere in 3,624 substeps -- and a single release at the end where
the chemistry slows. A stepper hunting between two states cannot produce 0.11 % direction changes in a monotone
climb; that is the strongest statement this window supports, and it is short of "the fall observed".

Also worth keeping: the first trace was read with the wrong reading. `ribbon magnesium s g` is 0.000000 and
`ribbon celsius` a flat 20.0 through all of step 10, because by then the magnesium is burning in the CRUCIBLE and the
ribbon is an empty vessel at room temperature. Taken at face value -- metal gone, steps tiny -- that reading says
HUNTING, by Chem's own rule, and it would have been a false verdict against my own stage. The guide's reasons named
`crucible` in every one of its 3,624 substeps, which is what said the reading was pointed at the wrong vessel.

## The trace read properly, which reverses the section above (2026-12-26)

**Everything in the section above was measured on the wrong rows, and Chem caught it.** `--converge` plays the same ten
seconds three times -- the guide's limits at a tenth, at a twentieth, and then at the scale asked for -- and
CHEM_PACE_SERIES prints all three. Of step 10's 3,624 rows only **24** were my scale; the other 3,600 were reference
plays whose steps are tiny ON PURPOSE. So "66.2 % at the floor, nothing oscillates, `crucible T` binds 3,390" was a
description of the reference plays. `crucible T` binds NONE of the real play at that point.

**A second fault of my own, found by counting.** 50,358 series lines were printed and my parser read 44,983 of them.
The 5,375 it dropped were every row of the `+60 s` points, because the step's name there carries spaces (`step 10 (The
flare) +60 s`) and my pattern took `+60` for the scale and then failed. **Those were the expensive rows** -- the 1083
steps the pace failure names. A parser that silently drops the only rows that matter reports a clean result, which is
the same shape of error as a zero-case run passing.

### What the 1083-step play actually shows

1,083 substeps over ten seconds at the real limits, time rising throughout:

| | |
|---|---|
| step lengths | **62.0 % at the 0.004 s floor**, 23.6 % to 0.01, mean 0.0091 s, max 0.175 s |
| the crucible | **1441.58 -> 851.61 C**: this window is the flare COOLING, its peak 1442.66 at t = 0.04 s |
| oxygen | 7.6e-05 -> 0.002058 g, air flooding back after the burn |
| the guide's reasons | `crucible magnesium_nitride` **855**, `crucible magnesium` 127, `crucible T` 88, `crucible oxygen` 13 |
| direction changes | dt **16.2 %**, temperature **30.2 %** (against 0.2 % and 0.11 % in the reference plays) |

And the reversals are not numerical dust: **409 steps RISE, totalling +174.0 K, against 673 falling by 763.9 K -- the
rises are 22.8 % of the falls**, with single rises up to 3.8 K.

Chem's third figure settles what the guide is answering to. Where `crucible T` binds (88 steps) the temperature moves a
mean of **4.77 K**, above its own limit (GUIDE_KELVIN 0.5 K, scaled by the cell's temperature over GUIDE_KELVIN_AT
373.15 K: about 2.3 K at 1714 K). Where anything else binds (994 steps) it moves **0.52 K**, far under. So four steps
in five are being cut short by a SIDE SPECIES while the heat is nearly still -- Chem's "the guide reacts to a rate that
something else cancels within the step", not the burn's price.

### So this does not go to the user as the flare's own price

By the rule as it was written before the trace: the temperature does not rise and fall once, dt turns in a sixth of
substeps, and the dominant limit is magnesium nitride rather than heat. **Not asked.** What is still open, and needs
main's own trace at the same point, is whether the oscillation is this stage's doing or older: the record says main
takes 555 steps here where this branch takes 1,083, so whatever it is, main does some of it already and this stage
doubles it.

## Main at the same point, and the share: all of it is this stage's (2026-12-26)

Run from `.claude/worktrees/stage-1532/native/build-core/chem_tool` (Chem's build: tonight's main plus two solver mends
of theirs), same command, same parser, printed and parsed counted both times -- 48,720 of 48,720 on main, 50,358 of
50,358 here, so neither reading rests on dropped rows. That tree was left clean; nothing was rebuilt in it.

| at `step 10 (The flare) +60 s`, scale 1 | main | this stage |
|---|---|---|
| substeps | **59** | **1,083** (18.4 times as many) |
| dt, mean | 0.169 s | 0.0091 s |
| at the 0.004 s floor | **0 %** | **62.0 %** |
| the crucible | 760.47 -> 824.62 C | **1441.58 -> 851.61 C** |
| its direction changes | **0.0 %** -- 58 rises, 0 falls | 30.2 % -- 409 rises (+174.0 K), 673 falls (-763.9 K) |
| `crucible T` steps | **none** | 88, moving 4.77 K where about 2.3 K is allowed |
| the guide's reason | `crucible magnesium_nitride` 59, all of them | nitride 855, magnesium 127, T 88, oxygen 13 |

**Main does not hunt.** The nitride binds every one of its 59 steps too, so the nitride is not by itself the fault --
it binds calmly there, with the temperature climbing monotonically and no step near the floor. So 1356 owes the whole
of this, not a half, and no stage of main's is wanted for it.

**And the two builds are not in the same state at the same point of the same script.** Main's crucible is at 760 C and
warming to 825. This branch's is at 1,442 C and cooling to 852 -- about 600 K hotter at its peak, from the same
gestures. The hunting is downstream of that: at 1,442 C the step is cut to its floor and the temperature oscillates,
while at 825 C it is not.

That is Chem's third lead showing itself as a number. If the rate is taken at the LAST step's surface rather than this
one's, the burn overshoots and comes back -- which is exactly a crucible that reaches 1,442 C where the same script
reaches 825, and exactly the 88 steps that move 4.77 K where the guide allowed about 2.3. **The next thing to read is
where this stage's surface temperature enters the rate, and whether the value used is the one solved inside the step
or the one left over from the step before.** Not yet read; this is a lead, not a finding.

No guide limit is to be loosened to buy the steps back, and main's 555 for the whole of step 10 is the figure to come
back near.

### Where that comparison does NOT reach, and what the aim actually is (Chem, 2026-12-26)

**Being 600 K hotter is not evidence of an overshoot: it is what this stage is FOR.** On main the metal never flares,
so main's 760-to-825 C is not a state to come back to, and the 600 K gap is the stage working rather than a fault. It
also means **"main does not hunt" is shown only for a crucible that never got hot** -- main at 1,442 C is untested and
this comparison cannot test it. I had read main's calm as a control; it is not one.

What stands without it is the hunting itself, on this branch's own numbers: **174 K of rises in a crucible that is
cooling**, and **88 steps that move about twice what the guide allows**. Neither needs main to mean anything.

**The aim, stated as a number.** Main's 555 is its worst point, at steps 6 to 8 -- and this branch takes 554 there, the
same. At step 10 +60 s main takes 59 and this branch 1,083. So the whole of `most_steps` 555 -> 1083 is this one point,
and the aim is a cooling with NO rises and a worst step back near 555, set by steps 6 to 8 and not by this one.

**The next block, in Chem's order:** first where the surface temperature enters the rate -- this step's value or the
one left from the step before -- then the nitride's extent by sign through the cooling.

### Read, not run: where the surface temperature enters the rate (2026-12-26)

Chem's first item of the next block, answered by reading `rate_surface.cpp` and main's copy of it beside it.

**`extent()` takes the flux at the step's START, and says so in its own comment:** "mol/m^2/s of the solid: at its
surface and by transport, in series (GAME_SPEC §7), **as they are at the step's start**", and the `surface_steps` call
under it is given the state as it stands when the step begins. The flux is then held across the whole of `seconds`.

**That is main's structure, not this stage's.** Main's line 548 carries the same comment and the same call, word for
word. So the answer to "this step's surface or the last one's" is: the step's own start, on both.

**What this stage adds is the sensitivity to it.** 1356 puts `surface_kelvin` into that call's result -- a surface
temperature solved from the heat the reaction makes against what the gas carries away, with the solid's own emittance
radiating. On main the surface is the cell's temperature, so a stale evaluation costs about what the cell's temperature
drifts in a step. Here the rate feeds the surface's heat and the surface's heat feeds the rate, so the same staleness
is evaluated at a point the step then leaves behind -- and a flux held flat across a step whose own heat has moved the
balance is exactly "the guide foresees one rate and the step applies another". The 88 steps that move 4.77 K where
about 2.3 K is allowed are that, measured.

So the lag is older and the stage owes it anyway: it is this stage's surface balance that makes a tolerable lag
intolerable, which is why no stage of main's is wanted for it. The mend is in the rate, not in the guide -- no limit of
the guide is loosened to buy steps back.

**Still to read (Chem's second item): the nitride's extent by sign through the cooling.** 174 K of rises in a cooling
crucible needs a heat source that comes and goes, and the nitride binds 855 of the 1,083 steps.

### Stage 1456 is on main, and it changes the function this fault lives in (2026-12-26)

Critic's Stage 1456 landed at main's 0fd3f2c78: the bracketed saturation search in `surface_steps`, `rate_surface.cpp`,
with the `halved` loop bound. Recorded now, worked next turn (we are over the usage budget until about 09:00 UTC).

**Why the order matters more than the news.** Every figure in this document -- the 1,083 substeps, the 62 % at the
floor, the 88 steps moving 4.77 K, main's calm 59 -- was measured against a `surface_steps` that main has since
changed. `surface_steps` is exactly where this stage's surface balance sits and exactly where the lag that makes it
hunt is evaluated. So:

**MERGE 1456 FROM MAIN BEFORE RE-MEASURING ANYTHING.** Measuring the hunt again on the old kernel would spend the
runner on a number that no longer describes either side, and worse, could credit the mend with a change that is
Critic's. Main's own 59 substeps will need taking again too, on the new main, before it can serve as the comparison.

**And a claim of mine to keep withdrawn.** Earlier I wrote that `halved ? 40 : 8` was "already in the function". It was
not: on this branch and on main at the time, the loop was `for (int step = 0; step < 4; ++step)`. I had written a
peer's account of their unlanded code down as a fact about mine. It is landed NOW, which makes the statement true
today and does not make it any less wrong when I made it -- the error was asserting a peer's code as my tree's without
opening the file, and that is the same error I made twice more tonight.

Critic also notes its ammine, sulfate and buffer records were made again on tonight's merge of main.
