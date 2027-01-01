// (Stage 1792, GAME_SPEC §13.1) The standing tags over every vessel at rest: see ui_tags.hpp.
#include "lab/names.hpp"
#include "lab/text_metrics.hpp"
#include "ui_impl.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace lab {

namespace {
using L = TagLook;

uint32_t weak(uint32_t colour, float share) {
	return (colour & 0xffffff00u) | static_cast<uint32_t>(std::lround(static_cast<float>(colour & 0xffu) * std::clamp(share, 0.0f, 1.0f)));
}

// a reading's trend: compared with the one SAMPLE_S ago; kept TREND_S after the last change
void trend_of(Tags::Reading &r, double value, double eps, double clock) {
	if (!r.seen) {
		r.seen = true;
		r.now = r.before = value;
		r.at = clock;
		return;
	}
	if (clock - r.at >= L::SAMPLE_S) {
		const double d = value - r.before;
		if (std::fabs(d) > eps) {
			r.dir = d > 0.0 ? 1 : -1;
			r.moved = clock;
		}
		r.before = value;
		r.at = clock;
	}
	if (clock - r.moved > L::TREND_S) {
		r.dir = 0;
	}
	r.now = value;
}

struct Tag {
	std::string value, unit;
	int dir = 0;
};
} // namespace

