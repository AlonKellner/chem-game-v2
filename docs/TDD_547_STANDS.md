# Stage 547: stands and what is taken from the cabinet come and go gradually (SM1 fixes part 1, R-SMOOTH-1)

Stage 545 recorded what changes at once. The user, 2026-12-16: "fix the stands and cabinet items". 108 of its 761 rows,
in 40 experiments, were metal against the wall by the same 78.1: these two.

## 1. What jumped, and why

Read from `boiling_point`'s walk and from the rectangles of its bodies, frame by frame.

| What was seen | Why |
|---|---|
| A tripod gone in one frame, its beaker left on nothing | It was drawn only while its burner was not pressed: a press alone, to open the valve, took it away |
| A tripod, a stand, there or gone in one frame | Drawn from the state as it stands |
| A burner from the cabinet 3.7 times as large in one frame | Not at the press: the bench is seen closer than the cabinet (here 3.7 times), and a body was drawn at the one scale or the other by the side its middle was on |
| The beaker some 170 px higher in one frame, as the burner goes under | Its height was the state's |
| A burner let go 70 px from its place, and there in the next frame | Drawn at its place from the moment it was let go |
| A glass vessel in hand going some three pixels at a time | Its axis stood on the layout's nearest whole pixel (Stages 24, 42), which is as many of the screen's as the view is close; Stage 526 measured the hops and left them |

Stage 545 §3 and this stage's first build had the third wrong ("full size at once as it is taken"); growing it from its
box changed nothing. The rectangles told.

The last two were not in the record: see §4.

## 2. What was made

- **Supports unfold and fold away** over 0.25 s of the screen's clock: a tripod's gauze from its middle, then its legs;
  a stand's base, rod, clamp. By shape, not by transparency: an edge that moves is a small change (`SM1`).
- **A support stands for as long as what it holds is joined to what is under it.** Either of the two in hand leaves it
  standing until it is put down elsewhere.
- **The vessel is drawn rising and coming down with its tripod**; the burner stays on the bench. Its place is what it was
  from the first: where the place itself was eased, `solubility` pressed another thing (every lab entry on the runners
  found it; the commit gate does not run that one).
- **What is in hand has a scale of its own**, between the panels' and the view's, over 0.15 s as the pointer crosses,
  about the pointer. After those 0.15 s it is what it was.
- **What is let go is drawn on its way to its place** over 0.15 s. It is pressed where it stands: no gesture meets
  another place than before. It stands on the bench's layer from that moment (Stage 21), but where a part of it is past
  the view's edge: the bench's layer ends there, and that part was gone at once (by 138 in `dilution`, at every vessel
  put back from over another). It stays the hand's until the whole of it is within the view.
- **A glass vessel on its way is where it is**, not on the nearest whole pixel: it goes from the one it stood on over
  0.15 s as it is taken up, and to its new one as it lands. At rest every vessel stands on the pixel it stood on.

The last two came of walking every experiment, not of `boiling_point`, where neither shows. Changes at once, main
(`c87b25665`) and this stage, walked side by side:

| Experiment | Main | This stage |
|---|---|---|
| `dilution` | 20 | 9 |
| `fizz` | 6 | 2 |
| `hydrate` | 12 | 6 |
| `prepare` | 24 | 10 |
| `calorimeter` | 48 | 18 |

Of what is left there some are new to the walk, not to the game (§4): the menu's pour is instant, so a cylinder put back
after one is empty from one frame to the next.

0.25 s and 0.15 s are design, not measured: quick enough to wait for nothing, some nine frames or more at 60 a second.

## 3. When a change begins

The walk plays a frame again on another screen, with fewer pictures made. The first build noted when a change began as
a picture was made, so the second screen had it begin later (found by Stage 526's test: a bottle in hand a third of its
size). It is noted now at the start of every frame, by the clock, and before that the screen sees a lab changed behind
it: otherwise the stepping thread had it a frame late (found by Stage 502's test).

## 4. What the walk does not see

**A change the hand's letting go makes was not seen by Stage 545's walk.** Where no hand is at work, a frame is played
again from a copy of the lab as it stands, taken after the frame's gestures: what they changed is there already in the
picture before. The beaker's leap and the burner's snap were met only now, because a support on its way counts as a hand
at work. The record of Stage 545 is so short of such changes. The walk itself is not mended here.

**So this stage's walk sees more than main's, and its record has rows that main's has not.** Every experiment walked on
`0c1e5b540`: 659 rows where 761 were recorded, 2,099 frames with a change at once where there were 4,897; 305 rows gone,
189 new (those of four experiments that had no record among them) and 32 worse. Whose the new ones are was asked of main
itself (`c87b25665`): a build whose walk holds the hand at work for a fifth of a second after any press, release or key,
so that it sees the letting go as this stage's does.

| Experiment | Main, as it is walked so | This stage |
|---|---|---|
| `prepare` | 25 | 10 |
| `beer` | 12 | 12 |
| `flames` | 25 | 18 |
| `electroplating` | 8 | 8 |
| `lechatelier` | 57 | 24 |
| `specific_heat` | 43 | 30 |
| `hydrate` | 20 | 6 |
| `dilution` | 22 | 9 |
| All eight | 212 | 117 |

99 of the 117 are on main at the same moment, as large. The other 18 are at moments where main has another, or nothing
it tells: a walk tells one change a frame, the vessel's own leap there, and what else changed in that frame is behind it.
Four were looked at in pictures (`dilution` 36.6 s, `beer` 67.6 s, `flames` 160.5 s, `calorimeter` 17.0 s): a monitor's
lamp lit, a spectrophotometer moved under its cuvette, a flame red as the sample is in it, a cylinder emptied. Each is the
lab's or the layout's own, in code this stage did not change; the rest were not looked at one by one.

## 5. Open

1. §4's blind spot.
2. A vessel picked up or put down changes its look a little at once (by 11 to 19 on the eye metric), as it goes between
   the bench's layer and the hand's.
3. What is let go into another vessel is there at once; a copy taken from the cabinet and let go over it is gone at once.
4. **What moves before or behind glass is drawn in pieces while it moves**, in streaks some ten pixels wide: a pixel of
   glass whose rays moved is traced again in up to eight frames, by tiles (Stage 537 §3; in four, scattered, before it).
   A burner carried over a beaker by hand shows it on main as well (Stage 545's build: scattered dots). The way from the
   hand to its place shows it for 0.15 s more wherever something is let go over glass. The walk does not see it: it
   judges the picture as it settles.
5. A vessel put back while it is still tilted is upright at once.
6. The menu's pour is instant: what was in one vessel is in the other from one frame to the next. So is a flame's colour
   as a sample comes into it.
7. An instrument (a balance, a spectrophotometer) is drawn with its middle under what stands on it, and steps to there
   (ten pixels in `beer`) as that is put down and back as it is taken off.
8. An experiment new on main has no record, and main's daily walk fails for it (`isopycnic`, Stage 508, on the first run;
   it and Stage 522's three have theirs with this stage).

## 6. Phases

| Phase | What | State |
|---|---|---|
| 1 | Supports, the hand's scale, the landing; their tests | done |
| 2 | Every experiment walked, and main walked as far as that can be compared | done; the record made again, its 189 new and 32 worse rows approved by the user (2026-12-17) |
| 3 | The user's look | done |
| 4 | Signed off | by the user, 2026-12-17 ("Approved, land and proceed with your recommendations") |
