// A salt by its solubility as a set of tables is read (GAME_SPEC §8 "A salt by its solubility"; Stage 539,
// docs/TDD_539_SALTS_ON_DEMAND.md) and an acid by its constant (Stage 563): what a pack's salt or acid is made of, what a
// listed reaction keeps, what is refused.
#include "chem/thermo.hpp"
#include "chem/world.hpp"
#include "chemdata/tables.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace {

using nlohmann::json;
using Change = std::function<void(json &)>;

chemdata::Files with(const std::map<std::string, Change> &changes) {
	const chemdata::Files disk = chemdata::directory(std::string(CHEM_REPO_ROOT) + "/data");
	std::map<std::string, std::string> texts;
	for (const auto &[name, change] : changes) {
		std::string text;
		REQUIRE(disk.read(name, text));
		json j = json::parse(text);
		change(j);
		texts[name] = j.dump();
	}
	chemdata::Files files = disk;
	files.read = [disk, texts](std::string_view asked, std::string &out) {
		const auto own = texts.find(std::string(asked));
		if (own != texts.end()) {
			out = own->second;
			return true;
		}
		return disk.read(asked, out);
	};
	return files;
}
std::shared_ptr<const chemdata::TableSet> made(const std::map<std::string, Change> &changes) {
	std::string why;
	const auto set = chemdata::load_tables(with(changes), why);
	REQUIRE_MESSAGE(set != nullptr, why);
	return set;
}
Change more(json row) {
	return [row](json &j) { j.at("species").push_back(row); };
}
const chemdata::SpeciesRow *row_of(const chemdata::TableSet &set, const std::string &id) {
	for (const chemdata::SpeciesRow &r : set.species) {
		if (r.id == id) {
			return &r;
		}
	}
	return nullptr;
}
const chemdata::ReactionRow *change_of(const chemdata::TableSet &set, const std::string &id) {
	for (const chemdata::ReactionRow &r : set.reactions) {
		if (r.id == id) {
			return &r;
		}
	}
	return nullptr;
}
bool estimated(const chemdata::SpeciesRow &row, const char *what, const char *method) {
	return std::find(row.estimated.begin(), row.estimated.end(), std::pair<std::string, std::string>(what, method)) != row.estimated.end();
}

// (Stage 563) how much of a salt a kilogram of water holds at a temperature: the least at which it would come out (found
// from a thin solution up: far past it a pair's terms, fitted to what dissolves, may turn over)
double holds(const chemdata::TableSet &set, const chemdata::ReactionRow &r, double celsius) {
	const chem::SpeciesTable &table = set.table();
	const auto comes_out = [&](double m) {
		chem::CellState cell;
		cell.amount.assign(static_cast<size_t>(table.species_count()), 0);
		cell.particles.assign(static_cast<size_t>(table.species_count()), 0);
		for (int s = 0; s < table.species_count(); ++s) {
			if (table.species(chem::SpeciesId{ s }).id == "water") {
				chem::put_amount(table, cell, chem::SpeciesId{ s }, static_cast<int64_t>(55.508 * 1e12));
			}
		}
		for (const chem::Term &t : r.terms) {
			if (table.species(t.species).phase == chem::Phase::Aqueous) {
				chem::put_amount(table, cell, t.species, static_cast<int64_t>(m * -t.nu * 1e12));
			}
		}
		bool defined = false;
		const double a = chem::affinity(table, cell, r.terms, celsius + 273.15, defined);
		REQUIRE(defined);
		return a > 0.0;
	};
	double hi = 1e-3;
	while (hi < 60.0 && !comes_out(hi)) {
		hi *= 1.05;
	}
	double lo = hi / 1.05;
	for (int k = 0; k < 40; ++k) {
		const double m = 0.5 * (lo + hi);
		(comes_out(m) ? hi : lo) = m;
	}
	return lo;
}
// a salt of a pack's beside the table's own of that formula: a form of its own
json soluble(const char *id, const char *formula, double density, json dissolves) {
	return { { "id", id }, { "formula", formula }, { "phase", "s" }, { "form", "tried" }, { "density", density }, { "dissolves", std::move(dissolves) } };
}
json points(std::initializer_list<std::pair<double, double>> curve) {
	json out = json::array();
	for (const auto &[celsius, molality] : curve) {
		out.push_back({ celsius, molality });
	}
	return out;
}

