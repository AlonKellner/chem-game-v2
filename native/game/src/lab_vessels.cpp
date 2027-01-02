// outlets, shapes, baths, heights, walls, facings, contacts, exchanges, drains, columns (Stage 120: lab.cpp split by area, docs/TDD_120_LAB_SPLIT.md; GAME_SPEC §13)
#include "lab_impl.hpp"
#include "chem/builtin_ids.hpp"
#include "chem/math.hpp"
#include "kinds.hpp"
#include "lab/reasons.hpp"

#include <bit>

namespace lab {

namespace {

// (Stage 766, GAME_SPEC §11 What lies on a floor) a solid's melt: its table's liquid of the same formula, and where the
// two have one Gibbs energy at 1 atm (each's formation enthalpy and entropy, its heat capacity a constant; Newton's
// steps from where the 25 C difference crosses), K; none (0) where it has no such liquid
struct Melt {
	SpeciesId liquid{};
	double kelvin = 0.0;
};

Melt melt_of(const SpeciesTable &table, const SpeciesDef &solid) {
	Melt out;
	if (solid.phase != Phase::Solid || solid.wall || !solid.has_thermo || solid.formula.empty() || !(solid.cp > 0.0)) {
		return out;
	}
	for (int32_t s = 0; s < table.species_count(); ++s) {
		const SpeciesDef &def = table.species(SpeciesId{ s });
		if (def.phase == Phase::Liquid && !def.wall && def.has_thermo && def.formula == solid.formula && def.cp > 0.0 && def.molar_volume > 0.0) {
			constexpr double T0 = 298.15;
			const double dh = def.hf - solid.hf, ds = def.s0 - solid.s0, dcp = def.cp - solid.cp;
			if (!(dh > 0.0) || !(ds > 0.0)) {
				return out;
			}
			double t = dh / ds;
			for (int i = 0; i < 8 && t > 0.0; ++i) {
				const double g = dh + dcp * (t - T0) - t * (ds + dcp * chem::portable::log(t / T0)), slope = -(ds + dcp * chem::portable::log(t / T0));
				if (!(std::fabs(slope) > 0.0)) {
					break;
				}
				t -= g / slope;
			}
			if (t > 0.0) {
				out.liquid = SpeciesId{ s };
				out.kelvin = t;
			}
			return out;
		}
	}
	return out;
}

} // namespace

auto Lab::Impl::set_outlets() -> void {
	for (Item &x : items) {
		const glass::Vessel *g = outlet_of(x);
		if (g == nullptr || x.drains_to < 0 || x.place != Place::On) {
			if (g != nullptr && x.pours_into < 0 && x.owed_m3 != 0.0) {
				// (Stage 174) nothing stands under its tip: no drop hangs there (it is in it still; what has left it is aloft)
				x.owed_m3 = x.drips_m3_s = x.streams_m3_s = 0.0;
				x.owed_began = -1;
			}
			continue;
		}
		const EdgeId edge = drain_from(x, items[static_cast<size_t>(x.drains_to)].cell);
		if (edge.index < 0) {
			continue;
		}
		const Fill held = fill(x);
		// (Stage 569: over its tap where its stem is dry under it, a separating funnel's)
		const double head_m = held.defined ? std::max(g->level(held.condensed * 1e6) - g->tap, 0.0) / 100.0 : 0.0, bore_m = g->tip_bore / 100.0;
		double rate = x.cap * ORIFICE_CD * (PI * bore_m * bore_m / 4.0) * std::sqrt(2.0 * GRAVITY * std::max(head_m, 0.0));
		if (sealed(x) && held.defined && !(g->frit_area > 0.0) && !(g->paper_herzberg_s > 0.0)) {
			// (Stage 569, GAME_SPEC §13 An outlet) its mouth shut: its gas's pressure over the room's drives its liquid out with
			// its head, or holds it up. No more leaves in a step than brings the two level, the gas growing as it goes (at its
			// temperature) and the head falling: p' V = p (V + dV), h' = h - dV / A
			const double p = pressure_pa(x), over = p - world().room_pressure();
			const double heavy = chem::liquid_density(table(), world().snapshot_cell(world().edges()[static_cast<size_t>(edge.index)].a)) * GRAVITY; // Pa / m
			const double drives = over + heavy * head_m, gas = world().meta(x.cell).volume - held.condensed, r = g->radius_inside(g->level(held.condensed * 1e6)) / 100.0;
			if (heavy > 0.0 && drives > 0.0) {
				const double level_at = drives / ((gas > 0.0 ? p / gas : 1.0e30) + (r > 0.0 ? heavy / (PI * r * r) : 0.0)); // m^3
				rate = std::min(x.cap * ORIFICE_CD * (PI * bore_m * bore_m / 4.0) * std::sqrt(2.0 * GRAVITY * drives / heavy), level_at / sim->step_seconds());
			} else {
				rate = 0.0;
			}
		}
		if (g->frit_area > 0.0) {
			// (Stage 85) a filter crucible on a suction flask: through its flat frit by Darcy's law, in proportion to the
			// pressure across it, the suction's and its liquid's own head, as water's viscosity goes. Drained, its residue
			// keeps the water of its pores (its cake's porosity) and its frit its own: a wet cake, which drying takes
			const double kelvin_now = kelvin(x.cell);
			const double over = head_m * 100.0 - g->floor; // cm of liquid over the frit
			const double bar = g->suction_bar + std::max(over, 0.0) * 0.01 * 0.980665;
			rate = over > 0.0 ? x.cap * g->frit_ml_min_cm2_bar / 60.0 * g->frit_area * bar * 1e-6 * chem::solvent_viscosity(table(), 293.15) / chem::cell_liquid_viscosity(table(), world().snapshot_cell(x.cell), kelvin_now) : 0.0;
			// (Stage 508) its last step draws what is left over what its cake keeps, no more: a step's flow under it, as long
			// as the step was, left a cake the drier the longer its last step
			rate = std::min(rate, std::max(liquid_m3(x.cell) - cake_keeps_m3(x, *g), 0.0) / sim->step_seconds());
		} else if (g->paper_herzberg_s > 0.0) {
			// (Stage 59) a filter funnel: through its paper by Darcy's law, every patch of the wetted cone passing water in
			// proportion to the head over it, its stem's column hanging under it: Q = k 2 pi tan(a) / cos(a) (h^3 / 6 +
			// L h^2 / 2), h the liquid's depth in the cone (no higher than its paper), L the stem; k from the paper's
			// Herzberg time (100 mL through 10 cm2 under 10 cm, at 20 C), as water's viscosity goes. Empty of its cone,
			// what is in its stem runs out of it.
			const double h = std::min(head_m * 100.0 - g->stem, g->paper_height);
			if (h > PAPER_DRAINED_CM) { // (under it, the cone is drained: its stem's column falls out of it, as an orifice)
				const double kelvin_now = kelvin(x.cell);
				const double k = 100.0 / (g->paper_herzberg_s * 10.0 * 10.0) * chem::solvent_viscosity(table(), 293.15) / chem::cell_liquid_viscosity(table(), world().snapshot_cell(x.cell), kelvin_now); // cm/s per cm (Stage 108: its own liquid's viscosity)
				const double a = g->cone_half_angle;
				rate = x.cap * k * 2.0 * PI * chem::portable::tan(a) / chem::portable::cos(a) * (h * h * h / 6.0 + g->stem * h * h / 2.0) * 1e-6;
			}
			// (Stage 773, GAME_SPEC §11 A wet solid holds its liquid) its paper's pores and its residue's keep their liquid:
			// through the paper or out of its stem, no step takes it under what they hold (what a drop at its tip already
			// owes counted gone)
			rate = std::min(rate, std::max(liquid_m3(x.cell) - x.owed_m3 - cake_keeps_m3(x, *g), 0.0) / sim->step_seconds());
		}
		// (Stage 174, GAME_SPEC §11 Drops) from its tip: in drops while its law passes less than a stream's rate. Its
		// tip's rim, where a drop hangs, is its bore and its glass about it (TIP_GLASS each side). A
		// filter crucible's frit and a funnel's wet paper have no tip of their own over the liquid: as they were.
		if (g->frit_area > 0.0 || !(g->tip_bore > 0.0)) {
			drain_set(world().set_drain(edge, rate, 0.0, 0.0));
		} else {
			// (The air between) through the air, landing when its fall is over: the outlet's own drain carries nothing
			Outflow out;
			// (Stage 1794) no more than is in it can leave: run empty, it has no stream, and no drop hangs of what is gone
			out.left = std::max(liquid_m3(x), 0.0);
			x.owed_m3 = out.left > 0.0 ? x.owed_m3 : 0.0;
			out.law = out.left > 0.0 ? rate : 0.0;
			out.bore_cm = g->tip_bore;
			out.rim_cm = 0.5 * g->tip_bore + TIP_GLASS;
			aired(x, out, world().edges()[static_cast<size_t>(edge.index)].a, x.drains_to);
			drain_set(world().set_drain(edge, 0.0, 0.0, 0.0));
		}
	}
	air_lands(); // (after the pours and the outlets: what is aloft of a vessel neither saw to)
}

auto Lab::Impl::shape_of(const glass::Vessel *g) -> const Shape & {
	static thread_local std::map<const glass::Vessel *, std::pair<uint64_t, Shape>> cut;
	auto found = cut.find(g);
	if (found == cut.end() || found->second.first != g->serial.id) { // (Stage 1623: another vessel made where one lay is not it)
		Shape shape;
		shape.rings = walls::rings_of(*g);
		shape.rise = g->height / 255.0;
		for (int k = 0; k < 256; ++k) {
			shape.volume.push_back(g->volume_below(k * shape.rise));
		}
		found = cut.insert_or_assign(g, std::make_pair(g->serial.id, std::move(shape))).first;
	}
	return found->second.second;
}

auto Lab::Impl::displaced_cm3(int outer, double y) const -> double {
	const Item &o = items[static_cast<size_t>(outer)];
	const glass::Vessel *g = glass::find(o.glassware, o.nominal_ml);
	double v = 0.0;
	for (const Item &i : items) {
		const glass::Vessel *inner = i.stands_in == outer && !i.retired ? outside_glass(i) : nullptr; // (Stage 783: a burner's too)
		if (g != nullptr && inner != nullptr && y > g->floor) {
			const double lift = lift_of(i); // (Stage 900: held over its floor)
			if (lift > 0.0) {
				v += std::min(y, g->height) - g->floor > lift ? inner->outside_below(std::min(y, g->height) - g->floor - lift) : 0.0;
			} else {
				v += inner->outside_below(std::min(y, g->height) - g->floor);
			}
		}
		// (Stage 110) an electrode's rod, from its foot (the core's size, m)
		if (g != nullptr && is_rod(i) && i.stands_in == outer && !i.retired) {
			const chem::Circuit::Electrode rod;
			const double in = std::min(std::min(y, g->height) - g->floor - rod.foot * 100.0, rod.length * 100.0);
			v += in > 0.0 ? 3.14159265358979323846 * rod.radius * rod.radius * 1e4 * in : 0.0;
		}
	}
	return v;
}

auto Lab::Impl::has_standing(int outer) const -> bool {
	for (const Item &i : items) {
		if (i.stands_in == outer && !i.retired) {
			return true;
		}
	}
	return false;
}

auto Lab::Impl::set_links(const Item &x, const std::vector<walls::Ring> &rings, const SpeciesDef *wall) -> void {
	// (Stage 53) along the glass, between the rings' middles; (Stage 271) H3 off, of no resistance
	if (wall == nullptr || rings.size() != x.rings.size()) {
		return;
	}
	for (size_t k = 1; k < x.rings.size(); ++k) {
		for (const int32_t e : world().edges_of(x.rings[k])) {
			const Edge &edge = world().edges()[static_cast<size_t>(e)];
			if (edge.a == x.rings[k - 1] || edge.b == x.rings[k - 1]) {
				const double want = (x.walls_knobs & WALL_GLASS) ? IDEAL_W_K : ring_link_w_k(rings, k, wall->conductivity);
				if (edge.conductance != want) {
					world().set_conductance(EdgeId{ e }, want);
				}
			}
		}
	}
}

auto Lab::Impl::profile_wall(Item &x, const glass::Vessel &g, const std::vector<walls::Ring> &rings, const SpeciesDef &wall, const std::vector<double> &ring_k,
		const std::map<int32_t, double> &cell_temperature, const std::vector<double> &conductances, const std::vector<double> &from,
		const std::vector<double> &to, std::vector<double> &scale) -> void {
	const auto cell_k = [&](CellId c) {
		const auto found = cell_temperature.find(c.index);
		if (found != cell_temperature.end()) {
			return found->second;
		}
		double t = 0.0;
		return sim->temperature(c, t) ? t : 0.0;
	};
	// what each ring loses outside: every edge of its own that carries heat to what is not its vessel's (the room's,
	// a lit oven's, what it faces in a vessel it stands in), read from the world's edges as they stand (a loaded lab's
	// lists of them are found again later in its first step; its facings set plain this step, face); the temperature
	// it loses toward. Each over its stretch: a facing's over what it faces (the bath's liquid to its level, its gas
	// over that), its outside to the room over what stands over the other's brim, any other over the whole ring
	struct Out {
		size_t ring;
		double from, to, w, k;
	};
	std::vector<Out> outs;
	std::array<double, 3> capacity{};
	const uint16_t heat_bit = chem::process_bit(chem::Process::Heat);
	for (size_t k = 1; k < 3; ++k) {
		for (const int32_t at : world().edges_of(x.rings[k])) {
			const Edge &e = world().edges()[static_cast<size_t>(at)];
			const CellId other = e.a == x.rings[k] ? e.b : e.a;
			const bool own = std::find(x.rings.begin(), x.rings.end(), other) != x.rings.end() ||
				std::any_of(x.contacts.begin(), x.contacts.end(), [&](const Item::Contact &c) { return c.cell == other; });
			if (!e.open || e.phases != PHASES_NONE || !(e.conductance > 0.0) || (e.off & heat_bit) != 0 || own) {
				continue;
			}
			const double t = other == room ? world().meta(room).reservoir_temperature : cell_k(other);
			if (!(t > 0.0)) {
				continue;
			}
			std::vector<std::array<double, 3>> pieces{ { rings[k].from, rings[k].to, e.conductance } };
			for (size_t fi = 0; fi < x.facing.size() && fi < x.facing_pieces.size(); ++fi) {
				if (x.facing[fi].edge.index == at && x.facing[fi].ring == k && !x.facing_pieces[fi].empty()) {
					pieces = x.facing_pieces[fi];
					double plain = 0.0;
					for (const std::array<double, 3> &piece : pieces) {
						plain += piece[2];
					}
					if (e.conductance > plain + 1e-12 * e.conductance) {
						pieces.push_back({ rings[k].from, rings[k].to, e.conductance - plain }); // (a disc: its ring's)
					}
				}
			}
			if (k < x.outside.size() && x.outside[k].index == at && k < x.room_span.size() && x.room_span[k].second > x.room_span[k].first + 1e-9) {
				pieces = { { x.room_span[k].first, x.room_span[k].second, e.conductance } };
			}
			for (const std::array<double, 3> &piece : pieces) {
				double a = std::clamp(piece[0], rings[k].from, rings[k].to), b = std::clamp(piece[1], rings[k].from, rings[k].to);
				if (!(b > a + 1e-9)) {
					a = rings[k].from;
					b = rings[k].to;
				}
				if (piece[2] > 0.0) {
					outs.push_back(Out{ k, a, b, piece[2], t });
				}
			}
		}
		capacity[k] = chem::thermal_state(table(), world().snapshot_cell(x.rings[k]), &world().meta(x.rings[k])).heat_capacity;
	}
	// the stretches: cut at the split and wherever a contact's or an outside's stretch ends
	std::vector<double> cuts{ g.floor, rings[1].to, g.height };
	for (size_t ci = 0; ci < x.contacts.size(); ++ci) {
		if (to[ci] > from[ci]) {
			cuts.push_back(from[ci]);
			cuts.push_back(to[ci]);
		}
	}
	for (const Out &o : outs) {
		cuts.push_back(o.from);
		cuts.push_back(o.to);
	}
	for (double &c : cuts) {
		c = std::clamp(c, g.floor, g.height);
	}
	std::sort(cuts.begin(), cuts.end());
	cuts.erase(std::unique(cuts.begin(), cuts.end(), [](double a, double b) { return b - a < 1e-9; }), cuts.end());
	std::vector<walls::Segment> segments;
	for (size_t i = 0; i + 1 < cuts.size(); ++i) {
		const double y0 = cuts[i], y1 = cuts[i + 1], ym = 0.5 * (y0 + y1);
		if (!(y1 - y0 > 1e-9)) {
			continue;
		}
		const size_t k = ym < rings[1].to ? 1 : 2;
		const walls::Ring &r = rings[k];
		const double ring_m = std::max(r.to - r.from, 1e-9) * 1e-2;
		const double ri = g.radius_inside(ym), ro = g.radius_outside(ym);
		walls::Segment sg;
		sg.length = (y1 - y0) * 1e-2;
		sg.along = wall.conductivity * std::max(ro - ri, 0.0) * 1e-2 * PI * (ri + ro) * 1e-2;
		sg.heat = capacity[k] / ring_m;
		double in_w = 0.0, in_wk = 0.0;
		for (size_t ci = 0; ci < x.contacts.size(); ++ci) {
			const Item::Contact &c = x.contacts[ci];
			if (c.ring == k && to[ci] > from[ci] && ym > from[ci] && ym < to[ci] && conductances[ci] > 0.0) {
				const double per_m = conductances[ci] / ((to[ci] - from[ci]) * 1e-2), t = cell_k(c.cell);
				if (t > 0.0) {
					in_w += per_m;
					in_wk += per_m * t;
				}
			}
		}
		sg.inside = in_w;
		sg.inside_k = in_w > 0.0 ? in_wk / in_w : 0.0;
		double out_w = 0.0, out_wk = 0.0;
		for (const Out &o : outs) {
			if (o.ring == k && ym > o.from && ym < o.to) {
				const double per_m = o.w / ((o.to - o.from) * 1e-2);
				out_w += per_m;
				out_wk += per_m * o.k;
			}
		}
		sg.outside = out_w;
		sg.outside_k = out_w > 0.0 ? out_wk / out_w : 0.0;
		segments.push_back(sg);
	}
	const double split_m = (rings[1].to - g.floor) * 1e-2, length_m = (g.height - g.floor) * 1e-2;
	// (WP3) held within its bounds at its knots' heights, where what lies on it is read, to half the grid its
	// temperatures are read on
	std::vector<double> reads;
	for (const walls::Ring &r : walls::knots_of(g)) {
		reads.push_back((0.5 * (r.from + r.to) - g.floor) * 1e-2);
	}
	x.profile = walls::Profile(std::move(segments), ring_k[0], split_m, ring_k[1], ring_k[2], std::move(reads), 0.5 * WALL_GRID_K);
	++x.profile_made; // (Stage 714: its hoop stress read again)
	x.profile_wet_k = ring_k[1];
	x.profile_dry_k = ring_k[2];
	x.profile_from = g.floor;
	// each contact by what its stretch of the profile passes: over the ring's mean, the profile's there
	for (size_t ci = 0; ci < x.contacts.size(); ++ci) {
		const Item::Contact &c = x.contacts[ci];
		const double t = cell_k(c.cell);
		if (c.ring == 0 || !(to[ci] > from[ci]) || !(t > 0.0)) {
			continue;
		}
		const double ring = ring_k[c.ring] - t;
		const double there = x.profile.mean((from[ci] - g.floor) * 1e-2, (to[ci] - g.floor) * 1e-2) - t;
		scale[ci] = std::fabs(ring) > 1e-6 ? std::clamp(there / ring, 0.0, 10.0) : 1.0;
	}
	// the junctions: the steady profile's heat through each over the steady means' difference (where the two agree in
	// sign: heat never runs up between two means; else the glass between the rings' middles, Stage 53's)
	const auto junction = [&](double heat, double difference, size_t k) {
		const double plain = ring_link_w_k(rings, k, wall.conductivity);
		const double own = x.profile.admittance_w_k(k == 1 ? 0 : 1);
		if (!(own > 0.0)) {
			return plain;
		}
		// (Stage 663, docs/TDD_663_WALL_JUNCTIONS.md) the steady heat over the steady means' difference has a pole where
		// the two means meet while heat still runs: the least-squares G of G d = q and G = own, the second weighted by a
		// quarter of (q / own)^2. The ratio where it is the glass's own, the glass's own where the means meet (never past
		// 1.62 of it), nought where heat and difference disagree; continuous in both. (A full weight held a crucible's
		// junction under its ratio; a tenth let the supply lab's thin layers break J3)
		const double lambda = 0.25 * (heat / own) * (heat / own), under = difference * difference + lambda;
		const double g = under > 0.0 ? std::max((heat * difference + lambda * own) / under, 0.0) : own;
		return g;
	};
	const double wet_ss = x.profile.steady_mean(0.0, split_m), dry_ss = x.profile.steady_mean(split_m, length_m);
	const std::array<double, 3> want{ 0.0, junction(x.profile.steady_heat(0.0), ring_k[0] - wet_ss, 1), junction(x.profile.steady_heat(split_m), wet_ss - dry_ss, 2) };
	for (size_t k = 1; k < 3; ++k) {
		for (const int32_t e : world().edges_of(x.rings[k])) {
			const Edge &edge = world().edges()[static_cast<size_t>(e)];
			if ((edge.a == x.rings[k - 1] || edge.b == x.rings[k - 1]) && edge.phases == PHASES_NONE && edge.deposit == 0.0 && edge.conductance != want[k]) {
				world().set_conductance(EdgeId{ e }, want[k]);
			}
		}
	}
}

auto Lab::Impl::set_knots() -> void {
	constexpr size_t N = walls::KNOTS;
	for (Item &x : items) {
		const glass::Vessel *g = x.rings.size() == 3 && !x.retired && !world().meta(x.cell).frozen ? glass::find(x.glassware, x.nominal_ml) : nullptr;
		if (g == nullptr || !(x.profile.length() > 0.0)) {
			// (no profile: each face read as one, at its cell's temperature, as before Stage 591; what lies there still
			// kept at its knots, each side its own)
			for (const auto &[edge, which] : x.face_knots) {
				if (edge >= 0 && static_cast<size_t>(edge) < world().edges().size()) {
					world().set_face_knots(EdgeId{ edge }, FaceKnots{});
				}
			}
			x.face_knots.clear();
			if (g == nullptr) {
				continue;
			}
		}
		const double split_cm = wall_split(x, g); // (its cells' glass says where: the profile's may be a step behind)
		const auto knot_from = [&](size_t j) { return walls::knot_from(*g, j); };
		const auto owner = [&](size_t j) { return 0.5 * (knot_from(j) + knot_from(j + 1)) < split_cm ? size_t{ 1 } : size_t{ 2 }; };
		// what lies at the knots, brought to what each cell holds besides its glass: scaled where it lay; spread by area
		// where none of it lay (what a strip of glass brought, a save's first step)
		std::vector<std::pair<int32_t, std::vector<double>>> lying, lying_out;
		for (size_t k = 1; k < 3; ++k) {
			const CellState &st = world().snapshot_cell(x.rings[k]);
			for (size_t s = st.amount.first(); s < st.amount.size(); s = st.amount.after(s)) {
				if (st.amount[s] <= 0 || table().species(SpeciesId{ static_cast<int32_t>(s) }).wall) {
					continue;
				}
				auto row = std::find_if(lying.begin(), lying.end(), [&](const auto &l) { return l.first == static_cast<int32_t>(s); });
				if (row == lying.end()) {
					lying.emplace_back(static_cast<int32_t>(s), std::vector<double>(N, 0.0));
					lying_out.emplace_back(static_cast<int32_t>(s), std::vector<double>(N, 0.0));
					row = lying.end() - 1;
				}
				std::vector<double> &out_row = lying_out[static_cast<size_t>(row - lying.begin())].second;
				const auto was = std::find_if(x.lying.begin(), x.lying.end(), [&](const auto &l) { return l.first == static_cast<int32_t>(s); });
				const auto was_out = std::find_if(x.lying_out.begin(), x.lying_out.end(), [&](const auto &l) { return l.first == static_cast<int32_t>(s); });
				const auto laid = std::find_if(x.laid_at.begin(), x.laid_at.end(), [&](const auto &l) { return l.first == static_cast<int32_t>(s); });
				// where a gain is laid: by the weights its maker gave, else by the glass's inside area
				std::vector<double> weight(N, 0.0);
				double there = 0.0, weights = 0.0;
				for (size_t j = 0; j < N; ++j) {
					if (owner(j) == k) {
						there += was != x.lying.end() ? std::max(was->second[j], 0.0) : 0.0;
						weight[j] = laid != x.laid_at.end() && j < laid->second.size() ? std::max(laid->second[j], 0.0) : 0.0;
						weights += weight[j];
					}
				}
				const bool laid_outside = weights > 0.0; // (a flame's soot, by its weights: on the outside)
				for (size_t j = 0; j < N && !(weights > 0.0); ++j) {
					weight[j] = owner(j) == k ? walls::inside_between(*g, knot_from(j), knot_from(j + 1)) : 0.0;
					weights += weight[j];
				}
				// what it holds over what lay there: a gain laid by the weights, a loss taken from each knot by its share, each
				// side's by its share there. (What its faces took and gave is laid already, follow_knots, each on its side;
				// a gain its maker laid by its weights is a flame's soot, outside; any other the inside's)
				const double amount = static_cast<double>(st.amount[s]);
				for (size_t j = 0; j < N; ++j) {
					if (owner(j) == k) {
						const double before = was != x.lying.end() ? std::max(was->second[j], 0.0) : 0.0;
						const double out_before = was_out != x.lying_out.end() ? std::clamp(was_out->second[j], 0.0, before) : 0.0;
						const double gain = amount >= there && weights > 0.0 ? (amount - there) * weight[j] / weights : 0.0;
						row->second[j] = amount >= there ? before + gain : before * amount / there;
						out_row[j] = std::min(amount >= there ? out_before + (laid_outside ? gain : 0.0) : out_before * amount / there, row->second[j]);
					}
				}
			}
		}
		x.lying = std::move(lying);
		x.lying_out = std::move(lying_out);
		// its floor's: a loss from each side by its share, a gain the inside's
		{
			const CellState &st = world().snapshot_cell(x.rings[0]);
			std::vector<std::pair<int32_t, std::array<double, 2>>> floor;
			for (const auto &[species, two] : x.floor_out) {
				const double amount = static_cast<double>(st.amount[static_cast<size_t>(species)]);
				if (amount > 0.0 && two[0] > 0.0) {
					const double out = two[1] > amount ? two[0] * amount / two[1] : two[0];
					floor.emplace_back(species, std::array<double, 2>{ std::min(out, amount), amount });
				}
			}
			x.floor_out = std::move(floor);
		}
		if (!(x.profile.length() > 0.0)) {
			continue;
		}
		// each face of its wet and dry walls: the knots its stretch takes in, each by its share of the stretch's inside
		// (those read last step and not now read as one: a loaded lab has none of them, so neither may this one)
		for (const auto &[edge, which] : x.face_knots) {
			if (edge >= 0 && static_cast<size_t>(edge) < world().edges().size()) {
				world().set_face_knots(EdgeId{ edge }, FaceKnots{});
			}
		}
		x.face_knots.clear();
		const std::vector<walls::Ring> rings = rings_now(x, g);
		const auto read = [&](EdgeId edge, size_t k, double from, double to, bool outer) {
			if (edge.index < 0 || !(world().edges()[static_cast<size_t>(edge.index)].deposit > 0.0)) {
				return;
			}
			FaceKnots out;
			std::vector<size_t> which;
			double whole = 0.0;
			for (size_t j = 0; j < N; ++j) {
				const double a = std::max(from, knot_from(j)), b = std::min(to, knot_from(j + 1));
				if (owner(j) == k && b > a) {
					const double area = walls::inside_between(*g, a, b);
					const double mid = 0.5 * (a + b);
					out.knots.push_back(FaceKnot{ area, std::max(x.profile.at((mid - x.profile_from) * 1e-2), 1.0) });
					which.push_back(j);
					whole += area;
				}
			}
			if (out.knots.empty() || !(whole > 0.0)) {
				world().set_face_knots(edge, FaceKnots{});
				return;
			}
			for (FaceKnot &kn : out.knots) {
				kn.share /= whole;
			}
			// (its own side's alone: an inside face takes nothing of what lies outside, Stage 591, question 76)
			const CellState &st = world().snapshot_cell(x.rings[k]);
			for (size_t row = 0; row < x.lying.size(); ++row) {
				const auto &[species, at] = x.lying[row];
				const std::vector<double> *outs = row < x.lying_out.size() && x.lying_out[row].first == species ? &x.lying_out[row].second : nullptr;
				const double amount = static_cast<double>(st.amount[static_cast<size_t>(species)]);
				std::vector<double> shares(which.size(), 0.0);
				for (size_t i = 0; i < which.size(); ++i) {
					const double out_there = outs != nullptr ? std::clamp((*outs)[which[i]], 0.0, std::max(at[which[i]], 0.0)) : 0.0;
					shares[i] = amount > 0.0 ? (outer ? out_there : std::max(at[which[i]], 0.0) - out_there) / amount : 0.0;
				}
				out.lies.emplace_back(species, std::move(shares));
			}
			world().set_face_knots(edge, std::move(out));
			x.face_knots[edge.index] = std::move(which);
		};
		for (size_t ci = 0; ci < x.contacts.size() && ci < x.contact_span.size(); ++ci) {
			if (x.contacts[ci].ring > 0) {
				read(x.contacts[ci].edge, x.contacts[ci].ring, x.contact_span[ci].first, x.contact_span[ci].second, false);
			}
		}
		for (size_t k = 1; k < 3 && k < x.room_faces.size(); ++k) {
			read(x.room_faces[k], k, k < x.room_span.size() && x.room_span[k].second > x.room_span[k].first ? x.room_span[k].first : rings[k].from,
				k < x.room_span.size() && x.room_span[k].second > x.room_span[k].first ? x.room_span[k].second : rings[k].to, true);
		}
		for (size_t fi = 0; fi < x.facing.size() && fi < x.facing_span.size(); ++fi) {
			if (x.facing[fi].ring > 0) {
				read(x.facing[fi].edge, x.facing[fi].ring, x.facing_span[fi].first, x.facing_span[fi].second, true);
			}
		}
	}
}

auto Lab::Impl::knots_held(const Item &x, size_t k, SpeciesId species, double mol, int side) const -> std::vector<double> {
	// (Stage 591) a wall cell's `mol` of a species over the knots it owns, as it lies there (none lying: by area); of one
	// side's, as that side's lies there
	const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml);
	if (g == nullptr || x.rings.size() != 3 || k == 0 || k > 2) {
		return {};
	}
	const double split = wall_split(x, g);
	const auto owns = [&](size_t j) { return (0.5 * (walls::knot_from(*g, j) + walls::knot_from(*g, j + 1)) < split ? size_t{ 1 } : size_t{ 2 }) == k; };
	const auto row = std::find_if(x.lying.begin(), x.lying.end(), [&](const auto &l) { return l.first == species.index; });
	const auto outs = std::find_if(x.lying_out.begin(), x.lying_out.end(), [&](const auto &l) { return l.first == species.index; });
	std::vector<double> out(walls::KNOTS, 0.0), weight(walls::KNOTS, 0.0);
	double there = 0.0, area = 0.0;
	for (size_t j = 0; j < walls::KNOTS; ++j) {
		if (owns(j)) {
			const double all = row != x.lying.end() ? std::max(row->second[j], 0.0) : 0.0;
			const double outside = outs != x.lying_out.end() ? std::clamp(outs->second[j], 0.0, all) : 0.0;
			weight[j] = side < 0 ? all : (side == 1 ? outside : all - outside);
			there += weight[j];
			area += walls::inside_between(*g, walls::knot_from(*g, j), walls::knot_from(*g, j + 1));
		}
	}
	for (size_t j = 0; j < walls::KNOTS; ++j) {
		if (owns(j)) {
			out[j] = there > 0.0 ? mol * weight[j] / there : (area > 0.0 ? mol * walls::inside_between(*g, walls::knot_from(*g, j), walls::knot_from(*g, j + 1)) / area : 0.0);
		}
	}
	return out;
}

