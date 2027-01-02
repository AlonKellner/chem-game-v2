# Stage 1939: a drain's rate refused is never passed over

**Why.** A drain takes no rate once a step has begun: `World::set_drain` refuses. The lab did not read the refusal, and a new drain's rate is "all there is". So a tap used a second time let
its whole main of 90 L out in one step (Stage 1894), and a cracked vessel's leak let everything through (Stage 1902). Each was mended where it was found. Owed to the Judge since Stage 1894: a refused
rate stops or says so, and never runs as "all there is".

**Now.**

- **Shut.** A drain joined in a step under way (`World::connect_drain`) has the rate 0 until it is given one. Joined between steps it is as before.
- **Read.** `set_drain`, `set_drain_from` and `set_drain_carried` are `[[nodiscard]]`, and the lab is built with that as an error: a call that passes the refusal over does not build.
  The lab's calls go through `drain_set` (`lab_impl.hpp`), which says a refusal: a debug build stops, a release build reports it and goes on, the drain as it was.
- A pour begun after a command's transfers asked for the rate 0 and was refused. It asks no more: its drain is shut already, and `step_pours` gives it its rate at the next step.

## Tests

- `test_phase.cpp`, "a drain joined in a step under way is refused its rate and stays shut until it is given one, never all there is": 90 L over a sink. On main the drain's rate is "all there is" and the main runs out in one step.
