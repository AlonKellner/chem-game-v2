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
		if (set.ions[i].charge != 0 && dissolved[i] >= 0 && dry.find(bare(set.ions[i].name)) != std::string::npos) {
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
	if (!j.is_object() || !j.contains("log_k")) {
		wrong("gives log_k, its solubility product's logarithm at 25 C, its ions and waters as its formula has them");
	}
	for (const auto &[name, v] : j.items()) {
		if ((name != "log_k" && name != "kj" && name != "cp") || !v.is_number() || !std::isfinite(v.get<double>())) {
			wrong("has \"" + name + "\", no number of its (log_k, kj, cp)");
		}
	}
	row.dissolves.given = true;
	row.dissolves.log_k = j.at("log_k").get<double>();
	row.dissolves.heat = j.contains("kj");
	row.dissolves.joule = j.value("kj", 0.0) * 1e3 + 0.0;
	row.dissolves.cp = j.value("cp", 0.0);
	if (j.contains("cp") && !(row.dissolves.cp > 0.0)) {
		wrong("has a cp that is not above nought");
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
		}
		const double gibbs = -chem::GAS_CONSTANT * T25 * LN10 * row.dissolves.log_k;
		if (row.dissolves.heat) { // (its heat measured: its entropy is what gives the constant)
			row.hf = hf - row.dissolves.joule;
			row.s0 = s0 - (row.dissolves.joule - gibbs) / T25;
		} else { // (not measured: its entropy by its volume, and its enthalpy is what gives the constant)
			const std::array<double, 2> &law = into.back().species.index == water_of(set) ? wet : dry;
			row.s0 = law[0] * row.molar_volume * NM3_PER_M3_MOL + law[1];
			row.hf = hf - (gibbs + T25 * (s0 - row.s0));
			row.estimated.emplace_back("s0", "volume_entropy");
		}
		if (!(row.s0 > 0.0)) {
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

void add_precipitations(const Files &files, TableSet &set) {
	const std::string file = files.where + "reactions.json";
	const std::vector<int> dissolved = dissolved_ions(set);
	const auto said = [](std::string id) {
		std::replace(id.begin(), id.end(), '_', ' ');
		return id;
	};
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
		const auto same = [&](const ReactionRow &r) { // (listed either way round)
			if (r.terms.size() != row.terms.size()) {
				return false;
			}
			for (const int sign : { 1, -1 }) {
				bool all = true;
				for (const chem::Term &t : row.terms) {
					all = all && std::any_of(r.terms.begin(), r.terms.end(), [&](const chem::Term &o) { return o.species.index == t.species.index && o.nu == sign * t.nu; });
				}
				if (all) {
					return true;
				}
			}
			return false;
		};
		if (std::any_of(set.reactions.begin(), set.reactions.end(), same)) {
			continue;
		}
		if (std::any_of(set.reactions.begin(), set.reactions.end(), [&](const ReactionRow &r) { return r.id == row.id; })) {
			fail(file, "reaction " + row.id + " is listed, and is not the precipitation it names");
		}
		row.kinetics.law = chem::Kinetics::Law::Equilibrium;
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
