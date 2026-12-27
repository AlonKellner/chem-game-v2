// A drop's splash where it lands (Stage 1186, GAME_SPEC §11 A splash, §18 SM1), as a person watches one drop on the drop
// plumes' bench, frame by frame at 1/120 s (the user, q1312 A: as the SM1 walk halves a frame): from the frame the liquid takes the drop, a crater of air where it met the
// surface (still water's level, or a stirred liquid's cone where the drop's upright crosses it), as deep as the measured
// law says for that drop, its fall and its liquid; once the crater has closed, a Worthington jet of the drop's liquid; then
// nothing. Drawn by the screen's own pass (no polygon laid over it), and seen there; the hand-overs from the tip through the
// air into the plume as smooth as Stage 1190's (its limits); a clear drop held instead to what it bends (q1312 b: TDD 1186
// §7's refraction checks). Every limit was set before a number was read.
#include "drop_bench.hpp"

#include "lab/drops.hpp"
#include "lab/optics_trace.hpp"

using namespace drop_bench;

namespace {

constexpr double G_CM = 980.665;

// (TDD 1186 §7, q1312 b) what a clear body bends: over the pixels its outline wholly covers, where each pixel's ray meets
// the first surface behind the body, by the exact tracer, against where it meets it with the body not there, in the
// screen's pixels. A body in front of the vessel (a drop, its jet): that surface the vessel's outside, where the line as
// it came to the vessel meets its round wall (its axis the vessel's, as wide as it is drawn); where the line meets no
// vessel, the room behind it (the wall or a face). A ray that meets another surface than it would is displaced, and has
// no distance to average. The crater, inside the vessel's liquid, is seen to the room behind (the exact tracer keeps no
// place within a body), so its backdrop is farther than the vessel's back wall: no less displaced. `turned`: those the
// crater turned back whole (total internal reflection)
struct Refraction {
	int px = 0, displaced = 0, turned = 0, measured = 0;
	double sum = 0.0;
	double share() const { return px > 0 ? static_cast<double>(displaced) / px : 0.0; }
	double mean() const { return measured > 0 ? sum / measured : 0.0; }
	// where a ray meets what is behind: on the vessel (0), the room's wall (1), a face (2 + its index), out of the room (-1)
	struct Behind {
		int on = -1;
		double x = 0.0, y = 0.0;
	};
	static Behind behind(const lab::OpticsScene &scene, const lab::OpticsRay &r, const std::string &vessel) {
		namespace L = lab::optics_layout;
		Behind out;
		const int v = vessel.empty() ? -1 : lab::optics_body(scene, vessel);
		for (int k = 0; k < r.bent && v >= 0; ++k) {
			if (r.body[k] != v) {
				continue;
			}
			const Box b = box(scene, vessel);
			const double *c = r.came[k], ax = b.x + 0.5 * b.w, radius = 0.5 * b.w, dz = c[2] - r.plane_z[k], dx = c[0] - ax;
			// (x - ax)^2 + (z - plane)^2 = radius^2 along the line: its nearer root
			const double qa = c[3] * c[3] + c[5] * c[5], qb = 2.0 * (dx * c[3] + dz * c[5]), qc = dx * dx + dz * dz - radius * radius, disc = qb * qb - 4.0 * qa * qc;
			if (qa > 0.0 && disc >= 0.0) {
				const double t = (-qb - std::sqrt(disc)) / (2.0 * qa);
				out.on = 0, out.x = c[0] + t * c[3], out.y = c[1] + t * c[4];
				return out;
			}
		}
		if (!r.lands) {
			return out;
		}
		out.on = r.x >= 0.5 * L::FACE_X ? 2 + static_cast<int>(std::floor((r.x - L::FACE_X + 0.5 * L::FACE_STRIDE) / L::FACE_STRIDE)) : 1;
		out.x = r.x, out.y = r.y;
		return out;
	}
	// one pixel's ray, with the body and without it
	struct Step {
		bool displaced = false, turned = false, measured = false;
		double moved = 0.0;
	};
	static Step step(const lab::OpticsScene &with, const lab::OpticsScene &without, int x, int y, const std::string &vessel = {}) {
		Step out;
		lab::optics_turned_whole(10, true);
		const lab::OpticsRay a = lab::optics_exact_ray(with, x + 0.5, y + 0.5, 550.0);
		out.turned = lab::optics_turned_whole(10, true) > 0;
		const lab::OpticsRay b = lab::optics_exact_ray(without, x + 0.5, y + 0.5, 550.0);
		const Behind ba = behind(with, a, vessel), bb = behind(without, b, vessel);
		if (ba.on != bb.on || ba.on < 0) {
			out.displaced = true;
			return out;
		}
		out.measured = true;
		out.moved = std::hypot(ba.x - bb.x, ba.y - bb.y);
		out.displaced = out.moved >= 1.0;
		return out;
	}
	void add(const Step &s) {
		++px;
		turned += s.turned ? 1 : 0;
		displaced += s.displaced ? 1 : 0;
		if (s.measured) {
			sum += s.moved, ++measured;
		}
	}
	void at(const lab::OpticsScene &with, const lab::OpticsScene &without, int x, int y, const std::string &vessel = {}) {
		add(step(with, without, x, y, vessel));
	}
};
constexpr float WHOLE = 0.71f; // (a pixel wholly inside an outline: its middle at least half its diagonal in)

// (TDD 1186 §7, the user, q1409 2026-12-25) the clear crater's total internal reflection at its source's own conditions: the
// crater as drawn (its half width, depth, place across and under the level), bare, in a water cylinder 50 cm in radius
// whose wall is of water's index, seen horizontally and straight at it by parallel rays, one through each pixel of its half
// disc under the level (those its outline wholly covers, at the bench's pixels a cm), each ray's turns at the crater
// counted by the truth's tracer. The cylinder's axis lies 49.5 cm behind the crater, so its front wall is 5 mm in front of
// it (that wall, nearly flat, bends a ray 1 mm off the middle by under a micrometre on the way) and the rays meet its far
// side at normal incidence.
struct Bare {
	int px = 0, turned = 0;
};
Bare bare_crater(double half, double depth, double x, double under, float px_per_cm) {
	namespace T = lab::trace;
	constexpr double RADIUS = 50.0, WALL = 0.2, AXIS_Z = 49.5, WATER = 1.333, LEVEL = 10.0; // (water's index at 550 nm)
	T::Shape shape = T::cylinder(RADIUS + WALL, WALL);
	for (T::Patch &p : shape.patches) { // (its axis moved back along z: (z - AXIS_Z)^2)
		p.l.z = -2.0 * AXIS_Z;
		p.c += AXIS_Z * AXIS_Z;
	}
	const std::array<double, T::MAX_MEDIA> index{ 1.0, WATER, WATER, 1.0 };
	T::Inside in;
	in.liquid = true;
	in.liquid_level = LEVEL;
	in.crater_half = half, in.crater_depth = depth, in.crater_x = x, in.crater_under = under;
	const double per = static_cast<double>(px_per_cm), h = half * per, d = depth * per, w = static_cast<double>(WHOLE);
	Bare out;
	for (int j = 0; j <= static_cast<int>(std::ceil(d)); ++j) {
		for (int i = -static_cast<int>(std::ceil(h)); i <= static_cast<int>(std::ceil(h)); ++i) {
			const double dx = i + 0.5, dy = j + 0.5, q = dx / std::max(h - w, 0.1), v = dy / std::max(d - w, 0.1);
			if (q * q + v * v > 1.0) {
				continue;
			}
			T::turned_whole(10, true);
			const T::Landing l = T::trace(shape, T::Vec3{ x + dx / per, LEVEL - under - dy / per, -10.0 }, T::Vec3{ 0.0, 0.0, 1.0 }, 200.0, index, &in);
			(void)l;
			++out.px;
			out.turned += T::turned_whole(10, true) > 0 ? 1 : 0;
		}
	}
	return out;
}

// what one frame of the splash is: the screen's note of it and the pass's scene (its crater in the vessel's lie), and how
// much of what is seen it changes
struct Frame {
	int since = 0; // frames since the liquid took the drop
	bool noted = false; // the screen notes a splash for it (Ui::splashes)
	lab::DropSplash s;
	double crater_half_cm = 0.0, crater_depth_cm = 0.0, crater_x_cm = 0.0, crater_under_cm = 0.0; // as the scene has it
	bool jet_body = false; // a jet's body in the scene
	// pixels inside the crater's outline, and of them those it displaces: whose ray, by the truth's tracer, lands a pixel or
	// more from where it would with no crater (the user, q1409 2026-12-25: a plain backdrop keeps a displaced pixel's colour)
	int crater_px = 0, crater_changed = 0;
	int jet_px = 0, jet_changed = 0; // pixels inside the jet's outline, and of them those it changes from the picture before
	Refraction crater_bent, jet_bent; // (a clear drop's: TDD 1186 §7)
	float column = 0.0f, surface_at = 0.0f, px_per_cm = 0.0f;
	double at_s = 0.0; // its time from the frame the liquid took the drop (s)
	Body liquid; // (a coloured drop's) its liquid under the surface where it met it: the ball, the lining, the plume, found by darkness as the hand-overs find it
	std::string bodies; // (told) every body found there: rows, width, darkness
};

// the most any channel of two colours differs
double apart(const Rgb &a, const Rgb &b) {
	return std::max({ std::fabs(a[0] - b[0]), std::fabs(a[1] - b[1]), std::fabs(a[2] - b[2]) });
}

constexpr double SEEN = 0.03; // (a change of 3 % of full scale in a channel: about 8 of 255, seen by a person close)


struct Watch {
	std::vector<Frame> frames;
	std::map<std::pair<int, int>, Rgb> before; // the pass's picture about the surface before the tap was opened
	int wide = 0, high = 0, low = 0;
	bool clear = false;
	lab::OpticsScene empty; // (a clear drop's: the scene before the tap was opened, no drop at the tip, in the air or over the surface)
	Refraction hung; // the drop at the tip, as it last hung
	std::vector<Refraction> falling; // each frame it is in the air
	float drop_r_px = 0.0f; // its radius as its tip makes it

