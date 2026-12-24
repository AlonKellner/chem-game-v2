// (Stage 1079, GAME_SPEC §13.23) asleep: the player away, the game spends next to nothing. Watched, it dozes after the
// settings' minutes with no input (or at once: Z, the settings' "sleep now", a host's window minimised): a veil comes
// over the screen and the sound glides to silence; then it sleeps, its frames doing nothing, the lab's clock standing.
// Any input wakes it and does nothing else; the veil lifts.
#include "lab/ui.hpp"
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
