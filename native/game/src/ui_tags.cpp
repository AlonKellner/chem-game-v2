// (Stage 1792, GAME_SPEC §13.1) The standing tags over every vessel at rest: see ui_tags.hpp.
#include "lab/look_b.hpp"
#include "lab/names.hpp"
#include "lab/text_metrics.hpp"
#include "ui_impl.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>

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
	title_rects.clear();
	std::vector<Tags::Zone> before; // (Stage 1838) last frame's title and open-readings places: a pointer on one is on its vessel
	before.swap(tags.zones);
	// (Stage 1888, GAME_SPEC §13.24) a thing pointed at with an empty hand that a bare hand could not carry unhurt says so: eased with the hover
	// (Stage 1957) the pointer on the line itself keeps it: it is pointed at, and points at the gear (as does one clicked, for a while)
	std::string over;
	size_t over_hazard = 0;
	for (const Tags::Zone &z : tags.hazards) {
		if (drag < 0 && Rect{ z.x, z.y, z.w, z.h + L::ABOVE }.has(screen_px, screen_py) && !covered_by_panels(screen_px, screen_py)) {
			over = z.id;
			over_hazard = z.hazard;
		}
	}
	tags.lit = !over.empty() ? over : a11y_clock < tags.told_until && drag < 0 ? tags.told : std::string();
	tags.lit_hazard = !over.empty() ? over_hazard : tags.told_hazard;
	tags.hazards.clear();
	std::map<int, Rect> titles; // (by item: its title's pill this frame)
	const auto words_wide = [](const char *words) { return static_cast<float>(lab::typeset::width(words, L::HOT_SIZE, lab::typeset::Face::Bold)) + 2.0f * L::TITLE_PAD; };
	const auto meet = [](const Rect &a, const Rect &b) { return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h; };
	for (size_t k = 0; k < view.items.size(); ++k) {
		const ItemView &v = view.items[k];
		const auto known = tags.of.find(v.id);
		const bool pointed = (hovered == static_cast<int>(k) || v.id == tags.lit) && drag < 0;
		// (Stage 1952; the user, 2027-01-02: "always visible, even without hovering ... after wearing the safety equipment ... only visible on focus")
		const bool stands = on_the_bench(v);
		const std::array<bool, 2> says{ (stands && v.burns_bare) || (pointed && v.burns_ungeared), (stands && v.corrodes_bare) || (pointed && v.corrodes_ungeared) };
		if (!says[0] && !says[1] && (known == tags.of.end() || known->second.hazards() <= 0.0f)) {
			continue;
		}
		Tags::One &t = tags.of[v.id];
		const bool newly = t.hazards() <= 0.0f;
		float clear_left = -1.0e9f, clear_right = 1.0e9f;
		const Rect body = on_screen(seen_now(static_cast<int>(k)));
		const float mid = body.cx(), over_own = body.w / 2.0f - words_wide(HAZARD_SHORT[0]) / 2.0f;
		for (const auto *bars : { &hud_bars_last, &hud_bars }) { // (its bars stand beside it, and are painted after: a long line went under them)
			for (const auto &[item, b] : *bars) {
				if (item == static_cast<int>(k)) {
					const Rect z = b.zone();
					(z.cx() > mid ? clear_right : clear_left) = z.cx() > mid ? z.x - 4.0f - mid : z.x + z.w + 4.0f - mid;
				} else if (t.line_y > 0.0f) { // (Stage 1952: and clear of a neighbour's two columns, where they stand over it: a danger is read whatever is pointed at)
					const Rect z{ b.left, b.top(), b.full(), b.px };
					const float half = words_wide(HAZARD_WORDS[says[1] ? 1 : 0]) / 2.0f;
					if (meet(z, Rect{ mid - half, t.line_y, 2.0f * half, L::HOT_H * std::max(1.0f, t.hazards()) })) {
						// (only as far as it still stands over its own thing: further it would be read as a neighbour's. A thing all behind the bars keeps its words there with it)
						if (const float right = z.x - 4.0f - mid, left = z.x + z.w + 4.0f - mid; z.cx() > mid && right > -over_own) {
							clear_right = right;
						} else if (z.cx() <= mid && left < over_own) {
							clear_left = left;
						}
					}
				}
			}
		}
		const double dt = std::clamp(a11y_clock - t.hazard_seen, 0.0, newly ? 1.0 / 60.0 : 0.1); // (SM1: newly said, it was not watched before: a frame's worth, no more)
		t.hazard_seen = a11y_clock;
		t.line_dt = dt;
		std::array<float, 2> widest{}; // (by its first word, whole)
		for (size_t h = 0; h < says.size(); ++h) {
			t.hazard[h] += ((says[h] ? 1.0f : 0.0f) - t.hazard[h]) * static_cast<float>(std::min(1.0, dt / L::FADE_S));
			if (!says[h] && t.hazard[h] < 0.01f) {
				t.hazard[h] = 0.0f;
			}
			if (says[h]) {
				widest = { std::max(widest[0], words_wide(HAZARD_SHORT[h])), std::max(widest[1], words_wide(HAZARD_WORDS[h])) };
			}
		}
		if (v.id != over) { // (the one pointed at stays where it is)
			for (size_t n = 0; n < widest.size(); ++n) {
				const float aside = std::max(std::min(-widest[n] / 2.0f, clear_right - widest[n]), clear_left) + widest[n] / 2.0f;
				t.slide[n] = newly ? aside : t.slide[n] + (aside - t.slide[n]) * static_cast<float>(std::min(1.0, dt / L::MOVE_S));
			}
		}
		if (t.hazards() <= 0.0f) {
			t.line_y = t.line_off = t.line_lift = 0.0f;
		}
	}
	const auto hazards_of = [&](const std::string &id) {
		const auto it = tags.of.find(id);
		return it == tags.of.end() ? 0.0f : it->second.hazards();
	};
	std::vector<std::function<void()>> open_rows; // (Stage 1838) the readings of a vessel pointed at are painted last: over the neighbours' titles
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
			const Rect here = on_screen(seen_now(i));
			const Rect c = slot_card.at;
			const float wide = std::max(110.0f, title_width(vessel_title(v, true), L::TITLE_SIZE) + 2.0f * L::TITLE_PAD); // (only where its tags and title stand: about its middle)
			const Rect zone{ here.cx() - wide / 2.0f - 6.0f, std::max(here.y - 110.0f, 0.0f), wide + 12.0f, 110.0f + 0.35f * here.h };
			under_bar = zone.x < c.x + c.w && c.x < zone.x + zone.w && zone.y < c.y + c.h && c.y < zone.y + zone.h;
		}
		if (!under_bar && !card_facts && !hud_bars_last.empty()) { // (the older card's rows: no bar alone, the tags stand as on main)
			const Rect here = on_screen(seen_now(i));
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
		// (Stage 1838, the user 2027-01-01: "only the title should be visible by default ... hovering should open the full info") at rest the title
		// stands alone; the readings open on a vessel pointed at, in the hand, or in a pour (source or target), eased in and out
		bool pointed = hovered == i || drag == i || v.pours_into >= 0;
		for (const ItemView &o : view.items) {
			pointed = pointed || o.pours_into == i;
		}
		for (const Tags::Zone &z : before) {
			pointed = pointed || (z.id == v.id && drag < 0 && screen_px >= z.x && screen_px < z.x + z.w && screen_py >= z.y && screen_py < z.y + z.h);
		}
		t.open += ((pointed ? 1.0f : 0.0f) - t.open) * static_cast<float>(std::min(1.0, dt / L::FADE_S));
		if (!pointed && t.open < 0.01f) {
			t.open = 0.0f;
		}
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
		const Rect e = on_screen(seen_now(i));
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
		Rect pill{ std::clamp(e.cx() - tw / 2.0f, 8.0f, 1880.0f - tw), std::max(e.y - L::ABOVE - L::TITLE_H - L::HOT_H * hazards_of(v.id), 72.0f), tw, L::TITLE_H }; // (Stage 1888: up by the hot line's height as it comes)
		const auto meets = [&](const Rect &r) {
			return std::any_of(placed.begin(), placed.end(), [&](const Rect &p) { return p.x < r.x + r.w && r.x < p.x + p.w && p.y < r.y + r.h && r.y < p.y + p.h; });
		};
		// (Stage 1952) what has to be clear of the others: the title, and under it the lines that say what it harms, as narrow as they are written
		const auto block = [&](const Rect &p) {
			float w = p.w;
			for (size_t h = 0; h < HAZARD_SHORT.size(); ++h) {
				w = t.hazard[h] > 0.0f ? std::max(w, words_wide(HAZARD_SHORT[h])) : w;
			}
			return Rect{ p.cx() - w / 2.0f, p.y, w, p.h + L::HOT_H * t.hazards() };
		};
		const auto row_rect = [&](const Rect &p) { return Rect{ std::clamp(e.cx() - row_w / 2.0f, 8.0f, 1880.0f - row_w), (tw > 0.0f ? p.y - L::TAG_GAP : p.y + L::TITLE_H) - L::TAG_H, row_w, L::TAG_H }; };
		// crowded: the tags give way first, then the title steps up (it is never left out)
		bool with_tags = !tags_of.empty();
		const float base_y = pill.y;
		const bool row_wanted = with_tags; // (Stage 1838: the readings are over the neighbours' titles when open: they give way to nothing)
		for (int step = 0; step < L::STEPS_MOST && tw > 0.0f && meets(block(pill)); ++step) {
			pill.y -= L::STEP_UP;
		}
		// (Stage 1798, SM1) the title's step up and the tags' giving way are eased, not done in one frame
		const float ease_k = static_cast<float>(std::min(1.0, dt / L::MOVE_S));
		const float want_lift = base_y - pill.y;
		t.lift = t.share < 0.05f ? want_lift : t.lift + (want_lift - t.lift) * ease_k;
		t.row = t.share < 0.05f ? (row_wanted ? 1.0f : 0.0f) : t.row + ((row_wanted ? 1.0f : 0.0f) - t.row) * ease_k;
		pill.y = base_y - t.lift;
		if (v.id == over && t.line_y > 0.0f) { // (Stage 1957) the red line pointed at stays where it is: its beaker, pointed at no more, settles back, and took it from under the pointer
			pill.y = t.line_y - L::TITLE_H;
			t.lift = base_y - pill.y; // (and eased from there once the pointer has gone)
		}
		with_tags = !tags_of.empty() && t.row > 0.02f && t.open > 0.01f;
		const float row_share = share * t.row * t.open;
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
			placed.push_back(block(pill));
			titles.emplace(i, pill);
			tags.zones.push_back(Tags::Zone{ v.id, pill.x, pill.y, pill.w, pill.h });
			if (share > 0.5f) {
				title_rects.emplace_back(i, pill);
			}
			floating_card(pill, share);
			paint_title(pill.x + L::TITLE_PAD, pill.y + 19.0f, name, weak(INK, share), L::TITLE_SIZE);
		}
		if (with_tags) {
			const Rect row = row_rect(pill);
			if (t.open > 0.3f) {
				float total = 0.0f;
				for (const Tag &g : tags_of) {
					total += tag_w(g) + L::TAG_GAP;
				}
				tags.zones.push_back(Tags::Zone{ v.id, row.x, row.y, total, L::TAG_H + L::TAG_GAP });
			}
			open_rows.push_back([this, tags_of, row, row_share, tag_w]() {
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
			});
		}
	}
	for (const auto &paint_row : open_rows) {
		paint_row();
	}
	// (Stage 1888) the lines themselves: under the title, or where the title would be (an empty dish, a tripod). (Stage 1952) The one pointed at is last,
	// over its neighbours; another is written whole where that covers no title, no label, no goal and no other line written whole, else by its first word: of equal neighbours none alone
	std::vector<Rect> taken;
	for (const HudLabel &l : hud_labels) {
		if (l.alpha > 0.0f) {
			taken.push_back(l.rect());
		}
	}
	std::vector<int> lines;
	int last = -1;
	for (size_t k = 0; k < view.items.size(); ++k) {
		const auto known = tags.of.find(view.items[k].id);
		if (known == tags.of.end() || known->second.hazards() <= 0.0f || !visible(static_cast<int>(k))) {
			continue;
		}
		const bool pointed = (hovered == static_cast<int>(k) || view.items[k].id == tags.lit) && drag < 0;
		if (pointed && last < 0) {
			last = static_cast<int>(k);
		} else {
			lines.push_back(static_cast<int>(k));
		}
	}
	if (last >= 0) {
		lines.push_back(last);
	}
	if (!lines.empty()) {
		for (const GoalPlate &p : goal_plates()) {
			taken.push_back(p.r);
		}
	}
	const auto whole_box = [&](int i) { // (where a thing's lines would stand all written whole, as they stood last)
		const Tags::One &t = tags.of[view.items[static_cast<size_t>(i)].id];
		float w = 0.0f;
		for (size_t h = 0; h < HAZARD_WORDS.size(); ++h) {
			w = t.hazard[h] > 0.0f ? std::max(w, words_wide(HAZARD_WORDS[h])) : w;
		}
		const float mid = on_screen(seen_now(i)).cx() + t.slide[1];
		return Rect{ mid - w / 2.0f, t.line_y, w, L::HOT_H * t.hazards() };
	};
	for (const int i : lines) {
		const size_t k = static_cast<size_t>(i);
		Tags::One &t = tags.of[view.items[k].id];
		const Rect e = on_screen(seen_now(i));
		const auto title = titles.find(i);
		const float ease = static_cast<float>(std::min(1.0, t.line_dt / L::MOVE_S));
		const bool newly = t.line_y <= 0.0f;
		const auto free_of_all = [&](const Rect &r) {
			return std::none_of(taken.begin(), taken.end(), [&](const Rect &o) { return meet(o, r); }) &&
					std::none_of(titles.begin(), titles.end(), [&](const auto &o) { return o.first != i && meet(o.second, r); });
		};
		float y = title != titles.end() ? title->second.y + title->second.h : std::max(e.y - L::ABOVE - L::HOT_H * t.hazards(), 72.0f);
		if (title == titles.end()) { // (no title to stand under: up clear of the others by itself, and held there under the pointer as a titled one is)
			float up = 0.0f;
			for (int step = 0; step < L::STEPS_MOST; ++step) {
				const float w = words_wide(HAZARD_SHORT[t.hazard[1] > 0.0f ? 1 : 0]);
				if (free_of_all(Rect{ e.cx() - w / 2.0f, y - up, w, L::HOT_H * t.hazards() })) {
					break;
				}
				up += L::STEP_UP;
			}
			t.line_lift = newly ? up : t.line_lift + (up - t.line_lift) * ease;
			y -= t.line_lift;
			t.line_off = view.items[k].id == over && !newly ? t.line_y - y : t.line_off * (1.0f - ease);
			y += t.line_off;
		}
		t.line_y = y;
		for (size_t h = 0; h < HAZARD_WORDS.size(); ++h) { // (Stage 1952: hot, corrosive, or both, a line each)
			const float share = t.hazard[h];
			if (share <= 0.0f) {
				continue;
			}
			const float full = words_wide(HAZARD_WORDS[h]), brief = words_wide(HAZARD_SHORT[h]);
			const auto place = [&](float w) {
				const float slide = t.slide[0] + (t.slide[1] - t.slide[0]) * (w - brief) / (full - brief);
				return Rect{ std::clamp(e.cx() + slide - w / 2.0f, 8.0f, 1880.0f - w), y, w, L::HOT_H };
			};
			const Rect wide = place(full);
			const bool met = std::any_of(lines.begin(), lines.end(), [&](int o) { return o != i && meet(whole_box(o), wide); });
			const float want = i == last || (!met && free_of_all(wide)) ? 1.0f : 0.0f;
			t.whole[h] = newly ? want : std::clamp(t.whole[h] + (want > t.whole[h] ? ease : -ease), std::min(want, t.whole[h]), std::max(want, t.whole[h]));
			const Rect at = place(brief + (full - brief) * t.whole[h]);
			constexpr uint32_t PAPER = look_b::CARD, RED = look_b::BAD_INK; // (look B's card and its red, as the bars' pill: Stage 1941)
			card(at, weak(PAPER, share), CARD_RADIUS);
			rounded_outline(at, weak(RED, share), CARD_RADIUS, 1.0f);
			const auto write = [&](const char *words, float wide, float part) { // (one fades out before the other comes: never two writings over each other)
				if (part > 0.0f) {
					bold(at.cx() - wide / 2.0f + L::TITLE_PAD, at.y + 16.0f, words, weak(RED, share * part), L::HOT_SIZE);
				}
			};
			write(HAZARD_SHORT[h], brief, 1.0f - 2.0f * t.whole[h]);
			write(HAZARD_WORDS[h], full, 2.0f * t.whole[h] - 1.0f);
			tags.hazards.push_back(Tags::Zone{ view.items[k].id, at.x, at.y, at.w, at.h, h });
			taken.push_back(at);
			if (view.items[k].id == tags.lit && h == tags.lit_hazard) { // (Stage 1957) where its line to the gear starts: its right end
				gear_way_x = at.x + at.w;
				gear_way_y = at.cy();
			}
			y += L::HOT_H * share;
		}
	}
	paint_parts_card();
}

