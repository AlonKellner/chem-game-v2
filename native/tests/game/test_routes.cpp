// A pixel's corrections kept as geometry (Stage 170; GAME_SPEC §12.3, §18: O33; docs/TDD_170_ROUTES.md): each
// correction a pixel that bends light takes is kept as what it met (its route's share and wall by node of the
// spectrum, the rest of its geometry pooled), so a change of colour alone colours them anew and the pixel keeps its
// history: no ray. Held here: where only a liquid's colour changes, the pixel traces nothing more, starts nothing
// again, and shows what a history begun under the new colour comes to, within the eye's reach.
#include "lab/colour.hpp"
#include "lab/optics_scene.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"

#include "part.hpp"
#include "sparse.hpp"
#include <doctest/doctest.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <array>
#include <map>
#include <utility>
#include <cmath>
#include <fstream>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

constexpr int STEP = 4;

double eye_apart(const double a[3], const double b[3]) {
	const auto seen = [](const double c[3]) {
		return lab::shown(chem::optics::Xyz{ 0.4124564 * c[0] + 0.3575761 * c[1] + 0.1804375 * c[2], 0.2126729 * c[0] + 0.7151522 * c[1] + 0.0721750 * c[2],
				0.0193339 * c[0] + 0.1191920 * c[1] + 0.9503041 * c[2] });
	};
	return lab::eye_difference(seen(a), seen(b));
}

// the cost play's flask at rest, its largest vessel of liquid (its index and rectangle on the screen)
struct Rest {
	lab::OpticsScene scene;
	int body = -1;
	int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
};
Rest at_rest(const char *mark = "rest", int past = 0, const char *play_file = "data/plays/cost.json") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read("data/" + path); }), why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read(play_file), play, why), why);
	int seen = 0;
	for (int i = 0; i < 20000 && play.next(*ui); ++i) {
		ui->frame(1.0 / 120.0);
		if (play.mark() == mark && ++seen > past) {
			break;
		}
	}
	Rest r;
	r.scene = ui->optics();
	namespace L = lab::optics_layout;
	float area = 0.0f;
	for (int b = 0; b < static_cast<int>(r.scene.table[0]); ++b) {
		const double *lie = &r.scene.shapes_exact[static_cast<size_t>(b) * L::SHAPE_BLOCK * 4];
		const float *rect = &r.scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::RECT) * 4];
		if (lie[0] >= 0.0 && lie[14] > 0.5 && rect[2] * rect[3] > area) {
			r.body = b;
			area = rect[2] * rect[3];
			r.x0 = static_cast<int>(rect[0]);
			r.y0 = static_cast<int>(rect[1]);
			r.x1 = static_cast<int>(rect[0] + rect[2]) + 1;
			r.y1 = static_cast<int>(rect[1] + rect[3]) + 1;
		}
	}
	REQUIRE(r.body >= 0);
	return r;
}

// the scene with one body's liquid `times` as dark (its first row of light), its colour tag moved and nothing else
lab::OpticsScene darker(const lab::OpticsScene &scene, int body, float times) {
	namespace L = lab::optics_layout;
	lab::OpticsScene dark = scene;
	const size_t row = static_cast<size_t>(L::ROW), set_rows = static_cast<size_t>(L::ROWS_PER_SET) * row;
	// (body -1: every body's liquid, as the study darkens them, Stage 167)
	for (int b = body < 0 ? 0 : body; b < (body < 0 ? static_cast<int>(dark.table[0]) : body + 1); ++b) {
		const size_t set = static_cast<size_t>(dark.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::SET) * 4]);
		REQUIRE((set + 1) * set_rows <= static_cast<size_t>(dark.table[3]));
		for (size_t i = 0; i < row; ++i) {
			dark.rows[set * set_rows + i] *= times;
		}
		dark.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::IDS) * 4 + 1] += 1.0f;
	}
	return dark;
}

