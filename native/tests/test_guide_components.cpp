// The step guide's components (GAME_SPEC §3, The step guide; Stage 1376): a dissolved species with a basis of masters
// (a complex, a hydrolysis product, an acid's conjugate) that no rated reaction names and no gas dissolves as is
// measured against the least of its masters' pools, not itself: the fast equilibria set it again every step from them.
// A master keeps its own share, and the proton (counted below nought in a basis: no pool) its own: the pH.
#include "chem/builtin_ids.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"
#include "tables.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

using namespace chem;

namespace {

Amount mol(double n) {
	bool ok = false;
	const Amount a = amount_from_mol(n, ok);
	REQUIRE(ok);
	return a;
}

struct Solute {
	SpeciesId species;
	double mol = 0.0;
};

// a vessel of `water_g` of water and `solutes`, its glass with it, warmed from 20 C by an oven at `oven_k`
Simulation warmed(double water_g, const std::vector<Solute> &solutes, double oven_k, double conductance, CellId &cell) {
	World::Builder b(builtin_species());
	cell = b.add_cell("vessel");
	const CellId oven = b.add_reservoir("oven", oven_k);
	b.add_edge(cell, oven, PHASES_NONE, conductance);
	b.set_amount(cell, builtin::glass, mol(0.5)).set_amount(cell, builtin::water, mol(water_g / 18.015));
	for (const Solute &s : solutes) {
		b.set_amount(cell, s.species, mol(s.mol));
	}
	b.set_temperature(cell, 293.15);
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world.has_value(), why);
	return Simulation(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
}

// the guide's limits with the heat's measures out of reach: what a step changed is its species' alone
Simulation::GuideLimits species_alone(bool components) {
	Simulation::GuideLimits limits;
	limits.kelvin = limits.hidden = limits.hidden_joules = limits.hidden_share = 1e12;
	limits.pinned = 0.0;
	limits.components = components;
	return limits;
}

// each fixed step's measure, `steps` steps of `h`: the run is the same with the components on and off (the guide reads
// the step, it does not choose it), and so are the steps' changes
std::vector<Simulation::Change> fixed_steps(Simulation sim, bool components, double h, int steps) {
	sim.set_guiding(true);
	sim.set_guide_limits(species_alone(components));
	sim.set_step_seconds(h);
	std::vector<Simulation::Change> out;
	for (int k = 0; k < steps; ++k) {
		sim.step();
		out.push_back(sim.changed());
	}
	return out;
}

// `seconds` in guided steps, as the lab's follow_guide takes them (the last step times 0.8 over its share, a quarter to
// twice it, from 1/240 s to the 10x speed's cap); the steps held by `species`
struct Guided {
	int steps = 0, held_by = 0;
	double most_ph_step = 0.0; // the most the pH moved in a step, where it reads one
};
Guided guided(Simulation sim, bool components, double seconds, SpeciesId species, CellId cell) {
	Guided out;
	Simulation::GuideLimits limits;
	limits.components = components;
	sim.set_guide_limits(limits);
	sim.set_guiding(true);
	double h = 1.0 / 60.0, t = 0.0, last_ph = -1.0;
	while (t < seconds) {
		sim.set_step_seconds(h);
		sim.step();
		t += h;
		++out.steps;
		const Simulation::Change &c = sim.changed();
		out.held_by += c.cell == cell.index && c.species == species.index ? 1 : 0;
		double kelvin = 0.0, ph = 0.0;
		const CellState &state = sim.world().snapshot_cell(cell);
		if (sim.world().temperature(cell, kelvin) && chem::ph(builtin_species(), sim.speciation(state, sim.world().meta(cell)), kelvin, ph)) {
			out.most_ph_step = last_ph >= 0.0 ? std::max(out.most_ph_step, std::fabs(ph - last_ph)) : 0.0;
			last_ph = ph;
		}
		h = std::clamp(h * (c.share > 0.0 ? std::clamp(0.8 / c.share, 0.25, 2.0) : 2.0), 1.0 / 240.0, 1.0 / 6.0);
	}
	return out;
}

// which species held the steps, and how many each (as `chem_tool pace -v` says them)
std::string holders(const std::vector<Simulation::Change> &changes) {
	std::vector<std::pair<int, int32_t>> by;
	for (const Simulation::Change &c : changes) {
		const auto at = std::find_if(by.begin(), by.end(), [&](const auto &x) { return x.second == c.species; });
		if (at == by.end()) {
			by.emplace_back(1, c.species);
		} else {
			++at->first;
		}
	}
	std::sort(by.rbegin(), by.rend());
	std::string out;
	for (const auto &[n, s] : by) {
		out += (out.empty() ? "" : "; ") + (s >= 0 ? std::string(builtin_species().species(SpeciesId{ s }).id) : std::string("T")) + " " + std::to_string(n);
	}
	return out;
}

int held(const std::vector<Simulation::Change> &changes, SpeciesId s) {
	return static_cast<int>(std::count_if(changes.begin(), changes.end(), [&](const Simulation::Change &c) { return c.species == s.index; }));
}

// with the components on, no step's measure is more than off; and where off's was a species judged by itself, the same
void held_alike(Simulation &sim, const std::vector<Simulation::Change> &off, const std::vector<Simulation::Change> &on) {
	REQUIRE(off.size() == on.size());
	int alike = 0;
	for (size_t k = 0; k < off.size(); ++k) {
		CHECK(on[k].share <= off[k].share * (1.0 + 1e-12));
		if (off[k].species >= 0 && sim.guide_pools_of(SpeciesId{ off[k].species }).empty()) {
			CHECK(on[k].share == doctest::Approx(off[k].share).epsilon(1e-12));
			CHECK(on[k].species == off[k].species);
			++alike;
		}
	}
	MESSAGE(alike << " of " << off.size() << " steps held by a species judged by itself, the same on and off; off: " << holders(off) << "; on: " << holders(on));
}

} // namespace

