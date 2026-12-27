# Stage 1551: the burn, and why gloves matter

GAME_SPEC §13.24 ("Safety"). The gloves that Stage 1550 landed inert now bite. Asked for by the user (2026-12-26,
through the Inbox) as the first of the safety stages, because puzzle 2a "Carry it safely" (Stage 1615) is the game's
first puzzle and its review found that **bare hands also solve it**: nothing on that bench could hurt anyone. This
stage makes the hot beaker hurt, so the gear is worth wearing.

## Two measured laws, and no third

A hot thing hurts a hand in two steps, and each is taken from a measurement rather than invented.

**Where the skin settles.** Two bodies brought together meet at a temperature between them, each weighted by its
thermal effusivity sqrt(k rho c) -- the square root of the *thermal inertia* that CENELEC Guide 29 §3.3 defines as
"the product of the density, thermal conductivity and specific thermal capacity of material". The guide's Annex C
gives those three numbers for skin and for the materials a bench is made of, so the weighting needs nothing of mine.

**What that does to the skin.** The Henriques-Moritz damage integral, the Arrhenius form
`omega = integral exp(ln_a - Ea/RT) dt`, with omega 1 complete necrosis at the basal epidermal layer and 0.53 the
reversible injury Henriques named. **The hands' bar is one less omega**: it empties exactly at necrosis, and passes
half near Henriques' own reversible-injury mark. No separate bar law, no curve of mine between the two.

The bar then falls and fills by the lungs' own rule from Stage 1220, `breath::lungs_rate`, with the burn as its harm --
the same law the other three bars take, which is what Stage 1550 was signed on.

## What the law gets right, and what it does not

The law is held to CENELEC Guide 29 **Table A.1**, "Burn threshold for longer contact times", which gives the surface
temperature at which a burn begins for four material groups at 1 min, 10 min, and 8 h and longer:

| material group | 1 min | 10 min | 8 h and longer |
| --- | --- | --- | --- |
| uncoated metal, coated metal | 51 °C | 48 °C | 43 °C |
| ceramics, glass and stone | 56 °C | 48 °C | 43 °C |
| plastics, wood | 60 °C | 48 °C | 43 °C |

**What it gets right: the ordering, and why it exists.** At one surface temperature of 60 °C this law puts the skin at
56.7 °C against steel, 44.3 °C against glass and 38.7 °C against plastic. That is the whole reason the guide's
thresholds run metal lowest and plastics highest: metal delivers its heat to the skin almost undiluted, and plastic
barely at all. A model that reproduces the *reason* for a table is worth more than one that stores the table.

**What it does not get right: the calibration across groups.** At each group's own 1 min threshold the damage this law
computes over that minute is 0.115 for metal, 1.05e-3 for glass and 6.7e-5 for plastic -- all far short of the bar's
half, as the onset of a burn should be, but spanning a factor of about 1700 between groups. If the guide's thresholds
all mark the same severity, this law does not agree that they do. Two reasons are known and neither is mended here:
the guide's skin temperature (its §3.11) is measured **80 µm below the surface**, where it is cooler than the contact
temperature this law uses, and the thresholds under a minute are drawings in the guide (Figures A.2 to A.6), not
numbers, so nothing holds the law at the contact times a carry actually lasts.

So the test asserts what the law can honestly claim -- the ordering, and damage that is real but well short of half a
bar at every tabulated threshold -- and the spread is recorded here rather than hidden.

## What a bare hand loses, and what gloves save

2a's beaker holds 150 g of water at 78 °C in a 250 mL borosilicate beaker. Against glass's effusivity that puts the
skin at **53.1 °C**, where the damage integral runs at 0.046 a second: **half the bar in about 11 seconds, empty in
about 22**. A player carrying it bare has a moment to notice and put it down, and loses the hand if they do not. The
law is ferociously steep, as burns are: the same beaker at 90 °C takes the bar twenty times faster.

Gloves take all of it away. That is a **declared simplification** (`gloves_stop_the_burn`), not a glove's rating: no
breakthrough time, no thickness, no conductivity, and no wrist. It is always too kind, in one direction, and a later
stage owes a glove that heats through.

## What it leaves out