struct Apart {
	double worst = 0.0, mean = 0.0;
	int wx = 0, wy = 0;
	double wa[3] = { 0, 0, 0 }, wb[3] = { 0, 0, 0 };
	int64_t pixels = 0, visible = 0, over_2 = 0;
};
Apart apart(const lab::OpticsFrames &a, const lab::OpticsFrames &b, const lab::OpticsScene &scene, const Rest &r, bool untraced = false) {
	Apart out;
	for (int y = STEP / 2; y < 1080; y += STEP) {
		for (int x = STEP / 2; x < 1920; x += STEP) {
			if (x < r.x0 || x >= r.x1 || y < r.y0 || y >= r.y1 || (untraced && a.traced(x, y))) {
				continue;
			}
			double ca[3], cb[3];
			a.colour(scene, x, y, ca);
			b.colour(scene, x, y, cb);
			const double d = eye_apart(ca, cb);
			if (d > out.worst) {
				out.worst = d;
				out.wx = x;
				out.wy = y;
				std::copy(ca, ca + 3, out.wa);
				std::copy(cb, cb + 3, out.wb);
			}
			out.mean += d;
			++out.pixels;
			out.visible += d > 8.0 ? 1 : 0;
			out.over_2 += d > 2.0 ? 1 : 0;
		}
	}
	out.mean /= static_cast<double>(std::max<int64_t>(out.pixels, 1));
	return out;
}

// O33: the routed pass `a`, a frame after the scene `before` became `after`, beside `same`, the same pass a frame on with
// nothing changed, and `fresh`, a history begun under `after` and settled. "" where it holds: of the body's pixels settled
// in `same` (their points and frames, nothing asked), none follows any ray or starts again in `a`; within the body none of
// its pixels visibly apart from `fresh`, their mean no more than `mean_most`; where nothing changed but tags (`nothing`),
// each pixel what `same` shows, to a part in a billion. Pixels the guard sends back to their rays (their reflections met a
// body whose colour changed: light as it was met) are left out, and counted.
std::string check_O33(const lab::OpticsFrames &a, const lab::OpticsFrames &same, const lab::OpticsFrames &fresh, const lab::OpticsScene &after, const Rest &r, bool nothing, double mean_most) {
	std::ostringstream out;
	// of the body's settled pixels, those that follow any ray after the change of colour, or start again (a pixel whose
	// beam was traced again or whose routes were refused, its reflections having met a body whose colour changed: Stage
	// 169's and 170's guard, the rule it had: left out, and counted)
	int64_t settled = 0, traced = 0, again = 0, guarded = 0;
	for (int y = STEP / 2; y < 1080; y += STEP) {
		for (int x = STEP / 2; x < 1920; x += STEP) {
			if (x >= r.x0 && x < r.x1 && y >= r.y0 && y < r.y1 && same.settled(x, y)) {
				if (a.traced(x, y)) {
					++guarded;
					continue;
				}
				++settled;
				traced += a.followed(x, y) > 0 ? 1 : 0;
				again += a.restarted(x, y) ? 1 : 0;
			}
		}
	}
	MESSAGE("of the settled pixels, " << guarded << " went back to their rays (their reflections met a body whose colour changed)");
	if (traced > 0 || again > 0) {
		out << "of " << settled << " pixels that had their points, " << traced << " followed rays after a change of colour alone, " << again << " started again; ";
	}
	if (settled < 30) { // (the bath's: some 70 settled at every fourth pixel, half of them through reflections the guard sends back)
		out << "only " << settled << " pixels had their points: nothing held; ";
	}
	if (nothing) {
		double most = 0.0;
		for (int y = STEP / 2; y < 1080; y += STEP) {
			for (int x = STEP / 2; x < 1920; x += STEP) {
				if (x >= r.x0 && x < r.x1 && y >= r.y0 && y < r.y1 && !a.traced(x, y)) {
					double ca[3], cb[3];
					a.colour(after, x, y, ca);
					same.colour(after, x, y, cb);
					for (int c = 0; c < 3; ++c) {
						most = std::max(most, std::fabs(ca[c] - cb[c]));
					}
				}
			}
		}
		if (most > 1.0e-9) {
			out << "with no colour changed a pixel moved by " << most << "; ";
		}
	}
	const Apart d = apart(a, fresh, after, r, true);
	if (d.visible > 0 || d.mean > mean_most) {
		out << d.visible << " pixels visibly apart from a history begun under the new colour (the most " << d.worst << " at " << d.wx << "," << d.wy << "), their mean " << d.mean << "; ";
	}
	return out.str();
}

