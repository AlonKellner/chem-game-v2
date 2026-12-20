# TDD 639: smells told apart: the measures, a table of looks found with no mapping, the icons, the motion, relatives (Stage 639)

T-SMELL-5b (`docs/roadmap/SMELL.md` §8, the second plan's step 2; R-SMELL-9, R-SMELL-4, R-SMELL-1 partly). Everything
is in `tools/smell/`, outside every gate; the game reads nothing of it and no digest, record or session moves.

The user, 2026-12-20: "The most important thing is for the player to be able to distinguish different smells, it's
less important to be able to predict the descriptors from the visuals, but I still want to take our best shot at
that." Alike smells may look alike. Pleasantness is an icon in the look, a flower or a fly, "the size is the
pleasentness magnitude". The look moves, "shifting the bands in their two directions". A compound with no row is "a
noisy alteration of the similar molecule ... Learn the ways in which similar molecules vary in smells from the data".

And during the stage, once the mappings' first measures were in: "Do we really need the mapping if we just have a
table? If we have a table, shouldn't we just optimize against the judge gradient directly for each compound
individually? The score was higher when we did that. If we go that way, I do want an independent model for the
evaluation to make sure it wasn't just gradient hacking"; "This would also make the setup easily extensible, not
requiring new training when new compounds are added." So the stage measures three ways to a table of looks, the
third with no mapping at all (§4), and recommends it. **The choice is the user's.**

## 1. What changed

| Part | Where | What |
|---|---|---|
| The measures | `smell/tell.py`, `make smell-tell MODEL=` | Whether smells are told apart by a mapping's looks: on the lab's 43 described smells and on a fold's held-out ones (§2) |
| The term | `learned.fit(tell=)`, `make smell-learned TELL=` | Looks asked to lie as far apart as their smells do, colourless and whole (§3) |
| A table, no mapping | `learned.found_together`, `Found`, `make smell-found`, `MODEL=table:NAME` | Every row's own 15 numbers found together through the encoder; a row added later is found against the table as it stands, no other row moving (§4) |
| Seven knobs | `learned.FIXED`, `SEVEN=1` | The bands' direction and cover held: the two a smell does not decide (Stage 619) |
| The icons | `procedural.icon_at`, `glyph`, `icons_field` | A flower where pleasant, a fly where not, its area the magnitude (§5) |
| The motion | `procedural.bands_at(shift=)`, `moved`, `SPEEDS` | The pattern's two coordinates shifted: bands travel, teeth slide (§5) |
| Relatives | `smell/relatives.py`, `make smell-relatives`, `tell.as_relatives` | A compound with no row: its relatives' smell, shifted by its structure, altered by its own dice (§6) |
| A fit on every smell | `make smell-learned FOLD=-1` | The chosen mapping, nothing held out |
| Records | `bench/smell/tell.json`, `relatives.json`, `learned.json` | Each mapping's measures; the relatives' score |

## 2. The measures (`smell/tell.py`)

Stage 619 scored whether a picture says its smell's words. That is now second (S1). First is whether two smells that
differ to the nose differ plainly to the eye. On the lab's smells (`lab_smells.json`, Stage 637) unless said:

| Id | Asked | How |
|---|---|---|
| D1 | Each smell recognised among the others | A sighting (a moment of its motion, 0.6 to 1 of it, turned up to 10 degrees, at half opacity over the wall or the bench) given to the nearest lab look by SigLIP 2, which took no part in training; top-1 over 4 sightings a smell; chance 1 in 43 |
| D2 | No two different smells the same to the eye | Pairs whose colours are within a just-noticeable difference (0.02 in OKLab) **and** whose forms are within one look's own moment-to-moment spread; a failure where the two smells are not alike (their words' vectors over 0.2 apart) |
| D3 | Looking apart tracks smelling apart | The rank correlation of smell distance with picture distance over a fold's held-out smells; and by form alone (colourless) |
| D4 | Other eyes | D1 and D2 as a red-blind and a green-blind eye see the pictures (Machado et al. 2009), and with no hue at all |
| D5 | The look's range in use | Each parameter's spread over the smells (dealt evenly: 0.29); the share of the parameters' directions filled |
| M1 | A mixture between its parts | Along the line between two smells' points (17 looks), the look leaves the one and nears the other in order (rank correlation; 30 pairs) |
| M2 | Without a jump | The largest step of that walk as a share of its length (even: 1/16); the worst pair named |
| S2 | The user's three groups | A look's nearest look is of its own group (foul, sharp, sweet; chance 0.32) |
| P1 | Pleasantness at a glance | The icon's least contrast with any look's colours; its area grows with the magnitude; flower or fly told by the encoder |
| P2 | The icons cost no telling apart | D1 with the icons drawn, against without |
| S1 | A picture says its words (second) | Among the lab's smells: a picture nearer its own words than another smell's, by SigLIP 2 (a half: nothing told); by its form alone and its colours alone. On a fold's held-out smells: Stage 619's score |

The eye's stand-in has no learned weights (as Stage 598's). **Colour**: two pictures' pixels as heaps of colour in
OKLab, after the eye's blur, compared along 13 directions (wherever in the picture a colour is: the look moves). The
same look at other moments is 0.002 from itself; a just-noticeable difference is 0.02. **Form**: the share of the
lightness' spectrum by size (six rings) and direction (six wedges): where a band is does not count, nor between
which two colours; how wide, which way and how broken does.

Each measure has a planted test (`tests/test_tell.py`, 21 tests): two smells given one look fail D2, and do not
where the smells are alike; a mapping that ignores the smell scores chance on D1; dealt looks track nothing on D3;
a walk with a jump is caught by M2, one that comes back by M1; a parameter no smell moves shows in D5; a red and a
green of one lightness come together for the two dichromats.

