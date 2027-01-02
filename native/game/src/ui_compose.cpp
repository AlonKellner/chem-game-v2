// compose (the room as bodies) (Stage 121: ui.cpp split by area, docs/TDD_121_UI_SPLIT.md; GAME_SPEC §13)
#include "lab/drops.hpp"
#include "chem/math.hpp"
#include "lab/rivulet.hpp"
#include "lab/shimmer.hpp"
#include "lab/tables.hpp"
#include "lab/optics_print.hpp"
#include "lab/shock.hpp"
#include "lab/coat.hpp"
#include "lab/colour.hpp"
#include "ui_kinds.hpp"
#include <cstdlib>
#include <algorithm>
#include <deque>
#include <numeric>
#include <cstring>
#include <mutex>
#include <set>

namespace lab {

namespace {

// (Stage 591, GAME_SPEC §6 "The wall") a vessel's wall as its view says it stands: its floor, its wet wall and its dry
// wall at its split (none: its shape's rings)
std::vector<walls::Ring> wall_rings(const ItemView &v, const glass::Vessel &g) {
	return v.wall_split_cm > 0.0 ? walls::rings_at(g, v.wall_split_cm) : walls::rings_of(g);
}
// (Stage 591) what lies on it drawn where it lies: its floor's on its floor, its walls' at their knots (walls::knots_of)
bool by_knots(const ItemView &v) {
	return std::any_of(v.deposits.begin(), v.deposits.end(), [](const ItemView::Deposit &d) { return !d.knots.empty(); }) || !v.soot_knots_mg.empty();
}
std::vector<walls::Ring> drawn_rings(const ItemView &v, const glass::Vessel &g) {
	return by_knots(v) ? walls::knots_of(g) : wall_rings(v, g);
}
void coats_of(const ItemView::Deposit &d, std::vector<print::Coat> &coats) {
	if (d.knots.empty() || !(d.mol > 0.0)) {
		coats.push_back(print::Coat{ d.ring, d.cm3, d.outside, d.liquid, d.cos_theta });
		return;
	}
	for (size_t j = 0; j < d.knots.size(); ++j) {
		if (d.knots[j] > 0.0) {
			coats.push_back(print::Coat{ j + 1, d.cm3 * d.knots[j] / d.mol, d.outside, d.liquid, d.cos_theta });
		}
	}
}
// (Stage 425) a name kept for the process: a body's surface outlives the view that named it
const char *interned(const std::string &name) {
	static std::mutex lock;
	static std::set<std::string> names;
	const std::lock_guard<std::mutex> hold(lock);
	return names.insert(name).first->c_str();
}
} // namespace

auto Ui::Impl::room_continued(OpticsRoom &room, const OpticsRoom &whole, OpticsRoom screen) const -> void {
	// (Stage 294, the user: in any zoom a bent ray comes to the same background, as bright; what lies past the view's part
	// of the screen is no darker for being off it) the view's part of the screen, and the wall's table's own (past it, the
	// endless plane: a shape there is never read)
	const float s = pass_scale;
	const float vx0 = s * VIEWED.x, vy0 = s * VIEWED.y, vx1 = s * (VIEWED.x + VIEWED.w), vy1 = s * (VIEWED.y + VIEWED.h);
	const float tx1 = static_cast<float>(optics_layout::WALL_COLUMNS), ty1 = static_cast<float>(optics_layout::WALL_ROWS);
	const auto put = [](std::vector<OpticsShape> &out, const OpticsShape &like, float x0, float y0, float x1, float y1) {
		if (x1 > x0 && y1 > y0) {
			OpticsShape sh = like;
			sh.x = x0;
			sh.y = y0;
			sh.w = x1 - x0;
			sh.h = y1 - y0;
			out.push_back(sh);
		}
	};
	// within the view: what the screen paints there (the bench at the view, the panels' paint left out)
	std::vector<OpticsShape> within;
	for (const OpticsShape &sh : room.shapes) {
		put(within, sh, std::max(sh.x, vx0), std::max(sh.y, vy0), std::min(sh.x + sh.w, vx1), std::min(sh.y + sh.h, vy1));
	}
	// past it: the whole room's at 1x, laid out by the view (each edge on the pixel the view puts it on, as the screen's
	// own drawing places a shape: whole pixels by their centres), the part of it past the view's part of the screen
	const auto past = [&](const std::vector<OpticsShape> &shapes, std::vector<OpticsShape> &out) {
		for (const OpticsShape &sh : shapes) {
			const float x0 = std::ceil(s * sx(sh.x) - 0.5f), x1 = std::ceil(s * sx(sh.x + sh.w) - 0.5f);
			const float y0 = std::ceil(s * sy(sh.y) - 0.5f), y1 = std::ceil(s * sy(sh.y + sh.h) - 0.5f);
			const float l = std::max(x0, 0.0f), t = std::max(y0, 0.0f), r = std::min(x1, tx1), b = std::min(y1, ty1);
			put(out, sh, l, t, r, std::min(b, vy0)); // over the view
			put(out, sh, l, std::max(t, vy1), r, b); // under it
			put(out, sh, l, std::max(t, vy0), std::min(r, vx0), std::min(b, vy1)); // left of it
			put(out, sh, std::max(l, vx1), std::max(t, vy0), r, std::min(b, vy1)); // right of it
		}
	};
	past(whole.shapes, within);
	room.shapes = std::move(within);
	std::vector<OpticsShape> glass;
	past(whole.glass_shapes, glass);
	room.glass_shapes = std::move(glass);
	room.screen = std::make_shared<const OpticsRoom>(std::move(screen));
}

// (Stage 265, GAME_SPEC §12.3 Drawn at the frame's time) each vessel's liquid as its steps change it: the change over the
// (Stage 764) a share of the way, eased in and out (smoothstep), as Stage 666's layers come
static double smooth_share(double u) {
	u = std::clamp(u, 0.0, 1.0);
	return u * u * (3.0 - 2.0 * u);
}
static bool of_liquid(const SubstanceView &c) { return !c.wall && (c.phase == 'l' || c.phase == 'a'); }
// (Stage 764) a liquid's species a share of the way from one to another, each by its amount (what one lacks: none of it)
static std::vector<SubstanceView> mixed(const std::vector<SubstanceView> &from, const std::vector<SubstanceView> &to, double s) {
	std::vector<SubstanceView> out = to;
	for (SubstanceView &c : out) {
		if (!of_liquid(c)) {
			continue;
		}
		const auto was = std::find_if(from.begin(), from.end(), [&](const SubstanceView &x) { return x.species == c.species && x.phase == c.phase; });
		const double mol = was != from.end() ? was->mol : 0.0, g = was != from.end() ? was->g : 0.0, ml = was != from.end() ? was->ml : 0.0;
		c.mol = mol + (c.mol - mol) * s;
		c.g = g + (c.g - g) * s;
		c.ml = ml + (c.ml - ml) * s;
	}
	for (const SubstanceView &c : from) {
		if (of_liquid(c) && std::none_of(to.begin(), to.end(), [&](const SubstanceView &x) { return x.species == c.species && x.phase == c.phase; })) {
			SubstanceView gone = c;
			gone.mol *= 1.0 - s;
			gone.g *= 1.0 - s;
			gone.ml *= 1.0 - s;
			out.push_back(gone);
		}
	}
	return out;
}
// (Stage 1738) and what its liquids and solutes take beyond their own volumes (under nought: ethanol and water mixed), the
// same share of the way: left whole over a liquid just begun, its volume came to nothing and its index to no number
template <typename Of>
static std::array<double, 2> mixing_of(const Of &v) { return { v.solutes_mixing_ml, v.liquids_mixing_ml }; }
static std::array<double, 2> mixed(const std::array<double, 2> &from, const std::array<double, 2> &to, double s) {
	return { from[0] + (to[0] - from[0]) * s, from[1] + (to[1] - from[1]) * s };
}
template <typename Of>
static void mix_from(Of &v, const std::array<double, 2> &from, double s) {
	const std::array<double, 2> m = mixed(from, mixing_of(v), s);
	v.solutes_mixing_ml = m[0];
	v.liquids_mixing_ml = m[1];
}

// (Stage 1906, SM1) what is left of a gap (a share of the whole) `s` seconds after it opened: its cube root goes at one pace, the
// whole in `over_s`. A pile's height goes as that root, so the last of it is not gone in a frame; and what is left from any
// moment on is the same law's, so a gap opened again at each of the lab's steps closes as one
static double gap_left(double gap, double s, double over_s) {
	const double root = std::max(chem::portable::cbrt(std::fabs(gap)) - std::max(s, 0.0) / over_s, 0.0);
	return std::copysign(root * root * root, gap);
}

// (Stage 1906) what lies, `k` times as much of it
static void scaled(std::vector<ItemView::Stratum> &strata, double k) {
	for (ItemView::Stratum &st : strata) {
		st.cm3 *= k;
		for (auto &[species, cm3] : st.solids) {
			cm3 *= k;
		}
		for (double &grains : st.grains) {
			grains *= k;
		}
	}
}

// (Stage 1710) what is up in a vessel's liquid and what lies, `since_s` of the screen's clock on the way from what they were in
// `from` (Stage 1906: by gap_left): of its solids now, the share between the two held up, as the one that holds more has it (its sizes, its flocs,
// where it is by height); the rest lies as in the one that holds less, what is still up of that off its top. None where
// solids float (their slabs are the lab's)
static void hold_up(ItemView &at, const ItemView &from, double since_s, double over_s) {
	if (!(at.liquid_ml > 0.0)) {
		return;
	}
	if (!(at.solid_ml > 0.0) || !(from.solid_ml > 0.0) || at.off_ml > 0.0 || from.off_ml > 0.0) {
		return;
	}
	const auto up_of = [](const ItemView &v) { return v.liquid_ml > 0.0 ? std::clamp(v.suspended, 0.0, 1.0) : 0.0; };
	if (!(from.liquid_ml > 0.0) || up_of(from) == up_of(at)) {
		return;
	}
	const double was = up_of(from), is = std::clamp(at.suspended, 0.0, 1.0);
	const double up = is + gap_left(was - is, since_s, over_s) * std::min(at.liquid_ml / from.liquid_ml, 1.0); // (what is up goes with the liquid it is in: never crowded into its last)
	const ItemView now = at;
	const ItemView &more = was > is ? from : now, &less = was > is ? now : from;
	const double most = std::max(was, is), least = std::min(was, is);
	at.strata = less.strata;
	double off = (up - least) * less.solid_ml; // (still up, or up already: off the top of what lies)
	for (size_t k = at.strata.size(); k-- > 0;) {
		ItemView::Stratum &s = at.strata[k];
		const double gone = std::clamp(off, 0.0, std::max(s.cm3, 0.0));
		off -= gone;
		const double stays = s.cm3 > 0.0 ? (s.cm3 - gone) / s.cm3 * at.solid_ml / less.solid_ml : 0.0;
		s.cm3 *= stays;
		for (auto &[species, cm3] : s.solids) {
			cm3 *= stays;
		}
		for (double &n : s.grains) {
			n *= stays;
		}
	}
	std::erase_if(at.strata, [](const ItemView::Stratum &s) { return !(s.cm3 > 0.0); });
	const double k = up * at.solid_ml / (most * more.solid_ml); // (of what the one that holds more holds)
	at.held_sizes = more.held_sizes;
	for (ItemView::Held &h : at.held_sizes) {
		h.cm3 *= k;
		h.grains *= k;
	}
	at.held_by_height = more.held_by_height;
	at.rise_by_height = more.rise_by_height;
	at.rise_held = more.rise_held;
	at.grain_um = more.grain_um;
	at.floc_um = more.floc_um;
	at.floc_mm_s = more.floc_mm_s;
	at.fine_share = more.fine_share;
	at.flocs_shade = more.flocs_shade;
	at.flocs_per_ml = more.flocs_per_ml * k * more.liquid_ml / at.liquid_ml;
	at.suspended = up;
}

// (Stage 764) whether what a liquid is changed at once, so that it is seen: its colour through TINT_PATH_CM of it, by
// each of its species' own molar absorptivity (the scene's, `Media::spectrum`), at some wavelength by TINT_SEEN of the
// light or more (a trace species' tenth, or a colourless one's all, is no colour). (Stage 1906: the most of the light, at any wavelength)
static double tinted_by(const chem::SpeciesTable &table, const ItemView &was, const ItemView &now) {
	if (!(was.liquid_ml > 0.0) || !(now.liquid_ml > 0.0)) {
		return 0.0;
	}
	const chem::optics::Media &media = table.media();
	std::vector<double> before, after;
	const auto absorb = [&](const ItemView &v, std::vector<double> &a) {
		for (const SubstanceView &c : v.contents) {
			if (!of_liquid(c) || !(c.mol > 0.0)) {
				continue;
			}
			const chem::SpeciesId id = table.find(c.species);
			if (id.index < 0 || media.kind(id) != chem::optics::Kind::Absorb) {
				continue;
			}
			const auto &e = media.spectrum(id);
			a.resize(std::max(a.size(), e.size()), 0.0);
			const double molar = c.mol / (v.liquid_ml / 1000.0);
			for (size_t k = 0; k < e.size(); ++k) {
				a[k] += e[k] * molar * Ui::Impl::TINT_PATH_CM;
			}
		}
	};
	absorb(was, before);
	absorb(now, after);
	before.resize(std::max(before.size(), after.size()), 0.0);
	after.resize(before.size(), 0.0);
	double most = 0.0;
	for (size_t k = 0; k < before.size(); ++k) {
		most = std::max(most, std::fabs(chem::portable::pow(10.0, -before[k]) - chem::portable::pow(10.0, -after[k])));
	}
	return most;
}

// last step and the one before, a lab second's
auto Ui::Impl::eased_u(const Flowing::Eased &e) const -> double {
	const double ran = view.ticks > e.ticks && e.speed > 0.0 ? seconds_of_ticks(view.ticks - e.ticks) / e.speed : 0.0;
	return std::clamp((ran + paused_s - e.paused) / ARRIVE_S, 0.0, 1.0);
}
static bool runs_across(const ItemView &v); // (Stage 758)

auto Ui::Impl::heap_yet(const Flowing::Heaped &h) const -> double {
	const double u = std::clamp(eased_s(h.at) / TIP_S, 0.0, 1.0), gone_by = 1.0 - u * u * (3.0 - 2.0 * u);
	// (a pile from or to nothing stands as high as its volume's cube root: its volume eased as the cube, its height falls or
	// rises as eased, the last of it not gone in a frame)
	return !h.bare ? gone_by : h.gained ? 1.0 - (1.0 - gone_by) * (1.0 - gone_by) * (1.0 - gone_by) : gone_by * gone_by * gone_by;
}

auto Ui::Impl::eased_s(const Flowing::Eased &e) const -> double {
	const double ran = view.ticks > e.ticks && e.speed > 0.0 ? seconds_of_ticks(view.ticks - e.ticks) / e.speed : 0.0;
	return std::max(ran + paused_s - e.paused, 0.0);
}

// (Stage 1752) none of its solids lying nor floating: all of them held up in it
static bool taken_up(const ItemView &v) {
	return v.slabs.empty() && v.strata.empty() && !v.block && v.solid_ml > 0.0 && v.suspended > 0.0;
}

// (Stage 1752) what floats in it, a share of the way from the span it was drawn at to the lab's
auto Ui::Impl::spans(ItemView &at, const Flowing::Span &drawn_at) const -> void {
	const double left = 1.0 - smooth_share(eased_u(drawn_at.at));
	if (at.slabs.empty() && left > 0.0 && taken_up(at)) { // (all of it held up now: what is left of it goes, at its surface)
		at.slabs.push_back(drawn_at.was);
		at.slabs[0].from_ml = at.slabs[0].to_ml = at.condensed_ml;
	}
	if (at.slabs.size() != 1 || !(left > 0.0)) {
		return;
	}
	const auto on_the_way = [left](double &is, double was) { is += (was - is) * left; };
	on_the_way(at.slabs[0].from_ml, drawn_at.was.from_ml);
	on_the_way(at.slabs[0].to_ml, drawn_at.was.to_ml);
	on_the_way(at.over_ml, drawn_at.over_ml);
	on_the_way(at.suspended, drawn_at.suspended);
	on_the_way(at.rise_held, drawn_at.rise_held);
}

// (Stage 1710) whether what a vessel held up may still be drawn on its way (over nought): by the screen's clock, as an arrival is
auto Ui::Impl::held_left(const Flowing &f) const -> double {
	return std::max(1.0 - (clock - f.held.since) / ARRIVE_S, 0.0);
}

// (Stage 1906) a smoothstep's; or, following the lab's steps, what is left of it goes by the same share in each moment (to an
// e^-6 in ARRIVE_S), whenever it was begun again
auto Ui::Impl::tint_share(const Flowing::Tint &t) const -> double {
	const double u = eased_u(t.at);
	return u >= 1.0 ? 1.0 : t.follows ? 1.0 - chem::portable::exp(-6.0 * u) : smooth_share(u);
}

// (Stage 1906) (none kept: mixed through, every sample its mean)
auto Ui::Impl::by_height(const Flowing &f, std::vector<float> &is) const -> void {
	const double u = (clock - f.profile.since) / ARRIVE_S;
	if (f.profile.from.empty() || !(u < 1.0)) {
		return;
	}
	is.resize(f.profile.from.size(), 1.0f);
	const float left = static_cast<float>(chem::portable::exp(-6.0 * std::max(u, 0.0)));
	for (size_t k = 0; k < is.size(); ++k) {
		is[k] += (f.profile.from[k] - is[k]) * left;
	}
}

// (Stage 1933)
auto Ui::Impl::bubbling_of(const ItemView &v) -> Flowing::Bubbling {
	return { -1.0e9, false, v.bubble_extinction, v.bubble_number, v.bubbles_end_cm, v.bubble_exponent, v.gas_extinction, v.gas_number, v.bubble_radius_cm, v.bubble_rise_cm_s,
		v.gas_radius_cm, v.gas_rise_cm_s };
}

// (Stage 1933) bubbles that begin come where the lab has them, thicker and thicker; those that end thin out where they were
auto Ui::Impl::bubbling_now(const Flowing &f, const ItemView &v) const -> Flowing::Bubbling {
	Flowing::Bubbling at = bubbling_of(v);
	const Flowing::Bubbling &began = f.bubbling;
	const double u = (clock - began.since) / ARRIVE_S;
	if (!began.on || !(u < 1.0)) {
		return at;
	}
	const double left = chem::portable::exp(-6.0 * std::max(u, 0.0));
	const auto goes = [left](double &is, double was) { is += (was - is) * left; };
	if (at.steam <= 0.0) {
		at.end_cm = std::min(began.end_cm, v.depth_cm);
		at.exponent = began.exponent;
		at.radius_cm = began.radius_cm;
		at.rise_cm_s = began.rise_cm_s;
	} else if (began.steam > 0.0) {
		goes(at.end_cm, began.end_cm);
		goes(at.exponent, began.exponent);
	}
	if (at.gas <= 0.0) {
		at.gas_radius_cm = began.gas_radius_cm;
		at.gas_rise_cm_s = began.gas_rise_cm_s;
	}
	goes(at.steam, began.steam);
	goes(at.steam_number, began.steam_number);
	goes(at.gas, began.gas);
	goes(at.gas_number, began.gas_number);
	at.since = began.since;
	at.on = true;
	return at;
}

// (Stage 1906)
auto Ui::Impl::sink_left(const Flowing &f) const -> double {
	// (a small heap closes in a part of the time: the pace is a large one's, a millilitre's)
	return gap_left(std::max(f.sink.from - f.sink.to, 0.0), clock - f.sink.since, ARRIVE_S);
}

// (Stage 1906)
auto Ui::Impl::spin_left(const Flowing &f) const -> double {
	return gap_left(f.spin.from - f.spin.to, clock - f.spin.since, ARRIVE_S);
}

// (Stage 1911) each tube's columns of liquid met with the lab's: one for one where they are as many, else by what they share
// of the tube; a new one opens from its middle, or the tube's end it stands at, and one gone closes there
auto Ui::Impl::note_tubes() -> void {
	for (const TubingView &t : view.tubings) {
		Flowing &f = flowing[t.id];
		const bool known = f.tube_cm == t.length_cm && view.ticks >= f.ticks && frames_made > 0;
		f.tube_cm = t.length_cm;
		f.ticks = view.ticks;
		std::vector<Flowing::Column> were;
		were.swap(f.columns);
		double low = 0.0;
		for (const TubingView::Slug &s : t.slugs) {
			if (s.liquid && s.to_cm > low) {
				f.columns.push_back({ s, low, s.to_cm, false, {} });
			}
			low = s.to_cm;
		}
		if (!known) {
			continue;
		}
		const auto shuts_at = [&](const Flowing::Column &c) { return !(c.from > 1e-6) ? 0.0 : !(c.to < t.length_cm - 1e-6) ? t.length_cm : 0.5 * (c.from + c.to); };
		const size_t now_n = f.columns.size(), were_n = static_cast<size_t>(std::count_if(were.begin(), were.end(), [](const auto &c) { return !c.gone; }));
		std::vector<bool> met(were.size(), false);
		size_t next = 0;
		for (size_t k = 0; k < now_n; ++k) {
			Flowing::Column &c = f.columns[k];
			size_t of = next;
			while (of < were.size() && (were[of].gone || (now_n != were_n && !(std::min(were[of].to, c.to) > std::max(were[of].from, c.from))))) {
				++of;
			}
			if (of < were.size()) {
				met[of] = true;
				next = of + 1;
				c.ways = std::move(were[of].ways);
				if (were[of].from != c.from || were[of].to != c.to) {
					c.ways.push_back({ clock, were[of].from - c.from, were[of].to - c.to });
				}
			} else {
				c.ways.push_back({ clock, shuts_at(c) - c.from, shuts_at(c) - c.to });
			}
		}
		for (size_t k = 0; k < were.size(); ++k) {
			if (met[k]) {
				continue;
			}
			Flowing::Column c = std::move(were[k]);
			if (!c.gone) {
				const double at = shuts_at(c);
				c.ways.push_back({ clock, c.from - at, c.to - at });
				c.from = c.to = at;
				c.gone = true;
			}
			f.columns.push_back(std::move(c));
		}
		for (Flowing::Column &c : f.columns) {
			std::erase_if(c.ways, [&](const auto &w) { return clock - w.since >= ARRIVE_S; });
		}
		std::erase_if(f.columns, [](const auto &c) { return c.gone && c.ways.empty(); });
	}
}

// (Stage 1911) what lies in a tube as it is drawn now: the lab's, where no change of it is still going
auto Ui::Impl::tube_drawn(const TubingView &t) const -> std::vector<TubingView::Slug> {
	const auto f = flowing.find(t.id);
	if (f == flowing.end() || f->second.tube_cm != t.length_cm || std::all_of(f->second.columns.begin(), f->second.columns.end(), [](const auto &c) { return c.ways.empty(); })) {
		return t.slugs;
	}
	std::vector<TubingView::Slug> out;
	struct Stands { double from, to; const TubingView::Slug *holds; };
	std::vector<Stands> all;
	for (const Flowing::Column &c : f->second.columns) {
		Stands s{ c.from, c.to, &c.holds };
		for (const auto &w : c.ways) {
			const double left = 1.0 - smooth_share(std::clamp((clock - w.since) / ARRIVE_S, 0.0, 1.0));
			s.from += left * w.from;
			s.to += left * w.to;
		}
		all.push_back(s);
	}
	std::stable_sort(all.begin(), all.end(), [](const Stands &a, const Stands &b) { return a.from < b.from; });
	double low = 0.0;
	for (const Stands &s : all) {
		const double foot = std::clamp(s.from, low, t.length_cm), head = std::clamp(s.to, foot, t.length_cm);
		if (!(head > foot)) {
			continue;
		}
		if (foot > low) {
			TubingView::Slug gas;
			gas.to_cm = foot;
			out.push_back(gas);
		}
		out.push_back(*s.holds);
		out.back().to_cm = low = head;
	}
	if (low < t.length_cm || out.empty()) {
		TubingView::Slug gas;
		gas.to_cm = t.length_cm;
		out.push_back(gas);
	}
	return out;
}

// (Stage 1892) evenly, so that one moved again at each of the lab's steps is never slowed to a stand between them
double Ui::Impl::plunger_shown(const ItemView &v) const {
	const auto f = flowing.find(v.id);
	if (f == flowing.end() || !f->second.plunger) {
		return v.plunger_ml;
	}
	const Flowing::Plunger &p = *f->second.plunger;
	return p.from_ml + (p.to_ml - p.from_ml) * std::clamp((clock - p.since) / PLUNGER_S, 0.0, 1.0);
}

// (Stage 1857) where the liquid in its stem is: from its tip up to the first, and from the second up to the stem's top
auto Ui::Impl::stem_at(const Flowing::Stem &s) const -> std::array<double, 2> {
	const double u = smooth_share(std::clamp(eased_s(s.at) / (s.fills ? STEM_FILLS_S : STEM_EMPTIES_S), 0.0, 1.0));
	return s.fills ? std::array<double, 2>{ s.from, 1.0 - (1.0 - s.from) * u } : std::array<double, 2>{ s.from + (s.to - s.from) * u, 1.0 };
}

// (Stage 1857, GAME_SPEC §12.3 The air between; the user, 2026-12-27: "an empty tube below them, and then the drops start from
// thin air") An outlet whose liquid stands over a stem (a filter funnel's paper, a separating funnel's tap): what it lets go
// is seen down the stem to the tip. Its flow's law has the stem's column hang full under it (§13, A filter funnel), so full it
// is drawn while it lets liquid go; stopped, it falls out to the plug a bore so wide holds up (Jurin's height), while a drop
// hangs there, or to nothing
auto Ui::Impl::note_stem(const ItemView &v, Flowing &f, bool seen_before) -> void {
	const double tall = stem_cm(glass_of(v));
	if (!(tall > 0.0)) {
		return;
	}
	Flowing::Stem &s = f.stem;
	const bool runs = v.drains_ml_s > 0.0 || v.drips_ml_s > 0.0;
	if (runs && v.leaving.liquid_ml > 0.0) {
		s.of = v.leaving;
	} else if (runs && v.liquid_ml > 0.0) { // (a vessel of one liquid names no layer that leaves: all of its liquid, none of its solids)
		s.of = LayerView{};
		s.of.liquid_ml = v.liquid_ml;
		std::copy_if(v.contents.begin(), v.contents.end(), std::back_inserter(s.of.contents), [](const SubstanceView &c) { return !c.wall && (c.phase == 'l' || c.phase == 'a'); });
	}
	const double plug = v.hangs_ml > 0.0 ? std::min(4.0 * v.capillary_cm * v.capillary_cm * std::max(v.wall_cos, 0.0) / (glass_of(v)->tip_bore * tall), 1.0) : 0.0;
	if (!seen_before) { // (a screen opened, a lab loaded: as it is)
		s.fills = runs;
		s.from = s.to = runs ? 0.0 : plug;
		s.at = Flowing::Eased{};
		return;
	}
	if (eased_s(s.at) < (s.fills ? STEM_FILLS_S : STEM_EMPTIES_S)) {
		return;
	}
	const double stands = s.fills ? 1.0 : s.to;
	if (runs != s.fills || (!runs && std::fabs(plug - s.to) * tall > 0.01)) {
		s.fills = runs;
		s.from = stands;
		s.to = plug;
		s.at = eased_now();
	}
}

// (Stage 1933)
auto Ui::Impl::tubing_out(const Flowing::Laid &t) const -> double {
	const double out = smooth_share(std::clamp((clock - t.since) / ARRIVE_S, 0.0, 1.0));
	return t.going ? 1.0 - out : out;
}

auto Ui::Impl::tubing_depth(const Flowing::Laid &t) const -> double {
	return t.depth_was + (static_cast<double>(t.layer) - t.depth_was) * smooth_share(std::clamp((clock - t.raised) / ARRIVE_S, 0.0, 1.0));
}

auto Ui::Impl::tubing_layer(const Flowing::Laid &t) const -> int {
	return clock - t.raised < ARRIVE_S ? std::max(t.layer_was, t.layer) : t.layer;
}

// (Stage 1933; a thermometer's stem is no tubing of the bench's: it goes with its bulb)
auto Ui::Impl::note_tubings() -> void {
	const std::string key = TUBING_KEY;
	Flowing &all = flowing[key];
	const bool seen = all.framed && view.ticks >= all.ticks; // (a lab opened, loaded or rolled back: as it is)
	all.framed = frames_made > 0;
	all.ticks = view.ticks;
	const auto name = [&](int k) { return k >= 0 && k < static_cast<int>(view.items.size()) ? view.items[static_cast<size_t>(k)].id : std::string(); };
	const bool handled = drag >= 0 || alongside.on || std::any_of(landings.begin(), landings.end(), [](const auto &l) { return l.second.by_hand; });
	for (const TubingView &t : view.tubings) {
		if (t.stem) {
			continue;
		}
		const auto had = flowing.find(key + t.id);
		Flowing::Laid &l = (had != flowing.end() ? had->second : flowing[key + t.id]).laid;
		if (had == flowing.end() || l.going) {
			l.since = seen ? clock : -1.0e9;
			l.going = false;
		}
		if (had == flowing.end() || !seen) {
			l.layer = t.layer;
			l.raised = -1.0e9;
		} else if (t.layer != l.layer && !handled) {
			l.depth_was = tubing_depth(l);
			l.layer_was = tubing_layer(l);
			l.layer = t.layer;
			l.raised = clock;
		}
		l.last = t;
		l.ends = { name(t.a.item), name(t.b.item) };
	}
	for (auto at = flowing.upper_bound(key); at != flowing.end() && at->first.rfind(key, 0) == 0;) {
		Flowing::Laid &l = at->second.laid;
		if (std::none_of(view.tubings.begin(), view.tubings.end(), [&](const TubingView &t) { return !t.stem && t.id == l.last.id; })) {
			if (!l.going) {
				l.going = true;
				l.since = seen ? clock : -1.0e9;
			}
			if (clock - l.since >= ARRIVE_S) {
				at = flowing.erase(at);
				continue;
			}
		}
		++at;
	}
}

auto Ui::Impl::note_flows() -> void {
	note_tubings();
	exchanging = false;
	note_tubes();
	for (int i = 0; i < supply_base && i < static_cast<int>(view.items.size()); ++i) {
		const ItemView &v = view.items[static_cast<size_t>(i)];
		if (v.kind != "vessel") {
			continue;
		}
		// (a lock exchange is over in a lab second: past EXCHANGE_MOST_S of its sides still unlike, what is left is slow,
		// a gradient's own pace, and the clock is the player's again)
		Flowing &across = flowing[v.id];
		// (Stage 1162, GAME_SPEC §13.4) a clock set back (a rollback): another run of the vessel, nothing of the last one's
		// eases or plumes go on into it. Its easing is by the lab's time (Eased), which stood at its start until the run
		// came again to where it had been seen: a colour eased from stayed drawn
		if (view.ticks < across.ticks) {
			across = Flowing{};
		}
		if (runs_across(v)) {
			across.across_since = across.across_since >= 0.0 ? across.across_since : seconds_of_ticks(view.ticks);
			exchanging = exchanging || seconds_of_ticks(view.ticks) - across.across_since < EXCHANGE_MOST_S;
		} else {
			across.across_since = -1.0;
		}
		Flowing &f = flowing[v.id];
		note_plumes(v, f);
		note_cloud(v, f);
		// (Stage 933) and seen at all: a screen that has drawn no frame yet showed none of it (a test's commands before its first
		// frame: the cyclohexane frozen through in its tube was drawn coming from the empty tube the screen opened with)
		const bool shown = f.framed;
		f.framed = frames_made > 0;
		// (Stage 666) a command run with no step (the tutorial's clock standing as a pipette draws up) changes it too, at once
		const bool stood = f.ticks == view.ticks;
		{ // (Stage 1743) its tip beginning to drip: within a jump of the lab's clock, or a command with no step, what it drips is
			// there at once; begun as the lab runs, what hangs grows from next to nothing by the lab's own account
			const bool drips = v.hangs_ml > 0.0 || std::any_of(v.aloft.begin(), v.aloft.end(), [](const ItemView::Aloft &a) { return a.drop && !a.solid; });
			if (drips && !f.drips) {
				f.drip = shown && f.ticks >= 0 && (stood || seconds_of_ticks(view.ticks - f.ticks) > DRIP_JUMP_S) ? eased_now() : Flowing::Eased{};
			}
			f.drips = drips;
		}
		const bool in_view = shown && f.ticks >= 0 && seconds_of_ticks(view.ticks - f.ticks) / clock_speed() < TIP_S;
		const double spun = f.spin.to + spin_left(f);
		if (v.vortex != f.spin.to) { // (Stage 1906; seen for the first time, a liquid new in it, or a long wait run between two frames: as it is)
			const bool goes_on = f.ml > 0.0 && in_view;
			f.spin = Flowing::Spin{ clock, goes_on ? spun : v.vortex, v.vortex };
		}
		if (v.held_by_height != f.last.held_by_height) { // (Stage 1906)
			const size_t n = static_cast<size_t>(ItemView::HELD_SAMPLES);
			const auto of = [&](const std::vector<float> &h, size_t k) { return h.size() == n ? h[k] : 1.0f; };
			bool steps = f.profile.from.size() == n && clock - f.profile.since < ARRIVE_S; // (on its way already: from there)
			for (size_t k = 0; k < n && !steps; ++k) {
				steps = std::fabs(static_cast<double>(of(v.held_by_height, k)) - static_cast<double>(of(f.last.held_by_height, k))) >= PROFILE_STEP;
			}
			if (steps && in_view && f.ml > 0.0 && v.liquid_ml > 0.0 && v.solid_ml > 0.0 && f.last.solid_ml > 0.0) {
				std::vector<float> drawn = f.last.held_by_height;
				by_height(f, drawn);
				drawn.resize(n, 1.0f);
				f.profile.from = std::move(drawn);
				f.profile.since = clock;
			} else {
				f.profile.from.clear();
			}
		}
		if (const Flowing::Bubbling is = bubbling_of(v), was = bubbling_of(f.last); is.steam != was.steam || is.gas != was.gas || is.end_cm != was.end_cm || is.exponent != was.exponent) { // (Stage 1933)
			const Flowing::Bubbling drawn = bubbling_now(f, f.last);
			const bool steps = drawn.on || std::fabs(is.steam - drawn.steam) > BUBBLING_STEP || std::fabs(is.gas - drawn.gas) > BUBBLING_STEP ||
				(is.steam > 0.0 && drawn.steam > 0.0 && (std::fabs(is.end_cm - drawn.end_cm) > BUBBLING_STEP || std::fabs(is.exponent - drawn.exponent) > 0.05));
			f.bubbling = drawn;
			f.bubbling.on = steps && in_view && f.ml > 0.0 && v.liquid_ml > 0.0;
			f.bubbling.since = clock;
		}
		if (v.going_ml != f.sink.to) {
			// (what was poured off or tipped out is its fall's to draw: what stays is what it held, to a fiftieth)
			const bool stays = in_view && f.all > 0.0 && std::fabs(v.condensed_ml - f.all) < 0.02 * f.all && v.liquid_ml > 0.0;
			f.sink.from = stays ? f.sink.to + sink_left(f) : v.going_ml;
			f.sink.to = v.going_ml;
			f.sink.since = clock;
			if (!v.going.empty()) {
				f.sink.of = v.going;
				f.sink.strata = v.solid_ml > 1e-6 ? std::vector<ItemView::Stratum>{} : v.strata; // (with more of it there its lay is its own)
			}
		}
		if (const glass::Vessel *g = glass_of(v); g != nullptr && g->syringe) { // (Stage 1892)
			if (!shown || !f.plunger) {
				f.plunger = Flowing::Plunger{ v.plunger_ml, v.plunger_ml, -1.0e9 };
			} else if (f.plunger->to_ml != v.plunger_ml) {
				f.plunger = Flowing::Plunger{ plunger_shown(v), v.plunger_ml, clock };
			}
		}
		note_stem(v, f, shown && f.ticks >= 0);
		if (stood && v.liquid_ml == f.ml && v.condensed_ml == f.all) {
			continue;
		}
		const double dt = stood ? 0.0 : seconds_of_ticks(view.ticks - f.ticks);
		const bool on = f.ticks >= 0 && dt > 0.0 && shown, seen_before = on || (stood && f.ticks >= 0 && shown);
		if (!stood) {
			f.was = on ? f.rate : 0.0;
			f.rate = on ? (v.liquid_ml - f.ml) / dt : 0.0; // (a clock set back, a load: none, until two steps have run)
		}
		const double held = seen_before ? v.condensed_ml - f.all : 0.0, // (its solids too)
			liquid = seen_before ? v.liquid_ml - f.ml : 0.0;
		const double solid_before = f.solid; // (Stage 720: what it held of solids at its last step, before Stage 764 notes it)
		// (Stage 764) its solids, as its liquid: what came or went beyond what was running, from when the screen first has it
		if (!stood) {
			f.solid_was = on ? f.solid_rate : 0.0;
			f.solid_rate = on ? (v.solid_ml - f.solid) / dt : 0.0;
		}
		std::erase_if(f.changes, [&](const auto &c) { return eased_u(c.at) >= 1.0; });
		const bool at_once_seen = seen_before;
		bool freezes = false; // (Stage 1752: its solids' change is what froze in it, below)
		if (at_once_seen) {
			const double ran_s = clock - f.seen < RUNS_ON_S ? f.solid_was * dt : 0.0;
			const double solid = v.solid_ml - f.solid;
			// (what came in or went out: its solids' mass, no more than all it holds, its gas apart, changed by. Water freezing, a
			// precipitate forming, a lump dissolving: none, the vessel's own; Stage 666's rule for its liquid, by mass, as
			// ice is not the volume of its water)
			const auto grams = [](const ItemView &x, bool solid_only) {
				double g = 0.0;
				for (const SubstanceView &c : x.contents) {
					g += !c.wall && c.phase != 'g' && (!solid_only || c.phase == 's') ? c.g : 0.0;
				}
				return g;
			};
			const double solid_g = grams(v, true) - grams(f.last, true), total_g = grams(v, false) - grams(f.last, false);
			const double share = solid_g != 0.0 ? std::clamp(total_g / solid_g, 0.0, 1.0) : 0.0;
			double came = solid > 0.0 ? std::max(solid - std::max(ran_s, 0.0), 0.0) : std::min(solid - std::min(ran_s, 0.0), 0.0);
			came *= share;
			const glass::Vessel *g = glass_of(v);
			const auto seen_ml = [&](double ml) { // (too little to see come or go: none)
				return g != nullptr && std::fabs(g->level(v.condensed_ml) - g->level(std::max(v.condensed_ml - ml, 0.0))) >= SEEN_FLOW_PX * (bench_cm_x(1.0f) - bench_cm_x(0.0f));
			};
			// (Stage 933) gone out of it, not frozen where it is: its mass went with it (half of its liquid's at the least). A
			// liquid frozen through by a wait (cyclohexane's block, Stage 554) has gone nowhere, and drawn emptied, its block
			// was drawn as what it held before for ARRIVE_S
			const double liquid_g = grams(f.last, false) - grams(f.last, true);
			// (Stage 1753, SM1; the review) or a damp bed's drop, too little to move the level, that wetted a share of it seen (a
			// 128th): half a damp heap tipped out takes all of it
			const bool dried = f.last.solid_ml > 0.0 && !f.last.block && optics_wet_share(f.last, f.ml, false) >= 1.0 / 128.0; // (the eighth review: as it is, not rounded)
			const bool liquid_gone = !(v.liquid_ml > 0.0) && f.ml > 0.0 && (seen_ml(-f.ml) || dried) && !(clock - f.seen < RUNS_ON_S && f.was < 0.0 && -f.was * dt >= f.ml) &&
				-total_g >= 0.5 * liquid_g;
			// (falls are Stage 720's, the inbox's split: a tip's solids, both the giver's and the taker's, are drawn by its
			// fall where it draws one; it leaves the rest here)
			// (Stage 837) or by what it shades: a precipitate a pour made is too little to raise the level and clouds all of its
			// liquid. What came of each solid, its grains' shadows (twice their cross-section: 3 ml / d) through TINT_PATH_CM of
			// the liquid, by TINT_SEEN of the light, as a colour is
			const auto clouds = [&] {
				double per_cm = 0.0;
				for (const SubstanceView &c : v.contents) {
					if (c.wall || c.phase != 's' || !(c.size_um > 0.0) || !(v.liquid_ml > 0.0)) {
						continue;
					}
					double before = 0.0;
					for (const SubstanceView &w : f.last.contents) {
						before += !w.wall && w.phase == 's' && w.species == c.species ? w.ml : 0.0;
					}
					per_cm += 3.0 * std::max(c.ml - before, 0.0) / (c.size_um * 1e-4) / v.liquid_ml;
				}
				return 1.0 - chem::portable::exp(-per_cm * share * TINT_PATH_CM) >= TINT_SEEN;
			};
			// (Stage 1752: how much whiter its solids make it than those it had, by the same)
			const auto whitens = [&] {
				const auto clear = [](const ItemView &x) {
					double per_cm = 0.0;
					for (const SubstanceView &c : x.contents) {
						per_cm += !c.wall && c.phase == 's' && c.size_um > 0.0 && x.liquid_ml > 0.0 ? 3.0 * c.ml / (c.size_um * 1e-4) / x.liquid_ml : 0.0;
					}
					return chem::portable::exp(-per_cm * TINT_PATH_CM);
				};
				return clear(f.last) - clear(v) >= TINT_SEEN;
			};
			// (Stage 1162: what a drop makes comes as it is blended in, note_cloud's, not in this ease)
			const bool solids = came != 0.0 && !(f.cloud_theta > 0.0) && (seen_ml(came) || (came > 0.0 && clouds()));
			if (solids || liquid_gone) {
				f.changes.push_back({ eased_now(), solids ? came : 0.0, liquid_gone ? f.ml : 0.0, f.last });
			}
			// (Stage 1752, SM1) and what a liquid froze to between two pictures, of its own: a supercooled one's ice comes within a
			// second (all of it in a frame at the clock's 60 times), and whitens what it is in. None of it came in, so its ease is
			// its own, the liquid it was going as it comes
			const double froze = solid - std::max(ran_s, 0.0);
			if (!solids && !liquid_gone && !(f.cloud_theta > 0.0) && share < 0.5 && froze > 0.0 && v.liquid_ml < f.ml && v.layers.empty() && whitens()) {
				f.changes.push_back({ eased_now(), froze, 0.0, f.last, std::min(froze / solid, 1.0) * (f.ml - v.liquid_ml) });
				freezes = true;
			}
		}
		f.solid = v.solid_ml;
		f.ml = v.liquid_ml;
		f.all = v.condensed_ml;
		f.ticks = view.ticks;
		// (Stage 666) what it gained beyond what was running into it comes in from nothing, from when the screen first has it
		// (a command's steps, a pour's or an advance's, are run between two frames: the person sees none of them), given to
		// its layers from the top down. What it held already, now in a layer of its own (a liquid parting), stays seen; at a
		// load, or a clock set back, all is as it is
		const int count = v.layers.empty() ? (v.liquid_ml > 0.0 ? 1 : 0) : static_cast<int>(v.layers.size());
		std::erase_if(f.arriving, [&](const auto &a) { return count == 0 || clock - a.since >= ARRIVE_S; });
		for (Flowing::Arriving &a : f.arriving) {
			a.from_floor = std::min(a.from_floor, count - 1); // (its layer made one with the one under it)
		}
		const double ran = clock - f.seen < RUNS_ON_S ? f.was * dt : 0.0; // what the flow of the step before accounts for
		// (what froze or melted where it was neither came nor went: no more than all it holds changed by)
		const double change = liquid > 0.0 ? std::min(liquid, std::max(held, 0.0)) : std::max(liquid, std::min(held, 0.0));
		double gained = std::max(change - std::max(ran, 0.0), 0.0), lost = std::max(std::min(ran, 0.0) - change, 0.0);
		const glass::Vessel *g = gained + lost > 0.0 ? glass_of(v) : nullptr;
		// (Stage 1753, SM1: unless it wets a share of its bed seen, a 128th (the seventh review: of the shares as they are, not
		// rounded, so a hair across a step is not one): a drop on a small heap raises no level by a twentieth
		// of a pixel, and its colour would change at once)
		const bool wets = gained + lost > 0.0 && v.solid_ml > 0.0 && !v.block && std::fabs(optics_wet_share(v, v.liquid_ml, false) - optics_wet_share(v, std::max(v.liquid_ml - gained + lost, 0.0), false)) >= 1.0 / 128.0;
		if (g != nullptr && !wets && std::fabs(g->level(v.liquid_ml) - g->level(std::max(v.liquid_ml - gained + lost, 0.0))) < SEEN_FLOW_PX * (bench_cm_x(1.0f) - bench_cm_x(0.0f))) {
			gained = lost = 0.0; // (too little to see come or go)
		}
		// (the review of the dry tip's mend) its beds as drawn: less what dry tips in flight have yet to bring (more, to take),
		// as the bed its wetting is drawn on (compose), so a liquid that comes while dry grains fall eases from what is drawn
		double dry_yet = 0.0;
		for (const Flowing::Heaped &h : f.heaped) {
			for (const SubstanceView &d : !h.with_liquid && eased_s(h.at) < TIP_S ? h.of : std::vector<SubstanceView>{}) {
				dry_yet += heap_yet(h) * d.ml;
			}
		}
		const double bed_was = std::max(solid_before - dry_yet, 0.0), bed_to = std::max(v.solid_ml - dry_yet, 0.0);
		for (int k = count - 1; k >= 0 && gained > 0.0; --k) {
			const double ml = std::min(gained, v.layers.empty() ? v.liquid_ml : v.layers[v.layers.size() - 1 - static_cast<size_t>(k)].liquid_ml);
			f.arriving.push_back({ k, clock, ml, bed_was, bed_to });
			gained -= ml;
		}
		if (lost > 0.0 && count > 0 && count == f.count) {
			f.arriving.push_back({ count - 1, clock, -lost, bed_was, bed_to }); // (poured off its top)
		}
		// (Stage 764, part 3) what its liquid is, changed at once (what came in mixed through it, or turned it): from what is
		// drawn now. With an arrival as well, both go the same third of a second, the layer as it comes, its colour with it
		// (Stage 1906, SM1) and where a step of the lab turns it by less, yet enough to be seen as a step (a salt dissolving at 60 times
		// the clock): it follows (tint_share), a smoothstep begun again at each step would not get on
		if (const double turned = at_once_seen ? tinted_by(lab_table(), f.last, v) : 0.0; turned >= TINT_SEEN || (in_view && turned >= TINT_STEP)) {
			const double s = tint_share(f.tint);
			const bool tinting = s < 1.0;
			f.tint.follows = turned < TINT_SEEN || (tinting && f.tint.follows);
			f.tint.from = tinting ? mixed(f.tint.from, f.last.contents, s) : f.last.contents;
			f.tint.mixing = tinting ? mixed(f.tint.mixing, mixing_of(f.last), s) : mixing_of(f.last);
			std::vector<std::vector<SubstanceView>> layers;
			std::vector<std::array<double, 2>> layers_mixing;
			if (f.last.layers.size() == v.layers.size()) {
				for (size_t k = 0; k < v.layers.size(); ++k) {
					const bool goes_on = tinting && f.tint.layers.size() == v.layers.size(); // (from what is drawn now)
					layers.push_back(goes_on ? mixed(f.tint.layers[k], f.last.layers[k].contents, s) : f.last.layers[k].contents);
					layers_mixing.push_back(goes_on ? mixed(f.tint.layers_mixing[k], mixing_of(f.last.layers[k]), s) : mixing_of(f.last.layers[k]));
				}
			}
			f.tint.layers = std::move(layers);
			f.tint.layers_mixing = std::move(layers_mixing);
			f.tint.at = eased_now();
		}
		// (Stage 1710) poured off at once: what it held up of its solids goes from as it is drawn to what it is as its level
		// does, by the same clock
		// (Stage 1906, SM1) and where a stirring takes up what lay, or it settles, more in a step than is seen going by: a 128th of
		// the height of all it holds
		const auto lies = [](const ItemView &of_it) { return chem::portable::cbrt(1.0 - std::clamp(of_it.suspended, 0.0, 1.0)); };
		const bool picked_up = in_view && f.ml > 0.0 && v.solid_ml > 0.0 && f.last.solid_ml > 0.0 && std::fabs(lies(v) - lies(f.last)) >= 1.0 / 128.0;
		if (picked_up || (lost > 0.0 && (count == 0 || count == f.count))) { // (all of it, or off its top)
			ItemView as_drawn = f.last;
			as_drawn.liquid_ml = f.held.drawn_ml > 0.0 ? f.held.drawn_ml : as_drawn.liquid_ml; // (its level may still be going down)
			hold_up(as_drawn, f.held.from, clock - f.held.since, ARRIVE_S);
			f.held.from = std::move(as_drawn);
			f.held.since = clock;
			if (!picked_up && f.last.liquid_ml > 0.0) { // (and its vortex with its level, however long the lab took to pour)
				f.spin = Flowing::Spin{ clock, spun, v.vortex };
			}
		}
		if (const glass::Vessel *of_it = at_once_seen && (v.slabs.size() == 1 || taken_up(v)) ? glass_of(v) : nullptr; of_it != nullptr) { // (Stage 1752)
			ItemView as_drawn = f.last;
			spans(as_drawn, f.span);
			const ItemView::Slab is = v.slabs.empty() ? ItemView::Slab{ v.condensed_ml, v.condensed_ml, {} } : v.slabs[0];
			if (as_drawn.slabs.size() == 1) {
				// (against the lab's last, a step's move; one going to nothing, against what is still drawn of it)
				const ItemView::Slab &was = v.slabs.empty() || f.last.slabs.empty() ? as_drawn.slabs[0] : f.last.slabs[0];
				const double cm = std::max(std::fabs(of_it->level(is.from_ml) - of_it->level(was.from_ml)), std::fabs(of_it->level(is.to_ml) - of_it->level(was.to_ml)));
				// (its span alone: a raft that grew or went as much as it moved is its solids' coming or going, above)
				const bool same = v.slabs.empty() || std::fabs(v.off_ml - f.last.off_ml) < 0.1 * std::max(v.off_ml, f.last.off_ml);
				if (same && cm >= SPAN_PX * (bench_cm_x(1.0f) - bench_cm_x(0.0f)) && !(f.last.slabs.empty() && v.slabs.empty())) {
					f.span = Flowing::Span{ eased_now(), as_drawn.slabs[0], as_drawn.over_ml, as_drawn.suspended, as_drawn.rise_held };
				}
			}
		}
		f.last = v;
		f.count = count;
		f.seen = clock;
		// (Stage 720) its solids: what came or went with what it holds (a tip), not what dissolved, settled out, froze or
		// melted where it was (all it holds changed by less), each species' share of it
		std::vector<SubstanceView> solids;
		for (const SubstanceView &c : v.contents) {
			if (c.phase == 's' && !c.wall) {
				solids.push_back(c);
			}
		}
		std::erase_if(f.heaped, [&](const auto &h) { return eased_s(h.at) >= TIP_S; });
		const double solid_change = v.solid_ml - solid_before;
		const double heap_moved = solid_change > 0.0 ? std::min(solid_change, std::max(held, 0.0)) : std::max(solid_change, std::min(held, 0.0));
		const glass::Vessel *heap_glass = heap_moved != 0.0 ? glass_of(v) : nullptr;
		// (a tip the lab made a TIP_S or more before this frame, a command's long wait between: its ease run before it is
		// seen, drawn where it is)
		// (Stage 1147) and whatever its height, one gone whole or come from none: a residue's grains over the floor are seen
		// by their colour, not their height (separate's 0.15 mL left in the mix, 81 um deep, gone in one command at once)
		const bool whole = heap_moved != 0.0 && std::min(solid_before, v.solid_ml) <= 1e-3 * std::max(solid_before, v.solid_ml);
		// (Stage 1752) nor what froze in it: ice takes more room than its water, and as another vessel's ice melted by as little
		// at the same step the two were taken for a tip
		const bool heap_tipped = heap_moved != 0.0 && seen_before && !freezes && dt / clock_speed() < TIP_S;
		const bool heap_seen = heap_tipped && (heap_glass == nullptr || whole || std::fabs(heap_glass->level(v.solid_ml) - heap_glass->level(std::max(v.solid_ml - heap_moved, 0.0))) >= SEEN_FLOW_PX * (bench_cm_x(1.0f) - bench_cm_x(0.0f)));
		std::vector<SubstanceView> of; // (each species' gain; under nought, loss)
		if (heap_tipped) {
			const double share = heap_moved / solid_change;
			const auto put = [&](const SubstanceView &c, double k) {
				SubstanceView d = c;
				d.mol = k * c.mol;
				d.g = k * c.g;
				d.ml = k * c.ml;
				d.particles = static_cast<int64_t>(std::llround(k * static_cast<double>(c.particles))); // (a species gone whole: its grains as many fewer)
				of.push_back(d);
			};
			for (const SubstanceView &c : solids) {
				const auto was = std::find_if(f.solids.begin(), f.solids.end(), [&](const SubstanceView &w) { return w.species == c.species; });
				SubstanceView d = c;
				if (was != f.solids.end()) {
					d.mol -= was->mol;
					d.g -= was->g;
					d.ml -= was->ml;
					d.particles -= was->particles;
				}
				put(d, share);
			}
			for (const SubstanceView &w : f.solids) {
				if (std::none_of(solids.begin(), solids.end(), [&](const SubstanceView &c) { return c.species == w.species; })) {
					put(w, -share); // (gone whole)
				}
			}
		}
		// (Stage 1147) a tip each vessel it moved takes part in, its own move seen or not: a residue tipped onto a filter's
		// cake, too little to raise it a seen step, comes onto it as it leaves its beaker (kept below if a vessel's move in the
		// same tip is seen)
		if (heap_tipped) {
			Flowing::Heaped h{ clock, eased_now(), {}, std::min(solid_before, v.solid_ml) <= 1e-3 * std::max(solid_before, v.solid_ml), solid_change > 0.0, f.block && solid_change < 0.0, {}, 0.5 };
			if (h.bare && !h.gained) {
				h.strata = f.strata;
				h.bed_share = f.bed_share;
				// (what it held beyond its solids, its liquid in their pores: the wet bed it was, drawn wet as it goes)
				h.wet_ml = std::max((v.condensed_ml - held) - solid_before, 0.0);
				h.liquid_ml = std::max(-liquid, 0.0);
				h.capillary_cm = f.capillary_cm;
				h.wall_cos = f.wall_cos;
				h.dry_cos = f.dry_cos;
			}
			h.of = std::move(of);
			h.seen = heap_seen;
			// (on the bed it found, its pores as many as its solids; into none: any)
			const auto on_bed = [&](double ml) { return optics_wet_share(v, std::max(ml, 0.0) * v.solid_ml / solid_before, false); }; // (as it is)
			// (or an amount of it eased in or out now: a soaked bed's share moves not, though liquid came)
			h.with_liquid = (solid_before > 0.0 && v.solid_ml > 0.0 && !v.block ? std::fabs(on_bed(v.liquid_ml) - on_bed(v.liquid_ml - liquid)) >= 1.0 / 128.0 : liquid != 0.0) ||
				std::any_of(f.arriving.begin(), f.arriving.end(), [&](const auto &a) { return a.since == clock; });
			h.held_over = v.pours_into >= 0 && !v.inverted && v.place == "bench";
			f.heaped.push_back(std::move(h));
		}
		f.solids = std::move(solids);
		f.block = v.block;
		f.strata = v.strata;
		f.bed_share = v.bed_share;
		f.capillary_cm = v.capillary_cm;
		f.wall_cos = v.wall_cos;
		f.dry_cos = v.dry_cos;
		note_grown(v, f, seen_before);
	}
	// (Stage 720) a heap came or went by a tip only where another vessel lost or gained the same solid at the same moment:
	// one a reagent poured in made where it is (a precipitate) is as the lab has it
	std::vector<std::pair<const Flowing *, Flowing::Heaped *>> heaps_now;
	for (auto &[id, f] : flowing) {
		for (Flowing::Heaped &h : f.heaped) {
			if (h.since == clock) {
				heaps_now.push_back({ &f, &h });
			}
		}
	}
	for (size_t k = 0; k < heaps_now.size(); ++k) {
		const Flowing *owner = heaps_now[k].first;
		std::erase_if(heaps_now[k].second->of, [&](const SubstanceView &d) {
			return std::none_of(heaps_now.begin(), heaps_now.end(), [&](const auto &other) {
				return other.first != owner && std::any_of(other.second->of.begin(), other.second->of.end(), [&](const SubstanceView &e) { return e.species == d.species && (e.ml > 0.0) != (d.ml > 0.0); });
			});
		});
	}
	// (Stage 1147) a tip is seen if any vessel's move in it is: one whose own move was not seen is kept by a seen one of the
	// same solids, the other way, at the same moment; the rest are as the lab has them
	std::vector<bool> kept(heaps_now.size(), true);
	for (size_t k = 0; k < heaps_now.size(); ++k) {
		const Flowing::Heaped &h = *heaps_now[k].second;
		kept[k] = h.seen || std::any_of(heaps_now.begin(), heaps_now.end(), [&](const auto &other) {
			return other.first != heaps_now[k].first && other.second->seen && std::any_of(other.second->of.begin(), other.second->of.end(), [&](const SubstanceView &e) {
				return std::any_of(h.of.begin(), h.of.end(), [&](const SubstanceView &d) { return e.species == d.species && (e.ml > 0.0) != (d.ml > 0.0); });
			});
		});
	}
	for (size_t k = 0; k < heaps_now.size(); ++k) {
		if (!kept[k]) {
			heaps_now[k].second->of.clear(); // (erased with the rest that pair with nothing, below)
		}
	}
	for (auto &[id, f] : flowing) {
		std::erase_if(f.heaped, [](const Flowing::Heaped &h) { return h.of.empty(); });
		// (a tip's heap is drawn as it falls, Stage 720's: Stage 764's ease of the same solids at the same moment is not drawn too)
		for (const Flowing::Heaped &h : f.heaped) {
			for (Flowing::Change &c : f.changes) {
				c.solid_ml = h.since == clock && c.at.ticks == h.at.ticks && c.at.paused == h.at.paused ? 0.0 : c.solid_ml;
			}
		}
	}
}

// (Stage 758) a liquid's density (kg/L): its liquids' and what is dissolved in them, over their volume
static double kg_l(const LayerView &layer) {
	double g = 0.0;
	for (const SubstanceView &c : layer.contents) {
		g += !c.wall && c.phase != 's' && c.phase != 'g' ? c.g : 0.0;
	}
	const double ml = layer.solution_ml();
	return ml > 0.0 ? g / ml : 0.0;
}

// (Stage 1162) a solid a share `t` of the way from as it was to as it is: its amounts, its grains' number and their
// size together (a second drop's hydroxide grew the grains: as many fewer of the new size were drawn than there had
// been, the cloud brighter for a moment before it darkened)
static void toward(SubstanceView &c, const SubstanceView &was, const SubstanceView &is, double t) {
	const auto at = [t](double a, double b) { return a + t * (b - a); };
	c.mol = at(was.mol, is.mol);
	c.g = at(was.g, is.g);
	c.ml = at(was.ml, is.ml);
	c.particles = static_cast<int64_t>(std::llround(at(static_cast<double>(was.particles), static_cast<double>(is.particles))));
	c.size_um = was.particles > 0 && is.particles > 0 ? at(was.size_um, is.size_um) : is.particles > 0 ? is.size_um : was.size_um;
}

static std::vector<SubstanceView> solids_of(const ItemView &v) {
	std::vector<SubstanceView> out;
	for (const SubstanceView &c : v.contents) {
		if (c.phase == 's' && !c.wall) {
			out.push_back(c);
		}
	}
	return out;
}

// (Stage 1162) `shown` a share `t` of the way to `lab`'s solids: one the lab has no more goes to none of it
static void cloud_toward(std::vector<SubstanceView> &shown, const std::vector<SubstanceView> &lab, double t) {
	const auto same = [](const SubstanceView &s) { return [&s](const SubstanceView &o) { return o.species == s.species; }; };
	for (const SubstanceView &is : lab) {
		if (std::none_of(shown.begin(), shown.end(), same(is))) {
			SubstanceView none = is;
			none.mol = none.g = none.ml = 0.0;
			none.particles = 0;
			shown.push_back(none);
		}
	}
	for (SubstanceView &s : shown) {
		const auto is = std::find_if(lab.begin(), lab.end(), same(s));
		SubstanceView to = is != lab.end() ? *is : s;
		if (is == lab.end()) {
			to.mol = to.g = to.ml = 0.0;
			to.particles = 0;
		}
		toward(s, SubstanceView(s), to, t);
	}
}

// (Stage 1190, GAME_SPEC §13.4 What it brings, where it lands) how far under its level a stirred liquid's surface is
// `x_cm` from its vessel's axis: its vortex's cone, its tip on the upright through its middle (Lying::vortex), as the
// scene draws it; nought past the cone's edge, and with no vortex
static double vortex_dip(const contents::Lying &l, double x_cm) {
	if (!(l.vortex.height > 0.0) || !(l.vortex.across > 0.0)) {
		return 0.0;
	}
	return l.vortex.height * std::max(1.0 - std::fabs(x_cm - l.vortex.x) / l.vortex.across, 0.0);
}

// (Stage 1190; the user: "it should start at the bottom of the stir cone") where a drop from `source_id` meets the liquid of
// `at`: across it (`x_cm` from its axis: a tip's drops on the screen's column of the tip as it is drawn now, a lip's on
// the axis), and under the level by the vortex's cone there (returned, cm; `top` the surface it meets, cm up the
// vessel; still: its level, nought under it)
auto Ui::Impl::plume_met(const ItemView &at, const glass::Vessel &g, const std::string &source_id, double &x_cm, double &top) const -> double {
	x_cm = 0.0;
	if (const int source = item_index(source_id), self = item_index(at.id); source >= 0 && self >= 0 && source < supply_base) {
		const ItemView &u = view.items[static_cast<size_t>(source)];
		const Rect from_r = seen(source), to_r = seen(self);
		if (to_r.w > 0.0f && (u.drains_to == self || (u.pours_into == self && u.inverted))) {
			x_cm = static_cast<double>(from_r.cx() - to_r.cx()) * 2.0 * g.widest() / static_cast<double>(to_r.w);
		}
	}
	if (!(at.vortex > 0.0)) {
		return 0.0;
	}
	const double sediment = at.sediment_ml();
	const SedimentLie lies_as = sediment_lie(g, at, sediment, contents::REPOSE);
	const contents::Lying l = contents::lying(g, 0.0, std::max(at.condensed_ml - sediment, 0.0) + at.displaced_ml + at.swell_ml, sediment, at.vortex, 1,
			optics_liquid(at.capillary_cm, at.wall_cos, at.dry_cos, false), lies_as.slope, lies_as.apex, lies_as.level_cm3);
	if (!l.liquid) {
		return 0.0;
	}
	// (a stirred surface stands higher at the glass than its level would, and dips at its cone)
	const double dip = vortex_dip(l, x_cm);
	top = l.liquid_level - dip;
	return dip;
}

// the share of the way to the lab's gone in `dt` of its seconds at the blend time `theta` (Stage 697's law)
static double blended_in(double dt, double theta) {
	return theta > 0.0 ? 1.0 - chem::portable::exp(-std::max(dt, 0.0) / theta * 2.995732273553991) : 1.0; // (0.05^x: ln 20)
}

auto Ui::Impl::note_cloud(const ItemView &v, Flowing &f) -> void {
	const double now_s = seconds_of_ticks(view.ticks);
	if (!(f.cloud_theta > 0.0)) {
		// (begun as a drop's plume is, from what the screen had of it: a vessel it has seen)
		if (f.streaks() && f.ticks >= 0 && f.framed) {
			f.cloud = solids_of(f.last);
			f.cloud_at = now_s;
			f.cloud_theta = f.theta;
		}
		return;
	}
	const std::vector<SubstanceView> lab_has = solids_of(v);
	cloud_toward(f.cloud, lab_has, blended_in(now_s - f.cloud_at, f.cloud_theta));
	f.cloud_at = now_s;
	f.cloud_theta = f.streaks() && f.theta > 0.0 ? f.theta : f.cloud_theta;
	if (!f.streaks()) { // (its plumes gone: done once what is shown is the lab's)
		const bool there = std::all_of(f.cloud.begin(), f.cloud.end(), [&](const SubstanceView &s) {
			const auto is = std::find_if(lab_has.begin(), lab_has.end(), [&](const SubstanceView &o) { return o.species == s.species; });
			const double ml = is != lab_has.end() ? is->ml : 0.0;
			return std::fabs(s.ml - ml) <= 0.01 * std::max(s.ml, ml);
		});
		if (there) {
			f.cloud.clear();
			f.cloud_theta = 0.0;
		}
	}
}

// (Stage 758, GAME_SPEC §6 Side by side; SM1) a split vessel whose liquids run across: its sides open (no partition, no porous
// divider) and their liquids unlike as wholes, each side's mean density more than a thousandth from the other's (its ends
// are alike as soon as the exchange begins: the same liquid comes to both floors, and to both tops). Its exchange runs in a
// lab second or less (a lock exchange's front at 0.47 sqrt(g'H)): the clock runs no faster than half time while it does,
// so the person sees it come as the lab makes it (Ui::Impl::clock_speed)
static bool runs_across(const ItemView &v) {
	if (!(v.split > 0.0) || v.split_held || v.divider_mm > 0.0) {
		return false;
	}
	double mean[2] = {};
	for (int side = 0; side < 2; ++side) {
		double g = 0.0, ml = 0.0;
		for (const LayerView &l : side == 0 ? v.layers : v.layers_right) {
			if (l.liquid_ml > 0.0) {
				const double here = l.solution_ml();
				g += kg_l(l) * here;
				ml += here;
			}
		}
		if (!(ml > 0.0)) {
			return false;
		}
		mean[side] = g / ml;
	}
	return std::fabs(mean[0] - mean[1]) > 1e-3 * std::max(mean[0], mean[1]);
}

// (Stage 758, SM1) a split vessel's sides' layers new at their ends (Flowing::grown): a side that holds more liquid layers
// than its step before, whose floor's (or top's) liquid is unlike the one there before by more than a thousandth
auto Ui::Impl::note_grown(const ItemView &v, Flowing &f, bool seen_before) -> void {
	std::erase_if(f.grown, [&](const Flowing::Grown &g) { return clock - g.since >= ARRIVE_S; });
	for (int side = 0; side < 2; ++side) {
		const std::vector<LayerView> &layers = side == 0 ? v.layers : v.layers_right;
		std::vector<const LayerView *> liquid;
		for (const LayerView &l : layers) {
			if (l.liquid_ml > 0.0) {
				liquid.push_back(&l);
			}
		}
		const int count = v.split > 0.0 ? static_cast<int>(liquid.size()) : -1;
		const size_t n = liquid.size();
		const double floor_kg_l = n == 0 ? 0.0 : kg_l(*liquid.back()), top_kg_l = n == 0 ? 0.0 : kg_l(*liquid.front());
		if (seen_before && n > 1 && f.side_count[static_cast<size_t>(side)] == 1 && count > 1) { // (its first: a side of one liquid till now)
			// (new at an end: denser than the floor's before, or lighter than the top's, the layer beside it now what was
			// at that end before (pushed up, or down), and a small share of the side: what has begun to run in)
			const auto like = [](double a, double b) { return std::fabs(a - b) <= 1e-3 * std::max(a, b); };
			double all = 0.0;
			for (const LayerView *l : liquid) {
				all += l->liquid_ml;
			}
			const double was_floor = f.side_floor_kg_l[static_cast<size_t>(side)], was_top = f.side_top_kg_l[static_cast<size_t>(side)];
			if (floor_kg_l > was_floor * (1.0 + 1e-3) && like(kg_l(*liquid[n - 2]), was_floor) && liquid.back()->liquid_ml < 0.25 * all) {
				f.grown.push_back({ side, false, clock });
			}
			if (top_kg_l < was_top * (1.0 - 1e-3) && like(kg_l(*liquid[1]), was_top) && liquid.front()->liquid_ml < 0.25 * all) {
				f.grown.push_back({ side, true, clock });
			}
		}

		f.side_count[static_cast<size_t>(side)] = count;
		f.side_floor_kg_l[static_cast<size_t>(side)] = floor_kg_l;
		f.side_top_kg_l[static_cast<size_t>(side)] = top_kg_l;
	}
}

// (Stage 716, GAME_SPEC §13.4 What it brings, where it lands) what of a drop's plume is drawn at the lab's second `at`:
// (Stage 1190, SM1: the user, "a sudden shift in colour, shape and size") all of it from its landing, the drop that fell
// going on as its run's first frame (the drop just under the surface, its liquid's own colour through its thickness),
// no longer coming in over ARRIVE_S from nothing; fading as its vessel blends it (1 - 0.05^(t /
// theta) of it blended after t s, Stage 697's law, Fort and Jirout's logarithmic decay; its blend time its stirrer's or
// its landing's own power's, the shorter), and over the last fifth of its run's ages (its run ends: what is left of it
// is the vessel's own colour, which holds the drop already)
auto Ui::Impl::plume_kept(const Flowing &f, const Flowing::Plume &p, double at) const -> double {
	const double t = at - p.at;
	if (!(f.theta > 0.0) || p.run == nullptr || p.run->ages.empty() || t < 0.0) {
		return 0.0;
	}
	const double last = p.run->ages.back() * p.unit_s;
	const double e = std::clamp((last - t) / (0.2 * last), 0.0, 1.0);
	const double blended = p.blended + std::max(at - p.blended_at, 0.0) / f.theta; // (its blend times' integral to `at`)
	return e * e * (3.0 - 2.0 * e) * chem::portable::exp(-blended * 2.995732273553991); // (0.05^x: ln 20)
}

// (Stage 716) a step's landings noted: what landed since the last step, while it came as drops into a liquid it mixes
// with, heavier (it sinks) or (Stage 1146) lighter (it rises: its runs' g' under nought), a drop's plume (several drops in one step: one plume of all of them); those gone dropped; the blend time as the
// step left it; the mixes taken again where they are due
auto Ui::Impl::note_plumes(const ItemView &v, Flowing &f) -> void {
	namespace dp = lab::drop_plume;
	const double now_s = seconds_of_ticks(view.ticks);
	if (f.landed >= 0.0 && (v.landed_ml < f.landed || (!f.plumes.empty() && now_s < f.plumes.back().at))) {
		f.plumes.clear(); // (a load, a clock set back: none)
	}
	const double stirred = v.blend_s > 0.0 ? v.blend_s : 0.0, landing = v.landing_blend_s > 0.0 ? v.landing_blend_s : 0.0;
	if (f.theta > 0.0) { // (SM1) each plume's blending carried to this step at the blend time it had
		for (Flowing::Plume &p : f.plumes) {
			p.blended += std::max(now_s - p.blended_at, 0.0) / f.theta;
			p.blended_at = now_s;
		}
	}
	const double theta = stirred > 0.0 && landing > 0.0 ? std::min(stirred, landing) : std::max(stirred, landing);
	f.theta = theta > 0.0 || f.plumes.empty() ? theta : f.theta; // (SM1: its drops stopped and nothing stirs it, its plumes go on fading at the last)
	std::erase_if(f.plumes, [&](const Flowing::Plume &p) { return now_s - p.at > ARRIVE_S && plume_kept(f, p, now_s) < PLUME_GONE; });
	const double came = f.landed >= 0.0 ? v.landed_ml - f.landed : 0.0;
	f.landed = v.landed_ml;
	if (came > 0.0 && f.theta > 0.0 && v.landed_drops && !v.landed_apart && v.landed_g != 0.0 && v.landed_nu > 0.0 && v.liquid_cm > 0.0 && !v.landed_from.empty() && !(v.split > 0.0)) {
		// its radius (all that came, as one drop), its buoyant Reynolds number, its ring's start (Peck and Sigurdson's
		// sixth of its landing speed: data/drop_plume.json), its floor in its radii
		Flowing::Plume p;
		p.at = now_s;
		p.blended_at = now_s;
		p.a_cm = chem::portable::cbrt(3.0 * came / (4.0 * PI));
		const double a = p.a_cm / 100.0, sinks = std::sqrt(std::fabs(v.landed_g) * a); // (its buoyant speed, m/s)
		p.unit_s = a / sinks;
		// (Stage 1190) its floor under the surface it met: a stirred liquid's cone stands nearer the floor than its level,
		// and the run drawn there is the one solved for that depth (so the drop goes on at its own size)
		double dip = 0.0;
		if (const glass::Vessel *g = glass_of(v); g != nullptr) {
			double x_cm = 0.0, top = 0.0;
			dip = plume_met(v, *g, v.landed_from, x_cm, top);
		}
		p.run = &dp::nearest(std::copysign(sinks * a / v.landed_nu, v.landed_g), dp::ring_of_landing() * v.landed_m_s / sinks, std::max(v.liquid_cm - dip, p.a_cm) / p.a_cm);
		// (its own: a hash of the second it landed at, so the same drop is drawn alike at every frame and in every run)
		uint64_t h = 1469598103934665603ULL;
		const unsigned char *b = reinterpret_cast<const unsigned char *>(&p.at);
		for (size_t i = 0; i < sizeof p.at; ++i) {
			h = (h ^ b[i]) * 1099511628211ULL;
		}
		p.stretch = 1.0 + 0.1 * (static_cast<double>(h & 0xffff) / 65535.0 - 0.5);
		p.lean = 0.15 * (static_cast<double>((h >> 16) & 0xffff) / 65535.0 - 0.5);

		if (p.run->grid_x > 0) {
			f.plumes.push_back(p);
		}
		if (v.landed_from != f.from) {
			f.from = v.landed_from;
			f.mixed_at = -1.0e9;
		}
	}
	if (f.streaks() && clock - f.mixed_at >= PLUME_MIX_S && !f.from.empty()) {
		std::vector<LayerView> now = lab->mixed(v.id, f.from, PLUME_SHARES);
		f.mixes_was = f.mixes.size() == now.size() && clock - f.mixed_at < 2.0 * PLUME_MIX_S ? f.mixes : now; // (none drawn just before: at once)
		f.mixes = std::move(now);
		f.mixed_at = clock;
	}
}

auto Ui::Impl::flows_ml(const ItemView &v) const -> double {
	const auto f = flowing.find(v.id);
	if (f == flowing.end() || f->second.ticks != view.ticks || f->second.rate * f->second.was <= 0.0) {
		return 0.0;
	}
	const double rate = std::fabs(f->second.rate) < std::fabs(f->second.was) ? f->second.rate : f->second.was;
	return std::max(rate * ahead_s(), -v.liquid_ml);
}

// (Stage 646, dumas's step "Out of the bath") the lab has what stands in a vessel there until it is set down elsewhere: as
// it is seen rising out, the liquid it displaced falls back, by what of its outside is no longer under the surface; one
// clear of it, in hand, displaces none
auto Ui::Impl::risen_out_ml(const ItemView &v) const -> double {
	const glass::Vessel *g = v.displaced_ml > 0.0 ? glass_of(v) : nullptr;
	if (g == nullptr) {
		return 0.0;
	}
	// (each its share of what the lab has displaced, by its outside under the surface: the level drawn, of the liquid and of
	// what stands in it, near enough the lab's, which takes what stands in it out of its shape; all of it, out)
	const double deep = std::min(g->level(v.condensed_ml + v.displaced_ml), g->height) - g->floor;
	double under = 0.0, out = 0.0;
	for (int i = 0; i < supply_base && i < static_cast<int>(view.items.size()) && deep > 0.0; ++i) {
		const ItemView &it = view.items[static_cast<size_t>(i)];
		const glass::Vessel *inner = it.stands_in == v.id && it.place == "in" ? glass_of(it) : nullptr;
		if (inner == nullptr) {
			continue;
		}
		const double sunk = std::max(deep - it.held_cm, 0.0), all = inner->outside_below(sunk); // (Stage 1752: held over the floor)
		under += all;
		if (i == drag && hand_has(i)) {
			out += all;
			continue;
		}
		Rect stands = i == drag ? lift_place : drawn(i); // (in hand, drawn() is where the pointer has it)
		stands.y += i == drag || hand_has(i) ? 0.0f : rising(i);
		const double up_cm = static_cast<double>(stands.y - seen(i).y) / static_cast<double>(glass_px_per_cm());
		out += up_cm > 0.0 ? all - inner->outside_below(std::max(sunk - up_cm, 0.0)) : 0.0;
	}
	return under > 0.0 ? std::min(v.displaced_ml * out / under, v.displaced_ml) : 0.0;
}

// (Stage 764) a vessel's solids drawn at k of what they are: all its amounts together (its total, its strata and slabs,
// its held sizes, its solid species), its level with them; their shapes and shares as they are
// (Stage 764) each solid species by its own share: `k(species)` of it (a heap that went stays its own, a cloud that formed
// comes as itself; nothing else in the vessel grows or shrinks for it)
template <typename K> static void scale_each(ItemView &a, const K &k) {
	const auto scaled = [&](std::vector<std::pair<std::string, double>> &solids) {
		double was = 0.0, now = 0.0;
		for (auto &[species, cm3] : solids) {
			was += cm3;
			cm3 *= k(species);
			now += cm3;
		}
		return was > 0.0 ? now / was : 1.0;
	};
	double was = 0.0, now = 0.0;
	for (SubstanceView &c : a.contents) {
		if (c.phase == 's' && !c.wall) {
			const double f = k(c.species);
			was += c.ml;
			c.mol *= f;
			c.g *= f;
			c.ml *= f;
			c.particles = static_cast<int64_t>(std::llround(static_cast<double>(c.particles) * f));
			now += c.ml;
		}
	}
	const double all = was > 0.0 ? now / was : 1.0;
	// (Stage 1752) what floats through its liquid's surface grows and shrinks about its waterline, as it stands with the rest
	const double waterline = a.condensed_ml - a.over_ml, stands = waterline - (1.0 - all) * (a.solid_ml - a.over_ml);
	for (ItemView::Stratum &s : a.strata) {
		const double f = s.solids.empty() ? all : scaled(s.solids);
		s.cm3 *= f;
		for (double &n : s.grains) {
			n *= f;
		}
	}
	for (ItemView::Slab &s : a.slabs) {
		const double f = s.solids.empty() ? all : scaled(s.solids);
		if (a.over_ml > 0.0 && s.to_ml > waterline) {
			s.from_ml = std::max(stands - (waterline - s.from_ml) * f, 0.0);
			s.to_ml = stands + (s.to_ml - waterline) * f;
			continue;
		}
		s.from_ml *= f;
		s.to_ml *= f;
	}
	a.over_ml *= all;
	for (auto &h : a.held_sizes) {
		const double f = k(h.species);
		h.cm3 *= f;
		h.grains *= f;
	}
	a.off_ml *= all;
	a.flocs_per_ml *= all;
	const double before = a.solid_ml;
	a.solid_ml *= all;
	// (what is not solid first, then the solids drawn: an empty vessel's condensed its solids to the bit, not a residue a
	// lying takes for a film of liquid on its floor)
	a.condensed_ml = (a.condensed_ml - before) + a.solid_ml;
}

static void scale_solids(ItemView &a, double k) {
	const double was = a.solid_ml;
	a.solid_ml *= k;
	for (ItemView::Stratum &s : a.strata) {
		s.cm3 *= k;
		for (auto &[_, cm3] : s.solids) {
			cm3 *= k;
		}
		for (double &n : s.grains) {
			n *= k;
		}
	}
	for (ItemView::Slab &s : a.slabs) {
		s.from_ml *= k;
		s.to_ml *= k;
		for (auto &[_, cm3] : s.solids) {
			cm3 *= k;
		}
	}
	for (auto &h : a.held_sizes) {
		h.cm3 *= k;
		h.grains *= k;
	}
	a.off_ml *= k;
	a.flocs_per_ml *= k;
	for (SubstanceView &c : a.contents) {
		if (c.phase == 's' && !c.wall) {
			c.mol *= k;
			c.g *= k;
			c.ml *= k;
			c.particles = static_cast<int64_t>(std::llround(static_cast<double>(c.particles) * k));
		}
	}
	a.condensed_ml -= was - a.solid_ml;
}

// (Stage 764) the solids a vessel no longer has, drawn from what it last held, at k of them
static void take_solids(ItemView &a, const ItemView &from, double k) {
	a.solid_ml = from.solid_ml;
	a.strata = from.strata;
	a.slabs = from.slabs;
	a.held_sizes = from.held_sizes;
	a.held_by_height = from.held_by_height;
	a.off_ml = from.off_ml;
	a.bed_share = from.bed_share;
	a.block = from.block;
	a.suspended = from.suspended;
	a.grain_um = from.grain_um;
	a.floc_um = from.floc_um;
	a.floc_mm_s = from.floc_mm_s;
	a.fine_share = from.fine_share;
	a.flocs_shade = from.flocs_shade;
	a.flocs_per_ml = from.flocs_per_ml;
	for (const SubstanceView &c : from.contents) {
		if (c.phase == 's' && !c.wall) {
			a.contents.push_back(c);
		}
	}
	a.condensed_ml += from.solid_ml;
	scale_solids(a, k);
}

// (Stage 1738) the volume of a vessel's liquid with all it has dissolved (as LayerView::solution_ml has a layer's): what a share
// of it takes away or brings. By its liquid alone, a first liquid stood from its first moment as deep as its solutes take
template <typename Of>
static double solution_of(const Of &v) {
	double ml = v.liquid_ml + v.solutes_mixing_ml;
	for (const SubstanceView &c : v.contents) {
		ml += c.phase == 'a' && !c.wall ? c.ml : 0.0;
	}
	return ml;
}

// (Stage 1746, GAME_SPEC §12.8, SM1) what stands in a vessel (cm^3) when its surface is a share `s` of the way from where
// `from` stands to where `to` does. It is the height that is seen: eased by volume, a liquid that begins in a funnel's point is
// most of the way up it in its first frame, as a cone's height goes as its volume's cube root. In upright walls the two are one
static double stands_at(const glass::Vessel *g, double from, double to, double s) {
	if (g == nullptr) {
		return from + (to - from) * s;
	}
	const double a = g->level(std::max(from, 0.0)), b = g->level(std::max(to, 0.0));
	return b == a ? from + (to - from) * s : g->volume_below(a + (b - a) * s); // (over the brim, its volume)
}

// (Stage 764) the liquid a vessel no longer has (emptied at once), drawn from what it last held, at k of it
static void take_liquid(ItemView &a, const ItemView &from, double k) {
	const auto grow = [k](std::vector<SubstanceView> &contents) {
		for (SubstanceView &c : contents) {
			if (!c.wall && c.phase != 's' && c.phase != 'g') {
				c.mol *= k;
				c.g *= k;
				c.ml *= k;
			}
		}
	};
	a.layers = from.layers;
	a.layers_right = from.layers_right;
	a.split = from.split;
	a.solutes_mixing_ml = from.solutes_mixing_ml * k;
	a.liquids_mixing_ml = from.liquids_mixing_ml * k;
	a.capillary_cm = from.capillary_cm;
	a.wall_cos = from.wall_cos;
	a.dry_cos = from.dry_cos;
	for (std::vector<LayerView> *ls : { &a.layers, &a.layers_right }) {
		for (LayerView &l : *ls) {
			l.liquid_ml *= k;
			l.solutes_mixing_ml *= k;
			l.liquids_mixing_ml *= k;
			grow(l.contents);
		}
	}
	std::vector<SubstanceView> liquid;
	for (const SubstanceView &c : from.contents) {
		if (!c.wall && c.phase != 's' && c.phase != 'g') {
			liquid.push_back(c);
		}
	}
	grow(liquid);
	a.contents.insert(a.contents.end(), liquid.begin(), liquid.end());
	a.liquid_ml = from.liquid_ml * k;
	a.condensed_ml += k * solution_of(from); // (Stage 1738: with what it had dissolved)
}

auto Ui::Impl::drawn_item(const ItemView &v) -> const ItemView & {
	double more = flows_ml(v);
	const double out = v.kind == "vessel" ? risen_out_ml(v) : 0.0;
	// (a change too small to be seen, a bath's evaporation: as its step has it, so that its body keeps its step's key and
	// what looks through it is not traced again at every frame, Stage 248's rule; seen, a twentieth of a pixel up or down
	// its upright glass at the screen's scale)
	if (const glass::Vessel *g = more == 0.0 || v.glassware.empty() ? nullptr : glass::find(v.glassware, v.nominal_ml); g != nullptr) {
		const double moves_px = std::fabs(g->level(std::max(v.liquid_ml + more, 0.0)) - g->level(v.liquid_ml)) / (bench_cm_x(1.0f) - bench_cm_x(0.0f));
		more = moves_px < SEEN_FLOW_PX ? 0.0 : more;
	}
	const auto f = v.kind == "vessel" ? flowing.find(v.id) : flowing.end();
	const bool comes = f != flowing.end() && (std::any_of(f->second.arriving.begin(), f->second.arriving.end(), [&](const auto &a) { return clock - a.since < ARRIVE_S; }) ||
		std::any_of(f->second.changes.begin(), f->second.changes.end(), [&](const auto &c) { return eased_u(c.at) < 1.0; }) || eased_u(f->second.tint.at) < 1.0);
	const bool heaps = f != flowing.end() && std::any_of(f->second.heaped.begin(), f->second.heaped.end(), [&](const auto &h) { return eased_s(h.at) < TIP_S; });
	const bool grows = f != flowing.end() && v.split > 0.0 && std::any_of(f->second.grown.begin(), f->second.grown.end(), [&](const auto &g) { return clock - g.since < ARRIVE_S; });
	// (Stage 716, GAME_SPEC §13.4) its drops' plumes, at the frame's lab second
	const bool plumes = f != flowing.end() && f->second.streaks() && f->second.mixes.size() == PLUME_SHARES.size() && !(v.split > 0.0);
	const bool clouded = f != flowing.end() && f->second.cloud_theta > 0.0; // (Stage 1162)
	const bool holds = f != flowing.end() && held_left(f->second) > 0.0; // (Stage 1710)
	const bool settles = f != flowing.end() && !f->second.profile.from.empty() && clock - f->second.profile.since < ARRIVE_S && v.solid_ml > 0.0; // (Stage 1906)
	const double spins = f != flowing.end() ? spin_left(f->second) : 0.0, sinks = f != flowing.end() && v.liquid_ml > 0.0 ? sink_left(f->second) : 0.0; // (Stage 1906)
	const bool packs = f != flowing.end() && (v.slabs.size() == 1 || taken_up(v)) && eased_u(f->second.span.at) < 1.0; // (Stage 1752)
	const bool bubbles = f != flowing.end() && f->second.bubbling.on && clock - f->second.bubbling.since < ARRIVE_S && v.liquid_ml > 0.0; // (Stage 1933)
	if (more == 0.0 && out == 0.0 && !comes && !heaps && !grows && !plumes && !clouded && !holds && !packs && !settles && !bubbles && spins == 0.0 && sinks == 0.0) {
		if (f != flowing.end()) {
			f->second.held.drawn_ml = v.liquid_ml;
		}
		return v;
	}
	ItemView &at = drawn_items.emplace_back(v);
	at.vortex += spins;
	if (bubbles) {
		const Flowing::Bubbling b = bubbling_now(f->second, v);
		at.bubble_extinction = b.steam;
		at.bubble_number = b.steam_number;
		at.bubbles_end_cm = b.end_cm;
		at.bubble_exponent = b.exponent;
		at.bubble_radius_cm = b.radius_cm;
		at.bubble_rise_cm_s = b.rise_cm_s;
		at.gas_extinction = b.gas;
		at.gas_number = b.gas_number;
		at.gas_radius_cm = b.gas_radius_cm;
		at.gas_rise_cm_s = b.gas_rise_cm_s;
	}
	if (settles) {
		by_height(f->second, at.held_by_height);
	}
	if (sinks > 0.0) {
		const Flowing::Sink &sink = f->second.sink;
		double was = 0.0, lay = 0.0;
		for (const SubstanceView &s : sink.of) {
			was += s.ml;
		}
		for (const ItemView::Stratum &s : sink.strata) {
			lay += s.cm3;
		}
		if (was > 0.0) {
			at.going_ml += sinks;
			at.going = sink.of;
			const double k = at.going_ml / was;
			for (SubstanceView &s : at.going) {
				s.ml *= k;
				s.g *= k;
				s.mol *= k;
				s.particles = static_cast<int64_t>(static_cast<double>(s.particles) * k);
			}
			if (lay > 0.0 && v.solid_ml <= 1e-6) {
				at.strata = sink.strata;
				scaled(at.strata, at.going_ml / lay);
			}
		}
	}
	if (packs) {
		spans(at, f->second.span);
	}
	at.displaced_ml -= out;
	at.liquid_ml += more;
	at.condensed_ml += more;
	if (!at.layers.empty()) {
		at.layers.front().liquid_ml = std::max(at.layers.front().liquid_ml + more, 0.0); // (what runs is its top layer's)
	}
	// (Stage 666) a layer coming in: it, and what it holds, its share of the way in (smoothstep), the vessel's liquid less
	// what it has yet to bring
	const auto grow = [](std::vector<SubstanceView> &contents, double e) {
		for (SubstanceView &c : contents) {
			if (!c.wall && c.phase != 's' && c.phase != 'g') {
				c.mol *= e;
				c.g *= e;
				c.ml *= e;
			}
		}
	};
	// (Stage 1746: whether all it has came so: then what the liquid holds up comes with it, below)
	const double all_ml = at.liquid_ml;
	double had_ml = all_ml;
	for (const Flowing::Arriving &a : comes ? f->second.arriving : std::vector<Flowing::Arriving>{}) {
		had_ml -= clock - a.since < ARRIVE_S ? a.ml : 0.0;
	}
	// (Stage 1746, SM1: the newest taken back first, so that at its first moment what is left is what was drawn before it. Oldest
	// first, a funnel's 10 mL poured in was taken from what was left once 1.5 mL had run on through, and the 1.3 mL it had went)
	std::vector<Flowing::Arriving> newest_first = comes ? f->second.arriving : std::vector<Flowing::Arriving>{};
	std::reverse(newest_first.begin(), newest_first.end());
	for (const auto &[from_floor, since, ml, bed_ml, to_bed_ml] : newest_first) {
		const size_t from_top = at.layers.size() - 1 - static_cast<size_t>(from_floor); // (its layers from the top)
		const double there = at.layers.empty() ? at.liquid_ml : from_floor < static_cast<int>(at.layers.size()) ? at.layers[from_top].liquid_ml : 0.0;
		const double u = std::clamp((clock - since) / ARRIVE_S, 0.0, 1.0);
		if (u >= 1.0 || ml == 0.0 || there <= 0.0) {
			continue;
		}
		// what it has yet to bring, its surface smoothly from where it stood to where it stands (Stage 1746: its height)
		const double all = at.condensed_ml + at.displaced_ml, per_ml = (at.layers.empty() ? solution_of(at) : at.layers[from_top].solution_ml()) / there;
		const double yet = (all - stands_at(glass_of(at), all - ml * per_ml, all, u * u * (3.0 - 2.0 * u))) / per_ml;
		const double e = std::max(1.0 - yet / there, 0.0); // its liquid's share drawn (over one: what has yet to go)
		if (at.layers.empty()) { // (its first liquid, all one)
			at.condensed_ml -= (1.0 - e) * solution_of(at); // (Stage 1738: with what it has dissolved; first: it reads the whole)
			at.liquid_ml *= e;
			at.solutes_mixing_ml *= e; // (Stage 1738: as a layer's, below)
			at.liquids_mixing_ml *= e;
			grow(at.contents, e);
			continue;
		}
		LayerView &l = at.layers[from_top];
		const double liquid = l.liquid_ml, solution = l.solution_ml();
		l.liquid_ml *= e;
		l.solutes_mixing_ml *= e;
		l.liquids_mixing_ml *= e;
		grow(l.contents, e);
		at.liquid_ml -= liquid - l.liquid_ml;
		at.condensed_ml -= solution - l.solution_ml();
	}
	if (all_ml > 0.0 && had_ml <= 1e-6 * all_ml) {
		at.brought = std::clamp(at.liquid_ml / all_ml, 0.0, 1.0);
	}
	// (Stage 1753, GAME_SPEC §12, SM1) its bed wet as its liquid comes: each amount that comes adds the share of the bed it wets
	// over ARRIVE_S (smoothstep), the oldest first from what was there before them all, so a heap darkens over 0.3 s whatever
	// share of its pores the first liquid fills, and an amount that comes as one is easing goes on from where that stands. (The
	// reviews) Each on the bed it found (Arriving::bed_ml: a tip changes the bed as well), its pores as many as its solids (one
	// packing), so a heap half tipped out, or tipped onto, goes on from as wet as it was; one that came into no bed came with
	// its grains (damp sand tipped into an empty vessel), never dry: what it wets is there at once. (The inbox) Held as what
	// is wet on the bed now less what has yet to come, each step of that on the beds it came between (Arriving::to_bed_ml, the
	// bed it came onto): dry grains tipped on while it eases thin it as they land (the bed as drawn, after
	// its grains below; what has yet to come by the beds' ratio too), and it ends on what is there, not at once
	double eased_ml = -1.0, eased_rest = 0.0, eased_wet = -1.0; // (held to the bed drawn, below)
	// (the review of the dry tip's mend) the bed its wetting is drawn on: what it holds less what dry tips in flight have yet
	// to bring (more, to take), so their grains thin it as they land whichever tip came first; a tip that brings or takes
	// liquid counted whole (as wet as it is while its grains fall)
	double bed = at.solid_ml;
	for (const Flowing::Heaped &h : heaps ? f->second.heaped : std::vector<Flowing::Heaped>{}) {
		if (!h.with_liquid && eased_s(h.at) < TIP_S) {
			for (const SubstanceView &d : h.of) {
				bed -= heap_yet(h) * d.ml;
			}
		}
	}
	bed = std::max(bed, 0.0);
	if (comes && at.solid_ml > 0.0 && !at.block) {
		std::vector<const Flowing::Arriving *> live;
		for (const Flowing::Arriving &a : f->second.arriving) {
			if (clock - a.since < ARRIVE_S) { // (one run out is in had_ml)
				live.push_back(&a);
			}
		}
		const auto wet_on = [&](double ml, double bed) { return bed > 1e-6 * at.solid_ml ? optics_wet_share(at, ml * at.solid_ml / bed, false) : 0.0; }; // (q2028: as it is while it eases, not in 128ths)
		double ml = std::max(had_ml, 0.0), rest = 0.0;
		for (size_t k = 0; k < live.size(); ++k) {
			const Flowing::Arriving &a = *live[k];
			const bool came_with = !(a.bed_ml > 1e-6 * at.solid_ml);
			const double u = came_with ? 1.0 : std::clamp((clock - a.since) / ARRIVE_S, 0.0, 1.0);
			const double next = std::max(ml + a.ml, 0.0), bed_next = k + 1 < live.size() ? live[k + 1]->bed_ml : a.to_bed_ml;
			rest += (wet_on(next, bed_next) - wet_on(ml, a.bed_ml)) * (1.0 - u * u * (3.0 - 2.0 * u));
			ml = next;
		}
		if (!live.empty()) {
			eased_ml = ml;
			eased_rest = rest * live.back()->to_bed_ml; // (what has yet to come wets as thin a share of the bed now: by its ratio)
			at.wet = eased_wet = std::clamp(wet_on(ml, bed) - eased_rest / std::max(bed, 1e-6 * at.solid_ml), 0.0, 1.0);
		}
	}
	// (the reviews) a tip that brought or took liquid, its grains drawn falling (TIP_S, longer than the ease): its heap as wet as
	// it is while they fall, not by those drawn landed so far (fewer, with all of its liquid in, are wetter; more, drier). A dry
	// tip's heap follows its grains as they land, its liquid where it was
	if (heaps && !(at.wet >= 0.0) && at.solid_ml > 0.0 && !at.block &&
		std::any_of(f->second.heaped.begin(), f->second.heaped.end(), [&](const Flowing::Heaped &h) { return h.with_liquid && eased_s(h.at) < TIP_S; })) {
		at.wet = bed > 1e-6 * at.solid_ml ? optics_wet_share(at, at.liquid_ml * at.solid_ml / bed, false) : at.wet; // (on the bed above)
	}
	// (Stage 716) its drops' plumes: each its run's frames at its age (between the two about it), scaled by its radius and
	// time and placed at its axis (the vessel's: declared), its floor the vessel's, its own stretch and lean; summed on a
	// grid over the vessel's liquid, each band's column (cm) along a line of sight, by how much of it is drawn
	if (const glass::Vessel *g = plumes ? glass_of(at) : nullptr; g != nullptr && at.liquid_ml > 0.0) {
		const Flowing &s = f->second;
		ItemView::Plume &grid = at.plume;
		// (Stage 1190; the user: "it should start at the bottom of the stir cone, not at an irrelevant height") its top where
		// its drops met the surface: a stirred liquid's under its level by its vortex's cone there (as the scene and the
		// falling drop have it), so that the drop goes on as its plume from where it met the liquid
		// (Stage 1190) and across it where they fell: a tip's drops on its own upright (the screen's column of its tip, as
		// the falling drop is drawn, where it is drawn now), a lip's on the vessel's axis
		double x_cm = 0.0, top = g->level(at.liquid_ml);
		grid.top_cm = !s.plumes.empty() ? plume_met(at, *g, s.from, x_cm, top) : 0.0;
		const double level = top, floor = g->floor, depth = level - floor, now_s = seconds_of_ticks(view.ticks) + ahead_s();
		grid.half_cm = g->radius_inside(0.5 * (level + floor));
		grid.nx = PLUME_NX;
		grid.nz = PLUME_NZ;
		grid.left_cm = -grid.half_cm;
		grid.cell_cm = 2.0 * grid.half_cm / PLUME_NX;
		grid.cell_h_cm = depth / PLUME_NZ;
		grid.columns.assign(static_cast<size_t>(PLUME_NX * PLUME_NZ * 4), 0.0f);
		bool any = false;
		for (const Flowing::Plume &p : s.plumes) {
			const double kept = depth > 0.0 ? plume_kept(s, p, now_s) : 0.0;
			if (!(kept > 0.0)) {
				continue;
			}
			const lab::drop_plume::Run &r = *p.run;
			const double age = (now_s - p.at) / p.unit_s;
			const auto upper = std::upper_bound(r.ages.begin(), r.ages.end(), age);
			const size_t hi = std::min(static_cast<size_t>(upper - r.ages.begin()), r.ages.size() - 1), lo = hi > 0 ? hi - 1 : 0;
			const double between = hi > lo ? std::clamp((age - r.ages[lo]) / (r.ages[hi] - r.ages[lo]), 0.0, 1.0) : 0.0;
			const double a = p.a_cm * p.stretch, cell_x = r.half_width_radii / r.grid_x, cell_z = r.height_radii / r.grid_z;
			// (its floor the vessel's: radii a cm down; Stage 1190: under a stirred liquid's cone, the depth under the cone, so
			// that what spreads on the floor is drawn on it)
			const double z_scale = r.height_radii / depth;
			for (int z = 0; z < PLUME_NZ; ++z) {
				const double deep = (z + 0.5) * grid.cell_h_cm, rz = deep * z_scale / cell_z - 0.5;
				if (rz < -0.5 || rz > r.grid_z - 0.5) {
					continue;
				}
				const int z0 = std::clamp(static_cast<int>(std::floor(rz)), 0, r.grid_z - 1), z1 = std::min(z0 + 1, r.grid_z - 1);
				const double fz = std::clamp(rz - z0, 0.0, 1.0);
				for (int x = 0; x < PLUME_NX; ++x) {
					const double across = grid.left_cm + (x + 0.5) * grid.cell_cm - x_cm - p.lean * deep;
					const double rx = std::fabs(across) / a / cell_x - 0.5;
					if (rx > r.grid_x - 0.5) {
						continue;
					}
					const int x0 = std::clamp(static_cast<int>(std::floor(rx)), 0, r.grid_x - 1), x1 = std::min(x0 + 1, r.grid_x - 1);
					const double fx = std::clamp(rx - x0, 0.0, 1.0);
					for (int b = 0; b < 4; ++b) {
						const auto read = [&](size_t k) {
							return (1.0 - fz) * ((1.0 - fx) * r.column(k, x0, z0, b) + fx * r.column(k, x1, z0, b)) + fz * ((1.0 - fx) * r.column(k, x0, z1, b) + fx * r.column(k, x1, z1, b));
						};
						const double column = ((1.0 - between) * read(lo) + between * read(hi)) * a * kept;
						if (column > 0.0) {
							grid.columns[static_cast<size_t>((z * PLUME_NX + x) * 4 + b)] += static_cast<float>(column);
							any = true;
						}
					}
				}
			}
		}
		// (its mixes taken over from those before them, smoothstep over PLUME_MIX_S: what is in each band, by what of each
		// it holds, as an absorbance is linear in what absorbs)
		grid.mixes.clear();
		const double over = std::clamp((clock - s.mixed_at) / PLUME_MIX_S, 0.0, 1.0), took = over * over * (3.0 - 2.0 * over);
		for (size_t b = 0; any && b < s.mixes.size(); ++b) {
			const LayerView &was = b < s.mixes_was.size() ? s.mixes_was[b] : s.mixes[b];
			LayerView m = s.mixes[b];
			for (SubstanceView &c : m.contents) {
				const auto old = std::find_if(was.contents.begin(), was.contents.end(), [&](const SubstanceView &o) { return o.species == c.species && o.phase == c.phase && o.wall == c.wall; });
				const bool had = old != was.contents.end();
				const double was_mol = had ? old->mol : 0.0, was_g = had ? old->g : 0.0, was_ml = had ? old->ml : 0.0;
				c.mol = was_mol + took * (c.mol - was_mol);
				c.g = was_g + took * (c.g - was_g);
				c.ml = was_ml + took * (c.ml - was_ml);
			}
			for (const SubstanceView &o : was.contents) {
				if (std::none_of(m.contents.begin(), m.contents.end(), [&](const SubstanceView &c) { return o.species == c.species && o.phase == c.phase && o.wall == c.wall; })) {
					SubstanceView gone = o;
					gone.mol *= 1.0 - took;
					gone.g *= 1.0 - took;
					gone.ml *= 1.0 - took;
					m.contents.push_back(gone);
				}
			}
			m.liquid_ml = was.liquid_ml + took * (m.liquid_ml - was.liquid_ml);
			m.solutes_mixing_ml = was.solutes_mixing_ml + took * (m.solutes_mixing_ml - was.solutes_mixing_ml);
			m.liquids_mixing_ml = was.liquids_mixing_ml + took * (m.liquids_mixing_ml - was.liquids_mixing_ml);
			grid.mixes.push_back(std::move(m));
		}
		if (!any) {
			grid.columns.clear();
		}
	}
	// (Stage 720) its solids coming or going: each species less what it has yet to bring (more, what it has yet to lose)
	for (const Flowing::Heaped &h : heaps ? f->second.heaped : std::vector<Flowing::Heaped>{}) {
		const double yet = heap_yet(h);
		at.block = at.block || (h.block && yet > 0.0); // (Stage 720: a piece tipped out goes as the piece it was)
		const double was_ml = at.solid_ml;
		// (Stage 1906, SM1) an emptied vessel's heap goes as it lay, beside whatever is in the vessel since: a trace of salt
		// drying out of its last film is not what the heap is drawn as. That trace, its lay and what of it is held up are its own
		const bool as_it_lay = yet > 0.0 && h.bare && !h.gained && std::any_of(h.strata.begin(), h.strata.end(), [](const ItemView::Stratum &st) { return st.cm3 > 0.0; });
		for (const SubstanceView &d : yet > 0.0 ? h.of : std::vector<SubstanceView>{}) {
			auto c = std::find_if(at.contents.begin(), at.contents.end(), [&](const SubstanceView &s) { return s.phase == 's' && !s.wall && s.species == d.species; });
			if (c == at.contents.end()) {
				if (!(d.ml < 0.0)) {
					continue;
				}
				SubstanceView none = d;
				none.mol = none.g = none.ml = 0.0;
				at.contents.push_back(none);
				c = at.contents.end() - 1;
			}
			const double ml = std::max(c->ml - yet * d.ml, 0.0);
			const double k = c->ml > 0.0 ? ml / c->ml : 0.0;
			if (!(c->ml > 0.0) && d.size_um > 0.0) {
				c->size_um = d.size_um; // (an emptied vessel's entry of none keeps no grains' size: what goes, its own)
			}
			c->mol = c->ml > 0.0 ? c->mol * k : std::max(-yet * d.mol, 0.0);
			c->g = c->ml > 0.0 ? c->g * k : std::max(-yet * d.g, 0.0);
			// (its grains as many fewer, or more: its grains' size kept, what it holds up as much less)
			const double grains = c->ml > 0.0 ? static_cast<double>(c->particles) * k : std::max(-yet * static_cast<double>(d.particles), 0.0);
			c->particles = ml > 0.0 && grains > 0.0 ? std::max<int64_t>(static_cast<int64_t>(grains + 0.5), 1) : static_cast<int64_t>(grains + 0.5); // (one grain at least while any is left)
			for (ItemView::Held &held : at.held_sizes) {
				if (held.species == d.species && c->ml > 0.0 && !as_it_lay) {
					held.cm3 *= k;
					held.grains *= k;
				}
			}
			at.solid_ml += ml - c->ml;
			at.condensed_ml += ml - c->ml;
			c->ml = ml;
		}
		at.solid_ml = std::max(at.solid_ml, 0.0);
		// (a species not there yet, or gone: none of it, not a solid of none; with no solid, nothing lies or is held up)
		std::erase_if(at.contents, [](const SubstanceView &c) { return c.phase == 's' && !c.wall && !(c.ml > 0.0); });
		if (!(at.solid_ml > 0.0)) {
			at.strata.clear();
			at.slabs.clear();
			at.held_sizes.clear();
			at.off_ml = at.over_ml = 0.0;
			at.suspended = 0.0;
		}
		if (was_ml > 0.0 && at.solid_ml != was_ml && !as_it_lay) {
			// (what lies of it in strata, off its floor or floating: as much less, or more)
			const double k = at.solid_ml / was_ml;
			for (ItemView::Stratum &st : at.strata) {
				st.cm3 *= k;
				for (auto &[species, cm3] : st.solids) {
					cm3 *= k;
				}
				for (double &grains : st.grains) {
					grains *= k;
				}
			}
			for (ItemView::Slab &slab : at.slabs) {
				for (auto &[species, cm3] : slab.solids) {
					cm3 *= k;
				}
			}
			at.off_ml *= k;
			at.over_ml *= k;
		}
		// (an emptied vessel: what goes lies as it lay, its strata as much less)
		if (const double going = at.solid_ml - was_ml; as_it_lay && going > 0.0) {
			double lay = 0.0;
			for (const ItemView::Stratum &st : h.strata) {
				lay += st.cm3;
			}
			const double k = going / lay;
			if (!(was_ml > 0.0)) {
				at.strata.clear();
			}
			at.suspended *= was_ml / at.solid_ml;
			std::vector<ItemView::Stratum> lies = h.strata;
			scaled(lies, k);
			at.strata.insert(at.strata.end(), lies.begin(), lies.end());
			if (going < was_ml) { // (the less of the two: wet as the vessel is)
				continue;
			}
			at.bed_share = h.bed_share;
			at.liquid_ml += h.liquid_ml;
			// (Stage 1753, the seventh review) a damp heap tipped out whole, as wet as it was while it goes: its liquid on the bed
			// it was, not all of it on the grains drawn left; (the eighth) what stays as well as what went with it, so pieces
			// tipped out of standing liquid go as wet; (the ninth) what stays the lab's, not as drawn: what goes is easing out
			// of that, and would be counted twice
			at.wet = at.block ? at.wet : optics_wet_share(at, (std::max(v.liquid_ml, 0.0) + h.liquid_ml) * at.solid_ml / lay, false);
			at.condensed_ml = std::max(at.condensed_ml, at.solid_ml + h.wet_ml);
			at.capillary_cm = h.capillary_cm;
			at.wall_cos = h.wall_cos;
			at.dry_cos = h.dry_cos;
		}
	}
	// (Stage 1753, the inbox) the wetting easing in, on the bed as drawn where only dry grains are tipped (a tip that brings or
	// takes liquid is as wet as it is while its grains fall, above): they thin it as they land
	if (eased_ml >= 0.0 && at.wet == eased_wet && at.solid_ml > 0.0 && !at.block &&
		std::none_of(f->second.heaped.begin(), f->second.heaped.end(), [&](const Flowing::Heaped &h) { return h.with_liquid && eased_s(h.at) < TIP_S; })) {
		at.wet = std::clamp(optics_wet_share(at, eased_ml, false) - eased_rest / at.solid_ml, 0.0, 1.0);
	}
	// (q2028, the inbox for the user) while its grains fall it is drawn as it is, not in 128ths, and its colour is not held
	// (Stage 496's hold, optics_scene: an ItemView::wet set is an ease): a step of the hold or of a 128th on top of a steady
	// change showed as one step, every other frame, past the law (TDD 1753). At rest both come back
	if (heaps && !(at.wet >= 0.0) && at.solid_ml > 0.0 && !at.block &&
		std::any_of(f->second.heaped.begin(), f->second.heaped.end(), [&](const Flowing::Heaped &h) { return eased_s(h.at) < TIP_S; })) {
		at.wet = optics_wet_share(at, at.liquid_ml, false);
	}
	// (Stage 720) a reaction's gas from what has come of the heap: as much of it as its solids drawn are of the lab's
	if (heaps && v.solid_ml > 0.0 && at.solid_ml < v.solid_ml && v.gas_number > 0.0) {
		const double share = std::clamp(at.solid_ml / v.solid_ml, 0.0, 1.0);
		at.gas_number *= share;
		at.gas_extinction *= share;
	}
	// (Stage 764) its solids coming or going (a heap tipped in rises from its floor, one taken out sinks to it), and what
	// all went at once drawn going from what it last held: each its share of the way (smoothstep), as a layer's is
	static const std::vector<Flowing::Change> no_changes; // (stays empty)
	for (const Flowing::Change &c : comes ? f->second.changes : no_changes) {
		const double u = eased_u(c.at), left = 1.0 - u * u * (3.0 - 2.0 * u);
		if (c.solid_ml != 0.0 && left > 0.0) {
			const double yet = c.solid_ml * left; // (under nought: what has yet to go)
			if (at.solid_ml > 0.0) {
				// each species from what it was to what it is, a share of the way; one all gone goes at once, one new comes
				const auto ml_of = [](const ItemView &v, const std::string &species) {
					double ml = 0.0;
					for (const SubstanceView &x : v.contents) {
						ml += x.phase == 's' && !x.wall && x.species == species ? x.ml : 0.0;
					}
					return ml;
				};
				const ItemView whole = at; // (Stage 1752: as it is before it is scaled: read as it went, what lay got another share than its contents)
				// (Stage 1906, SM1: of the vessel's own. What a tip has yet to take or bring is its fall's, above: counted here, a
				// trace of salt coming where a heap had lain took the heap going down to nothing)
				const auto falling = [&](const std::string &species) {
					double ml = 0.0;
					for (const Flowing::Heaped &h : heaps ? f->second.heaped : std::vector<Flowing::Heaped>{}) {
						for (const SubstanceView &d : h.of) {
							ml -= d.species == species ? heap_yet(h) * d.ml : 0.0;
						}
					}
					return ml;
				};
				scale_each(at, [&](const std::string &species) {
					const double now = ml_of(whole, species), was = ml_of(c.from, species), own = now - falling(species);
					return now > 0.0 ? std::max(now - (own - was) * left, 0.0) / now : 1.0;
				});
				// (Stage 1162) and its grains with it, their number and size the same share of the way
				for (SubstanceView &s : at.contents) {
					const auto was = std::find_if(c.from.contents.begin(), c.from.contents.end(), [&](const SubstanceView &o) { return o.phase == 's' && !o.wall && o.species == s.species; });
					const auto is = std::find_if(v.contents.begin(), v.contents.end(), [&](const SubstanceView &o) { return o.phase == 's' && !o.wall && o.species == s.species; });
					if (s.phase == 's' && !s.wall && falling(s.species) == 0.0 && was != c.from.contents.end() && is != v.contents.end() && was->particles > 0 && is->particles > 0) {
						toward(s, *was, *is, 1.0 - left);
					}
				}
			} else if (yet < 0.0 && c.from.solid_ml > 0.0) {
				take_solids(at, c.from, std::min(-yet / c.from.solid_ml, 1.0));
			}
			if (c.melt_ml > 0.0) { // (Stage 1752: what has yet to freeze, its liquid still; what is dissolved in it stays so)
				const double melt = c.melt_ml * left, k = at.liquid_ml > 0.0 ? 1.0 + melt / at.liquid_ml : 1.0;
				for (SubstanceView &s : at.contents) {
					const double more_of = s.phase == 'l' && !s.wall ? k : 1.0;
					s.mol *= more_of;
					s.g *= more_of;
					s.ml *= more_of;
				}
				for (ItemView::Slab &slab : at.slabs) { // (what floats at its surface, up with it)
					const double up = at.over_ml > 0.0 && slab.to_ml > at.condensed_ml - at.over_ml ? melt : 0.0;
					slab.from_ml += slab.from_ml > 0.0 ? up : 0.0;
					slab.to_ml += up;
				}
				at.liquid_ml += melt;
				at.condensed_ml += melt;
			}
		}
		if (c.liquid_ml > 0.0 && left > 0.0 && !(at.liquid_ml > 0.0) && c.from.liquid_ml > 0.0) {
			const double under = at.condensed_ml + at.displaced_ml, liquid = solution_of(c.from); // (Stage 1746: down by its height)
			take_liquid(at, c.from, (stands_at(glass_of(at), under, under + liquid, left) - under) / liquid);
			// (Stage 1753, SM1) and its bed dries as smoothly, from as wet as it was (its pores' liquid went with the rest)
			at.wet = at.solid_ml > 0.0 && !at.block ? optics_wet_share(at, c.from.liquid_ml, false) * left : at.wet;
		}
	}
	// (Stage 1162) its solids as far as a drop's blending has brought them
	if (clouded) {
		std::vector<SubstanceView> shown = f->second.cloud;
		cloud_toward(shown, solids_of(v), blended_in(ahead_s(), f->second.cloud_theta));
		const std::vector<SubstanceView> whole = at.contents; // (Stage 1752: before it is scaled)
		scale_each(at, [&](const std::string &species) {
			double has = 0.0, is = 0.0;
			for (const SubstanceView &s : whole) {
				has += s.phase == 's' && !s.wall && s.species == species ? s.ml : 0.0;
			}
			for (const SubstanceView &s : shown) {
				is += s.species == species ? s.ml : 0.0;
			}
			return has > 0.0 ? is / has : 1.0;
		});
		for (const SubstanceView &s : shown) {
			auto row = std::find_if(at.contents.begin(), at.contents.end(), [&](const SubstanceView &o) { return o.phase == 's' && !o.wall && o.species == s.species; });
			if (row == at.contents.end()) {
				at.contents.push_back(s);
				at.solid_ml += s.ml;
				at.condensed_ml += s.ml;
			} else {
				row->particles = s.particles;
				row->size_um = s.size_um;
			}
		}
		std::erase_if(at.contents, [](const SubstanceView &s) { return s.phase == 's' && !s.wall && !(s.ml > 0.0); });
		if (!(at.solid_ml > 0.0)) {
			at.suspended = 0.0;
		}
	}
	// (Stage 764, part 3) what its liquid is, changing at once: from what was drawn then, a share of the way
	if (comes && tint_share(f->second.tint) < 1.0) {
		const Flowing::Tint &t = f->second.tint;
		const double s = tint_share(t);
		at.contents = mixed(t.from, at.contents, s);
		mix_from(at, t.mixing, s);
		if (t.layers.size() == at.layers.size()) {
			for (size_t k = 0; k < at.layers.size(); ++k) {
				at.layers[k].contents = mixed(t.layers[k], at.layers[k].contents, s);
				mix_from(at.layers[k], t.layers_mixing[k], s);
			}
		}
	}
	f->second.held.drawn_ml = at.liquid_ml; // (Stage 1710)
	if (holds) {
		hold_up(at, f->second.held.from, clock - f->second.held.since, ARRIVE_S);
	}
	// (Stage 758) a split side's liquid new at its end, coming in: each of its layers but its own liquid's (the far end's,
	// whatever the lab cuts between) drawn as the side's own liquid as much as it has yet to come (smoothstep over
	// ARRIVE_S), by volume, its thickness the lab's. All alike: the lab cutting its layers again changes nothing drawn at
	// once; and the layer at that end grows in thickness step by step as the lab brings it (the clock at half time
	// while it does: runs_across)
	for (const Flowing::Grown &g : grows ? f->second.grown : std::vector<Flowing::Grown>{}) {
		const double u = std::clamp((clock - g.since) / ARRIVE_S, 0.0, 1.0), took = u * u * (3.0 - 2.0 * u);
		std::vector<LayerView> &side = g.side == 0 ? at.layers : at.layers_right;
		std::vector<size_t> liquid;
		for (size_t k = 0; k < side.size(); ++k) {
			if (side[k].liquid_ml > 0.0) {
				liquid.push_back(k);
			}
		}
		if (liquid.size() < 2 || took >= 1.0) {
			continue;
		}
		const LayerView theirs = side[g.top ? liquid.back() : liquid.front()]; // (the side's own: its far end's)
		const double theirs_ml = theirs.solution_ml();
		for (const size_t k : liquid) {
			LayerView &l = side[k];
			if (&l == &side[g.top ? liquid.back() : liquid.front()] || !(theirs_ml > 0.0)) {
				continue;
			}
			const double of_own = (1.0 - took) * l.solution_ml() / theirs_ml;
			for (SubstanceView &c : l.contents) {
				if (!c.wall && c.phase != 's' && c.phase != 'g') {
					c.mol *= took;
					c.g *= took;
					c.ml *= took;
				}
			}
			l.solutes_mixing_ml = took * l.solutes_mixing_ml + of_own * theirs.solutes_mixing_ml; // (Stage 1738: as its contents)
			l.liquids_mixing_ml = took * l.liquids_mixing_ml + of_own * theirs.liquids_mixing_ml;
			for (const SubstanceView &c : theirs.contents) {
				if (c.wall || c.phase == 's' || c.phase == 'g') {
					continue;
				}
				auto at_c = std::find_if(l.contents.begin(), l.contents.end(), [&](const SubstanceView &d) { return d.species == c.species && d.phase == c.phase && !d.wall; });
				if (at_c == l.contents.end()) {
					SubstanceView none = c;
					none.mol = none.g = none.ml = 0.0;
					l.contents.push_back(none);
					at_c = l.contents.end() - 1;
				}
				at_c->mol += of_own * c.mol;
				at_c->g += of_own * c.g;
				at_c->ml += of_own * c.ml;
			}
		}
	}

	return at;
}

bool Ui::Impl::arriving() const {
	const auto any = [this](const std::map<std::string, Flowing> &of) {
		return std::any_of(of.begin(), of.end(), [this](const auto &f) {
			return (f.second.bubbling.on && clock - f.second.bubbling.since < ARRIVE_S) || clock - std::max(f.second.laid.since, f.second.laid.raised) < ARRIVE_S || f.second.streaks() || f.second.cloud_theta > 0.0 ||
				(f.second.plunger && f.second.plunger->from_ml != f.second.plunger->to_ml && clock - f.second.plunger->since < 2.0 * PLUNGER_S) || // (Stage 1892: and its end drawn)
				spin_left(f.second) != 0.0 || sink_left(f.second) > 0.0 || (!f.second.profile.from.empty() && clock - f.second.profile.since < ARRIVE_S) || std::any_of(f.second.arriving.begin(), f.second.arriving.end(), [this](const auto &a) { return clock - a.since < ARRIVE_S; }) ||
				std::any_of(f.second.changes.begin(), f.second.changes.end(), [this](const auto &c) { return eased_u(c.at) < 1.0; }) || eased_u(f.second.tint.at) < 1.0 || eased_u(f.second.span.at) < 1.0 || // (Stage 764; Stage 1752)
				eased_s(f.second.stem.at) < (f.second.stem.fills ? STEM_FILLS_S : STEM_EMPTIES_S) || // (Stage 1857)
				std::any_of(f.second.heaped.begin(), f.second.heaped.end(), [this](const auto &h) { return eased_s(h.at) < TIP_S; }) || // (Stage 720)
				std::any_of(f.second.columns.begin(), f.second.columns.end(), [](const auto &c) { return !c.ways.empty(); }) || // (Stage 1911)
			       std::any_of(f.second.grown.begin(), f.second.grown.end(), [this](const auto &g) { return clock - g.since < ARRIVE_S; }); // (Stage 758)
		});
	};
	return any(flowing) || any(other_face.flowing);
}

auto Ui::Impl::plate_read(const std::vector<OpticsBody> &bodies) -> void {
	// (Stage 621) the bench's plate's radiance as the pass shows it (the scene's truth, its luminance), wherever the plate
	// is: read with the view's part of the screen (the header's tenth vec4) set aside, past which the bench's bodies are
	// not seen (Stage 290). Read again when the room's light changes.
	const auto plate = std::find_if(bodies.begin(), bodies.end(), [&](const OpticsBody &b) { return b.id == std::hash<std::string>{}("bench/floor"); });
	if (plate == bodies.end() || scene.table.size() < 10 * 4) {
		return;
	}
	const float s = pass_scale;
	const std::array<double, 6> key{ scene.lights_kelvin, scene.lights_level, static_cast<double>(scene.lights.size()), plate->w, plate->h, static_cast<double>(s) };
	if (key == fixed_key) {
		return;
	}
	std::array<float, 4> part{};
	std::copy_n(&scene.table[9 * 4], 4, part.begin());
	std::fill_n(&scene.table[9 * 4], 4, 0.0f);
	std::vector<double> seen;
	for (const float f : { 0.1f, 0.3f, 0.5f, 0.7f, 0.9f }) {
		double rgb[3];
		optics_truth(scene, static_cast<int>(s * sx(plate->x + f * plate->w)), static_cast<int>(s * sy(plate->y + 0.5f * plate->h)), rgb);
		seen.push_back(0.2126 * rgb[0] + 0.7152 * rgb[1] + 0.0722 * rgb[2]);
	}
	std::copy(part.begin(), part.end(), &scene.table[9 * 4]);
	std::nth_element(seen.begin(), seen.begin() + static_cast<std::ptrdiff_t>(seen.size() / 2), seen.end()); // (what stands on it, past)
	fixed_radiance = seen[seen.size() / 2];
	fixed_key = key;
}

auto Ui::Impl::fixed_room(const OpticsRoom &screen_1x, const std::vector<OpticsBody> &bodies) -> OpticsRoom {
	// (Stage 621, GAME_SPEC §12.3 "A view's change resamples the settled pixels"; the user: no artefact while the view moves,
	// whatever is static drawn at the view now) the room at 1x a view in motion draws past what any view has shown: the
	// screen's own wall at 1x (its ruling), and over it what of the room never moves, the bench's plate (the floor), flat
	// at its radiance as the pass shows it (plate_read)
	OpticsRoom out = screen_1x;
	out.screen.reset();
	const float s = pass_scale;
	const auto plate = std::find_if(bodies.begin(), bodies.end(), [&](const OpticsBody &b) { return b.id == std::hash<std::string>{}("bench/floor"); });
	if (plate == bodies.end()) {
		return out;
	}
	if (fixed_radiance < 0.0) {
		return out;
	}
	const View at1 = view_whole(VIEW_ROOM);
	const auto qx = [&](float x) { return std::ceil(s * screen_x(at1, VIEW_ROOM, x) - 0.5f); };
	const auto qy = [&](float y) { return std::ceil(s * screen_y(at1, VIEW_ROOM, y) - 0.5f); };
	const float left = qx(plate->x), right = qx(plate->x + plate->w), top = qy(plate->y), bottom = qy(plate->y + plate->h);
	if (right > left && bottom > top) {
		out.shapes.push_back(OpticsShape{ left, top, right - left, bottom - top, fixed_radiance });
	}
	return out;
}

// (Stage 547) how much of a support stands now: from what stood when it was last wanted (or no longer), smooth at both ends
double Ui::Impl::Support::share(double now) const {
	const double u = std::clamp((now - since) / UNFOLD_S, 0.0, 1.0), e = u * u * (3.0 - 2.0 * u);
	return from + ((wanted ? 1.0 : 0.0) - from) * e;
}

// (Stage 558) how far up a centrifuge's lid stands now: as a support's share
double Ui::Impl::Lid::share(double now) const {
	const double u = std::clamp((now - since) / LID_S, 0.0, 1.0), e = u * u * (3.0 - 2.0 * u);
	return from + ((open ? 1.0 : 0.0) - from) * e;
}

auto Ui::Impl::lids_follow() -> void {
	std::set<std::string> here;
	for (const ItemView &v : view.items) {
		if (v.kind.find("centrifuge") == std::string::npos) {
			continue;
		}
		here.insert(v.id);
		const auto at = lids.find(v.id);
		if (at == lids.end()) { // (first seen: where it stands)
			lids[v.id] = Lid{ v.spin.lid_open, -1.0e9, v.spin.lid_open ? 1.0 : 0.0 };
		} else if (at->second.open != v.spin.lid_open) { // (turned round half way: back from there)
			at->second = Lid{ v.spin.lid_open, clock, at->second.share(clock) };
		}
	}
	std::erase_if(lids, [&here](const auto &l) { return here.count(l.first) == 0; });
}

// (Stage 644) how much of a screw cap is drawn now: as a lid's share
double Ui::Impl::Cap::share(double now) const {
	const double u = std::clamp((now - since) / CAP_S, 0.0, 1.0), e = u * u * (3.0 - 2.0 * u);
	return from + ((on ? 1.0 : 0.0) - from) * e;
}

auto Ui::Impl::caps_follow() -> void {
	std::set<std::string> here;
	for (int i = 0; i < supply_base && i < static_cast<int>(view.items.size()); ++i) {
		const ItemView &v = view.items[static_cast<size_t>(i)];
		const auto at = caps.find(v.id);
		here.insert(v.id);
		const bool on = cap_on(v);
		if (at == caps.end()) { // (first seen: as it is, on or off, so a cap put on later is put on over CAP_S)
			caps[v.id] = Cap{ on, -1.0e9, on ? 1.0 : 0.0 };
			continue;
		}
		if (at->second.on != on) { // (turned round half way: back from there)
			at->second = Cap{ on, clock, at->second.share(clock) };
		}
	}
	std::erase_if(caps, [&](const auto &c) { return here.count(c.first) == 0; });
}

// (Stage 1623) the radius a balloon's neck is drawn at now, cm
double Ui::Impl::Neck::at(double now) const {
	const double u = std::clamp((now - since) / NECK_S, 0.0, 1.0), e = u * u * (3.0 - 2.0 * u);
	return from_cm + (to_cm - from_cm) * e;
}

auto Ui::Impl::necks_follow() -> void {
	std::set<std::string> here;
	for (int i = 0; i < supply_base && i < static_cast<int>(view.items.size()); ++i) {
		const ItemView &v = view.items[static_cast<size_t>(i)];
		if (v.kind != "balloon" || v.burst) {
			continue;
		}
		here.insert(v.id);
		const double held_cm = balloon_mouth_cm(v);
		const auto at = necks.find(v.id);
		if (at == necks.end()) { // (first seen: as it is, so one put on a mouth later is rolled onto it over NECK_S)
			necks[v.id] = Neck{ held_cm, -1.0e9, held_cm };
		} else if (at->second.to_cm != held_cm) { // (taken off half way: back from there)
			at->second = Neck{ held_cm, clock, at->second.at(clock) };
		}
	}
	std::erase_if(necks, [&](const auto &n) { return here.count(n.first) == 0; });
}

auto Ui::Impl::cap_share(const ItemView &v) const -> float {
	const auto at = caps.find(v.id);
	return at != caps.end() ? static_cast<float>(at->second.share(clock)) : cap_on(v) ? 1.0f : 0.0f;
}

// (Stage 644) a held tube's bucket: its place among the rotor's, across the housing, its top under the housing's
auto Ui::Impl::in_bucket(int index) const -> Rect {
	const ItemView &v = view.items[static_cast<size_t>(index)];
	if (v.place != "held" || v.held_by < 0 || v.held_by >= static_cast<int>(view.items.size())) {
		return Rect{ -10000, -10000, 0, 0 };
	}
	float w = 0, h = 0;
	size_of(v, w, h);
	const Rect housing = housing_of(rect(v.held_by));
	const int places = std::max(1, static_cast<int>(view.items[static_cast<size_t>(v.held_by)].places.size()));
	const float share = (static_cast<float>(std::clamp(v.held_at, 1, places)) - 0.5f) / static_cast<float>(places);
	const float cx = housing.x + housing.w * (0.2f + 0.6f * share);
	return Rect{ cx - w / 2, housing.y + 0.04f * housing.h, w, h };
}

auto Ui::Impl::rotoring_follow() -> void {
	for (int i = 0; i < supply_base && i < static_cast<int>(view.items.size()); ++i) {
		const ItemView &v = view.items[static_cast<size_t>(i)];
		const bool held = v.place == "held" && v.held_by >= 0;
		const auto was = buckets.find(v.id);
		if (held && was == buckets.end()) { // in: from where it was let go (its landing's), or where it stood
			const auto let_go = landings.find(v.id);
			const Rect seen = let_go != landings.end() ? let_go->second.from : rect(i);
			if (seen.x > -9000.0f) {
				rotoring[v.id] = Rotoring{ true, clock, seen, in_bucket(i), let_go != landings.end() ? 0.0f : whole_off(seen), id(v.held_by) };
			}
			landings.erase(v.id);
		} else if (!held && was != buckets.end()) { // out: from its bucket
			rotoring[v.id] = Rotoring{ false, clock, was->second.at, was->second.at, whole_off(was->second.at), was->second.holder };
			landings.erase(v.id);
		}
		if (held) {
			buckets[v.id] = Bucket{ in_bucket(i), id(v.held_by) };
		} else if (was != buckets.end()) {
			buckets.erase(was);
		}
	}
	std::erase_if(rotoring, [this](const auto &r) { return clock - r.second.since >= HAND_S + INTO_S; });
}

auto Ui::Impl::rotored(int index, Rect &at, bool &in_hand, float *off) const -> bool {
	const auto r = index < supply_base ? rotoring.find(id(index)) : rotoring.end();
	if (r == rotoring.end()) {
		return false;
	}
	const Rotoring &o = r->second;
	const ItemView &v = view.items[static_cast<size_t>(index)];
	const Rect bucket = v.place == "held" ? in_bucket(index) : o.bucket;
	// (out of it: the centrifuge it was in, so it comes up as clear over it as it went down)
	const int holder = v.place == "held" && v.held_by >= 0 ? v.held_by : item_index(o.holder);
	// clear over the centrifuge, its lid standing open at the back too: there the hand's layer gives it to the bench's with
	// nothing behind it (a tube's tip in front of the lid showed the wall on the one and the lid on the other, at once)
	const Rect whole = holder >= 0 && holder < supply_base ? rect(holder) : Rect{ bucket.x, bucket.y - 0.04f * bucket.h, bucket.w, bucket.h };
	const Rect over{ bucket.x, std::min(bucket.y, whole.y - bucket.h - 2.0f), bucket.w, bucket.h };
	const auto between = [](const Rect &a, const Rect &b, double u) {
		const float e = static_cast<float>(std::clamp(u, 0.0, 1.0)), f = e * e * (3.0f - 2.0f * e);
		return Rect{ a.x + (b.x - a.x) * f, a.y + (b.y - a.y) * f, a.w + (b.w - a.w) * f, a.h + (b.h - a.h) * f };
	};
	const double t = clock - o.since;
	if (o.in) {
		in_hand = t < HAND_S;
		at = in_hand ? between(o.from, over, t / HAND_S) : between(over, bucket, (t - HAND_S) / INTO_S);
	} else {
		in_hand = t >= INTO_S;
		at = !in_hand ? between(o.bucket, over, t / INTO_S) : between(over, rect(index), (t - INTO_S) / HAND_S);
	}
	// (Stage 1139, Stage 547's rule) its axis off the whole pixel as the way goes across: from where it went to where it
	// comes, as it goes (across only to the mouth going in, only from it coming out; up and down it stays). Snapped to the
	// layout's whole pixel instead, it stepped sideways by one at once, 1 to 3 of the screen's at Stage 679's first view
	if (off != nullptr) {
		const double u = std::clamp(o.in ? t / HAND_S : (t - INTO_S) / HAND_S, 0.0, 1.0), e = u * u * (3.0 - 2.0 * u);
		*off = axis_between(o.from_off, whole_off(o.in ? bucket : rect(index)), e);
	}
	return true;
}

// (Stage 547) the scale what is in hand is drawn at, and when the pointer took it between the panels and the bench
float Ui::Impl::hand_scale() const {
	const double u = std::clamp((clock - hand_since) / HAND_S, 0.0, 1.0), e = u * u * (3.0 - 2.0 * u);
	return static_cast<float>(hand_from + ((hand_viewed ? static_cast<double>(vw.scale) : 1.0) - hand_from) * e);
}

auto Ui::Impl::lands() -> void {
	for (int i = 0; i < supply_base && i < static_cast<int>(view.items.size()); ++i) {
		if (i == drag || (carrying_group() && chosen(i) && view.items[static_cast<size_t>(i)].place == "bench")) {
			const Rect from_r = i == drag ? taken(drawn(i)) : drawn(i); // (Stage 557: from where it is seen)
			float angle = 0.0f, pivot_x = 0.0f, pivot_y = 0.0f;
			// (Stage 646: lifted out of it, let go; Stage 647: held over it, put in it)
			const int in = view.items[static_cast<size_t>(i)].place == "in" ? holder_of(i) : i == drag && hand_held && to >= 0 && to < supply_base ? to : -1;
			Landing &l = landings[id(i)] = Landing{ from_r, clock, turned(i, from_r, angle, pivot_x, pivot_y) ? static_cast<double>(angle) : 0.0, i != drag || lifted, in >= 0 ? id(in) : std::string() };
			if (i == drag && !home_in.empty() && view.items[static_cast<size_t>(i)].place != "in") {
				l.out_of = home_in; // (Stage 1803) not put into the one it was held over: on its way home
			} else if (in >= 0 && i == drag && hand_held && to == in) { // (Stage 768: held over it, put into it, down to its floor)
				const Rect into = drawn(in);
				const double down_cm = static_cast<double>(into.y + into.h - (from_r.y + from_r.h)) / static_cast<double>(glass_px_per_cm());
				l.hand_s = std::max(HAND_S, down_cm / INTO_CM_S);
			}
		}
	}
}

// (Stage 652) on its way down into what it stands in (Stage 646's, set back in it; 647's, held over it), its foot still over
// that one's mouth: not in it yet. As one rising out of it is in it until its foot is over the mouth (Stage 557), one going
// in is in it once its foot is under: traced inside the other while all of it was over it, it was drawn otherwise at once
// (lechatelier 8), and its parts, on the hand's layer, before it (charles 3 and 6)
auto Ui::Impl::over_its_mouth(int index) const -> bool {
	const ItemView &v = view.items[static_cast<size_t>(index)];
	const int in = v.place == "in" ? holder_of(index) : -1;
	const auto at = landings.find(v.id);
	if (in < 0 || in == index || at == landings.end() || let_into(index, at->second)) {
		return false;
	}
	if (at->second.over && clock - at->second.since < HAND_S) {
		return true; // (Stage 1904: the hand's, on its way to over the mouth)
	}
	const Rect r = seen(index);
	return r.y + r.h <= seen(in).y;
}

// (one let go into another vessel is traced inside it from the first; Stage 646: not one still in what it was lifted out of,
// on the frame it is let go, before the lab has it out, nor one set back in it)
auto Ui::Impl::let_into(int index, const Landing &l) const -> bool {
	if (view.items[static_cast<size_t>(index)].place != "in") {
		return false;
	}
	const int in = holder_of(index);
	return l.out_of.empty() || in < 0 || id(in) != l.out_of;
}

auto Ui::Impl::landed(int index, const Rect &r) const -> Rect {
	if (index >= 0 && index == drag) {
		return taken(r); // (Stage 557: taken up, it rises first)
	}
	const auto at = index < supply_base ? landings.find(id(index)) : landings.end();
	if (const int on = at == landings.end() && index < supply_base ? holder_of(index) : -1; on >= 0) { // (Stage 557: with what it stands on)
		Rect stands = drawn(on);
		stands.y += hand_has(on) ? 0.0f : rising(on);
		return goes_with(r, stands, landed(on, stands));
	}
	// (one let go into another vessel is traced inside it from the first; one over the panels is at another scale)
	if (at == landings.end() || let_into(index, at->second) || in_view(r.cx(), r.cy()) != in_view(at->second.from.cx(), at->second.from.cy())) {
		return r;
	}
	if (const int in = at->second.over ? holder_of(index) : -1; in >= 0) { // (Stage 1904)
		const double gone = clock - at->second.since, u1 = std::clamp(gone / HAND_S, 0.0, 1.0), u2 = std::clamp((gone - HAND_S) / (at->second.hand_s - HAND_S), 0.0, 1.0);
		const float aside = static_cast<float>(u1 * u1 * (3.0 - 2.0 * u1)), lowered = static_cast<float>(u2 * u2 * (3.0 - 2.0 * u2));
		const Rect &o = at->second.from;
		const float high = std::min({ o.y, r.y, seen(in).y - r.h - 2.0f }), y = o.y + (high - o.y) * aside;
		return Rect{ o.x + (r.x - o.x) * aside, y + (r.y - y) * lowered, o.w + (r.w - o.w) * aside, o.h + (r.h - o.h) * aside };
	}
	const double u = std::clamp((clock - at->second.since) / at->second.hand_s, 0.0, 1.0);
	const float left = static_cast<float>(1.0 - u * u * (3.0 - 2.0 * u));
	const Rect &f = at->second.from;
	// (Stage 557) to above where it stands first, and then down: by no more than it has come, for one hardly moved
	const double v = std::clamp((clock - at->second.since - at->second.hand_s - at->second.waits_s) / DOWN_S, 0.0, 1.0);
	const float above = !at->second.by_hand || glass_of(view.items[static_cast<size_t>(index)]) == nullptr ? 0.0f
																												   : std::min(0.5f * r.w, static_cast<float>(chem::portable::hypot(f.x - r.x, f.y - r.y))) * static_cast<float>(1.0 - v * v * (3.0 - 2.0 * v));
	const float y = r.y - above;
	return Rect{ r.x + (f.x - r.x) * left, y + (f.y - y) * left, r.w + (f.w - r.w) * left, r.h + (f.h - r.h) * left };
}

// What is let go stays the hand's, over the panels and before what stands on the bench, until it stands in its place (Stage 547:
// where a part of it was past the view's edge, which the bench's layer ends at, and that part was gone at once; Stage 557: all
// the way, for a vessel let go over an instrument was behind its case at once, and an instrument let go low behind the bench's
// edge). It stands on an instrument, or on the bench, with nothing of it behind either: there the layer is told by nothing
auto Ui::Impl::nearer_eye(int index, const Rect &r) const -> bool {
	const ItemView &it = view.items[static_cast<size_t>(index)];
	return hand_has(index) || (alongside.on && index == alongside.drag) || (it.place == "bench" && it.pours_into >= 0 && !it.inverted) || lands_in_hand(index, r);
}

auto Ui::Impl::lands_in_hand(int index, const Rect &r) const -> bool {
	const auto at = index < supply_base ? landings.find(id(index)) : landings.end();
	if (const int on = at == landings.end() && index < supply_base ? holder_of(index) : -1; on >= 0) {
		return lands_in_hand(on, r);
	}
	// (Stage 652) one on its way down into what it stands in is the hand's while its foot is over that one's mouth, and in
	// it from there, all of it: its glass and its parts on one layer
	if (at != landings.end() && view.items[static_cast<size_t>(index)].place == "in") {
		return over_its_mouth(index);
	}
	if (at == landings.end() || !at->second.by_hand || !in_view(r.cx(), r.cy())) {
		return false;
	}
	if (clock - at->second.since < at->second.hand_s + at->second.waits_s) {
		return true;
	}
	// (Stage 547) and while a part of it is past the view's edge: the bench's layer ends there, and that part was gone at once
	// (not where its place itself is: there it is cut as it comes down from above, not when it stands)
	const float over = 24.0f * px_scale() * vw.scale; // (its cap, its stopcock, its handle: over its own rectangle)
	const auto past = [&](const Rect &at, float more) {
		const Rect seen_at = on_view(at);
		return seen_at.x - more < VIEWED.x || seen_at.y - more < VIEWED.y || seen_at.x + seen_at.w + more > VIEWED.x + VIEWED.w || seen_at.y + seen_at.h + more > VIEWED.y + VIEWED.h;
	};
	Rect place = drawn(index);
	place.y += rising(index);
	return past(r, over) && !past(place, over);
}

auto Ui::Impl::axis_off(int index) const -> float {
	const ItemView &v = view.items[static_cast<size_t>(index)];
	if (index >= supply_base || v.place == "cabinet" || v.place == "outbox" || v.place == "trash") {
		return 0.0f;
	}
	const auto at = index == drag ? landings.end() : landings.find(id(index));
	const double u = std::clamp((clock - (at == landings.end() ? taken_at : at->second.since)) / HAND_S, 0.0, 1.0), e = u * u * (3.0 - 2.0 * u);
	const float rest = whole_off(rect(index)); // (taken up: from its place's; let go: none, from the hand, to its place's)
	return at == landings.end() ? axis_between(rest, 0.0f, e) : axis_between(0.0f, rest, e);
}

double Ui::Impl::Nearness::share(double now) const {
	const double u = std::clamp((now - since) / HAND_S, 0.0, 1.0), e = u * u * (3.0 - 2.0 * u);
	return from + ((up ? 1.0 : 0.0) - from) * e;
}

auto Ui::Impl::lift_need() const -> float {
	if (drag < 0 || drag >= supply_base) {
		return 0.0f;
	}
	if (lifted) {
		return rose; // (Stage 1803: clear already. The lab takes it out of its bath at that moment, and by its new place it would need less: it fell back into the bath)
	}
	const ItemView &v = view.items[static_cast<size_t>(drag)];
	const Rect &r = lift_place;
	if (const int in = v.place == "in" ? holder_of(drag) : -1; in >= 0 && in != drag) {
		return std::max(0.5f * r.w, r.y + r.h - seen(in).y + 4.0f); // (its foot over the mouth of what it stood in)
	}
	// (Stage 1911) tubing that dips in it is laid on the bench and stays: the vessel's floor went up through it, and what of the
	// tube was in the vessel was not drawn until it was clear. It is the hand's at once, the tube behind it
	if (std::any_of(view.tubings.begin(), view.tubings.end(), [this](const TubingView &t) { return !t.stem && (t.a.item == drag || t.b.item == drag); })) {
		return 0.0f;
	}
	return (v.place == "bench" || v.place == "on") && glass_of(v) != nullptr ? 0.5f * r.w : 0.0f; // (glass: on the bench, on a balance)
}

auto Ui::Impl::taken(const Rect &r) const -> Rect {
	const float need = lift_need();
	if (drag < 0 || !(need > 0.0f)) { // (Stage 1803: it rises from the press itself. Followed by the pointer until that had moved 4 px, it then went to its rise at once)
		return r;
	}
	Rect up = lift_place;
	if (!lifted) {
		up.y -= std::min(need, std::max(risen, static_cast<float>(chem::portable::hypot(px - press_x, py - press_y)))); // (Stage 646: no lower than it has been)
		return up;
	}
	up.y -= need;
	const double u = std::clamp((clock - lifted_at) / HAND_S, 0.0, 1.0);
	const float e = static_cast<float>(u * u * (3.0 - 2.0 * u));
	return Rect{ up.x + (r.x - up.x) * e, up.y + (r.y - up.y) * e, up.w + (r.w - up.w) * e, up.h + (r.h - up.h) * e };
}

auto Ui::Impl::seen(int index) const -> Rect {
	Rect r = drawn(index);
	r.y += index >= supply_base || hand_has(index) ? 0.0f : rising(index);
	return index < supply_base ? landed(index, r) : r;
}

auto Ui::Impl::seen_now(int index) const -> Rect {
	return index == drag ? taken(drawn(index)) : seen(index);
}

auto Ui::Impl::behind_hand(int index) const -> float {
	const auto at = index < supply_base ? nearness.find(id(index)) : nearness.end();
	if (at == nearness.end()) {
		return 0.0f;
	}
	double share = at->second.share(clock);
	// (Stage 1752, SM1) one on its way down into a bath that holds it is as far back as the bench by when its foot is at the mouth, where it
	// goes into the vessel's layer: with its depth on a clock of its own it was still in front there, and what stands behind it
	// (a clamp across the bath) was seen through its glass until that frame, and over it from there
	if (const auto goes_in = landings.find(id(index)); goes_in != landings.end() && view.items[static_cast<size_t>(index)].held_cm > 0.0 && over_its_mouth(index)) {
		const Rect now_at = seen(index), &let_go_at = goes_in->second.from;
		const float brim_y = seen(holder_of(index)).y, whole_way = brim_y - (let_go_at.y + let_go_at.h);
		share = std::min(share, whole_way > 0.0f ? std::clamp(static_cast<double>((brim_y - (now_at.y + now_at.h)) / whole_way), 0.0, 1.0) : 0.0);
	}
	return static_cast<float>((1.0 - share) * OpticsRoom().gap_px);
}

auto Ui::Impl::hand_follow() -> void {
	if (drag < 0) {
		lifted = false;
	} else if (const double need = static_cast<double>(lift_need()), gone = chem::portable::hypot(px - press_x, py - press_y); !lifted && (moved || carrying) && gone >= need && (gone > 0.0 || drag >= supply_base || (!fresh_copy.empty() && view.items[static_cast<size_t>(drag)].id == fresh_copy))) {
		// (Stage 557: clear of where it stood, it is the hand's; Stage 588: and moved by it at all: a burner clicked for its
		// valve, under a tripod, came before its gauze at once; Stage 671: a supply taken from the cabinet (its copy, fresh), at its click,
		// as before 588: its change of layer and the hand's ease came in its carry's first frames, torn)
		rose = static_cast<float>(need);
		lifted = true;
		lifted_at = clock;
	} else if (!lifted && (moved || carrying)) {
		risen = std::max(risen, std::min(lift_need(), static_cast<float>(chem::portable::hypot(px - press_x, py - press_y)))); // (Stage 646)
	}
	// (Stage 1904, SM1) one let go into a vessel it was not held over by the panel (an electrode's rod onto its pot) was in its
	// place there in the next frame, from wherever the hand had it: it goes over the mouth, and down from there
	for (int i = 0; i < supply_base && i < static_cast<int>(view.items.size()); ++i) {
		const auto l = i == drag ? landings.end() : landings.find(id(i));
		if (l == landings.end() || l->second.over || !l->second.by_hand || !let_into(i, l->second)) {
			continue;
		}
		const int in = holder_of(i);
		if (in < 0 || in == i) {
			continue;
		}
		const Rect r = drawn(i);
		l->second.out_of = id(in);
		l->second.over = true;
		l->second.hand_s = HAND_S + std::max(HAND_S, static_cast<double>((r.y + r.h - seen(in).y) / glass_px_per_cm()) / INTO_CM_S);
	}
	// (Stage 1897, SM1) poured or tipped out and its vessel set down: as that stood, what was still in the air went behind the
	// glass it falls into, at once. (Stage 1946) So it waits over its place, the hand's still and what falls with it on one
	// layer (Stage 1354), until that has landed, and comes down then. Not for what drips from a standing tip: that has no end
	for (int i = 0; i < supply_base && i < static_cast<int>(view.items.size()); ++i) {
		const ItemView &v = view.items[static_cast<size_t>(i)];
		const auto l = landings.find(v.id);
		if (l == landings.end() || l->second.down || !l->second.by_hand || v.place != "bench") {
			continue;
		}
		const double over_s = clock - l->second.since - l->second.hand_s;
		if (over_s < l->second.waits_s) {
			continue;
		}
		const auto f = flowing.find(v.id);
		const bool in_air = v.drains_to < 0 && v.pours_into < 0 && (!v.aloft.empty() ||
				(f != flowing.end() && std::any_of(f->second.heaped.begin(), f->second.heaped.end(), [this](const Flowing::Heaped &h) { return !h.gained && eased_s(h.at) < TIP_S; })));
		if (in_air) {
			l->second.waits_s = over_s + 1.0e-6; // (the hand's at this frame too)
		} else {
			l->second.down = true;
		}
	}
	std::erase_if(landings, [this](const auto &l) { return clock - l.second.since >= l.second.hand_s + l.second.waits_s + (l.second.by_hand ? DOWN_S : 0.0); });
	for (int i = 0; i < supply_base && i < static_cast<int>(view.items.size()); ++i) {
		const bool up = hand_has(i) || (alongside.on && i == alongside.drag);
		const auto at = nearness.find(id(i));
		if (at == nearness.end()) {
			if (up) {
				nearness[id(i)] = Nearness{ clock, 0.0, true };
			}
		} else if (at->second.up != up) {
			at->second = Nearness{ clock, at->second.share(clock), up };
		} else if (!up && clock - at->second.since >= HAND_S && !landings.contains(id(i))) {
			nearness.erase(at); // (Stage 1616: not while it lands on the hand's layer: there it stands as far back as the bench)
		}
	}
	for (int i = 0; i < supply_base && i < static_cast<int>(view.items.size()); ++i) { // (Stage 557)
		const ItemView &v = view.items[static_cast<size_t>(i)];
		if (stand_kind(v.kind) == nullptr && v.kind != "burner") { // (Stage 1803: a burner too, as what stood over it is put down elsewhere)
			continue;
		}
		if (i == drag || (v.place != "bench" && v.place != "under") || (carrying_group() && chosen(i))) {
			instruments_at.erase(v.id); // (in hand, or off the bench: lands() sees to its way from there)
			continue;
		}
		const Rect now = rect(i);
		const auto was = instruments_at.find(v.id);
		if (was != instruments_at.end() && (was->second.x != now.x || was->second.y != now.y)) {
			landings[v.id] = Landing{ landed(i, was->second), clock, 0.0, false, {} };
		}
		instruments_at[v.id] = now;
	}
	const bool over = in_view(hand_x(), hand_y());
	if (drag >= 0 && over != hand_viewed) {
		hand_from = static_cast<double>(hand_scale());
		hand_viewed = over;
		hand_since = clock;
	}
}

// (Stage 547) which supports are needed now, each with where it stands; one no longer needed folds away from where it
// stood. At the start of every frame, and before the bodies are made: when one began is the clock's, whether or not a
// picture was made then (a play again, with fewer pictures, has them alike)
auto Ui::Impl::supports_follow() -> void {
	const auto floor_of = [&](int i) {
		const ItemView &v = view.items[static_cast<size_t>(i)];
		const Rect f = v.place == "bench" ? foot(v) : rect(i);
		return f.y + f.h;
	};
	const auto wants = [&](const std::string &who, Support now) {
		now.wanted = true;
		now.since = bench_seen ? clock : -1.0e9;
		now.from = bench_seen ? 0.0 : 1.0;
		if (const auto at = supports.find(who); at != supports.end()) {
			const Support &was = at->second;
			const bool still = was.wanted && was.stand == now.stand;
			now.since = still ? was.since : clock;
			now.from = still ? was.from : was.stand == now.stand ? was.share(clock) : 0.0;
		}
		supports[who] = now;
	};
	// what is taken up, rising or in hand, leaves its support where it stood (Stage 557: none follows its rise)
	const auto held_still = [&](int j) { return j == drag || hand_has(j) ? rect(j) : drawn(j); };
	std::set<std::string> needed;
	for (int i = 0; i < static_cast<int>(view.items.size()); ++i) {
		const ItemView &v = view.items[static_cast<size_t>(i)];
		if (v.kind == "burner" && v.under >= 0 && on_bench(v.under)) {
			// a vessel over a burner stands on a wire gauze over a tripod; (Stage 111) a crucible in a pipeclay triangle, its
			// white clay across its sides a third of the way up, in the flame. Either of the two taken in hand leaves the
			// tripod standing (Stage 547) until it is put down elsewhere
			Support s;
			s.crucible = view.items[static_cast<size_t>(v.under)].glassware == "crucible";
			s.holds = view.items[static_cast<size_t>(v.under)].id;
			s.foot = foot(view.items[static_cast<size_t>(v.under)]);
			s.held = held_still(v.under);
			s.under = held_still(i);
			s.ground = s.under.y + s.under.h;
			s.stands = s.crucible ? s.held.y + s.held.h * 0.67f : s.held.y + s.held.h;
			needed.insert(v.id + "/" + s.holds);
			wants(v.id + "/" + s.holds, s);
			continue;
		}
		const bool in_bath = v.place == "in" && v.held_cm > 0.0; // (Stage 1752)
		const int under = v.place == "on" ? v.on : v.inverted ? v.pours_into : in_bath ? item_index(v.stands_in) : -1;
		if (under < 0 || !on_bench(under) || v.kind == "stopper") { // a stopper holds by its friction
			continue;
		}
		// held on a vessel's mouth, or upside down over it: a retort stand beside that vessel, a clamp across
		Support s;
		s.stand = true;
		s.holds = v.id;
		s.held = held_still(i);
		s.under = held_still(under);
		s.ground = floor_of(under);
		s.grip = s.held.y + s.held.h * (v.inverted ? 0.5f : 0.35f);
		if (in_bath) { // over the bath's brim, never through its glass
			s.grip = std::min(s.held.y + s.held.h * 0.1f, s.under.y - 8.0f);
			s.hangs = std::max(s.held.y + 4.0f - s.grip, 0.0f);
		}
		const std::string key = v.id + "/" + view.items[static_cast<size_t>(under)].id;
		needed.insert(key);
		wants(key, s);
	}
	lids_follow();
	caps_follow();
	necks_follow(); // (Stage 1623)
	rotoring_follow();
	bench_seen = true;
	for (auto at = supports.begin(); at != supports.end();) {
		Support &s = at->second;
		if (s.wanted && needed.count(at->first) == 0) {
			s.from = s.share(clock);
			s.wanted = false;
			s.since = clock;
		}
		at = !s.wanted && s.share(clock) <= 0.0 ? supports.erase(at) : std::next(at);
	}
}

bool Ui::Impl::unfolding() const {
	return (drag >= 0 && clock - taken_at < UNFOLD_S) || !landings.empty() ||
			std::any_of(nearness.begin(), nearness.end(), [this](const auto &n) { return clock - n.second.since < HAND_S; }) || std::any_of(supports.begin(), supports.end(), [this](const auto &s) { return clock - s.second.since < UNFOLD_S; }) ||
			std::any_of(lids.begin(), lids.end(), [this](const auto &l) { return clock - l.second.since < LID_S; }) ||
			std::any_of(caps.begin(), caps.end(), [this](const auto &c) { return clock - c.second.since < CAP_S; }) ||
			std::any_of(necks.begin(), necks.end(), [this](const auto &n) { return clock - n.second.since < NECK_S; }) || !rotoring.empty() || arriving();
}

auto Ui::Impl::compose() -> void {
	if (drawn_frame != frames_made) { // (once a frame: a frame composes more than once, and keeps the screen's bodies between)
		drawn_items.clear();
		drawn_frame = frames_made;
	}
	// (Stage 1087) the drops in the air, placed anew; what the frame stands for of the lab's time, their smear
	const bool records_falls = capture_only.empty(); // (not while a supply's picture is composed alone)
	if (records_falls) {
		falls.clear();
		if (fall_frame != frames_made) {
			const double now = seconds_of_ticks(view.ticks) + ahead_s();
			fall_exposure = fall_clock >= 0.0 ? std::clamp(now - fall_clock, 0.0, 1.0 / 30.0) : 0.0;
			fall_clock = now;
			fall_frame = frames_made;
			std::erase_if(fall_first, [&](const auto &f) { return frames_made - f.second.second > 60; }); // (landed a second since)
		}
	}
	// (Stage 902) a crack seen at the screen's first look was made before it (a lab opened or loaded so): drawn whole
	const bool cracks_known = cracks_looked;
	cracks_looked = true;
	// What is in hand is a layer of its own, nearer the eye (GAME_SPEC §12.3): the item being carried, and
	// those of a selection carried with it. What stands behind it is seen through it. An item pressed and
	// not yet moved still stands.
	//
	// Everything that takes space is a body of the pass (Stage 22): a vessel and a balloon by what they hold; a
	// burner, its flame, a condenser's outlet, a signal part on the bench (its face, its lamp, its port), a
	// wire and a rig as things of the lab, each a shape of a surface and a light. A part in an open circuit
	// is the circuit panel's drawing, not the bench's.
	hand_follow();
	supports_follow();
	std::vector<OpticsBody> bodies;
	std::vector<int> vessel_body(view.items.size(), -1); // (Stage 83) each item's vessel body, where it has one
	// (Stage 616, TDD 380's open item) a flame's plume and its vessel's merged: each flame's heat and what stands over it,
	// each vessel's outside, by its body
	struct FlameHeat {
		size_t body;
		int over;
		shimmer::Heat heat;
		const flame_field::Field *field;
		const flame_field::Look *look;
	};
	std::vector<FlameHeat> flame_heats;
	std::map<size_t, shimmer::Wall> vessel_walls;
	std::map<size_t, shimmer::Mouth> vessel_mouths; // (Stage 706) what each one's open mouth sends, by its body
	std::vector<std::pair<size_t, std::string>> body_who; // (Stage 783) a body made by `thing` and its item
	gas_emitters.clear(); // (Stage 813)
	const auto thing = [&](const std::string &who, const char *role, OpticsBody::Shape shape, Rect r, float size, const char *surface, const char *light, bool in_hand) {
		OpticsBody b;
		b.shape = shape;
		b.x = r.x;
		b.y = r.y;
		b.w = r.w;
		b.h = r.h;
		b.size = size;
		b.surface = surface;
		b.light = light;
		b.layer = in_hand ? 1 : 0;
		b.id = std::hash<std::string>{}(who + "/" + role);
		bodies.push_back(b);
		body_who.emplace_back(bodies.size() - 1, who); // (Stage 783) whose it is
		return bodies.size() - 1;
	};
	const auto bar = [&](const std::string &who, const char *role, float x0, float y0, float x1, float y1, float width, const char *surface, bool in_hand) {
		const size_t k = thing(who, role, OpticsBody::Bar, Rect{}, width, surface, nullptr, in_hand);
		bodies[k].x0 = x0;
		bodies[k].y0 = y0;
		bodies[k].x1 = x1;
		bodies[k].y1 = y1;
	};
	// (Stage 313, GAME_SPEC §12.5 A flame's fields) a lit burner's flame: its field at its parameter (made again only
	// where that moved), as one body over its box (Stage 648: its channels its parts, up to three, where they were each a
	// body): its inner cone and its mantle by their emitters, its soot by heat (Kirchhoff's: it darkens what is behind it
	// as it glows); its hot gas the mantle's long-wave, its soot the soot's. Each channel at its look's light. Its body,
	// its mantle's, is the one returned.
	// (Stage 320, GAME_SPEC §12.5 "Under a floor") under what stands over it, its field at that gap, its box's top there
	// (Stage 588, SM1) a flame as drawn: its level and its light brought toward the lab's by the lab's time since; first
	// seen, as the lab has it. Out, it shrinks as it fades; lit, it grows from the least as it comes
	const auto flame_shown = [&](const std::string &who, const ItemView &v, bool shows) -> const FlameShown & {
		FlameShown &f = flames_shown[who]; // (by who: a supply's box apart from its first copy)
		const double level = v.spirit ? v.burning : v.make.empty() ? v.valve : v.flame_valve; // (what its field is read at: flame_param)
		const int64_t now = view.ticks; // (the view's clock: a frame waits for none of the lab's steps, Stage 512)
		if (shows) {
			f.lit = v;
		}
		if (f.at < 0 || now < f.at) {
			f.level = shows ? level : 0.0;
			f.air = v.air;
			f.on = shows ? 1.0 : 0.0;
			f.celsius = v.flame_c;
			f.screen_s = clock;
			f.at = now;
			f.shows = shows;
			return f;
		}
		if (f.shows != shows) { // (Stage 664, SM1: lit or put out since it was last drawn: it goes from here, none of the lab's time
			f.shows = shows; // before counted: a monitor's burner lit again within a step came a quarter lit in that frame)
			f.screen_s = clock;
			f.at = now;
			return f;
		}
		const double d = static_cast<double>(now - f.at) / static_cast<double>(TICKS_PER_SECOND) / FLAME_S, toward = shows ? level : 0.0;
		f.at = now;
		if (shows) { // (Stage 1014: unseen till now, the lab's; then toward it)
			const double most = std::max(0.0, clock - f.screen_s) * FLAME_EASE_K;
			f.celsius = f.on > 0.0 ? f.celsius + std::clamp(v.flame_c - f.celsius, -most, most) : v.flame_c;
			// (Stage 1931, SM1) its air comes to the lab's as its level does: a collar opened took it from sooty to blue at once
			f.air = !(f.on > 0.0) ? v.air : f.air < v.air ? std::min(v.air, f.air + d) : std::max(v.air, f.air - d);
		}
		f.on = shows ? std::min(1.0, f.on + d) : std::max(0.0, f.on - d);
		f.screen_s = clock;
		f.level = f.level < toward ? std::min(toward, f.level + d) : std::max(toward, f.level - d);
		return f;
	};
	const auto flame_bodies = [&](const std::string &who, const ItemView &v, const Rect &r, bool in_hand, double gap, double over_m, int over, int under, double fade = 1.0) -> size_t {
		const flame_field::Look &look = flame_field::look(flame_kind(v));
		FlameField &held = flame_fields[v.id];
		const flame_field::Point param = flame_param(v);
		if (!(held.param == param) || held.gap != gap || held.over != under || held.hash == 0) {
			const flame_field::Kind *k = flame_field::kind(flame_kind(v));
			held.field = k != nullptr ? flame_field::at(*k, param, gap, under) : flame_field::Field{}; // (Stage 648: under what stands over it)
			held.param = param;
			held.gap = gap;
			held.over = under;
			uint64_t h = 1469598103934665603ULL ^ static_cast<uint64_t>(v.spirit);
			const auto mix = [&h](double x) {
				unsigned char bits[sizeof x];
				std::memcpy(bits, &x, sizeof x);
				for (const unsigned char c : bits) {
					h = (h ^ c) * 1099511628211ULL;
				}
			};
			mix(param.gas);
			mix(gap);
			if (under == flame_field::CRUCIBLE) { // (Stage 648; a gauze's as before)
				mix(1.0);
			}
			if (param.air != param.gas) { // (Stage 523)
				mix(param.air);
			}
			held.hash = h | 1u; // (never nought: nought is none)
			held.moving = false;
			for (const auto &g : held.field.wave) {
				held.moving = held.moving || std::any_of(g.begin(), g.end(), [](float x) { return x != 0.0f; });
			}
		}
		const flame_field::Blend blend = flame_field::blend(flame_kind(v), param); // (Stage 498) what its blue is made of
		const Rect box = flame_rect(r, v, gap, under);
		const double px_m = flame_px_m(r, v), kelvin = v.flame_c + 273.15;
		// (Stage 648, GAME_SPEC §12.5 A flame's fields; the inbox, q359 A) its channels, each at its look's light: its mantle
		// the body's own, its soot and its inner cone its parts (one body, one layer of a pixel's path whatever overlaps it)
		const auto part = [&](int channel, int lwir, const char *row) {
			OpticsBody::FieldPart p;
			const double light = blend.light[static_cast<size_t>(channel)] * px_m * fade; // (Stage 588: as it comes and goes)
			p.channel = channel;
			p.lwir = lwir;
			p.scale = light;
			p.light = channel == flame_field::SOOT ? nullptr : look.emitter[static_cast<size_t>(channel)];
			p.thermal = channel == flame_field::SOOT ? look.emitter[static_cast<size_t>(channel)] : nullptr;
			if (blend.to[static_cast<size_t>(channel)] != nullptr && blend.toward[static_cast<size_t>(channel)] > 0.0) { // (Stage 498)
				p.light_to = blend.to[static_cast<size_t>(channel)];
				p.toward = static_cast<double>(blend.toward[static_cast<size_t>(channel)]);
			}
			p.lwir_row = row;
			p.lwir_factor = lwir >= 0 && light > 0.0 ? look.light[static_cast<size_t>(lwir)] * px_m / light : 1.0;
			return p;
		};
		const OpticsBody::FieldPart own = part(flame_field::MANTLE, flame_field::HOT, "flame_blue");
		const size_t mantle = thing(who, "flame", OpticsBody::Cone, box, 0.0f, nullptr, own.light, in_hand);
		{
			OpticsBody &b = bodies[mantle];
			b.kelvin = kelvin; // its flame's temperature (Stage 46)
			b.field = &held.field.grid;
			b.field_hash = held.hash;
			b.field_channel = own.channel;
			b.field_lwir = own.lwir;
			b.field_scale = own.scale;
			b.light_to = own.light_to;
			b.toward = own.toward;
			b.field_lwir_row = own.lwir_row;
			b.field_lwir_factor = own.lwir_factor;
			// (Stage 314, GAME_SPEC §12.5 "A flame moves") its cycle, and each channel's luminance a unit of its column
			b.field_wave = held.moving ? &held.field.wave : nullptr;
			b.field_hz = flame_field::flicker_hz(flame_kind(v));
			b.field_x = blend.xyz[0]; // (Stage 498: and its hue)
			b.field_weights = blend.xyz[1];
			b.field_z = blend.xyz[2];
			if (held.field.total(flame_field::SOOT) > 0.0) {
				b.field_parts[static_cast<size_t>(b.field_part_count++)] = part(flame_field::SOOT, flame_field::SOOT, "flame_soot");
			}
			if (look.light[flame_field::INNER] > 0.0 && held.field.total(flame_field::INNER) > 0.0) {
				b.field_parts[static_cast<size_t>(b.field_part_count++)] = part(flame_field::INNER, -1, nullptr);
			}
		}
		{
			// (Stage 319, GAME_SPEC §12.5 Heat shimmer) what its shimmer is drawn by, on its first body: the heat its gas
			// carries to the room's air (a spirit burner's the lab's account; a Bunsen's its gas burnt, less its light and
			// the vessel's), its plume rising from the vessel over it as wide as it
			shimmer::Heat heat = v.spirit ? shimmer::Heat{ v.released_w, v.plume_w, 2.0 * flame::spirit().wick_radius, 0.0 } : shimmer::bunsen_heat(flame_param(v), table_of(v.table), v.vessel_w);
			if (v.gas && v.released_w > 0.0) { // (Stage 514) a Bunsen's as the kernel burned it
				heat.released_w = v.released_w;
				heat.plume_w = std::max(v.plume_w, 0.0);
			}
			if (const flame::Bunsen *make = v.spirit || v.make.empty() ? nullptr : flame::gas_burner(v.make)) {
				heat.bore_m = make->bore; // (Stage 595) its plume from its own mouth: a Meker's its head
			}
			heat.vessel_radius_m = gap > 0.0 ? over_m : 0.0;
			heat.released_w *= fade; // (Stage 664, SM1) its heat comes and goes with its light: its plume was there at
			heat.plume_w *= fade; // once as it was lit, and went at once as its fading light ended
			shimmer::Shape shape = shimmer::of(held.field, look, view.room_celsius + 273.15, heat);
			shape.refractivity *= fade; // (Stage 664: and its own hot gas's, in its box, with it)
			bodies[mantle].shimmer = shape.slots();
			if (gap > 0.0 && over >= 0) {
				flame_heats.push_back(FlameHeat{ mantle, over, heat, &held.field, &look }); // (Stage 616: merged below, where its vessel's rises)
			}
		}
		return mantle;
	};
	// (Stage 369, GAME_SPEC §11 Steam over a mouth) a vessel's steam: the cloud over its mouth from what the mouth sends
	// out (lab/cloud.hpp), made again only where its key moved (cloud::rounded: a cloud's pixels keep their history while
	// what is sent moves by less); one Cone over its box, its fog
	// the haze it turns the room's light back by, its puffs at its mouth's frequency
	// (Stage 664, SM1) what a vessel's mouth sends as it is drawn, settled at the frame's time
	const auto settled = [&](const ItemView &v) -> const cloud::Source & {
		CloudField &held = cloud_fields[v.id];
		if (held.at < 0 || view.ticks < held.at) {
			held.settle.reset();
			held.at = view.ticks;
		}
		held.shown = cloud::rounded(held.settle.shown(v.cloud, static_cast<double>(view.ticks - held.at) / static_cast<double>(TICKS_PER_SECOND)));
		held.at = view.ticks;
		return held.shown;
	};
	// (Stage 721, GAME_SPEC §12.5 A mouth's gas) a heavy gas's landing `fall_m` under where its plume begins, its layer
	// stepped to the frame's time: S_GROUND's (its row `ground_y`, its layer's radius, depth (half widths) and deficit,
	// as drawn); none where it does not land on the bench (`spreads` false: only its row, where it falls in)
	const auto ground_of = [&](const ItemView &v, const shimmer::Wall &w, const shimmer::Mouth &m, float ground_y, double fall_m, bool spreads) {
		CloudField &held = cloud_fields[v.id];
		const double dt = held.pool_at >= 0 && view.ticks >= held.pool_at ? static_cast<double>(view.ticks - held.pool_at) / static_cast<double>(TICKS_PER_SECOND) : 0.0;
		if (held.pool_at < 0 || view.ticks < held.pool_at) {
			held.pool = shimmer::Pool{};
		}
		held.pool_at = view.ticks;
		shimmer::spread(held.pool, spreads ? shimmer::landing_of(w, view.room_celsius + 273.15, m, fall_m) : shimmer::Landing{}, dt);
		std::array<double, 4> g{ static_cast<double>(ground_y), 0.0, 0.0, 0.0 };
		if (spreads && held.pool.any()) {
			g[1] = held.pool.radius_m / w.half_width_m;
			g[2] = held.pool.depth_m() / w.half_width_m;
			g[3] = held.pool.delta() * held.pool.shown;
		}
		return g;
	};
	const auto cloud_bodies = [&](const std::string &who, const ItemView &v, const Rect &r, float ks, bool in_hand) {
		CloudField &held = cloud_fields[v.id];
		const cloud::Source src = settled(v);
		const uint64_t h = cloud::key(src);
		if (held.key != h) {
			held.cloud = cloud::make(src, std::hash<std::string>{}(v.id));
			held.key = h;
			held.moving = false;
			for (const auto &g : held.cloud.field.wave) {
				held.moving = held.moving || std::any_of(g.begin(), g.end(), [](float x) { return x != 0.0f; });
			}
		}
		if (held.cloud.empty()) {
			return;
		}
		const float px_m = ks * GLASS_PX_PER_CM * 100.0f;
		const float wide = static_cast<float>(held.cloud.field.half_width_m) * px_m, high = static_cast<float>(held.cloud.field.height_m) * px_m;
		const Rect box{ r.cx() - wide, r.y - high, 2.0f * wide, high };
		const auto field_body = [&](const char *name, int channel, double scale) -> OpticsBody & {
			OpticsBody &b = bodies[thing(who, name, OpticsBody::Cone, box, 0.0f, nullptr, nullptr, in_hand)];
			b.field = &held.cloud.field.grid;
			b.field_hash = held.key;
			b.field_channel = channel;
			b.field_lwir = -1;
			b.field_scale = scale;
			b.field_wave = held.moving ? &held.cloud.field.wave : nullptr;
			b.field_hz = held.cloud.hz;
			b.field_weights[static_cast<size_t>(channel)] = 1.0f;
			b.field_cloud = true;
			b.field_foot = held.cloud.foot;
			return b;
		};
		if (held.cloud.fog) {
			field_body("steam", flame_field::INNER, 1.0).scatter = "fog";
		}
		// (Stage 382, GAME_SPEC §11 A coloured gas) its tint: a second body over the same box and field, its channel the
		// column of what rises, what it takes from the light its set's gas row
		if (!held.cloud.absorb.empty()) {
			field_body("vapour", flame_field::MANTLE, held.cloud.absorb_most).field_absorb = &held.cloud.absorb;
		}
	};
	// a signal part's bodies (Stage 22): its face (its kind's colour), a timer's strip of the time left (`left`, a share; under
	// nought: none), its lamp, its signal port and its sensing port where it has them; (Stage 246) the bench's and the
	// cabinet's boxes alike
	const auto part_bodies = [&](const std::string &who, const std::string &kind, const Rect &r, float ks, bool ringing, bool lit, double left, const Rect *port, const Rect *sense,
									 bool in_hand) {
		thing(who, "face", OpticsBody::Slab, r, 4.0f * ks, face_of(kind), nullptr, in_hand);
		if (left >= 0.0) {
			// its time left: a strip of light along its foot, as long as the share of its time that is left
			const Rect strip{ r.x + 5 * ks, r.y + r.h - 9 * ks, r.w - 10 * ks, 4 * ks };
			thing(who, "strip", OpticsBody::Slab, strip, 2.0f * ks, "lamp_glass", nullptr, in_hand);
			if (left > 0.0) {
				thing(who, "time", OpticsBody::Slab, Rect{ strip.x, strip.y, strip.w * static_cast<float>(std::min(left, 1.0)), strip.h }, 2.0f * ks, "lamp_glass", "lamp_green", in_hand);
			}
		}
		thing(who, "lamp", OpticsBody::Slab, Rect{ r.x + r.w - 12 * ks, r.y + 4 * ks, 8 * ks, 8 * ks }, 4.0f * ks, "lamp_glass", ringing ? "lamp_amber" : lit ? "lamp_green" : nullptr, in_hand);
		if (port != nullptr) {
			thing(who, "port", OpticsBody::Slab, Rect{ port->cx() - 5 * ks, port->cy() - 5 * ks, 10 * ks, 10 * ks }, 5.0f * ks, "wire", nullptr, in_hand);
		}
		if (sense != nullptr) {
			thing(who, "sense port", OpticsBody::Slab, Rect{ sense->cx() - 4 * ks, sense->cy() - 4 * ks, 8 * ks, 8 * ks }, 4.0f * ks, "sense", nullptr, in_hand);
		}
	};
	const KindBody::Thing thing_of = thing; // (Stage 183) what a kind's entry makes its body with
	const KindBody::Bar bar_of = bar;
	bool behind_alone = false; // (Stage 1901) what of an item is behind the vessels, given before them
	const auto add = [&](int i, const Rect &r, bool in_hand) {
		const ItemView &v = view.items[static_cast<size_t>(i)];
		// (Stage 134) what is drawn on it at its own scale: the bench's, and the share of its size it is drawn at (in
		// the cabinet's box, as small as fits it; 1 on the bench)
		float sized_w = 0.0f, sized_h = 0.0f;
		size_of(v, sized_w, sized_h);
		const float fit = !is_part_kind(v.kind) && sized_h > 0.0f ? r.h / sized_h : 1.0f, ks = fit * px_scale();
		const std::string who = i >= supply_base ? std::string(supply_name(v.id)) : v.id; // (Stage 61: a supply's box apart from its first copy)
		if (v.kind == "stopper") { // rubber (Stage 28), opaque, lit by the room; (Stage 111) a lid, white porcelain
			thing(who, "body", OpticsBody::Slab, r, (v.lid_mm > 0.0 ? 2.0f : 4.0f) * ks, v.lid_mm > 0.0 ? "ground_glass" : "rubber", nullptr, in_hand);
		} else if (v.kind == "vessel" || v.kind == "balloon") {
			OpticsBody body{ i < supply_base ? &drawn_item(v) : &v, r.x, r.y, r.w, r.h }; // (Stage 265: what it holds at the frame's time)
			body.layer = in_hand ? 1 : 0; // (Stage 83: standing in a vessel, in it: on its layer, linked below)
			vessel_body[static_cast<size_t>(i)] = static_cast<int>(bodies.size());
			body.named = i >= supply_base ? supply_name(v.id) : nullptr; // (Stage 61: a supply's box is not its first copy)
			body.flipped = v.inverted && v.pours_into >= 0; // upside down (Stage 27)
			// (Stage 1429) a balloon on the bench is shaped; a supply's box keeps its ball until its picture is captured (Stage 61)
			if (v.kind == "balloon" && i < supply_base && (body.shaped = balloon_shape(*body.item)) != nullptr) {
				body.flipped = true; // (Stage 1429) its rubber a vessel upside down: its base its top, its brim its neck
			}
			if (int side = 1; turn_drawn(i, r, body.angle, body.pivot_x, body.pivot_y, side)) { // pouring by hand: about its lip (Stage 31)
				body.side = side;
			}
			body.vortex = static_cast<float>(body.item->vortex); // a stirred liquid's (Stage 32), as drawn (Stage 1710)
			if (const glass::Vessel *g = glass_of(v); g != nullptr && i < supply_base && !in_hand && !body.flipped && body.angle == 0.0f && v.outside_k > 0.0) {
				// (Stage 380, GAME_SPEC §12.5 Heat shimmer) its outside as a source of heat: its sides' boundary layer and its
				// plume, from what its rings gave the room's air
				const double rise = std::min(0.05, 0.25 * g->height);
				const shimmer::Wall wall{ g->height * 1e-2, g->widest() * 1e-2, g->radius_outside(rise) * 1e-2, g->radius_outside(g->height - rise) * 1e-2, v.outside_k, v.outside_air_w + v.floor_air_w };
				body.shimmer = shimmer::of_wall(wall, view.room_celsius + 273.15).slots();
				vessel_walls[bodies.size()] = wall; // (Stage 616: its body, pushed below)
			}
			if (v.plume_extinction > 0.0 && !v.plume_rod.empty()) { // (Stage 159) its plume about the rod that makes it
				const int rod = item_index(v.plume_rod);
				if (rod >= 0 && rod < supply_base) {
					body.plume_x = rect(rod).cx();
				}
			}
			const size_t at_body = bodies.size();
			bodies.push_back(body);
			// (Stage 706: or any gas its mouth sends, which its shimmer reads as the cloud's source settles it)
			if (v.kind == "vessel" && i < supply_base && body.angle == 0.0f && !body.flipped && (v.cloud.any() || !v.cloud.gases.empty() || cloud_fields.contains(v.id))) {
				cloud_bodies(who, v, r, ks, in_hand); // (Stage 369) its steam
				// (Stage 706, GAME_SPEC §12.5 A mouth's gas) its outside's shimmer with what its mouth sends, at the step as the
				// wall's heat is (not as the cloud settles it: that reads how often the screen was made, and the thread's first
				// frame, made over the first view as well, showed another flask's mouth than the frame without it)
				if (const auto wall = vessel_walls.find(at_body); wall != vessel_walls.end()) {
					const shimmer::Mouth mouth = shimmer::mouth_of(cloud::rounded(v.cloud)); // (at the step: Stage 706's fix)
					if (mouth.any() || cloud_fields[v.id].pool.any()) {
						vessel_mouths[at_body] = mouth;
						const shimmer::Shape shape = shimmer::of_wall(wall->second, view.room_celsius + 273.15, mouth);
						bodies[at_body].shimmer = (pref_gas_aid ? shape.aided() : shape).slots();
						bodies[at_body].shimmer_tint = pref_gas_aid ? shape.tint : std::array<double, 4>{};
						// (Stage 721) standing on the bench, its heavy gas's layer about its foot
						bodies[at_body].shimmer_ground = ground_of(v, wall->second, mouth, r.y + r.h, 0.0, v.place == "bench");
						// (Stage 813, T-SMELL-6) and the plumes' reader's: where its mouth is, what it sends, its pool
						const float px_m = ks * GLASS_PX_PER_CM * 100.0f;
						const double room_k = view.room_celsius + 273.15, cp = plume::constants().cp;
						const cloud::Source &sent = cloud_fields[v.id].shown;
						CloudField &held = cloud_fields[v.id];
						gas_share::Emitter e;
						e.x = r.cx() / px_m;
						e.y = -r.y / px_m;
						e.radius_m = mouth.radius_m;
						e.out_m3_s = mouth.out_m3_s;
						e.plume_w = wall->second.convective_w + mouth.heat_w - mouth.heavy_kg_s * cp * room_k;
						e.room_k = room_k;
						e.foot_x = e.pool_x = e.x;
						e.foot_y = -(r.y + r.h) / px_m;
						e.foot_radius_m = wall->second.foot_m;
						e.floor_y = v.place == "bench" ? e.foot_y : e.foot_y - 1.0;
						for (const cloud::Source::Gas &g : sent.gases) {
							if (g.x_top != g.x_room) {
								e.excess.emplace_back(g.species, g.x_top - g.x_room);
							}
						}
						if (shimmer::landing_of(wall->second, room_k, mouth, 0.0).q_m3_s > 0.0) {
							held.pool_excess = e.excess; // (what lands now: its mouth's)
						}
						if (held.pool.any()) {
							e.pool_radius_m = held.pool.radius_m;
							e.pool_depth_m = held.pool.depth_m();
							e.pool_share = held.pool.share();
							e.pool_excess = held.pool_excess;
						}
						gas_emitters.push_back(std::move(e));
						gas_px_m = px_m;
					}
				}
			}
			// (Stage 721, GAME_SPEC §12.5 A mouth's gas) tipped, what its mouth sends leaves over its rim: a heavy gas over
			// its lip, falling from there to what it is poured into; a light one from its rim's highest point, rising
			if (const glass::Vessel *g = glass_of(v); g != nullptr && v.kind == "vessel" && i < supply_base && body.angle != 0.0f && !body.flipped && (!v.cloud.gases.empty() || cloud_fields.contains(v.id))) {
				const shimmer::Mouth mouth = shimmer::mouth_of(settled(v));
				const double room_k = view.room_celsius + 273.15;
				const double heavy = mouth.heavy_kg_s - mouth.heat_w / (1005.0 * room_k);
				if (mouth.any() && heavy != 0.0) {
					const float px_m = ks * GLASS_PX_PER_CM * 100.0f;
					// (its outflow over the lip half its mouth's height as it is tipped, Linden's: as wide as half that)
					const double half_m = std::max(0.5 * (mouth.radius_m > 0.0 ? mouth.radius_m : g->widest() * 1e-2) * std::fabs(chem::portable::sin(static_cast<double>(body.angle))), 2e-3);
					const shimmer::Wall lip{ 1e-3, half_m, half_m, half_m, room_k, 0.0 };
					shimmer::Shape shape = shimmer::of_wall(lip, room_k, mouth);
					if (shape.half_width_m > 0.0) {
						shape.side_delta = shape.side_growth = 0.0; // (no wall: no sides' layer, its plume whole from the lip)
						const float c = static_cast<float>(chem::portable::cos(static_cast<double>(body.angle))), sn = static_cast<float>(chem::portable::sin(static_cast<double>(body.angle)));
						const auto turned_at = [&](float x, float y) { return std::array<float, 2>{ body.pivot_x + (x - body.pivot_x) * c - (y - body.pivot_y) * sn, body.pivot_y + (x - body.pivot_x) * sn + (y - body.pivot_y) * c }; };
						// (the rim's other end as tipped: the higher of its two turns is the one it has)
						const float far_x = r.cx() - static_cast<float>(body.side) * 0.5f * r.w;
						std::array<float, 2> top = turned_at(far_x, r.y);
						const float hw = static_cast<float>(half_m) * px_m, hh = 1e-3f * px_m;
						const float x = heavy > 0.0 ? body.pivot_x + static_cast<float>(body.side) * hw : top[0], y = heavy > 0.0 ? body.pivot_y : top[1];
						OpticsBody &b = bodies[at_body];
						b.shimmer = (pref_gas_aid ? shape.aided() : shape).slots();
						b.shimmer_box = { x - hw, y - hh, 2.0f * hw, hh };
						b.shimmer_tint = pref_gas_aid ? shape.tint : std::array<double, 4>{};
						// (into what it is poured into: to its mouth)
						const int into = v.pours_into;
						if (heavy > 0.0 && into >= 0 && into < static_cast<int>(view.items.size())) {
							b.shimmer_ground = ground_of(v, lip, mouth, seen(into).y, 0.0, false);
						}
					}
				}
			}
			const glass::Vessel *made = glass_of(v);
			// (Stage 644) a cap as it is put on or taken off: grown from nothing about where it sits, coming to it from beyond
			const float capped = i < supply_base ? cap_share(v) : (v.screwed ? 1.0f : 0.0f);
			const auto cap_at = [capped](Rect c, float away) { return Rect{ c.cx() - 0.5f * c.w * capped, c.y + 0.5f * c.h * (1.0f - capped) + away * (1.0f - capped), c.w * capped, c.h * capped }; };
			if (capped > 0.0f && made != nullptr && made->syringe) { // (Stage 79) a syringe's nozzle capped, at its foot
				thing(who, "cap", OpticsBody::Slab, cap_at(Rect{ r.cx() - 6 * ks, r.y + r.h - 4 * ks, 12 * ks, 9 * ks }, 12 * ks), 3.0f * ks, "cap_plastic", nullptr, in_hand);
			} else if (made != nullptr && made->chamber) {
				// (Stage 101) a bell jar: the rubber stopper in its neck, its glass stopcock's handle over it (along the bore,
				// open; across it, shut); at its plate, its pump's lamp, lit while it runs
				const float mouth = mouth_px(i) * fit + 4 * ks;
				thing(who, "stopper", OpticsBody::Slab, Rect{ r.cx() - mouth / 2, r.y - 6 * ks, mouth, 14 * ks }, 4.0f * ks, "rubber", nullptr, in_hand);
				thing(who, "stopcock", OpticsBody::Slab, v.screwed ? Rect{ r.cx() - 10 * ks, r.y - 13 * ks, 20 * ks, 5 * ks } : Rect{ r.cx() - 2.5f * ks, r.y - 22 * ks, 5 * ks, 16 * ks }, 3.0f * ks, "ground_glass", nullptr, in_hand);
				thing(who, "lamp", OpticsBody::Slab, Rect{ r.x + r.w - 14 * ks, r.y + r.h - 14 * ks, 8 * ks, 8 * ks }, 4.0f * ks, "lamp_glass", v.pumping ? "lamp_green" : nullptr, in_hand);
			} else if (capped > 0.0f && (made == nullptr || !made->syringe)) { // its screw cap on (Stage 28)
				const float mouth = mouth_px(i) * fit + 8 * ks;
				thing(who, "cap", OpticsBody::Slab, cap_at(Rect{ r.cx() - mouth / 2, r.y - 8 * ks, mouth, 12 * ks }, -16 * ks), 3.0f * ks, "cap_plastic", nullptr, in_hand);
			}
			if (made != nullptr && made->syringe && !body.flipped && body.angle == 0.0f) {
				// (Stage 79) its plunger: a rod of ground glass in its bore from the gas's top up out of the barrel, its
				// handle across its top
				const float px_cm = r.h / static_cast<float>(made->height);
				// (Stage 347) drawn where its scale reads to what moves it a 64th of a pixel, as what lies in a vessel is
				// drawn (Stage 33): riding its gas as it warms (Charles' law), it crept 1/400 of a pixel at every step of the
				// lab, and every pixel through it was traced again at every step
				const double grain = 64.0 * static_cast<double>(px_cm) / made->plunger_area();
				const double ml = grain > 0.0 ? std::round(plunger_shown(v) * grain) / grain : plunger_shown(v); // (Stage 1892)
				const float face = plunger_face(r, *made, ml), bore = static_cast<float>(0.5 * made->diameter - made->wall) * 2.0f * px_cm;
				const Rect handle = handle_of(r, *made, ml);
				thing(who, "plunger", OpticsBody::Slab, Rect{ r.cx() - bore / 2 + 0.5f, handle.y + handle.h, bore - 1.0f, face - handle.y - handle.h }, 3.0f * ks, "ground_glass", nullptr, in_hand);
				thing(who, "handle", OpticsBody::Slab, handle, 3.0f * ks, "ground_glass", nullptr, in_hand);
			}
			if (v.condenser) {
				bar(who, "outlet", r.x + r.w, r.y + r.h - 10 * ks, r.x + r.w + 26 * ks, r.y + r.h + 14 * ks, 2.0f * ks, "outlet_glass", in_hand);
			}
			if (const glass::Vessel *g = glass_of(v); g != nullptr && (g->outlet || g->mark) && !body.flipped && body.angle == 0.0f) {
				// (Stage 52) a burette's stopcock, a key across it; a mark etched round its neck, at its true volume
				const float px_cm = r.h / static_cast<float>(g->height);
				if (g->stopcock()) {
					// (Stage 569: a separating funnel's under its floor, its key as long as a burette's)
					const float y = r.y + r.h - static_cast<float>(g->tap > 0.0 ? 0.5 * (g->stem + g->tap) : 0.1 + 0.075 * g->height) * px_cm;
					const float key = g->tap > 0.0 ? 6.5f * px_cm : 5.0f * r.w;
					thing(who, "stopcock", OpticsBody::Slab, Rect{ r.cx() - 0.5f * key, y - 3.0f * ks, key, 6.0f * ks }, 2.0f * ks, "cap_plastic", nullptr, in_hand);
				}
			}
			// (Stage 345, 425) strokes in a vessel's own frame (cm) where the screen puts them, as it stands, is carried or is
			// turned: a print's, and the box they take
			const auto place_print = [&](OpticsPrint &print, const std::vector<print::Stroke> &cm, double px_cm) -> Rect {
				const bool turn = body.flipped || body.angle != 0.0f;
				const double a = body.flipped ? M_PI : static_cast<double>(body.angle), c = chem::portable::cos(a), sn = chem::portable::sin(a);
				const double pivot_x = body.flipped ? static_cast<double>(r.cx()) : static_cast<double>(body.pivot_x), pivot_y = body.flipped ? static_cast<double>(r.cy()) : static_cast<double>(body.pivot_y);
				const auto seen = [&](double x, double y, float &sx, float &sy) {
					const double ux = static_cast<double>(r.cx()) + x * px_cm, uy = static_cast<double>(r.y + r.h) - y * px_cm;
					sx = static_cast<float>(turn ? pivot_x + (ux - pivot_x) * c - (uy - pivot_y) * sn : ux);
					sy = static_cast<float>(turn ? pivot_y + (ux - pivot_x) * sn + (uy - pivot_y) * c : uy);
				};
				print.strokes.clear();
				float lo_x = 1e30f, lo_y = 1e30f, hi_x = -1e30f, hi_y = -1e30f;
				for (const print::Stroke &st : cm) {
					std::array<float, 8> at{};
					seen(st.x0, st.y0, at[0], at[1]);
					seen(st.x1, st.y1, at[2], at[3]);
					at[4] = static_cast<float>(st.half * px_cm);
					// (Stage 584) its face's normal as the screen has it (y down), turned with the vessel
					at[5] = static_cast<float>(turn ? st.nx * c + st.ny * sn : st.nx);
					at[6] = static_cast<float>(turn ? st.nx * sn - st.ny * c : -st.ny);
					at[7] = static_cast<float>(st.nz);
					lo_x = std::min({ lo_x, at[0] - at[4], at[2] - at[4] });
					lo_y = std::min({ lo_y, at[1] - at[4], at[3] - at[4] });
					hi_x = std::max({ hi_x, at[0] + at[4], at[2] + at[4] });
					hi_y = std::max({ hi_y, at[1] + at[4], at[3] + at[4] });
					print.strokes.push_back(at);
				}
				print.up_x = static_cast<float>(turn ? sn : 0.0);
				print.up_y = static_cast<float>(turn ? -c : -1.0);
				print.hash = std::hash<std::string_view>{}(std::string_view(reinterpret_cast<const char *>(print.strokes.data()), print.strokes.size() * sizeof(std::array<float, 8>)));
				{
					// (Stage 518) and how it looks, wherever its vessel is carried
					const double as[4] = { px_cm, a, turn ? 1.0 : 0.0, body.flipped ? 1.0 : 0.0 };
					const uint64_t sized = std::hash<std::string_view>{}(std::string_view(reinterpret_cast<const char *>(as), sizeof as));
					print.look = (std::hash<std::string_view>{}(std::string_view(reinterpret_cast<const char *>(cm.data()), cm.size() * sizeof(print::Stroke))) ^ (sized * 0x9e3779b97f4a7c15ull)) | 1u;
				}
				return Rect{ lo_x, lo_y, hi_x - lo_x, hi_y - lo_y };
			};
			if (const glass::Vessel *g = glass_of(v); g != nullptr && !g->marks.empty() && !g->print.ink.empty() && g->height > 0.0) {
				// (Stage 345, GAME_SPEC §12.3 A vessel's print) its graduations and their numbers, enamel on the outside of its
				// glass facing the eye, as it stands, is carried or is turned (a mark it is filled to: a ring, at its true volume)
				OpticsPrint &print = prints[who];
				// (Stage 401) made once for its piece and scale: at every frame, a burette's fifty marks and their numbers
				// were most of composing a titration's frame (Stage 345 to 400: redox titration's 0.8 ms to 3 to 4)
				auto made_cm = print_cm.try_emplace({ g, v.print_scale });
				if (made_cm.second) {
					made_cm.first->second = print::strokes(*g, v.print_scale);
				}
				const std::vector<print::Stroke> &cm = made_cm.first->second;
				const Rect box = place_print(print, cm, static_cast<double>(r.h) / g->height);
				if (!print.strokes.empty()) {
					const size_t k = thing(who, "print", OpticsBody::Print, box, 0.0f, g->print.ink.c_str(), nullptr, in_hand);
					bodies[k].print = &print;
				}
			}
			// (Stage 441) a coat's texture (lab/coat.hpp) on the vessel's face as it is drawn: its block placed, its box
			const auto placed_coat = [&](OpticsPrint &coat, const coat::Texture &t, double tall_cm, double above) {
				coat::Placed at;
				const double px_cm = static_cast<double>(r.h) / tall_cm;
				at.axis_x = static_cast<double>(r.cx());
				at.foot_y = static_cast<double>(r.y + r.h);
				at.px_cm = px_cm;
				const double a = body.flipped ? M_PI : static_cast<double>(body.angle);
				at.pivot_x = body.flipped ? static_cast<double>(r.cx()) : static_cast<double>(body.pivot_x);
				at.pivot_y = body.flipped ? static_cast<double>(r.cy()) : static_cast<double>(body.pivot_y);
				at.cos_turn = chem::portable::cos(a);
				at.sin_turn = chem::portable::sin(a);
				coat.strokes.clear();
				// (Stage 441) its liquid's edge is its vessel's surface as drawn (optics_compose writes it): none of its own
				const bool over = above > 0.0 && !body.flipped && body.angle == 0.0f;
				coat.over = over ? (body.named != nullptr ? std::string(body.named) : v.id) : std::string();
				std::vector<float> now = coat::block(t, coat::Placed{});
				now[coat::EDGE] = over ? coat::EDGE_OVER : now[coat::EDGE];
				coat.coat_held = coat::held(coat.coat_held, std::move(now), px_cm * static_cast<double>(vw.scale)); // (Stage 518: each ring drawn as it was until it can be told from that)
				coat.coat = coat.coat_held;
				coat::place_block(coat.coat, at);
				// its box: the face's, as the screen turns it
				// (Stage 518: of the rings it lies on: what flies past the others stands as it grows)
				double widest = 0.0, lies_from = 0.0, lies_to = 0.0;
				(void)coat::heights(coat.coat_held, lies_from, lies_to);
				for (const coat::Ring &ring : t.rings) {
					widest = std::max({ widest, ring.r_from, ring.r_to });
				}
				float lo_x = 1e30f, lo_y = 1e30f, hi_x = -1e30f, hi_y = -1e30f;
				for (const double cx : { -widest, widest }) {
					for (const double cy : { lies_from, lies_to }) {
						const double ux = at.axis_x + cx * px_cm - at.pivot_x, uy = at.foot_y - cy * px_cm - at.pivot_y;
						const float sx = static_cast<float>(at.pivot_x + ux * at.cos_turn - uy * at.sin_turn), sy = static_cast<float>(at.pivot_y + ux * at.sin_turn + uy * at.cos_turn);
						lo_x = std::min(lo_x, sx);
						hi_x = std::max(hi_x, sx);
						lo_y = std::min(lo_y, sy);
						hi_y = std::max(hi_y, sy);
					}
				}
				const Rect box{ lo_x - 1.0f, lo_y - 1.0f, hi_x - lo_x + 2.0f, hi_y - lo_y + 2.0f };
				coat.hash = std::hash<std::string_view>{}(std::string_view(reinterpret_cast<const char *>(coat.coat.data()), coat.coat.size() * sizeof(float)));
				// (Stage 518) and how it looks, wherever its vessel is carried: its block as placed about its foot
				coat::Placed stood = at;
				const bool turn = body.flipped || body.angle != 0.0f;
				stood.axis_x = stood.foot_y = 0.0;
				stood.pivot_x = turn ? at.pivot_x - at.axis_x : 0.0;
				stood.pivot_y = turn ? at.pivot_y - at.foot_y : 0.0;
				std::vector<float> seen = coat.coat_held;
				coat::place_block(seen, stood);
				coat.look = std::hash<std::string_view>{}(std::string_view(reinterpret_cast<const char *>(seen.data()), seen.size() * sizeof(float))) | 1u;
				if (over) {
					coat.coat[coat::EDGE] = static_cast<float>(above); // (the flat mode's)
				}
				return box;
			};
			if (const glass::Vessel *g = glass_of(v); g != nullptr && !v.deposits.empty() && g->height > 0.0) {
				// (Stage 425, GAME_SPEC §11 A vapour on a cold wall) what a vapour left on its wall: each ring's crystals,
				// grown from nothing as its coat grows, on the side of the glass whose gas left them; its own (its id's seed);
				// (Stage 441) a print of each species it holds there, in its own surface, "<species>_deposit"
				// (data/optics/media.json's surfaces); one without a surface not drawn
				std::vector<std::string> kinds;
				for (const ItemView::Deposit &d : v.deposits) {
					if (std::find(kinds.begin(), kinds.end(), d.species) == kinds.end()) {
						kinds.push_back(d.species);
					}
				}
				for (const std::string &species : kinds) {
					const char *ink = interned(species + "_deposit");
					if (chem::optics::surface(ink) == nullptr) {
						continue;
					}
					bool liquid = true;
					for (const ItemView::Deposit &d : v.deposits) {
						liquid = liquid && (d.species != species || d.liquid);
					}
					const bool texture = liquid || walls::hexagonal(species);
					// (Stage 441) a texture a face (its outside's, its inside's: "/in"); crystals of needles, one print
					for (const bool outside : { true, false }) {
						std::vector<print::Coat> coats;
						for (const ItemView::Deposit &d : v.deposits) {
							if (d.species == species && (!texture || d.outside == outside)) {
								coats_of(d, coats);
							}
						}
						if (coats.empty() || (!texture && !outside)) {
							continue;
						}
						const std::string named = "deposit/" + species + (texture && !outside ? "/in" : "");
						OpticsPrint &coat = prints[who + "/" + named];
						coat.own = true;
						Rect box{};
						if (texture) {
							// (Stage 441, lab/coat.hpp) dew's drops, frost's six-armed crystals: a texture the pass makes at each
							// place, on the face as the vessel is drawn; an inside coat's from where its liquid meets the glass
							double above = 0.0;
							// (Stage 1746: the liquid as it is drawn, not the lab's: the scene puts the drawn one's edge here where one is
							// drawn, so at the first moment of a liquid coming in, none drawn yet, the lab's whole one cut the dew off)
							const ItemView &d = *body.item;
							if (!coats.front().outside && d.liquid_ml > 0.0) {
								const double sediment = d.sediment_ml();
								const contents::Lying l = contents::lying(*g, 0.0, std::max(d.condensed_ml - sediment, 0.0) + d.displaced_ml + d.swell_ml, sediment, d.vortex, 1,
										optics_liquid(d.capillary_cm, d.wall_cos, d.dry_cos, false));
								above = l.liquid ? l.liquid_level + std::max({ l.edge_lo.height, l.edge_hi.height, 0.0 }) : 0.0;
							}
							const chem::SpeciesId id = lab_table().find(species);
							const double index = id.index >= 0 ? lab_table().media().refractive_index(id)[589 - 380] : 1.333;
							const coat::Texture t = coat::of(*g, drawn_rings(v, *g), coats, liquid ? coat::Kind::Drops : coat::Kind::Crystals,
									static_cast<uint32_t>(print::seed_of(v.id) ^ (print::seed_of(v.id) >> 32)), above, index, 0.0);
							box = placed_coat(coat, t, g->height, above);
						} else {
							coat.over.clear();
							coat.coat.clear();
							box = place_print(coat, print::deposit(*g, drawn_rings(v, *g), coats, print::seed_of(v.id)), static_cast<double>(r.h) / g->height);
						}
						if (!coat.strokes.empty() || !coat.coat.empty()) {
							const size_t k = thing(who, interned(named), OpticsBody::Print, box, 0.0f, ink, nullptr, in_hand);
							bodies[k].print = &coat;
						}
					}
				}
			}
			if (const glass::Vessel *g = glass_of(v); g != nullptr && v.cracked && v.crack_grown > 0.0 && g->height > 0.0) {
				// (Stage 714, GAME_SPEC §6 "Glass that cracks") its crack, a hairline grown over 0.3 s from where it peaked;
				// (Stage 902, SM1) over the screen's 0.3 s from when the screen first shows it, not the lab's: the lab runs
				// ahead of the screen (a pour's command runs its own time), so the lab's would draw it whole at once
				const double seen = crack_seen.try_emplace(who, cracks_known ? clock : -1.0e9).first->second;
				const double grown = std::clamp((clock - seen) / shock::crack().grows_s, 0.0, 1.0);
				OpticsPrint &line = prints[who + "/crack"];
				line.own = true;
				const Rect box = place_print(line, print::crack(*g, v.crack_cm, std::max(grown, 1e-3), shock::crack().length * 100.0, print::seed_of(v.id)), static_cast<double>(r.h) / g->height);
				if (!line.strokes.empty()) {
					const size_t k = thing(who, "crack", OpticsBody::Print, box, 0.0f, "ground_glass", nullptr, in_hand);
					bodies[k].print = &line;
				}
			}
			if (const glass::Vessel *g = glass_of(v); g != nullptr && !v.soot_mg.empty() && g->height > 0.0) {
				// (Stage 538, GAME_SPEC §11 "Soot") what a flame left on its outside: a dark film, over its dew
				std::vector<print::Coat> coats;
				const std::vector<walls::Ring> rings = drawn_rings(v, *g);
				// (Stage 591) its floor's, then its walls' at their knots
				std::vector<double> mg{ v.soot_mg.front() };
				if (by_knots(v) && !v.soot_knots_mg.empty()) {
					mg.insert(mg.end(), v.soot_knots_mg.begin(), v.soot_knots_mg.end());
				} else {
					mg = v.soot_mg;
				}
				double deepest = 0.0;
				for (size_t k = 0; k < mg.size() && k < rings.size(); ++k) {
					if (mg[k] > 0.0) {
						coats.push_back(print::Coat{ k, 0.0, true, false, 1.0, mg[k] * 1e-3 });
						deepest = std::max(deepest, coat::film_depth(mg[k] * 1e-3 / std::max(rings[k].outside_cm2 * 1e-4, 1e-12)));
					}
				}
				if (1.0 - chem::portable::exp(-deepest * coat::FILM_ASLANT) >= coat::FILM_UNSEEN) {
					OpticsPrint &coat = prints[who + "/soot"];
					coat.own = true;
					const Rect box = placed_coat(coat, coat::of(*g, rings, coats, coat::Kind::Film, 0, 0.0, 1.0, 0.0), g->height, 0.0);
					const size_t k = thing(who, "soot", OpticsBody::Print, box, 0.0f, "soot_deposit", nullptr, in_hand);
					bodies[k].print = &coat;
				}
			}
		} else if (const UiKind *kind = ui_kind(v.kind); kind != nullptr && kind->body != nullptr) {
			const KindBody made{ thing_of, bar_of, bodies, who, v, r, ks, in_hand, i };
			if (kind->behind != nullptr && (behind_alone || i >= supply_base)) { // (a supply's box: all of it at once)
				kind->behind(*this, made);
			}
			if (behind_alone) {
				return;
			}
			kind->body(*this, made); // (Stage 183) its entry's; (Stage 185) an instrument's
		} else if (v.kind == "burner" && v.oven) {
			// (Stage 85) a drying oven: its box, no flame (what stands in it is drawn over it)
			thing(who, "body", OpticsBody::Slab, r, 3.0f * ks, "burner_metal", nullptr, in_hand);
		} else if (v.kind == "burner" && !v.lamp.empty()) {
			// (Stage 85) a discharge lamp: its base, and over it (as a burner's flame) its tube of glowing gas, its lines at
			// its power
			const float base = 26.0f * ks;
			thing(who, "body", OpticsBody::Slab, Rect{ r.x, r.y + r.h - base, r.w, base }, 3.0f * ks, "burner_metal", nullptr, in_hand);
			if (v.valve > 0.0) {
				const float wide = 10.0f * ks;
				const size_t k = thing(who, "tube", OpticsBody::Cone, Rect{ r.cx() - wide * 0.5f, r.y, wide, r.h - base }, 0.0f, nullptr, nullptr, in_hand);
				bodies[k].tube = true;
				bodies[k].kelvin = 0.0; // (its gas no hotter than the room's for the long-wave: a discharge, not a flame)
				std::array<double, 401> &g = flame_glows[v.id];
				g = lamps::glow(v.lamp, chem::portable::exp(std::round(chem::portable::log(v.valve) / 0.05) * 0.05));
				bodies[k].glow_add = &g;
				std::vector<std::pair<double, double>> &cut = flame_spikes[v.id];
				cut = lamps::spikes(v.lamp, 11); // (Stage 90: eleven, as near the pass's 24 cuts as a pixel through one tube allows: a dimmed room shows a neon tube's many lines the brighter)
				bodies[k].glow_spikes = &cut;
			}
		} else if (v.kind == "burner" && v.spirit) {
			// (Stage 124) a spirit burner: its glass bottle, the level of its fuel in it, its metal collar, its wick or its
			// cap; lit, its flame over the wick, blue with a little yellow at its tip, at its zone's temperature
			const float collar = 6.0f * ks, inside = r.h - collar - 4.0f * ks;
			thing(who, "body", OpticsBody::Slab, Rect{ r.x, r.y + collar, r.w, r.h - collar }, 8.0f * ks, "ground_glass", nullptr, in_hand);
			const float level = inside * static_cast<float>(std::clamp(v.liquid_ml / (flame::spirit().bottle_volume * 1e6), 0.0, 1.0));
			if (level >= 1.0f) {
				thing(who, "fuel", OpticsBody::Slab, Rect{ r.x + 3 * ks, r.y + r.h - 2 * ks - level, r.w - 6 * ks, level }, 5.0f * ks, "outlet_glass", nullptr, in_hand);
			}
			thing(who, "collar", OpticsBody::Slab, Rect{ r.cx() - 8 * ks, r.y, 16 * ks, collar + 1 * ks }, 1.0f * ks, "burner_metal", nullptr, in_hand);
			// (Stage 1473, SM1) its cap as a screw cap is put on or taken off (CAP_S): grown from nothing over its wick, coming
			// down onto its collar; its wick seen until the cap is whole over it
			const float capped = i < supply_base ? cap_share(v) : (v.capped ? 1.0f : 0.0f);
			if (capped > 0.0f) {
				const Rect c = spirit_cap_rect(r);
				const float away = -8.0f * ks * (1.0f - capped);
				thing(who, "cap", OpticsBody::Slab, Rect{ c.cx() - 0.5f * c.w * capped, c.y + 0.5f * c.h * (1.0f - capped) + away, c.w * capped, c.h * capped }, 3.0f * ks, "burner_metal", nullptr, in_hand);
			}
			if (capped < 1.0f) {
				bar(who, "wick", r.cx(), r.y + 1 * ks, r.cx(), r.y - 4 * ks, 3.0f * ks, "probe_head", in_hand);
			}
			// (Stage 588; Stage 1473: capped, it is smothered as the cap comes, going out over FLAME_S as any flame put out)
			if (const FlameShown &f = flame_shown(who, v, v.lit); f.on > 0.0) {
				ItemView drawn_as = v.lit ? v : f.lit; // (Stage 588: as it is drawn, coming or going: going out, as it last burned)
				drawn_as.burning = f.level;
				drawn_as.flame_c = f.celsius;
				flame_bodies(who, drawn_as, r, in_hand, flame_gap_m(i, &drawn_as), flame_over_m(i, &drawn_as), flame_floor_item(i, &drawn_as), flame_over(i, &drawn_as), f.on); // (Stage 313) its field's (Stage 320: under its floor)
			}
		} else if (v.kind == "burner") {
			if (v.make == "cartridge") {
				// (Stage 565) a cartridge burner: its can, low and wide, and its burner's tube on it, its flame over the tube
				const float tube = 12.0f * ks, can = 16.0f * ks;
				thing(who, "body", OpticsBody::Slab, Rect{ r.x + 4 * ks, r.y + r.h - can, r.w - 8 * ks, can }, 6.0f * ks, "burner_metal", nullptr, in_hand);
				thing(who, "tube", OpticsBody::Slab, Rect{ r.cx() - tube * 0.5f, r.y, tube, r.h - can + 1 * ks }, 1.0f * ks, "burner_metal", nullptr, in_hand);
			} else if (v.make == "meker") {
				// (Stage 595) a Meker burner: its foot, its barrel, and its head as wide as its flame's grid over it
				const float foot = 6.0f * ks, barrel = 14.0f * ks, head = 6.0f * ks;
				const flame_field::Grid *grid = flame_field::grid_of("meker");
				const float across = static_cast<float>(grid != nullptr ? grid->head_m : 0.03) * flame_px_m(r, v);
				thing(who, "body", OpticsBody::Slab, Rect{ r.x, r.y + r.h - foot, r.w, foot }, 3.0f * ks, "burner_metal", nullptr, in_hand);
				thing(who, "tube", OpticsBody::Slab, Rect{ r.cx() - barrel * 0.5f, r.y + head - 1 * ks, barrel, r.h - foot - head + 2 * ks }, 1.0f * ks, "burner_metal", nullptr, in_hand);
				thing(who, "head", OpticsBody::Slab, Rect{ r.cx() - across * 0.5f - 1 * ks, r.y, across + 2 * ks, head }, 1.5f * ks, "burner_metal", nullptr, in_hand);
			} else {
				thing(who, "body", OpticsBody::Slab, r, 3.0f * ks, "burner_metal", nullptr, in_hand);
			}
			if (v.safety) {
				// (Stage 608) its flame-failure device: its thermocouple from beside its foot up to its tip in its flame's
				// foot at its mouth's edge, and its button on its foot
				bar(who, "thermocouple", r.x + r.w + 2 * ks, r.y + r.h - 8 * ks, r.cx() + 0.35f * r.w, r.y - 3 * ks, 2.0f * ks, "burner_metal", in_hand);
				thing(who, "button", OpticsBody::Slab, Rect{ r.x - 6 * ks, r.y + r.h - 7 * ks, 6 * ks, 6 * ks }, 2.0f * ks, "probe_head", nullptr, in_hand);
			}
			if (const FlameShown &f = flame_shown(who, v, v.flame_shows()); f.on > 0.0) { // (Stage 531: none over its mouth where it is down its barrel, or out; Stage 588: going)
				// its flame: from a sooty yellow, barely open, to a blue, wide open (Stage 313: its field's, its mantle the body
				// its metals glow in)
				ItemView drawn_as = v.flame_shows() ? v : f.lit; // (Stage 588: as it is drawn, coming or going: going out, as it last burned)
				(v.make.empty() ? drawn_as.valve : drawn_as.flame_valve) = f.level;
				drawn_as.air = f.air;
				drawn_as.flame_c = f.celsius;
				const size_t k = flame_bodies(who, drawn_as, r, in_hand, flame_gap_m(i, &drawn_as), flame_over_m(i, &drawn_as), flame_floor_item(i, &drawn_as), flame_over(i, &drawn_as), f.on);
				if (!v.flame_load.empty()) {
					// (Stage 82) the metals in it: their light, from their amounts to 5 % (a flame's pixels keep their history
					// while what fades in it moves by less)
					std::vector<std::pair<std::string, double>> load;
					for (const auto &[el, mol] : v.flame_load) {
						load.emplace_back(el, chem::portable::exp(std::round(chem::portable::log(mol) / 0.05) * 0.05));
					}
					std::array<double, 401> &g = flame_glows[v.id];
					g = flame::glow(load, drawn_as.flame_c + 273.15);
					bodies[k].glow_add = &g;
					flame_field::Blend lit = flame_field::blend(flame_kind(v), flame_param(drawn_as)); // (Stage 498: its weights with theirs)
					{
						// (Stage 1222, GAME_SPEC §12.5) the glow is its light where the flame's mantle is thickest (a pixel's light
						// its glow times its mantle's path, in pixels: its column times the body's scale): so much the glow over
						// that path, and each pixel its share of it as its column is of the most, at any zoom
						const flame_field::Field &field = flame_fields[v.id].field;
						float most = 0.0f;
						for (int z = 0; z < flame_field::GRID_Z; ++z) {
							for (int x = 0; x < flame_field::GRID_X; ++x) {
								most = std::max(most, field.at(x, z, flame_field::MANTLE));
							}
						}
						const double path = lit.light[flame_field::MANTLE] * flame_px_m(r, drawn_as) * static_cast<double>(most);
						for (double &x : g) {
							x = path > 0.0 ? x / path : 0.0;
						}
					}
					flame_field::add_light(lit, flame_field::MANTLE, g);
					bodies[k].field_x = lit.xyz[0];
					bodies[k].field_weights = lit.xyz[1];
					bodies[k].field_z = lit.xyz[2];
					std::vector<std::pair<double, double>> &cut = flame_spikes[v.id];
					cut = flame::spikes(load, drawn_as.flame_c + 273.15);
					bodies[k].glow_spikes = &cut;
				}
			}
		} else if (is_part_kind(v.kind) && (v.place == "bench" || (v.place == "trash" && i == trash_top()))) {
			const bool circuit = v.kind == "circuit";
			bool ringing = v.kind == "alarm" && v.part.ringing, lit = v.part.out;
			if (circuit) {
				lit = circuit_out(v.id);
				for (const ItemView &o : view.items) {
					ringing = ringing || (o.kind == "alarm" && o.part.ringing && holds(v.id, o.id));
				}
			}
			Rect port, sense;
			const bool sends_out = port_rect(i, port), senses_in = sense_rect(i, sense);
			const double left = v.kind == "timer" ? (v.part.preset > 0 ? static_cast<double>(v.part.left) / static_cast<double>(v.part.preset) : 0.0) : -1.0;
			part_bodies(who, v.kind, r, ks, ringing, lit, left, sends_out ? &port : nullptr, senses_in ? &sense : nullptr, in_hand);
		}
	};
	// (Stage 560) a stopper in the mouth of what the pointer holds is drawn with it, after it: the glass came over it
	// (Stage 588, SM1) what is pressed in the room, or rises with the pointer, still stands among the rest, in its place in
	// their order: drawn apart, after them all, only once the hand has it. Pressed, a burner under a tripod came after the
	// gauze, and its flame stood before it at once (the later of two as deep). (A supply, or one in the cabinet, the outbox
	// or the trash, is the hand's as it is pressed: its box's picture is not painted under it. One in a vessel is traced in
	// it, and after it: the later of the two is the innermost)
	const std::string *drag_place = drag >= 0 && drag < static_cast<int>(view.items.size()) ? &view.items[static_cast<size_t>(drag)].place : nullptr;
	// (Stage 793, SM1) one standing in a vessel too: given apart as it was pressed, its parts came after all and the complex it is
	// of was cut in fours otherwise, a syringe's plunger in another four than its glass at once as it was right-clicked (charles
	// 4 and 5). Its depth in its vessel is its level there, not its order (Stage 652). Not one with a stopper on it: drawn apart
	// from its press, its stopper with it, as before (Stage 646: given in its place, the stopper came 0.7 px apart from the flask
	// the frame it went apart)
	const auto bears = [&](int holder) {
		return std::any_of(view.items.begin(), view.items.end(), [&](const ItemView &it) { return it.place == "on" && it.on == holder; });
	};
	const bool drag_stands = drag_place != nullptr && drag < supply_base && (*drag_place == "bench" || *drag_place == "on" || *drag_place == "under" || (*drag_place == "in" && !bears(drag)));
	const bool drag_apart = drag >= 0 && (hand_has(drag) || !drag_stands);
	const auto stops_held = [&](int i) { return drag_apart && view.items[static_cast<size_t>(i)].kind == "stopper" && view.items[static_cast<size_t>(i)].place == "on" && view.items[static_cast<size_t>(i)].on == drag; };
	// (Stage 644) a tube going down into a rotor or coming up out of it: its centrifuge's lid first, then the tube, and the
	// rest of the centrifuge in its turn below, so the lid standing at the back is behind it and the housing's front before
	// it (a thing of the lab bends nothing and joins no complex: on a layer, what is given later is in front)
	std::vector<char> rotor_drawn(view.items.size(), 0);
	std::vector<std::tuple<int, Rect, float>> rising_tubes; // (Stage 644) tubes out of a rotor, on their way to the bench
	// (Stage 1139) a tube on a rotor's way is on its way as one a hand lets go is (Stage 547): its axis where the way has it
	const auto on_the_way = [&](size_t first, float off) {
		for (size_t k = first; k < bodies.size(); ++k) {
			bodies[k].on_its_way = true;
			bodies[k].axis_off = off;
		}
	};
	lids_given.clear();
	for (int i = 0; i < static_cast<int>(view.items.size()); ++i) {
		Rect rotor_at;
		bool rotor_hand = false;
		float rotor_off = 0.0f;
		if (i == drag || stops_held(i) || !rotored(i, rotor_at, rotor_hand, &rotor_off) || rotor_hand) {
			continue;
		}
		const std::string &holder = rotoring.at(id(i)).holder;
		const int c = item_index(holder);
		// (on its centrifuge's layer: one chosen by a click, the pointer's, or carried, is given where it is drawn, and its
		// lid and the tube with it; the walk found its lid in front of a tube at once as the centrifuge was clicked)
		const bool holder_hand = c >= 0 && c < supply_base && hand_has(c);
		const bool apart = c == drag && drag_apart; // (Stage 588: the pointer's, drawn after all only once the hand has it)
		const auto as_holder = [&](size_t first) {
			for (size_t k = first; k < bodies.size(); ++k) {
				bodies[k].carried = holder_hand;
				bodies[k].depth += bodies[k].layer == 1 ? behind_hand(c) : 0.0f;
				if (holder_hand || apart) {
					bodies[k].on_its_way = true;
					bodies[k].axis_off = axis_off(c);
				}
			}
		};
		if (c >= 0 && c < supply_base && (apart || !hidden(c)) && lids_given.insert(holder).second) {
			Rect stands = apart ? taken(drawn(c)) : drawn(c);
			stands.y += apart || holder_hand ? 0.0f : rising(c);
			const size_t first = bodies.size();
			lid_only = true;
			add(c, apart ? stands : landed(c, stands), holder_hand);
			lid_only = false;
			as_holder(first);
		}
		const size_t first = bodies.size();
		add(i, rotor_at, holder_hand);
		on_the_way(first, rotor_off); // (with its centrifuge's, below, where that is on its way)
		if (c >= 0 && c < supply_base) {
			as_holder(first);
		}
		rotor_drawn[static_cast<size_t>(i)] = 1;
	}
	// (Stage 945) a black card's body before every other's: a layer's flat things are met in the order given, and what
	// stands before it is given after (the one in hand too, apart from the rest, so behind the tubes it carries)
	const auto add_apart = [&]() {
		const size_t first = bodies.size();
		add(drag, taken(drawn(drag)), hand_has(drag));
		for (int i = 0; i < supply_base && i < static_cast<int>(view.items.size()); ++i) {
			if (i != drag && !hidden(i) && stops_held(i)) {
				add(i, landed(i, drawn(i)), hand_has(drag));
			}
		}
		for (size_t k = first; k < bodies.size(); ++k) {
			bodies[k].carried = hand_has(drag);
			bodies[k].depth += bodies[k].layer == 1 ? behind_hand(drag) : 0.0f;
			bodies[k].on_its_way = true;
			bodies[k].axis_off = axis_off(drag);
		}
	};
	// supports that come with the glassware (§13, Stage 27): metal, bodies of the pass like everything that takes
	// space; they hold, and change nothing else

	// (Stage 1752, SM1) a bath's stands come before the vessels, so behind them on the bench's layer: a tube on its way in comes
	// after all of them, and passed before a clamp that was over it once it stood
	// (Stage 1901, SM1) and every retort stand, as it stands on a bench, behind the glass: a beaker put down beside a funnel's
	// stand went behind its clamp as its foot came to the bench. A tripod stays before what it is under: its gauze
	const auto stands_of = [&](bool standing) {
		for (const auto &[who, s] : supports) {
			if (s.stand != standing) {
				continue;
			}
			const double share = s.share(clock);
			// (a tripod's gauze under its vessel's foot as that is drawn: it rises and comes down with it)
			const float grip = s.stand ? s.grip : s.stands + static_cast<float>(1.0 - share) * (stand_px(STAND + OVER_BURNER) - stand_px());
			const auto part = [share](double from, double to) { return static_cast<float>(std::clamp((share - from) / (to - from), 0.0, 1.0)); };
			if (s.stand) {
				// its base out from the rod's foot, the rod up, the clamp across
				const float rod = s.under.x - 18, base = part(0.0, 0.3), up = part(0.2, 0.75), across = part(0.7, 1.0);
				if (base > 0.0f) {
					thing(who, "stand base", OpticsBody::Slab, Rect{ rod - 22 * base, s.ground - 6, 44 * base, 6 }, 2.0f * base, "burner_metal", nullptr, false);
				}
				if (up > 0.0f) {
					bar(who, "stand rod", rod, s.ground - 6, rod, s.ground - 6 + (grip - 10 - (s.ground - 6)) * up, 3.0f, "burner_metal", false);
				}
				if (across > 0.0f) {
					bar(who, "clamp", rod, grip, rod + (s.held.cx() - s.held.w * 0.3f - rod) * across, grip, 2.5f, "burner_metal", false);
					if (const float reach_down = part(0.9, 1.0) * s.hangs; reach_down > 0.0f) { // (it comes down as the clamp reaches)
						const float x = s.held.cx() - s.held.w * 0.3f;
						bar(who, "hanger", x, grip, x, grip + reach_down, 2.0f, "burner_metal", false);
					}
				}
			} else {
				// its gauze out from under the middle of what stands on it, its legs down from that
				const float wide = part(0.0, 0.45), legs = part(0.4, 1.0), half = (s.held.w * 0.5f + 8) * wide, mid = s.held.x + s.held.w * 0.5f;
				if (wide > 0.0f) {
					thing(who, s.crucible ? "triangle" : "gauze", OpticsBody::Slab, Rect{ mid - half, grip, 2 * half, 3 }, std::min(1.0f, half), s.crucible ? "ground_glass" : "burner_metal", nullptr, false);
				}
				if (legs > 0.0f) {
					const float top = grip + 2;
					bar(who, "leg left", s.held.x - 4, top, s.held.x - 4 - 10 * legs, top + (s.ground - top) * legs, 3.0f, "burner_metal", false);
					bar(who, "leg right", s.held.x + s.held.w + 4, top, s.held.x + s.held.w + 4 + 10 * legs, top + (s.ground - top) * legs, 3.0f, "burner_metal", false);
				}
			}
		}
	};
	stands_of(true);
	const bool drag_backs = drag_apart && view.items[static_cast<size_t>(drag)].kind == "black_card";
	std::vector<int> order(view.items.size());
	std::iota(order.begin(), order.end(), 0);
	std::stable_partition(order.begin(), order.end(), [&](int i) { return view.items[static_cast<size_t>(i)].kind == "black_card"; });
	std::vector<int> backs; // (Stage 1901: as -1 - its index)
	for (const int i : order) {
		if (const UiKind *kind = i < supply_base ? ui_kind(view.items[static_cast<size_t>(i)].kind) : nullptr; kind != nullptr && kind->behind != nullptr) {
			backs.push_back(-1 - i);
		}
	}
	order.insert(order.begin(), backs.begin(), backs.end());
	if (drag_backs) {
		add_apart();
	}
	for (const int given : order) {
		behind_alone = given < 0;
		const int i = behind_alone ? -1 - given : given;
		Rect rotor_at;
		bool rotor_hand = false;
		float rotor_off = 0.0f;
		if (rotor_drawn[static_cast<size_t>(i)] != 0) {
			continue;
		}
		if (i != drag && !stops_held(i) && rotored(i, rotor_at, rotor_hand, &rotor_off)) {
			if (rotor_hand && !rotoring.at(id(i)).in) { // (out of it: after everything on the bench, below)
				rising_tubes.emplace_back(i, rotor_at, rotor_off);
				continue;
			}
			const size_t first = bodies.size();
			add(i, rotor_at, rotor_hand); // (Stage 644) a tube on its way to a rotor's mouth, in hand
			on_the_way(first, rotor_off);
			continue;
		}
		if ((i != drag || !drag_apart) && !hidden(i) && !stops_held(i)) {
			// (Stage 61) a supply's box: its picture, captured ahead, shown by a screen of the box's size; drawn by the
			// pass only until it has one (and while its own is being captured)
			// (Stage 61) a supply's box with its picture: painted by the screen under the pass (paint), no body of it
			// (Stage 779, the mockup) a vessel's box is a tile the screen paints, a tube in its contents' colour: no body, and no
			// picture to wait for
			if (i >= supply_base && capture_only.empty() &&
					(view.items[static_cast<size_t>(i)].kind == "vessel" || pictures.find(picture_key(view.items[static_cast<size_t>(i)])) != pictures.end())) {
				continue;
			}
			const size_t first = bodies.size();
			// (Stage 172: what a command holds over another vessel to pour is held as a hand's is, a layer nearer the eye)
			const ItemView &it = view.items[static_cast<size_t>(i)];
			const bool with_hand = hand_has(i); // (carried with the selection, or on what is carried: Stage 557)
			const bool to_pour = alongside.on && i == alongside.drag; // (Stage 557: the pour panel's, in hand as it goes there)
			Rect stands = to_pour && it.pours_into < 0 && alongside.over.w > 0.0f ? alongside.over : drawn(i);
			stands.y += with_hand || to_pour || i >= supply_base ? 0.0f : rising(i);
			const Rect at = landed(i, stands);
			add(i, at, nearer_eye(i, at));
			for (size_t k = first; with_hand && k < bodies.size(); ++k) {
				bodies[k].carried = true;
			}
			for (size_t k = first; k < bodies.size(); ++k) {
				bodies[k].depth += bodies[k].layer == 1 ? behind_hand(i) : 0.0f;
			}
			int goes = i; // (what it goes with: the lowest of what it stands on)
			for (int on = i < supply_base ? holder_of(i) : -1, k = 0; on >= 0 && k < 8 && landings.find(id(goes)) == landings.end(); on = holder_of(on), ++k) {
				goes = on;
			}
			if (i < supply_base && (with_hand || landings.find(id(goes)) != landings.end())) {
				for (size_t k = first; k < bodies.size(); ++k) {
					bodies[k].on_its_way = true;
					bodies[k].axis_off = axis_off(goes);
				}
			}
			const std::string &place = view.items[static_cast<size_t>(i)].place;
			for (size_t k = first; (place == "cabinet" || place == "outbox" || place == "trash" || i >= supply_base) && k < bodies.size(); ++k) {
				bodies[k].hidden |= PANEL_BIT; // (Stage 61: the panels' own: what is in hand over them does not see them)
			}
		}
	}
	behind_alone = false;
	// (Stage 644) a tube risen out of a rotor goes to its place on the bench's own layer, given after all that stands there,
	// so in front of it as a hand's would be: the hand's layer is a gap nearer the eye, and a tube of clear liquid that
	// stood there showed the wall behind it bent otherwise, changed at once as it came down to the bench's
	for (const auto &[i, at, off] : rising_tubes) {
		const size_t first = bodies.size();
		add(i, at, false);
		on_the_way(first, off);
	}
	// (Stage 246, GAME_SPEC §13.1 Supplies) the cabinet's parts as the bench shows them: each a fresh part (its lamp out, a
	// timer's whole time left) at the bench's size (as small as fits its box), standing on its box's floor, a panel's
	// own; as a supply's box, drawn by the pass only until its picture is captured (alone in the first box), then that
	std::vector<std::pair<int, Rect>> boxed; // (each a DRAWN kind's index, DRAWN_KINDS the tubing's; its box)
	if (const int capturing_part = part_of_entry(capture_only); capturing_part >= 0) {
		if (const std::optional<Rect> first = cabinet_box(0)) {
			boxed.emplace_back(capturing_part, tile_picture(*first)); // (Stage 779: where its picture is painted)
		}
	} else if (capture_only.empty()) {
		for (size_t j = 0; j < cabinet_parts.size(); ++j) {
			const std::optional<Rect> box = part_box(static_cast<int>(j));
			if (box && pictures.find(part_picture_key(cabinet_parts[j])) == pictures.end()) {
				boxed.emplace_back(cabinet_parts[j], tile_picture(*box));
			}
		}
	}
	std::optional<Rect> tubing_boxed; // (the tubing's: a stretch of it, with the laid ones below)
	for (const auto &[k, box] : boxed) {
		PartKind pk = PartKind::Timer;
		if (k == DRAWN_KINDS) {
			tubing_boxed = box;
			continue;
		}
		if (!part_kind_of(DRAWN[k], pk)) {
			continue;
		}
		const float side = part_side(), ks = px_scale() * side / (square() - 6.0f);
		const float over = 7 * ks; // (a port's overhang right of the face, the sense port's below it: kept in the box, every part placed alike)
		const Rect r{ box.cx() - (side + over) / 2, box.y + box.h - 4 - over - side, side, side };
		const Rect port{ r.x + r.w - 5 * ks, r.cy() - 6 * ks, 12 * ks, 12 * ks }, sense{ r.cx() - 6 * ks, r.y + r.h - 5 * ks, 12 * ks, 12 * ks }; // (port_rect, sense_rect)
		const size_t first = bodies.size();
		part_bodies(std::string("cabinet/") + DRAWN[k], DRAWN[k], r, ks, false, false, pk == PartKind::Timer ? 1.0 : -1.0, sends(pk) ? &port : nullptr, senses(pk) ? &sense : nullptr,
				false);
		for (size_t b = first; b < bodies.size(); ++b) {
			bodies[b].hidden |= PANEL_BIT;
		}
	}
	if (drag_apart && !drag_backs) {
		add_apart();
	}
	// (Stage 616, GAME_SPEC §12.5 Heat shimmer; TDD 380's open item) a flame under a vessel whose outside rises as a plume:
	// its gas passes up the vessel's sides and over its top into the vessel's own, one plume of their summed heat from
	// its top as wide as it, not two added. Where the vessel's outside is no warmer than the room (its plume sinks) or
	// drew none, the flame's rises on its own as before.
	{
		const double room_k = view.room_celsius + 273.15;
		std::map<size_t, double> into;
		for (const FlameHeat &f : flame_heats) {
			const int k = vessel_body[static_cast<size_t>(f.over)];
			const auto wall = k >= 0 ? vessel_walls.find(static_cast<size_t>(k)) : vessel_walls.end();
			if (wall == vessel_walls.end() || !(f.heat.plume_w > 0.0) || !(wall->second.wall_k > room_k)) {
				continue;
			}
			into[static_cast<size_t>(k)] += f.heat.plume_w;
			// (Stage 624) its own plume to the vessel's top, where theirs begins, eased out over its last fifth as any plume's
			// end is: its gas passing up the vessel's sides. Cut at the vessel's floor, its hot gas (two thirds under the
			// room's density) ended within a pixel there, and bent the wall seen across that edge by the most the pass allows
			shimmer::Shape own = shimmer::of(*f.field, *f.look, room_k, f.heat);
			if (own.half_width_m > 0.0) {
				own.reach = std::min(own.reach, wall->second.height_m / own.half_width_m);
			}
			bodies[f.body].shimmer = own.slots();
		}
		for (const auto &[k, w] : into) {
			shimmer::Wall wall = vessel_walls[k];
			wall.convective_w += w;
			const auto mouth = vessel_mouths.find(k);
			const shimmer::Shape shape = shimmer::of_wall(wall, room_k, mouth != vessel_mouths.end() ? mouth->second : shimmer::Mouth{});
			bodies[k].shimmer = (pref_gas_aid ? shape.aided() : shape).slots();
			bodies[k].shimmer_tint = pref_gas_aid ? shape.tint : std::array<double, 4>{};
		}
	}
	// (Stage 83) a vessel standing in another is in it: traced inside it, on its layer, at its depth (one lifted out
	// by hand stands in nothing while it is carried)
	for (size_t i = 0; i < view.items.size(); ++i) {
		const ItemView &v = view.items[i];
		const int k = vessel_body[i];
		if (k < 0 || v.place != "in" || v.stands_in.empty() || (static_cast<int>(i) == drag && hand_has(drag)) || over_its_mouth(static_cast<int>(i))) {
			continue;
		}
		for (size_t o = 0; o < view.items.size(); ++o) {
			if (view.items[o].id == v.stands_in && vessel_body[o] >= 0) {
				bodies[static_cast<size_t>(k)].within = vessel_body[o];
				break;
			}
		}
	}
	// (Stage 783) a burner standing in a vessel: its bodies (its bottle, its flame) in it, as a vessel's
	for (size_t i = 0; i < view.items.size(); ++i) {
		const ItemView &v = view.items[i];
		if (v.kind != "burner" || v.place != "in" || v.stands_in.empty() || (static_cast<int>(i) == drag && hand_has(drag))) {
			continue;
		}
		for (size_t o = 0; o < view.items.size(); ++o) {
			if (view.items[o].id == v.stands_in && vessel_body[o] >= 0) {
				for (const auto &[k, who] : body_who) {
					if (who == v.id && k < bodies.size()) {
						bodies[k].within = vessel_body[o];
					}
				}
				break;
			}
		}
	}
	stands_of(false);
	// The viewers' probes (Stage 42): each a ring about the disc it reads, a handle, and a cable sagging from the
	// handle to where it leaves its viewer; all of the pass, and none of them in the probes' own reading
	const size_t before_probes = bodies.size();
	for (int i = 0; i < static_cast<int>(view.items.size()); ++i) {
		const ItemView &v = view.items[static_cast<size_t>(i)];
		if (!kind_takes(v.kind, "probe") || hidden(i) || !visible(i)) { // (Stage 185: a viewer, by its lab entry's commands)
			continue;
		}
		const size_t probe_first = bodies.size();
		float hx = 0, hy = 0, ox = 0, oy = 0;
		probe_point(i, hx, hy);
		viewer_port(drawn(i), ox, oy);
		int on = v.probe_on.empty() ? -1 : item_index(v.probe_on);
		const bool held = probing == i || (on >= 0 && (on == drag ? (moved || carrying) : carrying_group() && chosen(on))) || (i == drag && (moved || carrying));
		const float ring = static_cast<float>(PROBE_RADIUS_PX) + 1.5f;
		for (int k = 0; k < 6; ++k) {
			const float a0 = 6.2831853f * static_cast<float>(k) / 6.0f, a1 = 6.2831853f * static_cast<float>(k + 1) / 6.0f;
			bar(v.id, k == 0 ? "probe ring 0" : k == 1 ? "probe ring 1" : k == 2 ? "probe ring 2" : k == 3 ? "probe ring 3" : k == 4 ? "probe ring 4" : "probe ring 5", hx + ring * static_cast<float>(chem::portable::cos(a0)), hy + ring * static_cast<float>(chem::portable::sin(a0)),
					hx + ring * static_cast<float>(chem::portable::cos(a1)), hy + ring * static_cast<float>(chem::portable::sin(a1)), 1.5f, "probe_head", held);
		}
		const float ex = hx + ring + 12.0f, ey = hy - ring - 12.0f;
		bar(v.id, "probe handle", hx + ring * 0.7f, hy - ring * 0.7f, ex, ey, 4.0f, "probe_head", held);
		const float sag = 10.0f + 0.25f * static_cast<float>(chem::portable::hypot(ox - ex, oy - ey));
		static const char *const CABLE[] = { "probe cable 0", "probe cable 1", "probe cable 2", "probe cable 3", "probe cable 4", "probe cable 5" };
		for (int k = 0; k < 6; ++k) {
			const float t0 = static_cast<float>(k) / 6.0f, t1 = static_cast<float>(k + 1) / 6.0f;
			bar(v.id, CABLE[k], ex + (ox - ex) * t0, ey + (oy - ey) * t0 + sag * 4.0f * t0 * (1.0f - t0), ex + (ox - ex) * t1, ey + (oy - ey) * t1 + sag * 4.0f * t1 * (1.0f - t1), 3.0f,
					"probe_cable", held);
		}
		// (a viewer in a panel: its probe with it, the panels' own, Stage 61: what is in hand over them does not see them;
		// a reflection of what is in hand met them, Stage 109)
		if (v.place == "cabinet" || v.place == "outbox" || v.place == "trash" || i >= supply_base) {
			for (size_t k = probe_first; k < bodies.size(); ++k) {
				bodies[k].hidden |= PANEL_BIT;
			}
		}
	}
	// (Stage 110) the leads: each from an instrument's jack (Stage 151: a supply's too, or from jack to jack), sagging, to
	// the top of its electrode's rod; red where a red jack is one of its ends
	const auto lead_end = [&](const std::string &end, float &x, float &y, bool &red) {
		const size_t dot = end.rfind('.');
		if (dot != std::string::npos) {
			const int at = item_index(end.substr(0, dot));
			Jack j;
			if (at < 0 || at >= supply_base || !jack_at(view.items[static_cast<size_t>(at)].kind, seen(at), std::string_view(end).substr(dot + 1), j)) {
				return false;
			}
			x = j.r.cx();
			y = j.r.cy();
			red = red || j.red;
			return true;
		}
		const int at = item_index(end);
		if (at < 0 || at >= supply_base) {
			return false;
		}
		const Rect e = seen(at);
		x = e.cx();
		y = e.y + 0.02f * e.h;
		return true;
	};
	for (const auto &[a, b] : view.leads) {
		float ox = 0.0f, oy = 0.0f, ex = 0.0f, ey = 0.0f;
		bool red = false;
		if (!lead_end(a, ox, oy, red) || !lead_end(b, ex, ey, red)) {
			continue;
		}
		const float sag = (6.0f + 0.06f * static_cast<float>(chem::portable::hypot(ox - ex, oy - ey))) * px_scale();
		static const char *const LEAD[] = { "lead 0", "lead 1", "lead 2", "lead 3", "lead 4", "lead 5" };
		for (int k = 0; k < 6; ++k) {
			const float t0 = static_cast<float>(k) / 6.0f, t1 = static_cast<float>(k + 1) / 6.0f;
			bar(a + ":" + b, LEAD[k], ex + (ox - ex) * t0, ey + (oy - ey) * t0 + sag * 4.0f * t0 * (1.0f - t0), ex + (ox - ex) * t1, ey + (oy - ey) * t1 + sag * 4.0f * t1 * (1.0f - t1),
					3.0f * px_scale(), red ? "lead_red" : "lead_black", false);
		}
	}
	const size_t after_probes = bodies.size();
	// A pour's stream (Stage 27; Stage 31): a column of what pours, from the lip or the mouth it leaves straight
	// down to where it lands, thinning as it falls faster: what passes a second is the same at every height,
	// so its radius there is sqrt(Q / (pi sqrt(v0^2 + 2 g y))). In short lengths, each as wide as it is there.
	// (Stage 172, GAME_SPEC §12.3, A stream) Over a lip it leaves along the lip and turns down on its shoulder, an arc
	// (a bent column: a path's shape, with no glass); it comes down on the middle of the first surface under it (the
	// liquid there, a vortex's foot, a pool's top, a pile's, the floor). An outlet's stream falls from its tip.
	streams.clear();
	stream_tubes.clear();
	// (a body keeps the place of its item and of its path: neither list grows past what is kept for it here)
	// (Stage 264: and what ran over its brim: its rivulet (Stage 265: one body) and beads, what hangs over its brim, its
	// foot's drops and streams)
	constexpr int COAT_BODIES = 1 + DROPS_MOST + 1 + DROPS_MOST + COATS_MOST + 2; // (Stage 1857: and its stem's two)
	streams.reserve(view.items.size() * static_cast<size_t>((1 + TAILS_MOST) * STREAM_LENGTHS + 2 + DROPS_MOST + BROKEN_MOST + COAT_BODIES));
	stream_tubes.reserve(view.items.size() * static_cast<size_t>(2 + TAILS_MOST + DROPS_MOST + BROKEN_MOST + COAT_BODIES) + 8);
	// where a stream lands in a vessel: the row of its liquid's surface on its axis (or of what lies there with none);
	// (Stage 1190: the user, "it should start at the bottom of the stir cone") at the screen's column `column`, a stirred
	// liquid's surface where that upright meets its vortex's cone (on the vessel's axis, the cone's tip)
	const auto lands_at = [&](int target, const Rect &to_r, float column) {
		const ItemView &t = target < supply_base ? drawn_item(view.items[static_cast<size_t>(target)]) : view.items[static_cast<size_t>(target)]; // (Stage 265: its surface as drawn, at the frame's time)
		float land = to_r.y + to_r.h;
		if (const glass::Vessel *g = t.glassware.empty() ? nullptr : glass::find(t.glassware, t.nominal_ml); g != nullptr) {
			const double sediment = t.sediment_ml();
			// (Stage 312: its liquid as the scene draws it, so that its shape is made once for both)
			const SedimentLie lies_as = sediment_lie(*g, t, sediment, contents::REPOSE); // (Stage 473: as its strata stack)
			const contents::Lying l = contents::lying(*g, 0.0, std::max(t.condensed_ml - sediment, 0.0) + t.displaced_ml + t.swell_ml, sediment, t.vortex, 1,
					optics_liquid(t.capillary_cm, t.wall_cos, t.dry_cos, false), lies_as.slope, lies_as.apex, lies_as.level_cm3);
			double top = g->floor;
			if (l.liquid) {
				// (its surface on the axis: under the level by its vortex, or by what a narrow surface's cap dips; off it, by
				// the vortex's cone where the column crosses it)
				top = std::max(top, l.liquid_level - vortex_dip(l, (column - to_r.cx()) * 2.0 * g->widest() / to_r.w) + (l.pooled ? 0.0 : surface::over(l.edge_lo, l.edge_hi, l.foot_across, 0.0, 0.0)));
			}
			if (l.solid) {
				top = std::max(top, l.solid_level + l.pile.height);
			}
			// (Stage 264) no higher than its brim: what stands over it is not drawn (TDD_264 Open), and a stream lands on
			// the surface that is
			top = std::min(top, g->height);
			land -= static_cast<float>(top * to_r.w / (2.0 * g->widest()));
		}
		return land;
	};
	// a stream's liquid, as its vessel's (a solution's colour is its concentration's, a suspension's haze its particles').
	// (Stage 208) Given what it is made of (`made`: what left, ItemView::Aloft::made; or the layer it leaves from), its
	// liquid is that, and its haze the vessel's solids at their share of that liquid
	const auto of_stream = [&](const ItemView &v, const std::string &id, bool powder, double cm3, const LayerView *made = nullptr) {
		ItemView stream;
		stream.id = id;
		stream.kind = "vessel";
		stream.place = "bench";
		stream.celsius = v.celsius;
		stream.volume_ml = stream.condensed_ml = cm3;
		const bool own = !powder && made != nullptr && made->liquid_ml > 0.0 && !made->contents.empty();
		stream.liquid_ml = powder ? 0.0 : own ? made->liquid_ml : v.liquid_ml;
		const double share = own && v.liquid_ml > 0.0 ? made->liquid_ml / v.liquid_ml : 1.0; // (of the vessel's solids)
		// (with the liquid goes the share of the solids it holds up, a haze in it; sediment running with it too)
		// (Stage 1743) out of an outlet (a funnel's stem, a burette's tip) the lab lets the liquid alone (Outflow::carried): a
		// drop under a filter's stem is its filtrate, clear, though a slurry has just been poured onto the paper over it
		const bool over_brim = id.find("~coat") != std::string::npos || id.find("~foot") != std::string::npos || id.find("~hangs") != std::string::npos; // (its overflow down its outside carries them)
		const bool by_outlet = has_outlet(v) && v.pours_into < 0 && !v.inverted && !over_brim;
		const bool hazy = !powder && !by_outlet && (v.pours_solid_ml_s > 0.0 || v.suspended > 0.0);
		stream.solid_ml = powder ? stream.volume_ml * 1000.0 : hazy ? v.solid_ml * share : 0.0;
		stream.suspended = hazy ? (v.pours_solid_ml_s > 0.0 ? 1.0 : v.suspended) : 0.0;
		for (const SubstanceView &c : v.contents) {
			if (!c.wall && (powder ? c.phase == 's' : c.phase == 'l' || c.phase == 'a' ? !own : c.phase == 's' && hazy)) {
				stream.contents.push_back(c);
				if (c.phase == 's' && share != 1.0) {
					SubstanceView &s = stream.contents.back();
					s.mol *= share;
					s.g *= share;
					s.ml *= share;
					s.particles = static_cast<int64_t>(static_cast<double>(c.particles) * share);
				}
			}
		}
		for (size_t k = 0; own && k < made->contents.size(); ++k) {
			if (made->contents[k].phase == 'l' || made->contents[k].phase == 'a') {
				stream.contents.push_back(made->contents[k]);
			}
		}
		return stream;
	};
	// (Stage 174, GAME_SPEC §12.3, The air between) What is seen of a liquid in the air is what the lab has aloft
	// (ItemView::aloft) and nothing else: each stretch that left with no time between is one body along its stream's own
	// path (lab/stream.hpp: the lab's model of how it leaves and falls), from where its last bit is to where its first
	// is, as wide along it as what left when; a drop is a body of its own on that path. Where each bit is on the path
	// is by the lab's own account of its fall, so that it comes to the surface drawn under it in the step the lab lands
	// it in.
	const double ppc = 1.0 / (bench_cm_x(1.0f) - bench_cm_x(0.0f)); // the bench's pixels a centimetre
	// (Stage 208) What is in the air is drawn at the frame's clock, not at the lab's last step's: the lab takes its steps
	// whole (Stage 117), so its clock runs ahead of the frame's or behind it by what the frame owes it (a step's length
	// at most), and what falls would move by half a frame's time and then by a frame and a half. Drawn where the frame's
	// time has it, it falls as smoothly as the hand over it turns, whatever steps the lab takes.
	const double ahead = ahead_s();
	const float bench_foot = BENCH.y + static_cast<float>(view.rows) * square() - stand_px();
	// (Stage 265, GAME_SPEC §11 The floor and its puddles) the floor: the bench's top, a plate across its bottom row, the
	// lowest place of the lab, which everything on the bench stands on (Stage 779, the mockup: its front down to the room's
	// foot, so no wall shows under the bench)
	thing("bench", "floor", OpticsBody::Slab, Rect{ BENCH.x, bench_foot, static_cast<float>(view.cols) * square(), std::max(ROOM.y + ROOM.h, BENCH.y + static_cast<float>(view.rows) * square()) - bench_foot }, 0.0f, "bench_plate", nullptr, false);
	// A blob: an ellipsoid of its liquid about a place (bench cm), `half` long each way along a unit way, `deep` into
	// the depth and `thick` across; a path's shape (trace::Stream's ball), alone. No thinner than a pixel and a tenth
	// (a thing thinner than a pixel that moves is not seen: Stage 172).
	// (Stage 1190) `bends`: the share of its liquid's refraction it bends by (OpticsBody::bends)
	const auto blob = [&](const ItemView &v, const std::string &id, double at_x, double at_z, double way_x, double way_z, double half, double deep, double thick, int layer, const LayerView *made = nullptr, double bends = 1.0) {
		if (stream_tubes.size() >= stream_tubes.capacity() || streams.size() >= streams.capacity()) {
			return;
		}
		const double least = 0.55 / ppc;
		half = std::max(half, least);
		deep = std::max(deep, least);
		thick = std::max(thick, least);
		const tubing::Point points[2] = { tubing::Point{ at_x - half * way_x, at_z - half * way_z }, tubing::Point{ at_x + half * way_x, at_z + half * way_z } };
		OpticsTube tube;
		tube.path = tubing::plane_path(points, 0.0);
		tube.stream.a0 = deep;
		tube.stream.b0 = thick;
		tube.stream.leaves = -1.0;
		trace::Shape tried;
		if (!tube.path.good() || !trace::stream(tube.path, tube.stream, tried)) {
			return;
		}
		tube.bore = 0.02 * tried.bore;
		OpticsTube::Slug all;
		all.to = tube.path.length();
		all.liquid = true;
		tube.slugs.push_back(all);
		stream_tubes.push_back(std::move(tube));
		streams.push_back(of_stream(v, id, false, 4.0 / 3.0 * STREAM_PI * half * deep * thick, made));
		OpticsBody ball;
		ball.item = &streams.back();
		ball.tubing = &stream_tubes.back();
		ball.x = BENCH.x;
		ball.y = bench_foot;
		ball.layer = layer;
		ball.bends = static_cast<float>(std::clamp(bends, 0.0, 1.0));
		ball.apart = true;
		bodies.push_back(ball);
	};
	// (Stage 1087) a falling drop's note (Ui::falling_drops; Stage 1190: drawn by the pass, its body, not laid over it):
	// where it is and was, and what its liquid (`made`'s, or its vessel's) lets through of white over its width, by
	// colour, at its own absorbance; a clear one's noted clear. A liquid metal's: a dark silver
	const auto fall_of = [&](const ItemView &v, const LayerView *made, const std::string &id, float x, float y, float tail_x, float tail_y, float r, double across_cm) {
		FallingDrop d;
		d.id = id;
		d.x = x;
		d.y = y;
		d.tail_x = tail_x;
		d.tail_y = tail_y;
		d.r = std::max(r, 1.5f);
		const std::vector<SubstanceView> &contents = made != nullptr ? made->contents : v.contents;
		const double litres = (made != nullptr ? made->liquid_ml : v.liquid_ml) / 1000.0;
		const chem::SpeciesTable &table = table_of(v.table);
		const chem::optics::Media &media = table.media();
		std::vector<double> absorbs;
		bool metal = false;
		for (const SubstanceView &c : contents) {
			const chem::SpeciesId of = table.find(c.species);
			if (of.index < 0 || !(c.phase == 'l' || c.phase == 'a') || !(c.mol > 0.0) || !(litres > 0.0)) {
				continue;
			}
			metal = metal || media.kind(of) == chem::optics::Kind::Reflect;
			if (media.kind(of) != chem::optics::Kind::Absorb) {
				continue;
			}
			const auto &e = media.spectrum(of);
			absorbs.resize(e.size(), 0.0);
			for (size_t k = 0; k < e.size(); ++k) {
				absorbs[k] += e[k] * c.mol / litres * across_cm;
			}
		}
		double through[3] = { 1.0, 1.0, 1.0 };
		if (!absorbs.empty()) {
			chem::optics::Spectrum let{}, all{};
			for (size_t k = 0; k < let.size(); ++k) {
				let[k] = chem::portable::pow(10.0, -(k < absorbs.size() ? absorbs[k] : 0.0));
				all[k] = 1.0;
			}
			double lit[3], white[3];
			to_linear_srgb(chem::optics::colour(let), lit);
			to_linear_srgb(chem::optics::colour(all), white);
			for (int k = 0; k < 3; ++k) {
				through[k] = srgb_encode(std::clamp(lit[k] / white[k], 0.0, 1.0));
			}
		}
		const double least_through = std::min({ through[0], through[1], through[2] });
		const double dark = 1.0 - least_through;
		if (metal) {
			d.rgba = rgba(95, 98, 106, 230);
		} else if (dark < Ui::Impl::TINT_SEEN) {
			d.lens = true;
		} else {
			// (on white, what it lets through: c = (through - (1 - a)) / a; at most FALL_MOST opaque, so that it stays a
			// filter over what is behind it, its darkest channel then a little over what it lets through)
			constexpr double FALL_MOST = 0.8;
			const double a = std::min(dark, FALL_MOST);
			const auto channel = [&](int k) { return static_cast<int>(std::lround(255.0 * std::max(through[k] - (1.0 - a), 0.0) / a)); };
			d.rgba = rgba(channel(0), channel(1), channel(2), static_cast<int>(std::lround(255.0 * a)));
		}
		return d;
	};
	// (Stage 265, GAME_SPEC §11 The floor and its puddles) Each puddle a pancake on the plate at its true size: as long
	// and as deep as its round, as thick as its liquid's puddle, of its own matter. A merge of the last half second is
	// drawn in place of the puddle it made: the two it was made of, each going over from its own place, size and matter
	// to the merged one's (its concentrations, so its colour), in a closed form of the time since (smoothstep: no
	// jolt at either end); at its end, one puddle. Of several merges into one puddle in flight, the newest.
	{
		std::vector<const LabView::MergeView *> merging(view.puddles.size(), nullptr);
		for (const LabView::MergeView &m : view.merges) {
			if (m.into >= 0 && static_cast<size_t>(m.into) < merging.size() && (merging[static_cast<size_t>(m.into)] == nullptr || m.since_s < merging[static_cast<size_t>(m.into)]->since_s)) {
				merging[static_cast<size_t>(m.into)] = &m;
			}
		}
		// a puddle's body: its matter as a vessel's; its shape the pool's (lab/surface.hpp), a pancake as thick as its puddle
		// all across and closed at its rim (the user, 2026-12-08: as a vessel's pool, not a lens): a stream's shape along
		// the floor, its section as deep as its round and as high as its thickness, drawn on at no narrowing (`draws`
		// endless: a stream's thread never forms), its ends its own noses. No thinner than a pixel and a tenth.
		const auto pancake = [&](const LabView::PuddleView &p, const std::string &id, const LayerView &made) {
			if (stream_tubes.size() >= stream_tubes.capacity() || streams.size() >= streams.capacity() || !(p.radius_cm > 0.0)) {
				return;
			}
			ItemView v;
			v.id = id;
			v.celsius = made.celsius;
			v.liquid_ml = made.liquid_ml;
			const double half = std::max(0.5 * p.thick_cm, 0.55 / ppc);
			const tubing::Point points[2] = { tubing::Point{ p.x_cm - p.radius_cm, half }, tubing::Point{ p.x_cm + p.radius_cm, half } };
			OpticsTube tube;
			tube.path = tubing::plane_path(points, 0.0);
			tube.stream.a0 = p.radius_cm;
			tube.stream.b0 = half;
			tube.stream.head = 1.0;
			tube.stream.draws = 1.0e9;
			tube.stream.leaves = 0.0;
			trace::Shape tried;
			if (!tube.path.good() || !trace::stream(tube.path, tube.stream, tried)) {
				return;
			}
			tube.bore = 0.02 * tried.bore;
			OpticsTube::Slug all;
			all.to = tube.path.length();
			all.liquid = true;
			tube.slugs.push_back(all);
			stream_tubes.push_back(std::move(tube));
			streams.push_back(of_stream(v, id, false, STREAM_PI * p.radius_cm * p.radius_cm * 2.0 * half, &made));
			OpticsBody body;
			body.item = &streams.back();
			body.tubing = &stream_tubes.back();
			body.x = BENCH.x;
			body.y = bench_foot;
			body.layer = 0;
			body.apart = true;
			bodies.push_back(body);
		};
		// a puddle on its way from `was` to `is`, `u` of the way: its place and size, and its matter's concentrations
		const auto between = [](const LabView::PuddleView &was, const LabView::PuddleView &is, double u) {
			LabView::PuddleView out = was;
			out.x_cm = was.x_cm + u * (is.x_cm - was.x_cm);
			out.radius_cm = was.radius_cm + u * (is.radius_cm - was.radius_cm);
			out.thick_cm = was.thick_cm + u * (is.thick_cm - was.thick_cm);
			const double ml = was.made.liquid_ml + u * (is.made.liquid_ml - was.made.liquid_ml);
			out.made.liquid_ml = ml;
			out.made.celsius = was.made.celsius + u * (is.made.celsius - was.made.celsius);
			out.made.contents.clear();
			const auto add = [&](const LayerView &of, double share) {
				if (!(of.liquid_ml > 0.0) || !(share > 0.0)) {
					return;
				}
				for (const SubstanceView &s : of.contents) {
					const double k = share * ml / of.liquid_ml; // (its concentration, times the drawn volume)
					auto same = std::find_if(out.made.contents.begin(), out.made.contents.end(), [&](const SubstanceView &t) { return t.species == s.species && t.phase == s.phase; });
					if (same == out.made.contents.end()) {
						SubstanceView t = s;
						t.mol = t.g = t.ml = 0.0;
						t.particles = 0;
						out.made.contents.push_back(t);
						same = out.made.contents.end() - 1;
					}
					same->mol += k * s.mol;
					same->g += k * s.g;
					same->ml += k * s.ml;
				}
			};
			add(was.made, 1.0 - u);
			add(is.made, u);
			return out;
		};
		for (size_t k = 0; k < view.puddles.size(); ++k) {
			const LabView::PuddleView &p = view.puddles[k];
			const LabView::MergeView *m = merging[k];
			if (m == nullptr) {
				pancake(p, p.id, p.made);
				continue;
			}
			// the one kept goes over to the merged puddle; the one gone slides into it, to nothing at its centre
			const double t = std::clamp((m->since_s + ahead) / 0.5, 0.0, 1.0), u = t * t * (3.0 - 2.0 * t);
			const LabView::PuddleView kept = between(m->kept, p, u);
			pancake(kept, p.id, kept.made);
			LabView::PuddleView into = p;
			into.radius_cm = 0.0;
			const LabView::PuddleView gone = between(m->gone, into, u);
			if (gone.radius_cm * ppc > 0.5) {
				pancake(gone, p.id + "~merging", gone.made);
			}
		}
	}
	// A stream's stretch: its path's shape from `begins` to `ends` along it (cm), in its form. (Stage 208) Of `made`'s
	// liquid; or, given `along` (what it is made of from where it leaves on, each to where along its path, cm), each of
	// those a band of its own liquid along it, as a tube's slugs are
	struct Along {
		double to_cm = 0.0;
		LayerView made;
	};
	// (Stage 208) how unlike two liquids are: of the species each holds at a ten-thousandth of its most concentrated or
	// more, the most any differs in its concentration, over the greater (0: the same; 1: one has what the other has not)
	const auto unlike = [](const LayerView &a, const LayerView &b) {
		if (!(a.liquid_ml > 0.0) || !(b.liquid_ml > 0.0)) {
			return a.liquid_ml > 0.0 || b.liquid_ml > 0.0 ? 1.0 : 0.0;
		}
		double most = 0.0, apart = 0.0;
		for (const LayerView *l : { &a, &b }) {
			for (const SubstanceView &s : l->contents) {
				most = std::max(most, s.mol / l->liquid_ml);
			}
		}
		const auto molar = [](const LayerView &l, const std::string &species) {
			for (const SubstanceView &s : l.contents) {
				if (s.species == species) {
					return s.mol / l.liquid_ml;
				}
			}
			return 0.0;
		};
		for (const LayerView *l : { &a, &b }) {
			for (const SubstanceView &s : l->contents) {
				const double ca = molar(a, s.species), cb = molar(b, s.species), more = std::max(ca, cb);
				if (more >= 1.0e-4 * most && more > 0.0) {
					apart = std::max(apart, std::fabs(ca - cb) / more);
				}
			}
		}
		return apart;
	};
	// (Stage 208) `b` poured into `a`: its liquid and each of its species added
	const auto add_into = [](LayerView &a, const LayerView &b) {
		a.liquid_ml += b.liquid_ml;
		for (const SubstanceView &s : b.contents) {
			auto row = std::find_if(a.contents.begin(), a.contents.end(), [&](const SubstanceView &r) { return r.species == s.species; });
			if (row == a.contents.end()) {
				a.contents.push_back(s);
			} else {
				row->mol += s.mol;
				row->g += s.g;
				row->ml += s.ml;
			}
		}
	};
	// (Stage 475) a powder in the air: its stream's own body, its grains a cloud through it (held up in nothing, so bending
	// nothing: of no liquid's index), as wide as it runs as it stands
	const auto of_powder = [&](const ItemView &v, const std::string &id, double cm3) {
		ItemView stream = of_stream(v, id, true, cm3);
		stream.liquid_ml = cm3;
		stream.solid_ml = contents::PACKING * cm3;
		stream.suspended = 1.0;
		return stream;
	};
	const auto run_of = [&](const ItemView &v, const std::string &id, const chem::Path &path, trace::Stream form, double begins, double ends, int layer, bool apart, const LayerView *made = nullptr,
								const std::vector<Along> *along = nullptr, bool powder = false) {
		const double whole = path.good() ? 100.0 * path.length() : 0.0;
		ends = std::min(ends, whole);
		begins = std::max(begins, 0.0);
		if (!(ends > begins + 1.0e-3) || stream_tubes.size() >= stream_tubes.capacity() || streams.size() >= streams.capacity()) {
			return false;
		}
		OpticsTube tube;
		tube.path = path;
		trace::Shape tried;
		// (a stretch thicker somewhere than its shoulder is tight has no shape: its profile brought toward its form's own
		// until it has one)
		bool shaped = false;
		for (int tries = 0; tries < 4 && !shaped; ++tries) {
			shaped = trace::stream(tube.path, form, tried, nullptr, ends / 100.0, begins / 100.0);
			if (!shaped) {
				for (double &share : form.profile) {
					share = share > 1.0 ? 1.0 + 0.4 * (share - 1.0) : share;
				}
			}
		}
		if (!shaped) {
			return false;
		}
		tube.stream = form;
		tube.bore = 0.02 * tried.bore;
		const bool banded = along != nullptr && along->size() > 1;
		for (size_t j = 0; banded && j < along->size(); ++j) {
			OpticsTube::Slug part;
			part.to = j + 1 == along->size() ? tube.path.length() : std::min((*along)[j].to_cm / 100.0, tube.path.length());
			part.liquid = true;
			part.layer = static_cast<int>(j);
			tube.slugs.push_back(part);
		}
		if (!banded) {
			OpticsTube::Slug all;
			all.to = tube.path.length();
			all.liquid = true;
			tube.slugs.push_back(all);
		}
		stream_tubes.push_back(std::move(tube));
		const double cm3 = STREAM_PI * form.a0 * form.b0 * (ends - begins);
		streams.push_back(powder ? of_powder(v, id, cm3) : of_stream(v, id, false, cm3, along != nullptr && !along->empty() ? &along->front().made : made));
		for (size_t j = 0; banded && j < along->size(); ++j) {
			streams.back().layers.push_back((*along)[j].made);
		}
		OpticsBody body;
		body.item = &streams.back();
		body.tubing = &stream_tubes.back();
		body.tubing_from = begins / 100.0;
		body.tubing_to = ends / 100.0;
		body.x = BENCH.x; // (a path's body: the bench's own origin, as a tubing's)
		body.y = bench_foot;
		body.layer = layer;
		body.apart = apart;
		bodies.push_back(body);
		return true;
	};
	// (GAME_SPEC §12.3, A drop) What a stream has broken into, from the row `row` where it breaks at the speed `fast`
	// (cm/s): each drop one wavelength of the thread there (Rayleigh's: 2 pi a / 0.697 long, a drop 1.89 a in radius),
	// one leaving every wavelength's time, as far on as its speed there and its fall since have brought it. The first
	// of them left `clock mod that time` ago: a closed form of the lab's clock. A drop grows out of the thread's end:
	// as thick as the thread as it leaves, whole a wavelength's time on. Those between the rows `row_lo` and `row_hi`
	// (where its liquid is in the air); `count` the item's so far. (Stage 208) Each of what its liquid is made of where
	// it is (`made`: each down to its row, from the top), else its vessel's.
	const auto broken_from = [&](const ItemView &v, float x, float row, float row_lo, float row_hi, double ml_s, double fast, int layer, int &count,
									 const std::vector<std::pair<double, const LayerView *>> *made = nullptr) {
		if (!(ml_s > 0.0) || !(fast > 0.0)) {
			return;
		}
		const double thread = std::sqrt(ml_s / (STREAM_PI * fast));
		const double each = 2.0 * STREAM_PI * thread / drops::fastest_ka() / fast; // s between two drops
		const double ball_cm = drops::thread_drop_cm(thread);
		double since = std::fmod(seconds_of_ticks(view.ticks) + ahead, each);
		for (int k = 0; k < 4 * BROKEN_MOST && count < BROKEN_MOST; ++k, since += each) {
			const double radius = thread + (ball_cm - thread) * std::min(since / each, 1.0);
			const double middle = static_cast<double>(row) + (fast * since + 0.5 * contents::GRAVITY * since * since) * ppc;
			if (middle + radius * ppc > static_cast<double>(row_hi)) {
				break;
			}
			if (middle < static_cast<double>(row_lo)) {
				continue;
			}
			const LayerView *its = nullptr;
			for (size_t j = 0; made != nullptr && j < made->size(); ++j) {
				its = (*made)[j].second;
				if (middle <= (*made)[j].first) {
					break;
				}
			}
			blob(v, v.id + "~broken" + std::to_string(count++), bench_cm_x(x), bench_cm_z(static_cast<float>(middle)), 0.0, -1.0, radius, radius, radius, layer, its);
		}
	};
	// (Stage 720, GAME_SPEC §12.3) a heap tipped out: the lab moves it at once, with nothing in the air. Its grains are
	// seen to fall as it leaves its vessel (Flowing::Heaped, TIP_S): its vessel as it was given a powder's stream of
	// them, all of them left by the time the last can land, falling over the mouth of the vessel gaining a heap at the
	// same moment, of each species it lost
	std::deque<ItemView> tipping;
	const auto tipped_out = [&](int i) -> const ItemView * {
		const ItemView &v = view.items[static_cast<size_t>(i)];
		const auto f = i < supply_base && v.kind == "vessel" && v.aloft.empty() ? flowing.find(v.id) : flowing.end();
		for (const Flowing::Heaped &h : f != flowing.end() ? f->second.heaped : std::vector<Flowing::Heaped>{}) {
			const double t = eased_s(h.at);
			if (h.gained || !(t >= 0.0 && t < TIP_S)) {
				continue;
			}
			int into = -1;
			for (int j = 0; j < supply_base && j < static_cast<int>(view.items.size()) && into < 0; ++j) {
				const auto g = j != i ? flowing.find(view.items[static_cast<size_t>(j)].id) : flowing.end();
				// (Stage 1147: into a heap seen growing; one too thin to see grow, a residue onto a filter's cake, takes it with no
				// stream: a vessel held over another by a command draws its stream a layer nearer, and the hold's end moved it back at once)
				if (g != flowing.end() && std::any_of(g->second.heaped.begin(), g->second.heaped.end(), [&](const auto &other) { return other.gained && other.seen && other.since == h.since; })) {
					into = j;
				}
			}
			if (into < 0) {
				continue;
			}
			ItemView &tipped = tipping.emplace_back(v);
			std::erase_if(tipped.contents, [](const SubstanceView &c) { return c.phase == 's' && !c.wall; });
			double ml = 0.0;
			for (const SubstanceView &d : h.of) {
				if (d.ml < 0.0) {
					SubstanceView c = d;
					c.ml = -d.ml;
					c.mol = -d.mol;
					c.g = -d.g;
					c.particles = -d.particles;
					tipped.contents.push_back(c);
					ml += c.ml;
				}
			}
			// (Stage 1147) how far its grains fall as they are drawn: from its foot over what it is held over; one not over it, from a
			// lip's gap over that vessel's mouth (as its stream is drawn, below) down to the surface they land on. Timed by its
			// foot's height alone, a residue tipped from the bench fell 2 cm in its time, and the rest of its drawn fall was cut
			// as its tip ended (separate 7, by 80.9). (Stage 1190) on the surface under the column it falls from, a stirred one's cone
			const Rect into_r = seen(into);
			const float from_row = h.held_over ? seen(i).y + seen(i).h : into_r.y - LIP_GAP;
			const double fall_cm = std::max(static_cast<double>(lands_at(into, into_r, seen(i).cx()) - from_row) / ppc, 2.0);
			ItemView::Aloft a;
			a.solid = true;
			a.falls_s = std::sqrt(2.0 * fall_cm / contents::GRAVITY); // (Stage 1147: GRAVITY is in cm/s^2; a metre's fall was taken, a tenth as long)
			const double leaves_s = std::max(TIP_S - a.falls_s, 0.5 * TIP_S);
			a.began_s = t;
			a.ended_s = std::max(t - leaves_s, 0.0);
			a.open = t < leaves_s;
			a.ml = ml * (a.began_s - a.ended_s) / leaves_s;
			a.turn = TIP_TURN;
			a.head_cm = TIP_HEAD_CM;
			tipped.aloft = { a };
			tipped.solid_ml = ml;
			tipped.lands_into = into;
			// (Stage 1147) its stream on the layer it began on: a command's hold that ends while its grains are in the air moved
			// them a layer back at once, their part over the funnel cut (separate 7, by 80.9)
			tipped.pours_into = h.held_over ? into : -1;
			return a.ml > 0.0 ? &tipped : nullptr; // (none yet in the air, as the tip is first seen: no stream)
		}
		return nullptr;
	};
	// (Stage 1857) what is in an outlet's stem (note_stem): a column of what left last, as wide as the stem's bore, standing in
	// its glass: from its tip up, and from its cone or its tap down; one where they meet
	for (int i = 0; i < supply_base && i < static_cast<int>(view.items.size()); ++i) {
		const ItemView &v = view.items[static_cast<size_t>(i)];
		const double tall = v.kind == "vessel" && vessel_body[static_cast<size_t>(i)] >= 0 && !hidden(i) ? stem_cm(glass_of(v)) : 0.0;
		const auto f = tall > 0.0 ? flowing.find(v.id) : flowing.end();
		if (f == flowing.end() || !(f->second.stem.of.liquid_ml > 0.0)) {
			continue;
		}
		const std::array<double, 2> at = stem_at(f->second.stem);
		const double whole = tall + STEM_INTO_CM; // (from within the liquid over it: its rounded top, and a cone's point, show no gap)
		const Rect r = seen(i);
		float angle = 0, pivot_x = 0, pivot_y = 0;
		const bool tipped = turned(i, r, angle, pivot_x, pivot_y);
		const auto place = [&](double up_cm) { // (on its axis, as it is turned)
			const float x = r.cx(), y = r.y + r.h - static_cast<float>(up_cm * ppc);
			if (!tipped) {
				return tubing::Point{ bench_cm_x(x), bench_cm_z(y) };
			}
			const float dx = x - pivot_x, dy = y - pivot_y, c = static_cast<float>(chem::portable::cos(angle)), sn = static_cast<float>(chem::portable::sin(angle));
			return tubing::Point{ bench_cm_x(pivot_x + dx * c - dy * sn), bench_cm_z(pivot_y + dx * sn + dy * c) };
		};
		const tubing::Point points[2] = { place(whole), place(0.0) };
		const chem::Path path = tubing::plane_path(points, 0.0);
		if (!path.good()) {
			continue;
		}
		trace::Stream form;
		form.a0 = form.b0 = 0.5 * glass_of(v)->tip_bore;
		form.head = 1.0e6; // (no thinner on its way down: it fills its bore)
		form.leaves = 0.0;
		form.least = 0.55 / ppc;
		const auto column = [&](const char *part, double from_cm, double to_cm) {
			if (run_of(v, v.id + part, path, form, from_cm, to_cm, bodies[static_cast<size_t>(vessel_body[static_cast<size_t>(i)])].layer, false, &f->second.stem.of)) {
				bodies.back().within = vessel_body[static_cast<size_t>(i)];
			}
		};
		if (at[1] <= at[0]) {
			column("~stem", 0.0, whole);
		} else {
			column("~stem", 0.0, (1.0 - at[1]) * whole);
			column("~plug", (1.0 - at[0]) * whole, whole);
		}
	}
	for (int i = 0; i < static_cast<int>(view.items.size()); ++i) {
		const ItemView *tipped = tipped_out(i);
		const ItemView &v = tipped != nullptr ? *tipped : view.items[static_cast<size_t>(i)];
		// (Stage 720) a tip's grains are timed by the view itself (eased_s: what of the lab's steps it shows), not drawn on
		// past it by what the frame owes the lab: a frame composed before its steps and one after draw them alike
		const double its_ahead = tipped != nullptr ? 0.0 : ahead;
		const bool tap = v.kind == "water_tap"; // (Stage 1164) its nozzle's: a tip with no glass of its own
		const glass::Vessel *made = v.glassware.empty() ? nullptr : glass::find(v.glassware, v.nominal_ml);
		if ((made == nullptr && !tap) || hidden(i) || (v.aloft.empty() && !(v.hangs_ml > 0.0))) {
			continue;
		}
		// what it lets go into: the vessel its air lands in; with none aloft, the one it is held or stands over
		const int into = v.lands_into >= 0 ? v.lands_into : v.pours_into >= 0 ? v.pours_into : v.drains_to;
		if ((into < 0 && !tap) || into >= static_cast<int>(view.items.size())) {
			continue;
		}
		// (Stage 172: a vessel a command holds over another is held as a hand's is, a layer nearer the eye, its stream with it;
		// Stage 1354: its stream on its glass's own layer, by the one rule: held still over the crucible its glass was the
		// hand's and its stream the bench's, behind that glass, until the hand let go)
		const Rect from_r = seen(i), to_r = into < 0 ? from_r : !tap && view.items[static_cast<size_t>(into)].kind == "water_tap" ? tap_sink(seen(into)) : seen(into); // (Stage 1844: a sink's rim)
		const int layer = nearer_eye(i, from_r) ? 1 : 0;
		const bool at_lip = v.pours_into >= 0 && !v.inverted, at_tip = tap || v.drains_to >= 0 || (v.pours_into >= 0 && v.inverted);
		// where it leaves, on the screen: a lip's edge as the vessel is turned, and the axis its stream comes down on;
		// a tip's foot on its vessel's axis. A vessel no longer over what its air lands in: where it was (over the
		// middle of that vessel, a lip's gap over its mouth)
		// (a lip's edge is where its vessel's turn has it, about the lip's tip, which stays: what left at another turn left
		// from where the edge was then, whatever the vessel has done since)
		float tip_row = to_r.y - LIP_GAP, axis = to_r.cx(), lip_dx = 0.0f, lip_dy = 0.0f;
		int side = to_r.cx() < rect(i).cx() ? -1 : 1;
		if (at_lip || !at_tip) {
			float lx = 0, ly = 0, tx = 0, ty = 0, angle = 0, pivot_x = 0, pivot_y = 0;
			side = at_lip ? side_of(i) : side;
			if (lip_in(i, side, lx, ly, tx, ty)) {
				lip_dx = lx - tx;
				lip_dy = ly - ty;
				if (at_lip && turned(i, from_r, angle, pivot_x, pivot_y)) {
					tip_row = pivot_y;
					axis = pivot_x + stream_reach(i);
				}
			}
		} else {
			tip_row = from_r.y + from_r.h;
			axis = from_r.cx();
			if (tap) {
				tap_mouth(from_r, axis, tip_row);
			}
		}
		const float land = into >= 0 && view.items[static_cast<size_t>(into)].kind == "water_tap" ? to_r.y + to_r.h : into >= 0 ? lands_at(into, to_r, axis) : from_r.y + from_r.h; // (Stage 1190: on the surface where its axis meets it, a stirred one's cone; Stage 1164: a tap's with nothing under it, the floor)
		const auto row_at = [&](double turn) { return turn > 0.0 ? tip_row + lip_dx * static_cast<float>(chem::portable::sin(side * turn)) + lip_dy * static_cast<float>(chem::portable::cos(side * turn)) : tip_row; };
		const double axis_x = bench_cm_x(axis);
		const double tip_bore = tap ? 0.1 * instruments::water_tap().bore_mm : v.inverted ? made->cap_bore * std::sqrt(std::max(v.cap, 1.0e-6) * 0.61) : made->tip_bore > 0.0 ? made->tip_bore : 0.3;
		const double least = 0.55 / ppc;
		// how a bit of it left (the lab's model, by what the lab kept of it), and the path that stream has on the screen:
		// a lip's from behind the lip, out over it, round its shoulder and down the axis; a tip's straight down
		const auto exit_of = [&](const ItemView::Aloft &a) {
			const double seconds = a.began_s - a.ended_s, ml_s = seconds > 0.0 ? a.ml / seconds : 0.0;
			return a.turn > 0.0 && made != nullptr ? stream::lip(*made, side, a.turn, a.head_cm, ml_s) : stream::tip(tip_bore, ml_s);
		};
		struct Way {
			chem::Path path;
			double back = 0.0; // how far along it its stream leaves
		};
		const auto way_of = [&](const stream::Exit &e, bool lip, float exit_row) {
			const double exit_z = bench_cm_z(exit_row);
			Way w;
			if (!lip) {
				w.back = 2.0 * e.b0; // (begun within the tip's glass)
				const tubing::Point points[2] = { tubing::Point{ axis_x, exit_z + w.back }, tubing::Point{ axis_x, std::min(bench_cm_z(land), exit_z - 0.2) - 0.1 } };
				w.path = tubing::plane_path(points, 0.0);
				return w;
			}
			constexpr double QUARTER = 1.5707963267948966;
			const double way_x = side * chem::portable::cos(e.dip), way_z = -chem::portable::sin(e.dip);
			// its centre-line over the lip where this stream leaves so as to come down on the axis; where its way out meets
			// the axis it turns down
			const double over_x = axis_x - side * (e.reach - e.b0 * chem::portable::sin(e.dip)), over_z = exit_z + e.rise;
			const double turn_z = over_z - chem::portable::tan(e.dip) * std::fabs(axis_x - over_x), tangent = e.bend * chem::portable::tan(0.5 * (QUARTER - e.dip));
			// (down to the surface, with room for its shoulder whatever is under it: it is drawn no further than it has come)
			const double low_z = std::min(bench_cm_z(land), turn_z - tangent - 0.3);
			const tubing::Point points[3] = { tubing::Point{ over_x - e.back * way_x, over_z - e.back * way_z }, tubing::Point{ axis_x, turn_z }, tubing::Point{ axis_x, low_z } };
			w.back = e.back;
			w.path = tubing::plane_path(points, e.bend);
			return w;
		};
		// how far along a stream's drawn path, from where it leaves, a bit of it is that left `seconds` ago: by the
		// lab's account of its fall (as far along its own path as the time allows, landing after `falls_s`), on the
		// drawn path, whose shoulder is the stream's own and whose fall is as long as the screen has the surface under it
		const auto drawn_along = [&](const stream::Exit &e, const stream::Exit &run, double under_cm, double seconds, double falls_s, double from_cm_s) {
			const double s = stream::along(e, std::min(std::max(seconds, 0.0), falls_s), from_cm_s), all = stream::along(e, falls_s, from_cm_s), foot = stream::foot(e);
			const double drawn_all = stream::along_to(run, under_cm), drawn_foot = std::min(stream::foot(run), drawn_all);
			if (!(all > 0.0)) {
				return 0.0;
			}
			if (!(all > foot)) {
				return drawn_all * s / all; // (the lab lands it on its shoulder)
			}
			return s <= foot ? (foot > 0.0 ? drawn_foot * s / foot : 0.0) : drawn_foot + (drawn_all - drawn_foot) * (s - foot) / (all - foot);
		};
		const auto form_of = [&](const stream::Exit &e, const Way &w) {
			trace::Stream form;
			form.a0 = e.a0;
			form.b0 = e.b0;
			form.head = e.head;
			form.draws = e.draws;
			form.leaves = w.back;
			form.least = least;
			return form;
		};
		// (Stage 264) how long ago a bit's front left, at the frame's clock; a bit whose front the lab has landed, or lands
		// within what the frame owes the lab, is landed: the bit ahead of it, whose tail left as its front did, landed in
		// the lab's step and is gone from the air, so drawn at a frame's clock behind the lab's, its stream would stop
		// short of the surface for the frames the step spans (each bit's fall a little its own: within a step of the other's)
		const auto front_s = [&](const ItemView::Aloft &b) { return b.began_s + std::max(-its_ahead, 0.0) >= b.falls_s ? std::max(b.began_s + its_ahead, b.falls_s) : b.began_s + its_ahead; };
		int beads = 0, tails = 0;
		// (Stage 208) what each bit is made of: its own (what left); what has not left yet, the layer it leaves from
		const LayerView *leaving = v.leaving.liquid_ml > 0.0 && !v.leaving.contents.empty() ? &v.leaving : nullptr;
		const auto made_of = [](const ItemView::Aloft &a) -> const LayerView * { return a.made.liquid_ml > 0.0 && !a.made.contents.empty() ? &a.made : nullptr; };
		// (Stage 1743, SM1) what a tip drips, by volume: from nothing as it begins to
		const auto drips_from = flowing.find(v.id);
		// (Stage 1857) and from a stem as what comes down it reaches the tip: its last fifth of the way
		const double arrived = drips_from != flowing.end() && at_tip && !v.inverted && drips_from->second.stem.fills && stem_cm(made) > 0.0 ? smooth_share(std::clamp((eased_s(drips_from->second.stem.at) / STEM_FILLS_S - 0.8) / 0.2, 0.0, 1.0)) : 1.0;
		const double swelled = arrived * (drips_from != flowing.end() ? smooth_share(eased_u(drips_from->second.drip)) : 1.0);
		// --- what stands out over a lip toward its next drop, and the drop that hangs at a tip
		if (v.hangs_ml > 0.0 && v.drop_ml > 0.0 && v.liquid_ml > 0.0 && (at_lip || at_tip)) {
			if (at_lip) {
				// the stream's path's beginning: as long as holds what is owed (an ellipsoid of the lip's section that long
				// holds it: what the drop is as it leaves)
				const stream::Exit e = stream::lip(*made, side, v.turn, v.head_cm, 0.0);
				const Way w = way_of(e, true, row_at(v.turn));
				const double out = v.hangs_ml / (2.0 / 3.0 * STREAM_PI * e.a0 * e.b0);
				run_of(v, v.id + "~stream", w.path, form_of(e, w), 0.0, w.back + out, layer, false, leaving);
			} else {
				const double radius = chem::portable::cbrt(0.75 * swelled * v.hangs_ml / STREAM_PI);
				blob(v, v.id + "~drop", axis_x, bench_cm_z(tip_row) - std::max(radius, least), 0.0, -1.0, radius, radius, radius, layer, leaving);
			}
		}
		// --- what is aloft, the last to leave first
		int drops_seen = 0;
		for (size_t k = v.aloft.size(); k-- > 0;) {
			const ItemView::Aloft &a = v.aloft[k];
			const bool lip = a.turn > 0.0;
			const float exit_row = row_at(a.turn);
			const double exit_z = bench_cm_z(exit_row), under_cm = static_cast<double>(land - exit_row) / ppc;
			if (a.solid) {
				// (Stage 475; the user, 2026-12-14: "the pouring animation should look similar for now") a powder's: as a
				// liquid's stream, along the path it takes from where it left (leaving still: from the lip as it is now), as
				// wide as it ran as it stands (its gaps and all), from its top to its front
				const double seconds = a.began_s - a.ended_s, ml_s = seconds > 0.0 ? a.ml / seconds / contents::PACKING : 0.0;
				const stream::Exit e = lip ? stream::lip(*made, side, a.turn, a.head_cm, ml_s) : stream::tip(tip_bore, ml_s);
				const bool leaves_still = a.open && lip && at_lip;
				const stream::Exit run = leaves_still ? stream::lip(*made, side, v.turn, head_now(v), pours_now(v)) : e;
				const float run_row = leaves_still ? row_at(v.turn) : exit_row;
				const double run_under = static_cast<double>(land - run_row) / ppc;
				const Way w = way_of(run, lip, run_row);
				const double top = leaves_still ? -w.back : drawn_along(e, run, run_under, (a.ended_s + its_ahead), a.falls_s, -1.0);
				const double front = drawn_along(e, run, run_under, front_s(a), a.falls_s, -1.0);
				if (w.path.good()) {
					run_of(v, v.id + (a.open ? "~stream" : "~tail" + std::to_string(tails++)), w.path, form_of(run, w), w.back + top, w.back + front, layer, false, nullptr, nullptr, true);
				}
				continue;
			}
			if (a.drop) {
				if (drops_seen >= DROPS_MOST) {
					continue;
				}
				const std::string id = v.id + "~drop" + std::to_string(++drops_seen);
				const double whole = chem::portable::cbrt(0.75 * (lip ? 1.0 : swelled) * a.ml / STREAM_PI);
				// (Stage 1190, GAME_SPEC §11 A falling drop seen; SM1: the user, "a sudden shift in colour, shape and size")
				// the body that hung, of the pass as it was: its liquid's own colour through its own thickness, its own
				// volume, from where it hung; drawn long by what it fell in the frame's lab time (Stage 1087's smear, so that
				// it is seen), from where it was then to where it is, by the lab's account of its fall, so that its front
				// meets the surface drawn under it as the lab lands it. Leaving, it is the ball that hung; it lengthens as it
				// speeds up, never at once
				// (Stage 1190, SM1) from where it hung: the lab lets a drop go within its step, so the frame that first draws it
				// falling can find it most of a step on, fallen and smeared at once. Drawn from rest at that frame, its age runs
				// faster by what it was then, so that it lands when the lab lands it (`falls_s`), never at once
				const double age = a.began_s + its_ahead;
				double first = age;
				{
					const std::string key = v.id + "@" + std::to_string(std::llround((seconds_of_ticks(view.ticks) - a.began_s) * 1.0e6));
					const auto known = fall_first.find(key);
					if (known != fall_first.end()) {
						first = std::min(known->second.first, age);
						known->second.second = frames_made;
					} else if (records_falls) {
						fall_first[key] = { age, frames_made };
					}
				}
				const auto caught_up = [&](double seconds) { return a.falls_s > first ? std::max(seconds - first, 0.0) * a.falls_s / (a.falls_s - first) : seconds; };
				const double since = caught_up(age), before = caught_up(age - fall_exposure);
				const auto row_of = [&](double z) { return exit_row + static_cast<float>((exit_z - z) * ppc); };
				const auto column_of = [&](double x) { return static_cast<float>(BENCH.x + x * ppc); };
				const LayerView *its = made_of(a);
				// (Stage 1190) a layer nearer the eye than its vessel, as a held vessel's stream is: the pass meets one thing of
				// a layer on a pixel's line, the first it meets, so over the vessel it falls into, whose front wall is met first,
				// a drop of the same layer was not drawn at all (Stage 174's "not seen", which Stage 1087 laid a mask over). So
				// it is seen down to the surface, and through it what is behind it, the vessel too
				const int fall_layer = std::min(layer + 1, OPTICS_LAYERS - 1);
				if (!lip) {
					// a tip's: what hung, falling from where it hung (its middle, cm)
					const stream::Exit e = stream::tip(tip_bore, 0.0);
					const auto middle = [&](double seconds) {
						const double fallen = std::min(drawn_along(e, e, under_cm, seconds, a.falls_s, a.cm_s), std::max(under_cm - whole, 0.0));
						return exit_z - std::max(whole, least) - fallen;
					};
					const double head = middle(since), tail = std::max(middle(before), head);
					// (Stage 1190, the coordinator's specks: drawn long, it bent as a rod, and what lay behind it came through in
					// fragments; the place a streak crosses has its ball over it for 2 r of its length, and is seen straight the
					// rest of the frame: it bends by that share)
					const double long_half = whole + 0.5 * (tail - head);
					blob(v, id, axis_x, 0.5 * (head + tail), 0.0, -1.0, long_half, whole, whole, fall_layer, its, long_half > 0.0 ? whole / long_half : 1.0);
					if (records_falls) {
						falls.push_back(fall_of(v, its, id, column_of(axis_x), row_of(head), column_of(axis_x), row_of(tail), static_cast<float>(whole * ppc), 2.0 * whole));
					}
					continue;
				}
				// a lip's: what stood out over the lip, let go: as long as an ellipsoid of the lip's section as it leaves,
				// round a moment on (its liquid's own time to draw itself round), along the path its stream has
				const stream::Exit e = stream::lip(*made, side, a.turn, a.head_cm, 0.0);
				const Way w = way_of(e, true, exit_row);
				if (!w.path.good()) {
					continue;
				}
				const double out = a.ml / (2.0 / 3.0 * STREAM_PI * e.a0 * e.b0);
				const double round_s = v.capillary_cm > 0.0 ? 2.0 * std::sqrt(whole * whole * whole / (contents::GRAVITY * v.capillary_cm * v.capillary_cm)) : 0.02;
				const double rounded = std::min(since / round_s, 1.0), u = rounded * rounded * (3.0 - 2.0 * rounded);
				const auto toward = [&](double from, double to) { return from * chem::portable::pow(to / from, u); };
				const double half = toward(0.5 * out, whole), thick = toward(e.b0, whole);
				const auto along_path = [&](double seconds) { return std::min(w.back + 0.5 * out + drawn_along(e, e, under_cm, seconds, a.falls_s, a.cm_s), w.back + stream::along_to(e, under_cm)); };
				const double longer = std::max(half - thick, 0.0);
				const chem::Point3 head = w.path.point(std::min((along_path(since) + longer) / 100.0, w.path.length()));
				const chem::Point3 tail = w.path.point(std::min(std::max(along_path(before) - longer, 0.0) / 100.0, w.path.length()));
				{ // (Stage 1190) its body: about the middle of its way in the frame, as long as it is and what it went
					const double mid = std::min(0.5 * (along_path(since) + along_path(before)) / 100.0, w.path.length());
					const chem::Point3 at = w.path.point(mid), heads = w.path.tangent(mid);
					const double long_half = half + 0.5 * std::max(along_path(since) - along_path(before), 0.0);
					blob(v, id, 100.0 * at.x, 100.0 * at.z, heads.x, heads.z, long_half, toward(e.a0, whole), thick, fall_layer, its, long_half > 0.0 ? half / long_half : 1.0);
				}
				if (records_falls) {
					falls.push_back(fall_of(v, its, id, column_of(100.0 * head.x), row_of(100.0 * head.z), column_of(100.0 * tail.x), row_of(100.0 * tail.z), static_cast<float>(thick * ppc), 2.0 * whole));
				}
				continue;
			}
			// a stream's stretch: this and those that left before it with no time between. Its path: leaving still, the
			// stream's as its vessel has it now (from the lip where the lip is); in the air, as its last bit left
			size_t first = k;
			while (first > 0) {
				const ItemView::Aloft &before = v.aloft[first - 1];
				if (before.drop || before.solid || (before.turn > 0.0) != lip || std::fabs(before.ended_s - v.aloft[first].began_s) > 1.0e-9) {
					break;
				}
				--first;
			}
			const bool leaves_still = a.open && (at_lip || at_tip);
			const stream::Exit run = !leaves_still ? exit_of(a) : lip ? stream::lip(*made, side, v.turn, head_now(v), pours_now(v)) : stream::tip(tip_bore, v.inverted ? v.pours_ml_s : v.drains_ml_s);
			// (leaving still: from the lip where it is now)
			const float run_row = leaves_still ? row_at(lip ? v.turn : 0.0) : exit_row;
			const double run_under = static_cast<double>(land - run_row) / ppc;
			const Way w = way_of(run, lip, run_row);
			// from where its last bit is (leaving still: from within its vessel) to where its first is
			const double top = leaves_still ? -w.back : drawn_along(exit_of(a), run, run_under, (a.ended_s + its_ahead), a.falls_s, -1.0);
			const ItemView::Aloft &oldest = v.aloft[first];
			// (Stage 353) how long ago a bit of it left, at the frame's clock: landed early (front_s) only where it is its first,
			// the bit with none ahead of it in the air; one behind another is where the frame's time has it, so the colour
			// where one layer gives way to the next does not jump to the surface while what poured before it is still
			// falling below it
			const auto in_air_s = [&](size_t j) { return j == first ? front_s(v.aloft[j]) : v.aloft[j].began_s + its_ahead; };
			const double front = (lip ? 1.0 : arrived) * drawn_along(exit_of(oldest), run, run_under, front_s(oldest), oldest.falls_s, -1.0); // (Stage 1857: no further than its stem has brought it)
			// its length before it breaks: a lip's from its shoulder's foot, by the thread it is there; a tip's from its tip
			const double seconds = a.began_s - a.ended_s, ml_s = leaves_still ? (lip ? pours_now(v) : v.inverted ? v.pours_ml_s : v.drains_ml_s) : seconds > 0.0 ? a.ml / seconds : 0.0;
			const double foot = stream::foot(run), foot_cm_s = std::sqrt(2.0 * contents::GRAVITY * (run.head + stream::foot_fallen(run)));
			const double thread = 2.0 * std::sqrt(run.a0 * run.b0 / std::sqrt(1.0 + stream::foot_fallen(run) / run.head));
			const double breaks = foot + (lip ? breaks_of(v, thread, foot_cm_s) : v.breaks_cm > 0.0 && leaves_still ? v.breaks_cm : breaks_of(v, 2.0 * run.b0, stream::leaves_cm_s(run)));
			const double lands_along = stream::along_to(run, run_under);
			const bool broken = breaks > foot && breaks < lands_along - 0.2; // (only clear of where it lands)
			const double whole_to = broken ? std::min(front, breaks) : front;
			// (Stage 208) what it is made of along it, from where it leaves on: each bit's own, alike ones one (none apart
			// by a fiftieth in any concentration), no more than a tube's slugs (the most alike neighbours one); each to
			// where its first bit is, along its path (cm)
			std::vector<Along> along;
			for (size_t j = k + 1; j-- > first;) {
				const ItemView::Aloft &bit = v.aloft[j];
				const LayerView *its = made_of(bit);
				if (its == nullptr) {
					along.clear(); // (what left before Stage 208 says not: its vessel's)
					break;
				}
				const double to_cm = w.back + drawn_along(exit_of(bit), run, run_under, in_air_s(j), bit.falls_s, -1.0);
				if (along.empty() || unlike(along.back().made, *its) > ALIKE) {
					along.push_back(Along{ to_cm, *its });
				} else {
					add_into(along.back().made, *its);
					along.back().to_cm = to_cm;
				}
			}
			while (along.size() > static_cast<size_t>(trace::SLUGS_MOST)) {
				size_t most = 0;
				double least_apart = 2.0;
				for (size_t j = 0; j + 1 < along.size(); ++j) {
					const double apart = unlike(along[j].made, along[j + 1].made);
					if (apart < least_apart) {
						least_apart = apart;
						most = j;
					}
				}
				add_into(along[most].made, along[most + 1].made);
				along[most].to_cm = along[most + 1].to_cm;
				along.erase(along.begin() + static_cast<std::ptrdiff_t>(most) + 1);
			}
			if (whole_to > top + 1.0e-3 && w.path.good()) {
				// as wide along it as what left when: at each of its profile's places, the rate of the bit that is there over
				// its last bit's, and their speeds there the other way
				// (each bit's middle is where it is on the path, with its rate and the head of the speed it left at; between
				// two middles, straight from the one's to the other's: nothing steps as the bits go by)
				trace::Stream form = form_of(run, w);
				const double from_s = w.back + top, to_s = w.back + whole_to;
				std::vector<std::array<double, 3>> bits; // where, mL/s, head: the last to leave first
				for (size_t j = k + 1; j-- > first;) {
					const ItemView::Aloft &bit = v.aloft[j];
					const stream::Exit e = exit_of(bit);
					const double bit_s = bit.began_s - bit.ended_s;
					const double lo = j == k && leaves_still ? 0.0 : drawn_along(e, run, run_under, (bit.ended_s + its_ahead), bit.falls_s, -1.0), hi = drawn_along(e, run, run_under, in_air_s(j), bit.falls_s, -1.0);
					bits.push_back({ 0.5 * (lo + hi), bit_s > 0.0 ? bit.ml / bit_s : 0.0, e.head });
				}
				if (leaves_still && !bits.empty()) {
					bits.insert(bits.begin(), { 0.0, ml_s, run.head }); // (at the lip: what leaves now)
				}
				for (int n = 0; n < trace::STREAM_NODES; ++n) {
					const double place = (from_s + (to_s - from_s) * n / (trace::STREAM_NODES - 1)) - w.back;
					double rate = ml_s, head = run.head;
					for (size_t j = 0; j < bits.size(); ++j) {
						if (place <= bits[j][0] || j + 1 == bits.size()) {
							const double share = j > 0 && bits[j][0] > bits[j - 1][0] ? std::min(std::max((place - bits[j - 1][0]) / (bits[j][0] - bits[j - 1][0]), 0.0), 1.0) : 1.0;
							const size_t before = j > 0 ? j - 1 : j;
							rate = bits[before][1] + (bits[j][1] - bits[before][1]) * share;
							head = bits[before][2] + (bits[j][2] - bits[before][2]) * share;
							break;
						}
					}
					const double fallen = stream::fallen(run, std::max(place, 0.0));
					form.profile[n] = ml_s > 0.0 ? std::min(std::max(rate / ml_s * std::sqrt((run.head + fallen) / (head + fallen)), 0.02), 50.0) : 1.0;
				}
				run_of(v, v.id + (leaves_still ? "~stream" : "~tail" + std::to_string(tails++)), w.path, form, from_s, to_s, layer, !leaves_still || !lip, nullptr, &along);
			}
			if (broken && front > breaks) {
				// (rows by the height fallen along it from where its centre-line leaves, its rise over the lip's edge)
				const float leaves_row = run_row - static_cast<float>(run.rise * ppc), row = leaves_row + static_cast<float>(stream::fallen(run, breaks) * ppc);
				const float from_row = leaves_row + static_cast<float>(stream::fallen(run, std::max(top, breaks)) * ppc), to_row = leaves_row + static_cast<float>(stream::fallen(run, front) * ppc);
				std::vector<std::pair<double, const LayerView *>> made_down; // (Stage 208) what it is made of, down to each row
				for (const Along &part : along) {
					made_down.emplace_back(static_cast<double>(leaves_row) + stream::fallen(run, std::max(part.to_cm - w.back, 0.0)) * ppc, &part.made);
				}
				broken_from(v, axis, row, from_row, to_row, ml_s, std::sqrt(2.0 * contents::GRAVITY * (run.head + stream::fallen(run, breaks))), layer, beads, &made_down);
			}
			k = first; // (those are drawn)
		}
	}
	// (Stage 264, GAME_SPEC §11 Over the brim; §12) What ran over a vessel's brim, as a lip's liquid goes (the user,
	// 2026-12-07): on the screen's right, from under its surface over the brim's top and down its outside's contour to
	// where it ends (its foot, the lowest the outside comes to, or a bath's surface), one body, its section along it its
	// way's (Stage 265: lab/rivulet.hpp); what came over slowly onto a dry wall, beads, each a drop on the wall; what
	// gathers over the brim toward the next, a drop hanging there; under a raised foot, what falls from it on down the
	// same path, a tip's stream thinning as it speeds, or drops. Where a bead is on the way is the lab's account of its
	// run (the share of its run's time since it came over, of the way's length). At the vessel's right edge a rivulet's width is
	// into the picture: it is drawn across it, by its width, so that it is seen. Upright vessels alone: a turned one's
	// coat is not drawn (TDD_264 Open).
	// a line's places, thinned to those it needs to stay within `tolerance` (cm) of them all (Douglas and Peucker's)
	const auto thinned = [](const std::vector<tubing::Point> &line, double tolerance) {
		if (line.size() <= 2) {
			return line;
		}
		std::vector<char> keep(line.size(), 0);
		keep.front() = keep.back() = 1;
		std::vector<std::pair<size_t, size_t>> spans{ { 0, line.size() - 1 } };
		while (!spans.empty()) {
			const auto [a, b] = spans.back();
			spans.pop_back();
			const double dx = line[b].x - line[a].x, dz = line[b].z - line[a].z, length = chem::portable::hypot(dx, dz);
			double most = -1.0;
			size_t at = a;
			for (size_t n = a + 1; n < b; ++n) {
				const double off = length > 0.0 ? std::fabs(dx * (line[n].z - line[a].z) - dz * (line[n].x - line[a].x)) / length : chem::portable::hypot(line[n].x - line[a].x, line[n].z - line[a].z);
				if (off > most) {
					most = off;
					at = n;
				}
			}
			if (most > tolerance) {
				keep[at] = 1;
				spans.push_back({ a, at });
				spans.push_back({ at, b });
			}
		}
		std::vector<tubing::Point> out;
		for (size_t n = 0; n < line.size(); ++n) {
			if (keep[n]) {
				out.push_back(line[n]);
			}
		}
		return out;
	};
	for (int i = 0; i < static_cast<int>(view.items.size()); ++i) {
		const ItemView &v = view.items[static_cast<size_t>(i)];
		const glass::Vessel *made = v.glassware.empty() ? nullptr : glass::find(v.glassware, v.nominal_ml);
		if (made == nullptr || hidden(i) || (v.coat.empty() && v.coat_way.empty() && v.foot_aloft.empty() && !(v.coat_hangs_ml > 0.0))) {
			continue;
		}
		const Rect r = seen(i); // (Stage 557: where its glass is drawn: on its way, and risen)
		float angle = 0.0f, pivot_x = 0.0f, pivot_y = 0.0f;
		if (int side = 1; turn_drawn(i, r, angle, pivot_x, pivot_y, side) && std::fabs(angle) > 1.0e-4f) {
			continue;
		}
		const int layer = hand_has(i) || lands_in_hand(i, r) ? 1 : 0;
		const struct Nearer { // (Stage 557) as far behind the hand's plane as its glass, wherever the loop leaves it
			std::vector<OpticsBody> &all;
			size_t first;
			float behind;
			~Nearer() {
				for (size_t k = first; k < all.size(); ++k) {
					all[k].depth += all[k].layer == 1 ? behind : 0.0f;
				}
			}
		} nearer{ bodies, bodies.size(), layer == 1 ? behind_hand(i) : 0.0f };
		const float px_glass = r.w / static_cast<float>(2.0 * made->widest()); // (the vessel's pixels a centimetre of its glass)
		const float base_row = r.y + r.h;
		const auto x_of = [&](double radius) { return bench_cm_x(r.cx() + static_cast<float>(radius) * px_glass); };
		const auto z_of = [&](double height) { return bench_cm_z(base_row - static_cast<float>(height) * px_glass); };
		const double least = 0.55 / ppc;
		// its way down its outside, cm along it from the brim's outer edge: the outside's places a fifth of a centimetre
		// apart or more, its ends kept
		const std::vector<rivulet::Place> places = rivulet::down(*made, v.coat_stop_cm);
		std::vector<tubing::Point> wall;
		for (size_t n = 0; n < places.size(); ++n) {
			const tubing::Point at{ x_of(places[n].r), z_of(places[n].y) };
			if (wall.empty() || n + 1 == places.size() || chem::portable::hypot(at.x - wall.back().x, at.z - wall.back().z) >= 0.2) {
				if (n + 1 == places.size() && wall.size() > 1 && chem::portable::hypot(at.x - wall.back().x, at.z - wall.back().z) < 0.2) {
					wall.back() = at;
				} else {
					wall.push_back(at);
				}
			}
		}
		const chem::Path way = wall.size() >= 2 ? tubing::plane_path(wall, 0.05) : chem::Path{};
		const double way_cm = way.good() ? 100.0 * way.length() : 0.0;
		// where a bit is on it that came over `seconds` ago: its share of its run's time, of the way (one speed all the way)
		const auto along = [&](const ItemView::Coat &c, double seconds) { return c.falls_s > 0.0 ? way_cm * std::min(std::max(seconds + ahead, 0.0) / c.falls_s, 1.0) : way_cm; };
		// the brim: its top from the inside's edge to the outside's, its outside's edge where the way begins
		const double brim_y = made->height, r_out = places.empty() ? made->widest() : places.front().r;
		const double r_in = std::min(made->radius_inside(made->height - 1.0e-6), r_out);
		// the wall's outward way at a place along the way (cm): the way's tangent turned a quarter, away from the axis
		const auto outward = [&](double s, double &nx, double &nz) {
			const chem::Point3 t = way.tangent(std::min(std::max(s / 100.0, 0.0), way.length()));
			nx = -t.z;
			nz = t.x;
			if (nx < 0.0) {
				nx = -nx;
				nz = -nz;
			}
		};
		// (Stage 265, the user 2026-12-08: "one continuous rivulet, ... a direct continuation with the stream, they should
		// not be separate paths, but segments/sections of the same path for liquid/droplets to reach down") One path: from
		// under its vessel's surface (one body with it, as a lip's stream), up over the brim's top as high as it is thick,
		// round the brim's outer edge and down its outside as far off it as it is thick, to its foot; held up, round its
		// foot (the lowest its outside comes to: rivulet::down) and straight down to what is under it. Its rivulet is the
		// stretch of that path its way holds (the lab's account of it: lab/rivulet.hpp), one body from its brim (while
		// liquid comes over, from under its surface) to its front, its section along it its way's; what leaves its foot
		// falls on down the same path, a stream thinning as it speeds (while the rivulet runs into it, the rivulet's own
		// body on from its foot: no seam), drops on its line. The path is drawn about its brim's rate's width (a mean over
		// the last quarter second), or its way's mean where that is more (a pour stopped), each length's weighed by its
		// section: a mean, so that a wave down it does not move its whole path, as its widest would; by section, so that a
		// length thinning to nothing leaves it as it goes, not at once
		double half = std::max(v.coat_half_cm, least), deep = std::max(4.0 / 3.0 / STREAM_PI * v.coat_deep_cm, least);
		{
			double halves = 0.0, deeps = 0.0, weights = 0.0;
			for (const ItemView::WayPlace &p : v.coat_way) {
				const double w = p.half_cm * p.deep_cm;
				halves += w * p.half_cm;
				deeps += w * 4.0 / 3.0 / STREAM_PI * p.deep_cm;
				weights += w;
			}
			if (weights > 0.0) {
				half = std::max(half, halves / weights);
				deep = std::max(deep, deeps / weights);
			}
		}
		const double bend = 1.1 * half + 0.005;
		const bool raised = v.foot_lift_cm > 0.0 && !places.empty();
		std::vector<tubing::Point> line;
		line.push_back(tubing::Point{ x_of(r_in) - 3.0 * half - bend, z_of(brim_y) - half });
		line.push_back(tubing::Point{ x_of(0.5 * (r_in + r_out)), z_of(brim_y) + half });
		const double over_cm = chem::portable::hypot(line[1].x - line[0].x, line[1].z - line[0].z);
		// (the outside's places moved out from it along its outward way, as far as it is thick; those within two bends
		// under the brim's top left to the bend round its edge)
		std::vector<tubing::Point> off;
		for (size_t n = 0; n < wall.size(); ++n) {
			const tubing::Point &a = wall[n > 0 ? n - 1 : n], &b = wall[n + 1 < wall.size() ? n + 1 : n];
			const double tx = b.x - a.x, tz = b.z - a.z, length = chem::portable::hypot(tx, tz);
			double nx = length > 0.0 ? -tz / length : 1.0, nz = length > 0.0 ? tx / length : 0.0;
			if (nx < 0.0) {
				nx = -nx;
				nz = -nz;
			}
			const tubing::Point pt{ wall[n].x + half * nx, wall[n].z + half * nz };
			// (nothing under what its vessel stands on: where its way comes down to the bench, it is on the bench; held up,
			// it goes round its foot)
			if (pt.z < line[1].z - 2.0 * bend && (raised || pt.z >= z_of(0.0) + half)) {
				off.push_back(pt);
			}
		}
		// its foot, where what reaches it leaves (the rivulet's centre-line there), and how far under it what it falls onto is
		const tubing::Point foot = raised && !off.empty() ? off.back() : tubing::Point{ x_of(places.empty() ? 0.0 : places.back().r) + 0.5 * least, z_of(places.empty() ? 0.0 : places.back().y) };
		const double foot_glass = raised && !off.empty() ? foot.z + half : foot.z; // (the glass's own foot over it)
		const double under_z = z_of(places.empty() ? 0.0 : places.back().y) - std::max(v.foot_lift_cm, 0.0), drop_cm = std::max(foot.z - under_z, 0.0);
		// a stream leaving its foot as `a` did: the rivulet's section as it leaves, and its speed (cm/s) what passes it at
		// that section (the rivulet's own as it leaves its wall), but no faster than the lab has it fall to what is under
		// it in its own time (`falls_s`: once the brim's rate has fallen away, its section with it, what is still falling
		// keeps a fall's pace); its head that speed's (v^2 / 2g), rounding within a couple of its widths; how far it has
		// fallen in `t` s
		// (Stage 265: where it is, by the speed that brings it to what is under it in the lab's own time, so that what
		// left after it is where the lab has it as the lab lets it go: a stream's next stretch takes its place on the
		// path, not a jump up it)
		const auto falling = [&](const ItemView::Aloft &a, trace::Stream &form) {
			const double seconds = a.began_s - a.ended_s, ml_s = seconds > 0.0 ? a.ml / seconds : 0.0;
			const double lab_speed = a.falls_s > 0.0 ? std::max(drop_cm / a.falls_s - 0.5 * stream::GRAVITY * a.falls_s, 1.0) : 1.0e3;
			const double speed = std::max(std::min(ml_s / (STREAM_PI * deep * half), lab_speed), 1.0);
			form.a0 = deep;
			form.b0 = half;
			form.head = speed * speed / (2.0 * stream::GRAVITY);
			form.draws = 2.0 * std::max(deep, half);
			form.least = least;
			return a.falls_s > 0.0 ? lab_speed : speed;
		};
		const auto fallen_in = [&](double speed, double t) {
			t = std::max(t, 0.0);
			return std::min(speed * t + 0.5 * stream::GRAVITY * t * t, drop_cm);
		};
		// how far a stream's first bit has fallen at the frame's time: all the way, where it goes on from a length the lab
		// has let go of landed (the frame is drawn behind the lab's step: that one falls on ahead of it to there still, as it
		// would be drawn; Stage 265)
		const auto front_of = [&](const ItemView::Aloft &first, double speed) { return first.follows ? drop_cm : fallen_in(speed, first.began_s + ahead); };
		// the stream leaving its foot now, if one does (and those that left before it with no time between: since it began)
		size_t join_first = v.foot_aloft.size();
		// (the user's look, 2026-12-08: the fall under the foot gone while the bottle poured on) a length leaving at the lab's
		// last step leaves still at the frame's time, however far that is past it (a lab behind its clock: the frame 60 to
		// 150 ms on), as a hand's stream does (`leaves_still`)
		if (raised && !v.foot_aloft.empty() && !v.foot_aloft.back().drop && v.foot_aloft.back().open) {
			join_first = v.foot_aloft.size() - 1;
			while (join_first > 0 && !v.foot_aloft[join_first - 1].drop && std::fabs(v.foot_aloft[join_first - 1].ended_s - v.foot_aloft[join_first].began_s) <= 1.0e-9) {
				--join_first;
			}
		}
		// --- its beads: what gathered over the brim let go, each a drop on the wall, its middle as far down it as its run
		// has brought it, as thick off the glass as a drop on glass stands
		int beads = 0;
		for (size_t k = v.coat.size(); way_cm > 0.0 && k-- > 0 && beads < DROPS_MOST;) {
			const ItemView::Coat &bead = v.coat[k];
			const double radius = chem::portable::cbrt(0.75 * bead.ml / STREAM_PI);
			const double s = std::min(along(bead, bead.began_s), std::max(way_cm - radius, 0.0));
			const chem::Point3 at = way.point(s / 100.0), heads = way.tangent(s / 100.0);
			double nx = 0.0, nz = 0.0;
			outward(s, nx, nz);
			const double thick = 0.6 * radius;
			blob(v, v.id + "~bead" + std::to_string(beads++), 100.0 * at.x + nx * thick, 100.0 * at.z + nz * thick, heads.x, heads.z, 1.2 * radius, radius, thick, layer);
		}
		// --- its rivulet: the first and the last of its way's lengths that are drawn (none thinner than half the least),
		// its front where it is at the frame's time (on from its step as fast as it runs); along the body, where the
		// outside's way begins (its brim's edge), its foot's place, and its section's share at a place (its way's at that
		// length, straight between their middles; over its brim its first's; past its foot its last's)
		const int cells = static_cast<int>(v.coat_way.size());
		int first_cell = -1, last_cell = -1;
		for (int c = 0; c < cells; ++c) {
			if (v.coat_way[static_cast<size_t>(c)].half_cm >= 0.5 * least) {
				first_cell = first_cell < 0 ? c : first_cell;
				last_cell = c;
			}
		}
		const double ds = cells > 0 ? way_cm / cells : 0.0;
		const double on_wall = over_cm + 1.5 * half, at_foot = on_wall + way_cm;
		const double front_share = std::min(v.coat_front + std::max(v.coat_front_s, 0.0) * std::max(ahead, 0.0), 1.0);
		const double lab_top = first_cell < 0 ? 0.0 : v.coat_comes && first_cell == 0 ? 0.0 : on_wall + first_cell * ds;
		const double lab_front = first_cell < 0 ? 0.0 : on_wall + std::min(front_share * way_cm, (last_cell + 1) * ds);
		const bool reached = raised && last_cell == cells - 1 && front_share >= 1.0 - 1.0e-9;
		const auto share_of = [&](int c) {
			const ItemView::WayPlace &p = v.coat_way[static_cast<size_t>(std::clamp(c, 0, cells - 1))];
			return std::max(p.half_cm, least) * std::max(4.0 / 3.0 / STREAM_PI * p.deep_cm, least) / (half * deep);
		};
		const auto share_at = [&](double s) {
			if (cells <= 0 || !(ds > 0.0)) {
				return 1.0;
			}
			const double raw = (s - on_wall) / ds - 0.5;
			if (raw < 0.0) {
				// (Stage 1707) from its brim's edge to its first length's middle: the section of the rate over the brim's
				// quarter-second mean (the share 1: the width and depth it is drawn by), eased to its first length's, so that
				// how its first step lays it (a step's own lump) is not the edge of its picture
				return 1.0 + (share_of(0) - 1.0) * std::max(raw + 0.5, 0.0) / 0.5;
			}
			const double u = std::min(raw, static_cast<double>(cells - 1));
			const int c = static_cast<int>(u);
			const double t = u - c;
			return share_of(c) + (share_of(c + 1) - share_of(c)) * t;
		};
		// the path, its places thinned as far as its bends need (the fewest within a tolerance that grows until the
		// rivulet's body fits it); held up, room for its turn down at its foot (a whole bend's, no place of its way within
		// two bends before it), and its places along it laid by its way's whole length, as they would be with none left
		// out (`scale`); where along it its foot is (`s_foot`: past it, straight down)
		chem::Path path;
		double scale = 1.0, s_foot = -1.0;
		bool joined = false;
		for (const double tolerance : { 0.01, 0.03, 0.1, 0.3 }) {
			std::vector<tubing::Point> all = line;
			for (const tubing::Point &pt : thinned(off, tolerance)) {
				all.push_back(pt);
			}
			const double whole_cm = raised ? 100.0 * tubing::plane_path(all, bend).length() : 0.0;
			while (raised && all.size() > line.size() + 1 && chem::portable::hypot(all[all.size() - 2].x - all.back().x, all[all.size() - 2].z - all.back().z) < 2.0 * bend) {
				all.erase(all.end() - 2);
			}
			if (raised) {
				all.push_back(tubing::Point{ foot.x, under_z });
			}
			const chem::Path tried = tubing::plane_path(all, bend);
			if (!tried.good()) {
				continue;
			}
			path = tried;
			s_foot = raised ? std::max(100.0 * path.length() - (foot.z - under_z), 0.0) : -1.0;
			scale = raised && whole_cm > 0.0 && at_foot > 0.0 ? whole_cm / at_foot : 1.0;
			if (first_cell < 0 || off.empty()) {
				break; // (nothing on its wall: the path is for what falls from its foot)
			}
			trace::Stream form;
			form.a0 = deep;
			form.b0 = half;
			form.head = 1.0e9; // (on its wall it runs at its own speed: no section that falls with the height)
			form.draws = 1.0e9;
			form.leaves = raised ? s_foot : 0.0;
			form.least = least;
			double lo = lab_top * scale, hi = lab_front * scale;
			bool joins = false;
			if (raised) {
				hi = std::min(hi, s_foot);
				// (reaching its foot while a stream leaves it: one body, on down as far as the stream has fallen since it began)
				if (reached && join_first < v.foot_aloft.size() && lo < s_foot) {
					const ItemView::Aloft &began = v.foot_aloft[join_first];
					const double runs = falling(began, form);
					form.leaves = s_foot;
					hi = s_foot + front_of(began, runs);
					joins = true;
				}
			}
			if (!(hi > lo + 1.0e-3)) {
				break;
			}
			for (int n = 0; n < trace::STREAM_NODES; ++n) {
				form.profile[n] = std::clamp(share_at((lo + (hi - lo) * n / (trace::STREAM_NODES - 1)) / scale), 0.02, 50.0);
			}
			if (run_of(v, v.id + "~coat0", path, form, lo, hi, layer, false)) {
				joined = joins;
				break;
			}
		}
		// --- what gathers over the brim toward its next bead: a drop hanging on the brim's outer edge
		if (v.coat_hangs_ml > 0.0) {
			// (the user, 2026-12-08) on its way round the brim's outer edge, from its front toward the rivulet's way on the
			// right, a quarter turn: seen from the front, a place a turn of t from the front is r sin t across
			const double radius = chem::portable::cbrt(0.75 * v.coat_hangs_ml / STREAM_PI);
			const double round = chem::portable::sin(0.5 * STREAM_PI * std::min(std::max(v.coat_hangs_along, 0.0), 1.0));
			blob(v, v.id + "~hangs", x_of(r_out * round) + 0.6 * radius * round, z_of(brim_y) - 0.2 * radius, 0.0, -1.0, radius, radius, 0.6 * radius, layer);
		}
		// --- under a raised foot: what leaves it falls straight down the same path from it, drops on its line, or a
		// stream thinning as it speeds
		if (!raised) {
			continue;
		}
		if (!path.good()) {
			const tubing::Point points[2] = { foot, tubing::Point{ foot.x, under_z } };
			path = tubing::plane_path(points, 0.0);
			s_foot = 0.0;
		}
		int foot_drops = 0, foot_streams = 0;
		for (size_t k = v.foot_aloft.size(); k-- > 0;) {
			const ItemView::Aloft &a = v.foot_aloft[k];
			if (a.drop) {
				if (foot_drops >= DROPS_MOST) {
					continue;
				}
				const double whole = chem::portable::cbrt(0.75 * a.ml / STREAM_PI), t = std::max(a.began_s + ahead, 0.0);
				const double fallen = std::min(a.cm_s * t + 0.5 * contents::GRAVITY * t * t, std::max(foot_glass - under_z - 2.0 * whole, 0.0));
				blob(v, v.id + "~footdrop" + std::to_string(++foot_drops), foot.x, foot_glass - std::max(whole, least) - fallen, 0.0, -1.0, whole, whole, whole, layer);
				continue;
			}
			// a stream's stretch: this and those that left before it with no time between, from where its last bit is to
			// where its first is, on the path past its foot (what the rivulet runs on into is its body's, drawn with it)
			size_t first = k;
			while (first > 0 && !v.foot_aloft[first - 1].drop && std::fabs(v.foot_aloft[first - 1].ended_s - v.foot_aloft[first].began_s) <= 1.0e-9) {
				--first;
			}
			const ItemView::Aloft &oldest = v.foot_aloft[first];
			k = first;
			if (foot_streams >= COATS_MOST || (joined && first == join_first)) {
				continue;
			}
			trace::Stream form;
			const double runs = falling(oldest, form);
			form.leaves = s_foot;
			const double top = a.open ? 0.0 : fallen_in(runs, a.ended_s + ahead), front = front_of(oldest, runs);
			if (front > top + 1.0e-3 && run_of(v, v.id + "~footstream" + std::to_string(foot_streams), path, form, s_foot + top, s_foot + front, layer, true)) {
				++foot_streams;
			}
		}
	}
	// (Stage 79) a tube between two syringes' nozzles, hanging between them
	for (size_t i = 0; i < view.items.size(); ++i) {
		const ItemView &v = view.items[i];
		if (v.tube <= static_cast<int>(i) || v.tube >= static_cast<int>(view.items.size()) || hidden(static_cast<int>(i)) || hidden(v.tube)) {
			continue;
		}
		// (Stage 98) a real hose is among the tubings, drawn with them; this is a save's from before it
		if (std::any_of(view.tubings.begin(), view.tubings.end(), [&](const TubingView &t) { return t.flexible && (t.from == static_cast<int>(i) || t.to == static_cast<int>(i)); })) {
			continue;
		}
		const Rect a = seen(static_cast<int>(i)), b = seen(v.tube);
		const float x0 = a.cx(), y0 = a.y + a.h, x1 = b.cx(), y1 = b.y + b.h;
		const float sag = 18.0f + 0.1f * std::fabs(x1 - x0);
		constexpr int PIECES = 8;
		for (int k = 0; k < PIECES; ++k) {
			const auto at = [&](int n, float &x, float &y) {
				const float t = static_cast<float>(n) / PIECES;
				x = x0 + (x1 - x0) * t;
				y = y0 + (y1 - y0) * t + 4.0f * sag * t * (1.0f - t);
			};
			float xa = 0, ya = 0, xb = 0, yb = 0;
			at(k, xa, ya);
			at(k + 1, xb, yb);
			bar(v.id + "~" + view.items[static_cast<size_t>(v.tube)].id, k == 0 ? "tube" : "tube+", xa, ya, xb, yb, 4.0f, "rubber", false);
			bodies.back().id ^= static_cast<size_t>(k) * 0x9e3779b97f4a7c15ull;
		}
	}
	// (Stage 97, GAME_SPEC §13, Glass tubing; §12.3, Tubing layers) Glass tubing, each in its sections: the stretch in
	// a vessel it ends in, of that vessel's complex; with a layer of its own, a bridge from the vessel's rim toward the
	// eye and the rest in that layer, in front of what stands on the bench; else all of it in the placed layer
	tubing_glass.clear();
	tubing_tubes.clear();
	// (Stage 246) and the cabinet's glass tubing, while its box has no picture: a straight stretch of the stock across
	// it, a panel's own
	std::vector<const TubingView *> laid;
	for (const TubingView &t : view.tubings) {
		laid.push_back(&t);
	}
	for (auto at = flowing.upper_bound(TUBING_KEY); at != flowing.end() && at->first.rfind(TUBING_KEY, 0) == 0; ++at) { // (Stage 1933) those on their way off
		const Flowing::Laid &l = at->second.laid;
		const auto stands = [&](int k, const std::string &name) { return k < 0 || (k < static_cast<int>(view.items.size()) && view.items[static_cast<size_t>(k)].id == name); };
		if (l.going && tubing_out(l) > 0.0 && stands(l.last.a.item, l.ends[0]) && stands(l.last.b.item, l.ends[1])) {
			laid.push_back(&l.last);
		}
	}
	TubingView stock;
	if (const std::optional<Rect> box = tubing_boxed) {
		const double bore = glass::glass_tubing().bore; // (the stock's: being laid, its box says the bore chosen)
		const float at = box->y + box->h * 0.55f;
		stock.id = "cabinet/tubing";
		stock.path = { { bench_cm_x(box->x + 14), bench_cm_z(at) }, { bench_cm_x(box->x + box->w - 14), bench_cm_z(at) } };
		stock.bore_mm = 10.0 * bore;
		stock.wall_mm = 10.0 * glass::tubing_of(bore).wall;
		laid.push_back(&stock);
	}
	tubing_glass.reserve(laid.size());
	tubing_tubes.reserve(laid.size());
	for (const TubingView *of : laid) {
		const TubingView &t = *of;
		const size_t first = bodies.size();
		const bool cabinet = of == &stock;
		const double gap_px = OpticsRoom().gap_px, gap_cm = gap_px / glass_px_per_cm(); // (Stage 102: at the bench's scale)
		tubing::End a{ t.a.item, t.a.port_cm, t.a.rim_cm }, b{ t.b.item, t.b.port_cm, t.b.rim_cm };
		std::vector<tubing::Point> points;
		for (const std::array<double, 2> &p : t.path) {
			points.push_back(tubing::Point{ p[0], p[1] });
		}
		int layer = t.layer, carried = -1, stem_within = -1;
		double lift = 1.0; // (the share of its layer's lift it has: its stem on its way into what it stands in)
		const auto way = t.stem || cabinet ? flowing.end() : flowing.find(TUBING_KEY + t.id);
		if (way != flowing.end()) { // (Stage 1933)
			layer = tubing_layer(way->second.laid);
			lift = layer > 0 ? tubing_depth(way->second.laid) / static_cast<double>(layer) : 1.0;
		}
		if (t.stem && t.from >= 0 && t.from < static_cast<int>(view.items.size())) {
			// (Stage 100) a thermometer's stem is of its glass: in hand it is carried with its bulb (the lab lays it where
			// the bulb is put down), from where the bulb is drawn, in no vessel, on the hand's layer; put away, with it
			const int owner = t.from;
			const std::string &place = view.items[static_cast<size_t>(owner)].place;
			const Rect r = landed(owner, drawn(owner)); // (Stage 557: and on its way from the hand, with its bulb)
			const Rect there = drawn(owner);
			// (Stage 557: in its vessel still, on its way out; Stage 985: a click that has not moved it: where it stands, as it stands)
			const bool rising_out = owner == drag && (moved || carrying) && !lifted && (risen > 0.0f || r.x != there.x || r.y != there.y);
			// (Stage 652) and on its way down into what it stands in, its bulb under the mouth: with its bulb too, as rising out
			const bool going_in = place == "in" && !lands_in_hand(owner, r) && (r.x != there.x || r.y != there.y);
			const bool held = hand_has(owner) || rising_out || going_in || lands_in_hand(owner, r);
			if ((rising_out || going_in) && holder_of(owner) >= 0 && vessel_body[static_cast<size_t>(holder_of(owner))] >= 0) {
				stem_within = vessel_body[static_cast<size_t>(holder_of(owner))];
			}
			if (hidden(owner) || (!held && place != "bench" && place != "in")) {
				continue;
			}
			if (held) {
				const double x = bench_cm_x(r.cx()), z = bench_cm_z(r.y), along = t.length_cm;
				points = { tubing::Point{ x, z }, tubing::Point{ x, z + along } };
				if (going_in && !rising_out && t.a.item >= 0 && t.a.item == holder_of(owner) && t.a.rim_cm > 0.0) {
					// (Stage 985: on its way down into what it stands in, as it will stand there: its foot in it as far as
					// its rim, the rest lifted to its layer by as much of its foot as is in it, so that its landing ends as it
					// stands, not lifted at once)
					const double dz = z - bench_cm_z(there.y), in = std::clamp(t.a.rim_cm - dz, 0.0, t.a.rim_cm);
					a = tubing::End{ t.a.item, t.a.port_cm, in };
					b = tubing::End{};
					lift = in / t.a.rim_cm;
					stem_within = -1;
				} else {
					a = tubing::End{};
					b = tubing::End{};
					layer = 0;
					carried = vessel_body[static_cast<size_t>(owner)] >= 0 ? bodies[static_cast<size_t>(vessel_body[static_cast<size_t>(owner)])].layer : 1;
				}
			}
		}
		const tubing::Pictured p = tubing::pictured(points, 0.1 * t.bend_mm, a, b, lift * static_cast<double>(layer) * gap_cm, glass::glass_tubing().bridge * lift * static_cast<double>(layer));
		if (!p.path.good()) {
			continue;
		}
		// its glass, and what lies in it: each liquid slug a layer of its own (its colour a band along the path); the
		// tube's one index its largest liquid slug's
		ItemView glass;
		glass.id = t.id;
		glass.kind = "vessel";
		glass.place = "bench";
		glass.celsius = view.room_celsius;
		SubstanceView wall;
		wall.species = "glass";
		wall.phase = 's';
		wall.wall = true;
		wall.mol = 0.1;
		wall.g = 6.0;
		glass.contents.push_back(wall);
		OpticsTube tube;
		tube.path = p.path;
		tube.bore = t.bore_mm * 1e-3;
		tube.wall = t.wall_mm * 1e-3;
		const std::vector<TubingView::Slug> lies = tube_drawn(t); // (Stage 1911)
		const TubingView::Slug *most = nullptr;
		for (const TubingView::Slug &s : lies) {
			OpticsTube::Slug o;
			o.to = p.picture(s.to_cm * 0.01);
			o.liquid = s.liquid;
			if (s.liquid) {
				o.layer = static_cast<int>(glass.layers.size());
				glass.layers.push_back(s.holds);
				most = most == nullptr || s.holds.liquid_ml > most->holds.liquid_ml ? &s : most;
			}
			tube.slugs.push_back(o);
		}
		if (!tube.slugs.empty()) {
			tube.slugs.back().to = p.path.length();
		}
		if (most != nullptr) {
			glass.celsius = most->celsius;
			glass.liquid_ml = glass.condensed_ml = t.liquid_ml;
			glass.contents.insert(glass.contents.end(), most->holds.contents.begin(), most->holds.contents.end());
		}
		tubing_glass.push_back(std::move(glass));
		tubing_tubes.push_back(std::move(tube));
		OpticsBody section;
		section.item = &tubing_glass.back();
		section.tubing = &tubing_tubes.back();
		section.x = BENCH.x; // (where the bench's own origin stands: its left edge, its lowest row's foot)
		section.y = BENCH.y + static_cast<float>(view.rows) * square() - stand_px();
		const float behind = carried == 1 ? behind_hand(t.from) : 0.0f; // (as far behind the hand's plane as its bulb)
		const double drawn_to = way != flowing.end() ? p.path.length() * tubing_out(way->second.laid) : p.path.length(); // (Stage 1933)
		const auto stretch = [&](double from, double to, int host) {
			to = std::min(to, drawn_to);
			if (!(to - from > 1e-6)) {
				return static_cast<OpticsBody *>(nullptr);
			}
			OpticsBody s = section;
			s.tubing_from = from;
			s.tubing_to = to;
			if (carried >= 0) {
				s.layer = carried; // (a carried thermometer's stem: with its bulb)
				s.carried = true;
				s.depth += behind;
				s.within = stem_within >= 0 ? stem_within : s.within;
			}
			// in a vessel that stands on the bench: of its complex (one in hand is carried away from it)
			if (host >= 0 && host < static_cast<int>(vessel_body.size()) && vessel_body[static_cast<size_t>(host)] >= 0 && bodies[static_cast<size_t>(vessel_body[static_cast<size_t>(host)])].layer == 0) {
				s.within = vessel_body[static_cast<size_t>(host)];
			}
			bodies.push_back(s);
			return &bodies.back();
		};
		stretch(0.0, p.cuts[0], a.item);
		if (OpticsBody *bridge = stretch(p.cuts[0], p.cuts[1], -1)) {
			bridge->layer_to = layer;
		}
		if (OpticsBody *rest = stretch(p.cuts[1], p.cuts[2], -1); rest != nullptr && carried < 0) {
			rest->layer = layer;
			rest->depth = static_cast<float>(lift * static_cast<double>(layer) * gap_px);
		}
		if (OpticsBody *bridge = stretch(p.cuts[2], p.cuts[3], -1)) {
			bridge->layer_to = layer;
		}
		stretch(p.cuts[3], p.path.length(), b.item);
		for (size_t k = first; cabinet && k < bodies.size(); ++k) {
			bodies[k].hidden |= PANEL_BIT; // (Stage 246: the cabinet's, as a supply's box)
		}
	}
	// the wires and the rigs between things on the bench
	for (const Wire &w : view.wires) {
		const int a = item_index(w.from), b = shown_as(item_index(w.to));
		float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
		if (a < 0 || b < 0 || shown_as(a) == b || !on_bench(shown_as(a)) || !on_bench(b) || !out_point(a, x0, y0)) {
			continue;
		}
		in_point(b, x1, y1);
		bar(w.from + ">" + w.to, "wire", x0, y0, x1, y1, 2.0f * px_scale(), "wire", false); // (Stage 134: at the bench's scale)
	}
	for (const Rig &r : view.rigs) {
		const int a = item_index(r.from);
		float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
		if (a < 0 || !on_bench(shown_as(a)) || !rig_ends(r, x0, y0, x1, y1)) {
			continue;
		}
		bar(r.from + ">" + r.item + "." + r.control, "rig", x0, y0, x1, y1, 2.0f, "rig", false);
		thing(r.from + ">" + r.item + "." + r.control, "knob", OpticsBody::Slab, Rect{ x1 - 4, y1 - 4, 8, 8 }, 4.0f, "rig", nullptr, false);
	}
	// what each monitor senses (§13.3, Stage 26): a dashed line, unlike a wire or a rig
	for (int i = 0; i < static_cast<int>(view.items.size()); ++i) {
		float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
		if (!sensing_ends(i, x0, y0, x1, y1)) {
			continue;
		}
		bar(id(i) + ">sense", "sense", x0, y0, x1, y1, 2.0f * px_scale(), "sense", false);
		bodies.back().dash = SENSE_DASH; // one body, dashed by the pass, not a body a dash
	}
	// what is drawn on the wall behind them (GAME_SPEC §12.3): the draw list's first part, as flat greys
	// (at the view: the room laid out anew, its depths with it, so the view is the same room larger: Stage 42)
	// (Stage 255: at the pass's scale `s`, every length of the screen s of its own: a side screen's pass, 0.5)
	// (Stage 502) what is under the pass painted once a view, in a list of its own: its labels, buttons and panels are the
	// screen's drawing alone (draw_lab paints them all again), and the screen's list stands as it was drawn
	const auto paint_room = [&]() {
		std::swap(list, under_list);
		paint_under();
		std::swap(list, under_list);
	};
	const auto room_now = [&](float s) {
	OpticsRoom room;
	room.table = view.table; // (Stage 148: the lab's, which its view names; the probes' room is this one: ui_readout.cpp)
	const float scale = vw.scale * s;
	const auto qx = [&](float x) { return s * sx(x); };
	const auto qy = [&](float y) { return s * sy(y); };
	room.x = qx(ROOM.x);
	room.y = qy(ROOM.y);
	room.w = ROOM.w * scale;
	room.h = ROOM.h * scale;
	room.wall_px = wall_px() * scale; // (Stage 319: the bench's depth)
	room.lwir_px_per_cm = OpticsRoom().wall_px / 20.0 * scale; // (Stage 319: a flame's long-wave at the scale it was calibrated at)
	room.gap_px *= scale;
	room.px_per_cm = glass_px_per_cm() * scale; // (Stage 97: a tubing at the glassware's scale; Stage 102: the bench's)
	room.cube_x = qx(960.0f);
	room.cube_y = qy(540.0f);
	room.pixel = scale;
	room.pixel_x0 = qx(0.0f);
	room.pixel_y0 = qy(0.0f);
	room.bench = WALL_RADIANCE;
	room.level = room_level; // (Stage 90) the room's lights
	room.elsewhere = DARK_RADIANCE;
	room.kelvin = view.room_celsius + 273.15; // Stage 46: what the long-wave range sees the room by
	room.range = infrared ? 1 : 0;
	// The wall behind and the room in front are endless white planes ruled as the bench is (the user's word,
	// Stage 33). Beyond the screen and in front they are seen only far off or turned about, so as one
	// radiance: the wall's, less what its ruling takes (a line a pixel wide each way in every square).
	{
		const auto lin = [](double v) { return v <= 0.04045 ? v / 12.92 : chem::portable::pow((v + 0.055) / 1.055, 2.4); };
		const double ruled = lin(((WALL_GRID >> 24) & 0xff) / 255.0), sq = std::max(static_cast<double>(square()), 2.0); // (the layout's: its ruling is as much larger as its squares)
		const double share = 2.0 / sq - 1.0 / (sq * sq);
		room.beyond = WALL_RADIANCE - share * (WALL_RADIANCE - ruled);
		// (Stage 78) and the faces ruled so, now that a mirror shows them: a line each way every square, its mean the
		// same `beyond`
		room.face_white = WALL_RADIANCE;
		room.face_ruled = ruled;
		room.face_pitch = sq * scale;
		room.face_line = scale;
		// The room is a cube twice the screen's width on a side, each face ruled in sixteen cells across, the
		// cells along its twelve edges black (the user's word: endless white planes left a vessel all but
		// unseen; rays bent far, as at a rim, come to the black cells). What glass reflects is the room as a
		// whole: its faces' mean.
		room.cube = 3840.0 * scale;
		room.cube_cell = room.cube / 16.0;
		room.edge = 0.0;
		const double black = 1.0 - (14.0 / 16.0) * (14.0 / 16.0);
		room.front = (1.0 - black) * room.beyond + black * room.edge;
	}
	auto radiance = [last = std::optional<std::pair<uint32_t, double>>()](uint32_t c) mutable {
		const auto lin = [](double v) { return v <= 0.04045 ? v / 12.92 : chem::portable::pow((v + 0.055) / 1.055, 2.4); };
		if (!last || last->first != c) { // (Stage 502: a ruling's lines are one colour)
			last = { c, 0.2126 * lin(((c >> 24) & 0xff) / 255.0) + 0.7152 * lin(((c >> 16) & 0xff) / 255.0) + 0.0722 * lin(((c >> 8) & 0xff) / 255.0) };
		}
		return last->second;
	};
	// each shape on the pixels the host paints it on: those whose centres it covers (a GPU's rule, without
	// antialiasing), an outline's stroke centred on its edges; so the wall seen through a vessel is the wall
	// drawn beside it, pixel for pixel (a line one pixel wide on a whole coordinate is one row, not two halves)
	const auto shape = [&](double x0, double y0, double x1, double y1, double r) {
		x0 *= s;
		y0 *= s;
		x1 *= s;
		y1 *= s;
		const double left = std::ceil(x0 - 0.5), right = std::ceil(x1 - 0.5), top = std::ceil(y0 - 0.5), bottom = std::ceil(y1 - 0.5);
		if (right > left && bottom > top) {
			room.shapes.push_back(OpticsShape{ static_cast<float>(left), static_cast<float>(top), static_cast<float>(right - left), static_cast<float>(bottom - top), r });
		}
	};
	for (const DrawCommand &c : under_list.commands) { // (as paint_room left it, at this view)
		const double r = radiance(c.color);
		const double x = c.x, y = c.y, half = c.width / 2.0;
		if (c.type == DrawCommand::Rect) {
			shape(x, y, x + c.w, y + c.h, r);
		} else if (c.type == DrawCommand::Outline) {
			const double right = x + c.w, bottom = y + c.h;
			shape(x - half, y - half, right + half, y + half, r);
			shape(x - half, bottom - half, right + half, bottom + half, r);
			shape(x - half, y - half, x + half, bottom + half, r);
			shape(right - half, y - half, right + half, bottom + half, r);
		} else if (c.type == DrawCommand::Line && c.y == c.h) { // straight across or up: a thin rectangle
			shape(std::min(x, static_cast<double>(c.w)), y - half, std::max(x, static_cast<double>(c.w)), y + half, r);
		} else if (c.type == DrawCommand::Line && c.x == c.w) {
			shape(x - half, std::min(y, static_cast<double>(c.h)), x + half, std::max(y, static_cast<double>(c.h)), r);
		}
	}
	room_drawn = room; // (Stage 61: as painted, for a supply's picture where no body is)
	{
		int k = 0;
		for (const Drawer d : { Drawer::Supplies, Drawer::Storage }) { // (where the pass leaves the wall to the screen's drawing; Stage 290: as they are at any view)
			Rect box = drawn_open(d); // (Stage 679: where it is open; none, shut. Stage 1326: as drawn, sliding)
			if (d == Drawer::Storage && drawer_shown(Drawer::Circuit)) { // (and a circuit opened beside the cabinet: the two as one)
				const Rect c = panel_open(Drawer::Circuit);
				if (box.w <= 0.0f) {
					box = c;
				} else {
					const float l = std::min(box.x, c.x), t = std::min(box.y, c.y);
					box = Rect{ l, t, std::max(box.x + box.w, c.x + c.w) - l, std::max(box.y + box.h, c.y + c.h) - t };
				}
			}
			room.panels[k][0] = s * box.x;
			room.panels[k][1] = s * box.y;
			room.panels[k][2] = s * box.w;
			room.panels[k][3] = s * box.h;
			++k;
		}
	}
	// (Stage 290) while zoomed, the view's part of the screen: what of the bench lies past it is not seen (over the panels,
	// the top bar), but what is in hand; and the panels' pixels are the screen's (1x at the pass's scale)
	if (zoomed()) {
		room.view_rect[0] = s * VIEWED.x;
		room.view_rect[1] = s * VIEWED.y;
		room.view_rect[2] = s * VIEWED.w;
		room.view_rect[3] = s * VIEWED.h;
		room.panel_pixel = s;
		room.panel_wall_px = wall_px() * s;
		room.panel_gap_px = OpticsRoom().gap_px * s;
	}
	// (Stage 61) behind glass the panels are the wall as the bench rules it: its grid continued over them
	{
		const double ruled_r = radiance(WALL_GRID);
		// (drawn behind glass only: bare, the panels are as the screen paints them)
		const auto glass = [&](double x0, double y0, double x1, double y1, double r) {
			x0 *= s;
			y0 *= s;
			x1 *= s;
			y1 *= s;
			const double left = std::ceil(x0 - 0.5), right = std::ceil(x1 - 0.5), top = std::ceil(y0 - 0.5), bottom = std::ceil(y1 - 0.5);
			if (right > left && bottom > top) {
				room.glass_shapes.push_back(OpticsShape{ static_cast<float>(left), static_cast<float>(top), static_cast<float>(right - left), static_cast<float>(bottom - top), r });
			}
		};
		const float sq = square();
		for (const Drawer d : { Drawer::Supplies, Drawer::Storage, Drawer::Circuit }) {
			if (!drawn_shown(d)) {
				continue; // (Stage 679: shut)
			}
			const Rect box = slides(d) ? drawn_open(d) : panel_open(d); // (Stage 1326: as drawn, sliding)
			const float c0 = std::floor((box.x - BENCH.x) / sq), c1 = std::ceil((box.x + box.w - BENCH.x) / sq);
			for (float c = c0; c <= c1; c += 1.0f) {
				const float x = BENCH.x + c * sq;
				if (x >= box.x && x <= box.x + box.w) {
					glass(x - 1.0f, box.y, x, box.y + box.h, ruled_r); // (Stage 290: the panels' as they are)
				}
			}
			const float r0 = std::floor((box.y - BENCH.y) / sq), r1 = std::ceil((box.y + box.h - BENCH.y) / sq);
			for (float r = r0; r <= r1; r += 1.0f) {
				const float y = BENCH.y + r * sq;
				if (y >= box.y && y <= box.y + box.h) {
					glass(box.x, y - 1.0f, box.x + box.w, y, ruled_r);
				}
			}
		}
	}
	return room;
	};
	// The probes read the room as it is laid out, whatever the view (Stage 42); the screen shows it at the view
	OpticsRoom whole, screen;
	if (zoomed()) {
		const View seen = vw;
		vw = view_whole(VIEW_ROOM);
		paint_room();
		whole = room_now(1.0f);
		screen = pass_scale == 1.0f ? whole : room_now(pass_scale); // (Stage 294: the screen's own wall, at the pass's scale)
		vw = seen;
	}
	paint_room();
	OpticsRoom room = room_now(pass_scale); // (Stage 255: the room at the pass's scale)
	if (zoomed()) {
		room_continued(room, whole, std::move(screen));
	}
	if (!zoomed()) {
		whole = pass_scale == 1.0f ? room : room_now(1.0f); // (the probes read the screen's own pixels)
	}
	room_was = room; // (Stage 61: the wall a supply's picture is captured against)
	room.held = true; // (Stage 496: the screen's; what a probe reads, `whole`, is as it is)
	// while the view moves, the scene stands as it was made: the host carries its pixels to the view now
	// (Stage 679) a panel open: its bodies from its own space onto the screen where it is, at any view (at_view)
	const bool panel_open_now = drawn_shown(Drawer::Supplies) || drawn_shown(Drawer::Storage) || drawn_shown(Drawer::Details) || drawer_shown(Drawer::Circuit); // (Stage 1326: as drawn)
	if (optics_pictures_at != frames_made) { // (Stage 1759) a body's turns in a row are over the screen's pictures one after another
		optics_pictures_at = frames_made;
		++optics_pictures;
	}
	scene.frame = optics_pictures;
	if (flat || !view_moving() || compose_now || scene.table.empty()) { // (Stage 244: flat, nothing carries the scene's pixels)
		if (!scene_scaled() && !panel_open_now) {
			optics_compose(scene, room, bodies);
			if (flat) {
				flat_bodies = bodies;
			}
		} else if (pass_scale == 1.0f) {
			flat_bodies = at_view(bodies);
			optics_compose(scene, room, flat_bodies);
			// (Stage 1130, SM1) cut at the room only where the view is closer (Stage 290): at 1x a tall thing's top over the top
			// bar is drawn there whether a panel is open or not (Stage 679 cut it while one was: a burette's top came and went)
			if (zoomed()) {
				clip_rectangles();
			}
		} else { // (Stage 255) the pass's at its scale; what is drawn flat, the screen's own
			optics_compose(scene, room, at_view(bodies, pass_scale));
			clip_rectangles();
			if (flat) {
				flat_bodies = zoomed() || panel_open_now ? at_view(bodies) : bodies;
			}
		}
		// (Stage 333) and the room past the screen, while zoomed: what a view in motion shows where no view has shown it
		// (Stage 621) and the room a view in motion draws where no view has shown it: the room at 1x and its bench's plate
		if (!flat) {
			plate_read(bodies);
		}
		optics_wall_tiles(scene, zoomed() && !flat && room.screen ? std::vector<OpticsRoom>{ fixed_room(*room.screen, bodies) } : std::vector<OpticsRoom>{});
		composed_at = vw;
		bar_capture(bodies); // (Stage 345) the pour bar's colours, from the scene as made
	}
	if (!flat && !(rays_ready && groups_ready)) { // (Stage 349) what may be painted flat over the pass, at the view now
		flat_bodies = zoomed() || panel_open_now ? at_view(bodies) : bodies;
	}
	// (Stage 233, GAME_SPEC §11 Bubbles as a texture) the animation's phase: the lab's simulated seconds at the frame's
	// clock (as what is in the air, Stage 208), wrapped at the texture's period; never state
	// (LAB_BUBBLES_STILL=1: none, the mean haze as before Stage 233, for a cost's comparison)
	static const bool still = std::getenv("LAB_BUBBLES_STILL") != nullptr;
	scene.phase = still ? -1.0f : static_cast<float>(std::fmod(seconds_of_ticks(view.ticks) + ahead, OpticsScene::PERIOD_S));
	scene.phase_moved = scene.phase != phase_was;
	// (Stage 314) the simulated seconds since the frame before, which this frame stands for: a flame its mean over them
	scene.phase_span = scene.phase >= 0.0f && phase_was >= 0.0f ? static_cast<float>(std::fmod(static_cast<double>(scene.phase) - phase_was + OpticsScene::PERIOD_S, OpticsScene::PERIOD_S)) : 0.0f;
	phase_was = scene.phase;
	read_probes(bodies, before_probes, after_probes, whole);
}

} // namespace lab
