// Stage 1622: the named mixtures (GAME_SPEC §13.27, docs/roadmap/COMPENDIUM_VIEWS.md stage C, docs/TDD_1622_MIXTURES_DATA.md): data/mixtures.json
// read against the table, each row at its source's own conditions (dry air's fractions; the named brine and limewater makeable by the model), the
// id space one over species and mixtures, a row with no source or a component the table lacks refused, the recognizer of each kind on a vessel's
// contents, and CV2 with its self-test.
#include "chem/builtin_ids.hpp"
#include "chem/species.hpp"
#include "lab/conditions.hpp"
#include "lab/lab.hpp"
#include "lab/mixtures.hpp"
#include "lab/mixtures_data.hpp"
#include "lab/tables.hpp"
#include "../tables.hpp"
#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

#include <cmath>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace {

namespace mx = lab::mixtures;
using nlohmann::json;

const mx::Mixture &row(const char *id) {
	const mx::Mixture *m = mx::find(id);
	REQUIRE_MESSAGE(m != nullptr, id);
	return *m;
}

// what a vessel holds of a species, as its view lists it: AMOUNT mol of it, its grams by the table's molar mass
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

// a solution of SOLUTE's ions (as the lab holds a salt in water): GRAMS of water and MOL of the salt, a cation and an anion with their counts
std::vector<lab::SubstanceView> salt_water(double water_g, double mol, const char *cation, int cations, const char *anion, int anions) {
	return { held("water", 'l', water_g / 18.015), held(cation, 'a', mol * cations), held(anion, 'a', mol * anions) };
}

// the air of an opened lab's room as its view lists it (LabView::air_mol: species id to mol), written as a vessel's contents of gas: ROOM, text added to the room's keys
std::vector<lab::SubstanceView> room_air(const std::string &room) {
	const std::string text = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000, "humidity_pct": 0)" + room +
			R"(}, "items": [{"id": "dish", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [8, 7], "contents": {"water": {"g": 50}}}]})";
	std::string why;
	auto l = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	std::vector<lab::SubstanceView> out;
	for (const auto &[species, mol] : l->view().air_mol) {
		out.push_back(held(species.c_str(), 'g', mol));
	}
	return out;
}

// a row's JSON as the file has it, to be corrupted
json file() {
	return json::parse(lab::mixtures_data::MIXTURES_JSON);
}

// the ids of data/references.json's works
const std::set<std::string> &works() {
	static const std::set<std::string> ids = [] {
		std::ifstream in(std::filesystem::path(CHEM_REPO_ROOT) / "data" / "references.json");
		std::ostringstream text;
		text << in.rdbuf();
		std::set<std::string> out;
		const json file = json::parse(text.str()); // (kept: a range over a temporary's member dangles)
		for (const json &r : file.at("references")) {
			out.insert(r.at("id").get<std::string>());
		}
		return out;
	}();
	return ids;
}

std::string refused(const json &f, std::string &why) {
	why.clear();
	CHECK_FALSE(mx::read(f.dump(), lab::builtin_table(), why, &works()).has_value());
	return why;
}

} // namespace

TEST_CASE("mixtures: the file's rows are read against the table, each with a source, two or more components of the table and an id of its own (Stage 1622)") {
	const chem::SpeciesTable &table = lab::builtin_table();
	const std::vector<mx::Mixture> &rows = mx::all();
	REQUIRE(rows.size() == 3);
	std::set<std::string> ids;
	for (const mx::Mixture &m : rows) {
		CAPTURE(m.id);
		CHECK(ids.insert(m.id).second);
		CHECK_FALSE(table.has(table.find(m.id))); // one id space over species and mixtures
		CHECK_FALSE(m.source.empty());
		CHECK(m.components.size() >= 2);
		for (const mx::Component &c : m.components) {
			CHECK(table.has(table.find(c.species)));
		}
		CHECK(mx::links(m).size() == m.components.size());
		CHECK_FALSE(m.rule.empty());
	}
	CHECK(row("air").kind == "gas");
	CHECK(row("brine").kind == "solution");
	CHECK(row("limewater").kind == "solution");
	CHECK(mx::links(row("brine")) == std::vector<std::string>{ "water", "sodium_chloride" });
	CHECK(mx::find("steel") == nullptr); // alloys wait for the kernel
	CHECK(mx::check_CV2(table, rows).empty());
}

