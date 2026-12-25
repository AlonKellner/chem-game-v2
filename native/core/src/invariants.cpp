#include "chem/invariants.hpp"

#include "chem/circuit.hpp"

#include "chem/math.hpp"
#include "chem/sim.hpp" // (Stage 697: the blend law, for BL1)
#include "chem/thermo.hpp"

#include <optional>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <cstdlib>
#include <map>

namespace chem {

namespace {

constexpr size_t MAX_MESSAGES = 8; // per check: the first few say enough

std::string text(const char *format, long long a = 0, long long b = 0, long long c = 0, long long d = 0) {
	char buffer[256];
	std::snprintf(buffer, sizeof buffer, format, a, b, c, d);
	return buffer;
}

// wrapping arithmetic: a corrupted trace is compared, never undefined
int64_t wrap_add(int64_t a, int64_t b) {
	return static_cast<int64_t>(static_cast<uint64_t>(a) + static_cast<uint64_t>(b));
}
int64_t wrap_mul(int64_t a, int64_t b) {
	return static_cast<int64_t>(static_cast<uint64_t>(a) * static_cast<uint64_t>(b));
}

bool well_formed(const SpeciesTable &table, const Snapshot &s) {
	for (const CellState &c : s.cells) {
		if (c.amount.size() != static_cast<size_t>(table.species_count())) {
			return false;
		}
	}
	return true;
}

bool well_formed(const SpeciesTable &table, const StepTrace &trace) {
	return trace.before.cells.size() == trace.after.cells.size() && well_formed(table, trace.before) && well_formed(table, trace.after) &&
			(!trace.thermal || trace.meta.size() == trace.after.cells.size());
}

bool finite(double v) {
	return v - v == 0.0;
}

// the cell's kind as the trace has it (null: a trace built without kinds)
const CellMeta *meta_of(const StepTrace &trace, size_t cell) {
	return cell < trace.meta.size() ? &trace.meta[cell] : nullptr;
}

// the cell's kind for a state of the trace: the step's start at its volume then (Stage 79: a piston moved it)
const CellMeta *meta_of(const StepTrace &trace, const Snapshot &state, size_t cell) {
	const CellMeta *meta = meta_of(trace, cell);
	const bool over_moved = cell < trace.over_before.size() && cell < trace.cushion_before.size() && meta != nullptr &&
			(trace.over_before[cell] != meta->over || trace.cushion_before[cell] != meta->cushion);
	if (meta == nullptr || &state != &trace.before || cell >= trace.volume_before.size() || (trace.volume_before[cell] == meta->volume && !over_moved)) {
		return meta;
	}
	thread_local CellMeta before;
	before = *meta;
	before.volume = trace.volume_before[cell];
	if (cell < trace.over_before.size()) {
		before.over = trace.over_before[cell]; // (Stage 88: a layer's pressure and its cushion as the step began)
		before.cushion = cell < trace.cushion_before.size() ? trace.cushion_before[cell] : before.cushion;
	}
	return &before;
}

// A cell's temperature as the trace has it: a reservoir's fixed one, else
// derived from the state. false when it has none.
bool temperature_of(const SpeciesTable &table, const StepTrace &trace, const Snapshot &state, size_t cell, double &kelvin) {
	if (trace.meta[cell].reservoir) {
		kelvin = trace.meta[cell].reservoir_temperature;
		return true;
	}
	const Thermal t = thermal_state(table, state.cells[cell], meta_of(trace, state, cell));
	kelvin = t.temperature;
	return t.defined;
}

// The temperature a cell's volumes are read at (Stage 67: its liquids grow with it): its own, or 25 C where it has
// none (a trace without temperatures, or a cell T3 reports)
double volume_kelvin(const SpeciesTable &table, const StepTrace &trace, size_t cell) {
	double kelvin = T0;
	return trace.thermal && cell < trace.meta.size() && temperature_of(table, trace, trace.after, cell, kelvin) && kelvin > 0.0 ? kelvin : T0;
}

// A cell's temperature and entropy in J/K (a reservoir's, its energy over its temperature; none without a positive
// finite temperature), kept for the cell's slot on each thread
// while its table, state and kind are the same (Stage 68): a step's checks ask the entropy of every cell after it
// (S1), and of each changed cell before and after it (T2), and a cell's state before a step is its state after the
// last. Both are functions of the table, the state and the kind alone, so a kept one is the one computed.
struct Thermo {
	bool t_ok = false, s_ok = false;
	double kelvin = 0.0, s = 0.0;
};
const Thermo &thermo_of(const SpeciesTable &table, const StepTrace &trace, const Snapshot &state, size_t cell) {
	struct Kept {
		const SpeciesTable *table = nullptr;
		CellState state;
		CellMeta meta;
		Thermo thermo;
	};
	thread_local std::vector<Kept> kept;
	if (kept.size() <= cell) {
		kept.resize(cell + 1);
	}
	Kept &k = kept[cell];
	const CellState &now = state.cells[cell];
	const CellMeta &meta = *meta_of(trace, state, cell);
	if (k.table == &table && k.state == now && k.meta == meta) {
		return k.thermo;
	}
	Thermo t;
	t.t_ok = temperature_of(table, trace, state, cell, t.kelvin);
	if (t.t_ok && t.kelvin > 0.0 && finite(t.kelvin)) {
		t.s_ok = true;
		// (Stage 1384) its entropy at the energy it holds, not at what its temperature rounds that to
		t.s = trace.meta[cell].reservoir ? static_cast<double>(now.energy) * JOULE_PER_QUANTUM / t.kelvin
										 : entropy(table, now, t.kelvin, &meta) + heat_unread(table, now, t.kelvin, &meta) / t.kelvin;
	}
	k.table = &table;
	k.state = now;
	k.meta = meta;
	k.thermo = t;
	return k.thermo;
}

// sum of (S_after - S_before) and of |S| over the cells that changed
void entropy_sums(const SpeciesTable &table, const StepTrace &trace, double &change, double &magnitude) {
	change = 0.0;
	magnitude = 0.0;
	for (size_t c = 0; c < trace.after.cells.size(); ++c) {
		if (trace.before.cells[c] == trace.after.cells[c]) {
			continue;
		}
		double before = 0.0, after = 0.0;
		// an empty cell's entropy is none (Stage 47: a column's layer that fills, or empties, in the step)
		// (Stage 95: nor has a tube's void, a span that holds nothing but what the room's pressure gives it: T3's)
		const bool tube = trace.meta[c].tube >= 0;
		const auto none = [tube](const CellState &x) { return std::all_of(x.amount.begin(), x.amount.end(), [](int64_t a) { return a == 0; }) && (x.energy == 0 || tube); };
		const auto entropy_at = [&](const Snapshot &state, double &s) {
			const Thermo &t = thermo_of(table, trace, state, c);
			s = t.s_ok ? t.s : s;
			return t.s_ok;
		};
		const bool was = none(trace.before.cells[c]) || entropy_at(trace.before, before);
		const bool is = none(trace.after.cells[c]) || entropy_at(trace.after, after);
		if (!was || !is) {
			continue; // T3 reports a cell without a temperature
		}
		change += after - before;
		magnitude += (before < 0.0 ? -before : before) + (after < 0.0 ? -after : after);
	}
	// (Stage 508) and what its columns' liquids, warmed, gave up to lift their own weight (Weighed::lift)
	for (const Weighed &x : trace.weighed) {
		change += x.lift;
	}
}

// The step's start, to replay its ledger on: one copy a thread, its buffers kept from step to step, so a checked
// step allocates nothing for it (Stage 68). Copy-assigned, so it is the start exactly.
Snapshot &replay_of(const Snapshot &before) {
	thread_local Snapshot scratch;
	scratch.cells = before.cells;
	return scratch;
}

bool cell_in(const StepTrace &trace, CellId c) {
	return c.index >= 0 && static_cast<size_t>(c.index) < trace.after.cells.size();
}

} // namespace

Totals totals(const SpeciesTable &table, const Snapshot &snapshot) {
	Totals t;
	for (const CellState &cell : snapshot.cells) {
		for (size_t s = cell.amount.first(); s < cell.amount.size() && s < static_cast<size_t>(table.species_count()); s = cell.amount.after(s)) {
			const int64_t n = cell.amount[s];
			if (n == 0) {
				continue; // adds nothing (Stage 68: most species are absent from most cells)
			}
			const SpeciesId id{ static_cast<int32_t>(s) };
			const SpeciesDef &def = table.species(id);
			for (size_t e = 0; e < t.atoms.size(); ++e) {
				t.atoms[e] = wrap_add(t.atoms[e], wrap_mul(n, def.atoms[e]));
			}
			t.charge = wrap_add(t.charge, wrap_mul(n, def.charge));
			t.mass.add(n, table.molar_mass_ug(id));
		}
		t.energy = wrap_add(t.energy, cell.energy);
	}
	return t;
}

Totals plus(const Totals &a, const Totals &b) {
	Totals t;
	for (size_t e = 0; e < t.atoms.size(); ++e) {
		t.atoms[e] = wrap_add(a.atoms[e], b.atoms[e]);
	}
	t.charge = wrap_add(a.charge, b.charge);
	t.energy = wrap_add(a.energy, b.energy);
	t.mass.hi = wrap_add(a.mass.hi, b.mass.hi);
	t.mass.lo = a.mass.lo + b.mass.lo; // (each under 2^32: no overflow)
	t.mass.hi = wrap_add(t.mass.hi, t.mass.lo >> 32);
	t.mass.lo &= 0xffffffff;
	return t;
}

Totals minus(const Totals &a, const Totals &b) {
	Totals t;
	for (size_t e = 0; e < t.atoms.size(); ++e) {
		t.atoms[e] = wrap_add(a.atoms[e], wrap_mul(b.atoms[e], -1));
	}
	t.charge = wrap_add(a.charge, wrap_mul(b.charge, -1));
	t.energy = wrap_add(a.energy, wrap_mul(b.energy, -1));
	t.mass.hi = wrap_add(a.mass.hi, wrap_mul(b.mass.hi, -1));
	t.mass.lo = a.mass.lo - b.mass.lo; // (each in [0, 2^32): a borrow at most)
	if (t.mass.lo < 0) {
		t.mass.lo += 4294967296LL;
		t.mass.hi = wrap_add(t.mass.hi, -1);
	}
	return t;
}

Violations check_C9(const Totals &start, const Totals &supplied, const Totals &retired, const Totals &now) {
	Violations out;
	const Totals expected = minus(plus(start, supplied), retired);
	for (size_t e = 0; e < now.atoms.size(); ++e) {
		if (now.atoms[e] != expected.atoms[e]) {
			out.push_back(text("C9: element %lld: %lld quanta of atoms, where its start, what was supplied and what was retired make %lld", static_cast<long long>(e),
					static_cast<long long>(now.atoms[e]), static_cast<long long>(expected.atoms[e])));
		}
	}
	if (!(now.mass == expected.mass)) {
		char buffer[200];
		std::snprintf(buffer, sizeof buffer, "C9: the mass is %.12g g, where its start, what was supplied and what was retired make %.12g g", now.mass.grams(), expected.mass.grams());
		out.push_back(buffer);
	}
	if (now.charge != expected.charge) {
		out.push_back(text("C9: the charge is %lld quanta, where its ledger makes %lld", static_cast<long long>(now.charge), static_cast<long long>(expected.charge)));
	}
	if (now.energy != expected.energy) {
		out.push_back(text("C9: the energy is %lld quanta, where its ledger makes %lld", static_cast<long long>(now.energy), static_cast<long long>(expected.energy)));
	}
	return out;
}

bool totals_fit(const SpeciesTable &table, const Snapshot &snapshot) {
	std::array<int64_t, MAX_ELEMENTS> atoms{};
	int64_t charge = 0;
	int64_t energy = 0;
	for (const CellState &cell : snapshot.cells) {
		for (size_t s = cell.amount.first(); s < cell.amount.size() && s < static_cast<size_t>(table.species_count()); s = cell.amount.after(s)) {
			const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
			const int64_t n = cell.amount[s];
			for (size_t e = 0; e < atoms.size(); ++e) {
				if (mul_overflows(n, def.atoms[e]) || add_overflows(atoms[e], n * def.atoms[e])) {
					return false;
				}
				atoms[e] += n * def.atoms[e];
			}
			if (mul_overflows(n, def.charge) || add_overflows(charge, n * def.charge)) {
				return false;
			}
			charge += n * def.charge;
		}
		if (add_overflows(energy, cell.energy)) {
			return false;
		}
		energy += cell.energy;
	}
	return true;
}

// C1 to C4 on the two totals, computed once a step by check_all (Stage 68)
static Violations c1_of(const SpeciesTable &table, const StepTrace &trace, const Totals &a, const Totals &b);
static Violations c2_of(const SpeciesTable &table, const StepTrace &trace, const Totals &a, const Totals &b);
static Violations c3_of(const SpeciesTable &table, const StepTrace &trace, const Totals &a, const Totals &b);
static Violations c4_of(const SpeciesTable &table, const StepTrace &trace, const Totals &a, const Totals &b);

Violations check_C1(const SpeciesTable &table, const StepTrace &trace) {
	return c1_of(table, trace, totals(table, trace.before), totals(table, trace.after));
}

static Violations c1_of(const SpeciesTable &table, const StepTrace &trace, const Totals &a, const Totals &b) {
	Violations out;
	for (int e = 0; e < table.element_count(); ++e) {
		const auto i = static_cast<size_t>(e);
		if (a.atoms[i] != b.atoms[i]) {
			out.push_back("C1: step " + std::to_string(trace.step) + ": element " + std::string(table.element(e).symbol) +
					text(" changed from %lld to %lld quanta of atoms", a.atoms[i], b.atoms[i]));
		}
	}
	return out;
}

Violations check_C2(const SpeciesTable &table, const StepTrace &trace) {
	return c2_of(table, trace, totals(table, trace.before), totals(table, trace.after));
}

static Violations c2_of(const SpeciesTable &, const StepTrace &trace, const Totals &a, const Totals &b) {
	Violations out;
	if (!(a.mass == b.mass)) {
		out.push_back(text("C2: step %lld: the world's mass changed (limbs %lld:%lld", static_cast<long long>(trace.step), a.mass.hi, a.mass.lo) +
				text(" to %lld:%lld)", b.mass.hi, b.mass.lo));
	}
	return out;
}

Violations check_C3(const SpeciesTable &table, const StepTrace &trace) {
	return c3_of(table, trace, totals(table, trace.before), totals(table, trace.after));
}

static Violations c3_of(const SpeciesTable &, const StepTrace &trace, const Totals &a, const Totals &b) {
	Violations out;
	if (a.energy != b.energy) {
		out.push_back(text("C3: step %lld: the world's energy changed from %lld to %lld quanta", static_cast<long long>(trace.step), a.energy, b.energy));
	}
	return out;
}

Violations check_C4(const SpeciesTable &table, const StepTrace &trace) {
	return c4_of(table, trace, totals(table, trace.before), totals(table, trace.after));
}

static Violations c4_of(const SpeciesTable &, const StepTrace &trace, const Totals &a, const Totals &b) {
	Violations out;
	if (a.charge != b.charge) {
		out.push_back(text("C4: step %lld: the world's charge changed from %lld to %lld quanta", static_cast<long long>(trace.step), a.charge, b.charge));
	}
	return out;
}

Violations check_N1(const SpeciesTable &table, const StepTrace &trace) {
	Violations out;
	const auto charge = [&](const CellState &cell) {
		uint64_t q = 0; // wraps modulo 2^64, as the totals do: a corrupted trace is compared, not undefined
		for (size_t s = cell.amount.first(); s < cell.amount.size(); s = cell.amount.after(s)) {
			q += static_cast<uint64_t>(table.species(SpeciesId{ static_cast<int32_t>(s) }).charge) * static_cast<uint64_t>(cell.amount[s]);
		}
		return static_cast<int64_t>(q);
	};
	for (size_t c = 0; c < trace.after.cells.size() && c < trace.before.cells.size() && out.size() < MAX_MESSAGES; ++c) {
		const int64_t a = charge(trace.before.cells[c]), b = charge(trace.after.cells[c]);
		if (a != b) {
			out.push_back(text("N1: step %lld: cell %lld's charge changed from %lld to %lld quanta", static_cast<long long>(trace.step), static_cast<long long>(c), static_cast<long long>(a), static_cast<long long>(b)));
		}
	}
	return out;
}

Violations check_Q1(const SpeciesTable &table, const CellState &cell, double kappa, double limit) {
	Violations out;
	bool ions = false;
	for (size_t s = cell.amount.first(); s < cell.amount.size() && !ions; s = cell.amount.after(s)) {
		const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (cell.amount[s] > 0 && def.phase == Phase::Aqueous) {
			for (const IonCount &ion : def.ions) {
				ions = ions || (ion.count > 0 && table.solution().ions[static_cast<size_t>(ion.ion)].charge != 0);
			}
		}
		// water's own ions are always there where there is water and its ionisation
		ions = ions || (cell.amount[s] > 0 && def.phase == Phase::Liquid && table.solution().ionisation_g > 0.0);
	}
	char buffer[200];
	if (!(kappa >= 0.0) || !(limit >= 0.0)) {
		std::snprintf(buffer, sizeof buffer, "Q1: a conductivity of %g S/m, its limit %g: less than nought, or not a number", kappa, limit);
		out.push_back(buffer);
	} else if (kappa > limit * (1.0 + 1e-12)) {
		std::snprintf(buffer, sizeof buffer, "Q1: a conductivity of %g S/m, past Kohlrausch's limit of %g", kappa, limit);
		out.push_back(buffer);
	} else if (!ions && kappa != 0.0) {
		std::snprintf(buffer, sizeof buffer, "Q1: a conductivity of %g S/m in a cell with no ion", kappa);
		out.push_back(buffer);
	}
	return out;
}

Violations check_L1(const SpeciesTable &table, const CellState &cell, const std::function<double(SpeciesId)> &activity) {
	Violations out;
	std::vector<int32_t> liquids;
	double total = 0.0;
	for (size_t s = cell.amount.first(); s < cell.amount.size(); s = cell.amount.after(s)) {
		const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (cell.amount[s] <= 0 || def.wall) {
			continue;
		}
		if (def.phase == Phase::Aqueous) {
			return out; // (what is dissolved has its own share: Pitzer's, which L1 does not read)
		}
		if (def.phase == Phase::Liquid) {
			liquids.push_back(static_cast<int32_t>(s));
			total += static_cast<double>(cell.amount[s]);
		}
	}
	// each pair's tau of i among j, and alpha: the table's (Stage 99: those that split too), written out apart from the
	// model's sums
	const auto pair = [&](int32_t i, int32_t j, double &tau, double &alpha) {
		tau = 0.0;
		alpha = 0.0;
		for (const LiquidPairDef &p : table.solution().liquid_pairs) {
			if (p.a == i && p.b == j) {
				tau = p.tau_ab;
				alpha = p.alpha;
			} else if (p.a == j && p.b == i) {
				tau = p.tau_ba;
				alpha = p.alpha;
			}
		}
	};
	const size_t n = liquids.size();
	if (n == 0) {
		return out;
	}
	// ln gamma_i at the mole fractions w: C_i / D_i + sum_j w_j G_ij / D_j (tau_ij - C_j / D_j), C_j = sum_k w_k tau_kj G_kj,
	// D_j = sum_k w_k G_kj
	const auto ln_gammas = [&](const std::vector<double> &w) {
		std::vector<double> c(n, 0.0), d(n, 0.0), ln(n, 0.0);
		for (size_t j = 0; j < n; ++j) {
			for (size_t k = 0; k < n; ++k) {
				double tau = 0.0, alpha = 0.0;
				if (k != j) {
					pair(liquids[k], liquids[j], tau, alpha);
				}
				const double g = exp(-alpha * tau);
				c[j] += w[k] * tau * g;
				d[j] += w[k] * g;
			}
		}
		for (size_t i = 0; i < n; ++i) {
			ln[i] = c[i] / d[i];
			for (size_t j = 0; j < n; ++j) {
				double tau = 0.0, alpha = 0.0;
				if (j != i) {
					pair(liquids[i], liquids[j], tau, alpha);
				}
				ln[i] += w[j] * exp(-alpha * tau) / d[j] * (tau - c[j] / d[j]);
			}
		}
		return ln;
	};
	std::vector<double> x(n), ln_a(n);
	for (size_t i = 0; i < n; ++i) {
		x[i] = static_cast<double>(cell.amount[static_cast<size_t>(liquids[i])]) / total;
		ln_a[i] = log(activity(SpeciesId{ liquids[i] }));
	}
	const auto name = [&](size_t i) { return std::string(table.species(SpeciesId{ liquids[i] }).id); };
	char buffer[320];
	// how far one liquid of the cell's own composition lies over the plane the model's activities make: nought where the
	// cell is one liquid, more where it stands as two; never under it
	const std::vector<double> own = ln_gammas(x);
	double over = 0.0;
	for (size_t i = 0; i < n; ++i) {
		over += x[i] * (log(x[i]) + own[i] - ln_a[i]);
	}
	if (over < -1e-9) {
		std::snprintf(buffer, sizeof buffer, "L1: the cell's own liquid lies %.3g under the plane of the activities it is given: they are over NRTL's", -over);
		out.push_back(buffer);
		return out;
	}
	const bool one = over <= 1e-9;
	if (one) { // one liquid: each at its mole fraction times its NRTL gamma (Stage 108)
		for (size_t i = 0; i < n; ++i) {
			const double expected = log(x[i]) + own[i];
			if (!(std::fabs(ln_a[i] - expected) <= 1e-9 * (1.0 + std::fabs(expected)))) {
				std::snprintf(buffer, sizeof buffer, "L1: %s at x %.6g: ln a %.9g, where x gamma by NRTL gives %.9g", name(i).c_str(), x[i], ln_a[i], expected);
				out.push_back(buffer);
			}
		}
	}
	// (Stage 99) the hull: no liquid lies under that plane, and where the cell stands as two the plane touches two.
	// Michelsen's stability test from each of its liquids nearly pure: W_i <- exp(ln a_i - ln gamma_i(W / sum W)) until
	// it stands; sum W over 1: a liquid under the plane (the activities are not the hull's); sum W at 1: one the plane
	// touches.
	std::vector<std::vector<double>> touched;
	for (size_t start = 0; start < n; ++start) {
		std::vector<double> w(n, 1e-9), big(n, 0.0);
		w[start] = 1.0;
		double sum = 0.0;
		for (int round = 0; round < 2000; ++round) {
			double norm = 0.0;
			for (const double v : w) {
				norm += v;
			}
			for (double &v : w) {
				v /= norm;
			}
			const std::vector<double> g = ln_gammas(w);
			sum = 0.0;
			double moved = 0.0;
			for (size_t i = 0; i < n; ++i) {
				big[i] = exp(ln_a[i] - g[i]);
				sum += big[i];
			}
			for (size_t i = 0; i < n; ++i) {
				moved = std::max(moved, std::fabs(big[i] / sum - w[i]));
			}
			w = big;
			if (moved < 1e-15) {
				break;
			}
		}
		if (sum > 1.0 + 1e-7) {
			std::snprintf(buffer, sizeof buffer, "L1: a liquid mostly of %s lies under the plane of the cell's activities (sum W %.9g): they are not its hull's", name(start).c_str(), sum);
			out.push_back(buffer);
			return out;
		}
		if (sum > 1.0 - 1e-7) {
			for (double &v : w) {
				v /= sum;
			}
			bool fresh = true;
			for (const std::vector<double> &t : touched) {
				double apart = 0.0;
				for (size_t i = 0; i < n; ++i) {
					apart = std::max(apart, std::fabs(t[i] - w[i]));
				}
				fresh = fresh && apart > 1e-6;
			}
			if (fresh) {
				touched.push_back(w);
			}
		}
	}
	if (!one && touched.size() < 2) {
		std::snprintf(buffer, sizeof buffer, "L1: the cell stands as more than one liquid (its own lies %.3g over the plane), but the plane of its activities touches %zu", over, touched.size());
		out.push_back(buffer);
	}
	for (size_t i = 0; i < n; ++i) {
		if (ln_a[i] > 1e-9) {
			std::snprintf(buffer, sizeof buffer, "L1: %s at an activity of %.9g, over its own pure liquid's", name(i).c_str(), exp(ln_a[i]));
			out.push_back(buffer);
		}
	}
	return out;
}

Violations check_L2(std::span<const double> x, std::span<const double> before, std::span<const double> after, double step) {
	Violations out;
	double sum = 0.0;
	for (size_t i = 0; i < x.size() && i < before.size() && i < after.size(); ++i) {
		sum += x[i] * (after[i] - before[i]);
	}
	if (!(std::fabs(sum) <= 10.0 * step * step + 1e-12)) {
		char buffer[160];
		std::snprintf(buffer, sizeof buffer, "L2: sum of x d ln gamma is %.3g over a step of %.3g in mole fraction: no one excess Gibbs energy gives it", sum, step);
		out.push_back(buffer);
	}
	return out;
}

// (Stage 110) a circuit's legs applied to a replay, each cell's changes as World::conduct made them; false where a leg
// names a cell, an edge or a species the world does not have (C5 says so)
static bool apply_conduct(const SpeciesTable &table, const StepTrace &trace, const LedgerEntry &entry, Snapshot &replay) {
	bool known = true;
	for (const Leg &leg : entry.legs) {
		if (!cell_in(trace, leg.a) || !cell_in(trace, leg.b)) {
			known = false;
			continue;
		}
		CellState &a = replay.cells[static_cast<size_t>(leg.a.index)];
		CellState &b = replay.cells[static_cast<size_t>(leg.b.index)];
		const auto move = [&](CellState &cell, const SpeciesAmount &m, int64_t sign) {
			if (!table.has(m.species)) {
				known = false;
				return;
			}
			const auto s = static_cast<size_t>(m.species.index);
			cell.amount[s] = wrap_add(cell.amount[s], sign * m.amount.quanta);
		};
		if (leg.kind == Leg::Kind::Electrode) {
			for (const SpeciesAmount &m : leg.metal) {
				move(a, m, 1);
			}
			for (const SpeciesAmount &m : leg.liquid) {
				move(b, m, 1);
			}
		} else if (leg.kind == Leg::Kind::Migration) {
			for (const SpeciesAmount &m : leg.liquid) {
				move(a, m, -1);
				move(b, m, 1);
			}
		}
		a.energy = wrap_add(a.energy, -leg.energy.quanta);
		b.energy = wrap_add(b.energy, leg.energy.quanta);
	}
	return known;
}

Violations check_C5(const SpeciesTable &table, const StepTrace &trace) {
	Violations out;
	Snapshot &replay = replay_of(trace.before);
	const auto species = static_cast<size_t>(table.species_count());
	for (size_t i = 0; i < trace.ledger.size(); ++i) {
		const LedgerEntry &entry = trace.ledger[i];
		if (entry.kind == LedgerEntry::Kind::Conduct) {
			if (!apply_conduct(table, trace, entry, replay) && out.size() < MAX_MESSAGES) {
				out.push_back(text("C5: step %lld: circuit %lld names a cell or a species the world does not have", static_cast<long long>(trace.step), static_cast<long long>(i)));
			}
			continue;
		}
		const bool transfer = entry.kind == LedgerEntry::Kind::Transfer;
		if (!cell_in(trace, entry.from) || (transfer && !cell_in(trace, entry.to))) {
			if (out.size() < MAX_MESSAGES) {
				out.push_back(text("C5: step %lld: ledger entry %lld names a cell the world does not have", static_cast<long long>(trace.step), static_cast<long long>(i)));
			}
			continue;
		}
		if (entry.kind == LedgerEntry::Kind::Resize) {
			continue; // (Stage 88: no matter, no energy)
		}
		CellState &from = replay.cells[static_cast<size_t>(entry.from.index)];
		for (const SpeciesAmount &d : entry.delta) {
			if (d.species.index < 0 || static_cast<size_t>(d.species.index) >= species) {
				if (out.size() < MAX_MESSAGES) {
					out.push_back(text("C5: step %lld: ledger entry %lld names a species the table does not have", static_cast<long long>(trace.step), static_cast<long long>(i)));
				}
				continue;
			}
			const auto s = static_cast<size_t>(d.species.index);
			if (transfer) {
				CellState &to = replay.cells[static_cast<size_t>(entry.to.index)];
				from.amount[s] = wrap_add(from.amount[s], -d.amount.quanta);
				to.amount[s] = wrap_add(to.amount[s], d.amount.quanta);
			} else {
				from.amount[s] = wrap_add(from.amount[s], d.amount.quanta);
			}
		}
		if (transfer) {
			CellState &to = replay.cells[static_cast<size_t>(entry.to.index)];
			from.energy = wrap_add(from.energy, -entry.energy.quanta);
			to.energy = wrap_add(to.energy, entry.energy.quanta);
		}
	}
	for (size_t c = 0; c < replay.cells.size(); ++c) {
		const SparseCounts &told = replay.cells[c].amount, &stands = trace.after.cells[c].amount;
		for (size_t s = told == stands ? species : either_from(told, stands, 0); s < species; s = either_from(told, stands, s + 1)) {
			if (replay.cells[c].amount[s] != trace.after.cells[c].amount[s] && out.size() < MAX_MESSAGES) {
				out.push_back("C5: step " + std::to_string(trace.step) + ": cell " + std::to_string(c) + ", species " +
						std::string(table.species(SpeciesId{ static_cast<int32_t>(s) }).id) +
						text(": the ledger gives %lld quanta, the state has %lld", replay.cells[c].amount[s], trace.after.cells[c].amount[s]));
			}
		}
		if (replay.cells[c].energy != trace.after.cells[c].energy && out.size() < MAX_MESSAGES) {
			out.push_back(text("C5: step %lld: cell %lld: the ledger gives %lld quanta of energy, the state has %lld", static_cast<long long>(trace.step),
					static_cast<long long>(c), replay.cells[c].energy, trace.after.cells[c].energy));
		}
	}
	return out;
}

Violations check_C6(const SpeciesTable &table, const StepTrace &trace) {
	Violations out;
	for (size_t c = 0; c < trace.after.cells.size(); ++c) {
		for (size_t s = trace.after.cells[c].amount.first(); s < trace.after.cells[c].amount.size(); s = trace.after.cells[c].amount.after(s)) {
			if (trace.after.cells[c].amount[s] < 0 && out.size() < MAX_MESSAGES) {
				out.push_back("C6: step " + std::to_string(trace.step) + ": cell " + std::to_string(c) + " holds a negative amount of " +
						std::string(table.species(SpeciesId{ static_cast<int32_t>(s) }).id) + text(" (%lld quanta)", trace.after.cells[c].amount[s]));
			}
		}
	}
	return out;
}

Violations check_C7(const SpeciesTable &table, const StepTrace &trace) {
	Violations out;
	for (size_t i = 0; i < trace.ledger.size() && out.size() < MAX_MESSAGES; ++i) {
		const LedgerEntry &entry = trace.ledger[i];
		if (entry.kind != LedgerEntry::Kind::Transfer) {
			continue;
		}
		const auto step = static_cast<long long>(trace.step);
		const auto index = static_cast<long long>(i);
		if (entry.edge.index < 0 || static_cast<size_t>(entry.edge.index) >= trace.edges.size()) {
			out.push_back(text("C7: step %lld: transfer %lld runs along no edge of the world", step, index));
			continue;
		}
		const Edge &edge = trace.edges[static_cast<size_t>(entry.edge.index)];
		if (!edge.open) {
			out.push_back(text("C7: step %lld: transfer %lld runs along a disconnected edge", step, index));
			continue;
		}
		const bool forward = entry.from == edge.a && entry.to == edge.b;
		const bool backward = entry.from == edge.b && entry.to == edge.a;
		if (!forward && !backward) {
			out.push_back(text("C7: step %lld: transfer %lld is not between the two cells of its edge", step, index));
			continue;
		}
		for (const SpeciesAmount &d : entry.delta) {
			if (!table.has(d.species)) {
				out.push_back(text("C7: step %lld: transfer %lld moves a species the table does not have", step, index));
			} else if (d.amount.quanta < 0) {
				out.push_back(text("C7: step %lld: transfer %lld moves a negative amount", step, index));
			} else if (d.amount.quanta > 0 && !edge.glass && (edge.soot > 0.0 ? table.species(d.species).phase != Phase::Solid : edge.pumps || edge.feeds || (edge.deposit > 0.0 && !edge.column) || edge.burnt > 0.0 ? table.species(d.species).phase != Phase::Gas : (edge.phases & phase_bit(table.species(d.species).phase)) == 0)) {
				out.push_back(text("C7: step %lld: transfer %lld moves ", step, index) + std::string(table.species(d.species).id) +
						" along an edge that does not let its phase through");
			}
		}
	}
	return out;
}

Violations check_C8(const SpeciesTable &table, const StepTrace &trace) {
	Violations out;
	for (size_t i = 0; i < trace.ledger.size() && out.size() < MAX_MESSAGES; ++i) {
		const LedgerEntry &entry = trace.ledger[i];
		if (entry.kind != LedgerEntry::Kind::Transform && entry.kind != LedgerEntry::Kind::Conduct) {
			continue;
		}
		std::array<int64_t, MAX_ELEMENTS> atoms{};
		int64_t charge = 0;
		bool known = true;
		// (Stage 110) a circuit's half-reactions all together: the electrons one gives the other takes
		std::vector<SpeciesAmount> changed;
		for (const Leg &leg : entry.legs) {
			if (leg.kind == Leg::Kind::Electrode) {
				changed.insert(changed.end(), leg.metal.begin(), leg.metal.end());
				changed.insert(changed.end(), leg.liquid.begin(), leg.liquid.end());
			}
		}
		for (const SpeciesAmount &d : entry.kind == LedgerEntry::Kind::Conduct ? std::span<const SpeciesAmount>(changed) : std::span<const SpeciesAmount>(entry.delta)) {
			if (!table.has(d.species)) {
				known = false;
				break;
			}
			const SpeciesDef &def = table.species(d.species);
			for (size_t e = 0; e < atoms.size(); ++e) {
				atoms[e] = wrap_add(atoms[e], wrap_mul(d.amount.quanta, def.atoms[e]));
			}
			charge = wrap_add(charge, wrap_mul(d.amount.quanta, def.charge));
		}
		bool zero = known && charge == 0;
		for (const int64_t a : atoms) {
			zero = zero && a == 0;
		}
		if (!zero) {
			out.push_back(text(entry.kind == LedgerEntry::Kind::Conduct ? "C8: step %lld: circuit %lld's half-reactions are not balanced in every element and in charge" :
																		   "C8: step %lld: transform %lld is not balanced in every element and in charge",
					static_cast<long long>(trace.step), static_cast<long long>(i)));
		}
	}
	return out;
}

// a transfer that is one of the step's exchanges by diffusion (Stage 50): its edge, the cell that gave, its one gas
// and its amount, as the simulation recorded them
static bool exchanged_as(const StepTrace &trace, const LedgerEntry &entry) {
	if (entry.delta.size() != 1) {
		return false;
	}
	for (const Exchanged &x : trace.exchanged) {
		if (x.edge == entry.edge && x.from == entry.from && x.to == entry.to && x.species == entry.delta[0].species && x.moved == entry.delta[0].amount.quanta) {
			return true;
		}
	}
	return false;
}

Violations check_T1(const SpeciesTable &table, const StepTrace &trace) {
	Violations out;
	if (!trace.thermal) {
		return out;
	}
	Snapshot &replay = replay_of(trace.before);
	// (Stage 441) a wall's ring with a face to a gas: a change of phase in it is the face's, down the gas's fraction from
	// its saturation at the wall (WD1), not down the ring's own affinity (what crossed the face is the ring's only gas)
	std::vector<char> faces(trace.before.cells.size(), 0);
	for (const Edge &e : trace.edges) {
		if (e.deposit > 0.0 && e.a.index >= 0 && static_cast<size_t>(e.a.index) < faces.size()) { // (Stage 838: a layer's surface too: its vapour given or taken is WD1's, its own settling down its affinity besides)
			faces[static_cast<size_t>(e.a.index)] = 1;
		}
	}
	// (Stage 101) one gas's exchange at a mouth, as the step reported it: down its mole fraction, at any pressures (E1's).
	// A vessel's mouth under a bell jar exchanges with the jar's air, both sealed: each row is matched once, so what else
	// moves along that edge (the pair's equalising) is held to the pressures still
	std::vector<char> exchange_used(trace.exchanged.size(), 0);
	const auto an_exchange = [&](const LedgerEntry &entry) {
		if (entry.delta.size() != 1) {
			return false;
		}
		for (size_t k = 0; k < trace.exchanged.size(); ++k) {
			const Exchanged &x = trace.exchanged[k];
			if (exchange_used[k] == 0 && x.edge == entry.edge && x.from == entry.from && x.to == entry.to && x.species == entry.delta[0].species && x.moved == entry.delta[0].amount.quanta) {
				exchange_used[k] = 1;
				return true;
			}
		}
		return false;
	};
	// (Stage 88) a sealed vessel's cells as the replay comes to them: each one's volume and pressure over the room's from
	// its last resize, from the step's start before its first
	struct Sized {
		size_t cell;
		double volume, over, cushion;
	};
	std::vector<Sized> sized;
	for (const LedgerEntry &entry : trace.ledger) {
		if (entry.kind == LedgerEntry::Kind::Resize && cell_in(trace, entry.from)) {
			const auto c = static_cast<size_t>(entry.from.index);
			if (std::none_of(sized.begin(), sized.end(), [&](const Sized &x) { return x.cell == c; })) {
				sized.push_back(Sized{ c, c < trace.volume_before.size() ? trace.volume_before[c] : trace.meta[c].volume, c < trace.over_before.size() ? trace.over_before[c] : trace.meta[c].over,
						c < trace.cushion_before.size() ? trace.cushion_before[c] : trace.meta[c].cushion });
			}
		}
	}
	const auto meta_at = [&](size_t c) -> const CellMeta * {
		for (const Sized &x : sized) {
			if (x.cell == c) {
				thread_local CellMeta then;
				then = trace.meta[c];
				then.volume = x.volume;
				then.over = x.over;
				then.cushion = x.cushion;
				return &then;
			}
		}
		return meta_of(trace, c);
	};
	const auto of_work = [&](size_t c) { return trace.meta[c].reservoir && trace.meta[c].reservoir_temperature >= WORK_KELVIN; };
	// heat alone (Stage 79: work to or from a reservoir of work, a piston's hand's, is no heat: either way; Stage 88: nor
	// is the work between a sealed vessel's cells, World::work: W2's)
	const auto heat_only = [&](const LedgerEntry &e) {
		return e.kind == LedgerEntry::Kind::Transfer && cell_in(trace, e.from) && cell_in(trace, e.to) && e.delta.empty() && e.energy.quanta != 0 && !e.work &&
			   !of_work(static_cast<size_t>(e.from.index)) && !of_work(static_cast<size_t>(e.to.index));
	};
	// (Stage 116) a run of a conduction's heat (LedgerEntry::conducted), its network solved over the step: no cell of the
	// run ends past the hottest or the coldest its network (the run's cells joined by its entries, and their reservoirs)
	// held as the run began, within what each edge's whole quanta may miss its exact heat by; its entries' directions
	// between their cells are not asked (a flow through a cell across a difference too small to see)
	size_t run_end = 0;
	// (Stage 88: a sealed vessel's cell at the volume and the pressure it had as the heat ran)
	const auto kelvin_with = [&](size_t c, int64_t energy, double &kelvin, double *capacity) {
		if (trace.meta[c].reservoir) {
			kelvin = trace.meta[c].reservoir_temperature;
			return true;
		}
		CellState then = replay.cells[c];
		then.energy = energy;
		const Thermal t = thermal_state(table, then, meta_at(c));
		kelvin = t.temperature;
		if (capacity != nullptr) {
			*capacity = t.heat_capacity;
		}
		return t.defined;
	};
	for (size_t i = 0; i < trace.ledger.size(); ++i) {
		const LedgerEntry &entry = trace.ledger[i];
		if (entry.kind == LedgerEntry::Kind::Conduct) {
			apply_conduct(table, trace, entry, replay); // (Stage 110) its direction is J2's
			continue;
		}
		const bool transfer = entry.kind == LedgerEntry::Kind::Transfer;
		if (!cell_in(trace, entry.from) || (transfer && !cell_in(trace, entry.to))) {
			continue; // C5 reports it
		}
		if (heat_only(entry) && entry.conducted && i >= run_end) {
			struct Seen {
				size_t cell;
				int64_t began, ended;
				size_t root, edges;
			};
			std::vector<Seen> seen;
			const auto at = [&](size_t c) -> size_t {
				for (size_t k = 0; k < seen.size(); ++k) {
					if (seen[k].cell == c) {
						return k;
					}
				}
				seen.push_back(Seen{ c, replay.cells[c].energy, replay.cells[c].energy, seen.size(), 0 });
				return seen.size() - 1;
			};
			const auto root_of = [&](size_t k) {
				while (seen[k].root != k) {
					k = seen[k].root;
				}
				return k;
			};
			for (run_end = i; run_end < trace.ledger.size() && heat_only(trace.ledger[run_end]) && trace.ledger[run_end].conducted; ++run_end) {
				const LedgerEntry &e = trace.ledger[run_end];
				const size_t f = at(static_cast<size_t>(e.from.index)), t = at(static_cast<size_t>(e.to.index));
				seen[f].ended = wrap_add(seen[f].ended, -e.energy.quanta);
				seen[t].ended = wrap_add(seen[t].ended, e.energy.quanta);
				++seen[f].edges;
				++seen[t].edges;
				// a reservoir joins nothing: two cells by it are not one network
				if (!trace.meta[seen[f].cell].reservoir && !trace.meta[seen[t].cell].reservoir) {
					const size_t x = root_of(f), y = root_of(t);
					seen[std::max(x, y)].root = std::min(x, y);
				}
			}
			// each network's extremes as the run began: its cells', and the reservoirs any of them meets in the run
			std::vector<double> lo(seen.size(), 1e300), hi(seen.size(), -1e300);
			for (size_t r = i; r < run_end; ++r) {
				const LedgerEntry &e = trace.ledger[r];
				const size_t f = at(static_cast<size_t>(e.from.index)), t = at(static_cast<size_t>(e.to.index));
				for (const size_t k : { f, t }) {
					const size_t net = root_of(trace.meta[seen[f].cell].reservoir ? t : f);
					double kelvin = 0.0;
					if (kelvin_with(seen[k].cell, seen[k].began, kelvin, nullptr)) {
						lo[net] = std::min(lo[net], kelvin);
						hi[net] = std::max(hi[net], kelvin);
					}
					// (Stage 615) a cell whose heat the solve took as a source over the step began it, in the solve, without
					// that heat (Stage 483): its temperature so is of its network's extremes too, as the solve's bound takes it
					for (const auto &[cell, joules] : trace.sourced) {
						if (static_cast<size_t>(cell) == seen[k].cell && kelvin_with(seen[k].cell, wrap_add(seen[k].began, -static_cast<int64_t>(std::llround(joules / JOULE_PER_QUANTUM))), kelvin, nullptr)) {
							lo[net] = std::min(lo[net], kelvin);
							hi[net] = std::max(hi[net], kelvin);
						}
					}
					// (Stage 692) and the dew point of a wall's vapour the solve took the cell's heat to or from
					for (const auto &[cell, dew] : trace.dew) {
						if (static_cast<size_t>(cell) == seen[k].cell) {
							lo[net] = std::min(lo[net], dew);
							hi[net] = std::max(hi[net], dew);
						}
					}
				}
			}
			std::vector<size_t> cells_in(seen.size(), 0);
			for (size_t k = 0; k < seen.size(); ++k) {
				cells_in[root_of(k)] += trace.meta[seen[k].cell].reservoir ? 0 : 1;
			}
			for (size_t k = 0; k < seen.size(); ++k) {
				if (trace.meta[seen[k].cell].reservoir) {
					continue;
				}
				const size_t net = root_of(k);
				double kelvin = 0.0, capacity = 0.0;
				// (Stage 692) a cell whose wall's vapour the solve took heat for ends with that heat, which the Exchange moves
				int64_t ended = seen[k].ended;
				for (const auto &[cell, joules] : trace.vapour_heat) {
					ended = static_cast<size_t>(cell) == seen[k].cell ? wrap_add(ended, static_cast<int64_t>(std::llround(joules / JOULE_PER_QUANTUM))) : ended;
				}
				if (!kelvin_with(seen[k].cell, ended, kelvin, &capacity) || !(capacity > 0.0) || !(lo[net] <= hi[net])) {
					continue; // T3 reports a cell without a temperature
				}
				// (a whole quantum an edge, and one for each cell of its network: what the cell a network's whole quanta are
				// balanced at may be given; a sealed cell's energy is no straight line in its temperature)
				const double slack = 1e-7 * hi[net] + 2.0 * static_cast<double>(seen[k].edges + cells_in[net] + 1) * JOULE_PER_QUANTUM / capacity;
				if ((kelvin > hi[net] + slack || kelvin < lo[net] - slack) && out.size() < MAX_MESSAGES) {
					char buffer[220];
					std::snprintf(buffer, sizeof buffer, "T1: step %lld: conduction leaves cell %lld at %.9g K, past its network's %.9g to %.9g K as the heat began", static_cast<long long>(trace.step),
							static_cast<long long>(seen[k].cell), kelvin, lo[net], hi[net]);
					out.push_back(buffer);
				}
			}
		}
		if (entry.kind == LedgerEntry::Kind::Resize) {
			for (Sized &x : sized) {
				if (x.cell == static_cast<size_t>(entry.from.index)) {
					x.volume = entry.volume;
					x.over = trace.meta[x.cell].layer ? entry.over : x.over;
					x.cushion = trace.meta[x.cell].layer ? entry.cushion : x.cushion;
				}
			}
			continue;
		}
		const auto from = static_cast<size_t>(entry.from.index);
		if (heat_only(entry) && !entry.conducted) {
			// any other heat, between its cells as the replay comes to it
			const auto to = static_cast<size_t>(entry.to.index);
			double t_from = 0.0, t_to = 0.0;
			const auto kelvin_then = [&](size_t c, double &kelvin) {
				if (std::none_of(sized.begin(), sized.end(), [&](const Sized &x) { return x.cell == c; })) {
					return temperature_of(table, trace, replay, c, kelvin);
				}
				const Thermal t = thermal_state(table, replay.cells[c], meta_at(c));
				kelvin = t.temperature;
				return t.defined;
			};
			if (kelvin_then(from, t_from) && kelvin_then(to, t_to)) {
				const double drive = t_from - t_to;
				if ((entry.energy.quanta > 0 && drive < 0.0) || (entry.energy.quanta < 0 && drive > 0.0) || drive == 0.0) {
					if (out.size() < MAX_MESSAGES) {
						char buffer[200];
						std::snprintf(buffer, sizeof buffer, "T1: step %lld: transfer %lld moves %lld quanta of heat from a cell at %.9g K to one at %.9g K",
								static_cast<long long>(trace.step), static_cast<long long>(i), static_cast<long long>(entry.energy.quanta), t_from, t_to);
						out.push_back(buffer);
					}
				}
			}
		}
		if (transfer && !entry.delta.empty()) {
			// gas alone: out of an over-full rigid cell, or into an under-full one
			bool gas_only = true;
			for (const SpeciesAmount &d : entry.delta) {
				gas_only = gas_only && table.has(d.species) && table.species(d.species).phase == Phase::Gas;
			}
			const auto to = static_cast<size_t>(entry.to.index);
			// (Stage 89: a crossing the closure solved runs down the pressures the step ends at, found with every other
			// crossing and every plunger's move of its step, not those a replay of the ledger reads at this entry: F1's)
			const bool tube_edge = entry.edge.index >= 0 && static_cast<size_t>(entry.edge.index) < trace.edges.size() && trace.edges[static_cast<size_t>(entry.edge.index)].tube >= 0;
			if (entry.crossing) {
				// (F1)
			} else if (tube_edge) {
				// (Stage 95: what a crossing at a tube's end carries along the tube's row to or from its end slug: F1's)
			} else if (entry.edge.index >= 0 && static_cast<size_t>(entry.edge.index) < trace.edges.size() && trace.edges[static_cast<size_t>(entry.edge.index)].pumps) {
				// (Stage 101: a pump's, up the pressures by its work: U1's)
			} else if (entry.edge.index >= 0 && static_cast<size_t>(entry.edge.index) < trace.edges.size() && trace.edges[static_cast<size_t>(entry.edge.index)].deposit > 0.0 && !trace.edges[static_cast<size_t>(entry.edge.index)].column) {
				// (Stage 425: a wall's face, down the gas's fraction from its saturation at the wall: W1's)
			} else if (gas_only && entry.edge.index >= 0 && static_cast<size_t>(entry.edge.index) < trace.edges.size() && trace.edges[static_cast<size_t>(entry.edge.index)].deposit > 0.0 &&
					std::any_of(trace.deposited.begin(), trace.deposited.end(), [&](const Deposited &x) {
						return x.edge == entry.edge && x.species == entry.delta[0].species && entry.from == (x.taken ? trace.edges[static_cast<size_t>(entry.edge.index)].b : trace.edges[static_cast<size_t>(entry.edge.index)].a);
					})) {
				// (Stage 838: a layer's surface, its column's edge, its vapour taken or given down its fraction: WD1's)
			} else if (entry.edge.index >= 0 && static_cast<size_t>(entry.edge.index) < trace.edges.size() && trace.edges[static_cast<size_t>(entry.edge.index)].feeds) {
				// (Stage 514: a burner's gas, from its main by its tap: BF1's)
			} else if (gas_only && trace.meta[from].sealed && trace.meta[to].sealed && an_exchange(entry)) {
				// (Stage 101: an exchange between two cells sealed together, down its mole fraction: E1's)
			} else if (gas_only && trace.meta[from].sealed && trace.meta[to].sealed) {
				// cells sealed together (Stage 28): from the higher pressure to the lower
				// (Stage 838) each at the volume the step's resizes left it then: a sealed top sized as its layers take or give
				const CellMeta ma = *meta_at(from), mb = *meta_at(to);
				const Thermal a = thermal_state(table, replay.cells[from], &ma), b = thermal_state(table, replay.cells[to], &mb);
				if (a.defined && b.defined && !(a.pressure > b.pressure) && out.size() < MAX_MESSAGES) {
					char buffer[200];
					std::snprintf(buffer, sizeof buffer, "T1: step %lld: transfer %lld moves gas from a sealed cell at %.9g Pa to one at %.9g Pa", static_cast<long long>(trace.step),
							static_cast<long long>(i), a.pressure, b.pressure);
					out.push_back(buffer);
				}
			} else if (gas_only && (trace.meta[from].rigid || trace.meta[to].rigid) &&
					!(entry.edge.index >= 0 && static_cast<size_t>(entry.edge.index) < trace.edges.size() && trace.edges[static_cast<size_t>(entry.edge.index)].column) &&
					!exchanged_as(trace, entry)) {
				// (a bubble rising up a column, Stage 47, is buoyancy, not pressure; a gas exchanged at a mouth, Stage 50,
				// diffusion, which E1 holds)
				bool from_defined = false, to_defined = false;
				const double from_excess = trace.meta[from].rigid ? gas_excess(table, trace.meta[from], replay.cells[from], from_defined) : 0.0;
				const double to_excess = trace.meta[to].rigid ? gas_excess(table, trace.meta[to], replay.cells[to], to_defined) : 0.0;
				const bool pushed = from_defined && from_excess > 0.0;
				const bool pulled = to_defined && to_excess < 0.0;
				const bool unknown = (trace.meta[from].rigid && !from_defined) || (trace.meta[to].rigid && !to_defined);
				if (!pushed && !pulled && !unknown && out.size() < MAX_MESSAGES) {
					out.push_back(text("T1: step %lld: transfer %lld moves gas out of a cell that is not over-full, into one that is not under-full",
							static_cast<long long>(trace.step), static_cast<long long>(i)));
				}
			}
		}
		if (!transfer && entry.kind == LedgerEntry::Kind::Transform && entry.extent == 0 && !entry.delta.empty() && !trace.meta[from].reservoir) {
			// (Stage 158) a cell settled by its solve (World::settle): of no one reaction, so no one affinity is asked;
			// the change as a whole is down the cell's own entropy's slope, by the measure T2 holds
			CellState after = replay.cells[from];
			for (const SpeciesAmount &d : entry.delta) {
				if (table.has(d.species)) {
					after.amount[static_cast<size_t>(d.species.index)] += d.amount.quanta;
				}
			}
			const Thermal was = thermal_state(table, replay.cells[from], meta_at(from)), is = thermal_state(table, after, meta_at(from));
			if (was.defined && is.defined) {
				const double s0 = entropy(table, replay.cells[from], was.temperature, meta_at(from)) + heat_unread(table, replay.cells[from], was.temperature, meta_at(from)) / was.temperature;
				const double s1 = entropy(table, after, is.temperature, meta_at(from)) + heat_unread(table, after, is.temperature, meta_at(from)) / is.temperature;
				if (s1 < s0 - (1e-9 + 4e-16 * (std::fabs(s0) + std::fabs(s1))) && out.size() < MAX_MESSAGES) {
					char buffer[200];
					std::snprintf(buffer, sizeof buffer, "T1: step %lld: transform %lld settles a cell to less entropy, by %.6g J/K", static_cast<long long>(trace.step),
							static_cast<long long>(i), s0 - s1);
					out.push_back(buffer);
				}
			}
		}
		if (!transfer && entry.extent != 0 && !trace.meta[from].reservoir && !(faces[from] != 0 && entry.delta.size() == 2)) {
			// the reaction's numbers back from its change: nu = delta / extent
			std::array<Term, MAX_TERMS> terms{};
			size_t count = 0;
			bool whole = entry.delta.size() <= terms.size();
			for (const SpeciesAmount &d : entry.delta) {
				if (!whole || !table.has(d.species) || d.amount.quanta % entry.extent != 0) {
					whole = false;
					break;
				}
				terms[count++] = Term{ d.species, static_cast<int32_t>(d.amount.quanta / entry.extent) };
			}
			if (whole) {
				// the same probe the step asked, so the same sign
				const AffinityProbe probe(table, replay.cells[from], std::span<const Term>(terms.data(), count), meta_at(from));
				double a = 0.0;
				if (probe.at(0.0, a) && !((entry.extent > 0 && a > 0.0) || (entry.extent < 0 && a < 0.0)) && out.size() < MAX_MESSAGES) {
					char buffer[200];
					std::snprintf(buffer, sizeof buffer, "T1: step %lld: transform %lld runs %lld quanta against an affinity of %.6g J/mol",
							static_cast<long long>(trace.step), static_cast<long long>(i), static_cast<long long>(entry.extent), a);
					out.push_back(buffer);
				}
			}
		}
		// replay the entry
		for (const SpeciesAmount &d : entry.delta) {
			if (!table.has(d.species)) {
				continue;
			}
			const auto s = static_cast<size_t>(d.species.index);
			if (transfer) {
				replay.cells[from].amount[s] = wrap_add(replay.cells[from].amount[s], -d.amount.quanta);
				SparseCounts &to = replay.cells[static_cast<size_t>(entry.to.index)].amount;
				to[s] = wrap_add(to[s], d.amount.quanta);
			} else {
				replay.cells[from].amount[s] = wrap_add(replay.cells[from].amount[s], d.amount.quanta);
			}
		}
		if (transfer) {
			replay.cells[from].energy = wrap_add(replay.cells[from].energy, -entry.energy.quanta);
			auto &to_energy = replay.cells[static_cast<size_t>(entry.to.index)].energy;
			to_energy = wrap_add(to_energy, entry.energy.quanta);
		}
	}
	return out;
}

double entropy_change(const SpeciesTable &table, const StepTrace &trace) {
	double change = 0.0, magnitude = 0.0;
	if (trace.thermal && well_formed(table, trace)) {
		entropy_sums(table, trace, change, magnitude);
	}
	return change;
}

Violations check_T2(const SpeciesTable &table, const StepTrace &trace) {
	Violations out;
	if (!trace.thermal) {
		return out;
	}
	double change = 0.0, magnitude = 0.0;
	entropy_sums(table, trace, change, magnitude);
	const double tolerance = 1e-9 + 4e-16 * magnitude;
	if (!(change >= -tolerance)) {
		char buffer[200];
		std::snprintf(buffer, sizeof buffer, "T2: step %lld: the world's entropy fell by %.6g J/K (tolerance %.3g)", static_cast<long long>(trace.step), -change, tolerance);
		out.push_back(buffer);
	}
	return out;
}

Violations check_T3(const SpeciesTable &table, const StepTrace &trace) {
	Violations out;
	if (!trace.thermal) {
		return out;
	}
	for (size_t c = 0; c < trace.after.cells.size() && out.size() < MAX_MESSAGES; ++c) {
		if (trace.meta[c].reservoir) {
			continue;
		}
		const CellState &cell = trace.after.cells[c];
		if (std::all_of(cell.amount.begin(), cell.amount.end(), [](int64_t a) { return a == 0; })) {
			// an empty cell (Stage 47: a column's layer while it is mixed) has no temperature, and holds no energy
			// (Stage 95: but a tube's void, a span with nothing in it: a sealed cell's energy is U + P_atm V, so it holds what
			// the room's pressure gives its span, less what a pressure of its own, never below nought, takes: E = (P_atm - P) V)
			if (trace.meta[c].tube >= 0 && trace.meta[c].volume > 0.0) {
				const double most = trace.meta[c].room * trace.meta[c].volume / JOULE_PER_QUANTUM, slack = 2.0 + 1e-9 * most;
				if (static_cast<double>(cell.energy) < -slack || static_cast<double>(cell.energy) > most + slack) {
					out.push_back(text("T3: step %lld: a tube's void, cell %lld, holds %lld quanta of energy, not what the room's pressure gives its span", static_cast<long long>(trace.step),
							static_cast<long long>(c), static_cast<long long>(cell.energy)));
				}
				continue;
			}
			if (cell.energy != 0) {
				out.push_back(text("T3: step %lld: empty cell %lld holds %lld quanta of energy", static_cast<long long>(trace.step), static_cast<long long>(c),
						static_cast<long long>(cell.energy)));
			}
			continue;
		}
		const Thermal t = thermal_state(table, cell, meta_of(trace, c));
		if (!t.defined) {
			out.push_back(text("T3: step %lld: cell %lld has no temperature (a species without thermodynamic data, or no heat capacity, or sealed with no room for its gas)",
					static_cast<long long>(trace.step), static_cast<long long>(c)));
		} else if (!(t.temperature > 0.0)) {
			out.push_back(text("T3: step %lld: cell %lld is not above 0 K", static_cast<long long>(trace.step), static_cast<long long>(c)));
		}
	}
	return out;
}

Violations check_X1(const SpeciesTable &table, const StepTrace &trace) {
	Violations out;
	for (size_t c = 0; c < trace.after.cells.size() && out.size() < MAX_MESSAGES; ++c) {
		const CellState &cell = trace.after.cells[c];
		if (cell.particles.size() != cell.amount.size()) {
			continue;
		}
		for (size_t s = either_from(cell.amount, cell.particles, 0); s < cell.amount.size(); s = either_from(cell.amount, cell.particles, s + 1)) {
			const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
			const bool counted = def.phase == Phase::Solid && !def.wall;
			const bool wrong = counted ? (cell.amount[s] > 0) != (cell.particles[s] > 0) || cell.particles[s] < 0 : cell.particles[s] != 0;
			if (wrong && out.size() < MAX_MESSAGES) {
				out.push_back("X1: step " + std::to_string(trace.step) + ": cell " + std::to_string(c) + " holds " + std::to_string(cell.amount[s]) + " quanta of " +
						std::string(def.id) + " in " + std::to_string(cell.particles[s]) + " particles");
			}
		}
	}
	return out;
}

Violations check_X4(const SpeciesTable &table, const StepTrace &trace) {
	Violations out;
	for (size_t c = 0; c < trace.after.cells.size() && out.size() < MAX_MESSAGES; ++c) {
		const CellState &cell = trace.after.cells[c];
		for (size_t k = 0; k < cell.grades.size() && out.size() < MAX_MESSAGES;) {
			const int32_t species = cell.grades[k].species;
			const auto s = static_cast<size_t>(species);
			int64_t count = 0;
			double held = 0.0, last = HUGE_VAL;
			size_t classes = 0;
			bool right = species >= 0 && s < cell.amount.size() && s < cell.particles.size() && (k == 0 || cell.grades[k - 1].species < species);
			for (; k < cell.grades.size() && cell.grades[k].species == species; ++k, ++classes) {
				const Grade &g = cell.grades[k];
				const double each = g.count > 0 ? g.quanta / static_cast<double>(g.count) : 0.0;
				right = right && g.count > 0 && g.quanta > 0.0 && each <= last;
				last = each;
				count += g.count;
				held += g.quanta;
			}
			const double amount = right ? static_cast<double>(cell.amount[s]) : 0.0;
			if (!right || classes < 2 || count != cell.particles[s] || !(std::fabs(held - amount) <= 1e-9 * amount)) {
				out.push_back("X4: step " + std::to_string(trace.step) + ": cell " + std::to_string(c) + " holds " + (species >= 0 && species < table.species_count() ? std::string(table.species(SpeciesId{ species }).id) : "no species") +
						" in " + std::to_string(classes) + " sizes of " + std::to_string(count) + " grains and " + std::to_string(held) + " quanta, which do not come to its " +
						(right ? std::to_string(cell.particles[s]) + " particles and its " + std::to_string(cell.amount[s]) + " quanta" : "particles, or are out of their order"));
			}
		}
	}
	return out;
}

Violations check_X2(const SpeciesTable &table, const StepTrace &trace) {
	Violations out;
	if (!trace.thermal) {
		return out;
	}
	for (size_t c = 0; c < trace.after.cells.size() && out.size() < MAX_MESSAGES; ++c) {
		if (dry_solute(table, trace.after.cells[c])) {
			out.push_back(text("X2: step %lld: cell %lld holds a dissolved species and no liquid", static_cast<long long>(trace.step), static_cast<long long>(c)));
		}
	}
	return out;
}

Violations check_X3(const SpeciesTable &table, const StepTrace &trace) {
	Violations out;
	if (!trace.thermal) {
		return out;
	}
	for (size_t c = 0; c < trace.after.cells.size() && out.size() < MAX_MESSAGES; ++c) {
		if (trace.before.cells[c] == trace.after.cells[c]) {
			continue;
		}
		const double after = ionic_strength(table, trace.after.cells[c]);
		if (!(after > MOST_IONIC_STRENGTH * (1.0 + 1e-6))) {
			continue;
		}
		// (Stage 563) a quantum's rounding is that of what the cell holds: a film of 16,490 quanta of water is known to a
		// part in 16,490, not in a million
		double liquid = 0.0;
		for (size_t s = trace.after.cells[c].amount.first(); s < static_cast<size_t>(table.species_count()); s = trace.after.cells[c].amount.after(s)) {
			if (table.species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Liquid) {
				liquid += static_cast<double>(trace.after.cells[c].amount[s]);
			}
		}
		const double rounding = std::max(1e-6, liquid > 0.0 ? 1.0 / liquid : 0.0);
		const double before = ionic_strength(table, trace.before.cells[c]);
		if (after > std::max(before, MOST_IONIC_STRENGTH) * (1.0 + rounding)) {
			char buffer[200];
			std::snprintf(buffer, sizeof buffer, "X3: step %lld: cell %lld's solution is carried past the activity model's range: ionic strength %.6g after, %.6g before (at most %.6g)",
					static_cast<long long>(trace.step), static_cast<long long>(c), after, before, MOST_IONIC_STRENGTH);
			out.push_back(buffer);
		}
	}
	return out;
}

Violations check_S1(const SpeciesTable &table, const StepTrace &trace) {
	Violations out;
	if (!trace.thermal) {
		return out;
	}
	for (size_t c = 0; c < trace.after.cells.size() && out.size() < MAX_MESSAGES; ++c) {
		const Thermo &t = thermo_of(table, trace, trace.after, c);
		if (!t.t_ok) {
			continue; // T3 reports it
		}
		const double kelvin = t.kelvin, s = t.s;
		const bool has_entropy = t.s_ok;
		if (!finite(kelvin) || (has_entropy && !finite(s))) {
			out.push_back(text("S1: step %lld: cell %lld has a temperature or an entropy that is not finite", static_cast<long long>(trace.step), static_cast<long long>(c)));
		}
	}
	return out;
}

Violations check_V1(const SpeciesTable &table, const StepTrace &trace) {
	Violations out;
	if (!trace.thermal) {
		return out;
	}
	for (size_t c = 0; c < trace.after.cells.size() && out.size() < MAX_MESSAGES; ++c) {
		const CellMeta &meta = trace.meta[c];
		if (!meta.rigid || meta.sealed) {
			continue; // a sealed cell is full by definition: its pressure follows (Stage 28)
		}
		const bool holds_over = (meta.off & process_bit(Process::Overflow)) != 0; // (Stage 266: it holds what would spill)
		const Thermal thermal = thermal_state(table, trace.after.cells[c], &meta);
		if (!thermal.defined || !(thermal.temperature > 0.0)) {
			continue; // T3 reports it
		}
		CellMeta open; // (Stage 101: as an open cell, of its room)
		open.room = meta.room;
		const Fill fill = fill_of(table, trace.after.cells[c], thermal.temperature, &open);
		if (!fill.defined) {
			out.push_back(text("V1: step %lld: rigid cell %lld holds a condensed species whose molar volume is unknown", static_cast<long long>(trace.step),
					static_cast<long long>(c)));
			continue;
		}
		// (Stage 264) its liquid over its volume, within its brim: full with no gas at all (V2 holds it to its brim)
		const double room = std::max(meta.volume, std::min(fill.condensed, meta.volume + meta.brim));
		const double excess = fill.gas + fill.condensed - room;
		const double tolerance = static_cast<double>(table.species_count() + 1) * MOL_PER_QUANTUM * GAS_CONSTANT * thermal.temperature / meta.room + 1e-9 * meta.volume;
		const bool starved = c < trace.starved.size() && trace.starved[c] != 0;
		// (Stage 768) a boiling cell's room its vapour takes (its swell) may stand empty of gas: what the swell spilled
		if ((excess > tolerance && !holds_over) || (excess < -tolerance - (meta.sealed ? 0.0 : meta.swell) && !starved)) {
			char buffer[200];
			std::snprintf(buffer, sizeof buffer, "V1: step %lld: rigid cell %lld of %.6g m^3 is %s by %.6g m^3", static_cast<long long>(trace.step),
					static_cast<long long>(c), meta.volume, excess > 0.0 ? "over-full" : "under-full", excess > 0.0 ? excess : -excess);
			out.push_back(buffer);
		}
	}
	return out;
}

Violations check_V3(const SpeciesTable &table, const StepTrace &trace) {
	Violations out;
	if (trace.meta.size() != trace.after.cells.size()) {
		return out; // a world without cell kinds has no rigid cells
	}
	for (const Edge &e : trace.edges) {
		if (!cell_in(trace, e.a) || !cell_in(trace, e.b)) {
			return out; // C7's
		}
	}
	std::vector<uint8_t> sealed(trace.meta.size(), 0);
	for (const CellId cell : sealed_cells(trace.meta, trace.edges)) {
		sealed[static_cast<size_t>(cell.index)] = 1;
	}
	// (Stage 88) a sealed vessel's layers stand at its pressure: marked so exactly when their column's top is sealed
	std::vector<uint8_t> pressed(trace.meta.size(), 0);
	for (const CellId cell : pressed_cells(trace.meta, trace.edges)) {
		pressed[static_cast<size_t>(cell.index)] = 1;
	}
	for (size_t c = 0; c < trace.meta.size() && out.size() < MAX_MESSAGES; ++c) {
		if (trace.meta[c].layer && trace.meta[c].pressed != (pressed[c] != 0)) {
			out.push_back(text(trace.meta[c].pressed ? "V3: step %lld: layer %lld is marked at a sealed vessel's pressure, but its column's top is not sealed"
													 : "V3: step %lld: layer %lld is not marked at its vessel's pressure, but its column's top is sealed",
					static_cast<long long>(trace.step), static_cast<long long>(c)));
		}
	}
	for (size_t c = 0; c < trace.meta.size() && out.size() < MAX_MESSAGES; ++c) {
		const CellMeta &meta = trace.meta[c];
		if (meta.sealed != (sealed[c] != 0)) {
			out.push_back(text(meta.sealed ? "V3: step %lld: cell %lld is marked sealed, but it has a gas path to an elastic cell" : "V3: step %lld: cell %lld is marked open, but it has no gas path to an elastic cell",
					static_cast<long long>(trace.step), static_cast<long long>(c)));
			continue;
		}
		if (!meta.sealed) {
			continue;
		}
		bool gas = false;
		for (size_t s = trace.after.cells[c].amount.first(); s < trace.after.cells[c].amount.size(); s = trace.after.cells[c].amount.after(s)) {
			gas = gas || (trace.after.cells[c].amount[s] > 0 && table.species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Gas);
		}
		// no room for its gas: (Stage 67, its liquids grown) at any temperature that holds its energy, when open it would
		// have one; in a world without temperatures, at 25 C (Stage 79: a world with them is held at its own, not at
		// 25 C: a syringe full of water at 20 C has room its water would not leave at 25 C)
		const Fill fill = fill_of(table, trace.after.cells[c], T0);
		const bool roomless = fill.defined && ((!trace.thermal && !(fill.condensed < meta.volume)) ||
				(trace.thermal && !thermal_state(table, trace.after.cells[c], &meta).defined && thermal_state(table, trace.after.cells[c]).defined));
		if (gas && roomless) {
			out.push_back(text("V3: step %lld: sealed cell %lld leaves its gas no room: its pressure is not defined", static_cast<long long>(trace.step), static_cast<long long>(c)));
		}
	}
	return out;
}

Violations check_V4(const SpeciesTable &, const StepTrace &trace) {
	Violations out;
	for (size_t t = 0; t < trace.tubes.size() && out.size() < MAX_MESSAGES; ++t) {
		const Tube &tube = trace.tubes[t];
		if (tube.off) {
			continue; // (Stage 97: taken off, its cells retired)
		}
		double sum = 0.0;
		bool known = true;
		for (const CellId cell : tube.cells) {
			if (!cell_in(trace, cell) || static_cast<size_t>(cell.index) >= trace.meta.size()) {
				known = false; // C7's
				break;
			}
			const auto c = static_cast<size_t>(cell.index);
			const double volume = trace.meta[c].volume;
			sum += volume;
			if (!(volume >= 0.0) || trace.meta[c].tube != static_cast<int32_t>(t)) {
				out.push_back(text(volume >= 0.0 ? "V4: step %lld: cell %lld is in tube %lld's row but not marked its own" : "V4: step %lld: cell %lld of tube %lld has a span below nought",
						static_cast<long long>(trace.step), static_cast<long long>(c), static_cast<long long>(t)));
			}
		}
		const double whole = tube.volume();
		if (known && !(std::fabs(sum - whole) <= 1e-9 * whole)) {
			char buffer[200];
			std::snprintf(buffer, sizeof buffer, "V4: step %lld: tube %lld of %.9g m^3 holds slugs of %.9g m^3", static_cast<long long>(trace.step), static_cast<long long>(t), whole, sum);
			out.push_back(buffer);
		}
	}
	return out;
}

Violations check_V2(const SpeciesTable &table, const StepTrace &trace) {
	Violations out;
	if (trace.meta.size() != trace.after.cells.size()) {
		return out;
	}
	for (size_t c = 0; c < trace.after.cells.size() && out.size() < MAX_MESSAGES; ++c) {
		const CellMeta &meta = trace.meta[c];
		if (!meta.rigid || (!meta.sealed && (meta.off & process_bit(Process::Overflow)) != 0)) {
			continue; // (Stage 266: an open one the overflow is held off in holds what would spill)
		}
		// (Stage 88) a sealed cell's liquids at its own pressure: squeezed, they fit; its solids alone can be too much
		const Fill fill = fill_of(table, trace.after.cells[c], volume_kelvin(table, trace, c), meta.sealed ? &meta : nullptr);
		// (Stage 264) an open one's liquid may stand over its brim
		const double holds = meta.sealed ? meta.volume : std::max(meta.volume + meta.brim - meta.swell, 0.0); // (Stage 768: less its vapour's room)
		if (fill.defined && fill.condensed > holds * (1.0 + 1e-12)) {
			char buffer[200];
			std::snprintf(buffer, sizeof buffer, "V2: step %lld: rigid cell %lld of %.6g m^3 holds %.6g m^3 of solids and liquids", static_cast<long long>(trace.step),
					static_cast<long long>(c), meta.volume, fill.condensed);
			out.push_back(buffer);
		}
	}
	return out;
}

Violations check_P1(const SpeciesTable &table, const StepTrace &trace, std::span<const Reaction> equilibria, const ReactionsBySpecies *by) {
	Violations out;
	if (!trace.thermal || equilibria.empty()) {
		return out;
	}
	ReactionsBySpecies found;
	if (by == nullptr) {
		found = equilibria_by_species(table, equilibria);
		by = &found;
	}
	std::vector<uint64_t> could; // (Stage 525) those the cell holds something for: no other can go either way
	const int64_t slack = table.species_count() + 1; // quanta: what moving gas rounds by
	// (Stage 441) a cell with a face to a gas (a wall's ring) is held to no equilibrium: its condensate goes to and from
	// the gas across the face (Simulation::deposit_on_walls, WD1), never settled in it
	std::vector<char> faces(trace.after.cells.size(), 0);
	for (const Edge &e : trace.edges) {
		if (e.deposit > 0.0 && !e.column && e.a.index >= 0 && static_cast<size_t>(e.a.index) < faces.size()) { // (Stage 838: a layer's surface is no ring: it settles)
			faces[static_cast<size_t>(e.a.index)] = 1;
		}
	}
	for (size_t c = 0; c < trace.after.cells.size(); ++c) {
		if (trace.meta[c].reservoir || trace.meta[c].frozen || (trace.meta[c].off & process_bit(Process::Settle)) != 0 || faces[c] != 0) {
			continue; // (Stage 61: a frozen cell's state stands as it was; no process holds it to its equilibria; Stage 266: nor
					  // one the settling is held off in)
		}
		const CellState &cell = trace.after.cells[c];
		// (Stage 119) the cell's thermal state and its gas worked out once for all its equilibria, not once each (the same
		// functions of the same state); (Stage 113) its mixtures made once and only for an equilibrium that can go: what is
		// asked first of each is whether it can go at all (a check of every cell against every fast equilibrium made them
		// for each, 3 ms of a frame's step on a bench of solutions and test tubes)
		std::optional<CellMixtures> mixtures;
		std::optional<Thermal> thermal;
		double gas = -1.0;
		by->mark(cell.amount, could);
		for (size_t e = next_bit(could.data(), equilibria.size(), 0); e < equilibria.size(); e = next_bit(could.data(), equilibria.size(), e + 1)) {
			const Reaction &reaction = equilibria[e];
			if (reaction.table() != &table) {
				continue;
			}
			if (feasible_extent(cell, reaction.terms(), true) <= 0 && feasible_extent(cell, reaction.terms(), false) <= 0) {
				continue; // it can go neither way, whatever its affinity (below): no probe for it (Stage 68)
			}
			if (!mixtures) {
				mixtures = cell_mixtures(table, cell);
			}
			if (stands(table, *mixtures, reaction.terms())) {
				continue; // (Stage 63) past the activity model's range, an equilibrium among dissolved species stands
			}
			if (!thermal) {
				thermal = thermal_state(table, cell, meta_of(trace, c));
			}
			const AffinityProbe probe(table, cell, reaction.terms(), *thermal, meta_of(trace, c), *mixtures);
			double a = 0.0;
			if (!probe.at(0.0, a) || a == 0.0 || a != a) {
				continue;
			}
			// (Stage 160) an affinity under a part in 1e10 of RT is none. The step's own settling stops at this probe's
			// own change of sign, so the two never differed; a cell settled by its solve is at its balance as near as
			// the solve's numbers come, a part in 1e13 of an amount: a dozen quanta of 1e14. The floor is under the
			// slack below (`slack` quanta) for every reaction with a species of fewer than 2e12 quanta: it is felt
			// only where all of a reaction's species are more.
			if (std::fabs(a) <= 1e-10 * GAS_CONSTANT * thermal->temperature) {
				continue;
			}
			const bool forward = a > 0.0;
			const int64_t feasible = feasible_extent(cell, reaction.terms(), forward);
			if (feasible <= 0) {
				continue; // nothing left to go that way: dry, or no vapour
			}
			// (Stage 256) a cell past the range already: what would strengthen it further is held (the step's settling, as
			// a rated reaction's, Stage 130)
			if (mixtures->ionic > MOST_IONIC_STRENGTH && strengthens(table, reaction.terms(), forward)) {
				continue;
			}
			// (Stage 85) no further than the activity model's range (thermo.hpp, within_range): held at its edge, within
			// the slack of it, the equilibrium has gone as far as it may
			const int64_t most = within_range(table, *mixtures, reaction.terms(), forward, feasible);
			if (most < feasible && most <= slack) {
				continue;
			}
			// Gas moved after the equilibrium was taken is rounded to whole
			// quanta, up to `slack` of each species: that shifts the log of a
			// gas's mole fraction by up to slack / n_i (its own amount) plus
			// slack / (the cell's gas), and the affinity by RT times the sum
			// over the reaction's gases of |nu_i| times that. A minor gas (the
			// steam over a cold condenser) moves far more than the whole gas.
			if (gas < 0.0) {
				gas = 0.0;
				for (size_t s = cell.amount.first(); s < cell.amount.size(); s = cell.amount.after(s)) {
					if (cell.amount[s] > 0 && table.species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Gas) {
						gas += static_cast<double>(cell.amount[s]);
					}
				}
			}
			double shift = 0.0; // in the log of the activities, summed over the reaction's gases
			for (const Term &t : reaction.terms()) {
				const auto n = static_cast<double>(cell.amount[static_cast<size_t>(t.species.index)]);
				if (table.species(t.species).phase == Phase::Gas && n > 0.0 && gas > 0.0) {
					shift += static_cast<double>(t.nu < 0 ? -t.nu : t.nu) * static_cast<double>(slack) * (1.0 / n + 1.0 / gas);
				}
			}
			const double rounding = shift * GAS_CONSTANT * thermal->temperature;
			if ((forward ? a : -a) <= rounding) {
				continue;
			}
			// otherwise, after the slack or all there is, the direction must be spent
			const int64_t ahead = most < slack ? most : slack;
			// (Stage 175) all there is that way lies within the slack: the direction is spent as near as whole quanta
			// come, whatever its affinity. (A film held at the activity model's edge is at a balance its affinities do
			// not show: each reaction that would strengthen it keeps an affinity the edge holds. Alum's dish, 31 uL at
			// 19.995 mol/kg, kept 13 quanta of hydrogen ion for its hydroxide's dissolution, four of extent, at 21 kJ/mol.)
			if (ahead >= feasible) {
				continue;
			}
			double beyond = 0.0;
			const bool has = probe.at(static_cast<double>(forward ? ahead : -ahead), beyond);
			if (has && (forward ? beyond > 0.0 : beyond < 0.0) && out.size() < MAX_MESSAGES) {
				char buffer[240];
				std::snprintf(buffer, sizeof buffer, "P1: step %lld: cell %lld is not at the equilibrium of %s: affinity %.6g J/mol, still %.6g after %lld quanta",
						static_cast<long long>(trace.step), static_cast<long long>(c), std::string(reaction.id()).c_str(), a, beyond, static_cast<long long>(ahead));
				out.push_back(buffer);
			}
		}
	}
	return out;
}

// each top's columns (Stage 112: one, or a split vessel's two side by side): its lowers along the open column edges,
// each a chain of layers down from it
namespace {
struct Chains {
	std::vector<std::vector<int32_t>> lowers;
	std::vector<uint8_t> lower;
};
Chains chains_of(const StepTrace &trace) {
	const size_t cells = trace.after.cells.size();
	Chains out{ std::vector<std::vector<int32_t>>(cells), std::vector<uint8_t>(cells, 0) };
	for (const Edge &e : trace.edges) {
		if (e.open && e.column && static_cast<size_t>(e.a.index) < cells && static_cast<size_t>(e.b.index) < cells) {
			out.lowers[static_cast<size_t>(e.b.index)].push_back(e.a.index);
			out.lower[static_cast<size_t>(e.a.index)] = 1;
		}
	}
	return out;
}
} // namespace

// (Stage 266) a column the column's part is held off in, in any of its cells: what stratifying keeps it to, it is not
bool column_held_off(const StepTrace &trace, const Chains &chains, size_t top) {
	const size_t cells = trace.meta.size();
	const auto off = [&](size_t c) { return c < cells && (trace.meta[c].off & process_bit(Process::Column)) != 0; };
	if (off(top)) {
		return true;
	}
	for (const int32_t head : chains.lowers[top]) {
		size_t hops = 0;
		for (int32_t at = head; at >= 0 && static_cast<size_t>(at) < cells && hops++ < cells;) {
			if (off(static_cast<size_t>(at))) {
				return true;
			}
			const std::vector<int32_t> &next = chains.lowers[static_cast<size_t>(at)];
			at = next.empty() ? -1 : next.front();
		}
	}
	return false;
}

Violations check_CL1(const SpeciesTable &table, const StepTrace &trace) {
	Violations out;
	const size_t cells = trace.after.cells.size();
	const Chains chains = chains_of(trace);
	for (size_t top = 0; top < cells && out.size() < MAX_MESSAGES; ++top) {
		if (chains.lowers[top].empty() || chains.lower[top] || column_held_off(trace, chains, top)) {
			continue;
		}
		const CellMeta &m = trace.meta[top];
		double held = 0.0; // m^3 of solids and liquids, the whole column's (every side's)
		const Fill own = fill_of(table, trace.after.cells[top], volume_kelvin(table, trace, top));
		held += own.defined ? own.condensed : 0.0;
		double gas = own.defined ? own.gas : 0.0; // (Stage 838) what of it is gas: a sealed column with none is full by definition
		for (const int32_t head : chains.lowers[top]) {
			bool gap = false;
			size_t hops = 0;
			for (int32_t at = head; at >= 0 && static_cast<size_t>(at) < cells && hops++ < cells;) {
				const CellState &c = trace.after.cells[static_cast<size_t>(at)];
				const bool none = std::all_of(c.amount.begin(), c.amount.end(), [](int64_t a) { return a == 0; });
				if (!none && gap) {
					out.push_back(text("CL1: step %lld: layer %lld of column %lld holds something under an empty layer", static_cast<long long>(trace.step), static_cast<long long>(at),
							static_cast<long long>(top)));
					break;
				}
				gap = gap || none;
				const Fill f = fill_of(table, c, volume_kelvin(table, trace, static_cast<size_t>(at)));
				held += f.defined ? f.condensed : 0.0;
				gas += f.defined ? f.gas : 0.0;
				const std::vector<int32_t> &next = chains.lowers[static_cast<size_t>(at)];
				at = next.empty() ? -1 : next.front();
			}
		}
		// (Stage 264: an open top holds its brim's over the column's volume, as overflow() lets it)
		const double holds = m.sealed ? m.column_volume : std::max(m.column_volume + m.brim - m.swell, 0.0); // (Stage 768)
		// (Stage 838) a sealed column of liquid alone (a thermometer's bulb: every column's top its headspace, and it has
		// none) is full by definition, its pressure following, as V1 holds a sealed cell (Stage 28)
		const bool full = m.sealed && !(gas > 0.0);
		if (m.column_volume > 0.0 && (m.volume > m.column_volume * (1.0 + 1e-12) || (held > holds * (1.0 + 1e-9) && !full))) {
			char buffer[240];
			std::snprintf(buffer, sizeof buffer, "CL1: step %lld: column %lld of %.6g m^3 has a top of %.6g m^3 and holds %.6g m^3 of solids and liquids", static_cast<long long>(trace.step),
					static_cast<long long>(top), m.column_volume, m.volume, held);
			out.push_back(buffer);
		}
	}
	return out;
}

Violations check_CL2(const SpeciesTable &table, const StepTrace &trace) {
	Violations out;
	const size_t cells = trace.after.cells.size();
	if (trace.meta.size() != cells) {
		return out;
	}
	const Chains chains = chains_of(trace);
	std::vector<int32_t> top_of(cells, -1), side_of(cells, -1); // each layer's top, and its chain under it (0, 1)
	for (size_t top = 0; top < cells && out.size() < MAX_MESSAGES; ++top) {
		const std::vector<int32_t> &heads = chains.lowers[top];
		if (heads.empty() || chains.lower[top]) {
			continue;
		}
		const bool split = heads.size() == 2;
		const bool kept = !column_held_off(trace, chains, top); // (Stage 266: what its contents are is stratifying's)
		if (heads.size() > 2) {
			out.push_back(text("CL2: step %lld: column %lld has %lld sides", static_cast<long long>(trace.step), static_cast<long long>(top), static_cast<long long>(heads.size())));
			continue;
		}
		double shares = 0.0;
		int sides = 0;
		for (size_t k = 0; k < heads.size(); ++k) {
			const CellMeta &head = trace.meta[static_cast<size_t>(heads[k])];
			shares += head.share;
			sides |= 1 << head.side;
			double held = 0.0;
			size_t hops = 0;
			for (int32_t at = heads[k]; at >= 0 && static_cast<size_t>(at) < cells && hops++ < cells;) {
				const CellMeta &m = trace.meta[static_cast<size_t>(at)];
				top_of[static_cast<size_t>(at)] = static_cast<int32_t>(top);
				side_of[static_cast<size_t>(at)] = static_cast<int32_t>(k);
				if (m.share != head.share || m.side != head.side || m.held != head.held || !(m.divider == head.divider) || (split ? !(m.share > 0.0) : m.share != 0.0) ||
						(!split && m.divider.thickness != 0.0)) {
					out.push_back(text("CL2: step %lld: layer %lld of column %lld stands on another side, or another share, than its column's head", static_cast<long long>(trace.step),
							static_cast<long long>(at), static_cast<long long>(top)));
					break;
				}
				const Fill f = fill_of(table, trace.after.cells[static_cast<size_t>(at)], volume_kelvin(table, trace, static_cast<size_t>(at)));
				held += f.defined ? f.condensed : 0.0;
				const std::vector<int32_t> &next = chains.lowers[static_cast<size_t>(at)];
				at = next.empty() ? -1 : next.front();
			}
			const double whole = trace.meta[top].column_volume;
			// (while the other holds anything: a side emptied as the two join leaves this one the whole)
			const bool other_holds = split && [&] {
				size_t n = 0;
				for (int32_t at = heads[1 - k]; at >= 0 && static_cast<size_t>(at) < cells && n++ < cells;) {
					const CellState &c = trace.after.cells[static_cast<size_t>(at)];
					if (std::any_of(c.amount.begin(), c.amount.end(), [](int64_t a) { return a != 0; })) {
						return true;
					}
					const std::vector<int32_t> &next = chains.lowers[static_cast<size_t>(at)];
					at = next.empty() ? -1 : next.front();
				}
				return false;
			}();
			if (kept && split && other_holds && whole > 0.0 && held > head.share * whole * (1.0 + 1e-9)) {
				char buffer[200];
				std::snprintf(buffer, sizeof buffer, "CL2: step %lld: a side of column %lld holds %.6g m^3, past its share of the vessel", static_cast<long long>(trace.step),
						static_cast<long long>(top), held);
				out.push_back(buffer);
			}
		}
		if (split && (std::fabs(shares - 1.0) > 1e-12 || sides != 3)) {
			out.push_back(text("CL2: step %lld: the two sides of column %lld are not a left and a right that share it whole", static_cast<long long>(trace.step), static_cast<long long>(top)));
		}
	}
	// a side edge joins a layer to one beside it: of one vessel, on the other side
	for (size_t i = 0; i < trace.edges.size() && out.size() < MAX_MESSAGES; ++i) {
		const Edge &e = trace.edges[i];
		if (!e.open || !e.side) {
			continue;
		}
		const auto a = static_cast<size_t>(e.a.index), b = static_cast<size_t>(e.b.index);
		if (a >= cells || b >= cells || top_of[a] < 0 || top_of[a] != top_of[b] || side_of[a] == side_of[b] || e.column) {
			out.push_back(text("CL2: step %lld: side edge %lld joins no two layers beside each other", static_cast<long long>(trace.step), static_cast<long long>(i)));
		}
	}
	return out;
}

// (Stage 900, GAME_SPEC §6 "A membrane between two vessels") CL3: a mouth's terms and its membrane edges
Violations check_CL3(const SpeciesTable &, const StepTrace &trace) {
	Violations out;
	const size_t cells = trace.after.cells.size();
	if (trace.meta.size() != cells) {
		return out;
	}
	const Chains chains = chains_of(trace);
	// each cell's column's top (a vessel's column, its cells from its top down along its chains)
	std::vector<int32_t> top_of(cells, -1);
	for (size_t top = 0; top < cells; ++top) {
		const CellMeta &m = trace.meta[top];
		if (chains.lower[top] || m.layer || !(m.column_volume > 0.0)) {
			continue;
		}
		top_of[top] = static_cast<int32_t>(top);
		for (const int32_t head : chains.lowers[top]) {
			size_t hops = 0;
			for (int32_t at = head; at >= 0 && static_cast<size_t>(at) < cells && hops++ < cells;) {
				top_of[static_cast<size_t>(at)] = static_cast<int32_t>(top);
				const std::vector<int32_t> &next = chains.lowers[static_cast<size_t>(at)];
				at = next.empty() ? -1 : next.front();
			}
		}
	}
	const auto split = [&](size_t top) {
		return chains.lowers[top].size() > 1 || std::any_of(chains.lowers[top].begin(), chains.lowers[top].end(), [&](int32_t h) { return trace.meta[static_cast<size_t>(h)].share > 0.0; });
	};
	// a mouth: into another vessel's top, neither split nor frozen, at a height within it, of an area and an L_p above nought
	std::vector<uint8_t> good(cells, 0);
	for (size_t top = 0; top < cells && out.size() < MAX_MESSAGES; ++top) {
		const CellMeta::Mouth &mouth = trace.meta[top].mouth;
		if (mouth.into < 0) {
			continue;
		}
		const auto into = static_cast<size_t>(mouth.into);
		const bool ok = into < cells && into != top && top_of[top] == static_cast<int32_t>(top) && top_of[into] == mouth.into && !split(top) && !split(into) && !trace.meta[top].frozen &&
				!trace.meta[into].frozen && mouth.height >= 0.0 && mouth.height <= column_height(trace.meta[into], trace.meta[into].column_volume) && mouth.area > 0.0 &&
				std::isfinite(mouth.area) && mouth.membrane.water_permeability > 0.0;
		good[top] = ok ? 1 : 0;
		if (!ok) {
			out.push_back(text("CL3: step %lld: column %lld's mouth is into no other whole vessel's liquid, or its height, area or membrane is none", static_cast<long long>(trace.step),
					static_cast<long long>(top)));
		}
	}
	// an open membrane edge joins a cell of a mouth's column to one of its outer's: liquid alone, never a column's or a side's
	for (size_t i = 0; i < trace.edges.size() && out.size() < MAX_MESSAGES; ++i) {
		const Edge &e = trace.edges[i];
		if (!e.open || !e.membrane) {
			continue;
		}
		const auto a = static_cast<size_t>(e.a.index), b = static_cast<size_t>(e.b.index);
		const int32_t ta = a < cells ? top_of[a] : -1, tb = b < cells ? top_of[b] : -1;
		if (ta < 0 || tb < 0 || ta == tb || trace.meta[static_cast<size_t>(ta)].mouth.into != tb || !good[static_cast<size_t>(ta)] || e.column || e.side || e.phases != PHASES_LIQUID) {
			out.push_back(text("CL3: step %lld: membrane edge %lld joins no mouth's column to the one it stands in", static_cast<long long>(trace.step), static_cast<long long>(i)));
		}
	}
	return out;
}

Violations check_E1(const SpeciesTable &table, const StepTrace &trace) {
	Violations out;
	for (const Exchanged &x : trace.exchanged) {
		if (out.size() >= MAX_MESSAGES) {
			break;
		}
		const bool known = x.edge.index >= 0 && static_cast<size_t>(x.edge.index) < trace.edges.size();
		const Edge *e = known ? &trace.edges[static_cast<size_t>(x.edge.index)] : nullptr;
		const bool joins = e != nullptr && e->open && (e->exchange > 0.0 || e->convection > 0.0) && (e->phases & PHASES_GAS) != 0 && // (Stage 111: or by buoyancy)
				((e->a == x.from && e->b == x.to) || (e->a == x.to && e->b == x.from));
		const bool gas = x.species.index >= 0 && x.species.index < static_cast<int32_t>(table.species_count()) && table.species(x.species).phase == Phase::Gas;
		// at most what takes the two fractions to equal, and a quantum besides (the move is a whole number of them)
		const double most = x.gas_from > 0.0 && x.gas_to > 0.0 ? (x.x_from - x.x_to) / (1.0 / x.gas_from + 1.0 / x.gas_to) : 0.0;
		if (!joins || !gas) {
			out.push_back(text("E1: step %lld: a gas exchanged along edge %lld, which does not exchange gas between those cells", static_cast<long long>(trace.step),
					static_cast<long long>(x.edge.index)));
		} else if (x.moved <= 0 || x.x_from < x.x_to) {
			out.push_back(text("E1: step %lld: species %lld moved against its mole fraction, or nothing", static_cast<long long>(trace.step), static_cast<long long>(x.species.index)));
		} else if (static_cast<double>(x.moved - 1) * MOL_PER_QUANTUM > most * (1.0 + 1e-12)) {
			out.push_back(text("E1: step %lld: species %lld moved %lld quanta, past equal fractions", static_cast<long long>(trace.step), static_cast<long long>(x.species.index),
					static_cast<long long>(x.moved)));
		}
	}
	return out;
}

Violations check_U1(const SpeciesTable &table, const StepTrace &trace) {
	Violations out;
	const auto say = [&](const char *what, long long edge) {
		if (out.size() < MAX_MESSAGES) {
			out.push_back(text("U1: step %lld: pump %lld ", static_cast<long long>(trace.step), edge) + what);
		}
	};
	std::vector<char> seen(trace.edges.size(), 0);
	for (const Pumped &x : trace.pumped) {
		const auto i = static_cast<size_t>(x.edge.index);
		const Edge *e = x.edge.index >= 0 && i < trace.edges.size() ? &trace.edges[i] : nullptr;
		if (e == nullptr || !e->open || !e->pumps || e->a != x.from || e->b != x.to || e->pump_work < 0 || static_cast<size_t>(e->pump_work) >= trace.edges.size() || seen[i] != 0) {
			say("moved along an edge that is not a pump's, or twice", x.edge.index);
			continue;
		}
		seen[i] = 1;
		// its sweep at the giver's pressure over its least (a quantum of each gas besides: whole quanta, carried)
		const double most = (x.from_pa - e->pump_least) * e->pump * trace.seconds / (GAS_CONSTANT * x.kelvin) + static_cast<double>(table.species_count()) * MOL_PER_QUANTUM;
		if (!(x.from_pa > e->pump_least) || !(x.mol > 0.0) || x.mol > most * (1.0 + 1e-9)) {
			say("moved more than it sweeps", x.edge.index);
		}
		// its compression from the pressure its giver was left at, which its sweep lowers and nothing raises
		if (!(x.left_pa > 0.0) || x.left_pa > x.from_pa) {
			say("left its giver at a pressure above the one it found", x.edge.index);
		}
		const double up = x.to_pa > x.left_pa ? x.mol * GAS_CONSTANT * std::max(x.kelvin, x.to_kelvin) * chem::log(x.to_pa / x.left_pa) / e->pump_efficiency : 0.0; // (Stage 269: at the warmer)
		if (std::fabs(static_cast<double>(x.work) - up / JOULE_PER_QUANTUM) > 0.5 + 1e-9 * up / JOULE_PER_QUANTUM) {
			say("did other work than its compression over its efficiency", x.edge.index);
		}
		// the ledger along its two edges: its gas and their enthalpy, its work
		int64_t moved = 0, energy = 0, worked = 0;
		bool other = false;
		std::vector<SpeciesAmount> all;
		for (const LedgerEntry &entry : trace.ledger) {
			if (entry.kind != LedgerEntry::Kind::Transfer) {
				continue;
			}
			if (entry.edge == x.edge) {
				other = other || entry.from != x.from;
				energy += entry.energy.quanta;
				for (const SpeciesAmount &d : entry.delta) {
					moved += d.amount.quanta;
					other = other || table.species(d.species).phase != Phase::Gas;
					all.push_back(d);
				}
			} else if (entry.edge.index == e->pump_work) {
				other = other || !entry.delta.empty() || entry.to != x.to;
				worked += entry.energy.quanta;
			}
		}
		if (other || std::fabs(static_cast<double>(moved) * MOL_PER_QUANTUM - x.mol) > 0.5 * MOL_PER_QUANTUM || energy != x.carried || worked != x.work) {
			say("is not what its ledger moved", x.edge.index);
		} else if (energy != enthalpy_carried(table, all, x.kelvin).quanta) {
			say("carried other than its gas's enthalpy at the giver's temperature", x.edge.index);
		}
	}
	// nothing moved along a pump's edge that it did not report
	for (const LedgerEntry &entry : trace.ledger) {
		const auto i = static_cast<size_t>(entry.edge.index);
		if (entry.kind == LedgerEntry::Kind::Transfer && entry.edge.index >= 0 && i < trace.edges.size() && trace.edges[i].pumps && seen[i] == 0) {
			say("moved what it did not report", entry.edge.index);
		}
	}
	return out;
}

Violations check_BF1(const SpeciesTable &table, const StepTrace &trace) {
	Violations out;
	const auto say = [&](const char *what, long long edge) {
		if (out.size() < MAX_MESSAGES) {
			out.push_back(text("BF1: step %lld: burner's feed %lld ", static_cast<long long>(trace.step), edge) + what);
		}
	};
	std::vector<char> seen(trace.edges.size(), 0);
	for (const Burned &x : trace.burned) {
		const auto i = static_cast<size_t>(x.edge.index);
		const Edge *e = x.edge.index >= 0 && i < trace.edges.size() ? &trace.edges[i] : nullptr;
		if (e == nullptr || !e->open || !e->feeds || e->feed_air < 0 || static_cast<size_t>(e->feed_air) >= trace.edges.size() || seen[i] != 0) {
			say("burned along an edge that is not a feed's, or twice", x.edge.index);
			continue;
		}
		seen[i] = 1;
		// no more gas than its tap lets by (a quantum of each gas besides: whole quanta, carried)
		if (x.came <= 0 || static_cast<double>(x.came) > e->feed * trace.seconds / MOL_PER_QUANTUM * (1.0 + 1e-9) + static_cast<double>(table.species_count())) {
			say("let by more gas than its tap", x.edge.index);
		}
		// what its gas and the air brought into the zone and what left it, the ledger's own: gases each, at the main's and
		// the air's temperatures; as much of every element out as in; and the heat that left in the zone their difference
		const CellId zone = e->b;
		std::vector<SpeciesAmount> gas, drawn, left, soot; // (Stage 538: and the soot it laid on the walls in its flame)
		int64_t came = 0, kept = 0, gas_energy = 0, drawn_energy = 0, left_energy = 0;
		bool other = false;
		for (const LedgerEntry &entry : trace.ledger) {
			const auto at = static_cast<size_t>(entry.edge.index);
			const Edge *wall = entry.edge.index >= 0 && at < trace.edges.size() && trace.edges[at].soot > 0.0 && trace.edges[at].b == zone ? &trace.edges[at] : nullptr;
			if (entry.kind != LedgerEntry::Kind::Transfer || entry.process != Process::Exchange || !(entry.edge == x.edge || entry.edge.index == e->feed_air || wall != nullptr)) {
				continue;
			}
			if (wall != nullptr) { // one solid, out of the flame into the wall, no more than the wall takes (a quantum carried)
				other = other || !(entry.to == wall->a) || entry.delta.size() != 1 || table.species(entry.delta.front().species).phase != Phase::Solid ||
						static_cast<double>(entry.delta.front().amount.quanta) > wall->soot * trace.seconds / MOL_PER_QUANTUM * (1.0 + 1e-9) + 1.0;
				kept -= entry.energy.quanta;
				soot.insert(soot.end(), entry.delta.begin(), entry.delta.end());
				continue;
			}
			const bool in = entry.to == zone;
			std::vector<SpeciesAmount> &list = entry.edge == x.edge ? gas : in ? drawn : left;
			(entry.edge == x.edge ? gas_energy : in ? drawn_energy : left_energy) += entry.energy.quanta;
			other = other || (entry.edge == x.edge && !in);
			kept += in ? entry.energy.quanta : -entry.energy.quanta;
			for (const SpeciesAmount &d : entry.delta) {
				other = other || table.species(d.species).phase != Phase::Gas;
				came += entry.edge == x.edge ? d.amount.quanta : 0;
				list.push_back(d);
			}
		}
		if (other || came != x.came || kept != x.heat) {
			say("is not what its ledger moved", x.edge.index);
			continue;
		}
		std::array<int64_t, MAX_ELEMENTS> atoms{};
		for (const std::vector<SpeciesAmount> *list : { &gas, &drawn, &left, &soot }) {
			for (const SpeciesAmount &d : *list) {
				for (size_t k = 0; k < atoms.size(); ++k) {
					atoms[k] = wrap_add(atoms[k], wrap_mul(list == &left || list == &soot ? -d.amount.quanta : d.amount.quanta, table.species(d.species).atoms[k]));
				}
			}
		}
		if (std::any_of(atoms.begin(), atoms.end(), [](int64_t a) { return a != 0; })) {
			say("left some of what it burned in its flame, or took of what stood there", x.edge.index);
		}
		// (each entry's enthalpy rounded to its quantum)
		const double slack = 2.0 + static_cast<double>(trace.ledger.size());
		const auto off = [&](int64_t energy, const std::vector<SpeciesAmount> &list, double kelvin) {
			return std::fabs(static_cast<double>(energy) - static_cast<double>(enthalpy_carried(table, list, kelvin).quanta)) > slack;
		};
		if (off(gas_energy, gas, x.gas_kelvin) || off(drawn_energy, drawn, x.air_kelvin) || off(left_energy, left, x.air_kelvin)) {
			say("carried other than its gases' enthalpy at the main's temperature and the air's", x.edge.index);
		}
	}
	for (const LedgerEntry &entry : trace.ledger) { // nothing moved along a feed that it did not report
		const auto i = static_cast<size_t>(entry.edge.index);
		if (entry.kind == LedgerEntry::Kind::Transfer && entry.process != Process::None && entry.edge.index >= 0 && i < trace.edges.size() && trace.edges[i].feeds && seen[i] == 0) {
			say("moved what it did not report", entry.edge.index);
		}
		// (Stage 538) nor along a wall in a flame where no feed burned into that flame
		if (entry.kind == LedgerEntry::Kind::Transfer && entry.process != Process::None && entry.edge.index >= 0 && i < trace.edges.size() && trace.edges[i].soot > 0.0 &&
				std::none_of(trace.burned.begin(), trace.burned.end(), [&](const Burned &x) { const auto f = static_cast<size_t>(x.edge.index); return f < trace.edges.size() && trace.edges[f].b == trace.edges[i].b; })) {
			say("no feed burned, and yet soot was laid along", entry.edge.index);
		}
	}
	return out;
}

Violations check_BF2(const SpeciesTable &table, const StepTrace &trace) {
	Violations out;
	const auto say = [&](const char *what, long long edge) {
		if (out.size() < MAX_MESSAGES) {
			out.push_back(text("BF2: step %lld: wall's face %lld ", static_cast<long long>(trace.step), edge) + what);
		}
	};
	// (a face a vapour deposits on too: that gas is WD1's)
	const auto deposits = [&](const LedgerEntry &entry) {
		return std::any_of(trace.deposited.begin(), trace.deposited.end(), [&](const Deposited &x) { return x.edge == entry.edge && x.species == entry.delta.front().species; });
	};
	const size_t cells = trace.before.cells.size();
	std::vector<char> seen(trace.edges.size(), 0);
	for (const BurntOff &x : trace.burnt_off) {
		const auto i = static_cast<size_t>(x.edge.index);
		const Edge *e = x.edge.index >= 0 && i < trace.edges.size() ? &trace.edges[i] : nullptr;
		if (e == nullptr || !e->open || !(e->burnt > 0.0) || static_cast<size_t>(e->a.index) >= cells || !table.has(x.solid) || table.species(x.solid).phase != Phase::Solid || x.quanta <= 0 || seen[i] != 0) {
			say("burned off no solid, along an edge that burns none, or twice", x.edge.index);
			continue;
		}
		seen[i] = 1;
		int64_t held = trace.before.cells[static_cast<size_t>(e->a.index)].amount[static_cast<size_t>(x.solid.index)]; // (and what a flame laid in the step)
		std::vector<SpeciesAmount> drawn, made;
		int64_t drawn_energy = 0, made_energy = 0;
		bool other = false;
		for (const LedgerEntry &entry : trace.ledger) {
			if (entry.kind != LedgerEntry::Kind::Transfer || entry.delta.empty()) {
				continue;
			}
			if (entry.to == e->a && !(entry.edge == x.edge)) {
				for (const SpeciesAmount &d : entry.delta) {
					held += d.species == x.solid ? d.amount.quanta : 0;
				}
			}
			if (!(entry.edge == x.edge) || deposits(entry)) {
				continue;
			}
			const bool in = entry.to == e->a;
			(in ? drawn_energy : made_energy) += entry.energy.quanta;
			for (const SpeciesAmount &d : entry.delta) {
				other = other || table.species(d.species).phase != Phase::Gas;
				(in ? drawn : made).push_back(d);
			}
		}
		if (static_cast<double>(x.quanta) > static_cast<double>(held) * (1.0 - exp(-e->burnt * trace.seconds)) * (1.0 + 1e-9) + 1.0) {
			say("burned off more than its share of what the wall held", x.edge.index);
		}
		std::array<int64_t, MAX_ELEMENTS> atoms{};
		for (size_t k = 0; k < atoms.size(); ++k) {
			atoms[k] = wrap_mul(x.quanta, table.species(x.solid).atoms[k]);
			for (const SpeciesAmount &d : drawn) {
				atoms[k] = wrap_add(atoms[k], wrap_mul(d.amount.quanta, table.species(d.species).atoms[k]));
			}
			for (const SpeciesAmount &d : made) {
				atoms[k] = wrap_add(atoms[k], wrap_mul(-d.amount.quanta, table.species(d.species).atoms[k]));
			}
		}
		if (other || std::any_of(atoms.begin(), atoms.end(), [](int64_t a) { return a != 0; })) {
			say("is not what its ledger moved: gases alone, every atom of what burned", x.edge.index);
		}
		const double slack = 2.0 + static_cast<double>(trace.ledger.size()); // (each entry's enthalpy rounded to its quantum)
		const auto off = [&](int64_t energy, const std::vector<SpeciesAmount> &list, double kelvin) {
			return std::fabs(static_cast<double>(energy) - static_cast<double>(enthalpy_carried(table, list, kelvin).quanta)) > slack;
		};
		if (off(drawn_energy, drawn, x.gas_kelvin) || off(made_energy, made, x.wall_kelvin)) {
			say("carried other than its gases' enthalpy at the gas's temperature and the wall's", x.edge.index);
		}
	}
	for (const LedgerEntry &entry : trace.ledger) { // nothing crossed such a face that it did not report
		const auto i = static_cast<size_t>(entry.edge.index);
		if (entry.kind == LedgerEntry::Kind::Transfer && !entry.delta.empty() && entry.edge.index >= 0 && i < trace.edges.size() && trace.edges[i].burnt > 0.0 && seen[i] == 0 && !deposits(entry)) {
			say("moved what it did not report", entry.edge.index);
		}
	}
	return out;
}

Violations check_WD1(const SpeciesTable &table, const StepTrace &trace) {
	Violations out;
	const auto say = [&](const char *what, long long edge) {
		if (out.size() < MAX_MESSAGES) {
			out.push_back(text("WD1: step %lld: wall's face %lld ", static_cast<long long>(trace.step), edge) + what);
		}
	};
	const size_t cells = trace.before.cells.size();
	std::vector<char> reported(trace.edges.size(), 0);
	for (const Deposited &x : trace.deposited) {
		const auto i = static_cast<size_t>(x.edge.index);
		const Edge *e = x.edge.index >= 0 && i < trace.edges.size() ? &trace.edges[i] : nullptr;
		if (e == nullptr || !e->open || !(e->deposit > 0.0) || static_cast<size_t>(e->a.index) >= cells || static_cast<size_t>(e->b.index) >= cells || !table.has(x.species) ||
				!table.has(x.solid) || table.species(x.species).phase != Phase::Gas ||
				(table.species(x.solid).phase != Phase::Solid && table.species(x.solid).phase != Phase::Liquid) || x.quanta <= 0) {
			// (Stage 441: a liquid's condensate as a solid's)
			say("moved along an edge that is no wall's face, or other than a gas made a solid or a liquid", x.edge.index);
			continue;
		}
		reported[i] = 1;
		const auto wall = static_cast<size_t>(e->a.index), gas = static_cast<size_t>(e->b.index);
		// down the gas's fraction from its saturation at the wall, as the face read them
		const Term terms[] = { Term{ x.solid, -1 }, Term{ x.species, 1 } };
		// (Stage 838) a layer's surface at its condensed species' activity in the layer's solution, as the face read it
		// (Stage 838) a layer's surface at the activity its condensed had as the face was weighed: the layer as it stood then
		// (a drain's liquid in, a brine's water out, earlier in the step), within what an activity is
		if (x.pressed != 0 && !(e->column && trace.meta[wall].layer && trace.meta[wall].pressed)) {
			say("kept a pressure's share off other than a shut vessel's layer", x.edge.index);
			continue;
		}
		if (e->column && !(x.activity >= 0.0 && x.activity <= 1.0 + 1e-9)) {
			say("weighed a layer's surface at no activity", x.edge.index);
			continue;
		}
		const double saturated = saturation_fraction(table, terms, x.wall_kelvin, x.pa, &trace.meta[gas]) * (e->column ? x.activity : 1.0);
		if (x.taken ? !(std::max(x.began, x.ended) > saturated * (1.0 - 1e-9)) : !(std::min(x.began, x.ended) < saturated * (1.0 + 1e-9))) {
			say(x.taken ? "took a gas under its saturation at the wall" : "gave a gas over its saturation at the wall", x.edge.index);
		}
		// (Stage 584) given back no more than the wall held of its solid as it gave: its own settling may have made it in the
		// step (a dew's last quantum letting go of what was dissolved in it), so not the wall as the step began
		if (!x.taken && x.had < x.quanta) {
			say("gave more than its wall held of its solid", x.edge.index);
		}
		if (!e->column && trace.after.cells[wall].amount[static_cast<size_t>(x.species.index)] != 0) { // (Stage 838: a layer boils in its own settling)
			say("left its gas in the wall's cell", x.edge.index);
		}
		// the ledger along it: that gas, that much, its enthalpy at the giver's temperature. (Stage 584) A gas given back
		// from two of its phases in a step (iodine's crystals, then its melt) is two rows: the ledger's sum is theirs, read
		// once, at the first
		const auto same = [&](const Deposited &y) { return y.edge == x.edge && y.species == x.species && y.taken == x.taken; };
		if (std::find_if(trace.deposited.data(), &x, same) != &x) {
			continue;
		}
		int64_t rows = 0, carried = 0;
		for (const Deposited &y : trace.deposited) {
			if (same(y)) {
				const SpeciesAmount as_gas[] = { SpeciesAmount{ y.species, Amount{ y.quanta } } };
				rows += y.quanta;
				carried += enthalpy_carried(table, as_gas, y.kelvin).quanta - y.pressed; // (Stage 838: a shut layer's pressure's share kept)
			}
		}
		int64_t moved = 0, energy = 0;
		bool other = false, entry_of_its_own = false;
		for (const LedgerEntry &entry : trace.ledger) {
			// (Stage 591) its own way alone: a face read along its height may take at its cold knots and give back at its
			// warm ones in one step, each way's rows the ledger's that way
			if (entry.kind == LedgerEntry::Kind::Transfer && entry.edge == x.edge && !entry.delta.empty() && entry.delta[0].species == x.species &&
					entry.from == (x.taken ? e->b : e->a)) {
				energy += entry.energy.quanta;
				int64_t here = 0;
				bool alone = true;
				for (const SpeciesAmount &d : entry.delta) {
					other = other || d.species != x.species;
					alone = alone && d.species == x.species;
					moved += d.amount.quanta;
					here += d.amount.quanta;
				}
				entry_of_its_own = entry_of_its_own || (alone && here == rows && entry.energy.quanta == carried);
			}
		}
		// (Stage 838) a layer's surface is its column's edge, along which the column's own moves go too (its boiled gas
		// rising: stratify): there its rows are one entry of their own, that gas, that much, that enthalpy
		if (e->column) {
			if (!entry_of_its_own) {
				say("is not what its ledger moved", x.edge.index);
			}
		} else if (other || moved != rows) {
			say("is not what its ledger moved", x.edge.index);
		} else if (energy != carried) {
			say("carried other than its gas's enthalpy at the giver's temperature", x.edge.index);
		}
	}
	// nothing crossed a wall's face that it did not report (Stage 538: what burned off it, BF2's)
	const auto burnt = [&](EdgeId edge) { return std::any_of(trace.burnt_off.begin(), trace.burnt_off.end(), [&](const BurntOff &x) { return x.edge == edge; }); };
	for (const LedgerEntry &entry : trace.ledger) {
		const auto i = static_cast<size_t>(entry.edge.index);
		if (entry.kind == LedgerEntry::Kind::Transfer && !entry.delta.empty() && entry.edge.index >= 0 && i < trace.edges.size() && trace.edges[i].deposit > 0.0 && !trace.edges[i].column && reported[i] == 0 && !burnt(entry.edge)) { // (Stage 838: a column's edge carries its layers' moves too)
			say("moved what it did not report", entry.edge.index); // (its heat, which the face also conducts, is T1's)
		}
	}
	return out;
}

// (Stage 79) a message of any arguments
template <typename... Args>
std::string words(const char *format, Args... args) {
	char buffer[256];
	std::snprintf(buffer, sizeof buffer, format, args...);
	return buffer;
}

// (Stage 88, GAME_SPEC §6, Liquids that give) A sealed vessel is at one pressure: each of its layers that holds
// anything stands, as the step ends, at its top's pressure, within what the step's last equilibria moved after its
// last sizing (a hundredth of it, or 200 Pa: a void just filled by its liquid's vapour, at a few kPa, closes by tens
// of pascals a round).
Violations check_P2(const SpeciesTable &table, const StepTrace &trace) {
	Violations out;
	if (!trace.thermal || trace.meta.size() != trace.after.cells.size()) {
		return out;
	}
	const size_t n = trace.meta.size();
	std::vector<int32_t> above(n, -1);
	for (const Edge &e : trace.edges) {
		if (e.open && e.column && cell_in(trace, e.a) && cell_in(trace, e.b)) {
			above[static_cast<size_t>(e.a.index)] = e.b.index;
		}
	}
	for (size_t c = 0; c < n && out.size() < MAX_MESSAGES; ++c) {
		const CellMeta &meta = trace.meta[c];
		const CellState &cell = trace.after.cells[c];
		if (!meta.layer || !meta.pressed || meta.frozen || std::all_of(cell.amount.begin(), cell.amount.end(), [](int64_t a) { return a == 0; })) {
			continue;
		}
		size_t top = c, hops = 0;
		while (trace.meta[top].layer && above[top] >= 0 && hops++ < n) {
			top = static_cast<size_t>(above[top]);
		}
		if (trace.meta[top].layer || !trace.meta[top].sealed) {
			continue; // V3's
		}
		const Thermal t = thermal_state(table, trace.after.cells[top], &trace.meta[top]);
		if (!t.defined) {
			continue; // T3's
		}
		const Thermal own = thermal_state(table, cell, &meta);
		if (!own.defined) {
			continue; // T3's
		}
		const double mine = own.pressure; // (where it stands against its cushion now)
		if (std::fabs(mine - t.pressure) > std::max(0.01 * t.pressure, 200.0)) {
			char buffer[200];
			std::snprintf(buffer, sizeof buffer, "P2: step %lld: layer %lld stands at %.9g Pa, its sealed vessel's top (cell %lld) at %.9g Pa", static_cast<long long>(trace.step),
					static_cast<long long>(c), mine, static_cast<long long>(top), t.pressure);
			out.push_back(buffer);
		}
	}
	return out;
}

// (Stage 428, GAME_SPEC §6 The head in a column) A column's heads rise down it: a layer's head is the weight over its
// mean depth, more than the weight over the layer above it and so more than that layer's head.
Violations check_P3(const SpeciesTable &, const StepTrace &trace) {
	Violations out;
	if (trace.meta.size() != trace.after.cells.size()) {
		return out;
	}
	const size_t n = trace.meta.size();
	std::vector<int32_t> above(n, -1);
	for (const Edge &e : trace.edges) {
		if (e.open && e.column && cell_in(trace, e.a) && cell_in(trace, e.b)) {
			above[static_cast<size_t>(e.a.index)] = e.b.index;
		}
	}
	for (size_t c = 0; c < n && out.size() < MAX_MESSAGES; ++c) {
		const CellMeta &meta = trace.meta[c];
		if (!meta.layer) {
			continue;
		}
		const int32_t up = above[c];
		const double over = up >= 0 && trace.meta[static_cast<size_t>(up)].layer ? trace.meta[static_cast<size_t>(up)].head : 0.0;
		if (!(meta.head >= 0.0) || meta.head < over - 1e-9 * std::max(over, 1.0)) {
			char buffer[200];
			std::snprintf(buffer, sizeof buffer, "P3: step %lld: layer %lld's head %.9g Pa is under the %.9g Pa of the layer over it", static_cast<long long>(trace.step),
					static_cast<long long>(c), meta.head, over);
			out.push_back(buffer);
		}
	}
	return out;
}

Violations check_SD2(const SpeciesTable &, const StepTrace &trace) {
	Violations out;
	for (size_t c = 0; c < trace.meta.size() && out.size() < MAX_MESSAGES; ++c) {
		const CellMeta &m = trace.meta[c];
		if (!(m.column_area > 0.0) || m.layer) {
			continue;
		}
		const bool mixed = m.stirring > 0.0 || m.landing > 0.0;
		if (m.mixed_ticks > trace.ticks || (mixed && m.mixed_ticks != trace.ticks)) {
			char buffer[200];
			std::snprintf(buffer, sizeof buffer, "SD2: step %lld: column %lld was last mixed at tick %lld, the step ending at %lld%s", static_cast<long long>(trace.step),
					static_cast<long long>(c), static_cast<long long>(m.mixed_ticks), static_cast<long long>(trace.ticks), mixed ? " (stirred or poured into in it)" : "");
			out.push_back(buffer);
		}
	}
	return out;
}

Violations check_EM1(const SpeciesTable &, const StepTrace &trace) {
	Violations out;
	for (size_t c = 0; c < trace.meta.size() && out.size() < MAX_MESSAGES; ++c) {
		const CellMeta &m = trace.meta[c];
		const bool none = m.drop == 0.0 && m.drops == 0.0 && m.grown == 0.0;
		if (none) {
			continue;
		}
		if (!(m.drop > 0.0) || !(m.drop <= 1.0) || !(m.drops > 0.0) || !(m.drops < 1.0) || (m.grown != 0.0 && !(m.grown >= m.drop)) || m.layer || !(m.column_area > 0.0) ||
				(m.ideal & ideal_bit(Ideal::Parting)) != 0) {
			char buffer[240];
			std::snprintf(buffer, sizeof buffer, "EM1: step %lld: cell %lld's drops are none: %.9g m, %.9g of their layer, packed %.9g m%s", static_cast<long long>(trace.step),
					static_cast<long long>(c), m.drop, m.drops, m.grown, m.layer ? " (a layer)" : "");
			out.push_back(buffer);
		}
	}
	return out;
}

// (Stage 697) BL1: each stirred column's blend time is the law's for what it recorded, and no interface went further than it
// lets in the step (a part in a billion over: rounding)
Violations check_BL1(const SpeciesTable &, const StepTrace &trace) {
	Violations out;
	for (const Blended &b : trace.blended) {
		if (out.size() >= MAX_MESSAGES) {
			break;
		}
		const double theta = blend_seconds(b.watts, b.stirrer, b.width, b.density);
		const double most = blend_share(trace.seconds, theta);
		const bool timed = std::isinf(theta) ? std::isinf(b.seconds) : std::isfinite(b.seconds) && std::fabs(b.seconds - theta) <= 1e-12 * theta;
		if (!(b.watts > 0.0) || !timed || !(b.share >= 0.0) || b.share > most * (1.0 + 1e-9) + 1e-15) {
			char buffer[240];
			std::snprintf(buffer, sizeof buffer, "BL1: step %lld: column %lld blended %.9g of the way to one in %.9g s, its time %.9g s (the law's %.9g s: at most %.9g)", static_cast<long long>(trace.step),
					static_cast<long long>(b.top.index), b.share, trace.seconds, b.seconds, theta, most);
			out.push_back(buffer);
		}
	}
	return out;
}

// (Stage 909) FP1: a front's age is finite and none under nought, only an edge that keeps one has it, and no step ages it past
// its seconds. A column link's may be carried from another link of its column, or thickened by a landing
Violations check_FP1(const SpeciesTable &, const StepTrace &trace) {
	Violations out;
	const size_t edges = trace.edges.size();
	const auto fire = [&](size_t i, double age, const char *why) {
		char buffer[200];
		std::snprintf(buffer, sizeof buffer, "FP1: step %lld: edge %lld's front, of age %.17g s, %s", static_cast<long long>(trace.step), static_cast<long long>(i), age, why);
		out.push_back(buffer);
	};
	// each column link's column: the cell at the head of its chain
	std::vector<int32_t> over(trace.after.cells.size(), -1);
	const auto cell = [&](CellId c) { return c.index >= 0 && static_cast<size_t>(c.index) < over.size(); };
	for (const Edge &e : trace.edges) {
		if (e.open && e.column && cell(e.a) && cell(e.b)) {
			over[static_cast<size_t>(e.a.index)] = e.b.index;
		}
	}
	const auto column_of = [&](const Edge &e) {
		int32_t at = e.b.index;
		for (size_t hops = 0; cell(CellId{ at }) && over[static_cast<size_t>(at)] >= 0 && hops < over.size(); ++hops) {
			at = over[static_cast<size_t>(at)];
		}
		return cell(CellId{ at }) ? at : -1;
	};
	// each column's oldest front that a link of it may have come from: as the step began, or as a landing left one
	std::vector<double> oldest(over.size(), 0.0);
	const auto take = [&](size_t i, double age) {
		if (i < edges && trace.edges[i].column) {
			const int32_t top = column_of(trace.edges[i]);
			if (top >= 0) {
				oldest[static_cast<size_t>(top)] = std::max(oldest[static_cast<size_t>(top)], age);
			}
		}
	};
	for (size_t i = 0; i < trace.ages_before.size(); ++i) {
		take(i, trace.ages_before[i]);
	}
	for (const Thickened &t : trace.thickened) {
		take(static_cast<size_t>(t.edge.index), t.age);
	}
	for (size_t i = 0; i < edges && out.size() < MAX_MESSAGES; ++i) {
		const Edge &e = trace.edges[i];
		if (!std::isfinite(e.age) || e.age < 0.0) {
			fire(i, e.age, "is no age");
		} else if (e.age != 0.0 && !(e.side || e.column || e.membrane || e.tube >= 0 || e.phases == phase_bit(Phase::Aqueous))) {
			fire(i, e.age, "is on an edge that keeps none");
		} else if (e.column && trace.thermal && !trace.ages_before.empty() && e.age != 0.0 && e.age < SETTLED) { // (SETTLED or past it: the middles' law; a tube's, a side's and a membrane's ages are their own stages' laws)
			const int32_t top = column_of(e);
			const double from = top >= 0 ? oldest[static_cast<size_t>(top)] : i < trace.ages_before.size() ? trace.ages_before[i] : 0.0;
			if (e.age > (from + trace.seconds) * (1.0 + 1e-12)) {
				fire(i, e.age, "grew by more than the step");
			}
		}
	}
	return out;
}

// (Stage 1041, GAME_SPEC §18) CC1: each column's count of layer cells, those under its top that hold anything (its column
// links walked to its top, as FP1's), rose in the step by no more than its recorded pours, phases and partings raised it;
// and no field and no front made one (Stage 1041 removed the field's split: a field-ordered layer is one cell)
namespace {

Violations cc1_of(const StepTrace &trace) {
	Violations out;
	const auto made_by = [](LayeredBy why) { return why == LayeredBy::Field ? "its field" : "a front"; };
	for (const Layered &l : trace.layered) {
		if ((l.why == LayeredBy::Front || l.why == LayeredBy::Field) && l.cells_after > l.cells_before && out.size() < MAX_MESSAGES) {
			char buffer[200];
			std::snprintf(buffer, sizeof buffer, "CC1: step %lld: column %lld's layer cells %d to %d, made by %s", static_cast<long long>(trace.step),
					static_cast<long long>(l.top.index), l.cells_before, l.cells_after, made_by(l.why));
			out.push_back(buffer);
		}
	}
	if (!trace.layers_traced) {
		return out;
	}
	// each layer cell's top, along the open column links (a cell's link up: from its lower end to its upper)
	const size_t cells = std::min(trace.before.cells.size(), trace.after.cells.size());
	std::vector<int32_t> over(cells, -1);
	const auto cell = [&](CellId c) { return c.index >= 0 && static_cast<size_t>(c.index) < cells; };
	for (const Edge &e : trace.edges) {
		if (e.open && e.column && cell(e.a) && cell(e.b)) {
			over[static_cast<size_t>(e.a.index)] = e.b.index;
		}
	}
	const auto held = [](const CellState &c) {
		for (const int64_t a : c.amount) {
			if (a != 0) {
				return true;
			}
		}
		return false;
	};
	std::vector<int64_t> before(cells, 0), after(cells, 0), allowed(cells, 0);
	for (size_t c = 0; c < cells; ++c) {
		if (over[c] < 0) {
			continue;
		}
		int32_t at = over[c];
		for (size_t hops = 0; over[static_cast<size_t>(at)] >= 0 && hops < cells; ++hops) {
			at = over[static_cast<size_t>(at)];
		}
		before[static_cast<size_t>(at)] += held(trace.before.cells[c]) ? 1 : 0;
		after[static_cast<size_t>(at)] += held(trace.after.cells[c]) ? 1 : 0;
	}
	for (const Layered &l : trace.layered) {
		if (cell(l.top) && l.why != LayeredBy::Front && l.why != LayeredBy::Field) {
			allowed[static_cast<size_t>(l.top.index)] += std::max(l.cells_after - l.cells_before, 0);
		}
	}
	for (size_t top = 0; top < cells && out.size() < MAX_MESSAGES; ++top) {
		if (after[top] - before[top] > allowed[top]) {
			char buffer[240];
			std::snprintf(buffer, sizeof buffer, "CC1: step %lld: column %lld's layer cells rose from %lld to %lld, its recorded pours, phases, partings and divisions %lld of it",
					static_cast<long long>(trace.step), static_cast<long long>(top), static_cast<long long>(before[top]), static_cast<long long>(after[top]),
					static_cast<long long>(allowed[top]));
			out.push_back(buffer);
		}
	}
	return out;
}

} // namespace

Violations check_CC1(const SpeciesTable &, const StepTrace &trace) {
	return cc1_of(trace);
}

Violations check_SD3(const SpeciesTable &, const StepTrace &trace) {
	Violations out;
	for (size_t c = 0; c < trace.meta.size() && out.size() < MAX_MESSAGES; ++c) {
		const CellMeta &m = trace.meta[c];
		if (m.field_since > trace.ticks || m.held_ticks > trace.ticks || m.held_field < 0.0 || !(m.held_age >= 0.0)) {
			char buffer[240];
			std::snprintf(buffer, sizeof buffer, "SD3: step %lld: column %lld's field moved at tick %lld, its held field (%g m/s^2, %g s) left at %lld, the step ending at %lld",
					static_cast<long long>(trace.step), static_cast<long long>(c), static_cast<long long>(m.field_since), m.held_field, m.held_age,
					static_cast<long long>(m.held_ticks), static_cast<long long>(trace.ticks));
			out.push_back(buffer);
		}
	}
	return out;
}

Violations check_FL1(const SpeciesTable &table, const World &world, CellId top) {
	Violations out;
	// its cells top down: each its state, whether it holds liquid, and its liquid's density
	struct Cell {
		CellId id;
		bool liquid = false;
		double rho = 0.0;
	};
	std::vector<Cell> cells;
	for (CellId at = top; at.index >= 0;) {
		const CellState &s = world.snapshot_cell(at);
		Cell c{ at };
		for (size_t k = s.amount.first(); k < s.amount.size(); k = s.amount.after(k)) {
			const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(k) });
			c.liquid = c.liquid || (s.amount[k] > 0 && !d.wall && d.phase == Phase::Liquid);
		}
		if (c.liquid) {
			const Thermal t = thermal_state(table, s, &world.meta(at));
			const double kelvin = t.defined && t.temperature > 0.0 ? t.temperature : T0;
			c.liquid = liquid_density(table, s, kelvin, c.rho) && c.rho > 0.0;
		}
		cells.push_back(c);
		CellId next{};
		for (const Edge &e : world.edges()) {
			if (e.open && e.column && e.b == at) {
				next = e.a;
			}
		}
		at = next;
	}
	// a column whose liquids stand the wrong way up overturns before its solids rest
	for (size_t i = 0; i + 1 < cells.size(); ++i) {
		if (cells[i].liquid && cells[i + 1].liquid && cells[i + 1].rho < cells[i].rho * (1.0 - 1e-9)) {
			return out;
		}
	}
	for (size_t i = 0; i < cells.size() && out.size() < MAX_MESSAGES; ++i) {
		const CellState &s = world.snapshot_cell(cells[i].id);
		for (size_t k = s.amount.first(); k < s.amount.size() && out.size() < MAX_MESSAGES; k = s.amount.after(k)) {
			const SpeciesId id{ static_cast<int32_t>(k) };
			const SpeciesDef &d = table.species(id);
			if (s.amount[k] <= 0 || d.wall || d.phase != Phase::Solid || !(d.molar_volume > 0.0)) {
				continue;
			}
			const double own = static_cast<double>(table.molar_mass_ug(id)) * 1e-9 / d.molar_volume;
			const bool sinks = i + 1 < cells.size() && cells[i + 1].liquid && (!cells[i].liquid || !(own < cells[i + 1].rho));
			const bool floats = i >= 1 && cells[i].liquid && cells[i - 1].liquid && own < cells[i - 1].rho;
			if (sinks || floats) {
				char buffer[240];
				std::snprintf(buffer, sizeof buffer, "FL1: %s (%g kg/m^3) lies in cell %d of the column, %s the liquid %s it (%g kg/m^3)", std::string(d.id).c_str(), own,
						static_cast<int>(cells[i].id.index), sinks ? "no lighter than" : "lighter than", sinks ? "under" : "over",
						sinks ? cells[i + 1].rho : cells[i - 1].rho);
				out.push_back(buffer);
			}
		}
	}
	return out;
}

