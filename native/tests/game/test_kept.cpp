// Beams kept (Stage 33; GAME_SPEC §12.3, §18: O12): a pixel's beams are traced when what it looks through
// moves, kept in its record, and read from there. Held here: a kept beam is, value for value, the beam traced
// afresh, at every frame of the play a host times; the picture is the picture with nothing kept (since Stage 401, to
// within the noise of a history kept where it would have started again); a change of colour alone traces no beam.
#include "lab/colour.hpp"
#include "lab/optics_scene.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"

#include "sparse.hpp"
#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <map>
#include <vector>
#include <array>
#include <fstream>
#include <memory>
#include <optional>
#include <sstream>
#include <string>

// PROBEK (a diagnostic probe, never merged)
#pragma GCC diagnostic ignored "-Wsign-conversion"
#pragma GCC diagnostic ignored "-Wconversion"
#pragma GCC diagnostic ignored "-Wshadow"
#pragma GCC diagnostic ignored "-Wfloat-conversion"

namespace {

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

double eye_between(const double a[3], const double b[3]) {
	const auto xyz = [](const double c[3]) {
		return chem::optics::Xyz{ 0.4124564 * c[0] + 0.3575761 * c[1] + 0.1804375 * c[2], 0.2126729 * c[0] + 0.7151522 * c[1] + 0.0721750 * c[2], 0.0193339 * c[0] + 0.1191920 * c[1] + 0.9503041 * c[2] };
	};
	return lab::eye_difference(lab::shown(xyz(a)), lab::shown(xyz(b)));
}

constexpr int STEP = 8;

// (Stage 679) Supplies pinned open by its booknote: the cabinet's glass on the screen, as in the scenes these counts
// were set by (a check that held nothing checked nothing)
void pin_supplies(lab::Ui &ui) {
	float nx = 0, ny = 0;
	REQUIRE(ui.locate("booknote:supplies", nx, ny));
	ui.pointer(nx, ny, true);
	ui.pointer(nx, ny, false);
	ui.frame(1.0 / 120.0);
}

} // namespace

// ---- PROBEK: a diagnostic probe (never merged)
namespace probek {
namespace L = lab::optics_layout;
uint64_t fnv(const void *p, size_t n, uint64_t h = 1469598103934665603ull) {
	const unsigned char *c = static_cast<const unsigned char *>(p);
	for (size_t i = 0; i < n; ++i) {
		h = (h ^ c[i]) * 1099511628211ull;
	}
	return h;
}
struct Body {
	float id = 0;
	int nth = 0;
	std::array<float, L::BODY_VECS * 4> tab{};
	std::array<double, L::SHAPE_BLOCK * 4> lie{};
	std::array<uint64_t, L::ROWS_PER_SET + 2> rows{}; // 0..9 rows, 10 temps rings, 11 temps contents, 12 hottest+sig
	std::array<float, 4> temps_head{}; // rings count, hottest, sig
	uint64_t coat = 0, look = 0, lay = 0, lay_look = 0, rest = 0;
	float colour_tag = -1, stood = 0, lay_t = 0, lay_look_t = 0;
};
struct Frame {
	int i = -1;
	uint64_t revision = 0;
	std::vector<Body> bodies;
};
Frame digest(const lab::OpticsScene &s, int i) {
	Frame f;
	f.i = i;
	f.revision = s.revision;
	if (s.table.empty()) {
		return f;
	}
	const int count = std::min(static_cast<int>(s.table[0]), L::MAX_BODIES);
	for (int b = 0; b < count; ++b) {
		Body d;
		const size_t at = static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS) * 4;
		std::copy(s.table.begin() + at, s.table.begin() + at + L::BODY_VECS * 4, d.tab.begin());
		d.id = d.tab[L::IDS * 4];
		for (const Body &e : f.bodies) {
			d.nth += e.id == d.id ? 1 : 0;
		}
		const size_t la = static_cast<size_t>(b) * L::SHAPE_BLOCK * 4;
		if (la + L::SHAPE_BLOCK * 4 <= s.lies.size()) {
			std::copy(s.lies.begin() + la, s.lies.begin() + la + L::SHAPE_BLOCK * 4, d.lie.begin());
		}
		const size_t set = static_cast<size_t>(d.tab[L::SET * 4]);
		if ((set + 1) * static_cast<size_t>(L::ROWS_PER_SET * L::ROW) <= s.rows.size()) {
			const float *r0 = &s.rows[set * L::ROWS_PER_SET * L::ROW];
			for (int r = 0; r < L::TEMPS_ROW; ++r) {
				d.rows[r] = fnv(r0 + r * L::ROW, L::ROW * sizeof(float));
			}
			const float *t = r0 + L::TEMPS_ROW * L::ROW;
			d.rows[10] = fnv(t, L::TEMPS_CONTENTS * sizeof(float));
			d.rows[11] = fnv(t + L::TEMPS_CONTENTS, (L::TEMPS_HOTTEST - L::TEMPS_CONTENTS) * sizeof(float));
			d.rows[12] = fnv(t + L::TEMPS_HOTTEST, 2 * sizeof(float));
			d.temps_head = { t[0], t[L::TEMPS_CONTENTS], t[L::TEMPS_HOTTEST], t[L::TEMPS_HOTTEST + 1] };
		}
		if (static_cast<size_t>(b) < s.coats.size()) {
			d.coat = fnv(s.coats[static_cast<size_t>(b)].data(), s.coats[static_cast<size_t>(b)].size() * sizeof(float));
		}
		d.look = static_cast<size_t>(b) < s.looks.size() ? s.looks[static_cast<size_t>(b)] : 0;
		d.lay = static_cast<size_t>(b) < s.lays.size() ? s.lays[static_cast<size_t>(b)] : 0;
		d.lay_look = static_cast<size_t>(b) < s.lay_looks.size() ? s.lay_looks[static_cast<size_t>(b)] : 0;
		d.rest = static_cast<size_t>(b) < s.shape_rest.size() ? s.shape_rest[static_cast<size_t>(b)] : 0;
		for (size_t k = 0; k < s.colour_ids.size() && k < s.colour_tags.size(); ++k) {
			if (s.colour_ids[k] == d.id) {
				d.colour_tag = s.colour_tags[k];
			}
		}
		d.stood = s.table[static_cast<size_t>(L::STOOD_BASE + L::STOOD_VECS) * 4 + static_cast<size_t>(b)];
		d.lay_t = s.table[static_cast<size_t>(L::LAY_BASE) * 4 + static_cast<size_t>(b)];
		d.lay_look_t = s.table[static_cast<size_t>(L::LAY_BASE + L::MAX_BODIES / 4) * 4 + static_cast<size_t>(b)];
		f.bodies.push_back(d);
	}
	return f;
}
// the bodies of the square of the screen pixel (x, y) is in
std::vector<int> square_bodies(const lab::OpticsScene &s, int x, int y) {
	std::vector<int> out;
	if (s.table.empty()) {
		return out;
	}
	const float *g = &s.table[5 * 4];
	const int c = std::clamp(static_cast<int>(std::floor((x + 0.5 - g[0]) / g[2])), 0, L::GRID_COLS - 1);
	const int r = std::clamp(static_cast<int>(std::floor((y + 0.5 - g[1]) / g[2])), 0, L::GRID_ROWS - 1);
	const float *cell = &s.table[static_cast<size_t>(L::GRID_BASE + L::GRID_VECS * (r * L::GRID_COLS + c)) * 4];
	const int n = std::clamp(static_cast<int>(cell[0]), 0, L::GRID_SLOTS);
	for (int k = 1; k <= n; ++k) {
		out.push_back(static_cast<int>(cell[k]));
	}
	return out;
}
std::string brief(const Body &d, int b) {
	std::ostringstream o;
	o << "b" << b << " id " << d.id << "#" << d.nth << " form " << d.tab[L::FORM * 4] << "," << d.tab[L::FORM * 4 + 3] << " rect " << d.tab[0] << "," << d.tab[1] << "," << d.tab[2] << "," << d.tab[3]
	  << " K " << d.tab[L::SET * 4 + 1] << " rings " << d.temps_head[0] << " hottest " << d.temps_head[2] << " sig " << d.temps_head[3] << " glow " << d.tab[L::GLOW * 4] << "," << d.tab[L::GLOW * 4 + 1] << "," << d.tab[L::GLOW * 4 + 2]
	  << " lighttag " << d.tab[L::BUBBLES_DRAWN * 4 + 3] << " shape " << d.lie[28] << " look " << d.lie[29] << " content " << d.lie[30] << " was " << d.lie[31] << " zone " << d.lie[32] << "," << d.lie[33] << "," << d.lie[34] << "," << d.lie[35];
	return o.str();
}
// what of body (id, nth) differs between two frames
std::string diff(const Frame &a, const Frame &b, float id, int nth) {
	const Body *x = nullptr, *y = nullptr;
	for (const Body &d : a.bodies) {
		x = d.id == id && d.nth == nth ? &d : x;
	}
	for (const Body &d : b.bodies) {
		y = d.id == id && d.nth == nth ? &d : y;
	}
	if (x == nullptr || y == nullptr) {
		return x == y ? "absent in both" : x == nullptr ? "absent before" : "absent now";
	}
	std::ostringstream o;
	static const char *vecs[] = { "RECT", "FORM", "MORE", "GLOW", "IDS", "REFRACT", "STEAM", "SET", "PLUME8", "BUBBLES9", "GAS10", "FLOCS11", "PARTS12" };
	for (int v = 0; v < L::BODY_VECS; ++v) {
		bool same = true;
		for (int k = 0; k < 4; ++k) {
			same = same && x->tab[v * 4 + k] == y->tab[v * 4 + k];
		}
		if (!same) {
			o << " tab." << vecs[v] << "(" << x->tab[v * 4] << "," << x->tab[v * 4 + 1] << "," << x->tab[v * 4 + 2] << "," << x->tab[v * 4 + 3] << " -> " << y->tab[v * 4] << "," << y->tab[v * 4 + 1] << "," << y->tab[v * 4 + 2] << "," << y->tab[v * 4 + 3] << ")";
		}
	}
	for (int k = 0; k < L::SHAPE_BLOCK * 4; ++k) {
		if (x->lie[k] != y->lie[k]) {
			o << " lie[" << k << "](" << x->lie[k] << "->" << y->lie[k] << ")";
		}
	}
	static const char *rows[] = { "LIQUID", "SOLID", "WALL", "LIQ_INDEX", "WALL_INDEX", "GLOW", "BUBBLE", "BANDS", "LIQ_K", "GAS", "TEMPS.rings", "TEMPS.contents", "TEMPS.hottest+sig" };
	for (int r = 0; r < L::ROWS_PER_SET + 2; ++r) {
		if (x->rows[r] != y->rows[r]) {
			o << " row." << rows[r];
		}
	}
	if (x->temps_head != y->temps_head) {
		o << " temps(" << x->temps_head[0] << "," << x->temps_head[2] << "," << x->temps_head[3] << " -> " << y->temps_head[0] << "," << y->temps_head[2] << "," << y->temps_head[3] << ")";
	}
	o << (x->coat != y->coat ? " coat" : "") << (x->look != y->look ? " looks" : "") << (x->lay != y->lay ? " lays" : "") << (x->lay_look != y->lay_look ? " lay_looks" : "") << (x->rest != y->rest ? " shape_rest" : "");
	if (x->colour_tag != y->colour_tag) {
		o << " colour_tag(" << x->colour_tag << "->" << y->colour_tag << ")";
	}
	if (x->stood != y->stood || x->lay_t != y->lay_t || x->lay_look_t != y->lay_look_t) {
		o << " stood/lay(" << x->stood << "," << x->lay_t << "," << x->lay_look_t << " -> " << y->stood << "," << y->lay_t << "," << y->lay_look_t << ")";
	}
	const std::string s = o.str();
	return s.empty() ? "same" : s;
}
const lab::OpticsPixelWork *work_at(const std::vector<lab::OpticsPixelWork> &w, int x, int y) {
	for (const auto &e : w) {
		if (e.x == x && e.y == y) {
			return &e;
		}
	}
	return nullptr;
}
std::string work_str(const lab::OpticsPixelWork *w) {
	if (w == nullptr) {
		return "notstepped";
	}
	std::ostringstream o;
	o << "keep " << w->keep << " span " << w->keep_span[0] << "," << w->keep_span[1] << " zone " << w->keep_span[2] << "," << w->keep_span[3] << " traced " << w->traced << " rays " << w->rays;
	return o.str();
}
// the bodies in the square of pixel (x, y), each with what differs between frames a and b
void report(const lab::OpticsScene &s, const Frame &then, const Frame &now, int x, int y, const char *what) {
	for (int b : square_bodies(s, x, y)) {
		if (b < 0 || b >= static_cast<int>(now.bodies.size())) {
			continue;
		}
		const Body &d = now.bodies[static_cast<size_t>(b)];
		MESSAGE("PROBEK   " << what << " [" << then.i << " -> " << now.i << "] " << brief(d, b) << " :: " << diff(then, now, d.id, d.nth));
	}
}
} // namespace probek

