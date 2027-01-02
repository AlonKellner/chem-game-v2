# How a session works (Stage 1006: moved from CLAUDE.md, verbatim)

CLAUDE.md keeps one line for each rule below and points here. Read this before your first stage in a session, and
when a rule's line in CLAUDE.md is not enough.

## The target: landings per usage week (the user, 2026-12-23; Stage 1009)

What every session maximises is how many stages LAND on main in one usage week (Sat 01:00 UTC to Sat 01:00 UTC; extra
usage is off, so 100 % stops every session).

    weekly landings = min( by rate, by usage )
      by rate  = landed so far + (the recent landing rate) x (hours left to the reset)
      by usage = (landings so far per % of usage) x 100 %

- A fast day that burns the week's usage early does not count: if usage runs out three days early, the week is only what
  that usage bought.
- A frugal day that leaves usage unspent at the reset does not count either: unspent usage is lost.
- So: when the rate binds, land faster: unblock, queue, fix the train, don't wait. When usage binds, cut the cost of
  each landing (fewer calls, smaller context, cheaper subagents, no reruns).
- Only LANDED stages count: built, signed or queued ones count for nothing until they are on main. A stage held behind
  another, a record remade for nothing, a re-ask, a rework round, a fix forward of something that should not have
  landed: each costs usage and lands nothing.
- Judge a stage by how it raises that number, and report it the same way.
- `make efficiency`: the number now (`tools/efficiency.py`: the landings from main's merges, the land queue, the usage as
  the inbox last measured it; nothing written). The inbox measures it hourly (`--record --usage`: the log
  `~/Library/Caches/chem-game-v2/inbox/efficiency.log`).

## Runs on this machine, Godot, GitHub (from CLAUDE.md's Testing)

- **No session waits more than five minutes for this machine** (Stage 210, `docs/WORKFLOW.md` "Local runs and remote
  runs"): every build and test run takes the machine's slots (`tools/slots.py`); one that would pass `LOCAL_MOST_S`
  (300 s) is refused with its remote run said: run it with `make remote-check` / `make remote` and wait in the
  background. Only the GPU's runs (`LOCAL=gpu`) and what must read this machine (`LOCAL=only REASON='...'`) run here
  longer. Records are written here, but `make verify-record`'s digest records (each experiment's `.jsonl` and
  `.readings.jsonl`) are made on GitHub's runners and written back (the user, 2026-12-22, inbox q371 and inbox items 4
  of 21:20; Stage 801, byte for byte the Mac's); timing records (times, pace, points) and the sessions' records stay the
  Mac's, and a stage's records touch only its own experiments (Stage 816). **macOS on CI is the smoke in
  main's verification and nothing more** (Stage 263, the user), anything more on macOS by hand; since Stage 257
  the lab calls `chem::portable`, never libm (ctest `lab_no_libm`), so Linux checks the Mac's digests bit for bit.
- **A script that runs on Godot's own thread never waits unbounded**: every loop in `engines/godot/tools/` has a limit, and a windowed Godot started from a shell is given a time limit (`perl -e 'alarm 90; exec @ARGV' godot …`). An unbounded wait froze the window once. (Stage 516) Such a Godot runs under `tools/slots.py gpu`, which shows no window and takes no focus (`GPU_WINDOW=1`: shown).
- **GitHub is asked through one reader** (Stage 626): a session's own watch or loop on CI runs `python3 -I tools/ci.py gh ARGS...` (cached for every session, backing off at GitHub's rate limit, the conductor first), never `gh` in a loop; `make ci-reads` shows who asks how much.

## The stage workflow (from CLAUDE.md)

