// A substance's page and an element's page (Stage 1295, GAME_SPEC §13.28): lab/compendium_page.hpp.
#include "lab/compendium_page.hpp"

#include "lab/reaction_log.hpp"
#include "lab/tables.hpp"

#include "lab/calculator.hpp"
#include "lab/compendium.hpp"
#include "lab/name_cards.hpp"
#include "lab/mixtures.hpp"
#include "lab/names.hpp"

#include "chem/math.hpp"
#include "chem/species.hpp"
#include "chem/thermo.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace lab::page {

namespace {

std::string printed(const char *format, double x) {
	char buf[64];
	std::snprintf(buf, sizeof buf, format, x);
	std::string s = buf;
	if (!s.empty() && s[0] == '-') {
		s = "\xE2\x88\x92" + s.substr(1); // (a minus, not a hyphen)
	}
	return s;
}

// "Wagman et al." / "Prohaska and Irrgeher" / the authority or publisher where a work has no authors
std::string who(const nlohmann::json &item) {
	std::vector<std::string> names;
	if (item.contains("author") && item.at("author").is_array()) {
		for (const nlohmann::json &p : item.at("author")) {
			names.push_back(p.value("family", p.value("literal", std::string())));
		}
	}
	if (names.empty()) {
		return item.value("authority", item.value("publisher", std::string()));
	}
	return names.size() == 1 ? names[0] : names.size() == 2 ? names[0] + " and " + names[1] : names[0] + " et al.";
}

} // namespace

Fact fact(std::string id, std::string label, std::string value, std::vector<std::string> paths, const chemdata::Sources *sources, std::string how) {
	Fact f{ std::move(id), std::move(label), std::move(value), std::move(how), {} };
	for (std::string &p : paths) {
		const chemdata::SourceEntry *e = sources != nullptr ? sources->of(p) : nullptr;
		f.sources.push_back(Source{ std::move(p), e });
	}
	return f;
}

bool keep(Fact f, const Works &works, std::vector<Fact> &facts, std::vector<std::string> &left_off) {
	for (const Source &s : f.sources) {
		std::string why;
		if (!sourced(s, works, &why)) {
			left_off.push_back(f.id + ": " + why);
			return false;
		}
	}
	facts.push_back(std::move(f));
	return true;
}

std::string species_path(std::string_view species, std::string_view key) {
	return "species.json/species/" + std::string(species) + "/" + std::string(key);
}

// (Stage 1873) a value that is nought by a convention every table shares (H+(aq)'s heat of formation and volume, an element's, an ion's whose
// own cancels): it has no source to ask for, and adds nothing to a sum
bool by_convention(const chemdata::Sources *sources, const std::string &path, double value) {
	const chemdata::SourceEntry *e = sources != nullptr && value == 0.0 ? sources->of(path) : nullptr;
	return e != nullptr && e->kind == chemdata::ValueClass::Design;
}

// (Stage 1873) where a substance's heat of formation comes from: its own, or for a salt the build makes it from, its heat of dissolving
// (its constant's, where that gives it)
std::string heat_path(const chemdata::Sources *sources, const std::string &species) {
	for (const char *of : { "thermo/hf_kj", "dissolves/kj", "dissolves/log_k", "from_acid/kj" }) {
		if (sources != nullptr && sources->of(species_path(species, of)) != nullptr) {
			return species_path(species, of);
		}
	}
	// (Stage 462's other phases: ethanol frozen, zinc molten, each from its substance's own heat of melting)
	for (const std::string_view of : { "solid_", "molten_" }) {
		if (sources != nullptr && species.starts_with(of)) {
			if (const std::string path = species_path(species.substr(of.size()), "melts/kj"); sources->of(path) != nullptr) {
				return path;
			}
		}
	}
	return species_path(species, "thermo/hf_kj");
}