	explicit Watch(Drip &d, bool is_clear) : clear(is_clear) {
		const lab::OpticsScene &s = d.p.ui->optics();
		if (clear) {
			empty = s;
		}
		const Surface sf = surface(s, d.beaker, static_cast<float>(d.column));
		wide = static_cast<int>(std::ceil(2.5f * d.drop_px)) + 2;
		high = static_cast<int>(std::ceil(sf.at - 4.0f * d.drop_px));
		low = static_cast<int>(std::ceil(sf.at + 3.0f * d.drop_px));
		for (int y = high; y <= low; ++y) {
			for (int x = d.column - wide; x <= d.column + wide; ++x) {
				before[{ x, y }] = shown(s, x, y);
			}
		}
	}

	// (a clear drop's) the drop at the tip: a ball of what hangs, its top at the tip
	void hanging(Drip &d) {
		const lab::OpticsScene &s = d.p.ui->optics();
		const float per_cm = surface(s, d.beaker, static_cast<float>(d.column)).px_per_cm;
		const float r = static_cast<float>(std::cbrt(0.75 * d.p.item(d.burette).hangs_ml / 3.14159265358979)) * per_cm;
		drop_r_px = static_cast<float>(std::cbrt(0.75 * d.p.item(d.burette).drop_ml / 3.14159265358979)) * per_cm;
		const float cx = static_cast<float>(d.column) + 0.5f, cy = d.tip + r;
		Refraction out;
		for (int y = static_cast<int>(std::floor(cy - r)); y <= static_cast<int>(std::ceil(cy + r)); ++y) {
			for (int x = static_cast<int>(std::floor(cx - r)); x <= static_cast<int>(std::ceil(cx + r)); ++x) {
				if (std::hypot(static_cast<float>(x) + 0.5f - cx, static_cast<float>(y) + 0.5f - cy) <= r - WHOLE) {
					out.at(s, empty, x, y, d.beaker);
				}
			}
		}
		hung = out;
	}
	// (a clear drop's) the drop in the air: the pixels its drawn body (as wide as it is, from its head to its tail) covers
	void aloft(Drip &d) {
		const lab::OpticsScene &s = d.p.ui->optics();
		for (const lab::FallingDrop &fd : d.p.ui->falling_drops()) {
			if (fd.id.rfind(d.burette + "~", 0) != 0) {
				continue;
			}
			// (its drawn outline: the body the pass draws it as, an ellipsoid upright in its rectangle on the screen, read from
			// the scene itself, not from the screen's note of it, which can be a frame apart from the scene's)
			const int body = lab::optics_body(s, fd.id);
			if (body < 0) {
				continue;
			}
			const float *rect = &s.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::RECT) * 4];
			const float cx = rect[0] + 0.5f * rect[2], cy = rect[1] + 0.5f * rect[3], across = 0.5f * rect[2], along = 0.5f * rect[3];
			Refraction out;
			for (int y = static_cast<int>(std::floor(cy - along)); y <= static_cast<int>(std::ceil(cy + along)); ++y) {
				for (int x = static_cast<int>(std::floor(cx - across)); x <= static_cast<int>(std::ceil(cx + across)); ++x) {
					const float q = (static_cast<float>(x) + 0.5f - cx) / std::max(across - WHOLE, 0.1f), v = (static_cast<float>(y) + 0.5f - cy) / std::max(along - WHOLE, 0.1f);
					if (q * q + v * v <= 1.0f) {
						out.at(s, empty, x, y, d.beaker);
					}
				}
			}
			MESSAGE("  aloft: head " << fd.y << " tail " << fd.tail_y << " r " << fd.r << "; its body " << rect[0] << " " << rect[1] << " " << rect[2] << " x " << rect[3] << ": " << out.displaced << " of " << out.px << " displaced (" << out.measured << " measured, mean " << out.mean() << " px)");
			falling.push_back(out);
		}
	}

	void read(Drip &d, int since) {
		Frame f;
		f.since = since;
		const lab::OpticsScene &s = d.p.ui->optics();
		const Surface sf = surface(s, d.beaker, static_cast<float>(d.column));
		f.column = static_cast<float>(d.column), f.surface_at = sf.at, f.px_per_cm = sf.px_per_cm;
		f.at_s = since * d.frame_s;
		if (!clear) {
			// (under the surface: the jet stands on it, a body of its own)
			const std::vector<Body> found = d.bodies(static_cast<int>(std::ceil(sf.at)) + 2, static_cast<int>(sf.at + 4.0f * d.drop_px));
			f.liquid = darkest(found);
			for (const Body &b : found) {
				f.bodies += std::to_string(static_cast<int>(b.top)) + ".." + std::to_string(static_cast<int>(b.bottom)) + " w " + std::to_string(static_cast<int>(b.width)) + " d " + std::to_string(b.darkness()).substr(0, 5) + "; ";
			}
		}
		for (const lab::DropSplash &n : d.p.ui->splashes()) {
			if (n.into == d.beaker && n.id.rfind(d.burette + "~", 0) == 0) {
				f.noted = true;
				f.s = n;
			}
		}
		if (f.noted) { // (the surface where the splash is, its own column: a stirred cone's slope is steep at its foot)
			f.surface_at = surface(s, d.beaker, f.s.x).at;
		}
		const Box b = box(s, d.beaker);
		const double *lie = &s.shapes_exact[static_cast<size_t>(b.body) * L::SHAPE_BLOCK * 4];
		f.crater_half_cm = lie[L::CRATER_LIE];
		f.crater_depth_cm = lie[L::CRATER_LIE + 1];
		f.crater_x_cm = lie[L::CRATER_LIE + 2];
		f.crater_under_cm = lie[L::CRATER_LIE + 3];
		f.jet_body = lab::optics_body(s, d.burette + "~jet") >= 0;
		if (f.noted && f.crater_half_cm > 0.0) {
			// the crater seen: each pixel inside its outline (a half ellipse under where the drop met the surface), its ray by
			// the truth's tracer against the same scene's with no crater
			lab::OpticsScene without = s;
			for (std::vector<double> *v : { &without.shapes_exact, &without.lies }) {
				if (v->size() >= static_cast<size_t>(b.body + 1) * L::SHAPE_BLOCK * 4) {
					std::fill_n(v->begin() + static_cast<std::ptrdiff_t>(static_cast<size_t>(b.body) * L::SHAPE_BLOCK * 4 + L::CRATER_LIE), 4, 0.0);
				}
			}
			if (without.shapes.size() >= static_cast<size_t>(b.body + 1) * L::SHAPE_BLOCK * 4) {
				std::fill_n(without.shapes.begin() + static_cast<std::ptrdiff_t>(static_cast<size_t>(b.body) * L::SHAPE_BLOCK * 4 + L::CRATER_LIE), 4, 0.0f);
			}
			const float half = static_cast<float>(f.crater_half_cm) * sf.px_per_cm, depth = static_cast<float>(f.crater_depth_cm) * sf.px_per_cm;
			for (int y = static_cast<int>(std::floor(f.s.y)); y <= static_cast<int>(std::ceil(f.s.y + depth)); ++y) {
				for (int x = static_cast<int>(std::floor(f.s.x - half)); x <= static_cast<int>(std::ceil(f.s.x + half)); ++x) {
					const float q = (static_cast<float>(x) + 0.5f - f.s.x) / half, v = (static_cast<float>(y) + 0.5f - f.s.y) / depth;
					if (v < 0.0f || q * q + v * v > 1.0f) {
						continue;
					}
					++f.crater_px;
					const Refraction::Step st = Refraction::step(s, without, x, y);
					f.crater_changed += st.displaced ? 1 : 0;
					const float qi = (static_cast<float>(x) + 0.5f - f.s.x) / std::max(half - WHOLE, 0.1f), vi = (static_cast<float>(y) + 0.5f - f.s.y) / std::max(depth - WHOLE, 0.1f);
					if (vi >= 0.0f && qi * qi + vi * vi <= 1.0f) { // (held of a clear drop's; told of every one's)
						f.crater_bent.add(st);
					}
				}
			}
		}
		if (f.noted && f.s.jet > 0.0f) {
			// the jet seen: each pixel inside its outline (an ellipse standing on where the drop met the surface) against the
			// picture before the tap was opened (nothing over the surface there but air and the glass behind)
			const float a = std::max(f.s.jet_half, 0.5f), c = 0.5f * f.s.jet, middle = f.s.y - c;
			for (int y = static_cast<int>(std::floor(middle - c)); y <= static_cast<int>(std::ceil(middle + c)); ++y) {
				for (int x = static_cast<int>(std::floor(f.s.x - a)); x <= static_cast<int>(std::ceil(f.s.x + a)); ++x) {
					const float q = (static_cast<float>(x) + 0.5f - f.s.x) / a, v = (static_cast<float>(y) + 0.5f - middle) / c;
					const auto then = before.find({ x, y });
					if (q * q + v * v > 1.0f || then == before.end() || static_cast<float>(y) + 0.5f > f.s.y - 1.0f) {
						continue;
					}
					++f.jet_px;
					f.jet_changed += apart(shown(s, x, y), then->second) > SEEN ? 1 : 0;
					const float qi = (static_cast<float>(x) + 0.5f - f.s.x) / std::max(a - WHOLE, 0.1f), vi = (static_cast<float>(y) + 0.5f - middle) / std::max(c - WHOLE, 0.1f);
					if (clear && qi * qi + vi * vi <= 1.0f) {
						f.jet_bent.at(s, empty, x, y, d.beaker);
					}
				}
			}
		}
		frames.push_back(f);
	}
};

