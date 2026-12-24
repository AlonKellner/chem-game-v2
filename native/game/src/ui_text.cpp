// Text in runs on the screen (Stage 1240, GAME_SPEC §13.25 Text in runs): Ui::show_text's block, painted a Text command
// a run at its measured x, its w 1 + its face; its hover runs' boxes are names (ui.cpp's locate_area,
// ui_names.cpp's names_now).
#include "ui_impl.hpp"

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
	for (const typeset::Laid &l : shown_text.laid) {
		if (!l.run.text.empty()) {
			text_in(l.at.x, l.at.y, l.run.text, l.run.color, l.at.size, l.run.face);
		}
		if (l.run.hover.starts_with("name:") || l.run.hover.starts_with("element:")) {
			name_spots.push_back(NameSpot{ l.run.hover, hover_box(l.run, l.at), 0 }); // (Stage 1254, §13.26) its names open cards too
		}
	}
}

} // namespace lab