std::vector<std::string> dissolving_paths(const chem::SpeciesTable &table, const chem::Reaction &reaction, const chemdata::Sources *sources) {
	std::vector<std::string> paths;
	for (const chem::Term &t : reaction.terms()) {
		const std::string ts(table.species(t.species).id);
		if (sources != nullptr && sources->of(species_path(ts, "dissolves/log_k")) != nullptr) {
			paths.push_back(species_path(ts, "dissolves/log_k"));
		} else if (sources != nullptr && sources->of(species_path(ts, "dissolves/molality/#")) != nullptr) {
			// (Stage 1433) a salt given by its measured solubility at each temperature: its rows, and the heat and heat
			// capacity of dissolving that carry them, where it has them (the build makes its enthalpy and entropy from them)
			paths.push_back(species_path(ts, "dissolves/molality/#"));
			for (const char *k : { "dissolves/kj", "dissolves/cp" }) {
				if (sources->of(species_path(ts, k)) != nullptr) {
					paths.push_back(species_path(ts, k));
				}
			}
		} else {
			paths.push_back(species_path(ts, "thermo/hf_kj"));
			paths.push_back(species_path(ts, "thermo/s0"));
		}
	}
	return paths;
}

const std::string *Works::of(std::string_view id) const {
	const auto at = short_form.find(id);
	return at == short_form.end() ? nullptr : &at->second;
}

bool read_works(std::string_view text, Works &out, std::string &why) {
	out = Works{};
	const nlohmann::json j = nlohmann::json::parse(text, nullptr, false);
	if (!j.is_object() || !j.contains("references") || !j.at("references").is_array()) {
		why = "references.json is no {\"references\": [...]}";
		return false;
	}
	for (const nlohmann::json &item : j.at("references")) {
		if (!item.is_object() || !item.contains("id") || !item.at("id").is_string()) {
			why = "references.json: a work with no id";
			return false;
		}
		std::string year;
		if (item.contains("issued") && item.at("issued").contains("date-parts") && !item.at("issued").at("date-parts").empty() && !item.at("issued").at("date-parts")[0].empty()) {
			const nlohmann::json &y = item.at("issued").at("date-parts")[0][0];
			year = y.is_number() ? std::to_string(y.get<int>()) : y.is_string() ? y.get<std::string>() : std::string();
		}
		std::string title = item.value("title", std::string());
		while (!title.empty() && title.back() == '.') {
			title.pop_back();
		}
		out.short_form[item.at("id").get<std::string>()] = who(item) + (year.empty() ? std::string() : " (" + year + ")") + ". " + title;
	}
	return true;
}

bool sourced(const Source &s, const Works &works, std::string *why) {
	const auto no = [&](std::string w) {
		if (why != nullptr) {
			*why = std::move(w);
		}
		return false;
	};
	if (s.entry == nullptr) {
		return no("no entry of data/sources.json names " + s.path);
	}
	if (s.entry->kind == chemdata::ValueClass::Design) {
		return no(s.path + " is the game's own choice (design), no claim of a source");
	}
	if (s.entry->cites) {
		if (s.entry->refs.empty()) {
			return no(s.path + ": its entry cites no work");
		}
		for (const std::string &r : s.entry->refs) {
			if (works.of(r) == nullptr) {
				return no(s.path + ": its work " + r + " is not in data/references.json");
			}
		}
		return true;
	}
	return s.entry->said.empty() ? no(s.path + ": its entry names no source") : true;
}

std::string cited(const chemdata::SourceEntry &e, const Works &works) {
	std::string out = std::string(chemdata::name_of(e.kind)) + ": ";
	if (!e.cites || e.refs.empty()) {
		return out + e.said;
	}
	for (size_t k = 0; k < e.refs.size(); ++k) {
		const std::string *w = works.of(e.refs[k]);
		out += (k > 0 ? "; " : "") + (w != nullptr ? *w : e.refs[k]);
	}
	return out;
}

std::string check_PG1(std::span<const Fact> facts, const Works &works) {
	for (const Fact &f : facts) {
		if (f.sources.empty()) {
			return "PG1: " + f.id + " (" + f.label + ") stands on no value of the data";
		}
		for (const Source &s : f.sources) {
			if (std::string why; !sourced(s, works, &why)) {
				return "PG1: " + f.id + " (" + f.label + ") is shown without its source: " + why;
			}
		}
	}
	return {};
}

