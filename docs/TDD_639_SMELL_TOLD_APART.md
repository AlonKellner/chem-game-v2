# TDD 639: smells told apart: the measures, a table of looks found with no mapping, the icons, the motion, relatives (Stage 639)

T-SMELL-5b (`docs/roadmap/SMELL.md` §8, the second plan's step 2; R-SMELL-9, R-SMELL-4, R-SMELL-3, R-SMELL-1 partly). Everything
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
| A fit on every smell | `make smell-learned FOLD=-1` | A mapping with nothing held out (there, not used: §4 recommends no mapping) |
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

## 4. Three ways to a table of looks

1. **A mapping, as Stage 619's**: the description's point to the fifteen numbers, a network of one hidden layer.
2. **A mapping with the term** (§3), with no hidden layer (Stage 619: as good, and more of the look's range).
3. **No mapping** (the user's question during the stage; `learned.found_together`, `make smell-found`): each row's
   own fifteen numbers are free and found by gradient through the encoder, all rows together, by the same two
   asks: a picture picks its own words among the others', and looks lie as far apart as smells (§3). A look
   starts at the one of 512 random settings whose colourless picture says its words best; 240 steps. A mixture's
   numbers are its parts', blended before the sigmoid.

Mappings: fold 0 held out, from the description's vector. Everything is trained or found against CLIP (LAION) and
scored by **SigLIP 2, which took no part** (the user: "an independent model for the evaluation to make sure it
wasn't just gradient hacking"), and by the eye's stand-in, which has no learned weights at all. On the lab's 43
described smells:

| | 1. Network, 3,000 steps | Linear, 1,500 | 2. Linear, term 2 | 3. Table, words alone | Table, term 2 | Table, term 2, direction held | The same, other dice | **Table, term 8, direction held** |
|---|---|---|---|---|---|---|---|---|
| D1 recognised (chance 0.023) | 0.471 | 0.512 | 0.529 | 0.826 | 0.826 | 0.773 | 0.872 | **0.814** |
| D4 recognised: red-blind, green-blind, no hue | 0.34, 0.38, 0.24 | 0.24, 0.34, 0.21 | 0.41, 0.39, 0.20 | 0.74, 0.78, 0.63 | 0.76, 0.73, 0.62 | 0.61, 0.61, 0.50 | 0.72, 0.73, 0.44 | 0.66, 0.69, 0.48 |
| D2 pairs the same to the eye (of smells not alike) | 1 (0) | 4 (3) | 1 (1) | 0 | 0 | 0 | 0 | **0** |
| D2 with no hue | 5 (3) | 5 (4) | 2 (2) | 0 | 1 (1) | 2 (2) | 1 (1) | 1 (1) |
| The eye: colour to the nearest other look (a just-noticeable difference 0.02) | 0.036 | 0.032 | 0.037 | 0.051 | 0.057 | 0.046 | 0.050 | 0.050 |
| The eye: form to the nearest other look | 0.146 | 0.139 | 0.145 | 0.209 | 0.207 | 0.198 | 0.197 | 0.199 |
| S1 own words; by form alone; by colour alone | 0.735, 0.600, 0.666 | 0.733, 0.586, 0.648 | 0.643, 0.547, 0.655 | 0.874, 0.694, 0.671 | 0.832, 0.643, 0.710 | 0.876, 0.663, 0.738 | 0.855, 0.685, 0.764 | **0.860, 0.693, 0.711** |
| D3 looking apart tracks smelling apart | 0.326 | 0.382 | 0.310 | 0.166 | 0.195 | 0.268 | 0.180 | **0.403** |
| S2 nearest look of its own group (chance 0.32) | 0.76 | 0.60 | 0.68 | 0.36 | 0.48 | 0.40 | 0.44 | **0.76** |
| S2 by the eye: by colour, by form | 0.60, 0.52 | 0.60, 0.52 | 0.56, 0.84 | 0.48, 0.40 | 0.60, 0.28 | 0.36, 0.32 | 0.36, 0.36 | 0.36, 0.44 |
| D5 a knob's spread (dealt evenly: 0.29); directions filled | 0.09 to 0.27; 0.31 | 0.08 to 0.24; 0.34 | 0.10 to 0.26; 0.35 | 0.25 to 0.33; 0.59 | 0.24 to 0.33; 0.61 | 0.25 to 0.30; 0.66 | 0.22 to 0.33; 0.60 | 0.24 to 0.30; 0.67 |
| M1 a mixture's walk in order; M2 its largest step at worst (even: 0.062) | 0.903; 0.351 | 0.945; 0.346 | 0.955; 0.254 | 0.951; 0.251 | 0.969; 0.254 | 0.964; 0.207 | 0.967; 0.248 | 0.963; 0.224 |
| P2 D1 with the icons drawn | 0.593 | 0.599 | 0.616 | 0.855 | 0.878 | 0.808 | 0.826 | 0.773 |

On the fold's 1,171 held-out smells (a mapping alone can be asked): own words 0.781, 0.752, 0.726; D3 0.403,
0.456, 0.487, and by form alone 0.251, 0.316, 0.338.

- **A mapping is the limit, whatever it is asked.** With the term a mapping's looks follow smell distance a little
  better on held-out smells (0.49 against 0.46) and its mixtures have no jump, but a lab smell is recognised half
  the time with or without it, a fifth of the time with no hue, and the knobs keep to a third of their range.
- **Found with no mapping, a smell is recognised four times in five** (0.77 to 0.87, three to four in five by a
  dichromat, a half to three in five with no hue), no two different smells are the same to the eye, the knobs are
  spread as dealt ones are, and a picture says its words better (0.83 to 0.88 against 0.73). The scorer took no
  part; and by the eye's stand-in, which no gradient was through, the nearest other look is one and a half times
  further in colour and in form.
- **The term at 2 is too weak there; at 8 it keeps the families.** With words alone or the term at 2 a look's
  nearest look is of its own group hardly more than by chance and looks follow smell distance less than a
  mapping's (0.17 to 0.27). At 8 they follow it better than any mapping's (0.40), the groups are a mapping's best
  (0.76), and recognition and the words are as they were. What is still mistaken is then mostly alike: benzene for
  toluene, ethanethiol for methanethiol, (R)-carvone for methyl salicylate. **By the eye's stand-in the groups
  are weaker than the encoder says** (0.36 by colour, 0.44 by form, against a mapping's 0.6 and 0.5 to 0.8; over
  the tables 0.28 to 0.60, of 25 looks: the dice's noise): a mapping's families are near copies; a table's are
  relatives to an encoder and less so to a plain measure of colour or of band size.
- **The bands' direction can be held** (the overlay draws one for the whole plane): recognition is within what
  other dice move it by (0.77 and 0.87 for the same settings). With no hue it falls from 0.62 to about a half:
  direction was a cue an eye without hue used.
- **A look is in part its dice.** Two findings of the same 43 with other dice agree at 0.60 in the colours and
  0.27 in the knobs (Stage 619, smell by smell: 0.61 and 0.30); with the same dice and another term, at 0.85 and
  0.93. A table is found once and kept, so its rows do not move; but a row's form is one good answer of several.
- The icons cost no telling apart (P2: within the dice's spread either way). Flower or fly is told by the encoder
  at every size tried (1.0, 0.5, 0.25).

ADDED

**Recommended: the table found with no mapping, the term at 8, the direction held.** Nothing is trained when a
compound is added, the game holds fifteen numbers a row and no weights, and the licence question of a mapping
trained on the fragrance labels' descriptions falls away for the lab's rows (each is found from its own sourced
words). What a mapping gave and a table does not: a look for a smell with no row. That is the relatives' (§6),
which under a table must work on the rows' own numbers: open (§7).

## 5. The icons and the motion

**The icons** (`procedural.icon_at`): a flower (five petals, a cosine about the middle, a dark heart) or a fly (a
body and a head between two wings), from shapes a shader has; no texture. **Its area is the magnitude** (the radius
by the square root: a mild smell's icon can still be made out); nothing at 0, and it grows from nothing with no step.
One at the middle of the cursor's glyph (`glyph`), one at the middle of each of the overlay's cells (`icons_field`),
where a swirl turns; they stay while the bands move through.

**Its body is light and its line dark, always.** The plan had "light or dark by what is behind it": such a choice
flips at once somewhere, which SM1 forbids. A light body with a dark line reads over anything: over the lab's looks
its least contrast with the colour behind is 4.05 to 4.22 over every option's looks (the body's or the line's,
whichever is more; the accessibility guidelines ask 3 of a graphic, WCAG 2.1 §1.4.11).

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

- **The user's choice**: a table found with no mapping (recommended, §4), or a mapping. Asked with the stage's
  sign-off; the sheets are `build/smell/table_lab_d8_lab.png` and `build/smell/bands_f0_s1500_clip_laion_x1_linear_tell2_lab.png`.
- **A compound with no row, under a table.** §6's rule gives a smell's point, and a mapping turned a point into a
  look; a table has no such step. The rule is the same on a row's own fifteen numbers (`relatives.fit` takes any
  vectors: which numbers relatives share and which wander, by likeness), but it needs relatives that have looks: the
  wide table found (the rows of the sources that may ship, a part at a time against the rows already found), then F1
  to F3 scored on its rows. Two dice agree at 0.27 in the knobs (§4), so a row's knobs may tell little of its
  relative's: the term is what makes relatives' looks related, and that score will say how much. The next stage.
- The review page (the plan's step 3): the lab's looks, mixtures, relatives at two strengths, the icons, the motion,
  three standard levels. Its sign-off is the user's review.
- Threshold and pleasantness of a compound with no row (its relatives' the same way), tier 3, and whether a
  compound smells at all (its relatives' answer): with the data stage, where the wide table's odourless rows are.
- Not done, of the plan's variants: the network with the term, and seven knobs under a mapping (`SEVEN=1` is there):
  a mapping is the limit whatever it is asked (§4), and the direction is held in the table instead.
- An evaluation of a third kind, the paid judge (Stage 603), is not adapted to these tables and nothing was sent;
  it waits for its estimate and the user's own go, as before.

## 8. Verification

VERIFY

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The measures, each with a planted test | done |
| 2 | The term, seven knobs; the icons, the motion | done |
| 3 | Relatives: learned, scored | done |
| 4 | The mappings trained and compared | done |
| 5 | A table found with no mapping (the user's question), compared; a row added to a kept table | done |
| 6 | Documents, gate, sign-off | |
