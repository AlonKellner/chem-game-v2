# TDD 437: a vessel resting on another's mouth (Stage 437)

The user's ask: Stage 425's Next, roadmap T-LIQ-16 ("Yes, start T-LIQ-16", 2026-12-12; their words at 425: "Cold
finger now, flask next"): a round flask of ice water resting on a warm beaker of iodine, its cold floor taking the
vapour as crystals, the demonstration's. GAME_SPEC §11 "Deposits" has had it since 425 ("a flask of ice water resting
on its mouth takes them on its floor"); nothing could rest on a mouth: a vessel on another's mouth was a drain (an
outlet's), a joint (a syringe's, a balloon's, a condenser's) or a seal (a stopper's, a lid's), and a round flask on a
beaker was refused ("does not seal").

The choices, mine, put to the user at the look (each one general, none a special case):

- **What rests**: any piece of glassware (not an outlet's, a syringe's) whose outside is wider than the mouth
  under it rests on it, sunk until its outside meets the mouth's inside: a round flask's floor dips into a beaker
  (a 250 mL flask 1.7 cm into a 250 mL beaker), a flat floor wider than the mouth sits on the rim. One narrower
  than the mouth would go in: it is stood in, not rested on.
- **The gap**: glass on glass meets along a circle, not a seal: the mouth's exchange with the room passes a gap all
  round its rim, 0.2 mm wide (design, `data/glassware.json` `rest_gap_mm`), its depth the rim's glass, in series
  with the mouth's own path as a lid's gap is (Stage 111). Nothing builds pressure under a resting flask.
- **Heat and vapour**: the resting vessel's outside below the rim faces what is under it there (the other's gas,
  or its liquid where that stands so high), as a vessel stood in another does (Stage 71); the rest faces the room. The
  glass-to-glass contact along the rim passes no heat (a line: a simplification).
- **On the screen**: dropped on a vessel, the pour panel offers "on its mouth" for it; picked up, it comes off.
- **The experiment**: "Iodine on a flask of ice water" (`cold_flask`), beside the cold finger.

**Bit:** a new place; every bench, session and record as it was (none put a piece of glassware on another's mouth
but outlets', syringes' and stoppers').

| Phase | What | Status |
|---|---|---|
| 437.1 | Spec and data: GAME_SPEC §6 (a mouth's exchange), §13 places; `rest_gap_mm`; the simplifications | Done |
| 437.2 | The lab: `attach` rests a vessel (its depth, `glass::rests_at`); its height; its rings below the rim facing the other's column; the mouth through the gap; `detach` | Done |
| 437.3 | The screen: drawn sunk in the mouth; the pour panel's "on its mouth"; a person-paced test | Done |
| 437.4 | The experiment `cold_flask`, its play | Done |
| 437.5 | The user's look; records; docs | Done |

## 1. Resting (§13)

`glass::rests_at(vessel, mouth_cm)`: the least height over the vessel's base where its outside's radius reaches the
mouth's inside radius, cm; below nought where it never does (it would go in). A beaker's flat floor wider than the
mouth: nought. A sphere of radius `R` on a mouth of radius `m`: `R - sqrt(R^2 - m^2)`.

`attach {item, to}` of a piece of glassware: it rests (`Place::On`, `on`, the other's `holds`), its mouth its own, open
to the room; refused where it would go in, on a vessel that itself rests on another or stands in one. Its cells stand
at the other's brim less that depth.

## 2. What it faces (§6)

Each ring of the resting vessel, between its heights over its base, faces each cell of the other's column over the span
they share below the other's brim, as set_facings has a stood vessel's: in the other's liquid (Churchill and Chu, into
water) or its gas (into air, over the depth it sinks); a flat floor over the mouth faces the gas below it across the
mouth's disc (a disc facing down, Raithby and Hollands, as a base to the room). A face to the gas carries its vapour
(Stage 425's law): the flask's cold floor takes the crystals. What is over the rim faces the room.

## 3. The mouth (§6)

The other's mouth's exchange with the room, Stefan's and Epstein's, passes the gap in series: a bore of the gap's area
(`pi D g`, `D` the mouth's width) and the rim's depth, as a lid's (Stage 111). A slit's buoyant exchange taken as a hole
of its area (a simplification).

## 4. Measured (`native/tests/game/test_resting_lab.cpp`)

- A 250 mL round flask sinks 2.14 cm into a 250 mL beaker's mouth (7.38 cm across inside).
- The beaker at 60 C with no burner, the flask of 60 g of ice and 60 g of water on it: 36 mg of iodine on the flask's
  floor in two minutes (its floor at 2.3 C), all on its outside, none over the rim; the iodine adds up.
- Lost to the room in a minute: 161 mg from the open beaker, 0.8 mg under the resting flask (the gap's).
- On the screen at a person's pace (the burner under the beaker at half its valve, the flask dropped on it, "on its
  mouth", the clock at 10x for 90 s of the lab's): drawn sunk 46.4 px of its 312 (the depth's share); 73 mg on its
  floor as 40 crystals, at most 2 coming in a frame, none leaving; 0 of 150 of the coat's pixels over the eye's least
  against the truth. Lifted off, it stands on the bench with its crystals.
- Saved and loaded resting, digest for digest.

## The user's look (2026-12-12)

"Approved, land and proceed": the choices above as they stand (what rests, the 0.2 mm gap, no heat through the
rim).

## Open

- **Glass on glass passes no heat**: the rim's line contact (a few mW/K) is left out.
- **The gap is one width all round**; a real flask rocks on a rim.
- **A flask dipping in a full beaker's liquid**: its floor faces the liquid where the liquid stands under the rim (the
  stood vessel's law), but displaces none of it (a stood vessel's raises the level: Stage 71's `reshape_bath`).

## Next

- **Every vapour's condensation** (T-LIQ-17): water's dew on the flask of ice water in the room's 45 % humid air.
