# TDD 1029: a notice told again folds into one line (Stage 1029)

The inbox, from a playtest of Stage 802 (bumping), 2026-12-23: dry-boiling acid in a beaker for about twelve lab minutes
put over 180 "the beaker bumped at N s" lines in the notices panel, pushing the older notices far down. Asked: repeats
of one notice on one vessel fold into one line with a count and the latest time, as a general rule for notices, with a
test.

| Phase | What | Status |
|---|---|---|
| 1029.1 | `notice_kind` (the words, each figure one '#', the count left off) and `notice_times` | Done |
| 1029.2 | `Lab::Impl::note`: told again of one item at one level in the same kind of words, the one before taken out and the new one last, "(N times)" after its words | Done |
| 1029.3 | Its tests: the kind and the count; a writer's hundred notices one line, another item's its own, the notice part hearing the last, saved and loaded counting on; Stages 16's and 28's writers written twice now one line | Done |
| 1029.4 | Records: its gate on GitHub's runners (run 51417395944) passes, every golden record and session the same | Done |

## The rule

GAME_SPEC §13.4, "Told again". General, not the bump's own: every notice the lab writes passes through `note`. The
count is in the words (" (N times)" at their end), so a save, the panel, the report and the C API carry it with no new
field; a save made before reads as it was (no count: once).

The folded notice comes last and is new: `notices_read` (what the notice parts have heard) steps back past the one taken
out, so a notice part hears each time it is told again, as before.

## Not done

A count of how many times a notice part heard it; folding notices of other items alike ("three beakers bumped").