TEST_CASE("measured: dry air's fractions are the CIPM-2007's Table 1 (Picard et al. 2008), summing with the constituents left out to its own total within its rounding (Stage 1622)") {
	// Metrologia 45, 149 (2008), Table 1 (and its text: the fractions sum to 1 - 2.9e-6): N2 0.780 848, O2 0.209 390, Ar 0.009 332, CO2 0.000 40,
	// Ne 18.2e-6, He 5.2e-6, CH4 1.5e-6, Kr 1.1e-6, H2 0.5e-6, N2O 0.3e-6, CO 0.2e-6, Xe 0.1e-6
	const mx::Proportions &p = row("air").proportions;
	REQUIRE(p.fractions.size() == 3);
	CHECK(p.fractions[0].species == "nitrogen");
	CHECK(p.fractions[0].x == doctest::Approx(0.780848).epsilon(1e-9));
	CHECK(p.fractions[1].species == "oxygen");
	CHECK(p.fractions[1].x == doctest::Approx(0.209390).epsilon(1e-9));
	CHECK(p.fractions[2].species == "carbon_dioxide");
	CHECK(p.fractions[2].x == doctest::Approx(0.000400).epsilon(1e-9));
	double sum = 0.0;
	for (const mx::Fraction &f : p.fractions) {
		sum += f.x;
	}
	double argon = 0.0;
	for (const mx::Omitted &o : p.omitted) {
		sum += o.x;
		argon += o.constituent == "argon" ? o.x : 0.0;
	}
	CHECK(argon == doctest::Approx(0.009332).epsilon(1e-9)); // not a species of the table: left out, said
	CHECK_FALSE(lab::builtin_table().has(lab::builtin_table().find("argon")));
	CHECK(p.total == doctest::Approx(1.0 - 2.9e-6).epsilon(1e-12)); // the source's own sum
	// the rows are each given to 1e-6 (the minor ones to 1e-7): their sum is the source's within the rounding of twelve of them
	CHECK(std::fabs(sum - p.total) < 12 * 0.5e-6);
	CHECK(std::fabs(sum - p.total) < 1e-6); // and in fact within one millionth
}