auto Lab::Impl::outside_share(const Item &x, size_t k, SpeciesId species) const -> double {
	// (Stage 591, question 76) of what a ring holds of a species, the share that lies outside: its knots' (its floor's)
	if (k == 0) {
		const auto row = std::find_if(x.floor_out.begin(), x.floor_out.end(), [&](const auto &l) { return l.first == species.index; });
		const double amount = x.rings.empty() ? 0.0 : static_cast<double>(world().snapshot_cell(x.rings[0]).amount[static_cast<size_t>(species.index)]);
		return row != x.floor_out.end() && amount > 0.0 ? std::clamp(row->second[0] / amount, 0.0, 1.0) : 0.0;
	}
	const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml);
	if (g == nullptr || x.rings.size() != 3 || k > 2) {
		return 0.0;
	}
	const double split = wall_split(x, g);
	const auto row = std::find_if(x.lying.begin(), x.lying.end(), [&](const auto &l) { return l.first == species.index; });
	const auto outs = std::find_if(x.lying_out.begin(), x.lying_out.end(), [&](const auto &l) { return l.first == species.index; });
	double all = 0.0, outside = 0.0;
	for (size_t j = 0; row != x.lying.end() && j < walls::KNOTS; ++j) {
		if ((0.5 * (walls::knot_from(*g, j) + walls::knot_from(*g, j + 1)) < split ? size_t{ 1 } : size_t{ 2 }) == k) {
			const double here = std::max(row->second[j], 0.0);
			all += here;
			outside += outs != x.lying_out.end() ? std::clamp(outs->second[j], 0.0, here) : 0.0;
		}
	}
	return all > 0.0 ? outside / all : 0.0;
}

auto Lab::Impl::outside_face(const Item &x, EdgeId edge) const -> bool {
	// (Stage 591) a face of its wall whose gas is not its own column's: its outside's (the room's, an oven's, what it
	// stands in)
	const Edge &e = world().edges()[static_cast<size_t>(edge.index)];
	const CellId ring = std::find(x.rings.begin(), x.rings.end(), e.a) != x.rings.end() ? e.a : e.b;
	const CellId gas = ring == e.a ? e.b : e.a;
	if (gas == x.cell) {
		return false;
	}
	for (const CellId c : layers_of(x)) {
		if (c == gas) {
			return false;
		}
	}
	return true;
}

auto Lab::Impl::follow_knots() -> std::string {
	// what each face took and gave in the step, at its knot, on its side (Stage 591, question 76: a face whose gas is its
	// vessel's own the inside's, any other the outside's); a face read as one (no knot), over its cell's knots: taken by
	// their inside area, given back by what lies there on its side; its floor's, its outside's share kept
	constexpr size_t N = walls::KNOTS;
	struct Seen {
		size_t item = 0;
		int32_t species = -1;
		std::vector<double> in, out;
		std::vector<walls::SideRow> rows;
	};
	std::vector<Seen> seen;
	const auto rows_of = [&](Item &x, int32_t species) {
		auto row = std::find_if(x.lying.begin(), x.lying.end(), [&](const auto &l) { return l.first == species; });
		if (row == x.lying.end()) {
			x.lying.emplace_back(species, std::vector<double>(N, 0.0));
			row = x.lying.end() - 1;
		}
		auto outs = std::find_if(x.lying_out.begin(), x.lying_out.end(), [&](const auto &l) { return l.first == species; });
		if (outs == x.lying_out.end()) {
			x.lying_out.emplace_back(species, std::vector<double>(N, 0.0));
			outs = x.lying_out.end() - 1;
			row = std::find_if(x.lying.begin(), x.lying.end(), [&](const auto &l) { return l.first == species; });
		}
		return std::pair<std::vector<double> *, std::vector<double> *>{ &row->second, &outs->second };
	};
	for (const Deposited &d : sim->deposited()) {
		const Edge &e = world().edges()[static_cast<size_t>(d.edge.index)];
		for (size_t index = 0; index < items.size(); ++index) {
			Item &x = items[index];
			const auto ring = std::find(x.rings.begin(), x.rings.end(), e.a);
			if (x.rings.size() != 3 || ring == x.rings.end()) {
				continue;
			}
			const size_t k = static_cast<size_t>(ring - x.rings.begin());
			const bool outside = outside_face(x, d.edge);
			const double q = (d.taken ? 1.0 : -1.0) * static_cast<double>(d.quanta);
			if (k == 0) {
				auto row = std::find_if(x.floor_out.begin(), x.floor_out.end(), [&](const auto &l) { return l.first == d.solid.index; });
				if (row == x.floor_out.end() && outside && q > 0.0) {
					x.floor_out.emplace_back(d.solid.index, std::array<double, 2>{ 0.0, static_cast<double>(world().snapshot_cell(x.rings[0]).amount[static_cast<size_t>(d.solid.index)]) - q });
					row = x.floor_out.end() - 1;
				}
				if (row != x.floor_out.end()) {
					row->second[0] = std::max(row->second[0] + (outside ? q : 0.0), 0.0);
					row->second[1] += q;
				}
				break;
			}
			const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml);
			if (g == nullptr) {
				break;
			}
			auto [all, outs] = rows_of(x, d.solid.index);
			auto at = std::find_if(seen.begin(), seen.end(), [&](const Seen &v) { return v.item == index && v.species == d.solid.index; });
			if (at == seen.end()) {
				Seen v{ index, d.solid.index, std::vector<double>(N, 0.0), *outs, {} };
				for (size_t j = 0; j < N; ++j) {
					v.in[j] = (*all)[j] - (*outs)[j];
				}
				seen.push_back(std::move(v));
				at = seen.end() - 1;
			}
			const auto lay = [&](size_t j, double quanta) {
				(*all)[j] += quanta;
				(*outs)[j] += outside ? quanta : 0.0;
				at->rows.push_back(walls::SideRow{ j, outside, quanta });
			};
			const auto found = x.face_knots.find(d.edge.index);
			if (d.knot >= 0 && found != x.face_knots.end() && static_cast<size_t>(d.knot) < found->second.size()) {
				lay(found->second[static_cast<size_t>(d.knot)], q);
				break;
			}
			const double split = wall_split(x, g);
			std::vector<double> weight(N, 0.0);
			double weights = 0.0;
			for (size_t j = 0; j < N; ++j) {
				if ((0.5 * (walls::knot_from(*g, j) + walls::knot_from(*g, j + 1)) < split ? size_t{ 1 } : size_t{ 2 }) == k) {
					const double side = outside ? (*outs)[j] : (*all)[j] - (*outs)[j];
					weight[j] = q < 0.0 ? std::max(side, 0.0) : walls::inside_between(*g, walls::knot_from(*g, j), walls::knot_from(*g, j + 1));
					weights += weight[j];
				}
			}
			for (size_t j = 0; j < N && !(weights > 0.0); ++j) { // (given back where none lies on its side: by area)
				weight[j] = (0.5 * (walls::knot_from(*g, j) + walls::knot_from(*g, j + 1)) < split ? size_t{ 1 } : size_t{ 2 }) == k ? walls::inside_between(*g, walls::knot_from(*g, j), walls::knot_from(*g, j + 1)) : 0.0;
				weights += weight[j];
			}
			for (size_t j = 0; j < N && weights > 0.0; ++j) {
				if (weight[j] > 0.0) {
					lay(j, q * weight[j] / weights);
				}
			}
			break;
		}
	}
	// (WP2, by side) each wall's two sides moved at each knot by their own faces' rows alone
	std::string failed;
	for (const Seen &v : seen) {
		const Item &x = items[v.item];
		const auto row = std::find_if(x.lying.begin(), x.lying.end(), [&](const auto &l) { return l.first == v.species; });
		const auto outs = std::find_if(x.lying_out.begin(), x.lying_out.end(), [&](const auto &l) { return l.first == v.species; });
		std::vector<double> in(N, 0.0), out = outs != x.lying_out.end() ? outs->second : std::vector<double>(N, 0.0);
		for (size_t j = 0; j < N && row != x.lying.end(); ++j) {
			in[j] = row->second[j] - out[j];
		}
		if (const std::string wp2 = walls::check_WP2_sides(v.rows, v.in, v.out, in, out); !wp2.empty() && failed.empty()) {
			failed = x.id + ": " + wp2;
		}
	}
	// what burnt off a wall cell's face, from its knots by how fast each burnt (burnt_at) and what lay there; a knot
	// gives no more than lay on it, the rest from the others by what lies on them
	for (const BurntOff &b : sim->burnt_off()) {
		for (Item &x : items) {
			const auto face = std::find(x.room_faces.begin(), x.room_faces.end(), b.edge);
			const size_t k = static_cast<size_t>(face - x.room_faces.begin());
			if (face == x.room_faces.end() || k == 0 || k > 2 || x.burnt_at.size() != walls::KNOTS || x.rings.size() != 3) {
				continue;
			}
			const auto row = std::find_if(x.lying.begin(), x.lying.end(), [&](const auto &l) { return l.first == b.solid.index; });
			if (row != x.lying.end()) {
				const std::vector<double> held = knots_held(x, k, b.solid, 1.0); // (the cell's own knots, by what lies there)
				std::vector<double> &at = row->second;
				double left = static_cast<double>(b.quanta), weights = 0.0;
				for (size_t j = 0; j < walls::KNOTS; ++j) {
					weights += held[j] > 0.0 ? std::max(at[j], 0.0) * x.burnt_at[j] : 0.0;
				}
				// (burnt from its outside, the room's face: the outside's first)
				const auto outs = std::find_if(x.lying_out.begin(), x.lying_out.end(), [&](const auto &l) { return l.first == b.solid.index; });
				const auto take = [&](size_t j, double off) {
					at[j] -= off;
					if (outs != x.lying_out.end()) {
						outs->second[j] = std::clamp(outs->second[j] - off, 0.0, std::max(at[j], 0.0));
					}
				};
				for (size_t j = 0; j < walls::KNOTS && weights > 0.0; ++j) {
					const double off = held[j] > 0.0 ? std::min(static_cast<double>(b.quanta) * std::max(at[j], 0.0) * x.burnt_at[j] / weights, std::max(at[j], 0.0)) : 0.0;
					take(j, off);
					left -= off;
				}
				double rest = 0.0;
				for (size_t j = 0; j < walls::KNOTS; ++j) {
					rest += held[j] > 0.0 ? std::max(at[j], 0.0) : 0.0;
				}
				for (size_t j = 0; j < walls::KNOTS && left > 0.0 && rest > 0.0; ++j) {
					take(j, held[j] > 0.0 ? std::min(left, rest) * std::max(at[j], 0.0) / rest : 0.0);
				}
			}
			break;
		}
	}
	return failed;
}

