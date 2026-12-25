// A lab's tables (Stage 148, GAME_SPEC §13, A lab's tables; lab/tables.hpp): a lab opened on a species table and a
// reaction list of its own is the same lab, and nothing it does reads the built-in ones behind its back
#include "lab/conditions.hpp"
#include "lab/export.hpp"
#include "lab/lab.hpp"
#include "lab/notebook.hpp"
#include "lab/search.hpp"
#include "lab/tables.hpp"
#include "lab/ui.hpp"

#include "chem/optics.hpp"
#include "chem/species.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace {

using json = nlohmann::json;

std::string text_of(const std::string &path) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + path);
	REQUIRE_MESSAGE(static_cast<bool>(in), path);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

// Tables of a test's own: a copy of the built-in species table (another object), and the built-in reactions made
// again over it, in their order (a reaction names its table: one of the built-in table is none of the copy's)
struct Own {
	chem::SpeciesTable species = chem::builtin_species();
	std::vector<chem::Reaction> reactions;
	Own() { remake(); }
	// (Stage 1215) the tables with a substance more at their end, or their last reaction not there
	Own(bool substance_more, bool reaction_less) {
		if (substance_more) {
			std::vector<chem::ElementDef> elements;
			for (int e = 0; e < species.element_count(); ++e) {
				elements.push_back(species.element(e));
			}
			std::vector<chem::SpeciesDef> all(species.all_species().begin(), species.all_species().end());
			chem::SpeciesDef more = all[static_cast<size_t>(species.find("kaolinite").index)];
			more.id = "one_more_clay";
			all.push_back(std::move(more));
			std::string why;
			std::optional<chem::SpeciesTable> made = chem::SpeciesTable::make(std::move(elements), std::move(all), &why, species.solution());
			REQUIRE_MESSAGE(made.has_value(), why);
			// what goes with a table (Stage 478): its colours, the new one's a copy as the rest of it is, and its electrodes
			chem::optics::MediaDef media = species.media().def();
			media.species.resize(static_cast<size_t>(species.species_count()));
			media.species.push_back(media.species[static_cast<size_t>(species.find("kaolinite").index)]);
			made->attach(std::make_shared<const chem::optics::Media>(std::move(media)));
			std::vector<chem::HalfReaction> halves(species.electrodes().halves().begin(), species.electrodes().halves().end());
			std::vector<chem::Electrodes::Material> materials;
			for (const chem::ElectrodeMaterial &m : species.electrodes().materials()) {
				chem::Electrodes::Material row{ std::string(m.id), m.metal, {} };
				for (const chem::CoupleKinetics &c : m.couples) {
					row.couples.push_back(chem::Electrodes::Couple{ c.half, c.alpha_c, c.alpha_a, std::vector<chem::CouplePath>(c.paths.begin(), c.paths.end()) });
				}
				materials.push_back(std::move(row));
			}
			made->attach(std::make_shared<const chem::Electrodes>(std::move(halves), std::move(materials), species.electrodes().convection()));
			species = std::move(*made);
		}
		remake();
		if (reaction_less) {
			reactions.pop_back();
		}
	}
	void remake() {
		for (const chem::Reaction &r : chem::builtin_reactions()) {
			std::string why;
			std::optional<chem::Reaction> made = chem::Reaction::make(species, r.id(), r.terms(), &why, r.kinetics());
			REQUIRE_MESSAGE(made.has_value(), why);
			reactions.push_back(std::move(*made));
		}
	}
	Own(const Own &) = delete;
	Own &operator=(const Own &) = delete;
	lab::Tables tables() const { return lab::Tables{ &species, reactions }; }
};

void must(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), command << ": " << why);
}

const lab::ItemView &item(const lab::LabView &v, const std::string &id) {
	const auto at = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &x) { return x.id == id; });
	REQUIRE_MESSAGE(at != v.items.end(), id);
	return *at;
}

