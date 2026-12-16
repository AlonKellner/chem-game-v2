// The general laws' estimators (GAME_SPEC §4.1 "Estimators"; Stage 519, docs/TDD_519_ESTIMATORS.md): each law held to
// its source's own example, each method's hold-out honest (a value it is scored on is never one it read), and what a
// set lacks found and filled.
#include "chemdata/estimate.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace {

using chemdata::Estimators;
using chemdata::Kept;
using chemdata::Quantity;
using nlohmann::json;

// the data's files, one of them changed
chemdata::Files with(const std::string &name, const std::function<void(json &)> &change) {
	const chemdata::Files disk = chemdata::directory(std::string(CHEM_REPO_ROOT) + "/data");
	std::string text;
	REQUIRE(disk.read(name, text));
	json j = json::parse(text);
	change(j);
	text = j.dump();
	chemdata::Files files = disk;
	files.read = [disk, name, text](std::string_view asked, std::string &out) {
		if (asked == name) {
			out = text;
			return true;
		}
		return disk.read(asked, out);
	};
	return files;
}

std::shared_ptr<const Estimators> made(const chemdata::Files &files, std::string &why) {
	std::string text;
	REQUIRE(files.read("sources.json", text));
	const auto sources = chemdata::read_sources(text, chemdata::OFFICIAL, why);
	REQUIRE_MESSAGE(sources != nullptr, why);
	const auto set = chemdata::load_tables(files, why);
	if (set == nullptr) { // (Stage 532: a set is made by the same file's laws, and refused with their reason)
		return nullptr;
	}
	return Estimators::make(files, set, sources, why);
}
std::shared_ptr<const Estimators> made(const chemdata::Files &files) {
	std::string why;
	const auto e = made(files, why);
	REQUIRE_MESSAGE(e != nullptr, why);
	return e;
}
const Estimators &data() {
	static const std::shared_ptr<const Estimators> e = made(chemdata::directory(std::string(CHEM_REPO_ROOT) + "/data"));
	return *e;
}

int named(const Estimators &e, const std::string &id) {
	for (size_t s = 0; s < e.set().species.size(); ++s) {
		if (e.set().species[s].id == id) {
			return static_cast<int>(s);
		}
	}
	FAIL("no species " << id);
	return -1;
}
json &row_of(json &species, const std::string &id) {
	for (json &s : species.at("species")) {
		if (s.at("id") == id) {
			return s;
		}
	}
	FAIL("no species " << id);
	return species;
}

bool near(double v, double expected, double margin) {
	return std::abs(v - expected) <= margin;
}

std::string made_of(const Estimators &e, const std::string &id) {
	const auto &c = e.constitution(named(e, id));
	if (!c) {
		return "none";
	}
	std::map<std::string, int> ions;
	for (const auto &[ion, n] : c->ions) {
		ions[e.set().ions[static_cast<size_t>(ion)].name] = n;
	}
	std::string out;
	for (const auto &[name, n] : ions) {
		out += std::to_string(n) + " " + name + ", ";
	}
	return out + std::to_string(c->waters) + " H2O";
}

std::string groups_of(const char *smiles) {
	chemdata::Molecule m;
	std::string why;
	REQUIRE_MESSAGE(chemdata::parse_smiles(smiles, m, why), why);
	const auto groups = chemdata::joback_groups(m);
	if (!groups) {
		return "none";
	}
	std::string out;
	for (const auto &[name, n] : *groups) {
		out += (out.empty() ? "" : ", ") + std::to_string(n) + " " + name;
	}
	return out;
}

} // namespace