std::string figures(double x) {
	if (!std::isfinite(x)) {
		return "?";
	}
	if (x == 0.0) {
		return "0";
	}
	const double a = std::fabs(x);
	if (a >= 1e-3 && a < 1e5) {
		return printed("%.3g", x);
	}
	int power = static_cast<int>(std::floor(chem::portable::log10(a)));
	double mantissa = x / chem::portable::pow(10.0, power);
	if (std::fabs(std::stod(printed("%.2g", std::fabs(mantissa)))) >= 10.0) { // (9.97 is 1.0 of the next power)
		mantissa /= 10.0;
		++power;
	}
	return printed("%.2g", mantissa) + " \xC3\x97 10^" + printed("%.0f", power);
}

bool substance_page(const chem::SpeciesTable &table, std::span<const chem::Reaction> reactions, const chemdata::Sources *sources, const Works &works, std::string_view species, SubstancePage &out) {
	out = SubstancePage{};
	const chem::SpeciesId id = table.find(species);
	if (!table.has(id)) {
		return false;
	}
	const chem::SpeciesDef &d = table.species(id);
	out.species = std::string(species);
	out.formula = std::string(d.formula);
	out.phase = d.phase == chem::Phase::Solid ? 's' : d.phase == chem::Phase::Liquid ? 'l' : d.phase == chem::Phase::Gas ? 'g' : 'a';
	out.state = out.phase;
	if (const compendium::Substance *sub = compendium::substance_of(table, species)) {
		out.state = sub->state; // (Stage 1581) the substance's, water's liquid on ice's page too
	}
	if (const std::vector<compendium::Row> rows = compendium::rows(table, { std::string(species) }); !rows.empty()) {
		out.first = rows[0].first;
		out.scientific = rows[0].scientific;
		out.labels = rows[0].labels;
		if (const compendium::Substance *sub = compendium::substance_of(table, species)) {
			out.labels = compendium::substance_labels(table, *sub); // (Stage 1581, review) of any of its species
		}
	} else {
		out.first = std::string(species);
		std::replace(out.first.begin(), out.first.end(), '_', ' ');
	}
	out.elements = elements_in(out.formula);
	const std::string s(species);
	// (§13.28) its molar mass, from its formula and the standard atomic weights (each element's own entry)
	out.g_per_mol = static_cast<double>(table.molar_mass_ug(id)) * 1e-6;
	std::vector<std::string> weights;
	for (const std::string &e : out.elements) {
		weights.push_back("elements.json/elements/" + e + "/mass");
	}
	keep(fact("molar_mass", "molar mass", printed("%.3f", out.g_per_mol) + " g/mol", weights, sources, "from its formula and the standard atomic weights"), works, out.facts, out.left_off);
	// a condensed one's density (the table keeps its molar volume, from the density the data gives)
	if ((out.phase == 's' || out.phase == 'l') && d.molar_volume > 0.0) {
		keep(fact("density", "density", printed("%.4g", out.g_per_mol / (d.molar_volume * 1e6)) + " g/cm\xC2\xB3", { species_path(s, "density") }, sources), works, out.facts, out.left_off);
	}
	if (d.has_thermo) {
		keep(fact("hf", "\xCE\x94" "fH\xC2\xB0", printed("%.6g", d.hf / 1000.0) + " kJ/mol", { species_path(s, "thermo/hf_kj") }, sources), works, out.facts, out.left_off);
		keep(fact("s0", "S\xC2\xB0", printed("%.6g", d.s0) + " J/(mol\xC2\xB7K)", { species_path(s, "thermo/s0") }, sources), works, out.facts, out.left_off);
		keep(fact("cp", "heat capacity", printed("%.5g", d.cp) + " J/(mol\xC2\xB7K)", { species_path(s, "thermo/cp") }, sources), works, out.facts, out.left_off);
	}
	if (d.conductivity > 0.0) {
		keep(fact("conductivity", "heat conduction", printed("%.3g", d.conductivity) + " W/(m\xC2\xB7K)", { species_path(s, "conductivity") }, sources), works, out.facts, out.left_off);
	}
	if (out.phase == 'g' && d.viscosity[0].kelvin > 0.0) {
		const double mu = chem::species_gas_viscosity(table, id, 298.15);
		keep(fact("viscosity", "viscosity at 25 \xC2\xB0" "C", printed("%.4g", mu * 1e6) + " \xC2\xB5Pa\xC2\xB7s", { species_path(s, "viscosity/upa_s/#"), species_path(s, "viscosity/kelvin/#") }, sources,
					 "read between its rows by temperature"),
				works, out.facts, out.left_off);
	}
	// (§13.28) how it dissolves, the model's own: a solid's way into water, its solubility at 25 C and (into ions) its
	// solubility product, each standing on every term's enthalpy and entropy (a salt given by its log K: that)
	if (const chem::Reaction *r = calc::crystallization_of(table, reactions, id)) {
		out.solubility = calc::solubility_of(table, *r, id, 298.15);
		const std::vector<std::string> paths = dissolving_paths(table, *r, sources);
		bool ions = true;
		for (const chem::Term &t : r->terms()) {
			const chem::SpeciesDef &td = table.species(t.species);
			ions = ions && (t.species.index == id.index || td.charge != 0 || td.id == "water");
		}
		if (out.solubility > 0.0) {
			keep(fact("solubility", "dissolves at 25 \xC2\xB0" "C", figures(out.solubility) + " mol per kg of water", paths, sources, "the model's own: where its crystals neither grow nor dissolve"), works, out.facts, out.left_off);
		}
		const double lk = calc::log10_k_dissolving(table, *r, id, 298.15);
		if (ions && std::isfinite(lk)) {
			keep(fact("ksp", "solubility product (Ksp)", figures(chem::portable::pow(10.0, lk)), paths, sources, "from its ions' and its own standard Gibbs energies"), works, out.facts, out.left_off);
		}
	}
	return true;
}

