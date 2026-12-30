// What re-keys Le Chatelier's bath seen close (Stage 248; GAME_SPEC §12.3; the roadmap's T-GPU-4). On the GPU, at
// some frames of the close mark, the lean pass leaves some 25,000 pixels and the full pass traces their beams again
// (some 38 ms). A pixel's beams are traced again when the shape tag of a body it looks through changes, or what lies
// in one changes on rows its rays pass. Here the scene is made frame by frame through the same play, and each frame
// a body's tags changed in is printed with the inputs of the tag that moved. A study, printed where LAB_REKEY_STUDY
// is set (LAB_REKEY_FRAMES: the frames studied).
#include "lab/governor.hpp"
#include "lab/optics_print.hpp"
#include "lab/optics_scene.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <limits>
#include <map>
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

int env_int(const char *name, int otherwise) {
	const char *v = std::getenv(name);
	return v != nullptr ? std::atoi(v) : otherwise;
}

namespace L = lab::optics_layout;

// the most any of a run of floats moved, and where
template <typename T> std::pair<double, int> moved(const T *a, const T *b, int n) {
	double most = 0.0;
	int at = -1;
	for (int i = 0; i < n; ++i) {
		const double d = std::fabs(static_cast<double>(a[i]) - static_cast<double>(b[i]));
		if (d > most) {
			most = d;
			at = i;
		}
	}
	return { most, at };
}

} // namespace

TEST_CASE("rekey: what changes the tags of Le Chatelier's bath seen close, printed where LAB_REKEY_STUDY is set (Stage 248)") {
	if (std::getenv("LAB_REKEY_STUDY") == nullptr) {
		return;
	}
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view(); // (Stage 290) the bench whole, as this test reads the screen (an experiment opens fitted)
	REQUIRE_MESSAGE(ui->experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read("data/" + path); }), why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/tubes.json"), play, why), why);
	for (int i = 0; i < 6000 && play.next(*ui) && play.mark() != "close"; ++i) {
		ui->frame(1.0 / 120.0);
	}
	REQUIRE(play.mark() == "close");
	for (int i = 0; i < 120 && ui->view_moving(); ++i) {
		play.next(*ui);
		ui->frame(1.0 / 120.0);
	}
	lab::OpticsScene was = ui->optics();
	const int frames = env_int("LAB_REKEY_FRAMES", 360);
	// (LAB_REKEY_PIXELS=step) the frames themselves over the rectangles' bounds, every step-th pixel: which are traced
	const int pixel_step = env_int("LAB_REKEY_PIXELS", 0);
	std::unique_ptr<lab::OpticsFrames> pixels;
	std::vector<lab::OpticsPixelWork> work;
	int x0 = 1920, y0 = 1080, x1 = 0, y1 = 0;
	if (pixel_step > 0) {
		for (size_t i = 0; i + 3 < was.rectangles.size(); i += 4) {
			x0 = std::min(x0, std::max(0, static_cast<int>(was.rectangles[i])));
			y0 = std::min(y0, std::max(0, static_cast<int>(was.rectangles[i + 1])));
			x1 = std::max(x1, std::min(1920, static_cast<int>(was.rectangles[i + 2])));
			y1 = std::max(y1, std::min(1080, static_cast<int>(was.rectangles[i + 3])));
		}
		std::printf("rekey: the rectangles' bounds (%d, %d) to (%d, %d), every %d-th pixel\n", x0, y0, x1, y1, pixel_step);
		pixels = std::make_unique<lab::OpticsFrames>(x0, y0, (x1 - x0) / pixel_step, (y1 - y0) / pixel_step, 16.0, pixel_step);
		pixels->split(true);
		pixels->ray_points(lab::Governor::FLOOR);
		pixels->study(&work);
		for (int f = 0; f < 8; ++f) {
			pixels->frame(was);
		}
	}
	const size_t block = static_cast<size_t>(L::SHAPE_BLOCK) * 4, row = static_cast<size_t>(L::ROW), set_rows = static_cast<size_t>(L::ROWS_PER_SET) * row;
	std::map<std::string, int> causes; // what moved, over the frames a shape tag moved in
	int shape_frames = 0, content_frames = 0, behind_frames = 0;
	for (int f = 0; f < frames; ++f) {
		if (play.next(*ui)) {
			ui->frame(1.0 / 120.0);
		} else {
			ui->frame(1.0 / 120.0);
		}
		const lab::OpticsScene now = ui->optics();
		const int count = static_cast<int>(now.table[0]);
		if (count != static_cast<int>(was.table[0]) || now.lies.size() != was.lies.size()) {
			std::printf("rekey: frame %d: the bodies changed (%d to %d)\n", f, static_cast<int>(was.table[0]), count);
			was = now;
			continue;
		}
		bool shape = false, content = false, behind = false;
		for (int b = 0; b < count; ++b) {
			const double *ln = &now.lies[static_cast<size_t>(b) * block], *lw = &was.lies[static_cast<size_t>(b) * block];
			const size_t at = static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS) * 4;
			const bool s = ln[28] != lw[28], bh = ln[29] != lw[29], c = ln[30] != lw[30] || ln[31] != lw[31];
			shape = shape || s;
			behind = behind || bh;
			content = content || c;
			if (!s && !bh && !c) {
				continue;
			}
			std::string what;
			const auto note = [&](const char *name, std::pair<double, int> m) {
				if (m.first > 0.0) {
					char text[96];
					std::snprintf(text, sizeof text, " %s[%d] %.3g", name, m.second, m.first);
					what += text;
					++causes[std::string(s ? "shape:" : c ? "content:" : "behind:") + name];
				}
			};
			note("rect", moved(&now.table[at + L::RECT * 4], &was.table[at + L::RECT * 4], 4));
			note("form", moved(&now.table[at + L::FORM * 4], &was.table[at + L::FORM * 4], 4));
			note("more", moved(&now.table[at + L::MORE * 4], &was.table[at + L::MORE * 4], 4));
			note("refract", moved(&now.table[at + L::REFRACT * 4], &was.table[at + L::REFRACT * 4], 4));
			const size_t set = static_cast<size_t>(now.table[at + L::SET * 4]);
			if ((set + 1) * set_rows <= now.rows.size() && (set + 1) * set_rows <= was.rows.size()) {
				note("liquid_index", moved(&now.rows[(set * L::ROWS_PER_SET + L::LIQUID_INDEX_ROW) * row], &was.rows[(set * L::ROWS_PER_SET + L::LIQUID_INDEX_ROW) * row], static_cast<int>(row)));
				note("wall_index", moved(&now.rows[(set * L::ROWS_PER_SET + L::WALL_INDEX_ROW) * row], &was.rows[(set * L::ROWS_PER_SET + L::WALL_INDEX_ROW) * row], static_cast<int>(row)));
				note("liquid_k", moved(&now.rows[(set * L::ROWS_PER_SET + L::LIQUID_K_ROW) * row], &was.rows[(set * L::ROWS_PER_SET + L::LIQUID_K_ROW) * row], static_cast<int>(row)));
			}
			note("lie", moved(ln + 2, lw + 2, 26));
			note("depth", moved(ln + L::DEPTH_LIE, lw + L::DEPTH_LIE, 2));
			note("strata", moved(ln + L::STRATA_LIE, lw + L::STRATA_LIE, 4));
			note("surface", moved(ln + L::SURFACE_LIE, lw + L::SURFACE_LIE, 12));
			note("lying", moved(ln + 14, lw + 14, 14));
			note("level_row", moved(&now.table[at + L::FORM * 4 + 2], &was.table[at + L::FORM * 4 + 2], 1));
			note("heap", moved(&now.table[at + L::FORM * 4 + 3], &was.table[at + L::FORM * 4 + 3], 1));
			note("heap_more", moved(&now.table[at + L::MORE * 4 + 2], &was.table[at + L::MORE * 4 + 2], 1));
			if (c) {
				char zone[96];
				std::snprintf(zone, sizeof zone, " zone rows %.1f..%.1f (behind, packed: %.0f, %.0f)", ln[32], ln[33], ln[36], ln[37]);
				what += zone;
			}
			if (f < 60 || s || c) {
				std::printf("rekey: frame %3d body %2d (form %.0f, set %zu)%s%s%s:%s\n", f, b, static_cast<double>(now.table[at + L::FORM * 4]), set, s ? " shape" : "",
						bh ? " behind" : "", c ? " content" : "", what.empty() ? " (nothing of these)" : what.c_str());
			}
		}
		if (pixels) {
			pixels->frame(now);
			int traced = 0, bins[28] = {};
			for (const lab::OpticsPixelWork &w : work) {
				if (w.traced) {
					++traced;
					++bins[std::clamp((w.y - y0) * 28 / std::max(1, y1 - y0), 0, 27)];
				}
			}
			std::printf("rekey: frame %3d%s: %lld read, %lld lean, %zu full, %d traced (x%d); by row from %d:", f, content ? " (content)" : "", static_cast<long long>(pixels->read()),
					static_cast<long long>(pixels->lean()), work.size(), traced, pixel_step * pixel_step, y0);
			for (const int n : bins) {
				std::printf(" %d", n);
			}
			std::printf("\n");
			if (traced > 0) {
				// why each traced pixel's record was not held, and a few of them
				int whys[8] = {};
				int shown = 0;
				for (const lab::OpticsPixelWork &w : work) {
					if (!w.traced) {
						continue;
					}
					++whys[std::clamp(w.keep, 0, 7)];
					if (shown < 10 && (w.y < static_cast<int>(w.keep_span[2]) - 40 || w.y > static_cast<int>(w.keep_span[3]) + 40) && (shown < 5 || w.y > 800)) {
						++shown;
						std::printf("rekey:   (%d, %d) why %d, its rays' rows %.1f..%.1f, changed %.1f..%.1f\n", w.x, w.y, w.keep, w.keep_span[0], w.keep_span[1], w.keep_span[2], w.keep_span[3]);
					}
				}
				// the traced pixels' time: what a GPU lane each would run alone
				std::vector<double> us;
				double all_us = 0.0;
				for (const lab::OpticsPixelWork &w : work) {
					if (w.traced) {
						us.push_back(w.us);
						all_us += w.us;
					}
				}
				std::sort(us.begin(), us.end(), [](double a, double b) { return a > b; });
				// what they did, summed: rays followed, walls found afresh, the tracer's work (bodies tried, meetings, quadrics,
				// tori, quartics, roots, past 8, every meeting); and the same for the pixels stepped in full and not traced
				for (int t = 1; t >= 0; --t) {
					int64_t n = 0, rays = 0, walls = 0, work_sum[8] = {};
					double t_us = 0.0;
					for (const lab::OpticsPixelWork &w : work) {
						if (w.traced != (t == 1)) {
							continue;
						}
						++n;
						rays += w.rays;
						walls += w.walls;
						t_us += w.us;
						for (int k = 0; k < 8; ++k) {
							work_sum[k] += w.work[k];
						}
					}
					if (n > 0) {
						std::printf("rekey:   %s %lld px: a pixel %.0f us, %.1f rays, %.1f walls; work", t == 1 ? "traced" : "full, not traced", static_cast<long long>(n), t_us / static_cast<double>(n),
								static_cast<double>(rays) / static_cast<double>(n), static_cast<double>(walls) / static_cast<double>(n));
						for (int k = 1; k < 8; ++k) {
							std::printf(" %.0f", static_cast<double>(work_sum[k]) / static_cast<double>(n));
						}
						std::printf("\n");
					}
				}
				std::printf("rekey:   traced: %.0f us in all; the slowest %.0f, %.0f, %.0f us; the 10th %.0f, the 100th %.0f\n", all_us, us[0], us.size() > 1 ? us[1] : 0.0,
						us.size() > 2 ? us[2] : 0.0, us.size() > 9 ? us[9] : 0.0, us.size() > 99 ? us[99] : 0.0);
				std::printf("rekey:   why (held, shape, not as it was, rows passed, branch colour, none, none fit, held at a change):");
				for (const int n : whys) {
					std::printf(" %d", n);
				}
				std::printf("\n");
			}
		}
		shape_frames += shape ? 1 : 0;
		behind_frames += behind ? 1 : 0;
		content_frames += content ? 1 : 0;
		was = now;
	}
	std::printf("rekey: of %d frames, a shape tag moved in %d, a behind signature in %d, a content tag in %d\n", frames, shape_frames, behind_frames, content_frames);
	for (const auto &[name, n] : causes) {
		std::printf("rekey:   %-24s moved %d times\n", name.c_str(), n);
	}
	CHECK(frames > 0);
}