TEST_CASE("estimate: each law gives its source's own example (Stage 519)") {
	const Estimators &e = data();
	// Glasser and Jenkins 2016, p. 21233 (d), (e): K2SnCl6, 0.2514 nm3 a formula unit
	CHECK(near(e.volume_entropy(0.2514, false), 356.9, 0.05));
	CHECK(near(e.volume_heat_capacity(0.2514), 331.6, 0.05));
	// their Table 3's differences, on the pentahydrate's dry salt: five waters'
	const int dry = named(e, "copper_sulfate"), wet = named(e, "copper_sulfate_pentahydrate");
	CHECK(e.parent(wet) == dry);
	CHECK(near(*e.by(*e.method("hydrate_enthalpy"), wet) - *e.given(Quantity::SolidEnthalpy, dry), -5 * 298.6, 1e-9));
	CHECK(near(*e.by(*e.method("hydrate_entropy"), wet) - *e.given(Quantity::SolidEntropy, dry), 5 * 40.9, 1e-9));
	CHECK(near(*e.by(*e.method("hydrate_heat_capacity"), wet) - *e.given(Quantity::SolidHeatCapacity, dry), 5 * 42.8, 1e-9));
	// Felder and Rousseau's Table B.10: slaked lime, 26 + 2 x 17 + 2 x 9.6
	CHECK(near(*e.by(*e.method("kopp"), named(e, "calcium_hydroxide")), 79.2, 1e-9));
	// the 18 cubic angstrom rule: chlorothiazide's 17 atoms but hydrogen, 306 cubic angstroms
	std::string text;
	REQUIRE(chemdata::directory(std::string(CHEM_REPO_ROOT) + "/data").read("estimators.json", text));
	CHECK(near(json::parse(text).at("ion_volumes").at("atom_nm3").get<double>() * 17 * 1000, 306.0, 1e-9));
	// Fuller's: Dutta 2009, Appendix A.1 (carbon dioxide and nitrogen at 305 K and 27.6 bar, 0.0062 cm2/s); Langenberg et
	// al. 2020, Table 3 (methane in air at 273.15 K and 101325 Pa, 0.180 cm2/s)
	CHECK(near(e.fuller(26.9, 44.01, 18.5, 28.01, 305.0, 27.6), 0.0062, 0.00005));
	CHECK(near(e.fuller(25.14, 16.043, 19.7, 28.96, 273.15, 1.01325), 0.180, 0.0005));
	// Joback and Reid's: acetone, as the method's page works it
	const std::map<std::string, int> acetone{ { "CH3", 2 }, { "CO", 1 } };
	CHECK(near(e.joback_enthalpy(acetone), -217.83, 1e-6));
	CHECK(near(e.joback_gibbs(acetone), -154.54, 1e-6));
	CHECK(near(e.joback_heat_capacity(acetone, 300.0), 75.3264, 0.005));
	CHECK(near(e.joback_passes(Quantity::BoilingPoint, acetone), 322.11, 1e-6)); // (Stage 532)
	CHECK(near(e.joback_passes(Quantity::Vaporization, acetone), 29.018, 1e-6));
	CHECK(near(e.joback_passes(Quantity::MeltingPoint, acetone), 173.5, 1e-6));
	CHECK(near(e.joback_passes(Quantity::Fusion, acetone), 5.125, 1e-6));
}

TEST_CASE("estimate: a molecule's groups are Joback and Reid's, and none where an atom of it is in none of theirs (Stage 519)") {
	CHECK(groups_of("CCO") == "1 CH2, 1 CH3, 1 OH");
	CHECK(groups_of("CC(C)=O") == "2 CH3, 1 CO");
	CHECK(groups_of("C1CCCCC1") == "6 ring CH2");
	CHECK(groups_of("CC(=O)O") == "1 CH3, 1 COOH");
	CHECK(groups_of("CC(=O)OCC") == "1 CH2, 2 CH3, 1 COO");
	CHECK(groups_of("Oc1ccccc1") == "1 phenol OH, 1 ring =C, 5 ring =CH");
	CHECK(groups_of("OC1=CC=CC=C1") == "1 OH, 1 ring =C, 5 ring =CH"); // written with its double bonds, the ring is not known aromatic
	CHECK(groups_of("O=Cc1ccccc1") == "1 CHO, 1 ring =C, 5 ring =CH");
	CHECK(groups_of("C=C(C)Cl") == "1 =C, 1 =CH2, 1 CH3, 1 Cl");
	CHECK(groups_of("COC(C)(C)C") == "1 C, 4 CH3, 1 O");
	CHECK(groups_of("NCC") == "1 CH2, 1 CH3, 1 NH2");
	for (const char *other : { "C", "O", "O=C=O", "C#N", "CC(=O)[O-]", "C1CCOC1", "O=C1CCCCC1", "CS", "[Na+].[Cl-]" }) {
		INFO(other);
		CHECK(groups_of(other) == "none");
	}
}

TEST_CASE("estimate: a salt is the fewest ions whose formulas stand in its own, and its waters (Stage 519)") {
	const Estimators &e = data();
	CHECK(made_of(e, "sodium_chloride") == "1 Cl-1, 1 Na+1, 0 H2O");
	CHECK(made_of(e, "malachite") == "1 CO3-2, 2 Cu+2, 2 OH-1, 0 H2O"); // never a hydroxo complex's
	CHECK(made_of(e, "sodium_bicarbonate") == "1 HCO3-1, 1 Na+1, 0 H2O"); // not a proton and a carbonate
	CHECK(made_of(e, "potassium_alum") == "1 Al+3, 1 K+1, 2 SO4-2, 12 H2O");
	CHECK(made_of(e, "gypsum") == "1 Ca+2, 1 SO4-2, 2 H2O");
	CHECK(made_of(e, "tetraamminecopper_sulfate") == "1 Cu(NH3)4+2, 1 SO4-2, 1 H2O");
	CHECK(made_of(e, "iron_iii_hydroxide") == "1 Fe+3, 3 OH-1, 0 H2O");
	for (const char *other : { "copper", "copper_oxide", "magnesium_oxide", "iodine", "ice", "magnesium_nitride", "graphite" }) {
		INFO(other);
		CHECK(made_of(e, other) == "none");
	}
	CHECK(e.parent(named(e, "alum_trihydrate")) == named(e, "burnt_alum"));
	CHECK(e.parent(named(e, "gypsum")) == -1); // no anhydrite in the table
}