bool element_page(const chem::SpeciesTable &table, const chemdata::Sources *sources, const Works &works, std::string_view symbol, const std::set<std::string> &met, ElementPage &out) {
	out = ElementPage{};
	out.element = element_of(symbol);
	if (out.element == nullptr) {
		return false;
	}
	const std::string at = "elements.json/elements/" + std::string(symbol) + "/";
	std::vector<std::string> left;
	keep(fact("z", "atomic number", std::to_string(out.element->z), { at + "z" }, sources), works, out.facts, left);
	keep(fact("mass", "standard atomic weight", out.element->mass, { at + "mass" }, sources), works, out.facts, left);
	out.simple = compendium::simple_met(table, met, symbol);
	for (const compendium::Row &r : compendium::compound_rows(table, met, {}, 0, {}, true)) { // (Stage 1581: a substance once; its simple substances apart)
		const std::vector<std::string> in = elements_in(r.formula);
		if (std::find(in.begin(), in.end(), symbol) != in.end()) {
			out.met.push_back(r.species);
		}
	}
	return true;
}

bool reaction_page(const chem::SpeciesTable &table, std::span<const chem::Reaction> reactions, const chemdata::Sources *sources, const Works &works, std::string_view id, ReactionPage &out, const LoggedReaction *seen) {
	out = ReactionPage{};
	const auto it = std::find_if(reactions.begin(), reactions.end(), [&](const chem::Reaction &r) { return r.id() == id; });
	if (it == reactions.end()) {
		return false;
	}
	out.reaction = &*it;
	const chem::ReactionNote *note = reaction_note(*it);
	out.why = note != nullptr ? std::string(note->explain) : std::string();
	static const char *const PHASE[] = { "(s)", "(l)", "(g)", "(aq)" };
	std::string left, right;
	double heat = 0.0, ml = 0.0, gas_g = 0.0, gas_mol = 0.0;
	bool heat_known = true;
	std::vector<std::string> heat_paths, volume_paths, weights;
	// the row's own reaction, each of its terms (the step that names it may be a part of it: chalk to bicarbonate, where the row makes
	// the gas), else that step, the way it ran
	std::vector<chem::Term> terms;
	if (seen != nullptr) {
		for (const auto &[species, n] : terms_in(*seen, table)) {
			terms.push_back(chem::Term{ table.find(species), n });
		}
	}
	out.whole = !terms.empty();
	if (!out.whole) {
		for (const chem::Term &t : it->terms()) {
			terms.push_back(chem::Term{ t.species, seen != nullptr && seen->backward ? -t.nu : t.nu });
		}
	}
	for (const chem::Term &t : terms) {
		const chem::SpeciesDef &d = table.species(t.species);
		const std::string species(d.id);
		const int n = std::abs(t.nu);
		std::string &side = t.nu < 0 ? left : right;
		side += (side.empty() ? "" : " + ") + (n == 1 ? std::string() : std::to_string(n) + " ") + chem::written(d.formula) + PHASE[static_cast<int>(d.phase)];
		(t.nu < 0 ? out.takes : out.makes).push_back(species);
		heat_known = heat_known && d.has_thermo;
		heat += t.nu * d.hf;
		if (!by_convention(sources, species_path(species, "thermo/hf_kj"), d.hf)) {
			heat_paths.push_back(heat_path(sources, species));
		}
		out.acid += d.formula == "H+1" ? t.nu : d.formula == "OH-1" ? -t.nu : 0;
		if (d.phase == chem::Phase::Gas) {
			gas_mol += t.nu;
			gas_g += t.nu * static_cast<double>(table.molar_mass_ug(t.species)) * 1e-6;
			for (const std::string &e : elements_in(std::string(d.formula))) {
				weights.push_back("elements.json/elements/" + e + "/mass");
			}
		} else {
			ml += t.nu * d.molar_volume * 1e6;
			if (const std::string path = species_path(species, d.phase == chem::Phase::Aqueous ? "volume_cm3" : "density"); !by_convention(sources, path, d.molar_volume)) {
				volume_paths.push_back(path);
			}
		}
	}
	out.equation = left + " -> " + right;
	out.as_seen = seen != nullptr && seen->equation != out.equation ? seen->equation : std::string();
	if (seen != nullptr && seen->heat_j_mol) { // (the sign's own number, at its vessel's temperature: one reaction, one heat)
		heat = *seen->heat_j_mol;
		heat_known = true;
	} else if (seen != nullptr && out.whole) {
		heat_known = false; // (its sign said "not known")
	}
	const auto way = [](double x, double none, const char *up, const char *down, const char *still) { return std::string(x > none ? up : x < -none ? down : still); };
	// (a mole of gas is 24 L, a thousand times what the rest gains or loses: said first, and apart)
	constexpr double ROOM_L_MOL = chem::GAS_CONSTANT * 293.15 / 101325.0 * 1e3;
	out.does.push_back("volume: " + (gas_mol == 0.0 ? way(ml, 0.05, "it grows", "it shrinks", "as it was") :
			figures(std::fabs(gas_mol) * ROOM_L_MOL) + " L of gas " + (gas_mol > 0.0 ? "made" : "taken up") + " a mole, at 20 \xC2\xB0" "C; " + way(ml, 0.05, "the rest grows", "the rest shrinks", "the rest as it was")));
	out.does.push_back("mass: " + way(gas_g, 0.0, "it falls as the gas leaves", "it rises by the gas taken up", "as it was"));
	out.does.push_back("temperature: " + (heat_known ? way(-heat, 1.0, "it rises", "it falls", "as it was") : std::string("not known")));
	out.does.push_back("pH: " + way(-static_cast<double>(out.acid), 0.0, "it rises", "it falls", "no acid or base is made or taken up"));
	if (heat_known) {
		LoggedReaction said;
		said.heat_j_mol = heat;
		const std::string value = heat_said(said) + way(-heat, 50.0, ", given off", ", taken up", "");
		const std::string how = seen != nullptr && seen->heat_j_mol ? "as its sign gave it: the heats of formation of what it makes, less those of what it takes, in its vessel as it was"
																	: "the heats of formation of what it makes, less those of what it takes, at 25 \xC2\xB0" "C";
		const bool none = heat_paths.empty(); // (every part nought by convention: a dye's forms, whose heat none measured)
		if (none || !keep(fact("heat", "heat", value, std::move(heat_paths), sources, how), works, out.facts, out.left_off)) {
			out.estimate = value + (sources != nullptr ? "; estimated" : ""); // (no value of it is shown as measured: PG1 holds of `facts`)
		}
	}
	if (!volume_paths.empty()) {
		keep(fact("volume", gas_g != 0.0 ? "volume, gas apart" : "volume", (ml < 0.0 ? "\xE2\x88\x92" : "+") + figures(std::fabs(ml)) + " mL/mol", std::move(volume_paths), sources, "the room of what it makes, less that of what it takes, gases apart"), works, out.facts, out.left_off);
	}
	if (!weights.empty() && gas_g != 0.0) {
		keep(fact("gas", gas_g > 0.0 ? "gas made" : "gas taken up", figures(std::fabs(gas_g)) + " g/mol", std::move(weights), sources, "from the formulas and the standard atomic weights"), works, out.facts, out.left_off);
	}
	return true;
}