struct Pass {
	std::unique_ptr<lab::OpticsFrames> a, same, light, fresh;
};
Pass passes(const Rest &r, const lab::OpticsScene &after) {
	const int w = (r.x1 - r.x0) / STEP + 2, h = (r.y1 - r.y0) / STEP + 2;
	const int x = r.x0 - r.x0 % STEP + STEP / 2, y = r.y0 - r.y0 % STEP + STEP / 2;
	Pass p;
	p.a = std::make_unique<lab::OpticsFrames>(x, y, w, h, 16.0, STEP);
	p.same = std::make_unique<lab::OpticsFrames>(x, y, w, h, 16.0, STEP);
	p.light = std::make_unique<lab::OpticsFrames>(x, y, w, h, 16.0, STEP);
	p.fresh = std::make_unique<lab::OpticsFrames>(x, y, w, h, 16.0, STEP);
	p.light->routes(false);
	for (int f = 0; f < 24; ++f) {
		p.a->frame(r.scene);
		p.same->frame(r.scene);
		p.light->frame(r.scene);
	}
	p.a->frame(after);
	p.same->frame(r.scene);
	p.light->frame(after);
	for (int f = 0; f < 64; ++f) {
		p.fresh->frame(after);
	}
	return p;
}

} // namespace

// ctest: parts 2
TEST_CASE("routes: a change of a liquid's colour alone traces no ray where its pixels keep their corrections as geometry, and they show what a history begun under it comes to (O33, Stage 170)") {
	struct Bench {
		const char *what, *mark, *play;
	};
	int each = -1;
	for (const Bench &bench : { Bench{ "the flask at rest", "rest", "data/plays/cost.json" }, Bench{ "Le Chatelier's tubes, the bath", "settled", "data/plays/tubes.json" } }) {
		if (++each % part().count != part().index) {
			continue; // (as ctest runs it: a bench an entry)
		}
		CAPTURE(std::string(bench.what));
		const Rest r = at_rest(bench.mark, 1, bench.play);
		{
			// its tag moved and nothing else: every pixel as it was
			const lab::OpticsScene tagged = darker(r.scene, r.body, 1.0f);
			const Pass p = passes(r, tagged);
			const std::string o33 = check_O33(*p.a, *p.same, *p.fresh, tagged, r, true, 1.0);
			CHECK_MESSAGE(o33 == "", o33);
		}
		for (const float times : { 8.0f, 0.125f }) {
			CAPTURE(times);
			const lab::OpticsScene after = darker(r.scene, r.body, times);
			const Pass p = passes(r, after);
			const std::string o33 = check_O33(*p.a, *p.same, *p.fresh, after, r, false, 1.0);
			CHECK_MESSAGE(o33 == "", o33);
			// and the pass that keeps its corrections as light alone, beside it: it follows rays again, and where the change
			// shows, shows the colour that was until they come
			const Apart routed = apart(*p.a, *p.fresh, after, r), light = apart(*p.light, *p.fresh, after, r);
			MESSAGE(std::string(bench.what) << " x" << times << ": rays " << p.a->rays() << " kept as geometry, " << p.light->rays() << " as light; from a history begun under it, the most " << routed.worst << " (mean " << routed.mean << "), as light " << light.worst
							   << " (mean " << light.mean << ")");
			CHECK(p.light->rays() > p.same->rays());
		}
	}
}

