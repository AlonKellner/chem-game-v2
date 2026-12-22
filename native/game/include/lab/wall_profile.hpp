#pragma once
// A vessel's wall as a profile (GAME_SPEC §6 "The wall", Stage 591, docs/TDD_591_WALL_PROFILES.md), pure: the glass's
// temperature along its height, the fin equation's steady shape held to the means of the wall's two cells (the wet
// wall up to the liquid's level, the dry wall over it). Heat stays in the cells: the profile is the shape their means
// take, read for what a cell's one temperature cannot say (a face's deposit where it is cold, the drawing, the
// conductances between the cells and what they touch).
#include <functional>
#include <string>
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
// the wet wall below, the dry over it). The fin equation, d/ds (K dT/ds) = H_i (T - T_i) + H_o (T - T_o) - q on each
// segment, continuous in T and in its heat along the glass where they meet (solved stably from the brim down as each
// junction's heat against its temperature, then up from the foot). Steady (q nought), its steady part; each cell its
// own uniform source q (W/m: its glass warming or cooling at one rate, the cell's own lumped change), the two found so
// that the profile, weighted by the glass's heat capacity, has each cell's temperature for its mean. The profile is
// then one solution of the equation: continuous in T and in its heat everywhere, its junctions free
class Profile {
public:
	Profile() = default;
	// (reads: the heights, m, its knots' among them, at which WP3 holds it within its bounds; resolution: what its
	// temperatures are good to, K, its bounds that much wider)
	Profile(std::vector<Segment> segments, double foot_k, double split, double wet_k, double dry_k, std::vector<double> reads = {}, double resolution = 0.0);
	// (the profile of the cells' own sources alone, before WP3 bounds it: for its self-test)
	double sourced_at(double s) const { return fitted(s); }
	// (Stage 653) its lowest and highest over its length, exact: each piece's ends and the one height it may turn at
	void fitted_range(double &lo, double &hi) const;

	double length() const { return ends_.empty() ? 0.0 : ends_.back(); }
	double split() const { return split_; }
	// the profile (K) at a height along the wall (m), and its steady part
	double at(double s) const;
	double steady(double s) const;
	// over a stretch: the mean weighted by the glass's heat capacity, and the plain integral of the temperature (K m)
	double mean(double from, double to) const;
	double integral(double from, double to) const;
	double steady_mean(double from, double to) const;
	// the heat up the glass at a height (W), the profile's and the steady part's: at the foot, what the floor gives
	// the wall; at the split, what the wet wall gives the dry
	double heat(double s) const;
	double steady_heat(double s) const;
	// each cell's source (W/m: positive, its glass warmer than steady)
	double wet_source() const { return wet_q_; }
	double dry_source() const { return dry_q_; }
	// (Stage 663) the glass's own conductance at a junction (W/K: 0 the foot, 1 the split): what a kelvin there drives
	// into the glass on each side of it, K A m (K A / L on a stretch shorter than its decay length), summed
	double admittance_w_k(int junction) const;
	// (WP3) the lowest and highest of what the glass touches and holds (K: its foot, its cells, what each stretch
	// exchanges with inside and out, each wider by the resolution); the heights it is held within them at; and one
	// where it is held there, nought where the cells' own sources keep within them
	// (WP1) its glass conducts along it on both sides of its split (else each side is its own: a foam cup's)
	bool joined() const;
	double low() const { return low_; }
	double high() const { return high_; }
	const std::vector<double> &reads() const { return reads_; }
	double bounded() const { return mix_; }

	struct Piece {
		double from = 0.0, length = 0.0, along = 0.0, exchange = 0.0, far = 0.0, heat = 0.0, m = 0.0;
		double src = 0.0; // (q / K where nothing is exchanged: a source with nowhere to go but along)
		double theta0 = 0.0, theta1 = 0.0, flux0 = 0.0;
		// (Stage 680) once solved, m L, and where that is one or more its two decaying waves' heights, from its foot and
		// from its top: found once, not at every height read
		double ml = 0.0, up_wave = 0.0, down_wave = 0.0;
	};

private:
	std::vector<Piece> steady_, pieces_;
	std::vector<double> ends_, reads_;
	double split_ = 0.0, wet_q_ = 0.0, dry_q_ = 0.0;
	double low_ = 0.0, high_ = 0.0, mix_ = 0.0, ramp_ = 0.0, up_[2] = { 0.0, 0.0 }, down_[2] = { 0.0, 0.0 };
	bool ramp_dry_ = true;
	double clamped(double x) const;
	template <typename Read>
	double quad(double from, double to, const Read &f, bool weighted_by_heat) const;
	template <typename Part>
	void each_part(double from, double to, const Part &part) const;
	void bound(double wet_k, double dry_k);
	double fitted(double s) const;
	double h_of(double x) const;
	double slope_of(double x) const;
	double share_up(double x) const;
	double share_down(double x) const;
	double held(double x) const;
};

// (Stage 591, GAME_SPEC §18 WP1) a wall's profile holds its cells: each cell's mean over its stretch, weighted by its
// glass's heat capacity, is its cell's temperature (to 1e-9 K); its temperature and its heat along the glass are each
// one at the split where its glass conducts along it there (to a micro-kelvin and a millionth of the heat there, each side read at it from two points a picometre apart); its brim passes
// none (1e-9 W). "" where it holds; else what fails. Read by its functions, so that a self-test may corrupt them
std::string check_WP1(const std::function<double(double)> &at, const std::function<double(double)> &heat, const std::function<double(double, double)> &mean, double split,
		double length, double wet_k, double dry_k, bool joined = true);
std::string check_WP1(const Profile &p, double wet_k, double dry_k);

// (Stage 591, GAME_SPEC §18 WP3, the maximum principle) a wall's profile lies between the lowest and the highest of
// what its glass touches and holds (its foot, its two cells, what each stretch exchanges with), to a micro-kelvin,
// read at 65 points over each cell's stretch and at each height it is read at (m: its knots'). "" where it holds;
// else what fails. Read by its function, so that a self-test may corrupt it
std::string check_WP3(const std::function<double(double)> &at, double split, double length, double low, double high, const std::vector<double> &knots = {});
std::string check_WP3(const Profile &p);

// (Stage 591, GAME_SPEC §18 WP2, by side) what a step's faces took and gave at a wall's knots, each on its side (a face
// whose gas is its vessel's own: inside; any other: outside); quanta, given back negative
struct SideRow {
	size_t knot = 0;
	bool outside = false;
	double quanta = 0.0;
};
// what lies inside and outside at each knot moved only by its own side's rows: each knot's change on each side is the
// sum of its side's rows there, to 1e-9 of what moved and lay there. "" where it holds; else what fails
std::string check_WP2_sides(const std::vector<SideRow> &rows, const std::vector<double> &in_before, const std::vector<double> &out_before,
		const std::vector<double> &in_after, const std::vector<double> &out_after);

} // namespace lab::walls
