# TDD 802: bumping (Stage 802)

T-MISHAP-3, R-MISHAP-1 (`docs/roadmap/`): the third mishap. Water boiled and cooled has no air left in its floor's
cavities; heated again with nothing to start a bubble (no fresh boiling chip, not stirred) it stands over its boiling
point, not boiling, and then boils at once, throwing its liquid up. Warned of before it boils and as it stands over;
never refused (the user's standing rule). GAME_SPEC §11 "Bumping", §4.7 (a cell's settling held off), §6;
`src/lab_bump.cpp`, `lab/bubbles.hpp` (`bump_held_k`, `bump_air_sites`, `burst_s`).

**Status: built** (the design the inbox answered for the user, q378, A in all five, §2; its hold then taken from
measurements, §2.1).

| Phase | What | Status |
|---|---|---|
| 802.1 | The design question with pictures (inbox q378) | A in all five (2026-12-22) |
| 802.2 | The sources: the hold measured, the air's threshold, a chip spent (§2.1; the inbox agreed) | Done |
| 802.3 | The lab: a vessel's air, fresh solids, sites; its floor nucleating only with one; its settling held off; the burst | Done |
| 802.4 | The burst's swell over a bubble's growth (Plesset and Zwick), subsiding as a share of what is left | Done |
| 802.5 | The notices: before, standing over, the event | Done |
| 802.6 | Every experiment: none bumps (the records) | See §4 |
| 802.7 | The throw: drops arcing out to land around it (q378 2A) | q423 (§5) |

## 1. What there was

