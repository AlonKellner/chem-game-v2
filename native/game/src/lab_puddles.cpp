// The floor and its puddles (GAME_SPEC §11, Stage 265): what lands on the floor lies in a puddle of its own, a cell,
// where it landed; two that touch are one.
#include "lab_impl.hpp"
#include "chem/math.hpp"

#include "lab/glassware.hpp"
#include "lab/surface.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace lab {

using namespace chem;

namespace {

constexpr double PUDDLE_PI = 3.14159265358979323846;

// (Stage 350) the most a step's evaporation (or condensation) heats or cools what stays in a puddle; the heat of
// changing phase past it is the room's air's. A fifth of what the step's guide lets a temperature change by
// (GUIDE_KELVIN): the plate warms back within the next step what the puddle paid, and a swing past the guide's would
// hold every step of a bench to its shortest while a puddle's last drops dry. Reached on a long step alone: there the
// puddle's rate is taken at the temperature the plate holds it at (set_puddles), so its pace is the same
constexpr double PUDDLE_MOST_K = 0.2 * GUIDE_KELVIN;
// the bisection's halvings for that temperature, from 40 K either side of the plate's (to some 1e-5 K)
constexpr int PUDDLE_HALVINGS = 23;
constexpr double PUDDLE_SPAN_K = 40.0;

} // namespace

double Lab::Impl::vapour_over(const CellState &cell, std::span<const Term> terms, double kelvin) const {
	// where the change stands still: its affinity A at the cell's activities is RT ln(p* / p) for the gas's own
	// pressure p there (a quantum of each side alone where it has none: the gas at the cell's pressure, the condensed
	// form at a quantum's activity). -1 where it is not defined there (a dissolved gas with no solvent)
	SpeciesId gas{ -1 };
	CellState with = cell;
	for (const Term &t : terms) {
		gas = t.nu > 0 ? t.species : gas;
		if (t.species.index < 0 || static_cast<size_t>(t.species.index) >= with.amount.size()) {
			return -1.0;
		}
		with.amount[static_cast<size_t>(t.species.index)] = std::max<int64_t>(with.amount[static_cast<size_t>(t.species.index)], 1);
	}
	if (gas.index < 0) {
		return -1.0;
	}
	bool defined = true;
	const double a = affinity(table(), with, terms, kelvin, defined);
	const double own = activity(table(), with, gas) * P_STANDARD;
	if (!defined || !(own > 0.0) || !(a > -1e300) || !(a < 1e300)) {
		return -1.0;
	}
	return own * chem::portable::exp(std::min(a / (GAS_CONSTANT * kelvin), 50.0));
}

auto Lab::Impl::set_puddle_heat() -> void {
	// (Stage 265) A conductance changes only where no move has been made since the last step closed (World::stepping).
	// (Stage 350) So as a step closes, before the merges' moves, and again as one begins, before the evaporation's: at
	// the end of follow_puddles, after its merges, the world refused it, and a puddle kept the conductance of its first
	// drops (a 4 cm puddle 0.02 W/K, not 0.5)
	for (const Puddle &p : puddles) {
		const double r = p.used ? puddle_radius_cm(p) : 0.0, g = PUDDLE_W_M2K * PUDDLE_PI * r * r * 1e-4;
		if (p.heat.index >= 0 && std::fabs(world().edges()[static_cast<size_t>(p.heat.index)].conductance - g) > 1e-6 * std::max(g, 1e-9)) {
			world().set_conductance(p.heat, g);
		}
	}
}