TEST_CASE("routes: O33 fires where a liquid's index changed and only its colour tag said so (Stage 170)") {
	// what bends its rays (its liquid's index and its glass's) changed, and the scene said only that its colour had: its pixels keep what they met
	const Rest r = at_rest("rest", 1);
	namespace L = lab::optics_layout;
	lab::OpticsScene bent = darker(r.scene, r.body, 1.0f);
	const size_t row = static_cast<size_t>(L::ROW), set_rows = static_cast<size_t>(L::ROWS_PER_SET) * row;
	const size_t set = static_cast<size_t>(bent.table[static_cast<size_t>(L::HEADER_VECS + r.body * L::BODY_VECS + L::SET) * 4]);
	for (size_t i = 0; i < row; ++i) {
		bent.rows[set * set_rows + static_cast<size_t>(L::LIQUID_INDEX_ROW) * row + i] *= 1.15f;
		bent.rows[set * set_rows + static_cast<size_t>(L::WALL_INDEX_ROW) * row + i] *= 1.15f;
	}
	const Pass p = passes(r, bent);
	const std::string o33 = check_O33(*p.a, *p.same, *p.fresh, bent, r, false, 1.0);
	MESSAGE(o33);
	CHECK(o33 != "");
}

TEST_CASE("routes: diagnostic, printed where LAB_ROUTES_DIAG is set (Stage 170)") {
	if (std::getenv("LAB_ROUTES_DIAG") == nullptr) {
		return;
	}
	struct Where {
		const char *mark;
		int past;
		const char *play;
	};
	for (const Where &at : std::vector<Where>{ { "rest", 0, "data/plays/cost.json" }, { "stir", 300, "data/plays/cost.json" }, { "settled", 1, "data/plays/tubes.json" } }) {
		const char *mark = at.mark;
		const int past = at.past;
		const Rest r = at_rest(mark, past, at.play);
		const int w = (r.x1 - r.x0) / STEP + 2, h = (r.y1 - r.y0) / STEP + 2;
		const int x = r.x0 - r.x0 % STEP + STEP / 2, y = r.y0 - r.y0 % STEP + STEP / 2;
		for (const float times : { 1.0f, 8.0f, -8.0f, -0.25f, -16.0f }) {
			const lab::OpticsScene dark = darker(r.scene, times < 0.0f ? -1 : r.body, std::fabs(times));
			lab::OpticsFrames a(x, y, w, h, 16.0, STEP), b(x, y, w, h, 16.0, STEP), fresh(x, y, w, h, 16.0, STEP), was(x, y, w, h, 16.0, STEP);
			b.routes(false);
			for (int f = 0; f < 24; ++f) {
				a.frame(r.scene);
				b.frame(r.scene);
			}
			for (int f = 0; f < 64; ++f) {
				fresh.frame(dark);
				was.frame(r.scene);
			}
			a.frame(dark);
			b.frame(dark);
			const Apart change = apart(was, fresh, dark, r), ab = apart(a, b, dark, r), af = apart(a, fresh, dark, r), bf = apart(b, fresh, dark, r);
			std::printf("%s+%d x%g: change worst %.2f mean %.3f; routed vs light worst %.2f mean %.3f >2 %lld at (%d,%d) %.5f %.5f %.5f / %.5f %.5f %.5f; routed vs fresh worst %.2f mean %.3f >2 %lld; light vs fresh worst %.2f mean %.3f >2 %lld; rays %lld / %lld\n",
					mark, past, static_cast<double>(times), change.worst, change.mean, ab.worst, ab.mean, static_cast<long long>(ab.over_2), ab.wx, ab.wy, ab.wa[0], ab.wa[1], ab.wa[2], ab.wb[0], ab.wb[1], ab.wb[2], af.worst, af.mean,
					static_cast<long long>(af.over_2), bf.worst, bf.mean, static_cast<long long>(bf.over_2), static_cast<long long>(a.rays()), static_cast<long long>(b.rays()));
		}
	}
}