// the measured law's greatest crater depth and jet height for this drop, fallen as far as the screen shows (cm)
struct Law {
	double depth = 0.0, jet = 0.0;
};
Law law_for(Drip &d) {
	const lab::OpticsScene &s = d.p.ui->optics();
	const Surface sf = surface(s, d.beaker, static_cast<float>(d.column));
	const double across = 2.0 * std::cbrt(0.75 * d.p.item(d.burette).drop_ml / 3.14159265358979);
	const double fall = std::max(static_cast<double>(sf.at - d.tip) / static_cast<double>(sf.px_per_cm) - across, 0.0);
	const double u = std::sqrt(2.0 * G_CM * fall);
	Law out;
	for (double age = 0.0; age < 1.0; age += 2.0e-4) {
		const lab::drops::Splash at = lab::drops::splash(across, u, d.p.item(d.burette).capillary_cm, age);
		out.depth = std::max(out.depth, at.depth);
		out.jet = std::max(out.jet, at.jet);
		if (at.over) {
			break;
		}
	}
	MESSAGE("  the law for this drop: " << across * 10.0 << " mm fallen " << fall << " cm at " << u / 100.0 << " m/s: crater " << out.depth * 10.0 << " mm deep, jet " << out.jet * 10.0 << " mm");
	return out;
}

