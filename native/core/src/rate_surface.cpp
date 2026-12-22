// (Stage 574, GAME_SPEC §7; T-FND-6) At a solid's surface (GAME_SPEC §7 Surface law): the surface's step and transport's in series, over its grains; its nuclei
#include "rates.hpp"

#include "chem/math.hpp"

#include <cmath>
#include <cstdint>
#include <span>

namespace chem {

using rates::liquid_quanta;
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

double binding_rate(double d1, double d2, int z1z2, double temperature, double epsilon) {
	constexpr double AVOGADRO = 6.02214076e23, CHARGE = 1.602176634e-19, VACUUM = 8.8541878128e-12, BOLTZMANN = 1.380649e-23, PI = 3.14159265358979323846;
	double reach = BINDING_DISTANCE; // Debye's R = r_c / (e^(r_c / a) - 1), r_c = z_1 z_2 Bjerrum's length
	if (z1z2 != 0 && epsilon > 0.0 && temperature > 0.0) {
		const double x = static_cast<double>(z1z2) * CHARGE * CHARGE / (4.0 * PI * VACUUM * epsilon * BOLTZMANN * temperature) / BINDING_DISTANCE;
		reach = x < 700.0 ? BINDING_DISTANCE * x / (exp(x) - 1.0) : 0.0;
	}
	return 4.0 * PI * AVOGADRO * (d1 + d2) * reach;
}

// (Stage 563, GAME_SPEC §7 Surface law) What more than the carried species alone crosses the film, where a fast equilibrium
// binds it one to one (iodine and iodide: triiodide; Stage 847: a hydrogen ion and acetate, acetic acid): each side of the
// film at that equilibrium, what binds and what is bound sum to the same on both, and the bound's difference goes by its
// own diffusion (Olander 1960). From `c` in the solution to `c_eq` at the surface, mol per m^3 of solvent; Sh D of the
// bound forms together, m^2/s, beside the carried's own `alone` (Sh_c D_c), and `still` their part at rest (Sh's still).
// (Stage 847) Each form at its own Sherwood number, `sherwood(D)`; and where the binding comes undone slowly beside the
// film's transport, less: linearised about its equilibrium, the bound form is out of it only within lambda =
// sqrt(D_b / (kappa (1 + m))) of the surface, kappa its relaxation there (k_off + k_on c_eq, k_on its meeting's,
// `binding_rate`), m its share's excess over the carried's, so of its excess m (1 - t) / (1 + m t), t = tanh(Ha) / Ha,
// Ha = delta / lambda, delta = d / Sh_b (the film's own; for a membrane, Smith, Meldon and Colton 1973)
template <class Sh>
static double carried_as(const SpeciesTable &table, const CellState &cell, const Reaction &reaction, SpeciesId carried, double temperature, double c, double c_eq, double solvent, double coefficient,
		double alone, double across, const Sh &sherwood, double still_sh, std::span<const Reaction> fast, double &still) {
	still = 0.0;
	const double kg = liquid_quanta(table, cell) * MOL_PER_QUANTUM * WATER_KG_PER_MOL;
	if (!(kg > 0.0) || !(coefficient > 0.0) || !(alone > 0.0) || !(across > 0.0) || c == c_eq) {
		return 0.0;
	}
	const double here = c * solvent / kg, there = c_eq * solvent / kg; // mol/kg
	const double epsilon = solvent_dielectric(table, temperature);
	double more = 0.0;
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
		if (!table.has(binds) || !table.has(bound) || reaction.nu(binds) != 0 || reaction.nu(bound) != 0) {
			continue; // (Stage 847: nor one the reaction itself makes or uses)
		}
		const double d = diffusion(table, bound, temperature);
		if (!(d > 0.0)) {
			continue;
		}
		const double k = exp(over_t), all = molality(table, cell, binds) + molality(table, cell, bound);
		const double share = all * k / ((1.0 + k * here) * (1.0 + k * there)); // the bound's difference over the carried's
		const double own = sherwood(d) * d, m = own * share / alone;
		const double on = binding_rate(coefficient, diffusion(table, binds, temperature), table.species(carried).charge * table.species(binds).charge, temperature, epsilon) *
				(kg / solvent); // kg/mol/s
		const double relax = on * (1.0 / k + there); // s^-1
		const double ha = across / sherwood(d) * std::sqrt(relax * (1.0 + m) / d), e2 = ha < 350.0 ? exp(-2.0 * ha) : 0.0;
		const double t = !(ha > 1e-6) ? 1.0 : (1.0 - e2) / ((1.0 + e2) * ha);
		const double by = (1.0 - t) / (1.0 + m * t);
		more += own * share * by;
		still += still_sh * d * share * by;
	}
	return more;
}

