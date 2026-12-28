// Stage 1704: the mixtures' memory and what stage C's honesty mends owed (GAME_SPEC §13.27, docs/roadmap/COMPENDIUM_VIEWS.md stage D,
// docs/TDD_1704_MIXTURES_MEMORY.md): a mixture is met when a vessel the player handled held one (a vessel the lab poured, not typed contents),
// kept with progress beside the species met; the recognizer's three mends (a gas that is mostly steam is not air, two salts sharing an ion are
// not counted twice, a trace is one named constant). The mixtures' list and page are NOT in this stage's tests: they are not built (see the TDD).
#include "chem/species.hpp"
#include "lab/compendium.hpp"
#include "lab/conditions.hpp"
#include "lab/lab.hpp"
#include "lab/mixtures.hpp"
#include "lab/mixtures_data.hpp"
#include "lab/tables.hpp"
#include "lab/ui.hpp"
#include <doctest/doctest.h>
#include "pupil.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <memory>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace {

namespace mx = lab::mixtures;
using nlohmann::json;

lab::SubstanceView held(const char *species, char phase, double mol) {
	const chem::SpeciesTable &table = lab::builtin_table();
	const chem::SpeciesId id = table.find(species);
	REQUIRE_MESSAGE(table.has(id), species);
	lab::SubstanceView s;
	s.species = species;
	s.formula = std::string(table.species(id).formula);
	s.phase = phase;
	s.mol = mol;
	s.g = mol * static_cast<double>(table.molar_mass_ug(id)) * 1e-6;
	return s;
}

// the ids of the rows CONTENTS are
std::set<std::string> names(const std::vector<lab::SubstanceView> &contents) {
	std::set<std::string> out;
	for (const mx::Mixture *m : lab::compendium::mixtures_in(contents, lab::builtin_table())) {
		out.insert(m->id);
	}
	return out;
}
using Names = std::set<std::string>;

// a bench of a dish with 50 g of water and a jar of two salts' crystals, a person's: the jar's contents are tipped by the lab's own command
const char *BENCH = R"({"format": "chem-bench/2", "grid": [40, 30], "room": {"celsius": 20, "air_mol": 1000, "humidity_pct": 0},
	"items": [
		{"id": "dish", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [8, 7], "contents": {"water": {"g": 50}}},
		{"id": "jar", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [20, 7], "contents": {"sodium_chloride": {"g": 20, "particles": 4000000}, "potassium_nitrate": {"g": 20, "particles": 4000000}}}
	]})";