## 3. The term that spreads looks as smells

Stage 619's finding, seen on the lab's smells (`build/smell/bands_f0_s3000_clip_laion_x1_lab.png`): nearly every
look is the same swirl in mauve and blue-grey. The words' contrast is met by small moves of the two colours; nothing
asks for more.

The term (`learned.fit`, `tell`): of every two smells of a batch, their pictures are asked to be as far apart as the
smells are, **twice**: colourless (the mask alone, so form carries it and an eye without hue is told too) and whole.
A picture's distance is by the critic's own eye through the same views; a smell's is 1 less the cosine of two points.
Each is in its own unit: the mean distance of two looks dealt at random (the look's own range, measured once) and the
mean distance of two smells. Alike smells are asked to look alike: nothing is pushed apart that is not apart.

## 4. The mappings compared

Fold 0 held out, 1,500 steps each, from the description's vector, trained against CLIP (LAION), scored by SigLIP 2.

RESULTS

## 5. The icons and the motion

**The icons** (`procedural.icon_at`): a flower (five petals, a cosine about the middle, a dark heart) or a fly (a
body and a head between two wings), from shapes a shader has; no texture. **Its area is the magnitude** (the radius
by the square root: a mild smell's icon can still be made out); nothing at 0, and it grows from nothing with no step.
One at the middle of the cursor's glyph (`glyph`), one at the middle of each of the overlay's cells (`icons_field`),
where a swirl turns; they stay while the bands move through.

**Its body is light and its line dark, always.** The plan had "light or dark by what is behind it": such a choice
flips at once somewhere, which SM1 forbids. A light body with a dark line reads over anything: over the lab's looks
its least contrast with the colour behind is RESULT (the body's or the line's, whichever is more).

**The motion** (`bands_at(shift=)`): the two coordinates of the pattern are shifted, across the bands and along them,
at two speeds (`SPEEDS`: a glyph's width in 18 s and in 29 s, design values). A shift is carried and added to
(`moved`), never a speed times the clock. The overlay's two doublings are of one shifted coordinate, so they stay in
step. A whole band's shift gives the same picture; half the shift moves the picture about half as much (tests).

## 6. Relatives (`smell/relatives.py`)

Learned on the description space's rows that have a structure (4,520 of four folds; 1,171 held out):

- **Likeness**: the atoms' surroundings two molecules share (the student's hashed neighbourhoods, counted) over those
  either has. What the tables layer can count of a `chemdata::Molecule`.
- **The shift**: a ridge from a difference of features (the compound's less its relatives') to a difference of smell.
- **The spread**: what is left, by direction of the smell space, at six degrees of likeness.
- **The alteration**: the spread at the compound's likeness, direction by direction, times dice seeded by the
  compound's own structure (a 64-bit mix and a sum of twelve: integer arithmetic, pinned by a test for the C++).

| F1: nearer its own true smell than another's (a half: nothing told) | |
|---|---|
| A random row | 0.500 |
| The nearest relative's smell | 0.683 |
| The five relatives' mean | 0.708 |
| With the shift | 0.714 |
| Altered, by half the spread (what is given) | 0.704 |
| Altered, by the whole spread | 0.681 |
| Stage 593's student, from the structure | 0.707 |

- **Relatives tell a smell as well as the trained student does** (0.71 both), with no model: a lookup among rows.
- **Under a likeness of 0.45 relatives tell nothing** (worse than the average smell): the floor. 76% of the
  held-out rows have a relative over it. Of the lab's 43 smells as if they had no row, 18 do; the gases of the
  hazard literature (hydrogen sulfide 0.09, chlorine 0.17, ammonia 0.12) have none among fragrance rows. Those are
  tier 3 (rules by functional group), which is the data stage's.
- **Written smells of relatives differ nearly as much as strangers'**: molecules three quarters alike and more lie
  5.2 apart against 7.6 for two rows at random; relatives and structure tell 42% of a smell's variance over a
  likeness of 0.9, 29% from 0.75, 8% from 0.45. Part of that is two people's words for one smell. So **how much of the spread is given is a design value**
  (`STRENGTH`, a half): in full a relative's smell is as far from its relative as true ones are written (F2 ratio
  1.00) and the resemblance the user asks for is lost; by half it is 0.69 (a copy of the relatives' mean: 0.54).
  The review page shows both.
- F2, which directions: the given spread goes with the true one over the 32 directions at 0.78.
- F3: the same asked twice is the same to the bit; two compounds of the same relatives differ (tests, and the score).
- A weakness seen: small molecules have few surroundings, and the nearest by likeness can be far in smell
  (naphthalene's nearest row: "green, metallic, pungent"; trimethylamine's: "sour, acetic, ethereal").

`tell.as_relatives` and `build/smell/<mapping>_relatives.png`: each lab smell's true look beside the one it would
be given.

## 7. What follows

- The review page (the plan's step 3): the lab's looks, mixtures, relatives at two strengths, the icons, the motion,
  three standard levels. Its sign-off is the user's review.
- Threshold and pleasantness of a compound with no row (its relatives' the same way), tier 3, and whether a
  compound smells at all (its relatives' answer): with the data stage, where the wide table's odourless rows are.

## 8. Verification

VERIFY

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The measures, each with a planted test | done |
| 2 | The term, seven knobs; the icons, the motion | done |
| 3 | Relatives: learned, scored | done |
| 4 | The mappings trained and compared; one chosen and fitted on every smell | |
| 5 | Documents, gate, sign-off | |