TEST_CASE("routes: the infrared view after the visible, frozen, printed where LAB_ROUTES_IR is set (Stage 170)") {
	if (std::getenv("LAB_ROUTES_IR") == nullptr) {
		return;
	}
	const Rest visible = at_rest("fast", 359);
	const Rest ir = at_rest("infrared", 30);
	const int x0 = 600, y0 = 450, w = (900 - x0) / 2, h = (720 - y0) / 2;
	for (const bool single : { false, true }) {
		lab::OpticsFrames on(x0, y0, w, h, 16.0, 2, single), off(x0, y0, w, h, 16.0, 2, single), fresh(x0, y0, w, h, 16.0, 2, single);
		off.routes(false);
		for (int f = 0; f < 40; ++f) {
			on.frame(visible.scene);
			off.frame(visible.scene);
		}
		for (int f = 0; f < 60; ++f) {
			on.frame(ir.scene);
			off.frame(ir.scene);
			fresh.frame(ir.scene);
		}
		double worst_on = 0.0, worst_off = 0.0, worst_onoff = 0.0;
		int wx = 0, wy = 0;
		for (int y = y0; y < y0 + 2 * h; y += 2) {
			for (int x = x0; x < x0 + 2 * w; x += 2) {
				double a[3], b[3], c[3];
				on.colour(ir.scene, x, y, a);
				off.colour(ir.scene, x, y, b);
				fresh.colour(ir.scene, x, y, c);
				const double d = std::fabs(a[0] - b[0]) + std::fabs(a[1] - b[1]) + std::fabs(a[2] - b[2]);
				if (d > worst_onoff) {
					worst_onoff = d;
					wx = x;
					wy = y;
				}
				worst_on = std::max(worst_on, std::fabs(a[0] - c[0]));
				worst_off = std::max(worst_off, std::fabs(b[0] - c[0]));
			}
		}
		std::printf("single %d: routes on vs off %.6f at (%d,%d); on vs fresh %.6f; off vs fresh %.6f\n", single ? 1 : 0, worst_onoff, wx, wy, worst_on, worst_off);
	}
}

TEST_CASE("routes: the infrared view through a play, printed where LAB_ROUTES_IR_PLAY is set (Stage 170)") {
	if (std::getenv("LAB_ROUTES_IR_PLAY") == nullptr) {
		return;
	}
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE(ui != nullptr);
	lab::Play play;
	const char *file = std::getenv("LAB_ROUTES_PLAY_FILE") != nullptr ? std::getenv("LAB_ROUTES_PLAY_FILE") : "data/plays/cost.json";
	const std::string m0 = std::getenv("LAB_ROUTES_MARK0") != nullptr ? std::getenv("LAB_ROUTES_MARK0") : "fast", m1 = std::getenv("LAB_ROUTES_MARK1") != nullptr ? std::getenv("LAB_ROUTES_MARK1") : "infrared";
	REQUIRE(lab::Play::read(read(file), play, why));
	const int x0 = 600, y0 = 300, w = (1100 - x0) / 2, h = (800 - y0) / 2;
	const bool single = std::getenv("LAB_ROUTES_IR_PLAY")[0] == '1';
	lab::OpticsFrames on(x0, y0, w, h, 16.0, 2, single), off(x0, y0, w, h, 16.0, 2, single);
	off.routes(false);
	int seen = 0;
	for (int i = 0; i < 20000 && play.next(*ui); ++i) {
		ui->frame(1.0 / 120.0);
		if (play.mark() == m0 || play.mark() == m1) {
			on.frame(ui->optics());
			off.frame(ui->optics());
		}
		if (play.mark() == m1 && ++seen >= 120) {
			break;
		}
	}
	const lab::OpticsScene last = ui->optics();
	lab::OpticsFrames fresh(x0, y0, w, h, 16.0, 2, single);
	for (int f = 0; f < 80; ++f) {
		fresh.frame(last);
	}
	double worst_on = 0.0, worst_off = 0.0;
	int wx = 0, wy = 0;
	for (int y = y0; y < y0 + 2 * h; y += 2) {
		for (int x = x0; x < x0 + 2 * w; x += 2) {
			double a[3], b[3], c[3];
			on.colour(last, x, y, a);
			off.colour(last, x, y, b);
			fresh.colour(last, x, y, c);
			const double da = std::fabs(a[0] - c[0]) / std::max(c[0], 1e-6), db = std::fabs(b[0] - c[0]) / std::max(c[0], 1e-6);
			if (da > worst_on) {
				worst_on = da;
				wx = x;
				wy = y;
			}
			worst_off = std::max(worst_off, db);
		}
	}
	std::printf("play: on vs fresh %.4f (relative) at (%d,%d); off vs fresh %.4f\n", worst_on, wx, wy, worst_off);
}

