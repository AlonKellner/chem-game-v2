// (Stage 574, GAME_SPEC §7; T-FND-6) At a solid's surface (GAME_SPEC §7 Surface law): the surface's step and transport's in series, over its grains; its nuclei
#include "rates.hpp"

#include "chem/math.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <span>

namespace chem {

using rates::solvent_quanta;
using rates::order_of;
using rates::WATER_KG_PER_MOL;

// (Stage 57) how much faster a crystal's surface gives up its ions dissolving than it builds them in growing: large enough
// that transport sets the pace at any stirring (calibrated; docs/DATA_SOURCES.md, A crystal dissolving)
constexpr double DETACHMENT = 1000.0;

double primary_nucleation(const Kinetics &kinetics, double ln_s) {
	if (!(ln_s > 0.0)) {
		return 0.0;
	}
	if (kinetics.nucleation_barrier > 0.0) {
		const double exponent = kinetics.nucleation_barrier / (ln_s * ln_s);
		return exponent < 700.0 ? exp(-exponent) : 0.0;
	}
	const double excess = ln_s < 700.0 ? exp(ln_s) - 1.0 : 1e300; // S - 1
	return pow(excess, kinetics.nucleation_order);
}

namespace {

// (Stage 532) what the liquid a first crystal comes in weighs, kg, `liquid` its quanta: a pure liquid's own freezing (nothing
// dissolved in what it names) its own; a crystal's out of a solution its water's, or (Stage 563) what is dissolved in it
// where that is the more: a melt of a salt, its water boiled off, sets as it cools
double melt_kg(const SpeciesTable &table, const CellState &cell, const Reaction &reaction, double liquid) {
	bool solution = false;
	for (const Term &t : reaction.terms()) {
		const Phase phase = table.species(t.species).phase;
		solution = solution || (phase != Phase::Liquid && phase != Phase::Solid);
	}
	if (!solution) {
		return liquid * MOL_PER_QUANTUM * (static_cast<double>(table.molar_mass_ug(reaction.kinetics().in)) / 1e9);
	}
	const double water = liquid * MOL_PER_QUANTUM * 0.018015;
	double dissolved = 0.0;
	for (size_t s = cell.amount.first(); s < cell.amount.size(); s = cell.amount.after(s)) {
		const SpeciesId id{ static_cast<int32_t>(s) };
		dissolved += table.species(id).phase == Phase::Aqueous ? static_cast<double>(cell.amount[s]) * static_cast<double>(table.molar_mass_ug(id)) : 0.0;
	}
	return std::max(water, dissolved * MOL_PER_QUANTUM / 1e9);
}

} // namespace

// (Stage 563, GAME_SPEC §7 Surface law) How much more of a substance that dissolves whole crosses the film than goes as
// itself, where a fast equilibrium binds it one to one (iodine and iodide: triiodide): each side of the film is at that
// equilibrium, what binds and what is bound sum to the same on both, and the bound's difference goes by its own diffusion
// (Olander 1960). From `c` in the solution to `c_eq` at the crystal, mol per m^3 of solvent
static double carried_as(const SpeciesTable &table, const CellState &cell, const Reaction &reaction, SpeciesId carried, double temperature, double c, double c_eq, double solvent, double coefficient,
		std::span<const Reaction> fast) {
	for (const Term &t : reaction.terms()) {
		if (table.species(t.species).phase == Phase::Aqueous ? t.species != carried : t.species != reaction.kinetics().in) {
			return 1.0; // (it does not dissolve whole)
		}
	}
	const double kg = solvent_quanta(table, cell) * MOL_PER_QUANTUM * WATER_KG_PER_MOL;
	if (!(kg > 0.0) || !(coefficient > 0.0) || c == c_eq) {
		return 1.0;
	}
	const double here = c * solvent / kg, there = c_eq * solvent / kg; // mol/kg
	double more = 1.0;
	for (const Reaction &r : fast) {
		const int32_t nu = r.nu(carried);
		if ((nu != 1 && nu != -1) || r.terms().size() != 3) {
			continue;
		}
		SpeciesId binds{}, bound{};
		double over_t = 0.0; // ln K of the binding
		const double ln_t = log(temperature / T0);
		for (const Term &t : r.terms()) {
			const SpeciesDef &def = table.species(t.species);
			const double g = def.hf + def.cp * (temperature - T0) - temperature * (def.s0 + def.cp * ln_t);
			over_t -= static_cast<double>(-nu * t.nu) * g / (GAS_CONSTANT * temperature);
			if (def.phase != Phase::Aqueous || t.species == carried) {
				continue;
			}
			if (t.nu == nu) {
				binds = t.species;
			} else if (t.nu == -nu) {
				bound = t.species;
			}
		}
		if (!table.has(binds) || !table.has(bound)) {
			continue;
		}
		const double d = diffusion(table, bound, temperature);
		if (!(d > 0.0)) {
			continue;
		}
		const double k = exp(over_t), all = molality(table, cell, binds) + molality(table, cell, bound);
		more += d / coefficient * all * k / ((1.0 + k * here) * (1.0 + k * there)); // (the bound's difference over its own)
	}
	return more;
}

// (Stage 1356) a solid's emittance at a temperature: its rows read straight, held flat past their ends. Empty rows mean
// none is known, and the surface then radiates nothing -- which leaves it hotter than it is, and is said in the TDD
// rather than hidden behind a guess.
// Stefan-Boltzmann, W/m^2 K^4 (CODATA 2018, as the lab's flame uses it)
constexpr double STEFAN_BOLTZMANN = 5.670374419e-8;

double emittance_at(const SpeciesDef &def, double kelvin) {
	size_t rows = 0;
	while (rows < def.emittance.size() && def.emittance[rows].kelvin > 0.0) {
		++rows;
	}
	if (rows == 0) {
		return 0.0; // none known: it radiates nothing, and stands hotter than it is
	}
	if (kelvin <= def.emittance[0].kelvin) {
		return def.emittance[0].e;
	}
	for (size_t i = 1; i < rows; ++i) {
		const EmittancePoint &lo = def.emittance[i - 1], &hi = def.emittance[i];
		if (kelvin <= hi.kelvin) {
			return lo.e + (hi.e - lo.e) * (kelvin - lo.kelvin) / (hi.kelvin - lo.kelvin);
		}
	}
	return def.emittance[rows - 1].e;
}

double spreading_rate(std::span<const SpreadingGas> gases, double d, double drive) {
	// f(J) = sum nu ln((c + nu J k) / from) - drive, k = d / 2D, rises with J wherever every gas is there: one root
	const bool leaving = drive > 0.0;
	const auto f = [&](double j) {
		double sum = -drive;
		for (const SpreadingGas &g : gases) {
			const double at = g.c + g.nu * j * d / (2.0 * g.diffusion);
			if (!(at > 0.0)) {
				return g.nu > 0 ? -HUGE_VAL : HUGE_VAL;
			}
			sum += g.nu * log(at / g.from);
		}
		return sum;
	};
	// the end where a gas that is used up at the surface has none left there; none is: as far as it takes
	double end = HUGE_VAL, unit = 0.0;
	for (const SpreadingGas &g : gases) {
		const double per = 2.0 * g.diffusion / (d * (g.nu < 0 ? -g.nu : g.nu)); // of J, a mol/m^3 of it
		if ((g.nu < 0) == leaving) {
			end = std::min(end, g.c * per);
		}
		unit = std::max(unit, std::max(g.c, g.from) * per);
	}
	const double way = leaving ? 1.0 : -1.0;
	double low = 0.0, high = end;
	if (end == HUGE_VAL) {
		high = unit;
		for (int i = 0; i < 1000 && way * f(way * high) < 0.0; ++i) {
			low = high;
			high *= 4.0;
		}
	}
	for (int i = 0; i < 60 && high - low > 1e-14 * high; ++i) {
		const double mid = 0.5 * (low + high);
		(way * f(way * mid) < 0.0 ? low : high) = mid;
	}
	return 0.5 * (low + high);
}

SurfaceSteps surface_steps(const SpeciesTable &table, const CellState &cell, const Reaction &reaction, double temperature, double a, double dissipation, const CellMeta *meta, double pressure,
		std::span<const Reaction> fast) {
	if (!(pressure > 0.0)) {
		pressure = meta != nullptr ? meta->room : P_ATMOSPHERE; // (Stage 101: none given, its room's)
	}
	SurfaceSteps steps;
	const Kinetics &kinetics = reaction.kinetics();
	if (kinetics.law != Kinetics::Law::Surface || !(temperature > 0.0) || a == 0.0 || a != a) {
		return steps;
	}
	const double rt = GAS_CONSTANT * temperature;
	const bool forward = a > 0.0;
	const double drive = forward ? a / rt : -a / rt; // |A| / RT
	// (Stage 130) a solid gives its species up into a solution only where there is a liquid to hold them: a dry crystal
	// stays one (its affinity to dissolve, with none of its ions about, is boundless, and it would dissolve into the water
	// of its own crystals; what a dry solid loses, its water or its ammonia, is a reaction of its own)
	if (table.has(kinetics.in) && forward == (reaction.nu(kinetics.in) < 0)) {
		bool makes_dissolved = false, solvent = false;
		for (const Term &t : reaction.terms()) {
			makes_dissolved = makes_dissolved || ((t.nu > 0) == forward && t.nu != 0 && table.species(t.species).phase == Phase::Aqueous);
		}
		for (size_t s = 0; makes_dissolved && s < cell.amount.size() && !solvent; ++s) {
			const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
			solvent = cell.amount[s] > 0 && def.phase == Phase::Liquid && def.dissolves && !def.wall;
		}
		if (makes_dissolved && !solvent) {
			return steps;
		}
	}
	// at the surface: k(T) m_driver^q |f|; (Stage 111) a gas driver's its partial pressure over the standard's
	const bool gas_driver = table.has(kinetics.driver) && table.species(kinetics.driver).phase == Phase::Gas;
	double gas_share = 0.0; // a gas driver's mole fraction of the cell's gas
	if (gas_driver) {
		double gas = 0.0;
		for (size_t s = cell.amount.first(); s < cell.amount.size(); s = cell.amount.after(s)) {
			gas += table.species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Gas ? static_cast<double>(cell.amount[s]) : 0.0;
		}
		gas_share = gas > 0.0 ? static_cast<double>(cell.amount[static_cast<size_t>(kinetics.driver.index)]) / gas : 0.0;
	}
	const double driver = !table.has(kinetics.driver) ? 1.0 : gas_driver ? gas_share * pressure / P_STANDARD : molality(table, cell, kinetics.driver); // its concentration (GAME_SPEC §7)
	steps.surface = kinetics.prefactor * exp(-kinetics.activation / rt) * (kinetics.driver_order == 1.0 ? driver : pow(driver, kinetics.driver_order)) * (1.0 - exp(-drive));
	// (Stage 1294) a crystal growing, to its measured law's order; dissolving stays first order
	if (kinetics.growth_order != 1.0 && table.has(kinetics.in) && forward == (reaction.nu(kinetics.in) > 0)) {
		steps.surface = kinetics.prefactor * exp(-kinetics.activation / rt) * (kinetics.driver_order == 1.0 ? driver : pow(driver, kinetics.driver_order)) *
				pow(1.0 - exp(-drive), kinetics.growth_order);
	}
	// (Stage 57) a crystal dissolving into its solution: its surface gives its ions up a thousand times as fast as it
	// builds them in (a detachment, no lattice to make), so transport sets the pace; the surface's factor still takes
	// the rate to nothing at equilibrium (D3)
	if (kinetics.dissolves_by_transport && forward == (reaction.nu(kinetics.in) < 0)) {
		steps.surface *= DETACHMENT;
		steps.both = steps.surface;
	}
	steps.transport = HUGE_VAL;
	steps.both = steps.surface;
	if (meta != nullptr && (meta->ideal & ideal_bit(Ideal::Transport)) != 0) {
		return steps; // (Stage 270, K2 off) transport infinitely fast: the surface sets the pace alone
	}
	// by transport: the driver, or else the reaction's dissolved species, carried to the surface or away from it; an
	// ion with the reaction's other ions on its side, in their proportion (Stage 63: an electrolyte moves whole, at
	// Nernst and Hartley's diffusion, sum nu / sum (nu / D))
	// (Stage 65) without a driver, the dissolved species the solution has least of for its coefficient: the scarce ion's
	// gradient is the transport's (a salt dissolving into a solution that takes one of its ions away, sodium hydrogen
	// carbonate into an acid, its own ion a quantum beside a plentiful other); the first of equals, as before
	SpeciesId carried = table.has(kinetics.driver) ? kinetics.driver : SpeciesId{};
	if (!table.has(carried)) {
		double least = HUGE_VAL;
		for (const Term &t : reaction.terms()) {
			if (table.species(t.species).phase == Phase::Aqueous) {
				const double per = static_cast<double>(cell.amount[static_cast<size_t>(t.species.index)]) / static_cast<double>(t.nu < 0 ? -t.nu : t.nu);
				if (per < least) {
					least = per;
					carried = t.species;
				}
			}
		}
	}
	const double d = particle_diameter(table, cell, kinetics.in);
	if (!(d > 0.0)) {
		return steps; // no particles yet (they nucleate)
	}
	if (gas_driver) {
		// (Stage 111) a gas carried to the grains through the gas round them, by diffusion (Sh 2: a sphere in still gas),
		// from its concentration in the cell's gas to nought at a surface that takes it as it comes (a solid burning in
		// air: its equilibrium pressure of the gas is nothing beside the air's), per its coefficient; the way it goes the
		// affinity's alone (a reaction run back gives the gas off as fast as its surface lets it)
		const double dg = gas_diffusion(table, kinetics.driver, temperature);
		const int32_t nu_driver = reaction.nu(kinetics.driver);
		if (!(dg > 0.0) || nu_driver == 0 || !(forward == (nu_driver < 0))) {
			return steps;
		}
		const double c = gas_share * pressure / rt; // mol/m^3
		// (Stage 1356, GAME_SPEC §13.25) A REACTING SURFACE HAS A TEMPERATURE OF ITS OWN. What a surface gives off is
		// given off at the surface, not spread through the cell that holds it, so a grain burning in a gas stands hotter
		// than the gas around it and its own rate is reckoned there. The rise is a balance, not a state: the heat its
		// reaction makes against the heat the gas carries away, so nothing is stored at the surface and the cell's
		// energy is untouched (C2, T2). Away from a runaway the rise is small and this is the first-order answer; near
		// one the balance has no solution, and that is ignition, emergent rather than declared (the inbox's q1369, A1).
		//
		// The gas carries it away at Nusselt 2 over the grain -- the same sphere in still gas as the Sherwood 2 above,
		// so no new geometry -- and its conductivity is had from the diffusivity already in hand: for a gas the thermal
		// and the mass diffusivity are nearly one number (Lewis near 1, the footing of the flame-sheet account this
		// comes from; checked at 1.03 against the game's own air table at 800 K, docs/TDD_1356_THE_FLARE.md), so
		// k = (P / R T) cp_gas D. Radiation is LEFT OUT until an emittance is sourced for a solid: leaving it out makes
		// the surface hotter than it should be, by some 20 K where it matters, which is said rather than hidden.
		double cp_gas = 0.0, gas_mol = 0.0;
		for (size_t sp = cell.amount.first(); sp < cell.amount.size(); sp = cell.amount.after(sp)) {
			const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(sp) });
			if (def.phase == Phase::Gas && cell.amount[sp] > 0) {
				const double mol = static_cast<double>(cell.amount[sp]) * MOL_PER_QUANTUM;
				cp_gas += mol * def.cp;
				gas_mol += mol;
			}
		}
		double heat = 0.0; // J per unit extent, the way the affinity goes: over nought, it warms its surface
		for (const Term &t : reaction.terms()) {
			const SpeciesDef &def = table.species(t.species);
			heat -= static_cast<double>(t.nu) * (def.hf + def.cp * (temperature - T0));
		}
		heat = forward ? heat : -heat;
		double surface_kelvin = temperature;
		if (gas_mol > 0.0 && steps.surface > 0.0 && heat != 0.0) {
			const double k_gas = pressure / rt * (cp_gas / gas_mol) * dg; // W/m K, by Lewis 1
			const double h = 2.0 * k_gas / d; // W/m^2 K, Nusselt 2 on the grain
			// (Stage 1356) and what it radiates away. Over a lump this carries far more than the conduction does -- a
			// 17 mm lump of magnesium at 500 C loses some three quarters of its heat this way -- so a surface's
			// temperature is not had without it. Its emittance is the solid's own, by its temperature.
			const double emit = emittance_at(table.species(kinetics.in), temperature);
			// Newton on gen(Ts) = h (Ts - T), the rate's own Arrhenius differentiated: four steps, a fixed count so that
			// every machine walks it the same way (R-CORE-3), and enough while the rise is small
			const double rate_t = steps.surface; // mol/m^2/s at the cell's own temperature
			if (h > 0.0) {
				for (int step = 0; step < 4; ++step) {
					const double at = rate_t * exp(kinetics.activation / rt - kinetics.activation / (GAS_CONSTANT * surface_kelvin));
					const double gen = at * heat, slope = gen * kinetics.activation / (GAS_CONSTANT * surface_kelvin * surface_kelvin);
					const double t4 = surface_kelvin * surface_kelvin * surface_kelvin * surface_kelvin;
					const double away = emit * STEFAN_BOLTZMANN * (t4 - temperature * temperature * temperature * temperature);
					const double d_away = 4.0 * emit * STEFAN_BOLTZMANN * t4 / surface_kelvin;
					const double f = gen - h * (surface_kelvin - temperature) - away, df = slope - h - d_away;
					if (!(df < 0.0)) { // the heat it makes outruns what leaves: no balance stands, and it runs away
						surface_kelvin = HUGE_VAL;
						break;
					}
					const double next = surface_kelvin - f / df;
					surface_kelvin = next > temperature ? next : temperature;
				}
			}
		}
		if (surface_kelvin > temperature) {
			// its rate again, at the surface's own temperature (the drive stays the cell's: affinity is of the cell)
			const double hotter = surface_kelvin == HUGE_VAL ? 0.0 : exp(kinetics.activation / rt - kinetics.activation / (GAS_CONSTANT * surface_kelvin));
			steps.surface = surface_kelvin == HUGE_VAL ? HUGE_VAL : steps.surface * hotter;
		}
		steps.transport = 2.0 * dg / d * c / static_cast<double>(nu_driver < 0 ? -nu_driver : nu_driver);
		steps.still = steps.transport * d;
		steps.transported = true;
		// (Stage 1356) a surface that has run away burns as fast as the gas reaches it and no faster: the series of the
		// two steps is the transport's alone there, which is the oxygen limit falling out of the arithmetic rather than
		// being written beside it (a shut vessel's gas runs down and the burning stops with it)
		steps.both = steps.surface == HUGE_VAL ? steps.transport
				: steps.surface > 0.0 && steps.transport > 0.0 ? steps.surface * steps.transport / (steps.surface + steps.transport)
															   : 0.0;
		return steps;
	}
	if (!table.has(carried)) {
		// (Stage 382, GAME_SPEC §7 Surface law) nothing dissolved and no driver, a gas among its terms: a solid giving off
		// a gas or a gas depositing on it (iodine's sublimation). The gas carried through the cell's gas round the grains
		// by diffusion (Sh 2: Maxwell's law for a sphere in still gas), from its concentration there to the equilibrium's
		// at the surface, c_eq = c e^(A / (nu RT)) (an ideal gas's activity its fraction), per its coefficient
		// (Stage 1364) Several gases (a salt that leaves as two): each spreads by its own diffusion, and the surface stands
		// where their concentrations there are together at the equilibrium (spreading_rate); one gas, its closed form
		SpeciesId vapour{};
		int32_t nu_vapour = 0;
		size_t gases = 0;
		std::array<SpreadingGas, MAX_TERMS> spread{};
		std::array<SpeciesId, MAX_TERMS> each{};
		for (const Term &t : reaction.terms()) {
			if (table.species(t.species).phase == Phase::Gas && t.nu != 0) {
				vapour = t.species;
				nu_vapour = t.nu;
				each[gases] = t.species;
				spread[gases++].nu = t.nu;
			}
		}
		if (gases > 1) {
			double gas = 0.0;
			for (size_t s = cell.amount.first(); s < cell.amount.size(); s = cell.amount.after(s)) {
				gas += table.species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Gas ? static_cast<double>(cell.amount[s]) : 0.0;
			}
			if (!(gas > 0.0)) {
				return steps; // (no gas round the grains to carry them: the surface sets the pace)
			}
			CellState here = cell; // (none of one yet: from one quantum's worth)
			for (size_t i = 0; i < gases; ++i) {
				const auto x = static_cast<size_t>(each[i].index);
				here.amount[x] = here.amount[x] > 0 ? here.amount[x] : 1;
				gas += static_cast<double>(here.amount[x] - cell.amount[x]);
			}
			bool defined = false;
			const double at = affinity(table, here, reaction.terms(), temperature, defined, meta);
			if (!defined || at != at || at == HUGE_VAL || at == -HUGE_VAL || at == 0.0) {
				return steps;
			}
			for (size_t i = 0; i < gases; ++i) {
				const auto x = static_cast<size_t>(each[i].index);
				spread[i].diffusion = gas_diffusion(table, each[i], temperature);
				if (!(spread[i].diffusion > 0.0)) {
					return steps;
				}
				spread[i].c = static_cast<double>(cell.amount[x]) * pressure / rt / gas;
				spread[i].from = static_cast<double>(here.amount[x]) * pressure / rt / gas;
			}
			steps.transport = spreading_rate(std::span<const SpreadingGas>(spread.data(), gases), d, at / rt);
			steps.still = steps.transport * d; // (every gas's part goes as 1 / d, so the root does)
			steps.transported = true;
			steps.both = steps.surface > 0.0 && steps.transport > 0.0 ? steps.surface * steps.transport / (steps.surface + steps.transport) : 0.0;
			return steps;
		}
		if (gases == 1 && nu_vapour != 0) {
			const double dg = gas_diffusion(table, vapour, temperature);
			double gas = 0.0;
			for (size_t s = cell.amount.first(); s < cell.amount.size(); s = cell.amount.after(s)) {
				gas += table.species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Gas ? static_cast<double>(cell.amount[s]) : 0.0;
			}
			if (!(dg > 0.0) || !(gas > 0.0)) {
				return steps; // (no gas round the grains to carry it: the surface sets the pace)
			}
			const auto x = static_cast<size_t>(vapour.index);
			CellState here = cell;
			here.amount[x] = here.amount[x] > 0 ? here.amount[x] : 1; // (none of it yet: from one quantum's worth)
			bool defined = false;
			const double at = affinity(table, here, reaction.terms(), temperature, defined, meta);
			if (!defined || at != at || at == HUGE_VAL || at == -HUGE_VAL) {
				return steps;
			}
			const double per_quantum = pressure / rt / (gas + static_cast<double>(here.amount[x] - cell.amount[x])); // mol/m^3 a quantum of its fraction
			const double c = static_cast<double>(cell.amount[x]) * per_quantum;
			const double c_eq = static_cast<double>(here.amount[x]) * per_quantum * exp(at / (static_cast<double>(nu_vapour) * rt));
			const double gap = c > c_eq ? c - c_eq : c_eq - c;
			steps.transport = 2.0 * dg / d * gap / static_cast<double>(nu_vapour < 0 ? -nu_vapour : nu_vapour);
			steps.still = steps.transport * d;
			steps.transported = true;
			steps.both = steps.surface > 0.0 && steps.transport > 0.0 ? steps.surface * steps.transport / (steps.surface + steps.transport) : 0.0;
			return steps;
		}
		// (Stage 71) nothing dissolved to carry: a pure substance changing phase at its surface, limited by the heat its
		// change carries between the surface and the liquid round it
		double liquid = 0.0, dh = 0.0;
		for (size_t s = cell.amount.first(); s < cell.amount.size(); s = cell.amount.after(s)) {
			liquid += cell.amount[s] > 0 && table.species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Liquid ? 1.0 : 0.0;
		}
		for (const Term &t : reaction.terms()) {
			const SpeciesDef &def = table.species(t.species);
			dh += t.nu * (def.hf + def.cp * (temperature - T0));
		}
		const SolventPoint w = cell_liquid_at(table, cell, temperature); // (Stage 108: its own liquid's)
		if (!(liquid > 0.0) || !(dh * dh > 1.0) || !(w.k > 0.0) || !(w.nu > 0.0) || !(w.pr > 0.0)) {
			return steps; // in no liquid (heat reaches it as fast as the cell's), or no heat to carry
		}
		// (Stage 490) at rest, each grain conducts to its own share of the liquid: steady conduction between concentric
		// spheres, the grain's radius a and b its share's, (b/a)^3 = 1 + V_liquid / V_grains, Nu = 2 / (1 - a/b) (the
		// outer sphere Happel's cell, 1958, holding the grain's share of the liquid). Plentiful liquid: Nu 2, a sphere in
		// an unbounded liquid; a mush whose liquid is a film between its grains: its heat crosses the film's thickness,
		// not a grain's size
		const double grains = static_cast<double>(cell.amount[static_cast<size_t>(kinetics.in.index)]) * MOL_PER_QUANTUM * table.species(kinetics.in).molar_volume;
		const double share = grains > 0.0 ? cbrt(1.0 + cell_liquid_volume(table, cell, temperature, true) / grains) : HUGE_VAL;
		const double at_rest = share > 1.0 && share < HUGE_VAL ? 2.0 * share / (share - 1.0) : 2.0;
		const double nusselt = at_rest + (dissipation > 0.0 ? 0.4 * pow(dissipation * d * d * d * d / (w.nu * w.nu * w.nu), 0.25) * cbrt(w.pr) : 0.0);
		// J/mol of |A|: T - T_eq = A T / dH
		steps.transport = nusselt * w.k / d * (a > 0.0 ? a : -a) * temperature / (dh * dh);
		steps.still = steps.transport * d * (at_rest / nusselt);
		steps.stirred = steps.transport * (1.0 - at_rest / nusselt);
		steps.transported = true;
		steps.both = steps.surface > 0.0 && steps.transport > 0.0 ? steps.surface * steps.transport / (steps.surface + steps.transport) : 0.0;
		return steps;
	}
	const int32_t nu_signed = reaction.nu(carried);
	const double nu = nu_signed < 0 ? -nu_signed : nu_signed;
	std::array<Term, MAX_TERMS> with{}; // the carried species and its fellows, each with its coefficient
	size_t fellows = 0;
	double coefficient = 0.0;
	{
		double count = 0.0, resistance = 0.0;
		for (const Term &t : reaction.terms()) {
			const SpeciesDef &def = table.species(t.species);
			const bool fellow = t.species == carried ||
					(table.species(carried).charge != 0 && def.charge != 0 && def.phase == Phase::Aqueous && (t.nu < 0) == (nu_signed < 0));
			if (!fellow) {
				continue;
			}
			const double dt = diffusion(table, t.species, temperature), n = t.nu < 0 ? -t.nu : t.nu;
			if (!(dt > 0.0)) {
				return steps; // a species whose diffusion is not known: transport puts no limit on it
			}
			count += n;
			resistance += n / dt;
			with[fellows++] = t;
		}
		coefficient = count / resistance;
	}
	if (!(coefficient > 0.0)) {
		return steps;
	}
	// its concentration in the solvent, mol/m^3
	double solvent = 0.0;
	for (size_t s = cell.amount.first(); s < cell.amount.size(); s = cell.amount.after(s)) {
		if (cell.amount[s] == 0) {
			continue; // (Stage 75: it adds nothing, and its volume at T is two of Kell's evaluations)
		}
		const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
		solvent += def.phase == Phase::Liquid ? static_cast<double>(cell.amount[s]) * MOL_PER_QUANTUM * molar_volume_at(table, def, temperature) : 0.0; // at T (Stage 67)
	}
	solvent += solvent > 0.0 ? volume_of_mixing(table, cell, temperature, false) : 0.0; // (Stage 427) its liquids' volume of mixing
	if (!(solvent > 0.0)) {
		return steps;
	}
	// How far it is from C_eq, the concentration at which the reaction would be at equilibrium, all else held:
	// Newton's steps in ln n on the affinity (its activity, coefficients and all), each from the affinity's
	// slope there, until a step would move the gap by under 1%. Near equilibrium (growth, the usual case) one
	// step; with none of it yet (a crystal dissolving into pure water) it starts from one quantum's worth. Its
	// fellows follow it by their coefficients.
	const auto x = static_cast<size_t>(carried.index);
	const bool used = forward == (nu_signed < 0); // this direction uses it up: it is carried to the surface
	CellState here = cell;
	const int64_t n = here.amount[x] > 0 ? here.amount[x] : static_cast<int64_t>(nu);
	const auto put = [&](double amount) { // the carried species at `amount`, its fellows by their share of the change
		const double change = amount - static_cast<double>(cell.amount[x]);
		for (size_t f = 0; f < fellows; ++f) {
			const auto j = static_cast<size_t>(with[f].species.index);
			const double moved = static_cast<double>(cell.amount[j]) + change * with[f].nu / nu_signed;
			// (Stage 363) a fellow past int64's range held at its top (a probe near the carried's 9e18 guard, with a fellow of
			// a larger coefficient: arm64 converts so, x86 left it undefined)
			here.amount[j] = j == x ? static_cast<int64_t>(amount) : moved < 1.0 ? 1 : moved >= 9.2e18 ? INT64_MAX : static_cast<int64_t>(moved);
		}
	};
	put(static_cast<double>(n));
	bool defined = false;
	double at = affinity(table, here, reaction.terms(), temperature, defined, meta); // every reading from the one function: their differences are what counts
	if (!defined || at != at || at == 0.0 || (at > 0.0) != forward) {
		return steps;
	}
	double ratio = 0.0; // ln (C_eq / C)
	if (at == HUGE_VAL || at == -HUGE_VAL) { // another species is absent: at equilibrium all of it is used, or none
		if (!used) {
			return steps;
		}
		ratio = -1e300;
	}
	for (int i = 0; i < 8 && ratio > -1e300; ++i) {
		const double from = static_cast<double>(here.amount[x]);
		const int64_t dn = here.amount[x] / 1000000 > 0 ? here.amount[x] / 1000000 : 1;
		const CellState held = here;
		put(from + static_cast<double>(dn));
		const double moved = affinity(table, here, reaction.terms(), temperature, defined, meta);
		here = held;
		const double slope = (moved - at) / log((from + static_cast<double>(dn)) / from); // J/mol per unit of ln n
		if (!defined || !(slope != 0.0) || slope != slope) {
			return steps;
		}
		const double step = -at / slope;
		ratio += step;
		if (ratio > 700.0) {
			return steps; // it carries away far faster than the surface could make it
		}
		if (ratio < -20.0 || (step < 0.02 && step > -0.02)) {
			break; // all of it used at equilibrium, or the gap within 1%
		}
		const double next = static_cast<double>(n) * exp(ratio);
		if (!(next >= 1.0) || next > 9.0e18) {
			break;
		}
		put(next);
		at = affinity(table, here, reaction.terms(), temperature, defined, meta);
		if (!defined || at != at || at == HUGE_VAL || at == -HUGE_VAL) {
			return steps;
		}
	}
	const double c = static_cast<double>(cell.amount[x]) * MOL_PER_QUANTUM / solvent;
	const double c_eq = static_cast<double>(n) * MOL_PER_QUANTUM / solvent * (ratio < -700.0 ? 0.0 : exp(ratio));
	double gap = c > c_eq ? c - c_eq : c_eq - c;
	if (!fast.empty() && fellows == 1 && table.species(carried).charge == 0) {
		gap *= carried_as(table, cell, reaction, carried, temperature, c, c_eq, solvent, coefficient, fast);
	}
	// the film's: Sano, Yamaguchi and Adachi (1974), Sh = 2 + 0.4 (eps d^4 / nu^3)^(1/4) Sc^(1/3); 2 at rest (Stage 57)
	double sherwood = 2.0;
	double rho = 0.0; // at T (Stage 67)
	const double mu = cell_liquid_viscosity(table, cell, temperature); // (Stage 108: its own liquid's)
	liquid_density(table, cell, temperature, rho);
	if (dissipation > 0.0 && mu > 0.0 && rho > 0.0) {
		const double kinematic = mu / rho;
		sherwood += 0.4 * pow(dissipation * d * d * d * d / (kinematic * kinematic * kinematic), 0.25) * pow(kinematic / coefficient, 1.0 / 3.0);
	}
	steps.transport = sherwood * coefficient / d * gap / nu;
	steps.still = steps.transport * d * (2.0 / sherwood);
	steps.stirred = steps.transport * (1.0 - 2.0 / sherwood);
	steps.transported = true;
	steps.both = steps.surface > 0.0 && steps.transport > 0.0 ? steps.surface * steps.transport / (steps.surface + steps.transport) : 0.0;
	return steps;
}

