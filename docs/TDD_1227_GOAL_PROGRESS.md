# Stage 1227: a goal's progress

Puzzle system 2 (goals and judging: "vessel progress bars") and R-UI-4 ("tutorials and puzzles give goals their bars;
green and checked at 100 %"). The inbox's answer to q1084 4(a): the lab computes progress, Screen draws it. This stage
is the lab's half; the bars are Screen's (T-UI-2).

## What it does

- `Goal::progress` (GAME_SPEC §13.5), 0 to 1, set each step in `detect_goals` and after `Lab::load` (derived, not
  saved).
- Each term is measured from where its quantity was first read: `GoalTerm::started` and `from`, set at the first
  reading (a bench vessel's goal at the bench's opening; a slot's at its first hand-in) and saved with the term
  (history). Its progress is `(value - from) / (target - from)` clamped to 0..1, 1 where it is met: the target is its
  value (at least, above, at most, below) or the nearer bound (between); outside two values is met or not. So a cup at
  the room's 20 C asked for above 40 C stands at 0, not at a half, as a ratio would put it.
- The goal's progress is its least term's (the one furthest from done). A goal held for a time (Stage 1169) is half its
  terms' and half its time held. It is 1 only when the goal is met, held below it otherwise, so a bar is never full and
  green before the goal is; 0 with nothing to read.

## Tests

`native/tests/game/test_goals.cpp`: the warm bench's goal (water and above 40 C) at 0 with an empty slot; the cup
handed in at the room's 20 C, its term begun there, its progress under 0.05; heated to 30 C and handed in again, about a
half, begun where it was first read; a save and load keeps where it began and gives the same progress; a held goal at
45 C half, after 30 s of its minute three quarters and under 1, met at 1. The goals' older save tests (Stages 17, 1169)
hold with it.

## Records

No record moves: goals are not digested. No JSON Schema moves: the save's holds its goals as an object.