TEST_CASE("measured: the model makes the named brine and limewater at 25 C: salt dissolves well past USGS's 35,000 ppm, calcium hydroxide saturates at NIST's 0.0203 mol/kg within its range (Stage 1622)") {
	using namespace chem;
	namespace id = chem::builtin;
	const double kelvin = 298.15;
	const auto cell = [&](std::initializer_list<std::pair<SpeciesId, double>> put) {
		bool ok = false;
		CellState state{ std::vector<int64_t>(static_cast<size_t>(builtin_species().species_count()), 0), 0, std::vector<int64_t>(static_cast<size_t>(builtin_species().species_count()), 0) };
		testing::put_amount(builtin_species(), state, id::water, amount_from_mol(1.0 / 0.018015, ok).quanta);
		REQUIRE(ok);
		for (const auto &[s, mol] : put) {
			testing::put_amount(builtin_species(), state, s, amount_from_mol(std::round(mol * 1e12) / 1e12, ok).quanta);
			REQUIRE(ok);
		}
		return state;
	};
	// brine: the crystal's saturation index (nought at saturation, negative where it dissolves) in a kilogram of water with M mol of the salt
	const auto index = [&](double m) {
		const CellState s = testing::settled(cell({ { id::sodium_chloride_aq, m } }), kelvin);
		bool defined = false;
		const double a = affinity(builtin_species(), s, builtin_reactions()[id::reaction::sodium_chloride_crystallization].terms(), kelvin, defined);
		REQUIRE(defined);
		return a / (GAS_CONSTANT * kelvin * std::log(10.0));
	};
	const mx::Mixture &brine = row("brine");
	const double molar = 58.4428; // g/mol, NaCl
	const double w_min = *brine.proportions.min;
	const double m_min = 1000.0 * w_min / (molar * (1.0 - w_min)); // mol per kg of water at the row's lower end
	const double at_min = index(m_min), at_sds47 = index(6.157);
	MESSAGE("brine at " << w_min << " by mass (" << m_min << " mol/kg): saturation index " << at_min << "; at IUPAC-NIST SDS 47's saturation, 6.157 mol/kg: " << at_sds47);
	CHECK(at_min < -1.0); // well under saturated: the model keeps it a solution
	CHECK(std::fabs(at_sds47) < 0.05); // and saturates it where the evaluators put it (Stage 64's gate), far above the row's lower end
	// limewater: calcium hydroxide lying in water at 25 C settles to its solubility (Stage 76's gate holds its pH to SRM 2193b)
	const CellState lime = testing::settled(cell({ { id::calcium_hydroxide, 0.1 } }), kelvin);
	const double kg = testing::formula_mol(builtin_species(), lime, id::water) * 0.018015;
	const double m_ca = testing::formula_mol(builtin_species(), lime, id::calcium_ion) / kg;
	const mx::Mixture &limewater = row("limewater");
	MESSAGE("limewater in the model: " << m_ca << " mol/kg of calcium, NIST SRM 2193b's certificate 0.0203, the row's lower end " << *limewater.proportions.min);
	CHECK(m_ca >= *limewater.proportions.min);
	CHECK(std::fabs(m_ca - 0.0203) < 0.05 * 0.0203);
	CHECK(testing::formula_mol(builtin_species(), lime, id::calcium_hydroxide) > 0.05); // the lime lies: saturated
}

TEST_CASE("measured: the rows' numbers are the sources' and the choices stated, pinned (Stage 1622)") {
	// brine: USGS's 35,000 ppm by weight (the Water Science School's reading; the mg/L page's is about 0.034), sodium chloride, no upper end
	const mx::Proportions &b = row("brine").proportions;
	CHECK(b.solute == "sodium_chloride");
	CHECK(b.basis == "mass_fraction");
	REQUIRE(b.min.has_value());
	CHECK(*b.min == doctest::Approx(0.035).epsilon(1e-12));
	CHECK_FALSE(b.max.has_value());
	// limewater: nine tenths (a choice) of NIST SRM 2193b's 0.0203 mol/kg, calcium hydroxide, no upper end
	const mx::Proportions &l = row("limewater").proportions;
	CHECK(l.solute == "calcium_hydroxide");
	CHECK(l.basis == "molality");
	REQUIRE(l.min.has_value());
	CHECK(*l.min == doctest::Approx(0.9 * 0.0203).epsilon(1e-3));
	CHECK(*l.min == doctest::Approx(0.01827).epsilon(1e-12));
	CHECK_FALSE(l.max.has_value());
	// the stated choices: each share's relative tolerance, the foreign share
	const mx::Proportions &a = row("air").proportions;
	REQUIRE(a.fractions.size() == 3);
	CHECK(a.fractions[0].tolerance == doctest::Approx(0.01).epsilon(1e-12));
	CHECK(a.fractions[1].tolerance == doctest::Approx(0.03).epsilon(1e-12));
	CHECK(a.fractions[2].tolerance == doctest::Approx(0.5).epsilon(1e-12));
	for (const char *id : { "air", "brine", "limewater" }) {
		CHECK(row(id).proportions.foreign == doctest::Approx(0.01).epsilon(1e-12));
	}
	// (the mg/L page's reading, 35 g in about 1.02 kg of a 3.4 % salt water, is about 0.034: the row takes the by-weight page's 0.035; no test of two constants)
	// every work a row names is one of data/references.json's
	for (const mx::Mixture &m : mx::all()) {
		for (const std::string &w : m.source) {
			CHECK_MESSAGE(works().count(w) == 1, m.id << " names " << w);
		}
	}
	CHECK(mx::check_CV2(lab::builtin_table(), mx::all(), &works()).empty());
}