// (Stage 1812, the user 01-01: "resting on the title opens every part, with its everyday name and its %, largest first") a vessel's title rested on
// CARD_REST_S (the pointer within CARD_STRAY_PX of where it came to rest) opens a card of every part of the whole, as the title counts them (the
// layers' and the solids': one list); it stays while the pointer is on the title, the card or the way between; a second card or a vessel in the hand: none
// (Stage 1880, F40) whether a panel drawn over the cards covers the point: the tables' panel, the notebook and its button, a reference tab, the notices, the debug panel
bool Ui::Impl::covered_by_panels(float x, float y) const {
	return under_panel(x, y) || notebook_button().has(x, y) || (notebook_open && NOTEBOOK.has(x, y)) || tab_covers(x, y) || (notices_open && NOTICES.has(x, y)) || (debug_open && DEBUG.has(x, y));
}

void Ui::Impl::parts_card_follow() {
	const float x = screen_px, y = screen_py;
	int over = -1;
	for (const auto &[i, r] : title_rects) {
		if (r.has(x, y) && !covered_by_panels(x, y)) { // (Stage 1880, F40: no card opens unseen beneath a panel)
			over = i;
		}
	}
	if (drag >= 0 || slot_card.open || view.instruments) {
		parts_card.open = false;
		parts_pend = -1;
		return;
	}
	if (parts_card.open && (parts_card.at.has(x, y) || parts_card.way.has(x, y)) && (over == parts_card.item || over < 0)) {
		parts_pend = -1;
		return;
	}
	if (over >= 0) {
		if (parts_pend != over) {
			parts_pend = over;
			parts_pend_since = clock;
			parts_rest_x = x;
			parts_rest_y = y;
		} else if ((x - parts_rest_x) * (x - parts_rest_x) + (y - parts_rest_y) * (y - parts_rest_y) > CARD_STRAY_PX * CARD_STRAY_PX) {
			parts_pend_since = clock;
			parts_rest_x = x;
			parts_rest_y = y;
		} else if (clock - parts_pend_since >= CARD_REST_S - 1e-9) {
			parts_card.open = true;
			parts_card.item = over;
		}
		if (parts_card.open && parts_card.item != over) {
			parts_card.open = false; // (another vessel's title: its own rest first)
		}
		return;
	}
	parts_pend = -1;
	parts_card.open = false;
}