bool mixture_page(const chem::SpeciesTable &table, const chemdata::Sources *sources, const Works &works, std::string_view id, MixturePage &out) {
	out = MixturePage{};
	const mixtures::Mixture *m = mixtures::find(id);
	if (m == nullptr) {
		return false;
	}
	out.mixture = m;
	const std::string at = "mixtures.json/mixtures/" + m->id + "/proportions/";
	const auto name = [&](const std::string &species) {
		const std::vector<compendium::Row> rows = compendium::rows(table, { species });
		return rows.empty() ? species : rows[0].first;
	};
	const auto percent = [](double x) { return figures(100.0 * x) + " %"; };
	const mixtures::Proportions &p = m->proportions;
	std::string solvent; // (the row's own: what a molality is counted in)
	for (const mixtures::Component &c : m->components) {
		solvent = c.part == "solvent" ? name(c.species) : solvent;
	}
	const std::string without = " (not in the lab's " + m->everyday + ")";
	const auto limit = [&](const char *key, const char *words, double v) { // (a solution's)
		const bool mass = p.basis == "mass_fraction";
		keep(fact(key, name(p.solute) + ", " + words, mass ? percent(v) + " by mass" : figures(v) + " mol per kg of " + solvent, { at + key }, sources), works, out.facts, out.left_off);
	};
	if (p.min) {
		limit("min", "at least", *p.min);
	}
	if (p.max) {
		limit("max", "at most", *p.max);
	}
	for (const mixtures::Fraction &f : p.fractions) {
		keep(fact("fraction_" + f.species, name(f.species), percent(f.x) + " of its molecules", { at + "fractions/#/x" }, sources), works, out.facts, out.left_off);
	}
	double rest = 0.0;
	std::string of;
	for (const mixtures::Omitted &o : p.omitted) {
		if (o.x >= 1.0e-3) {
			keep(fact("omitted_" + o.constituent, o.constituent + without, percent(o.x) + " of its molecules", { at + "omitted/#/x" }, sources), works, out.facts, out.left_off);
		} else {
			rest += o.x;
			of += (of.empty() ? "" : ", ") + o.constituent;
		}
	}
	if (rest > 0.0) {
		keep(fact("omitted", "traces" + without, percent(rest) + " of its molecules", { at + "omitted/#/x" }, sources, "the sum of " + of), works, out.facts, out.left_off);
	}
	for (const std::string &s : m->source) {
		if (const std::string *w = works.of(s)) {
			out.works.push_back(*w);
		}
	}
	return true;
}

std::vector<std::string> sources_of(std::span<const Fact> facts, const Works &works) {
	std::vector<std::string> out;
	const auto add = [&](const std::string &s) {
		if (std::find(out.begin(), out.end(), s) == out.end()) {
			out.push_back(s);
		}
	};
	std::vector<std::string> own;
	for (const Fact &f : facts) {
		for (const Source &s : f.sources) {
			if (s.entry == nullptr) {
				continue;
			}
			if (s.entry->cites) {
				for (const std::string &r : s.entry->refs) {
					if (const std::string *w = works.of(r)) {
						add(*w);
					}
				}
			} else if (std::find(own.begin(), own.end(), s.entry->said) == own.end()) {
				own.push_back(s.entry->said);
			}
		}
	}
	for (const std::string &s : own) {
		add(s);
	}
	return out;
}

} // namespace lab::page
