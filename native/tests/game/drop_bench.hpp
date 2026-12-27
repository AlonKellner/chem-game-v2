// The drop plumes' bench as a person watches one drop (Stage 1190, moved here by Stage 1186): a burette over its beaker,
// each frame's bodies down the burette's column, the hand-overs from the tip through the air into the plume, and strips of
// what is seen. Shared by the drop's tests (test_drop_body.cpp, test_drop_splash.cpp).
#pragma once

#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include "pupil.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace drop_bench {

namespace L = lab::optics_layout;
using Rgb = std::array<double, 3>;

// (DROP_TRACE=1: where a run has got to and how long it took, as it goes)
inline void trace(const char *what) {
	static const auto began = std::chrono::steady_clock::now();
	if (std::getenv("DROP_TRACE") != nullptr) {
		std::fprintf(stderr, "drop body: %.1f s: %s\n", std::chrono::duration<double>(std::chrono::steady_clock::now() - began).count(), what);
		std::fflush(stderr);
	}
}

inline void open(pupil::Pupil &p) {
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(pupil::read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
	REQUIRE_MESSAGE(p.ui->choose("drop_plumes", why), why);
}

struct Box {
	float x = 0, y = 0, w = 0, h = 0;
	int body = -1;
};
inline Box box(const lab::OpticsScene &scene, const std::string &id) {
	Box out;
	out.body = lab::optics_body(scene, id);
	REQUIRE(out.body >= 0);
	const float *r = &scene.table[static_cast<size_t>(L::HEADER_VECS + out.body * L::BODY_VECS + L::RECT) * 4];
	out.x = r[0], out.y = r[1], out.w = r[2], out.h = r[3];
	return out;
}

// the row of a vessel's surface at a column of the screen: its level, less its vortex's cone where the column crosses it
struct Surface {
	float level = 0.0f, at = 0.0f, px_per_cm = 0.0f;
	double vortex_cm = 0.0;
};
inline Surface surface(const lab::OpticsScene &scene, const std::string &id, float column) {
	const Box b = box(scene, id);
	const double *lie = &scene.shapes_exact[static_cast<size_t>(b.body) * L::SHAPE_BLOCK * 4];
	const double cm_per_px = static_cast<double>(scene.table[static_cast<size_t>(L::HEADER_VECS + b.body * L::BODY_VECS + L::FORM) * 4 + 1]);
	Surface s;
	s.px_per_cm = static_cast<float>(1.0 / cm_per_px);
	s.level = b.y + b.h - static_cast<float>(lie[15] / cm_per_px);
	const double dx = std::fabs((column - (b.x + 0.5f * b.w)) * cm_per_px - lie[20]);
	const double dip = lie[16] > 0.0 && lie[17] > 0.0 ? lie[16] * std::max(1.0 - dx / lie[17], 0.0) : 0.0;
	s.vortex_cm = lie[16];
	s.at = b.y + b.h - static_cast<float>((lie[15] - dip) / cm_per_px);
	return s;
}

// what the draw list lays over the pass: its polygons over the room (a capsule's 18 points), each its colour and points
struct Laid {
	uint32_t rgba = 0;
	std::vector<float> xy;
	float left = 1e9f, right = -1e9f, top = 1e9f, bottom = -1e9f;
};
inline std::vector<Laid> laid_over(const lab::DrawList &list, float left, float right, float top, float bottom) {
	std::vector<Laid> out;
	for (size_t k = static_cast<size_t>(std::max(list.above, 0)); k < list.commands.size(); ++k) {
		const lab::DrawCommand &c = list.commands[k];
		if (c.type != lab::DrawCommand::Polygon || c.count != 18) {
			continue;
		}
		Laid m;
		m.rgba = c.color;
		for (int p = 0; p < c.count; ++p) {
			const float x = list.points[static_cast<size_t>(c.first + p) * 2], y = list.points[static_cast<size_t>(c.first + p) * 2 + 1];
			m.xy.push_back(x), m.xy.push_back(y);
			m.left = std::min(m.left, x), m.right = std::max(m.right, x), m.top = std::min(m.top, y), m.bottom = std::max(m.bottom, y);
		}
		if (m.right > left && m.left < right && m.bottom > top && m.top < bottom) {
			out.push_back(std::move(m));
		}
	}
	return out;
}
inline bool inside(const std::vector<float> &xy, float x, float y) {
	bool in = false;
	for (size_t i = 0, j = xy.size() - 2; i < xy.size(); j = i, i += 2) {
		if ((xy[i + 1] > y) != (xy[j + 1] > y) && x < (xy[j] - xy[i]) * (y - xy[i + 1]) / (xy[j + 1] - xy[i + 1]) + xy[i]) {
			in = !in;
		}
	}
	return in;
}
// a pixel as the screen's own pass shows it (sRGB): what a person sees (the truth's exact tracer, one ray a band at the
// pixel's middle, aliases the image a drop's lens makes of what is behind it into specks: TDD 1190 §1)
inline Rgb shown(const lab::OpticsScene &scene, int x, int y) {
	double rgba[4];
	lab::optics_pixel(scene, x, y, rgba);
	return { rgba[0], rgba[1], rgba[2] };
}
// a pixel as the screen shows it (sRGB): the truth's, what is laid over it over that
inline Rgb seen(const lab::OpticsScene &scene, const std::vector<Laid> &laid, int x, int y) {
	double lin[3];
	lab::optics_area_truth(scene, x, y, 1, lin);
	Rgb c{};
	for (int k = 0; k < 3; ++k) {
		const double v = std::clamp(lin[k], 0.0, 1.0);
		c[static_cast<size_t>(k)] = v <= 0.0031308 ? 12.92 * v : 1.055 * std::pow(v, 1.0 / 2.4) - 0.055;
	}
	for (const Laid &m : laid) {
		if (inside(m.xy, static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f)) {
			const double a = (m.rgba & 0xff) / 255.0;
			for (int k = 0; k < 3; ++k) {
				c[static_cast<size_t>(k)] = c[static_cast<size_t>(k)] * (1.0 - a) + a * ((m.rgba >> (24 - 8 * k)) & 0xff) / 255.0;
			}
		}
	}
	return c;
}

// one body in a column: a run of rows darker than the picture before the tap was opened (by DARK in its darkest channel),
// what it lets through (each channel's share of that pixel before: the median over its rows, each row the median of the
// column and the two beside it, so that a lone pixel of the truth's, a caustic's speck at a lens's edge, is not taken
// for its colour), its rows, its middle (by darkening) and its width across at its middle row
constexpr double DARK = 0.08;
struct Body {
	bool any = false;
	float top = 0, bottom = 0, middle = 0, width = 0;
	int darkest = 0;
	Rgb through{ 1.0, 1.0, 1.0 };
	double darkness() const { return 1.0 - std::min({ through[0], through[1], through[2] }); }
	float tall() const { return any ? bottom - top + 1.0f : 0.0f; }
};

// the burette over its beaker, the picture before its tap is opened, and each frame's bodies in the burette's column
struct Drip {
	pupil::Pupil p;
	std::string burette, beaker;
	int column = 0, left = 0, right = 0, first_row = 0, last_row = 0;
	std::vector<std::array<Rgb, 3>> before; // down the column and either side of it, [row - first_row]
	float tip = 0.0f, drop_px = 0.0f, level = 0.0f;
	std::vector<Laid> laid;

	// (Stage 1186) `floor_seen`: its beaker's floor on the screen too (the splash's plume is read as it sinks, down to it)
	Drip(const std::string &from, const std::string &into, bool settle, bool floor_seen = false) : burette(from), beaker(into) {
		open(p);
		run(1);
		// (closer, as a person looks at one drop: four times, about the beaker's top two fifths, so that the tip, a stirred
		// cone's foot and the plume under it are all on the screen; about its mouth, a deep cone's foot was off it)
		// (Stage 1186: before the burette is pressed, whose details then open over the bench's right: a zoom about a point
		// under them is refused, and the ethanol's beaker, the bench's rightmost but one, stood there unzoomed)
		{
			const lab::OpticsScene &s = p.ui->optics();
			const Box b = box(s, beaker);
			const char *zoom = std::getenv("DROP_ZOOM"); // (a look at another zoom: DROP_ZOOM=1)
			const float factor = zoom != nullptr ? static_cast<float>(std::atof(zoom)) : 4.0f;
			// (Stage 1186: the point under the zoom stays where it is, and what is below it goes four times as far down: about the
			// top two fifths, the beaker's floor fell some 20 px under the screen's last row, and a drop's liquid sinking to it
			// went off the screen. Its floor seen: about a point low enough that its foot is on the screen, 4 px over its last row)
			const float about = b.y + 0.4f * b.h, foot = b.y + b.h, last = 1080.0f - 4.0f; // (the screen: 1920 x 1080, lab/ui.hpp)
			p.ui->zoom(b.x + 0.5f * b.w, floor_seen && factor > 1.0f ? std::max(about, (factor * foot - last) / (factor - 1.0f)) : about, factor);
		}
		p.click("item:" + burette);
		run(29);
		trace("opened");
		run(settle ? 60 * 9 : 30); // (a stirred vortex has come to its size: TDD 716 §5.3's some 7 s)
		trace("settled");
		const lab::OpticsScene &s = p.ui->optics();
		const Box t = box(s, burette), b = box(s, beaker);
		tip = t.y + t.h;
		column = static_cast<int>(t.x + 0.5f * t.w);
		const Surface sf = surface(s, beaker, static_cast<float>(column));
		drop_px = 0.46f * sf.px_per_cm; // (a burette's drop, 4.6 mm)
		level = sf.level;
		const int half = static_cast<int>(std::ceil(drop_px)) + 3;
		left = column - half, right = column + half;
		first_row = static_cast<int>(tip) - 4;
		last_row = static_cast<int>(std::min(b.y + b.h - 2.0f, sf.at + std::min(0.35f * (b.y + b.h - sf.at), 2.5f * sf.px_per_cm)));
		laid = laid_over(p.ui->draw(), static_cast<float>(left), static_cast<float>(right), static_cast<float>(first_row), static_cast<float>(last_row));
		for (int y = first_row; y <= last_row; ++y) {
			before.push_back({ seen(s, laid, column - 1, y), seen(s, laid, column, y), seen(s, laid, column + 1, y) });
		}
		trace("the picture before");
	}
	// (Stage 1186) the rows read on down to `to` (a plume that sinks out of the rows the hand-overs read), the picture before
	// the tap was opened there too: asked before it is opened
	void reach(int to) {
		const lab::OpticsScene &s = p.ui->optics();
		laid = laid_over(p.ui->draw(), static_cast<float>(left), static_cast<float>(right), static_cast<float>(first_row), static_cast<float>(to));
		for (int y = last_row + 1; y <= to; ++y) {
			before.push_back({ seen(s, laid, column - 1, y), seen(s, laid, column, y), seen(s, laid, column + 1, y) });
		}
		last_row = std::max(last_row, to);
	}
	// (Stage 1186; the user, q1312 A: a drop's landing watched at frames of 1/120 s or less, as the SM1 walk halves them)
	double frame_s = 1.0 / 60.0;
	void run(int n) {
		for (int k = 0; k < n; ++k) {
			p.ui->frame(frame_s);
			p.ui->optics();
		}
	}
	static Rgb share(const Rgb &now, const Rgb &then) {
		Rgb t{};
		for (size_t k = 0; k < 3; ++k) {
			t[k] = then[k] > 0.02 ? std::clamp(now[k] / then[k], 0.0, 2.0) : 1.0;
		}
		return t;
	}
	// what the column lets through at a row of what was there before the tap was opened: of its pixel and the two beside
	// it, each channel's median
	Rgb through(const lab::OpticsScene &s, int y) const {
		std::array<Rgb, 3> t;
		for (int k = 0; k < 3; ++k) {
			t[static_cast<size_t>(k)] = share(seen(s, laid, column - 1 + k, y), before[static_cast<size_t>(y - first_row)][static_cast<size_t>(k)]);
		}
		Rgb out{};
		for (size_t c = 0; c < 3; ++c) {
			out[c] = std::max(std::min(t[0][c], t[1][c]), std::min(std::max(t[0][c], t[1][c]), t[2][c]));
		}
		return out;
	}
	// the bodies in the column between two rows: each run of rows darker than DARK
	std::vector<Body> bodies(int from, int to) {
		const lab::OpticsScene &s = p.ui->optics();
		laid = laid_over(p.ui->draw(), static_cast<float>(left), static_cast<float>(right), static_cast<float>(first_row), static_cast<float>(last_row));
		from = std::max(from, first_row), to = std::min(to, last_row);
		std::vector<Body> out;
		Body b;
		double weight = 0.0, sum = 0.0;
		std::array<std::vector<double>, 3> rows; // its rows' colours, for their median
		double most = 0.0; // its darkest row's darkening
		const auto close = [&]() {
			if (b.any) {
				b.middle = static_cast<float>(sum / weight);
				for (size_t c = 0; c < 3; ++c) {
					std::nth_element(rows[c].begin(), rows[c].begin() + static_cast<std::ptrdiff_t>(rows[c].size() / 2), rows[c].end());
					b.through[c] = rows[c][rows[c].size() / 2];
				}
				// its width at its middle row (a long drop's darkest row can be its thin end): against that row beside it,
				// either side, in the same frame
				int l = column, r = column;
				const int row = static_cast<int>(std::lround(b.middle));
				const Rgb a = seen(s, laid, left - 1, row), c = seen(s, laid, right + 1, row);
				const Rgb beside{ 0.5 * (a[0] + c[0]), 0.5 * (a[1] + c[1]), 0.5 * (a[2] + c[2]) };
				const auto dark_at = [&](int x) { const Rgb t = share(seen(s, laid, x, row), beside); return 1.0 - std::min({ t[0], t[1], t[2] }); };
				while (l > left && dark_at(l - 1) > DARK) {
					--l;
				}
				while (r < right && dark_at(r + 1) > DARK) {
					++r;
				}
				b.width = static_cast<float>(r - l + 1);
				out.push_back(b);
			}
			b = Body{};
			weight = sum = most = 0.0;
			for (std::vector<double> &r : rows) {
				r.clear();
			}
		};
		for (int y = from; y <= to; ++y) {
			const Rgb t = through(s, y);
			const double d = 1.0 - std::min({ t[0], t[1], t[2] });
			if (d > DARK) {
				if (!b.any) {
					b.any = true;
					b.top = static_cast<float>(y);
				}
				b.bottom = static_cast<float>(y);
				weight += d;
				sum += d * y;
				for (size_t c = 0; c < 3; ++c) {
					rows[c].push_back(t[c]);
				}
				if (d > most) {
					most = d;
					b.darkest = y;
				}
			} else {
				close();
			}
		}
		close();
		return out;
	}
	double landed() { return p.item(beaker).landed_ml; }
	bool aloft() {
		const lab::ItemView v = p.item(burette);
		return std::any_of(v.aloft.begin(), v.aloft.end(), [](const lab::ItemView::Aloft &a) { return a.drop; });
	}
};

inline double colour_step(const Body &a, const Body &b) {
	double most = 0.0;
	for (size_t k = 0; k < 3; ++k) {
		most = std::max(most, std::fabs(a.through[k] - b.through[k]));
	}
	return most;
}

// (a look: DROP_SHOTS=dir writes each frame from the drop at the tip to its plume, as the truth draws it with what is laid
// over it, side by side: a PPM strip; DROP_SHOTS_PASS: as the screen's own pass draws it)
struct Strip {
	std::vector<std::vector<uint8_t>> frames;
	int w = 0, h = 0;
	void add(Drip &d) {
		if (std::getenv("DROP_SHOTS") == nullptr) {
			return;
		}
		constexpr int UP = 3; // (every other pixel, each drawn as STEP x STEP of UP: the truth's pixel is dear; DROP_SHOTS_STEP=1 every one)
		const int STEP = std::getenv("DROP_SHOTS_STEP") != nullptr ? std::clamp(std::atoi(std::getenv("DROP_SHOTS_STEP")), 1, 4) : 2;
		const bool pass = std::getenv("DROP_SHOTS_PASS") != nullptr; // (Stage 1190: as the screen's own pass shows it)
		const lab::OpticsScene &s = d.p.ui->optics();
		const int x0 = d.left - 6, x1 = d.right + 6;
		w = (x1 - x0 + 1) * UP, h = (d.last_row - d.first_row + 1) * UP;
		const std::vector<Laid> laid = laid_over(d.p.ui->draw(), static_cast<float>(x0), static_cast<float>(x1), static_cast<float>(d.first_row), static_cast<float>(d.last_row));
		std::vector<uint8_t> out(static_cast<size_t>(w * h) * 3);
		for (int y = d.first_row; y <= d.last_row; y += STEP) {
			for (int x = x0; x <= x1; x += STEP) {
				const Rgb c = pass ? shown(s, x, y) : seen(s, laid, x, y);
				for (int dy = 0; dy < UP * STEP && (y - d.first_row) * UP + dy < h; ++dy) {
					for (int dx = 0; dx < UP * STEP && (x - x0) * UP + dx < w; ++dx) {
						for (size_t k = 0; k < 3; ++k) {
							out[static_cast<size_t>(((y - d.first_row) * UP + dy) * w + (x - x0) * UP + dx) * 3 + k] = static_cast<uint8_t>(std::clamp(c[k] * 255.0 + 0.5, 0.0, 255.0));
						}
					}
				}
			}
		}
		frames.push_back(std::move(out));
	}
	// (a look at the whole vessel, every third pixel: where its plume is)
	static void wide(Drip &d, const std::string &name) {
		const char *dir = std::getenv("DROP_SHOTS");
		if (dir == nullptr) {
			return;
		}
		const lab::OpticsScene &s = d.p.ui->optics();
		const Box b = box(s, d.beaker);
		constexpr int STEP = 3;
		const int x0 = static_cast<int>(b.x), y0 = std::max(static_cast<int>(b.y), d.first_row), w = static_cast<int>(b.w) / STEP, h = (static_cast<int>(b.y + b.h) - y0) / STEP;
		if (w <= 0 || h <= 0) {
			return;
		}
		std::ofstream out(std::string(dir) + "/" + name + ".ppm", std::ios::binary);
		out << "P6\n" << w << " " << h << "\n255\n";
		for (int y = 0; y < h; ++y) {
			for (int x = 0; x < w; ++x) {
				const Rgb c = seen(s, {}, x0 + x * STEP, y0 + y * STEP);
				for (const double v : c) {
					out.put(static_cast<char>(std::clamp(static_cast<int>(v * 255.0 + 0.5), 0, 255)));
				}
			}
		}
	}
	void write(const std::string &name) const {
		const char *dir = std::getenv("DROP_SHOTS");
		if (dir == nullptr || frames.empty()) {
			return;
		}
		std::ofstream out(std::string(dir) + "/" + name + ".ppm", std::ios::binary);
		constexpr int GAP = 4;
		out << "P6\n" << static_cast<int>(frames.size()) * (w + GAP) << " " << h << "\n255\n";
		for (int y = 0; y < h; ++y) {
			for (const auto &f : frames) {
				out.write(reinterpret_cast<const char *>(f.data()) + static_cast<std::ptrdiff_t>(y * w) * 3, static_cast<std::streamsize>(w) * 3);
				for (int k = 0; k < GAP * 3; ++k) {
					out.put(static_cast<char>(0));
				}
			}
		}
	}
};

// One drop from its tip to its plume, frame by frame. Which it is the screen says: hanging while the burette has a drop
// at its tip and the screen places none of its drops in the air (Ui::falling_drops), falling while it places one,
// landed from the frame it places none again; its plume the body under the surface, nearest it. Each read only where
// it can be (the truth's pixel is dear): the hanging drop under the tip in its last frames (over 0.98 of its volume),
// the falling one about where the screen places it, the plume about the surface. The hand-overs' steps measured
struct Handovers {
	Body hung, left, last_aloft, first_plume;
	int frames_aloft = 0, unseen = 0;
	// (Stage 1186, SM1 at 1/120 s) frames in the air where the screen had the drop more than once, and where it stood
	// still (its head where it was the frame before)
	int doubled = 0, stood = 0;
	float fell_last = 0.0f; // how far the drop moved in the frame before it landed (px)
	float surface_at = 0.0f, level = 0.0f, above_surface = 0.0f;
	std::vector<std::pair<int, double>> plume_dark; // the plume's summed absorbance down the column, by frames from its landing
	double blend_s = 0.0;
	float px_per_cm = 0.0f;
};

// the screen's drop of the burette in the air, the lowest: its rows (top, bottom), or none
inline std::optional<std::array<float, 2>> placed(Drip &d) {
	std::optional<std::array<float, 2>> out;
	for (const lab::FallingDrop &f : d.p.ui->falling_drops()) {
		if (f.id.rfind(d.burette + "~drop", 0) == 0) {
			const float top = std::min(f.y, f.tail_y) - f.r, bottom = std::max(f.y, f.tail_y) + f.r;
			if (!out || bottom > (*out)[1]) {
				out = std::array<float, 2>{ top, bottom };
			}
		}
	}
	return out;
}

// the drop among a column's bodies: the one that darkens most over its rows
inline Body darkest(const std::vector<Body> &bodies) {
	Body out;
	for (const Body &b : bodies) {
		out = b.tall() * b.darkness() > out.tall() * out.darkness() ? b : out;
	}
	return out;
}

// (`shut_early`: its tap shut in the frame it lets go, as a person who wants one drop does; else once it has landed)
// (`aloft`: called at each frame a drop is in the air, after its body is read; Stage 1186, `landed`: at each of the first
// 24 frames from the one the liquid takes it, with how many frames since)
// (Stage 1186: frames of `d.frame_s`; every count below is of 60 Hz frames, so many of them a 60 Hz frame's worth;
// `hanging`: at each frame its drop hangs at the tip, once it is near its size)
inline Handovers follow(Drip &d, const std::string &shots, int plume_frames, bool shut_early = false, const std::function<void(Drip &)> &on_aloft = {}, const std::function<void(Drip &, int)> &on_landed = {}, const std::function<void(Drip &)> &on_hanging = {}) {
	const int fine = std::max(static_cast<int>(std::lround(1.0 / (60.0 * d.frame_s))), 1); // (frames a 60 Hz frame)
	Handovers out;
	Strip strip;
	d.p.click("cap:" + d.burette + "@0.05");
	int waited = 0;
	// (until its drop is near its size: only then read)
	while (waited < 60 * 120 * fine && !(d.p.item(d.burette).hangs_ml > 0.98 * d.p.item(d.burette).drop_ml) && !placed(d)) {
		d.run(1);
		++waited;
	}
	REQUIRE(waited < 60 * 120 * fine);
	trace("its drop near its size");
	const double held = d.landed();
	Body was_hung, was_aloft;
	float last_head = 0.0f;
	bool fell = false, landed = false;
	int since_landed = 0;
	for (int f = 0; f < 60 * 20 * fine && since_landed < plume_frames * fine; ++f) {
		if (landed && since_landed >= 30 * fine && since_landed % (30 * fine) != 0) { // (past its first half second: its fading read half a second apart)
			const int step = since_landed % fine == 0 ? fine : 1; // (Stage 1186: at 60 Hz again, from a 60 Hz frame's start)
			const double was = d.frame_s;
			d.frame_s = was * step;
			d.run(1);
			d.frame_s = was;
			since_landed += step;
			continue;
		}
		const lab::OpticsScene &s = d.p.ui->optics();
		const Surface sf = surface(s, d.beaker, static_cast<float>(d.column));
		out.surface_at = sf.at, out.level = sf.level, out.px_per_cm = sf.px_per_cm;
		const std::optional<std::array<float, 2>> air = placed(d);
		if (!fell && !air) {
			was_hung = darkest(d.bodies(d.first_row, static_cast<int>(d.tip + 2.5f * d.drop_px)));
			if (on_hanging) {
				on_hanging(d);
			}
			strip.frames.clear(); // (its last frame hanging alone)
			strip.add(d);
		} else if (!landed && air) {
			const Body aloft = darkest(d.bodies(static_cast<int>((*air)[0]) - 3, std::min(static_cast<int>((*air)[1]) + 3, static_cast<int>(sf.at) + 2)));
			if (!fell) {
				trace("let go");
				fell = true;
				out.hung = was_hung;
				out.left = aloft;
				if (shut_early) {
					d.p.click("cap:" + d.burette + "@0");
				}
			}
			++out.frames_aloft;
			{
				int noted = 0;
				float head = 0.0f;
				for (const lab::FallingDrop &fd : d.p.ui->falling_drops()) {
					if (fd.id.rfind(d.burette + "~drop", 0) == 0) {
						++noted;
						head = std::max(head, fd.y);
					}
				}
				out.doubled += noted > 1 ? 1 : 0;
				out.stood += out.frames_aloft > 1 && head <= last_head ? 1 : 0;
				last_head = head;
			}
			if (std::getenv("DROP_TRACE") != nullptr) { // (where the screen places it, where the pass has its body, what is seen at its middle)
				for (const lab::FallingDrop &fd : d.p.ui->falling_drops()) {
					const int b = lab::optics_body(s, fd.id);
					float rect[4] = { 0, 0, 0, 0 };
					if (b >= 0) {
						std::copy_n(&s.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::RECT) * 4], 4, rect);
					}
					const Rgb at = b >= 0 ? seen(s, {}, static_cast<int>(rect[0] + 0.5f * rect[2]), static_cast<int>(rect[1] + 0.5f * rect[3])) : Rgb{};
					std::fprintf(stderr, "drop body:   %s placed y %.1f..%.1f r %.1f; body %d rect %.1f %.1f %.1f %.1f; seen at its middle %.3f %.3f %.3f; found %d rows %.0f..%.0f\n", fd.id.c_str(), fd.y, fd.tail_y, fd.r, b, rect[0], rect[1], rect[2], rect[3], at[0], at[1], at[2], aloft.any ? 1 : 0, aloft.top, aloft.bottom);
				}
			}
			if (on_aloft) {
				on_aloft(d);
			}
			out.fell_last = was_aloft.any && aloft.any ? aloft.middle - was_aloft.middle : 0.0f;
			was_aloft = aloft;
			strip.add(d);
		} else if (fell) {
			if (!landed) {
				trace("landed");
				landed = true;
				out.last_aloft = was_aloft;
				CHECK(d.landed() > held); // (the lab has it)
				// (one drop: its tap shut once it has landed, the next a little way grown at the tip)
				d.p.click("cap:" + d.burette + "@0");
				if (std::getenv("DROP_TRACE") != nullptr) { // (what the screen notes a plume by)
					const lab::ItemView v = d.p.item(d.beaker);
					std::fprintf(stderr, "drop body:   landed %g mL from '%s': drops %d apart %d g' %g nu %g deep %g cm, at %g m/s; blend %g s, the landing's %g s\n", v.landed_ml, v.landed_from.c_str(), v.landed_drops ? 1 : 0, v.landed_apart ? 1 : 0, v.landed_g, v.landed_nu, v.liquid_cm, v.landed_m_s, v.blend_s, v.landing_blend_s);
				}
			}
			if (on_landed && since_landed < 24 * fine) {
				on_landed(d, since_landed);
			}
			// (Stage 1186: what stands over the surface while its splash is drawn is the splash's jet, not the plume)
			const std::vector<lab::DropSplash> splashing = d.p.ui->splashes();
			const bool splash_drawn = std::any_of(splashing.begin(), splashing.end(), [&](const lab::DropSplash &n) { return n.into == d.beaker; });
			if (since_landed < 30 * fine) {
				// its plume: in the liquid under the surface where the drop met it; and is any of it drawn over that surface?
				const Body plume = darkest(d.bodies(static_cast<int>(sf.at) - 2, static_cast<int>(sf.at + 4.0f * d.drop_px)));
				if (since_landed == 0) {
					out.first_plume = plume;
					out.unseen += plume.any ? 0 : 1;
				}
				if (plume.any && !splash_drawn) {
					out.above_surface = std::max(out.above_surface, sf.at - plume.top);
				}
				if (since_landed % (3 * fine) == 0 && sf.at - sf.level > 3.0f && !splash_drawn) {
					for (const Body &b : d.bodies(static_cast<int>(sf.level - d.drop_px), static_cast<int>(sf.at) - 3)) {
						out.above_surface = std::max(out.above_surface, sf.at - b.top);
					}
				}
				if (since_landed < 12 * fine || since_landed % (6 * fine) == 0) { // (Stage 1186: each frame of its splash)
					strip.add(d);
				}
				if (since_landed == 6 * fine) {
					Strip::wide(d, shots + "_plume_6");
				}
			}
			double column = 0.0;
			for (int y = static_cast<int>(sf.at); y <= d.last_row; y += 3) {
				const Rgb t = d.through(s, y);
				column += 3.0 * -std::log10(std::max(std::min({ t[0], t[1], t[2] }), 1e-3));
			}
			if (since_landed % fine == 0) {
				out.plume_dark.emplace_back(since_landed / fine, column);
			}
			if (since_landed == 60 * fine) {
				Strip::wide(d, shots + "_plume_60");
			}
			++since_landed;
		}
		d.run(1);
	}
	REQUIRE(fell);
	out.blend_s = d.p.item(d.beaker).blend_s;
	trace("faded");
	strip.write(shots);
	return out;
}

