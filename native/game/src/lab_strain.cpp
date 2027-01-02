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

// what a cell touching glass takes its surface to at once, by its effusivity sqrt(k rho c) (J/(m^2 K s^1/2)): its liquid's
// (the solvent's conductivity, its liquids' and solutes' heat over their volume) and its largest solid's, apart (a lump
// lying in water touches the glass beside it: each a contact of its own), and the face its largest solid lies on (cm^2:
// a lump's, its volume to the two thirds); 0 for none (a gas touches it with none)
// and the room its liquids, its largest solid and all its liquids and solids take (m^3)
struct Effusivities {
	double liquid = 0.0, solid = 0.0, solid_cm2 = 0.0;
	double liquid_m3 = 0.0, solid_m3 = 0.0, condensed_m3 = 0.0;
	bool watery = false; // (Stage 1856) its liquid mostly the solvent and what is dissolved in it
};
Effusivities contact_effusivity(const chem::SpeciesTable &table, const chem::CellState &cell, double kelvin) {
	Effusivities out;
	double liquid_heat = 0.0, liquid_m3 = 0.0, solid_m3 = 0.0, water_m3 = 0.0;
	const chem::SpeciesDef *solid = nullptr;
	for (size_t s = cell.amount.first(); s < cell.amount.size(); s = cell.amount.after(s)) {
		const chem::SpeciesDef &d = table.species(chem::SpeciesId{ static_cast<int32_t>(s) });
		if (cell.amount[s] <= 0 || d.wall || d.phase == chem::Phase::Gas) {
			continue;
		}
		const double mol = static_cast<double>(cell.amount[s]) * 1e-12;
		out.condensed_m3 += mol * std::max(d.molar_volume, 0.0);
		if (d.phase == chem::Phase::Liquid || d.phase == chem::Phase::Aqueous) {
			liquid_heat += mol * d.cp;
			liquid_m3 += mol * std::max(d.molar_volume, 0.0);
			water_m3 += d.phase == chem::Phase::Aqueous || d.id == "water" ? mol * std::max(d.molar_volume, 0.0) : 0.0;
		} else if (d.conductivity > 0.0 && d.molar_volume > 0.0 && mol * d.molar_volume > solid_m3) {
			solid_m3 = mol * d.molar_volume;
			solid = &d;
		}
	}
	out.liquid_m3 = liquid_m3;
	out.watery = water_m3 > 0.5 * liquid_m3;
	out.solid_m3 = solid_m3;
	if (liquid_heat > 0.0) {
		const chem::SolventPoint w = chem::solvent_at(table, kelvin);
		const double rho_c = liquid_m3 > 1e-15 ? liquid_heat / liquid_m3 : w.rho * w.cp;
		out.liquid = w.k * rho_c > 0.0 ? std::sqrt(w.k * rho_c) : 0.0;
	}
	if (solid != nullptr) {
		out.solid = std::sqrt(solid->conductivity * solid->cp / solid->molar_volume);
		out.solid_cm2 = chem::portable::pow(solid_m3 * 1e6, 2.0 / 3.0);
	}
	return out;
}

} // namespace

