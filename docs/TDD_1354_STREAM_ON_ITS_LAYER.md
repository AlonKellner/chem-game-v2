# Stage 1354: a pour's stream on its vessel's own layer

## The request

Main's smooth walk (SM1) has a row in sulfate's step 15 ("Until it has run through"): at 111.29 s of the screen's
time a thin stream into the crucible goes from faint to bright at once (main: "the screen's own", by 7.4, one tile).
Taken from this session's backlog as the "liquid stream layer flip".

## What was found

A vessel's glass and its pour's stream took their layer (the hand's, nearer the eye, or the bench's) by two rules
(`ui_compose.cpp`):

- the glass: in hand (`hand_has`: carried or moved, and risen clear), the pour panel's, held over another by a command
  to pour (on the bench, `pours_into`, upright), or let go and not yet in its place (`lands_in_hand`);
- the stream: the vessel being dragged while moved or carried; any other only when held over another by a command.

Played as a person plays sulfate, the two disagree: in step 4 the pipette's stream was on the bench's layer while its
glass was on the hand's, behind its own glass for a frame. GAME_SPEC §12.3 has a pouring vessel and its stream on the
same layer.

## The mend

One rule, `Impl::nearer_eye(index, rect)`, the glass's own, used for the glass and for its stream.

## Tests

| Test | What it holds |
|---|---|
| `stream: a pour's stream is on its vessel's own layer at every frame, sulfate played as a person plays it to its washing (Stage 1354)` | each frame of sulfate's person run to its 15th step, every stream body of a vessel (`ID~stream`, `ID~tailN`, `ID~footstreamN`) is on `ID`'s layer; failed first on main (the pipette, step 4) |

## Records

No lab record moves (the screen's composition only).

## Open: sulfate's step 15 row is not a layer's

The row stands on the branch (walked on 1ddf08c9a: body 43, by 7.8, one tile at (1056, 672), at the same 111.29 s; its
picture is main's: the stream's whole length faint, then bright). What it is not:

- a layer flip: logged frame by frame, the beaker's stream and its glass are both on the hand's layer from 111.20 s
  and both go to the bench's at 111.42 s (the hand lets go: main's own beaker row by 6.9 at 111.425);
- the stream body's own vectors: dumped frame by frame (111.15 to 111.45 s), its front falls to the crucible by
  111.30 s (4 to 92 px tall) and its haze thins as its volume grows (701 to 18 per cm), each a few frames' change; across
  111.283 to 111.300 s, the frames the walk's 111.2917 lies between, nothing of it moves by more than 4 %.

Left to look at: the stream's path, held apart from its body (its tube's points and radius, `stream_tubes`): its form is
the latest aloft bit's (`exit_of`: that bit's ml over its seconds), a rate that steps as each lab step's bit begins, which
would be a change at an instant the walk bisects to nanoseconds. Easing a stream's form between bits is a change of its
own, for a stage after this one.
