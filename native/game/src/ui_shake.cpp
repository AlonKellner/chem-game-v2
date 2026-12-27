// A shut vessel in hand, shaken (Stage 560, GAME_SPEC §13 Shaken by hand): the hand's own motion read from the pointer, or a
// steady shake by the keyboard's S; either is the lab's `shake` while it lasts.
#include "ui_impl.hpp"

#include "chem/math.hpp"

#include <algorithm>
#include <cmath>

namespace lab {

namespace {

constexpr double SEEN_S = 0.6; // the hand's motion is what it did this long
constexpr double TURN_CM = 1.5; // a turn back counts once it has gone this far
constexpr int TURNS_LEAST = 3; // within SEEN_S: some two and a half strokes a second, a shake and no carrying to and fro
constexpr double LEAST_W_KG = 0.3; // gentler than this, it is carried
constexpr double KEY_S = 1.0, KEY_MOST_S = 10.0; // what a press of S shakes for, and the most that presses add up to
constexpr double EASE_S = 0.15; // a key's shake begins and ends over this

} // namespace

auto Ui::Impl::shakes_by_hand() const -> bool {
	return carrying && drag >= 0 && drag < static_cast<int>(view.items.size()) && !pouring && !carrying_group() && view.items[static_cast<size_t>(drag)].kind == "vessel" &&
			view.items[static_cast<size_t>(drag)].place == "bench";
}

auto Ui::Impl::key_shakes() const -> int {
	if (shakes_by_hand()) {
		return drag;
	}
	const bool one = !carrying && drag < 0 && selected >= 0 && selected < static_cast<int>(view.items.size()) && group.size() <= 1;
	return one && view.items[static_cast<size_t>(selected)].kind == "vessel" && view.items[static_cast<size_t>(selected)].place == "bench" ? selected : -1;
}

// a step of a tutorial that asks for a shake has an S among what its play types
auto Ui::Impl::shake_asked() const -> bool {
	if (!guided()) {
		return true;
	}
	const std::vector<TutorialGesture> &all = tutorial->step_gestures();
	return std::any_of(all.begin(), all.end(), [](const TutorialGesture &g) { return g.type.find('s') != std::string::npos; });
}

auto Ui::Impl::shake_key() -> bool {
	const int it = key_shakes();
	if (it < 0) {
		return false;
	}
	if (!shake_asked()) {
		not_now();
		return true;
	}
	// (Stage 1637) OPEN, THE KEY SPILLS IT, as a hand carrying it does. It used to be refused here with "a stopper in
	// its mouth first"; one motion cannot be a refusal by key and a spill by hand without being a special case. A shake
	// at KEY_M_S, reversing KEY_PER_S times a second, accelerates it by 2 pi f v -- about 4 g, which the command's own
	// bound cuts to 2 g. THE CUT MAKES THE SPILL SMALLER, and is a named simplification, not a free one: a 50 mL beaker
	// holding 74.6 mL to its brim holds 21.4 at the bound's 63.9 degrees and only 7.0 at a real shake's 76.3, so a hand
	// in earnest empties it about three times as far. It is cut and not raised because a limit widened after its number
	// is seen is a limit loosened (TDD 1637); raising it is a stage of its own
	if (!view.items[static_cast<size_t>(it)].shut) {
		// (Stage 1637) AN OPEN VESSEL IS CARRIED HARD FOR THE KEY'S OWN SECOND, and the key's clock is the same clock a
		// shut vessel's stir runs on: one press, one second, ten at most. Without it the carry had no end at all -- the
		// vessel stayed tilted for as long as it was held, holding 25.6 mL of its 40, so anything poured in afterwards
		// would have gone over the lip (Watch's probe, 1, 60, 600 and 1800 frames). The bookkeeping below is the shut
		// branch's, kept here rather than shared, because its last two lines differ and a flag between them would hide it
		if (shaking.w_kg > 0.0) { // A STIR WAS RUNNING ON IT, shut until now: another motion, so it ends and the clock restarts
			act({ { "do", "shake" }, { "vessel", shaking.who }, { "on", false } });
			shaking.w_kg = shaking.key_left = shaking.key_since = 0.0;
		}
		if (!(shaking.key_left > 0.0) || shaking.who != id(it)) {
			shaking.key_left = shaking.key_since = 0.0;
			shaking.next = id(it);
			shaking.standing = !shakes_by_hand();
		}
		shaking.key_left = std::min(shaking.key_left + KEY_S, KEY_MOST_S);
		shaking.key_open = true;
		shaking.who = id(it);
		shaking.m_s2 = 0.0; // (a press is always told, since each adds to what the lab has left to do)
		carry_give(std::min(2.0 * 3.14159265358979323846 * KEY_PER_S * KEY_M_S, MOST_M_S2), shaking.key_left);
		return true;
	}
	if (shaking.m_s2 > 0.0) { // A CARRY WAS RUNNING ON IT, open until now (stoppered since): another motion, ended here
		carry_ends();
		shaking.key_left = shaking.key_since = 0.0;
	}
	if (!(shaking.key_left > 0.0) || shaking.who != id(it)) {
		shaking.key_left = shaking.key_since = 0.0;
		shaking.next = id(it);
		shaking.standing = !shakes_by_hand();
	}
	shaking.key_left = std::min(shaking.key_left + KEY_S, KEY_MOST_S);
	shaking.key_open = false;
	if (!paused && (!(shaking.w_kg > 0.0) || shaking.who != id(it))) { // (at once: a tutorial's clock stands until it is shaken)
		// (Stage 581) another's shake by the key still running ends now, not at the next frame the clock may not give
		if (shaking.w_kg > 0.0 && item_index(shaking.who) >= 0) {
			act({ { "do", "shake" }, { "vessel", shaking.who }, { "on", false } });
		}
		shaking.w_kg = 0.0;
		shaking.who = id(it);
		shake_give(KEY_M_S, KEY_PER_S);
	}
	return true;
}

// (Stage 1637) the lab told how hard an OPEN vessel in hand is accelerated, where that has changed by a quarter. Its
// liquid tilts by atan(a / g) and what rides over the lip is lost: the lab's own law, from the one measurement of the
// hand's motion this file already makes. Shut, the same motion stirs instead (shake_give).
//
// SAID TO THE LAB, NOT THROUGH act(), for the reason Stage 1559 gives for the hand itself: "a hand is no gesture of its
// own, and says nothing". How fast a hand moves is not something the player DOES, it is how they are doing it, and
// every frame of every carry would otherwise be a gesture -- journalled when refused, clearing a card that was waiting
// to be cleared, and closing the panel the player's next click needs. It was written through act() first, and the gate
// caught it: oil_and_water's person-paced run got three gestures into its first step and stood there, because the
// `shake on: false` at the end of an ordinary drag disturbed the pour panel the run then clicked.
auto Ui::Impl::carry_give(double m_s2, double for_s) -> void {
	if (shaking.m_s2 > 0.0 ? std::fabs(m_s2 / shaking.m_s2 - 1.0) < 0.25 : !(m_s2 > 0.0)) {
		return;
	}
	std::string why;
	const json command{ { "do", "shake" }, { "vessel", shaking.who }, { "m_s2", std::round(m_s2 * 100.0) / 100.0 },
		{ "for_s", std::round(for_s * 100.0) / 100.0 } };
	if (lab->command(command.dump(), why)) {
		shaking.m_s2 = m_s2;
		shaking.w_kg = 0.0; // (Stage 1637) and a carry turns a stir off, by the same one command: an open vessel is not stirred
		refresh();
	}
}

// (Stage 1637) and the carry's end, for the same reason: not a gesture
auto Ui::Impl::carry_ends() -> void {
	std::string why;
	const json command{ { "do", "shake" }, { "vessel", shaking.who }, { "on", false } };
	if (lab->command(command.dump(), why)) {
		refresh();
	}
	shaking.m_s2 = 0.0;
}

// the lab told how it is shaken, where that has changed by a quarter
auto Ui::Impl::shake_give(double m_s, double per_s) -> void {
	const double w = per_s * m_s * m_s;
	if (shaking.w_kg > 0.0 ? std::fabs(w / shaking.w_kg - 1.0) < 0.25 : !(w > 0.0)) {
		return;
	}
	if (act({ { "do", "shake" }, { "vessel", shaking.who }, { "m_s", std::round(m_s * 100.0) / 100.0 }, { "per_s", std::round(per_s * 100.0) / 100.0 } })) {
		shaking.w_kg = w;
		// (Stage 1637) ONE COMMAND SAYS BOTH, so a stir turns a carry off: this one carries no m_s2 and the lab reads an
		// absent one as none. The screen must know it, or it will later "end" a carry that is already over and take the
		// stir down with it -- which is how Stage 560's own test failed, with its stoppered tube stirred at 0 W/kg
		shaking.m_s2 = 0.0;
	}
}

auto Ui::Impl::shake_frame(double seconds) -> void {
	// what is in hand, or what a key shakes where it stands
	const bool by_hand = shakes_by_hand();
	const int it = by_hand ? drag : shaking.standing && shaking.key_left > 0.0 ? item_index(shaking.next) : -1;
	const bool can = !paused && it >= 0 && view.items[static_cast<size_t>(it)].place == "bench" && (by_hand || !carrying);
	if ((shaking.w_kg > 0.0 || shaking.m_s2 > 0.0) && (!can || id(it) != shaking.who)) { // (Stage 1637: a carry ends as a shake does)
		// (Stage 605) where it has left the bench (put in a centrifuge) the lab ended its shake itself, and is not asked
		if (item_index(shaking.who) >= 0 && view.items[static_cast<size_t>(item_index(shaking.who))].place == "bench") {
			// (Stage 1637) a carry's end is the hand's own, a shake's end the player's gesture
			if (shaking.m_s2 > 0.0 && !(shaking.w_kg > 0.0)) {
				carry_ends();
			} else {
				act({ { "do", "shake" }, { "vessel", shaking.who }, { "on", false } });
			}
		}
		const double left = can ? shaking.key_left : 0.0; // (another's shake begins where this one's ends)
		Shaking next;
		next.key_left = left;
		next.next = shaking.next;
		next.standing = shaking.standing;
		next.asked = shaking.asked;
		shaking = next;
	}
	shaking.asked = by_hand && (shaking.asked || (guided() && shake_asked()));
	if (!can || !(seconds > 0.0)) {
		shaking.seen.clear();
		shaking.key_left = can ? shaking.key_left : 0.0;
		return;
	}
	shaking.who = id(it);
	if (shaking.key_left > 0.0) {
		shaking.key_since += seconds;
		shaking.key_left = std::max(shaking.key_left - seconds, 0.0);
		const bool open = !view.items[static_cast<size_t>(it)].shut; // (Stage 1637) carried hard, where a shut one is stirred
		if (open != shaking.key_open) { // (Stage 1637) A STOPPER PUT IN, OR TAKEN OUT, UNDER A RUNNING SHAKE: the clock
			// belongs to the motion, and this is another motion, so what was running ends and the player presses again.
			// Carried over instead, an open vessel's leftover second became a stoppered one's stir -- Stage 560's own
			// test caught it, its two presses shaking for three seconds
			if (shaking.m_s2 > 0.0) {
				carry_ends();
			} else if (shaking.w_kg > 0.0) {
				act({ { "do", "shake" }, { "vessel", shaking.who }, { "on", false } });
			}
			shaking = Shaking{};
			return;
		}
		if (shaking.key_left > 0.0) {
			if (!open) {
				shake_give(KEY_M_S, KEY_PER_S);
			}
			// (Stage 1637) an open vessel is told nothing more: the lab was given the second at the press and spends it
			// itself, so a bench saved in the middle of one ends it too. This clock is only what the screen draws by
			return;
		}
		if (open) { // (Stage 1637) the key's shake drawn out; the carry itself the lab has already ended, in its own step
			shaking = Shaking{};
			return;
		}
	}
	if (!by_hand) { // a key's shake over, where it stands
		if (shaking.w_kg > 0.0) {
			act({ { "do", "shake" }, { "vessel", shaking.who }, { "on", false } });
		}
		shaking = Shaking{};
		return;
	}
	// the hand's motion, cm, over the last of it
	const double scale = 1.0 / static_cast<double>(glass_px_per_cm());
	shaking.at_s += seconds;
	shaking.seen.push_back({ shaking.at_s, static_cast<double>(px) * scale, static_cast<double>(py) * scale });
	while (shaking.seen.size() > 2 && shaking.at_s - shaking.seen.front()[0] > SEEN_S) {
		shaking.seen.erase(shaking.seen.begin());
	}
	const double span = shaking.seen.back()[0] - shaking.seen.front()[0];
	double square = 0.0; // cm^2/s^2, times s
	for (size_t k = 1; k < shaking.seen.size(); ++k) {
		const double dx = shaking.seen[k][1] - shaking.seen[k - 1][1], dy = shaking.seen[k][2] - shaking.seen[k - 1][2], dt = shaking.seen[k][0] - shaking.seen[k - 1][0];
		square += dt > 0.0 ? (dx * dx + dy * dy) / dt : 0.0;
	}
	int turns = 0;
	for (const size_t axis : { size_t{ 1 }, size_t{ 2 } }) { // (up and down, or to and fro)
		int way = 0, here = 0;
		double end = shaking.seen.front()[axis];
		for (const std::array<double, 3> &p : shaking.seen) {
			const double off = p[axis] - end;
			if (way == 0 ? std::fabs(off) > TURN_CM : off * way < -TURN_CM) {
				here += way != 0 ? 1 : 0;
				way = off > 0.0 ? 1 : -1;
				end = p[axis];
			} else if (off * way > 0.0) {
				end = p[axis];
			}
		}
		turns = std::max(turns, here);
	}
	const double rms = span > 0.0 ? std::sqrt(square / span) * 1e-2 : 0.0, m_s = std::min(rms * std::sqrt(2.0), 5.0), per_s = span > 0.0 ? std::min(0.5 * turns / span, 10.0) : 0.0;
	// (Stage 1637) THE HAND'S OWN CARRY IS NOT READ FROM THE POINTER, and this is where it would be. It was: the rms of
	// the second difference of the positions above. A person-paced run of oil_and_water measured what that gives on an
	// ordinary drag -- 20 m/s^2, the bound, again and again, flickering to 0 between -- because a pointer leaves one
	// place and arrives at another with nothing in between, and 2 g tilts a beaker's surface by 63 degrees and empties
	// it. No bound on that number mends it: a one-frame jump saturates whatever bound it is given, so a bound chosen to
	// make a drag survive would be chosen to make a test pass. The pointer is not an arm. A carried vessel needs an arm
	// of its own -- its own speed and acceleration, the cursor pulling it rather than placing it -- and that is a stage
	// of its own, with a look to approve, not a line here. So the hand tells the lab nothing about a carry, exactly as
	// before this stage, and what this stage keeps is the law, the command, and the key that was refused with it.
	const bool shakes = span > 0.5 * SEEN_S && turns >= TURNS_LEAST && per_s * m_s * m_s > LEAST_W_KG;
	if (shakes && view.items[static_cast<size_t>(it)].shut && shake_asked()) {
		shake_give(m_s, per_s);
	} else if (shaking.w_kg > 0.0 && turns < TURNS_LEAST - 1) {
		act({ { "do", "shake" }, { "vessel", shaking.who }, { "on", false } });
		shaking.w_kg = 0.0;
	}
}

auto Ui::Impl::shake_offset(int index) const -> float {
	if (!(shaking.key_left > 0.0) || index < 0 || id(index) != shaking.who) {
		return 0.0f;
	}
	const double ease = std::clamp(std::min(shaking.key_since, shaking.key_left) / EASE_S, 0.0, 1.0), turn = 2.0 * 3.14159265358979323846 * KEY_PER_S;
	const double way = chem::portable::sin(turn * shaking.key_since), over = index == drag ? way : 1.0 - chem::portable::cos(turn * shaking.key_since); // (from where it stands, up and back down to it)
	return static_cast<float>(-100.0 * KEY_M_S / turn * over * ease * ease * (3.0 - 2.0 * ease)) * glass_px_per_cm();
}

} // namespace lab