bool Lab::Impl::holds_water_off(const Item &x, const chem::CellState &liquid, double wall_k, double liquid_k) const {
	if (!(wall_k > shock::superheat_limit_k())) { // (no wall cooler than the limit is too hot to wet)
		return false;
	}
	const shock::Material *m = wall_material(x);
	if (m == nullptr) {
		return false;
	}
	const Effusivities e = contact_effusivity(table(), liquid, liquid_k);
	return e.watery && e.liquid > 0.0 && wall_k >= shock::wets_under_k(shock::effusivity(shock::props(*m, table())), e.liquid, liquid_k);
}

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
	const double dt = chem::ticks_seconds(STRAIN_EVERY * chem::STEP_TICKS); // (read a fifteenth of a lab-second at a time)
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
		// (its cost) glass and contents all within a kelvin of the room, nothing carried of a contact: nothing strains it, and
		// nothing is read (a contact that comes meanwhile is read as it comes against the last read, as an arrival)
		{
			const double room_k = world().meta(room).reservoir_temperature;
			double tk = 0.0;
			bool still = sim->temperature(x.cell, tk) && std::fabs(tk - room_k) < 1.0;
			for (size_t k = 0; k < 3 && still; ++k) {
				still = sim->temperature(x.rings[k], tk) && std::fabs(tk - room_k) < 1.0;
			}
			for (size_t k = 0; k < 6 && still && k < x.onset.size(); ++k) {
				still = x.onset[k] < 0.05;
			}
			if (still && !x.cracked) {
				x.strain = 0.0;
				continue;
			}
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
			// what each face takes in (W); and on each face, of its liquids and of its solids apart, the contact that takes its
			// surface the most at once: its share of the step, the step (K, the surface colder), and the room it and all that
			// touches the face with it take (m^3)
			double in_w = 0.0, out_w = 0.0, share_now[2][2] = {}, step_now[2][2] = {}, own_now[2][2] = {}, all_now[2][2] = {};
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
					const Effusivities eff = contact_effusivity(table(), world().snapshot_cell(other), to);
					const int f = inside ? 0 : 1;
					const double step = std::max(tw - to, 0.0);
					// (Stage 1856) too hot to be wetted: steam holds the water off, and it meets the glass once that has cooled
					const bool wets = !eff.watery || tw < shock::wets_under_k(own_e, eff.liquid, to);
					// (a solid takes the face it covers alone: a lump dropped on a hot floor shocks a spot, not the floor; its liquid
					// the rest)
					const double face_cm2 = inside ? r.inside_cm2 : r.outside_cm2;
					const double cover = face_cm2 > 0.0 ? std::min(eff.solid_cm2 / face_cm2, 1.0) : 0.0;
					for (int c = 0; c < 2; ++c) {
						const double share = c == 0 ? (eff.liquid > 0.0 && wets ? (1.0 - cover) * shock::contact_share(own_e, eff.liquid) : 0.0)
													: (eff.solid > 0.0 ? cover * shock::contact_share(own_e, eff.solid) : 0.0);
						if (share * step > share_now[f][c] * step_now[f][c] || (share > share_now[f][c] && !(step > 0.0))) {
							share_now[f][c] = share;
							step_now[f][c] = step;
							own_now[f][c] = c == 0 ? eff.liquid_m3 : eff.solid_m3;
							all_now[f][c] = eff.condensed_m3;
						}
					}
				}
			}
			const double t = r.thickness_cm * 1e-2, a_in = r.inside_cm2 * 1e-4, a_out = r.outside_cm2 * 1e-4;
			if (!(t > 0.0) || !(a_in > 0.0) || !(a_out > 0.0)) {
				continue;
			}
			const double q_out = out_w / a_out, q_in = in_w / a_in;
			const double settled = shock::through(shock::slab(q_out, q_in, t, p.conductivity), q_out, q_in, t, p.conductivity, k == 0);
			const double fade = chem::portable::exp(-dt / std::max(shock::relax_s(t, p.conductivity, p.rho_c()), 1e-9));
			double onset = 0.0;
			// (Stage 1839) the profile of a heat through it comes in over the slab's own time, as an onset's goes: a flame's first
			// moment has bent nothing yet. (A save from before the stage: as settled as it was read then)
			if (x.onset.size() == 30) {
				x.onset.insert(x.onset.end(), 3, -1.0);
			}
			x.onset.resize(33, 0.0);
			double &through = x.onset[30 + k];
			through = through < 0.0 ? settled : settled + (through - settled) * fade;
			for (size_t f = 0; f < 2; ++f) {
				// (a contact's arrival alone, a liquid's or a solid's: the glass warming under one that stays is the heat
				// through it, (a); and only as much of it as came: what melts or crystallises where it lies, its matter
				// there before it, arrives at the face it touched already)
				double &carried = x.onset[2 * k + f];
				double arrived = 0.0;
				for (size_t c = 0; c < 2; ++c) {
					double &was = x.onset[6 + 4 * k + 2 * f + c], &was_all = x.onset[18 + 4 * k + 2 * f + c];
					const double came = own_now[f][c] > 0.0 ? std::clamp((all_now[f][c] - was_all) / own_now[f][c], 0.0, 1.0) : 0.0;
					arrived += std::max(share_now[f][c] - was, 0.0) * step_now[f][c] * came;
					was_all = all_now[f][c];
					was = share_now[f][c];
				}
				carried = x.strain_seen ? shock::onset(carried, arrived, 0.0, fade) : 0.0;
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
		// (its cost: every fourth read, about a quarter of a lab-second, each vessel at its own read of the four, not all at
		// once; a profile changes over seconds)
		const int64_t read = world().ticks() / (STRAIN_EVERY * chem::STEP_TICKS);
		if (x.profile.length() > 0.0 && x.profile_made != x.hoop_made && ((read + static_cast<int64_t>(i)) % 4 == 0 || x.hoop_made == ~uint64_t{ 0 })) {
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
	if (world().mid_step()) { // (Stage 1902) what a command moved in this step is not settled: no drain can be made, given a rate or closed now; the next step does it
		return;
	}
	for (Item &x : items) {
		if (!x.cracked || x.retired || x.burst || world().meta(x.cell).frozen) {
			continue;
		}
		const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml);
		const int tray_at = find("tray");
		const CellId onto = x.col >= 0 ? puddle_at(item_x_cm(x)) : tray_at >= 0 ? items[static_cast<size_t>(tray_at)].cell : CellId{};
		leak_only_onto(x, onto); // (Stage 1902) moved, it leaks where it stands and nowhere else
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
		const Refusal set = world().set_drain(edge, std::min(rate, liquid_m3(x.cell) / sim->step_seconds()), 0.0, 0.0);
		CHEM_ASSERT(set == Refusal::None, refusal_text(set)); // (Stage 1902: a drain with no rate lets everything through)
	}
}