TEST_CASE("rekey: at a change of what lies in a tube of Le Chatelier's bath seen close, only the pixels whose rays pass its rows, or whose later branch met it (Stage 281), are traced again (Stage 248)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view(); // (Stage 290) the bench whole, as this test reads the screen (an experiment opens fitted)
	REQUIRE_MESSAGE(ui->experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read("data/" + path); }), why);
	// (Stage 253) the screen's clock the frames' own: when the view is quiet (the play's rest) is then a count of frames, and
	// the lab's steps fall in the same frames at every run (on the machine's clock, a run under load met the bath's
	// changes in fewer of its frames)
	double now_ms = 0.0;
	ui->set_clock([&] { return now_ms; });
	const auto frame = [&] {
		ui->frame(1.0 / 120.0);
		now_ms += 1000.0 / 120.0;
	};
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/tubes.json"), play, why), why);
	for (int i = 0; i < 6000 && play.next(*ui) && play.mark() != "close"; ++i) {
		frame();
	}
	REQUIRE(play.mark() == "close");
	for (int i = 0; i < 120 && ui->view_moving(); ++i) {
		play.next(*ui);
		frame();
	}
	lab::OpticsScene scene = ui->optics();
	int x0 = 1920, y0 = 1080, x1 = 0, y1 = 0;
	for (size_t i = 0; i + 3 < scene.rectangles.size(); i += 4) {
		x0 = std::min(x0, std::max(0, static_cast<int>(scene.rectangles[i])));
		y0 = std::min(y0, std::max(0, static_cast<int>(scene.rectangles[i + 1])));
		x1 = std::max(x1, std::min(1920, static_cast<int>(scene.rectangles[i + 2])));
		y1 = std::max(y1, std::min(1080, static_cast<int>(scene.rectangles[i + 3])));
	}
	constexpr int STEP = 8;
	lab::OpticsFrames frames(x0, y0, (x1 - x0) / STEP, (y1 - y0) / STEP, 16.0, STEP);
	frames.split(true);
	frames.ray_points(lab::Governor::FLOOR);
	std::vector<lab::OpticsPixelWork> work;
	frames.study(&work);
	// (Stage 1756, the floor) the bodies each pixel's rays met, from the first frame (every pixel traced): a change of what lies in
	// a body must trace at least the pixels whose rays met it; the least any span could trace, told beside what is traced
	std::map<std::pair<int, int>, std::vector<double>> met_by;
	for (int f = 0; f < 8; ++f) {
		frames.frame(scene);
		if (f == 0) {
			for (const lab::OpticsPixelWork &w : work) {
				met_by[{w.x, w.y}] = w.bodies;
			}
		}
	}
	// (Stage 441) the tubes' dew too is drawn anew once its change can be seen, and turns every ray through it: those frames
	// are its own, not a change of what lies in a tube, and few
	const auto coats_of = [](const lab::OpticsScene &of) {
		namespace L = lab::optics_layout;
		std::vector<float> looks;
		for (int b = 0; b < static_cast<int>(of.table[0]); ++b) {
			const size_t at = static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS) * 4, form = at + static_cast<size_t>(L::FORM) * 4;
			if (of.table[form] == 4.0f && of.table[form + 3] < -1.5f) {
				looks.push_back(of.table[at + static_cast<size_t>(L::IDS) * 4 + 1]);
			}
		}
		return looks;
	};
	std::vector<float> coats = coats_of(scene);
	// (Stage 568) and the bath's level: every ray through the rows its surface hangs over is traced again when it is drawn anew, some every
	// 120 frames, on main as here. Not a change of what lies in a tube: this case's first two were those before Stage 568, which now
	// traces none for them
	const auto bath_of = [](const lab::OpticsScene &of) {
		namespace L = lab::optics_layout;
		std::vector<double> levels;
		for (int b = 0; b < static_cast<int>(of.table[0]); ++b) {
			const size_t at = static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS) * 4;
			const double *lie = &of.lies[static_cast<size_t>(b * L::SHAPE_BLOCK) * 4];
			if (of.table[at + static_cast<size_t>(L::FORM) * 4] == 0.0f && lie[14] > 0.5 && of.table[at + 3] < 3.0f * of.table[at + 2]) {
				levels.push_back(lie[15]);
			}
		}
		return levels;
	};
	std::vector<double> bath = bath_of(scene);
	// (Stage 1350) which bodies' contents changed at a frame (their content tag now, lie 30, not the one before, lie 31): the
	// bath's own (a body bath_of reads a level of), or a tube's (any other)
	const auto changed_of = [](const lab::OpticsScene &of, bool &in_bath, bool &in_tube) {
		namespace L = lab::optics_layout;
		for (int b = 0; b < static_cast<int>(of.table[0]); ++b) {
			const size_t at = static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS) * 4;
			const double *lie = &of.lies[static_cast<size_t>(b * L::SHAPE_BLOCK) * 4];
			if (lie[30] == lie[31]) {
				continue;
			}
			const bool bath_body = of.table[at + static_cast<size_t>(L::FORM) * 4] == 0.0f && lie[14] > 0.5 && of.table[at + 3] < 3.0f * of.table[at + 2];
			(bath_body ? in_bath : in_tube) = true;
		}
	};
	int changes = 0, of_coats = 0, of_bath = 0, watched = 0;
	bool met_bath = false, met_tube = false;
	int64_t read_at_changes = 0, traced_at_changes = 0, beside = 0, guarded = 0;
	// (Stage 496: what drifts is drawn anew once it has moved visibly, not at every step: 40 frames met none here, where they
	// met a change every third; 1,200 frames at most, the play left at its close view.) (Stage 1350, the user 2026-12-25: "fix
	// the span now") the frames watched are decided by what happens in them, never by what they cost: until a change of what
	// lies in a tube and a change of the bath's own contents have both been met, each at least once, as on main before Stage
	// 946's walls (there the first two changes were those two). Before, the first two changes of any kind: a timeline moved a
	// little (a wall's heat) brought two tubes' changes instead, and the share judged which changes came, not the rekey.
	// OWED (backlog, TDD 1350 "B"; the ledger, 2027-01-05): a tube's change alone is dearer than this case's ceiling, and
	// passes 8 % only by the average with the bath's. Stage 1756 keeps the columns too (a ray that passes the rows beside the
	// tube, not across it, goes as it went): a tube's change from 845-1,210 traced to 585-1,030, but alone still 8.8 to 13.9 %
	// of the pixels read, as a beam's box takes in its rays across the whole bath. Each change is told alone below, so the
	// average is never read as the whole of it; two changes in one frame are told as two.
	int64_t dearest_traced = 0, dearest_read = 1;
	for (int f = 0; f < 1200 && !(met_bath && met_tube); ++f) {
		frame();
		scene = ui->optics();
		frames.frame(scene);
		++watched;
		if (std::vector<float> now = coats_of(scene); now != coats) {
			coats = std::move(now);
			++of_coats;
			continue;
		}
		if (std::vector<double> now = bath_of(scene); now != bath) {
			bath = std::move(now);
			++of_bath;
			continue;
		}
		int64_t traced = 0;
		for (const lab::OpticsPixelWork &w : work) {
			if (w.traced) {
				++traced;
				// traced again because its rays pass the rows that changed (their rows with a row and a quarter of their
				// own spread beside, as the source holds them), never for a change it does not look through; or (Stage 281)
				// because the light of a body its later branch met past the next one moved (its guard: a tube's contents
				// move its light)
				// (Stage 1756) and the columns that changed, as the rows
				const double spread = 1.0 + 0.25 * std::max(w.keep_span[1] - w.keep_span[0], 0.0);
				const double across = 1.0 + 0.25 * std::max(w.keep_span[5] - w.keep_span[4], 0.0);
				const bool rows = w.keep_span[1] + spread >= w.keep_span[2] && w.keep_span[0] - spread <= w.keep_span[3];
				const bool columns = w.keep_span[5] + across >= w.keep_span[6] && w.keep_span[4] - across <= w.keep_span[7];
				guarded += w.keep == 4 ? 1 : 0;
				beside += w.keep == 4 || (w.keep == 3 && rows && columns) ? 0 : 1;
			}
		}
		if (traced > 0) {
			++changes;
			const int64_t read = frames.read();
			read_at_changes += read;
			traced_at_changes += traced;
			bool bath_now = false, tube_now = false;
			changed_of(scene, bath_now, tube_now);
			met_bath = met_bath || bath_now;
			met_tube = met_tube || tube_now;
			int tubes = 0;
			for (int b = 0; b < static_cast<int>(scene.table[0]); ++b) {
				const double *lie = &scene.lies[static_cast<size_t>(b * lab::optics_layout::SHAPE_BLOCK) * 4];
				tubes += lie[30] != lie[31] ? 1 : 0;
			}
			int64_t floor = 0;
			std::vector<int> changed_bodies;
			for (int b = 0; b < static_cast<int>(scene.table[0]); ++b) {
				const double *lie = &scene.lies[static_cast<size_t>(b * lab::optics_layout::SHAPE_BLOCK) * 4];
				if (lie[30] != lie[31]) {
					changed_bodies.push_back(b);
				}
			}
			// a pixel is in the floor when one of its rays crossed a changed body's depth within the rows its contents changed (lie
			// 32/33, a row beside) and within its rectangle's columns; met_body alone (any crossing of the body) told beside it
			int64_t met_any = 0, on_rows_any = 0;
			for (const auto &[at, bodies] : met_by) {
				bool any = false, in_rows = false, rows_only = false;
				for (size_t i = 0; i + 2 < bodies.size(); i += 3) {
					const int b = static_cast<int>(bodies[i]);
					if (std::find(changed_bodies.begin(), changed_bodies.end(), b) == changed_bodies.end()) {
						continue;
					}
					any = true;
					const double *lie = &scene.lies[static_cast<size_t>(b * lab::optics_layout::SHAPE_BLOCK) * 4];
					const float *r = &scene.table[static_cast<size_t>(lab::optics_layout::HEADER_VECS + b * lab::optics_layout::BODY_VECS + lab::optics_layout::RECT) * 4]; // (x, y, width, height)
					const bool on_rows = bodies[i + 1] >= lie[32] - 1.0 && bodies[i + 1] <= lie[33] + 1.0;
					rows_only = rows_only || on_rows;
					in_rows = in_rows || (on_rows && bodies[i + 2] >= r[0] - 1.0 && bodies[i + 2] <= r[0] + r[2] + 1.0);
				}
				met_any += any ? 1 : 0;
				on_rows_any += rows_only ? 1 : 0;
				floor += in_rows ? 1 : 0;
			}
			std::string which_changed;
			for (int b : changed_bodies) {
				const double *lie = &scene.lies[static_cast<size_t>(b * lab::optics_layout::SHAPE_BLOCK) * 4];
				const float *r = &scene.table[static_cast<size_t>(lab::optics_layout::HEADER_VECS + b * lab::optics_layout::BODY_VECS + lab::optics_layout::RECT) * 4]; // (x, y, width, height)
				which_changed += " " + std::to_string(b) + " (rows " + std::to_string(lie[32]) + ".." + std::to_string(lie[33]) + ", columns " + std::to_string(r[0]) + ".." + std::to_string(r[0] + r[2]) + ", form " + std::to_string(scene.table[static_cast<size_t>(lab::optics_layout::HEADER_VECS + b * lab::optics_layout::BODY_VECS + lab::optics_layout::FORM) * 4]) + ")";
			}
			MESSAGE("frame ", f, ": the floor (a ray crossed a changed body on its changed rows, of ", met_by.size(), " studied): ", floor, " (", 100.0 * static_cast<double>(floor) / static_cast<double>(std::max<int64_t>(read, 1)), " % of read); on its changed rows at any column: ", on_rows_any, "; met the body anywhere: ", met_any, "; changed:", which_changed);
			MESSAGE("frame ", f, ": ", traced, " traced of ", read, " read (", 100.0 * static_cast<double>(traced) / static_cast<double>(std::max<int64_t>(read, 1)), " %), the bath's change: ", bath_now, ", a tube's: ", tube_now, ", bodies changed: ", tubes);
			if (traced * dearest_read > dearest_traced * read) {
				dearest_traced = traced;
				dearest_read = read;
			}
		}
	}
	MESSAGE(changes, " frames with beams traced again: ", traced_at_changes, " traced of ", read_at_changes, " read (", guarded, " by their guard); ", of_coats, " of ", watched, " frames drew a coat anew, ", of_bath, " the bath's level; a tube's change met: ", met_tube, ", the bath's: ", met_bath);
	REQUIRE(changes >= 2);
	REQUIRE_MESSAGE(met_tube, "no change of what lies in a tube in 1,200 frames");
	REQUIRE_MESSAGE(met_bath, "no change of the bath's own contents in 1,200 frames");
	CHECK(of_coats * 10 <= watched + 10);
	// (Stage 221's main: some 17% of the pixels read, every beam whose rays part traced at every change; now some 4%; Stage
	// 1756: each change alone, above)
	MESSAGE("the dearest change: ", dearest_traced, " traced of ", dearest_read, " read");
	CHECK(traced_at_changes * 100 <= 8 * read_at_changes);
	CHECK(beside == 0);
}

