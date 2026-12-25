// Stage 1433: the reference tables a bench gives (GAME_SPEC §13.35, §18 RT1; docs/roadmap/REFERENCE_TABLES.md stage
// RT-A; docs/TDD_1433_REFERENCE_TABLES.md). Four tables made from the data and the model, never typed in: densities
// (each solid's and liquid's own sourced number, and salt water at three strengths, the bench's own solution density),
// how much of each salt water takes at 0, 20, 60 and 100 C (the model's own equilibrium), and the dyes' colours and the
// metals' willingness (declared: they wait for Stages 1368's and 1173's charts). A bench's "tools" gives them, each with
// the rows it names; a puzzle only those it gives.
#include "chem/species.hpp"
#include "chem/thermo.hpp"
#include "chem/world.hpp"
#include "chemdata/provenance.hpp"
#include "lab/calculator.hpp"
#include "lab/compendium_page.hpp"
#include "lab/lab.hpp"
#include "lab/predict.hpp"
#include "lab/reference_tables.hpp"
#include "lab/schema.hpp"
#include "lab/tables.hpp"
#include <doctest/doctest.h>
#include "pupil.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace {

using lab::reftab::RefTable;
using lab::reftab::Table;
using lab::reftab::Where;

std::shared_ptr<const chemdata::Sources> data_sources() {
	static const std::shared_ptr<const chemdata::Sources> s = [] {
		std::string why;
		auto r = chemdata::read_sources(pupil::read("data/sources.json"), chemdata::OFFICIAL, why);
		REQUIRE_MESSAGE(r != nullptr, why);
		return r;
	}();
	return s;
}

const lab::page::Works &data_works() {
	static const lab::page::Works works = [] {
		lab::page::Works w;
		std::string why;
		REQUIRE_MESSAGE(lab::page::read_works(pupil::read("data/references.json"), w, why), why);
		return w;
	}();
	return works;
}

const RefTable &made(Table t) {
	static std::vector<std::unique_ptr<RefTable>> tables(lab::reftab::TABLE_NAMES.size());
	std::unique_ptr<RefTable> &at = tables[static_cast<size_t>(t)];
	if (at == nullptr) {
		at = std::make_unique<RefTable>(lab::reftab::make(t, lab::builtin_tables(), data_sources().get(), data_works()));
	}
	return *at;
}

bool has(const std::string &s, const std::string &part) {
	return s.find(part) != std::string::npos;
}

std::vector<std::string> keys_of(const RefTable &t) {
	std::vector<std::string> out;
	for (const lab::reftab::Row &r : t.rows) {
		out.push_back(r.key);
	}
	return out;
}

// every bench the data has: the catalogue's benches and the puzzles
std::vector<std::string> data_benches() {
	std::vector<std::string> out;
	for (const char *dir : { "data/benches", "data/puzzles" }) {
		for (const auto &f : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + "/" + dir)) {
			if (f.path().extension() == ".json") {
				out.push_back(std::string(dir) + "/" + f.path().filename().string());
			}
		}
	}
	std::sort(out.begin(), out.end());
	return out;
}

} // namespace

