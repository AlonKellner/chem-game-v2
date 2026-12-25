#pragma once

#include "chem/sized.hpp"

#include <array>
#include <cstdint>
#include <initializer_list>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

// Species and reactions (GAME_SPEC §4.1, §4.3). A species is a (formula, phase)
// pair with its element counts and charge. A Reaction value is balanced in
// every element and in charge: an unbalanced one cannot be constructed.
namespace chem {

// The elements a table may hold. A fixed bound keeps element vectors plain
// arrays; raise it when the game needs more (Stage 64: 32, for the salts to come).
inline constexpr int MAX_ELEMENTS = 32;
// The species one reaction may name.
inline constexpr int MAX_TERMS = 8;

enum class Phase : uint8_t { Solid = 0, Liquid = 1, Gas = 2, Aqueous = 3 };

// A set of phases: what an edge lets through (chem/world.hpp).
using PhaseMask = uint8_t;
constexpr PhaseMask phase_bit(Phase p) {
	return static_cast<PhaseMask>(1u << static_cast<unsigned>(p));
}
inline constexpr PhaseMask PHASES_NONE = 0; // heat only
inline constexpr PhaseMask PHASES_GAS = phase_bit(Phase::Gas);
inline constexpr PhaseMask PHASES_LIQUID = static_cast<PhaseMask>(phase_bit(Phase::Liquid) | phase_bit(Phase::Aqueous));
inline constexpr PhaseMask PHASES_ALL = 0x0f;

using Atoms = std::array<int32_t, MAX_ELEMENTS>;

struct ElementDef {
	std::string_view symbol;
	int64_t mass_ug_per_mol = 0; // micrograms per mole: 1.008 g/mol is 1'008'000
};

// The particles in solution (GAME_SPEC §4.6, §10): the ions of a table's
// dissolved species, and a neutral particle for each dissolved species that
// names none.
inline constexpr int MAX_IONS = 3; // per species
// (Stage 575) a table's particles held in place in what is kept of a cell's solution: a table with more is given as many
// as it has (`PerParticle`). Stage 64: 16 until the weak acids and the indicators; Stage 81: 64 until the complexes, EDTA
// and its indicator; Stage 575: no most
inline constexpr size_t PARTICLES_IN_PLACE = 128;
template <class T>
using PerParticle = Sized<T, PARTICLES_IN_PLACE>;
// a particle's index where it is kept small (Stage 575: 16 bits, where 8 held 128)
using ParticleIndex = uint16_t;

struct IonCount {
	int32_t ion = -1;
	int32_t count = 0;
};

// (Stage 64) one master species of a dissolved species' basis, and how many of it (negative: given up, as OH-
// gives up a hydrogen ion)
inline constexpr int MAX_BASIS = 4; // per species
// (Stage 780) a gas's own viscosity: the rows it may have
inline constexpr int MAX_GAS_VISCOSITY = 12; // per species
inline constexpr int MAX_EMITTANCE = 4; // (Stage 1356) a solid's emittance rows, per species
struct BasisCount {
	int32_t species = -1;
	int32_t count = 0;
};

// (Stage 605, GAME_SPEC §6 "Drops", Soap) An ion that gathers where water meets an oil, a surfactant
// (data/solutions.json's `surfactants`); none where `cmc` is nought
struct Surfactant {
	double cmc = 0.0; // its critical micelle concentration in water alone at 25 C, mol/m^3: past it the rest gather in micelles
	double salting = 0.0; // Corrin and Harkins': log CMC falls by this for every decade its counter-ions rise
	double cmc_curve = 0.0; // its CMC's rise a kelvin squared either side of 25 C, a share of it
	double excess = 0.0; // what a square metre of the boundary holds of it at its most, mol/m^2
	double adsorbs = 0.0; // Szyszkowski's constant on the ions' mean concentration, m^3/mol
	double charged = 0.0; // the share of it at the boundary that keeps its charge (from a drop's zeta potential)
};

struct IonDef {
	std::string_view name; // "SO4-2"; a neutral particle: its species' id
	int32_t charge = 0;
	double diffusion = 0.0; // its diffusion coefficient in water at 25 C, m^2/s; 0: not known (GAME_SPEC §7)
	// (Stage 65) Walden's rule with an exponent of its own: D goes as T / viscosity^walden from 25 C (1: Stokes and
	// Einstein; H+'s protons hop, Grotthuss, and follow the viscosity less)
	double walden = 1.0;
	// (Stage 130) its Born radius, m: what its charge's field holds in a solvent of another dielectric constant than
	// water's (its radius in water, data/solutions.json's `born`); 0: the table's default
	double born_radius = 0.0;
	Surfactant soap{}; // (Stage 605)
};

// The solvent's dielectric constant at one temperature (Stage 65, GAME_SPEC §10: what sets the ions' atmosphere in
// a solution's conductivity).
struct DielectricPoint {
	double kelvin = 0.0;
	double epsilon = 0.0;
};

// The solvent's viscosity at one temperature (GAME_SPEC §7): what scales the
// ions' diffusion away from 25 C.
struct ViscosityPoint {
	double kelvin = 0.0;
	double pascal_seconds = 0.0;
};

// (Stage 1356) A solid's total hemispherical emittance at one temperature: what it radiates of a black body's.
struct EmittancePoint {
	double kelvin = 0.0;
	double e = 0.0;
};

// The solvent's properties at one temperature (Stage 47: saturated liquid water, by the IAPWS releases since
// Stage 675): its
// density (kg/m^3), heat capacity (J/kg K), conductivity (W/m K), thermal diffusivity and kinematic viscosity
// (m^2/s), Prandtl number and thermal expansion (1/K).
struct SolventPoint {
	double kelvin = 0.0;
	double rho = 0.0, cp = 0.0, k = 0.0, alpha = 0.0, nu = 0.0, pr = 0.0, beta = 0.0;
};

// Pitzer's parameters of one cation and one anion (GAME_SPEC §10).
// (Stage 341, GAME_SPEC §10) a parameter's change with temperature from its 25 °C value, as PHREEQC's pitzer.dat
// writes it: A1 (1/T - 1/Tr) + A2 ln(T/Tr) + A3 (T - Tr) + A4 (T^2 - Tr^2) + A5 (1/T^2 - 1/Tr^2), Tr 298.15 K; a slope
// alone is A3. All nought: none
using Tempered = std::array<double, 5>;
// (Stage 341) its change at T
double tempered_change(const Tempered &t, double kelvin);
// (Stage 341, GAME_SPEC §10, The excess with temperature) T's two functions every change of the excess is taken in,
// about 25 °C: u = T0^2 (1/T - 1/T0) + 2 T0 ln(T/T0) and v = T0^3 (1/T - 1/T0) + T0^2 ln(T/T0), each nought at 25 °C,
// u' 1 and u'' 0 there, v' 0 and v'' 1. A change c_u u + c_v v of ln gamma is one whose heat is straight in T
// (Gibbs-Helmholtz): what keeps a cell's temperature a closed form of its energy.
double warm_u(double kelvin);
double warm_v(double kelvin);
// (Stage 341) a change's coefficients (c_u, c_v): least squares over the liquid's range, 0 to 100 °C (WARM_FROM,
// WARM_TO), at the points given; a Tempered change at every 5 °C of it. Its slope at 25 °C is c_u, its curve c_v
using Warm = std::array<double, 2>;
inline constexpr double WARM_FROM = 273.15, WARM_TO = 373.15;
Warm warm_fit(const std::vector<std::pair<double, double>> &kelvin_change);
Warm warm_fit(const Tempered &t);

struct PairDef {
	int32_t cation = -1, anion = -1; // ions
	double beta0 = 0.0, beta1 = 0.0, beta2 = 0.0, c_phi = 0.0;
	double alpha1 = 2.0, alpha2 = 12.0;
	Tempered t_beta0{}, t_beta1{}, t_beta2{}, t_c_phi{}; // (Stage 341)
	Warm w_beta0{}, w_beta1{}, w_beta2{}, w_c_phi{}; // (Stage 341) their fits (warm_fit), when the table is made
	bool held = false; // (Stage 563) its fit, short of its salt's saturation, is taken at the edge past it, as psi's is
};

// (Stage 427, GAME_SPEC §10, Volumes that mix) Pitzer's volume terms of one cation and one anion: the pressure's
// derivatives of their beta0, beta1, beta2 and C (C = C^phi / (2 sqrt|z_c z_a|), as the excess's), kg/mol/Pa, at 25 C,
// with their own exponents (Krumgalz, Pogorelsky and Pitzer 1996's form). Apart from the activities' pairs: the ideal
// solution (S1) and ideal mixing volumes (V4) are knobs of their own
struct VolumePairDef {
	int32_t cation = -1, anion = -1; // ions
	double beta0 = 0.0, beta1 = 0.0, beta2 = 0.0, c = 0.0;
	double alpha1 = 2.0, alpha2 = 12.0;
};

// (Stage 321, GAME_SPEC §10, Mixed electrolytes) theta: two ions of one sign; psi: those two and one of the other sign
struct ThetaDef {
	int32_t a = -1, b = -1; // ions
	double theta = 0.0;
	Tempered t{}; // (Stage 341)
	Warm w{}; // (Stage 341) its fit (warm_fit), when the table is made
};
// (Stage 850, GAME_SPEC §10, A neutral solute) Pitzer's terms of a neutral solute with itself at 25 C: G_ex / (w RT) gains
// lambda m^2 + mu m^3 (m its molality), so ln gamma 2 lambda m + 3 mu m^2 and phi - 1 lambda m + 2 mu m^2 (its own alone)
struct NeutralDef {
	int32_t particle = -1; // a particle of no charge
	double lambda = 0.0, mu = 0.0; // kg/mol, kg^2/mol^2
};
struct PsiDef {
	int32_t a = -1, b = -1, c = -1; // a and b of one sign, c of the other
	double psi = 0.0;
	Tempered t{}; // (Stage 341)
	Warm w{}; // (Stage 341) its fit (warm_fit), when the table is made
};

// (Stage 108) The liquids a table knows apart from water (GAME_SPEC §10, Each liquid's own): water is liquid 0 (its
// density, compressibility, viscosity and rows are the solution model's own); a liquid with no entry, and every solute,
// is water's. (Stage 575) LIQUIDS_IN_PLACE of them, water included, are held in place in what is kept by liquid; a table
// with more is given as many as it has (`PerLiquid`). As many kinds of liquid in one cell are told apart in its
// mixture; more mix with them ideally.
inline constexpr int LIQUIDS_IN_PLACE = 12;
template <class T>
using PerLiquid = Sized<T, LIQUIDS_IN_PLACE>;
// (Stage 108) the kinds of liquid one cell's mixture tells apart (NRTL's, the strata's): more mix with them ideally
inline constexpr int LIQUID_KINDS = 8;
struct LiquidDef {
	int32_t species = -1; // the liquid species' index
	// its density at 1 atm in Kell's form, (n0 + n1 t + ... + n5 t^5) / (1 + b t) kg/m^3, t in C, from `low` to `high` C,
	// beyond them its value and slope at the end
	std::array<double, 6> density{};
	double density_b = 0.0, density_low = 0.0, density_high = 0.0;
	std::vector<ViscosityPoint> viscosity; // by rising temperature
	std::vector<SolventPoint> solvent; // its rows for convection and conduction, by rising temperature
	// (Stage 99) its isothermal compressibility at 1 atm in Kell's form, 1/Pa, as the solvent's (SolutionDef); all zero:
	// it gives as water does
	std::array<double, 6> compressibility{};
	double compressibility_b = 0.0, compressibility_low = 0.0, compressibility_high = 0.0;
	// (Stage 99) its surface tension against its vapour, N/m: sum of a_i (1 - T / tc)^n_i (Mulero, Cachadina and Parra
	// 2012's form), nought past tc; tc 0: water's (chem/conduit.hpp)
	double tension_tc = 0.0;
	std::array<double, 3> tension_a{}, tension_n{};
	// (Stage 560) the dispersion part of it, N/m (Fowkes: GAME_SPEC §6 "Drops"); nought: all of it, an oil's
	double dispersion = 0.0;
	// (Stage 100, GAME_SPEC §6, Tubes: a liquid's end pulls) the cosine of its angle of contact with glass (1: it wets
	// it, as water does clean glass; mercury's 133.5 degrees: -0.688)
	double contact_cos = 1.0;
	// (Stage 99) false: it holds nothing dissolved (mercury, an oil): molality is per the liquids that do
	bool dissolves = true;
	// (Stage 130) its static dielectric constant at 20 C; 0: none known (it is left out of a mixture's)
	double dielectric = 0.0;
};
// (Stage 108) Two liquids' NRTL parameters (GAME_SPEC §10): ln gamma of each in the other from tau_ab, tau_ba and alpha,
// held at every temperature (G^E / RT a function of composition alone: the excess is entropic). `splits`: the pair
// separates into two liquids where it meets (water and cyclohexane): until layers of liquids hold it, a cell holding
// both mixes them ideally (GAME_SPEC §10, Open).
struct LiquidPairDef {
	int32_t a = -1, b = -1; // species indices
	double tau_ab = 0.0, tau_ba = 0.0, alpha = 0.3;
	bool splits = false;
	// (Stage 130) the pair's measured dielectric constant at 20 C against a's mole fraction among the two, by rising
	// fraction (0 to 1); empty: none (a mixture's is its liquids' mole-fraction mean)
	std::vector<std::pair<double, double>> dielectric{};
};
// (Stage 427, GAME_SPEC §10, Volumes that mix) Two liquids' excess volume: V^E = n x_a x_b sum_k A_k (x_a - x_b)^k
// (Redlich and Kister), x over the cell's liquids (solutes not counted), m^3/mol, at 25 C. Apart from the NRTL pairs: the
// ideal liquids (S2) and ideal mixing volumes (V4) are knobs of their own
struct LiquidVolumeDef {
	int32_t a = -1, b = -1; // species indices
	std::array<double, 8> coefficients{};
};

// The electrolyte model of a table (GAME_SPEC §10): the Debye-Hückel term and
// the pairs, at 25 C, used at every temperature.
struct SolutionDef;
// (Stage 341) Every change with temperature the model holds fitted to (u, v) (warm_fit): A_phi's from its table by
// temperature, as a share of the table's own at 25 C, and each pair's, theta's and psi's; when a table is made
void warm_terms(SolutionDef &model);

struct SolutionDef {
	double a_phi = 0.392;
	double b = 1.2;
	std::vector<IonDef> ions;
	std::vector<PairDef> pairs;
	std::vector<ViscosityPoint> viscosity; // the solvent's, by rising temperature; empty: diffusion is not scaled
	// water's own ionisation, H2O(l) -> H+(aq) + OH-(aq), at 25 C (GAME_SPEC §9, Stage 43): its enthalpy and
	// Gibbs energy (J/mol) and its change of heat capacity (J/mol/K, held at every temperature); Kw follows.
	// ionisation_g 0: none, and no pH
	double ionisation_h = 0.0, ionisation_g = 0.0, ionisation_cp = 0.0;
	std::vector<SolventPoint> solvent; // by rising temperature; empty: none known (no column's buoyancy, Stage 47)
	// the solvent's density at 1 atm (Stage 67, Kell's form): (n0 + n1 t + ... + n5 t^5) / (1 + b t) kg/m^3, t in C,
	// from `low` to `high` C, beyond them its value and slope at the end; all zero: none known (nothing expands)
	std::array<double, 6> density{};
	double density_b = 0.0, density_low = 0.0, density_high = 0.0;
	// (Stage 65) the solvent's dielectric constant by rising temperature, and the ions' size in a solution's
	// conductivity (m): empty or 0, no conductivity
	std::vector<DielectricPoint> dielectric;
	double ion_size = 0.0;
	// (Stage 79) a gas's viscosity (air's, at 1 atm) by rising temperature: what a tube's flow of gas goes as (GAME_SPEC
	// §6, Pistons); empty: none known
	std::vector<ViscosityPoint> gas_viscosity;
	// (Stage 88) the solvent's isothermal compressibility at 1 atm (Kell's form): (a0 + a1 t + ... + a5 t^5) / (1 + b t)
	// 1/Pa, t in C, from `low` to `high` C, beyond them its value and slope at the end; all zero: none known (a sealed
	// cell's liquids do not give: GAME_SPEC §6, Liquids that give)
	std::array<double, 6> compressibility{};
	double compressibility_b = 0.0, compressibility_low = 0.0, compressibility_high = 0.0;
	// (Stage 108) the liquids after water (data/liquids.json), liquid 1 the first; and the pairs of liquids that mix
	// otherwise than ideally (NRTL)
	std::vector<LiquidDef> liquids;
	std::vector<LiquidPairDef> liquid_pairs;
	// (Stage 130, GAME_SPEC §10, Salts in mixed solvents) water's static dielectric constant at 20 C (a mixture's
	// against it: the Born term and Debye-Hückel's A in a solvent of other liquids); 0: none (salts are as in water)
	double water_dielectric = 0.0;
	double water_dispersion = 0.0; // (Stage 560) the dispersion part of water's tension, N/m
	// (Stage 321, GAME_SPEC §10, Mixed electrolytes) Pitzer's mixing terms at 25 C: theta of two ions of one sign, psi
	// of two of one sign and one of the other; and the unsymmetrical mixing of ions of one sign and unlike charges
	// (E-theta, from the Debye-Hückel constant alone)
	std::vector<ThetaDef> thetas{};
	std::vector<PsiDef> psis{};
	bool unsymmetrical = true;
	// (Stage 850) each neutral solute's terms with itself (none: it mixes ideally, gamma 1)
	std::vector<NeutralDef> neutrals{};
	// (Stage 341) A_phi by temperature (Archer and Wang's table: kelvin, A_phi), and its change's fit (warm_fit) as a
	// share of a_phi, (kg/mol)^1/2 per K and per K^2: worked out when a table is made (SpeciesTable::make); none: nought
	std::vector<std::pair<double, double>> a_phi_by_temperature{};
	double a_phi_slope = 0.0, a_phi_curve = 0.0;
	// (Stage 370, GAME_SPEC §10 "Ideal volumes") false: no pull at a liquid's end along glass (chem/thermo.hpp,
	// liquid_wetting): no capillary rise, no depression of mercury; its tension is its own still
	bool capillarity = true;
	// (Stage 427, GAME_SPEC §10, Volumes that mix) the volume of mixing: Debye and Hückel's limiting slope A_V, m^3
	// kg^1/2 mol^-3/2 at 25 C (0: none), Pitzer's volume terms of the ions' pairs, and the liquids' excess volumes
	double a_v = 0.0;
	std::vector<VolumePairDef> volume_pairs{};
	std::vector<LiquidVolumeDef> liquid_volumes{};
};

// (Stage 880) Where a salt's dissolving was held to measurements: from and to, C (none: both 0), and up to what molality of
// one ion of the solution (a species, an acid's hydrogen ion: -1 none). Nothing in the kernel reads it: the lab says where a
// vessel goes past it, and refuses nothing
struct TestedRange {
	double least_c = 0.0, most_c = 0.0;
	int32_t ion = -1;
	double most_molal = 0.0;
	constexpr bool any() const { return most_c > least_c || ion >= 0; }
};

struct SpeciesDef {
	std::string_view id; // "water"
	std::string_view formula; // "H2O"
	Phase phase = Phase::Solid;
	int32_t charge = 0;
	Atoms atoms{}; // count of each of the table's elements
	// Thermodynamic data at 298.15 K and 1 bar (GAME_SPEC §4.1), present only
	// once verified (docs/DATA_SOURCES.md). Without it the species cannot be
	// in a cell that has a temperature.
	bool has_thermo = false;
	double hf = 0.0; // standard enthalpy of formation, J/mol
	double cp = 0.0; // molar heat capacity, J/mol/K (constant)
	double s0 = 0.0; // standard entropy, J/mol/K
	// A vessel's own material (glass, rubber): it holds heat, takes no room
	// inside the vessel, never moves along an edge and never reacts.
	bool wall = false;
	// The volume of a mole of a condensed species, m^3 (derived from its
	// density by the build); 0 when unknown. A condensed species without it
	// cannot be in a rigid cell. A dissolved species: its apparent molar
	// volume (GAME_SPEC §10); without it, it takes no room.
	double molar_volume = 0.0;
	// A dissolved species: the particles it is made of in solution (GAME_SPEC
	// §4.6), each an index into the table's solution ions with its count; a
	// count of 0 ends the list. One with none is a neutral particle of its own
	// (the table gives it one).
	std::array<IonCount, MAX_IONS> ions{};
	// A solid: the diameter of its grains as they come out of a solution by a
	// fast equilibrium (a precipitate, GAME_SPEC §9, Stage 44), m; 0: one lump
	double grain = 0.0;
	// A gas: how fast it diffuses through the room's air, m^2/s at 298.15 K and 1 atm, the exponent of its
	// temperature and (Stage 129) a reciprocal temperature's term, K (D = D298 (T / 298.15)^n exp(-B (1/T - 1/298.15)):
	// NIST TN 2279's form, ln D = A - B / T + n ln T; GAME_SPEC §6, Stage 50: an open vessel's gas exchanged at its
	// mouth); 0: it does not diffuse
	double air_diffusion = 0.0, air_exponent = 0.0, air_inverse_t = 0.0;
	// A wall's or a solid's thermal conductivity, W/m K (GAME_SPEC §6, Stage 53: a vessel's glass as rings that
	// conduct along it; a powder's grains in a bed on a floor); 0: none given
	double conductivity = 0.0;
	// (Stage 63) a dissolved formula unit whose ions are species of their own: no reaction names it, and an amount of
	// it (a bench's, an old save's) is taken as its ions
	bool retired = false;
	// (Stage 64) A dissolved species as its masters (GAME_SPEC §4.6): each a species index with its count, H+'s
	// among them, water making up the rest (HCO3-: CO3 2- 1, H+ 1; NH3: NH4+ 1, H+ -1); a count of 0 ends the list.
	// None: a master of its own (H+, Na+, CO3 2-, acetate). A retired unit's is its ions'. What `formula_units`
	// reads matter by.
	std::array<BasisCount, MAX_BASIS> basis{};
	// (Stage 780, GAME_SPEC §6) a gas: its own viscosity by rising temperature (Pa s at a dilute gas's pressure), read
	// between rows in ln mu against ln T and on along its ends' slopes; rows end at the first of kelvin 0; none: air's
	// (chem/thermo.hpp, gas_viscosity_of)
	std::array<ViscosityPoint, MAX_GAS_VISCOSITY> viscosity{};
	// (Stage 1356, GAME_SPEC §7) A solid's total hemispherical emittance, by its temperature: what a reacting surface
	// radiates away beside what the gas conducts from it. Over a lump it carries far more than conduction does, so a
	// surface's temperature is not had without it. Rising temperature, read between rows and held flat past their ends;
	// rows end at the first of kelvin 0, and none at all means none known -- such a surface radiates nothing, which
	// leaves it hotter than it is (said in the TDD, not hidden)
	std::array<EmittancePoint, MAX_EMITTANCE> emittance{};
	// (Stage 880) a salt: where its dissolving was held to measurements
	TestedRange tested{};
	// (Stage 1165, GAME_SPEC §13.24) its formation enthalpy rests on an estimate the build made (chemdata's `estimated`):
	// a heat read from it is not known
	bool hf_estimated = false;
	// (Stage 108) a liquid: which of the table's liquids it is (0: water's, or none of its own); a solute: 0 (it grows
	// with water). Set by the table from its solution model, never entered.
	int32_t liquid = 0;
	// (Stage 99) a liquid: whether it holds what is dissolved (its LiquidDef's; water and a liquid with no entry do).
	// Set by the table, never entered.
	bool dissolves = true;
	// (Stage 130) a liquid that dissolves: its molar mass over water's 18.015 g/mol, what a mole of it counts in a
	// solution's solvent (molality per kg of the liquids, not per mole: ethanol's 2.557); water's exactly 1. Set by the
	// table, never entered.
	double solvent_weight = 1.0;
};

struct SpeciesId {
	int32_t index = -1;
	constexpr bool operator==(const SpeciesId &) const = default;
};

// One species of a reaction with its stoichiometric number: negative for a
// reactant, positive for a product.
struct Term {
	SpeciesId species;
	int32_t nu = 0;
};

// How a reaction runs on its own. Equilibrium (GAME_SPEC §8): it is fast
// against the step, so each step takes it to its equilibrium in every cell
// (boiling, condensation). FirstOrder (GAME_SPEC §7):
//
//   rate = prefactor * e^(-activation / RT) * n_in * affinity factor   [mol/s of `in`]
//
// where `in` is one of the reactants. The affinity factor (chem/sim.hpp) is in
// [-1, 1], zero at equilibrium, and has the sign of the reaction's affinity, so
// the reaction stops at its equilibrium and runs backwards past it.
//
// Surface (GAME_SPEC §7, §9): the reaction happens at the surface of one of
// its solids, `in`, a reactant (it dissolves) or a product (it grows):
//
//   at the surface:  prefactor * e^(-activation / RT) * area * m_driver^driver_order * affinity factor
//   by transport:    area * (Sh D / d) * (C - C_eq) / nu   (Sh = 2 * mixing)
//   rate: the two in series, 1 / rate = 1 / surface + 1 / transport   [mol/s]
//
// The area is that of the solid's particles, equal spheres:
// (36 pi)^(1/3) N^(1/3) (n v)^(2/3), d their diameter. `driver`, if any, is a dissolved reactant
// whose molality (its concentration, not its activity) the surface rate goes with; it is what transport
// brings, or else the reaction's dissolved species (chem/sim.hpp). Where `in` is a product, new
// particles form in a supersaturated solution, nucleation * (kg of solvent) *
// (S - 1)^nucleation_order per second, S = e^(A/RT); each begins as one quantum. Where the
// cell is stirred, its crystals breed (Stage 66, secondary nucleation): secondary * (the
// stirring's W per kg of liquid) * (kg of the crystals) * (S - 1)^secondary_order new particles
// per second, fragments of one quantum each.
//
// Solution (Stage 87, GAME_SPEC §7): a reaction among dissolved species, its rate in their molalities to their orders,
//
//   rate = prefactor * e^(-activation / RT) * prod_j m_j^order_j * affinity factor   [mol/s per kg of solvent]
//
// over `orders`, which may name any dissolved species: a reactant, a product, or one in none of its terms, a catalyst
// (it changes the rate and never the equilibrium, which is the reaction's own). `in` is its first reactant with an
// order, in which a step is exact (the others held over it).
//
// Gas (Stage 108, GAME_SPEC §7): a reaction among a cell's gases, Westbrook and Dryer's global form,
//
//   rate = prefactor * e^(-activation / RT) * prod_j C_j^order_j * V * affinity factor   [mol/s]
//
// over `orders` (gases), C_j each one's concentration in mol/cm^3 and V the cell's gas volume in cm^3 (the prefactor in
// their cm, mol and s); exact in `in`, its first ordered reactant, as Solution is.
struct RateOrder {
	SpeciesId species;
	double order = 0.0;
};
inline constexpr int32_t MAX_ORDERS = 4;
struct Kinetics {
	enum class Law : uint8_t { None, FirstOrder, Equilibrium, Surface, Solution, Gas, Autocatalytic, Scale };
	Law law = Law::None;
	SpeciesId in;
	double prefactor = 0.0; // FirstOrder: 1/s. Surface: mol/m^2/s
	double activation = 0.0; // J/mol
	SpeciesId driver; // Surface: a dissolved reactant, or none
	double nucleation = 0.0; // Surface: 1/kg/s
	double nucleation_order = 0.0;
	double driver_order = 1.0; // Surface: the surface rate goes with m_driver to this power
	// Surface (Stage 57): its solid dissolves into its solution at transport's pace, its surface's step a thousand
	// times its growth's (a crystal gives up its ions; only its growth builds a lattice)
	bool dissolves_by_transport = false;
	double secondary = 0.0; // Surface (Stage 66): 1/s per (W/kg) per kg of the crystals
	double secondary_order = 0.0;
	// Surface (Stage 71): the primary nucleation's barrier, the classical form: where it is given, nucleation *
	// (kg of solvent) * e^(-B / ln^2 S) a second in place of the power law (ice's supercooling)
	double nucleation_barrier = 0.0;
	// Solution (Stage 87): the species its rate goes with, each to its order
	std::array<RateOrder, MAX_ORDERS> orders{};
	int32_t order_count = 0;
	// Surface (Stage 425, GAME_SPEC §11 "Deposits"): one solid to one gas, each once (a sublimation): its gas deposits as
	// its solid on any wall colder than the gas's saturation over it, and a wall's deposit sublimes back into a gas under
	// it (Simulation::deposit_on_walls; the lab sets each wall's coefficient, World::set_deposit)
	bool walls = false;
	// Autocatalytic (Stage 914): dx/dt = k (nuclei_share + x)(1 - x), x the share of `in` already become `driver`, the solid it makes
	double nuclei_share = 0.0;
	// FirstOrder (Stage 911): a solid catalyst, its `driver`: k goes with the driver's share of the moles of the solids that
	// react, to `driver_order`, up to `catalyst_full`, past which more does no more; with none of it nothing goes
	double catalyst_full = 0.0;
	// FirstOrder (Stage 1037): k goes with `in`'s own share of the moles of the reaction's solids too, to this power (1: second
	// order in a melt that keeps its moles, chlorate disproportionating); 0: not at all
	double share_order = 0.0;
	// Scale (Stage 1168): `in`, a metal, under a coat of `driver`, its oxide: the depth of metal turned, squared, grows by
	// k t (prefactor m^2/s), through a skin of `film` metres of metal turned before it was heated
	double film = 0.0;
	// Surface (Stage 1294): a crystal's growth goes with its surface's factor (1 - e^(-A/RT)) to this power, as a measured
	// growth law G = k (S - 1)^g does (1: as before); its dissolving stays first order
	double growth_order = 1.0;
};

constexpr Kinetics first_order(SpeciesId in, double prefactor, double activation) {
	return Kinetics{ Kinetics::Law::FirstOrder, in, prefactor, activation, SpeciesId{}, 0.0, 0.0 };
}
constexpr Kinetics equilibrium() {
	return Kinetics{ Kinetics::Law::Equilibrium, SpeciesId{}, 0.0, 0.0, SpeciesId{}, 0.0, 0.0 };
}
constexpr Kinetics surface(SpeciesId in, double prefactor, double activation, SpeciesId driver = {}, double nucleation = 0.0, double nucleation_order = 0.0,
		double driver_order = 1.0) {
	return Kinetics{ Kinetics::Law::Surface, in, prefactor, activation, driver, nucleation, nucleation_order, driver_order };
}

constexpr Kinetics solution(SpeciesId in, double prefactor, double activation, std::initializer_list<RateOrder> orders) {
	Kinetics k{ Kinetics::Law::Solution, in, prefactor, activation, SpeciesId{}, 0.0, 0.0 };
	for (const RateOrder &o : orders) {
		if (k.order_count < MAX_ORDERS) {
			k.orders[static_cast<size_t>(k.order_count++)] = o;
		}
	}
	return k;
}

struct ReactionDef {
	std::string_view id;
	std::array<Term, MAX_TERMS> terms{};
	int32_t term_count = 0;
	Kinetics kinetics{};
};

// Sum of nu * atoms over the terms is zero for every element, and the sum of
// nu * charge is zero. constexpr: the build's tables are checked by the
// compiler (static_assert in the generated tables).
constexpr bool balanced(std::span<const SpeciesDef> species, std::span<const Term> terms) {
	std::array<int64_t, MAX_ELEMENTS> sum{};
	int64_t charge = 0;
	for (const Term &t : terms) {
		if (t.species.index < 0 || static_cast<size_t>(t.species.index) >= species.size()) {
			return false;
		}
		const SpeciesDef &s = species[static_cast<size_t>(t.species.index)];
		for (size_t e = 0; e < sum.size(); ++e) {
			sum[e] += static_cast<int64_t>(t.nu) * s.atoms[e];
		}
		charge += static_cast<int64_t>(t.nu) * s.charge;
	}
	for (const int64_t v : sum) {
		if (v != 0) {
			return false;
		}
	}
	return charge == 0;
}

// (Stage 110, GAME_SPEC §9 "Cells and circuits") a half-reaction written as its reduction with `electrons`
// electrons: balanced in every element, and its species' charge, products less reactants, is -electrons (the
// electrons it takes in, which come through the metal)
constexpr bool balanced_half(std::span<const SpeciesDef> species, std::span<const Term> terms, int32_t electrons) {
	std::array<int64_t, MAX_ELEMENTS> sum{};
	int64_t charge = 0;
	for (const Term &t : terms) {
		if (t.species.index < 0 || static_cast<size_t>(t.species.index) >= species.size()) {
			return false;
		}
		const SpeciesDef &s = species[static_cast<size_t>(t.species.index)];
		for (size_t e = 0; e < sum.size(); ++e) {
			sum[e] += static_cast<int64_t>(t.nu) * s.atoms[e];
		}
		charge += static_cast<int64_t>(t.nu) * s.charge;
	}
	for (const int64_t v : sum) {
		if (v != 0) {
			return false;
		}
	}
	return electrons > 0 && charge == -static_cast<int64_t>(electrons);
}

constexpr bool all_balanced(std::span<const SpeciesDef> species, std::span<const ReactionDef> reactions) {
	for (const ReactionDef &r : reactions) {
		if (r.term_count <= 0 || r.term_count > MAX_TERMS) {
			return false;
		}
		if (!balanced(species, std::span<const Term>(r.terms.data(), static_cast<size_t>(r.term_count)))) {
			return false;
		}
	}
	return true;
}

// The elements and species of a world. Immutable once made. The string views
// of its definitions must outlive it (the build's tables are static).
// (Stage 362, GAME_SPEC §10, §13.19 "Model knobs") the parts of the solution model an ideal one leaves out, each its
// model knob off: the electrolyte's (S1), the liquids' (S2), Born's (S3)
// (Stage 413, V2) what an incompressible liquid keeps of its compressibility: a thousandth (IdealParts::compressibility,
// which holds every density at its 25 C value too: an incompressible liquid is one of constant density)
inline constexpr double IDEAL_COMPRESSIBILITY = 1e-3;

struct IdealParts {
	bool electrolyte = false, liquids = false, born = false;
	// (Stage 370, GAME_SPEC §10 "Ideal volumes") V1: every liquid at its 25 C density; V2: none gives under pressure;
	// V3: no pull at a liquid's end
	bool expansion = false, compressibility = false, capillarity = false;
	// (Stage 427, GAME_SPEC §10 "Volumes that mix") V4: every liquid and solute at its own volume (a solute's at infinite
	// dilution): no volume of mixing
	bool mixing = false;
	bool any() const { return electrolyte || liquids || born || expansion || compressibility || capillarity || mixing; }
	// one bit a part, in this order (a lab's store of the variants it made)
	int bits() const {
		return (electrolyte ? 1 : 0) | (liquids ? 2 : 0) | (born ? 4 : 0) | (expansion ? 8 : 0) | (compressibility ? 16 : 0) | (capillarity ? 32 : 0) | (mixing ? 64 : 0);
	}
};

namespace optics {
class Media; // chem/optics.hpp
}
class Electrodes;

class SpeciesTable {
public:
	// Refuses (nullopt, the reason in *why): no or too many elements, a repeated
	// symbol or id, a non-positive atomic mass, a negative atom count, a count
	// for an element the table does not have, a species with no atoms, a molar
	// mass of 2^30 ug/mol (about 1074 g/mol) or more, thermodynamic data that
	// is not finite, a charged species that is not dissolved (Stage 63), a molar volume that is negative (but an
	// ion's, by H+'s convention) or not finite; a retired species (Stage 63) that names no ions.
	// The solution model (GAME_SPEC §10) is refused when: an ion is named
	// twice or has no name; a species names ions without being dissolved, an
	// ion out of range or a count that is not positive, or ions whose charges
	// do not sum to its own; a pair is not one cation and one anion, or a
	// parameter is not finite, or an alpha or b not positive; an ion's diffusion coefficient is negative
	// or not finite; the solvent's viscosity is not positive at rising temperatures. A dissolved species that names no ions is
	// given a neutral particle of its own.
	static std::optional<SpeciesTable> make(std::vector<ElementDef> elements, std::vector<SpeciesDef> species, std::string *why = nullptr,
			SolutionDef solution = {});

