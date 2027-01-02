// A cell's fast equilibrium as one solve (chem/equilibrium.hpp; GAME_SPEC §8; docs/TDD_152_EQUILIBRIUM.md).
//
// The unknowns are the potentials of the components (what the cell's fast reactions conserve), pi, in units of RT.
// A species of a mixture has its amount from them: at the answer g_i = sum_j C_ji pi_j, g_i = mu_i / RT. A round is
// Newton's on that, on each component's balance, on each solid's saturation and on the enthalpy, with the slope an
// ideal mixture's (the activity coefficients as the round finds them, not their slopes):
//   d ln n_i = pi . C_i - g_i + K_i . y + theta_i tau
// y the changes of ln of the mixtures' sums (the gas, the solvent, the liquids, what is dissolved), tau the change
// of the temperature, theta_i = h_i / (R T^2). Put into the balances this leaves a small system in pi, y, each
// solid's change and tau (Gordon and McBride's reduction, with a solution beside the gas).
#include "chem/equilibrium.hpp"

#include "chem/components.hpp"
#include "chem/math.hpp"
#include "chem/thermo.hpp"

#include "equilibrium_plan.hpp"
#include "thermo_detail.hpp"

#include <algorithm>
#include <cmath>
#include <array>
#include <limits>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace chem {

namespace detail {

// a x = b by elimination, each row over its largest entry first and the largest pivot of a column taken; false
// where a column has none. The answer in b.
bool eliminate(std::vector<double> &a, std::vector<double> &b, size_t n) {
	for (size_t i = 0; i < n; ++i) {
		double most = 0.0;
		for (size_t k = 0; k < n; ++k) {
			most = std::max(most, std::fabs(a[i * n + k]));
		}
		if (!(most > 0.0)) {
			return false;
		}
		for (size_t k = 0; k < n; ++k) {
			a[i * n + k] /= most;
		}
		b[i] /= most;
	}
	for (size_t col = 0; col < n; ++col) {
		size_t pivot = col;
		for (size_t i = col + 1; i < n; ++i) {
			if (std::fabs(a[i * n + col]) > std::fabs(a[pivot * n + col])) {
				pivot = i;
			}
		}
		if (!(std::fabs(a[pivot * n + col]) > 1e-300)) {
			return false;
		}
		if (pivot != col) {
			for (size_t k = 0; k < n; ++k) {
				std::swap(a[col * n + k], a[pivot * n + k]);
			}
			std::swap(b[col], b[pivot]);
		}
		for (size_t i = col + 1; i < n; ++i) {
			const double f = a[i * n + col] / a[col * n + col];
			if (f == 0.0) {
				continue;
			}
			for (size_t k = col; k < n; ++k) {
				a[i * n + k] -= f * a[col * n + k];
			}
			b[i] -= f * b[col];
		}
	}
	for (size_t i = n; i-- > 0;) {
		double x = b[i];
		for (size_t k = i + 1; k < n; ++k) {
			x -= a[i * n + k] * b[k];
		}
		b[i] = x / a[i * n + i];
	}
	return true;
}

// The components in the basis of the species there is most of: the conserved sums (whole numbers, any basis of
// them) combined so that each of `c` species, taken in the order of their amounts, stands in one sum alone, with 1.
// A balance is then led by its own species; in the sums as they come, two that both hold the solvent are one row to
// the last digit and the round's system has no answer.
// the species in the order of their amounts, the most first (equal ones as they come)
void order_of(const std::vector<double> &amount, std::vector<size_t> &order) {
	order.resize(amount.size());
	for (size_t r = 0; r < order.size(); ++r) {
		order[r] = r;
	}
	std::stable_sort(order.begin(), order.end(), [&](size_t p, size_t q) { return amount[p] > amount[q]; });
}

std::vector<std::vector<double>> in_basis(const std::vector<std::vector<int64_t>> &conserved, const std::vector<size_t> &order, std::vector<size_t> *leads) {
	const size_t c = conserved.size(), n = c > 0 ? conserved[0].size() : 0;
	std::vector<std::vector<double>> out(c, std::vector<double>(n, 0.0));
	for (size_t j = 0; j < c; ++j) {
		for (size_t r = 0; r < n; ++r) {
			out[j][r] = static_cast<double>(conserved[j][r]);
		}
	}
	size_t taken = 0;
	for (size_t o = 0; o < n && taken < c; ++o) {
		const size_t r = order[o];
		size_t pivot = taken;
		for (size_t j = taken + 1; j < c; ++j) {
			if (std::fabs(out[j][r]) > std::fabs(out[pivot][r])) {
				pivot = j;
			}
		}
		if (!(std::fabs(out[pivot][r]) > 1e-9)) {
			continue; // (it is a combination of those taken: no sum of its own)
		}
		std::swap(out[taken], out[pivot]);
		const double lead = out[taken][r];
		for (size_t q = 0; q < n; ++q) {
			out[taken][q] /= lead;
		}
		out[taken][r] = 1.0;
		for (size_t j = 0; j < c; ++j) {
			const double f = out[j][r];
			if (j != taken && f != 0.0) {
				for (size_t q = 0; q < n; ++q) {
					out[j][q] -= f * out[taken][q];
				}
				out[j][r] = 0.0;
			}
		}
		if (leads != nullptr) {
			leads->push_back(r);
		}
		++taken;
	}
	return out;
}

} // namespace detail

using detail::eliminate;
using detail::in_basis;
using detail::order_of;

namespace {

// the most rounds a solve is given since its phases last changed (the corpus's cells that come to rest do in 37 at the
// most), and the most in a row that take less than a thousandth of their step (a cell the rounds do not lead out of: a
// liquid alone far over its boiling point; a cell that comes to rest crawls for fewer): past either there is no answer,
// and the cell is the step's own settling's. (Stage 403) A change of its phases (a solid joins or goes, a liquid or a
// gas forms, the range's bound holds or lets go) is a solve begun again from where it stands, and is given its rounds
// again, to ROUNDS_MOST in all: until then a film's second solid, joining at round 42, came to rest at the 64th or
// not, as the last bit fell (the opening of 6 mol/kg copper sulfate: its pentahydrate, or Cu(OH)2 by the step's own)
constexpr int ROUNDS = 64;
constexpr int ROUNDS_MOST = 256;
constexpr int CRAWL = 16;
// (Stage 1345) a part of the range's measure (its sums, whatever their sign) past its edge the numbers cannot tell: a
// cell let go at the edge stands at it to a part in 1e16, either side
constexpr double EDGE_NOISE = 1e-12;
// (Stage 1345) the halvings that find where a round's step meets the edge (to a part in 2^40 of the step)
constexpr int TO_EDGE = 40;
// (Stage 1532) the part of a solid a round leaves that is only its numbers' rounding: a few units in the last place
constexpr double SPENT = 1e-15;
// (Stage 1532) the share of a quantum under which an answer's amount is of a species that is not there
constexpr double TRACE_QUANTA = 1e-3;
// (Stage 562) a round that would take every liquid there by more than this many powers of e is taking the liquid away: the
// cell is tried without it. The rounds alone never come to that: an amount known by its logarithm is never nought
constexpr double GOING = 5.0;
constexpr double SEED = 1e-9; // quanta: what a species that could be there and is not starts at
constexpr double MAJOR = 1e-8; // a share of the reacting matter over which a species is no trace
// quanta: a full round that moves no species by this is rest. What is left of the series is then a few hundredths of
// a quantum: less than the whole numbers the answer is made into can tell
constexpr double REST = 0.1;
// quanta: a species of fewer is small: a quantum of it is a difference (two are more than a millionth of it)
constexpr int64_t SMALL = 2000000;
enum Sum : size_t { GAS = 0, SOLVENT = 1, LIQUID = 2, DISSOLVED = 3, SUMS = 4 };
// (Stage 532) the liquids' second stratum's sum and those after it, behind the four: LIQUID is the first's
constexpr size_t SUMS_MOST = SUMS + LIQUID_KINDS - 1;
// (Stage 1393) a secant of a species' own activity coefficient is read across a move of its logarithm of at least this
// share of the logarithms' size: the square root of the doubles' epsilon, a finite difference's least step
constexpr double SECANT_LEAST = 1.4901161193847656e-08;
// (Stage 1577) A secant is read across a temperature that moved by under this share of itself. Over a change dT the
// log activity moves by about (h_excess / RT)(dT / T) with h_excess / RT of order one to ten in a strong film, so at
// a thousandth the temperature's share is of the order of 1e-3 to 1e-2, small beside the change of ln n the slope is
// read over. Chosen from that; seen on puzzle 40's failing film (swings of 0.1 to 0.5 of itself): 1e-4 and 1e-3 pass,
// 1e-2 fails (its rounds' smaller swings still read a slope off the temperature's)
constexpr double SAME_KELVIN = 1e-3;
constexpr size_t stratum_sum(size_t p) { return p == 0 ? static_cast<size_t>(LIQUID) : SUMS + p - 1; }

// The conserved sums in a basis in which they are of whole numbers: in_basis's (the species there is most of), and
// where a species stands in a sum with a fraction (the sum's own species holds two of it: a dimer leading its
// monomer's sum), that species leads the sum in its place, until none does. false where some fraction is left.
bool whole_basis(const std::vector<std::vector<int64_t>> &conserved, const std::vector<double> &amount, std::vector<std::vector<int64_t>> &out, std::vector<size_t> &leads) {
	leads.clear();
	std::vector<size_t> order;
	order_of(amount, order);
	std::vector<std::vector<double>> cm = in_basis(conserved, order, &leads);
	const size_t c = cm.size(), n = c > 0 ? cm[0].size() : 0;
	if (leads.size() != c) {
		return false;
	}
	const auto fraction = [](double x) { return std::fabs(x - std::round(x)) > 1e-9; };
	for (size_t tries = 0; tries < 4 * c + 4; ++tries) {
		size_t row = c, column = n;
		for (size_t j = 0; j < c && row == c; ++j) {
			for (size_t r = 0; r < n; ++r) {
				if (fraction(cm[j][r])) {
					row = j;
					column = r;
					break;
				}
			}
		}
		if (row == c) {
			break;
		}
		const double lead = cm[row][column];
		for (size_t q = 0; q < n; ++q) {
			cm[row][q] /= lead;
		}
		cm[row][column] = 1.0;
		for (size_t j = 0; j < c; ++j) {
			const double f = cm[j][column];
			if (j != row && f != 0.0) {
				for (size_t q = 0; q < n; ++q) {
					cm[j][q] -= f * cm[row][q];
				}
				cm[j][column] = 0.0;
			}
		}
		leads[row] = column;
	}
	out.assign(c, std::vector<int64_t>(n, 0));
	for (size_t j = 0; j < c; ++j) {
		for (size_t r = 0; r < n; ++r) {
			if (fraction(cm[j][r]) || std::fabs(cm[j][r]) > 1e9) {
				return false;
			}
			out[j][r] = static_cast<int64_t>(std::llround(cm[j][r]));
		}
	}
	return true;
}

// The reactions that can go in a cell of these amounts: those whose reactants, or whose products, are all there or
// can be made by another that can go. `gas`, `liquid`, `solvent`: whether the cell holds each mixture.
std::vector<size_t> live_of(const SpeciesTable &table, std::span<const Reaction> fast, const ReactionsBySpecies &by, const SparseCounts &amount, bool &gas, bool &liquid,
		bool &solvent, const std::vector<char> *fixed = nullptr) {
	const auto count = static_cast<size_t>(table.species_count());
	gas = liquid = solvent = false;
	std::vector<char> possible(count, 0);
	std::vector<uint64_t> could(by.words, 0); // (Stage 525) those a species that is there, or can be made, is asked by
	for (size_t s = amount.first(); s < count; s = amount.after(s)) {
		const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (amount[s] > 0 && !def.wall) {
			possible[s] = 1;
			by.mark(s, could.data());
			gas = gas || def.phase == Phase::Gas;
			liquid = liquid || def.phase == Phase::Liquid;
			solvent = solvent || (def.phase == Phase::Liquid && def.dissolves);
		}
	}
	// (one that names a species held as it is cannot go)
	std::vector<char> lives(fast.size(), 0);
	const auto held = [&](size_t r) {
		return fixed != nullptr && std::any_of(fast[r].terms().begin(), fast[r].terms().end(), [&](const Term &t) { return (*fixed)[static_cast<size_t>(t.species.index)] != 0; });
	};
	for (bool more = true; more;) {
		more = false;
		for (size_t r = next_bit(could.data(), fast.size(), 0); r < fast.size(); r = next_bit(could.data(), fast.size(), r + 1)) {
			if (lives[r] || held(r)) {
				continue;
			}
			bool forward = true, backward = true, all = true;
			for (const Term &t : fast[r].terms()) {
				const auto s = static_cast<size_t>(t.species.index);
				const SpeciesDef &def = table.species(t.species);
				forward = forward && (t.nu > 0 || possible[s]);
				backward = backward && (t.nu < 0 || possible[s]);
				all = all && def.has_thermo && !def.wall;
			}
			if ((forward || backward) && all) {
				lives[r] = 1;
				more = true;
				for (const Term &t : fast[r].terms()) {
					possible[static_cast<size_t>(t.species.index)] = 1;
					by.mark(static_cast<size_t>(t.species.index), could.data());
				}
			}
		}
	}
	std::vector<size_t> live;
	for (size_t r = 0; r < fast.size(); ++r) {
		if (lives[r]) {
			live.push_back(r);
		}
	}
	return live;
}

constexpr size_t MOST_PLANS = 4096; // (kept: past it they are found again)

// (Stage 1187, GAME_SPEC §8, invariant T1) whether an answer `quanta` (real) stands at less entropy than `cell`, an open
// cell at `room` Pa, as its whole amounts and the cell's energy hold it, past what the two states' difference can tell
// (as settle's and T1's: a part in 1e16 of each, and a nJ/K)
bool below_cell(const SpeciesTable &table, const CellState &cell, const std::vector<double> &quanta, double room) {
	CellMeta meta;
	meta.room = room;
	CellState answer = cell;
	for (size_t s = 0; s < quanta.size() && s < answer.amount.size(); ++s) {
		if (quanta[s] > 0.0 || answer.amount[s] != 0) {
			answer.amount[s] = quanta[s] > 0.0 ? std::llround(quanta[s]) : 0;
		}
	}
	const Thermal was = thermal_state(table, cell, &meta), is = thermal_state(table, answer, &meta);
	if (!was.defined || !is.defined) {
		return false; // (no measure to hold it to: as before)
	}
	const double s0 = entropy(table, cell, was.temperature, &meta), s1 = entropy(table, answer, is.temperature, &meta);
	return s1 < s0 - (1e-9 + 8e-16 * (std::fabs(s0) + std::fabs(s1)));
}

} // namespace

