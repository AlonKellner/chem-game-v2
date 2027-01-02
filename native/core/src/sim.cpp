#include "chem/sim.hpp"

#include "chem/equilibrium.hpp"

#include "chem/error.hpp"
#include "chem/grades.hpp"
#include "chem/invariants.hpp"
#include "chem/math.hpp"
#include "chem/thermo.hpp"

#include "excess.hpp"
#include "rates.hpp"

#include <algorithm>
#include <type_traits>
#include <iterator>
#include <map>
#include <numeric>
#include <optional>
#include <array>
#include <cmath>
#include <bit>
#include <cstdlib>
#include <cstdint>
#include <utility>
#include <vector>

namespace chem {

Simulation::Simulation(World world, std::vector<Reaction> reactions) :
		world_(std::move(world)), checking_(CHEM_ASSERT_ABORTS != 0) {
	take_reactions(std::move(reactions));
}

bool Simulation::retable(const SpeciesTable &table, std::vector<Reaction> reactions) {
	if (!world_.set_species(table)) {
		return false;
	}
	rests_.clear(); // (Stage 1053: what was kept was of the other table)
	take_reactions(std::move(reactions));
	return true;
}

void Simulation::take_reactions(std::vector<Reaction> reactions) {
	// (Stage 386) the lists as they were, by id: what each rated reaction carries in each cell (its remainders, its
	// tally) goes with it where it is rated still; one made instant or inert leaves its own behind
	std::vector<std::string> was_rated, was_fast;
	for (const Reaction &r : reactions_) {
		was_rated.emplace_back(r.id());
	}
	for (const Reaction &r : equilibria_) {
		was_fast.emplace_back(r.id());
	}
	reactions_.clear();
	laws_.clear();
	equilibria_.clear();
	sooting_.clear();
	burning_.clear();
	walls_.clear();
	dry_rated_.clear();
	dry_slot_.clear();
	dry_gases_.clear();
	boils_.clear();
	guide_gases_.clear(); // (Stage 890: the guide's tables are of the reactions: made again at the next guided step)
	dry_solver_ = EquilibriumSolver();
	for (Reaction &r : reactions) {
		if (r.table() != &world_.species()) {
			continue;
		}
		if (r.kinetics().walls) {
			walls_.push_back(r);
		}
		if (const rates::Law *law = rates::law_of(r.kinetics().law); law != nullptr) { // (Stage 574: rated by a law of the list)
			laws_.push_back(law);
			reactions_.push_back(std::move(r));
		} else if (r.kinetics().law == Kinetics::Law::Equilibrium) {
			equilibria_.push_back(std::move(r));
		} else if (r.kinetics().law == Kinetics::Law::None) { // (Stage 538) a flame's soot: its gas's, to one solid of one atom of it
			int solids = 0;
			bool gases = true;
			for (const Term &t : r.terms()) {
				const bool solid = world_.species().species(t.species).phase == Phase::Solid;
				solids += solid && t.nu == 1 ? 1 : 0;
				gases = gases && (solid ? t.nu == 1 : world_.species().species(t.species).phase == Phase::Gas);
			}
			if (gases && solids == 1) {
				sooting_.push_back(std::move(r));
				continue;
			}
			int taken = 0; // (or one solid burned off a wall, gases alone beside it)
			bool off = true;
			for (const Term &t : r.terms()) {
				const bool solid = world_.species().species(t.species).phase == Phase::Solid;
				taken += solid && t.nu == -1 ? 1 : 0;
				off = off && (solid ? t.nu == -1 : world_.species().species(t.species).phase == Phase::Gas);
			}
			if (off && taken == 1) {
				burning_.push_back(std::move(r));
			}
		}
	}
	{ // (Stage 441) the walls' pairs by vapour, and by what each names
		std::map<int32_t, std::vector<int32_t>> by_vapour;
		for (size_t w = 0; w < walls_.size(); ++w) {
			for (const Term &t : walls_[w].terms()) {
				if (t.nu > 0) {
					by_vapour[t.species.index].push_back(static_cast<int32_t>(w));
				}
			}
		}
		wall_groups_.assign(by_vapour.begin(), by_vapour.end());
		wall_groups_of_.assign(static_cast<size_t>(world_.species().species_count()), {});
		for (size_t n = 0; n < wall_groups_.size(); ++n) {
			for (const int32_t w : wall_groups_[n].second) {
				for (const Term &t : walls_[static_cast<size_t>(w)].terms()) {
					std::vector<int32_t> &of = wall_groups_of_[static_cast<size_t>(t.species.index)];
					if (of.empty() || of.back() != static_cast<int32_t>(n)) {
						of.push_back(static_cast<int32_t>(n));
					}
				}
			}
		}
	}
	solver_ = EquilibriumSolver(equilibria_);
	// (Stage 256) the rated reactions that make a solid of the solution alone (what they take dissolved or the solvent,
	// what they make a solid and the solution): at the range's edge they are at their balance, as the fast ones are
	{
		std::vector<Reaction> dry;
		const SpeciesTable &table = world_.species();
		// (the equilibria that trade with no gas: the solvent stays as it is, the crystallizing takes it no further)
		for (size_t e = 0; e < equilibria_.size(); ++e) {
			bool gas = false;
			for (const Term &t : equilibria_[e].terms()) {
				gas = gas || table.species(t.species).phase == Phase::Gas;
			}
			if (!gas) {
				dry.push_back(equilibria_[e]);
				dry_slot_.push_back(reactions_.size() + e);
			} else if (equilibria_[e].terms().size() == 2) {
				const bool first = table.species(equilibria_[e].terms()[0].species).phase == Phase::Gas;
				const SpeciesDef &other = table.species(equilibria_[e].terms()[first ? 1 : 0].species);
				if (other.phase == Phase::Liquid && other.dissolves && !other.wall) {
					boils_.push_back(e);
				}
			}
		}
		for (size_t r = 0; r < reactions_.size(); ++r) {
			// (Stage 890) a crystal's own, at its surface: not a reaction of the solution's that makes a solid at its own rate (rust from
			// iron(II) and oxygen), which a drying film would take to its balance at once
			bool solution = laws_[r]->surface, solid = false;
			for (const Term &t : reactions_[r].terms()) {
				const SpeciesDef &def = table.species(t.species);
				const bool of_solution = def.phase == Phase::Aqueous || (def.phase == Phase::Liquid && def.dissolves);
				if (t.nu < 0) {
					solution = solution && of_solution;
				} else if (def.phase == Phase::Solid) {
					solid = true;
				} else {
					solution = solution && of_solution;
				}
			}
			if (solution && solid) {
				dry.push_back(reactions_[r]);
				dry_slot_.push_back(r);
				dry_rated_.push_back(r);
			}
		}
		if (!dry_rated_.empty()) {
			// (Stage 830) and the dissolved gases none of these names (oxygen): their own exchange with the gas, after the solver's own
			for (size_t e = 0; e < equilibria_.size(); ++e) {
				const std::span<const Term> terms = equilibria_[e].terms();
				if (terms.size() != 2) {
					continue;
				}
				const bool first = table.species(terms[0].species).phase == Phase::Aqueous;
				const Term &dissolved = terms[first ? 0 : 1], &gas = terms[first ? 1 : 0];
				if (table.species(dissolved.species).phase == Phase::Aqueous && table.species(gas.species).phase == Phase::Gas &&
						std::none_of(dry.begin(), dry.end(), [&](const Reaction &r) { return r.nu(dissolved.species) != 0; })) {
					dry_gases_.emplace_back(dry.size() + dry_gases_.size(), e);
					dry_slot_.push_back(reactions_.size() + e);
				}
			}
			dry_solver_ = EquilibriumSolver(std::move(dry));
		}
	}
	remap_rated(was_rated, was_fast);
	index_reactions();
}

void Simulation::index_reactions() {
	rated_by_ = rated_by_species(world_.species(), reactions_);
	fast_by_ = equilibria_by_species(world_.species(), equilibria_);
	remained_known_ = false;
	// (Stage 532) a solid and its own gas alone, and the liquid that is the same substance's
	const SpeciesTable &table = world_.species();
	const auto passes = [&](const Reaction &r, Phase from, int32_t &condensed, int32_t &gas) {
		condensed = gas = -1;
		for (const Term &t : r.terms()) {
			const Phase phase = table.species(t.species).phase;
			condensed = phase == from ? t.species.index : condensed;
			gas = phase == Phase::Gas ? t.species.index : gas;
		}
		return r.terms().size() == 2 && condensed >= 0 && gas >= 0;
	};
	own_liquid_.assign(reactions_.size(), -1);
	for (size_t r = 0; r < reactions_.size(); ++r) {
		int32_t solid = -1, vapour = -1, liquid = -1, gas = -1;
		if (passes(reactions_[r], Phase::Solid, solid, vapour)) {
			for (const Reaction &e : equilibria_) {
				own_liquid_[r] = passes(e, Phase::Liquid, liquid, gas) && gas == vapour ? liquid : own_liquid_[r];
			}
		}
	}
	// (Stage 572) each X(aq) -> Y(l), one of each, one to one
	partners_.clear();
	for (const Reaction &e : equilibria_) {
		if (e.terms().size() != 2 || e.terms()[0].nu + e.terms()[1].nu != 0) {
			continue;
		}
		Partner p;
		for (const Term &t : e.terms()) {
			const Phase phase = table.species(t.species).phase;
			p.dissolved = phase == Phase::Aqueous ? t.species.index : p.dissolved;
			p.liquid = phase == Phase::Liquid ? t.species.index : p.liquid;
		}
		if (p.dissolved >= 0 && p.liquid >= 0) {
			partners_.push_back(p);
		}
	}
	// (Stage 623) X + B -> S, X one of its reactants, one to one, S its one product, dissolved: S holds X
	for (Partner &p : partners_) {
		for (const Reaction &e : equilibria_) {
			int32_t made = -1, makes = 0;
			bool takes = false;
			for (const Term &t : e.terms()) {
				takes = takes || (t.species.index == p.dissolved && t.nu == -1);
				made = t.nu > 0 ? t.species.index : made;
				makes += t.nu > 0 ? 1 : 0;
			}
			if (takes && makes == 1 && table.species(SpeciesId{ made }).phase == Phase::Aqueous) {
				for (const Term &t : e.terms()) {
					made = t.species.index == made && t.nu == 1 ? made : (t.species.index == made ? -1 : made);
				}
				if (made >= 0) {
					p.holders.push_back(made);
				}
			}
		}
	}
}

// (Stage 386) each rated reaction's state per cell moved to its place in the lists as they are now, by its id: where
// the lists are as they were (every table's switch but a reaction's law), nothing moves, to the bit
void Simulation::remap_rated(const std::vector<std::string> &was_rated, const std::vector<std::string> &was_fast) {
	bool same = was_rated.size() == reactions_.size() && was_fast.size() == equilibria_.size();
	for (size_t r = 0; same && r < reactions_.size(); ++r) {
		same = reactions_[r].id() == was_rated[r];
	}
	for (size_t e = 0; same && e < equilibria_.size(); ++e) {
		same = equilibria_[e].id() == was_fast[e];
	}
	if (same) {
		return;
	}
	flows_ = StepFlows{}; // (the last step's, indexed by the lists that were)
	const size_t before = was_rated.size(), now = reactions_.size();
	std::vector<size_t> from(now, SIZE_MAX);
	for (size_t r = 0; r < now; ++r) {
		for (size_t k = 0; k < before; ++k) {
			from[r] = reactions_[r].id() == was_rated[k] ? k : from[r];
		}
	}
	const auto moved = [&](auto &kept) {
		using Value = typename std::decay_t<decltype(kept)>::value_type;
		if (before == 0 || kept.empty()) {
			kept.clear();
			return;
		}
		const size_t cells = kept.size() / before;
		std::decay_t<decltype(kept)> out(cells * now, Value{});
		for (size_t c = 0; c < cells; ++c) {
			for (size_t r = 0; r < now; ++r) {
				if (from[r] != SIZE_MAX) {
					out[c * now + r] = kept[c * before + from[r]];
				}
			}
		}
		kept = std::move(out);
	};
	moved(reaction_remainder_);
	moved(nucleation_remainder_);
	for (SparseCounts &ran : tally_) {
		SparseCounts out(now);
		for (size_t r = 0; r < now; ++r) {
			if (from[r] < ran.size()) {
				out[r] = ran[from[r]];
			}
		}
		ran = std::move(out);
	}
	if (before == 0) {
		tally_.clear();
	}
}

namespace {

// (Stage 256) a solution this near the activity model's range's edge stands at it: the solve's edge, made whole, is a
// part in 1e13 within it
constexpr double DRY_EDGE = 0.999;
// (Stage 563) the least part of a cell's liquid that leaves with the salt it held as the two go together (boiled_out)
constexpr double LEAST_BOILED_OUT = 1.0 / 256.0;
// (Stage 256) the passes of a solve and a dry solve a step's settling takes at most
constexpr int DRY_PASSES = 8;

// (Stage 178) The share a reaction in proportion to what it is behind by is behind still of what came steadily over a
// step: (1 - e^-x) / x, x its rate's share of it over the step
double lagging(double x) {
	return x < 1e-4 ? 1.0 - x * (0.5 - x / 6.0) : (1.0 - exp(-x)) / x;
}
// (Stage 615) a rated reaction whose affinity is past this many RT is far from its balance: its rate's factor
// (1 - e^-A/RT) within a hundredth of 1, whatever a step's heat does to its balance
constexpr double FAR_FROM_BALANCE = 4.6;
// (Stage 567) its affinity at the end of its rate's own step under this share of what it is: its rate falls as it goes
constexpr double NEARS_ITS_BALANCE = 0.9;
// (Stage 567) and only one its rate's own step would take past its balance (x, what it asks of what it is behind by, one or more).
// Short of that its rate's own step is taken, as before: a balance something else keeps moving (a mouth carrying off the vapour
// a salt's crystals give up) is not neared, and the closed form held such a reaction back step after step; the demo's flask of
// dried crystals ended 0.3 C warm at steps of 600 s
constexpr double PAST_ITS_BALANCE = 1.0;
// (Stage 567) The share a reaction is behind by still of what it was behind by as a step began, where it would go `x` of that
// at the rate it began with, and half way there goes at `half` of that rate. Its rate R (1 - e^-u), u its affinity in RT, falls
// along the way from alpha to nought: ln(e^u - 1) falls by alpha x / (1 - e^-alpha). Near its balance (half = 1/2, alpha
// nought) that is e^-x; far from it until its last (a burning: half = 1) 1 - x, and nought at its end
double still_behind(double x, double half) {
	const double slack = 1.0 / std::clamp(half, 0.5, 1.0) - 1.0; // e^(-alpha / 2)
	if (slack < 1e-4) { // (as fast half way there as it began: it goes on until something is used up, none of it left for a slower end)
		return std::max(1.0 - x, 0.0);
	}
	const double alpha = -2.0 * log(slack);
	if (alpha < 1e-4) {
		return exp(-x);
	}
	return log(1.0 + (exp(alpha) - 1.0) * exp(-alpha * x / (1.0 - exp(-alpha)))) / alpha;
}

// The largest whole extent in [0, most], in the given direction, after which
// the affinity has not passed zero and the cell still has a temperature. The
// affinity keeps its sign at 0 (the caller checked) and falls along the
// extent, so this is the last quantum before the reaction's own equilibrium.
// A secant step from the two ends, a bisection every third: a few
// evaluations when the equilibrium is near, never more than a bisection's.
// (Stage 80) `at_none`: the affinity at no extent, the caller's (in the direction, > 0), or 0 where it has none. With
// it the line through no extent and one quantum says where the affinity crosses zero; that quantum and the next are
// asked first (a shift of a few quanta, the usual case, in two evaluations), and the search goes on from them.
int64_t reach(const AffinityProbe &probe, bool forward, int64_t most, double at_none = 0.0) {
	const auto value = [&](int64_t extent, double &v) {
		double a = 0.0;
		if (!probe.at(static_cast<double>(forward ? extent : -extent), a)) {
			return false;
		}
		v = forward ? a : -a; // >= 0: the direction is kept
		return true;
	};
	const auto finite = [](double v) { return v - v == 0.0; };
	if (most <= 0) {
		return 0;
	}
	double v_lo = 0.0, v_hi = 0.0;
	// (Stage 70: the affinity at no extent is the caller's; it was asked here again, and the answer put aside unread)
	// the usual case, a cell already at its equilibrium: one quantum is too many
	bool ok_hi = value(1, v_hi);
	if (!(ok_hi && v_hi >= 0.0)) {
		return 0;
	}
	if (most == 1) {
		return 1;
	}
	int64_t lo = 1;
	v_lo = v_hi;
	int64_t hi = most;
	bool bracketed = false; // (hi's value asked, and under 0 or undefined)
	if (at_none > 0.0 && finite(at_none) && finite(v_lo) && at_none > v_lo) {
		const double cross = at_none / (at_none - v_lo); // where the line crosses zero, in quanta
		if (cross < static_cast<double>(most - 1)) {
			const int64_t c = std::max<int64_t>(1, static_cast<int64_t>(cross));
			double v_c = v_lo;
			const bool ok_c = c == 1 || value(c, v_c);
			if (ok_c && v_c >= 0.0) {
				lo = c;
				v_lo = v_c;
				double v_next = 0.0;
				const bool ok_next = value(c + 1, v_next);
				if (!(ok_next && v_next >= 0.0)) {
					return c; // the last quantum before it passes zero
				}
				lo = c + 1;
				v_lo = v_next;
			} else {
				hi = c;
				v_hi = v_c;
				ok_hi = ok_c;
				bracketed = true;
			}
		}
	}
	if (!bracketed) {
		ok_hi = value(most, v_hi);
		if (ok_hi && v_hi >= 0.0) {
			return most;
		}
	}
	for (int i = 0; hi - lo > 1; ++i) {
		int64_t middle = lo + (hi - lo) / 2;
		if (ok_hi && finite(v_lo) && finite(v_hi) && i % 3 != 2) {
			middle = lo + static_cast<int64_t>(static_cast<double>(hi - lo) * (v_lo / (v_lo - v_hi)));
		}
		middle = middle <= lo ? lo + 1 : middle >= hi ? hi - 1 : middle;
		double v = 0.0;
		const bool ok = value(middle, v);
		if (ok && v >= 0.0) {
			lo = middle;
			v_lo = v;
		} else {
			hi = middle;
			v_hi = v;
			ok_hi = ok;
		}
	}
	return lo;
}

} // namespace

// Reactions (GAME_SPEC §7). In each cell, each reaction in order, from the
// state the last one left:
//
//   extent = (n_in / |nu_in|) (1 - e^(-k |f| h)) sign(f),   k = prefactor e^(-Ea / RT)
//
// the exact solution of first-order decay over the step, where f is the
// affinity factor: 1 - e^(-A/RT) for A > 0, -(1 - e^(A/RT)) for A < 0. It is
// in [-1, 1], has the sign of the affinity A and vanishes with it, so the
// reaction runs down its own driving force (T1), stops at equilibrium and
// runs backwards past it.
//
// The extent becomes whole quanta through the carried remainder (dropped when
// the direction changes). It is capped at what the cell can supply, and at
// the last quantum before the affinity would change sign (reach()): a
// reaction never passes its own equilibrium, so each
// application raises the entropy (T2), and at equilibrium nothing moves and
// nothing is carried (D3).

// (Stage 509) `born` nuclei of a solid that is there: grains of a size of their own, next to none. Of a solid that grows
// as a mush (its `grain`: ice), and where a solid keeps one size, more grains of its one size, as at Stage 125
void Simulation::bear(CellId cell, SpeciesId species, int64_t born) {
	const CellState &state = world_.snapshot_cell(cell);
	if (world_.species().species(species).grain > 0.0 || world_.ideal(Ideal::Sizes, cell)) {
		world_.set_particles(cell, species, state.particles[static_cast<size_t>(species.index)] + born);
		return;
	}
	Grades classes = grades_of(state, species);
	classes.push_back(Grade{ species.index, born, NUCLEUS_QUANTA * static_cast<double>(born) });
	world_.set_grades(cell, species, std::move(classes));
}

// (Stage 175, GAME_SPEC §3) What react() holds of a rated reaction as the step begins, by its law, as react() reads it
bool Simulation::rate_driver(CellId cell, size_t r, bool &forward, double &driver, double &nuclei, const CellState *at, const Thermal *thermal_at, const CellMixtures *mixtures_at) {
	const SpeciesTable &table = world_.species();
	const CellState &state = at != nullptr ? *at : world_.snapshot_cell(cell);
	const Thermal &th = thermal_at != nullptr ? *thermal_at : thermal(cell);
	const Reaction &reaction = reactions_[r];
	const auto c = static_cast<size_t>(cell.index);
	driver = 0.0;
	nuclei = 0.0;
	forward = true;
	const AffinityProbe probe(table, state, reaction.terms(), th, &world_.meta(cell), mixtures_at != nullptr ? *mixtures_at : mixtures(cell), rest_of(cell));
	double a = 0.0;
	if (!probe.at(0.0, a) || a != a) {
		return false;
	}
	if (a == 0.0) {
		return true; // at its balance: no rate
	}
	forward = a > 0.0;
	const double rt = GAS_CONSTANT * probe.temperature();
	const double factor = 1.0 - exp(forward ? -a / rt : a / rt);
	// (Stage 574) its law's driver, and the nuclei it bears
	const rates::Law &law = *laws_[r];
	const rates::Ask ask{ .table = table,
		.state = state,
		.reaction = reaction,
		.meta = &world_.meta(cell),
		.a = a,
		.forward = forward,
		.temperature = probe.temperature(),
		.pressure = th.pressure > 0.0 ? th.pressure : world_.room_pressure(),
		.factor = factor,
		.dissipation = law.surface ? dissipation_per_kg(table, state, world_.meta(cell).stirring) + (c < bubbling_.size() ? bubbles_stir(cell, bubbling_[c]) : 0.0) : 0.0,
		.salted = (world_.meta(cell).ideal & ideal_bit(Ideal::Concentrations)) == 0, // (Stage 386, K6)
		.breeds = !world_.ideal(Ideal::Secondary, cell),
		.fast = equilibria_ };
	driver = law.driver(ask);
	double born = 0.0;
	if (law.nuclei != nullptr && law.nuclei(ask, born)) {
		nuclei = born;
	}
	return true;
}

int64_t Simulation::settled_reach(CellId cell, const Reaction &reaction, bool forward, int64_t size, const CellState &state) const {
	if (equilibria_.empty()) {
		return 0;
	}
	const SpeciesTable &table = world_.species();
	const CellMeta &meta = world_.meta(cell);
	const double before = entropy(table, state, thermal_state(table, state, &meta).temperature, &meta);
	if (!(before == before)) {
		return 0;
	}
	constexpr int TRIES = 8; // the rate's step, and down by eighths to a two-millionth of it
	enum class Held { Yes, No, Unsolved };
	const auto holds = [&](int64_t take) {
		CellState trial = state;
		bool whole = true;
		for (const Term &t : reaction.terms()) {
			SparseCounts::Ref n = trial.amount[static_cast<size_t>(t.species.index)];
			n += (forward ? t.nu : -t.nu) * take;
			whole = whole && n >= 0;
		}
		if (!whole) {
			return Held::No;
		}
		const Settling settling = solver_.settle(table, trial, &meta);
		reach_rounds_ += static_cast<uint64_t>(settling.solve.rounds);
		if (!settling.solved) {
			return Held::Unsolved;
		}
		const CellState &after = settling.moved ? settling.after : trial;
		// its affinity left in its direction, and the cell's entropy at its energy risen: a boundless affinity is no
		// promise of either where a species stands at nought by its rounding alone (alum into an alkaline liquor
		// already saturated with it as aluminate: its aluminium ion at nought, the cell's entropy falling)
		const AffinityProbe probe(table, after, reaction.terms(), &meta);
		double a = 0.0;
		if (!probe.at(0.0, a) || a != a || (a != 0.0 && (a > 0.0) != forward)) {
			return Held::No;
		}
		const double gained = entropy(table, after, thermal_state(table, after, &meta).temperature, &meta) - before;
		return gained > 0.0 ? Held::Yes : Held::No;
	};
	// (Stage 555) The least of them first. The settled cell's entropy is concave in what is taken, and no less at nothing
	// than the cell's as it stands: where a little of it raises none, or turns the affinity, more of it does neither. The
	// most asked of a drying film is all of its crystal, dissolved at 240 K or at 2,700, which the solve took its every
	// round to give up on (alum on its suction: 21,000 such askings, each answered with nothing)
	int64_t least = size;
	for (int i = 1; i < TRIES && least / 8 > 0; ++i) {
		least /= 8;
	}
	// (Stage 890) Of a reaction whose species no fast equilibrium names (a metal and its melt), the solve moves nothing it
	// reads but the cell's temperature and its liquids' shares, by the least's own trace: where its affinity is turned after
	// the least by more than those could, the answer is the solve's, and none is made
	if (std::none_of(equilibria_.begin(), equilibria_.end(), [&](const Reaction &fast) {
			return std::any_of(reaction.terms().begin(), reaction.terms().end(), [&](const Term &t) { return fast.nu(t.species) != 0; });
		})) {
		const AffinityProbe alone(table, state, reaction.terms(), &meta);
		double a = 0.0;
		if (alone.at(static_cast<double>(forward ? least : -least), a) && (forward ? a : -a) < -0.01 * GAS_CONSTANT * alone.temperature()) {
			return 0;
		}
	}
	const Held at_least = least > 0 ? holds(least) : Held::No;
	if (at_least == Held::No) {
		return 0;
	}
	for (int64_t take = size; take > least; take /= 8) {
		const Held held = holds(take);
		if (held != Held::No) {
			return held == Held::Yes ? take : 0;
		}
	}
	return at_least == Held::Yes ? least : 0;
}

// (Stage 563, GAME_SPEC §8, A solution dried out) A solution at the range's edge whose solvent would leave, and whose salt is
// not yet past its saturation: a salt more soluble hot than the model can say (potassium nitrate, past 60 mol/kg at 150 C,
// and it melts at 334), so its last solvent was held, at any heat. The salt and the solvent that held it leave together
// where the two together gain: an extent x of a crystallization gives back the solvent its ions needed at the edge,
// n = (K/2 sum nu z^2) / MOST - its own. The edge's own first-order condition, A_crystal + n A_boiling > 0, picks the salt
// and says whether there is anything to take; of the extents from all of it down by quarters, the most whose cell gains
// entropy. (Stage 890: a film its gas outnumbered ten thousand to one kept its last solvent, the solver having given up on
// a trace of acid under much gas; it measured the film's traces by the gas, and no longer does)
Settling Simulation::boiled_out(CellId cell, const CellState &state) const {
	Settling none;
	const SpeciesTable &table = world_.species();
	const CellMeta &meta = world_.meta(cell);
	double boils = 0.0; // the most any solvent gains by leaving, J for what weighs as a mol of water (range_steps' measure)
	size_t leaves = equilibria_.size(); // its equilibrium
	bool leaves_forward = false;
	for (const size_t e : boils_) {
		const Reaction &r = equilibria_[e];
		const bool first = table.species(r.terms()[0].species).phase == Phase::Liquid;
		const Term &liquid = r.terms()[first ? 0 : 1];
		const SpeciesDef &held_by = table.species(liquid.species);
		if (state.amount[static_cast<size_t>(liquid.species.index)] <= 0 || !held_by.dissolves) { // (Stage 1853: no oil holds the ions)
			continue;
		}
		const AffinityProbe probe(table, state, r.terms(), &meta);
		double a = 0.0;
		if (probe.at(0.0, a) && a == a) {
			a = (liquid.nu < 0 ? a : -a) / (static_cast<double>(liquid.nu < 0 ? -liquid.nu : liquid.nu) * held_by.solvent_weight);
			if (a > boils) {
				boils = a;
				leaves = e;
				leaves_forward = liquid.nu < 0;
			}
		}
	}
	if (!(boils > 0.0)) {
		return none;
	}
	size_t best = reactions_.size();
	double most_gain = 0.0;
	for (const size_t r : dry_rated_) {
		const Reaction &reaction = reactions_[r];
		if (feasible_extent(state, reaction.terms(), true) == 0) { // (each makes its solid forward)
			continue;
		}
		const double freed = liquid_freed(table, reaction.terms());
		if (!(freed > 0.0)) {
			continue;
		}
		const AffinityProbe probe(table, state, reaction.terms(), &meta);
		double a = 0.0;
		if (!probe.at(0.0, a) || a != a) {
			continue;
		}
		const double gain = a + freed * boils;
		if (gain > most_gain) {
			most_gain = gain;
			best = r;
		}
	}
	if (best == reactions_.size()) {
		return none;
	}
	// The crystal with the solvent it frees, written down: the cell stands at the edge after as before, so no solve is
	// wanted. From all of the salt down by quarters, as far as the cell's entropy rises (its heat is the boiling's), and
	// for a part of the liquid worth a step's while: a trace at its balance comes and goes by the quantum.
	const Reaction &reaction = reactions_[best], &boiling = equilibria_[leaves];
	const Term &solvent = boiling.terms()[table.species(boiling.terms()[0].species).phase == Phase::Liquid ? 0 : 1];
	const double before = entropy(table, state, thermal_state(table, state, &meta).temperature, &meta);
	const double least = LEAST_BOILED_OUT * cell_mixtures(table, state).solvent;
	for (int64_t take = feasible_extent(state, reaction.terms(), true); take > 0; take /= 4) {
		CellState trial = state;
		for (const Term &t : reaction.terms()) {
			const auto at = static_cast<size_t>(t.species.index);
			const SpeciesDef &def = table.species(t.species);
			trial.amount[at] += t.nu * take;
			if (t.nu > 0 && def.phase == Phase::Solid && state.amount[at] == 0) { // new: as its grains
				const double volume = static_cast<double>(t.nu * take) * MOL_PER_QUANTUM * def.molar_volume;
				const double grains = def.grain > 0.0 ? volume / (0.5235987755982988 * def.grain * def.grain * def.grain) : 1.0;
				trial.particles[at] = grains < 1.0 ? 1 : grains < 1e15 ? static_cast<int64_t>(grains) : 1000000000000000;
			}
		}
		const CellMixtures left = cell_mixtures(table, trial);
		const double freed = left.solvent * (1.0 - left.ionic / MOST_IONIC_STRENGTH); // quanta by weight: down to the edge again
		if (!(freed >= least)) {
			break; // (less of the salt frees less)
		}
		const auto each = static_cast<int64_t>(solvent.nu < 0 ? -solvent.nu : solvent.nu);
		// (Stage 830, invariant X2) a quantum of it stays for whatever is still dissolved: ions, or a gas that has no charge (oxygen)
		bool solute = false;
		for (size_t s = trial.amount.first(); s < trial.amount.size() && !solute; s = trial.amount.after(s)) {
			solute = trial.amount[s] > 0 && table.species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Aqueous;
		}
		const int64_t goes = std::min(static_cast<int64_t>(freed / table.species(solvent.species).solvent_weight) - (solute ? 1 : 0), static_cast<int64_t>(trial.amount[static_cast<size_t>(solvent.species.index)])) / each;
		if (goes <= 0) {
			break;
		}
		const int64_t extent = leaves_forward ? goes : -goes;
		for (const Term &t : boiling.terms()) {
			trial.amount[static_cast<size_t>(t.species.index)] += t.nu * extent;
		}
		const double gained = entropy(table, trial, thermal_state(table, trial, &meta).temperature, &meta) - before;
		if (!(gained > 0.0)) {
			continue;
		}
		Settling out;
		out.solved = out.moved = true;
		out.after = std::move(trial);
		out.extents.emplace_back(reactions_.size() + leaves, extent);
		out.extents.emplace_back(best, take);
		return out;
	}
	return none;
}

// (Stage 463, GAME_SPEC §7) A rated reaction that used up a species of its cell took all of it, and asked more: where a
// fast equilibrium of the cell makes that species from others the cell holds, those are the species' store, as the
// equilibrium keeps it, and the reaction goes on through them. The sulfate a crystal of potassium sulfate grew from in
// alum's ethanol wash was a ten-thousandth of the cell's, the rest hydrogen sulfate: it took the sulfate each step and
// the equilibrium made it again from the hydrogen sulfate before the next, so the salt grew by the sulfate a step, an
// amount in proportion to the steps, not to the time, and its guide held the step at its least for half a minute.
// Taken through the equilibrium as one reaction, a·rated + b·fast with the species gone from it (2 K+ + HSO4- ->
// K2SO4 + H+), its affinity the rated reaction's where the equilibrium stands at its balance, it goes on to the
// combined reaction's own end or what the cell holds of its reactants, as far as the rate asked; the cell's solve
// then takes the equilibrium to its balance again.
int64_t Simulation::buffered_take(CellId cell, const Reaction &reaction, bool forward, int64_t asked, int64_t size) {
	const SpeciesTable &table = world_.species();
	const CellState &state = world_.snapshot_cell(cell);
	const int32_t way = forward ? 1 : -1;
	const int64_t wanted = asked - size;
	int64_t took = 0;
	for (const Term &gone : reaction.terms()) {
		const int32_t per = way * gone.nu; // < 0: what this direction consumes
		// what the step asked of it was more than the cell held as it began: the species' amount, not the step, bound it
		const auto at = static_cast<size_t>(gone.species.index);
		const int64_t held = state.amount[at] - per * size;
		if (per >= 0 || wanted - took <= 0 || !(asked > held / -per)) {
			continue;
		}
		for (const Reaction &fast : equilibria_) {
			const int32_t made = fast.nu(gone.species);
			if (made == 0 || wanted - took <= 0) {
				continue;
			}
			// a solution's own balance alone (its speciation: an acid's, a complex's), at once in its phase; not a phase's
			// change (a vapour condensing to a film), which goes by a surface (a liquid's trace: Stage 256)
			if (std::any_of(fast.terms().begin(), fast.terms().end(), [&](const Term &t) {
					const Phase phase = table.species(t.species).phase;
					return phase == Phase::Gas || phase == Phase::Solid;
				})) {
				continue;
			}
			const int32_t d = made > 0 ? 1 : -1; // the fast reaction's direction that makes it
			const int32_t g = std::gcd(-per, made * d);
			const int32_t a = made * d / g, b = -per / g; // a·rated takes as much of it as b·fast makes
			std::vector<Term> terms;
			const auto add = [&](SpeciesId species, int32_t nu) {
				for (Term &t : terms) {
					if (t.species == species) {
						t.nu += nu;
						return;
					}
				}
				terms.push_back(Term{ species, nu });
			};
			for (const Term &t : reaction.terms()) {
				add(t.species, a * way * t.nu);
			}
			for (const Term &t : fast.terms()) {
				add(t.species, b * d * t.nu);
			}
			std::erase_if(terms, [](const Term &t) { return t.nu == 0; });
			const int32_t solid = a * way * reaction.nu(reaction.kinetics().in);
			if (terms.empty() || std::none_of(terms.begin(), terms.end(), [&](const Term &t) { return t.species == reaction.kinetics().in && t.nu * solid > 0; })) {
				continue; // (its own reverse, or nothing of what the rated reaction moves)
			}
			// and the fast reaction's store of it, what the cell holds of what it is made from, is more than it was
			const int64_t store = feasible_extent(state, fast.terms(), d > 0);
			if (store <= 0 || static_cast<double>(store) * std::abs(made) <= static_cast<double>(held)) {
				continue;
			}
			const int64_t most = std::min(feasible_extent(state, terms, true), (wanted - took) / a);
			if (most <= 0) {
				continue;
			}
			const AffinityProbe probe(table, state, terms, thermal(cell), &world_.meta(cell), mixtures(cell));
			double at_none = 0.0;
			if (!probe.at(0.0, at_none) || !(at_none > 0.0)) {
				continue;
			}
			const int64_t s = reach(probe, true, most, at_none);
			if (s <= 0) {
				continue;
			}
			// one transform, the combined reaction's (down its own affinity, as T1 asks of each); its parts counted as theirs
			const std::optional<Reaction> combined = Reaction::make(table, reaction.id(), terms);
			if (!combined) {
				continue;
			}
			thermal_valid_[static_cast<size_t>(cell.index)] = 0;
			const Refusal refused = world_.transform(cell, *combined, s);
			CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
			if (refused != Refusal::None) {
				continue;
			}
			const size_t r = static_cast<size_t>(&reaction - reactions_.data()), f = static_cast<size_t>(&fast - equilibria_.data());
			count(static_cast<size_t>(cell.index), r, way * a * s);
			flows_.extent[static_cast<size_t>(cell.index)][r] += way * a * s;
			flows_.extent[static_cast<size_t>(cell.index)][reactions_.size() + f] += d * b * s;
			flowed(static_cast<size_t>(cell.index));
			took += a * s;
		}
	}
	return took;
}

void Simulation::react(bool again) {
	if (!again) {
		burn_asked_.clear(); // (Stage 533)
	}
	const SpeciesTable &table = world_.species();
	const auto cells = static_cast<size_t>(world_.cell_count());
	reaction_remainder_.resize(cells * reactions_.size(), 0.0);
	nucleation_remainder_.resize(cells * reactions_.size(), 0.0);
	react_idle_.resize(cells, 0);
	const size_t words = rated_by_.words;
	remained_.resize(cells * words, 0);
	if (!remained_known_) {
		std::fill(remained_.begin(), remained_.end(), 0);
		for (size_t c = 0; c < cells; ++c) {
			for (size_t r = 0; r < reactions_.size(); ++r) {
				if (reaction_remainder_[c * reactions_.size() + r] != 0.0 || nucleation_remainder_[c * reactions_.size() + r] != 0.0) {
					set_bit(&remained_[c * words], r);
				}
			}
		}
		remained_known_ = true;
	}
	// (Stage 178) two passes where the heat solve foretells (pinned): before the step's heat, and after it for what
	// found nothing to do before
	const bool two = guide_limits_.pinned > 0.0;
	if (!again) {
		guide_short_.assign(cells, 0); // (Stage 175)
		guide_rates_.clear();
		asked_again_.assign(two ? cells * words : 0, 0);
		took_before_.clear();
		behind_before_.clear();
		left_before_.clear();
		bubbles_next_.assign(cells, 0.0); // (Stage 92) what each cell's gas will stir it by next step, W/kg
	}
	if (!again) {
		read_fronts(); // (Stage 1045)
	}
	bubbling_.resize(cells, 0.0);
	std::vector<double> &bubbles = bubbles_next_;
	for (const int32_t matter : world_.cells_of(CellRole::Matter)) { // (GAME_SPEC §4.9, Stage 268: no reservoir's)
		const auto c = static_cast<size_t>(matter);
		const CellId cell{ matter };
		double gas_made = 0.0; // (Stage 92) mol of gas the rated reactions make in it this step
		if (world_.meta(cell).frozen || world_.held_off(Process::Reaction, cell)) {
			continue; // (Stage 61: a frozen cell takes part in nothing; Stage 266: nor in a part held off in it)
		}
		const CellState &state = world_.snapshot_cell(cell);
		// (Stage 53) a cell of nothing but wall (a vessel's ring of glass): no reaction has anything there, as the
		// loop below would find for each. (Stage 168) Known of the cell while its matter stays, and its remainders
		// cleared once
		const bool any = present(cell).matter;
		if (again && !any) {
			continue;
		}
		if (!any) {
			if (react_idle_[c] == 0) {
				for (size_t r = 0; r < reactions_.size(); ++r) {
					reaction_remainder_[c * reactions_.size() + r] = 0.0;
					nucleation_remainder_[c * reactions_.size() + r] = 0.0;
				}
				std::fill_n(remained_.begin() + static_cast<std::ptrdiff_t>(c * words), words, uint64_t{ 0 });
				react_idle_[c] = 1;
			}
			continue;
		}
		react_idle_[c] = 0; // (Stage 168: its remainders are its reactions' again)
		// (Stage 213, GAME_SPEC §7) The cell as the step began, kept once a reaction of it moves it: the rates of the
		// reactions after are read from it, and what each may take (its reactants, its affinity's end) from the cell as it
		// now stands. A cell's reactions go together over the step, not each after the last: read one after another, each
		// took its rate from a cell the reactions before it had already moved a whole step (salt on ice: the melting read a
		// brine a step saltier and led short steps' by half a step's dissolving, an error in proportion to the step)
		CellState began_state;
		Thermal began_thermal{};
		CellMixtures began_mix{};
		bool stepped = false;
		const auto keep_start = [&] {
			if (!again && !stepped) {
				began_state = state;
				began_thermal = thermal(cell);
				began_mix = mixtures(cell);
				stepped = true;
			}
		};
		// (Stage 525) the reactions that could have a rate here, by what the cell holds (a reaction that makes a species
		// of the cell's marks those that species is needed by), and those that carry a remainder, which is dropped where
		// they have none; asked again, those that asked to be. Every other has no rate and nothing carried
		std::vector<uint64_t> &could = could_rate_;
		if (again) {
			if (asked_again_.size() < (c + 1) * words) {
				continue;
			}
			could.assign(asked_again_.begin() + static_cast<std::ptrdiff_t>(c * words), asked_again_.begin() + static_cast<std::ptrdiff_t>((c + 1) * words));
		} else {
			rated_by_.mark(state.amount, could);
			for (size_t w = 0; w < words; ++w) {
				const uint64_t here = could[w];
				could[w] |= remained_[c * words + w];
				remained_[c * words + w] = here;
			}
		}
		// (Stage 567) asked again, the last first: each then sees what those after it did in the first pass and in this one
		// (salt in an ice bath sees the water the ice's second melting makes; else it lagged by that, the more the longer the step)
		std::vector<size_t> turns;
		if (again) {
			for (size_t r = next_bit(could.data(), reactions_.size(), 0); r < reactions_.size(); r = next_bit(could.data(), reactions_.size(), r + 1)) {
				turns.push_back(r);
			}
			std::reverse(turns.begin(), turns.end());
		}
		size_t turn = 0;
		const auto following = [&](size_t from) { return again ? (turn < turns.size() ? turns[turn++] : reactions_.size()) : next_bit(could.data(), reactions_.size(), from); };
		for (size_t r = following(0); r < reactions_.size(); r = following(r + 1)) {
			const Reaction &reaction = reactions_[r];
			const Kinetics &kinetics = reaction.kinetics();
			const bool surface = laws_[r]->surface; // (Stage 574: at a solid's surface, it bears nuclei)
			double &remainder = reaction_remainder_[c * reactions_.size() + r];
			double &nucleation_remainder = nucleation_remainder_[c * reactions_.size() + r];
			const double remainder_began = remainder, nucleation_began = nucleation_remainder; // (Stage 178: as this pass found them)
			const auto in = static_cast<size_t>(kinetics.in.index);
			const int64_t have = state.amount[in];
			// (Stage 87) a solution's rate is nought while a species it goes with is absent: no probe needed
			bool unordered = false;
			for (int32_t o = 0; o < kinetics.order_count; ++o) {
				const RateOrder &order = kinetics.orders[static_cast<size_t>(o)];
				unordered = unordered || (order.order > 0.0 && state.amount[static_cast<size_t>(order.species.index)] == 0);
			}
			// (Stage 532) A solid in its own melt is wet with it: its surface meets the liquid, whose evaporation is the
			// substance's way to the gas (at the melting point both have one vapour pressure). Dry, it gives its own
			const bool wet = own_liquid_[r] >= 0 && state.amount[static_cast<size_t>(own_liquid_[r])] > 0;
			// nothing of the solid, and nothing to nucleate it from: no probe needed. (Stage 425) A wall's deposit sublimes by the
			// wall's face to a gas (deposit_on_walls), never in the wall's own cell, which holds no gas
			if (unordered || wet || (kinetics.walls && have > 0 && wall_face(cell)) || (have == 0 && !(surface && kinetics.nucleation > 0.0 && feasible_extent(state, reaction.terms(), true) > 0))) {
				remainder = 0.0;
				nucleation_remainder = 0.0;
				continue;
			}
			const AffinityProbe probe(table, state, reaction.terms(), thermal(cell), &world_.meta(cell), mixtures(cell), rest_of(cell));
			double a = 0.0;
			const bool read = probe.at(0.0, a);
			if (!read || a == 0.0 || a != a) {
				if (two && !again && read && a == 0.0) {
					set_bit(&asked_again_[c * words], r); // (at its balance: once more after the heat)
				}
				remainder = 0.0;
				nucleation_remainder = 0.0;
				continue;
			}
			const bool forward = a > 0.0;
			const int64_t most = feasible_extent(state, reaction.terms(), forward);
			if (most == 0) { // nothing to go that way with (an absent crystal to dissolve)
				remainder = 0.0;
				nucleation_remainder = 0.0;
				continue;
			}
			std::optional<AffinityProbe> began_probe;
			double ra = a;
			if (stepped) {
				began_probe.emplace(table, began_state, reaction.terms(), began_thermal, &world_.meta(cell), began_mix, rest_of(cell));
				double b = 0.0;
				if (began_probe->at(0.0, b) && b == b && b != 0.0 && (b > 0.0) == forward) {
					ra = b;
				} else {
					began_probe.reset(); // (it turned since: as the cell now stands)
				}
			}
			const bool start_read = began_probe.has_value();
			const AffinityProbe &rp = start_read ? *began_probe : probe;
			const CellState &rs = start_read ? began_state : state;
			const Thermal &rth = start_read ? began_thermal : thermal(cell);
			const double rt = GAS_CONSTANT * rp.temperature();
			const double factor = 1.0 - exp(forward ? -ra / rt : ra / rt); // |f|
			double wanted = 0.0; // quanta of extent, in the direction of the affinity
			int64_t born = 0; // new particles: (Stage 125) a count, their own mass nought to a quantum
			rates::Sizes sizes; // (Stage 509) its sizes as the step began, and as its rate alone would leave them
			// (Stage 574) its law's extent over the step, and the nuclei it bears
			const rates::Law &law = *laws_[r];
			const rates::Ask ask{ .table = table,
				.state = rs,
				.reaction = reaction,
				.meta = &world_.meta(cell),
				.a = ra,
				.forward = forward,
				.temperature = rp.temperature(),
				.pressure = rth.pressure > 0.0 ? rth.pressure : world_.room_pressure(), // (Stage 111: a gas driver's)
				.factor = factor,
				// W/kg of its liquid: a stirrer's, and (Stage 92) the bubbles' the cell's reactions gave off last step
				.dissipation = law.surface ? dissipation_per_kg(table, rs, world_.meta(cell).stirring) + bubbles_stir(cell, bubbling_[c]) : 0.0,
				.salted = (world_.meta(cell).ideal & ideal_bit(Ideal::Concentrations)) == 0, // (Stage 386, K6)
				.breeds = !world_.ideal(Ideal::Secondary, cell), // (Stage 270, K4)
				.fast = equilibria_ };
			wanted = law.extent(ask, step_seconds_, &sizes);
			if (!front_shares_.empty()) {
				wanted *= front_share(c, r); // (Stage 1045: where its species lie apart, it goes on their overlap alone)
			}
			double per_second = 0.0;
			if (law.nuclei != nullptr && law.nuclei(ask, per_second)) {
				const double nuclei = std::max(per_second * step_seconds_ + nucleation_remainder, 0.0); // (Stage 585: the trapezoid's may be less)
				born = nuclei < 1e15 ? static_cast<int64_t>(nuclei) : 1000000000000000;
				nucleation_remainder = nuclei < 1e15 ? nuclei - static_cast<double>(born) : 0.0;
				// (Stage 270, K3 off) no barrier: nucleation at its limit, each quantum of the excess over what its crystals
				// grow a crystal of its own; the excess out at once, as the finest grains the world holds (a quantum each)
				if (ra > 0.0 && kinetics.nucleation > 0.0 && world_.ideal(Ideal::Barrier, cell)) {
					const int64_t over = reach(probe, forward, most);
					if (static_cast<double>(over) > wanted) {
						born += over - static_cast<int64_t>(wanted);
						wanted = static_cast<double>(over);
						nucleation_remainder = 0.0;
					}
				}
			} else if (law.nuclei != nullptr) {
				nucleation_remainder = 0.0;
			}
			// (Stage 533) what a gas's first-order burning asks of the gas held, for its mouth (burned_in): past all of it, how fast
			if (surface && !again && forward && kinetics.driver.index >= 0 && kinetics.driver_order == 1.0 && table.species(kinetics.driver).phase == Phase::Gas && wanted > 0.0) {
				burn_asked_.push_back(BurnAsked{ static_cast<int32_t>(c), static_cast<int32_t>(r), kinetics.driver.index, wanted });
			}
			const bool corrected = guide_limits_.rate > 0.0; // (Stage 175: rates read at both ends of the step)
			if (!corrected && (remainder > 0.0) != forward) {
				remainder = 0.0;
			}
			if ((wanted != 0.0 || born > 0) && c < guide_rated_.size()) {
				guide_rated_[c] = 1; // (Stage 161: the guide's: a rate read this cell)
				// (Stage 166) and its gas, where the reaction has one: its affinity, its orders
				for (const Term &term : reaction.terms()) {
					if (table.species(term.species).phase == Phase::Gas && c < guide_rated_gas_.size()) {
						guide_rated_gas_[c] = 1;
					}
				}
			}
			// (Stage 567, GAME_SPEC §7) One whose rate, held over the step, would take it a good part of the way to its
			// balance (a tenth of its affinity gone) goes there as it nears it: with k = wanted / (b0 h), what its law asks of
			// what it is behind by as the step begins, b0 e^-kh of that is left, and of what the reactions before it put it
			// behind by over the step (far - b0), the lag's share. What the step's heat adds is taken after it, always. Asked
			// the whole of its rate and cut at its balance, ice in a salted bath asked three times its way there, was cut and
			// melted again after the heat; the next step began near its balance, was not cut, and left all its heat for the
			// one after: the bath went to and fro between two states
			if (two && !again && corrected && born == 0 && wanted >= 1.0 && a - a == 0.0) {
				const double share = std::min(std::fabs(ra / a), 1.0); // (b0 of the way there is now: its rate is read as the step began)
				const double held = std::min(wanted / share, static_cast<double>(most));
				double then = 0.0;
				if (!probe.at(forward ? held : -held, then) || (forward ? then : -then) < NEARS_ITS_BALANCE * std::fabs(a)) {
					const int64_t way = reach(probe, forward, most);
					if (way > 0 && way < most) {
						const double behind = share * static_cast<double>(way), x = wanted / behind;
						// (its rate half way there, of what it is now)
						double middle = 0.0;
						const double now_rate = 1.0 - exp(-std::fabs(a) / rt);
						const double half = probe.at(forward ? 0.5 * static_cast<double>(way) : -0.5 * static_cast<double>(way), middle) && now_rate > 0.0 ? (1.0 - exp(-std::fabs(middle) / rt)) / now_rate : 1.0;
						// (what it is still behind by once this pass is done)
						const double left = behind * still_behind(x, half) + (static_cast<double>(way) - behind) * lagging(x);
						const double goes = static_cast<double>(way) - left;
						if (x >= PAST_ITS_BALANCE && std::fabs(goes - std::min(wanted, static_cast<double>(way))) > 1e-3 * static_cast<double>(way)) { // (else its rate's own step is its way: it slows at no more than its last)
							wanted = goes;
							set_bit(&asked_again_[c * words], r);
							left_before_[c * reactions_.size() + r] = forward ? left : -left;
						}
					}
				}
			}
			if (again) {
				// (Stage 178) It stood at its balance as the step began, and the step's heat moved its balance away from
				// it: by `far`, the extent to its affinity's end as the cell now stands. That did not happen at once but
				// over the step, and the reaction followed it at its rate. For a balance moving steadily, v = far / h,
				// and a rate in proportion to what the reaction is behind by, k = wanted / (far h) (what its law asks of
				// the whole of `far` over the step), what it takes is far (1 - (1 - e^-x) / x), x = wanted / far: all
				// of `far` where it is fast against the step, half of what its rate asks where it is slow (it was behind
				// by half of `far` on average). Asked the whole of its rate at the end's imbalance, the bath's melting
				// led short steps' by half a step's where it had lagged by one.
				const int64_t far = reach(probe, forward, most);
				const auto nearing = left_before_.find(c * reactions_.size() + r);
				if (nearing != left_before_.end() && far > 0 && wanted > 0.0) {
					// (Stage 567) it has had its step: what came since, the heat's, less its lag; what it left then stays left
					const double still = (nearing->second > 0.0) == forward ? std::fabs(nearing->second) : 0.0;
					wanted = std::max((static_cast<double>(far) - still) * (1.0 - lagging(wanted / static_cast<double>(far))), 0.0);
				} else if (far > 0 && wanted > 0.0) {
					// (what it was behind by as the step began, the same way: it took nothing then for its rate, not for
					// want of a way to go. b' = v - k b from b0, v h = far - b0: it takes far - b(h))
					const auto before = behind_before_.find(c * reactions_.size() + r);
					const double behind = before != behind_before_.end() && (before->second > 0) == forward ? std::min(std::fabs(static_cast<double>(before->second)), static_cast<double>(far)) : 0.0;
					const double x = wanted / static_cast<double>(far), came = static_cast<double>(far) - behind;
					wanted = static_cast<double>(far) - (came * lagging(x) + behind * exp(-x));
				} else {
					wanted = 0.0;
				}
				if (took_before_.find(c * reactions_.size() + r) != took_before_.end()) {
					born = 0; // (cut at its end before the heat: its nuclei were that asking's)
					nucleation_remainder = nucleation_began;
				}
			}
			double total = (forward ? wanted : -wanted) + remainder;
			// (Stage 175) what is carried against the direction is the last step's correction (its driver fell over the
			// step), or under a quantum of the other direction's: it takes from what this step asks, to nothing at most
			if (corrected && total != 0.0 && (total > 0.0) != forward) {
				total = 0.0;
			}
			// toward zero; (Stage 567) past what a whole holds, the most it holds that way, which the feasible extent then cuts (it was
			// nought: a first crystal's growth asked 1.5e20 quanta of a tube of cyclohexane, took none, and it never froze)
			int64_t whole = total != total ? 0 : total >= 9.0e18 ? INT64_C(9000000000000000000) : total <= -9.0e18 ? -INT64_C(9000000000000000000) : static_cast<int64_t>(total);
			remainder = total - static_cast<double>(whole);
			// (Stage 125) a nucleus is a count, its own mass far under a quantum: where the solid is absent its first
			// nuclei bring its first quantum (the world holds no particles of a solid it has none of)
			const int64_t first = born > 0 && have == 0 ? 1 : 0;
			int64_t size = (forward ? whole : -whole) + first;
			const int64_t asked = size;
			if (size > most) {
				size = most;
				remainder = 0.0;
			}
			// (Stage 130) a rated reaction, as a fast one (Stage 85), carries no solution past the activity model's range: a
			// crystal dissolving into the last trace of a liquid went on into its own water of crystallisation, the
			// solution tens of mol/kg, where the activities are no function of anything
			if (size > 0) {
				const int64_t ranged = mixtures(cell).ionic > MOST_IONIC_STRENGTH ? (strengthens(table, reaction.terms(), forward) ? 0 : size)
																				  : within_range(table, mixtures(cell), reaction.terms(), forward, size);
				if (ranged < size) {
					size = ranged;
					remainder = 0.0;
				}
			}
			int64_t reached = reach(probe, forward, size);
			if (reached == 0 && size > 0 && (a == HUGE_VAL || a == -HUGE_VAL)) {
				reached = settled_reach(cell, reaction, forward, size, state); // (Stage 256: its balance inside its first quantum)
			}
			// (Stage 582) what it makes is absent, and its balance lies inside its first quantum (a metal at a room's
			// temperature would melt e^-40 of itself): it stands there and took nothing; no rate's step was held short, and
			// its cell's step is its other reactions' (zinc's displacing iron, stirred, was judged by the iron's amount)
			const bool balanced = reached == 0 && size > 0 && (a == HUGE_VAL || a == -HUGE_VAL);
			if (reached < size) {
				size = reached;
				remainder = 0.0;
				if (two && !again && size > 0 && born == 0) { // (Stage 178: cut at its affinity's end: once more after the heat)
					set_bit(&asked_again_[c * words], r);
					took_before_[c * reactions_.size() + r] = forward ? size : -size;
				}
			}
			const bool drained = size < asked && !balanced; // (Stage 463: held by what the cell held of a species, or by its affinity's end)
			size_t held_at = SIZE_MAX;
			if (balanced && size == 0) {
				// (Stage 582: at its balance; its cell's step is its other reactions')
			} else if (size < asked) {
				if (guiding_) { // (Stage 117) held short of what its rate asked, by what the cell holds or its affinity's end
					Short x{ static_cast<int32_t>(c), static_cast<int32_t>(r), asked, size, asked > most };
					held_at = held_.size();
					// (Stage 256) what ran out: a liquid's trace of its cell (the guide's `trace`) is held by the cell's
					// measure, as the guide holds it (guide_after), and no shorter step reads it better. Not a solid's:
					// a crystal used up in a long step leaves its salt to nucleate again
					if (x.used_up && guide_limits_.trace > 0.0) {
						double least = HUGE_VAL;
						int32_t ran_out = -1;
						for (const Term &term : reaction.terms()) {
							const auto at = static_cast<size_t>(term.species.index);
							if (forward == (term.nu < 0) && at < state.amount.size()) {
								const double times = static_cast<double>(state.amount[at]) / std::fabs(static_cast<double>(term.nu));
								ran_out = times < least ? term.species.index : ran_out;
								least = std::min(least, times);
							}
						}
						const Phase phase = ran_out >= 0 ? table.species(SpeciesId{ ran_out }).phase : Phase::Aqueous;
						if (phase == Phase::Liquid) {
							int64_t whole_cell = 0;
							for (const int64_t n : state.amount) {
								whole_cell += n;
							}
							x.trace = static_cast<double>(state.amount[static_cast<size_t>(ran_out)]) < guide_limits_.trace * static_cast<double>(whole_cell);
						}
					}
					held_.push_back(x);
				}
				guide_short_[c] = 1; // (Stage 175: its step was not its rate's)
			} else if (again) {
				guide_short_[c] = guide_short_[c] != 0 || size > 0 ? 1 : 0; // (Stage 178: a balance followed, no rate's own step: its cell keeps the share)
			} else if (left_before_.find(c * reactions_.size() + r) != left_before_.end()) {
				guide_short_[c] = 1; // (Stage 567: a balance neared, no rate's own step)
			} else if (corrected && (wanted != 0.0 || born > 0) && !(two && size == 0 && born == 0 && factor < 1e-6)) { // (what is asked again is not this pass's to measure)
				// (Stage 175) it takes what its rate asks: what the step holds of it, as it begins
				RateBegan began;
				began.cell = static_cast<int32_t>(c);
				began.reaction = static_cast<int32_t>(r);
				began.wanted = forward ? wanted : -wanted;
				if (rate_driver(cell, r, began.forward, began.driver, began.nuclei, start_read ? &began_state : nullptr, start_read ? &began_thermal : nullptr, start_read ? &began_mix : nullptr) &&
						began.forward == forward) {
					guide_rates_.push_back(began);
				} else {
					guide_short_[c] = 1;
				}
			}
			if (size == 0) {
				if (surface && born > 0 && have > 0) { // (Stage 125) nuclei alone: more particles of what is there
					keep_start();
					bear(cell, kinetics.in, born);
				}
				// (Stage 178) It took nothing, and stands at its balance (its affinity's factor under a millionth: ice in a
				// bath at its melting point): asked once more after the heat, which is then its step. What this pass
				// carried of it under a quantum is put back, or it would be carried twice a step. (A reaction far from
				// its balance and merely slow is no such: its step is this one.)
				if (two && !again && born == 0 && factor < 1e-6) {
					set_bit(&asked_again_[c * words], r);
					remainder = remainder_began;
					nucleation_remainder = nucleation_began;
					const int64_t behind = reach(probe, forward, most); // (what it is behind by, which its second asking takes at its rate)
					if (behind > 0) {
						behind_before_[c * reactions_.size() + r] = forward ? behind : -behind;
					}
				}
				continue;
			}
			// Particles (the world keeps a solid that appears as one lump): the
			// new nuclei are particles, and a solid made from a solid keeps its
			// grains (CuO from malachite).
			const int64_t grains = table.species(kinetics.in).phase == Phase::Solid ? state.particles[in] : 0;
			const int64_t had = state.amount[in]; // (Stage 490: what its grains held before it grew)
			Grades sizes_now = !sizes.after.empty() ? grades_of(state, kinetics.in) : Grades{}; // (Stage 509)
			std::array<bool, MAX_TERMS> appears{};
			for (size_t t = 0; t < reaction.terms().size(); ++t) {
				const Term &term = reaction.terms()[t];
				appears[t] = (forward ? term.nu > 0 : term.nu < 0) && state.amount[static_cast<size_t>(term.species.index)] == 0;
			}
			const Grades sizes_were = !surface && grains > 0 && !state.grades.empty() && graded(state, kinetics.in) ? grades_of(state, kinetics.in) : Grades{}; // (Stage 509)
			keep_start();
			const Refusal refused = transform(cell, reaction, forward ? size : -size);
			CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
			if (!front_shares_.empty() && forward) {
				use_fronts(c, r, size);
			}
			const auto marks = [&](SpeciesId made) { // (Stage 525: what it made, others may go by)
				if (!again) {
					rated_by_.mark(static_cast<size_t>(made.index), could.data());
					rated_by_.mark(static_cast<size_t>(made.index), &remained_[c * words]);
				}
			};
			for (const Term &term : reaction.terms()) {
				marks(term.species);
				const int32_t made = forward ? term.nu : -term.nu;
				if (made > 0 && table.species(term.species).phase == Phase::Gas) {
					gas_made += static_cast<double>(made) * static_cast<double>(size) * MOL_PER_QUANTUM;
				}
			}
			if (surface) {
				// (Stage 509) its sizes as its rate moved each, by the share of it that came about
				bool same = !sizes_now.empty() && sizes_now.size() == sizes.before.size() && sizes.change > 0.0 && state.amount[in] > 0;
				for (size_t k = 0; k < sizes_now.size() && same; ++k) {
					same = sizes_now[k].count == sizes.before[k].count;
				}
				if (same) {
					const double of = std::fabs(static_cast<double>(state.amount[in] - had)) / sizes.change;
					for (size_t k = 0; k < sizes_now.size(); ++k) {
						sizes_now[k].quanta = std::max(sizes_now[k].quanta + of * (sizes.after[k].quanta - sizes.before[k].quanta), 0.0);
					}
					world_.set_grades(cell, kinetics.in, sizes_now);
				}
				if (born > 0 && state.amount[in] > 0) {
					if (grains > 0) {
						bear(cell, kinetics.in, born);
					} else {
						world_.set_particles(cell, kinetics.in, grains + born);
					}
				} else if (born > 1 && world_.ideal(Ideal::Barrier, cell)) {
					world_.set_particles(cell, kinetics.in, born); // (Stage 270, K3 off: its first crystals, each its own grain)
				}
				// (Stage 71) a solid with a grain grows as a mush of crystals no larger than it (ice's dendrites in a
				// supercooled liquid). (Stage 490) What it grew fills its grains up to that size first; only what is
				// over is new crystals of it, and its grains' count is the equal spheres' that have the area the old
				// grains and the new crystals have together: crushed ice a few micrograms of frost settle on keeps its
				// pieces (it was all counted again as crystals of the grain, its area some forty times larger); a
				// supercooled liquid freezing from its first nucleus is its mush, as before
				const SpeciesDef &solid = table.species(kinetics.in);
				// (Stage 533) New crystals start in a fluid. What another solid gives back of it (a metal's from its nitride, past
				// the nitride's balance) comes on the grains there are, as its rate has it: counted as new crystals, a balance
				// passed to and fro made more grains a step, the more the longer the step
				const bool from_solid = grains > 0 && std::any_of(reaction.terms().begin(), reaction.terms().end(), [&](const Term &t) {
					return (forward ? t.nu < 0 : t.nu > 0) && table.species(t.species).phase == Phase::Solid && !table.species(t.species).wall;
				});
				if (!from_solid && forward == (reaction.nu(kinetics.in) > 0) && solid.grain > 0.0 && solid.molar_volume > 0.0) {
					const double per = MOL_PER_QUANTUM * solid.molar_volume, crystal = 0.5235987755982988 * solid.grain * solid.grain * solid.grain;
					const double volume = static_cast<double>(world_.amount(cell, kinetics.in).quanta) * per;
					const double before = static_cast<double>(had > 0 ? had : 0) * per;
					const int64_t now = world_.particles(cell, kinetics.in);
					const double count = static_cast<double>(now > 0 ? now : 1);
					const double over = volume - std::max(before, count * crystal); // (what its grains cannot hold at the grain's size)
					if (over > 0.0) {
						// areas over (36 pi)^(1/3): equal spheres N^(1/3) V^(2/3); spheres of diameter D, 6 V / (D (36 pi)^(1/3))
						const double held = volume - over;
						const double area = cbrt(count) * cbrt(held * held) + 6.0 * over / (solid.grain * 4.835975862049409);
						const double needed = area * area * area / (volume * volume);
						if (needed > static_cast<double>(now) && needed < 1e15) {
							world_.set_particles(cell, kinetics.in, static_cast<int64_t>(needed) + 1);
						}
					}
				}
				// (Stage 92) another solid it makes (copper put out of its solution on zinc) comes as grains no larger
				// than its own, as a precipitate comes: a spongy deposit, not one lump
				for (size_t t = 0; t < reaction.terms().size(); ++t) {
					const Term &term = reaction.terms()[t];
					const SpeciesDef &made = table.species(term.species);
					if (term.species == kinetics.in || !(forward ? term.nu > 0 : term.nu < 0) || made.phase != Phase::Solid || made.wall ||
							!(made.grain > 0.0) || !(made.molar_volume > 0.0)) {
						continue;
					}
					const double volume = static_cast<double>(world_.amount(cell, term.species).quanta) * MOL_PER_QUANTUM * made.molar_volume;
					const double needed = volume / (0.5235987755982988 * made.grain * made.grain * made.grain);
					const int64_t now = world_.particles(cell, term.species);
					if (needed > static_cast<double>(now) && needed < 1e15) {
						world_.set_particles(cell, term.species, static_cast<int64_t>(needed) + 1);
					}
				}
			} else if (grains > 0) {
				for (size_t t = 0; t < reaction.terms().size(); ++t) {
					const SpeciesDef &def = table.species(reaction.terms()[t].species);
					if (appears[t] && def.phase == Phase::Solid && !def.wall) {
						world_.set_particles(cell, reaction.terms()[t].species, grains);
						if (!sizes_were.empty()) { // (Stage 509: and their sizes)
							world_.set_grades(cell, reaction.terms()[t].species, sizes_were);
						}
					}
				}
			}
			if (drained && !again) {
				const int64_t more = buffered_take(cell, reaction, forward, asked, size);
				if (more > 0 && held_at < held_.size()) {
					held_[held_at].took += more;
					if (held_[held_at].took >= asked) {
						held_.erase(held_.begin() + static_cast<std::ptrdiff_t>(held_at));
					}
				}
			}
		}
		// (Stage 92) the gas the cell's reactions made rises through its liquid as bubbles: their buoyancy's power per kg
		// of the liquid is g u (a bubble column's), u the gas's volume flux at the room's pressure over the vessel's
		// cross-section (its column's; else its liquid's volume to the 2/3); it stirs transport to a surface next step
		if (gas_made > 0.0) {
			const CellState &now = world_.snapshot_cell(cell);
			double liquid_kg = 0.0;
			for (size_t s = now.amount.first(); s < now.amount.size(); s = now.amount.after(s)) {
				const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
				if (now.amount[s] > 0 && (def.phase == Phase::Liquid || def.phase == Phase::Aqueous)) {
					liquid_kg += static_cast<double>(now.amount[s]) * MOL_PER_QUANTUM * static_cast<double>(table.molar_mass_ug(SpeciesId{ static_cast<int32_t>(s) })) * 1e-9;
				}
			}
			double area = 0.0, field = STANDARD_GRAVITY;
			for (const Column &col : columns_) {
				const auto at = std::find(col.cells.begin(), col.cells.end(), cell);
				if (at != col.cells.end()) {
					const CellMeta &top = world_.meta(col.top);
					area = top.column_area;
					field = top.field;
					if (top.field_gradient != 0.0) { // (Stage 420) the field halfway up their rise, from the cell's middle
						std::vector<double> bottom, high;
						column_spans(col, bottom, high);
						const size_t i = static_cast<size_t>(at - col.cells.begin());
						field = field_at(top, 0.5 * (high[0] - 0.5 * (bottom[i] + high[i])));
					}
				}
			}
			if (!(area > 0.0) && liquid_kg > 0.0) {
				area = cbrt(liquid_kg * 1e-3 * liquid_kg * 1e-3); // (a litre a kg)
			}
			double kelvin = 0.0;
			if (liquid_kg > 0.0 && area > 0.0 && temperature(cell, kelvin)) {
				const double flux = gas_made * GAS_CONSTANT * kelvin / world_.room_pressure() / step_seconds_; // m^3/s (at the room's)
				bubbles[c] += field * flux / area; // (Stage 420: the column's field)
			}
		}
	}
	if (again || !two) {
		bubbling_ = bubbles_next_; // (the step's rated reactions are done)
	}
}

// (Stage 175, GAME_SPEC §7) the rated reactions that took what their rates asked, read again as the step ends
void Simulation::close_rates() {
	if (!(guide_limits_.rate > 0.0)) {
		return;
	}
	for (RateBegan &began : guide_rates_) {
		const auto c = static_cast<size_t>(began.cell), r = static_cast<size_t>(began.reaction);
		bool forward = true;
		double driver = 0.0, nuclei = 0.0;
		began.closed = rate_driver(CellId{ began.cell }, r, forward, driver, nuclei);
		if (!began.closed) {
			continue;
		}
		began.ended = forward == began.forward ? driver : -driver;
		began.ended_nuclei = nuclei;
		// the trapezoid's extent less the step's own: half the driver's change of what was asked (a driver that turned
		// counts as none; one that grew past threefold as threefold: a step that far off is the guide's to shorten)
		const size_t slot = c * reactions_.size() + r;
		if (began.driver > 0.0 && began.wanted != 0.0 && slot < reaction_remainder_.size()) {
			const double ratio = std::clamp(began.ended / began.driver, 0.0, 3.0);
			reaction_remainder_[slot] += began.wanted * (ratio - 1.0) / 2.0;
			set_bit(&remained_[c * rated_by_.words], r);
		}
		// (Stage 585) its nuclei alike: the step bore its rate as it began over the step, the trapezoid half the
		// change of it more (a rate past threefold its first as threefold; one from nothing, half of what it came to)
		if (slot < nucleation_remainder_.size() && (began.nuclei > 0.0 || nuclei > 0.0)) {
			const double to = began.nuclei > 0.0 ? std::min(nuclei, 3.0 * began.nuclei) : nuclei;
			nucleation_remainder_[slot] += (to - began.nuclei) * step_seconds_ / 2.0;
		}
	}
}

// Heat conduction (GAME_SPEC §5). Each open edge with a conductance relaxes
// its two cells toward each other by the exact solution of the two-body
// problem over the step:
//
//   Q = Ceff (Ta - Tb) (1 - e^(-UA h / Ceff)),   Ceff = Ca Cb / (Ca + Cb)
//
// (a reservoir's capacity is infinite: Ceff is the other cell's). The edges
// are relaxed in index order, each from the state the previous one left: any
// conductance and any step are stable, and each application moves heat from
// the hotter cell to the colder (T1) without passing their common temperature.
//
// Q becomes whole quanta through the edge's carried remainder. The remainder
// is dropped when the temperature difference changes sign, and the transfer
// is capped at the whole quanta of Ceff (Ta - Tb), the heat that would
// equalise the pair; below one quantum of that, nothing moves and nothing is
// carried, so a world at rest stays bit-identical (D3).
// Heat conduction (GAME_SPEC §5; Stage 116: the network at once, exactly, at any step's length). The open edges with a
// conductance and a temperature at both ends make a linear network over the step, C dT/dt = -K T + r, its heat
// capacities and conductances as the step begins and a reservoir's temperature fixed: a network of one or two cells in
// closed form, exactly; one of up to 64 by backward Euler over the step and its halves, extrapolated (second order,
// what is fast settling to where the slow parts hold it at any length), each solve direct and free of differences of
// large terms; a larger one, or one whose solution would pass its extremes or make less entropy than nothing, edge by
// edge, each pair relaxed exactly toward its own mean in turn (as conduction was before). Each edge moves G times its difference's integral over the step, so a cell's change is the sum of
// its edges', each a whole number of quanta (what is under one carried).
// (Stage 692) the heat solve takes the walls' faces about their mean temperatures again while they move more than this
// share of what drives their vapour (its dew point's distance), or this many kelvins, at most so many times
static constexpr double WALL_HEAT_HOLDS = 0.01, WALL_HEAT_LEAST = 1e-6;
static constexpr int WALL_HEAT_PASSES = 6;

void Simulation::conduct_heat() {
	// (Stage 178) with the shares foretold; and where a share misled (below), without it
	if (!conduct_heat_once()) {
		const bool done = conduct_heat_once();
		CHEM_ASSERT(done, "the heat solve with nothing foretold moves its heat");
		(void)done;
	}
}

bool Simulation::conduct_heat_once() {
	const std::span<const Edge> edges = world_.edges();
	sourced_.clear(); // (Stage 615)
	sources_.clear();
	heat_mean_.clear(); // (Stage 692)
	wall_gas_.clear();
	vapour_heat_.clear();
	dews_.clear();
	heat_began_.clear();
	heat_remainder_.resize(edges.size(), 0.0);
	const double h = step_seconds_;
	std::vector<double> heat(edges.size(), 0.0); // J along each edge, a to b
	// the nodes: each cell with a temperature on an edge that conducts; a reservoir's temperature fixed
	const auto cells = static_cast<size_t>(world_.cell_count());
	std::vector<int32_t> node(cells, -2); // -2 unseen, -1 a reservoir or no temperature, else its index
	std::vector<double> c, t0;
	std::vector<int32_t> cell_of; // each node's cell
	std::vector<double> fixed_t(cells, 0.0);
	std::vector<char> fixed(cells, 0);
	const auto see = [&](CellId id) {
		int32_t &n = node[static_cast<size_t>(id.index)];
		if (n != -2) {
			return n;
		}
		const CellMeta &m = world_.meta(id);
		if (m.reservoir) {
			fixed[static_cast<size_t>(id.index)] = 1;
			fixed_t[static_cast<size_t>(id.index)] = m.reservoir_temperature;
			return n = -1;
		}
		const Thermal st = thermal(id);
		if (!st.defined || !(st.heat_capacity > 0.0)) {
			return n = -1; // a cell without a temperature conducts nothing (T3 reports it)
		}
		n = static_cast<int32_t>(c.size());
		// (Stage 178) with the share of its heat its transforms hid in the last step: a cell at a phase change keeps its
		// temperature as heat comes, and the solve takes it so (the bound below is by its own state, as it was)
		const auto at = static_cast<size_t>(id.index);
		c.push_back(at < hides_.size() && hides_[at] > 0.0 ? st.heat_capacity / (1.0 - hides_[at]) : st.heat_capacity);
		t0.push_back(st.temperature);
		cell_of.push_back(id.index);
		return n;
	};
	struct Link {
		size_t edge;
		int32_t a, b; // nodes, or -1 for a reservoir's end (its temperature `ta`, `tb`)
		double g, ta, tb;
		double d = 0.0; // (Stage 692) K: its heat a to b is g (T_a - T_b + d), a wall's vapour carried between two walls of one gas
	};
	std::vector<Link> links;
	for (size_t i = 0; i < edges.size(); ++i) {
		const Edge &edge = edges[i];
		if (!edge.open || !(edge.conductance > 0.0) || world_.held_off(Process::Heat, edge)) {
			continue;
		}
		const int32_t a = see(edge.a), b = see(edge.b);
		const bool fa = fixed[static_cast<size_t>(edge.a.index)] != 0, fb = fixed[static_cast<size_t>(edge.b.index)] != 0;
		if ((a < 0 && !fa) || (b < 0 && !fb)) {
			continue;
		}
		if (fa && fb) {
			heat[i] = edge.conductance * (fixed_t[static_cast<size_t>(edge.a.index)] - fixed_t[static_cast<size_t>(edge.b.index)]) * h; // between two reservoirs
			continue;
		}
		links.push_back(Link{ i, a, b, edge.conductance, fa ? fixed_t[static_cast<size_t>(edge.a.index)] : 0.0, fb ? fixed_t[static_cast<size_t>(edge.b.index)] : 0.0 });
	}
	// (Stage 692) the walls' faces' vapour, as links of their own (plan_wall_heat), about the cells' temperatures as the
	// step began, then again about their means over it until those hold: past the edges' own in `heat`, no edge's. Each
	// face's wall and gas a node, whether the face conducts or not
	FaceList faces;
	const bool walled = !world_.links(LinkKind::Wall).empty() && !(faces = list_faces()).by_gas.empty();
	if (walled) {
		for (const auto &[gas_index, list] : faces.by_gas) {
			see(CellId{ gas_index });
			for (const int32_t at : list) {
				see(edges[static_cast<size_t>(at)].a);
			}
		}
	}
	const size_t n = c.size();
	if (n > 0 && (!links.empty() || walled)) {
		const size_t real_links = links.size();
		std::vector<double> guess, extra(n, 0.0); // extra: J over the step, a face's heat of its own
		std::vector<WallHeat> planned;
		if (walled) {
			guess.assign(cells, 0.0);
			for (size_t u = 0; u < n; ++u) {
				guess[static_cast<size_t>(cell_of[u])] = t0[u];
			}
			heat_began_ = guess;
		}
		const auto plan = [&](int pass) {
			links.resize(real_links);
			std::fill(extra.begin(), extra.end(), 0.0);
			if (!walled) {
				return;
			}
			plan_wall_heat(faces, guess, heat_began_, pass == 0, planned);
			for (const WallHeat &p : planned) {
				const int32_t to = node[static_cast<size_t>(p.to)], from = p.from >= 0 ? node[static_cast<size_t>(p.from)] : -1;
				if (to < 0 || (p.from >= 0 && from < 0)) {
					continue;
				}
				const size_t edge = edges.size() + (links.size() - real_links);
				// (a dew point past a hundred kelvin of it, a slope of nothing: a heat of its own, taken again about the next mean)
				const bool linked = p.g > 0.0 && std::fabs(p.p) < 100.0 * p.g;
				if (from < 0) {
					if (linked) {
						links.push_back(Link{ edge, to, -1, p.g, 0.0, guess[static_cast<size_t>(p.to)] + p.p / p.g });
					} else {
						extra[static_cast<size_t>(to)] += p.p * h;
					}
				} else if (linked) {
					links.push_back(Link{ edge, from, to, p.g, 0.0, 0.0, p.p / p.g - (guess[static_cast<size_t>(p.from)] - guess[static_cast<size_t>(p.to)]) });
				} else {
					extra[static_cast<size_t>(to)] += p.p * h;
					extra[static_cast<size_t>(from)] -= p.p * h;
				}
			}
		};
		// the networks: nodes joined by links between them (a reservoir joins nothing)
		std::vector<int32_t> root(n);
		std::vector<size_t> size(n, 0);
		std::vector<double> ts, source, f0, diag, moved, ended;
		std::vector<std::vector<size_t>> by, nodes_of;
		const auto find = [&](int32_t k) {
			while (root[static_cast<size_t>(k)] != k) {
				root[static_cast<size_t>(k)] = root[static_cast<size_t>(root[static_cast<size_t>(k)])];
				k = root[static_cast<size_t>(k)];
			}
			return k;
		};
		for (int pass = 0;; ++pass) {
			plan(pass);
			sources_.clear();
			sourced_.clear();
			for (size_t k = 0; k < n; ++k) {
				root[k] = static_cast<int32_t>(k);
			}
			for (const Link &l : links) {
				if (l.a >= 0 && l.b >= 0) {
					const int32_t x = find(l.a), y = find(l.b);
					if (x != y) {
						root[static_cast<size_t>(std::max(x, y))] = std::min(x, y);
					}
				}
			}
			std::fill(size.begin(), size.end(), 0);
			for (size_t k = 0; k < n; ++k) {
				++size[static_cast<size_t>(find(static_cast<int32_t>(k)))];
			}
			// (Stage 483) The heat a cell's rated reactions released this step (react() ran before the heat) is released
			// over the step, as their extents are integrated over it, not all as it began: the solve starts each such cell
			// at its temperature without that heat (`ts`) and takes the heat as a source over the step. A flame's zone,
			// 0.028 J/K burning 83 W, stood 7.6 K cooler for each 1/240 s of its step with the heat all at the start, and
			// what it gave the flask with it (docs/TDD_483_COMBUSTION_FLAME.md). `t0` stays each cell's own temperature.
			ts = t0;
			source.assign(n, 0.0); // source: J over the step
			if (flows_.reactions > 0 && !reactions_.empty()) {
				const SpeciesTable &table = world_.species();
				for (size_t u = 0; u < n; ++u) {
					const auto at = static_cast<size_t>(cell_of[u]);
					// (Stage 514) a burner's feed has burned in it: that heat, all of it, over the step (its extents' is the same)
					if (at < fed_.size() && fed_[at] != 0.0) {
						const double capacity = thermal(CellId{ cell_of[u] }).heat_capacity;
						if (capacity > 0.0 && t0[u] - fed_[at] / capacity > 0.0) {
							source[u] = fed_[at];
							ts[u] = t0[u] - fed_[at] / capacity;
							sources_.emplace_back(cell_of[u], fed_[at]);
						}
						continue;
					}
					// (a passing cell's alone: a cell the guide measures holds its step to what its reactions change of it, its
					// heat a step small; a passing cell's step is not held to it. Every golden record was measured both ways:
					// docs/TDD_483_COMBUSTION_FLAME.md. And a cell at a phase change, its hidden heat foretold, is left as it was:
					// the solve's capacity C / (1 - share) already takes what its reactions take of the step's heat)
					// (Stage 615) And in a cell the guide measures, the heat of its rated reactions far from their balance
					// (FAR_FROM_BALANCE): a source whatever the step's heat does to their balance, which the solve takes as it
					// takes a flame's. A phase change, a balance a rated reaction follows, is left as it was: its extent follows
					// the heat, and the guide weighs what it hid. A crucible's burning magnesium, its contents within kelvins of
					// their walls, held the guide to 1/240 s for its last minute before the flare by heat the solve never saw
					// (docs/TDD_615_A_SOURCE_IN_THE_SOLVE.md)
					const bool passing = world_.meta(CellId{ cell_of[u] }).passing;
					if (size[static_cast<size_t>(find(static_cast<int32_t>(u)))] > 64 || at >= flowed_.size() || flowed_[at] == 0 || at >= flows_.extent.size() || (at < hides_.size() && hides_[at] > 0.0)) {
						continue;
					}
					double released = 0.0; // J
					const SparseCounts &went = flows_.extent[at];
					for (size_t r = went.first(); r < reactions_.size() && r < went.size(); r = went.after(r)) {
						const int64_t extent = went[r];
						double enthalpy = 0.0; // J/mol of extent, at the cell's temperature
						for (const Term &term : reactions_[r].terms()) {
							const SpeciesDef &def = table.species(term.species);
							enthalpy += static_cast<double>(term.nu) * (def.hf + def.cp * (t0[u] - T0));
						}
						if (!passing) {
							bool defined = true;
							const double a = affinity(table, world_.snapshot_cell(CellId{ cell_of[u] }), reactions_[r].terms(), t0[u], defined, &world_.meta(CellId{ cell_of[u] }));
							if (!defined || !std::isfinite(a) || std::fabs(a) < FAR_FROM_BALANCE * GAS_CONSTANT * t0[u]) {
								continue;
							}
						}
						released -= enthalpy * static_cast<double>(extent) * MOL_PER_QUANTUM;
					}
					const double capacity = thermal(CellId{ cell_of[u] }).heat_capacity;
					if (released != 0.0 && capacity > 0.0 && t0[u] - released / capacity > 0.0) {
						source[u] = released;
						ts[u] = t0[u] - released / capacity;
						sources_.emplace_back(cell_of[u], released);
						if (!passing) {
							if (sourced_.empty()) {
								sourced_.assign(cells, 0.0);
							}
							sourced_[at] = released;
						}
					}
				}
			}
			// f0 = -K T0 + r: each node's flow as the step begins (W); the diagonal of K, each node's conductances
			f0.assign(n, 0.0);
			diag.assign(n, 0.0);
			for (size_t u = 0; u < n; ++u) {
				f0[u] = (source[u] + extra[u]) / h; // (Stage 692: and a face's heat of its own)
			}
			for (const Link &l : links) {
				const double ta = l.a >= 0 ? ts[static_cast<size_t>(l.a)] : l.ta, tb = l.b >= 0 ? ts[static_cast<size_t>(l.b)] : l.tb;
				const double q = l.g * (ta - tb + l.d);
				if (l.a >= 0) {
					f0[static_cast<size_t>(l.a)] -= q;
					diag[static_cast<size_t>(l.a)] += l.g;
				}
				if (l.b >= 0) {
					f0[static_cast<size_t>(l.b)] += q;
					diag[static_cast<size_t>(l.b)] += l.g;
				}
			}
			// The step's change of each node, d(t) = T(t) - T0: C d' = f0 - K d. What each link moves is
			// g (h dT0 + its ends' integrals of d over the step). `moved` holds each node's integral of d.
			moved.assign(n, 0.0); // and d at the step's end
			ended.assign(n, 0.0);
			const auto phi = [h](double l) { // the integral of e^(-l t) over the step
				const double x = l * h;
				return x < 1e-8 ? h * (1.0 - 0.5 * x) : (1.0 - exp(-x)) / l;
			};
			// a network of one or two nodes, exactly: with S = C^-1/2 K C^-1/2 = V L V', the integral of d is
			// C^-1/2 V psi(L) V' C^-1/2 f0, psi(l) = (h - (1 - e^(-l h)) / l) / l (h^2 / 2 at l = 0)
			const auto psi = [h](double l) {
				const double x = l * h;
				if (x < 1e-4) {
					return h * h * (0.5 - x / 6.0 + x * x / 24.0);
				}
				return (h - (1.0 - exp(-x)) / l) / l;
			};
			std::vector<int32_t> partner(n, -1); // a node's other in a network of two
			std::vector<double> between(n, 0.0); // and the conductance between them
			for (const Link &l : links) {
				if (l.a >= 0 && l.b >= 0 && size[static_cast<size_t>(find(l.a))] == 2) {
					partner[static_cast<size_t>(l.a)] = l.b;
					partner[static_cast<size_t>(l.b)] = l.a;
					between[static_cast<size_t>(l.a)] += l.g;
					between[static_cast<size_t>(l.b)] += l.g;
				}
			}
			bool network = false;
			for (size_t u = 0; u < n; ++u) {
				const size_t m = size[static_cast<size_t>(find(static_cast<int32_t>(u)))];
				if (m == 1) {
					moved[u] = psi(diag[u] / c[u]) * f0[u] / c[u];
					ended[u] = phi(diag[u] / c[u]) * f0[u] / c[u];
				} else if (m == 2) {
					const auto v = static_cast<size_t>(partner[u]);
					if (v < u) {
						continue; // (the pair once, from its first)
					}
					const double ru = 1.0 / std::sqrt(c[u]), rv = 1.0 / std::sqrt(c[v]);
					const double s11 = diag[u] * ru * ru, s22 = diag[v] * rv * rv, s12 = -between[u] * ru * rv;
					// the symmetric 2 x 2's eigenvalues and vectors
					const double mean = 0.5 * (s11 + s22), half = 0.5 * (s11 - s22), radius = std::sqrt(half * half + s12 * s12);
					// the small one as the determinant over the large, the determinant without a difference of large terms:
					// K's is g (gu + gv) + gu gv, each node's conductance to its reservoirs g_ = diag - g
					const double gu_out = std::max(0.0, diag[u] - between[u]), gv_out = std::max(0.0, diag[v] - between[v]);
					const double l1 = mean + radius, l2 = l1 > 0.0 ? (between[u] * (gu_out + gv_out) + gu_out * gv_out) * ru * ru * rv * rv / l1 : 0.0;
					double e1x = 1.0, e1y = 0.0;
					if (radius > 0.0) {
						const double angle = 0.5 * atan2(2.0 * s12, s11 - s22);
						e1x = cos(angle);
						e1y = sin(angle);
					}
					const double gu = ru * f0[u], gv = rv * f0[v]; // C^-1/2 f0
					const double w1 = e1x * gu + e1y * gv, w2 = -e1y * gu + e1x * gv;
					const double p1 = w1 * psi(l1), p2 = w2 * psi(l2), q1 = w1 * phi(l1), q2 = w2 * phi(l2);
					moved[u] = ru * (e1x * p1 - e1y * p2);
					moved[v] = rv * (e1y * p1 + e1x * p2);
					ended[u] = ru * (e1x * q1 - e1y * q2);
					ended[v] = rv * (e1y * q1 + e1x * q2);
				} else {
					network = true;
				}
			}
			// (Stage 168) each network's nodes and its links, once, in their order
			by.assign(n, {});
			nodes_of.assign(n, {});
			for (size_t k = 0; k < links.size(); ++k) {
				by[static_cast<size_t>(find(links[k].a >= 0 ? links[k].a : links[k].b))].push_back(k);
			}
			for (size_t u = 0; u < n; ++u) {
				nodes_of[static_cast<size_t>(find(static_cast<int32_t>(u)))].push_back(u);
			}
			if (network) {
				// a network by backward Euler, over the step and over its halves, extrapolated (second order: Richardson's),
				// each solve direct; (Stage 1461) of any size: one of more than 64 nodes was skipped, and conducted nothing
				std::vector<int32_t> place(n, -1);
				for (const std::vector<size_t> &m : nodes_of) {
					for (size_t k = 0; k < m.size(); ++k) {
						place[m[k]] = static_cast<int32_t>(k);
					}
				}
				// (Stage 168) the elimination's scratch, one for every network: the matrix's rows are sparse (a vessel's rings
				// in a chain, its layers, its contents), so each row keeps which of its entries are not nought as bits, and
				// every sum and update runs over those alone, in the order it always ran: an entry that is nought adds
				// nought, so the solution is the same to the bit. (Stage 1461) A row's bits are `words` words of 64, one for
				// each 64 nodes of its network, read from the least: for 64 nodes or fewer the one word and the one order
				// they always were
				struct Factors {
					std::vector<double> o, e, pivot;
					std::vector<uint64_t> has; // each row's entries that may be other than nought: `words` words a row
				};
				Factors whole, half;
				std::vector<double> excess, between_nodes, rhs, full, first, second;
				std::vector<uint64_t> joins, row;
				for (size_t root_k = 0; root_k < n; ++root_k) {
					const std::vector<size_t> &m = nodes_of[root_k];
					const std::vector<size_t> &ls = by[root_k];
					const size_t z = m.size();
					if (z <= 2) {
						continue;
					}
					const size_t words = (z + 63) / 64;
					// a row's bits past `p`, into `row`; and each bit of a row, from the least
					const auto above = [&](const std::vector<uint64_t> &rows, size_t r, size_t p) {
						row.assign(words, 0);
						for (size_t w = p / 64; w < words; ++w) {
							const uint64_t keep = w > p / 64 ? ~uint64_t{ 0 } : p % 64 == 63 ? uint64_t{ 0 } : ~uint64_t{ 0 } << (p % 64 + 1);
							row[w] = rows[r * words + w] & keep;
						}
					};
					const auto each = [&](const uint64_t *bits, auto &&with) {
						for (size_t w = 0; w < words; ++w) {
							for (uint64_t left = bits[w]; left != 0; left &= left - 1) {
								with(w * 64 + static_cast<size_t>(std::countr_zero(left)));
							}
						}
					};
					// (C + k K) x = rhs over the network directly, by elimination kept in the network's own terms (Grassmann,
					// Taksar and Heyman's): the matrix as each node's excess c + k (its conductance to reservoirs) and the
					// conductances between nodes, a pivot the excess and the conductances it still has, every update a sum of
					// positive terms, so nothing is lost to a difference however stiff (an edge of 1e9 W/K at a speck)
					excess.assign(z, 0.0);
					between_nodes.assign(z * z, 0.0);
					joins.assign(z * words, 0);
					for (const size_t k : ls) {
						const Link &l = links[k];
						if (l.a >= 0 && l.b >= 0) {
							const auto i = static_cast<size_t>(place[static_cast<size_t>(l.a)]), j = static_cast<size_t>(place[static_cast<size_t>(l.b)]);
							between_nodes[i * z + j] += l.g;
							between_nodes[j * z + i] += l.g;
							joins[i * words + j / 64] |= uint64_t{ 1 } << (j % 64);
							joins[j * words + i / 64] |= uint64_t{ 1 } << (i % 64);
						} else {
							excess[static_cast<size_t>(place[static_cast<size_t>(l.a >= 0 ? l.a : l.b)])] += l.g;
						}
					}
					const auto factor = [&](Factors &f, double k) {
						f.o.assign(z * z, 0.0);
						f.e.resize(z);
						f.pivot.resize(z);
						f.has = joins;
						for (size_t i = 0; i < z; ++i) {
							f.e[i] = c[m[i]] + k * excess[i];
							each(&joins[i * words], [&](size_t j) { f.o[i * z + j] = k * between_nodes[i * z + j]; });
						}
						for (size_t p = 0; p < z; ++p) {
							above(f.has, p, p);
							double sum = f.e[p];
							each(row.data(), [&](size_t j) { sum += f.o[p * z + j]; });
							f.pivot[p] = sum;
							each(row.data(), [&](size_t i) {
								const double oip = f.o[i * z + p];
								if (oip == 0.0) {
									return;
								}
								f.e[i] += f.e[p] * oip / sum;
								each(row.data(), [&](size_t j) {
									if (j != i) {
										f.o[i * z + j] += oip * f.o[p * z + j] / sum;
									}
								});
								for (size_t w = 0; w < words; ++w) {
									f.has[i * words + w] |= row[w] & (w == i / 64 ? ~(uint64_t{ 1 } << (i % 64)) : ~uint64_t{ 0 });
								}
							});
						}
					};
					const auto solve_with = [&](const Factors &f, std::vector<double> &y) { // y: the right-hand side, by node; then the solution
						for (size_t p = 0; p < z; ++p) {
							above(f.has, p, p);
							each(row.data(), [&](size_t i) { y[i] += f.o[i * z + p] * y[p] / f.pivot[p]; });
						}
						for (size_t p = z; p-- > 0;) {
							double t = y[p];
							above(f.has, p, p);
							each(row.data(), [&](size_t j) { t += f.o[p * z + j] * y[j]; });
							y[p] = t / f.pivot[p];
						}
					};
					// backward Euler over the step, and over its two halves (one factoring for both), extrapolated (Richardson's):
					// second order; what each gives of d at the end, and of its integral (the end's value over each step)
					full.resize(z);
					for (size_t i = 0; i < z; ++i) {
						full[i] = h * f0[m[i]];
					}
					factor(whole, h);
					solve_with(whole, full);
					factor(half, h / 2.0);
					first.resize(z);
					for (size_t i = 0; i < z; ++i) {
						first[i] = h / 2.0 * f0[m[i]];
					}
					solve_with(half, first);
					second.resize(z);
					for (size_t i = 0; i < z; ++i) { // f at the half: f0 - K d1
						double kd = (excess[i]) * first[i];
						each(&joins[i * words], [&](size_t j) { kd += between_nodes[i * z + j] * (first[i] - first[j]); });
						second[i] = h / 2.0 * (f0[m[i]] - kd);
					}
					solve_with(half, second);
					// a stiff part of it may be taken past where it settles by the extrapolation: then the halves alone, which
					// never take a cell past the network's extremes as the step began
					double lo = 1e300, hi = -1e300;
					for (const size_t k : ls) {
						const Link &l = links[k];
						const double ta = l.a >= 0 ? ts[static_cast<size_t>(l.a)] : l.ta, tb = l.b >= 0 ? ts[static_cast<size_t>(l.b)] : l.tb;
						lo = std::min({ lo, ta, tb, ta + l.d, tb - l.d }); // (Stage 692: a link's ends as its offset moves them)
						hi = std::max({ hi, ta, tb, ta + l.d, tb - l.d });
						if (l.a >= 0) {
							lo = std::min(lo, t0[static_cast<size_t>(l.a)]);
							hi = std::max(hi, t0[static_cast<size_t>(l.a)]);
						}
						if (l.b >= 0) {
							lo = std::min(lo, t0[static_cast<size_t>(l.b)]);
							hi = std::max(hi, t0[static_cast<size_t>(l.b)]);
						}
					}
					bool within = true;
					for (size_t i = 0; i < z && within; ++i) {
						const double end = ts[m[i]] + 2.0 * (first[i] + second[i]) - full[i];
						within = end >= lo && end <= hi;
					}
					// and nor may it make less entropy than nothing: the cells' C ln(T1 / T0), the reservoirs' heat over their
					// temperatures
					if (within) {
						double made = 0.0;
						for (size_t i = 0; i < z; ++i) {
							const double end = ts[m[i]] + 2.0 * (first[i] + second[i]) - full[i];
							made += c[m[i]] * log(end / ts[m[i]]) - (source[m[i]] + extra[m[i]]) / (0.5 * (ts[m[i]] + end)); // (a source's own entropy, Stage 483: not the links')
						}
						for (const size_t k2 : ls) {
							const Link &l = links[k2];
							if ((l.a >= 0) != (l.b >= 0)) {
								const int32_t k = l.a >= 0 ? l.a : l.b;
								const auto i = static_cast<size_t>(place[static_cast<size_t>(k)]);
								const double res = l.a >= 0 ? l.tb : l.ta;
								const double integral = 2.0 * (h / 2.0 * first[i] + h / 2.0 * (first[i] + second[i])) - h * full[i];
								made += l.g * ((ts[static_cast<size_t>(k)] - res) * h + integral) / res; // into the reservoir
							}
						}
						within = made >= 0.0;
					}
					for (size_t i = 0; i < z; ++i) {
						const double halves = first[i] + second[i];
						ended[m[i]] = within ? 2.0 * halves - full[i] : halves;
						moved[m[i]] = within ? 2.0 * (h / 2.0 * first[i] + h / 2.0 * halves) - h * full[i] : h / 2.0 * first[i] + h / 2.0 * halves;
					}
				}
			}
			// (Stage 692) the faces' heat about each cell's mean over the step, until the means hold (to a hundredth of what drives them)
			double off = 0.0;
			for (const WallHeat &p : planned) {
				for (const int32_t cell : { p.from, p.to }) {
					const int32_t u = cell >= 0 ? node[static_cast<size_t>(cell)] : -1;
					if (u >= 0) {
						const double mean = ts[static_cast<size_t>(u)] + moved[static_cast<size_t>(u)] / h;
						off = std::max(off, std::fabs(mean - guess[static_cast<size_t>(cell)]));
						guess[static_cast<size_t>(cell)] = mean;
					}
				}
			}
			double drive = 0.0; // K: the most a planned link's vapour stands off its cell's guess (its dew point's)
			for (const WallHeat &p : planned) {
				drive = std::max(drive, p.g > 0.0 ? std::fabs(p.p) / p.g : 0.0);
			}
			if (!walled || planned.empty() || off <= std::max(WALL_HEAT_HOLDS * drive, WALL_HEAT_LEAST) || pass + 1 >= WALL_HEAT_PASSES) {
				break;
			}
		}
		heat.resize(edges.size() + (links.size() - real_links));
		std::fill(heat.begin() + static_cast<std::ptrdiff_t>(edges.size()), heat.end(), 0.0);
		if (walled) {
			heat_mean_.assign(cells, 0.0);
			for (size_t u = 0; u < n; ++u) {
				heat_mean_[static_cast<size_t>(cell_of[u])] = ts[u] + moved[u] / h;
			}
		}
		for (const Link &l : links) {
			const double ta = l.a >= 0 ? ts[static_cast<size_t>(l.a)] : l.ta, tb = l.b >= 0 ? ts[static_cast<size_t>(l.b)] : l.tb;
			const double ma = l.a >= 0 ? moved[static_cast<size_t>(l.a)] : 0.0, mb = l.b >= 0 ? moved[static_cast<size_t>(l.b)] : 0.0;
			heat[l.edge] = l.g * ((ta - tb + l.d) * h + (ma - mb));
		}
		// (Stage 483) each node's change by its links alone: what its links carried, its source apart
		for (size_t u = 0; u < n; ++u) {
			if (source[u] + extra[u] != 0.0) {
				ended[u] -= (source[u] + extra[u]) / c[u]; // (Stage 692: and a face's heat of its own)
			}
		}
		// A network whose step would carry an account past the energy integers' range, or move more than 1e18 quanta
		// (1e9 J) along an edge (GAME_SPEC §3: far beyond any lab), runs as far as it can: its every edge and every
		// change of its cells by one share (a speck between a flame and the room through enormous conductances carries
		// a flow no account holds)
		constexpr double ROOM = 9.0e18, MOST = 1.0e18;
		// a link's end's cell: its edge's (a reservoir's too), or (Stage 692) a face's vapour's, its node's (-1: a fixed end)
		const auto end_cell = [&](const Link &l, bool b_end) -> int32_t {
			if (l.edge < edges.size()) {
				return b_end ? edges[l.edge].b.index : edges[l.edge].a.index;
			}
			const int32_t u = b_end ? l.b : l.a;
			return u >= 0 ? cell_of[static_cast<size_t>(u)] : -1;
		};
		std::vector<double> net(cells, 0.0);
		std::vector<double> gains(n, 0.0);
		std::vector<size_t> touches(n, 0);
		// (Stage 1876) by node: the root of its part of its network, by the edges alone, and by root the part's extremes, K
		std::vector<int32_t> part(n, -1);
		std::vector<double> part_lo(n, 1e300), part_hi(n, -1e300);
		for (size_t root_k = 0; root_k < n; ++root_k) {
			const std::vector<size_t> &ls = by[root_k];
			if (ls.empty()) {
				continue;
			}
			double share = 1.0;
			for (const size_t k : ls) {
				const Link &l = links[k];
				const double q = heat[l.edge] / JOULE_PER_QUANTUM;
				share = std::min(share, std::fabs(q) > MOST ? MOST / std::fabs(q) : 1.0);
				if (const int32_t from = end_cell(l, false); from >= 0) {
					net[static_cast<size_t>(from)] -= q;
				}
				if (const int32_t to = end_cell(l, true); to >= 0) {
					net[static_cast<size_t>(to)] += q;
				}
			}
			for (const size_t k : ls) {
				for (const int32_t at : { end_cell(links[k], false), end_cell(links[k], true) }) {
					if (at < 0) {
						continue;
					}
					const CellId end{ at };
					double &d = net[static_cast<size_t>(end.index)];
					if (d != 0.0) {
						const double e = static_cast<double>(world_.energy(end).quanta), left = d > 0.0 ? ROOM - e : ROOM + e;
						share = std::min(share, std::fabs(d) > left ? std::max(0.0, left) / std::fabs(d) : 1.0);
						d = 0.0;
					}
				}
			}
			// (Stage 100) A sealed cell brim-full of liquid warms at its volume while heat is conducted, and there its
			// energy is no straight line in its temperature (its liquid pressed as it warms: mercury 4.5 MPa a kelvin).
			// Over a step long against its time constant the network's solution, by the heat capacity it had as the step
			// began, left a stretch of a thermometer's thread 0.004 K past the bath it was coming to (T1). The network
			// runs as far as leaves every sealed cell, by its own state, within the extremes the network began with.
			{
				// (Stage 1876) The walls' vapour joins in this network what no edge joins (a beaker's walls and the air of a
				// flask beside it): each part its edges join is held to its own extremes, its vapours' dew points and its
				// cells' faces' heat among them, as T1 reads it. The air of a flask under a funnel, its mist foretold to hide
				// the heat it drew, was given it to the dew point of another vessel's air, 0.1 K past the room and its own walls
				for (const size_t u : nodes_of[root_k]) {
					part[u] = static_cast<int32_t>(u);
				}
				const auto part_of = [&](int32_t u) {
					while (part[static_cast<size_t>(u)] != u) {
						u = part[static_cast<size_t>(u)];
					}
					return static_cast<size_t>(u);
				};
				for (const size_t k : ls) {
					if (const Link &l = links[k]; l.edge < edges.size() && l.a >= 0 && l.b >= 0) {
						const size_t x = part_of(l.a), y = part_of(l.b);
						part[std::max(x, y)] = static_cast<int32_t>(std::min(x, y));
					}
				}
				const auto reaches = [&](int32_t u, std::initializer_list<double> kelvins) {
					const size_t p = part_of(u);
					for (const double k : kelvins) {
						part_lo[p] = std::min(part_lo[p], k);
						part_hi[p] = std::max(part_hi[p], k);
					}
				};
				for (const size_t u : nodes_of[root_k]) {
					reaches(static_cast<int32_t>(u), { t0[u], ts[u], t0[u] + extra[u] / c[u] });
				}
				for (const size_t k : ls) { // a reservoir an edge meets; a vapour's dew point at each of its ends
					const Link &l = links[k];
					if (l.a >= 0 && (l.b < 0 || l.edge >= edges.size())) {
						reaches(l.a, { (l.b >= 0 ? t0[static_cast<size_t>(l.b)] : l.tb) - l.d });
					}
					if (l.b >= 0 && (l.a < 0 || l.edge >= edges.size())) {
						reaches(l.b, { (l.a >= 0 ? t0[static_cast<size_t>(l.a)] : l.ta) + l.d });
					}
				}
				// (Stage 168) each node's heat in over the step, J, and the links that touch it: one pass of the network's
				// links, each node's sum in the links' order as it always was
				for (const size_t u : nodes_of[root_k]) {
					gains[u] = extra[u]; // (Stage 692: a face's heat of its own, which the step ends with)
					touches[u] = 0;
				}
				for (const size_t k : ls) {
					const Link &l = links[k];
					if (l.b >= 0) {
						gains[static_cast<size_t>(l.b)] += heat[l.edge];
						++touches[static_cast<size_t>(l.b)];
					}
					if (l.a >= 0 && l.a != l.b) {
						gains[static_cast<size_t>(l.a)] += -heat[l.edge];
						++touches[static_cast<size_t>(l.a)];
					}
				}
				for (const size_t u : nodes_of[root_k]) {
					const CellId id{ cell_of[u] };
					// (Stage 155) and every other cell, within T1's own slack (a ten-millionth of the temperature and its
					// quanta): a thin layer the circuit has heated, holding the gas its electrode made before it rises, is no
					// straight line either (0.013 K past its network at 0.3 A through potassium iodide)
					const Thermal &began = thermal(id);
					const bool sealed = began.sealed;
					// (Stage 419) and a sealed one within its quanta alone: a speck sealed over a thermometer's mercury (8
					// quanta of its vapour, 1e-10 J/K) is 9 K a quantum, and the heat it is given rounded to one, it ran the
					// whole network (the bath, the thermometer) as a part of its step, at the steps a billionth of a kelvin
					// chose
					const size_t touching = touches[u];
					const double capacity = began.heat_capacity;
					const double quanta = capacity > 0.0 ? 2.0 * static_cast<double>(touching + nodes_of[root_k].size() + 1) * JOULE_PER_QUANTUM / capacity : 0.0;
					const double low = part_lo[part_of(static_cast<int32_t>(u))], high = part_hi[part_of(static_cast<int32_t>(u))];
					const double slack = 0.5 * ((sealed ? 0.0 : 1e-7 * high) + quanta);
					const double gain = gains[u]; // J into it over the step
					if (gain == 0.0) {
						continue;
					}
					// (Stage 168) a plain cell's temperature with the heat in is thermal_state()'s own line, T0 + (E -
					// formation) / capacity, from what its state as the step began already gave: no copy of the cell
					const bool plain = began.plain && began.defined;
					const double plain_formation = began.formation, plain_capacity = began.heat_capacity;
					const int64_t energy_began = world_.energy(id).quanta;
					const auto within = [&](double of) {
						if (plain) {
							const int64_t energy = energy_began + std::llround(of * gain / JOULE_PER_QUANTUM);
							const double temperature = T0 + (static_cast<double>(energy) * JOULE_PER_QUANTUM - plain_formation) / plain_capacity;
							return temperature >= low - slack && temperature <= high + slack;
						}
						CellState state = world_.snapshot_cell(id);
						state.energy += std::llround(of * gain / JOULE_PER_QUANTUM);
						const Thermal ends = thermal_state(world_.species(), state, &world_.meta(id));
						return ends.defined && ends.temperature >= low - slack && ends.temperature <= high + slack;
					};
					if (within(share)) {
						continue;
					}
					double least = 0.0, most = share;
					for (int halving = 0; halving < 30; ++halving) {
						const double mid = 0.5 * (least + most);
						(within(mid) ? least : most) = mid;
					}
					share = least;
				}
			}
			if (share < 1.0) {
				for (const size_t k : ls) {
					heat[links[k].edge] *= share;
				}
				for (const size_t u : nodes_of[root_k]) {
					ended[u] *= share;
				}
			}
		}
		// Each cell's balance its solution's (Stage 116): along a tree of each network's strongest links (to a reservoir
		// where it meets one, else to its largest cell) a link's heat is what the cells' changes, C d(h), and the other
		// links' heat leave it, never a difference of large terms (an edge of 1e9 W/K at a speck)
		for (size_t root_k = 0; root_k < n; ++root_k) {
			const std::vector<size_t> &ls = by[root_k];
			const std::vector<size_t> &ns = nodes_of[root_k];
			if (ls.empty()) {
				continue;
			}
			const size_t z = ns.size(), ground = z;
			std::vector<size_t> local(n, 0);
			for (size_t i = 0; i < z; ++i) {
				local[ns[i]] = i;
			}
			std::vector<size_t> joined(z + 1);
			for (size_t i = 0; i <= z; ++i) {
				joined[i] = i;
			}
			const auto top = [&](size_t i) {
				while (joined[i] != i) {
					joined[i] = joined[joined[i]];
					i = joined[i];
				}
				return i;
			};
			std::vector<size_t> order = ls;
			std::sort(order.begin(), order.end(), [&](size_t one, size_t two) { return links[one].g > links[two].g || (links[one].g == links[two].g && one < two); });
			std::vector<std::vector<std::pair<size_t, size_t>>> near(z + 1); // (neighbour, link) along the tree
			std::vector<char> in_tree(links.size(), 0);
			bool grounded = false;
			for (const size_t k : order) {
				const Link &l = links[k];
				const size_t x = l.a >= 0 ? local[static_cast<size_t>(l.a)] : ground, y = l.b >= 0 ? local[static_cast<size_t>(l.b)] : ground;
				const size_t rx = top(x), ry = top(y);
				if (rx == ry) {
					continue;
				}
				joined[std::max(rx, ry)] = std::min(rx, ry);
				in_tree[k] = 1;
				near[x].emplace_back(y, k);
				near[y].emplace_back(x, k);
				grounded = grounded || x == ground || y == ground;
			}
			size_t first = ground;
			if (!grounded) {
				first = 0;
				for (size_t i = 1; i < z; ++i) {
					first = c[ns[i]] > c[ns[first]] ? i : first;
				}
			}
			std::vector<double> in(z + 1, 0.0); // each node's heat in from the links settled so far, J
			const auto settle = [&](size_t k, double q) {
				const Link &l = links[k];
				heat[l.edge] = q;
				in[l.a >= 0 ? local[static_cast<size_t>(l.a)] : ground] -= q;
				in[l.b >= 0 ? local[static_cast<size_t>(l.b)] : ground] += q;
			};
			for (const size_t k : ls) {
				if (!in_tree[k]) {
					settle(k, heat[links[k].edge]);
				}
			}
			std::vector<size_t> walk{ first }, parent(z + 1, SIZE_MAX), parent_link(z + 1, SIZE_MAX);
			parent[first] = first;
			for (size_t w = 0; w < walk.size(); ++w) {
				for (const auto &[y, k] : near[walk[w]]) {
					if (parent[y] == SIZE_MAX) {
						parent[y] = walk[w];
						parent_link[y] = k;
						walk.push_back(y);
					}
				}
			}
			for (size_t w = walk.size(); w-- > 1;) { // leaves first
				const size_t x = walk[w];
				const size_t k = parent_link[x];
				const double need = c[ns[x]] * ended[ns[x]] - in[x]; // into x along its link
				const Link &l = links[k];
				const bool x_is_b = (l.b >= 0 ? local[static_cast<size_t>(l.b)] : ground) == x;
				settle(k, x_is_b ? need : -need);
			}
		}
		// (Stage 178) A share foretold is a wager on the cell's transforms: that they hide again what they hid. The
		// solve's own properties (no link's heat past where its ends meet: T1, T2) are of the capacities it was given,
		// so where the foretold solution, by the cells' own capacities, would carry a link's ends past each other (a
		// cell taken to keep its temperature that would in truth end hotter than what warmed it), the network's shares
		// are dropped and the whole solve made again.
		{
			std::vector<double> ends(n, 0.0); // each node's temperature with its heat in, by its own capacity
			std::vector<char> foretold(n, 0);
			bool any = false;
			for (size_t u = 0; u < n; ++u) {
				const auto at = static_cast<size_t>(cell_of[u]);
				foretold[u] = at < hides_.size() && hides_[at] > 0.0 ? 1 : 0;
				any = any || foretold[u] != 0;
			}
			if (any) {
				for (size_t u = 0; u < n; ++u) {
					ends[u] = 0.0;
				}
				for (const Link &l : links) {
					if (l.a >= 0) {
						ends[static_cast<size_t>(l.a)] -= heat[l.edge];
					}
					if (l.b >= 0) {
						ends[static_cast<size_t>(l.b)] += heat[l.edge];
					}
				}
				for (size_t u = 0; u < n; ++u) {
					const Thermal &began = thermal(CellId{ cell_of[u] });
					ends[u] = t0[u] + (began.heat_capacity > 0.0 ? ends[u] / began.heat_capacity : 0.0);
				}
				std::vector<char> wagered(n, 0); // by a network's root: it holds a foretold cell
				for (size_t u = 0; u < n; ++u) {
					if (foretold[u] != 0) {
						wagered[static_cast<size_t>(find(static_cast<int32_t>(u)))] = 1;
					}
				}
				bool misled = false;
				for (const Link &l : links) {
					const int32_t in_network = l.a >= 0 ? l.a : l.b;
					if (l.edge >= edges.size() || in_network < 0 || wagered[static_cast<size_t>(find(in_network))] == 0 || heat[l.edge] == 0.0) {
						continue;
					}
					const double ta = l.a >= 0 ? ends[static_cast<size_t>(l.a)] : l.ta, tb = l.b >= 0 ? ends[static_cast<size_t>(l.b)] : l.tb;
					const double slack = 1e-7 * std::max(ta, tb);
					// its heat went a to b (> 0): a must end no colder than b
					// (Stage 441) and by its own heat: ends that cross without it were carried past each other by their other
					// links, as the solve has them, and no share misled this one. Two wet rings of a boiling flask's glass, a
					// hundredth of a kelvin apart, crossed so by half a millikelvin with ten microjoules between them, and the
					// boil's whole share (380 J) was dropped for them, a step in two (docs/TDD_441_CONDENSATION.md)
					const double ca = l.a >= 0 ? thermal(CellId{ cell_of[static_cast<size_t>(l.a)] }).heat_capacity : 0.0, cb = l.b >= 0 ? thermal(CellId{ cell_of[static_cast<size_t>(l.b)] }).heat_capacity : 0.0;
					const double a_without = ta + (ca > 0.0 ? heat[l.edge] / ca : 0.0), b_without = tb - (cb > 0.0 ? heat[l.edge] / cb : 0.0);
					if (heat[l.edge] > 0.0 ? a_without < b_without : b_without < a_without) {
						continue;
					}
					if (heat[l.edge] > 0.0 ? ta < tb - slack : tb < ta - slack) {
						misled = true;
						for (const int32_t end : { l.a, l.b }) {
							if (end >= 0) {
								// every foretold cell of its network
								const int32_t root_of = find(end);
								for (size_t u = 0; u < n; ++u) {
									if (foretold[u] != 0 && find(static_cast<int32_t>(u)) == root_of) {
										hides_[static_cast<size_t>(cell_of[u])] = 0.0;
										foretold[u] = 0;
									}
								}
							}
						}
					}
				}
				if (misled) {
					return false;
				}
			}
		}
		// each link's heat whole, with its remainder; at rest (under a quantum along it, between ends what is under a
		// quantum would equalise) nothing, and no remainder, as the pairs were (a world at rest stays as it is)
		// (Stage 692) a face's vapour's heat is no edge's: the Exchange moves it (deposit_on_walls), at the means it was taken
		// at. T1 reads each cell's end with it, and the vapours' dew points among its network's extremes (StepTrace::vapour_heat,
		// dew): a fixed end's, an offset's at each of its ends, a heat of its own's
		std::vector<double> vapour = extra;
		for (const Link &l : links) {
			if (l.edge < edges.size()) {
				continue;
			}
			// (its heat a to b is g (T_a - T_b + d): an end sees the other's start, less d from a, more d from b)
			if (l.a >= 0) {
				vapour[static_cast<size_t>(l.a)] -= heat[l.edge];
				dews_.emplace_back(cell_of[static_cast<size_t>(l.a)], l.b >= 0 ? t0[static_cast<size_t>(l.b)] - l.d : l.tb - l.d);
			}
			if (l.b >= 0) {
				vapour[static_cast<size_t>(l.b)] += heat[l.edge];
				dews_.emplace_back(cell_of[static_cast<size_t>(l.b)], l.a >= 0 ? t0[static_cast<size_t>(l.a)] + l.d : l.ta + l.d);
			}
		}
		for (size_t u = 0; u < n; ++u) {
			if (vapour[u] != 0.0) {
				vapour_heat_.emplace_back(cell_of[u], vapour[u]);
			}
			if (extra[u] != 0.0) { // (a face's heat of its own: the cell as it would stand with it alone, as the solve's bound took it)
				dews_.emplace_back(cell_of[u], t0[u] + extra[u] / c[u]);
			}
		}
		for (const Link &l : links) {
			if (l.edge >= edges.size()) {
				continue;
			}
			const double ta = l.a >= 0 ? t0[static_cast<size_t>(l.a)] : l.ta, tb = l.b >= 0 ? t0[static_cast<size_t>(l.b)] : l.tb;
			const double ca = l.a >= 0 ? c[static_cast<size_t>(l.a)] : 0.0, cb = l.b >= 0 ? c[static_cast<size_t>(l.b)] : 0.0;
			const double ceff = l.a < 0 ? cb : l.b < 0 ? ca : ca * cb / (ca + cb);
			double &remainder = heat_remainder_[l.edge];
			const double quanta = heat[l.edge] / JOULE_PER_QUANTUM;
			if (std::fabs(quanta) < 1.0 && std::fabs(ceff * (ta - tb)) < JOULE_PER_QUANTUM) {
				remainder = 0.0;
				heat[l.edge] = 0.0;
				continue;
			}
			if ((remainder > 0.0 && quanta < 0.0) || (remainder < 0.0 && quanta > 0.0) || quanta == 0.0) {
				remainder = 0.0;
			}
			const double total = quanta + remainder;
			const auto q = static_cast<int64_t>(total); // toward zero
			remainder = total - static_cast<double>(q);
			heat[l.edge] = 0.0; // (moved, below)
			if (q != 0) {
				const Refusal refused = transfer(EdgeId{ static_cast<int32_t>(l.edge) }, edges[l.edge].a, {}, Energy{ q });
				CHEM_ASSERT(refused == Refusal::None || refused == Refusal::Overflow, refusal_text(refused));
				if (refused != Refusal::None) {
					remainder = 0.0;
				} else {
					world_.mark_conducted();
				}
			}
		}
	}
	// between two reservoirs: G dT h, whole, with its remainder (what no cell holds, so nothing to balance)
	for (size_t i = 0; i < edges.size(); ++i) {
		double &remainder = heat_remainder_[i];
		if (heat[i] == 0.0) {
			const Edge &e = edges[i];
			if (!(e.open && e.conductance > 0.0 && world_.meta(e.a).reservoir && world_.meta(e.b).reservoir)) {
				continue; // (a link: settled above, its remainder its own)
			}
		}
		const double quanta = heat[i] / JOULE_PER_QUANTUM;
		if ((remainder > 0.0 && quanta < 0.0) || (remainder < 0.0 && quanta > 0.0) || quanta == 0.0) {
			remainder = 0.0;
		}
		const double total = quanta + remainder;
		constexpr double MOST = 1.0e18;
		const bool within = total > -MOST && total < MOST;
		const int64_t q = static_cast<int64_t>(within ? total : total < 0.0 ? -MOST : MOST); // toward zero
		remainder = within ? total - static_cast<double>(q) : 0.0;
		if (q != 0) {
			// Overflow: an energy account at the end of the integer range takes no more; the heat stays where it is
			const Refusal refused = transfer(EdgeId{ static_cast<int32_t>(i) }, edges[i].a, {}, Energy{ q });
			CHEM_ASSERT(refused == Refusal::None || refused == Refusal::Overflow, refusal_text(refused));
			if (refused != Refusal::None) {
				remainder = 0.0;
			}
		}
	}
	// an edge that conducts nothing carries no remainder
	for (size_t i = 0; i < edges.size(); ++i) {
		if (!edges[i].open || !(edges[i].conductance > 0.0)) {
			heat_remainder_[i] = 0.0;
		}
	}
	return true;
}

// Work (GAME_SPEC §11, Stage 32): along each edge with a power, that much
// energy a second from its a to its b, whatever their temperatures: a
// stirrer's work on the liquid it turns, which is heat there once the liquid
// has come to rest (C5: one entry of the ledger, as a burner's heat is). What
// is under a quantum is carried to the next step.
void Simulation::do_work() {
	const std::span<const Edge> edges = world_.edges();
	const std::span<const int32_t> working = world_.links(LinkKind::Work); // (Stage 267: the edges with a power, in order)
	// what an edge that does no work kept is nought (its power set to nought since)
	for (size_t i = 0, next = 0; i < work_remainder_.size(); ++i) {
		while (next < working.size() && static_cast<size_t>(working[next]) < i) {
			++next;
		}
		if (next == working.size() || static_cast<size_t>(working[next]) != i) {
			work_remainder_[i] = 0.0;
		}
	}
	for (const int32_t at : working) {
		const auto i = static_cast<size_t>(at);
		const Edge edge = edges[i];
		if (!edge.open || edge.power == 0.0 || world_.held_off(Process::Work, edge)) {
			if (i < work_remainder_.size()) {
				work_remainder_[i] = 0.0;
			}
			continue;
		}
		if (work_remainder_.size() < edges.size()) {
			work_remainder_.resize(edges.size(), 0.0);
		}
		double &remainder = work_remainder_[i];
		const double total = edge.power * step_seconds_ / JOULE_PER_QUANTUM + remainder;
		constexpr double MOST = 1.0e18;
		const bool within = total > -MOST && total < MOST;
		const int64_t whole = static_cast<int64_t>(within ? total : total < 0.0 ? -MOST : MOST); // toward zero
		remainder = within ? total - static_cast<double>(whole) : 0.0;
		if (whole != 0) {
			const Refusal refused = transfer(EdgeId{ static_cast<int32_t>(i) }, edge.a, {}, Energy{ whole });
			CHEM_ASSERT(refused == Refusal::None || refused == Refusal::Overflow, refusal_text(refused));
			if (refused != Refusal::None) {
				remainder = 0.0;
			}
		}
	}
}

// (Stage 79, 89, GAME_SPEC §6) Pistons: a plunger moves at the speed its forces give it (chem/world.hpp's Piston):
// the step's whole move at the pressure `pressure` of its space as the step ends, and the hand's force with it. The
// hand's work F dx along its edge from the mains is the only work: E = U + P_atm V holds the room's on the plunger's
// back and the gas's on its face, friction and drag are heat in the cell; F dx = (P_atm - P) dV + (c v + f)|dx| >= the
// reversible work, with P the pressure after (T2). A sealed vessel's is found with its pressure, by the closure
// (src/closure.cpp, in settling); an open one's is the room's, below.
PistonMove piston_move(const Piston &p, double volume, double pressure, double dt, double room) {
	const double push = (pressure - room) * p.area; // the gas's and the room's, outward
	const auto speed = [&](double hand) { // m/s outward, by the forces with a hand's
		const double net = hand + push, over = std::fabs(net) - p.friction;
		return over > 0.0 ? std::copysign(over / p.drag, net) : 0.0;
	};
	const auto within = [&](double dv) { return std::clamp(volume + dv, p.least, p.most) - volume; };
	// the hand's force that moving at v takes (still: holding it against what friction does not)
	const auto takes = [&](double v) {
		if (v != 0.0) {
			return p.drag * v + std::copysign(p.friction, v) - push;
		}
		const double over = std::fabs(push) - p.friction;
		return over > 0.0 ? -std::copysign(over, push) : 0.0;
	};
	if (!p.held) {
		return { within(speed(0.0) * dt * p.area), 0.0 };
	}
	const double reach = p.hand_speed > 0.0 ? p.hand_speed * dt * p.area : std::numeric_limits<double>::infinity(); // (a hand's pace)
	const double want = within(std::clamp(p.target - volume, -reach, reach));
	const double need = takes(want / p.area / dt);
	if (std::fabs(need) <= p.hand_most) {
		return { want, need };
	}
	const double most = std::copysign(p.hand_most, need);
	const double free = speed(most) * dt * p.area, dv = within(free);
	if (dv == free) {
		return { dv, most }; // (still within its friction: it takes the rest)
	}
	const double at = takes(dv / p.area / dt); // at a stop: what moving there takes, the stop the rest
	return { dv, std::fabs(at) < p.hand_most ? at : most };
}

// An open vessel's plunger: moved first in the step, at the room's pressure (what it displaces runs out, or is drawn
// in, by the step's own processes: every other process this step at its volume).
void Simulation::move_open_pistons() {
	const std::span<const int32_t> plungers = world_.cells_of(CellRole::Piston); // (GAME_SPEC §4.9, Stage 268)
	if (plungers.empty()) {
		return;
	}
	world_.rest_pistons(); // (W1: each one's moves this step, none until it moves)
	for (const int32_t plunger : plungers) {
		const auto c = static_cast<size_t>(plunger);
		const CellId cell{ plunger };
		const CellMeta &m = world_.meta(cell);
		if (m.frozen || m.sealed || world_.held_off(Process::Work, cell) ||
				(m.piston.work.index >= 0 && world_.held_off(Process::Work, world_.edges()[static_cast<size_t>(m.piston.work.index)]))) {
			continue;
		}
		const Piston &p = m.piston;
		const double volume = world_.piston_volume(cell);
		const PistonMove mv = piston_move(p, volume, world_.room_pressure(), step_seconds_, world_.room_pressure());
		const int64_t whole = std::llround(mv.force * mv.dv / p.area / JOULE_PER_QUANTUM);
		if (whole != 0) {
			const Edge &e = world_.edges()[static_cast<size_t>(p.work.index)];
			const Refusal refused = transfer(p.work, e.a == cell ? e.b : e.a, {}, Energy{ whole });
			CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
			if (refused != Refusal::None) {
				continue;
			}
		}
		const Refusal moved = world_.move_piston(cell, volume + mv.dv, mv.force, world_.room_pressure(), static_cast<double>(whole) * JOULE_PER_QUANTUM);
		CHEM_ASSERT(moved == Refusal::None, refusal_text(moved));
		thermal_valid_[c] = 0; // (its volume moved: derived again)
	}
}

// Liquids run down the drains (GAME_SPEC §6): all of the upper cell's liquid,
// with what is dissolved in it, into the lower cell, carrying its enthalpy. A
// rigid lower cell takes only what fits; the rest stays above. Kinematic: no
// gravitational energy. A drain runs neither into nor out of a sealed cell
// (Stage 28): no gas could make way for the liquid.
// (Stage 482) what of a solid runs by itself down a drain: what it gives (Edge::solids_from), at most what the cell
// holds; none given, all of it
static int64_t runs_by_itself(const Edge &edge, const CellState &upper, size_t s) {
	if (edge.solids_from.empty()) {
		return upper.amount[s];
	}
	return s < edge.solids_from.size() ? std::clamp<int64_t>(edge.solids_from[s], 0, upper.amount[s]) : 0;
}

// (Stage 569, GAME_SPEC §6 Drains) What `m3` of liquid leaving a shut vessel's layer did against the vessel's pressure where that is
// under the room's: its gas grows by that much against the room, and the liquid's fall does it, not the vessel's heat (T2). As
// far of its fall as that takes, at the pressure its gas comes to (grown with no heat, the most it takes); Z1's.
void Simulation::held_up(CellId layer, std::span<const SpeciesAmount> amounts, double m3) {
	const CellMeta &m = world_.meta(layer);
	if (!m.layer || !m.pressed || !(m3 > 0.0)) {
		return;
	}
	CellId top = layer;
	const std::span<const Edge> edges = world_.edges();
	for (bool up = true; up;) {
		up = false;
		for (const int32_t i : world_.edges_of(top)) {
			const Edge &e = edges[static_cast<size_t>(i)];
			if (e.open && e.column && e.a == top) {
				top = e.b;
				up = true;
				break;
			}
		}
	}
	const Thermal &at = thermal(top);
	if (!at.defined || !at.sealed || !(at.free_volume > m3)) {
		return;
	}
	const double under = world_.room_pressure() - at.pressure * (1.0 - 1.4 * m3 / at.free_volume); // Pa
	double kg = 0.0;
	for (const SpeciesAmount &a : amounts) {
		const Phase phase = world_.species().species(a.species).phase;
		kg += phase == Phase::Liquid || phase == Phase::Aqueous ? static_cast<double>(a.amount.quanta) * MOL_PER_QUANTUM * static_cast<double>(world_.species().molar_mass_ug(a.species)) * 1e-9 : 0.0;
	}
	const EdgeId gravity = world_.gravity_edge(layer);
	if (!(under > 0.0) || !(kg > 0.0) || gravity.index < 0) {
		return;
	}
	Fell row;
	row.cell = layer;
	row.kg = kg;
	row.fall = under * m3 / (kg * STANDARD_GRAVITY);
	row.weight = std::llround(kg * STANDARD_GRAVITY * row.fall / JOULE_PER_QUANTUM);
	if (row.weight != 0) {
		const Refusal weighed = transfer(gravity, world_.gravity_cell(), {}, Energy{ row.weight });
		CHEM_ASSERT(weighed == Refusal::None, refusal_text(weighed));
	}
	fell_.push_back(row);
}

namespace {

// (GAME_SPEC §6 Drains, X2, X3; Stage 1252) whether what stays of a cell's liquid is still a solution where the share
// `share` of it goes. Each species that runs is rounded down for itself and its ions to what is neutral (`neutral_part`,
// as `transfer` has it), so some quanta of ions too many stay: nothing beside a film, but beside the last few quanta of
// its water an ionic strength of hundreds. Held to MOST_IONIC_STRENGTH itself, or to what it was with X3's allowance
// where it was past that already
bool stays_a_solution(const SpeciesTable &table, const CellState &cell, double share) {
	std::vector<SpeciesAmount> runs;
	for (size_t s = cell.amount.first(); s < cell.amount.size(); s = cell.amount.after(s)) {
		const SpeciesId id{ static_cast<int32_t>(s) };
		const SpeciesDef &def = table.species(id);
		if (cell.amount[s] > 0 && !def.wall && (def.phase == Phase::Liquid || def.phase == Phase::Aqueous)) {
			runs.push_back(SpeciesAmount{ id, Amount{ static_cast<int64_t>(static_cast<double>(cell.amount[s]) * share) } });
		}
	}
	neutral_part(table, runs);
	double liquid = 0.0, solvent = 0.0, was_solvent = 0.0, charged = 0.0, was_charged = 0.0; // quanta; by weight; sum z^2 n
	bool dissolved = false;
	for (const SpeciesAmount &m : runs) {
		const SpeciesDef &def = table.species(m.species);
		const int64_t was = cell.amount[static_cast<size_t>(m.species.index)], stays = was - m.amount.quanta;
		if (def.phase == Phase::Liquid) {
			liquid += static_cast<double>(stays);
			solvent += def.dissolves ? static_cast<double>(stays) * def.solvent_weight : 0.0; // (Stage 1853)
			was_solvent += def.dissolves ? static_cast<double>(was) * def.solvent_weight : 0.0;
		} else {
			const double z2 = static_cast<double>(def.charge) * static_cast<double>(def.charge);
			charged += z2 * static_cast<double>(stays);
			was_charged += z2 * static_cast<double>(was);
			dissolved = dissolved || stays > 0;
		}
	}
	if (!(solvent > 0.0)) {
		return !dissolved;
	}
	const double per_kg = 0.5 * excess::SOLVENT_MOL_PER_UNIT;
	const double ionic = per_kg * charged / solvent;
	return ionic <= MOST_IONIC_STRENGTH || ionic <= per_kg * was_charged / was_solvent * (1.0 + std::max(1e-6, 1.0 / liquid));
}

} // namespace

void Simulation::drain_liquids() {
	const SpeciesTable &table = world_.species();
	const std::span<const Edge> edges = world_.edges();
	for (const int32_t drain : world_.links(LinkKind::Drain)) { // (Stage 267: the drains, in order)
		const auto i = static_cast<size_t>(drain);
		const Edge edge = edges[i];
		if (!edge.open || !edge.drain || world_.held_off(Process::Drain, edge) || world_.meta(edge.a).reservoir || world_.meta(edge.b).reservoir || world_.meta(edge.a).sealed || world_.meta(edge.b).sealed) {
			continue;
		}
		const CellState &upper = world_.snapshot_cell(edge.a);
		const Thermal thermal = thermal_state(table, upper, &world_.open_meta());
		if (!thermal.defined) {
			continue;
		}
		const bool solids = (edge.phases & phase_bit(Phase::Solid)) != 0;
		// (a drain made before Stage 31 passes solids by its phases alone: all of them, with the liquid)
		const double carried = !solids ? 0.0 : edge.carried > 0.0 || edge.solids_rate > 0.0 || !edge.carried_of.empty() ? edge.carried : 1.0;
		double runs = 0.0, rests = 0.0; // m^3 of liquid, and of solids
		bool known = true;
		for (size_t s = upper.amount.first(); s < upper.amount.size(); s = upper.amount.after(s)) {
			const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
			if (upper.amount[s] > 0 && def.phase == Phase::Liquid && !def.wall) {
				known = known && def.molar_volume > 0.0;
				runs += static_cast<double>(upper.amount[s]) * MOL_PER_QUANTUM * molar_volume_at(table, def, thermal.temperature); // at its temperature (Stage 67)
			}
			if (edge.solids_rate > 0.0 && upper.amount[s] > 0 && def.phase == Phase::Solid && !def.wall && def.molar_volume > 0.0) {
				rests += static_cast<double>(runs_by_itself(edge, upper, s)) * MOL_PER_QUANTUM * def.molar_volume;
			}
		}
		runs += runs > 0.0 ? volume_of_mixing(table, upper, thermal.temperature, false) : 0.0; // (Stage 427) its liquids' volume of mixing
		// the solids that run by themselves (Stage 31): at most their rate's volume this step, liquid or none
		double own = rests > 0.0 ? std::min(1.0, edge.solids_rate * step_seconds_ / rests) : 0.0;
		if (!known || (!(runs > 0.0) && !(own > 0.0))) {
			continue;
		}
		double fraction = runs > 0.0 ? 1.0 : 0.0;
		if (edge.rate >= 0.0 && runs > 0.0) { // a pour (Stage 27): at most its rate's volume this step
			const double most = edge.rate * step_seconds_;
			fraction = most >= runs ? 1.0 : most / runs;
		}
		const CellMeta &below = world_.meta(edge.b);
		if (below.rigid && world_.spill().index < 0) { // with nowhere to spill, the rest stays above
			const Thermal &at = this->thermal(edge.b);
			const Fill fill = fill_of(table, world_.snapshot_cell(edge.b), at.defined ? at.temperature : T0, &world_.open_meta());
			// the room below at its own temperature; what runs in, at the upper's (Stage 67: a share of its volume there)
			const double room = fill.defined ? below.volume - fill.condensed : 0.0;
			if (runs > 0.0) {
				fraction = std::min(fraction, room >= runs ? 1.0 : room > 0.0 ? room / runs : 0.0);
			}
			if (own > 0.0) {
				const double left = room - fraction * runs;
				own = std::min(own, left >= rests ? 1.0 : left > 0.0 ? left / rests : 0.0);
			}
		}
		if (fraction > 0.0 && fraction < 1.0 && !stays_a_solution(table, upper, fraction)) {
			fraction = 1.0; // (Stage 1252) its last few quanta go with the rest
		}
		// of each solid: the liquid's share of what it carries, and what runs by itself (Stage 482: of what runs by itself
		// as given, the top of a sediment)
		const double solid_fraction = own > 0.0 ? std::min(1.0, carried * fraction + own) : carried * fraction;
		const bool from_given = own > 0.0 && !edge.solids_from.empty();
		const bool each = !edge.carried_of.empty(); // (Stage 485: each solid at its own share)
		std::vector<SpeciesAmount> amounts;
		for (size_t s = upper.amount.first(); s < upper.amount.size(); s = upper.amount.after(s)) {
			const SpeciesId id{ static_cast<int32_t>(s) };
			const SpeciesDef &def = table.species(id);
			if (upper.amount[s] <= 0 || def.wall) {
				continue;
			}
			const bool flows = def.phase == Phase::Liquid || def.phase == Phase::Aqueous;
			if (!flows && !(solids && def.phase == Phase::Solid)) {
				continue;
			}
			const double share = flows ? fraction : solid_fraction;
			int64_t moves = share >= 1.0 ? upper.amount[s] : static_cast<int64_t>(static_cast<double>(upper.amount[s]) * share);
			if (!flows && (from_given || each)) {
				const int64_t given = runs_by_itself(edge, upper, s);
				const double carries = (!each ? carried : s < edge.carried_of.size() && edge.carried_of[s] > 0.0 ? edge.carried_of[s] : 0.0) * fraction;
				moves = carries >= 1.0 ? upper.amount[s] : std::min(upper.amount[s], static_cast<int64_t>(static_cast<double>(upper.amount[s]) * carries) + (own >= 1.0 ? given : static_cast<int64_t>(static_cast<double>(given) * own)));
			}
			if (moves > 0) {
				amounts.push_back(SpeciesAmount{ id, Amount{ moves } });
			}
		}
		if (!amounts.empty()) {
			// (Stage 513: what its liquid carries, of the sizes it holds up; a sediment running by itself, every size alike)
			const Refusal refused = transfer(EdgeId{ static_cast<int32_t>(i) }, edge.a, amounts, enthalpy_carried(table, amounts, thermal.temperature), own > 0.0 ? std::span<const SizeShare>{} : edge.carried_sizes);
			CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
			if (fraction > 0.0) {
				held_up(edge.a, amounts, fraction * runs);
			}
			// what lands below (Stage 51): the liquid's volume and mass, for a column's jet
			for (const SpeciesAmount &m : amounts) {
				const SpeciesDef &def = table.species(m.species);
				if (def.phase == Phase::Liquid || def.phase == Phase::Aqueous) {
					const double mol = static_cast<double>(m.amount.quanta) * MOL_PER_QUANTUM;
					landed_m3_[static_cast<size_t>(edge.b.index)] += mol * molar_volume_at(table, def, thermal.temperature);
					landed_kg_[static_cast<size_t>(edge.b.index)] += mol * static_cast<double>(table.molar_mass_ug(m.species)) * 1e-9;
				}
			}
		}
	}
}

// What of a cell's solution runs out to spill `excess` m^3 of its condensed volume (at `kelvin`) into `into`: a share of
// the solution, what is dissolved in it as much as its liquid, of the solution's own volume (its solutes' volume with
// it), so that what runs out is the excess (Stage 27: of the liquid's alone, a solution spilled more than its excess,
// and left its vessel under-full); what it took, m^3. (Stage 441: the overflow's, and a wall's run-off's)
double Simulation::spill_out(CellId cell, double excess, double kelvin, CellId into, std::vector<int32_t> &spilled) {
	const SpeciesTable &table = world_.species();
	if (into.index < 0 || world_.held_off(Process::Overflow, into)) {
		return 0.0; // (Stage 266: held off where it would land, nothing spills)
	}
	const CellState &state = world_.snapshot_cell(cell);
	const Fill fill = fill_of(table, state, kelvin, &world_.open_meta());
	double liquid = 0.0, solids = 0.0, walls = 0.0; // m^3 (Stage 441: a wall's cell's glass, which runs nowhere)
	for (size_t s = state.amount.first(); s < state.amount.size(); s = state.amount.after(s)) {
		const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (state.amount[s] > 0 && (def.phase == Phase::Liquid || def.phase == Phase::Solid)) {
			(def.wall ? walls : def.phase == Phase::Liquid ? liquid : solids) += static_cast<double>(state.amount[s]) * MOL_PER_QUANTUM * molar_volume_at(table, def, kelvin);
		}
	}
	if (!fill.defined || !(liquid > 0.0) || !(excess > 0.0)) {
		return 0.0; // solids alone: nothing can run out (V2 reports it)
	}
	// (Stage 1478) the solution's own volume, its liquid's alone only where that is not known: it took the larger of the
	// two, and a solution smaller than its liquid (its solutes' volume below nought: aluminium sulfate's, by 0.6 % at
	// 0.3 mol/kg) spilled that much too little each round, three rounds leaving its vessel over its brim (V2)
	const double own = fill.condensed - solids - walls;
	const double solution = own > 0.0 ? own : liquid;
	const double fraction = excess < solution ? excess / solution : 1.0;
	std::vector<SpeciesAmount> amounts;
	for (size_t s = state.amount.first(); s < state.amount.size(); s = state.amount.after(s)) {
		const SpeciesId id{ static_cast<int32_t>(s) };
		const SpeciesDef &def = table.species(id);
		if (state.amount[s] > 0 && !def.wall && (def.phase == Phase::Liquid || def.phase == Phase::Aqueous)) {
			// rounded so that what is left fits: up, or (Stage 65) down for a solute whose apparent volume is below
			// nought (an ion's on the ions' footing: OH-, the carbonates), whose quantum more taken leaves more room
			const double share = static_cast<double>(state.amount[s]) * fraction;
			auto out = static_cast<int64_t>(share);
			// (Stage 427: its partial molar volume, its own and its share of the volume of mixing fill_of reads)
			out += static_cast<double>(out) < share && !(partial_molar_volume(table, state, id, kelvin) < 0.0) ? 1 : 0;
			amounts.push_back(SpeciesAmount{ id, Amount{ out < state.amount[s] ? out : state.amount[s] } });
		}
	}
	EdgeId edge;
	const std::span<const Edge> edges = world_.edges();
	for (const int32_t i : world_.edges_of(cell)) { // (Stage 267: the cell's own, in order; the last found)
		const Edge &e = edges[static_cast<size_t>(i)];
		if (e.open && !e.drain && e.phases == PHASES_LIQUID && ((e.a == cell && e.b == into) || (e.a == into && e.b == cell))) {
			edge = EdgeId{ i };
		}
	}
	if (edge.index < 0 && world_.connect(cell, into, PHASES_LIQUID, &edge) != Refusal::None) {
		return 0.0;
	}
	if (world_.held_off(Process::Overflow, world_.edges()[static_cast<size_t>(edge.index)])) {
		return 0.0; // (Stage 266)
	}
	const Refusal refused = transfer(edge, cell, amounts, enthalpy_carried(table, amounts, thermal(cell).temperature));
	CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
	if (std::find(spilled.begin(), spilled.end(), into.index) == spilled.end()) {
		spilled.push_back(into.index);
	}
	return fraction * solution;
}

// (Stage 441, GAME_SPEC §11 "Deposits") What lies on a wall past its hold runs off before the step's settling: into its own
// vessel or what it stands in, which the settling makes up to its gas and the overflow spills on from (a vessel's gas
// made up after it took its drops: an open vessel at the room's pressure as the step ends)
void Simulation::run_off() {
	const SpeciesTable &table = world_.species();
	std::vector<int32_t> spilled;
	// a wall's cell (one that holds a wall: a vessel's ring of glass) given a brim and
	// a spill: what liquid it holds over its brim (its condensate's hold on the glass) runs to its spill
	for (int32_t c = 0; c < world_.cell_count(); ++c) {
		const CellId cell{ c };
		const CellMeta &meta = world_.meta(cell);
		if (meta.rigid || !(meta.brim > 0.0) || meta.spill_to < 0 || meta.frozen || meta.reservoir || world_.held_off(Process::Overflow, cell)) {
			continue;
		}
		const CellState &state = world_.snapshot_cell(cell);
		const Thermal &at = thermal(cell);
		const double kelvin = at.defined ? at.temperature : T0;
		bool wall = false;
		double held = 0.0; // m^3 of what is not its wall
		for (size_t s = state.amount.first(); s < state.amount.size(); s = state.amount.after(s)) {
			const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
			if (state.amount[s] > 0) {
				wall = wall || def.wall;
				held += !def.wall && (def.phase == Phase::Liquid || def.phase == Phase::Solid) ? static_cast<double>(state.amount[s]) * MOL_PER_QUANTUM * molar_volume_at(table, def, kelvin) : 0.0;
			}
		}
		// (Stage 1478) measured as its spill measures it, the solution's own volume and not its parts': a film of ethanol
		// and water is up to 3 % smaller than the two apart, and a film's worth over its hold by its parts was more than
		// the whole film by its own volume, so the spill took all of it and left the wall dry (the hold is the film's own)
		if (wall && held > 0.0) {
			if (const Fill fill = fill_of(table, state, kelvin, &world_.open_meta()); fill.defined && fill.condensed > 0.0) {
				held = fill.condensed;
			}
		}
		if (wall && held > meta.brim) {
			spill_out(cell, held - meta.brim, kelvin, CellId{ meta.spill_to }, spilled);
		}
	}
}

// Overflow (GAME_SPEC §6): a rigid cell that holds more solids and liquids
// than its volume spills the excess of its liquid, with what is dissolved in
// it, into the world's spill cell. After settling, which has by then pushed
// out all its gas: it is left exactly full of liquid.
void Simulation::overflow() {
	const CellId spill = world_.spill();
	// (Stage 264) where a cell's excess goes: its own spill (its vessel's coat), else the world's
	const auto spill_of = [&](CellId cell) { return world_.meta(cell).spill_to >= 0 ? CellId{ world_.meta(cell).spill_to } : spill; };
	bool any = spill.index >= 0;
	for (int32_t c = 0; c < world_.cell_count() && !any; ++c) {
		any = world_.meta(CellId{ c }).spill_to >= 0;
	}
	if (!any) {
		return;
	}
	const SpeciesTable &table = world_.species();
	std::vector<int32_t> spilled; // the spills that took something
	// what of a cell's solution runs out to spill `excess` m^3 of its condensed volume (at `kelvin`): a share of the
	// solution, what is dissolved in it as much as its liquid, of the solution's own volume (its solutes' volume with
	// it), so that what runs out is the excess (Stage 27: of the liquid's alone, a solution spilled more than its
	// excess, and left its vessel under-full); what it took, m^3
	const auto spill_from = [&](CellId cell, double excess, double kelvin, CellId into) { return spill_out(cell, excess, kelvin, into, spilled); };
	for (const int32_t c : world_.cells_of(CellRole::Rigid)) { // (GAME_SPEC §4.9, Stage 268)
		const CellId cell{ c };
		const CellMeta &meta = world_.meta(cell);
		if (meta.sealed || meta.frozen || world_.held_off(Process::Overflow, cell)) {
			continue; // a sealed cell lets nothing out (Stage 28); a frozen one does nothing (Stage 61); nor one it is held off in (Stage 266)
		}
		// (Stage 264) and what stands over its brim
		// (Stage 768) less the room its boiling liquid's vapour takes in it: what that lifts past the brim runs over
		const double holds = std::max(meta.volume + meta.brim - meta.swell, 0.0);
		// (Stage 411) read again at the temperature a spill leaves: its solutes rounded to whole quanta, what runs
		// out is not quite a share of the solution, nor its excess heat the share's; where most of a small vessel's
		// warm water runs out at once (a syringe's plunger pushed home) the rest's temperature moves by some 3e-7 K, and
		// its water grown by it passes the ten-billionth the spill leaves
		for (int round = 0; round < 3; ++round) {
			const Thermal &at = thermal(cell);
			const double kelvin = at.defined ? at.temperature : T0; // its liquids grown to its temperature (Stage 67)
			const Fill fill = fill_of(table, world_.snapshot_cell(cell), kelvin, &world_.open_meta());
			if (!fill.defined || !(fill.condensed > holds)) {
				break;
			}
			// (Stage 65) to a ten-billionth under its volume: a solution's solutes carried out leave its temperature a
			// hundred-millionth of a kelvin other, and its liquid grown by it, past its volume by a part in 1e12
			if (!(spill_from(cell, fill.condensed - holds + meta.volume * 1e-10, kelvin, spill_of(cell)) > 0.0)) {
				break;
			}
		}
	}
	// (Stage 71) a column that holds more than its vessel (another stood in it, its liquids grown): its excess spills
	// from its topmost liquid down, what runs over the brim
	find_columns();
	for (const Column &col : columns_) {
		const CellMeta &top = world_.meta(col.top);
		if (top.sealed || !(top.column_volume > 0.0)) {
			continue;
		}
		// (Stage 112) a split vessel's two sides with their top, as one: what they hold together; spilled from the
		// top's film, then from each side by its share
		const Column *other = nullptr;
		if (col.share < 1.0) {
			if (col.side != 0) {
				continue; // (with the left)
			}
			for (const Column &c : columns_) {
				other = c.top == col.top && &c != &col ? &c : other;
			}
		}
		const auto kelvin_of = [&](CellId c) {
			const Thermal &t = thermal(c);
			return t.defined && t.temperature > 0.0 ? t.temperature : T0;
		};
		double held = 0.0;
		for (const CellId c : col.cells) {
			const Fill f = fill_of(table, world_.snapshot_cell(c), kelvin_of(c), &world_.open_meta());
			held += f.defined ? f.condensed : 0.0;
		}
		for (size_t i = 1; other != nullptr && i < other->cells.size(); ++i) {
			const Fill f = fill_of(table, world_.snapshot_cell(other->cells[i]), kelvin_of(other->cells[i]), &world_.open_meta());
			held += f.defined ? f.condensed : 0.0;
		}
		double excess = held - std::max(top.column_volume + top.brim - top.swell, 0.0); // (Stage 264: and what stands over its brim; Stage 768: less its vapour's room)
		if (!(excess > top.column_volume * 1e-9)) {
			continue; // within what CL1 allows: as it was
		}
		excess += top.column_volume * 1e-10; // (Stage 88: to a ten-billionth under its volume, as a cell's own spill is: V2)
		if (other == nullptr) {
			for (size_t i = 0; i < col.cells.size() && excess > 0.0; ++i) {
				excess -= spill_from(col.cells[i], excess, kelvin_of(col.cells[i]), spill_of(col.top));
			}
		} else {
			excess -= spill_from(col.top, excess, kelvin_of(col.top), spill_of(col.top));
			for (const Column *c : { &col, other }) {
				double its = std::max(excess, 0.0) * c->share;
				for (size_t i = 1; i < c->cells.size() && its > 0.0; ++i) {
					its -= spill_from(c->cells[i], its, kelvin_of(c->cells[i]), spill_of(col.top));
				}
			}
		}
		// (Stage 88) what is left closes up: a spill that emptied a layer (a plunger pushed home on layered liquid)
		// leaves none holding anything under an empty one (CL1): each such layer moves up into the place, whole, with
		// all its energy; and the top is the size its layers leave
		const auto holds = [&](CellId c) {
			const CellState &x = world_.snapshot_cell(c);
			return std::any_of(x.amount.begin(), x.amount.end(), [](int64_t a) { return a != 0; });
		};
		for (const Column *c : { &col, other }) {
			if (c == nullptr) {
				continue;
			}
			for (size_t i = 1; i < c->cells.size(); ++i) {
				if (holds(c->cells[i])) {
					continue;
				}
				size_t j = i + 1;
				while (j < c->cells.size() && !holds(c->cells[j])) {
					++j;
				}
				if (j == c->cells.size()) {
					break;
				}
				const CellState &x = world_.snapshot_cell(c->cells[j]);
				std::vector<SpeciesAmount> amounts;
				for (size_t s = x.amount.first(); s < x.amount.size(); s = x.amount.after(s)) {
					if (x.amount[s] > 0 && !table.species(SpeciesId{ static_cast<int32_t>(s) }).wall) {
						amounts.push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(s) }, Amount{ x.amount[s] } });
					}
				}
				const Energy all{ x.energy };
				for (size_t k = j; k > i; --k) {
					const Refusal refused = transfer(c->up[k - 1], c->cells[k], amounts, all);
					CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
				}
			}
		}
		double below = 0.0;
		for (const Column *c : { &col, other }) {
			for (size_t i = 1; c != nullptr && i < c->cells.size(); ++i) {
				const Fill f = fill_of(table, world_.snapshot_cell(c->cells[i]), kelvin_of(c->cells[i]), &world_.open_meta());
				below += f.defined ? f.condensed : 0.0;
			}
		}
		const double size = top.column_volume - below;
		if (size > 0.0 && size != top.volume) {
			// (Stage 1680: told, for the settling before it has moved the top's gas by the room it had then)
			const Refusal refused = world_.resize_column_top(col.top, size, true);
			CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
			thermal_valid_[static_cast<size_t>(col.top.index)] = 0;
		}
	}
	// (Stage 51) what spilled meets what the spill cell holds after this step's settling: it is brought to its fast
	// equilibria here, as every cell is at a step's end (P1)
	for (const int32_t into : spilled) {
		if (thermal(CellId{ into }).defined) {
			project(CellId{ into });
		}
	}
}

// Gas exchanged by diffusion along an edge that exchanges it (GAME_SPEC §6, Stage 50: an open vessel's mouth): each
// gas crosses from where its mole fraction is the higher, at 1 atm, D c G (x_a - x_b) mol/s, D its diffusion in air
// at the two cells' mean temperature, c the gas's molar density there, G the edge's area over length; over the step,
// the exact relaxation of the two cells' fractions toward each other (never past equal), with its own enthalpy.
// (Stage 111) And by buoyancy, Q c (x_a - x_b) mol/s, Q the edge's convection (m^3/s each way): every gas alike.
// (Stage 507, GAME_SPEC §11) A gas a cell's rated reactions burn while its mouth brings it: react() has taken the step's
// burning before the exchange, which alone would fill the cell from what that left, `(x_out N - n)(1 - e^-l)`, l = rate h /
// N, its inflow falling as it fills though what comes is burned as it comes. Here the gas is held by both over the step, n' =
// rate (x_out - n / N) - k n from what the cell held before the burning, k the burning's own (what it left of that, e^-kh):
// what crosses is the mouth's part of it. What crosses past the mouth's own answer displaces as much of the gas the cell
// holds, each by its share of it (a mouth's two streams are one volume). Mol, signed a to b, to add to each gas's
// exchange; empty where neither end burned a gas.
template <typename Rate>
std::vector<double> Simulation::burned_in(const Edge &e, const CellState &a, const CellState &b, double na, double nb, const Rate &rate_of) const {
	std::vector<double> add;
	if (flows_.reactions == 0 || reactions_.empty()) {
		return add;
	}
	const SpeciesTable &table = world_.species();
	for (const bool at_a : { true, false }) {
		const CellState &held = at_a ? a : b, &outside = at_a ? b : a;
		const auto cell = static_cast<size_t>(at_a ? e.a.index : e.b.index);
		if (cell >= flowed_.size() || flowed_[cell] == 0 || cell >= flows_.extent.size()) {
			continue;
		}
		const double total = at_a ? na : nb, out_total = at_a ? nb : na; // mol
		std::map<int32_t, double> used, asked; // quanta, by gas: what they took, and what their rates asked past that
		// (Stage 515) its rate from what the law asks of the step, not from what the last step's correction (close_rates)
		// left of it: an order under one burns a trace whole, and a hundredth held back is no slow burning
		for (const RateBegan &began : guide_rates_) {
			if (began.cell == static_cast<int32_t>(cell) && began.reaction >= 0 && static_cast<size_t>(began.reaction) < flows_.extent[cell].size()) {
				const auto r = static_cast<size_t>(began.reaction);
				const double extent = static_cast<double>(flows_.extent[cell][r]);
				if (extent != 0.0) {
					for (const Term &term : reactions_[r].terms()) {
						if (table.species(term.species).phase == Phase::Gas) {
							asked[term.species.index] -= static_cast<double>(term.nu) * (began.wanted - extent);
						}
					}
				}
			}
		}
		// (Stage 533) and a law of the first order in its gas at its own rate, k h what it asks of what is held: a step longer
		// than its time constant takes all of that, and is no infinite rate
		std::map<int32_t, double> laws; // quanta, by gas
		for (const BurnAsked &x : burn_asked_) {
			if (x.cell == static_cast<int32_t>(cell)) {
				laws[x.driver] += std::fabs(static_cast<double>(reactions_[static_cast<size_t>(x.reaction)].nu(SpeciesId{ x.driver }))) * x.wanted;
			}
		}
		const SparseCounts &went = flows_.extent[cell];
		for (size_t r = went.first(); r < reactions_.size() && r < went.size(); r = went.after(r)) {
			const int64_t extent = went[r];
			for (const Term &term : reactions_[r].terms()) {
				if (table.species(term.species).phase == Phase::Gas) {
					used[term.species.index] -= static_cast<double>(term.nu) * static_cast<double>(extent);
				}
			}
		}
		double more = 0.0, holds = 0.0; // mol in past the mouth's own answer; mol of gas the cell holds
		std::vector<double> in(held.amount.size(), 0.0);
		for (const auto &[s, quanta] : used) {
			if (!(quanta > 0.0)) {
				continue;
			}
			const auto k = static_cast<size_t>(s);
			const double l = rate_of(SpeciesId{ s }) * step_seconds_ / total;
			if (!(l > 0.0)) {
				continue;
			}
			const double left = static_cast<double>(held.amount[k]) * MOL_PER_QUANTUM, had = left + quanta * MOL_PER_QUANTUM;
			const double full = static_cast<double>(outside.amount[k]) * MOL_PER_QUANTUM / out_total * total; // what it holds at the outside's fraction
			// (a last quantum left is all of it burned: its logarithm would say how many quanta there were, not how fast)
			// (Stage 515: what the law's own asking would have left: less than the step did, where its correction held some back)
			const double short_of = left - std::max(asked[s], 0.0) * MOL_PER_QUANTUM;
			const double run_out = short_of > 1.5 * MOL_PER_QUANTUM ? -chem::log(short_of / had) : 1e9;
			const double sink = laws.count(s) != 0 ? laws[s] * MOL_PER_QUANTUM / had : run_out, both = sink + l, steady = l * full / both;
			// (what came in the last step burned in none of it, so the cell is found fuller than the two together keep it: at a
			// steady burning by just sink / (1 - e^-sink))
			// (Stage 533: a first-order law takes k h of it, all of it at most: just k h there where that is past one)
			const double began = laws.count(s) != 0 ? had / std::max(sink, 1.0) : sink > 1e-9 ? had * (1.0 - chem::exp(-sink)) / sink : had;
			const double crossed = l * (full - steady) - l * (began - steady) * (1.0 - chem::exp(-both)) / both;
			// (Stage 515) brought in and burned as it comes (over a time constant of its burning a step): the two are solved
			// over the step, which is the guide's only by how near what crosses is to filling the cell to the outside's
			// fraction, the most an exchange may (E1); and a trace of the cell's gas by that trace, as any gas (Stage 342)
			if (guiding_ && sink >= 1.0 && full > left) {
				const double in_step = std::max(crossed, 0.0);
				guide_burned_.push_back(MouthBurned{ static_cast<int32_t>(cell), s, std::min(in_step / (full - left), in_step / (guide_limits_.share * GUIDE_GAS_TRACE * total)) });
			}
			in[k] = crossed - (full - left) * (1.0 - chem::exp(-l));
			more += in[k];
		}
		if (more == 0.0) {
			continue;
		}
		for (size_t k = held.amount.first(); k < held.amount.size(); k = held.amount.after(k)) {
			const SpeciesId id{ static_cast<int32_t>(k) };
			if (held.amount[k] > 0 && table.species(id).phase == Phase::Gas) {
				holds += static_cast<double>(held.amount[k]) * MOL_PER_QUANTUM;
			}
		}
		add.resize(held.amount.size(), 0.0);
		for (size_t k = 0; k < held.amount.size(); ++k) {
			const SpeciesId id{ static_cast<int32_t>(k) };
			double crosses = in[k];
			if (holds > 0.0 && held.amount[k] > 0 && table.species(id).phase == Phase::Gas) {
				crosses -= more * static_cast<double>(held.amount[k]) * MOL_PER_QUANTUM / holds;
			}
			add[k] += at_a ? -crosses : crosses;
		}
	}
	return add;
}

// (Stage 753, GAME_SPEC §6 Gas layers) each gas cell's layer as the step ends, over the step: what came of its gases in it
// lies as the layer, what went took the layer's share at its mouth, and it mixed at its rate. As the step ends, not as
// its exchange began: what the lab reads of its gas at its mouth before the next step (its buoyancy's drive) is its layer
// as it is, and the time it mixed over is the time the gas came in (a second's step read a layer a second old)
void Simulation::settle_layers() {
	const int32_t cells = world_.cell_count();
	for (int32_t c = 0; c < cells; ++c) {
		const CellMeta &m = world_.meta(CellId{ c });
		if (m.gas_height > 0.0 && m.layer_species[0] >= 0) {
			world_.settle_layer(CellId{ c }, world_.snapshot_cell(CellId{ c }), step_seconds_);
		}
	}
}

void Simulation::exchange_gases() {
	exchanged_.clear();
	guide_burned_.clear();
	const SpeciesTable &table = world_.species();
	const std::span<const Edge> edges = world_.edges();
	// (Stage 111) every edge's exchange from the fractions as the process began: two vessels alike on one room's air
	// exchange alike, whatever their order
	const auto exchanges = [&](const Edge &e) {
		return e.open && !e.column && (e.exchange > 0.0 || e.convection > 0.0) && (e.phases & PHASES_GAS) != 0 && !world_.meta(e.a).reservoir && !world_.meta(e.b).reservoir &&
			!world_.held_off(Process::Exchange, e);
	};
	std::map<int32_t, CellState> began;
	std::map<int32_t, double> began_k, began_pa;
	const std::span<const int32_t> mouths = world_.links(LinkKind::Mouth); // (Stage 267: the edges that exchange, in order)
	for (const int32_t at : mouths) {
		const Edge &e = edges[static_cast<size_t>(at)];
		if (exchanges(e)) {
			for (const CellId c : { e.a, e.b }) {
				if (began.try_emplace(c.index, world_.snapshot_cell(c)).second) {
					began_k[c.index] = thermal(c).temperature;
					began_pa[c.index] = thermal(c).pressure > 0.0 ? thermal(c).pressure : world_.room_pressure(); // (Stage 101)
				}
			}
		}
	}
	// (Stage 753, GAME_SPEC §6 Gas layers) a layered cell's gas read at its mouth's height, its layer's mean over the step
	// from where the last step left it (settle_layers) and what of its gases came since (this step's reactions): what of
	// a heavy gas lies low is not at the mouth, what of a light one lies high is
	std::map<int32_t, std::vector<double>> at_mouth;
	for (const auto &[index, state] : began) {
		const CellMeta &m = world_.meta(CellId{ index });
		double f = 0.0;
		for (const int32_t s : m.layer_species) {
			f += s >= 0 ? static_cast<double>(state.amount[static_cast<size_t>(s)]) * MOL_PER_QUANTUM : 0.0;
		}
		if (m.gas_height > 0.0 && m.layer_species[0] >= 0 && (m.layered > 0.0 || f > m.layer_seen)) {
			world_.gas_at_over(CellId{ index }, state, m.gas_mouth, step_seconds_, at_mouth[index]);
		}
	}
	for (const int32_t at : mouths) {
		const auto i = static_cast<size_t>(at);
		const Edge e = edges[i];
		if (!exchanges(e)) {
			continue;
		}
		const CellState &a = began.at(e.a.index), &b = began.at(e.b.index);
		const auto layer_a = at_mouth.find(e.a.index), layer_b = at_mouth.find(e.b.index);
		const std::vector<double> *read_a = layer_a == at_mouth.end() ? nullptr : &layer_a->second, *read_b = layer_b == at_mouth.end() ? nullptr : &layer_b->second;
		double na = 0.0, nb = 0.0;
		for (size_t s = either_from(a.amount, b.amount, 0); s < a.amount.size(); s = either_from(a.amount, b.amount, s + 1)) {
			if (table.species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Gas) {
				na += static_cast<double>(a.amount[s]) * MOL_PER_QUANTUM;
				nb += static_cast<double>(b.amount[s]) * MOL_PER_QUANTUM;
			}
		}
		if (!(na > 0.0) || !(nb > 0.0)) {
			continue;
		}
		const double ta = began_k.at(e.a.index), tb = began_k.at(e.b.index), t = 0.5 * (ta + tb);
		if (!(t > 0.0)) {
			continue;
		}
		// (the gas's molar density at one atmosphere, as its diffusivity is: their product is the pressure's alone; Stage
		// 101: a volume a second by buoyancy carries the moles of the pressure it is at, the two cells' mean as it began)
		const double c = P_ATMOSPHERE / (GAS_CONSTANT * t), inverse = 1.0 / na + 1.0 / nb;
		const double c_q = 0.5 * (began_pa.at(e.a.index) + began_pa.at(e.b.index)) / (GAS_CONSTANT * t);
		// (Stage 507) the gases each end's rated reactions burned in the step, and what that brings in (burned_in): mol,
		// signed a to b, by species; none where nothing burned
		const std::vector<double> burned = burned_in(e, a, b, na, nb, [&](SpeciesId id) {
			const double d = e.exchange > 0.0 ? gas_diffusion(table, id, t) : 0.0;
			return (d > 0.0 ? d * c * e.exchange : 0.0) + c_q * e.convection_of(id); // (Stage 721: a wet vessel's vapours damped)
		});
		for (size_t s = either_from(a.amount, b.amount, 0); s < a.amount.size(); s = either_from(a.amount, b.amount, s + 1)) {
			if (a.amount[s] == 0 && b.amount[s] == 0) {
				continue; // (Stage 75: before its diffusion, a power, is worked out)
			}
			const SpeciesId id{ static_cast<int32_t>(s) };
			if (table.species(id).phase != Phase::Gas) {
				continue; // (Stage 111: only gases cross by exchange, by diffusion or by buoyancy)
			}
			const double d = e.exchange > 0.0 ? gas_diffusion(table, id, t) : 0.0;
			const double rate = (d > 0.0 ? d * c * e.exchange : 0.0) + c_q * e.convection_of(id); // mol/s per unit of fraction (Stage 721)
			if (!(rate > 0.0)) {
				continue;
			}
			// (Stage 753) a layered cell's gas at its mouth's height
			const double xa = read_a != nullptr ? (*read_a)[s] : static_cast<double>(a.amount[s]) * MOL_PER_QUANTUM / na;
			const double xb = read_b != nullptr ? (*read_b)[s] : static_cast<double>(b.amount[s]) * MOL_PER_QUANTUM / nb;
			double mol = std::fabs(xa - xb) / inverse * (1.0 - chem::exp(-rate * inverse * step_seconds_));
			const bool down = xa > xb; // from a to b
			// (Stage 753) read at a layer's mouth, never against the cells' means nor past them: the world's entropy is the
			// means' (T2), and the air over a heavy layer, read there, would leave a cell whose mean holds less of it
			if (read_a != nullptr || read_b != nullptr) {
				const double ma = static_cast<double>(a.amount[s]) * MOL_PER_QUANTUM / na, mb = static_cast<double>(b.amount[s]) * MOL_PER_QUANTUM / nb;
				mol = (ma > mb) == down && ma != mb ? std::min(mol, std::fabs(ma - mb) / inverse) : 0.0;
			}
			if (!burned.empty() && burned[s] != 0.0) { // (Stage 507)
				// (never against its fraction nor past equal fractions, E1: what the burning adds may stop a gas, not turn it)
				mol = std::clamp(mol + (down ? burned[s] : -burned[s]), 0.0, std::fabs(xa - xb) / inverse);
			}
			const int64_t have = world_.snapshot_cell(down ? e.a : e.b).amount[s]; // (what it holds now: an earlier edge may have taken some)
			// (Stage 116) what is under a quantum carried, signed a to b: a gas crossing a few quanta a step at its rate
			const int64_t signed_q = carry_over(carry_key(Process::Exchange, static_cast<int32_t>(i), static_cast<int32_t>(s)), (down ? mol : -mol) / MOL_PER_QUANTUM);
			const int64_t q = std::min(signed_q < 0 ? -signed_q : signed_q, have);
			if (q <= 0) {
				continue;
			}
			const CellId from = down ? e.a : e.b;
			const SpeciesAmount moved[] = { SpeciesAmount{ id, Amount{ q } } };
			const Energy carried = exhaust(EdgeId{ static_cast<int32_t>(i) }, from, moved, enthalpy_carried(table, moved, down ? ta : tb), down ? ta : tb); // (Stage 302)
			const Refusal refused = transfer(EdgeId{ static_cast<int32_t>(i) }, from, moved, carried);
			CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
			exchanged_.push_back(Exchanged{ EdgeId{ static_cast<int32_t>(i) }, from, down ? e.b : e.a, id, down ? xa : xb, down ? xb : xa, down ? na : nb, down ? nb : na, q });
		}
	}
	deposit_on_walls(began); // (Stage 425: a wall's face is the gas's exchange with it)
}

// (Stage 425, GAME_SPEC §11 "Deposits") A gas's vapour X meets each wall's face (Edge::deposit: h_m A, the lab's, from
// the face's heat coefficient by Chilton and Colburn's analogy) and crosses it down its mole fraction's difference from
// x_w, its saturation over X(s) at the wall's temperature: h_m A c (x - x_w) mol/s, c the gas's molar density at the
// face (its pressure, the gas's and the wall's mean temperature). A gas's walls together, from its amount n as the part
// began: dn/dt = -sum k_i (n - n_i), k_i = h_m A c / n_gas and n_i = x_wi n_gas, solved over the step (n_inf =
// sum k_i n_i / K, K = sum k_i), each wall taking k_i times the integral of (n - n_i). Over its saturation X is made the
// wall's solid, its enthalpy at the gas's temperature carried to the wall (the latent heat the wall's); under it, the
// wall's deposit sublimes back, the gas's enthalpy at the wall's temperature taken from the wall. Bare glass takes the
// first molecule (no barrier) and gives nothing.
bool Simulation::wall_face(CellId cell) const {
	const std::span<const Edge> edges = world_.edges();
	for (const int32_t at : world_.links(LinkKind::Wall)) {
		if (edges[static_cast<size_t>(at)].a == cell) {
			return true;
		}
	}
	return false;
}

// (Stage 441) the condensed species of a wall's pair (its one term with nu < 0)
static SpeciesId wall_condensed(const Reaction &r) {
	SpeciesId c;
	for (const Term &t : r.terms()) {
		c = t.nu < 0 ? t.species : c;
	}
	return c;
}

// (Stage 692) J/mol a pair's vapour takes over its condensed species at a temperature
static double wall_latent(const SpeciesTable &table, SpeciesId vapour, SpeciesId condensed, double kelvin) {
	const SpeciesDef &as = table.species(vapour), &of = table.species(condensed);
	return as.hf - of.hf + (as.cp - of.cp) * (kelvin - T0);
}

// (Stage 441) A vapour over its own liquid in its gas's cell, the two a fast equilibrium (water's steam over the water): the
// liquid holds the gas at its balance all through the step, so its faces take at that fraction, not at one that falls as
// they take. Read at its fraction as the Exchange began (`start`, before its mouth took its share: the liquid makes up what
// the mouth takes all through the step), by the gas's amount now; and as the liquid's temperature moves over the step,
// as its saturation moves from where it stood as the step began (`stood`). `liquid`: quanta of it
struct WallHold {
	bool by_liquid = false;
	double liquid = 0.0, n_held = 0.0;
};
static WallHold wall_hold(const SpeciesTable &table, const std::vector<const Reaction *> &group, const CellState &began, const CellState *start, size_t x, double n_gas, double n0) {
	WallHold out;
	for (const Reaction *pair : group) {
		out.liquid += pair->kinetics().law == Kinetics::Law::Equilibrium ? static_cast<double>(began.amount[static_cast<size_t>(wall_condensed(*pair).index)]) : 0.0;
	}
	out.by_liquid = out.liquid > 0.0;
	out.n_held = n0;
	if (out.by_liquid && start != nullptr) {
		double was = 0.0;
		for (size_t s = start->amount.first(); s < start->amount.size(); s = start->amount.after(s)) {
			was += table.species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Gas ? static_cast<double>(start->amount[s]) * MOL_PER_QUANTUM : 0.0;
		}
		out.n_held = was > 0.0 && x < start->amount.size() ? static_cast<double>(start->amount[x]) * MOL_PER_QUANTUM / was * n_gas : n0;
	}
	return out;
}
// what the liquid holds at a temperature for what it held as the step began: its saturation's, then and there
static double wall_hold_ratio(const SpeciesTable &table, const std::vector<const Reaction *> &group, const CellState &began, double stood, double kelvin, double pressure, const CellMeta *meta) {
	double ratio = 1.0;
	if (stood > 0.0 && kelvin > 0.0) {
		for (const Reaction *pair : group) {
			if (pair->kinetics().law == Kinetics::Law::Equilibrium && began.amount[static_cast<size_t>(wall_condensed(*pair).index)] > 0) {
				const double was = saturation_fraction(table, pair->terms(), stood, pressure, meta);
				ratio = was > 0.0 ? saturation_fraction(table, pair->terms(), kelvin, pressure, meta) / was : 1.0;
			}
		}
	}
	return ratio;
}

Simulation::FaceList Simulation::list_faces() const {
	FaceList out;
	const std::span<const int32_t> faces = world_.links(LinkKind::Wall);
	const std::span<const Edge> edges = world_.edges();
	const SpeciesTable &table = world_.species();
	// (Stage 591, GAME_SPEC §6 "The wall") a face read along its height is one entry a knot: each its share of the face,
	// at its glass's temperature there, giving back only what lies at it
	for (const int32_t at : faces) {
		const Edge &e = edges[static_cast<size_t>(at)];
		if (e.open && e.deposit > 0.0 && !world_.held_off(Process::Exchange, e) && !world_.meta(e.a).reservoir && !world_.meta(e.b).reservoir && !world_.meta(e.a).frozen &&
				!world_.meta(e.b).frozen) {
			const FaceKnots *read = world_.face_knots(EdgeId{ at });
			const size_t n = read != nullptr ? read->knots.size() : 1;
			for (size_t j = 0; j < n; ++j) {
				out.by_gas[e.b.index].push_back(at);
				out.knot_of[e.b.index].push_back(read != nullptr ? static_cast<int32_t>(j) : -1);
			}
		}
	}
	// (Stage 441) each gas's vapours (wall_groups_: a condensed species to its vapour, a liquid's or a solid's, whatever its
	// law) that its cell or one of its faces' walls holds, as a vapour or condensed, in the species' order: any other has
	// nothing to take and nothing to give
	for (const auto &[gas_index, list] : out.by_gas) {
		std::vector<int32_t> &of = out.vapours[gas_index];
		const auto held_in = [&](CellId cell) {
			world_.snapshot_cell(cell).amount.each([&](size_t s, int64_t) {
				of.insert(of.end(), wall_groups_of_[s].begin(), wall_groups_of_[s].end());
			});
		};
		held_in(CellId{ gas_index });
		for (size_t i = 0; i < list.size(); ++i) {
			if (i == 0 || list[i] != list[i - 1]) { // (a face's knots one after another: its wall once)
				held_in(edges[static_cast<size_t>(list[i])].a);
			}
		}
		std::sort(of.begin(), of.end());
		of.erase(std::unique(of.begin(), of.end()), of.end());
	}
	// (Stage 441) a wall's condensate of a vapour is on one side of its glass: the face whose gas holds the most of that
	// vapour (its fraction; the first such in the edges' order), the side it gives back to. One cell holds a ring's
	// glass and what lies on both its sides: what one side's gas left there is never given to the other's. (Stage 670) A
	// face read at its knots says its side itself, and gives back by that
	for (const auto &[gas_index, list] : out.by_gas) {
		const CellState &g = world_.snapshot_cell(CellId{ gas_index });
		double n = 0.0;
		for (size_t s = g.amount.first(); s < g.amount.size(); s = g.amount.after(s)) {
			n += table.species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Gas ? static_cast<double>(g.amount[s]) : 0.0;
		}
		for (const int32_t v : out.vapours[gas_index]) {
			const int32_t vapour_index = wall_groups_[static_cast<size_t>(v)].first;
			const double share = n > 0.0 ? static_cast<double>(g.amount[static_cast<size_t>(vapour_index)]) / n : 0.0;
			for (size_t i = 0; i < list.size(); ++i) {
				const int32_t at = list[i];
				if (i > 0 && at == list[i - 1]) {
					continue; // (a face's knots one after another: the face once)
				}
				const auto key = std::make_pair(edges[static_cast<size_t>(at)].a.index, vapour_index);
				const auto found = out.wet.find(key);
				if (found == out.wet.end() || share > found->second.first || (share == found->second.first && at < found->second.second)) {
					out.wet[key] = { share, at };
				}
			}
		}
	}
	return out;
}

void Simulation::weigh_vapour(const FaceList &faces, int32_t gas_index, int32_t vapour_index, const std::vector<const Reaction *> &group, const std::vector<double> &kelvin,
		const std::vector<double> &share, double n_held, double n_gas, double pressure, double gas_kelvin, VapourWeights &out) const {
	const SpeciesTable &table = world_.species();
	const std::span<const Edge> edges = world_.edges();
	const std::vector<int32_t> &list = faces.by_gas.at(gas_index), &knots = faces.knot_of.at(gas_index);
	const CellId gas{ gas_index };
	const SpeciesId vapour{ vapour_index };
	out.k.assign(list.size(), 0.0);
	out.held.assign(list.size(), 0.0);
	out.stable.assign(list.size(), 0);
	out.gives_back.assign(list.size(), 0);
	out.sum_k = out.sum_kn = 0.0;
	// what the stable pair holds the gas at, at a temperature: the least of the pairs'
	const auto least_held = [&](double t, size_t &stable) {
		double held = 0.0;
		for (size_t p = 0; p < group.size(); ++p) {
			const double h = saturation_fraction(table, group[p]->terms(), t, pressure, &world_.meta(gas)) * n_gas;
			if (p == 0 || h < held) {
				held = h;
				stable = p;
			}
		}
		return held;
	};
	// which entries may give back (their wall holds a pair's condensed at their knot), the cheap reads first
	std::vector<char> gives(list.size(), 0);
	double coldest_dry = 0.0; // K: the coldest entry that gives nothing back
	for (size_t i = 0; i < list.size(); ++i) {
		const Edge &e = edges[static_cast<size_t>(list[i])];
		if (!(kelvin[i] > 0.0)) {
			continue;
		}
		bool holds = false;
		for (size_t p = 0; p < group.size() && !holds; ++p) {
			const SpeciesId condensed = wall_condensed(*group[p]);
			holds = world_.snapshot_cell(e.a).amount[static_cast<size_t>(condensed.index)] > 0 &&
					(knots[i] < 0 || world_.face_knots(EdgeId{ list[i] })->lies_at(condensed.index, static_cast<size_t>(knots[i])) > 0.0);
		}
		// (Stage 670) a face read at its knots gives back what lies at them, its own side's alone (`lies`), whichever side's
		// gas holds the more; a face read as one, whose side its cell does not say, by its wet face
		const auto wet_face = [&] {
			const auto w = faces.wet.find(std::make_pair(e.a.index, vapour_index));
			return w != faces.wet.end() && w->second.second == list[i];
		};
		gives[i] = holds && (knots[i] >= 0 || wet_face()) ? 1 : 0;
		if (gives[i] == 0 && (coldest_dry == 0.0 || kelvin[i] < coldest_dry)) {
			coldest_dry = kelvin[i];
		}
	}
	// (Stage 692) a pair holds more the warmer it is (its heat of change of phase over nought): where the gas holds no
	// more than its coldest dry entry would hold it at, no dry entry takes, and none of them is weighed
	size_t unused = 0;
	const bool dry_take = coldest_dry > 0.0 && n_held > 0.0 && n_held > least_held(coldest_dry, unused);
	for (size_t i = 0; i < list.size(); ++i) {
		const Edge &e = edges[static_cast<size_t>(list[i])];
		if (!(kelvin[i] > 0.0) || (gives[i] == 0 && !dry_take)) {
			continue; // (bare glass over the gas's dew point: nothing to take, nothing to give)
		}
		out.held[i] = least_held(kelvin[i], out.stable[i]);
		if (!(n_held > out.held[i]) && gives[i] == 0) {
			continue; // (bare glass under the gas's saturation, or its condensate the other side's: nothing to give)
		}
		const bool gives_here = gives[i] != 0;
		out.gives_back[i] = gives_here ? 1 : 0;
		const double c = pressure / (GAS_CONSTANT * 0.5 * (gas_kelvin + kelvin[i]));
		out.k[i] = e.deposit * share[i] * deposit_share(table, vapour, 0.5 * (gas_kelvin + kelvin[i])) * c / n_gas; // (its own, at its film's)
		out.sum_k += out.k[i];
		out.sum_kn += out.k[i] * out.held[i];
	}
}

// (Stage 692, GAME_SPEC §11 "Deposits") What a wall's faces take or give with their vapour is heat in the wall (the change
// of phase's): taken in the step, it answers the wall's own temperature in the step, as its conduction does. About each
// cell's temperature (`guess`), the amount a wall holds its gas at is a straight line in its temperature, its slope
// held L / (R T^2) (Clausius and Clapeyron), so what each face takes is a heat down a conductance, and the heat solve takes
// it with the rest: to the gas's vapour, a fixed end at its dew point, as much as the gas is not made over by its walls
// together (w = (1 - e^-Kh) / Kh of it, K the faces' sum); between two walls of one gas, the rest, the gas carrying the one's
// vapour to the other; to the liquid that holds the gas at its balance (Stage 441), whose heat its evaporation takes.
// A face that would give more than lies at its knot gives that, a heat of its own. The solve takes it again about its
// own mean temperatures until they hold, so what the Exchange then moves at them (deposit_on_walls) is what it took
void Simulation::plan_wall_heat(const FaceList &faces, const std::vector<double> &guess, const std::vector<double> &began, bool first, std::vector<WallHeat> &out) {
	out.clear();
	const SpeciesTable &table = world_.species();
	const std::span<const Edge> edges = world_.edges();
	const double h = step_seconds_;
	const auto guessed = [&](int32_t cell) { return cell >= 0 && static_cast<size_t>(cell) < guess.size() ? guess[static_cast<size_t>(cell)] : 0.0; };
	for (const auto &[gas_index, list] : faces.by_gas) {
		const CellId gas{ gas_index };
		const Thermal tg = thermal(gas);
		if (!tg.defined || !(tg.temperature > 0.0)) {
			continue;
		}
		const double gas_kelvin = guessed(gas_index) > 0.0 ? guessed(gas_index) : tg.temperature;
		const double pressure = tg.pressure > 0.0 ? tg.pressure : world_.room_pressure();
		const CellState &now = world_.snapshot_cell(gas);
		double n_gas = 0.0;
		for (size_t s = now.amount.first(); s < now.amount.size(); s = now.amount.after(s)) {
			n_gas += table.species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Gas ? static_cast<double>(now.amount[s]) * MOL_PER_QUANTUM : 0.0;
		}
		if (!(n_gas > 0.0)) {
			continue;
		}
		wall_gas_[gas_index] = { pressure, n_gas }; // (the Exchange's too)
		const std::vector<int32_t> &knots = faces.knot_of.at(gas_index);
		std::vector<double> kelvin(list.size(), 0.0), share(list.size(), 1.0);
		std::vector<int32_t> wall(list.size(), -1);
		for (size_t i = 0; i < list.size(); ++i) {
			const int32_t a = edges[static_cast<size_t>(list[i])].a.index;
			const double t = guessed(a);
			if (!(t > 0.0) || static_cast<size_t>(a) >= began.size() || !(began[static_cast<size_t>(a)] > 0.0)) {
				continue; // (a wall the solve does not hold: the Exchange's alone)
			}
			wall[i] = a;
			kelvin[i] = t;
			if (knots[i] >= 0) { // (Stage 591: its knot's, as the cell's moves from where it began)
				const FaceKnot &kn = world_.face_knots(EdgeId{ list[i] })->knots[static_cast<size_t>(knots[i])];
				kelvin[i] = kn.kelvin + (t - began[static_cast<size_t>(a)]);
				share[i] = kn.share;
			}
		}
		for (const int32_t v : faces.vapours.at(gas_index)) {
			const int32_t vapour_index = wall_groups_[static_cast<size_t>(v)].first;
			std::vector<const Reaction *> group;
			for (const int32_t w : wall_groups_[static_cast<size_t>(v)].second) {
				group.push_back(&walls_[static_cast<size_t>(w)]);
			}
			const SpeciesId vapour{ vapour_index };
			const auto x = static_cast<size_t>(vapour_index);
			const double n0 = static_cast<double>(now.amount[x]) * MOL_PER_QUANTUM;
			WallHold hold = wall_hold(table, group, now, &now, x, n_gas, n0);
			const double stood = static_cast<size_t>(gas_index) < stood_.size() ? stood_[static_cast<size_t>(gas_index)] : 0.0;
			double n_held = hold.by_liquid ? hold.n_held * wall_hold_ratio(table, group, now, stood, gas_kelvin, pressure, &world_.meta(gas)) : n0;
			VapourWeights wt;
			weigh_vapour(faces, gas_index, vapour_index, group, kelvin, share, n_held, n_gas, pressure, tg.temperature, wt);
			// (too little of it to hold the gas for the step: its faces take from the gas as it is. Read about the means of a
			// solve, not as the step began: a long step's faces take, at those, what the solve brings them to)
			if (hold.by_liquid && !first && hold.liquid * MOL_PER_QUANTUM < std::fabs(wt.sum_k * n_held - wt.sum_kn) * h) {
				hold.by_liquid = false;
				n_held = n0;
				weigh_vapour(faces, gas_index, vapour_index, group, kelvin, share, n_held, n_gas, pressure, tg.temperature, wt);
			}
			if (!(wt.sum_k > 0.0)) {
				continue;
			}
			const double kh = wt.sum_k * h, w = hold.by_liquid ? 1.0 : (kh < 1e-8 ? 1.0 - 0.5 * kh : (1.0 - chem::exp(-kh)) / kh);
			const double mean = hold.by_liquid ? n_held : w * n0 + (1.0 - w) * wt.sum_kn / wt.sum_k; // mol: the gas's over the step
			// the liquid's own slope (mol/K), at its temperature
			double slope_liquid = 0.0;
			if (hold.by_liquid) {
				for (const Reaction *pair : group) {
					if (pair->kinetics().law == Kinetics::Law::Equilibrium && now.amount[static_cast<size_t>(wall_condensed(*pair).index)] > 0) {
						slope_liquid = n_held * wall_latent(table, vapour, wall_condensed(*pair), gas_kelvin) / (GAS_CONSTANT * gas_kelvin * gas_kelvin);
					}
				}
			}
			// by wall cell: its entries' sums (k, k held, k slope, k L) and what each takes or gives with the liquid or the
			// gas's vapour as a fixed end
			struct Sums {
				int32_t cell;
				double k = 0.0, kn = 0.0, ks = 0.0, kl = 0.0, fixed_g = 0.0, fixed_p = 0.0, liquid_g = 0.0, liquid_p = 0.0, alone = 0.0;
			};
			std::vector<Sums> by_wall;
			double sum_kl = 0.0, sum_k = 0.0;
			for (size_t i = 0; i < list.size(); ++i) {
				if (!(wt.k[i] > 0.0) || wall[i] < 0) {
					continue;
				}
				const SpeciesId condensed = wall_condensed(*group[wt.stable[i]]);
				const double latent = wall_latent(table, vapour, condensed, kelvin[i]);
				const double slope = wt.held[i] * latent / (GAS_CONSTANT * kelvin[i] * kelvin[i]); // mol/K
				const double rate = wt.k[i] * (mean - wt.held[i]); // mol/s taken (given, under nought)
				auto found = std::find_if(by_wall.begin(), by_wall.end(), [&](const Sums &s) { return s.cell == wall[i]; });
				if (found == by_wall.end()) {
					by_wall.push_back(Sums{ wall[i] });
					found = by_wall.end() - 1;
				}
				Sums &s = *found;
				if (rate < 0.0) {
					if (wt.gives_back[i] == 0) {
						continue; // (nothing of its to give)
					}
					// no more than lies at its knot: past it, that and no more, a heat of its own
					const CellState &on = world_.snapshot_cell(CellId{ wall[i] });
					double lying = 0.0;
					for (const Reaction *pair : group) {
						const SpeciesId c = wall_condensed(*pair);
						const double at = knots[i] < 0 ? 1.0 : world_.face_knots(EdgeId{ list[i] })->lies_at(c.index, static_cast<size_t>(knots[i]));
						lying += at * static_cast<double>(on.amount[static_cast<size_t>(c.index)]) * MOL_PER_QUANTUM;
					}
					// (about a solve's means: as the step began, a long step's face would give all it could, which the solve
					// brings to its balance long before)
					if (!first && -rate * h >= lying) {
						s.alone -= latent * lying / h;
						continue;
					}
				}
				if (hold.by_liquid) {
					s.liquid_g += latent * wt.k[i] * 0.5 * (slope + slope_liquid);
					s.liquid_p += latent * rate;
					continue;
				}
				s.fixed_g += latent * wt.k[i] * w * slope;
				s.fixed_p += latent * wt.k[i] * w * (n0 - wt.held[i]);
				s.k += wt.k[i];
				s.kn += wt.k[i] * wt.held[i];
				s.ks += wt.k[i] * slope;
				s.kl += wt.k[i] * latent;
				sum_k += wt.k[i];
				sum_kl += wt.k[i] * latent;
			}
			const double latent_mean = sum_k > 0.0 ? sum_kl / sum_k : 0.0, between = (1.0 - w) / wt.sum_k;
			for (size_t a = 0; a < by_wall.size(); ++a) {
				const Sums &s = by_wall[a];
				if (s.alone != 0.0) {
					out.push_back(WallHeat{ -1, s.cell, 0.0, s.alone });
				}
				if (s.liquid_g > 0.0 || s.liquid_p != 0.0) {
					out.push_back(WallHeat{ gas_index, s.cell, s.liquid_g, s.liquid_p });
				}
				if (s.fixed_g > 0.0 || s.fixed_p != 0.0) {
					out.push_back(WallHeat{ -1, s.cell, s.fixed_g, s.fixed_p });
				}
				// two walls of one gas: the gas carries the vapour the one's temperature holds it over to the other's
				for (size_t b = a + 1; b < by_wall.size() && between > 0.0; ++b) {
					const Sums &o = by_wall[b];
					const double g = latent_mean * between * 0.5 * (s.ks * o.k + s.k * o.ks), p = latent_mean * between * (s.k * o.kn - o.k * s.kn); // into s from o
					if (g > 0.0 || p != 0.0) {
						out.push_back(WallHeat{ o.cell, s.cell, g, p });
					}
				}
			}
		}
	}
}

void Simulation::deposit_on_walls(const std::map<int32_t, CellState> &started) {
	if (world_.links(LinkKind::Wall).empty()) {
		return;
	}
	const SpeciesTable &table = world_.species();
	const std::span<const Edge> edges = world_.edges();
	const FaceList faces = list_faces();
	for (const auto &[gas_index, list] : faces.by_gas) {
		const CellId gas{ gas_index };
		const Thermal tg = thermal(gas);
		if (!tg.defined || !(tg.temperature > 0.0)) {
			continue;
		}
		double pressure = tg.pressure > 0.0 ? tg.pressure : world_.room_pressure();
		const CellState began = world_.snapshot_cell(gas);
		double n_gas = 0.0;
		for (size_t s = began.amount.first(); s < began.amount.size(); s = began.amount.after(s)) {
			n_gas += table.species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Gas ? static_cast<double>(began.amount[s]) * MOL_PER_QUANTUM : 0.0;
		}
		if (!(n_gas > 0.0)) {
			continue;
		}
		// (Stage 692) at the pressure and amount the heat solve planned its faces at
		if (const auto planned = wall_gas_.find(gas_index); planned != wall_gas_.end()) {
			pressure = planned->second.first;
			n_gas = planned->second.second;
		}
		// (Stage 692) each cell at its mean temperature over the step, as the heat solve took its faces (heat_mean_), where
		// it held it: what they take or give is the heat it gave them
		const auto mean_of = [&](int32_t cell, double now) {
			const auto c = static_cast<size_t>(cell);
			return c < heat_mean_.size() && heat_mean_[c] > 0.0 && c < heat_began_.size() && heat_began_[c] > 0.0 ? std::make_pair(heat_mean_[c], heat_began_[c]) : std::make_pair(now, now);
		};
		// (Stage 591) each entry's wall at its knot's temperature (where it takes and gives), and its cell's own (what it
		// gives carries: the cell is of one temperature, its knot's only says where)
		std::vector<double> kelvin(list.size(), 0.0), share(list.size(), 1.0), cell_kelvin(list.size(), 0.0);
		const std::vector<int32_t> &knots = faces.knot_of.at(gas_index);
		for (size_t i = 0; i < list.size(); ++i) {
			const CellId wall = edges[static_cast<size_t>(list[i])].a;
			const Thermal &tw = thermal(wall);
			cell_kelvin[i] = tw.defined ? tw.temperature : 0.0;
			const auto [mean, from] = mean_of(wall.index, cell_kelvin[i]);
			kelvin[i] = tw.defined ? mean : 0.0;
			if (knots[i] >= 0) { // (Stage 591: its knot's)
				const FaceKnot &kn = world_.face_knots(EdgeId{ list[i] })->knots[static_cast<size_t>(knots[i])];
				kelvin[i] = tw.defined ? kn.kelvin + (mean - from) : 0.0;
				share[i] = kn.share;
			}
		}
		const double gas_mean = mean_of(gas_index, tg.temperature).first;
		// (Stage 591) what lies at an entry's knot of a species: the share of its wall's amount (the whole, a face as one)
		const auto lies = [&](size_t i, SpeciesId species) {
			return knots[i] < 0 ? 1.0 : world_.face_knots(EdgeId{ list[i] })->lies_at(species.index, static_cast<size_t>(knots[i]));
		};
		// (Stage 441) each vapour relaxed once over its faces toward its saturation over the pair stable at each wall's
		// temperature (the least: ice's under 0 C, water's over it); one pair alone (iodine's) is Stage 425's to the bit.
		// A face gives back only where its wall's condensate is (its wet face); it takes on any
		for (const int32_t v : faces.vapours.at(gas_index)) {
			const int32_t vapour_index = wall_groups_[static_cast<size_t>(v)].first;
			std::vector<const Reaction *> group;
			for (const int32_t w : wall_groups_[static_cast<size_t>(v)].second) {
				group.push_back(&walls_[static_cast<size_t>(w)]);
			}
			const SpeciesId vapour{ vapour_index };
			const auto x = static_cast<size_t>(vapour.index);
			const double n0 = static_cast<double>(began.amount[x]) * MOL_PER_QUANTUM;
			const auto start = started.find(gas_index);
			WallHold hold = wall_hold(table, group, began, start != started.end() ? &start->second : nullptr, x, n_gas, n0);
			// (Stage 692) the liquid's fraction at its own mean temperature over the step: the heat solve took the heat its
			// evaporation gives the faces (Stage 441's balance between the two, now the solve's)
			const double stood = static_cast<size_t>(gas_index) < stood_.size() ? stood_[static_cast<size_t>(gas_index)] : 0.0;
			double n_held = hold.by_liquid ? hold.n_held * wall_hold_ratio(table, group, began, stood, gas_mean, pressure, &world_.meta(gas)) : n0;
			VapourWeights wt;
			weigh_vapour(faces, gas_index, vapour_index, group, kelvin, share, n_held, n_gas, pressure, tg.temperature, wt);
			const double dt = step_seconds_;
			// (Stage 441) as much of it as the faces take or give in the step: a hot crucible gone dry keeps some quanta of
			// water, which hold nothing (its walls' dew, boiling off, then held the guide by a heat no liquid took)
			if (hold.by_liquid && hold.liquid * MOL_PER_QUANTUM < std::fabs(wt.sum_k * n_held - wt.sum_kn) * dt) {
				hold.by_liquid = false;
				n_held = n0;
				weigh_vapour(faces, gas_index, vapour_index, group, kelvin, share, n_held, n_gas, pressure, tg.temperature, wt);
			}
			const bool held_by_liquid = hold.by_liquid;
			const std::vector<double> &k = wt.k, &held = wt.held;
			if (!(wt.sum_k > 0.0)) {
				continue;
			}
			const double n_inf = held_by_liquid ? n_held : wt.sum_kn / wt.sum_k;
			const double decayed = held_by_liquid ? 0.0 : (n0 - n_inf) * (1.0 - chem::exp(-wt.sum_k * dt)) / wt.sum_k;
			const double n_end = held_by_liquid ? n_held : n_inf + (n0 - n_inf) * chem::exp(-wt.sum_k * dt);
			for (size_t i = 0; i < list.size(); ++i) {
				if (!(k[i] > 0.0)) {
					continue;
				}
				const auto at = static_cast<size_t>(list[i]);
				const Edge &e = edges[at];
				const double mol = k[i] * ((n_inf - held[i]) * dt + decayed); // over nought: deposited
				// (Stage 591) a knot's own remainder: its index over the species' in the key's species field
				const int64_t signed_q = carry_over(carry_key(Process::Exchange, static_cast<int32_t>(at), static_cast<int32_t>(x) | ((knots[i] + 1) << 16)), mol / MOL_PER_QUANTUM);
				// (the change of phase in the wall's cell, at the wall's temperature: only the gas crosses the face)
				if (signed_q > 0) {
					const Reaction &reaction = *group[wt.stable[i]]; // (as the phase stable there)
					const SpeciesId solid = wall_condensed(reaction);
					const int64_t q = std::min(signed_q, world_.snapshot_cell(gas).amount[x]);
					if (q <= 0) {
						continue;
					}
					const SpeciesAmount as_gas[] = { SpeciesAmount{ vapour, Amount{ q } } };
					Refusal refused = transfer(EdgeId{ static_cast<int32_t>(at) }, gas, as_gas, enthalpy_carried(table, as_gas, tg.temperature));
					CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
					refused = transform(e.a, reaction, -q);
					CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
					deposited_.push_back(Deposited{ EdgeId{ static_cast<int32_t>(at) }, vapour, solid, true, n_held / n_gas, n_end / n_gas, pressure, kelvin[i], tg.temperature, q, held_by_liquid, 0, knots[i] });
				} else if (signed_q < 0 && wt.gives_back[i] != 0) {
					// given back from what the wall holds: the stable phase's first, then the others' in their order
					int64_t left = -signed_q;
					for (size_t turn = 0; turn < group.size() && left > 0; ++turn) {
						const size_t p = turn == 0 ? wt.stable[i] : (turn <= wt.stable[i] ? turn - 1 : turn);
						const Reaction &reaction = *group[p];
						const SpeciesId solid = wall_condensed(reaction);
						// (Stage 584, invariant X2) the last of a liquid that dissolves stays while something is dissolved in it and
						// no other such liquid holds it, as a cell's own settling leaves it one: a ring's dew boiled off whole left the
						// iodine dissolved in it dry (the cold finger, the user's look at Stage 584)
						const CellState &on = world_.snapshot_cell(e.a);
						int64_t keep = 0;
						if (const SpeciesDef &def = table.species(solid); def.phase == Phase::Liquid && def.dissolves) {
							bool solute = false;
							int64_t others = 0;
							for (size_t s = on.amount.first(); s < on.amount.size(); s = on.amount.after(s)) {
								const SpeciesDef &there = table.species(SpeciesId{ static_cast<int32_t>(s) });
								solute = solute || (there.phase == Phase::Aqueous && on.amount[s] > 0);
								others += there.phase == Phase::Liquid && there.dissolves && s != static_cast<size_t>(solid.index) ? on.amount[s] : 0;
							}
							keep = solute && others == 0 ? 1 : 0;
						}
						// (Stage 591) no more than lies at its knot
						const int64_t lying = knots[i] < 0 ? on.amount[static_cast<size_t>(solid.index)] : static_cast<int64_t>(std::floor(lies(i, solid) * static_cast<double>(on.amount[static_cast<size_t>(solid.index)])));
						const int64_t q = std::min({ left, lying, on.amount[static_cast<size_t>(solid.index)] - keep });
						if (q <= 0) {
							continue;
						}
						left -= q;
						const int64_t had = on.amount[static_cast<size_t>(solid.index)];
						const SpeciesAmount as_gas[] = { SpeciesAmount{ vapour, Amount{ q } } };
						Refusal refused = transform(e.a, reaction, q);
						CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
						refused = transfer(EdgeId{ static_cast<int32_t>(at) }, e.a, as_gas, enthalpy_carried(table, as_gas, cell_kelvin[i]));
						CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
						deposited_.push_back(Deposited{ EdgeId{ static_cast<int32_t>(at) }, vapour, solid, false, n_held / n_gas, n_end / n_gas, pressure, kelvin[i], cell_kelvin[i], q, held_by_liquid, had, knots[i] });
					}
				}
			}
		}
	}
}

// (Stage 101, GAME_SPEC §13, A bell jar) Each pump sweeps its volume a second of its a's gas at a's pressure, less
// what leaks back past it at its least pressure, (P_a - P_least) S dt / R T_a moles of a's gas at its composition,
// into b, carrying their enthalpy at a's temperature (the gas left behind cools, as a gas let out of a vessel does);
// its work from the reservoir of work, the isothermal compression from the pressure a is left at to b's over its
// efficiency, n R T ln(P_b / P_left) / e, heat in b, at T the warmer of a's and b's (Stage 269): its heat over b's
// temperature at least the gas's fall in entropy, n R ln(P_b / P_left). So the world's entropy does not fall (T2), even
// at e = 1 (an ideal pump, the knob W2 off) with the jar's gas colder than b's, as a jar pumped down is.
void Simulation::pump_gases() {
	const SpeciesTable &table = world_.species();
	const std::span<const Edge> edges = world_.edges();
	for (const int32_t at : world_.links(LinkKind::Pump)) { // (Stage 267: the pumps' edges, in order)
		const auto i = static_cast<size_t>(at);
		const Edge e = edges[i];
		if (!e.open || !e.pumps || !(e.pump > 0.0) || e.pump_work < 0 || world_.held_off(Process::Work, e) ||
				(static_cast<size_t>(e.pump_work) < edges.size() && world_.held_off(Process::Work, edges[static_cast<size_t>(e.pump_work)]))) {
			continue;
		}
		const Thermal ta = thermal(e.a), tb = thermal(e.b); // (copies: a's is derived again once its sweep is gone)
		if (!ta.defined || !tb.defined || !(ta.temperature > 0.0) || !(ta.pressure > e.pump_least)) {
			continue;
		}
		const CellState a = world_.snapshot_cell(e.a);
		double gas = 0.0;
		for (size_t s = a.amount.first(); s < a.amount.size(); s = a.amount.after(s)) {
			gas += table.species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Gas ? static_cast<double>(a.amount[s]) : 0.0;
		}
		if (!(gas > 0.0)) {
			continue;
		}
		// (at most half its gas in a step: a step far longer than the jar's time to empty is no displacement)
		const double share = std::min((ta.pressure - e.pump_least) * e.pump * step_seconds_ / (GAS_CONSTANT * ta.temperature) / (gas * MOL_PER_QUANTUM), 0.5);
		std::vector<SpeciesAmount> moved;
		double mol = 0.0;
		for (size_t s = a.amount.first(); s < a.amount.size(); s = a.amount.after(s)) {
			const SpeciesId id{ static_cast<int32_t>(s) };
			if (a.amount[s] <= 0 || table.species(id).phase != Phase::Gas) {
				continue;
			}
			const int64_t q = std::min(carry_over(carry_key(Process::Work, static_cast<int32_t>(i), static_cast<int32_t>(s)), static_cast<double>(a.amount[s]) * share), a.amount[s]);
			if (q > 0) {
				moved.push_back(SpeciesAmount{ id, Amount{ q } });
				mol += static_cast<double>(q) * MOL_PER_QUANTUM;
			}
		}
		if (moved.empty()) {
			continue;
		}
		const double kelvin = ta.temperature;
		const Energy carried = enthalpy_carried(table, moved, kelvin);
		Refusal refused = transfer(EdgeId{ static_cast<int32_t>(i) }, e.a, moved, carried);
		CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
		// Its compression is from the pressure the jar is left at, not the one it began the step at: the jar's pressure
		// falls through the step, and what it lets out last is drawn from there. Reckoned from the step's start, a step's
		// sweep came up to b's pressure from a's falling one with no work paid for the difference (at P_a = P_b, none at
		// all), and the world's entropy fell by about n R (P_a - P_left) / 2 P_a. From P_left it is paid at least.
		const Thermal &after = thermal(e.a);
		const double left_pa = after.defined && after.pressure > 0.0 && after.pressure < ta.pressure ? after.pressure : ta.pressure;
		const double hot = std::max(kelvin, tb.temperature); // (Stage 269: priced at a's alone, its heat in a warmer b fell short)
		const double up = tb.pressure > left_pa ? mol * GAS_CONSTANT * hot * chem::log(tb.pressure / left_pa) / e.pump_efficiency : 0.0;
		const int64_t work = std::llround(up / JOULE_PER_QUANTUM);
		if (work > 0) {
			refused = transfer(EdgeId{ e.pump_work }, edges[static_cast<size_t>(e.pump_work)].a, {}, Energy{ work });
			CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
		}
		pumped_.push_back(Pumped{ EdgeId{ static_cast<int32_t>(i) }, e.a, e.b, ta.pressure, left_pa, tb.pressure, kelvin, mol, tb.temperature, carried.quanta, work });
	}
}

// (Stage 514, GAME_SPEC §7 "A gas burner's flame") A gas burner's flame is a flow: what its gas is burnt to leaves it as
// fast as the gas comes, and what stands in it is some microseconds of that flow. So each step's gas is burned as it comes,
// whatever the step's length: `feed` mol/s of the main's gas into the zone, its oxygen drawn from the air, each combustion
// (a rated reaction of the gas law, of one gas the main holds and others the air holds) taken to the end of the gas or of
// the oxygen, and what it made given to the air, at the air's temperature: so all the heat of burning stays in the zone,
// and the heat solve that follows takes it as released over the step (fed_) and passes it on by the zone's edges (the
// lab's: what stands over the flame, its plume, its light). What does not burn (no oxygen, the reaction held off) leaves
// with the rest.
void Simulation::feed_flames() {
	fed_.clear();
	sooted_.clear();
	const SpeciesTable &table = world_.species();
	const std::span<const Edge> edges = world_.edges();
	for (const int32_t at : world_.links(LinkKind::Feed)) {
		const auto i = static_cast<size_t>(at);
		const Edge e = edges[i];
		if (!e.open || !e.feeds || !(e.feed > 0.0) || e.feed_air < 0 || static_cast<size_t>(e.feed_air) >= edges.size() || !edges[static_cast<size_t>(e.feed_air)].open ||
				world_.held_off(Process::Exchange, e) || world_.held_off(Process::Exchange, edges[static_cast<size_t>(e.feed_air)])) {
			continue;
		}
		const EdgeId feed{ at }, across{ e.feed_air };
		const CellId zone = e.b, air = edges[static_cast<size_t>(e.feed_air)].a == zone ? edges[static_cast<size_t>(e.feed_air)].b : edges[static_cast<size_t>(e.feed_air)].a;
		const Thermal main_t = thermal(e.a), air_t = thermal(air), zone_t = thermal(zone);
		if (!main_t.defined || !air_t.defined || !zone_t.defined || !(main_t.temperature > 0.0) || !(air_t.temperature > 0.0)) {
			continue;
		}
		const SparseCounts held = world_.snapshot_cell(e.a).amount; // (Stage 525: what the main holds alone walked)
		const auto is_gas = [&](size_t s) { return table.species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Gas; };
		double gas = 0.0;
		held.each([&](size_t s, int64_t n) { gas += is_gas(s) ? static_cast<double>(n) : 0.0; });
		if (!(gas > 0.0)) {
			continue; // (the main is empty)
		}
		std::vector<SpeciesAmount> came;
		int64_t quanta = 0;
		held.each([&](size_t s, int64_t n) {
			if (n <= 0 || !is_gas(s)) {
				return;
			}
			const int64_t q = std::min(carry_over(carry_key(Process::Exchange, at, static_cast<int32_t>(s)), e.feed * step_seconds_ / MOL_PER_QUANTUM * static_cast<double>(n) / gas), n);
			if (q > 0) {
				came.push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(s) }, Amount{ q } });
				quanta += q;
			}
		});
		if (came.empty()) {
			continue;
		}
		const int64_t before = world_.energy(zone).quanta;
		Refusal refused = transfer(feed, e.a, came, enthalpy_carried(table, came, main_t.temperature));
		CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
		std::vector<SpeciesAmount> leaves; // what goes out with the burnt gas
		const auto leave = [&](SpeciesId s, int64_t q) {
			for (SpeciesAmount &x : leaves) {
				if (x.species == s) {
					x.amount.quanta += q;
					return;
				}
			}
			leaves.push_back(SpeciesAmount{ s, Amount{ q } });
		};
		const bool burns = !world_.held_off(Process::Reaction, zone);
		// (Stage 538, GAME_SPEC §11 "Soot") what its flame lays on the walls in it first: each wall's carbon made of the gas
		// by a reaction with no rate of its own (its one solid the soot), a whole number of times, its oxygen the air's, its
		// solid into the wall's cell at the wall's own temperature (the heat it brings is the gas's, in the wall's share
		// already); the rest of the gas burns
		const auto lay = [&](const SpeciesAmount &fuel, int64_t &left) {
			for (const int32_t wall_at : world_.links(LinkKind::Soot)) {
				const Edge f = edges[static_cast<size_t>(wall_at)];
				if (!burns || left <= 0 || !f.open || !(f.b == zone) || world_.held_off(Process::Exchange, f)) {
					continue;
				}
				const Reaction *made = nullptr;
				SpeciesId solid;
				for (const Reaction &r : sooting_) {
					bool of_it = false;
					SpeciesId s;
					for (const Term &t : r.terms()) {
						of_it = of_it || (t.species == fuel.species && t.nu == -1);
						s = t.nu == 1 && table.species(t.species).phase == Phase::Solid ? t.species : s;
					}
					if (of_it) {
						made = &r;
						solid = s;
						break;
					}
				}
				const Thermal wall_t = thermal(f.a);
				if (made == nullptr || !wall_t.defined || !(wall_t.temperature > 0.0)) {
					continue;
				}
				int64_t extent = std::min(carry_over(carry_key(Process::Exchange, wall_at, solid.index), f.soot * step_seconds_ / MOL_PER_QUANTUM), left);
				std::vector<SpeciesAmount> drawn;
				for (const Term &t : made->terms()) {
					if (t.nu < 0 && !(t.species == fuel.species)) {
						extent = std::min(extent, world_.snapshot_cell(air).amount[static_cast<size_t>(t.species.index)] / -static_cast<int64_t>(t.nu));
					}
				}
				if (extent <= 0) {
					continue;
				}
				for (const Term &t : made->terms()) {
					if (t.nu < 0 && !(t.species == fuel.species)) {
						drawn.push_back(SpeciesAmount{ t.species, Amount{ -static_cast<int64_t>(t.nu) * extent } });
					}
				}
				refused = transfer(across, air, drawn, enthalpy_carried(table, drawn, air_t.temperature));
				CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
				refused = transform(zone, *made, extent);
				CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
				const std::vector<SpeciesAmount> soot{ SpeciesAmount{ solid, Amount{ extent } } };
				refused = transfer(EdgeId{ wall_at }, zone, soot, enthalpy_carried(table, soot, wall_t.temperature));
				CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
				sooted_.emplace_back(f.a, solid);
				for (const Term &t : made->terms()) {
					if (t.nu > 0 && !(t.species == solid)) {
						leave(t.species, static_cast<int64_t>(t.nu) * extent);
					}
				}
				left -= extent;
			}
		};
		for (const SpeciesAmount &fuel : came) {
			int64_t left = fuel.amount.quanta;
			lay(fuel, left);
			for (size_t r = 0; burns && left > 0 && r < reactions_.size(); ++r) {
				const Reaction &reaction = reactions_[r];
				if (!laws_[r]->gases) {
					continue;
				}
				// its extent: to the end of the gas or of what else it takes of the air's
				int64_t extent = 0;
				bool gases = true;
				for (const Term &t : reaction.terms()) {
					gases = gases && table.species(t.species).phase == Phase::Gas;
					extent = t.species == fuel.species && t.nu < 0 ? left / -static_cast<int64_t>(t.nu) : extent;
				}
				if (!gases || extent <= 0) {
					continue;
				}
				std::vector<SpeciesAmount> drawn;
				for (const Term &t : reaction.terms()) {
					if (t.nu < 0 && !(t.species == fuel.species)) {
						extent = std::min(extent, world_.snapshot_cell(air).amount[static_cast<size_t>(t.species.index)] / -static_cast<int64_t>(t.nu));
					}
				}
				if (extent <= 0) {
					continue;
				}
				for (const Term &t : reaction.terms()) {
					if (t.nu < 0 && !(t.species == fuel.species)) {
						drawn.push_back(SpeciesAmount{ t.species, Amount{ -static_cast<int64_t>(t.nu) * extent } });
					}
				}
				refused = transfer(across, air, drawn, enthalpy_carried(table, drawn, air_t.temperature));
				CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
				refused = transform(zone, reaction, extent);
				CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
				for (const Term &t : reaction.terms()) {
					if (t.nu > 0) {
						leave(t.species, static_cast<int64_t>(t.nu) * extent);
					} else if (t.species == fuel.species) {
						left += static_cast<int64_t>(t.nu) * extent;
					}
				}
			}
			if (left > 0) {
				leave(fuel.species, left);
			}
		}
		refused = transfer(across, zone, leaves, enthalpy_carried(table, leaves, air_t.temperature));
		CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
		const int64_t heat = world_.energy(zone).quanta - before;
		if (fed_.empty()) {
			fed_.assign(static_cast<size_t>(world_.cell_count()), 0.0);
		}
		fed_[static_cast<size_t>(zone.index)] += static_cast<double>(heat) * JOULE_PER_QUANTUM;
		burned_.push_back(Burned{ feed, quanta, heat, main_t.temperature, air_t.temperature });
	}
}

// (Stage 538, GAME_SPEC §11 "Soot") A hot wall's soot burns off along its face (Edge::burnt, the share of it a second): by
// the first reaction without a rate that takes its one solid and gases to gases, as much as the face's gas has oxygen for.
// The oxygen comes to the wall at the gas's temperature, what is made leaves at the wall's, and the heat is the wall's
void Simulation::burn_soot() {
	const SpeciesTable &table = world_.species();
	const std::span<const Edge> edges = world_.edges();
	for (const int32_t at : world_.links(LinkKind::Burnt)) {
		const Edge e = edges[static_cast<size_t>(at)];
		if (!e.open || world_.held_off(Process::Exchange, e) || world_.held_off(Process::Reaction, e.a)) {
			continue;
		}
		const Thermal wall_t = thermal(e.a), gas_t = thermal(e.b);
		if (!wall_t.defined || !gas_t.defined || !(wall_t.temperature > 0.0) || !(gas_t.temperature > 0.0)) {
			continue;
		}
		for (const Reaction &r : burning_) {
			SpeciesId solid;
			for (const Term &t : r.terms()) {
				solid = table.species(t.species).phase == Phase::Solid ? t.species : solid;
			}
			const int64_t have = world_.snapshot_cell(e.a).amount[static_cast<size_t>(solid.index)];
			if (have <= 0) {
				continue;
			}
			int64_t extent = std::min(carry_over(carry_key(Process::Exchange, at, solid.index), static_cast<double>(have) * (1.0 - exp(-e.burnt * step_seconds_))), have);
			for (const Term &t : r.terms()) {
				if (t.nu < 0 && !(t.species == solid)) {
					extent = std::min(extent, world_.snapshot_cell(e.b).amount[static_cast<size_t>(t.species.index)] / -static_cast<int64_t>(t.nu));
				}
			}
			if (extent <= 0) {
				continue;
			}
			std::vector<SpeciesAmount> drawn, made;
			for (const Term &t : r.terms()) {
				if (!(t.species == solid)) {
					(t.nu < 0 ? drawn : made).push_back(SpeciesAmount{ t.species, Amount{ (t.nu < 0 ? -1 : 1) * static_cast<int64_t>(t.nu) * extent } });
				}
			}
			Refusal refused = transfer(EdgeId{ at }, e.b, drawn, enthalpy_carried(table, drawn, gas_t.temperature));
			CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
			refused = transform(e.a, r, extent);
			CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
			refused = transfer(EdgeId{ at }, e.a, made, enthalpy_carried(table, made, wall_t.temperature));
			CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
			burnt_off_.push_back(BurntOff{ EdgeId{ at }, solid, extent, gas_t.temperature, wall_t.temperature });
			sooted_.emplace_back(e.a, solid); // (no rate reads how much lies there: the guide leaves it out)
		}
	}
}

// The fast equilibria of one cell (GAME_SPEC §8): each reaction of the
// equilibrium law, in order, taken to the last quantum before its affinity
// would change sign, or to the end of what the cell holds (dry-out, total
// condensation). At fixed enthalpy: boiling cools the cell, condensing warms
// it. true when anything changed.
bool Simulation::project(CellId cell) {
	if (world_.held_off(Process::Settle, cell)) {
		return false; // (GAME_SPEC §4.7, Stage 266: its fast equilibria held, whoever asks)
	}
	const SpeciesTable &table = world_.species();
	const CellState &state = world_.snapshot_cell(cell);
	// (Stage 64) a cell as it was when it was last found at rest is at rest: what follows depends on nothing else
	const auto c = static_cast<size_t>(cell.index);
	if (rest_key_.size() <= c) {
		rest_key_.resize(c + 1);
	}
	if (rest_key_[c].same(world_, cell)) {
		return false;
	}
	const auto at_rest = [&] { rest_key_[c].keep(world_, cell); };
	bool changed = false;
	// (Stage 53) a cell of nothing but wall (a vessel's ring of glass) has no equilibrium to be at; (Stage 441) nor one with
	// a face to a gas: its condensate goes to and from its gas across the face (deposit_on_walls), never boiled in it
	const bool any = present(cell).matter; // (Stage 168)
	if (!any || (static_cast<size_t>(cell.index) < faces_.size() ? faces_[static_cast<size_t>(cell.index)] != 0 : wall_face(cell))) {
		at_rest();
		return false;
	}
	// (Stage 149) the cell as it is met, kept only for an observer; its rounds and whether the joint solve moved it
	std::optional<CellState> met;
	if (settle_observer_) {
		met = state;
	}
	int rounds = 0;
	bool joined = false;
	// (Stage 158) an open cell by its solve, where solving is on: the whole of its fast equilibria at once
	if (solving_) {
		const CellMeta &m = world_.meta(cell);
		const bool pressed = m.pressed && m.layer && (m.over != 0.0 || m.cushion > 0.0);
		// (Stage 890) A speck of liquid with ions in it is solved as any film: Stage 1345 left it to the step's own settling,
		// the solve having crawled to it, its dissolved traces measured by the cell's gas; measured by its solvent, it answers
		if (!thermal(cell).sealed && !pressed) {
			// a settling taken: its change made, a new solid as its grains, its extents told as the flows (§13.6); `place`: each
			// of its solver's reactions' place among the flows
			const auto take = [&](const Settling &settling, const auto &place) {
				std::vector<SpeciesAmount> delta;
				for (size_t s2 = either_from(settling.after.amount, state.amount, 0); s2 < settling.after.amount.size(); s2 = either_from(settling.after.amount, state.amount, s2 + 1)) {
					if (settling.after.amount[s2] != state.amount[s2]) {
						delta.push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(s2) }, Amount{ settling.after.amount[s2] - state.amount[s2] } });
					}
				}
				thermal_valid_[c] = 0; // (as transform() does: what the cell's state implies is derived again)
				const Refusal refused = world_.settle(cell, delta);
				CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
				if (refused != Refusal::None) {
					return false;
				}
				// a solid that appeared comes as its grains (as a precipitate does)
				for (const SpeciesAmount &d : delta) {
					const auto at = static_cast<size_t>(d.species.index);
					if (table.species(d.species).phase == Phase::Solid && settling.after.particles.size() > at && state.amount[at] > 0 &&
							state.particles.size() > at && state.particles[at] != settling.after.particles[at] && settling.after.particles[at] > 0 &&
							state.amount[at] == d.amount.quanta) {
						world_.set_particles(cell, d.species, settling.after.particles[at]);
					}
				}
				for (const auto &[reaction, extent] : settling.extents) {
					flows_.extent[c][place(reaction)] += extent;
					flowed(c);
				}
				if (met && settle_observer_) {
					settle_observer_(Settled{ cell, &*met, &state, &m, settling.solve.rounds, false });
				}
				return true;
			};
			// (Stage 256, GAME_SPEC §8, A solution dried out) a solution the solve leaves at the edge of the activity model's
			// range has its crystallizations at their balance, its solvent as it is (the dry solver: no gas): what can
			// crystallize comes out, and the solve takes its solvent on toward the edge again. A few such passes a step: the
			// film's solvent falls by what crystallizing a pass frees (a salt of 6 mol/kg saturated, to 0.3 of it), and no
			// solution is held at the edge with its last solvent, its ions in a film the model cannot say. A cell met at the
			// edge (one the step's own settling left there) is crystallized first
			bool moved = false, rest = false;
			const auto as_fast = [&](size_t reaction) { return reactions_.size() + reaction; };
			const auto as_dry = [&](size_t reaction) { return dry_slot_[reaction]; };
			const auto at_edge = [&] {
				const CellMixtures &mixed = mixtures(cell);
				return !dry_rated_.empty() && mixed.solvent > 0.0 && mixed.ionic >= std::min(DRY_EDGE, 1.0 - 1.0 / mixed.solvent) * MOST_IONIC_STRENGTH;
			};
			const auto dry = [&] {
				if (!at_edge()) {
					return false;
				}
				// (Stage 830) a dissolved gas that no crystal takes goes out of the film first, or nothing could crystallize to its last (to
				// the dry solver what cannot leave keeps its liquid): what liquid is left takes up its own of it in the solve that follows
				std::optional<CellState> degassed;
				std::vector<std::pair<size_t, int64_t>> out;
				for (const auto &[place, e] : dry_gases_) {
					const std::span<const Term> terms = equilibria_[e].terms();
					const Term &dissolved = terms[table.species(terms[0].species).phase == Phase::Aqueous ? 0 : 1];
					const int64_t extent = -state.amount[static_cast<size_t>(dissolved.species.index)] / dissolved.nu;
					if (extent == 0) {
						continue;
					}
					if (!degassed) {
						degassed = state;
					}
					for (const Term &t : terms) {
						degassed->amount[static_cast<size_t>(t.species.index)] += t.nu * extent;
					}
					out.emplace_back(place, extent);
				}
				if (degassed) {
					// (driving the gas out is no gain of its own: it is taken only with what crystallizes after it, and where the two
					// together gain entropy, by T1's own bound: Stage 1187's measure. If not, the gas stays: what crystallized is taken
					// with it put back, for it has no charge and the crystals' balance hardly reads it, where that gains entropy and
					// liquid is left to hold it; else the film is solved again with its gas in it. In alum's hot dish the gas stayed at
					// every one of 61511 passes: solved twice, that part of alum cost 1.39 of what it did)
					Settling both = dry_solver_.settle(table, *degassed, &m);
					if (both.solved && both.moved) {
						const Thermal began = thermal_state(table, state, &m);
						const double s0 = began.defined ? entropy(table, state, began.temperature, &m) : 0.0;
						const auto gains = [&](const CellState &after) {
							const Thermal ends = thermal_state(table, after, &m);
							const double s1 = ends.defined ? entropy(table, after, ends.temperature, &m) : 0.0;
							return began.defined && ends.defined && s1 >= s0 - (1e-9 + 8e-16 * (std::fabs(s0) + std::fabs(s1)));
						};
						if (gains(both.after)) {
							both.extents.insert(both.extents.end(), out.begin(), out.end());
							return take(both, as_dry);
						}
						int64_t solvent = 0, gas = 0;
						for (size_t s2 = both.after.amount.first(); s2 < both.after.amount.size(); s2 = both.after.amount.after(s2)) {
							const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s2) });
							solvent += d.phase == Phase::Liquid && d.dissolves ? both.after.amount[s2] : 0;
						}
						for (const auto &[place, extent] : out) {
							gas += std::abs(extent);
							for (const Term &t : equilibria_[dry_slot_[place] - reactions_.size()].terms()) {
								both.after.amount[static_cast<size_t>(t.species.index)] -= t.nu * extent;
							}
						}
						if (solvent > gas && gains(both.after)) {
							return take(both, as_dry);
						}
					}
				}
				const Settling settling = dry_solver_.settle(table, state, &m);
				return settling.solved && settling.moved && take(settling, as_dry);
			};
			moved = dry();
			bool answered = true;
			// (Stage 560) a mixed liquid of under a micromole: what it holds of its lesser liquid is made a whole number of
			// quanta, none where it would be half of one, and its vapour's balance is off by that share of it, more than all it
			// has left: the step's own settling, a reaction at a time to its last quantum, finishes it (P1)
			bool speck = false;
			const auto speck_of = [&table](const std::vector<double> &quanta) {
				int kinds = 0;
				double all = 0.0, gas = 0.0;
				for (size_t s2 = 0; s2 < quanta.size(); ++s2) {
					const Phase phase = quanta[s2] > 0.0 ? table.species(SpeciesId{ static_cast<int32_t>(s2) }).phase : Phase::Solid;
					if (phase == Phase::Liquid) {
						++kinds;
						all += quanta[s2];
					}
					gas += phase == Phase::Gas ? quanta[s2] : 0.0;
				}
				if (kinds > 1 && all < 1e6) {
					return true;
				}
				if (kinds == 0) {
					return false;
				}
				// (Stage 830) nor where the liquid that dissolves is itself a trace (the water an oil holds) and what is dissolved in it
				// is a quantum or so (its oxygen): made whole, that moves the liquid's activity by its share of it, past what P1 allows
				double solvent = 0.0, off = 0.0;
				std::string_view formula;
				for (size_t s2 = 0; s2 < quanta.size(); ++s2) {
					if (quanta[s2] > 0.0) {
						const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s2) });
						if (d.phase == Phase::Liquid && d.dissolves) {
							solvent += quanta[s2];
							formula = d.formula;
						}
						off += d.phase == Phase::Aqueous && quanta[s2] < 1e6 ? std::fabs(quanta[s2] - std::round(quanta[s2])) : 0.0;
					}
				}
				if (!(solvent > 0.0) || off == 0.0) {
					return false;
				}
				if (kinds > 1 && off > 1e-6 * solvent) {
					return true;
				}
				// (Stage 1853) nor where that moves the solvent's balance with its own vapour by more than half of what P1 allows it
				// (a quantum for each species, and one, of the vapour and of the gas): the dodecane over a beaker of water
				// held 1.2e7 quanta of it, and 15 of oxygen in that
				double vapour = 0.0;
				for (size_t s2 = 0; s2 < quanta.size(); ++s2) {
					if (quanta[s2] > 0.0) {
						const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s2) });
						vapour += d.phase == Phase::Gas && d.formula == formula ? quanta[s2] : 0.0;
					}
				}
				return vapour > 0.0 && off / solvent > 0.5 * static_cast<double>(table.species_count() + 1) * (1.0 / vapour + 1.0 / gas);
			};
			// (Stage 572) whether the cell holds a liquid that dissolves: a solve plans what can be there from what is, so
			// one that makes the first of it (dew into an oil) leaves what it dissolves dormant, and is solved again
			const auto wet = [&table](const CellState &c) {
				for (size_t s2 = c.amount.first(); s2 < c.amount.size(); s2 = c.amount.after(s2)) {
					const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s2) });
					if (d.phase == Phase::Liquid && d.dissolves && !d.wall) {
						return true;
					}
				}
				return false;
			};
			bool was_wet = wet(state);
			// (Stage 1345) The passes go on while one moves the cell by what the step's guide would see: a pass (its dry
			// solve, then the solve) that moved no species by more than the guide's floor (GUIDE_FLOOR of the cell's matter,
			// or GUIDE_QUANTA) is the film drying slower than passes can help, and the next step's settling takes it on.
			// copper_cycle's cooling dish, 48 ug of water at the edge among four salts, gave up ten quanta of its water a
			// pass, all eight passes every step
			std::optional<CellState> solved_at; // the cell as the last pass's solve left it
			bool ended = false; // (the passes' end found, and the solvent boiled out with its salt for it)
			const auto within_floor = [](const CellState &was, const CellState &is) {
				int64_t total = 0;
				for (size_t s2 = is.amount.first(); s2 < is.amount.size(); s2 = is.amount.after(s2)) {
					total += is.amount[s2];
				}
				const double floor = std::max(GUIDE_FLOOR * static_cast<double>(total), static_cast<double>(GUIDE_QUANTA));
				for (size_t s2 = either_from(was.amount, is.amount, 0); s2 < is.amount.size(); s2 = either_from(was.amount, is.amount, s2 + 1)) {
					if (std::fabs(static_cast<double>(is.amount[s2] - was.amount[s2])) > floor) {
						return false;
					}
				}
				return true;
			};
			for (int pass = 0; pass < DRY_PASSES; ++pass) {
				std::optional<CellState> met_at; // the cell as this pass met it, where a dry solve may follow
				if (!dry_rated_.empty()) {
					met_at = state;
				}
				const Settling settling = solver_.settle(table, state, &m);
				if (!settling.solved) {
					++unsolved_;
					answered = false; // (the step's own settling finishes it, what the passes moved with it)
					break;
				}
				++solved_;
				const bool took = settling.moved && take(settling, as_fast);
				moved = moved || took;
				speck = speck_of(settling.solve.quanta);
				if (!was_wet && wet(state)) {
					was_wet = true;
					if (pass + 1 < DRY_PASSES) {
						continue; // (its first dissolving liquid made: solved again, what it holds awake)
					}
				}
				if (solved_at && within_floor(*solved_at, state)) {
					// (Stage 1345) ended as the passes' last two end them: at the edge still, the solvent and its salt together
					// (Stage 563's, a trace alone crystallizing each pass), then a solve. Broken off before it, a brine boiled
					// down to its last gram crystallized a trace a pass and never boiled its water out with its salt: puzzle 71's
					// sal ammoniac stayed dissolved in it at 185 C, and more than half of it went off as its gases
					if (!ended && pass + 1 < DRY_PASSES && at_edge()) {
						ended = true;
						const Settling together = boiled_out(cell, state);
						if (together.solved && take(together, [](size_t place) { return place; })) {
							moved = true;
							continue;
						}
					}
					break; // (Stage 1345: as the last pass, a solve its end)
				}
				if (!dry_rated_.empty()) {
					solved_at = state;
				}
				if (pass + 1 == DRY_PASSES) {
					break; // (the step's settling ends with a solve: the next step's takes the film on)
				}
				const bool crystallized = dry();
				moved = moved || crystallized;
				const bool to_and_fro = took && met_at && *met_at == state;
				// (Stage 563) at the edge still, with nothing ready to crystallize, or a trace alone each pass (silver's oxide
				// beside its nitrate): the solvent and its salt together
				if ((!crystallized || to_and_fro || pass + 2 == DRY_PASSES) && at_edge()) {
					const Settling together = boiled_out(cell, state);
					if (together.solved && take(together, [](size_t place) { return place; })) {
						moved = true;
						continue;
					}
				}
				if (!crystallized) {
					rest = true; // at its balance, and nothing at the edge to crystallize
					break;
				}
				// (Stage 555) the dry solve gave back what the solve took, to the quantum (a film of micrograms, a hydrogen
				// sulfate ion to and fro): every pass left would do the same, the last of them ending with the solve's
				if (to_and_fro) {
					take(settling, as_fast);
					break;
				}
			}
			if (answered && !speck && (rest || moved)) {
				if (rest) {
					at_rest();
				}
				return moved;
			}
			changed = moved;
		}
	}
	// several equilibria that share a species are taken in turn until none
	// moves; each is probed again only if the cell changed since it was last
	// probed (Stage 44: one that cannot move, or that moved last, is at rest
	// until another moves, so a cell with one moving equilibrium settles in
	// the first round)
	seen_.assign(equilibria_.size(), -1); // the cell's version at each one's last probe
	int version = 0;
	// (Stage 65) the cell's state after each round's joint solve: one met again is a cycle, the joint solve's balance
	// not the reactions' own (it holds traces a quantum would overshoot, at affinities they cannot run down), and the
	// rounds left are the reactions' own alone, which settle to their quanta
	std::vector<uint64_t> after_joint;
	bool joint = true;
	// (Stage 65: 64, from 16: a solution's carbon dioxide trading with its gas through water's ionisation and the
	// carbonates, their traces reach()'s alone, takes some thirty rounds to its balance after a pour. Stage 81: 256:
	// copper hydroxide dissolving in a little ammonia as its ammines, the solid project()'s alone and the ammines,
	// ammonia's protonation and water's ionisation joint, takes 130 to 250 rounds to its balance; a cell that settles
	// sooner stops sooner. Stage 85: 1024: a hardness titration's flask at pH 10, EDTA dripping in, its hydrogen ion and
	// free Y4- each a few hundred quanta among the ammonia buffer's, the carbonates', calcium's and magnesium's EDTA and
	// the dye's equilibria, takes up to 380)
	int could_version = -1; // (Stage 525) the version could_ was marked at: the equilibria the cell holds something for
	for (int round = 0; round < 1024; ++round) {
		bool moved = false;
		rounds = round + 1;
		for (size_t e = 0;; ++e) {
			if (could_version != version) {
				fast_by_.mark(state.amount, could_);
				could_version = version;
			}
			e = next_bit(could_.data(), equilibria_.size(), e);
			if (e >= equilibria_.size()) {
				break;
			}
			const Reaction &reaction = equilibria_[e];
			if (seen_[e] == version) {
				continue; // nothing changed since it was probed, or since it moved
			}
			seen_[e] = version;
			if (feasible_extent(state, reaction.terms(), true) == 0 && feasible_extent(state, reaction.terms(), false) == 0) {
				continue; // none of what it would consume, either way
			}
			if (stands(table, mixtures(cell), reaction.terms())) {
				continue; // (Stage 63) past the activity model's range: among dissolved species alone, it stands
			}
			const AffinityProbe probe(table, state, reaction.terms(), thermal(cell), &world_.meta(cell), mixtures(cell));
			double a = 0.0;
			if (!probe.at(0.0, a) || a == 0.0 || a != a) {
				continue;
			}
			const bool forward = a > 0.0;
			// (Stage 85) no further than the activity model's range: a solution it would take past it stands at its edge.
			// (Stage 256) One past it already (a quantum's rounding) is taken no further, as a rated reaction's (Stage
			// 130): its water boiled away to the last quantum, its solid dissolved into that
			const int64_t feasible = feasible_extent(state, reaction.terms(), forward);
			const int64_t ranged = mixtures(cell).ionic > MOST_IONIC_STRENGTH ? (strengthens(table, reaction.terms(), forward) ? 0 : feasible)
																			   : within_range(table, mixtures(cell), reaction.terms(), forward, feasible);
			const int64_t size = reach(probe, forward, ranged, forward ? a : -a);
			if (size != 0) {
				// a solid that appears out of the solution comes as its grains (a precipitate, Stage 44), not one lump
				std::array<SpeciesId, MAX_TERMS> appears{};
				for (size_t t = 0; t < reaction.terms().size(); ++t) {
					const Term &term = reaction.terms()[t];
					const SpeciesDef &def = table.species(term.species);
					if ((forward ? term.nu > 0 : term.nu < 0) && def.phase == Phase::Solid && def.grain > 0.0 && def.molar_volume > 0.0 &&
							state.amount[static_cast<size_t>(term.species.index)] == 0) {
						appears[t] = term.species;
					}
				}
				const Refusal refused = transform(cell, reaction, forward ? size : -size);
				CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
				for (const SpeciesId s : appears) {
					if (table.has(s)) {
						const SpeciesDef &def = table.species(s);
						// N spheres of the grain's diameter in the volume made
						const double volume = static_cast<double>(state.amount[static_cast<size_t>(s.index)]) * MOL_PER_QUANTUM * def.molar_volume;
						const double grains = volume / (0.5235987755982988 * def.grain * def.grain * def.grain);
						world_.set_particles(cell, s, grains < 1.0 ? 1 : grains < 1e15 ? static_cast<int64_t>(grains) : 1000000000000000);
					}
				}
				moved = true;
				seen_[e] = ++version; // at its balance, in the cell as it is now
			}
		}
		changed = changed || moved;
		if (!moved) {
			break;
		}
		// (Stage 63) equilibria that share a species, taken in turn, close on their joint balance slowly (copper's
		// hydrolysis, the bisulfate and water's ionisation trading hydrogen ions): once each has what it needs, they
		// are solved together, and the round after finishes each to its quantum
		if (joint && solve_together(cell)) {
			++version;
			joined = true;
			uint64_t h = 1469598103934665603ull;
			for (const int64_t q : state.amount) {
				h = (h ^ static_cast<uint64_t>(q)) * 1099511628211ull;
			}
			h = (h ^ static_cast<uint64_t>(state.energy)) * 1099511628211ull;
			if (std::find(after_joint.begin(), after_joint.end(), h) != after_joint.end()) {
				joint = false;
			} else {
				after_joint.push_back(h);
			}
		}
	}
	if (!changed) {
		at_rest();
	} else if (met && settle_observer_) {
		settle_observer_(Settled{ cell, &*met, &state, &world_.meta(cell), rounds, joined });
	}
	return changed;
}

// The solution's fast equilibria together (Stage 63, GAME_SPEC §8): each of the equilibrium law whose species are
// all there (Stage 64: a trace too), dissolved, the solvent or a gas in a cell at the room's pressure (Stage 64; a solid's is project()'s alone: it may run out), at the cell's
// temperature:
// a quasi-Newton step on their extents from the affinities themselves (Pitzer's and all), the slope the ideal
// solution's, A_r' = -RT sum_i nu_ri nu_si / n_i, damped so no amount dissolved falls below a tenth of what it was
// (a solid may be used up, its reaction then out of the system); until each is within a quantum of its balance. Its extents are then rounded and applied, each only while it runs down its
// own affinity (T1) and has what it uses; what is left is project()'s. true when anything moved.
constexpr int64_t FEW_QUANTA = 64;

bool Simulation::solve_together(CellId cell) {
	const SpeciesTable &table = world_.species();
	const CellState &state = world_.snapshot_cell(cell);
	constexpr size_t MOST = 16;
	std::array<size_t, MOST> which{};
	size_t k = 0;
	fast_by_.mark(state.amount, could_); // (Stage 525: one whose species are all there is marked by what it takes)
	for (size_t e = next_bit(could_.data(), equilibria_.size(), 0); e < equilibria_.size() && k < MOST; e = next_bit(could_.data(), equilibria_.size(), e + 1)) {
		bool ok = true, dissolved = false;
		for (const Term &t : equilibria_[e].terms()) {
			const SpeciesDef &def = table.species(t.species);
			// (Stage 64) a dissolved trace is taken in too (H+ of a few hundred quanta in a carbonate at pH 10, which the
			// carbonic acid's balance draws through water's ionisation: alone, a round moved only those few hundred)
			// (Stage 64) and a gas the cell holds, in a cell at the room's pressure (a bubble's CO2 and its water's vapour
			// trade with the solution together; a sealed cell's pressure is its own: project()'s)
			const int64_t held = state.amount[static_cast<size_t>(t.species.index)];
			ok = ok && held > 0 && (def.phase != Phase::Gas || !world_.meta(cell).sealed);
			dissolved = dissolved || def.phase == Phase::Aqueous;
		}
		if (ok && dissolved && !stands(table, mixtures(cell), equilibria_[e].terms())) {
			which[k++] = e;
		}
	}
	if (k < 2) {
		return false; // one alone is project()'s
	}
	const Thermal &heat = thermal(cell);
	if (!heat.defined || !(heat.temperature > 0.0)) {
		return false;
	}
	const double t = heat.temperature, rt = GAS_CONSTANT * t;
	const CellMeta &meta = world_.meta(cell);
	CellState here = state;
	std::vector<double> x(state.amount.size());
	state.amount.each([&](size_t s, int64_t n) { x[s] = static_cast<double>(n); });
	std::array<double, MOST> extent{}, a{}, step{};
	std::array<bool, MOST> active{};
	active.fill(true);
	// (Stage 132) the ones left out as the others' combination: back in once one of those others leaves the system
	std::array<bool, MOST> combined{};
	std::array<size_t, MOST> on{}; // the active ones, in the system's order
	std::array<std::array<double, MOST + 1>, MOST> m{};
	std::vector<double> changes(x.size()); // (Stage 132) each species' change in an iteration
	std::vector<char> gone(x.size());
	// (Stage 132) each reaction's coefficient of each species of another's terms, once: what the slopes ask at every
	// iteration for every pair
	std::array<std::array<std::array<int32_t, MAX_TERMS>, MOST>, MOST> nu_of{};
	for (size_t r = 0; r < k; ++r) {
		const std::span<const Term> its = equilibria_[which[r]].terms();
		for (size_t q = 0; q < k; ++q) {
			for (size_t u = 0; u < its.size(); ++u) {
				nu_of[r][q][u] = equilibria_[which[q]].nu(its[u].species);
			}
		}
	}
	// (Stage 132) the species the system's reactions name, ascending, and the cell's gases: what an iteration's sums
	// and its damping read (every other species' change is nought, and its amount stands), in the order they were read
	std::vector<size_t> involved, gases, liquids; // (Stage 1600) the cell's liquid species too: its one mixture's slope
	{
		std::vector<char> named(x.size(), 0);
		for (size_t r = 0; r < k; ++r) {
			for (const Term &term : equilibria_[which[r]].terms()) {
				const auto s = static_cast<size_t>(term.species.index);
				if (named[s] == 0) {
					named[s] = 1;
					involved.push_back(s);
				}
			}
		}
		std::sort(involved.begin(), involved.end());
		// (Stage 525: the gases that are there or that a reaction here names: any other is nought throughout)
		std::vector<size_t> some(involved);
		state.amount.each([&](size_t s, int64_t) { some.push_back(s); });
		std::sort(some.begin(), some.end());
		some.erase(std::unique(some.begin(), some.end()), some.end());
		for (const size_t q : some) {
			const SpeciesDef &sd = table.species(SpeciesId{ static_cast<int32_t>(q) });
			if (sd.phase == Phase::Gas) {
				gases.push_back(q);
			} else if (sd.phase == Phase::Liquid && !sd.wall) {
				liquids.push_back(q);
			}
		}
	}
	// (Stage 1600) one liquid species alone is no mixture: its ln x is nought, so its slope is nought, as before
	const bool mixture = liquids.size() >= 2;
	bool settled = false;
	++joint_tried_;
	for (int iteration = 0; iteration < 32; ++iteration) {
		size_t n = 0;
		for (size_t r = 0; r < k; ++r) {
			if (active[r]) {
				on[n++] = r;
			}
		}
		// (Stage 75) here's mixtures once for the n of them
		std::array<std::span<const Term>, MOST> terms_of{};
		std::array<double, MOST> found{};
		std::array<bool, MOST> defined_of{};
		for (size_t i = 0; i < n; ++i) {
			terms_of[i] = equilibria_[which[on[i]]].terms();
		}
		affinities(table, here, std::span<const std::span<const Term>>(terms_of.data(), n), t, &meta, std::span<double>(found.data(), n), std::span<bool>(defined_of.data(), n));
		for (size_t i = 0; i < n; ++i) {
			a[on[i]] = found[i];
			if (!defined_of[i] || a[on[i]] != a[on[i]] || a[on[i]] == HUGE_VAL || a[on[i]] == -HUGE_VAL) {
				return false;
			}
		}
		// the ideal solution's slope, J/mol per quantum (a solid's activity is one: it adds nothing); a gas's, its
		// fraction's of the cell's gas, ln y = ln n - ln N (Stage 64)
		double gas_total = 0.0;
		for (const size_t q : gases) {
			gas_total += x[q];
		}
		// (Stage 1600) and a liquid species' ln x = ln n - ln N over the cell's liquid (what affinities() reads of every
		// liquid, in one mixture): the same slope as a gas's, so a solute that crosses into a second liquid (iodine into
		// its own: the matrix held a thirteenth of its slope, so the step was thirteen times too long) is in the matrix
		double liquid_total = 0.0;
		for (const size_t q : liquids) {
			liquid_total += mixture ? x[q] : 0.0;
		}
		bool within = true;
		for (size_t i = 0; i < n; ++i) {
			const Reaction &ri = equilibria_[which[on[i]]];
			for (size_t j = 0; j < n; ++j) {
				const Reaction &rj = equilibria_[which[on[j]]];
				double sum = 0.0, gas_i = 0.0, gas_j = 0.0, liquid_i = 0.0, liquid_j = 0.0;
				const std::span<const Term> terms_i = ri.terms();
				for (size_t u = 0; u < terms_i.size(); ++u) {
					const Term &tr = terms_i[u];
					const Phase phase = table.species(tr.species).phase;
					if (phase != Phase::Aqueous && phase != Phase::Gas && !(mixture && phase == Phase::Liquid)) {
						continue;
					}
					sum += static_cast<double>(tr.nu) * static_cast<double>(nu_of[on[i]][on[j]][u]) / x[static_cast<size_t>(tr.species.index)];
					gas_i += phase == Phase::Gas ? static_cast<double>(tr.nu) : 0.0;
					liquid_i += phase == Phase::Liquid ? static_cast<double>(tr.nu) : 0.0;
				}
				for (const Term &tr : rj.terms()) {
					const Phase phase = table.species(tr.species).phase;
					gas_j += phase == Phase::Gas ? static_cast<double>(tr.nu) : 0.0;
					liquid_j += phase == Phase::Liquid ? static_cast<double>(tr.nu) : 0.0;
				}
				if (gas_total > 0.0) {
					sum -= gas_i * gas_j / gas_total;
				}
				if (liquid_total > 0.0) {
					sum -= liquid_i * liquid_j / liquid_total;
				}
				m[i][j] = -rt * sum;
			}
			m[i][n] = -a[on[i]];
			within = within && std::fabs(a[on[i]]) <= std::fabs(m[i][i]); // within a quantum of it
		}
		if (probe_joint_ && iteration == 0) {
			// (Stage 1600) the slopes beside central differences of the affinities, for a test
			JointProbe probe;
			probe.slope.assign(n * n, 0.0);
			probe.central.assign(n * n, std::nan(""));
			std::array<std::span<const Term>, MOST> spans{};
			for (size_t i = 0; i < n; ++i) {
				std::string name;
				for (const Term &tr : equilibria_[which[on[i]]].terms()) {
					name += (name.empty() ? "" : " ") + std::string(table.species(tr.species).id);
				}
				probe.reaction.push_back(name);
				spans[i] = equilibria_[which[on[i]]].terms();
				for (size_t j = 0; j < n; ++j) {
					probe.slope[i * n + j] = m[i][j];
				}
			}
			probe.defined.assign(n * n, 0);
			probe.bound.assign(n, 0.0);
			for (size_t j = 0; j < n; ++j) {
				double lowest = 1e300;
				for (const Term &tr : spans[j]) {
					const double xs = x[static_cast<size_t>(tr.species.index)];
					if (tr.nu != 0 && xs > 0.0) {
						lowest = std::min(lowest, xs);
					}
				}
				// the step is a thousandth of the scarcest species (at least ten quanta); a central difference at h and at 2h,
				// Richardson's (4 D(h) - D(2h)) / 3, whose error is the next order, 0.8 (h / lowest)^4 of the slope for a
				// logarithm (the step's own, beside the matrix's)
				const int64_t h = std::max<int64_t>(10, static_cast<int64_t>(1e-3 * lowest));
				const double ratio = static_cast<double>(h) / lowest;
				probe.bound[j] = 0.8 * (ratio * ratio) * (ratio * ratio);
				double col[4][MOST] = {};
				bool okay = true, def[4][MOST] = {};
				for (int side = 0; side < 4 && okay; ++side) {
					const int64_t shift = (side < 2 ? 1 : 2) * h * (side % 2 == 0 ? 1 : -1);
					CellState moved = here;
					for (const Term &tr : spans[j]) {
						const size_t qi = static_cast<size_t>(tr.species.index);
						const int64_t nq = static_cast<int64_t>(moved.amount[qi]) + static_cast<int64_t>(tr.nu) * shift;
						okay = okay && nq >= 1;
						moved.amount[qi] = std::max<int64_t>(nq, 1);
					}
					std::array<double, MOST> f2{};
					std::array<bool, MOST> d2{};
					affinities(table, moved, std::span<const std::span<const Term>>(spans.data(), n), t, &meta, std::span<double>(f2.data(), n), std::span<bool>(d2.data(), n));
					for (size_t i = 0; i < n; ++i) {
						col[side][i] = f2[i];
						def[side][i] = d2[i];
					}
				}
				for (size_t i = 0; i < n && okay; ++i) {
					if (!(def[0][i] && def[1][i] && def[2][i] && def[3][i])) {
						continue; // (an affinity undefined at a step: no difference to read)
					}
					const double d1 = (col[0][i] - col[1][i]) / (2.0 * static_cast<double>(h));
					const double d2h = (col[2][i] - col[3][i]) / (4.0 * static_cast<double>(h));
					probe.central[i * n + j] = (4.0 * d1 - d2h) / 3.0;
					probe.defined[i * n + j] = 1;
				}
			}
			joint_probes_.push_back(std::move(probe));
		}
		if (within) {
			settled = true;
			break;
		}
		// (Stage 132) which reaction is the others' combination: told on the slopes scaled by their diagonal (each
		// entry then at most 1 in size: the slopes are a Gibbs energy's), not against the system's largest slope. A
		// trace's slope is its amount's inverse, 1e12 times a plentiful species', and a row of plentiful species stood
		// under a millionth of a millionth of the largest: aluminate's protonation, its solid's last reaction, was left
		// out for the others' combination, nothing held the solid, and bisulfate traded with it for 1,024 rounds. The
		// solve itself is as it was.
		size_t dependent = MOST;
		{
			std::array<std::array<double, MOST>, MOST> scaled{};
			for (size_t i = 0; i < n; ++i) {
				for (size_t j = 0; j < n; ++j) {
					const double d = m[i][i] * m[j][j];
					scaled[i][j] = d > 0.0 ? m[i][j] / std::sqrt(d) : 0.0;
				}
			}
			for (size_t c = 0; c < n && dependent == MOST; ++c) {
				size_t pivot = c;
				for (size_t r = c + 1; r < n; ++r) {
					if (std::fabs(scaled[r][c]) > std::fabs(scaled[pivot][c])) {
						pivot = r;
					}
				}
				if (!(std::fabs(scaled[pivot][c]) > 1e-12)) {
					dependent = on[c]; // the reactions are not independent: one of them leaves the system (its balance is the others')
					break;
				}
				std::swap(scaled[c], scaled[pivot]);
				for (size_t r = c + 1; r < n; ++r) {
					const double f = scaled[r][c] / scaled[c][c];
					for (size_t q = c; q < n; ++q) {
						scaled[r][q] -= f * scaled[c][q];
					}
				}
			}
		}
		// Gauss's elimination with partial pivoting
		for (size_t c = 0; c < n && dependent == MOST; ++c) {
			size_t pivot = c;
			for (size_t r = c + 1; r < n; ++r) {
				if (std::fabs(m[r][c]) > std::fabs(m[pivot][c])) {
					pivot = r;
				}
			}
			if (!(std::fabs(m[pivot][c]) > 0.0)) {
				dependent = on[c];
				break;
			}
			std::swap(m[c], m[pivot]);
			for (size_t r = c + 1; r < n; ++r) {
				const double f = m[r][c] / m[c][c];
				for (size_t q = c; q <= n; ++q) {
					m[r][q] -= f * m[c][q];
				}
			}
		}
		if (dependent < MOST) {
			active[dependent] = false;
			combined[dependent] = true;
			continue;
		}
		for (size_t c = n; c-- > 0;) {
			double v = m[c][n];
			for (size_t q = c + 1; q < n; ++q) {
				v -= m[c][q] * step[on[q]];
			}
			step[on[c]] = v / m[c][c];
		}
		// damped: nothing dissolved below a tenth of what it holds; a solid may be used up exactly, and its reaction
		// then leaves the system. (Stage 132) Each species' change, from the reactions' own terms in their order: what
		// a sum over every reaction gave, to the bit (the terms a species is not in added nothing), at the cost of the
		// terms alone, not of every species times every reaction
		for (const size_t q : involved) {
			changes[q] = 0.0;
		}
		for (size_t i = 0; i < n; ++i) {
			for (const Term &term : equilibria_[which[on[i]]].terms()) {
				changes[static_cast<size_t>(term.species.index)] += static_cast<double>(term.nu) * step[on[i]];
			}
		}
		const auto change_of = [&](size_t s) { return changes[s]; };
		double lambda = 1.0;
		size_t used_up = x.size();
		for (const size_t s : involved) {
			const double change = change_of(s);
			if (!(change < 0.0) || !(x[s] > 0.0)) {
				continue;
			}
			if (table.species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Solid) {
				if (x[s] / -change < lambda) {
					lambda = x[s] / -change;
					used_up = s;
				}
			} else if (0.9 * x[s] / -change < lambda) {
				lambda = 0.9 * x[s] / -change;
				used_up = x.size();
			}
		}
		for (size_t i = 0; i < n; ++i) {
			extent[on[i]] += lambda * step[on[i]];
		}
		for (const size_t s : involved) {
			const double change = change_of(s) * lambda;
			if (change != 0.0) {
				x[s] = s == used_up ? 0.0 : x[s] + change;
				here.amount[s] = x[s] > 0.0 ? std::max<int64_t>(1, std::llround(x[s])) : 0; // what is left is there
			}
		}
		// a solid used up, or a dissolved species down to a few quanta (the limit of its rounding): its reactions leave
		// the system, reach()'s alone
		// ((Stage 132) by each reaction's own terms: the same reactions leave as by every species' every reaction)
		for (const size_t q : involved) {
			const Phase phase = table.species(SpeciesId{ static_cast<int32_t>(q) }).phase;
			gone[q] = q == used_up || (x[q] < static_cast<double>(FEW_QUANTA) && x[q] < 0.5 * static_cast<double>(state.amount[q]) &&
					(phase == Phase::Aqueous || phase == Phase::Gas));
		}
		bool left = false;
		for (size_t i = 0; i < n; ++i) {
			for (const Term &term : equilibria_[which[on[i]]].terms()) {
				if (gone[static_cast<size_t>(term.species.index)] && term.nu != 0 && active[on[i]]) {
					active[on[i]] = false;
					left = true;
				}
			}
		}
		// (Stage 132) one left out as a combination of others may no longer be one once some of them have left (copper
		// hydroxide's dissolving as its ammine, the combination of its precipitation and the ammines' formations, left out;
		// then free copper ion down to a trace took those out, and nothing held the solid: it and the ammine traded with
		// ammonia's protonation round after round, a tenth closer each, two hundred rounds)
		for (size_t r = 0; r < k && left; ++r) {
			if (!combined[r]) {
				continue;
			}
			combined[r] = false;
			bool touches = false;
			for (const Term &term : equilibria_[which[r]].terms()) {
				touches = touches || (gone[static_cast<size_t>(term.species.index)] && term.nu != 0);
			}
			active[r] = !touches;
		}
	}
	if (!settled) {
		return false;
	}
	std::array<int64_t, MOST> go{};
	int64_t most = 0;
	for (size_t r = 0; r < k; ++r) {
		go[r] = static_cast<int64_t>(std::llround(extent[r]));
		most = std::max(most, go[r] < 0 ? -go[r] : go[r]);
	}
	if (most <= 1) {
		return false; // a quantum here or there: project()'s own reach finishes it exactly
	}
	bool any = false;
	for (size_t pass = 0; pass < k; ++pass) {
		bool progressed = false;
		for (size_t r = 0; r < k; ++r) {
			if (go[r] == 0) {
				continue;
			}
			const Reaction &reaction = equilibria_[which[r]];
			const bool forward = go[r] > 0;
			const int64_t feasible = feasible_extent(state, reaction.terms(), forward);
			if (feasible < (forward ? go[r] : -go[r])) {
				continue;
			}
			// (Stage 256) no further than the activity model's range, as project()'s own rounds (X3): a film the step's
			// evaporation left at the edge, its bisulfate let go as its own ions, its copper's hydroxide ion as the
			// free ion, went from 20 to 29.9; what would pass it is left to the rounds, which stop at the edge
			const int64_t ranged = mixtures(cell).ionic > MOST_IONIC_STRENGTH ? (strengthens(table, reaction.terms(), forward) ? 0 : feasible)
																			   : within_range(table, mixtures(cell), reaction.terms(), forward, feasible);
			if (ranged < (forward ? go[r] : -go[r])) {
				continue;
			}
			const AffinityProbe probe(table, state, reaction.terms(), thermal(cell), &meta, mixtures(cell));
			double now = 0.0;
			if (!probe.at(0.0, now) || now == 0.0 || now != now || (now > 0.0) != forward) {
				continue;
			}
			const Refusal refused = transform(cell, reaction, go[r]);
			CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
			go[r] = 0;
			progressed = any = true;
		}
		if (!progressed) {
			break;
		}
	}
	joint_settled_ += any ? 1 : 0; // (those that moved something)
	return any;
}

// One rigid cell made exactly full (GAME_SPEC §6): over-full, it expels the
// excess fraction of its gas to its parent, at its own composition and
// temperature (each species rounded up to a whole quantum); its temperature
// does not change, so it is then exactly full. Under-full by more than a
// quantum of gas, it draws gas of its parent's composition and temperature:
// the gas warms or cools on mixing, so the amount is the root of
// (n + x) R T(x) / P = free volume, a quadratic. If the parent holds less, it
// draws all there is and is marked starved. Moving gas carries its enthalpy.
// true when it drew.
bool Simulation::fill(CellId cell, CellId up, EdgeId edge, bool may_draw) {
	const SpeciesTable &table = world_.species();
	const auto c = static_cast<size_t>(cell.index);
	const CellMeta &meta = world_.meta(cell);
	const CellState &state = world_.snapshot_cell(cell);
	const Thermal thermal = this->thermal(cell);
	if (!thermal.defined || !(thermal.temperature > 0.0)) {
		return false;
	}
	const Fill fill = fill_of(table, state, thermal.temperature, &world_.open_meta());
	if (!fill.defined) {
		return false;
	}
	const double free = meta.volume - fill.condensed;
	// as gas_excess() has it, to the last bit: T1 judges the expulsion by that number
	const double excess = fill.gas + fill.condensed - meta.volume;
	std::vector<SpeciesAmount> amounts;
	if (excess > 0.0 && fill.gas > 0.0) {
		const double fraction = excess < fill.gas ? excess / fill.gas : 1.0;
		for (size_t s = state.amount.first(); s < state.amount.size(); s = state.amount.after(s)) {
			const SpeciesId id{ static_cast<int32_t>(s) };
			if (state.amount[s] > 0 && table.species(id).phase == Phase::Gas) {
				// rounded up: the cell ends a fraction of a quantum under-full,
				// which no draw can fill, so it is settled in this one step.
				// (Stage 116) What that took past its share is credited to the next step's: a gas a few quanta of a
				// mixture's leaves at its share's rate, not a quantum a step however short the step
				const uint64_t key = carry_key(Process::Settle, edge.index, static_cast<int32_t>(s));
				double &credit = carried_[key];
				carrying_.push_back(key);
				credit = std::max(0.0, credit);
				const double share = static_cast<double>(state.amount[s]) * fraction - credit;
				int64_t out = 0;
				if (share > 0.0) {
					out = static_cast<int64_t>(share);
					out += static_cast<double>(out) < share ? 1 : 0;
				}
				credit = static_cast<double>(out) - share;
				amounts.push_back(SpeciesAmount{ id, Amount{ out < state.amount[s] ? out : state.amount[s] } });
			}
		}
		if (!amounts.empty()) {
			const Refusal refused = transfer(edge, cell, amounts, enthalpy_carried(table, amounts, thermal.temperature));
			CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
		}
		return false;
	}
	if (!may_draw || !(-excess > MOL_PER_QUANTUM * GAS_CONSTANT * thermal.temperature / world_.room_pressure())) {
		return false; // full, to within what one quantum of gas would fill
	}
	const CellState &source = world_.snapshot_cell(up);
	const Thermal source_thermal = this->thermal(up);
	if (!source_thermal.defined) {
		return false;
	}
	// the parent's gas, and its heat capacity per mole
	double source_gas = 0.0, capacity = 0.0;
	for (size_t s = source.amount.first(); s < source.amount.size(); s = source.amount.after(s)) {
		const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (source.amount[s] > 0 && def.phase == Phase::Gas) {
			const double mol = static_cast<double>(source.amount[s]) * MOL_PER_QUANTUM;
			source_gas += mol;
			capacity += mol * def.cp;
		}
	}
	if (!(source_gas > 0.0)) {
		starved_[c] = 1;
		return false;
	}
	capacity /= source_gas;
	// Drawing x mol gives (gas + x) mol at T(x) = (C T + x c Ts) / (C + x c):
	// the heat capacities weigh the two temperatures. Exactly full when
	//   (gas + x) (C T + x c Ts) R / P = free (C + x c),
	// a quadratic in x with one positive root (the cell is under-full).
	const double gas = fill.gas * world_.room_pressure() / (GAS_CONSTANT * thermal.temperature);
	const double g = GAS_CONSTANT / world_.room_pressure();
	const double ct = thermal.heat_capacity * thermal.temperature;
	const double cts = capacity * source_thermal.temperature;
	const double qa = g * cts;
	const double qb = g * (ct + gas * cts) - free * capacity;
	const double qc = g * gas * ct - free * thermal.heat_capacity; // < 0
	const double root = std::sqrt(qb * qb - 4.0 * qa * qc);
	const double fills = qb >= 0.0 ? 2.0 * qc / (-qb - root) : (-qb + root) / (2.0 * qa);
	double draw = fills;
	if (!(fills <= source_gas)) {
		draw = source_gas; // all there is, and still under-full
		starved_[c] = 1;
	}
	const double fraction = draw / source_gas;
	for (size_t s = source.amount.first(); s < source.amount.size(); s = source.amount.after(s)) {
		const SpeciesId id{ static_cast<int32_t>(s) };
		if (source.amount[s] > 0 && table.species(id).phase == Phase::Gas) {
			const auto in = static_cast<int64_t>(static_cast<double>(source.amount[s]) * fraction);
			if (in > 0) {
				amounts.push_back(SpeciesAmount{ id, Amount{ in < source.amount[s] ? in : source.amount[s] } });
			}
		}
	}
	if (amounts.empty()) {
		return false;
	}
	const Refusal refused = transfer(edge, up, amounts, enthalpy_carried(table, amounts, source_thermal.temperature));
	CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
	return true;
}

// The end of the step: every cell at its fast equilibria and every rigid cell
// exactly full (GAME_SPEC §6, §8; the demo's subset: every cell at one
// atmosphere, so gas flow is not a rate but this condition).
//
// The cells form a tree rooted at the elastic cells (breadth first along the
// open gas edges, in index order). Each cell, deepest first: its equilibria,
// then, if it is rigid, its volume against its parent. Expelling changes
// neither its temperature nor its composition, so its equilibria still hold.
// Drawing changes both, so they are taken again, and the volume again, until
// it draws no more (or eight times: then it is left under-full and marked
// starved, the step's limit on how fast a cell can pull gas in). A parent is
// settled after its children, and nothing a
// parent does afterwards changes a child, so one sweep leaves every cell at
// equilibrium and full.
void Simulation::equilibrate() {
	cost_begin();
	begin_step();
	if (world_.thermal()) {
		process_ = Process::Settle;
		timeless_ = true; // (no time passes: no plunger moves, nothing crosses a conduit)
		settle();
		timeless_ = false;
		cost_lap(Cost::Equilibria);
	}
}

std::vector<double> Simulation::speciation(const CellState &state, const CellMeta &meta) const {
	const bool pressed = meta.pressed && meta.layer && (meta.over != 0.0 || meta.cushion > 0.0);
	if (solving_ && world_.thermal() && !meta.sealed && !pressed && !meta.reservoir) {
		// (Stage 428) a layer at its head: its pressure and each condensed species' potential with it
		const double head = meta.layer ? meta.head : 0.0;
		Equilibrium answer = head != 0.0 ? solver_.open(world_.species(), state, meta.room + head, nullptr, head) : solver_.open(world_.species(), state, meta.room);
		if (answer.converged) {
			return std::move(answer.quanta);
		}
	}
	std::vector<double> whole(state.amount.size());
	state.amount.each([&](size_t s, int64_t n) { whole[s] = static_cast<double>(n); });
	return whole;
}

// (Stage 149) one cell's settling alone: project() behind a public name, after what a step's start makes ready
bool Simulation::settle_cell(CellId cell) {
	if (cell.index < 0 || cell.index >= world_.cell_count() || world_.meta(cell).reservoir || !world_.thermal()) {
		return false;
	}
	cost_begin();
	const double head = world_.meta(cell).head;
	begin_step();
	if (world_.meta(cell).head != head) { // (Stage 428) the cell as it stands: its head as given, not its column weighed again
		world_.set_head(cell, head);
	}
	process_ = Process::Settle;
	mark_faces();
	const bool moved = project(cell);
	cost_lap(Cost::Equilibria);
	return moved;
}

std::optional<World> build_settled(World::Builder builder, std::span<const Reaction> reactions, std::string *why) {
	std::optional<World> world = builder.build(why);
	for (int round = 0; world && world->thermal() && round < 16; ++round) {
		// the builder's own cells: settling grows a column's layers (empty), which the builder does not have
		const int cells = world->cell_count();
		Simulation sim(*world, std::vector<Reaction>(reactions.begin(), reactions.end()));
		sim.set_checking(false);
		sim.equilibrate();
		const World &settled = sim.world();
		bool moved = false;
		for (int c = 0; c < cells; ++c) {
			const CellId cell{ c };
			double before = 0.0, after = 0.0;
			if (world->temperature(cell, before) && settled.temperature(cell, after) && std::abs(after - before) > 1e-6) {
				moved = true;
			}
			// and nothing moved at all: a cell made exactly full (its gas drawn or expelled) is not yet the world returned
			moved = moved || world->snapshot_cell(cell).amount != settled.snapshot_cell(cell).amount;
		}
		if (!moved) {
			break;
		}
		const SpeciesTable &table = settled.species();
		for (int c = 0; c < cells; ++c) {
			const CellId cell{ c };
			const CellState &state = settled.snapshot_cell(cell);
			for (int k = 0; k < table.species_count(); ++k) {
				const SpeciesId s{ k };
				if (table.species(s).retired) {
					continue;
				}
				builder.set_amount(cell, s, Amount{ state.amount[static_cast<size_t>(k)] });
				if (table.species(s).phase == Phase::Solid && !table.species(s).wall) {
					builder.set_particles(cell, s, state.particles[static_cast<size_t>(k)]);
				}
			}
			if (!state.grades.empty()) {
				builder.set_grades(cell, state.grades); // (Stage 509)
			}
		}
		world = builder.build(why);
	}
	return world;
}

void Simulation::settle() {
	const auto cells = static_cast<size_t>(world_.cell_count());
	starved_.assign(cells, 0);
	mark_faces();
	if (!tree_built_ || tree_version_ != world_.topology_version()) {
		build_tree();
	}
	// (Stage 89) the closure first: every sealed vessel with a plunger or a conduit at the pressure it is full at as
	// the step ends, in rounds with its fast equilibria; what it gave an open vessel is that one's to settle, below
	if (!timeless_) {
		cost_lap(Cost::Equilibria); // (Stage 149: the tree is the cells')
		close_vessels();
		cost_lap(Cost::Closure);
	}
	settle_cells();
	// a column's layers (Stage 47), on no gas path: each at its fast equilibria too (a layer that boils makes steam
	// in it, which the column takes up at the next step). (Stage 88) A sealed vessel's stand at its pressure: theirs
	// follow its sizing, below
	for (const int32_t layer : world_.cells_of(CellRole::Layer)) { // (GAME_SPEC §4.9, Stage 268)
		const CellId cell{ layer };
		if (!world_.meta(cell).pressed && !world_.meta(cell).frozen && thermal(cell).defined) {
			project(cell);
		}
	}
	// (Stage 88) a sealed vessel sized to what its top came to, then its cells at their equilibria at that pressure,
	// in turn until neither moves (a layer that boils takes room, and its vessel's pressure rises on it): sized first,
	// so that a layer's equilibria never run at a pressure its top has left (a void its top's vapour has since filled:
	// at next to no pressure a layer's water would boil without end); the last word the equilibria's (P1), what the
	// last sizing would still move the next step's
	find_columns();
	for (const Column &col : columns_) {
		if (!world_.meta(col.top).sealed || world_.meta(col.top).frozen || col.cells.size() < 2) {
			continue;
		}
		constexpr int ROUNDS = 4;
		for (int round = 0; round < ROUNDS; ++round) {
			if (!size_vessel(col) && round > 0) {
				break;
			}
			bool moved = false;
			for (const CellId cell : col.cells) {
				moved = (thermal(cell).defined && project(cell)) || moved;
			}
			if (!moved) {
				break;
			}
		}
	}
}

// The gas tree: the cells breadth first from the elastic ones along the open
// gas edges, in index order. It changes only when an edge does.
void Simulation::build_tree() {
	const auto cells = static_cast<size_t>(world_.cell_count());
	const std::span<const Edge> edges = world_.edges();
	tree_built_ = true;
	tree_version_ = world_.topology_version();
	depth_.assign(cells, -1);
	parent_.assign(cells, -1);
	parent_edge_.assign(cells, -1);
	order_.clear();
	for (const int32_t root : world_.cells_of(CellRole::Elastic)) { // (Stage 268: no reservoir, nor rigid, nor a layer: a layer is no root of the air, Stage 47)
		if (!world_.meta(CellId{ root }).frozen) { // (a frozen cell none at all: Stage 61)
			depth_[static_cast<size_t>(root)] = 0;
			order_.push_back(static_cast<size_t>(root));
		}
	}
	for (size_t head = 0; head < order_.size(); ++head) {
		const size_t at = order_[head];
		for (const int32_t x : world_.edges_of(CellId{ static_cast<int32_t>(at) })) { // (Stage 267: its own, in order)
			const auto i = static_cast<size_t>(x);
			const Edge &e = edges[i];
			if (!e.open || (e.phases & PHASES_GAS) == 0 || e.column || e.conduit.count > 0) { // (a column's edge is no gas path; nor a conduit: Stage 89)
				continue;
			}
			const auto a = static_cast<size_t>(e.a.index);
			const auto b = static_cast<size_t>(e.b.index);
			if (a != at && b != at) {
				continue;
			}
			const size_t other = a == at ? b : a;
			if (depth_[other] == -1 && !world_.meta(CellId{ static_cast<int32_t>(other) }).reservoir) {
				depth_[other] = depth_[at] + 1;
				parent_[other] = static_cast<int32_t>(at);
				parent_edge_[other] = static_cast<int32_t>(i);
				order_.push_back(other);
			}
		}
	}
	// the sealed cells, group by group (Stage 28): none of them was reached
	sealed_order_.clear();
	sealed_groups_.clear();
	for (const int32_t rigid : world_.cells_of(CellRole::Rigid)) { // (Stage 268)
		const auto c = static_cast<size_t>(rigid);
		const CellMeta &m = world_.meta(CellId{ rigid });
		if (depth_[c] != -1 || m.reservoir || m.frozen) {
			continue;
		}
		const size_t begin = sealed_order_.size();
		depth_[c] = 0;
		sealed_order_.push_back(c);
		for (size_t head = begin; head < sealed_order_.size(); ++head) {
			const size_t at = sealed_order_[head];
			for (const int32_t x : world_.edges_of(CellId{ static_cast<int32_t>(at) })) { // (Stage 267)
				const auto i = static_cast<size_t>(x);
				const Edge &e = edges[i];
				// (Stage 89: a conduit holds back what crosses it, each end at its own pressure: the closure's, not at once here.
				// Stage 88: nor is a column's edge a gas path here, as it is none from the open air: a sealed vessel's
				// layers stand at its pressure, sized and settled with it)
				if (!e.open || (e.phases & PHASES_GAS) == 0 || e.conduit.count > 0 || e.column || (static_cast<size_t>(e.a.index) != at && static_cast<size_t>(e.b.index) != at)) {
					continue;
				}
				const auto other = static_cast<size_t>(static_cast<size_t>(e.a.index) == at ? e.b.index : e.a.index);
				if (depth_[other] == -1 && !world_.meta(CellId{ static_cast<int32_t>(other) }).reservoir) {
					depth_[other] = depth_[at] + 1;
					parent_[other] = static_cast<int32_t>(at);
					parent_edge_[other] = static_cast<int32_t>(i);
					sealed_order_.push_back(other);
				}
			}
		}
		sealed_groups_.emplace_back(begin, sealed_order_.size());
	}
}

// Two cells sealed together share one pressure (GAME_SPEC §6, Stage 28): gas
// runs from the one at the higher pressure into the other, at its own
// composition and temperature, carrying its enthalpy, as much as leaves the
// giver at no lower a pressure than the taker (to the last quantum: a
// bisection on the share of its gas). true when any moved.
bool Simulation::equalize(CellId cell, CellId up, EdgeId edge, double wanted, int64_t *moved) {
	const SpeciesTable &table = world_.species();
	const Thermal a = thermal(cell), b = thermal(up);
	if (moved != nullptr) {
		*moved = 0;
	}
	if (!a.defined || !b.defined || a.pressure == b.pressure) {
		return false;
	}
	const bool out = a.pressure > b.pressure;
	const CellId giver = out ? cell : up, taker = out ? up : cell;
	const double t_giver = out ? a.temperature : b.temperature;
	const CellState gives = world_.snapshot_cell(giver), takes = world_.snapshot_cell(taker);
	const CellMeta &mg = world_.meta(giver), &mt = world_.meta(taker);
	std::vector<SpeciesAmount> amounts;
	const auto share = [&](double f) {
		amounts.clear();
		for (size_t s = gives.amount.first(); s < gives.amount.size(); s = gives.amount.after(s)) {
			if (gives.amount[s] > 0 && table.species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Gas) {
				const auto n = static_cast<int64_t>(static_cast<double>(gives.amount[s]) * f);
				if (n > 0) {
					amounts.push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(s) }, Amount{ n < gives.amount[s] ? n : gives.amount[s] } });
				}
			}
		}
	};
	// the giver's pressure less the taker's, had the share last taken (`amounts`) run
	++equalized_;
	const auto gap_of = [&]() {
		++gaps_measured_;
		CellState g = gives, t = takes;
		for (const SpeciesAmount &x : amounts) {
			g.amount[static_cast<size_t>(x.species.index)] -= x.amount.quanta;
			t.amount[static_cast<size_t>(x.species.index)] += x.amount.quanta;
		}
		const Energy e = enthalpy_carried(table, amounts, t_giver);
		g.energy -= e.quanta;
		t.energy += e.quanta;
		const Thermal tg = thermal_state(table, g, &mg), tt = thermal_state(table, t, &mt);
		return tg.defined && tt.defined ? tg.pressure - tt.pressure : -1.0;
	};
	double lo = 0.0, hi = 1.0;
	share(hi);
	const double gap_at_all = gap_of();
	if (gap_at_all >= 0.0) {
		lo = hi;
	} else {
		// (Stage 561) The gap falls as the share grows, near enough in a straight line: a secant between its ends finds
		// where it turns in a few measures, and one on either side, two quanta off, leaves the halvings below nothing to
		// measure but what lies between. They go as they went, to the same share: a share at or under one whose gap was
		// nought or over has such a gap, and one at or past a share under it is under it.
		double known_lo = 0.0, known_hi = 1.0; // (known_lo: nought until one is measured)
		{
			int64_t most = 0;
			for (const SpeciesAmount &x : amounts) {
				most = std::max(most, x.amount.quanta);
			}
			double gap_lo = out ? a.pressure - b.pressure : b.pressure - a.pressure, gap_hi = gap_at_all;
			const double quantum = most > 0 ? 1.0 / static_cast<double>(most) : 1.0;
			const auto measure = [&](double f) {
				share(f);
				const double gap = gap_of();
				if (gap >= 0.0) {
					known_lo = f;
					gap_lo = gap;
				} else {
					known_hi = f;
					gap_hi = gap;
				}
				return gap;
			};
			constexpr int SECANTS = 8;
			for (int i = 0; i < SECANTS && known_hi - known_lo > 4.0 * quantum && gap_lo > gap_hi; ++i) {
				const double at = known_lo + (known_hi - known_lo) * (gap_lo / (gap_lo - gap_hi)), off = 2.0 * quantum;
				const double under = at - off, over = at + off;
				const double was_lo = known_lo, was_hi = known_hi;
				if (under > known_lo && under < known_hi) {
					measure(under);
				}
				if (over > known_lo && over < known_hi) {
					measure(over);
				}
				if (known_lo == was_lo && known_hi == was_hi) {
					break;
				}
			}
			share(hi);
		}
		// (Stage 438) What runs is whole quanta, each a gas's amount times the share rounded down: never fewer as the
		// share grows. So a share whose quanta are an end's has that end's gap, measured again by nothing; and once the
		// two ends' quanta are one, every share between them runs those, and the halving is done. The same share as
		// the sixty halvings found, quantum for quantum, at a few dozen pressures where it measured 120
		std::vector<SpeciesAmount> at_lo, at_hi = amounts;
		share(lo);
		at_lo = amounts;
		bool lo_measured = false; // (the empty share's gap is not taken for granted)
		const auto same = [](const std::vector<SpeciesAmount> &x, const std::vector<SpeciesAmount> &y) {
			if (x.size() != y.size()) {
				return false;
			}
			for (size_t k = 0; k < x.size(); ++k) {
				if (x[k].species != y[k].species || x[k].amount.quanta != y[k].amount.quanta) {
					return false;
				}
			}
			return true;
		};
		for (int i = 0; i < 60 && !same(at_lo, at_hi); ++i) {
			const double middle = 0.5 * (lo + hi);
			share(middle);
			if (same(amounts, at_hi)) {
				hi = middle;
			} else if (lo_measured && same(amounts, at_lo)) {
				lo = middle;
			} else if (middle <= known_lo || (middle < known_hi && gap_of() >= 0.0)) {
				lo = middle;
				at_lo = amounts;
				lo_measured = true;
			} else {
				hi = middle;
				at_hi = amounts;
			}
		}
	}
	share(lo);
	if (wanted != 0.0 && (wanted > 0.0) == out && !amounts.empty()) {
		int64_t plain = 0;
		for (const SpeciesAmount &x : amounts) {
			plain += x.amount.quanta;
		}
		if (std::fabs(wanted) > static_cast<double>(plain)) {
			share(std::min(1.0, lo * std::fabs(wanted) / static_cast<double>(plain)));
		}
	}
	if (amounts.empty()) {
		return false;
	}
	if (moved != nullptr) {
		int64_t ran = 0;
		for (const SpeciesAmount &x : amounts) {
			ran += x.amount.quanta;
		}
		*moved = out ? ran : -ran;
	}
	const Refusal refused = transfer(edge, giver, amounts, exhaust(edge, giver, amounts, enthalpy_carried(table, amounts, t_giver), t_giver)); // (Stage 302)
	CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
	return true;
}

// (Stage 302, the knob H10 off) a gas leaving a along an edge with an exhaust gives its heat first, along that edge, to the
// colder cell it joins a to, down to that cell's temperature: what its enthalpy carries over the colder cell's is
// conducted there, hot to cold, and the gas leaves with the rest (the same energy out of a as ever). Not where the
// exhaust is held off for the process at work, or its colder cell is none (a reservoir), or not colder
Energy Simulation::exhaust(EdgeId edge, CellId from, std::span<const SpeciesAmount> moved, Energy carried, double kelvin) {
	const std::span<const Edge> edges = world_.edges();
	const Edge &e = edges[static_cast<size_t>(edge.index)];
	if (e.exhaust < 0 || static_cast<size_t>(e.exhaust) >= edges.size() || from != e.a) {
		return carried;
	}
	const Edge &x = edges[static_cast<size_t>(e.exhaust)];
	const CellId cold = x.a == e.a ? x.b : x.a;
	if (!x.open || (x.a != e.a && x.b != e.a) || cold == e.a || world_.meta(cold).reservoir || world_.held_off(process_, x)) {
		return carried;
	}
	const Thermal hot_t = thermal(e.a);
	const Thermal cold_t = thermal(cold);
	if (!hot_t.defined || !cold_t.defined || !(cold_t.temperature > 0.0) || !(cold_t.temperature < hot_t.temperature) || !(cold_t.temperature < kelvin)) {
		return carried;
	}
	const Energy left = enthalpy_carried(world_.species(), moved, cold_t.temperature);
	const Energy given{ carried.quanta - left.quanta };
	if (given.quanta <= 0) {
		return carried;
	}
	const Refusal r = transfer(EdgeId{ e.exhaust }, e.a, {}, given);
	CHEM_ASSERT(r == Refusal::None, refusal_text(r));
	return left;
}

// (Stage 441) which cells face a gas they take a deposit from (a wall's ring: nothing boils in it, project()), as the
// links stand: made again at every settling's start, before the closure's
void Simulation::mark_faces() {
	faces_.assign(static_cast<size_t>(world_.cell_count()), 0);
	for (const int32_t at : world_.links(LinkKind::Wall)) {
		const Edge &e = world_.edges()[static_cast<size_t>(at)];
		if (static_cast<size_t>(e.a.index) < faces_.size()) {
			faces_[static_cast<size_t>(e.a.index)] = 1;
		}
	}
}

void Simulation::settle_cells() {
	// the breadth-first order is by depth, then by discovery: settle it backwards
	for (size_t k = order_.size(); k-- > 0;) {
		const size_t c = order_[k];
		const CellId cell{ static_cast<int32_t>(c) };
		project(cell);
		if (!world_.meta(cell).rigid) {
			continue;
		}
		const CellId up{ parent_[c] };
		const EdgeId edge{ parent_edge_[c] };
		constexpr int ROUNDS = 8;
		for (int round = 0; round < ROUNDS; ++round) {
			if (!fill(cell, up, edge)) {
				break; // full, or it expelled: its equilibria stand
			}
			if (!project(cell)) {
				fill(cell, up, edge); // what the draw's rounding left
				break;
			}
			if (round == ROUNDS - 1) {
				// a fast reaction in it consumes gas as fast as it arrives: it
				// has drawn its fill eight times this step. It may be left
				// under-full, never over-full.
				starved_[c] = 1;
				fill(cell, up, edge, false);
			}
		}
	}
	// the sealed cells (Stage 28): each at its equilibria, and a group at one pressure, deepest first, until no gas runs.
	// (Stage 438) A round's run closes its gap as the gas alone would; the projections then give some of it back (a liquid
	// under its vapour makes up what left: a beaker of warm water under a pumped bell jar, each round 3 % less than the
	// last, 300 to 1000 rounds to one pressure, its boiling held to what eight rounds a step ran). So from the second round
	// a pair runs what the last run says closes the rest: the gap the projections left over what a quantum run closed of
	// it (a secant on the rounds' own map). The same balance as the rounds' end, in a few of them
	for (const auto &[begin, end] : sealed_groups_) {
		constexpr int ROUNDS = 8;
		std::vector<int64_t> ran(end - begin, 0);
		std::vector<double> gaps(end - begin, 0.0);
		for (int round = 0; round < ROUNDS; ++round) {
			bool moved = false;
			for (size_t k = end; k-- > begin;) {
				const size_t c = sealed_order_[k];
				project(CellId{ static_cast<int32_t>(c) });
				if (parent_[c] >= 0) {
					// the gap now, as the projections left it: what the last run closed of it, a quantum, says how many close the rest
					const CellId cid{ static_cast<int32_t>(c) }, uid{ parent_[c] };
					const Thermal &ta = thermal(cid), &tb = thermal(uid);
					const double g = ta.defined && tb.defined ? ta.pressure - tb.pressure : 0.0;
					double wanted = 0.0;
					const int64_t last = ran[k - begin];
					const double was = gaps[k - begin];
					if (last != 0 && was != 0.0 && (g > 0.0) == (was > 0.0) && (g > 0.0) == (last > 0)) {
						const double slope = (was - g) / static_cast<double>(last); // Pa a quantum run
						if (slope > 0.0) {
							wanted = g / slope;
						}
					}
					int64_t now = 0;
					moved = equalize(cid, uid, EdgeId{ parent_edge_[c] }, wanted, &now) || moved;
					gaps[k - begin] = g;
					ran[k - begin] = now;
				}
			}
			if (!moved) {
				break;
			}
			if (round == ROUNDS - 1) {
				// (Stage 79) still running after its rounds (two syringes far apart, one pulled empty): each at its
				// equilibria with what it holds at the end, the last of the gas to come in the next step (P1)
				for (size_t k = end; k-- > begin;) {
					project(CellId{ static_cast<int32_t>(sealed_order_[k]) });
				}
			}
		}
	}
}

// A cell's thermal state, derived once and kept until a primitive touches the
// cell: the same value thermal_state() would give, many times cheaper.
const Thermal &Simulation::thermal(CellId cell) {
	const auto c = static_cast<size_t>(cell.index);
	if (!thermal_valid_[c]) {
		kept_thermal(cell);
		thermal_valid_[c] = 1;
	}
#if CHEM_ASSERT_ABORTS
	// (Stage 1016) whatever changed the cell since said so (transfer(), transform(), a circuit's conduct)
	// (Stage 1101) held on the temperature itself: a layer's head, a stirring or a brim draws a revision too, and nothing here is derived of them
	if (!thermal_key_[c].same(world_, cell)) {
		const Thermal now = thermal_state(world_.species(), world_.snapshot_cell(cell), &world_.meta(cell));
		CHEM_ASSERT(now == thermal_[c], "a cell changed within a step and its temperature was not derived again (thermal_valid_)");
	}
#endif
	return thermal_[c];
}

// (Stage 53) derived again only if what it is derived from changed since: the same value, exactly
const Thermal &Simulation::kept_thermal(CellId cell) const {
	const auto c = static_cast<size_t>(cell.index);
	if (thermal_key_.size() <= c) {
		thermal_key_.resize(c + 1);
	}
	if (thermal_.size() <= c) {
		thermal_.resize(c + 1);
	}
	ThermalKey &key = thermal_key_[c];
	if (!key.same(world_, cell)) {
		if (sums_.size() <= c) {
			sums_.resize(c + 1);
		}
		KeptSums &kept = sums_[c];
		const CellState &state = world_.snapshot_cell(cell);
		if (!kept.known || kept.revision != world_.matter_revision(cell)) {
			kept.sums = matter_sums(world_.species(), state);
			kept.revision = world_.matter_revision(cell);
			kept.known = true;
		}
#if CHEM_ASSERT_ABORTS
		{
			const MatterSums now = matter_sums(world_.species(), state);
			CHEM_ASSERT(now.known == kept.sums.known && now.formation == kept.sums.formation && now.capacity == kept.sums.capacity,
					"a cell's matter changed under the same matter revision (World::touch)");
		}
#endif
		thermal_[c] = thermal_state(world_.species(), state, &world_.meta(cell), kept.sums);
		key.keep(world_, cell);
	}
	return thermal_[c];
}

const Simulation::KeptPresent &Simulation::present(CellId cell) const {
	const auto c = static_cast<size_t>(cell.index);
	if (held_species_.size() <= c) {
		held_species_.resize(c + 1);
	}
	KeptPresent &kept = held_species_[c];
	if (!kept.known || kept.revision != world_.matter_revision(cell)) {
		const SpeciesTable &table = world_.species();
		const SparseCounts &amount = world_.snapshot_cell(cell).amount;
		kept.species.clear();
		kept.matter = false;
		amount.each([&](size_t s, int64_t n) {
			kept.species.push_back(static_cast<int32_t>(s));
			kept.matter = kept.matter || (n > 0 && !table.species(SpeciesId{ static_cast<int32_t>(s) }).wall);
		});
		kept.revision = world_.matter_revision(cell);
		kept.known = true;
	}
	return kept;
}

ExcessRest *Simulation::rest_of(CellId cell) {
	const auto c = static_cast<size_t>(cell.index);
	if (rests_.size() <= c) {
		rests_.resize(c + 1);
	}
	return &rests_[c];
}

const CellMixtures &Simulation::mixtures(CellId cell) {
	const auto c = static_cast<size_t>(cell.index);
	if (mixtures_.size() <= c) {
		mixtures_.resize(c + 1);
	}
	KeptMixtures &kept = mixtures_[c];
	if (!kept.known || kept.revision != world_.matter_revision(cell)) {
		kept.mixtures = cell_mixtures(world_.species(), world_.snapshot_cell(cell));
		kept.revision = world_.matter_revision(cell);
		kept.known = true;
	}
#if CHEM_ASSERT_ABORTS
	{
		const CellMixtures now = cell_mixtures(world_.species(), world_.snapshot_cell(cell));
		CHEM_ASSERT(now.gas == kept.mixtures.gas && now.liquid == kept.mixtures.liquid && now.particles == kept.mixtures.particles,
				"a cell's matter changed under the same matter revision (World::touch)");
	}
#endif
	return kept.mixtures;
}

bool Simulation::ThermalKey::same(const World &world, CellId cell) const {
	if (!known || revision != world.revision(cell)) {
		return false;
	}
#if CHEM_ASSERT_ABORTS
	const CellState &state = world.snapshot_cell(cell);
	const CellMeta &meta = world.meta(cell);
	CHEM_ASSERT(energy == state.energy && volume == meta.volume && sealed == meta.sealed && rigid == meta.rigid && reservoir == meta.reservoir &&
						amount == state.amount,
			"a cell changed under the same revision: a write to it drew none (World::touch)");
#endif
	return true;
}

void Simulation::ThermalKey::keep(const World &world, CellId cell) {
	known = true;
	revision = world.revision(cell);
#if CHEM_ASSERT_ABORTS
	const CellState &state = world.snapshot_cell(cell);
	const CellMeta &meta = world.meta(cell);
	energy = state.energy;
	amount = state.amount;
	volume = meta.volume;
	sealed = meta.sealed;
	rigid = meta.rigid;
	reservoir = meta.reservoir;
#endif
}

bool Simulation::temperature(CellId cell, double &kelvin) const {
	if (cell.index < 0 || cell.index >= world_.cell_count()) {
		return false;
	}
	const CellMeta &meta = world_.meta(cell);
	if (meta.reservoir) {
		kelvin = meta.reservoir_temperature;
		return true;
	}
	const Thermal &t = kept_thermal(cell);
	kelvin = t.temperature;
	return t.defined;
}

Refusal Simulation::transfer(EdgeId edge, CellId from, std::span<const SpeciesAmount> amounts, Energy energy, std::span<const SizeShare> sizes) {
	const Edge &e = world_.edges()[static_cast<size_t>(edge.index)];
	thermal_valid_[static_cast<size_t>(e.a.index)] = 0;
	thermal_valid_[static_cast<size_t>(e.b.index)] = 0;
	const Refusal refused = world_.transfer(edge, from, amounts, energy, sizes);
	if (refused == Refusal::None) { // the flows (§13.6), from a to b
		const size_t at = static_cast<size_t>(edge.index) * PROCESSES + static_cast<size_t>(process_);
		if (flows_.energy.size() <= at) {
			flows_.energy.resize(world_.edges().size() * PROCESSES, 0);
			flows_.grams.resize(world_.edges().size() * PROCESSES, 0.0);
		}
		const int64_t sign = from == e.a ? 1 : -1;
		flows_.energy[at] += sign * energy.quanta;
		double g = 0.0;
		for (const SpeciesAmount &x : amounts) {
			g += static_cast<double>(x.amount.quanta) * MOL_PER_QUANTUM * static_cast<double>(world_.species().molar_mass_ug(x.species)) * 1e-6;
		}
		flows_.grams[at] += static_cast<double>(sign) * g;
	}
	return refused;
}

Refusal Simulation::transform(CellId cell, const Reaction &reaction, int64_t extent) {
	thermal_valid_[static_cast<size_t>(cell.index)] = 0;
	const Refusal refused = world_.transform(cell, reaction, extent);
	if (refused == Refusal::None && !reactions_.empty() && &reaction >= reactions_.data() && &reaction < reactions_.data() + reactions_.size()) {
		count(static_cast<size_t>(cell.index), static_cast<size_t>(&reaction - reactions_.data()), extent);
	}
	if (refused == Refusal::None) { // the flows (§13.6): a rated reaction, or an equilibrium after them
		size_t r = SIZE_MAX;
		if (!reactions_.empty() && &reaction >= reactions_.data() && &reaction < reactions_.data() + reactions_.size()) {
			r = static_cast<size_t>(&reaction - reactions_.data());
		} else if (!equilibria_.empty() && &reaction >= equilibria_.data() && &reaction < equilibria_.data() + equilibria_.size()) {
			r = reactions_.size() + static_cast<size_t>(&reaction - equilibria_.data());
		}
		if (r != SIZE_MAX) {
			flows_.extent[static_cast<size_t>(cell.index)][r] += extent;
			flowed(static_cast<size_t>(cell.index));
		}
	}
	return refused;
}

int64_t Simulation::tally(size_t reaction, CellId cell) const {
	const SparseCounts *ran = tallied(cell);
	return ran != nullptr && reaction < ran->size() ? (*ran)[reaction] : 0;
}

void Simulation::count(size_t cell, size_t reaction, int64_t extent) {
	if (tally_.size() <= cell) {
		tally_.resize(static_cast<size_t>(world_.cell_count()), SparseCounts(reactions_.size()));
	}
	tally_[cell][reaction] += extent;
}

std::vector<int64_t> Simulation::tally_all() const {
	const size_t each = reactions_.size();
	std::vector<int64_t> all(tally_.size() * each, 0);
	for (size_t c = 0; c < tally_.size(); ++c) {
		tally_[c].each([&](size_t r, int64_t n) { all[c * each + r] = n; });
	}
	return all;
}

void Simulation::restore_tally(const std::vector<int64_t> &tally) {
	const size_t each = reactions_.size();
	tally_.assign(each > 0 ? tally.size() / each : 0, SparseCounts(each));
	for (size_t k = 0; k < tally_.size() * each; ++k) {
		if (tally[k] != 0) {
			tally_[k / each][k % each] = tally[k];
		}
	}
}

// what was derived before the step may be stale: a host may have changed the world between steps
// (Stage 178, GAME_SPEC §5) each cell's share of the last step's conducted heat that its transforms hid
void Simulation::foretell_hidden() {
	const auto cells = static_cast<size_t>(world_.cell_count());
	hides_.assign(cells, 0.0);
	if (!(guide_limits_.pinned > 0.0) || !world_.thermal()) {
		return;
	}
	const std::span<const Edge> edges = world_.edges();
	const size_t reactions = flows_.reactions;
	if (flows_.energy.size() != edges.size() * PROCESSES || reactions != reactions_.size() + equilibria_.size() || flows_.extent.size() != cells) {
		return; // (no step before this one, or the bench changed since)
	}
	const SpeciesTable &table = world_.species();
	std::vector<double> came(cells, 0.0); // J conducted into each cell in the last step
	for (size_t e = 0; e < edges.size(); ++e) {
		const int64_t q = flows_.energy[e * PROCESSES + static_cast<size_t>(Process::Heat)];
		if (q == 0) {
			continue;
		}
		const auto a = static_cast<size_t>(edges[e].a.index), b = static_cast<size_t>(edges[e].b.index);
		if (a < cells) {
			came[a] -= static_cast<double>(q) * JOULE_PER_QUANTUM;
		}
		if (b < cells) {
			came[b] += static_cast<double>(q) * JOULE_PER_QUANTUM;
		}
	}
	// (by the flows alone, which a save holds: not by which cells this simulation saw write them)
	for (const int32_t cell : world_.cells_of(CellRole::Matter)) { // (Stage 268: no reservoir's)
		const auto c = static_cast<size_t>(cell);
		if (c >= cells || came[c] == 0.0 || !present(CellId{ cell }).matter) { // (a ring of glass hides nothing)
			continue;
		}
		const Thermal &t = kept_thermal(CellId{ cell });
		if (!t.defined || !(t.heat_capacity > 0.0)) {
			continue;
		}
		// J its fast equilibria took, as the guide counts it (guide_after): a boil's, an evaporation's, a condensing's,
		// which the cell's settling takes within the step the heat comes in. A rated reaction's (ice melting at its
		// affinity's end) is taken a step on, by react(): foretold, it read worse (docs/TDD_178_HEAT_FORETOLD.md)
		double taken = 0.0;
		const SparseCounts &went = flows_.extent[c];
		for (size_t r = went.from(reactions_.size()); r < went.size(); r = went.after(r)) {
			const int64_t extent = went[r];
			const Reaction &reaction = r < reactions_.size() ? reactions_[r] : equilibria_[r - reactions_.size()];
			double enthalpy = 0.0;
			for (const Term &term : reaction.terms()) {
				const SpeciesDef &def = table.species(term.species);
				enthalpy += static_cast<double>(term.nu) * (def.hf + def.cp * (t.temperature - T0));
			}
			taken += enthalpy * static_cast<double>(extent) * MOL_PER_QUANTUM;
		}
		// the same way as the heat, and no more than came; of what a few joules are, nothing is foretold
		const double fed = taken > 0.0 && came[c] > 0.0 ? std::min(taken, came[c]) : taken < 0.0 && came[c] < 0.0 ? std::max(taken, came[c]) : 0.0;
		if (std::fabs(came[c]) > guide_limits_.hidden_joules) {
			hides_[c] = std::min(fed / came[c], MOST_HIDDEN_SHARE);
		}
	}
}

void Simulation::begin_step() {
	in_step_ = false;
	halved_at_step_ = closure_halved_; // (Stage 132: the step's budget of halvings)
	grow_columns(); // (Stage 47: before anything is sized by the cells)
	weigh_heads(); // (Stage 428: each layer's head, from its column as it stands)
	if (world_.thermal()) {
		world_.weigh_columns(); // (Stage 426: gravity's edge to each column's cells)
	}
	const auto cells = static_cast<size_t>(world_.cell_count());
	thermal_.resize(cells);
	thermal_valid_.assign(cells, 0);
	in_step_ = true;
	foretell_hidden(); // (Stage 178: from the last step's flows, before they are cleared)
	flows_.reactions = reactions_.size() + equilibria_.size();
	flows_.seconds = step_seconds_; // (Stage 233)
	flows_.energy.assign(world_.edges().size() * PROCESSES, 0);
	flows_.grams.assign(world_.edges().size() * PROCESSES, 0.0);
	// (Stage 168) the extents' rows cleared where a step wrote them, not the whole of every cell's every reaction
	if (flows_.extent.size() != cells || flowed_.size() != cells || (cells > 0 && flows_.extent[0].size() != flows_.reactions)) {
		flows_.extent.assign(cells, SparseCounts(flows_.reactions));
		flowed_.assign(cells, 0);
	} else {
		for (const int32_t cell : flowed_cells_) {
			flows_.extent[static_cast<size_t>(cell)].assign(flows_.reactions);
			flowed_[static_cast<size_t>(cell)] = 0;
		}
	}
	flowed_cells_.clear();
	landed_m3_.assign(cells, 0.0);
	landed_kg_.assign(cells, 0.0);
	crossed_.clear();
	slid_.clear();
	pumped_.clear(); // (Stage 101)
	deposited_.clear(); // (Stage 425)
	burned_.clear(); // (Stage 514)
	burnt_off_.clear(); // (Stage 538)
	conducted_.clear(); // (Stage 110)
	fell_.clear();
	weighed_.clear(); // (Stage 426)
	blended_.clear(); // (Stage 697)
	thickened_.clear(); // (Stage 909)
	process_ = Process::Reaction;
	configure_columns();
	configure_tubes(); // (Stage 95)
	held_.clear();
	stood_.assign(cells, 0.0); // (Stage 441: the temperatures the walls' gases stand at, their fractions their liquids' there)
	if (world_.thermal()) {
		for (const int32_t at : world_.links(LinkKind::Wall)) {
			const Edge &e = world_.edges()[static_cast<size_t>(at)];
			if (e.open && e.deposit > 0.0 && !world_.meta(e.b).reservoir) {
				const Thermal &t = thermal(e.b);
				stood_[static_cast<size_t>(e.b.index)] = t.defined ? t.temperature : 0.0;
			}
		}
	}
	if (guiding_) {
		cost_lap(Cost::Begin); // (Stage 149)
		guide_before();
		cost_lap(Cost::Guide);
	}
}

// (Stage 117, GAME_SPEC §3, The step's length) each cell as the step begins: its temperature and its amounts
void Simulation::guide_before() {
	const auto cells = static_cast<size_t>(world_.cell_count());
	guide_cells_.resize(cells);
	guide_conducted_.assign(cells, 0); // (Stage 161)
	guide_rated_.assign(cells, 0);
	guide_rated_gas_.assign(cells, 0); // (Stage 166)
	if (guide_gases_.empty()) {
		const SpeciesTable &species_table = world_.species();
		// (Stage 515) a solid's grains some law reads: a surface law's, which its salt grows on or wears away
		guide_grains_.assign(static_cast<size_t>(species_table.species_count()), 0);
		guide_grain_laws_.assign(static_cast<size_t>(species_table.species_count()), {});
		for (size_t r = 0; r < reactions_.size(); ++r) {
			if (laws_[r]->surface && reactions_[r].kinetics().in.index >= 0) {
				guide_grains_[static_cast<size_t>(reactions_[r].kinetics().in.index)] = 1;
				guide_grain_laws_[static_cast<size_t>(reactions_[r].kinetics().in.index)].push_back(static_cast<int32_t>(r)); // (Stage 773)
			}
		}
		guide_solvents_.clear(); // (Stage 773) the liquids a solution is made in
		for (int32_t s = 0; s < species_table.species_count(); ++s) {
			const SpeciesDef &def = species_table.species(SpeciesId{ s });
			if (def.phase == Phase::Liquid && def.dissolves && !def.wall) {
				guide_solvents_.push_back(s);
			}
		}
		for (int32_t s = 0; s < species_table.species_count(); ++s) {
			if (species_table.species(SpeciesId{ s }).phase == Phase::Gas) {
				guide_gases_.push_back(s);
			}
		}
		// (Stage 256) a gas's dissolved form: the dissolved species of a fast equilibrium of a gas and it alone
		guide_dissolved_gas_.assign(static_cast<size_t>(species_table.species_count()), 0);
		for (const Reaction &r : equilibria_) {
			if (r.terms().size() == 2) {
				const SpeciesDef &a = species_table.species(r.terms()[0].species), &b = species_table.species(r.terms()[1].species);
				if (a.phase == Phase::Gas && b.phase == Phase::Aqueous) {
					guide_dissolved_gas_[static_cast<size_t>(r.terms()[1].species.index)] = 1;
				} else if (b.phase == Phase::Gas && a.phase == Phase::Aqueous) {
					guide_dissolved_gas_[static_cast<size_t>(r.terms()[0].species.index)] = 1;
				}
			}
		}
		// (Stage 830) one that nothing else could take or make in the cell only follows its gas: the gas's own share holds it,
		// and nothing else reads it (carbon dioxide's makes the ions a conductivity reads, so it keeps its own).
		// (Stage 890) for each other reaction that names it, what else that needs on either side (the solvent apart): where one
		// of each side's is not there, it cannot run (rusting, where there is no iron)
		guide_follows_.assign(guide_dissolved_gas_.size(), -1);
		guide_needs_.assign(guide_dissolved_gas_.size(), {});
		for (const std::vector<Reaction> *all : { &reactions_, &equilibria_ }) {
			for (const Reaction &r : *all) {
				for (size_t k = 0; k < r.terms().size(); ++k) {
					const auto s = static_cast<size_t>(r.terms()[k].species.index);
					if (guide_dissolved_gas_[s] == 0) {
						continue;
					}
					if (all == &equilibria_ && r.terms().size() == 2 && guide_follows_[s] < 0 && species_table.species(r.terms()[1 - k].species).phase == Phase::Gas) {
						guide_follows_[s] = r.terms()[1 - k].species.index; // (its own exchange)
						continue;
					}
					for (const bool consumed : { true, false }) {
						std::vector<int32_t> needs;
						for (const Term &term : r.terms()) {
							if ((term.nu < 0) == consumed && static_cast<size_t>(term.species.index) != s && species_table.species(term.species).phase != Phase::Liquid) {
								needs.push_back(term.species.index);
							}
						}
						guide_needs_[s].push_back(std::move(needs));
					}
				}
			}
		}
		// (Stage 195) a vapour and its liquid: a fast equilibrium of the two alone (water's evaporation, ethanol's), each
		// vapour a bit of a cell's mask (guide_after); past 32 of them, a vapour is held as one over its liquid everywhere
		guide_gas_words_.assign((static_cast<size_t>(species_table.species_count()) + 63) / 64, 0);
		for (const int32_t s : guide_gases_) {
			set_bit(guide_gas_words_.data(), static_cast<size_t>(s));
		}
		guide_vapour_bit_.assign(static_cast<size_t>(species_table.species_count()), -1);
		guide_vapour_liquid_.clear();
		for (const Reaction &e : equilibria_) {
			if (e.terms().size() == 2) {
				const Term &a = e.terms()[0], &b = e.terms()[1];
				const Phase pa = species_table.species(a.species).phase, pb = species_table.species(b.species).phase;
				const Term *gas = pa == Phase::Gas && pb == Phase::Liquid ? &a : pb == Phase::Gas && pa == Phase::Liquid ? &b : nullptr;
				if (gas != nullptr && guide_vapour_bit_[static_cast<size_t>(gas->species.index)] == -1) {
					guide_vapour_bit_[static_cast<size_t>(gas->species.index)] = static_cast<int32_t>(guide_vapour_liquid_.size());
					guide_vapour_liquid_.push_back((gas == &a ? b : a).species.index);
				}
			}
		}
		guide_liquid_mask_.assign(static_cast<size_t>(species_table.species_count()), 0);
		for (size_t k = 0; k < std::min<size_t>(guide_vapour_liquid_.size(), 32); ++k) {
			guide_liquid_mask_[static_cast<size_t>(guide_vapour_liquid_[k])] |= uint32_t{ 1 } << k;
		}
	}
	for (size_t c = 0; c < cells; ++c) {
		GuideCell &g = guide_cells_[c];
		const CellId id{ static_cast<int32_t>(c) };
		g.reservoir = world_.meta(id).reservoir;
		if (g.reservoir) {
			continue;
		}
		const uint64_t revision = world_.revision(id);
		if (revision == g.revision && !g.amount.empty()) {
			continue; // as the last step left it, and measured so
		}
		g.revision = revision;
		const Thermal &t = kept_thermal(id);
		g.kelvin = t.defined ? t.temperature : 0.0;
		g.capacity = t.defined ? t.heat_capacity : 0.0;
		g.amount = world_.snapshot_cell(id).amount;
		g.present = present(id).species; // (Stage 168)
	}
}

// what the step changed, as a share of what a step may (GUIDE_*): the largest, and where
bool guide_spent(int64_t began_with, double took) {
	return began_with > 0 && took >= GUIDE_SPENT * static_cast<double>(began_with);
}

void Simulation::guide_after() {
	const double KELVIN = guide_limits_.kelvin, HIDDEN = guide_limits_.hidden, SHARE = guide_limits_.share;
	// (Stage 830) a dissolved gas that nothing else there could take or make (Stage 890: by what each other reaction of it needs beside
	// it, `there` telling what is there) only follows its gas: it makes no ions, and away from its gas it is as any solute
	const auto alone = [&](size_t s, const auto &there) {
		return s < guide_follows_.size() && guide_follows_[s] >= 0 && std::none_of(guide_needs_[s].begin(), guide_needs_[s].end(), [&](const std::vector<int32_t> &needs) {
			return std::all_of(needs.begin(), needs.end(), [&](int32_t other) { return there(static_cast<size_t>(other)); });
		});
	};
	const auto dissolved_gas = [&](size_t s, const auto &there) { return s < guide_dissolved_gas_.size() && guide_dissolved_gas_[s] != 0 && !alone(s, there); };
	changed_ = Change{};
	const size_t cells = std::min(guide_cells_.size(), static_cast<size_t>(world_.cell_count()));
	// (Stage 441) the heat the walls' dew drew from a gas its own liquid holds (Deposited::held), J: its liquid evaporated
	// what the faces took, at a rate the faces read at a fraction the step did not move. Its driver is the walls' (their
	// temperatures, the gas's fraction), not a heat the solve misjudged: a hot dish's steamed walls held it to its floor
	std::vector<double> walls_drew(cells, 0.0);
	for (const Deposited &x : deposited_) {
		const auto gas = static_cast<size_t>(world_.edges()[static_cast<size_t>(x.edge.index)].b.index);
		if (!x.held || gas >= cells) {
			continue;
		}
		const SpeciesDef &vapour = world_.species().species(x.species), &condensed = world_.species().species(x.solid);
		const double latent = vapour.hf - condensed.hf + (vapour.cp - condensed.cp) * (x.kelvin - T0); // J/mol, at the giver's temperature
		walls_drew[gas] += (x.taken ? 1.0 : -1.0) * latent * static_cast<double>(x.quanta) * MOL_PER_QUANTUM;
	}
	// (Stage 195) a gas's share a step: GUIDE_GAS (its readers integrate it over the step), but `share` in a vessel a
	// pump drew on in the step and in every vessel within it (its parent's, or theirs): the pump sweeps at its pressure
	// as the step began, and what the jar's gas cools by evaporating with it is read by every cell under the jar
	std::vector<char> pumped_under(cells, 0);
	for (const Pumped &p : pumped_) {
		if (p.from.index >= 0 && static_cast<size_t>(p.from.index) < cells) {
			pumped_under[static_cast<size_t>(p.from.index)] = 1;
		}
	}
	if (!pumped_.empty()) {
		for (size_t c = 0; c < cells; ++c) {
			for (int32_t up = c < parent_.size() ? parent_[c] : -1, hops = 0; up >= 0 && hops < 64 && pumped_under[c] == 0; ++hops) {
				pumped_under[c] = static_cast<size_t>(up) < cells && pumped_under[static_cast<size_t>(up)] != 0 ? 1 : 0;
				up = static_cast<size_t>(up) < parent_.size() ? parent_[static_cast<size_t>(up)] : -1;
			}
		}
	}
	// and a vapour whose liquid lies in the cell or in a vessel within it (its layers, a beaker open into it) keeps `share`:
	// its liquid's evaporation carries the heat the liquid's temperature reads, at the pace the vapour is carried off
	guide_liquid_under_.assign(cells, 0);
	if (!guide_vapour_liquid_.empty()) {
		std::vector<int32_t> top_of(cells, -1);
		for (const Column &col : columns_) {
			for (size_t k = 1; k < col.cells.size(); ++k) {
				if (static_cast<size_t>(col.cells[k].index) < cells) {
					top_of[static_cast<size_t>(col.cells[k].index)] = col.top.index;
				}
			}
		}
		for (size_t c = 0; c < cells; ++c) {
			const SparseCounts &amount = guide_cells_[c].amount;
			uint32_t mask = 0;
			amount.each([&](size_t s, int64_t n) { mask |= n > 0 ? guide_liquid_mask_[s] : 0; });
			if (mask == 0) {
				continue;
			}
			guide_liquid_under_[c] |= mask;
			int32_t up = top_of[c] >= 0 ? top_of[c] : c < parent_.size() ? parent_[c] : -1;
			for (int hops = 0; up >= 0 && static_cast<size_t>(up) < cells && hops < 64; ++hops) {
				guide_liquid_under_[static_cast<size_t>(up)] |= mask;
				up = static_cast<size_t>(up) < parent_.size() ? parent_[static_cast<size_t>(up)] : -1;
			}
		}
	}
	const auto gas_share = [&](size_t c, size_t s, bool liquid_now) {
		if (c < cells && pumped_under[c] != 0) {
			return SHARE;
		}
		const int32_t bit = s < guide_vapour_bit_.size() ? guide_vapour_bit_[s] : -1;
		if (bit < 0) {
			return guide_limits_.gas;
		}
		return bit >= 32 || liquid_now || (c < cells && (guide_liquid_under_[c] >> bit & 1U) != 0) ? SHARE : guide_limits_.gas;
	};
	// the heat conducted into each cell (J); its conductance, W/K
	guide_heat_.assign(cells, 0.0);
	guide_conductance_.assign(cells, 0.0);
	guide_drained_.assign(cells, 0);
	guide_mouthed_.assign(cells, 0);
	const std::span<const Edge> edges = world_.edges();
	for (const Edge &e : edges) {
		// a cell whose drain takes all its liquid each step (a condenser's outlet): what liquid it holds as a step
		// ends is that step's flow, not what it keeps, so its amount is no change of its state
		if (e.open && e.drain && e.rate < 0.0 && static_cast<size_t>(e.a.index) < cells) {
			guide_drained_[static_cast<size_t>(e.a.index)] = 1;
		}
		if (e.open && e.conductance > 0.0) {
			for (const CellId end : { e.a, e.b }) {
				if (static_cast<size_t>(end.index) < cells) {
					guide_conductance_[static_cast<size_t>(end.index)] += e.conductance;
				}
			}
		}
		// (Stage 166) a cell a mouth exchanges gas with (exchange_gases()'s edges): its gases are read by their fractions
		if (e.open && !e.column && (e.exchange > 0.0 || e.convection > 0.0) && (e.phases & PHASES_GAS) != 0) {
			for (const CellId end : { e.a, e.b }) {
				if (static_cast<size_t>(end.index) < cells) {
					guide_mouthed_[static_cast<size_t>(end.index)] = 1;
				}
			}
		}
	}
	for (size_t e = 0; e < edges.size() && (e + 1) * PROCESSES <= flows_.energy.size(); ++e) {
		const int64_t q = flows_.energy[e * PROCESSES + static_cast<size_t>(Process::Heat)];
		if (q == 0) {
			continue;
		}
		const auto a = static_cast<size_t>(edges[e].a.index), b = static_cast<size_t>(edges[e].b.index);
		if (a < cells) {
			guide_heat_[a] -= static_cast<double>(q) * JOULE_PER_QUANTUM;
		}
		if (b < cells) {
			guide_heat_[b] += static_cast<double>(q) * JOULE_PER_QUANTUM;
		}
	}
	// a column's layers (each side's, if split) are one to the amounts: they discretise its gradients, and what moves
	// among them is the column's own solve, at any step (Stage 116); its top (its gas) and the sides apart
	const SpeciesTable &table = world_.species();
	// (Stage 256) a liquid held by the cell's measure where it is a trace of it: `trace` of the cell's matter (the
	// room's water as dew on a cold wall, a film on ice that grows and freezes by turns: no reading sees it, and held by
	// its own share it took the steps of the whole). A dissolved species keeps its own (a solution's probes read it by
	// concentration), and a solid its own: its first grains are what a salt grows on, where without them it must
	// nucleate again
	// (Stage 712, the user, 2026-12-22: inbox requests 198, 216) A liquid's trace by the larger of its cell's matter and the
	// liquid its room would hold (the vessel's volume, a column's whole, at the liquid's own molar volume): a cell that is
	// mostly gas held micrograms of dew in an empty cylinder (its 0.08 g of air) to a fiftieth of a hundredth of itself, the
	// whole lab's step with it. A full vessel's is as before, near enough; a cell with no room said, its matter alone
	const auto room_holds = [&](int32_t cell, size_t s) {
		const CellMeta &m = world_.meta(CellId{ cell });
		const double room = m.column_volume > 0.0 ? m.column_volume : m.rigid ? m.volume : 0.0, molar = table.species(SpeciesId{ static_cast<int32_t>(s) }).molar_volume;
		return room > 0.0 && molar > 0.0 ? room / molar / MOL_PER_QUANTUM : 0.0;
	};
	// (Stage 1205) a solid that shrinks is on its way to none, and nothing grows on it: held by GUIDE_SOLID_TRACE of its cell,
	// where there is a liquid for it to go into (`wet`, asked only for one). With none, by itself as before: a metal burning
	// away heats what it lies in, 5 K of a crucible's 1,460 C
	// (Stage 773) Its grains are read only where a surface law reading them could run: where its driver is, for one that
	// makes or takes a dissolved species a solution (a liquid that dissolves, or one of its dissolved species), and for a
	// phase's change (ice freezing or melting, iodine subliming) anywhere. In a dry
	// cell (a dish's last copper sulfate, its trihydrate grown from nothing by its pentahydrate's dehydration) no law reads
	// them, and the solid is a trace of its cell as a liquid is; a drop of its solution arriving reads them again from its
	// step on. `held`: whether the cell holds a species, more than the guide's floor of it (GUIDE_FLOOR of its matter, or
	// GUIDE_QUANTA): the 14 quanta of water a dried dish keeps on its last salt are none
	// (Stage 773) A solution that is a trace of its cell (all its liquid and what is dissolved in it under `trace` of the
	// cell's matter: a cake's last film, a drained bed's liquor drying on hot glass) is held by the cell's measure as its
	// liquid is (Stage 256), what is dissolved in it too: no reading resolves it (no meter reads a film, Stage 175), and
	// held by their own shares its micrograms took the least step for seconds as it dried. A surface law there reads no
	// grains: what grows from such a film is a trace of its cell as the film was
	const auto grains_read = [&](size_t s, const auto &held, bool trace_solution) {
		for (const int32_t r : guide_grain_laws_[s]) {
			const Reaction &reaction = reactions_[static_cast<size_t>(r)];
			const SpeciesId driver = reaction.kinetics().driver;
			if (!trace_solution && driver.index >= 0 && held(static_cast<size_t>(driver.index))) {
				return true;
			}
			bool dissolved = false;
			for (const Term &term : reaction.terms()) {
				if (table.species(term.species).phase == Phase::Aqueous) {
					dissolved = true;
					if (!trace_solution && held(static_cast<size_t>(term.species.index))) {
						return true;
					}
				}
			}
			if (!dissolved && reaction.terms().size() == 2) {
				return true; // (a phase's change, freezing or melting or subliming, needs no partner: it runs wherever it is)
			}
			if (!dissolved || trace_solution) {
				continue;
			}
			for (const int32_t solvent : guide_solvents_) {
				if (held(static_cast<size_t>(solvent))) {
					return true;
				}
			}
		}
		return false;
	};
	// (Stage 1205) a solid that shrinks is on its way to none, and nothing grows on it: held by GUIDE_SOLID_TRACE of its cell,
	// where there is a liquid for it to go into (`wet`, asked only for one). With none, by itself as before: a metal burning
	// away heats what it lies in, 5 K of a crucible's 1,460 C. (Stage 773) What is dissolved in a trace solution, and a solid
	// whose grains no law reads, by its cell
	const auto trace_floor = [&](size_t s, double floor, int64_t total, int32_t cell, bool shrinks, const auto &wet, const auto &held, bool trace_solution) {
		const Phase phase = table.species(SpeciesId{ static_cast<int32_t>(s) }).phase;
		if (phase == Phase::Liquid) {
			return std::max(floor, guide_limits_.trace * std::max(static_cast<double>(total), room_holds(cell, s)));
		}
		const bool by_cell = (phase == Phase::Aqueous && trace_solution) ||
				(phase == Phase::Solid && (s >= guide_grains_.size() || guide_grains_[s] == 0 || !grains_read(s, held, trace_solution)));
		if (by_cell) {
			return std::max(floor, guide_limits_.trace * static_cast<double>(total));
		}
		return phase == Phase::Solid && shrinks && wet() ? std::max(floor, std::min(guide_limits_.trace, GUIDE_SOLID_TRACE) * static_cast<double>(total)) : floor;
	};
	// (Stage 1205) whether a cell holds a liquid, for a solid to dissolve in
	const auto wetted = [&](CellId of, const SparseCounts &held) {
		const auto &here = present(of).species;
		return std::any_of(here.begin(), here.end(), [&](int32_t k) {
			return table.species(SpeciesId{ k }).phase == Phase::Liquid && static_cast<size_t>(k) < held.size() && held[static_cast<size_t>(k)] > 0;
		});
	};
	// (Stage 773) a vessel's glass, of its cell: no measure of what the cell holds (a drop on a dish is a drop, however
	// heavy the dish)
	const auto walled = [&](size_t s) { return table.species(SpeciesId{ static_cast<int32_t>(s) }).wall; };
	const auto liquid_kind = [&](size_t s) { // (Stage 773) a solution's: its liquids and what is dissolved in them
		const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
		return !def.wall && (def.phase == Phase::Liquid || def.phase == Phase::Aqueous);
	};
	const auto burned_here = [&](int32_t c, int32_t s) {
		return std::any_of(guide_burned_.begin(), guide_burned_.end(), [&](const MouthBurned &b) { return b.cell == c && b.species == s; });
	};
	guide_group_.assign(cells, -1);
	std::vector<int32_t> tops;
	for (const Column &col : columns_) {
		const auto group = static_cast<int32_t>(tops.size());
		tops.push_back(col.cells.size() > 1 ? col.cells[1].index : col.top.index);
		for (size_t k = 1; k < col.cells.size(); ++k) { // (its layers: [0] is its top, its gas)
			if (static_cast<size_t>(col.cells[k].index) < cells) {
				guide_group_[static_cast<size_t>(col.cells[k].index)] = group;
			}
		}
	}
	// (Stage 100) And a tube's cells are one: its slugs lie now in this cell of its row and now in that, and what
	// moves among them is the tube's own solve (the closure's, over any span). Cell by cell, a thermometer's thread
	// drawing back into its bulb was at every step a slug that had lost a large share of itself, and a cell whose
	// temperature was another slug's: a minute of its cooling took 8000 steps of a 240th of a second.
	std::vector<char> tubed(cells, 0);
	for (const Tube &tube : world_.tubes()) {
		if (tube.off || tube.cells.empty()) {
			continue;
		}
		const auto group = static_cast<int32_t>(tops.size());
		tops.push_back(tube.cells.front().index);
		for (const CellId c : tube.cells) {
			if (static_cast<size_t>(c.index) < cells) {
				guide_group_[static_cast<size_t>(c.index)] = group;
				tubed[static_cast<size_t>(c.index)] = 1;
			}
		}
	}
	// (Stage 161) What a vessel takes from an outlet. A step may change an amount by a share (SHARE) because a rate
	// that reads the amount is taken as it stood when the step began: a rated reaction's by its solution, an outlet's
	// by its vessel's level, a mouth's exchange by the two gases, the closure's flows by the vessels' pressures, gas
	// swept through a vessel by its mixture. What a burette lets into a flask comes at a rate the burette's level
	// sets, and the flask's equilibria are its balance as the step ends, at any step: nothing reads the flask's
	// solution, and held to the share the flask's sodium, growing from none, held a titration to a fiftieth of what
	// had run in at every step. So what is condensed in a cell may change by a larger share (`apart`, a half: not
	// none, so that a rate that begins as an amount grows, a salt past its solubility, begins within a step of it)
	// where in this step:
	//   - it took liquid from an outlet or an overflow (the taker of a drain's or an overflow's flow);
	//   - and no rate read what is condensed in it: no rated reaction had a rate in it (react()), no circuit's step
	//     changed it, it gave nothing by an outlet or an overflow, it is not sealed, the closure moved nothing to or
	//     from it, and nothing else moved matter over its edges but its own settling and its vessel's layers.
	// Every gas, and every other cell, keeps the share.
	// (Stage 175) A rated reaction, by what its step held. Each law integrates its own species over the step (a
	// solid's cube root, an order's decay) and holds the rest as the step began: its driver (rate_driver). So where
	// every rated reaction of a cell took what its rate asked, each one's driver is measured, as the step began against
	// as it ends, and may change by `rate` of itself; what is condensed in the cell is then read by no rate, and may
	// change by `measured` (its heat, its volumes and its mouth still read it). A reaction held short (at its
	// affinity's end, by what the cell held) took an equilibrium's extent, no rate's: its cell keeps the share, as
	// before.
	std::vector<char> took(cells, 0), read_condensed(cells, 0), by_rate(cells, 0);
	const bool rates = guide_limits_.rate > 0.0;
	for (size_t c = 0; c < cells; ++c) {
		const bool rated = c < guide_rated_.size() && guide_rated_[c] != 0;
		const bool by_driver = rates && rated && !(c < guide_short_.size() && guide_short_[c] != 0);
		by_rate[c] = by_driver ? 1 : 0;
		read_condensed[c] = (c < guide_conducted_.size() && guide_conducted_[c] != 0) || (rated && !by_driver) || world_.meta(CellId{ static_cast<int32_t>(c) }).sealed;
	}
	// (Stage 620) whether reaction r took, in the step, GUIDE_SPENT of what cell c held of its species `in` as the step
	// began
	const auto spent = [&](size_t c, size_t r, int32_t in) {
		const SparseCounts &held = guide_cells_[c].amount;
		const auto at = static_cast<size_t>(in);
		const int64_t began_with = at < held.size() ? held[at] : 0;
		const int64_t extent = flowed_[c] != 0 ? flows_.extent_of(c, r) : 0;
		double took = 0.0;
		for (const Term &term : reactions_[r].terms()) {
			took -= term.species.index == in ? static_cast<double>(term.nu) * static_cast<double>(extent) : 0.0;
		}
		return guide_spent(began_with, took);
	};
	if (rates) {
		for (const RateBegan &began : guide_rates_) {
			const auto c = static_cast<size_t>(began.cell);
			if (c >= cells || by_rate[c] == 0) {
				continue;
			}
			const auto r = static_cast<size_t>(began.reaction);
			const Reaction &reaction = reactions_[r];
			const int32_t in = reaction.kinetics().in.index;
			if (!began.closed) {
				continue;
			}
			// (Stage 620) a rate that spent its own species in the step, GUIDE_SPENT of what its cell held of it as the step
			// began: its driver as the step ends is what was brought in the step (a holdup fed and burnt within it: a
			// spirit lamp's vapour), whose length it follows, not the rate's; what brings it is measured where it is
			if (spent(c, r, in)) {
				continue;
			}
			const double nuclei = began.ended_nuclei;
			// What the step's extent was off by is of the order of the driver's change of it (the trapezoid, close_rates,
			// takes half of that back): so the driver's change counts by how much of the cell the extent was, in full
			// where it moved SHARE of a species or more (a reaction near its balance has a driver that is a small
			// difference, changing by all of itself, and an extent of nothing)
			const SparseCounts &was_held = guide_cells_[c].amount, &now_held = world_.snapshot_cell(CellId{ began.cell }).amount;
			int64_t total = 0, solution = 0, matter = 0; // (Stage 773: its solution's, against `trace` of the cell's matter, its walls none)
			for (const int32_t sp : present(CellId{ began.cell }).species) {
				total += now_held[static_cast<size_t>(sp)];
				solution += liquid_kind(static_cast<size_t>(sp)) ? now_held[static_cast<size_t>(sp)] : 0;
				matter += walled(static_cast<size_t>(sp)) ? 0 : now_held[static_cast<size_t>(sp)];
			}
			const bool trace_solution = solution > 0 && static_cast<double>(solution) < guide_limits_.trace * static_cast<double>(matter);
			// (Stage 441: on a wall's ring, by its condensate's trace: its dew freezing at 0 C from nothing is no share of the ring)
			const bool face = c < faces_.size() && faces_[c] != 0;
			const double floor = std::max({ GUIDE_FLOOR * static_cast<double>(total), static_cast<double>(GUIDE_QUANTA), face ? guide_limits_.trace * static_cast<double>(total) : 0.0 });
			const int64_t extent = flowed_[c] != 0 ? flows_.extent_of(c, r) : 0;
			double moved = 0.0; // the largest share of a species the extent was
			for (const Term &term : reaction.terms()) {
				const auto sp = static_cast<size_t>(term.species.index);
				const int64_t most_held = std::max(sp < was_held.size() ? was_held[sp] : 0, sp < now_held.size() ? now_held[sp] : 0);
				// (Stage 479) a solid is measured by a trace of its cell (`trace`), as a liquid is (Stage 256), but the
				// grains a surface law grows on or wears away: alum's trihydrate, made from nothing by a first order
				// as the crucible warmed, moved a share of itself a step with the driver, and held the step until it
				// came to a hundredth of the crucible (docs/TDD_479_SOLID_BY_ITS_CELL.md)
				// (Stage 773) and in a solution that is a trace of its cell, what is dissolved in it and the grains it grows,
				// as guide_after's trace_floor holds them: a film's micrograms moved all of themselves a step
				const bool grains = laws_[r]->surface && term.species.index == in;
				const Phase phase = world_.species().species(term.species).phase;
				const bool solid = !grains && phase == Phase::Solid;
				// (Stage 1205: grains worn away in a liquid, by GUIDE_SOLID_TRACE of their cell: the last of them goes ever faster as it shrinks)
				const bool shrinks = grains && term.nu * extent < 0;
				const double part = solid || (trace_solution && phase != Phase::Gas) ? guide_limits_.trace
						: shrinks && wetted(CellId{ began.cell }, now_held) ? std::min(guide_limits_.trace, GUIDE_SOLID_TRACE)
																			: 0.0;
				const double least = part > 0.0 ? std::max(floor, part * static_cast<double>(total)) : floor;
				moved = std::max(moved, std::fabs(static_cast<double>(term.nu) * static_cast<double>(extent)) / std::max(least, static_cast<double>(most_held)));
			}
			const double weight = std::min(1.0, moved / SHARE);
			// (a direction turned: all of it changed)
			const double was = began.driver, is = began.ended;
			const double most = std::max(std::fabs(was), std::fabs(is));
			double share = most > 0.0 ? weight * std::fabs(is - was) / most / guide_limits_.rate : 0.0;
			// its nuclei alike, by how many the step's were of the particles there. (Stage 585) They are borne by the
			// trapezoid (close_rates), off by a twelfth of the square of their rate's change (of a rate that grows as
			// e^(kh): (kh)^2/12 of the step's): held to half the rate's limit, what the step bearing its first rate was
			// off by at that limit. A rate held to 2 % of itself a step held ammine's copper oxide to 332 steps in its
			// ten seconds at 100x, no nearer short steps than at 20 % (docs/TDD_585_NUCLEI_BY_THE_TRAPEZOID.md)
			const double more = std::max(began.nuclei, nuclei);
			if (more > 0.0) {
				const double grains = static_cast<double>(std::max<int64_t>(world_.particles(CellId{ began.cell }, SpeciesId{ in }), 1));
				share = std::max(share, std::min(1.0, more * step_seconds_ / grains / SHARE) * std::fabs(nuclei - began.nuclei) / more / std::sqrt(6.0 * guide_limits_.rate));
			}
			if (share > changed_.share) {
				changed_ = Change{ share, began.cell, in };
			}
		}
	}
	const auto read = [&](CellId cell) {
		if (cell.index >= 0 && static_cast<size_t>(cell.index) < cells) {
			read_condensed[static_cast<size_t>(cell.index)] = 1;
		}
	};
	for (const Crossed &x : crossed_) {
		read(x.from);
		read(x.to);
	}
	for (const Slid &x : slid_) {
		read(x.a);
		read(x.b);
	}
	for (const Pumped &x : pumped_) {
		read(x.from);
		read(x.to);
	}
	// (Stage 425) a wall's face reads the condensate on its wall; (Stage 441) of its gas, only the vapour's fraction (the
	// gas's own measure, below): the gas's cell's condensed matter (a flask's solution under its air) none
	for (const Deposited &x : deposited_) {
		read(world_.edges()[static_cast<size_t>(x.edge.index)].a);
	}
	for (size_t e = 0; e < edges.size() && (e + 1) * PROCESSES <= flows_.grams.size(); ++e) {
		const auto a = static_cast<size_t>(edges[e].a.index), b = static_cast<size_t>(edges[e].b.index);
		if (a >= cells || b >= cells) {
			continue;
		}
		for (size_t p = 0; p < PROCESSES; ++p) {
			const double grams = flows_.grams[e * PROCESSES + p];
			if (grams == 0.0) {
				continue;
			}
			const auto process = static_cast<Process>(p);
			if (process == Process::Settle || (process == Process::Column && guide_group_[a] >= 0 && guide_group_[a] == guide_group_[b])) {
				continue; // (its own settling; its vessel's layers, one to the amounts)
			}
			if ((process == Process::Drain && edges[e].drain) || process == Process::Overflow) {
				read_condensed[grams > 0.0 ? a : b] = 1; // the giver: its level set the rate
				took[grams > 0.0 ? b : a] = 1;
			} else if (process != Process::Exchange) { // (an exchange at a mouth is of gases)
				read_condensed[a] = read_condensed[b] = 1;
			}
		}
	}
	const auto apart = [&](size_t c) { return (took[c] != 0 || by_rate[c] != 0) && read_condensed[c] == 0; };
	const size_t species = static_cast<size_t>(table.species_count());
	// (Stage 166) A gas, by who reads it. The share of itself is there for a rate that reads the gas as the step
	// began. Two kinds of vessel have a gas no rate reads so:
	//   - A vessel open to its parent is made up to its free volume at the parent's pressure as every step ends
	//     (fill()): how much gas it holds is its volume's, no state of its own. Its state is what its gas is made of,
	//     and that is what its mouth's exchange reads: so there each gas's fraction of the gas may change by SHARE of
	//     itself, not its amount. The air a draining pipette takes in, and the steam that keeps that air wet, changed
	//     no fraction, and held it to a fiftieth of its headspace a step. What changes a fraction is held as it was:
	//     a liquid taking a gas as the mouth brings it (water the room's carbon dioxide), steam driving out air.
	//   - A vessel no mouth exchanges gas with (sealed, or held by a plunger or a skin) is read through its pressure
	//     alone, by the closure and a pump: there a gas may change by SHARE of all the gas its cell holds, a tube's
	//     cells as one, and of itself only by what the cell's own reactions made or took of it. (The room's own air,
	//     which every mouth reads, is no such vessel.)
	// Of itself, in full, wherever a rated reaction with a gas among its species had a rate in the cell (its affinity
	// and its orders read that gas).
	const bool gas_of_whole = guide_limits_.gas_of_whole;
	// before, after; (Stage 525) each group's species as bits: its sums are nought but at those, and put back so after
	const size_t words = (species + 63) / 64;
	if (guide_sums_.size() != tops.size() * species * 2) {
		guide_sums_.assign(tops.size() * species * 2, 0);
	}
	guide_group_species_.assign(tops.size() * words, 0);
	std::vector<char> group_took(tops.size(), 0), group_read(tops.size(), 0), group_rated_gas(tops.size(), 0), group_by_rate(tops.size(), 0);
	std::vector<char> group_changed(tops.size(), 0);
	// (Stage 538) the soot a flame laid in a wall's cell this step: it comes at the flame's rate, and no rate or balance reads
	// how much lies there, so it is no change the guide holds; a cell that changed by it alone is measured as one that took
	// only heat (held to it, a wall over a yellow flame warmed at a fourth of the step)
	const auto soot = [&](size_t c, size_t s) {
		return std::any_of(sooted_.begin(), sooted_.end(), [&](const std::pair<CellId, SpeciesId> &x) { return static_cast<size_t>(x.first.index) == c && static_cast<size_t>(x.second.index) == s; });
	};
	const auto counted = [&](size_t c, size_t s) { return !soot(c, s) && !(guide_drained_[c] != 0 && table.species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Liquid); };
	// (Stage 195) whether a vapour's own liquid lies in a cell as the step ends (as it began: guide_liquid_under_)
	const auto liquid_in = [&](size_t s, const SparseCounts &now) {
		const int32_t bit = s < guide_vapour_bit_.size() ? guide_vapour_bit_[s] : -1;
		const auto l = bit >= 0 ? static_cast<size_t>(guide_vapour_liquid_[static_cast<size_t>(bit)]) : SIZE_MAX;
		return l < now.size() && now[l] > 0;
	};
	for (size_t c = 0; c < cells; ++c) {
		GuideCell &g = guide_cells_[c];
		const CellId id{ static_cast<int32_t>(c) };
		const int32_t group = guide_group_[c];
		const bool same = world_.revision(id) == g.revision;
		// (Stage 168) the species it held as the step began or holds now, in order: every other is nought in both, and
		// adds nothing to a sum, changed by nothing
		// (Stage 174) a cell its matter only passes through (the air of a pour) is measured by nothing: what it holds
		// as a step ends is those steps' flow, no state of its own (the cells it runs from and into are measured)
		const bool passing = world_.meta(id).passing;
		const bool measured = !g.reservoir && !world_.meta(id).reservoir && !passing && (group >= 0 || !same);
		if (measured && !same) {
			const std::vector<int32_t> &holds = present(id).species;
			guide_either_.clear();
			std::set_union(g.present.begin(), g.present.end(), holds.begin(), holds.end(), std::back_inserter(guide_either_));
		}
		const std::vector<int32_t> &either = same ? g.present : guide_either_;
		if (group >= 0 && !g.reservoir && !world_.meta(id).reservoir && !passing) {
			const SparseCounts &now = same ? g.amount : world_.snapshot_cell(id).amount;
			const size_t most = std::min({ now.size(), g.amount.size(), species });
			for (const int32_t sp : either) {
				const auto s = static_cast<size_t>(sp);
				if (s < most && counted(c, s)) {
					set_bit(&guide_group_species_[static_cast<size_t>(group) * words], s);
					guide_sums_[(static_cast<size_t>(group) * species + s) * 2] += g.amount[s];
					guide_sums_[(static_cast<size_t>(group) * species + s) * 2 + 1] += now[s];
				}
			}
			group_changed[static_cast<size_t>(group)] = group_changed[static_cast<size_t>(group)] != 0 || !same;
			group_took[static_cast<size_t>(group)] = group_took[static_cast<size_t>(group)] != 0 || took[c] != 0;
			group_by_rate[static_cast<size_t>(group)] = group_by_rate[static_cast<size_t>(group)] != 0 || by_rate[c] != 0; // (Stage 175: its rates are measured)
			group_read[static_cast<size_t>(group)] = group_read[static_cast<size_t>(group)] != 0 || read_condensed[c] != 0;
			group_rated_gas[static_cast<size_t>(group)] = group_rated_gas[static_cast<size_t>(group)] != 0 || (c < guide_rated_gas_.size() && guide_rated_gas_[c] != 0 && by_rate[c] == 0);
			// (or its own reactions made or took a gas: the group's gases then of themselves, as a rated one's)
			if (gas_of_whole && group_rated_gas[static_cast<size_t>(group)] == 0 && !same && flowed_[c] != 0 && c < flows_.extent.size()) {
				const SparseCounts &went = flows_.extent[c];
				for (size_t r = went.first(); r < went.size() && group_rated_gas[static_cast<size_t>(group)] == 0; r = went.after(r)) {
					if (r < reactions_.size() && by_rate[c] != 0) { // (Stage 175: a measured rate's is read there)
						continue;
					}
					const Reaction &reaction = r < reactions_.size() ? reactions_[r] : equilibria_[r - reactions_.size()];
					for (const Term &term : reaction.terms()) {
						if (table.species(term.species).phase == Phase::Gas) {
							group_rated_gas[static_cast<size_t>(group)] = 1;
						}
					}
				}
			}
		}
		if (g.reservoir || world_.meta(id).reservoir || passing || same) {
			continue;
		}
		const auto note = [&](double share, int32_t sp) {
			if (share > changed_.share) {
				changed_ = Change{ share, static_cast<int32_t>(c), sp };
			}
		};
		// (Stage 515) a gas burned as its mouth brings it, by how near a step comes to filling the cell with it, whether or
		// not the cell then holds more than it did (at a steady burning it holds the same)
		for (const MouthBurned &b : guide_burned_) {
			if (b.cell == static_cast<int32_t>(c)) {
				note(b.filled, b.species);
			}
		}
		const Thermal &t = kept_thermal(id);
		// its temperature only where its matter changed: heat alone is the network's, solved over the step (§5)
		const SparseCounts &now = world_.snapshot_cell(id).amount;
		bool matter_changed = now.size() != g.amount.size();
		for (size_t k = 0; k < either.size() && !matter_changed; ++k) {
			const auto s = static_cast<size_t>(either[k]);
			matter_changed = now[s] != g.amount[s] && !soot(c, s);
		}
		// (Stage 441) a wall's ring with a face to a gas: what crosses its face is a vapour taken or given at its own
		// temperature, its heat the change of phase's, which the hidden heat below measures; its temperature the
		// network's, as a cell's that only conducts
		const bool face = c < faces_.size() && faces_[c] != 0;
		if (t.defined && g.kelvin > 0.0 && matter_changed && tubed[c] == 0 && !face) {
			// (Stage 497) what a temperature's change does to a rate or a balance goes as that of 1 / T (Arrhenius, van 't
			// Hoff): above GUIDE_KELVIN_AT the limit is what makes the change of 1 / T that KELVIN makes there
			const double above = std::max(1.0, std::min(t.temperature, g.kelvin) / GUIDE_KELVIN_AT);
			note(std::fabs(t.temperature - g.kelvin) / (KELVIN * above * above), -1);
		}
		const bool soot_alone = !matter_changed && std::any_of(sooted_.begin(), sooted_.end(), [&](const std::pair<CellId, SpeciesId> &x) { return x.first == id; });
		if (g.capacity > 0.0 && t.defined && g.kelvin > 0.0 && tubed[c] == 0 && !soot_alone) {
			// The heat the cell's own changes took or gave in the step, which no conduction saw: a phase change's, a
			// reaction's. (Stage 161) By what changed in it: each reaction's extent in the step (the rated ones', the
			// settling's, a solve's told as extents) times its enthalpy at the cell's temperature. It was what the heat
			// conducted in and the work done would have made of the temperature against what it became, and the rest
			// taken for hidden: but in a cell that takes matter the rest is the stream's own heat and the cell's new
			// capacity, no phase change at all, and a flask under a pipette was held to a hundredth of a second by it.
			double taken = 0.0; // J, by the cell's transforms (> 0: they took heat)
			if (flowed_[c] != 0 && c < flows_.extent.size()) {
				const SparseCounts &went = flows_.extent[c];
				for (size_t r = went.first(); r < went.size(); r = went.after(r)) {
					const int64_t extent = went[r];
					const Reaction &reaction = r < reactions_.size() ? reactions_[r] : equilibria_[r - reactions_.size()];
					double enthalpy = 0.0; // J/mol of extent
					for (const Term &term : reaction.terms()) {
						const SpeciesDef &def = table.species(term.species);
						enthalpy += static_cast<double>(term.nu) * (def.hf + def.cp * (g.kelvin - T0));
					}
					taken += enthalpy * static_cast<double>(extent) * MOL_PER_QUANTUM;
				}
			}
			// against the difference that drives its heat (a share of it): the heat misjudged over the step is about
			// what was hidden over twice that difference
			const double drive = guide_conductance_[c] > 0.0 ? std::fabs(guide_heat_[c]) / (guide_conductance_[c] * step_seconds_) : 0.0;
			// (Stage 132) or what a few joules make of its temperature, however small it is
			const double least = std::max({ HIDDEN, guide_limits_.hidden_share * drive, guide_limits_.hidden_joules / g.capacity });
			// (Stage 178) The heat solve took the cell to hide the share of its heat it hid in the last step (hides_):
			// what it misjudged is the hidden heat that share did not foretell. And a cell so held is warmed, in the
			// solve's own account, by its links' conductance times the step over its capacity of the difference driving
			// it: past `pinned` of it the solve's bound (no cell past its network's extremes, by the cell's own state)
			// would cut the heat a phase change takes.
			const double foretold = c < hides_.size() ? hides_[c] : 0.0;
			// (Stage 441) with what the walls' dew drew from a gas its liquid holds (walls_drew) accounted for, or without, as
			// leaves the less: the liquid evaporated it, or it came in with the gas. A jar's air whose steam comes from the
			// beaker under it takes the walls' share from what comes in, and no liquid of its cell evaporates for them:
			// taken off whole, it was a heat of its own, and held the jar's steps
			// (Stage 615) less what the solve took as a source over the step (conduct_heat): no heat hidden from it
			const double unforetold = taken + (c < sourced_.size() ? sourced_[c] : 0.0) - foretold * guide_heat_[c];
			note(std::min(std::fabs(unforetold), std::fabs(unforetold - walls_drew[c])) / g.capacity / least, -2);
			// (in kelvin, as the hidden heat is counted: the foretold part of the step's heat over the cell's capacity,
			// against `pinned` of the drive, and the hidden heat's own floors under it: a vessel of water at rest, the
			// room's heat paying for its evaporation milliwatt for milliwatt, is foretold whole and held by nothing)
			if (foretold > 0.0 && guide_limits_.pinned > 0.0) {
				// (Stage 471) It grows with the step: where it would pass 1 at the lab's least step (STEP_TICKS / 4) no
				// step it allows is there to take, and it holds none. The jar over bell_jar's boiling beaker, its gas
				// 0.23 J/K, took the steam's condensing at 31 W, 0.13 J a step of 1/240 s against 0.1 J: held at the
				// least for fifteen seconds, its readings within a resolution of themselves without it
				// (docs/TDD_471_PINNED_AT_THE_LEAST.md)
				const double pinned_share = foretold * std::fabs(guide_heat_[c]) / g.capacity / std::max({ HIDDEN, guide_limits_.pinned * drive, guide_limits_.hidden_joules / g.capacity });
				const double least_step = static_cast<double>(STEP_TICKS) / 4.0 / TICKS_PER_SECOND;
				if (pinned_share * least_step <= step_seconds_) {
					note(pinned_share, -3);
				}
			}
		}
		const size_t n = std::min(now.size(), g.amount.size());
		if (group < 0) {
			int64_t total = 0;
			for (const int32_t sp : either) {
				const auto s = static_cast<size_t>(sp);
				if (s < n) {
					total += std::max<int64_t>(now[s], g.amount[s]);
				}
			}
			const double floor = std::max(GUIDE_FLOOR * static_cast<double>(total), static_cast<double>(GUIDE_QUANTA));
			double solution = 0.0, matter = 0.0; // (Stage 773) its solution, the more of before and after, against `trace` of the cell's matter, its walls none
			for (const int32_t sp : either) {
				const auto s = static_cast<size_t>(sp);
				const double more = s < n ? static_cast<double>(std::max<int64_t>(now[s], g.amount[s])) : 0.0;
				solution += liquid_kind(s) ? more : 0.0;
				matter += walled(s) ? 0.0 : more;
			}
			const bool trace_solution = solution > 0.0 && solution < guide_limits_.trace * matter;
			// (Stage 166) its gas as a whole, the more of before and after (0: each gas of itself)
			int64_t gas_was = 0, gas_is = 0;
			const CellMeta &meta = world_.meta(id);
			// (a vessel open to its parent: made up to its free volume as every step ends; one no mouth exchanges with)
			const bool made_up_open = meta.rigid && !meta.sealed && c < parent_.size() && parent_[c] >= 0, closed = guide_mouthed_[c] == 0;
			// (Stage 175: where its rates' drivers are measured, they are what reads its gases of the rated reactions)
			if (gas_of_whole && (made_up_open || closed) && !(c < guide_rated_gas_.size() && guide_rated_gas_[c] != 0 && by_rate[c] == 0)) {
				for (const int32_t gas : either) {
					if (static_cast<size_t>(gas) < n && bit_at(guide_gas_words_.data(), static_cast<size_t>(gas))) {
						gas_was += g.amount[static_cast<size_t>(gas)];
						gas_is += now[static_cast<size_t>(gas)];
					}
				}
			}
			const int64_t whole_gas = std::max(gas_was, gas_is);
			const bool open_made_up = whole_gas > 0 && made_up_open;
			// (Stage 998) a vapour of a liquid in the cell itself, most of its gas (a boil): its fraction is its saturation's at
			// the cell's temperature, set again by the cell's equilibria every step, and so are the other gases', its complement
			bool pinned = false;
			for (const int32_t gas : either) {
				const auto v = static_cast<size_t>(gas);
				pinned = pinned || (v < n && v < guide_vapour_bit_.size() && guide_vapour_bit_[v] >= 0 && 2 * now[v] >= gas_is && gas_is > 0 && liquid_in(v, now));
			}
			// (Stage 342) its gas, the more of before and after, whatever its mouth: what a gas's trace is a part of
			int64_t cell_gas = whole_gas;
			if (cell_gas == 0) {
				int64_t was = 0, is = 0;
				for (const int32_t gas : either) {
					if (static_cast<size_t>(gas) < n && bit_at(guide_gas_words_.data(), static_cast<size_t>(gas))) {
						was += g.amount[static_cast<size_t>(gas)];
						is += now[static_cast<size_t>(gas)];
					}
				}
				cell_gas = std::max(was, is);
			}
			// What the cell's own reactions made or took of each gas in the step (its settling's, a solve's, the rated
			// ones': quanta, each way counted): that much of a gas's change keeps the share of the gas itself. A liquid
			// that takes a gas as its mouth brings it (water the room's carbon dioxide) drains the difference the mouth's
			// exchange reads, within the step.
			if (whole_gas > 0 && !open_made_up && flowed_[c] != 0 && c < flows_.extent.size()) {
				const SparseCounts &went = flows_.extent[c];
				for (size_t r = went.first(); r < went.size(); r = went.after(r)) {
					const int64_t extent = went[r];
					if (r < reactions_.size() && by_rate[c] != 0) {
						continue; // (Stage 175: a rated reaction whose driver is measured: its gas is read there)
					}
					const Reaction &reaction = r < reactions_.size() ? reactions_[r] : equilibria_[r - reactions_.size()];
					for (const Term &term : reaction.terms()) {
						const auto at = static_cast<size_t>(term.species.index);
						if (table.species(term.species).phase == Phase::Gas && at < species) {
							if (guide_made_.size() < species) {
								guide_made_.assign(species, 0.0);
							}
							guide_made_[at] += std::fabs(static_cast<double>(term.nu) * static_cast<double>(extent));
							guide_made_any_ = true;
						}
					}
				}
			}
			// (Stage 161) a fiftieth of an amount; a half of what is condensed in a cell that took it from an outlet (above)
			// (Stage 441) and a wall's ring with a face to a gas: what lies on it comes and goes by its face's rate, whose
			// drivers (the gas's fraction, the wall's temperature) are held; the glass's own matter, not the dew, made its
			// trace, and a hot dish's steamed walls held it to a tenth of a milligram a step
			const bool loose = apart(c) || face;
			// (Stage 175) of a cell that took nothing from an outlet, loose by its rates' measure alone: `measured`
			const double loosely = took[c] != 0 ? guide_limits_.apart : guide_limits_.measured;
			for (const int32_t sp : either) {
				const auto s = static_cast<size_t>(sp);
				const auto here = [&](size_t other) { return now[other] > 0; };
				if (alone(s, here) && here(static_cast<size_t>(guide_follows_[s]))) {
					continue; // (Stage 830) it follows its gas, here beside it, and nothing else here could take or make it
				}
				if (s < n && now[s] != g.amount[s] && counted(c, s)) {
					const bool is_gas = table.species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Gas;
					const double gas_limit = is_gas ? gas_share(c, s, liquid_in(s, now)) : SHARE;
					const double limit = is_gas ? gas_limit : loose ? loosely : dissolved_gas(s, here) ? std::min(SHARE, guide_limits_.dissolved_gas) : SHARE;
					const double d = std::fabs(static_cast<double>(now[s] - g.amount[s]));
					if (is_gas && burned_here(static_cast<int32_t>(c), sp)) {
						continue; // (Stage 515: burned as its mouth brought it: noted above by what crossed)
					}
					// (Stage 515) a vapour over a liquid an outlet runs in, and no rate reads, follows it
					const double gas_trace = is_gas && took[c] != 0 && loose && liquid_in(s, now) ? guide_limits_.trace : GUIDE_GAS_TRACE;
					if (is_gas && whole_gas > 0) {
						// (Stage 342) a trace of the gas by the gas's measure (GUIDE_GAS_TRACE)
						const double own = gas_limit * std::max({ floor, gas_trace * static_cast<double>(whole_gas), static_cast<double>(std::max<int64_t>(now[s], g.amount[s])) });
						if (open_made_up) {
							// its fraction of the gas, of itself (the floor as a fraction of the gas; gas where there was
							// none, or none where there was: no fraction changed)
							if (static_cast<double>(gas_was) >= floor && static_cast<double>(gas_is) >= floor) {
								const double was = static_cast<double>(g.amount[s]) / static_cast<double>(gas_was), is = static_cast<double>(now[s]) / static_cast<double>(gas_is);
								// (Stage 998) beside a vapour over its own liquid, most of the gas, a gas that is no such vapour is pushed out (or let
								// in) as the liquid's temperature sets the vapour's share: held by the gas's measure, its fraction's
								// change a share of the whole gas, not of itself (the guide's kelvin holds the temperature that sets
								// it); of itself, the air a boil sweeps out took some 150 steps to its trace however fast it went
								const bool beside = pinned && gas_limit == guide_limits_.gas && !liquid_in(s, now);
								const double of = beside ? 1.0 : std::max({ was, is, floor / static_cast<double>(whole_gas), gas_trace });
								note(std::fabs(is - was) / (gas_limit * of), static_cast<int32_t>(s));
							}
						} else {
							// of itself, what its cell's reactions made of the change; the change as a part of the whole
							const double made = guide_made_any_ && s < guide_made_.size() ? std::min(d, guide_made_[s]) : 0.0;
							note(made / own, static_cast<int32_t>(s));
							note(d / (gas_limit * std::max(floor, static_cast<double>(whole_gas))), static_cast<int32_t>(s));
						}
						continue;
					}
					// (Stage 256) a liquid's trace by the cell's measure: `trace` of its matter; (Stage 342) a gas's by its gas's
					// (Stage 441: a wall's ring's condensate, frost as dew, by its trace: what grows on the glass from nothing)
					const double least = is_gas ? std::max(floor, gas_trace * static_cast<double>(cell_gas))
												: face ? std::max(floor, guide_limits_.trace * static_cast<double>(total))
													   : trace_floor(s, floor, total, static_cast<int32_t>(c), now[s] < g.amount[s], [&] { return wetted(CellId{ static_cast<int32_t>(c) }, now); },
															   [&](size_t sp) { return sp < now.size() && static_cast<double>(now[sp]) > floor; }, trace_solution);
					note(d / (limit * std::max(least, static_cast<double>(std::max<int64_t>(now[s], g.amount[s])))), static_cast<int32_t>(s));
				}
			}
			if (guide_made_any_) {
				std::fill(guide_made_.begin(), guide_made_.end(), 0.0);
				guide_made_any_ = false;
			}
		}
		// as it ends, the next step's start: measured again only where a command changes it
		g.revision = world_.revision(id);
		g.kelvin = t.defined ? t.temperature : 0.0;
		g.capacity = t.defined ? t.heat_capacity : 0.0;
		// (Stage 168) its amounts as the next step's start: those it held or holds (every other is nought in both)
		if (now.size() == g.amount.size()) {
			for (const int32_t sp : either) {
				g.amount[static_cast<size_t>(sp)] = now[static_cast<size_t>(sp)];
			}
		} else {
			g.amount = now;
		}
		g.present = present(id).species;
	}
	// each vessel of layers as a whole
	for (size_t group = 0; group < tops.size(); ++group) {
		int64_t *sums = guide_sums_.data() + group * species * 2;
		const uint64_t *of_group = guide_group_species_.data() + group * words;
		const auto cleared = [&] {
			for (size_t s = next_bit(of_group, species, 0); s < species; s = next_bit(of_group, species, s + 1)) {
				sums[s * 2] = sums[s * 2 + 1] = 0;
			}
		};
		if (group_changed[group] == 0) {
			cleared();
			continue;
		}
		const bool loose = (group_took[group] != 0 || group_by_rate[group] != 0) && group_read[group] == 0; // (Stage 161; Stage 175)
		const double loosely = group_took[group] != 0 ? guide_limits_.apart : guide_limits_.measured;
		int64_t total = 0;
		for (size_t s = next_bit(of_group, species, 0); s < species; s = next_bit(of_group, species, s + 1)) {
			total += std::max(sums[s * 2], sums[s * 2 + 1]);
		}
		const double floor = std::max(GUIDE_FLOOR * static_cast<double>(total), static_cast<double>(GUIDE_QUANTA));
		double solution = 0.0, matter = 0.0; // (Stage 773) its solution against `trace` of the group's matter, its walls none, as a cell's
		for (size_t s = next_bit(of_group, species, 0); s < species; s = next_bit(of_group, species, s + 1)) {
			const double more = static_cast<double>(std::max(sums[s * 2], sums[s * 2 + 1]));
			solution += liquid_kind(s) ? more : 0.0;
			matter += walled(s) ? 0.0 : more;
		}
		const bool trace_solution = solution > 0.0 && solution < guide_limits_.trace * matter;
		// (Stage 166) the group's gas as a whole (a tube's cells; a column's layers hold none)
		int64_t gas_was = 0, gas_is = 0;
		if (gas_of_whole && group_rated_gas[group] == 0) {
			for (size_t s = next_bit(of_group, species, 0); s < species; s = next_bit(of_group, species, s + 1)) {
				gas_was += bit_at(guide_gas_words_.data(), s) ? sums[s * 2] : 0;
				gas_is += bit_at(guide_gas_words_.data(), s) ? sums[s * 2 + 1] : 0;
			}
		}
		const int64_t whole_gas = std::max(gas_was, gas_is);
		const auto wet = [&] { // (Stage 1205) the group
			for (size_t k = next_bit(of_group, species, 0); k < species; k = next_bit(of_group, species, k + 1)) {
				if (sums[k * 2 + 1] > 0 && table.species(SpeciesId{ static_cast<int32_t>(k) }).phase == Phase::Liquid) {
					return true;
				}
			}
			return false;
		};
		for (size_t s = next_bit(of_group, species, 0); s < species; s = next_bit(of_group, species, s + 1)) {
			const int64_t was = sums[s * 2], is = sums[s * 2 + 1];
			if (was != is) {
				const bool is_gas = table.species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Gas;
				const int32_t bit = s < guide_vapour_bit_.size() ? guide_vapour_bit_[s] : -1;
				const auto l = bit >= 0 ? static_cast<size_t>(guide_vapour_liquid_[static_cast<size_t>(bit)]) : SIZE_MAX;
				const bool liquid_here = l < species && (sums[l * 2] > 0 || sums[l * 2 + 1] > 0);
				const auto here = [&](size_t other) { return sums[other * 2 + 1] > 0; };
				const double limit = is_gas ? gas_share(static_cast<size_t>(tops[group]), s, liquid_here) : loose ? loosely : dissolved_gas(s, here) ? std::min(SHARE, guide_limits_.dissolved_gas) : SHARE;
				const int64_t of = is_gas ? std::max(whole_gas, std::max(was, is)) : std::max(was, is);
				const double share = std::fabs(static_cast<double>(is - was)) / (limit * std::max(is_gas ? floor : trace_floor(s, floor, total, static_cast<int32_t>(tops[group]), is < was, wet, [&](size_t sp) { return sp < species && static_cast<double>(std::max(sums[sp * 2], sums[sp * 2 + 1])) > floor; }, trace_solution), static_cast<double>(of)));
				if (share > changed_.share) {
					changed_ = Change{ share, tops[group], static_cast<int32_t>(s) };
				}
			}
		}
		cleared();
	}
}

void Simulation::restore_remainders(std::vector<double> heat, std::vector<double> reaction, std::vector<double> nucleation, std::vector<double> work) {
	react_idle_.clear(); // (Stage 168: its cells' remainders are what is restored)
	remained_known_ = false;
	work_remainder_ = std::move(work);
	heat_remainder_ = std::move(heat);
	reaction_remainder_ = std::move(reaction);
	nucleation_remainder_ = std::move(nucleation);
}

int64_t Simulation::carry_over(uint64_t key, double quanta) {
	double &rest = carried_[key];
	if ((rest > 0.0 && quanta < 0.0) || (rest < 0.0 && quanta > 0.0) || quanta == 0.0 || !std::isfinite(quanta)) {
		rest = 0.0;
	}
	const double total = std::isfinite(quanta) ? quanta + rest : 0.0;
	constexpr double MOST = 9.0e18;
	const auto whole = static_cast<int64_t>(std::clamp(total, -MOST, MOST)); // toward nought
	rest = total > -MOST && total < MOST ? total - static_cast<double>(whole) : 0.0;
	carrying_.push_back(key);
	return whole;
}

// (Stage 116) what no flow of this step carried is no longer carried
void Simulation::drop_carried() {
	std::sort(carrying_.begin(), carrying_.end());
	for (auto it = carried_.begin(); it != carried_.end();) {
		if (!std::binary_search(carrying_.begin(), carrying_.end(), it->first) || it->second == 0.0) {
			it = carried_.erase(it);
		} else {
			++it;
		}
	}
	carrying_.clear();
}

// (GAME_SPEC §4.7, Stage 266) The step's parts, in their order, each from the state the last one left: the process each
// books its flows under (StepFlows' row), the part its ledger's entries name and whose mask holds it off (CellMeta::off,
// Edge::off), and where its cost is told (Cost). A part's own body may book some of what it moves under another row (the
// closure's plungers under Work, its tubes under Column): its entries still name the part
struct StepPart {
	Process part; // its entries' (LedgerEntry::process) and its mask's
	Process books; // StepFlows' row its primitives book under, as it begins
	void (Simulation::*run)();
	Cost cost;
};
void Simulation::react_first() { react(false); }
void Simulation::react_again() { // (Stage 178: what stood at its balance before the heat)
	if (guide_limits_.pinned > 0.0) {
		react(true);
	}
}

// (Stage 149) The step's processes, in their order: the one body of step() and advance(), between the step's start and
// its close. Each part's cost is told where a clock is set (Cost).
void Simulation::run_processes() {
	static constexpr StepPart STEP_PARTS[] = { // (inside: its parts are the simulation's own)
		// (Stage 79) an open vessel's plunger first: every other process this step at its volume. (Stage 89) A sealed one's
		// moves with its pressure, in settling (the closure). (Stage 88: a sealed vessel at its one pressure: as it was
		// built, or as a command left it)
		{ Process::Work, Process::Work, &Simulation::size_vessels, Cost::Size },
		{ Process::Work, Process::Work, &Simulation::move_open_pistons, Cost::Pistons },
		{ Process::Reaction, Process::Reaction, &Simulation::react_first, Cost::React },
		{ Process::Circuit, Process::Reaction, &Simulation::conduct, Cost::Circuit }, // (Stage 110) each circuit's current
		{ Process::Exchange, Process::Exchange, &Simulation::feed_flames, Cost::React }, // (Stage 514) its heat the solve's that follows
		{ Process::Exchange, Process::Exchange, &Simulation::burn_soot, Cost::React }, // (Stage 538) and what burns off the walls: its heat too
		{ Process::Heat, Process::Heat, &Simulation::conduct_heat, Cost::Heat },
		{ Process::Reaction, Process::Reaction, &Simulation::react_again, Cost::React },
		{ Process::Work, Process::Work, &Simulation::do_work, Cost::Work },
		{ Process::Work, Process::Work, &Simulation::pump_gases, Cost::Pump }, // (Stage 101)
		{ Process::Drain, Process::Drain, &Simulation::drain_liquids, Cost::Drain },
		{ Process::Exchange, Process::Exchange, &Simulation::exchange_gases, Cost::Exchange },
		{ Process::Column, Process::Column, &Simulation::stratify, Cost::Stratify },
		{ Process::Column, Process::Column, &Simulation::tend_tubes, Cost::Tubes }, // (Stage 95)
		{ Process::Column, Process::Column, &Simulation::cross_tubes, Cost::Ports }, // (Stage 110)
		{ Process::Overflow, Process::Overflow, &Simulation::run_off, Cost::Overflow }, // (Stage 441: a wall's drops past its hold)
		{ Process::Settle, Process::Settle, &Simulation::weigh_heads, Cost::Equilibria }, // (Stage 428: the heads the settling stands at)
		{ Process::Settle, Process::Settle, &Simulation::settle, Cost::Equilibria }, // (the closure's cost apart, within)
		{ Process::Overflow, Process::Overflow, &Simulation::overflow, Cost::Overflow },
		{ Process::Reaction, Process::Reaction, &Simulation::close_rates, Cost::React }, // (Stage 175)
		{ Process::Exchange, Process::Exchange, &Simulation::settle_layers, Cost::Exchange }, // (Stage 753: last, over the whole step)
	};
	cost_lap(Cost::Begin);
	if (world_.thermal()) {
		for (const StepPart &part : STEP_PARTS) {
			process_ = part.books;
			world_.own(part.part);
			(this->*part.run)();
			cost_lap(part.cost);
		}
		world_.own(Process::None);
		process_ = Process::Reaction;
	}
	drop_carried(); // (Stage 116)
	if (guiding_) {
		cost_lap(Cost::Close);
		guide_after(); // (Stage 117)
		cost_lap(Cost::Guide);
	}
}

void Simulation::advance() {
	cost_begin();
	begin_step();
	run_processes();
	world_.skip_step();
	world_.add_ticks(step_ticks_); // (Stage 115)
	close_joined(); // (Stage 112)
	traced_ = false;
	in_step_ = false;
	cost_lap(Cost::Close);
}

std::vector<int64_t> StepFlows::extents() const {
	std::vector<int64_t> all(extent.size() * reactions, 0);
	for (size_t c = 0; c < extent.size(); ++c) {
		extent[c].each([&](size_t r, int64_t n) { all[c * reactions + r] = n; });
	}
	return all;
}

bool StepFlows::take_extents(const std::vector<int64_t> &all) {
	extent.assign(reactions > 0 ? all.size() / reactions : 0, SparseCounts(reactions));
	for (size_t k = 0; k < extent.size() * reactions; ++k) {
		if (all[k] != 0) {
			extent[k / reactions][k % reactions] = all[k];
		}
	}
	return extent.size() * reactions == all.size();
}

void Simulation::restore_flows(StepFlows flows) {
	const size_t edges = world_.edges().size() * PROCESSES, cells = static_cast<size_t>(world_.cell_count());
	const size_t reactions = reactions_.size() + equilibria_.size();
	// (as the step left them: a command since may have added an edge or a cell, which no flow of that step crossed)
	if (flows.reactions != reactions || flows.energy.size() > edges || flows.grams.size() != flows.energy.size() || flows.energy.size() % PROCESSES != 0 ||
			flows.extent.size() > cells || std::any_of(flows.extent.begin(), flows.extent.end(), [&](const SparseCounts &went) { return went.size() != reactions; })) {
		flows_ = StepFlows{};
		return;
	}
	flows_ = std::move(flows);
}

StepTrace Simulation::step() {
	StepTrace trace;
	step(trace);
	return trace;
}

void Simulation::step(StepTrace &trace) {
	cost_begin();
	if (!traced_) {
		world_.rebase(); // steps were skipped: this one's trace starts here
		traced_ = true;
	}
	// (Stage 909) each front's age as the step begins (before the step adds any edge), for FP1
	trace.ages_before.clear();
	for (const Edge &e : world_.edges()) {
		trace.ages_before.push_back(e.age);
	}
	begin_step();
	run_processes();
	world_.close_step(trace);
	world_.add_ticks(step_ticks_); // (Stage 115)
	close_joined(); // (Stage 112: after the trace, whose ledger ran along what it closes)
	in_step_ = false;
	if (world_.thermal()) {
		trace.starved = starved_;
		trace.exchanged = exchanged_;
		trace.crossed = crossed_;
		trace.slid = slid_;
		trace.fell = fell_;
		trace.weighed = weighed_; // (Stage 426)
		trace.blended = blended_; // (Stage 697)
		trace.thickened = thickened_; // (Stage 909)
		trace.layered = layered_; // (Stage 1041: with what a command made between the steps)
		trace.layers_traced = true;
		trace.pumped = pumped_; // (Stage 101)
		trace.deposited = deposited_; // (Stage 425)
		trace.burned = burned_; // (Stage 514)
		trace.burnt_off = burnt_off_; // (Stage 538)
		trace.sourced = sources_; // (Stage 615)
		trace.vapour_heat = vapour_heat_; // (Stage 692)
		trace.dew = dews_;
		trace.conducted = conducted_; // (Stage 110)
		trace.seconds = step_seconds_;
		trace.ticks = world_.ticks(); // (Stage 444: the clock as it ends)
	}
	layered_.clear(); // (Stage 1041: the next trace's from here, a command's between the steps among them)
	if (checking_) {
		const Violations violations = check_all(world_.species(), trace, equilibria_, &fast_by_);
		CHEM_ASSERT(violations.empty(), violations.empty() ? "" : violations[0].c_str());
	}
	cost_lap(Cost::Close);
}

// (Stage 149) a part's name, as a host prints it
const char *cost_name(Cost part) {
	static constexpr std::array<const char *, COSTS> NAMES = { "begin", "guide", "size", "pistons", "react", "circuit", "heat", "work", "pump", "drain", "exchange", "stratify",
		"tubes", "ports", "closure", "equilibria", "overflow", "close" };
	const auto at = static_cast<size_t>(part);
	return at < NAMES.size() ? NAMES[at] : "";
}

} // namespace chem