	int element_count() const { return static_cast<int>(elements_.size()); }
	int species_count() const { return static_cast<int>(species_.size()); }
	const ElementDef &element(int e) const { return elements_[static_cast<size_t>(e)]; }
	const SpeciesDef &species(SpeciesId s) const { return species_[static_cast<size_t>(s.index)]; }
	std::span<const SpeciesDef> all_species() const { return species_; }
	// derived from the element counts, never entered
	int64_t molar_mass_ug(SpeciesId s) const { return molar_mass_[static_cast<size_t>(s.index)]; }
	bool has(SpeciesId s) const { return s.index >= 0 && s.index < species_count(); }
	// the species with this id, or an invalid id
	SpeciesId find(std::string_view id) const;
	// (Stage 63) what an amount of a species is as species: a retired formula unit's ions, each as the ion species that
	// is that particle alone, with its count (copper_sulfate_aq: Cu+2 1, SO4-2 1); any other species, itself, once
	std::vector<std::pair<SpeciesId, int32_t>> as_species(SpeciesId s) const;
	// the particles in solution and their interactions (GAME_SPEC §10)
	const SolutionDef &solution() const { return solution_; }
	int particle_count() const { return static_cast<int>(solution_.ions.size()); }
	// (Stage 362, GAME_SPEC §10 "Ideal solutions") this table with an ideal solution's parts: the electrolyte's (gamma 1,
	// the solvent's activity Raoult's: no Debye-Hückel term, no pairs, no mixing of like ions), the liquids' (every pair
	// mixes ideally, none splits), Born's (salts in a solvent of other liquids as in water). Every species, ion and number
	// else as this one's: what a world holds of one it holds of the other, index for index. Each part's parameters are
	// held at 25 C at every temperature, so neither table carries a heat of mixing the other lacks: a state's energy
	// means the same temperature in both (FEATURE_KNOBS §3). (Stage 370, "Ideal volumes") and the volumes' parts: every
	// liquid at its 25 C density at every temperature (its row a constant: nothing expands), none giving under pressure
	// (Stage 413: every compressibility row a thousandth, IDEAL_COMPRESSIBILITY, its density held at 25 C's as by
	// `expansion`: C_v = C_p - T V alpha^2 / kappa stays positive only so), no pull at a liquid's end (`capillarity` false). These do enter a sealed or
	// pressed cell's energy: there one state means another temperature in each (the lab warns of it)
	SpeciesTable idealised(IdealParts parts) const;
	// (Stage 525) the dissolved species that is one particle of the solution's alone (SolutionDef::ions' place): the first
	// such of the table; none (an index under nought) where every one that has it has others with it
	SpeciesId species_of_particle(int32_t particle) const {
		return particle >= 0 && static_cast<size_t>(particle) < of_particle_.size() ? of_particle_[static_cast<size_t>(particle)] : SpeciesId{};
	}
	// (Stage 525) the liquid a gas is the vapour of: the table's first of the same atoms with thermodynamic data and a
	// volume; none where it has none
	SpeciesId liquid_of(SpeciesId gas) const { return has(gas) ? liquid_of_[static_cast<size_t>(gas.index)] : SpeciesId{}; }
	// (Stage 721) a gas's dissolved form, of its atoms (ammonia's ammonia_aq); none: -1
	SpeciesId dissolved_of(SpeciesId gas) const { return has(gas) ? dissolved_of_[static_cast<size_t>(gas.index)] : SpeciesId{}; }
	// (Stage 383) which table this is: a number of its own, drawn when it is made and again for each copy (a copy may be
	// changed after, as idealised() changes one's model): what a memo of a function of the table and amounts is keyed by
	uint64_t serial() const { return serial_.value; }
	// (Stage 478, GAME_SPEC §4.1 "A table set") What goes with a table, found by it: what its species do to light
	// (chem/optics.hpp), and its electrodes' materials with the couples that run on them (below). Each is given once the
	// table is made (the build's: by builtin_species(); a set read in play: by its loader) and shared by its copies (a
	// variant table sees and conducts as the table it was made from). One given none has no medium (every species
	// Kind::None, an index of ones) and no material.
	const optics::Media &media() const;
	const Electrodes &electrodes() const;
	void attach(std::shared_ptr<const optics::Media> media) { media_ = std::move(media); }
	void attach(std::shared_ptr<const Electrodes> electrodes) { electrodes_ = std::move(electrodes); }

private:
	SpeciesTable() = default;
	std::vector<ElementDef> elements_;
	std::vector<SpeciesDef> species_;
	std::vector<int64_t> molar_mass_;
	SolutionDef solution_;
	std::vector<SpeciesId> of_particle_; // (Stage 525)
	std::vector<int32_t> by_id_; // (Stage 525) the species in the order of their ids, what find() looks in
	std::vector<SpeciesId> liquid_of_; // (Stage 525) by species
	std::vector<SpeciesId> dissolved_of_; // (Stage 721) by species
	// (Stage 478) the table's own copy of every name its rows view (an element's symbol, a species' id and formula, an
	// ion's name): make() takes them in, so the texts a table was made from need not outlive it; shared by its copies
	std::shared_ptr<const std::string> names_;
	std::shared_ptr<const optics::Media> media_;
	std::shared_ptr<const Electrodes> electrodes_;
	// (Stage 383) a number no other table has had: new with each table, copied or moved
	struct Serial {
		uint64_t value = next();
		Serial() = default;
		Serial(const Serial &) : value(next()) {}
		Serial(Serial &&) noexcept : value(next()) {}
		Serial &operator=(const Serial &) {
			value = next();
			return *this;
		}
		Serial &operator=(Serial &&) noexcept {
			value = next();
			return *this;
		}
		static uint64_t next();
	};
	Serial serial_;
};

// (Stage 575) how many of each a table counts, which what is kept of a cell's mixtures holds: its particles in solution,
// its liquid groups (water's, and each liquid of its own)
inline size_t particle_count(const SpeciesTable &table) {
	return table.solution().ions.size();
}
inline size_t liquid_groups(const SpeciesTable &table) {
	return table.solution().liquids.size() + 1;
}

// What the game says of a built-in reaction (data/reactions.json "notice",
// GAME_SPEC §13.4): the level of the notice when it starts in an item (0
// detail, 1 event, 2 warning, 3 danger), and what it says then. Text for the
// player, not physics: one per reaction, in builtin_reactions()'s order.
struct ReactionNote {
	std::string_view id;
	int level = 0;
	std::string_view says;
	std::string_view explain; // why it happens (GAME_SPEC §13.6, "explain")
};

// (Stage 478, GAME_SPEC §4.1 "A table set") The texts that go with a reaction of a set read in play: what the game says
// of it (`note`, viewing this object's own texts) and how a student writes it (Stage 63: in formula units; empty: by
// its own terms). Text for a reader, never physics. Made whole and never copied; a reaction holds it by texts().
struct ReactionTexts {
	ReactionTexts(std::string_view id, int level, std::string_view says, std::string_view explain, std::vector<Term> written_)
			: written(std::move(written_)), id_(id), says_(says), explain_(explain), note{ id_, level, says_, explain_ } {}
	ReactionTexts(const ReactionTexts &) = delete;
	ReactionTexts &operator=(const ReactionTexts &) = delete;
	std::vector<Term> written;

private:
	std::string id_, says_, explain_;

public:
	ReactionNote note;
};

// A balanced reaction over one species table. There is no other kind: make()
// refuses an unbalanced one, so `transform` (chem/world.hpp) cannot create or
// destroy an atom or a charge.
class Reaction {
public:
	// Refuses (nullopt, the reason in *why): no terms or more than MAX_TERMS, an
	// unknown or repeated species, a zero stoichiometric number, no reactant or
	// no product, an element or the charge out of balance, a wall species;
	// kinetics that are malformed: a first-order `in` that is not a reactant; a
	// surface `in` that is not one of its solids with a molar volume; a driver
	// that is not a dissolved reactant; a number that is negative or not finite.
	static std::optional<Reaction> make(const SpeciesTable &table, std::string_view id, std::span<const Term> terms, std::string *why = nullptr,
			Kinetics kinetics = {});