TEST_CASE("rekey: each body's content tag before is its own as the scene before had it, where bodies of one thing share an id (thermometer's, Stage 347)") {
	// Bodies of one thing share its id (a thermometer's parts). Each found the first's tag as its own before, so its
	// content's tag before was never its own: every pixel through it was traced again at every step of the lab (all of
	// the thermometer's 21,152 a step, TDD 347). Here, through its census's play to its waiting, each body's tag before
	// (lie 31) is its own tag now as the scene before had it (lie 30), or the scene stood (both as they were).
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read("data/" + path); }), why);
	std::string text = read("data/plays/census.json");
	const size_t at = text.find("experiment:capillary");
	REQUIRE(at != std::string::npos);
	text.replace(at, std::string("experiment:capillary").size(), "experiment:thermometer");
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(text, play, why), why);
	constexpr double FRAME_S = 1.0 / 120.0;
	const size_t block = static_cast<size_t>(L::SHAPE_BLOCK) * 4;
	const auto id_of = [](const lab::OpticsScene &s, size_t b) { return s.table[(static_cast<size_t>(L::HEADER_VECS) + b * L::BODY_VECS + L::IDS) * 4]; };
	std::vector<double> lies_was;
	std::vector<float> ids_was;
	int compared = 0, shared = 0, waiting = 0;
	for (int i = 0; i < 20000 && waiting < 240 && play.next(*ui, FRAME_S); ++i) {
		ui->frame(FRAME_S);
		const lab::OpticsScene &scene = ui->optics();
		const size_t count = scene.lies.size() / block;
		std::vector<float> ids(count);
		for (size_t b = 0; b < count; ++b) {
			ids[b] = id_of(scene, b);
		}
		if (ids == ids_was) {
			for (size_t b = 0; b < count; ++b) {
				const double *now = &scene.lies[b * block], *was = &lies_was[b * block];
				if (!(now[2] > 0.5)) {
					continue;
				}
				shared += std::count(ids.begin(), ids.end(), ids[b]) > 1 ? 1 : 0;
				++compared;
				CHECK_MESSAGE((now[31] == was[30] || (now[30] == was[30] && now[31] == was[31])), "frame ", i, ", body ", b, ": its tag before ", now[31],
						", its own as the scene before had it ", was[30]);
			}
		}
		lies_was = scene.lies;
		ids_was = ids;
		waiting += play.mark() == "person: waiting" ? 1 : 0;
	}
	CHECK(waiting == 240);
	CHECK(compared > 1000);
	CHECK(shared > 1000); // (bodies of one thing, sharing an id, were compared)
}