SurfaceSteps surface_steps(const SpeciesTable &table, const CellState &cell, const Reaction &reaction, double temperature, double a, double dissipation, const CellMeta *meta, double pressure,
		std::span<const Reaction> fast, const Sherwood *film) {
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
		steps.transport = 2.0 * dg / d * c / static_cast<double>(nu_driver < 0 ? -nu_driver : nu_driver);
		steps.still = steps.transport * d;
		steps.transported = true;
		steps.both = steps.surface > 0.0 && steps.transport > 0.0 ? steps.surface * steps.transport / (steps.surface + steps.transport) : 0.0;
		return steps;
	}
	if (!table.has(carried)) {
		// (Stage 382, GAME_SPEC §7 Surface law) nothing dissolved and no driver, a gas among its terms: a solid giving off
		// a gas or a gas depositing on it (iodine's sublimation). The gas carried through the cell's gas round the grains
		// by diffusion (Sh 2: Maxwell's law for a sphere in still gas), from its concentration there to the equilibrium's
		// at the surface, c_eq = c e^(A / (nu RT)) (an ideal gas's activity its fraction), per its coefficient
		SpeciesId vapour{};
		int32_t nu_vapour = 0, gases = 0;
		for (const Term &t : reaction.terms()) {
			if (table.species(t.species).phase == Phase::Gas) {
				vapour = t.species;
				nu_vapour = t.nu;
				++gases;
			}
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
	const double gap = c > c_eq ? c - c_eq : c_eq - c;
	// the film's: Sano, Yamaguchi and Adachi (1974), Sh = 2 + 0.4 (eps d^4 / nu^3)^(1/4) Sc^(1/3); 2 at rest (Stage 57);
	// (Stage 847) or one given, on its own length
	Sherwood sh{};
	double kinematic = 0.0;
	{
		double rho = 0.0; // at T (Stage 67)
		const double mu = cell_liquid_viscosity(table, cell, temperature); // (Stage 108: its own liquid's)
		liquid_density(table, cell, temperature, rho);
		kinematic = mu > 0.0 && rho > 0.0 ? mu / rho : 0.0;
	}
	if (film != nullptr) {
		sh = *film;
	} else if (dissipation > 0.0 && kinematic > 0.0) {
		sh.scale = 0.4 * pow(dissipation * d * d * d * d / (kinematic * kinematic * kinematic), 0.25);
	}
	const double across = sh.across > 0.0 ? sh.across : d;
	const auto sherwood_of = [&](double dc) { return sh.scale > 0.0 && kinematic > 0.0 ? sh.still + sh.scale * pow(kinematic / dc, sh.power) : sh.still; };
	const double sherwood = sherwood_of(coefficient), alone = sherwood * coefficient;
	// (Stage 563, 847) the carried alone, or with what a fast equilibrium binds it in, each at its own Sherwood number
	double bound = 0.0, bound_still = 0.0;
	if (!fast.empty() && fellows == 1) {
		bound = carried_as(table, cell, reaction, carried, temperature, c, c_eq, solvent, coefficient, alone, across, sherwood_of, sh.still, fast, bound_still);
	}
	steps.transport = (alone + bound) / across * gap / nu;
	const double at_rest = bound > 0.0 ? (sh.still * coefficient + bound_still) / (alone + bound) : sh.still / sherwood; // the share at rest
	steps.still = steps.transport * across * at_rest;
	steps.stirred = steps.transport * (1.0 - at_rest);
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
