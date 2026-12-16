// (Stage 95, GAME_SPEC §6, Tubes) A tube's own pass, each step before it settles: what lies along its row put in
// order. Alike neighbours are one slug (the column's measure of alike; two gases; a gas and a void); the slugs are
// packed from the row's second cell on, so each end's cell is free for what comes in unlike the end slug; a slug that
// holds a gas (or a void) and a liquid parts into two, the gas at its higher end. And a liquid's highest point under
// what it can stand (the pressure its fast equilibria would make gas of it at; nought, with none): where that point
// is its end against a gas or a void standing lower, a bore's length of it is put with that gas, whose fast
// equilibrium then brings the gas to the liquid's own vapour pressure (a liquid evaporates into what lies over it);
// elsewhere (the top of an arch, a closed end) the part its own weight takes under it is split off as a slug of its
// own, which then boils, or stands at nought with a void. One parting a tube a step.
#include "chem/math.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace chem {

namespace {

constexpr double GRAVITY = STANDARD_GRAVITY; // m/s^2: what joins vessels reads standard gravity (Stage 420)
constexpr double LEAST = 1.0; // Pa: a void's (as the closure's)

struct Kinds {
	bool gas = false, condensed = false;
};

Kinds kinds_of(const SpeciesTable &table, const CellState &state) {
	Kinds out;
	for (size_t s = state.amount.first(); s < state.amount.size(); s = state.amount.after(s)) {
		if (state.amount[s] > 0) {
			(table.species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Gas ? out.gas : out.condensed) = true;
		}
	}
	return out;
}

// a cell's amounts of one kind (a gas, or what is not), or all of them
std::vector<SpeciesAmount> amounts_of(const SpeciesTable &table, const CellState &state, int kind, double share = 1.0) {
	std::vector<SpeciesAmount> out;
	for (size_t s = state.amount.first(); s < state.amount.size(); s = state.amount.after(s)) {
		const SpeciesId species{ static_cast<int32_t>(s) };
		const bool gas = table.species(species).phase == Phase::Gas;
		if (state.amount[s] <= 0 || (kind == 0 && !gas) || (kind == 1 && gas)) {
			continue;
		}
		const int64_t n = share >= 1.0 ? state.amount[s] : std::min(state.amount[s], static_cast<int64_t>(static_cast<double>(state.amount[s]) * share));
		if (n > 0) {
			out.push_back(SpeciesAmount{ species, Amount{ n } });
		}
	}
	return out;
}

CellState state_of(const SpeciesTable &table, std::span<const SpeciesAmount> amounts) {
	const auto species = static_cast<size_t>(table.species_count());
	CellState out{ std::vector<int64_t>(species, 0), 0, std::vector<int64_t>(species, 0) };
	for (const SpeciesAmount &a : amounts) {
		out.amount[static_cast<size_t>(a.species.index)] = a.amount.quanta;
	}
	return out;
}

} // namespace

// The pressure under which the cell's fast equilibria would make gas of what it holds, Pa: for each that makes one
// gas of what is not gas (a liquid's boiling, a dissolved gas's leaving), that gas's pressure at equilibrium with the
// cell at this temperature, P_atm e^(A / (nu R T)), A its affinity with the gas at the room's pressure; their sum.
// (Stage 256) No more than what it holds can make in `space` (m^3; none: no bound), all of it gone to gas: a trace
// (a few quanta of water a humid room's film carried into a barometer's mercury) makes no void of its vapour.
double Simulation::boil_pressure(CellId cell, double kelvin, double space) const {
	const SpeciesTable &table = world_.species();
	const CellState &state = world_.snapshot_cell(cell);
	double sum = 0.0;
	for (const Reaction &r : equilibria_) {
		SpeciesId gas{};
		int32_t nu = 0;
		bool fits = true;
		for (const Term &term : r.terms()) {
			if (table.species(term.species).phase == Phase::Gas) {
				fits = fits && gas.index < 0;
				gas = term.species;
				nu = term.nu;
			}
		}
		if (!fits || gas.index < 0 || nu == 0) {
			continue;
		}
		bool present = true; // what the gas is made of
		double most = std::numeric_limits<double>::infinity(); // (Stage 256) the most of the gas it can make, mol
		for (const Term &term : r.terms()) {
			if (!(term.species == gas) && (term.nu > 0) != (nu > 0)) {
				const int64_t held = state.amount[static_cast<size_t>(term.species.index)];
				present = present && held > 0;
				most = std::min(most, static_cast<double>(held) * MOL_PER_QUANTUM * static_cast<double>(nu < 0 ? -nu : nu) / static_cast<double>(term.nu < 0 ? -term.nu : term.nu));
			}
		}
		if (!present) {
			continue;
		}
		CellState trial = state;
		trial.amount[static_cast<size_t>(gas.index)] += 1000000; // (its only gas, at the room's pressure)
		bool defined = false;
		const double a = affinity(table, trial, r.terms(), kelvin, defined, &world_.open_meta());
		if (!defined || a - a != 0.0) {
			continue;
		}
		const double at = world_.room_pressure() * exp(a / (static_cast<double>(nu) * GAS_CONSTANT * kelvin)); // (Stage 101: the affinity's, of a cell open to the room)
		sum += space > 0.0 ? std::min(at, most * GAS_CONSTANT * kelvin / space) : at;
	}
	return sum;
}