Violations check_SD1(const SpeciesTable &table, const World &world, CellId top, double within) {
	Violations out;
	const CellMeta &column = world.meta(top);
	const double area = column.column_area;
	if (!(area > 0.0)) {
		return out;
	}
	// its cells top down, those that hold liquid: each its state, temperature, thickness, density and middle's depth
	struct Held {
		CellId cell;
		double kelvin = 0.0, thick = 0.0, rho = 0.0, liquid = 0.0, middle = 0.0, head = 0.0;
	};
	std::vector<Held> held;
	double depth = 0.0;
	for (CellId at = top; at.index >= 0;) {
		const CellState &s = world.snapshot_cell(at);
		const Thermal t = thermal_state(table, s, &world.meta(at));
		const double kelvin = t.defined && t.temperature > 0.0 ? t.temperature : T0;
		const double v = cell_liquid_volume(table, s, kelvin, true);
		Held h{ at, kelvin, v / area, 0.0, 0.0, 0.0 };
		if (v > 0.0 && liquid_density(table, s, kelvin, h.rho)) {
			for (size_t k = s.amount.first(); k < s.amount.size(); k = s.amount.after(k)) {
				const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(k) });
				h.liquid += d.phase == Phase::Liquid && !d.wall && s.amount[k] > 0 ? static_cast<double>(s.amount[k]) : 0.0;
			}
			h.middle = depth + 0.5 * h.thick;
			depth += h.thick;
			held.push_back(h);
		}
		CellId next{};
		for (const Edge &e : world.edges()) {
			if (e.open && e.column && e.b == at) {
				next = e.a;
			}
		}
		at = next;
	}
	// (Stage 452) each one's mean head: the weight over its mean depth
	double over = 0.0;
	for (Held &h : held) {
		const double own = h.rho * field_at(column, h.middle) * h.thick;
		h.head = over + 0.5 * own;
		over += own;
	}
	const auto kg = [&](size_t s) { return static_cast<double>(table.molar_mass_ug(SpeciesId{ static_cast<int32_t>(s) })) * 1e-9; };
	for (size_t i = 0; i + 1 < held.size() && out.size() < MAX_MESSAGES; ++i) {
		const Held &u = held[i], &l = held[i + 1];
		const CellState &su = world.snapshot_cell(u.cell), &sl = world.snapshot_cell(l.cell);
		const double dz = l.middle - u.middle, kelvin = 0.5 * (u.kelvin + l.kelvin);
		const double rho = (u.rho * u.thick + l.rho * l.thick) / (u.thick + l.thick);
		const double a = field_at(column, 0.5 * (u.middle + l.middle));
		const size_t n = su.amount.size();
		std::vector<double> potential(n, 0.0), weight(n, 0.0);
		std::vector<char> there(n, 0);
		for (size_t s = 0; s < n; ++s) {
			const SpeciesId id{ static_cast<int32_t>(s) };
			const SpeciesDef &d = table.species(id);
			if (d.wall || (d.phase != Phase::Liquid && d.phase != Phase::Aqueous) || !(static_cast<double>(su.amount[s]) > 1e-6 * u.liquid) ||
					!(static_cast<double>(sl.amount[s]) > 1e-6 * l.liquid)) {
				continue;
			}
			const double au = activity(table, su, id, &world.meta(u.cell)), al = activity(table, sl, id, &world.meta(l.cell));
			if (!(au > 0.0) || !(al > 0.0)) {
				continue;
			}
			there[s] = 1;
			potential[s] = GAS_CONSTANT * kelvin * log(al / au);
			const double vu = partial_molar_volume(table, su, id, u.kelvin), vl = partial_molar_volume(table, sl, id, l.kelvin);
			weight[s] = (kg(s) - 0.5 * (vu + vl) * rho) * a * dz - 0.5 * (u.head + l.head) * (vl - vu);
		}
		const auto judge = [&](double p, double w, const char *what, long long one, long long other) {
			if (std::fabs(p - w) > within * std::fabs(w) + 1e-3 && out.size() < MAX_MESSAGES) {
				char buffer[240];
				std::snprintf(buffer, sizeof buffer, "SD1: column %lld's layers %lld and %lld: %s %lld/%lld's RT d ln a %.9g J/mol, its buoyant weight %.9g", static_cast<long long>(top.index),
						static_cast<long long>(u.cell.index), static_cast<long long>(l.cell.index), what, one, other, p, w);
				out.push_back(buffer);
			}
		};
		for (size_t s = 0; s < n; ++s) {
			const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
			if (!there[s]) {
				continue;
			}
			if (d.phase == Phase::Liquid || d.charge == 0) {
				judge(potential[s], weight[s], "species", static_cast<long long>(s), static_cast<long long>(s));
				continue;
			}
			if (d.charge < 0) {
				continue;
			}
			for (size_t r = 0; r < n; ++r) { // a cation with each anion, |z_a| of the one and z_c of the other
				const SpeciesDef &e = table.species(SpeciesId{ static_cast<int32_t>(r) });
				if (!there[r] || e.phase != Phase::Aqueous || e.charge >= 0) {
					continue;
				}
				const double nc = -e.charge, na = d.charge;
				judge(nc * potential[s] + na * potential[r], nc * weight[s] + na * weight[r], "the pair", static_cast<long long>(s), static_cast<long long>(r));
			}
		}
	}
	return out;
}

