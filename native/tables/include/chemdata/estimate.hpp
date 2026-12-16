#pragma once

#include "chemdata/provenance.hpp"
#include "chemdata/tables.hpp"

#include <array>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

// The general laws' estimators (GAME_SPEC §4.1 "Estimators", docs/roadmap/GENERAL_LAWS.md §3.2; Stage 519,
// docs/TDD_519_ESTIMATORS.md): a value the data lacks, from what a species is made of. An estimate stands below every
// measured and calibrated value, and each method is scored on the data's own rows before anything reads it: a row's
// value kept from the method, its estimate held against it.
//
// Run when a set of tables is made, never in a step. (Stage 532) What a table is made with reads the same file's laws
// itself (phases.hpp: a liquid's other phases); nothing else in play reads an estimate yet. No libm
// (ctest `tables_no_libm`): the same estimates on every platform.
namespace chemdata {

// What may be estimated, each in the data's own unit.
enum class Quantity {
	SolidDensity, // g/cm^3
	SolidEnthalpy, // of formation, kJ/mol
	SolidEntropy, // J/mol/K
	SolidHeatCapacity, // J/mol/K
	GasEnthalpy,
	GasEntropy,
	GasHeatCapacity,
	GasDiffusion, // in the room's air at 25 C and 1 atm, cm^2/s
	SoluteHeatCapacity, // on the solution model's footing (docs/DATA_SOURCES.md)
	SoluteVolume, // cm^3/mol
	SoluteDiffusion, // in water at 25 C, 1e-9 m^2/s
	BoilingPoint, // (Stage 532) at one atmosphere, K
	Vaporization, // at its boiling point, kJ/mol
	MeltingPoint, // K
	Fusion, // at its melting point, kJ/mol
};
struct QuantityInfo {
	Quantity quantity;
	const char *id; // "solid_density"
	const char *unit;
	chem::Phase phase;
};
std::span<const QuantityInfo> quantities();
const QuantityInfo &info_of(Quantity q);

// What a method is not told of the species it estimates.
enum class Kept {
	Nothing, // all that the table holds is its to read
	Value, // the value it estimates: how it does where the rest is known
	Row, // every value the species has: how it does on a formula alone, as a species made on demand
};

// An ionic solid's ions and waters, read from its formula as written: the fewest of the table's ions whose own formulas
// stand in it, summing to its atoms and to no charge.
struct Constitution {
	std::vector<std::pair<int, int>> ions; // (ion of the table set, count)
	int waters = 0;
};

// How many of each of Joback and Reid's groups a molecule holds; none where an atom
// of it is in no group of theirs.
std::optional<std::map<std::string, int>> joback_groups(const Molecule &m);

struct Method {
	std::string id; // "volume_entropy"
	Quantity quantity;
	std::string words; // what it does
};

// One row of a method's hold-out.
struct HeldOut {
	int species = -1;
	double held = 0.0; // the data's
	double alone = 0.0; // the estimate with that value kept from it
	double cold = 0.0; // with the whole row kept from it
};
struct Score {
	std::vector<HeldOut> rows;
	// over the rows, of the estimates made with the value alone kept, then with the whole row
	double typical = 0.0, rms = 0.0; // the middle error and the root mean square one, in the quantity's unit
	double typical_share = 0.0; // the middle error as a share of the value
	double cold_typical = 0.0, cold_rms = 0.0, cold_typical_share = 0.0;
};
// the errors of some of a hold-out's rows (the record's check: the rows it holds)
void summarize(Score &score);

struct Estimate {
	double value = 0.0;
	const Method *by = nullptr;
	double error = 0.0; // the root mean square of its method's hold-out, in the quantity's unit
};

class Estimators {
public:
	// estimators.json over a table set; which of its values are measured or calibrated the sources say. Null with the
	// reason where the file is not as it should be.
	static std::shared_ptr<const Estimators> make(const Files &files, std::shared_ptr<const TableSet> set, std::shared_ptr<const Sources> sources, std::string &why);

	const TableSet &set() const { return *set_; }
	std::span<const Method> methods() const { return methods_; } // a quantity's in the order they are asked
	const Method *method(std::string_view id) const;

