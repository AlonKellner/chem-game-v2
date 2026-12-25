// Safety: what the air does to the person at the bench (GAME_SPEC §13.24, Stage 1220,
// docs/TDD_1220_WHAT_IS_BREATHED.md). The law and the limits are lab/breath.hpp's; here is what the lab breathes.
#include "lab/breath.hpp"
#include "lab/knobs.hpp"
#include "lab_impl.hpp"

#include <algorithm>

namespace lab {

// (Stage 1220) the air of the room, as the person at the bench breathes it: every gas of it with limits of its own, at
// its share of the air, in ppm by volume. The plume at their face is the next stage's (T-SMELL-6): a gas is as strong
// here as the room's own air is.
// (Stage 1220) what the room's air is worth to breathe now, read from the air itself and never kept: a gas with limits
// of its own at its share of the air, in ppm by volume, each taking its part of the bar away (1 whole, 0 nothing of it
// safe). The plume at their face is the next stage's (T-SMELL-6): a gas is as strong here as the room's own air is.
auto Lab::Impl::breathed_air(double &harm) const -> double {
	harm = 0.0;
	const auto set = knobs.find(knobs::id_of(knobs::Knob::SafetyAir));
	if (set != knobs.end() && !set->second) { // the knob off: nobody breathes, and both bars read full (W5)
		return 1.0;
	}
	const chem::CellState &breath = world().snapshot_cell(air);
	double whole = 0.0;
	for (size_t s = breath.amount.first(); s < breath.amount.size(); s = breath.amount.after(s)) {
		whole += static_cast<double>(breath.amount[s]);
	}
	double share = 0.0;
	if (whole > 0.0) {
		for (size_t s = breath.amount.first(); s < breath.amount.size(); s = breath.amount.after(s)) {
			if (breath.amount[s] <= 0) {
				continue;
			}
			const breath::Limits *g = breath::of(table().species(chem::SpeciesId{ static_cast<int32_t>(s) }).id);
			if (g == nullptr) { // no limits of its own: it harms nothing (data/breath.json)
				continue;
			}
			const double ppm = 1e6 * static_cast<double>(breath.amount[s]) / whole;
			harm += breath::harm_rate(*g, ppm);
			share += breath::room_share(*g, ppm);
		}
	}
	return std::clamp(1.0 - share, 0.0, 1.0);
}

// (Stage 1220) the person at the bench breathes a step of it: the room's bar is the air's own, the lungs' is what they
// have taken in, which only time and cleaner air give back.
auto Lab::Impl::breathe(double seconds) -> void {
	const auto set = knobs.find(knobs::id_of(knobs::Knob::SafetyAir));
	if (set != knobs.end() && !set->second) { // the knob off: they breathe nothing, and neither bar moves (W5)
		lungs = 1.0;
		lungs_said = room_said = 0;
		return;
	}
	double harm = 0.0;
	const double room_now = breathed_air(harm);
	const double share = 1.0 - room_now;
	lungs = std::clamp(lungs - breath::lungs_rate(harm, share) * seconds, 0.0, 1.0);
	// said once as each bar passes a share of itself, and again where it has filled back over it (Stage 1220)
	const auto spoke = [&](double now, int &said, const char *whose, const char *falling) {
		const breath::Law &law = breath::law();
		int level = now <= 0.0 ? 3 : now < law.danger_share ? 2 : now < law.warn_share ? 1 : 0;
		if (level < said) { // risen: held where it was until it is clear of the line it fell past, by the law's band
			const double line = said >= 3 ? 0.0 : said == 2 ? law.danger_share : law.warn_share;
			if (now < line + law.said_band) {
				return;
			}
		}
		if (level == said) {
			return;
		}
		if (level > said) {
			note(level >= 2 ? Notice::Danger : Notice::Warning, "",
				level >= 3 ? std::string(whose) + " is gone" + falling : std::string(whose) + text_of(" is down to %.0f %% of itself", 100.0 * now) + falling);
		} else if (level == 0) { // below what it was said at, and whole again: it can only have filled back
			note(Notice::Event, "", std::string(whose) + " is well again");
		}
		said = level;
	};
	spoke(lungs, lungs_said, "Your lungs' health", ". Breathe cleaner air and it comes back");
	// (Stage 1280) not "keep what you BOIL out of it": the case that raises this oftenest is a bottle standing open
	// and evaporating, where nothing boils at all (Critic's triage of the approvals, by way of the inbox, 2026-12-25).
	// The words name what is giving the gas off, whichever way it is giving it off.
	spoke(room_now, room_said, "The room's air", ". Stopper or take out what is giving it off");
}

} // namespace lab