// (Stage 88, GAME_SPEC §6, Liquids that give) Work between cells is a sealed vessel's own: an entry marked work moves
// energy alone, along a column's edge, from or to a layer that stands at its vessel's pressure.
Violations check_W2(const SpeciesTable &, const StepTrace &trace) {
	Violations out;
	for (size_t i = 0; i < trace.ledger.size() && out.size() < MAX_MESSAGES; ++i) {
		const LedgerEntry &entry = trace.ledger[i];
		if (!entry.work) {
			continue;
		}
		const bool on_edge = entry.kind == LedgerEntry::Kind::Transfer && entry.edge.index >= 0 && static_cast<size_t>(entry.edge.index) < trace.edges.size();
		const Edge *e = on_edge ? &trace.edges[static_cast<size_t>(entry.edge.index)] : nullptr;
		const bool layer = e != nullptr && e->column && cell_in(trace, e->a) && trace.meta[static_cast<size_t>(e->a.index)].pressed;
		// (Stage 95: or along a tube's run, an interface's work between two of its slugs)
		const bool run = e != nullptr && e->tube >= 0 && cell_in(trace, e->a) && cell_in(trace, e->b) && trace.meta[static_cast<size_t>(e->a.index)].tube == e->tube &&
				trace.meta[static_cast<size_t>(e->b.index)].tube == e->tube;
		if ((!layer && !run) || !entry.delta.empty()) {
			out.push_back(text("W2: step %lld: entry %lld is marked work, but is not energy alone between two cells of a sealed vessel", static_cast<long long>(trace.step),
					static_cast<long long>(i)));
		}
	}
	return out;
}