std::shared_ptr<const EquilibriumSolver::Plan> EquilibriumSolver::plan_of(const SpeciesTable &table, const CellState &cell, const std::vector<char> *fixed) {
	const auto count = static_cast<size_t>(table.species_count());
	if (table_ != &table || by_.of.size() != count) {
		plans_.clear();
		by_ = equilibria_by_species(table, fast_);
		table_ = &table;
	}
	key_.assign((count + 63) / 64, 0);
	cell.amount.each([&](size_t s, int64_t n) {
		if (n > 0 && s < count) {
			key_[s / 64] |= uint64_t{ 1 } << (s % 64);
		}
	});
	if (fixed != nullptr) { // (a holding with species held is another: the bits of those held after the holding's)
		const size_t words = key_.size();
		key_.resize(2 * words, 0);
		for (size_t s = 0; s < count && s < fixed->size(); ++s) {
			if ((*fixed)[s]) {
				key_[words + s / 64] |= uint64_t{ 1 } << (s % 64);
			}
		}
	}
	if (const auto found = plans_.find(key_); found != plans_.end()) {
		return found->second;
	}
	const auto plan = std::make_shared<Plan>();
	// what can be there: what is, and what the reactions that can go would make of it
	plan->live = live_of(table, fast_, by_, cell.amount, plan->gas, plan->liquid, plan->solvent, fixed);
	std::vector<Reaction> live;
	live.reserve(plan->live.size());
	for (const size_t r : plan->live) {
		live.push_back(fast_[r]);
	}
	plan->comp = components_of(live, false);
	plan->reacts.assign(count, 0);
	if (!plan->comp.ok) {
		plan->why = "the reactions' components could not be found";
	} else {
		const size_t reacting = plan->comp.species.size();
		plan->at.resize(reacting);
		plan->solid.assign(reacting, 0);
		plan->range.assign(reacting, 0.0);
		constexpr double S_K = 1.0 / 0.018015;
		for (size_t r = 0; r < reacting; ++r) {
			const SpeciesDef &def = table.species(plan->comp.species[r]);
			plan->at[r] = static_cast<size_t>(plan->comp.species[r].index);
			plan->reacts[plan->at[r]] = 1;
			plan->solid[r] = def.phase == Phase::Solid;
			if (def.phase == Phase::Aqueous) {
				int particles = 0;
				for (const IonCount &ion : def.ions) {
					particles += ion.count > 0 ? ion.count : 0;
				}
				if (particles != 1 && plan->why.empty()) {
					plan->why = "a dissolved species of several particles reacts: " + std::string(def.id);
				}
			}
			// The activity model's range (GAME_SPEC §10; within_range): the ionic strength by the liquids that dissolve (Stage 1853),
			// at most MOST_IONIC_STRENGTH: 0.5 S_K sum z^2 n_ion <= MOST sum w n_liquid. A species' weight in what must stay
			// under nought: an ion's 0.5 S_K z^2, a liquid's -MOST.
			if (def.phase == Phase::Liquid) {
				plan->range[r] = def.dissolves ? -MOST_IONIC_STRENGTH * def.solvent_weight : 0.0;
			} else if (def.phase == Phase::Aqueous) {
				for (const IonCount &ion : def.ions) {
					if (ion.count > 0) {
						const auto z = static_cast<double>(table.solution().ions[static_cast<size_t>(ion.ion)].charge);
						plan->range[r] += 0.5 * S_K * z * z * static_cast<double>(ion.count);
					}
				}
			}
		}
		for (const Reaction &reaction : live) {
			std::vector<std::pair<size_t, int>> terms;
			for (const Term &t : reaction.terms()) {
				const auto r = static_cast<size_t>(
						std::lower_bound(plan->comp.species.begin(), plan->comp.species.end(), t.species, [](SpeciesId x, SpeciesId y) { return x.index < y.index; }) - plan->comp.species.begin());
				terms.emplace_back(r, static_cast<int>(t.nu));
			}
			plan->terms.push_back(std::move(terms));
		}
	}
	cell.amount.each([&](size_t s, int64_t n) {
		if (n > 0 && s < count && !plan->reacts[s]) {
			plan->held.push_back(s);
		}
	});
	for (const SpeciesId s : plan->comp.species) {
		if (plan->reacts[static_cast<size_t>(s.index)]) {
			plan->held.push_back(static_cast<size_t>(s.index));
		}
	}
	std::sort(plan->held.begin(), plan->held.end());
	if (plan->comp.ok) {
		// The independent reactions as rows over the reacting species, each cleared of the others at a species of its
		// own (one it holds least of, the first such): the combinations that did it are what turns a change at those
		// species into extents.
		const auto rank = static_cast<size_t>(plan->comp.rank);
		const size_t reacting = plan->comp.species.size();
		std::vector<std::vector<double>> rows(rank, std::vector<double>(reacting, 0.0)), by(rank, std::vector<double>(rank, 0.0));
		for (size_t k = 0; k < rank; ++k) {
			for (const auto &[r, nu] : plan->terms[plan->comp.independent[k]]) {
				rows[k][r] += static_cast<double>(nu);
			}
			by[k][k] = 1.0;
		}
		bool found = true;
		for (size_t k = 0; k < rank && found; ++k) {
			size_t pivot = reacting;
			for (size_t r = 0; r < reacting; ++r) {
				if (std::fabs(rows[k][r]) > 1e-9 && (pivot == reacting || std::fabs(rows[k][r]) < std::fabs(rows[k][pivot]) - 1e-9)) {
					pivot = r;
				}
			}
			found = pivot < reacting;
			if (!found) {
				break;
			}
			const double lead = rows[k][pivot];
			for (size_t r = 0; r < reacting; ++r) {
				rows[k][r] /= lead;
			}
			for (size_t q = 0; q < rank; ++q) {
				by[k][q] /= lead;
			}
			rows[k][pivot] = 1.0;
			for (size_t j = 0; j < rank; ++j) {
				const double f = rows[j][pivot];
				if (j == k || f == 0.0) {
					continue;
				}
				for (size_t r = 0; r < reacting; ++r) {
					rows[j][r] -= f * rows[k][r];
				}
				for (size_t q = 0; q < rank; ++q) {
					by[j][q] -= f * by[k][q];
				}
				rows[j][pivot] = 0.0;
			}
			plan->pivots.push_back(pivot);
		}
		if (found) {
			plan->extents.assign(rank * rank, 0.0);
			for (size_t j = 0; j < rank; ++j) {
				for (size_t k = 0; k < rank; ++k) {
					plan->extents[j * rank + k] = by[j][k];
				}
			}
		} else {
			plan->pivots.clear();
		}
	}
	if (plans_.size() >= MOST_PLANS) {
		plans_.clear();
	}
	plans_.emplace(key_, plan);
	return plan;
}