// copper(II) chromate, as a pack would bring it (minteq.v4.dat's constant; no heat of it is measured)
json copper_chromate() {
	return { { "id", "copper_chromate" }, { "formula", "CuCrO4" }, { "phase", "s" }, { "density", 4.0 }, { "dissolves", { { "log_k", -5.44 } } } };
}
double log_k(const chemdata::TableSet &set, const chemdata::ReactionRow &r) { // of the solid's going into the solution
	double h = 0.0, s = 0.0;
	for (const chem::Term &t : r.terms) {
		h += t.nu * set.species[static_cast<size_t>(t.species.index)].hf;
		s += t.nu * set.species[static_cast<size_t>(t.species.index)].s0;
	}
	return (h - 298.15 * s) / (chem::GAS_CONSTANT * 298.15 * std::log(10.0));
}

} // namespace

TEST_CASE("salt family: a pack's salt of a formula, a density and a constant is a solid with its precipitation (Stage 539)") {
	const auto set = made({ { "species.json", more(copper_chromate()) } });
	const chemdata::SpeciesRow *salt = row_of(*set, "copper_chromate");
	REQUIRE(salt != nullptr);
	CHECK(salt->has_thermo);
	CHECK(estimated(*salt, "s0", "volume_entropy"));
	CHECK(estimated(*salt, "cp", "kopp"));
	const chemdata::ReactionRow *made_with = change_of(*set, "copper_chromate_precipitation");
	REQUIRE(made_with != nullptr);
	CHECK(made_with->family);
	CHECK(made_with->terms.size() == 3);
	CHECK(std::abs(log_k(*set, *made_with) - -5.44) < 1e-9);
	CHECK(made_with->explain.find("copper") != std::string::npos);
	CHECK(made_with->explain.find("chromate") != std::string::npos);
}

TEST_CASE("salt family: a salt whose heat is measured keeps it, and a listed reaction stands in place of the family's (Stage 539)") {
	json warm = copper_chromate();
	warm["dissolves"]["kj"] = -12.5;
	warm["dissolves"]["cp"] = 130.0;
	const auto set = made({ { "species.json", more(warm) }, { "reactions.json", [](json &j) {
		j.at("reactions").push_back({ { "id", "copper_chromate_comes_out" }, { "explain", "Listed." }, { "notice", { { "level", "detail" }, { "says", "copper chromate comes out" } } },
				{ "equation", "Cu+2(aq) + CrO4-2(aq) -> CuCrO4(s)" }, { "kinetics", { { "law", "equilibrium" } } } });
	} } });
	const chemdata::SpeciesRow *salt = row_of(*set, "copper_chromate");
	REQUIRE(salt != nullptr);
	CHECK(salt->cp == 130.0);
	CHECK(salt->estimated.empty());
	CHECK(change_of(*set, "copper_chromate_precipitation") == nullptr);
	const chemdata::ReactionRow *listed = change_of(*set, "copper_chromate_comes_out");
	REQUIRE(listed != nullptr);
	CHECK(std::abs(log_k(*set, *listed) - -5.44) < 1e-9);
}