Violations check_F1(const SpeciesTable &table, const StepTrace &trace) {
	Violations out;
	const auto say = [&](const char *format, long long row, double x, double y) {
		if (out.size() < MAX_MESSAGES) {
			char buffer[240];
			std::snprintf(buffer, sizeof buffer, format, static_cast<long long>(trace.step), row, x, y);
			out.push_back(buffer);
		}
	};
	// each ledger entry marked a crossing is one of the step's crossings, and each crossing has its entry
	std::vector<uint8_t> matched(trace.ledger.size(), 0);
	for (size_t r = 0; r < trace.crossed.size(); ++r) {
		const Crossed &x = trace.crossed[r];
		const auto row = static_cast<long long>(r);
		if (x.edge.index < 0 || static_cast<size_t>(x.edge.index) >= trace.edges.size()) {
			say("F1: step %lld: crossing %lld names no edge (%g, %g)", row, 0.0, 0.0);
			continue;
		}
		const Edge &e = trace.edges[static_cast<size_t>(x.edge.index)];
		const bool forward = x.from == e.a && x.to == e.b, back = x.from == e.b && x.to == e.a;
		if (e.conduit.count <= 0 || (!forward && !back)) {
			say("F1: step %lld: crossing %lld is along no conduit between its two cells (%g, %g)", row, 0.0, 0.0);
			continue;
		}
		if (!(x.from_pa > x.to_pa) && !(x.liquid && x.drive > 0.0 && x.from_pa >= x.to_pa)) {
			say("F1: step %lld: crossing %lld runs from %.9g Pa to %.9g Pa: not down the pressure", row, x.from_pa, x.to_pa);
		}
		// no more than its law passes at those pressures in the time it ran, within the step
		// (a liquid's by its drive as it was reckoned: Stage 94)
		// (Stage 95: at a tube's end, the tube's law over the stretch it was met with)
		if (x.tube != (e.tube >= 0)) {
			say("F1: step %lld: crossing %lld is marked a tube's end's where its edge is none, or not where it is one (%g, %g)", row, 0.0, 0.0);
			continue;
		}
		// (Stage 110) nothing flows along a gel's tube
		if (e.tube >= 0 && static_cast<size_t>(e.tube) < trace.tubes.size() && trace.tubes[static_cast<size_t>(e.tube)].gel) {
			say("F1: step %lld: crossing %lld flows along a gel's tube (%g, %g)", row, 0.0, 0.0);
			continue;
		}
		const double push = x.density * (x.drive > 0.0 ? x.drive : x.from_pa - x.to_pa);
		const double law = x.tube ? (x.liquid ? stretch_rate(x.stretch, push, x.viscosity, x.give) : stretch_gas_rate(x.stretch, x.from_pa, x.to_pa, x.read_kelvin, x.density, x.gamma, x.viscosity))
						   : x.liquid ? conduit_rate(e.conduit, push, x.viscosity, back, x.give)
									  : gas_rate(e.conduit, x.from_pa, x.to_pa, x.read_kelvin, x.density, x.gamma, x.viscosity, back);
		if (!(x.rate <= law * (1.0 + 1e-9))) {
			say("F1: step %lld: crossing %lld runs at %.9g kg/s, its conduit's law %.9g", row, x.rate, law);
		}
		if (!(x.seconds >= 0.0) || !(x.seconds <= trace.seconds * (1.0 + 1e-9))) {
			say("F1: step %lld: crossing %lld runs for %.9g s of a step of %.9g", row, x.seconds, trace.seconds);
		}
		if (!(x.kg >= 0.0) || !(x.kg <= x.rate * x.seconds * (1.0 + 1e-9) + 1e-18)) {
			say("F1: step %lld: crossing %lld passes %.9g kg, its rate and time %.9g", row, x.kg, x.rate * x.seconds);
		}
		// its entry: those amounts, of the phase that stood at the port, carrying their enthalpy at the giver's state
		bool found = false;
		for (size_t i = 0; i < trace.ledger.size() && !found; ++i) {
			const LedgerEntry &entry = trace.ledger[i];
			if (matched[i] || !entry.crossing || entry.kind != LedgerEntry::Kind::Transfer || !(entry.edge == x.edge) || !(entry.from == x.from) || !(entry.to == x.to) ||
					entry.energy.quanta != x.energy) {
				continue;
			}
			matched[i] = 1;
			found = true;
			double kg = 0.0;
			bool phase = true;
			for (const SpeciesAmount &d : entry.delta) {
				if (!table.has(d.species)) {
					phase = false;
					continue;
				}
				const Phase is = table.species(d.species).phase;
				phase = phase && (x.liquid ? is == Phase::Liquid || is == Phase::Aqueous : is == Phase::Gas);
				kg += static_cast<double>(d.amount.quanta) * MOL_PER_QUANTUM * static_cast<double>(table.molar_mass_ug(d.species)) * 1e-9;
			}
			if (!phase) {
				say("F1: step %lld: crossing %lld moves what did not stand at its port (%g, %g)", row, 0.0, 0.0);
				continue;
			}
			if (std::fabs(kg - x.kg) > 1e-12 * x.kg + 1e-21) {
				say("F1: step %lld: crossing %lld says %.9g kg, its entry moves %.9g", row, x.kg, kg);
			}
			const double carried = held_at(table, content_of(table, entry.delta), x.kelvin, x.at_pa, trace.meta.empty() ? P_ATMOSPHERE : trace.meta.front().room).enthalpy / JOULE_PER_QUANTUM; // (Stage 101: over its room's)
			if (std::fabs(carried - static_cast<double>(entry.energy.quanta)) > 0.5 + 1e-12 * std::fabs(carried)) {
				say("F1: step %lld: crossing %lld carries %.12g quanta, its amounts' enthalpy at the giver's state %.12g", row, static_cast<double>(entry.energy.quanta), carried);
			}
		}
		if (!found) {
			say("F1: step %lld: crossing %lld has no entry in the step's ledger (%g, %g)", row, 0.0, 0.0);
		}
	}
	for (size_t i = 0; i < trace.ledger.size(); ++i) {
		if (trace.ledger[i].crossing && !matched[i]) {
			say("F1: step %lld: entry %lld is marked a crossing, and is none of the step's (%g, %g)", static_cast<long long>(i), 0.0, 0.0);
		}
	}
	// (Stage 95) each interface's move: toward the slug whose side stands the lower, its halves' weights counted, and no
	// further than its law passes in the step
	for (size_t r = 0; r < trace.slid.size(); ++r) {
		const Slid &x = trace.slid[r];
		const auto row = static_cast<long long>(r);
		if (!cell_in(trace, x.a) || !cell_in(trace, x.b) || x.tube < 0 || trace.meta[static_cast<size_t>(x.a.index)].tube != x.tube ||
				trace.meta[static_cast<size_t>(x.b.index)].tube != x.tube) {
			say("F1: step %lld: interface %lld is between no two cells of one tube (%g, %g)", row, 0.0, 0.0);
			continue;
		}
		const double drive = x.pa - x.pb - x.head_a - x.head_b + x.pull; // (Stage 100: with what a liquid's end pulls)
		if ((x.volume > 0.0 && !(drive > 0.0)) || (x.volume < 0.0 && !(drive < 0.0))) {
			say("F1: step %lld: interface %lld moves %.9g m^3 toward its end b against a drive of %.9g Pa", row, x.volume, drive);
		}
		if (!(x.seconds > 0.0) || !(x.seconds <= trace.seconds * (1.0 + 1e-9))) {
			say("F1: step %lld: interface %lld moves for %.9g s of a step of %.9g", row, x.seconds, trace.seconds);
			continue;
		}
		const double push = std::fabs(drive), give = std::max(x.give_a + x.give_b, 0.0) * x.seconds;
		const bool has_a = x.density_a > 0.0 && x.viscosity_a > 0.0, has_b = x.density_b > 0.0 && x.viscosity_b > 0.0;
		const double law = has_a && has_b ? interface_rate(x.stretch_a, x.density_a, x.viscosity_a, x.stretch_b, x.density_b, x.viscosity_b, push, give)
						   : has_a ? stretch_rate(x.stretch_a, x.density_a * push, x.viscosity_a, give) / x.density_a
						   : has_b ? stretch_rate(x.stretch_b, x.density_b * push, x.viscosity_b, give) / x.density_b
						   : give > 0.0 ? push / give : 0.0;
		if (!(std::fabs(x.volume) <= law * x.seconds * (1.0 + 1e-9))) {
			say("F1: step %lld: interface %lld moves %.9g m^3, its law %.9g in its span", row, std::fabs(x.volume), law * x.seconds);
		}
	}
	return out;
}