TEST_CASE("rekey: a syringe's plunger is drawn where its scale reads to a 64th of a pixel's move: riding its gas as it warms, its shape's tag changes once a 64th, not at every step (Charles', Stage 347)") {
	// Charles' gas syringe in its warming bath: the plunger rides the gas, 1/400 of a pixel a step of the lab; its shape's
	// tag moved with it, and every pixel through it was traced again at every step (TDD 347: in a third of the waiting's
	// frames). Through the census's play to its waiting: the frames in which a body's shape tag changed, the bodies as
	// they were.
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read("data/" + path); }), why);
	std::string text = read("data/plays/census.json");
	const size_t at = text.find("experiment:capillary");
	REQUIRE(at != std::string::npos);
	text.replace(at, std::string("experiment:capillary").size(), "experiment:charles");
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(text, play, why), why);
	constexpr double FRAME_S = 1.0 / 120.0;
	const size_t block = static_cast<size_t>(L::SHAPE_BLOCK) * 4;
	std::vector<double> lies_was;
	int waiting = 0, compared = 0, changed = 0;
	for (int i = 0; i < 40000 && waiting < 600 && play.next(*ui, FRAME_S); ++i) {
		ui->frame(FRAME_S);
		if (play.mark() != "person: waiting") {
			lies_was.clear();
			continue;
		}
		++waiting;
		const lab::OpticsScene &scene = ui->optics();
		if (lies_was.size() == scene.lies.size()) {
			bool any = false;
			for (size_t k = 28; k < scene.lies.size(); k += block) {
				any = any || scene.lies[k] != lies_was[k];
			}
			++compared;
			changed += any ? 1 : 0;
		}
		lies_was = scene.lies;
	}
	CHECK(waiting == 600);
	MESSAGE("charles' waiting: a body's shape tag changed in " << changed << " of " << compared << " frames");
	CHECK(changed * 100 <= 10 * compared); // (214 of 599 before, 17 now)
}


TEST_CASE("rekey: a change behind a clear vessel's glass, of what its reflection may meet, traces again only the beams whose rays pass its rows, and the beams kept are the beams traced afresh (O12; thermometer's, Stage 347)") {
	// A clear vessel's first reflection walks the bodies of the other layers (Stage 109), and a change of what lies in
	// any of them was said to be on every row: a thermometer standing in a beaker of water, its column moving at every
	// step of the lab, had every pixel of the beaker traced again a step (TDD 347). A beam's rows are its reflections'
	// too (Stage 133): the change is on its own rows. Through the thermometer's waiting, O12 at every frame, and the
	// beams traced again a few of those read.
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read("data/" + path); }), why);
	std::string text = read("data/plays/census.json");
	const size_t at = text.find("experiment:capillary");
	REQUIRE(at != std::string::npos);
	text.replace(at, std::string("experiment:capillary").size(), "experiment:thermometer");
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(text, play, why), why);
	constexpr double FRAME_S = 1.0 / 120.0;
	constexpr int STEP = 8;
	lab::OpticsFrames kept(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP);
	int waiting = 0;
	int64_t traced = 0, read_pixels = 0, held_most = 0;
	for (int i = 0; i < 20000 && waiting < 120 && play.next(*ui, FRAME_S); ++i) {
		ui->frame(FRAME_S);
		if (play.mark() != "person: waiting") {
			continue;
		}
		const lab::OpticsScene &scene = ui->optics();
		kept.frame(scene);
		if (++waiting <= 20) {
			continue; // (its first frames settle what the frames before left)
		}
		traced += static_cast<int64_t>(kept.beams_traced());
		read_pixels += kept.read();
		int64_t held = 0;
		const std::string o12 = lab::check_O12(kept, scene, STEP / 2, STEP / 2, 1920, 1080, STEP, &held);
		CHECK_MESSAGE(o12 == "", "waiting frame " << waiting << ": " << o12);
		held_most = std::max(held_most, held);
		if (o12 != "") {
			break;
		}
	}
	CHECK(waiting == 120);
	CHECK(held_most > 250); // (a check that held nothing checked nothing)
	MESSAGE("thermometer's waiting: " << traced << " beams traced again of " << read_pixels << " pixels read");
	CHECK(traced * 100 <= 20 * read_pixels); // (33 % before, every pixel of the beaker a step; 14 % now)
}

TEST_CASE("rekey: a beam traced again whose rays come out as its record had them keeps its pixel's history: a thermometer's column creeping in its beaker restarts only the pixels whose rays meet it (thermometer's, Stage 377)") {
	// A change on rows a kept beam's rays pass traces it again (Stage 33), and a beam traced again started its pixel's
	// history again (Stage 77: its rays had moved, and what its corrections found was found along the old ones). A
	// thermometer's column creeping a 64th of a pixel at a time, in a beaker of water, traced again the beams of the
	// beaker's rows about its end and of the other beaker's (its reflections may meet it), most of whose rays come out
	// as they were: each started again and took its fresh points' corrections, the most corrections of any experiment's
	// waiting (TDD 347). Those whose rays and estimate came out as they were, their corrections having found less than
	// an eye sees, keep their histories now; through the waiting, fewer histories start again than beams are traced
	// again, and O12 holds at every 20th frame.
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read("data/" + path); }), why);
	std::string text = read("data/plays/census.json");
	const size_t at = text.find("experiment:capillary");
	REQUIRE(at != std::string::npos);
	text.replace(at, std::string("experiment:capillary").size(), "experiment:thermometer");
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(text, play, why), why);
	constexpr double FRAME_S = 1.0 / 120.0;
	constexpr int STEP = 8;
	lab::OpticsFrames kept(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP);
	int waiting = 0;
	int64_t traced = 0, restarted = 0, held_most = 0;
	for (int i = 0; i < 20000 && waiting < 240 && play.next(*ui, FRAME_S); ++i) {
		ui->frame(FRAME_S);
		if (play.mark() != "person: waiting") {
			continue;
		}
		const lab::OpticsScene &scene = ui->optics();
		kept.frame(scene);
		if (++waiting <= 20) {
			continue; // (its first frames settle what the frames before left)
		}
		traced += static_cast<int64_t>(kept.beams_traced());
		for (int y = STEP / 2; y < 1080; y += STEP) {
			for (int x = STEP / 2; x < 1920; x += STEP) {
				restarted += kept.restarted(x, y) ? 1 : 0;
			}
		}
		if (waiting % 20 == 0) {
			int64_t held = 0;
			const std::string o12 = lab::check_O12(kept, scene, STEP / 2, STEP / 2, 1920, 1080, STEP, &held);
			CHECK_MESSAGE(o12 == "", "waiting frame " << waiting << ": " << o12);
			held_most = std::max(held_most, held);
		}
	}
	CHECK(waiting == 240);
	CHECK(held_most > 250);
	MESSAGE("thermometer's waiting: " << restarted << " histories started again, " << traced << " beams traced again");
	CHECK(traced > 0); // (what is held to the rule: beams traced again, their histories)
	// (111 % before: 12,434 for 11,198 on Linux; 83 % with Stage 377, 9,346; 52 % with Stage 401, 5,830: its water's
	// surface, whose beams part, held through the change and read, keeps its histories by the same rule)
	CHECK(restarted * 100 <= 60 * traced);
}

