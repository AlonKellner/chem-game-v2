# TDD 619: what an encoder draws for a smell, and a look of nine knobs made from it (Stage 619)

T-SMELL-3 again (`docs/roadmap/SMELL.md`; R-SMELL-3, partly). Stage 607 found that the candidate looks' shapes say
little of a smell (0.60 to 0.62 where chance is 0.5, and four of seven looks' shapes nothing). This stage asks what
a picture would be if nothing held it but the encoder, takes from those pictures what they have in common, makes a
look of it (**the bands**: nine knobs and two colours), and trains the mapping from a smell to that look.
Everything is in `tools/smell/`, outside every gate; the game reads nothing of it and no digest, record or session
moves.

The user (2026-12-20): "What happens if we optimize the gradient of an image for the prompt? What kind of images do
we get? What are their common attributes? How can we try to incorporate these attributes to build a new look which
will optimize the scores?"; "a mask and two colors, background and foreground, and the mask interpolates between
them. That restriction might be useful for pattern recognition."

## 1. What changed

| Part | Where | What |
|---|---|---|
| Pictures drawn by gradient | `smell/dream.py`, `make smell-dream`, `bench/smell/dream.json` | A picture (free, or a mask between two colours) optimised for a smell's words by two encoders and scored by a third; what the pictures are like (§2 to §4) |
| A smell asked for by its experience | `smell/space.py` (`Space.asked`), `tools/smell/experience.json` | Every prompt in the pipeline is the smell's words of experience (families and qualities), its things left out (§2) |
| Costs on a mask | `dream.edge_of`, `dream.repeat_of`, `EDGE=`, `REPEAT=` | A price on the boundary's length; a reward for a mask that comes again (§3) |
| The elements | `dream.ELEMENTS`, `dream.elements` | The seven elements the user saw, read from each colourless mask and from its words (§4) |
| The bands | `smell/procedural.py`, `make smell-procedural`, `smell-speak`, `bench/smell/procedural.json` | A look of nine knobs: bands bent from steps to waves to zigzag to thorns, curled, broken up, roughened (§5) |
| A look that is trained through | `smell/learned.py`, `make smell-learned`, `bench/smell/learned.json` | The mapping from a smell's point to a look's parameters trained end to end through the look's own pictures: no surrogate. A learned mask (`KIND=print`) and the bands (`KIND=bands`); from any of the three smell spaces (`SPACE=`); with no hidden layer (`LINEAR=1`); started from parameters found smell by smell (`WARM=`) (§6) |
| The bands over a whole screen | `procedural.bands_field`, `bands_stamps`, `screen` | The overlay's question: every knob another value at every point (§7) |
| A training in short holds | `learned.fit` (`part`, `until`), `SPEND=`, `MOST=` | A training stops at a time with what it has and the same command goes on (§8) |

## 2. The first study asked for the wrong thing

The first pictures were optimised for one word a smell ("banana", "coffee", "rose"). They drew the thing, and its
name: "COFFEE" in letters in coffee's picture. Two things followed.

- **Lettering.** An encoder reads. Every view a picture is judged through is now mirrored half the time (a thing
  says the same mirrored, a word does not), pictures are scored mirrored and blurred as well, and the machine's own
  text recognition reads the results (`dream.letters`): no word is read in the main study's pictures.
- **The user's correction**: "they should actually optimize for the abstract representation of a smell given the
  descriptors of the smell ... Using smell descriptors detaches the source from it's smelled experience, and that
  should be the core of our efforts." A smell is now asked for by its words of experience alone: the families and
  qualities of its description ("sweet, creamy, warm"), with every word that names a thing left out
  (`experience.json`: each of the 138 descriptors and the vocabulary's words as a family, a quality or a thing).
  This holds across the pipeline (`Space.asked`), not in the study alone. A term against depiction is added: every
  picture is to be "abstract" more than "a thing" by every encoder that draws it.

The first study stays in the code as `STUDY=things`, and in no record.

## 3. A budget on a mask's detail

A mask of free pixels scores 1.00 and is speckle with things in it (a cheese wedge, strawberries, citrus slices,
pine trees). The user: "some regularization which prefers simpler forms".

| Tried | What it is | Kept |
|---|---|---|
| A limit on the mask's waves (`CUT=`) | The mask is a sum of waves of `cut` cycles across the picture at most: (2 cut + 1)² numbers (25, 81, 289) | yes: the study's first ladder |
| A folded motif, low-rank forms | The mask as one motif mirrored and turned, or a product of few one-dimensional profiles | **removed**. The user: "committing to a folded motif kind of defeats the purpose if it's not naturally occuring, right?" A form that is given is not found |
| **A price on the boundary** (`EDGE=`) | `edge_of`: the mask's boundary length in picture widths (one straight cut is 1, a square of half the side 2, speckle tens), times a price, added to the loss | **yes, the user's choice**: "Bondary length cost is an interesting direction, I like it. Maybe low-rank is not the direction at all, but regularizations and costs" |
| A reward for a mask that comes again (`REPEAT=`) | `repeat_of`: the mask's autocorrelation at its highest, a sixth of the picture away or more | in the code, **gamed**: one band across the picture scores 0.74. The measure wants the peak less the trough; not done here |

The ladder, 14 smells, drawn against SigLIP 2 and LAION's small CLIP, scored by CLIP ViT-H/14 (AUROC of a
picture's own words against another smell's; the best of Stage 607's looks, V7, is 0.79 by the same measure):

| Mask | Numbers | Words, colour and shape | Words, shape alone | Boundary, widths | Comes again |
|---|---|---|---|---|---|
| Waves to 2 cycles | 25 | 0.929 | 0.730 | 2.8 | 0.67 |
| Waves to 4 cycles (28 smells, 14 drawn twice) | 81 | 0.939 | 0.771 | | 0.39 |
| Waves to 8 cycles | 289 | 0.989 | 0.836 | 8.3 | |
| Free | every pixel | 1.00 | 0.976 | 82 | 0.07 |
| Free, boundary at 0.003 | every pixel | 0.992 | 0.968 | 61 | |
| **Free, boundary at 0.01** | every pixel | 0.995 | 0.976 | 32 | 0.30 |
| Free, boundary at 0.03 | every pixel | 0.992 | 0.987 | 13.6 | |
| Free, boundary at 0.01, coming again paid 1 | every pixel | 1.00 | 0.987 | 24 | 0.74 (gamed) |
| Waves to 4, no term against depiction | 81 | 0.992 | 0.868 | | |
| Waves to 4, the qualities alone | 81 | 0.968 | 0.889 | | |

- The same smell drawn twice from other starts gives the same picture to the scoring encoder 0.786 of the time
  (waves to 4): what is drawn belongs to the smell, not to the start.
- At a price of 0.03 a mask is a few large regions with toothed boundaries; at 0.01 the elements below are plain.
- **Colour.** A first measure (the mean hue) said a smell's hue does not come again between two draws (0.20 to
  0.24). The user: "The smell descriptors could evoke a hue, why shouldn't they?" The measure was wrong: a mask's
  two colours can change places and the mean of two hues is neither. As a pair of colours in either order, 11 of
  14 smells' palettes come again, and a palette is nearer its own smell's second draw than another smell's 81% of
  the time (76% by hue alone). The three that do not: hexanal, isoamyl acetate, indole. (The pair measure is a
  script of this stage's, not yet `dream.py`'s.)

## 4. What the masks have in common

The user, of the free masks: "Even the free mask looks interesting, we can learn a couple of recurring patterns from
it: Swirls; Directional grain; Spikes and fuzz; Zigzag; Plumes and puffs and waves; Dots, drops or seed like; Dirt
or stains. The visualizations are too complicated and not patterned enough, but their elements are the correct
abstract direction"; and later: "Ther are also sometimes straight edges and 90 degree angles."

`dream.elements` reads the seven from each colourless mask (three prompts an element, zero-shot, by the scoring
encoder) and from the smell's words, and asks whether the two agree on the smell's first element (a seventh by
chance):

| Study | A mask's element is its words' |
|---|---|
| Waves to 4, the qualities alone | 0.571 |
| Free, boundary at 0.03 | 0.50 |
| Free, boundary at 0.003 | 0.214 |

So which element a smell takes is partly the smell's own (pungent and sharp: spikes and zigzag; creamy and sweet:
swirls and puffs), where the mask is simple enough to have one.

