// Safety: what the air does to the person at the bench (GAME_SPEC §13.24, Stage 1220,
// docs/TDD_1220_WHAT_IS_BREATHED.md). The law and the limits are lab/exposure.hpp's; here is what the lab breathes.
#include "lab/exposure.hpp"
#include "lab/knobs.hpp"
#include "lab_impl.hpp"

#include <algorithm>

namespace lab {

// (Stage 1220) the air of the room, as the person at the bench breathes it: every gas of it with limits of its own, at
// its share of the air, in ppm by volume. The plume at their face is the next stage's (T-SMELL-6): a gas is as strong
// here as the room's own air is.
auto Lab::Impl::breathe(double seconds) -> void {
	const auto set = knobs.find(knobs::id_of(knobs::Knob::SafetyAir));
	if (set != knobs.end() && !set->second) { // the knob off: they breathe nothing, and neither bar moves
		lungs = air_bar = 1.0;
		lungs_said = room_said = 0;
		return;
	}
	const chem::CellState &breath = world().snapshot_cell(air);
	double whole = 0.0;
	for (size_t s = breath.amount.first(); s < breath.amount.size(); s = breath.amount.after(s)) {
		whole += static_cast<double>(breath.amount[s]);
	}
	double harm = 0.0, share = 0.0;
	if (whole > 0.0) {
		for (size_t s = breath.amount.first(); s < breath.amount.size(); s = breath.amount.after(s)) {
			if (breath.amount[s] <= 0) {
				continue;
			}
			const exposure::Limits *g = exposure::of(table().species(chem::SpeciesId{ static_cast<int32_t>(s) }).id);
			if (g == nullptr) { // no limits of its own: it harms nothing (data/exposure.json)
				continue;
			}
			const double ppm = 1e6 * static_cast<double>(breath.amount[s]) / whole;
			harm += exposure::harm_rate(*g, ppm);
			share += exposure::room_share(*g, ppm);
		}
	}
	const double lungs_was = lungs, room_was = air_bar;
	air_bar = std::clamp(1.0 - share, 0.0, 1.0);
	lungs = std::clamp(lungs - exposure::lungs_rate(harm, share) * seconds, 0.0, 1.0);
	// said once as each bar passes a share of itself, and again where it has filled back over it (Stage 1220)
	const auto spoke = [&](double now, double was, int &said, const char *whose, const char *falling) {
		const int level = now <= 0.0 ? 3 : now < exposure::law().danger_share ? 2 : now < exposure::law().warn_share ? 1 : 0;
		if (level == said) {
			return;
		}
		if (level > said) {
			if (level >= 3) {
				note(Notice::Danger, "", std::string(whose) + " is empty: the bench stopped. Reset it to begin again");
			} else {
				note(level >= 2 ? Notice::Danger : Notice::Warning, "",
					std::string(whose) + text_of(" is down to %.0f %% of itself", 100.0 * now) + falling);
			}
		} else if (level == 0 && was < now) {
			note(Notice::Event, "", std::string(whose) + " is well again");
		}
		said = level;
	};
	spoke(lungs, lungs_was, lungs_said, "What you have breathed: your lungs' health", ". Breathe cleaner air");
	spoke(air_bar, room_was, room_said, "The room's air", ". Air it, or keep what you boil out of it");
}

// (Stage 1220) why the bench stopped, where it has
auto Lab::Impl::unsafe_says() const -> std::string {
	if (lungs <= 0.0) {
		return "you have breathed too much: your lungs' health is gone. The bench takes no more time. Reset it to begin again";
	}
	if (air_bar <= 0.0) {
		return "the room's air is past what is safe to work in. The bench takes no more time. Reset it to begin again";
	}
	return {};
}

} // namespace lab