TEST_CASE("rekey: a vessel's print is made once for its piece, not at every frame: a titration's burette composed frame after frame (redox titration's, Stage 401)") {
	// Composing a frame made every graduated vessel's print again (Stage 345): a burette's fifty marks and their numbers,
	// most of composing a titration's frame (redox titration's 0.8 ms a frame to 3 to 4 on the runners, TDD 401 §5). Each
	// piece's print is made once for its scale now: through 240 frames of a person titrating, composed at every frame,
	// no print is made after the first frame's
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read("data/" + path); }), why);
	std::string text = read("data/plays/census.json");
	const size_t at = text.find("experiment:capillary");
	REQUIRE(at != std::string::npos);
	text.replace(at, std::string("experiment:capillary").size(), "experiment:redox_titration");
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(text, play, why), why);
	int64_t first = -1;
	int person = 0;
	for (int i = 0; i < 20000 && person < 240 && play.next(*ui, 1.0 / 120.0); ++i) {
		ui->frame(1.0 / 120.0);
		(void)ui->optics();
		if (play.mark().rfind("person", 0) != 0) {
			continue;
		}
		if (++person == 1) {
			first = lab::print::strokes_made();
		}
	}
	REQUIRE(person == 240);
	CHECK(first > 0); // (its burette's print, and its flask's, made)
	MESSAGE("prints made by the first person's frame: " << first << "; through the 240 after: " << lab::print::strokes_made() - first);
	CHECK(lab::print::strokes_made() == first);
}

TEST_CASE("rekey: a body whose long-wave rows alone moved keeps its tags where nothing reads the long wave, and moves them in the infrared view (ammine's, Stage 422)") {
	// Ammine's flasks' long-wave rows drift at every step of its waiting (what the liquid holds, by a ten-thousandth):
	// with neither the infrared view nor a thermal camera in the scene, nothing reads them, and a body's signature (IDS y)
	// and its light's tag (BUBBLES_DRAWN w) leave them out; in the infrared view they are in, as before. Through the play's
	// first 240 frames of waiting, a body is taken where its own set's visible rows, its block (but its tags) and its lie
	// (but its tags before and now) are as the frame before had them, and its set's long-wave rows are not.
	const auto played = [&](bool infrared, int &long_wave_only, int &tags_kept) {
		std::string why;
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		REQUIRE_MESSAGE(ui->experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read("data/" + path); }), why);
		std::string text = read("data/plays/census.json");
		const size_t at = text.find("experiment:capillary");
		REQUIRE(at != std::string::npos);
		text.replace(at, std::string("experiment:capillary").size(), "experiment:ammine");
		lab::Play play;
		REQUIRE_MESSAGE(lab::Play::read(text, play, why), why);
		ui->set_infrared(infrared);
		constexpr double FRAME_S = 1.0 / 120.0;
		const size_t block = static_cast<size_t>(L::SHAPE_BLOCK) * 4, set_rows = static_cast<size_t>(L::ROWS_PER_SET * L::ROW), set_lw = static_cast<size_t>(L::ROWS_PER_SET * L::LWIR_ROW);
		lab::OpticsScene was;
		bool have_was = false;
		int waiting = 0;
		for (int i = 0; i < 40000 && waiting < 240 && play.next(*ui, FRAME_S); ++i) {
			ui->frame(FRAME_S);
			const lab::OpticsScene &scene = ui->optics();
			const bool now_waiting = play.mark() == "person: waiting";
			if (now_waiting && have_was && scene.lies.size() == was.lies.size()) {
				const size_t count = scene.lies.size() / block, lw = static_cast<size_t>(scene.table[3]), lw_was = static_cast<size_t>(was.table[3]);
				for (size_t b = 0; b < count; ++b) {
					const size_t vec = (static_cast<size_t>(L::HEADER_VECS) + b * L::BODY_VECS) * 4;
					const auto at_vec = [&](const lab::OpticsScene &s, int v, int part) { return s.table[vec + static_cast<size_t>(v) * 4 + static_cast<size_t>(part)]; };
					bool same = scene.lies[b * block + 2] > 0.5 && !(scene.lies[b * block + L::STRATA_LIE] > 0.5); // (a vessel's contents given, no strata)
					for (int v = 0; same && v < L::BODY_VECS; ++v) {
						for (int part = 0; same && part < 4; ++part) {
							const bool tag = (v == L::IDS && part == 1) || (v == L::BUBBLES_DRAWN && part == 3);
							same = tag || at_vec(scene, v, part) == at_vec(was, v, part);
						}
					}
					for (size_t k = 0; same && k < block; ++k) {
						same = k == 30 || k == 31 || scene.lies[b * block + k] == was.lies[b * block + k];
					}
					if (!same) {
						continue;
					}
					const size_t set = static_cast<size_t>(at_vec(scene, L::SET, 0));
					if ((set + 1) * set_rows > lw || (set + 1) * set_rows > lw_was || lw + (set + 1) * set_lw > scene.rows.size() || lw_was + (set + 1) * set_lw > was.rows.size()) {
						continue;
					}
					const auto from = [](const std::vector<float> &v, size_t i) { return v.begin() + static_cast<std::ptrdiff_t>(i); };
					const bool visible_same = std::equal(from(scene.rows, set * set_rows), from(scene.rows, (set + 1) * set_rows), from(was.rows, set * set_rows));
					const bool long_wave_same = std::equal(from(scene.rows, lw + set * set_lw), from(scene.rows, lw + (set + 1) * set_lw), from(was.rows, lw_was + set * set_lw));
					if (visible_same && !long_wave_same) {
						++long_wave_only;
						tags_kept += at_vec(scene, L::IDS, 1) == at_vec(was, L::IDS, 1) && at_vec(scene, L::BUBBLES_DRAWN, 3) == at_vec(was, L::BUBBLES_DRAWN, 3) ? 1 : 0;
					}
				}
			}
			was = scene;
			have_was = true;
			waiting += now_waiting ? 1 : 0;
		}
		CHECK(waiting == 240);
	};
	int off = 0, off_kept = 0, on = 0, on_kept = 0;
	played(false, off, off_kept);
	played(true, on, on_kept);
	MESSAGE("bodies whose long-wave rows alone moved: " << off << " (tags kept " << off_kept << "); in the infrared view " << on << " (tags kept " << on_kept << ")");
	CHECK(off > 100);
	CHECK(off_kept == off);
	CHECK(on > 100);
	CHECK(on_kept == 0);
}