TEST_CASE("salt family: a \"dissolves\" that cannot be is refused with its reason (Stage 539)") {
	const auto changed = [](const Change &change) {
		json row = copper_chromate();
		change(row);
		return row;
	};
	const struct {
		const char *why;
		json row;
	} refused[] = {
		{ "a solid's with a density and no thermo", changed([](json &r) { r["thermo"] = { { "hf_kj", -800 }, { "cp", 130 }, { "s0", 130 } }; }) },
		{ "a solid's with a density and no thermo", changed([](json &r) { r.erase("density"); }) },
		{ "gives log_k", changed([](json &r) { r["dissolves"] = { { "kj", 10 } }; }) },
		{ "one of them", changed([](json &r) { r["dissolves"]["molality"] = json::array({ json::array({ 25, 1.0 }) }); }) }, // (Stage 563)
		{ "no number of its", changed([](json &r) { r["dissolves"]["colour"] = 1; }) },
		{ "cp that is not above nought", changed([](json &r) { r["dissolves"]["cp"] = 0; }) },
		{ "is not the table's ions", changed([](json &r) { r["formula"] = "CuO"; r["form"] = "packs"; }) },
		{ "under nought", changed([](json &r) { r["dissolves"]["kj"] = 500; }) },
		// (Stage 880) where it was tested
		{ "is a solid's with a \"dissolves\"", changed([](json &r) { r.erase("dissolves"); r["tested"] = { { "celsius", json::array({ 0, 50 }) } }; }) },
		{ "is not [from, to]", changed([](json &r) { r["tested"] = { { "celsius", json::array({ 50, 0 }) } }; }) },
		{ "an ion and the most molality of it", changed([](json &r) { r["tested"] = { { "ion", "hydrogen_ion" } }; }) },
		{ "no dissolved species of the table", changed([](json &r) { r["tested"] = { { "ion", "kryptonite" }, { "molality", 0.5 } }; }) },
		{ "not one of its (celsius, ion, molality)", changed([](json &r) { r["tested"] = { { "colour", 1 } }; }) },
	};
	for (const auto &c : refused) {
		std::string why;
		CHECK(chemdata::load_tables(with({ { "species.json", more(c.row) } }), why) == nullptr);
		CHECK_MESSAGE(why.find(c.why) != std::string::npos, why);
	}
}

TEST_CASE("salt family: a salt known by how much of it water holds is saturated there, by the table's own activities (Stage 563)") {
	// (round values: what the reader makes of a row is tested here, not the row. By temperature, Epsom salt's)
	const auto set = made({ { "species.json", [](json &j) {
		j.at("species").push_back(soluble("a_nitrate", "KNO3", 2.11, { { "molality", points({ { 25, 3.8 } }) }, { "kj", 34.9 } }));
		j.at("species").push_back(soluble("b_nitrate", "Ba(NO3)2", 3.24, { { "molality", points({ { 25, 0.39 } }) } }));
		j.at("species").push_back(soluble("epsom", "MgSO4.7H2O", 1.68, { { "molality", points({ { 0, 1.85 }, { 25, 3.0 }, { 40, 3.7 } }) } }));
	} } });
	const auto precipitation = [&](const char *id) -> const chemdata::ReactionRow & {
		const chemdata::ReactionRow *r = change_of(*set, std::string(id) + "_precipitation");
		REQUIRE(r != nullptr);
		return *r;
	};
	CHECK(std::abs(holds(*set, precipitation("a_nitrate"), 25) / 3.8 - 1.0) < 1e-6);
	CHECK(std::abs(holds(*set, precipitation("b_nitrate"), 25) / 0.39 - 1.0) < 1e-6);
	for (const auto &[celsius, molality] : std::initializer_list<std::pair<double, double>>{ { 0, 1.85 }, { 25, 3.0 }, { 40, 3.7 } }) {
		CHECK(std::abs(holds(*set, precipitation("epsom"), celsius) / molality - 1.0) < 0.03);
	}
	CHECK(std::abs(log_k(*set, precipitation("epsom")) - -1.88) < 0.03); // (epsomite's, pitzer.dat: what the activities are for)
	double heat = 0.0;
	for (const chem::Term &t : precipitation("a_nitrate").terms) {
		heat -= t.nu * set->species[static_cast<size_t>(t.species.index)].hf;
	}
	CHECK(std::abs(heat - 34.9e3) < 1e-6); // (its measured heat kept)
	CHECK(row_of(*set, "a_nitrate")->s0 > 0.0);
	CHECK(estimated(*row_of(*set, "b_nitrate"), "s0", "volume_entropy")); // (one temperature and no heat)
	CHECK_FALSE(estimated(*row_of(*set, "epsom"), "s0", "volume_entropy")); // (its curve says it)
}

