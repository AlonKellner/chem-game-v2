#include "phases.hpp"

#include "salts.hpp"

#include "chem/math.hpp"
#include "chem/thermo.hpp"
#include "chem/world.hpp"
#include "chemdata/estimate.hpp"

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <map>
#include <optional>

namespace chemdata::detail {

namespace {

constexpr const char *FILE_NAME = "estimators.json";
constexpr double T25 = 298.15; // K
constexpr double ATM_BAR = chem::P_ATMOSPHERE / chem::P_STANDARD;

// what estimators.json says of phases
struct Rules {
	double dense = 0.0; // a solid's density over its liquid's at the melting point
	double supercools = 0.0; // of its melting point, K a K
	double nucleation = 0.0, exponent = 0.0; // the first crystal's: 1/kg/s, and B / ln^2 S where it comes
	double attach = 0.0; // mol/m^2/s
	double grain = 0.0; // m
	std::map<std::string, double> kopp;
	double tb = 0.0, tm = 0.0, vap = 0.0, fus = 0.0; // Joback and Reid's sums at no group: K, K, J/mol, J/mol
	std::array<double, 4> cp{};
	struct Group {
		double tb = 0.0, tm = 0.0, vap = 0.0, fus = 0.0;
		std::array<double, 4> cp{};
	};
	std::map<std::string, Group> groups;
	double fuller = 0.0, fuller_power = 0.0, air_volume = 0.0, air_mass = 0.0, fuller_ring = 0.0;
	std::map<std::string, double> fuller_atoms;
};

std::optional<Rules> rules_of(const Files &files) {
	if (!has(files, FILE_NAME)) {
		return std::nullopt;
	}
	const std::string file = files.where + FILE_NAME;
	const auto number = [&](const json &v, const std::string &where) {
		if (!v.is_number()) {
			fail(file, where + " is not a number");
		}
		return v.get<double>();
	};
	const auto cubic = [&](const json &v, const std::string &where) {
		if (!v.is_array() || v.size() != 4) {
			fail(file, where + " is not four numbers");
		}
		return std::array<double, 4>{ number(v[0], where), number(v[1], where), number(v[2], where), number(v[3], where) };
	};
	Rules r;
	try {
		const json j = load(files, FILE_NAME, "chem-estimators/1");
		if (!j.contains("phases")) {
			return std::nullopt;
		}
		const json &p = j.at("phases");
		r.dense = p.at("solid_over_liquid").get<double>();
		r.supercools = p.at("supercools").get<double>();
		r.nucleation = p.at("nucleation").get<double>();
		r.exponent = p.at("first_crystal_exponent").get<double>();
		r.attach = p.at("attachment").get<double>();
		r.grain = p.at("grain_um").get<double>() * 1e-6;
		for (const auto &[name, v] : j.at("kopp").items()) {
			r.kopp[name] = number(v, "kopp/" + name);
		}
		const json &jo = j.at("joback");
		r.tb = jo.at("tb").get<double>();
		r.tm = jo.at("tm").get<double>();
		r.vap = jo.at("hvap_kj").get<double>() * 1e3;
		r.fus = jo.at("hfus_kj").get<double>() * 1e3;
		r.cp = cubic(jo.at("cp"), "joback/cp");
		for (const auto &[name, g] : jo.at("groups").items()) {
			r.groups[name] = { g.at("tb").get<double>(), g.at("tm").get<double>(), g.at("hvap_kj").get<double>() * 1e3, g.at("hfus_kj").get<double>() * 1e3,
				cubic(g.at("cp"), "joback/groups/" + name + "/cp") };
		}
		const json &f = j.at("fuller");
		r.fuller = f.at("constant").get<double>();
		r.fuller_power = f.at("power").get<double>();
		r.air_volume = f.at("air_volume").get<double>();
		r.air_mass = f.at("air_mass").get<double>();
		r.fuller_ring = f.at("ring").get<double>();
		for (const auto &[name, v] : f.at("atoms").items()) {
			r.fuller_atoms[name] = number(v, "fuller/atoms/" + name);
		}
	} catch (const json::exception &e) {
		fail(file, e.what());
	}
	if (!(r.dense > 0.0) || !(r.supercools > 0.0 && r.supercools < 1.0) || !(r.nucleation > 0.0) || !(r.exponent > 0.0) || !(r.attach > 0.0) || !(r.grain > 0.0)) {
		fail(file, "phases: every number is above nought, and what a liquid supercools by is a share of its melting point");
	}
	return r;
}

bool same_substance(const SpeciesRow &a, const SpeciesRow &b) {
	return !a.wall && !b.wall && a.charge == 0 && b.charge == 0 && a.formula == b.formula && a.form == b.form &&
			(!a.has_structure || !b.has_structure || same_constitution(a.structure, b.structure));
}

// the species that is `row`'s substance in a phase, or -1
int sibling(const TableSet &set, const SpeciesRow &row, chem::Phase phase) {
	for (size_t s = 0; s < set.species.size(); ++s) {
		if (set.species[s].phase->phase == phase && same_substance(set.species[s], row)) {
			return static_cast<int>(s);
		}
	}
	return -1;
}

double molar_kg(const TableSet &set, const SpeciesRow &row) {
	int64_t ug = 0;
	for (size_t e = 0; e < set.symbols.size(); ++e) {
		ug += row.atoms[e] * set.masses[e];
	}
	return static_cast<double>(ug) / 1e9;
}

double kopp(const TableSet &set, const Rules &r, const SpeciesRow &row) {
	double sum = 0.0;
	for (size_t e = 0; e < set.symbols.size(); ++e) {
		const auto found = r.kopp.find(set.symbols[e]);
		sum += static_cast<double>(row.atoms[e]) * (found != r.kopp.end() ? found->second : r.kopp.at("other"));
	}
	return sum;
}

// Fuller, Schettler and Giddings's diffusion in air at 25 C and 1 atm, cm^2/s; none where an atom has no volume of theirs
std::optional<double> fuller(const TableSet &set, const Rules &r, const SpeciesRow &row) {
	double volume = 0.0;
	for (size_t e = 0; e < set.symbols.size(); ++e) {
		if (row.atoms[e] > 0) {
			const auto found = r.fuller_atoms.find(set.symbols[e]);
			if (found == r.fuller_atoms.end()) {
				return std::nullopt;
			}
			volume += static_cast<double>(row.atoms[e]) * found->second;
		}
	}
	int atoms = 0, bonds = 0; // the aromatic ones: in one piece, a ring for each bond past a tree's
	for (const SmilesAtom &atom : row.structure.atoms) {
		atoms += atom.aromatic ? 1 : 0;
	}
	for (const SmilesBond &bond : row.structure.bonds) {
		bonds += bond.order == 0 ? 1 : 0;
	}
	volume += atoms > 0 ? (bonds - atoms + 1) * r.fuller_ring : 0.0;
	const double m = molar_kg(set, row) * 1e3, pair = 2.0 / (1.0 / m + 1.0 / r.air_mass);
	const double sum = chem::cbrt(volume) + chem::cbrt(r.air_volume);
	return r.fuller * chem::pow(T25, r.fuller_power) / (chem::P_ATMOSPHERE * 1e-5 * chem::pow(pair, 0.5) * sum * sum);
}

// another phase's enthalpy and entropy at 25 C, from where it stands level with this one and what a mole takes going
// over there, each phase's heat capacity held
void level(const SpeciesRow &from, double kelvin, double joule, double gas_bar, SpeciesRow &to) {
	const double dt = kelvin - T25, l = chem::log(kelvin / T25);
	to.has_thermo = true;
	to.hf = from.hf + (from.cp - to.cp) * dt + joule;
	// (Stage 1165, GAME_SPEC §13.24) its enthalpy rests on an estimate where any of what makes it does: the other phase's
	// enthalpy or heat capacity, its own heat capacity, the change's temperature or heat
	const auto estimated = [](const SpeciesRow &row, std::initializer_list<const char *> whats) {
		return std::any_of(row.estimated.begin(), row.estimated.end(), [&](const std::pair<std::string, std::string> &e) {
			return std::any_of(whats.begin(), whats.end(), [&](const char *w) { return e.first == w; });
		});
	};
	to.hf_estimated = from.hf_estimated || estimated(from, { "cp" }) || estimated(to, { "cp", "melts", "fusion", "boils", "vaporization" });
	to.s0 = from.s0 + (from.cp - to.cp) * l + joule / kelvin + (gas_bar > 0.0 ? chem::GAS_CONSTANT * chem::log(gas_bar) : 0.0);
}

} // namespace

std::optional<Over> passes_at(const TableSet &set, int liquid, chem::Phase phase) {
	const SpeciesRow &from = set.species[static_cast<size_t>(liquid)];
	const int other = sibling(set, from, phase);
	if (other < 0 || !from.has_thermo || !set.species[static_cast<size_t>(other)].has_thermo) {
		return std::nullopt;
	}
	const SpeciesRow &to = set.species[static_cast<size_t>(other)];
	const double gas = phase == chem::Phase::Gas ? chem::GAS_CONSTANT * chem::log(ATM_BAR) : 0.0;
	const auto heat = [&](double t) { return to.hf - from.hf + (to.cp - from.cp) * (t - T25); };
	const auto entropy = [&](double t) { return to.s0 - gas - from.s0 + (to.cp - from.cp) * chem::log(t / T25); };
	double t = heat(T25) / entropy(T25);
	for (int i = 0; i < 50 && t > 0.0; ++i) { // (Newton's steps on the Gibbs energies' difference)
		t = heat(t) / entropy(t);
	}
	if (!(t > 0.0) || !std::isfinite(t)) {
		return std::nullopt;
	}
	return Over{ t, heat(t), other };
}

void read_passes(const json &s, SpeciesRow &row, const std::string &file) {
	const auto passes = [&](const char *key, SpeciesRow::Passes &out, std::initializer_list<const char *> own) {
		if (!s.contains(key)) {
			return;
		}
		const json &j = s.at(key);
		const auto wrong = [&] {
			fail(file, "species " + row.id + ": " + key + " is a liquid's (or, melting, a solid's): the celsius it goes over at under one atmosphere and the kj a mole takes, each above nought");
		};
		// (Stage 582) a solid's "melts" makes its liquid: its density and heat capacity are the liquid's
		const bool phase = row.phase->phase == chem::Phase::Liquid || (row.phase->phase == chem::Phase::Solid && std::string_view(key) == "melts");
		if (!phase || !row.has_thermo || !j.is_object() || !j.contains("celsius") || !j.contains("kj")) {
			wrong();
		}
		for (const auto &[name, v] : j.items()) {
			bool known = name == "celsius" || name == "kj";
			for (const char *k : own) {
				known = known || name == k;
			}
			if (!known || !v.is_number() || (name != "celsius" && !(v.get<double>() > 0.0))) {
				fail(file, "species " + row.id + ": " + key + ": \"" + name + "\" is no number of its, or is not above nought");
			}
		}
		out.kelvin = j.at("celsius").get<double>() + 273.15;
		out.joule = j.at("kj").get<double>() * 1e3;
		out.supercools = j.value("supercools", 0.0);
		out.density = j.value("density", 0.0);
		out.cp = j.value("cp", 0.0);
		out.cm2_s = j.value("cm2_s", 0.0);
		if (!(out.kelvin > 0.0) || !(out.supercools < out.kelvin)) {
			wrong();
		}
	};
	passes("melts", row.melts, { "supercools", "density", "cp" });
	passes("boils", row.boils, { "cp", "cm2_s" });
}

void add_phases(const Files &files, TableSet &set, Names &names) {
	const std::optional<Rules> rules = rules_of(files);
	const std::string file = files.where + "species.json";
	if (!rules) {
		return;
	}
	const size_t listed = set.species.size();
	const auto add = [&](SpeciesRow made, const char *text) {
		if (!names.add(static_cast<int>(set.species.size()), made.id, made.formula + "(" + text + ")")) {
			fail(file, "species " + made.id + " is listed, and is what " + set.species[static_cast<size_t>(made.made_from)].id + "'s other phase is named");
		}
		set.species.push_back(std::move(made));
	};
	for (size_t s = 0; s < listed; ++s) {
		const SpeciesRow row = set.species[s];
		if (row.phase->phase != chem::Phase::Liquid || row.wall || !row.has_thermo || !(row.density > 0.0)) {
			continue;
		}
		const std::optional<std::map<std::string, int>> groups = row.has_structure ? joback_groups(row.structure) : std::nullopt;
		double tb = rules->tb, tm = rules->tm, vap = rules->vap, fus = rules->fus;
		std::array<double, 4> cp = rules->cp;
		if (groups) {
			for (const auto &[name, n] : *groups) {
				const Rules::Group &g = rules->groups.at(name);
				tb += n * g.tb;
				tm += n * g.tm;
				vap += n * g.vap;
				fus += n * g.fus;
				for (size_t k = 0; k < 4; ++k) {
					cp[k] += n * g.cp[k];
				}
			}
		}
		// (its row is a liquid's at 25 C: an estimate that has it solid or boiled away there is wrong, and is not used)
		const auto blank = [&](std::string id, chem::Phase phase) {
			SpeciesRow out;
			out.id = std::move(id);
			out.formula = row.formula;
			out.phase = &phase_of(phase);
			out.atoms = row.atoms;
			out.has_structure = row.has_structure;
			out.structure = row.structure;
			out.form = row.form;
			out.made_from = static_cast<int>(s);
			return out;
		};
		const auto given = [&](SpeciesRow &out, double value, const char *what, const char *method, double estimate) {
			if (!(value > 0.0)) {
				out.estimated.emplace_back(what, method);
			}
			return value > 0.0 ? value : estimate;
		};
		if (sibling(set, row, chem::Phase::Solid) < 0 && (row.melts.kelvin > 0.0 || (groups && tm > 0.0 && tm < T25 && fus > 0.0))) {
			SpeciesRow solid = blank("solid_" + row.id, chem::Phase::Solid);
			SpeciesRow::Passes &melts = set.species[s].melts;
			const double kelvin = given(solid, row.melts.kelvin, "melts", "joback_melting", tm);
			const double joule = given(solid, row.melts.joule, "fusion", "joback_fusion", fus);
			melts.kelvin = kelvin;
			melts.joule = joule;
			solid.cp = given(solid, row.melts.cp, "cp", "kopp", kopp(set, *rules, row));
			solid.density = given(solid, row.melts.density, "density", "melt_density", rules->dense * row.density);
			solid.molar_volume = molar_kg(set, row) / solid.density * 1e-3;
			solid.grain = rules->grain;
			level(row, kelvin, -joule, 0.0, solid);
			add(std::move(solid), "s");
		}
		if (sibling(set, row, chem::Phase::Gas) < 0) {
			const std::optional<double> spreads = row.boils.cm2_s > 0.0 ? row.boils.cm2_s : fuller(set, *rules, row);
			if ((row.boils.kelvin > 0.0 || (groups && tb > T25 && vap > 0.0)) && (row.boils.cp > 0.0 || groups) && spreads) {
				SpeciesRow gas = blank(row.id + "_vapour", chem::Phase::Gas);
				SpeciesRow::Passes &boils = set.species[s].boils;
				const double kelvin = given(gas, row.boils.kelvin, "boils", "joback_boiling", tb);
				const double joule = given(gas, row.boils.joule, "vaporization", "joback_vaporization", vap);
				boils.kelvin = kelvin;
				boils.joule = joule;
				gas.cp = given(gas, row.boils.cp, "cp", "joback_heat_capacity", cp[0] + T25 * (cp[1] + T25 * (cp[2] + T25 * cp[3])));
				gas.air_diffusion = given(gas, row.boils.cm2_s, "air_diffusion", "fuller", *spreads) * 1e-4;
				gas.air_exponent = rules->fuller_power;
				level(row, kelvin, joule, ATM_BAR, gas);
				add(std::move(gas), "g");
			}
		}
	}
	// (Stage 582, GAME_SPEC §8 "A substance's phases") a solid whose row says where it melts, and no liquid of it listed: its
	// liquid, "molten_" its name, its enthalpy and entropy from the melting point and the heat a mole takes, so it melts
	// there exactly; its density and heat capacity the row's, measured (else its solid's density over the share a solid
	// stands to its melt, and Kopp's sum of its atoms' heat capacities, each said estimated). Its own melting point
	// and supercooling go with it, so its freezing is the family's at that point. Made after the
	// liquids' own siblings: a table grows at its end (Stage 43), what stood before keeping its place
	for (size_t s = 0; s < listed; ++s) {
		const SpeciesRow row = set.species[s];
		if (row.phase->phase != chem::Phase::Solid || row.wall || !row.has_thermo || !(row.melts.kelvin > 0.0) || !(row.density > 0.0) ||
				sibling(set, row, chem::Phase::Liquid) >= 0) {
			continue;
		}
		SpeciesRow liquid;
		liquid.id = "molten_" + row.id;
		liquid.formula = row.formula;
		liquid.phase = &phase_of(chem::Phase::Liquid);
		liquid.atoms = row.atoms;
		liquid.has_structure = row.has_structure;
		liquid.structure = row.structure;
		liquid.form = row.form;
		liquid.made_from = static_cast<int>(s);
		if (!(row.melts.cp > 0.0)) {
			liquid.estimated.emplace_back("cp", "kopp");
		}
		if (!(row.melts.density > 0.0)) {
			liquid.estimated.emplace_back("density", "melt_density");
		}
		liquid.cp = row.melts.cp > 0.0 ? row.melts.cp : kopp(set, *rules, row);
		liquid.density = row.melts.density > 0.0 ? row.melts.density : row.density / rules->dense;
		liquid.molar_volume = molar_kg(set, row) / liquid.density * 1e-3;
		liquid.melts = row.melts;
		level(row, row.melts.kelvin, row.melts.joule, 0.0, liquid);
		add(std::move(liquid), "l");
	}
}

void add_phase_changes(const Files &files, TableSet &set) {
	const std::optional<Rules> rules = rules_of(files);
	if (!rules) {
		return;
	}
	const std::string file = files.where + "reactions.json";
	const auto listed = [&](int a, int b) {
		for (const ReactionRow &r : set.reactions) {
			if (r.terms.size() == 2 && ((r.terms[0].species.index == a && r.terms[1].species.index == b) || (r.terms[0].species.index == b && r.terms[1].species.index == a))) {
				return true;
			}
		}
		return false;
	};
	const auto said = [](std::string id) {
		for (char &c : id) {
			c = c == '_' ? ' ' : c;
		}
		return id;
	};
	const auto Said = [&](const std::string &id) {
		std::string out = said(id);
		out[0] = out[0] >= 'a' && out[0] <= 'z' ? static_cast<char>(out[0] - 'a' + 'A') : out[0];
		return out;
	};
	const auto add = [&](int from, int to, const char *ending, chem::Kinetics kinetics, std::string says, std::string explain, int named = -1) {
		ReactionRow row;
		row.id = set.species[static_cast<size_t>(named < 0 ? from : named)].id + ending;
		row.terms = { chem::Term{ chem::SpeciesId{ from }, -1 }, chem::Term{ chem::SpeciesId{ to }, 1 } };
		row.kinetics = kinetics;
		// (Stage 441, GAME_SPEC §11 "Deposits") a vapour's change deposits on a cold wall, as a listed one's does
		row.kinetics.walls = set.species[static_cast<size_t>(to)].phase->phase == chem::Phase::Gas;
		row.notice_says = std::move(says);
		row.explain = std::move(explain);
		row.family = true;
		for (const ReactionRow &r : set.reactions) {
			if (r.id == row.id) {
				fail(file, "reaction " + row.id + " is listed, and is not the change of phase it names");
			}
		}
		std::string why;
		const std::optional<chem::Reaction> made = chem::Reaction::make(set.table(), row.id, row.terms, &why, row.kinetics);
		if (!made) {
			fail(file, "reaction " + row.id + ": " + why);
		}
		set.reactions_made.push_back(*made);
		set.reactions.push_back(std::move(row));
	};
	// (Stage 563) a substance that stands in water whole (a particle of its own, no charge): its gas goes in and out as it
	// meets the water, its crystal as a soluble salt's
	const auto dissolves = [&](int here) {
		const SpeciesRow &row = set.species[static_cast<size_t>(here)];
		const int in_water = row.wall || !row.has_thermo ? -1 : sibling(set, row, chem::Phase::Aqueous);
		// (Stage 827) a salt by its solubility goes into water as its ions (salts.cpp): a neutral complex of its own formula in
		// the water, PbCl2(aq), is no molecule of it, and gives its crystals no second way
		if (in_water < 0 || listed(here, in_water) || row.dissolves.given) {
			return;
		}
		const SpeciesRow &to = set.species[static_cast<size_t>(in_water)];
		if (to.retired || !to.has_thermo || to.charge != 0 || to.ions.size() != 1 || to.ions[0].second != 1) {
			return;
		}
		const std::string name = said(row.id);
		if (row.phase->phase == chem::Phase::Gas) {
			chem::Kinetics k;
			k.law = chem::Kinetics::Law::Equilibrium;
			add(here, in_water, "_dissolution", k, name + " dissolves, or comes out of the water",
					Said(row.id) + " goes into water until the water holds as much as the gas over it keeps there (Henry's law), and comes out again where there is less of it in the air. Warm water holds less.");
		} else {
			chem::Kinetics k = soluble_crystals(files);
			k.in = chem::SpeciesId{ here };
			add(in_water, here, "_crystallization", k, name + " comes out of the water as crystals, or dissolves",
					Said(row.id) + " dissolves until the water holds as much as it can at that temperature. Whatever takes it up in the water lets more of the crystals dissolve.", here);
		}
	};
	const size_t species = set.species.size();
	for (size_t s = 0; s < species; ++s) {
		if (set.species[s].phase->phase == chem::Phase::Gas || set.species[s].phase->phase == chem::Phase::Solid) {
			dissolves(static_cast<int>(s));
		}
	}
	for (size_t s = 0; s < species; ++s) {
		const SpeciesRow &row = set.species[s];
		const chem::Phase phase = row.phase->phase;
		const int here = static_cast<int>(s);
		if (row.wall || !row.has_thermo || (phase != chem::Phase::Liquid && phase != chem::Phase::Solid)) {
			continue;
		}
		const int gas = sibling(set, row, chem::Phase::Gas);
		if (phase == chem::Phase::Liquid) {
			if (gas >= 0 && !listed(here, gas)) {
				chem::Kinetics k;
				k.law = chem::Kinetics::Law::Equilibrium;
				add(here, gas, "_vaporization", k, said(row.id) + " evaporates, or its vapour condenses",
						Said(row.id) + " evaporates until the gas over it holds as much of its vapour as it can at that temperature and pressure; where that is all of the gas, it boils.");
			}
			const int solid = sibling(set, row, chem::Phase::Solid);
			if (solid >= 0 && !listed(here, solid)) {
				const SpeciesRow &to = set.species[static_cast<size_t>(solid)];
				const std::optional<Over> level_at = passes_at(set, here, chem::Phase::Solid);
				const double melts = row.melts.kelvin > 0.0 ? row.melts.kelvin : level_at ? level_at->kelvin : 0.0;
				const auto over = [&](double t) { // (the freezing's affinity over R T)
					const double dh = to.hf - row.hf + (to.cp - row.cp) * (t - T25), ds = to.s0 - row.s0 + (to.cp - row.cp) * chem::log(t / T25);
					return (t * ds - dh) / (chem::GAS_CONSTANT * t);
				};
				if (!(melts > 0.0)) {
					continue; // (its solid stands over its liquid at every temperature, or under it: no melting point)
				}
				const double first = melts - (row.melts.supercools > 0.0 ? row.melts.supercools : rules->supercools * melts);
				chem::Kinetics k;
				k.law = chem::Kinetics::Law::Surface;
				k.in = chem::SpeciesId{ solid };
				k.prefactor = rules->attach;
				k.nucleation = rules->nucleation;
				k.nucleation_barrier = rules->exponent * over(first) * over(first);
				add(here, solid, "_freezing", k, said(row.id) + " is freezing, or its solid melts",
						Said(row.id) + " colder than its freezing point would rather be solid, but a first crystal must form, so it supercools. Once one is there it grows, and the heat of freezing holds "
									   "the rest at its freezing point until all of it is solid. Warmer than that, the solid melts at the pace the heat reaches it. Something dissolved in it lowers the point.");
			}
		} else if (gas >= 0 && !listed(here, gas)) {
			// the solid's surface step, Hertz and Knudsen's flux into vacuum at its vapour pressure, every molecule sticking
			// (Stage 382's for iodine): the pace is the vapour's spreading, as the surface law has it
			const SpeciesRow &to = set.species[static_cast<size_t>(gas)];
			chem::Kinetics k;
			k.law = chem::Kinetics::Law::Surface;
			k.in = chem::SpeciesId{ here };
			k.activation = to.hf - row.hf;
			k.prefactor = chem::P_STANDARD * chem::exp((to.s0 - row.s0) / chem::GAS_CONSTANT) / chem::pow(2.0 * 3.14159265358979323846 * molar_kg(set, row) * chem::GAS_CONSTANT * T25, 0.5);
			if (!(k.activation > 0.0) || !std::isfinite(k.prefactor)) {
				continue;
			}
			add(here, gas, "_sublimation", k, said(row.id) + " sublimes, or its vapour deposits on it",
					Said(row.id) + " gives off its vapour without melting first, until the gas over it holds as much as it can at that temperature. It goes only as fast as the vapour spreads away through the air.");
		}
	}
}

} // namespace chemdata::detail