auto Lab::Impl::along_glass(const Item &x) const -> EdgeId {
	for (const int32_t e : world().edges_of(x.rings[1])) {
		const Edge &edge = world().edges()[static_cast<size_t>(e)];
		if ((edge.a == x.rings[2] || edge.b == x.rings[2]) && edge.phases == PHASES_NONE && edge.deposit == 0.0) {
			return EdgeId{ e };
		}
	}
	return EdgeId{};
}

auto Lab::Impl::mark_glass(const Item &x) -> void {
	if (const EdgeId along = along_glass(x); along.index >= 0 && !world().edges()[static_cast<size_t>(along.index)].glass) {
		world().set_glass(along, true);
	}
}

auto Lab::Impl::move_splits() -> void {
	// (Stage 591) each wall's split where set_walls found its liquid's level: last before the step (a transfer)
	for (Item &x : items) {
		if (x.split_to >= 0.0 && x.rings.size() == 3 && !x.retired) {
			const double to = x.split_to;
			x.split_to = -1.0;
			mid_step = move_split(x, glass::find(x.glassware, x.nominal_ml), to) || mid_step;
		}
	}
}

auto Lab::Impl::move_split(Item &x, const glass::Vessel *g, double split) -> bool {
	// (Stage 591) the wet wall's share of the wall's glass at the new split; the strip between moved from the cell that
	// held it to the other along their edge, with what lies at the knots that change cell, carrying its enthalpy there
	if (x.rings.size() != 3 || g == nullptr) {
		return false;
	}
	const double was_at = wall_split(x, g);
	const auto crosses = [&](size_t j) {
		const double mid = 0.5 * (walls::knot_from(*g, j) + walls::knot_from(*g, j + 1));
		return (mid < was_at) != (mid < split);
	};
	const std::vector<walls::Ring> to = walls::rings_at(*g, split);
	const double share = to[1].glass_cm3 / std::max(to[1].glass_cm3 + to[2].glass_cm3, 1e-300);
	const CellState &wet = world().snapshot_cell(x.rings[1]), &dry = world().snapshot_cell(x.rings[2]);
	int64_t wet_glass = 0, all_glass = 0;
	for (const CellState *c : { &wet, &dry }) {
		for (size_t s = c->amount.first(); s < c->amount.size(); s = c->amount.after(s)) {
			if (table().species(SpeciesId{ static_cast<int32_t>(s) }).wall) {
				all_glass += c->amount[s];
				wet_glass += c == &wet ? c->amount[s] : 0;
			}
		}
	}
	const int64_t want = static_cast<int64_t>(std::llround(share * static_cast<double>(all_glass)));
	const int64_t move = want - wet_glass;
	if (move == 0) {
		return false;
	}
	const CellId from = move > 0 ? x.rings[2] : x.rings[1];
	const CellState &source = world().snapshot_cell(from);
	int64_t source_glass = 0;
	for (size_t s = source.amount.first(); s < source.amount.size(); s = source.amount.after(s)) {
		source_glass += table().species(SpeciesId{ static_cast<int32_t>(s) }).wall ? source.amount[s] : 0;
	}
	if (source_glass <= 0) {
		return false;
	}
	const double part = std::min(static_cast<double>(move > 0 ? move : -move) / static_cast<double>(source_glass), 1.0);
	std::vector<SpeciesAmount> moved;
	for (size_t s = source.amount.first(); s < source.amount.size(); s = source.amount.after(s)) {
		int64_t q = static_cast<int64_t>(std::floor(part * static_cast<double>(source.amount[s])));
		if (!table().species(SpeciesId{ static_cast<int32_t>(s) }).wall) {
			// what lies on the strip: at the knots it carries
			const auto row = std::find_if(x.lying.begin(), x.lying.end(), [&](const auto &l) { return l.first == static_cast<int32_t>(s); });
			double strip = 0.0;
			for (size_t j = 0; row != x.lying.end() && j < walls::KNOTS; ++j) {
				strip += crosses(j) ? std::max(row->second[j], 0.0) : 0.0;
			}
			q = std::min(static_cast<int64_t>(std::llround(strip)), source.amount[s]);
		}
		if (q > 0) {
			moved.push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(s) }, Amount{ q } });
		}
	}
	// what is dissolved in what lies there goes with its liquid, by the liquid's share (all of it where all the liquid
	// goes): each by its own knots, a quantum of an ion rounded apart from its water left a wall of ions and no water
	int64_t liquid = 0, liquid_moved = 0;
	for (size_t s = source.amount.first(); s < source.amount.size(); s = source.amount.after(s)) {
		const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
		liquid += !def.wall && def.phase == Phase::Liquid ? source.amount[s] : 0;
	}
	for (const SpeciesAmount &m : moved) {
		liquid_moved += table().species(m.species).phase == Phase::Liquid ? m.amount.quanta : 0;
	}
	if (liquid > 0) {
		std::erase_if(moved, [&](const SpeciesAmount &m) { return table().species(m.species).phase == Phase::Aqueous; });
		for (size_t s = source.amount.first(); s < source.amount.size(); s = source.amount.after(s)) {
			if (table().species(SpeciesId{ static_cast<int32_t>(s) }).phase != Phase::Aqueous) {
				continue;
			}
			const int64_t q = liquid_moved >= liquid ? source.amount[s] : std::min(static_cast<int64_t>(std::llround(static_cast<double>(source.amount[s]) * static_cast<double>(liquid_moved) / static_cast<double>(liquid))), source.amount[s]);
			if (q > 0) {
				moved.push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(s) }, Amount{ q } });
			}
		}
	}
	if (moved.empty()) {
		return false;
	}
	const EdgeId along = along_glass(x);
	if (along.index < 0 || !world().edges()[static_cast<size_t>(along.index)].glass) {
		return false;
	}
	[[maybe_unused]] const Refusal moved_by = world().transfer(along, from, moved, enthalpy_carried(table(), moved, kelvin(from)));
	assert(moved_by == Refusal::None);
	return moved_by == Refusal::None;
}

auto Lab::Impl::wall_split(const Item &x, const glass::Vessel *g) const -> double {
	if (g == nullptr || x.rings.size() != 3) {
		return 0.0;
	}
	const auto glass_of = [&](CellId c) {
		const CellState &st = world().snapshot_cell(c);
		double sum = 0.0;
		for (size_t s = st.amount.first(); s < st.amount.size(); s = st.amount.after(s)) {
			sum += table().species(SpeciesId{ static_cast<int32_t>(s) }).wall ? static_cast<double>(st.amount[s]) : 0.0;
		}
		return sum;
	};
	const double wet = glass_of(x.rings[1]), dry = glass_of(x.rings[2]);
	return walls::split_of(*g, wet + dry > 0.0 ? wet / (wet + dry) : 0.0);
}

auto Lab::Impl::rings_now(const Item &x, const glass::Vessel *g) const -> std::vector<walls::Ring> {
	if (g == nullptr) {
		return {};
	}
	if (x.rings.size() != 3) {
		return shape_of(g).rings;
	}
	return walls::rings_at(*g, wall_split(x, g));
}

auto Lab::Impl::shape_with(int index, const glass::Vessel *g) const -> Shape {
	if (!has_standing(index)) {
		return shape_of(g);
	}
	// (Stage 132) what it depends on: its glass, and the glass of each standing in it, in order
	const Item &o = items[static_cast<size_t>(index)];
	std::pair<std::vector<const glass::Vessel *>, std::vector<double>> key{ { g, glass::find(o.glassware, o.nominal_ml) }, {} };
	for (const Item &i : items) {
		key.first.push_back(i.stands_in == index && !i.retired ? outside_glass(i) : nullptr);
		key.second.push_back(i.stands_in == index && !i.retired ? lift_of(i) : 0.0); // (Stage 900: and how high each stands)
	}
	auto &kept = shaped_with[index];
	if (kept.first == key) {
		return kept.second;
	}
	Shape shape = shape_of(g);
	for (size_t k = 0; k < shape.volume.size(); ++k) {
		shape.volume[k] = std::max(shape.volume[k] - displaced_cm3(index, static_cast<double>(k) * shape.rise), k > 0 ? shape.volume[k - 1] : 0.0);
	}
	kept = { std::move(key), shape };
	return shape;
}

auto Lab::Impl::reshape_bath(int outer, std::string &why) -> bool {
	const Item &o = items[static_cast<size_t>(outer)];
	const glass::Vessel *g = glass::find(o.glassware, o.nominal_ml);
	if (g == nullptr) {
		why = refuse("no_glassware", "\"{id}\" is no glassware", { { "id", o.id } });
		return false;
	}
	constexpr int POINTS = 64; // (as the bench built it: Stage 51)
	const double rise_cm = (g->height - g->floor) / (POINTS - 1);
	std::vector<double> shape(POINTS);
	for (int k = 0; k < POINTS; ++k) {
		const double y = g->floor + k * rise_cm;
		shape[static_cast<size_t>(k)] = std::max((g->volume_below(y) - displaced_cm3(outer, y)) * 1e-6, k > 0 ? shape[static_cast<size_t>(k - 1)] : 0.0);
	}
	shape[0] = 0.0;
	const double whole = (g->capacity() - displaced_cm3(outer, g->height)) * 1e-6;
	if (world().reshape_column(o.cell, whole, std::move(shape)) != Refusal::None) {
		why = refuse("cannot_hold", "\"{id}\" cannot hold that", { { "id", o.id } });
		return false;
	}
	return true;
}

auto Lab::Impl::bath_lift(int inner, int outer, double rim_cm, double least_cm) -> double {
	Item &x = items[static_cast<size_t>(inner)];
	const Item &o = items[static_cast<size_t>(outer)];
	const glass::Vessel *g = outside_glass(x), *go = glass::find(o.glassware, o.nominal_ml);
	const Fill f = fill(o);
	if (g == nullptr || go == nullptr || !f.defined || !(liquid_m3(o) > 0.0)) {
		return 0.0;
	}
	const int was_in = x.stands_in;
	const double was_cm = x.lift_cm, held_cm3 = f.condensed * 1e6;
	x.stands_in = outer;
	const double rim = bath_rim(*g, rim_cm);
	// its rim over the bath's surface less the margin, held `lift` over the bath's floor: more the higher it is held
	const auto spare = [&](double lift) {
		x.lift_cm = lift;
		return go->floor + lift + g->height - shape_with(outer, go).level(held_cm3) - rim;
	};
	double lift = least_cm;
	if (spare(least_cm) < 0.0) {
		double low = least_cm, high = std::max(go->height - go->floor + rim, least_cm); // (at the bath's brim: clear of any surface)
		for (int k = 0; k < 40; ++k) {
			const double mid = 0.5 * (low + high);
			(spare(mid) < 0.0 ? low : high) = mid;
		}
		lift = high;
	}
	x.stands_in = was_in;
	x.lift_cm = was_cm;
	return lift;
}

auto Lab::Impl::hold_baths() -> void {
	for (size_t k = 0; k < items.size(); ++k) {
		Item &x = items[k];
		if (!x.bath_held || x.retired || x.stands_in < 0) {
			continue;
		}
		const double want = bath_lift(static_cast<int>(k), x.stands_in, BATH_RIM_LEAST_CM, x.lift_cm);
		if (!(want > x.lift_cm)) {
			continue;
		}
		x.lift_cm = std::min(want, x.lift_cm + BATH_RISE_CM_S * chem::ticks_seconds(sim->step_ticks()));
		Item &o = items[static_cast<size_t>(x.stands_in)];
		x.walls_were.clear();
		o.walls_were.clear();
		forget_walls(x);
		forget_walls(o);
		std::string ignored;
		reshape_bath(x.stands_in, ignored);
	}
}

auto Lab::Impl::set_heights() -> void {
	const double square = glass::square_cm() * 0.01;
	std::vector<double> height(items.size(), 0.0);
	// (Stage 100) A vessel's height is its inside's floor's: where its liquid stands from, and what a tubing's end in it
	// is reckoned over (tubing::end_in: over the inside's floor, the vessel where the screen draws it). Until Stage 100
	// it was its outside's base: the glass of its floor (2.6 mm of a 250 mL beaker's) was left out, and a tube's water
	// stood that much under where its port's heads put it against the tube's own heights (a capillary's rise read 2.6
	// mm short; a siphon between a beaker and a flask levelled them the difference of their floors apart).
	const std::vector<tubing::Standing> standings = standing();
	const auto floor_of = [&](size_t k) {
		const Item &x = items[k];
		const glass::Vessel *g = x.kind == Kind::Vessel && !x.glassware.empty() && syringe_of(x) == nullptr ? glass::find(x.glassware, x.nominal_ml) : nullptr;
		return g != nullptr ? g->floor * 0.01 : 0.0;
	};
	for (int pass = 0; pass < 3; ++pass) { // (what stands in or on another, after it)
		for (size_t k = 0; k < items.size(); ++k) {
			const Item &x = items[k];
			if (x.place == Place::Bench) {
				height[k] = static_cast<double>(rows - (x.row + x.h)) * square + floor_of(k);
				for (const tubing::Standing &s : standings) { // (drawn lifted: over a burner, on a balance's pan)
					if (s.item == static_cast<int>(k)) {
						height[k] = s.base * 0.01 + floor_of(k);
					}
				}
			} else if (x.place == Place::In && x.stands_in >= 0) {
				height[k] = height[static_cast<size_t>(x.stands_in)] + floor_of(k); // (its base on the outer one's inside's floor)
				if (lift_of(x) > 0.0) {
					height[k] += lift_of(x) * 0.01; // (Stage 900: held that far over it)
				}
			} else if (x.place == Place::On && x.on >= 0) {
				const Item &under = items[static_cast<size_t>(x.on)];
				const glass::Vessel *g = under.glassware.empty() ? nullptr : glass::find(under.glassware, under.nominal_ml);
				height[k] = height[static_cast<size_t>(x.on)] + (g != nullptr ? (g->height - g->floor) * 0.01 : 0.0);
				if (rests_on(x) >= 0) { // (Stage 437) resting on its mouth: its base that far down in it, its inside's floor over that
					height[k] += floor_of(k) - rest_depth(x) * 0.01;
				}
			}
		}
	}
	for (size_t k = 0; k < items.size(); ++k) {
		const Item &x = items[k];
		if (x.retired || x.cell.index < 0 || !holds_matter(x)) {
			continue;
		}
		if (world().meta(x.cell).height != height[k]) {
			world().set_height(x.cell, height[k]);
		}
	}
}

// (Stage 900, GAME_SPEC §6 "A membrane between two vessels") each tied vessel standing in another: its mouth, the
// membrane over it, there (its floor `lift_of` over the other's inside floor, its area its inside's at its foot), tied
// again only where anything changed; untied where it no longer stands in a liquid it can reach (lifted out, trashed,
// frozen)
auto Lab::Impl::set_mouths() -> void {
	const double kelvin = world().meta(room).reservoir_temperature;
	for (Item &x : items) {
		if (x.kind != Kind::Vessel || x.cell.index < 0 || x.retired) {
			continue;
		}
		const chem::CellMeta::Mouth now = world().meta(x.cell).mouth;
		const Item *o = !x.membrane.empty() && x.place == Place::In && x.stands_in >= 0 ? &items[static_cast<size_t>(x.stands_in)] : nullptr;
		if (o != nullptr && (o->retired || o->cell.index < 0 || world().meta(o->cell).frozen || world().meta(x.cell).frozen)) {
			o = nullptr;
		}
		const walls::Membrane *m = o != nullptr ? walls::membrane(x.membrane) : nullptr;
		const glass::Vessel *g = m != nullptr ? glass::find(x.glassware, x.nominal_ml) : nullptr;
		if (g == nullptr) {
			if (now.into >= 0) {
				const Refusal untied = sim->untie_mouth(x.cell);
				CHEM_ASSERT(untied == Refusal::None, refusal_text(untied));
			}
			continue;
		}
		const double r = g->radius_inside(g->floor + 1e-3) * 1e-2;
		const double height = (lift_of(x) + g->floor) * 1e-2, area = 3.14159265358979323846 * r * r;
		const chem::CellMeta::Divider d = membrane_divider(table(), kelvin, *m);
		if (now.into == o->cell.index && now.height == height && now.area == area && now.membrane == d) {
			continue;
		}
		if (now.into >= 0 && now.into != o->cell.index) {
			sim->untie_mouth(x.cell);
		}
		sim->tie_mouth(x.cell, o->cell, height, area, d); // (refused, it stays untied: a mouth over the other's brim)
	}
}

auto Lab::Impl::open_mouth(Item &x) -> void {
	if (const glass::Vessel *jar = chamber_of(x); jar != nullptr) { // (Stage 101) its stopcock, open
		EdgeId cock; // (Stage 780: made with its conduit, never a gas path)
		if (world().connect(x.cell, air, PHASES_GAS, stopcock_of(*jar), 0, &cock) == Refusal::None) {
			x.mouth = cock;
		}
		return;
	}
	const glass::Vessel *g = syringe_of(x);
	if (g != nullptr && x.stands_in >= 0 && x.place == Place::In) {
		const Item &o = items[static_cast<size_t>(x.stands_in)];
		EdgeId dip; // (its foot, on the other's floor; Stage 780: made with its conduit, never a gas path)
		if (world().connect(x.cell, o.cell, PHASES_GAS | phase_bit(Phase::Liquid) | phase_bit(Phase::Aqueous), nozzle_alone(*g, x), 3, &dip) == Refusal::None) {
			x.mouth = dip;
			return;
		}
	}
	if (g != nullptr && !x.pinhole.empty()) { // (Stage 780) through its pinhole, made with it: a weighted syringe stays at its own pressure
		EdgeId hole;
		x.mouth = world().connect(x.cell, gas_around(x), PHASES_GAS, nozzle_alone(*g, x), 1, &hole) == Refusal::None ? hole : EdgeId{};
		return;
	}
	world().connect(x.cell, gas_around(x), PHASES_GAS, &x.mouth);
}

// (Stage 753) its layer's gases heavier, a mole of them, than a mole of the room's air: what a tipped vessel pours down
auto Lab::Impl::heavy_layer(CellId cell) const -> bool {
	const chem::CellMeta &m = world().meta(cell);
	const CellState &st = world().snapshot_cell(cell), &room_gas = world().snapshot_cell(air);
	double n = 0.0, kg = 0.0, n_air = 0.0, kg_air = 0.0;
	for (const int32_t s : m.layer_species) {
		if (s >= 0) {
			n += static_cast<double>(st.amount[static_cast<size_t>(s)]);
			kg += static_cast<double>(st.amount[static_cast<size_t>(s)]) * static_cast<double>(table().molar_mass_ug(SpeciesId{ s }));
		}
	}
	for (size_t s = room_gas.amount.first(); s < room_gas.amount.size(); s = room_gas.amount.after(s)) {
		if (table().species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Gas) {
			n_air += static_cast<double>(room_gas.amount[s]);
			kg_air += static_cast<double>(room_gas.amount[s]) * static_cast<double>(table().molar_mass_ug(SpeciesId{ static_cast<int32_t>(s) }));
		}
	}
	return n > 0.0 && n_air > 0.0 && kg / n > kg_air / n_air;
}

