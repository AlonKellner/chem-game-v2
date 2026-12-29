// The compendium's list (Stage 1277, GAME_SPEC §13.27): lab/compendium.hpp. The labels' rules are data/labels.json's,
// each worked out here from the species table's facts: the Gold Book's Brønsted acid and base [@iupac2025goldbook], by
// their conjugate pairs in the table's bases; the Red Book's salts, hydroxides, oxides, hydrates and collective names of
// the elements [@connelly2005red].
#include "lab/compendium.hpp"

#include "lab/a11y.hpp"
#include "lab/lab.hpp"
#include "lab/mixtures.hpp"
#include "lab/labels_data.hpp"
#include "lab/names.hpp"
#include "lab/search.hpp"

#include "chem/species.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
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
	return p == 's' ? 0 : p == 'l' ? 1 : p == 'g' ? 2 : p == 'a' ? 3 : 4;
}

// (Stage 1581) a row's keywords: its names' words, its formula, its labels
std::vector<std::string> row_keys(const Row &r) {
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
	return keys;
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

std::string check_LB1_rows(const chem::SpeciesTable &table, std::span<const Row> rows) {
	for (const Row &r : rows) {
		const Substance *s = substance_of(table, r.species);
		if (s == nullptr) {
			return "LB1: row " + r.species + " is no page's";
		}
		const std::vector<std::string> ruled = substance_labels(table, *s);
		for (const std::string &l : r.labels) {
			if (std::find(ruled.begin(), ruled.end(), l) == ruled.end()) {
				return "LB1: " + r.species + " is shown as \"" + l + "\", which no rule of data/labels.json gives any species of its substance";
			}
		}
		for (const std::string &l : ruled) {
			if (std::find(r.labels.begin(), r.labels.end(), l) == r.labels.end()) {
				return "LB1: " + r.species + " is not shown as \"" + l + "\", which its rule gives a species of its substance";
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

bool Memory::meet_mixture(std::string_view id) {
	return mixtures::find(id) != nullptr && met_mixtures.insert(std::string(id)).second;
}

std::vector<const mixtures::Mixture *> mixtures_in(const std::vector<SubstanceView> &contents, const chem::SpeciesTable &table) {
	std::vector<const mixtures::Mixture *> out;
	for (const mixtures::Mixture &m : mixtures::all()) {
		if (mixtures::recognizes(m, contents, table)) {
			out.push_back(&m);
		}
	}
	return out;
}

std::vector<const mixtures::Mixture *> mixtures_met(const Memory &memory) {
	std::vector<const mixtures::Mixture *> out;
	for (const mixtures::Mixture &m : mixtures::all()) {
		if (memory.met_mixtures.count(m.id) != 0) {
			out.push_back(&m);
		}
	}
	return out;
}

std::vector<const mixtures::Mixture *> mixtures_with(const chem::SpeciesTable &table, const Memory &memory, std::string_view species) {
	const Substance *whole = substance_of(table, species);
	std::vector<const mixtures::Mixture *> out;
	for (const mixtures::Mixture *m : mixtures_met(memory)) {
		if (std::any_of(m->components.begin(), m->components.end(), [&](const mixtures::Component &c) {
			    return c.species == species || (whole != nullptr && std::find(whole->species.begin(), whole->species.end(), c.species) != whole->species.end());
		    })) {
			out.push_back(m);
		}
	}
	return out;
}

std::string check_CV3(const Memory &memory, std::span<const std::string> listed) {
	std::set<std::string> seen;
	for (const std::string &id : listed) {
		if (mixtures::find(id) == nullptr) {
			return "CV3: " + id + " is listed and is no row of data/mixtures.json";
		}
		if (memory.met_mixtures.count(id) == 0) {
			return "CV3: " + id + " is listed and is not met";
		}
		if (!seen.insert(id).second) {
			return "CV3: " + id + " is listed twice";
		}
	}
	return {};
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
		r.state = r.phase;
		r.letter = !r.first.empty() && std::isalpha(static_cast<unsigned char>(r.first[0])) ? static_cast<char>(std::toupper(static_cast<unsigned char>(r.first[0]))) : '#';
		r.labels = labels_of(table, species);
		const bool element = std::find(r.labels.begin(), r.labels.end(), "element") != r.labels.end();
		const bool passes = filter <= 0 || (filter == 1 && r.phase == 's') || (filter == 2 && r.phase == 'l') || (filter == 3 && r.phase == 'g') || (filter == 4 && r.phase == 'a') ||
				(filter == 5 && element);
		if (!passes || (!label.empty() && std::find(r.labels.begin(), r.labels.end(), label) == r.labels.end())) {
			continue;
		}
		const std::vector<std::string> keys = row_keys(r);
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

// (Stage 1581, review) the facet of a row of SPECIES of the substance S: the substance's state at 25 C, but `a` (in solution) where the row's
// species is the dissolved one (hydrochloric acid, ammonia's solution: a gas's own solution is no gas), whatever the substance's dry state
static char row_state(const chem::SpeciesTable &table, const Substance &s, std::string_view species) {
	return table.species(table.find(species)).phase == chem::Phase::Aqueous ? 'a' : s.state;
}

std::vector<Row> compound_rows(const chem::SpeciesTable &table, const std::set<std::string> &met, std::string_view query, int state, std::string_view label, bool ions) {
	std::map<const Substance *, std::vector<Row>> members; // by its page, the rows of its species met
	for (Row &r : rows(table, met)) {
		const Substance *s = substance_of(table, r.species);
		if (s == nullptr || s->kind == Kind::Element || s->kind == Kind::None || (s->kind == Kind::Ion && !ions)) {
			continue;
		}
		members[s].push_back(std::move(r));
	}
	std::vector<Row> out;
	for (auto &[s, met_rows] : members) {
		// (Stage 1581, review) the row is the species of the substance met that stands for it: the one of its state at 25 C where it is met, else the
		// first met; its name, mark and words are that species' own (steam met alone: "water vapour", a gas), and the substance's state is the facet's
		const auto rank = [&](const std::string &species) { return species == s->state_species ? -1 : static_cast<int>(std::find(s->species.begin(), s->species.end(), species) - s->species.begin()); };
		Row r = met_rows.front();
		for (const Row &m : met_rows) {
			r = rank(m.species) < rank(r.species) ? m : r;
		}
		r.state = row_state(table, *s, r.species); // (the state at 25 C, not this species' own; a solution's row: in solution)
		// (review) a substance has the labels of any of its species (COMPENDIUM_VIEWS.md §2): ammonia gas is a base for ammonia's solution
		r.labels = substance_labels(table, *s);
		if (!label.empty() && std::find(r.labels.begin(), r.labels.end(), label) == r.labels.end()) {
			continue;
		}
		// (review) a search finds the row by any name of a species met, not only the name it stands under (ice, steam)
		std::vector<std::string> keys = row_keys(r);
		for (const Row &m : met_rows) {
			for (std::string &w : row_keys(m)) {
				keys.push_back(std::move(w));
			}
		}
		if (!search::matches(query, keys)) {
			continue;
		}
		if (state <= 0 || (state == 1 && r.state == 's') || (state == 2 && r.state == 'l') || (state == 3 && r.state == 'g') || (state == 4 && r.state == 'a')) {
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

std::string check_CV1_rows(const chem::SpeciesTable &table, std::span<const Row> rows, bool ions) {
	std::set<const Substance *> seen;
	for (const Row &r : rows) {
		const Substance *s = substance_of(table, r.species);
		if (s == nullptr) {
			return "CV1: row " + r.species + " is no page's";
		}
		if (s->kind != Kind::Compound && !(s->kind == Kind::Ion && ions)) {
			return std::string("CV1: row ") + r.species + " is a " + kind_word(s->kind) + ", which the compounds' list does not hold";
		}
		if (!seen.insert(s).second) {
			return "CV1: the substance of " + r.species + " has two rows";
		}
		if (r.state != row_state(table, *s, r.species)) {
			return "CV1: row " + r.species + " is not at its substance's state at 25 C (or in solution, where its species is dissolved)";
		}
	}
	return {};
}

std::vector<std::string> simple_met(const chem::SpeciesTable &table, const std::set<std::string> &met, std::string_view symbol) {
	std::vector<std::string> out;
	for (const Substance *s : simple_substances(table, symbol)) {
		for (const std::string &species : s->species) {
			if (met.count(species) != 0) {
				out.push_back(species);
				break;
			}
		}
	}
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

// ---- the substance and its kind (Stage 1563)

namespace {

int elements_of(const chem::SpeciesTable &table, const chem::SpeciesDef &d, int *which = nullptr) {
	int n = 0;
	for (int e = 0; e < table.element_count(); ++e) {
		if (d.atoms[static_cast<size_t>(e)] != 0) {
			++n;
			if (which != nullptr) {
				*which = e;
			}
		}
	}
	return n;
}

int element_index(const chem::SpeciesTable &table, std::string_view symbol) {
	for (int e = 0; e < table.element_count(); ++e) {
		if (table.element(e).symbol == symbol) {
			return e;
		}
	}
	return -1;
}

Kind kind_by(const chem::SpeciesTable &table, const chem::SpeciesDef &d) {
	if (d.charge != 0) {
		return Kind::Ion;
	}
	const int n = elements_of(table, d);
	return n == 1 ? Kind::Element : n >= 2 ? Kind::Compound : Kind::None;
}

std::string slug(std::string_view words) {
	std::string out;
	for (const char c : words) {
		const bool word = std::isalnum(static_cast<unsigned char>(c)) != 0;
		if (word) {
			out += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
		} else if (!out.empty() && out.back() != '_') {
			out += '_';
		}
	}
	while (!out.empty() && out.back() == '_') {
		out.pop_back();
	}
	return out;
}

char phase_char(chem::Phase p) {
	return p == chem::Phase::Solid ? 's' : p == chem::Phase::Liquid ? 'l' : p == chem::Phase::Gas ? 'g' : 'a';
}

struct Made {
	std::vector<Substance> pages;
	std::map<std::string, size_t> of; // a species' page
};

// (Stage 1581, review) whether the table can tell the stable phase of a substance's lowest-Gibbs dry species at 25 C and 1 bar: an
// element's stable form is its standard state, the row whose enthalpy of formation is zero (bromine's vapour, 30.9 kJ/mol, is not it: the
// table has no liquid, and a vapour can exist at 25 C without being the stable phase there); a compound's rows are told by their Gibbs
// energies where it has two or more, and a lone dry row by its declared phase (a lone solid, liquid or gas row is the table's own
// statement, as carbon dioxide's gas is)
bool state_told(const chem::SpeciesTable &table, const Substance &s) {
	const chem::SpeciesDef &d = table.species(table.find(s.state_species));
	return !(s.kind == Kind::Element && d.has_thermo && std::fabs(d.hf) >= 1e-9);
}

// the pages: the species folded by name and formula, each page's kind and state at 25 C
Made make_pages(const chem::SpeciesTable &table) {
	// folded by (scientific name, formula): data/names.json's rows say what is one substance, the table's formula says
	// which of a name's species are of one formula unit
	std::map<std::pair<std::string, std::string>, Substance> folded;
	for (const chem::SpeciesDef &d : table.all_species()) {
		if (d.wall) {
			continue;
		}
		const SubstanceName *name = name_of(d.id);
		const std::string scientific = name != nullptr ? name->scientific : a11y::words_of(d.id);
		Substance &s = folded[{ scientific, std::string(d.formula) }];
		s.scientific = scientific;
		s.formula = std::string(d.formula);
		s.species.emplace_back(d.id);
		s.kind = kind_by(table, d);
		if (s.kind == Kind::Element) {
			int e = -1;
			elements_of(table, d, &e);
			s.element = std::string(table.element(e).symbol);
		}
	}
	Made out;
	std::map<std::string, int> clashes;
	for (const auto &[k, s] : folded) {
		++clashes[slug(s.scientific)];
	}
	for (auto &[k, s] : folded) {
		s.key = slug(s.scientific);
		if (clashes[s.key] > 1) {
			s.key += "_" + slug(s.formula);
		}
		std::sort(s.species.begin(), s.species.end(), [&](const std::string &a, const std::string &b) {
			const int pa = phase_rank(phase_char(table.species(table.find(a)).phase)), pb = phase_rank(phase_char(table.species(table.find(b)).phase));
			return pa != pb ? pa < pb : a < b;
		});
		// the state at 25 C: of the species not dissolved, the lowest standard Gibbs energy; the declared phase of the first
		// where none has thermo
		std::string best, first_dry, first_wet;
		double lowest = 0.0;
		for (const std::string &id : s.species) {
			const chem::SpeciesDef &d = table.species(table.find(id));
			if (d.phase == chem::Phase::Aqueous) {
				first_wet = first_wet.empty() ? id : first_wet;
				continue;
			}
			first_dry = first_dry.empty() ? id : first_dry;
			double g = 0.0;
			if (standard_gibbs(table, id, ROOM_KELVIN, g) && (best.empty() || g < lowest)) {
				best = id;
				lowest = g;
			}
		}
		s.state_species = !best.empty() ? best : !first_dry.empty() ? first_dry : first_wet;
		s.state = phase_char(table.species(table.find(s.state_species)).phase);
		if (s.state != 'a' && !state_told(table, s)) {
			s.state = 'n'; // (Stage 1581, review) the table cannot tell the stable phase: none is told
		}
		out.pages.push_back(std::move(s));
	}
	std::sort(out.pages.begin(), out.pages.end(), [](const Substance &a, const Substance &b) { return a.key < b.key; });
	for (size_t k = 0; k < out.pages.size(); ++k) {
		for (const std::string &id : out.pages[k].species) {
			out.of[id] = k;
		}
	}
	return out;
}

const Made &made(const chem::SpeciesTable &table) {
	static std::mutex lock;
	static std::map<uint64_t, Made> kept;
	const std::lock_guard<std::mutex> held(lock);
	auto it = kept.find(table.serial());
	if (it == kept.end()) {
		it = kept.emplace(table.serial(), make_pages(table)).first;
	}
	return it->second;
}

} // namespace

const char *kind_word(Kind kind) {
	return kind == Kind::Element ? "element" : kind == Kind::Compound ? "compound" : kind == Kind::Ion ? "ion" : "none";
}

Kind kind_of(const chem::SpeciesTable &table, std::string_view species) {
	const chem::SpeciesId id = table.find(species);
	return table.has(id) ? kind_by(table, table.species(id)) : Kind::None;
}

bool standard_gibbs(const chem::SpeciesTable &table, std::string_view species, double kelvin, double &joules_per_mol) {
	const chem::SpeciesId id = table.find(species);
	if (!table.has(id) || !table.species(id).has_thermo) {
		return false;
	}
	const chem::SpeciesDef &d = table.species(id);
	joules_per_mol = d.hf - kelvin * d.s0;
	return true;
}

const std::vector<Substance> &substances(const chem::SpeciesTable &table) {
	return made(table).pages;
}

std::vector<std::string> substance_labels(const chem::SpeciesTable &table, const Substance &s) {
	std::vector<std::string> out;
	for (const LabelRule &rule : label_rules()) { // in the rules' order
		for (const std::string &species : s.species) {
			const std::vector<std::string> own = labels_of(table, species);
			if (std::find(own.begin(), own.end(), rule.id) != own.end()) {
				out.push_back(rule.id);
				break;
			}
		}
	}
	return out;
}

bool kept_only_dissolved(const chem::SpeciesTable &table, const Substance &s) {
	if (s.state != 'a' || s.kind == Kind::Ion) {
		return false;
	}
	// a formula plus water of crystallisation: F, then "." and an optional count and "H2O"
	const auto hydrate_of = [&](std::string_view formula) {
		if (formula == s.formula) {
			return true;
		}
		if (formula.size() <= s.formula.size() + 1 || formula.compare(0, s.formula.size(), s.formula) != 0 || formula[s.formula.size()] != '.') {
			return false;
		}
		std::string_view water = formula.substr(s.formula.size() + 1);
		while (!water.empty() && std::isdigit(static_cast<unsigned char>(water.front())) != 0) {
			water.remove_prefix(1);
		}
		return water == "H2O";
	};
	for (const chem::SpeciesDef &d : table.all_species()) {
		if (!d.wall && d.phase != chem::Phase::Aqueous && hydrate_of(d.formula)) {
			return false;
		}
	}
	return true;
}

const Substance *substance_of(const chem::SpeciesTable &table, std::string_view species) {
	const Made &m = made(table);
	const auto it = m.of.find(std::string(species));
	return it == m.of.end() ? nullptr : &m.pages[it->second];
}

std::vector<const Substance *> simple_substances(const chem::SpeciesTable &table, std::string_view symbol) {
	std::vector<const Substance *> out;
	for (const Substance &s : made(table).pages) {
		if (s.kind == Kind::Element && s.element == symbol) {
			out.push_back(&s);
		}
	}
	return out;
}

std::vector<std::pair<std::string, Kind>> kinds_of(const chem::SpeciesTable &table) {
	std::vector<std::pair<std::string, Kind>> out;
	for (const chem::SpeciesDef &d : table.all_species()) {
		out.emplace_back(std::string(d.id), kind_by(table, d));
	}
	return out;
}

std::string check_CV1(const chem::SpeciesTable &table, std::span<const std::pair<std::string, Kind>> kinds, std::span<const Substance> pages) {
	std::map<std::string, Kind> given;
	for (const auto &[species, kind] : kinds) {
		if (!given.emplace(species, kind).second) {
			return "CV1: " + species + " is given two kinds";
		}
	}
	// each species once, the kind its atoms and charge give it (written here from the atoms again, apart from kind_of)
	for (const chem::SpeciesDef &d : table.all_species()) {
		const auto it = given.find(std::string(d.id));
		if (it == given.end()) {
			return "CV1: " + std::string(d.id) + " has no kind";
		}
		int atoms = 0;
		for (int e = 0; e < table.element_count(); ++e) {
			atoms += d.atoms[static_cast<size_t>(e)] != 0 ? 1 : 0;
		}
		const Kind want = d.charge != 0 ? Kind::Ion : atoms == 1 ? Kind::Element : atoms >= 2 ? Kind::Compound : Kind::None;
		if (it->second != want || want == Kind::None) {
			return "CV1: " + std::string(d.id) + " is given the kind \"" + kind_word(it->second) + "\", its atoms and charge give it \"" + kind_word(want) + "\"";
		}
	}
	// the pages: each substance's species of its kind, an element's simple substance neutral and of its element alone
	for (const Substance &s : pages) {
		for (const std::string &id : s.species) {
			const auto it = given.find(id);
			const chem::SpeciesId at = table.find(id);
			if (it == given.end() || !table.has(at)) {
				return "CV1: " + s.key + " holds " + id + ", which the table has not";
			}
			if (it->second != s.kind) {
				return "CV1: " + s.key + " is a " + kind_word(s.kind) + " and holds " + id + ", a " + kind_word(it->second);
			}
			const chem::SpeciesDef &d = table.species(at);
			if (s.kind == Kind::Element && (d.charge != 0 || s.element.empty() || element_index(table, s.element) < 0 || d.atoms[static_cast<size_t>(element_index(table, s.element))] == 0)) {
				return "CV1: " + s.key + " is an element's simple substance and holds " + id + ", which is not neutral and of " + s.element + " alone";
			}
		}
		if (s.kind != Kind::Element && !s.element.empty()) {
			return "CV1: " + s.key + " is no element's simple substance and names an element";
		}
	}
	return {};
}

std::string check_CV5(const chem::SpeciesTable &table, std::span<const Substance> pages) {
	std::set<std::pair<std::string, std::string>> names;
	std::set<std::string> held;
	for (const Substance &s : pages) {
		if (!names.emplace(s.scientific, s.formula).second) {
			return "CV5: two pages share the name \"" + s.scientific + "\" and the formula " + s.formula;
		}
		bool listed = false, wet_only = true;
		double lowest = 0.0;
		bool any = false;
		for (const std::string &id : s.species) {
			if (!held.insert(id).second) {
				return "CV5: " + id + " is on two pages";
			}
			const chem::SpeciesId at = table.find(id);
			if (!table.has(at) || std::string(table.species(at).formula) != s.formula) {
				return "CV5: " + s.key + " holds " + id + ", which is not of its formula " + s.formula;
			}
			const SubstanceName *name = name_of(id);
			if ((name != nullptr ? name->scientific : a11y::words_of(id)) != s.scientific) {
				return "CV5: " + s.key + " holds " + id + ", which is not of its name";
			}
			listed = listed || id == s.state_species;
			if (table.species(at).phase != chem::Phase::Aqueous) {
				wet_only = false;
			}
		}
		if (!listed) {
			return "CV5: " + s.key + "'s state at 25 C is " + s.state_species + ", none of its species";
		}
		const chem::SpeciesId state = table.find(s.state_species);
		if (s.state == 'n') {
			if (wet_only || state_told(table, s)) {
				return "CV5: " + s.key + " is given no state at 25 C, which the table can tell";
			}
		} else if (s.state != phase_char(table.species(state).phase) || (s.state == 'a') != wet_only) {
			return "CV5: " + s.key + " is said to be \"" + std::string(1, s.state) + "\", which its state species' phase and its other species do not make it";
		} else if (!state_told(table, s)) {
			return "CV5: " + s.key + " is told to be " + std::string(1, s.state) + " at 25 C, which the table cannot tell (an element not in its standard state)";
		}
		double mine = 0.0;
		const bool has_mine = standard_gibbs(table, s.state_species, ROOM_KELVIN, mine);
		for (const std::string &id : s.species) {
			double g = 0.0;
			if (table.species(table.find(id)).phase == chem::Phase::Aqueous || !standard_gibbs(table, id, ROOM_KELVIN, g)) {
				continue;
			}
			lowest = any ? std::min(lowest, g) : g;
			any = true;
		}
		if (any && (!has_mine || mine > lowest + 1e-9)) {
			return "CV5: " + s.key + "'s state at 25 C is " + s.state_species + ", but another of its species has a lower Gibbs energy";
		}
	}
	for (const chem::SpeciesDef &d : table.all_species()) {
		if (!d.wall && held.count(std::string(d.id)) == 0) {
			return "CV5: " + std::string(d.id) + " is on no page";
		}
	}
	return {};
}

} // namespace lab::compendium
