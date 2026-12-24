// A hand's way across the screen (Stage 1039, GAME_SPEC §13.21; lab/hand.hpp)
#include "lab/hand.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace {

using lab::hand::Point;

// what is wrong with a reach as a person's, "" where nothing is: it ends on its place, never leaps, starts and ends slow,
// and strays from the straight way by no more than a hand does
std::string wrong(const std::vector<Point> &way, Point a, Point b) {
	if (way.empty() || way.back().x != b.x || way.back().y != b.y) {
		return "it does not end on its place";
	}
	const float d = std::hypot(b.x - a.x, b.y - a.y);
	std::vector<float> steps;
	Point last = a;
	for (const Point &p : way) {
		steps.push_back(std::hypot(p.x - last.x, p.y - last.y));
		last = p;
		const float along = d > 0.0f ? ((p.x - a.x) * (b.x - a.x) + (p.y - a.y) * (b.y - a.y)) / d : 0.0f;
		const float aside = d > 0.0f ? std::fabs((p.x - a.x) * (b.y - a.y) - (p.y - a.y) * (b.x - a.x)) / d : 0.0f;
		if (along < -1.0f || along > d + 9.0f || aside > 21.0f) {
			return "it strays";
		}
	}
	const float most = *std::max_element(steps.begin(), steps.end());
	// (a minimum-jerk reach is at its fastest 15/8 of its mean, and the overshoot's way back takes a fifth of the time)
	if (most > 3.0f * d / static_cast<float>(way.size()) + 1.0f) {
		return "it leaps";
	}
	if (way.size() >= 12 && (steps.front() > 0.3f * most + 0.5f || steps.back() > 0.3f * most + 0.5f)) {
		return "it starts or stops at once";
	}
	return {};
}

} // namespace

TEST_CASE("hand: a reach is a person's, wherever it goes: it ends on its place, eased, and never leaps (Stage 1039)") {
	uint32_t nth = 0;
	const Point a{ 960.0f, 540.0f };
	for (const Point b : { Point{ 1900.0f, 1060.0f }, Point{ 961.0f, 540.0f }, Point{ 10.0f, 540.0f }, Point{ 960.0f, 20.0f }, Point{ 700.0f, 610.0f } }) {
		for (const float size : { 4.0f, 24.0f, 300.0f }) {
			CAPTURE(b.x);
			CAPTURE(size);
			CHECK(wrong(lab::hand::reach(a, b, { size, 0.0, nth++ }), a, b) == "");
		}
	}
}

TEST_CASE("hand: its check finds a leap, a wrong end and a way far aside (Stage 1039)") {
	const Point a{ 0.0f, 0.0f }, b{ 600.0f, 0.0f };
	const std::vector<Point> good = lab::hand::reach(a, b);
	REQUIRE(wrong(good, a, b) == "");
	std::vector<Point> leap(good.size(), b), off = good, aside = good;
	off.back().x -= 1.0f;
	aside[aside.size() / 2].y += 60.0f;
	CHECK(wrong(leap, a, b) != "");
	CHECK(wrong(off, a, b) != "");
	CHECK(wrong(aside, a, b) != "");
}

TEST_CASE("hand: the time asked is the time taken; its own is longer for the further and the smaller (Stage 1039)") {
	const Point a{ 100.0f, 100.0f }, b{ 900.0f, 500.0f };
	CHECK(lab::hand::reach(a, b, { 24.0f, 2.0, 0 }).size() == 120);
	CHECK(lab::hand::seconds_for(1000.0f, 20.0f) > lab::hand::seconds_for(200.0f, 20.0f));
	CHECK(lab::hand::seconds_for(1000.0f, 10.0f) > lab::hand::seconds_for(1000.0f, 100.0f));
	CHECK(lab::hand::seconds_for(2200.0f, 1.0f) <= 1.5);
	CHECK(lab::hand::reach(a, a).size() >= 1); // (no way to go: it is there)
}

TEST_CASE("hand: the same reach is the same frames, and the next one goes another way (Stage 1039)") {
	const Point a{ 100.0f, 100.0f }, b{ 900.0f, 500.0f };
	const auto same = [](const std::vector<Point> &p, const std::vector<Point> &q) {
		return p.size() == q.size() && std::equal(p.begin(), p.end(), q.begin(), [](const Point &m, const Point &n) { return m.x == n.x && m.y == n.y; });
	};
	CHECK(same(lab::hand::reach(a, b, { 24.0f, 0.0, 7 }), lab::hand::reach(a, b, { 24.0f, 0.0, 7 })));
	CHECK_FALSE(same(lab::hand::reach(a, b, { 24.0f, 0.0, 7 }), lab::hand::reach(a, b, { 24.0f, 0.0, 8 })));
}
