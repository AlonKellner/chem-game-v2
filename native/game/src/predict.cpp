// The calculator's prediction (Stage 1391, GAME_SPEC §13.32; docs/TDD_1391_CALCULATOR.md): a hidden test tube, a fresh
// Lab opened from a bench of one vessel and run on the bench's kernel, its net processes over the whole run read as the
// reaction signs make them (§13.24); where none joins the two substances, why not, with its numbers and their sources.
#include "lab/predict.hpp"
#include "lab/reference_tables.hpp"
#include "lab/calculator.hpp"
#include "lab/conditions.hpp"
#include "lab/glassware.hpp"
#include "lab/palette.hpp"

#include "chem/formula.hpp"
#include "chem/math.hpp"
#include "chem/thermo.hpp"
#include "chemdata/provenance.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <limits>
#include <system_error>
#include <thread>

#if defined(__unix__) || defined(__APPLE__)
#include <pthread.h>
#define LAB_PREDICT_PTHREAD 1
#endif
#if defined(__APPLE__)
#include <pthread/qos.h>
#endif
#ifdef _WIN32
#include "os_windows.hpp"
#endif
#if !defined(LAB_PREDICT_PTHREAD) && !defined(_WIN32)
#include <thread>
#endif

namespace lab::predict {

namespace {

using chem::Phase;
using chem::SpeciesId;

constexpr double SECOND_TICKS = 6.0e7; // the clock's ticks a second (chem::TICKS_PER_SECOND)

bool hub_id(const chem::SpeciesTable &table, int32_t s) {
	return s == table.find("water").index || s == table.find("hydrogen_ion").index || s == table.find("hydroxide_ion").index;
}

char phase_char(Phase p) {
	return p == Phase::Solid ? 's' : p == Phase::Liquid ? 'l' : p == Phase::Gas ? 'g' : 'a';
}

std::string number(double x, const char *format = "%.3g") {
	char text[48];
	std::snprintf(text, sizeof text, format, x);
	return text;
}

// a share as a reader reads it: "34 %", "0.52 %", "under 0.01 %"
std::string percent(double share) {
	const double p = 100.0 * share;
	return p >= 10.0 ? number(p, "%.0f") + " %" : p >= 0.01 ? number(p, "%.2g") + " %" : "under 0.01 %";
}

// the hidden tube (§13.32): A (with what is added) in the water, in a room at the asked temperature, and B beside it in
// a carrier (dissolved: in CARRIER_SHARE of the water; a solid or a liquid as it is), poured or tipped in at once as a hand
// adds a reagent. A bench as any: a bench's contents are set out at their fast equilibria (Stage 64), so two given in one
// vessel would meet in no step, and what they do together is the steps' alone
const std::string TUBE_ITEMS[] = { "tube", "carrier" };

// the least beaker the table offers that holds `ml` half again (0: none does)
double beaker_for(double ml) {
	double best = 0.0;
	for (const glass::Offer &o : glass::offered()) {
		if (o.kind == "beaker") {
			for (const double size : o.ml) {
				best = size >= 1.5 * ml && (best == 0.0 || size < best) ? size : best;
			}
		}
	}
	return best;
}

nlohmann::json vessel(const std::string &id, int col, double ml, const nlohmann::json &contents) {
	return { { "id", id }, { "at", { col, 0 } }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", ml }, { "wall", "glass" }, { "wall_g", std::round(ml / 5.0) },
		{ "contents", contents } };
}

// (Stage 1456) so much of a substance as the tube takes it: a solid in the grains Storage's jar hands it out in
// (lab/palette.hpp: so many particles to so many grams), as the bench would have it. It stood as one lump, which dissolves
// by its film in hours; only the saturation search's fault (a step thrown past a hydrate's turn) dissolved one in time.
nlohmann::json amount_of(const chem::SpeciesTable &table, const std::string &species, double mol) {
	nlohmann::json out = { { "mol", mol } };
	const chem::SpeciesId id = table.find(species);
	if (table.has(id) && table.species(id).phase == Phase::Solid) {
		const nlohmann::json jar = jar_amount(table, species);
		if (jar.is_object() && jar.contains("particles") && jar.contains("g")) {
			const double grams = mol * static_cast<double>(table.molar_mass_ug(id)) * 1e-6;
			out["particles"] = std::max<int64_t>(1, static_cast<int64_t>(std::llround(jar.at("particles").get<double>() * grams / jar.at("g").get<double>())));
		}
	}
	return out;
}

std::string tube_bench(const Ask &ask, const chem::SpeciesTable &table, double celsius, const std::string &add_species, bool b_dissolved) {
	const double carried_g = b_dissolved ? CARRIER_SHARE * ask.water_g : 0.0;
	nlohmann::json tube = nlohmann::json::object(), carrier = nlohmann::json::object();
	tube["water"] = { { "g", ask.water_g - carried_g } };
	tube[ask.a] = amount_of(table, ask.a, ask.mol_a);
	if (!add_species.empty()) {
		tube[add_species] = { { "mol", ask.add_mol } };
	}
	if (carried_g > 0.0) {
		carrier["water"] = { { "g", carried_g } };
	}
	carrier[ask.b] = amount_of(table, ask.b, ask.mol_b);
	const double ml = beaker_for(ask.water_g), carrier_ml = beaker_for(std::max(carried_g, 10.0)); // (dry: a little)
	if (ml == 0.0 || carrier_ml == 0.0) {
		return {};
	}
	const nlohmann::json bench = {
		{ "format", "chem-bench/2" },
		{ "note", "the calculator's hidden tube (Stage 1391)" },
		{ "room", { { "celsius", celsius } } },
		{ "items", nlohmann::json::array({ vessel("tube", 0, ml, tube), vessel("carrier", 8, carrier_ml, carrier) }) },
	};
	return bench.dump();
}

struct Tube {
	std::unique_ptr<Lab> lab;
	std::map<std::string, double> start, end;
	std::vector<Process> processes;
	std::string colour_start, colour_end;
	std::string why; // where it could not be run
};

std::string colour_of(const Lab &lab) {
	const LabView v = lab.view();
	for (const ItemView &x : v.items) {
		if (x.id == "tube") {
			return colour_named(x);
		}
	}
	return {};
}

Tube run_tube(const Ask &ask, const Tables &tables, double celsius, double seconds, const std::string &add_species, const compendium::Memory *met, bool colours) {
	Tube t;
	std::string why;
	const chem::SpeciesDef &b = tables.species->species(tables.species->find(ask.b));
	const bool b_dissolved = b.phase == Phase::Aqueous;
	const std::string bench = tube_bench(ask, *tables.species, celsius, add_species, b_dissolved);
	if (bench.empty()) {
		t.why = "no beaker the lab offers holds " + number(ask.water_g, "%.4g") + " g of water";
		return t;
	}
	t.lab = Lab::open(bench, why, tables);
	if (!t.lab) {
		t.why = "the tube could not be set up: " + why;
		return t;
	}
	// (its states are the same checked or not, §18 D1: the bench's own runs check them, and the tube is spared their cost)
	t.lab->set_checking(false);
	t.start = held(*t.lab, TUBE_ITEMS);
	if (colours) {
		t.colour_start = colour_of(*t.lab);
	}
	t.lab->keep_totals(true);
	// B in: poured (dissolved, a liquid; then what solid is left, tipped), or tipped (a solid)
	if (b.phase != Phase::Solid && !t.lab->command(R"({"do": "pour", "from": "carrier", "to": "tube", "all": true})", why)) {
		t.why = "the tube's reagent could not be poured: " + why;
		return t;
	}
	if (!t.lab->command(R"({"do": "tip", "from": "carrier", "to": "tube", "all": true})", why) && b.phase == Phase::Solid) {
		t.why = "the tube's reagent could not be tipped: " + why;
		return t;
	}
	const int64_t ticks = static_cast<int64_t>(std::round(seconds * SECOND_TICKS)) - t.lab->ticks();
	if (ticks > 0 && !t.lab->run(ticks, why)) {
		t.why = "the tube stopped: " + why;
		return t;
	}
	t.end = held(*t.lab, TUBE_ITEMS);
	t.processes = processes_of(*t.lab, TUBE_ITEMS, t.start, met);
	if (colours) {
		t.colour_end = colour_of(*t.lab);
	}
	return t;
}

// a side's species and their counts: `consumed` the reactants (nu < 0) or the products
std::vector<std::pair<int32_t, int32_t>> side(const chem::Reaction &r, bool reactants) {
	std::vector<std::pair<int32_t, int32_t>> out;
	for (const chem::Term &t : r.terms()) {
		if ((t.nu < 0) == reactants) {
			out.emplace_back(t.species.index, t.nu < 0 ? -t.nu : t.nu);
		}
	}
	return out;
}

// a reaction as it runs with SIDE consumed, in its own terms (its ions as they are): "Cu(s) + 2 H+(aq) -> Cu2+(aq) + H2(g)"
std::string own_equation(const chem::SpeciesTable &table, const chem::Reaction &r, bool reactants_consumed) {
	std::string sides[2];
	for (const chem::Term &t : r.terms()) {
		const chem::SpeciesDef &d = table.species(t.species);
		const int k = (t.nu < 0) == reactants_consumed ? 0 : 1;
		const int n = t.nu < 0 ? -t.nu : t.nu;
		const char p = phase_char(d.phase);
		sides[k] += (sides[k].empty() ? "" : " + ") + (n == 1 ? std::string() : std::to_string(n) + " ") + chem::written(d.formula) + "(" + (p == 'a' ? std::string("aq") : std::string(1, p)) + ")";
	}
	return sides[0] + " -> " + sides[1];
}

// log10 K of a reaction as it runs with SIDE consumed, at T, from its terms' standard Gibbs energies (hf - T s0, as the
// compendium's solubility product: calc::log10_k_dissolving); NaN where a term has none
double log10_k(const chem::SpeciesTable &table, const chem::Reaction &r, bool reactants_consumed, double kelvin) {
	double g = 0.0;
	for (const chem::Term &t : r.terms()) {
		const chem::SpeciesDef &d = table.species(t.species);
		if (!d.has_thermo) {
			return std::nan("");
		}
		g += static_cast<double>(t.nu) * (d.hf - kelvin * d.s0);
	}
	g = reactants_consumed ? g : -g;
	return -g / (chem::GAS_CONSTANT * kelvin * chem::portable::log(10.0));
}

// log10 Q in the tube as it stands (START: its amounts), the reaction running with SIDE consumed: molalities for what is dissolved (water's ions at least
// 1e-7), 1 for a solid or a liquid, a gas's partial pressure (none asked: none there); -inf where a product is not there
double log10_q(const chem::SpeciesTable &table, const chem::Reaction &r, bool reactants_consumed, const std::map<std::string, double> &start, double water_kg) {
	double q = 0.0;
	for (const chem::Term &t : r.terms()) {
		const chem::SpeciesDef &d = table.species(t.species);
		double a = 1.0;
		if (d.phase == Phase::Aqueous) {
			const auto at = start.find(std::string(d.id));
			a = (at != start.end() ? at->second : 0.0) / water_kg;
			if (hub_id(table, t.species.index)) {
				a = std::max(a, 1.0e-7);
			}
		} else if (d.phase == Phase::Gas) {
			const auto at = start.find(std::string(d.id));
			a = at != start.end() && at->second > 0.0 ? 1.0 : 0.0; // (the room's own air aside: none asked)
		}
		const bool consumed = (t.nu < 0) == reactants_consumed;
		if (!(a > 0.0)) {
			if (consumed) {
				return std::numeric_limits<double>::infinity(); // (a reactant not there: Q unbounded)
			}
			return -std::numeric_limits<double>::infinity();
		}
		q += (consumed ? -1.0 : 1.0) * static_cast<double>(t.nu < 0 ? -t.nu : t.nu) * chem::portable::log10(a);
	}
	return q;
}

Cite cite(const chemdata::Sources *sources, const std::string &path) {
	Cite c{ path, {}, {} };
	if (sources != nullptr) {
		if (const chemdata::SourceEntry *e = sources->of(path)) {
			c.kind = chemdata::name_of(e->kind);
			c.said = e->said;
		}
	}
	return c;
}

// where a reaction's law comes from: its row of data/reactions.json, or a salt's dissolving (data/species.json)
std::vector<Cite> law_sources(const chem::SpeciesTable &table, const chem::Reaction &r, const chemdata::Sources *sources) {
	const std::string id(r.id());
	const std::string suffix = "_precipitation";
	if (id.size() > suffix.size() && id.compare(id.size() - suffix.size(), suffix.size(), suffix) == 0) {
		const std::string salt = id.substr(0, id.size() - suffix.size());
		if (table.find(salt).index >= 0 && (sources == nullptr || sources->under("reactions.json/reactions/" + id).empty())) {
			return { cite(sources, "species.json/species/" + salt + "/dissolves") };
		}
	}
	if (r.kinetics().law == chem::Kinetics::Law::Equilibrium || r.kinetics().law == chem::Kinetics::Law::None) {
		return { cite(sources, "reactions.json/reactions/" + id + "/equation") };
	}
	return { cite(sources, "reactions.json/reactions/" + id + "/kinetics/prefactor"), cite(sources, "reactions.json/reactions/" + id + "/kinetics/activation_kj") };
}

// where a K from Gibbs energies comes from: each term's formation enthalpy and entropy (or a salt's dissolving)
std::vector<Cite> gibbs_sources(const chem::SpeciesTable &table, const chem::Reaction &r, const chemdata::Sources *sources) {
	std::vector<Cite> out;
	for (const chem::Term &t : r.terms()) {
		const std::string id(table.species(t.species).id);
		if (id == "water") {
			out.push_back(cite(sources, "species.json/species/water/thermo/hf_kj"));
			continue;
		}
		const std::string base = "species.json/species/" + id;
		Cite hf = cite(sources, base + "/thermo/hf_kj");
		if (sources != nullptr && hf.kind.empty()) {
			Cite d = cite(sources, base + "/dissolves");
			if (!d.kind.empty()) {
				out.push_back(d);
				continue;
			}
		}
		out.push_back(hf);
		out.push_back(cite(sources, base + "/thermo/s0"));
	}
	return out;
}

// the share a process reached of what it joins in a tube run: its largest among those that join
double joined_share(const std::vector<Process> &ps) {
	double most = 0.0;
	for (const Process &p : ps) {
		most = p.joins ? std::max(most, p.share) : most;
	}
	return most;
}

} // namespace

const char *name_of(Kind k) {
	switch (k) {
	case Kind::refused:
		return "refused";
	case Kind::reacts:
		return "reacts";
	case Kind::unknown:
		return "unknown";
	case Kind::slow:
		return "slow";
	case Kind::back:
		return "back";
	}
	return "?";
}

bool read_ask(std::string_view json, Ask &out, std::string &why) {
	const nlohmann::json j = nlohmann::json::parse(json, nullptr, false);
	if (!j.is_object() || !j.contains("a") || !j.contains("b") || !j["a"].is_string() || !j["b"].is_string()) {
		why = "an ask is an object with \"a\" and \"b\", two species ids";
		return false;
	}
	Ask a;
	a.a = j["a"].get<std::string>();
	a.b = j["b"].get<std::string>();
	for (const auto &[key, into] : { std::pair{ "celsius", &a.celsius }, std::pair{ "mol_a", &a.mol_a }, std::pair{ "mol_b", &a.mol_b }, std::pair{ "water_g", &a.water_g },
				 std::pair{ "seconds", &a.seconds }, std::pair{ "add_mol", &a.add_mol } }) {
		if (j.contains(key)) {
			if (!j[key].is_number()) {
				why = std::string(key) + " is a number";
				return false;
			}
			*into = j[key].get<double>();
		}
	}
	if (j.contains("add")) {
		if (!j["add"].is_string()) {
			why = "add is \"acid\", \"base\" or \"\"";
			return false;
		}
		a.add = j["add"].get<std::string>();
	}
	for (auto it = j.begin(); it != j.end(); ++it) {
		static const std::set<std::string> known{ "a", "b", "celsius", "mol_a", "mol_b", "water_g", "seconds", "add", "add_mol" };
		if (known.count(it.key()) == 0) {
			why = "an ask has no \"" + it.key() + "\"";
			return false;
		}
	}
	out = a;
	return true;
}

bool read_met(std::string_view json, compendium::Memory &out, std::string &why) {
	const nlohmann::json ids = nlohmann::json::parse(json, nullptr, false);
	if (!ids.is_array() || !std::all_of(ids.begin(), ids.end(), [](const nlohmann::json &id) { return id.is_string(); })) {
		why = "the met is a JSON array of species ids";
		return false;
	}
	for (const nlohmann::json &id : ids) {
		out.met.insert(id.get<std::string>());
	}
	return true;
}

std::map<std::string, double> held(const Lab &lab, std::span<const std::string> items) {
	std::map<std::string, double> out;
	const LabView v = lab.view();
	for (const ItemView &x : v.items) {
		if (std::find(items.begin(), items.end(), x.id) == items.end()) {
			continue;
		}
		for (const SubstanceView &s : x.contents) {
			if (!s.wall) {
				out[s.species] += s.mol;
			}
		}
	}
	return out;
}

// (Stage 890) each species' substance: the forms a fast equilibrium with water and its ions alone turns into one another,
// one for one (Fe2+ and FeOH+; carbon dioxide dissolved, hydrogencarbonate and carbonate), named by one of them
std::vector<int32_t> forms_in_water(const chem::SpeciesTable &table, std::span<const chem::Reaction> reactions) {
	std::vector<int32_t> form(static_cast<size_t>(table.species_count()));
	for (size_t s = 0; s < form.size(); ++s) {
		form[s] = static_cast<int32_t>(s);
	}
	for (const chem::Reaction &r : reactions) {
		if (r.kinetics().law != chem::Kinetics::Law::Equilibrium && r.kinetics().law != chem::Kinetics::Law::None) {
			continue; // (one with a rate)
		}
		int32_t of[2] = { -1, -1 };
		bool one = true;
		for (const bool reactants : { true, false }) {
			for (const auto &[sp, n] : side(r, reactants)) {
				if (hub_id(table, sp)) {
					continue;
				}
				int32_t &mine = of[reactants ? 0 : 1];
				one = one && mine < 0 && n == 1 && table.species(SpeciesId{ sp }).phase == Phase::Aqueous;
				mine = sp;
			}
		}
		if (!one || of[0] < 0 || of[1] < 0) {
			continue;
		}
		const int32_t keep = form[static_cast<size_t>(of[0])], drop = form[static_cast<size_t>(of[1])];
		std::replace(form.begin(), form.end(), drop, keep);
	}
	return form;
}

// (Stage 1544) how many of HUB (the hydrogen or the hydroxide ion) each species gives up of its own, by the fast
// equilibria, step after step: acetic acid one hydrogen ion, phosphoric acid three; magnesium hydroxide two hydroxide ions
// (it makes water of two hydrogen ions alone); 0 where none. Not one taken from the water: Mg2+ + H2O -> MgOH+ + H+
std::vector<int32_t> gives(const chem::SpeciesTable &table, std::span<const chem::Reaction> reactions, int32_t hub) {
	const int32_t proton = table.find("hydrogen_ion").index, water = table.find("water").index;
	std::vector<int32_t> out(static_cast<size_t>(table.species_count()), 0);
	std::vector<std::pair<int32_t, int32_t>> steps; // the giver, and what is left of it
	for (const chem::Reaction &r : reactions) {
		if (r.kinetics().law != chem::Kinetics::Law::Equilibrium && r.kinetics().law != chem::Kinetics::Law::None) {
			continue; // (one with a rate)
		}
		for (const bool reactants : { true, false }) {
			const auto from = side(r, reactants), to = side(r, !reactants);
			const auto in = [](const auto &terms, int32_t sp) { return std::find_if(terms.begin(), terms.end(), [&](const auto &x) { return x.first == sp; }); };
			if (from.size() == 1 && to.size() == 2 && from[0].second == 1 && !hub_id(table, from[0].first) && in(to, hub) != to.end() && in(to, hub)->second == 1) {
				const auto &left = to[to[0].first == hub ? 1 : 0];
				if (!hub_id(table, left.first) && left.second == 1) {
					steps.emplace_back(from[0].first, left.first);
				}
			} else if (hub != proton && from.size() == 2 && in(from, proton) != from.end() && in(to, water) != to.end()) {
				const auto &base = from[from[0].first == proton ? 1 : 0];
				if (!hub_id(table, base.first) && base.second == 1) {
					out[static_cast<size_t>(base.first)] = std::max(out[static_cast<size_t>(base.first)], in(from, proton)->second);
				}
			}
		}
	}
	bool moved = true;
	for (int pass = 0; pass < 8 && moved; ++pass) { // (no acid here gives more)
		moved = false;
		for (const auto &[giver, left] : steps) {
			const int32_t n = out[static_cast<size_t>(left)] + 1;
			moved = moved || n > out[static_cast<size_t>(giver)];
			out[static_cast<size_t>(giver)] = std::max(out[static_cast<size_t>(giver)], n);
		}
	}
	return out;
}

std::vector<Process> processes_of(const Lab &lab, std::span<const std::string> items, const std::map<std::string, double> &start, const compendium::Memory *met) {
	std::vector<Process> out;
	const Lab::Kept totals = lab.kept(items);
	const chem::SpeciesTable &table = *lab.tables().species;
	const std::map<std::string, double> end = held(lab, items);
	const auto at = [](const std::map<std::string, double> &m, const std::string &k) {
		const auto i = m.find(k);
		return i != m.end() ? i->second : 0.0;
	};
	const std::vector<int32_t> form_of = forms_in_water(table, lab.tables().reactions);
	for (const ReactionSign &sign : totals.processes) {
		Process p;
		p.equation = sign.equation;
		p.ionic = sign.ionic;
		p.whole = sign.whole;
		p.reactions = sign.reactions;
		p.mol = sign.rate_mol_s * totals.seconds;
		if (sign.heat_j_mol) {
			p.heat_kj_mol = *sign.heat_j_mol / 1000.0;
		}
		// its terms by formula (CO2 dissolved and gone as gas: one), the largest first for its key
		std::map<std::string, double> by_formula;
		double largest = 0.0;
		for (const ReactionSign::Change &c : sign.changes) {
			const chem::SpeciesDef &d = table.species(SpeciesId{ c.species });
			const double mol = c.mol_s * totals.seconds;
			p.changes.emplace_back(std::string(d.id), mol);
			by_formula[std::string(d.formula)] += mol;
		}
		for (const auto &[f, mol] : by_formula) {
			largest = std::max(largest, std::fabs(mol));
		}
		for (const auto &[f, mol] : by_formula) {
			if (std::fabs(mol) >= KEY_SHARE * largest && mol != 0.0) {
				(mol < 0.0 ? p.took : p.made).push_back(f);
			}
		}
		// how far: of each reactant of its equation (a term of its key: a trace it took on the way is none), what it took
		// over what it took and what is left (or what was there, the more)
		// (Stage 890) told by what the vessels held of it as they began, in every form water makes of it (iron(II) and its
		// FeOH+), and enough for what it took: one made on the way, or come from the air (the hydroxide an iron's rusting
		// takes, its oxygen), is used up as fast as it comes, and its share says nothing of how far. Where none was held so,
		// each by itself tells
		struct Pool {
			double took = 0.0, start = 0.0, most = -1.0;
			std::string id; // its form there was the most of
		};
		std::map<int32_t, Pool> pools;
		for (const auto &[id, mol] : p.changes) {
			const std::string formula(table.species(table.find(id)).formula);
			if (mol < 0.0 && id != "water" && std::find(p.took.begin(), p.took.end(), formula) != p.took.end()) {
				pools[form_of[static_cast<size_t>(table.find(id).index)]].took -= mol;
			}
		}
		for (const auto &[id, mol] : start) {
			const SpeciesId s = table.find(id);
			const auto pool = table.has(s) ? pools.find(form_of[static_cast<size_t>(s.index)]) : pools.end();
			if (pool != pools.end()) {
				pool->second.start += mol;
				if (mol > pool->second.most) {
					pool->second.most = mol;
					pool->second.id = id;
				}
			}
		}
		// (Stage 1544) a hydrogen ion (or a hydroxide) past what was there may be what an acid held back: where those that give it up fell
		// by as much as is missing, they were there for it (acetic acid's, a two-step acid's), and the acid is what runs short
		for (auto &[form, pool] : pools) {
			if (table.species(SpeciesId{ form }).phase != Phase::Aqueous || !hub_id(table, form)) {
				continue;
			}
			// (Stage 890: taken or free still, more than were free at the start: an acid gives more up as it is diluted too)
			const double came = pool.took + at(end, std::string(table.species(SpeciesId{ form }).id)) - pool.start;
			if (came <= pool.start * SEEN_SHARE) {
				continue;
			}
			double gave = 0.0, had = 0.0, most = pool.most;
			std::string id = pool.id;
			const std::vector<int32_t> each = gives(table, lab.tables().reactions, form);
			for (size_t s = 0; s < each.size(); ++s) {
				if (each[s] == 0) {
					continue;
				}
				const std::string giver(table.species(SpeciesId{ static_cast<int32_t>(s) }).id);
				const double was = at(start, giver), fell = was - at(end, giver);
				gave += each[s] * fell; // (what a first step leaves holds the rest still)
				if (fell > 0.0) {
					had += each[s] * was;
					if (was > most) {
						most = was;
						id = giver;
					}
				}
			}
			if (had > 0.0 && gave >= came * (1.0 - SEEN_SHARE)) {
				pool.start += had;
				pool.id = id;
			}
		}
		double took_most = 0.0;
		for (const auto &[form, pool] : pools) {
			const double share = pool.start > 0.0 ? std::min(1.0, pool.took / pool.start) : 0.0;
			if (pool.took <= pool.start * (1.0 + SEEN_SHARE) && share > p.share) {
				p.share = share;
				p.scarcer = pool.id;
				took_most = pool.took;
			}
		}
		if (p.scarcer.empty()) {
			for (const auto &[id, mol] : p.changes) {
				const std::string formula(table.species(table.find(id)).formula);
				if (mol >= 0.0 || id == "water" || std::find(p.took.begin(), p.took.end(), formula) == p.took.end()) {
					continue;
				}
				const double there = std::max(at(start, id), -mol + at(end, id));
				const double share = there > 0.0 ? std::min(1.0, -mol / there) : 1.0;
				if (share > p.share) {
					p.share = share;
					p.scarcer = id;
					took_most = -mol;
				}
			}
		}
		p.seen = p.share >= SEEN_SHARE && took_most >= SEEN_MOL;
		// what it forms, each species of a share of its largest
		double species_largest = 0.0;
		for (const auto &[id, mol] : p.changes) {
			species_largest = std::max(species_largest, std::fabs(mol));
		}
		for (const auto &[id, mol] : p.changes) {
			if (mol <= 0.0 || mol < KEY_SHARE * species_largest || id == "water") {
				continue;
			}
			const chem::SpeciesDef &d = table.species(table.find(id));
			Formed f;
			f.species = id;
			f.formula = chem::written(d.formula);
			f.phase = phase_char(d.phase);
			f.does = d.phase == Phase::Solid ? "falls out" : d.phase == Phase::Gas ? "leaves as a gas" : "";
			f.met = met == nullptr || met->met.count(id) > 0;
			p.formed.push_back(f);
		}
		out.push_back(std::move(p));
	}
	return out;
}

std::set<int32_t> family(const chem::SpeciesTable &table, std::span<const chem::Reaction> reactions, SpeciesId s) {
	std::set<int32_t> fam{ s.index };
	for (const auto &[ion, count] : table.as_species(s)) {
		fam.insert(ion.index);
	}
	// (Stage 1544) and the hydrogen or hydroxide ion it gives up of its own, as hydrochloric acid's is of its ions
	for (const char *ion : { "hydrogen_ion", "hydroxide_ion" }) {
		const std::vector<int32_t> each = gives(table, reactions, table.find(ion).index);
		if (std::any_of(fam.begin(), fam.end(), [&](int32_t s) { return each[static_cast<size_t>(s)] > 0; })) {
			fam.insert(table.find(ion).index);
		}
	}
	// (the hubs, water and its ions, are free on a side and never added: every substance's water has them)
	for (bool grew = true; grew;) {
		grew = false;
		for (const chem::Reaction &r : reactions) {
			for (const bool reactants : { true, false }) {
				bool all = true, own = false;
				for (const auto &[sp, n] : side(r, reactants)) {
					const bool hub = hub_id(table, sp);
					own = own || (!hub && fam.count(sp) > 0);
					all = all && (hub || fam.count(sp) > 0);
				}
				if (!all || !own) {
					continue;
				}
				for (const auto &[sp, n] : side(r, !reactants)) {
					if (!hub_id(table, sp) && !table.species(SpeciesId{ sp }).wall) {
						grew = fam.insert(sp).second || grew;
					}
				}
			}
		}
	}
	return fam;
}

void mark_joins(const chem::SpeciesTable &table, std::span<const chem::Reaction> reactions, std::string_view a, std::string_view b, std::vector<Process> &processes) {
	const std::set<int32_t> fa = family(table, reactions, table.find(a)), fb = family(table, reactions, table.find(b));
	for (Process &p : processes) {
		bool of_a = false, of_b = false;
		for (const auto &[id, mol] : p.changes) {
			if (mol >= 0.0) {
				continue;
			}
			const int32_t s = table.find(id).index;
			of_a = of_a || (fa.count(s) > 0 && fb.count(s) == 0);
			of_b = of_b || (fb.count(s) > 0 && fa.count(s) == 0);
		}
		p.joins = of_a && of_b;
	}
}

Result predict(const Ask &ask, const Tables &tables, const compendium::Memory *met, const chemdata::Sources *sources) {
	Result r;
	if (tables.species == nullptr) {
		r.why = "no tables";
		return r;
	}
	const chem::SpeciesTable &table = *tables.species;
	// what may be asked: two substances the tables have, each no ion alone and no vessel's wall, not water (the tube's own)
	for (const std::string &id : { ask.a, ask.b }) {
		if (std::string no = refused(table, id); !no.empty()) {
			r.why = std::move(no);
			return r;
		}
		if (met != nullptr && met->met.count(id) == 0) {
			r.unmet.push_back(id);
		}
	}
	if (!r.unmet.empty()) {
		r.why = "not met yet: " + r.unmet.front() + (r.unmet.size() > 1 ? " and " + r.unmet.back() : std::string());
		return r;
	}
	if (ask.a == ask.b) {
		r.why = "two substances, not one twice";
		return r;
	}
	if (!(ask.mol_a > 0.0) || !(ask.mol_b > 0.0) || !(ask.water_g > 0.0) || !(ask.seconds > 0.0) || !(ask.celsius > -30.0 && ask.celsius < 100.0)) {
		r.why = "amounts, water and time above nought, and a temperature at which the tube's water is liquid";
		return r;
	}
	std::string add;
	if (ask.add == "acid" || ask.add == "base") {
		add = ask.add == "acid" ? "hydrochloric_acid_aq" : "sodium_hydroxide_aq";
		if (table.find(add).index < 0 || !(ask.add_mol > 0.0)) {
			r.why = "the tables have no " + add + ", or no amount of it was given";
			return r;
		}
	} else if (!ask.add.empty()) {
		r.why = "add is \"acid\" or \"base\"";
		return r;
	}

	// the tube as asked
	Tube t = run_tube(ask, tables, ask.celsius, ask.seconds, add, met, true);
	r.tubes = 1;
	if (!t.lab) {
		r.why = t.why;
		return r;
	}
	r.steps += t.lab->step();
	r.lab_seconds += ask.seconds;
	if (!t.why.empty()) {
		r.why = t.why;
		return r;
	}
	const std::span<const chem::Reaction> reactions = t.lab->tables().reactions;
	mark_joins(table, reactions, ask.a, ask.b, t.processes);
	r.processes = t.processes;
	r.colour_start = t.colour_start;
	r.colour_end = t.colour_end;
	const std::string colours = t.colour_start != t.colour_end && !t.colour_end.empty() ? "; the liquid turns from " + (t.colour_start.empty() ? std::string("clear") : t.colour_start) + " to " + t.colour_end : "";
	for (const Process &p : r.processes) {
		if (p.joins && p.seen) {
			r.kind = Kind::reacts;
			std::string forms;
			for (const Formed &f : p.formed) {
				if (!f.does.empty()) {
					forms += "; " + f.formula + " " + f.does;
				}
			}
			r.why = p.equation + ": " + percent(p.share) + " of the " + chem::written(table.species(table.find(p.scarcer)).formula) + " in " + number(ask.seconds / 60.0, "%.3g") + " min at " +
					number(ask.celsius, "%.3g") + " C" + forms + colours;
			return r;
		}
	}

	// none joins them: why not. The reactions the lab knows that could: one side of each of both (of what each is or makes
	// in water, the other not), water and its ions free
	const std::set<int32_t> fa = family(table, reactions, table.find(ask.a)), fb = family(table, reactions, table.find(ask.b));
	struct Joining {
		const chem::Reaction *reaction = nullptr;
		bool reactants = true; // the side consumed
		double log10_k = 0.0, log10_q = 0.0;
		bool rated = false;
	};
	std::vector<Joining> joining;
	const double kelvin = ask.celsius + 273.15, water_kg = ask.water_g / 1000.0;
	for (const chem::Reaction &x : reactions) {
		for (const bool reactants : { true, false }) {
			bool all = true, of_a = false, of_b = false;
			for (const auto &[sp, n] : side(x, reactants)) {
				const bool a = fa.count(sp) > 0, b = fb.count(sp) > 0;
				all = all && (a || b || hub_id(table, sp));
				of_a = of_a || (a && !b);
				of_b = of_b || (b && !a);
			}
			if (all && of_a && of_b) {
				Joining j;
				j.reaction = &x;
				j.reactants = reactants;
				j.log10_k = log10_k(table, x, reactants, kelvin);
				j.log10_q = log10_q(table, x, reactants, t.end, water_kg);
				j.rated = x.kinetics().law != chem::Kinetics::Law::Equilibrium && x.kinetics().law != chem::Kinetics::Law::None;
				joining.push_back(j);
			}
		}
	}
	r.reactions_searched = static_cast<int>(reactions.size());
	if (joining.empty()) {
		// (a) the engine's reach, not nature's
		r.kind = Kind::unknown;
		r.why = "the lab knows no process that joins them: none of its " + std::to_string(reactions.size()) +
				" reactions (data/reactions.json, and each salt's dissolving in data/species.json) takes of both " + ask.a + " and " + ask.b +
				", or of what each makes in water. That is the engine's reach, not a claim about nature" + colours;
		r.sources = { cite(sources, "reactions.json"), cite(sources, "species.json") };
		return r;
	}
	// (b) one that goes forward (K at least 1, or not known) by a rate law: slow
	const auto slow = std::find_if(joining.begin(), joining.end(), [](const Joining &j) { return j.rated && !(j.log10_k < 0.0); });
	if (slow != joining.end()) {
		r.kind = Kind::slow;
		r.reaction = std::string(slow->reaction->id());
		r.reaction_equation = own_equation(table, *slow->reaction, slow->reactants);
		// the tube run an hour at each temperature: its own rate law, and all else the hour does to it (the surface
		// shrinking, the driver used or buffered, the heat), as the bench would
		double share[2] = { 0.0, 0.0 };
		const double temps[2] = { SLOW_COLD_C, SLOW_HOT_C };
		for (int k = 0; k < 2; ++k) {
			Tube hour = run_tube(ask, tables, temps[k], SLOW_SECONDS, add, met, false);
			r.tubes += 1;
			if (hour.lab) {
				r.steps += hour.lab->step();
				r.lab_seconds += SLOW_SECONDS;
				mark_joins(table, reactions, ask.a, ask.b, hour.processes);
				share[k] = joined_share(hour.processes);
			}
		}
		r.share_cold = share[0];
		r.share_hot = share[1];
		r.why = "it would go, but slowly: " + r.reaction_equation + ", about " + percent(r.share_cold) + " in an hour at " + number(SLOW_COLD_C, "%.0f") + " C and " + percent(r.share_hot) +
				" at " + number(SLOW_HOT_C, "%.0f") + " C, by its own rate law" + colours;
		r.sources = law_sources(table, *slow->reaction, sources);
		return r;
	}
	// (c) it goes back: of those that would join them, the one nearest to going (K over Q the most)
	const auto nearest = std::max_element(joining.begin(), joining.end(), [](const Joining &x, const Joining &y) {
		const auto gap = [](const Joining &j) { return std::isnan(j.log10_k) ? -std::numeric_limits<double>::infinity() : std::isfinite(j.log10_q) ? j.log10_k - j.log10_q : j.log10_k; };
		return gap(x) < gap(y);
	});
	r.kind = Kind::back;
	r.reaction = std::string(nearest->reaction->id());
	r.reaction_equation = own_equation(table, *nearest->reaction, nearest->reactants);
	r.log10_k = nearest->log10_k;
	r.log10_q = nearest->log10_q;
	r.why = "it goes back: " + r.reaction_equation +
			(std::isnan(r.log10_k) ? std::string(", its K not known (a term has no Gibbs energy)")
								   : ", K = " + number(chem::portable::pow(10.0, r.log10_k), "%.2g") + " at " + number(ask.celsius, "%.3g") + " C from its own Gibbs energy" +
							(std::isfinite(r.log10_q) ? ", against Q = " + number(chem::portable::pow(10.0, r.log10_q), "%.2g") + " in the tube at the end" : std::string())) +
			": nothing you would see" + colours;
	r.sources = gibbs_sources(table, *nearest->reaction, sources);
	return r;
}

std::string to_json(const Result &r) {
	const auto num = [](double x) { return std::isfinite(x) ? nlohmann::json(x) : nlohmann::json(nullptr); };
	nlohmann::json j = { { "kind", name_of(r.kind) }, { "said", r.why } };
	if (!r.unmet.empty()) {
		j["unmet"] = r.unmet;
	}
	nlohmann::json ps = nlohmann::json::array();
	for (const Process &p : r.processes) {
		nlohmann::json formed = nlohmann::json::array();
		for (const Formed &f : p.formed) {
			formed.push_back({ { "species", f.species }, { "formula", f.formula }, { "phase", std::string(1, f.phase) }, { "does", f.does }, { "met", f.met } });
		}
		nlohmann::json changes = nlohmann::json::object();
		for (const auto &[id, mol] : p.changes) {
			changes[id] = mol;
		}
		ps.push_back({ { "equation", p.equation }, { "ionic", p.ionic }, { "whole", p.whole }, { "reactions", p.reactions }, { "mol", p.mol }, { "scarcer", p.scarcer },
				{ "share", p.share }, { "heat_kj_mol", p.heat_kj_mol ? nlohmann::json(*p.heat_kj_mol) : nlohmann::json(nullptr) }, { "formed", formed }, { "seen", p.seen },
				{ "joins", p.joins }, { "changes_mol", changes } });
	}
	j["processes"] = ps;
	if (r.kind == Kind::slow || r.kind == Kind::back) {
		j["reaction"] = r.reaction;
		j["reaction_equation"] = r.reaction_equation;
	}
	if (r.kind == Kind::unknown) {
		j["reactions_searched"] = r.reactions_searched;
	}
	if (r.kind == Kind::slow) {
		j["share_hour"] = { { std::to_string(static_cast<int>(SLOW_COLD_C)) + "C", r.share_cold }, { std::to_string(static_cast<int>(SLOW_HOT_C)) + "C", r.share_hot } };
	}
	if (r.kind == Kind::back) {
		j["log10_k"] = num(r.log10_k);
		j["log10_q"] = num(r.log10_q);
	}
	nlohmann::json src = nlohmann::json::array();
	for (const Cite &c : r.sources) {
		src.push_back({ { "path", c.path }, { "kind", c.kind }, { "said", c.said } });
	}
	j["sources"] = src;
	j["colour"] = { { "start", r.colour_start }, { "end", r.colour_end } };
	j["cost"] = { { "tubes", r.tubes }, { "steps", r.steps }, { "lab_seconds", r.lab_seconds } };
	return j.dump(1, '\t');
}

std::string check_CP1(std::span<const Process> predicted, std::span<const Process> bench, bool joining_only) {
	const auto key = [](const Process &p) { return std::pair(std::set<std::string>(p.took.begin(), p.took.end()), std::set<std::string>(p.made.begin(), p.made.end())); };
	const auto text = [](const Process &p) { return p.ionic + " (" + percent(p.share) + ")"; };
	const auto find = [&](std::span<const Process> in, const Process &p) -> const Process * {
		for (const Process &q : in) {
			if (key(q) == key(p)) {
				return &q;
			}
		}
		return nullptr;
	};
	for (int side = 0; side < 2; ++side) {
		const std::span<const Process> one = side == 0 ? predicted : bench, other = side == 0 ? bench : predicted;
		for (const Process &p : one) {
			if (!p.seen || (joining_only && !p.joins)) {
				continue;
			}
			const Process *q = find(other, p);
			if (q == nullptr) {
				return std::string("CP1: ") + (side == 0 ? "the calculator's " : "the bench's ") + text(p) + " is not the " + (side == 0 ? "bench's" : "calculator's");
			}
			const double gap = std::fabs(p.share - q->share), allowed = std::max(CP1_POINTS, CP1_SHARE * std::max(p.share, q->share));
			if (gap > allowed) {
				return "CP1: " + (side == 0 ? text(p) + " against the bench's " + text(*q) : text(*q) + " against the bench's " + text(p)) + ": " + percent(gap) + " apart, " +
						percent(allowed) + " allowed";
			}
		}
	}
	return {};
}

std::vector<Pair> pairs_mixed(std::string_view tutorial_json, std::string_view bench_json, std::string_view where) {
	std::set<Pair> found;
	const nlohmann::json bench = nlohmann::json::parse(bench_json, nullptr, false);
	const nlohmann::json tutorial = nlohmann::json::parse(tutorial_json, nullptr, false);
	if (!bench.is_object() || !bench.contains("items")) {
		return {};
	}
	std::map<std::string, std::set<std::string>> holds; // a vessel's id: what it may hold now
	const auto meet = [&](const std::set<std::string> &x, const std::set<std::string> &y) {
		for (const std::string &a : x) {
			for (const std::string &b : y) {
				if (a != b) {
					found.insert(Pair{ std::min(a, b), std::max(a, b), std::string(where) });
				}
			}
		}
	};
	for (const nlohmann::json &item : bench["items"]) {
		if (!item.is_object() || item.value("kind", std::string()) != "vessel" || !item.contains("id")) {
			continue;
		}
		std::set<std::string> &h = holds[item["id"].get<std::string>()];
		if (item.contains("contents") && item["contents"].is_object()) {
			for (auto it = item["contents"].begin(); it != item["contents"].end(); ++it) {
				if (it.key() != "water") {
					h.insert(it.key());
				}
			}
		}
		meet(h, h); // (given together)
	}
	if (tutorial.is_object() && tutorial.contains("steps")) {
		for (const nlohmann::json &step : tutorial["steps"]) {
			if (!step.is_object() || !step.contains("play") || !step["play"].is_array()) {
				continue;
			}
			for (const nlohmann::json &g : step["play"]) {
				if (!g.is_object() || !g.contains("drag") || !g["drag"].is_array() || g["drag"].size() != 2 || !g["drag"][0].is_string() || !g["drag"][1].is_string()) {
					continue;
				}
				const std::string from = g["drag"][0].get<std::string>(), to = g["drag"][1].get<std::string>();
				if (from.rfind("item:", 0) != 0 || to.rfind("item:", 0) != 0) {
					continue;
				}
				const auto x = holds.find(from.substr(5)), y = holds.find(to.substr(5));
				if (x == holds.end() || y == holds.end() || x == y) {
					continue;
				}
				meet(x->second, y->second);
				std::set<std::string> both = x->second; // (a pour, a pipette's taking or giving: what each may hold now)
				both.insert(y->second.begin(), y->second.end());
				x->second = both;
				y->second = both;
			}
		}
	}
	return std::vector<Pair>(found.begin(), found.end());
}

// ---- (Stage 1404, §13.32) what the screen draws of it

std::string refused(const chem::SpeciesTable &table, std::string_view id) {
	const SpeciesId s = table.find(id);
	const std::string name(id);
	if (s.index < 0) {
		return "the tables have no " + name;
	}
	const chem::SpeciesDef &d = table.species(s);
	if (d.charge != 0) {
		return name + " is an ion: no substance alone (ask for one of its salts)";
	}
	if (d.phase == Phase::Gas) {
		return name + " is a gas: ask for it dissolved";
	}
	if (d.wall || id == "water") {
		return id == "water" ? std::string("water is the tube's own: ask for two substances in it") : name + " is a vessel's wall";
	}
	return {};
}

std::string how_added(const chem::SpeciesTable &table, const Ask &ask, const std::function<std::string(std::string_view)> &name) {
	const SpeciesId b = table.find(ask.b);
	if (table.find(ask.a).index < 0 || b.index < 0) {
		return {};
	}
	// as tube_bench sets it out: B dissolved goes in a tenth of the water, poured; a liquid poured as it is; a solid tipped
	const Phase pb = table.species(b).phase;
	const double carried_kg = pb == Phase::Aqueous ? CARRIER_SHARE * ask.water_g / 1000.0 : 0.0;
	std::string out = name(ask.a) + " in " + number(ask.water_g / 1000.0 - carried_kg, "%.3g") + " kg of water";
	if (ask.add == "acid" || ask.add == "base") {
		out += ", with " + number(ask.add_mol, "%.3g") + " mol of " + name(ask.add == "acid" ? "hydrochloric_acid_aq" : "sodium_hydroxide_aq") + " added";
	}
	out += "; " + name(ask.b) +
			(pb == Phase::Aqueous ? " poured in, dissolved in " + number(carried_kg, "%.3g") + " kg of water" : pb == Phase::Liquid ? std::string(" poured in, as a liquid") : std::string(" tipped in, as a solid"));
	return out;
}

std::vector<Term> terms_of(const chem::SpeciesTable &table, std::string_view equation, const Ask &ask, const compendium::Memory *met) {
	std::vector<Term> out;
	const size_t arrow = equation.find(" -> ");
	if (arrow == std::string_view::npos) {
		return out;
	}
	const auto is_met = [&](std::string_view id) { return met == nullptr || met->met.count(std::string(id)) > 0; };
	for (int side = 0; side < 2; ++side) {
		std::string_view rest = side == 0 ? equation.substr(0, arrow) : equation.substr(arrow + 4);
		while (!rest.empty()) {
			const size_t plus = rest.find(" + ");
			std::string_view piece = rest.substr(0, plus);
			rest = plus == std::string_view::npos ? std::string_view() : rest.substr(plus + 3);
			Term t;
			t.product = side == 1;
			if (const size_t space = piece.find(' '); space != std::string_view::npos && space > 0 && std::isdigit(static_cast<unsigned char>(piece[0]))) {
				t.coefficient = std::string(piece.substr(0, space));
				piece = piece.substr(space + 1);
			}
			const size_t open = piece.rfind('(');
			t.formula = std::string(piece.substr(0, open));
			t.phase = open == std::string_view::npos ? std::string() : std::string(piece.substr(open + 1, piece.size() - open - 2));
			const char want = t.phase == "aq" ? 'a' : t.phase.empty() ? '?' : t.phase[0];
			// the ones asked; one of the formula in its phase; a neutral one of it in any phase; the met first
			std::string exact, any;
			bool exact_met = false, any_met = false;
			for (const std::string *asked : { &ask.a, &ask.b }) {
				const SpeciesId s = table.find(*asked);
				if (t.species.empty() && s.index >= 0 && chem::written(table.species(s).formula) == t.formula) {
					t.species = *asked;
				}
			}
			for (const chem::SpeciesDef &d : table.all_species()) {
				if (!t.species.empty()) {
					break;
				}
				if (d.wall || d.charge != 0 || chem::written(d.formula) != t.formula) {
					continue;
				}
				const bool m = is_met(d.id);
				if (phase_char(d.phase) == want && (exact.empty() || (m && !exact_met))) {
					exact = std::string(d.id);
					exact_met = m;
				}
				if (any.empty() || (m && !any_met)) {
					any = std::string(d.id);
					any_met = m;
				}
			}
			if (t.species.empty()) {
				t.species = !exact.empty() ? exact : any;
			}
			out.push_back(std::move(t));
		}
	}
	return out;
}

namespace {

// a species' formation enthalpy's source (or its dissolving's, where the build makes its thermo from it)
std::vector<Cite> hf_sources(const std::string &id, const chemdata::Sources *sources) {
	const std::string base = "species.json/species/" + id;
	Cite hf = cite(sources, base + "/thermo/hf_kj");
	if (sources != nullptr && hf.kind.empty() && id != "water") {
		if (Cite d = cite(sources, base + "/dissolves"); !d.kind.empty()) {
			return { d };
		}
	}
	return { hf };
}

page::Fact fact_from(std::string id, std::string label, std::string value, std::string how, const std::vector<Cite> &cites, const chemdata::Sources *sources) {
	page::Fact f;
	f.id = std::move(id);
	f.label = std::move(label);
	f.value = std::move(value);
	f.how = std::move(how);
	for (const Cite &c : cites) {
		if (std::none_of(f.sources.begin(), f.sources.end(), [&](const page::Source &s) { return s.path == c.path; })) {
			f.sources.push_back(page::Source{ c.path, sources != nullptr ? sources->of(c.path) : nullptr });
		}
	}
	return f;
}

const chem::Reaction *reaction_of(std::span<const chem::Reaction> reactions, std::string_view id) {
	for (const chem::Reaction &x : reactions) {
		if (x.id() == id) {
			return &x;
		}
	}
	return nullptr;
}

} // namespace

std::vector<const Process *> shown(const Result &r) {
	std::vector<const Process *> out;
	if (r.kind == Kind::reacts) {
		for (const Process &p : r.processes) {
			if (p.joins && p.seen) {
				out.push_back(&p);
			}
		}
	}
	return out;
}

std::vector<page::Fact> facts_of(const Result &r, const Ask &ask, const Tables &tables, const chemdata::Sources *sources) {
	std::vector<page::Fact> out;
	if (tables.species == nullptr) {
		return out;
	}
	const chem::SpeciesTable &table = *tables.species;
	const std::string run = "worked out by the lab's own steps: a hidden tube run " + number(ask.seconds / 60.0, "%.3g") + " lab minutes at " + number(ask.celsius, "%.3g") + " C";
	const std::vector<const Process *> ps = shown(r);
	for (size_t n = 0; n < ps.size(); ++n) {
		const Process &p = *ps[n];
		std::vector<Cite> laws;
		for (const std::string &id : p.reactions) {
			if (const chem::Reaction *x = reaction_of(tables.reactions, id)) {
				for (const Cite &c : law_sources(table, *x, sources)) {
					laws.push_back(c);
				}
			}
		}
		const SpeciesId sc = table.find(p.scarcer);
		out.push_back(fact_from("predict:share:" + std::to_string(n), "how far", percent(p.share) + " of the " + (sc.index >= 0 ? chem::written(table.species(sc).formula) : p.scarcer),
				run + ", by each reaction's own law", laws, sources));
		if (p.heat_kj_mol) {
			std::vector<Cite> hfs;
			for (const auto &[id, mol] : p.changes) {
				for (const Cite &c : hf_sources(id, sources)) {
					hfs.push_back(c);
				}
			}
			out.push_back(fact_from("predict:heat:" + std::to_string(n), "heat", number(*p.heat_kj_mol, "%.3g") + " kJ per mole of the equation",
					"its terms' standard enthalpies of formation, over the moles of its equation (a sign's heat, §13.24)", hfs, sources));
		}
	}
	if (r.kind == Kind::unknown) {
		out.push_back(fact_from("predict:reach", "reach", std::to_string(r.reactions_searched) + " reactions",
				"every reaction the lab knows, looked through for one that takes of both: the engine's reach, not a claim about nature", r.sources, sources));
	} else if (r.kind == Kind::slow) {
		const std::string law = "the tube run an hour by its own rate law, all else the hour does to it as the bench would";
		out.push_back(fact_from("predict:cold", "in an hour at 25 C", percent(r.share_cold), law + ", at " + number(SLOW_COLD_C, "%.0f") + " C", r.sources, sources));
		out.push_back(fact_from("predict:hot", "in an hour at 80 C", percent(r.share_hot), law + ", at " + number(SLOW_HOT_C, "%.0f") + " C", r.sources, sources));
	} else if (r.kind == Kind::back) {
		if (std::isfinite(r.log10_k)) {
			out.push_back(fact_from("predict:k", "K", page::figures(chem::portable::pow(10.0, r.log10_k)),
					"from its own standard Gibbs energy at " + number(ask.celsius, "%.3g") + " C: the sum of each term's enthalpy less the temperature times its entropy", r.sources, sources));
		}
		if (std::isfinite(r.log10_q)) {
			out.push_back(fact_from("predict:q", "Q", page::figures(chem::portable::pow(10.0, r.log10_q)),
					"the tube's own amounts at the end, in mol per kg of water (a solid or a liquid 1): " + run, {}, sources));
		}
	}
	return out;
}

Note note_of(const chem::SpeciesTable &table, const Result &r, const Ask &ask) {
	const auto formula = [&](const std::string &id) {
		const SpeciesId s = table.find(id);
		return s.index >= 0 ? chem::written(table.species(s).formula) : id;
	};
	Note n;
	n.label = formula(ask.a) + " + " + formula(ask.b);
	if (n.label.size() > 24) {
		n.label = formula(ask.a).substr(0, 11) + "+" + formula(ask.b).substr(0, 12);
	}
	const std::vector<const Process *> ps = shown(r);
	switch (r.kind) {
	case Kind::reacts:
		n.value = ps.empty() ? 0.0 : 100.0 * ps.front()->share;
		n.unit = "% reacted";
		break;
	case Kind::slow:
		n.value = 100.0 * r.share_hot;
		n.unit = "% in an hour at 80 C (slow)";
		break;
	case Kind::back:
		n.value = std::isfinite(r.log10_k) ? r.log10_k : 0.0;
		n.unit = "log10 K (goes back)";
		break;
	default:
		n.value = 0.0;
		n.unit = "% (no process known)";
		break;
	}
	return n;
}

bool calculator_allowed(std::string_view bench_json, Where where) {
	return reftab::given(bench_json, where).calculator; // (Stage 1433: one rule for every aid a bench gives)
}

// ---- the job: a worker thread of its own
struct Job::State {
	Ask ask;
	Tables tables;
	std::optional<compendium::Memory> met;
	const chemdata::Sources *sources = nullptr;
	Result result;
	std::atomic<bool> done{ false };
	double ms = 0.0;
	bool joined = false;
	const std::atomic<bool> *held = nullptr; // (Stage 1456) a test's hold on its start
#ifdef LAB_PREDICT_PTHREAD
	pthread_t thread{};
#elif defined(_WIN32)
	void *thread = nullptr;
#else
	std::thread thread;
#endif
	void work() {
		while (held != nullptr && held->load(std::memory_order_acquire)) {
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
		}
		const auto t0 = std::chrono::steady_clock::now();
		result = predict(ask, tables, met ? &*met : nullptr, sources);
		ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
		done.store(true, std::memory_order_release);
	}
	void join() {
		if (joined) {
			return;
		}
		joined = true;
#ifdef LAB_PREDICT_PTHREAD
		pthread_join(thread, nullptr);
#elif defined(_WIN32)
		os::thread_join(thread);
#else
		thread.join();
#endif
	}
};

namespace {
// the lab's steps are written for a process's first thread's stack (8 MB), as the stepper's (ui.cpp)
constexpr size_t JOB_STACK = size_t{ 8 } << 20;
} // namespace

Job::Job(Ask ask, Tables tables, std::optional<compendium::Memory> met, const chemdata::Sources *sources, const std::atomic<bool> *held) :
		state_(std::make_unique<State>()) {
	State &s = *state_;
	s.held = held;
	s.ask = std::move(ask);
	s.tables = tables;
	s.met = std::move(met);
	s.sources = sources;
#ifdef LAB_PREDICT_PTHREAD
	pthread_attr_t attr;
	pthread_attr_init(&attr);
	pthread_attr_setstacksize(&attr, JOB_STACK);
#if defined(__APPLE__)
	pthread_attr_set_qos_class_np(&attr, QOS_CLASS_UTILITY, 0); // (off the frame: below the screen's and the stepper's)
#endif
	const int failed = pthread_create(
			&s.thread, &attr,
			[](void *state) -> void * {
				static_cast<State *>(state)->work();
				return nullptr;
			},
			&s);
	pthread_attr_destroy(&attr);
	if (failed != 0) {
		throw std::system_error(failed, std::generic_category(), "the calculator's thread");
	}
#elif defined(_WIN32)
	s.thread = os::thread_start(JOB_STACK, [](void *state) { static_cast<State *>(state)->work(); }, &s);
	if (s.thread == nullptr) {
		throw std::system_error(std::make_error_code(std::errc::resource_unavailable_try_again), "the calculator's thread");
	}
#else
	s.thread = std::thread([&s] { s.work(); });
#endif
}

Job::~Job() {
	state_->join();
}

bool Job::done() const {
	return state_->done.load(std::memory_order_acquire);
}

void Job::wait() {
	state_->join();
}

const Result &Job::result() {
	wait();
	return state_->result;
}

double Job::ms() const {
	return done() ? state_->ms : 0.0;
}

} // namespace lab::predict