// every view of a lab names that table: the view, each item, each supply
void names(const lab::LabView &v, const chem::SpeciesTable *table) {
	CHECK(v.table == table);
	for (const lab::ItemView &x : v.items) {
		CHECK_MESSAGE(x.table == table, x.id);
	}
	for (const lab::ItemView &x : v.supplies) {
		CHECK_MESSAGE(x.table == table, x.id);
	}
}

// 100 g of water in a conical flask, and a burner (the controller's bench)
const char *HEATED = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000},
	"items": [{"id": "flask", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "conical_flask", "wall_g": 100,
			"contents": {"water": {"g": 100}, "copper_sulfate_aq": {"g": 2}}},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})";

} // namespace

TEST_CASE("tables: a lab on a species table and reactions of its own is the same lab, digest for digest through the pressure session; its views name its table (Stage 148)") {
	const Own own;
	REQUIRE(&own.species != &chem::builtin_species());
	const json session = json::parse(text_of("data/sessions/pressure.json"), nullptr, true, true);
	const std::string bench = text_of("data/benches/pressure.json");
	std::vector<std::string> recorded;
	{
		std::istringstream lines(text_of("bench/sessions/pressure.jsonl"));
		for (std::string line; std::getline(lines, line);) {
			if (!line.empty()) {
				recorded.push_back(json::parse(line).at("digest").get<std::string>());
			}
		}
	}
	std::string why;
	const std::unique_ptr<lab::Lab> built = lab::Lab::open(bench, why);
	REQUIRE_MESSAGE(built != nullptr, why);
	const std::unique_ptr<lab::Lab> mine = lab::Lab::open(bench, why, own.tables());
	REQUIRE_MESSAGE(mine != nullptr, why);
	// each lab's tables are its own: the built-in table and the copy; its reactions a list of its own, in the order given
	CHECK(built->tables().species == &chem::builtin_species());
	CHECK(mine->tables().species == &own.species);
	REQUIRE(mine->tables().reactions.size() == own.reactions.size());
	CHECK(mine->tables().reactions.data() != own.reactions.data());
	CHECK(built->tables().reactions.data() != chem::builtin_reactions().data());
	for (size_t k = 0; k < own.reactions.size(); ++k) {
		CHECK(mine->tables().reactions[k].id() == chem::builtin_reactions()[k].id());
		CHECK(mine->tables().reactions[k].table() == &own.species);
	}
	names(built->view(), &chem::builtin_species());
	names(mine->view(), &own.species);
	CHECK(mine->digest() == built->digest());
	built->set_checking(false);
	mine->set_checking(false);
	size_t played = 0;
	for (const json &command : session.at("script")) {
		json plain = command;
		plain.erase("note");
		REQUIRE_MESSAGE(built->command(plain.dump(), why), why);
		REQUIRE_MESSAGE(mine->command(plain.dump(), why), why);
		const std::string digest = mine->digest();
		REQUIRE_MESSAGE(digest == built->digest(), "command " << played << ": " << plain.dump());
		REQUIRE(played < recorded.size());
		REQUIRE_MESSAGE(digest == recorded[played], "command " << played << " against bench/sessions/pressure.jsonl");
		++played;
	}
	CHECK(played == recorded.size());
	names(mine->view(), &own.species);
	// what each says of itself is the same text: the report, an item from the inside, the save
	CHECK(mine->report() == built->report());
	CHECK(mine->save() == built->save());
	const lab::ItemDebug a = built->debug("flask"), b = mine->debug("flask");
	REQUIRE(a.reactions.size() == b.reactions.size());
	REQUIRE(!a.reactions.empty());
	for (size_t k = 0; k < a.reactions.size(); ++k) {
		CHECK(a.reactions[k].id == b.reactions[k].id);
		CHECK(a.reactions[k].equation == b.reactions[k].equation);
		CHECK(a.reactions[k].explain == b.reactions[k].explain);
		CHECK(a.reactions[k].limit == b.reactions[k].limit);
	}
}

