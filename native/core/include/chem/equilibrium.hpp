#pragma once

#include "chem/reaction_index.hpp"
#include "chem/species.hpp"
#include "chem/world.hpp"

#include <cstdint>
#include <map>
#include <memory>
#include <span>
#include <string>
#include <utility>
#include <vector>

// A cell's fast equilibrium as one solve (GAME_SPEC §8, A cell's equilibrium; docs/TDD_152_EQUILIBRIUM.md): the
// amounts and the temperature at which no fast reaction of the cell can go, found in the potentials of what those
// reactions conserve (chem/components.hpp), with the activities the step's affinities are made of. Real numbers
// throughout: what it gives is not a state (settle_open makes one of it, which the step takes since Stage 160).
namespace chem {

struct Equilibrium {
	// false: no answer (`why` says where it stopped): what it gives is then where it stood
	bool converged = false;
	std::string why;
	int rounds = 0;
	double temperature = 0.0; // K
	double pressure = 0.0; // Pa (solve()'s alone, its layer's head apart)
	// each species' amount, in quanta as CellState::amount counts them, real
	std::vector<double> quanta;
	// what is left at the answer: the largest affinity over RT among the reactions that can go, and the largest
	// component's imbalance over the cell's reacting matter
	double affinity = 0.0, imbalance = 0.0;
	// how many of the reactions given can go in the cell, how many of those are independent, and how many sums of
	// species they conserve
	int live = 0, rank = 0, components = 0;
	// the cell stands at the edge of the activity model's range (its ionic strength at MOST_IONIC_STRENGTH): what would
	// take it past is held, so some reaction that could still go stands
	bool bounded = false;
};

// An open cell's (GAME_SPEC §6: at its room's pressure, its energy its enthalpy): the amounts of greatest entropy
// that keep its enthalpy and what its fast reactions conserve. `fast`: the reactions of the equilibrium law.
// A mixture that is not there forms where it would: a liquid in a dry cell, pure, past its saturation; a gas in a cell
// that holds none where the gases that could be there would together press harder than the cell's pressure. The
// ionic strength stays within the activity model's range (`bounded`).
Equilibrium equilibrium_open(const SpeciesTable &table, std::span<const Reaction> fast, const CellState &cell, double room_pressure = P_ATMOSPHERE, double head = 0.0); // (Stage 428) a layer's head over the room

// The solve's answer as a state (GAME_SPEC §8, A cell settled by its solve; docs/TDD_158_SETTLED.md): whole amounts
// that keep exactly what the cell's fast reactions conserve, as near the solve's as whole numbers come (made whole
// in two tiers: the minor species, then each mixture's main species solved again against them), taken unless the
// cell stands at them already: so a cell is not moved twice, and none is moved away from its balance (invariant T1
// holds each move to the cell's entropy).
struct Settling {
	// the solve converged and whole amounts were made of it; false: `why`, and the cell is left to the step's own
	// settling
	bool solved = false;
	std::string why;
	// the cell does not stand at the whole amounts (some species differs by more than two quanta, or by any where two
	// are more than a millionth of it): `after` is to be taken. false with `solved`: the cell is at rest as it stands
	bool moved = false;
	CellState after; // the cell's amounts and particles then; its energy as it was
	double gained = 0.0; // the entropy `after` has over the cell, J/K, by the two states' difference
	double entropy = 0.0; // the cell's as it stood, J/K (what `gained` is known to a part in 1e16 of)
	Equilibrium solve; // what it was made of
	// the change as extents of the reactions (each: its place among the solver's, its extent), of the independent
	// ones that can go in the cell: what the flows tell of a settling (not state: the change is `after`'s). `exact`:
	// they make the whole change, to the quantum (they do where whole extents of the independent ones reach it)
	std::vector<std::pair<size_t, int64_t>> extents;
	bool exact = false;
};
// `meta`: the cell's (its room's pressure); null: a room at one atmosphere.
Settling settle_open(const SpeciesTable &table, std::span<const Reaction> fast, const CellState &cell, const CellMeta *meta = nullptr);

// A set of fast reactions' solver (Stage 158): equilibrium_open and settle_open of cells of one set, with what
// depends only on which species a cell holds (the reactions that can go in it, what they conserve) found once for
// each such holding and kept. A memo of pure functions: a solver that has solved other cells gives what a new one
// gives, to the bit; nothing of a solve's answer is kept.
class EquilibriumSolver {
public:
	EquilibriumSolver() = default;
	explicit EquilibriumSolver(std::vector<Reaction> fast) : fast_(std::move(fast)) {}
	const std::vector<Reaction> &reactions() const { return fast_; }
	// `fixed` (a mark each species of the table, or none): the species held at the amounts they have, in no reaction
	// (a reaction that names one cannot go). (Stage 428) `over`: a layer's head, Pa, in each condensed species' potential
	// (potential_over, at the cell's mixture as it stands); `room_pressure` its pressure with it
	Equilibrium open(const SpeciesTable &table, const CellState &cell, double room_pressure = P_ATMOSPHERE, const std::vector<char> *fixed = nullptr, double over = 0.0);
	Settling settle(const SpeciesTable &table, const CellState &cell, const CellMeta *meta = nullptr);
	// (Stage 1589) the same made of solve(), at the cell's own standing. No step asks it yet (T-CORE-6)
	Settling settle_by_slopes(const SpeciesTable &table, const CellState &cell, const CellMeta *meta = nullptr);
	// (Stage 1589, GAME_SPEC §8, The solve's slope) The same cell's answer by Newton's rounds with the activities' own slopes,
	// each mixture's amount a number that can come to nought: what open() is to give way to (T-CORE-6). No step asks it yet
	// `meta`: the cell's standing: open at its room's pressure (and its layer's head), sealed at its volume, or a sealed
	// vessel's layer against its cushion; null: open, a room at one atmosphere
	Equilibrium solve(const SpeciesTable &table, const CellState &cell, const CellMeta *meta = nullptr, const std::vector<char> *fixed = nullptr);
	// how many holdings it keeps a plan for
	size_t plans() const { return plans_.size(); }

private:
	struct Plan;
	Settling settled(const SpeciesTable &table, const CellState &cell, const CellMeta *meta, bool slopes); // settle(), by either solve
	// open()'s rounds. (Stage 562) `dried`: the cell tried without its liquid, what it held the gas's and the solids'; no
	// answer where a liquid would form
	Equilibrium open_from(const SpeciesTable &table, const CellState &cell, double room_pressure, const std::vector<char> *fixed, double over, bool dried);
	std::shared_ptr<const Plan> plan_of(const SpeciesTable &table, const CellState &cell, const std::vector<char> *fixed = nullptr);
	std::vector<Reaction> fast_;
	const SpeciesTable *table_ = nullptr; // whose species the plans are of
	ReactionsBySpecies by_; // (Stage 525) its reactions by those
	std::map<std::vector<uint64_t>, std::shared_ptr<const Plan>> plans_; // by which species are there, a bit each
	std::vector<uint64_t> key_;
};

} // namespace chem