## 5. The bands

The user: "come up with procedures which could reproduce some of these elements with very little parameters ... a
generalized representation in a continuous space, but if possible the smallest set patterns ... if most of these
could be recreated in an appealing manner with just zigzags, swirls and waves which are all represented generically
and are continuations of each other, that would be really good."

One set of parallel bands, bent, as a mask between two colours. Nine knobs in 0 to 1, each of nothing a fragment
shader has not (sines, a triangle wave, powers, a fixed sum of waves):

| Knob | What it turns | Elements it reaches |
|---|---|---|
| scale | 1 to 16 bands across (one: a region with its edge) | grain |
| teeth | 1.5 to 24 swings of a band's line across | fine fuzz to wide waves |
| direction | which way the bands run | |
| curl | the plane turned about its middle, most at the middle | swirls |
| wiggle | how far a line swings, in its teeth's own width | straight to tall teeth |
| point | the swing's form: steps (straight edges, right angles), a sine (waves), a triangle (zigzag), thorns | steps, waves, zigzag, spikes |
| breakup | a second set of bands across the first | dashes, dots, drops |
| rough | a slow warp and blotches | plumes, puffs, stains |
| cover | how much of the picture the foreground takes | |

```
f = 0.5 * 2^(4 scale);  g = 0.75 * 2^(4 teeth)
phi = f * (u + 1.2 * wiggle / g * swing(g v, point))
field = cos(2 pi phi) + breakup * cos(2 pi g v) + 0.8 * rough * noise
mask = sigmoid(crisp * (field - (1 - 2 cover) * (1 + 0.6 breakup)))
```

