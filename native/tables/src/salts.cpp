#include "salts.hpp"

#include "chem/math.hpp"
#include "chem/thermo.hpp"
#include "chem/world.hpp"

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>

namespace chemdata::detail {

namespace {

constexpr double T25 = 298.15; // K
constexpr double LN10 = 2.302585092994045684;
constexpr double NM3_PER_M3_MOL = 1e6 / 602.214076; // a formula unit's volume from a mole's

// an ion's formula as it stands in a solid's, without its charge: "SO4-2" is "SO4"
std::string bare(const std::string &ion) {
	const size_t sign = ion.find_last_of("+-");
	return sign == std::string::npos ? ion : ion.substr(0, sign);
}

int water_of(const TableSet &set) {
	for (size_t s = 0; s < set.species.size(); ++s) {
		if (set.species[s].phase->phase == chem::Phase::Liquid && set.species[s].formula == "H2O") {
			return static_cast<int>(s);
		}
	}
	return -1;
}

// what a mole of a salt goes into a solution as: its ions and its waters, by species
std::vector<chem::Term> dissolved_as(const TableSet &set, const SpeciesRow &row, const std::vector<int> &dissolved) {
	std::vector<chem::Term> out;
	const std::optional<Constitution> made = constitution_of(set, row, dissolved);
	if (!made) {
		return out;
	}
	for (const auto &[ion, n] : made->ions) {
		out.push_back(chem::Term{ chem::SpeciesId{ dissolved[static_cast<size_t>(ion)] }, n });
	}
	const int water = water_of(set);
	if (made->waters > 0) {
		if (water < 0) {
			return {};
		}
		out.push_back(chem::Term{ chem::SpeciesId{ water }, made->waters });
	}
	return out;
}

// (Stage 827) a complex of a cation and an anion (its basis holds both, beside any hydrogen ions): PbCl+, FeSCN 2+. No
// salt is made of one: lead chloride goes into the solution as Pb 2+ and 2 Cl-, though PbCl+ and Cl- are fewer
bool pairs_ions(const SpeciesRow &row) {
	bool cation = false, anion = false;
	for (const auto &[name, count] : row.basis_names) {
		const size_t sign = name.find_last_of("+-");
		if (count > 0 && sign != std::string::npos && name != "H+1") {
			cation = cation || name[sign] == '+';
			anion = anion || name[sign] == '-';
		}
	}
	return cation && anion;
}

} // namespace

// a formula's text before its waters, and how many they are: "CuSO4.5H2O"; nought waters where a '.' joins anything else
std::string dry_text(const std::string &formula, int &waters) {
	waters = 0;
	const size_t dot = formula.find('.');
	if (dot == std::string::npos) {
		return formula;
	}
	size_t i = dot + 1;
	int n = 0;
	while (i < formula.size() && formula[i] >= '0' && formula[i] <= '9' && n < 1000) {
		n = n * 10 + (formula[i++] - '0');
	}
	if (formula.substr(i) != "H2O") {
		return formula;
	}
	waters = n == 0 ? 1 : n;
	return formula.substr(0, dot);
}

// The fewest of the table's ions that make a solid's formula: those whose own formula stands in it as written (so a
// basic carbonate's are copper's, carbonate's and hydroxide's, never a hydroxo complex's), the atoms all taken and no
// charge left.
std::optional<Constitution> constitution_of(const TableSet &set, const SpeciesRow &row, const std::vector<int> &dissolved) {
	Constitution best;
	const std::string dry = dry_text(row.formula, best.waters);
	const auto element = [&](const char *symbol) {
		return static_cast<size_t>(std::find(set.symbols.begin(), set.symbols.end(), symbol) - set.symbols.begin());
	};
	chem::Atoms left = row.atoms;
	if (best.waters > 0) {
		left[element("H")] -= 2 * best.waters;
		left[element("O")] -= best.waters;
	}
	std::vector<int> candidates;
	for (size_t i = 0; i < set.ions.size(); ++i) {
		if (set.ions[i].charge != 0 && dissolved[i] >= 0 && dry.find(bare(set.ions[i].name)) != std::string::npos &&
				!pairs_ions(set.species[static_cast<size_t>(dissolved[i])])) {
			candidates.push_back(static_cast<int>(i));
		}
	}
	std::vector<int> counts(candidates.size(), 0), found;
	int fewest = 0;
	const std::function<void(size_t, int, int)> place = [&](size_t k, int taken, int charge) {
		if (!found.empty() && taken >= fewest) {
			return;
		}
		if (k == candidates.size()) {
			if (charge == 0 && taken > 0 && std::all_of(left.begin(), left.end(), [](int32_t n) { return n == 0; })) {
				found = counts;
				fewest = taken;
			}
			return;
		}
		const IonRow &ion = set.ions[static_cast<size_t>(candidates[k])];
		int most = 1000;
		for (size_t e = 0; e < left.size(); ++e) {
			if (ion.atoms[e] > 0) {
				most = std::min(most, static_cast<int>(left[e] / ion.atoms[e]));
			}
		}
		for (int n = 0; n <= most; ++n) {
			counts[k] = n;
			for (size_t e = 0; e < left.size(); ++e) {
				left[e] -= n * ion.atoms[e];
			}
			place(k + 1, taken + n, charge + n * ion.charge);
			for (size_t e = 0; e < left.size(); ++e) {
				left[e] += n * ion.atoms[e];
			}
		}
		counts[k] = 0;
	};
	place(0, 0, 0);
	if (found.empty()) {
		return std::nullopt;
	}
	for (size_t k = 0; k < found.size(); ++k) {
		if (found[k] > 0) {
			best.ions.emplace_back(candidates[k], found[k]);
		}
	}
	return best;
}

bool is_listed(const TableSet &set, const std::vector<chem::Term> &terms) {
	return std::any_of(set.reactions.begin(), set.reactions.end(), [&](const ReactionRow &r) {
		for (const int sign : { 1, -1 }) {
			if (r.terms.size() == terms.size() && std::all_of(terms.begin(), terms.end(), [&](const chem::Term &t) {
					return std::any_of(r.terms.begin(), r.terms.end(), [&](const chem::Term &o) { return o.species.index == t.species.index && o.nu == sign * t.nu; });
				})) {
				return true;
			}
		}
		return false;
	});
}

std::vector<int> dissolved_ions(const TableSet &set) {
	std::vector<int> out(set.ions.size(), -1);
	for (size_t s = 0; s < set.species.size(); ++s) {
		const SpeciesRow &r = set.species[s];
		if (r.phase->phase == chem::Phase::Aqueous && !r.retired && r.ions.size() == 1 && r.ions[0].second == 1) {
			int &d = out[static_cast<size_t>(r.ions[0].first)];
			d = d < 0 ? static_cast<int>(s) : d;
		}
	}
	return out;
}

void read_dissolves(const json &s, SpeciesRow &row, const std::string &file) {
	if (!s.contains("dissolves")) {
		return;
	}
	const json &j = s.at("dissolves");
	const auto wrong = [&](const std::string &what) { fail(file, "species " + row.id + ": dissolves " + what); };
	if (row.phase->phase != chem::Phase::Solid || row.wall || row.has_thermo || !(row.density > 0.0)) {
		wrong("is a solid's with a density and no thermo: its enthalpy and entropy follow from it");
	}
	if (!j.is_object() || j.contains("log_k") == j.contains("molality")) {
		wrong("gives log_k, its solubility product's logarithm at 25 C, its ions and waters as its formula has them, or molality, how much of it a kilogram of water holds by temperature: one of them");
	}
	for (const auto &[name, v] : j.items()) {
		if (name == "molality") { // (Stage 563)
			continue;
		}
		if ((name != "log_k" && name != "kj" && name != "cp") || !v.is_number() || !std::isfinite(v.get<double>())) {
			wrong("has \"" + name + "\", no number of its (log_k or molality, kj, cp)");
		}
	}
	row.dissolves.given = true;
	if (j.contains("molality")) { // (Stage 563) [[C, mol/kg], ...], the temperatures rising
		const json &points = j.at("molality");
		double last = -274.0;
		for (const json &p : points.is_array() ? points : json::array()) {
			const bool pair = p.is_array() && p.size() == 2 && p[0].is_number() && p[1].is_number();
			if (!pair || !(p[0].get<double>() > std::max(last, -50.0)) || !(p[0].get<double>() <= 200.0) || !(p[1].get<double>() > 0.0 && p[1].get<double>() <= 100.0)) {
				wrong("gives its molality as [C, mol/kg] pairs, the temperatures rising from -50 to 200 C, each molality above nought and to 100");
			}
			last = p[0].get<double>();
			row.dissolves.molality.emplace_back(last, p[1].get<double>());
		}
		if (row.dissolves.molality.empty()) {
			wrong("gives its molality at one temperature at the least");
		}
	}
	row.dissolves.log_k = j.value("log_k", 0.0);
	row.dissolves.heat = j.contains("kj");
	row.dissolves.joule = j.value("kj", 0.0) * 1e3 + 0.0;
	row.dissolves.cp = j.value("cp", 0.0);
	if (j.contains("cp") && !(row.dissolves.cp > 0.0)) {
		wrong("has a cp that is not above nought");
	}
}

// (Stage 880) "tested": where a salt's dissolving was held to measurements, for the lab to say when a vessel is past it
void read_tested(const json &s, SpeciesRow &row, const std::string &file) {
	if (!s.contains("tested")) {
		return;
	}
	const json &j = s.at("tested");
	const auto wrong = [&](const std::string &what) { fail(file, "species " + row.id + ": tested " + what); };
	if (!row.dissolves.given) {
		wrong("is a solid's with a \"dissolves\": the range that was held to measurements");
	}
	if (!j.is_object() || j.empty() || j.contains("ion") != j.contains("molality")) {
		wrong("gives celsius [from, to], or an ion and the most molality of it, or both");
	}
	for (const auto &[name, v] : j.items()) {
		if (name == "celsius") {
			if (!v.is_array() || v.size() != 2 || !v[0].is_number() || !v[1].is_number() || !(v[0].get<double>() < v[1].get<double>())) {
				wrong("has a celsius that is not [from, to]");
			}
			row.tested.least_c = v[0].get<double>();
			row.tested.most_c = v[1].get<double>();
		} else if (name == "ion" && v.is_string()) {
			row.tested_ion = v.get<std::string>();
		} else if (name == "molality" && v.is_number() && v.get<double>() > 0.0) {
			row.tested.most_molal = v.get<double>();
		} else {
			wrong("has \"" + name + "\", not one of its (celsius, ion, molality)");
		}
	}
}

// (its ion's row, once every row is there)
void find_tested(TableSet &set, const std::string &file) {
	for (SpeciesRow &row : set.species) {
		if (row.tested_ion.empty()) {
			continue;
		}
		const auto at = std::find_if(set.species.begin(), set.species.end(), [&](const SpeciesRow &r) { return r.id == row.tested_ion; });
		if (at == set.species.end() || at->phase->phase != chem::Phase::Aqueous) {
			fail(file, "species " + row.id + ": tested names \"" + row.tested_ion + "\", no dissolved species of the table");
		}
		row.tested.ion = static_cast<int32_t>(at - set.species.begin());
	}
}

void add_salts(const Files &files, TableSet &set) {
	if (std::none_of(set.species.begin(), set.species.end(), [](const SpeciesRow &r) { return r.dissolves.given; })) {
		return;
	}
	const std::string file = files.where + "species.json";
	std::map<std::string, double> kopp;
	std::array<double, 2> dry{}, wet{};
	const json laws = load(files, "estimators.json", "chem-estimators/1");
	try {
		for (const auto &[name, v] : laws.at("kopp").items()) {
			kopp[name] = v.get<double>();
		}
		const json &e = laws.at("volume_entropy");
		dry = { e.at("anhydrous").at("per_nm3").get<double>(), e.at("anhydrous").at("at_nought").get<double>() };
		wet = { e.at("hydrated").at("per_nm3").get<double>(), e.at("hydrated").at("at_nought").get<double>() };
	} catch (const json::exception &e) {
		fail(files.where + "estimators.json", e.what());
	}
	const std::vector<int> dissolved = dissolved_ions(set);
	for (SpeciesRow &row : set.species) {
		if (!row.dissolves.given) {
			continue;
		}
		const std::vector<chem::Term> into = dissolved_as(set, row, dissolved);
		if (into.empty()) {
			fail(file, "species " + row.id + ": dissolves: its formula is not the table's ions, no charge left over, and waters");
		}
		double hf = 0.0, s0 = 0.0; // (of what it goes into the solution as)
		for (const chem::Term &t : into) {
			const SpeciesRow &part = set.species[static_cast<size_t>(t.species.index)];
			if (!part.has_thermo) {
				fail(file, "species " + row.id + ": dissolves: " + part.id + " has no thermo");
			}
			hf += t.nu * part.hf;
			s0 += t.nu * part.s0;
			row.hf_estimated = row.hf_estimated || part.hf_estimated; // (Stage 1165)
		}
		const double gibbs = -chem::GAS_CONSTANT * T25 * LN10 * row.dissolves.log_k;
		if (row.dissolves.heat) { // (its heat measured: its entropy is what gives the constant)
			row.hf = hf - row.dissolves.joule;
			row.s0 = s0 - (row.dissolves.joule - gibbs) / T25;
		} else { // (not measured: its entropy by its volume, and its enthalpy is what gives the constant)
			const std::array<double, 2> &law = into.back().species.index == water_of(set) ? wet : dry;
			row.s0 = law[0] * row.molar_volume * NM3_PER_M3_MOL + law[1];
			row.hf = hf - (gibbs + T25 * (s0 - row.s0));
			if (row.dissolves.molality.size() < 2) { // (its curve's slope says it otherwise: saturate_salts)
				row.estimated.emplace_back("s0", "volume_entropy");
				row.hf_estimated = true; // (Stage 1165: its enthalpy is what that entropy gives the constant)
			}
		}
		if (!(row.s0 > 0.0) && row.dissolves.molality.empty()) {
			fail(file, "species " + row.id + ": dissolves: its constant and its heat leave it an entropy of " + std::to_string(row.s0) + " J/(mol K), under nought");
		}
		row.cp = row.dissolves.cp;
		if (!(row.cp > 0.0)) {
			row.cp = 0.0;
			for (size_t e = 0; e < set.symbols.size(); ++e) {
				const auto found = kopp.find(set.symbols[e]);
				row.cp += static_cast<double>(row.atoms[e]) * (found != kopp.end() ? found->second : kopp.at("other"));
			}
			row.estimated.emplace_back("cp", "kopp");
		}
		row.has_thermo = true;
	}
}

// (Stage 563) At each temperature of its curve a salt's solution, made of its ions and its own share of water, is saturated:
// the salt's Gibbs energy is what its ions and waters come to there by the table's activities. Its enthalpy and entropy
// (with its heat measured, its entropy alone) are the curve's by least squares; its heat capacity is measured or estimated, never
// the curve's, where it took up what the activity model misses (kieserite's came out at -286 J/(mol K)).
bool saturate_salts(const Files &files, TableSet &set) {
	const std::string file = files.where + "species.json";
	const std::vector<int> dissolved = dissolved_ions(set);
	const int water = water_of(set);
	bool any = false;
	for (size_t s = 0; s < set.species.size(); ++s) {
		SpeciesRow &row = set.species[s];
		if (row.dissolves.molality.empty()) {
			continue;
		}
		if (water < 0) {
			fail(file, "species " + row.id + ": dissolves: the table has no water for it to saturate");
		}
		any = true;
		const std::vector<std::pair<double, double>> &curve = row.dissolves.molality;
		std::vector<chem::Term> terms{ chem::Term{ chem::SpeciesId{ static_cast<int32_t>(s) }, 1 } };
		for (const chem::Term &t : dissolved_as(set, row, dissolved)) {
			terms.push_back(chem::Term{ t.species, -t.nu });
		}
		// what of its row the curve sets: each a column of the change in its Gibbs energy over T
		const bool enthalpy = !row.dissolves.heat, entropy = row.dissolves.heat || curve.size() > 1;
		std::array<std::array<double, 3>, 2> normal{}; // (least squares' equations: H, S, and what they are to give)
		for (const auto &[celsius, molality] : curve) {
			const double kelvin = celsius + 273.15;
			chem::CellState cell;
			cell.amount.assign(set.species.size(), 0);
			cell.particles.assign(set.species.size(), 0);
			chem::put_amount(set.table(), cell, chem::SpeciesId{ water }, static_cast<int64_t>(55.508 * 1e12));
			for (const chem::Term &t : terms) {
				if (t.species.index != water && t.nu < 0) {
					chem::put_amount(set.table(), cell, t.species, static_cast<int64_t>(-t.nu * molality * 1e12));
				}
			}
			bool defined = false;
			const double short_by = chem::affinity(set.table(), cell, terms, kelvin, defined);
			if (!defined || !std::isfinite(short_by)) {
				fail(file, "species " + row.id + ": dissolves: the table gives its solution no activity at " + std::to_string(celsius) + " C");
			}
			const std::array<double, 3> column{ enthalpy ? 1.0 / kelvin : 0.0, entropy ? -1.0 : 0.0, short_by / kelvin };
			for (size_t i = 0; i < 2; ++i) {
				for (size_t j = 0; j < 3; ++j) {
					normal[i][j] += column[i] * column[j];
				}
			}
		}
		std::array<double, 2> change{};
		if (enthalpy && entropy) {
			const double det = normal[0][0] * normal[1][1] - normal[0][1] * normal[1][0];
			change = { (normal[0][2] * normal[1][1] - normal[0][1] * normal[1][2]) / det, (normal[0][0] * normal[1][2] - normal[0][2] * normal[1][0]) / det };
		} else if (enthalpy) {
			change[0] = normal[0][2] / normal[0][0];
		} else {
			change[1] = normal[1][2] / normal[1][1];
		}
		row.hf += change[0];
		row.s0 += change[1];
		if (!(row.s0 > 0.0) || !(row.cp > 0.0) || !std::isfinite(row.hf)) {
			fail(file, "species " + row.id + ": dissolves: its molality and its heat leave it an entropy of " + std::to_string(row.s0) +
					" and a heat capacity of " + std::to_string(row.cp) + " J/(mol K): each is above nought");
		}
	}
	return any;
}

chem::Kinetics soluble_crystals(const Files &files) {
	chem::Kinetics out;
	const json laws = load(files, "estimators.json", "chem-estimators/1");
	try {
		const json &k = laws.at("soluble_salt");
		out.law = chem::Kinetics::Law::Surface;
		out.prefactor = k.at("prefactor").get<double>();
		out.activation = k.at("activation_kj").get<double>() * 1e3;
		out.nucleation = k.at("nucleation").get<double>();
		out.nucleation_order = k.at("nucleation_order").get<double>();
		out.dissolves_by_transport = true;
	} catch (const json::exception &e) {
		fail(files.where + "estimators.json", e.what());
	}
	return out;
}

void add_precipitations(const Files &files, TableSet &set) {
	const std::string file = files.where + "reactions.json";
	const std::vector<int> dissolved = dissolved_ions(set);
	const auto said = [](std::string id) {
		std::replace(id.begin(), id.end(), '_', ' ');
		return id;
	};
	chem::Kinetics soluble;
	if (std::any_of(set.species.begin(), set.species.end(), [](const SpeciesRow &r) { return !r.dissolves.molality.empty(); })) {
		soluble = soluble_crystals(files);
	}
	for (size_t s = 0; s < set.species.size(); ++s) {
		const SpeciesRow &salt = set.species[s];
		if (!salt.dissolves.given) {
			continue;
		}
		ReactionRow row;
		row.id = salt.id + "_precipitation";
		std::string ions;
		for (const chem::Term &t : dissolved_as(set, salt, dissolved)) {
			row.terms.push_back(chem::Term{ t.species, -t.nu });
			const SpeciesRow &part = set.species[static_cast<size_t>(t.species.index)];
			if (part.charge != 0) {
				std::string name = said(part.id);
				name = name.ends_with(" ion") ? name.substr(0, name.size() - 4) : name;
				ions += (ions.empty() ? "" : " and ") + name;
			}
		}
		row.terms.push_back(chem::Term{ chem::SpeciesId{ static_cast<int32_t>(s) }, 1 });
		if (is_listed(set, row.terms)) {
			continue;
		}
		if (std::any_of(set.reactions.begin(), set.reactions.end(), [&](const ReactionRow &r) { return r.id == row.id; })) {
			fail(file, "reaction " + row.id + " is listed, and is not the precipitation it names");
		}
		if (salt.dissolves.molality.empty()) {
			row.kinetics.law = chem::Kinetics::Law::Equilibrium;
		} else { // (Stage 563) a soluble salt's crystals take their time, as the listed ones' do
			row.kinetics = soluble;
			row.kinetics.in = chem::SpeciesId{ static_cast<int32_t>(s) };
		}
		row.notice_level = 1; // (an event)
		row.notice_says = said(salt.id) + " comes out of the solution";
		row.explain = "Where " + ions + " ions meet, the solution holds only so much of both at once. Past that " + said(salt.id) +
				" comes out as a solid, until what is left in the solution is at its solubility product. Whatever takes either ion away dissolves it again.";
		row.family = true;
		std::string why;
		const std::optional<chem::Reaction> made = chem::Reaction::make(set.table(), row.id, row.terms, &why, row.kinetics);
		if (!made) {
			fail(file, "reaction " + row.id + ": " + why);
		}
		set.reactions_made.push_back(*made);
		set.reactions.push_back(std::move(row));
	}
}

} // namespace chemdata::detail
