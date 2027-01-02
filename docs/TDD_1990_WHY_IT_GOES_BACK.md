# TDD 1990: why a reaction goes back

The Judge's yes, 2027-01-02, to a question of Stage 1873's. A reaction's page had one text for "why it happens", written of the reaction as the tables have
it: salt dissolving was told mostly how crystals grow.

- `data/reaction_names.json`: each of the 19 kinds has `why_back`, in words true of every reaction of it; a reaction has its own where its kind's is not.
  Eleven do: chromate and EDTA's four are written taking a hydrogen ion, so backward they give one up; ammonia in water; the two peroxide and chlorate
  breakdowns that give out heat, perchlorate, magnesium nitride; ammonium chloride's smoke. None holds a number, so none needs a source.
- The page (`ui_compendium_page.cpp`): of a row that ran backward, WHY IT HAPPENS is that text, and the table's own stands under it as WHY THE OTHER WAY
  HAPPENS, for it often tells of both. A row that ran forward is as it was. Where the bench hides its products the page tells neither, as before.
- Only the lab's words: no kernel, no record, no digest.

## Tests

`test_reaction_back_1990.cpp`: every reaction of the tables has a text; an acid's step that takes a hydrogen ion as written never has its kind's (the check
fires if one of the five loses its own); and with the game's own presses, salt dissolving tells both in their order, chalk in acid its one.
