// a stream as it leaves a lip or a tip, and how its liquid moves from there (GAME_SPEC §11, The air between; Stage 174)
#include "lab/stream.hpp"
#include "chem/math.hpp"

#include "lab/contents.hpp"
#include "lab/glassware.hpp"

#include <algorithm>
#include <cmath>

namespace lab::stream {

namespace {

constexpr double PI = 3.14159265358979323846, QUARTER = 1.5707963267948966;
// the least speed a thing is taken to leave at (a drop let go on a level lip would never go), cm/s
constexpr double LEAST_CM_S = 1.0;

double from_speed(const Exit &exit, double from_cm_s) {
	return std::max(from_cm_s >= 0.0 ? from_cm_s : leaves_cm_s(exit), LEAST_CM_S);
}

// the time along its shoulder from its beginning to `to` (cm along the path, between lead and foot): the path's
// length over the speed there, by Simpson's rule
double shoulder_seconds(const Exit &exit, double to, double from) {
	const double begins = exit.lead;
	if (!(to > begins)) {
		return 0.0;
	}
	constexpr int PARTS = 32;
	const double h = (to - begins) / PARTS;
	const auto slow = [&](double s) { return 1.0 / std::sqrt(from * from + 2.0 * GRAVITY * fallen(exit, s)); };
	double sum = slow(begins) + slow(to);
	for (int i = 1; i < PARTS; ++i) {
		sum += (i % 2 == 1 ? 4.0 : 2.0) * slow(begins + i * h);
	}
	return sum * h / 3.0;
}

} // namespace

Exit lip(const glass::Vessel &vessel, int side, double turn, double head_cm, double ml_s) {
	Exit e;
	// what stands over the lip (not yet running: as it will be when the lip lets go, a puddle's thickness or so)
	const double head = std::max(head_cm, 0.15), wide = std::fabs(contents::lip_of(vessel, side).lip_x);
	e.dip = std::max(turn - QUARTER, 0.0);
	// the mouth's opening under the liquid's level: a segment of its circle, as high up the mouth's plane as the head
	// reaches along it, and as wide as the circle is there
	const double up = std::min(head / std::max(chem::portable::sin(turn), 0.2), wide);
	e.a0 = std::max(std::sqrt(std::max(up * (2.0 * wide - up), 0.0)), 0.02);
	e.b0 = 0.49 * head * chem::portable::cos(e.dip);
	// its speed there, what runs over its section; no more than the head gives it
	const double fast = ml_s > 0.0 ? std::min(ml_s / (PI * e.a0 * e.b0), std::sqrt(2.0 * GRAVITY * std::max(head, 0.05))) : 0.0;
	e.head = std::max(fast * fast / (2.0 * GRAVITY), 0.02);
	// drawn in to a thread as it falls about as far as it is deep: what leaves the sides of a round lip leaves toward
	// its middle
	e.draws = std::max(1.2 * e.a0, 0.3);
	e.back = 1.5 * e.b0;
	e.lead = 0.05;
	// its shoulder: its speed's own (v^2 / g, twice the head of that speed); no tighter than the stream is thick
	e.bend = std::max({ 2.0 * e.head, 1.15 * std::sqrt(e.a0 * e.b0), 1.2 * e.b0 });
	e.rise = e.b0 * chem::portable::cos(e.dip);
	e.reach = e.b0 * chem::portable::sin(e.dip) + chem::portable::cos(e.dip) * (e.bend * chem::portable::tan(0.5 * (QUARTER - e.dip)) + e.lead);
	return e;
}

Exit tip(double bore_cm, double ml_s) {
	Exit e;
	e.a0 = e.b0 = 0.5 * std::max(bore_cm, 1.0e-3);
	const double fast = ml_s > 0.0 ? ml_s / (PI * e.a0 * e.b0) : 0.0;
	e.head = std::max(fast * fast / (2.0 * GRAVITY), 0.02);
	e.draws = 1.0;
	return e;
}

double leaves_cm_s(const Exit &exit) {
	return std::sqrt(2.0 * GRAVITY * exit.head);
}

double foot(const Exit &exit) {
	return exit.lead + exit.bend * std::max(QUARTER - exit.dip, 0.0);
}

double foot_fallen(const Exit &exit) {
	return exit.lead * chem::portable::sin(exit.dip) + exit.bend * chem::portable::cos(exit.dip);
}

double fallen(const Exit &exit, double along_cm) {
	const double s = std::max(along_cm, 0.0);
	if (s <= exit.lead) {
		return s * chem::portable::sin(exit.dip);
	}
	const double at_foot = foot(exit);
	if (s <= at_foot && exit.bend > 0.0) {
		return exit.lead * chem::portable::sin(exit.dip) + exit.bend * (chem::portable::cos(exit.dip) - chem::portable::cos(exit.dip + (s - exit.lead) / exit.bend));
	}
	return foot_fallen(exit) + (s - at_foot);
}

double seconds_to(const Exit &exit, double along_cm, double from_cm_s) {
	const double from = from_speed(exit, from_cm_s), s = std::max(along_cm, 0.0), at_foot = foot(exit);
	double seconds = 0.0;
	// its lead: straight, down the slope it leaves at
	const double led = std::min(s, exit.lead), slope = GRAVITY * chem::portable::sin(exit.dip);
	if (led > 0.0) {
		seconds += slope > 1.0e-9 ? (std::sqrt(from * from + 2.0 * slope * led) - from) / slope : led / from;
	}
	if (s > exit.lead) {
		seconds += shoulder_seconds(exit, std::min(s, at_foot), from);
	}
	if (s > at_foot) {
		const double fast = std::sqrt(from * from + 2.0 * GRAVITY * foot_fallen(exit));
		seconds += (std::sqrt(fast * fast + 2.0 * GRAVITY * (s - at_foot)) - fast) / GRAVITY;
	}
	return seconds;
}

double along(const Exit &exit, double seconds, double from_cm_s) {
	if (!(seconds > 0.0)) {
		return 0.0;
	}
	const double from = from_speed(exit, from_cm_s), at_foot = foot(exit);
	const double to_lead = seconds_to(exit, exit.lead, from_cm_s);
	if (seconds <= to_lead) {
		return std::min(from * seconds + 0.5 * GRAVITY * chem::portable::sin(exit.dip) * seconds * seconds, exit.lead);
	}
	const double to_foot = to_lead + shoulder_seconds(exit, at_foot, from);
	if (seconds <= to_foot) {
		// on its shoulder: where the time to come there is this
		double lo = exit.lead, hi = at_foot;
		for (int i = 0; i < 40 && hi - lo > 1.0e-10; ++i) {
			const double mid = 0.5 * (lo + hi);
			(to_lead + shoulder_seconds(exit, mid, from) < seconds ? lo : hi) = mid;
		}
		return 0.5 * (lo + hi);
	}
	const double fast = std::sqrt(from * from + 2.0 * GRAVITY * foot_fallen(exit)), since = seconds - to_foot;
	return at_foot + fast * since + 0.5 * GRAVITY * since * since;
}

double along_to(const Exit &exit, double under_cm) {
	const double to = under_cm + exit.rise; // from where its centre-line leaves
	if (!(to > 0.0)) {
		return 0.0;
	}
	const double led = exit.lead * chem::portable::sin(exit.dip);
	if (to <= led) {
		return to / chem::portable::sin(exit.dip);
	}
	if (to <= foot_fallen(exit) && exit.bend > 0.0) {
		const double c = std::min(std::max(chem::portable::cos(exit.dip) - (to - led) / exit.bend, -1.0), 1.0);
		return exit.lead + exit.bend * (chem::portable::acos(c) - exit.dip);
	}
	return foot(exit) + (to - foot_fallen(exit));
}

double front_seconds(double began_s, double ahead_s, double falls_s) {
	const double behind = std::max(-ahead_s, 0.0);
	if (behind <= 0.0 || began_s + behind < falls_s) {
		return began_s + ahead_s; // (in the air, or the frame ahead: the frame's clock)
	}
	if (began_s >= falls_s) {
		return std::max(began_s - behind, falls_s); // (landed by the lab)
	}
	// (Stage 1425, SM1) the lab lands it within the time the frame is behind: it comes down the rest of its way by then, at
	// twice the lab's pace, from where the frame's clock had it (falls_s - 2 behind) to where it lands, never a leap
	return 2.0 * began_s - falls_s;
}

} // namespace lab::stream
