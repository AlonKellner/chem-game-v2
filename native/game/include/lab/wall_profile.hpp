#pragma once
// A vessel's wall as a profile (GAME_SPEC §6 "The wall", Stage 591, docs/TDD_591_WALL_PROFILES.md), pure: the glass's
// temperature along its height, the fin equation's steady shape held to the means of the wall's two cells (the wet
// wall up to the liquid's level, the dry wall over it). Heat stays in the cells: the profile is the shape their means
// take, read for what a cell's one temperature cannot say (a face's deposit where it is cold, the drawing, the
// conductances between the cells and what they touch).
#include <vector>

namespace lab::walls {

// a stretch of wall over which nothing it touches changes: its length along the wall (m); the glass's conductance
// along it, k t P (W m/K: the heat up the glass per kelvin a metre); what it passes to its inside and its outside a
// metre of it, h P (W/(m K)), and to what temperatures (K); the glass's heat capacity a metre, rho c t P (J/(m K))
struct Segment {
	double length = 0.0;
	double along = 0.0;
	double inside = 0.0, inside_k = 0.0;
	double outside = 0.0, outside_k = 0.0;
	double heat = 0.0;
};

// The wall's profile: its foot at the floor's temperature, its brim passing no heat, cut at `split` (m along the wall:
// the wet wall below, the dry over it). Steady, the fin equation, d/ds (K dT/ds) = H_i (T - T_i) + H_o (T - T_o) on
// each segment, continuous in T and in its heat along the glass where they meet (solved stably from the brim down as
// each junction's heat against its temperature, then up from the foot). Each cell's profile is the steady one and
// its own offset in the shape of its slowest mode (nought where it meets another cell, its mean over the cell's heat
// capacity one: the wet wall's half sine between the floor and the split, the dry wall's quarter sine up to its free
// brim), so the profile, weighted by the glass's heat capacity, has each cell's temperature for its mean
class Profile {
public:
	Profile() = default;
	Profile(std::vector<Segment> segments, double foot_k, double split, double wet_k, double dry_k);

	double length() const { return ends_.empty() ? 0.0 : ends_.back(); }
	double split() const { return split_; }
	// the profile (K) at a height along the wall (m), and its steady part
	double at(double s) const;
	double steady(double s) const;
	// over a stretch: the mean weighted by the glass's heat capacity, and the plain integral of the temperature (K m)
	double mean(double from, double to) const;
	double integral(double from, double to) const;
	double steady_mean(double from, double to) const;
	// the steady heat up the glass at a height (W): at the foot, what the floor gives the wall; at the split, what
	// the wet wall gives the dry
	double steady_heat(double s) const;
	// each cell's offset from its steady mean (K)
	double wet_offset() const { return wet_.offset; }
	double dry_offset() const { return dry_.offset; }

private:
	struct Piece {
		double from = 0.0, length = 0.0, along = 0.0, exchange = 0.0, far = 0.0, heat = 0.0, m = 0.0;
		double theta0 = 0.0, theta1 = 0.0, flux0 = 0.0;
	};
	// a cell's offset's shape: the fin's own response to a uniform change of what it touches, nought where it meets
	// another cell, flat a fin's length 1/m from there (m over the cell's stretches); as m goes to nought the
	// conduction's parabola. Scaled to a mean of one over the cell's heat capacity
	struct Mode {
		double from = 0.0, to = 0.0, m = 0.0, scale = 1.0, offset = 0.0;
		bool free_top = false; // (the dry wall's brim passes nothing; the wet wall is held at both ends)
		double at(double s) const;
		double integral(double a, double b) const;
	};
	const Piece &piece(double s, size_t *index = nullptr) const;
	double piece_integral(const Piece &p, double x0, double x1) const;
	double steady_integral(double from, double to, bool weighted) const;
	double mode_integral(const Mode &w, double from, double to, bool weighted) const;

	std::vector<Piece> pieces_;
	std::vector<double> ends_;
	double split_ = 0.0;
	Mode wet_, dry_;
};

} // namespace lab::walls
