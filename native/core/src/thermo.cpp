#include "chem/thermo.hpp"

#include "thermo_detail.hpp"

#include <algorithm>
#include <cstring>

#include "chem/conduit.hpp"
#include "chem/math.hpp"

#include <cmath>
#include <cstdlib>
#include <cstdint>
#include <limits>

namespace chem {

namespace {

// A cell's solids' and liquids' volume in two parts (Stage 67): what is fixed (its solids), and what grows with the
// solvent (its liquids, and its solutes' apparent volumes), at 25 C; m^3. false when a condensed species' molar
// volume is unknown.
// (Stage 427, GAME_SPEC §10, Volumes that mix) a mixture's volume of mixing at 25 C into its liquids' groups (below)
void add_mixing(const SpeciesTable &table, const SparseCounts &amount, bool electrolyte, Expanding &x);
void add_mixing(const SpeciesTable &table, std::span<const SpeciesAmount> amounts, bool electrolyte, Expanding &x);

struct Volumes {
	bool defined = false;
	double fixed = 0.0;
	Expanding expanding; // (Stage 108: each liquid's own, the solutes' with water's)
};

Volumes volumes_of(const SpeciesTable &table, const CellState &cell) {
	Volumes out;
	int liquids = 0;
	bool aqueous = false;
	for (size_t s = cell.amount.first(); s < cell.amount.size(); s = cell.amount.after(s)) {
		if (cell.amount[s] == 0) {
			continue;
		}
		const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (def.wall || def.phase == Phase::Gas) {
			continue;
		}
		const double v = static_cast<double>(cell.amount[s]) * MOL_PER_QUANTUM * def.molar_volume;
		if (def.phase == Phase::Aqueous) { // its volume at infinite dilution (GAME_SPEC §10)
			out.expanding.by[0] += v;
			aqueous = aqueous || cell.amount[s] > 0;
			continue;
		}
		if (!(def.molar_volume > 0.0)) {
			return out;
		}
		(def.phase == Phase::Liquid ? out.expanding.by[static_cast<size_t>(def.liquid)] : out.fixed) += v;
		liquids += def.phase == Phase::Liquid && cell.amount[s] > 0 ? 1 : 0;
	}
	if (liquids >= 2 || (aqueous && liquids > 0)) {
		add_mixing(table, cell.amount, true, out.expanding); // (Stage 427) and its volume of mixing
	}
	out.defined = true;
	return out;
}

// the cell's gas, mol (walls are never gas)
double gas_mol(const SpeciesTable &table, const CellState &cell) {
	double gas = 0.0;
	for (size_t s = cell.amount.first(); s < cell.amount.size(); s = cell.amount.after(s)) {
		if (cell.amount[s] > 0 && table.species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Gas) {
			gas += static_cast<double>(cell.amount[s]);
		}
	}
	return gas * MOL_PER_QUANTUM;
}

bool is_sealed(const CellMeta *meta) {
	return meta != nullptr && meta->sealed && meta->rigid && !meta->reservoir;
}

// a sealed vessel's layer at a pressure off the room's (Stage 88); at the room's it is an open cell, to the bit
bool is_pressed(const CellMeta *meta) {
	return meta != nullptr && meta->pressed && meta->layer && !meta->reservoir && (meta->over != 0.0 || meta->cushion > 0.0);
}

// (Stage 428, GAME_SPEC §6 "The head in a column") a layer's head over its top's pressure, Pa: what its chemistry
// stands at besides (its energy and its volume stand at its top's)
double head_of(const CellMeta *meta) {
	return meta != nullptr && meta->layer && !meta->reservoir ? meta->head : 0.0;
}

// A sealed cell's energy by its temperature (GAME_SPEC §6, Stages 67 and 88). Its solids incompressible; its liquids
// (and its solutes' apparent volumes) growing with temperature and giving to pressure: with p = P - P_atm, their
// Gibbs energy G0(T) + V_s p + V_l(T) (p - k(T) p^2 / 2), V_l(T) = expanding e(T), k the solvent's compressibility: at
// the room's pressure they are the table's. From that one potential (so dE = T dS - p dV, T2):
//   their volume V_s + V_l (1 - k p), the room left its gas V_g = A + B p, A = volume - fixed - V_l, B = V_l k;
//   its pressure the root of P V_g = n_gas R T that is not negative: its gas's over its liquid, P_atm - A / B full of
//   liquid with no gas, nought with a void left (no gas and more room than its liquid takes at no pressure);
//   E = U + P_atm V = H(T) - n_gas R T + P_atm V_g + V_l k p^2 / 2 - T V_l' (p - k p^2 / 2) + T V_l k' p^2 / 2;
//   its entropy's part S0(T) + the gas's - V_l' (p - k p^2 / 2) + V_l k' p^2 / 2.
// With no liquid that gives (none, or a table without a compressibility) it is Stage 67's: P = n_gas R T / A, none
// where its solids and liquids leave no room.
// What a cell's liquids are at T, each grown by its own (Stage 108): V_l, dV_l/dT, d2V_l/dT2, m^3 (one liquid: Stage 67's
// expanding e(T) and its derivatives, to the bit)
struct Grown {
	double liquid = 0.0, grows = 0.0, bends = 0.0;
};
Grown grown(const SpeciesTable &table, const Expanding &x, double temperature) {
	Grown out;
	for (size_t k = 0; k < x.by.size(); ++k) {
		if (x.by[k] != 0.0) {
			double de = 0.0, dde = 0.0;
			const double e = expansion(table, static_cast<int32_t>(k), temperature, &de, &dde);
			out.liquid += x.by[k] * e;
			out.grows += x.by[k] * de;
			out.bends += x.by[k] * dde;
		}
	}
	return out;
}

struct Sealed {
	double formation = 0.0, capacity = 0.0; // J, J/K: sum of n_i Hf_i, of n_i Cp_i
	double gas = 0.0; // mol
	double volume = 0.0, fixed = 0.0; // m^3
	Expanding expanding; // m^3 at 25 C, each liquid's
	double room = P_ATMOSPHERE; // Pa (Stage 101: its world's room pressure, what its energy is reckoned from)

	struct State {
		double temperature = 0.0, energy = 0.0, slope = 0.0; // K, J, dE/dT (J/K)
		double free = 0.0, pressure = 0.0; // m^3 (the room its gas has, at its pressure), Pa
	};

	// false where it has no pressure: no temperature, or nothing in it gives and its solids and liquids leave no room
	bool at(const SpeciesTable &table, double temperature, State &out) const {
		out.temperature = temperature;
		if (!(temperature > 0.0)) {
			return false;
		}
		// (Stage 99) each liquid g: V_g, dV_g/dT, d2V_g/dT2 and its own k, dk/dT, d2k/dT2; every term below a sum over them,
		// one liquid's written as Stage 88 wrote it (water alone: to the bit)
		struct Own {
			double v = 0.0, grows = 0.0, bends = 0.0, k = 0.0, dk = 0.0, ddk = 0.0;
		};
		std::array<Own, MAX_LIQUIDS> own{};
		const bool gives = expanding.total() > 0.0;
		double liquid = 0.0, b = 0.0; // V_l, and sum of V_g k_g
		for (size_t g = 0; g < expanding.by.size(); ++g) {
			if (expanding.by[g] != 0.0) {
				Own &o = own[g];
				double de = 0.0, dde = 0.0;
				const double e = expansion(table, static_cast<int32_t>(g), temperature, &de, &dde);
				o.v = expanding.by[g] * e;
				o.grows = expanding.by[g] * de;
				o.bends = expanding.by[g] * dde;
				o.k = gives ? compressibility(table, static_cast<int32_t>(g), temperature, &o.dk, &o.ddk) : 0.0;
				liquid += o.v;
				b += o.v * o.k;
			}
		}
		const double a = volume - fixed - liquid, n = gas * GAS_CONSTANT * temperature;
		if (b > 0.0) {
			// B P^2 + (A - B P_atm) P - n R T = 0: its root that is not negative, in the form that loses no digits
			const double c = a - b * room, root = std::sqrt(c * c + 4.0 * b * n);
			out.pressure = c > 0.0 ? 2.0 * n / (c + root) : (root - c) / (2.0 * b);
		} else {
			if (!(a > 0.0)) {
				return false;
			}
			out.pressure = n / a;
		}
		const double p = out.pressure - room, half = 0.5 * p * p;
		out.free = std::max(a + b * p, 0.0);
		// the sums over its liquids, q_g = p - k_g p^2 / 2 what liquid g's potential rises by, per volume
		double grown_at = 0.0, held = 0.0, stiffens = 0.0, a1 = 0.0, a2 = 0.0, a3 = 0.0, a4 = 0.0, b1 = 0.0, b2 = 0.0;
		for (const Own &o : own) {
			if (o.v == 0.0 && o.grows == 0.0) {
				continue;
			}
			const double q = p - o.k * half;
			grown_at += o.grows * (1.0 - o.k * p) - o.v * o.dk * p;
			held += temperature * o.grows * q;
			stiffens += temperature * o.v * o.dk * half;
			a1 += (o.grows * o.k + 2.0 * o.v * o.dk) * half;
			a2 += o.grows * q;
			a3 += temperature * o.bends * q;
			a4 += temperature * (2.0 * o.grows * o.dk + o.v * o.ddk) * half;
			b1 += temperature * o.grows * (1.0 - o.k * p);
			b2 += temperature * o.v * o.dk * p;
		}
		// dV_g/dT at its pressure, and dP/dT at its volume: P' (V_g + P B) = n_gas R - P dV_g/dT
		const double room_grows = -grown_at, stiff = out.free + out.pressure * b;
		const double rises = stiff > 0.0 ? (gas * GAS_CONSTANT - out.pressure * room_grows) / stiff : 0.0;
		out.energy = formation + capacity * (temperature - T0) - n + room * out.free + b * half - held + stiffens;
		const double at_pressure = capacity - gas * GAS_CONSTANT + room * room_grows + a1 - a2 - a3 + a4;
		const double at_temperature = room * b + b * p - b1 + b2;
		out.slope = at_pressure + at_temperature * rises;
		return true;
	}

	// The temperature at which it holds `energy` J, from `guess` K (0: none), by Newton's steps: the linear model's
	// (Stage 28's, nothing growing) first, then each by the slope, halved while it would have no pressure; kept between
	// the temperatures found to hold less and more (Stage 88: its energy bends where it fills, or a void opens)
	bool solve(const SpeciesTable &table, double energy, double guess, State &out) const {
		const double cv = capacity - gas * GAS_CONSTANT;
		if (!(cv > 0.0)) {
			return false;
		}
		double t = guess > 0.0 ? guess : (energy - room * (volume - fixed - expanding.total()) - formation + capacity * T0) / cv;
		if (!(t > 0.0) || !at(table, t, out)) {
			t = T0;
			if (!at(table, t, out)) {
				return false;
			}
		}
		double below = 0.0, above = 0.0; // temperatures that hold less, and more (0: none yet)
		for (int i = 0; i < 64; ++i) {
			if (!(out.slope > 0.0)) {
				return false;
			}
			if (out.energy < energy) {
				below = t;
			} else if (out.energy > energy) {
				above = t;
			}
			double step = (energy - out.energy) / out.slope;
			if (below > 0.0 && above > 0.0 && !(t + step > below && t + step < above)) {
				step = 0.5 * (below + above) - t; // (past what holds it: between them)
			}
			State next;
			int halved = 0;
			while (!at(table, t + step, next) && halved < 60) {
				step *= 0.5;
				++halved;
			}
			if (halved == 60) {
				return false;
			}
			t += step;
			out = next;
			if (std::fabs(step) <= 1e-13 * t) {
				return true;
			}
		}
		return std::fabs(energy - out.energy) <= 1e-9 * (std::fabs(energy) + 1.0);
	}

	// its pressure at a temperature alone (the potentials' and the entropy's): false where it has none
	bool pressure_at(const SpeciesTable &table, double temperature, double &pressure, double &free) const {
		State state;
		if (!at(table, temperature, state)) {
			return false;
		}
		pressure = state.pressure;
		free = state.free;
		return true;
	}
};

// A sealed vessel's layer by its temperature (GAME_SPEC §6, Stage 88): at its vessel's pressure, p over the room's,
// taking the volume it needs. The same potential as Sealed's: its enthalpy at that pressure
//   H(T) = H0(T) + V_s p + V_l (p - k p^2 / 2) - T (V_l' (p - k p^2 / 2) - V_l k' p^2 / 2)
// (its gas's the table's: an ideal gas's does not know its pressure); its volume V_s + V_l (1 - k p) + n_gas R T / P.
// What stands in it, whatever it does at that pressure, is that enthalpy: its energy E = U + P_atm V and p times the
// volume it had taken when its vessel was last sized (the work of its growing since is the vessel's to book).
struct Pressed {
	double formation = 0.0, capacity = 0.0; // J, J/K
	double gas = 0.0; // mol
	double fixed = 0.0; // m^3
	Expanding expanding; // m^3 at 25 C, each liquid's
	double over = 0.0; // Pa
	double room = P_ATMOSPHERE; // Pa (Stage 101: its world's room pressure, what `over` is over)

	struct State {
		double temperature = 0.0, enthalpy = 0.0, slope = 0.0; // K, J, dH/dT at its pressure (J/K)
		double volume = 0.0; // m^3
	};

	void at(const SpeciesTable &table, double temperature, State &out) const {
		const bool gives = expanding.total() != 0.0;
		const double half = 0.5 * over * over;
		// (Stage 108) each liquid by its own expansion, (Stage 99) and its own compressibility, the terms as Stage 88 wrote
		// them for one
		double held = 0.0, bends = 0.0, takes = 0.0;
		for (size_t g = 0; g < expanding.by.size(); ++g) {
			if (expanding.by[g] != 0.0) {
				double de = 0.0, dde = 0.0, dk = 0.0, ddk = 0.0;
				const double e = expansion(table, static_cast<int32_t>(g), temperature, &de, &dde);
				const double k = gives ? compressibility(table, static_cast<int32_t>(g), temperature, &dk, &ddk) : 0.0, q = over - k * half;
				held += expanding.by[g] * (e * q - temperature * (de * q - e * dk * half));
				bends += expanding.by[g] * temperature * (-dde * q + 2.0 * de * dk * half + e * ddk * half);
				takes += expanding.by[g] * e * (1.0 - k * over);
			}
		}
		out.temperature = temperature;
		out.enthalpy = formation + capacity * (temperature - T0) + fixed * over + held;
		out.slope = capacity + bends;
		out.volume = fixed + takes + gas * GAS_CONSTANT * temperature / (room + over);
	}

	// the temperature at which it holds `enthalpy` J at its pressure, by Newton's steps from the room's-pressure one
	bool solve(const SpeciesTable &table, double enthalpy, double guess, State &out) const {
		if (!(capacity > 0.0) || !(room + over > 0.0)) {
			return false;
		}
		double t = guess > 0.0 ? guess : T0 + (enthalpy - formation) / capacity;
		if (!(t > 0.0)) {
			t = T0;
		}
		at(table, t, out);
		for (int i = 0; i < 64; ++i) {
			if (!(out.slope > 0.0)) {
				return false;
			}
			double step = (enthalpy - out.enthalpy) / out.slope;
			while (!(t + step > 0.0)) {
				step *= 0.5;
			}
			t += step;
			at(table, t, out);
			if (std::fabs(step) <= 1e-13 * t) {
				return true;
			}
		}
		return std::fabs(enthalpy - out.enthalpy) <= 1e-9 * (std::fabs(enthalpy) + 1.0);
	}
};

// (Stage 88) What a sealed vessel's layer feels of its vessel as it grows (CellMeta::cushion): having taken `taken`
// m^3 at the pressure p0 when the vessel was last sized, with a cushion c of the vessel's free volume, it stands at
// p0 (c / (c - dV))^g grown by dV, g = 5/3: stiffer than an ideal gas's own compression either way (its exponent the
// largest a gas has), so that the work a layer books against it, the integral of that pressure, is at least what its
// vessel's gas takes compressed and at most what it gives expanding. No cushion: at p0 whatever it takes.
constexpr double CUSHION_POWER = 5.0 / 3.0;

struct Cushion {
	double p0 = P_ATMOSPHERE, taken = 0.0, cushion = 0.0, room = P_ATMOSPHERE; // Pa, m^3, m^3, Pa