TEST_CASE("kept: through the play, kept beams are the beams traced afresh (O12), the picture is the picture with none kept, and far fewer rays are followed (Stage 33)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	pin_supplies(*ui);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cost.json"), play, why), why);
	// a sample every eighth pixel, and beside it a block of whole pixels over the flask's shoulder: there
	// neighbouring pixels share their corners
	lab::OpticsFrames kept(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP), afresh(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP);
	afresh.keep(false);
	afresh.share(false);
	// PROBEK
	std::vector<lab::OpticsPixelWork> kw, aw, sw, ow;
	kept.study(&kw);
	afresh.study(&aw);
	std::map<int, probek::Frame> dg; // each sampled frame's digest
	const int GW = 1920 / STEP, GH = 1080 / STEP;
	std::vector<int> k_traced(GW * GH, -1), k_restart(GW * GH, -1), a_restart(GW * GH, -1);
	std::vector<int> s_traced(80 * 60, -1), o_traced(80 * 60, -1), s_restart(80 * 60, -1), o_restart(80 * 60, -1);
	std::map<std::pair<int, int>, std::pair<int, std::array<double, 16>>> corner_was; // shared's corners: when each record last changed
	int prev_i = -1, block_lines = 0, worst_lines = 0;
	double worst_printed = 6.0;
	std::map<int, int> block_by_frame;
	int bx0 = 0, by0 = 0;
	const int PX = 916, PY = 1012;
	float flask_x = 0.0f, flask_y = 0.0f;
	bool placed = false;
	int64_t held_most = 0, rays_kept = 0, rays_afresh = 0, differing = 0, over_one = 0, rays_block = 0, rays_block_own = 0, block_differing = 0, block_samples = 0, block_apart = 0, young = 0, samples = 0;
	double worst = 0.0, worst_even = 0.0;
	std::unique_ptr<lab::OpticsFrames> shared, own;
	int frames = 0;
	for (int i = 0; i < 6000 && play.next(*ui); ++i) {
		ui->frame(1.0 / 120.0);
		if (i % (6 * sparse()) != 0) { // (every sixth frame; under the sanitizers fewer: sparse.hpp, Stage 40)
			continue;
		}
		const lab::OpticsScene &scene = ui->optics();
		lab::hist_probe().x = PX;
		lab::hist_probe().y = PY;
		const int h0 = lab::hist_probe().hits;
		kept.frame(scene);
		const lab::HistProbe hk = lab::hist_probe();
		afresh.frame(scene);
		const lab::HistProbe ha = lab::hist_probe();
		if (i >= 1600 && i <= 2000 && (hk.hits != h0 || ha.hits != hk.hits)) {
			const auto line = [](const lab::HistProbe &h) {
				std::ostringstream o;
				o << "young " << h.v[0] << " points " << h.v[1] << " moved_by " << h.v[2] << " halved " << h.v[3] << " drift " << h.v[4] << " keep " << h.v[5] << " plain " << h.v[6] << " rays_moved " << h.v[7] << " keyz " << h.v[8] << " both " << h.v[9] << " held " << h.v[10] << " same_now " << h.v[11] << " skx " << h.v[12] << " qkx " << h.v[13];
				return o.str();
			};
			MESSAGE("PROBEH i " << i << (hk.hits != h0 ? " KEPT " + line(hk) : std::string(" kept -")) << " || " << (ha.hits != hk.hits ? "FRESH " + line(ha) : std::string("fresh -")));
		}
		dg[i] = probek::digest(scene, i);
		for (const auto &w : kw) {
			if ((w.x - STEP / 2) % STEP == 0 && (w.y - STEP / 2) % STEP == 0 && w.traced) {
				k_traced[static_cast<size_t>((w.y - STEP / 2) / STEP * GW + (w.x - STEP / 2) / STEP)] = i;
			}
		}
		for (int yy = 0; yy < GH; ++yy) {
			for (int xx = 0; xx < GW; ++xx) {
				if (kept.restarted(STEP / 2 + xx * STEP, STEP / 2 + yy * STEP)) {
					k_restart[static_cast<size_t>(yy * GW + xx)] = i;
				}
				if (afresh.restarted(STEP / 2 + xx * STEP, STEP / 2 + yy * STEP)) {
					a_restart[static_cast<size_t>(yy * GW + xx)] = i;
				}
			}
		}
		if (i >= 1896 && i <= 1926 && !scene.table.empty()) {
			namespace PL = lab::optics_layout;
			MESSAGE("PROBEK2 bent i " << i << " flask(b0) shape tag " << (scene.lies.size() > 28 ? scene.lies[28] : -1.0) << " BENT was " << scene.table[static_cast<size_t>(PL::BENT_BASE) * 4] << " around " << scene.table[static_cast<size_t>(PL::BENT_BASE + PL::MAX_BODIES / 4) * 4] << " pending " << scene.table[static_cast<size_t>(PL::BENT_BASE + 2 * (PL::MAX_BODIES / 4)) * 4] << " share yet " << scene.table[static_cast<size_t>(PL::STOOD_BASE + 1) * 4 + 3] << " bent_waits " << scene.bent_waits << " bent_pace " << scene.bent_pace);
		}
		if (i >= 1880 && i <= 2075) {
			const size_t pi = static_cast<size_t>((PY - STEP / 2) / STEP * GW + (PX - STEP / 2) / STEP);
			double a[3], b[3], h1[4], p1[4], a1[4], h2[4], p2[4], a2[4];
			kept.colour(scene, PX, PY, a);
			afresh.colour(scene, PX, PY, b);
			kept.state(PX, PY, h1, p1, a1);
			afresh.state(PX, PY, h2, p2, a2);
			double rec[96] = {};
			kept.probe_kept(PX, PY, rec, 96);
			const lab::OpticsPixelWork *kwp = probek::work_at(kw, PX, PY);
			MESSAGE("PROBEK px " << PX << "," << PY << " i " << i << " (" << play.mark() << ") rev " << scene.revision << " eye " << eye_between(a, b) << " kept rgb " << a[0] << "," << a[1] << "," << a[2] << " afresh " << b[0] << "," << b[1] << "," << b[2]
					<< " hist " << h1[0] << "," << h1[1] << "," << h1[2] << "," << h1[3] << " / " << h2[0] << "," << h2[1] << "," << h2[2] << "," << h2[3] << " prox " << p1[0] << "," << p1[1] << "," << p1[2] << " / " << p2[0] << "," << p2[1] << "," << p2[2]
					<< " | kept: " << probek::work_str(kwp) << " restarted " << kept.restarted(PX, PY) << " last traced " << k_traced[pi] << " | afresh: " << probek::work_str(probek::work_at(aw, PX, PY)) << " restarted " << afresh.restarted(PX, PY)
					<< " | rec head " << rec[0] << "," << rec[1] << "," << rec[2] << "," << rec[3] << " b0.v21 " << rec[(1 + 21) * 4] << "," << rec[(1 + 21) * 4 + 1] << "," << rec[(1 + 21) * 4 + 2] << "," << rec[(1 + 21) * 4 + 3] << " b0.v22 " << rec[(1 + 22) * 4] << "," << rec[(1 + 22) * 4 + 1] << "," << rec[(1 + 22) * 4 + 2] << "," << rec[(1 + 22) * 4 + 3]);
			if (prev_i >= 0 && (kept.restarted(PX, PY) || afresh.restarted(PX, PY) || (kwp != nullptr && kwp->keep != 0 && kwp->keep != 7 && kwp->keep != -1) || i == 1992 || i == 1932 || i == 1926 || i == 1938)) {
				probek::report(scene, dg[prev_i], dg[i], PX, PY, "px-vs-prev");
				if (k_traced[pi] >= 0 && k_traced[pi] != i && dg.count(k_traced[pi]) != 0) {
					probek::report(scene, dg[k_traced[pi]], dg[i], PX, PY, "px-vs-kept-trace");
				}
			}
		}
		if (!placed && play.mark() == "settled" && ui->locate("item:flask", flask_x, flask_y)) {
			placed = true;
			shared = std::make_unique<lab::OpticsFrames>(static_cast<int>(flask_x) - 40, static_cast<int>(flask_y) - 30, 80, 60);
			own = std::make_unique<lab::OpticsFrames>(static_cast<int>(flask_x) - 40, static_cast<int>(flask_y) - 30, 80, 60);
			own->share(false);
			shared->study(&sw);
			own->study(&ow);
			bx0 = static_cast<int>(flask_x) - 40;
			by0 = static_cast<int>(flask_y) - 30;
			MESSAGE("PROBEK block at " << bx0 << "," << by0 << " from frame " << i);
		}
		if (placed) {
			shared->frame(scene);
			own->frame(scene);
			for (const auto &w : sw) {
				if (w.traced && w.x >= bx0 && w.x < bx0 + 80 && w.y >= by0 && w.y < by0 + 60) {
					s_traced[static_cast<size_t>((w.y - by0) * 80 + w.x - bx0)] = i;
				}
			}
			for (const auto &w : ow) {
				if (w.traced && w.x >= bx0 && w.x < bx0 + 80 && w.y >= by0 && w.y < by0 + 60) {
					o_traced[static_cast<size_t>((w.y - by0) * 80 + w.x - bx0)] = i;
				}
			}
			for (int yy = 0; yy <= 60; ++yy) {
				for (int xx = 0; xx <= 80; ++xx) {
					double c[16];
					if (shared->probe_corner(bx0 + xx, by0 + yy, c)) {
						auto found = corner_was.find({ bx0 + xx, by0 + yy });
						bool same = found != corner_was.end();
						for (int k = 0; k < 16 && same; ++k) {
							same = found->second.second[static_cast<size_t>(k)] == c[k];
						}
						if (!same) {
							auto &e = corner_was[{ bx0 + xx, by0 + yy }];
							e.first = i;
							std::copy(c, c + 16, e.second.begin());
						}
					}
					if (yy < 60 && xx < 80) {
						if (shared->restarted(bx0 + xx, by0 + yy)) {
							s_restart[static_cast<size_t>(yy * 80 + xx)] = i;
						}
						if (own->restarted(bx0 + xx, by0 + yy)) {
							o_restart[static_cast<size_t>(yy * 80 + xx)] = i;
						}
					}
				}
			}
			if (i == 1902 || i == 1908 || i == 1914 || i == 1932) {
				// PROBEK run 2: frames begun anew in this scene, shared and own, against those that went on
				lab::OpticsFrames fs(bx0, by0, 80, 60), fo(bx0, by0, 80, 60);
				fo.share(false);
				fs.frame(scene);
				fo.frame(scene);
				int64_t fs_fo = 0, sh_fs = 0, ow_fo = 0, sh_ow = 0, corners_apart = 0, corners_all = 0;
				int lines = 0;
				for (int yy = 0; yy < 60; ++yy) {
					for (int xx = 0; xx < 80; ++xx) {
						const int x = bx0 + xx, y = by0 + yy;
						double h[4][4], pr[4][4], au[4][4];
						shared->state(x, y, h[0], pr[0], au[0]);
						own->state(x, y, h[1], pr[1], au[1]);
						fs.state(x, y, h[2], pr[2], au[2]);
						fo.state(x, y, h[3], pr[3], au[3]);
						const auto ne = [&](int a, int b) { return pr[a][0] != pr[b][0] || pr[a][1] != pr[b][1] || pr[a][2] != pr[b][2]; };
						fs_fo += ne(2, 3) ? 1 : 0;
						sh_fs += ne(0, 2) ? 1 : 0;
						ow_fo += ne(1, 3) ? 1 : 0;
						sh_ow += ne(0, 1) ? 1 : 0;
						if ((ne(2, 3) || ne(0, 1)) && lines < 6) {
							++lines;
							MESSAGE("PROBEK2 i " << i << " px " << x << "," << y << " prox.r shared " << pr[0][0] << " own " << pr[1][0] << " fresh-shared " << pr[2][0] << " fresh-own " << pr[3][0] << " hist " << h[0][3] << "," << h[1][3] << "," << h[2][3] << "," << h[3][3]);
						}
					}
				}
				for (int yy = 0; yy <= 60; ++yy) {
					for (int xx = 0; xx <= 80; ++xx) {
						double c1[16], c2[16];
						if (shared->probe_corner(bx0 + xx, by0 + yy, c1) && fs.probe_corner(bx0 + xx, by0 + yy, c2)) {
							++corners_all;
							bool same = true;
							for (int k = 0; k < 16; ++k) {
								same = same && (k == 15 || c1[k] == c2[k]);
							}
							if (!same) {
								if (++corners_apart <= 4) {
									MESSAGE("PROBEK2 i " << i << " corner " << bx0 + xx << "," << by0 + yy << " kept xs0 " << c1[0] << " ys0 " << c1[4] << " key " << c1[10] << "," << c1[11] << " content " << c1[14] << " span " << c1[12] << "," << c1[13] << " | fresh xs0 " << c2[0] << " ys0 " << c2[4] << " key " << c2[10] << "," << c2[11] << " content " << c2[14] << " span " << c2[12] << "," << c2[13]);
								}
							}
						}
					}
				}
				MESSAGE("PROBEK2 i " << i << " estimates apart: fresh-shared vs fresh-own " << fs_fo << ", shared vs fresh-shared " << sh_fs << ", own vs fresh-own " << ow_fo << ", shared vs own " << sh_ow << "; lattice corners kept vs fresh apart " << corners_apart << " of " << corners_all);
			}
			rays_block += shared->rays();
			rays_block_own += own->rays();
			for (int y = static_cast<int>(flask_y) - 30; y < static_cast<int>(flask_y) + 30; ++y) {
				for (int x = static_cast<int>(flask_x) - 40; x < static_cast<int>(flask_x) + 40; ++x) {
					double a[3], b[3];
					shared->colour(scene, x, y, a);
					own->colour(scene, x, y, b);
					double h1[4], p1[4], a1[4], h2[4], p2[4], a2[4];
					shared->state(x, y, h1, p1, a1);
					own->state(x, y, h2, p2, a2);
					block_differing += p1[0] != p2[0] || p1[1] != p2[1] || p1[2] != p2[2] ? 1 : 0;
					const bool pdiff = p1[0] != p2[0] || p1[1] != p2[1] || p1[2] != p2[2], cdiff = h1[3] == h2[3] && (a[0] != b[0] || a[1] != b[1] || a[2] != b[2]);
					if (pdiff || cdiff) {
						++block_by_frame[i];
						const size_t bi = static_cast<size_t>((y - by0) * 80 + x - bx0);
						if (block_lines < 40 && block_by_frame[i] <= 3) {
							++block_lines;
							MESSAGE("PROBEK block i " << i << " (" << play.mark() << ") px " << x << "," << y << " pdiff " << pdiff << " cdiff " << cdiff << " eye " << eye_between(a, b) << " hist " << h1[3] << "/" << h2[3] << " prox " << p1[0] << "," << p1[1] << "," << p1[2] << " / " << p2[0] << "," << p2[1] << "," << p2[2]
									<< " | shared: " << probek::work_str(probek::work_at(sw, x, y)) << " last traced " << s_traced[bi] << " restart " << s_restart[bi] << " | own: " << probek::work_str(probek::work_at(ow, x, y)) << " last traced " << o_traced[bi] << " restart " << o_restart[bi]);
							for (int cy = 0; cy < 2; ++cy) {
								for (int cx = 0; cx < 2; ++cx) {
									const auto found = corner_was.find({ x + cx, y + cy });
									if (found != corner_was.end()) {
										const auto &c = found->second.second;
										MESSAGE("PROBEK   corner " << x + cx << "," << y + cy << " changed at " << found->second.first << " xs " << c[0] << "," << c[1] << "," << c[2] << "," << c[3] << " ys " << c[4] << "," << c[5] << "," << c[6] << "," << c[7] << " route/key " << c[8] << "," << c[9] << "," << c[10] << "," << c[11] << " span/content/flew " << c[12] << "," << c[13] << "," << c[14] << "," << c[15]);
									}
								}
							}
							if (block_lines <= 6 && block_by_frame[i] == 1 && prev_i >= 0) {
								probek::report(scene, dg[prev_i], dg[i], x, y, "blk-vs-prev");
								const auto found = corner_was.find({ x, y });
								if (found != corner_was.end() && dg.count(found->second.first) != 0 && found->second.first != i) {
									probek::report(scene, dg[found->second.first], dg[i], x, y, "blk-vs-corner-trace");
								}
								if (s_traced[bi] >= 0 && dg.count(s_traced[bi]) != 0 && s_traced[bi] != i) {
									probek::report(scene, dg[s_traced[bi]], dg[i], x, y, "blk-vs-shared-trace");
								}
							}
						}
					}
					if (h1[3] == h2[3]) {
						block_differing += a[0] != b[0] || a[1] != b[1] || a[2] != b[2] ? 1 : 0;
					} else {
						++block_apart;
					}
					++block_samples;
				}
			}
		}
		++frames;
		rays_kept += kept.rays();
		rays_afresh += afresh.rays();
		int64_t held = 0;
		const std::string o12 = lab::check_O12(kept, scene, STEP / 2, STEP / 2, 1920, 1080, STEP, &held);
		CHECK_MESSAGE(o12 == "", "frame " << i << " (" << play.mark() << "): " << o12);
		held_most = std::max(held_most, held);
		for (int y = STEP / 2; y < 1080; y += STEP) {
			for (int x = STEP / 2; x < 1920; x += STEP) {
				double a[3], b[3];
				++samples;
				kept.colour(scene, x, y, a);
				afresh.colour(scene, x, y, b);
				differing += a[0] != b[0] || a[1] != b[1] || a[2] != b[2] ? 1 : 0;
				const double eye = eye_between(a, b);
				over_one += eye > 1.0 ? 1 : 0;
				double h1[4], p1[4], a1[4], h2[4], p2[4], a2[4];
				kept.state(x, y, h1, p1, a1);
				afresh.state(x, y, h2, p2, a2);
				// (Stage 568) a pixel whose rays part goes on where none of them passes what changed, with the points it had, where
				// one with none kept starts again: its first few batches are noise over the same estimate, bit for bit (98 points
				// against 8: 15.6). Counted apart
				if (std::min(h1[3], h2[3]) < 32.0 && h1[3] != h2[3] && p1[0] == p2[0] && p1[1] == p2[1] && p1[2] == p2[2]) {
					++young;
					continue;
				}
				worst = std::max(worst, eye);
				if (eye > worst_printed && worst_lines < 12) {
					++worst_lines;
					worst_printed = eye;
					const size_t pi = static_cast<size_t>((y - STEP / 2) / STEP * GW + (x - STEP / 2) / STEP);
					MESSAGE("PROBEK worst i " << i << " (" << play.mark() << ") px " << x << "," << y << " eye " << eye << " kept rgb " << a[0] << "," << a[1] << "," << a[2] << " afresh " << b[0] << "," << b[1] << "," << b[2] << " hist " << h1[3] << "/" << h2[3] << " prox " << p1[0] << "," << p1[1] << "," << p1[2] << " / " << p2[0] << "," << p2[1] << "," << p2[2]
							<< " | kept " << probek::work_str(probek::work_at(kw, x, y)) << " last traced " << k_traced[pi] << " last restart " << k_restart[pi] << " | afresh last restart " << a_restart[pi]);
					if (prev_i >= 0) {
						probek::report(scene, dg[prev_i], dg[i], x, y, "worst-vs-prev");
						if (k_restart[pi] >= 0 && dg.count(k_restart[pi]) != 0) {
							auto before = dg.find(k_restart[pi]);
							if (before != dg.begin()) {
								probek::report(scene, std::prev(before)->second, before->second, x, y, "worst-at-kept-restart");
							}
						}
						if (k_traced[pi] >= 0 && k_traced[pi] != i && dg.count(k_traced[pi]) != 0) {
							probek::report(scene, dg[k_traced[pi]], dg[i], x, y, "worst-vs-kept-trace");
						}
					}
				}
				// (both settled: SETTLED_POINTS. Stage 518: no longer those young with as many points in both: one whose beam stood
				// while a vessel was carried by took its points in other frames than one traced again at every move, so two draws
				// of a dozen points over one estimate, bit for bit the same: 4.2 at the most, behind the stirred flask)
				if (h1[3] >= 128.0 && h2[3] >= 128.0) {
					worst_even = std::max(worst_even, eye);
				}
			}
		}
		prev_i = i;
		if (o12 != "") {
			break;
		}
	}
	{
		std::ostringstream o;
		for (const auto &[f, n] : block_by_frame) {
			o << f << ":" << n << " ";
		}
		MESSAGE("PROBEK block differing by frame: " << o.str());
	}
	CHECK(frames > 100 / sparse());
	CHECK(held_most > 250); // (a check that held nothing checked nothing; the glass at a quarter of its old area at the bench's half scale, Stage 134)
	// (Stage 401) the picture with beams kept is the picture with none kept, but where a beam held through a change of what
	// lies where it looks, its rays parting, kept its pixel's history (its estimate bit for bit as it was, what its
	// corrections found under what an eye sees: TDD 401 §3): there the pixel's points are those it had, not fresh ones.
	// The noise between two histories of one estimate, far from visible (on Linux: 368 samples not the same bits, 54 over
	// 1, the worst 1.9; the same bits before)
	MESSAGE("the picture kept and with none kept: " << differing << " samples not the same bits, " << over_one << " over 1 on the eye metric, the worst " << worst << ", of those settled in both " << worst_even << "; " << young << " of one estimate, one of them begun again, left out");
	CHECK(young * 100 < samples);
	CHECK(worst_even < 0.5 * lab::EYE_VISIBLE);
	// (Stage 494) a young pixel whose first batch came a turn earlier in one than in the other (the budget's turns follow
	// what all ask, and the two ask apart): four points against none over one estimate, bit for bit the same (on main's
	// Stages 473 to 487: one pixel behind the stirred flask, two frames, 6.75)
	CHECK(worst < lab::EYE_VISIBLE);
	// (while things move, a pixel's beams are traced again at every frame, kept or not: what keeping saves there
	// is the pixels still settling beside what moves)
	MESSAGE("rays followed through the play: " << rays_kept << " with beams kept, " << rays_afresh << " with none");
	CHECK(rays_kept < rays_afresh);
	// and with the corners of neighbouring pixels shared: the same picture from fewer rays: each pixel's estimate value for
	// value, and its colour where it has as many points. (Stage 518: a shared corner keeps whether its ray crossed the layer of
	// what is in hand, not where: a vessel carried by may then have the one's beam traced again, its corrections begun again,
	// where the other's stands)
	REQUIRE(placed);
	MESSAGE("corners shared and each pixel's own: " << block_differing << " of " << block_samples << " samples not the same bits, " << block_apart << " with other histories");
	CHECK(block_differing == 0);
	CHECK(block_apart * 1000 < block_samples);
	MESSAGE("rays followed over the flask's shoulder: " << rays_block << " with corners shared, " << rays_block_own << " with each pixel's own");
	CHECK(rays_block * 10 < rays_block_own * 8);
}