// (Stage 1190; the coordinator: stray dark, purple, brown and cyan pixels along a falling drop's edge and inside it) each
// pixel inside a falling drop's footprint (the ellipse it is drawn as, between its head and tail, as wide as it is; its
// 3 x 3 about it all inside: the ellipse shrunk by 1.5 px) against the median of its eight neighbours, channel by
// channel: the most any channel of it is off (sRGB, 0 to 1). The limit, set before any was read: 0.2
constexpr double SPECK_LIMIT = 0.2;
struct Specks {
	int frames = 0, pixels = 0, over = 0;
	double most = 0.0;
};
inline void specks_of(Drip &d, Specks &out) {
	const lab::OpticsScene &s = d.p.ui->optics();
	const bool diagnose = std::getenv("DROP_SPECKS") != nullptr;
	++out.frames;
	for (const lab::FallingDrop &fd : d.p.ui->falling_drops()) {
		const double cx = 0.5 * (fd.x + fd.tail_x), cy = 0.5 * (fd.y + fd.tail_y);
		const double dx = fd.tail_x - fd.x, dy = fd.tail_y - fd.y, len = std::sqrt(dx * dx + dy * dy);
		const double ux = len > 0.0 ? dx / len : 0.0, uy = len > 0.0 ? dy / len : 1.0;
		const double along = 0.5 * len + fd.r - 1.5, across = fd.r - 1.5;
		if (!(along > 0.0) || !(across > 0.0)) {
			continue;
		}
		const auto inside = [&](int x, int y) {
			const double px = x + 0.5 - cx, py = y + 0.5 - cy, a = (px * ux + py * uy) / along, c = (px * -uy + py * ux) / across;
			return a * a + c * c <= 1.0;
		};
		std::map<std::pair<int, int>, Rgb> at;
		const auto colour = [&](int x, int y) -> const Rgb & {
			auto k = at.find({ x, y });
			if (k == at.end()) {
				k = at.emplace(std::make_pair(x, y), shown(s, x, y)).first;
			}
			return k->second;
		};
		const int x0 = static_cast<int>(std::floor(std::min(fd.x, fd.tail_x) - fd.r)), x1 = static_cast<int>(std::ceil(std::max(fd.x, fd.tail_x) + fd.r));
		const int y0 = static_cast<int>(std::floor(std::min(fd.y, fd.tail_y) - fd.r)), y1 = static_cast<int>(std::ceil(std::max(fd.y, fd.tail_y) + fd.r));
		int over = 0;
		for (int y = y0; y <= y1; ++y) {
			for (int x = x0; x <= x1; ++x) {
				if (!inside(x, y)) {
					continue;
				}
				const Rgb &c = colour(x, y);
				double off = 0.0;
				Rgb med{};
				for (size_t k = 0; k < 3; ++k) {
					std::array<double, 8> n{};
					int i = 0;
					for (int j = -1; j <= 1; ++j) {
						for (int q = -1; q <= 1; ++q) {
							if (j != 0 || q != 0) {
								n[static_cast<size_t>(i++)] = colour(x + q, y + j)[k];
							}
						}
					}
					std::sort(n.begin(), n.end());
					med[k] = 0.5 * (n[3] + n[4]);
					off = std::max(off, std::fabs(c[k] - med[k]));
				}
				++out.pixels;
				out.most = std::max(out.most, off);
				out.over += off > SPECK_LIMIT ? 1 : 0;
				over += off > SPECK_LIMIT ? 1 : 0;
				if (diagnose && off > SPECK_LIMIT) { // (the cause: the pass's own ray at three wavelengths and a quarter pixel aside, what bends it)
					std::fprintf(stderr, "speck: %s (%d, %d) off %.3f: shown %.3f %.3f %.3f, its neighbours' median %.3f %.3f %.3f; up, down, left, right %.3f %.3f %.3f %.3f (red); refractor %d; its ray at 450, 550, 650 nm %.3f %.3f %.3f; at 550 a quarter pixel left, right, up, down %.3f %.3f %.3f %.3f\n", fd.id.c_str(), x, y, off, c[0], c[1], c[2], med[0], med[1], med[2], colour(x, y - 1)[0], colour(x, y + 1)[0], colour(x - 1, y)[0], colour(x + 1, y)[0], lab::optics_refractor(s, x + 0.5, y + 0.5),
							lab::optics_point(s, x + 0.5, y + 0.5, 450.0), lab::optics_point(s, x + 0.5, y + 0.5, 550.0), lab::optics_point(s, x + 0.5, y + 0.5, 650.0), lab::optics_point(s, x + 0.25, y + 0.5, 550.0), lab::optics_point(s, x + 0.75, y + 0.5, 550.0), lab::optics_point(s, x + 0.5, y + 0.25, 550.0), lab::optics_point(s, x + 0.5, y + 0.75, 550.0));
				}
			}
		}
		if (diagnose) {
			std::fprintf(stderr, "specks: %s frame %d, r %.1f px, %.0f px long, from (%.1f, %.1f) to (%.1f, %.1f): %d over\n", fd.id.c_str(), out.frames, fd.r, len, fd.x, fd.y, fd.tail_x, fd.tail_y, over);
		}
	}
}

