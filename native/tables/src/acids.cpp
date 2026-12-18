#include "acids.hpp"

#include "salts.hpp"

#include "chem/thermo.hpp"

#include <algorithm>
#include <cmath>
#include <optional>

namespace chemdata::detail {

namespace {

constexpr double T25 = 298.15; // K
constexpr double LN10 = 2.302585092994045684;

int of_formula(const TableSet &set, const char *formula, chem::Phase phase) {
	for (size_t s = 0; s < set.species.size(); ++s) {
		const SpeciesRow &r = set.species[s];
		if (r.phase->phase == phase && !r.retired && r.formula == formula) {
			return static_cast<int>(s);
		}
	}
	return -1;
}

int named(const TableSet &set, const std::string &id) {
	for (size_t s = 0; s < set.species.size(); ++s) {
		if (set.species[s].id == id) {
			return static_cast<int>(s);
		}
	}
	return -1;
}

// the acid and its waters to the base and the proton; none where that does not balance in whole waters
std::optional<std::vector<chem::Term>> given_up(const TableSet &set, size_t base) {
	const int acid = named(set, set.species[base].from_acid.acid);
	const int proton = of_formula(set, "H+1", chem::Phase::Aqueous), water = of_formula(set, "H2O", chem::Phase::Liquid);
	if (acid < 0 || proton < 0 || water < 0 || acid == static_cast<int>(base)) {
		return std::nullopt;
	}
	const SpeciesRow &a = set.species[static_cast<size_t>(acid)], &b = set.species[base], &h = set.species[static_cast<size_t>(proton)], &w = set.species[static_cast<size_t>(water)];
	if (a.phase->phase != chem::Phase::Aqueous || a.retired || a.charge != b.charge + h.charge) {
		return std::nullopt;
	}
	int waters = 0;
	for (size_t e = 0; e < b.atoms.size(); ++e) {
		waters = w.atoms[e] == 1 ? static_cast<int>(b.atoms[e] + h.atoms[e] - a.atoms[e]) : waters; // (its oxygen)
	}
	for (size_t e = 0; e < b.atoms.size(); ++e) {
		if (b.atoms[e] + h.atoms[e] != a.atoms[e] + waters * w.atoms[e]) {
			return std::nullopt;
		}
	}
	std::vector<chem::Term> out{ chem::Term{ chem::SpeciesId{ acid }, -1 } };
	if (waters != 0) {
		out.push_back(chem::Term{ chem::SpeciesId{ water }, -waters });
	}
	out.push_back(chem::Term{ chem::SpeciesId{ static_cast<int32_t>(base) }, 1 });
	out.push_back(chem::Term{ chem::SpeciesId{ proton }, 1 });
	return out;
}

} // namespace

void read_from_acid(const json &s, SpeciesRow &row, const std::string &file) {
	if (!s.contains("from_acid")) {
		return;
	}
	const json &j = s.at("from_acid");
	const auto wrong = [&](const std::string &what) { fail(file, "species " + row.id + ": from_acid " + what); };
	if (row.phase->phase != chem::Phase::Aqueous || row.retired || row.has_thermo || !row.basis_names.empty()) {
		wrong("is a dissolved species' with no thermo and no basis: they follow from the acid's");
	}
	if (!j.is_object() || !j.contains("acid") || !j.at("acid").is_string() || !j.contains("log_k") || !j.contains("kj")) {
		wrong("gives acid, the id of what gave up the proton, log_k, the constant's logarithm at 25 C, and kj, the heat it takes");
	}
	for (const auto &[name, v] : j.items()) {
		if (name != "acid" && ((name != "log_k" && name != "kj" && name != "cp") || !v.is_number() || !std::isfinite(v.get<double>()))) {
			wrong("has \"" + name + "\", no number of its (log_k, kj, cp)");
		}
	}
	row.from_acid.acid = j.at("acid").get<std::string>();
	row.from_acid.log_k = j.at("log_k").get<double>();
	row.from_acid.joule = j.at("kj").get<double>() * 1e3;
	row.from_acid.cp = j.value("cp", 0.0);
	row.from_acid.heat_capacity = j.contains("cp");
	row.from_acid.volume = s.contains("volume_cm3");
}

void add_bases(const Files &files, TableSet &set) {
	const std::string file = files.where + "species.json";
	// (an acid may itself be what another leaves, as hydrogen phosphate is: the rows in turn, until each stands)
	for (size_t left = 1, before = 0; left != 0; before = left) {
		left = 0;
		size_t first = 0;
		for (size_t s = 0; s < set.species.size(); ++s) {
			SpeciesRow &row = set.species[s];
			if (row.from_acid.acid.empty() || row.has_thermo) {
				continue;
			}
			const std::optional<std::vector<chem::Term>> terms = given_up(set, s);
			if (!terms) {
				fail(file, "species " + row.id + ": from_acid: " + row.from_acid.acid + " is no dissolved species that, less a proton and with whole waters, is " + row.formula);
			}
			if (!set.species[static_cast<size_t>(terms->front().species.index)].has_thermo) {
				first = left == 0 ? s : first;
				++left;
				continue;
			}
			// the sums of the others, as what they come to on this species' side
			double hf = 0.0, s0 = 0.0, cp = 0.0, volume = 0.0;
			for (const chem::Term &t : *terms) {
				if (t.species.index == static_cast<int32_t>(s)) {
					continue;
				}
				const SpeciesRow &part = set.species[static_cast<size_t>(t.species.index)];
				hf -= t.nu * part.hf;
				s0 -= t.nu * part.s0;
				cp -= t.nu * part.cp;
				volume -= t.nu * part.molar_volume;
			}
			const double gibbs = -chem::GAS_CONSTANT * T25 * LN10 * row.from_acid.log_k;
			row.hf = hf + row.from_acid.joule;
			row.s0 = s0 + (row.from_acid.joule - gibbs) / T25;
			row.cp = cp + row.from_acid.cp; // (none given: its own nought)
			row.has_thermo = true;
			if (!row.from_acid.heat_capacity) {
				row.estimated.emplace_back("cp", "sum_of_parts");
			}
			if (!row.from_acid.volume) {
				row.molar_volume = volume;
				row.estimated.emplace_back("volume_cm3", "sum_of_parts");
			}
			const SpeciesRow &acid = set.species[static_cast<size_t>(terms->front().species.index)];
			std::vector<std::pair<std::string, int>> masters = acid.basis_names;
			if (masters.empty()) {
				masters.emplace_back(acid.id, 1);
			}
			const std::string proton = set.species[static_cast<size_t>(terms->back().species.index)].id;
			const auto held = std::find_if(masters.begin(), masters.end(), [&](const auto &m) { return m.first == proton || m.first == "H+1"; });
			if (held == masters.end()) {
				masters.emplace_back(proton, -1);
			} else if (--held->second == 0) {
				masters.erase(held);
			}
			if (masters.size() > 1 || masters.front().second != 1) {
				row.basis_names = masters; // (one master alone is the species itself, or of its own formula)
			}
		}
		if (left != 0 && left == before) {
			fail(file, "species " + set.species[first].id + ": from_acid: " + set.species[first].from_acid.acid + " has no thermo of its own");
		}
	}
}

void add_acidities(const Files &files, TableSet &set) {
	const std::string file = files.where + "reactions.json";
	for (size_t s = 0; s < set.species.size(); ++s) {
		const SpeciesRow &base = set.species[s];
		if (base.from_acid.acid.empty()) {
			continue;
		}
		ReactionRow row;
		row.terms = *given_up(set, s);
		const SpeciesRow &acid = set.species[static_cast<size_t>(row.terms.front().species.index)];
		std::string name = acid.id;
		for (const char *ending : { "_ion", "_aq" }) {
			name = name.ends_with(ending) ? name.substr(0, name.size() - std::string(ending).size()) : name;
		}
		row.id = name + (acid.charge > 0 ? "_hydrolysis" : "_ionization");
		if (is_listed(set, row.terms)) {
			continue;
		}
		if (std::any_of(set.reactions.begin(), set.reactions.end(), [&](const ReactionRow &r) { return r.id == row.id; })) {
			fail(file, "reaction " + row.id + " is listed, and does not give up the proton it names");
		}
		std::replace(name.begin(), name.end(), '_', ' ');
		name += acid.charge != 0 ? " ions" : "";
		row.kinetics.law = chem::Kinetics::Law::Equilibrium;
		row.notice_level = 0; // (a detail)
		row.notice_says = name + " give" + (acid.charge != 0 ? "" : "s") + " up hydrogen ions to the water";
		row.explain = acid.charge > 0
				? "A metal's ion in water pulls on the water around it, and now and then one gives up a hydrogen ion: its salts' solutions are a little acid. The smaller the ion and the higher its charge, the more. Fast, so always at its balance."
				: "An acid in water gives up hydrogen ions until they and what is left of it are at its constant. A weak acid keeps most of them. Fast, so always at its balance.";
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
