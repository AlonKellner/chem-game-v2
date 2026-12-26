// The compendium's list (Stage 1277, GAME_SPEC §13.27): lab/compendium.hpp. The labels' rules are data/labels.json's,
// each worked out here from the species table's facts: the Gold Book's Brønsted acid and base [@iupac2025goldbook], by
// their conjugate pairs in the table's bases; the Red Book's salts, hydroxides, oxides, hydrates and collective names of
// the elements [@connelly2005red].
#include "lab/compendium.hpp"

#include "lab/a11y.hpp"
#include "lab/labels_data.hpp"
#include "lab/names.hpp"
#include "lab/search.hpp"

#include "chem/species.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <cctype>
#include <mutex>
#include <unordered_map>

namespace lab::compendium {

namespace {

struct Rules {
	std::vector<LabelRule> labels;
	std::map<std::string, std::vector<std::string>> groups; // a collective name: its elements' symbols
};

const Rules &rules() {
	static const Rules made = [] {
		Rules out;
		const nlohmann::json file = nlohmann::json::parse(labels_data::LABELS_JSON);
		for (const nlohmann::json &l : file.at("labels")) {
			out.labels.push_back(LabelRule{ l.at("id").get<std::string>(), l.at("rule").get<std::string>() });
		}
		for (const auto &[name, symbols] : file.at("groups").items()) {
			out.groups[name] = symbols.get<std::vector<std::string>>();
		}
		return out;
	}();
	return made;
}

using Atoms = std::array<int32_t, chem::MAX_ELEMENTS>;
using Basis = std::map<int32_t, int32_t>; // a master species' index: its count

std::string key_of(const Atoms &a) {
	return std::string(reinterpret_cast<const char *>(a.data()), sizeof(int32_t) * a.size());
}

// a hydrate's water of crystallization: the count after its centred dot ("CuSO4.5H2O": 5; "CuSO4.H2O": 1), 0 none
int waters_of(std::string_view formula) {
	const size_t dot = formula.rfind('.');
	if (dot == std::string_view::npos) {
		return 0;
	}
	std::string_view rest = formula.substr(dot + 1);
	size_t digits = 0;
	while (digits < rest.size() && rest[digits] >= '0' && rest[digits] <= '9') {
		++digits;
	}
	if (rest.substr(digits) != "H2O") {
		return 0;
	}
	return digits == 0 ? 1 : std::stoi(std::string(rest.substr(0, digits)));
}

// what the table's facts say of each species, worked out once for a table (its serial)
struct Worked {
	std::vector<std::vector<std::string>> labels; // by species index
};

Worked work(const chem::SpeciesTable &table) {
	const int n = table.species_count();
	Worked out;
	out.labels.resize(static_cast<size_t>(n));
	const chem::SpeciesId water = table.find("water");
	const chem::SolutionDef &solution = table.solution();
	// the solution's particles: H+ and OH- by their names, and each charged particle's atoms (its species alone)
	int32_t h_particle = -1, oh_particle = -1;
	struct Particle {
		int32_t index = -1, charge = 0;
		Atoms atoms{};
	};
	std::vector<Particle> cations, anions;
	for (int32_t p = 0; p < static_cast<int32_t>(solution.ions.size()); ++p) {
		const chem::IonDef &ion = solution.ions[static_cast<size_t>(p)];
		h_particle = ion.name == "H+1" ? p : h_particle;
		oh_particle = ion.name == "OH-1" ? p : oh_particle;
		const chem::SpeciesId alone = table.species_of_particle(p);
		if (ion.charge == 0 || !table.has(alone)) {
			continue;
		}
		(ion.charge > 0 ? cations : anions).push_back(Particle{ p, ion.charge, table.species(alone).atoms });
	}
	const chem::SpeciesId hydron = h_particle >= 0 ? table.species_of_particle(h_particle) : chem::SpeciesId{};
	// a species' basis: its masters with their counts, water the rest (the kernel's, GAME_SPEC §4.6): its own where it
	// has one; a retired unit's its ions'; a master's itself; water's nothing
	std::vector<Basis> bases(static_cast<size_t>(n));
	const auto basis_of = [&](auto &&self, chem::SpeciesId s, int depth) -> Basis {
		const chem::SpeciesDef &d = table.species(s);
		Basis b;
		if (s == water) {
			return b;
		}
		if (d.basis[0].count != 0) {
			for (const chem::BasisCount &c : d.basis) {
				if (c.count != 0) {
					b[c.species] += c.count;
				}
			}
			return b;
		}
		if (d.retired && depth < 3) {
			for (const chem::IonCount &c : d.ions) {
				const chem::SpeciesId alone = c.count > 0 ? table.species_of_particle(c.ion) : chem::SpeciesId{};
				if (table.has(alone) && alone != s) {
					for (const auto &[m, k] : self(self, alone, depth + 1)) {
						b[m] += k * c.count;
					}
				}
			}
			std::erase_if(b, [](const auto &e) { return e.second == 0; });
			return b;
		}
		b[s.index] = 1;
		return b;
	};
	// acids and bases: the dissolved species (and water) grouped by their bases less the hydrogen ion; within a group a
	// species with fewer hydrogen ions is its conjugate base, one with more its conjugate acid (a retired formula unit, its
	// ions together, is labelled by its partners but is none itself)
	std::map<Basis, std::vector<std::pair<int, int32_t>>> pairs; // basis less H+: (species, its H+ count)
	if (table.has(hydron)) {
		for (int s = 0; s < n; ++s) {
			const chem::SpeciesId id{ s };
			if (table.species(id).phase != chem::Phase::Aqueous && id != water) {
				continue;
			}
			Basis b = basis_of(basis_of, id, 0);
			const auto h = b.find(hydron.index);
			const int32_t hs = h == b.end() ? 0 : h->second;
			if (h != b.end()) {
				b.erase(h);
			}
			bases[static_cast<size_t>(s)] = b;
			pairs[b].emplace_back(s, hs);
		}
	}
	// the charged particles by their atoms, for a solid's cations
	std::unordered_map<std::string, std::vector<const Particle *>> cation_of;
	for (const Particle &c : cations) {
		cation_of[key_of(c.atoms)].push_back(&c);
	}
	const Atoms water_atoms = table.has(water) ? table.species(water).atoms : Atoms{};
	for (int s = 0; s < n; ++s) {
		const chem::SpeciesDef &d = table.species(chem::SpeciesId{ s });
		std::set<std::string> has;
		int elements = 0, element = -1;
		bool oxygen = false, hydrogen = false;
		for (int e = 0; e < table.element_count(); ++e) {
			if (d.atoms[static_cast<size_t>(e)] != 0) {
				++elements;
				element = e;
				oxygen = oxygen || table.element(e).symbol == "O";
				hydrogen = hydrogen || table.element(e).symbol == "H";
			}
		}
		if (d.charge != 0) {
			has.insert("ion");
			has.insert(d.charge > 0 ? "cation" : "anion");
		}
		if (d.charge == 0 && elements == 1) {
			has.insert("element");
			const std::string symbol(table.element(element).symbol);
			for (const auto &[name, symbols] : rules().groups) {
				if (std::find(symbols.begin(), symbols.end(), symbol) != symbols.end()) {
					has.insert(name);
				}
			}
		}
		if (d.charge == 0 && elements == 2 && oxygen && !hydrogen) {
			has.insert("oxide");
		}
		if (waters_of(d.formula) > 0) {
			has.insert("hydrate");
		}
		if (d.phase == chem::Phase::Aqueous && table.has(hydron)) {
			const auto group = pairs.find(bases[static_cast<size_t>(s)]);
			int32_t mine = 0;
			for (const auto &[t, hs] : group->second) {
				mine = t == s ? hs : mine;
			}
			for (const auto &[t, hs] : group->second) {
				if (t == s || table.species(chem::SpeciesId{ t }).retired) {
					continue; // (a retired unit is its ions together, no one entity: no partner of a pair; NaOH(aq) is no Na+ less a hydron)
				}
				if (hs < mine) {
					has.insert("acid");
				}
				if (hs > mine) {
					has.insert("base");
				}
			}
		}
		// salts and hydroxides: a dissolved one by its ions, a solid by its formula
		if (d.charge == 0 && elements >= 2 && d.phase == chem::Phase::Aqueous) {
			int plus = 0, minus = 0, neutral = 0, h = 0, oh = 0;
			for (const chem::IonCount &c : d.ions) {
				if (c.count <= 0 || c.ion < 0) {
					continue;
				}
				const int32_t q = solution.ions[static_cast<size_t>(c.ion)].charge;
				plus += q > 0 ? 1 : 0;
				minus += q < 0 ? 1 : 0;
				neutral += q == 0 ? 1 : 0;
				h += c.ion == h_particle ? 1 : 0;
				oh += c.ion == oh_particle ? 1 : 0;
			}
			if (plus > 0 && minus > 0 && neutral == 0 && h == 0) {
				has.insert(oh == 0 ? "salt" : oh == minus ? "hydroxide" : "");
			}
		}
		if (d.charge == 0 && elements >= 2 && d.phase == chem::Phase::Solid && !d.wall) {
			Atoms target = d.atoms;
			const int w = waters_of(d.formula);
			bool whole = true;
			for (size_t e = 0; e < target.size(); ++e) {
				target[e] -= w * water_atoms[e];
				whole = whole && target[e] >= 0;
			}
			for (const Particle &a : anions) {
				for (int na = 1; whole && na <= 6; ++na) {
					Atoms r = target;
					bool fits = true;
					for (size_t e = 0; e < r.size(); ++e) {
						r[e] -= na * a.atoms[e];
						fits = fits && r[e] >= 0;
					}
					if (!fits) {
						break;
					}
					const int32_t owed = na * -a.charge; // the cations' charge that cancels the anions'
					const auto found = [&](const Particle &c, int k) {
						return c.index != h_particle && k * c.charge == owed;
					};
					bool made = false;
					for (int k = 1; k <= 6 && !made; ++k) { // one kind of cation, k of it
						Atoms one = r;
						bool even = true;
						for (int32_t &v : one) {
							even = even && v % k == 0;
							v /= k;
						}
						if (even) {
							const auto it = cation_of.find(key_of(one));
							for (const Particle *c : it == cation_of.end() ? std::vector<const Particle *>{} : it->second) {
								made = made || found(*c, k);
							}
						}
					}
					for (const Particle &c1 : cations) { // two kinds, one of each (an alum's K+ and Al3+)
						if (made || a.index == oh_particle) {
							break;
						}
						if (c1.index == h_particle) {
							continue;
						}
						Atoms rest = r;
						bool in = true;
						for (size_t e = 0; e < rest.size(); ++e) {
							rest[e] -= c1.atoms[e];
							in = in && rest[e] >= 0;
						}
						const auto it = in ? cation_of.find(key_of(rest)) : cation_of.end();
						for (const Particle *c2 : it == cation_of.end() ? std::vector<const Particle *>{} : it->second) {
							made = made || (c2->index != c1.index && c2->index != h_particle && c1.charge + c2->charge == owed);
						}
					}
					if (made) {
						has.insert(a.index == oh_particle ? "hydroxide" : "salt");
					}
				}
			}
		}
		has.erase("");
		for (const LabelRule &rule : rules().labels) { // in the rules' order
			if (has.count(rule.id) != 0) {
				out.labels[static_cast<size_t>(s)].push_back(rule.id);
			}
		}
	}
	return out;
}

const Worked &worked(const chem::SpeciesTable &table) {
	static std::mutex lock;
	static std::map<uint64_t, Worked> made;
	const std::lock_guard<std::mutex> held(lock);
	auto it = made.find(table.serial());
	if (it == made.end()) {
		it = made.emplace(table.serial(), work(table)).first;
	}
	return it->second;
}

std::string lower(std::string s) {
	for (char &c : s) {
		c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	}
	return s;
}

int phase_rank(char p) {
	return p == 's' ? 0 : p == 'l' ? 1 : p == 'g' ? 2 : 3;
}

} // namespace

const std::vector<LabelRule> &label_rules() {
	return rules().labels;
}

std::vector<std::string> labels_of(const chem::SpeciesTable &table, std::string_view species) {
	const chem::SpeciesId id = table.find(species);
	if (!table.has(id)) {
		return {};
	}
	return worked(table).labels[static_cast<size_t>(id.index)];
}

std::string check_LB1(const chem::SpeciesTable &table, std::span<const std::pair<std::string, std::vector<std::string>>> shown) {
	for (const auto &[species, labels] : shown) {
		const std::vector<std::string> ruled = labels_of(table, species);
		for (const std::string &l : labels) {
			if (std::find(ruled.begin(), ruled.end(), l) == ruled.end()) {
				return "LB1: " + species + " is shown as \"" + l + "\", which no rule of data/labels.json gives it";
			}
		}
		for (const std::string &l : ruled) {
			if (std::find(labels.begin(), labels.end(), l) == labels.end()) {
				return "LB1: " + species + " is not shown as \"" + l + "\", which its rule gives it";
			}
		}
	}
	return {};
}

bool keepable(const chem::SpeciesTable &table, std::string_view species) {
	const chem::SpeciesId id = table.find(species);
	return table.has(id) && !table.species(id).wall;
}

bool Memory::meet(const chem::SpeciesTable &table, std::string_view species) {
	return keepable(table, species) && met.insert(std::string(species)).second;
}

bool Memory::look(std::string_view symbol) {
	return looked.emplace(std::string(symbol), true).second;
}

bool Memory::seen(std::string_view symbol) {
	const auto at = looked.find(std::string(symbol));
	if (at == looked.end() || !at->second) {
		return false;
	}
	at->second = false;
	return true;
}

std::vector<Row> rows(const chem::SpeciesTable &table, const std::set<std::string> &met, std::string_view query, int filter, std::string_view label) {
	std::vector<Row> out;
	for (const std::string &species : met) {
		if (!keepable(table, species)) {
			continue;
		}
		const chem::SpeciesDef &d = table.species(table.find(species));
		Row r;
		r.species = species;
		if (const SubstanceName *name = name_of(species)) {
			r.first = name->first();
			r.scientific = name->everyday.empty() ? std::string() : name->scientific;
		} else {
			r.first = a11y::words_of(species);
		}
		r.formula = std::string(d.formula);
		r.phase = d.phase == chem::Phase::Solid ? 's' : d.phase == chem::Phase::Liquid ? 'l' : d.phase == chem::Phase::Gas ? 'g' : 'a';
		r.letter = !r.first.empty() && std::isalpha(static_cast<unsigned char>(r.first[0])) ? static_cast<char>(std::toupper(static_cast<unsigned char>(r.first[0]))) : '#';
		r.labels = labels_of(table, species);
		const bool element = std::find(r.labels.begin(), r.labels.end(), "element") != r.labels.end();
		const bool passes = filter <= 0 || (filter == 1 && r.phase == 's') || (filter == 2 && r.phase == 'l') || (filter == 3 && r.phase == 'g') || (filter == 4 && r.phase == 'a') ||
				(filter == 5 && element);
		if (!passes || (!label.empty() && std::find(r.labels.begin(), r.labels.end(), label) == r.labels.end())) {
			continue;
		}
		std::vector<std::string> keys = search::words(r.first);
		for (const std::string *more : { &r.scientific, &r.formula }) {
			for (std::string &w : search::words(*more)) {
				keys.push_back(std::move(w));
			}
		}
		keys.push_back(lower(chem::written(r.formula)));
		for (const std::string &l : r.labels) {
			for (std::string &w : search::words(l)) {
				keys.push_back(std::move(w));
			}
		}
		if (search::matches(query, keys)) {
			out.push_back(std::move(r));
		}
	}
	std::sort(out.begin(), out.end(), [](const Row &a, const Row &b) {
		const std::string la = lower(a.first), lb = lower(b.first);
		if (la != lb) {
			return la < lb;
		}
		if (a.phase != b.phase) {
			return phase_rank(a.phase) < phase_rank(b.phase);
		}
		return a.species < b.species;
	});
	return out;
}

std::string said(const Row &row) {
	static const std::map<char, std::string> PHASES{ { 's', "solid" }, { 'l', "liquid" }, { 'g', "gas" }, { 'a', "dissolved" } };
	std::string s = row.scientific.empty() ? std::string() : row.scientific + "; ";
	s += chem::written(row.formula) + "; " + PHASES.at(row.phase);
	for (size_t k = 0; k < row.labels.size(); ++k) {
		s += (k == 0 ? "; " : ", ") + row.labels[k];
	}
	return s;
}

} // namespace lab::compendium
