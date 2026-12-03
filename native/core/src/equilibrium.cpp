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

#include "thermo_detail.hpp"

#include <algorithm>
#include <cmath>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace chem {

namespace {

constexpr int ROUNDS = 200;
constexpr double SEED = 1e-9; // quanta: what a species that could be there and is not starts at
constexpr double MAJOR = 1e-8; // a share of the reacting matter over which a species is no trace
enum Sum : size_t { GAS = 0, SOLVENT = 1, LIQUID = 2, DISSOLVED = 3, SUMS = 4 };

// a x = b by elimination, each row over its largest entry first and the largest pivot of a column taken; false
// where a column has none. The answer in b.
bool solve(std::vector<double> &a, std::vector<double> &b, size_t n) {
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
std::vector<std::vector<double>> in_basis(const std::vector<std::vector<int64_t>> &conserved, const std::vector<double> &amount, std::vector<size_t> *leads = nullptr) {
	const size_t c = conserved.size(), n = c > 0 ? conserved[0].size() : 0;
	std::vector<std::vector<double>> out(c, std::vector<double>(n, 0.0));
	for (size_t j = 0; j < c; ++j) {
		for (size_t r = 0; r < n; ++r) {
			out[j][r] = static_cast<double>(conserved[j][r]);
		}
	}
	std::vector<size_t> order(n);
	for (size_t r = 0; r < n; ++r) {
		order[r] = r;
	}
	std::stable_sort(order.begin(), order.end(), [&](size_t p, size_t q) { return amount[p] > amount[q]; });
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

// The conserved sums in a basis in which they are of whole numbers: in_basis's (the species there is most of), and
// where a species stands in a sum with a fraction (the sum's own species holds two of it: a dimer leading its
// monomer's sum), that species leads the sum in its place, until none does. false where some fraction is left.
bool whole_basis(const std::vector<std::vector<int64_t>> &conserved, const std::vector<double> &amount, std::vector<std::vector<int64_t>> &out, std::vector<size_t> &leads) {
	leads.clear();
	std::vector<std::vector<double>> cm = in_basis(conserved, amount, &leads);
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
std::vector<Reaction> live_of(const SpeciesTable &table, std::span<const Reaction> fast, const std::vector<double> &quanta, bool &gas, bool &liquid, bool &solvent) {
	const size_t count = quanta.size();
	gas = liquid = solvent = false;
	std::vector<char> possible(count, 0);
	for (size_t s = 0; s < count; ++s) {
		const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (quanta[s] > 0.0 && !def.wall) {
			possible[s] = 1;
			gas = gas || def.phase == Phase::Gas;
			liquid = liquid || def.phase == Phase::Liquid;
			solvent = solvent || (def.phase == Phase::Liquid && def.dissolves);
		}
	}
	std::vector<char> lives(fast.size(), 0);
	for (bool more = true; more;) {
		more = false;
		for (size_t r = 0; r < fast.size(); ++r) {
			if (lives[r]) {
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
				}
			}
		}
	}
	std::vector<Reaction> live;
	for (size_t r = 0; r < fast.size(); ++r) {
		if (lives[r]) {
			live.push_back(fast[r]);
		}
	}
	return live;
}

} // namespace

Equilibrium equilibrium_open(const SpeciesTable &table, std::span<const Reaction> fast, const CellState &cell, double room_pressure) {
	Equilibrium out;
	const auto count = static_cast<size_t>(table.species_count());
	out.quanta.assign(count, 0.0);
	for (size_t s = 0; s < count && s < cell.amount.size(); ++s) {
		out.quanta[s] = static_cast<double>(cell.amount[s]);
	}
	const double energy = static_cast<double>(cell.energy) * JOULE_PER_QUANTUM;
	// the cell's temperature by its enthalpy (thermal_state's, of real amounts), and its heat capacity
	const auto temperature = [&](double &kelvin, double &capacity) {
		double formation = 0.0;
		capacity = 0.0;
		for (size_t s = 0; s < count; ++s) {
			if (out.quanta[s] > 0.0) {
				const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
				if (!def.has_thermo) {
					return false;
				}
				formation += out.quanta[s] * MOL_PER_QUANTUM * def.hf;
				capacity += out.quanta[s] * MOL_PER_QUANTUM * def.cp;
			}
		}
		kelvin = capacity > 0.0 ? T0 + (energy - formation) / capacity : 0.0;
		return capacity > 0.0 && kelvin > 0.0;
	};
	double kelvin = 0.0, capacity = 0.0;
	if (!temperature(kelvin, capacity)) {
		out.why = "the cell has no temperature";
		return out;
	}
	out.temperature = kelvin;

	// what can be there: what is, and what the reactions that can go would make of it
	bool gas = false, liquid = false, solvent = false;
	const std::vector<Reaction> live = live_of(table, fast, out.quanta, gas, liquid, solvent);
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
	const Components comp = components_of(live);
	if (!comp.ok) {
		out.why = "the reactions' components could not be found";
		return out;
	}
	out.rank = comp.rank;
	out.components = static_cast<int>(comp.conserved.size());
	const size_t reacting = comp.species.size(), c = comp.conserved.size();

	// the reacting species: a solid, or one of a mixture (its amount by its logarithm)
	std::vector<size_t> at(reacting);
	std::vector<const SpeciesDef *> def(reacting);
	std::vector<char> solid(reacting, 0), active(reacting, 0);
	std::vector<double> balance(c, 0.0), start(reacting, 0.0); // what each component holds, mol: kept; each species' amount as it began
	for (size_t r = 0; r < reacting; ++r) {
		at[r] = static_cast<size_t>(comp.species[r].index);
		def[r] = &table.species(comp.species[r]);
		solid[r] = def[r]->phase == Phase::Solid;
		if (def[r]->phase == Phase::Aqueous) {
			int particles = 0;
			for (const IonCount &ion : def[r]->ions) {
				particles += ion.count > 0 ? ion.count : 0;
			}
			if (particles != 1) {
				out.why = "a dissolved species of several particles reacts: " + std::string(def[r]->id);
				return out;
			}
		}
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

	std::vector<double> ln_activity(count, 0.0), g(reacting), h(reacting), theta(reacting), m(reacting), step(reacting);
	std::vector<detail::Presence> presence(count, detail::Presence::Present);
	std::vector<std::array<double, SUMS>> k(reacting), w(reacting);
	std::vector<double> a, x;
	std::vector<size_t> column(reacting, 0);
	// The activity model's range (GAME_SPEC §10; within_range): the ionic strength by every liquid, at most
	// MOST_IONIC_STRENGTH: 0.5 S_K sum z^2 n_ion <= MOST sum n_liquid. A species' weight in what must stay under
	// nought, `past`: an ion's 0.5 S_K z^2, a liquid's -MOST. Held only where the balance without it would pass it,
	// by a multiplier of its own (`bound`).
	constexpr double S_K = 1.0 / 0.018015;
	std::vector<double> range(reacting, 0.0);
	for (size_t r = 0; r < reacting; ++r) {
		if (def[r]->phase == Phase::Liquid) {
			range[r] = -MOST_IONIC_STRENGTH;
		} else if (def[r]->phase == Phase::Aqueous) {
			for (const IonCount &ion : def[r]->ions) {
				if (ion.count > 0) {
					const auto z = static_cast<double>(table.solution().ions[static_cast<size_t>(ion.ion)].charge);
					range[r] += 0.5 * S_K * z * z * static_cast<double>(ion.count);
				}
			}
		}
	}
	// what of the measure is not the reacting species': the ions and liquids that take no part, mol
	double range_apart = 0.0;
	{
		std::vector<char> reacts(count, 0);
		for (size_t r = 0; r < reacting; ++r) {
			reacts[at[r]] = 1;
		}
		for (size_t s = 0; s < count; ++s) {
			if (reacts[s] || !(out.quanta[s] > 0.0)) {
				continue;
			}
			const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
			if (d.wall) {
				continue;
			}
			if (d.phase == Phase::Liquid) {
				range_apart -= MOST_IONIC_STRENGTH * out.quanta[s] * MOL_PER_QUANTUM;
			} else if (d.phase == Phase::Aqueous) {
				for (const IonCount &ion : d.ions) {
					if (ion.count > 0) {
						const auto z = static_cast<double>(table.solution().ions[static_cast<size_t>(ion.ion)].charge);
						range_apart += 0.5 * S_K * z * z * static_cast<double>(ion.count) * out.quanta[s] * MOL_PER_QUANTUM;
					}
				}
			}
		}
	}
	bool bound = false;
	std::vector<std::vector<double>> cm;
	double best = INFINITY;
	int stale = 0;
	const bool trace = std::getenv("CHEM_EQ_TRACE") != nullptr; // (a look at the rounds, while the solve is made)
	for (out.rounds = 1; out.rounds <= ROUNDS; ++out.rounds) {
		if (!temperature(kelvin, capacity)) {
			out.why = "the cell has no temperature";
			return out;
		}
		out.temperature = kelvin;
		const detail::Totals sums = detail::activities(table, out.quanta, room_pressure / P_STANDARD, ln_activity, presence);
		const double rt = GAS_CONSTANT * kelvin;
		const std::array<double, SUMS> total = { sums.gas * MOL_PER_QUANTUM, sums.solvent * MOL_PER_QUANTUM, sums.liquid * MOL_PER_QUANTUM, sums.dissolved * MOL_PER_QUANTUM };
		double matter = 0.0; // the reacting mixtures' matter, mol
		size_t solids = 0;
		for (size_t r = 0; r < reacting; ++r) {
			m[r] = out.quanta[at[r]] * MOL_PER_QUANTUM;
		}
		cm = in_basis(comp.conserved, m);
		for (size_t j = 0; j < c; ++j) {
			balance[j] = 0.0;
			for (size_t r = 0; r < reacting; ++r) {
				balance[j] += cm[j][r] * start[r];
			}
		}
		for (size_t r = 0; r < reacting; ++r) {
			const SpeciesDef &d = *def[r];
			h[r] = d.hf + d.cp * (kelvin - T0);
			theta[r] = h[r] / (GAS_CONSTANT * kelvin * kelvin);
			g[r] = (h[r] - kelvin * (d.s0 + d.cp * log(kelvin / T0))) / rt;
			k[r] = {};
			w[r] = {};
			if (solid[r]) {
				if (active[r]) {
					column[r] = c + SUMS + solids++;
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
				if (d.dissolves && sums.solvent > 0.0) {
					const double share = d.solvent_weight * sums.dissolved / sums.solvent;
					k[r][SOLVENT] = -share;
					k[r][DISSOLVED] = share;
					w[r][SOLVENT] = d.solvent_weight;
				}
			}
		}
		double beyond = range_apart; // how far past the range the cell stands, mol (under nought: within it)
		for (size_t r = 0; r < reacting; ++r) {
			if (active[r] && !solid[r]) {
				beyond += range[r] * m[r];
			}
		}
		if (!bound && beyond > 0.0) {
			// a round took it past the range (a liquid going with its ions still in it): held from here
			bound = true;
			best = INFINITY;
			stale = 0;
		}
		const size_t n = c + SUMS + solids + (bound ? 1 : 0) + 1, last = n - 1, edge = last - 1; // (edge: the bound's column, where it holds)
		a.assign(n * n, 0.0);
		x.assign(n, 0.0);
		// a row of the system from a weight a species: sum_r weight_r m_r (pi . C_r + K_r . y + theta_r tau) = ... + sum weight_r m_r g_r
		const auto spread = [&](size_t row, size_t r, double weight) {
			const double coef = weight * m[r];
			for (size_t j = 0; j < c; ++j) {
				a[row * n + j] += coef * cm[j][r];
			}
			for (size_t s = 0; s < SUMS; ++s) {
				a[row * n + c + s] += coef * k[r][s];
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
		for (size_t s = 0; s < SUMS; ++s) { // each mixture's sum's change is its species'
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
		if (!solve(a, x, n)) {
			out.why = "the round's system has no answer";
			return out;
		}
		const double tau = x[last];
		// each species' step, and how much of it to take
		double take = 1.0, most = 0.0;
		for (size_t s = 0; s < SUMS; ++s) {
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
			for (size_t s = 0; s < SUMS; ++s) {
				d += k[r][s] * x[c + s];
			}
			step[r] = d;
			if (m[r] > MAJOR * matter) {
				most = std::max(most, std::fabs(d));
			} else if (d > 0.0) {
				// a trace may grow to a ten-thousandth of the matter in a round, no further
				const double room = log(1e-4 * matter / m[r]);
				if (d > room) {
					take = std::min(take, room > 0.0 ? room / d : 1e-3);
				}
			}
		}
		if (gone) {
			continue; // (the round again without it)
		}
		if (most > 2.0) {
			take = std::min(take, 2.0 / most);
		}
		// how far the round moved anything, in quanta (a small amount's step as if it were of ten thousand quanta:
		// what counts of it is its share, to a part in a million)
		double moved = 0.0;
		for (size_t r = 0; r < reacting; ++r) {
			if (solid[r]) {
				if (active[r]) {
					const double now = m[r] + take * step[r];
					moved = std::max(moved, std::fabs(step[r]) / MOL_PER_QUANTUM);
					out.quanta[at[r]] = now > 0.0 ? now / MOL_PER_QUANTUM : 0.0;
					if (!(now > 0.0) && step[r] < 0.0) {
						active[r] = 0; // used up
						moved = INFINITY;
					}
				}
			} else if (active[r]) {
				moved = std::max(moved, std::fabs(step[r]) * std::max(out.quanta[at[r]], 1e4));
				// (a trace falls by thirty powers of e in a round at most: it stays an amount)
				out.quanta[at[r]] *= exp(std::max(take * step[r], -30.0));
			}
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
		// At rest: a full step that moved nothing by a fiftieth of a quantum. Or as near as the numbers come: where
		// an amount hangs on a small difference of large ones (the steam of a cell at its boiling point, by its
		// enthalpy), the steps stop falling at a share of a quantum and two rounds no better than the best are rest.
		if (take < 1.0) {
			stale = 0;
			continue;
		}
		if (moved > 0.02) {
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
			best = INFINITY;
			stale = 0;
			continue;
		}
		// the range: let go where what holds the cell at its edge would pull the other way
		if (bound && x[edge] < 0.0) {
			bound = false;
			best = INFINITY;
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
			if (forms < reacting) {
				liquid = true;
				solvent = def[forms]->dissolves;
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
		for (const Reaction &reaction : live) {
			double sum = 0.0;
			bool whole = true;
			for (const Term &t : reaction.terms()) {
				const auto r = static_cast<size_t>(std::lower_bound(comp.species.begin(), comp.species.end(), t.species, [](SpeciesId p, SpeciesId q) { return p.index < q.index; }) - comp.species.begin());
				whole = whole && active[r];
				sum += static_cast<double>(t.nu) * g[r];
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
	out.why = "no rest in " + std::to_string(ROUNDS) + " rounds";
	return out;
}

Settling settle_open(const SpeciesTable &table, std::span<const Reaction> fast, const CellState &cell, const CellMeta *meta) {
	Settling out;
	out.after = cell;
	out.solve = equilibrium_open(table, fast, cell, meta != nullptr ? meta->room : P_ATMOSPHERE);
	if (!out.solve.converged) {
		out.why = out.solve.why;
		return out;
	}
	const auto count = static_cast<size_t>(table.species_count());
	// the reactions that can go and what they conserve, as the solve had them (of the cell as it stands)
	std::vector<double> before(count, 0.0);
	for (size_t s = 0; s < count && s < cell.amount.size(); ++s) {
		before[s] = static_cast<double>(cell.amount[s]);
	}
	bool gas = false, liquid = false, solvent = false;
	const std::vector<Reaction> live = live_of(table, fast, before, gas, liquid, solvent);
	if (live.empty()) {
		out.solved = true;
		return out; // (nothing can go: at rest)
	}
	const Components comp = components_of(live);
	const size_t reacting = comp.species.size(), c = comp.conserved.size();
	std::vector<double> solved(reacting);
	for (size_t r = 0; r < reacting; ++r) {
		solved[r] = out.solve.quanta[static_cast<size_t>(comp.species[r].index)];
	}
	// The conserved sums in the basis of the species the solve leaves most of: each of those in one sum alone. Every
	// other species is rounded to its nearest whole amount, and each sum's own species takes what keeps the sum,
	// exactly: whole where the sums' numbers are (they are where the reactions reach every point: Stage 150).
	std::vector<size_t> leads;
	std::vector<std::vector<int64_t>> cm;
	if (!whole_basis(comp.conserved, solved, cm, leads)) {
		out.why = "the conserved sums have no basis of whole numbers among the species";
		return out;
	}
	std::vector<char> leading(reacting, 0);
	for (const size_t r : leads) {
		leading[r] = 1;
	}
	std::vector<int64_t> whole(reacting, 0);
	for (size_t r = 0; r < reacting; ++r) {
		if (!leading[r]) {
			whole[r] = solved[r] > 0.0 ? std::llround(solved[r]) : 0;
		}
	}
	for (size_t j = 0; j < c; ++j) {
		const size_t lead = leads[j];
		int64_t sum = cell.amount[static_cast<size_t>(comp.species[lead].index)];
		bool fits = true;
		for (size_t r = 0; r < reacting && fits; ++r) {
			const int64_t k = cm[j][r];
			if (r == lead || k == 0) {
				continue;
			}
			const int64_t change = cell.amount[static_cast<size_t>(comp.species[r].index)] - whole[r]; // (two amounts: no overflow)
			fits = !mul_overflows(k, change) && !add_overflows(sum, k * change);
			if (fits) {
				sum += k * change;
			}
		}
		if (!fits) {
			out.why = "a conserved sum passes the range of an amount";
			return out;
		}
		if (sum < 0) {
			out.why = "a species would be under nought by the rounding of the others: " + std::string(table.species(comp.species[lead]).id);
			return out;
		}
		whole[lead] = sum;
	}
	out.solved = true;
	bool differs = false;
	for (size_t r = 0; r < reacting; ++r) {
		const auto s = static_cast<size_t>(comp.species[r].index);
		differs = differs || out.after.amount[s] != whole[r];
		out.after.amount[s] = whole[r];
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
	// taken only where it is of more entropy than the cell as it stands
	const Thermal was = thermal_state(table, cell, meta), is = thermal_state(table, out.after, meta);
	if (!was.defined || !is.defined) {
		out.solved = false;
		out.why = "the whole state has no temperature";
		out.after = cell;
		return out;
	}
	out.gained = entropy(table, out.after, is.temperature, meta) - entropy(table, cell, was.temperature, meta);
	out.moved = out.gained > 0.0;
	if (!out.moved) {
		out.after = cell;
	}
	return out;
}

} // namespace chem