TEST_CASE("mixtures: a row with no source, one component, a component the table lacks, a species' id, a repeated id or a kind with no recognizer is refused, never filled in (Stage 1622)") {
	const chem::SpeciesTable &table = lab::builtin_table();
	std::string why;
	CHECK(mx::read(lab::mixtures_data::MIXTURES_JSON, table, why, &works()).has_value());
	json f = file();
	f["mixtures"][1]["source"] = json::array();
	CHECK(refused(f, why).find("CV2: brine has no source") != std::string::npos);
	f = file();
	f["mixtures"][1].erase("source");
	CHECK(refused(f, why).find("CV2: brine has no source") != std::string::npos);
	f = file();
	f["mixtures"][1]["components"] = json::array({ f["mixtures"][1]["components"][0] });
	CHECK(refused(f, why).find("CV2: brine has 1 component") != std::string::npos);
	f = file();
	f["mixtures"][1]["components"][1]["species"] = "argon";
	CHECK(refused(f, why).find("CV2: brine has the component argon, which the table lacks") != std::string::npos);
	f = file();
	f["mixtures"][1]["id"] = "sodium_chloride";
	CHECK(refused(f, why).find("CV2: sodium_chloride is a species' id") != std::string::npos);
	f = file();
	f["mixtures"][1]["id"] = "air";
	CHECK(refused(f, why).find("CV2: air is the id of two mixtures") != std::string::npos);
	f = file();
	f["mixtures"][1]["kind"] = "alloy";
	CHECK(refused(f, why).find("no kind \"alloy\"") != std::string::npos);
	f = file();
	f["mixtures"][1]["proportions"]["solute"] = "water";
	CHECK(refused(f, why).find("a solution's proportions name a solute") != std::string::npos);
	f = file();
	f["mixtures"][0]["proportions"].erase("fractions");
	CHECK(refused(f, why).find("a gas's proportions") != std::string::npos);
	f = file();
	f["format"] = "chem-mixtures/2";
	CHECK(refused(f, why).find("chem-mixtures/1") != std::string::npos);
	f = file();
	f["mixtures"][2].erase("rule");
	CHECK(refused(f, why).find("a row cannot be read") != std::string::npos);
	// (the review's) a gas giving one component's fraction twice and another's not at all
	f = file();
	f["mixtures"][0]["proportions"]["fractions"][1]["species"] = "nitrogen";
	CHECK(refused(f, why).find("each of its components' fraction once") != std::string::npos);
	// an ignored gas the table lacks, a source no work of references.json
	f = file();
	f["mixtures"][0]["proportions"]["ignore"] = json::array({ "unobtainium" });
	CHECK(refused(f, why).find("it ignores unobtainium, which the table lacks") != std::string::npos);
	f = file();
	f["mixtures"][1]["source"] = json::array({ "nobody1999nothing" });
	CHECK(refused(f, why).find("has the source nobody1999nothing, which data/references.json lacks") != std::string::npos);
	// a solute with no dissolved form, a lower end above the upper
	f = file();
	f["mixtures"][1]["components"][1]["species"] = "iron";
	f["mixtures"][1]["proportions"]["solute"] = "iron";
	CHECK(refused(f, why).find("its solute iron has no dissolved form") != std::string::npos);
	f = file();
	f["mixtures"][1]["proportions"]["max"] = 0.01;
	CHECK(refused(f, why).find("lower end") != std::string::npos);
	// a share with no tolerance, a row with no `foreign`
	f = file();
	f["mixtures"][0]["proportions"]["fractions"][2].erase("tolerance");
	CHECK(refused(f, why).find("a row cannot be read") != std::string::npos);
	f = file();
	f["mixtures"][0]["proportions"].erase("foreign");
	CHECK(refused(f, why).find("a gas's proportions") != std::string::npos);
	f = file();
	f["mixtures"][1]["proportions"].erase("foreign"); // the solution's branch
	CHECK(refused(f, why).find("a solution's proportions give `foreign`") != std::string::npos);
	// a share's tolerance of 1 or more would let a component wholly absent pass
	f = file();
	f["mixtures"][0]["proportions"]["fractions"][2]["tolerance"] = 1.0;
	CHECK(refused(f, why).find("a tolerance between 0 and 1") != std::string::npos);
	// a gas with no `total` (read as 0), a `total` its fractions and omitted do not add to, an omitted constituent twice or with no share
	f = file();
	f["mixtures"][0]["proportions"].erase("total");
	CHECK(refused(f, why).find("give `total`") != std::string::npos);
	f = file();
	f["mixtures"][0]["proportions"]["total"] = 0.9999;
	CHECK(refused(f, why).find("give `total`") != std::string::npos);
	f = file();
	f["mixtures"][0]["proportions"]["omitted"][1]["constituent"] = "argon";
	CHECK(refused(f, why).find("an omitted constituent (argon) is named once") != std::string::npos);
	f = file();
	f["mixtures"][0]["proportions"]["omitted"][1]["x"] = 0.0;
	CHECK(refused(f, why).find("an omitted constituent (neon) is named once") != std::string::npos);
	// a solution listing a substance twice, or a part that is a gas
	f = file();
	f["mixtures"][1]["components"].push_back({ { "species", "water" }, { "part", "solvent" } });
	CHECK(refused(f, why).find("water is listed twice") != std::string::npos);
	f = file();
	f["mixtures"][1]["components"].push_back({ { "species", "nitrogen" }, { "part", "gas" } });
	CHECK(refused(f, why).find("nitrogen is a gas") != std::string::npos);
}

