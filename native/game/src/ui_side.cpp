// Side-by-side replays (Stage 250, GAME_SPEC §13.17, §18 D26; docs/TDD_250_SIDE_BY_SIDE.md; the roadmap's T-COM-4): the
// comparison's two runs, each its replay's screen at half its size, across the screen; one transport under them (play,
// speed, in step by their steps or by their labs' clocks, the track with where they begin a step together, back to the
// comparison). Shown over the comparison, which stays open under it: its presses are its own, none recorded.
#include "ui_impl.hpp"

#include <chem/world.hpp>

#include <algorithm>

namespace lab {

namespace {

constexpr float STRIP_Y = 790;
static_assert(SIDE_PASS_SCALE == Ui::Impl::SIDE_SCALE, "(Stage 255) each screen's pass at the size it is shown");

} // namespace

void Ui::side_place(int run, float &x, float &y, float &scale) {
	x = run == 0 ? 0.0f : 960.0f;
	y = Impl::SIDE_TOP;
	scale = Impl::SIDE_SCALE;
}

Ui *Ui::side_screen(int run) {
	// (Stage 512) the host asks this every frame, whatever is shown: it waits for none of the frame's steps. Two replays
	// are opened and closed on the screen's thread alone, their screens their own; a pair's halves are painted and
	// composed of the view, which stands until they are done (Stages 164, 502)
	if (impl_->side_by) {
		return run == 0 || run == 1 ? &impl_->side_by->replay(run).ui() : nullptr;
	}
	return impl_->face_screen(run); // (Stage 301) a pair's halves: each a face of this screen; none: nullptr
}

SideBySide *Ui::side_by_side() {
	impl_->collect();
	return impl_->side_by.get();
}

auto Ui::Impl::open_side() -> void {
	if (!compare_ready()) {
		return;
	}
	side_failed.clear();
	side_by = SideBySide::open(compare_texts[0], *compare_runs[0], compare_texts[1], *compare_runs[1], compare_prepare, side_failed);
	if (side_by) {
		for (int k = 0; k < 2; ++k) {
			side_by->replay(k).set_title(compare_picks[k].title);
		}
		side_by->set_playing(true);
	}
}

auto Ui::Impl::side_rect(const std::string &name) const -> Rect {
	if (!side_by) {
		return Rect{};
	}
	if (name == "side:play") {
		return Rect{ 56, STRIP_Y + 10, 110, 40 };
	}
	if (name == "side:speed") {
		return Rect{ 176, STRIP_Y + 10, 90, 40 };
	}
	if (name == "side:sync") {
		return Rect{ 276, STRIP_Y + 10, 200, 40 };
	}
	if (name == "side:back") {
		return Rect{ 1604, STRIP_Y + 10, 260, 40 };
	}
	if (name == "side:track") {
		return Rect{ 496, STRIP_Y + 20, 1088, 20 };
	}
	return Rect{};
}

auto Ui::Impl::side_pointer(float x, float y, bool now_down) -> bool {
	if (!side_by) {
		return false;
	}
	const bool press = now_down && !down;
	const Rect track = side_rect("side:track");
	const auto to_track = [&] {
		const bool was = side_by->playing();
		side_by->seek(static_cast<double>(std::clamp((x - track.x) / track.w, 0.0f, 1.0f)) * side_by->length());
		side_by->set_playing(was);
	};
	if (side_sliding) {
		if (now_down) {
			to_track();
		} else {
			side_sliding = false;
		}
		return true;
	}
	if (!press) {
		return true;
	}
	if (side_rect("side:play").has(x, y)) {
		side_by->set_playing(!side_by->playing());
	} else if (side_rect("side:speed").has(x, y)) {
		side_by->set_speed(side_by->speed() >= 32.0 ? 1.0 : side_by->speed() * 2.0);
	} else if (side_rect("side:sync").has(x, y)) {
		side_by->set_sync(side_by->sync() == SideBySide::Sync::Step ? SideBySide::Sync::Clock : SideBySide::Sync::Step);
	} else if (side_rect("side:back").has(x, y)) {
		side_by.reset(); // (the comparison, as it was)
	} else if (Rect{ track.x, track.y - 12, track.w, track.h + 24 }.has(x, y)) {
		side_sliding = true;
		to_track();
	}
	return true;
}

auto Ui::Impl::paint_side() -> void {
	list.commands.clear();
	list.points.clear();
	list.text.clear();
	list.images.clear();
	room_paint = 0;
	rect_fill(Rect{ 0, 0, 1920, 1080 }, BACKGROUND);
	list.above = static_cast<int32_t>(list.commands.size()); // (the two screens painted here, by the host)
	text(20, 50, "Side by side", INK, 22);
	const bool step = side_by->sync() == SideBySide::Sync::Step;
	text(200, 50, step ? "in step: each step the two took begun together" : "by the labs' clocks: each where its clock is", DIM, 16);
	for (int k = 0; k < 2; ++k) {
		float x = 0, y = 0, scale = 1;
		Ui::side_place(k, x, y, scale);
		const uint32_t colour = k == 0 ? RUN_A : RUN_B;
		rect_fill(Rect{ x + 20, y - 30, 14, 14 }, colour);
		text(x + 42, y - 17, std::string(k == 0 ? "A: " : "B: ") + compare_picks[k].title, INK, 16);
		outline(Rect{ x, y, 1920 * scale, 1080 * scale }, colour, 2);
		const RunReading &r = side_by->reading(k);
		const int now = side_by->step_now(k);
		const std::string where = now < 0 ? std::string("before its first step") : text_of("step %.0f of %.0f: ", now + 1, static_cast<double>(r.steps().size())) + side_by->step_words(k);
		text(x + 20, y + 1080 * scale + 28, where, INK, 16);
		text(x + 20, y + 1080 * scale + 52, "its lab's clock " + clock_text(std::max<int64_t>(side_by->replay(k).ui().lab().ticks() - r.moments().front().ticks, 0)), DIM, 14);
	}
	// the transport
	const Rect strip{ 40, STRIP_Y, 1840, 60 };
	rect_fill(strip, PANEL_FILL);
	outline(strip, GRID, 1);
	button(side_rect("side:play"), side_by->playing() ? "pause" : "play", side_by->playing(), 18);
	button(side_rect("side:speed"), text_of("%.0fx", side_by->speed()), false, 18);
	button(side_rect("side:sync"), step ? "in step: steps" : "in step: clocks", false, 16);
	button(side_rect("side:back"), "back to the comparison", false, 17);
	const Rect t = side_rect("side:track");
	rect_fill(t, GRID);
	const double length = side_by->length();
	const float share = length > 0.0 ? static_cast<float>(side_by->at() / length) : 0.0f;
	rect_fill(Rect{ t.x, t.y, t.w * share, t.h }, GUIDE);
	if (step) {
		for (const double together : side_by->together()) { // where the two begin a step together
			rect_fill(Rect{ t.x + t.w * static_cast<float>(together / std::max(length, 1e-9)) - 1, t.y - 6, 2, t.h + 12 }, INK);
		}
	}
	text(t.x, t.y - 8, length_text(side_by->at()) + " of " + length_text(length) + (step ? " (the screens' time, each stretch the longer's)" : " (the labs' clocks)"), DIM, 13);
	if (!side_by->difference().empty()) {
		text(56, STRIP_Y + 90, "stopped: " + side_by->difference(), BAD, 15);
	}
}

} // namespace lab
