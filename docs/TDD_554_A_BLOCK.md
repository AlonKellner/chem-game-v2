# TDD 554: what freezes solid is a block (Stage 554)

T-LIQ-21 (`docs/roadmap/ROADMAP.md`), the user's, 2026-12-16; GAME_SPEC §11. It follows Stage 532, which made every liquid
freeze, and Stages 500, 509, 513 and 522, which gave each deposit a packing and sizes of its own.

**In short:** every solid lies as a heap, half of it gaps. So 10 mL of liquid stands 18 mL tall once it has frozen, as
loose grains that can be poured. What freezes should fill the gaps it freezes in, end as tall as its solid is, and stay
put when its vessel is tipped.

## 1. The law

**What grows in a bed's pores fills them.** A solid that comes out of the liquid it lies in (frozen or crystallized)
falls as a heap while there is liquid over the bed. Once the bed reaches the liquid's surface there is nowhere higher to
grow: what comes out after that goes into the pores. The bed's bulk stays, and the share of it that is solid rises.

| As 10 mL freezes | Bed's bulk | Solid share |
|---|---|---|
| A quarter frozen | 5 mL, liquid over it | 0.5 |
| Half frozen | 10 mL, up to the surface | 0.5 |
| Three quarters | 10 mL | 0.75 |
| All of it | 10 mL | 1 |

(Leaving out that the solid takes a little less or more room than its liquid.)

- **One law, not freezing's own.** A salt boiled down to dryness follows it too. It moves little there: the last of a
  saturated brine adds some 0.04 to the share.
- **What is tipped in or rains down is a heap,** as now. Only what grew where it lies fills pores.
- **It stays.** Liquid drained off leaves the share as it was. What melts or dissolves takes its part of the bulk with it.
- **Floating too.** Ice grows from the surface down, and by the same law. Once it is a block it is held by its glass, and
  floats no more: a tube of salt water, brine left in its ice, slumped level when tipped until it was.

**When it is a block.** Loose grains fill at most 0.63 of their room: the lab's own packed bed, 0.37 of it pores
(`data/flocs.json`, GAME_SPEC §11; Scott and Kilgour 1969 measured 0.6366 for spheres shaken down, which agrees). Over
that, they can only have grown into one another. So a bed over 0.63 is a block: it neither pours nor slumps. It is the
number the lab already has, and no species is named.

**Told from what is tipped in** by the step's own record of what each reaction did (`StepFlows::extent`): what a reaction
took out of a liquid grew there, and whatever else arrived did not. No pour, tip or drop needs a hook of its own.

## 2. Scope

**In:**

1. The share's law, for what lies on the floor and for what floats, carried from one to the other.
2. A block does not pour and no stirrer lifts it. Liquid over it pours as over any bed.
3. Its height and look: as tall as its solid, level, and white. (First built clear, as it has no pores left. But floating
   ice is drawn white and so is a tipped bed, so a tube turned from white to clear as its last water froze, and white again
   when tipped. A tube frozen fast is white: its water's air is shut in between its grains.)
4. Heat through it: a bed's conductivity is taken at a heap's half today. It is read at the bed's own share.
5. Tipped, a block is drawn as it froze, turned with its vessel.

**Out:**

- A block sliding or falling out of its vessel, and breaking up.
- Glass cracked by ice, and a tube or a pipe stopped by it.
- A lump set out whole (an ice cube, a metal): as now.

## 3. The risks, looked at first

- **About thirty places take a heap's half as the most a bed can be.** Most scale a bulk by the share and only clamp it at
  a half. Each is read, and either lifted or left with its reason here.
- **The tipped picture (2.5)** may need a second plane in the per-pixel source, beside the liquid's. If that costs GPU time
  in pictures without a block, it is left out and said so to the user first.
- **Heat (2.4)** may move the freezing experiments' readings. Any reading beyond its instrument's resolution is shown to
  the user before its record is made again.

## 4. Tests

- 10 mL frozen in a tube stands as tall as its solid; cyclohexane (sinks) and water (floats). Water ends at a share of
  1.00, cyclohexane at 0.97: it shrinks by a twentieth as it freezes, and the gaps that leaves stay in it.
- The bed's bulk never jumps from one step to the next, freezing or melting, at short and long steps alike.
- The same solids tipped in stand as a heap and pour. A block tipped to the full pours nothing, and its liquid does.
- Saved half frozen and loaded, it goes on as it would have.
- A property over every deposit: its share is over nought and no more than one, and over a heap's half only where it grew.

## 5. Phases

| Phase | What | State |
|---|---|---|
| A | Scope | done |
| B | The law, its source, the saved state | done: `follow_grown`, `came_out_m3`, `Item::grown`, `grown_m3` |
| C | Pouring and stirring | done: `by_hand`, `settle`, `floored_of` |
| D | The picture: height, look, tipped | done: a block's top is read up its vessel's own frame (`lie[19]` = 2), in the per-pixel source and the reference; 378 pixels of a tipped tube, none visibly off the 3D truth |
| E | Heat through a bed at its own share | done: `bed_conductivity` runs on to a porosity of 0 (the solid's own), and through the place where its terms cancel |
| F | Records, documents, the look | records and documents done; the user's look |

## 6. What was found on the way

- **A speck in the pores moved ice by 10 mg.** In most experiments a solid comes and goes by a hair, so its share ends at
  0.5000001 to 0.5001, and never creeps on. In the heating curve 0.000007 of share set the bed's heat on other steps: 10 mg of 95 g of
  ice, as much as the balance reads. The walls now read the share to a thousandth, as they read all else on a grid.
- **What moves.** No reading beyond its instrument's resolution, in any experiment. The most is the alum's ice bath, 7 mg of
  37 g of ice (0.75 of the resolution); all others under a tenth. Digests move where a bed took anything into its pores.
- **A jump in the picture, none in the lab.** As salt water's ice came to be a block, its drawn top fell 1.6 mm in a frame
  (the smoothness walk, SM1): floating ice is drawn up to its liquid's rim against the glass, a bed to its own top. All the
  liquid is in the block's pores by then, so the rim now goes as they fill: 0.08 mm.
- **The first ice afloat was drawn a centimetre thick.** Main's own (Stages 264 and 485): in a bath whose stirring has just
  ended, the first speck of ice to lift off the pile lies between two levels 0.05 mL apart. They were found as if the surface
  were flat while the surface was drawn round its vortex, so the speck filled the space between: 4.7 on the eye metric in one
  frame, at 614 s of the freezing-point experiment. Both are now found with the vortex in the surface. The experiment's walk
  gives the rows main's record has, and no other.
- **The cost.** Pictures without a block are the same bits (228 marks of 13 plays) for 0.02 % more work, and the same time
  on the GPU (`data/plays/cost.json`, turn about).

## 7. Open

- A block melts through its whole, not from its faces in.
- A tip from the panel still takes solid out of a block, as a spatula would.
