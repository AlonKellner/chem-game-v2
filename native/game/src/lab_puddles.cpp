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
// changing phase past it is the room's air's (a design number: on a long step the plate under it would have brought
// its temperature back; at a step of the clock's own, never reached but by a puddle's last drops)
constexpr double PUDDLE_MOST_K = 1.0;

} // namespace

double Lab::Impl::vapour_over(const CellState &cell, std::span<const Term> terms, double kelvin) const {
	// where the change stands still: its affinity A at the cell's activities is RT ln(p* / p) for the gas's own
	// pressure p there (a quantum of it alone where it has none: the cell's pressure)
	SpeciesId gas{ -1 };
	for (const Term &t : terms) {
		if (t.nu > 0) {
			gas = t.species;
		}
	}
	if (gas.index < 0 || static_cast<size_t>(gas.index) >= cell.amount.size()) {
		return 0.0;
	}
	CellState with = cell;
	if (with.amount[static_cast<size_t>(gas.index)] <= 0) {
		with.amount[static_cast<size_t>(gas.index)] = 1;
	}
	bool defined = true;
	const double a = affinity(table(), with, terms, kelvin, defined);
	const double own = activity(table(), with, gas) * P_STANDARD;
	if (!defined || !(own > 0.0) || !(a > -1e300) || !(a < 1e300)) {
		return 0.0;
	}
	return own * chem::portable::exp(std::min(a / (GAS_CONSTANT * kelvin), 50.0));
}

