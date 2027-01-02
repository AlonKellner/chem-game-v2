// What the sound is paid with (GAME_SPEC §18 AU2, Stage 1820; the user, 2026-12-31: "I want an invariant of energy
// conservation to sounds"): each body's energy lost since the last frame, by cause, from the lab's view of what moved and
// what was given off. Nothing here is read from what the sound was told: a stream the sound hears and no vessel gains by
// pays nothing. An audit's (Ui::audit_sound): the game itself does not ask it
#include "lab/ui.hpp"
#include "ui_impl.hpp"
#include "chem/quantity.hpp"
#include "lab/bubbles.hpp"
#include "lab/glassware.hpp"
#include "lab/shock.hpp"

#include <algorithm>
#include <cmath>

namespace lab {

double Ui::Impl::crack_j(const ItemView &v) const {
	const shock::Material *m = nullptr;
	for (const SubstanceView &c : v.contents) {
		m = m == nullptr && c.wall ? shock::material(c.species) : m;
	}
	m = m == nullptr ? shock::material("glass") : m;
	return m == nullptr ? 0.0 : shock::crack_released_j(m->young, shock::strength(*m, lab_table()), std::max(v.wall_mm, 1.0) * 1e-3, shock::crack().length);
}

void Ui::Impl::sound_spent(sound::Scene &out, const std::map<std::string, bool> &shut_before, const std::map<std::string, std::pair<double, double>> &gas_before) const {
	constexpr double PI = 3.14159265358979323846, ROOM_PA = 101325.0;
	const sound::Data &d = sound::data();
	// (first heard: what sounds has been going on, a frame of it)
	const double dt = sound_spent_ticks < 0 ? clock_speed() / 60.0 : view.ticks > sound_spent_ticks ? static_cast<double>(view.ticks - sound_spent_ticks) / TICKS_PER_SECOND : 0.0;
	sound_spent_ticks = view.ticks;
	const auto pays = [&](const std::string &id, sound::Cause cause, double joules) {
		if (joules > 0.0) {
			out.spent.push_back(sound::Spent{ id, cause, joules });
		}
	};
	// (Stage 1893) what was set down: a thing the lab had in the hand, or elsewhere, the frame before. It loses its motion once,
	// as its way down ends (the picture's record of it, `landings`): one that never moved has nothing to lose
	const bool opening = sound_where.empty();
	std::map<std::string, Whereabouts> stands;
	for (const ItemView &v : view.items) {
		const Whereabouts &now = stands[v.id] = Whereabouts{ v.place, v.stands_in, v.col, v.row, v.in_hand };
		const auto was = sound_where.find(v.id);
		if (!opening && !now.in_hand && (was == sound_where.end() || was->second != now)) {
			sound_moved.insert(v.id);
		}
		const auto landing = landings.find(v.id);
		if (!now.in_hand && (landing == landings.end() || !landing->second.by_hand) && sound_moved.erase(v.id) > 0) {
			const double whole = lab::set_down_g(v);
			pays(v.id, sound::Cause::Motion, 0.5 * (whole > 0.0 ? whole : d.set_down_g) * 1e-3 * d.hand_m_s * d.hand_m_s);
		}
	}
	sound_where = std::move(stands);
	for (const ItemView &v : view.items) {
		if (v.kind == "burner") {
			pays(v.id, sound::Cause::Flame, std::max(v.released_w, 0.0) * dt);
			// its gas let down from its supply's pressure to the room's
			pays(v.id, sound::Cause::Flow, std::max(v.gas_mol_s, 0.0) * 8.314462618 * 293.15 / ROOM_PA * d.supply_pa * dt);
			const auto was = sound_striking.find(v.id);
			if (v.striking && was != sound_striking.end() && !was->second) {
				pays(v.id, sound::Cause::Flame, d.match_j);
			}
			sound_striking[v.id] = v.striking;
			continue;
		}
		if (v.kind != "vessel") {
			continue;
		}
		// what fell into it: its liquid and solid's gain, at the speed it lands at (from 1 cm over its brim down its open
		// column; a drop's own fall, where that is the higher)
		double g = 0.0;
		for (const SubstanceView &c : v.contents) {
			g += c.wall || c.phase == 'g' ? 0.0 : std::max(c.g, 0.0);
		}
		const auto had = sound_held_g.find(v.id);
		if (had != sound_held_g.end() && g > had->second) {
			const glass::Vessel *k = v.glassware.empty() ? nullptr : glass::find(v.glassware, v.nominal_ml);
			const double fall_m = (1.0 + (k != nullptr ? std::max(k->height - k->level(v.condensed_ml + v.displaced_ml), 0.0) : 0.0)) * 1e-2;
			double each_j_kg = chem::STANDARD_GRAVITY * fall_m;
			for (const ItemView &u : view.items) {
				for (const ItemView::Fall &f : u.drop_falls) {
					each_j_kg = f.into == v.id ? std::max(each_j_kg, 0.5 * f.m_s * f.m_s) : each_j_kg;
				}
			}
			pays(v.id, sound::Cause::Landing, (g - had->second) * 1e-3 * each_j_kg);
		}
		sound_held_g[v.id] = g;
		// its bubbles: what made their surfaces, and what the liquid's weight over the floor gives back as they rise; one
		// that collapses, the pressure that crushes it over its volume
		const double tension = bubbles::surface_tension(std::clamp(v.celsius + 273.15, 274.0, 640.0));
		const auto bubbles_j = [&](double r, double rise_m) {
			return 4.0 * PI * r * r * tension + 4.0 / 3.0 * PI * r * r * r * std::max(v.liquid_kg_m3, 0.0) * chem::STANDARD_GRAVITY * std::max(rise_m, 0.0);
		};
		if (v.steam_per_s > 0.0) {
			const double r = v.bubble_radius_cm * 1e-2, rise_m = (v.bubbles_surface ? v.depth_cm : v.bubbles_end_cm) * 1e-2;
			pays(v.id, sound::Cause::Steam, v.steam_per_s * dt * (bubbles_j(r, rise_m) + (v.bubbles_surface && v.boiling ? 0.0 : 4.0 / 3.0 * PI * r * r * r * std::max(v.subcooled_pa, 0.0))));
		}
		pays(v.id, sound::Cause::Gas, dt * (std::max(v.gas_per_s, 0.0) * bubbles_j(v.gas_radius_cm * 1e-2, v.depth_cm * 1e-2) + std::max(v.plume_per_s, 0.0) * bubbles_j(v.plume_bubble_cm * 1e-2, v.depth_cm * 1e-2)));
		// shut or opened since: the stopper pushed home; the gas it held over (or under) the room's pressure, let go
		const auto was = shut_before.find(v.id);
		const auto gas = gas_before.find(v.id);
		if (was != shut_before.end() && was->second != v.shut) {
			if (v.shut) {
				const double kg = v.screwed ? d.cap_g * 1e-3 : v.holds >= 0 && static_cast<size_t>(v.holds) < view.items.size() ? std::max(view.items[static_cast<size_t>(v.holds)].wall_g, 0.0) * 1e-3 : 0.0;
				pays(v.id, sound::Cause::Push, 0.5 * kg * d.pull_m_s * d.pull_m_s);
			} else if (gas != gas_before.end() && !v.burst) { // (burst, its gas pays its glass)
				const glass::Vessel *k = v.glassware.empty() ? nullptr : glass::find(v.glassware, v.nominal_ml);
				const double r = k != nullptr ? 0.5 * k->mouth() * 1e-2 : 0.0, p = gas->second.first * 1e3, m3 = gas->second.second * 1e-6;
				// (pulled out by a hand, the gas under the stopper is drawn thin as it slides: the work of it)
				const double swept = PI * r * r * d.stopper_grip_m, thinned = m3 > 0.0 ? 0.5 * p * swept * swept / m3 : 0.0;
				pays(v.id, sound::Cause::Release, std::abs(p - ROOM_PA) * m3 + thinned);
			}
		}
		// its glass broken since: the strain its crack lets go; burst, its gas's push
		const bool broke = v.cracked || v.burst;
		const auto whole = sound_broke.find(v.id);
		if (broke && whole != sound_broke.end() && !whole->second) {
			pays(v.id, sound::Cause::Break, crack_j(v));
			if (v.burst && gas != gas_before.end()) {
				pays(v.id, sound::Cause::Break, std::max(gas->second.first * 1e3 - ROOM_PA, 0.0) * gas->second.second * 1e-6);
			}
		}
		sound_broke[v.id] = broke;
	}
}

} // namespace lab