void report(const Watch &w) {
	for (const Frame &f : w.frames) {
		MESSAGE("  frame " << f.since << ": noted " << f.noted << " age " << f.s.age_s * 1000.0 << " ms at (" << f.s.x << ", " << f.s.y << ") (column " << f.column << ", surface " << f.surface_at << "); crater " << f.s.depth << " px deep " << 2.0f * f.s.half
				    << " wide (scene " << f.crater_depth_cm * 10.0 << " x " << 2.0 * f.crater_half_cm * 10.0 << " mm), changed " << f.crater_changed << " of " << f.crater_px << " (bent " << f.crater_bent.displaced << " of " << f.crater_bent.px << ", turned back " << f.crater_bent.turned << "); jet " << f.s.jet << " px (body " << f.jet_body << "), changed " << f.jet_changed << " of " << f.jet_px);
	}
}

// what every splash holds to (limits set before any number was read)
// SM1 over a trace of the drop's liquid under the surface, frame by frame (the hand-overs' limits, drop_bench::held): each
// step in colour under 0.1, and in width no more than a quarter of it or 2 px. (The user, q1557: a frame where no pixel of
// it is dark enough to have a width is held by its colour step alone, from or to the plain picture; but it may not
// flicker: once seen and then lost, it is not found again in the trace)
struct Smooth {
	int stepped = 0, flickers = 0;
	std::vector<std::string> told;
};
Smooth smooth_steps(const std::vector<Body> &trace) {
	Smooth out;
	bool seen = false, lost = false;
	for (size_t k = 1; k < trace.size(); ++k) {
		const Body &a = trace[k - 1], &b = trace[k];
		const double colour = colour_step(a, b);
		const float wider = a.any && b.any ? std::fabs(b.width - a.width) : 0.0f, most = std::max(2.0f, 0.25f * a.width);
		const bool step = !(colour < 0.1 && wider <= most);
		seen = seen || a.any;
		const bool flicker = lost && b.any; // (found again, after it was seen and lost)
		lost = lost || (seen && !b.any);
		out.stepped += step ? 1 : 0;
		out.flickers += flicker ? 1 : 0;
		out.told.push_back("step colour " + std::to_string(colour) + " width " + std::to_string(wider) + (step ? "  <- a step" : "") + (flicker ? "  <- found again" : ""));
	}
	return out;
}