TEST_CASE("mixtures: the recognizer of each kind says a beaker of salt water is brine, limewater limewater, an air-like gas air, and an arbitrary blend nothing (Stage 1622)") {
	const chem::SpeciesTable &table = lab::builtin_table();
	const auto names = [&](const std::vector<lab::SubstanceView> &contents) {
		std::set<std::string> out;
		for (const mx::Mixture &m : mx::all()) {
			if (mx::recognizes(m, contents, table)) {
				out.insert(m.id);
			}
		}
		return out;
	};
	using Names = std::set<std::string>;
	// 5.8 g of table salt in 50 g of water: 10 % by mass
	std::vector<lab::SubstanceView> salty = salt_water(50.0, 0.1, "sodium_ion", 1, "chloride_ion", 1);
	CHECK(names(salty) == Names{ "brine" });
	salty.push_back(held("sodium_chloride", 's', 0.5)); // salt lying beside it counts for nothing
	salty.push_back(held("nitrogen", 'g', 0.01)); // nor the air above it
	CHECK(names(salty) == Names{ "brine" });
	CHECK(names(salt_water(50.0, 0.01, "sodium_ion", 1, "chloride_ion", 1)).empty()); // 1.1 % by mass: salty, no brine
	CHECK(names(salt_water(50.0, 0.1, "potassium_ion", 1, "chloride_ion", 1)).empty()); // another salt: no brine
	std::vector<lab::SubstanceView> two = salty;
	two.push_back(held("potassium_ion", 'a', 0.05));
	two.push_back(held("nitrate_ion", 'a', 0.05));
	CHECK(names(two).empty()); // something else dissolved beside the salt
	// `foreign` decides these: a second salt (potassium nitrate) at 0.5 % of the dissolved mass is brine still, at 2 % it is not; nothing else differs
	const auto with_second = [&](double share) {
		std::vector<lab::SubstanceView> v = salt_water(50.0, 0.1, "sodium_ion", 1, "chloride_ion", 1);
		double dissolved = 0.0;
		for (const lab::SubstanceView &s : v) {
			dissolved += s.phase == 'a' ? s.g : 0.0;
		}
		const double mol = share / (1.0 - share) * dissolved / 101.10; // KNO3's grams per mole
		v.push_back(held("potassium_ion", 'a', mol));
		v.push_back(held("nitrate_ion", 'a', mol));
		return v;
	};
	CHECK(names(with_second(0.005)) == Names{ "brine" });
	CHECK(names(with_second(0.02)).empty());
	std::vector<lab::SubstanceView> spirit = salty;
	spirit.push_back(held("ethanol", 'l', 1.0));
	CHECK(names(spirit).empty()); // a liquid that is not the solvent
	CHECK(names({ held("water", 'l', 2.77) }).empty()); // water alone
	// a droplet: 1 mg of water holding 40 microgram of salt is 3.8 % by mass, above brine's 3.5 %, but a salt under the trace limit (0.05 mg) is no brine; 60 microgram in 1.5 mg (3.8 %) is
	const auto droplet = [&](double water_g, double salt_g) { return salt_water(water_g, salt_g / 58.4428, "sodium_ion", 1, "chloride_ion", 1); };
	CHECK(names(droplet(1.0e-3, 4.0e-5)).empty());
	CHECK(names(droplet(1.5e-3, 6.0e-5)) == Names{ "brine" });
	// limewater: 0.0198 mol/kg of calcium hydroxide (the model's, Stage 76) in 50 g of water, the lime lying; 0.002 mol/kg is no limewater
	std::vector<lab::SubstanceView> lime = salt_water(50.0, 0.0198 * 0.05, "calcium_ion", 1, "hydroxide_ion", 2);
	CHECK(names(lime) == Names{ "limewater" });
	lime.push_back(held("calcium_hydroxide", 's', 0.01));
	CHECK(names(lime) == Names{ "limewater" });
	CHECK(names(salt_water(50.0, 0.002 * 0.05, "calcium_ion", 1, "hydroxide_ion", 2)).empty());
	// air: the lab's three gases at the table's air's shares (the steam beside it is not counted), and the blends that are not
	std::vector<lab::SubstanceView> air = { held("nitrogen", 'g', 0.788), held("oxygen", 'g', 0.2112), held("carbon_dioxide", 'g', 0.0004), held("steam", 'g', 0.02) };
	CHECK(names(air) == Names{ "air" });
	// (the review's) the small share is judged as a small one: the real three-gas air, with the room's 420 ppm, passes; no carbon dioxide, or 25 times the
	// source's (1 % of the gas), or twice it, does not; the lab's two-gas 79/21 air is not the row's
	CHECK(names({ held("nitrogen", 'g', 0.7882), held("oxygen", 'g', 0.2114), held("carbon_dioxide", 'g', 420e-6) }) == Names{ "air" });
	CHECK(names({ held("nitrogen", 'g', 0.7882), held("oxygen", 'g', 0.2114) }).empty());
	CHECK(names({ held("nitrogen", 'g', 0.79), held("oxygen", 'g', 0.21) }).empty());
	CHECK(names({ held("nitrogen", 'g', 0.78), held("oxygen", 'g', 0.21), held("carbon_dioxide", 'g', 0.01) }).empty());
	CHECK(names({ held("nitrogen", 'g', 0.7882), held("oxygen", 'g', 0.2114), held("carbon_dioxide", 'g', 0.0008) }).empty());
	CHECK(names({ held("nitrogen", 'g', 0.7882), held("oxygen", 'g', 0.2114), held("carbon_dioxide", 'g', 0.0003) }) == Names{ "air" }); // 25 % low: within its 50 %
	// the lab's own air, read from an OPENED lab (its room's default carbon dioxide, ROOM_CO2_PPM, and lab.cpp's 0.79 and 0.21 of the rest): it is `air`, so a
	// change to either, or to the row's tolerances, is caught here; a room with no carbon dioxide holds the two-gas 79/21 air, which is not
	CHECK(names(room_air("")) == Names{ "air" });
	CHECK(names(room_air(R"(, "co2_ppm": 0)")).empty());
	CHECK(names(room_air(R"(, "co2_ppm": 4200)")).empty()); // ten times the room's: not the row's air
	// a trace is not a vessel's contents (§13.27's 0.05 mg): the three-gas air at the row's own shares, 1.5 micromol (43 microgram) of it is nothing, 100 times that is air
	const auto three = [&](double mol) {
		return std::vector<lab::SubstanceView>{ held("nitrogen", 'g', 0.780848 * mol), held("oxygen", 'g', 0.209390 * mol), held("carbon_dioxide", 'g', 0.0004 * mol) };
	};
	CHECK(names(three(150e-6)) == Names{ "air" });
	CHECK(names(three(1.5e-6)).empty());
	// `foreign` decides these (each share is within its own tolerance in both): helium 1.3 % of the gas is not air, 0.5 % is
	CHECK(names({ held("nitrogen", 'g', 0.781), held("oxygen", 'g', 0.2056), held("carbon_dioxide", 'g', 0.0004), held("helium", 'g', 0.013) }).empty());
	CHECK(names({ held("nitrogen", 'g', 0.781), held("oxygen", 'g', 0.2056), held("carbon_dioxide", 'g', 0.0004), held("helium", 'g', 0.005) }) == Names{ "air" });
	CHECK(names({ held("nitrogen", 'g', 0.5), held("oxygen", 'g', 0.5) }).empty());
	CHECK(names({ held("nitrogen", 'g', 1.0) }).empty());
	CHECK(names({ held("nitrogen", 'g', 0.788), held("oxygen", 'g', 0.2112), held("helium", 'g', 0.3) }).empty());
	CHECK(names({}).empty()); // an empty vessel
	std::vector<lab::SubstanceView> wall = air;
	for (lab::SubstanceView &s : wall) {
		s.wall = true; // what its walls hold is not in it
	}
	CHECK(names(wall).empty());
	CHECK(names({ held("nitrogen", 'g', 1e-9), held("oxygen", 'g', 2.6e-10) }).empty()); // a trace under 0.05 mg
}