TEST_CASE("routes: a colour that flickers while the pixels still take their corrections, printed where LAB_ROUTES_FLICKER is set (Stage 170)") {
	if (std::getenv("LAB_ROUTES_FLICKER") == nullptr) {
		return;
	}
	for (const char *where : { "rest", "settled" }) {
		const Rest r = std::string(where) == "rest" ? at_rest("rest", 1) : at_rest("settled", 1, "data/plays/tubes.json");
		const int w = (r.x1 - r.x0) / STEP + 2, h = (r.y1 - r.y0) / STEP + 2;
		const int x = r.x0 - r.x0 % STEP + STEP / 2, y = r.y0 - r.y0 % STEP + STEP / 2;
		lab::OpticsFrames a(x, y, w, h, 16.0, STEP), b(x, y, w, h, 16.0, STEP), fresh(x, y, w, h, 16.0, STEP);
		b.routes(false);
		lab::OpticsScene now = r.scene;
		for (int f = 0; f < 60; ++f) {
			now = darker(r.scene, r.body, 1.0f + 0.3f * static_cast<float>(f % 2));
			now.table[static_cast<size_t>(lab::optics_layout::HEADER_VECS + r.body * lab::optics_layout::BODY_VECS + lab::optics_layout::IDS) * 4 + 1] += static_cast<float>(f);
			a.frame(now);
			b.frame(now);
		}
		for (int f = 0; f < 64; ++f) {
			fresh.frame(now);
		}
		const Apart ra = apart(a, fresh, now, r), rb = apart(b, fresh, now, r);
		std::printf("%s flicker: routed worst %.2f mean %.3f >8 %lld; as light worst %.2f mean %.3f >8 %lld\n", where, ra.worst, ra.mean, static_cast<long long>(ra.visible), rb.worst, rb.mean, static_cast<long long>(rb.visible));
	}
}