inline void report(const Handovers &h, const char *what) {
	MESSAGE(what << ": " << h.px_per_cm << " px a cm; hanging at its last " << h.hung.tall() << " px tall, " << h.hung.width << " wide, darkness " << h.hung.darkness() << " (through " << h.hung.through[0] << ", " << h.hung.through[1] << ", " << h.hung.through[2] << ")");
	MESSAGE("  its first frame falling " << h.left.tall() << " px tall, " << h.left.width << " wide, darkness " << h.left.darkness() << " (through " << h.left.through[0] << ", " << h.left.through[1] << ", " << h.left.through[2] << "); tip to air: colour step " << colour_step(h.hung, h.left) << ", moved " << h.left.middle - h.hung.middle << " px");
	MESSAGE("  frames aloft " << h.frames_aloft << "; its last " << h.last_aloft.tall() << " px tall, " << h.last_aloft.width << " wide, darkness " << h.last_aloft.darkness() << ", its foot " << h.last_aloft.bottom << " (surface at its column " << h.surface_at << ", level " << h.level << ")");
	MESSAGE("  the plume's first frame: seen " << h.first_plume.any << ", " << h.first_plume.tall() << " px tall, " << h.first_plume.width << " wide, darkness " << h.first_plume.darkness() << ", top " << h.first_plume.top << ", middle " << h.first_plume.middle << "; air to plume: colour step " << colour_step(h.last_aloft, h.first_plume) << ", moved " << h.first_plume.middle - h.last_aloft.middle
				    << " px (the drop's last frame's own move " << h.fell_last << "); drawn over the surface " << h.above_surface << " px");
}