TEST_CASE("salt family: a soluble salt's crystals grow and dissolve as the listed ones' do (Stage 563)") {
	const auto set = made({ { "species.json", more(soluble("a_nitrate", "KNO3", 2.11, { { "molality", points({ { 25, 3.8 } }) }, { "kj", 34.9 } })) } });
	const chemdata::ReactionRow *made_with = change_of(*set, "a_nitrate_precipitation"), *listed = change_of(*set, "potassium_chloride_crystallization");
	REQUIRE(made_with != nullptr);
	REQUIRE(listed != nullptr);
	CHECK(made_with->kinetics.law == chem::Kinetics::Law::Surface);
	CHECK(made_with->kinetics.prefactor == listed->kinetics.prefactor);
	CHECK(made_with->kinetics.activation == listed->kinetics.activation);
	CHECK(made_with->kinetics.nucleation == listed->kinetics.nucleation);
	CHECK(made_with->kinetics.nucleation_order == listed->kinetics.nucleation_order);
	CHECK(made_with->kinetics.dissolves_by_transport);
	CHECK(set->species[static_cast<size_t>(made_with->kinetics.in.index)].id == "a_nitrate");
}

TEST_CASE("salt family: a molality that cannot be is refused with its reason (Stage 563)") {
	const struct {
		const char *why;
		json dissolves;
	} refused[] = {
		{ "at one temperature", { { "molality", 3.8 } } },
		{ "at one temperature", { { "molality", json::array() } } },
		{ "[C, mol/kg] pairs", { { "molality", points({ { 25, 3.8 }, { 20, 3.1 } }) } } },
		{ "[C, mol/kg] pairs", { { "molality", points({ { 25, 0.0 } }) } } },
		{ "above nought", { { "molality", points({ { 0, 0.5 }, { 25, 3.8 }, { 50, 30.0 } }) } } }, // (no crystal's entropy is so low)
	};
	for (const auto &c : refused) {
		std::string why;
		CHECK(chemdata::load_tables(with({ { "species.json", more(soluble("a_nitrate", "KNO3", 2.11, c.dissolves)) } }), why) == nullptr);
		CHECK_MESSAGE(why.find(c.why) != std::string::npos, why);
	}
}

// (Stage 563) formic acid and what it leaves, as a pack would bring them (round values: what the reader makes is tested)
json formic_acid() {
	return { { "id", "formic_acid_aq" }, { "formula", "CH2O2" }, { "phase", "aq" }, { "volume_cm3", 34.7 }, { "thermo", { { "hf_kj", -425.4 }, { "cp", 99.0 }, { "s0", 163.0 } } } };
}
json formate() {
	return { { "id", "formate_ion" }, { "formula", "CHO2-1" }, { "phase", "aq" }, { "from_acid", { { "acid", "formic_acid_aq" }, { "log_k", -3.75 }, { "kj", -0.1 } } } };
}

TEST_CASE("acid family: a pack's acid by its constant gives up its proton at it, and its thermochemistry follows (Stage 563)") {
	const auto set = made({ { "species.json", [](json &j) {
		j.at("species").push_back(formate()); // (before its acid: the order is no matter)
		j.at("species").push_back(formic_acid());
	} } });
	const chemdata::ReactionRow *r = change_of(*set, "formic_acid_ionization");
	REQUIRE(r != nullptr);
	CHECK(r->family);
	CHECK(r->kinetics.law == chem::Kinetics::Law::Equilibrium);
	CHECK(r->terms.size() == 3);
	CHECK(std::abs(-log_k(*set, *r) - -3.75) < 1e-9);
	double heat = 0.0;
	for (const chem::Term &t : r->terms) {
		heat += t.nu * set->species[static_cast<size_t>(t.species.index)].hf;
	}
	CHECK(std::abs(heat - -100.0) < 1e-6);
	const chemdata::SpeciesRow *left = row_of(*set, "formate_ion");
	REQUIRE(left != nullptr);
	CHECK(estimated(*left, "cp", "sum_of_parts"));
	CHECK(estimated(*left, "volume_cm3", "sum_of_parts"));
	CHECK(std::abs(left->molar_volume * 1e6 - 34.7) < 1e-9);
	CHECK(left->basis.size() == 2); // (its acid, less a proton)
}