auto Lab::Impl::gas_around(const Item &x) const -> CellId {
	// (Stage 753, GAME_SPEC §6 Gas layers) a vessel tipped over another, holding a gas of its own beyond the room's air
	// (its layer's gases): its mouth opens into the other's gas, where what it pours lands (a heavy gas falls into it)
	if (x.pours_into >= 0 && !x.inverted && x.tilt > 0.0 && heavy_layer(x.cell)) {
		const Item &into = items[static_cast<size_t>(x.pours_into)];
		if (into.kind == Kind::Vessel && !into.retired && into.mouth.index >= 0 && world().edges()[static_cast<size_t>(into.mouth.index)].open && into.cell.index >= 0) {
			return into.cell;
		}
	}
	for (int k = x.stands_in, hops = 0; k >= 0 && hops < static_cast<int>(items.size()); k = items[static_cast<size_t>(k)].stands_in, ++hops) {
		if (chamber_of(items[static_cast<size_t>(k)]) != nullptr) {
			return items[static_cast<size_t>(k)].cell;
		}
	}
	return air;
}

auto Lab::Impl::repoint_mouths() -> void {
	for (Item &x : items) {
		if (x.retired || x.mouth.index < 0 || chamber_of(x) != nullptr) {
			continue;
		}
		const Edge e = world().edges()[static_cast<size_t>(x.mouth.index)];
		if (!e.open || e.conduit.count > 0 || e.a != x.cell) { // (a syringe's nozzle in a liquid: a conduit, its own)
			continue;
		}
		const CellId to = gas_around(x);
		if (e.b == to) {
			continue;
		}
		// (its old mouth off first: it is sealed alone at the pressure it stood at, then joined to the air it stands in, which
		// may be at another: what then crosses goes down the pressures)
		const CellId was = e.b;
		if (world().disconnect(x.mouth) != Refusal::None) {
			continue;
		}
		EdgeId moved;
		if (world().connect(x.cell, to, PHASES_GAS, &moved) != Refusal::None) {
			world().connect(x.cell, was, PHASES_GAS, &x.mouth);
			continue;
		}
		x.mouth = moved;
	}
	repoint_burners(); // (Stage 783) and a burner's flame the gas it stands in
}

auto Lab::Impl::lifts(const Item &jar, std::string &why) const -> bool {
	const double p = pressure_pa(jar), around = sim->world().room_pressure();
	if (std::fabs(p - around) > 0.01 * around) {
		why = refuse("air_holds_down_plate_let_air", "the air holds \"{id}\" down on its plate ({value}): let air in first, its stopcock open", { { "id", jar.id }, { "value", text_of("%.1f kPa in it", p / 1000.0) } });
		return false;
	}
	return true;
}

auto Lab::Impl::set_pumping(Item &jar, bool on) -> bool {
	const glass::Vessel *g = chamber_of(jar);
	if (g == nullptr || jar.pump.index < 0 || jar.pump_work.index < 0 || jar.burst) {
		return false;
	}
	// (Stage 269, W2) running, at what its knob says (an ideal pump's, off); stopped, its glassware's
	if (world().set_pump(jar.pump, on ? g->pump_sweep : 0.0, g->pump_least, on ? pump_efficiency(jar) : g->pump_efficiency, jar.pump_work) != Refusal::None) {
		return false;
	}
	jar.pumping = on;
	return true;
}

auto Lab::Impl::dipped(const Item &x) const -> bool {
	if (x.mouth.index < 0 || syringe_of(x) == nullptr) {
		return false;
	}
	const Edge &e = sim->world().edges()[static_cast<size_t>(x.mouth.index)];
	return e.open && e.conduit.count > 0;
}

auto Lab::Impl::rest_depth(const Item &x) const -> double {
	const int under = rests_on(x);
	if (under < 0) {
		return 0.0;
	}
	const Item &o = items[static_cast<size_t>(under)];
	const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml), *go = glass::find(o.glassware, o.nominal_ml);
	return g != nullptr && go != nullptr ? std::max(glass::rests_at(*g, go->mouth()), 0.0) : 0.0;
}

auto Lab::Impl::leave_bath(int inner) -> void {
	Item &i = items[static_cast<size_t>(inner)];
	if (i.stands_in < 0) {
		return;
	}
	const int outer = i.stands_in;
	if (dipped(i)) { // (Stage 94) its nozzle out of the liquid: open to the room again
		world().disconnect(i.mouth);
		i.mouth = EdgeId{};
		i.stands_in = -1;
		open_mouth(i);
		i.stands_in = outer;
	}
	for (const Item::Contact &f : i.facing) {
		world().disconnect(f.edge);
	}
	i.facing.clear();
	if (world().meta(i.cell).mouth.into >= 0) { // (Stage 900) its mouth out of the other's liquid
		const Refusal untied = sim->untie_mouth(i.cell);
		CHEM_ASSERT(untied == Refusal::None, refusal_text(untied));
	}
	i.lift_cm = 0.0;
	i.bath_held = false;
	i.stands_in = -1;
	i.walls_were.clear();
	items[static_cast<size_t>(outer)].walls_were.clear();
	forget_walls(i);
	forget_walls(items[static_cast<size_t>(outer)]);
	repoint_mouths(); // (Stage 101) from under a bell jar, open to the room again
	std::string ignored;
	reshape_bath(outer, ignored);
	if (is_rod(i)) {
		split_for_rods(outer); // (Stage 139) a rod fewer: its sides let go
	}
}

auto Lab::Impl::deposit_of(double gas_face, double film_k, CellId gas, CellId ring) const -> double {
	if (!(gas_face > 0.0) || !(film_k > 0.0)) {
		return 0.0;
	}
	// (by what the two hold, not by the table's list: Stage 525's rule; as a vapour in the gas, as a condensate on the ring)
	const auto holds = [&](CellId cell, bool vapour) {
		const SparseCounts &held = world().snapshot_cell(cell).amount;
		for (size_t s = held.first(); s < held.size() && !deposits_of.empty(); s = held.after(s)) {
			for (const int32_t at : deposits_of[s]) {
				const auto &[gas_of, condensed] = deposits[static_cast<size_t>(at)];
				if ((vapour ? gas_of : condensed).index == static_cast<int32_t>(s)) {
					return true;
				}
			}
		}
		return false;
	};
	// (h_m is h's times a property of the gas alone: h A in, h_m A out; for a vapour of DEPOSIT_DIFFUSION, the kernel's
	// own share for each: chem::deposit_share)
	return holds(gas, true) || holds(ring, false) ? walls::mass_coefficient_in_air(gas_face, film_k, chem::DEPOSIT_DIFFUSION) : 0.0;
}

// (Stage 548) how much of a floor of `cm2` a liquid covers (Stage 160's measure): all of it but for a film under a micron
auto Lab::Impl::inside() const -> const Inside & {
	if (inside_made) {
		return *inside_made;
	}
	Inside o;
	const SpeciesTable &t = table();
	const chem::optics::Media &lit = t.media();
	const std::span<const SpeciesDef> all = t.all_species();
	o.grain_k.assign(all.size(), 0.0);
	o.emittance.assign(all.size(), 0.0);
	// a metal, as its optics tell one (chem::optics::MediaDef::Species::metal)
	const auto metal = [&](SpeciesId id) { return lit.metal(id); };
	const auto middle = [](std::vector<double> v) {
		if (v.empty()) {
			return 0.0;
		}
		std::sort(v.begin(), v.end());
		const size_t h = v.size() / 2;
		return v.size() % 2 == 1 ? v[h] : 0.5 * (v[h - 1] + v[h]);
	};
	std::vector<double> metals_k, others_k, metals_e;
	for (size_t s = 0; s < all.size(); ++s) {
		const SpeciesDef &def = all[s];
		const SpeciesId id{ static_cast<int32_t>(s) };
		if (def.wall || (def.phase != Phase::Solid && def.phase != Phase::Liquid)) {
			continue;
		}
		if (def.phase == Phase::Solid && def.conductivity > 0.0) {
			(metal(id) ? metals_k : others_k).push_back(def.conductivity);
		}
		if (const std::optional<double> e = lit.lwir_emissivity(def.id); e && metal(id)) {
			metals_e.push_back(*e);
		}
	}
	const double metal_k = middle(metals_k), other_k = middle(others_k), metal_e = metals_e.empty() ? NONMETAL_EMITTANCE : middle(metals_e);
	for (size_t s = 0; s < all.size(); ++s) {
		const SpeciesDef &def = all[s];
		const SpeciesId id{ static_cast<int32_t>(s) };
		if (def.wall || (def.phase != Phase::Solid && def.phase != Phase::Liquid)) {
			continue;
		}
		const bool is_metal = metal(id);
		if (def.phase == Phase::Solid) {
			o.grain_k[s] = def.conductivity > 0.0 ? def.conductivity : is_metal ? metal_k : other_k;
		}
		const chem::optics::LwirSpectrum *n = lit.lwir_n(id), *k = lit.lwir_k(id);
		if (const std::optional<double> e = lit.lwir_emissivity(def.id)) {
			o.emittance[s] = *e;
		} else if (n != nullptr && k != nullptr) { // (over the band, each point's own)
			double sum = 0.0;
			for (size_t i = 0; i < n->size(); ++i) {
				sum += walls::hemispherical_emittance((*n)[i], (*k)[i]);
			}
			o.emittance[s] = sum / static_cast<double>(n->size());
		} else {
			o.emittance[s] = is_metal ? metal_e : NONMETAL_EMITTANCE;
		}
	}
	inside_made = std::move(o);
	return *inside_made;
}

static double film_covers(double liquid_m3, double cm2) {
	const double film_cm = cm2 > 0.0 ? liquid_m3 * 1e6 / cm2 : 0.0;
	return film_cm >= WALL_GRID_CM ? 1.0 : gridded(film_cm / WALL_GRID_CM, WALL_GRID_ACTIVITY);
}