TEST_CASE("kept: while a bottle pours into a flask and a flask is stirred, frame after frame, a beam kept through a change of what lies in a vessel is the beam traced afresh (O12), and the rays that pass the change by are not followed again (Stage 33)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	pin_supplies(*ui);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cost.json"), play, why), why);
	namespace L = lab::optics_layout;
	// the same frames twice: as the scene says, and with every change of what lies in a vessel said to be everywhere
	lab::OpticsFrames kept(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP), everywhere(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP);
	std::string mark;
	int in_mark = 0, frames = 0, changes = 0;
	int64_t rays = 0, rays_everywhere = 0, held_most = 0;
	double again = 0.0, again_everywhere = 0.0; // pixels whose beams a frame traced again
	for (int i = 0; i < 6000 && play.next(*ui); ++i) {
		ui->frame(1.0 / 120.0);
		in_mark = play.mark() == mark ? in_mark + 1 : 0;
		mark = play.mark();
		// the last of the pour, the stream running and the bottle still; and the stirring's beginning, its vortex forming
		if (!((mark == "pour" && in_mark >= 330) || (mark == "stir" && in_mark < 60))) {
			continue;
		}
		const lab::OpticsScene &scene = ui->optics();
		lab::OpticsScene wide = scene;
		bool changed = false;
		for (int b = 0; b < static_cast<int>(scene.table[0]); ++b) {
			const size_t at = static_cast<size_t>(b) * L::SHAPE_BLOCK * 4;
			changed = changed || scene.shapes[at + 33] >= scene.shapes[at + 32];
			for (std::vector<float> *shapes : { &wide.shapes }) {
				(*shapes)[at + 32] = (*shapes)[at + 36] = -1.0e30f;
				(*shapes)[at + 33] = (*shapes)[at + 37] = 1.0e30f;
			}
			wide.shapes_exact[at + 32] = wide.shapes_exact[at + 36] = -1.0e30;
			wide.shapes_exact[at + 33] = wide.shapes_exact[at + 37] = 1.0e30;
		}
		changes += changed ? 1 : 0;
		if (std::getenv("LAB_ZONES") != nullptr && in_mark % 20 == 1) {
			for (int b = 0; b < static_cast<int>(scene.table[0]); ++b) {
				const size_t at = static_cast<size_t>(b) * L::SHAPE_BLOCK * 4;
				const float *rect = &scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS) * 4];
				if (scene.shapes[at + 2] > 0.5f) {
					std::printf("%s %d body %d rect y %.0f..%.0f turn %.2f up (%.3f, %.3f) cos %.3f sin %.3f level %.3f: tags %.0f %.0f zone %.2f..%.2f\n", mark.c_str(), in_mark, b, rect[1], rect[1] + rect[3], scene.shapes[at + 3], scene.shapes[at + 12], scene.shapes[at + 13], scene.shapes[at + 6], scene.shapes[at + 7], scene.shapes[at + 15], scene.shapes[at + 30], scene.shapes[at + 31], scene.shapes[at + 32], scene.shapes[at + 33]);
				}
			}
		}
		kept.frame(scene);
		everywhere.frame(wide);
		++frames;
		rays += kept.rays();
		rays_everywhere += everywhere.rays();
		again += kept.beams_traced();
		again_everywhere += everywhere.beams_traced();
		int64_t held = 0;
		const std::string o12 = lab::check_O12(kept, scene, STEP / 2, STEP / 2, 1920, 1080, STEP, &held);
		CHECK_MESSAGE(o12 == "", "frame " << i << " (" << mark << " " << in_mark << "): " << o12);
		held_most = std::max(held_most, held);
		if (o12 != "") {
			break;
		}
	}
	CHECK(frames > 100);
	CHECK(changes > 30); // (what lies in the vessels did change, frame after frame)
	CHECK(held_most > 300);
	MESSAGE(frames << " frames, " << changes << " of them with a change of what lies in a vessel: " << rays << " rays followed, " << rays_everywhere << " were every such change everywhere");
	MESSAGE("beams traced again: " << again << ", " << again_everywhere << " were every such change everywhere");
	// (the beams, not all the rays: a pixel whose rays have moved finds its corrections again once it rests, as
	// many in either case, Stage 35)
	// (Stage 109, the user's choice: at least 15 % saved, from 30 %: a glass vessel's reflection shows what is in another
	// layer, so a change of what lies in a vessel there reads its pixels again wherever they are: 20 % saved. Stage 133,
	// the user's choice: a clear vessel's colour is in its shape (its reflections' light kept with its beams goes back
	// through its liquid), and a pour's mixing changes the colour at every frame: nothing saved here, never more spent)
	CHECK(again <= again_everywhere);
}

