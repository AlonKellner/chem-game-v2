# TDD 1861: the clipboard pastes into every text field

The user, 2027-01-01 21:13Z: "The game should support pasting from a clipboard".

**What the player sees** (GAME_SPEC §13.3, Pasting). Ctrl+V or Cmd+V in any text field types what was copied.

**How.** `Ui::paste` asks which field is being typed in (`Impl::field_typed`, in `Impl::type`'s own order), makes the text one line of the
signs that kind of field takes, and types it, a character at a time, through the field's own rule. So the lengths, the searches that answer as
one types and a field's first key that replaces what it showed are not written twice, and a journal and a recorded tutorial hold it as typing:
a replay needs no clipboard. The host reads the clipboard at the press alone (never otherwise), once a press, however long it is held.

| kind | fields | signs |
|---|---|---|
| plain | the searches, a vessel's own label, names, a formula, a timer's m:ss | the keyboard's; H₂O is H2O |
| words | the author's texts, a writer's words, a goal's name | any the font draws |
| number | a note's value, the calculators, a report, a prediction, a pour's amount, a supply, a part's editor | one number |

**Chosen.**
- A number is taken whole or refused. "0,5" typed without its comma would be 05 and "1e3" in a field without powers 13: wrong by a power of ten
  and easy to miss. What the field held then stays.
- With no field the text is dropped, and said: single letters are keys (m the sound, z asleep, s a shake).
- A field takes no cursor, so what is pasted goes at its end, as what is typed.

**Left out.** Copying out of the game, and choosing part of a field's text: not asked. A browser may refuse the clipboard to the web build; the
press then says it holds no text.

**With it, a test's mend.** `hover outline: on a busy bench ...` (Stage 1749) was red in main's sanitizers and now and then in trains: it needs
frames kept short, and had them only where the machine's step outlasts a frame. `Ui::hold_steps` has a batch count as running, so the case is
reached on any machine; every check stands. The same line in `test_tables_front.cpp`'s case of that kind. No host calls it.

Tests: `test_paste.cpp` (a case a kind of field, numbers, no field, the journal, and one at a person's pace: what was pasted is drawn in every frame);
`capi/smoke.c` (a sign pasted after the typed one and taken off again); the Godot host's
(`test_host_smoke.gd`): Ctrl+V types no "v".