// the dish's contents after SPECIES is tipped into it from the jar, G grams, and the lab left to dissolve it
std::vector<lab::SubstanceView> poured(const char *species, double g) {
	std::string why;
	auto l = lab::Lab::open(BENCH, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	REQUIRE_MESSAGE(l->command(std::string(R"({"do": "tip", "from": "jar", "to": "dish", "species": ")") + species + R"(", "g": )" + std::to_string(g) + "}", why), why);
	REQUIRE_MESSAGE(l->command(R"({"do": "stir", "vessel": "dish", "on": true})", why), why);
	REQUIRE_MESSAGE(l->command(R"({"do": "wait", "seconds": 120})", why), why);
	const lab::LabView view = l->view(); // (kept: item_of points into it)
	const lab::ItemView *dish = lab::item_of(view, "dish");
	REQUIRE(dish != nullptr);
	return dish->contents;
}

} // namespace

TEST_CASE("mixtures screen: salt a lab poured into water is brine by the recognizer, water alone and an arbitrary blend are none (Stage 1704)") {
	// (owed by stage C: a vessel the lab poured, its contents as the lab's view lists them, not contents typed by hand)
	const std::vector<lab::SubstanceView> salted = poured("sodium_chloride", 6.0);
	std::string told;
	for (const lab::SubstanceView &v : salted) {
		told += v.species + " " + std::string(1, v.phase) + (v.wall ? " wall " : " ") + std::to_string(v.mol) + " mol " + std::to_string(v.g) + " g; ";
	}
	// (the dish's own headspace is the room's air, as the readout lists it: air too) 6 g in 50 g of water is 10.7 % by mass, past the 3.5 % of USGS's brine
	const Names both{ "air", "brine" };
	CHECK_MESSAGE(names(salted) == both, told);
	CHECK(names(poured("sodium_chloride", 0.5)) == Names{ "air" }); // 1 % by mass: salty, no brine
	CHECK(names(poured("potassium_nitrate", 6.0)) == Names{ "air" }); // another salt: no brine, no row
	std::string why;
	auto l = lab::Lab::open(BENCH, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	const lab::LabView view = l->view();
	const lab::ItemView *dish = lab::item_of(view, "dish");
	REQUIRE(dish != nullptr);
	CHECK_FALSE(dish->contents.empty()); // (it holds the water: a vessel of nothing would pass the next line for nothing)
	CHECK(names(dish->contents) == Names{ "air" }); // the water before the salt: its headspace only
}

TEST_CASE("mixtures screen: a gas that is mostly steam is steam, not air, whatever air is left in it; humid air is air (Stage 1704)") {
	// SCALE of the table's three-gas air (CIPM-2007's N2 0.780848, O2 0.209390, CO2 0.000400, as 420 ppm room air has them) beside STEAM mol of steam
	const auto gas = [](double steam, double scale) {
		return std::vector<lab::SubstanceView>{ held("steam", 'g', steam), held("nitrogen", 'g', 0.780848 * scale), held("oxygen", 'g', 0.209390 * scale), held("carbon_dioxide", 'g', 0.0004 * scale) };
	};
	CHECK(names(gas(0.0, 1.0)) == Names{ "air" });
	CHECK(names(gas(0.02, 1.0)) == Names{ "air" }); // 2 % water vapour: a saturated room at 20 C, still air (the dry basis ignores it)
	CHECK(names(gas(0.9, 0.1)).empty()); // a flask of steam with some air left in it: mostly steam, not air
	CHECK(names(gas(1.0, 0.01)).empty()); // and with over 0.05 mg of air in it (0.29 g here), as the flask the stage C review described
	CHECK(names({ held("steam", 'g', 5.0) }).empty()); // steam alone: nothing
	// the limit is the row's own, `ignored_at_most`, read from the file, and a row that gives none has no limit
	CHECK(mx::find("air")->proportions.ignored_at_most == doctest::Approx(0.5));
	CHECK(mx::find("brine")->proportions.ignored_at_most == doctest::Approx(1.0));
}

TEST_CASE("mixtures screen: two salts that share an ion are not each read from the whole dissolved matter (Stage 1704)") {
	// a row of two solutes, sodium chloride and potassium chloride, made from the file's brine by adding the second
	json file = json::parse(lab::mixtures_data::MIXTURES_JSON);
	json &brine = file["mixtures"][1];
	REQUIRE(brine["id"] == "brine");
	brine["components"].push_back({ { "species", "potassium_chloride" }, { "part", "solute" } });
	std::string why;
	const std::optional<std::vector<mx::Mixture>> rows = mx::read(file.dump(), lab::builtin_table(), why);
	REQUIRE_MESSAGE(rows.has_value(), why);
	const mx::Mixture *two = nullptr;
	for (const mx::Mixture &m : *rows) {
		two = m.id == "brine" ? &m : two;
	}
	REQUIRE(two != nullptr);
	const chem::SpeciesTable &table = lab::builtin_table();
	const auto reads = [&](const std::vector<lab::SubstanceView> &contents) { return mx::recognizes(*two, contents, table); };
	const lab::SubstanceView water = held("water", 'l', 50.0 / 18.015);
	// both salts dissolved, each ion once: sodium chloride 0.05 mol and potassium chloride 0.05 mol, 7 % by mass of the solutes: brine
	CHECK(reads({ water, held("sodium_ion", 'a', 0.05), held("potassium_ion", 'a', 0.05), held("chloride_ion", 'a', 0.1) }));
	// 0.1 mol of chloride, once, for 0.2 mol of cations: sodium chloride has it, and the potassium left is potassium hydroxide, some other solute; read
	// from the whole dissolved matter, each salt took the same chloride (0.1 mol of each) and the hydroxide's potassium was never seen
	CHECK_FALSE(reads({ water, held("sodium_ion", 'a', 0.1), held("potassium_ion", 'a', 0.1), held("chloride_ion", 'a', 0.1), held("hydroxide_ion", 'a', 0.1) }));
}

TEST_CASE("mixtures screen: the trace of a vessel is one named constant, and no bare literal of it stands in the four files that had it (Stage 1704)") {
	CHECK(mx::TRACE_G == doctest::Approx(0.00005)); // §13.27's 0.05 mg
	for (const char *file : { "ui_compendium.cpp", "names.cpp", "ui_readout.cpp", "ui_booknotes.cpp" }) {
		std::ifstream in(std::filesystem::path(CHEM_REPO_ROOT) / "native" / "game" / "src" / file);
		REQUIRE_MESSAGE(static_cast<bool>(in), file);
		std::ostringstream text;
		text << in.rdbuf();
		CHECK_MESSAGE(text.str().find("0.00005") == std::string::npos, file << " has a bare 0.00005");
		CHECK_MESSAGE(text.str().find("TRACE_G") != std::string::npos, file << " does not read the constant");
	}
}

TEST_CASE("mixtures screen: a mixture met is kept with progress beside the species, an older file loads as none met, one that is not a row is kept and not listed (Stage 1704)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(BENCH, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->set_progress(R"({"format": "chem-progress/1", "done": ["demo"]})", why), why);
	CHECK(ui->met_mixtures().empty());
	CHECK(ui->progress() == R"({"done":["demo"],"format":"chem-progress/1"})"); // (additive: nothing written where none is met)
	const std::string kept = R"({"done":["demo"],"format":"chem-progress/1","met_mixtures":["brine","unobtainium"]})";
	REQUIRE_MESSAGE(ui->set_progress(kept, why), why);
	CHECK(ui->progress() == kept);
	CHECK(ui->met_mixtures() == std::vector<std::string>{ "brine" }); // (unobtainium: no row of the file's)
	CHECK(ui->met_substances().empty()); // (the species' "met" is its own)
	// another screen given it: the same; one refused changes nothing
	std::unique_ptr<lab::Ui> other = lab::Ui::open(BENCH, why);
	REQUIRE(other != nullptr);
	REQUIRE_MESSAGE(other->set_progress(ui->progress(), why), why);
	CHECK(other->progress() == kept);
	CHECK_FALSE(ui->set_progress(R"({"format": "chem-progress/1", "done": [], "met_mixtures": [3]})", why));
	CHECK_FALSE(ui->set_progress(R"({"format": "chem-progress/1", "done": [], "met_mixtures": "brine"})", why));
	CHECK(ui->progress() == kept);
	// Memory: a row met once, a name that is no row never
	lab::compendium::Memory memory;
	CHECK(memory.meet_mixture("air"));
	CHECK_FALSE(memory.meet_mixture("air"));
	CHECK_FALSE(memory.meet_mixture("steel"));
	CHECK_FALSE(memory.meet_mixture("water")); // a species is no mixture
	CHECK(lab::compendium::mixtures_met(memory).size() == 1);
}

TEST_CASE("mixtures screen: CV3 holds of what the memory lists and fires on a corrupted trace (Stage 1704)") {
	lab::compendium::Memory memory;
	memory.meet_mixture("brine");
	const auto listed = [&](std::vector<std::string> ids) { return lab::compendium::check_CV3(memory, ids); };
	std::vector<std::string> shown;
	for (const mx::Mixture *m : lab::compendium::mixtures_met(memory)) {
		shown.push_back(m->id);
	}
	CHECK(shown == std::vector<std::string>{ "brine" });
	CHECK(listed(shown).empty());
	CHECK(listed({}).empty());
	// each corruption of the trace fires it: a row listed that is not met, one that is no row, one listed twice
	CHECK(listed({ "brine", "air" }).rfind("CV3", 0) == 0);
	CHECK(listed({ "brine", "steel" }).rfind("CV3", 0) == 0);
	CHECK(listed({ "brine", "brine" }).rfind("CV3", 0) == 0);
	memory.met_mixtures.insert("steel"); // a save of another build's: kept, but no row, so never listed
	CHECK(lab::compendium::mixtures_met(memory).size() == 1);
	CHECK(listed({ "steel" }).rfind("CV3", 0) == 0);
}

namespace {

// a hand on the screen: the pointer goes where a person's does, a frame at a time, and presses only what the screen shows
struct Hand {
	std::unique_ptr<lab::Ui> ui;
	float x = 960.0f, y = 300.0f;
	bool held = false;
	explicit Hand(const std::string &bench) {
		std::string why;
		ui = lab::Ui::open(bench, why);
		REQUIRE_MESSAGE(ui != nullptr, why);
	}
	void frame() {
		ui->pointer(x, y, held);
		ui->frame(1.0 / 60.0);
		ui->draw();
	}
	void pause(double seconds) {
		for (int k = 0; k < static_cast<int>(std::lround(seconds * 60.0)); ++k) {
			frame();
		}
	}
	void press(const std::string &what) {
		float px = 0.0f, py = 0.0f;
		REQUIRE_MESSAGE(ui->locate(what, px, py), what << " not on the screen");
		for (int k = 1; k <= 24; ++k) { // (a person's reach, 0.4 s)
			const float t = static_cast<float>(k) / 24.0f;
			x += (px - x) * t * 0.3f + (k == 24 ? px - x : 0.0f);
			y += (py - y) * t * 0.3f + (k == 24 ? py - y : 0.0f);
			frame();
		}
		pause(0.1);
		REQUIRE_MESSAGE(ui->name_at(x, y) == what, "at " << what << ": " << ui->name_at(x, y));
		held = true;
		frame();
		held = false;
		frame();
		pause(0.3);
	}
};

// a dish of SALT_G grams of salt, dissolved, in 50 g of water and a jar of the same, the bench's secret limit as LIMITS says ("" none)
std::string dish_bench(double salt_g, const std::string &limits) {
	return std::string(R"({"format": "chem-bench/2", "grid": [30, 16], "room": {"celsius": 20, "air_mol": 1000, "humidity_pct": 0}, )") + (limits.empty() ? "" : R"("limits": {"secret": )" + limits + "}, ") +
			R"("items": [{"id": "dish", "at": [10, 7], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "contents": {"water": {"g": 50}, "sodium_chloride_aq": {"mol": )" +
			std::to_string(salt_g / 58.44) + R"(}}}, {"id": "jar", "at": [22, 7], "kind": "vessel", "volume_ml": 50, "wall": "glass", "wall_g": 40, "contents": {"calcium_carbonate": {"g": 5}}}]})";
}

} // namespace

TEST_CASE("mixtures screen: at a person's pace, a dish of salt water the hand picks out meets brine and air, kept in progress; a weak solution meets air only; a secret bench's vessel meets none (Stage 1704)") {
	struct Bench {
		const char *what;
		double salt_g;
		std::string limits;
		std::vector<std::string> met;
	};
	const Bench benches[] = {
		{ "10 % salt water on an open bench", 6.0, "", { "air", "brine" } },
		{ "1 % salt water: salty, no brine", 0.5, "", { "air" } },
		{ "10 % salt water on a secret bench", 6.0, "true", {} },
	};
	for (const Bench &b : benches) {
		CAPTURE(std::string(b.what));
		Hand hand(dish_bench(b.salt_g, b.limits));
		hand.pause(2.0);
		CHECK(hand.ui->met_mixtures().empty()); // (nothing handled yet: nothing met, the list of the dish's contents is not read)
		hand.press("item:dish");
		hand.pause(0.5);
		CHECK_MESSAGE(hand.ui->met_mixtures() == b.met, json(hand.ui->met_mixtures()).dump());
		// the list agrees with the saved memory (NOT CV3 held on a screen: both are the same met set, and no list is drawn yet; the second part passes the ids actually drawn)
		const json progress = json::parse(hand.ui->progress());
		lab::compendium::Memory memory;
		for (const json &id : progress.value("met_mixtures", json::array())) {
			memory.meet_mixture(id.get<std::string>());
		}
		const std::vector<std::string> listed = hand.ui->met_mixtures();
		CHECK(lab::compendium::check_CV3(memory, listed).empty());
		CHECK(progress.contains("met_mixtures") == !b.met.empty());
		// and the check fires where a mixture the run has not met is listed (a corrupted list)
		for (const char *id : { "air", "brine", "limewater" }) {
			if (std::find(listed.begin(), listed.end(), id) == listed.end()) {
				std::vector<std::string> bad = listed;
				bad.push_back(id);
				CHECK_MESSAGE(lab::compendium::check_CV3(memory, bad).rfind("CV3", 0) == 0, id);
			}
		}
	}
}

TEST_CASE("mixtures screen: calcium hydroxide a lab tipped into water, an hour on, is limewater and no longer air, read as the screen reads a handled vessel (Stage 1704, a finding, nothing fitted)") {
	// the lab's own dissolved oxygen and absorbed carbon dioxide are dissolved matter too, against the row's 1 % `foreign`; the limewater takes the headspace's carbon dioxide, so the gas is no longer air
	std::string why;
	auto l = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [40, 30], "room": {"celsius": 20, "air_mol": 1000, "humidity_pct": 0},
		"items": [{"id": "dish", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [8, 7], "contents": {"water": {"g": 100}}},
			{"id": "jar", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [20, 7], "contents": {"calcium_hydroxide": {"g": 5, "particles": 4000000}}}]})", why);
	REQUIRE_MESSAGE(l != nullptr, why);
	REQUIRE_MESSAGE(l->command(R"({"do": "tip", "from": "jar", "to": "dish", "species": "calcium_hydroxide", "g": 0.5})", why), why);
	REQUIRE_MESSAGE(l->command(R"({"do": "stir", "vessel": "dish", "on": true})", why), why);
	REQUIRE_MESSAGE(l->command(R"({"do": "wait", "seconds": 3600})", why), why);
	const lab::LabView view = l->view();
	const lab::ItemView *dish = lab::item_of(view, "dish");
	REQUIRE(dish != nullptr);
	std::vector<lab::SubstanceView> held; // (what meet_frame passes: no wall, no dissolved trace)
	for (const lab::SubstanceView &v : dish->contents) {
		if (!v.wall && !(v.phase == 'a' && v.g < mx::TRACE_G)) {
			held.push_back(v);
		}
	}
	const std::set<std::string> got = names(held);
	std::string told;
	for (const lab::SubstanceView &v : held) {
		told += v.species + " " + std::string(1, v.phase) + " " + std::to_string(v.g) + " g; ";
	}
	CAPTURE(told);
	CHECK(got.count("limewater") == 1);
	CHECK(got.count("air") == 0);
}
