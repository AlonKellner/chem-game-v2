#pragma once
// A substance's page and an element's page in the compendium (Stage 1295, GAME_SPEC §13.28; docs/roadmap/COMPENDIUM.md
// row d, mock-ups D and F): what a page says, each fact with where it comes from. A fact is a value of data/ (its path, as
// data/sources.json names values) or one worked out from such values (a molar mass from the standard atomic weights, the
// model's solubility from its terms' enthalpies and entropies), and it is shown only where every value it stands on has
// a source: an entry of data/sources.json that is a claim (measured, calibrated or estimated; a design is the game's own
// choice) and names its source: the works it cites, each in data/references.json, or, for an entry not yet migrated to
// the registry (no "refs"), its own words. Any other fact is left off, never filled in (PG1, §18). The screen's side (the
// notebook's page, its scrolling, its calculators' fields) is Ui's (ui_compendium_page.cpp).
#include "chemdata/provenance.hpp"

#include <map>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace chem {
class SpeciesTable;
class Reaction;
} // namespace chem

namespace lab {
struct ElementFacts;
struct LoggedReaction;
namespace mixtures {
struct Mixture;
}
} // namespace lab

namespace lab::page {

// ---- the works cited (data/references.json, CSL-JSON): each one's short form, by its id
struct Works {
	std::map<std::string, std::string, std::less<>> short_form; // "Wagman et al. (1982). The NBS tables of chemical thermodynamic properties"
	const std::string *of(std::string_view id) const;
};
// false, with why, where the text is no {"references": [...]} of CSL items
bool read_works(std::string_view text, Works &out, std::string &why);

// ---- where one value comes from
struct Source {
	std::string path; // the value's, as data/sources.json names it ("species.json/species/water/density")
	const chemdata::SourceEntry *entry = nullptr; // its entry; null: none says
};
// whether a value's source is had: an entry, a claim, naming its source (each work it cites in WORKS; or, citing none
// yet, its own words); `why` what is missing where not
bool sourced(const Source &s, const Works &works, std::string *why = nullptr);
// a source in words, as its marker opens it: "measured: Wagman et al. (1982). The NBS tables ..." (each work's short
// form), or the entry's own words where it cites none yet
std::string cited(const chemdata::SourceEntry &e, const Works &works);

// ---- a fact of a page
struct Fact {
	std::string id; // "molar_mass", "density", "hf", "s0", "cp", "conductivity", "viscosity", "solubility", "ksp", "z", "mass"
	std::string label; // "molar mass"
	std::string value; // "100.086 g/mol"; a power written "1.1 × 10^−10" (after '^', raised)
	std::string how; // how it was worked out, "" where it is the value as given
	std::vector<Source> sources; // the values it is, or is worked out from
};
// a fact standing on the values of PATHS (each with its entry in SOURCES, null: none). `how` "" where it is the value as
// given (Stage 1433: the reference tables make their facts by it too)
Fact fact(std::string id, std::string label, std::string value, std::vector<std::string> paths, const chemdata::Sources *sources, std::string how = {});
// F kept in FACTS where every value it stands on is sourced (true); else "<id>: why" in LEFT_OFF (false)
bool keep(Fact f, const Works &works, std::vector<Fact> &facts, std::vector<std::string> &left_off);
// a species' value as data/sources.json names it: "species.json/species/<species>/<key>"
std::string species_path(std::string_view species, std::string_view key);
// what the model's solubility through REACTION (a solid's way into water) stands on: each term's given log K where its
// entry has one; (Stage 1433) a salt given by its measured solubility, those rows and its heat (and heat capacity) of
// dissolving; else its enthalpy and entropy of formation
std::vector<std::string> dissolving_paths(const chem::SpeciesTable &table, const chem::Reaction &reaction, const chemdata::Sources *sources);

// PG1 (§18): every fact shown has its source: each value it stands on sourced; "" where it holds, else what fails
// (starting "PG1")
std::string check_PG1(std::span<const Fact> facts, const Works &works);

// ---- a substance's page
struct SubstancePage {
	std::string species, first, scientific, formula; // its names as the list has them (data/names.json), its formula
	char phase = 's'; // its own species': s, l, g; a dissolved
	char state = 's'; // (Stage 1581) its substance's state at 25 C (lab/compendium.hpp): s, l, g; a only in solution; n none told
	std::vector<std::string> labels; // its category labels (lab/compendium.hpp, LB1)
	std::vector<std::string> elements; // the symbols of its formula, in order
	std::vector<Fact> facts; // only the sourced
	std::vector<std::string> left_off; // the facts the table has for it that were left off, each "<id>: why"
	double g_per_mol = 0.0; // its molar mass (the calculators', sourced or not)
	double solubility = 0.0; // the model's, mol per kg of water at 25 C; 0 where the model has none for it
};
// a species' page from the table, its reactions (the model's: a solid's way into water) and the sources; false for a
// species the table has not
bool substance_page(const chem::SpeciesTable &table, std::span<const chem::Reaction> reactions, const chemdata::Sources *sources, const Works &works, std::string_view species, SubstancePage &out);

// ---- an element's page
struct ElementPage {
	const ElementFacts *element = nullptr;
	std::vector<Fact> facts;
	std::vector<std::string> simple; // (Stage 1581) its own simple substances met (iron; O2 and O3 together), each once: "as a substance"
	std::vector<std::string> met; // the compounds and ions met whose formula has it, each substance once (water, ice and steam one), in the list's order
};
// an element's page (data/elements.json), with the substances of MET that have it; false for a symbol it has not
bool element_page(const chem::SpeciesTable &table, const chemdata::Sources *sources, const Works &works, std::string_view symbol, const std::set<std::string> &met, ElementPage &out);

// ---- a named mixture's page (Stage 1730, GAME_SPEC §13.28): a row of data/mixtures.json
struct MixturePage {
	const mixtures::Mixture *mixture = nullptr;
	std::vector<Fact> facts; // its proportions as its source states them, only the sourced (PG1): a solution's named solute at least, or at most; a gas's shares, then what
	// the source counts that the lab's air has not (each of a thousandth or more by itself, the rest summed)
	std::vector<std::string> left_off; // "<id>: why" (a limit that is the game's own choice is no claim of a source: the row's rule says it in words)
	std::vector<std::string> works; // the short form of each work the row cites, in its order
};
// false for an id data/mixtures.json has not
bool mixture_page(const chem::SpeciesTable &table, const chemdata::Sources *sources, const Works &works, std::string_view id, MixturePage &out);

// ---- a reaction's page (Stage 1873, GAME_SPEC §13.28)
struct ReactionPage {
	const chem::Reaction *reaction = nullptr;
	std::vector<std::string> takes, makes; // its species, by id, in the equation's order
	std::string equation; // in ions, as §13.24 writes one: "CaCO3(s) + H+(aq) -> Ca2+(aq) + HCO3-(aq)"
	std::string as_seen; // the log's row's own, as the sign over the vessel wrote it; empty where that is `equation`, or none was given
	bool whole = false; // `equation` is the row's own reaction, its every term; else the one step of it that names it
	std::string estimate; // its heat in words where a part of it has no source ("\u221257.3 kJ/mol, given off; estimated"): else empty, and in `facts`
	std::string why; // why it happens (data/reactions.json's "explain")
	std::vector<std::string> does; // what it does to the volume, the mass, the temperature and the pH of an open vessel it runs in, in words
	int acid = 0; // the hydrogen ions it makes, less the hydroxide (pH falls where over 0)
	// per mole of it as written: its heat, and what it does to what a bar reads. Only the sourced (PG1)
	std::vector<Fact> facts;
	std::vector<std::string> left_off; // "<id>: why"
};
// false for an id none of REACTIONS has. SEEN: the log's row it is opened from: the page is of that row's reaction, the way it ran, with
// the heat its sign said; none: of the table's reaction, forward
bool reaction_page(const chem::SpeciesTable &table, std::span<const chem::Reaction> reactions, const chemdata::Sources *sources, const Works &works, std::string_view id, ReactionPage &out,
	const LoggedReaction *seen = nullptr);

// the works a page's facts cite, each once, in the order first cited; then the entries' own words where they cite none yet
std::vector<std::string> sources_of(std::span<const Fact> facts, const Works &works);

// a number for a reader: three figures; far from 1, "a.bc × 10^n" (the power after '^')
std::string figures(double x);

} // namespace lab::page
