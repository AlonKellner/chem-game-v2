// Stage 1563: the compendium's substance and its kind, engine-free (GAME_SPEC §13.27, docs/roadmap/COMPENDIUM_VIEWS.md stage A,
// docs/TDD_1563_COMPENDIUM_SUBSTANCES.md): each species' kind from its atoms and charge alone (CV1), the species that are one
// pure substance in different states folded into one page by data/names.json's scientific name and the table's formula, its
// state at 25 C the non-dissolved species of lowest Gibbs energy per formula unit (CV5), and the five things the design could
// not verify by reading the code, each settled by a test here (the "facts" cases).
#include "chem/species.hpp"
#include "lab/compendium.hpp"
#include "lab/lab.hpp"
#include "lab/names.hpp"
#include "lab/tables.hpp"
#include "lab/ui.hpp"
#include <doctest/doctest.h>
#include "pupil.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace {

namespace cp = lab::compendium;
using cp::Kind;

const cp::Substance *page(const chem::SpeciesTable &table, const char *species) {
	const cp::Substance *s = cp::substance_of(table, species);
	REQUIRE_MESSAGE(s != nullptr, species);
	return s;
}

bool holds(const cp::Substance &s, const char *species) {
	return std::find(s.species.begin(), s.species.end(), species) != s.species.end();
}

// a small table of two elements, O and H, in the order given: oxygen's O2 and O3, and water in three states
chem::SpeciesTable small_table(bool reversed) {
	using chem::Atoms;
	using chem::Phase;
	std::vector<chem::SpeciesDef> species;
	const auto add = [&](const char *id, const char *formula, Phase phase, Atoms atoms, double hf_kj, double s0, int charge = 0) {
		chem::SpeciesDef d;
		d.id = id;
		d.formula = formula;
		d.phase = phase;
		d.charge = charge;
		d.atoms = atoms;
		d.has_thermo = true;
		d.hf = hf_kj * 1000.0;
		d.cp = 30.0;
		d.s0 = s0;
		species.push_back(d);
	};
	add("water", "H2O", Phase::Liquid, Atoms{ { 1, 2 } }, -285.83, 69.95);
	add("ice", "H2O", Phase::Solid, Atoms{ { 1, 2 } }, -292.7768, 44.6665);
	add("steam", "H2O", Phase::Gas, Atoms{ { 1, 2 } }, -241.826, 188.835);
	add("oxygen", "O2", Phase::Gas, Atoms{ { 2, 0 } }, 0.0, 205.152);
	add("ozone", "O3", Phase::Gas, Atoms{ { 3, 0 } }, 142.7, 238.92);
	add("hydrogen_ion", "H+1", Phase::Aqueous, Atoms{ { 0, 1 } }, 0.0, 0.0, 1);
	if (reversed) {
		std::reverse(species.begin(), species.end());
	}
	std::string why;
	auto made = chem::SpeciesTable::make({ { "O", 15999000 }, { "H", 1008000 } }, species, &why);
	REQUIRE_MESSAGE(made.has_value(), why);
	return std::move(*made);
}

} // namespace