TEST_CASE("rekey: a dissolving heap is drawn as it was until it has moved a 64th of a pixel: its vessel's content tag changes once a 64th, not at every step (fizz's, Stage 431)") {
	// Fizz's malachite heap dissolves in its acid by some 1/800 of a pixel a step, drawn to a 1,024th (Stage 347): its
	// flask's content tag changed at every step of the waiting, and every beam whose rays pass its rows, from the flask's
	// floor to the heap's top, was traced again (TDD 431: 65 sampled pixels a frame). Now it is drawn as it was until it
	// has moved a 64th of a pixel. Through the census's play to its waiting: the frames in which the heap's drawn height
	// or foot changed, each such change at least a 64th, and the frames its flask's content tag changed.
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read("data/" + path); }), why);
	std::string text = read("data/plays/census.json");
	const size_t at = text.find("experiment:capillary");
	REQUIRE(at != std::string::npos);
	text.replace(at, std::string("experiment:capillary").size(), "experiment:fizz");
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(text, play, why), why);
	constexpr double FRAME_S = 1.0 / 120.0;
	const size_t block = static_cast<size_t>(L::SHAPE_BLOCK) * 4;
	float height_was = -1.0f, foot_was = -1.0f;
	double tag_was = 0.0;
	int waiting = 0, compared = 0, moved = 0, small = 0, tagged = 0;
	for (int i = 0; i < 40000 && waiting < 600 && play.next(*ui, FRAME_S); ++i) {
		ui->frame(FRAME_S);
		if (play.mark() != "person: waiting") {
			continue;
		}
		++waiting;
		const lab::OpticsScene &scene = ui->optics();
		int heap = -1;
		for (size_t b = 0; b < scene.heaped.size() && heap < 0; ++b) {
			heap = scene.heaped[b] != 0 ? static_cast<int>(b) : -1;
		}
		if (heap < 0) {
			height_was = -1.0f;
			continue;
		}
		const size_t t = static_cast<size_t>(L::HEADER_VECS + heap * L::BODY_VECS) * 4;
		const float height = scene.table[t + L::FORM * 4 + 3], foot = scene.table[t + L::MORE * 4 + 2];
		const double tag = scene.lies[static_cast<size_t>(heap) * block + 30];
		if (height_was >= 0.0f) {
			++compared;
			if (height != height_was || foot != foot_was) {
				++moved;
				small += std::abs(height - height_was) < 1.0f / 64.0f && std::abs(foot - foot_was) < 1.0f / 64.0f ? 1 : 0;
			}
			tagged += tag != tag_was ? 1 : 0;
		}
		height_was = height;
		foot_was = foot;
		tag_was = tag;
	}
	CHECK(waiting == 600);
	MESSAGE("fizz's waiting: the heap drawn anew in " << moved << " of " << compared << " frames, its flask's content tag changed in " << tagged);
	CHECK(compared > 500);
	CHECK(moved > 0); // (it dissolves: drawn anew, as it moves)
	CHECK(small == 0);
	CHECK(moved * 4 <= compared); // (at every step before)
	CHECK(tagged * 2 <= compared);
}

TEST_CASE("rekey: a settled pixel whose rays moved and whose estimate did not has its history halved, not started again: fizz's heap drawn anew restarts fewer histories than it traces beams (fizz's, Stage 440)") {
	// Fizz's heap, drawn anew once it has moved a 64th of a pixel (Stage 431), traces again the beams whose rays pass its
	// rows; a rim's rays meet it, come out a hair apart, and its history started again (Stage 77), its corrections asked
	// afresh: the most of fizz's waiting work (TDD 440). Its estimate came out as it was, to a few thousandths of what an
	// eye sees: such a settled history is halved now, its corrections' old finds weighing half. Through the waiting,
	// fewer histories start again than beams are traced again, and O12 holds at every 20th frame.
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read("data/" + path); }), why);
	std::string text = read("data/plays/census.json");
	const size_t at = text.find("experiment:capillary");
	REQUIRE(at != std::string::npos);
	text.replace(at, std::string("experiment:capillary").size(), "experiment:fizz");
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(text, play, why), why);
	constexpr double FRAME_S = 1.0 / 120.0;
	constexpr int STEP = 8;
	lab::OpticsFrames kept(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP);
	int waiting = 0;
	int64_t traced = 0, restarted = 0;
	for (int i = 0; i < 40000 && waiting < 360 && play.next(*ui, FRAME_S); ++i) {
		ui->frame(FRAME_S);
		const lab::OpticsScene &scene = ui->optics();
		kept.frame(scene); // (every frame: the waiting's histories as the acting left them)
		if (play.mark() != "person: waiting") {
			continue;
		}
		if (++waiting <= 40) {
			continue; // (its first frames settle what the frames before left)
		}
		traced += static_cast<int64_t>(kept.beams_traced());
		for (int y = STEP / 2; y < 1080; y += STEP) {
			for (int x = STEP / 2; x < 1920; x += STEP) {
				restarted += kept.restarted(x, y) ? 1 : 0;
			}
		}
		if (waiting % 20 == 0) {
			const std::string o12 = lab::check_O12(kept, scene, STEP / 2, STEP / 2, 1920, 1080, STEP, nullptr);
			CHECK_MESSAGE(o12 == "", "waiting frame " << waiting << ": " << o12);
		}
	}
	CHECK(waiting == 360);
	MESSAGE("fizz's waiting: " << restarted << " histories started again, " << traced << " beams traced again");
	CHECK(traced > 0);
	// (146 % before, on this Mac: 11,009 for 7,548; 108 % with Stage 440, 8,132 for 7,549)
	CHECK(restarted * 100 <= 125 * traced);
}

TEST_CASE("rekey: a tube's slug's end is drawn to a 16th of a pixel: a thermometer's creeping column is drawn anew in some frames, not every other (thermometer's, Stage 445)") {
	// A thermometer's column creeps up or down in its bath by some 1/128 of a pixel a frame. Its end drawn to a 64th of a
	// pixel (Stage 96) moved every other frame, and the beams of its bath's pixels whose rays pass the end's rows were
	// traced again each time: their histories halved before they settled (Stage 440), their corrections asked at every
	// frame (TDD 445: thermometer's waiting, 1,088 corrections a sampled frame). Drawn to a 16th, it moves a quarter as
	// often where it creeps slowly. Through the census's play to its waiting: the frames in which a section's slugs' ends changed.
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read("data/" + path); }), why);
	std::string text = read("data/plays/census.json");
	const size_t at = text.find("experiment:capillary");
	REQUIRE(at != std::string::npos);
	text.replace(at, std::string("experiment:capillary").size(), "experiment:thermometer");
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(text, play, why), why);
	constexpr double FRAME_S = 1.0 / 120.0;
	std::vector<std::vector<std::pair<double, bool>>> was;
	int waiting = 0, compared = 0, moved = 0;
	for (int i = 0; i < 40000 && waiting < 600 && play.next(*ui, FRAME_S); ++i) {
		ui->frame(FRAME_S);
		if (play.mark() != "person: waiting") {
			was.clear();
			continue;
		}
		++waiting;
		const lab::OpticsScene &scene = ui->optics();
		std::vector<std::vector<std::pair<double, bool>>> now;
		for (const lab::OpticsSection &section : scene.sections) {
			now.push_back(section.slugs);
		}
		if (!was.empty()) {
			++compared;
			moved += now != was ? 1 : 0;
		}
		was = std::move(now);
	}
	CHECK(waiting == 600);
	MESSAGE("thermometer's waiting: its sections' slugs drawn anew in " << moved << " of " << compared << " frames");
	CHECK(compared > 500);
	CHECK(moved > 0); // (it creeps: drawn anew, as it moves)
	// (299 of 599 before, on this Mac; 160 with Stage 445: early in the waiting it creeps faster; Stage 679: 237, the bench
	// first seen at 2x on the screen across, its column twice the pixels a second)
	CHECK(moved * 2 <= compared);
}

namespace {

// (Stage 496) copper sulfate solution in a 250 mL beaker, as its lab would show it: its strength and its volume
lab::ItemView blue(double molar, double ml) {
	lab::ItemView v;
	v.id = "beaker";
	v.kind = "vessel";
	v.glassware = "beaker";
	v.nominal_ml = 250.0;
	v.volume_ml = 250.0;
	v.celsius = 20.0;
	v.liquid_ml = v.condensed_ml = ml;
	v.wall_mm = 1.1;
	lab::SubstanceView water, salt, glass;
	water.species = "water";
	water.phase = 'l';
	water.mol = ml / 18.0;
	water.g = ml;
	salt.species = "copper_sulfate_aq";
	salt.phase = 'a';
	salt.mol = molar * ml / 1000.0;
	salt.g = salt.mol * 159.6;
	glass.species = "glass";
	glass.phase = 's';
	glass.mol = 0.83;
	glass.g = 50.0;
	glass.wall = true;
	v.contents = { water, salt, glass };
	return v;
}

} // namespace

