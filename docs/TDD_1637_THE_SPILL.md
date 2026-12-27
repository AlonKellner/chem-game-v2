# Stage 1637: an open vessel shaken by the key spills, instead of being refused

**THE SCOPE CHANGED DURING THE STAGE, and this is the first thing to read.** It was claimed, and
approved, as "a carried vessel spills what rides up its wall" (inbox q1774 option (A), the tilt law
alone; ordered by q1784). As it stands **a carry spills nothing**: only the shake key's own shake of an
open vessel does. The reason is measured and is in "What the gate found" below -- the screen has no
measure of an arm -- and T-SAFE-4's row stays open for the carry itself.

**Requirement:** R-SAFE-4 (T-SAFE-4), in part.

## The law

A hand that moves a vessel accelerates its liquid. The surface settles square to where gravity and
that acceleration stand together, so to the vessel it is tilted by

    tan(turn) = a / g

and what the vessel holds below its lip at that turn is `contents::held_at(vessel, turn, side)`. The
rest has nowhere to be.

That is the whole of it. **Nothing in this stage carries liquid anywhere**: it says only that the
vessel holds less, and the lab's settled paths do the rest.

## What it reuses, and why it would have been wrong to build

| what | where it already was | what I nearly wrote instead |
|---|---|---|
| the retained volume at a tilt | `contents::held_at` (Stage 33, what a pour asks) | `r * tan(turn)` against the freeboard |
| the excess leaving over the lip | the kernel's `overflow()` (`sim.cpp:2757`) | a path of my own |
| it running down the outside | the vessel's coat, `follow_coats` (Stage 264) | - |
| it reaching the floor | `puddle_at` (Stage 265) | a puddle call of my own |
| "the vessel holds less" | the kernel's `swell`, whose own words are "its liquid holds that much less under its volume and its brim" | a new field in the kernel |
| a second contributor to a vessel's swell | `lab_bump.cpp:99` already does it, with `max` | a first one |

**The approved design said `r * tan(turn)` against the freeboard, and I did not build that.** It is an
approximation of what `held_at` answers exactly, on the vessel's real shape rather than a cylinder's,
and a second approximation of a settled function is the special case the standing rule forbids. The
departure is the same law, computed exactly. It is declared in the ask rather than slipped in.

## A refusal made good on, rather than deleted

`shake` refused an open vessel: **"\<id\> is open: shaken, it would spill; a stopper in its mouth
first"** (Stage 560). That refusal existed BECAUSE nothing modelled the spill, and it promised
exactly what this stage builds. So the stage retires it by keeping its promise.

One measurement of the hand's motion, two consequences:

- **shut**: the motion is lost in the liquid at each stroke's ends and stirs it (Stage 560, unchanged)
- **open**: it tilts the surface, and what rides over the lip is lost (this stage)

**Both paths, not one.** Pressing `s` on an open vessel also said "a stopper in its mouth first". One
motion cannot be a refusal by key and a spill by hand without being precisely the special case the
rules forbid, so the key spills it too.

**Stage 560's own tests change, deliberately**: two of them asserted that refusal, one on the command
and one on the key press. Both now assert that the command is taken and that nothing is said about
stoppers. A test another stage wrote now says the opposite of what it said. That is the point of the
stage, and it is named in the ask.

## What the UI measures

It already kept the hand's positions over the last 0.6 s (`Shaking::seen`, {t, x cm, y cm}) and made
an rms speed and a stroke rate from them. It now also makes the **rms acceleration** over the same
window, from the second difference of those same positions, and tells the lab through the `shake`
command it was already sending. No new command, no new input, no new history.

## The bound, written before the numbers

`m_s2` is bounded 0 to 20 m/s^2 in the command's schema -- about 2 g, past anything a hand does to a
full beaker -- and that bound was written before any number came back from the UI.

A key shake then turned out to want more: at `KEY_M_S` reversing `KEY_PER_S` times a second the
acceleration is `2 pi f v`, about 4 g. **The bound was not raised to fit it.** Widening a limit after
seeing a number is loosening it, so the key's 4 g is cut to the bound instead. The cut costs nothing:
past about 1 g an open vessel's surface already stands past its lip and it empties whatever the
number, so 2 g and 4 g agree where it matters. If that reasoning is wrong, the mend is a stage that
widens the bound on purpose, not a quiet edit here.