// (Stage 100, GAME_SPEC §6, Tubes: a liquid's end pulls; §18) Y1: the surface's work. Each interface's move is given
// its pull times the volume moved by the surface, to the slug it moves toward; the pull is no more than a liquid's
// end can have in its bore (4 sigma / D, with the greatest surface tension any liquid has: mercury's, under 0.5 N/m);
// and what each cell took along the surface's edge is what its interfaces' moves come to, no matter with it.
Violations check_Y1(const SpeciesTable &, const StepTrace &trace) {
	Violations out;
	if (trace.meta.size() != trace.after.cells.size()) {
		return out;
	}
	std::vector<int64_t> along(trace.meta.size(), 0), owed(trace.meta.size(), 0);
	bool any = false;
	for (const LedgerEntry &entry : trace.ledger) {
		if (entry.kind != LedgerEntry::Kind::Transfer || !cell_in(trace, entry.from) || !cell_in(trace, entry.to)) {
			continue;
		}
		const auto from = static_cast<size_t>(entry.from.index), to = static_cast<size_t>(entry.to.index);
		const bool gives = trace.meta[from].reservoir && trace.meta[from].surface, takes = trace.meta[to].reservoir && trace.meta[to].surface;
		if (!gives && !takes) {
			continue;
		}
		any = true;
		if (!entry.delta.empty()) {
			out.push_back(text("Y1: step %lld: matter moves along the surface's edge", static_cast<long long>(trace.step)));
			continue;
		}
		along[gives ? to : from] += gives ? entry.energy.quanta : -entry.energy.quanta;
	}
	constexpr double SIGMA_MOST = 0.5; // N/m
	for (size_t r = 0; r < trace.slid.size(); ++r) {
		const Slid &x = trace.slid[r];
		if (!cell_in(trace, x.a) || !cell_in(trace, x.b)) {
			continue;
		}
		const double work = x.pull * x.volume / JOULE_PER_QUANTUM;
		if (std::fabs(static_cast<double>(x.surface) - work) > 0.5 + 1e-9 * std::fabs(work) && out.size() < MAX_MESSAGES) {
			out.push_back(words("Y1: step %lld: interface %lld's move is given %.9g quanta by the surface, its pull over the volume moved %.9g", static_cast<long long>(trace.step), static_cast<long long>(r),
					static_cast<double>(x.surface), work));
		}
		if (x.tube >= 0 && static_cast<size_t>(x.tube) < trace.tubes.size() && !(std::fabs(x.pull) <= 4.0 * SIGMA_MOST / trace.tubes[static_cast<size_t>(x.tube)].bore) && out.size() < MAX_MESSAGES) {
			out.push_back(words("Y1: step %lld: interface %lld's pull is %.9g Pa, more than any liquid's end has in its bore (%.9g)", static_cast<long long>(trace.step), static_cast<long long>(r), x.pull,
					4.0 * SIGMA_MOST / trace.tubes[static_cast<size_t>(x.tube)].bore));
		}
		owed[static_cast<size_t>(x.b.index)] += x.surface;
		any = any || x.surface != 0;
	}
	for (size_t c = 0; any && c < along.size() && out.size() < MAX_MESSAGES; ++c) {
		if (along[c] != owed[c]) {
			out.push_back(text("Y1: step %lld: a cell took %lld quanta from the surface, its interfaces' moves come to %lld", static_cast<long long>(trace.step), static_cast<long long>(along[c]),
					static_cast<long long>(owed[c])));
		}
	}
	return out;
}

