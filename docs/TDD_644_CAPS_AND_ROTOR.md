# TDD 644: caps and a centrifuge's loading made smooth

T-SEP stage (b) (`docs/roadmap/SEPARATION.md`; R-SMOOTH-1), after Stage 623. The inbox's order on the user's behalf (2026-12-20,
question 72, option A): caps, stoppers and a centrifuge's loading eased on the screen as its lid (Stage 558) and the landings
(Stages 547, 557) already are; no digest moves; a look at the sign-off. The stirred blend time that fades the starch's blue
over a drop's mixing is the next stage's, in the kernel.

## Phases

| Phase | What | Status |
|---|---|---|
| 644.1 | The jumps walked with pictures (soap, emulsion, triiodide; extraction on main) | Done |
| 644.2 | A screw cap on and off over 0.3 s | Done |
| 644.3 | A tube into a centrifuge's rotor and out of it, behind its housing; out on the bench's layer | Done |
| 644.4 | The walks again on this code; the records' rows that went | Done |
| 644.5 | Docs, the look, the sign-off | Pending |

## 1. What jumped

Each a row of SM1's record (GAME_SPEC §12.8), the most a sample moved on the eye metric, as walked on main before this stage:

| Experiment | Step | What | By |
|---|---|---|---|
| soap | Cap the four tubes | a cap appears on the tube's mouth in one frame | 76.7 |
| soap | Tube C and the balance in the centrifuge | the tube is gone at once, drawn in front of the housing until then | 17.3 |
| soap | Out of the centrifuge | tube C appears at once at its square | 76.7 |
| emulsion | Tube A and the balance in the centrifuge | as soap's | 14.2 |
| emulsion | Out of the centrifuge | as soap's, tube A | 76.7 |
| triiodide | Stopper it (funnels 1 and 2) | not the stopper: see §4 | 117.7, 125.0 |

extraction's stopper rows (Stage 572) no longer jump on main: a walk of 4200 frames found none. Its record keeps them until
it is walked again (§3).

## 2. What is drawn