## What the tests prove, and what they do not

**The law against itself, with nothing fitted.** A brim-full 50 mL beaker carried at 1 m/s^2 should
hold `held_at(0) - held_at(turn)` = 3.0691 cm^3 less. It loses 3.0712 mL -- 0.07 % apart.

**The law against a closed form, which holds `held_at` itself to account.** A brim-full cylinder
turned by `turn` keeps what lies under the plane through its low rim point; across the disc that
plane falls from nothing at the low rim to `2 r tan(turn)` at the high one, so its mean depth under
the brim is `r tan(turn)`, at the centre, and the loss is `pi r^3 tan(turn)`. For the 250 mL beaker
that is 16.08 cm^3 against `held_at`'s 14.59 -- a tenth apart, which is its lip and its spout, a
beaker being no true cylinder.

**A carry is not a leak.** Carried, it loses 1.54 mL a second; set down, 0.0011.

**The freeboard takes a gentle carry.** The same beaker half full loses nothing at the same carry.

**GLOBAL CONSERVATION IS NOT RE-PROVED HERE, and the test says so in as many words.** This bench
holds warm water, which goes on evaporating into the air for as long as the test runs, so what
leaves the vessels is always a little more than what reaches the floor (3.120 against 3.073 mL over
50 s). I first wrote the check as a conservation check, watched it fail by 1.5 %, and chased the gap
rather than widening the tolerance: 0.071 mL of it was liquid still in the coat, in transit down the
outside, and the rest was evaporation. That the brim's own path loses nothing is **Stage 264's**
test, and this stage does not pretend to prove it again.

## What is left out, named

- **The harm a spill does is not in this stage** (inbox q1784). The GHS gives the threshold -- a
  mixture of pH 2 or less, or 11.5 or more, is corrosive -- but no rate at all: its corrosion is
  "irreversible damage ... following the application of a test substance for up to 4 hours", and 2a's
  carry is twelve seconds. A rate invented here would be a number nobody measured, so it waits for
  the inbox's answer rather than being chosen to make a puzzle fail.
- **The stirring of an open vessel.** Shaken open, it spills; the stirring Stage 560 measured is
  still only a shut vessel's. An open vessel shaken hard empties before the question arises.
- **No slosh.** The surface settles at its tilt at once, with no wave running back and forth. A
  carried vessel's liquid really does slosh, and a slosh can throw liquid out of a vessel that the
  steady tilt would have held.
- **The tilt is the hand's acceleration alone.** A vessel tipped by a clumsy grip, or knocked, or
  dropped, is not this stage: q1774 put dropping (B) and tipping over nothing (C) on the roadmap.

## What the gate found, and what this stage no longer claims

The branch's gate failed on `verify_golden.oil_and_water`, and twice I said why without measuring it.
Both answers were wrong, and the record of them belongs here.

**First I said main had moved the golden past this branch's base.** CI's own line said otherwise in the
same breath -- "golden oil_and_water: the same, digest for digest" -- and the failure was the
**person-paced** pass, which had been failing since the first gate. The merge of main was still owed;
it was not the cause, and the commit message that said it was is corrected by this one.

**Then I said the carry spilt the oil on the way.** Measured through the Ui, frame by frame: 40.03032 mL
before the drag, 40.03033 mL after, the beaker on its square. A drag loses nothing. Watch guessed the
same thing, and the measurement answered us both.

**What it actually was**, by bisection -- main's own `ui_shake.cpp` with all the rest of the stage in
place passes the person run, "ok, 10 gestures" against "failed, 3 gestures" -- and then by watching the
commands the failing run sends:

```
carry_give: {"do":"shake","m_s2":7.39,"vessel":"oil"} -> ok
carry_give: {"do":"shake","m_s2":20.0,"vessel":"oil"} -> ok
carry_give: {"do":"shake","m_s2":0.0,"vessel":"oil"}  -> ok
carry_give: {"do":"shake","m_s2":20.0,"vessel":"oil"} -> ok
```