auto Lab::Impl::set_walls() -> void {
	for (Item &x : items) {
		if (x.rings.empty() || x.retired || world().meta(x.cell).frozen) {
			continue; // (frozen in the trash, or out of the world: nothing of it is set, Stage 61)
		}
		const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml);
		if (g == nullptr) {
			continue;
		}
		const Shape displaced = shape_with(static_cast<int>(&x - items.data()), g); // (Stage 71: less what stands in it)
		const Shape &shape = displaced;
		if (x.rings.size() != 3) {
			continue; // (Stage 591: a floor, a wet wall and a dry one)
		}
		std::vector<walls::Ring> rings = rings_now(x, g);
		// its column, from the top down; a cell it has no contact with yet (a layer it grew) gets them
		std::vector<CellId> column{ x.cell };
		for (const CellId c : layers_of(x)) {
			column.push_back(c);
		}
		if (x.contacts.empty()) {
			find_contacts(x, column);
		}
		// its wall's species, and whether its rings lose to the room by their own outsides (Stage 53)
		const SpeciesDef *wall = nullptr;
		for (size_t s = world().snapshot_cell(x.rings.front()).amount.first(); s < world().snapshot_cell(x.rings.front()).amount.size() && wall == nullptr; s = world().snapshot_cell(x.rings.front()).amount.after(s)) {
			const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
			wall = def.wall && world().snapshot_cell(x.rings.front()).amount[s] > 0 ? &def : nullptr;
		}
		const double room_k = world().meta(room).reservoir_temperature;
		const bool own = wall != nullptr && owns_outside(*wall, room_k) && x.outside.size() == x.rings.size();
		// (Stage 271) its wall's knobs: where they changed, its walls worked out anew (H3 off: its glass along it of no
		// resistance; on again, as it was built)
		const uint32_t wk = wall_knobs(x);
		if (wk != x.walls_knobs) {
			x.walls_were.clear();
			forget_walls(x);
			x.walls_knobs = wk;
			set_links(x, rings, wall);
		}
		// nothing in its rings or its column changed since its contacts were set (a vessel at rest): they stand.
		// (Stage 75) By each cell's revision: the same revision is the same state and meta (World::revision)
		std::vector<int64_t> now;
		now.reserve(2 * (x.rings.size() + column.size()) + 3);
		for (const CellId c : x.rings) {
			now.push_back(c.index);
			now.push_back(static_cast<int64_t>(world().revision(c)));
		}
		for (const CellId c : column) {
			now.push_back(c.index);
			now.push_back(static_cast<int64_t>(world().revision(c)));
		}
		now.push_back(static_cast<int64_t>(std::llround(std::clamp(x.suspended, 0.0, 1.0) * 1e15)));
		now.push_back(static_cast<int64_t>(world().meta(x.cell).volume * 1e15));
		if (wk & WALL_MASSLESS) { // (Stage 271: a massless ring's temperature, what it touches, its own state unchanged)
			for (size_t k = 0; k < x.rings.size(); ++k) {
				now.push_back(std::llround(massless_k(x, k) / WALL_GRID_K));
			}
		}
		// (Stage 589) its mouth, open or not, what is in it, and whether what is over it is the room's air (its contents' top
		// radiates there, to the room)
		now.push_back(x.mouth.index);
		now.push_back(x.holds);
		now.push_back(knob_on(x, knobs::Knob::LossRoom) ? 1 : 0);
		if (x.mouth.index >= 0) {
			const Edge &mouth = world().edges()[static_cast<size_t>(x.mouth.index)];
			now.push_back(mouth.open && (mouth.a == air || mouth.b == air) ? 1 : 0);
		}
		now.push_back(x.floor_nucleating ? 1 : 0);
		// (Stage 441) the room's air on the grid, what its outside's face to it is worked out at (its own outside alone)
		double room_air_k = 0.0;
		if (!sim->temperature(air, room_air_k) || !(room_air_k > 0.0)) {
			room_air_k = world().meta(room).reservoir_temperature;
		}
		room_air_k = static_cast<double>(std::llround(room_air_k / WALL_GRID_K)) * WALL_GRID_K;
		now.push_back(own ? std::llround(room_air_k / WALL_GRID_K) : 0);
		const int oven = own ? oven_around(x) : -1; // (Stage 441: a lit oven it stands in)
		const double around_k = oven >= 0 ? world().meta(items[static_cast<size_t>(oven)].cell).reservoir_temperature : room_k;
		now.push_back(oven >= 0 ? 1 + std::llround(around_k / WALL_GRID_K) : 0);
		// (Stage 591) what its wall's profile reads outside: its rings' edges to the room and a lit oven's, what they face
		// in a vessel it stands in, each by its conductance and its other cell's revision
		const auto edge_read = [&](EdgeId e) {
			if (e.index < 0) {
				return;
			}
			const Edge &edge = world().edges()[static_cast<size_t>(e.index)];
			now.push_back(std::bit_cast<int64_t>(edge.conductance));
			now.push_back(static_cast<int64_t>(world().revision(edge.a)));
			now.push_back(static_cast<int64_t>(world().revision(edge.b)));
		};
		for (size_t k = 1; k < x.rings.size(); ++k) {
			edge_read(k < x.outside.size() ? x.outside[k] : EdgeId{});
			edge_read(k < x.oven_faces.size() ? x.oven_faces[k] : EdgeId{});
		}
		for (const Item::Contact &f : x.facing) {
			edge_read(f.edge);
		}
		if (now == x.walls_were) {
			continue;
		}
		x.walls_were.clear(); // (kept below only if every temperature it needed was known and every setting taken)
		for (const CellId c : column) {
			bool known = false;
			for (const Item::Contact &k : x.contacts) {
				known = known || k.cell == c;
			}
			for (size_t r = 0; r < x.rings.size() && !known; ++r) {
				EdgeId edge;
				if (world().connect(x.rings[r], c, PHASES_NONE, &edge, 0.0) == Refusal::None) {
					x.contacts.push_back(Item::Contact{ r, c, edge });
				}
			}
		}
		// each cell's condensed height over the base, stacked from the bottom (cm); the surface; the lowest that holds
		std::map<int32_t, std::pair<double, double>> span;
		double below = 0.0;
		CellId lowest = x.cell;
		// (Stage 112) a split vessel: each side's layers stacked at its share of the cross-section, its lowest on its
		// share of the floor, each layer on its arc of the wall; the top's film over both, at the surface
		const std::vector<std::vector<CellId>> chains = chains_of(x);
		const bool split = chains.size() == 2 && world().meta(chains[0].front()).share > 0.0;
		std::map<int32_t, double> floor_share, wall_share;
		if (!split) {
			for (size_t k = column.size(); k-- > 0;) {
				const Fill f = fill_of(table(), world().snapshot_cell(column[k]), kelvin(column[k]), &world().open_meta());
				const double cm3 = f.defined ? f.condensed * 1e6 : 0.0;
				span[column[k].index] = { gridded(shape.level(below), WALL_GRID_CM), gridded(shape.level(below + cm3), WALL_GRID_CM) };
				if (cm3 > 0.0 && below == 0.0) {
					lowest = column[k];
				}
				below += cm3;
			}
			floor_share[lowest.index] = 1.0;
		} else {
			const double left = world().meta(chains[0].front()).share;
			const double u = chem::split_offset(left), left_arc = chem::portable::acos(-u) / 3.14159265358979323846;
			for (size_t side = 0; side < 2; ++side) {
				const double share = side == 0 ? left : 1.0 - left;
				double under = 0.0;
				CellId its = x.cell;
				for (size_t k = chains[side].size(); k-- > 0;) {
					const CellId c = chains[side][k];
					const Fill f = fill_of(table(), world().snapshot_cell(c), kelvin(c), &world().open_meta());
					const double cm3 = f.defined ? f.condensed * 1e6 : 0.0;
					span[c.index] = { gridded(shape.level(under / share), WALL_GRID_CM), gridded(shape.level((under + cm3) / share), WALL_GRID_CM) };
					wall_share[c.index] = side == 0 ? left_arc : 1.0 - left_arc;
					if (cm3 > 0.0 && under == 0.0) {
						its = c;
					}
					under += cm3;
				}
				floor_share[its.index] += share; // (a dry side: the top's, the gas over its floor)
				below += under;
			}
			const Fill f = fill_of(table(), world().snapshot_cell(x.cell), kelvin(x.cell), &world().open_meta());
			const double cm3 = f.defined ? f.condensed * 1e6 : 0.0;
			span[x.cell.index] = { gridded(shape.level(below), WALL_GRID_CM), gridded(shape.level(below + cm3), WALL_GRID_CM) };
			below += cm3;
			lowest = CellId{}; // (each side's own)
		}
		const auto on_floor = [&](CellId c) { return floor_share.count(c.index) != 0; };
		const auto floor_of = [&](CellId c) { return on_floor(c) ? floor_share[c.index] : 0.0; };
		const auto wall_of = [&](CellId c) { return wall_share.count(c.index) != 0 ? wall_share[c.index] : 1.0; };
		// (Stage 79) a syringe's gas reaches its plunger's face, no higher: the glass over it touches the plunger (read
		// on the walls' grid, Stage 80, as a level is)
		const double brim = g->syringe ? gridded(std::min(g->plunger_y(world().piston_volume(x.cell) * 1e6), g->height), WALL_GRID_CM) : g->height;
		const double surface = gridded(shape.level(below), WALL_GRID_CM);
		const double depth_m = std::max(surface - g->floor, 0.0) * 1e-2, dry_m = std::max(brim - surface, 0.0) * 1e-2;
		const bool wet = below > 0.0 && liquid_m3(x) > 0.0;
		double floors_cm2 = 0.0;
		for (const walls::Ring &r : rings) {
			floors_cm2 += r.floor ? r.inside_cm2 : 0.0;
		}
		const double wets = wet ? film_covers(liquid_m3(x), floors_cm2) : 0.0; // what a wall beside what lies in it touches of the liquid
		// each ring's and each cell's temperature, read once this step (0: none, an empty layer)
		std::vector<double> ring_k(x.rings.size(), 0.0);
		for (size_t k = 0; k < x.rings.size(); ++k) {
			sim->temperature(x.rings[k], ring_k[k]);
			if ((wk & WALL_MASSLESS) && ring_k[k] > 0.0) {
				ring_k[k] = massless_k(x, k); // (Stage 271, H2 off: its glass between what it touches, holding nothing)
			}
			ring_k[k] = ring_k[k] > 0.0 ? gridded(ring_k[k], WALL_GRID_K) : ring_k[k];
		}
		std::map<int32_t, double> cell_temperature;
		bool all_known = true; // (the world has no temperature before its first step: a setting then is not kept)
		for (const double t : ring_k) {
			all_known = all_known && t > 0.0;
		}
		for (const CellId c : column) {
			double t = 0.0;
			const bool known = sim->temperature(c, t) && t > 0.0;
			cell_temperature[c.index] = known ? gridded(t, WALL_GRID_K) : 0.0;
			bool holds = false;
			for (const int64_t a : world().snapshot_cell(c).amount) {
				holds = holds || a != 0;
			}
			all_known = all_known && (known || !holds);
		}
		bool nucleating = false; // (its floor's, decided below as it is set)
		// (Stage 53) each ring's own loss to the room, by its own temperature (before the world's first step: the room's)
		if (x.outside_read.size() != x.rings.size()) {
			x.outside_read.assign(x.rings.size(), { -1.0, -1.0, -1.0, -1.0, 0.0 });
		}
		// (Stage 441) in a lit oven, its outsides lose to the oven's air, at its temperature (its own edges to it), and none to
		// the room's: a crucible drying at 110 C has no cold rim its steam condenses on
		if (own && oven >= 0) {
			find_oven_faces(x, items[static_cast<size_t>(oven)].cell);
		}
		// (Stage 508) nor in an ultracentrifuge's chamber, a vacuum: its heat is its chamber's (set_fields)
		const bool in_vacuum = x.place == Place::Held && x.held_by >= 0 && x.held_by < static_cast<int>(items.size()) && rotor_of(items[static_cast<size_t>(x.held_by)].kind).chamber_w_k > 0.0;
		for (size_t k = 0; own && k < x.rings.size(); ++k) {
			const double wall_k = ring_k[k] > 0.0 ? ring_k[k] : around_k;
			std::array<double, 5> &read = x.outside_read[k];
			if (!(read[0] == wall_k && read[1] == around_k && read[2] == rings[k].from && read[3] == rings[k].to)) {
				read = { wall_k, around_k, rings[k].from, rings[k].to, outside_of(rings[k], *g, *wall, wall_k, around_k, !(wk & WALL_GLASS)) };
			}
			const double conductance = oven >= 0 || in_vacuum ? 0.0 : read[4];
			if (world().edges()[static_cast<size_t>(x.outside[k].index)].conductance != conductance && world().set_conductance(x.outside[k], conductance) != Refusal::None) {
				all_known = false;
			}
			if (k < x.oven_faces.size() && x.oven_faces[k].index >= 0) {
				const double into_oven = oven >= 0 ? read[4] : 0.0;
				if (world().edges()[static_cast<size_t>(x.oven_faces[k].index)].conductance != into_oven && world().set_conductance(x.oven_faces[k], into_oven) != Refusal::None) {
					all_known = false;
				}
			}
		}
		// (Stage 441) its outside's face to the room's air: what of the air's vapours deposits there (a vessel stood in another,
		// or resting on one: only what is over its rim, set_facings)
		if (own) {
			find_room_faces(x);
			for (size_t k = 0; k < x.room_faces.size() && k < rings.size(); ++k) {
				const double face = ring_k[k] > 0.0 && oven < 0 && !in_vacuum ? room_face_of(rings[k], *g, ring_k[k], room_air_k) : 0.0; // (none in an oven, nor in a vacuum: Stage 508's chamber)
				const double deposit = deposit_of(face, 0.5 * (ring_k[k] + room_air_k), air, x.rings[k]);
				if (world().edges()[static_cast<size_t>(x.room_faces[k].index)].deposit != deposit) {
					world().set_deposit(x.room_faces[k], deposit);
				}
			}
		}
		if (x.contact_read.size() != x.contacts.size()) {
			x.contact_read.assign(x.contacts.size(), Item::ContactRead{});
		}
		// (Stage 554) how much of its bulk its bed fills, where some grew in its pores: to a thousandth, finer than the
		// bed's law is good to, so a heap that took a speck into its pores conducts as a heap
		const double packed = x.grown > 0.0 ? std::clamp(gridded(x.grown, WALL_GRID_SHARE), contents::PACKING, 1.0) : contents::PACKING;
		// (Stage 53) what lies on a floor cell's floor: a bed of its solids, its height over the floor (cm) and its grains'
		// conductivity weighted by their volumes, each on the walls' grid; (Stage 589) a grain with none measured its
		// class's (Inside)
		std::map<int32_t, std::pair<double, double>> beds;
		// (Stage 766, GAME_SPEC §11 What floats) of each solid of its column, the share that lies on its floor: not what its
		// liquid bears (floored_of), less what of that has yet to rise from where it lay (yet_to_rise). Ice in its own melt
		// floats: the floor under it is its melt's
		std::vector<double> lies;
		const auto lies_of = [&]() -> const std::vector<double> & {
			if (lies.empty()) {
				const Floored fl = floored_of(x);
				const CellState every = layered(x) ? whole(x) : world().snapshot_cell(x.cell);
				lies.assign(std::max(fl.m3.size(), every.amount.size()) + 1, 1.0);
				for (size_t s = every.amount.first(); s < every.amount.size(); s = every.amount.after(s)) {
					const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
					const double total = static_cast<double>(every.amount[s]) * MOL_PER_QUANTUM * def.molar_volume;
					if (s < fl.m3.size() && total > 0.0 && def.phase == Phase::Solid && !def.wall) {
						const double off = std::max(total - fl.m3[s], 0.0);
						lies[s] = std::clamp((fl.m3[s] + (off > 0.0 ? yet_to_rise(x, def.id, off) : 0.0)) / total, 0.0, 1.0);
					}
				}
			}
			return lies;
		};
		const auto bed_of = [&](CellId c) -> std::pair<double, double> {
			if (const auto at = beds.find(c.index); at != beds.end()) {
				return at->second;
			}
			const CellState &st = world().snapshot_cell(c);
			const Inside &in = inside();
			double solid_m3 = 0.0, known_m3 = 0.0, k_sum = 0.0;
			for (size_t s = st.amount.first(); s < st.amount.size(); s = st.amount.after(s)) {
				const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
				if (st.amount[s] > 0 && !def.wall && def.phase == Phase::Solid && def.molar_volume > 0.0) {
					const double v = static_cast<double>(st.amount[s]) * MOL_PER_QUANTUM * def.molar_volume * lies_of()[s];
					solid_m3 += v;
					if (in.grain_k[s] > 0.0) {
						known_m3 += v;
						k_sum += v * in.grain_k[s];
					}
				}
			}
			const double lying_m3 = solid_m3 * (1.0 - std::clamp(x.suspended, 0.0, 1.0));
			const std::pair<double, double> bed{ gridded(lying_m3 > 0.0 ? std::max(shape.level(lying_m3 * 1e6 / packed) - g->floor, 0.0) : 0.0, WALL_GRID_CM),
				gridded(known_m3 > 0.0 ? k_sum / known_m3 : 0.0, WALL_GRID_ACTIVITY) };
			beds[c.index] = bed;
			return bed;
		};
		// (Stage 766) what of the bed lying on a floor cell's floor melts, by the share of its lying volume each such solid
		// is: its melting point and its melt (melt_of), the share on the walls' grid
		std::map<int32_t, std::vector<std::pair<double, Melt>>> melting;
		const auto melts_of = [&](CellId c) -> const std::vector<std::pair<double, Melt>> & {
			if (const auto at = melting.find(c.index); at != melting.end()) {
				return at->second;
			}
			std::vector<std::pair<double, Melt>> &out = melting[c.index];
			const CellState &st = world().snapshot_cell(c);
			double all = 0.0;
			for (size_t s = st.amount.first(); s < st.amount.size(); s = st.amount.after(s)) {
				const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
				if (st.amount[s] > 0 && !def.wall && def.phase == Phase::Solid && def.molar_volume > 0.0) {
					const double v = static_cast<double>(st.amount[s]) * MOL_PER_QUANTUM * def.molar_volume * lies_of()[s];
					all += v;
					if (const Melt m = melt_of(table(), def); m.kelvin > 0.0 && v > 0.0) {
						out.emplace_back(v, m);
					}
				}
			}
			for (auto &[share, m] : out) {
				share = gridded(all > 0.0 ? share / all : 0.0, WALL_GRID_ACTIVITY);
			}
			return out;
		};
		// (Stage 589, GAME_SPEC §6 "What lies in a vessel") what its walls over its contents see of them: the top of what
		// lies there (a dry bed's bulk, over the level its solids alone would fill; else its surface) as a disc, and what
		// of that disc its contents cover (a film's micron covers, as a liquid's does: film_covers), by their emittances,
		// their volumes' mean; what its gas holds is clear. None where the wall is at its contents' temperature (H4 off),
		// nor upside down, nor in a syringe (its plunger over it)
		const double top = on_floor(x.cell) ? std::max(surface, gridded(g->floor + bed_of(x.cell).first, WALL_GRID_CM)) : surface;
		// (Stage 591, GAME_SPEC §6 "The wall") its glass split at the level of what it holds (its liquid's; a dry bed's
		// bulk, Stage 589's top: the glass beside a bed touches the bed, over it the gas): moved there once it has moved a
		// tenth of a millimetre, with what lies on the strip, by move_splits, after every pass that sets an edge (a transfer
		// between steps holds the world's edges as they are until the step); its edge along the glass marked for it now.
		// (The glass's heat capacity off, Stage 271: its cells' states stand, the split with them.) A syringe that holds
		// nothing condensed holds its gas, to its plunger's face: split there (the glass beside its gas, over it the
		// plunger's)
		const double held = g->syringe && !(top > g->floor + walls::LEAST_CM) ? brim : top;
		const double target = std::clamp(held, g->floor + walls::LEAST_CM, g->height - walls::LEAST_CM);
		x.split_to = !(wk & WALL_MASSLESS) && std::fabs(target - wall_split(x, g)) > SPLIT_MOVE_CM ? target : -1.0;
		if (x.split_to >= 0.0) {
			mark_glass(x);
		}
		double glow = 0.0;
		if (wall != nullptr && !(wk & WALL_FILM) && !x.inverted && !g->syringe) {
			const CellState &st = world().snapshot_cell(x.cell);
			const Inside &in = inside();
			double liquid = 0.0, liquid_e = 0.0, solid = 0.0, solid_e = 0.0;
			for (size_t s = st.amount.first(); s < st.amount.size(); s = st.amount.after(s)) {
				const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
				if (st.amount[s] > 0 && !def.wall && def.molar_volume > 0.0 && (def.phase == Phase::Liquid || def.phase == Phase::Solid)) {
					const double v = static_cast<double>(st.amount[s]) * MOL_PER_QUANTUM * def.molar_volume;
					(def.phase == Phase::Liquid ? liquid : solid) += v;
					(def.phase == Phase::Liquid ? liquid_e : solid_e) += v * in.emittance[s];
				}
			}
			const double lying = solid * (1.0 - std::clamp(x.suspended, 0.0, 1.0));
			const double wet_cover = liquid > 0.0 ? film_covers(liquid, floors_cm2) : 0.0, dry_cover = lying > 0.0 ? film_covers(lying, floors_cm2) : 0.0;
			glow = gridded(wet_cover * (liquid > 0.0 ? liquid_e / liquid : 0.0) + (1.0 - wet_cover) * dry_cover * (solid > 0.0 ? solid_e / solid : 0.0), WALL_GRID_ACTIVITY);
		}
		const auto radius_at = [&](double y) { return g->radius_inside(std::clamp(y, g->floor, g->height - 1e-9)); };
		const double top_r = glow > 0.0 ? radius_at(top) : 0.0, top_m2 = 3.14159265358979323846 * top_r * top_r * 1e-4;
		// (Stage 591) each contact's conductance and face worked out first, set once the wall's profile has said what of it
		// each one's stretch of glass passes on
		std::vector<double> conductances(x.contacts.size(), 0.0), faces(x.contacts.size(), 0.0), overlap_from(x.contacts.size(), 0.0), overlap_to(x.contacts.size(), 0.0);
		for (size_t ci = 0; ci < x.contacts.size(); ++ci) {
			const Item::Contact &c = x.contacts[ci];
			Item::ContactRead &m = x.contact_read[ci];
			const walls::Ring &r = rings[c.ring];
			const double wall_k = ring_k[c.ring];
			// what crosses half its glass is in series with what it touches (Stage 53); (Stage 271) H3 off, its glass of
			// no resistance; H4 off, nothing between it and what it touches (both: an ideal joint)
			const double half = wall != nullptr && !(wk & WALL_GLASS) ? half_glass(r, *wall) : 0.0;
			const auto across = [&](double area_m2, double h) {
				if (wk & WALL_FILM) {
					return area_m2 > 0.0 ? (half > 0.0 ? area_m2 / half : IDEAL_W_K) : 0.0;
				}
				return area_m2 > 0.0 && h > 0.0 ? area_m2 / (half + 1.0 / h) : 0.0;
			};
			const auto known = cell_temperature.find(c.cell.index);
			const double cell_k = known == cell_temperature.end() ? 0.0 : known->second;
			double conductance = 0.0, gas_face = 0.0;
			if (wall_k > 0.0 && cell_k > 0.0 && span.count(c.cell.index) != 0) {
				const auto [from, to] = span[c.cell.index];
				// (Stage 80) what it reads, on the grid; the same as when last worked out, the same conductance
				double bed_read = 0.0, grain_read = 0.0, activity_read = 0.0, pressure_read = 0.0, liquid_read = 0.0;
				if (on_floor(c.cell)) { // (Stage 589: its sides' too, where the bed is against them)
					std::tie(bed_read, grain_read) = bed_of(c.cell);
				}
				if (r.floor && on_floor(c.cell)) {
					const CellState &st = world().snapshot_cell(c.cell);
					// (Stage 160) how much of the floor the liquid covers: all of it where the liquid would stand over it
					// as deep as the walls read a level at all (WALL_GRID_CM, a micron), its share of that depth under
					// it. A cell is of one temperature, so a floor under a film (dew's first quanta) would heat the gas
					// over it as it heats a pool; a film takes the wall's temperature at once, and from there on the gas
					// is heated as a dry floor heats it. The floor's contact is the liquid's by this share, and the two
					// in series by the rest.
					if (wet) {
						liquid_read = film_covers(liquid_m3(x), r.inside_cm2 * floor_of(c.cell));
					}
					if (!(bed_read > 0.0) && wet) {
						activity_read = gridded(activity(table(), st, builtin::water, &world().meta(c.cell)), WALL_GRID_ACTIVITY);
						pressure_read = gridded(pressure_pa(x), WALL_GRID_PA);
					}
				}
				if (!r.floor) {
					liquid_read = wets;
				}
				std::vector<double> read{ wall_k, cell_k, from, to, surface, wet ? 1.0 : 0.0, on_floor(c.cell) ? 1.0 : 0.0, c.cell == x.cell ? 1.0 : 0.0, bed_read,
					grain_read, activity_read, pressure_read, x.floor_nucleating ? 1.0 : 0.0, brim, floor_of(c.cell), wall_of(c.cell), liquid_read,
					// (Stage 256) and what the liquid is, where it touches one (into_water reads it): a film's or a solute's
					// change at a temperature held to the bit worked out again, as a loaded lab works it out
					wet ? static_cast<double>(world().matter_revision(c.cell)) : 0.0,
					// (Stage 591) and its wall cell's stretch, which moves with the split
					r.from, r.to };
				if (bed_read > 0.0 && packed != contents::PACKING) {
					read.push_back(packed);
				}
				if (bed_read > 0.0 && r.floor && on_floor(c.cell)) { // (Stage 766) what of its bed melts, and where
					for (const auto &[share, melt] : melts_of(c.cell)) {
						read.push_back(share);
						read.push_back(melt.kelvin);
					}
				}
				if (c.cell == x.cell) { // (Stage 589) where the dry wall over it starts, and what it radiates by
					read.push_back(top);
					read.push_back(glow);
				}
				if (read == m.read) {
					conductance = m.conductance;
					gas_face = m.gas_face;
					if (m.decides) {
						nucleating = m.nucleating;
					}
				} else {
				m.decides = false;
				if (r.floor) {
					const double area = r.inside_cm2 * 1e-4 * floor_of(c.cell); // (Stage 112: a side's its share of it)
					// what lies on the floor (Stage 53): a bed of its solids, their grains' conductivity weighted by
					// their volumes (those with one), in the liquid over them or the gas, over half its thickness
					const double bed_cm = bed_read, grain_k = grain_read;
					if (on_floor(c.cell) && bed_cm > 0.0) {
						const double film = 0.5 * (wall_k + cell_k);
						// (Stage 108: its own liquid's; Stage 160: by the liquid's share of the cell's fluid, the gas's by the rest)
						const double air_k = walls::air_at(film).k;
						const double fluid = wet ? air_k + liquid_read * (chem::cell_liquid_at(table(), world().snapshot_cell(c.cell), film).k - air_k) : air_k;
						const double bed = walls::bed_conductivity(fluid, grain_k, 1.0 - packed);
						conductance = across(area, bed / std::max(0.5 * bed_cm * 1e-2, 1e-4));
						// (Stage 766, GAME_SPEC §11 What lies on a floor) a solid touching a floor over its melting point melts
						// where it touches: between them its melt, the floor into it as into a liquid at that point (into_water,
						// the floor's breadth its length), each solid by its share of the bed. The heat through to the bed is at
						// least that (in one cell's temperature, what melts at its foot and what it warms over it are one)
						if (wall_k > cell_k) {
							const double perimeter = 2.0 * 3.14159265358979323846 * r.radius * 1e-2 * wall_of(c.cell);
							double melting_w = 0.0;
							for (const auto &[share, of] : melts_of(c.cell)) {
								if (wall_k > of.kelvin && share > 0.0) {
									CellState melt_state;
									melt_state.amount = chem::SparseCounts(static_cast<size_t>(table().species_count()));
									melt_state.amount.set(static_cast<size_t>(of.liquid.index), static_cast<int64_t>(1.0 / MOL_PER_QUANTUM));
									double w = across(area, walls::into_water(area / std::max(perimeter, 1e-9), wall_k, of.kelvin, &melt_state, &table())) * (wall_k - of.kelvin);
									if (of.liquid == builtin::water) { // (and the solvent's own boiling there, its melt at its melting point)
										bubbles::Floor f;
										f.table = &table();
										f.floor_m2 = area;
										f.perimeter_m = perimeter;
										f.depth_m = std::max(0.5 * bed_cm * 1e-2, 1e-4);
										f.bulk_c = of.kelvin - 273.15;
										f.pressure_pa = pressure_pa(x);
										f.nucleating = x.floor_nucleating;
										w = std::max(w, bubbles::floor_through(f, wall_k - 273.15, half / area).heat_w);
									}
									melting_w += share * w;
								}
							}
							conductance = std::max(conductance, melting_w / (wall_k - cell_k));
						}
					} else if (on_floor(c.cell) && wet && !(split && c.cell == x.cell) && (wk & (WALL_NO_BOIL | WALL_FILM))) {
						// (Stage 271) H5 off: the floor into its liquid by convection alone, however hot; H4 off, the
						// floor at its liquid's temperature (boiling there is the liquid's own)
						const double perimeter = 2.0 * 3.14159265358979323846 * r.radius * 1e-2 * wall_of(c.cell);
						conductance = across(area, walls::into_water(area / std::max(perimeter, 1e-9), wall_k, cell_k, &world().snapshot_cell(c.cell), &table()));
						if (liquid_read < 1.0) {
							const double dry = across(area, walls::into_air(std::max(dry_m, 1e-3), wall_k, cell_k));
							const double through = conductance > 0.0 && dry > 0.0 ? conductance * dry / (conductance + dry) : 0.0;
							conductance = liquid_read * conductance + (1.0 - liquid_read) * through;
						}
						m.decides = true;
						m.nucleating = false;
					} else if (on_floor(c.cell) && wet && !(split && c.cell == x.cell)) {
						bubbles::Floor f;
						f.table = &table(); // (Stage 148)
						f.floor_m2 = area;
						f.perimeter_m = 2.0 * 3.14159265358979323846 * r.radius * 1e-2 * wall_of(c.cell);
						f.depth_m = depth_m;
						f.bulk_c = cell_k - 273.15;
						f.pressure_pa = pressure_read;
						f.water_activity = activity_read;
						f.level = !knob_on(x, knobs::Knob::PressureHead); // (Stage 428)
						// its inside surface, half its glass under the middle it stands for: boiling there (or not) is
						// decided at that surface, with its nuclei as they were; then again as they are now
						f.nucleating = x.floor_nucleating;
						const double resistance = half / area;
						bubbles::Through q = wall_k > cell_k ? bubbles::floor_through(f, wall_k - 273.15, resistance) : bubbles::Through{ 0.0, wall_k - 273.15 };
						// (Stage 802) only where something can start a bubble: its cavities flooded and nothing else, none (a
						// sealed vessel's as before: the hold is measured at the room's pressure, in an open one)
						nucleating = (world().meta(x.cell).sealed || sites_now(x)) && bubbles::floor_nucleates(f, q.surface_c);
						if (nucleating != f.nucleating && wall_k > cell_k) {
							f.nucleating = nucleating;
							q = bubbles::floor_through(f, wall_k - 273.15, resistance);
						}
						conductance = std::max(q.heat_w / std::max(wall_k - cell_k, 1e-9), across(area, walls::into_water(f.floor_m2 / std::max(f.perimeter_m, 1e-9), wall_k, cell_k, &world().snapshot_cell(c.cell), &table())));
						if (liquid_read < 1.0) {
							// (Stage 160) the rest of the way a film: through it into the gas over it, as a dry floor's
							const double dry = across(area, walls::into_air(std::max(dry_m, 1e-3), wall_k, cell_k));
							const double through = conductance > 0.0 && dry > 0.0 ? conductance * dry / (conductance + dry) : 0.0;
							conductance = liquid_read * conductance + (1.0 - liquid_read) * through;
						}
						m.decides = true;
						m.nucleating = nucleating;
					} else if (on_floor(c.cell)) {
						const double h = walls::into_air(std::max(dry_m, 1e-3), wall_k, cell_k);
						conductance = across(area, h); // (dry and bare: the floor under the gas)
						gas_face = area * h;
					}
				} else {
					const double a = std::max(r.from, from), b = std::min(r.to, to);
					// (what it touches: its inside's area by the share of its height, its wall hardly sloping in 5 mm)
					const double per_cm = r.inside_cm2 * 1e-4 / (r.to - r.from) * wall_of(c.cell); // (Stage 112: a side's arc of it)
					if (b > a && wet) {
						// (Stage 548) by what of it a film covers: nine quanta of water in a bed of oxide heated its crucible's
						// wall through the bed's height as a pool does, half as much heat again in all
						conductance += liquid_read * across((b - a) * per_cm, walls::into_water(depth_m, wall_k, cell_k, &world().snapshot_cell(c.cell), &table()));
					}
					// (Stage 589) the bed against it, as on the floor: its grains in the gas, over half the wall's radius
					// (the floor's over half the bed's height), where no liquid fills it
					const double bed_a = std::max(r.from, g->floor), bed_b = std::min(r.to, g->floor + bed_read);
					if (bed_b > bed_a) {
						const double bed = walls::bed_conductivity(walls::air_at(0.5 * (wall_k + cell_k)).k, grain_read, 1.0 - packed);
						conductance += (1.0 - (wet ? liquid_read : 0.0)) * across((bed_b - bed_a) * per_cm, bed / std::max(0.5 * r.radius * 1e-2, 1e-4));
					}
					if (c.cell == x.cell && std::min(r.to, brim) > top) {
						const double from_y = std::max(r.from, top), to_y = std::min(r.to, brim);
						const double dry = (to_y - from_y) * per_cm, h = walls::into_air(std::max(dry_m, 1e-3), wall_k, cell_k);
						conductance += across(dry, h);
						gas_face += dry * h;
						// (Stage 589) and what of its contents' top it sees, grey to grey: the share of the top's disc that
						// passes the disc at its foot and not the one at its head (walls::disc_view), each of the two
						// taking its emittance of what the other gives
						if (glow > 0.0 && wall != nullptr) {
							const double view = walls::disc_view(top_r, radius_at(from_y), from_y - top) - walls::disc_view(top_r, radius_at(to_y), to_y - top);
							conductance += view > 0.0 ? wall_of(c.cell) * top_m2 * view * walls::radiation(glow * walls::emittance(wall->id, wall_k), wall_k, cell_k) : 0.0;
						}
					}
				}
				m.read = read;
				m.conductance = conductance;
				m.gas_face = gas_face;
				}
			}
			conductances[ci] = conductance;
			faces[ci] = gas_face;
			if (!r.floor && span.count(c.cell.index) != 0) {
				const auto [from, to] = span[c.cell.index];
				// (the top: its own liquid's stretch and the gas's over the surface, the brim the most)
				overlap_from[ci] = std::max(r.from, from);
				overlap_to[ci] = c.cell == x.cell ? std::min(r.to, brim) : std::min(r.to, to);
			}
		}
		// (Stage 591, GAME_SPEC §6 "The wall") its wall's profile, the fin equation along its glass from the floor's top to
		// its brim: on each stretch where what it touches is one, inside each contact's conductance there by its height,
		// outside its ring's edge to the room and what it faces in a vessel it stands in; its foot at its floor's
		// temperature, each cell's mean its own. Its contacts each pass what the profile over their stretch passes (a
		// wet wall over two layers gives the warmer more), and its glass's two junctions the steady profile's heat
		// through them over the steady means' difference (the wet wall's tie to its floor, the dry wall's to the wet)
		x.contact_span.resize(x.contacts.size());
		for (size_t ci = 0; ci < x.contacts.size(); ++ci) {
			x.contact_span[ci] = { overlap_from[ci], overlap_to[ci] };
		}
		std::vector<double> scale(x.contacts.size(), 1.0);
		face(x, false); // (what it faces where it stands in another, plain: the profile reads it; set_facings scales it)
		if (wall != nullptr && !(wk & (WALL_GLASS | WALL_MASSLESS)) && ring_k[0] > 0.0 && ring_k[1] > 0.0 && ring_k[2] > 0.0) {
			profile_wall(x, *g, rings, *wall, ring_k, cell_temperature, conductances, overlap_from, overlap_to, scale);
		} else {
			set_links(x, rings, wall); // (no profile: the glass between the rings' middles, Stage 53's, whatever set them before)
			++x.profile_made;
			x.profile = walls::Profile{}; // (and none read: a profile made before, under other knobs, says nothing of its glass now)
		}
		for (size_t ci = 0; ci < x.contacts.size(); ++ci) {
			const Item::Contact &c = x.contacts[ci];
			const double wall_k = ring_k[c.ring];
			const auto known = cell_temperature.find(c.cell.index);
			const double cell_k = known == cell_temperature.end() ? 0.0 : known->second;
			const double conductance = conductances[ci] * scale[ci], gas_face = faces[ci] * scale[ci];
			// (Stage 425) its face to the gas: h_m A by the analogy (Chilton and Colburn) from its h A there, where the gas
			// holds a gas that deposits or the ring holds its solid
			const double deposit = deposit_of(gas_face, 0.5 * (wall_k + cell_k), c.cell, x.rings[c.ring]);
			if (world().edges()[static_cast<size_t>(c.edge.index)].deposit != deposit && world().set_deposit(c.edge, deposit) != Refusal::None) {
				all_known = false;
			}
			if (world().edges()[static_cast<size_t>(c.edge.index)].conductance != conductance && world().set_conductance(c.edge, conductance) != Refusal::None) {
				all_known = false; // (refused mid-step: set again at the next)
			}
		}
		// (Stage 589) its contents' top to the room, out of its mouth where that opens to the room's air, through what of it
		// is open (a bored lid's bore): the room's surfaces at its temperature, as a black room, along an edge of its own
		// (`sky`: the room's air is a node of the heat's networks, and every vessel's mouth to it made one of them all);
		// none where its heat is kept from the room (H1 off), nor in a lit oven or a vacuum
		{
			double through = 0.0;
			const auto known = cell_temperature.find(x.cell.index);
			const double cell_k = known == cell_temperature.end() ? 0.0 : known->second;
			const bool to_room = x.mouth.index >= 0 && world().edges()[static_cast<size_t>(x.mouth.index)].open &&
					(world().edges()[static_cast<size_t>(x.mouth.index)].a == air || world().edges()[static_cast<size_t>(x.mouth.index)].b == air);
			if (glow > 0.0 && to_room && knob_on(x, knobs::Knob::LossRoom) && oven < 0 && !in_vacuum && cell_k > 0.0) {
				double open = 1.0;
				if (x.holds >= 0 && x.holds < static_cast<int>(items.size())) {
					const Item &lid = items[static_cast<size_t>(x.holds)];
					const double bore = 0.05 * lid.bore_mm, mouth_r = g->mouth();
					open = lid.kind == Kind::Stopper && mouth_r > 0.0 ? std::min(1.0, (bore / mouth_r) * (bore / mouth_r)) : 0.0;
				}
				through = open * top_m2 * walls::disc_view(top_r, radius_at(brim), brim - top) * walls::radiation(glow, cell_k, gridded(room_k, WALL_GRID_K));
			}
			if (through > 0.0 || !x.sky_sought) { // (found once, a lab loaded; made as it first radiates)
				find_sky(x, through > 0.0);
			}
			if (x.sky.index >= 0 && world().edges()[static_cast<size_t>(x.sky.index)].conductance != through && world().set_conductance(x.sky, through) != Refusal::None) {
				all_known = false;
			}
		}
		x.floor_nucleating = nucleating;
		if (all_known) {
			now.back() = nucleating ? 1 : 0;
			x.walls_were = std::move(now);
		}
	}
}