TEST_CASE("tables: a lab is refused a missing species table and a reaction of another table; the built-in texts are found by a reaction's id (Stage 148)") {
	const Own own;
	std::string why;
	// no species table
	CHECK(lab::Lab::open(HEATED, why, lab::Tables{}) == nullptr);
	CHECK(why.find("species table") != std::string::npos);
	// the built-in reactions as they are name the built-in table: over the copy they would never run (the core passes
	// over a reaction of another table), so the lab refuses them, named
	why.clear();
	CHECK(lab::Lab::open(HEATED, why, lab::Tables{ &own.species, chem::builtin_reactions() }) == nullptr);
	CHECK(why.find("another species table") != std::string::npos);
	CHECK(why.find(std::string(chem::builtin_reactions().front().id())) != std::string::npos);
	// a subset is a lab's reactions as any other list: in the order given
	const std::span<const chem::Reaction> few(own.reactions.data(), 3);
	const std::unique_ptr<lab::Lab> l = lab::Lab::open(HEATED, why, lab::Tables{ &own.species, few });
	REQUIRE_MESSAGE(l != nullptr, why);
	REQUIRE(l->tables().reactions.size() == 3);
	CHECK(l->tables().reactions[2].id() == own.reactions[2].id());
	// each built-in reaction's note is the one at its place (what Lab::debug read by position before), found by its
	// id from a reaction of any table; its written terms the built-in ones
	const auto notes = chem::builtin_reaction_notes();
	REQUIRE(notes.size() == chem::builtin_reactions().size());
	for (size_t k = 0; k < own.reactions.size(); ++k) {
		CHECK(lab::reaction_note(own.reactions[k]) == &notes[k]);
		CHECK(lab::reaction_note(chem::builtin_reactions()[k]) == &notes[k]);
		const auto written = chem::builtin_written(k);
		const auto found = lab::written_terms(own.reactions[k]);
		CHECK(found.data() == (written.empty() ? own.reactions[k].terms().data() : written.data()));
	}
	// a reaction that is not built in has no note, and is written as its own terms
	const chem::Term terms[] = { { chem::builtin_species().find("water"), -1 }, { chem::builtin_species().find("steam"), 1 } };
	const std::optional<chem::Reaction> other = chem::Reaction::make(own.species, "a_reaction_of_this_test", terms, &why);
	REQUIRE_MESSAGE(other.has_value(), why);
	CHECK(lab::reaction_note(*other) == nullptr);
	CHECK(lab::written_terms(*other).data() == other->terms().data());
}

