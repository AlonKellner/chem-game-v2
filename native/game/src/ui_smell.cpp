// The smell at the pointer (T-SMELL-7, Stage 1992; GAME_SPEC §12.5 "The smell at the pointer", docs/roadmap/SMELL.md §9): what the
// air about the pointer smells of, or about the mouth of the thing the keys are on, as a card beside it: the smell's bands in
// a disc (the host's shader draws them: CG_DRAW_SMELL), and beside them its words and how strong it is. Read from the last
// frame's air; nothing of it is state, and it goes by the host's seconds.
#include "ui_impl.hpp"

#include "lab/breath.hpp"
#include "lab/text_metrics.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace lab {

namespace {

constexpr float PAD = 12.0f, LINE = 21.0f, WORDS_PX = 17.0f, SAYS_PX = 15.0f, WORDS_W = 190.0f;
constexpr double WORDS_STAND_S = 0.4; // other words take the place of those shown once they have stood so long

double toward(double from, double to, double seconds, double tau) {
	return to + (from - to) * std::exp(-seconds / tau);
}

// the words broken at their commas into lines no wider than `w`
std::vector<std::string> in_lines(const std::string &words, float w) {
	std::vector<std::string> out;
	std::string at;
	size_t from = 0;
	while (from < words.size()) {
		const size_t comma = words.find(", ", from);
		const std::string piece = words.substr(from, comma == std::string::npos ? std::string::npos : comma + 1 - from);
		if (!at.empty() && typeset::width(at + " " + piece, WORDS_PX) > static_cast<double>(w)) {
			out.push_back(std::exchange(at, piece));
		} else {
			at += (at.empty() ? "" : " ") + piece;
		}
		from = comma == std::string::npos ? words.size() : comma + 2;
	}
	out.push_back(at);
	return out;
}

} // namespace

// each gas there that has a row, by its share of the air; a worn mask's own gases are not smelled through it (Stage 1550's list)
auto Ui::Impl::smell_parts(const std::vector<double> &fractions) const -> std::vector<smell::Part> {
	std::vector<smell::Part> out;
	const bool masked = std::find(view.worn.begin(), view.worn.end(), "gas_mask") != view.worn.end();
	for (size_t s = 0; s < fractions.size(); ++s) {
		if (!(fractions[s] > 0.0)) {
			continue;
		}
		const std::string_view id = view.table->species(chem::SpeciesId{ static_cast<int32_t>(s) }).id;
		if (const Smell *row = smells->of_species(id); row != nullptr && !(masked && breath::mask_stops(id))) {
			out.push_back({ fractions[s], row });
		}
	}
	return out;
}

auto Ui::Impl::smell_point(float &x, float &y, int &of) const -> bool {
	of = -1;
	if (smells == nullptr || pref_smells == "off" || view.table == nullptr || carrying || drag >= 0 || pouring || panel || menu || shown_scene) {
		return false;
	}
	if (const int keys = keys_item(); keys >= 0) {
		const Rect r = on_screen(drawn(keys));
		x = r.cx();
		y = r.y;
		of = keys;
	} else {
		x = name_px;
		y = name_py;
	}
	return in_view(x, y) && !on_tables(x, y) && !label_covered(Rect{ x, y, 1.0f, 1.0f });
}