auto Lab::Impl::set_facings() -> void {
	for (Item &x : items) {
		face(x, true);
	}
}

auto Lab::Impl::face(Item &x, bool scaled) -> void {
	x.room_span.clear();
	{
		// (Stage 437) or resting on its mouth: its outside under the other's rim faces what is there
		const int under = x.stands_in >= 0 ? x.stands_in : rests_on(x);
		const bool resting = x.stands_in < 0;
		if (under < 0 || x.retired || x.rings.empty()) {
			return;
		}
		const Item &o = items[static_cast<size_t>(under)];
		const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml), *go = glass::find(o.glassware, o.nominal_ml);
		if (g == nullptr || go == nullptr || world().meta(o.cell).frozen) {
			return;
		}
		const std::vector<walls::Ring> rings = rings_now(x, g); // (Stage 591: as its wall stands)
		const Shape outer = shape_with(under, go);
		if (rings.size() != x.rings.size()) {
			return;
		}
		// (Stage 591) where its wall's profile is made this step, each face by what the profile over its stretch passes,
		// over what the ring's mean would (as its contacts inside, profile_wall); none on its floor
		const bool profiled = scaled && x.profile.length() > 0.0 && x.rings.size() == 3 && !world().meta(x.cell).frozen;
		const auto by_profile = [&](size_t ring, std::pair<double, double> stretch, double t) {
			if (!profiled || ring == 0 || !(stretch.second > stretch.first + 1e-9) || !(t > 0.0)) {
				return 1.0;
			}
			const double wall_k = ring == 1 ? x.profile_wet_k : x.profile_dry_k, at = gridded(t, WALL_GRID_K);
			const double there = x.profile.mean((stretch.first - x.profile_from) * 1e-2, (stretch.second - x.profile_from) * 1e-2) - at;
			return std::fabs(wall_k - at) > 1e-6 ? std::clamp(there / (wall_k - at), 0.0, 10.0) : 1.0;
		};
		std::vector<CellId> column{ o.cell };
		for (const CellId c : layers_of(o)) {
			column.push_back(c);
		}
		if (x.facing.empty()) { // a lab loaded: its facing edges found from the world's
			const std::span<const Edge> edges = world().edges();
			for (size_t e = 0; e < edges.size(); ++e) {
				const Edge &edge = edges[e];
				if ((!edge.open && !edge.frozen) || edge.drain || edge.column || edge.phases != PHASES_NONE) {
					continue;
				}
				for (size_t r = 0; r < x.rings.size(); ++r) {
					if (edge.a == x.rings[r] && std::find(column.begin(), column.end(), edge.b) != column.end()) {
						x.facing.push_back(Item::Contact{ r, edge.b, EdgeId{ static_cast<int32_t>(e) } });
					}
				}
			}
		}
		for (const CellId c : column) { // a layer the other grew since: its edges
			bool known = false;
			for (const Item::Contact &f : x.facing) {
				known = known || f.cell == c;
			}
			for (size_t r = 0; r < x.rings.size() && !known; ++r) {
				EdgeId edge;
				if (world().connect(x.rings[r], c, PHASES_NONE, &edge, 0.0) == Refusal::None) {
					x.facing.push_back(Item::Contact{ r, c, edge });
				}
			}
		}
		// the other's cells' heights over its base, from the bottom, as set_walls finds them; its surface
		std::map<int32_t, std::pair<double, double>> span;
		std::map<int32_t, double> cell_k;
		double below = 0.0;
		CellId lowest = o.cell;
		for (size_t k = column.size(); k-- > 0;) {
			const Fill f = fill_of(table(), world().snapshot_cell(column[k]), kelvin(column[k]), &world().open_meta());
			const double cm3 = f.defined ? f.condensed * 1e6 : 0.0;
			span[column[k].index] = { outer.level(below), outer.level(below + cm3) };
			if (cm3 > 0.0 && below == 0.0) {
				lowest = column[k];
			}
			below += cm3;
			double t = 0.0;
			cell_k[column[k].index] = world().temperature(column[k], t) && t > 0.0 ? t : 0.0;
		}
		const double surface = outer.level(below), depth_m = std::max(surface - go->floor, 0.0) * 1e-2, dry_m = std::max(go->height - surface, 0.0) * 1e-2;
		const bool wet = below > 0.0 && liquid_m3(o) > 0.0;
		// (Stage 562) what stands in the other touches its liquid by the share of its floor that covers, as its own wall does
		// (Stage 548): three quanta of water in a bell jar drew its gas's heat into the dish in it as a pool would
		double floors_cm2 = 0.0;
		for (const walls::Ring &r : shape_of(go).rings) {
			floors_cm2 += r.floor ? r.inside_cm2 : 0.0;
		}
		const double wets = wet ? film_covers(liquid_m3(o), floors_cm2) : 0.0;
		const SpeciesDef *wall = nullptr;
		for (size_t s = world().snapshot_cell(x.rings.front()).amount.first(); s < world().snapshot_cell(x.rings.front()).amount.size() && wall == nullptr; s = world().snapshot_cell(x.rings.front()).amount.after(s)) {
			const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
			wall = def.wall && world().snapshot_cell(x.rings.front()).amount[s] > 0 ? &def : nullptr;
		}
		// its base on the other's floor, or (Stage 437) sunk in its mouth: its heights over the other's base
		const double mouth = go->mouth(), foot = resting ? go->height - rest_depth(x) : lift_of(x) > 0.0 ? go->floor + lift_of(x) : go->floor; // (Stage 900: held over it)
		// (Stage 437) a flat floor wider than the mouth, on its rim: the disc of its base over the mouth faces the gas under it
		const auto disc_cm2 = [&](const walls::Ring &r) {
			const double base = std::sqrt(r.base_cm2 / 3.14159265358979323846);
			return resting && r.floor && foot + r.from >= go->height - 1e-9 ? 3.14159265358979323846 * std::min(base, mouth) * std::min(base, mouth) : 0.0;
		};
		const uint32_t wk = wall_knobs(x); // (Stage 271: its own wall's knobs, as set_walls reads them)
		x.facing_span.assign(x.facing.size(), { 0.0, 0.0 });
		x.facing_pieces.assign(x.facing.size(), {});
		for (const Item::Contact &f : x.facing) {
			const walls::Ring &r = rings[f.ring];
			std::pair<double, double> &stretch = x.facing_span[static_cast<size_t>(&f - x.facing.data())]; // (Stage 591: its own heights)
			double ring_k = 0.0;
			world().temperature(x.rings[f.ring], ring_k);
			ring_k = (wk & WALL_MASSLESS) && ring_k > 0.0 ? massless_k(x, f.ring) : ring_k;
			const double half = wall != nullptr && !(wk & WALL_GLASS) ? half_glass(r, *wall) : 0.0;
			const auto across = [&](double area_m2, double h) {
				if (wk & WALL_FILM) {
					return area_m2 > 0.0 ? (half > 0.0 ? area_m2 / half : IDEAL_W_K) : 0.0;
				}
				return area_m2 > 0.0 && h > 0.0 ? area_m2 / (half + 1.0 / h) : 0.0;
			};
			const double k = cell_k.count(f.cell.index) != 0 ? cell_k[f.cell.index] : 0.0;
			double conductance = 0.0, gas_face = 0.0;
			std::vector<std::array<double, 3>> &pieces = x.facing_pieces[static_cast<size_t>(&f - x.facing.data())];
			if (ring_k > 0.0 && k > 0.0 && span.count(f.cell.index) != 0) {
				const auto [from, to] = span[f.cell.index];
				if (r.floor && !resting) {
					if (f.cell == lowest) {
						const double area = r.outside_cm2 * 1e-4, scale = std::max(2.0 * r.radius * 1e-2, 1e-3);
						conductance = wets > 0.0 ? wets * across(area, walls::into_water(scale, ring_k, k, &world().snapshot_cell(f.cell), &table())) : 0.0;
						if (wets < 1.0) {
							conductance += (1.0 - wets) * across(area, walls::into_air(scale, ring_k, k));
						}
					}
				} else {
					const double rf = foot + r.from, rt = foot + r.to, per_cm = r.outside_cm2 * 1e-4 / std::max(r.to - r.from, 1e-9);
					const double a = std::max(rf, from), b = std::min(rt, to);
					if (b > a && wet) {
						conductance += wets * across((b - a) * per_cm, walls::into_water(std::max(depth_m, 1e-3), ring_k, k, &world().snapshot_cell(f.cell), &table()));
						pieces.push_back({ a - foot, b - foot, conductance });
					}
					stretch = { a - foot, b - foot };
					if (f.cell == o.cell) { // over the other's liquid, within its walls: its gas
						const double dry_from = std::max(rf, surface), dry_to = std::min(rt, go->height);
						stretch = { dry_from - foot, dry_to - foot };
						// (Stage 437) a resting vessel's outside there faces down into it, over the mouth's width (a disc)
						const double h = resting ? walls::under_disc(2.0 * mouth * 1e-2, ring_k, k) : walls::into_air(std::max(dry_m, 1e-3), ring_k, k);
						const double area = (dry_to > dry_from ? (dry_to - dry_from) * per_cm : 0.0) + (surface < go->height ? disc_cm2(r) * 1e-4 : 0.0);
						if (area > 0.0) {
							conductance += across(area, h);
							gas_face += area * h;
							pieces.push_back({ dry_from - foot, dry_to - foot, across(area, h) });
						}
					}
				}
			}
			// (its liquid's stretch and its gas's over it each by its own, where it faces the other's one cell over both)
			double passed = 0.0, plain = 0.0;
			for (const std::array<double, 3> &piece : pieces) {
				passed += piece[2] * by_profile(f.ring, { piece[0], piece[1] }, k);
				plain += piece[2];
			}
			passed += conductance - plain;
			if (world().edges()[static_cast<size_t>(f.edge.index)].conductance != passed) {
				world().set_conductance(f.edge, passed);
			}
			// (Stage 425) its outside's face to the other's gas: what deposits there, as a wall's inside to its own
			const double deposit = deposit_of(gas_face, 0.5 * (ring_k + k), f.cell, x.rings[f.ring]);
			if (world().edges()[static_cast<size_t>(f.edge.index)].deposit != deposit) {
				world().set_deposit(f.edge, deposit);
			}
		}
		// its own outside to the room: only what stands over the other's brim
		const double room_k = world().meta(room).reservoir_temperature;
		for (size_t k = 0; wall != nullptr && k < x.outside.size() && k < rings.size(); ++k) {
			const walls::Ring &r = rings[k];
			const double rf = foot + r.from, rt = foot + r.to;
			const double share = r.floor && !resting ? 0.0 : std::max(std::clamp((rt - std::max(rf, go->height)) / std::max(rt - rf, 1e-9), 0.0, 1.0) - disc_cm2(r) / std::max(r.outside_cm2, 1e-9), 0.0);
			double ring_k = 0.0;
			world().temperature(x.rings[k], ring_k);
			ring_k = (wk & WALL_MASSLESS) && ring_k > 0.0 ? massless_k(x, k) : ring_k;
			x.room_span.resize(x.outside.size(), { 0.0, 0.0 });
			x.room_span[k] = share > 0.0 ? std::pair<double, double>{ std::max(r.from, go->height - foot), r.to } : std::pair<double, double>{ 0.0, 0.0 };
			const double conductance = share > 0.0 ? share * outside_of(r, *g, *wall, ring_k > 0.0 ? ring_k : room_k, room_k, !(wk & WALL_GLASS)) * by_profile(k, x.room_span[k], room_k) : 0.0;
			if (world().edges()[static_cast<size_t>(x.outside[k].index)].conductance != conductance) {
				world().set_conductance(x.outside[k], conductance);
			}
			// (Stage 441) and its face to the room's air, as much of it
			if (k < x.room_faces.size()) {
				const double face = share > 0.0 && ring_k > 0.0 ? share * room_face_of(r, *g, ring_k, room_k) : 0.0;
				const double deposit = deposit_of(face, 0.5 * (ring_k + room_k), air, x.rings[k]);
				if (world().edges()[static_cast<size_t>(x.room_faces[k].index)].deposit != deposit) {
					world().set_deposit(x.room_faces[k], deposit);
				}
			}
		}
		x.walls_were.clear(); // (its walls set again next step: what it faces moves with the other)
		forget_walls(x);
	}
}