void held(const Watch &w, const Law &law, bool clear) {
	REQUIRE(w.frames.size() > 12);
	const Frame &first = w.frames.front();
	// from the frame the liquid takes the drop: its crater, in the pass's scene, where the drop met the surface
	CHECK(first.noted);
	CHECK(first.crater_half_cm > 0.0);
	CHECK(first.crater_depth_cm > 0.0);
	CHECK(first.s.age_s <= 1.0 / 60.0 + 1.0e-9);
	CHECK(std::fabs(first.s.x - (first.column + 0.5f)) <= 1.0f);
	CHECK(std::fabs(first.s.y - first.surface_at) <= 1.0f);
	// as deep as the measured law says for this drop and fall (its frames sample it: within a fifth, or a pixel)
	double deepest = 0.0, jet = 0.0;
	int deepest_at = -1, jet_at = -1, last_noted = -1;
	for (const Frame &f : w.frames) {
		if (f.noted) {
			last_noted = f.since;
			if (f.crater_depth_cm > deepest) {
				deepest = f.crater_depth_cm, deepest_at = f.since;
			}
			if (f.s.jet > jet) {
				jet = f.s.jet, jet_at = f.since;
			}
			// the screen's note is the scene's crater
			CHECK(std::fabs(f.s.depth - static_cast<float>(f.crater_depth_cm) * f.px_per_cm) <= 0.5f);
			CHECK(f.jet_body == (f.s.jet > 0.0f));
		} else {
			CHECK(!(f.crater_half_cm > 0.0)); // (nothing left of it in the scene)
			CHECK(!f.jet_body);
		}
	}
	const double px = 1.0 / static_cast<double>(first.px_per_cm);
	CHECK(deepest >= std::min(0.8 * law.depth, law.depth - px));
	CHECK(deepest <= std::max(1.2 * law.depth, law.depth + px));
	// SM1: it opens and closes once (no frame where the crater is gone between two where it is); its jet only once it
	// has closed, up and down once; and at its last frame drawn nothing much is left (no more than a fifth of its most,
	// or a pixel), and nothing after
	bool gone = false;
	for (const Frame &f : w.frames) {
		if (gone) {
			CHECK(!(f.crater_depth_cm > 0.0));
		}
		gone = gone || (f.since > deepest_at && !(f.crater_depth_cm > 0.0));
		if (f.noted && f.s.jet > 0.0f) {
			CHECK(!(f.crater_depth_cm > 0.0));
		}
	}
	REQUIRE(last_noted >= 0);
	const Frame &end = w.frames[static_cast<size_t>(last_noted)];
	CHECK(end.s.depth <= std::max(1.0f, 0.2f * static_cast<float>(deepest) * end.px_per_cm));
	CHECK(end.s.jet <= std::max(1.0f, 0.2f * static_cast<float>(jet)));
	CHECK(last_noted < static_cast<int>(w.frames.size()) - 1);
	if (law.jet * static_cast<double>(first.px_per_cm) >= 2.0) { // (a jet of two pixels or more: drawn, and as high as the law's)
		CHECK(jet_at > 0);
		CHECK(static_cast<double>(jet) >= std::min(0.6 * law.jet, law.jet - px) * static_cast<double>(first.px_per_cm));
		CHECK(static_cast<double>(jet) <= std::max(1.2 * law.jet, law.jet + px) * static_cast<double>(first.px_per_cm));
	}
	// seen: at its deepest the crater displaces over a third of the pixels inside it (by its rays: the user, q1409
	// 2026-12-25); the jet, where it stands, changes half of its (a clear drop's jet bends what is behind it, which changes
	// less where little is behind: a third)
	REQUIRE(deepest_at >= 0);
	const Frame &deep = w.frames[static_cast<size_t>(deepest_at)];
	CHECK(deep.crater_px > 4);
	if (!clear) {
		// SM1 (the user: colour, shape and size never change at once; Torch, from the strips at 1/120 s): from the landing till
		// its splash is gone and its plume spreads (150 ms), frame by frame, the drop's liquid under the surface (its ball,
		// its lining, its plume) steps in colour and in width no more than the hand-overs' limits (drop_bench::held: 0.1;
		// a quarter of its width, or 2 px)
		std::vector<Body> trace;
		for (size_t k = 0; k < w.frames.size() && w.frames[k].at_s <= 0.150 + 1.0e-9; ++k) {
			trace.push_back(w.frames[k].liquid);
		}
		const Smooth sm = smooth_steps(trace);
		for (size_t k = 1; k < trace.size(); ++k) {
			const Body &b = trace[k];
			MESSAGE("  liquid at " << w.frames[k].at_s * 1000.0 << " ms: rows " << b.top << ".." << b.bottom << " width " << b.width << " dark " << b.darkness() << " (" << b.through[0] << " " << b.through[1] << " " << b.through[2] << "); " << sm.told[k - 1] << "; all: " << w.frames[k].bodies);
		}
		CHECK(trace.size() > 10);
		CHECK(sm.stepped == 0);
		CHECK(sm.flickers == 0);
		CHECK(deep.crater_changed * 3 >= deep.crater_px);
		if (jet_at >= 0 && w.frames[static_cast<size_t>(jet_at)].jet_px > 4) {
			const Frame &up = w.frames[static_cast<size_t>(jet_at)];
			CHECK(up.jet_changed * 2 >= up.jet_px);
		}
		return;
	}
	// (q1312 b) a clear drop, by what it bends (TDD 1186 §7, its limits set before reading): the crater at its deepest, three
	// quarters of the half disc under the surface displaced by a pixel or turned back, a quarter turned back
	MESSAGE("  clear: the drop hanging " << w.hung.displaced << " of " << w.hung.px << " displaced, mean " << w.hung.mean() << " px (radius " << w.drop_r_px << " px); the crater " << deep.crater_bent.displaced << " of " << deep.crater_bent.px << " displaced, " << deep.crater_bent.turned << " turned back");
	CHECK(w.hung.px > 4);
	CHECK(w.hung.share() >= 0.75);
	CHECK(w.hung.mean() >= 0.5 * static_cast<double>(w.drop_r_px));
	int aloft_read = 0;
	for (const Refraction &r : w.falling) {
		if (r.px >= 4) {
			++aloft_read;
			MESSAGE("  clear: the drop aloft " << r.displaced << " of " << r.px << " displaced, mean " << r.mean() << " px");
			CHECK(r.share() >= 0.5);
			CHECK(r.mean() >= 1.0);
		}
	}
	CHECK(aloft_read > 0);
	CHECK(deep.crater_bent.px > 4);
	CHECK(deep.crater_bent.share() >= 0.75);
	// a quarter turned back, held at its source's own conditions (the user, q1409 2026-12-25): the drawn crater bare in a
	// wide water cylinder, seen straight on; through the beaker's front wall, which bends the rays first, it is told
	const Bare bare = bare_crater(deep.crater_half_cm, deep.crater_depth_cm, deep.crater_x_cm, deep.crater_under_cm, deep.px_per_cm);
	MESSAGE("  clear: the crater bare, seen straight on: " << bare.turned << " of " << bare.px << " turned back; through the beaker's wall: " << deep.crater_bent.turned << " of " << deep.crater_bent.px << " (told, not held)");
	CHECK(bare.px > 4);
	CHECK(bare.turned * 4 >= bare.px);
	// the jet at its highest, where it is three pixels wide or more: half of it displaced, by a pixel on the mean
	if (jet_at >= 0 && 2.0f * w.frames[static_cast<size_t>(jet_at)].s.jet_half >= 3.0f) {
		const Frame &up = w.frames[static_cast<size_t>(jet_at)];
		MESSAGE("  clear: the jet " << up.jet_bent.displaced << " of " << up.jet_bent.px << " displaced, mean " << up.jet_bent.mean() << " px");
		CHECK(up.jet_bent.px > 0);
		CHECK(up.jet_bent.share() >= 0.5);
		CHECK(up.jet_bent.mean() >= 1.0);
	}
}