TEST_CASE("kept: a vessel carried across the bench leaves the beams whose rays fly beside it as they were, each the beam traced afresh (O12); rays said to have flown nowhere: O12 fires (Stage 518)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	pin_supplies(*ui);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cost.json"), play, why), why);
	namespace L = lab::optics_layout;
	lab::OpticsFrames kept(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP), everywhere(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP), blind(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP);
	int moves = 0, in_hand = 0, fired = 0;
	int64_t held_most = 0;
	double again = 0.0, again_everywhere = 0.0;
	std::array<float, 4> was = {};
	int carried = 0, at_hand = -1;
	for (int i = 0; i < 6000 && play.next(*ui) && moves < 60 / sparse(); ++i) {
		ui->frame(1.0 / 120.0);
		if (play.mark() != "carry") {
			continue;
		}
		// (Stage 557) taken up, a vessel comes from the bench's plane to the hand's over 0.15 s: then it moves in depth, past
		// what the nearest layer is read to hold, and every beam it may meet is traced again (its frames cost as many on the
		// GPU: 3.04 ms against 2.96). It rises first on the bench's layer until it is clear of where it stood. Its moves are
		// counted from when it is at the hand's plane, first its move alone; O12 holds them all
		++carried;
		const lab::OpticsScene &scene = ui->optics();
		const float *moved = &scene.table[static_cast<size_t>(L::STOOD_BASE) * 4];
		at_hand = at_hand < 0 && moved[4] > 0.5f ? carried : at_hand;
		const bool counted = at_hand >= 0 && carried > at_hand + 24; // (its nearness over 0.15 s: 18 frames)
		// with no beam standing on what its rays flew by, as every carry was before
		lab::OpticsScene unsaid = scene;
		for (size_t b = 0; b < static_cast<size_t>(L::MAX_BODIES); ++b) {
			unsaid.table[static_cast<size_t>(L::STOOD_BASE + L::STOOD_VECS) * 4 + b] = -1.0f;
		}
		for (int y = STEP / 2; y < 1080; y += STEP) {
			for (int x = STEP / 2; x < 1920; x += STEP) {
				blind.corrupt_walls(scene, x, y, 3);
			}
		}
		kept.frame(scene);
		everywhere.frame(unsaid);
		blind.frame(scene);
		const bool new_move = moved[2] > moved[0] && !std::equal(was.begin(), was.end(), moved);
		std::copy(moved, moved + 4, was.begin());
		if (!new_move) {
			continue;
		}
		if (!counted) {
			const std::string o12 = lab::check_O12(kept, scene, STEP / 2, STEP / 2, 1920, 1080, STEP);
			CHECK_MESSAGE(o12 == "", "coming to the hand's plane: " << o12);
			continue;
		}
		++moves;
		in_hand += moved[4] > 0.5f ? 1 : 0;
		again += kept.beams_traced();
		again_everywhere += everywhere.beams_traced();
		int64_t held = 0;
		const std::string o12 = lab::check_O12(kept, scene, STEP / 2, STEP / 2, 1920, 1080, STEP, &held);
		CHECK_MESSAGE(o12 == "", "move " << moves << ": " << o12);
		held_most = std::max(held_most, held);
		fired += lab::check_O12(blind, scene, STEP / 2, STEP / 2, 1920, 1080, STEP) != "" ? 1 : 0;
		if (o12 != "") {
			break;
		}
	}
	MESSAGE(moves << " moves, " << in_hand << " of them only of what is in hand: beams traced again " << again << ", " << again_everywhere << " were every move everywhere; O12 fired " << fired << " times with the flights unsaid");
	CHECK(moves >= 30 / sparse()); // (Stage 557: counted from the hand's plane, after its rise and its nearness)
	CHECK(in_hand * 10 > moves * 8);
	CHECK(held_most > 250);
	CHECK(again < 0.5 * again_everywhere);
	CHECK(fired > 0);
}

