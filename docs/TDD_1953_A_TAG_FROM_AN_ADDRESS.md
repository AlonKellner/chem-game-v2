# Stage 1953: a tag made of an address

## What was wrong

`pass_limits` failed on two trains (6c5d187c6, 784e991e6) and passed on main. One unchanged program, played again and again,
gave one of two digests at the same two marks of `data/plays/cost.json`, by chance.

On a runner, 32 plays of one build (run 53291401740):

- the lab's digest was the same in all 32, so no save and no digest of a lab is in doubt;
- of the scene given to the optical pass only the table differed, at every frame from the first;
- with the process's addresses held still (`setarch -R`), six of six plays were the same;
- one thread (`LAB_THREADS=1`) still gave both, so it was not the order of threads;
- valgrind over the whole play (one thread, every 48th pixel) found no error, so no byte never set was read.

A body's shape tag says whether the rays kept through it still hold. `optics_compose` made it of the vessel's address in memory
(`fnv(&made, sizeof made, h)`, since November) and not of the vessel. The address is another in every process, and so were the
tag and the grid squares' signatures made of it. What differed in the kept state was two pixels' noise estimates, by about
0.02 % (Torch's dump). Why the picture turns on the tag only now and then is not established.

## What is done

- `glass::shape_key(vessel)`: a number made of the vessel's kind, its height, diameter, wall and floor, and every number of its
  outside's and inside's pieces, by field (a piece has bytes between its fields that nobody sets).
- `glass::shape_key_kept(vessel)`: the same, kept a thread by the vessel's place and serial, as the other answers worked out of
  a shape are. The place says only where to look; it is not in the key.
- The shape tag is made of it. A balloon's stays as it was: its four measures (Stage 1429).

The other hashes of `optics_scene.cpp` were read once for an address or for unset bytes: none found. They are of floats, of
doubles, of whole numbers and of structs of doubles alone.

Made anew, a key of 24 pieces takes about 0.4 microseconds (this Mac, at work on other things): 12 to 13 for 30 vessels. Kept, it
is made once a vessel.

## Tests

- `scene_every_run` (ctest; `tools/test_scene_every_run.sh`): one program plays the thirteen sample plays in four processes, and
  the scene given to the pass is the same in each, frame by frame (`chem_tool study pass --scenes`, which draws nothing).
- `test_shape_key_1953.cpp`: one vessel at two places in memory has one tag and one table; another vessel has another tag; and
  each of a vessel's measures and of its pieces' numbers, changed alone, changes the key.

With the address put back in the tag and nothing else changed (run 53295028720), `scene_every_run` fails, the scene another in
each of the four processes from the first mark, and so does `shape_key_1953.1` (189550 and 546832 for one vessel at two places).
With the mend both pass, and `pass_limits` too (run 53295065097).

The colours do not move. One build that takes the old tag or the new by a switch (run 53300857367; the switch is not on main) played every
sample play: at all 114 marks, each in double and in single precision, no pixel is apart in any bit, and every digest is the same. So
the chance difference of `pass_limits` does not show at that sampling (`--step 16 --every 6`).