Equilibrium equilibrium_open(const SpeciesTable &table, std::span<const Reaction> fast, const CellState &cell, double room_pressure, double head) {
	return EquilibriumSolver(std::vector<Reaction>(fast.begin(), fast.end())).open(table, cell, head != 0.0 ? room_pressure + head : room_pressure, nullptr, head);
}

Settling settle_open(const SpeciesTable &table, std::span<const Reaction> fast, const CellState &cell, const CellMeta *meta) {
	return EquilibriumSolver(std::vector<Reaction>(fast.begin(), fast.end())).settle(table, cell, meta);
}

Equilibrium EquilibriumSolver::open(const SpeciesTable &table, const CellState &cell, double room_pressure, const std::vector<char> *fixed, double over) {
	return open_from(table, cell, room_pressure, fixed, over, false);
}

Equilibrium EquilibriumSolver::open_from(const SpeciesTable &table, const CellState &cell, double room_pressure, const std::vector<char> *fixed, double over, bool dried) {
	Equilibrium out;
	const auto count = static_cast<size_t>(table.species_count());
	out.quanta.assign(count, 0.0);
	cell.amount.each([&](size_t s, int64_t n) {
		if (s < count) {
			out.quanta[s] = static_cast<double>(n);
		}
	});
	const std::shared_ptr<const Plan> kept = plan_of(table, cell, fixed);
	const Plan &plan = *kept;
	const std::vector<size_t> &maybe = plan.held; // (what can be over nought)
	// (Stage 428) a layer's head: each reacting species' partial molar volume of mixing, held over the solve (the probe's)
	const std::vector<double> mixing = over != 0.0 ? mixing_partials(table, cell, plan.at) : std::vector<double>{};
	const double energy = static_cast<double>(cell.energy) * JOULE_PER_QUANTUM;
	// the cell's temperature by its enthalpy (thermal_state's, of real amounts), and its heat capacity
	// (Stage 341) the species' own sum of n Hf and of n Cp (the excess's heat is the activities')
	const auto own_sums = [&](double &formation, double &capacity) {
		formation = 0.0;
		capacity = 0.0;
		for (const size_t s : maybe) {
			if (out.quanta[s] > 0.0) {
				const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
				if (!def.has_thermo) {
					return false;
				}
				formation += out.quanta[s] * MOL_PER_QUANTUM * def.hf;
				capacity += out.quanta[s] * MOL_PER_QUANTUM * def.cp;
			}
		}
		return capacity > 0.0;
	};
	const auto temperature = [&](double &kelvin, double &capacity) {
		double formation = 0.0;
		if (!own_sums(formation, capacity)) {
			return false;
		}
		kelvin = T0 + (energy - formation) / capacity; // (a first look: the rounds' own has the excess's heat)
		return kelvin > 0.0;
	};
	double kelvin = 0.0, capacity = 0.0;
	if (!temperature(kelvin, capacity)) {
		out.why = "the cell has no temperature";
		return out;
	}
	out.temperature = kelvin;

	// what can be there: what is, and what the reactions that can go would make of it
	bool gas = plan.gas, liquid = plan.liquid, solvent = plan.solvent;
	const std::vector<size_t> &live = plan.live;
	// whether a species' mixture is there (a solid is its own): one whose mixture is not is dormant, as a solid that
	// is not there is, until its mixture forms
	const auto mixture_there = [&](const SpeciesDef &def) {
		return def.phase == Phase::Solid || (def.phase == Phase::Gas && gas) || (def.phase == Phase::Liquid && liquid) || (def.phase == Phase::Aqueous && solvent);
	};
	out.live = static_cast<int>(live.size());
	if (live.empty()) {
		out.converged = true;
		return out;
	}
	const Components &comp = plan.comp;
	if (!comp.ok) {
		out.why = plan.why;
		return out;
	}
	out.rank = comp.rank;
	out.components = static_cast<int>(comp.conserved.size());
	const size_t reacting = comp.species.size(), c = comp.conserved.size();

	// the reacting species: a solid, or one of a mixture (its amount by its logarithm)
	if (!plan.why.empty()) {
		out.why = plan.why;
		return out;
	}
	const std::vector<size_t> &at = plan.at;
	const std::vector<char> &solid = plan.solid;
	std::vector<const SpeciesDef *> def(reacting);
	std::vector<char> active(reacting, 0);
	std::vector<double> balance(c, 0.0), start(reacting, 0.0); // what each component holds, mol: kept; each species' amount as it began
	for (size_t r = 0; r < reacting; ++r) {
		def[r] = &table.species(comp.species[r]);
		start[r] = out.quanta[at[r]] * MOL_PER_QUANTUM;
		if (solid[r]) {
			active[r] = out.quanta[at[r]] > 0.0;
		} else {
			active[r] = mixture_there(*def[r]);
			if (active[r] && !(out.quanta[at[r]] > 0.0)) {
				out.quanta[at[r]] = SEED;
			}
		}
	}
	// (Stage 562) the cell without its liquid: each species of it begins as the gas of the same sums, where there is one
	// (the cell's energy is that matter's too), and what else it held the rounds give the solids
	const auto in_liquid = [&](size_t r) { return def[r]->phase == Phase::Liquid || def[r]->phase == Phase::Aqueous; };
	if (dried) {
		liquid = solvent = false;
		for (size_t r = 0; r < reacting; ++r) {
			if (!in_liquid(r)) {
				continue;
			}
			for (size_t to = 0; to < reacting && start[r] > 0.0; ++to) {
				bool same = def[to]->phase == Phase::Gas;
				for (size_t j = 0; j < c && same; ++j) {
					same = comp.conserved[j][to] == comp.conserved[j][r];
				}
				if (same) {
					out.quanta[at[to]] += out.quanta[at[r]];
					gas = true;
					break;
				}
			}
			active[r] = 0;
			out.quanta[at[r]] = 0.0;
		}
		for (size_t r = 0; r < reacting && gas; ++r) {
			if (def[r]->phase == Phase::Gas && !active[r]) {
				active[r] = 1;
				out.quanta[at[r]] = std::max(out.quanta[at[r]], SEED);
			}
		}
	}
	// whether the cell may be tried so, once a solve: where all its liquid, and all that is dissolved in it, can go
	bool may_dry = !dried && liquid;
	for (size_t i = 0; may_dry && i < maybe.size(); ++i) {
		const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(maybe[i]) });
		may_dry = plan.reacts[maybe[i]] || d.wall || !(out.quanta[maybe[i]] > 0.0) || (d.phase != Phase::Liquid && d.phase != Phase::Aqueous);
	}

	std::vector<double> ln_activity(count, 0.0), excess_enthalpy(count, 0.0), g(reacting), h(reacting), theta(reacting), m(reacting), step(reacting);
	// (Stage 1393) each species' own activity coefficient's slope, d ln gamma over d ln n, as the last round's change found
	// it (a secant): 1 + it, the round's slope of that species steepened by it, never flattened (stiff); and what the
	// round its slope was last read at left (its amount's, its activity's and its sums' logarithms)
	std::vector<double> stiff(reacting, 1.0), was_lna(reacting, 0.0), was_lnm(reacting, 0.0), was_sums(reacting, 0.0), was_kelvin(reacting, 0.0);
	// (Stage 1345) what its own move did to the liquid's ionic strength over those two readings (own), the slope read there
	// before its credit (slope_read), and its amount at the last reading (was_m)
	std::vector<double> own(reacting, 0.0), slope_read(reacting, 0.0), was_m(reacting, 0.0);
	std::vector<char> seen(reacting, 0), old_slope(reacting, 0); // (old_slope: its slope this round is an older one)
	std::vector<detail::Presence> presence(count, detail::Presence::Present);
	std::vector<std::array<double, SUMS_MOST>> k(reacting), w(reacting);
	Liquids strata; // (Stage 532) the liquids the cell's stand as, a round
	std::vector<double> a, x;
	std::vector<size_t> column(reacting, 0);
	// The activity model's range (the plan's weights): held only where the balance without it would pass it, by a
	// multiplier of its own (`bound`).
	constexpr double S_K = 1.0 / 0.018015;
	const std::vector<double> &range = plan.range;
	// what of the measure is not the reacting species': the ions and liquids that take no part, mol
	double range_apart = 0.0;
	for (const size_t s : maybe) {
		if (plan.reacts[s] || !(out.quanta[s] > 0.0)) {
			continue;
		}
		const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (d.wall) {
			continue;
		}
		if (d.phase == Phase::Liquid) {
			range_apart -= d.dissolves ? MOST_IONIC_STRENGTH * d.solvent_weight * out.quanta[s] * MOL_PER_QUANTUM : 0.0;
		} else if (d.phase == Phase::Aqueous) {
			for (const IonCount &ion : d.ions) {
				if (ion.count > 0) {
					const auto z = static_cast<double>(table.solution().ions[static_cast<size_t>(ion.ion)].charge);
					range_apart += 0.5 * S_K * z * z * static_cast<double>(ion.count) * out.quanta[s] * MOL_PER_QUANTUM;
				}
			}
		}
	}
	bool bound = false;
	std::vector<std::vector<double>> cm;
	std::vector<size_t> order, ordered; // the species by their amounts, as the sums' basis was last made, and now
	double best = INFINITY;
	int stale = 0;
	int crawled = 0;
	bool released = false; // (Stage 1345) the edge's hold let go at the crawl's end, once a solve
	std::vector<double> before; // the round before's step, where it was a full one of the species this one is of
	bool paired = false;
	const bool trace = std::getenv("CHEM_EQ_TRACE") != nullptr; // (a look at the rounds, while the solve is made)
	int phases_from = 0; // (Stage 403) the round the phases last changed at
	for (out.rounds = 1; out.rounds <= ROUNDS_MOST && out.rounds - phases_from <= ROUNDS; ++out.rounds) {
		// (Stage 341) the species' own sums, then the temperature the energy holds with the solution's excess heat
		double formation = 0.0;
		if (!own_sums(formation, capacity)) {
			out.why = "the cell has no temperature";
			return out;
		}
		detail::Heat heat{ energy, formation, capacity };
		const detail::Totals sums = detail::activities(table, out.quanta, room_pressure / P_STANDARD, heat, ln_activity, presence, excess_enthalpy, maybe, at, &strata);
		if (!heat.defined) {
			out.why = "the cell has no temperature";
			return out;
		}
		kelvin = heat.kelvin;
		capacity = heat.total_capacity;
		out.temperature = kelvin;
		const double rt = GAS_CONSTANT * kelvin;
		std::array<double, SUMS_MOST> total = { sums.gas * MOL_PER_QUANTUM, sums.solvent * MOL_PER_QUANTUM, sums.liquid * MOL_PER_QUANTUM, sums.dissolved * MOL_PER_QUANTUM };
		// (Stage 532) Liquids that do not mix stand as strata, each with its own sum. A species' potential is one in all of
		// them, each stratum's slope an ideal mixture's: its amount in stratum p follows its potential and p's sum, so its
		// whole amount follows each sum by its share there, and by Gibbs and Duhem the potentials' changes weighed by what
		// is in p come to nought. One sum for them all held the strata's proportions as if they mixed: films of two
		// liquids traded by a small step a round, and were taken for at rest far from it
		const size_t kinds = strata.count > 1 ? SUMS + static_cast<size_t>(strata.count) - 1 : static_cast<size_t>(SUMS);
		if (kinds > SUMS) {
			for (size_t p = 0; p < static_cast<size_t>(strata.count); ++p) {
				double held = 0.0;
				for (size_t q = 0; q < static_cast<size_t>(strata.kinds); ++q) {
					held += strata.share[p][q] * out.quanta[static_cast<size_t>(strata.species[q])];
				}
				total[stratum_sum(p)] = held * MOL_PER_QUANTUM;
			}
		}
		double matter = 0.0; // the reacting mixtures' matter, mol
		size_t solids = 0;
		for (size_t r = 0; r < reacting; ++r) {
			m[r] = out.quanta[at[r]] * MOL_PER_QUANTUM;
		}
		// (the basis is of the species' order alone: made again only where that changed)
		order_of(m, ordered);
		if (ordered != order) {
			cm = in_basis(comp.conserved, ordered);
			order = ordered;
		}
		for (size_t j = 0; j < c; ++j) {
			balance[j] = 0.0;
			for (size_t r = 0; r < reacting; ++r) {
				balance[j] += cm[j][r] * start[r];
			}
		}
		for (size_t r = 0; r < reacting; ++r) {
			const SpeciesDef &d = *def[r];
			const double standard = d.hf + d.cp * (kelvin - T0);
			g[r] = (standard - kelvin * (d.s0 + d.cp * log(kelvin / T0))) / rt;
			if (over != 0.0) {
				g[r] += potential_over(table, d, kelvin, over, mixing[at[r]]) / rt; // (Stage 428: at its head)
			}
			// (Stage 341) its partial molar enthalpy, the excess's with its own: what the energy row keeps, and its
			// potential's change with T (theta = h / R T^2)
			h[r] = standard + (solid[r] ? 0.0 : excess_enthalpy[at[r]]);
			theta[r] = h[r] / (GAS_CONSTANT * kelvin * kelvin);
			k[r] = {};
			w[r] = {};
			if (solid[r]) {
				if (active[r]) {
					column[r] = c + kinds + solids++;
				}
				continue;
			}
			if (!active[r]) {
				continue; // (its mixture is not there: its standard part alone, for whether it would form)
			}
			if (presence[at[r]] != detail::Presence::Present) {
				out.why = "no activity for " + std::string(d.id);
				return out;
			}
			g[r] += ln_activity[at[r]];
			matter += m[r];
			if (d.phase == Phase::Gas) {
				k[r][GAS] = 1.0;
				w[r][GAS] = 1.0;
			} else if (d.phase == Phase::Aqueous) {
				k[r][SOLVENT] = 1.0;
				w[r][DISSOLVED] = 1.0;
			} else {
				k[r][LIQUID] = 1.0;
				w[r][LIQUID] = 1.0;
				if (kinds > SUMS) {
					for (size_t q = 0; q < static_cast<size_t>(strata.kinds); ++q) {
						for (size_t p = 0; p < static_cast<size_t>(strata.count) && static_cast<size_t>(strata.species[q]) == at[r]; ++p) {
							k[r][stratum_sum(p)] = w[r][stratum_sum(p)] = strata.share[p][q];
						}
					}
				}
				if (d.dissolves && sums.solvent > 0.0) {
					const double share = d.solvent_weight * sums.dissolved / sums.solvent;
					k[r][SOLVENT] = -share;
					k[r][DISSOLVED] = share;
					w[r][SOLVENT] = d.solvent_weight;
				}
			}
		}
		double beyond = range_apart; // how far past the range the cell stands, mol (under nought: within it)
		double measure = std::fabs(range_apart); // (Stage 1345) the range's sums, whatever their sign: what `beyond` is a difference of
		for (size_t r = 0; r < reacting; ++r) {
			if (active[r] && !solid[r]) {
				beyond += range[r] * m[r];
				measure += std::fabs(range[r] * m[r]);
			}
		}
		// (Stage 1345) past it by more than the numbers can tell (EDGE_NOISE of the measure)
		if (!bound && beyond > EDGE_NOISE * measure) {
			// a round took it past the range (a liquid going with its ions still in it): held from here
			bound = true;
			phases_from = out.rounds;
			best = INFINITY;
			paired = false;
			stale = 0;
		}
		if (dried) {
			// (Stage 562) a sum that only the liquid's species held any of is a solid's that can hold it: it is there
			bool came = false;
			for (size_t j = 0; j < c && !came; ++j) {
				bool held = std::fabs(balance[j]) < 0.5 * MOL_PER_QUANTUM;
				size_t can = reacting;
				for (size_t r = 0; r < reacting && !held; ++r) {
					held = active[r] && cm[j][r] != 0.0;
					can = can == reacting && solid[r] && cm[j][r] * balance[j] > 0.0 ? r : can;
				}
				if (held) {
					continue;
				}
				if (can == reacting) {
					out.why = "what was dissolved has no solid to be";
					return out;
				}
				active[can] = 1;
				out.quanta[at[can]] = balance[j] / cm[j][can] / MOL_PER_QUANTUM;
				came = true;
			}
			if (came) {
				phases_from = out.rounds;
				continue; // (the round again with it)
			}
		}
		// (Stage 1393, GAME_SPEC §8) The slope a round takes is an ideal mixture's: ln a_i moves as ln n_i less its sums'.
		// In a strong film the activity coefficients turn with the amounts as well, steeply: a few quanta of water beside a
		// quantum or two of hydrogen chloride, whose water's activity is its share of the film. There a full step of the
		// ideal slope overshoots, the next comes back, and the rounds swing to their last (sulfate's dried crucible, 3143
		// solves given up in one play). Each species' own share of that turn, from what the last round did to it (its
		// activity's change less the ideal part, over its amount's), steepens its slope: its step is the ideal one over
		// 1 + it. A turn that flattens (a dilute ion's coefficient falling as the ionic strength grows) is left to the
		// ideal slope, which overshoots nothing there
		// (Stage 1345, GAME_SPEC §8) A species' own slope is its own move's: a trace's activity turns with the others' ionic
		// strength while its own amount moves it by nothing (its true own slope is its amount times the excess's second
		// derivative, nought with it), and a secant gave it all of that turn (separate's dried dish: a hydrogen ion of 6e-19
		// mol read 6e5, the rounds after crawled to their last). So the slope read is credited by what its own move did to
		// the ionic strength over the same two readings, an ion's z^2 |change| over the sum of z^2 n, the solvent's the
		// change of its logarithm, a neutral solute's or a gas's none, over the largest such move in the cell: the main
		// ions of a film move together and keep 1393's damping together; a trace keeps next to none. (An approximation of
		// the diagonal: Stage 1589's second derivatives of the excess give it exactly, and T-CORE-6 can take it from them)
		double ions_z2 = 0.0, own_most = 0.0;
		for (size_t r = 0; r < reacting; ++r) {
			ions_z2 += !solid[r] && active[r] && def[r]->phase == Phase::Aqueous && m[r] > 0.0 ? double(def[r]->charge) * def[r]->charge * m[r] : 0.0;
			slope_read[r] = -1.0; // (none read this round)
		}
		for (size_t r = 0; r < reacting; ++r) {
			// (a liquid's species among strata that do not mix is shared by them, each its share: its activity is one
			// stratum's and its amount all of theirs, so the one over the other is no coefficient's slope; Stage 532)
			bool shared = false;
			for (size_t q = SUMS; q < kinds; ++q) {
				shared = shared || k[r][q] != 0.0;
			}
			if (solid[r] || !active[r] || !(m[r] > 0.0) || shared || (kinds > SUMS && k[r][LIQUID] != 0.0)) {
				continue;
			}
			const double lnm = log(m[r]), lna = ln_activity[at[r]];
			double of_sums = 0.0; // its sums' part of ln a (K_r . ln of each sum)
			for (size_t q = 0; q < kinds; ++q) {
				of_sums += k[r][q] != 0.0 && total[q] > 0.0 ? k[r][q] * log(total[q]) : 0.0;
			}
			// A secant is read only across a move its numbers can carry: a species near rest moves by a few parts in
			// 1e16 a round while its activity still turns with the others', and over that the quotient is rounding over
			// rounding, as large as it likes (a step divided by it stands still; the rounds run out). Under SECANT_LEAST
			// (three figures at the least) its last slope is kept, and so is the point it is read from, until it has
			// moved that far
			const double least = SECANT_LEAST * std::max({ 1.0, std::fabs(lnm), std::fabs(lna) });
			old_slope[r] = 0;
			if (!seen[r]) {
				seen[r] = 1;
			} else if (std::fabs(kelvin - was_kelvin[r]) > SAME_KELVIN * kelvin) {
				stiff[r] = 1.0; // (the activity's change since was the temperature's too: no slope of the amount's own is read from it)
			} else if (std::fabs(lnm - was_lnm[r]) > least) {
				const double moved_n = lnm - was_lnm[r], ideal = moved_n - (of_sums - was_sums[r]);
				slope_read[r] = std::max(0.0, ((lna - was_lna[r]) - ideal) / moved_n);
				const double z2 = double(def[r]->charge) * def[r]->charge;
				own[r] = def[r]->phase == Phase::Liquid ? std::fabs(moved_n)
					: def[r]->phase == Phase::Aqueous && z2 > 0.0 && ions_z2 > 0.0 ? z2 * std::fabs(m[r] - was_m[r]) / ions_z2
																	 : 0.0;
				own_most = std::max(own_most, own[r]);
			} else {
				old_slope[r] = 1;
				continue; // (its last slope kept, and the point it is read from)
			}
			was_lnm[r] = lnm;
			was_m[r] = m[r];
			was_lna[r] = lna;
			was_sums[r] = of_sums;
			was_kelvin[r] = kelvin;
		}
		for (size_t r = 0; r < reacting; ++r) { // (Stage 1345) each slope read, credited by its own move's share (a kept one keeps its credited value)
			if (slope_read[r] >= 0.0) {
				stiff[r] = 1.0 + (own_most > 0.0 ? own[r] / own_most : 0.0) * slope_read[r];
			}
		}
		const size_t n = c + kinds + solids + (bound ? 1 : 0) + 1, last = n - 1, edge = last - 1; // (edge: the bound's column, where it holds)
		a.assign(n * n, 0.0);
		x.assign(n, 0.0);
		// a row of the system from a weight a species: sum_r weight_r m_r (pi . C_r + K_r . y + theta_r tau) = ... + sum weight_r m_r g_r
		// (Stage 532: a stratum's own row, where there are several: what a species has in it follows no other stratum's sum)
		const auto spread = [&](size_t row, size_t r, double weight) {
			const double coef = weight * m[r] / stiff[r]; // (Stage 1393)
			for (size_t j = 0; j < c; ++j) {
				a[row * n + j] += coef * cm[j][r];
			}
			const bool stratum = kinds > SUMS && (row == c + LIQUID || (row >= c + SUMS && row < c + kinds));
			for (size_t s = 0; s < kinds; ++s) {
				const bool of_liquid = s == LIQUID || s >= SUMS;
				a[row * n + c + s] += coef * (stratum && of_liquid ? (row == c + s ? 1.0 : 0.0) : k[r][s]);
			}
			a[row * n + last] += coef * theta[r];
			if (bound) {
				a[row * n + edge] -= coef * range[r]; // (d ln n_r holds -nu range_r)
			}
			x[row] += coef * g[r];
		};
		for (size_t j = 0; j < c; ++j) { // each component's balance
			double held = 0.0;
			bool any = false;
			for (size_t r = 0; r < reacting; ++r) {
				const auto cjr = cm[j][r];
				if (cjr == 0.0) {
					continue;
				}
				held += cjr * m[r];
				if (!active[r]) {
					continue;
				}
				any = true;
				if (!solid[r]) {
					spread(j, r, cjr);
				} else {
					a[j * n + column[r]] += cjr;
				}
			}
			x[j] += balance[j] - held;
			if (!any) {
				// none of its species takes part (its mixture is not there): its potential is no one's yet
				std::fill(a.begin() + static_cast<std::ptrdiff_t>(j * n), a.begin() + static_cast<std::ptrdiff_t>((j + 1) * n), 0.0);
				a[j * n + j] = 1.0;
				x[j] = 0.0;
			}
		}
		for (size_t s = 0; s < kinds; ++s) { // each mixture's sum's change is its species'
			const size_t row = c + s;
			bool any = false;
			for (size_t r = 0; r < reacting; ++r) {
				if (!solid[r] && active[r] && w[r][s] != 0.0) {
					spread(row, r, w[r][s]);
					any = true;
				}
			}
			if (any && total[s] > 0.0) {
				a[row * n + row] -= total[s];
			} else {
				std::fill(a.begin() + static_cast<std::ptrdiff_t>(row * n), a.begin() + static_cast<std::ptrdiff_t>((row + 1) * n), 0.0);
				a[row * n + row] = 1.0;
				x[row] = 0.0;
			}
		}
		for (size_t r = 0; r < reacting; ++r) { // each solid that is there stands at its saturation
			if (solid[r] && active[r]) {
				const size_t row = column[r];
				for (size_t j = 0; j < c; ++j) {
					a[row * n + j] = cm[j][r];
				}
				a[row * n + last] = theta[r];
				x[row] = g[r];
			}
		}
		if (bound) { // the cell stands at the range's edge: the measure's change takes it there
			for (size_t r = 0; r < reacting; ++r) {
				if (!solid[r] && active[r] && range[r] != 0.0) {
					spread(edge, r, range[r]);
				}
			}
			x[edge] -= beyond;
		}
		for (size_t r = 0; r < reacting; ++r) { // the enthalpy is kept
			if (!active[r]) {
				continue;
			}
			if (!solid[r]) {
				spread(last, r, h[r]);
			} else {
				a[last * n + column[r]] += h[r];
			}
		}
		a[last * n + last] += capacity;
		if (!eliminate(a, x, n)) {
			out.why = "the round's system has no answer";
			return out;
		}
		// (numbers that are none: a cell so far past the activity model's range that its excess is no number. No answer)
		for (size_t i = 0; i < n; ++i) {
			if (!std::isfinite(x[i])) {
				out.why = "the round's numbers are not numbers";
				return out;
			}
		}
		const double tau = x[last];
		// each species' step, and how much of it to take
		double take = 1.0, most = 0.0;
		for (size_t s = 0; s < kinds; ++s) {
			if (total[s] > MAJOR * matter) {
				most = std::max(most, 5.0 * std::fabs(x[c + s]));
			} else if (x[c + s] > 0.0 && total[s] > 0.0) {
				// a mixture's sum that is a trace (what is dissolved, where nothing was) may grow as a trace may
				const double room = log(1e-4 * matter / total[s]);
				if (x[c + s] > room) {
					take = std::min(take, room > 0.0 ? room / x[c + s] : 1e-3);
				}
			}
		}
		bool gone = false;
		for (size_t r = 0; r < reacting; ++r) {
			if (solid[r]) {
				step[r] = active[r] ? x[column[r]] : 0.0;
				if (active[r] && step[r] < 0.0) {
					if (!(m[r] > 0.0)) {
						active[r] = 0; // it is not there and would be less: it does not form
						gone = true;
					} else if (m[r] + take * step[r] < 0.0) {
						take = std::min(take, m[r] / -step[r]);
					}
				}
				continue;
			}
			if (!active[r]) {
				step[r] = 0.0;
				continue;
			}
			double d = -g[r] + theta[r] * tau - (bound ? x[edge] * range[r] : 0.0);
			for (size_t j = 0; j < c; ++j) {
				d += x[j] * cm[j][r];
			}
			for (size_t s = 0; s < kinds; ++s) {
				d += k[r][s] * x[c + s];
			}
			step[r] = d / stiff[r]; // (Stage 1393)
			// (Stage 890) A dissolved species is a trace or not, and grows as one, against its solvent, by its share of it
			// (its change less its solvent's): against the cell's matter, a film's ions under much gas were all traces, and
			// one grew in a round to a ten-thousandth of the cell (separate's dried dish: copper's ion 6,000 times its 11
			// quanta of water, then hydroxide at 1e-89 and a crawl). A liquid and a gas are measured by the cell's matter: a
			// liquid forming from its seed is the whole of its own mixture
			const bool in_solvent = def[r]->phase == Phase::Aqueous && total[SOLVENT] > 0.0;
			const double mixture = in_solvent ? total[SOLVENT] : matter, by_share = in_solvent ? d - x[c + SOLVENT] : d;
			if (m[r] > MAJOR * mixture) {
				most = std::max(most, std::fabs(by_share));
			} else if (by_share > 0.0) {
				// a trace may grow to a ten-thousandth of its mixture in a round, no further
				const double room = log(1e-4 * mixture / m[r]);
				if (by_share > room) {
					take = std::min(take, room > 0.0 ? room / by_share : 1e-3);
				}
			}
		}
		if (gone) {
			phases_from = out.rounds;
			paired = false;
			continue; // (the round again without it)
		}
		// (Stage 562) the liquid is going: the answer is the cell without it, if that comes to rest, no liquid would
		// form, and (Stage 1187) it has no less entropy than the cell as it stands. If not, these rounds go on as they were.
		// "No liquid would form" asks of a pure liquid at activity 1; a film that holds what is dissolved stands lower, and
		// its last solvent never leaves (its activity goes to nought with it): alum's liquor at 32 C, burnt alum beside it,
		// was taken dry, its hydrogen sulfate and potassium crystallized as KHSO4 against 19 kJ/mol, 9.5e-5 J/K less than
		// the cell (invariant T1). The cell itself is a state the rounds can reach, so an answer below it is none
		if (may_dry) {
			bool going = true;
			for (size_t r = 0; r < reacting && going; ++r) {
				going = def[r]->phase != Phase::Liquid || !active[r] || step[r] < -GOING;
			}
			if (going) {
				may_dry = false;
				Equilibrium without = open_from(table, cell, room_pressure, fixed, over, true);
				if (without.converged && !below_cell(table, cell, without.quanta, room_pressure - over)) {
					without.rounds += out.rounds;
					return without;
				}
			}
		}
		if (most > 2.0) {
			take = std::min(take, 2.0 / most);
		}
		// The rounds' slope is an ideal mixture's, so where the activity coefficients turn with the amounts (a strong
		// solution) the steps fall by a steady share a round, each along the last: a series. Two full steps in a row
		// that are one (each species' weighed as `moved` weighs it: along each other, the second a share of the first)
		// are taken with what the series has left: the second over one less the share. Every other round at most, and
		// rest is judged by the round's own step as it is.
		if (take >= 1.0 && paired) {
			double along = 0.0, first = 0.0, second = 0.0, largest = 0.0;
			bool fits = true;
			for (size_t r = 0; r < reacting; ++r) {
				if (!active[r]) {
					continue;
				}
				const double weight = solid[r] ? 1.0 / MOL_PER_QUANTUM : std::max(out.quanta[at[r]], 1e4);
				const double now = weight * step[r], then = weight * before[r];
				along += now * then;
				first += then * then;
				second += now * now;
				if (!solid[r]) {
					largest = std::max(largest, std::fabs(step[r]));
				}
			}
			// (Stage 297) Or a series that turns back each round, along the last but against it: where the coefficients
			// turn faster than the slope says (a film at the range's edge crystallizing an acid salt), a full step
			// overshoots by more than it gains and the rounds swing ever wider. The same sum, the second over one less
			// the share (a share less than nought: under one, a part of the step), takes it to where the swing turns
			const bool series = along > 0.05 * first && along < 0.9 * first, swing = along < -0.05 * first && along > -4.0 * first;
			if (first > 0.0 && (series || swing) && along * along > 0.9 * first * second) {
				const double all = 1.0 / (1.0 - along / first);
				for (size_t r = 0; r < reacting; ++r) {
					fits = fits && !(solid[r] && active[r] && m[r] + all * step[r] <= 0.0);
				}
				if (fits && all * largest <= 0.5) {
					take = all;
				}
			}
		}
		// (Stage 1345) A step that would take a cell within the range past its edge is taken to the edge, and held there from
		// the next round: the ideal slope's step, its coefficients' turn unseen, took a film at the edge far past it (its
		// water up a sixth, its last nitrate dissolved), and a score of part steps came back. copper_cycle's dish, 48 ug of
		// water among four salts at 20 mol/kg, settled in 57 to 75 rounds a solve; where the step meets the edge, in 8
		bool to_edge = false;
		if (!bound && beyond < 0.0) {
			const auto past = [&](double t) {
				double b = range_apart;
				for (size_t r = 0; r < reacting; ++r) {
					if (active[r] && !solid[r]) {
						b += range[r] * m[r] * exp(std::max(t * step[r], -30.0));
					}
				}
				return b;
			};
			if (past(take) > EDGE_NOISE * measure) {
				double inside = 0.0, beyond_at = take;
				for (int halving = 0; halving < TO_EDGE; ++halving) {
					const double mid = 0.5 * (inside + beyond_at);
					(past(mid) > 0.0 ? beyond_at : inside) = mid;
				}
				take = inside;
				to_edge = true;
			}
		}
		paired = take == 1.0;
		if (paired) {
			before = step;
		}
		// how far the round moved anything, in quanta (a small amount's step as if it were of ten thousand quanta:
		// what counts of it is its share, to a part in a million)
		double moved = 0.0;
		for (size_t r = 0; r < reacting; ++r) {
			if (solid[r]) {
				if (active[r]) {
					const double now = m[r] + take * step[r];
					moved = std::max(moved, std::fabs(step[r]) / MOL_PER_QUANTUM);
					// (Stage 1532) used up to the numbers' last place is used up: a part step taken to where a solid ends
					// leaves it nought or, as the product rounds, a part in 1e16 of itself, and that speck then held every
					// round after to a part of 1e-16 of its step, until the solve gave up (C-32)
					const bool spent = step[r] < 0.0 && !(now > SPENT * m[r]);
					out.quanta[at[r]] = now > 0.0 && !spent ? now / MOL_PER_QUANTUM : 0.0;
					if (spent) {
						active[r] = 0; // used up
						moved = INFINITY;
						phases_from = out.rounds;
					}
				}
			} else if (active[r]) {
				// (Stage 1393) a slope kept from older rounds (its own move too small to read one from) damps the way there, never
				// the rest: read as the ideal slope's step (at the answer that is nought too), where the damped one left water a
				// few quanta short of its steam. A slope read this round is the step's own, and so is any in a cell held at the activity model's range
				// (its bound's column governs the rest there: copper sulfate's pentahydrate, test_debug)
				moved = std::max(moved, std::fabs(step[r]) * (old_slope[r] && !bound ? stiff[r] : 1.0) * std::max(out.quanta[at[r]], 1e4));
				// (a trace falls by thirty powers of e in a round at most: it stays an amount)
				out.quanta[at[r]] *= exp(std::max(take * step[r], -30.0));
			}
		}
		if (to_edge) {
			bound = true; // (held at the edge it was taken to)
			phases_from = out.rounds;
			best = INFINITY;
			paired = false;
			stale = 0;
		}
		if (trace) {
			size_t there = 0;
			for (size_t r = 0; r < reacting; ++r) {
				there += solid[r] && active[r];
			}
			std::fprintf(stderr, "round %3d: T %.9f take %.3e moved %.3e quanta, best %.3e gas %d liquid %d solids %zu matter %.6e tau %.3e\n", out.rounds, kelvin, take, moved, best, gas, liquid,
					there, matter, tau);
			if (out.rounds % 20 == 0 || out.rounds <= 3) {
				for (size_t r = 0; r < reacting; ++r) {
					if (active[r]) {
						std::fprintf(stderr, "    %-26s m %.6e step %+.3e\n", std::string(def[r]->id).c_str(), m[r], step[r]);
					}
				}
			}
		}
		// At rest: a full step that moved nothing by a tenth of a quantum (REST). Or as near as the numbers come: where
		// an amount hangs on a small difference of large ones (the steam of a cell at its boiling point, by its
		// enthalpy), the steps stop falling at a share of a quantum and two rounds no better than the best are rest.
		if (take < 1.0) {
			// (Stage 321) a part step at the numbers' floor, no better than the best, is no progress either: rounds that
			// take a part, then a whole, about the same fraction of a quantum come to rest as two whole ones do
			stale = moved < 2.0 && moved > 0.5 * best ? stale + 1 : 0;
			crawled = take < 1e-3 ? crawled + 1 : 0;
			if (crawled >= CRAWL) {
				// (Stage 1345) a cell held at the activity model's edge whose hold pulls the other way is let go only at rest,
				// and rounds of part steps never come to it (separate's dried dish: held from its first round, x at the
				// edge -45 from its third, each round taking 5e-4 of its step to the last): let go once, the rounds go on
				// from there, and the exit is as it was after. (Once in the whole of chem_tests: that dish)
				if (bound && x[edge] < 0.0 && !released) {
					released = true;
					bound = false;
					crawled = 0;
					best = INFINITY;
					paired = false;
					stale = 0;
					phases_from = out.rounds;
					continue;
				}
				out.why = "the rounds take next to nothing of their steps";
				return out;
			}
			continue;
		}
		crawled = 0;
		if (!std::isfinite(moved)) {
			paired = false; // (a solid used up: the species are others)
		}
		if (moved > REST) {
			stale = moved < 2.0 && moved > 0.5 * best ? stale + 1 : 0;
			best = std::min(best, moved);
			if (stale < 2) {
				continue;
			}
		}
		// at rest: a solid that is not there and would form joins, the one furthest past its saturation
		size_t forms = reacting;
		double furthest = 1e-9;
		for (size_t r = 0; r < reacting; ++r) {
			if (solid[r] && !active[r]) {
				double past = -g[r];
				for (size_t j = 0; j < c; ++j) {
					past += x[j] * cm[j][r];
				}
				if (past > furthest) {
					furthest = past;
					forms = r;
				}
			}
		}
		if (forms < reacting) {
			active[forms] = 1;
			phases_from = out.rounds;
			best = INFINITY;
			paired = false;
			stale = 0;
			// (Stage 1345) and the range's hold judged again with its phases: let go where it pulls the other way. A
			// film held at the edge, its salt joining to crystallize, kept its ions there with its water fixed (the dry
			// solve's): the rounds crawled to nothing of their steps
			bound = bound && !(x[edge] < 0.0);
			continue;
		}
		// the range: let go where what holds the cell at its edge would pull the other way
		if (bound && x[edge] < 0.0) {
			bound = false;
			phases_from = out.rounds;
			best = INFINITY;
			paired = false;
			stale = 0;
			continue;
		}
		// a liquid where the cell is dry: one would form pure, at activity 1 (the furthest past its saturation); what
		// dissolves in it can then be there
		if (!liquid) {
			forms = reacting;
			furthest = 1e-9;
			for (size_t r = 0; r < reacting; ++r) {
				if (def[r]->phase == Phase::Liquid) {
					double past = -g[r];
					for (size_t j = 0; j < c; ++j) {
						past += x[j] * cm[j][r];
					}
					if (past > furthest) {
						furthest = past;
						forms = r;
					}
				}
			}
			if (forms < reacting && dried) {
				out.why = "a liquid would form";
				return out;
			}
			if (forms < reacting) {
				liquid = true;
				phases_from = out.rounds;
				solvent = def[forms]->dissolves;
				paired = false;
				for (size_t r = 0; r < reacting; ++r) {
					if (!solid[r] && !active[r] && mixture_there(*def[r])) {
						active[r] = 1;
						// (the liquid that forms a quantum, so that what dissolves in it starts dilute)
						out.quanta[at[r]] = r == forms ? 1.0 : SEED;
					}
				}
				continue;
			}
		}
		// a gas where the cell holds none: it forms where the gases that could be there would together press harder
		// than the cell's pressure, each at its share
		if (!gas) {
			const double ln_ratio = log(room_pressure / P_STANDARD);
			double together = 0.0;
			for (size_t r = 0; r < reacting; ++r) {
				if (def[r]->phase == Phase::Gas) {
					double past = -g[r] - ln_ratio;
					for (size_t j = 0; j < c; ++j) {
						past += x[j] * cm[j][r];
					}
					step[r] = past < 700.0 ? exp(past) : exp(700.0); // (its share of the pressure, were it there)
					together += step[r];
				}
			}
			if (together > 1.0 + 1e-9) {
				gas = true;
				phases_from = out.rounds;
				paired = false;
				for (size_t r = 0; r < reacting; ++r) {
					if (def[r]->phase == Phase::Gas) {
						active[r] = 1;
						out.quanta[at[r]] = std::max(SEED, 1e-3 * step[r] / together);
					}
				}
				continue;
			}
		}
		out.converged = true;
		out.bounded = bound;
		// what is left: each reaction's affinity over RT where its solids are there, each component's imbalance
		for (const std::vector<std::pair<size_t, int>> &terms : plan.terms) {
			double sum = 0.0;
			bool whole = true;
			for (const auto &[r, nu] : terms) {
				whole = whole && active[r];
				sum += static_cast<double>(nu) * g[r];
			}
			if (whole) {
				out.affinity = std::max(out.affinity, std::fabs(sum));
			}
		}
		for (size_t j = 0; j < c; ++j) {
			double held = 0.0;
			for (size_t r = 0; r < reacting; ++r) {
				held += cm[j][r] * out.quanta[at[r]] * MOL_PER_QUANTUM;
			}
			out.imbalance = std::max(out.imbalance, std::fabs(held - balance[j]) / (matter > 0.0 ? matter : 1.0));
		}
		return out;
	}
	out.why = out.rounds > ROUNDS_MOST ? "no rest in " + std::to_string(ROUNDS_MOST) + " rounds"
									   : "no rest in " + std::to_string(ROUNDS) + " rounds of the same phases";
	return out;
}