TEST_CASE("reference tables: densities, each solid's and liquid's own sourced number to its own places, salt water the bench's own (Stage 1433)") {
	const RefTable &t = made(Table::densities);
	CHECK(t.title == "Densities");
	CHECK(t.heading == "g in each mL, at 25 \xC2\xB0" "C");
	REQUIRE(t.columns.size() == 1);
	CHECK(t.columns[0].unit == "g/mL");
	CHECK(t.waits.empty());
	// the data's own numbers, to the places the data gives them, each standing on its own entry
	const std::pair<const char *, const char *> given[] = { { "aluminium", "2.7 g/mL" }, { "iron", "7.874 g/mL" }, { "lead", "11.34 g/mL" }, { "water", "0.997048 g/mL" }, { "mercury", "13.53359 g/mL" } };
	for (const auto &[key, value] : given) {
		const lab::reftab::Row *r = t.row(key);
		REQUIRE_MESSAGE(r != nullptr, key);
		REQUIRE(r->cells.size() == 1);
		CHECK(r->cells[0].value == value);
		REQUIRE(r->cells[0].sources.size() == 1);
		CHECK(r->cells[0].sources[0].path == lab::page::species_path(key, "density"));
		CHECK_FALSE(lab::reftab::model_own(r->cells[0]));
		CHECK(r->species == key);
	}
	CHECK(t.row("aluminium")->name == "aluminium");
	// no gas, nothing dissolved, no vessel's wall
	const chem::SpeciesTable &table = *lab::builtin_tables().species;
	for (const lab::reftab::Row &r : t.rows) {
		const chem::SpeciesDef &d = table.species(table.find(r.species));
		CHECK_MESSAGE((d.phase == chem::Phase::Solid || d.phase == chem::Phase::Liquid), r.key);
		CHECK_FALSE_MESSAGE(d.wall, r.key);
	}
	// salt water at 5, 10 and 20 %: the model's own, the density the bench gives such a liquid (chem::liquid_density at
	// 25 C over the salt's ions and the water, as a bench sets them out), denser the stronger
	std::vector<const lab::reftab::Row *> salt;
	for (const lab::reftab::Row &r : t.rows) {
		if (r.key == "salt water") {
			salt.push_back(&r);
		}
	}
	REQUIRE(salt.size() == 3);
	CHECK(salt[0]->name == "salt water, 5 %");
	CHECK(salt[2]->name == "salt water, 20 %");
	const double percent[] = { 5.0, 10.0, 20.0 };
	const double measured_20c[] = { 1.0340, 1.0707, 1.1478 }; // (CRC Handbook, "Concentrative properties of aqueous solutions": NaCl at 20 C)
	double last = 0.997;
	const chem::SpeciesId nacl = table.find("sodium_chloride_aq"), water = table.find("water");
	for (int k = 0; k < 3; ++k) {
		const lab::page::Fact &c = salt[static_cast<size_t>(k)]->cells[0];
		CHECK(lab::reftab::model_own(c));
		CHECK(salt[static_cast<size_t>(k)]->species == "sodium_chloride");
		const double shown = std::stod(c.value);
		CHECK(shown > last);
		last = shown;
		// the bench's own: 100 g of the solution as a bench gives it (the water's grams, the salt's moles)
		chem::CellState state;
		state.amount.assign(static_cast<size_t>(table.species_count()), 0);
		bool ok = false;
		state.amount[static_cast<size_t>(water.index)] = chem::amount_from_mol((100.0 - percent[k]) / 18.015, ok).quanta;
		chem::put_amount(table, state, nacl, chem::amount_from_mol(percent[k] / (static_cast<double>(table.molar_mass_ug(table.find("sodium_chloride"))) * 1e-6), ok).quanta);
		double rho = 0.0;
		REQUIRE(chem::liquid_density(table, state, 298.15, rho));
		CHECK(shown == doctest::Approx(rho / 1000.0).epsilon(6e-4)); // (shown to four figures)
		CHECK(shown == doctest::Approx(measured_20c[k]).epsilon(0.03)); // (the limit set before the numbers were seen)
		// it stands on water's density, the ions' volumes and the elements' weights, each sourced
		CHECK(std::any_of(c.sources.begin(), c.sources.end(), [](const lab::page::Source &s) { return s.path == "species.json/species/water/density"; }));
		CHECK(std::any_of(c.sources.begin(), c.sources.end(), [](const lab::page::Source &s) { return has(s.path, "/volume_cm3"); }));
		CHECK(lab::page::check_PG1(std::span<const lab::page::Fact>(&c, 1), data_works()).empty());
	}
	MESSAGE("densities: " << t.rows.size() << " rows, " << t.left_off.size() << " left off for want of a source");
	CHECK(t.rows.size() > 50);
}

