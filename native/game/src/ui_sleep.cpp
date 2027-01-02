// (Stage 1079, GAME_SPEC §13.23) asleep: the player away, the game spends next to nothing. Watched, it dozes after the
// settings' minutes with no input (or at once: Z, the settings' "sleep now", a host's window minimised): a veil comes
// over the screen and the sound glides to silence; then it sleeps, its frames doing nothing, the lab's clock standing.
// Any input wakes it and does nothing else; the veil lifts.
#include "lab/ui.hpp"
#include "lab/look_b.hpp"
#include "ui_impl.hpp"

#include <algorithm>
#include <cmath>
#include <string>

namespace lab {

void Ui::watch_idle(bool on) {
	impl_->idle_watched = on;
	if (!on) {
		impl_->idle_s = 0.0;
	}
}

void Ui::sleep(bool on) {
	Impl &m = *impl_;
	if (on) {
		m.fall_asleep();
	} else if (m.sleep_state != Impl::Sleep::Awake) {
		m.sleep_state = Impl::Sleep::Awake;
		m.idle_s = 0.0;
	}
}

bool Ui::asleep() const {
	return impl_->sleep_state == Impl::Sleep::Asleep;
}

bool Ui::sleeping() const {
	return impl_->sleep_state != Impl::Sleep::Awake;
}

// (Stage 1124, §13.23) the window minimised: asleep unless the player said it runs on; shown again, woken where minimising
// put it to sleep, and (the setting "ask") asked whether it should pause when minimised, the answer kept where the box is
// ticked
void Ui::minimised(bool on) {
	Impl &m = *impl_;
	if (on) {
		if (m.pref_minimised != "run" && m.sleep_state == Impl::Sleep::Awake) {
			m.fall_asleep();
			m.mini_slept = true;
		}
		return;
	}
	if (m.mini_slept) {
		m.mini_slept = false;
		sleep(false);
		if (m.pref_minimised == "ask") {
			m.mini_asking = true;
			m.mini_never = false;
		}
	}
}

void Ui::window(bool minimised_mode, bool drawn) {
	const bool out = minimised_mode || !drawn; // (Stage 1193: hidden is minimised)
	if (out != impl_->window_out) {
		impl_->window_out = out;
		minimised(out);
	}
}

bool Ui::asking_minimised() const {
	return impl_->mini_asking;
}

auto Ui::Impl::mini_press(float x, float y, bool pressed) -> bool {
	if (!mini_asking && !(mini_release && !pressed)) {
		return false;
	}
	mini_release = false; // (the press that answered it: its release is the question's too)
	if (pressed && !down && mini_asking) {
		if (mini_box().has(x, y)) {
			mini_never = !mini_never;
		}
		for (const bool yes : { true, false }) {
			if (mini_button(yes).has(x, y)) {
				if (mini_never) {
					pref_minimised = yes ? "pause" : "run";
					settings_changed = true;
				}
				mini_asking = false;
				mini_release = true;
			}
		}
	}
	down = pressed;
	px = x;
	py = y;
	return true;
}

auto Ui::Impl::paint_minimised() -> void {
	if (!mini_asking) {
		return;
	}
	rect_fill(Rect{ 0, 0, 1920, 1080 }, rgba(0, 0, 0, 120));
	const Rect c = mini_card();
	rect_fill(c, PANEL_FILL);
	outline(c, GUIDE, 2);
	text(c.x + 40, c.y + 50, "The game paused while it was minimised.", INK, 22);
	text(c.x + 40, c.y + 84, "Should the game pause when minimised?", INK, 22);
	button(mini_button(true), "Yes", false, 20);
	button(mini_button(false), "No", false, 20);
	const Rect b = mini_box();
	rect_fill(b, BACKGROUND);
	outline(b, mini_never ? GUIDE : GRID, mini_never ? 3 : 1);
	if (mini_never) {
		text(b.x + 7, b.y + 23, "x", INK, 20);
	}
	text(b.x + 44, b.y + 22, "Don't ask again (settings: \"when minimised\")", INK, 17);
}

// (Stage 1209, GAME_SPEC §13.5 "A spoilt bench") the first declared mistake met and not gone on from, while the bench is shown
auto Ui::Impl::spoil_shown() const -> const Goal * {
	if (menu || shown_scene) {
		return nullptr;
	}
	for (const Goal &g : lab_view.spoils) {
		if (g.spoilt && spoils_told.count(g.id) == 0) {
			return &g;
		}
	}
	return nullptr;
}

// its card takes every press while it stands, and records none: "start again", or "go on"
auto Ui::Impl::spoil_press(float x, float y, bool pressed) -> bool {
	const Goal *g = spoil_shown();
	if (g == nullptr && !(spoil_release && !pressed)) {
		return false;
	}
	spoil_release = false;
	if (pressed && !down && g != nullptr) {
		if (spoil_button(true).has(x, y)) {
			spoil_release = true;
			reset_bench();
		} else if (spoil_button(false).has(x, y)) {
			spoil_release = true;
			for (const Goal &h : lab_view.spoils) { // (Stage 1848) declared more than one way, one mistake is told once: those with this one's hint too
				if (h.hint == g->hint) {
					spoils_told.insert(h.id);
				}
			}
		}
	}
	down = pressed;
	px = x;
	py = y;
	return true;
}

auto Ui::Impl::paint_spoilt() -> void {
	const Goal *g = spoil_shown();
	if (g == nullptr) {
		return;
	}
	rect_fill(Rect{ 0, 0, 1920, 1080 }, rgba(0, 0, 0, 90));
	const size_t painted_from = list.commands.size();
	const Rect c = spoil_card();
	card(c, look_b::CARD, look_b::corner_of(c.h), static_cast<int>(CARD_SHADOW)); // (Stage 1918, look B: the menus' white card, its heading a bar)
	const Rect head{ c.x, c.y, c.w, 48 };
	card(head, look_b::BAD_INK, look_b::corner_of(head.h));
	bold(c.x + 40, c.y + 33, "The bench is spoilt", look_b::HEADING_INK, 24);
	text(c.x + 40, c.y + 86, g->name, INK, 19);
	float y = c.y + 126;
	for (const std::string &line : wrapped("Hint: " + g->hint, 62)) {
		text(c.x + 40, y, line, INK, 18);
		y += 26;
	}
	button(spoil_button(true), "start again", false, 20);
	button(spoil_button(false), "go on", false, 20);
	look_b_from(painted_from);
}

auto Ui::Impl::fall_asleep() -> void {
	if (sleep_state == Sleep::Awake) {
		sleep_state = Sleep::Dozing;
	}
	idle_s = 0.0;
}

// a frame's part of sleep: true where the frame does nothing more (asleep, or the doze ended in it)
auto Ui::Impl::sleep_frame(double seconds) -> bool {
	const double s = seconds > 0.0 ? seconds : 0.0;
	switch (sleep_state) {
	case Sleep::Asleep: return true;
	case Sleep::Dozing:
		sleep_veil = std::min(1.0, sleep_veil + s / Ui::SLEEP_DOZE_S);
		if (sleep_veil >= 1.0) {
			sleep_state = Sleep::Asleep;
			return true;
		}
		return false;
	case Sleep::Awake: break;
	}
	sleep_veil = std::max(0.0, sleep_veil - s / Ui::SLEEP_LIFT_S);
	// (counted where a person's input is what it waits for: not a replay watched, nor two side by side)
	if (idle_watched && pref_sleep_min > 0.0 && !replaying && !side_by) {
		idle_s += s;
		if (idle_s >= pref_sleep_min * 60.0) {
			fall_asleep();
		}
	}
	return false;
}

// an input: true where it only woke the screen (or is the rest of the press that did), so is not the bench's
auto Ui::Impl::woken(bool pressed) -> bool {
	idle_s = 0.0;
	if (woke_down) {
		woke_down = pressed;
		return true;
	}
	if (sleep_state == Sleep::Awake) {
		return false;
	}
	sleep_state = Sleep::Awake;
	woke_down = pressed;
	return true;
}

auto Ui::Impl::paint_sleep(DrawList &out) const -> void {
	if (!(sleep_veil > 0.0)) {
		return;
	}
	const auto alpha = [&](double most) { return static_cast<uint32_t>(std::lround(std::clamp(sleep_veil, 0.0, 1.0) * most * 255.0)); };
	out.commands.push_back(DrawCommand{ DrawCommand::Rect, 0x00000000u | alpha(0.6), 1, 0, 0, 0, 0, 1920, 1080 });
	if (sleep_state != Sleep::Awake) {
		const std::string says = "asleep: any key or click wakes it";
		const auto offset = static_cast<int32_t>(out.text.size());
		out.text += says;
		out.text += '\0';
		out.commands.push_back(DrawCommand{ DrawCommand::Text, (INK & 0xffffff00u) | alpha(1.0), 1, offset, static_cast<int32_t>(says.size()), 770, 548, 0, 28 });
	}
}

} // namespace lab