**A screw cap** (`Ui::Impl::Cap`, `caps_follow`, `cap_share`) follows the lab's `screwed` as the lid follows `lid_open`: first
seen as it is, on or off (a tube first seen uncapped and kept so is put on later, where the first build left no entry and
showed the cap at once: the walk's 76.7 again), each change from where it is drawn, over `CAP_S` = 0.3 s by smoothstep. It grows about its own middle from
nothing, from 16 px over the mouth (a syringe's, from 12 px beside its nozzle). An item from the cabinet keeps the lab's state.

**A tube into a centrifuge** (`Rotoring`, `rotoring_follow`, `rotored`). The lab puts it in its bucket at once (`Place::Held`).
The screen, from where the hand last drew it, takes it over the rotor's mouth (its foot 2 px over the housing's top) in the
hand's `HAND_S`, and then down into its bucket over `INTO_S` = 0.3 s. Out of it, the same in reverse: up out of the bucket, and
then to its square. The bucket is where `in_bucket` places a held tube across the housing (its place among the rotor's,
`0.2 + 0.6 × share`, its top a little under the housing's top), kept each frame while it is in, so it comes out from where it
went.

**Behind the housing, in front of the lid.** A slab bends nothing and so joins no complex (GAME_SPEC §12.3: only what bends
light is traced with what it overlaps); on a layer, what is given later is in front, whatever its `depth`. A first try set
the housing's depth nearer the eye, as a rack's rails, and the walk's pictures showed the tube still in front of it. While
a tube goes through its mouth the centrifuge is given in two parts: its lid (`lid_only`), the tube, then the rest
(`lids_given`), so the lid standing at the back is behind the tube and the housing's front covers it. At rest the order is
as it was, and so is every picture.

**Out of it, on the bench's layer.** The second build's walks (soap `run/stage-644/14236f900`, emulsion
`run/stage-644/efcb40d87`) left one jump of the three: soap's tube C coming out, by 101.0 on the frame it stood at its square.
It came there on the hand's layer, a gap nearer the eye (GAME_SPEC §12.3), and was handed to the bench's as it stood: a tube
of clear water shows the wall behind it bent by how far the wall is, and the bands of the wall's tiles moved at once in it
(the reference tracer's picture at its middle, 0.72 to 0.56). A tube put in a rotor by a command is no hand's: coming up out
of it, it goes to its square on the bench's own layer, given after everything that stands there, so in front as a hand's
would be, and nothing changes as it stands. On its way out, it rises clear of the housing it was in (the second build
reckoned the housing from its bucket, and emulsion's balance tube came up with its tip over the housing's top: 48.2).

**Handed down clear of the lid, with its centrifuge.** The walk of all 93 on the third build (§3) found two more in the
centrifuges' experiments. Going in, a tube is handed from the hand's layer to the bench's where it stops over the mouth;
there its conical tip stood in front of the lid standing open at the back, and showed the wall bent through it on the one
layer and the lid on the other (the reference tracer's 72 and 20, settle_or_spin's balance, 49.1). It now stops clear over
the whole centrifuge, its open lid too, with nothing behind it, and comes down in front of the lid on the bench's layer. And
a centrifuge clicked as a tube goes down (the walk's next gesture) is the pointer's, given after everything: its lid was
given with it, in front of the tube at once. The lid and the tube now go with the centrifuge where it is drawn, on its
layer (`hand_has`, the pointer's `taken`), so the order stays lid, tube, housing.

Tests (`test_smooth_screen.cpp`): a cap put on a tube that stood uncapped, each frame's growth under a tenth of it, taken
off and turning back from where it is; a tube into the rotor and out of it, at a person's pace (click it up, move, click it
down; the centrifuge chosen by the right button), every frame's step under half its height, seen for 27 frames going in and
gone only with its top under the housing's, and given between the lid and the housing while it goes down and comes up; out of it, its picture
the same on each frame it stands at its square as on the frame before (emulsion's tube A and soap's tube C, whose clear
water showed the hand's layer); going in, its foot clear over the open lid where it is handed down, and given between the
lid and the housing still when the centrifuge is clicked as it goes down.

## 3. The walks on this code

On the runners (`chem_tool smooth`, SM1), the scope the inbox set (2026-12-21): every experiment on the third build, as the
caps and stoppers reach any of them; the nine with a centrifuge again on the fourth, which changed the rotor's path alone.

- **All 93 on the third build** (`run/stage-644/70ef2bbec`): 366 recorded rows gone. Every row new or worse is main's own,
  the same number for number as main's daily walk of that morning (`smooth.yml` run 50715737092: charles, ammine,
  density_column, extraction's pipette, the freezing points, heating_curve, iodine_clock, lechatelier,
  partial_molar_volume, quota, rate, specific_heat, vinegar, fizz, hydrogen_volume), but for two centrifuges main's walk
  had not finished: spin_law and settle_or_spin (§2, the fourth build).
- **The nine on the fourth build**: soap walks clean, its four rows gone (the cap, loading, out); emulsion keeps only
  "Close the cylinder" (12.8, recorded; its oil's pour gone too); settle_or_spin its two recorded rows (tube B's base and
  its let-go, 26.0 and 25.4); ethanol_rises, isopycnic, the two sedimentations and spin_a_solution none. spin_law keeps
  jumps at its loadings and takings out, each under the record's (83.1, 93.4, 75.9 before; 40.8 at most now), but on
  other things than the record's (the balance, the screen's own): new rows by the ratchet's keys, asked of the user at the sign-off.
- **Recorded**: main moved on under the walks (Stages 588, 645, 650 and others made SM1's records again on their code), so
  a walk of this branch before its merge is held to none of them. The records are main's as they stand for every
  experiment the rotor's path does not reach (their rows that went are their owners' and the daily walk's to take out); the
  nine with a centrifuge are walked again on the merged code and recorded (`make smooth-record`, `run/stage-644/2ea7bf33b`):
  soap's four rows gone, emulsion's two (its "Close the cylinder" stands), settle_or_spin's one (two stand); the other five
  none. spin_law: its six rows gone (83.1 to 83.5 at the loadings, 7.6 to 8.0 out) and thirteen new on other things,
  44.6 at most (the balance going down at each loading, 19 frames alike; the balance and the screen's own coming out, 20.8
  to 28.7; the tube loaded first, 9.8): taken by the user with the sign-off (2026-12-21, inbox request 114) and written,
  owned by a later smooth stage.

## 4. Triiodide's "Stopper it"

Its pictures show the funnel's iodine oil, poured the step before, coming into sight in one frame: the dark band over the
water, at once. The stopper is not in it. The row is the poured layer's, of the family of a pour's arrival (emulsion's
"Pour the oil on", 6.4, is its pale twin), and not this stage's.

## Open

- A poured liquid's layer drawn at once as it arrives (§4): triiodide's 117.7 and 125.0, and density_column's step 5 "10 % on
  that" (the cylinder, 48.1; the inbox, 2026-12-21), and specific_heat's
  steps 2 and 6 (the cup's first layer whole in a frame, 13.2 and 11.3; the liquids session, walked on main at db20bade8). An addition lands in its vessel's top cell and is one with it at once, and a
  liquid that does not mix parts into a layer of its own in the same step; the screen eases the top layer's volume only, never
  a band that is new (`drawn_item`). Owned by the stirred blend
  time stage (the inbox, 2026-12-21), which looks at how a poured liquid arrives: there if the same path draws it at once,
  otherwise told to the inbox for another owner.
- A slider stepped by the keys is a click at a float pixel, read back as `(x - track.x) / track.w`, and four presses of a
  hundredth down from 5 % leave 0.9999 % (Stage 623's keys walk). Keys and clicks on the slider's grid alike (D29 holds them
  alike) move every tap's, valve's and wavelength's value at about 1e-6, and with it every record and session that clicks
  one: a stage of its own, if the user wants it.
- The stirred blend time (the starch's fade at each drop, triiodide's flask 2, 116): the next stage, in the kernel.