	std::string_view id() const { return id_; }
	std::span<const Term> terms() const { return std::span<const Term>(terms_.data(), static_cast<size_t>(term_count_)); }
	const SpeciesTable *table() const { return table_; }
	const Kinetics &kinetics() const { return kinetics_; }
	// the stoichiometric number of a species (0 when the reaction does not name it)
	int32_t nu(SpeciesId s) const;
	// (Stage 478) its texts, where it has its own (a set read in play gives each of its reactions them; one with none is
	// said and written by the built-in texts of its id, lab/tables.hpp): shared by its copies, and given to one made
	// again of it (a variant table's, a law's)
	const std::shared_ptr<const ReactionTexts> &texts() const { return texts_; }
	void attach(std::shared_ptr<const ReactionTexts> texts) { texts_ = std::move(texts); }

private:
	Reaction() = default;
	Kinetics kinetics_{};
	const SpeciesTable *table_ = nullptr;
	std::string id_;
	std::shared_ptr<const ReactionTexts> texts_;
	std::array<Term, MAX_TERMS> terms_{};
	int32_t term_count_ = 0;
};

// (Stage 110, GAME_SPEC §9 "Cells and circuits") A couple at an electrode, written as its reduction: Ox + n e- -> Red.
// Its solids are the metal's side (the electrode's cell), the rest the liquid's it touches. make() refuses one that
// does not balance in its elements, or whose charge is not its electrons' (an electron is not a species: its charge
// goes through the metal), or that has no solid, or a gas or a liquid of its own (Stage 139's gases come later).
class HalfReaction {
public:
	static std::optional<HalfReaction> make(const SpeciesTable &table, std::string_view id, std::span<const Term> terms, int32_t electrons,
			std::string *why = nullptr);

