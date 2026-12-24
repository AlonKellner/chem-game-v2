// A hand's way across the screen (Stage 1039, GAME_SPEC §13.21; lab/hand.hpp)
#include "lab/hand.hpp"

#include "chem/math.hpp"

#include <algorithm>
#include <cmath>

namespace lab::hand {

namespace {

constexpr double LEAST_S = 0.2, A_BIT_S = 0.1, MOST_S = 1.5; // (a brisk hand's: chosen)
constexpr double OUT_SHARE = 0.8; // of the time, the reach past its place; the rest is the way back
constexpr float OVER_MOST = 8.0f, BOW_MOST = 20.0f; // pixels

// how far along a minimum-jerk reach is at a share of its time
double eased(double t) {
	return t * t * t * (10.0 - 15.0 * t + 6.0 * t * t);
}

} // namespace

double seconds_for(float distance, float size) {
	const double bits = chem::portable::log(static_cast<double>(distance) / std::max(1.0, static_cast<double>(size)) + 1.0) / chem::portable::log(2.0);
	return std::min(MOST_S, LEAST_S + A_BIT_S * bits);
}

std::vector<Point> reach(Point a, Point b, const Reach &how) {
	const float dx = b.x - a.x, dy = b.y - a.y, d = static_cast<float>(chem::portable::hypot(static_cast<double>(dx), static_cast<double>(dy)));
	const int n = std::max(1, static_cast<int>(std::lround((how.seconds > 0.0 ? how.seconds : seconds_for(d, how.size)) / FRAME_S)));
	if (d < 0.5f || n < 5) {
		return std::vector<Point>(static_cast<size_t>(n), b);
	}
	const float ux = dx / d, uy = dy / d;
	const float over = std::min(OVER_MOST, 0.03f * d) * static_cast<float>(how.nth % 3 + 1) / 3.0f;
	const float bow = std::min(BOW_MOST, 0.04f * d) * static_cast<float>(how.nth % 5 + 1) / 5.0f * (how.nth % 2 == 0 ? 1.0f : -1.0f);
	const int out = static_cast<int>(OUT_SHARE * n);
	std::vector<Point> way;
	way.reserve(static_cast<size_t>(n));
	for (int k = 1; k < n; ++k) {
		float along = 0.0f, aside = 0.0f;
		if (k <= out) {
			const double t = static_cast<double>(k) / out;
			along = (d + over) * static_cast<float>(eased(t));
			aside = bow * static_cast<float>(4.0 * eased(t) * (1.0 - eased(t))); // (none at either end)
		} else {
			along = d + over * (1.0f - static_cast<float>(eased(static_cast<double>(k - out) / (n - out))));
		}
		way.push_back({ a.x + ux * along - uy * aside, a.y + uy * along + ux * aside });
	}
	way.push_back(b);
	return way;
}

} // namespace lab::hand