Two ways to ask whether nine knobs are enough:

- **Fitted to the study's masks** (`fit`: a mask's knobs found by an encoder's eye): a failure as a reconstruction.
  The fits slide to fine, rough, pointed bands; the words they say by shape alone fall from the targets' 0.98 to
  0.45; the element agrees 0.29 of the time. Nine knobs do not redraw a free mask, and need not.
- **Asked for the words themselves** (`speak`: knobs and colours optimised for a smell's words, as the study's
  pictures were; 28 smells, scored by CLIP ViT-H/14): **both 0.907, shape alone 0.697, colour alone 0.880**. The
  masks are crisp (0.90) and every knob is used (its spread over the smells 0.15 to 0.37). Pungent and sharp
  smells take fine teeth, a pointed swing, tall teeth and little cover; creamy and sweet ones curl, breakup, much
  cover and coarse teeth. The element read from a mask agrees with its words' at chance (0.143): the shape's
  meaning is there (0.70 against Stage 607's 0.60 to 0.62) but is not the seven elements' names.

The user: "I like the bands direction! It looks good"; "I really like these! I think this might be the winner! Now
we need to explore how well does the POM smell manifold map to this parameter space? (including colors)".

A floor on the two colours' lightness contrast (a quarter of the parameter's range) is in `speak` and in the
training: before it, three smells' pictures were nearly blank (two colours as light as each other).

## 6. The mapping to the bands

