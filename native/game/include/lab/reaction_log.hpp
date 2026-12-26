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
#include <string>
#include <string_view>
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
	// (Stage 1514) what its bench kept from view when it was seen; seen again on a bench that keeps less, lowered to that
	Hidden hidden = Hidden::None;
	bool operator==(const LoggedReaction &) const = default;
};

struct ReactionLog {
	std::vector<LoggedReaction> rows; // oldest first
	// (§13.29) each sign of a vessel on the bench that is running and in whole numbers, logged where its equation is not
	// yet (a sign in shares changes its numbers as its rates do: no one process); how many were. (Stage 1514) a row
	// logged with what the bench kept from view (LabView::secret: All; products_hidden: Products); one logged already,
	// seen on a bench that keeps less, has its `hidden` lowered (counted as none added)
	size_t see(const LabView &view, const std::string &bench);
	bool has(std::string_view equation) const;
	bool operator==(const ReactionLog &) const = default;
};

// chem-progress/1's "reactions": each row {"equation", "heat_kj_mol" (null: not known), "vessel", "bench", "ticks"}, oldest
// first; (Stage 1514) and "hidden" ("products", "all") where it is not none, so an older file is written back as it was;
// read back, false with the reason for what is not one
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

// (Stage 1514, §13.29, R-LESSON-2) what a row shows now: its `hidden`, or None once its bench is solved (its id in
// progress's "done"; the free lab's "" never is). The log's tab shows a row so: All, SECRET_WORDS and its heat, no
// equation and no names; Products, what it takes and "?" for what it makes (signs::equation_runs' products_hidden)
Hidden shown_as(const LoggedReaction &row, const std::set<std::string> &done);

} // namespace lab