	// the table's own value: any there is, and one that is measured or calibrated (what a method is held to, and
	// learns from)
	std::optional<double> given(Quantity q, int species) const;
	std::optional<double> known(Quantity q, int species) const;

	// a method's estimate of a species' value; none where it does not apply
	std::optional<double> by(const Method &m, int species, Kept kept = Kept::Value) const;
	// the first method's that applies, with the error its hold-out gives it
	std::optional<Estimate> best(Quantity q, int species, Kept kept = Kept::Value) const;
	const Score &score(const Method &m) const;

	// (species, quantity) the table lacks and a method gives: what a set's making would fill
	std::vector<std::pair<int, Quantity>> missing() const;

	const std::optional<Constitution> &constitution(int species) const { return constitutions_[static_cast<size_t>(species)]; }
	// the table's anhydrous solid of a hydrate, or -1
	int parent(int species) const { return parents_[static_cast<size_t>(species)]; }
	// the dissolved species that is an ion, or -1
	int dissolved(int ion) const { return dissolved_[static_cast<size_t>(ion)]; }

	// the laws themselves, as their sources print them (tests hold them to the sources' own examples)
	double volume_entropy(double nm3, bool hydrated) const;
	double volume_heat_capacity(double nm3) const;
	double fuller(double volume_a, double mass_a, double volume_b, double mass_b, double kelvin, double bar) const; // cm^2/s
	double joback_enthalpy(const std::map<std::string, int> &groups) const; // kJ/mol
	double joback_gibbs(const std::map<std::string, int> &groups) const; // kJ/mol
	double joback_heat_capacity(const std::map<std::string, int> &groups, double kelvin) const; // J/mol/K
	double joback_passes(Quantity q, const std::map<std::string, int> &groups) const; // (Stage 532) a liquid's: K, kJ/mol

private:
	Estimators() = default;
	void read(const Files &files);
	void resolve(const Sources &sources);
	double mass(int species) const; // g/mol
	double formula_volume(int species, double density) const; // nm^3
	std::optional<double> value(Quantity q, int species, Kept kept) const; // the table's, or its best estimate
	std::optional<double> from_parent(Quantity q, int species) const;
	// a solid's value as its ions', each ion's share fitted to the table's other solids against a first guess
	std::optional<double> from_ions(Quantity q, int species, Kept kept) const;
	std::optional<double> first_guess(Quantity q, const Constitution &c) const;
	std::optional<double> ionic_value(Quantity q, int species) const; // what from_ions fits: a volume, an enthalpy
	std::optional<double> from_parts(Quantity q, int species) const;

	struct Group {
		double hf = 0.0, gf = 0.0;
		std::array<double, 4> cp{};
		std::array<double, 4> passes{}; // (Stage 532) boiling, vaporization, melting, fusion
	};
	std::shared_ptr<const TableSet> set_;
	std::vector<Method> methods_;
	std::vector<Score> scores_;
	std::vector<std::optional<Constitution>> constitutions_;
	std::vector<int> parents_, dissolved_;
	std::vector<std::vector<bool>> known_; // by quantity, species

	double water_volume_ = 0.0, water_hf_ = 0.0, water_s0_ = 0.0, water_cp_ = 0.0;
	std::array<double, 2> dry_entropy_{}, wet_entropy_{}, volume_cp_{};
	std::map<std::string, double, std::less<>> kopp_;
	double kopp_other_ = 0.0;
	double atom_volume_ = 0.0, volume_ridge_ = 0.0, enthalpy_ridge_ = 0.0;
	double fuller_constant_ = 0.0, fuller_power_ = 0.0, air_volume_ = 0.0, air_mass_ = 0.0, fuller_ring_ = 0.0;
	std::map<std::string, double, std::less<>> fuller_atoms_, fuller_molecules_;
	double joback_hf_ = 0.0, joback_gf_ = 0.0;
	std::array<double, 4> joback_cp_{}, joback_passes_{};
	std::map<std::string, Group, std::less<>> groups_;
};

} // namespace chemdata