1. Spec first: the stage's section of `GAME_SPEC.md`, its invariants, its rows of `docs/DATA_SOURCES.md` verified
2. Tests, then the kernel green under `make check`; `make gate` before each commit (small green commits on a branch)
3. The lab layer, the C API, the hosts, as the stage needs
4. Records: a stage that says it changes no behaviour leaves every digest as it is. Where a digest moves, the record's readings judge it (`chem_tool bench SESSION --check RECORD`): every reading within its instrument's resolution, the record is made again and the readings that moved go in the stage's TDD; a reading beyond it is a behaviour change: (Stage 597, the user, 2026-12-19: land first, approve after) the record is made and its moved readings listed for the user (`make approvals`), the stage's own shown at its sign-off, and none waited for after it (a merge's or a train's re-record lands; one the user does not take becomes a fix-forward stage); any other golden changed (smooth, carry, estimates) waits for the user's approval as before
5. Docs: the stage's TDD doc (`docs/TDD_NN_<TOPIC>.md`, phase table), its CHANGELOG entry headed `## Unreleased
   (DATE, Stage N; ...)` (not GAME_SPEC's Version line: landing sets both), its lines in `docs/ARCHITECTURE.md`;
   the commit gate closes the stage (Stage 119; the user, 2026-12-22, inbox items 4 of 21:20: before its land a
   stage runs only its build, the tests its change reaches and its own experiments' records; the full smooth walk, ASan
   and the sanitizers, and the long tier run on main after the land, are attributed to their land, and are fixed forward
   by its owner at once; nothing is loosened; `make gates` or `AGAIN='why'` only when a stage wants them before it lands)
   (Stage 1599, the user, 2026-12-26) A stage that changes `native/core` runs every puzzle's and experiment's test on the runners
   before its ask: `make kernel-check` in the background, on the final commit (a branch's gate leaves out the entries over 10 s,
   and Stage 1393 broke puzzle 40 in one). `make ask` names the run; the inbox is warned where there is none that passed.
   (Stage 1786, the user, 2026-12-31) No stage needs a review before it lands, whichever model wrote it. What it changes or takes out of main's tests is listed by
   `make ask` and ruled on by the Judge, each place, before it lands. `make fail-first` and the gate stay. (Stage 1788, the user, 2026-12-31) The Judge may rule a test made
   looser `reasonable` where that is plain; never a record, a known wrong, a skip, a test of measured data or of an invariant: those stay the user's own words. What landed is
   read after, once main's full run and verify-main have reported (`make review-landed SHOW=1`: what is open), and **repairs come first**: while a blocker found in what a session
   landed is open, `make claim` gives it a number for the repair alone (`REPAIR=F12`), or for a stage of tools (`KIND=tooling`). A finding that is no fault: say why to Watch.
   (Stage 1789) A gate red only by tests known to fail
   on main has passed, for `make remote-check` as for the ask and the land: it names them, and they are not yours to mend. (The Judge, 2026-12-31) A stage
   not asked 8 hours after its first gate is cut: what works is asked and lands, the rest is a stage of its own; the Judge says where to cut. Until 1786:
   (Stage 1591, the user, 2026-12-26) A stage of Flow's, Puzzle's, Year1's or Speed's, or with a commit of a model other than
   Opus or Fable, needs a review that passes before it is asked: `make fail-first` (Stage 1697, beside the
   gate) and `make review` in the background on the final commit (some minutes; it uses the week's budget, so once the gate has passed: it refuses before, Stage 1639). Mend every blocker, answer each
   blocker and major in the file it names (mended, refuted, or a major left; and how), commit, gate, `make review` again
   (it reads what is new alone). (Stage 1767; the Judge, request 2043) A pass ends the rounds. After the first, ONE commit mends each major that
   a player can meet, that loses data or that weakens a test; the others may be answered 'left', with why; then the gate and `make review` once more. When that
   passes, `make ask` at once on that commit, its majors answered 'left': the ask names them, and the inbox says which are owed. A third read after two passes in a
   row, or a second one by Fable after its pass, is refused but for `WHY='...'` (the Judge's word, a merge by hand); a block starts a round, as ever. (Stage 1734, the user, 2026-12-29) A science stage's rounds are Opus's; once they pass, `make
   review` again has Fable read the final version whole, and after its pass only documents or main merged may follow. (Stage 1641) A stage that holds another's work not landed yet waits for that one's pass, merges the
   commit that has it, and is read for what it adds alone. A blocker you hold to be wrong: say why to the inbox, which alone may override it.
6. The sign-off is asked of the inbox (Stage 599, the user, 2026-12-19), not of the user in the session: `make ask
   SUMMARY='...'` (what the stage does, what moved, what to look at: `LOOK='cd <worktree> && make run'`, `QUESTION=`,
   `EVIDENCE=` pictures), then `make ask-wait` in the background. (Stage 1323; the inbox, 2026-12-25) A behaviour stage's ask takes
   the passed ARM pace job of its gate on the very commit asked for `make pace-hold`: ask once that gate has passed; it says
   where the Mac's hold is still wanted (a close count, the week's sample). The inbox session signs it off on the user's behalf,
   rejects it (its why: fix and ask again), or brings it to the user, who tests interactively (or reviews the headless
   report). (Stage 737, the user, 2026-12-22: "Proceed with your recommendation about Flows proposals") One brought to
   the user with the inbox's provisional recommendation is gone on with at once: `make ask-wait` exits 0 and says
   PROVISIONALLY; commit the sign-off and land (an overrule after is a fix-forward stage); a question goes on with the
   option given. Where a look is asked, start `make play-ready` in the background first: the user never waits on a build.
   Every other question for the user goes to the inbox first too (Stage 609, below). At the sign-off,
   `make land` (in the background) queues the stage: the train's CI full gate is its one full gate (Stage 306; `make
   pre-land` is optional), or (Stage 771, the user's yes) none: a branch whose own gate passed lands alone where that verdict
   holds on main. Trust it and go on: a train's failure is fixed on the branch and queued again, no new
   sign-off; a failure found on main after a land is fixed forward by a new stage, never by a revert. The remote is
   cleaned up (Stage 726): a landed branch is deleted there by the train; `make branches` lists the rest
7. Failing interactive tests become automated tests; fix and re-run until all pass

**The user reads the inbox session alone** (Stage 617, the user, 2026-12-20: "by default I will no longer read sessions
except for the Inbox session"). Never assume the user reads your session: write nothing there for them to act on.
Everything for the user goes to the inbox, which decides on their behalf or relays it: sign-offs and questions by `make
ask`, anything else (a finding, a status, a warning, a problem) by SendMessage to "Judge", the session that answers it (Stage 1661; "Inbox" until it has switched names). Only when the inbox points
the user to your session do they talk to you there.

**Every question for the user is asked of the inbox first, and waited for** (Stage 609, the user, 2026-12-20: "everything
should first get your own opinion before it comes to me"). Not only sign-offs: a design choice, an option, a look, a
"proceed?", anything AskUserQuestion would ask. `make ask KIND=question SUMMARY='...' QUESTION='the options, your
recommendation' [LOOK='cd <worktree> && make ...']`, then `make ask-wait ID=n` in the background (Stage 747: everywhere here, the Bash tool's
run_in_background, never `&`, whose end wakes nobody; the hooks refuse it). Exit 0: answered (by
the inbox on the user's behalf, or by the user through it); go on. One the inbox brings to the user is still waited for,
unless it gave a provisional recommendation (Stage 737): then go on with it; the user answers through the inbox. (Stage 614) Once `make ask-wait` says signed, commit
the sign-off and `make land` at once: the land waits for the branch's gate itself. **Whenever you say you are
waiting, name on what**: the inbox's request N (open or brought to the user), a run's URL, or the user's answer to a
question the inbox gave them. Never "waiting" alone.
**Always be working** (the user, 2026-12-22, inbox items 4 of 21:20: "Sessions should always work on something"): waiting
is not work. While a stage waits on the inbox, a train or a run, build the next item of your backlog in another worktree
(from main; stack only where the code needs it), and check your branches' land state (`make land-status`) each time you
wake. An empty backlog is told to the inbox at once. (Stage 617, the user, 2026-12-20) **When your backlog is empty**
(nothing claimed and building: only waiting on the train, or a track ended), tell the inbox: `make ask KIND=question
SUMMARY='no active work: <what is queued or landed>' QUESTION='next? <your proposal, or that your track is done>'`, and
wait. The inbox gives you the next work or tells you to stop (the user then closes the session), or brings it to the
user. Start no new work of your own after a track ends.
**Keep your status line** (Stage 629): `make status DOING='...' WAITING='...' WHO=<your session's name>` in your
worktree whenever what you do or wait on changes (WAITING named as above); `make sessions-status` shows every
session's, with its branch's train and open inbox requests, so the inbox sees all of them without asking.

**No stage is complete without its sign-off: the user's, or the inbox's on the user's behalf (`make ask-wait` says
which).**

Commits: `Stage N: <behaviour sentence>` on a branch; the sign-off a commit `Stage N: signed off by the user ...` (or `by
the inbox, on the user's behalf (DATE; inbox request R)`);
then `make land` (docs/WORKFLOW.md, "Landing") merges it to `main` as `Merge Stage N: <summary> (GAME_SPEC x.y.z)`.
A land passes the fast tier; main's full verification runs after, once merges stop for half an hour and the machine is quiet
(`tools/verify_main.py`). **When make prints `!! main's verification failed`, fix it on a branch and land the fix.**

**Fresh starts (Stage 1924).** Every session may start afresh at a stage boundary once its memory is full, by `inbox/fresh_start.sh NAME` and the handover it wrote,
with the same permissions as now (the user, 2027-01-02T09:20:14Z: "Questions: Recommendations approved"; before it seven sessions, 2026-12-28).
