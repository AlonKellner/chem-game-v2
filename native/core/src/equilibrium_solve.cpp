// A cell's fast equilibrium by the activities' own slopes (Stage 1589, chem/equilibrium.hpp; GAME_SPEC §8, The solve's
// slope; docs/TDD_1589_THE_SOLVER_ALONE.md).
//
// The Gibbs energy's stationary point under what the reactions conserve and the enthalpy: a round is Newton's on
//   g_r + sum_s H_rs dm_s - theta_r tau = sum_j C_jr pi_j   (a mixture's species; a solid's the same with no H)
//   sum_r C_jr (m_r + dm_r) = b_j,   sum_r h_r dm_r + Cp tau = 0
// (a cell whose pressure moves with it, sealed or against its cushion: v_r dP on the potentials' left, - T V_T dP on the
// enthalpy's, and sum_r v_r dm_r + V_T tau = (its cushion's give - V_P) dP; its pressure is each round's own, thermo_detail.hpp)
// with H the mixtures' second derivatives, the activity coefficients' in them. H alone has no inverse (a mixture taken in
// proportion moves none of its potentials): H = D - E M^-1 E^T (thermo_detail.hpp), so with y = M^-1 E^T dm, each
// stratum's change as a share of it, dm = S (C^T pi + E y + theta tau - g), S = D^-1: what is left is a small system in pi, y,
// the solids' changes and tau. y is linear in the amounts, so a mixture can come to nought in a round, as a solid can.
#include "chem/equilibrium.hpp"

#include "chem/math.hpp"
#include "chem/thermo.hpp"

#include "equilibrium_plan.hpp"
#include "thermo_detail.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>