TEST_CASE("kept: the view turned to the infrared and back, nothing moving: no beam of the one stands for the other's, a vessel with nothing behind it among them (O12; Stage 518)") {
	// What the scene before had behind a vessel is said in the same breath as that there was no such scene; told of the
	// infrared (Stage 517), "none" was the visible's "nothing behind it", and the glass kept the visible's rays.
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	pin_supplies(*ui);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cost.json"), play, why), why);
	for (int i = 0; i < 6000 && play.next(*ui) && play.mark() != "settled"; ++i) {
		ui->frame(1.0 / 120.0);
	}
	lab::OpticsFrames kept(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP);
	for (int f = 0; f < 4; ++f) {
		kept.frame(ui->optics());
	}
	for (const bool infrared : { true, false, true }) {
		ui->set_infrared(infrared);
		ui->frame(0.0);
		const lab::OpticsScene &scene = ui->optics();
		REQUIRE((scene.table[4 * 4 + 3] > 0.5f) == infrared); // (the header's range)
		for (int f = 0; f < 3; ++f) {
			kept.frame(scene);
			int64_t held = 0;
			const std::string o12 = lab::check_O12(kept, scene, STEP / 2, STEP / 2, 1920, 1080, STEP, &held);
			CHECK_MESSAGE(o12 == "", (infrared ? "infrared" : "visible") << ", frame " << f << ": " << o12);
			CHECK(held > 250);
		}
	}
}