- **The goggles and the coat still do nothing.** The acid in 2a cannot splash yet; that is the spill stage's, next.
- **Every wall here is borosilicate.** `data/burn.json` already holds steel's and plastic's numbers, and the guide's
  four groups, because the gate test needs them -- but only a vessel's glass is wired to a hand. A crucible's
  porcelain and a metal spatula wait on the stage that gives them their own wall.
- **A hand is a hand.** No left and right, no palm against fingertips, no forearm against a tall beaker.
- **Nothing under a minute is held to a source.** See above: the guide draws those thresholds instead of tabulating
  them, and this law's behaviour over a 10 s carry -- the very thing 2a turns on -- is therefore its own.

## What is owed, and what was not read

Three sources carry this stage, and they were checked to three different depths. The TDD says which is which so
nobody has to guess later.

- **CENELEC Guide 29** was read at the source, but only partly: Table A.1's five material rows and Annex C's thermal
  properties came out of the PDF's own text layer. Most of the guide is scanned images, and its short-contact
  thresholds -- Figures A.2 to A.6 -- are **drawings**, which were not read and cannot be. That matters more than it
  sounds: a carry lasts about ten seconds, and the shortest contact the guide gives in NUMBERS is one minute. Nothing
  here holds the law at the duration the game actually asks of it.
- **Shilco et al. 2019** was checked at its abstract, through Europe PMC, which carries the sentence this lab's hand
  temperature comes from. The paper is not open access and the full text was not read, so no instrument and no ambient
  temperature are attached to the 29.1 °C.
- **Henriques 1947** was checked only as a citation -- Arch Pathol 43(5):489-502, PMID 20243514. **The paper was not
  read**, and its Europe PMC record has no abstract, so nothing read here shows that paper reports the constants used.
  They were taken from later works that quote it and checked only against each other: ln(3.1e98) = 226.8, and
  75000 x 8.314 = 6.24e5 J/mol, about 1.5e5 cal/mol. A reading of the original is owed. Were those constants wrong,
  every number this stage prints would be wrong together, and the gate test against CENELEC's own thresholds is the
  only thing standing between that and the game -- which is why that test exists.

## What this moves in the records, and why

This stage DOES move golden records -- I expected it to move none, and the branch's own gate proved
me wrong before the ask. What moved is narrow and worth stating exactly.

Two experiments' records moved: **copper_cycle** (13 readings) and **yield** (33 on the gate's run,
20 on this branch alone). Every one of them is a NOTICE TIMING and not a measurement.
`native/game/src/record.cpp` keys each notice as `<its level> <its place> s`, holding how long that
notice has stood, so these readings are the lab's own speech, not its chemistry:

- copper_cycle: `warning 4 s`, 0 before and 238.5 s now -- a fourth warning-level notice now stands,
  the hands' own ("Your hands is down to N % of itself. Stop what is hurting them and they come
  back").
- yield: `danger 1 s` and `danger 2 s`, 0 before and 171.8 s now -- in that experiment the bar
  reaches NOUGHT, which speaks at danger ("Your hands is gone").

**NOT ONE chemistry reading moved in either.** No mass, no temperature, no pressure, no
concentration: I checked every moved line in both, and all of them carry a notice key. Both
experiments still end well (copper_cycle strict: ok, 44 gestures; yield strict: ok, 54 gestures).

**Why they burn.** Both benches put out no gear at all (`gear` absent from
`data/benches/copper_cycle.json`), so the person CANNOT put gloves on, and both experiments handle
hot glassware. The bar then drains exactly as this stage's own figures say: against 78 °C
borosilicate it is half gone in 10.8 s and empty in 21.6 s.

**What follows, beyond this stage.** Every experiment in the catalogue that handles hot glass now
burns the hands, for the same reason. Nothing breaks -- a bar at nought warns and no more until the
hood's stage (GAME_SPEC §13.24, q1171), and the chemistry is untouched -- but whether those benches
should carry gloves is a question this stage does not answer and should not decide alone.

One part of this reads harsher than it is: a vessel at only 45 °C also drains the bar, slowly, over
a long experiment. That sounds wrong until one notices CENELEC Guide 29's own 8-hour contact
threshold is 43 °C. The slow end of this law is the standard's own, and the gate test pins it.