TEST_CASE("tables: nothing a lab on tables of its own does falls back to the built-in table, through steps, signals, a trial, supplies, a save, the readings and the screen; a view made by hand does (Stage 148)") {
	const Own own;
	const lab::Tables tables = own.tables();
	std::string why;
	// the check fires: a table not named is the built-in one, counted; one named is itself, uncounted
	const uint64_t start = lab::table_fallbacks();
	CHECK(&lab::table_of(nullptr) == &chem::builtin_species());
	CHECK(lab::table_fallbacks() == start + 1);
	CHECK(&lab::table_of(&own.species) == &own.species);
	CHECK(lab::table_fallbacks() == start + 1);
	{
		// a view made by hand names none: what is measured of it is read by the built-in table
		lab::LabView hand;
		lab::ItemView cup;
		cup.id = "cup";
		cup.kind = "vessel";
		lab::SubstanceView water;
		water.species = "water";
		water.formula = "H2O";
		water.phase = 'l';
		water.mol = 1.0;
		water.g = 18.015;
		cup.contents.push_back(water);
		hand.items.push_back(cup);
		const uint64_t was = lab::table_fallbacks();
		CHECK(lab::measure(hand, lab::Quantity{ "cup", "water", "g" }).value_or(0.0) == doctest::Approx(18.015));
		CHECK(lab::table_fallbacks() > was);
		// named, it is read by the table it names
		hand.items[0].table = &own.species;
		const uint64_t named = lab::table_fallbacks();
		CHECK(lab::measure(hand, lab::Quantity{ "cup", "water", "g" }).value_or(0.0) == doctest::Approx(18.015));
		CHECK(lab::table_fallbacks() == named);
	}

	const uint64_t before = lab::table_fallbacks();
	// (1) a flask heated to boiling over a burner: the step's walls and floor, the bubbles of its view; a monitor on a
	// species, a logger, a note, a goal of its own; a controller rigged, whose trial runs on copies of the lab
	std::unique_ptr<lab::Lab> l = lab::Lab::open(HEATED, why, tables);
	REQUIRE_MESSAGE(l != nullptr, why);
	l->set_checking(false);
	must(*l, R"({"do": "place", "item": "flask", "at": [10, 6]})");
	must(*l, R"({"do": "heat", "burner": "burner", "vessel": "flask"})");
	must(*l, R"({"do": "part", "kind": "monitor", "at": [1, 1]})");
	must(*l, R"({"do": "set", "part": "monitor1", "item": "flask", "what": "copper_sulfate_aq", "measure": "g", "compare": "above", "value": 1})");
	must(*l, R"({"do": "log", "item": "flask", "what": "water", "every": 1, "label": "water"})");
	must(*l, R"({"do": "record", "item": "flask", "what": "copper_sulfate_aq", "measure": "mol"})");
	must(*l, R"({"do": "goal", "slot": 4, "name": "some water", "terms": [{"quantity": {"what": "water"}, "compare": "at_least", "value": 1}]})");
	CHECK_FALSE(l->command(R"({"do": "set", "part": "monitor1", "item": "flask", "what": "kettle", "compare": "above", "value": 1})", why)); // (no such species: `valid`)
	must(*l, R"({"do": "part", "kind": "controller", "at": [2, 1]})");
	must(*l, R"({"do": "sense", "part": "controller1", "item": "flask"})");
	must(*l, R"({"do": "rig", "from": "controller1", "item": "burner", "control": "valve"})");
	must(*l, R"({"do": "set", "part": "controller1", "what": "celsius", "target": 60, "speed": "normal"})");
	REQUIRE(item(l->view(), "controller1").part.trying);
	for (int steps = 0; steps < 2000 && item(l->view(), "controller1").part.trying; ++steps) {
		REQUIRE_MESSAGE(l->advance(1, why), why);
	}
	CHECK(item(l->view(), "controller1").part.tuned);
	must(*l, R"({"do": "unrig", "from": "controller1", "item": "burner", "control": "valve"})");
	must(*l, R"({"do": "valve", "burner": "burner", "to": 1})");
	must(*l, R"({"do": "wait_until", "item": "flask", "above_c": 100.2, "timeout": 900})");
	must(*l, R"({"do": "wait", "seconds": 5})");
	lab::LabView v = l->view();
	names(v, &own.species);
	const lab::ItemView &flask = item(v, "flask");
	CHECK(flask.boiling);
	CHECK(!l->report().empty());
	CHECK(!l->debug("flask").reactions.empty());
	CHECK(!l->debug("monitor1").facts.empty());
	// what is read of its view: a quantity, its label, a species in an item, what a search finds, an instrument's
	// reading, a condition, the notebook as a file
	// (Stage 341) boiled, a thousandth of the copper comes out as its hydroxide: Cu2+'s heat, from copper sulfate's
	// solubility to 100 C (near NBS's), makes the hydroxide less soluble hot, as copper sulfate's solution clouds on
	// boiling
	CHECK(lab::measure(v, lab::Quantity{ "flask", "copper_sulfate_aq", "g" }).value_or(0.0) == doctest::Approx(2.0).epsilon(0.003));
	CHECK(lab::measure(v, lab::Quantity{ "flask", "copper_sulfate_aq", "g" }).value_or(0.0) == lab::grams(flask, "copper_sulfate_aq"));
	CHECK(lab::measure(v, lab::Quantity{ "flask", "liquids", "g" }).value_or(0.0) == doctest::Approx(1.0));
	CHECK(lab::label(v, lab::Quantity{ "flask", "water", "g" }) == "flask: H2O(l) (g)");
	CHECK(lab::grams(flask, "copper_sulfate_aq") == doctest::Approx(2.0).epsilon(0.003));
	CHECK(lab::purity(flask, "water") > 0.9);
	CHECK(lab::mol_of(flask.contents, "copper_sulfate_aq", flask.table) > 0.0);
	const std::vector<std::string> words = lab::search::keywords(flask);
	CHECK(std::find(words.begin(), words.end(), "copper_sulfate_aq") != words.end());
	bool instrument = false;
	CHECK(lab::reading(v, lab::Quantity{ "flask", "water", "g" }, instrument).has_value());
	lab::Cond only;
	only.item = "flask";
	only.species = "water";
	only.above_g = 1.0;
	only.holds_only = std::vector<std::string>{ "water", "copper_sulfate_aq", "nitrogen", "oxygen", "argon", "carbon_dioxide", "steam", "glass" };
	lab::holds(only, lab::CondContext{ v, 1.0, false, "", nullptr });
	CHECK(!lab::goal_quantities(*v.table).empty());
	CHECK(lab::exports::notebook_json(v).find("copper_sulfate_aq") != std::string::npos);
	CHECK(!lab::exports::notebook_csv(v).empty());
	// saved and loaded on its tables it is the same lab, and goes on as it would have
	const std::string saved = l->save();
	std::unique_ptr<lab::Lab> again = lab::Lab::load(saved, why, l->tables());
	REQUIRE_MESSAGE(again != nullptr, why);
	again->set_checking(false);
	CHECK(again->tables().species == &own.species);
	CHECK(again->digest() == l->digest());
	REQUIRE_MESSAGE(l->advance(30, why), why);
	REQUIRE_MESSAGE(again->advance(30, why), why);
	CHECK(again->digest() == l->digest());
	names(again->view(), &own.species);

	// (2) the game's lab: its supplies each a lab of its own on the same tables; a copy taken out; a command refused
	// that had taken one (the lab as it was saved before it); saved with its supplies and loaded
	std::unique_ptr<lab::Lab> g = lab::Lab::open(text_of("data/benches/lab.json"), why, tables);
	REQUIRE_MESSAGE(g != nullptr, why);
	g->set_checking(false);
	names(g->view(), &own.species);
	REQUIRE(!g->view().supplies.empty());
	must(*g, R"({"do": "take", "supply": "beaker", "at": [24, 19]})");
	const std::string stood = g->digest();
	CHECK_FALSE(g->command(R"({"do": "pour", "from": "jar", "into": "jar"})", why));
	CHECK(g->digest() == stood);
	REQUIRE_MESSAGE(g->advance(5, why), why);
	std::unique_ptr<lab::Lab> g2 = lab::Lab::load(g->save(), why, g->tables());
	REQUIRE_MESSAGE(g2 != nullptr, why);
	CHECK(g2->digest() == g->digest());
	names(g2->view(), &own.species);

	// (3) the screen over a lab on those tables: a frame stepped, its draw list and its optical scene made
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(text_of("data/benches/lab.json"), why, tables);
	REQUIRE_MESSAGE(ui != nullptr, why);
	CHECK(ui->lab().tables().species == &own.species);
	for (int frame = 0; frame < 3; ++frame) {
		ui->frame(1.0 / 60.0);
		ui->draw();
		CHECK(!ui->optics().table.empty());
	}

	CHECK(lab::table_fallbacks() == before);
}

TEST_CASE("tables: a substance or a reaction added to the tables, which nothing on the bench holds or runs, moves no digest, before a step and after (Stage 1215)") {
	const Own now, substance(true, false), reaction(false, true);
	for (const char *bench : { "boyle", "ammine", "kc", "electroplating" }) {
		CAPTURE(bench);
		const std::string text = text_of(std::string("data/benches/") + bench + ".json");
		std::vector<std::string> digests;
		for (const Own *own : { &now, &substance, &reaction }) {
			std::string why;
			std::unique_ptr<lab::Lab> l = lab::Lab::open(text, why, own->tables());
			REQUIRE_MESSAGE(l != nullptr, why);
			l->set_checking(false);
			std::string said = l->digest();
			REQUIRE_MESSAGE(l->advance(90, why), why);
			digests.push_back(said + " " + l->digest());
		}
		for (size_t k = 1; k < digests.size(); ++k) {
			CAPTURE(k);
			CHECK(digests[k] == digests[0]);
		}
	}
}
