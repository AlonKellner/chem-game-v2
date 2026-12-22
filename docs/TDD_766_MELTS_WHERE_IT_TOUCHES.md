# TDD 766: a solid melts where it touches a hot floor (Stage 766)

Mishap's finding (Stage 714, the inbox, 2026-12-22): in heating_curve the ice's beaker, 100 g of crushed ice at −10 °C
over the flame, had its floor's glass at 556 to 810 °C while ice lay on it, and its first melt came at 166.5 s. A bed on
a floor took its heat through half its height (Stage 53, Zehner and Schlünder, air in its pores): about 3 cm, h about
5 W/m²K, against the flame's 0.25 W/K. The whole 100 g had to reach 0 °C before any of it melted. After that the floor
still saw a bed with water in its pores, not the melt. In a beaker the grains on the floor reach 0 °C in seconds, their
melt pools there, the ice floats in it, and the floor's glass is no hotter than under boiling water.

The inbox chose (question 345, A, on the user's behalf): both general changes, the floating and the melting at the foot.

**Status: built.**

| Phase | What | Status |
|---|---|---|
| 766.1 | Only what lies is the floor's bed (floored_of, yet_to_rise) | Done |
| 766.2 | A solid melts where it touches a floor over its melting point (melt_of; into_water and the solvent's boiling) | Done |
| 766.3 | The test; the gate; the records | §2, §3 |

## 1. The model

- **What lies.** The floor's bed counts each solid by the share of it that lies on the floor: not what its liquid bears
  (`floored_of`, Stage 485/645: ice in enough of its melt floats), plus what of that has yet to rise from where it lay
  (`yet_to_rise`, Stage 650), so the bed leaves the floor as the ice rises. The floor under what floats takes its
  liquid's convection and boiling, as any wet floor's.
- **Melting where it touches.** A solid with a liquid of its formula in the table (`melt_of`: their formation enthalpies
  and entropies, constant heat capacities, Newton's steps to the temperature of one Gibbs energy; ice's 273.15 K) melts
  where it touches a floor over that temperature. Between them its melt, the floor into it as into a liquid at the
  melting point: natural convection (`walls::into_water`, the melt's own properties) and, where the melt is the solvent,
  its boiling (`bubbles::floor_through`, the bulk at the melting point). Each such solid by its share of the bed's
  volume. The floor's heat into the bed is at least that.
- **One cell, one temperature.** What melts at the foot and what is warmed over it are one heat in one cell, so the
  melt shows once the bed is at its melting point, as before, but much sooner.

The question asked for a profile of the bed (its penetration depth). It is not needed: a floor over the melting point
melts whatever touches it, so the foot's temperature is fixed by the contact, not by a profile.

## 2. The test

`test_ice_floor.cpp`, "experiment heating_curve: the ice melts where it touches its beaker's floor over the flame, and
the floor under it is no hotter than under its water boiling (Stage 766)". It follows the tutorial and reads the ice
beaker's floor cell (`ItemView::wall_c[0]`, the glass's middle) by the lab's clock:

| | Before | After |
|---|---|---|
| first melt | 166.5 s | 40.7 s (the flame lit at about 25 s) |
| the floor while a tenth of the ice lay on it, at most | 810 °C | 204 °C |
| the floor under its boiling water | | 250 °C |

The floor's middle is over 200 °C under boiling water too: the flame's flux through half its glass's thickness is most of it.

## 3. Records

Seven experiments' verify records made again; beyond their instruments' resolution (listed for the user, `make
approvals`; Stage 597, land first, approve after), each by an ice bath or an ice beaker whose ice now melts where it
touches its floor:

| Experiment | Readings moved | Most, resolutions | What |
|---|---|---|---|
| alum | 2678 | 743 | step 19, the bath's ice 30.09 -> 22.66 g (its floor at the room's melts what lies on it) |
| ammine | 7526 | 328 | steps 31-37, the bath's ice 299.59 -> 296.31 g |
| heating_curve | 260 | 69.9 | the ice beaker over the flame (§2) |
| freezing_point | 212 | 39.3 | its ice-salt bath |
| freezing_ideal | 101 | 37.3 | its ice-salt bath |
| thermometer | 83 | 5.61 | its ice bath |
| charles | 137 | 4.65 | its ice bath |

isopycnic and solubility's records moved within their resolutions. heating_curve's time 6 min (moved); its shares
measured again on main after the land (`shares_pending.txt`).

The pace record (data/pace.json) moved for alum alone. On main with Stage 810 (alum's parts from main's points: 5684,
3540, 3481 and 7171 steps, 19876 together) and this stage's records made again on it: 6164, 4080, 3840 and 5781, 19865
together (its points cut where its own run puts them; the sum is what compares). The user took it (inbox request 385).
After main and Stage 810 were merged, freezing_point, heating_curve, alum (7.74) and ammine (55) moved again against the
merged records, each by ice that melts where it touches its floor.
