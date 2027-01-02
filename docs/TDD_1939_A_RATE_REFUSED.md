# Stage 1939: a drain's rate refused is never passed over

**Why.** A drain takes no rate once a step has begun: `World::set_drain` refuses. The lab did not read the refusal, and a new drain's rate is "all there is". So a tap used a second time let
its whole main of 90 L out in one step (Stage 1894), and a cracked vessel's leak let everything through (Stage 1902). Each was mended where it was found. Owed to the Judge since Stage 1894: a refused
rate stops or says so, and never runs as "all there is".

**Now.**

- **Shut.** A drain joined in a step under way (`World::connect_drain`) has the rate 0 until it is given one. Joined between steps it is as before.
- A funnel, a burette or any other outlet stood on a vessel is joined shut until `set_outlets` gives it its rate. This one was hidden: after an `attach`, a `tip` elsewhere before any time
  passed put the rate off a step, and for that step the funnel stood at "all there is". This stage's first gate showed it (`test_aloft_boundary.cpp`, whose funnel is empty, so nothing ran).
- What falls through the air (`aired`) waits a step too where its last landing left that drain at "all there is".
- **Read.** `set_drain`, `set_drain_from` and `set_drain_carried` are `[[nodiscard]]`, and the lab is built with that as an error: a call that passes the refusal over does not build.
  The lab's calls go through `drain_set` (`lab_impl.hpp`). Refused because a step is under way, a drain keeps for that one step the rate it had, as it always did; any other refusal is a
  fault: a debug build stops, a release build reports it.

**Left as it was.** A condenser over its beaker lets all through: that is its rate. An overflow's last film (`lab_brim.cpp`) that lands at "all there is" keeps that for one step where a command comes between.

## Tests

- `test_phase.cpp`, "a drain joined in a step under way is refused its rate and stays shut until it is given one, never all there is": 90 L over a sink. On main the drain's rate is "all there is" and the main runs out in one step.
- `test_drain_shut_1939.cpp`: a funnel with water in it stood on a flask, salt tipped elsewhere, one step: what ran is a step's filtering, not all of it.