// (Stage 509, GAME_SPEC §9 Sizes) a solid's classes grown (dissolved: `consumed`) over a step by its surface law, each
// grain at its own size: dL/dt = 2 v J(L), J the two steps in series on a grain L across (SurfaceSteps::on), times `per`.
// By the midpoint's rate; where that is past a twentieth from the start's (a grain far smaller than transport's film,
// growing into it, or wearing away), in eighths. The change of all of them, quanta
static double grown(Grades &classes, const SpeciesDef &solid, const SurfaceSteps &steps, double per, bool consumed, double seconds) {
	const double sign = consumed ? -1.0 : 1.0;
	const auto speed = [&](double across) { return 2.0 * solid.molar_volume * per * steps.on(across); }; // m/s
	const auto after = [&](double from, double h, bool *even) { // (the grain's diameter `h` on, none less than none)
		const double rate = speed(from), middle = from + sign * rate * 0.5 * h, at = middle > 0.0 ? speed(middle) : rate;
		if (even != nullptr) {
			*even = middle > 0.0 && std::fabs(at - rate) <= 0.05 * rate;
		}
		return std::max(from + sign * at * h, 0.0);
	};
	double change = 0.0;
	for (Grade &g : classes) {
		const double began = grade_diameter(solid, g);
		bool even = true;
		double across = after(began, seconds, &even);
		if (!even) {
			across = began;
			for (int i = 0; i < 8 && across > 0.0; ++i) {
				across = after(across, seconds / 8.0, nullptr);
			}
		}
		const double was = g.quanta, by = began > 0.0 ? across / began : 0.0;
		g.quanta = was * by * by * by;
		change += std::fabs(g.quanta - was);
	}
	return change;
}