TEST_CASE("mixtures: CV2 holds on the file's rows and fires on a corrupted table (Stage 1622)") {
	const chem::SpeciesTable &table = lab::builtin_table();
	const std::vector<mx::Mixture> &good = mx::all();
	CHECK(mx::check_CV2(table, good).empty());
	const auto fires = [&](const std::vector<mx::Mixture> &bad, const char *words) {
		const std::string said = mx::check_CV2(table, bad);
		CAPTURE(said);
		CHECK(said.rfind("CV2", 0) == 0);
		CHECK(said.find(words) != std::string::npos);
	};
	std::vector<mx::Mixture> bad = good;
	bad[1].source.clear();
	fires(bad, "has no source");
	bad = good;
	bad[2].components.pop_back();
	fires(bad, "has 1 component");
	bad = good;
	bad[2].components.clear();
	fires(bad, "has 0 components");
	bad = good;
	bad[0].id = "nitrogen";
	fires(bad, "is a species' id");
	bad = good;
	bad[1].components[1].species = "unobtainium";
	fires(bad, "which the table lacks");
	bad = good;
	bad[2].id = bad[0].id;
	fires(bad, "is the id of two mixtures");
	bad = good;
	bad[2].id.clear();
	fires(bad, "has no id");
	bad = good;
	bad[0].source = { "" };
	fires(bad, "has no source");
	bad = good;
	bad[0].source = { "nobody1999nothing" };
	CHECK(mx::check_CV2(table, bad, &works()).find("which data/references.json lacks") != std::string::npos);
}