auto Lab::Impl::set_holds() -> void {
	for (size_t index = 0; index < items.size(); ++index) {
		Item &x = items[index];
		if (x.rings.empty() || x.retired || world().meta(x.cell).frozen) {
			continue;
		}
		const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml);
		if (g == nullptr) {
			continue;
		}
		const std::vector<walls::Ring> rings = rings_now(x, g); // (Stage 591)
		if (rings.size() != x.rings.size()) {
			continue;
		}
		for (size_t k = 0; k < x.rings.size(); ++k) {
			const CellId ring = x.rings[k];
			const CellState &st = world().snapshot_cell(ring);
			// its liquid condensate, the most of it (none: its hold stands as it was)
			int32_t most = -1;
			for (size_t s = st.amount.first(); s < st.amount.size(); s = st.amount.after(s)) {
				const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
				if (st.amount[s] > 0 && !def.wall && def.phase == Phase::Liquid && (most < 0 || st.amount[s] > st.amount[static_cast<size_t>(most)])) {
					most = static_cast<int32_t>(s);
				}
			}
			double t = 0.0;
			if (most < 0 && world().meta(ring).brim != 0.0) {
				// (Stage 591) none on it: no hold, as a loaded lab has none (a hold kept from what lay on it before ran its
				// next dew off in one lab and not in the other, D2); what comes in a step is held from the next
				world().set_brim(ring, 0.0);
			}
			if (most < 0 || !sim->temperature(ring, t) || !(t > 0.0)) {
				continue;
			}
			// (Stage 591, question 76: the side most of it lies on, as its faces laid it; Stage 441's guess by the gases retired)
			const bool inside = outside_share(x, k, SpeciesId{ most }) <= 0.5;
			const walls::Ring &r = rings[k];
			const double tension = chem::cell_liquid_tension(table(), st, t);
			double density = 0.0;
			if (!chem::liquid_density(table(), st, t, density)) {
				density = 0.0;
			}
			const double c = dew_cos(ring, SpeciesId{ most }, t);
			// (a liquid that wets it wholly holds none: a film runs as it comes; a nanolitre at least, for the kernel's brim)
			const double hold = std::max((inside ? r.inside_cm2 : r.outside_cm2) * 1e-4 * walls::dew_hold_m(tension, density, c), 1e-12);
			if (world().meta(ring).brim != hold) {
				world().set_brim(ring, hold);
			}
			// where it runs: into its own vessel; down its outside, to what it stands in or rests on, or the floor under it
			CellId to = x.cell;
			if (!inside) {
				const CoatEnd end = coat_end(index);
				to = end.into;
				double m3 = 0.0;
				for (size_t s = st.amount.first(); s < st.amount.size(); s = st.amount.after(s)) {
					const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
					m3 += st.amount[s] > 0 && !def.wall && def.phase == Phase::Liquid ? static_cast<double>(st.amount[s]) * MOL_PER_QUANTUM * chem::molar_volume_at(table(), def, t) : 0.0;
				}
				if (x.place == Place::Bench && end.floor_cm == end.floor_cm && m3 > 0.5 * hold) { // (a puddle made only once it nears running)
					to = puddle_at(end.floor_cm);
				}
			}
			if (to.index >= 0 && world().meta(ring).spill_to != to.index) {
				world().set_spill_to(ring, to);
			}
		}
	}
}

// (Stage 441) the cosine of the angle a ring's liquid condensate meets its glass at: its own (data/walls.json dew's by its
// id, else its wetting over its tension at the ring's temperature)
auto Lab::Impl::dew_cos(CellId ring, SpeciesId liquid, double kelvin) const -> double {
	const CellState &st = world().snapshot_cell(ring);
	const double tension = chem::cell_liquid_tension(table(), st, kelvin);
	const double own = tension > 0.0 ? chem::cell_liquid_wetting(table(), st, kelvin) / tension : 1.0;
	return walls::dew_cos(table().species(liquid).id, std::clamp(own, -1.0, 1.0));
}

auto Lab::Impl::room_face_of(const walls::Ring &r, const glass::Vessel &v, double wall_k, double air_k) -> double {
	const double base_m = 2.0 * std::sqrt(r.base_cm2 / PI) * 1e-2;
	return (r.outside_cm2 - r.base_cm2) * 1e-4 * walls::into_air(v.height * 1e-2, wall_k, air_k) + r.base_cm2 * 1e-4 * walls::under_disc(base_m, wall_k, air_k);
}

auto Lab::Impl::find_room_faces(Item &x) -> void {
	if (x.room_faces.size() == x.rings.size()) {
		return;
	}
	x.room_faces.assign(x.rings.size(), EdgeId{});
	const std::span<const Edge> edges = world().edges();
	for (size_t e = 0; e < edges.size(); ++e) {
		const Edge &edge = edges[e];
		if ((edge.open || edge.frozen) && edge.b == air && edge.phases == PHASES_NONE && !edge.column && !edge.drain) {
			for (size_t r = 0; r < x.rings.size(); ++r) {
				x.room_faces[r] = edge.a == x.rings[r] ? EdgeId{ static_cast<int32_t>(e) } : x.room_faces[r];
			}
		}
	}
	for (size_t r = 0; r < x.rings.size(); ++r) {
		if (x.room_faces[r].index < 0) {
			world().connect(x.rings[r], air, PHASES_NONE, &x.room_faces[r], 0.0);
		}
	}
}

// (Stage 589) its contents' edge to the room (`sky`): found in the world once (a lab loaded), or made where it radiates
auto Lab::Impl::find_sky(Item &x, bool make) -> void {
	if (x.sky.index >= 0) {
		return;
	}
	if (!x.sky_sought) {
		x.sky_sought = true;
		const std::span<const Edge> edges = world().edges();
		for (size_t e = 0; e < edges.size(); ++e) {
			const Edge &edge = edges[e];
			if ((edge.open || edge.frozen) && edge.a == x.cell && edge.b == room && edge.phases == PHASES_NONE && !edge.column && !edge.drain) {
				x.sky = EdgeId{ static_cast<int32_t>(e) };
				return;
			}
		}
	}
	if (make) {
		world().connect(x.cell, room, PHASES_NONE, &x.sky, 0.0);
	}
}

auto Lab::Impl::oven_around(const Item &x) const -> int {
	const int self = static_cast<int>(&x - items.data());
	for (size_t o = 0; o < items.size(); ++o) {
		if (items[o].oven && items[o].under == self && items[o].valve > 0.0) {
			return static_cast<int>(o);
		}
	}
	return -1;
}

auto Lab::Impl::find_oven_faces(Item &x, CellId oven) -> void {
	if (x.oven_faces.size() == x.rings.size() && x.oven_cell == oven) {
		return;
	}
	// (another oven's: nothing more through them)
	for (const EdgeId e : x.oven_faces) {
		if (e.index >= 0) {
			world().set_conductance(e, 0.0);
		}
	}
	x.oven_cell = oven;
	x.oven_faces.assign(x.rings.size(), EdgeId{});
	const std::span<const Edge> edges = world().edges();
	for (size_t e = 0; e < edges.size(); ++e) {
		const Edge &edge = edges[e];
		if ((edge.open || edge.frozen) && edge.b == oven && edge.phases == PHASES_NONE && !edge.column && !edge.drain) {
			for (size_t r = 0; r < x.rings.size(); ++r) {
				x.oven_faces[r] = edge.a == x.rings[r] ? EdgeId{ static_cast<int32_t>(e) } : x.oven_faces[r];
			}
		}
	}
	for (size_t r = 0; r < x.rings.size(); ++r) {
		if (x.oven_faces[r].index < 0) {
			world().connect(x.rings[r], oven, PHASES_NONE, &x.oven_faces[r], 0.0);
		}
	}
}

auto Lab::Impl::find_contacts(Item &x, const std::vector<CellId> &column) -> void {
	const std::span<const Edge> edges = world().edges();
	if (x.outside.empty()) {
		for (const CellId ring : x.rings) {
			for (size_t e = 0; e < edges.size(); ++e) {
				if (edges[e].a == ring && edges[e].b == room && !edges[e].column && edges[e].phases == PHASES_NONE && (edges[e].open || edges[e].frozen)) {
					x.outside.push_back(EdgeId{ static_cast<int32_t>(e) });
					break;
				}
			}
		}
	}
	for (size_t e = 0; e < edges.size(); ++e) {
		const Edge &edge = edges[e];
		if ((!edge.open && !edge.frozen) || edge.drain || edge.column || edge.phases != PHASES_NONE) {
			continue; // (an edge a freeze closed is its still: Stage 61)
		}
		for (size_t r = 0; r < x.rings.size(); ++r) {
			if (edge.a == x.rings[r] && std::find(column.begin(), column.end(), edge.b) != column.end()) {
				x.contacts.push_back(Item::Contact{ r, edge.b, EdgeId{ static_cast<int32_t>(e) } });
			}
		}
	}
}

// (Stage 548) the liquid under which a vessel's gas is no longer held at saturation, as a share of the vapour in it. At the
// whole of it a warm beaker's last tenth of a gram dried by buoyancy at once, 23 K colder; at a hundredth, 2 K
constexpr double MOUTH_SPECK = 1e-6;

auto Lab::Impl::set_exchanges() -> void {
	repoint_mouths(); // (Stage 753: a vessel tipped over another opens into it)
	for (Item &x : items) {
		if (x.kind != Kind::Vessel || x.burst || x.mouth.index < 0 || x.glassware.empty() || !world().edges()[static_cast<size_t>(x.mouth.index)].open ||
				world().edges()[static_cast<size_t>(x.mouth.index)].conduit.count > 0) { // (Stage 94: a nozzle in a liquid exchanges no air)
			continue;
		}
		const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml);
		if (g == nullptr) {
			continue;
		}
		double held = 0.0; // cm^3 of solids and liquids, the column's whole
		std::vector<CellId> cells = layers_of(x);
		cells.push_back(x.cell);
		for (const CellId c : cells) {
			held += fill_of(table(), world().snapshot_cell(c), kelvin(c), &world().open_meta()).condensed * 1e6;
		}
		const double path = g->mouth_path(held); // 1/cm, from its table
		double exchange = knob_on(x, knobs::Knob::ExchangeDiffusion) ? 0.01 / path : 0.0; // cm to m (Stage 269, M4 off: none)
		// what its mouth passes through, m (0: open): a stopper's bore, a lid's gap (Stage 108, 111), or (Stage 437) the gap
		// all round its rim under a vessel resting on it, as a bore of its area (pi D g) and the rim's depth
		double bore_mm = 0.0, bore_length_mm = 0.0;
		if (x.holds >= 0 && items[static_cast<size_t>(x.holds)].kind == Kind::Stopper && items[static_cast<size_t>(x.holds)].bore_mm > 0.0) {
			bore_mm = items[static_cast<size_t>(x.holds)].bore_mm;
			bore_length_mm = items[static_cast<size_t>(x.holds)].bore_length_mm;
		} else if (x.holds >= 0 && rests_on(items[static_cast<size_t>(x.holds)]) >= 0) {
			const double rim = g->height - 1e-6;
			bore_mm = 20.0 * std::sqrt(2.0 * g->mouth() * glass::rest_gap()); // (pi d^2 / 4 = pi D g)
			bore_length_mm = 10.0 * std::max(g->radius_outside(rim) - g->radius_inside(rim), 1e-2);
		}
		if (exchange > 0.0 && bore_mm > 0.0) {
			// through it, in series with its own mouth's path: pi r^2 / L, m
			const double r = 0.5e-3 * bore_mm, bore = 3.14159265358979323846 * r * r / (1e-3 * bore_length_mm);
			exchange = 1.0 / (1.0 / exchange + 1.0 / bore);
		}
		const double now = world().edges()[static_cast<size_t>(x.mouth.index)].exchange;
		if (std::fabs(exchange - now) > 1e-3 * exchange) {
			world().set_exchange(x.mouth, exchange);
		}
		// (Stage 111) and by buoyancy: its gas lighter than the room's air rises out of its mouth as the air falls in
		// (Epstein's exchange through a thin opening of its mouth's width; through a stopper's bore, or a lid's gap, the
		// smaller of the two). A vessel that holds a liquid keeps to diffusion (the user's choice, 2026-12-01): its gas is
		// held at its liquid's saturation, a real one's far from it (its evaporation is limited at its surface, which is not
		// yet rated), and buoyancy would carry that saturated gas away many times faster than water evaporates
		// (Stage 548) as far as it has the liquid to: a speck, under MOUTH_SPECK of what the gas holds of its vapour, adds
		// nothing to that gas as it goes. Any at all kept it to diffusion: nine quanta of water left in a crucible boiled dry
		// held its steam in for seconds, and a hundred-thousandth of a degree decided whether they were left
		double liquid = 0.0, vapour = 0.0; // quanta
		const CellState &over = world().snapshot_cell(x.cell);
		for (const CellId c : cells) {
			const CellState &st = world().snapshot_cell(c);
			for (size_t k = st.amount.first(); k < st.amount.size(); k = st.amount.after(k)) {
				const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(k) });
				liquid += def.phase == Phase::Liquid && !def.wall ? static_cast<double>(st.amount[k]) : 0.0;
			}
		}
		const bool wet = liquid > 0.0;
		const CellState &room_gas = world().snapshot_cell(air);
		const auto gas_of = [&](const CellState &st) {
			double n = 0.0;
			for (size_t k = st.amount.first(); k < st.amount.size(); k = st.amount.after(k)) {
				n += table().species(SpeciesId{ static_cast<int32_t>(k) }).phase == Phase::Gas ? static_cast<double>(st.amount[k]) : 0.0;
			}
			return n;
		};
		const double n_in = gas_of(over), n_room = gas_of(room_gas);
		// a gas there is more of than the room's air holds: more than twice its share of it
		const auto beyond_room = [&](size_t k) {
			return n_in > 0.0 && n_room > 0.0 && static_cast<double>(over.amount[k]) / n_in > 2.0 * (static_cast<double>(room_gas.amount[k]) / n_room) + 1e-6;
		};
		std::array<int32_t, 4> vapours{ -1, -1, -1, -1 };
		size_t vapours_n = 0;
		bool many = false; // (more of them than an edge names: all held to diffusion, as before)
		for (size_t k = over.amount.first(); wet && k < over.amount.size(); k = over.amount.after(k)) {
			// (Stage 721) its liquids' own vapours: a gas whose liquid lies there, or its dissolved form (ammonia over its
			// solution: held at the solution's equilibrium as water's vapour is at its liquid's). (Stage 890) By its dissolved form
			// only where there is more of it than the room's air holds: the air's own oxygen, a little of it in any water, is the
			// air's and not the water's, and is weighed with the air
			const bool gas = table().species(SpeciesId{ static_cast<int32_t>(k) }).phase == Phase::Gas;
			const SpeciesId of = gas ? table().liquid_of(SpeciesId{ static_cast<int32_t>(k) }) : SpeciesId{}, solute = gas ? table().dissolved_of(SpeciesId{ static_cast<int32_t>(k) }) : SpeciesId{};
			const auto there = [&](SpeciesId in) { return in.index >= 0 && std::any_of(cells.begin(), cells.end(), [&](CellId c) { return world().snapshot_cell(c).amount[static_cast<size_t>(in.index)] > 0; }); };
			const bool lies = there(of) || (wet && beyond_room(k) && there(solute));
			vapour += lies ? static_cast<double>(over.amount[k]) : 0.0;
			if (lies && over.amount[k] > 0) { // (Stage 721) its liquids' own vapours
				many = many || vapours_n == vapours.size();
				if (!many) {
					vapours[vapours_n++] = static_cast<int32_t>(k);
				}
			}
		}
		const double dry = !wet ? 1.0 : MOUTH_SPECK * vapour > liquid ? 1.0 - liquid / (MOUTH_SPECK * vapour) : 0.0; // 1: none, or next to none
		// (Stage 721) its own gases beyond the room's air (more than twice its share of them; as many as an edge names,
		// those most beyond it), its liquids' vapours not: (Stage 753) what lies as its gas's layer, and a wet vessel's
		// gases by buoyancy
		std::array<int32_t, 4> own{ -1, -1, -1, -1 };
		if (!many) {
			std::array<double, 4> beyond{};
			for (size_t k = over.amount.first(); n_in > 0.0 && n_room > 0.0 && k < over.amount.size(); k = over.amount.after(k)) {
				const SpeciesId id{ static_cast<int32_t>(k) };
				if (table().species(id).phase != Phase::Gas || std::find(vapours.begin(), vapours.end(), id.index) != vapours.end()) {
					continue;
				}
				const double x_in = static_cast<double>(over.amount[k]) / n_in, x_room = static_cast<double>(room_gas.amount[k]) / n_room;
				if (!beyond_room(k)) {
					continue;
				}
				size_t at = own.size();
				for (size_t i = 0; i < own.size(); ++i) {
					if (own[i] < 0 || x_in - x_room > beyond[i]) {
						at = i;
						break;
					}
				}
				for (size_t i = own.size() - 1; at < own.size() && i > at; --i) {
					own[i] = own[i - 1];
					beyond[i] = beyond[i - 1];
				}
				if (at < own.size()) {
					own[at] = id.index;
					beyond[at] = x_in - x_room;
				}
			}
		}
		// (Stage 753, GAME_SPEC §6 Gas layers) its gas's height over its floor (its liquid's surface, or its bottom: the
		// lowest point its gas reaches, tipped) and its mouth's (its lip's, tipped: H cos(turn); upside down, nought), and
		// how fast its layer mixes: a vessel warmer than the room's air convects (a fifth of the free fall speed of its
		// warmth over its height, sqrt(g dT/T H), over that height: design), a stirrer at once
		{
			// (its layer's gases: its own that no liquid has for its vapour: a vapour, as steam off a hydrate heated in a dish,
			// leaves warm and mixed; its liquid's vapours are none of its own already)
			std::array<int32_t, 4> layer{ -1, -1, -1, -1 };
			size_t layer_n = 0;
			for (const int32_t s : own) {
				if (s >= 0 && table().liquid_of(SpeciesId{ s }).index < 0) {
					layer[layer_n++] = s;
				}
			}
			// (and a vessel's that pours its gas into this one, named before any of it lands: what lands lies from the first,
			// whatever the step's length; named once enough had come to be its own, a second's step's first second of a pour
			// was mixed, a sixtieth's a sixtieth)
			for (const Item &y : items) {
				if (&y == &x || y.kind != Kind::Vessel || y.retired || y.mouth.index < 0 || y.cell.index < 0) {
					continue;
				}
				const Edge &into = world().edges()[static_cast<size_t>(y.mouth.index)];
				if (!into.open || into.a != y.cell || into.b != x.cell) {
					continue;
				}
				for (const int32_t s : world().meta(y.cell).layer_species) {
					if (s >= 0 && layer_n < layer.size() && std::find(layer.begin(), layer.end(), s) == layer.end()) {
						layer[layer_n++] = s;
					}
				}
			}
			// (its heights read only while it has a layer's gases, or is to lose them: with none, nothing reads them, and its
			// liquid's level, solved from its glass's shape each step, was 3 % of alum's whole run)
			if (layer[0] >= 0 || world().meta(x.cell).layer_species[0] >= 0) {
				const double turn = turn_of(x), up = std::max(1e-2 * (g->height - g->level(held)), 0.0), r = 1e-2 * g->radius_inside(g->height - 1e-6);
				const bool upside = turn > 0.5 * PI;
				const double height = upside ? up : up * chem::portable::cos(turn) + 2.0 * r * chem::portable::sin(turn), mouth_z = upside ? 0.0 : up * chem::portable::cos(turn);
				const double warm = std::max(kelvin(x.cell) - kelvin(air), 0.0);
				double mixing = height > 0.0 && warm > 0.0 ? 0.2 * std::sqrt(chem::STANDARD_GRAVITY * warm / kelvin(air) * height) / height : 0.0;
				mixing += world().meta(x.cell).stirring > 0.0 ? 1.0 : 0.0;
				const chem::CellMeta &m = world().meta(x.cell);
				if (m.layer_species != layer || std::fabs(m.gas_height - height) > 1e-6 || std::fabs(m.gas_mouth - mouth_z) > 1e-6 || std::fabs(m.gas_mixing - mixing) > 1e-3 * mixing) {
					// (a bench as set out, before its first step: its gases put in as they lie, a gas jar filled from below)
					world().set_gas_layer(x.cell, layer, std::max(height, 0.0), std::clamp(mouth_z, 0.0, std::max(height, 0.0)), mixing, world().ticks() == 0);
				}
			}
		}
		// (its gas's density at its mouth: what of a heavy layer lies under it drives nothing, a light one's at it all)
		const double whole = gas_density_at_mouth(x.cell, kelvin(x.cell)), inside = dry > 0.0 ? whole : 0.0, outside = gas_density(air);
		const bool buoyant = knob_on(x, knobs::Knob::ExchangeBuoyancy); // (Stage 269, M5 off: none)
		// what crosses each way by buoyancy with its gas as dense as `rho` (m^3/s): (Stage 721) at its turn, a vessel tipped
		// pouring its heavy gas out over its lip, the room's air in over the other; through a stopper's bore, or a lid's
		// gap, the smaller of the two; less what a net outflow through it leaves of that (Cooper's), the gas its last step
		// drove out by volume
		const auto through = [&](double rho) {
			double width = 0.02 * g->mouth(), flow = buoyant ? walls::exchange_flow_turned(width, 0.0, rho, outside, turn_of(x)) : 0.0;
			if (bore_mm > 0.0) {
				const double bore = walls::exchange_flow(1e-3 * bore_mm, 1e-3 * bore_length_mm, rho, outside);
				if (bore < flow) {
					flow = bore;
					width = 1e-3 * bore_mm;
				}
			}
			if (flow > 0.0 && whole > 0.0) {
				const StepFlows &flows = sim->flows();
				const size_t slot = static_cast<size_t>(x.mouth.index) * PROCESSES + static_cast<size_t>(Process::Settle);
				if (slot < flows.grams.size() && sim->flows_seconds() > 0.0) {
					const Edge &e = world().edges()[static_cast<size_t>(x.mouth.index)];
					const double out_g = (e.a == x.cell ? 1.0 : -1.0) * flows.grams[slot];
					flow *= walls::exchange_left(out_g * 1e-3 / sim->flows_seconds() / whole, width, std::min(rho, outside), std::max(rho, outside));
				}
			}
			return flow;
		};
		double flow = inside > 0.0 ? through(inside) * dry : 0.0;
		// (Stage 721, the user 2026-12-22: the 2026-12-01 rule narrowed) a wet vessel's own gases beyond the room's air
		// cross by buoyancy, its air and its liquids' own vapours as before: the exchange the weight of its gas less those
		// vapours drives, at the room's temperature, carries those gases (as many as an edge names, those most beyond the
		// room's: more than twice its share of them), and the room's air comes in for them by bulk flow; its warm air is
		// not swapped for the room's (a trace of a gas, as the room's air has or a little more, moved the whole exchange
		// by the root of the weight it made, and with it the warm vessel's air: copper_cycle's beaker 18 C colder)
		std::array<int32_t, 4> buoyant_own = wet && dry < 1.0 ? own : std::array<int32_t, 4>{ -1, -1, -1, -1 };
		double share = 1.0;
		if (wet && dry < 1.0 && !many) {
			const double without = buoyant_own[0] >= 0 ? gas_density_without(x.cell, vapours, kelvin(air)) : 0.0;
			const double foreign = without > 0.0 ? (1.0 - dry) * through(without) : 0.0;
			if (foreign > 0.0) {
				share = flow / (flow + foreign);
				flow += foreign;
			} else {
				buoyant_own = { -1, -1, -1, -1 };
			}
		}
		// (Stage 130) a drained cake on its suction flask: the pump draws the room's air through it, and the air leaves its
		// pores at their liquid's saturation (a cake's pores meet it closely, as a vessel's open mouth does not): through
		// its mouth, room air in and the cake's gas out at that rate
		if (wet) {
			const double suction = suction_air(x, *g);
			if (suction > 0.0 && share < 1.0) {
				share = (share * flow + suction) / (flow + suction);
			}
			flow += suction;
		}
		const Edge &now_e = world().edges()[static_cast<size_t>(x.mouth.index)];
		if (now_e.buoyant != buoyant_own || std::fabs(now_e.damped_share - share) > 1e-3 * share) {
			world().set_damped(x.mouth, buoyant_own, share);
		}
		const double was = world().edges()[static_cast<size_t>(x.mouth.index)].convection;
		if (std::fabs(flow - was) > 1e-3 * std::max(flow, was)) {
			world().set_convection(x.mouth, flow);
		}
	}
}

