# Stage 1985: the game lets its sound go before it ends

The user's own game said as it closed (2027-01-02): "WARNING: 1 ObjectDB instance was leaked at exit". The Judge asked for the object, a mend in the host, and a check
that holds it.

**The object** is the sound's playback (`AudioStreamGeneratorPlayback`). Headless and verbose, on a folder of its own, the game was opened and closed 18 times: all 6
runs with its sound playing left it, none of the 12 without did. Pasting, F5 and opening a puzzle make no difference, so it is not the clipboard (Stage 1861), F5
(Stage 1870) or the kept journals (Stage 1942): it has been so since the lab has sound (Stage 715), each time a player closed the game.

**The cause.** A stopped player's playback is let go by the engine only once its mixer has run again and a frame has passed after that: 3 to 15 frames here. The game
stopped its sound as it left the tree, in its last frame.

| What | Was | Is |
|---|---|---|
| a player's close (`ChemLab::quit_game`) | the tree quits at once | the sound is stopped, and the tree quits once the playback is ours alone, 0.5 s at most |
| closed while asleep | quits at once | the same way: a closing game does not rest |
| the suite's check for what is left at exit (`run_tests_parallel.sh`) | read only the plural, "instances leaked": one object left passed | reads one as well as many |

## Tests

`tools/own_user.py --try` (run by the Godot suite): the game itself, its sound playing, says as it ends that its sound was let go, and nothing is left. What the engine
leaves goes by its threads' time in so short a run (on the build before, one run of two said so), so the host's own word is the check. With the wait taken out it fails.
Closed 9 times after a longer play: 0 of 9 left it, 9 of 9 on the build before. `own_user.py --self-test`: the engine's words for one
object and for many are both read.
