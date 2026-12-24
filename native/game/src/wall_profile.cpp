// A vessel's wall as a profile (GAME_SPEC §6 "The wall", Stage 591)
#include "lab/wall_profile.hpp"

#include "chem/math.hpp"

#include <algorithm>
#include <cmath>
#include <functional>
#include <cstdio>
#include <utility>

namespace lab::walls {

namespace {

using chem::portable::exp;
using Piece = Profile::Piece;

// sinh(m x) / m and (cosh(m x) - 1) / m^2, each exact as m x goes to nought (x and x^2 / 2 at m 0)
double shm(double m, double x) {
	const double y = m * x;
	if (std::fabs(y) < 1e-4) {
		return x * (1.0 + y * y / 6.0);
	}
	return (exp(y) - exp(-y)) / 2.0 / m;
}
double chm(double m, double x) {
	const double y = m * x;
	if (std::fabs(y) < 1e-4) {
		return x * x / 2.0 * (1.0 + y * y / 12.0);
	}
	return ((exp(y) + exp(-y)) / 2.0 - 1.0) / (m * m);
}
// tanh(m L) / m (L at m 0) and 1 / cosh(m L), neither overflowing however long the stretch
double tanh_over_m(double m, double l) {
	const double y = m * l;
	if (y < 1e-4) {
		return l * (1.0 - y * y / 3.0);
	}
	return chem::portable::tanh(y) / m;
}
double sech(double y) {
	const double e = exp(-y);
	return 2.0 * e / (1.0 + e * e);
}
double along_of(const Piece &p) { return p.along > 0.0 ? p.along : 1e-300; }

// the pieces' ends from their foot at `foot_k` (K): from the brim down each junction's heat up the glass against its
// temperature, F = Y T + Z (the brim's F nought), then up from the foot
void solve(std::vector<Piece> &pieces, double foot_k) {
	const size_t n = pieces.size();
	std::vector<double> y(n + 1, 0.0), z(n + 1, 0.0); // at each piece's foot (i) and the brim (n)
	for (size_t i = n; i-- > 0;) {
		const Piece &p = pieces[i];
		if (!(p.along > 0.0)) {
			continue; // (glass that conducts nothing along it: its foot passes nothing, y and z nought)
		}
		const double top_y = y[i + 1], top_z = z[i + 1] + top_y * p.far; // (in theta = T - T_far)
		const double t = tanh_over_m(p.m, p.length), c = sech(p.m * p.length), k = along_of(p);
		const double under = 1.0 + top_y * t / k;
		y[i] = (top_y + p.exchange * t) / under;
		// (a source with nowhere to go but along: what it adds to the heat up the glass, and to the fall of T)
		const double q = p.src * k, l = p.length;
		z[i] = (top_z * c - q * l - top_y * p.src * l * l / 2.0) / under - y[i] * p.far;
	}
	double foot = foot_k;
	for (size_t i = 0; i < n; ++i) {
		Piece &p = pieces[i];
		if (!(p.along > 0.0)) {
			// (each height its own: what it exchanges sets it, the foot's temperature carried where it exchanges nothing)
			p.theta0 = p.theta1 = p.exchange > 0.0 ? 0.0 : foot - p.far;
			p.flux0 = 0.0;
			foot = p.far + p.theta1;
			continue;
		}
		p.theta0 = foot - p.far;
		p.flux0 = y[i] * foot + z[i];
		const double k = along_of(p);
		if (p.src != 0.0) {
			p.theta1 = p.theta0 - p.flux0 * p.length / k - p.src * p.length * p.length / 2.0;
		} else {
			const double top_y = y[i + 1], top_z = z[i + 1] + top_y * p.far;
			const double t = tanh_over_m(p.m, p.length), c = sech(p.m * p.length);
			p.theta1 = (p.theta0 * c - top_z * t / k) / (1.0 + top_y * t / k);
		}
		foot = p.far + p.theta1;
	}
	for (Piece &p : pieces) {
		p.ml = p.m * p.length;
		p.up_wave = p.down_wave = 0.0;
		if (p.along > 0.0 && p.ml >= 1.0) {
			const double e = exp(-p.ml), det = 1.0 - e * e;
			p.up_wave = (p.theta0 - p.theta1 * e) / det;
			p.down_wave = (p.theta1 - p.theta0 * e) / det;
		}
	}
}

const Piece &piece_at(const std::vector<Piece> &pieces, const std::vector<double> &ends, double s) {
	const auto it = std::upper_bound(ends.begin(), ends.end() - 1, s);
	const size_t i = it == ends.begin() ? 0 : std::min(static_cast<size_t>(it - ends.begin()) - 1, pieces.size() - 1);
	return pieces[i];
}

double value(const Piece &p, double x) {
	if (!(p.along > 0.0)) {
		return p.far + p.theta0;
	}
	x = std::clamp(x, 0.0, p.length);
	const double ml = p.ml;
	if (ml < 1.0) {
		return p.far + p.theta0 * (1.0 + p.m * p.m * chm(p.m, x)) - p.flux0 / along_of(p) * shm(p.m, x) - p.src * x * x / 2.0;
	}
	// as two decaying waves, one from either end: nothing grows past what a double holds
	const double a = p.up_wave, b = p.down_wave;
	return p.far + a * exp(-p.m * x) + b * exp(-p.m * (p.length - x));
}

// (Stage 653, WP3 in closed form) the lowest and highest of a piece's profile: its ends, and the one height between them
// where it may turn. A piece that exchanges is two decaying waves, a e^-mx + b e^-m(L-x): it turns once at most, where
// the two fall alike (e^2mx = (a/b) e^mL, a and b of one sign); a short one is theta0 cosh mx - F0/K sinh(mx)/m, turning
// where tanh mx = F0/(K theta0 m); one that exchanges nothing is a parabola by its source, or a line
void extremes(const Piece &p, double &lo, double &hi) {
	const auto take = [&](double x) {
		const double t = value(p, x);
		lo = std::min(lo, t);
		hi = std::max(hi, t);
	};
	take(0.0);
	take(p.length);
	if (!(p.along > 0.0) || !(p.length > 0.0)) {
		return;
	}
	const auto within = [&](double x) {
		if (x > 0.0 && x < p.length) {
			take(x);
		}
	};
	const double ml = p.ml;
	if (ml >= 1.0) {
		const double a = p.up_wave, b = p.down_wave;
		if (a != 0.0 && b != 0.0 && (a > 0.0) == (b > 0.0)) {
			within((chem::portable::log(a / b) + ml) / (2.0 * p.m));
		}
		return;
	}
	const double slope = p.flux0 / along_of(p); // (F0 / K)
	if (p.src != 0.0 && p.m == 0.0) {
		within(-slope / p.src);
	} else if (p.src == 0.0 && p.m > 0.0 && p.theta0 != 0.0) {
		const double r = slope / (p.theta0 * p.m);
		if (std::fabs(r) < 1.0) {
			within(0.5 * chem::portable::log((1.0 + r) / (1.0 - r)) / p.m);
		}
	} else if (p.src != 0.0) {
		for (int k = 1; k < 64; ++k) { // (a source and an exchange together: none is made so; read as WP3 was, should one be)
			take(p.length * k / 64.0);
		}
	}
}

double flux(const Piece &p, double x) {
	if (!(p.along > 0.0)) {
		return 0.0;
	}
	x = std::clamp(x, 0.0, p.length);
	const double ml = p.ml;
	if (ml < 1.0) {
		// F = -K theta', theta = theta0 cosh(m x) - F0/K sinh(m x)/m - src x^2 / 2
		return -p.along * p.theta0 * p.m * p.m * shm(p.m, x) + p.flux0 * (1.0 + p.m * p.m * chm(p.m, x)) + p.along * p.src * x;
	}
	const double a = p.up_wave, b = p.down_wave;
	return -p.along * p.m * (-a * exp(-p.m * x) + b * exp(-p.m * (p.length - x)));
}

double integral_of(const Piece &p, double x0, double x1) {
	if (!(p.along > 0.0)) {
		return (p.far + p.theta0) * (x1 - x0);
	}
	const double ml = p.ml;
	double theta = 0.0;
	if (ml < 1.0) {
		theta = p.theta0 * (shm(p.m, x1) - shm(p.m, x0)) - p.flux0 / along_of(p) * (chm(p.m, x1) - chm(p.m, x0)) - p.src * (x1 * x1 * x1 - x0 * x0 * x0) / 6.0;
	} else {
		const double a = p.up_wave, b = p.down_wave;
		theta = (a * (exp(-p.m * x0) - exp(-p.m * x1)) + b * (exp(-p.m * (p.length - x1)) - exp(-p.m * (p.length - x0)))) / p.m;
	}
	return theta + p.far * (x1 - x0);
}

// over a stretch, the integral of T, weighted by the glass's heat capacity or plain; and the capacity
double integral(const std::vector<Piece> &pieces, double from, double to, bool weighted) {
	double sum = 0.0;
	for (const Piece &p : pieces) {
		const double a = std::max(from, p.from), b = std::min(to, p.from + p.length);
		if (b > a) {
			sum += (weighted ? p.heat : 1.0) * integral_of(p, a - p.from, b - p.from);
		}
	}
	return sum;
}
double capacity(const std::vector<Piece> &pieces, double from, double to) {
	double sum = 0.0;
	for (const Piece &p : pieces) {
		const double a = std::max(from, p.from), b = std::min(to, p.from + p.length);
		sum += b > a ? p.heat * (b - a) : 0.0;
	}
	return sum;
}

// the pieces with a source of q_wet below the split and q_dry over it (W/m) and nothing else: their far the source
// over what they exchange, or, exchanging nothing, the source along
std::vector<Piece> sourced(std::vector<Piece> pieces, double split, double q_wet, double q_dry, bool keep_far) {
	for (Piece &p : pieces) {
		const double q = p.from < split ? q_wet : q_dry;
		const double far = keep_far ? p.far : 0.0;
		p.far = p.exchange > 0.0 ? far + q / p.exchange : far;
		p.src = p.exchange > 0.0 ? 0.0 : q / along_of(p);
	}
	return pieces;
}

} // namespace

Profile::Profile(std::vector<Segment> segments, double foot_k, double split, double wet_k, double dry_k, std::vector<double> reads, double resolution) {
	// the segments as pieces, cut at the split so that no piece lies in both cells; (WP3) the lowest and highest of what
	// the glass touches and holds: its foot, its cells, what each stretch exchanges with inside and out
	low_ = std::min({ foot_k, wet_k, dry_k });
	high_ = std::max({ foot_k, wet_k, dry_k });
	// (Stage 992) a split within a picometre of where a stretch ends is that end: the lengths' sum rounds, and a sliver
	// cut between the two stood in one cell with the other's surroundings, its glass passing 7e9 W/K at the junction
	double end = 0.0;
	for (const Segment &g : segments) {
		end += g.length > 0.0 ? g.length : 0.0;
		if (std::fabs(split - end) < 1e-12) {
			split = end;
			break;
		}
	}
	double s = 0.0;
	for (const Segment &g : segments) {
		if (!(g.length > 0.0)) {
			continue;
		}
		for (const auto &[h, t] : { std::pair{ g.inside, g.inside_k }, std::pair{ g.outside, g.outside_k } }) {
			if (h > 0.0) {
				low_ = std::min(low_, t);
				high_ = std::max(high_, t);
			}
		}
		const double exchange = g.inside + g.outside;
		const double far = exchange > 0.0 ? (g.inside * g.inside_k + g.outside * g.outside_k) / exchange : 0.0;
		const double m = g.along > 0.0 && exchange > 0.0 ? std::sqrt(exchange / g.along) : 0.0;
		double from = s, left = g.length;
		if (split > from && split < from + left) {
			steady_.push_back(Piece{ from, split - from, g.along, exchange, far, g.heat, m });
			left -= split - from;
			from = split;
		}
		steady_.push_back(Piece{ from, left, g.along, exchange, far, g.heat, m });
		s += g.length;
	}
	ends_.reserve(steady_.size() + 1);
	for (const Piece &p : steady_) {
		ends_.push_back(p.from);
	}
	ends_.push_back(s);
	split_ = std::clamp(split, 0.0, s);
	if (steady_.empty()) {
		return;
	}
	solve(steady_, foot_k);
	// each cell's response to a source of one watt a metre in it alone (its foot held, nothing else given), and the
	// two sources that bring the cells' means to theirs
	std::vector<Piece> wet_one = sourced(steady_, split_, 1.0, 0.0, false), dry_one = sourced(steady_, split_, 0.0, 1.0, false);
	solve(wet_one, 0.0);
	solve(dry_one, 0.0);
	const double c_wet = capacity(steady_, 0.0, split_), c_dry = capacity(steady_, split_, s);
	const auto mean = [&](const std::vector<Piece> &p, bool wet) {
		const double c = wet ? c_wet : c_dry;
		return c > 0.0 ? (wet ? walls::integral(p, 0.0, split_, true) : walls::integral(p, split_, s, true)) / c : 0.0;
	};
	const double want_wet = c_wet > 0.0 ? wet_k - mean(steady_, true) : 0.0, want_dry = c_dry > 0.0 ? dry_k - mean(steady_, false) : 0.0;
	const double a = mean(wet_one, true), b = mean(dry_one, true), c = mean(wet_one, false), d = mean(dry_one, false);
	if (c_wet > 0.0 && c_dry > 0.0) {
		const double det = a * d - b * c;
		if (std::fabs(det) > 1e-300) {
			wet_q_ = (want_wet * d - b * want_dry) / det;
			dry_q_ = (a * want_dry - c * want_wet) / det;
		}
	} else if (c_wet > 0.0 && std::fabs(a) > 1e-300) {
		wet_q_ = want_wet / a;
	} else if (c_dry > 0.0 && std::fabs(d) > 1e-300) {
		dry_q_ = want_dry / d;
	}
	pieces_ = sourced(steady_, split_, wet_q_, dry_q_, true);
	solve(pieces_, foot_k);
	// (to the resolution its temperatures are read at: a cell's mean read at a bound is anywhere within a half step of
	// it, and two cells read at the two bounds would otherwise want a step between them)
	low_ -= resolution;
	high_ += resolution;
	reads_ = std::move(reads);
	for (double &r : reads_) {
		r = std::clamp(r, 0.0, s);
	}
	bound(wet_k, dry_k);
}

// the parts Simpson's rule reads a stretch by, over each piece's stretch of it, cut where the shares' ramp starts and
// ends (the same parts wherever it is read, so that a cell's mean is what its shares were found by): part(the piece, from,
// to, how many, how wide)
template <typename Part>
void Profile::each_part(double from, double to, const Part &part) const {
	// (a ramp narrower than a part lay between two nodes, or on one: read by them, a ramp of a hundredth of a millimetre
	// took a third of a part's glass to the other cell's share, and a sealed beaker's shares, there to be found, were not)
	const double ramp_from = ramp_dry_ ? split_ : split_ - ramp_, cuts[2] = { ramp_from, ramp_from + ramp_ };
	for (size_t piece = 0; piece < steady_.size(); ++piece) {
		const Piece &p = steady_[piece];
		const double a = std::max(from, p.from), b = std::min(to, p.from + p.length);
		if (!(b > a)) {
			continue;
		}
		double at[4] = { a, 0.0, 0.0, 0.0 };
		int n = 1;
		for (const double c : cuts) {
			if (ramp_ > 0.0 && c > at[n - 1] && c < b) {
				at[n++] = c;
			}
		}
		at[n] = b;
		for (int k = 0; k < n; ++k) {
			const double u = at[k], v = at[k + 1];
			// (eight parts, or two to each decay length where the stretch is longer: its profile's turns all seen; Stage 653,
			// four in 591: two hold the burner-warmed flask's 14 cm piece as well)
			const int N = std::clamp(2 * static_cast<int>(std::ceil(p.m * (v - u))), 8, 128);
			part(piece, u, v, N, (v - u) / N);
		}
	}
}

// over a stretch, the integral of f, weighted by the glass's heat capacity or plain, by those parts
template <typename Read>
double Profile::quad(double from, double to, const Read &f, bool weighted_by_heat) const {
	double sum = 0.0;
	each_part(from, to, [&](size_t piece, double u, double v, int n, double h) {
		double part = f(u) + f(v);
		for (int i = 1; i < n; ++i) {
			part += (i % 2 == 1 ? 4.0 : 2.0) * f(u + h * i);
		}
		sum += (weighted_by_heat ? steady_[piece].heat : 1.0) * part * h / 3.0;
	});
	return sum;
}

// (Stage 591, WP3: the maximum principle) one source a cell is the shape of a wall warming or cooling evenly; a wall
// warmed fast from its foot is far from that, and the one source over its dry cell that brings the cell's mean down
// takes its brim below anything it touches (a crucible's rim at -58 C over a burner, its gas at 270 C, the room at
// 20: frost on a hot crucible). Where it would, the profile is the cells' own, clamped to the lowest and the highest
// of what the glass touches and holds, and what the clamp took from each cell's mean given back where there is room:
// at each height drawn toward the highest by a share a, or the lowest by b, of its room there (each share in [0, 1],
// so that every height stays between the two), one cell's share passing to the other's over a ramp in one of them (a
// smoothstep, flat at the split: the heat along the glass one there, the brim passing none). The ramp the whole of
// the dry wall, else the widest that keeps the shares within [0, 1] (halved to it); else in the wet wall. Its lowest
// and highest found exactly (Stage 653: each piece's ends and its one turn, where 591 read 65 heights over each cell and
// each knot): a profile within its bounds is the cells' own, bit for bit, and as it leaves them the clamp and its shares
// grow from nought
void Profile::bound(double wet_k, double dry_k) {
	const double s = length();
	double lowest = 0.0, highest = 0.0;
	fitted_range(lowest, highest);
	if (!(lowest < low_ || highest > high_) || !(high_ > low_)) {
		return;
	}
	mix_ = 1.0;
	up_[0] = up_[1] = down_[0] = down_[1] = 0.0;
	const bool has_wet = split_ > 0.0, has_dry = s > split_;
	const double bounds[2][2] = { { 0.0, split_ }, { split_, s } };
	double cap[2] = { 0.0, 0.0 };
	for (int c = 0; c < 2; ++c) {
		cap[c] = capacity(steady_, bounds[c][0], bounds[c][1]);
	}
	// with the ramp in the dry wall (or the wet), `width` wide: each cell's pull at a share of one, [cell][wet up, dry
	// up, wet down, dry down], and the shares that give back what the clamp took, if each is within [0, 1]
	// (Stage 680) a part's heights' clamped temperatures, kept for the parts the next ramp leaves as they are
	struct Part {
		size_t piece = 0, first = 0;
		double u = 0.0, v = 0.0;
	};
	std::vector<Part> parts_read;
	std::vector<double> temperatures;
	const auto read_at = [&](size_t piece, double u, double v, int n, double h) -> const double * {
		for (const Part &q : parts_read) {
			if (q.piece == piece && q.u == u && q.v == v) {
				return &temperatures[q.first];
			}
		}
		const size_t first = temperatures.size();
		parts_read.push_back({ piece, first, u, v });
		temperatures.push_back(clamped(u));
		for (int i = 1; i < n; ++i) {
			temperatures.push_back(clamped(u + h * i));
		}
		temperatures.push_back(clamped(v));
		return &temperatures[first];
	};
	const auto shares_at = [&](bool dry_side, double width) {
		ramp_dry_ = dry_side;
		ramp_ = has_wet && has_dry ? width : 0.0;
		// (what the clamp took, read by the same parts as the pulls: the ramp's own among them. Stage 680: each height read
		// once for the five, its clamped temperature once for every ramp tried, each sum the one quad makes, term for term)
		double want[2] = { 0.0, 0.0 }, pull[2][4] = {};
		for (int c = 0; c < 2; ++c) {
			if (!(cap[c] > 0.0)) {
				continue;
			}
			double sum[5] = {};
			each_part(bounds[c][0], bounds[c][1], [&](size_t piece, double u, double v, int n, double h) {
				const double *held_at = read_at(piece, u, v, n, h);
				double part[5];
				const auto five = [&](double x, double t, double (&out)[5]) {
					const double hx = h_of(x), wet = 1.0 - hx;
					out[0] = t;
					out[1] = wet * (high_ - t);
					out[2] = hx * (high_ - t);
					out[3] = wet * (low_ - t);
					out[4] = hx * (low_ - t);
				};
				double first[5], last[5], at[5];
				five(u, held_at[0], first);
				five(v, held_at[n], last);
				for (int q = 0; q < 5; ++q) {
					part[q] = first[q] + last[q];
				}
				for (int i = 1; i < n; ++i) {
					const double weight = i % 2 == 1 ? 4.0 : 2.0;
					five(u + h * i, held_at[i], at);
					for (int q = 0; q < 5; ++q) {
						part[q] += weight * at[q];
					}
				}
				for (int q = 0; q < 5; ++q) {
					sum[q] += steady_[piece].heat * part[q] * h / 3.0;
				}
			});
			want[c] = (c == 0 ? wet_k : dry_k) * cap[c] - sum[0];
			for (int j = 0; j < 4; ++j) {
				pull[c][j] = sum[1 + j];
			}
		}
		for (int way = 0; way < 4; ++way) {
			const bool wet_up = (way & 1) == 0, dry_up = (way & 2) == 0;
			const int jw = wet_up ? 0 : 2, jd = dry_up ? 1 : 3;
			double xw = 0.0, xd = 0.0;
			if (has_wet && has_dry) {
				const double det = pull[0][jw] * pull[1][jd] - pull[0][jd] * pull[1][jw];
				if (!(std::fabs(det) > 1e-300)) {
					continue;
				}
				xw = (want[0] * pull[1][jd] - pull[0][jd] * want[1]) / det;
				xd = (pull[0][jw] * want[1] - pull[1][jw] * want[0]) / det;
			} else if (has_wet && std::fabs(pull[0][jw]) > 1e-300) {
				xw = want[0] / pull[0][jw]; // (h nought throughout: the wet's shares alone)
			} else if (has_dry && std::fabs(pull[1][jd]) > 1e-300) {
				xd = want[1] / pull[1][jd];
			} else {
				continue;
			}
			constexpr double ROOM = 1e-9;
			if (xw >= -ROOM && xw <= 1.0 + ROOM && xd >= -ROOM && xd <= 1.0 + ROOM) {
				up_[0] = wet_up ? xw : 0.0;
				down_[0] = wet_up ? 0.0 : xw;
				up_[1] = dry_up ? xd : 0.0;
				down_[1] = dry_up ? 0.0 : xd;
				return true;
			}
		}
		return false;
	};
	bool found = false;
	for (int side = 0; side < 2 && !found; ++side) {
		const bool dry_side = side == 0;
		const double whole = dry_side ? s - split_ : split_;
		if (shares_at(dry_side, whole)) {
			found = true;
		} else if (has_wet && has_dry && shares_at(dry_side, whole / 4096.0)) {
			double lo = whole / 4096.0, hi = whole;
			for (int i = 0; i < 16 && hi - lo > 1e-4 * whole; ++i) {
				const double m = 0.5 * (lo + hi);
				(shares_at(dry_side, m) ? lo : hi) = m;
			}
			found = shares_at(dry_side, lo);
		}
		if (!(has_wet && has_dry)) {
			break;
		}
	}
	if (!found) {
		// (none within its bounds: the cells' own, and WP3 says so)
		mix_ = 0.0;
		ramp_ = 0.0;
		up_[0] = up_[1] = down_[0] = down_[1] = 0.0;
	}
}

// the ramp from the wet cell's shares (nought) to the dry cell's (one): a smoothstep over [split, split + ramp] in
// the dry wall, or [split - ramp, split] in the wet; with one cell, its own throughout
double Profile::h_of(double x) const {
	if (!(ramp_ > 0.0)) {
		return split_ > 0.0 && x <= split_ ? 0.0 : 1.0;
	}
	const double u = std::clamp((x - (ramp_dry_ ? split_ : split_ - ramp_)) / ramp_, 0.0, 1.0);
	return u * u * (3.0 - 2.0 * u);
}
double Profile::slope_of(double x) const {
	if (!(ramp_ > 0.0)) {
		return 0.0;
	}
	const double u = (x - (ramp_dry_ ? split_ : split_ - ramp_)) / ramp_;
	return u > 0.0 && u < 1.0 ? 6.0 * u * (1.0 - u) / ramp_ : 0.0;
}
double Profile::share_up(double x) const {
	const double h = h_of(x);
	return up_[0] * (1.0 - h) + up_[1] * h;
}
double Profile::share_down(double x) const {
	const double h = h_of(x);
	return down_[0] * (1.0 - h) + down_[1] * h;
}
// the cells' own profile within the bounds
double Profile::clamped(double x) const { return std::clamp(fitted(x), low_, high_); }
// the bounded profile at a height: the clamped one drawn toward a bound by its share of the room there
double Profile::held(double x) const {
	const double c = clamped(x), a = share_up(x), b = share_down(x);
	return c + a * (high_ - c) + b * (low_ - c);
}
// (WP1) its glass conducts along it on both sides of the split: else nothing passes there, and its two sides are each
// their own
bool Profile::joined() const {
	if (steady_.empty() || !(split_ > 0.0) || !(split_ < length())) {
		return true;
	}
	const Piece &under = piece_at(steady_, ends_, split_ - 1e-15), &over = piece_at(steady_, ends_, split_);
	return under.along > 0.0 && over.along > 0.0;
}

double Profile::fitted(double s) const {
	if (pieces_.empty()) {
		return 0.0;
	}
	const Piece &p = piece_at(pieces_, ends_, s);
	return value(p, s - p.from);
}

void Profile::fitted_range(double &lo, double &hi) const {
	lo = 1.0e300;
	hi = -1.0e300;
	for (const Piece &p : pieces_) {
		extremes(p, lo, hi);
	}
	if (pieces_.empty()) {
		lo = hi = 0.0;
	}
}

double Profile::at(double s) const { return mix_ > 0.0 ? held(s) : fitted(s); }

double Profile::steady(double s) const {
	if (steady_.empty()) {
		return 0.0;
	}
	const Piece &p = piece_at(steady_, ends_, s);
	return value(p, s - p.from);
}

double Profile::integral(double from, double to) const {
	return mix_ > 0.0 ? quad(from, to, [&](double x) { return held(x); }, false) : walls::integral(pieces_, from, to, false);
}

double Profile::mean(double from, double to) const {
	const double c = capacity(pieces_, from, to);
	if (!(c > 0.0)) {
		return at(from);
	}
	return (mix_ > 0.0 ? quad(from, to, [&](double x) { return held(x); }, true) : walls::integral(pieces_, from, to, true)) / c;
}

double Profile::steady_mean(double from, double to) const {
	const double c = capacity(steady_, from, to);
	return c > 0.0 ? walls::integral(steady_, from, to, true) / c : steady(from);
}

double Profile::heat(double s) const {
	if (pieces_.empty()) {
		return 0.0;
	}
	const Piece &p = piece_at(pieces_, ends_, s);
	const double u = flux(p, s - p.from);
	if (!(mix_ > 0.0)) {
		return u;
	}
	// (the held profile's: -K d/ds of c + a (high - c) + b (low - c), c the clamped one, flat where clamped)
	const double t = fitted(s), c = std::clamp(t, low_, high_), a = share_up(s), b = share_down(s), k = along_of(p);
	const double clamped_heat = t > low_ && t < high_ ? u : 0.0;
	const double da = (up_[1] - up_[0]) * slope_of(s), db = (down_[1] - down_[0]) * slope_of(s);
	return (1.0 - a - b) * clamped_heat - k * (da * (high_ - c) + db * (low_ - c));
}

double Profile::admittance_w_k(int junction) const {
	if (steady_.empty()) {
		return 0.0;
	}
	const auto of = [](const Piece &p) { return p.along > 0.0 && p.length > 0.0 ? p.along * std::max(p.m, 1.0 / p.length) : 0.0; };
	if (junction == 0) {
		return of(steady_.front());
	}
	double g = 0.0;
	for (size_t i = 0; i < steady_.size(); ++i) { // (the pieces that meet at the split: one ends there, the next begins)
		const Piece &p = steady_[i];
		if (std::fabs(p.from + p.length - split_) < 1e-12 || std::fabs(p.from - split_) < 1e-12) {
			g += of(p);
		}
	}
	return g;
}

double Profile::steady_heat(double s) const {
	if (steady_.empty()) {
		return 0.0;
	}
	const Piece &p = piece_at(steady_, ends_, s);
	return flux(p, s - p.from);
}

std::string check_WP1(const std::function<double(double)> &at, const std::function<double(double)> &heat, const std::function<double(double, double)> &mean, double split,
		double length, double wet_k, double dry_k, bool joined) {
	char out[200];
	if (split > 0.0 && std::fabs(mean(0.0, split) - wet_k) > 1e-9) {
		std::snprintf(out, sizeof out, "WP1: the wet wall's profile has a mean of %.9f K, its cell %.9f K", mean(0.0, split), wet_k);
		return out;
	}
	if (length > split && std::fabs(mean(split, length) - dry_k) > 1e-9) {
		std::snprintf(out, sizeof out, "WP1: the dry wall's profile has a mean of %.9f K, its cell %.9f K", mean(split, length), dry_k);
		return out;
	}
	// each side read at the split itself, straight from two points a picometre apart: a cell's own source may slope
	// its heat steeply (an empty crucible's millimetre of wet wall over a flame: some 1e4 W/m), a slope that is no step
	constexpr double EPS = 1e-12;
	const auto under_of = [&](const std::function<double(double)> &f) { return 2.0 * f(split - EPS) - f(split - 2.0 * EPS); };
	const auto over_of = [&](const std::function<double(double)> &f) { return 2.0 * f(split + EPS) - f(split + 2.0 * EPS); };
	if (joined && split > 2.0 * EPS && length - split > 2.0 * EPS) {
		const double below = under_of(at), above = over_of(at);
		if (std::fabs(below - above) > 1e-6) {
			std::snprintf(out, sizeof out, "WP1: the profile parts at the split, %.9f K under it and %.9f K over it", below, above);
			return out;
		}
		const double under = under_of(heat), over = over_of(heat);
		if (std::fabs(under - over) > 1e-6 * std::max(std::fabs(under), std::fabs(over)) + 1e-12) {
			std::snprintf(out, sizeof out, "WP1: the heat along the glass parts at the split, %.9g W under it and %.9g W over it", under, over);
			return out;
		}
	}
	if (length > 0.0 && std::fabs(heat(length)) > 1e-9) {
		std::snprintf(out, sizeof out, "WP1: the brim passes %.9g W along the glass", heat(length));
		return out;
	}
	return "";
}

std::string check_WP1(const Profile &p, double wet_k, double dry_k) {
	return check_WP1([&](double s) { return p.at(s); }, [&](double s) { return p.heat(s); }, [&](double a, double b) { return p.mean(a, b); }, p.split(), p.length(), wet_k, dry_k,
			p.joined());
}

std::string check_WP3(const std::function<double(double)> &at, double split, double length, double low, double high, const std::vector<double> &knots) {
	char out[200];
	const auto read = [&](double s) -> std::string {
		const double t = at(s);
		if (!(t >= low - 1e-6 && t <= high + 1e-6)) {
			std::snprintf(out, sizeof out, "WP3: the wall's profile is %.6f K at %.6f m, outside the %.6f to %.6f K of what it touches and holds", t, s, low, high);
			return out;
		}
		return "";
	};
	for (int k = 0; k <= 64; ++k) {
		for (const double s : { split * k / 64.0, split + (length - split) * k / 64.0 }) {
			if (std::string why = read(s); !why.empty()) {
				return why;
			}
		}
	}
	for (const double s : knots) {
		if (std::string why = read(std::clamp(s, 0.0, length)); !why.empty()) {
			return why;
		}
	}
	return "";
}

std::string check_WP3(const Profile &p) {
	return check_WP3([&](double s) { return p.at(s); }, p.split(), p.length(), p.low(), p.high(), p.reads());
}

std::string check_WP2_sides(const std::vector<SideRow> &rows, const std::vector<double> &in_before, const std::vector<double> &out_before,
		const std::vector<double> &in_after, const std::vector<double> &out_after) {
	const size_t n = in_before.size();
	if (out_before.size() != n || in_after.size() != n || out_after.size() != n) {
		return "WP2: a wall's two sides read at different knots";
	}
	std::vector<double> in(n, 0.0), out(n, 0.0), moved(n, 0.0);
	for (const SideRow &r : rows) {
		if (r.knot >= n) {
			return "WP2: a face took or gave at knot " + std::to_string(r.knot) + ", which the wall has not";
		}
		(r.outside ? out : in)[r.knot] += r.quanta;
		moved[r.knot] += std::fabs(r.quanta);
	}
	for (size_t j = 0; j < n; ++j) {
		const double tolerance = 1e-9 * std::max({ moved[j], std::fabs(in_before[j]) + std::fabs(out_before[j]), 1.0 });
		for (int side = 0; side < 2; ++side) {
			const double change = side == 0 ? in_after[j] - in_before[j] : out_after[j] - out_before[j], rowed = side == 0 ? in[j] : out[j];
			if (std::fabs(change - rowed) > tolerance) {
				char buffer[200];
				std::snprintf(buffer, sizeof buffer, "WP2: what lies %s at knot %zu moved %.6g quanta, its side's faces %.6g", side == 0 ? "inside" : "outside", j, change, rowed);
				return buffer;
			}
		}
	}
	return "";
}

} // namespace lab::walls