auto Ui::Impl::smell_frame(double seconds) -> void {
	if (smells == nullptr || !(seconds > 0.0)) {
		return;
	}
	SmellCard &c = smell_card;
	float x = 0.0f, y = 0.0f;
	int of = -1;
	smell::Point now;
	std::vector<smell::Part> parts;
	std::vector<double> at;
	const bool smelling = smell_point(x, y, of);
	if (smelling) {
		if (of != c.of || (x - c.rest_x) * (x - c.rest_x) + (y - c.rest_y) * (y - c.rest_y) > CARD_STRAY_PX * CARD_STRAY_PX) {
			c.rest_x = x;
			c.rest_y = y;
			c.rested = 0.0;
		} else {
			c.rested += seconds;
		}
		c.of = of;
		if ((c.open || c.rested >= CARD_REST_S) && gas_fractions(x, y, SMELL_DISC_PX * vw.scale, at)) {
			parts = smell_parts(at);
			now = smell::point(parts);
		}
	} else {
		c.rested = 0.0;
	}
	// it opens where the pointer has rested, as every card of the room's; open, it stays as the pointer sniffs about
	const bool was = c.open;
	c.open = now.intensity >= smell::LEAST * (c.open ? 0.75 : 1.0);
	c.level = std::clamp(c.level + (c.open ? seconds : -seconds) / SMELL_EASE_S, 0.0, 1.0);
	if (c.level <= 0.0) {
		c.w = 0.0f; // (its place is found anew)
		return;
	}
	const bool still = pref_smells == "still";
	if (!was && c.open && c.w <= 0.0f) { // come: as it is at once, and nothing of it seen yet
		c.point = now;
		c.words = c.next = smell::words_of(now, parts);
		c.strongest = now.intensity;
		c.age = 0.0;
	}
	c.age += seconds;
	if (!still) {
		c.moved[0] += smell::SPEEDS[0] * seconds;
		c.moved[1] += smell::SPEEDS[1] * seconds;
	}
	if (!c.open) {
		return; // (going: as it last was)
	}
	c.px = x;
	c.py = y;
	double strongest = now.intensity; // the strongest in view: each mouth's own air
	for (const gas_share::Emitter &e : gas_emitters) {
		const float ex = static_cast<float>(e.x) * gas_px_m, ey = -static_cast<float>(e.y) * gas_px_m;
		if (in_view(ex, ey) && gas_fractions(ex, ey, 0.0f, at)) {
			strongest = std::max(strongest, smell::point(smell_parts(at)).intensity);
		}
	}
	c.strongest = toward(c.strongest, strongest, seconds, SMELL_EASE_S);
	c.point.intensity = toward(c.point.intensity, now.intensity, seconds, SMELL_EASE_S);
	c.point.pleasantness = toward(c.point.pleasantness, now.pleasantness, seconds, SMELL_EASE_S);
	for (size_t n = 0; n < SMELL_NUMBERS; ++n) {
		c.point.look[n] = toward(c.point.look[n], now.look[n], seconds, SMELL_EASE_S);
	}
	const smell::Words words = smell::words_of(now, parts);
	const auto same = [](const smell::Words &a, const smell::Words &b) { return a.words == b.words && a.like == b.like && a.stings == b.stings; };
	c.next_for = same(words, c.next) ? c.next_for + seconds : 0.0;
	c.next = words;
	if (c.next_for >= WORDS_STAND_S) {
		c.words = c.next;
	}
	const std::string pleasant = smell::pleasant_word(c.point.pleasantness);
	c.says = smell::level_word(c.point.intensity) + (pleasant.empty() ? std::string() : ", " + pleasant) + (c.words.stings ? "; it stings" : "");
}