auto Lab::Impl::set_puddles() -> void {
	set_puddle_heat();
	// (Stage 1373) and each tap's sink: its water a film over its floor, as wide as a round of the floor's area
	struct Pool {
		CellId cell;
		EdgeId *vapour = nullptr;
		bool sink = false;
	};
	std::vector<Pool> pools;
	for (Puddle &p : puddles) {
		if (p.used) {
			pools.push_back(Pool{ p.cell, &p.vapour, false });
		}
	}
	for (Item &x : items) {
		if (x.kind == Kind::WaterTap && x.sink.index >= 0) {
			pools.push_back(Pool{ x.sink, &x.sink_vapour, true });
		}
	}
	if (air.index < 0 || pools.empty()) {
		return;
	}
	const CellState &around = world().snapshot_cell(air);
	const double air_k = kelvin(air), plate_k = kelvin(room);
	const double step_s = static_cast<double>(sim->step_ticks()) / TICKS_PER_SECOND;
	// (D in air is at one atmosphere: as the pressure's inverse)
	const double thinner = P_ATMOSPHERE / world().room_pressure();
	struct Change {
		size_t ri = 0;
		std::span<const Term> terms;
		SpeciesId liquid{}, vapour{}; // (its condensed form: a liquid, or a gas dissolved)
		double far = 0.0; // its vapour's concentration in the air, mol/m^3
	};
	std::vector<Change> changes;
	std::vector<double> rates;
	for (Pool &p : pools) {
		double radius_cm = 0.0, thick_cm = 0.0;
		if (p.sink) {
			const double floor_cm2 = sink_floor_cm2(), ml = liquid_m3(p.cell) * 1e6;
			radius_cm = ml > 0.0 ? std::sqrt(floor_cm2 / PUDDLE_PI) : 0.0;
			thick_cm = ml / floor_cm2;
		} else {
			puddle_shape(p.cell, radius_cm, thick_cm);
		}
		if (!(radius_cm > 0.0)) {
			continue;
		}
		const CellState &c = world().snapshot_cell(p.cell);
		const double k = kelvin(p.cell), theta = surface::cap_angle(radius_cm, thick_cm);
		// each change of phase of the table's from one liquid, or one gas dissolved, to one gas: whose condensed form it holds
		// or whose gas the air does, and that is defined in it (no dissolved gas in a puddle with no solvent)
		changes.clear();
		for (const size_t ri : phase_changes) {
			const std::span<const Term> terms = reactions()[ri].terms();
			const Term &l = terms[0].nu < 0 ? terms[0] : terms[1], &g = terms[0].nu < 0 ? terms[1] : terms[0];
			const size_t li = static_cast<size_t>(l.species.index), gi = static_cast<size_t>(g.species.index);
			if (li >= c.amount.size() || gi >= around.amount.size() || (c.amount[li] <= 0 && around.amount[gi] <= 0) || vapour_over(c, terms, k) < 0.0) {
				continue;
			}
			changes.push_back(Change{ ri, terms, l.species, g.species, activity(table(), around, g.species) * P_STANDARD / (GAS_CONSTANT * air_k) });
		}
		if (changes.empty()) {
			continue;
		}
		// each one's rate with the puddle at `at` K: its vapour's concentration over the puddle's liquid less the air's, by
		// a sessile drop's law; and the heat they take, W
		const auto rates_at = [&](double at) {
			rates.assign(changes.size(), 0.0);
			double heat = 0.0;
			for (size_t n = 0; n < changes.size(); ++n) {
				const Change &x = changes[n];
				const double over = std::max(vapour_over(c, x.terms, at), 0.0) / (GAS_CONSTANT * at);
				const double d = gas_diffusion(table(), x.vapour, 0.5 * (at + air_k)) * thinner;
				rates[n] = surface::sessile_rate(radius_cm * 1e-2, theta, d, over - x.far);
				const SpeciesDef &liquid = table().species(x.liquid), &vapour = table().species(x.vapour);
				heat += rates[n] * (vapour.hf - liquid.hf + (vapour.cp - liquid.cp) * (at - T0));
			}
			return heat;
		};
		// The temperature the rates are taken at. The plate holds a puddle at the temperature where what it conducts in is
		// what the change of phase takes, and a puddle comes to it over its own time, its capacity over its conductance. A
		// step that long or longer: the mean over the step of a temperature on its way from the puddle's own to that one
		// (on a short step, the puddle's own: it pays its heat itself, PUDDLE_MOST_K)
		double at = k;
		bool ok = true;
		const double capacity = enthalpy_at(table(), c, k + 1.0, ok) - enthalpy_at(table(), c, k, ok);
		const double conductance = PUDDLE_W_M2K * PUDDLE_PI * radius_cm * radius_cm * 1e-4;
		const double own_s = ok && capacity > 0.0 && conductance > 0.0 ? capacity / conductance : 0.0;
		const double kept = own_s > 0.0 && step_s > 0.0 ? own_s / step_s * (1.0 - chem::portable::exp(-step_s / own_s)) : 1.0;
		if (kept < 0.999) {
			double low = plate_k - PUDDLE_SPAN_K, high = plate_k + PUDDLE_SPAN_K;
			for (int n = 0; n < PUDDLE_HALVINGS; ++n) {
				const double mid = 0.5 * (low + high);
				(conductance * (plate_k - mid) > rates_at(mid) ? low : high) = mid;
			}
			const double held = 0.5 * (low + high);
			at = held + (k - held) * kept;
		}
		rates_at(at);
		// What each moves over the coming step, at its rate now, in whole quanta, held to what is there: as gas alone, through
		// the puddle's own edge to the air (made once; the step moves nothing along it, both its ends roots of the air).
		// Going, made gas in the puddle by its change of phase first; coming, made liquid (or dissolved) in the puddle by its
		// change of phase run back. A puddle keeps no gas, and the air is never given a liquid or a solute to make gas of.
		// As the step begins, as a pour's is: moved after it, the world's ledger would hold it until the next step closed,
		// and refuse every command's change of an edge between
		if (p.vapour->index < 0) {
			const Refusal joined = world().connect(p.cell, air, PHASES_GAS, p.vapour);
			CHEM_ASSERT(joined == Refusal::None, refusal_text(joined));
		}
		for (size_t n = 0; n < changes.size() && p.vapour->index >= 0; ++n) {
			const Change &x = changes[n];
			if (!(rates[n] != 0.0) || !std::isfinite(rates[n])) {
				continue;
			}
			const bool going = rates[n] > 0.0;
			const CellId from = going ? p.cell : air;
			const CellState &f = world().snapshot_cell(from);
			int64_t q = std::min<int64_t>(f.amount[static_cast<size_t>((going ? x.liquid : x.vapour).index)], static_cast<int64_t>(std::fabs(rates[n]) * step_s / MOL_PER_QUANTUM + 0.5));
			// (Stage 1381, GAME_SPEC §8, §18 X3; Stage 256) no further than the activity model's range, as the core's rated
			// changes go: a solution its going takes past it stands at its edge, and one past it already (a quantum's
			// rounding) goes no further. At the edge the step's settling dries it with its salt (Simulation::boiled_out), and
			// what that frees goes on the next. The user's nickel salt boiled down: its floor's puddle went from 20 to 20.03
			// as a step began, and the lab stopped (native/tests/game/test_puddle_dry.cpp)
			if (going && q > 0 && strengthens(table(), x.terms, true)) {
				const chem::CellMixtures mixed = cell_mixtures(table(), f);
				q = mixed.ionic > chem::MOST_IONIC_STRENGTH ? 0 : within_range(table(), mixed, x.terms, true, q);
			}
			if (q <= 0) {
				continue;
			}
			const SpeciesAmount as_liquid[1] = { SpeciesAmount{ x.liquid, Amount{ q } } };
			const SpeciesAmount as_vapour[1] = { SpeciesAmount{ x.vapour, Amount{ q } } };
			// its enthalpy as liquid at where it was, and the heat of its change of phase as far as the puddle pays it (going)
			// or is given it (coming), no more than PUDDLE_MOST_K of what stays in the puddle or was there; the rest the
			// air's. A puddle emptied gives all it has (T3)
			CellState rest = world().snapshot_cell(p.cell);
			rest.amount[static_cast<size_t>(x.liquid.index)] -= going ? q : 0;
			Energy carried{ 0 };
			if (going && std::all_of(rest.amount.begin(), rest.amount.end(), [](int64_t a) { return a == 0; })) {
				carried = Energy{ f.energy };
			} else {
				const double from_k = kelvin(from), puddle_k = kelvin(p.cell);
				const double liquid = enthalpy_carried(table(), as_liquid, from_k).joule(), vapour = enthalpy_carried(table(), as_vapour, from_k).joule();
				bool fine = true;
				const double held = enthalpy_at(table(), rest, puddle_k + 1.0, fine) - enthalpy_at(table(), rest, puddle_k, fine);
				const double most = fine && held > 0.0 ? held * PUDDLE_MOST_K : 0.0;
				carried = energy_from_joule(liquid + std::min(std::max(vapour - liquid, 0.0), most), fine);
			}
			// (going: the gas the puddle holds already first, a puddle past its boiling point's own; then what its change of
			// phase makes of the rest, where no gas of it is left to stand against it, T1. The energy by their shares)
			const int64_t there = going ? std::min<int64_t>(q, world().snapshot_cell(p.cell).amount[static_cast<size_t>(x.vapour.index)]) : 0;
			Refusal why = Refusal::None;
			if (there > 0 && there < q) {
				const SpeciesAmount held_gas[1] = { SpeciesAmount{ x.vapour, Amount{ there } } };
				const Energy share{ static_cast<int64_t>(static_cast<double>(carried.quanta) * static_cast<double>(there) / static_cast<double>(q)) };
				why = world().transfer(*p.vapour, from, held_gas, share);
				CHEM_ASSERT(why == Refusal::None, refusal_text(why));
				carried.quanta -= share.quanta;
			}
			const int64_t making = going ? q - there : 0;
			const SpeciesAmount rest_gas[1] = { SpeciesAmount{ x.vapour, Amount{ there > 0 && there < q ? making : q } } };
			why = making > 0 ? world().transform(p.cell, reactions()[x.ri], making) : Refusal::None;
			CHEM_ASSERT(why == Refusal::None, refusal_text(why));
			why = world().transfer(*p.vapour, from, rest_gas, carried);
			CHEM_ASSERT(why == Refusal::None, refusal_text(why));
			if (!going) {
				why = world().transform(p.cell, reactions()[x.ri], -q);
				CHEM_ASSERT(why == Refusal::None, refusal_text(why));
			}
			mid_step = true; // (moved before the step: a trace begun after it cannot start where the last one ended)
		}
	}
}

