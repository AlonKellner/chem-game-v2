// The planner (GAME_SPEC §13, Stage 60).
#include "lab/planner.hpp"
#include "lab/calculator.hpp"
#include "lab/names.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>

namespace lab::plan {

namespace {

int nu_of(const chem::Reaction &r, chem::SpeciesId s) {
	for (const chem::Term &t : calc::written_terms(r)) {
		if (t.species.index == s.index) {
			return t.nu;
		}
	}
	return 0;
}

std::string lower(std::string_view s) {
	std::string out;
	for (const char c : s) {
		out += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	}
	return out;
}

// a name as it is compared: small letters, one space between words, none about it; OXIDATION false: its "(ii)" left out
std::string plain(std::string_view name, bool oxidation) {
	const std::string s = lower(name);
	std::string out;
	for (size_t k = 0; k < s.size(); ++k) {
		if (s[k] == '(' && !oxidation) {
			const size_t end = s.find(')', k);
			if (end != std::string::npos && end > k + 1 && s.find_first_not_of("ivx", k + 1) == end) {
				k = end;
				continue;
			}
		}
		const char c = s[k] == '_' ? ' ' : s[k];
		if (c != ' ' || (!out.empty() && out.back() != ' ')) {
			out += c;
		}
	}
	while (!out.empty() && out.back() == ' ') {
		out.pop_back();
	}
	return out;
}

int rank_of(chem::Phase p) { return p == chem::Phase::Solid ? 0 : p == chem::Phase::Aqueous ? 1 : p == chem::Phase::Liquid ? 2 : 3; }

} // namespace

Target find_target(const chem::SpeciesTable &table, std::string_view typed) {
	struct Found {
		chem::SpeciesId species;
		std::string formula, say;
		int rank = 9;
	};
	std::vector<Found> found; // one a formula
	const auto take = [&](int s, std::string say) {
		const chem::SpeciesDef &d = table.species(chem::SpeciesId{ s });
		const std::string formula(d.formula);
		auto at = std::find_if(found.begin(), found.end(), [&](const Found &f) { return f.formula == formula; });
		if (at == found.end()) {
			at = found.insert(found.end(), Found{ {}, formula, std::move(say), 9 });
		}
		if (rank_of(d.phase) < at->rank) {
			at->rank = rank_of(d.phase);
			at->species = chem::SpeciesId{ s };
		}
	};
	const std::string name = plain(typed, true), bare = plain(typed, false); // (a formula has no spaces: its small letters are the name's)
	if (name.empty()) {
		return {};
	}
	// each way in its turn: the first that finds anything says what was meant
	for (int way = 0; way < 4 && found.empty(); ++way) {
		for (int s = 0; s < table.species_count(); ++s) {
			const chem::SpeciesDef &d = table.species(chem::SpeciesId{ s });
			if (d.wall) {
				continue;
			}
			if (way == 0) {
				if (d.formula == typed) {
					take(s, std::string(d.formula));
				}
				continue;
			}
			if (way == 3) {
				if (lower(d.formula) == name) {
					take(s, std::string(d.formula));
				}
				continue;
			}
			const SubstanceName *n = name_of(d.id);
			if (n == nullptr) {
				continue;
			}
			const bool whole = way == 1;
			if ((!n->everyday.empty() && plain(n->everyday, whole) == (whole ? name : bare)) || plain(n->scientific, whole) == (whole ? name : bare)) {
				take(s, n->scientific);
			}
		}
		if (!found.empty()) {
			Target out;
			out.as_typed = way < 3;
			if (found.size() == 1) {
				out.species = found.front().species;
			} else {
				for (const Found &f : found) {
					// (two of one name, as water's and steam's: told apart by their formulas)
					const bool twice = std::count_if(found.begin(), found.end(), [&](const Found &o) { return o.say == f.say; }) > 1;
					out.several.push_back(twice ? f.formula : f.say);
				}
			}
			return out;
		}
	}
	return {};
}

std::vector<int> makers(std::span<const chem::Reaction> all, chem::SpeciesId species) {
	std::vector<int> out;
	for (size_t k = 0; k < all.size(); ++k) {
		if (nu_of(all[k], species) > 0) {
			out.push_back(static_cast<int>(k));
		}
	}
	return out;
}

Plan work_back(const chem::SpeciesTable &table, std::span<const chem::Reaction> all, chem::SpeciesId target, double target_g, const std::vector<Step> &route) {
	Plan out;
	if (route.empty()) {
		out.why = "choose the reaction that makes it";
		return out;
	}
	if (!(target_g > 0.0)) {
		out.why = "a target is a mass, more than nothing";
		return out;
	}
	chem::SpeciesId wanted = target;
	double wanted_mol = target_g / (static_cast<double>(table.molar_mass_ug(target)) * 1e-6);
	for (size_t k = 0; k < route.size(); ++k) {
		const Step &step = route[k];
		if (step.reaction < 0 || step.reaction >= static_cast<int>(all.size())) {
			out.why = "a step names no reaction";
			return out;
		}
		if (!(step.yield > 0.0 && step.yield <= 1.0)) {
			out.why = "a yield is more than 0 and at most 100 %";
			return out;
		}
		const chem::Reaction &r = all[static_cast<size_t>(step.reaction)];
		const int made = nu_of(r, wanted);
		if (made <= 0) {
			out.why = "step " + std::to_string(k + 1) + "'s reaction does not make " + std::string(table.species(wanted).formula);
			return out;
		}
		const double extent = wanted_mol / static_cast<double>(made) / step.yield;
		out.extents.push_back(extent);
		out.made.push_back(wanted);
		// what the next step is asked for: the first reactant of this one that the next step's reaction makes
		chem::SpeciesId next{};
		const bool more = k + 1 < route.size();
		if (more && route[k + 1].reaction >= 0 && route[k + 1].reaction < static_cast<int>(all.size())) {
			for (const chem::Term &t : calc::written_terms(r)) {
				if (t.nu < 0 && nu_of(all[static_cast<size_t>(route[k + 1].reaction)], t.species) > 0) {
					next = t.species;
					break;
				}
			}
			if (next.index < 0) {
				out.why = "step " + std::to_string(k + 2) + "'s reaction makes none of what step " + std::to_string(k + 1) + " needs";
				return out;
			}
		}
		for (const chem::Term &t : calc::written_terms(r)) {
			if (t.nu >= 0) {
				continue;
			}
			Need n;
			n.species = t.species;
			n.formula = std::string(table.species(t.species).formula);
			n.mol = extent * static_cast<double>(-t.nu);
			n.g = n.mol * static_cast<double>(table.molar_mass_ug(t.species)) * 1e-6;
			n.step = static_cast<int>(k);
			n.carried = t.species.index == next.index;
			out.needs.push_back(n);
		}
		if (more) {
			wanted = next;
			wanted_mol = extent * static_cast<double>(-nu_of(r, next));
		}
	}
	out.ok = true;
	return out;
}

} // namespace lab::plan