TEST_CASE("rekey: a colour and a level that drift are drawn as they were until they have moved visibly, never further than that from what is there however long they drift (O43), and a scene that asks for none is as it is (Stage 496)") {
	// A solution made stronger by a ten-thousandth of itself a step and its level raised by some 1/200 of a pixel a step:
	// 1,200 steps, each composed on the scene before with its drawing held, and afresh.
	lab::OpticsRoom room;
	room.w = 1920.0f;
	room.h = 1080.0f;
	lab::OpticsRoom screen = room;
	screen.held = true;
	lab::OpticsScene drawn, exact;
	int tags = 0, contents = 0, exact_tags = 0;
	double worst = 0.0;
	constexpr int STEPS = 1200;
	for (int step = 0; step <= STEPS; ++step) {
		const lab::ItemView v = blue(0.5 * std::pow(1.0001, step), 120.0 + 0.002 * step);
		const lab::OpticsBody body{ &v, 800.0f, 300.0f, 320.0f, 420.0f };
		const lab::OpticsScene drawn_was = step > 0 ? drawn : lab::OpticsScene(), exact_was = step > 0 ? exact : lab::OpticsScene();
		lab::OpticsScene there;
		lab::optics_compose(drawn, screen, { body });
		lab::optics_compose(exact, room, { body });
		lab::optics_compose(there, room, { body });
		const std::string held = lab::check_O43(drawn, there);
		REQUIRE_MESSAGE(held.empty(), "step " << step << ": " << held);
		REQUIRE(exact.rows == there.rows); // (asked for none: to the bit)
		REQUIRE(exact.table[static_cast<size_t>(L::HEADER_VECS + L::FORM) * 4 + 2] == there.table[static_cast<size_t>(L::HEADER_VECS + L::FORM) * 4 + 2]);
		if (step > 0) {
			const size_t ids = static_cast<size_t>(L::HEADER_VECS + L::IDS) * 4 + 1;
			tags += drawn.table[ids] != drawn_was.table[ids] ? 1 : 0;
			exact_tags += exact.table[ids] != exact_was.table[ids] ? 1 : 0;
			contents += drawn.lies[30] != drawn_was.lies[30] ? 1 : 0;
		}
		if (step % 100 == 99) { // what a pixel through the liquid shows, at a wavelength it absorbs at and one it does not
			for (const double u : { 0.2, 0.5, 0.8 }) {
				const double a = lab::optics_band(drawn, 960, 620, u - 1e-7, u + 1e-7, 0.5), b = lab::optics_band(there, 960, 620, u - 1e-7, u + 1e-7, 0.5);
				worst = std::max(worst, std::abs(std::cbrt(a) - std::cbrt(b)));
			}
		}
	}
	MESSAGE("over " << STEPS << " steps the signature changed " << tags << " times held and " << exact_tags << " as it is; the surface " << contents << "; the light's cube root at most " << worst << " apart");
	// (as it is, 227 times, the level's 64ths of a pixel most of them: a solution's strength is stepped already, as its index is
	// (Stage 127), and each step of the index is drawn as it comes; held, 64)
	CHECK(exact_tags > 40);
	CHECK(tags > 2); // (it drifts: drawn anew as it moves)
	CHECK(tags * 2 < exact_tags);
	CHECK(contents > 2);
	CHECK(contents * 10 < STEPS);
	CHECK(worst < 2.0 * lab::OPTICS_COLOUR_HELD);
}

TEST_CASE("rekey: O43 fires on a colour and on a surface drawn past the limits (Stage 496)") {
	lab::OpticsRoom room;
	room.w = 1920.0f;
	room.h = 1080.0f;
	const auto made = [&](double molar, double ml) {
		const lab::ItemView v = blue(molar, ml);
		lab::OpticsScene scene;
		lab::optics_compose(scene, room, { lab::OpticsBody{ &v, 800.0f, 300.0f, 320.0f, 420.0f } });
		return scene;
	};
	const lab::OpticsScene there = made(0.5, 120.0);
	CHECK(lab::check_O43(there, there) == "");
	CHECK(lab::check_O43(made(0.55, 120.0), there).find("colours") != std::string::npos);
	CHECK(lab::check_O43(made(0.5, 121.0), there).find("surface") != std::string::npos);
}

TEST_CASE("rekey: a liquid whose index drifts is drawn with the index it had until a ray through it could land a quarter of a pixel elsewhere, the closer the view the sooner (O43), and O43 fires past that (Stage 537)") {
	// (a solution boiled down, seen sixteen times closer: its index moved by its last step every few frames, and at each
	// every ray through its flask was traced again)
	const auto salted = [](double molar) {
		lab::ItemView v = blue(0.0, 120.0);
		v.contents[1].species = "chloride_ion"; // (of its ions the one that bends light most)
		v.contents[1].mol = molar * 0.12;
		v.contents[1].g = v.contents[1].mol * 35.45;
		v.contents[0].ml = 120.0; // (its volumes: what its index is counted over)
		v.contents[1].ml = v.contents[1].mol * 17.0;
		return v;
	};
	int shapes[2] = { 0, 0 }, exact_shapes[2] = { 0, 0 };
	for (const int close : { 0, 1 }) {
		const float wide = close != 0 ? 1600.0f : 160.0f, tall = wide * 420.0f / 320.0f;
		lab::OpticsRoom room;
		room.w = 1920.0f;
		room.h = 1080.0f;
		lab::OpticsRoom screen = room;
		screen.held = true;
		lab::OpticsScene drawn, exact;
		for (int step = 0; step <= 400; ++step) {
			const lab::ItemView v = salted(0.5 + 0.0005 * step);
			const lab::OpticsBody body{ &v, 160.0f, 40.0f, wide, tall };
			const double drawn_was = step > 0 ? drawn.lies[28] : 0.0, exact_was = step > 0 ? exact.lies[28] : 0.0;
			lab::OpticsScene there;
			lab::optics_compose(drawn, screen, { body });
			lab::optics_compose(exact, room, { body });
			lab::optics_compose(there, room, { body });
			const std::string held = lab::check_O43(drawn, there);
			REQUIRE_MESSAGE(held.empty(), "step " << step << ": " << held);
			if (step > 0) {
				shapes[close] += drawn.lies[28] != drawn_was ? 1 : 0;
				exact_shapes[close] += exact.lies[28] != exact_was ? 1 : 0;
			}
		}
		// (past it, the check fires: an index as far again as it may stand)
		lab::OpticsScene there;
		const lab::ItemView v = salted(0.5 + 0.0005 * 400);
		lab::optics_compose(there, room, { lab::OpticsBody{ &v, 160.0f, 40.0f, wide, tall } });
		CHECK(lab::check_O43(there, there) == "");
		const double cm_px = there.table[static_cast<size_t>(L::HEADER_VECS + L::FORM) * 4 + 1], across = there.held.front().across_cm;
		const double most = lab::OPTICS_BENT_HELD_PX * cm_px / (2.0 * across);
		lab::OpticsScene off = there;
		for (const double by : { 0.5, 2.0 }) {
			off.rows = there.rows;
			for (int i = 0; i < L::ROW; ++i) {
				off.rows[static_cast<size_t>((there.held.front().sets.front() * L::ROWS_PER_SET + L::LIQUID_INDEX_ROW) * L::ROW + i)] += static_cast<float>(by * most);
			}
			CHECK((lab::check_O43(off, there) == "") == (by < 1.0));
		}
	}
	MESSAGE("over 400 steps its shape changed " << shapes[0] << " times held and " << exact_shapes[0] << " as it is; ten times closer " << shapes[1] << " and " << exact_shapes[1]);
	CHECK(exact_shapes[0] > 20);
	CHECK(shapes[0] > 0); // (it drifts: drawn anew as it moves)
	CHECK(shapes[0] * 4 < exact_shapes[0]);
	CHECK(shapes[1] >= shapes[0]);
	CHECK(shapes[1] <= exact_shapes[1]);
}

namespace {

// (Stage 536) crushed ice in its meltwater, as a lab shows it (a bed seen through, Stage 490), then `melted` of it gone:
// the ice alone changed, so that nothing of the vessel moves but its bed
lab::ItemView iced(double melted) {
	static const lab::ItemView whole = [] {
		std::string why;
		const std::unique_ptr<lab::Lab> l = lab::Lab::open(R"({"format": "chem-bench/2", "room": {"celsius": 0, "air_mol": 1000}, "items": [
			{"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "celsius": 0, "at": [20, 10],
				"contents": {"ice": {"g": 110, "particles": 2000}, "water": {"g": 100}}}]})", why);
		REQUIRE_MESSAGE(l != nullptr, why);
		for (const lab::ItemView &v : l->view().items) {
			if (v.id == "beaker") {
				return v;
			}
		}
		return lab::ItemView();
	}();
	lab::ItemView v = whole;
	for (lab::SubstanceView &s : v.contents) {
		if (s.species == "ice" && s.phase == 's' && melted > 0.0) {
			v.condensed_ml -= s.ml * melted;
			v.solid_ml -= s.ml * melted;
			s.mol *= 1.0 - melted;
			s.g *= 1.0 - melted;
			s.ml *= 1.0 - melted;
		}
	}
	return v;
}

constexpr size_t BED = static_cast<size_t>(L::HEADER_VECS + L::FORM) * 4 + 3, BED_CODE = static_cast<size_t>(L::HEADER_VECS + L::MORE) * 4 + 1;

} // namespace

