// (Stage 300, GAME_SPEC §13.20, §18 D32; docs/TDD_300_SHADOW_LAB.md) The shadow lab: a pair of labs, the real one and
// its ideal one (a preset's knobs off), one input and one clock. The ideal lab is the real lab's own: given every
// command it is given (Lab::command), run to its clock (Lab::run, Lab::advance), saved, copied and digested with it.
#include "lab/reasons.hpp"
#include "lab/shadow.hpp"
#include "lab_impl.hpp"

namespace lab {

std::string check_D32(const PairTrace &p) {
	if (p.broken) {
		return {}; // a lab that failed takes no more: held to nothing
	}
	if (p.real_ticks != p.ideal_ticks) {
		return "D32: the ideal lab's clock is " + std::to_string(p.ideal_ticks) + " ticks, the real lab's " + std::to_string(p.real_ticks);
	}
	if (p.given != p.taken) {
		return "D32: the real lab gave its ideal lab " + std::to_string(p.given) + " commands, and it was given " + std::to_string(p.taken);
	}
	return {};
}

Lab::Impl::Shadow::Shadow(const Shadow &other) : lab(other.lab ? other.lab->copy() : nullptr), made(other.made) {
}

const Lab *Lab::ideal() const {
	return impl_->shadow.lab.get();
}

std::optional<Reason> Lab::ideal_refusal() const {
	return impl_->ideal_refused;
}

std::string Lab::shadow_made() const {
	return impl_->shadow.lab ? impl_->shadow.made.dump() : std::string();
}

// the ideal lab: this lab copied as it stands, no pair of its own, its knobs as `made` says, each as `preset` and `knob`
// set them (every knob may change at any time, §13.19)
std::unique_ptr<Lab> Lab::Impl::make_ideal(const json &how, std::string &why) const {
	std::unique_ptr<Lab> l = copied();
	Impl &i = *l->impl_;
	i.shadow = Shadow{};
	i.pair_taken = i.pair_given = 0;
	if (sim->step_ticks() != i.sim->step_ticks()) {
		i.sim->set_step_ticks(sim->step_ticks()); // (a slowed clock's steps, as this lab's)
	}
	i.check = check;
	i.unchecked = unchecked; // (Stage 1155: a shadow as its lab)
	if (how.contains("preset") && !i.cmd_preset(json{ { "id", how.at("preset") }, { "on", false } }, why)) {
		return nullptr;
	}
	if (how.contains("knobs")) {
		knobs::Settings set;
		if (!knobs::read(how.at("knobs"), set, why)) {
			why = refuse("shadow_knobs", "the ideal lab's knobs: {why}", { { "why", why } });
			return nullptr;
		}
		for (const auto &[id, on] : set) {
			if (!i.cmd_knob(json{ { "id", id }, { "on", on } }, why)) {
				return nullptr;
			}
		}
	}
	return l;
}

// `shadow` (GAME_SPEC §13.20, Stage 300): {"do": "shadow", "preset"?, "knobs"?} the ideal lab made (again) from this
// lab as it stands; {"off": true} the pair ended
bool Lab::Impl::cmd_shadow(const json &c, std::string &why) {
	if (c.value("off", false)) {
		shadow = Shadow{};
		pair_given = 0;
		return true;
	}
	json how = json::object();
	for (const char *k : { "preset", "knobs", "show" }) { // (Stage 302: "show", the screen's as the lab opens)
		if (c.contains(k)) {
			how[k] = c.at(k);
		}
	}
	shadow = Shadow{}; // (not copied into the ideal lab)
	std::unique_ptr<Lab> l = make_ideal(how, why);
	if (!l) {
		return false;
	}
	shadow.lab = std::move(l);
	shadow.made = std::move(how);
	pair_given = 0;
	return true;
}

// (D32) the lab behind run to the other's clock, its last step cut to end there; then the pair held to D32
bool Lab::Impl::pair_clock(const Lab::RunOptions &o, std::string &why) {
	if (!shadow.lab) {
		return true;
	}
	Impl &i = *shadow.lab->impl_;
	if (!broken && !i.broken) {
		Lab::RunOptions f;
		f.longest = o.longest;
		const int64_t a = world().ticks(), b = i.world().ticks();
		int64_t done = 0;
		std::string no;
		if (b < a) {
			i.stamp = next_stamp();
			i.run_for(a - b, f, no, done); // (its own failure its own: the ideal lab takes no more, and says so on its screen)
		} else if (a < b) {
			stamp = next_stamp();
			if (!run_for(b - a, f, why, done)) {
				return false;
			}
		}
	}
	const std::string fails = check_D32(PairTrace{ world().ticks(), i.world().ticks(), pair_given, i.pair_taken, broken || i.broken });
	if (!fails.empty()) {
		broken = true;
		why = "an invariant failed: " + fails;
		keep_failure(fails, "", why); // (Stage 822)
		return false;
	}
	return true;
}

} // namespace lab