TEST_CASE("guide components: an aluminium ion's hydrolysis product is judged by the solution's aluminium: alum's acid liquor warmed holds no step by it, and takes fewer guided steps (Stage 1376)") {
	CellId cell;
	// 1 g of water, 0.2 mol/kg of aluminium sulfate and 0.02 of sulfuric acid: alum's acid liquor, its hydroxo ion a
	// minor form of its aluminium; warmed toward 90 C
	const Simulation liquor = warmed(1.0, { { builtin::aluminium_sulfate_aq, 2e-4 }, { builtin::sulfuric_acid_aq, 2e-5 } }, 363.15, 2.0, cell);
	Simulation probe = liquor;
	probe.set_guiding(true);
	probe.step();
	const auto pools = probe.guide_pools_of(builtin::aluminium_hydroxo_ion);
	REQUIRE(pools.size() == 1);
	CHECK(pools[0].first == builtin::aluminium_ion);
	CHECK(pools[0].second == 1);
	const auto off = fixed_steps(liquor, false, 0.25, 240), on = fixed_steps(liquor, true, 0.25, 240);
	MESSAGE("held by the hydroxo ion: " << held(off, builtin::aluminium_hydroxo_ion) << " of 240 steps off, " << held(on, builtin::aluminium_hydroxo_ion) << " on");
	CHECK(held(off, builtin::aluminium_hydroxo_ion) > 0);
	CHECK(held(on, builtin::aluminium_hydroxo_ion) == 0);
	held_alike(probe, off, on);
	const Guided g_off = guided(liquor, false, 60.0, builtin::aluminium_hydroxo_ion, cell), g_on = guided(liquor, true, 60.0, builtin::aluminium_hydroxo_ion, cell);
	MESSAGE("a minute guided: " << g_off.steps << " steps off (" << g_off.held_by << " by the hydroxo ion), " << g_on.steps << " on (" << g_on.held_by << ")");
	CHECK(g_on.held_by == 0);
	CHECK(g_on.steps < g_off.steps);
}

TEST_CASE("guide components: the proton keeps its own share: a titration's flask near its end point, warmed, is held as before step for step, its pH moving under the meter's resolution a guided step (Stage 1376)") {
	CellId cell;
	// 20 g of water, sodium sulfate and a trace of acid: sulfuric acid all but neutralised, its pH about 4.5
	const Simulation flask = warmed(20.0, { { builtin::sodium_sulfate_aq, 1e-3 }, { builtin::sulfuric_acid_aq, 1e-6 } }, 333.15, 2.0, cell);
	Simulation probe = flask;
	probe.set_guiding(true);
	probe.step();
	CHECK(probe.guide_pools_of(builtin::hydrogen_ion).empty());
	CHECK(probe.guide_pools_of(builtin::hydroxide_ion).empty());
	const auto off = fixed_steps(flask, false, 0.25, 240), on = fixed_steps(flask, true, 0.25, 240);
	MESSAGE("held by the hydrogen ion: " << held(off, builtin::hydrogen_ion) << " off, " << held(on, builtin::hydrogen_ion) << " on; the hydroxide " << held(off, builtin::hydroxide_ion) << ", " << held(on, builtin::hydroxide_ion));
	CHECK(held(off, builtin::hydrogen_ion) + held(off, builtin::hydroxide_ion) > 0);
	CHECK(held(on, builtin::hydrogen_ion) == held(off, builtin::hydrogen_ion));
	CHECK(held(on, builtin::hydroxide_ion) == held(off, builtin::hydroxide_ion));
	held_alike(probe, off, on);
	const Guided g_off = guided(flask, false, 60.0, builtin::hydrogen_ion, cell), g_on = guided(flask, true, 60.0, builtin::hydrogen_ion, cell);
	MESSAGE("a minute guided: " << g_off.steps << " steps off, " << g_on.steps << " on; the pH's most in a step " << g_off.most_ph_step << ", " << g_on.most_ph_step);
	CHECK(g_on.steps == g_off.steps);
	CHECK(g_on.most_ph_step == doctest::Approx(g_off.most_ph_step).epsilon(1e-12));
	CHECK(g_on.most_ph_step < 0.01); // (data/instruments.json: the pH meter's resolution)
}