Violations check_Z1(const SpeciesTable &, const StepTrace &trace) {
	Violations out;
	if (trace.meta.size() != trace.after.cells.size()) {
		return out;
	}
	constexpr double GRAVITY = STANDARD_GRAVITY; // (Stage 420: what joins vessels)
	// what each cell took from gravity along its edge, against its crossings' weights
	std::vector<int64_t> along(trace.meta.size(), 0), owed(trace.meta.size(), 0);
	std::vector<int> rows(trace.meta.size(), 0);
	bool any = false;
	for (const LedgerEntry &entry : trace.ledger) {
		if (entry.kind != LedgerEntry::Kind::Transfer || !cell_in(trace, entry.from) || !cell_in(trace, entry.to)) {
			continue;
		}
		const auto from = static_cast<size_t>(entry.from.index), to = static_cast<size_t>(entry.to.index);
		const bool gives = trace.meta[from].reservoir && trace.meta[from].gravity, takes = trace.meta[to].reservoir && trace.meta[to].gravity;
		if (!gives && !takes) {
			continue;
		}
		any = true;
		if (!entry.delta.empty()) {
			out.push_back(text("Z1: step %lld: matter moves along gravity's edge", static_cast<long long>(trace.step)));
			continue;
		}
		along[gives ? to : from] += gives ? entry.energy.quanta : -entry.energy.quanta;
	}
	for (size_t r = 0; r < trace.crossed.size(); ++r) {
		const Crossed &x = trace.crossed[r];
		if (!cell_in(trace, x.to)) {
			continue;
		}
		const double weight = x.kg * GRAVITY * x.fall / JOULE_PER_QUANTUM;
		if (std::fabs(static_cast<double>(x.weight) - weight) > 0.5 + 1e-9 * std::fabs(weight) && out.size() < MAX_MESSAGES) {
			out.push_back(words("Z1: step %lld: crossing %lld is given %.9g quanta by gravity, its mass times g times its fall %.9g", static_cast<long long>(trace.step),
					static_cast<long long>(r), static_cast<double>(x.weight), weight));
		}
		owed[static_cast<size_t>(x.to.index)] += x.weight;
		rows[static_cast<size_t>(x.to.index)] += x.weight != 0 ? 1 : 0;
		any = any || x.weight != 0;
	}
	// (Stage 95) and its interfaces' moves: each half's weight, as the move was met with it, over the volume moved
	for (size_t r = 0; r < trace.slid.size(); ++r) {
		const Slid &x = trace.slid[r];
		if (!cell_in(trace, x.a) || !cell_in(trace, x.b)) {
			continue;
		}
		const double weight_a = -(x.head_a + x.give_a * x.volume) * x.volume / JOULE_PER_QUANTUM, weight_b = -(x.head_b + x.give_b * x.volume) * x.volume / JOULE_PER_QUANTUM;
		if ((std::fabs(static_cast<double>(x.weight_a) - weight_a) > 0.5 + 1e-9 * std::fabs(weight_a) || std::fabs(static_cast<double>(x.weight_b) - weight_b) > 0.5 + 1e-9 * std::fabs(weight_b)) &&
				out.size() < MAX_MESSAGES) {
			out.push_back(words("Z1: step %lld: interface %lld's slugs are given %.9g and %.9g quanta by gravity, not their halves' weights over the volume moved", static_cast<long long>(trace.step),
					static_cast<long long>(r), static_cast<double>(x.weight_a), static_cast<double>(x.weight_b)));
		}
		owed[static_cast<size_t>(x.a.index)] += x.weight_a;
		owed[static_cast<size_t>(x.b.index)] += x.weight_b;
		any = any || x.weight_a != 0 || x.weight_b != 0;
	}
	// (Stage 98) and what fell through a lighter slug in a wide bore: its mass times g times its fall, never upward
	for (size_t r = 0; r < trace.fell.size(); ++r) {
		const Fell &x = trace.fell[r];
		if (!cell_in(trace, x.cell)) {
			continue;
		}
		const double weight = x.kg * GRAVITY * x.fall / JOULE_PER_QUANTUM;
		if ((!(x.kg >= 0.0) || !(x.fall >= 0.0) || std::fabs(static_cast<double>(x.weight) - weight) > 0.5 + 1e-9 * std::fabs(weight)) && out.size() < MAX_MESSAGES) {
			out.push_back(words("Z1: step %lld: what fell through a slug (row %lld) is given %.9g quanta by gravity, its mass times g times its fall %.9g", static_cast<long long>(trace.step),
					static_cast<long long>(r), static_cast<double>(x.weight), weight));
		}
		owed[static_cast<size_t>(x.cell.index)] += x.weight;
		any = any || x.weight != 0;
	}
	// (Stage 426) and a column's weight: its potential energy as its process began less as it ended, to a quantum,
	// shared among its cells, each share the way the whole goes
	for (size_t r = 0; r < trace.weighed.size(); ++r) {
		const Weighed &x = trace.weighed[r];
		const double weight = (x.before - x.after - x.unweighed) / JOULE_PER_QUANTUM; // (Stage 444: less what M9 left unweighed)
		int64_t sum = 0;
		bool wrong = x.cells.size() != x.shares.size() || !std::isfinite(weight);
		for (size_t j = 0; !wrong && j < x.cells.size(); ++j) {
			if (!cell_in(trace, x.cells[j]) || (x.shares[j] != 0 && (x.shares[j] > 0) != (x.weight > 0))) {
				wrong = true;
				break;
			}
			owed[static_cast<size_t>(x.cells[j].index)] += x.shares[j];
			sum += x.shares[j];
		}
		if ((wrong || sum != x.weight || std::fabs(static_cast<double>(x.weight) - weight) > 0.5 + 1e-9 * std::fabs(weight)) && out.size() < MAX_MESSAGES) {
			out.push_back(words("Z1: step %lld: column %lld is given %.9g quanta by gravity, its shares %.9g, its potential energy's fall %.9g", static_cast<long long>(trace.step),
					static_cast<long long>(r), static_cast<double>(x.weight), static_cast<double>(sum), weight));
		}
		any = any || x.weight != 0;
	}
	for (size_t c = 0; any && c < along.size() && out.size() < MAX_MESSAGES; ++c) {
		if (along[c] != owed[c]) {
			out.push_back(text("Z1: step %lld: a cell took %lld quanta from gravity, its crossings' falls come to %lld", static_cast<long long>(trace.step), static_cast<long long>(along[c]),
					static_cast<long long>(owed[c])));
		}
	}
	return out;
}

