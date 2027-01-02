// The lab's sound on the screen (GAME_SPEC §13.22, Stage 715): each frame's scene from the bench's view, the mixer
// writing it at the host's rate, the settings' volume and mute over it
#include "lab/ui.hpp"
#include "ui_impl.hpp"
#include "chem/math.hpp"
#include "chem/quantity.hpp"
#include "lab/flame.hpp"
#include "lab/flame_field.hpp"
#include "lab/glassware.hpp"
#include "lab/shell.hpp"
#include "lab/shock.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

namespace lab {

// every vessel on the bench that sounds, from the view the last frame left: its bubbles (a steam bubble's and a gas's
// size, their rates, the liquid), (Stage 725) a stream or drops landing in it from another, and the open air column
// over its liquid that rings with them; placed left to right by its footprint's middle on the bench. (Stage 745) Its
// glass wall's own modes (data/glass_modes.json at its fill), and the blows on it since the last frame: set down (as
// its landing ends: on the bench's wood, a rack's, a burner's or balance's metal, or into another vessel, whose glass
// rings too), shut by a stopper (at the brim, soft), burst. Paused, none: the sound glides to silence as the picture
// stands
// (Stage 948) where an item sounds, m: its footprint's middle across the bench and up from its floor, in the bench's
// placed layer
std::array<double, 3> Ui::Impl::sound_place(const ItemView &v) const {
	const double per_m = glass_px_per_cm() * 100.0;
	if (!(per_m > 0.0)) {
		return {};
	}
	const Rect r = foot(v);
	return { (r.x + 0.5 * r.w - BENCH.x) / per_m, (BENCH.y + BENCH.h - (r.y + 0.5 * r.h)) / per_m, 0.0 };
}

// (Stage 948) the listener's ears: in the room ears_m in front of the bench's placed layer, at the cursor's height, a
// head apart about its place across the bench (the bench's middle while the cursor is off it)
sound::Ears Ui::Impl::sound_ears() const {
	sound::Ears e;
	const double per_m = glass_px_per_cm() * 100.0;
	if (!(per_m > 0.0)) {
		return e;
	}
	const bool over = hand_px >= BENCH.x && hand_px <= BENCH.x + BENCH.w && hand_py >= BENCH.y && hand_py <= BENCH.y + BENCH.h;
	const double x = ((over ? hand_px : BENCH.x + 0.5f * BENCH.w) - BENCH.x) / per_m, y = (BENCH.y + BENCH.h - (over ? hand_py : BENCH.y + 0.5f * BENCH.h)) / per_m;
	const sound::Data &d = sound::data();
	e.on = true;
	// (Stage 978) ears_m at the experiment's opening view; zoomed from it, as far as a camera of a fixed angle stands to
	// show what is shown: nearer zoomed in, farther zoomed out, between near_m and far_m (the mixer glides them there)
	const double zoom = vw.scale > 0.0f ? static_cast<double>(vw.scale) : 1.0;
	const double opening = sound_opening > 0.0f ? static_cast<double>(sound_opening) : 1.0;
	const double z = std::clamp(d.ears_m * opening / zoom, std::min(d.near_m, d.ears_m), std::max(d.far_m, d.ears_m));
	e.left = { x - 0.5 * d.head_m, y, z };
	e.right = { x + 0.5 * d.head_m, y, z };
	return e;
}

auto Ui::Impl::sound_scene() const -> sound::Scene {
	sound::Scene out;
	if (!lab || shown_scene || paused || sleep_state != Sleep::Awake || view.cols <= 0) { // (Stage 1079: dozing, it glides to silence)
		sound_mark = paused ? sound_mark : -1; // (Stage 1796) what lands meanwhile is not heard after
		return out;
	}
	constexpr double GRAVITY_CM_S2 = chem::STANDARD_GRAVITY * 100.0, PI = 3.14159265358979323846;
	const size_t count = view.items.size();
	std::vector<sound::Source> each(count);
	std::vector<char> sounds(count, 0);
	std::vector<double> column_cm(count, 0.0);
	for (size_t i = 0; i < count; ++i) {
		const ItemView &v = view.items[i];
		if (v.kind != "vessel") {
			continue;
		}
		sound::Source &s = each[i];
		s.id = v.id;
		s.pan = std::clamp(2.0 * (v.col + 0.5 * v.w) / view.cols - 1.0, -1.0, 1.0);
		s.at = sound_place(v);
		const glass::Vessel *g = v.glassware.empty() ? nullptr : glass::find(v.glassware, v.nominal_ml);
		if (g != nullptr) { // its open column over its liquid, its mouth (none shut)
			column_cm[i] = std::max(g->height - g->level(v.condensed_ml + v.displaced_ml), 0.0);
			// (Stage 745) its glass wall's modes, lowered by the liquid against it
			const double inside = g->height - g->floor, ml = v.condensed_ml + v.displaced_ml;
			s.wall_fill = inside > 0.0 && ml > 0.0 ? std::clamp((g->level(ml) - g->floor) / inside, 0.0, 1.0) : 0.0;
			s.wall_hz = shell::wall(v.glassware, v.nominal_ml, s.wall_fill, v.liquid_kg_m3 > 0.0 ? v.liquid_kg_m3 : 1000.0).hz;
			if (!v.shut) {
				s.column_m = column_cm[i] * 1e-2;
				s.mouth_m = g->mouth() * 1e-2;
			}
		}
		s.depth_m = v.depth_cm * 1e-2;
		if (v.liquid_kg_m3 > 0.0) {
			s.rho = v.liquid_kg_m3;
			s.nu = v.liquid_nu;
			s.pressure_pa = v.liquid_pa;
		}
		const double gas = v.gas_per_s + v.plume_per_s, steam = v.steam_per_s;
		if ((steam > 0.0 || gas > 0.0) && v.liquid_kg_m3 > 0.0) {
			s.steam_per_s = steam;
			s.steam_radius_m = v.bubble_radius_cm * 1e-2;
			s.steam_surface = v.bubbles_surface && v.boiling ? 1.0 : 0.0;
			s.subcooled_pa = v.subcooled_pa;
			s.subcooled_k = v.subcooled_k;
			s.steam_rise_m = (v.bubbles_surface ? v.depth_cm : v.bubbles_end_cm) * 1e-2;
			s.steam_void = steam > 0.0 ? v.steam_void : 0.0;
			s.gas_per_s = gas;
			// the gas's bubbles' size: the reaction's, or the plume's where it alone gives off gas
			s.gas_radius_m = (v.gas_per_s > 0.0 ? v.gas_radius_cm : v.plume_bubble_cm) * 1e-2;
			sounds[i] = 1;
		}
	}
	// (Stage 725) what lands in a vessel with liquid in it: a stream plunging (its speed at the surface from the speed it
	// left at and its fall, 1 cm over the brim and down the receiver's column); (Stage 1796) heard by its lengths aloft
	// that land now, from its front's landing to its end's, as they are drawn
	for (size_t j = 0; j < count; ++j) {
		const ItemView &v = view.items[j];
		const int into = v.lands_into;
		if (into < 0 || static_cast<size_t>(into) >= count || static_cast<size_t>(into) == j || view.items[static_cast<size_t>(into)].kind != "vessel" || !(view.items[static_cast<size_t>(into)].condensed_ml > 0.0)) {
			continue;
		}
		const size_t k = static_cast<size_t>(into);
		sound::Source &s = each[k];
		const double under_cm = 1.0 + column_cm[k];
		double ml_s = 0.0;
		for (const ItemView::Aloft &a : v.aloft) {
			const bool lands = !a.drop && !a.solid && a.began_s + ahead_s() >= a.falls_s && (a.open || a.ended_s + ahead_s() < a.falls_s);
			ml_s += lands && a.began_s > a.ended_s ? a.ml / (a.began_s - a.ended_s) : 0.0;
		}
		if (ml_s > 0.0) {
			// (Stage 956) its speed from its fall alone: a stream's aloft `cm_s` is its rate (m3/s), not a speed (read as one
			// since Stage 725: some 1e-5 cm/s, so nothing); the lip's own, some 0.3 m/s, is 2 % of the landing's
			const double left_cm_s = 0.0;
			s.jet_ml_s += ml_s;
			s.jet_m_s = std::sqrt(left_cm_s * left_cm_s + 2.0 * GRAVITY_CM_S2 * under_cm) * 1e-2;
			s.jet_fall_m = under_cm * 1e-2;
			sounds[k] = 1;
		}
	}
	// (Stage 769) every burner with its flame or its gas: its roar from its heat release, peaked by its flame's height,
	// its flicker, its gas's hiss, struck back its barrel's ring; its pops at a flag's edge
	std::vector<sound::Pop> pops;
	for (size_t i = 0; i < count; ++i) {
		const ItemView &v = view.items[i];
		if (v.kind != "burner" || v.place == "cabinet" || v.place == "trash" || v.place == "outbox" || !v.lamp.empty() || v.oven) {
			continue;
		}
		sound::Source &s = each[i];
		s.id = v.id;
		s.pan = std::clamp(2.0 * (v.col + 0.5 * v.w) / view.cols - 1.0, -1.0, 1.0);
		// (Stage 948) a burner under a vessel stands where it is drawn: under that vessel's foot
		const bool under = v.place == "under" && v.under >= 0 && static_cast<size_t>(v.under) < count;
		s.at = sound_place(under ? view.items[static_cast<size_t>(v.under)] : v);
		const bool shows = v.flame_shows();
		if (shows || v.struck_back) {
			s.flame_w = std::max(v.released_w, 0.0);
			// (Stage 842) a gas burner's flame on its mouth roars by Smith and Kilham's law over a Bunsen's wide open,
			// its mixture's flow through its mouth or each hole of its grid
			const flame::Bunsen *b = v.spirit || v.struck_back ? nullptr : flame::gas_burner(v.make.empty() ? "bunsen" : v.make);
			if (b != nullptr && v.gas_mol_s > 0.0) {
				const flame::Bunsen &ref = flame::bunsen();
				const auto jet = [](const flame::Bunsen &m, double gas_mol_s) {
					sound::Jet j;
					j.mix_mol_s = gas_mol_s * (1.0 + m.primary_air * m.air_per_mol);
					j.burning_m_s = m.burning_m_s;
					if (const flame_field::Grid *g = flame_field::grid_of(m.kind)) {
						j.ports = g->holes;
						j.port_m = g->hole_m;
						j.area_m2 = g->hole_m * g->hole_m; // (square holes)
					} else {
						j.port_m = m.bore;
						j.area_m2 = 0.25 * PI * m.bore * m.bore;
					}
					return j;
				};
				const double ref_mol_s = 101325.0 * ref.gas_ml_min * 1e-6 / 60.0 / (8.314462618 * ref.metered_k);
				s.flame_w = sound::data().roar_at_w * sound::jet_power(jet(*b, v.gas_mol_s)) / sound::jet_power(jet(ref, ref_mol_s));
				// a grid's flamelets, a few mm tall, peak not by their height but by Smith and Kilham's constant Strouhal number
				// on the port and its burning speed: a Bunsen's at the same setting, times its speed over its port
				if (const flame_field::Grid *g = flame_field::grid_of(b->kind); g != nullptr && g->hole_m > 0.0) {
					const flame_field::Kind *bk = flame_field::kind("bunsen");
					const double at = bk != nullptr ? sound::roar_hz(flame_field::box_at(*bk, flame_param(v), 0.0).height_m) : 0.0;
					s.roar_hz = at * (b->burning_m_s / ref.burning_m_s) * (ref.bore / g->hole_m);
				}
			}
			s.flame_air = v.spirit ? 0.0 : v.air;
			const flame_field::Kind *k = flame_field::kind(flame_kind(v));
			const flame_field::Box box = k != nullptr ? flame_field::box_at(*k, flame_param(v), 0.0) : flame_field::Box{};
			s.roar_hz = sound::roar_hz(box.height_m);
			s.flicker_hz = flame_field::flicker_hz(flame_kind(v));
			if (v.struck_back) { // (its flame at its jet: its barrel's air column, its gas half way to the flame's heat)
				s.barrel_hz = sound::barrel_hz(flame::bunsen().barrel, 0.5 * (v.flame_c + 273.15 + 293.15));
			}
		}
		s.gas_mol_s = v.gas_mol_s;
		const std::array<bool, 4> now{ shows, v.struck_back, v.blown_out, v.striking };
		const auto was = sound_burners.find(v.id);
		if (was != sound_burners.end()) {
			const std::array<bool, 4> &w = was->second;
			const sound::Data &dd = sound::data();
			const double pa = !w[0] && now[0] ? dd.pop_pa : !w[1] && now[1] ? dd.pop_pa * dd.strike_back : !w[2] && now[2] ? dd.pop_pa * dd.blow_out : 0.0;
			if (pa > 0.0) {
				pops.push_back(sound::Pop{ v.id, pa * (v.spirit ? 0.2 : 1.0), 0.0 }); // (a wick's flame lights gently)
			}
			if (!w[3] && now[3]) {
				pops.push_back(sound::Pop{ v.id, dd.match_pa, dd.match_s });
			}
		}
		sound_burners[v.id] = now;
		sounds[i] = s.flame_w > 0.0 || s.gas_mol_s > 0.0 ? 1 : sounds[i];
		for (const sound::Pop &p : pops) {
			sounds[i] = p.id == v.id ? 1 : sounds[i];
		}
	}
	out.pops = std::move(pops);
	// (Stage 745) the blows on glass since the last frame: each struck vessel sounds this frame
	const sound::Data &d = sound::data();
	const auto index_of = [&](const std::string &id) {
		for (size_t i = 0; i < count; ++i) {
			if (view.items[i].id == id) {
				return static_cast<int>(i);
			}
		}
		return -1;
	};
	// (Stage 832) the reference's modal mass: the mode its blow was heard by
	const double reference_mass = [&]() {
		const shell::Wall r = shell::wall(d.modes_kind, d.modes_ml, 0.0, 0.0);
		for (size_t m = 0; m < r.hz.size(); ++m) {
			if (r.n[m] == d.modes_n) {
				return r.mass[m];
			}
		}
		return 0.0;
	}();
	const auto strike = [&](int i, double pa_s, double contact_s, double at, sound::Cause cause, const std::string &by = "", bool stops = false) {
		if (i < 0 || view.items[static_cast<size_t>(i)].kind != "vessel" || view.items[static_cast<size_t>(i)].glassware.empty()) {
			return;
		}
		const ItemView &v = view.items[static_cast<size_t>(i)];
		if (const glass::Vessel *made = glass_of(v); made != nullptr && made->is_paper()) {
			return; // (Stage 1858) a sheet of paper does not ring
		}
		const shell::Wall w = shell::wall(v.glassware, v.nominal_ml, each[static_cast<size_t>(i)].wall_fill, v.liquid_kg_m3 > 0.0 ? v.liquid_kg_m3 : 1000.0);
		sound::Strike k;
		k.id = v.id;
		k.pa_s = pa_s;
		k.contact_s = contact_s;
		k.cause = cause; // (Stage 1820) whose energy it is, and of what
		k.by = by;
		if (stops) { // (Stage 980) set down: the vessel's own stop, as a sphere of its size set down at hand_m_s (Stage 1810: one struck where it stands does not stop)
			k.knock_pa = sound::knock_pa(v.nominal_ml * 1e-6, d.hand_m_s, contact_s, &k.knock_s);
		}
		// (Stage 832) each mode by its swing where it is struck over its modal mass (as the reference's); at its brim (a
		// stopper, a burst) every mode; set down, its foot's whole ring its axisymmetric ones, leaning the rest
		const double lean = chem::portable::sin(d.tilt_rad);
		for (size_t m = 0; m < k.weight.size() && m < w.hz.size(); ++m) {
			const double by_mass = w.mass[m] > 0.0 && reference_mass > 0.0 ? reference_mass / w.mass[m] : 1.0;
			// (Stage 894) struck on its wall `at` of the way from its foot to its brim: between their swings
			k.weight[m] = (at < 0.0 ? w.base[m] * (w.n[m] == 0 ? 1.0 : lean) : w.base[m] * (1.0 - at) + w.brim[m] * at) * by_mass;
		}
		out.strikes.push_back(k);
		sounds[static_cast<size_t>(i)] = 1;
	};
	// (Stage 1796; the user, 2026-12-31: "it should be synced to actual drops which fall") each drop that has landed since the last
	// frame, as the picture lands it: one sound each, of its own size and speed. In liquid deep enough to hold its bubble,
	// that bubble; on the glass's floor, or a film over it, a soft blow by its momentum. A frame longer than a second: its
	// last second's
	const int64_t drawn = view.ticks + static_cast<int64_t>(ahead_s() * TICKS_PER_SECOND);
	const bool goes_on = sound_mark >= 0 && view.ticks >= sound_ticks; // (else first heard, or the clock gone back: from now)
	const int64_t heard_to = goes_on ? std::max(sound_mark, drawn - static_cast<int64_t>(TICKS_PER_SECOND)) : drawn;
	for (const ItemView &v : view.items) {
		for (const ItemView::Fall &f : v.drop_falls) {
			// (one that left and landed since the last frame's step, before what that frame drew ahead of it: now)
			const bool at_once = goes_on && f.left >= sound_ticks && f.at <= sound_mark;
			const int in = (at_once || (f.at > heard_to && f.at <= drawn)) && f.into != v.id ? index_of(f.into) : -1;
			if (in < 0 || !(f.ml > 0.0)) {
				continue;
			}
			const ItemView &u = view.items[static_cast<size_t>(in)];
			const double radius_m = chem::portable::cbrt(3.0 * f.ml / (4.0 * PI)) * 1e-2;
			if (u.condensed_ml > 0.0 && u.depth_cm * 1e-2 >= 2.0 * d.drop_bubble * radius_m) {
				const double lab_s = static_cast<double>(std::max<int64_t>(f.at - heard_to, 0)) / TICKS_PER_SECOND;
				out.drops.push_back(sound::Drop{ u.id, radius_m, f.m_s, lab_s * sound_speed() / std::max(clock_speed(), 1e-9) });
				sounds[static_cast<size_t>(in)] = 1;
			} else {
				strike(in, sound::grain_pa_s(f.ml * (v.liquid_kg_m3 > 0.0 ? v.liquid_kg_m3 : 1000.0) * 1e-3, f.m_s), d.contact_soft_s, 0.0, sound::Cause::Landing);
			}
		}
	}
	// (heard with the frame that shows it down, not a frame after; several of one frame as far apart as they landed)
	const auto first = std::min_element(out.drops.begin(), out.drops.end(), [](const sound::Drop &a, const sound::Drop &b) { return a.in_s < b.in_s; });
	const double first_s = first == out.drops.end() ? 0.0 : first->in_s;
	for (sound::Drop &p : out.drops) {
		p.in_s -= first_s;
	}
	sound_mark = goes_on ? std::max(sound_mark, drawn) : drawn;
	sound_ticks = view.ticks;
	std::map<std::string, double> landing_now;
	for (const auto &[who, l] : landings) {
		if (l.by_hand) {
			landing_now[who] = l.since;
		}
	}
	for (const auto &[who, _] : sound_landings) {
		if (landing_now.contains(who)) {
			continue; // (still on its way down; or taken up before it was down, and on its way again: Stage 1893)
		}
		const int i = index_of(who);
		if (i < 0 || view.items[static_cast<size_t>(i)].place == "cabinet" || view.items[static_cast<size_t>(i)].place == "trash") {
			continue;
		}
		const ItemView &v = view.items[static_cast<size_t>(i)];
		if (v.in_hand) {
			continue; // (Stage 1893: taken up again before it was down, it struck nothing)
		}
		const int in = v.stands_in.empty() ? -1 : index_of(v.stands_in);
		bool on_metal = false;
		for (const ItemView &u : view.items) {
			on_metal = on_metal || (u.under >= 0 && static_cast<size_t>(u.under) < count && view.items[static_cast<size_t>(u.under)].id == v.id);
		}
		// (Stage 812) its blow as its momentum: its mass, (Stage 1810) at the hand's speed, over those strike_pa_s was heard by
		// (d.set_down_g from set_down_cm)
		const double whole = lab::set_down_g(v), g = whole > 0.0 ? whole : d.set_down_g;
		const double contact = sound::touch_s(g * 1e-3, d.hand_m_s, in >= 0 ? sound::Ground::glass : on_metal ? sound::Ground::steel : sound::Ground::wood);
		const double blow = sound::grain_pa_s(g, d.hand_m_s);
		strike(i, blow, contact, -1.0, sound::Cause::Motion, v.id, true);
		strike(in, blow, contact, -1.0, sound::Cause::Motion, v.id); // (set into another: both ring, each its own modes, by the blow of the one set in; Stage 1810: that one alone stops, and knocks)
	}
	sound_landings = std::move(landing_now);
	const auto shut_before = sound_shut; // (Stage 959: as it was the frame before)
	const auto gas_before = sound_gas;
	// (Stage 956) a solid's grains landing in a vessel, falling 1 cm over its brim and down its open column as a stream
	// does: into its liquid, their splash; onto its glass, each grain a blow on its floor (a point of it: every mode by its
	// swing at its foot over its modal mass) as its momentum over a set-down's
	const auto grains_into = [&](int j, double g_s, double ml_s, double particles_s) {
		if (j < 0 || static_cast<size_t>(j) >= count || view.items[static_cast<size_t>(j)].kind != "vessel" || !(g_s > 0.0) || !(ml_s > 0.0)) {
			return;
		}
		const ItemView &v = view.items[static_cast<size_t>(j)];
		sound::Source &s = each[static_cast<size_t>(j)];
		const double m_s = std::sqrt(2.0 * GRAVITY_CM_S2 * (1.0 + column_cm[static_cast<size_t>(j)])) * 1e-2;
		if (v.condensed_ml > 0.0 && v.liquid_kg_m3 > 0.0) {
			s.grains_ml_s += ml_s;
			s.grains_m_s = m_s;
			s.grains_kg_m3 = 1000.0 * g_s / ml_s;
			sounds[static_cast<size_t>(j)] = 1;
			return;
		}
		if (!(particles_s > 0.0) || v.glassware.empty()) {
			return;
		}
		const shell::Wall w = shell::wall(v.glassware, v.nominal_ml, s.wall_fill, 1000.0);
		for (size_t m = 0; m < s.grain_weight.size() && m < w.hz.size(); ++m) {
			s.grain_weight[m] = w.base[m] * (w.mass[m] > 0.0 && reference_mass > 0.0 ? reference_mass / w.mass[m] : 1.0);
		}
		s.grains_per_s += particles_s;
		s.grain_pa_s = sound::grain_pa_s(g_s / particles_s, m_s);
		// (Stage 965) each grain's own tick, by its floor's glass (its thickness; a vessel's wall where none is given)
		s.grain_tick_pa_s = sound::tick_pa_s(g_s / particles_s, m_s, v.floor_mm > 0.0 ? v.floor_mm : std::max(v.wall_mm, 1.0));
		sounds[static_cast<size_t>(j)] = 1;
	};
	// a powder poured: its stream's rate (what it began at) of the solids it holds, their grains as they lie in it
	for (size_t i = 0; i < count; ++i) {
		const ItemView &v = view.items[i];
		double m3_s = 0.0;
		for (const ItemView::Aloft &a : v.aloft) {
			m3_s += a.open && a.solid && !a.drop ? a.cm_s : 0.0;
		}
		double g = 0.0, ml = 0.0, n = 0.0;
		for (const SubstanceView &c : v.contents) {
			if (c.phase == 's' && !c.wall && c.g > 0.0) {
				g += c.g;
				ml += c.ml;
				n += static_cast<double>(c.particles);
			}
		}
		if (m3_s > 0.0 && ml > 0.0) {
			const double ml_s = m3_s * 1e6;
			grains_into(v.lands_into, g * ml_s / ml, ml_s, n * ml_s / ml);
		}
	}
	// a heap tipped out (Stage 720, the screen's): while it lands, from its fall's end over its leaving's time
	for (size_t i = 0; i < count; ++i) {
		const auto f = flowing.find(view.items[i].id);
		if (f == flowing.end()) {
			continue;
		}
		for (const Flowing::Heaped &h : f->second.heaped) {
			if (h.gained) {
				continue;
			}
			int into = -1;
			for (size_t j = 0; j < count && into < 0; ++j) {
				const auto o = j != i ? flowing.find(view.items[j].id) : flowing.end();
				if (o != flowing.end() && std::any_of(o->second.heaped.begin(), o->second.heaped.end(), [&](const Flowing::Heaped &k) { return k.gained && k.since == h.since; })) {
					into = static_cast<int>(j);
				}
			}
			if (into < 0) {
				continue;
			}
			double g = 0.0, ml = 0.0, n = 0.0;
			for (const SubstanceView &c : h.of) {
				if (c.phase == 's' && c.g < 0.0) {
					g -= c.g;
					ml -= c.ml;
					n -= static_cast<double>(c.particles);
				}
			}
			const double falls_s = std::sqrt(2.0 * (1.0 + column_cm[static_cast<size_t>(into)]) / GRAVITY_CM_S2);
			const double leaves_s = std::max(TIP_S - falls_s, 0.5 * TIP_S), t = eased_s(h.at) - falls_s;
			if (t >= 0.0 && t < leaves_s && g > 0.0) {
				grains_into(into, g / leaves_s, ml / leaves_s, n / leaves_s);
			}
		}
	}
	for (size_t i = 0; i < count; ++i) {
		const ItemView &v = view.items[i];
		if (v.kind != "vessel") {
			continue;
		}
		const auto was = sound_shut.find(v.id);
		if (was != sound_shut.end() && !was->second && v.shut) {
			// (Stage 1820) a screwed cap's blow is its own momentum's, as any small thing's: no stopper's driven home
			strike(static_cast<int>(i), v.screwed ? sound::grain_pa_s(d.cap_g, d.pull_m_s) : d.strike_pa_s, d.contact_soft_s, 1.0, sound::Cause::Push);
		}
		sound_shut[v.id] = v.shut;
		sound_gas[v.id] = { v.pressure_kpa, v.gas_ml }; // (Stage 959)
	}
	if (sound_events != static_cast<size_t>(-1)) {
		for (size_t e = std::min(sound_events, view.events.size()); e < view.events.size(); ++e) {
			for (size_t i = 0; i < count; ++i) {
				if (view.events[e].rfind("the " + view.items[i].id + " burst", 0) == 0) {
					strike(static_cast<int>(i), d.burst_pa_s, d.contact_glass_s, 1.0, sound::Cause::Break);
				}
				if (view.events[e].rfind("the " + view.items[i].id + " cracked", 0) == 0) {
					sound_cracks[view.items[i].id] = { -1.0, 0 }; // (Stage 894) heard below, where it cracked
				}
				// (Stage 959) a stopper popped: its vessel the one that was shut and is open now; its gas as it was the frame
				// before, let out over the time the stopper takes to clear its grip
				if (view.items[i].kind == "stopper" && view.events[e].rfind("the " + view.items[i].id + " popped", 0) == 0) {
					for (size_t k = 0; k < count; ++k) {
						const ItemView &v = view.items[k];
						const auto was = shut_before.find(v.id);
						const auto gas = gas_before.find(v.id);
						const glass::Vessel *g = v.glassware.empty() ? nullptr : glass::find(v.glassware, v.nominal_ml);
						if (v.kind != "vessel" || v.shut || was == shut_before.end() || !was->second || gas == gas_before.end() || g == nullptr) {
							continue;
						}
						// the room's pressure: an open vessel's own (the popped one's, in the frame it opens, not yet)
						double room_pa = 101325.0;
						for (const ItemView &o : view.items) {
							if (o.kind == "vessel" && !o.sealed && o.id != v.id) {
								room_pa = o.pressure_kpa * 1e3;
								break;
							}
						}
						const double m3 = sound::released_m3(gas->second.second * 1e-6, gas->second.first * 1e3, room_pa);
						const double seconds = sound::stopper_out_s(std::max(view.items[i].wall_g, 0.0) * 1e-3, gas->second.first * 1e3 - room_pa, g->mouth() * 1e-2);
						if (m3 > 0.0 && seconds > 0.0) {
							out.releases.push_back(sound::Release{ v.id, sound::release_pa(m3, seconds), seconds });
							sounds[k] = 1;
						}
					}
				}
			}
		}
	}
	sound_events = view.events.size();
	// (Stage 1011) a stopper pulled out by hand: a vessel shut the frame before (not by a cap), open now, not popped: as
	// the stopper slid out sealed, the gas under it grew by its neck's share (adiabatic: dP = gamma p dV / V); clearing
	// its rim, the air rushes in through the gap the hand opens (and what was over the room's pressure goes out)
	for (size_t k = 0; k < count; ++k) {
		const ItemView &v = view.items[k];
		const auto was = shut_before.find(v.id);
		const auto gas = gas_before.find(v.id);
		const auto capped = sound_screwed.find(v.id);
		const glass::Vessel *g = v.glassware.empty() ? nullptr : glass::find(v.glassware, v.nominal_ml);
		const bool popped = std::any_of(out.releases.begin(), out.releases.end(), [&](const sound::Release &r) { return r.id == v.id; });
		if (v.kind != "vessel" || v.shut || popped || was == shut_before.end() || !was->second || gas == gas_before.end() || g == nullptr ||
				(capped != sound_screwed.end() && capped->second) || !(gas->second.second > 0.0)) {
			continue;
		}
		const double r = 0.5 * g->mouth() * 1e-2, p = gas->second.first * 1e3, v_m3 = gas->second.second * 1e-6;
		const double swept = PI * r * r * d.stopper_grip_m;
		double room_pa = 101325.0;
		for (const ItemView &o : view.items) {
			if (o.kind == "vessel" && !o.sealed && o.id != v.id) {
				room_pa = o.pressure_kpa * 1e3;
				break;
			}
		}
		// slid out sealed, its gas over v + swept at p (v / (v + swept))^gamma; cleared, back to the room's pressure: what
		// passes its mouth the change in its gas's volume as it does (in, where it was under the room's)
		const double after = v_m3 + swept, under = p * chem::portable::pow(v_m3 / after, d.gamma);
		const double m3 = std::abs(after * (chem::portable::pow(under / room_pa, 1.0 / d.gamma) - 1.0)), dp = std::abs(room_pa - under);
		const double seconds = sound::pulled_s(m3, dp, r);
		if (m3 > 0.0 && seconds > 0.0) {
			out.releases.push_back(sound::Release{ v.id, sound::release_pa(m3, seconds), seconds });
			sounds[k] = 1;
		}
	}
	for (size_t i = 0; i < count; ++i) {
		sound_screwed[view.items[i].id] = view.items[i].screwed;
	}
	// (Stage 894) glass cracking: as it cracks, a click and its wall's modes struck where it cracked; as its
	// crack grows, its ticks
	for (size_t i = 0; i < count; ++i) {
		const ItemView &v = view.items[i];
		if (v.kind != "vessel" || !v.cracked || v.glassware.empty()) {
			continue;
		}
		const glass::Vessel *g = glass::find(v.glassware, v.nominal_ml);
		if (g == nullptr || !(g->height > 0.0)) {
			continue;
		}
		const double at = std::clamp(v.crack_cm / g->height, 0.0, 1.0);
		// (Stage 1820) its blow as the momentum the strain it lets go gives the glass it runs through (a square of its
		// length): half m v^2 of it all it lets go. (It was a burst's by its length, some thirty times what the crack had)
		const double kg = shock::crack().length * shock::crack().length * std::max(v.wall_mm, 1.0) * 1e-3 * d.glass_kg_m3;
		const double pa_s = sound::grain_pa_s(kg * 1e3, std::sqrt(2.0 * crack_j(v) / kg));
		const auto heard = sound_cracks.find(v.id);
		if (heard == sound_cracks.end()) {
			continue;
		}
		auto &[cracked_at, ticked] = heard->second;
		if (cracked_at < 0.0) { // (its crack's event this frame)
			strike(static_cast<int>(i), pa_s, d.contact_glass_s, at, sound::Cause::Break);
			out.pops.push_back(sound::Pop{ v.id, d.crack_click_pa, d.crack_click_s, sound::Cause::Break });
			cracked_at = clock;
		}
		// its ticks spread over its growth on the screen's clock (as its picture's crack grows, however fast the lab runs),
		// the first a tick's spacing after its crack
		const double grown = shock::crack().grows_s > 0.0 ? (clock - cracked_at) / shock::crack().grows_s : 1.0;
		const int ticks = std::min(static_cast<int>(std::floor(std::clamp(grown, 0.0, 1.0) * d.crack_ticks + 1e-9)), d.crack_ticks);
		for (; ticked < ticks; ++ticked) {
			strike(static_cast<int>(i), pa_s * d.crack_tick, d.contact_glass_s, at, sound::Cause::Break);
			out.pops.push_back(sound::Pop{ v.id, d.crack_click_pa * d.crack_tick, d.crack_click_s, sound::Cause::Break });
		}
	}
	if (mixer.auditing()) {
		sound_spent(out, shut_before, gas_before);
	}
	// (Stage 1182; the user, 2026-12-24: "Slowdown or speedup don't affect sound, but they should") its events as often as
	// the clock makes them: at 10x ten times as many bubbles, in slow motion fewer, each at its own pitch; past
	// events_speed_most as at it (the user's choice, q1104: B, with A's slow motion; Stage 1189)
	const double events_x = std::min(clock_speed(), sound::data().events_speed_most);
	for (size_t i = 0; i < count; ++i) {
		if (sounds[i] != 0) {
			each[i].events_x = events_x;
			out.sources.push_back(std::move(each[i]));
		}
	}
	return out;
}

void Ui::sound(float *lr, int frames, int rate) {
	Impl &m = *impl_;
	if (lr == nullptr || frames <= 0 || rate <= 0) {
		return;
	}
	m.mixer.set_scene(m.sound_scene());
	m.mixer.set_ears(m.sound_ears());
	m.mixer.set_volume(m.pref_volume, m.pref_mute);
	m.mixer.set_speed(m.sound_speed()); // (Stage 1359) heard at the clock's speed, (Stage 1673) the player's: not the hand's pace of a pour
	m.mixer.render(lr, frames, rate);
}

double Ui::volume() const {
	return impl_->pref_volume;
}

void Ui::audit_sound() {
	impl_->mixer.audit();
}

void Ui::sound_false_set_down(const std::string &id) {
	impl_->sound_landings[id] = -1.0; // (a way down the picture does not have: over by the next frame, and heard)
}

std::vector<sound::Share> Ui::sound_account() const {
	return impl_->mixer.account();
}

uint64_t Ui::drops_heard() const {
	return impl_->mixer.drops_made();
}

bool Ui::muted() const {
	return impl_->pref_mute;
}

} // namespace lab
