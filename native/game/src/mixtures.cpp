// The named mixtures (Stage 1622): lab/mixtures.hpp.
#include "lab/mixtures.hpp"

#include "lab/conditions.hpp"
#include "lab/lab.hpp"
#include "lab/mixtures_data.hpp"
#include "lab/names.hpp"
#include "lab/tables.hpp"

#include "chem/species.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <stdexcept>

namespace lab::mixtures {

namespace {

bool is_species(const chem::SpeciesTable &table, std::string_view id) {
	return table.has(table.find(id));
}

bool part_of(const Mixture &row, std::string_view part, std::string_view species) {
	return std::any_of(row.components.begin(), row.components.end(), [&](const Component &c) { return c.part == part && c.species == species; });
}

// the dissolved forms of a component (§13.27's one substance in its states): its substance's species that are dissolved
std::vector<std::string> dissolved_forms(const chem::SpeciesTable &table, const std::string &species) {
	std::vector<std::string> ids{ species };
	if (const SubstanceName *name = name_of(species)) {
		ids = name->species;
	}
	std::vector<std::string> out;
	for (const std::string &id : ids) {
		if (is_species(table, id) && table.species(table.find(id)).phase == chem::Phase::Aqueous) {
			out.push_back(id);
		}
	}
	return out;
}

double molar_g(const chem::SpeciesTable &table, const std::string &id) {
	return static_cast<double>(table.molar_mass_ug(table.find(id))) * 1e-6;
}

} // namespace

std::string check_CV2(const chem::SpeciesTable &table, std::span<const Mixture> rows, const std::set<std::string> *works) {
	std::set<std::string> ids;
	for (const Mixture &m : rows) {
		if (m.id.empty()) {
			return "CV2: a mixture has no id";
		}
		if (!ids.insert(m.id).second) {
			return "CV2: " + m.id + " is the id of two mixtures";
		}
		if (is_species(table, m.id)) {
			return "CV2: " + m.id + " is a species' id, a mixture is none";
		}
		if (m.source.empty() || std::any_of(m.source.begin(), m.source.end(), [](const std::string &s) { return s.empty(); })) {
			return "CV2: " + m.id + " has no source";
		}
		if (works != nullptr) {
			for (const std::string &w : m.source) {
				if (works->count(w) == 0) {
					return "CV2: " + m.id + " has the source " + w + ", which data/references.json lacks";
				}
			}
		}
		if (m.components.size() < 2) {
			return "CV2: " + m.id + " has " + std::to_string(m.components.size()) + " component" + (m.components.size() == 1 ? "" : "s") + ", a mixture has two or more";
		}
		for (const Component &c : m.components) {
			if (!is_species(table, c.species)) {
				return "CV2: " + m.id + " has the component " + c.species + ", which the table lacks";
			}
		}
	}
	return {};
}

std::optional<std::vector<Mixture>> read(std::string_view json, const chem::SpeciesTable &table, std::string &why, const std::set<std::string> *works) {
	std::vector<Mixture> rows;
	try {
		const nlohmann::json file = nlohmann::json::parse(json);
		if (file.at("format").get<std::string>() != "chem-mixtures/1") {
			why = "not chem-mixtures/1";
			return std::nullopt;
		}
		for (const nlohmann::json &r : file.at("mixtures")) {
			Mixture m;
			m.id = r.at("id").get<std::string>();
			m.everyday = r.value("everyday", std::string());
			m.scientific = r.at("scientific").get<std::string>();
			m.kind = r.at("kind").get<std::string>();
			for (const nlohmann::json &c : r.at("components")) {
				m.components.push_back(Component{ c.at("species").get<std::string>(), c.at("part").get<std::string>() });
			}
			const nlohmann::json &p = r.at("proportions");
			Proportions &q = m.proportions;
			q.solute = p.value("solute", std::string());
			q.basis = p.value("basis", std::string());
			if (p.contains("min")) {
				q.min = p.at("min").get<double>();
			}
			if (p.contains("max")) {
				q.max = p.at("max").get<double>();
			}
			for (const nlohmann::json &f : p.value("fractions", nlohmann::json::array())) {
				q.fractions.push_back(Fraction{ f.at("species").get<std::string>(), f.at("x").get<double>(), f.at("tolerance").get<double>() });
			}
			for (const nlohmann::json &o : p.value("omitted", nlohmann::json::array())) {
				q.omitted.push_back(Omitted{ o.at("constituent").get<std::string>(), o.at("x").get<double>() });
			}
			q.ignore = p.value("ignore", std::vector<std::string>());
			q.ignored_at_most = p.value("ignored_at_most", 1.0);
			q.foreign = p.value("foreign", 0.0);
			q.total = p.value("total", 0.0);
			m.source = r.value("source", std::vector<std::string>());
			m.rule = r.at("rule").get<std::string>();
			rows.push_back(std::move(m));
		}
	} catch (const std::exception &e) {
		why = std::string("a row cannot be read: ") + e.what();
		return std::nullopt;
	}
	if (std::string cv2 = check_CV2(table, rows, works); !cv2.empty()) {
		why = cv2;
		return std::nullopt;
	}
	for (const Mixture &m : rows) { // each kind's proportions as its recognizer reads them
		const Proportions &q = m.proportions;
		if (m.kind == "solution") {
			if (std::none_of(m.components.begin(), m.components.end(), [](const Component &c) { return c.part == "solvent"; })) {
				why = m.id + ": a solution has a solvent";
				return std::nullopt;
			}
			if (!part_of(m, "solute", q.solute) || (q.basis != "mass_fraction" && q.basis != "molality") || (!q.min && !q.max)) {
				why = m.id + ": a solution's proportions name a solute among its components, a basis (mass_fraction or molality) and a bound";
				return std::nullopt;
			}
			if (q.min && q.max && *q.min > *q.max) {
				why = m.id + ": a solution's lower end " + std::to_string(*q.min) + " is above its upper end " + std::to_string(*q.max);
				return std::nullopt;
			}
			if (dissolved_forms(table, q.solute).empty()) {
				why = m.id + ": its solute " + q.solute + " has no dissolved form (a species of its substance in data/names.json that is dissolved), so no vessel can hold it dissolved";
				return std::nullopt;
			}
			std::set<std::string> listed;
			for (const Component &c : m.components) {
				const bool part = c.part == "solvent" || c.part == "solute";
				if (!part || !listed.insert(c.species).second) {
					why = m.id + ": a solution's components are each a solvent or a solute, each substance once (" + c.species + (part ? " is listed twice)" : " is a " + c.part + ")");
					return std::nullopt;
				}
			}
			if (q.foreign <= 0.0 || q.foreign >= 1.0) {
				why = m.id + ": a solution's proportions give `foreign`, the share of the dissolved mass that may be none of its solutes, between 0 and 1";
				return std::nullopt;
			}
		} else if (m.kind == "gas") {
			std::set<std::string> given;
			bool each = !q.fractions.empty();
			for (const Fraction &f : q.fractions) {
				each = each && given.insert(f.species).second && part_of(m, "gas", f.species) && f.x > 0.0 && f.tolerance > 0.0 && f.tolerance < 1.0; // (at 1 or more a component wholly absent would pass)
			}
			if (!each || given.size() != m.components.size() || q.foreign <= 0.0 || q.foreign >= 1.0 || std::any_of(m.components.begin(), m.components.end(), [](const Component &c) { return c.part != "gas"; })) {
				why = m.id + ": a gas's proportions give each of its components' fraction once, with a tolerance between 0 and 1, and `foreign` between 0 and 1";
				return std::nullopt;
			}
			// the source's own sum (the paper's text) holds: the shares and what is omitted add to `total`; each omitted constituent is named once, its share above 0
			double sum = 0.0;
			std::set<std::string> left;
			for (const Fraction &f : q.fractions) {
				sum += f.x;
			}
			for (const Omitted &o : q.omitted) {
				sum += o.x;
				if (o.constituent.empty() || o.x <= 0.0 || !left.insert(o.constituent).second) {
					why = m.id + ": an omitted constituent (" + o.constituent + ") is named once with a share above 0";
					return std::nullopt;
				}
			}
			if (q.total <= 0.0 || std::fabs(sum - q.total) > 1e-6) {
				why = m.id + ": a gas's proportions give `total`, the source's own sum of its fractions and what is omitted, which they add to within 1e-6 (they add to " + std::to_string(sum) + ", total is " + std::to_string(q.total) + ")";
				return std::nullopt;
			}
			if (q.ignored_at_most <= 0.0 || q.ignored_at_most > 1.0) {
				why = m.id + ": a gas's `ignored_at_most` lies above 0 and at most 1";
				return std::nullopt;
			}
			for (const std::string &g : q.ignore) {
				if (!is_species(table, g)) {
					why = m.id + ": it ignores " + g + ", which the table lacks";
					return std::nullopt;
				}
			}
		} else {
			why = m.id + ": no kind \"" + m.kind + "\"";
			return std::nullopt;
		}
	}
	return rows;
}

const std::vector<Mixture> &all() {
	static const std::vector<Mixture> made = [] {
		std::string why;
		std::optional<std::vector<Mixture>> rows = read(mixtures_data::MIXTURES_JSON, builtin_table(), why);
		if (!rows) {
			throw std::runtime_error("data/mixtures.json: " + why);
		}
		return std::move(*rows);
	}();
	return made;
}

const Mixture *find(std::string_view id) {
	for (const Mixture &m : all()) {
		if (m.id == id) {
			return &m;
		}
	}
	return nullptr;
}

bool recognizes_solution(const Mixture &row, const std::vector<SubstanceView> &contents, const chem::SpeciesTable &table) {
	const Proportions &p = row.proportions;
	double solvent_g = 0.0;
	for (const SubstanceView &s : contents) {
		if (s.wall || s.phase != 'l' || s.g < TRACE_G) {
			continue;
		}
		if (!part_of(row, "solvent", s.species)) {
			return false; // a liquid that is not the solvent
		}
		solvent_g += s.g;
	}
	if (solvent_g <= 0.0) {
		return false;
	}
	// (Stage 1704) each solute's formula units from the dissolved matter LEFT by the solutes before it, in the row's order: two salts that share an
	// ion (sodium and potassium chloride) are not each read from the whole dissolved matter, which counts the shared ion twice
	std::vector<std::pair<chem::SpeciesId, double>> left;
	for (const SubstanceView &s : contents) {
		if (!s.wall && s.phase == 'a') {
			left.emplace_back(table.find(s.species), s.mol);
		}
	}
	double solutes_g = 0.0, named_mol = 0.0, named_g = 0.0;
	for (const Component &c : row.components) {
		if (c.part != "solute") {
			continue;
		}
		for (const std::string &form : dissolved_forms(table, c.species)) {
			const chem::SpeciesId id = table.find(form);
			double mol = 0.0;
			if (table.species(id).retired) { // a formula unit, read from its ions
				mol = chem::formula_units(table, left, id);
				for (const auto &[part, count] : table.as_species(id)) { // taken off what the next solute may read (the ion species the unit names only: formula_units counts by masters, so a unit whose ions are held as other species is taken off in part; no row has two such solutes, Stage 1704)
					for (auto &[species, have] : left) {
						if (species == part) {
							have = std::max(0.0, have - mol * static_cast<double>(count));
						}
					}
				}
			} else {
				for (auto &[species, have] : left) {
					if (species == id) {
						mol += have;
						have = 0.0;
					}
				}
			}
			solutes_g += mol * molar_g(table, form);
			if (c.species == p.solute) {
				named_mol += mol;
				named_g += mol * molar_g(table, form);
			}
		}
	}
	double dissolved_g = 0.0;
	for (const SubstanceView &s : contents) {
		dissolved_g += !s.wall && s.phase == 'a' ? s.g : 0.0;
	}
	if (named_g < TRACE_G || dissolved_g - solutes_g > std::max(TRACE_G, p.foreign * dissolved_g)) {
		return false; // the solute is a trace, or something else is dissolved too
	}
	const double value = p.basis == "molality" ? named_mol / (solvent_g * 1e-3) : named_g / (named_g + solvent_g);
	return (!p.min || value >= *p.min) && (!p.max || value <= *p.max);
}

bool recognizes_gas(const Mixture &row, const std::vector<SubstanceView> &contents, const chem::SpeciesTable &) {
	const Proportions &p = row.proportions;
	std::map<std::string, double> mol;
	double total_mol = 0.0, total_g = 0.0, ignored_mol = 0.0;
	for (const SubstanceView &s : contents) {
		if (s.wall || s.phase != 'g') {
			continue;
		}
		if (std::find(p.ignore.begin(), p.ignore.end(), s.species) != p.ignore.end()) {
			ignored_mol += s.mol;
			continue;
		}
		mol[s.species] += s.mol;
		total_mol += s.mol;
		total_g += s.g;
	}
	if (total_g < TRACE_G || total_mol <= 0.0 || ignored_mol > p.ignored_at_most * (ignored_mol + total_mol)) {
		return false; // (Stage 1704) a gas that is mostly the ignored one (steam) is that, whatever air is left in it
	}
	double shares = 0.0, held = 0.0;
	for (const Fraction &f : p.fractions) {
		shares += f.x;
	}
	for (const Fraction &f : p.fractions) {
		const double x = mol[f.species] / total_mol;
		held += x;
		const double share = f.x / shares;
		if (std::fabs(x - share) > f.tolerance * share) {
			return false; // a share beyond its own relative tolerance, a small one judged as a small one
		}
	}
	return 1.0 - held <= p.foreign; // nothing else beyond what the row allows
}

bool recognizes(const Mixture &row, const std::vector<SubstanceView> &contents, const chem::SpeciesTable &table) {
	if (row.kind == "solution") {
		return recognizes_solution(row, contents, table);
	}
	return row.kind == "gas" && recognizes_gas(row, contents, table);
}

std::vector<std::string> links(const Mixture &row) {
	std::vector<std::string> out;
	for (const Component &c : row.components) {
		out.push_back(c.species);
	}
	return out;
}

} // namespace lab::mixtures
