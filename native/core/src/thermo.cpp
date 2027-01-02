#include "chem/thermo.hpp"

#include "chem/emulsion.hpp"

#include "excess.hpp"
#include "thermo_detail.hpp"

#include <algorithm>
#include <bit>
#include <cstring>
#include <memory>

#include "chem/conduit.hpp"
#include "chem/math.hpp"

#include <cmath>
#include <cstdlib>
#include <cstdint>
#include <limits>

namespace chem {

// (Stage 552, GAME_SPEC §10) a mixture and its excess, through the models' one interface
using excess::ExcessHeat;
using excess::has_mixing_volume;
using excess::heat_of;
using excess::INFINITE;
using excess::Mix;
using excess::mixing_volume;
using excess::MixingVolume;
using excess::SOLVENT_MOL_PER_UNIT;
using excess::Subset;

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
	out.expanding.by.grow(liquid_groups(table)); // (Stage 575)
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
	x.by.each([&](size_t k) {
		if (x.by[k] != 0.0) {
			double de = 0.0, dde = 0.0;
			const double e = expansion(table, static_cast<int32_t>(k), temperature, &de, &dde);
			out.liquid += x.by[k] * e;
			out.grows += x.by[k] * de;
			out.bends += x.by[k] * dde;
		}
	});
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
			double v, grows, bends, k, dk, ddk;
		};
		// (Stage 575: by its liquid groups; Stage 582: set only where a group holds any, and read only there: a table's
		// groups are many, a cell's few)
		PerLiquid<Own> own(expanding.by.size(), unset);
		const bool gives = expanding.total() > 0.0;
		double liquid = 0.0, b = 0.0; // V_l, and sum of V_g k_g
		expanding.by.each([&](size_t g) {
			if (expanding.by[g] != 0.0) {
				Own &o = own[g];
				o = Own{ 0.0, 0.0, 0.0, 0.0, 0.0, 0.0 };
				double de = 0.0, dde = 0.0;
				const double e = expansion(table, static_cast<int32_t>(g), temperature, &de, &dde);
				o.v = expanding.by[g] * e;
				o.grows = expanding.by[g] * de;
				o.bends = expanding.by[g] * dde;
				o.k = gives ? compressibility(table, static_cast<int32_t>(g), temperature, &o.dk, &o.ddk) : 0.0;
				liquid += o.v;
				b += o.v * o.k;
			}
		});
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
		own.each([&](size_t g) { // (Stage 575: in place, a loop of fixed length)
			if (expanding.by[g] == 0.0) {
				return; // (none set)
			}
			const Own &o = own[g];
			if (o.v == 0.0 && o.grows == 0.0) {
				return;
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
		});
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
		expanding.by.each([&](size_t g) {
			if (expanding.by[g] != 0.0) {
				double de = 0.0, dde = 0.0, dk = 0.0, ddk = 0.0;
				const double e = expansion(table, static_cast<int32_t>(g), temperature, &de, &dde);
				const double k = gives ? compressibility(table, static_cast<int32_t>(g), temperature, &dk, &ddk) : 0.0, q = over - k * half;
				held += expanding.by[g] * (e * q - temperature * (de * q - e * dk * half));
				bends += expanding.by[g] * temperature * (-dde * q + 2.0 * de * dk * half + e * ddk * half);
				takes += expanding.by[g] * e * (1.0 - k * over);
			}
		});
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

// The pressure at which `gap` (falling as the pressure rises; NaN: none) is nought, from `start`: bracketed by fours
// (Stage 560: by less where there is no state so far off, as a film's, which has not the energy its vessel's gas would take
// squeezed so: each time the factor's square root), then regula falsi (Illinois') in the pressure's logarithm. false where it
// has no sign to find.
template <typename Gap>
bool pressure_root_far(Gap &&gap, double start, double &pressure) {
	constexpr double LEAST = 1e-6, MOST = 1e10;
	double lo = start, hi = start;
	double f_lo = gap(lo), f_hi = f_lo;
	if (f_lo != f_lo) {
		return false;
	}
	double factor = 4.0;
	if (f_lo > 0.0) {
		while (f_hi > 0.0 && hi < MOST) {
			const double next = hi * factor, f = gap(next);
			if (f != f) {
				factor = std::sqrt(factor);
				if (!(factor - 1.0 > 1e-15)) {
					return false;
				}
				continue;
			}
			lo = hi;
			f_lo = f_hi;
			hi = next;
			f_hi = f;
		}
	} else if (f_lo < 0.0) {
		while (f_lo < 0.0 && lo > LEAST) {
			const double next = lo / factor, f = gap(next);
			if (f != f) {
				factor = std::sqrt(factor);
				if (!(factor - 1.0 > 1e-15)) {
					return false;
				}
				continue;
			}
			hi = lo;
			f_hi = f_lo;
			lo = next;
			f_lo = f;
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

// (Stage 560) The same root looked for beside `start`: outward from a part in 1e12, four times as far each time, then by
// halves. A film a micrometre thick in a closed vessel has its state a part in 1e9 from where it was sized, and none at
// all where the search above looks for it, squeezed to half again its pressure.
template <typename Gap>
bool pressure_root_near(Gap &&gap, double start, double &pressure) {
	const double first = gap(start);
	pressure = start;
	if (first != first || first == 0.0) {
		return first == 0.0;
	}
	const double way = first > 0.0 ? 1.0 : -1.0;
	double near = start, far = start;
	bool found = false;
	for (double off = 1e-12; off < 1.0 && !found; off *= 4.0) {
		far = start * (1.0 + way * off);
		const double f = gap(far);
		if (f != f) {
			return false;
		}
		found = first > 0.0 ? f <= 0.0 : f >= 0.0;
		near = found ? near : far;
	}
	for (int i = 0; i < 200 && found && std::fabs(far - near) > 1e-14 * start; ++i) {
		const double middle = 0.5 * (near + far), f = gap(middle);
		if (f != f) {
			return false;
		}
		((first > 0.0 ? f <= 0.0 : f >= 0.0) ? far : near) = middle;
	}
	pressure = std::max(near, far); // (where it fits, as above)
	return found;
}

template <typename Gap>
bool pressure_root(Gap &&gap, double start, double &pressure) {
	return pressure_root_far(gap, start, pressure) || pressure_root_near(gap, start, pressure);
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
		excess::complete(table, mix);
	}
	return mix;
}

Mix mix_of(const SpeciesTable &table, const CellState &cell, double kelvin) {
	return mix_from(table, cell.amount, kelvin);
}

template <typename Amounts>
ExcessHeat excess_heat_from(const SpeciesTable &table, const Amounts &amount) {
	Mix mix = mix_from(table, amount, NO_EXCESS);
	if (!(mix.solvent > 0.0) || !(mix.dissolved > 0.0)) {
		return ExcessHeat{};
	}
	excess::first(table, mix); // (Stage 383: kept)
	return heat_of(mix);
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

template <typename Amounts>
void add_mixing_from(const SpeciesTable &table, const Amounts &amount, bool electrolyte, Expanding &x) {
	if (!has_mixing_volume(table)) {
		return;
	}
	const MixingVolume v = mixing_volume(table, mix_from(table, amount, NO_EXCESS), electrolyte);
	if (v.any) {
		x.by.grow(v.by.size()); // (Stage 575)
		v.by.each([&](size_t k) {
			x.by[k] += v.by[k];
		});
	}
}

// a cell's (or a mixture's) volume of mixing into its liquids' groups (volumes_of, groups_of)
void add_mixing(const SpeciesTable &table, const SparseCounts &amount, bool electrolyte, Expanding &x) {
	add_mixing_from(table, amount, electrolyte, x);
}

// a share's, as one mixture (what crosses: a share of one cell has its cell's state, so its volume is its cell's share)
void add_mixing(const SpeciesTable &table, std::span<const SpeciesAmount> amounts, bool electrolyte, Expanding &x) {
	if (!has_mixing_volume(table)) {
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
		excess::first(table, mix); // (Stage 383: kept)
		for (const SpeciesAmount &a : amounts) {
			joule += static_cast<double>(a.amount.quanta) * MOL_PER_QUANTUM * partial_excess_enthalpy(table.solution(), table.species(a.species), mix, temperature);
		}
	}
	bool ok = false;
	return energy_from_joule(joule, ok);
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
	for (const excess::Model *m : excess::models()) {
		if (m->in(table) && m->apart(table, mix, out)) {
			break;
		}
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
	excess::complete(table, mix);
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
	excess::complete(table, mix);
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

namespace {

// (Stage 1589, Held) a composition's pressure, its temperature with it, and how its volume moves, by its standing: the same
// models thermal_state asks (Sealed, Pressed against its Cushion). heat.defined false where it has none
void stand(const SpeciesTable &table, std::span<const double> quanta, std::span<const size_t> held, std::span<const size_t> wanted, const ExcessHeat &own, const Mix &mix, Heat &heat, Held &at) {
	const double room = at.meta != nullptr ? at.meta->room : P_ATMOSPHERE, head = head_of(at.meta);
	const bool sealed = is_sealed(at.meta), pressed = is_pressed(at.meta);
	at.pressure = room;
	at.moves = false;
	at.grows = at.gives = at.empty = 0.0;
	at.volume.assign(quanta.size(), 0.0);
	at.mixing.assign(quanta.size(), 0.0);
	MixingVolume mixes;
	if ((sealed || pressed || head != 0.0) && has_mixing_volume(table)) {
		mixes = mixing_volume(table, mix, true);
	}
	if (sealed || pressed) {
		double fixed = 0.0;
		Expanding expanding(table);
		int liquids = 0;
		for (const size_t s : held) { // (volumes_of's)
			const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
			if (!(quanta[s] > 0.0) || def.wall || def.phase == Phase::Gas) {
				continue;
			}
			const double v = quanta[s] * MOL_PER_QUANTUM * def.molar_volume;
			if (def.phase != Phase::Aqueous && !(def.molar_volume > 0.0)) {
				heat.defined = false;
				return;
			}
			(def.phase == Phase::Solid ? fixed : expanding.by[def.phase == Phase::Liquid ? static_cast<size_t>(def.liquid) : 0]) += v;
			liquids += def.phase == Phase::Liquid ? 1 : 0;
		}
		if (mixes.any && (liquids >= 2 || (liquids > 0 && mix.dissolved > 0.0))) {
			expanding.by.grow(mixes.by.size());
			mixes.by.each([&](size_t k) { expanding.by[k] += mixes.by[k]; });
		}
		const double gas = mix.gas * MOL_PER_QUANTUM, formation = heat.formation + own.enthalpy;
		Pressed contents{ formation, heat.total_capacity, gas, fixed, expanding, 0.0, room };
		Pressed::State state;
		heat.defined = false;
		if (sealed) {
			const Sealed model{ formation, heat.total_capacity, gas, at.meta->volume, fixed, expanding, room };
			Sealed::State found;
			if (!model.solve(table, heat.energy, 0.0, found)) {
				return;
			}
			heat.kelvin = found.temperature;
			at.pressure = found.pressure;
			at.moves = found.pressure > 0.0; // (a void: nothing presses, whatever a little of it does)
			at.empty = at.moves ? 0.0 : found.free;
		} else {
			const Cushion cushion(*at.meta);
			if (!layer_state(table, contents, cushion, heat.energy, 0.0, state, at.pressure)) {
				return;
			}
			heat.kelvin = state.temperature;
			at.moves = !cushion.none();
			at.gives = cushion.none() ? 0.0 : cushion.cushion / (CUSHION_POWER * at.pressure) * pow(cushion.p0 / at.pressure, 1.0 / CUSHION_POWER);
		}
		heat.defined = heat.kelvin > 0.0 && at.pressure >= 0.0;
		contents.over = at.pressure - room;
		if (at.pressure > 0.0) {
			contents.at(table, heat.kelvin, state);
			heat.total_capacity = state.slope; // (at its pressure)
			at.grows = gas * GAS_CONSTANT / at.pressure;
			at.gives += gas * GAS_CONSTANT * heat.kelvin / (at.pressure * at.pressure);
		}
		expanding.by.each([&](size_t g) {
			if (expanding.by[g] != 0.0) {
				double de = 0.0, dk = 0.0;
				const double e = expansion(table, static_cast<int32_t>(g), heat.kelvin, &de), k = compressibility(table, static_cast<int32_t>(g), heat.kelvin, &dk);
				at.grows += expanding.by[g] * (de * (1.0 - k * contents.over) - e * dk * contents.over);
				at.gives += expanding.by[g] * e * k;
			}
		});
	}
	at.over = at.pressure - room + head;
	for (const size_t s : wanted) {
		const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (def.wall) {
			continue;
		}
		if (def.phase == Phase::Gas) {
			at.volume[s] = at.pressure > 0.0 ? GAS_CONSTANT * heat.kelvin / (at.pressure + head) : 0.0;
			continue;
		}
		at.mixing[s] = mixing_partial(def, static_cast<int32_t>(s), mix, mixes);
		const int32_t group = def.phase == Phase::Liquid ? def.liquid : 0;
		at.volume[s] = def.phase == Phase::Solid ? def.molar_volume : (def.molar_volume + at.mixing[s]) * expansion(table, group, heat.kelvin) * (1.0 - compressibility(table, group, heat.kelvin) * at.over);
	}
}

} // namespace

Totals activities(const SpeciesTable &table, std::span<const double> quanta, double pressure_ratio, Heat &heat, std::span<double> ln_activity, std::span<Presence> presence,
		std::span<double> excess_enthalpy, std::span<const size_t> held, std::span<const size_t> wanted, Liquids *strata, Held *at) {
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
	excess::first(table, mix);
	const ExcessHeat own = heat_of(mix);
	heat.total_capacity = heat.capacity + own.capacity;
	heat.kelvin = heat.total_capacity > 0.0 ? T0 + (heat.energy - heat.formation - own.enthalpy) / heat.total_capacity : 0.0;
	heat.defined = heat.total_capacity > 0.0 && heat.kelvin > 0.0;
	if (at != nullptr) {
		stand(table, quanta, held, wanted, own, mix, heat, *at);
	}
	if (!heat.defined) {
		return Totals{ mix.gas, mix.liquid, mix.solvent, mix.dissolved };
	}
	mix.kelvin = heat.kelvin;
	if (at != nullptr) {
		mix.pressure_ratio = (at->pressure + head_of(at->meta)) / P_STANDARD;
	}
	excess::at_kelvin(table, mix);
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

void solution_bend(const SpeciesTable &table, std::span<const double> quanta, double kelvin, std::span<const size_t> held, std::span<const size_t> members, bool excess, const Liquids &strata,
		SolutionBend &out) {
	Mix mix(table.solution().ions.size());
	mix.kelvin = kelvin;
	std::vector<size_t> liquids; // its liquids, as the mixture lists them
	std::vector<ParticleIndex> of; // its particles
	for (const size_t s : held) {
		const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (!(quanta[s] > 0.0) || def.wall) {
			continue;
		}
		if (def.phase == Phase::Liquid) {
			mix.liquid += quanta[s];
			mix.solvent += def.dissolves ? quanta[s] * def.solvent_weight : 0.0;
			mix.add_liquid(def, static_cast<int32_t>(s), quanta[s]);
			liquids.push_back(s);
		} else if (def.phase == Phase::Aqueous) {
			for (const IonCount &ion : def.ions) {
				if (ion.count > 0 && !(mix.particles[static_cast<size_t>(ion.ion)] > 0.0)) {
					of.push_back(static_cast<ParticleIndex>(ion.ion));
				}
			}
			add_particles(def, quanta[s], mix);
		}
	}
	std::sort(of.begin(), of.end());
	excess::Slopes slopes(of, mix.liquid_kinds);
	if (excess) {
		excess::slopes(table, mix, slopes);
	}
	// each member's row among the slopes' (none: a liquid past those the mixture tells apart), its share of each stratum
	const size_t n = members.size();
	const bool apart = strata.count > 1;
	out.strata = apart ? static_cast<size_t>(strata.count) : 1;
	const auto share = [&](size_t p, size_t s) {
		for (size_t q = 0; apart && q < static_cast<size_t>(strata.kinds); ++q) {
			if (static_cast<size_t>(strata.species[q]) == s) {
				return strata.share[p][q];
			}
		}
		return p == 0 ? 1.0 : 0.0;
	};
	size_t solutes = 0; // the stratum what is dissolved is in
	double most = 0.0;
	for (size_t p = 0; p < out.strata; ++p) {
		double in = 0.0;
		for (const size_t s : liquids) {
			const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
			in += def.dissolves ? share(p, s) * quanta[s] * def.solvent_weight : 0.0;
		}
		if (in > most) {
			most = in;
			solutes = p;
		}
	}
	std::vector<const SpeciesDef *> def(n);
	std::vector<size_t> row(n, slopes.size()), particle(n, 0);
	out.d.assign(n * n, 0.0);
	out.e.assign(n * out.strata, 0.0);
	for (size_t i = 0; i < n; ++i) {
		def[i] = &table.species(SpeciesId{ static_cast<int32_t>(members[i]) });
		if (def[i]->phase == Phase::Liquid) {
			for (size_t k = 0; k < slopes.liquids; ++k) {
				row[i] = static_cast<size_t>(mix.liquid_species[k]) == members[i] ? of.size() + k : row[i];
			}
			for (size_t p = 0; p < out.strata; ++p) {
				out.e[i * out.strata + p] = share(p, members[i]);
			}
		} else {
			for (const IonCount &ion : def[i]->ions) {
				if (ion.count > 0) {
					particle[i] = static_cast<size_t>(ion.ion);
				}
			}
			row[i] = static_cast<size_t>(std::lower_bound(of.begin(), of.end(), static_cast<ParticleIndex>(particle[i])) - of.begin());
			out.e[i * out.strata + solutes] = 1.0;
		}
	}
	out.m.assign(out.strata * out.strata, 0.0);
	for (size_t p = 0; p < out.strata; ++p) {
		for (size_t q = 0; q < out.strata; ++q) {
			for (const size_t s : liquids) {
				out.m[p * out.strata + q] += share(p, s) * share(q, s) * quanta[s];
			}
		}
	}
	out.m[solutes * out.strata + solutes] += mix.dissolved;
	// M^-1 E^T, by Gauss and Jordan's (as many as there are strata)
	std::vector<double> m = out.m, into(out.strata * n, 0.0);
	for (size_t p = 0; p < out.strata; ++p) {
		for (size_t i = 0; i < n; ++i) {
			into[p * n + i] = out.e[i * out.strata + p];
		}
	}
	for (size_t p = 0; p < out.strata; ++p) {
		for (size_t q = 0; q < out.strata; ++q) {
			const double by = q == p ? 0.0 : m[q * out.strata + p] / m[p * out.strata + p];
			for (size_t k = 0; k < out.strata && by != 0.0; ++k) {
				m[q * out.strata + k] -= by * m[p * out.strata + k];
			}
			for (size_t i = 0; i < n && by != 0.0; ++i) {
				into[q * n + i] -= by * into[p * n + i];
			}
		}
	}
	for (size_t i = 0; i < n; ++i) {
		const bool li = def[i]->phase == Phase::Liquid;
		const double wi = li && def[i]->dissolves && mix.solvent > 0.0 ? def[i]->solvent_weight / mix.solvent : 0.0;
		for (size_t j = 0; j < n; ++j) {
			const bool lj = def[j]->phase == Phase::Liquid;
			const double wj = lj && def[j]->dissolves && mix.solvent > 0.0 ? def[j]->solvent_weight / mix.solvent : 0.0;
			double h = 0.0; // the ideal part: ln x of a liquid less the solutes' share, ln m of a solute
			if (li && lj) {
				h = (i == j ? 1.0 / quanta[members[i]] : 0.0) - 1.0 / mix.liquid + wi * wj * mix.dissolved;
			} else if (li || lj) {
				h = -(li ? wi : wj);
			} else {
				h = particle[i] == particle[j] ? 1.0 / mix.particles[particle[i]] : 0.0;
			}
			for (size_t p = 0; p < out.strata; ++p) {
				h += out.e[i * out.strata + p] * into[p * n + j] / m[p * out.strata + p];
			}
			out.d[i * n + j] = h + (row[i] < slopes.size() && row[j] < slopes.size() ? slopes.at(row[i], row[j]) : 0.0);
		}
	}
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
		volumes.expanding.by.each([&](size_t g) {
			if (volumes.expanding.by[g] != 0.0) {
				++kinds;
				only = static_cast<int>(g);
			}
		});
		if (kinds <= 1) {
			const double k = volumes.expanding.total() != 0.0 ? compressibility(table, static_cast<int32_t>(only), temperature) : 0.0;
			out.condensed -= (out.condensed - volumes.fixed) * k * (pressure - meta->room);
		} else {
			double squeezed = 0.0;
			volumes.expanding.by.each([&](size_t g) {
				if (volumes.expanding.by[g] != 0.0) {
					squeezed += volumes.expanding.by[g] * expansion(table, static_cast<int32_t>(g), temperature) * compressibility(table, static_cast<int32_t>(g), temperature);
				}
			});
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

double liquid_density(const LiquidDef &liquid, double temperature) {
	return kell_density(liquid.density, liquid.density_b, liquid.density_low, liquid.density_high, temperature, nullptr, nullptr);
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

// (Stage 780, GAME_SPEC §6) a gas's own viscosity, else air's
double species_gas_viscosity(const SpeciesTable &table, SpeciesId species, double temperature) {
	if (!table.has(species) || table.species(species).phase != Phase::Gas) {
		return 0.0;
	}
	const std::array<ViscosityPoint, MAX_GAS_VISCOSITY> &rows = table.species(species).viscosity;
	size_t n = 0;
	while (n < rows.size() && rows[n].kelvin > 0.0) {
		++n;
	}
	if (n == 0) {
		return gas_viscosity(table, temperature);
	}
	if (n == 1 || !(temperature > 0.0)) {
		return rows[0].pascal_seconds;
	}
	size_t i = 1; // the rows [i - 1, i] that T lies between, or the end pair nearest it
	while (i + 1 < n && temperature > rows[i].kelvin) {
		++i;
	}
	const ViscosityPoint &a = rows[i - 1], &b = rows[i];
	if (temperature == b.kelvin) {
		return b.pascal_seconds;
	}
	const double power = log(b.pascal_seconds / a.pascal_seconds) / log(b.kelvin / a.kelvin);
	return a.pascal_seconds * exp(power * log(temperature / a.kelvin));
}

double wilke_viscosity(std::span<const double> amounts, std::span<const double> viscosities, std::span<const double> molar_masses) {
	const size_t n = std::min({ amounts.size(), viscosities.size(), molar_masses.size() });
	const auto in = [&](size_t i) { return amounts[i] > 0.0 && viscosities[i] > 0.0 && molar_masses[i] > 0.0; };
	double out = 0.0;
	for (size_t i = 0; i < n; ++i) {
		if (!in(i)) {
			continue;
		}
		double under = 0.0;
		for (size_t j = 0; j < n; ++j) {
			if (!in(j)) {
				continue;
			}
			const double grow = 1.0 + std::sqrt(viscosities[i] / viscosities[j]) * std::sqrt(std::sqrt(molar_masses[j] / molar_masses[i]));
			under += amounts[j] * grow * grow / std::sqrt(8.0 * (1.0 + molar_masses[i] / molar_masses[j]));
		}
		out += amounts[i] * viscosities[i] / under;
	}
	return out;
}

double gas_viscosity_of(const SpeciesTable &table, std::span<const SpeciesAmount> amounts, double temperature) {
	std::vector<double> mol, mu, mass;
	for (const SpeciesAmount &a : amounts) {
		if (a.amount.quanta > 0 && table.has(a.species) && table.species(a.species).phase == Phase::Gas) {
			mol.push_back(static_cast<double>(a.amount.quanta));
			mu.push_back(species_gas_viscosity(table, a.species, temperature));
			mass.push_back(static_cast<double>(table.molar_mass_ug(a.species)));
		}
	}
	if (mol.size() == 1) { // (one gas: its own, Wilke's rule's exactly)
		return mu[0];
	}
	return wilke_viscosity(mol, mu, mass);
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
	explicit Groups(const SpeciesTable &table) : mol(liquid_groups(table)), volume(liquid_groups(table)) {} // (Stage 575)
	PerLiquid<double> mol, volume;
	int count = 0, only = -1; // how many groups hold any liquid, and the one where it is one
};

Groups groups_of(const SpeciesTable &table, const CellState &cell, bool solutes) {
	Groups g(table);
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
	g.mol.each([&](size_t k_) {
		const int k = static_cast<int>(k_);
		if (g.mol[static_cast<size_t>(k)] > 0.0) {
			++g.count;
			g.only = k;
		}
	});
	if (liquids >= 2 || (aqueous && liquids > 0)) { // (Stage 427) and its volume of mixing: without its solutes, its liquids' alone
		Expanding mixing(table);
		add_mixing(table, cell.amount, solutes, mixing);
		g.mol.each([&](size_t k_) {
			const int k = static_cast<int>(k_);
			g.volume[static_cast<size_t>(k)] += mixing.by[static_cast<size_t>(k)];
		});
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
	g.mol.each([&](size_t k_) {
		const int k = static_cast<int>(k_);
		total += g.mol[static_cast<size_t>(k)];
	});
	g.mol.each([&](size_t k_) {
		const int k = static_cast<int>(k_);
		if (g.mol[static_cast<size_t>(k)] > 0.0) {
			ln += g.mol[static_cast<size_t>(k)] / total * log(liquid_viscosity(table, k, temperature));
		}
	});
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
	g.mol.each([&](size_t k_) {
		const int k = static_cast<int>(k_);
		total += g.mol[static_cast<size_t>(k)] > 0.0 ? g.volume[static_cast<size_t>(k)] : 0.0;
	});
	g.mol.each([&](size_t k_) {
		const int k = static_cast<int>(k_);
		if (g.mol[static_cast<size_t>(k)] > 0.0 && total > 0.0) {
			sigma += g.volume[static_cast<size_t>(k)] / total * liquid_tension(table, k, temperature);
		}
	});
	return sigma;
}

// (Stage 560) the dispersion part of a cell's liquid's tension, N/m: its liquids' by their volumes, as its tension
static double cell_liquid_dispersion(const SpeciesTable &table, const CellState &cell, double temperature) {
	const Groups g = groups_of(table, cell, false);
	double total = 0.0, sum = 0.0;
	g.mol.each([&](size_t k_) {
		const int k = static_cast<int>(k_);
		if (!(g.mol[static_cast<size_t>(k)] > 0.0)) {
			return;
		}
		const LiquidDef *l = liquid_def(table, k);
		const double own = l == nullptr ? table.solution().water_dispersion : l->dispersion;
		const double volume = g.volume[static_cast<size_t>(k)], whole = liquid_tension(table, k, temperature);
		total += volume;
		sum += volume * (own > 0.0 ? std::min(own, whole) : whole);
	});
	return total > 0.0 ? sum / total : 0.0;
}

double tension_between(const SpeciesTable &table, const CellState &a, const CellState &b, double temperature) {
	return emulsion::tension_between(cell_liquid_tension(table, a, temperature), cell_liquid_dispersion(table, a, temperature),
			cell_liquid_tension(table, b, temperature), cell_liquid_dispersion(table, b, temperature));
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
	g.mol.each([&](size_t k_) {
		const int k = static_cast<int>(k_);
		total += g.mol[static_cast<size_t>(k)] > 0.0 ? g.volume[static_cast<size_t>(k)] : 0.0;
	});
	g.mol.each([&](size_t k_) {
		const int k = static_cast<int>(k_);
		if (g.mol[static_cast<size_t>(k)] > 0.0 && total > 0.0) {
			pull += g.volume[static_cast<size_t>(k)] / total * liquid_wetting(table, k, temperature);
		}
	});
	return pull;
}

double cell_liquid_viscosity(const SpeciesTable &table, const CellState &cell, double temperature) {
	return viscosity_of(table, groups_of(table, cell, false), temperature);
}

double liquid_viscosity_of(const SpeciesTable &table, std::span<const SpeciesAmount> amounts, double temperature) {
	Groups g(table);
	for (const SpeciesAmount &a : amounts) {
		const SpeciesDef &def = table.species(a.species);
		if (a.amount.quanta > 0 && def.phase == Phase::Liquid && !def.wall) {
			g.mol[static_cast<size_t>(def.liquid)] += static_cast<double>(a.amount.quanta) * MOL_PER_QUANTUM;
		}
	}
	g.mol.each([&](size_t k_) {
		const int k = static_cast<int>(k_);
		if (g.mol[static_cast<size_t>(k)] > 0.0) {
			++g.count;
			g.only = k;
		}
	});
	return viscosity_of(table, g, temperature);
}

SolventPoint cell_liquid_at(const SpeciesTable &table, const CellState &cell, double temperature) {
	const Groups g = groups_of(table, cell, false);
	if (g.count <= 1) {
		return liquid_at(table, g.count == 1 ? g.only : 0, temperature);
	}
	double total = 0.0;
	g.mol.each([&](size_t k_) {
		const int k = static_cast<int>(k_);
		total += g.volume[static_cast<size_t>(k)];
	});
	SolventPoint out{ temperature };
	g.mol.each([&](size_t k_) {
		const int k = static_cast<int>(k_);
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
	});
	return out;
}

double cell_liquid_volume(const SpeciesTable &table, const CellState &cell, double temperature, bool solutes) {
	const Groups g = groups_of(table, cell, solutes);
	double volume = 0.0;
	g.mol.each([&](size_t k_) {
		const int k = static_cast<int>(k_);
		const double v = g.volume[static_cast<size_t>(k)];
		volume += v != 0.0 ? v * expansion(table, k, temperature) : 0.0;
	});
	return volume;
}

double volume_of_mixing(const SpeciesTable &table, const CellState &cell, double temperature, bool solutes) {
	if (!has_mixing_volume(table, solutes)) {
		return 0.0;
	}
	const MixingVolume v = mixing_volume(table, mix_of(table, cell, NO_EXCESS), solutes);
	double volume = 0.0;
	if (v.any) {
		v.by.each([&](size_t k) { volume += v.by[k] != 0.0 ? v.by[k] * expansion(table, static_cast<int32_t>(k), temperature) : 0.0; });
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
	if (has_mixing_volume(table)) {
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
	if (!has_mixing_volume(table)) {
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
	const bool mixes = has_mixing_volume(table);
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

double ions_held(const SpeciesTable &table, const CellState &cell, double temperature, double volume, double field) {
	double rho = 0.0;
	if (!(temperature > 0.0) || !(field > 0.0) || !liquid_density(table, cell, temperature, rho) || !(rho > 0.0)) {
		return 0.0;
	}
	DriftTerms terms;
	drift_terms(table, cell, temperature, volume, terms);
	const double scale = field / (GAS_CONSTANT * temperature);
	double zc = 0.0, zzc = 0.0;
	for (size_t s = cell.amount.first(); s < cell.amount.size(); s = cell.amount.after(s)) {
		const SpeciesId id{ static_cast<int32_t>(s) };
		const SpeciesDef &d = table.species(id);
		if (cell.amount[s] > 0 && !d.wall && d.phase == Phase::Aqueous && d.charge != 0) {
			const double q = static_cast<double>(cell.amount[s]);
			zc += d.charge * q * (static_cast<double>(table.molar_mass_ug(id)) * 1e-9 - terms.partial[s] * rho) * scale;
			zzc += static_cast<double>(d.charge * d.charge) * q;
		}
	}
	return zzc > 0.0 ? zc / zzc : 0.0;
}

std::vector<double> rest_exponents(const SpeciesTable &table, const CellState &cell, double temperature, double volume, double field, double over, std::vector<double> *factors, const std::vector<char> *slopes, DriftTerms *terms_out,
		std::vector<double> *per_pa) {
	const size_t n = cell.amount.size();
	std::vector<double> sigma(n, 0.0);
	if (factors != nullptr) {
		factors->assign(n, 1.0);
	}
	double rho = 0.0;
	if (!(temperature > 0.0) || !(field > 0.0) || !liquid_density(table, cell, temperature, rho) || !(rho > 0.0)) {
		return sigma;
	}
	DriftTerms terms;
	drift_terms(table, cell, temperature, volume, terms);
	if (terms_out != nullptr) {
		*terms_out = terms;
	}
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
	// (Stage 1041, the fix) the rest is d ln a / dz = -sigma, and a concentration's slope is that over d ln a / d ln c: each
	// species' (a salt's ions' mean activity together, their amounts scaled as one) read a part in a thousand either side
	// of the cell's, c its amount over the solution's volume (which grows with it: d ln c = d ln n (1 - its volume share)).
	// Without it a concentrated salt's rest was too steep: caesium chloride's at 1.7 g/mL 1.51 times. At `over` Pa over
	// its room the potential's slope gains over dv/d ln c, its partial volume's rise (Hearst, Ifft and Vinograd 1961, eq. 8:
	// a rotor's gradient flattened by its pressure)
	const auto scaled = [&](bool ions, size_t one, double by) {
		CellState out = cell;
		for (size_t s = cell.amount.first(); s < n; s = cell.amount.after(s)) {
			const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
			if (ions ? (d.phase == Phase::Aqueous && d.charge != 0) : s == one) {
				out.amount[s] = static_cast<int64_t>(static_cast<double>(cell.amount[s]) * by);
			}
		}
		return out;
	};
	// RT ln a and its pressure's part, over RT, of one species or (ions) the ions' mean by their amounts, in the state x
	// (`per_pa` asked: its pressure's part per pascal apart, the potential straight in the pressure, `pressed`)
	const bool apart = per_pa != nullptr;
	const auto potential = [&](const CellState &x, bool ions, size_t one, double *pressed_out) {
		const SparseCounts &amount = x.amount; // (its mixture of the held amounts: the same sums in the same order)
		const Mix mix = mix_from(table, amount, temperature);
		double sum = 0.0, of = 0.0, by_pa = 0.0;
		for (size_t s = cell.amount.first(); s < n; s = cell.amount.after(s)) {
			const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
			double ln = 0.0;
			if (cell.amount[s] > 0 && (ions ? (d.phase == Phase::Aqueous && d.charge != 0) : s == one) && log_activity(d, static_cast<double>(amount[s]), mix, ln) == Presence::Present) {
				if (apart) {
					by_pa += static_cast<double>(cell.amount[s]) * partial_molar_volume(table, x, SpeciesId{ static_cast<int32_t>(s) }, temperature) / (GAS_CONSTANT * temperature);
					sum += static_cast<double>(cell.amount[s]) * ln;
				} else {
					const double pressed = over != 0.0 ? over * partial_molar_volume(table, x, SpeciesId{ static_cast<int32_t>(s) }, temperature) / (GAS_CONSTANT * temperature) : 0.0;
					sum += static_cast<double>(cell.amount[s]) * (ln + pressed);
				}
				of += static_cast<double>(cell.amount[s]);
			}
		}
		if (pressed_out != nullptr) {
			*pressed_out = of > 0.0 ? by_pa / of : NAN;
		}
		return of > 0.0 ? sum / of : NAN;
	};
	// the factor between two states: the potential's span over ln c's, ln n's (the whole quanta each holds, their mean by
	// amount) less ln V's; a part in a thousand either side, or a hundred quanta of the least where that is more (to 5 %)
	const auto factor_of = [&](bool ions, size_t one, double *pressed_out) {
		double least = 0.0;
		for (size_t s = cell.amount.first(); s < n; s = cell.amount.after(s)) {
			const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
			if (cell.amount[s] > 0 && (ions ? (d.phase == Phase::Aqueous && d.charge != 0) : s == one)) {
				least = least > 0.0 ? std::min(least, static_cast<double>(cell.amount[s])) : static_cast<double>(cell.amount[s]);
			}
		}
		const double eps = least > 0.0 ? std::clamp(100.0 / least, 1e-3, 0.05) : 1e-3;
		const CellState up = scaled(ions, one, 1.0 + eps), down = scaled(ions, one, 1.0 - eps);
		double grown = 0.0, of = 0.0;
		for (size_t s = cell.amount.first(); s < n; s = cell.amount.after(s)) {
			const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
			if (cell.amount[s] > 0 && up.amount[s] > 0 && down.amount[s] > 0 && (ions ? (d.phase == Phase::Aqueous && d.charge != 0) : s == one)) {
				grown += static_cast<double>(cell.amount[s]) * log(static_cast<double>(up.amount[s]) / static_cast<double>(down.amount[s]));
				of += static_cast<double>(cell.amount[s]);
			}
		}
		const double va = cell_liquid_volume(table, up, temperature, true), vb = cell_liquid_volume(table, down, temperature, true);
		const double span = (of > 0.0 ? grown / of : 0.0) - (va > 0.0 && vb > 0.0 ? log(va / vb) : 0.0);
		double pu = 0.0, pd = 0.0;
		const double out = span > 0.0 ? (potential(up, ions, one, &pu) - potential(down, ions, one, &pd)) / span : NAN;
		if (pressed_out != nullptr) {
			*pressed_out = span > 0.0 ? (pu - pd) / span : NAN;
		}
		return out;
	};
	const auto read = [&](size_t s) { return slopes == nullptr || (s < slopes->size() && (*slopes)[s] != 0); };
	bool ions_read = false;
	for (size_t s = cell.amount.first(); s < n && slopes != nullptr && !ions_read; s = cell.amount.after(s)) {
		const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
		ions_read = cell.amount[s] > 0 && d.phase == Phase::Aqueous && d.charge != 0 && read(s);
	}
	ions_read = ions_read || slopes == nullptr;
	double ions_pa = 0.0;
	const double ions_factor = zzc > 0.0 && ions_read ? factor_of(true, 0, &ions_pa) : 0.0;
	if (apart) {
		per_pa->assign(n, 0.0);
	}
	for (size_t s = cell.amount.first(); s < n; s = cell.amount.after(s)) {
		const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
		const bool ion = d.phase == Phase::Aqueous && d.charge != 0;
		if (sigma[s] == 0.0 || cell.amount[s] <= 0 || (ion ? !ions_read : !read(s))) {
			continue;
		}
		double own_pa = 0.0;
		const double factor = d.phase == Phase::Aqueous && d.charge != 0 ? ions_factor : factor_of(false, s, &own_pa);
		if (apart) { // (both parts as they are, NaN where the read failed: its caller's to join at its pressure and judge)
			(*factors)[s] = factor;
			(*per_pa)[s] = d.phase == Phase::Aqueous && d.charge != 0 ? ions_pa : own_pa;
			continue;
		}
		if (factor > 0.05 && factor < 20.0) { // (a factor no solution has: the activity's read failed; left as it was)
			sigma[s] /= factor;
			if (factors != nullptr) {
				(*factors)[s] = factor;
			}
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
bool ion_terms_of(const SpeciesTable &table, const Amounts &amount, double temperature, PerParticle<double> &terms, double *limit,
		PerParticle<double> *limiting) {
	terms.grow(particle_count(table)); // (Stage 575)
	terms.fill(0.0);
	if (limiting != nullptr) {
		limiting->grow(particle_count(table));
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
	if (has_mixing_volume(table)) { // (Stage 427) and its volume of mixing, each group's grown by its own
		const MixingVolume mixing = mixing_volume(table, mix, true);
		if (mixing.any) {
			mixing.by.each([&](size_t k) { volume += mixing.by[k] != 0.0 ? mixing.by[k] * expansion(table, static_cast<int32_t>(k), temperature) : 0.0; });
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

bool ion_terms(const SpeciesTable &table, const CellState &cell, double temperature, PerParticle<double> &terms, double *limit,
		PerParticle<double> *limiting) {
	return ion_terms_of(table, cell.amount, temperature, terms, limit, limiting);
}

bool conductivity(const SpeciesTable &table, const CellState &cell, double temperature, double &kappa, double *limit) {
	PerParticle<double> terms{ unset };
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
	PerParticle<double> terms{ unset };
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
	out.particles.grow(ions.size()); // (Stage 575: as many as its table has)
	out.present.grow(ions.size());
	std::copy_n(mix.particles.begin(), ions.size(), out.particles.begin());
	// (Stage 81) those it has, and its ionic strength
	double ionic = 0.0;
	for (size_t j = 0; j < ions.size(); ++j) {
		if (out.particles[j] != 0.0) {
			out.present[out.present_count++] = static_cast<ParticleIndex>(j);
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

// what a quantum of extent adds, that way, to the sum of z^2 times each particle's quanta and to the solvent's (Stage 1853: the
// liquids that hold what is dissolved, by weight, as cell_mixtures counts what a molality is per: a quantum of dodecane beside
// two of water let those two hold three quanta's ions)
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
			d_liquid += def.dissolves ? way * t.nu * def.solvent_weight : 0.0;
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

double liquid_freed(const SpeciesTable &table, std::span<const Term> terms) {
	double d_charges = 0.0, d_liquid = 0.0;
	range_steps(table, terms, true, d_charges, d_liquid);
	return d_liquid - 0.5 * SOLVENT_MOL_PER_UNIT * d_charges / MOST_IONIC_STRENGTH;
}

int64_t within_range(const SpeciesTable &table, const CellMixtures &mixtures, std::span<const Term> terms, bool forward, int64_t most) {
	if (most <= 0 || mixtures.ionic > MOST_IONIC_STRENGTH) {
		return most;
	}
	const std::vector<IonDef> &ions = table.solution().ions;
	// sum of z^2 times each particle's quanta, and the solvent's: now, and what a quantum of extent adds
	double charges = 0.0, liquid = mixtures.solvent;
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
		ln -= 0.5 * charge * charge * excess::debye_huckel_by_ionic(table, ionic, kelvin);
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
	out.expanding.by.grow(liquid_groups(table)); // (Stage 575)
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
	Expanding expanding(table);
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
		expanding.by.each([&](size_t g) {
			if (expanding.by[g] != 0.0) { // (Stage 99: squeezed by its own compressibility)
				const double squeezed = 1.0 - compressibility(table, static_cast<int32_t>(g), temperature) * (pressure - room);
				takes += expanding.by[g] * expansion(table, static_cast<int32_t>(g), temperature) * squeezed;
			}
		});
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
	Expanding expanding(table);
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
		expanding.by.each([&](size_t g) {
			if (expanding.by[g] != 0.0) {
				double grows = 0.0, dk = 0.0; // (Stage 99: its own compressibility)
				const double e = expansion(table, static_cast<int32_t>(g), temperature, &grows);
				const double k = compressibility(table, static_cast<int32_t>(g), temperature, &dk), q = over - k * half;
				held += expanding.by[g] * (e * q - temperature * (grows * q - e * dk * half));
			}
		});
		joule += held;
	}
	return joule;
}

double heat_unread(const SpeciesTable &table, const CellState &cell, double temperature, const CellMeta *meta) {
	if (is_sealed(meta) || is_pressed(meta)) {
		return 0.0;
	}
	double sum = 0.0, lost = 0.0; // the sum, and what its rounding left out (Neumaier)
	const auto add = [&](double x) {
		const double next = sum + x;
		lost += std::fabs(sum) >= std::fabs(x) ? (sum - next) + x : (x - next) + sum;
		sum = next;
	};
	const auto add_product = [&](double a, double b) { // whole: the product and its own rounding
		const double p = a * b;
		add(p);
		add(std::fma(a, b, -p));
	};
	// in pJ (an amount's quantum times J/mol), so that every amount and the energy are whole numbers
	constexpr double PJ_PER_QUANTUM = 1000.0;
	const auto high = static_cast<double>(cell.energy / 1048576 * 1048576), low = static_cast<double>(cell.energy % 1048576);
	add_product(high, PJ_PER_QUANTUM);
	add_product(low, PJ_PER_QUANTUM);
	for (size_t s = cell.amount.first(); s < cell.amount.size(); s = cell.amount.after(s)) {
		if (cell.amount[s] == 0) {
			continue;
		}
		const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (!def.has_thermo) {
			return 0.0;
		}
		const auto n = static_cast<double>(cell.amount[s]);
		add_product(-n, def.hf);
		add_product(-n, def.cp * (temperature - T0));
	}
	const ExcessHeat excess = excess_heat(table, cell.amount);
	add(-(excess.enthalpy + excess.capacity * (temperature - T0)) / MOL_PER_QUANTUM);
	return (sum + lost) * MOL_PER_QUANTUM;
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
		const ExcessHeat heat = heat_of(mix);
		total += (heat.enthalpy + heat.capacity * (temperature - T0)) / temperature;
	}
	const double over = over_room(meta, mix.pressure_ratio, false); // (Stage 428: its entropy without its head)
	if (over != 0.0) { // - V_l' (p - k p^2 / 2) + V_l k' p^2 / 2: its liquids at a pressure off the room's (Stages 67 and 88)
		const Expanding expanding = volumes_of(table, cell).expanding;
		double held = 0.0;
		expanding.by.each([&](size_t g) { // (Stage 108: each liquid by its own expansion; Stage 99: and compressibility)
			if (expanding.by[g] != 0.0) {
				double grows = 0.0, dk = 0.0;
				const double e = expansion(table, static_cast<int32_t>(g), temperature, &grows);
				const double k = compressibility(table, static_cast<int32_t>(g), temperature, &dk);
				held += expanding.by[g] * (grows * (over - 0.5 * k * over * over) - e * dk * 0.5 * over * over);
			}
		});
		total -= held;
	}
	return total;
}

double head_potential(const SpeciesTable &table, const CellState &was, const CellState &is, double temperature, const CellMeta *meta) {
	const double head = head_of(meta);
	if (head == 0.0) {
		return 0.0;
	}
	// its pressure without its head: a sealed vessel's layer at its own, an open one at its room's (as entropy's)
	const double ratio = is_pressed(meta) ? pressed_ratio(table, is, *meta, temperature, false) : meta->room / P_STANDARD;
	const double over = over_room(meta, ratio, false), of_gas = GAS_CONSTANT * temperature * log(1.0 + head / (ratio * P_STANDARD));
	std::vector<size_t> there; // what changed
	for (size_t s = 0; s < is.amount.size(); ++s) {
		if (is.amount[s] != was.amount[s]) {
			there.push_back(s);
		}
	}
	const std::vector<double> mixing = mixing_partials(table, is, there);
	double total = 0.0;
	for (const size_t s : there) {
		const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
		const double n = static_cast<double>(is.amount[s] - was.amount[s]) * MOL_PER_QUANTUM;
		total += n * (def.phase == Phase::Gas ? of_gas : potential_over(table, def, temperature, over + head, mixing[s]) - potential_over(table, def, temperature, over, mixing[s]));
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
	const MixingVolume of_mixing = over != 0.0 && has_mixing_volume(table) ? mixing_volume(table, mix, true) : MixingVolume{};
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

AffinityProbe::AffinityProbe(const SpeciesTable &table, const CellState &cell, std::span<const Term> terms, const Thermal &thermal, const CellMeta *meta, const CellMixtures &mix,
		ExcessRest *rest) :
		rest_(rest) {
	// (Stage 575) as many as its table has (where it has more than are held in place)
	const size_t particles = particle_count(table), groups = liquid_groups(table);
	particles_.grow(particles);
	particles_step_.grow(particles);
	ions_.grow(particles);
	expanding_.by.grow(groups);
	expanding_step_.by.grow(groups);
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
	if ((is_sealed(meta) || is_pressed(meta) || head_of(meta) != 0.0) && has_mixing_volume(table)) { // (Stage 428: or a head)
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
		if (k == liquid_kinds_ && liquid_kinds_ < LIQUID_KINDS) {
			liquid_species_[static_cast<size_t>(liquid_kinds_++)] = index;
		}
		if (k < liquid_kinds_) {
			liquid_amount_step_[static_cast<size_t>(k)] += parts_[i].nu;
		}
	}
	// (Stage 64) the particles the cell has or the reaction makes or uses, and the pairs among them: at() reads no other.
	// (Stage 81) the cell's from its mixtures' list, the reaction's beside them, merged in ascending order: not a pass
	// over every particle of the table
	PerParticle<bool> listed(particles);
	std::array<ParticleIndex, MAX_TERMS * MAX_IONS> own{};
	size_t own_count = 0;
	for (size_t i = 0; i < count_; ++i) {
		for (const IonCount &ion : parts_[i].def->ions) {
			if (ion.count <= 0) {
				break;
			}
			if (!listed[static_cast<size_t>(ion.ion)]) {
				listed[static_cast<size_t>(ion.ion)] = true;
				own[own_count++] = static_cast<ParticleIndex>(ion.ion);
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
		ions_[ion_count_++] = static_cast<ParticleIndex>(j);
		listed[j] = true;
	}
	// (Stage 75) every pair only when its own pairs overflow the list, not when the table's would: a table past 64
	// pairs keeps its probes sparse
	all_pairs_ = !excess::pairs_among(table, listed, pairs_, pair_count_);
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

// (Stage 1053) a kept solution: what it was worked out of, each value's bits, and what came of it
struct ExcessRest::Entry {
	const SpeciesTable *table = nullptr;
	std::vector<uint64_t> key;
	Mix mix{ 0 };
};

ExcessRest::ExcessRest() = default;
ExcessRest::ExcessRest(ExcessRest &&) noexcept = default;
ExcessRest &ExcessRest::operator=(ExcessRest &&) noexcept = default;
ExcessRest::~ExcessRest() = default;

void ExcessRest::clear() {
	entries_.clear();
	next_ = 0;
}

namespace {

constexpr size_t RESTS_KEPT = 4; // (a cell's few solutions a step: as it began, as it ended, a trial between)

} // namespace

bool AffinityProbe::at(double extent, double &a) const {
	if (!defined_) {
		return false;
	}
	const auto clamp = [](double v) { return v > 0.0 ? v : 0.0; };
	// (Stage 341) the amounts first, then the excess at 25 °C and its heat: what the extent's temperature holds
	// (Stage 64) the listed particles alone: every other is nought before and after, and adds nought
	Mix mix(ions_.data(), ion_count_, particle_count(*table_));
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
	// (Stage 1053) at no extent, kept: worked out below with the temperature, once for every probe of the same solution
	const bool kept = extent == 0.0 && rest_ != nullptr;
	if (!kept) {
		excess::first(*table_, mix, listed);
	}
	// what the excess's heat has moved by from the cell's own (thermal_state's), J and J/K (none at no extent)
	const ExcessHeat own = kept ? ExcessHeat{} : heat_of(mix);
	const double excess_step = extent == 0.0 ? 0.0 : own.enthalpy - excess_;
	const double excess_capacity_step = extent == 0.0 ? 0.0 : own.capacity - excess_capacity_;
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
	if (kept) {
		// what it reads, each value's bits: its particles listed and their amounts, its mixtures, its liquids, its pairs,
		// its temperature
		std::vector<uint64_t> key;
		key.reserve(16 + 2 * ion_count_ + pair_count_ + 3 * LIQUID_KINDS);
		const auto bits = [&](double v) { key.push_back(std::bit_cast<uint64_t>(v)); };
		key.push_back(all_pairs_ ? 1 : 0);
		key.push_back(ion_count_);
		for (size_t k = 0; k < ion_count_; ++k) {
			key.push_back(ions_[k]);
			bits(mix.particles[ions_[k]]);
		}
		key.push_back(pair_count_);
		for (size_t k = 0; k < pair_count_ && !all_pairs_; ++k) {
			key.push_back(pairs_[k]);
		}
		bits(mix.gas);
		bits(mix.liquid);
		bits(mix.solvent);
		bits(mix.dissolved);
		key.push_back(static_cast<uint64_t>(mix.liquid_kinds));
		for (int k = 0; k < mix.liquid_kinds; ++k) {
			key.push_back(static_cast<uint64_t>(static_cast<uint32_t>(mix.liquid_species[static_cast<size_t>(k)])));
			bits(mix.liquid_amount[static_cast<size_t>(k)]);
		}
		bits(temperature);
		const ExcessRest::Entry *found = nullptr;
		for (const auto &e : rest_->entries_) {
			if (e->table == table_ && e->key == key) {
				found = e.get();
				break;
			}
		}
		if (found != nullptr) {
			mix = found->mix;
			++rest_->hits;
		} else {
			excess::first(*table_, mix, listed);
			mix.kelvin = temperature; // (Stage 341: the excess at the extent's temperature)
			excess::at_kelvin(*table_, mix, listed);
			++rest_->misses;
			if (rest_->entries_.size() < RESTS_KEPT) {
				rest_->entries_.push_back(std::make_unique<ExcessRest::Entry>());
			}
			ExcessRest::Entry &e = rest_->entries_.size() < RESTS_KEPT || rest_->next_ >= rest_->entries_.size() ? *rest_->entries_.back() : *rest_->entries_[rest_->next_];
			if (rest_->entries_.size() == RESTS_KEPT) {
				rest_->next_ = (rest_->next_ + 1) % RESTS_KEPT;
			}
			e.table = table_;
			e.key = std::move(key);
			e.mix = mix;
		}
	} else {
		mix.kelvin = temperature; // (Stage 341: the excess at the extent's temperature)
		excess::at_kelvin(*table_, mix, listed);
	}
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