// At the step's start: the conductance along each run between two neighbouring cells that hold a liquid, k A over
// the distance between their slugs' middles (the solvent's conductivity, as between a column's layers); none else.
void Simulation::configure_tubes() {
	const SpeciesTable &table = world_.species();
	for (size_t index = 0; index < world_.tubes().size(); ++index) {
		const Tube tube = world_.tubes()[index];
		if (tube.off) {
			continue; // (Stage 97: taken off)
		}
		const double section = tube.section();
		std::vector<double> middle(tube.cells.size(), -1.0);
		double at = 0.0;
		for (size_t k = 0; k < tube.cells.size(); ++k) {
			const double volume = world_.meta(tube.cells[k]).volume;
			if (volume > 0.0 && kinds_of(table, world_.snapshot_cell(tube.cells[k])).condensed) {
				middle[k] = at + 0.5 * volume / section;
			}
			at += volume / section;
		}
		for (size_t k = 0; k + 1 < tube.cells.size(); ++k) {
			double g = 0.0;
			if (middle[k] >= 0.0 && middle[k + 1] > middle[k]) {
				const Thermal ta = thermal(tube.cells[k]), tb = thermal(tube.cells[k + 1]);
				if (ta.defined && tb.defined) {
					g = solvent_at(table, 0.5 * (ta.temperature + tb.temperature)).k * section / (middle[k + 1] - middle[k]);
				}
			}
			if (world_.edges()[static_cast<size_t>(tube.runs[k].index)].conductance != g) {
				world_.set_conductance(tube.runs[k], g);
			}
		}
	}
}

void Simulation::tend_tubes() {
	const Process was = process_;
	process_ = Process::Column;
	for (size_t t = 0; t < world_.tubes().size(); ++t) {
		if (world_.tubes()[t].off || world_.tubes()[t].gel || held_off(Process::Column, world_.tubes()[t])) {
			continue; // (Stage 97: taken off; Stage 110: a gel holds its slug where it is; Stage 266: held off)
		}
		tend_tube(static_cast<int>(t));
		sweep_tube(static_cast<int>(t));
	}
	process_ = was;
}

void Simulation::sweep_tube(int index) {
	const Tube tube = world_.tubes()[static_cast<size_t>(index)];
	const size_t cells = tube.cells.size();
	const auto slug = [&](size_t k) {
		const CellState &s = world_.snapshot_cell(tube.cells[k]);
		return world_.meta(tube.cells[k]).volume > 0.0 || std::any_of(s.amount.begin(), s.amount.end(), [](int64_t a) { return a != 0; });
	};
	const Process was = process_;
	process_ = Process::Work;
	for (size_t k = 0; k < cells; ++k) {
		const int64_t left = world_.snapshot_cell(tube.cells[k]).energy;
		if (left == 0 || slug(k)) {
			continue;
		}
		// the nearest slug, either way along the row
		size_t to = cells;
		for (size_t reach = 1; reach < cells && to == cells; ++reach) {
			if (k + reach < cells && slug(k + reach)) {
				to = k + reach;
			} else if (k >= reach && slug(k - reach)) {
				to = k - reach;
			}
		}
		for (size_t at = k; to < cells && at != to;) {
			const size_t next = at < to ? at + 1 : at - 1;
			const Refusal refused = work(tube.runs[std::min(at, next)], tube.cells[at], Energy{ left });
			CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
			at = next;
		}
	}
	process_ = was;
}