Settling EquilibriumSolver::settle(const SpeciesTable &table, const CellState &cell, const CellMeta *meta) {
	return settled(table, cell, meta, false);
}

Settling EquilibriumSolver::settle_by_slopes(const SpeciesTable &table, const CellState &cell, const CellMeta *meta) {
	return settled(table, cell, meta, true);
}

Settling EquilibriumSolver::settled(const SpeciesTable &table, const CellState &cell, const CellMeta *meta, bool slopes) {
	Settling out;
	out.after = cell;
	// (Stage 428) a layer at its head: its pressure and each condensed species' potential with it
	const double head = meta != nullptr && meta->layer && !meta->reservoir ? meta->head : 0.0;
	const double room = meta != nullptr ? (head != 0.0 ? meta->room + head : meta->room) : P_ATMOSPHERE;
	const auto solve_of = [&](const CellState &of, const std::vector<char> *fixed) { return slopes ? solve(table, of, meta, fixed) : open(table, of, room, fixed, head); };
	out.solve = solve_of(cell, nullptr);
	if (!out.solve.converged) {
		out.why = out.solve.why;
		return out;
	}
	// the reactions that can go and what they conserve, as the solve had them (of the cell as it stands)
	const std::shared_ptr<const Plan> kept = plan_of(table, cell);
	if (kept->live.empty()) {
		out.solved = true;
		return out; // (nothing can go: at rest)
	}
	const Components &comp = kept->comp;
	const size_t reacting = comp.species.size();
	const auto count = static_cast<size_t>(table.species_count());
	// A solve's answer made whole, from the state it was solved from: `amounts` (every species') takes the reacting
	// species' whole amounts, `own` marks the species that are a conserved sum's own.
	// The conserved sums in the basis of the species the solve leaves most of: each of those in one sum alone. Every
	// other species is rounded to its nearest whole amount, and each sum's own species takes what keeps the sum,
	// exactly: whole where the sums' numbers are (they are where the reactions reach every point: Stage 150).
	const auto make_whole = [&table](const Plan &plan, const CellState &from, const Equilibrium &solve, SparseCounts &amounts, std::vector<char> &own, std::string &why) {
		const Components &of = plan.comp;
		const size_t n = of.species.size(), c = of.conserved.size();
		std::vector<double> solved(n);
		for (size_t r = 0; r < n; ++r) {
			solved[r] = solve.quanta[plan.at[r]];
		}
		// Each sum's own species is the one the answer holds most of (in_basis), so what it takes up of the others'
		// rounding is nothing to it: a large amount is known no nearer than a few quanta (a part in 1e13 of it), and
		// a small one made by difference from it would be that error whole (two quanta of a solid that cannot be,
		// from a gas of 1e14: the sweeps). A sum's numbers are then fractions where its own species holds several of
		// another (a dimer's sum led by the dimer: its monomer by halves): each sum is kept in whole numbers `cm`
		// over a divisor, and the others are rounded so that every sum divides (below).
		std::vector<size_t> leads, order;
		std::vector<std::vector<int64_t>> cm(c, std::vector<int64_t>(n, 0));
		std::vector<int64_t> divisor(c, 1);
		order_of(solved, order);
		bool led = false;
		{
			const std::vector<std::vector<double>> real = in_basis(of.conserved, order, &leads);
			led = leads.size() == c;
			for (size_t j = 0; j < c && led; ++j) {
				int64_t found = 0;
				for (int64_t d = 1; d <= 360 && found == 0; ++d) {
					bool whole_row = true;
					for (size_t r = 0; r < n && whole_row; ++r) {
						const double x = real[j][r] * static_cast<double>(d);
						whole_row = std::fabs(x - std::round(x)) < 1e-9 && std::fabs(x) < 1e9;
					}
					found = whole_row ? d : 0;
				}
				led = found != 0;
				divisor[j] = led ? found : 1;
				for (size_t r = 0; r < n && led; ++r) {
					cm[j][r] = static_cast<int64_t>(std::llround(real[j][r] * static_cast<double>(found)));
				}
			}
		}
		std::vector<char> leading(n, 0);
		std::vector<int64_t> whole(n, 0);
		// each sum's own species takes what keeps the sum: false where a sum does not divide, or passes an amount's range
		const auto keep_sums = [&](std::vector<int64_t> &to, std::string &reason) {
			for (size_t j = 0; j < c; ++j) {
				const size_t lead = leads[j];
				bool fits = !mul_overflows(divisor[j], from.amount[plan.at[lead]]);
				int64_t sum = fits ? divisor[j] * from.amount[plan.at[lead]] : 0;
				for (size_t r = 0; r < n && fits; ++r) {
					const int64_t k = cm[j][r];
					if (r == lead || k == 0) {
						continue;
					}
					const int64_t change = from.amount[plan.at[r]] - to[r]; // (two amounts: no overflow)
					fits = !mul_overflows(k, change) && !add_overflows(sum, k * change);
					if (fits) {
						sum += k * change;
					}
				}
				if (!fits) {
					reason = "a conserved sum passes the range of an amount";
					return false;
				}
				if (sum % divisor[j] != 0) {
					reason = "a conserved sum does not divide among whole amounts";
					return false;
				}
				if (sum < 0) {
					reason = "a species would be under nought by the rounding of the others: " + std::string(table.species(of.species[lead]).id);
					return false;
				}
				to[lead] = sum / divisor[j];
			}
			return true;
		};
		const auto round_others = [&] {
			std::fill(leading.begin(), leading.end(), 0);
			for (const size_t r : leads) {
				leading[r] = 1;
			}
			for (size_t r = 0; r < n; ++r) {
				whole[r] = !leading[r] && solved[r] > 0.0 ? std::llround(solved[r]) : 0;
			}
			// A cell held at the edge of the activity model's range is rounded to the range's side of it: each
			// species to the whole amount that takes the ionic strength's measure down (its own weight, and what
			// its sums' own species then give back). Rounded to the nearest, the cell could stand a quantum past the
			// edge, where nothing holds it (within_range) and it is no state of rest.
			if (solve.bounded) {
				for (size_t r = 0; r < n; ++r) {
					// (an amount that is whole already, nought among them, is that: a liquid that has gone leaves no quantum)
					if (leading[r] || !(solved[r] > 0.0) || std::fabs(solved[r] - std::round(solved[r])) < 1e-6) {
						continue;
					}
					double weight = plan.range[r];
					for (size_t j = 0; j < c; ++j) {
						weight -= static_cast<double>(cm[j][r]) / static_cast<double>(divisor[j]) * plan.range[leads[j]];
					}
					if (weight > 0.0) {
						whole[r] = static_cast<int64_t>(std::floor(solved[r]));
					} else if (weight < 0.0) {
						whole[r] = static_cast<int64_t>(std::ceil(solved[r]));
					}
				}
			}
		};
		if (led) {
			round_others();
			// Every sum must divide. What a sum has over its divisor (of the others' changes, each times its number
			// in the sum) is taken away by rounding one of its species the other way: the one that is then nearest
			// its own amount, among those that leave no other sum worse.
			const auto over = [&](size_t j, const std::vector<int64_t> &to) {
				const int64_t d = divisor[j];
				int64_t sum = 0;
				for (size_t r = 0; r < n; ++r) {
					if (r != leads[j] && cm[j][r] != 0) {
						sum = (sum + (cm[j][r] % d) * ((from.amount[plan.at[r]] - to[r]) % d)) % d;
					}
				}
				return ((sum % d) + d) % d;
			};
			const auto unkept = [&](const std::vector<int64_t> &to) {
				int rows = 0;
				for (size_t j = 0; j < c; ++j) {
					rows += divisor[j] > 1 && over(j, to) != 0;
				}
				return rows;
			};
			for (int pass = 0; pass < 64 && led; ++pass) {
				const int now = unkept(whole);
				if (now == 0) {
					break;
				}
				size_t best = n;
				int64_t way = 0;
				int fewest = now;
				double least = INFINITY;
				// (Stage 1532) A species neither the cell nor the answer holds, but for a trace no part of a quantum (an amount
				// known by its logarithm is never nought: permanganate of 1e-27 quanta beside iron(II)), is rounded up only
				// where no species there brings a sum nearer: its quantum stands against its whole affinity (invariant T1)
				for (const bool traces : { false, true }) {
					for (size_t r = 0; r < n; ++r) {
						// (a species the answer holds none of, and the cell none, is not there to be rounded)
						if (leading[r] || !(solved[r] > (traces ? 0.0 : TRACE_QUANTA) || from.amount[plan.at[r]] > 0)) {
							continue;
						}
						for (const int64_t d : { int64_t{ 1 }, int64_t{ -1 }, int64_t{ 2 }, int64_t{ -2 }, int64_t{ 3 }, int64_t{ -3 } }) {
							if (whole[r] + d < 0) {
								continue;
							}
							whole[r] += d;
							const int left = unkept(whole);
							whole[r] -= d;
							const double then = std::fabs(static_cast<double>(whole[r] + d) - solved[r]);
							if (left < fewest || (left == fewest && left < now && then < least)) {
								fewest = left;
								least = then;
								best = r;
								way = d;
							}
						}
					}
					if (best != n) {
						break;
					}
				}
				if (best == n) {
					led = false; // (no rounding of one species brings a sum nearer dividing)
				} else {
					whole[best] += way;
				}
			}
			std::string unused;
			led = led && unkept(whole) == 0 && keep_sums(whole, unused);
		}
		if (!led) {
			// (where the sums' own species cannot all be the largest: a basis of whole numbers by exchange, a species
			// that stands in a sum with a fraction leading it in the larger one's place)
			if (!whole_basis(of.conserved, solved, cm, leads)) {
				why = "the conserved sums have no basis of whole numbers among the species";
				return false;
			}
			std::fill(divisor.begin(), divisor.end(), 1);
			round_others();
			if (!keep_sums(whole, why)) {
				return false;
			}
		}
		// A dissolved species needs a liquid (invariant X2), and the last of a solvent has activity nought: it never
		// leaves, and the answer holds some share of a quantum of it. Made whole that is nought, so where the cell
		// would hold a dissolved species and no liquid that dissolves, the liquid the answer holds most of keeps a
		// quantum (as the step's own settling leaves it one).
		{
			const auto dry = [&] {
				int64_t solvent = 0, dissolved = 0;
				std::vector<char> reacts(from.amount.size(), 0);
				for (size_t r = 0; r < n; ++r) {
					reacts[plan.at[r]] = 1;
					const SpeciesDef &def = table.species(of.species[r]);
					solvent += def.phase == Phase::Liquid && def.dissolves ? whole[r] : 0;
					dissolved += def.phase == Phase::Aqueous ? whole[r] : 0;
				}
				for (size_t s = from.amount.first(); s < from.amount.size(); s = from.amount.after(s)) {
					if (!reacts[s] && from.amount[s] > 0) {
						const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
						solvent += def.phase == Phase::Liquid && def.dissolves && !def.wall ? 1 : 0;
						dissolved += def.phase == Phase::Aqueous ? 1 : 0;
					}
				}
				return dissolved > 0 && solvent == 0;
			};
			if (dry()) {
				size_t keeps = n;
				for (size_t r = 0; r < n; ++r) {
					const SpeciesDef &def = table.species(of.species[r]);
					if (!leading[r] && def.phase == Phase::Liquid && def.dissolves && solved[r] > 0.0 && (keeps == n || solved[r] > solved[keeps])) {
						keeps = r;
					}
				}
				if (keeps < n) {
					whole[keeps] = 1;
				}
				if (keeps == n || !keep_sums(whole, why) || dry()) {
					why = "a dissolved species would be left with no liquid";
					return false;
				}
			}
		}
		// A sum of small species alone has a small one for its own (a film of solution's charge, kept by its hydrogen
		// ions: none in the answer, three by the others' rounding). Where a sum's own species stands a quantum or
		// more from the solve's amount, the species of its sum whose rounding was nearest the other way is rounded
		// that way instead, while one can be without standing a quantum from its own.
		for (int pass = 0; pass < 64; ++pass) {
			size_t worst = c;
			double far = 1.0 - 1e-9;
			for (size_t j = 0; j < c; ++j) {
				// (of a species a quantum is something to: SMALL. A large one's amount is known no nearer than that)
				const double off = std::fabs(static_cast<double>(whole[leads[j]]) - solved[leads[j]]);
				if (off > far && whole[leads[j]] < SMALL) {
					far = off;
					worst = j;
				}
			}
			if (worst == c) {
				break;
			}
			const double off = static_cast<double>(whole[leads[worst]]) - solved[leads[worst]];
			size_t best = n;
			int64_t way = 0;
			double least = 1.0;
			for (size_t r = 0; r < n; ++r) {
				const double k = static_cast<double>(cm[worst][r]) / static_cast<double>(divisor[worst]);
				if (leading[r] || k == 0.0) {
					continue;
				}
				for (const int64_t d : { int64_t{ 1 }, int64_t{ -1 } }) {
					// (the sum's own species then changes by -k d)
					if (!(std::fabs(off - k * static_cast<double>(d)) < std::fabs(off)) || whole[r] + d < 0) {
						continue;
					}
					const double then = std::fabs(static_cast<double>(whole[r] + d) - solved[r]);
					if (then < least) {
						least = then;
						best = r;
						way = d;
					}
				}
			}
			if (best == n) {
				break;
			}
			std::vector<int64_t> tried = whole;
			tried[best] += way;
			std::string unused;
			if (!keep_sums(tried, unused)) {
				break;
			}
			whole = tried;
		}
		// (Stage 162) The edge again, by the measure that judges it. The solve stands at the range's edge as near as its
		// numbers come (a part in 1e13 of an amount), and rounding to the range's side gains a fraction of a quantum
		// of each species: a flask of copper sulfate boiled down stood 0.004 of a quantum of water past the edge,
		// where nothing holds a cell and P1 asks the whole of the evaporation of it. So the whole state's ionic
		// strength is read as P1 and the step read it (cell_mixtures), and while it is past the most, the species
		// that takes the measure down furthest goes one quantum further that way.
		if (solve.bounded) {
			const auto past = [&](const std::vector<int64_t> &to) {
				CellState made = from;
				for (size_t r = 0; r < n; ++r) {
					made.amount[plan.at[r]] = to[r];
				}
				return cell_mixtures(table, made).ionic > MOST_IONIC_STRENGTH;
			};
			for (int pass = 0; pass < 16 && past(whole); ++pass) {
				size_t best = n;
				int64_t way = 0;
				double most = 0.0;
				for (size_t r = 0; r < n; ++r) {
					if (leading[r] || !(solved[r] > 0.0)) {
						continue;
					}
					double weight = plan.range[r];
					for (size_t j = 0; j < c; ++j) {
						weight -= static_cast<double>(cm[j][r]) / static_cast<double>(divisor[j]) * plan.range[leads[j]];
					}
					const int64_t d = weight > 0.0 ? -1 : 1;
					if (weight == 0.0 || whole[r] + d < 0 || !(std::fabs(weight) > most)) {
						continue;
					}
					std::vector<int64_t> tried = whole;
					tried[r] += d;
					std::string unused;
					if (keep_sums(tried, unused)) {
						most = std::fabs(weight);
						best = r;
						way = d;
					}
				}
				if (best == n) {
					break;
				}
				whole[best] += way;
				std::string unused;
				keep_sums(whole, unused);
			}
			if (past(whole)) {
				why = "the whole state stands past the activity model's range";
				return false;
			}
		}
		for (size_t r = 0; r < n; ++r) {
			amounts[plan.at[r]] = whole[r];
			own[plan.at[r]] = leading[r];
		}
		return true;
	};
	SparseCounts amounts(cell.amount);
	amounts.resize(count, 0);
	std::vector<char> own(count, 0);
	if (!make_whole(*kept, cell, out.solve, amounts, own, out.why)) {
		return out;
	}
	// The second tier. Rounding a species moves the others' activities by a part in their mixture's amount: nothing
	// to a species that answers by its own amount, but a mixture's main species (a liquid that is nearly all the
	// liquid there is, a gas that is nearly all the gas) answers through its partner elsewhere, and where the
	// mixture is small beside that partner (a film of water under a flask of its vapour, a quantum of something
	// dissolved in it) the balance between them stands thousands of quanta from where the real answer had it. So
	// with every other species held at its whole amount, each mixture's main species and the sums' own are solved
	// again and made whole: what is left unrounded then is a species' own.
	{
		size_t gas_most = count, liquid_most = count;
		for (size_t s = amounts.first(); s < count; s = amounts.after(s)) {
			const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
			if (def.wall || amounts[s] <= 0) {
				continue;
			}
			if (def.phase == Phase::Gas && (gas_most == count || amounts[s] > amounts[gas_most])) {
				gas_most = s;
			} else if (def.phase == Phase::Liquid && (liquid_most == count || amounts[s] > amounts[liquid_most])) {
				liquid_most = s;
			}
		}
		std::vector<char> fixed(count, 0);
		bool any = false;
		for (size_t r = 0; r < reacting; ++r) {
			const size_t s = kept->at[r];
			if (own[s]) {
				continue;
			}
			if (s == gas_most || s == liquid_most) {
				any = true;
			} else {
				fixed[s] = 1;
			}
		}
		if (any) {
			CellState first = cell;
			first.amount = amounts;
			const std::shared_ptr<const Plan> second = plan_of(table, first, &fixed);
			if (!second->live.empty() && second->why.empty()) {
				const Equilibrium again = solve_of(first, &fixed);
				SparseCounts finer = amounts;
				std::vector<char> theirs(count, 0);
				std::string why;
				if (again.converged && make_whole(*second, first, again, finer, theirs, why)) {
					amounts = finer;
					out.solve.rounds += again.rounds;
					out.solve.bounded = out.solve.bounded || again.bounded;
				}
			}
		}
	}
	{
		CellState whole = cell;
		whole.amount = amounts;
		if (dry_solute(table, whole)) { // (the second tier's, or the give-back's: the first is held above)
			out.why = "a dissolved species would be left with no liquid";
			return out;
		}
	}
	out.solved = true;
	bool differs = false;
	for (size_t s = either_from(out.after.amount, amounts, 0); s < count && s < out.after.amount.size(); s = either_from(out.after.amount, amounts, s + 1)) {
		differs = differs || out.after.amount[s] != amounts[s];
		out.after.amount[s] = amounts[s];
	}
	if (!differs) {
		return out;
	}
	// a solid that appears comes as its grains (as the step's settling makes a precipitate), one that goes has none
	if (out.after.particles.size() == out.after.amount.size()) {
		for (size_t r = 0; r < reacting; ++r) {
			const auto s = static_cast<size_t>(comp.species[r].index);
			const SpeciesDef &def = table.species(comp.species[r]);
			if (def.phase != Phase::Solid) {
				continue;
			}
			if (out.after.amount[s] == 0) {
				out.after.particles[s] = 0;
			} else if (cell.amount[s] == 0 || out.after.particles[s] == 0) {
				double grains = 1.0;
				if (def.grain > 0.0 && def.molar_volume > 0.0) {
					const double volume = static_cast<double>(out.after.amount[s]) * MOL_PER_QUANTUM * def.molar_volume;
					grains = volume / (0.5235987755982988 * def.grain * def.grain * def.grain);
				}
				out.after.particles[s] = grains < 1.0 ? 1 : grains < 1e15 ? static_cast<int64_t>(grains) : 1000000000000000;
			}
		}
	}
	// Taken unless the cell stands at the whole state already, as near as the solve can tell: no species differing by
	// more than two quanta, nor by any where two quanta are more than a millionth of it. (A cell at its boiling point
	// has its steam by a small difference of large numbers, and two solves of it differ by a quantum or two of ten
	// to the thirteenth: no difference. A quantum of a species there are three of is one: several such, each a
	// quantum from its whole amount, left three hydrogen ions where none belong, and a reaction that could go.)
	// Not asked of the two states' entropies: a large cell's is known to a part in 1e16, more than a move of a few
	// quanta gains it, and the difference of two such is noise. The solve's answer is the state of most entropy the
	// cell can reach, and invariant T1 holds each move taken to that, within its own tolerance.
	const Thermal was = thermal_state(table, cell, meta), is = thermal_state(table, out.after, meta);
	if (!was.defined || !is.defined) {
		out.solved = false;
		out.why = "the whole state has no temperature";
		out.after = cell;
		return out;
	}
	out.entropy = entropy(table, cell, was.temperature, meta);
	out.gained = entropy(table, out.after, is.temperature, meta) - out.entropy; // (for a look: not what decides)
	// A cell past the activity model's range (its ionic strength over the most the model is held to) is brought to the
	// range's edge by the solve: a move against its entropy, where it is one. Not taken: the cell is left to the
	// step's own settling, which holds what would take it further and moves nothing back.
	if (out.solve.bounded && out.gained < -(1e-9 + 8e-16 * std::fabs(out.entropy))) {
		out.solved = false;
		out.why = "the edge of the activity model's range is of less entropy than the cell";
		out.after = cell;
		return out;
	}
	out.moved = false;
	for (size_t q = either_from(cell.amount, amounts, 0); q < count && q < cell.amount.size() && !out.moved; q = either_from(cell.amount, amounts, q + 1)) {
		const int64_t change = amounts[q] - cell.amount[q];
		out.moved = change > 2 || change < -2 || (change != 0 && amounts[q] < SMALL);
	}
	if (!out.moved) {
		out.after = cell;
		return out;
	}
	// the change as extents of the independent reactions: from the change at their own species, made whole, and held
	// to the whole change
	const auto rank = static_cast<size_t>(comp.rank);
	if (kept->pivots.size() == rank) {
		std::vector<int64_t> left(reacting, 0);
		for (size_t r = 0; r < reacting; ++r) {
			left[r] = amounts[kept->at[r]] - cell.amount[kept->at[r]];
		}
		const std::vector<int64_t> change = left;
		out.exact = true;
		for (size_t k = 0; k < rank; ++k) {
			double extent = 0.0;
			for (size_t j = 0; j < rank; ++j) {
				extent += static_cast<double>(change[kept->pivots[j]]) * kept->extents[j * rank + k];
			}
			const int64_t xi = std::llround(extent);
			if (xi == 0) {
				continue;
			}
			const size_t reaction = comp.independent[k];
			out.extents.emplace_back(kept->live[reaction], xi);
			for (const auto &[r, nu] : kept->terms[reaction]) {
				if (mul_overflows(xi, nu) || add_overflows(left[r], -(xi * nu))) {
					out.exact = false;
				} else {
					left[r] -= xi * nu;
				}
			}
		}
		out.exact = out.exact && std::all_of(left.begin(), left.end(), [](int64_t x) { return x == 0; });
	}
	return out;
}

} // namespace chem
