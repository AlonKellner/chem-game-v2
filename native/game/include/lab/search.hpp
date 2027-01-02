#pragma once
// Search in Supplies and in Storage (GAME_SPEC §13.1, Stage 61), pure: an item's keywords, and whether a query
// matches them. A query's words, in any order and any case, each one keyword's: its start, a part of it, or (Stage 225)
// a slip or two of spelling from its start. Every search of the game is this one (Supplies, Storage, the experiments'
// list, the author's palette).
#include "lab/lab.hpp"
#include "lab/limits.hpp"

#include "chem/species.hpp"

#include <nlohmann/json.hpp>

#include <string>
#include <string_view>
#include <vector>

namespace lab::search {

// What an item is called by (lowercase, each word of a name apart and whole):
// - what it is: its id and label; its kind (vessel, burner, balloon, stopper, balance, thermometer, camera, viewer,
//   spectrophotometer); its glassware ("conical flask") and its capacity ("250", "250ml");
// - what it holds: each species' id and its words, its formula, its phase (solid, liquid, gas, dissolved, solution);
//   "empty" when it holds nothing but air;
// - what it is made of: its wall's species (glass, latex, polystyrene foam);
// - what it is for: the goal on its slot (Storage), and the slot's number;
// - its state: hot (over 40 C), cold (under 10 C), boiling, sealed, stoppered, broken.
// (Stage 1170) secret: not by what it holds
std::vector<std::string> keywords(const ItemView &item, std::string_view goal = {}, bool secret = false);

// (Stage 256) a substance that is the room's air in an item whose gas is `gas_mol`: its nitrogen and oxygen; its carbon
// dioxide, a thousandth of the gas at most (Stage 65); its water vapour, a tenth at most (the room's water, saturated
// to 46 C). What holds nothing else is "empty" (keywords), and in the cabinet's glass (themes::of).
bool room_air(const SubstanceView &substance, double gas_mol);

// (Stage 78) a text's keywords, as a name's are: lowercase, the whole and each of its words apart (an experiment's id,
// title and summary, for the experiments' list, GAME_SPEC §13.7)
std::vector<std::string> words(std::string_view text);

// (Stage 1860, GAME_SPEC §13.7) What stands on a bench as its file gives it, for the puzzles' list: each thing's label and what is
// written on it, its kind and its glassware by the words a person looks for them with, what it holds by every name data/names.json
// has for it and by its formula, the gear to wear, and the reference tables offered. What LIMITS keeps secret of a vessel (its
// contents) is not told, nor is any thing's id, a goal, a hint or a name asked of the player.
std::vector<std::string> bench_words(const nlohmann::json &bench, const Limits &limits, const chem::SpeciesTable &table);

// true when every word of the query matches one of the keywords (`word_matches`); an empty query matches everything
bool matches(std::string_view query, const std::vector<std::string> &keywords);

// (Stage 225) how near a query is to the keywords, every word matching (0 the nearest, -1 a word matching none): the sum
// of each word's nearest `word_rank`. The experiments' list is in this order, the catalogue's among equals.
int rank(std::string_view query, const std::vector<std::string> &keywords);

// (Stage 225) one typed word (lowercase) and one keyword, how near: the keyword itself 0, one it starts 1, one it lies
// within 2, a slip or two from one of its starts 2 + its slips; no match -1 (`word_matches`)
int word_rank(std::string_view word, std::string_view keyword);

// (Stage 225) one typed word (lowercase) and one keyword: the word starts the keyword; or, three characters or more and
// from a letter, lies within it; or, its first letter the keyword's, is within its slips (`slips_allowed`) of one of the
// keyword's starts, a letter put in, taken out, changed or two neighbours swapped each one
bool word_matches(std::string_view word, std::string_view keyword);

// (Stage 225) the slips of spelling a typed word is allowed: none under five characters or with a digit in it, one to
// seven, two from eight
int slips_allowed(std::string_view word);

// (Stage 225) the fewest edits that make `word` the start of `keyword` (insert, delete, change, swap neighbours); above
// `most` it is most + 1
int edits_to_a_start(std::string_view word, std::string_view keyword, int most);

} // namespace lab::search
