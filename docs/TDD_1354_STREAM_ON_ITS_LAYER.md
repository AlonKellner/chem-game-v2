# Stage 1354: a pour's stream on its vessel's own layer

## The request

Main's smooth walk (SM1) has a row in sulfate's step 15 ("Until it has run through"): body 12, the thin stream from the
beaker still held over the crucible, goes from faint, as if behind glass, to bright, at once. A new SM1 row is made smooth in
its stage, never recorded (Watch's list; this session's backlog).

## The cause

A vessel's glass and its pour's stream took their layer (the hand's, nearer the eye, or the bench's) by two rules
(`ui_compose.cpp`):

- the glass: in hand (`hand_has`: carried or moved, and risen clear), the pour panel's, held over another by a command
  to pour (on the bench, `pours_into`, upright), or let go and not yet in its place (`lands_in_hand`);
- the stream: the vessel being dragged while moved or carried; any other only when held over another by a command.

After the hand's pour (the rest of the solid tipped from the beaker, step 14) the beaker stands held over the crucible,
`pours_into` set, still the drag's but neither moved nor carried. Its glass was on the hand's layer (held over by a
command) and its stream on the bench's, behind that glass, read through it: faint. When the hand let go of it (the drag
cleared), the stream's rule took the command's clause and the stream was on the hand's layer at once: bright.

## The mend

One rule, `Impl::nearer_eye(index, rect)`, the glass's own, used for the glass and for its stream. GAME_SPEC §12.3 (a
pouring vessel and its stream are a layer nearer the eye) says the stream is always on its vessel's layer.

## Tests

| Test | What it holds |
|---|---|
| `stream: a pour's stream is on its vessel's own layer at every frame, sulfate played as a person plays it to its washing (Stage 1354)` | each frame of sulfate's person run to its 15th step, every `ID~stream` body's layer is `ID`'s; failed first on main |

## Records

No lab record moves (the screen's composition only). The SM1 row is gone in the walk of sulfate on the branch, not
recorded.
