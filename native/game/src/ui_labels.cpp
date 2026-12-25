// A vessel's HUD labels (GAME_SPEC §13.10, R-LESSON-2; docs/TDD_1245_LABEL_TYPES.md) (Stage 1245): the same size at
// every zoom, above the vessel's mouth, tied to it by a thin line, clear of one another, a stack going up a tier.
#include "ui_impl.hpp"

#include "lab/label_types.hpp"


#include <algorithm>
#include <cmath>
#include <map>

namespace lab {

namespace {

constexpr double PI = 3.14159265358979323846;
constexpr float H = 30.0f, TEXT = 16.0f, CHAR = 0.55f * TEXT, SIGN = 30.0f, PAD = 10.0f, TICK = 26.0f, POINT = 8.0f;
constexpr float LEAD = 24.0f, BETWEEN = 6.0f; // the line's least length above the mouth; the gap within a stack
constexpr float APART = 10.0f, HELD = 8.0f; // the gap between two stacks and about a line; a label's reach past its line
constexpr float SPEED = 1500.0f; // px/s: a label's most as it eases to a new place
constexpr float LOW = 0.25f; // its share of itself while the pour bar is held
constexpr size_t SHOWN_MOST = 40; // characters drawn (a goal's name may be longer: its element says all of it)

size_t characters(const std::string &s) {
	return static_cast<size_t>(std::count_if(s.begin(), s.end(), [](char c) { return (static_cast<unsigned char>(c) & 0xc0) != 0x80; }));
}

std::string label_text(const labels::Type &t, const std::string &s) {
	std::string out = s;
	if (characters(out) > SHOWN_MOST) {
		size_t n = 0, k = 0;
		for (; k < out.size(); ++k) { // (to where its character SHOWN_MOST - 3 begins)
			if ((static_cast<unsigned char>(out[k]) & 0xc0) != 0x80 && n++ == SHOWN_MOST - 3) {
				break;
			}
		}
		out = out.substr(0, k) + "...";
	}
	return t.asks ? out + "?" : out;
}

float width_of(const labels::Type &t, const std::string &s) {
	const float text = CHAR * static_cast<float>(characters(label_text(t, s)));
	if (t.shape == labels::Shape::Disc) {
		return std::max(H + 2.0f, text + 2.0f * PAD);
	}
	return SIGN + text + PAD + (t.ticked ? TICK : 0.0f);
}

uint32_t faded(uint32_t color, float alpha) {
	return (color & 0xffffff00u) | static_cast<uint32_t>(std::lround(static_cast<float>(color & 0xffu) * alpha));
}

} // namespace

bool Ui::Impl::label_covered(const Rect &r) const {
	const auto meets = [&](const Rect &o) { return r.x < o.x + o.w && o.x < r.x + r.w && r.y < o.y + o.h && o.y < r.y + r.h; };
	for (const Drawer d : { Drawer::Circuit, Drawer::Supplies, Drawer::Storage, Drawer::Details }) {
		if (drawer_shown(d) && meets(panel_open(d))) {
			return true;
		}
	}
	for (const auto &[region, at] : a11y_regions()) {
		if (region != "panel" && meets(at)) { // (the pair's chips fade it: `ringed`)
			return true;
		}
	}
	return false;
}

const Ui::Impl::HudLabel *Ui::Impl::hud_label(std::string_view name) const {
	for (const HudLabel &l : hud_labels) {
		if (l.name == name) {
			return l.gone || l.ringed || label_covered(l.rect()) ? nullptr : &l;
		}
	}
	return nullptr;
}

// Each vessel's labels wanted now, placed level by level (the nearest the mouths first, so a stack goes up where it
// would collide), then each label eased toward its place
auto Ui::Impl::follow_labels() -> void {
	struct Worn {
		int item = 0;
		float ax = 0.0f, ay = 0.0f;
		bool carried = false;
		std::vector<HudLabel> labels;
	};
	if (const Lab *now = lab ? lab.held.get() : nullptr; now != hud_labels_of) {
		hud_labels_of = now;
		hud_labels.clear();
		hud_labels_at = -1.0;
	}
	std::vector<Worn> vessels;
	for (int i = 0; i < static_cast<int>(view.items.size()); ++i) {
		const ItemView &v = view.items[static_cast<size_t>(i)];
		const bool carried = i == drag && (carrying || moved);
		if (v.kind != "vessel" || (!carried && (v.place != "bench" && v.place != "under")) || !visible(i) || hidden(i)) {
			continue;
		}
		Worn w{ i, 0.0f, 0.0f, carried, {} };
		std::array<int, labels::TYPES.size()> count{};
		// in the table's order, the first nearest the vessel
		for (int type = 0; type < static_cast<int>(labels::TYPES.size()); ++type) {
			const labels::Type &t = labels::TYPES[static_cast<size_t>(type)];
			const auto wear = [&](const std::string &text, bool met) {
				HudLabel l;
				const int n = ++count[static_cast<size_t>(type)];
				l.name = "label:" + v.id + ":" + std::string(t.name) + (n > 1 ? ":" + std::to_string(n) : std::string());
				l.item = v.id;
				l.text = text;
				l.type = type;
				l.met = met;
				l.w = width_of(t, text);
				l.h = t.shape == labels::Shape::Disc ? H + 2.0f : H;
				w.labels.push_back(std::move(l));
			};
			if (t.ticked) { // the goals that judge it where it stands (Stage 1169)
				for (const Goal &g : view.goals) {
					if (g.item == v.id) {
						wear(g.name, g.met);
					}
				}
			}
			for (const VesselLabel &l : v.labels) {
				if (l.type == t.name) {
					wear(l.text, false);
				}
			}
			if (t.name == "own" && !v.second_label.empty()) { // (Stage 1170's)
				wear(v.second_label, false);
			}
		}
		if (w.labels.empty()) {
			continue;
		}
		// its mouth on the screen, where it is seen (a carried one's by its own picture's ease, Stage 578)
		const Rect r = on_screen(i == drag ? taken(drawn(i)) : seen(i));
		w.ax = r.cx();
		w.ay = r.y;
		if (!VIEWED.has(w.ax, w.ay)) {
			continue; // (past the view)
		}
		vessels.push_back(std::move(w));
	}
	// each vessel's labels one stack with one line, straight down to its mouth; the stacks placed from the left. A stack
	// keeps left of the next mouth, so the next one's line always has a way up past it, and no line crosses a label
	std::stable_sort(vessels.begin(), vessels.end(), [](const Worn &a, const Worn &b) { return a.ax < b.ax; });
	struct Line {
		float x, from, to; // a placed stack's line: down from its foot to its mouth
	};
	std::vector<Rect> placed;
	std::vector<Line> lines;
	const float top = VIEWED.y + 4.0f, left = VIEWED.x + BOOKNOTE_W, right = VIEWED.x + VIEWED.w - BOOKNOTE_W;
	for (size_t k = 0; k < vessels.size(); ++k) {
		Worn &v = vessels[k];
		float wide = 0.0f, tall = -BETWEEN;
		for (const HudLabel &l : v.labels) {
			wide = std::max(wide, l.w);
			tall += l.h + BETWEEN;
		}
		const float half = wide / 2;
		// its middle: the stack over its mouth, in the view, and short of the next mouth where there is room for that
		const float lo = std::max(left + half, v.ax + HELD - half), most = std::min(right - half, v.ax - HELD + half);
		float hi = most;
		if (k + 1 < vessels.size()) {
			hi = std::min(hi, std::max(vessels[k + 1].ax - HELD / 2, v.ax + HELD) - half);
		}
		hi = hi < lo ? std::max(lo, most) : hi;
		const float home = std::clamp(v.ax, lo, hi);
		float foot = std::max(v.ay - LEAD, top + tall), x = home;
		for (;;) {
			const auto clear = [&](float c) {
				const Rect r{ c - half, foot - tall, wide, tall };
				if (c < lo - 0.01f || c > hi + 0.01f) {
					return false;
				}
				for (const Rect &o : placed) {
					const bool across = r.x < o.x + o.w + APART - 0.01f && o.x < r.x + r.w + APART - 0.01f;
					if (across && r.y < o.y + o.h + APART - 0.01f && o.y < r.y + r.h + APART - 0.01f) {
						return false; // on a stack
					}
					if (v.ax > o.x - HELD / 2 && v.ax < o.x + o.w + HELD / 2 && o.y + o.h > foot && o.y < v.ay) {
						return false; // its line through a stack
					}
				}
				return std::none_of(lines.begin(), lines.end(), [&](const Line &n) {
					return n.x > r.x - HELD / 2 && n.x < r.x + r.w + HELD / 2 && n.to > r.y && n.from < r.y + r.h;
				});
			};
			// the free place nearest its vessel's middle, beside the stacks and lines in its way
			bool found = clear(home);
			x = home;
			const auto try_at = [&](float c) {
				if (clear(c) && (!found || std::abs(c - v.ax) < std::abs(x - v.ax))) {
					found = true;
					x = c;
				}
			};
			for (const Rect &o : placed) {
				try_at(o.x - APART - half);
				try_at(o.x + o.w + APART + half);
			}
			for (const Line &n : lines) {
				try_at(n.x - HELD / 2 - half);
				try_at(n.x + HELD / 2 + half);
			}
			if (found) {
				break;
			}
			float up = top + tall; // the next tier: over the highest of the stacks' tops under this foot
			for (const Rect &o : placed) {
				if (o.y - APART < foot - 0.01f) {
					up = std::max(up, o.y - APART);
				}
			}
			if (up >= foot - 0.01f) { // (no room under the top bar: left over its vessel)
				x = home;
				break;
			}
			foot = up;
		}
		placed.push_back(Rect{ x - half, foot - tall, wide, tall });
		lines.push_back(Line{ v.ax, foot, v.ay });
		float under = foot;
		for (HudLabel &l : v.labels) {
			// each over the line, however narrow
			const float reach = std::max(0.0f, l.w / 2 - HELD);
			l.dx = std::clamp(x, v.ax - reach, v.ax + reach) - v.ax;
			l.dy = under - v.ay;
			l.ax = v.ax;
			l.ay = v.ay;
			under -= l.h + BETWEEN;
		}
	}
	// eased: from where each was held toward its place, and its fade (SM1: nothing on the screen at once)
	const bool first = hud_labels_at < 0.0;
	const float dt = first ? 0.0f : static_cast<float>(std::max(0.0, a11y_clock - hud_labels_at));
	hud_labels_at = a11y_clock;
	const float share = static_cast<float>(1.0 - chem::portable::exp(-3.0 * static_cast<double>(dt) / FOCUS_FADE_S));
	const float fade = dt / FOCUS_FADE_S;
	const auto toward = [](float from, float to, float most) { return from + std::clamp(to - from, -most, most); };
	const bool bar = pour_bar().has_value();
	const std::optional<ChipRing> ring = chips_shown() ? std::optional<ChipRing>(chip_ring()) : std::nullopt;
	std::vector<HudLabel> before = std::move(hud_labels);
	hud_labels.clear();
	for (Worn &w : vessels) {
		for (HudLabel &l : w.labels) {
			const bool low = bar && (w.item == drag || w.item == pour_over);
			const auto was = std::find_if(before.begin(), before.end(), [&](const HudLabel &b) { return b.name == l.name; });
			float alpha = first ? 1.0f : 0.0f, tick = l.met ? 1.0f : 0.0f;
			if (was != before.end()) {
				const float ex = l.dx - was->dx, ey = l.dy - was->dy;
				const float far = std::sqrt(ex * ex + ey * ey);
				const float step = std::min(far * share, SPEED * dt);
				l.dx = far > 0.5f ? was->dx + ex * step / far : l.dx;
				l.dy = far > 0.5f ? was->dy + ey * step / far : l.dy;
				alpha = was->alpha;
				tick = toward(was->tick, tick, fade);
				before.erase(was);
			}
			l.tick = tick;
			const Rect r = l.rect();
			const auto meets = [&](const Rect &o) { return o.w > 0.0f && r.x < o.x + o.w && o.x < r.x + r.w && r.y < o.y + o.h && o.y < r.y + r.h; };
			l.ringed = ring && (meets(ring->head) || std::any_of(ring->chips.begin(), ring->chips.end(), [&](const auto &c) { return meets(c.second); }));
			l.alpha = toward(alpha, l.ringed ? 0.0f : low ? LOW : 1.0f, fade);
			hud_labels.push_back(std::move(l));
		}
	}
	for (HudLabel &l : before) { // no longer worn: faded out where it was
		l.alpha = toward(l.alpha, 0.0f, fade);
		l.gone = true;
		if (l.alpha > 0.0f) {
			hud_labels.push_back(std::move(l));
		}
	}
}

auto Ui::Impl::paint_labels() -> void {
	follow_labels();
	const int was = room_paint;
	room_paint = 0; // (the screen's own pixels: the same size at every zoom)
	const auto drawn_now = [&](const HudLabel &l) { return l.alpha > 0.0f && !label_covered(l.rect()); };
	// a line a vessel, from its lowest label straight down to its mouth (bent only while the stack eases over)
	std::string lined;
	for (const HudLabel &l : hud_labels) {
		if (drawn_now(l) && l.item != lined) {
			lined = l.item;
			const Rect r = l.rect();
			line(std::clamp(l.ax, r.x + 4.0f, r.x + r.w - 4.0f), r.y + r.h, l.ax, l.ay, faded(0x555555ffu, l.alpha), 1);
			circle(l.ax, l.ay, 2.5f, faded(0x555555ffu, l.alpha));
		}
	}
	for (const HudLabel &l : hud_labels) {
		if (!drawn_now(l)) {
			continue;
		}
		const labels::Type &t = labels::TYPES[static_cast<size_t>(l.type)];
		const uint32_t fill = faded(t.fill, l.alpha), edge = faded(t.edge, l.alpha), ink = faded(t.ink, l.alpha), white = faded(0xffffffffu, l.alpha);
		const Rect r = l.rect();
		const float x = r.x, y = r.y, w = r.w, h = r.h, cy = y + h / 2;
		const float sx0 = x + SIGN / 2; // the sign's middle
		// its outline and what fills it
		switch (t.shape) {
		case labels::Shape::Card:
			rect_fill(r, fill);
			outline(r, edge, 2);
			break;
		case labels::Shape::ArrowTag:
			rect_fill(r, fill);
			outline(r, edge, 2);
			polygon({ r.cx() - POINT, y + h, r.cx() + POINT, y + h, r.cx(), y + h + POINT }, edge);
			break;
		case labels::Shape::Pill:
			circle(x + h / 2, cy, h / 2, fill);
			circle(x + w - h / 2, cy, h / 2, fill);
			rect_fill(Rect{ x + h / 2, y, w - h, h }, fill);
			break;
		case labels::Shape::Disc:
			if (w <= h + 0.5f) {
				circle(r.cx(), cy, h / 2, edge);
				circle(r.cx(), cy, h / 2 - 2, fill);
			} else { // (a longer mark: the disc drawn out)
				circle(x + h / 2, cy, h / 2, edge);
				circle(x + w - h / 2, cy, h / 2, edge);
				rect_fill(Rect{ x + h / 2, y, w - h, h }, edge);
				circle(x + h / 2, cy, h / 2 - 2, fill);
				circle(x + w - h / 2, cy, h / 2 - 2, fill);
				rect_fill(Rect{ x + h / 2, y + 2, w - h, h - 4 }, fill);
			}
			break;
		case labels::Shape::Folded: {
			constexpr float FOLD = 9.0f;
			polygon({ x, y, x + w - FOLD, y, x + w, y + FOLD, x + w, y + h, x, y + h }, fill);
			polygon({ x + w - FOLD, y, x + w, y + FOLD, x + w - FOLD, y + FOLD }, faded(0xd8c890ffu, l.alpha));
			line(x, y, x + w - FOLD, y, edge, 1.5f);
			line(x + w - FOLD, y, x + w, y + FOLD, edge, 1.5f);
			line(x + w, y + FOLD, x + w, y + h, edge, 1.5f);
			line(x + w, y + h, x, y + h, edge, 1.5f);
			line(x, y + h, x, y, edge, 1.5f);
			break;
		}
		}
		// its texture
		switch (t.texture) {
		case labels::Texture::Solid:
			break;
		case labels::Texture::Hatched: // slanted strokes, and the edge dashed
			for (float k = x + h / 2; k + 10.0f <= x + w - h / 2; k += 9.0f) {
				line(k, y + h - 3, k + 10.0f, y + 3, faded(t.edge, 0.3f * l.alpha), 1);
			}
			for (float k = x + h / 2; k < x + w - h / 2; k += 10.0f) {
				const float end = std::min(k + 6.0f, x + w - h / 2);
				line(k, y, end, y, edge, 2);
				line(k, y + h, end, y + h, edge, 2);
			}
			for (int k = 0; k < 4; ++k) { // the ends' dashes
				const double a = PI * (0.5 + (k + 0.15) / 4.0), b = PI * (0.5 + (k + 0.75) / 4.0);
				const float ca = static_cast<float>(chem::portable::cos(a)) * h / 2, sa = static_cast<float>(chem::portable::sin(a)) * h / 2;
				const float cb = static_cast<float>(chem::portable::cos(b)) * h / 2, sb = static_cast<float>(chem::portable::sin(b)) * h / 2;
				line(x + h / 2 + ca, cy - sa, x + h / 2 + cb, cy - sb, edge, 2);
				line(x + w - h / 2 - ca, cy - sa, x + w - h / 2 - cb, cy - sb, edge, 2);
			}
			break;
		case labels::Texture::Dotted:
			for (float py_ = y + 5; py_ < y + h - 2; py_ += 8.0f) {
				for (float px_ = x + 5; px_ < x + w - 2; px_ += 8.0f) {
					circle(px_, py_, 1.0f, faded(t.edge, 0.35f * l.alpha));
				}
			}
			break;
		case labels::Texture::Ruled:
			for (float k = y + 8; k < y + h - 2; k += 7.0f) {
				line(x + 3, k, x + w - 3, k, faded(t.edge, 0.35f * l.alpha), 1);
			}
			break;
		}
		// its sign and its text
		const std::string words = label_text(t, l.text);
		float tx = x + SIGN;
		switch (t.sign) {
		case labels::Sign::Flask:
			rect_fill(Rect{ x, y, SIGN - 6, h }, edge);
			{
				const float m = x + (SIGN - 6) / 2;
				line(m - 3, cy - 9, m + 3, cy - 9, white, 1.5f);
				line(m - 2, cy - 9, m - 2, cy - 2, white, 1.5f);
				line(m + 2, cy - 9, m + 2, cy - 2, white, 1.5f);
				line(m - 2, cy - 2, m - 8, cy + 8, white, 1.5f);
				line(m + 2, cy - 2, m + 8, cy + 8, white, 1.5f);
				line(m - 8, cy + 8, m + 8, cy + 8, white, 1.5f);
			}
			break;
		case labels::Sign::Question:
			circle(sx0, cy, 10, edge);
			text(sx0 - 4, cy + 5, "?", white, TEXT);
			break;
		case labels::Sign::Target:
			circle(sx0, cy, 9, edge);
			circle(sx0, cy, 7, white);
			circle(sx0, cy, 3, edge);
			break;
		case labels::Sign::Letter: // the text itself, bold, in the middle
			tx = r.cx() - CHAR * static_cast<float>(characters(words)) / 2;
			text(tx + 0.7f, cy + 6, words, ink, TEXT);
			break;
		case labels::Sign::Pencil:
			line(sx0 - 6, cy + 6, sx0 + 7, cy - 7, faded(0x555555ffu, l.alpha), 5);
			polygon({ sx0 - 10, cy + 10, sx0 - 8, cy + 4, sx0 - 4, cy + 8 }, ink);
			break;
		}
		text(tx, cy + 6, words, ink, TEXT);
		if (t.ticked) {
			const Rect box{ x + w - TICK, cy - 8, 16, 16 };
			rect_fill(box, white);
			outline(box, edge, 2);
			if (l.tick > 0.0f) {
				const uint32_t green = faded(0x1a8a3affu, l.alpha * l.tick);
				line(box.x + 3, box.y + 8, box.x + 7, box.y + 13, green, 3);
				line(box.x + 7, box.y + 13, box.x + 15, box.y + 2, green, 3);
			}
		}
	}
	room_paint = was;
}

} // namespace lab