TEST_CASE("kept: a beaker with dew on its glass carried past one with frost: each kept beam is the beam traced afresh (O12), the dew looking as it did wherever it is carried (Stage 518 with Stage 441)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/dew.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(R"({"format": "chem-play/1", "note": "dew carried", "steps": [
		{"do": {"do": "wait", "seconds": 600}}, {"to": "pause", "button": "click"}, {"frames": 8, "mark": "settled"},
		{"to": "item:sweating", "button": "click"}, {"to": "square:34,20", "frames": 60, "mark": "carry"}]})", play, why), why);
	namespace L = lab::optics_layout;
	lab::OpticsFrames kept(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP);
	int moves = 0, looked = 0;
	std::array<float, 4> was = {};
	for (int i = 0; i < 2000 && play.next(*ui); ++i) {
		ui->frame(1.0 / 120.0);
		const lab::OpticsScene &scene = ui->optics();
		kept.frame(scene);
		const float *moved = &scene.table[static_cast<size_t>(L::STOOD_BASE) * 4];
		if (play.mark() != "carry" || !(moved[2] > moved[0]) || std::equal(was.begin(), was.end(), moved)) {
			continue;
		}
		std::copy(moved, moved + 4, was.begin());
		++moves;
		for (size_t b = 0; b < static_cast<size_t>(scene.table[0]); ++b) {
			// a coat: a print whose dash says a texture
			const bool coat = scene.table[(static_cast<size_t>(L::HEADER_VECS) + b * L::BODY_VECS + 1) * 4 + 3] < -1.5f;
			looked += coat && scene.looks[b] != 0 ? 1 : 0;
		}
		const std::string o12 = lab::check_O12(kept, scene, STEP / 2, STEP / 2, 1920, 1080, STEP);
		CHECK_MESSAGE(o12 == "", "move " << moves << ": " << o12);
		if (o12 != "") {
			break;
		}
	}
	MESSAGE(moves << " moves, " << looked << " coats seen at them");
	CHECK(moves > 20);
	CHECK(looked >= moves);
}