TEST_CASE("compendium substances: every species is exactly one of an element's, a compound or an ion, from its atoms and charge alone, by no list (Stage 1563)") {
	const chem::SpeciesTable &table = lab::builtin_table();
	std::map<Kind, int> counts;
	for (const chem::SpeciesDef &d : table.all_species()) {
		const Kind kind = cp::kind_of(table, d.id);
		CHECK_MESSAGE(kind != Kind::None, std::string(d.id));
		++counts[kind];
		// the kind is what the atoms and the charge say: charged, one element, two or more
		int elements = 0;
		for (int e = 0; e < table.element_count(); ++e) {
			elements += d.atoms[static_cast<size_t>(e)] != 0 ? 1 : 0;
		}
		CHECK_MESSAGE(kind == (d.charge != 0 ? Kind::Ion : elements == 1 ? Kind::Element : Kind::Compound), std::string(d.id));
		// and it is the labels' own (data/labels.json: element, ion): the rules agree where they overlap
		const std::vector<std::string> labels = cp::labels_of(table, d.id);
		const auto labelled = [&](const char *l) { return std::find(labels.begin(), labels.end(), l) != labels.end(); };
		CHECK_MESSAGE(labelled("element") == (kind == Kind::Element), std::string(d.id));
		CHECK_MESSAGE(labelled("ion") == (kind == Kind::Ion), std::string(d.id));
	}
	MESSAGE("species: " << table.species_count() << ", elements " << counts[Kind::Element] << ", compounds " << counts[Kind::Compound] << ", ions " << counts[Kind::Ion]);
	CHECK(counts[Kind::Element] + counts[Kind::Compound] + counts[Kind::Ion] == table.species_count());
	CHECK(counts[Kind::Element] > 0);
	CHECK(counts[Kind::Compound] > 0);
	CHECK(counts[Kind::Ion] > 0);
	for (const auto &[species, kind] : std::vector<std::pair<const char *, Kind>>{ { "iron", Kind::Element }, { "oxygen", Kind::Element }, { "iodine_aq", Kind::Element },
				{ "mercury_vapour", Kind::Element }, { "water", Kind::Compound }, { "steam", Kind::Compound }, { "sodium_chloride_aq", Kind::Compound },
				{ "copper_sulfate_pentahydrate", Kind::Compound }, { "sodium_ion", Kind::Ion }, { "sulfate_ion", Kind::Ion }, { "hydrogen_ion", Kind::Ion } }) {
		INFO(std::string(species));
		CHECK(cp::kind_of(table, species) == kind);
	}
	CHECK(cp::kind_of(table, "unobtainium") == Kind::None);
	CHECK(std::string(cp::kind_word(Kind::Compound)) == "compound");
}

TEST_CASE("compendium substances: water, ice and steam are one substance, a hydrate its own, and each keepable species is on exactly one page (Stage 1563)") {
	const chem::SpeciesTable &table = lab::builtin_table();
	const cp::Substance &water = *page(table, "water");
	CHECK(page(table, "ice") == &water);
	CHECK(page(table, "steam") == &water);
	CHECK(water.key == "water");
	CHECK(water.formula == "H2O");
	CHECK(water.kind == Kind::Compound);
	CHECK(holds(water, "water"));
	CHECK(holds(water, "ice"));
	CHECK(holds(water, "steam"));
	// a dissolved state with the solid: one page (the names table's own row)
	const cp::Substance &sulfate = *page(table, "copper_sulfate");
	CHECK(page(table, "copper_sulfate_aq") == &sulfate);
	CHECK(sulfate.formula == "CuSO4");
	// a hydrate has its own formula, so its own page
	const cp::Substance &five = *page(table, "copper_sulfate_pentahydrate");
	CHECK(&five != &sulfate);
	CHECK(five.formula == "CuSO4.5H2O");
	for (const chem::SpeciesDef &d : table.all_species()) {
		if (d.formula.find('.') != std::string_view::npos) {
			const cp::Substance *s = cp::substance_of(table, d.id);
			REQUIRE_MESSAGE(s != nullptr, std::string(d.id));
			CHECK_MESSAGE(s->formula == d.formula, std::string(d.id));
			for (const std::string &other : s->species) {
				CHECK_MESSAGE(std::string(table.species(table.find(other)).formula) == s->formula, other);
			}
		}
	}
	// each species that is not a vessel's wall is on one page; a wall on none
	std::set<std::string> seen;
	for (const cp::Substance &s : cp::substances(table)) {
		CHECK(!s.species.empty());
		for (const std::string &id : s.species) {
			CHECK_MESSAGE(seen.insert(id).second, id);
			CHECK(cp::substance_of(table, id) == &s);
		}
	}
	size_t keepable = 0;
	for (const chem::SpeciesDef &d : table.all_species()) {
		keepable += d.wall ? 0 : 1;
		CHECK_MESSAGE((cp::substance_of(table, d.id) != nullptr) == !d.wall, std::string(d.id));
	}
	CHECK(seen.size() == keepable);
	// the pages are in the order of their keys, unique
	for (size_t k = 1; k < cp::substances(table).size(); ++k) {
		CHECK(cp::substances(table)[k - 1].key < cp::substances(table)[k].key);
	}
	size_t folded = 0;
	std::string examples;
	for (const cp::Substance &s : cp::substances(table)) {
		if (s.species.size() > 1) {
			++folded;
			examples += (examples.empty() ? "" : ", ") + s.key + "(" + std::to_string(s.species.size()) + ")";
		}
	}
	MESSAGE("substances: " << cp::substances(table).size() << ", folded (two or more species): " << folded << ": " << examples);
	CHECK(folded > 0);
	CHECK(cp::substances(table).size() < static_cast<size_t>(keepable));
}