void watch(const char *from, const char *into, bool stirred, bool clear, const char *shots, const char *what) {
	Drip d(from, into, stirred, true); // (its floor on the screen: the drop's liquid is read as it sinks, down to it)
	d.frame_s = 1.0 / 120.0; // (the user, q1312 A: frames of 1/120 s, as the SM1 walk halves them)
	{ // (its plume read as it sinks, down to the vessel's floor: over a stirred cone's foot the hand-overs' rows end some 7 mm under it)
		const Box b = box(d.p.ui->optics(), d.beaker);
		d.reach(static_cast<int>(b.y + b.h) - 2);
	}
	Watch w(d, clear);
	Law law;
	bool lawful = false;
	const auto on_aloft = [&](Drip &at) {
		if (clear) {
			w.aloft(at);
		}
	};
	const auto on_hanging = [&](Drip &at) {
		if (clear) {
			w.hanging(at);
		}
	};
	const Handovers h = follow(d, shots, 24, false, on_aloft, [&](Drip &at, int since) {
		if (!lawful) { // (the drop's size as its tip makes it, read while it is open: a shut burette tells none)
			law = law_for(at);
			lawful = true;
		}
		w.read(at, since);
	}, on_hanging);
	REQUIRE(law.depth > 0.0);
	report(h, what);
	report(w);
	held(w, law, clear);
	// the hand-overs from the tip through the air into the plume, as smooth as Stage 1190's (a coloured drop's, found by its
	// darkness; a clear one is held to what it bends, above)
	if (!clear) {
		drop_bench::held(h);
	}
	if (stirred) {
		CHECK(h.surface_at - h.level > 3.0f); // (a cone it met)
	}
}

} // namespace