// (Stage 1902) a cracked vessel's leaks to the places it stood at before are closed: every drain of its cells to a puddle, a tray
// or a sink that is not `onto`, its own pour's aside (what it pours goes through the cell its stream hangs in, or to what it pours into)
auto Lab::Impl::leak_only_onto(const Item &x, CellId onto) -> void {
	std::vector<CellId> cells = layers_of(x);
	cells.push_back(x.cell);
	const CellId poured = x.pours_into >= 0 ? poured_cell(items[static_cast<size_t>(x.pours_into)]) : CellId{};
	const auto stood_at = [&](CellId c) {
		return std::any_of(puddles.begin(), puddles.end(), [&](const Puddle &p) { return p.cell == c; }) ||
			std::any_of(items.begin(), items.end(), [&](const Item &i) { return (i.kind == Kind::Tray && i.cell == c) || (i.kind == Kind::WaterTap && i.sink == c); });
	};
	for (size_t e = 0; e < world().edges().size(); ++e) {
		const Edge &d = world().edges()[e];
		if (d.open && d.drain && !(d.b == onto) && !(d.b == poured) && std::find(cells.begin(), cells.end(), d.a) != cells.end() && stood_at(d.b)) {
			const Refusal parted = world().disconnect(EdgeId{ static_cast<int32_t>(e) });
			CHEM_ASSERT(parted == Refusal::None, refusal_text(parted));
		}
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
	const Effusivities contact = contact_effusivity(table(), world().snapshot_cell(from.cell), poured);
	// (Stage 1856) hotter than it can wet, it strains the glass once that has cooled to where it can
	const double own_e = shock::effusivity(p), met_k = contact.watery ? std::min(glass_k, shock::wets_under_k(own_e, contact.liquid, poured)) : glass_k;
	const double ratio = shock::stiffness(*m) * shock::contact_share(own_e, contact.liquid) * (met_k - poured) / strength;
	if (ratio >= shock::warn_share()) {
		note(Notice::Warning, into.id,
			text_of("pouring %.0f C ", poured - 273.15) + from.id + " into the " + text_of("%.0f C ", glass_k - 273.15) + into.id + " can crack its glass" +
				text_of(" (%.0f %% of what cracks it)", 100.0 * ratio));
	}
}

} // namespace lab
