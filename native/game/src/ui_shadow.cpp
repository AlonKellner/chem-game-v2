// (Stage 300, GAME_SPEC §13.20; docs/TDD_300_SHADOW_LAB.md) The shadow lab on the screen: while the lab is a pair, the
// room's corner shows "real | ideal", the one pressed the one drawn; the settings' presets make the pair, or end it.
#include "ui_impl.hpp"
#include "lab/knobs.hpp"

namespace lab {

auto Ui::Impl::show_ideal(bool on) -> void {
	if (on == ideal_shown) {
		return;
	}
	ideal_shown = on;
	std::swap(message, message_hidden); // (each lab's refusal said on its own screen)
	viewed = 0; // (the other lab's view taken)
	refresh();
}

// (the settings' presets tab) a preset's "ideal": the pair made with its knobs off, the ideal lab made from here; pressed
// where it is the pair's preset already, the pair ended
auto Ui::Impl::set_ideal(const std::string &preset) -> void {
	const std::string made = lab->shadow_made();
	const json was = made.empty() ? json() : json::parse(made, nullptr, false);
	const bool same = was.is_object() && was.value("preset", "") == preset && !was.contains("knobs");
	if (same) {
		act({ { "do", "shadow" }, { "off", true } });
		show_ideal(false);
		return;
	}
	act({ { "do", "shadow" }, { "preset", preset } });
}

auto Ui::Impl::paint_shadow() -> void {
	// (Stage 164: painted while a frame's steps run; the pair and how it was made change by commands alone, never by steps)
	if (!lab || lab.held->ideal() == nullptr) {
		return;
	}
	const bool ideal = ideal_shown;
	button(shadow_rect(0), "real", !ideal, 15);
	button(shadow_rect(1), "ideal", ideal, 15);
	if (ideal) {
		const json made = json::parse(lab.held->shadow_made(), nullptr, false);
		const knobs::Preset *p = made.is_object() && made.contains("preset") ? knobs::find_preset(made.value("preset", "")) : nullptr;
		const std::string says = p != nullptr ? "ideal: " + p->label : "ideal: its own knobs";
		text(shadow_rect(1).x + shadow_rect(1).w + 10, shadow_rect(1).y + 20, says, INK, 15);
	}
}

} // namespace lab