auto Ui::Impl::paint_smell() -> void {
	SmellCard &c = smell_card;
	if (c.level <= 0.0) {
		return;
	}
	const std::vector<std::string> lines = in_lines(c.words.line(), WORDS_W);
	double wide = typeset::width(c.says, SAYS_PX);
	for (const std::string &l : lines) {
		wide = std::max(wide, typeset::width(l, WORDS_PX));
	}
	const float w = PAD + SMELL_GLYPH + PAD + static_cast<float>(std::ceil(wide)) + PAD, h = PAD + SMELL_GLYPH + PAD;
	// its place: beside the pointer and clear of what the screen says and holds; kept while it is clear and near, so that it
	// stands still as the pointer sniffs about
	std::vector<Rect> avoid = hud_keep_clear(c.of);
	if (hand_plate.w > 0.0f) {
		avoid.push_back(hand_plate);
	}
	for (const auto &[k, r] : hud_cards) {
		avoid.push_back(r);
	}
	if (slot_card.open) {
		avoid.push_back(slot_card.at);
	}
	if (parts_card.open) {
		avoid.push_back(parts_card.at);
	}
	const auto meets = [&](float rx, float ry) { // how much of what is there it would lie on
		double on = 0.0;
		for (const Rect &o : avoid) {
			const float dx = std::min(rx + w + 4.0f, o.x + o.w) - std::max(rx - 4.0f, o.x), dy = std::min(ry + h + 4.0f, o.y + o.h) - std::max(ry - 4.0f, o.y);
			on += dx > 0.0f && dy > 0.0f ? static_cast<double>(dx) * static_cast<double>(dy) : 0.0;
		}
		return on;
	};
	const auto off = [&](float rx, float ry) { // from the pointer to its edge
		const float dx = std::max({ rx - c.px, c.px - (rx + w), 0.0f }), dy = std::max({ ry - c.py, c.py - (ry + h), 0.0f });
		return std::hypot(dx, dy);
	};
	const bool placed = c.w > 0.0f;
	if (const float d = off(c.to_x, c.to_y); !placed || d > 260.0f || d < 12.0f || meets(c.to_x, c.to_y) > 0.0) {
		double best = 1e30;
		float tx = c.to_x, ty = c.to_y;
		for (float dy = -360.0f; dy <= 360.0f; dy += 24.0f) {
			for (float dx = -480.0f; dx <= 480.0f; dx += 24.0f) {
				const float rx = std::clamp(c.px + dx - 0.5f * w, VIEWED.x + 4.0f, VIEWED.x + VIEWED.w - w - 4.0f);
				const float ry = std::clamp(c.py + dy - 0.5f * h, VIEWED.y + 4.0f, VIEWED.y + VIEWED.h - h - 4.0f);
				const float far = off(rx, ry);
				if (far < 24.0f) {
					continue;
				}
				const double cost = static_cast<double>(far) + (rx < c.px ? 12.0 : 0.0) + (placed ? 0.3 * static_cast<double>(std::hypot(rx - c.to_x, ry - c.to_y)) : 0.0) + 10.0 * std::sqrt(meets(rx, ry));
				if (cost < best) {
					best = cost;
					tx = rx;
					ty = ry;
				}
			}
		}
		c.to_x = tx;
		c.to_y = ty;
	}
	const double passed = std::clamp(a11y_clock - smell_painted, 0.0, 0.1);
	smell_painted = a11y_clock;
	c.x = placed ? static_cast<float>(toward(c.x, c.to_x, passed, 0.12)) : c.to_x;
	c.y = placed ? static_cast<float>(toward(c.y, c.to_y, passed, 0.12)) : c.to_y;
	c.w = w;
	c.h = h;
	const float share = static_cast<float>(c.level * c.level * (3.0 - 2.0 * c.level));
	const auto weak = [share](uint32_t colour) { return (colour & 0xffffff00u) | static_cast<uint32_t>(std::lround(static_cast<float>(colour & 0xffu) * share)); };
	const float ring = SMELL_DISC_PX * vw.scale; // what air is smelled
	rounded_outline(Rect{ c.px - ring, c.py - ring, 2.0f * ring, 2.0f * ring }, weak(rgba(70, 90, 110, 70)), ring, 1.5f);
	floating_card(Rect{ c.x, c.y, w, h }, share);
	const Rect g{ c.x + PAD, c.y + PAD, SMELL_GLYPH, SMELL_GLYPH };
	const bool still = pref_smells == "still";
	const smell::Look look = smell::look_of(c.point.look);
	const int32_t first = static_cast<int32_t>(list.points.size() / 2);
	const size_t numbers = list.points.size();
	for (const double v : look.knobs) {
		list.points.push_back(static_cast<float>(v));
	}
	for (const double v : look.back) {
		list.points.push_back(static_cast<float>(v));
	}
	for (const double v : look.front) {
		list.points.push_back(static_cast<float>(v));
	}
	for (const double v : { look.soft, look.after, c.point.pleasantness, still ? 0.0 : smell::pulse(c.age), c.moved[0], c.moved[1], 0.0 }) {
		list.points.push_back(static_cast<float>(v));
	}
	const double strength = smell::shown(c.point.intensity, c.strongest);
	list.commands.push_back(DrawCommand{ DrawCommand::Smell, weak(rgba(255, 255, 255, static_cast<int>(std::lround(255.0 * strength)))), 1.0f, first, static_cast<int32_t>((list.points.size() - numbers) / 2), g.x, g.y, g.w, g.h });
	rounded_outline(g, weak(rgba(120, 136, 150, 160)), 0.5f * SMELL_GLYPH, 1.0f); // (its edge: a faint smell's disc is seen to be one)
	const float tx = g.x + g.w + PAD, block = LINE * static_cast<float>(lines.size() + 1);
	float ty = c.y + 0.5f * (h - block) + 16.0f;
	for (const std::string &l : lines) {
		text(tx, ty, l, weak(INK), WORDS_PX);
		ty += LINE;
	}
	text(tx, ty + 1.0f, c.says, weak(DIM), SAYS_PX);
}

void Ui::set_smells(std::shared_ptr<const Smells> smells) {
	impl_->smells = std::move(smells);
}

Ui::SmellShown Ui::smell_shown() const {
	const Impl::SmellCard &c = impl_->smell_card;
	return { c.level, c.point.intensity, c.point.pleasantness, c.x, c.y, c.w, c.h, c.words.line(), c.says };
}

} // namespace lab
