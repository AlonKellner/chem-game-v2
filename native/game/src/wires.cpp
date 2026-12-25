// Where a wire lies on the bench (GAME_SPEC §13 Wires, §18 WR1; Stage 1494, docs/TDD_1494_WIRES.md).
// Stage 1494 as prepared: each answers nothing, so its tests fail until the stage builds them.
#include "lab/wires.hpp"

namespace lab::wires {

const Knobs &knobs() {
	static const Knobs none;
	return none;
}

double Route::length_cm() const {
	return 0.0;
}

Route route(const End &, const End &, std::span<const Box>, std::span<const Point>, const Knobs &) {
	return Route{};
}

bool octilinear(const Route &, double) {
	return false;
}

double clearance(const Route &, std::span<const Box>, double) {
	return -1.0;
}

std::string check_WR1(std::span<const Route>, std::span<const Box>, const Knobs &) {
	return {};
}

std::vector<Crossing> crossings(std::span<const Route>) {
	return {};
}

std::vector<int> layers(std::span<const Route> routes) {
	return std::vector<int>(routes.size(), -1);
}

std::vector<Point> blend(std::span<const Point>, std::span<const Point> now, double, int) {
	return std::vector<Point>(now.begin(), now.end());
}

std::vector<Point> grown(std::span<const Point> corners, double) {
	return std::vector<Point>(corners.begin(), corners.end());
}

double shown_share(double) {
	return 1.0;
}

Meaning lead_meaning(std::string_view, std::string_view) {
	return Meaning::Negative;
}

const char *surface(Meaning) {
	return "wire";
}

Probe on_wall(const glass::Vessel &, double height_cm) {
	return Probe{ 0.0, height_cm, 0.0 };
}

} // namespace lab::wires
