# Stage 1296: the flames walk after 1195 and 1222; each metal's free atoms

Main's full run on 5fe189cf4 (run 51700853492, job 159824498363) failed `lab_tests.flames.1`. The walk through the
flames experiment (`native/tests/game/test_flames.cpp`) read calcium as "peak 766; lines 423, 766" and stopped at "Cu's
band in the notebook", where the viewer listed no lines. That was after Stage 1195 (`docs/TDD_1195_FLAME_COLOURS.md`:
bands drawn as their measured spectra, resonance lines taken back by their own atoms). Stage 1222
(`docs/TDD_1222_FLAME_SHAPE.md`: a line's light is Planck's law times its equivalent width, its depth taken from a
photometer's feed) then landed. On main with it the walk read calcium 766, strontium 689, barium 728 and copper 554.
1222 took every metal's atoms as all free and neutral; this stage gives each metal its measured free-atom fraction.

## 1. Each metal's free atoms (GAME_SPEC §12.5; `data/flame.json` "model" "free_atoms"; `lab::flame::free_fraction`)

Of a metal's atoms in the flame, only those free and neutral (beta) emit and take back its lines. The rest sit in its
molecules (MOH, MO, MCl) or are ions, and the molecules' bands keep their Stage 1195 share. One law serves every
element: beta multiplies both a line's depth and its atoms' emission. Sodium, the unit, has its own beta too.

| Metal | beta | Source (how read) |
|---|---|---|
| Na | 0.98 | Halls, Spectrochim. Acta B 32 (1977) 397, air-acetylene: **abstract only** |
| K | 0.85 | Halls 1977: **abstract only** (includes its ionisation) |
| Li | 0.26 | Halls 1977: **abstract only** |
| Cu | 1 | de Galan and Winefordner, JQSRT 7 (1967) 251: completely atomised, their reference element: **abstract only** |
| Ba | 0.0035 | Saturday and Hieftje, Anal. Chem. 52 (1980) 786, air-acetylene: **its report's abstract only** (DTIC ADA066153, which refused this machine) |
| Ca | 0.073 | Saturday and Hieftje's helium-oxygen-acetylene figures, 0.22 and 0.15 (Verma 2006, NASA NTRS 20060046631, Table 4: **full text**). Their mean is scaled to air-acetylene by barium's two figures (0.0035 / 0.0089, the 0.0089 **abstract only**) |
| Sr | 0.073 | none read: taken as calcium's (`data/simplifications.json` `flame_free_atoms`) |

Not read (paywalled): de Galan and Winefordner's table, de Galan and Samaey 1970, and Alkemade et al.'s *Metal Vapours
in Flames*. The bench's 2200 K methane flame is taken as air-acetylene's (some 2500 K). A cooler flame frees fewer of
the alkaline earths' atoms: Verma's Table 6 (CEA) puts calcium's beta ten times lower at 2000 K than at 2400 K, so
calcium's, strontium's and barium's lines may still be some times too bright here.

A fault fixed on the way: a line's share in `parts()` lacked beta while the element's total had it, so the lines got
brighter (calcium's 423 went to 512). Both carry beta now.

## 2. The figures (glow at 2200 K, a 1 umol drop: a 10 uL loop of 0.1 M; GitHub's runners)

| Flame | 1222 (all free): peak, lines | 1296 (beta): peak, lines |
|---|---|---|
| Na | 589 (4664) | 589 (4618) |
| K | 770 (17 900); 766 | 770 (16 500); 766 |
| Li | 671 (8211) | 671 (4213) |
| Ca, its chloride | **423** (137.5, its atoms); 423, 657 | **625** (116.8, CaOH); 423 (0.32 of the peak) |
| Sr, its chloride | **689** (Sr's intercombination line) | **682** (1068, SrOH); 461 |
| Ba, its chloride | **728** (an atomic line) | **514** (788, BaCl on BaOH); 554, 650, 706, 728, 745, 767 |
| Cu (sulfate) | 546 (42.3), no lines | 546 (41.9), no lines |

Copper is bands alone, which is right by the cited spectra. Its resonance lines (324.7 and 327.4 nm) lie under the
viewer's 380 nm, and its visible lines at 2200 K are about 2.9e-6 of sodium's thin light per mole. The walk now holds
copper's peak at 546 and checks that no line is listed.

## 3. Calcium's 766: potassium left over, the lesson's clean flame too lax for the viewer

The step before calcium waited until the flame held under 0.005 umol, which the eye calls clean. Potassium's thin
lines, nothing taken back at that amount, outshine any band. Per mole, thin potassium gives about 6.6e11 at its 766
nanometre, about 3 000 times calcium's band peak (117 per umol). At 0.005 umol potassium's 766 gives 1411; calcium's
peak is 117.

The lab is right: a loop held in a flame keeps giving potassium's line to an instrument long after the eye sees
nothing. The lesson's clean flame was clean to the eye only, while the next step reads the viewer. A real flame test
cleans the loop between salts and leaves the flame to clear. The lesson now clears to the threshold the physics needs:
under **2e-5 umol**. That keeps potassium's residue, the brightest per mole, under a third of copper's peak (copper is
the faintest of the seven, 41.9). At that amount potassium's 766 gives about 13: a tenth of calcium's peak, still
listed, as calcium's step says ("a faint line at 766 nm may linger").

Cost: each of the nine clears takes some 33 s instead of 16 s (ln 50 000 against ln 200 of the 3 s fade), about 2.5
min of the lab's clock a run; times in Records.

## 4. The lesson (`data/tutorials/flames.json`)

- Every "The flame clears": its check is now under 2e-5 umol (was 0.005) and its text reads "Wait until the flame is
  clean again, to the viewer as well as to your eye". The first one says why (the viewer still finds potassium's line
  from a hundred-thousandth of a drop; some half a minute), and its check is named "the flame clean, to the viewer too".
- Barium: the notebook step asked for the viewer's peak as "barium's own atomic line". The peak is its green bands'
  (BaCl's 514 on BaOH's 513), so the step now asks for that. It says the 554 among its lines is barium's own, sharp
  but fainter (few of its atoms are free; most sit in the molecules that make the green), and its play writes 514 (was
  554). Barium's why names barium chloride's bands at 514 and 524.
- Copper: its step says the viewer lists no sharp lines at all, and its why says its atoms' lines are too faint to show.

Still true: sodium 589, lithium 671, potassium 766 (the report's), calcium 625 (its play's figure; "its own atomic line
at 423 nm is weak"), strontium 682 (the report's "bands at 606 and 682"), copper 546 (the report's "brightest at 546").
Left as it was, and not 1222's doing: the mixture's and the unknowns' texts name potassium's "766 and 770". The viewer
lists only 766, because 770's nanometre is not three times 767's, where half of 766's light falls.

## 5. Every salt against its limits (`test_flame_colours.cpp`, `test_flame_names.cpp`, `test_flame_brightness.cpp`)

1195's colour limits and 1222's brightness limits are kept. All pass with beta: each salt's light within 0.02 and its
drawn colour within 0.03, and the names hold.

Sodium's light at a drop moves from 7.691 to 7.620 W/m²/sr (0.98 of its atoms free): `test_flame.cpp`'s figure is
updated, the by-hand check (`test_flame_brightness.cpp`, the depth times beta) agrees.

**Known wrong, awaiting the user** (limits kept, warned): `test_flame.cpp`'s "no grain" limits. Potassium's grain
moves from 1.49 to **1.60** (limit 1.5) and sodium's to **4.54** (limit 4.5). Both stood close to their limits after
1222. The cut that removed potassium's speckle (a line cut wherever the eye takes 1/1000 of its colour) already reads
the shares after beta, and beta changes none of what passes it (GitHub's runners, at the test's first, sixth and
last load). Potassium's eight lines stand at 0.010 to 0.37 of what the eye sees, all over the 1/1000, and are cut into
the twelve pairs the cap allows. Sodium's D lines are cut, and its next lines stand at 1e-5, far under the cut, as they
did. The grain grows because each line is less taken back (fewer free atoms, so a thinner line and a brighter one at the
same load), not because a line is left to the points. The same rule cannot bring them back without a new knob (a
thirteenth pair, or a finer cut), so both stay for the user. Tried on this machine (the test's own frames, 1.3 s a run): the cut at
1e-7, 1e-3 or 1e-2 of what the eye sees leaves potassium at 1.598 and sodium at 4.54 to 4.57; no cut at all, 237 and
37. A thirteenth pair has no line to take: every one of potassium's lines lies within its twelve, and the pass's 24
cuts (`MAX_CUTS`) are all used. The glow scaled by 0.9, 1.0, 1.1, 1.2 and 1.5 gives potassium 1.35, 1.60, 1.48, 1.67
and 2.06, and sodium 4.54, 4.54, 4.57, 4.71 and 4.70. The grain is the pass's per-pixel points as each step's load
fades, so it is not monotonic in the light. The limits sit at its scatter (all atoms free: 1.49 and 4.34), and a fix
belongs to the pass, not to the flame.

## 6. Not done

- **A dip replacing the loop's load** (option B): dipping the loop in the next solution would dissolve the last salt's
  crust, and only drop/volume (some 3e-4) of it would come back. That is a separate realism item, not built.
- Beta at the bench's own temperature (a cooler flame frees fewer alkaline-earth atoms) and strontium's own figure.

## Tests

| Test | Holds |
|---|---|
| `test_flames.cpp` experiment flames: followed with its own gestures, strict, ... (Stage 90) | also: each band's peak is the step's figure to within a nanometre (625, 682, 514, 546); copper's flame lists no lines |
| `test_flame_brightness.cpp` measured: each metal's free-atom fraction is its measured one in an air-acetylene flame, an alkaline earth measured only in a hotter flame scaled by barium's two (Stage 1296) | the table above |
| `test_flame_brightness.cpp` measured: a loop carries 10 uL ... (Stage 1222) | potassium's depth by hand, times its 0.85 |
| `test_flame.cpp` its glow keeps each line's light ... (Stage 82) | sodium's 7.620 |

## Records

- `bench/verify/flames.jsonl`, `flames.readings.jsonl`: made again on GitHub's runners (run 51724528097). The walk
  ends at step 17 659 (13 571 before, 9 843 at 1195), the clears taking longer. 3390 readings moved; those beyond their
  resolution are the beakers' pH (at most 5.531 to 5.499, 3.22 resolutions) and conductivity: carbon dioxide taken
  up from the air over the longer run. Everything else is within its resolution. Listed for the user (`make
  approvals`).
- `bench/verify/qualitative.jsonl`: its flame test's digest moved (each metal's free atoms change the flame's light);
  no reading moved.
- `data/times.json`: flames' times made again: about 20 minutes (450 s on the screen, 761 s reading), 19 before.
- `data/pace.json`: flames held: its instructions 1.032 of its record (`make pace-hold LOCAL=only REASON='records' ONLY=flames`), within its limit, the record kept.
