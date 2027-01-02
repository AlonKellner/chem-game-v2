# TDD 1867: a simple name for each reaction

The user, 2027-01-01T20:59:37Z: each reaction is to have a simple name, just like the compounds have. Request 2303 (the Judge, on the
user's behalf) took the rules below from ten samples.

## 1. The names

`data/reaction_names.json`: each of the 207 reactions of `data/reactions.json` and the 102 the tables make (a substance's changes of phase, the salts' precipitations, the metal ions' hydrolyses), forward and backward (the kernel runs any of them
past its equilibrium, so each needs both). At most 28 characters, none twice, in the words of `data/names.json` where a substance
has an everyday name. Written by hand; the game's own words, no source.

| kind | says | small word |
|---|---|---|
| crystals, both ways | Table salt crystallising / dissolving | crystallisation / dissolution |
| a solid out of a mixed solution | Silver chloride clouds out | precipitation |
| a solid in acid | Chalk and acid; Acid dissolves rust | acid dissolution |
| a metal for another | Zinc swaps with copper; where it coats, Silver plates the copper | displacement |
| a metal in acid | Magnesium fizzes in acid | displacement |
| a liquid to vapour, and back | Water evaporating / condensing | evaporation / condensation |
| burning | Natural gas burning | combustion |
| by hand | Rusting; Acid and base cancel out; Iodine turns starch blue | |

Five reactions are one to the eye, iron(II) going to rust in air by five ways of its rate: they say where (in base, in soda).

## 2. A sign's name

A sign is a net of several reactions. It is named by the one that is no mere step: a step is an acid giving up its hydrogen, a gas
dissolving, a part joining an ion. It is the one that says most of the
sign's own equation: the most of its terms, the same way, water and its ions counted last; then the one that turns most.

The one that turns most, by itself, is no rule. The fast equilibria are solved together, and what each turned is told for an
independent set of them, any that will do. Chalk in hydrochloric acid is told as neutralisation, carbon dioxide leaving, carbonic
acid, bicarbonate and chalk dissolving: its reaction with the acid is not among them, and by turns it was "Chalk dissolving". So every
equilibrium whose species the sign's reactions all touch is asked beside its own.
Baking soda and vinegar are steps alone; the
one of them that says both, carbonic acid forming, is marked as no step that way ("Acid and baking soda").

A name shown stands 2 s (`NAME_HOLD_S`) before another of the same sign takes its place.

## 3. Hidden

`products_hidden`: the kind's name and word ("Something clouds out"). No kind names a substance; a test holds each to every name of
`data/names.json`. A secret bench: nothing, as before.

## 4. Tests

`test_reaction_names_1867.cpp`: every reaction has its names, each within its length, none twice; no kind gives a substance away; four
cups named by what is in them; the two seconds; the panel and the tree, open, hidden and secret.
`test_reaction_signs_screen.cpp`: five of its lines changed, each since the label begins with the name now.

## 5. Left

The pills over the icons (row reactionrows, Screen) and the reaction's own page (row reactionpage) take the name from `name_of`.
