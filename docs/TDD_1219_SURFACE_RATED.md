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

- The surface's law against Bower and Saylor 2009 (Int J Heat Mass Transfer 52, 3055, eq. 26, read in the authors' own
  copy): Sh = 0.230 Sc^(1/3) Ra^0.321 over a square tank's width W, 63 runs, Ra 9.6e5 to 5.7e8, W 15.2 to 60.9 cm, the
  water at the rim and warmer than still air. Limit, set 2026-12-24 before the two were compared: within 17 % over that
  range, their own prefactor's uncertainty (0.0383 in 0.230). No other number of theirs is used, and nothing is fitted.
- What no source found holds: water well under its rim (a beaker's), and water over about 43 C. The mouth in series is
  the lab's own reasoning there, and the TDD's end says so. Boelter 1946 (17 to 93 C) was read only as others quote it.
- The copper cycle's drying beaker: its end temperature the same within 0.5 C at steps halved and doubled.
- No jump: the mouth's flow against the liquid left, over ten decades, changes by no more than its neighbours allow.

## 5. What it moves

Every experiment with a warm open vessel of liquid. Its readings beyond resolution go to the user, as any behaviour
change's do.