TEST_CASE("rekey: a bed seen through that melts is drawn as it was until it has moved a 16th of a pixel, never further than that from where it is however long it melts (O43; the freezing point's ice, Stage 536)") {
	lab::OpticsRoom room;
	room.w = 1920.0f;
	room.h = 1080.0f;
	lab::OpticsRoom screen = room;
	screen.held = true;
	lab::OpticsScene drawn, exact;
	int anew = 0, as_it_is = 0;
	float top_first = 0.0f;
	constexpr int STEPS = 1200;
	for (int step = 0; step <= STEPS; ++step) {
		const lab::ItemView v = iced(1e-5 * step);
		const lab::OpticsBody body{ &v, 700.0f, 100.0f, 520.0f, 800.0f };
		const float was = step > 0 ? drawn.table[BED] : 0.0f, exact_was = step > 0 ? exact.table[BED] : 0.0f;
		lab::OpticsScene there;
		lab::optics_compose(drawn, screen, { body });
		lab::optics_compose(exact, room, { body });
		lab::optics_compose(there, room, { body });
		REQUIRE(there.table[BED_CODE] > 0.0f); // (seen through)
		const std::string held = lab::check_O43(drawn, there);
		REQUIRE_MESSAGE(held.empty(), "step " << step << ": " << held);
		if (step > 0) {
			anew += drawn.table[BED] != was ? 1 : 0;
			as_it_is += exact.table[BED] != exact_was ? 1 : 0;
		} else {
			top_first = there.table[BED];
		}
		if (step == STEPS) {
			MESSAGE("its top fell " << top_first - there.table[BED] << " px over " << STEPS << " steps; drawn anew " << anew << " times held, " << as_it_is << " with nothing held");
		}
	}
	CHECK(anew > 2); // (it melts: drawn anew as it moves)
	CHECK(anew * 2 < as_it_is);
}

TEST_CASE("rekey: O43 fires on a bed seen through drawn past the limit (Stage 536)") {
	lab::OpticsRoom room;
	room.w = 1920.0f;
	room.h = 1080.0f;
	const auto made = [&](double melted) {
		const lab::ItemView v = iced(melted);
		lab::OpticsScene scene;
		lab::optics_compose(scene, room, { lab::OpticsBody{ &v, 700.0f, 100.0f, 520.0f, 800.0f } });
		return scene;
	};
	const lab::OpticsScene there = made(0.0);
	CHECK(lab::check_O43(there, there) == "");
	lab::OpticsScene off = there;
	off.table[BED] += 0.07f;
	CHECK(lab::check_O43(off, there).find("bed") != std::string::npos);
	off = there;
	off.lies[22] += 0.07 * static_cast<double>(there.table[static_cast<size_t>(L::HEADER_VECS + L::FORM) * 4 + 1]);
	CHECK(lab::check_O43(off, there).find("bed") != std::string::npos);
}

TEST_CASE("rekey: a bed seen through that melts has no ray traced again but those that brought its vessel's own light, and the beams kept are the beams traced afresh (O12; Stage 542)") {
	lab::OpticsRoom room;
	room.w = 1920.0f;
	room.h = 1080.0f;
	constexpr int STEP = 10;
	lab::OpticsFrames kept(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP);
	lab::OpticsScene scene;
	std::vector<lab::OpticsPixelWork> work;
	kept.study(&work);
	int64_t first = 0, again = 0, by_rows = 0;
	float top = 0.0f;
	for (const double melted : { 0.0, 0.0, 0.002, 0.004, 0.006 }) {
		const lab::ItemView v = iced(melted);
		lab::optics_compose(scene, room, { lab::OpticsBody{ &v, 700.0f, 100.0f, 520.0f, 800.0f } });
		kept.frame(scene);
		if (melted == 0.0) {
			first = std::max(first, static_cast<int64_t>(kept.beams_traced()));
		} else {
			CHECK(scene.table[BED] < top); // (it fell)
			again = std::max(again, static_cast<int64_t>(kept.beams_traced()));
			for (const lab::OpticsPixelWork &w : work) {
				by_rows += w.traced && w.keep != 4 ? 1 : 0; // (4: its guard, Stage 281: the light of a body a branch met is kept as traced)
			}
		}
		top = scene.table[BED];
		const std::string o12 = lab::check_O12(kept, scene, STEP / 2, STEP / 2, 1920, 1080, STEP, nullptr);
		CHECK_MESSAGE(o12 == "", melted << " melted: " << o12);
	}
	MESSAGE("beams traced at the first frame " << first << ", at a melt " << again << " (by their guard; " << by_rows << " for its rows)");
	CHECK(first > 0);
	CHECK(by_rows == 0);
	CHECK(again * 10 < first);
}

TEST_CASE("rekey: a pixel held through a melt of a bed seen through keeps its history where its estimate hardly moved, its rays parting or not (Stage 542)") {
	lab::OpticsRoom room;
	room.w = 1920.0f;
	room.h = 1080.0f;
	constexpr int STEP = 10;
	lab::OpticsFrames kept(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP);
	lab::OpticsScene scene;
	std::vector<lab::OpticsPixelWork> work;
	kept.study(&work);
	struct Was {
		double points = 0.0, fixed[3] = {};
	};
	const auto at = [&](int x, int y) {
		double hist[4], prox[4], aux[4];
		kept.state(x, y, hist, prox, aux);
		return Was{ hist[3], { prox[0], prox[1], prox[2] } };
	};
	std::vector<Was> before(static_cast<size_t>((1920 / STEP) * (1080 / STEP)));
	int64_t held = 0, anew = 0, moved = 0;
	for (int frame = 0; frame < 16; ++frame) {
		const double melted = frame < 12 ? 0.0 : 0.0002 * (frame - 11); // (refined for a while, then melting slowly)
		const lab::ItemView v = iced(melted);
		lab::optics_compose(scene, room, { lab::OpticsBody{ &v, 700.0f, 100.0f, 520.0f, 800.0f } });
		kept.frame(scene);
		if (frame >= 12) {
			for (const lab::OpticsPixelWork &w : work) {
				const Was &was = before[static_cast<size_t>(w.y / STEP * (1920 / STEP) + w.x / STEP)];
				if (w.keep != 7 || was.points < 2.0) { // (7: its record held at a change of what lies there)
					continue;
				}
				const Was now = at(w.x, w.y);
				bool still = true;
				for (int c = 0; c < 3; ++c) {
					still = still && std::abs(now.fixed[c] - was.fixed[c]) <= 0.001 * std::abs(was.fixed[c]);
				}
				(still ? held : moved) += 1;
				anew += still && now.points < 0.5 * was.points ? 1 : 0;
			}
		}
		for (int y = STEP / 2; y < 1080; y += STEP) {
			for (int x = STEP / 2; x < 1920; x += STEP) {
				before[static_cast<size_t>(y / STEP * (1920 / STEP) + x / STEP)] = at(x, y);
			}
		}
	}
	MESSAGE("held at a melt, their estimates hardly moved " << held << " (moved: " << moved << "), their history started again " << anew);
	CHECK(held > 100);
	CHECK(anew * 100 <= held); // (but one whose small moves have added up: the drift's rule)
}

TEST_CASE("rekey: O45 fires on a settled pixel with less than no light (Stage 517)") {
	// the wall, a saturated violet off the display's range (its green negative, its light not), and a dot of the glass
	// seams before the stage's fix: one band's rays read the wall as many times itself, another's as nothing
	const double colours[] = { 0.71, 0.71, 0.71, 0.60, -0.10, 0.90, 1.9, -0.8, 0.3 };
	const double few[] = { 128.0, 128.0, 16.0 };
	const double settled[] = { 128.0, 128.0, 64.0 };
	CHECK(lab::check_O45(colours, settled, 2) == "");
	CHECK(lab::check_O45(colours, few, 3) == ""); // a few rays' mean may overshoot
	CHECK(lab::check_O45(colours, settled, 3).find("1 pixels show less than no light") != std::string::npos);
	const double none[] = { 0.5, std::numeric_limits<double>::quiet_NaN(), 0.5 };
	CHECK(lab::check_O45(none, settled, 1) != "");
}

TEST_CASE("rekey: a kept span's columns are said in 8 px cells, 256 of them, and the pass is never wider than the 1,920 px they hold, whatever the window (Stage 1756)") {
	// (Stage 1756) a beam's kept span packs its columns in 8 px cells, 0 to 255, beside its rows: 2,048 px. The pass is the
	// screen's layout (1,920 by 1,080) at the pass's scale, never above 1: a window 3,840 wide shows the same pass, drawn up.
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const lab::ViewRoom room = lab::Ui::view_room();
	CHECK(room.x + room.w <= 1920.0f);
	CHECK(room.y + room.h <= 1080.0f);
	ui->set_pass_scale(2.0f); // (a window twice the layout's width)
	CHECK(ui->pass_scale() == 1.0f);
	CHECK((room.x + room.w) * ui->pass_scale() <= 256.0f * 8.0f);
	ui->set_pass_scale(0.5f);
	CHECK(ui->pass_scale() == 0.5f);
}