	explicit Cushion(const CellMeta &meta) : p0(meta.room + meta.over), taken(meta.volume), cushion(meta.cushion), room(meta.room) {}
	bool none() const { return !(cushion > 0.0); }
	// what it has grown by where it stands at `pressure`, and the work it has done on its vessel getting there, over the
	// room's (J: E = U + P_atm V)
	double grown(double pressure) const { return cushion * (1.0 - pow(p0 / pressure, 1.0 / CUSHION_POWER)); }
	double work(double pressure) const {
		return p0 * cushion / (CUSHION_POWER - 1.0) * (pow(pressure / p0, (CUSHION_POWER - 1.0) / CUSHION_POWER) - 1.0) - room * grown(pressure);
	}
};

// The pressure at which `gap` (falling as the pressure rises; NaN: none) is nought, from `start`: bracketed by fours,
// then regula falsi (Illinois') in the pressure's logarithm. false where it has no sign to find.
template <typename Gap>
bool pressure_root(Gap &&gap, double start, double &pressure) {
	constexpr double LEAST = 1e-6, MOST = 1e10;
	double lo = start, hi = start;
	double f_lo = gap(lo), f_hi = f_lo;
	if (f_lo != f_lo) {
		return false;
	}
	if (f_lo > 0.0) {
		while (f_hi > 0.0 && hi < MOST) {
			lo = hi;
			f_lo = f_hi;
			hi *= 4.0;
			f_hi = gap(hi);
			if (f_hi != f_hi) {
				return false;
			}
		}
	} else if (f_lo < 0.0) {
		while (f_lo < 0.0 && lo > LEAST) {
			hi = lo;
			f_hi = f_lo;
			lo *= 0.25;
			f_lo = gap(lo);
			if (f_lo != f_lo) {
				return false;
			}
		}
	}
	if (f_lo == 0.0 || !(f_lo > 0.0 && f_hi < 0.0)) {
		pressure = f_hi == 0.0 || f_lo < 0.0 ? hi : lo; // (found, or none to find: the nearer end)
		return f_lo == 0.0 || f_hi == 0.0;
	}
	int side = 0;
	for (int i = 0; i < 200 && hi - lo > 1e-14 * hi; ++i) {
		const double l_lo = log(lo), l_hi = log(hi);
		double middle = exp((l_lo * f_hi - l_hi * f_lo) / (f_hi - f_lo));
		if (!(middle > lo && middle < hi)) {
			middle = 0.5 * (lo + hi);
		}
		const double f = gap(middle);
		if (f != f) {
			return false;
		}
		if (f == 0.0) {
			lo = hi = middle;
			break;
		}
		if (f > 0.0) {
			lo = middle;
			f_lo = f;
			f_hi *= side == 1 ? 0.5 : 1.0;
			side = 1;
		} else {
			hi = middle;
			f_hi = f;
			f_lo *= side == -1 ? 0.5 : 1.0;
			side = -1;
		}
	}
	pressure = hi;
	return true;
}

// A sealed vessel's layer's state from the energy it holds (E = U + P_atm V, as its vessel was last sized), against
// its cushion: the pressure at which the volume its contents take, at the temperature that holds their enthalpy there,
// is what it had taken and has grown by; its enthalpy there its energy less the work it did growing and that
// pressure's times its volume. `model.over` is not read.
bool layer_state(const SpeciesTable &table, Pressed model, const Cushion &c, double energy, double guess, Pressed::State &out, double &pressure) {
	if (c.none()) {
		model.over = c.p0 - c.room;
		model.room = c.room;
		pressure = c.p0;
		return model.solve(table, energy + model.over * c.taken, guess, out);
	}
	model.room = c.room;
	const auto gap = [&](double p) {
		model.over = p - c.room;
		const double grown = c.grown(p);
		if (!model.solve(table, energy - c.work(p) + model.over * (c.taken + grown), guess, out)) {
			return std::numeric_limits<double>::quiet_NaN();
		}
		return out.volume - c.taken - grown;
	};
	if (!pressure_root(gap, c.p0, pressure)) {
		return false;
	}
	return gap(pressure) == gap(pressure); // (its state there; false where it has none)
}

// its pressure at a temperature alone (its entropy's and its potentials'): where its contents' volume at that
// temperature is what it had taken and has grown by
bool layer_pressure(const SpeciesTable &table, Pressed model, const Cushion &c, double temperature, double &pressure) {
	if (c.none()) {
		pressure = c.p0;
		return true;
	}
	Pressed::State at;
	model.room = c.room;
	const auto gap = [&](double p) {
		model.over = p - c.room;
		model.at(table, temperature, at);
		return at.volume - c.taken - c.grown(p);
	};
	return pressure_root(gap, c.p0, pressure);
}

// a sealed vessel's layer's pressure over the standard's at a temperature; INFINITE where it has none
// (Stage 428) `head`: with its head (what its chemistry stands at), or without (what its entropy does)
double pressed_ratio(const SpeciesTable &table, const CellState &cell, const CellMeta &meta, double temperature, bool head = true) {
	const Volumes volumes = volumes_of(table, cell);
	double pressure = 0.0;
	if (!volumes.defined || !layer_pressure(table, Pressed{ 0.0, 0.0, gas_mol(table, cell), volumes.fixed, volumes.expanding, 0.0 }, Cushion(meta), temperature, pressure)) {
		return std::numeric_limits<double>::infinity();
	}
	return (head ? pressure + meta.head : pressure) / P_STANDARD; // (Stage 428: and its head)
}

} // namespace

namespace {
// (Stage 341, GAME_SPEC §10, The excess with temperature) a solution's excess enthalpy at 25 °C, J, and its heat
// capacity, J/K: L = -R T0^2 Lambda and J = -2 R T0 Lambda - R T0^2 Kappa (nought with no solution)
struct ExcessHeat {
	double enthalpy = 0.0, capacity = 0.0;
};
ExcessHeat excess_heat(const SpeciesTable &table, const SparseCounts &amount);
ExcessHeat excess_heat(const SpeciesTable &table, std::span<const SpeciesAmount> amounts);
} // namespace

MatterSums matter_sums(const SpeciesTable &table, const CellState &cell) {
	MatterSums out;
	for (size_t s = cell.amount.first(); s < cell.amount.size(); s = cell.amount.after(s)) {
		if (cell.amount[s] == 0) {
			continue;
		}
		const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (!def.has_thermo) {
			out.known = false;
			return out;
		}
		const double mol = static_cast<double>(cell.amount[s]) * MOL_PER_QUANTUM;
		out.formation += mol * def.hf;
		out.capacity += mol * def.cp;
	}
	// (Stage 341) the solution's excess: its enthalpy L + J (T - T0) as the species' own Hf + Cp (T - T0) is
	const ExcessHeat excess = excess_heat(table, cell.amount);
	out.excess = excess.enthalpy;
	out.excess_capacity = excess.capacity;
	out.formation += excess.enthalpy;
	out.capacity += excess.capacity;
	return out;
}

Thermal thermal_state(const SpeciesTable &table, const CellState &cell, const CellMeta *meta) {
	return thermal_state(table, cell, meta, matter_sums(table, cell));
}

Thermal thermal_state(const SpeciesTable &table, const CellState &cell, const CellMeta *meta, const MatterSums &sums) {
	Thermal out;
	if (!sums.known) {
		return out;
	}
	out.excess = sums.excess; // (Stage 341)
	out.excess_capacity = sums.excess_capacity;
	const double formation = sums.formation, capacity = sums.capacity;
	if (!(capacity > 0.0)) {
		return out;
	}
	if (is_sealed(meta)) {
		const Volumes volumes = volumes_of(table, cell);
		if (!volumes.defined) {
			return out;
		}
		const Sealed model{ formation, capacity, gas_mol(table, cell), meta->volume, volumes.fixed, volumes.expanding, meta->room };
		Sealed::State at;
		if (!model.solve(table, static_cast<double>(cell.energy) * JOULE_PER_QUANTUM, 0.0, at)) {
			return out; // no room for its gas, or no temperature that holds its energy: no pressure (V3)
		}
		out.sealed = true;
		out.free_volume = at.free;
		out.heat_capacity = at.slope;
		out.temperature = at.temperature;
		out.pressure = at.pressure;
		out.defined = true;
		return out;
	}
	if (is_pressed(meta)) {
		const Volumes volumes = volumes_of(table, cell);
		if (!volumes.defined) {
			return out;
		}
		const Pressed model{ formation, capacity, gas_mol(table, cell), volumes.fixed, volumes.expanding, meta->over, meta->room };
		Pressed::State at;
		double pressure = 0.0;
		if (!layer_state(table, model, Cushion(*meta), static_cast<double>(cell.energy) * JOULE_PER_QUANTUM, 0.0, at, pressure)) {
			return out;
		}
		out.heat_capacity = at.slope; // (at its pressure: against its cushion a little less; a liquid's hardly differs)
		out.temperature = at.temperature;
		out.pressure = pressure;
		out.free_volume = at.volume; // (a layer's: the volume it takes now)
		out.defined = true;
		return out;
	}
	out.defined = true;
	out.heat_capacity = capacity;
	out.pressure = meta != nullptr ? meta->room : P_ATMOSPHERE; // (Stage 101: open, at its room's)
	out.temperature = T0 + (static_cast<double>(cell.energy) * JOULE_PER_QUANTUM - formation) / capacity;
	out.plain = true; // (Stage 168)
	out.formation = formation;
	return out;
}

double enthalpy_at(const SpeciesTable &table, const CellState &cell, double temperature, bool &ok) {
	ok = true;
	double h = 0.0;
	for (size_t s = cell.amount.first(); s < cell.amount.size(); s = cell.amount.after(s)) {
		if (cell.amount[s] == 0) {
			continue;
		}
		const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (!def.has_thermo) {
			ok = false;
			return 0.0;
		}
		h += static_cast<double>(cell.amount[s]) * MOL_PER_QUANTUM * (def.hf + def.cp * (temperature - T0));
	}
	const ExcessHeat excess = excess_heat(table, cell.amount); // (Stage 341: thermal_state's inverse)
	return h + excess.enthalpy + excess.capacity * (temperature - T0);
}

Energy enthalpy_carried(const SpeciesTable &table, std::span<const SpeciesAmount> amounts, double temperature) {
	double joule = 0.0;
	for (const SpeciesAmount &a : amounts) {
		const SpeciesDef &def = table.species(a.species);
		joule += static_cast<double>(a.amount.quanta) * MOL_PER_QUANTUM * (def.hf + def.cp * (temperature - T0));
	}
	// (Stage 341) a parcel carries its own excess: a part of a solution in proportion, its share of the whole's
	const ExcessHeat excess = excess_heat(table, amounts);
	joule += excess.enthalpy + excess.capacity * (temperature - T0);
	bool ok = false;
	return energy_from_joule(joule, ok);
}

namespace {

constexpr double INFINITE = std::numeric_limits<double>::infinity();

// A solute's molality is its amount per 55.51 mol of the cell's liquid: per kg
// when the liquid is water (18.015 g/mol). Counting the solvent in moles, not
// kilograms, is what keeps a mixed solvent consistent with its solutes
// (Gibbs-Duhem).
constexpr double SOLVENT_MOL_PER_UNIT = 1.0 / 0.018015;

// What a cell's mixtures hold, in quanta: its gas; its liquid (the solvent)
// and the particles dissolved in it (GAME_SPEC §4.6). Walls are in neither.
// With them, the excess of the solution (GAME_SPEC §10): each particle's
// ln gamma, and the solvent's share of it.
struct Mix {
	// (Stage 64) the table's own particles only are set and read: n of them zeroed, not the whole bound's
	explicit Mix(size_t n) {
		std::fill_n(particles.begin(), n, 0.0);
		std::fill_n(ln_gamma.begin(), n, 0.0);
		std::fill_n(ln_gamma_slope.begin(), n, 0.0);
		std::fill_n(ln_gamma_curve.begin(), n, 0.0);
	}
	// (Stage 64) the listed particles only: no other is read
	explicit Mix(const uint8_t *ions, size_t count) {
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
	std::array<double, MAX_PARTICLES> particles;
	double dissolved = 0.0; // the particles' sum
	std::array<double, MAX_PARTICLES> ln_gamma;
	double solvent_excess = 0.0; // the excess part of ln a of the solvent
	// (Stage 341, GAME_SPEC §10) the excess's slope and curve in T at 25 °C, each particle's and the solvent's, and
	// their sums over the mixture's moles (excess_of): what its heat is, and what warm() takes ln gamma to T by
	std::array<double, MAX_PARTICLES> ln_gamma_slope, ln_gamma_curve;
	double solvent_slope = 0.0, solvent_curve = 0.0;
	double lambda = 0.0, kappa = 0.0; // mol/K, mol/K^2
	bool layered = false;
	double pressure_ratio = P_ATMOSPHERE / P_STANDARD; // the cell's pressure over the standard's (Stage 28: a sealed cell's own)
	double kelvin = T0; // (Stage 341) the liquid's temperature, which the excess is of (GAME_SPEC §10)
	// (Stage 108) each liquid species it holds (MAX_LIQUIDS at most: what more there are mixes ideally), its quanta, and
	// its ln gamma among them by NRTL (GAME_SPEC §10), set by complete() where two or more mix otherwise than ideally
	int liquid_kinds = 0;
	bool mixes = false; // some ln gamma is set
	Liquids *strata = nullptr; // (Stage 532) where the liquids it stands as are told, if asked (nrtl())
	std::array<const SpeciesDef *, MAX_LIQUIDS> liquid_def{};
	std::array<int32_t, MAX_LIQUIDS> liquid_species{};
	std::array<double, MAX_LIQUIDS> liquid_amount{}, liquid_ln_gamma{};
	void add_liquid(const SpeciesDef &def, int32_t species, double quanta) {
		if (liquid_kinds < MAX_LIQUIDS) {
			liquid_def[static_cast<size_t>(liquid_kinds)] = &def;
			liquid_species[static_cast<size_t>(liquid_kinds)] = species;
			liquid_amount[static_cast<size_t>(liquid_kinds)] = quanta;
			++liquid_kinds;
		}
	}
};

// (Stage 108, GAME_SPEC §10) NRTL among a mixture's liquids: for each i, with G_ji = exp(-alpha_ji tau_ji) (G_ii = 1,
// tau_ii = 0) over the liquids' mole fractions x (solutes not counted),
//   ln gamma_i = sum_j x_j tau_ji G_ji / sum_k x_k G_ki + sum_j (x_j G_ij / sum_k x_k G_kj) (tau_ij - sum_m x_m tau_mj G_mj / sum_k x_k G_kj)
// a pair the table does not list with tau 0: ideal.
using Matrix = std::array<std::array<double, MAX_LIQUIDS>, MAX_LIQUIDS>;
using Row = std::array<double, MAX_LIQUIDS>;

// each liquid's ln gamma at the mole fractions x (the sums as Stage 108 wrote them)
void nrtl_at(int n, const Matrix &tau, const Matrix &g, const Row &x, Row &ln_gamma) {
	Row num{}, den{}; // num_j = sum_k x_k tau_kj G_kj, den_j = sum_k x_k G_kj
	for (int j = 0; j < n; ++j) {
		for (int k = 0; k < n; ++k) {
			const double w = x[static_cast<size_t>(k)] * g[static_cast<size_t>(k)][static_cast<size_t>(j)];
			num[static_cast<size_t>(j)] += w * tau[static_cast<size_t>(k)][static_cast<size_t>(j)];
			den[static_cast<size_t>(j)] += w;
		}
	}
	for (int i = 0; i < n; ++i) {
		double ln = den[static_cast<size_t>(i)] > 0.0 ? num[static_cast<size_t>(i)] / den[static_cast<size_t>(i)] : 0.0;
		for (int j = 0; j < n; ++j) {
			if (den[static_cast<size_t>(j)] > 0.0) {
				ln += x[static_cast<size_t>(j)] * g[static_cast<size_t>(i)][static_cast<size_t>(j)] / den[static_cast<size_t>(j)] *
						(tau[static_cast<size_t>(i)][static_cast<size_t>(j)] - num[static_cast<size_t>(j)] / den[static_cast<size_t>(j)]);
			}
		}
		ln_gamma[static_cast<size_t>(i)] = ln;
	}
}

// (Stage 99, GAME_SPEC §10, Liquids that do not mix) The liquids a mixture of composition z stands as: where one liquid
// would be unstable, two (or more) in equilibrium, every species at one activity in all of them (the lower convex
// hull of the Gibbs energy of mixing). One candidate for each of the liquids that split from one another (`splits`),
// begun nearly pure; then, until nothing changes: each candidate's gammas at its composition; the candidates' shares
// beta >= 0 minimising Michelsen's Q = sum_j beta_j - sum_i z_i ln E_i, E_i = sum_j beta_j / gamma_i^j (convex: Newton's
// steps, a candidate at no share held there while Q rises with it); their compositions x_i^j = z_i / (E_i gamma_i^j).
// Returns how many liquids there are (candidates left with a share, two of one composition counted once); with more
// than one, ln_a is each species' ln activity (ln(x gamma) in the liquid of the largest share) and share[j][i] what
// part of species i is in liquid j.
struct Flash {
	int count = 1;
	Row ln_a{};
	Matrix share{}; // [liquid][species]
};
Flash flash(int n, const Matrix &tau, const Matrix &g, const std::array<std::array<bool, MAX_LIQUIDS>, MAX_LIQUIDS> &splits, const Row &z) {
	Flash out;
	// the candidates: the liquids that split from one another, the most plentiful first
	std::array<int, MAX_LIQUIDS> seed{}, order{};
	int phases = 0;
	for (int i = 0; i < n; ++i) {
		order[static_cast<size_t>(i)] = i;
	}
	std::sort(order.begin(), order.begin() + n, [&](int a, int b) { return z[static_cast<size_t>(a)] != z[static_cast<size_t>(b)] ? z[static_cast<size_t>(a)] > z[static_cast<size_t>(b)] : a < b; });
	for (int k = 0; k < n; ++k) {
		const int i = order[static_cast<size_t>(k)];
		if (!(z[static_cast<size_t>(i)] > 0.0)) {
			continue;
		}
		bool from_all = true, from_one = phases > 0;
		for (int p = 0; p < phases; ++p) {
			from_all = from_all && splits[static_cast<size_t>(i)][static_cast<size_t>(seed[static_cast<size_t>(p)])];
		}
		if (phases == 0) { // the first: one that splits from another that is there
			for (int j = 0; j < n; ++j) {
				from_one = from_one || (j != i && z[static_cast<size_t>(j)] > 0.0 && splits[static_cast<size_t>(i)][static_cast<size_t>(j)]);
			}
		}
		if (from_all && from_one) {
			seed[static_cast<size_t>(phases++)] = i;
		}
	}
	if (phases < 2) {
		return out;
	}
	// each candidate begun at its seed with a trace of the others: what each would hold of them at its dilute limit,
	// ln gamma_i (in pure s) = tau_si + tau_is G_is
	Matrix x{}, ln_gamma{}; // [liquid][species]
	Row beta{};
	double seeds = 0.0;
	for (int p = 0; p < phases; ++p) {
		seeds += z[static_cast<size_t>(seed[static_cast<size_t>(p)])];
	}
	for (int p = 0; p < phases; ++p) {
		const auto s = static_cast<size_t>(seed[static_cast<size_t>(p)]);
		double sum = 0.0;
		for (int i = 0; i < n; ++i) {
			const auto at = static_cast<size_t>(i);
			const double dilute = at == s ? 0.0 : tau[s][at] + tau[at][s] * g[at][s];
			x[static_cast<size_t>(p)][at] = at == s ? 1.0 : z[at] * exp(-std::max(dilute, 0.0));
			sum += x[static_cast<size_t>(p)][at];
		}
		for (int i = 0; i < n; ++i) {
			x[static_cast<size_t>(p)][static_cast<size_t>(i)] /= sum;
		}
		beta[static_cast<size_t>(p)] = z[s] / seeds;
	}
	Row e{};
	const auto q_at = [&](const Row &b) { // Michelsen's Q, and each species' E
		double q = 0.0;
		for (int p = 0; p < phases; ++p) {
			q += b[static_cast<size_t>(p)];
		}
		for (int i = 0; i < n; ++i) {
			double ei = 0.0;
			for (int p = 0; p < phases; ++p) {
				ei += b[static_cast<size_t>(p)] * exp(-ln_gamma[static_cast<size_t>(p)][static_cast<size_t>(i)]);
			}
			e[static_cast<size_t>(i)] = ei;
			if (z[static_cast<size_t>(i)] > 0.0) {
				q -= ei > 0.0 ? z[static_cast<size_t>(i)] * log(ei) : -INFINITE;
			}
		}
		return q;
	};
	for (int round = 0; round < 400; ++round) {
		for (int p = 0; p < phases; ++p) {
			nrtl_at(n, tau, g, x[static_cast<size_t>(p)], ln_gamma[static_cast<size_t>(p)]);
		}
		// the shares: Newton's steps on Q, a candidate at no share kept there while Q's slope by it is not negative
		double q = q_at(beta);
		for (int step = 0; step < 60; ++step) {
			Row slope{};
			Matrix h{};
			for (int p = 0; p < phases; ++p) {
				double s = 1.0;
				for (int i = 0; i < n; ++i) {
					const auto at = static_cast<size_t>(i);
					if (z[at] > 0.0) {
						s -= z[at] / e[at] * exp(-ln_gamma[static_cast<size_t>(p)][at]);
					}
				}
				slope[static_cast<size_t>(p)] = s;
				for (int r = 0; r < phases; ++r) {
					double sum = 0.0;
					for (int i = 0; i < n; ++i) {
						const auto at = static_cast<size_t>(i);
						if (z[at] > 0.0) {
							sum += z[at] / (e[at] * e[at]) * exp(-ln_gamma[static_cast<size_t>(p)][at] - ln_gamma[static_cast<size_t>(r)][at]);
						}
					}
					h[static_cast<size_t>(p)][static_cast<size_t>(r)] = sum;
				}
			}
			std::array<bool, MAX_LIQUIDS> held{};
			int moving = 0;
			for (int p = 0; p < phases; ++p) {
				held[static_cast<size_t>(p)] = !(beta[static_cast<size_t>(p)] > 0.0) && slope[static_cast<size_t>(p)] >= 0.0;
				moving += held[static_cast<size_t>(p)] ? 0 : 1;
			}
			if (moving == 0) {
				break;
			}
			// H d = -slope over the candidates that move (Gauss and Jordan's elimination, a pivot at each)
			Row d{};
			{
				Matrix m = h;
				Row rhs{};
				for (int p = 0; p < phases; ++p) {
					rhs[static_cast<size_t>(p)] = -slope[static_cast<size_t>(p)];
				}
				bool solved = true;
				for (int c = 0; c < phases && solved; ++c) {
					if (held[static_cast<size_t>(c)]) {
						continue;
					}
					int pivot = -1;
					double most = 0.0;
					for (int r = c; r < phases; ++r) {
						if (!held[static_cast<size_t>(r)] && std::fabs(m[static_cast<size_t>(r)][static_cast<size_t>(c)]) > most) {
							most = std::fabs(m[static_cast<size_t>(r)][static_cast<size_t>(c)]);
							pivot = r;
						}
					}
					if (pivot < 0 || !(most > 1e-300)) {
						solved = false;
						break;
					}
					std::swap(m[static_cast<size_t>(c)], m[static_cast<size_t>(pivot)]);
					std::swap(rhs[static_cast<size_t>(c)], rhs[static_cast<size_t>(pivot)]);
					for (int r = 0; r < phases; ++r) {
						if (r == c || held[static_cast<size_t>(r)]) {
							continue;
						}
						const double f = m[static_cast<size_t>(r)][static_cast<size_t>(c)] / m[static_cast<size_t>(c)][static_cast<size_t>(c)];
						for (int k = 0; k < phases; ++k) {
							m[static_cast<size_t>(r)][static_cast<size_t>(k)] -= f * m[static_cast<size_t>(c)][static_cast<size_t>(k)];
						}
						rhs[static_cast<size_t>(r)] -= f * rhs[static_cast<size_t>(c)];
					}
				}
				for (int p = 0; p < phases; ++p) {
					// (two candidates of one composition make H singular: then down the slope alone)
					d[static_cast<size_t>(p)] = held[static_cast<size_t>(p)] ? 0.0 : solved ? rhs[static_cast<size_t>(p)] / m[static_cast<size_t>(p)][static_cast<size_t>(p)] : -slope[static_cast<size_t>(p)];
				}
			}
			// no share under nought; then shorter while Q does not fall
			double length = 1.0;
			for (int p = 0; p < phases; ++p) {
				if (d[static_cast<size_t>(p)] < 0.0 && beta[static_cast<size_t>(p)] + length * d[static_cast<size_t>(p)] < 0.0) {
					length = -beta[static_cast<size_t>(p)] / d[static_cast<size_t>(p)];
				}
			}
			Row next{};
			double q_next = q, moved = 0.0;
			bool fell = false;
			for (int halving = 0; halving < 40 && !fell; ++halving, length *= 0.5) {
				moved = 0.0;
				for (int p = 0; p < phases; ++p) {
					next[static_cast<size_t>(p)] = std::max(beta[static_cast<size_t>(p)] + length * d[static_cast<size_t>(p)], 0.0);
					moved = std::max(moved, std::fabs(next[static_cast<size_t>(p)] - beta[static_cast<size_t>(p)]));
				}
				q_next = q_at(next);
				fell = q_next <= q;
			}
			if (!fell) {
				q_at(beta); // (e as at beta)
				break;
			}
			beta = next;
			q = q_next;
			if (moved <= 1e-15) {
				break;
			}
		}
		// each candidate's composition there (normalised: one at no share sums to less than 1), and how far it moved
		double change = 0.0;
		for (int p = 0; p < phases; ++p) {
			Row next{};
			double sum = 0.0;
			for (int i = 0; i < n; ++i) {
				const auto at = static_cast<size_t>(i);
				next[at] = z[at] > 0.0 && e[at] > 0.0 ? z[at] / e[at] * exp(-ln_gamma[static_cast<size_t>(p)][at]) : 0.0;
				sum += next[at];
			}
			for (int i = 0; i < n; ++i) {
				const auto at = static_cast<size_t>(i);
				next[at] = sum > 0.0 ? next[at] / sum : x[static_cast<size_t>(p)][at];
				if (next[at] > 0.0 && x[static_cast<size_t>(p)][at] > 0.0) {
					change = std::max(change, std::fabs(log(next[at] / x[static_cast<size_t>(p)][at])));
				}
			}
			x[static_cast<size_t>(p)] = next;
		}
		if (change <= 1e-14) {
			break;
		}
	}
	for (int p = 0; p < phases; ++p) {
		nrtl_at(n, tau, g, x[static_cast<size_t>(p)], ln_gamma[static_cast<size_t>(p)]);
	}
	// the liquids that are there: two candidates of one composition are one
	for (int p = 0; p < phases; ++p) {
		for (int r = 0; r < p; ++r) {
			double apart = 0.0;
			for (int i = 0; i < n; ++i) {
				apart = std::max(apart, std::fabs(x[static_cast<size_t>(p)][static_cast<size_t>(i)] - x[static_cast<size_t>(r)][static_cast<size_t>(i)]));
			}
			if (apart < 1e-7 && beta[static_cast<size_t>(r)] > 0.0) {
				beta[static_cast<size_t>(r)] += beta[static_cast<size_t>(p)];
				beta[static_cast<size_t>(p)] = 0.0;
			}
		}
	}
	int there = 0, most = -1;
	double whole = 0.0;
	for (int p = 0; p < phases; ++p) {
		if (beta[static_cast<size_t>(p)] > 0.0) {
			++there;
			whole += beta[static_cast<size_t>(p)];
			if (most < 0 || beta[static_cast<size_t>(p)] > beta[static_cast<size_t>(most)]) {
				most = p;
			}
		}
	}
	if (there < 2) {
		return out;
	}
	out.count = there;
	int at_out = 0;
	for (int p = 0; p < phases; ++p) {
		if (!(beta[static_cast<size_t>(p)] > 0.0)) {
			continue;
		}
		for (int i = 0; i < n; ++i) {
			const auto at = static_cast<size_t>(i);
			out.share[static_cast<size_t>(at_out)][at] = z[at] > 0.0 ? beta[static_cast<size_t>(p)] / whole * x[static_cast<size_t>(p)][at] / z[at] : 0.0;
		}
		++at_out;
	}
	for (int i = 0; i < n; ++i) {
		const auto at = static_cast<size_t>(i);
		out.ln_a[at] = x[static_cast<size_t>(most)][at] > 0.0 ? log(x[static_cast<size_t>(most)][at]) + ln_gamma[static_cast<size_t>(most)][at] : -INFINITE;
	}
	// each species' shares sum to one (what rounding left)
	for (int i = 0; i < n; ++i) {
		double sum = 0.0;
		for (int p = 0; p < there; ++p) {
			sum += out.share[static_cast<size_t>(p)][static_cast<size_t>(i)];
		}
		for (int p = 0; p < there && sum > 0.0; ++p) {
			out.share[static_cast<size_t>(p)][static_cast<size_t>(i)] /= sum;
		}
	}
	return out;
}

// (Stage 132) a pair's G, exp(-alpha tau), kept by its two numbers: every activity of a mixture of liquids asked it again
double pair_weight(double alpha, double tau) {
	struct Kept {
		double alpha = 0.0, tau = 0.0, g = 0.0;
		bool set = false;
	};
	thread_local std::array<Kept, 8> kept{};
	thread_local size_t next = 0;
	for (const Kept &k : kept) {
		if (k.set && k.alpha == alpha && k.tau == tau) {
			return k.g;
		}
	}
	const double g = exp(-alpha * tau);
	kept[next] = Kept{ alpha, tau, g, true };
	next = (next + 1) % kept.size();
	return g;
}

// the table's pairs among a mixture's liquids: tau, G, and which split; false where none is listed among them
bool pairs_of(const SpeciesTable &table, const Mix &mix, Matrix &tau, Matrix &g, std::array<std::array<bool, MAX_LIQUIDS>, MAX_LIQUIDS> &splits, bool &any_splits) {
	const int n = mix.liquid_kinds;
	const std::vector<LiquidPairDef> &pairs = table.solution().liquid_pairs;
	bool any = false;
	any_splits = false;
	for (int i = 0; i < n; ++i) {
		for (int j = 0; j < n; ++j) {
			g[static_cast<size_t>(i)][static_cast<size_t>(j)] = 1.0;
			if (i == j) {
				continue;
			}
			const int32_t a = mix.liquid_species[static_cast<size_t>(i)], b = mix.liquid_species[static_cast<size_t>(j)];
			for (const LiquidPairDef &p : pairs) {
				if (!((p.a == a && p.b == b) || (p.a == b && p.b == a))) {
					continue;
				}
				const double t = p.a == a ? p.tau_ab : p.tau_ba; // tau_ij: i's own, of i among j
				tau[static_cast<size_t>(i)][static_cast<size_t>(j)] = t;
				g[static_cast<size_t>(i)][static_cast<size_t>(j)] = pair_weight(p.alpha, t);
				any = true;
				if (p.splits && mix.liquid_amount[static_cast<size_t>(i)] > 0.0 && mix.liquid_amount[static_cast<size_t>(j)] > 0.0) {
					splits[static_cast<size_t>(i)][static_cast<size_t>(j)] = true;
					any_splits = true;
				}
			}
		}
	}
	return any;
}

void nrtl(const SpeciesTable &table, Mix &mix) {
	const int n = mix.liquid_kinds;
	if (n < 2 || table.solution().liquid_pairs.empty()) {
		return;
	}
	Matrix tau{}, g{};
	std::array<std::array<bool, MAX_LIQUIDS>, MAX_LIQUIDS> splits{};
	bool any_splits = false;
	if (!pairs_of(table, mix, tau, g, splits, any_splits)) {
		return;
	}
	double total = 0.0;
	for (int i = 0; i < n; ++i) {
		total += mix.liquid_amount[static_cast<size_t>(i)];
	}
	if (!(total > 0.0)) {
		return;
	}
	Row x{};
	for (int i = 0; i < n; ++i) {
		x[static_cast<size_t>(i)] = mix.liquid_amount[static_cast<size_t>(i)] / total;
	}
	if (any_splits) { // (Stage 99) two liquids, or more: each species at the hull's activity
		const Flash f = flash(n, tau, g, splits, x);
		if (f.count > 1) {
			for (int i = 0; i < n; ++i) {
				const auto at = static_cast<size_t>(i);
				mix.liquid_ln_gamma[at] = x[at] > 0.0 ? f.ln_a[at] - log(x[at]) : 0.0;
			}
			mix.mixes = true;
			if (mix.strata != nullptr) {
				mix.strata->count = f.count;
				mix.strata->kinds = n;
				mix.strata->species = mix.liquid_species;
				mix.strata->share = f.share;
			}
			return;
		}
	}
	nrtl_at(n, tau, g, x, mix.liquid_ln_gamma);
	mix.mixes = true;
}

// g(x) = 2 (1 - (1 + x) e^-x) / x^2 and h(x) = e^-x - g(x), by their series
// where they cancel (GAME_SPEC §10)
void pitzer_g(double x, double &g, double &h) {
	if (x < 1e-3) {
		g = 1.0 - x * (2.0 / 3.0 - x * (0.25 - x / 15.0));
		h = -x * (1.0 / 3.0 - x * (0.25 - x * 0.1));
		return;
	}
	const double e = exp(-x);
	g = 2.0 * (1.0 - (1.0 + x) * e) / (x * x);
	h = e - g;
}

// (Stage 321, GAME_SPEC §10, Mixed electrolytes) J(x) and x J'(x), the integral of the unsymmetrical mixing of ions of
// one sign: Harvie's Chebyshev fit (Pitzer 1991, Appendix B, Table B-1; PHREEQC's ETHETA_PARAMS), one series below
// x = 1 in z = 4 x^0.2 - 2 and one above in z = (40 x^-0.1 - 22) / 9
constexpr std::array<double, 21> J_BELOW{ 1.925154014814667, -0.060076477753119, -0.029779077456514, -0.007299499690937, 0.000388260636404,
	0.000636874599598, 0.000036583601823, -0.000045036975204, -0.000004537895710, 0.000002937706971, 0.000000396566462, -0.000000202099617,
	-0.000000025267769, 0.000000013522610, 0.000000001229405, -0.000000000821969, -0.000000000050847, 0.000000000046333, 0.000000000001943,
	-0.000000000002563, -0.000000000010991 };
constexpr std::array<double, 21> J_ABOVE{ 0.628023320520852, 0.462762985338493, 0.150044637187895, -0.028796057604906, -0.036552745910311,
	-0.001668087945272, 0.006519840398744, 0.001130378079086, -0.000887171310131, -0.000242107641309, 0.000087294451594, 0.000034682122751,
	-0.000004583768938, -0.000003548684306, -0.000000250453880, 0.000000216991779, 0.000000080779570, 0.000000004558555, -0.000000006944757,
	-0.000000002849257, 0.000000000237816 };

void mixing_j(double x, double &j, double &x_jp) {
	const bool below = x <= 1.0;
	const double power = below ? pow(x, 0.2) : pow(x, -0.1);
	const double z = below ? 4.0 * power - 2.0 : (40.0 * power - 22.0) / 9.0;
	const double x_dz = below ? 0.8 * power : -4.0 * power / 9.0; // x dz/dx
	const std::array<double, 21> &a = below ? J_BELOW : J_ABOVE;
	// Clenshaw's recurrence: b_k = z b_k+1 - b_k+2 + a_k, and its derivative in z, d_k = b_k+1 + z d_k+1 - d_k+2
	double b0 = 0.0, b1 = 0.0, b2 = 0.0, d0 = 0.0, d1 = 0.0, d2 = 0.0;
	for (size_t k = a.size(); k-- > 0;) {
		b2 = b1;
		b1 = b0;
		d2 = d1;
		d1 = d0;
		b0 = z * b1 - b2 + a[k];
		d0 = b1 + z * d1 - d2;
	}
	j = x / 4.0 - 1.0 + 0.5 * (b0 - b2);
	x_jp = x / 4.0 + 0.5 * x_dz * (d0 - d2);
}

// (Stage 387) J's series apart from x / 4 - 1, T(y) = (b_0 - b_2) / 2, and its first five derivatives in y = ln x: the
// series' derivatives in z by Clenshaw's recurrence differentiated (b_k^(m) = m b_k+1^(m-1) + z b_k+1^(m) - b_k+2^(m)),
// and z's in y, w = dz/dy, with dw/dy = k w (k 0.2 below x = 1, -0.1 above), so that d^n T/dy^n = sum_m c_nm k^(n-m)
// T^(m)(z) w^m, c_n+1,m = c_n,m-1 + m c_n,m (Stirling's numbers of the second kind). `below`: which of the two fits
constexpr size_t J_ORDERS = 6;
using JSeries = std::array<double, J_ORDERS>;
JSeries mixing_j_series(double x, bool below) {
	const double power = below ? pow(x, 0.2) : pow(x, -0.1);
	const double z = below ? 4.0 * power - 2.0 : (40.0 * power - 22.0) / 9.0;
	const double w = below ? 0.8 * power : -4.0 * power / 9.0; // x dz/dx
	const double k = below ? 0.2 : -0.1;
	const std::array<double, 21> &a = below ? J_BELOW : J_ABOVE;
	std::array<double, J_ORDERS> b0{}, b1{}, b2{};
	for (size_t i = a.size(); i-- > 0;) {
		b2 = b1;
		b1 = b0;
		b0[0] = z * b1[0] - b2[0] + a[i];
		for (size_t m = 1; m < J_ORDERS; ++m) {
			b0[m] = static_cast<double>(m) * b1[m - 1] + z * b1[m] - b2[m];
		}
	}
	std::array<double, J_ORDERS> f{}; // T's derivatives in z
	for (size_t m = 0; m < J_ORDERS; ++m) {
		f[m] = 0.5 * (b0[m] - b2[m]);
	}
	JSeries out{};
	out[0] = f[0];
	std::array<double, J_ORDERS> c{}; // c_nm k^(n-m), row n
	c[1] = 1.0;
	for (size_t n = 1; n < J_ORDERS; ++n) {
		double sum = 0.0, wm = 1.0;
		for (size_t m = 1; m <= n; ++m) {
			wm *= w;
			sum += c[m] * f[m] * wm;
		}
		out[n] = sum;
		if (n + 1 < J_ORDERS) {
			for (size_t m = n + 1; m >= 1; --m) { // the next row
				c[m] = c[m - 1] + static_cast<double>(m) * k * c[m];
			}
		}
	}
	return out;
}

// (Stage 387) J's series kept in a table in y = ln x, every 1/32 from x = e^-10 to e^6, each node with T and its
// derivatives to the fifth (the fits' own at x = 1 on either side of it: a cell takes the fit it lies in), and read by
// quintic Hermite's interpolation of T, T' and, for the layers, T'' and T''': within 1e-13 of the series, from one log
// a pass for every product instead of a power and a series each (the excess's most of its cost until then)
constexpr double J_Y_LOW = -10.0, J_Y_HIGH = 6.0, J_STEPS_PER_UNIT = 32.0;
constexpr size_t J_NODES = static_cast<size_t>((J_Y_HIGH - J_Y_LOW) * J_STEPS_PER_UNIT) + 1;
constexpr size_t J_NODE_ONE = static_cast<size_t>(-J_Y_LOW * J_STEPS_PER_UNIT); // the node at x = 1
struct JTable {
	std::array<JSeries, J_NODES> node{}; // each node by the fit of the cell on its left (the first's: the cell's right)
	JSeries one_above{}; // the node at x = 1 by the fit above it
	std::array<double, 17> ln{}; // ln n, n to 16: a product's
};
const JTable &j_table() {
	static const JTable table = [] {
		JTable t;
		for (size_t i = 0; i < J_NODES; ++i) {
			const double y = J_Y_LOW + static_cast<double>(i) / J_STEPS_PER_UNIT;
			t.node[i] = mixing_j_series(exp(y), i <= J_NODE_ONE);
		}
		t.one_above = mixing_j_series(1.0, false);
		for (size_t n = 1; n < t.ln.size(); ++n) {
			t.ln[n] = log(static_cast<double>(n));
		}
		return t;
	}();
	return table;
}

// T's derivatives 0..orders-1 at y, by the table (false: y past it)
bool mixing_j_table(double y, size_t orders, JSeries &out) {
	if (!(y >= J_Y_LOW && y < J_Y_HIGH)) {
		return false;
	}
	const JTable &t = j_table();
	const double u = (y - J_Y_LOW) * J_STEPS_PER_UNIT;
	auto i = static_cast<size_t>(u);
	if (i >= J_NODES - 1) {
		i = J_NODES - 2;
	}
	const double s = u - static_cast<double>(i), h = 1.0 / J_STEPS_PER_UNIT;
	const JSeries &lo = i == J_NODE_ONE && s > 0.0 ? t.one_above : t.node[i]; // (x = 1 itself the fit below's, as the series has it)
	const JSeries &hi = t.node[i + 1];
	// quintic Hermite's basis on [0, 1]: values, first and second derivatives at either end
	const double s2 = s * s, s3 = s2 * s, s4 = s3 * s, s5 = s4 * s;
	const double h00 = 1.0 - 10.0 * s3 + 15.0 * s4 - 6.0 * s5, h01 = 10.0 * s3 - 15.0 * s4 + 6.0 * s5;
	const double h10 = s - 6.0 * s3 + 8.0 * s4 - 3.0 * s5, h11 = -4.0 * s3 + 7.0 * s4 - 3.0 * s5;
	const double h20 = 0.5 * (s2 - 3.0 * s3 + 3.0 * s4 - s5), h21 = 0.5 * (s3 - 2.0 * s4 + s5);
	for (size_t n = 0; n < orders; ++n) {
		out[n] = h00 * lo[n] + h01 * hi[n] + h * (h10 * lo[n + 1] + h11 * hi[n + 1]) + h * h * (h20 * lo[n + 2] + h21 * hi[n + 2]);
	}
	return true;
}

// (Stage 387) J, x J', and for the slope and curve layers x^2 J'' and x^3 J''' (excess_pass), at x = e^y: by the table,
// or past it by the series
struct JLayers {
	double j = 0.0, p1 = 0.0, p2 = 0.0, p3 = 0.0; // J, x J', x^2 J'', x^3 J'''
};
JLayers mixing_j_at(double x, double y, bool layered) {
	JSeries d{};
	const size_t orders = layered ? 4 : 2;
	if (!mixing_j_table(y, orders, d)) {
		d = mixing_j_series(x, x <= 1.0);
	}
	JLayers out;
	out.j = x / 4.0 - 1.0 + d[0];
	out.p1 = x / 4.0 + d[1];
	if (layered) { // x^2 J'' = D2 - D1, x^3 J''' = D3 - 3 D2 + 2 D1, D_n J's n-th derivative in y (x / 4's cancel)
		out.p2 = d[2] - d[1];
		out.p3 = d[3] - 3.0 * d[2] + 2.0 * d[1];
	}
	return out;
}

// Pitzer's excess (GAME_SPEC §10): F = G_ex / (w R T) per kg of water, as a
// function of the molalities, and its derivatives ln gamma_j = dF/dm_j. The
// solvent's share follows: w d(wF)/dw = F - sum m_j F_j, per kg.
// (Stage 64) `subset`: only the particles listed (ascending), which hold every one the mixture has, and only the pairs
// listed (in the table's order), which hold every pair of them: the same sums in the same order, less the terms that are
// nought, so the same values bit for bit for the particles listed; another's ln gamma is left as it was
struct Subset {
	const uint8_t *ions = nullptr;
	size_t ion_count = 0;
	const uint16_t *pairs = nullptr;
	size_t pair_count = 0;
};

// (Stage 341, GAME_SPEC §10, The excess with temperature) The excess's three layers, each at 25 °C: its value (0), its
// slope in T (1) and its curve (2). Each term of Pitzer's F is linear in A_phi and the parameters (b and the alphas
// hold), so a layer is F with A_phi and every parameter replaced by its own slope or curve (A_phi's: Archer and Wang's
// table; a parameter's: its A1-A5, PHREEQC's pitzer.dat). E-theta alone is not linear in A_phi: its slope and curve
// by central differences in A_phi.
constexpr size_t LAYERS = 3;
// (Stage 341) the temperature terms' range: their sources' fits (pitzer.dat's to about 6 mol/kg of NaCl, Silvester and
// Pitzer's to each salt's own, mostly under it) hold to an ionic strength of about 6; past it extrapolated, a nitrate's
// m^2 terms took a brine's heat capacity below nought (KNO3 at 20 mol/kg). excess_of makes it a soft edge, put at 10 so
// that it leaves the fits' own range as it is (NaCl at 6 mol/kg: its layers' molality 0.2 % under its own). psi's m^3
// terms at 25 C take the same edge (Stage 343's, folded in: an acid salt's film past it)
constexpr double WARM_MOST_IONIC_STRENGTH = 10.0;

double layer_of(size_t layer, double value, const Warm &w) {
	return layer == 0 ? value : w[layer - 1];
}

// (Stage 341) what of the model a pass takes: every term; psi's alone in the value layer (the others' layers whole); or
// every term but psi's, added to what the layers hold
enum class PassTerms { All, PsiAloneAtValue, AddAllButPsi };

// one pass over the layers [first, last) at molalities `scale` times the mixture's, into mix.ln_gamma (layer 0),
// mix.ln_gamma_slope (1), mix.ln_gamma_curve (2) and the solvent's
void excess_pass(const SolutionDef &model, Mix &mix, const Subset *subset, size_t first, size_t last, double scale, PassTerms terms = PassTerms::All) {
	const size_t n = subset ? subset->ion_count : model.ions.size();
	const auto ion = [&](size_t k) { return subset ? static_cast<size_t>(subset->ions[k]) : k; };
	const std::array<double, LAYERS> a_phi{ model.a_phi, model.a_phi_slope, model.a_phi_curve };
	std::array<double, MAX_PARTICLES> m; // (Stage 64: the table's own particles only are set and read)
	const bool mixes = !model.thetas.empty() || !model.psis.empty();
	if (subset != nullptr && mixes) {
		std::fill(m.begin(), m.begin() + static_cast<std::ptrdiff_t>(model.ions.size()), 0.0); // (Stage 321: a mixing term reads any)
	}
	// (Stage 321) the charges present and the molality of each one's ions, in the order they are met
	struct Charge {
		int32_t z;
		double m;
		std::array<double, LAYERS> d;
	};
	std::array<Charge, MAX_PARTICLES> charges; // (only those met are set and read)
	size_t charge_count = 0;
	const auto charge_of = [&](int32_t z) -> Charge & {
		for (size_t k = 0; k < charge_count; ++k) {
			if (charges[k].z == z) {
				return charges[k];
			}
		}
		charges[charge_count] = Charge{ z, 0.0, {} };
		return charges[charge_count++];
	};
	// (Stage 387) the particles present, in order: only theirs are summed and differentiated (an absent one adds nought
	// to every sum, and no term of a pair, a triple or E-theta reaches it: its ln gamma is its charge's alone, below), the
	// same values bit for bit
	std::array<uint8_t, MAX_PARTICLES> present;
	size_t present_count = 0;
	double ionic = 0.0, z_sum = 0.0;
	for (size_t k = 0; k < n; ++k) {
		const size_t j = ion(k);
		if (mix.particles[j] == 0.0) {
			m[j] = 0.0;
			continue;
		}
		present[present_count++] = static_cast<uint8_t>(j);
		m[j] = mix.particles[j] / mix.solvent * SOLVENT_MOL_PER_UNIT;
		if (scale != 1.0) {
			m[j] *= scale;
		}
		const double z = static_cast<double>(model.ions[j].charge);
		ionic += 0.5 * m[j] * z * z;
		z_sum += m[j] * (z < 0.0 ? -z : z);
		if (m[j] > 0.0) {
			charge_of(model.ions[j].charge).m += m[j];
		}
	}
	if (!(ionic > 0.0)) {
		return; // only neutral particles: ideal
	}
	const double s = std::sqrt(ionic);
	const double lnp = log(1.0 + model.b * s);
	std::array<double, LAYERS> f{}, d_ionic{}, d_z{}; // F, dF/dI, dF/dZ
	std::array<std::array<double, MAX_PARTICLES>, LAYERS> d; // dF/dm_j
	// (Stage 341) the layers every term but psi's is taken in, and those psi's is
	const size_t from = terms == PassTerms::PsiAloneAtValue && first == 0 ? 1 : first;
	const size_t psi_to = terms == PassTerms::AddAllButPsi ? first : last;
	for (size_t L = first; L < last; ++L) {
		if (L >= from) {
			f[L] = -a_phi[L] * 4.0 * ionic / model.b * lnp;
			d_ionic[L] = -a_phi[L] * (4.0 / model.b * lnp + 2.0 * s / (1.0 + model.b * s)); // df/dI
		}
		for (size_t k = 0; k < present_count; ++k) {
			d[L][present[k]] = 0.0;
		}
	}
	// g and h of each exponent once: pairs share them (alpha2 is 12 for most)
	struct Known {
		double alpha = 0.0, g = 0.0, h = 0.0;
	};
	std::array<Known, 4> known{};
	size_t kept = 0;
	const auto of = [&](double alpha, double &g, double &h) {
		for (size_t k = 0; k < kept; ++k) {
			if (known[k].alpha == alpha) {
				g = known[k].g;
				h = known[k].h;
				return;
			}
		}
		pitzer_g(alpha * s, g, h);
		if (kept < known.size()) {
			known[kept++] = Known{ alpha, g, h };
		}
	};
	const size_t pair_count = subset ? subset->pair_count : model.pairs.size();
	for (size_t k = 0; k < pair_count; ++k) {
		const PairDef &p = model.pairs[subset ? static_cast<size_t>(subset->pairs[k]) : k];
		const auto c = static_cast<size_t>(p.cation), a = static_cast<size_t>(p.anion);
		const double mm = m[c] * m[a];
		if (!(mm > 0.0)) {
			continue;
		}
		double g1 = 0.0, h1 = 0.0, g2 = 0.0, h2 = 0.0;
		of(p.alpha1, g1, h1);
		of(p.alpha2, g2, h2);
		const double zc = static_cast<double>(model.ions[c].charge), za = static_cast<double>(-model.ions[a].charge);
		for (size_t L = from; L < last; ++L) {
			const double beta0 = layer_of(L, p.beta0, p.w_beta0), beta1 = layer_of(L, p.beta1, p.w_beta1), beta2 = layer_of(L, p.beta2, p.w_beta2);
			const double b_ca = beta0 + beta1 * g1 + beta2 * g2;
			const double b_ionic = (beta1 * h1 + beta2 * h2) / ionic; // dB/dI
			const double c_ca = layer_of(L, p.c_phi, p.w_c_phi) / (2.0 * std::sqrt(zc * za));
			// m_c m_a (2 B + Z C), Z the sum over every ion of m |z| (Pitzer 1991; until Stage 47 this read 2 m_c m_a (B +
			// Z C), which counts C twice: no pair with a C^phi was gated where it shows, 2:2 salts above 0.5 mol/kg)
			f[L] += mm * (2.0 * b_ca + z_sum * c_ca);
			d[L][c] += m[a] * (2.0 * b_ca + z_sum * c_ca);
			d[L][a] += m[c] * (2.0 * b_ca + z_sum * c_ca);
			d_ionic[L] += 2.0 * mm * b_ionic;
			d_z[L] += mm * c_ca;
		}
	}
	// (Stage 321, GAME_SPEC §10, Mixed electrolytes) two ions of one sign: m_i m_j (2 theta + m_k psi), each pair and
	// each triple once
	for (const ThetaDef &t : model.thetas) {
		const auto a = static_cast<size_t>(t.a), b = static_cast<size_t>(t.b);
		const double mm = m[a] * m[b];
		if (!(mm > 0.0)) {
			continue;
		}
		for (size_t L = from; L < last; ++L) {
			const double theta = layer_of(L, t.theta, t.w);
			f[L] += 2.0 * mm * theta;
			d[L][a] += 2.0 * m[b] * theta;
			d[L][b] += 2.0 * m[a] * theta;
		}
	}
	for (const PsiDef &p : model.psis) {
		const auto a = static_cast<size_t>(p.a), b = static_cast<size_t>(p.b), c = static_cast<size_t>(p.c);
		const double mmm = m[a] * m[b] * m[c];
		if (!(mmm > 0.0)) {
			continue;
		}
		for (size_t L = first; L < psi_to; ++L) {
			const double psi = layer_of(L, p.psi, p.w);
			f[L] += mmm * psi;
			d[L][a] += m[b] * m[c] * psi;
			d[L][b] += m[a] * m[c] * psi;
			d[L][c] += m[a] * m[b] * psi;
		}
	}
	// and, for ions of one sign and unlike charges, E-theta (Pitzer 1991, Appendix B): what Debye and Hückel's
	// screening gives them apart from like charges, 2 m_i m_j E-theta(z_i, z_j, I), summed by charge
	if (model.unsymmetrical) {
		struct Integral {
			int32_t product;
			JLayers j;
		};
		// (Stage 387) at A_phi (x_one): J and x J', and for the slope and curve layers x^2 J'' and x^3 J''' with them, by
		// the table (until then the series a product, and the layers by central differences at A_phi (1 +- 1e-3): two more)
		const bool layered = last > 1;
		std::array<Integral, 16> known_j; // (only those met are set and read; past 16, worked out again)
		size_t known_count = 0;
		const double x_one = 6.0 * a_phi[0] * s;
		const double y_one = x_one > 0.0 ? log(x_one) : -HUGE_VAL; // (one log a pass: a product's y is y_one + ln product)
		const auto at = [&](int32_t product) -> JLayers {
			for (size_t k = 0; k < known_count; ++k) {
				if (known_j[k].product == product) {
					return known_j[k].j;
				}
			}
			const JTable &t = j_table();
			const auto p = static_cast<size_t>(product);
			const double x = x_one * static_cast<double>(product);
			const double y = p < t.ln.size() ? y_one + t.ln[p] : log(x);
			const JLayers j = mixing_j_at(x, y, layered);
			if (known_count < known_j.size()) {
				known_j[known_count++] = Integral{ product, j };
			}
			return j;
		};
		for (size_t a = 0; a < charge_count; ++a) {
			for (size_t b = a + 1; b < charge_count; ++b) {
				const int32_t zi = charges[a].z, zj = charges[b].z;
				if (zi * zj <= 0) {
					continue; // (unlike charges of one sign only)
				}
				const double zz = static_cast<double>(zi * zj), mi = charges[a].m, mj = charges[b].m;
				const JLayers ij = at(zi * zj), ii = at(zi * zi), jj = at(zj * zj);
				const double e0 = zz / (4.0 * ionic) * (ij.j - 0.5 * ii.j - 0.5 * jj.j);
				const double e_ionic0 = zz / (8.0 * ionic * ionic) * (ij.p1 - 0.5 * ii.p1 - 0.5 * jj.p1) - e0 / ionic;
				// (Stage 387) its derivatives in A_phi, x being A_phi's multiple: for E's sum S of J, dS/dA = sum c x J' / A and
				// d2S/dA2 = sum c x^2 J'' / A^2; for E_I's sum of x J', sum c (x J' + x^2 J'') / A and sum c (2 x^2 J'' + x^3 J''') / A^2
				double e_a = 0.0, e_aa = 0.0, ei_a = 0.0, ei_aa = 0.0;
				if (layered && a_phi[0] > 0.0) {
					const double s1 = ij.p1 - 0.5 * ii.p1 - 0.5 * jj.p1, s2 = ij.p2 - 0.5 * ii.p2 - 0.5 * jj.p2, s3 = ij.p3 - 0.5 * ii.p3 - 0.5 * jj.p3;
					const double by = 1.0 / a_phi[0];
					e_a = zz / (4.0 * ionic) * s1 * by;
					e_aa = zz / (4.0 * ionic) * s2 * by * by;
					ei_a = zz / (8.0 * ionic * ionic) * (s1 + s2) * by - e_a / ionic;
					ei_aa = zz / (8.0 * ionic * ionic) * (2.0 * s2 + s3) * by * by - e_aa / ionic;
				}
				for (size_t L = from; L < last; ++L) {
					double e_l = e0, e_ionic_l = e_ionic0;
					if (L > 0) { // dE/dT = E_A A', d2E/dT2 = E_AA A'^2 + E_A A''
						e_l = L == 1 ? e_a * a_phi[1] : e_aa * a_phi[1] * a_phi[1] + e_a * a_phi[2];
						e_ionic_l = L == 1 ? ei_a * a_phi[1] : ei_aa * a_phi[1] * a_phi[1] + ei_a * a_phi[2];
					}
					f[L] += 2.0 * mi * mj * e_l;
					d_ionic[L] += 2.0 * mi * mj * e_ionic_l;
					charges[a].d[L] += 2.0 * mj * e_l;
					charges[b].d[L] += 2.0 * mi * e_l;
				}
			}
		}
	}
	for (size_t L = first; L < last; ++L) {
		std::array<double, MAX_PARTICLES> &out = L == 0 ? mix.ln_gamma : L == 1 ? mix.ln_gamma_slope : mix.ln_gamma_curve;
		const bool adds = terms == PassTerms::AddAllButPsi;
		double weighted = 0.0;
		for (size_t k = 0; k < present_count; ++k) {
			const size_t j = present[k];
			const double z = static_cast<double>(model.ions[j].charge);
			if (m[j] > 0.0) {
				d[L][j] += charge_of(model.ions[j].charge).d[L];
			}
			const double own = d[L][j] + d_ionic[L] * 0.5 * z * z + d_z[L] * (z < 0.0 ? -z : z);
			weighted += m[j] * own;
			out[j] = adds ? out[j] + own : own;
		}
		// (Stage 387) an absent particle's: its charge's alone, each charge's once (as present ones' with nought for d)
		constexpr int32_t KEPT_CHARGE = 4;
		std::array<double, 2 * KEPT_CHARGE + 1> by_charge;
		std::array<bool, 2 * KEPT_CHARGE + 1> known_charge{};
		const auto own_absent = [&](int32_t charge) {
			const double z = static_cast<double>(charge);
			return 0.0 + d_ionic[L] * 0.5 * z * z + d_z[L] * (z < 0.0 ? -z : z);
		};
		for (size_t k = 0; k < n; ++k) {
			const size_t j = ion(k);
			if (mix.particles[j] != 0.0) {
				continue;
			}
			const int32_t charge = model.ions[j].charge;
			double own = 0.0;
			if (charge >= -KEPT_CHARGE && charge <= KEPT_CHARGE) {
				const auto c = static_cast<size_t>(charge + KEPT_CHARGE);
				if (!known_charge[c]) {
					by_charge[c] = own_absent(charge);
					known_charge[c] = true;
				}
				own = by_charge[c];
			} else {
				own = own_absent(charge);
			}
			out[j] = adds ? out[j] + own : own;
		}
		double &solvent = L == 0 ? mix.solvent_excess : L == 1 ? mix.solvent_slope : mix.solvent_curve;
		solvent = (terms == PassTerms::AddAllButPsi ? solvent : 0.0) + (f[L] - weighted) / SOLVENT_MOL_PER_UNIT;
	}
}

// The excess at 25 °C and its layers (Stage 341). Past the temperature terms' range (WARM_MOST_IONIC_STRENGTH) the
// layers are the model's of the mixture with its solvent made up toward the range's edge: n_eff = (n^8 + n_edge^8)^(1/8),
// n_edge the solvent that would put it at the edge. One function of the amounts (each particle's slope its share's
// exact derivative, Gibbs-Duhem held, so the second law holds at every strength), smooth, and within 1e-7 of the
// model's own at I 3 (2e-3 at I 6): its heat bounded as a solution thickens and a film dries. Lambda and Kappa, mol/K
// and mol/K^2: sum_i n_i slope_i and sum_i n_i curve_i, the solvent's with them
void excess_of(const SolutionDef &model, Mix &mix, const Subset *subset) {
	const size_t n = subset ? subset->ion_count : model.ions.size();
	const auto ion = [&](size_t k) { return subset ? static_cast<size_t>(subset->ions[k]) : k; };
	double charged = 0.0; // sum of z^2 / 2 over the particles, quanta
	for (size_t k = 0; k < n; ++k) {
		const size_t j = ion(k);
		const double z = static_cast<double>(model.ions[j].charge);
		charged += 0.5 * mix.particles[j] * z * z;
	}
	// the solvent at the edge, quanta, over the solvent's: r; n_eff / n = (1 + r^8)^(1/8)
	const double r = SOLVENT_MOL_PER_UNIT * charged / WARM_MOST_IONIC_STRENGTH / mix.solvent;
	const auto eighth = [](double x) { return std::sqrt(std::sqrt(std::sqrt(x))); };
	double share = 1.0, edge = 0.0; // n / n_eff, and n_edge / n_eff
	if (r > 1.0) {
		const double q = 1.0 / r, q4 = q * q * q * q;
		const double over = eighth(1.0 + q4 * q4); // n_eff / n_edge
		share = q / over;
		edge = 1.0 / over;
	} else if (r > 0.0) {
		const double r4 = r * r * r * r;
		const double grow = eighth(1.0 + r4 * r4); // n_eff / n
		share = 1.0 / grow;
		edge = r / grow;
	}
	// each layer's derivatives through n_eff: d n_eff / d n = share^7, d n_eff / d p_j = edge^7 (S z_j^2 / 2) / I_edge
	const double share7 = share * share * share * share * share * share * share, edge7 = edge * edge * edge * edge * edge * edge * edge;
	const double by_charge = edge7 * SOLVENT_MOL_PER_UNIT / WARM_MOST_IONIC_STRENGTH;
	if (share != 1.0) {
		// (Stage 341, GAME_SPEC §10) psi's m^3 terms are taken at the edge too, in the value layer: past the fits' range
		// they grew without bound (a film of potassium's sulfate and hydrogen sulfate at I 20 read its K2SO4 a tenth
		// saturated); the rest of the value layer as the model has it
		const bool psi = !model.psis.empty();
		excess_pass(model, mix, subset, psi ? 0 : 1, LAYERS, share, psi ? PassTerms::PsiAloneAtValue : PassTerms::All);
		if (psi) {
			if (edge7 != 0.0) {
				for (size_t k = 0; k < n; ++k) {
					const size_t j = ion(k);
					const double z = static_cast<double>(model.ions[j].charge);
					mix.ln_gamma[j] += mix.solvent_excess * by_charge * 0.5 * z * z;
				}
			}
			mix.solvent_excess *= share7;
			excess_pass(model, mix, subset, 0, 1, 1.0, PassTerms::AddAllButPsi);
		} else {
			excess_pass(model, mix, subset, 0, 1, 1.0);
		}
	} else {
		excess_pass(model, mix, subset, 0, LAYERS, 1.0);
	}
	double lambda = 0.0, kappa = 0.0;
	if (edge7 != 0.0) {
		for (size_t k = 0; k < n; ++k) {
			const size_t j = ion(k);
			const double z = static_cast<double>(model.ions[j].charge);
			mix.ln_gamma_slope[j] += mix.solvent_slope * by_charge * 0.5 * z * z;
			mix.ln_gamma_curve[j] += mix.solvent_curve * by_charge * 0.5 * z * z;
		}
	}
	mix.solvent_slope *= share7;
	mix.solvent_curve *= share7;
	lambda = mix.solvent * mix.solvent_slope;
	kappa = mix.solvent * mix.solvent_curve;
	for (size_t k = 0; k < n; ++k) {
		const size_t j = ion(k);
		lambda += mix.particles[j] * mix.ln_gamma_slope[j];
		kappa += mix.particles[j] * mix.ln_gamma_curve[j];
	}
	mix.lambda = lambda * MOL_PER_QUANTUM;
	mix.kappa = kappa * MOL_PER_QUANTUM;
	mix.layered = true;
}

// (Stage 341) the excess at the mixture's temperature, from its layers: once, after excess_of
void warm(const SolutionDef &model, Mix &mix, const Subset *subset) {
	if (!mix.layered || mix.kelvin == T0 || !(mix.kelvin > 0.0)) {
		return;
	}
	const double u = warm_u(mix.kelvin), v = warm_v(mix.kelvin);
	const size_t n = subset ? subset->ion_count : model.ions.size();
	for (size_t k = 0; k < n; ++k) {
		const size_t j = subset ? static_cast<size_t>(subset->ions[k]) : k;
		mix.ln_gamma[j] += mix.ln_gamma_slope[j] * u + mix.ln_gamma_curve[j] * v;
	}
	mix.solvent_excess += mix.solvent_slope * u + mix.solvent_curve * v;
}

// the particles a dissolved species adds to the cell, per quantum of it
void add_particles(const SpeciesDef &def, double quanta, Mix &mix) {
	for (const IonCount &ion : def.ions) {
		if (ion.count <= 0) {
			break;
		}
		const double q = quanta * static_cast<double>(ion.count);
		mix.particles[static_cast<size_t>(ion.ion)] += q;
		mix.dissolved += q;
	}
}

// (Stage 130, GAME_SPEC §10, Salts in mixed solvents) Born's constant, e^2 N_A / (8 pi eps0 R T) at 25 C, m: an ion of
// charge z and radius r gains z^2 BORN / r (1 / eps - 1 / eps_water) in ln gamma in a solvent of dielectric constant eps
// (at 25 C at every temperature, as A_phi)
constexpr double BORN = 1.602176634e-19 * 1.602176634e-19 * 6.02214076e23 / (8.0 * 3.14159265358979323846 * 8.8541878128e-12 * 8.314462618 * 298.15);

// (Stage 130) the dielectric constant at 20 C of a mixture's liquids that dissolve: a pair's measured table where it is
// water and one other liquid with one (read straight between its points); else their mole-fraction mean (each one's
// own; a liquid with none left out); and its derivative by each of the mixture's liquids' amount, per quantum (`slopes`,
// indexed as its liquids; exact: what each liquid's share of Born's term is)
double mixture_dielectric(const SpeciesTable &table, const Mix &mix, std::array<double, MAX_LIQUIDS> *slopes = nullptr) {
	const SolutionDef &model = table.solution();
	double total = 0.0, weighted = 0.0, water = 0.0, other = 0.0;
	int count = 0, other_k = -1, water_k = -1;
	std::array<double, MAX_LIQUIDS> own{};
	std::array<bool, MAX_LIQUIDS> in{};
	for (int k = 0; k < mix.liquid_kinds; ++k) {
		const SpeciesDef &def = *mix.liquid_def[static_cast<size_t>(k)];
		if (!def.dissolves) {
			continue;
		}
		const double n = mix.liquid_amount[static_cast<size_t>(k)];
		const double e = def.liquid == 0 ? model.water_dielectric : model.liquids[static_cast<size_t>(def.liquid - 1)].dielectric;
		if (!(n > 0.0) || !(e > 0.0)) {
			continue;
		}
		own[static_cast<size_t>(k)] = e;
		in[static_cast<size_t>(k)] = true;
		total += n;
		weighted += n * e;
		++count;
		if (def.liquid == 0) {
			water += n;
			water_k = k;
		} else {
			other += n;
			other_k = k;
		}
	}
	if (slopes != nullptr) {
		slopes->fill(0.0);
	}
	if (!(total > 0.0)) {
		return model.water_dielectric;
	}
	if (count == 2 && water > 0.0 && other_k >= 0) {
		const int32_t o = mix.liquid_species[static_cast<size_t>(other_k)];
		for (const LiquidPairDef &p : model.liquid_pairs) {
			const bool a_other = p.a == o && table.species(SpeciesId{ p.b }).liquid == 0, b_other = p.b == o && table.species(SpeciesId{ p.a }).liquid == 0;
			if ((!a_other && !b_other) || p.dielectric.size() < 2) {
				continue;
			}
			const double x = (a_other ? other : water) / total; // the pair's a's fraction
			const auto &t = p.dielectric;
			size_t i = 1;
			while (i + 1 < t.size() && x > t[i].first) {
				++i;
			}
			const double slope = (t[i].second - t[i - 1].second) / (t[i].first - t[i - 1].first);
			const double e = x <= t.front().first ? t.front().second : x >= t.back().first ? t.back().second : t[i - 1].second + (x - t[i - 1].first) * slope;
			if (slopes != nullptr && x > t.front().first && x < t.back().first) {
				const int a_k = a_other ? other_k : water_k, b_k = a_other ? water_k : other_k;
				(*slopes)[static_cast<size_t>(a_k)] = slope * (1.0 - x) / total; // d x / d n_a = (1 - x) / N
				(*slopes)[static_cast<size_t>(b_k)] = -slope * x / total;
			}
			return e;
		}
	}
	const double e = weighted / total;
	if (slopes != nullptr) {
		for (int k = 0; k < mix.liquid_kinds; ++k) {
			if (in[static_cast<size_t>(k)]) {
				(*slopes)[static_cast<size_t>(k)] = (own[static_cast<size_t>(k)] - e) / total;
			}
		}
	}
	return e;
}

// (Stage 130) whether a mixture's salts are in a solvent of other liquids than water: one that dissolves, of its own
bool mixed_solvent(const SpeciesTable &table, const Mix &mix) {
	if (!(table.solution().water_dielectric > 0.0)) {
		return false;
	}
	for (int k = 0; k < mix.liquid_kinds; ++k) {
		const SpeciesDef &def = *mix.liquid_def[static_cast<size_t>(k)];
		if (def.dissolves && def.liquid != 0 && mix.liquid_amount[static_cast<size_t>(k)] > 0.0) {
			return true;
		}
	}
	return false;
}

// (Stage 130) Born's term in each ion's ln gamma at the mixture's dielectric constant, and each liquid's share of it as
// the mixture's dielectric constant moves with it (Gibbs-Duhem: d(sum n_j B_j) / d n_k, by its derivative)
void born(const SpeciesTable &table, Mix &mix, const Subset *subset, double eps, const std::array<double, MAX_LIQUIDS> &slopes) {
	const SolutionDef &model = table.solution();
	const double ew = model.water_dielectric;
	const size_t n = subset ? subset->ion_count : model.ions.size();
	double charged = 0.0; // the particles' sum of z^2 / r, quanta / m
	for (size_t k = 0; k < n; ++k) {
		const size_t j = subset ? static_cast<size_t>(subset->ions[k]) : k;
		const double z = static_cast<double>(model.ions[j].charge), r = model.ions[j].born_radius;
		if (z == 0.0 || !(r > 0.0)) {
			continue;
		}
		mix.ln_gamma[j] += BORN * z * z / r * (1.0 / eps - 1.0 / ew);
		charged += mix.particles[j] * z * z / r;
	}
	for (int k = 0; k < mix.liquid_kinds; ++k) { // d(1 / eps) / d n_k = -(d eps / d n_k) / eps^2
		mix.liquid_ln_gamma[static_cast<size_t>(k)] -= BORN * charged * slopes[static_cast<size_t>(k)] / (eps * eps);
	}
	mix.mixes = true;
}

// (Stage 383) excess_of of a whole mixture, kept: its three layers are each at 25 °C, a function of the table and the
// mixture's particles and solvent alone (its temperature is warm()'s, after), and one cell's are asked again and again
// in a step (its temperature, its pressure and walls, each rated reaction's affinity, the settling's entropy, the
// checks), each two passes of Pitzer's model in its layers. The same inputs, the same bits: no digest moves by it.
void excess_of_kept(const SpeciesTable &table, Mix &mix) {
	const SolutionDef &model = table.solution();
	const size_t n = model.ions.size();
	uint64_t hash = 1469598103934665603ull ^ table.serial();
	const auto mixin = [&hash](double x) {
		uint64_t bits = 0;
		std::memcpy(&bits, &x, sizeof bits);
		hash = (hash ^ bits) * 1099511628211ull;
		hash ^= hash >> 29;
	};
	mixin(mix.solvent);
	for (size_t k = 0; k < n; ++k) {
		if (mix.particles[k] != 0.0) {
			mixin(static_cast<double>(k));
			mixin(mix.particles[k]);
		}
	}
	struct Slot {
		uint64_t table = 0, hash = 0;
		double solvent = 0.0;
		std::array<double, MAX_PARTICLES> particles, ln_gamma, slope, curve;
		double solvent_excess = 0.0, solvent_slope = 0.0, solvent_curve = 0.0, lambda = 0.0, kappa = 0.0;
		bool set = false;
	};
	static constexpr size_t SLOTS = 16;
	thread_local std::array<Slot, SLOTS> slots{};
	Slot &slot = slots[hash % SLOTS];
	const auto to = static_cast<std::ptrdiff_t>(n);
	if (slot.set && slot.table == table.serial() && slot.hash == hash && slot.solvent == mix.solvent && std::equal(mix.particles.begin(), mix.particles.begin() + to, slot.particles.begin())) {
		std::copy(slot.ln_gamma.begin(), slot.ln_gamma.begin() + to, mix.ln_gamma.begin());
		std::copy(slot.slope.begin(), slot.slope.begin() + to, mix.ln_gamma_slope.begin());
		std::copy(slot.curve.begin(), slot.curve.begin() + to, mix.ln_gamma_curve.begin());
		mix.solvent_excess = slot.solvent_excess;
		mix.solvent_slope = slot.solvent_slope;
		mix.solvent_curve = slot.solvent_curve;
		mix.lambda = slot.lambda;
		mix.kappa = slot.kappa;
		mix.layered = true;
		return;
	}
	excess_of(model, mix, nullptr);
	slot.table = table.serial();
	slot.hash = hash;
	slot.solvent = mix.solvent;
	std::copy(mix.particles.begin(), mix.particles.begin() + to, slot.particles.begin());
	std::copy(mix.ln_gamma.begin(), mix.ln_gamma.begin() + to, slot.ln_gamma.begin());
	std::copy(mix.ln_gamma_slope.begin(), mix.ln_gamma_slope.begin() + to, slot.slope.begin());
	std::copy(mix.ln_gamma_curve.begin(), mix.ln_gamma_curve.begin() + to, slot.curve.begin());
	slot.solvent_excess = mix.solvent_excess;
	slot.solvent_slope = mix.solvent_slope;
	slot.solvent_curve = mix.solvent_curve;
	slot.lambda = mix.lambda;
	slot.kappa = mix.kappa;
	slot.set = true;
}

// (Stage 341) the excess at 25 °C and its layers, once the mixture's amounts are known: what its heat is
void excess_first(const SpeciesTable &table, Mix &mix, const Subset *subset = nullptr) {
	if (mix.solvent > 0.0 && mix.dissolved > 0.0) {
		if (subset == nullptr) {
			excess_of_kept(table, mix); // (Stage 383)
		} else {
			excess_of(table.solution(), mix, subset);
		}
	}
}

// the rest of the excess, at the mixture's temperature (mix.kelvin), once excess_first has run
void complete_at(const SpeciesTable &table, Mix &mix, const Subset *subset = nullptr) {
	// (Stage 130) salts in a solvent of other liquids: Born's term at the mixture's dielectric constant (Debye-Hückel's A
	// held at water's: scaled with the mixture's, its long-range term over-corrects what water's Pitzer pairs hold at a
	// saturated salt's molality, docs/DATA_SOURCES.md)
	const bool mixed = mix.solvent > 0.0 && mix.dissolved > 0.0 && mixed_solvent(table, mix);
	std::array<double, MAX_LIQUIDS> slopes{}; // (Stage 132: its slopes with it, not asked twice)
	const double eps = mixed ? mixture_dielectric(table, mix, &slopes) : 0.0;
	if (mix.layered) {
		warm(table.solution(), mix, subset); // (Stage 341)
	}
	if (mix.liquid_kinds >= 2) {
		nrtl(table, mix); // (Stage 108) liquids that mix otherwise than ideally
	}
	if (mixed) {
		born(table, mix, subset, eps, slopes);
	}
}

// the excess, once the mixture's amounts are known
void complete(const SpeciesTable &table, Mix &mix, const Subset *subset = nullptr) {
	excess_first(table, mix, subset);
	complete_at(table, mix, subset);
}

// The cell's mixtures; with `excess`, the solution's excess too (GAME_SPEC §10)
// (Stage 161: of amounts whole, a cell's, or real, a solve's answer: the same sums in the same order)
// (Stage 341: the excess at a temperature, `kelvin`; NO_EXCESS, none)
constexpr double NO_EXCESS = 0.0;

template <typename Amounts>
Mix mix_from(const SpeciesTable &table, const Amounts &amount, double kelvin) {
	Mix mix(table.solution().ions.size());
	mix.kelvin = kelvin > 0.0 ? kelvin : T0;
	for (size_t s = held_from(amount, 0); s < amount.size(); s = held_from(amount, s + 1)) {
		if (amount[s] <= 0) {
			continue;
		}
		const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
		const auto quanta = static_cast<double>(amount[s]);
		if (def.wall) {
			continue;
		}
		if (def.phase == Phase::Gas) {
			mix.gas += quanta;
		} else if (def.phase == Phase::Liquid) {
			mix.liquid += quanta;
			if (def.dissolves) {
				mix.solvent += quanta * def.solvent_weight; // (Stage 130: per kg of the liquids; water's weight 1)
			}
			mix.add_liquid(def, static_cast<int32_t>(s), quanta); // (Stage 108)
		} else if (def.phase == Phase::Aqueous) {
			add_particles(def, quanta, mix);
		}
	}
	if (kelvin > 0.0) {
		complete(table, mix);
	}
	return mix;
}

Mix mix_of(const SpeciesTable &table, const CellState &cell, double kelvin) {
	return mix_from(table, cell.amount, kelvin);
}

template <typename Amounts>
ExcessHeat excess_heat_from(const SpeciesTable &table, const Amounts &amount) {
	ExcessHeat out;
	Mix mix = mix_from(table, amount, NO_EXCESS);
	if (!(mix.solvent > 0.0) || !(mix.dissolved > 0.0)) {
		return out;
	}
	excess_of_kept(table, mix); // (Stage 383)
	out.enthalpy = -GAS_CONSTANT * T0 * T0 * mix.lambda;
	out.capacity = -2.0 * GAS_CONSTANT * T0 * mix.lambda - GAS_CONSTANT * T0 * T0 * mix.kappa;
	return out;
}

// (Stage 341, GAME_SPEC §10) a species' partial molar excess enthalpy, J/mol, at T, in a mixture whose layers excess_of
// has made: -R T^2 d ln gamma / dT of a slope l and a curve c, l (-R T0^2 - 2 R T0 (T - T0)) + c (-R T0^2 (T - T0)),
// over its particles, or its share of the solvent's
double partial_excess_enthalpy(const SolutionDef &model, const SpeciesDef &def, const Mix &mix, double kelvin) {
	if (!mix.layered) {
		return 0.0;
	}
	const double by_slope = -GAS_CONSTANT * T0 * T0 - 2.0 * GAS_CONSTANT * T0 * (kelvin - T0), by_curve = -GAS_CONSTANT * T0 * T0 * (kelvin - T0);
	double h = 0.0;
	if (def.phase == Phase::Aqueous) {
		for (const IonCount &ion : def.ions) {
			if (ion.count <= 0) {
				break;
			}
			const auto k = static_cast<size_t>(ion.ion);
			if (k < model.ions.size()) {
				h += static_cast<double>(ion.count) * (mix.ln_gamma_slope[k] * by_slope + mix.ln_gamma_curve[k] * by_curve);
			}
		}
	} else if (def.phase == Phase::Liquid && def.dissolves && mix.solvent > 0.0) {
		h = def.solvent_weight * (mix.solvent_slope * by_slope + mix.solvent_curve * by_curve);
	}
	return h;
}

ExcessHeat excess_heat(const SpeciesTable &table, const SparseCounts &amount) {
	return excess_heat_from(table, amount);
}

ExcessHeat excess_heat(const SpeciesTable &table, std::span<const SpeciesAmount> amounts) {
	bool aqueous = false, liquid = false;
	for (const SpeciesAmount &a : amounts) {
		const SpeciesDef &def = table.species(a.species);
		aqueous = aqueous || (def.phase == Phase::Aqueous && a.amount.quanta > 0);
		liquid = liquid || (def.phase == Phase::Liquid && def.dissolves && a.amount.quanta > 0);
	}
	if (!aqueous || !liquid) {
		return ExcessHeat{};
	}
	SparseCounts amount(static_cast<size_t>(table.species_count()));
	for (const SpeciesAmount &a : amounts) {
		amount[static_cast<size_t>(a.species.index)] += a.amount.quanta;
	}
	return excess_heat_from(table, amount);
}

// (Stage 427, GAME_SPEC §10, Volumes that mix) The volume of mixing, at 25 C: what a mixture takes beyond the sum of its
// liquids' own volumes and its solutes' at infinite dilution. Two parts, each the derivative of an excess Gibbs energy by
// pressure:
//   its liquids', Redlich and Kister's V^E = n x_a x_b sum_k A_k (x_a - x_b)^k for each pair the table lists, x over the
//   mixture's liquids (solutes not counted, as NRTL's);
//   its electrolyte's, Pitzer's: per kg of solvent, A_V (I / b) ln(1 + b sqrt I) + R T0 sum_c sum_a m_c m_a (2 B^V + Z C^V),
//   B^V = beta0V + beta1V g(alpha1 sqrt I) + beta2V g(alpha2 sqrt I): F's own form (excess_pass) with A_phi and every
//   parameter its pressure derivative (A_V = -4 R T dA_phi/dP), the mixing terms' (theta, psi, E-theta) none.
// Each species' partial molar volume of mixing is its derivative by the species' amount; they sum to the whole over the
// amounts (Euler: each part is of degree one in them). Past an ionic strength of VOLUME_MOST_IONIC_STRENGTH the
// electrolyte's is the mixture's with its solvent made up smoothly toward that edge, excess_of's n_eff: the fits run to
// each salt's saturation (CaCl2's I about 22), a film past it extrapolated no further
constexpr double VOLUME_MOST_IONIC_STRENGTH = 30.0;

struct MixingVolume {
	bool any = false;
	std::array<double, MAX_LIQUIDS> by{}; // each liquid group's share, m^3 (the solutes' in water's, 0)
	std::array<double, MAX_PARTICLES> particle{}; // each particle's partial molar volume of mixing, m^3/mol (the table's own)
	std::array<double, MAX_LIQUIDS> liquid{}; // each of the mixture's liquids', in mix.liquid_species' order, m^3/mol
};

bool has_mixing_volume(const SolutionDef &model) {
	return model.a_v != 0.0 || !model.volume_pairs.empty() || !model.liquid_volumes.empty();
}

// `electrolyte` false: the liquids' part alone (a cell's liquids without what is dissolved in them)
MixingVolume mixing_volume(const SpeciesTable &table, const Mix &mix, bool electrolyte) {
	MixingVolume out;
	const SolutionDef &model = table.solution();
	const size_t n = model.ions.size();
	double solvent_partial = 0.0; // m^3 per mol of the solvent's units (a dissolving liquid's mol times its solvent_weight)
	if (electrolyte && (model.a_v != 0.0 || !model.volume_pairs.empty()) && mix.solvent > 0.0 && mix.dissolved > 0.0) {
		double charged = 0.0; // sum of z^2 / 2 over the particles, quanta
		for (size_t j = 0; j < n; ++j) {
			const double z = static_cast<double>(model.ions[j].charge);
			charged += 0.5 * mix.particles[j] * z * z;
		}
		if (charged > 0.0) {
			// the solvent made up toward the edge (excess_of's): share n / n_eff, edge n_edge / n_eff
			const double r = SOLVENT_MOL_PER_UNIT * charged / VOLUME_MOST_IONIC_STRENGTH / mix.solvent;
			const auto eighth = [](double x) { return std::sqrt(std::sqrt(std::sqrt(x))); };
			double share = 1.0, edge = 0.0;
			if (r > 1.0) {
				const double q = 1.0 / r, q4 = q * q * q * q;
				const double over = eighth(1.0 + q4 * q4);
				share = q / over;
				edge = 1.0 / over;
			} else {
				const double r4 = r * r * r * r;
				const double grow = eighth(1.0 + r4 * r4);
				share = 1.0 / grow;
				edge = r / grow;
			}
			std::array<double, MAX_PARTICLES> m{}, d{};
			double ionic = 0.0, z_sum = 0.0;
			for (size_t j = 0; j < n; ++j) {
				if (mix.particles[j] == 0.0) {
					continue;
				}
				m[j] = mix.particles[j] / mix.solvent * SOLVENT_MOL_PER_UNIT * share;
				const double z = static_cast<double>(model.ions[j].charge);
				ionic += 0.5 * m[j] * z * z;
				z_sum += m[j] * (z < 0.0 ? -z : z);
			}
			const double s = std::sqrt(ionic), lnp = log(1.0 + model.b * s), rt = GAS_CONSTANT * T0;
			double f = model.a_v * ionic / model.b * lnp; // m^3 per kg of solvent
			double d_ionic = model.a_v * (lnp / model.b + 0.5 * s / (1.0 + model.b * s)), d_z = 0.0;
			for (const VolumePairDef &p : model.volume_pairs) {
				const auto c = static_cast<size_t>(p.cation), a = static_cast<size_t>(p.anion);
				const double mm = m[c] * m[a];
				if (!(mm > 0.0)) {
					continue;
				}
				double g1 = 0.0, h1 = 0.0, g2 = 0.0, h2 = 0.0;
				pitzer_g(p.alpha1 * s, g1, h1);
				pitzer_g(p.alpha2 * s, g2, h2);
				const double b_ca = p.beta0 + p.beta1 * g1 + p.beta2 * g2, b_ionic = (p.beta1 * h1 + p.beta2 * h2) / ionic;
				const double t = rt * (2.0 * b_ca + z_sum * p.c);
				f += mm * t;
				d[c] += m[a] * t;
				d[a] += m[c] * t;
				d_ionic += rt * 2.0 * mm * b_ionic;
				d_z += rt * mm * p.c;
			}
			double weighted = 0.0;
			for (size_t j = 0; j < n; ++j) {
				const double z = static_cast<double>(model.ions[j].charge);
				out.particle[j] = d[j] + d_ionic * 0.5 * z * z + d_z * (z < 0.0 ? -z : z);
				weighted += m[j] * out.particle[j];
			}
			// through n_eff: d n_eff / d p_j = edge^7 S (z_j^2 / 2) / I_edge, d n_eff / d n = share^7, the solvent's share per
			// kg (f - sum m F_j) at each
			const double share7 = share * share * share * share * share * share * share, edge7 = edge * edge * edge * edge * edge * edge * edge;
			const double per_kg = f - weighted;
			if (edge7 != 0.0) {
				for (size_t j = 0; j < n; ++j) {
					const double z = static_cast<double>(model.ions[j].charge);
					out.particle[j] += per_kg * edge7 / VOLUME_MOST_IONIC_STRENGTH * 0.5 * z * z;
				}
			}
			solvent_partial = per_kg * share7 / SOLVENT_MOL_PER_UNIT;
			for (size_t j = 0; j < n; ++j) {
				out.by[0] += mix.particles[j] * MOL_PER_QUANTUM * out.particle[j];
			}
			out.any = true;
		}
	}
	const int kinds = mix.liquid_kinds;
	if (!model.liquid_volumes.empty() && kinds >= 2) {
		double total = 0.0;
		for (int k = 0; k < kinds; ++k) {
			total += mix.liquid_amount[static_cast<size_t>(k)];
		}
		for (const LiquidVolumeDef &v : model.liquid_volumes) {
			int ia = -1, ib = -1;
			for (int k = 0; k < kinds; ++k) {
				ia = mix.liquid_species[static_cast<size_t>(k)] == v.a ? k : ia;
				ib = mix.liquid_species[static_cast<size_t>(k)] == v.b ? k : ib;
			}
			if (ia < 0 || ib < 0 || !(total > 0.0)) {
				continue;
			}
			const double xa = mix.liquid_amount[static_cast<size_t>(ia)] / total, xb = mix.liquid_amount[static_cast<size_t>(ib)] / total, dx = xa - xb;
			double poly = 0.0, slope = 0.0; // sum A_k dx^k and its derivative in dx
			for (size_t k = v.coefficients.size(); k-- > 0;) {
				slope = slope * dx + poly;
				poly = poly * dx + v.coefficients[k];
			}
			// V^E / n = xa xb P(dx): its derivative by each liquid's amount
			const double q = xa * xb, own = -q * poly - q * slope * dx;
			for (int k = 0; k < kinds; ++k) {
				out.liquid[static_cast<size_t>(k)] += own;
			}
			out.liquid[static_cast<size_t>(ia)] += xb * poly + q * slope;
			out.liquid[static_cast<size_t>(ib)] += xa * poly - q * slope;
			out.any = true;
		}
	}
	if (solvent_partial != 0.0) {
		for (int k = 0; k < kinds; ++k) {
			const SpeciesDef &def = *mix.liquid_def[static_cast<size_t>(k)];
			if (def.dissolves) {
				out.liquid[static_cast<size_t>(k)] += solvent_partial * def.solvent_weight;
			}
		}
	}
	if (out.any) {
		for (int k = 0; k < kinds; ++k) {
			const SpeciesDef &def = *mix.liquid_def[static_cast<size_t>(k)];
			out.by[static_cast<size_t>(def.liquid)] += mix.liquid_amount[static_cast<size_t>(k)] * MOL_PER_QUANTUM * out.liquid[static_cast<size_t>(k)];
		}
	}
	return out;
}

template <typename Amounts>
void add_mixing_from(const SpeciesTable &table, const Amounts &amount, bool electrolyte, Expanding &x) {
	if (!has_mixing_volume(table.solution())) {
		return;
	}
	const MixingVolume v = mixing_volume(table, mix_from(table, amount, NO_EXCESS), electrolyte);
	if (v.any) {
		for (size_t k = 0; k < x.by.size(); ++k) {
			x.by[k] += v.by[k];
		}
	}
}

// a cell's (or a mixture's) volume of mixing into its liquids' groups (volumes_of, groups_of)
void add_mixing(const SpeciesTable &table, const SparseCounts &amount, bool electrolyte, Expanding &x) {
	add_mixing_from(table, amount, electrolyte, x);
}

// a share's, as one mixture (what crosses: a share of one cell has its cell's state, so its volume is its cell's share)
void add_mixing(const SpeciesTable &table, std::span<const SpeciesAmount> amounts, bool electrolyte, Expanding &x) {
	if (!has_mixing_volume(table.solution())) {
		return;
	}
	int liquids = 0;
	bool aqueous = false;
	for (const SpeciesAmount &a : amounts) {
		const SpeciesDef &def = table.species(a.species);
		liquids += def.phase == Phase::Liquid && a.amount.quanta > 0 ? 1 : 0;
		aqueous = aqueous || (def.phase == Phase::Aqueous && a.amount.quanta > 0);
	}
	if (liquids < 2 && !(aqueous && liquids > 0)) {
		return;
	}
	SparseCounts amount(static_cast<size_t>(table.species_count()));
	for (const SpeciesAmount &a : amounts) {
		amount[static_cast<size_t>(a.species.index)] += a.amount.quanta;
	}
	add_mixing_from(table, amount, electrolyte, x);
}

// a species' partial molar volume of mixing in a mixture, m^3/mol at 25 C: a liquid's, or the sum over a solute's particles
double mixing_partial(const SpeciesDef &def, int32_t species, const Mix &mix, const MixingVolume &v) {
	if (!v.any) {
		return 0.0;
	}
	if (def.phase == Phase::Liquid) {
		for (int k = 0; k < mix.liquid_kinds; ++k) {
			if (mix.liquid_species[static_cast<size_t>(k)] == species) {
				return v.liquid[static_cast<size_t>(k)];
			}
		}
		return 0.0;
	}
	double sum = 0.0;
	if (def.phase == Phase::Aqueous) {
		for (const IonCount &ion : def.ions) {
			if (ion.count <= 0) {
				break;
			}
			sum += static_cast<double>(ion.count) * v.particle[static_cast<size_t>(ion.ion)];
		}
	}
	return sum;
}

} // namespace

Energy enthalpy_carried(const SpeciesTable &table, const CellState &giver, std::span<const SpeciesAmount> amounts, double temperature) {
	double joule = 0.0;
	for (const SpeciesAmount &a : amounts) {
		const SpeciesDef &def = table.species(a.species);
		joule += static_cast<double>(a.amount.quanta) * MOL_PER_QUANTUM * (def.hf + def.cp * (temperature - T0));
	}
	Mix mix = mix_from(table, giver.amount, NO_EXCESS);
	if (mix.solvent > 0.0 && mix.dissolved > 0.0) {
		excess_of_kept(table, mix); // (Stage 383)
		for (const SpeciesAmount &a : amounts) {
			joule += static_cast<double>(a.amount.quanta) * MOL_PER_QUANTUM * partial_excess_enthalpy(table.solution(), table.species(a.species), mix, temperature);
		}
	}
	bool ok = false;
	return energy_from_joule(joule, ok);
}

void unsymmetrical_mixing(double x, double &j, double &x_derivative) {
	mixing_j(x, j, x_derivative);
}

std::array<double, 4> unsymmetrical_mixing_layers(double x, bool kept) {
	const JLayers l = kept ? mixing_j_at(x, x > 0.0 ? log(x) : -HUGE_VAL, true) : mixing_j_at(x, -HUGE_VAL, true);
	return { l.j, l.p1, l.p2, l.p3 };
}

Liquids liquids_of(const SpeciesTable &table, const CellState &cell) {
	Liquids out;
	const Mix mix = mix_of(table, cell, NO_EXCESS);
	out.kinds = mix.liquid_kinds;
	out.species = mix.liquid_species;
	const int n = mix.liquid_kinds;
	if (n == 0 || !(mix.liquid > 0.0)) {
		return out;
	}
	out.count = 1;
	for (int k = 0; k < n; ++k) {
		out.share[0][static_cast<size_t>(k)] = 1.0;
	}
	Matrix tau{}, g{};
	std::array<std::array<bool, MAX_LIQUIDS>, MAX_LIQUIDS> splits{};
	bool any_splits = false;
	if (n < 2 || !pairs_of(table, mix, tau, g, splits, any_splits) || !any_splits) {
		return out;
	}
	double total = 0.0;
	for (int i = 0; i < n; ++i) {
		total += mix.liquid_amount[static_cast<size_t>(i)];
	}
	Row x{};
	for (int i = 0; i < n; ++i) {
		x[static_cast<size_t>(i)] = mix.liquid_amount[static_cast<size_t>(i)] / total;
	}
	const Flash f = flash(n, tau, g, splits, x);
	if (f.count > 1) {
		out.count = f.count;
		out.share = f.share;
	}
	return out;
}

namespace {

enum class Presence { Present, Absent, Undefined };

// The logarithm of a species' activity (GAME_SPEC §4.6), given how much of it
// there is and the cell's mixtures.
//   gas:    y_i P / P°, y_i its fraction of the cell's gas. Absent when there is none.
//   liquid: ln a = ln x_i - phi (dissolved) / (liquid), x_i its fraction of
//           the cell's liquids, phi the osmotic coefficient: the solvent's
//           share of the solution's Gibbs energy, consistent with the
//           solutes' (Gibbs-Duhem), so the entropy is a state function. Where
//           the cell has no liquid at all, one would form pure, at activity 1.
//           Absent from a liquid that is there, its activity is 0: liquids mix.
//   solute: the sum over its particles of nu_j ln(m_j gamma_j), m_j the
//           particle's molality (mol per 55.51 mol of the cell's liquid: per
//           kg of water). Absent when one of its particles is; undefined
//           without a solvent.
//   solid:  1.
Presence log_activity(const SpeciesDef &def, double quanta, const Mix &mix, double &ln) {
	ln = 0.0;
	switch (def.phase) {
		case Phase::Gas:
			if (!(quanta > 0.0) || !(mix.gas > 0.0)) {
				return Presence::Absent;
			}
			ln = log(quanta / mix.gas * mix.pressure_ratio);
			return Presence::Present;
		case Phase::Liquid:
			if (!(mix.liquid > 0.0)) {
				ln = mix.dissolved > 0.0 ? -INFINITE : 0.0;
				return Presence::Present;
			}
			if (!(quanta > 0.0)) {
				return Presence::Absent; // it would mix into the liquid that is there
			}
			// (Stage 99) the solvent's share of the solution's excess is the dissolving liquids' alone
			// (Stage 130) its share of the solutes' dilution and the excess by its weight in the solvent (water's 1)
			ln = def.dissolves && mix.solvent > 0.0
					? (quanta < mix.liquid ? log(quanta / mix.liquid) : 0.0) - def.solvent_weight * (mix.dissolved / mix.solvent) + def.solvent_weight * mix.solvent_excess
					: quanta < mix.liquid ? log(quanta / mix.liquid) : 0.0;
			if (mix.mixes) { // (Stage 108) its NRTL ln gamma among the liquids
				for (int k = 0; k < mix.liquid_kinds; ++k) {
					if (mix.liquid_def[static_cast<size_t>(k)] == &def) {
						ln += mix.liquid_ln_gamma[static_cast<size_t>(k)];
						break;
					}
				}
			}
			return Presence::Present;
		case Phase::Aqueous:
			if (!(mix.solvent > 0.0)) { // (Stage 99: no liquid that dissolves it)
				return Presence::Undefined;
			}
			for (const IonCount &ion : def.ions) {
				if (ion.count <= 0) {
					break;
				}
				const auto j = static_cast<size_t>(ion.ion);
				if (!(mix.particles[j] > 0.0)) {
					return Presence::Absent;
				}
				ln += static_cast<double>(ion.count) * (log(mix.particles[j] / mix.solvent * SOLVENT_MOL_PER_UNIT) + mix.ln_gamma[j]);
			}
			return Presence::Present;
		case Phase::Solid:
			return Presence::Present;
	}
	return Presence::Present;
}

} // namespace

// (Stage 152, GAME_SPEC §8) The activities of a composition in real amounts: the mixture as mix_of makes a cell's,
// its excess as complete() gives it, each species' ln activity as log_activity reads it. What the solve of a cell's
// equilibrium reads, so that it and the step's affinities are of one model.
namespace detail {

Totals activities(const SpeciesTable &table, std::span<const double> quanta, double pressure_ratio, double kelvin, std::span<double> ln_activity, std::span<Presence> presence) {
	Mix mix(table.solution().ions.size());
	mix.kelvin = kelvin;
	for (size_t s = 0; s < quanta.size(); ++s) {
		const double q = quanta[s];
		if (!(q > 0.0)) {
			continue;
		}
		const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (def.wall) {
			continue;
		}
		if (def.phase == Phase::Gas) {
			mix.gas += q;
		} else if (def.phase == Phase::Liquid) {
			mix.liquid += q;
			if (def.dissolves) {
				mix.solvent += q * def.solvent_weight;
			}
			mix.add_liquid(def, static_cast<int32_t>(s), q);
		} else if (def.phase == Phase::Aqueous) {
			add_particles(def, q, mix);
		}
	}
	mix.pressure_ratio = pressure_ratio;
	complete(table, mix);
	for (size_t s = 0; s < quanta.size(); ++s) {
		const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (def.wall) {
			continue;
		}
		double ln = 0.0;
		const chem::Presence p = log_activity(def, quanta[s] > 0.0 ? quanta[s] : 0.0, mix, ln);
		ln_activity[s] = ln;
		presence[s] = p == chem::Presence::Present ? Presence::Present : p == chem::Presence::Absent ? Presence::Absent : Presence::Undefined;
	}
	return Totals{ mix.gas, mix.liquid, mix.solvent, mix.dissolved };
}

Totals activities(const SpeciesTable &table, std::span<const double> quanta, double pressure_ratio, double kelvin, std::span<double> ln_activity, std::span<Presence> presence,
		std::span<const size_t> held, std::span<const size_t> wanted) {
	Mix mix(table.solution().ions.size());
	mix.kelvin = kelvin;
	for (const size_t s : held) {
		const double q = quanta[s];
		if (!(q > 0.0)) {
			continue;
		}
		const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (def.wall) {
			continue;
		}
		if (def.phase == Phase::Gas) {
			mix.gas += q;
		} else if (def.phase == Phase::Liquid) {
			mix.liquid += q;
			if (def.dissolves) {
				mix.solvent += q * def.solvent_weight;
			}
			mix.add_liquid(def, static_cast<int32_t>(s), q);
		} else if (def.phase == Phase::Aqueous) {
			add_particles(def, q, mix);
		}
	}
	mix.pressure_ratio = pressure_ratio;
	complete(table, mix);
	for (const size_t s : wanted) {
		const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (def.wall) {
			continue;
		}
		double ln = 0.0;
		const chem::Presence p = log_activity(def, quanta[s] > 0.0 ? quanta[s] : 0.0, mix, ln);
		ln_activity[s] = ln;
		presence[s] = p == chem::Presence::Present ? Presence::Present : p == chem::Presence::Absent ? Presence::Absent : Presence::Undefined;
	}
	return Totals{ mix.gas, mix.liquid, mix.solvent, mix.dissolved };
}

Totals activities(const SpeciesTable &table, std::span<const double> quanta, double pressure_ratio, Heat &heat, std::span<double> ln_activity, std::span<Presence> presence,
		std::span<double> excess_enthalpy, std::span<const size_t> held, std::span<const size_t> wanted, Liquids *strata) {
	Mix mix(table.solution().ions.size());
	if (strata != nullptr) {
		strata->count = 1;
		mix.strata = strata;
	}
	for (const size_t s : held) {
		const double q = quanta[s];
		if (!(q > 0.0)) {
			continue;
		}
		const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (def.wall) {
			continue;
		}
		if (def.phase == Phase::Gas) {
			mix.gas += q;
		} else if (def.phase == Phase::Liquid) {
			mix.liquid += q;
			if (def.dissolves) {
				mix.solvent += q * def.solvent_weight;
			}
			mix.add_liquid(def, static_cast<int32_t>(s), q);
		} else if (def.phase == Phase::Aqueous) {
			add_particles(def, q, mix);
		}
	}
	mix.pressure_ratio = pressure_ratio;
	excess_first(table, mix);
	const double l = -GAS_CONSTANT * T0 * T0 * mix.lambda, j = -2.0 * GAS_CONSTANT * T0 * mix.lambda - GAS_CONSTANT * T0 * T0 * mix.kappa;
	heat.total_capacity = heat.capacity + j;
	heat.kelvin = heat.total_capacity > 0.0 ? T0 + (heat.energy - heat.formation - l) / heat.total_capacity : 0.0;
	heat.defined = heat.total_capacity > 0.0 && heat.kelvin > 0.0;
	if (!heat.defined) {
		return Totals{ mix.gas, mix.liquid, mix.solvent, mix.dissolved };
	}
	mix.kelvin = heat.kelvin;
	complete_at(table, mix);
	const SolutionDef &model = table.solution();
	for (const size_t s : wanted) {
		const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (def.wall) {
			continue;
		}
		double ln = 0.0;
		const chem::Presence p = log_activity(def, quanta[s] > 0.0 ? quanta[s] : 0.0, mix, ln);
		ln_activity[s] = ln;
		presence[s] = p == chem::Presence::Present ? Presence::Present : p == chem::Presence::Absent ? Presence::Absent : Presence::Undefined;
		excess_enthalpy[s] = partial_excess_enthalpy(model, def, mix, heat.kelvin);
	}
	return Totals{ mix.gas, mix.liquid, mix.solvent, mix.dissolved };
}

} // namespace detail

Fill fill_of(const SpeciesTable &table, const CellState &cell, double temperature, const CellMeta *meta) {
	Fill out;
	const Volumes volumes = volumes_of(table, cell);
	if (!volumes.defined) {
		return out;
	}
	out.condensed = volumes.fixed + grown(table, volumes.expanding, temperature).liquid; // (Stage 108: each liquid by its own)
	if (is_sealed(meta)) {
		// (Stage 88) at its own pressure: its liquids squeezed by it, its gas in the room they leave; with no pressure
		// (nothing in it gives, and no room), as at the room's: its gas's room is then nought or less
		const Sealed model{ 0.0, 0.0, gas_mol(table, cell), meta->volume, volumes.fixed, volumes.expanding, meta->room };
		double pressure = 0.0, free = 0.0;
		if (model.pressure_at(table, temperature, pressure, free)) {
			out.gas = free;
			out.condensed = meta->volume - free;
		} else {
			out.gas = meta->volume - out.condensed;
		}
	} else if (is_pressed(meta)) {
		// (Stage 88) a sealed vessel's layer, at its vessel's pressure: its liquids squeezed by it, its gas's volume there
		double pressure = meta->room + meta->over;
		layer_pressure(table, Pressed{ 0.0, 0.0, gas_mol(table, cell), volumes.fixed, volumes.expanding, 0.0 }, Cushion(*meta), temperature, pressure);
		// (Stage 99) each liquid squeezed by its own compressibility; one liquid's as Stage 88 wrote it
		int kinds = 0, only = 0;
		for (size_t g = 0; g < volumes.expanding.by.size(); ++g) {
			if (volumes.expanding.by[g] != 0.0) {
				++kinds;
				only = static_cast<int>(g);
			}
		}
		if (kinds <= 1) {
			const double k = volumes.expanding.total() != 0.0 ? compressibility(table, static_cast<int32_t>(only), temperature) : 0.0;
			out.condensed -= (out.condensed - volumes.fixed) * k * (pressure - meta->room);
		} else {
			double squeezed = 0.0;
			for (size_t g = 0; g < volumes.expanding.by.size(); ++g) {
				if (volumes.expanding.by[g] != 0.0) {
					squeezed += volumes.expanding.by[g] * expansion(table, static_cast<int32_t>(g), temperature) * compressibility(table, static_cast<int32_t>(g), temperature);
				}
			}
			out.condensed -= squeezed * (pressure - meta->room);
		}
		out.gas = gas_mol(table, cell) * GAS_CONSTANT * temperature / pressure;
	} else {
		out.gas = gas_mol(table, cell) * GAS_CONSTANT * temperature / (meta != nullptr ? meta->room : P_ATMOSPHERE); // (Stage 101: at its room's)
	}
	out.defined = true;
	return out;
}

namespace {

// the rational form and its first two derivatives at t C
void rational(const std::array<double, 6> &numerator, double b, double t, double &value, double &slope, double &curve) {
	double n = 0.0, dn = 0.0, ddn = 0.0;
	for (size_t k = numerator.size(); k-- > 0;) {
		ddn = ddn * t + 2.0 * dn;
		dn = dn * t + n;
		n = n * t + numerator[k];
	}
	const double d = 1.0 + b * t;
	value = n / d;
	slope = (dn - value * b) / d;
	curve = (ddn - 2.0 * slope * b) / d;
}

} // namespace

namespace {

// a density in Kell's form at T (Stage 67; Stage 108: any liquid's), and its derivatives
double kell_density(const std::array<double, 6> &numerator, double b, double low, double high, double temperature, double *slope, double *curve) {
	double rho = 0.0, d = 0.0, dd = 0.0;
	if (numerator[0] != 0.0 || b != 0.0) {
		const double t = temperature - 273.15;
		const double end = t < low ? low : t > high ? high : t;
		rational(numerator, b, end, rho, d, dd);
		if (end != t) { // beyond its range: its value and slope at the end
			rho += d * (t - end);
			dd = 0.0;
		}
	}
	if (slope != nullptr) {
		*slope = d;
	}
	if (curve != nullptr) {
		*curve = dd;
	}
	return rho;
}

// (Stage 108) liquid g of the table: 0 water's, else the solution model's liquids[g - 1]; null where it has none
const LiquidDef *liquid_def(const SpeciesTable &table, int32_t liquid) {
	const std::vector<LiquidDef> &all = table.solution().liquids;
	return liquid > 0 && static_cast<size_t>(liquid) <= all.size() ? &all[static_cast<size_t>(liquid - 1)] : nullptr;
}

} // namespace

double solvent_density(const SpeciesTable &table, double temperature, double *slope, double *curve) {
	const SolutionDef &s = table.solution();
	return kell_density(s.density, s.density_b, s.density_low, s.density_high, temperature, slope, curve);
}

double liquid_density_at(const SpeciesTable &table, int32_t liquid, double temperature, double *slope, double *curve) {
	if (const LiquidDef *l = liquid_def(table, liquid)) {
		return kell_density(l->density, l->density_b, l->density_low, l->density_high, temperature, slope, curve);
	}
	return solvent_density(table, temperature, slope, curve);
}

namespace {

// a compressibility in Kell's form at T (Stage 88; Stage 99: any liquid's), and its derivatives
double kell_compressibility(const std::array<double, 6> &numerator, double b, double low, double high, double temperature, double *slope, double *curve) {
	double k = 0.0, d = 0.0, dd = 0.0;
	if (numerator[0] != 0.0) {
		const double t = temperature - 273.15;
		const double end = t < low ? low : t > high ? high : t;
		rational(numerator, b, end, k, d, dd);
		if (end != t) { // beyond its range: its value and slope at the end, never under a tenth of the end's
			const double least = 0.1 * k;
			k += d * (t - end);
			dd = 0.0;
			if (k < least) {
				k = least;
				d = 0.0;
			}
		}
	}
	if (slope != nullptr) {
		*slope = d;
	}
	if (curve != nullptr) {
		*curve = dd;
	}
	return k;
}

} // namespace

double compressibility(const SpeciesTable &table, double temperature, double *slope, double *curve) {
	const SolutionDef &s = table.solution();
	return kell_compressibility(s.compressibility, s.compressibility_b, s.compressibility_low, s.compressibility_high, temperature, slope, curve);
}

double compressibility(const SpeciesTable &table, int32_t liquid, double temperature, double *slope, double *curve) {
	const LiquidDef *l = liquid_def(table, liquid);
	if (l != nullptr && l->compressibility[0] != 0.0) {
		return kell_compressibility(l->compressibility, l->compressibility_b, l->compressibility_low, l->compressibility_high, temperature, slope, curve);
	}
	return compressibility(table, temperature, slope, curve);
}

double expansion(const SpeciesTable &table, double temperature, double *slope, double *curve) {
	return expansion(table, 0, temperature, slope, curve);
}

double expansion(const SpeciesTable &table, int32_t liquid, double temperature, double *slope, double *curve) {
	double d = 0.0, dd = 0.0;
	const double rho = liquid_density_at(table, liquid, temperature, &d, &dd), at25 = liquid_density_at(table, liquid, T0);
	const bool known = rho > 0.0 && at25 > 0.0;
	if (slope != nullptr) {
		*slope = known ? -at25 * d / (rho * rho) : 0.0;
	}
	if (curve != nullptr) {
		*curve = known ? -at25 * (dd * rho - 2.0 * d * d) / (rho * rho * rho) : 0.0;
	}
	return known ? at25 / rho : 1.0;
}

double molar_volume_at(const SpeciesTable &table, const SpeciesDef &def, double temperature) {
	return def.phase == Phase::Liquid || def.phase == Phase::Aqueous ? def.molar_volume * expansion(table, def.phase == Phase::Liquid ? def.liquid : 0, temperature) : def.molar_volume;
}

bool energy_at(const SpeciesTable &table, const CellState &cell, const CellMeta *meta, double temperature, double &joule) {
	bool ok = false;
	joule = enthalpy_at(table, cell, temperature, ok);
	if (ok && is_pressed(meta)) {
		// (Stage 88) its energy E = U + P_atm V: its enthalpy at its pressure less that pressure's times its volume there
		const Volumes volumes = volumes_of(table, cell);
		const MatterSums sums = matter_sums(table, cell);
		Pressed model{ sums.formation, sums.capacity, gas_mol(table, cell), volumes.fixed, volumes.expanding, meta->over, meta->room };
		const Cushion c(*meta);
		double pressure = c.p0;
		if (!volumes.defined || !layer_pressure(table, model, c, temperature, pressure)) {
			return false;
		}
		Pressed::State at;
		model.over = pressure - meta->room;
		model.at(table, temperature, at);
		joule = at.enthalpy - model.over * at.volume + (c.none() ? 0.0 : c.work(pressure)); // (and the work it did growing there)
		return true;
	}
	if (!ok || !is_sealed(meta)) {
		return ok;
	}
	const Volumes volumes = volumes_of(table, cell);
	const MatterSums sums = matter_sums(table, cell); // (Stage 341: the excess's with them)
	const Sealed model{ sums.formation, sums.capacity, gas_mol(table, cell), meta->volume, volumes.fixed, volumes.expanding, meta->room };
	Sealed::State at;
	if (!volumes.defined || !model.at(table, temperature, at)) {
		return false;
	}
	joule = at.energy;
	return true;
}

double gas_excess(const SpeciesTable &table, const CellMeta &meta, const CellState &cell, bool &defined) {
	defined = false;
	const Thermal thermal = thermal_state(table, cell, &meta);
	if (!thermal.defined || !(thermal.temperature > 0.0)) {
		return 0.0;
	}
	if (thermal.sealed) {
		defined = true;
		return 0.0; // full by definition: its pressure follows
	}
	CellMeta open; // (Stage 101: as an open cell, at its room's)
	open.room = meta.room;
	const Fill fill = fill_of(table, cell, thermal.temperature, &open);
	if (!fill.defined) {
		return 0.0;
	}
	defined = true;
	return fill.gas + fill.condensed - meta.volume;
}

double particle_diameter(const SpeciesTable &table, const CellState &cell, SpeciesId species) {
	const auto s = static_cast<size_t>(species.index);
	if (s >= cell.particles.size() || cell.particles[s] <= 0 || cell.amount[s] <= 0) {
		return 0.0;
	}
	const double each = static_cast<double>(cell.amount[s]) * MOL_PER_QUANTUM * table.species(species).molar_volume / static_cast<double>(cell.particles[s]);
	return cbrt(each * 6.0 / 3.14159265358979323846);
}

namespace {

double viscosity_at(const std::vector<ViscosityPoint> &points, double temperature) {
	if (points.empty()) {
		return 0.0;
	}
	if (!(temperature > points.front().kelvin)) {
		return points.front().pascal_seconds;
	}
	for (size_t i = 1; i < points.size(); ++i) {
		if (temperature <= points[i].kelvin) {
			const ViscosityPoint &a = points[i - 1], &b = points[i];
			const double along = (temperature - a.kelvin) / (b.kelvin - a.kelvin);
			return a.pascal_seconds * exp(along * log(b.pascal_seconds / a.pascal_seconds));
		}
	}
	return points.back().pascal_seconds;
}

} // namespace

double solvent_viscosity(const SpeciesTable &table, double temperature) {
	return viscosity_at(table.solution().viscosity, temperature);
}

double liquid_viscosity(const SpeciesTable &table, int32_t liquid, double temperature) {
	const LiquidDef *l = liquid_def(table, liquid);
	return l != nullptr ? viscosity_at(l->viscosity, temperature) : solvent_viscosity(table, temperature);
}

double gas_viscosity(const SpeciesTable &table, double temperature) {
	return viscosity_at(table.solution().gas_viscosity, temperature);
}

namespace {

SolventPoint rows_at(const std::vector<SolventPoint> &rows, double temperature);

} // namespace

SolventPoint solvent_at(const SpeciesTable &table, double temperature) {
	return rows_at(table.solution().solvent, temperature);
}

SolventPoint liquid_at(const SpeciesTable &table, int32_t liquid, double temperature) {
	const LiquidDef *l = liquid_def(table, liquid);
	return l != nullptr ? rows_at(l->solvent, temperature) : solvent_at(table, temperature);
}

namespace {

// (Stage 108) each liquid group's share of a cell's liquid: its moles, and its volume at 25 C (m^3), solutes in water's
struct Groups {
	std::array<double, MAX_LIQUIDS> mol{}, volume{};
	int count = 0, only = -1; // how many groups hold any liquid, and the one where it is one
};

Groups groups_of(const SpeciesTable &table, const CellState &cell, bool solutes) {
	Groups g;
	int liquids = 0;
	bool aqueous = false;
	for (size_t s = cell.amount.first(); s < cell.amount.size(); s = cell.amount.after(s)) {
		if (cell.amount[s] <= 0) {
			continue;
		}
		const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (def.wall || (def.phase != Phase::Liquid && !(solutes && def.phase == Phase::Aqueous))) {
			continue;
		}
		const int32_t k = def.phase == Phase::Liquid ? def.liquid : 0;
		const double n = static_cast<double>(cell.amount[s]) * MOL_PER_QUANTUM;
		g.mol[static_cast<size_t>(k)] += def.phase == Phase::Liquid ? n : 0.0;
		g.volume[static_cast<size_t>(k)] += n * def.molar_volume;
		liquids += def.phase == Phase::Liquid ? 1 : 0;
		aqueous = aqueous || def.phase == Phase::Aqueous;
	}
	for (int k = 0; k < MAX_LIQUIDS; ++k) {
		if (g.mol[static_cast<size_t>(k)] > 0.0) {
			++g.count;
			g.only = k;
		}
	}
	if (liquids >= 2 || (aqueous && liquids > 0)) { // (Stage 427) and its volume of mixing: without its solutes, its liquids' alone
		Expanding mixing;
		add_mixing(table, cell.amount, solutes, mixing);
		for (int k = 0; k < MAX_LIQUIDS; ++k) {
			g.volume[static_cast<size_t>(k)] += mixing.by[static_cast<size_t>(k)];
		}
	}
	return g;
}

} // namespace

namespace {

double viscosity_of(const SpeciesTable &table, const Groups &g, double temperature) {
	if (g.count <= 1) {
		return g.count == 1 ? liquid_viscosity(table, g.only, temperature) : 0.0;
	}
	double total = 0.0, ln = 0.0;
	for (int k = 0; k < MAX_LIQUIDS; ++k) {
		total += g.mol[static_cast<size_t>(k)];
	}
	for (int k = 0; k < MAX_LIQUIDS; ++k) {
		if (g.mol[static_cast<size_t>(k)] > 0.0) {
			ln += g.mol[static_cast<size_t>(k)] / total * log(liquid_viscosity(table, k, temperature));
		}
	}
	return exp(ln);
}

} // namespace

double liquid_tension(const SpeciesTable &table, int32_t liquid, double temperature) {
	const LiquidDef *l = liquid_def(table, liquid);
	if (l == nullptr || !(l->tension_tc > 0.0)) {
		return surface_tension(temperature); // water's (IAPWS), and a liquid's with none of its own
	}
	const double tau = 1.0 - temperature / l->tension_tc;
	if (!(tau > 0.0)) {
		return 0.0;
	}
	double sigma = 0.0;
	for (size_t i = 0; i < l->tension_a.size(); ++i) {
		if (l->tension_a[i] != 0.0) {
			sigma += l->tension_a[i] * exp(l->tension_n[i] * log(tau));
		}
	}
	return sigma;
}

double cell_liquid_tension(const SpeciesTable &table, const CellState &cell, double temperature) {
	const Groups g = groups_of(table, cell, false);
	if (g.count <= 1) {
		return g.count == 1 ? liquid_tension(table, g.only, temperature) : 0.0;
	}
	double total = 0.0, sigma = 0.0;
	for (int k = 0; k < MAX_LIQUIDS; ++k) {
		total += g.mol[static_cast<size_t>(k)] > 0.0 ? g.volume[static_cast<size_t>(k)] : 0.0;
	}
	for (int k = 0; k < MAX_LIQUIDS; ++k) {
		if (g.mol[static_cast<size_t>(k)] > 0.0 && total > 0.0) {
			sigma += g.volume[static_cast<size_t>(k)] / total * liquid_tension(table, k, temperature);
		}
	}
	return sigma;
}

double liquid_wetting(const SpeciesTable &table, int32_t liquid, double temperature) {
	if (!table.solution().capillarity) {
		return 0.0; // (Stage 370, V3) no pull at its end
	}
	const LiquidDef *l = liquid_def(table, liquid);
	return liquid_tension(table, liquid, temperature) * (l != nullptr ? l->contact_cos : 1.0);
}

double cell_liquid_wetting(const SpeciesTable &table, const CellState &cell, double temperature) {
	const Groups g = groups_of(table, cell, false);
	if (g.count <= 1) {
		return g.count == 1 ? liquid_wetting(table, g.only, temperature) : 0.0;
	}
	double total = 0.0, pull = 0.0;
	for (int k = 0; k < MAX_LIQUIDS; ++k) {
		total += g.mol[static_cast<size_t>(k)] > 0.0 ? g.volume[static_cast<size_t>(k)] : 0.0;
	}
	for (int k = 0; k < MAX_LIQUIDS; ++k) {
		if (g.mol[static_cast<size_t>(k)] > 0.0 && total > 0.0) {
			pull += g.volume[static_cast<size_t>(k)] / total * liquid_wetting(table, k, temperature);
		}
	}
	return pull;
}

double cell_liquid_viscosity(const SpeciesTable &table, const CellState &cell, double temperature) {
	return viscosity_of(table, groups_of(table, cell, false), temperature);
}

double liquid_viscosity_of(const SpeciesTable &table, std::span<const SpeciesAmount> amounts, double temperature) {
	Groups g;
	for (const SpeciesAmount &a : amounts) {
		const SpeciesDef &def = table.species(a.species);
		if (a.amount.quanta > 0 && def.phase == Phase::Liquid && !def.wall) {
			g.mol[static_cast<size_t>(def.liquid)] += static_cast<double>(a.amount.quanta) * MOL_PER_QUANTUM;
		}
	}
	for (int k = 0; k < MAX_LIQUIDS; ++k) {
		if (g.mol[static_cast<size_t>(k)] > 0.0) {
			++g.count;
			g.only = k;
		}
	}
	return viscosity_of(table, g, temperature);
}

SolventPoint cell_liquid_at(const SpeciesTable &table, const CellState &cell, double temperature) {
	const Groups g = groups_of(table, cell, false);
	if (g.count <= 1) {
		return liquid_at(table, g.count == 1 ? g.only : 0, temperature);
	}
	double total = 0.0;
	for (int k = 0; k < MAX_LIQUIDS; ++k) {
		total += g.volume[static_cast<size_t>(k)];
	}
	SolventPoint out{ temperature };
	for (int k = 0; k < MAX_LIQUIDS; ++k) {
		const double w = total > 0.0 ? g.volume[static_cast<size_t>(k)] / total : 0.0;
		if (w > 0.0) {
			const SolventPoint p = liquid_at(table, k, temperature);
			out.rho += w * p.rho;
			out.cp += w * p.cp;
			out.k += w * p.k;
			out.alpha += w * p.alpha;
			out.nu += w * p.nu;
			out.pr += w * p.pr;
			out.beta += w * p.beta;
		}
	}
	return out;
}

double cell_liquid_volume(const SpeciesTable &table, const CellState &cell, double temperature, bool solutes) {
	const Groups g = groups_of(table, cell, solutes);
	double volume = 0.0;
	for (int k = 0; k < MAX_LIQUIDS; ++k) {
		const double v = g.volume[static_cast<size_t>(k)];
		volume += v != 0.0 ? v * expansion(table, k, temperature) : 0.0;
	}
	return volume;
}

double volume_of_mixing(const SpeciesTable &table, const CellState &cell, double temperature, bool solutes) {
	if (!has_mixing_volume(table.solution()) || (!solutes && table.solution().liquid_volumes.empty())) {
		return 0.0;
	}
	const MixingVolume v = mixing_volume(table, mix_of(table, cell, NO_EXCESS), solutes);
	double volume = 0.0;
	for (size_t k = 0; k < v.by.size() && v.any; ++k) {
		volume += v.by[k] != 0.0 ? v.by[k] * expansion(table, static_cast<int32_t>(k), temperature) : 0.0;
	}
	return volume;
}

double partial_molar_volume(const SpeciesTable &table, const CellState &cell, SpeciesId species, double temperature) {
	const SpeciesDef &def = table.species(species);
	if (def.wall || def.phase == Phase::Gas) {
		return 0.0;
	}
	if (def.phase == Phase::Solid) {
		return def.molar_volume;
	}
	double mixing = 0.0;
	if (has_mixing_volume(table.solution())) {
		const Mix mix = mix_of(table, cell, NO_EXCESS);
		mixing = mixing_partial(def, species.index, mix, mixing_volume(table, mix, true));
	}
	return (def.molar_volume + mixing) * expansion(table, def.phase == Phase::Liquid ? def.liquid : 0, temperature);
}

namespace {

SolventPoint rows_at(const std::vector<SolventPoint> &rows, double temperature) {
	if (rows.empty()) {
		return SolventPoint{};
	}
	if (!(temperature > rows.front().kelvin)) {
		return rows.front();
	}
	if (!(temperature < rows.back().kelvin)) {
		return rows.back();
	}
	size_t i = 1;
	while (rows[i].kelvin < temperature) {
		++i;
	}
	const SolventPoint &a = rows[i - 1], &b = rows[i];
	const double f = (temperature - a.kelvin) / (b.kelvin - a.kelvin);
	const auto mix = [f](double x, double y) { return x + (y - x) * f; };
	return SolventPoint{ temperature, mix(a.rho, b.rho), mix(a.cp, b.cp), mix(a.k, b.k), mix(a.alpha, b.alpha), mix(a.nu, b.nu), mix(a.pr, b.pr), mix(a.beta, b.beta) };
}

} // namespace

bool liquid_density(const SpeciesTable &table, const CellState &cell, double temperature, double &density) {
	double grams = 0.0, volume = 0.0, liquid = 0.0; // g, m^3 at 25 C, quanta of liquid
	for (size_t s = cell.amount.first(); s < cell.amount.size(); s = cell.amount.after(s)) {
		const SpeciesId id{ static_cast<int32_t>(s) };
		const SpeciesDef &def = table.species(id);
		if (cell.amount[s] <= 0 || def.wall || (def.phase != Phase::Liquid && def.phase != Phase::Aqueous)) {
			continue;
		}
		const double mol = static_cast<double>(cell.amount[s]) * MOL_PER_QUANTUM;
		grams += mol * static_cast<double>(table.molar_mass_ug(id)) * 1e-6;
		volume += mol * def.molar_volume;
		liquid += def.phase == Phase::Liquid ? static_cast<double>(cell.amount[s]) : 0.0;
	}
	if (!(liquid > 0.0) || !(volume > 0.0)) {
		return false;
	}
	density = grams * 1e-3 / cell_liquid_volume(table, cell, temperature, true); // (Stage 108: each liquid grown by its own)
	return true;
}

double gas_diffusion(const SpeciesTable &table, SpeciesId species, double temperature) {
	const SpeciesDef &def = table.species(species);
	if (def.phase != Phase::Gas || !(def.air_diffusion > 0.0) || !(temperature > 0.0)) {
		return 0.0;
	}
	// (Stage 129) NIST TN 2279's form: its reciprocal temperature's term, none but where a gas has one
	const double inverse = def.air_inverse_t > 0.0 ? chem::exp(-def.air_inverse_t * (1.0 / temperature - 1.0 / 298.15)) : 1.0;
	return def.air_diffusion * chem::pow(temperature / 298.15, def.air_exponent) * inverse;
}

double deposit_share(const SpeciesTable &table, SpeciesId vapour, double temperature) {
	const double d = gas_diffusion(table, vapour, temperature);
	return d > 0.0 ? chem::pow(d / DEPOSIT_DIFFUSION, 2.0 / 3.0) : 0.0;
}

double liquid_density(const SpeciesTable &table, const CellState &cell) {
	double kg = 0.0, m3 = 0.0;
	for (size_t s = cell.amount.first(); s < cell.amount.size(); s = cell.amount.after(s)) {
		const SpeciesId id{ static_cast<int32_t>(s) };
		const SpeciesDef &def = table.species(id);
		if (cell.amount[s] > 0 && !def.wall && (def.phase == Phase::Liquid || def.phase == Phase::Aqueous)) {
			const double mol = static_cast<double>(cell.amount[s]) * MOL_PER_QUANTUM;
			kg += mol * static_cast<double>(table.molar_mass_ug(id)) * 1e-9;
			m3 += mol * def.molar_volume;
		}
	}
	Expanding mixing; // (Stage 427)
	add_mixing(table, cell.amount, true, mixing);
	m3 += mixing.total();
	return m3 > 0.0 ? kg / m3 : 0.0;
}

double dissipation_per_kg(const SpeciesTable &table, const CellState &cell, double watts) {
	if (!(watts > 0.0)) {
		return 0.0;
	}
	double kg = 0.0;
	for (size_t s = cell.amount.first(); s < cell.amount.size(); s = cell.amount.after(s)) {
		const SpeciesId id{ static_cast<int32_t>(s) };
		const SpeciesDef &def = table.species(id);
		if (cell.amount[s] > 0 && !def.wall && (def.phase == Phase::Liquid || def.phase == Phase::Aqueous)) {
			kg += static_cast<double>(cell.amount[s]) * MOL_PER_QUANTUM * static_cast<double>(table.molar_mass_ug(id)) * 1e-9;
		}
	}
	return kg > 0.0 ? watts / kg : 0.0;
}

double diffusion(const SpeciesTable &table, SpeciesId species, double temperature) {
	const SpeciesDef &def = table.species(species);
	if (def.phase != Phase::Aqueous || !(temperature > 0.0)) {
		return 0.0;
	}
	double count = 0.0, resistance = 0.0;
	for (const IonCount &ion : def.ions) {
		if (ion.count <= 0) {
			break;
		}
		const double d = ion_diffusion(table, static_cast<size_t>(ion.ion), temperature);
		if (!(d > 0.0)) {
			return 0.0;
		}
		count += ion.count;
		resistance += ion.count / d;
	}
	if (!(count > 0.0)) {
		return 0.0;
	}
	return count / resistance;
}

double ion_diffusion(const SpeciesTable &table, size_t ion, double temperature) {
	const IonDef &def = table.solution().ions[ion];
	if (!(def.diffusion > 0.0) || !(temperature > 0.0)) {
		return 0.0;
	}
	// Stokes and Einstein, D as T / viscosity from its value at 25 C; Stage 65: Walden's rule with the ion's own
	// exponent, T / viscosity^p (1: Stokes and Einstein)
	const double at = solvent_viscosity(table, temperature), at25 = solvent_viscosity(table, 298.15);
	if (!(at > 0.0 && at25 > 0.0)) {
		return def.diffusion;
	}
	const double ratio = at25 / at;
	return def.diffusion * temperature / 298.15 * (def.walden == 1.0 ? ratio : exp(def.walden * log(ratio)));
}

bool dry_solute(const SpeciesTable &table, const CellState &cell) {
	const Mix mix = mix_of(table, cell, NO_EXCESS);
	return mix.dissolved > 0.0 && !(mix.solvent > 0.0);
}

int64_t feasible_extent(const CellState &cell, std::span<const Term> terms, bool forward) {
	int64_t most = INT64_MAX;
	for (const Term &t : terms) {
		const int64_t per = forward ? -t.nu : t.nu; // > 0 for the species this direction consumes
		if (per > 0) {
			const int64_t can = cell.amount[static_cast<size_t>(t.species.index)] / per;
			most = can < most ? can : most;
		}
	}
	return most;
}

namespace {

// a sealed cell's pressure over the standard's, at temperature T (its gas of `gas` quanta): its model's (Stage 88: its
// liquids giving to it); INFINITE where it has none
double sealed_ratio(const SpeciesTable &table, const CellState &cell, const CellMeta &meta, double temperature, double gas) {
	const Volumes volumes = volumes_of(table, cell);
	if (!volumes.defined) {
		return INFINITE;
	}
	const Sealed model{ 0.0, 0.0, gas * MOL_PER_QUANTUM, meta.volume, volumes.fixed, volumes.expanding, meta.room };
	double pressure = 0.0, free = 0.0;
	if (!model.pressure_at(table, temperature, pressure, free) || (gas > 0.0 && !(free > 0.0))) {
		return INFINITE;
	}
	return pressure / P_STANDARD;
}

// a sealed cell's pressure off the room's, Pa (0 open, or with no pressure): what its condensed species' potentials
// rise by (Stages 67 and 88)
double over_room(const CellMeta *meta, double ratio, bool head = true) { // (Stage 428: `head`, an open layer's with it)
	return (is_sealed(meta) || is_pressed(meta)) && ratio < INFINITE ? ratio * P_STANDARD - meta->room : head ? head_of(meta) : 0.0; // (Stage 428: an open layer's, its head)
}

} // namespace

// what a pressure `over` the room's adds to a condensed species' chemical potential, J/mol (Stage 88): a liquid's or a
// solute's v_i(T) (p - k p^2 / 2), a solid's v_i p; a gas's and a wall's nothing
// (Stage 427) `mixing`: its partial molar volume of mixing in its cell, m^3/mol at 25 C, grown as its own volume is
double potential_over(const SpeciesTable &table, const SpeciesDef &def, double temperature, double over, double mixing) {
	if (over == 0.0 || def.phase == Phase::Gas || def.wall) {
		return 0.0;
	}
	if (def.phase == Phase::Solid) {
		return def.molar_volume * over;
	}
	const int32_t group = def.phase == Phase::Liquid ? def.liquid : 0;
	const double v = mixing == 0.0 ? molar_volume_at(table, def, temperature) : (def.molar_volume + mixing) * expansion(table, group, temperature);
	return v * (over - 0.5 * compressibility(table, group, temperature) * over * over);
}

std::vector<double> mixing_partials(const SpeciesTable &table, const CellState &cell, std::span<const size_t> of) {
	std::vector<double> out(cell.amount.size(), 0.0);
	if (!has_mixing_volume(table.solution())) {
		return out;
	}
	const Mix mix = mix_from(table, cell.amount, NO_EXCESS); // (the probe's: held over the extent)
	const MixingVolume v = mixing_volume(table, mix, true);
	for (const size_t s : of) {
		const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
		out[s] = def.phase == Phase::Gas || def.wall ? 0.0 : mixing_partial(def, static_cast<int32_t>(s), mix, v);
	}
	return out;
}

void drift_terms(const SpeciesTable &table, const CellState &cell, double temperature, double volume, DriftTerms &out, std::initializer_list<const CellState *> with) {
	const size_t n = cell.amount.size();
	out.ln_gamma.assign(n, 0.0);
	out.partial.assign(n, 0.0);
	const bool mixes = has_mixing_volume(table.solution());
	const Mix volumes = mixes ? mix_from(table, cell.amount, NO_EXCESS) : Mix(size_t{ 0 });
	const MixingVolume v = mixes ? mixing_volume(table, volumes, true) : MixingVolume{};
	const Mix mix = mix_of(table, cell, temperature);
	const auto from = [&](size_t s) {
		size_t next = cell.amount.from(s);
		for (const CellState *other : with) {
			next = other != nullptr ? std::min(next, other->amount.from(s)) : next;
		}
		return next;
	};
	for (size_t s = from(0); s < n; s = from(s + 1)) {
		const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (def.wall || def.phase == Phase::Gas) {
			continue;
		}
		if (def.phase == Phase::Solid) {
			out.partial[s] = def.molar_volume;
			continue;
		}
		const double mixing = mixes ? mixing_partial(def, static_cast<int32_t>(s), volumes, v) : 0.0;
		out.partial[s] = (def.molar_volume + mixing) * expansion(table, def.phase == Phase::Liquid ? def.liquid : 0, temperature);
		if (def.phase != Phase::Aqueous || cell.amount[s] <= 0 || !(volume > 0.0)) {
			continue;
		}
		double ln = 0.0;
		if (log_activity(def, static_cast<double>(cell.amount[s]), mix, ln) == Presence::Present) {
			out.ln_gamma[s] = ln - log(static_cast<double>(cell.amount[s]) * MOL_PER_QUANTUM / volume);
		}
	}
}

std::vector<double> rest_exponents(const SpeciesTable &table, const CellState &cell, double temperature, double volume, double field) {
	const size_t n = cell.amount.size();
	std::vector<double> sigma(n, 0.0);
	double rho = 0.0;
	if (!(temperature > 0.0) || !(field > 0.0) || !liquid_density(table, cell, temperature, rho) || !(rho > 0.0)) {
		return sigma;
	}
	DriftTerms terms;
	drift_terms(table, cell, temperature, volume, terms);
	const double scale = field / (GAS_CONSTANT * temperature);
	double zc = 0.0, zzc = 0.0;
	for (size_t s = cell.amount.first(); s < n; s = cell.amount.after(s)) {
		const SpeciesId id{ static_cast<int32_t>(s) };
		const SpeciesDef &d = table.species(id);
		if (cell.amount[s] <= 0 || d.wall || (d.phase != Phase::Aqueous && d.phase != Phase::Liquid)) {
			continue;
		}
		sigma[s] = (static_cast<double>(table.molar_mass_ug(id)) * 1e-9 - terms.partial[s] * rho) * scale;
		if (d.phase == Phase::Aqueous && d.charge != 0) {
			const double q = static_cast<double>(cell.amount[s]);
			zc += d.charge * q * sigma[s];
			zzc += static_cast<double>(d.charge * d.charge) * q;
		}
	}
	const double held = zzc > 0.0 ? zc / zzc : 0.0;
	for (size_t s = cell.amount.first(); s < n && held != 0.0; s = cell.amount.after(s)) {
		const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (cell.amount[s] > 0 && d.phase == Phase::Aqueous && d.charge != 0) {
			sigma[s] -= d.charge * held;
		}
	}
	return sigma;
}

double mason_weaver(double sigma, double d, double h, double age, double z) {
	if (!(h > 0.0)) {
		return 1.0;
	}
	z = z < 0.0 ? 0.0 : (z > h ? h : z);
	const double a = sigma * h;
	if (!(std::fabs(a) < 600.0)) {
		return 1.0; // (no such field: a layer splits far sooner)
	}
	// the rest: a e^(-sigma z) / (1 - e^(-a)), by its series near a nought
	double rest = 1.0;
	if (std::fabs(a) < 1e-6) {
		rest = 1.0 + sigma * (0.5 * h - z);
	} else {
		rest = a * exp(-sigma * z) / (1.0 - exp(-a));
	}
	if (!(age > 0.0) || !(d > 0.0)) {
		return 1.0; // uniform as it was mixed (with no diffusion, it stays so)
	}
	constexpr double PI = 3.14159265358979323846;
	const double b = 0.5 * sigma, decay = exp(-b * z), grow = exp(b * h);
	double sum = 0.0;
	for (int n = 1; n <= 4096; ++n) {
		const double k = n * PI / h, kk = k * k + b * b;
		const double fade = d * kk * age;
		if (fade > 745.0) {
			break; // (every later mode fainter still)
		}
		const double amplitude = 4.0 * b * k * ((n % 2 == 0 ? grow : -grow) - 1.0) / (h * kk * kk);
		sum += amplitude * exp(-fade) * (k * cos(k * z) - b * sin(k * z));
	}
	return rest + decay * sum;
}

double saturation_fraction(const SpeciesTable &table, std::span<const Term> terms, double temperature, double pressure, const CellMeta *meta) {
	if (!(temperature > 0.0) || !(pressure > 0.0)) {
		return 0.0;
	}
	const double ln_t = log(temperature / T0), ratio = pressure / P_STANDARD, over = over_room(meta, ratio);
	double standard = 0.0; // -sum of nu_i mu_i at unit activity, as affinity_in's
	for (const Term &t : terms) {
		if (!table.has(t.species) || !table.species(t.species).has_thermo) {
			return 0.0;
		}
		const SpeciesDef &def = table.species(t.species);
		standard -= static_cast<double>(t.nu) * (def.hf + def.cp * (temperature - T0) - temperature * (def.s0 + def.cp * ln_t));
		standard -= static_cast<double>(t.nu) * potential_over(table, def, temperature, over, 0.0); // (Stage 427) a pure phase: no volume of mixing
	}
	// (the gas's activity its fraction times the pressure over the standard's: at the fraction where the affinity is nought)
	return chem::exp(std::min(standard / (GAS_CONSTANT * temperature), 700.0)) / ratio;
}

double activity(const SpeciesTable &table, const CellState &cell, SpeciesId species, const CellMeta *meta) {
	double ln = 0.0;
	// (Stage 341) at its temperature where its cell is known; a state alone, at 25 °C
	Mix mix = mix_of(table, cell, meta != nullptr ? thermal_state(table, cell, meta).temperature : T0);
	if (is_sealed(meta)) {
		mix.pressure_ratio = thermal_state(table, cell, meta).pressure / P_STANDARD;
	} else if (is_pressed(meta)) {
		mix.pressure_ratio = (thermal_state(table, cell, meta).pressure + meta->head) / P_STANDARD; // (Stage 428: and its head)
	} else if (meta != nullptr) {
		mix.pressure_ratio = head_of(meta) != 0.0 ? (meta->room + meta->head) / P_STANDARD : meta->room / P_STANDARD; // (Stage 101: open, at its room's; Stage 428: and its head)
	}
	const Presence presence = log_activity(table.species(species), static_cast<double>(cell.amount[static_cast<size_t>(species.index)]), mix, ln);
	return presence == Presence::Present ? exp(ln) : 0.0;
}

double water_ionisation(const SpeciesTable &table, double temperature) {
	const SolutionDef &s = table.solution();
	if (!(s.ionisation_g > 0.0) || !(temperature > 0.0)) {
		return 0.0;
	}
	const double t0 = T0;
	const double entropy = (s.ionisation_h - s.ionisation_g) / t0;
	const double g = s.ionisation_h + s.ionisation_cp * (temperature - t0) - temperature * (entropy + s.ionisation_cp * log(temperature / t0));
	return exp(-g / (GAS_CONSTANT * temperature));
}

namespace {

// The free hydrogen and hydroxide ions (Stages 43 and 63): their molalities at their exact balance with water, from
// their difference d = m_H - m_OH, which the ionisation leaves unchanged; false without Kw or a liquid
struct WaterIons {
	int h = -1, oh = -1; // their particles, or -1
	double d = 0.0, m_h = 0.0, m_oh = 0.0, gamma_h = 1.0;
};

bool water_ions(const SpeciesTable &table, const Mix &mix, double temperature, WaterIons &w) {
	const double kw = water_ionisation(table, temperature);
	if (!(kw > 0.0) || !(mix.solvent > 0.0)) {
		return false;
	}
	const std::vector<IonDef> &ions = table.solution().ions;
	const auto index_of = [&](std::string_view name) {
		for (size_t j = 0; j < ions.size(); ++j) {
			if (ions[j].name == name) {
				return static_cast<int>(j);
			}
		}
		return -1;
	};
	w.h = index_of("H+1");
	w.oh = index_of("OH-1");
	const auto molal = [&](int j) { return j >= 0 ? mix.particles[static_cast<size_t>(j)] / mix.solvent * SOLVENT_MOL_PER_UNIT : 0.0; };
	const auto gamma = [&](int j) { return j >= 0 ? exp(mix.ln_gamma[static_cast<size_t>(j)]) : 1.0; };
	// the solvent's activity: the liquid is water, ln a = -dissolved / liquid + its excess (as log_activity has it)
	const double water = exp(-mix.dissolved / mix.solvent + mix.solvent_excess);
	w.gamma_h = gamma(w.h);
	const double k = kw * water / (w.gamma_h * gamma(w.oh));
	w.d = molal(w.h) - molal(w.oh);
	// without the difference of near equals: m_H = d/2 + sqrt(d^2/4 + k), m_OH = m_H - d
	const double root = std::sqrt(0.25 * w.d * w.d + k);
	w.m_h = w.d >= 0.0 ? 0.5 * w.d + root : k / (root - 0.5 * w.d);
	w.m_oh = w.d >= 0.0 ? k / (root + 0.5 * w.d) : root - 0.5 * w.d;
	return true;
}

} // namespace

namespace {
bool ph_of(const SpeciesTable &table, const Mix &mix, double temperature, double &out);
} // namespace

bool ph(const SpeciesTable &table, const CellState &cell, double temperature, double &out) {
	return ph_of(table, mix_of(table, cell, temperature), temperature, out);
}

bool ph(const SpeciesTable &table, std::span<const double> quanta, double temperature, double &out) {
	return ph_of(table, mix_from(table, quanta, temperature), temperature, out);
}

namespace {
bool ph_of(const SpeciesTable &table, const Mix &mix, double temperature, double &out) {
	WaterIons w;
	if (!water_ions(table, mix, temperature, w)) {
		return false;
	}
	// beyond the activity model's range (Pitzer and Mayorga's fits hold to 6 mol/kg) a solution has no pH the game
	// can read: a base or an acid boiled nearly dry, with no solid for it to come out as (Stage 44)
	if (w.d > PH_MOST_EXCESS || w.d < -PH_MOST_EXCESS) {
		return false;
	}
	out = -log(w.gamma_h * w.m_h) / log(10.0);
	return true;
}
} // namespace

double solvent_dielectric(const SpeciesTable &table, double temperature) {
	const std::vector<DielectricPoint> &points = table.solution().dielectric;
	if (points.empty()) {
		return 0.0;
	}
	if (!(temperature > points.front().kelvin)) {
		return points.front().epsilon;
	}
	for (size_t i = 1; i < points.size(); ++i) {
		if (temperature <= points[i].kelvin) {
			const DielectricPoint &a = points[i - 1], &b = points[i];
			return a.epsilon + (b.epsilon - a.epsilon) * (temperature - a.kelvin) / (b.kelvin - a.kelvin);
		}
	}
	return points.back().epsilon;
}

double debye_huckel_slope(const SpeciesTable &table, double temperature) {
	const SolutionDef &model = table.solution();
	if (temperature == T0 || !(temperature > 0.0)) {
		return model.a_phi;
	}
	return model.a_phi + model.a_phi_slope * warm_u(temperature) + model.a_phi_curve * warm_v(temperature);
}

ExcessLayers excess_layers(const SpeciesTable &table, const CellState &cell) {
	const Mix mix = mix_of(table, cell, T0);
	return ExcessLayers{ mix.lambda, mix.kappa };
}

bool onsager_constants(const SpeciesTable &table, double temperature, double &b1, double &b2, double &b) {
	const double epsilon = solvent_dielectric(table, temperature), eta = solvent_viscosity(table, temperature);
	if (!(epsilon > 0.0) || !(eta > 0.0) || !(temperature > 0.0)) {
		return false;
	}
	// (Stage 65) Robinson and Stokes' numerical forms (from CODATA's constants of their day; NSRDS-NBS 33, Table 3,
	// agrees to its last digit): B1 = 8.2046e5 / (eps T)^1.5, B2 = 82.487 / (eta[P] (eps T)^0.5) S cm^2/mol,
	// B = 50.29 / (eps T)^0.5 per Angstrom, each with (L/mol)^1/2
	const double et = epsilon * temperature, root = std::sqrt(et);
	b1 = 8.2046e5 / (et * root);
	b2 = 82.487 / (eta * 10.0 * root) * 1e-4;
	b = 50.29 / root * 1e10;
	return true;
}

namespace {
template <typename Amounts>
bool ion_terms_of(const SpeciesTable &table, const Amounts &amount, double temperature, std::array<double, MAX_PARTICLES> &terms, double *limit,
		std::array<double, MAX_PARTICLES> *limiting) {
	terms.fill(0.0);
	if (limiting != nullptr) {
		limiting->fill(0.0);
	}
	const SolutionDef &solution = table.solution();
	double b1 = 0.0, b2 = 0.0, b = 0.0;
	if (!(solution.ion_size > 0.0) || !onsager_constants(table, temperature, b1, b2, b)) {
		return false;
	}
	const Mix mix = mix_from(table, amount, temperature);
	if (!(mix.liquid > 0.0)) {
		return false;
	}
	// the liquid's volume, m^3: its liquids' and what is dissolved in them, at T (Stage 67)
	double volume = 0.0;
	for (size_t s = held_from(amount, 0); s < amount.size(); s = held_from(amount, s + 1)) {
		if (amount[s] <= 0) {
			continue;
		}
		const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (!def.wall && (def.phase == Phase::Liquid || def.phase == Phase::Aqueous)) {
			volume += static_cast<double>(amount[s]) * MOL_PER_QUANTUM * molar_volume_at(table, def, temperature);
		}
	}
	if (has_mixing_volume(solution)) { // (Stage 427) and its volume of mixing, each group's grown by its own
		const MixingVolume mixing = mixing_volume(table, mix, true);
		for (size_t k = 0; k < mixing.by.size() && mixing.any; ++k) {
			volume += mixing.by[k] != 0.0 ? mixing.by[k] * expansion(table, static_cast<int32_t>(k), temperature) : 0.0;
		}
	}
	if (!(volume > 0.0)) {
		return false;
	}
	// each ion's concentration, mol/m^3; the hydrogen and hydroxide ions' at their exact balance with water
	WaterIons w;
	const bool balanced = water_ions(table, mix, temperature, w);
	const double per_quantum = MOL_PER_QUANTUM / volume, liquid_kg = mix.solvent * MOL_PER_QUANTUM / SOLVENT_MOL_PER_UNIT;
	const auto concentration = [&](size_t j) {
		if (balanced && static_cast<int>(j) == w.h) {
			return w.m_h * liquid_kg / volume;
		}
		if (balanced && static_cast<int>(j) == w.oh) {
			return w.m_oh * liquid_kg / volume;
		}
		return mix.particles[j] * per_quantum;
	};
	double ionic = 0.0; // mol/L
	for (size_t j = 0; j < solution.ions.size(); ++j) {
		const double z = static_cast<double>(solution.ions[j].charge);
		if (z != 0.0) {
			ionic += 0.5 * concentration(j) * z * z * 1e-3;
		}
	}
	const double root = std::sqrt(ionic), x = root / (1.0 + b * solution.ion_size * root);
	double kohlrausch = 0.0;
	for (size_t j = 0; j < solution.ions.size(); ++j) {
		const double z = static_cast<double>(solution.ions[j].charge);
		if (z == 0.0) {
			continue;
		}
		const double c = concentration(j);
		if (!(c > 0.0)) {
			continue;
		}
		// Nernst and Einstein, S m^2/mol; its atmosphere's relaxation and electrophoresis (exact for a 1:1
		// electrolyte's pair, z^2 for an ion of higher charge an approximation)
		const double lambda0 = z * z * FARADAY * FARADAY * ion_diffusion(table, j, temperature) / (GAS_CONSTANT * temperature);
		const double lambda = lambda0 * (1.0 - b1 * z * z * x) - 0.5 * b2 * z * z * x;
		terms[j] = c * (lambda > 0.0 ? lambda : 0.0);
		kohlrausch += c * lambda0;
		if (limiting != nullptr) {
			(*limiting)[j] = c * lambda0; // (Stage 110: each ion's share at infinite dilution, its transport number's)
		}
	}
	if (limit != nullptr) {
		*limit = kohlrausch;
	}
	return true;
}
} // namespace

bool ion_terms(const SpeciesTable &table, const CellState &cell, double temperature, std::array<double, MAX_PARTICLES> &terms, double *limit,
		std::array<double, MAX_PARTICLES> *limiting) {
	return ion_terms_of(table, cell.amount, temperature, terms, limit, limiting);
}

bool conductivity(const SpeciesTable &table, const CellState &cell, double temperature, double &kappa, double *limit) {
	std::array<double, MAX_PARTICLES> terms;
	if (!ion_terms(table, cell, temperature, terms, limit)) {
		return false;
	}
	// in the ions' order, as it was summed before its terms were kept (the same to the bit)
	double sum = 0.0;
	for (size_t j = 0; j < table.solution().ions.size(); ++j) {
		sum += terms[j];
	}
	kappa = sum;
	return true;
}

bool conductivity(const SpeciesTable &table, std::span<const double> quanta, double temperature, double &kappa, double *limit) {
	std::array<double, MAX_PARTICLES> terms;
	if (!ion_terms_of(table, quanta, temperature, terms, limit, nullptr)) {
		return false;
	}
	double sum = 0.0;
	for (size_t j = 0; j < table.solution().ions.size(); ++j) {
		sum += terms[j];
	}
	kappa = sum;
	return true;
}

CellMixtures cell_mixtures(const SpeciesTable &table, const CellState &cell) {
	const Mix mix = mix_of(table, cell, NO_EXCESS);
	CellMixtures out;
	out.gas = mix.gas;
	out.liquid = mix.liquid;
	out.solvent = mix.solvent;
	// the table's particles; the rest of the array none (a Mix fills only as many as the table has: Stage 64)
	const std::vector<IonDef> &ions = table.solution().ions;
	std::copy_n(mix.particles.begin(), ions.size(), out.particles.begin());
	// (Stage 81) those it has, and its ionic strength
	double ionic = 0.0;
	for (size_t j = 0; j < ions.size(); ++j) {
		if (out.particles[j] != 0.0) {
			out.present[out.present_count++] = static_cast<uint8_t>(j);
			const double z = static_cast<double>(ions[j].charge);
			ionic += 0.5 * out.particles[j] / out.solvent * SOLVENT_MOL_PER_UNIT * z * z;
		}
	}
	out.ionic = out.solvent > 0.0 ? ionic : 0.0;
	out.liquid_kinds = mix.liquid_kinds; // (Stage 108)
	out.liquid_species = mix.liquid_species;
	out.liquid_amount = mix.liquid_amount;
	return out;
}

double ionic_strength(const SpeciesTable &table, const CellState &cell) {
	return ionic_strength(table, cell_mixtures(table, cell));
}

double ionic_strength(const SpeciesTable &, const CellMixtures &mix) {
	return mix.ionic; // (Stage 81: worked out once, by cell_mixtures)
}

bool among_dissolved(const SpeciesTable &table, std::span<const Term> terms) {
	bool dissolved = false;
	for (const Term &t : terms) {
		const Phase phase = table.species(t.species).phase;
		if (phase != Phase::Aqueous && phase != Phase::Liquid) {
			return false;
		}
		dissolved = dissolved || phase == Phase::Aqueous;
	}
	return dissolved;
}

bool stands(const SpeciesTable &table, const CellState &cell, std::span<const Term> terms) {
	return among_dissolved(table, terms) && ionic_strength(table, cell) > MOST_IONIC_STRENGTH;
}

bool stands(const SpeciesTable &table, const CellMixtures &mixtures, std::span<const Term> terms) {
	return among_dissolved(table, terms) && ionic_strength(table, mixtures) > MOST_IONIC_STRENGTH;
}

namespace {

// what a quantum of extent adds, that way, to the sum of z^2 times each particle's quanta and to the liquid's quanta
void range_steps(const SpeciesTable &table, std::span<const Term> terms, bool forward, double &d_charges, double &d_liquid) {
	const std::vector<IonDef> &ions = table.solution().ions;
	d_charges = d_liquid = 0.0;
	const double way = forward ? 1.0 : -1.0;
	for (const Term &t : terms) {
		const SpeciesDef &def = table.species(t.species);
		if (def.wall) {
			continue;
		}
		if (def.phase == Phase::Liquid) {
			d_liquid += way * t.nu;
		} else if (def.phase == Phase::Aqueous) {
			for (const IonCount &ion : def.ions) {
				if (ion.count <= 0) {
					break;
				}
				const double z = static_cast<double>(ions[static_cast<size_t>(ion.ion)].charge);
				d_charges += way * t.nu * static_cast<double>(ion.count) * z * z;
			}
		}
	}
}

} // namespace

bool strengthens(const SpeciesTable &table, std::span<const Term> terms, bool forward) {
	double d_charges = 0.0, d_liquid = 0.0;
	range_steps(table, terms, forward, d_charges, d_liquid);
	return 0.5 * SOLVENT_MOL_PER_UNIT * d_charges - MOST_IONIC_STRENGTH * d_liquid > 0.0;
}

int64_t within_range(const SpeciesTable &table, const CellMixtures &mixtures, std::span<const Term> terms, bool forward, int64_t most) {
	if (most <= 0 || mixtures.ionic > MOST_IONIC_STRENGTH) {
		return most;
	}
	const std::vector<IonDef> &ions = table.solution().ions;
	// sum of z^2 times each particle's quanta, and the liquid's quanta: now, and what a quantum of extent adds
	double charges = 0.0, liquid = mixtures.liquid;
	for (size_t k = 0; k < mixtures.present_count; ++k) {
		const size_t j = mixtures.present[k];
		const double z = static_cast<double>(ions[j].charge);
		charges += mixtures.particles[j] * z * z;
	}
	double d_charges = 0.0, d_liquid = 0.0;
	range_steps(table, terms, forward, d_charges, d_liquid);
	// 0.5 K (charges + x d_charges) <= MOST (liquid + x d_liquid): x c <= room
	const double k = 0.5 * SOLVENT_MOL_PER_UNIT, c = k * d_charges - MOST_IONIC_STRENGTH * d_liquid, room = MOST_IONIC_STRENGTH * liquid - k * charges;
	if (!(c > 0.0)) {
		return most; // it never strengthens the solution
	}
	if (!(room > 0.0)) {
		return 0;
	}
	const double x = room / c;
	return x < static_cast<double>(most) ? static_cast<int64_t>(x) : most;
}

double rate_activity(const SpeciesTable &table, const CellState &cell, const Kinetics &kinetics, double kelvin) {
	Mix mix = mix_of(table, cell, kelvin);
	if (!(mix.solvent > 0.0) || !(mix.dissolved > 0.0)) {
		return 0.0;
	}
	const SolutionDef &model = table.solution();
	double ln = 0.0, charge = 0.0;
	for (int32_t o = 0; o < kinetics.order_count; ++o) {
		const RateOrder &order = kinetics.orders[static_cast<size_t>(o)];
		for (const IonCount &ion : table.species(order.species).ions) {
			if (ion.count <= 0) {
				break;
			}
			const auto j = static_cast<size_t>(ion.ion);
			ln += order.order * static_cast<double>(ion.count) * mix.ln_gamma[j];
			charge += order.order * static_cast<double>(ion.count) * static_cast<double>(model.ions[j].charge);
		}
	}
	// the activated complex: a particle of their charge with no interactions of its own, Debye and Hückel's part of
	// Pitzer's ln gamma, z^2 / 2 times df/dI
	double ionic = 0.0;
	for (size_t j = 0; j < model.ions.size(); ++j) {
		const double z = static_cast<double>(model.ions[j].charge);
		ionic += 0.5 * mix.particles[j] / mix.solvent * SOLVENT_MOL_PER_UNIT * z * z;
	}
	if (ionic > 0.0 && charge != 0.0) {
		const double root = std::sqrt(ionic);
		const double f_ionic = -debye_huckel_slope(table, kelvin) * (4.0 / model.b * log(1.0 + model.b * root) + 2.0 * root / (1.0 + model.b * root));
		ln -= 0.5 * charge * charge * f_ionic;
	}
	return ln;
}

double molality(const SpeciesTable &table, const CellState &cell, SpeciesId species) {
	const Mix mix = mix_of(table, cell, NO_EXCESS); // (Stage 75: the liquid's amount alone; the excess was worked out unread)
	return mix.solvent > 0.0 ? static_cast<double>(cell.amount[static_cast<size_t>(species.index)]) / mix.solvent * SOLVENT_MOL_PER_UNIT : 0.0;
}

AtPressure at_pressure(const SpeciesTable &table, const CellState &cell, double energy, double volume, double pressure, double room) {
	AtPressure out;
	const MatterSums sums = matter_sums(table, cell);
	const Volumes volumes = volumes_of(table, cell);
	if (!sums.known || !volumes.defined || !(pressure > 0.0)) {
		return out;
	}
	if (!(sums.capacity > 0.0)) { // nothing in it (a wall's ring holds no room): no volume at any pressure
		out.defined = std::all_of(cell.amount.begin(), cell.amount.end(), [](int64_t a) { return a == 0; });
		return out;
	}
	const Pressed model{ sums.formation, sums.capacity, gas_mol(table, cell), volumes.fixed, volumes.expanding, pressure - room, room };
	Pressed::State state;
	if (!model.solve(table, energy + (pressure - room) * volume, 0.0, state)) {
		return out;
	}
	out.defined = true;
	out.temperature = state.temperature;
	out.volume = state.volume;
	out.gas = model.gas * GAS_CONSTANT * state.temperature / pressure;
	return out;
}

Content content_of(const SpeciesTable &table, const CellState &cell) {
	Content out;
	const MatterSums sums = matter_sums(table, cell);
	const Volumes volumes = volumes_of(table, cell);
	out.known = sums.known && volumes.defined;
	out.formation = sums.formation;
	out.capacity = sums.capacity;
	out.gas = gas_mol(table, cell);
	out.fixed = volumes.fixed;
	out.expanding = volumes.expanding;
	return out;
}

Content content_of(const SpeciesTable &table, std::span<const SpeciesAmount> amounts) {
	Content out;
	for (const SpeciesAmount &a : amounts) {
		const SpeciesDef &def = table.species(a.species);
		const double mol = static_cast<double>(a.amount.quanta) * MOL_PER_QUANTUM;
		if (mol == 0.0) {
			continue;
		}
		if (!def.has_thermo) {
			out.known = false;
		}
		out.formation += mol * def.hf;
		out.capacity += mol * def.cp;
		if (def.wall) {
			continue;
		}
		if (def.phase == Phase::Gas) {
			out.gas += mol;
		} else if (def.phase == Phase::Aqueous) {
			out.expanding.by[0] += mol * def.molar_volume;
		} else {
			if (!(def.molar_volume > 0.0)) {
				out.known = false;
			}
			(def.phase == Phase::Liquid ? out.expanding.by[static_cast<size_t>(def.liquid)] : out.fixed) += mol * def.molar_volume;
		}
	}
	const ExcessHeat excess = excess_heat(table, amounts); // (Stage 341)
	out.formation += excess.enthalpy;
	out.capacity += excess.capacity;
	add_mixing(table, amounts, true, out.expanding); // (Stage 427)
	return out;
}

Held held_at(const SpeciesTable &table, const Content &content, double temperature, double pressure, double room) {
	const Pressed model{ content.formation, content.capacity, content.gas, content.fixed, content.expanding, pressure - room, room };
	Pressed::State state;
	model.at(table, temperature, state);
	return Held{ state.enthalpy, state.volume };
}

AtPressure at_pressure(const SpeciesTable &table, const Content &content, double enthalpy, double pressure, double guess, double room) {
	AtPressure out;
	if (!content.known || !(pressure > 0.0) || !(content.capacity > 0.0)) {
		return out;
	}
	const Pressed model{ content.formation, content.capacity, content.gas, content.fixed, content.expanding, pressure - room, room };
	Pressed::State state;
	if (!model.solve(table, enthalpy, guess, state)) {
		return out;
	}
	out.defined = true;
	out.temperature = state.temperature;
	out.volume = state.volume;
	out.gas = model.gas * GAS_CONSTANT * state.temperature / pressure;
	return out;
}

double volume_at(const SpeciesTable &table, std::span<const SpeciesAmount> amounts, double temperature, double pressure, double room) {
	double fixed = 0.0, gas = 0.0; // m^3 (the table's), mol
	Expanding expanding;
	for (const SpeciesAmount &a : amounts) {
		const SpeciesDef &def = table.species(a.species);
		if (def.wall) {
			continue;
		}
		const double mol = static_cast<double>(a.amount.quanta) * MOL_PER_QUANTUM;
		if (def.phase == Phase::Gas) {
			gas += mol;
		} else {
			(def.phase == Phase::Solid ? fixed : expanding.by[def.phase == Phase::Liquid ? static_cast<size_t>(def.liquid) : 0]) += mol * def.molar_volume;
		}
	}
	add_mixing(table, amounts, true, expanding); // (Stage 427)
	double volume = fixed;
	if (expanding.total() != 0.0) {
		double takes = 0.0;
		for (size_t g = 0; g < expanding.by.size(); ++g) {
			if (expanding.by[g] != 0.0) { // (Stage 99: squeezed by its own compressibility)
				const double squeezed = 1.0 - compressibility(table, static_cast<int32_t>(g), temperature) * (pressure - room);
				takes += expanding.by[g] * expansion(table, static_cast<int32_t>(g), temperature) * squeezed;
			}
		}
		volume += takes;
	}
	if (gas > 0.0 && pressure > 0.0) {
		volume += gas * GAS_CONSTANT * temperature / pressure;
	}
	return volume;
}

LayerNow layer_now(const SpeciesTable &table, const CellState &cell, const CellMeta &meta) {
	LayerNow out;
	const MatterSums sums = matter_sums(table, cell);
	const Volumes volumes = volumes_of(table, cell);
	if (!sums.known || !volumes.defined || !(sums.capacity > 0.0)) {
		return out;
	}
	const Cushion c(meta);
	Pressed::State state;
	if (!layer_state(table, Pressed{ sums.formation, sums.capacity, gas_mol(table, cell), volumes.fixed, volumes.expanding, meta.over }, c, static_cast<double>(cell.energy) * JOULE_PER_QUANTUM, 0.0,
				state, out.pressure)) {
		return out;
	}
	out.defined = true;
	out.temperature = state.temperature;
	out.volume = state.volume;
	out.work = c.none() ? meta.over * (state.volume - c.taken) : c.work(out.pressure);
	return out;
}

double enthalpy_over(const SpeciesTable &table, std::span<const SpeciesAmount> amounts, double temperature, double over) {
	if (over == 0.0) {
		return 0.0;
	}
	double fixed = 0.0; // m^3, the table's (at 25 C)
	Expanding expanding;
	for (const SpeciesAmount &a : amounts) {
		const SpeciesDef &def = table.species(a.species);
		if (def.wall || def.phase == Phase::Gas) {
			continue;
		}
		(def.phase == Phase::Solid ? fixed : expanding.by[def.phase == Phase::Liquid ? static_cast<size_t>(def.liquid) : 0]) +=
				static_cast<double>(a.amount.quanta) * MOL_PER_QUANTUM * def.molar_volume;
	}
	add_mixing(table, amounts, true, expanding); // (Stage 427)
	double joule = fixed * over;
	if (expanding.total() != 0.0) {
		const double half = 0.5 * over * over;
		double held = 0.0;
		for (size_t g = 0; g < expanding.by.size(); ++g) {
			if (expanding.by[g] != 0.0) {
				double grows = 0.0, dk = 0.0; // (Stage 99: its own compressibility)
				const double e = expansion(table, static_cast<int32_t>(g), temperature, &grows);
				const double k = compressibility(table, static_cast<int32_t>(g), temperature, &dk), q = over - k * half;
				held += expanding.by[g] * (e * q - temperature * (grows * q - e * dk * half));
			}
		}
		joule += held;
	}
	return joule;
}

double entropy(const SpeciesTable &table, const CellState &cell, double temperature, const CellMeta *meta) {
	const double ln_t = log(temperature / T0);
	Mix mix = mix_of(table, cell, temperature);
	if (is_sealed(meta)) {
		mix.pressure_ratio = sealed_ratio(table, cell, *meta, temperature, mix.gas);
	} else if (is_pressed(meta)) {
		mix.pressure_ratio = pressed_ratio(table, cell, *meta, temperature, false); // (Stage 88: a sealed vessel's layer, at its pressure; Stage 428: its entropy at its top's, no head)
	} else if (meta != nullptr) {
		mix.pressure_ratio = meta->room / P_STANDARD; // (Stage 101: open, at its room's; Stage 428: its entropy at it, no head)
	}
	double total = 0.0;
	for (size_t s = cell.amount.first(); s < cell.amount.size(); s = cell.amount.after(s)) {
		if (cell.amount[s] <= 0) {
			continue;
		}
		const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
		double molar = def.s0 + def.cp * ln_t;
		double ln = 0.0;
		if (!def.wall && log_activity(def, static_cast<double>(cell.amount[s]), mix, ln) == Presence::Present) {
			molar -= GAS_CONSTANT * ln;
		}
		total += static_cast<double>(cell.amount[s]) * MOL_PER_QUANTUM * molar;
	}
	// (Stage 341) the excess's: -R sum n_i ln gamma_i(T) is in the activities above, and its heat over T with it,
	// S_ex = -d G_ex / dT (GAME_SPEC §10)
	if (mix.layered && temperature > 0.0) {
		const double l = -GAS_CONSTANT * T0 * T0 * mix.lambda, j = -2.0 * GAS_CONSTANT * T0 * mix.lambda - GAS_CONSTANT * T0 * T0 * mix.kappa;
		total += (l + j * (temperature - T0)) / temperature;
	}
	const double over = over_room(meta, mix.pressure_ratio, false); // (Stage 428: its entropy without its head)
	if (over != 0.0) { // - V_l' (p - k p^2 / 2) + V_l k' p^2 / 2: its liquids at a pressure off the room's (Stages 67 and 88)
		const Expanding expanding = volumes_of(table, cell).expanding;
		double held = 0.0;
		for (size_t g = 0; g < expanding.by.size(); ++g) { // (Stage 108: each liquid by its own expansion; Stage 99: and compressibility)
			if (expanding.by[g] != 0.0) {
				double grows = 0.0, dk = 0.0;
				const double e = expansion(table, static_cast<int32_t>(g), temperature, &grows);
				const double k = compressibility(table, static_cast<int32_t>(g), temperature, &dk);
				held += expanding.by[g] * (grows * (over - 0.5 * k * over * over) - e * dk * 0.5 * over * over);
			}
		}
		total -= held;
	}
	return total;
}

namespace {

// -sum of nu_i mu_i from its two parts, with the absent species' infinities
double combine(double standard, double mixing, double temperature, bool made_absent, bool consumed_absent) {
	if (made_absent || consumed_absent) {
		return made_absent && consumed_absent ? 0.0 : made_absent ? INFINITE : -INFINITE;
	}
	return standard - GAS_CONSTANT * temperature * mixing;
}

} // namespace

namespace {

// a reaction's affinity in a cell whose mixtures are `mix` (affinity's, and Stage 75's affinities')
double affinity_in(const SpeciesTable &table, const CellState &cell, std::span<const Term> terms, double temperature, bool &defined, const CellMeta *meta, const Mix &mix) {
	defined = false;
	const double ln_t = log(temperature / T0);
	double standard = 0.0; // -sum of nu_i (h_i - T s_i) at unit activity
	double mixing = 0.0; // sum of nu_i ln a_i
	bool made_absent = false;
	bool consumed_absent = false;
	const double over = over_room(meta, mix.pressure_ratio);
	// (Stage 427) at a pressure of its own, each species' partial molar volume of mixing with its own
	const MixingVolume of_mixing = over != 0.0 && has_mixing_volume(table.solution()) ? mixing_volume(table, mix, true) : MixingVolume{};
	for (const Term &t : terms) {
		if (!table.has(t.species) || !table.species(t.species).has_thermo) {
			return 0.0;
		}
		const SpeciesDef &def = table.species(t.species);
		standard -= static_cast<double>(t.nu) * (def.hf + def.cp * (temperature - T0) - temperature * (def.s0 + def.cp * ln_t));
		standard -= static_cast<double>(t.nu) * potential_over(table, def, temperature, over, mixing_partial(def, t.species.index, mix, of_mixing)); // at the cell's pressure (Stages 67 and 88)
		double ln = 0.0;
		switch (log_activity(def, static_cast<double>(cell.amount[static_cast<size_t>(t.species.index)]), mix, ln)) {
			case Presence::Present:
				mixing += static_cast<double>(t.nu) * ln;
				break;
			case Presence::Absent:
				(t.nu > 0 ? made_absent : consumed_absent) = true;
				break;
			case Presence::Undefined:
				return 0.0;
		}
	}
	defined = true;
	return combine(standard, mixing, temperature, made_absent, consumed_absent);
}

Mix mix_at(const SpeciesTable &table, const CellState &cell, double temperature, const CellMeta *meta) {
	Mix mix = mix_of(table, cell, temperature);
	if (is_sealed(meta)) {
		mix.pressure_ratio = sealed_ratio(table, cell, *meta, temperature, mix.gas);
	} else if (is_pressed(meta)) {
		mix.pressure_ratio = pressed_ratio(table, cell, *meta, temperature); // (Stage 88: a sealed vessel's layer, at its pressure)
	} else if (meta != nullptr) {
		mix.pressure_ratio = head_of(meta) != 0.0 ? (meta->room + meta->head) / P_STANDARD : meta->room / P_STANDARD; // (Stage 101: open, at its room's; Stage 428: and its head)
	}
	return mix;
}

} // namespace

double affinity(const SpeciesTable &table, const CellState &cell, std::span<const Term> terms, double temperature, bool &defined, const CellMeta *meta) {
	return affinity_in(table, cell, terms, temperature, defined, meta, mix_at(table, cell, temperature, meta));
}

void affinities(const SpeciesTable &table, const CellState &cell, std::span<const std::span<const Term>> reactions, double temperature, const CellMeta *meta, std::span<double> a,
		std::span<bool> defined) {
	const Mix mix = mix_at(table, cell, temperature, meta);
	for (size_t r = 0; r < reactions.size() && r < a.size() && r < defined.size(); ++r) {
		bool d = false;
		a[r] = affinity_in(table, cell, reactions[r], temperature, d, meta, mix);
		defined[r] = d;
	}
}

AffinityProbe::AffinityProbe(const SpeciesTable &table, const CellState &cell, std::span<const Term> terms, const CellMeta *meta) :
		AffinityProbe(table, cell, terms, thermal_state(table, cell, meta), meta) {}

AffinityProbe::AffinityProbe(const SpeciesTable &table, const CellState &cell, std::span<const Term> terms, const Thermal &thermal, const CellMeta *meta) :
		AffinityProbe(table, cell, terms, thermal, meta, cell_mixtures(table, cell)) {}

AffinityProbe::AffinityProbe(const SpeciesTable &table, const CellState &cell, std::span<const Term> terms, const Thermal &thermal, const CellMeta *meta, const CellMixtures &mix) {
	// (Stage 81) the reaction's own particles nought before they are summed (the cell's others are set below)
	for (const Term &t : terms) {
		if (table.has(t.species)) {
			for (const IonCount &ion : table.species(t.species).ions) {
				if (ion.count <= 0) {
					break;
				}
				particles_step_[static_cast<size_t>(ion.ion)] = 0.0;
			}
		}
	}
	if (!thermal.defined || !(thermal.temperature > 0.0) || terms.size() > parts_.size()) {
		return;
	}
	// (Stage 427) in a cell at a pressure of its own, each part's volume its partial molar one: its own and its share of
	// the volume of mixing, at the cell's mixture (held over the extent, as its activity coefficients are)
	std::optional<Mix> mixed;
	MixingVolume mixing;
	if ((is_sealed(meta) || is_pressed(meta) || head_of(meta) != 0.0) && has_mixing_volume(table.solution())) { // (Stage 428: or a head)
		mixed.emplace(mix_from(table, cell.amount, NO_EXCESS));
		mixing = mixing_volume(table, *mixed, true);
	}
	for (const Term &t : terms) {
		if (!table.has(t.species) || !table.species(t.species).has_thermo) {
			return;
		}
		const SpeciesDef &def = table.species(t.species);
		Part &part = parts_[count_++];
		part.mixing = mixed ? mixing_partial(def, t.species.index, *mixed, mixing) : 0.0;
		part.nu = static_cast<double>(t.nu);
		part.quanta = static_cast<double>(cell.amount[static_cast<size_t>(t.species.index)]);
		part.def = &def;
		part.hf = def.hf;
		part.cp = def.cp;
		part.s0 = def.s0;
		capacity_step_ += part.nu * def.cp * MOL_PER_QUANTUM;
		formation_step_ += part.nu * def.hf * MOL_PER_QUANTUM;
		if (def.phase != Phase::Gas && !def.wall) { // what it makes takes room from the gas (Stage 28), growing with temperature or not (Stage 67)
			(def.phase == Phase::Solid ? fixed_step_ : expanding_step_.by[def.phase == Phase::Liquid ? static_cast<size_t>(def.liquid) : 0]) += part.nu * (def.molar_volume + part.mixing) * MOL_PER_QUANTUM;
		}
		if (def.phase == Phase::Gas) {
			gas_step_ += part.nu;
		} else if (def.phase == Phase::Liquid) {
			liquid_step_ += part.nu;
			if (def.dissolves) {
				solvent_step_ += part.nu * def.solvent_weight; // (Stage 130)
			}
		} else if (def.phase == Phase::Aqueous) {
			for (const IonCount &ion : def.ions) {
				if (ion.count <= 0) {
					break;
				}
				particles_step_[static_cast<size_t>(ion.ion)] += part.nu * static_cast<double>(ion.count);
			}
		}
	}
	// the amounts (mix_of's without the excess, given: Stage 75): at() works out the excess at each extent
	gas_ = mix.gas;
	liquid_ = mix.liquid;
	solvent_ = mix.solvent;
	// (Stage 108) its liquid species: the cell's, and those the reaction makes or uses, each with its step
	liquid_kinds_ = mix.liquid_kinds;
	liquid_species_ = mix.liquid_species;
	liquid_amount_ = mix.liquid_amount;
	for (size_t i = 0; i < count_; ++i) {
		if (parts_[i].def->phase != Phase::Liquid || parts_[i].def->wall) {
			continue;
		}
		const int32_t index = static_cast<int32_t>(parts_[i].def - table.all_species().data());
		int k = 0;
		while (k < liquid_kinds_ && liquid_species_[static_cast<size_t>(k)] != index) {
			++k;
		}
		if (k == liquid_kinds_ && liquid_kinds_ < MAX_LIQUIDS) {
			liquid_species_[static_cast<size_t>(liquid_kinds_++)] = index;
		}
		if (k < liquid_kinds_) {
			liquid_amount_step_[static_cast<size_t>(k)] += parts_[i].nu;
		}
	}
	const SolutionDef &solution = table.solution();
	// (Stage 64) the particles the cell has or the reaction makes or uses, and the pairs among them: at() reads no other.
	// (Stage 81) the cell's from its mixtures' list, the reaction's beside them, merged in ascending order: not a pass
	// over every particle of the table
	std::array<bool, MAX_PARTICLES> listed{};
	std::array<uint8_t, MAX_TERMS * MAX_IONS> own{};
	size_t own_count = 0;
	for (size_t i = 0; i < count_; ++i) {
		for (const IonCount &ion : parts_[i].def->ions) {
			if (ion.count <= 0) {
				break;
			}
			if (!listed[static_cast<size_t>(ion.ion)]) {
				listed[static_cast<size_t>(ion.ion)] = true;
				own[own_count++] = static_cast<uint8_t>(ion.ion);
			}
		}
	}
	std::sort(own.begin(), own.begin() + static_cast<std::ptrdiff_t>(own_count));
	size_t a = 0, b = 0;
	while (a < mix.present_count || b < own_count) {
		const size_t j = b >= own_count || (a < mix.present_count && mix.present[a] < own[b]) ? mix.present[a++] : own[b++];
		if (ion_count_ > 0 && ions_[ion_count_ - 1] == j) {
			continue; // (in both)
		}
		if (!listed[j]) {
			particles_step_[j] = 0.0; // (the cell's alone: the reaction neither makes nor uses it)
		}
		particles_[j] = mix.particles[j];
		ions_[ion_count_++] = static_cast<uint8_t>(j);
		listed[j] = true;
	}
	// (Stage 75) every pair only when its own pairs overflow the list, not when the table's would: a table past 64
	// pairs keeps its probes sparse
	for (size_t k = 0; k < solution.pairs.size() && !all_pairs_; ++k) {
		const PairDef &p = solution.pairs[k];
		if (listed[static_cast<size_t>(p.cation)] && listed[static_cast<size_t>(p.anion)]) {
			if (pair_count_ == pairs_.size()) {
				all_pairs_ = true;
			} else {
				pairs_[pair_count_++] = static_cast<uint16_t>(k);
			}
		}
	}
	table_ = &table;
	temperature_ = thermal.temperature;
	capacity_ = thermal.heat_capacity;
	excess_ = thermal.excess; // (Stage 341)
	excess_capacity_ = thermal.excess_capacity;
	sealed_ = thermal.sealed && is_sealed(meta);
	pressed_ = is_pressed(meta);
	room_ = meta != nullptr ? meta->room : P_ATMOSPHERE; // (Stage 101)
	head_ = head_of(meta); // (Stage 428)
	if (pressed_) {
		over_ = meta->over;
		cushion_ = meta->cushion;
		pressure_ = thermal.pressure;
	}
	if (sealed_ || pressed_) {
		const Volumes volumes = volumes_of(table, cell);
		for (size_t s = cell.amount.first(); s < cell.amount.size(); s = cell.amount.after(s)) {
			const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
			formation_ += static_cast<double>(cell.amount[s]) * MOL_PER_QUANTUM * def.hf;
			cp_ += static_cast<double>(cell.amount[s]) * MOL_PER_QUANTUM * def.cp;
		}
		formation_ += thermal.excess; // (Stage 341)
		cp_ += thermal.excess_capacity;
		energy_ = static_cast<double>(cell.energy) * JOULE_PER_QUANTUM;
		gas_mol_ = gas_mol(table, cell);
		volume_ = meta->volume;
		fixed_ = volumes.fixed;
		expanding_ = volumes.expanding;
	}
	defined_ = true;
}

bool AffinityProbe::at(double extent, double &a) const {
	if (!defined_) {
		return false;
	}
	const auto clamp = [](double v) { return v > 0.0 ? v : 0.0; };
	// (Stage 341) the amounts first, then the excess at 25 °C and its heat: what the extent's temperature holds
	// (Stage 64) the listed particles alone: every other is nought before and after, and adds nought
	Mix mix(ions_.data(), ion_count_);
	mix.gas = clamp(gas_ + extent * gas_step_);
	mix.liquid = clamp(liquid_ + extent * liquid_step_);
	mix.solvent = clamp(solvent_ + extent * solvent_step_);
	if (liquid_kinds_ >= 1) { // (Stage 108) its liquids at this extent, for NRTL; (Stage 130) and Born's mixed solvent
		for (int k = 0; k < liquid_kinds_; ++k) {
			const int32_t s = liquid_species_[static_cast<size_t>(k)];
			mix.add_liquid(table_->species(SpeciesId{ s }), s, clamp(liquid_amount_[static_cast<size_t>(k)] + extent * liquid_amount_step_[static_cast<size_t>(k)]));
		}
	}
	for (size_t k = 0; k < ion_count_; ++k) {
		const size_t j = ions_[k];
		mix.particles[j] = clamp(particles_[j] + extent * particles_step_[j]);
		mix.dissolved += mix.particles[j];
	}
	const Subset subset{ ions_.data(), ion_count_, all_pairs_ ? nullptr : pairs_.data(), pair_count_ };
	if (all_pairs_) {
		// (more pairs than a probe lists: every pair, each of an absent particle adding nought; their m read as nought)
		Mix full(table_->solution().ions.size());
		full.gas = mix.gas;
		full.liquid = mix.liquid;
		full.solvent = mix.solvent;
		full.dissolved = mix.dissolved;
		full.liquid_kinds = mix.liquid_kinds; // (Stage 108)
		full.liquid_def = mix.liquid_def;
		full.liquid_species = mix.liquid_species;
		full.liquid_amount = mix.liquid_amount;
		for (size_t k = 0; k < ion_count_; ++k) {
			full.particles[ions_[k]] = mix.particles[ions_[k]];
		}
		mix = full;
	}
	const Subset *listed = all_pairs_ ? nullptr : &subset;
	excess_first(*table_, mix, listed);
	// what the excess's heat has moved by from the cell's own (thermal_state's), J and J/K
	const double excess_step = extent == 0.0 ? 0.0 : -GAS_CONSTANT * T0 * T0 * mix.lambda - excess_;
	const double excess_capacity_step = extent == 0.0 ? 0.0 : -2.0 * GAS_CONSTANT * T0 * mix.lambda - GAS_CONSTANT * T0 * T0 * mix.kappa - excess_capacity_;
	// at fixed enthalpy, what the reaction takes as formation enthalpy it takes
	// from the heat: C (T - T0) falls by extent * formation_step
	double temperature = temperature_;
	double ratio = head_ != 0.0 ? (room_ + head_) / P_STANDARD : room_ / P_STANDARD; // (Stage 428: an open layer's head)
	double over = head_; // Pa: a sealed cell's pressure off the room's (an open layer's: its head)
	if (sealed_) {
		// at fixed E (Sealed): what the extent makes, at the temperature that holds E with it
		const double gas = gas_mol_ + extent * gas_step_ * MOL_PER_QUANTUM;
		const Sealed model{ formation_ + extent * formation_step_ + excess_step, cp_ + extent * capacity_step_ + excess_capacity_step, gas > 0.0 ? gas : 0.0, volume_,
			fixed_ + extent * fixed_step_, expanding_.plus(expanding_step_, extent), room_ };
		Sealed::State state;
		if (!(extent == 0.0 ? model.at(*table_, temperature_, state) : model.solve(*table_, energy_, temperature_, state)) || !(state.temperature > 0.0)) {
			return false;
		}
		temperature = state.temperature;
		ratio = state.pressure / P_STANDARD;
		over = state.pressure - room_;
	} else if (pressed_) {
		// (Stage 88) a sealed vessel's layer: its energy stands, and what the extent makes stands against its cushion,
		// at the pressure and the temperature that hold it
		double pressure = pressure_;
		if (extent != 0.0) {
			const double gas = gas_mol_ + extent * gas_step_ * MOL_PER_QUANTUM;
			const Pressed model{ formation_ + extent * formation_step_ + excess_step, cp_ + extent * capacity_step_ + excess_capacity_step, gas > 0.0 ? gas : 0.0,
				fixed_ + extent * fixed_step_, expanding_.plus(expanding_step_, extent), over_, room_ };
			CellMeta meta;
			meta.room = room_;
			meta.over = over_;
			meta.volume = volume_;
			meta.cushion = cushion_;
			Pressed::State state;
			if (!layer_state(*table_, model, Cushion(meta), energy_, temperature_, state, pressure) || !(state.temperature > 0.0)) {
				return false;
			}
			temperature = state.temperature;
		}
		ratio = (pressure + head_) / P_STANDARD; // (Stage 428: and its head)
		over = pressure - room_ + head_;
	} else if (extent != 0.0) {
		const double capacity = capacity_ + extent * capacity_step_ + excess_capacity_step;
		if (!(capacity > 0.0)) {
			return false;
		}
		temperature = T0 + (capacity_ * (temperature_ - T0) - extent * formation_step_ - excess_step) / capacity;
		if (!(temperature > 0.0)) {
			return false;
		}
	}
	mix.kelvin = temperature; // (Stage 341: the excess at the extent's temperature)
	complete_at(*table_, mix, listed);
	mix.pressure_ratio = ratio;
	const double ln_t = log(temperature / T0);
	double standard = 0.0;
	double mixing = 0.0;
	bool made_absent = false;
	bool consumed_absent = false;
	for (size_t i = 0; i < count_; ++i) {
		const Part &part = parts_[i];
		standard -= part.nu * (part.hf + part.cp * (temperature - T0) - temperature * (part.s0 + part.cp * ln_t));
		standard -= part.nu * potential_over(*table_, *part.def, temperature, over, part.mixing); // at the cell's pressure (Stages 67 and 88)
		double ln = 0.0;
		switch (log_activity(*part.def, part.quanta + part.nu * extent, mix, ln)) {
			case Presence::Present:
				mixing += part.nu * ln;
				break;
			case Presence::Absent:
				(part.nu > 0.0 ? made_absent : consumed_absent) = true;
				break;
			case Presence::Undefined:
				return false;
		}
	}
	a = combine(standard, mixing, temperature, made_absent, consumed_absent);
	return true;
}

} // namespace chem