namespace chem {

namespace {

constexpr int ROUNDS = 64, ROUNDS_MOST = 256; // (open()'s: since the phases last changed, and in all)
constexpr int CRAWL = 16;
constexpr double SEED = 1e-9; // quanta: what a species that could be there and is not starts at
constexpr double MAJOR = 1e-8; // a share of its mixture over which a species is no trace
constexpr double REST = 0.1; // quanta: a full round that moves no species by this is rest
constexpr double SPENT = 1e-15; // the part of a solid a round leaves that is only its numbers' rounding
constexpr double THINNER = 0.99; // the most of itself a stratum that stays loses in a round
constexpr double OUTGROWN = 20.0; // a mixture gains this many times the reacting matter in a round at most (a hydrate's water: 10)
constexpr double LAST = 1e-6; // the least share of a stratum a round leaves, where others of its mixture stay

// d = P L U in place, n by n, `turns` each step's pivot row; false: d has no inverse
bool factor(std::vector<double> &d, std::vector<size_t> &turns, size_t n) {
	turns.resize(n);
	for (size_t k = 0; k < n; ++k) {
		size_t pivot = k;
		for (size_t i = k + 1; i < n; ++i) {
			pivot = std::fabs(d[i * n + k]) > std::fabs(d[pivot * n + k]) ? i : pivot;
		}
		turns[k] = pivot;
		if (!(std::fabs(d[pivot * n + k]) > 1e-14)) {
			return false;
		}
		for (size_t q = 0; q < n && pivot != k; ++q) {
			std::swap(d[k * n + q], d[pivot * n + q]);
		}
		for (size_t i = k + 1; i < n; ++i) {
			const double by = d[i * n + k] /= d[k * n + k];
			for (size_t q = k + 1; q < n && by != 0.0; ++q) {
				d[i * n + q] -= by * d[k * n + q];
			}
		}
	}
	return true;
}

// d x = b, by its factor: the answer in b
void answer(const std::vector<double> &d, const std::vector<size_t> &turns, size_t n, std::vector<double> &b) {
	for (size_t k = 0; k < n; ++k) { // (the rows' whole order first: the factor's lower part was turned with them)
		std::swap(b[k], b[turns[k]]);
	}
	for (size_t i = 0; i < n; ++i) {
		for (size_t q = 0; q < i; ++q) {
			b[i] -= d[i * n + q] * b[q];
		}
	}
	for (size_t i = n; i-- > 0;) {
		for (size_t q = i + 1; q < n; ++q) {
			b[i] -= d[i * n + q] * b[q];
		}
		b[i] /= d[i * n + i];
	}
}

constexpr int SOLUTION_ROUNDS = 80; // a solution's best composition: its activities found again at most
constexpr double SOLUTION_CHANGE = 1.0; // and each solute's logarithm moving by so much at most

// (Stage 1593, GAME_SPEC §8, The solve's slope: a solution that forms) Whether a solution of a liquid that is not there
// would stand beside what is, at the round's potentials `x` (over RT, of the sums `cm`) and standard ones `g`; `trial`, each
// species' amount to one of its liquid. At a composition m (a mole of liquid's) the Gibbs energy of forming it is
// sum m_i (g_i + ln a_i - sum_j x_j cm_ji); a sum that nothing there holds has no potential yet, and must be nought in it.
bool solution_over(const SpeciesTable &table, const Components &comp, const std::vector<std::vector<double>> &cm, const std::vector<char> &active, const std::vector<const SpeciesDef *> &def,
		const std::vector<size_t> &at, const std::vector<double> &x, const std::vector<double> &g, double kelvin, const std::vector<double> &range, std::vector<double> &trial) {
	const size_t reacting = comp.species.size();
	std::vector<size_t> solutes, unheld;
	for (size_t r = 0; r < reacting; ++r) {
		if (def[r]->phase == Phase::Aqueous) {
			solutes.push_back(r);
		}
	}
	for (size_t j = 0; j < cm.size(); ++j) {
		bool held = false;
		for (size_t r = 0; r < reacting && !held; ++r) {
			held = active[r] && cm[j][r] != 0.0;
		}
		if (!held) {
			unheld.push_back(j);
		}
	}
	if (solutes.empty()) {
		return false;
	}
	const size_t f = unheld.size(), n = solutes.size();
	std::vector<double> quanta(static_cast<size_t>(table.species_count()), 0.0), ln_activity(quanta.size(), 0.0), ln_m(n), wants(n), y(f), a, b;
	std::vector<detail::Presence> presence(quanta.size(), detail::Presence::Present);
	const auto pull = [&](size_t r) { // what its parts have where they are, less its own standard
		double sum = -g[r];
		for (size_t j = 0; j < cm.size(); ++j) {
			sum += x[j] * cm[j][r];
		}
		return sum;
	};
	for (size_t w = 0; w < reacting; ++w) {
		if (def[w]->phase != Phase::Liquid || !def[w]->dissolves || active[w]) {
			continue;
		}
		constexpr double MOST_LN = 3.0; // (e^3 of a solute to one of its liquid: past any solution)
		std::fill(y.begin(), y.end(), 0.0);
		std::fill(ln_activity.begin(), ln_activity.end(), 0.0);
		std::vector<double> gamma(n, 0.0); // ln of its activity over its amount to the liquid's
		std::vector<double> was(n, 0.0); // the last round's change asked, each solute's
		double over = -1.0, before = 0.0, last_moved = 0.0, part = 0.5; // (part: how much of the change is taken: less where it turns about)
		for (int round = 0; round < SOLUTION_ROUNDS; ++round) {
			// the composition at these activities: the unheld sums' potentials make the sum of m_i e^(y N_i) least (convex)
			for (int turn = 0; turn < 200; ++turn) {
				a.assign(f * f, 0.0);
				b.assign(f, 0.0);
				for (size_t k = 0; k < n; ++k) {
					wants[k] = pull(solutes[k]) - gamma[k];
					for (size_t u = 0; u < f; ++u) {
						wants[k] += y[u] * cm[unheld[u]][solutes[k]];
					}
					const double m = exp(std::clamp(wants[k], -300.0, 300.0)); // (as far as it goes: a bound here would hide its slope)
					for (size_t u = 0; u < f; ++u) {
						b[u] -= m * cm[unheld[u]][solutes[k]];
						for (size_t v = 0; v < f; ++v) {
							a[u * f + v] += m * cm[unheld[u]][solutes[k]] * cm[unheld[v]][solutes[k]];
						}
					}
				}
				double most = 0.0;
				for (size_t u = 0; u < f; ++u) {
					b[u] -= cm[unheld[u]][w];
					a[u * f + u] += a[u * f + u] * 1e-12 + 1e-140;
				}
				if (f > 0 && !detail::eliminate(a, b, f)) {
					return false;
				}
				for (const double step : b) {
					most = std::max(most, std::fabs(step));
				}
				for (size_t u = 0; u < f; ++u) {
					y[u] += b[u] * std::min(1.0, 2.0 / std::max(most, 1e-300));
				}
				if (most < 1e-10) {
					break;
				}
			}
			double moved = 0.0, ionic = range[w], same = 0.0;
			for (size_t k = 0; k < n && round > 0; ++k) {
				same += exp(ln_m[k]) * was[k] * (std::clamp(wants[k], -60.0, MOST_LN) - ln_m[k]);
			}
			part = same < 0.0 ? 0.5 * part : std::min(1.2 * part, 1.0);
			for (size_t k = 0; k < n; ++k) {
				const double to = std::clamp(wants[k], -60.0, MOST_LN), change = round == 0 ? 0.0 : to - ln_m[k];
				ln_m[k] = round == 0 ? to : ln_m[k] + std::clamp(part * change, -SOLUTION_CHANGE, SOLUTION_CHANGE);
				was[k] = change;
				moved = std::max(moved, to > -59.0 ? std::fabs(change) : 0.0);
				ionic += range[solutes[k]] * exp(ln_m[k]);
			}
			// (past the activities' range: the same solutes, as strong as they may be)
			const double down = ionic > 0.0 ? log(-range[w] / (ionic - range[w])) : 0.0;
			std::fill(quanta.begin(), quanta.end(), 0.0);
			constexpr double PART = 1e12; // (quanta of the liquid: a mole)
			quanta[at[w]] = PART;
			for (size_t k = 0; k < n; ++k) {
				quanta[at[solutes[k]]] = PART * exp(ln_m[k] + down);
			}
			detail::activities(table, quanta, 1.0, kelvin, ln_activity, presence);
			if (presence[at[w]] != detail::Presence::Present) {
				return false;
			}
			over = pull(w) - ln_activity[at[w]];
			for (size_t u = 0; u < f; ++u) {
				over += y[u] * cm[unheld[u]][w];
			}
			for (size_t k = 0; k < n; ++k) {
				const double lna = ln_activity[at[solutes[k]]];
				gamma[k] = lna - (ln_m[k] + down);
				double own = pull(solutes[k]) - lna;
				for (size_t u = 0; u < f; ++u) {
					own += y[u] * cm[unheld[u]][solutes[k]];
				}
				over += exp(ln_m[k] + down) * own;
			}
			// (`over` is least there: a thousandth off in the composition is a millionth in it)
			const bool rest = round > 0 && (moved < 1e-5 || (down < 0.0 && std::fabs(over - before) < 1e-9 && std::fabs(moved - last_moved) < 1e-3));
			last_moved = moved;
			before = over;
			if (rest) {
				break;
			}
		}
		if (over > 1e-9) {
			std::fill(trial.begin(), trial.end(), 0.0);
			trial[w] = 1.0;
			for (const size_t r : solutes) {
				trial[r] = quanta[at[r]] / quanta[at[w]];
			}
			return true;
		}
	}
	return false;
}

} // namespace

Equilibrium EquilibriumSolver::solve(const SpeciesTable &table, const CellState &cell, const CellMeta *meta, const std::vector<char> *fixed) {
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
	const std::vector<size_t> &maybe = plan.held, &at = plan.at;
	detail::Held standing;
	standing.meta = meta;
	const double head = meta != nullptr && meta->layer && !meta->reservoir ? meta->head : 0.0;
	const double energy = static_cast<double>(cell.energy) * JOULE_PER_QUANTUM;
	out.live = static_cast<int>(plan.live.size());
	const auto refuse = [&](std::string why) {
		out.why = std::move(why);
		return out;
	};
	// the species' own sums, n Hf and n Cp
	const auto own_sums = [&](double &formation, double &capacity) {
		formation = capacity = 0.0;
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
	double formation = 0.0, capacity = 0.0;
	if (const Thermal thermal = thermal_state(table, cell, meta); thermal.defined && thermal.temperature > 0.0) {
		out.temperature = thermal.temperature;
		out.pressure = thermal.pressure;
	} else {
		return refuse("the cell has no temperature");
	}
	if (plan.live.empty()) {
		out.converged = true;
		return out;
	}
	if (!plan.comp.ok || !plan.why.empty()) {
		return refuse(plan.why);
	}
	const Components &comp = plan.comp;
	out.rank = comp.rank;
	out.components = static_cast<int>(comp.conserved.size());
	const size_t reacting = comp.species.size(), c = comp.conserved.size();
	const std::vector<char> &solid = plan.solid;
	bool gas = plan.gas, liquid = plan.liquid, solvent = plan.solvent;
	std::vector<const SpeciesDef *> def(reacting);
	std::vector<char> active(reacting, 0);
	std::vector<double> balance(c, 0.0), start(reacting, 0.0), m(reacting, 0.0);
	const auto in_solution = [&](size_t r) { return def[r]->phase == Phase::Liquid || def[r]->phase == Phase::Aqueous; };
	const auto mixture_there = [&](size_t r) { return (def[r]->phase == Phase::Gas && gas) || (def[r]->phase == Phase::Liquid && liquid) || (def[r]->phase == Phase::Aqueous && solvent); };
	const auto wake = [&] { // what a mixture there could hold and has none of begins as a trace
		for (size_t r = 0; r < reacting; ++r) {
			if (!solid[r] && !active[r] && mixture_there(r)) {
				active[r] = 1;
				out.quanta[at[r]] = out.quanta[at[r]] > 0.0 ? out.quanta[at[r]] : SEED;
			}
		}
	};
	for (size_t r = 0; r < reacting; ++r) {
		def[r] = &table.species(comp.species[r]);
		start[r] = out.quanta[at[r]] * MOL_PER_QUANTUM;
		active[r] = solid[r] && start[r] > 0.0;
	}
	wake();
	// what takes no part and is in a mixture: with any, that mixture stays
	bool gas_stays = false, solution_stays = false;
	double range_apart = 0.0; // (open()'s: its part of how far past the activities' range the cell stands)
	for (const size_t s : maybe) {
		const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (plan.reacts[s] || !(out.quanta[s] > 0.0) || d.wall) {
			continue;
		}
		gas_stays = gas_stays || d.phase == Phase::Gas;
		solution_stays = solution_stays || d.phase == Phase::Liquid || d.phase == Phase::Aqueous;
		if (d.phase == Phase::Liquid) {
			range_apart -= d.dissolves ? MOST_IONIC_STRENGTH * d.solvent_weight * out.quanta[s] * MOL_PER_QUANTUM : 0.0;
		}
		for (const IonCount &ion : d.ions) {
			if (d.phase == Phase::Aqueous && ion.count > 0) {
				const auto z = static_cast<double>(table.solution().ions[static_cast<size_t>(ion.ion)].charge);
				range_apart += 0.5 / 0.018015 * z * z * static_cast<double>(ion.count) * out.quanta[s] * MOL_PER_QUANTUM;
			}
		}
	}

	std::vector<double> trial(reacting, 0.0); // (a solution that would form: each species' amount to its liquid's)
	std::vector<double> ln_activity(count, 0.0), excess_enthalpy(count, 0.0), g(reacting), h(reacting), theta(reacting), takes(reacting), step(reacting), grows(reacting), a, x, d, b, root;
	std::vector<detail::Presence> presence(count, detail::Presence::Present);
	std::vector<std::vector<double>> cm;
	std::vector<size_t> order, ordered, in_it, members, leads, turns; // (leads: each sum's own species; turns: the rows' order in D's factor)
	Liquids strata;
	detail::SolutionBend bend;
	bool bound = false;
	double best = std::numeric_limits<double>::infinity();
	int stale = 0, crawled = 0, phases_from = 0, unstable = 0;
	const bool trace = std::getenv("CHEM_EQ_TRACE") != nullptr;
	const auto changed = [&] { // the phases are others: the rounds are counted anew
		phases_from = out.rounds;
		best = std::numeric_limits<double>::infinity();
		stale = 0;
	};
	for (out.rounds = 1; out.rounds <= ROUNDS_MOST && out.rounds - phases_from <= ROUNDS; ++out.rounds) {
		if (!own_sums(formation, capacity)) {
			return refuse("the cell has no temperature");
		}
		detail::Heat heat{ energy, formation, capacity };
		const detail::Totals sums = detail::activities(table, out.quanta, 1.0, heat, ln_activity, presence, excess_enthalpy, maybe, at, &strata, &standing);
		if (!heat.defined) {
			return refuse("the cell has no temperature");
		}
		const double kelvin = heat.kelvin, rt = GAS_CONSTANT * kelvin;
		out.temperature = kelvin;
		out.pressure = standing.pressure;
		for (size_t r = 0; r < reacting; ++r) {
			m[r] = out.quanta[at[r]] * MOL_PER_QUANTUM;
		}
		detail::order_of(m, ordered);
		if (ordered != order) {
			leads.clear();
			cm = detail::in_basis(comp.conserved, ordered, &leads);
			order = ordered;
		}
		for (size_t j = 0; j < c; ++j) {
			balance[j] = 0.0;
			for (size_t r = 0; r < reacting; ++r) {
				balance[j] += cm[j][r] * start[r];
			}
		}
		// a sum whose last holder went with its mixture is a solid's that can hold it
		bool came = false;
		for (size_t j = 0; j < c && !came; ++j) {
			bool held = std::fabs(balance[j]) < 0.5 * MOL_PER_QUANTUM;
			size_t can = reacting;
			for (size_t r = 0; r < reacting && !held; ++r) {
				held = active[r] && cm[j][r] != 0.0;
				can = can == reacting && solid[r] && cm[j][r] * balance[j] > 0.0 ? r : can;
			}
			if (!held && can == reacting) {
				return refuse("what was dissolved has no solid to be");
			}
			if (!held) {
				active[can] = 1;
				out.quanta[at[can]] = balance[j] / cm[j][can] / MOL_PER_QUANTUM;
				came = true;
			}
		}
		if (came) {
			changed();
			continue;
		}
		// (Stage 1593) a sum of nought that only ones of one sign could hold has none of them: hydrogen chloride over a dry
		// salt, with nothing there to take its other half (a trace would halve for ever)
		for (size_t j = 0; j < c; ++j) {
			bool up = false, down = false;
			for (size_t r = 0; r < reacting; ++r) {
				up = up || (active[r] && cm[j][r] > 0.0);
				down = down || (active[r] && cm[j][r] < 0.0);
			}
			if (up == down || std::fabs(balance[j]) >= 0.5 * MOL_PER_QUANTUM) {
				continue;
			}
			for (size_t r = 0; r < reacting; ++r) {
				if (active[r] && !solid[r] && cm[j][r] != 0.0) {
					active[r] = 0;
					out.quanta[at[r]] = 0.0;
					came = true;
				}
			}
		}
		if (came) {
			changed();
			continue;
		}
		double matter = 0.0, whole = 0.0, beyond = range_apart; // (matter: the mixtures'; whole: the solids' with it)
		in_it.clear(); // the mixtures' species that are there
		members.clear();
		size_t solids = 0;
		for (size_t r = 0; r < reacting; ++r) {
			const SpeciesDef &sp = *def[r];
			const double standard = sp.hf + sp.cp * (kelvin - T0);
			g[r] = (standard - kelvin * (sp.s0 + sp.cp * log(kelvin / T0))) / rt;
			if (standing.over != 0.0) {
				g[r] += potential_over(table, sp, kelvin, standing.over, standing.mixing[at[r]]) / rt;
			}
			takes[r] = standing.volume[at[r]] * P_STANDARD / rt;
			h[r] = standard + (solid[r] ? 0.0 : excess_enthalpy[at[r]]);
			theta[r] = h[r] / (rt * kelvin);
			solids += solid[r] && active[r];
			whole += m[r];
			if (solid[r] || !active[r]) {
				continue;
			}
			if (presence[at[r]] != detail::Presence::Present) {
				return refuse("no activity for " + std::string(sp.id));
			}
			g[r] += ln_activity[at[r]];
			matter += m[r];
			beyond += plan.range[r] * m[r];
			in_it.push_back(r);
			if (in_solution(r)) {
				members.push_back(at[r]);
			}
		}
		if (!bound && beyond > 0.0) {
			bound = true;
			changed();
		}
		// each stratum's place among the unknowns: the gas's, then the solution's
		const size_t n_in = in_it.size(), n_sol = members.size(), gases = gas && n_in > n_sol ? 1 : 0;
		// S = R (R D R)^-1 R, R the amounts' roots: the scaled D is near one, whatever a trace's is. By the exact slope; where
		// the step it gives is not one the entropy rises along (a mixture not stable the way the reactions could take it), by
		// the ideal part's, along which it always does
		bool exact = true, found = false;
		size_t kinds = 0, n = 0, last = 0, edge = 0, press = 0;
		const double grows_by = standing.grows * P_STANDARD / rt, gives = standing.gives * P_STANDARD * P_STANDARD / rt; // (the pressure's change in bars, its row over RT)
		for (const bool excess : { true, false }) {
			exact = excess;
			if (n_sol == 0) {
				bend.strata = 0;
			} else {
				detail::solution_bend(table, out.quanta, kelvin, maybe, members, excess, strata, bend);
				d.assign(bend.d.begin(), bend.d.end());
				root.resize(n_sol);
				for (size_t i = 0; i < n_sol; ++i) {
					root[i] = std::sqrt(out.quanta[members[i]]);
				}
				for (size_t i = 0; i < n_sol; ++i) {
					for (size_t k = 0; k < n_sol; ++k) {
						d[i * n_sol + k] *= root[i] * root[k];
					}
				}
				if (!factor(d, turns, n_sol)) {
					continue;
				}
			}
			kinds = gases + bend.strata;
			// the columns a mixture's species answers to: pi, y, (its solids none), the pressure's change, the bound, tau, and
			// its own -g
			n = c + kinds + solids + (standing.moves ? 1 : 0) + (bound ? 1 : 0) + 1;
			last = n - 1;
			edge = last - 1;
			press = c + kinds + solids;
			const size_t wide = n + 1;
			b.assign(n_in * wide, 0.0);
			size_t place = 0;
			for (size_t i = 0; i < n_in; ++i) {
				const size_t r = in_it[i];
				double *row = &b[i * wide];
				for (size_t j = 0; j < c; ++j) {
					row[j] = cm[j][r];
				}
				if (in_solution(r)) {
					for (size_t p = 0; p < bend.strata; ++p) {
						row[c + gases + p] = bend.e[place * bend.strata + p];
					}
					++place;
				} else {
					row[c] = 1.0;
				}
				if (bound) {
					row[edge] = -plan.range[r];
				}
				if (standing.moves) {
					row[press] = -takes[r];
				}
				row[last] = theta[r];
				row[n] = -g[r];
			}
			std::vector<double> column_of, moved_by = b; // S times each column, mol
			place = 0;
			std::vector<size_t> rows_of; // the solution's rows, in its members' order
			for (size_t i = 0; i < n_in; ++i) {
				if (in_solution(in_it[i])) {
					rows_of.push_back(i);
					continue;
				}
				for (size_t k = 0; k < wide; ++k) {
					moved_by[i * wide + k] *= m[in_it[i]];
				}
			}
			for (size_t k = 0; k < wide && n_sol > 0; ++k) {
				column_of.resize(n_sol);
				for (size_t i = 0; i < n_sol; ++i) {
					column_of[i] = moved_by[rows_of[i] * wide + k] * root[i];
				}
				answer(d, turns, n_sol, column_of);
				for (size_t i = 0; i < n_sol; ++i) {
					moved_by[rows_of[i] * wide + k] = column_of[i] * root[i] * MOL_PER_QUANTUM;
				}
			}
			a.assign(n * n, 0.0);
			x.assign(n, 0.0);
			// a row of the system: a weight a species, over what each moves by
			const auto spread = [&](size_t row, size_t i, double weight) {
				for (size_t k = 0; k < n; ++k) {
					a[row * n + k] += weight * moved_by[i * wide + k];
				}
				x[row] -= weight * moved_by[i * wide + n];
			};
			for (size_t j = 0; j < c; ++j) {
				for (size_t i = 0; i < n_in; ++i) {
					if (cm[j][in_it[i]] != 0.0) {
						spread(j, i, cm[j][in_it[i]]);
					}
				}
				double held = 0.0;
				bool any = false;
				size_t column = c + kinds;
				for (size_t r = 0; r < reacting; ++r) {
					held += cm[j][r] * m[r];
					any = any || (active[r] && cm[j][r] != 0.0);
					if (solid[r] && active[r]) {
						a[j * n + column++] += cm[j][r];
					}
				}
				x[j] += balance[j] - held;
				if (!any) { // none of its species is there: its potential is no one's yet
					a[j * n + j] = 1.0;
					x[j] = 0.0;
				}
			}
			for (size_t p = 0; p < kinds; ++p) { // E^T dm = M y
				for (size_t i = 0; i < n_in; ++i) {
					if (b[i * wide + c + p] != 0.0) {
						spread(c + p, i, b[i * wide + c + p]);
					}
				}
				if (p < gases) {
					a[(c + p) * n + c + p] -= sums.gas * MOL_PER_QUANTUM;
				} else {
					for (size_t q = 0; q < bend.strata; ++q) {
						a[(c + p) * n + c + gases + q] -= bend.m[(p - gases) * bend.strata + q] * MOL_PER_QUANTUM;
					}
				}
			}
			size_t place_of = c + kinds;
			for (size_t r = 0; r < reacting; ++r) {
				if (solid[r] && active[r]) {
					for (size_t j = 0; j < c; ++j) {
						a[place_of * n + j] = cm[j][r];
					}
					a[place_of * n + last] = theta[r];
					x[place_of] = g[r];
					a[last * n + place_of] = h[r];
					if (standing.moves) {
						a[place_of * n + press] = -takes[r];
						a[press * n + place_of] = takes[r];
					}
					++place_of;
				}
			}
			for (size_t i = 0; i < n_in; ++i) {
				spread(last, i, h[in_it[i]]);
				if (standing.moves) {
					spread(press, i, takes[in_it[i]]);
				}
				if (bound) {
					spread(edge, i, plan.range[in_it[i]]);
				}
			}
			a[last * n + last] += heat.total_capacity;
			if (standing.moves) { // its volume's row, and its enthalpy's V dP less what its contents take in growing colder
				a[press * n + press] -= gives;
				a[press * n + last] += grows_by;
				a[last * n + press] -= kelvin * standing.grows * P_STANDARD;
			}
			if (bound) {
				x[edge] -= beyond;
			}
			if (!detail::eliminate(a, x, n) || !std::all_of(x.begin(), x.end(), [](double v) { return std::isfinite(v); })) {
				continue;
			}
			// each species' change, mol, and its mixture's share of it (`grows`: y, each stratum's by the species' share there)
			std::fill(step.begin(), step.end(), 0.0);
			std::fill(grows.begin(), grows.end(), 0.0);
			double curve = heat.total_capacity * x[last] * x[last] / (rt * kelvin); // the energy's second derivative along the step, over RT
			if (standing.moves) {
				curve += (gives * x[press] - 2.0 * grows_by * x[last]) * x[press];
			}
			for (size_t i = 0; i < n_in; ++i) {
				double sum = moved_by[i * wide + n], y = 0.0;
				for (size_t k = 0; k < n; ++k) {
					sum += moved_by[i * wide + k] * x[k];
				}
				for (size_t p = 0; p < kinds; ++p) {
					y += b[i * wide + c + p] * x[c + p];
				}
				step[in_it[i]] = sum;
				grows[in_it[i]] = y;
				double pull = b[i * wide + n] - y; // H dm, its own row of it
				for (size_t k = 0; k < n; ++k) {
					pull += b[i * wide + k] * x[k];
				}
				curve += sum * pull;
			}
			found = curve >= 0.0 || !excess;
			if (found) {
				break;
			}
		}
		if (!found) {
			return refuse("the round's system has no answer");
		}
		unstable += !exact;
		size_t column = 0;
		// how much of it: no solid under nought, no mixture under nought, a large species' share by at most e^2 in a round, a
		// trace to at most a ten-thousandth of the matter
		double take = 1.0, most = 0.0;
		bool gone = false;
		column = c + kinds;
		for (size_t r = 0; r < reacting; ++r) {
			if (solid[r] && active[r]) {
				step[r] = x[column++];
				if (step[r] < 0.0 && !(m[r] > 0.0)) {
					active[r] = 0;
					gone = true;
				} else if (m[r] + take * step[r] < 0.0) {
					take = m[r] / -step[r];
				}
			}
		}
		if (gone) {
			changed();
			continue; // (the round again without it)
		}
		// a mixture that comes to nought within the step goes there, and is no more; a stratum of one that stays (something in it
		// takes no part, or another stratum of it is left) goes to a hundredth of itself at most
		bool gas_goes = false, solution_goes = false;
		double gas_by = 0.0, solution_most = -std::numeric_limits<double>::infinity(), solution_least = 0.0; // (by its species: a stratum
		// just coming or going may hold less than a quantum, and what it does is nothing to any of them)
		for (const size_t r : in_it) {
			if (in_solution(r)) {
				solution_most = std::max(solution_most, grows[r]);
				solution_least = std::min(solution_least, grows[r]);
			} else {
				gas_by = grows[r];
			}
			// (nor does a mixture grow past what the cell's matter could make of it)
			if (grows[r] * take * m[r] > OUTGROWN * whole) {
				take = OUTGROWN * whole / (grows[r] * m[r]);
			}
		}
		if (gases == 1 && gas_by * take < -THINNER) {
			take = (gas_stays ? THINNER : std::min(1.0, -gas_by)) / -gas_by;
			gas_goes = !gas_stays && gas_by <= -1.0;
		}
		if (n_sol > 0 && solution_least * take < -THINNER) {
			solution_goes = !solution_stays && solution_most * take <= -1.0;
			// (nor does one whose solutes would have nowhere to be, no gas nor solid that could hold a sum of theirs)
			for (size_t j = 0; j < c && solution_goes; ++j) {
				bool kept_by = std::fabs(balance[j]) < 0.5 * MOL_PER_QUANTUM;
				for (size_t r = 0; r < reacting && !kept_by; ++r) {
					kept_by = cm[j][r] != 0.0 && (solid[r] ? cm[j][r] * balance[j] > 0.0 : active[r] && !in_solution(r));
				}
				solution_goes = kept_by;
			}
			take = solution_goes ? 1.0 / -solution_most : THINNER / -solution_least;
			gas_goes = false;
		}
		const bool thinned = take < 1.0;
		// a species' share of its mixture moves by what its own change is over the mixture's, of the amount the round leaves
		// (Stage 890) a dissolved species' against its solvent: the whole solution's, where a water film had merged into an
		// oil, let five solutes grow to 16 times their water (separating_funnel's step 14), and the rounds went to 441 K
		const auto of_mixture = [&](size_t r) {
			return (def[r]->phase == Phase::Aqueous && sums.solvent > 0.0 ? sums.solvent : in_solution(r) ? sums.liquid + sums.dissolved : sums.gas) * MOL_PER_QUANTUM;
		};
		const auto turn = [&](size_t r) { return (step[r] / m[r] - grows[r]) / std::max(1.0, 1.0 + take * grows[r]); };
		// A large species that falls does so by a power of e, by e^2 in a round at most, and one that grows by its change as it
		// is, so that the balances hold what the round gives them; a trace grows by a power of e, to a ten-thousandth of its
		// mixture at most, and holds no other back
		for (const size_t r : in_it) {
			if (m[r] > MAJOR * of_mixture(r)) {
				most = std::max(most, -turn(r));
			}
		}
		if (most * take > 2.0) {
			take = 2.0 / most;
			gas_goes = solution_goes = false;
		}
		// (A species that holds the most of a conserved sum has its amount by the sum: its change is linear in it, and the sum's
		// potential moves by the logarithm of what it comes to, not by the change's share; every other holder follows that)
		std::vector<double> over_of(leads.size(), 0.0);
		for (size_t j = 0; j < leads.size(); ++j) {
			const size_t r = leads[j];
			// (a sum that comes to nought, the charge's, is no one's to hold: its ions pull against one another)
			if (!solid[r] && active[r] && balance[j] > 0.5 * MOL_PER_QUANTUM && m[r] + take * step[r] < 2.0 * balance[j]) {
				const double by = take * turn(r);
				over_of[j] = by > -0.9 ? by - log(1.0 + by) : -0.9 - log(0.1);
			}
		}
		const auto becomes = [&](size_t r) {
			const double mixture = std::max(1.0 + take * grows[r], LAST);
			double by = take * turn(r);
			for (size_t j = 0; j < leads.size(); ++j) {
				by -= cm[j][r] != 0.0 ? cm[j][r] * over_of[j] : 0.0;
			}
			if (by <= 0.0) {
				return mixture * exp(std::max(by, -30.0));
			}
			const double room = std::max(log(1e-4 * of_mixture(r) / (m[r] * mixture)), 0.0);
			// (Stage 1593: a trace comes to that level in a round and to twice it at most, however large its share's change: that
			// is a change of next to nothing; a seed of 1e-21 mol asked to be 1e-15 had been made twelve moles)
			return mixture * (by <= room ? exp(by) : exp(room) * (1.0 + (room > 0.0 ? std::min(by - room, 1.0) : by)));
		};
		double moved = 0.0;
		for (size_t r = 0; r < reacting; ++r) {
			double &q = out.quanta[at[r]];
			if (solid[r] && active[r]) {
				const double now = m[r] + take * step[r];
				moved = std::max(moved, std::fabs(step[r]) / MOL_PER_QUANTUM);
				const bool spent = step[r] < 0.0 && !(now > SPENT * m[r]);
				q = now > 0.0 && !spent ? now / MOL_PER_QUANTUM : 0.0;
				if (spent) {
					active[r] = 0;
					changed();
					gone = true;
				}
			} else if (!solid[r] && active[r]) {
				moved = std::max(moved, std::fabs(step[r]) / m[r] * std::max(q, 1e4));
				if (in_solution(r) ? solution_goes : gas_goes) {
					q = 0.0;
					active[r] = 0;
				} else {
					q *= becomes(r);
				}
			}
		}
		if (trace) {
			std::fprintf(stderr, "solve %3d: T %.9f take %.3e moved %.3e quanta, gas %d liquid %d strata %zu solids %zu exact %d bound %d matter %.6e tau %.3e\n", out.rounds, kelvin, take, moved, gas,
					liquid, bend.strata, solids, exact, bound, matter, x[last]);
			for (size_t r = 0; r < reacting && (out.rounds % 10 == 0 || out.rounds <= 4); ++r) {
				if (active[r]) {
					std::fprintf(stderr, "    %-26s m %.6e step %+.3e grows %+.3e\n", std::string(def[r]->id).c_str(), m[r], step[r], grows[r]);
				}
			}
		}
		if (gas_goes || solution_goes) {
			gas = gas && !gas_goes;
			liquid = liquid && !solution_goes;
			solvent = solvent && !solution_goes;
			changed();
			continue;
		}
		if (gone) {
			continue;
		}
		if (take < 1.0) {
			stale = moved < 2.0 && moved > 0.5 * best ? stale + 1 : 0;
			crawled = take < 1e-3 && !thinned ? crawled + 1 : 0;
			if (crawled >= CRAWL) {
				return refuse("the rounds take next to nothing of their steps");
			}
			continue;
		}
		crawled = 0;
		if (moved > REST) {
			stale = moved < 2.0 && moved > 0.5 * best ? stale + 1 : 0;
			best = std::min(best, moved);
			if (stale < 2) {
				continue;
			}
		}
		// at rest: a phase that is not there and would form joins, the one furthest past where it could stand
		const auto past = [&](size_t r) {
			double sum = -g[r];
			for (size_t j = 0; j < c; ++j) {
				sum += x[j] * cm[j][r];
			}
			return sum;
		};
		// (Stage 1593: a solid that needs a sum nothing there holds cannot form alone, and has no potential to be judged by)
		std::vector<char> unheld(c, 1);
		for (size_t j = 0; j < c; ++j) {
			for (size_t r = 0; r < reacting && unheld[j]; ++r) {
				unheld[j] = !(active[r] && cm[j][r] != 0.0);
			}
		}
		const auto can_form = [&](size_t r) {
			for (size_t j = 0; j < c; ++j) {
				if (unheld[j] && cm[j][r] != 0.0) {
					return false;
				}
			}
			return true;
		};
		size_t forms = reacting;
		double furthest = 1e-9;
		for (size_t r = 0; r < reacting; ++r) {
			if (!active[r] && (solid[r] || (!liquid && def[r]->phase == Phase::Liquid)) && can_form(r) && past(r) > furthest) {
				furthest = past(r);
				forms = r;
			}
		}
		if (forms < reacting) {
			if (!solid[forms]) { // a liquid, pure: what dissolves in it can then be there
				liquid = true;
				solvent = def[forms]->dissolves;
				out.quanta[at[forms]] = std::min(1.0, 1e-3 * whole / MOL_PER_QUANTUM); // (a quantum, or a little of what is there)
				wake();
			}
			active[forms] = 1;
			wake();
			changed();
			continue;
		}
		// (Stage 1593) no liquid, and none that could stand pure: a solution may, its liquid held down by what it dissolves
		// (a salt that takes up the air's water). What stands is the composition of the least Gibbs energy over what its parts
		// have where they are: each solute's activity the one its potential there asks, a sum nothing yet holds (the charge
		// among them) nought in it, its potential y the solution's own
		if (!liquid && solution_over(table, comp, cm, active, def, at, x, g, kelvin, plan.range, trial)) {
			liquid = solvent = true;
			const double some = std::min(1.0, 1e-3 * whole / MOL_PER_QUANTUM); // (as a pure liquid's)
			for (size_t r = 0; r < reacting; ++r) {
				if (!solid[r] && in_solution(r)) {
					active[r] = 1;
					out.quanta[at[r]] = std::max(some * trial[r], SEED);
				}
			}
			wake();
			changed();
			continue;
		}
		if (bound && x[edge] < 0.0) {
			bound = false;
			changed();
			continue;
		}
		if (!gas) { // where the gases that could be there would together press harder than the cell's pressure
			const double presses = (standing.pressure + head) / P_STANDARD;
			double together = 0.0;
			for (size_t r = 0; r < reacting; ++r) {
				if (def[r]->phase == Phase::Gas) {
					step[r] = exp(std::min(past(r), 700.0));
					together += step[r];
				}
			}
			if (trace) {
				std::fprintf(stderr, "solve: no gas: a void of %.3e m^3, the gases would press %.3e of %.3e bar\n", standing.empty, together, presses);
			}
			// (into a void: as much as fills it at what it presses, however little, and none where a trace would be more than that;
			// else a quantum, to grow)
			const double fills = standing.empty > 0.0 ? together * P_STANDARD * standing.empty / rt / MOL_PER_QUANTUM : 1.0;
			if (together > presses * (1.0 + 1e-9) && fills > SEED) {
				gas = true;
				for (size_t r = 0; r < reacting; ++r) {
					if (def[r]->phase == Phase::Gas) {
						active[r] = 1;
						out.quanta[at[r]] = std::max(SEED, fills * step[r] / together);
					}
				}
				changed();
				continue;
			}
		}
		out.converged = true;
		out.bounded = bound;
		for (const std::vector<std::pair<size_t, int>> &terms : plan.terms) {
			double sum = 0.0;
			bool there = true;
			for (const auto &[r, nu] : terms) {
				there = there && active[r];
				sum += static_cast<double>(nu) * g[r];
			}
			out.affinity = there ? std::max(out.affinity, std::fabs(sum)) : out.affinity;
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
	out.why = "no rest in " + std::to_string(out.rounds > ROUNDS_MOST ? ROUNDS_MOST : ROUNDS) + " rounds" + (unstable > 0 ? " (" + std::to_string(unstable) + " by the ideal slope)" : "");
	return out;
}

} // namespace chem