TEST_CASE("reference tables: how much of each salt water takes at 0, 20, 60 and 100 C, the model's own; Stage 58's copper sulfate is one row (Stage 1433)") {
	const RefTable &t = made(Table::solubility);
	CHECK(t.title == "Solubility");
	CHECK(t.heading == "g in 100 g of water");
	REQUIRE(t.columns.size() == lab::reftab::SOLUBILITY_C.size());
	CHECK(t.columns[0].label == "0 \xC2\xB0" "C");
	CHECK(t.columns[3].label == "100 \xC2\xB0" "C");
	const lab::Tables tables = lab::builtin_tables();
	const chem::SpeciesTable &table = *tables.species;
	// every row a solid with a way into water in the model
	for (const lab::reftab::Row &r : t.rows) {
		const chem::SpeciesId id = table.find(r.species);
		CHECK_MESSAGE(lab::calc::crystallization_of(table, tables.reactions, id) != nullptr, r.key);
		CHECK(r.cells.size() == t.columns.size());
		for (const lab::page::Fact &c : r.cells) {
			CHECK((c.value.empty() || lab::reftab::model_own(c)));
		}
	}
	// copper sulfate under its blue crystals: Stage 58's page (calc::solubility over the pentahydrate's crystallization),
	// in g of CuSO4 in 100 g of water
	const lab::reftab::Row *blue = t.row("copper_sulfate_pentahydrate");
	REQUIRE(blue != nullptr);
	for (const chem::Reaction &r : tables.reactions) {
		if (r.id() != "pentahydrate_crystallization") {
			continue;
		}
		for (size_t k = 0; k < lab::reftab::SOLUBILITY_C.size(); ++k) {
			const double m = lab::calc::solubility(table, r, table.find("copper_sulfate_aq"), lab::reftab::SOLUBILITY_C[k] + 273.15);
			REQUIRE(!blue->cells[k].value.empty());
			CHECK_MESSAGE(std::stod(blue->cells[k].value) == doctest::Approx(m * 159.61 / 10.0).epsilon(6e-3), blue->cells[k].value);
		}
	}
	// saltpetre, given by its measured solubility (its rows sourced: the page's rule knows them), takes far more hot than
	// cold: 13.1 g at 0 C (1.3 mol/kg), past 10 mol/kg at 60 C (found since the search reaches 16 mol/kg); past 16 mol/kg
	// at 100 C the model searches no further, a dash
	const lab::reftab::Row *saltpetre = t.row("potassium_nitrate");
	REQUIRE(saltpetre != nullptr);
	REQUIRE(!saltpetre->cells[0].value.empty());
	REQUIRE(!saltpetre->cells[2].value.empty());
	CHECK(std::stod(saltpetre->cells[0].value) == doctest::Approx(1.3 * 101.1 / 10.0).epsilon(0.1));
	CHECK(std::stod(saltpetre->cells[2].value) > 3.0 * std::stod(saltpetre->cells[0].value));
	CHECK(std::any_of(saltpetre->cells[0].sources.begin(), saltpetre->cells[0].sources.end(), [](const lab::page::Source &s) { return has(s.path, "potassium_nitrate/dissolves/molality/"); }));
	const lab::reftab::Row *salt = t.row("sodium_chloride");
	REQUIRE(salt != nullptr);
	CHECK(salt->name == "table salt");
	const lab::page::Fact &c20 = salt->cells[1];
	CHECK(has(c20.value, " g"));
	CHECK(std::any_of(c20.sources.begin(), c20.sources.end(), [](const lab::page::Source &s) { return s.path == "elements.json/elements/Na/mass"; }));
	CHECK(std::any_of(c20.sources.begin(), c20.sources.end(), [](const lab::page::Source &s) { return has(s.path, "sodium_ion/thermo/"); }));
	MESSAGE("solubility: " << t.rows.size() << " salts; table salt at 20 C " << c20.value << ", saltpetre at 0 and 100 C " << saltpetre->cells[0].value << ", " << saltpetre->cells[3].value);
}

TEST_CASE("reference tables: the dyes' colours and the metals' willingness are declared, waiting for their charts (Stage 1433)") {
	for (const Table which : { Table::dyes, Table::metals }) {
		const RefTable &t = made(which);
		CHECK(t.rows.empty());
		CHECK_FALSE(t.waits.empty());
		CHECK_FALSE(t.heading.empty());
		CHECK_FALSE(t.columns.empty());
	}
	CHECK(has(made(Table::dyes).waits, "1368"));
	CHECK(has(made(Table::metals).waits, "1173"));
}

