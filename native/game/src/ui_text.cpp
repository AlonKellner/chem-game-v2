// Text in runs on the screen (Stage 1240, GAME_SPEC §13.25 Text in runs): Ui::show_text's block, painted a Text command
// a run at its measured x, its w 1 + its face; its hover runs' boxes are names (ui.cpp's locate_area,
// ui_names.cpp's names_now).
#include "ui_impl.hpp"

#include <algorithm>
#include <cmath>

namespace lab {

void Ui::show_text(std::vector<typeset::Run> runs, float x, float y, float size, float width) {
	Impl::ShownText &t = impl_->shown_text;
	t.laid = typeset::lay_block(runs, x, y, size, width);
	t.runs = std::move(runs);
	t.x = x;
	t.y = y;
	t.size = size;
	t.width = width;
}

auto Ui::Impl::text_in(float x, float y, const std::string &s, uint32_t color, float size, typeset::Face face) -> void {
	const size_t was = list.commands.size();
	text(x, y, s, color, size);
	if (list.commands.size() > was) {
		list.commands.back().w = 1.0f + static_cast<float>(face); // (§13.25: a run's w 1 + its face; the screen's own text 0)
	}
}

auto Ui::Impl::paint_shown_text() -> void {
	paint_laid(shown_text.laid);
}

// (Stage 1846, §13.24) a laid run's text, in its atoms' colours as far as they are shown: a strip of a letter is the letter's
// command with its style 10 times the strips and which one (DrawCommand::width)
auto Ui::Impl::paint_run(const typeset::Run &run, const typeset::Placed &at, const atoms::Glow &glow) -> void {
	for (const atoms::Piece &p : atoms::pieces(run, at, glow)) {
		const size_t was = list.commands.size();
		text_in(p.x, at.y, p.text, p.color, at.size, run.face);
		if (p.parts > 1 && list.commands.size() > was) {
			list.commands.back().width = static_cast<float>(10 * p.parts + p.part);
		}
	}
}

// (Stage 1846) the colours of the equation `name` this frame: they come while `on` and go when not, over a card's fade, and turn
// from the moment they came
auto Ui::Impl::glow_of(const std::string &name, bool on) -> atoms::Glow {
	const double now = a11y_clock;
	auto found = glows.find(name);
	if (found == glows.end()) {
		if (!on) {
			return {};
		}
		found = glows.emplace(name, AtomGlow{ 0.0f, now, now, true, true }).first;
	}
	AtomGlow &g = found->second;
	if (g.on != on) {
		g.from = g.share(now);
		g.since = now;
		g.on = on;
	}
	g.painted = true;
	return atoms::Glow{ g.share(now), atoms::second_at(now - g.began) };
}

// (Stage 1846) after a painting: what was not painted, or has gone, is forgotten
auto Ui::Impl::forget_glows() -> void {
	std::erase_if(glows, [&](const auto &g) { return !g.second.painted || (!g.second.on && g.second.share(a11y_clock) <= 0.0f); });
	for (auto &[name, g] : glows) {
		g.painted = false;
	}
}

auto Ui::Impl::glows_moving() const -> bool {
	constexpr double SOON_S = 0.3; // (a frame kept may be this late: the turn begins from its start)
	return std::any_of(glows.begin(), glows.end(), [&](const auto &g) {
		const float s = g.second.share(a11y_clock);
		return !g.second.on || s < 1.0f || atoms::turning(a11y_clock - g.second.began, SOON_S);
	});
}

auto Ui::Impl::paint_laid(const std::vector<typeset::Laid> &laid, float fade, const atoms::Glow &glow) -> void {
	for (const typeset::Laid &l : laid) {
		const uint32_t alpha = static_cast<uint32_t>(std::lround(static_cast<float>(l.run.color & 0xffu) * std::clamp(fade, 0.0f, 1.0f)));
		const uint32_t color = (l.run.color & 0xffffff00u) | alpha;
		if (l.run.mark == typeset::Mark::Arrow) { // (Stage 1173) the arrow the face has not: its shaft and its head
			const typeset::ArrowShape a = typeset::arrow_of(l.at);
			line(a.x0, a.y, a.hx, a.y, color, a.stroke);
			polygon({ a.x1, a.y, a.hx, a.y - a.hh, a.hx, a.y + a.hh }, color);
		} else if (!l.run.text.empty()) {
			typeset::Run run = l.run;
			run.color = color;
			paint_run(run, l.at, glow);
		}
	}
}

} // namespace lab