TEST_CASE("guide components: a species a rated reaction names keeps its own share, as does a gas's dissolved form: a basic carbonate warmed is held as before (Stage 1376)") {
	CellId cell;
	// 10 g of water, 0.1 mol/kg sodium carbonate and 0.1 sodium hydroxide: its bicarbonate (which sodium bicarbonate's
	// crystallization reads) a minor form of its carbonate
	const Simulation basic = warmed(10.0, { { builtin::sodium_carbonate_aq, 1e-3 }, { builtin::sodium_hydroxide_aq, 1e-3 } }, 353.15, 2.0, cell);
	Simulation probe = basic;
	probe.set_guiding(true);
	probe.step();
	for (const SpeciesId rated : { builtin::bicarbonate_ion, builtin::hydrogen_sulfate_ion, builtin::copper_ammine_4, builtin::aluminium_tetrahydroxo, builtin::ammonia_aq }) {
		CAPTURE(builtin_species().species(rated).id);
		CHECK(probe.guide_pools_of(rated).empty());
	}
	CHECK(probe.guide_pools_of(builtin::carbon_dioxide_aq).empty());
	const auto off = fixed_steps(basic, false, 0.25, 240), on = fixed_steps(basic, true, 0.25, 240);
	MESSAGE("held by the bicarbonate: " << held(off, builtin::bicarbonate_ion) << " off, " << held(on, builtin::bicarbonate_ion) << " on");
	CHECK(held(on, builtin::bicarbonate_ion) == held(off, builtin::bicarbonate_ion));
	held_alike(probe, off, on);
}

TEST_CASE("guide components: a master keeps its own share and its complexes go by the scarcer of their masters: iron(III) under a little thiocyanate, copper's ammines (Stage 1376)") {
	CellId cell;
	// 1 g of water, 1 mmol/kg of iron(III) in nitric acid under 10 of thiocyanate: its red complex a part of its iron, the
	// free iron ion the rest
	const Simulation red = warmed(1.0, { { builtin::iron_iii_nitrate_aq, 1e-6 }, { builtin::potassium_thiocyanate_aq, 1e-5 }, { builtin::nitric_acid_aq, 1e-4 } }, 333.15, 2.0, cell);
	Simulation probe = red;
	probe.set_guiding(true);
	probe.step();
	CHECK(probe.guide_pools_of(builtin::iron_iii_ion).empty());
	CHECK(probe.guide_pools_of(builtin::thiocyanate_ion).empty());
	CHECK(probe.guide_pools_of(builtin::copper_ion).empty());
	CHECK(probe.guide_pools_of(builtin::ammonium_ion).empty());
	const auto red_pools = probe.guide_pools_of(builtin::iron_dithiocyanate);
	REQUIRE(red_pools.size() == 2);
	CHECK(red_pools[0] == std::pair{ builtin::iron_iii_ion, 1 });
	CHECK(red_pools[1] == std::pair{ builtin::thiocyanate_ion, 2 });
	for (const auto &[ammine, k] : { std::pair{ builtin::copper_ammine_1, 1 }, std::pair{ builtin::copper_ammine_2, 2 }, std::pair{ builtin::copper_ammine_3, 3 } }) {
		CAPTURE(builtin_species().species(ammine).id);
		const auto pools = probe.guide_pools_of(ammine);
		REQUIRE(pools.size() == 2); // (its basis' proton, counted below nought, no pool)
		CHECK(pools[0] == std::pair{ builtin::copper_ion, 1 });
		CHECK(pools[1] == std::pair{ builtin::ammonium_ion, k });
	}
	const auto off = fixed_steps(red, false, 0.25, 240), on = fixed_steps(red, true, 0.25, 240);
	MESSAGE("held by the iron ion: " << held(off, builtin::iron_iii_ion) << " off, " << held(on, builtin::iron_iii_ion) << " on; by its complex " << held(off, builtin::iron_thiocyanate) << ", " << held(on, builtin::iron_thiocyanate));
	CHECK(held(off, builtin::iron_thiocyanate) > 0);
	CHECK(held(on, builtin::iron_thiocyanate) == 0);
	CHECK(held(on, builtin::iron_iii_ion) > held(off, builtin::iron_iii_ion));
	held_alike(probe, off, on);
}

