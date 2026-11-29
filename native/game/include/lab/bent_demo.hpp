#pragma once

#include "lab/optics_scene.hpp"
#include "lab/prism_demo.hpp"
#include "lab/ui.hpp"

#include <vector>

// The tubes' scene (GAME_SPEC §12.3, Bent cylinders; Stage 96): glass tubing by the optical pass alone, before any
// bench makes one (Stage 97). A siphon as the user ruled tubing is drawn (2026-11-29): two beakers of a blue solution,
// one standing higher, and a tube from one over into the other in the three kinds of section a tubing with a layer of
// its own has: the vessel's tube in each beaker, of that beaker's complex; a bridge from each, which goes across in
// depth and is a member of every layer it goes through; the rest by itself in the tubing layer, nearer the eye, in
// front of the beakers. An arch half full that crosses nothing, in the placed layer; and an S that comes toward the
// eye and goes back. Nothing moves: no chemistry, no clock.
namespace lab {

class BentDemo final : public OpticsDemo {
public:
	BentDemo();
	BentDemo(const BentDemo &) = delete; // (its bodies point at its own items and tubes)
	BentDemo &operator=(const BentDemo &) = delete;
	void pointer(float, float, bool) override {}
	void turn(double) override {}
	const DrawList &draw() override;
	const OpticsScene &optics() override { return scene_; }

	// for tests: the bodies as they were given to the scene (the two beakers first, then the siphon's five sections:
	// a tube, a bridge, the rest, a bridge, a tube; then the arch and the S), and the scale
	const std::vector<OpticsBody> &bodies() const { return bodies_; }
	static constexpr double PX_PER_CM = 28.4; // twice the bench's scale
	static constexpr double BORE = 0.008, WALL = 0.0012; // m

private:
	ItemView beaker_a_, beaker_b_, glass_wet_, glass_dry_;
	OpticsTube siphon_, arch_, wave_;
	std::vector<OpticsBody> bodies_;
	OpticsScene scene_;
	DrawList list_;
};

} // namespace lab