TEST_CASE("reference tables: a bench's tools give each table, all its rows or those it names; in a puzzle only those given (Stage 1433)") {
	const std::string plain = R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": []})";
	const std::string named = R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [], "tools": ["calculator", "reference:solubility", {"reference:densities": ["aluminium", "iron", "lead", "water", "salt water"]}]})";
	// none said: every aid, every row, but in a puzzle, where none (the calculator's rule, one for every aid)
	for (const Where w : { Where::free_lab, Where::tutorial }) {
		const lab::reftab::Given g = lab::reftab::given(plain, w);
		CHECK(g.calculator);
		REQUIRE(g.tables.size() == 4);
		for (const auto &n : g.tables) {
			CHECK(n.all);
		}
	}
	const lab::reftab::Given none = lab::reftab::given(plain, Where::puzzle);
	CHECK_FALSE(none.calculator);
	CHECK(none.tables.empty());
	// said: only what it says, wherever it is
	for (const Where w : { Where::free_lab, Where::puzzle }) {
		const lab::reftab::Given g = lab::reftab::given(named, w);
		CHECK(g.calculator);
		REQUIRE(g.tables.size() == 2);
		REQUIRE(g.table(Table::densities) != nullptr);
		CHECK_FALSE(g.table(Table::densities)->all);
		CHECK(g.table(Table::densities)->rows == std::vector<std::string>{ "aluminium", "iron", "lead", "water", "salt water" });
		REQUIRE(g.table(Table::solubility) != nullptr);
		CHECK(g.table(Table::solubility)->all);
		CHECK(g.table(Table::dyes) == nullptr);
	}
	const lab::reftab::Given only = lab::reftab::given(R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [], "tools": ["reference:metals"]})", Where::free_lab);
	CHECK_FALSE(only.calculator);
	CHECK(lab::predict::calculator_allowed(R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [], "tools": ["reference:metals"]})", lab::predict::Where::free_lab) == only.calculator);
	// the table as the bench gives it: its named rows alone (salt water's three strengths)
	const RefTable d = lab::reftab::given_rows(made(Table::densities), lab::reftab::given(named, Where::puzzle).table(Table::densities)->rows);
	CHECK(keys_of(d) == std::vector<std::string>{ "aluminium", "iron", "lead", "water", "salt water", "salt water", "salt water" });
	const std::string gold[] = { "aluminium", "gold", "this cup" };
	CHECK(lab::reftab::unknown_rows(made(Table::densities), gold) == "gold, this cup");
	// the field is the bench format's own: either form opens; an aid or a table it does not know is refused by name
	std::string why;
	CHECK_MESSAGE(lab::schema::check(named, "chem-bench/2", why), why);
	CHECK_MESSAGE(lab::Lab::open(named, why) != nullptr, why);
	CHECK_FALSE(lab::schema::check(R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [], "tools": ["reference:colours"]})", "chem-bench/2", why));
	CHECK(has(why, "tools[0]"));
	CHECK_FALSE(lab::schema::check(R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [], "tools": [{"reference:colours": ["water"]}]})", "chem-bench/2", why));
	CHECK(has(why, "reference:colours"));
	CHECK_FALSE(lab::schema::check(R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [], "tools": [{"reference:densities": "water"}]})", "chem-bench/2", why));
}

TEST_CASE("reference tables: RT1 holds on every table, whole and as each bench of the data gives it (Stage 1433)") {
	const chem::SpeciesTable &table = *lab::builtin_tables().species;
	const lab::page::Works &works = data_works();
	size_t benches = 0;
	for (const std::string &path : data_benches()) {
		const std::string text = pupil::read(path);
		const std::vector<std::string> vessels = lab::reftab::vessels_of(text);
		const Where where = path.rfind("data/puzzles/", 0) == 0 ? Where::puzzle : Where::free_lab;
		for (const lab::reftab::Given::Named &n : lab::reftab::given(text, where).tables) {
			const RefTable &whole = made(n.table);
			CHECK_MESSAGE(lab::reftab::unknown_rows(whole, n.rows).empty(), path);
			const RefTable shown = n.all ? whole : lab::reftab::given_rows(whole, n.rows);
			const std::string rt1 = lab::reftab::check_RT1(shown, table, works, n.all ? nullptr : &n.rows, vessels);
			CHECK_MESSAGE(rt1.empty(), path << ": " << rt1);
		}
		++benches;
	}
	MESSAGE(benches << " benches");
	for (const std::string_view name : lab::reftab::TABLE_NAMES) {
		Table t{};
		REQUIRE(lab::reftab::table_named(name, t));
		CHECK(lab::reftab::name_of(t) == name);
		CHECK_MESSAGE(lab::reftab::check_RT1(made(t), table, works, nullptr, {}).empty(), name);
	}
}