auto Ui::Impl::paint_vessel_tags() -> void {
	tags.from = list.commands.size();
	struct Close {
		Tags &t;
		DrawList &l;
		~Close() { t.to = l.commands.size(); }
	} close{ tags, list };
	std::vector<Rect> placed; // the screen's titles and tag rows drawn so far this frame, and the labels (a title stands clear of a drawn label)
	for (const HudLabel &l : hud_labels) {
		if (l.alpha > 0.0f && !label_covered(l.rect())) {
			placed.push_back(l.rect());
		}
	}
	const int hovered = hovered_item();
	for (size_t k = 0; k < view.items.size(); ++k) {
		const int i = static_cast<int>(k);
		const ItemView &v = view.items[k];
		if (v.kind != "vessel" || v.place == "cabinet" || v.place == "outbox" || v.place == "trash") {
			continue;
		}
		const bool rack = v.held_by >= 0; // (a tube in a rack: its title only)
		Tags::One &t = tags.of[v.id];
		double stuff = 0.0; // (what the eye sees in it: liquid or solid; a gas alone looks as empty as nothing, and wears nothing either)
		for (const SubstanceView &sv : v.contents) {
			stuff += sv.wall || sv.phase == 'g' ? 0.0 : sv.g;
		}
		// (Stage 1798, SM1) while a hover bar stands over this vessel's tags, they ease away (as labels under chips do): never two writings over each other
		bool under_bar = false;
		if (slot_card.open && slot_card.at.w > 0.0f) { // (the second card open: nothing of a tag or a title is painted over it)
			const Rect here = on_screen(i == drag ? taken(drawn(i)) : drawn(i));
			const Rect c = slot_card.at;
			const float wide = std::max(110.0f, title_width(vessel_title(v, true), L::TITLE_SIZE) + 2.0f * L::TITLE_PAD); // (only where its tags and title stand: about its middle)
			const Rect zone{ here.cx() - wide / 2.0f - 6.0f, std::max(here.y - 110.0f, 0.0f), wide + 12.0f, 110.0f + 0.35f * here.h };
			under_bar = zone.x < c.x + c.w && c.x < zone.x + zone.w && zone.y < c.y + c.h && c.y < zone.y + zone.h;
		}
		if (!under_bar && !card_facts && !hud_bars_last.empty()) { // (the older card's rows: no bar alone, the tags stand as on main)
			const Rect here = on_screen(i == drag ? taken(drawn(i)) : drawn(i));
			const float wide = std::max(110.0f, title_width(vessel_title(v, true), L::TITLE_SIZE) + 2.0f * L::TITLE_PAD); // (what its tags and title may span, about its middle)
			const Rect zone{ here.cx() - wide / 2.0f - 6.0f, std::max(here.y - 110.0f, 0.0f), wide + 12.0f, 110.0f + 0.35f * here.h };
			for (const auto &[bk, b] : hud_bars_last) {
				const Rect bar_zone = b.zone();
				under_bar = under_bar || (bar_zone.x < zone.x + zone.w && zone.x < bar_zone.x + bar_zone.w && bar_zone.y < zone.y + zone.h && zone.y < bar_zone.y + bar_zone.h);
			}
		}
		const bool wanted = (tags.standing || hovered == i) && (v.held_ml() > 1e-6 || stuff > 1e-9) && !under_bar; // (Stage 1812: a vessel in the hand keeps its tags and title, they travel with it)
		const float goal = wanted ? 1.0f : 0.0f;
		const double dt = std::clamp(a11y_clock - t.seen, 0.0, 0.1);
		t.seen = a11y_clock;
		t.share += (goal - t.share) * static_cast<float>(std::min(1.0, dt / (under_bar ? 0.5 * L::FADE_S : L::FADE_S))); // (a bar's neighbour leaves at twice the pace: the bar is read at once)
		if (!wanted && t.share < 0.01f) {
			t.share = 0.0f;
			continue;
		}
		// (Stage 1792) at rest a tag tells only what the hover card tells of that same vessel: nothing an instrument would give
		const auto keeps = [&](const char *what) { return view.secret && view.limits.hides(v.id, what); };
		const bool hides_all = view.instruments;
		const bool hides_ml = keeps("volume");
		const bool hides_g = keeps("mass");
		const bool hides_c = view.limits.withholds("celsius");
		const bool hides_ph = keeps("ph") || view.limits.withholds("ph");
		const double scale = v.print_scale > 0.0 ? v.print_scale : 1.0;
		double mass = 0.0;
		for (const SubstanceView &s : v.contents) {
			mass += s.wall || s.phase == 'g' ? 0.0 : s.g;
		}
		trend_of(t.ml, v.held_ml() * scale, L::EPS_ML, a11y_clock);
		trend_of(t.c, v.celsius, L::EPS_C, a11y_clock);
		trend_of(t.ph, v.ph.value_or(0.0), L::EPS_PH, a11y_clock);
		trend_of(t.g, mass, L::EPS_G, a11y_clock);
		std::vector<Tag> tags_of; // (from the left: mL, g, \xC2\xB0C, pH; the right ones give way first)
		if (!rack && !hides_all) {
			if (!hides_ml) {
				tags_of.push_back(Tag{ text_of(t.ml.now < 10.0 ? "%.1f" : "%.0f", t.ml.now), "mL", t.ml.dir });
			}
			if (!hides_g) {
				tags_of.push_back(Tag{ text_of(t.g.now < 10.0 ? "%.2f" : "%.1f", t.g.now), "g", t.g.dir });
			}
			if (!hides_c) {
				tags_of.push_back(Tag{ text_of("%.0f", std::round(t.c.now) == 0.0 ? 0.0 : t.c.now), "\xC2\xB0""C", t.c.dir }); // (Stage 1798: never "-0")
			}
			if (v.ph && !hides_ph) {
				tags_of.push_back(Tag{ text_of("%.1f", t.ph.now), "pH", t.ph.dir });
			}
		}
		const Rect e = on_screen(i == drag ? taken(drawn(i)) : drawn(i));
		const auto tag_w = [&](const Tag &g) {
			const float vw = static_cast<float>(lab::typeset::width(g.value, L::VALUE_SIZE, lab::typeset::Face::Bold));
			const float uw = static_cast<float>(lab::typeset::width(g.unit, L::UNIT_SIZE, lab::typeset::Face::Regular));
			return std::max(vw, uw) + 2.0f * L::TAG_PAD + (g.dir != 0 ? 9.0f : 0.0f);
		};
		const auto row_of = [&](size_t n) {
			float w = 0.0f;
			for (size_t k = 0; k < n; ++k) {
				w += tag_w(tags_of[k]) + (k > 0 ? L::TAG_GAP : 0.0f);
			}
			return w;
		}; // (no wider than the vessel where that goes: the right ones give way; one stays)
		while (tags_of.size() > 1 && row_of(tags_of.size()) > e.w) {
			tags_of.pop_back();
		}
		t.words.clear();
		for (const Tag &g : tags_of) {
			t.words += (t.words.empty() ? "" : ", ") + g.value + " " + g.unit + (g.dir > 0 ? " rising" : g.dir < 0 ? " falling" : "");
		}
		const Title name = vessel_title(v, true);
		const float share = t.share;
		const bool says_nothing = name.name == "hidden" && name.share.empty() && hovered != i; // (at rest \"hidden\" tells nothing: its tags only)
		const float tw = name.empty() || says_nothing ? 0.0f : title_width(name, L::TITLE_SIZE) + 2.0f * L::TITLE_PAD;
		const float row_w = tags_of.empty() ? 0.0f : row_of(tags_of.size());
		Rect pill{ std::clamp(e.cx() - tw / 2.0f, 8.0f, 1880.0f - tw), std::max(e.y - L::ABOVE - L::TITLE_H, 72.0f), tw, L::TITLE_H };
		const auto meets = [&](const Rect &r) {
			return std::any_of(placed.begin(), placed.end(), [&](const Rect &p) { return p.x < r.x + r.w && r.x < p.x + p.w && p.y < r.y + r.h && r.y < p.y + p.h; });
		};
		const auto row_rect = [&](const Rect &p) { return Rect{ std::clamp(e.cx() - row_w / 2.0f, 8.0f, 1880.0f - row_w), (tw > 0.0f ? p.y - L::TAG_GAP : p.y + L::TITLE_H) - L::TAG_H, row_w, L::TAG_H }; };
		// crowded: the tags give way first, then the title steps up (it is never left out)
		bool with_tags = !tags_of.empty();
		if (with_tags && meets(row_rect(pill)) ) {
			with_tags = false;
		}
		const float base_y = pill.y;
		const bool row_wanted = with_tags;
		for (int step = 0; step < L::STEPS_MOST && tw > 0.0f && meets(pill); ++step) {
			pill.y -= L::STEP_UP;
		}
		// (Stage 1798, SM1) the title's step up and the tags' giving way are eased, not done in one frame
		const float ease_k = static_cast<float>(std::min(1.0, dt / L::MOVE_S));
		const float want_lift = base_y - pill.y;
		t.lift = t.share < 0.05f ? want_lift : t.lift + (want_lift - t.lift) * ease_k;
		t.row = t.share < 0.05f ? (row_wanted ? 1.0f : 0.0f) : t.row + ((row_wanted ? 1.0f : 0.0f) - t.row) * ease_k;
		pill.y = base_y - t.lift;
		with_tags = !tags_of.empty() && t.row > 0.02f;
		const float row_share = share * t.row;
		const auto under_drawer = [&](const Rect &r) { // (a drawer's panel is over the bench: what stands over it is not drawn, as a label is not; the tree still tells it)
			for (const Drawer d : { Drawer::Circuit, Drawer::Supplies, Drawer::Storage, Drawer::Details, Drawer::Tables }) {
				const Rect o = panel_open(d);
				if (drawer_shown(d) && r.x < o.x + o.w && o.x < r.x + r.w && r.y < o.y + o.h && o.y < r.y + r.h) {
					return true;
				}
			}
			for (const auto &[region, at] : a11y_regions()) { // (and the notebook and the editor: a page of the compendium is read through)
				if ((region == "notebook" || region == "editor") && r.x < at.x + at.w && at.x < r.x + r.w && r.y < at.y + at.h && at.y < r.y + r.h) {
					return true;
				}
			}
			return false;
		};
		if (under_drawer(Rect{ std::min(pill.x, row_rect(pill).x), row_rect(pill).y, std::max(pill.w, row_w), pill.y + pill.h - row_rect(pill).y })) {
			continue;
		}
		if (tw > 0.0f) {
			placed.push_back(pill);
			floating_card(pill, share);
			paint_title(pill.x + L::TITLE_PAD, pill.y + 19.0f, name, weak(INK, share), L::TITLE_SIZE);
		}
		if (with_tags) {
			const Rect row = row_rect(pill);
			placed.push_back(row);
			float x = row.x;
			for (const Tag &g : tags_of) {
				const float bw = tag_w(g);
				const Rect box{ x, row.y, bw, L::TAG_H };
				inset_box(box, row_share);
				bold(box.x + L::TAG_PAD, box.y + 14.0f, g.value, weak(INK, row_share), L::VALUE_SIZE);
				text(box.x + L::TAG_PAD, box.y + 26.0f, g.unit, weak(DIM, row_share), L::UNIT_SIZE);
				if (g.dir != 0) { // (the trend: a chevron up or down at the box's right)
					const float cx = box.x + bw - 8.0f, cy = box.y + L::TAG_H / 2.0f, d = g.dir > 0 ? -1.0f : 1.0f;
					const uint32_t colour = weak(g.dir > 0 ? GOOD : WARN, row_share);
					line(cx - 4.0f, cy - d * L::RISE, cx, cy + d * L::RISE, colour, 2.0f);
					line(cx, cy + d * L::RISE, cx + 4.0f, cy - d * L::RISE, colour, 2.0f);
				}
				x += bw + L::TAG_GAP;
			}
		}
	}
}

} // namespace lab