TEST_CASE("compendium substances: the state at 25 C is the non-dissolved species of lowest Gibbs energy per formula unit, the declared phase where none has thermo, \"dissolved\" where all it has is dissolved (Stage 1563)") {
	const chem::SpeciesTable &table = lab::builtin_table();
	const auto state = [&](const char *species) { return page(table, species)->state; };
	CHECK(state("water") == 'l');
	CHECK(page(table, "water")->state_species == "water");
	CHECK(state("mercury") == 'l');
	CHECK(state("carbon_dioxide") == 'n'); // (Stage 1581, review: a lone vapour row, and no boiling point in the table: no state is told)
	CHECK(state("sodium_chloride") == 's');
	CHECK(state("iron") == 's');
	CHECK(state("oxygen") == 'g');
	CHECK(state("ethanol") == 'l');
	CHECK(state("copper_sulfate") == 's');
	CHECK(state("bromine_vapour") == 'n'); // (the table has no liquid bromine, only its vapour and its solution: its vapour is no standard state, hf 30.9 kJ/mol; none told)
	CHECK(state("hydrogen_chloride") == 'n'); // (its aqueous state is no state at 25 C; a lone vapour row tells nothing)
	CHECK(state("sulfuric_acid_aq") == 'a'); // (the table keeps it dissolved only)
	CHECK(page(table, "sulfuric_acid_aq")->state_species == "sulfuric_acid_aq");
	for (const char *id : { "water", "mercury", "bromine_vapour", "carbon_dioxide", "sodium_chloride", "iron", "ethanol", "sulfuric_acid_aq", "iodine", "sulfur", "graphite" }) {
		const cp::Substance &s = *page(table, id);
		MESSAGE(id << ": " << s.key << " " << s.formula << " " << s.state << " (" << s.state_species << ")");
	}
	// the state's species is the one that holds: lower Gibbs than every other non-dissolved species of its page
	for (const cp::Substance &s : cp::substances(table)) {
		double mine = 0.0;
		if (s.state == 'a') {
			for (const std::string &id : s.species) {
				CHECK_MESSAGE(table.species(table.find(id)).phase == chem::Phase::Aqueous, id);
			}
			continue;
		}
		if (!cp::standard_gibbs(table, s.state_species, cp::ROOM_KELVIN, mine)) {
			continue;
		}
		for (const std::string &id : s.species) {
			double g = 0.0;
			if (table.species(table.find(id)).phase != chem::Phase::Aqueous && cp::standard_gibbs(table, id, cp::ROOM_KELVIN, g)) {
				CHECK_MESSAGE(mine <= g + 1e-9, s.key << ": " << id);
			}
		}
	}
	// the Gibbs energy of water's three states, J/mol: liquid below steam by 8.56 kJ (the textbook's 8.57 kJ/mol), ice above liquid
	double l = 0.0, g = 0.0, ice = 0.0;
	REQUIRE(cp::standard_gibbs(table, "water", cp::ROOM_KELVIN, l));
	REQUIRE(cp::standard_gibbs(table, "steam", cp::ROOM_KELVIN, g));
	REQUIRE(cp::standard_gibbs(table, "ice", cp::ROOM_KELVIN, ice));
	CHECK(g - l == doctest::Approx(8557.0).epsilon(0.002));
	CHECK(ice > l);
	CHECK_FALSE(cp::standard_gibbs(table, "unobtainium", cp::ROOM_KELVIN, l));
}