auto Lab::Impl::item_x_cm(const Item &x) const -> double {
	return (static_cast<double>(x.col) + 0.5 * static_cast<double>(x.w)) * glass::square_cm();
}

auto Lab::Impl::puddle_shape(CellId cell, double ml, double &radius_cm, double &thick_cm) const -> void {
	radius_cm = thick_cm = 0.0;
	if (cell.index < 0 || !(ml > 0.0)) {
		return;
	}
	// (Stage 1375) its cell unchanged and the same volume asked: the shape it was given (a puddle is read by every vessel's
	// dew that runs to the floor, every step)
	const uint64_t revision = world().revision(cell);
	auto kept = std::find_if(puddle_shapes.begin(), puddle_shapes.end(), [&](const PuddleShape &k) { return k.cell == cell.index; });
	if (kept != puddle_shapes.end() && kept->revision == revision && kept->table == &table() && kept->ml == ml) {
		radius_cm = kept->radius_cm;
		thick_cm = kept->thick_cm;
		return;
	}
	// its liquid's pool (Stage 165): as thick as its puddle, its rim the law's arc; a liquid that wets the floor wholly
	// spreads no thinner than PUDDLE_LEAST_CM
	const surface::Pool pool = surface::pool(surface::of(table(), world().snapshot_cell(cell), kelvin(cell)), ml);
	thick_cm = pool.any ? pool.thickness : PUDDLE_LEAST_CM;
	radius_cm = pool.any ? pool.radius : std::sqrt(ml / (PUDDLE_PI * PUDDLE_LEAST_CM));
	if (kept == puddle_shapes.end()) {
		kept = puddle_shapes.insert(puddle_shapes.end(), PuddleShape{ cell.index });
	}
	*kept = PuddleShape{ cell.index, revision, &table(), ml, radius_cm, thick_cm };
}