**20 m/s² is the bound, and an ordinary drag reaches it again and again**, flickering to nothing
between. The pointer leaves one place and arrives at another with nothing in between; an arm cannot.
**No bound on that number mends it** -- a one-frame jump saturates whatever bound it is given -- so a
bound chosen to let a drag survive would be a bound chosen to make a test pass. It is the input that is
wrong, not its size.

### And what it broke was the CLOCK, not the liquid

I first wrote here that 2 g tilts the surface 63° and empties the beaker, so the step could never be
met. **That was invented, and Watch asked how it fitted the drag tests that lost nothing.** It does not.
Put back behind a switch, with the volume printed on every telling:

```
carry: m_s2 20.00, oil holds 40.0303 mL, step 0, paused 0
carry: m_s2 20.00, oil holds 40.0303 mL, step 0, paused 0      (285 of them)
```

**The oil is never lost** -- 40 mL sits low in that beaker, and a swell that cuts the capacity spills
nothing while the liquid still fits under the lip. That is why both drag tests lost nothing too: the two
measurements never disagreed, only my story about them.

The step stays at 0 through all 285 tellings, with nothing paused, and **I wrote here that this proved a
command every frame leaves the lab no frame to finish a step in. It proves no such thing, and Watch said
so before it could go any further.** A lesson's clock also stands BY DESIGN while a step waits for its
gesture (`Ui::clock_held()`, apart from `paused()`), and that hold alone gives the same two numbers. My
line printed `paused` and never `clock_held`, so it cannot tell the two apart. That is the third time in
this stage I have offered a mechanism I had not measured.

**So I took the reading Watch asked for, and there is NO SUCH HAZARD.** On a bench with no lesson at all,
sixty accepted commands over sixty frames took the clock from step 70 to step 130, `clock_held` false
throughout -- the same sixty steps the bench takes when nothing is asked of it (10 → 70). A command every
frame does not stop the clock. The case is in `test_spill.cpp` and stays there, because the claim is the
kind that gets believed: it sounded like a mechanism and it was a coincidence of two numbers.

### What is measured, and where it stops

- The pointer gives an ordinary drag the whole 20 m/s² bound, flickering to nothing between.
- The oil **never leaves its beaker**: 40.0303 mL through all 285 tellings. Step 1's check asks for 25 g
  of dodecane in the blue beaker, so **the pour never happens** -- the gestures are made and nothing is
  poured.
- With the per-frame telling out, the run passes; with it in, it fails.

**Why the pour does not happen is not established.** The telling called `refresh()` on nearly every frame,
which rebuilds the screen the run's next click reads, and that is the obvious suspect -- and it is a
suspect, not a finding, and I have not tested it. It needs no answer here: the telling is gone.

**The decision never rested on the mechanism.** A cursor jump read as 2 g is the wrong input whatever it
goes on to break, and that is measured.

So the pointer-derived carry is **out of this stage**, and the hand tells the lab nothing about a carry,
exactly as before. Two things were tried against the failure and withdrawn when they did not mend it:
telling the lab outside `act()` (right in itself, by Stage 1559's rule that "a hand is no gesture of its
own", and kept), and a guard against a pour's own tilt (a guess, taken out -- a guard that mends nothing
has no business in the code).

### What the stage keeps

The law, the command, and **the key**. In main the refusal "shaken, it would spill; a stopper in its
mouth first" could be reached only from `shake_key`: a hand's drag never sent a shake for an open
vessel at all. So the promise Stage 560 could not keep is kept exactly where it was made, and the
experiment the gate stopped on is untouched by this stage.

### What is owed, and to whom

**A carried vessel needs an arm of its own**: its own speed and acceleration, the cursor pulling it
rather than placing it, so that what the screen reports is a motion an arm could make. That is a stage
with a look to approve -- every drag in the game would follow differently -- so it is the inbox's to
weigh, not a line to slip in here. Until it exists, a hand can carry an open vessel across the bench and
spill nothing, which is what it did before this stage and is no worse for it.