auto Ui::Impl::parts_card_press(float x, float y) -> bool {
	if (!parts_card.open || !parts_card.at.has(x, y)) {
		return false;
	}
	// (Stage 1880, F40) what is drawn over the card takes its own presses, as slot_card_press has it
	if ((mods & Ui::ModRight) || covered_by_panels(x, y)) {
		return false;
	}
	for (const auto &[species, r] : parts_card.rows) {
		if (r.has(x, y)) {
			open_page(species);
			return true;
		}
	}
	return true;
}

auto Ui::Impl::paint_parts_card() -> void {
	parts_card_follow();
	parts_card.rows.clear();
	parts_card.row_words.clear();
	parts_card.words.clear();
	if (!parts_card.open || parts_card.item < 0 || parts_card.item >= static_cast<int>(view.items.size())) {
		parts_card.open = false;
		return;
	}
	const ItemView &v = view.items[static_cast<size_t>(parts_card.item)];
	const auto tr = std::find_if(title_rects.begin(), title_rects.end(), [&](const std::pair<int, Rect> &t) { return t.first == parts_card.item; });
	if (tr == title_rects.end() || (view.secret && view.limits.hides(v.id, "contents"))) {
		parts_card.open = false;
		return;
	}
	std::vector<SubstanceView> in;
	for (const SubstanceView &s : v.contents) {
		if (!s.wall && s.phase != 'g') {
			in.push_back(s);
		}
	}
	std::stable_sort(in.begin(), in.end(), [](const SubstanceView &a, const SubstanceView &b) { return a.g > b.g; });
	constexpr float ROW_H = 24.0f, PAD = 14.0f;
	// (Stage 1812) every part, as many as the screen has room for above or below the title; only then "N more not listed"
	const Rect &room_pill = tr->second;
	const float room = std::max(1064.0f - (room_pill.y + room_pill.h), room_pill.y);
	const size_t MOST_ROWS = static_cast<size_t>(std::max(3.0f, std::floor((room - 2.0f * PAD - 20.0f + 8.0f) / ROW_H)));
	size_t parts_n = 0;
	const auto rows = share_rows(v, in, view.secret && view.limits.hides(v.id, "mass"), MOST_ROWS, &parts_n);
	if (rows.empty()) {
		parts_card.open = false;
		return;
	}
	const auto wide = [](const std::string &t, float size, lab::typeset::Face f) { return static_cast<float>(lab::typeset::width(t, size, f)); };
	const std::string more = parts_n > rows.size() ? text_of("%.0f more not listed", static_cast<double>(parts_n - rows.size())) : std::string();
	float widest = wide(more, 13.0f, lab::typeset::Face::Regular);
	for (const auto &r : rows) {
		widest = std::max(widest, wide(r.second, 15.0f, lab::typeset::Face::Regular));
	}
	const float w = std::min(2.0f * PAD + widest, 420.0f);
	const float h = 2.0f * PAD + ROW_H * static_cast<float>(rows.size()) + (more.empty() ? 0.0f : 20.0f) - 8.0f;
	const Rect &pill = tr->second;
	const float x = std::clamp(pill.cx() - w / 2.0f, 8.0f, 1880.0f - w);
	const bool below = pill.y + pill.h + h <= 1064.0f;
	const float y = below ? pill.y + pill.h : pill.y - h;
	parts_card.at = Rect{ x, y, w, h };
	const float l = std::min(x, pill.x), r = std::max(x + w, pill.x + pill.w), t = std::min(y, pill.y), b = std::max(y + h, pill.y + pill.h);
	parts_card.way = Rect{ l, t, r - l, b - t };
	floating_card(parts_card.at);
	const auto fit = [&](const std::string &s, float size, lab::typeset::Face f) {
		std::string o = s;
		while (o.size() > 1 && wide(o, size, f) > w - 2.0f * PAD) {
			typeset::drop_last(o);
		}
		return o.size() < s.size() ? o + "." : o;
	};
	float ty = y + PAD - 4.0f;
	for (const auto &[species, words] : rows) {
		const Rect row{ x + 4.0f, ty, w - 8.0f, ROW_H };
		if (row.has(screen_px, screen_py)) {
			rect_fill(row, rgba(60, 62, 66));
		}
		text(x + PAD, ty + 17.0f, fit(words, 15.0f, lab::typeset::Face::Regular), cards::ACCENT, 15);
		parts_card.rows.emplace_back(species, row);
		parts_card.row_words.push_back(words);
		parts_card.words += (parts_card.words.empty() ? "" : "; ") + words;
		ty += ROW_H;
	}
	if (!more.empty()) {
		text(x + PAD, ty + 14.0f, fit(more, 13.0f, lab::typeset::Face::Regular), DIM, 13);
		parts_card.words += "; " + more;
	}
}

} // namespace lab