TEST_CASE("kept: O12 fires where a beam is kept for what has since moved, or its rows said narrower than its rays' (Stage 248); a change of colour alone traces no beam (Stage 33)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cost.json"), play, why), why);
	for (int i = 0; i < 6000 && play.next(*ui) && play.mark() != "settled"; ++i) {
		ui->frame(1.0 / 120.0);
	}
	const lab::OpticsScene scene = ui->optics();
	namespace L = lab::optics_layout;
	lab::OpticsFrames kept(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP), afresh(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP);
	afresh.keep(false);
	afresh.share(false);
	for (int f = 0; f < 6; ++f) {
		kept.frame(scene);
		afresh.frame(scene);
	}
	int64_t held = 0;
	REQUIRE(lab::check_O12(kept, scene, STEP / 2, STEP / 2, 1920, 1080, STEP, &held) == "");
	REQUIRE(held > 100); // (the bench's glass at a quarter of its old area on the screen, at its half scale: Stage 134; Stage 679: the cabinet's glass not on the screen with Supplies shut, 135)

	SUBCASE("a liquid's level moved under the same shape tags: the kept beams are no longer the beams") {
		lab::OpticsScene moved = scene;
		bool any = false;
		for (int b = 0; b < L::MAX_BODIES; ++b) {
			double *lie = &moved.shapes_exact[static_cast<size_t>(b) * L::SHAPE_BLOCK * 4];
			if (lie[0] >= 0.0 && lie[14] > 0.5) {
				lie[15] -= 0.5; // its liquid half a centimetre lower, and nothing said
				any = true;
			}
		}
		REQUIRE(any);
		CHECK(lab::check_O12(kept, moved, STEP / 2, STEP / 2, 1920, 1080, STEP) != "");
	}

	SUBCASE("a record whose rows are said to be none its rays pass: O12 fires (Stage 248)") {
		// (the rows a beam's rays passed decide whether a change of what lies there traces it again: kept narrower than
		// its rays', a level moving where they pass would leave it as it was)
		int corrupted = 0;
		for (int y = STEP / 2; y < 1080 && corrupted == 0; y += STEP) {
			for (int x = STEP / 2; x < 1920 && corrupted == 0; x += STEP) {
				bool holds = false;
				if (kept.kept_fresh(scene, x, y, holds) && holds) {
					kept.corrupt_walls(scene, x, y, 2);
					bool still = false;
					if (!kept.kept_fresh(scene, x, y, still)) {
						corrupted = 1; // (a beam whose rays crossed rows in what lies in a body: its rows said)
					}
				}
			}
		}
		CHECK(corrupted == 1);
		CHECK(lab::check_O12(kept, scene, STEP / 2, STEP / 2, 1920, 1080, STEP) != "");
	}

	SUBCASE("every body's colour changed: each pixel reads its fixed estimate again from the beams it kept") {
		lab::OpticsScene dyed = scene;
		const int count = static_cast<int>(dyed.table[0]);
		for (int b = 0; b < count; ++b) {
			// (Stage 265: but the floor's, the slab as wide as the bench: opaque, its pixels' beams are not kept, and a colour
			// of its own is traced again, as the room's walls are)
			const float *at = &scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS) * 4];
			if (at[L::FORM * 4] == 3.0f && at[L::RECT * 4 + 2] > 1000.0f) {
				continue;
			}
			dyed.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::IDS) * 4 + 1] += 1.0f; // its content's tag
		}
		kept.frame(dyed);
		afresh.frame(dyed);
		CHECK(kept.read() == afresh.read());
		CHECK(kept.read() > 100); // (Stage 679: as many as were held, 135)
		// with none kept each pixel traced its beam again, twenty rays and one; kept, only the frame's corrections
		// (but for the few whose spectrum is read in more stretches than a record holds: more of them at the bench's
		// half scale, where more of the glass is its edges, Stage 134: 18.4 rays a pixel saved, 20 before; Stage 345:
		// a ray that meets a vessel's print ends there, 19.5 rays a pixel afresh against 20.2, 18.0 saved against 18.7,
		// the share kept as it was, 7.5 % of afresh against 7.7 %)
		CHECK(afresh.rays() - kept.rays() >= 17 * kept.read());
		CHECK(kept.rays() * 10 <= afresh.rays());
		CHECK(kept.rays() <= 17 * kept.read());
		CHECK(lab::check_O12(kept, dyed, STEP / 2, STEP / 2, 1920, 1080, STEP) == "");
	}
}

