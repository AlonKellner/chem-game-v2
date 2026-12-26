# TDD 1464: A stir near the brim (Stage 1464)

GAME_SPEC §6 (Blending, Stage 697; the turning, Stages 32, 36, 213). Asked by the user of puzzle 4 (no room for water),
passed on by Puzzle and Chem, 2026-12-25; the design agreed with Chem, the group's lead, before it was written.

> "can we stir with a full cup? I think the stir should happen, but be constrained to some margin from the brim, so a cup
> almost fill could not get the full power of a stir. If the liquid is close to the brim, we should fallback into a gentle
> stir, which doesn't change the liquid surface gemoetry, just a slow introduction of turbulence into the liquid, like a
> stir bar which is not strong enouch to disturb the surface."

## Where it stands (2026-12-26, before the ask)

The first gate (4e3574517) failed on what was this stage's: puzzles 6, 51 and 54 and copper_cycle (a cup tipped to pour
counted as at its brim, its swirl spent at the floor's power: now only an upright cup), shaken.2 (the cap's cache made the
state depend on history: now saved with the brim), batch_settling's pace at 1.28 of its record (the cap's cost cut: eleven
halvings, the rim asked only where the depth law's does not keep it, asked again past a part in ten thousand), schema.4
(written again) and the screen's walk past its entry's fifteen minutes (split in two). sulfate's pace is main's (Stage
1538). The small run after (on 62e92a83f) passed the puzzles, copper_cycle's record (back within its resolution) and
batch_settling's pace; it failed shaken.2 again and the walk's emptying (a cup tipped to pour drew its vortex again at
once, body 25). Mended since, not yet run: a tipped cup at its lip draws no vortex over its margin but spends its swirl at
the full power; and the cap is worked out at the nearest ten-thousandth of the cup's capacity, a pure function of what it
holds. shaken.2's cause was another: a shaken cup near its brim saved its brim but not the swirl's signature (saved only
while it swirls), so a load worked the signature out again, and the brim with it, from the liquid as it then was: the
signature is now saved where the brim is near too (main passes shaken.2 alone; the two saves differed in the brim alone, a
second on). On 657c64a9b every test passes, the walks within their limit (328 and 412 s); the second gate failed on
batch_settling's pace alone, 1.25 of its record and margin (step 3, Until they are mixed; 0.05 G instructions). A likely
cost mended since, not run: the cap looked the glass's capacity up at every ask (a sum over its profile); it now steps by
its nominal volume and finds the glass only when it works the share out.

The third gate (9e67b08e9, run 51938566390): batch_settling's pace 1.25 again on the runners (0.993 of its limit by
`make pace-hold` here: its three 100 mL cylinders stand some 90 % full, so the cap is theirs), and the slow fill red again:
at 47 g, a pour's first frame, the drawn share 0.98 stands at the lip (depth 52.6 to 56.9 mm, rim 4.5 mm to the lip) with
"near" judged false (the still surface 21 mm under it). It passed on 62e92a83f; between the two: main merged (31ac48a0e),
the tipped-cup branch, the cap worked out at a ten-thousandth step, the swirl's signature saved, the nominal step. To find
next turn: which of them moved the share at 47 g, and why the whole vortex's rise did not judge it near. Owed before the ask, by name: the three puzzles, shaken.2, the two walks, copper_cycle's record (back within a
resolution, or traced gesture by gesture before any record is made) and batch_settling's pace counted; then one gate.

Both found (6294a9738). The 47 g fault was the nominal step (Chem's suspect): a "50 mL" beaker holds some 74 mL to its
brim, so the cap stepped by the wrong number near the lip; it steps again by the glass's capacity, worked out once and
kept beside the item (derived). A case of its own, 40 to 48 g every frame, fails on 9e67b08e9 and passes since. The
pace, counted in instructions by probes (timings misled): the cap is asked some 580 times a run and brim_of once a
cylinder as the stirring starts, 3.5 M instructions each, the dearest step's own. Each now looks once before its
halvings, at the halvings' next step over the share asked (the cap) or over the free vortex (the power): where that
keeps the depth law and the margin, the halvings would give it or more, so what is drawn and the power are theirs to
the bit, and they are not run; the cap's look is kept as a share known to fit (a derived flag: a load takes the saved
cap as one). batch_settling's dearest step: 1.047 of its record here, its merge base 1.041 (it was 1.244). A save
gains the brim and the swirl's signature where the brim is near; one made before, without them, opens and stirs on
(its own case).