TEST_CASE("compendium substances: an element's allotropes are its simple substances, together, and the compounds' pages hold none of them; the same pages come from the same species in any order (Stage 1563)") {
	const chem::SpeciesTable forward = small_table(false), backward = small_table(true);
	for (const chem::SpeciesTable *t : { &forward, &backward }) {
		const std::vector<const cp::Substance *> simple = cp::simple_substances(*t, "O");
		REQUIRE(simple.size() == 2);
		CHECK(simple[0]->key == "oxygen"); // (by key: O2 and O3 are two substances of one element)
		CHECK(simple[1]->key == "ozone");
		CHECK(simple[0]->element == "O");
		CHECK(cp::simple_substances(*t, "H").empty()); // (H+ is an ion, not hydrogen's simple substance)
		CHECK(cp::substance_of(*t, "hydrogen_ion")->kind == Kind::Ion);
		const cp::Substance &water = *cp::substance_of(*t, "water");
		CHECK(water.kind == Kind::Compound);
		CHECK(water.element.empty());
		CHECK(water.species.size() == 3);
		CHECK(water.state == 'l');
		CHECK(cp::substance_of(*t, "oxygen")->state == 'g');
		CHECK(cp::check_CV1(*t, cp::kinds_of(*t), cp::substances(*t)).empty());
		CHECK(cp::check_CV5(*t, cp::substances(*t)).empty());
	}
	// the same pages, whichever order the species came in
	const auto &a = cp::substances(forward), &b = cp::substances(backward);
	REQUIRE(a.size() == b.size());
	for (size_t k = 0; k < a.size(); ++k) {
		CHECK(a[k].key == b[k].key);
		CHECK(a[k].species == b[k].species);
		CHECK(a[k].state_species == b[k].state_species);
		CHECK(a[k].kind == b[k].kind);
	}
	// on the lab's table: mercury and its vapour one simple substance of Hg; iron's section holds iron alone; no element's
	// simple substance is on a compound's page
	const chem::SpeciesTable &table = lab::builtin_table();
	const std::vector<const cp::Substance *> mercury = cp::simple_substances(table, "Hg");
	REQUIRE(mercury.size() == 1);
	CHECK(holds(*mercury[0], "mercury"));
	CHECK(holds(*mercury[0], "mercury_vapour"));
	CHECK(mercury[0]->state == 'l');
	const std::vector<const cp::Substance *> iron = cp::simple_substances(table, "Fe");
	REQUIRE(iron.size() == 1);
	CHECK(iron[0]->species == std::vector<std::string>{ "iron" });
	for (const cp::Substance &s : cp::substances(table)) {
		CHECK((s.kind == Kind::Element) == !s.element.empty());
	}
}

TEST_CASE("compendium substances: CV1 holds on the lab's table and fires on a kind changed, a species dropped or given twice, a compound among the elements (Stage 1563)") {
	const chem::SpeciesTable &table = lab::builtin_table();
	const std::vector<std::pair<std::string, Kind>> kinds = cp::kinds_of(table);
	const std::vector<cp::Substance> &pages = cp::substances(table);
	CHECK(cp::check_CV1(table, kinds, pages) == "");
	const auto at = [&](const std::string &species) { return std::find_if(kinds.begin(), kinds.end(), [&](const auto &k) { return k.first == species; }) - kinds.begin(); };
	// water given an element's kind
	auto wrong = kinds;
	wrong[static_cast<size_t>(at("water"))].second = Kind::Element;
	CHECK(cp::check_CV1(table, wrong, pages).rfind("CV1", 0) == 0);
	// an ion given none, and iron an ion
	wrong = kinds;
	wrong[static_cast<size_t>(at("iron"))].second = Kind::Ion;
	CHECK(cp::check_CV1(table, wrong, pages).rfind("CV1", 0) == 0);
	// a species with no kind
	wrong = kinds;
	wrong.erase(wrong.begin() + at("water"));
	CHECK(cp::check_CV1(table, wrong, pages).find("water has no kind") != std::string::npos);
	// a species given two
	wrong = kinds;
	wrong.push_back({ "water", Kind::Compound });
	CHECK(cp::check_CV1(table, wrong, pages).find("two kinds") != std::string::npos);
	// a compound among the elements' simple substances: iron's page holding water
	std::vector<cp::Substance> bad = pages;
	for (cp::Substance &s : bad) {
		if (s.key == "iron") {
			s.species.push_back("water");
		}
	}
	CHECK(cp::check_CV1(table, kinds, bad).find("CV1: iron is a element and holds water") != std::string::npos);
	// a compound's page given an element's atoms: its kind changed
	bad = pages;
	for (cp::Substance &s : bad) {
		if (s.key == "water") {
			s.kind = Kind::Element;
			s.element = "O";
		}
	}
	CHECK(cp::check_CV1(table, kinds, bad).rfind("CV1", 0) == 0);
	// an element's simple substance charged, or naming no element
	bad = pages;
	for (cp::Substance &s : bad) {
		if (s.key == "iron") {
			s.element = "";
		}
	}
	CHECK(cp::check_CV1(table, kinds, bad).rfind("CV1", 0) == 0);
}

