// The notebook's acid chart (Stage 1368, GAME_SPEC §13.30; lab/acid_chart.hpp): each acid and base of the tables, its
// forms' shares against pH, made from the engine's own equilibria and free energies at build, read in play.
#include "lab/acid_chart.hpp"

#include "lab/acid_chart_data.hpp"
#include "lab/names.hpp"

#include "chem/math.hpp"
#include "chem/optics.hpp"
#include "chem/species.hpp"
#include "chem/thermo.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>

namespace lab {

namespace {

using chem::Phase;
using chem::Reaction;
using chem::SpeciesDef;
using chem::SpeciesId;
using chem::SpeciesTable;

// the solvent and its ions, which a step's terms may hold besides its two forms
enum class Part { Other, Water, Proton, Hydroxide };
Part part_of(const SpeciesDef &d, const SpeciesTable &table) {
	int h = 0, o = 0, rest = 0;
	for (int e = 0; e < table.element_count(); ++e) {
		const int n = d.atoms[static_cast<size_t>(e)];
		const std::string_view s = table.element(e).symbol;
		(s == "H" ? h : s == "O" ? o : rest) += n;
	}
	if (rest != 0) {
		return Part::Other;
	}
	if (d.phase == Phase::Liquid && h == 2 && o == 1 && d.charge == 0) {
		return Part::Water;
	}
	if (d.phase == Phase::Aqueous && h == 1 && o == 0 && d.charge == 1) {
		return Part::Proton;
	}
	if (d.phase == Phase::Aqueous && h == 1 && o == 1 && d.charge == -1) {
		return Part::Hydroxide;
	}
	return Part::Other;
}

// the elements the tables hold as a bare cation of one atom (Na+, Cu+2): a metal's (as the metal chart's rows)
std::set<int> metal_elements(const SpeciesTable &table) {
	std::set<int> out;
	for (int32_t s = 0; s < table.species_count(); ++s) {
		const SpeciesDef &d = table.species(SpeciesId{ s });
		if (d.phase != Phase::Aqueous || d.charge <= 0) {
			continue;
		}
		int element = -1, atoms = 0;
		for (int e = 0; e < table.element_count(); ++e) {
			if (d.atoms[static_cast<size_t>(e)] != 0) {
				element = e;
				atoms += d.atoms[static_cast<size_t>(e)];
			}
		}
		if (atoms == 1 && table.element(element).symbol != "H") {
			out.insert(element);
		}
	}
	return out;
}

// a species' standard free energy at 25 °C, J/mol (its formation enthalpy and entropy: the engine's own potentials at
// T0, where its constant heat capacity adds nothing)
double gibbs(const SpeciesDef &d) {
	return d.hf - chem::T0 * d.s0;
}

double rounded(double v, double per) {
	return std::round(v * per) / per;
}

// "H2PO4-1" written as a reader writes it: "H2PO4-", "HPO4 2-"
std::string formula_said(std::string_view formula) {
	return chem::written(formula);
}

std::string number(double v, const char *format) {
	char text[32];
	std::snprintf(text, sizeof text, format, v);
	return text;
}

// "a, b and c"
std::string listed(const std::vector<std::string> &parts) {
	std::string out;
	for (size_t k = 0; k < parts.size(); ++k) {
		out += (k == 0 ? "" : k + 1 == parts.size() ? " and " : ", ") + parts[k];
	}
	return out;
}

} // namespace

std::string_view builtin_acid_constants() {
	return acid_chart_data::ACID_CONSTANTS_JSON;
}

bool make_acid_chart(const SpeciesTable &table, std::span<const Reaction> reactions, std::string_view measured, AcidChart &out, std::string &why) {
	// the measured constants, by their acid's id
	std::map<std::string, MeasuredPka, std::less<>> known;
	if (!measured.empty()) {
		const nlohmann::json j = nlohmann::json::parse(measured, nullptr, false);
		if (j.is_discarded() || !j.is_object() || j.value("format", "") != "chem-acid-constants/1" || !j.contains("constants") || !j.at("constants").is_array()) {
			why = "acid constants: not chem-acid-constants/1";
			return false;
		}
		for (const nlohmann::json &c : j.at("constants")) {
			if (!c.is_object() || !c.contains("id") || !c.contains("pka") || !c.at("pka").is_number()) {
				why = "acid constants: a constant is {id, pka, ref, note}";
				return false;
			}
			known[c.value("id", "")] = MeasuredPka{ c.at("pka").get<double>(), c.value("ref", ""), c.value("note", "") };
		}
	}
	const std::set<int> metals = metal_elements(table);
	const auto of_metal = [&](const SpeciesDef &d) {
		return std::any_of(metals.begin(), metals.end(), [&](int e) { return d.atoms[static_cast<size_t>(e)] != 0; });
	};
	const double rt10 = chem::GAS_CONSTANT * chem::T0 * chem::portable::log(10.0);
	// the steps: (acid, base) joined by one hydrogen ion, in the reactions' order
	std::vector<AcidStep> steps;
	for (const Reaction &r : reactions) {
		if (r.kinetics().law != chem::Kinetics::Law::Equilibrium) {
			continue; // (the simulation's own equilibria: chem::Simulation's split)
		}
		int left = -1, right = -1, others = 0, protons = 0; // protons: what goes from the left form to the right
		bool aqueous = true;
		for (const chem::Term &t : r.terms()) {
			const SpeciesDef &d = table.species(t.species);
			switch (part_of(d, table)) {
			case Part::Water:
				break;
			case Part::Proton:
				protons += t.nu; // (made on the right: given)
				break;
			case Part::Hydroxide:
				protons -= t.nu; // (taken on the left: a hydrogen ion taken off the left form by it)
				break;
			case Part::Other:
				++others;
				aqueous = aqueous && d.phase == Phase::Aqueous;
				(t.nu < 0 ? left : right) = (t.nu == -1 || t.nu == 1) ? t.species.index : -2;
				break;
			}
		}
		if (others != 2 || !aqueous || left < 0 || right < 0 || (protons != 1 && protons != -1)) {
			continue;
		}
		const SpeciesDef &a = table.species(SpeciesId{ protons == 1 ? left : right }), &b = table.species(SpeciesId{ protons == 1 ? right : left });
		if (of_metal(a) || of_metal(b)) {
			continue; // (a metal's hydroxo ions: the metal chart's)
		}
		// acid (+ n water) -> base + H+: water's free energy by the oxygen the base gained
		const int oxygen = [&] {
			for (int e = 0; e < table.element_count(); ++e) {
				if (table.element(e).symbol == "O") {
					return b.atoms[static_cast<size_t>(e)] - a.atoms[static_cast<size_t>(e)];
				}
			}
			return 0;
		}();
		const SpeciesId water = table.find("water"), proton = table.find("hydrogen_ion");
		if (!table.has(water) || !table.has(proton)) {
			why = "the table has not water and H+";
			return false;
		}
		const double dg = gibbs(b) + gibbs(table.species(proton)) - gibbs(a) - oxygen * gibbs(table.species(water));
		AcidStep step;
		step.id = std::string(r.id());
		step.acid = std::string(a.id);
		step.base = std::string(b.id);
		step.pka = rounded(dg / rt10, 1e3);
		const chem::optics::Media &media = table.media();
		const SpeciesId ia = table.find(a.id), ib = table.find(b.id);
		step.colour = media.kind(ia) != media.kind(ib) || (media.kind(ia) == chem::optics::Kind::Absorb && media.spectrum(ia) != media.spectrum(ib));
		if (const auto m = known.find(step.acid); m != known.end()) {
			step.measured = m->second;
		}
		if (std::none_of(steps.begin(), steps.end(), [&](const AcidStep &s) { return s.acid == step.acid && s.base == step.base; })) {
			steps.push_back(std::move(step));
		}
	}
	// the rows: from each form no step makes (the most acid), along the steps it gives, to the form that gives none
	AcidChart chart;
	std::set<std::string> placed;
	for (const AcidStep &first : steps) {
		if (std::any_of(steps.begin(), steps.end(), [&](const AcidStep &s) { return s.base == first.acid; }) || placed.count(first.acid) > 0) {
			continue;
		}
		AcidRow row;
		row.id = first.acid;
		row.forms.push_back(first.acid);
		for (const AcidStep *at = &first; at != nullptr;) {
			if (std::find(row.forms.begin(), row.forms.end(), at->base) != row.forms.end()) {
				why = "acid chart: the steps of " + row.id + " come back to " + at->base;
				return false;
			}
			row.steps.push_back(*at);
			row.forms.push_back(at->base);
			const AcidStep *next = nullptr;
			for (const AcidStep &s : steps) {
				if (s.acid == at->base) {
					if (next != nullptr) {
						why = "acid chart: " + s.acid + " gives a hydrogen ion two ways";
						return false;
					}
					next = &s;
				}
			}
			at = next;
		}
		for (const std::string &f : row.forms) {
			placed.insert(f);
			row.formulas.push_back(std::string(table.species(table.find(f)).formula));
		}
		const SubstanceName *n = name_of(row.id);
		row.name = n != nullptr ? n->scientific : row.id;
		// an ion's name without "ion" (as the metal chart's): "ammonium", "bromothymol blue" (its "ion (1-)")
		if (const size_t at = row.name.rfind(" ion"); at != std::string::npos && at > 0 && (at + 4 == row.name.size() || row.name.compare(at + 4, 2, " (") == 0)) {
			row.name.resize(at);
		}
		chart.rows.push_back(std::move(row));
	}
	if (placed.size() != [&] {
			std::set<std::string> all;
			for (const AcidStep &s : steps) {
				all.insert(s.acid);
				all.insert(s.base);
			}
			return all.size();
		}()) {
		why = "acid chart: a step's forms in no row (a ring of steps)";
		return false;
	}
	std::stable_sort(chart.rows.begin(), chart.rows.end(), [](const AcidRow &a, const AcidRow &b) { return a.steps.front().pka < b.steps.front().pka; });
	out = std::move(chart);
	why.clear();
	return true;
}

std::vector<double> form_shares(const AcidRow &row, double ph) {
	// each form's amount over the first's: the product of 10^(pH - pKa) over the steps to it; in logarithms, scaled by
	// the largest so that none overflows
	std::vector<double> log10s{ 0.0 };
	for (const AcidStep &s : row.steps) {
		log10s.push_back(log10s.back() + ph - s.pka);
	}
	const double most = *std::max_element(log10s.begin(), log10s.end());
	double sum = 0.0;
	std::vector<double> out;
	for (const double l : log10s) {
		out.push_back(chem::portable::pow(10.0, l - most));
		sum += out.back();
	}
	for (double &v : out) {
		v /= sum;
	}
	return out;
}

std::string acid_chart_json(const AcidChart &chart) {
	nlohmann::ordered_json rows = nlohmann::ordered_json::array();
	for (const AcidRow &r : chart.rows) {
		nlohmann::ordered_json steps = nlohmann::ordered_json::array();
		for (const AcidStep &s : r.steps) {
			nlohmann::ordered_json j{ { "id", s.id }, { "acid", s.acid }, { "base", s.base }, { "pka", s.pka }, { "colour", s.colour } };
			if (s.measured) {
				j["measured"] = { { "pka", s.measured->pka }, { "ref", s.measured->ref }, { "note", s.measured->note } };
			}
			steps.push_back(std::move(j));
		}
		rows.push_back({ { "id", r.id }, { "name", r.name }, { "forms", r.forms }, { "formulas", r.formulas }, { "steps", steps } });
	}
	const nlohmann::ordered_json j{ { "format", "chem-acid-chart/1" },
		{ "note",
				"Made by chem_tool acid-chart --write from the engine's own equilibria (Stage 1368, GAME_SPEC 13.30): each equilibrium of the tables that moves one hydrogen ion between a "
				"dissolved species and its conjugate is a step, the steps joined by their forms a row (the most acid form first; a metal's hydroxo ions left to the metal chart); each pKa the step's "
				"standard free energy at 25 C from data/species.json over RT ln 10; colour: its two forms coloured differently by data/optics/media.json (an indicator's change, pKa +- 1); "
				"measured: data/acid_constants.json's. Not edited by hand; ctest acid_chart_drift and lab_tests hold it to a fresh making (AB1)." },
		{ "celsius", chart.celsius }, { "most_ph", chart.most_ph }, { "rows", rows } };
	return j.dump(1, '\t') + "\n";
}

bool parse_acid_chart(std::string_view json, AcidChart &out, std::string &why) {
	const nlohmann::json j = nlohmann::json::parse(json, nullptr, false);
	if (j.is_discarded() || !j.is_object() || j.value("format", "") != "chem-acid-chart/1" || !j.contains("rows") || !j.at("rows").is_array()) {
		why = "acid chart: not chem-acid-chart/1";
		return false;
	}
	AcidChart chart;
	chart.celsius = j.value("celsius", AcidChart::CELSIUS);
	chart.most_ph = j.value("most_ph", AcidChart::MOST_PH);
	for (const nlohmann::json &r : j.at("rows")) {
		if (!r.is_object() || !r.contains("forms") || !r.at("forms").is_array() || !r.contains("steps") || !r.at("steps").is_array() ||
				r.at("forms").size() != r.at("steps").size() + 1 || r.at("steps").empty()) {
			why = "acid chart: a row is {id, name, forms, formulas, steps}, a step fewer than its forms";
			return false;
		}
		AcidRow row;
		row.id = r.value("id", "");
		row.name = r.value("name", row.id);
		row.forms = r.at("forms").get<std::vector<std::string>>();
		row.formulas = r.value("formulas", std::vector<std::string>{});
		for (const nlohmann::json &s : r.at("steps")) {
			if (!s.is_object() || !s.contains("pka") || !s.at("pka").is_number()) {
				why = "acid chart: a step is {id, acid, base, pka, colour}";
				return false;
			}
			AcidStep step;
			step.id = s.value("id", "");
			step.acid = s.value("acid", "");
			step.base = s.value("base", "");
			step.pka = s.at("pka").get<double>();
			step.colour = s.value("colour", false);
			if (s.contains("measured") && s.at("measured").is_object()) {
				const nlohmann::json &m = s.at("measured");
				step.measured = MeasuredPka{ m.value("pka", 0.0), m.value("ref", ""), m.value("note", "") };
			}
			row.steps.push_back(std::move(step));
		}
		chart.rows.push_back(std::move(row));
	}
	out = std::move(chart);
	return true;
}

const AcidChart &builtin_acid_chart() {
	static const AcidChart chart = [] {
		AcidChart c;
		std::string why;
		if (!parse_acid_chart(acid_chart_data::ACID_CHART_JSON, c, why)) {
			c = AcidChart{};
		}
		return c;
	}();
	return chart;
}

std::string check_AB1(const AcidChart &file, const AcidChart &fresh, double within) {
	if (file.rows.size() != fresh.rows.size()) {
		std::string out = "AB1: the chart has " + std::to_string(file.rows.size()) + " rows, a fresh making " + std::to_string(fresh.rows.size());
		const auto missing = [](const AcidChart &from, const AcidChart &in) {
			std::string ids;
			for (const AcidRow &r : from.rows) {
				if (std::none_of(in.rows.begin(), in.rows.end(), [&](const AcidRow &o) { return o.id == r.id; })) {
					ids += (ids.empty() ? "" : ", ") + r.id;
				}
			}
			return ids;
		};
		const std::string gone = missing(file, fresh), added = missing(fresh, file);
		out += added.empty() ? "" : "; new: " + added;
		out += gone.empty() ? "" : "; no longer made: " + gone;
		return out;
	}
	for (size_t k = 0; k < file.rows.size(); ++k) {
		const AcidRow &a = file.rows[k], &b = fresh.rows[k];
		if (a.id != b.id || a.forms != b.forms || a.steps.size() != b.steps.size()) {
			return "AB1: row " + std::to_string(k) + " is " + a.id + " (" + std::to_string(a.forms.size()) + " forms), a fresh making's " + b.id + " (" + std::to_string(b.forms.size()) +
					" forms)";
		}
		for (size_t s = 0; s < a.steps.size(); ++s) {
			const AcidStep &x = a.steps[s], &y = b.steps[s];
			if (x.acid != y.acid || x.base != y.base) {
				return "AB1: " + a.id + "'s step " + std::to_string(s) + " is " + x.acid + " to " + x.base + ", a fresh making's " + y.acid + " to " + y.base;
			}
			if (!(std::fabs(x.pka - y.pka) <= within)) {
				char text[160];
				std::snprintf(text, sizeof text, "AB1: %s's pKa is %.3f, a fresh making's %.3f", x.acid.c_str(), x.pka, y.pka);
				return text;
			}
			if (x.colour != y.colour) {
				return "AB1: " + x.acid + "'s colour change is not a fresh making's";
			}
			if (x.measured != y.measured) {
				return "AB1: " + x.acid + "'s measured pKa is not data/acid_constants.json's";
			}
		}
	}
	return {};
}

std::vector<const AcidRow *> acid_rows_met(const AcidChart &chart, const std::set<std::string> &met, const SpeciesTable &table) {
	std::set<std::string, std::less<>> seen(met.begin(), met.end());
	for (const std::string &id : met) {
		const SpeciesId s = table.find(id);
		if (!table.has(s) || !table.species(s).retired) {
			continue; // (an id kept from another table; a species met as itself)
		}
		for (const chem::IonCount &c : table.species(s).ions) { // (a formula unit's ions, each a species of its own)
			const SpeciesId alone = c.count > 0 ? table.species_of_particle(c.ion) : SpeciesId{};
			if (table.has(alone) && alone != s) {
				seen.insert(std::string(table.species(alone).id));
			}
		}
	}
	std::vector<const AcidRow *> out;
	for (const AcidRow &r : chart.rows) {
		if (std::any_of(r.forms.begin(), r.forms.end(), [&](const std::string &f) { return seen.count(f) > 0; })) {
			out.push_back(&r);
		}
	}
	return out;
}

std::vector<ColourChange> colour_changes_met(const AcidChart &chart, const std::set<std::string> &met, const SpeciesTable &table) {
	std::vector<ColourChange> out;
	for (const AcidRow *r : acid_rows_met(chart, met, table)) {
		for (const AcidStep &s : r->steps) {
			if (s.colour) {
				out.push_back(ColourChange{ r, &s, std::max(0.0, s.pka - AcidChart::CHANGE_HALF), std::min(chart.most_ph, s.pka + AcidChart::CHANGE_HALF) });
			}
		}
	}
	return out;
}

std::string acid_row_said(const AcidRow &row, std::span<const ColourChange> changes) {
	std::string out = row.name + ": ";
	for (size_t k = 0; k < row.formulas.size(); ++k) {
		const std::string f = formula_said(row.formulas[k]);
		if (k == 0) {
			out += f + " below pH " + number(row.steps[0].pka, "%.2f");
		} else if (k + 1 == row.formulas.size()) {
			out += ", " + f + " above";
		} else {
			out += ", " + f + " to " + number(row.steps[k].pka, "%.2f");
		}
	}
	std::vector<std::string> pkas, measured;
	for (const AcidStep &s : row.steps) {
		pkas.push_back(number(s.pka, "%.2f"));
		if (s.measured) {
			measured.push_back(number(s.measured->pka, "%.2f") + " (" + s.measured->ref + ")");
		}
	}
	out += std::string("; pKa ") + listed(pkas);
	if (!measured.empty()) {
		out += ", measured " + listed(measured);
	}
	std::vector<std::string> marks;
	for (const ColourChange &c : changes) {
		marks.push_back(c.row->name + " from pH " + number(c.from, "%.1f") + " to " + number(c.to, "%.1f"));
	}
	if (!marks.empty()) {
		out += "; changes colour: " + listed(marks);
	}
	return out;
}

} // namespace lab