auto Lab::Impl::puddle_shape(CellId cell, double &radius_cm, double &thick_cm) const -> void {
	const auto kept = std::find_if(puddle_shapes.begin(), puddle_shapes.end(), [&](const PuddleShape &k) { return k.cell == cell.index; });
	if (kept != puddle_shapes.end() && kept->all && kept->revision == world().revision(cell) && kept->table == &table()) {
		radius_cm = kept->radius_cm;
		thick_cm = kept->thick_cm;
		return;
	}
	const double ml = liquid_m3(cell) * 1e6;
	puddle_shape(cell, ml, radius_cm, thick_cm);
	for (PuddleShape &k : puddle_shapes) {
		if (k.cell == cell.index) {
			k.all = k.revision == world().revision(cell) && k.table == &table() && k.ml == ml; // (the one just kept: of all it holds)
		}
	}
}

auto Lab::Impl::puddle_radius_cm(const Puddle &p) const -> double {
	if (!p.used || p.cell.index < 0) {
		return 0.0;
	}
	double radius = 0.0, thick = 0.0;
	puddle_shape(p.cell, radius, thick);
	return radius;
}

auto Lab::Impl::puddle_at(double x_cm) -> CellId {
	// (Stage 1373) over a tap's sink: into it, not onto the floor
	if (const CellId into = sink_at(x_cm); into.index >= 0) {
		return into;
	}
	// the puddle there (the nearest whose round holds the place)
	int best = -1, used = 0;
	double near = std::numeric_limits<double>::infinity();
	for (size_t k = 0; k < puddles.size(); ++k) {
		const Puddle &p = puddles[k];
		if (!p.used) {
			continue;
		}
		++used;
		const double d = std::fabs(p.x_cm - x_cm);
		if (d <= puddle_radius_cm(p) && d < near) {
			best = static_cast<int>(k);
			near = d;
		}
	}
	if (best >= 0) {
		return puddles[static_cast<size_t>(best)].cell;
	}
	// a bench's puddles all used: what lands joins the nearest
	if (used >= PUDDLES_MOST) {
		for (size_t k = 0; k < puddles.size(); ++k) {
			const double d = std::fabs(puddles[k].x_cm - x_cm);
			if (puddles[k].used && d < near) {
				best = static_cast<int>(k);
				near = d;
			}
		}
		return puddles[static_cast<size_t>(best)].cell;
	}
	// a free one, or a new one: its cell open to nothing but its heat to the plate (the room's)
	auto free = std::find_if(puddles.begin(), puddles.end(), [](const Puddle &p) { return !p.used; });
	if (free == puddles.end()) {
		// (Stage 1319) after a command's transfers, already the next step's, no cell is made: none yet, and what would
		// land there waits for the next step's boundary (each of its callers)
		if (world().mid_step()) {
			return CellId{};
		}
		Puddle fresh;
		Refusal why = Refusal::None;
		fresh.cell = world().add_cell("floor~" + std::to_string(puddles.size()), world().open_meta(), &why);
		CHEM_ASSERT(why == Refusal::None, refusal_text(why));
		why = world().connect(fresh.cell, room, PHASES_NONE, &fresh.heat);
		CHEM_ASSERT(why == Refusal::None, refusal_text(why));
		puddles.push_back(fresh);
		free = puddles.end() - 1;
	}
	free->used = true;
	free->x_cm = x_cm;
	return free->cell;
}

