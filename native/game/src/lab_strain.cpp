// Glass that cracks from sudden heat or cold (GAME_SPEC §6 "Glass that cracks", Stage 714,
// docs/TDD_714_GLASS_CRACKS.md): each step, each vessel's wall's thermal stress read from its cells (lab/shock.hpp);
// past half its strength a warning, at it a crack where it peaked, its liquid let out below the crack into the floor's
// puddle there. Warned, never refused (the user's rule); W3 off, its glass does not break.
#include "lab_impl.hpp"

#include "lab/shock.hpp"
#include "chem/math.hpp"

#include <algorithm>
#include <cmath>

namespace lab {

namespace {

// what a cell touching glass takes its surface to at once: its effusivity sqrt(k rho c) (J/(m^2 K s^1/2)), of its
// condensed part alone (a liquid's: the solvent's conductivity; a solid's alone: its largest solid's); 0 for gas
double contact_effusivity(const chem::SpeciesTable &table, const chem::CellState &cell, const chem::CellMeta *meta, double kelvin) {
	const chem::Fill fill = chem::fill_of(table, cell, kelvin, meta);
	if (!fill.defined || !(fill.condensed > 1e-12)) {
		return 0.0;
	}
	bool liquid = false;
	double solid_k = 0.0, solid_mol = 0.0, heat = 0.0;
	for (size_t s = cell.amount.first(); s < cell.amount.size(); s = cell.amount.after(s)) {
		const chem::SpeciesDef &d = table.species(chem::SpeciesId{ static_cast<int32_t>(s) });
		if (cell.amount[s] <= 0 || d.wall || d.phase == chem::Phase::Gas) {
			continue;
		}
		const double mol = static_cast<double>(cell.amount[s]) * 1e-12;
		heat += mol * d.cp;
		if (d.phase == chem::Phase::Liquid || d.phase == chem::Phase::Aqueous) {
			liquid = true;
		} else if (d.conductivity > 0.0 && mol > solid_mol) {
			solid_mol = mol;
			solid_k = d.conductivity;
		}
	}
	const double k = liquid ? chem::solvent_at(table, kelvin).k : solid_k;
	const double v = k * heat / fill.condensed;
	return v > 0.0 ? std::sqrt(v) : 0.0;
}

} // namespace

auto Lab::Impl::wall_material(const Item &x) const -> const shock::Material * {
	if (x.rings.size() != 3) {
		return nullptr;
	}
	const chem::CellState &floor = world().snapshot_cell(x.rings.front());
	for (size_t s = floor.amount.first(); s < floor.amount.size(); s = floor.amount.after(s)) {
		const chem::SpeciesDef &d = table().species(chem::SpeciesId{ static_cast<int32_t>(s) });
		if (d.wall && floor.amount[s] > 0) {
			return shock::material(d.id);
		}
	}
	return nullptr;
}

auto Lab::Impl::strain_walls() -> void {
	const double dt = chem::ticks_seconds(sim->step_ticks());
	const uint16_t heat_bit = chem::process_bit(chem::Process::Heat);
	const double warn = shock::warn_share();
	for (size_t i = 0; i < items.size(); ++i) {
		Item &x = items[i];
		if (x.kind != Kind::Vessel || x.rings.size() != 3 || x.retired || x.burst || world().meta(x.cell).frozen) {
			continue;
		}
		const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml);
		const shock::Material *m = g != nullptr ? wall_material(x) : nullptr;
		if (m == nullptr) {
			continue;
		}
		const shock::Props p = shock::props(*m, table());
		const double strength = shock::strength(*m, table()), stiff = shock::stiffness(*m), own_e = shock::effusivity(p);
		if (!(strength > 0.0) || !(p.conductivity > 0.0)) {
			continue;
		}
		const std::vector<walls::Ring> rings = rings_now(x, g);
		std::vector<CellId> column{ x.cell };
		for (const CellId c : layers_of(x)) {
			column.push_back(c);
		}
		double worst = 0.0, at_cm = 0.0;
		int cause = 0; // 0 its heat through it, 1 a sudden contact, 2 along its wall
		for (size_t k = 0; k < 3; ++k) {
			const walls::Ring &r = rings[k];
			double tw = 0.0;
			if (!sim->temperature(x.rings[k], tw)) {
				continue;
			}
			// what each face takes in (W); and its contact that takes its surface the most at once: its share of the step and
			// the step (K, the surface colder)
			double in_w = 0.0, out_w = 0.0, share_now[2] = { 0.0, 0.0 }, step_now[2] = { 0.0, 0.0 };
			for (const int32_t at : world().edges_of(x.rings[k])) {
				const Edge &e = world().edges()[static_cast<size_t>(at)];
				const CellId other = e.a == x.rings[k] ? e.b : e.a;
				if (!e.open || e.phases != PHASES_NONE || !(e.conductance > 0.0) || (e.off & heat_bit) != 0 ||
					std::find(x.rings.begin(), x.rings.end(), other) != x.rings.end()) {
					continue;
				}
				double to = 0.0;
				if (other == room) {
					to = world().meta(room).reservoir_temperature;
				} else if (!sim->temperature(other, to) || !(to > 0.0)) {
					continue;
				}
				const bool inside = std::find(column.begin(), column.end(), other) != column.end() ||
					std::any_of(x.contacts.begin(), x.contacts.end(), [&](const Item::Contact &c) { return c.cell == other; });
				(inside ? in_w : out_w) += e.conductance * (to - tw);
				if (other != room) {
					const double share = shock::contact_share(own_e, contact_effusivity(table(), world().snapshot_cell(other), &world().meta(other), to));
					const int f = inside ? 0 : 1;
					if (share * std::max(tw - to, 0.0) > share_now[f] * step_now[f] || (share > share_now[f] && !(tw > to))) {
						share_now[f] = share;
						step_now[f] = std::max(tw - to, 0.0);
					}
				}
			}
			const double t = r.thickness_cm * 1e-2, a_in = r.inside_cm2 * 1e-4, a_out = r.outside_cm2 * 1e-4;
			if (!(t > 0.0) || !(a_in > 0.0) || !(a_out > 0.0)) {
				continue;
			}
			const double q_out = out_w / a_out, q_in = in_w / a_in;
			const double through = shock::through(shock::slab(q_out, q_in, t, p.conductivity), q_out, q_in, t, p.conductivity, k == 0);
			const double fade = chem::portable::exp(-dt / std::max(shock::relax_s(t, p.conductivity, p.rho_c()), 1e-9));
			double onset = 0.0;
			x.onset.resize(12, 0.0);
			for (size_t f = 0; f < 2; ++f) {
				// (a contact's arrival alone: the glass warming under one that stays is the heat through it, (a))
				double &carried = x.onset[2 * k + f], &was = x.onset[6 + 2 * k + f];
				carried = x.strain_seen ? shock::onset(carried, share_now[f] * step_now[f], was * step_now[f], fade) : 0.0;
				was = share_now[f];
				onset = std::max(onset, carried);
			}
			const double s = stiff * std::max(through, onset) / strength;
			if (s > worst) {
				worst = s;
				cause = onset > through ? 1 : 0;
				at_cm = k == 0 ? 0.0 : 0.5 * (r.from + r.to);
			}
		}
		// along its wall: once a profile is made, from a shell's length over its foot (lab/shock.hpp)
		if (x.profile.length() > 0.0 && x.profile_made != x.hoop_made) {
			x.hoop_made = x.profile_made;
			const walls::Ring &r = rings[1];
			const double t = r.thickness_cm * 1e-2, beta = shock::shell_beta(std::max(r.radius * 1e-2 + 0.5 * t, 1e-4), t, m->poisson);
			double where = 0.0;
			x.hoop_k = beta > 0.0 ? shock::hoop([&](double s) { return x.profile.at(s); }, x.profile.length(), PI / beta, beta, 24, &where) : 0.0;
			x.hoop_cm = x.profile_from + where * 100.0;
		}
		const double along = x.profile.length() > 0.0 ? m->young * m->expansion * x.hoop_k / strength : 0.0;
		if (along > worst) {
			worst = along;
			cause = 2;
			at_cm = x.hoop_cm;
		}
		x.strain_seen = true;
		x.strain = worst;
		x.strain_most = std::max(x.strain_most, worst);
		if (x.cracked) {
			continue;
		}
		static const char *const causes[3] = { "the heat through its glass", "a sudden cold on its hot glass", "its glass colder than the glass about it" };
		if (worst >= 1.0 && knob_on(x, knobs::Knob::SafetyBurst)) {
			crack(i, at_cm, worst, causes[cause]);
			continue;
		}
		if (worst >= warn && !x.strain_warned) {
			x.strain_warned = true;
			note(Notice::Warning, x.id, x.id + text_of("'s glass is strained: %.0f %% of what cracks it", 100.0 * worst) + " (" + causes[cause] + ")");
		} else if (worst < 0.8 * warn) {
			x.strain_warned = false;
		}
	}
}