TEST_CASE("kept: a change of colour alone traces no beam, and a kept beam's later branches show the colours there are now (Stage 169)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cost.json"), play, why), why);
	for (int i = 0; i < 6000 && play.next(*ui) && play.mark() != "rest"; ++i) {
		ui->frame(1.0 / 120.0);
	}
	// (Stage 174: let go, the stream dies away and its last falls on for a second or so: on to when nothing of it is in
	// the air, the bottle upright in the hand, as this scene was before)
	for (int i = 0; i < 200 && play.next(*ui) && play.mark() != "stir"; ++i) {
		ui->frame(1.0 / 120.0);
	}
	const lab::OpticsScene scene = ui->optics();
	namespace L = lab::optics_layout;
	lab::OpticsFrames kept(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP), afresh(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP);
	afresh.keep(false);
	afresh.share(false);
	for (int f = 0; f < 6; ++f) {
		kept.frame(scene);
		afresh.frame(scene);
	}
	// the largest vessel's liquid eight times as dark, and nothing else: its content tag moved (as the scene's composing
	// moves it), its shape tags as they were (a colour is not a shape). (One body's: what other bodies' reflections meet
	// of it is in their signatures of what stands behind them, which the scene's composing makes and this does not.)
	lab::OpticsScene dark = scene;
	const size_t row = static_cast<size_t>(L::ROW), set_rows = static_cast<size_t>(L::ROWS_PER_SET) * row;
	const int count = static_cast<int>(dark.table[0]);
	int largest = -1;
	float area = 0.0f;
	for (int b = 0; b < count; ++b) {
		const double *lie = &dark.shapes_exact[static_cast<size_t>(b) * L::SHAPE_BLOCK * 4];
		const float *rect = &dark.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::RECT) * 4];
		if (lie[0] >= 0.0 && lie[14] > 0.5 && rect[2] * rect[3] > area) {
			largest = b;
			area = rect[2] * rect[3];
		}
	}
	REQUIRE(largest >= 0);
	const size_t set = static_cast<size_t>(dark.table[static_cast<size_t>(L::HEADER_VECS + largest * L::BODY_VECS + L::SET) * 4]);
	REQUIRE((set + 1) * set_rows <= static_cast<size_t>(dark.table[3]));
	for (size_t i = 0; i < row; ++i) {
		dark.rows[set * set_rows + i] *= 8.0f;
	}
	dark.table[static_cast<size_t>(L::HEADER_VECS + largest * L::BODY_VECS + L::IDS) * 4 + 1] += 1.0f;
	kept.frame(dark);
	afresh.frame(dark);
	CHECK(kept.read() == afresh.read());
	CHECK(kept.read() > 0);
	CHECK(kept.beams_traced() == 0.0); // (no beam traced again: its rays go as they went)
	CHECK(afresh.rays() > kept.rays());
	// within the body: its kept beams are the beams traced afresh in it, its later branches too, and its pixels' colours
	// theirs (Stage 133 kept a branch as light: it showed the liquid as it was)
	const float *rect = &dark.table[static_cast<size_t>(L::HEADER_VECS + largest * L::BODY_VECS + L::RECT) * 4];
	const int x0 = static_cast<int>(rect[0]), y0 = static_cast<int>(rect[1]), x1 = static_cast<int>(rect[0] + rect[2]) + 1, y1 = static_cast<int>(rect[1] + rect[3]) + 1;
	CHECK(lab::check_O12(kept, dark, x0, y0, x1, y1, 1) == "");
	double worst = 0.0;
	int64_t compared = 0;
	for (int y = STEP / 2; y < 1080; y += STEP) {
		for (int x = STEP / 2; x < 1920; x += STEP) {
			if (x < x0 || x >= x1 || y < y0 || y >= y1) {
				continue;
			}
			double a[3], b[3];
			kept.colour(dark, x, y, a);
			afresh.colour(dark, x, y, b);
			for (int c = 0; c < 3; ++c) {
				worst = std::max(worst, std::fabs(a[c] - b[c]));
			}
			++compared;
		}
	}
	INFO("the most a kept pixel's colour is from one traced afresh: " << worst);
	CHECK(compared > 10);
	CHECK(worst < 1.0e-6);
}


TEST_CASE("kept: after a change of colour alone of the bodies a kept beam's legs meet past its own, the kept beams are the beams traced afresh (O12), and only beams that met them are traced again (Stage 281)") {
	// Le Chatelier's tubes standing in their bath (Stage 169: there a later branch meets one to three bodies past its
	// own in 14 % of them). Every body's liquid eight times as dark, its light's tag moved as the scene's composing moves
	// it, and nothing else. A beam whose legs brought a body's light as light keeps their tags and is traced again (Stage
	// 281: on main, which kept that light as it was, 19 of 341 pixels held beams that were no longer the beams)
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::Play play;
	// (the experiments' catalogue, as a host opens it: the play chooses its bench from it)
	REQUIRE_MESSAGE(ui->experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read("data/" + path); }), why);
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/tubes.json"), play, why), why);
	for (int i = 0; i < 6000 && play.next(*ui) && play.mark() != "zoom"; ++i) {
		ui->frame(1.0 / 120.0);
	}
	REQUIRE(play.mark() == "zoom");
	const lab::OpticsScene scene = ui->optics();
	namespace L = lab::optics_layout;
	lab::OpticsFrames kept(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP), afresh(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP);
	afresh.keep(false);
	afresh.share(false);
	for (int f = 0; f < 6; ++f) {
		kept.frame(scene);
		afresh.frame(scene);
	}
	const auto dye = [&](const lab::OpticsScene &from, bool tags) {
		lab::OpticsScene dark = from;
		const size_t row = static_cast<size_t>(L::ROW), set_rows = static_cast<size_t>(L::ROWS_PER_SET) * row;
		const int count = static_cast<int>(dark.table[0]);
		for (int b = 0; b < count; ++b) {
			const double *lie = &dark.shapes_exact[static_cast<size_t>(b) * L::SHAPE_BLOCK * 4];
			const size_t at = static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS) * 4;
			const size_t set = static_cast<size_t>(dark.table[at + L::SET * 4]);
			if (!(lie[0] >= 0.0 && lie[14] > 0.5) || (set + 1) * set_rows > dark.rows.size()) {
				continue;
			}
			for (size_t i = 0; i < row; ++i) {
				dark.rows[set * set_rows + i] *= 8.0f;
			}
			dark.table[at + L::IDS * 4 + 1] += 1.0f;
			if (tags) {
				dark.table[at + L::BUBBLES_DRAWN * 4 + 3] += 1.0f; // (its light's tag, Stage 281)
			}
		}
		return dark;
	};
	const auto stale_of = [&](const lab::OpticsFrames &frames, const lab::OpticsScene &at, int64_t &holds) {
		int64_t stale = 0;
		holds = 0;
		for (int y = STEP / 2; y < 1080; y += STEP) {
			for (int x = STEP / 2; x < 1920; x += STEP) {
				bool held = false;
				stale += frames.kept_fresh(at, x, y, held) ? 0 : 1;
				holds += held ? 1 : 0;
			}
		}
		return stale;
	};
	SUBCASE("their tags moved: the beams that met them traced again, every kept beam the beam") {
		const lab::OpticsScene dark = dye(scene, true);
		kept.frame(dark);
		afresh.frame(dark);
		int64_t holds = 0;
		const int64_t stale = stale_of(kept, dark, holds);
		MESSAGE("beams traced again " << kept.beams_traced() << " of " << kept.read() << " pixels read; pixels holding kept beams " << holds << ", stale " << stale);
		CHECK(holds > 100);
		CHECK(stale == 0);
		CHECK(kept.beams_traced() > 0.0);
		CHECK(kept.beams_traced() < 0.1 * static_cast<double>(kept.read()));
		CHECK(lab::check_O12(kept, dark, STEP / 2, STEP / 2, 1920, 1080, STEP) == "");
	}
	SUBCASE("self-test: their tags as they were (a guard that misses): O12 fires") {
		const lab::OpticsScene dark = dye(scene, false);
		kept.frame(dark);
		int64_t holds = 0;
		CHECK(stale_of(kept, dark, holds) > 0);
		CHECK(lab::check_O12(kept, dark, STEP / 2, STEP / 2, 1920, 1080, STEP) != "");
	}
}

TEST_CASE("kept: through Le Chatelier's tubes in their bath, played on, kept beams are the beams traced afresh (O12; Stage 281)") {
	// (the bath's later branches meet the tubes in it, of its own layer, whose colours move as their equilibria do:
	// on main, which kept that light as it was, O12 failed at 75 of 82 of these checks)
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read("data/" + path); }), why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/tubes.json"), play, why), why);
	lab::OpticsFrames kept(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP);
	int frames = 0, checked = 0;
	int64_t held = 0;
	for (int i = 0; i < 6000 && play.next(*ui); ++i) {
		ui->frame(1.0 / 120.0);
		if (play.mark().empty() || i < 40) {
			continue;
		}
		const lab::OpticsScene scene = ui->optics();
		kept.frame(scene);
		if (++frames % 15 != 0) {
			continue;
		}
		int64_t holds = 0;
		const std::string o12 = lab::check_O12(kept, scene, STEP / 2, STEP / 2, 1920, 1080, STEP, &holds);
		INFO("frame " << frames << ", mark " << play.mark());
		CHECK(o12 == "");
		held += holds;
		++checked;
	}
	MESSAGE(frames << " frames, O12 at " << checked << " of them, " << held << " pixels holding kept beams");
	CHECK(checked > 60);
	CHECK(held > 1000);
}
