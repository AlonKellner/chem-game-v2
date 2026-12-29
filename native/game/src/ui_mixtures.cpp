// The compendium's mixtures (Stage 1730, GAME_SPEC §13.27, §18 CV3; docs/TDD_1730_MIXTURES_VIEW.md): the named mixtures the player has met, a row
// each, a page of the tables' panel beside the compounds' list. A mixture's own page is a page of the compendium (ui_compendium_page.cpp).
#include "ui_impl.hpp"

#include "chem/error.hpp"
#include "lab/mixtures.hpp"

#include <algorithm>
#include <string>
#include <vector>

namespace lab {

namespace {

constexpr uint32_t ROW_FILL = 0x2c4a55ffu; // (the compounds' list's: the row the keys are on)
constexpr float ROW_TOP = 142.0f, ROW_H = 52.0f; // (from the design's top; a row's pitch)

uint32_t faded(uint32_t colour, float share) {
	const float a = static_cast<float>(colour & 0xffu) * std::clamp(share, 0.0f, 1.0f);
	return (colour & 0xffffff00u) | static_cast<uint32_t>(std::lround(a));
}

} // namespace

auto Ui::Impl::mixtures_shown() const -> bool {
	const bool notebook = notebook_open && notebook_tab == 2;
	return reference_page == MIXTURES_PAGE && ref_target == reference_page && (notebook || (tables_hosting && tab_live()));
}

auto Ui::Impl::mixture_rows() const -> const std::vector<std::string> & {
	const bool open = a11y_clock - mix_last < 0.25; // (drawn a moment ago: the list was open)
	if (!open) {
		mix_rows.clear();
		mix_since.clear();
	}
	for (const mixtures::Mixture *m : compendium::mixtures_met(memory)) {
		if (std::find(mix_rows.begin(), mix_rows.end(), m->id) == mix_rows.end()) {
			mix_rows.push_back(m->id);
			mix_since[m->id] = open ? a11y_clock : -1.0e9;
		}
	}
	std::erase_if(mix_rows, [&](const std::string &id) { return memory.met_mixtures.count(id) == 0; }); // (another progress loaded)
	return mix_rows;
}

auto Ui::Impl::mixture_row(size_t k) -> Rect {
	return Rect{ NOTEBOOK.x + 20.0f, NOTEBOOK.y + ROW_TOP + static_cast<float>(k) * ROW_H, NOTEBOOK.w - 40.0f, ROW_H - 6.0f };
}

auto Ui::Impl::mixtures_locate(std::string_view what, Rect &r) const -> bool {
	if (!mixtures_shown()) {
		return false;
	}
	const std::vector<std::string> &rows = mixture_rows();
	const auto at = std::find(rows.begin(), rows.end(), what.substr(9));
	if (at == rows.end()) {
		return false;
	}
	r = mixture_row(static_cast<size_t>(at - rows.begin()));
	return true;
}

auto Ui::Impl::mixtures_press(float x, float y) -> bool {
	if (!mixtures_shown()) {
		return false;
	}
	const std::vector<std::string> rows = mixture_rows();
	for (size_t k = 0; k < rows.size(); ++k) {
		if (mixture_row(k).has(x, y)) {
			open_page("mixture:" + rows[k]);
			return true;
		}
	}
	return false;
}

auto Ui::Impl::mixtures_said(std::string_view name, std::string &label, std::string &value) const -> void {
	cards::Content content;
	if (cards::content_of("mixture:" + std::string(name.substr(9)), table_of(view.table), content)) {
		label = content.label;
		value = content.said;
	}
}

auto Ui::Impl::paint_mixtures() -> void {
	const std::vector<std::string> &rows = mixture_rows();
	{
		const std::string cv3 = compendium::check_CV3(memory, rows); // (§18 CV3)
		CHEM_ASSERT(cv3.empty(), cv3.c_str());
	}
	const double now = a11y_clock;
	mix_last = now;
	const chem::SpeciesTable &table = table_of(view.table);
	const float x0 = NOTEBOOK.x + 20.0f;
	text_in(x0, NOTEBOOK.y + 120.0f, text_of("Mixtures you have met (%.0f)", static_cast<double>(rows.size())), INK, 17.0f, typeset::Face::Bold);
	float some = 0.0f; // (how much of the first row shows: the empty list's words go as it comes, SM1)
	for (size_t k = 0; k < rows.size(); ++k) {
		const mixtures::Mixture *m = mixtures::find(rows[k]);
		if (m == nullptr) {
			continue;
		}
		const float a = static_cast<float>(std::clamp((now - mix_since[rows[k]]) / FOCUS_FADE_S, 0.0, 1.0));
		some = std::max(some, a);
		const Rect r = mixture_row(k);
		if (kb_shown && kb_focus == "mixtures:" + rows[k]) {
			rect_fill(r, faded(ROW_FILL, a));
		}
		const typeset::Run name{ m->everyday, typeset::Face::Bold, cards::ACCENT, 0, false, "mixture:" + m->id };
		const std::vector<typeset::Placed> placed = typeset::lay(std::vector<typeset::Run>{ name }, r.x + 8.0f, r.y + 19.0f, 15.0f);
		text_in(placed[0].x, placed[0].y, name.text, faded(name.color, a), 15.0f, name.face);
		if (a >= 1.0f) {
			name_spots.push_back(NameSpot{ name.hover, hover_box(name, placed[0]), 0 });
		}
		text_in(placed[0].x + placed[0].w + 10.0f, r.y + 19.0f, m->scientific, faded(DIM, a), 13.0f, typeset::Face::Regular);
		std::string of = m->kind + " \xC2\xB7 ";
		for (size_t c = 0; c < m->components.size(); ++c) {
			cards::Content content;
			of += (c == 0 ? "" : ", ") + (cards::content_of("name:" + m->components[c].species, table, content) ? content.label : m->components[c].species);
		}
		text_in(r.x + 8.0f, r.y + 38.0f, of, faded(DIM, a), 12.0f, typeset::Face::Regular);
		text_in(r.x + r.w - 18.0f, r.y + 24.0f, "\xE2\x80\xBA", faded(cards::ACCENT, a), 18.0f, typeset::Face::Bold);
		line(r.x, r.y + r.h + 2.0f, r.x + r.w, r.y + r.h + 2.0f, faded(GRID, a), 1);
	}
	if (some < 1.0f) {
		text(x0, NOTEBOOK.y + ROW_TOP + 24.0f, "none met yet: handle a vessel that holds one", faded(DIM, 1.0f - some), 14);
	}
	const std::string foot = "mixtures not yet met stay hidden";
	text_in(NOTEBOOK.x + (NOTEBOOK.w - static_cast<float>(typeset::width(foot, 12.0f))) / 2.0f, NOTEBOOK.y + ref_dh() - 12.0f, foot, DIM, 12.0f, typeset::Face::Regular);
}

} // namespace lab
