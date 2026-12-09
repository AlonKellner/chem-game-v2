#pragma once

// The trust page (Stage 223, GAME_SPEC §13.7 How far to trust it, §18 D16; docs/TDD_223_TRUST_PAGE.md; the roadmap's
// T-TEACH-3, R-TEACH-8): an experiment's page, written from data so it stays true as the code changes: what it models,
// where it differs from the textbook as reality does, where it differs from reality (GAME_SPEC §20's simplifications,
// data/simplifications.json), the data behind it (data/sources.json), what its pictures are not, and its
// instruments' errors (data/instruments.json).
#include "lab/report_doc.hpp"
#include "lab/tables.hpp"

#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace lab::trust {

// A declared simplification (data/simplifications.json, chem-simplifications/1): GAME_SPEC §20's row
struct Simplification {
	std::string id;
	std::string about; // model, picture, instrument
	std::vector<std::vector<std::string>> touches; // any of these, each all of its facts
	std::string text, error;
};
bool read_simplifications(std::string_view json_text, std::vector<Simplification> &out, std::string &why);

// What an experiment is made of, as its files say: the facts a simplification touches
struct Facts {
	std::set<std::string> species, reactions, kinds, glassware, phases; // phases: gas, liquid, solid, aqueous
	bool tube = false, sides = false;
	std::string scene; // an optics scene with no bench
	std::string bench_path, tutorial_path; // as the catalogue names them ("benches/beer.json"; "" none)
};
// From its bench (and tutorial) as text: its items' kinds, glassware and materials; what its items and supplies hold
// (an aqueous species' masters too, the room's air); then every reaction of the tables whose one side is all there
// (an equilibrium's either side; a rated one's reactants), the other side added, until nothing is added. false, with
// why, where the bench is not JSON
bool facts_of(std::string_view bench, std::string_view tutorial, const Tables &tables, Facts &out, std::string &why);

// a fact holds: "all", "species:<id>", "reaction:<id>" ('*' any run of characters), "kind:<kind>",
// "glassware:<id>", "phase:<phase>", "tube", "sides", "scene:<name>"
bool holds(std::string_view fact, const Facts &facts);
bool touches(const Simplification &s, const Facts &facts);
// the facts the simplifications name that name nothing the game knows (a species or reaction pattern that matches no
// id of the tables, a kind no bench has, a glassware the table does not make, a phase or a word of no fact): each
// "<id>: <fact>"
std::vector<std::string> unknown_facts(const std::vector<Simplification> &all, const Tables &tables);

// The files the page reads besides the experiment's own (each as text; "" where it has none)
struct Data {
	std::string simplifications, sources, instruments;
	std::string times; // (Stage 229) data/times.json, each experiment's time at a person's pace ("": none known)
	std::string shares; // (Stage 332) data/shares.json, each reason's share ("": none known)
};
struct Experiment {
	std::string id, title, summary;
	std::string bench, tutorial; // as text ("" none)
	std::string scene;
	std::string bench_path, tutorial_path; // as the catalogue names them
};
// the page; false, with why, where a file is not of its format
bool page(const Experiment &e, const Data &data, const Tables &tables, doc::Document &out, std::string &why);
// (D16) the six sections' headings, in order
extern const char *const SECTIONS[6];

} // namespace lab::trust
