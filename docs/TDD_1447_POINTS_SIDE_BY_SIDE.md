# Stage 1447: two experiments' points made again side by side

Tooling; no behaviour, no record moves. Proposed by Gate, 2026-12-25; measured before it was written (Watch's condition: under
3 minutes saved, dropped).

Where a train's merge puts the points of alum and of solubility in doubt and neither holds, the Mac makes both records again
before the train's final gate. `points_checked` made them in one run, one after the other; a train's other records are made up to
three side by side since Stage 1082. From 12-24 00:00 to 12-25 19:00 both were made again by it on 9 of the 59 trains that made
records again; the whole step took 19 minutes on average on those (13 to 25).

## Measured

One commit (main d5a87a771 without 1167 and 1296), the same build, on this Mac at a load of 20 to 30:

| Run | Clock | Each |
|---|---|---|
| side by side | 868 s | solubility 649 s, alum 868 s |
| one after the other | 1060 s | |
| side by side | 492 s | solubility 381 s, alum 492 s |

The clocks are not comparable alone: the load moved between them. The run of both, one after the other, had used 788 s of CPU when last
read, 17 minutes in; it plays on one thread, so on an idle machine it takes no less. Side by side took 492 s on a loaded one: about 5
minutes saved.

The digests and readings of both are byte for byte the same all three times, and solubility's points. Alum's points differ from run to
run: this commit's kept places did not hold ("not stood at"), so they were chosen again by the CPU's shares of that very run, as they
are today.

## The change

`points_recorded` (`tools/land.py`): each experiment its own run, side by side through `fanned`, as `recorded_fanned`. Held to the kept record
and listed for the user as before. The pace parts come after both, one run alone, as before. `LAND_RECORDS_JOBS=1`: one run of both, as
before.

- **Places**: the records step asks `tools/slots.py` for its build alone, never for its record runs, before this stage and after it. So
  neither run waits for the other's place, and the Mac has one more busy process for some minutes.
- **One fails**: the message names it; the other is made to its end. Nothing of either is kept then: the train's tree is reset, as it is
  today where a record is refused.

## Test

`self_test_1447`: the two run at once (each waits for the other), a run each; the parts after both, alone; the one that fails is named;
`RECORDS_JOBS` 1 as before.