	std::string_view id() const { return id_; }
	std::span<const Term> terms() const { return std::span<const Term>(terms_.data(), static_cast<size_t>(term_count_)); }
	int32_t electrons() const { return electrons_; }
	// whether a term is the metal's side (a solid) or the liquid's (Stage 478: kept from the table it was made over,
	// which it does not point to: a table's electrodes go with its copies)
	bool on_metal(const Term &t) const {
		for (int32_t k = 0; k < term_count_; ++k) {
			if (terms_[static_cast<size_t>(k)].species == t.species) {
				return solid_[static_cast<size_t>(k)];
			}
		}
		return false;
	}

private:
	HalfReaction() = default;
	std::string id_;
	std::array<Term, MAX_TERMS> terms_{};
	std::array<bool, MAX_TERMS> solid_{};
	int32_t term_count_ = 0;
	int32_t electrons_ = 0;
};

// (Stage 110; here since Stage 478) One path of a couple's exchange (data/electrodes.json; Stage 139): its exchange
// current density `i0` (A/m^2) at its source's molality of the ion that reacts (`molal`, mol/kg), scaled to another by
// (m / molal)^order (i0 = n F k c^(1 - alpha_c): order 1 - alpha_c); and by another species it goes with,
// (m_with / with_molal)^with_order (none: `with` invalid; copper's in acid, first order in H+)
struct CouplePath {
	double i0 = 0.0, molal = 1.0, order = 0.5;
	SpeciesId with;
	double with_molal = 1.0, with_order = 0.0;
};
// A couple's kinetics on an electrode's material: its exchange current the sum of its paths' (Stage 139: each measured
// in its own solution); its cathodic and anodic transfer coefficients
struct CoupleKinetics {
	int32_t half = -1; // its table's Electrodes::halves()'
	double alpha_c = 0.5, alpha_a = 0.5;
	std::span<const CouplePath> paths;
};
// an electrode's material: the solid it is made of and the couples that run on it
struct ElectrodeMaterial {
	std::string_view id;
	SpeciesId metal;
	std::span<const CoupleKinetics> couples;
};
// the natural convection at a vertical electrode (Wilke, Eisenberg and Tobias): Sh = a (Sc Gr)^power over its height
struct ConvectionLaw {
	double a = 0.0, power = 0.0;
};

// (Stage 478, GAME_SPEC §9 "Cells and circuits", §4.1 "A table set") A table's electrodes: the couples (each a
// half-reaction over the table), the materials an electrode is made of with the couples that run on each, and the
// convection at one. One object, made whole and never copied (its materials view its own rows): a table holds it by
// SpeciesTable::electrodes(), and a world's electrode names a material by its place in materials().
class Electrodes {
public:
	struct Couple {
		int32_t half = -1;
		double alpha_c = 0.5, alpha_a = 0.5;
		std::vector<CouplePath> paths;
	};
	struct Material {
		std::string id;
		SpeciesId metal;
		std::vector<Couple> couples;
	};
	Electrodes() = default;
	Electrodes(std::vector<HalfReaction> halves, std::vector<Material> materials, ConvectionLaw convection);
	Electrodes(const Electrodes &) = delete;
	Electrodes &operator=(const Electrodes &) = delete;

