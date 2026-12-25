# TDD 1422: the conductor started again

Tooling only: `tools/train.py`. No behaviour of the game, no record and no limit changes. The inbox agreed to it on
2026-12-25: inside the repository's tooling, no setting of the machine.

On 2026-12-25 this Mac was restarted. The conductor ended with it: its log's last line is of 17:16, and at 18:21, when it was
started by hand, 24 branches were queued. Nothing starts it but a land (`make land`) or a land's own wait, and those had ended
with the restart too. Every make already said so (`stalled_banner`, Stage 318); none did anything about it.

**The change**: where that banner finds a queue with work, no conductor running and the oldest entry past its grace, it starts
one (`started_again`) and says so.

- One at a time: `start_conductor` asks `conductor.lock`, and a second conductor ends at once, as before.
- Once in 10 minutes on this machine (`START_AGAIN_S`; `land/conductor_started_again` keeps when). A conductor that keeps
  ending on an error is so not started at every make; the banner goes on saying its last line.
- Not on GitHub's runners, and never for a queue handed to the function, as the tests do.

**What it does not do**: with no make at all after a restart nothing starts it. The sessions' first act on waking is a make.

**Test** `self_test_1422`: an empty queue, a young one and one that a conductor runs start none; a stalled one starts one, a
minute later none, after the while one more; a start that failed is not said nor counted.
