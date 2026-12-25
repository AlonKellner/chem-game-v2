// The physics knobs in the lab (GAME_SPEC §13.19, Stages 269, 270; docs/TDD_269_KNOBS.md, docs/TDD_270_KNOBS_B.md): an item's knob resolved (its
// own, its bench's, on), the masks they make set at the step's head, and the `knob` command. A knob never writes
// state: off holds a process off along an edge (the kernel's masks, §4.7) or sets a rate or a limit the lab already sets
#include "lab_impl.hpp"

namespace lab {

using knobs::Knob;

namespace {
// (Stage 370) the least a model's switch moves a temperature to be told of, K (what a switch of S1-S3 moves: nothing)
constexpr double MOVED_K = 1e-6;
} // namespace

auto Lab::Impl::ideal_parts(const std::function<bool(const char *)> &off) -> chem::IdealParts {
	const auto is = [&](Knob k) { return off(knobs::id_of(k)); };
	return chem::IdealParts{ .electrolyte = is(Knob::ActivityElectrolyte),
		.liquids = is(Knob::ActivityLiquids),
		.born = is(Knob::ActivityBorn),
		.expansion = is(Knob::VolumeExpansion),
		.compressibility = is(Knob::VolumeCompressibility), // (Stage 413)
		.capillarity = is(Knob::SurfaceCapillarity),
		.mixing = is(Knob::VolumeMixing) }; // (Stage 427)
}

auto Lab::Impl::model_parts() const -> chem::IdealParts {
	return ideal_parts([&](const char *id) { return knobs.count(id) != 0; });
}

auto Lab::Impl::law_of(std::string_view name) -> std::optional<Law> {
	return name == "rated" ? std::optional<Law>(Law::Rated) : name == "instant" ? std::optional<Law>(Law::Instant) : name == "inert" ? std::optional<Law>(Law::Inert) : std::nullopt;
}

auto Lab::Impl::crystallizes(const Reaction &r) -> bool {
	const chem::Kinetics &k = r.kinetics();
	return k.law == chem::Kinetics::Law::Surface && (k.dissolves_by_transport || k.nucleation > 0.0);
}

auto Lab::Impl::given(const SpeciesTable &table, const std::vector<Reaction> &r, const std::string &want) -> std::vector<Reaction> {
	std::vector<Reaction> out;
	out.reserve(r.size());
	for (size_t k = 0; k < r.size(); ++k) {
		const char law = k < want.size() ? want[k] : '.';
		if (law == 'x') {
			continue; // (inert: the simulation never runs it, P1 never checks it)
		}
		if (law != 'i') {
			out.push_back(r[k]);
			continue;
		}
		std::string why;
		std::optional<Reaction> fast = Reaction::make(table, r[k].id(), r[k].terms(), &why, chem::equilibrium());
		CHEM_ASSERT(fast.has_value(), "a reaction made a fast equilibrium");
		if (fast) {
			fast->attach(r[k].texts()); // (Stage 478: its texts go with it)
		}
		out.push_back(fast ? std::move(*fast) : r[k]);
	}
	return out;
}

auto Lab::Impl::take_reactions(std::vector<Reaction> reactions) -> void {
	own_reactions = std::move(reactions);
	phase_changes.clear();
	tested_salts.clear();
	for (size_t ri = 0; ri < own_reactions.size(); ++ri) {
		const std::span<const Term> terms = own_reactions[ri].terms();
		// (Stage 880) a salt out of its ions, its dissolving tested over a range: one such solid, the rest dissolved or the liquid
		int32_t salt = -1;
		bool others = true;
		for (const Term &term : terms) {
			const SpeciesDef &def = own_table->species(term.species);
			if (def.phase == Phase::Solid && def.tested.any() && salt < 0) {
				salt = term.species.index;
			} else {
				others = others && (def.phase == Phase::Aqueous || def.phase == Phase::Liquid);
			}
		}
		if (salt >= 0 && others) {
			tested_salts.emplace_back(ri, salt);
		}
		if (terms.size() != 2) {
			continue;
		}
		const Term &l = terms[0].nu < 0 ? terms[0] : terms[1], &g = terms[0].nu < 0 ? terms[1] : terms[0];
		const Phase condensed = own_table->species(l.species).phase;
		if (l.nu == -1 && g.nu == 1 && (condensed == Phase::Liquid || condensed == Phase::Aqueous) && own_table->species(g.species).phase == Phase::Gas) {
			phase_changes.push_back(ri);
		}
	}
}

auto Lab::Impl::retable(chem::IdealParts ideal, bool instant, bool warn) -> void {
	const SpeciesTable *table = opened_table;
	const std::vector<Reaction> *reactions = &opened_reactions;
	if (ideal.any() && opened_table != nullptr) {
		if (!models) {
			models = std::make_shared<Models>();
		}
		const int bits = ideal.bits();
		const std::lock_guard<std::mutex> held(models->lock);
		std::unique_ptr<Models::Made> &kept = models->made[bits];
		if (!kept) {
			kept = std::make_unique<Models::Made>(Models::Made{ opened_table->idealised(ideal), {} });
			for (const Reaction &r : opened_reactions) { // each again over the model's table, in their order
				std::string why;
				std::optional<Reaction> again = Reaction::make(kept->table, r.id(), r.terms(), &why, r.kinetics());
				CHEM_ASSERT(again.has_value(), "a reaction made again over its model's table");
				if (again) {
					again->attach(r.texts()); // (Stage 478: its texts go with it)
					kept->reactions.push_back(std::move(*again));
				}
			}
		}
		table = &kept->table;
		reactions = &kept->reactions;
	}
	// (Stage 386) each reaction's law: its own where set, K1's for a crystallization, its table's
	std::string want(reactions->size(), '.');
	for (size_t k = 0; k < reactions->size(); ++k) {
		const Reaction &r = (*reactions)[k];
		const bool rated = r.kinetics().law != chem::Kinetics::Law::Equilibrium && r.kinetics().law != chem::Kinetics::Law::None;
		const auto set = laws.find(r.id());
		const std::optional<Law> law = set != laws.end() ? std::optional<Law>(set->second) : instant && crystallizes(r) ? std::optional<Law>(Law::Instant) : std::nullopt;
		want[k] = law == Law::Inert ? 'x' : law == Law::Instant && rated ? 'i' : '.';
	}
	if (want.find_first_not_of('.') == std::string::npos) {
		want.clear(); // (every one its table's: as a lab before Stage 386)
	}
	if (table == own_table && want == own_laws) {
		return;
	}
	own_table = table;
	take_reactions(want.empty() ? *reactions : given(*table, *reactions, want));
	own_laws = want;
	if (!sim) {
		return;
	}
	// (Stage 370) each cell's temperature before, to tell of those the switch moves
	std::vector<double> before;
	if (warn) {
		before.assign(static_cast<size_t>(world().cell_count()), 0.0);
		for (int c = 0; c < world().cell_count(); ++c) {
			world().temperature(CellId{ c }, before[static_cast<size_t>(c)]);
		}
	}
	const bool taken = sim->retable(*own_table, own_reactions);
	CHEM_ASSERT(taken, "the simulation taken to its model's table");
	if (!warn) {
		return;
	}
	for (const Item &x : items) {
		double was = 0.0, now = 0.0, most = 0.0;
		for (const CellId c : own_cells(x)) {
			double k = 0.0;
			const double old = before[static_cast<size_t>(c.index)];
			if (old > 0.0 && world().temperature(c, k) && std::fabs(k - old) > most) {
				most = std::fabs(k - old);
				was = old;
				now = k;
			}
		}
		if (most > MOVED_K) {
			note(Notice::Warning, x.id,
				x.id + text_of(": the model's change moved its temperature from %.2f C by %+.3g K.", was - 273.15, now - was) +
					" Its energy is held, and the new model reads that energy as another temperature (a sealed vessel's volumes, a solution's heat of dilution). Switch the knob back to undo it");
		}
	}
}

auto Lab::Impl::knob_on(const Item &x, Knob k) const -> bool {
	if (knobs.empty() && x.knobs.empty() && areas.empty()) {
		return true; // (every lab but one with knobs set: nothing to look up)
	}
	const char *id = knobs::id_of(k);
	if (const auto own = x.knobs.find(id); own != x.knobs.end()) {
		return own->second;
	}
	// (Stage 360) its area's, the last over it that sets it
	if (int col = 0, row = 0; !areas.empty() && area_square(x, col, row)) {
		for (auto a = areas.rbegin(); a != areas.rend(); ++a) {
			if (col >= a->col && col < a->col + a->w && row >= a->row && row < a->row + a->h) {
				if (const auto set = a->knobs.find(id); set != a->knobs.end()) {
					return set->second;
				}
			}
		}
	}
	const auto bench = knobs.find(id);
	return bench == knobs.end() || bench->second;
}

// (Stage 360) the square an item stands on, for its area: its footprint's centre, or (none of its own) its host's
auto Lab::Impl::area_square(const Item &x, int &col, int &row) const -> bool {
	const Item *at = &x;
	for (int hop = 0; hop < 8 && at->col < 0; ++hop) {
		const int host = at->on >= 0 ? at->on : at->stands_in >= 0 ? at->stands_in : at->under;
		if (host < 0 || static_cast<size_t>(host) >= items.size()) {
			return false;
		}
		at = &items[static_cast<size_t>(host)];
	}
	if (at->col < 0 || at->retired) {
		return false;
	}
	col = at->col + at->w / 2;
	row = at->row + at->h / 2;
	return true;
}

auto Lab::Impl::area_of(const Item &x) const -> int {
	int col = 0, row = 0;
	if (areas.empty() || !area_square(x, col, row)) {
		return -1;
	}
	for (int a = static_cast<int>(areas.size()) - 1; a >= 0; --a) {
		const Area &area = areas[static_cast<size_t>(a)];
		if (col >= area.col && col < area.col + area.w && row >= area.row && row < area.row + area.h) {
			return a;
		}
	}
	return -1;
}

auto Lab::Impl::areas_stood() const -> uint64_t {
	if (areas.empty()) {
		return 0;
	}
	uint64_t h = 1469598103934665603ull; // (FNV-1a over each item's area)
	for (const Item &x : items) {
		h = (h ^ static_cast<uint64_t>(area_of(x) + 1)) * 1099511628211ull;
	}
	return h;
}

// (Stage 360) whether a knob is off anywhere an item's or an area's "on" may stand over: the bench's, or an area's
auto Lab::Impl::off_anywhere(const std::string &id) const -> bool {
	if (knobs.count(id) != 0) {
		return true;
	}
	for (const Area &a : areas) {
		if (const auto set = a.knobs.find(id); set != a.knobs.end() && !set->second) {
			return true;
		}
	}
	return false;
}

auto Lab::Impl::any_knob() const -> bool {
	if (!knobs.empty()) {
		return true;
	}
	for (const Area &a : areas) { // (Stage 360)
		if (!a.knobs.empty()) {
			return true;
		}
	}
	for (const Item &x : items) {
		if (!x.knobs.empty()) {
			return true;
		}
	}
	return false;
}

// (W2) a bell jar's pump: its glassware's efficiency, or an ideal pump's
auto Lab::Impl::pump_efficiency(const Item &jar) const -> double {
	const glass::Vessel *g = chamber_of(jar);
	return g == nullptr || !knob_on(jar, Knob::PumpEfficiency) ? 1.0 : g->pump_efficiency;
}

// (Stage 271) a vessel's wall's knobs off, as set_walls works its walls out at
auto Lab::Impl::wall_knobs(const Item &x) const -> uint32_t {
	if (knobs.empty() && x.knobs.empty() && areas.empty()) {
		return 0;
	}
	return (knob_on(x, Knob::WallCapacity) ? 0u : WALL_MASSLESS) | (knob_on(x, Knob::WallConduction) ? 0u : WALL_GLASS) |
		(knob_on(x, Knob::WallFilm) ? 0u : WALL_FILM) | (knob_on(x, Knob::BoilFloor) ? 0u : WALL_NO_BOIL);
}

// (Stage 271, H2 off) a massless ring's temperature: steady between what it touches, each by the conductance it has
// to it (its own along the glass aside, and the room's where nothing is lost to it: H1 off); touching nothing, its own
auto Lab::Impl::massless_k(const Item &x, size_t ring) const -> double {
	const World &w = world();
	const CellId r = x.rings[ring];
	const bool lossless = !knob_on(x, Knob::LossRoom);
	double g = 0.0, gt = 0.0;
	for (const int32_t e : w.edges_of(r)) {
		const Edge &edge = w.edges()[static_cast<size_t>(e)];
		const CellId other = edge.a == r ? edge.b : edge.a;
		if (!edge.open || edge.phases != PHASES_NONE || !(edge.conductance > 0.0) || std::find(x.rings.begin(), x.rings.end(), other) != x.rings.end() ||
			(lossless && (other == room || other == air))) {
			continue;
		}
		double t = 0.0;
		if (w.temperature(other, t) && t > 0.0) {
			g += edge.conductance;
			gt += edge.conductance * t;
		}
	}
	double own = 0.0;
	w.temperature(r, own);
	return g > 0.0 ? gt / g : own;
}

// (Stage 271, H6 off) the lab's bath: a reservoir at the room's temperature, made at the first vessel held isothermal
auto Lab::Impl::bath_cell(bool make) -> CellId {
	static const std::string NAME = "(thermostat)";
	World &w = world();
	if (bath.index >= 0 && bath.index < w.cell_count() && w.cell_name(bath) == NAME) {
		return bath;
	}
	bath = CellId{};
	for (int32_t c = 0; c < w.cell_count(); ++c) {
		if (w.cell_name(CellId{ c }) == NAME) {
			return bath = CellId{ c };
		}
	}
	if (make) {
		CellMeta m;
		m.reservoir = true;
		m.reservoir_temperature = w.meta(room).reservoir_temperature;
		bath = w.add_cell(NAME, m);
	}
	return bath;
}

namespace {

// a vessel's column: its cell and its layers
std::vector<CellId> column_cells(CellId top, const std::vector<CellId> &layers) {
	std::vector<CellId> column{ top };
	column.insert(column.end(), layers.begin(), layers.end());
	return column;
}

// the edge between two cells of no phase that is no column's nor a drain's, or none
EdgeId heat_edge(const World &w, CellId a, CellId b) {
	for (const int32_t e : w.edges_of(a)) {
		const Edge &edge = w.edges()[static_cast<size_t>(e)];
		if ((edge.a == b || edge.b == b) && edge.phases == PHASES_NONE && !edge.column && !edge.drain) {
			return EdgeId{ e };
		}
	}
	return EdgeId{};
}

} // namespace

// (Stage 271, H2 off) a massless wall: each of its rings passes on what crosses it, from the cells of its column it
// touches to the cells outside it touches (the room, the vessel it stands in, a flame), as the ring taken out of the
// network would (the star's elimination: g_c g_x / the ring's whole conductance), by an edge from each such cell of its
// column to each such cell outside, made at its first need; what one ring passes between two of its column's cells,
// or between two outside it, is left out (its column's cells conduct between themselves). On again, those edges carry
// nothing. Its rings' own edges are held off by set_knobs' masks: the glass keeps the temperature it had
auto Lab::Impl::set_bypass() -> void {
	World &w = world();
	for (Item &x : items) {
		if (x.kind != Kind::Vessel || x.retired || x.cell.index < 0 || x.rings.empty() || w.meta(x.cell).frozen) {
			continue;
		}
		const bool massless = !knob_on(x, Knob::WallCapacity) && (thermometer_of(x) == nullptr || knob_on(x, Knob::ProbeCapacity));
		const bool lossless = !knob_on(x, Knob::LossRoom);
		const std::vector<CellId> column = column_cells(x.cell, layers_of(x));
		const auto in_column = [&](CellId c) { return std::find(column.begin(), column.end(), c) != column.end(); };
		std::map<std::pair<int32_t, int32_t>, double> want; // {its column's cell, a cell outside}: W/K
		for (size_t k = 0; massless && k < x.rings.size(); ++k) {
			const CellId r = x.rings[k];
			double whole = 0.0;
			std::vector<std::pair<CellId, double>> in, out;
			for (const int32_t e : w.edges_of(r)) {
				const Edge &edge = w.edges()[static_cast<size_t>(e)];
				const CellId other = edge.a == r ? edge.b : edge.a;
				if (!edge.open || edge.phases != PHASES_NONE || edge.column || edge.drain || !(edge.conductance > 0.0) ||
					std::find(x.rings.begin(), x.rings.end(), other) != x.rings.end() || (lossless && (other == room || other == air))) {
					continue;
				}
				whole += edge.conductance;
				(in_column(other) ? in : out).emplace_back(other, edge.conductance);
			}
			for (const auto &[c, gc] : in) {
				for (const auto &[o, go] : out) {
					want[{ c.index, o.index }] += gc * go / whole;
				}
			}
		}
		// the edges it made (saved: `bypass`), each set (one wanted no longer: nothing); one wanted and missing made
		for (const EdgeId e : x.bypass) {
			if (e.index < 0 || static_cast<size_t>(e.index) >= w.edges().size()) {
				continue; // (a save's that names no edge of its world)
			}
			const Edge &edge = w.edges()[static_cast<size_t>(e.index)];
			const auto wanted = want.find({ edge.a.index, edge.b.index });
			const double g = wanted == want.end() ? 0.0 : wanted->second;
			if (wanted != want.end()) {
				want.erase(wanted);
			}
			if (edge.conductance != g && edge.open) {
				w.set_conductance(e, g);
			}
		}
		for (const auto &[pair, g] : want) {
			EdgeId joint;
			if (g > 0.0 && w.connect(CellId{ pair.first }, CellId{ pair.second }, PHASES_NONE, &joint, g) == Refusal::None) {
				x.bypass.push_back(joint);
			}
		}
	}
}

// (Stage 271, H6 off) each layer of an isothermal vessel joined to the lab's bath by an ideal joint; on again, the
// joint carries nothing (the bath, once made, stays: a reservoir holds what it took)
auto Lab::Impl::set_bath() -> void {
	World &w = world();
	CellId b = CellId{};
	for (const Item &x : items) {
		if (x.kind != Kind::Vessel || x.retired || x.cell.index < 0 || w.meta(x.cell).frozen || thermometer_of(x) != nullptr) {
			continue;
		}
		const bool iso = !knob_on(x, Knob::ReactionHeat);
		if (b.index < 0) {
			b = bath_cell(iso);
			if (b.index < 0) {
				continue; // (no bath, none wanted)
			}
		}
		for (const CellId c : column_cells(x.cell, layers_of(x))) {
			const EdgeId e = heat_edge(w, c, b);
			const double g = iso ? IDEAL_W_K : 0.0;
			if (e.index < 0) {
				if (iso) {
					w.connect(c, b, PHASES_NONE, nullptr, g);
				}
			} else if (w.edges()[static_cast<size_t>(e.index)].conductance != g) {
				w.set_conductance(e, g);
			}
		}
	}
}

// (Stage 271, H8 off) a massless thermometer's temperature: what its bulb's glass and cell touch outside itself (its
// stem aside), each by its conductance; touching nothing, none
auto Lab::Impl::probe_k(const Item &x) const -> std::optional<double> {
	const World &w = world();
	std::vector<CellId> bulb = column_cells(x.cell, layers_of(x));
	bulb.insert(bulb.end(), x.rings.begin(), x.rings.end());
	std::vector<CellId> own = bulb;
	if (const int at = stem_of(static_cast<int>(&x - items.data())); at >= 0) {
		const Tube &tube = w.tubes()[static_cast<size_t>(tubings[static_cast<size_t>(at)].tube)];
		own.insert(own.end(), tube.cells.begin(), tube.cells.end());
	}
	const auto mine = [&](CellId c) { return std::find(own.begin(), own.end(), c) != own.end(); };
	double g = 0.0, gt = 0.0;
	for (const CellId c : bulb) {
		for (const int32_t e : w.edges_of(c)) {
			const Edge &edge = w.edges()[static_cast<size_t>(e)];
			const CellId other = edge.a == c ? edge.b : edge.a;
			double t = 0.0;
			if (edge.open && edge.phases == PHASES_NONE && edge.conductance > 0.0 && !mine(other) && w.temperature(other, t) && t > 0.0) {
				g += edge.conductance;
				gt += edge.conductance * t;
			}
		}
	}
	return g > 0.0 ? std::optional<double>(gt / g) : std::nullopt;
}

// At the step's head, after every pass that sets the world (its edges as they stand this step): what the knobs hold off
// along each edge. A lab with no knob set, and none set before, passes by
// (Stage 270) the ideal limits a vessel's rates are read at, in its cell and its layers (a layer grown in the step takes
// its column's). (Stage 909) A limit is set between steps, before anything of the step is moved (World::set_ideal refuses
// once a step's ledger has begun: a pour landing as a layer moves its liquid first), so it is set at the step's head too
auto Lab::Impl::set_ideal_of(const Item &x) -> void {
	static constexpr std::pair<Knob, Ideal> LIMITS[] = { { Knob::Transport, Ideal::Transport }, { Knob::Nucleation, Ideal::Barrier },
		{ Knob::Secondary, Ideal::Secondary }, { Knob::Bubbling, Ideal::Bubbling }, { Knob::Column, Ideal::Mixed }, { Knob::Diffusion, Ideal::Diffusion },
		{ Knob::SaltEffect, Ideal::Concentrations }, // (Stage 386, K6)
		{ Knob::ConductivityOnsager, Ideal::Kohlrausch }, // (Stage 402, S5)
		{ Knob::PressureHead, Ideal::Level }, // (Stage 428, V5)
		{ Knob::MixingSedimentation, Ideal::Sedimentation }, // (Stage 444, M9)
		{ Knob::KineticsSizes, Ideal::Sizes }, // (Stage 509, K7)
		{ Knob::MixingParting, Ideal::Parting }, // (Stage 560, M10)
		{ Knob::MixingSoap, Ideal::Soap }, // (Stage 605, M11)
		{ Knob::MixingBlend, Ideal::Blended }, // (Stage 697, M12)
		{ Knob::MixingOsmosis, Ideal::Osmosis } }; // (Stage 785, M13)
	World &w = world();
	uint16_t ideal = 0;
	for (const auto &[k, i] : LIMITS) {
		ideal |= knob_on(x, k) ? uint16_t{ 0 } : ideal_bit(i);
	}
	std::vector<CellId> cells{ x.cell };
	for (const CellId c : layers_of(x)) {
		cells.push_back(c);
	}
	for (const CellId c : cells) {
		if (w.meta(c).ideal != ideal) {
			w.set_ideal(c, ideal);
		}
	}
}

auto Lab::Impl::set_ideals() -> void {
	if (!knobbed && !any_knob()) {
		return;
	}
	for (const Item &x : items) {
		if (x.kind == Kind::Vessel && !x.retired && x.cell.index >= 0) {
			set_ideal_of(x);
		}
	}
}

auto Lab::Impl::set_knobs() -> void {
	if (!knobbed && !any_knob()) {
		return;
	}
	World &w = world();
	// (Stage 271) a massless wall's edges past its rings, an isothermal vessel's bath: their conductances each step (what
	// they join moves), the edges made first (the masks below see them)
	set_bypass();
	set_bath();
	set_exhausts(); // (Stage 302: after the massless walls' edges)
	const std::array<uint64_t, 4> now{ w.topology_version(), static_cast<uint64_t>(w.edges().size()), knob_revision, areas_stood() };
	if (now != knobs_were) {
		std::vector<uint16_t> want(w.edges().size(), 0);
		const uint16_t heat = process_bit(Process::Heat), work = process_bit(Process::Work);
		for (const Item &x : items) {
			if (x.kind != Kind::Vessel || x.retired || x.cell.index < 0) {
				continue;
			}
			// (H1 off) an adiabatic outside: no heat along any edge from its cells (its column, its rings) to the room or
			// its air, by its wall's outside, its mouth or a bare cell's loss
			if (!knob_on(x, Knob::LossRoom)) {
				std::vector<CellId> cells{ x.cell };
				for (const CellId c : layers_of(x)) {
					cells.push_back(c);
				}
				cells.insert(cells.end(), x.rings.begin(), x.rings.end());
				for (const CellId c : cells) {
					for (const int32_t e : w.edges_of(c)) {
						const Edge &edge = w.edges()[static_cast<size_t>(e)];
						const CellId other = edge.a == c ? edge.b : edge.a;
						if (other == room || other == air) {
							want[static_cast<size_t>(e)] |= heat;
						}
					}
				}
			}
			// (H7 off) its stirrer mixes, and none of its work warms it
			if (!knob_on(x, Knob::StirHeat) && x.stirs.index >= 0 && static_cast<size_t>(x.stirs.index) < want.size()) {
				want[static_cast<size_t>(x.stirs.index)] |= work;
			}
			// (Stage 271) H2 off, its glass holds no heat: no heat along any edge of its rings (set_bypass passes it on);
			// H8 off, a thermometer takes none: no heat along any edge of its cells, its glass's, its stem's
			const bool probe = thermometer_of(x) != nullptr && !knob_on(x, Knob::ProbeCapacity);
			if (probe || !knob_on(x, Knob::WallCapacity)) {
				std::vector<CellId> cells(x.rings.begin(), x.rings.end());
				if (probe) {
					cells.push_back(x.cell);
					for (const CellId c : layers_of(x)) {
						cells.push_back(c);
					}
					if (const int at = stem_of(static_cast<int>(&x - items.data())); at >= 0) {
						const Tube &tube = w.tubes()[static_cast<size_t>(tubings[static_cast<size_t>(at)].tube)];
						cells.insert(cells.end(), tube.cells.begin(), tube.cells.end());
					}
				}
				for (const CellId c : cells) {
					for (const int32_t e : w.edges_of(c)) {
						want[static_cast<size_t>(e)] |= heat;
					}
				}
			}
		}
		// (Stage 271, H9 off) a spirit burner under a vessel: neither its plume nor its light loses heat (set_spirits gives
		// both to the vessel's floor)
		for (const Item &x : items) {
			if (x.spirit.on && !x.retired && x.under >= 0 && x.heats.index >= 0 && !knob_on(x, Knob::BurnerLosses)) {
				for (const EdgeId e : { x.spirit.plume, x.spirit.radiates }) {
					if (e.index >= 0 && static_cast<size_t>(e.index) < want.size()) {
						want[static_cast<size_t>(e.index)] |= heat;
					}
				}
			}
			if (x.gas.on && !x.retired && x.under >= 0 && x.heats.index >= 0 && !knob_on(x, Knob::BurnerLosses)) { // (Stage 514) a Bunsen's
				for (const EdgeId e : { x.gas.plume, x.gas.radiates }) {
					if (e.index >= 0 && static_cast<size_t>(e.index) < want.size()) {
						want[static_cast<size_t>(e.index)] |= heat;
					}
				}
			}
		}
		for (const Item &x : items) {
			if (x.kind != Kind::Vessel || x.retired || x.cell.index < 0) {
				continue;
			}
			set_ideal_of(x);
			// (M8) a split vessel's sides held as its rods and its knob say, where they are not (a divider holds its own)
			const std::vector<std::vector<CellId>> chains = split_share(x) > 0.0 ? chains_of(x) : std::vector<std::vector<CellId>>{};
			if (!chains.empty() && !chains.front().empty() && !(w.meta(chains.front().front()).divider.thickness > 0.0)) {
				const bool held = sides_held(static_cast<int>(&x - items.data()));
				if (w.meta(chains.front().front()).held != held) {
					sim->hold_sides(x.cell, held);
				}
			}
		}
		for (size_t e = 0; e < want.size(); ++e) {
			if (w.edges()[e].off != want[e]) {
				w.set_edge_off(EdgeId{ static_cast<int32_t>(e) }, want[e]);
			}
		}
		knobs_were = now;
	}
	// (Stage 402, W1) each syringe's plunger as its knob says, where it is not (fit again: its hand, its lock as they are)
	for (const Item &x : items) {
		const glass::Vessel *g = x.retired || x.plunges.index < 0 ? nullptr : syringe_of(x);
		if (g != nullptr && w.meta(x.cell).piston.area > 0.0 && w.meta(x.cell).piston.friction != (knob_on(x, Knob::PistonLosses) ? g->plunger_friction : 0.0)) {
			fit_piston(x);
		}
	}
	// (W2) a pump running at what its knob says
	for (Item &x : items) {
		if (x.pumping && x.pump.index >= 0 && x.pump_work.index >= 0) {
			const Edge &e = w.edges()[static_cast<size_t>(x.pump.index)];
			const double eff = pump_efficiency(x);
			if (e.pump_efficiency != eff) {
				w.set_pump(x.pump, e.pump, e.pump_least, eff, x.pump_work);
			}
		}
	}
	knobbed = any_knob();
}

// `knob` (GAME_SPEC §13.19): {"do": "knob", "id", "on", "item"? or "area"?}. The bench's, or an item's or (Stage 360) an
// area's own over it. What is kept is
// what differs from on: the bench's knobs only those off, an item's not one on where the bench's is on too (a bench's
// set on again takes its items' on with it). The screen holds a published level's (its rules); the lab takes any
static_assert(knobs::KNOBS == std::size(knobs::KNOB_IDS));
bool Lab::Impl::cmd_knob(const json &c, std::string &why) {
	const std::string id = c.contains("id") && c.at("id").is_string() ? c.at("id").get<std::string>() : std::string();
	if (knobs::find(id) == nullptr) {
		why = refuse("no_such_knob", "no knob \"{id}\" (data/knobs.json)", { { "id", id } });
		return false;
	}
	if (!c.contains("on") || !c.at("on").is_boolean()) {
		why = refuse("knob_is_on_or_off", "a knob is on or off: {{\"on\": true or false}}");
		return false;
	}
	const bool on = c.at("on").get<bool>();
	if (knobs::is_model(id) && (c.contains("area") || c.contains("item"))) { // (Stage 362) the model's: the bench's alone
		why = refuse("model_knob_bench", "the knob \"{id}\" is the model's, the whole bench's: not an item's or an area's", { { "id", id } });
		return false;
	}
	if (c.contains("area")) { // (Stage 360) an area's own, over the bench's: one on where the bench's is too, none
		const int a = c.at("area").is_number_integer() ? c.at("area").get<int>() : -1;
		if (a < 0 || static_cast<size_t>(a) >= areas.size()) {
			why = refuse("no_such_area", "there is no such area: {value}", { { "value", c.at("area").dump() } });
			return false;
		}
		Area &area = areas[static_cast<size_t>(a)];
		area.knobs.erase(id);
		if (!on || off_anywhere(id)) { // (an on over nothing off is none)
			area.knobs[id] = on;
		}
	} else if (c.contains("item")) {
		const int k = c.at("item").is_string() ? find(c.at("item").get<std::string>()) : -1;
		if (k < 0) {
			why = refuse("no_such_item_knob", "there is no such item to set a knob on: {value}", { { "value", c.at("item").dump() } });
			return false;
		}
		Item &x = items[static_cast<size_t>(k)];
		if (on && !off_anywhere(id)) { // (Stage 360: an area's off too)
			x.knobs.erase(id);
		} else {
			x.knobs[id] = on;
		}
	} else if (on) {
		knobs.erase(id);
		// (Stage 360) the items' and the areas' on taken with it, where no area holds it off
		const bool held = off_anywhere(id);
		for (Item &x : items) {
			if (held) {
				break;
			}
			const auto own = x.knobs.find(id);
			if (own != x.knobs.end() && own->second) {
				x.knobs.erase(own);
			}
		}
		for (Area &area : areas) { // (Stage 360) an area's on, as an item's
			if (held) {
				break;
			}
			const auto own = area.knobs.find(id);
			if (own != area.knobs.end() && own->second) {
				area.knobs.erase(own);
			}
		}
	} else {
		knobs[id] = false;
	}
	if (knobs::is_model(id)) {
		retable(true); // (Stage 362) the world read by its model's tables from the next step; (Stage 370) what it moves warned of
	}
	++knob_revision;
	knobbed = true;
	return true;
}

// `preset` (GAME_SPEC §13.19, Stage 271): {"do": "preset", "id", "on", "item"? or "area"?}: each of its knobs set as `knob` sets it
bool Lab::Impl::cmd_preset(const json &c, std::string &why) {
	const std::string id = c.contains("id") && c.at("id").is_string() ? c.at("id").get<std::string>() : std::string();
	const knobs::Preset *p = knobs::find_preset(id);
	if (p == nullptr) {
		why = refuse("no_such_preset", "no preset \"{id}\" (data/knobs.json)", { { "id", id } });
		return false;
	}
	if (!c.contains("on") || !c.at("on").is_boolean()) {
		why = refuse("knob_is_on_or_off", "a knob is on or off: {{\"on\": true or false}}");
		return false;
	}
	for (const std::string &k : p->off) {
		if (knobs::is_model(k) && (c.contains("item") || c.contains("area"))) {
			continue; // (Stage 362) the model's knobs left to the bench: an item's or an area's preset sets its own
		}
		json one{ { "id", k }, { "on", c.at("on") } };
		for (const char *to : { "item", "area" }) { // (Stage 360: an area's)
			if (c.contains(to)) {
				one[to] = c.at(to);
			}
		}
		if (!cmd_knob(one, why)) {
			return false;
		}
	}
	return true;
}

// `area` (GAME_SPEC §13.19, Stage 360): {"do": "area", "at": [col, row], "size": [w, h], "knobs"?}: a rectangle of the
// bench's squares, its knobs over the bench's for what stands in it, listed after (over) those there are
bool Lab::Impl::cmd_area(const json &c, std::string &why) {
	const auto pair = [&](const char *k, int &a, int &b) {
		if (!c.contains(k) || !c.at(k).is_array() || c.at(k).size() != 2 || !c.at(k).at(0).is_number_integer() || !c.at(k).at(1).is_number_integer()) {
			return false;
		}
		a = c.at(k).at(0).get<int>();
		b = c.at(k).at(1).get<int>();
		return true;
	};
	Area area;
	if (!pair("at", area.col, area.row) || !pair("size", area.w, area.h) || area.w < 1 || area.h < 1 || !on_grid(area.col, area.row, area.w, area.h)) {
		why = refuse("area_off_grid", "an area is a rectangle of the bench's squares, at least one each way, on its grid of {cols} by {rows}: {value}",
			{ { "cols", std::to_string(cols) }, { "rows", std::to_string(rows) }, { "value", c.dump() } });
		return false;
	}
	if (c.contains("knobs")) {
		knobs::Settings set;
		if (!knobs::read(c.at("knobs"), set, why)) {
			why = refuse("area_knobs", "an area's knobs: {why}", { { "why", why } });
			return false;
		}
		for (const auto &[id, on] : set) {
			if (knobs::is_model(id)) { // (Stage 362) the model's knobs are the bench's alone
				why = refuse("model_knob_bench", "the knob \"{id}\" is the model's, the whole bench's: not an item's or an area's", { { "id", id } });
				return false;
			}
			if (!on || off_anywhere(id)) {
				area.knobs[id] = on;
			}
		}
	}
	areas.push_back(std::move(area));
	++knob_revision;
	knobbed = true;
	return true;
}

// `unarea` (Stage 360): {"do": "unarea", "area": N}: the area taken away, its knobs with it
bool Lab::Impl::cmd_unarea(const json &c, std::string &why) {
	const int a = c.contains("area") && c.at("area").is_number_integer() ? c.at("area").get<int>() : -1;
	if (a < 0 || static_cast<size_t>(a) >= areas.size()) {
		why = refuse("no_such_area", "there is no such area: {value}", { { "value", c.contains("area") ? c.at("area").dump() : std::string("none") } });
		return false;
	}
	areas.erase(areas.begin() + a);
	++knob_revision;
	knobbed = true;
	return true;
}

// `law` (GAME_SPEC §7 "Instant and inert reactions", §13.19; Stage 386): {"do": "law", "reaction", "law": "rated" |
// "instant" | "inert" | "table"}: a reaction of the lab's tables given to the simulation at it from the next step, the
// whole bench's; "table" its own again (K1's over it). A reaction its table makes a fast equilibrium has no rate to hold.
// Inert where a vessel holds what it would make or use up: taken, and warned of (the user: warn, never refuse)
bool Lab::Impl::cmd_law(const json &c, std::string &why) {
	const std::string id = c.contains("reaction") && c.at("reaction").is_string() ? c.at("reaction").get<std::string>() : std::string();
	const Reaction *r = nullptr;
	for (const Reaction &one : opened_reactions) {
		r = one.id() == id ? &one : r;
	}
	if (r == nullptr) {
		why = refuse("no_such_reaction", "no reaction \"{id}\" in the lab's tables", { { "id", id } });
		return false;
	}
	const std::string name = c.contains("law") && c.at("law").is_string() ? c.at("law").get<std::string>() : std::string();
	const std::optional<Law> law = law_of(name);
	if (!law && name != "table") {
		why = refuse("no_such_law", "a reaction's law is \"rated\", \"instant\", \"inert\" or \"table\": {value}", { { "value", c.contains("law") ? c.at("law").dump() : std::string("none") } });
		return false;
	}
	const bool rated = r->kinetics().law != chem::Kinetics::Law::Equilibrium && r->kinetics().law != chem::Kinetics::Law::None;
	if (law == Law::Rated && !rated) {
		why = refuse("law_has_no_rate", "the reaction \"{id}\" is a fast equilibrium in its table: it has no rate to hold", { { "id", id } });
		return false;
	}
	if (law) {
		laws[id] = *law;
	} else {
		laws.erase(id);
	}
	retable(true);
	if (law == Law::Inert && sim) { // (each item holding every species of one of its sides, warned of)
		std::string held;
		for (const Item &x : items) {
			bool either = false;
			for (const int side : { -1, 1 }) {
				bool every = true;
				for (const chem::Term &t : r->terms()) {
					if ((t.nu < 0) != (side < 0)) {
						continue;
					}
					bool some = false;
					for (const CellId cell : own_cells(x)) {
						some = some || world().snapshot_cell(cell).amount[static_cast<size_t>(t.species.index)] > 0;
					}
					every = every && some;
				}
				either = either || every;
			}
			if (either && !x.retired) {
				held += (held.empty() ? "" : ", ") + x.id;
			}
		}
		if (!held.empty()) {
			note(Notice::Warning, "",
				"the reaction \"" + id + "\" made inert: it no longer runs where it would (" + held +
					"), held as it is however far from its equilibrium. Set it to \"table\" to undo it");
		}
	}
	++knob_revision;
	return true;
}

} // namespace lab