TEST_CASE("reference tables: RT1 fires on an unsourced row, a row the bench did not name, a row naming a vessel and a row that is no substance (Stage 1433)") {
	const chem::SpeciesTable &table = *lab::builtin_tables().species;
	const lab::page::Works &works = data_works();
	const std::vector<std::string> named{ "aluminium", "iron", "lead", "water", "salt water" };
	const RefTable good = lab::reftab::given_rows(made(Table::densities), named);
	REQUIRE(lab::reftab::check_RT1(good, table, works, &named, {}).empty());
	// a number on no source (its entry gone), and one on none at all
	RefTable bad = good;
	bad.rows[0].cells[0].sources[0].entry = nullptr;
	CHECK(has(lab::reftab::check_RT1(bad, table, works, &named, {}), "RT1"));
	bad = good;
	bad.rows[0].cells[0].sources.clear();
	CHECK(has(lab::reftab::check_RT1(bad, table, works, &named, {}), "RT1"));
	bad = good;
	for (lab::page::Fact &c : bad.rows[0].cells) {
		c.value.clear();
	}
	CHECK(has(lab::reftab::check_RT1(bad, table, works, &named, {}), "shows no number"));
	// a row the bench did not name
	const std::vector<std::string> fewer{ "aluminium", "iron", "lead", "water" };
	CHECK(has(lab::reftab::check_RT1(good, table, works, &fewer, {}), "salt water"));
	// a row naming a vessel: its key or its name one of the bench's (a secret bench's "this cup")
	bad = good;
	bad.rows[0].key = "this_cup";
	bad.rows[0].name = "this cup";
	const std::vector<std::string> cup{ "this cup" };
	const std::vector<std::string> named_cup{ "this_cup", "iron", "lead", "water", "salt water" };
	CHECK(has(lab::reftab::check_RT1(bad, table, works, &named_cup, cup), "vessel"));
	const std::string bench = R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [{"id": "mystery", "kind": "vessel", "volume_ml": 50, "labels": [{"type": "name", "text": "the odd one"}]}]})";
	const std::vector<std::string> vessels = lab::reftab::vessels_of(bench);
	CHECK(vessels == std::vector<std::string>{ "mystery", "the odd one" });
	bad = good;
	bad.rows[1].key = "mystery";
	const std::vector<std::string> named_mystery{ "aluminium", "mystery", "lead", "water", "salt water" };
	CHECK(has(lab::reftab::check_RT1(bad, table, works, &named_mystery, vessels), "vessel"));
	// a vessel named for what it holds is no matter: the row is the kind ("water", a bottle's id on many benches)
	const std::vector<std::string> bottle{ "water", "salt water" };
	CHECK(lab::reftab::check_RT1(good, table, works, &named, bottle).empty());
	// a row that is no kind of substance the tables have, or keyed as none
	bad = good;
	bad.rows[0].species = "unobtainium";
	CHECK(has(lab::reftab::check_RT1(bad, table, works, &named, {}), "no substance"));
	bad = good;
	bad.rows[0].key = "the grey one";
	const std::vector<std::string> named_grey{ "the grey one", "iron", "lead", "water", "salt water" };
	CHECK(has(lab::reftab::check_RT1(bad, table, works, &named_grey, {}), "not named as a kind"));
}

TEST_CASE("reference tables: a table printed, its heading, its rows and their sources (Stage 1433)") {
	const std::vector<std::string> named{ "aluminium", "water", "salt water" };
	const std::string text = lab::reftab::printed(lab::reftab::given_rows(made(Table::densities), named), data_works());
	CHECK(has(text, "Densities"));
	CHECK(has(text, "g in each mL, at 25 \xC2\xB0" "C"));
	CHECK(has(text, "aluminium"));
	CHECK(has(text, "2.7 g/mL"));
	CHECK(has(text, "salt water, 20 %"));
	CHECK(has(text, "model"));
	CHECK_FALSE(has(text, "lead"));
	CHECK(has(lab::reftab::printed(made(Table::metals), data_works()), "1173"));
}