TEST_CASE("estimate: a hold-out is honest: a species' own values moved, what is estimated without them stays, bit for bit (Stage 519)") {
	const Estimators &e = data();
	struct Own {
		const char *id;
		std::vector<std::pair<const char *, Quantity>> keys; // a "/" splits thermo's
	};
	const std::vector<Own> owns{
		{ "potassium_sulfate", { { "density", Quantity::SolidDensity }, { "hf_kj", Quantity::SolidEnthalpy }, { "s0", Quantity::SolidEntropy }, { "cp", Quantity::SolidHeatCapacity } } },
		{ "copper_sulfate_trihydrate", { { "density", Quantity::SolidDensity }, { "hf_kj", Quantity::SolidEnthalpy }, { "s0", Quantity::SolidEntropy }, { "cp", Quantity::SolidHeatCapacity } } },
		{ "acetone_vapour", { { "hf_kj", Quantity::GasEnthalpy }, { "s0", Quantity::GasEntropy }, { "cp", Quantity::GasHeatCapacity } } },
	};
	for (const Own &own : owns) {
		INFO(own.id);
		const int species = named(e, own.id);
		const auto all = made(with("species.json", [&](json &j) {
			for (const auto &[key, q] : own.keys) {
				json &at = std::string(key) == "density" ? row_of(j, own.id) : row_of(j, own.id).at("thermo");
				at[key] = at.at(key).get<double>() * 1.25;
			}
		}));
		int cold = 0;
		for (const auto &[key, q] : own.keys) {
			const std::string name = key;
			INFO(name);
			const auto one = made(with("species.json", [&](json &j) {
				json &at = name == "density" ? row_of(j, own.id) : row_of(j, own.id).at("thermo");
				at[name] = at.at(name).get<double>() * 1.25;
			}));
			CHECK(*one->given(q, species) != *e.given(q, species)); // it did move
			for (const chemdata::Method &m : e.methods()) {
				if (m.quantity != q || !e.by(m, species)) {
					continue;
				}
				INFO(m.id);
				CHECK(*one->by(*one->method(m.id), species, Kept::Value) == *e.by(m, species, Kept::Value));
				CHECK(*all->by(*all->method(m.id), species, Kept::Row) == *e.by(m, species, Kept::Row));
				++cold;
			}
		}
		CHECK(cold >= 3);
	}
	// and an ion's diffusion
	const auto moved = made(with("solutions.json", [](json &j) { j.at("diffusion")["K+1"] = 3e-9; }));
	const int potassium = named(e, "potassium_ion"), sodium = named(e, "sodium_ion");
	const chemdata::Method &m = *e.method("charge_diffusion");
	CHECK(*moved->by(*moved->method(m.id), potassium) == *e.by(m, potassium));
	CHECK(*moved->by(*moved->method(m.id), sodium) != *e.by(m, sodium)); // another's is learned from
}

TEST_CASE("estimate: a method is scored on what is measured or calibrated alone, and learns from nothing else (Stage 519)") {
	const Estimators &e = data();
	const auto scored = [&](const char *method, const char *id) {
		const auto &rows = e.score(*e.method(method)).rows;
		const int species = named(e, id);
		return std::any_of(rows.begin(), rows.end(), [&](const chemdata::HeldOut &r) { return r.species == species; });
	};
	CHECK(scored("kopp", "copper_hydroxide"));
	CHECK_FALSE(scored("kopp", "iron_iii_hydroxide")); // itself a Kopp sum: held to it, the rule would look better than it is
	CHECK_FALSE(scored("kopp", "brochantite"));
	CHECK_FALSE(scored("kopp", "copper")); // an element, no compound
	CHECK(scored("parts_heat_capacity", "bicarbonate_ion"));
	CHECK_FALSE(scored("parts_heat_capacity", "copper_ammine_2"));
	CHECK(scored("charge_diffusion", "calcium_ion"));
	CHECK_FALSE(scored("charge_diffusion", "iron_hydroxo_ion")); // its aquo ion's
	// an estimate moved moves no other's
	const auto moved = made(with("species.json", [](json &j) { row_of(j, "alum_trihydrate")["density"] = 3.5; }));
	const int other = named(e, "potassium_alum");
	CHECK(*moved->by(*moved->method("ion_volumes"), other) == *e.by(*e.method("ion_volumes"), other));
	for (const chemdata::Method &m : e.methods()) {
		INFO(m.id);
		CHECK(e.score(m).rows.size() >= 4);
	}
}

