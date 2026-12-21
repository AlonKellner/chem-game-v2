# TDD 683: what shows least of a line of sight gives way (Stage 683)

Main's verification failed `lab_tests.ghost.1` (Stage 77's: the freezing point's ice bath, salt poured and stirred, its
pile lowered slowly). It passes at Stage 591's parent and fails at its merge: 421 of the band's 2,880 pixels visibly
apart from the truth. The inbox: fix it before Stage 670's records, the cause before the fix.

**Status: in work.**

| Phase | What | Status |
|---|---|---|
| 683.1 | The cause | Done (§1) |
| 683.2 | What shows least gives way, and fades before it does (the pass's walk, a pixel's own layers) | Done (§2) |
| 683.3 | Tests | Done (§3) |
| 683.4 | Its cost | In work (§4) |

## 1. The cause

**Not a picture left behind.** A renderer made new for the same scene is as far off (410 pixels against 421), one in full
precision too (412): the pass draws the scene wrong where the truth, which has no such limit, draws it right.

A line of sight keeps four things, the nearest first (§12.3), since Stage 29. In rows 415 to 423 of the screen a line
crosses four coats on the bath's glass before the bath itself, so the bath, its ice and its salt had no place left, and
the wall showed through. Above and below that band it crosses three.

| row | the four kept, with the share of the line each covers |
|---|---|
| 412 (right) | 0.0003, 0.0005, 0.092, the bath |
| 416 (wrong) | 0.000003, 0.0007, 0.0026, 0.078 |
| 423 (wrong) | 0.000002, 0.0013, 0.032, 0.0023 |
| 426 (right) | 0.0023, 0.013, the bath |

(Read at the pixel's middle. The coats, from the eye: frost inside and outside, dew inside and outside.) Stage 591 draws
a deposit height by height at 32 knots of the wall, where before each lay on whole rings; that more coats now overlap
at one height is inferred from that, and from the failure's start at its merge. Not compared coat by coat with its parent.

**The user saw it.** At Stage 661's look: "a strange transparent band going through the ice pile" as the freezing point
starts. Pack (Stage 669's session) found the same band in its own picture of the bath at the experiment's start: the
wall straight through between sharp edges, nothing of the pile in it, a mark of the glass missing there too.

## 2. What gives way

- **The least seen.** Each kept thing says what it shows: a print its share of the line there, times what is open past
  the things before it; anything else more than any print. Where a fifth comes, the least of the four gives way to it, or
  the fifth does if it shows no more. A vessel is never given up for a coat, nor anything for what stands behind an
  opaque thing.
- **It fades first.** By that alone two coats that show as much are swapped, and they need not look alike: in the new
  test a dark coat traded with a white one at a share of 0.012 moved the picture by 0.011 of the room's light at once. So
  a kept print is drawn by `clamp(shown / gone - 1, 0, 1)`, `gone` the most that any print which gave way showed: nothing
  at the swap, whole from twice it. It costs the picture those two shares at most, near a tie.
- **Where:** along the ray's own walk, forward and turned back (`ray_met`), and among the things over the pixel
  (`path_of`). In a mirror's or a branch's ray the least gives way too, without the fade: what it brings is a small share.
- **A line of four things or fewer is as it was.** A ray whose fifth gave way says so in its route, so a beam's rays
  agree on what they kept.

**Not done:** more than four places. A pixel's kept beams, its layers and its records on the GPU are laid out by four.

## 3. Tests

- `lab_tests.ghost.1`, as it was written: 0 of 2,880 pixels visibly apart (421 before), the worst 3.8 (8 is visible).
- **New**, "ghost: of five coats on a vessel's glass the one that shows least gives way ...": a beaker of mercury with
  five films on it, one grown from a share of 0.00001 to 0.13, past the others.
  - The beaker is met at every step, whatever lies on it.
  - The picture stays within half of what is visible of the truth, which draws all five.
  - No jump: about the share where the grown coat trades places with one of another colour, a step moves the
    picture by at most 0.0025 of the room's light more or less than it moves the truth, and one a quarter as long by at
    most 0.0008 (0.00018 in steps finer still, measured once): it goes to nothing with the step. Without the fade it was
    0.011, a jump.
  - A renderer that kept its pixels from frame to frame as the coat grew agrees with one made new (0.46 apart on the
    eye metric): none stays given way.

## 4. What it costs

@@COST@@

## 5. Open

- **Five things that all show much** (several thick coats at one height, or five vessels in a row): the least of them is
  still not drawn, and a print near it is drawn faint. No experiment is known to do it; not searched for.