TEST_CASE("compendium substances: CV5 holds on the lab's table and fires on two pages for ice and water, a state that is none of a page's species, a state of higher Gibbs energy (Stage 1563)") {
	const chem::SpeciesTable &table = lab::builtin_table();
	const std::vector<cp::Substance> &pages = cp::substances(table);
	CHECK(cp::check_CV5(table, pages) == "");
	const auto water_at = [](std::vector<cp::Substance> &v) -> cp::Substance & { return *std::find_if(v.begin(), v.end(), [](const cp::Substance &s) { return s.key == "water"; }); };
	// ice on a page of its own beside water's: two pages of one name and formula
	std::vector<cp::Substance> bad = pages;
	cp::Substance ice = water_at(bad);
	ice.key = "ice";
	ice.species = { "ice" };
	ice.state_species = "ice";
	ice.state = 's';
	water_at(bad).species = { "water", "steam" };
	bad.push_back(ice);
	CHECK(cp::check_CV5(table, bad).find("two pages share the name") != std::string::npos);
	// a state that is another page's species
	bad = pages;
	water_at(bad).state_species = "iron";
	CHECK(cp::check_CV5(table, bad).find("none of its species") != std::string::npos);
	// steam named water's state at 25 C (a gas of higher Gibbs energy)
	bad = pages;
	water_at(bad).state_species = "steam";
	water_at(bad).state = 'g';
	CHECK(cp::check_CV5(table, bad).find("lower Gibbs energy") != std::string::npos);
	// the state's letter not its species' phase
	bad = pages;
	water_at(bad).state = 's';
	CHECK(cp::check_CV5(table, bad).rfind("CV5", 0) == 0);
	// a species on two pages
	bad = pages;
	for (cp::Substance &s : bad) {
		if (s.key == "iron") {
			s.species.push_back("water");
		}
	}
	CHECK(cp::check_CV5(table, bad).rfind("CV5", 0) == 0);
	// a page dropped: its species on none
	bad = pages;
	bad.erase(std::find_if(bad.begin(), bad.end(), [](const cp::Substance &s) { return s.key == "iron"; }));
	CHECK(cp::check_CV5(table, bad).find("iron is on no page") != std::string::npos);
}

// ---- the five things the design could not verify by reading the code (docs/TDD_1563_COMPENDIUM_SUBSTANCES.md)

namespace {

std::unique_ptr<lab::Lab> dish(const std::string &room, const std::string &contents) {
	const std::string text = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000)" + room +
			R"(}, "items": [{"id": "dish", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [8, 7], "contents": )" + contents + "}]}";
	std::string why;
	auto l = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	l->set_checking(false);
	return l;
}

} // namespace

TEST_CASE("compendium substances, fact (a): a vessel's contents are read as ItemView::contents, a list of SubstanceView (species id, formula, phase s l g a, wall, mol, g) with the vessel's own wall among them (Stage 1563)") {
	auto l = dish("", R"({"water": {"g": 50}, "sodium_chloride": {"g": 3, "particles": 1000}})");
	const lab::LabView view = l->view();
	const auto it = std::find_if(view.items.begin(), view.items.end(), [](const lab::ItemView &v) { return v.id == "dish"; });
	REQUIRE(it != view.items.end());
	const chem::SpeciesTable &table = lab::builtin_table();
	bool wall = false, water = false, salt = false;
	for (const lab::SubstanceView &s : it->contents) {
		REQUIRE_MESSAGE(table.has(table.find(s.species)), s.species); // (a species id of the table, as the recognizer will name it)
		CHECK(std::string("slgta").find(s.phase) != std::string::npos);
		CHECK(s.formula == chem::written(std::string(table.species(table.find(s.species)).formula))); // (as the screen writes it: "CO3 2-", the table's "CO3-2")
		wall = wall || s.wall;
		water = water || (s.species == "water" && s.phase == 'l' && !s.wall && s.g == doctest::Approx(50.0).epsilon(0.001));
		salt = salt || (s.species == "sodium_chloride" && s.phase == 's' && s.mol > 0.0);
	}
	CHECK(wall); // the glass is in the readout: a recognizer must leave walls out (compendium::keepable, the species' own `wall`)
	CHECK(water);
	CHECK(salt);
	// a wall is no keepable species, and a species in the readout is not a mixture's: the readout is amounts of species,
	// with no composition by share (a recognizer computes its fractions from `mol` and `g` of what is not a wall)
	for (const lab::SubstanceView &s : it->contents) {
		CHECK(s.wall == !cp::keepable(table, s.species));
	}
}

