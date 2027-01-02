# Stage 1963: no run of a tool takes the focus

The user, 2027-01-02: "Something which runs tests opens godot windows which steal the focus. There should be a guarding mechanism [...] Can you
please make sure that everyone's using it properly?"

## What was found

Stage 516 made a Godot that shows no window and takes no focus, and `tools/slots.py gpu` gives it to what it runs. `tools/slots.py run --kind gpu` did not:
it gave the GPU's name and the real Godot. macOS's own log (launchservicesd, "SETFRONT") has five such windows on 2027-01-02 between 12:30 and 13:23 UTC,
each at the second a run named "shot" began in the worktree stage-1940:

| At (UTC) | The run |
|---|---|
| 12:30:01, 12:35:57, 12:36:08, 13:03:14, 13:22:31 | `slots.py run --kind gpu --name shot`, stage-1940 |

## What is done

- **Every door quiets its Godot** (`slots.py` `run`, `quiet_godot.quieted`): `gpu` as before, and `run` of every kind, alone or inside another. Where the quiet one
  cannot be built, a Godot with a window is refused (`guard`); it was shown, with a warning. `GPU_WINDOW=front`, at a person's asking, is the one way out.
- **By hand** (`session_hooks.py` `godot_by_hand`, where the sessions' commands are already read): a session's command that starts a Godot with a window is refused,
  with the command to run instead. So is one through `slots.py run`, since a branch from before this stage still shows it; `gpu` is quiet in every branch.
  What only speaks of Godot goes on. No setting and no permission is changed.
- **A watch** (`fronts.py`, `errors.py` `focus_taken`): once an hour the error ledger reads that log. A Godot that came to the front and is not the person's own game
  is a row, with the run it was in, its worktree's session the owner. The person's game is known by three things: it runs with a window and no script; it was
  seen so at a read of the ledger, which comes every few minutes; or `make run` had just looked at its build.
- `make minimise-probe` tests a window in front, so it takes the focus over and over: it is not run but with `GPU_WINDOW=front`.

## Tests

- `slots_self_test` (`self_test_1963`): a program that asks for the front as Godot does, run through gpu, run --kind gpu, run --kind test, and a door inside
  another, by its name and by its path: no window, not active, no key window. With `run` as it was, it fails at run --kind gpu. It first asks which Godot the
  door gives, so that a door left open is found without a window.
- `session_hooks_self_test`: 20 commands refused, 22 let go. `quiet_godot_self_test`: no compiler, a window refused. `fronts_self_test`, `errors_self_test`.
- `fronts.py` on the log of 2027-01-02 finds the five, each with its run.

## Left out

- A script file that a session writes and runs, with a Godot in it outside `slots.py`: the hook reads commands, not files. The watch tells it.
- A game played from a folder whose `make run` is older than this stage, for less than the few minutes between two reads of the ledger, is told as a theft.
