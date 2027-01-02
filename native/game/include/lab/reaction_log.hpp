#pragma once
// The notebook's reaction log (Stage 1173, GAME_SPEC §13.29 The reaction log and the metal chart): each net process the
// player has seen running, once: a reaction sign (§13.24) running for a vessel on the bench. Its equation as the sign
// writes it, its heat, the vessel and the lab's clock where it was first seen; kept with progress (chem-progress/1's
// "reactions"), shown in the notebook's "reactions" tab as text in runs (§13.25), its arrow a drawn mark.
#include "lab/lab.hpp"
#include "lab/text_spans.hpp"

#include "chem/species.hpp"

#include <nlohmann/json.hpp>

#include <cstdint>
#include <optional>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace lab {

// (Stage 1514, R-LESSON-2) what the bench a row was seen on kept from the player: nothing; what it makes (a puzzle's
// "products_hidden", §13.24); or everything (a secret bench not yet solved, Stage 1170: no substance named)
enum class Hidden : uint8_t { None, Products, All };

struct LoggedReaction {
	std::string equation; // as its sign wrote it (§13.24: in formula units where it gives them, else in ions)
	std::optional<double> heat_j_mol; // per mole of the equation as written (negative: it gives heat); none: not known
	std::string vessel; // where it was first seen: the vessel's label, else its id
	std::string bench; // the experiment it was seen in ("": the free lab)
	int64_t ticks = 0; // and when: the lab's clock then
	// (Stage 1488, §13.28) the species it takes and makes, by id, as its sign names them (signs::species_of: largest first,
	// a term under SHOWN_SHARE left out): the pages it is listed on. Empty in a row of an older file: read from its
	// equation's terms then (species_in)
	std::vector<std::string> takes, makes;
	// (Stage 1488) what its bench kept from view when it was seen; seen again on a bench that keeps less, lowered to that
	Hidden hidden = Hidden::None;
	// (Stage 1873, §13.28) the reaction that names its sign (ReactionSign::main) and whether it ran backward: what its page is opened
	// by. Empty in a row of an older file
	std::string main = {};
	bool backward = false;
	// (Stage 1873) the same reaction in ions, as its sign had it (ReactionSign::ionic): every term a species of the table, where
	// `equation` may write formula units. Empty in a row of an older file
	std::string ionic = {};
	bool operator==(const LoggedReaction &) const = default;
};

struct ReactionLog {
	std::vector<LoggedReaction> rows; // oldest first
	// (§13.29) each sign of a vessel on the bench that is running and in whole numbers, logged where its equation is not
	// yet (a sign in shares changes its numbers as its rates do: no one process); how many were. (Stage 1488) a row
	// logged with what it takes and makes and what the bench kept from view (LabView::secret: All; products_hidden:
	// Products); one logged already, seen on a bench that keeps less, has its `hidden` lowered (counted as none added)
	size_t see(const LabView &view, const std::string &bench);
	bool has(std::string_view equation) const;
	bool operator==(const ReactionLog &) const = default;
};

// chem-progress/1's "reactions": each row {"equation", "heat_kj_mol" (null: not known), "vessel", "bench", "ticks"}, oldest
// first; (Stage 1488) and "takes", "makes" (species' ids) where it has them, "hidden" ("products", "all") where it is not
// none, so an older file is written back as it was; read back, false with the reason for what is not one
nlohmann::json log_json(const ReactionLog &log);
bool log_from_json(const nlohmann::json &rows, ReactionLog &out, std::string &why);

// (§13.29) an equation as §13.24 writes it ("CaCO3(s) + 2 HCl(aq) -> CO2(g) + CaCl2(aq) + H2O(l)", an ion's charge as
// chem::written puts it: "Ca2+", "SO4 2-") as runs at the line's level: each formula's counts lowered and its charge
// raised (typeset::formula_runs), its phase after it, a coefficient glued to its formula, and "->" an arrow mark
std::vector<typeset::Run> equation_runs(std::string_view equation, uint32_t color, const chem::SpeciesTable &table);
// a term's formula as chem::written writes it, back in the table's spelling ("Ca2+": "Ca+2", "SO4 2-": "SO4-2", "H+": "H+1",
// "HCO3-": "HCO3-1"): the lab's table's species' own where one is written so (the written form alone cannot tell "Fe3+"
// from "NO3-"), else read from it (the digits before the sign its size)
std::string table_formula(std::string_view written, const chem::SpeciesTable &table);
// a row's heat as said: "-17.8 kJ/mol" (U+2212 for the minus), or "not known"
std::string heat_said(const LoggedReaction &row);

// ---- (Stage 1488, GAME_SPEC §13.28, §13.29) the reactions seen, on a substance's page
// what a row shows now: its `hidden`, or None once its bench is solved (its id in progress's "done"; the free lab's "" never
// is). The log's tab and the pages both show a row so: All, SECRET_WORDS and its heat, no equation and no names; Products,
// what it takes and "?" for what it makes (signs::equation_runs' products_hidden)
Hidden shown_as(const LoggedReaction &row, const std::set<std::string> &done);
// the species a row takes and makes: its own lists; a row of an older file (none), its equation's terms each read back
// to the table's species of that formula and phase (table_formula), a term the table has not left out
void species_in(const LoggedReaction &row, const chem::SpeciesTable &table, std::vector<std::string> &takes, std::vector<std::string> &makes);
// (Stage 1873) the row's reaction term by term, by its `ionic`: what it takes below nought, what it makes over it. Empty where the row
// has none, or a term of it is no species of the table or stands on both sides
std::vector<std::pair<std::string, int>> terms_in(const LoggedReaction &row, const chem::SpeciesTable &table);
// the rows a substance's page lists, by their index in the log, newest first: each that takes or makes it, as it may be
// shown (shown_as): All, on no page; Products, on the pages of what it takes only (a product's page would name it)
std::vector<size_t> seen_with(const ReactionLog &log, std::string_view species, const std::set<std::string> &done, const chem::SpeciesTable &table);
// (Stage 1873) what may be said of REACTION now: the least hidden row it names, as shown (shown_as); nullopt where it is on no row: a
// page of a reaction never seen is not had
std::optional<Hidden> reaction_shown_as(const ReactionLog &log, std::string_view reaction, const std::set<std::string> &done);
// PG2 (§18): a page lists the reactions seen with its substance, and no secret: LISTED (the page's rows, by their index
// in the log, in its order) is every row that takes or makes SPECIES and may be shown on its page (shown_as: a secret
// row on none, a row hiding its products not on a product's), each once, newest first; "" where it holds, else what
// fails (starting "PG2")
std::string check_PG2(const ReactionLog &log, std::string_view species, std::span<const size_t> listed, const std::set<std::string> &done,
	const chem::SpeciesTable &table);

// LG1 (§18): a row of the log's tab never changes its height or its top at once (Stage 1488, SM1): SERIES is one row's
// height (or top), frame by frame, FRAME_S apart; no frame moves it more than LG1_MOST_PX_S * FRAME_S (and a hundredth
// of a pixel); "" where it holds, else what fails (starting "LG1")
constexpr double LG1_MOST_PX_S = 600.0;
std::string check_LG1(std::span<const float> series, double frame_s);

} // namespace lab