TEST_CASE("routes: what a paused scene changes frame by frame, printed where LAB_ROUTES_PAUSED is set (Stage 170)") {
	if (std::getenv("LAB_ROUTES_PAUSED") == nullptr) {
		return;
	}
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE(ui != nullptr);
	lab::Play play;
	REQUIRE(lab::Play::read(read("data/plays/boiling.json"), play, why));
	for (int i = 0; i < 200000 && play.next(*ui); ++i) {
		ui->frame(1.0 / 120.0);
		if (play.mark() == "boiling") {
			break;
		}
	}
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui->locate("pause", x, y));
	ui->pointer(x, y, true, 0);
	ui->pointer(x, y, false, 0);
	for (int i = 0; i < 3; ++i) {
		ui->frame(1.0 / 120.0);
	}
	lab::OpticsScene last = ui->optics();
	namespace L = lab::optics_layout;
	for (int f = 0; f < 4; ++f) {
		ui->frame(1.0 / 120.0);
		const lab::OpticsScene &now = ui->optics();
		int table = 0, rows = 0, shapes = 0;
		std::string where;
		for (size_t i = 0; i < std::min(now.table.size(), last.table.size()); ++i) {
			if (now.table[i] != last.table[i]) {
				++table;
				if (where.size() < 400) {
					const long v = static_cast<long>(i / 4);
					where += " t" + std::to_string(i) + (v >= L::HEADER_VECS ? "(body " + std::to_string((v - L::HEADER_VECS) / L::BODY_VECS) + " vec " + std::to_string((v - L::HEADER_VECS) % L::BODY_VECS) + ")" : "");
				}
			}
		}
		for (size_t i = 0; i < std::min(now.rows.size(), last.rows.size()); ++i) {
			rows += now.rows[i] != last.rows[i] ? 1 : 0;
		}
		for (size_t i = 0; i < std::min(now.shapes.size(), last.shapes.size()); ++i) {
			if (now.shapes[i] != last.shapes[i]) {
				++shapes;
				if (where.size() < 800) {
					where += " s" + std::to_string(i) + "(body " + std::to_string(i / 4 / L::SHAPE_BLOCK) + " vec " + std::to_string(i / 4 % L::SHAPE_BLOCK) + ")";
				}
			}
		}
		std::printf("paused frame %d: table %d, rows %d, shapes %d:%s\n", f, table, rows, shapes, where.c_str());
		last = now;
	}
}

TEST_CASE("routes: what a play's frames move of what lies in its vessels, printed where LAB_ROUTES_LIES is set (Stage 170)") {
	if (std::getenv("LAB_ROUTES_LIES") == nullptr) {
		return;
	}
	namespace L = lab::optics_layout;
	for (const auto &[file, mark] : std::vector<std::pair<const char *, const char *>>{ { "data/plays/tubes.json", "settled" }, { "data/plays/cost.json", "stir" } }) {
		std::string why;
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
		REQUIRE(ui != nullptr);
		REQUIRE(ui->experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read("data/" + path); }));
		lab::Play play;
		REQUIRE(lab::Play::read(read(file), play, why));
		lab::OpticsScene last;
		int seen = 0;
		std::map<int, std::array<double, 4>> most; // body -> the most a frame moved: level, vortex depth, surface, frames it moved
		for (int i = 0; i < 20000 && play.next(*ui); ++i) {
			ui->frame(1.0 / 120.0);
			if (play.mark() != mark) {
				continue;
			}
			const lab::OpticsScene &now = ui->optics();
			if (++seen > 1 && now.shapes_exact.size() == last.shapes_exact.size()) {
				for (int b = 0; b < static_cast<int>(now.table[0]); ++b) {
					const double *a = &now.shapes_exact[static_cast<size_t>(b) * L::SHAPE_BLOCK * 4], *w = &last.shapes_exact[static_cast<size_t>(b) * L::SHAPE_BLOCK * 4];
					if (!(a[2] > 0.5)) {
						continue;
					}
					double surface = 0.0;
					for (int k = 0; k < 12; ++k) {
						surface = std::max(surface, std::fabs(a[L::SURFACE_LIE + k] - w[L::SURFACE_LIE + k]));
					}
					auto &m = most[b];
					m[0] = std::max(m[0], std::fabs(a[15] - w[15]));
					m[1] = std::max(m[1], std::fabs(a[16] - w[16]));
					m[2] = std::max(m[2], surface);
					m[3] += (a[15] != w[15] || a[16] != w[16] || surface > 0.0) ? 1 : 0;
				}
			}
			last = now;
			if (seen >= 240) {
				break;
			}
		}
		for (const auto &[b, m] : most) {
			if (m[3] > 0) {
				const float cm = last.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::FORM) * 4 + 1];
				std::printf("%s %s body %d: moved at %.0f of %d frames; the most a frame: level %.3g cm, vortex %.3g cm, surface %.3g cm (%.3g pixels a cm)\n", file, mark, b, m[3], seen, m[0], m[1], m[2], static_cast<double>(cm));
			}
		}
	}
}