auto Lab::Impl::crack(size_t i, double at_cm, double ratio, const std::string &cause) -> void {
	Item &x = items[i];
	x.cracked = true;
	x.crack_cm = std::max(at_cm, 0.0);
	x.crack_ticks = world().ticks();
	x.cracked_at = ratio;
	events.push_back(Event{ static_cast<int64_t>(world().step()), world().ticks(), "cracked", x.id });
	note(Notice::Danger, x.id,
		x.id + text_of(" cracked at %.1f s", chem::ticks_seconds(world().ticks())) + " (" + cause + ")" +
			(x.crack_cm > 0.0 ? text_of(": it leaks below %.1f cm", x.crack_cm) : std::string(": its floor leaks")));
}

auto Lab::Impl::set_cracks() -> void {
	for (Item &x : items) {
		if (!x.cracked || x.retired || x.burst || world().meta(x.cell).frozen) {
			continue;
		}
		const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml);
		const int tray_at = find("tray");
		const CellId onto = x.col >= 0 ? puddle_at(item_x_cm(x)) : tray_at >= 0 ? items[static_cast<size_t>(tray_at)].cell : CellId{};
		if (g == nullptr || onto.index < 0) {
			continue;
		}
		EdgeId edge = drain_from(x, onto);
		if (edge.index < 0 && world().connect_drain(lowest_cell(x), onto, &edge) != Refusal::None) {
			continue;
		}
		// its level over the crack, the liquid its slit lets out (the floor's across it under the whole head)
		const Fill held = fill(x);
		const double level_m = held.defined ? std::max(g->level(held.condensed * 1e6) - g->floor, 0.0) / 100.0 : 0.0;
		const bool floor = !(x.crack_cm > g->floor);
		const double rate = shock::slit_m3_s(shock::crack(), floor ? 0.0 : (x.crack_cm - g->floor) / 100.0, level_m, floor);
		world().set_drain(edge, std::min(rate, liquid_m3(x.cell) / sim->step_seconds()), 0.0, 0.0);
	}
}

