#pragma once

#include <memory>
#include "chem/species.hpp"
#include "chem/world.hpp"

#include <array>
#include <cstdint>
#include <span>

// What a cell's conserved state implies (GAME_SPEC §4.1, §4.2, §4.6): its heat
// capacity, its temperature, its entropy. Derived, never stored.
namespace chem {

inline constexpr double T0 = 298.15; // K: the reference temperature of the species table
inline constexpr double GAS_CONSTANT = 8.314462618; // J/mol/K (CODATA 2018)
inline constexpr double FARADAY = 96485.33212; // C/mol (CODATA 2018; Stage 65's conductivity, Stage 110's circuits)
inline constexpr double P_STANDARD = 100000.0; // Pa: the species table's standard pressure (1 bar)

// A cell's thermal state. Open (a cell with a gas path to an elastic one, at
// one atmosphere), its energy is its enthalpy H. Sealed (GAME_SPEC §6, Stage
// 28: a rigid cell with no gas path to an elastic one), its energy is
// E = U + P_atm V, its internal energy and the room's work on its volume: at
// one atmosphere and full that is its enthalpy, so a cell sealed or opened
// keeps its temperature there. With the condensed phases incompressible and
// the gas ideal, E = H(T) - n_gas R T + P_atm V_free, V_free the volume its
// solids and liquids leave, and its pressure is n_gas R T / V_free. Stage 67:
// its liquids grow with temperature (expansion()), their Gibbs energy
// G0(T) + V_c(T) (P - P_atm), so E gains - T V_c'(T) (P - P_atm), its entropy
// - V_c'(T) (P - P_atm), each condensed species' potential v_i(T) (P - P_atm);
// its temperature is then E's root (Newton's), V_free at it.
struct Thermal {
	// false when the cell holds a species without thermodynamic data, or its
	// heat capacity is not positive, or it is sealed and its solids and
	// liquids leave no room for its gas: it then has no temperature
	bool defined = false;
	// J/K: what heat raises its temperature by, dE/dT: sum of n_i Cp_i; a
	// sealed cell's at constant volume, less n_gas R
	double heat_capacity = 0.0;
	double temperature = 0.0; // K: T0 + (H - sum of n_i Hf_i) / heat capacity; sealed, from E as above
	double pressure = P_ATMOSPHERE; // Pa
	bool sealed = false;
	double free_volume = 0.0; // m^3: a sealed cell's V_free
	// (Stage 168) a cell neither sealed nor pressed: its temperature is T0 + (E - formation) / heat_capacity, a
	// straight line in its energy while its matter stays; `formation`, J: the sum of n_i Hf_i
	bool plain = false;
	double formation = 0.0;
	// (Stage 341) its solution's excess enthalpy at 25 °C (J) and heat capacity (J/K), in its formation and capacity
	// (MatterSums): what a probe takes its excess's change from
	double excess = 0.0, excess_capacity = 0.0;
	bool operator==(const Thermal &) const = default; // (Stage 1101: a kept one is the one derived now)
};

// (Stage 75) What a cell's mixtures hold, in quanta (GAME_SPEC §4.6): its gas, its liquid (the solvent) and each
// particle dissolved in it, each summed over its species in order. Of its matter alone, so kept while only energy
// moves (World::matter_revision); what is read from them is what is read from the cell.
struct CellMixtures {
	double gas = 0.0, liquid = 0.0;
	double solvent = 0.0; // (Stage 99) the liquids that hold what is dissolved, quanta: what molality is per
	PerParticle<double> particles; // (Stage 575: as many as its table has)
	// (Stage 81) the particles it has, ascending, and its ionic strength: what a probe and stands() read, once a matter
	// change, not once a reaction
	PerParticle<ParticleIndex> present;
	size_t present_count = 0;
	double ionic = 0.0;
	// (Stage 108) its liquid species (LIQUID_KINDS at most) and their quanta: what NRTL reads
	int liquid_kinds = 0;
	std::array<int32_t, LIQUID_KINDS> liquid_species{};
	std::array<double, LIQUID_KINDS> liquid_amount{};
	double gas_h0 = 0.0, gas_cp = 0.0, gas_s0 = 0.0; // (Stage 1042) its gases' residual sums (excess.hpp's Mix)
};
CellMixtures cell_mixtures(const SpeciesTable &table, const CellState &cell);

// (Stage 99, GAME_SPEC §10, Liquids that do not mix) The liquids a cell's liquid stands as: one, or, where its liquids
// split, two or more in equilibrium (the hull's flash; what is dissolved is not read). `species`: its liquid species,
// in the table's order (`kinds` of them); `share[j][k]`: what part of species k is in liquid j, each species' shares
// summing to 1. `count` 0: it holds no liquid.
struct Liquids {
	int count = 0, kinds = 0;
	std::array<int32_t, LIQUID_KINDS> species{};
	std::array<std::array<double, LIQUID_KINDS>, LIQUID_KINDS> share{};
};
Liquids liquids_of(const SpeciesTable &table, const CellState &cell);

// `meta` is the cell's (null: open). A reservoir's is not asked for.
Thermal thermal_state(const SpeciesTable &table, const CellState &cell, const CellMeta *meta = nullptr);
// (Stage 75) What a cell's thermal state takes of its matter alone: sum of n_i Hf_i and of n_i Cp_i (J, J/K), each
// species in order; `known` false when it holds a species without thermodynamic data. The same for any energy, so
// kept while only energy moves (World::matter_revision); thermal_state from them is the value thermal_state gives.
// (Stage 341) Its solution's excess enthalpy at 25 °C, J, and heat capacity, J/K, are in them: `excess` and
// `excess_capacity` say how much (GAME_SPEC §10, The excess with temperature).
struct MatterSums {
	bool known = true;
	double formation = 0.0, capacity = 0.0;
	double excess = 0.0, excess_capacity = 0.0;
};
MatterSums matter_sums(const SpeciesTable &table, const CellState &cell);
Thermal thermal_state(const SpeciesTable &table, const CellState &cell, const CellMeta *meta, const MatterSums &sums);

// The enthalpy, in J, of these amounts at temperature T: sum of n_i (Hf_i + Cp_i (T - T0)), and (Stage 341) its
// solution's excess, L + J (T - T0): thermal_state's inverse.
// `ok` is false when a species present has no thermodynamic data.
double enthalpy_at(const SpeciesTable &table, const CellState &cell, double temperature, bool &ok);

// (Stage 108) What grows with temperature, m^3 at the table's state (25 C): each liquid's own (SpeciesDef::liquid), the
// solutes' with water's (liquid 0)
struct Expanding {
	Expanding() = default;
	explicit Expanding(const SpeciesTable &table) : by(liquid_groups(table)) {} // (Stage 575: as many as its table has)
	PerLiquid<double> by;
	double total() const {
		double t = 0.0;
		by.each([&](size_t k) { t += by[k]; }); // (Stage 575: in place, a loop of fixed length)
		return t;
	}
	// this, and `extent` times `step` (a reaction's extent: what it makes grows with what it is)
	Expanding plus(const Expanding &step, double extent) const {
		Expanding out;
		out.by.grow(by.size());
		by.each([&](size_t k) {
			out.by[k] = by[k] + extent * step.by[k];
		});
		return out;
	}
};
struct Fill {
	// false when the cell holds a condensed species (not a wall, not a solute)
	// whose molar volume is unknown
	bool defined = false;
	double gas = 0.0; // m^3: n_gas R T / P, at one atmosphere; a sealed cell's, the room its solids and liquids leave
	double condensed = 0.0; // m^3: sum of n_i v_i over its solids and liquids (walls take no room)
};

// The volume the cell's contents take at temperature T (GAME_SPEC §6). Solutes
// take their apparent molar volume (GAME_SPEC §10), or none if they have none.
// Liquids and solutes grow with the solvent from 25 C (Stage 67: expansion());
// solids keep the table's.
Fill fill_of(const SpeciesTable &table, const CellState &cell, double temperature, const CellMeta *meta = nullptr);

// How far a rigid cell is from exactly full, in m^3: gas + condensed - volume.
// Positive: over-full, gas must leave. Negative: under-full, gas must enter.
// `defined` is false when the cell has no temperature or no defined fill. A
// sealed cell is full by definition: 0.
double gas_excess(const SpeciesTable &table, const CellMeta &meta, const CellState &cell, bool &defined);

// The diameter, in m, of one particle of a solid in the cell: its volume
// shared equally among its particles, as spheres. 0 when there is none.
double particle_diameter(const SpeciesTable &table, const CellState &cell, SpeciesId species);

// The solvent's viscosity at T, Pa s (GAME_SPEC §7): the table's, read between
// its points in the logarithm and held beyond its ends. 0 with no table.
double solvent_viscosity(const SpeciesTable &table, double temperature);
// (Stage 79) a gas's viscosity at T, Pa s (air's at 1 atm, GAME_SPEC §6): the table's, read between its rows as the
// solvent's is, held beyond them; 0 where none is known
double gas_viscosity(const SpeciesTable &table, double temperature);
// (Stage 780, GAME_SPEC §6) a gas's own viscosity at T, Pa s: its rows (SpeciesDef::viscosity) read in ln mu against
// ln T, on along its end rows' slope beyond them (a power of T); a gas with none, air's (above); 0 for no gas
double species_gas_viscosity(const SpeciesTable &table, SpeciesId species, double temperature);
// Wilke's rule (Wilke 1950, J. Chem. Phys. 18, 517): a gas mixture's viscosity from its gases' amounts (any one scale),
// viscosities (Pa s) and molar masses (any one unit), mu = sum_i x_i mu_i / sum_j x_j phi_ij, phi_ij = (1 + (mu_i /
// mu_j)^1/2 (M_j / M_i)^1/4)^2 / (8 (1 + M_i / M_j))^1/2; a gas of no amount, viscosity or mass is left out; 0 with none
double wilke_viscosity(std::span<const double> amounts, std::span<const double> viscosities, std::span<const double> molar_masses);
// The viscosity at T of these amounts' gases (what else they hold is left out): each its own, by Wilke's rule; 0 with
// no gas whose viscosity is known
double gas_viscosity_of(const SpeciesTable &table, std::span<const SpeciesAmount> amounts, double temperature);

// The solvent's properties at a temperature (Stage 47: saturated liquid water, data/solutions.json's solvent), read
// between rows, held beyond the ends; all 0 where the table has none.
SolventPoint solvent_at(const SpeciesTable &table, double temperature);

// Stage 67 (GAME_SPEC §6): the solvent's density at T at one atmosphere, kg/m^3 (Kell's form, data/solutions.json's
// density; beyond its range its value and slope at the end), and its first and second derivatives by T; 0 with none
double solvent_density(const SpeciesTable &table, double temperature, double *slope = nullptr, double *curve = nullptr);
// Stage 88 (GAME_SPEC §6, Liquids that give): the solvent's isothermal compressibility at T at one atmosphere, 1/Pa
// (Kell's form, data/solutions.json's compressibility; beyond its range its value and slope at the end), and its first
// and second derivatives by T; 0 with none (a sealed cell's liquids then do not give)
double compressibility(const SpeciesTable &table, double temperature, double *slope = nullptr, double *curve = nullptr);
// (Stage 99, GAME_SPEC §10) a liquid's own (liquid 0 water's; one with none of its own, water's), as the solvent's
double compressibility(const SpeciesTable &table, int32_t liquid, double temperature, double *slope = nullptr, double *curve = nullptr);
// (Stage 99, GAME_SPEC §10) a liquid's surface tension against its vapour at T, N/m: its own terms (Mulero, Cachadina
// and Parra's form), or water's (chem/conduit.hpp's surface_tension) where it has none; and a cell's liquid's, the mean
// of its liquids' by their volumes at 25 C (0 with no liquid)
double liquid_tension(const SpeciesTable &table, int32_t liquid, double temperature);
double cell_liquid_tension(const SpeciesTable &table, const CellState &cell, double temperature);
// (Stage 560) the tension between two liquids that do not mix, N/m, each a cell's liquid (Fowkes: chem/emulsion.hpp)
double tension_between(const SpeciesTable &table, const CellState &a, const CellState &b, double temperature);
// (Stage 100, GAME_SPEC §6, Tubes: a liquid's end pulls) what a liquid's end pulls with along glass, N/m: its surface
// tension times the cosine of its angle of contact with glass (under nought where it does not wet it: mercury); a
// cell's liquid's, the mean of its liquids' by their volumes (no liquid: 0); (Stage 370) nought where the table has no
// capillarity (SolutionDef::capillarity, the knob V3)
double liquid_wetting(const SpeciesTable &table, int32_t liquid, double temperature);
double cell_liquid_wetting(const SpeciesTable &table, const CellState &cell, double temperature);
// What a liquid's and a solute's volume at T is of the table's (at 25 C): rho(25 C) / rho(T), and its derivatives by
// T (1/K, 1/K^2); 1 where the solvent's density is not known.
double expansion(const SpeciesTable &table, double temperature, double *slope = nullptr, double *curve = nullptr);
// A species' molar volume at T, m^3/mol: a liquid's or a solute's the table's times the expansion, a solid's the table's.
// (Stage 108) A liquid's by its own expansion (SpeciesDef::liquid), a solute's by water's.
double molar_volume_at(const SpeciesTable &table, const SpeciesDef &def, double temperature);

// ---- (Stage 108, GAME_SPEC §10) Each liquid's own: liquid 0 is water (the solvent above), each other one of the
// solution model's `liquids` (data/liquids.json). A liquid species with no entry, and every solute, is water's.
// Its density at T at one atmosphere, kg/m^3, and its derivatives by T (as solvent_density's)
double liquid_density_at(const SpeciesTable &table, int32_t liquid, double temperature, double *slope = nullptr, double *curve = nullptr);
// (Stage 582) a liquid's own density at T, kg/m^3, from its row alone (its table not yet made)
double liquid_density(const LiquidDef &liquid, double temperature);
// rho(25 C) / rho(T), and its derivatives (as expansion's); 1 where its density is not known
double expansion(const SpeciesTable &table, int32_t liquid, double temperature, double *slope = nullptr, double *curve = nullptr);
// its viscosity at T, Pa s (as solvent_viscosity's)
double liquid_viscosity(const SpeciesTable &table, int32_t liquid, double temperature);
// its rows at T (as solvent_at's)
SolventPoint liquid_at(const SpeciesTable &table, int32_t liquid, double temperature);
// A cell's liquid at T: its viscosity, Pa s, Grunberg and Nissan's ideal mean over its liquids' mole fractions
// (ln mu = sum x_i ln mu_i; 0 with no liquid); its rows, each column the mean of its liquids' by their volumes (water
// alone: water's, to the bit); and the volume its liquids take, m^3, with what is dissolved in them where `solutes`
double cell_liquid_viscosity(const SpeciesTable &table, const CellState &cell, double temperature);
double liquid_viscosity_of(const SpeciesTable &table, std::span<const SpeciesAmount> amounts, double temperature); // (the same of these amounts)
SolventPoint cell_liquid_at(const SpeciesTable &table, const CellState &cell, double temperature);
double cell_liquid_volume(const SpeciesTable &table, const CellState &cell, double temperature, bool solutes);
// (Stage 427, GAME_SPEC §10, Volumes that mix) a cell's volume of mixing at T, m^3: what its liquids and solutes take
// beyond their own volumes (a solute's at infinite dilution), each liquid group's grown by its own expansion; nought where
// nothing mixes, or the table has none (V4). `solutes` false: its liquids' alone, without what is dissolved in them
double volume_of_mixing(const SpeciesTable &table, const CellState &cell, double temperature, bool solutes = true);
// (Stage 427) a species' partial molar volume in a cell at T, m^3/mol: a liquid's or a solute's own and its share of the
// volume of mixing, grown as its own volume; a solid's the table's; a gas's and a wall's nought
double partial_molar_volume(const SpeciesTable &table, const CellState &cell, SpeciesId species, double temperature);
// (Stages 88, 427) what a pressure `over` the room's adds to a condensed species' chemical potential, J/mol: a liquid's or
// a solute's v(T) (p - k p^2 / 2), v its own volume and `mixing` (its partial molar volume of mixing, m^3/mol at 25 C),
// a solid's v p; a gas's and a wall's nought
double potential_over(const SpeciesTable &table, const SpeciesDef &def, double temperature, double over, double mixing);
// (Stage 428) each species' partial molar volume of mixing in a cell, m^3/mol at 25 C, at its mixture as it stands (what
// the affinity probe holds over an extent; the solver over a solve): all nought where nothing mixes. (Stage 525) Of the
// species `of` alone, the others nought
std::vector<double> mixing_partials(const SpeciesTable &table, const CellState &cell, std::span<const size_t> of);
// (Stage 444, GAME_SPEC §6 "What is dissolved in a field") What a cell's matter drifts by, each species at T, the
// mixture read once: `ln_gamma`, a dissolved species' ln a - ln c, c its mol/m^3 in `volume` (its activity coefficient
// on the concentration's scale: what Fick's drive is short of the potential's), nought where it is absent or not
// dissolved; `partial`, each condensed species' partial molar volume at T, m^3/mol (partial_molar_volume's)
struct DriftTerms {
	std::vector<double> ln_gamma, partial;
};
// (Stage 525) of the species the cell holds, and of those the cells `with` hold (one it is read beside: a species that
// is there and not here has its partial volume here too); of any other, nought
void drift_terms(const SpeciesTable &table, const CellState &cell, double temperature, double volume, DriftTerms &out,
		std::initializer_list<const CellState *> with = {});
// (Stage 444) each species' rest exponent in a cell's liquid in a field `field` m/s^2, 1/m: sigma = (M - v rho) a / RT,
// its buoyant weight a metre down over RT (its rest, c ~ e^(-sigma z) up from a floor); an ion's with the field that holds
// its salt together, sum z c sigma / sum z^2 c (a 1:1 salt's ions each half the salt's); nought for what is not
// dissolved nor liquid, and all nought with no liquid. (Stage 1041) Each over d ln a / d ln c (a salt's ions' mean activity
// as their amounts scale together): the slope of ln c at rest, not of ln a (caesium chloride's at 1.7 g/mL 1.51 times less)
// `over` Pa over its room: its partial volume's rise with it flattens it (Hearst, Ifft and Vinograd's eq. 8). `factors`, where
// given: each species' d ln a / d ln c (1 where it is not read), by which its diffusion is the faster (D d ln a / d ln c).
// `slopes`, where given: the species whose d ln a / d ln c is read (an ion's, where any ion's is); the others' left ideal
// `terms`, where given: the drift terms it read, for its caller's own use. `per_pa`, where given (with `factors`): each
// slope's two parts apart, at no pressure (`factors`) and its rise per pascal over the room (`per_pa`), the slope at P
// their sum factors + P per_pa (the potential is straight in its pressure), unjudged (NaN where the read failed) and
// the exponents left ideal
std::vector<double> rest_exponents(const SpeciesTable &table, const CellState &cell, double temperature, double volume, double field, double over = 0.0,
		std::vector<double> *factors = nullptr, const std::vector<char> *slopes = nullptr, DriftTerms *terms = nullptr, std::vector<double> *per_pa = nullptr);
// (Stage 1041) the field that holds a cell's ions together in a field `field` m/s^2, per metre in F/RT's units: sum z c sigma
// / sum z^2 c of their buoyant exponents (nought with no ions): over a layer h at rest, its sedimentation potential h RT/F
double ions_held(const SpeciesTable &table, const CellState &cell, double temperature, double volume, double field);
// (Stage 444, GAME_SPEC §6 "What is dissolved in a field") Mason and Weaver's closed form (1924): a closed layer of
// height h, uniform when it was last mixed `age` seconds ago, of a species of rest exponent sigma (1/m) and diffusion d
// (m^2/s): its concentration `z` m over the layer's floor, over its mean. Its rest, sigma h e^(-sigma z) / (1 - e^(-sigma h)),
// and the modes that relax to it, e^(-sigma z / 2) A_n e^(-lambda_n t) (k_n cos k_n z - sigma / 2 sin k_n z), k_n = n pi / h,
// lambda_n = d (k_n^2 + sigma^2 / 4), A_n = 2 sigma k_n ((-1)^n e^(sigma h / 2) - 1) / (h (sigma^2 / 4 + k_n^2)^2). Each
// mode's mean is nought, so the profile's mean is 1 at every age. 1 at age nought, or with no diffusion.
double mason_weaver(double sigma, double d, double h, double age, double z);
// The energy, in J, the cell's contents hold at temperature T: open, their enthalpy; sealed (`meta`), E as Thermal has
// it. false where it has none (a species without thermodynamic data, or sealed with no room for its gas).
bool energy_at(const SpeciesTable &table, const CellState &cell, const CellMeta *meta, double temperature, double &joule);

// A cell's liquid's density at a temperature, kg/m^3 (Stage 47: what floats on what in a column, GAME_SPEC §6): the
// mass of its liquid and of what is dissolved in it over their volume, the table's molar volumes (at 25 C) scaled by
// the solvent's own expansion from 25 C (Stage 67: expansion()). false, and `density` left, where it holds no liquid.
bool liquid_density(const SpeciesTable &table, const CellState &cell, double temperature, double &density);

// A dissolved species' diffusion coefficient in the solvent at T, m^2/s
// (GAME_SPEC §7): its particles moving together, sum(nu) / sum(nu / D_i) over
// them (Nernst-Hartley, for a cation and an anion), each D_i measured at 25 C
// and scaled as T / viscosity(T). 0 when it is not dissolved or a particle of
// it has no coefficient: not known. (Stage 65) Each D_i as T / viscosity(T)^p, Walden's rule with the ion's own
// exponent (1, Stokes and Einstein, for a neutral solute).
double diffusion(const SpeciesTable &table, SpeciesId species, double temperature);
// One particle's (the table's solution's `ions`), m^2/s at T; 0 where it has none.
double ion_diffusion(const SpeciesTable &table, size_t ion, double temperature);

// A solution's conductivity (GAME_SPEC §10, Stage 65), S/m, at temperature T: sum c_i lambda_i over its ions, each
// lambda_i Nernst and Einstein's z^2 F^2 D_i / (R T) lowered by Debye, Hückel and Onsager's relaxation and
// electrophoresis over 1 + B a sqrt(I) (Robinson and Stokes), c_i per m^3 of the liquid and I its ionic strength in
// mol/L; hydrogen and hydroxide ions at their exact balance with water, as the pH reads them. `limit`, if given:
// Kohlrausch's, sum c_i lambda0_i, what no atmosphere lowers. false, and both left, where the cell holds no liquid or
// the table no conductivity (no dielectric constant or no ions' size).
bool conductivity(const SpeciesTable &table, const CellState &cell, double temperature, double &kappa, double *limit = nullptr);
// (Stage 161) The same of amounts in real numbers, a species of the table each: a cell's speciation (the solve's
// answer, Simulation::speciation), where a species of a few quanta is no whole number of them.
bool conductivity(const SpeciesTable &table, std::span<const double> quanta, double temperature, double &kappa, double *limit = nullptr);
// (Stage 110) Each ion's share of it, S/m: `terms[j]` is particle j's c_j lambda_j (none for a neutral one), so the
// conductivity is their sum in order, the same to the bit, and an ion's transport number its term over that sum
// (GAME_SPEC §10). false as conductivity's.
bool ion_terms(const SpeciesTable &table, const CellState &cell, double temperature, PerParticle<double> &terms, double *limit = nullptr,
		PerParticle<double> *limiting = nullptr);
// The solvent's dielectric constant at T (Stage 65), read between the table's rows, held beyond its ends; 0: none.
double solvent_dielectric(const SpeciesTable &table, double temperature);
// (Stage 341) Pitzer's Debye-Hückel slope A_phi at T as the excess takes it (GAME_SPEC §10): the table's a_phi at
// 25 °C, its slope and curve there (Archer and Wang's table) carried by warm's u(T) and v(T)
double debye_huckel_slope(const SpeciesTable &table, double temperature);
// (Stage 341, GAME_SPEC §10) A cell's solution's excess in T at 25 °C: Lambda = sum_i n_i d ln gamma_i / dT, mol/K, and
// Kappa = sum_i n_i d2 ln gamma_i / dT2, mol/K^2, over its particles and its solvent; its excess enthalpy at T is
// -R T0^2 Lambda - (2 R T0 Lambda + R T0^2 Kappa) (T - T0). 0 and 0 with no solution.
struct ExcessLayers {
	double lambda = 0.0, kappa = 0.0;
};
ExcessLayers excess_layers(const SpeciesTable &table, const CellState &cell);
// Debye, Hückel and Onsager's constants for a 1:1 electrolyte at T (Stage 65): B1 (relaxation, (L/mol)^1/2), B2
// (electrophoresis, S m^2/mol (L/mol)^1/2) and B (the ions' size term, 1/m (L/mol)^1/2); false without a dielectric
// constant or a viscosity.
bool onsager_constants(const SpeciesTable &table, double temperature, double &b1, double &b2, double &b);
// (Stage 57) a cell's liquid's density from its liquid's own mass and volume, kg/m^3 (0 with no liquid); the power its
// stirring dissipates for each kg of its liquid and what is dissolved in it, W/kg
double liquid_density(const SpeciesTable &table, const CellState &cell);
double dissipation_per_kg(const SpeciesTable &table, const CellState &cell, double watts);
// How fast a gas diffuses through the room's air at 1 atm (GAME_SPEC §6, Stage 50), m^2/s: its coefficient at
// 298.15 K times (T / 298.15)^n. 0 for a species that is not a gas, or has none.
double gas_diffusion(const SpeciesTable &table, SpeciesId species, double temperature);
// (Stage 1042, GAME_SPEC §6 A real gas) a gas's second virial coefficient at `kelvin`, m^3/mol (0: an ideal gas): its
// fugacity coefficient at a pressure p, ln phi = B p / (R T) (the Lewis rule: each gas of a mixture as if alone at it)
inline constexpr double VIRIAL_KELVIN_LEAST = 250.0, VIRIAL_KELVIN_MOST = 2000.0; // (Stage 1042) where B(T) is read
double second_virial(const SpeciesDef &def, double kelvin);
// (Stage 1042) a gas's residual at the standard pressure, of B(T) = sum a (T / 100 K)^b (m^3/mol) taken as a constant
// heat capacity: H = P (B - T B') and S = -P B' at at_k, and its heat capacity the one whose Gibbs energy meets P B at the
// range's top, VIRIAL_KELVIN_MOST (not -P T B'' at at_k, the tangent's: run on to a flame's 2100 K it took steam's residual
// to -4.4 kJ/mol of Gibbs energy and +4.4 kJ/mol of enthalpy, where steam is all but ideal); anchored at T0
struct RealGas {
	double h0 = 0.0, cp = 0.0, s0 = 0.0; // J/mol, J/(mol K), J/(mol K)
};
// (Stage 1042) a gas's residual Gibbs energy alone at the standard pressure, J/mol (nought: an ideal gas)
double real_gibbs_of(const SpeciesDef &def, double kelvin);
RealGas real_gas_of(const std::array<double, MAX_VIRIAL> &a, const std::array<double, MAX_VIRIAL> &b, double at_k);
// (Stage 441, GAME_SPEC §11 "Deposits") How a wall's face passes a vapour at `temperature` (its film's) against one that
// diffuses at DEPOSIT_DIFFUSION, the one Edge::deposit is set for: (D / DEPOSIT_DIFFUSION)^(2/3), Chilton and Colburn's
// analogy, h_m as D^(2/3) at one h. Each vapour goes at its own: steam in the air does not hurry iodine. 0: no D
inline constexpr double DEPOSIT_DIFFUSION = 1e-5; // m^2/s
double deposit_share(const SpeciesTable &table, SpeciesId vapour, double temperature);
// (Stage 425, GAME_SPEC §11 "Deposits") a sublimation's (one solid to one gas, each once: Kinetics::walls) gas fraction
// at which it stands at `temperature` and `pressure` (Pa) over its solid: its saturation, the affinity's nought as a cell
// of that meta (its pressure over the room's, a sealed cell's) has it; 0 where the table has no thermo for it
double saturation_fraction(const SpeciesTable &table, std::span<const Term> terms, double temperature, double pressure, const CellMeta *meta = nullptr);

// true when the cell holds a dissolved species and no liquid to hold it: not a
// state a solution can be in (GAME_SPEC §9).
bool dry_solute(const SpeciesTable &table, const CellState &cell);

// The most a change can advance (forward) or retreat (!forward) before a
// species it consumes runs out, in quanta of extent.
int64_t feasible_extent(const CellState &cell, std::span<const Term> terms, bool forward);

// A reaction's affinity along its own extent, in one cell at fixed enthalpy:
// what the affinity would be after `extent` quanta of it (negative: backwards).
// The step and the invariants both ask this, with the same arithmetic.
// (Stage 1053, T-CORE) What AffinityProbe::at works out of a cell's solution at no extent (its excess at 25 C, then at
// the cell's temperature), kept for the next probe of the same cell to read again where all it reads is the same to the
// bit: the same particles listed and their amounts, the same liquids, the same temperature, the same table. The rated
// reactions of one cell read one solution: five iron(II) oxidations worked it out ten times a step (Chem's profile of
// Stage 890). Owned by whoever asks (Simulation, a cell each); cleared where the table changes.
class ExcessRest {
public:
	ExcessRest();
	// a copy keeps nothing (its owner's copy works its own out again)
	ExcessRest(const ExcessRest &) : ExcessRest() {}
	ExcessRest &operator=(const ExcessRest &other) {
		if (this != &other) {
			clear();
		}
		return *this;
	}
	ExcessRest(ExcessRest &&) noexcept;
	ExcessRest &operator=(ExcessRest &&) noexcept;
	~ExcessRest();
	void clear();
	// how many probes read a kept one, and how many worked one out (for a profile)
	uint64_t hits = 0, misses = 0;

private:
	friend class AffinityProbe;
	struct Entry;
	std::vector<std::unique_ptr<Entry>> entries_;
	size_t next_ = 0;
};

class AffinityProbe {
public:
	// At fixed energy: an open cell's enthalpy; a sealed cell's E, at its
	// volume, its gas's pressure following what the extent makes and frees.
	AffinityProbe(const SpeciesTable &table, const CellState &cell, std::span<const Term> terms, const CellMeta *meta = nullptr);
	// the same, given the cell's thermal state (as thermal_state() gives it)
	AffinityProbe(const SpeciesTable &table, const CellState &cell, std::span<const Term> terms, const Thermal &thermal, const CellMeta *meta = nullptr);
	// (Stage 75) the same, the cell's mixtures given (cell_mixtures: kept by its matter revision)
	AffinityProbe(const SpeciesTable &table, const CellState &cell, std::span<const Term> terms, const Thermal &thermal, const CellMeta *meta, const CellMixtures &mixtures,
			ExcessRest *rest = nullptr);
	// false when the cell has no temperature or a species named has no thermodynamic data
	bool defined() const { return defined_; }
	// the cell's temperature before any of the reaction, K
	double temperature() const { return temperature_; }
	// The affinity, J/mol, after `extent` quanta (see affinity() for its
	// infinities). false when the cell would then have no positive temperature.
	bool at(double extent, double &a) const;

private:
	struct Part {
		double nu = 0.0;
		double quanta = 0.0; // of the species, before
		const SpeciesDef *def = nullptr;
		double hf = 0.0, cp = 0.0, s0 = 0.0;
		double mixing = 0.0; // (Stage 427) its partial molar volume of mixing in a sealed or pressed cell, m^3/mol at 25 C
	};
	std::array<Part, MAX_TERMS> parts_{};
	size_t count_ = 0;
	bool defined_ = false;
	double temperature_ = 0.0; // before
	double capacity_ = 0.0; // J/K, before
	double capacity_step_ = 0.0; // J/K per quantum of extent
	double excess_ = 0.0, excess_capacity_ = 0.0; // (Stage 341) the cell's excess enthalpy and heat capacity, before
	double formation_step_ = 0.0; // J per quantum of extent
	// the cell's mixtures before, and what a quantum of extent adds to each
	double gas_ = 0.0, gas_step_ = 0.0; // quanta of gas
	// (Stage 1042) the gases' residual sums, n_j^2 times each term (h0, cp, s0), at an extent x: before + 2 x by_step +
	// x^2 by_step2 (each gas's n_j + nu_j x squared)
	std::array<double, 3> real_{}, real_step_{}, real_step2_{};
	double liquid_ = 0.0, liquid_step_ = 0.0; // quanta of liquid
	double solvent_ = 0.0, solvent_step_ = 0.0; // (Stage 99) of the liquids that dissolve: the solvent
	// (Stage 81: only the table's own particles are set and read, as a Mix's: a probe is built tens of millions of times a
	// play, and filling all of each cost a fifth of a step)
	PerParticle<double> particles_{ unset }, particles_step_{ unset }; // quanta of each particle dissolved
	// (Stage 64) the particles it has or the reaction touches, ascending, and the solution's pairs among them: at() reads
	// these alone (more pairs than fit: every pair)
	PerParticle<ParticleIndex> ions_{ unset };
	size_t ion_count_ = 0;
	std::array<uint16_t, 64> pairs_{};
	size_t pair_count_ = 0;
	bool all_pairs_ = false;
	const SpeciesTable *table_ = nullptr; // its solution model
	ExcessRest *rest_ = nullptr; // (Stage 1053) its cell's solution at no extent, kept
	// sealed (Stage 28; Stage 67, its solids and liquids growing with temperature): its energy (J), its sum of n_i Hf_i
	// (J) and of n_i Cp_i (J/K), its gas (mol), its volume, and its solids' and its liquids' (at 25 C) volumes (m^3);
	// what a quantum of extent adds to the last two
	bool sealed_ = false;
	// (Stage 88) a sealed vessel's layer, at its vessel's pressure over the room's: its enthalpy there stands
	bool pressed_ = false;
	double over_ = 0.0, cushion_ = 0.0, pressure_ = P_ATMOSPHERE; // its pressure as it was sized, its cushion, its pressure now
	double room_ = P_ATMOSPHERE; // (Stage 101) its room's pressure
	double head_ = 0.0; // (Stage 428) a layer's head over it, Pa
	double energy_ = 0.0, formation_ = 0.0, cp_ = 0.0, gas_mol_ = 0.0, volume_ = 0.0, fixed_ = 0.0;
	double fixed_step_ = 0.0;
	Expanding expanding_, expanding_step_; // (Stage 108: each liquid's own)
	// (Stage 108) its liquid species, the cell's and the reaction's, their quanta and what a quantum of extent adds: NRTL
	// among them at each extent, where there are two or more
	int liquid_kinds_ = 0;
	std::array<int32_t, LIQUID_KINDS> liquid_species_{};
	std::array<double, LIQUID_KINDS> liquid_amount_{}, liquid_amount_step_{};
};

// The activity of a species in the cell (GAME_SPEC §4.6). A gas: its partial
// pressure over the standard pressure, y_i * P / P°, y_i its fraction of the
// cell's gas, P the cell's pressure (one atmosphere, or a sealed cell's). A solid: 1. A dissolved species: the product
// over its particles of (m_j gamma_j)^nu_j, m_j the particle's molality (mol
// per 55.51 mol of the cell's liquid: per kg of water) and gamma_j its
// activity coefficient (GAME_SPEC §10). A liquid: the solvent, ln a = ln x_i -
// phi (dissolved particles) / (liquid), which is 1 when nothing is dissolved
// in it. 0 for a gas or a solute that is absent.
double activity(const SpeciesTable &table, const CellState &cell, SpeciesId species, const CellMeta *meta = nullptr);

// (Stage 321, GAME_SPEC §10, Mixed electrolytes) the integral J(x) of the unsymmetrical mixing of ions of one sign and
// x J'(x) (Pitzer 1991, Appendix B: Harvie's Chebyshev fit), x = 6 z_i z_j A_phi sqrt(I)
void unsymmetrical_mixing(double x, double &j, double &x_derivative);
// (Stage 387) J, x J', x^2 J'' and x^3 J''' at x: `kept`, by the table the excess reads them from (within 1e-13 of
// the series over x e^-10 to e^6, the series past it); or by the series itself
std::array<double, 4> unsymmetrical_mixing_layers(double x, bool kept);

// Water's ionisation constant at temperature T (GAME_SPEC §9, Stage 43): Kw = a(H+) a(OH-) / a(H2O), from the
// table's ionisation at 25 C and its heat capacity held constant. 0 for a table without it.
double water_ionisation(const SpeciesTable &table, double temperature);

// The cell's pH at temperature T (GAME_SPEC §9, Stages 43 and 63): -log10 a(H+). Hydrogen and hydroxide ions are
// species (Stage 63), at their fast equilibria with water, the bisulfate and copper's hydrolysis; their difference,
// m_H - m_OH, is what the ionisation of water leaves unchanged, so the free ions solve
// (m_H + x)(m_OH + x) gamma_H gamma_OH = Kw a(H2O) from it exactly, below a quantum of either as well. Each particle's
// activity coefficient is Pitzer's (§10).
// false, and `ph` left, where the cell holds no liquid or its table no ionisation of water, or where what is left
// over of the acid or the base is more than PH_MOST_EXCESS mol/kg, past the activity model's range (Stage 44).
inline constexpr double PH_MOST_EXCESS = 6.0;
bool ph(const SpeciesTable &table, const CellState &cell, double temperature, double &ph);
bool ph(const SpeciesTable &table, std::span<const double> quanta, double temperature, double &ph); // (Stage 161: of a speciation)

// The solution's ionic strength, I = 1/2 sum m_j z_j^2 over its particles, mol/kg (0 with no liquid).
double ionic_strength(const SpeciesTable &table, const CellState &cell);
double ionic_strength(const SpeciesTable &table, const CellMixtures &mixtures);
// (Stage 63) The activity model's range: Pitzer's fits hold to about 6 mol/kg of a salt; past an ionic strength of
// MOST_IONIC_STRENGTH (a 2:2 salt at 5 mol/kg, a 1:1 at 20) the game cannot say how a solution's ions share
// themselves, and a fast equilibrium among dissolved species alone (every species dissolved, or the solvent: water's
// ionisation, the bisulfate, copper's hydrolysis) stands as it was (`stands`). A solution boiled nearly dry keeps the
// traces its ions held, and what crystallizes out of it still does (its solid is not among the dissolved).
inline constexpr double MOST_IONIC_STRENGTH = 20.0;
bool among_dissolved(const SpeciesTable &table, std::span<const Term> terms);
bool stands(const SpeciesTable &table, const CellState &cell, std::span<const Term> terms);
bool stands(const SpeciesTable &table, const CellMixtures &mixtures, std::span<const Term> terms);
// (Stage 85) The most of `most` quanta of extent a reaction may take in its direction before its cell's solution passes
// the activity model's range: no fast equilibrium carries a solution past it (water boiled off a drop of limewater left
// its ions with a quantum of water, where Pitzer's sums diverge, ln gamma near -3.5e5, and the film's entropy was no
// function of its state: diluted again, the world's entropy fell). Along an extent the ionic strength is
// K (A + B x) / (L + D x), so the bound is exact. A solution past the range already is left to `stands`: `most`.
int64_t within_range(const SpeciesTable &table, const CellMixtures &mixtures, std::span<const Term> terms, bool forward, int64_t most);
// (Stage 130) whether a reaction, that way, takes its solution toward the range's edge (its ions' z^2 grow faster than
// its liquid, for the bound): a rated one stands where it would carry a solution already past the range further
bool strengthens(const SpeciesTable &table, std::span<const Term> terms, bool forward);
// (Stage 563) the liquid a quantum of a reaction's extent leaves over at the range's edge, quanta: what the ions it takes needed
// there, with the liquid it makes itself
double liquid_freed(const SpeciesTable &table, std::span<const Term> terms);

// (Stage 87, GAME_SPEC §7) A solution law's activity factor, as its ln: prod_j gamma_j^n_j over its ordered species,
// over gamma of the activated complex (a particle of their charge, sum_j n_j z_j, with Debye and Hückel's part of the
// activity model alone): Brønsted and Bjerrum's primary salt effect. 0 with no liquid or nothing dissolved.
double rate_activity(const SpeciesTable &table, const CellState &cell, const Kinetics &kinetics, double kelvin); // (Stage 341: at the liquid's temperature)

// A dissolved species' molality: its amount per 55.51 mol of the cell's
// liquid (per kg of water). 0 when the cell has no liquid.
double molality(const SpeciesTable &table, const CellState &cell, SpeciesId species);

// The enthalpy, in quanta, that these amounts carry at temperature T: what a
// transfer of matter takes with it (GAME_SPEC §6). (Stage 341) With their own solution's excess: a part of a
// solution taken in proportion carries its share, and each side keeps its temperature.
Energy enthalpy_carried(const SpeciesTable &table, std::span<const SpeciesAmount> amounts, double temperature);
// (Stage 341, GAME_SPEC §10) The same, taken from a giver: each species with its partial molar excess enthalpy in the
// giver's solution at T. A part in proportion carries what the parcel form does (Euler's sum); a solute moving alone
// carries its own, so a heat of dilution shows where it is diluted, not where it left.
Energy enthalpy_carried(const SpeciesTable &table, const CellState &giver, std::span<const SpeciesAmount> amounts, double temperature);

// (Stage 88, GAME_SPEC §6, Liquids that give) What a pressure `over` the room's adds to the enthalpy these amounts
// carry at T, in J: what crosses carries its enthalpy at the giver's state. A solid's v_i p, a liquid's or a solute's
// v_i (p - k p^2 / 2) - T (v_i' (p - k p^2 / 2) - v_i k' p^2 / 2) (its potential's, less T times its slope), a gas's
// nothing. At the room's pressure, nought.
double enthalpy_over(const SpeciesTable &table, std::span<const SpeciesAmount> amounts, double temperature, double over);

// (Stage 88, GAME_SPEC §6, Liquids that give) A sealed vessel's cell brought to a pressure, as the vessel is sized:
// holding `energy` J (E = U + P_atm V) in `volume` m^3, it takes at `pressure` the volume V' with the work of getting
// there, -(pressure - P_atm) (V' - volume), in it: the temperature that holds its enthalpy at that pressure,
// energy + (pressure - P_atm) volume. Not defined without thermodynamic data or volumes, or at no pressure.
struct AtPressure {
	bool defined = false;
	double temperature = 0.0, volume = 0.0, gas = 0.0; // K, m^3, and its gas's share of that volume
};
// (Stage 101: `room`, its world's room pressure, what the energy and the data are reckoned from)
AtPressure at_pressure(const SpeciesTable &table, const CellState &cell, double energy, double volume, double pressure, double room = P_ATMOSPHERE);
// (Stage 89, GAME_SPEC §6, Flow between vessels) What a state at a pressure is made from, each sum linear in the
// amounts: a cell's content, or a share of it (what crosses a conduit). A wall's material is in its heat capacity and
// takes no room.
struct Content {
	bool known = true; // false: a species of it has no thermodynamic data, or no volume
	double formation = 0.0, capacity = 0.0; // J at T0, J/K
	double gas = 0.0; // mol
	double fixed = 0.0; // m^3 at the table's state: its solids'
	Expanding expanding; // and its liquids' and solutes'
	Content &add(const Content &other, double share = 1.0) {
		known = known && other.known;
		formation += share * other.formation;
		capacity += share * other.capacity;
		gas += share * other.gas;
		fixed += share * other.fixed;
		expanding.by.grow(other.expanding.by.size()); // (Stage 575)
		expanding.by.each([&](size_t k) {
			expanding.by[k] += share * other.expanding.by[k];
		});
		return *this;
	}
};
Content content_of(const SpeciesTable &table, const CellState &cell);
Content content_of(const SpeciesTable &table, std::span<const SpeciesAmount> amounts);
// A content at a temperature and a pressure: its enthalpy, J (what it carries crossing at that state: the table's and
// what the pressure adds, `enthalpy_over`), and the volume it takes, m^3.
struct Held {
	double enthalpy = 0.0, volume = 0.0;
};
Held held_at(const SpeciesTable &table, const Content &content, double temperature, double pressure, double room = P_ATMOSPHERE);
// The temperature at which a content holds `enthalpy` J at a pressure, and the volume it takes there (`guess`: where to
// begin, K; 0: from its heat capacity). Not defined without data, with nothing in it, or at no pressure.
AtPressure at_pressure(const SpeciesTable &table, const Content &content, double enthalpy, double pressure, double guess = 0.0, double room = P_ATMOSPHERE);
// (Stage 88) The volume these amounts take at a temperature and a pressure, m^3: a solid's the table's, a liquid's or
// a solute's grown with the temperature and squeezed by the pressure, a gas's n R T / P. What moves between a sealed
// vessel's cells takes it with it.
double volume_at(const SpeciesTable &table, std::span<const SpeciesAmount> amounts, double temperature, double pressure, double room = P_ATMOSPHERE);
// (Stage 88) A sealed vessel's layer as it stands against its cushion (CellMeta::cushion): its temperature, its
// pressure, the volume it takes, and the work it has done on its vessel since the vessel was last sized (J, over the
// room's: what the vessel's sizing books between it and the top).
struct LayerNow {
	bool defined = false;
	double temperature = 0.0, pressure = 0.0, volume = 0.0, work = 0.0;
};
LayerNow layer_now(const SpeciesTable &table, const CellState &cell, const CellMeta &meta);

// The entropy, in J/K, of the cell at temperature T > 0:
// sum of n_i (S0_i + Cp_i ln(T / T0) - R ln a_i), a_i the activity above (the
// mixing terms of its gas and of its solution).
double entropy(const SpeciesTable &table, const CellState &cell, double temperature, const CellMeta *meta = nullptr);
// (Stage 1384) What a cell's energy holds over its enthalpy at `temperature`, J, summed in two doubles: the heat its
// temperature's own rounding left out. thermal_state takes its temperature from the energy less its formation enthalpy;
// of 5000 mol of water that is 1.43e9 J, a rounding unit of it 2.4e-7 J, which the checks of entropy would read as 8e-10
// J/K made or lost. 0 for a cell whose pressure its energy holds too (sealed, a layer) and for one without thermodynamic data
double heat_unread(const SpeciesTable &table, const CellState &cell, double temperature, const CellMeta *meta = nullptr);

// The affinity of a change in the cell at temperature T, in J per mole of
// extent: A = -sum of nu_i mu_i, with mu_i = h_i(T) - T s_i(T, a_i). Positive
// when the change is spontaneous as written, zero at equilibrium, negative
// when its reverse is spontaneous. +infinity when a gas or a solute it makes
// is absent, -infinity when one it consumes is absent, 0 when both. `defined`
// is false when a species it names has no thermodynamic data, or is dissolved
// in a cell with no liquid.
double affinity(const SpeciesTable &table, const CellState &cell, std::span<const Term> terms, double temperature, bool &defined, const CellMeta *meta = nullptr);
// (Stage 75) several reactions' affinities in one cell at one temperature, each the value affinity() gives it: the
// cell's mixtures and the solution's excess worked out once for them all
void affinities(const SpeciesTable &table, const CellState &cell, std::span<const std::span<const Term>> reactions, double temperature, const CellMeta *meta, std::span<double> a,
		std::span<bool> defined);

} // namespace chem