// the hand-overs held: no jump in colour, size or place (limits set before the numbers were read)
inline void held(const Handovers &h) {
	REQUIRE(h.hung.any);
	REQUIRE(h.left.any);
	// tip to air: the colour it had hanging, its size, from where it hung
	CHECK(colour_step(h.hung, h.left) < 0.1);
	CHECK(std::fabs(h.left.width - h.hung.width) <= std::max(2.0f, 0.25f * h.hung.width));
	CHECK(std::fabs(h.left.tall() - h.hung.tall()) <= std::max(2.0f, 0.25f * h.hung.tall()));
	CHECK(std::fabs(h.left.middle - h.hung.middle) <= 0.5f * h.hung.tall() + 2.0f);
	// (Stage 1186) in the air: the drop drawn once, and moving at every frame
	CHECK(h.doubled == 0);
	CHECK(h.stood == 0);
	// air to plume: seen in the very frame the drop is gone, its colour and size, where the drop met the surface
	CHECK(h.unseen == 0);
	REQUIRE(h.last_aloft.any);
	CHECK(colour_step(h.last_aloft, h.first_plume) < 0.1);
	CHECK(std::fabs(h.first_plume.width - h.last_aloft.width) <= std::max(2.0f, 0.25f * h.last_aloft.width));
	CHECK(h.first_plume.middle - h.last_aloft.middle <= h.last_aloft.tall() + std::fabs(h.fell_last) + 2.0f);
	CHECK(h.first_plume.middle - h.last_aloft.middle >= -2.0f);
}

} // namespace drop_bench
