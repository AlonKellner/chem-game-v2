# TDD 1219: Evaporation rated at the liquid's surface (Stage 1219)

Design, before any code. GAME_SPEC §11 (a vessel's mouth). In place of `MOUTH_SPECK` (Stage 548).

## 1. What is wrong

An open vessel's gas exchanges with the room by diffusion and, where it is lighter than the room's air, by buoyancy
(Epstein, Stage 111). A vessel holding any liquid keeps to diffusion, because its gas is held at the liquid's
saturation and buoyancy would carry that off many times faster than water evaporates. Stage 548 made that a switch at
a speck of liquid, a millionth of the vapour. A switch has two faults:

- a damp solid's gas is hot and still until its last speck, then vents at once. The copper cycle's drying beaker ends
  at 55.0 or 44.4 C by which side of the switch a step ends on;
- an open beaker of hot water loses less water than a real one, whose air does rise.

## 2. The law

The vapour passes two resistances in series: from the surface through its boundary layer, then out of the mouth.

- **At the surface:** a horizontal plate's own free convection, by the analogy of heat and mass: Sh from
  `walls` (Raithby and Hollands, Lienhard's eq. 8.37, already sourced for the floors), over L* = A/P, its Rayleigh
  number by the density of the gas at saturation and of the vessel's own gas. Where that layer is stable, diffusion alone.
- **At the mouth:** diffusion along its path and Epstein's flow Q, both as now.

The kernel holds the vessel's gas at saturation, so the lab gives the mouth the flow that carries saturated gas at the
rate the two in series pass: Q' = Q K / (Q + K), with K = Sh D A / L*. There is no threshold: as the wet area A goes to
nothing the liquid gives nothing, and dry gas leaves at Q.

## 3. To settle before the code

- The heat the gas carries out goes with Q, not Q'. Two flows on one mouth (vapour, and the rest) or one: one is less
  to carry, and errs low in heat. Measure both on the copper cycle's beaker first.
- The wet area of a damp solid: its liquid's volume over a film's thickness, at most the bed's top.

## 4. Tests, limits set before any number

- A source's own open beaker of hot water, its loss by weight, at that source's conditions and within its scatter. To be
  found. Without one, the law is held only to its parts' own sources, and the TDD says so.
- The copper cycle's drying beaker: its end temperature the same within 0.5 C at steps halved and doubled.
- No jump: the mouth's flow against the liquid left, over ten decades, changes by no more than its neighbours allow.

## 5. What it moves

Every experiment with a warm open vessel of liquid. Its readings beyond resolution go to the user, as any behaviour
change's do.
