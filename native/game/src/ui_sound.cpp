// The lab's sound on the screen (GAME_SPEC §13.22, Stage 715): each frame's scene from the bench's view, the mixer
// writing it at the host's rate, the settings' volume and mute over it
#include "lab/ui.hpp"
#include "ui_impl.hpp"

namespace lab {

// every vessel on the bench whose bubbles sound, from the view the last frame left: a steam bubble's and a gas's
// size, their rates, the liquid; placed left to right by its footprint's middle on the bench. Paused, none: the
// sound glides to silence as the picture stands
auto Ui::Impl::sound_scene() const -> sound::Scene {
	sound::Scene out;
	if (!lab || shown_scene || paused || view.cols <= 0) {
		return out;
	}
	for (const ItemView &v : view.items) {
		const double gas = v.gas_per_s + v.plume_per_s;
		if (v.kind != "vessel" || !(v.steam_per_s > 0.0 || gas > 0.0) || !(v.liquid_kg_m3 > 0.0)) {
			continue;
		}
		sound::Source s;
		s.id = v.id;
		s.pan = std::clamp(2.0 * (v.col + 0.5 * v.w) / view.cols - 1.0, -1.0, 1.0);
		s.steam_per_s = v.steam_per_s;
		s.steam_radius_m = v.bubble_radius_cm * 1e-2;
		s.steam_surface = v.bubbles_surface && v.boiling ? 1.0 : 0.0;
		s.subcooled_pa = v.subcooled_pa;
		s.gas_per_s = gas;
		// the gas's bubbles' size: the reaction's, or the plume's where it alone gives off gas
		s.gas_radius_m = (v.gas_per_s > 0.0 ? v.gas_radius_cm : v.plume_bubble_cm) * 1e-2;
		s.rho = v.liquid_kg_m3;
		s.nu = v.liquid_nu;
		s.pressure_pa = v.liquid_pa;
		out.sources.push_back(std::move(s));
	}
	return out;
}

void Ui::sound(float *lr, int frames, int rate) {
	Impl &m = *impl_;
	if (lr == nullptr || frames <= 0 || rate <= 0) {
		return;
	}
	m.mixer.set_scene(m.sound_scene());
	m.mixer.set_volume(m.pref_volume, m.pref_mute);
	m.mixer.render(lr, frames, rate);
}

double Ui::volume() const {
	return impl_->pref_volume;
}

bool Ui::muted() const {
	return impl_->pref_mute;
}

} // namespace lab