The bands as a look that is trained through (`learned.Bands`): 15 parameters (two colours of three, nine knobs),
nothing in the look itself learned. The mapping: the smell's point reduced to its 32 leading components, with its
irritancy (33 numbers), through one hidden layer of 128 to the 15 parameters (about 6,300 weights); or with
`LINEAR=1` no hidden layer (each parameter a weighted sum, then a sigmoid). The loss is the contrast of Stage 607's
M4, taken through the look's own pictures (views cut, turned and mirrored) and LAION's small CLIP, not through a
surrogate; a quarter of a batch are half-and-half mixtures. Four folds train, the fifth is scored by SigLIP 2, from
the smell's own point and from its structure alone ("as read": the student's point).

**A warm start** (`WARM=N`): the parameters of N smells spread over the space are first found smell by smell for
their words alone (`found`, what `speak` does; the lighter colour always the foreground's, so a smell has one
answer), the mapping is taught those (as a ridge of them says every smell's: §6.1), then trained. From a cold start every knob begins at its middle, the colours
pay at once and the knobs' ground is bumpy. The found parameters are kept by the smell's own name
(`found_*.npz`), so another mapping or another space is taught the same ones without an encoder (`STEPS=0`: taught
and nothing more).

### 6.1 What a smell's point tells of parameters found smell by smell

The user: "how well does the POM smell manifold map to this parameter space? (including colors)". The direct
question first (`make smell-told`, `bench/smell/learned.json`, `told`): the 15 parameters found for each of 384
smells' words alone, and on held-out folds how much of each a mapping from the smell's point tells (R squared: 0
nothing, 1 all). Beside it a **ceiling**: 96 of the smells found a second time with other dice, and how the two
findings go together (what of a finding is the smell's and not the start's).

| From | The six colour numbers | The nine knobs |
|---|---|---|
| The ceiling: a second finding | 0.61 | 0.30 |
| The prompt's own vector (LAION's small CLIP), a ridge | 0.42 | 0.15 |
| The description's vector (S3), a ridge of 32 components | 0.19 | 0.08 |
| S3 from the structure alone (the student's) | 0.05 | 0.02 |
| **OpenPOM's embedding (S1), a ridge of 32 components** | **0.06** | **0.02** |
| S1, every one of its 256 numbers | 0.08 | 0.02 |
| S1 from the structure alone (the student's) | 0.04 | 0.02 |
| The network of 128, taught the found parameters in 800 steps | below 0 (−1.9) | below 0 (−1.3) |

- **Which parameters a smell's words decide** (the ceiling, each): the background's lightness 0.76, roughness
  0.69, the background's hue 0.66 and 0.68, the foreground's lightness 0.62, curl 0.53, scale 0.42, teeth 0.38,
  wiggle 0.33, breakup 0.27, point 0.17; **direction 0.00 and cover −0.08: the smell does not decide them at
  all.** Those two knobs are free for something else (the air's own direction; the amount).
- **OpenPOM's embedding tells what any reading of the structure tells, and no more.** It stands where the
  description's vector read from the structure stands (0.06 and 0.02 against 0.05 and 0.02), a third of the
  description's own vector. The embedding is itself a reading of the structure: what limits it is how well a
  smell's words are told from its molecule, not the way from the words to the look (the prompt's vector reaches
  two thirds of the colours' ceiling and half the knobs').
- More components, a kernel and nearest neighbours tell no more than the ridge of 32.
- **A network taught the found parameters learns them by heart**: off by 0.02 of a parameter's range on the 384,
  worse than their mean on the others; its held-out pictures say their words at 0.55 (chance 0.5) and its map of
  the space is another picture at every smell. So a warm start is now taught **a ridge's answers** over every
  training smell (the ridge's strength by leave-one-out: what of the findings a point tells and no more).

### 6.2 Trained end to end

Fold 0's 1,165 smells held out, the other four folds trained on; scored by SigLIP 2 (`bench/smell/learned.json`,
`runs`). "Its own words": a held-out smell's picture beside its own prompt against another smell's (AUROC, chance
0.5); "shape", "colour": the same with every picture one plain colour, or with its mask flattened; "as read": from
the smell's structure alone. "Near": how a smell's nearest pictures are its nearest smells (rank correlation);
"apart": two different smells' pictures told apart; "dims": the share of the look's range in use.

| Trained from | Steps | Its own words | Shape | Colour | As read | Near | Apart | Dims |
|---|---|---|---|---|---|---|---|---|
| The description's vector (S3), the network | 3,000 | 0.781 | 0.543 | 0.757 | 0.642 | 0.356 | 0.882 | 0.42 |
| OpenPOM's embedding (S1), the network | 1,500 | 0.688 | 0.519 | 0.676 | 0.667 | 0.332 | 0.817 | 0.35 |
| S1, no hidden layer | 1,500 | 0.658 | 0.522 | 0.651 | 0.640 | 0.250 | 0.757 | 0.50 |
| S1, the network, warm (a ridge's answers of 384 found) | 1,500 | 0.640 | 0.506 | 0.631 | 0.609 | 0.312 | 0.825 | 0.39 |
| S1, no hidden layer, taught and not trained | 0 | 0.582 | 0.498 | 0.584 | 0.549 | 0.183 | 0.706 | 0.42 |
| S1, the network taught the 384 by heart (§6.1), not trained | 0 | 0.550 | 0.499 | 0.553 | 0.539 | 0.067 | 0.571 | 0.75 |

The first row is from its run's log and is not in the record: that run was stopped at its scoring by a second
encoder so another session's runs could have the GPU (§8), before the record was written. It was not run again;
the next stage's trainings are from S3 and are recorded.

- **The answer to the user's question: OpenPOM's embedding maps to the bands, but the description's vector maps
  better where a smell has one** (0.69 against 0.78; half the steps explain a part of that, not measured apart).
  Where a smell has only its structure the two are level (0.67 from S1's own reading, 0.64 from S3's): the
  embedding is the better place to stand only for a compound nobody has described.
- **The colours carry nearly all of it; the knobs almost nothing** (shape alone 0.51 to 0.54 beside colour alone
  0.63 to 0.76). The knobs hardly move between smells: a knob's spread over the held-out smells is 0.06 to 0.19 of
  its range, and the knobs a mapping gives go with the knobs found for the same smell's words at −0.3 to 0.4, no
  better than not at all. The contrast against other smells in the batch is won by colour first, and nothing in
  the loss asks for the shapes to differ as the smells do.
- **No hidden layer is close to the network** (0.66 against 0.69; told apart 0.76 against 0.82) **and uses more of
  the look's range** (0.50 against 0.35). With no hidden layer a mixture's parameters are the weighted mean of its
  parts' own, so the game would need no network at run time: worth its three points if the next stage's measures
  agree.
- **The warm start does not help** (0.64 against 0.69 cold at the same steps). What a point tells of the found
  parameters is too little (§6.1) for the teaching to be more than another start.
- A mapping only taught, never trained, says little (0.55 to 0.58): the end-to-end training is what makes the
  pictures say their words.

The sheets (in `build/smell/`, by the run's name): `_map` (the space as a map of the look), `_map_read` (the same
from the structure), `_walks` (walks between smells), `_smells` (the held-out smells drawn twice), `_codes`.

## 7. The bands over a whole screen

The user: "Are the bands flexible enough to be drawn over a full screen with a mask/channel for each of the
parameters depending on the airborne compounds in each area? ... Can the parameters change continuously through
space?" Three ways were drawn over a game screenshot (`make smell-procedural SCREEN="a,b,c"`):

| Way | What | Seen |
|---|---|---|
| Every knob by the point (`bands_at`) | The glyph's formula with each knob a field | A frequency or a turn that changes with the place shears the bands more the farther from the origin: far bands stretch and slide when a smell changes anywhere |
| **A field made for it** (`bands_field`) | Scale and teeth drawn at the two doublings about them and mixed; one direction for the whole screen; the screen in cells, each turned about its own middle by the curl there and by nothing at its edge | Bands stay where they are when a knob changes across the screen; a lattice of swirls for vanillin, zigzag for ammonia, a seamless blend between |
| A lattice of glyphs (`bands_stamps`) | The cursor's glyph stamped on a grid, each of its own smell | Reads as icons, not as air |

The user: "I like option 2 with the corrected continuous field! I think in general the full screen layer case
should have a maximum opacity of 0.5, and change between 0.0 and 0.5 with the smell intensity." So the layer's
opacity is the smell's intensity times a half (`procedural.MOST`), both colours at the layer's opacity.

Left for the game's stage (T-SMELL-8): the swirl cells form a visible grid (a jitter of their middles would hide
it); a layer at half opacity is faint over the pale wall (a rule for contrast against what is behind); the
direction is one for the screen.

## 8. A training in short holds

One training step is about a second (the look and its views on the processor, the encoder on the GPU), so 3,000
steps hold the GPU for fifty minutes, and another session's runs waited behind them. A training now takes a time
(`SPEND=` seconds): it stops there with what it has (the found parameters chunk by chunk in their store, the
training in a file beside the model: the mapping, the optimiser, the schedule, the dice, the step) and the same
command goes on from it. `MOST=` is the hold's own limit. A run that goes on is not, to the bit, what one unbroken
run gives (the views' noise is dealt by the process's own dice).

## 9. What follows

The user chose the bands (2026-12-20: "I really like these! I think this might be the winner!") and approved a
second plan for the track the same day. What it changes:

- **No gallery.** Stage 611 (the bands beside Stage 607's leaders) is dropped; the user reviews the lab's own table
  of looks instead.
- **A table, not a model, in the game**: every documented compound's smell row is made at build time (the lab's
  list first: the compounds the user named, the game's gases, the panel), looked up at run time, mixed by the fixed rule
  (`mixture.py`) into one blended look. A compound with no row takes its relatives' smell, altered as relatives'
  smells are seen to differ in the data. Adding a compound is one procedure with a gate that points at it.
- **Telling smells apart comes first**, reading the words from the picture second. This stage's finding that the
  knobs hardly move is the next stage's work: a term so that looks spread as smells do, the linear mapping against
  the network, and the two knobs a smell does not decide (§6.1) given to something else.
- Pleasantness as an icon in the look (a flower, a fly; its size the magnitude); the bands sliding slowly in their
  two directions; a room with no smell untouched to the bit; the strength shown normalised as the frame's
  brightness is.
- The measures this stage found wanting: `repeat_of` (the peak less the trough); the palette as a pair in either
  order as the study's own colour measure.
- Four of the first studies' records (`experience_cut8`, `experience_free`, `experience_free_edge0.01`,
  `experience_plain_cut4`) were made before the elements were read (§4) and do not have that reading; they were not
  made again (the GPU was another session's), and nothing here rests on them.

## 10. Verification

- `make smell-check`: the pipeline's tests. New: a mask's boundary length on shapes whose length is known; the
  reward for coming again; the elements read from masks made to be one; each of the nine knobs does what it is
  named for; the swing's four forms; a fit and a `speak` on made-up encoders; the bands as a look; a field's bands
  stay where they are under a ramp of scale, where the plain formula's do not; found parameters have the lighter
  colour in front; a mapping with no hidden layer; a warm start nearer the found parameters than a cold one; the
  found parameters kept by name and taught again without finding; a training stopped at its time goes on from its
  step; what a point tells of found parameters is the planted part and under its ceiling.
- `SKIP_GODOT=1 make gate`: the game untouched.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | Pictures by gradient: free and as a mask; the first study (things) and its correction | done |
| 2 | The band limit, the price on the boundary, the reward for coming again; the elements | done |
| 3 | The bands: nine knobs, fitted and asked for the words | done |
| 4 | The mapping to the bands: the spaces, the linear one, the warm start | done |
| 5 | The bands over a screen | done |
| 6 | Documents, gate, sign-off | signed off by the inbox, on the user's behalf (2026-12-20; inbox request 58) |