TEST_CASE("compendium substances, fact (b): the room's air is the kernel's air cell, read as LabView::air_mol (species id: mol), nitrogen 79 and oxygen 21 of the dry, carbon dioxide at the room's co2_ppm, water vapour at its humidity, no argon (Stage 1563)") {
	auto l = dish(R"(, "co2_ppm": 420, "humidity_pct": 0)", "{}");
	const lab::LabView view = l->view();
	REQUIRE(view.air_mol.count("nitrogen") == 1);
	REQUIRE(view.air_mol.count("oxygen") == 1);
	REQUIRE(view.air_mol.count("carbon_dioxide") == 1);
	CHECK(view.air_mol.count("steam") == 0); // (dry)
	const double dry = view.air_mol.at("nitrogen") + view.air_mol.at("oxygen") + view.air_mol.at("carbon_dioxide");
	CHECK(dry == doctest::Approx(1000.0).epsilon(1e-6));
	CHECK(view.air_mol.at("carbon_dioxide") / dry == doctest::Approx(420e-6).epsilon(1e-6));
	CHECK(view.air_mol.at("nitrogen") / (view.air_mol.at("nitrogen") + view.air_mol.at("oxygen")) == doctest::Approx(0.79).epsilon(1e-6));
	CHECK(view.air_mol.size() == 3);
	CHECK_FALSE(lab::builtin_table().has(lab::builtin_table().find("argon"))); // (the table has no argon: air's row is its three)
	auto humid = dish(R"(, "humidity_pct": 50)", "{}");
	CHECK(humid->view().air_mol.count("steam") == 1);
	auto none = dish(R"(, "co2_ppm": 0, "humidity_pct": 0)", "{}");
	CHECK(none->view().air_mol.count("carbon_dioxide") == 0);
	CHECK(none->view().air_mol.size() == 2);
}

TEST_CASE("compendium substances, fact (c): a reaction sign carries its reactions' ids, its equation in ions and formula units, its changes by species and its heat, and no kind: a kind is to be derived from the phases of what it consumes and makes (Stage 1563)") {
	std::string why;
	auto l = lab::Lab::open(R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [
		{"id": "flask", "at": [0, 0], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100,
			"contents": {"water": {"g": 100}, "hydrochloric_acid_aq": {"mol": 0.1}}},
		{"id": "jar", "at": [10, 0], "kind": "vessel", "volume_ml": 100, "wall": "glass", "wall_g": 60, "loss": 0.9, "contents": {"calcium_carbonate": {"g": 20, "particles": 20000}}}]})", why);
	REQUIRE_MESSAGE(l != nullptr, why);
	l->set_checking(false);
	REQUIRE_MESSAGE(l->command(R"({"do": "wait", "seconds": 5})", why), why);
	REQUIRE_MESSAGE(l->command(R"({"do": "tip", "from": "jar", "to": "flask", "species": "calcium_carbonate", "g": 2})", why), why);
	REQUIRE_MESSAGE(l->command(R"({"do": "wait", "seconds": 0.5})", why), why);
	const lab::LabView view = l->view();
	const auto flask = std::find_if(view.items.begin(), view.items.end(), [](const lab::ItemView &v) { return v.id == "flask"; });
	REQUIRE(flask != view.items.end());
	REQUIRE(!flask->reactions.empty());
	const chem::SpeciesTable &table = lab::builtin_table();
	bool solid_taken_ion_made = false;
	for (const lab::ReactionSign &r : flask->reactions) {
		CHECK(!r.reactions.empty());
		CHECK(!r.equation.empty());
		CHECK(!r.changes.empty());
		for (const std::string &words : { r.equation, r.ionic, r.molecular }) { // (no kind in what it says: no word of one)
			for (const char *kind : { "precipitat", "dissolv", "neutralis", "neutraliz", "combust", "displac" }) {
				CHECK_MESSAGE(words.find(kind) == std::string::npos, words);
			}
		}
		// what a rule over the phases could read: a solid consumed (negative rate) with a dissolved species made
		bool taken = false, made = false;
		for (const lab::ReactionSign::Change &c : r.changes) {
			REQUIRE(table.has(chem::SpeciesId{ c.species }));
			const chem::Phase phase = table.species(chem::SpeciesId{ c.species }).phase;
			taken = taken || (phase == chem::Phase::Solid && c.mol_s < 0.0);
			made = made || (phase == chem::Phase::Aqueous && c.mol_s > 0.0);
		}
		solid_taken_ion_made = solid_taken_ion_made || (taken && made);
	}
	CHECK(solid_taken_ion_made); // (chalk taken into solution: the data for a kind is in the sign's changes and the table's phases)
}