namespace {

double driver(const rates::Ask &ask) {
	const SpeciesTable &table = ask.table;
	const CellState &state = ask.state;
	const Kinetics &kinetics = ask.reaction.kinetics();
	const int32_t nu = ask.reaction.nu(kinetics.in);
	const double per = static_cast<double>(nu < 0 ? -nu : nu);
	const SurfaceSteps steps = surface_steps(table, state, ask.reaction, ask.temperature, ask.a, ask.dissipation, ask.meta, ask.pressure, ask.fast);
	double driver = steps.both * per;
	if (!state.grades.empty() && graded(state, kinetics.in)) {
		// (Stage 509) at the size its volume is to its area (Sauter's mean): where its surface is. The flux over all of
		// them, each at its own, leapt with every nucleus born, of next to no area, and held the step for nothing
		double square = 0.0, cube = 0.0;
		for (const Grade &g : grades_of(state, kinetics.in)) {
			const double d = grade_diameter(table.species(kinetics.in), g), its = static_cast<double>(g.count) * d * d;
			square += its;
			cube += its * d;
		}
		driver = square > 0.0 ? steps.on(cube / square) * per : driver;
	}
	return driver;
}

double extent(const rates::Ask &ask, double seconds, rates::Sizes *sizes) {
	const SpeciesTable &table = ask.table;
	const CellState &rs = ask.state;
	const Kinetics &kinetics = ask.reaction.kinetics();
	const auto in = static_cast<size_t>(kinetics.in.index);
	const int32_t nu = ask.reaction.nu(kinetics.in);
	const double per = static_cast<double>(nu < 0 ? -nu : nu);
	const bool consumed = ask.forward == (nu < 0); // this direction uses the solid up
	const SpeciesDef &solid = table.species(kinetics.in);
	// mol/m^2/s of the solid: at its surface and by transport, in series (GAME_SPEC §7), as they are at the step's start
	const SurfaceSteps steps = surface_steps(table, rs, ask.reaction, ask.temperature, ask.a, ask.dissipation, ask.meta, ask.pressure, ask.fast);
	const double flux = steps.both * per;
	// N equal spheres of n mol: area = (36 pi)^(1/3) N^(1/3) (n v)^(2/3), so
	// dn/dt = -+ g n^(2/3) and n^(1/3) moves linearly: exact over the step
	const double g = 4.835975862049409 * cbrt(static_cast<double>(rs.particles[in])) * cbrt(solid.molar_volume * solid.molar_volume) * flux;
	const double mol = static_cast<double>(rs.amount[in]) * MOL_PER_QUANTUM;
	const double root = cbrt(mol);
	const double moved = g * seconds / 3.0;
	const double after = consumed ? (root > moved ? root - moved : 0.0) : root + moved;
	const double change = after * after * after - mol;
	double wanted = (change < 0.0 ? -change : change) / MOL_PER_QUANTUM / per;
	if (!rs.grades.empty() && graded(rs, kinetics.in)) { // (Stage 509) each of its sizes by itself
		sizes->before = grades_of(rs, kinetics.in);
		sizes->after = sizes->before;
		sizes->change = grown(sizes->after, solid, steps, per, consumed, seconds);
		wanted = sizes->change / per;
	}
	return wanted;
}

// nucleation: where this direction makes the solid from a supersaturated solution, from the solution (primary), and
// (Stage 66) bred from the crystals there by the stirring (secondary: fragments its turning chips off them, each grown
// from one quantum)
bool nuclei(const rates::Ask &ask, double &per_second) {
	const SpeciesTable &table = ask.table;
	const CellState &rs = ask.state;
	const Kinetics &kinetics = ask.reaction.kinetics();
	const int32_t nu = ask.reaction.nu(kinetics.in);
	const bool consumed = ask.forward == (nu < 0);
	if (consumed || !(kinetics.nucleation > 0.0 || kinetics.secondary > 0.0) || nu != 1) {
		return false;
	}
	double liquid = 0.0; // quanta of solvent
	for (size_t s = rs.amount.first(); s < rs.amount.size(); s = rs.amount.after(s)) {
		if (rs.amount[s] > 0 && table.species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Liquid) {
			liquid += static_cast<double>(rs.amount[s]);
		}
	}
	const double rt = GAS_CONSTANT * ask.temperature;
	const double excess = ask.a / rt < 700.0 ? exp(ask.a / rt) - 1.0 : 1e300; // S - 1
	const double mol = static_cast<double>(rs.amount[static_cast<size_t>(kinetics.in.index)]) * MOL_PER_QUANTUM;
	const double primary = kinetics.nucleation > 0.0 ? kinetics.nucleation * melt_kg(table, rs, ask.reaction, liquid) * primary_nucleation(kinetics, ask.a / rt) : 0.0;
	// (Stage 270, K4 off) stirring breeds none
	const double bred = kinetics.secondary > 0.0 && ask.dissipation > 0.0 && rs.amount[static_cast<size_t>(kinetics.in.index)] > 0 && ask.breeds
			? kinetics.secondary * ask.dissipation * mol * static_cast<double>(table.molar_mass_ug(kinetics.in)) * 1e-9 * pow(excess, kinetics.secondary_order)
			: 0.0;
	per_second = primary + bred;
	return true;
}

} // namespace

const rates::Law rates::SURFACE{ Kinetics::Law::Surface, "surface", true, false, false, driver, extent, nuclei };

} // namespace chem