Boiling's bubbles (Stage 45) start at a floor's onset (Hsu's, with its hysteresis, Stage 53) whatever the water's
history: water boiled, cooled and boiled again boiled as smoothly as the first time, and the kernel boils any liquid
the moment it reaches its boiling point (its settling, §4.5). GAME_SPEC said "No superheating, no bumping".

## 2. The design (the inbox for the user, q378: A in all five)

1. **The mechanism**: a surface's cavities hold a nucleus while they hold air; boiling degasses the water, and its
   cavities flood; the bulk is held from boiling until its floor passes its onset.
2. **The burst**: the superheat flashes in the kernel (m c ΔT / L of steam, energy conserved), the steam lifts the
   liquid, what passes the mouth is thrown out as drops landing around.
3. **Cures**: boiling chips (fresh each boil: once boiled and cooled, spent; one dropped into a superheated liquid sets
   it off, warned, not refused) and stirring.
4. **The guard**: every shipped experiment that boils long gets boiling chips; none bumps.
5. **Warnings, never refusal**: before, live, the event.

### 2.1 What the sources changed

1A proposed the hold as Hsu's onset over each surface's cavity radius (glass 3.5 µm, acid-clean glass 0.5, a stir bar
10, a chip's pores 50) and the cavities flooding toward 1 µm over minutes of boiling, the time "to be sourced". The
sources found (a research pass, `docs/DATA_SOURCES.md` "Bumping") gave no cavity radii for glass or chips and no
degassing time, but did give the bulk's superheat itself, measured: water boiled and cooled in glass stands at
105-106 °C and bumps at 107-108 °C (Chang), with chips or stirring 1-5 K (Ferrari, organics); a dissolved-air
threshold for nucleation (Steinke and Kandlikar: early at 8.0 ppm oxygen, none at 5.4); boiling strips air almost at
once (Battino: 1e-5 of the steam's); chips spent once used (Nichols). So (the inbox agreed, 2026-12-22): **the hold is
the measured 7 K**, decided by the water's air (at least 0.74 of its saturation) or a fresh solid or a stirrer, in
place of Hsu radii and an invented degassing time. With a site, the floor boils by its own onset as before (no change
to any experiment that has one). The rest of q378 stands.

## 3. What was built

- **A vessel's water's air** (`Item::degassed_mol`, its share `Item::air()`): what comes in brings its own (aired:
  a pour's source is not followed), what leaves takes its share, boiling (its bulk within 1 K of its boil, its floor
  boiling) strips it all.
- **Its sites** (`Lab::Impl::sites_now`): its air at least `air_sites` = 0.74; a solid brought since it last boiled and
  cooled (`solids_fresh`, cleared once its floor falls under its boiling point after a boil: a chip spent); a stirrer;
  or its floor nucleating already. Its floor nucleates only with one (`lab_vessels.cpp`).
- **Held** (`bump_liquids`, after `swell_liquids` at a step's end): with no site, from 1 K under its boil to
  `held_k` = 7 K over it, its cell's settling is held off (`World::set_off`, §4.7, keeping the cell's other bits as the
  flame does): the kernel does not boil it, and its heat raises it over its boil. Only in an open vessel (Chang's hold
  is at the room's pressure; a sealed flask's floor nucleates as before) and only as it comes up to its boil (one over
  it already as it comes under the hold, a stoppered flask opened hot, flashes as the kernel has it): the first
  records found vacuum's flask, boiled, stoppered, cooled and boiled again at 13 kPa, held 0.3 K over and warned once
  its stopper popped (the inbox, 2026-12-22: not by accident); with both, vacuum's record is the same, digest for
  digest. Its boiling point is read while its
  floor takes heat, else as last read (a flame turned off leaves it held, cooling, not bursting). A held liquid does
  not swell (it does not boil).
- **The burst**, at `held_k` or a site arriving (a chip dropped in, a stirrer turned on): its settling let go, the
  kernel boils its superheat in the step's settling at fixed enthalpy (§4.5): energy conserved, `m c ΔT / L` of steam.
  The steam leaves over as long as a bubble takes to grow to half the liquid's depth on the superheat's heat
  (`bubbles::burst_s`, Plesset and Zwick: R = 2 sqrt(3/π) Ja sqrt(α t), Ja the steam's volume over the liquid's): about
  2 s in a 250 mL conical flask 60% full; its swell is Boiling over's walk at that steam's rate, past the brim where it
  reaches (that flask: 150 mL to 112, with what boiled off before), subsiding over the same time as a share of the
  liquid left (`swell_ratio`, `swell_s`: what ran over took its own).
- **Boiling over's walk** past the brim: the swell is the vapour's room in the vessel alone (it was that plus what ran
  over, which the kernel then ran over a second time): a test tube that boils over holds 11.9 mL of its 12 (768's test).
- **The notices**: before it boils with no site ("... has boiled before and has nothing to start its bubbles (no fresh
  boiling chip, not stirred): it may bump once it boils (a boiling chip added before it boils, or a stirrer, keeps it
  boiling smoothly)"); 2 K over ("stands 2.0 K over its boiling point, not boiling: it may bump"); the event `bumped`
  and the Danger ("it bumped at 218.7 s: 7.0 K over its boiling point, it boiled at once, about 1.9 g of steam,
  lifting about N mL over its brim").
- **Saved** (not digested): `degassed_mol`, `water_was`, `solid_was`, `solids_fresh`, `boiled_since`, `bump_held`,
  `bump_warned`, `bump_hot`, `boil_c`, `swell_ratio`, `swell_s`.
- **The tests** (`test_bump.cpp`): the sources' numbers; fresh tap water boils without bumping, boiled, cooled and
  heated again it is warned of, stands over its boil and bumps, back at its boil after (conserved); a fresh chip
  dropped in before it boils prevents it, a chip boiled and cooled with it is spent; a stirred flask does not bump; a
  held flask saved and loaded goes on as the one not saved; a chip dropped into one standing over sets it off at once.
- **Again and again**: still with nothing to start a bubble, it is held again and bumps again as often as its heat
  brings it back over: the look's test tube of 6 mL on a 0.6 flame chugged every 3 s or so and threw most of its
  liquid out over three minutes. Its notices once: the first bump, and that it goes on (`bumps`, saved).
- **SM1**: the burst is the one break (§13's table of sub-frame events: "a superheated liquid bumping, about 1 ms");
  its swell then subsides smoothly.

## 4. Every experiment

The records (`make records`, 2026-12-22, on 768's branch over main to Stage 811): **none moved**, every digest the same
as 768's, and nothing waits for the user (`make approvals`). No shipped experiment bumps or warns of it: so none is given
a boiling chip (q378 4A's guard holds without one). The first records found one, vacuum (its flask boiled, stoppered,
cooled and boiled again at 13 kPa): its sealed flask's floor no longer nucleated, 0.31 K on its reading, and once its
stopper popped its hot water was held over its boil and warned of. Neither was a bump a student would meet: the hold is
measured at the room's pressure in an open vessel, and a liquid already over its boil as it comes under the hold
flashes (§3). With both, vacuum is the same, digest for digest.

**The pressure session** (`data/sessions/pressure.json`, not an experiment: the gate's `lab_tests.record.1` on GitHub,
2026-12-23) warns once more, no digest moved: its flask boiled sealed, its stopper popped (990.6 s; 984.3 s after Stage 703), and some 34-40 s later (1024.2 s after 703),
open and 3 K under its boil with nothing to start a bubble, it is told "the flask has boiled before and has nothing to
start its bubbles ...: it may bump once it boils". It is true of that flask (boiled, so degassed; no chip), and it does
not bump (it cools from there). Explained, not fixed: the session's record made again (`make sessions`), the one
reading that moved the warning list (`pressure.results.txt`: one line added).

## 5. Not built

- **The throw** (q378 2A): what passes the brim runs down the outside, a boil-over's way, not thrown as drops arcing
  out to land around it: the inbox's q423.
- A liquid other than water (its own hold and air); a vessel's own glass (scratched glass holds air longer); the air's
  slow return into cooling water (none sourced: a boiled flask stays degassed until filled again).
