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

auto Ui::Impl::paint_laid(const std::vector<typeset::Laid> &laid, float fade) -> void {
	for (const typeset::Laid &l : laid) {
		const uint32_t alpha = static_cast<uint32_t>(std::lround(static_cast<float>(l.run.color & 0xffu) * std::clamp(fade, 0.0f, 1.0f)));
		const uint32_t color = (l.run.color & 0xffffff00u) | alpha;
		if (l.run.mark == typeset::Mark::Arrow) { // (Stage 1173) the arrow the face has not: its shaft and its head
			const typeset::ArrowShape a = typeset::arrow_of(l.at);
			line(a.x0, a.y, a.hx, a.y, color, a.stroke);
			polygon({ a.x1, a.y, a.hx, a.y - a.hh, a.hx, a.y + a.hh }, color);
		} else if (!l.run.text.empty()) {
			text_in(l.at.x, l.at.y, l.run.text, color, l.at.size, l.run.face);
		}
	}
}

} // namespace lab