Violations check_W1(const SpeciesTable &, const StepTrace &trace) {
	Violations out;
	if (trace.meta.size() != trace.after.cells.size()) {
		return out;
	}
	for (size_t c = 0; c < trace.meta.size() && out.size() < MAX_MESSAGES; ++c) {
		const Piston &p = trace.meta[c].piston;
		if (!(p.area > 0.0)) {
			continue;
		}
		const double volume = trace.meta[c].column_volume > 0.0 ? trace.meta[c].column_volume : trace.meta[c].volume;
		if (volume < p.least * (1.0 - 1e-12) || volume > p.most * (1.0 + 1e-12)) {
			out.push_back(words("W1: step %lld: cell %lld's piston stands at %.9g m^3, past its stops (%.9g to %.9g)", static_cast<long long>(trace.step),
					static_cast<long long>(c), volume, p.least, p.most));
		}
		if (std::fabs(p.force) > p.hand_most * (1.0 + 1e-12) || (!p.held && (p.force != 0.0 || p.worked != 0.0)) ||
				std::fabs(p.worked) > p.hand_most * p.travel / p.area * (1.0 + 1e-9) + 1e-7) { // (its work in whole quanta, a move at a time)
			out.push_back(words("W1: step %lld: cell %lld's hand pushes with %.9g N (%.9g J over %.9g m^3), more than it can (%.9g N%s)", static_cast<long long>(trace.step),
					static_cast<long long>(c), p.force, p.worked, p.travel, p.hand_most, p.held ? "" : ", let go"));
		}
		int64_t along = 0;
		for (const LedgerEntry &e : trace.ledger) {
			if (e.kind == LedgerEntry::Kind::Transfer && e.edge == p.work) {
				along += e.to.index == static_cast<int32_t>(c) ? e.energy.quanta : -e.energy.quanta;
			}
		}
		const double work = p.worked / JOULE_PER_QUANTUM;
		if (std::fabs(static_cast<double>(along) - work) > 0.5) {
			out.push_back(words("W1: step %lld: cell %lld's piston took %lld quanta along its work edge, the hand's work %.6g", static_cast<long long>(trace.step),
					static_cast<long long>(c), static_cast<long long>(along), work));
		}
	}
	return out;
}

// ---- (Stage 110) a circuit's checks, J1 to J4 (GAME_SPEC §18, §9 "Cells and circuits")

namespace {

// the step's circuit: its record and its ledger entry (none where it moved nothing); `count` the entries
struct CircuitStep {
	const Conducted *record = nullptr;
	const LedgerEntry *entry = nullptr;
	size_t index = 0, entries = 0;
};
CircuitStep circuit_step(const StepTrace &trace) {
	CircuitStep out;
	out.record = trace.conducted.empty() ? nullptr : &trace.conducted.front();
	for (size_t i = 0; i < trace.ledger.size(); ++i) {
		if (trace.ledger[i].kind == LedgerEntry::Kind::Conduct) {
			if (out.entries++ == 0) {
				out.entry = &trace.ledger[i];
				out.index = i;
			}
		}
	}
	return out;
}

// the state the circuit was solved at: the step's start with every entry before its own applied
const Snapshot &state_at(const SpeciesTable &table, const StepTrace &trace, size_t stop) {
	Snapshot &replay = replay_of(trace.before);
	for (size_t i = 0; i < stop && i < trace.ledger.size(); ++i) {
		const LedgerEntry &entry = trace.ledger[i];
		if (entry.kind == LedgerEntry::Kind::Resize || !cell_in(trace, entry.from) || (entry.kind == LedgerEntry::Kind::Transfer && !cell_in(trace, entry.to))) {
			continue;
		}
		if (entry.kind == LedgerEntry::Kind::Conduct) {
			apply_conduct(table, trace, entry, replay);
			continue;
		}
		CellState &from = replay.cells[static_cast<size_t>(entry.from.index)];
		for (const SpeciesAmount &d : entry.delta) {
			if (!table.has(d.species)) {
				continue;
			}
			const auto x = static_cast<size_t>(d.species.index);
			if (entry.kind == LedgerEntry::Kind::Transfer) {
				CellState &to = replay.cells[static_cast<size_t>(entry.to.index)];
				from.amount[x] = wrap_add(from.amount[x], -d.amount.quanta);
				to.amount[x] = wrap_add(to.amount[x], d.amount.quanta);
			} else {
				from.amount[x] = wrap_add(from.amount[x], d.amount.quanta);
			}
		}
		if (entry.kind == LedgerEntry::Kind::Transfer) {
			replay.cells[static_cast<size_t>(entry.from.index)].energy = wrap_add(replay.cells[static_cast<size_t>(entry.from.index)].energy, -entry.energy.quanta);
			replay.cells[static_cast<size_t>(entry.to.index)].energy = wrap_add(replay.cells[static_cast<size_t>(entry.to.index)].energy, entry.energy.quanta);
		}
	}
	return replay;
}

bool near(double a, double b, double relative, double absolute) {
	const double d = a - b;
	return (d < 0.0 ? -d : d) <= absolute + relative * ((a < 0.0 ? -a : a) + (b < 0.0 ? -b : b));
}

std::string circuit_text(const char *check, const StepTrace &trace, const std::string &what) {
	return std::string(check) + ": step " + std::to_string(trace.step) + ": " + what;
}

bool half_of(const SpeciesTable &table, int32_t half, const HalfReaction *&out) {
	const auto halves = table.electrodes().halves(); // (Stage 478: the table's own)
	if (half < 0 || static_cast<size_t>(half) >= halves.size()) {
		return false;
	}
	out = &halves[static_cast<size_t>(half)];
	return true;
}

} // namespace