Signed (inbox request 1665), then taken out of its train (17648f0c7, run 51958814414) by Watch's word: pour.4, a stirred
beaker tipped to its lip by hand, ran 8.451364 g of copper oxide where its liquid's share brings at most 8.450970. The
pour's slice is read of the contents laid out with the vortex, and that read the capped vortex: a cup tipped to its lip is
near its brim, so its vortex came out capped to nought and the slice off it. A cup tipped to its lip is not a cup stirred
full (Chem): the pour reads the vortex its turning makes (`free_vortex`), as on main, and the cap is the drawing's alone.
pour.4 holds it (it fails on the tip before, run 51962920762; pour.*, stir_near_brim 1 to 4 and 6 to 8 and shaken.2
pass since, run 51962923775). The one inconsistency left: a cup stirred gently because it stands near its brim, then
tipped, sheds its solids by the free vortex, as on main. Which reading takes which: the capped stir (the brim's power) is
what the stirrer spends, what mixes the column and holds its grains up, and the heat it gives; the free one is the
swirl's own energy and the vortex a pour reads; what is drawn is the free vortex under the cap.

## 1. Before

A stirred liquid's turning goes toward the bar's 0.01 W over 1.5 s, no more than the largest vortex its vessel holds (Stage
36, `swirl_most`); its vortex lifts the rim as it hangs. A cup with no room above its liquid had the full vortex all the
same, and its rim stood over the lip, where the pour's own logic spills it.

## 2. The rule

A bar turned slower makes its vortex's dip and its rim's rise shallower together, both as its speed squared (a free
surface's ω² r² / 2 g), and a turbulent stirrer gives as its speed cubed.

- **The depth.** Near the brim the vortex hangs no deeper than its free one does in the share of the room left (the
  still surface's distance under the lip less the margin) to the rise its free one makes (`contents::depth_share`, by
  halving the share). Where the free vortex's rim would stand over the lip, what is drawn is cut there (`lying` takes the
  brim when even the brim cannot hold it), so the ratio is the largest vortex's under the lip. Linear in the room, the
  drawn vortex shallows smoothly to the brim.
- **The rim.** And its rim stands no nearer the lip than one capillary length of its liquid (sqrt(σ / ρ g), 2.7 mm of
  water; `contents::rim_share`): the drawn vortex is a cone that widens as it deepens, and near its whole share the level
  it lifts runs up faster than its depth grows, past the law's line. The share drawn is the smaller of the two
  (`Lab::Impl::brim_cap`, at every picture as the cup fills, asked again past a part in ten thousand of what it
  holds, and saved).
- **The power.** The free power times (depth / free depth)^1.5 (`brim_power`): its heat in the liquid, its blend and what
  it holds up alike. Where the cap starts the two are the same.
- **The floor.** Never less than a vortex one capillary length deep would take, though its drawn dip may be shallower:
  depth and power no longer belong to one speed there. The game's choice, declared (§20): a bar that still mixes without
  disturbing its surface, the user's words. It is continuous where it takes over (a largest of two).
- **Near.** All of this is asked only where the whole vortex's rise comes within the margin (and a part in a hundred of
  the liquid's rise) of the lip: the drawn share can lead the free one's of the moment as a cup fills. Elsewhere the
  power's share is 1 and the cap the whole vortex. Worked out with `swirl_most` (as the liquid's volume changes by a part
  in two hundred, Stage 36's signature), and saved with it where the brim is near (`brim`, since 1464): a save resumes as
  the run went on.

### Two earlier versions, and why each failed

1. **The rim alone** (the design first agreed): the largest share whose rim keeps the margin, and the power as that share
   to the one and a half. Puzzle 4's cup A kept its rim 2.73 mm under the lip, but a 13 mm narrow vortex hung in it, and
   the user asked for a surface not disturbed. And capped by its rise (the drawn cone's rise as its share cubed), the
   depth went as the cube root of the room left: on the last 0.2 mL before the margin it fell from 9.5 mm to nought in a
   frame.
2. **The depth alone**: smooth to the brim, but where the free vortex's rim is cut at the lip its rise read too small, and
   near the whole share the drawn rise outran the law's line: the rim came within 1.7 mm of the lip, then to it. Hence the
   ratio from the largest vortex under the lip, the rim's own bound besides, and "near" judged by the whole vortex.

### A finding of its own (ledger C-23)

The stir drives the turning toward 0.01 W × 1.5 s = 0.015 J, more than any small cup's largest cone holds (W·depth/3: 12.6
mJ for 70 g in this beaker), so its free vortex is always the largest that fits: a cone the cup's width, its tip on the
floor, lifting the level by half the still depth (a cylinder's L = D / (1 − s³/3)). A 50 mL beaker over some 64 % full
has its drawn vortex standing at the lip on main today (cut there; no water is lost). Whether a 25 mm bar at 10 mW makes
a vortex that large is not sourced; a measured vortex depth against a bar's speed would settle it. Where this stage
softens the stir rests on it: a smaller true vortex would soften later than 64 %. Not mended here.

## 3. Blending at the floor

Puzzle 4's cup A (a 50 mL beaker 40.4 mm inside, 70 g of water some 5.5 cm deep, the bar 24 mm): the full stir blends
in 1.4 s; at the floor, by the same law, about 6.2 s (the power's ratio to the minus third, 4.5). That law,
Grenville and Nienow's turbulent one, holds above an impeller Reynolds number of ten thousand (Fořt and Jirout 2011,
p. 315, as they cite it); at the floor the bar turns at some 2.4 turns a second, a Reynolds number of about 1,400
(Chem's reckoning, its power number taken as 1). Below the law's range a weak stir blends too fast. A law for that flow was found late, and is
not used here: Grenville's transitional regression (his 1992 Cranfield thesis, not reached), as Yu sets it out (PhD
thesis, Loughborough 2023, §3.1.4.3, read in full; Grenville co-wrote the paper from it, Chem. Eng. Res. Des. 205, 2024):
Po^(1/3) Re = 183 / sqrt(Fo), Fo = μ θ95 / (ρ T²), ±17.4 %, for Po^(1/3) Re under 6440 (where it meets the turbulent
law; no lower bound is stated), from baffled tanks with H = T. Written in the power that goes into the liquid, the power number leaves it
(Stage 1505's TDD): for cup A at the floor some 24 s where the turbulent law gives 6, both with the liquid as deep as
the cup is wide (their ratio 6440 over the group, about 1,500): the floor's stir blends some four times slower than drawn. It would
move every weak stir and every landing's blend, so it is its own stage, proposed after this one. Declared in §20
(`stir_near_the_brim`), with the floor's power and the margin, the game's own.

## 4. Tests

`test_stir_near_brim.cpp`; limits set before the numbers were read. Two were set again, each time before its new numbers,
and the reasons are said here: the slow fill's first limit was on the vortex's share (0.05 a frame), which is of its
energy and goes to nought as the root of the room left while what is drawn goes as the room; it failed, and what is drawn
was held instead, then (Chem) SM1 over a pour at a person's pace became the check that counts, the depth and rim figures
said beside it. Cup A's first case assumed it stood at its brim; it stands 2.96 mm under the lip, so the flat case is a cup
filled to its true brim, and cup A is held to the user's words: nothing over the lip, its rim keeping the margin, its chalk
up in a minute.

1. **Cup A as set** (70 g of water over 1 g of chalk, 2.96 mm under the lip), stirred two minutes at frames of 1/60 s: no
   more than 0.05 g of its water gone (two minutes' evaporation is milligrams), its rim at least 2.5 mm under the lip, half
   its chalk up within 60 s.
2. **A cup at its true brim** (40 g, then 34.2 mL poured in), stirred a minute: nothing lost, its vortex's share under
   1e-3, its turning holding energy.
3. **A cup filled slowly while stirred** (40 g, stirred 10 s, then 0.2 mL at a time, a quarter second of frames after
   each, to 74 g): its vortex over half the largest with room, none at the brim, its rim's climb never past the margin
   (or the still surface, where that is over it), no pour's quarter second losing 0.01 g; the per-frame steps of its
   share, depth and rim said.
4. **On the screen, SM1** (the check that counts), two walks at a person's pace, each its own entry (the one walk over
   both ran past the gate's fifteen minutes): a cup of 64 g stirred by its control, filled from a jug held over it to 74
   g within a minute; and a cup at its brim (74 g) stirred, poured into the jug to 64 g within a minute. SM1 finds
   nothing, nothing over the lip, flat at the brim.
   One row is main's own and let pass: the jug's press let go over the cup, its stream's tail ends in the cup's picture
   at once some 0.35 s after (the walk's 6.01 s, the cup's tile, 3 tiles, body 1), the same row at the same moment on
   main's code (branch `stage-1464-before`, where the walk finds 45, this one among them). The jug also pours on some 6 g
   after the release, over the cup's brim to 80 g. Both are Screen's Stage 1534 (told 2026-12-26), which takes the
   exception out of this test when it lands.
5. **Puzzle 4 solved** with cup A stirred all along (its water poured off into B, the acid onto the chalk): both goals
   within the puzzle test's ten minutes.
6. **Said, not held**: a 50 mL beaker at 60, 75 and 90 % of its 74.5 mL, its blend time, vortex and rim.

| | cup A: rim climb | its chalk half up | true brim | fill: rim past the margin | SM1 found | puzzle 4 |
|---|---|---|---|---|---|---|
| main (branch `stage-1464-before`) | to the lip (2.96 mm) | 1.05 s | share 1 | to the lip | to be read | to be read |
| the rim cap (first version) | 0.23 mm (a 13 mm vortex) | 1.17 s | share 0 | none (a 9.5 mm drop in a frame) | not run | met |
| the depth cap, as built | 0.001 mm (share 0.045) | 4.55 s | share 0 | to be read | to be read | met, 1 s after the acid |

## 5. Records

To be read from the branch's gate.