auto Lab::Impl::cake_keeps_m3(const Item &x, const glass::Vessel &g) const -> double {
	double solid_m3 = 0.0, grains = 0.0;
	const CellState &held = world().snapshot_cell(x.cell);
	for (size_t s = held.amount.first(); s < held.amount.size(); s = held.amount.after(s)) {
		const chem::SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
		if (def.phase == Phase::Solid && !def.wall && held.amount[s] > 0) {
			solid_m3 += static_cast<double>(held.amount[s]) * MOL_PER_QUANTUM * def.molar_volume;
			grains += s < held.particles.size() ? static_cast<double>(held.particles[s]) : 0.0;
		}
	}
	// (Stage 773, GAME_SPEC §11) its pores as far as the pressure across the cake leaves them full (cake_saturation): a
	// cake sucked dry of all but its irreducible share
	const double grain_m = grains > 0.0 ? chem::portable::cbrt(solid_m3 / grains * 6.0 / 3.14159265358979323846) : 0.0;
	const double depth_m = g.frit_area > 0.0 ? solid_m3 / (1.0 - g.cake_porosity) / (g.frit_area * 1e-4) : 0.0; // (its frit_area in cm2)
	const double saturated = glass::cake_saturation(grain_m, depth_m, g.cake_porosity, drop_across(x, depth_m), chem::surface_tension(kelvin(x.cell)), glass::cake_dewatering().breakthrough, 1.0); // (wetted: cos 0)
	return g.holds_ml * 1e-6 + solid_m3 * g.cake_porosity / (1.0 - g.cake_porosity) * saturated;
}

auto Lab::Impl::suction_air(const Item &x, const glass::Vessel &g) const -> double {
	if (!(g.frit_area > 0.0) || x.drains_to < 0 || x.place != Place::On) {
		return 0.0;
	}
	// (Stage 773) drained: what is left over its cake's keeping the frit passes within a step (its keeping moves with its
	// temperature, its surface tension's, so a drain that takes the rest each step can leave a hair over it for good)
	const double water = x.cap * g.frit_ml_min_cm2_bar / 60.0 * g.frit_area * g.suction_bar * 1e-6; // m3/s of water at 20 C
	if (liquid_m3(x.cell) > cake_keeps_m3(x, g) + water * sim->step_seconds()) {
		return 0.0;
	}
	// (Stage 773) the air: what its frit passes under the pump's suction (its maker's dry-air chart), as far as the pump
	// draws it (its free-air flow: the frit passes several times that, so the pump sets the flow)
	const double frit = x.cap * g.frit_air_l_min_cm2_bar * g.frit_area * g.suction_bar, pump = g.pump_l_min; // L/min
	return std::min(frit, pump) * 1e-3 / 60.0;
}

auto Lab::Impl::gas_density(CellId cell) const -> double {
	const CellState &st = world().snapshot_cell(cell);
	double n = 0.0, kg = 0.0;
	for (size_t s = st.amount.first(); s < st.amount.size(); s = st.amount.after(s)) {
		const SpeciesId id{ static_cast<int32_t>(s) };
		if (st.amount[s] == 0 || table().species(id).phase != Phase::Gas) {
			continue;
		}
		const double mol = static_cast<double>(st.amount[s]) * MOL_PER_QUANTUM;
		n += mol;
		kg += mol * static_cast<double>(table().molar_mass_ug(id)) * 1e-9;
	}
	const double t = kelvin(cell);
	return n > 0.0 && t > 0.0 ? world().room_pressure() * (kg / n) / (GAS_CONSTANT * t) : 0.0; // (Stage 101: at the room's)
}

// (Stage 753) its gas's density at its mouth's height, by its layer (its whole's where it has none), at a temperature
auto Lab::Impl::gas_density_at_mouth(CellId cell, double kelvin) const -> double {
	if (!(world().meta(cell).layered > 0.0) || !(world().meta(cell).gas_height > 0.0)) {
		return gas_density(cell); // (no layer: its whole's, bit for bit)
	}
	const CellState &st = world().snapshot_cell(cell);
	std::vector<double> x;
	// (as the step it drives reads it: its layer's mean over that step)
	if (!world().gas_at_over(cell, st, world().meta(cell).gas_mouth, sim->step_seconds(), x) || !(kelvin > 0.0)) {
		return 0.0;
	}
	double mass = 0.0; // kg a mole
	for (size_t s = st.amount.first(); s < st.amount.size(); s = st.amount.after(s)) {
		mass += x[s] * static_cast<double>(table().molar_mass_ug(SpeciesId{ static_cast<int32_t>(s) })) * 1e-9;
	}
	return world().room_pressure() * mass / (GAS_CONSTANT * kelvin);
}

// (Stage 721) its gas's density less some of its species (a wet vessel's liquids' vapours), at a temperature
auto Lab::Impl::gas_density_without(CellId cell, const std::array<int32_t, 4> &without, double kelvin) const -> double {
	const CellState &st = world().snapshot_cell(cell);
	double n = 0.0, kg = 0.0;
	// (Stage 753) a layered cell's at its mouth, as gas_density_at_mouth reads the dry drive: the mean read here, a wet
	// flask's hydrogen laid under its top was driven by the mixture's deficit, a dry one's by the pure gas's, and a speck
	// of liquid (its share of the drive here) moved a dry flask's hydrogen by 7 %
	if (world().meta(cell).layered > 0.0 && world().meta(cell).gas_height > 0.0) {
		std::vector<double> x;
		if (!world().gas_at_over(cell, st, world().meta(cell).gas_mouth, sim->step_seconds(), x)) {
			return 0.0;
		}
		for (size_t s = st.amount.first(); s < st.amount.size(); s = st.amount.after(s)) {
			const SpeciesId id{ static_cast<int32_t>(s) };
			if (st.amount[s] == 0 || table().species(id).phase != Phase::Gas || std::find(without.begin(), without.end(), id.index) != without.end()) {
				continue;
			}
			n += x[s];
			kg += x[s] * static_cast<double>(table().molar_mass_ug(id)) * 1e-9;
		}
		return n > 0.0 && kelvin > 0.0 ? world().room_pressure() * (kg / n) / (GAS_CONSTANT * kelvin) : 0.0;
	}
	for (size_t s = st.amount.first(); s < st.amount.size(); s = st.amount.after(s)) {
		const SpeciesId id{ static_cast<int32_t>(s) };
		if (st.amount[s] == 0 || table().species(id).phase != Phase::Gas || std::find(without.begin(), without.end(), id.index) != without.end()) {
			continue;
		}
		const double mol = static_cast<double>(st.amount[s]) * MOL_PER_QUANTUM;
		n += mol;
		kg += mol * static_cast<double>(table().molar_mass_ug(id)) * 1e-9;
	}
	return n > 0.0 && kelvin > 0.0 ? world().room_pressure() * (kg / n) / (GAS_CONSTANT * kelvin) : 0.0;
}

auto Lab::Impl::lowest_cell(const Item &v) const -> CellId {
	CellId out = v.cell;
	for (const CellId c : layers_of(v)) {
		if (layered_cell(c)) {
			out = c;
		}
	}
	return out;
}

auto Lab::Impl::drain_from(const Item &v, CellId into) const -> EdgeId {
	std::vector<CellId> cells = layers_of(v);
	cells.push_back(v.cell);
	const std::span<const Edge> edges = world().edges();
	for (size_t e = 0; e < edges.size(); ++e) {
		if (edges[e].open && edges[e].drain && edges[e].b == into && std::find(cells.begin(), cells.end(), edges[e].a) != cells.end()) {
			return EdgeId{ static_cast<int32_t>(e) };
		}
	}
	return EdgeId{};
}

auto Lab::Impl::redrain(EdgeId edge, CellId from) -> EdgeId {
	const Edge old = world().edges()[static_cast<size_t>(edge.index)];
	world().disconnect(edge);
	EdgeId moved;
	if (world().connect_drain(from, old.b, &moved) != Refusal::None) {
		return EdgeId{};
	}
	drain_set(world().set_drain(moved, old.rate, old.carried, old.solids_rate));
	drain_set(world().set_drain_from(moved, old.solids_from)); // (Stage 482)
	drain_set(world().set_drain_carried(moved, old.carried_of, old.carried_sizes)); // (Stage 485)
	return moved;
}

auto Lab::Impl::follow_columns() -> void {
	for (Item &x : items) {
		if (x.kind != Kind::Vessel || (x.drains_to < 0 && !(x.pours_into >= 0 && x.inverted))) {
			continue;
		}
		const CellId lowest = lowest_cell(x);
		if (x.pours_into >= 0 && x.inverted && x.pour.index >= 0 && world().edges()[static_cast<size_t>(x.pour.index)].a != lowest) {
			x.pour = redrain(x.pour, lowest);
		}
		if (x.drains_to >= 0) {
			const EdgeId outlet = drain_from(x, items[static_cast<size_t>(x.drains_to)].cell);
			if (outlet.index >= 0 && world().edges()[static_cast<size_t>(outlet.index)].a != lowest) {
				redrain(outlet, lowest);
			}
		}
	}
	for (Item &b : items) {
		if (b.kind != Kind::Burner || b.under < 0 || b.heats.index < 0) {
			continue;
		}
		const Item &v = items[static_cast<size_t>(b.under)];
		if (!v.rings.empty()) {
			continue; // it heats its floor (Stage 53)
		}
		CellId target = v.cell;
		for (const CellId c : layers_of(v)) {
			if (layered_cell(c)) {
				target = c;
			}
		}
		const Edge &e = world().edges()[static_cast<size_t>(b.heats.index)];
		if (e.a == target) {
			continue;
		}
		const double conductance = e.conductance;
		world().disconnect(b.heats);
		if (world().connect(target, flame_cell(b), PHASES_NONE, &b.heats, conductance) != Refusal::None) {
			b.heats = EdgeId{};
		}
	}
}

auto Lab::Impl::take_off_drains(int thing, std::string &why) -> bool {
	if (!end_pours(thing, why)) { // a pour ends where a drain comes off (Stage 27)
		return false;
	}
	for (size_t u = 0; u < items.size(); ++u) {
		if (items[u].drains_to >= 0 && (static_cast<int>(u) == thing || items[u].drains_to == thing) && !take_off_drain(u, why)) {
			return false;
		}
	}
	return true;
}

auto Lab::Impl::take_off_drain(size_t u, std::string &why) -> bool {
	Item &upper = items[u];
	const EdgeId outlet = drain_from(upper, items[static_cast<size_t>(upper.drains_to)].cell); // (from its lowest layer, Stage 49)
	if (outlet.index >= 0) {
		if (!boundary(why)) {
			return false;
		}
		world().disconnect(outlet);
	}
	upper.drains_to = -1;
	return true;
}

auto Lab::Impl::inside_at(const std::string &circuit, int col, int row, int except) const -> int {
	for (size_t i = 0; i < parts.size(); ++i) {
		if (static_cast<int>(i) != except && parts[i].in == circuit && std::abs(parts[i].col - col) < PART_SQUARES && std::abs(parts[i].row - row) < PART_SQUARES) {
			return static_cast<int>(i);
		}
	}
	return -1;
}

auto Lab::Impl::held_by(const std::vector<Part> &among, const std::string &id) -> std::vector<std::string> {
	std::vector<std::string> out{ id };
	for (size_t k = 0; k < out.size(); ++k) {
		for (const Part &p : among) {
			if (p.in == out[k]) {
				out.push_back(p.id);
			}
		}
	}
	return out;
}

auto Lab::Impl::square_free(const std::string &circuit, int col, int row, int except_part, std::string &why) const -> bool {
	if (circuit.empty()) {
		const int there = standing_in(col, row, PART_SQUARES, PART_SQUARES, except_part < 0 ? -1 : static_cast<int>(items.size()) + except_part);
		if (!on_grid(col, row, PART_SQUARES, PART_SQUARES) || there >= 0) {
			why = there >= 0 ? refuse("stands", "\"{value}\" stands there", { { "value", name_of(there) } }) : refuse("off_bench", "that is off the bench");
			return false;
		}
		return true;
	}
	const int c = find_part(circuit);
	if (c < 0 || parts[static_cast<size_t>(c)].kind != PartKind::Circuit) {
		why = refuse("no_circuit", "there is no circuit \"{circuit}\"", { { "circuit", circuit } });
		return false;
	}
	const Part &k = parts[static_cast<size_t>(c)];
	const int there = inside_at(circuit, col, row, except_part);
	if (col < 0 || row < 0 || col + PART_SQUARES > k.inner_w || row + PART_SQUARES > k.inner_h || there >= 0) {
		why = there >= 0 ? refuse("stands_2", "\"{id}\" stands there", { { "id", parts[static_cast<size_t>(there)].id } }) : refuse("off_circuit_s_grid", "that is off the circuit's grid");
		return false;
	}
	return true;
}

auto Lab::Impl::lay_out_parts() -> void {
	// (Stage 1905) inside a circuit every place is doubled, and its grid: what stood apart by a square stands apart by a part.
	// A circuit made since is never smaller than INNER_W by INNER_H; one larger is an old one where two of its parts meet
	for (std::vector<Part> *among : { &parts, &binned }) { // (and one thrown away, with what it holds)
		for (Part &k : *among) {
			if (k.kind != PartKind::Circuit) {
				continue;
			}
			bool old = k.inner_w < INNER_W || k.inner_h < INNER_H;
			for (size_t i = 0; i < among->size() && !old; ++i) {
				const Part &p = (*among)[i];
				old = p.in == k.id && (p.col + PART_SQUARES > k.inner_w || p.row + PART_SQUARES > k.inner_h);
				for (size_t j = 0; j < i && !old; ++j) {
					const Part &q = (*among)[j];
					old = p.in == k.id && q.in == k.id && std::abs(p.col - q.col) < PART_SQUARES && std::abs(p.row - q.row) < PART_SQUARES;
				}
			}
			if (!old) {
				continue;
			}
			k.inner_w = std::max(k.inner_w * PART_SQUARES, INNER_W);
			k.inner_h = std::max(k.inner_h * PART_SQUARES, INNER_H);
			for (Part &p : *among) {
				if (p.in == k.id) {
					p.col *= PART_SQUARES;
					p.row *= PART_SQUARES;
				}
			}
		}
	}
	// on the bench each keeps its square where the others of its four are free, else goes to the nearest four that are, in
	// the order they were made. Those after it count as standing where they stood: none is pushed by one already moved
	std::vector<std::string> standing;
	for (const Part &p : parts) {
		if (p.in.empty()) {
			standing.push_back(p.id);
		}
	}
	std::string moved, kept;
	for (const std::string &id : standing) {
		const int i = find_part(id), self = static_cast<int>(items.size()) + i;
		const auto fits = [&](int col, int row) { return on_grid(col, row, PART_SQUARES, PART_SQUARES) && standing_in(col, row, PART_SQUARES, PART_SQUARES, self) < 0; };
		Part &p = parts[static_cast<size_t>(i)];
		if (fits(p.col, p.row)) {
			continue;
		}
		int best = -1, at_col = p.col, at_row = p.row;
		for (int row = 0; row + PART_SQUARES <= rows; ++row) {
			for (int col = 0; col + PART_SQUARES <= cols; ++col) {
				const int far = (col - p.col) * (col - p.col) + (row - p.row) * (row - p.row);
				if ((best < 0 || far < best) && fits(col, row)) {
					best = far;
					at_col = col;
					at_row = row;
				}
			}
		}
		std::string &told = best < 0 ? kept : moved;
		told += (told.empty() ? "" : ", ") + id;
		if (best < 0) { // nowhere free: in the trash, as a part thrown away is kept, with its wires and rigs (Stage 34, 38)
			bin_part(id);
			trash.push_back(Binned{ id, true, -1, -1 });
		} else {
			p.col = at_col;
			p.row = at_row;
		}
	}
	if (!moved.empty()) {
		note(Notice::Detail, std::string(), "parts are larger than when this was saved: moved to free squares: " + moved);
	}
	if (!kept.empty()) {
		note(Notice::Detail, std::string(), "parts are larger than when this was saved: no room on the bench for " + kept + ": kept in the trash with the wires, and joined again when put back on the bench");
	}
}

auto Lab::Impl::note(Notice::Level level, const std::string &about, const std::string &says) -> void {
	// (Stage 1029, GAME_SPEC §13 Notices) told again of one item at one level in the same words, its figures aside: the one
	// before folds into it, which comes last, as new (a notice part hears it), its words followed by how often. A beaker
	// boiled dry bumping two hundred times is one line, not two hundred pushing the others out of sight
	int times = 1;
	const std::string kind = notice_kind(says);
	for (size_t k = notices.size(); k-- > 0;) {
		const Notice &n = notices[k];
		if (n.item == about && n.level == level && notice_kind(n.says) == kind) {
			times = notice_times(n.says) + 1;
			notices.erase(notices.begin() + static_cast<std::ptrdiff_t>(k));
			notices_read = notices_read > k ? notices_read - 1 : notices_read;
			break;
		}
	}
	notices.push_back(Notice{ static_cast<int64_t>(world().step()), world().ticks(), level, about, times > 1 ? says + " (" + std::to_string(times) + " times)" : says });
	if (notices.size() > MAX_NOTICES) {
		const size_t drop = notices.size() - MAX_NOTICES / 2;
		notices.erase(notices.begin(), notices.begin() + static_cast<std::ptrdiff_t>(drop));
		notices_read = notices_read > drop ? notices_read - drop : 0;
	}
}

} // namespace lab
