# Stage 1070: a coat's change is traced again as far as it is drawn

## 1. Why

Watch's ledger (O12, `lab_tests.kept.1`): a kept ray held through a change of the dew on a vessel came out other than
the ray traced afresh. `coat::changed` told the heights between a changed ring's own band's ends (and a drop's
reach). The coat is drawn further: `coat_face` reads what lies on a ring linearly between the ring's middle and its
neighbour's, and `coat::heights` (the drawn box) moves to a neighbour's far end when a ring goes wet where it is dry.
A ray that met the coat there was held, and drawn from what the coat was.

## 2. What changes

`coat::changed` (`native/game/src/coat.cpp`): a changed ring's zone reaches its neighbours' far ends and their middles
(whichever is further), plus the drop's reach (twice its size), on each side; the first and last ring their own ends.

## 3. Tests

`native/tests/game/test_condensation_lab.cpp`, "a coat's change says every height where what is drawn of it
changed": the conical flask, the beaker, the round flask and the test tube; each ring wet alone, then dry to wet and
back; the zone told must hold every height where `coat::heights` changed. Fails first on main (run 51441916638); the
coat, kept and condensation entries pass with the mend (run 51446476825, 39 of 39).

## 4. Its cost

More rays are traced again when dew changes: on Stage 924's kept play, 258 restarts became 417. A frame is the same
pass as before otherwise; no record moves.

## 5. Left

- Stage 779's `kept.1` (shared corners against each pixel's own) goes from 1102 differing samples to 894 with this
  mend; the rest lie 2 to 3 rows past the zone told (rows 983 and 984 at frame 1362) and are being traced (Screen).
