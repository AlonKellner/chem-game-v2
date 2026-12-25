# Stage 1329: the hood over part of the bench

T-SAFE-2's second half (the vent is Stage 1280, landed with the room's air changed six times an hour). The roadmap
settles the mechanism: "a hood over part of the bench whose mouths vent to its duct". What the player sees and reaches
is asked of the inbox as q1334 (where it stands, whether it always draws, how a vessel shows it is inside, and what
stays on the room whatever it does), and nothing is built until that is answered.

## The mechanism, which needs nothing new

Written down before the answer because it holds whichever way q1334 goes, A1 or A2: the hood is **a chamber**, as a
bell jar is (`glass::Vessel::chamber`, Stage 101). Then:

- `Impl::gas_around(x)` already walks an item's `stands_in` chain and returns the cell of the first chamber it stands
  in, falling back to the room's air (`lab_vessels.cpp:1047`). A vessel in the hood therefore breathes the hood's own
  cell with no change to that function at all.
- `Impl::repoint_mouths()` already moves a mouth when the air around a vessel changes, taking it off at the pressure
  it stood at and joining it to the air it now stands in (`lab_vessels.cpp:1056`). Putting a flask into the hood, or
  taking it out, is the bell jar's path exactly.
- Nesting comes free: a tube in a beaker in the hood breathes the hood, because the chain is walked to its end.

What makes it a hood rather than a jar is where its air goes, and that is Stage 1280's own mechanism reused twice:

      the room's air  --[ the face: convection, w * h * 0.4064 m/s ]-->  the hood  --[ the duct ]-->  outdoors

Both edges carry a volume a second, as the vent does; the face's figure is `hood::drawn_m3_s(w, h)` from
`data/hood.json`, OSHA's 80 fpm (29 CFR 1910.1450 App A C.4(g)), already cited and gate-tested in Stage 1280. A jar is
sealed but for its stopcock; a hood is open at the front and draws the room's air through itself, which is why nothing
that evaporates inside it reaches the room, and why it costs the room nothing to have one.

## What stays on the room (q1334's part D)

Four things reach the room's air by their own path rather than through a vessel's mouth, so a hood over them does
nothing until each is given its own stage: a spirit burner's vent (`lab.cpp:513`), a burner's zone (`lab.cpp:578`),
a puddle on the bench (`lab_puddles.cpp:157`) and a torn bag (`lab_step.cpp:940`). They are named here so that the
first player to stand a burner in the hood and still foul the room meets a known limit and not a mystery.

## Tests, records, the ask

To be written. The stop with its bench reset is the other half of T-SAFE-2 and comes after the hood, never before it:
a stop with no way to keep the air clean would make an experiment that works today impossible (q1171).