auto Lab::Impl::follow_puddles() -> void {
	const int64_t now = world().ticks();
	set_puddle_heat();
	merges.erase(std::remove_if(merges.begin(), merges.end(), [&](const PuddleMerge &m) { return static_cast<double>(now - m.at) / TICKS_PER_SECOND >= MERGE_S; }), merges.end());
	// all of a cell's but its glass and its gas into another, through an edge made for it a moment
	const auto pour_all = [&](CellId from, CellId to) {
		const CellState &c = world().snapshot_cell(from);
		std::vector<SpeciesAmount> amounts;
		bool rest = false; // (what stays: a tray's glass, its gas)
		for (size_t s = c.amount.first(); s < c.amount.size(); s = c.amount.after(s)) {
			const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
			if (c.amount[s] == 0) {
				continue;
			}
			if (def.wall || def.phase == Phase::Gas) {
				rest = true;
				continue;
			}
			amounts.push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(s) }, Amount{ c.amount[s] } });
		}
		if (amounts.empty()) {
			return false;
		}
		EdgeId edge;
		Refusal why = world().connect(from, to, HANDLED, &edge);
		CHEM_ASSERT(why == Refusal::None, refusal_text(why));
		// (all its energy where nothing stays: an empty cell holds none, T3)
		why = world().transfer(edge, from, amounts, rest ? enthalpy_carried(table(), amounts, kelvin(from)) : Energy{ c.energy });
		CHEM_ASSERT(why == Refusal::None, refusal_text(why));
		world().disconnect(edge);
		mid_step = true; // (moved between steps: the next is traced afresh)
		return true;
	};
	// what came to the tray with no place of its own (a vessel that overflowed with no coat): to the floor's middle
	const int tray = find("tray");
	if (tray >= 0 && liquid_m3(items[static_cast<size_t>(tray)].cell) > 0.0) {
		if (const CellId onto = puddle_at(0.5 * static_cast<double>(cols) * glass::square_cm()); onto.index >= 0) { // (Stage 1319: or later)
			pour_all(items[static_cast<size_t>(tray)].cell, onto);
		}
	}
	// what each is made of, as the screen draws it
	const auto made_of = [&](CellId cell) {
		std::vector<Air::Aloft::Part> out;
		const CellState &c = world().snapshot_cell(cell);
		for (size_t s = c.amount.first(); s < c.amount.size(); s = c.amount.after(s)) {
			const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
			if (c.amount[s] > 0 && !def.wall && (def.phase == Phase::Liquid || def.phase == Phase::Aqueous)) {
				out.push_back(Air::Aloft::Part{ std::string(def.id), static_cast<double>(c.amount[s]) * MOL_PER_QUANTUM });
			}
		}
		return out;
	};
	// two that touch: one, at once (the less into the more, at the centre their volumes weigh to); again until none do
	for (bool merged = true; merged;) {
		merged = false;
		for (size_t a = 0; a < puddles.size() && !merged; ++a) {
			for (size_t b = a + 1; b < puddles.size() && !merged; ++b) {
				Puddle &p = puddles[a], &q = puddles[b];
				if (!p.used || !q.used) {
					continue;
				}
				const double rp = puddle_radius_cm(p), rq = puddle_radius_cm(q);
				if (!(rp > 0.0) || !(rq > 0.0) || std::fabs(p.x_cm - q.x_cm) > rp + rq) {
					continue;
				}
				const double vp = liquid_m3(p.cell) * 1e6, vq = liquid_m3(q.cell) * 1e6;
				const size_t keep = vp >= vq ? a : b, gone = keep == a ? b : a;
				Puddle &k = puddles[keep], &g = puddles[gone];
				PuddleMerge m;
				m.at = now;
				m.into = static_cast<int>(keep);
				m.kept_cm = k.x_cm;
				m.gone_cm = g.x_cm;
				m.kept_ml = keep == a ? vp : vq;
				m.gone_ml = keep == a ? vq : vp;
				m.kept_made = made_of(k.cell);
				m.gone_made = made_of(g.cell);
				pour_all(g.cell, k.cell);
				k.x_cm = (m.kept_ml * m.kept_cm + m.gone_ml * m.gone_cm) / (m.kept_ml + m.gone_ml);
				g.used = false;
				merges.push_back(std::move(m));
				merged = true;
			}
		}
	}
	// one that holds nothing, and that nothing drains into, free (its heat to the plate: set_puddles, as a step begins)
	const std::span<const Edge> edges = world().edges();
	for (Puddle &p : puddles) {
		if (!p.used) {
			continue;
		}
		const CellState &c = world().snapshot_cell(p.cell);
		const bool holds = std::any_of(c.amount.begin(), c.amount.end(), [](int64_t a) { return a != 0; });
		const bool fed = std::any_of(edges.begin(), edges.end(), [&](const Edge &e) { return e.open && e.drain && e.b == p.cell; });
		if (!holds && !fed) {
			p.used = false;
		}
	}
}

} // namespace lab