auto Lab::Impl::set_puddles() -> void {
	puddle_vapours.clear();
	puddle_vapours_at = world().ticks();
	if (air.index < 0 || puddles.empty()) {
		return;
	}
	const CellState &around = world().snapshot_cell(air);
	const double air_k = kelvin(air);
	// (D in air is at one atmosphere: as the pressure's inverse)
	const double thinner = P_ATMOSPHERE / world().room_pressure();
	for (const Puddle &p : puddles) {
		if (!p.used) {
			continue;
		}
		double radius_cm = 0.0, thick_cm = 0.0;
		puddle_shape(p.cell, liquid_m3(p.cell) * 1e6, radius_cm, thick_cm);
		if (!(radius_cm > 0.0)) {
			continue;
		}
		const CellState &c = world().snapshot_cell(p.cell);
		const double k = kelvin(p.cell), theta = surface::cap_angle(radius_cm, thick_cm);
		// each change of phase of the table's from one liquid to one gas: its vapour's concentration over the puddle's
		// liquid less the air's, by a sessile drop's law
		for (const Reaction &r : reactions()) {
			const std::span<const Term> terms = r.terms();
			if (terms.size() != 2) {
				continue;
			}
			const Term &l = terms[0].nu < 0 ? terms[0] : terms[1], &g = terms[0].nu < 0 ? terms[1] : terms[0];
			if (l.nu != -1 || g.nu != 1 || table().species(l.species).phase != Phase::Liquid || table().species(g.species).phase != Phase::Gas) {
				continue;
			}
			const size_t li = static_cast<size_t>(l.species.index), gi = static_cast<size_t>(g.species.index);
			if (li >= c.amount.size() || gi >= around.amount.size() || (c.amount[li] <= 0 && around.amount[gi] <= 0)) {
				continue;
			}
			const double over = c.amount[li] > 0 ? vapour_over(c, terms, k) : 0.0;
			const double far = activity(table(), around, g.species) * P_STANDARD;
			const double excess = over / (GAS_CONSTANT * k) - far / (GAS_CONSTANT * air_k);
			const double d = gas_diffusion(table(), g.species, 0.5 * (k + air_k)) * thinner;
			const double mol_s = surface::sessile_rate(radius_cm * 1e-2, theta, d, excess);
			if (mol_s != 0.0 && std::isfinite(mol_s)) {
				puddle_vapours.push_back(PuddleVapour{ p.cell, l.species, g.species, mol_s });
			}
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
	// its liquid's pool (Stage 165): as thick as its puddle, its rim the law's arc; a liquid that wets the floor wholly
	// spreads no thinner than PUDDLE_LEAST_CM
	const surface::Pool pool = surface::pool(surface::of(table(), world().snapshot_cell(cell), kelvin(cell)), ml);
	thick_cm = pool.any ? pool.thickness : PUDDLE_LEAST_CM;
	radius_cm = pool.any ? pool.radius : std::sqrt(ml / (PUDDLE_PI * PUDDLE_LEAST_CM));
}

auto Lab::Impl::puddle_radius_cm(const Puddle &p) const -> double {
	if (!p.used || p.cell.index < 0) {
		return 0.0;
	}
	double radius = 0.0, thick = 0.0;
	puddle_shape(p.cell, liquid_m3(p.cell) * 1e6, radius, thick);
	return radius;
}

auto Lab::Impl::puddle_at(double x_cm) -> CellId {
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
	// (Stage 350) what each puddle sent to the room's air over the step (or took from it), at the rate of its start:
	// one transfer a liquid, through an edge made for it a moment
	const double span_s = puddle_vapours_at >= 0 ? static_cast<double>(now - puddle_vapours_at) / TICKS_PER_SECOND : 0.0;
	for (const PuddleVapour &v : span_s > 0.0 ? puddle_vapours : std::vector<PuddleVapour>{}) {
		const bool going = v.mol_s > 0.0;
		const CellId from = going ? v.cell : air, to = going ? air : v.cell;
		const SpeciesId moved = going ? v.liquid : v.vapour, became = going ? v.vapour : v.liquid;
		const CellState &c = world().snapshot_cell(from);
		const int64_t held = c.amount[static_cast<size_t>(moved.index)];
		const int64_t q = std::min<int64_t>(held, static_cast<int64_t>(std::fabs(v.mol_s) * span_s / MOL_PER_QUANTUM + 0.5));
		if (q <= 0) {
			continue;
		}
		const SpeciesAmount amounts[1] = { SpeciesAmount{ moved, Amount{ q } } };
		const SpeciesAmount as_became[1] = { SpeciesAmount{ became, Amount{ q } } };
		const double k = kelvin(from);
		// what leaves takes its own enthalpy and the heat of its change of phase (the vapour's enthalpy, leaving as
		// vapour; the liquid's, coming as liquid), the puddle's share of that heat no more than PUDDLE_MOST_K of what stays
		// or was there; a puddle emptied gives all it has (T3)
		Energy carried{ 0 };
		CellState rest = c;
		rest.amount[static_cast<size_t>(moved.index)] -= q;
		const bool empty = std::all_of(rest.amount.begin(), rest.amount.end(), [](int64_t a) { return a == 0; });
		if (going && empty) {
			carried = Energy{ c.energy };
		} else {
			const double own = enthalpy_carried(table(), amounts, k).joule(), changed = enthalpy_carried(table(), as_became, k).joule();
			bool ok = true;
			const CellState &puddle = going ? rest : world().snapshot_cell(v.cell);
			const double capacity = enthalpy_at(table(), puddle, kelvin(v.cell) + 1.0, ok) - enthalpy_at(table(), puddle, kelvin(v.cell), ok);
			const double most = ok && capacity > 0.0 ? capacity * PUDDLE_MOST_K : 0.0;
			// as liquid, and the heat of the change of phase as far as the puddle pays it (leaving) or is given it (coming,
			// at the air's temperature); the rest the air's
			const double liquid = going ? own : changed, vapour = going ? changed : own;
			carried = energy_from_joule(liquid + std::min(std::max(vapour - liquid, 0.0), most), ok);
		}
		EdgeId edge;
		Refusal why = world().connect(from, to, HANDLED, &edge);
		CHEM_ASSERT(why == Refusal::None, refusal_text(why));
		why = world().transfer(edge, from, amounts, carried);
		CHEM_ASSERT(why == Refusal::None, refusal_text(why));
		world().disconnect(edge);
		mid_step = true;
	}
	puddle_vapours.clear();
	merges.erase(std::remove_if(merges.begin(), merges.end(), [&](const PuddleMerge &m) { return static_cast<double>(now - m.at) / TICKS_PER_SECOND >= MERGE_S; }), merges.end());
	// all of a cell's but its glass and its gas into another, through an edge made for it a moment
	const auto pour_all = [&](CellId from, CellId to) {
		const CellState &c = world().snapshot_cell(from);
		std::vector<SpeciesAmount> amounts;
		bool rest = false; // (what stays: a tray's glass, its gas)
		for (size_t s = 0; s < c.amount.size(); ++s) {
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
		pour_all(items[static_cast<size_t>(tray)].cell, puddle_at(0.5 * static_cast<double>(cols) * glass::square_cm()));
	}
	// what each is made of, as the screen draws it
	const auto made_of = [&](CellId cell) {
		std::vector<Air::Aloft::Part> out;
		const CellState &c = world().snapshot_cell(cell);
		for (size_t s = 0; s < c.amount.size(); ++s) {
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
	// each one's heat to the plate under it, by its area; one that holds nothing, and that nothing drains into, free
	const std::span<const Edge> edges = world().edges();
	for (Puddle &p : puddles) {
		const double r = puddle_radius_cm(p), g = PUDDLE_W_M2K * PUDDLE_PI * r * r * 1e-4;
		if (p.heat.index >= 0 && std::fabs(edges[static_cast<size_t>(p.heat.index)].conductance - g) > 1e-6 * std::max(g, 1e-9)) {
			world().set_conductance(p.heat, g);
		}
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