TEST_CASE("estimate: what a set lacks is found, and filled by the first method that applies with its hold-out's error (Stage 519)") {
	// two salts with nothing known: strontium sulfate, its row's values taken from it (Stage 539), and burnt alum with six waters
	const auto e = made(with("species.json", [](json &j) {
		for (json &row : j.at("species")) {
			if (row.at("id") == "strontium_sulfate") {
				row = { { "id", "strontium_sulfate" }, { "formula", "SrSO4" }, { "phase", "s" } };
			}
		}
		j.at("species").push_back({ { "id", "alum_hexahydrate" }, { "formula", "KAl(SO4)2.6H2O" }, { "phase", "s" } });
	}));
	const auto missing = e->missing();
	const auto lacks = [&](const char *id, Quantity q) {
		return std::find(missing.begin(), missing.end(), std::pair<int, Quantity>(named(*e, id), q)) != missing.end();
	};
	const int salt = named(*e, "strontium_sulfate"), hydrate = named(*e, "alum_hexahydrate");
	CHECK(made_of(*e, "strontium_sulfate") == "1 SO4-2, 1 Sr+2, 0 H2O");
	CHECK(e->parent(hydrate) == named(*e, "burnt_alum"));
	const auto by = [&](Quantity q, int species, const char *method) {
		const auto v = e->best(q, species);
		REQUIRE(v);
		CHECK(v->by->id == method);
		CHECK(v->error == e->score(*v->by).rms);
		return v->value;
	};
	for (const Quantity q : { Quantity::SolidDensity, Quantity::SolidEnthalpy, Quantity::SolidEntropy, Quantity::SolidHeatCapacity }) {
		INFO(chemdata::info_of(q).id);
		CHECK(lacks("strontium_sulfate", q));
		CHECK(lacks("alum_hexahydrate", q));
		CHECK_FALSE(lacks("barium_sulfate", q));
	}
	// between calcium's salt and barium's, and between burnt alum's and alum's, as they must be
	const double density = by(Quantity::SolidDensity, salt, "ion_volumes");
	MESSAGE("strontium sulfate: " << density << " g/cm3, " << by(Quantity::SolidEnthalpy, salt, "ion_enthalpies") << " kJ/mol");
	CHECK(density > 2.3);
	CHECK(density < *e->given(Quantity::SolidDensity, named(*e, "barium_sulfate")));
	// and within 15 % of what its crystal measures, its row's
	CHECK(std::abs(density / data().set().species[static_cast<size_t>(named(data(), "strontium_sulfate"))].density - 1.0) < 0.15);
	by(Quantity::SolidEntropy, salt, "volume_entropy");
	by(Quantity::SolidHeatCapacity, salt, "kopp");
	const double wet = by(Quantity::SolidDensity, hydrate, "hydrate_density");
	CHECK(wet < *e->given(Quantity::SolidDensity, named(*e, "burnt_alum")));
	CHECK(wet > *e->given(Quantity::SolidDensity, named(*e, "potassium_alum")));
	by(Quantity::SolidEnthalpy, hydrate, "hydrate_enthalpy");
}

TEST_CASE("estimate: a file that is no estimators' is refused with its reason (Stage 519)") {
	const std::vector<std::pair<std::string, std::function<void(json &)>>> bad{
		{ "format", [](json &j) { j["format"] = "chem-estimators/9"; } },
		{ "hydrate has no number \"s0\"", [](json &j) { j["hydrate"].erase("s0"); } },
		{ "kopp/Si is not a number", [](json &j) { j["kopp"]["Si"] = "sixteen"; } },
		{ "a ridge is not positive", [](json &j) { j["ion_volumes"]["ridge"] = 0; } },
		{ "joback/groups/CH3/cp is not four numbers", [](json &j) { j["joback"]["groups"]["CH3"]["cp"] = json::array({ 1, 2, 3 }); } },
	};
	for (const auto &[says, change] : bad) {
		std::string why;
		CHECK(made(with("estimators.json", change), why) == nullptr);
		INFO(why);
		CHECK(why.find(says) != std::string::npos);
		CHECK(why.find("estimators.json") != std::string::npos);
	}
}