void Simulation::tend_tube(int index) {
	const SpeciesTable &table = world_.species();
	const Tube tube = world_.tubes()[static_cast<size_t>(index)];
	const size_t cells = tube.cells.size();
	const double section = tube.section();
	const auto holds = [&](size_t k) {
		const CellState &s = world_.snapshot_cell(tube.cells[k]);
		return std::any_of(s.amount.begin(), s.amount.end(), [](int64_t a) { return a != 0; });
	};
	const auto span = [&](size_t k) { return world_.meta(tube.cells[k]).volume; };
	const auto is_slug = [&](size_t k) { return span(k) > 0.0 || holds(k); };
	const auto resize = [&](size_t k, double volume) {
		const Refusal refused = world_.resize_slug(tube.cells[k], std::max(volume, 0.0));
		CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
		thermal_valid_[static_cast<size_t>(tube.cells[k].index)] = 0;
	};
	// amounts and energy from one cell of the row to another, run by run (energy alone: as work)
	const auto carry = [&](size_t from, size_t to, std::span<const SpeciesAmount> amounts, Energy energy) {
		for (size_t at = from; at != to;) {
			const size_t next = at < to ? at + 1 : at - 1;
			const EdgeId run = tube.runs[std::min(at, next)];
			const Refusal refused = amounts.empty() ? (energy.quanta != 0 ? work(run, tube.cells[at], energy) : Refusal::None) : transfer(run, tube.cells[at], amounts, energy);
			CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
			at = next;
		}
	};
	// all a cell holds and its span into another (one with neither), or onto what that one holds
	const auto move_all = [&](size_t from, size_t to) {
		const CellState state = world_.snapshot_cell(tube.cells[from]);
		const double volume = span(from);
		carry(from, to, amounts_of(table, state, 2), Energy{ state.energy });
		resize(to, span(to) + volume);
		resize(from, 0.0);
	};
	// no plug is shorter than half its bore: less liquid than that in a gas is a droplet, less gas in a liquid a bubble,
	// and it rides in its neighbour until there is enough of it to bridge the bore
	const double trace = 0.5 * tube.bore * section;
	// what a slug is: nothing (a void), a gas, a liquid (with no more than a trace of gas), or both
	enum class Is { Void, Gas, Liquid, Mixed };
	struct Info {
		Is is = Is::Void;
		double kelvin = T0, pressure = LEAST, condensed = 0.0, free = 0.0; // K, Pa; what its liquids and solids take, and the rest of its span, m^3
		bool gas = false;
		bool full = false; // a liquid with no bubble to speak of
	};
	const auto info = [&](size_t k) {
		Info out;
		out.free = span(k);
		const CellState &state = world_.snapshot_cell(tube.cells[k]);
		const Kinds kinds = kinds_of(table, state);
		if (!kinds.gas && !kinds.condensed) {
			return out;
		}
		const Thermal t = thermal(tube.cells[k]);
		out.kelvin = t.defined && t.temperature > 0.0 ? t.temperature : T0;
		out.pressure = t.defined ? std::max(t.pressure, LEAST) : LEAST;
		out.gas = kinds.gas;
		if (!kinds.condensed) {
			out.is = Is::Gas;
			return out;
		}
		out.condensed = held_at(table, content_of(table, amounts_of(table, state, 1)), out.kelvin, out.pressure, world_.room_pressure()).volume;
		out.free = span(k) - out.condensed;
		// (a droplet in a gas rides in it; so does a bubble, or a void's worth of it, in a liquid)
		out.is = out.condensed < trace && kinds.gas ? Is::Gas : out.free > trace ? Is::Mixed : Is::Liquid;
		out.full = out.is == Is::Liquid && !(out.free > 1e-6 * span(k));
		return out;
	};
	std::vector<size_t> slugs;
	for (size_t k = 0; k < cells; ++k) {
		if (is_slug(k)) {
			slugs.push_back(k);
		}
	}
	if (slugs.empty()) {
		return;
	}
	// alike neighbours are one slug
	for (size_t i = 0; i + 1 < slugs.size();) {
		const size_t a = slugs[i], b = slugs[i + 1];
		const Info ia = info(a), ib = info(b);
		const auto open = [](Is is) { return is == Is::Void || is == Is::Gas; };
		bool alike = false;
		if (open(ia.is) && open(ib.is)) {
			alike = true; // two gases, two voids, a gas and a void
		} else if (ia.full && ib.full) { // (a liquid with a bubble in it, growing or going, is left to it)
			alike = slugs_alike(table, world_.snapshot_cell(tube.cells[a]), ia.kelvin, world_.snapshot_cell(tube.cells[b]), ib.kelvin);
		} // (a slug of two phases is parted first)
		if (alike) {
			move_all(b, a);
			slugs.erase(slugs.begin() + static_cast<std::ptrdiff_t>(i) + 1);
		} else {
			++i;
		}
	}
	// a slug shorter than half its bore (the first of what came in at an end, where little came) is no slug of its
	// own: it rides in its neighbour, unlike or not, until there is enough of it to part
	for (size_t i = 0; i < slugs.size() && slugs.size() > 1;) {
		if (span(slugs[i]) < trace) {
			move_all(slugs[i], slugs[i > 0 ? i - 1 : i + 1]);
			slugs.erase(slugs.begin() + static_cast<std::ptrdiff_t>(i));
		} else {
			++i;
		}
	}
	// packed from the row's second cell on: each end's cell free (where the row has the cells for it)
	const size_t count = slugs.size();
	if (count + 2 <= cells) {
		for (size_t i = 0; i < count; ++i) { // toward the end a
			if (slugs[i] > i + 1) {
				move_all(slugs[i], i + 1);
				slugs[i] = i + 1;
			}
		}
		for (size_t i = count; i-- > 0;) { // toward the end b
			if (slugs[i] < i + 1) {
				move_all(slugs[i], i + 1);
				slugs[i] = i + 1;
			}
		}
	}
	// one parting: room made after the slug by moving those beyond it along
	const auto make_room = [&](size_t i, size_t more) {
		if (slugs.back() + more >= cells) {
			return false;
		}
		for (size_t j = slugs.size(); j-- > i + 1;) {
			move_all(slugs[j], slugs[j] + more);
			slugs[j] += more;
		}
		return true;
	};
	// a share of all a cell holds, with that share of its span, into the next cell along (b's way, or a's)
	const auto send = [&](size_t source, size_t to, double share) {
		const CellState now = world_.snapshot_cell(tube.cells[source]);
		std::vector<SpeciesAmount> amounts = amounts_of(table, now, 2, share);
		neutral_part(table, amounts);
		const double moved = span(source) * share;
		carry(source, to, amounts, Energy{ std::llround(static_cast<double>(now.energy) * share) });
		resize(to, span(to) + moved);
		resize(source, span(source) - moved);
	};
	// (Stage 98, GAME_SPEC §6: the lighter passing the heavier) In a bore wide enough, a liquid that lies over a gas (or a
	// void) along the tube's rise falls through it, down the wall about the gas's nose, as fast as a long bubble rises
	// there (bubble_rise): that much of the liquid goes in with the gas under it, and the parting below puts it under
	// the gas as a slug of its own. Gravity gives it its fall, from the interface to the gas's lower end, as heat where
	// it lands (Z1). In a bore that holds its bubble (the game's 4 mm of water) nothing moves: as before, to the bit.
	{
		for (size_t i = 0; i + 1 < slugs.size(); ++i) {
			double along = 0.0; // where the interface lies (anew each time: what fell before it moved those before)
			for (size_t j = 0; j <= i; ++j) {
				along += span(slugs[j]) / section;
			}
			const double rise = tube.path.tangent(along).z; // above 0: the slug after the interface lies the higher
			if (rise == 0.0) {
				continue;
			}
			const size_t upper = rise > 0.0 ? slugs[i + 1] : slugs[i], lower = rise > 0.0 ? slugs[i] : slugs[i + 1];
			const Info heavy = info(upper), light = info(lower);
			if ((heavy.is != Is::Liquid && heavy.is != Is::Mixed) || (light.is != Is::Gas && light.is != Is::Void) || !(heavy.condensed > 0.0) || !(span(upper) > 0.0)) {
				continue;
			}
			double density = 0.0;
			if (!liquid_density(table, world_.snapshot_cell(tube.cells[upper]), heavy.kelvin, density) || !(density > 0.0)) {
				continue;
			}
			// (Stage 99: the liquid's own viscosity and surface tension; water's as before, to the bit)
			const CellState &falling = world_.snapshot_cell(tube.cells[upper]);
			const double speed = bubble_rise(tube.bore, rise, density, 0.0, cell_liquid_viscosity(table, falling, heavy.kelvin), cell_liquid_tension(table, falling, heavy.kelvin));
			const double falls = std::min(speed * section * step_seconds_, heavy.condensed);
			if (!(falls > 0.0)) {
				continue;
			}
			// how far: from the interface to the lighter slug's far end, where it is the lower (the parting's place for it)
			const double far = rise > 0.0 ? along - span(lower) / section : along + span(lower) / section;
			const double fall = std::max(0.0, tube.path.height(along) - tube.path.height(far));
			const double kg = density * falls;
			send(upper, lower, std::min(1.0, falls / span(upper)));
			Fell row;
			row.tube = index;
			row.cell = tube.cells[lower];
			row.kg = kg;
			row.fall = fall;
			row.weight = std::llround(kg * GRAVITY * fall / JOULE_PER_QUANTUM);
			if (row.weight != 0) {
				const EdgeId gravity = world_.gravity_edge(row.cell);
				const Refusal weighed = gravity.index >= 0 ? transfer(gravity, world_.gravity_cell(), {}, Energy{ row.weight }) : Refusal::UnknownEdge;
				CHEM_ASSERT(weighed == Refusal::None, refusal_text(weighed));
			}
			fell_.push_back(row);
		}
	}
	double at = 0.0;
	for (size_t i = 0; i < slugs.size(); ++i) {
		const size_t k = slugs[i];
		const CellId cell = tube.cells[k];
		const double volume = span(k), from = at, to = at + volume / section;
		at = to;
		const Info is = info(k);
		if (!(volume > 0.0) || (is.is != Is::Mixed && is.is != Is::Liquid)) {
			continue;
		}
		const CellState state = world_.snapshot_cell(cell);
		if (is.is == Is::Mixed) {
			// a gas (or a void) and a liquid: two slugs, the gas at the higher end
			if (!(is.condensed > 0.0) || !make_room(i, 1)) {
				continue;
			}
			std::vector<SpeciesAmount> gas = amounts_of(table, state, 0), condensed = amounts_of(table, state, 1);
			// (Stage 99) a gas that would stand under a pascal alone in that room (mercury's vapour at 25 C: a quarter of
			// one) is nothing, to the closure and here (LEAST): it stays with its liquid, where its own equilibrium takes it
			// back, and the room is parted off a void. Parted off, a few quanta of it stood in a cell whose energy is a
			// void's to a pascal of its volume, more than all the heat they hold: no temperature (T3).
			double gas_mol = 0.0;
			for (const SpeciesAmount &a : gas) {
				gas_mol += static_cast<double>(a.amount.quanta) * MOL_PER_QUANTUM;
			}
			if (!gas.empty() && !(gas_mol * GAS_CONSTANT * is.kelvin > LEAST * is.free)) {
				condensed = amounts_of(table, state, 2);
				gas.clear();
			}
			double gas_joule = (world_.room_pressure() - is.pressure) * is.free; // a void's: E = (P_room - P) V
			if (!gas.empty()) {
				CellMeta alone;
				alone.room = world_.room_pressure();
				alone.rigid = true;
				alone.sealed = true;
				alone.volume = is.free;
				if (!energy_at(table, state_of(table, gas), &alone, is.kelvin, gas_joule)) {
					continue;
				}
			}
			const Energy gas_energy{ std::llround(gas_joule / JOULE_PER_QUANTUM) };
			if (tube.path.height(to) >= tube.path.height(from)) {
				carry(k, k + 1, gas, gas_energy);
				resize(k + 1, is.free);
				resize(k, is.condensed);
			} else {
				carry(k, k + 1, condensed, Energy{ state.energy - gas_energy.quanta });
				resize(k + 1, is.condensed);
				resize(k, is.free);
			}
			return;
		}
		// a liquid: its highest point against what it can stand there
		const double length = to - from, middle = 0.5 * (from + to);
		double density = 0.0;
		if (!liquid_density(table, state, is.kelvin, density) || !(density > 0.0) || !(length > 2.0 * tube.bore)) {
			continue;
		}
		double top_at = middle;
		const double top = tube.path.highest(from, to, &top_at), z = tube.path.height(middle);
		// (what its fast equilibria would make gas of it under, less the little its own pressure adds to it, and a pascal)
		const int beside = top_at >= to - 1e-9 * length && i + 1 < slugs.size() ? 1 : top_at <= from + 1e-9 * length && i > 0 ? -1 : 0;
		// (Stage 256) what it holds can make no more gas than fills a bore's length of the tube and the gas or void its
		// top stands against: a trace (a humid room's film carried into a barometer's mercury) makes no vapour to speak
		// of in a barometer's void
		double space = tube.section() * tube.bore;
		if (beside != 0) {
			const Info over = info(slugs[static_cast<size_t>(static_cast<int>(i) + beside)]);
			space += over.is == Is::Gas || over.is == Is::Void ? over.free : 0.0;
		}
		const double limit = std::max(boil_pressure(cell, is.kelvin, space), LEAST), stands = limit * (1.0 - 2e-3) - 1.0;
		if (beside != 0) {
			const size_t other = slugs[static_cast<size_t>(static_cast<int>(i) + beside)];
			const Info over = info(other);
			if (over.is == Is::Gas || over.is == Is::Void) {
				// its top is its end against a gas or a void: at that one's pressure. Under what the liquid can stand, a
				// bore's length of the liquid goes in with it: one cell, whose fast equilibrium makes the gas the liquid's
				// own vapour (a liquid evaporates into what lies over it); it is parted again the step after. (Stage 116) A
				// bore's length each sixtieth of a second: the step's share of it, so a short step evaporates no faster
				if (over.pressure < stands && other == static_cast<size_t>(static_cast<int>(k) + beside)) {
					send(k, other, std::min(1.0, tube.bore * (step_seconds_ / STEP_SECONDS) / length));
					return;
				}
				continue;
			}
		}
		// elsewhere (the top of an arch, a closed end, another liquid): by its own weight from its middle's pressure.
		// (Stage 100) In the bore a liquid's end stands its pull under the gas beyond it (or, not wetting the glass, over
		// it): a span of gas can open in the liquid only where its own pressure is that much under what would make gas
		// of it. (Without this the column under a barometer's vapour, which stands the pull under that vapour, was split
		// at its top every step.)
		const double hold = 4.0 * cell_liquid_wetting(table, state, is.kelvin) / tube.bore;
		if (!(is.pressure - density * GRAVITY * (top - z) < stands - hold) || !(is.pressure > limit - hold)) {
			continue; // (it stands; or all of it is under: its own equilibria's)
		}
		const double level = z + (is.pressure - (limit - hold)) / (density * GRAVITY); // over this height it cannot stand
		// the stretch about its highest point that lies over that height
		const auto edge_of = [&](double end) {
			if (tube.path.height(end) > level) {
				return end;
			}
			double under = end, over = top_at;
			for (int n = 0; n < 60; ++n) {
				const double mid = 0.5 * (under + over);
				(tube.path.height(mid) > level ? over : under) = mid;
			}
			return over;
		};
		double s1 = edge_of(from), s2 = edge_of(to);
		if (s2 - s1 < tube.bore) { // (no thinner than its bore)
			s1 = std::max(from, std::min(s1, top_at - 0.5 * tube.bore));
			s2 = std::min(to, std::max(s2, s1 + tube.bore));
			s1 = std::max(from, std::min(s1, s2 - tube.bore));
		}
		const double before = s1 - from < 0.5 * tube.bore ? 0.0 : (s1 - from) / length, after = to - s2 < 0.5 * tube.bore ? 0.0 : (to - s2) / length;
		const double part = 1.0 - before - after;
		if (!(part > 0.0) || (before == 0.0 && after == 0.0)) {
			continue;
		}
		if (!make_room(i, (before > 0.0 ? 1 : 0) + (after > 0.0 ? 1 : 0))) {
			continue;
		}
		// what stays in this cell is its first piece; the rest moves on, piece by piece
		if (before > 0.0) {
			send(k, k + 1, part + after); // the part and what lies after it
			if (after > 0.0) {
				send(k + 1, k + 2, after / (part + after));
			}
		} else {
			send(k, k + 1, after);
		}
		return;
	}
}

} // namespace chem
