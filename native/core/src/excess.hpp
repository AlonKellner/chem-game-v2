#pragma once

#include "chem/math.hpp"
#include "chem/quantity.hpp"
#include "chem/species.hpp"
#include "chem/thermo.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <string_view>

// How a mixture departs from an ideal one (Stage 552, GAME_SPEC §10 "One excess, its models"; T-FND-6): what a cell's
// mixtures hold (Mix), and the models of their excess, each one excess Gibbs energy in a file of its own
// (excess_*.cpp) and a row of models(). What a cell's state implies (thermo.cpp) asks through this header alone and
// names no model (ctest excess_behind_interface): another model is a file and a row.
namespace chem::excess {

inline constexpr double INFINITE = std::numeric_limits<double>::infinity();

// A solute's molality is its amount per 55.51 mol of the cell's liquid: per kg
// when the liquid is water (18.015 g/mol). Counting the solvent in moles, not
// kilograms, is what keeps a mixed solvent consistent with its solutes
// (Gibbs-Duhem).
inline constexpr double SOLVENT_MOL_PER_UNIT = 1.0 / 0.018015;

// What a cell's mixtures hold, in quanta: its gas; its liquid (the solvent)
// and the particles dissolved in it (GAME_SPEC §4.6). Walls are in neither.
// With them, the excess of the solution (GAME_SPEC §10): each particle's
// ln gamma, and the solvent's share of it.
struct Mix {
	// (Stage 64) the table's own particles only are set and read: n of them zeroed, not the whole bound's. (Stage 575) As
	// many as the table has, `n`
	[[gnu::always_inline]] explicit Mix(size_t n) noexcept {
		if (n > PARTICLES_IN_PLACE) [[unlikely]] {
			grow(n);
		}
		std::fill_n(particles.begin(), n, 0.0);
		std::fill_n(ln_gamma.begin(), n, 0.0);
		std::fill_n(ln_gamma_slope.begin(), n, 0.0);
		std::fill_n(ln_gamma_curve.begin(), n, 0.0);
	}
	// (Stage 64) the listed particles only: no other is read (Stage 575: of a table of `n`)
	[[gnu::always_inline]] Mix(const ParticleIndex *ions, size_t count, size_t n) noexcept {
		if (n > PARTICLES_IN_PLACE) [[unlikely]] {
			grow(n);
		}
		for (size_t k = 0; k < count; ++k) {
			particles[ions[k]] = 0.0;
			ln_gamma[ions[k]] = 0.0;
			ln_gamma_slope[ions[k]] = 0.0;
			ln_gamma_curve[ions[k]] = 0.0;
		}
	}
	double gas = 0.0;
	double liquid = 0.0;
	// (Stage 99) the liquids that hold what is dissolved (SpeciesDef::dissolves), quanta: what molality is per, and whose
	// share of the solution's excess the solvent's is. Every liquid dissolving: `liquid`, to the bit
	double solvent = 0.0;
	PerParticle<double> particles{ unset };
	double dissolved = 0.0; // the particles' sum
	PerParticle<double> ln_gamma{ unset };
	double solvent_excess = 0.0; // the excess part of ln a of the solvent
	// (Stage 341, GAME_SPEC §10) the excess's slope and curve in T at 25 °C, each particle's and the solvent's, and
	// their sums over the mixture's moles: what its heat is (heat_of), and what takes ln gamma to T
	PerParticle<double> ln_gamma_slope{ unset }, ln_gamma_curve{ unset };
	double solvent_slope = 0.0, solvent_curve = 0.0;
	double lambda = 0.0, kappa = 0.0; // mol/K, mol/K^2
	bool layered = false;
	double pressure_ratio = P_ATMOSPHERE / P_STANDARD; // the cell's pressure over the standard's (Stage 28: a sealed cell's own)
	double kelvin = T0; // (Stage 341) the liquid's temperature, which the excess is of (GAME_SPEC §10)
	double gas_kelvin = 0.0; // (Stage 1042) the gas's temperature, which its fugacity is of (0: none known, an ideal gas's activity)
	double gas_log = 0.0; // ln(gas_kelvin / T0), once a mixture (set_gas_kelvin)
	void set_gas_kelvin(double kelvin) {
		gas_kelvin = kelvin > 0.0 ? kelvin : 0.0;
		gas_log = gas_kelvin > 0.0 ? chem::log(gas_kelvin / T0) : 0.0;
	}
	// (Stage 1042, GAME_SPEC §6 A real gas) the virial mixture rule, a cross term nought: the gases' n_j^2 times each's
	// residual's terms (quanta^2 J/mol, J/(mol K)); over the gas's quanta, the mixture's residual (gas_heat_of)
	double gas_h0 = 0.0, gas_cp = 0.0, gas_s0 = 0.0;
	void add_gas(const SpeciesDef &def, double quanta) {
		gas += quanta;
		if (def.real_cp != 0.0 || def.real_h0 != 0.0 || def.real_s0 != 0.0) {
			const double q2 = quanta * quanta;
			gas_h0 += q2 * def.real_h0;
			gas_cp += q2 * def.real_cp;
			gas_s0 += q2 * def.real_s0;
		}
	}
	// (Stage 108) each liquid species it holds (LIQUID_KINDS at most: what more there are mixes ideally), its quanta, and
	// its ln gamma among them (GAME_SPEC §10), set by complete() where two or more mix otherwise than ideally
	int liquid_kinds = 0;
	bool mixes = false; // some ln gamma is set
	Liquids *strata = nullptr; // (Stage 532) where the liquids it stands as are told, if asked (Model::at_kelvin)
	std::array<const SpeciesDef *, LIQUID_KINDS> liquid_def{};
	std::array<int32_t, LIQUID_KINDS> liquid_species{};
	std::array<double, LIQUID_KINDS> liquid_amount{}, liquid_ln_gamma{};
	void add_liquid(const SpeciesDef &def, int32_t species, double quanta) {
		if (liquid_kinds < LIQUID_KINDS) {
			liquid_def[static_cast<size_t>(liquid_kinds)] = &def;
			liquid_species[static_cast<size_t>(liquid_kinds)] = species;
			liquid_amount[static_cast<size_t>(liquid_kinds)] = quanta;
			++liquid_kinds;
		}
	}

private:
	[[gnu::noinline, gnu::cold]] void grow(size_t n) noexcept {
		particles.grow(n);
		ln_gamma.grow(n);
		ln_gamma_slope.grow(n);
		ln_gamma_curve.grow(n);
	}
};

// (Stage 64) `subset`: only the particles listed (ascending), which hold every one the mixture has, and only the pairs
// listed (in the table's order), which hold every pair of them: the same sums in the same order, less the terms that are
// nought, so the same values bit for bit for the particles listed; another's ln gamma is left as it was. `pairs` null:
// every pair
struct Subset {
	const ParticleIndex *ions = nullptr;
	size_t ion_count = 0;
	const uint16_t *pairs = nullptr;
	size_t pair_count = 0;
};

// (Stage 341, GAME_SPEC §10, The excess with temperature) a solution's excess enthalpy at 25 °C, J, and its heat
// capacity, J/K: L = -R T0^2 Lambda and J = -2 R T0 Lambda - R T0^2 Kappa (nought with no solution)
struct ExcessHeat {
	double enthalpy = 0.0, capacity = 0.0;
};
// a mixture's, once its models were asked at 25 °C (first)
// (Stage 1042) a gas's residual's enthalpy and Gibbs energy at T, J/mol, of its terms (SpeciesDef::real_*)
inline double real_enthalpy(double h0, double cp, double kelvin) {
	return h0 + cp * (kelvin - T0);
}
inline double real_gibbs(double h0, double cp, double s0, double kelvin) {
	return h0 + cp * (kelvin - T0) - kelvin * (s0 + cp * chem::log(kelvin / T0));
}
// the same, ln(kelvin / T0) given
inline double real_gibbs_at(double h0, double cp, double s0, double kelvin, double ln_ratio) {
	return h0 + cp * (kelvin - T0) - kelvin * (s0 + cp * ln_ratio);
}
// its gases' residual, J at 25 °C and J/K: the mixture rule's sum over n_j^2, over the gas's moles
inline ExcessHeat gas_heat_of(const Mix &mix) {
	if (!(mix.gas > 0.0) || (mix.gas_h0 == 0.0 && mix.gas_cp == 0.0)) {
		return ExcessHeat{};
	}
	return ExcessHeat{ mix.gas_h0 / mix.gas * MOL_PER_QUANTUM, mix.gas_cp / mix.gas * MOL_PER_QUANTUM };
}
inline ExcessHeat heat_of(const Mix &mix) {
	const ExcessHeat gas = gas_heat_of(mix); // (Stage 1042)
	return ExcessHeat{ -GAS_CONSTANT * T0 * T0 * mix.lambda + gas.enthalpy, -2.0 * GAS_CONSTANT * T0 * mix.lambda - GAS_CONSTANT * T0 * T0 * mix.kappa + gas.capacity };
}

// (Stage 427, GAME_SPEC §10, Volumes that mix) The volume of mixing, at 25 C: what a mixture takes beyond the sum of its
// liquids' own volumes and its solutes' at infinite dilution, each part the derivative of an excess Gibbs energy by
// pressure. Each species' partial molar volume of mixing is its derivative by the species' amount; they sum to the whole
// over the amounts (Euler: each part is of degree one in them).
struct MixingVolume {
	bool any = false;
	MixingVolume() = default;
	explicit MixingVolume(const SpeciesTable &table) : by(liquid_groups(table)), particle(particle_count(table)) {} // (Stage 575)
	PerLiquid<double> by; // each liquid group's share, m^3 (the solutes' in water's, 0)
	PerParticle<double> particle; // each particle's partial molar volume of mixing, m^3/mol (the table's own)
	std::array<double, LIQUID_KINDS> liquid{}; // each of the mixture's liquids', in mix.liquid_species' order, m^3/mol
	double solvent = 0.0; // m^3 per mol of the solvent's units (a dissolving liquid's mol times its solvent_weight)
	bool solutes = false; // some particle's is set
};

// One model: one excess Gibbs energy, asked for its derivatives. Each ADDS to what stands in the mixture, in models()'
// order (a sum of floating-point numbers is its order's); one whose parameters the table lacks adds nothing, which is
// how a knob leaves it out (SpeciesTable::idealised empties them).
class Model {
public:
	virtual ~Model() = default;
	virtual std::string_view id() const = 0;
	// whether the table has its parameters
	virtual bool in(const SpeciesTable &table) const = 0;
	// its layers at 25 °C: each particle's ln gamma and the solvent's share, with their slopes and curves in T, and their
	// sums over the mixture (Mix::lambda, kappa: its heat). Asked only of a solution (a solvent, and something in it)
	virtual void at_25(const SpeciesTable &, Mix &, const Subset *) const {}
	// what it adds at the mixture's own temperature (Mix::kelvin), after every model's at_25
	virtual void at_kelvin(const SpeciesTable &, Mix &, const Subset *) const {}
	// whether the table has its volume's parameters; `electrolyte` false: but for what is dissolved
	virtual bool has_volume(const SpeciesTable &, bool) const { return false; }
	// its partial molar volumes; `electrolyte` false: of the liquids alone, without what is dissolved in them
	virtual void volume(const SpeciesTable &, const Mix &, bool, MixingVolume &) const {}
	// the liquids the mixture stands as, where this model parts them (two or more): true, and `out`'s count and shares
	virtual bool apart(const SpeciesTable &, const Mix &, Liquids &) const { return false; }
};

// every model, in the order they are asked: Pitzer's electrolytes, NRTL, Born's mixed solvents, Redlich and Kister's
// volumes, a neutral solute's own terms (Stage 850)
std::span<const Model *const> models();
const Model &pitzer();
const Model &nrtl();
const Model &born();
const Model &redlich_kister();
const Model &neutral(); // (Stage 850)

// the excess at 25 °C and its layers, once the mixture's amounts are known: what its heat is
void first(const SpeciesTable &table, Mix &mix, const Subset *subset = nullptr);
// the rest of it, at the mixture's temperature (mix.kelvin), once first has run
void at_kelvin(const SpeciesTable &table, Mix &mix, const Subset *subset = nullptr);
// both
void complete(const SpeciesTable &table, Mix &mix, const Subset *subset = nullptr);

// whether anything in the table mixes with a volume of its own; `electrolyte` false: but for what is dissolved
bool has_mixing_volume(const SpeciesTable &table, bool electrolyte = true);
// `electrolyte` false: the liquids' part alone (a cell's liquids without what is dissolved in them)
MixingVolume mixing_volume(const SpeciesTable &table, const Mix &mix, bool electrolyte);

// the electrolyte's pairs among the particles `listed`, in the table's order, at most `pairs`' size of them; false where
// there are more (a Subset is then given none: every pair)
bool pairs_among(const SpeciesTable &table, std::span<const bool> listed, std::span<uint16_t> pairs, size_t &count);
// Debye and Hueckel's part of a particle's ln gamma at an ionic strength over nought, mol/kg: df/dI, which a charge z
// with no interactions of its own takes z^2 / 2 of
double debye_huckel_by_ionic(const SpeciesTable &table, double ionic, double kelvin);

} // namespace chem::excess