auto Lab::Impl::warn_pour_shock(const Item &from, const Item &into) -> void {
	// (Stage 714) before a pour: what the poured liquid would take the hottest glass it lands on to at once
	const shock::Material *m = wall_material(into);
	if (m == nullptr || into.cracked || !knob_on(into, knobs::Knob::SafetyBurst)) {
		return;
	}
	const shock::Props p = shock::props(*m, table());
	const double strength = shock::strength(*m, table());
	double poured = 0.0, glass_k = 0.0, wet = 0.0;
	if (!(strength > 0.0) || !sim->temperature(from.cell, poured) || !sim->temperature(into.rings[0], glass_k)) {
		return;
	}
	if (sim->temperature(into.rings[1], wet)) {
		glass_k = std::max(glass_k, wet);
	}
	const double e = contact_effusivity(table(), world().snapshot_cell(from.cell), &world().meta(from.cell), poured);
	const double ratio = shock::stiffness(*m) * shock::contact_share(shock::effusivity(p), e) * (glass_k - poured) / strength;
	if (ratio >= shock::warn_share()) {
		note(Notice::Warning, into.id,
			text_of("pouring %.0f C ", poured - 273.15) + from.id + " into the " + text_of("%.0f C ", glass_k - 273.15) + into.id + " can crack its glass" +
				text_of(" (%.0f %% of what cracks it)", 100.0 * ratio));
	}
}

} // namespace lab
