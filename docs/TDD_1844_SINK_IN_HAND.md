# Stage 1844: held over the sink it pours, held over the tap it fills

The user (2026-12-27T17:33Z): "Holding over the sink should trigger a pour interaction where the held object is pouring,
holding over the tap itself should trigger a pour interaction where the held object is the target."

## What there was

Held over the tap it filled already (Stage 1398: a press over what hangs). Over its sink a press did one thing: it put
the vessel down there, and nothing could be poured into a sink, by a hand or by a command: a pour went into glass alone.

## What changes

- **The lab**: a pour's target may be a water tap, for its sink (`poured_cell`: the tap's own cell is its main). `hold`
  and `pour` take it; upside down through a cap it is refused, as over no vessel. The stream is the one every pour has
  (`aired`), lands in the sink's cell and goes down its drain (Stage 1373). Its fall is the vessel's own height: that is
  how high it is held, so that no part of it, turned, is under the bench. A sink has no layers: nothing is laid on it.
- **The screen**: with a vessel in the hand, a press over the sink (its rim's width, from under what hangs to the bench,
  no vessel there) is a put-down as ever; held `SINK_HOLD_S` (0.25 s) it is a pour, the one pour's hand, bar and line. A
  click still stands the vessel under the tap, where a rest on it opens the tap's bar (Stage 1400). Let go, the vessel
  comes back to the hand. Said as it stops: "50 mL poured into the sink".
- Not by a tutorial's step (it stands a vessel there), nor by a vessel with an outlet of its own, nor an empty one.

## Tests

`test_sink_pour.cpp`: salt and water poured by command, what the beaker lost is the sink's and the drain's, none on the
floor, a save taken as it pours goes on to the same digest; an amount by a script; upside down refused; at a person's
pace, held it pours and nothing moves over 60 px in a frame (Stage 1398's bound); a click stands it under the tap.
Without the stage's code three of the four cases fail (by hand, after the land); the fourth holds what stood before it.