	std::span<const HalfReaction> halves() const { return halves_; }
	std::span<const ElectrodeMaterial> materials() const { return materials_; }
	const ConvectionLaw &convection() const { return convection_; }
	int32_t material_of(std::string_view id) const; // -1: none

private:
	std::vector<HalfReaction> halves_;
	std::vector<Material> rows_;
	std::vector<std::vector<CoupleKinetics>> couples_;
	std::vector<ElectrodeMaterial> materials_;
	ConvectionLaw convection_{};
};

// (Stage 63) How many of a retired formula unit some dissolved matter makes (each species' moles): by the balance
// of each master (Stage 64: each dissolved species' basis; Cu2+, SO4 2-, Na+, acetate, CO3 2-, and H+ for the
// protons). A species holds its masters by its basis (HSO4-: a sulfate and a hydrogen ion; OH- and CuOH+ minus a
// hydrogen ion). The unit is the fewest over the masters of its own basis by their counts: a master it holds by
// the held amount, hydrogen ions it gives up by the hydrogen ions missing (an acid in a base holds none, a base in
// an acid none); never below nought. 0 for a species that is not retired.
double formula_units(const SpeciesTable &table, std::span<const std::pair<SpeciesId, double>> dissolved, SpeciesId unit);

// A formula as it is written for a reader (Stage 63): an ion's charge after it, its size before its sign and
// one left unwritten, a space where the formula ends in a count ("Cu+2" is Cu2+, "SO4-2" SO4 2-, "H+1" H+); any
// other formula as it is.
inline std::string written(std::string_view formula) {
	size_t at = formula.size();
	while (at > 0 && formula[at - 1] >= '0' && formula[at - 1] <= '9') {
		--at;
	}
	if (at == 0 || at == formula.size() || (formula[at - 1] != '+' && formula[at - 1] != '-') || at < 2) {
		return std::string(formula);
	}
	const std::string_view base = formula.substr(0, at - 1), size = formula.substr(at);
	const char sign = formula[at - 1];
	if (size == "1") {
		return std::string(base) + sign;
	}
	const bool count = base.back() >= '0' && base.back() <= '9';
	return std::string(base) + (count ? " " : "") + std::string(size) + sign;
}

// The build's tables (data/elements.json, data/species.json, data/reactions.json,
// embedded and checked by native/datagen): the species the game ships and its
// reactions, in the files' order. chem/builtin_ids.hpp names their indices.
const SpeciesTable &builtin_species();
std::span<const Reaction> builtin_reactions();
// (Stage 110) the couples at an electrode (data/electrodes.json), in the file's order: chem/builtin_ids.hpp's `half`
// (Stage 478: builtin_species().electrodes()'s)
std::span<const HalfReaction> builtin_half_reactions();

// What the game says of each built-in reaction (ReactionNote, above): one per reaction, in builtin_reactions()'s order.
std::span<const ReactionNote> builtin_reaction_notes();

// (Stage 63) A reaction as a student writes it (reactions.json, "written"): in formula units, the dissolved salts
// whole (CuO(s) + H2SO4(aq) -> CuSO4(aq) + H2O(l)), where the reaction itself is in ions. Its units taken as their
// ions, the spectators cancelling, it is a whole multiple of the reaction (the generator refuses it otherwise).
// Empty for a reaction written only in ions (the bisulfate's). For the calculator and the planner; never simulated.
std::span<const Term> builtin_written(size_t reaction);

} // namespace chem
