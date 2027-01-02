# TDD 1870: F5 saves the situation for a report

The user, 2027-01-01 21:03Z: "How do I export a situation for you to inspect now that I don't have the debug view access?" Until now a fault seen in
play left nothing unless the debug panel was open or the closing question was answered Keep.

**What the player does** (GAME_SPEC §13.9, A report). F5, or "save the situation for a report (F5)" at the foot of the clock's menu. The corner says
"situation saved:" and the folder for eight seconds.

**What is in the folder.** `lab.json`, the resume point the debug panel's export gives (the lab, the screen's work, and what stopped the lab, if it
stopped); `screen.png`; `journal.jsonl`, the session's from its first frame, so that what led there can be replayed; `about.txt`, the build, the
bench, and what of these could not be made.

**Chosen.**
- The key only reads: no step, no record in the journal, no change of the lab's digest. Side by side, in the closing question or with a
  tutorial holding the clock it works as well; while a replay is watched it does nothing (that is not the player's lab).
- While a pour that runs beside the frames goes on, the folder is written at its end.
- The last ten folders stay; of an older one only the four files written here are removed, so a file a person put beside them is never lost.
- A hidden bench's file holds what is hidden, as the debug panel's export does: it is for who looks into a fault.

**Left out.** Keeping the last games' journals without asking: the user chose on 2026-12-05 that a journal is kept only with their approval, and
only they change that. Sending a report anywhere: the folder stays on the machine.

The first picture of the built screen found the corner's line running off the right edge, its folder's name cut: it was cut by a count of letters.
It is cut by its width now, for the frame log's files too (`said_line`), and a test holds it on the screen for three paths.

Tests: `test_situation.cpp` (running, paused, a hand full: given once, opens as it was, nothing changed; the menu's line and the corner);
`test_host_smoke.gd` (the folder, the ten, a folder that is no report).
