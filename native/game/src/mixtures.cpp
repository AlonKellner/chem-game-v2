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

std::string check_CV2(const chem::SpeciesTable &table, std::span<const Mixture> rows) {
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

std::optional<std::vector<Mixture>> read(std::string_view json, const chem::SpeciesTable &table, std::string &why) {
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
				q.fractions.push_back(Fraction{ f.at("species").get<std::string>(), f.at("x").get<double>() });
			}
			for (const nlohmann::json &o : p.value("omitted", nlohmann::json::array())) {
				q.omitted.push_back(Omitted{ o.at("constituent").get<std::string>(), o.at("x").get<double>() });
			}
			q.ignore = p.value("ignore", std::vector<std::string>());
			q.tolerance = p.value("tolerance", 0.0);
			q.total = p.value("total", 0.0);
			m.source = r.value("source", std::vector<std::string>());
			m.rule = r.at("rule").get<std::string>();
			rows.push_back(std::move(m));
		}
	} catch (const std::exception &e) {
		why = std::string("a row cannot be read: ") + e.what();
		return std::nullopt;
	}
	if (std::string cv2 = check_CV2(table, rows); !cv2.empty()) {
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
		} else if (m.kind == "gas") {
			const bool covered = !q.fractions.empty() && q.fractions.size() == m.components.size()
				&& std::all_of(q.fractions.begin(), q.fractions.end(), [&](const Fraction &f) { return part_of(m, "gas", f.species); });
			if (!covered || q.tolerance <= 0.0) {
				why = m.id + ": a gas's proportions give each component's fraction and a tolerance";
				return std::nullopt;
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
	double solutes_g = 0.0, named_mol = 0.0, named_g = 0.0;
	for (const Component &c : row.components) {
		if (c.part != "solute") {
			continue;
		}
		for (const std::string &form : dissolved_forms(table, c.species)) {
			const double mol = mol_of(contents, form, &table);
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
	if (named_g < TRACE_G || dissolved_g - solutes_g > std::max(TRACE_G, 0.01 * dissolved_g)) {
		return false; // the solute is a trace, or something else is dissolved too
	}
	const double value = p.basis == "molality" ? named_mol / (solvent_g * 1e-3) : named_g / (named_g + solvent_g);
	return (!p.min || value >= *p.min) && (!p.max || value <= *p.max);
}

bool recognizes_gas(const Mixture &row, const std::vector<SubstanceView> &contents, const chem::SpeciesTable &) {
	const Proportions &p = row.proportions;
	std::map<std::string, double> mol;
	double total_mol = 0.0, total_g = 0.0;
	for (const SubstanceView &s : contents) {
		if (s.wall || s.phase != 'g' || std::find(p.ignore.begin(), p.ignore.end(), s.species) != p.ignore.end()) {
			continue;
		}
		mol[s.species] += s.mol;
		total_mol += s.mol;
		total_g += s.g;
	}
	if (total_g < TRACE_G || total_mol <= 0.0) {
		return false;
	}
	double shares = 0.0, held = 0.0;
	for (const Fraction &f : p.fractions) {
		shares += f.x;
	}
	for (const Fraction &f : p.fractions) {
		const double x = mol[f.species] / total_mol;
		held += x;
		if (std::fabs(x - f.x / shares) > p.tolerance) {
			return false;
		}
	}
	return 1.0 - held <= p.tolerance; // nothing else beyond the tolerance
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