namespace {

// a step's measure made again by hand, as GAME_SPEC §3 says it, of the one cell: each species' change over 2 % of the
// largest of the floor (a millionth of the cell's matter, 1000 quanta; a liquid's trace, a hundredth of it), itself,
// and, judged by its components, the least of its masters' pools over its count
Simulation::Change by_hand(const Simulation &sim, const CellState &before, const CellState &after, CellId cell, bool components) {
	const SpeciesTable &table = builtin_species();
	const auto n = static_cast<size_t>(table.species_count());
	const auto amount = [&](const CellState &state, size_t s) { return s < state.amount.size() ? static_cast<double>(state.amount[s]) : 0.0; };
	// each master's pool: every dissolved species' count of it (its basis', or itself as its own master) times its amount
	const auto pool_of = [&](SpeciesId master, const CellState &state) {
		double sum = 0.0;
		for (size_t s = 0; s < n; ++s) {
			const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
			if (def.phase != Phase::Aqueous || def.retired) {
				continue;
			}
			sum += static_cast<int32_t>(s) == master.index ? amount(state, s) : 0.0;
			for (const BasisCount &b : def.basis) {
				if (b.count == 0) {
					break;
				}
				sum += b.species == master.index ? static_cast<double>(b.count) * amount(state, s) : 0.0;
			}
		}
		return sum;
	};
	double total = 0.0;
	for (size_t s = 0; s < n; ++s) {
		total += std::max(amount(before, s), amount(after, s));
	}
	const double floor = std::max(GUIDE_FLOOR * total, static_cast<double>(GUIDE_QUANTA));
	Simulation::Change most;
	for (size_t s = 0; s < n; ++s) {
		const double d = std::fabs(amount(after, s) - amount(before, s)), own = std::max(amount(before, s), amount(after, s));
		if (d == 0.0) {
			continue;
		}
		const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
		REQUIRE((def.phase == Phase::Liquid || def.phase == Phase::Aqueous)); // (the cases hold no gas and no solid)
		double least = def.phase == Phase::Liquid ? std::max(floor, GUIDE_TRACE * total) : floor;
		double pooled = 0.0;
		if (components) {
			const auto pools = sim.guide_pools_of(SpeciesId{ static_cast<int32_t>(s) });
			for (size_t k = 0; k < pools.size(); ++k) {
				const double of = std::max(pool_of(pools[k].first, before), pool_of(pools[k].first, after)) / pools[k].second;
				pooled = k == 0 ? of : std::min(pooled, of);
			}
		}
		const double share = d / (GUIDE_SHARE * std::max({ least, own, pooled }));
		if (share > most.share) {
			most = Simulation::Change{ share, cell.index, static_cast<int32_t>(s) };
		}
	}
	return most;
}

} // namespace

TEST_CASE("guide components: the measure is each master's pool over the species' count, the least of them: every step's made again by hand, off and on, where a complex holds the step with its components (Stage 1376)") {
	CellId cell;
	// iron(III) under a hundredfold of thiocyanate: its two red complexes most of its iron, trading places as it warms
	const Simulation red = warmed(1.0, { { builtin::iron_iii_nitrate_aq, 1e-6 }, { builtin::potassium_thiocyanate_aq, 1e-3 }, { builtin::nitric_acid_aq, 1e-4 } }, 333.15, 2.0, cell);
	int pooled = 0;
	for (const bool components : { false, true }) {
		Simulation sim = red;
		sim.set_guiding(true);
		sim.set_guide_limits(species_alone(components));
		sim.set_step_seconds(0.25);
		for (int k = 0; k < 240; ++k) {
			const CellState before = sim.world().snapshot_cell(cell);
			sim.step();
			const Simulation::Change &c = sim.changed(), hand = by_hand(sim, before, sim.world().snapshot_cell(cell), cell, components);
			CAPTURE(components);
			CAPTURE(k);
			CHECK(c.cell == hand.cell);
			CHECK(c.species == hand.species);
			CHECK(c.share == doctest::Approx(hand.share).epsilon(1e-9));
			pooled += components && c.species >= 0 && !sim.guide_pools_of(SpeciesId{ c.species }).empty() ? 1 : 0;
		}
	}
	MESSAGE(pooled << " of 240 steps held by a species judged by its pools");
	CHECK(pooled > 0);
}