TEST_CASE("compendium substances, fact (d): the kernel has no per-species Gibbs energy routine, only a reaction's affinity in a cell; this stage's standard_gibbs is hf - T s0 of the table, agreeing with the chemistry's ΔG of water's evaporation (Stage 1563)") {
	const chem::SpeciesTable &table = lab::builtin_table();
	// water liquid -> steam at 298.15 K and the standard state: +8.56 kJ/mol (formation Gibbs energies -237.13 and
	// -228.57 kJ/mol, NIST-JANAF); the table's own hf and s0 give it, so that liquid is the lower
	double l = 0.0, g = 0.0;
	REQUIRE(cp::standard_gibbs(table, "water", 298.15, l));
	REQUIRE(cp::standard_gibbs(table, "steam", 298.15, g));
	CHECK((g - l) / 1000.0 == doctest::Approx(8.56).epsilon(0.005));
	// and by hand from the table: (Hf steam - Hf water) - T (S steam - S water)
	const chem::SpeciesDef &w = table.species(table.find("water")), &s = table.species(table.find("steam"));
	CHECK(g - l == doctest::Approx((s.hf - w.hf) - 298.15 * (s.s0 - w.s0)).epsilon(1e-12));
	// a species with no thermo has no Gibbs energy: the declared phase is its state's
	for (const chem::SpeciesDef &d : table.all_species()) {
		double x = 0.0;
		CHECK_MESSAGE(cp::standard_gibbs(table, d.id, 298.15, x) == d.has_thermo, std::string(d.id));
	}
}

TEST_CASE("compendium substances, fact (e): the progress file's reader takes a key it does not know, an old file with an extra key loads, and a newer one's keys are dropped when it is written again (Stage 1563)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/fizz.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	// an old file (no memory) with an extra unknown key, and a mixtures' key of a later stage
	REQUIRE_MESSAGE(ui->set_progress(R"({"format": "chem-progress/1", "done": ["demo"], "met_mixtures": ["brine"], "something_later": {"a": [1, 2]}})", why), why);
	CHECK(ui->met_substances().empty());
	// the unknown keys are not kept: written again it is the file it was without them (a stage that adds a key reads it)
	CHECK(ui->progress() == R"({"done":["demo"],"format":"chem-progress/1"})");
	// the keys it does know are read beside an unknown one
	REQUIRE_MESSAGE(ui->set_progress(R"({"format": "chem-progress/1", "done": [], "unknown": true, "met": ["water"]})", why), why);
	CHECK(ui->met_substances() == std::vector<std::string>{ "water" });
	// a key it knows of the wrong form is still refused (as before), an unknown one of any form is not
	CHECK_FALSE(ui->set_progress(R"({"format": "chem-progress/1", "done": [], "met": 3})", why));
	CHECK(ui->set_progress(R"({"format": "chem-progress/1", "done": [], "met_mixtures": 3, "x": null})", why));
}