Violations check_J1(const SpeciesTable &table, const StepTrace &trace) {
	Violations out;
	const CircuitStep c = circuit_step(trace);
	if (c.record == nullptr) {
		return out; // (a conduct called with no circuit: the primitive's own checks, C5 and C8)
	}
	const Conducted &r = *c.record;
	const auto say = [&](const std::string &what) {
		if (out.size() < MAX_MESSAGES) {
			out.push_back(circuit_text("J1", trace, what));
		}
	};
	if (c.entries > 1) {
		say("one circuit made more than one ledger entry");
	}
	if (c.entry == nullptr) {
		for (const Conducted::Interface &i : r.interfaces) {
			if (i.electrons != 0) {
				say("an interface's record moved electrons the ledger does not have");
			}
		}
		for (const Conducted::Segment &g : r.segments) {
			if (g.charge != 0) {
				say("a segment's record carried a charge the ledger does not have");
			}
		}
		return out;
	}
	const LedgerEntry &e = *c.entry;
	int64_t electrons = 0;
	std::vector<int64_t> charge(trace.after.cells.size(), 0);
	std::map<int32_t, int64_t> leg_electrons; // each contact's half-reactions' electrons, as applied
	for (const Leg &leg : e.legs) {
		if (!cell_in(trace, leg.a) || !cell_in(trace, leg.b) || leg.edge.index < 0 || static_cast<size_t>(leg.edge.index) >= trace.edges.size()) {
			say("a leg names a cell or an edge the world does not have");
			continue;
		}
		const Edge &edge = trace.edges[static_cast<size_t>(leg.edge.index)];
		if (!edge.open || !((edge.a == leg.a && edge.b == leg.b) || (edge.a == leg.b && edge.b == leg.a))) {
			say("a leg runs along an edge that does not join its two cells");
		}
		const auto ion_charge = [&](const SpeciesAmount &m) {
			return table.has(m.species) ? wrap_mul(m.amount.quanta, table.species(m.species).charge) : 0;
		};
		if (leg.kind == Leg::Kind::Electrode) {
			bool contact = false;
			for (const Conducted::Interface &i : r.interfaces) {
				contact = contact || i.edge == leg.edge;
			}
			if (!contact) {
				say("a half-reaction runs along an edge that is none of its circuit's contacts");
			}
			leg_electrons[leg.edge.index] += leg.electrons; // (Stage 151: a contact's couples' legs, against their records together)
			std::array<int64_t, MAX_ELEMENTS> atoms{};
			int64_t q = 0;
			for (const auto *side : { &leg.metal, &leg.liquid }) {
				for (const SpeciesAmount &m : *side) {
					if (!table.has(m.species)) {
						continue;
					}
					for (size_t x = 0; x < atoms.size(); ++x) {
						atoms[x] = wrap_add(atoms[x], wrap_mul(m.amount.quanta, table.species(m.species).atoms[x]));
					}
					q = wrap_add(q, ion_charge(m));
				}
			}
			bool balanced = wrap_add(q, leg.electrons) == 0;
			for (const int64_t a : atoms) {
				balanced = balanced && a == 0;
			}
			if (!balanced) {
				say("a half-reaction is not balanced in every element, its charge its electrons'");
			}
			electrons = wrap_add(electrons, leg.electrons);
			for (const SpeciesAmount &m : leg.liquid) {
				charge[static_cast<size_t>(leg.b.index)] = wrap_add(charge[static_cast<size_t>(leg.b.index)], ion_charge(m));
			}
		} else if (leg.kind == Leg::Kind::Migration) {
			int64_t carried = 0;
			for (const SpeciesAmount &m : leg.liquid) {
				carried = wrap_add(carried, ion_charge(m));
				charge[static_cast<size_t>(leg.a.index)] = wrap_add(charge[static_cast<size_t>(leg.a.index)], -ion_charge(m));
				charge[static_cast<size_t>(leg.b.index)] = wrap_add(charge[static_cast<size_t>(leg.b.index)], ion_charge(m));
			}
			(void)carried;
			bool segment = false;
			for (const Conducted::Segment &g : r.segments) {
				segment = segment || g.edge == leg.edge;
			}
			if (!segment) {
				say("ions migrate along an edge that is none of its circuit's segments");
			}
		}
	}
	// each contact's half-reactions together took in the electrons its interfaces record (a contact: every couple on it)
	std::map<int32_t, int64_t> recorded;
	for (const Conducted::Interface &i : r.interfaces) {
		recorded[i.edge.index] += i.electrons;
	}
	for (const auto &[edge, taken] : recorded) {
		const auto it = leg_electrons.find(edge);
		if ((it == leg_electrons.end() ? 0 : it->second) != taken) {
			say("a half-reaction's electrons are not its interfaces' record");
		}
	}
	if (electrons != 0) {
		say(text("the electrons do not cancel over the circuit (%lld quanta left)", electrons));
	}
	for (size_t k = 0; k < charge.size(); ++k) {
		if (charge[k] != 0) {
			say(text("cell %lld is left charged by the circuit (%lld quanta)", static_cast<long long>(k), charge[k]));
		}
	}
	// each segment's record is its migrating ions' charge (from its a to its b)
	for (const Conducted::Segment &g : r.segments) {
		int64_t moved = 0;
		for (const Leg &leg : e.legs) {
			if (leg.kind != Leg::Kind::Migration || leg.edge != g.edge) {
				continue;
			}
			for (const SpeciesAmount &m : leg.liquid) {
				const int64_t q = table.has(m.species) ? wrap_mul(m.amount.quanta, table.species(m.species).charge) : 0;
				moved = wrap_add(moved, leg.a == g.a ? q : -q);
			}
		}
		if (moved != g.charge) {
			say(text("a segment's ions carry %lld quanta of charge, its record %lld", moved, g.charge));
		}
	}
	return out;
}

Violations check_J2(const SpeciesTable &table, const StepTrace &trace) {
	Violations out;
	const CircuitStep c = circuit_step(trace);
	if (c.record == nullptr) {
		return out;
	}
	const Conducted &r = *c.record;
	const auto say = [&](const std::string &what) {
		if (out.size() < MAX_MESSAGES) {
			out.push_back(circuit_text("J2", trace, what));
		}
	};
	for (const Conducted::Interface &i : r.interfaces) {
		if (i.amps * i.eta < -1e-15) {
			say("an interface runs against its overpotential");
		}
		if (i.electrons != 0 && (i.electrons > 0) == (i.amps > 0.0)) {
			say("an interface's half-reaction ran the other way to its current");
		}
	}
	double rounding = 2.0;
	for (const Conducted::Interface &i : r.interfaces) {
		const HalfReaction *half = nullptr;
		rounding += half_of(table, i.half, half) ? static_cast<double>(half->electrons()) : 2.0;
	}
	for (const Conducted::Segment &g : r.segments) {
		if (g.amps * (g.drop - g.emf) < -1e-15) {
			say("a segment's current runs up its potential's fall");
		}
		// (a charge less than two quanta's worth of the step's current is a rounding's; Stage 155: and the electrons of
		// the circuit's interfaces together, whose whole quanta its spanning tree's segments balance)
		const double quanta = g.amps * trace.seconds / (FARADAY * MOL_PER_QUANTUM);
		if (g.charge != 0 && (quanta > rounding || quanta < -rounding) && (g.charge > 0) != (quanta > 0.0)) {
			say("a segment's ions carried charge against its current");
		}
	}
	if (r.loads < 0.0) {
		say("the circuit's loads gave energy");
	}
	return out;
}

Violations check_J3(const SpeciesTable &table, const StepTrace &trace) {
	Violations out;
	const CircuitStep c = circuit_step(trace);
	if (c.record == nullptr) {
		return out;
	}
	const Conducted &r = *c.record;
	const auto say = [&](const std::string &what) {
		if (out.size() < MAX_MESSAGES) {
			out.push_back(circuit_text("J3", trace, what));
		}
	};
	for (const Conducted::Interface &i : r.interfaces) {
		const double law = interface_current(i.i0, i.alpha_c, i.alpha_a, i.limit, i.limit_a, i.kelvin, i.eta) * i.area;
		if (!(i.kelvin > 0.0) || !near(i.amps, law, 1e-6, 1e-12)) {
			say("an interface's current is not its law's at its overpotential");
		}
	}
	for (const Conducted::Segment &g : r.segments) {
		if (!(g.ohms > 0.0) || !near(g.amps, (g.drop - g.emf) / g.ohms, 1e-6, 1e-12)) {
			say("a segment's current is not its potential's fall less its diffusion potential over its resistance");
		}
	}
	// every liquid cell passes on what its interfaces give it
	std::vector<CellId> cells;
	for (const Conducted::Interface &i : r.interfaces) {
		cells.push_back(i.liquid);
	}
	for (const Conducted::Segment &g : r.segments) {
		cells.push_back(g.a);
		cells.push_back(g.b);
	}
	for (size_t k = 0; k < cells.size(); ++k) {
		bool first = true;
		for (size_t j = 0; j < k; ++j) {
			first = first && cells[j] != cells[k];
		}
		if (!first) {
			continue;
		}
		double in = 0.0, scale = 0.0;
		for (const Conducted::Interface &i : r.interfaces) {
			if (i.liquid == cells[k]) {
				in += i.amps;
				scale += i.amps < 0.0 ? -i.amps : i.amps;
			}
		}
		for (const Conducted::Segment &g : r.segments) {
			const double a = g.amps < 0.0 ? -g.amps : g.amps;
			in += g.a == cells[k] ? -g.amps : g.b == cells[k] ? g.amps : 0.0;
			scale += g.a == cells[k] || g.b == cells[k] ? a : 0.0;
		}
		if (!near(in, 0.0, 0.0, 1e-9 + 1e-6 * scale)) {
			say(text("liquid cell %lld does not pass on the current its interfaces give it", cells[k].index));
		}
	}
	// each ion's share of a segment's charge is its transport number in the cell it leaves (the state it was solved at)
	if (c.entry == nullptr) {
		return out;
	}
	const Snapshot &state = state_at(table, trace, c.index);
	for (const Conducted::Segment &g : r.segments) {
		if (g.charge == 0) {
			continue;
		}
		const CellId down_from = g.charge > 0 ? g.a : g.b, down_to = g.charge > 0 ? g.b : g.a;
		// (each ion's transport number its share of the limiting terms, c lambda0: §10)
		PerParticle<double> terms, terms_from, terms_to; // (Stage 575: grown to the table's by ion_terms)
		double k_from = 0.0, k_to = 0.0, kappa_from = 0.0, kappa_to = 0.0;
		if (!temperature_of(table, trace, state, static_cast<size_t>(down_from.index), k_from) || !temperature_of(table, trace, state, static_cast<size_t>(down_to.index), k_to) ||
				!ion_terms(table, state.cells[static_cast<size_t>(down_from.index)], k_from, terms, &kappa_from, &terms_from) ||
				!ion_terms(table, state.cells[static_cast<size_t>(down_to.index)], k_to, terms, &kappa_to, &terms_to)) {
			continue;
		}
		struct Share {
			SpeciesId species;
			bool cation;
			int64_t z;
			double t;
			int64_t holds;
		};
		std::vector<Share> shares;
		double total = 0.0;
		for (size_t j = 0; j < table.solution().ions.size(); ++j) {
			const int64_t z = table.solution().ions[j].charge;
			const SpeciesId sp = table.species_of_particle(static_cast<int32_t>(j));
			if (z == 0 || sp.index < 0) {
				continue;
			}
			const bool cation = z > 0;
			const double term = cation ? terms_from[j] / kappa_from : terms_to[j] / kappa_to;
			if (!(term > 0.0)) {
				continue;
			}
			const CellId giver = cation ? down_from : down_to;
			shares.push_back(Share{ sp, cation, z < 0 ? -z : z, term, state.cells[static_cast<size_t>(giver.index)].amount[static_cast<size_t>(sp.index)] });
			total += term;
		}
		const double q = static_cast<double>(g.charge < 0 ? -g.charge : g.charge);
		for (const Share &sh : shares) {
			int64_t moved = 0;
			for (const Leg &leg : c.entry->legs) {
				if (leg.kind != Leg::Kind::Migration || leg.edge != g.edge || leg.a != (sh.cation ? down_from : down_to)) {
					continue;
				}
				for (const SpeciesAmount &m : leg.liquid) {
					moved += m.species == sh.species ? m.amount.quanta : 0;
				}
			}
			const double target = sh.t / total * q / static_cast<double>(sh.z);
			// within a whole ion of its share, unless the ion ran short (half of what its cell held) and others closed it;
			// (Stage 155) a monovalent ion one more where a divalent one's odd unit is left for it to close
			const bool short_of = moved >= sh.holds / 2;
			const bool odd = sh.z == 1 && std::any_of(shares.begin(), shares.end(), [](const Share &o) { return o.z > 1; });
			const double slack = odd ? 2.0 : 1.0;
			if (!short_of && (static_cast<double>(moved) < target - slack - 1e-9 * target || static_cast<double>(moved) > target + slack + 1e-9 * target)) {
				say(std::string("an ion's share of a segment's charge is not its transport number's: ") + std::string(table.species(sh.species).id) +
						text(" moved %lld quanta, its share %lld", moved, static_cast<long long>(target)));
			}
		}
	}
	return out;
}

Violations check_J4(const SpeciesTable &table, const StepTrace &trace) {
	Violations out;
	const CircuitStep c = circuit_step(trace);
	if (c.record == nullptr || c.entry == nullptr) {
		return out;
	}
	const Conducted &r = *c.record;
	const LedgerEntry &e = *c.entry;
	const Snapshot &state = state_at(table, trace, c.index);
	const auto say = [&](const std::string &what) {
		if (out.size() < MAX_MESSAGES) {
			out.push_back(circuit_text("J4", trace, what));
		}
	};
	const double dt = trace.seconds;
	// each cell's energy from the legs, and the enthalpy of what it gained and lost at its own temperature
	const size_t n = trace.after.cells.size();
	std::vector<double> got(n, 0.0), enthalpy(n, 0.0), carried(n, 0.0);
	std::vector<uint8_t> touched(n, 0);
	const auto h_of = [&](SpeciesId s, size_t cell) {
		double kelvin = T0;
		if (!temperature_of(table, trace, state, cell, kelvin)) {
			kelvin = T0;
		}
		const SpeciesDef &d = table.species(s);
		return d.hf + d.cp * (kelvin - T0);
	};
	for (const Leg &leg : e.legs) {
		if (!cell_in(trace, leg.a) || !cell_in(trace, leg.b)) {
			continue;
		}
		const auto a = static_cast<size_t>(leg.a.index), b = static_cast<size_t>(leg.b.index);
		got[a] -= leg.energy.joule();
		got[b] += leg.energy.joule();
		touched[a] = touched[b] = 1;
		const auto put = [&](size_t cell, const SpeciesAmount &m, double sign) {
			if (table.has(m.species)) {
				enthalpy[cell] += sign * static_cast<double>(m.amount.quanta) * MOL_PER_QUANTUM * h_of(m.species, cell);
			}
		};
		if (leg.kind == Leg::Kind::Electrode) {
			for (const SpeciesAmount &m : leg.metal) {
				put(a, m, 1.0);
			}
			for (const SpeciesAmount &m : leg.liquid) {
				put(b, m, 1.0);
			}
		} else if (leg.kind == Leg::Kind::Migration) {
			for (const SpeciesAmount &m : leg.liquid) {
				put(a, m, -1.0);
				put(b, m, 1.0);
				if (table.has(m.species)) { // (Stage 151) its enthalpy carried from where it left: the difference the cell's heat
					carried[b] += static_cast<double>(m.amount.quanta) * MOL_PER_QUANTUM * (h_of(m.species, a) - h_of(m.species, b));
				}
			}
		}
	}
	// each liquid cell's heat: its interfaces' eta Q and reversible heat, its contacts' I^2 R, half of each of its
	// segments' drop times current
	std::vector<double> heat(carried); // (what the ions carried in, and below each cell's own heats)
	std::vector<uint8_t> liquid(n, 0);
	double reversible = 0.0; // the step's sum of A (xi as applied less xi as solved): what rounding to whole quanta moved
	double scale = std::abs(r.loads);
	for (size_t k = 0; k < r.interfaces.size(); ++k) {
		const Conducted::Interface &i = r.interfaces[k];
		const HalfReaction *half = nullptr;
		if (!half_of(table, i.half, half) || !cell_in(trace, i.liquid)) {
			say("an interface names a half-reaction or a cell the world does not have");
			continue;
		}
		const auto l = static_cast<size_t>(i.liquid.index);
		liquid[l] = 1;
		const double nf = static_cast<double>(half->electrons()) * FARADAY;
		const double mol = static_cast<double>(i.electrons) / static_cast<double>(half->electrons()) * MOL_PER_QUANTUM;
		double dh = 0.0; // (its electrons' enthalpy at 25 C, nought: Stage 151)
		for (const Term &t : half->terms()) {
			const SpeciesDef &d = table.species(t.species);
			dh += static_cast<double>(t.nu) * (d.hf + d.cp * (i.kelvin - T0));
		}
		const double a_red = i.e_eq * nf;
		heat[l] += std::abs(i.eta * i.amps) * dt + (-a_red - dh) * mol;
		reversible += a_red * (mol - (-i.amps * dt / nf));
		scale += std::abs(a_red * mol) + std::abs(dh * mol) + std::abs(i.eta * i.amps * dt);
		// its contact's I^2 R: the contact's current is its couples' together, its access once
		bool first = true;
		double contact = 0.0;
		for (size_t j = 0; j < r.interfaces.size(); ++j) {
			if (r.interfaces[j].edge == i.edge) {
				first = first && j >= k;
				contact += r.interfaces[j].amps;
			}
		}
		if (first) {
			heat[l] += contact * contact * i.ohms * dt;
		}
	}
	for (const Conducted::Segment &g : r.segments) {
		if (!cell_in(trace, g.a) || !cell_in(trace, g.b)) {
			continue;
		}
		const double joules = g.amps * g.drop * dt;
		heat[static_cast<size_t>(g.a.index)] += 0.5 * joules;
		heat[static_cast<size_t>(g.b.index)] += 0.5 * joules;
		liquid[static_cast<size_t>(g.a.index)] = liquid[static_cast<size_t>(g.b.index)] = 1;
		scale += std::abs(joules);
	}
	// every cell of the circuit but the room: its energy is its enthalpy's change and its heat, to its rounding
	double room = 0.0, mains = 0.0, cells_enthalpy = 0.0, heats = 0.0;
	for (size_t k = 0; k < n; ++k) {
		if (!touched[k] && !liquid[k]) {
			continue;
		}
		if (trace.meta[k].reservoir) {
			(r.mains.index == static_cast<int64_t>(k) ? mains : room) += got[k];
			continue;
		}
		cells_enthalpy += enthalpy[k];
		heats += heat[k];
		if (!near(got[k], enthalpy[k] + heat[k], 1e-9, JOULE_PER_QUANTUM)) {
			char buffer[200];
			std::snprintf(buffer, sizeof buffer, "cell %zu took %.9g J, its enthalpy's change and its heat %.9g J", k, got[k], enthalpy[k] + heat[k]);
			say(buffer);
		}
	}
	// the room takes the loads' V Q, less what the rounding to whole quanta moved: by Tellegen's theorem the rest balances
	(void)cells_enthalpy;
	(void)heats;
	// (Stage 139) the mains gives what the supplies gave the circuit
	if (!near(mains, -r.supplied, 1e-9, JOULE_PER_QUANTUM)) {
		char buffer[200];
		std::snprintf(buffer, sizeof buffer, "the mains took %.9g J, the supplies gave %.9g J", mains, r.supplied);
		say(buffer);
	}
	const double expect = r.loads + reversible;
	if (!near(room, expect, 1e-6, JOULE_PER_QUANTUM * static_cast<double>(n + 1) + 1e-9 * scale)) {
		char buffer[200];
		std::snprintf(buffer, sizeof buffer, "the room took %.9g J, the loads' V Q and the rounding's %.9g J", room, expect);
		say(buffer);
	}
	return out;
}

Violations check_K0(const SpeciesTable &, const StepTrace &trace) {
	Violations out;
	const auto bit = [](Process p) { return process_bit(p); };
	const auto cell_off = [&](CellId c, Process p) { return cell_in(trace, c) && (trace.meta[static_cast<size_t>(c.index)].off & bit(p)) != 0; };
	const auto name = [](Process p) { return std::string("K0: the ") + (static_cast<size_t>(p) < PROCESS_PARTS ? PROCESS_NAMES[static_cast<size_t>(p)] : "none"); };
	for (const LedgerEntry &entry : trace.ledger) {
		if (out.size() >= MAX_MESSAGES) {
			break;
		}
		const Process p = entry.process;
		if (p == Process::None) {
			continue; // (a command's, between the step's parts)
		}
		switch (entry.kind) {
		case LedgerEntry::Kind::Transfer: {
			if (p == Process::Settle) {
				break; // (the settling's mask is its equilibria's)
			}
			const auto e = static_cast<size_t>(entry.edge.index);
			const bool along = entry.edge.index >= 0 && e < trace.edges.size() && (trace.edges[e].off & bit(p)) != 0;
			if (along || cell_off(entry.from, p) || cell_off(entry.to, p)) {
				out.push_back(name(p) + text(" held off: step %lld: moved along edge %lld, from cell %lld to %lld", static_cast<long long>(trace.step),
						static_cast<long long>(entry.edge.index), static_cast<long long>(entry.from.index), static_cast<long long>(entry.to.index)));
			}
			break;
		}
		case LedgerEntry::Kind::Transform:
			if (cell_off(entry.from, p)) {
				out.push_back(name(p) + text(" held off: step %lld: transformed cell %lld", static_cast<long long>(trace.step), static_cast<long long>(entry.from.index)));
			}
			break;
		case LedgerEntry::Kind::Resize:
			if (p != Process::Settle && cell_off(entry.from, p)) {
				out.push_back(name(p) + text(" held off: step %lld: resized cell %lld", static_cast<long long>(trace.step), static_cast<long long>(entry.from.index)));
			}
			break;
		case LedgerEntry::Kind::Conduct:
			for (const Leg &leg : entry.legs) {
				if (cell_off(leg.a, p) || cell_off(leg.b, p)) {
					out.push_back(name(p) + text(" held off: step %lld: ran a leg from cell %lld to %lld", static_cast<long long>(trace.step),
							static_cast<long long>(leg.a.index), static_cast<long long>(leg.b.index)));
					break;
				}
			}
			break;
		}
	}
	return out;
}

Violations check_all(const SpeciesTable &table, const StepTrace &trace, std::span<const Reaction> equilibria, const ReactionsBySpecies *by) {
	if (!well_formed(table, trace)) {
		return Violations{ text("SHAPE: step %lld: the trace's cell or species counts disagree", static_cast<long long>(trace.step)) };
	}
	Violations out = check_P1(table, trace, equilibria, by);
	{
		Violations v = check_V2(table, trace);
		out.insert(out.end(), v.begin(), v.end());
	}
	{
		const Totals a = totals(table, trace.before), b = totals(table, trace.after);
		for (Violations v : { c1_of(table, trace, a, b), c2_of(table, trace, a, b), c3_of(table, trace, a, b), c4_of(table, trace, a, b) }) {
			out.insert(out.end(), v.begin(), v.end());
		}
	}
	for (const auto check : { check_C5, check_C6, check_C7, check_C8, check_T1, check_T2, check_T3, check_X1, check_X2, check_X3, check_X4, check_S1, check_V1, check_V3, check_V4, check_CL1, check_CL2, check_CL3, check_E1, check_N1, check_W1, check_W2, check_P2, check_P3, check_F1, check_Z1, check_SD2, check_EM1, check_BL1, check_SD3, check_Y1, check_U1, check_J1, check_J2, check_J3, check_J4, check_K0, check_WD1, check_BF1, check_BF2, check_FP1, check_CC1 }) { // (Stage 1041: CC1, the field split gone)
		Violations v = check(table, trace);
		out.insert(out.end(), v.begin(), v.end());
	}
	return out;
}

} // namespace chem
