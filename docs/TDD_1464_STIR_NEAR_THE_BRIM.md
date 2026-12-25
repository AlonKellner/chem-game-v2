# TDD 1464: A stir near the brim (Stage 1464)

GAME_SPEC §6 (Blending, Stage 697; the turning, Stages 32, 36, 213). Asked by the user of puzzle 4 (no room for water),
passed on by Puzzle and Chem, 2026-12-25; the design agreed with Chem, the group's lead, before it was written.

> "can we stir with a full cup? I think the stir should happen, but be constrained to some margin from the brim, so a cup
> almost fill could not get the full power of a stir. If the liquid is close to the brim, we should fallback into a gentle
> stir, which doesn't change the liquid surface gemoetry, just a slow introduction of turbulence into the liquid, like a
> stir bar which is not strong enouch to disturb the surface."

## 1. Before

A stirred liquid's turning goes toward the bar's 0.01 W over 1.5 s, no more than the largest vortex its vessel holds (Stage
36, `swirl_most`); its vortex lifts the rim as it hangs. A cup with no room above its liquid had the full vortex all the
same, and its rim stood over the lip, where the pour's own logic spills it.

## 2. The rule

- **The cap.** The vortex's rim stands no nearer the pouring lip than its liquid's capillary length (sqrt(σ / ρ g), 2.7 mm
  of water: what its surface bends over). `contents::brim_share` finds the largest share whose rim does, by halving
  (16 halvings); the drawn vortex is no larger (`Lab::Impl::vortex`), worked out again at every picture as the cup fills,
  so its rim never steps.
- **The power.** A vortex hangs as its speed squared and a bar gives as its speed cubed, so the bar's power is the free
  vortex's times (share / free share)^1.5: its heat in the liquid, its blend and what it holds up alike (`brim_power`).
  Where the cap starts the two are the same.
- **The floor.** A cup too full for any vortex is stirred as a vortex one capillary length deep (`contents::floor_share`)
  would be, which its surface's tension holds flat: puzzle 4's brim-full cup turns at about a hundredth of the full
  stir's power (0.11 mW), its surface flat.
- **With room** nothing changes: the power's share is 1 and the cap is the whole vortex, and neither is asked again
  until the vortex comes within the margin (and a part in a hundred of the liquid's rise) of the lip.
- The share and the power are worked out with `swirl_most` (as the liquid's volume changes by a part in two hundred,
  Stage 36's signature), and saved with it where the brim is near (`brim`, since 1464): a save resumes as the run went on.

## 3. Blending at the floor

Puzzle 4's cup A (a 50 mL beaker 40.4 mm inside, 70 g of water some 5.5 cm deep, the bar 24 mm): the full stir blends
in 1.4 s; at the floor, by the same law, about 6.2 s (the power's ratio to the minus third, 4.5). That law,
Grenville and Nienow's turbulent one, holds above an impeller Reynolds number of ten thousand (Fořt and Jirout 2011,
p. 315, as they cite it); at the floor the bar turns at some 2.4 turns a second, a Reynolds number of about 1,400
(Chem's reckoning, its power number taken as 1). Below the law's range a weak stir blends too fast, by how much is not
known until a law for that flow is sourced: no primary source for one could be read. Declared in §20
(`stir_near_the_brim`), with the floor's power and the margin, the game's own.

## 4. Tests

`test_stir_near_brim.cpp`; limits set before the numbers were read:

- puzzle 4's cup A, full to its brim and stirred a minute: its water no less than 0.05 g short (a minute's evaporation
  is milligrams), its vortex's share under 1e-3, its turning holding energy.
- a 50 mL cup of 40 g of water, stirred 10 s, then filled from a jug 0.2 mL at a time, a quarter second of frames of
  1/60 s after each, to 74 g: its vortex over half the largest with room, none at the brim, its share stepping by under
  0.05 in a frame, and no pour's quarter second losing 0.01 g.

| | cup A: water after a minute | its vortex | filled: largest step | lost in a pour | at 74 g |
|---|---|---|---|---|---|
| main (branch `stage-1464-before`) | to be read | | | | |
| with the rule | to be read | | | | |

## 5. Records

To be read from the branch's gate.