TEST_CASE("acid family: a metal's ion takes a water in, and a listed reaction stands in place of the family's (Stage 563)") {
	const auto set = made({ { "reactions.json", [](json &j) {
		j.at("reactions").push_back({ { "id", "zinc_makes_acid" }, { "explain", "Listed." }, { "notice", { { "level", "detail" }, { "says", "zinc makes acid" } } },
				{ "equation", "Zn+2(aq) + H2O(l) -> ZnOH+1(aq) + H+1(aq)" }, { "kinetics", { { "law", "equilibrium" } } } });
	} } });
	const chemdata::ReactionRow *nickel = change_of(*set, "nickel_hydrolysis");
	REQUIRE(nickel != nullptr);
	CHECK(nickel->terms.size() == 4);
	CHECK(std::abs(-log_k(*set, *nickel) - -9.897) < 1e-9);
	CHECK(nickel->notice_says == "nickel ions give up hydrogen ions to the water");
	CHECK(change_of(*set, "zinc_makes_acid") != nullptr);
	CHECK(change_of(*set, "zinc_hydrolysis") == nullptr);
}

TEST_CASE("acid family: a \"from_acid\" that cannot be is refused with its reason (Stage 563)") {
	const auto changed = [](const Change &change) {
		json row = formate();
		change(row);
		return row;
	};
	const struct {
		const char *why;
		json row;
	} refused[] = {
		{ "no thermo and no basis", changed([](json &r) { r["thermo"] = { { "hf_kj", -425 }, { "cp", 10 }, { "s0", 90 } }; }) },
		{ "gives acid", changed([](json &r) { r["from_acid"].erase("kj"); }) },
		{ "no number of its", changed([](json &r) { r["from_acid"]["strength"] = 1; }) },
		{ "is no dissolved species that", changed([](json &r) { r["from_acid"]["acid"] = "acetic_acid_aq"; }) },
		{ "is no dissolved species that", changed([](json &r) { r["from_acid"]["acid"] = "nothing_aq"; }) },
	};
	for (const auto &c : refused) {
		std::string why;
		CHECK(chemdata::load_tables(with({ { "species.json", [&](json &j) {
			j.at("species").push_back(formic_acid());
			j.at("species").push_back(c.row);
		} } }), why) == nullptr);
		CHECK_MESSAGE(why.find(c.why) != std::string::npos, why);
	}
	// an acid that is what this leaves, and this what it leaves: neither has a thermochemistry to begin from
	std::string why;
	CHECK(chemdata::load_tables(with({ { "species.json", [&](json &j) {
		json loop = formic_acid();
		loop.erase("thermo");
		loop["from_acid"] = { { "acid", "formic_next_ion" }, { "log_k", 1.0 }, { "kj", 0.0 } };
		j.at("species").push_back(loop);
		j.at("species").push_back({ { "id", "formic_next_ion" }, { "formula", "CH3O2+1" }, { "phase", "aq" }, { "from_acid", { { "acid", "formic_last_ion" }, { "log_k", 1.0 }, { "kj", 0.0 } } } });
		j.at("species").push_back({ { "id", "formic_last_ion" }, { "formula", "CH4O2+2" }, { "phase", "aq" }, { "volume_cm3", 1.0 } });
	} } }), why) == nullptr);
	CHECK_MESSAGE(why.find("has no thermo of its own") != std::string::npos, why);
}