TEST_CASE("drop splash, person-paced: a copper sulfate drop into still water opens a crater where it meets the surface from the frame it lands, as deep as the measured law, then a jet, then nothing (Stage 1186)") {
	watch("burette_cu_weak", "still", false, false, "splash_still", "0.2 M copper sulfate into still water");
}

TEST_CASE("drop splash, person-paced: over stirred water the crater opens where the drop meets the stir's cone (Stage 1186)") {
	watch("burette_cu_strong", "stirred", true, false, "splash_stirred", "1 M copper sulfate into stirred water");
}

TEST_CASE("drop splash, person-paced: a clear drop, ethanol into water, opens a crater seen by what it bends (Stage 1186)") {
	watch("burette_ethanol", "for_ethanol", false, true, "splash_clear", "ethanol into water");
}

TEST_CASE("drop splash, SM1 self-test: the liquid under the surface flickering between a width and none fails, fading once to none passes (Stage 1186)") {
	// (the user, q1557: a faded frame is held by its colour alone, a flicker still fails) a faint body, darkness 0.09, its
	// colour steps to and from the plain picture each under 0.1
	Body faint;
	faint.any = true;
	faint.width = 9.0f;
	faint.through = { 0.91, 0.98, 0.99 };
	const Body none{};
	std::vector<Body> fades, flickers;
	for (int k = 0; k < 12; ++k) {
		Body b = faint;
		b.through[0] = 0.91 + 0.002 * k; // (a little fainter each frame)
		fades.push_back(k < 8 ? b : none);
		flickers.push_back(k % 2 == 0 ? b : none); // (the corrupted trace: seen, lost, seen again, frame by frame)
	}
	const Smooth clean = smooth_steps(fades), corrupt = smooth_steps(flickers);
	CHECK(clean.stepped == 0);
	CHECK(clean.flickers == 0);
	CHECK(corrupt.stepped == 0); // (each of its steps alone within the limits: the colour rule alone lets it through)
	CHECK(corrupt.flickers > 0);
}
