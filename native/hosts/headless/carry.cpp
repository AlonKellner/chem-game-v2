// chem_tool study carry (Stage 578; GAME_SPEC §12.3 "What moves is shown where it is", §18 O50): how torn a play's
// moves are shown. The play is played as a host plays it, and the optical pass's own frames step every pixel of the
// part of the screen its moves cross, in single precision and as the GPU steps them (the lean pass first, idle steps
// not taken, tiles at rest, changed and moved pixels in turns). Each frame of a move is held to the truth of its scene
// (lab/tear.hpp): the pixels visibly off it that show an earlier frame instead, by kind, mark by mark. No GPU, and the
// same on every machine.
#include "lab/colour.hpp"
#include "lab/optics_scene.hpp"
#include "lab/play.hpp"
#include "lab/tear.hpp"
#include "lab/ui.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <sstream>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#ifndef CHEM_REPO_ROOT
#define CHEM_REPO_ROOT "."
#endif

bool write_png(const std::string &path, int w, int h, const std::vector<uint8_t> &rgb); // (bent.cpp)

namespace {

std::string read_repo(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

struct Played {
	std::unique_ptr<lab::Ui> ui;
	lab::Play play;
	double clock_ms = 0.0;
};

bool open(const std::string &bench, const std::string &play_file, Played &p) {
	std::string why;
	p.ui = lab::Ui::open(read_repo(bench), why);
	if (p.ui == nullptr || !p.ui->experiments(read_repo("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read_repo("data/" + path); })) {
		std::fprintf(stderr, "carry: %s\n", why.c_str());
		return false;
	}
	if (!lab::Play::read(read_repo(play_file), p.play, why)) {
		std::fprintf(stderr, "carry: the play: %s\n", why.c_str());
		return false;
	}
	p.ui->set_clock([&p] { return p.clock_ms; });
	return true;
}

bool wanted(const std::vector<std::string> &marks, const std::string &mark) {
	return !mark.empty() && (marks.empty() || std::find(marks.begin(), marks.end(), mark) != marks.end());
}


// (Stage 1747, the rendering guard's phase 1) the flat picture as the screen paints it where no pass is (Ui::set_flat):
// the commands under the pass, at the pixel's middle, each over what is under it (sRGB, as a canvas blends); false where
// none paints the pixel
bool flat_at(const lab::DrawList &list, int x, int y, double rgba[4]) {
	const double px = x + 0.5, py = y + 0.5;
	bool any = false;
	double c[3] = { 0.0, 0.0, 0.0 };
	for (int32_t i = 0; i < list.above && i < static_cast<int32_t>(list.commands.size()); ++i) {
		const lab::DrawCommand &d = list.commands[static_cast<size_t>(i)];
		if (i >= list.panel_first && i < list.panel_end) {
			continue;
		}
		bool in = false;
		const auto near_line = [&](double x1, double y1, double x2, double y2, double half) {
			const double vx = x2 - x1, vy = y2 - y1, l2 = vx * vx + vy * vy;
			const double t = l2 > 0.0 ? std::clamp(((px - x1) * vx + (py - y1) * vy) / l2, 0.0, 1.0) : 0.0;
			const double ex = x1 + t * vx - px, ey = y1 + t * vy - py;
			return ex * ex + ey * ey <= half * half;
		};
		switch (d.type) {
		case lab::DrawCommand::Rect:
		case lab::DrawCommand::Image:
			in = px >= d.x && px < d.x + d.w && py >= d.y && py < d.y + d.h;
			break;
		case lab::DrawCommand::Outline: {
			const double half = 0.5 * d.width;
			in = near_line(d.x, d.y, d.x + d.w, d.y, half) || near_line(d.x + d.w, d.y, d.x + d.w, d.y + d.h, half) || near_line(d.x + d.w, d.y + d.h, d.x, d.y + d.h, half) ||
					near_line(d.x, d.y + d.h, d.x, d.y, half);
			break;
		}
		case lab::DrawCommand::Line:
			in = near_line(d.x, d.y, d.w, d.h, 0.5 * std::max(d.width, 1.0f));
			break;
		case lab::DrawCommand::Circle:
			in = (px - d.x) * (px - d.x) + (py - d.y) * (py - d.y) <= static_cast<double>(d.w) * d.w;
			break;
		case lab::DrawCommand::Polygon: {
			const float *q = list.points.data() + 2 * static_cast<size_t>(d.first);
			for (int a = 0, b = d.count - 1; a < d.count; b = a++) {
				const double ya = q[2 * a + 1], yb = q[2 * b + 1], xa = q[2 * a], xb = q[2 * b];
				if ((ya > py) != (yb > py) && px < (xb - xa) * (py - ya) / (yb - ya) + xa) {
					in = !in;
				}
			}
			break;
		}
		default:
			break;
		}
		if (!in) {
			continue;
		}
		double colour[3] = { ((d.color >> 24) & 0xff) / 255.0, ((d.color >> 16) & 0xff) / 255.0, ((d.color >> 8) & 0xff) / 255.0 };
		double alpha = (d.color & 0xff) / 255.0;
		if (d.type == lab::DrawCommand::Image && d.first >= 0 && d.first < static_cast<int32_t>(list.images.size())) {
			const lab::DrawImage &im = list.images[static_cast<size_t>(d.first)];
			if (im.rgb != nullptr && im.w > 0 && im.h > 0) {
				const int ix = std::clamp(static_cast<int>((px - d.x) / d.w * im.w), 0, im.w - 1), iy = std::clamp(static_cast<int>((py - d.y) / d.h * im.h), 0, im.h - 1);
				const uint8_t *v = im.rgb + 3 * (static_cast<size_t>(iy) * static_cast<size_t>(im.w) + static_cast<size_t>(ix));
				colour[0] = v[0] / 255.0, colour[1] = v[1] / 255.0, colour[2] = v[2] / 255.0;
				alpha = 1.0;
			}
		}
		for (int k = 0; k < 3; ++k) {
			c[k] = any ? c[k] * (1.0 - alpha) + colour[k] * alpha : colour[k];
		}
		any = true;
	}
	rgba[0] = c[0], rgba[1] = c[1], rgba[2] = c[2], rgba[3] = 1.0;
	return any;
}

// (Stage 1747) one truth for the several pictures held to it: read once a scene and a place, by every thread
struct TruthMemo {
	std::mutex lock;
	std::unordered_map<uint64_t, std::array<double, 3>> seen;
	uint64_t scene_key = 0;
	void read(const lab::OpticsScene &scene, int x, int y, double rgba[4]) {
		const uint64_t sk = (static_cast<uint64_t>(scene.revision) * 1000003ull) ^ (static_cast<uint64_t>(scene.wall_revision) * 7919ull) ^ (static_cast<uint64_t>(scene.shapes_revision) * 104729ull) ^
				(static_cast<uint64_t>(scene.images_revision) * 15485863ull);
		const uint64_t key = sk * 2654435761ull ^ (static_cast<uint64_t>(y) * 1920u + static_cast<uint64_t>(x));
		{
			std::lock_guard<std::mutex> g(lock);
			if (const auto it = seen.find(key); it != seen.end()) {
				rgba[0] = it->second[0], rgba[1] = it->second[1], rgba[2] = it->second[2], rgba[3] = 1.0;
				return;
			}
		}
		lab::optics_pixel(scene, x, y, rgba);
		std::lock_guard<std::mutex> g(lock);
		if (seen.size() > 4000000) {
			seen.clear();
		}
		seen[key] = { rgba[0], rgba[1], rgba[2] };
	}
};

// (Stage 1747) a picture's error against the truth, summed
struct Error {
	int64_t n = 0, within = 0;
	double sum = 0.0;
	std::vector<float> all;
	void add(double e) {
		++n;
		within += e <= 8.0 ? 1 : 0;
		sum += e;
		all.push_back(static_cast<float>(e));
	}
	double mean() const { return n > 0 ? sum / static_cast<double>(n) : 0.0; }
	double share_within() const { return n > 0 ? 100.0 * static_cast<double>(within) / static_cast<double>(n) : 0.0; }
	double quantile(double q) {
		if (all.empty()) {
			return 0.0;
		}
		const size_t k = std::min(all.size() - 1, static_cast<size_t>(q * static_cast<double>(all.size())));
		std::nth_element(all.begin(), all.begin() + static_cast<long>(k), all.end());
		return all[k];
	}
};

std::array<float, 3> lab_of_rgba(const double rgba[4]) {
	double lin[3];
	for (int c = 0; c < 3; ++c) {
		const double e = std::clamp(rgba[c], 0.0, 1.0);
		lin[c] = e <= 0.04045 ? e / 12.92 : std::pow((e + 0.055) / 1.055, 2.4);
	}
	const lab::CieLab v = lab::to_lab(chem::optics::Xyz{ 0.4124564 * lin[0] + 0.3575761 * lin[1] + 0.1804375 * lin[2], 0.2126729 * lin[0] + 0.7151522 * lin[1] + 0.0721750 * lin[2],
			0.0193339 * lin[0] + 0.1191920 * lin[1] + 0.9503041 * lin[2] });
	return { static_cast<float>(v.l), static_cast<float>(v.a), static_cast<float>(v.b) };
}

double eye(const std::array<float, 3> &p, const std::array<float, 3> &q) {
	return p == q ? 0.0 : lab::eye_difference(lab::CieLab{ p[0], p[1], p[2] }, lab::CieLab{ q[0], q[1], q[2] });
}

// (Stage 1747) the guard's own reading, no truth in it: how far the pass's pixel is from fast where the pass's is not settled
// (PixelState's settled: points >= 128 over 4 frames, the noise within a quarter of them), else 0
double unsettled_apart(const lab::OpticsFrames &frames, int x, int y, const double slow[4], const double fast[4]) {
	double hist[4], prox[4], aux[4];
	frames.state(x, y, hist, prox, aux);
	const bool settled = !(hist[3] < 1.0 || aux[1] < 4.0 || frames.restarted(x, y)) && hist[3] >= 128.0 && aux[0] / 4.0 <= hist[3];
	return settled ? 0.0 : eye(lab_of_rgba(slow), lab_of_rgba(fast));
}
} // namespace

int carry_study(int argc, char **argv) {
	std::string play_file, bench = "data/benches/lab.json", shots, json;
	std::vector<std::string> marks;
	int step = 2;
	bool turns = true, carry = true;
	// (Stage 1747) the rendering guard's phase 1: the fast frame at these shares (the first the guard's), the flat picture
	// too, pictures of these frames
	std::vector<int> guard_bands, still_frames;
	bool guard_flat = false;
	std::string stills, guard_json, film;
	int film_box[4] = { 0, 0, 0, 0 }; // (the Judge, 18:20Z) the film's window: every pixel of it, every frame of the marks
	for (int i = 0; i < argc; ++i) {
		const std::string a = argv[i];
		if (a == "--play" && i + 1 < argc) {
			play_file = argv[++i];
		} else if (a == "--bench" && i + 1 < argc) {
			bench = argv[++i];
		} else if (a == "--marks" && i + 1 < argc) {
			std::stringstream list(argv[++i]);
			for (std::string m; std::getline(list, m, ',');) {
				marks.push_back(m);
			}
		} else if (a == "--step" && i + 1 < argc) {
			step = std::max(1, std::atoi(argv[++i]));
		} else if (a == "--turns" && i + 1 < argc) {
			turns = std::atoi(argv[++i]) != 0;
		} else if (a == "--carry" && i + 1 < argc) {
			carry = std::atoi(argv[++i]) != 0;
		} else if (a == "--shots" && i + 1 < argc) {
			shots = argv[++i];
		} else if (a == "--json" && i + 1 < argc) {
			json = argv[++i];
		} else if ((a == "--guard" || a == "--still-frames") && i + 1 < argc) {
			std::stringstream list(argv[++i]);
			for (std::string m; std::getline(list, m, ',');) {
				(a == "--guard" ? guard_bands : still_frames).push_back(std::max(1, std::atoi(m.c_str())));
			}
		} else if (a == "--guard-flat" && i + 1 < argc) {
			guard_flat = std::atoi(argv[++i]) != 0;
		} else if (a == "--stills" && i + 1 < argc) {
			stills = argv[++i];
		} else if (a == "--film" && i + 1 < argc) {
			film = argv[++i];
		} else if (a == "--film-box" && i + 1 < argc) {
			std::sscanf(argv[++i], "%d,%d,%d,%d", &film_box[0], &film_box[1], &film_box[2], &film_box[3]);
		} else if (a == "--guard-json" && i + 1 < argc) {
			guard_json = argv[++i];
		} else {
			play_file.clear();
			break;
		}
	}
	if (play_file.empty()) {
		std::fprintf(stderr, "chem_tool study carry --play data/plays/FILE.json [--bench data/benches/FILE.json] [--marks a,b] [--step N] [--turns 0] [--carry 0] [--shots DIR] [--json FILE]\n"
							 "  how torn the play's moves are shown, mark by mark: each frame of a move held to the truth of its scene (every N-th pixel, 2)\n"
							 "  --marks: the marks measured (all); --turns 0: moved pixels traced at once, as before Stage 464; --carry 0: a moved body's picture not carried, as before Stage 578\n"
							 "  --shots DIR: each mark's worst frame as a picture (shown, the truth, the kinds); --json FILE: the rows as a record\n"
							 "  --guard K1,K2 (Stage 1747): the fast frame (optics_straight) at K1, K2 shares against the truth, beside the pass's; the ceiling (each\n"
							 "    unsettled pixel the nearer of fast at K1 and the pass's) held to O50; what PixelState calls settled that is visibly off.\n"
							 "    --guard-flat 1: the flat picture too; --stills DIR --still-frames a,b: flat | fast | fast outlined | slow | guard T16 | guard T48 | truth at those frames;\n"
							 "    --guard-json FILE: the sums; --film DIR --film-box x0,y0,x1,y1: every pixel of that window, every frame of the marks,\n"
							 "    slow | fast | fast outlined | guard T16, one picture a frame\n");
		return 2;
	}
	const std::string id = play_file.substr(play_file.find_last_of('/') + 1, play_file.rfind('.') - play_file.find_last_of('/') - 1);
	constexpr double FRAME_S = 1.0 / 120.0;
	namespace L = lab::optics_layout;
	// the part of the screen each mark's moves cross, and its last frame: the play once over, the screen alone
	struct Window {
		std::string name;
		int box[4] = { 1920, 1080, 0, 0 };
		int last = -1; // the play's last frame under the mark
		std::unique_ptr<lab::OpticsFrames> frames;
		std::unique_ptr<lab::Tear> tear;
		double worst_torn = -1.0;
		lab::Tear::Shot shot; // its worst frame, kept for a picture of it (the truth read once, when the mark is over)
		lab::OpticsScene shot_scene;
		// (Stage 1747) the guard's study
		std::unique_ptr<lab::Tear> ceiling, fast_tear;
		std::map<std::string, Error> err;
		int64_t judged = 0, unsettled = 0, chose_fast = 0, bad = 0, bad_settled = 0, bad_confident = 0, bad_fresh = 0, flat_missing = 0;
		int64_t swaps_back = 0, swaps_back_seen = 0, swaps = 0;
		std::unordered_map<uint32_t, uint8_t> choice;
		std::unordered_map<uint32_t, std::array<float, 3>> ceiling_last;
	};
	std::vector<Window> windows;
	const auto window_of = [&](const std::string &mark) {
		return std::find_if(windows.begin(), windows.end(), [&](const Window &o) { return o.name == mark; });
	};
	{
		Played p;
		if (!open(bench, play_file, p)) {
			return 1;
		}
		lab::OpticsScene was;
		for (int i = 0; i < 60000 && p.play.next(*p.ui, FRAME_S); ++i) {
			p.clock_ms += 1000.0 * FRAME_S;
			p.ui->frame(FRAME_S);
			const lab::OpticsScene &scene = p.ui->optics();
			if (const std::string mark = p.play.mark(); wanted(marks, mark)) {
				if (window_of(mark) == windows.end()) {
					windows.emplace_back();
					windows.back().name = mark;
				}
				Window &win = *window_of(mark);
				win.last = i;
				for (const lab::TearMove &m : lab::tear_moves(was, scene)) {
					for (const std::array<float, 4> *q : { &m.was, &m.is }) {
						win.box[0] = std::min(win.box[0], static_cast<int>(std::floor((*q)[0])));
						win.box[1] = std::min(win.box[1], static_cast<int>(std::floor((*q)[1])));
						win.box[2] = std::max(win.box[2], static_cast<int>(std::ceil((*q)[0] + (*q)[2])));
						win.box[3] = std::max(win.box[3], static_cast<int>(std::ceil((*q)[1] + (*q)[3])));
					}
				}
			}
			if (was.revision != scene.revision || was.table.empty()) {
				was = scene;
			}
		}
	}
	constexpr int MARGIN = 8;
	int64_t stepped = 0;
	for (Window &win : windows) {
		int *box = win.box;
		box[0] = std::max(box[0] - MARGIN, 0);
		box[1] = std::max(box[1] - MARGIN, 0);
		box[2] = std::min(box[2] + MARGIN, 1920);
		box[3] = std::min(box[3] + MARGIN, 1080);
		if (box[2] <= box[0] || box[3] <= box[1]) {
			std::printf("carry %s %s: nothing moves\n", id.c_str(), win.name.c_str());
			continue;
		}
		// (Stage 621) a view's change moves the whole screen: its middle part judged, as much as the frames hold a mark
		constexpr int64_t MARK_MOST = 640000;
		if (static_cast<int64_t>(box[2] - box[0]) * (box[3] - box[1]) > MARK_MOST) {
			const double shrink = std::sqrt(static_cast<double>(MARK_MOST) / (static_cast<double>(box[2] - box[0]) * (box[3] - box[1])));
			const int cx = (box[0] + box[2]) / 2, cy = (box[1] + box[3]) / 2, hw = static_cast<int>((box[2] - box[0]) * shrink / 2), hh = static_cast<int>((box[3] - box[1]) * shrink / 2);
			box[0] = cx - hw;
			box[2] = cx + hw;
			box[1] = cy - hh;
			box[3] = cy + hh;
		}
		const int w = box[2] - box[0], h = box[3] - box[1];
		stepped += static_cast<int64_t>(w) * h;
		std::printf("carry %s %s: its moves cross (%d, %d) to (%d, %d): %d by %d pixels stepped, the truth on every %d%s pixel\n", id.c_str(), win.name.c_str(), box[0], box[1], box[2], box[3], w, h, step,
				step == 1 ? "st" : step == 2 ? "nd" : step == 3 ? "rd" : "th");
		if (!film.empty() && film_box[2] > film_box[0] && film_box[3] > film_box[1]) {
			// (the film) the pass stepped over its window too, the judged box as it was: what lies outside the box shows
			const int fx0 = std::min(box[0], std::max(film_box[0], 0)), fy0 = std::min(box[1], std::max(film_box[1], 0));
			const int fx1 = std::max(box[2], std::min(film_box[2], 1920)), fy1 = std::max(box[3], std::min(film_box[3], 1080));
			win.frames = std::make_unique<lab::OpticsFrames>(fx0, fy0, fx1 - fx0, fy1 - fy0, 16.0, 1, true);
		} else {
			win.frames = std::make_unique<lab::OpticsFrames>(box[0], box[1], w, h, 16.0, 1, true);
		}
		win.frames->split(true); // (the lean pass's step first, as the GPU's: O36)
		win.frames->apart(true); // (its kept beams' parts put apart, as the GPU's: O37)
		win.frames->fresh(true); // (each invocation begun with the source's globals as declared, as a GPU's)
		win.frames->idle(true); // (a step that would leave its pixel as it is, not taken: O41)
		win.frames->rest(true); // (a tile at rest not looked at: O46)
		win.frames->turns(turns); // (changed and moved pixels in turns: O42)
		win.frames->bare(true); // (a pixel no body covers takes the wall's key, as the screen's pass leaves it)
		win.frames->carry(carry); // (what moved straight carries its picture: Stage 578's rule)
		{
			const char *urgent_turns = std::getenv("LAB_URGENT_TURNS"), *urgent_fill = std::getenv("LAB_URGENT_FILL");
			win.frames->urgent_turns(urgent_turns == nullptr || std::string(urgent_turns) != "1", urgent_fill == nullptr || std::string(urgent_fill) != "0"); // (Stage 583: a study's comparison)
		}
		win.tear = std::make_unique<lab::Tear>(step);
		const lab::ViewRoom room = lab::Ui::view_room();
		win.tear->room(static_cast<int>(room.x), static_cast<int>(room.y), static_cast<int>(room.x + room.w), static_cast<int>(room.y + room.h));
		win.tear->within(box[0] + MARGIN, box[1] + MARGIN, box[2] - MARGIN, box[3] - MARGIN);
		if (!guard_bands.empty()) {
			for (std::unique_ptr<lab::Tear> *t : { &win.ceiling, &win.fast_tear }) {
				*t = std::make_unique<lab::Tear>(step);
				(*t)->room(static_cast<int>(room.x), static_cast<int>(room.y), static_cast<int>(room.x + room.w), static_cast<int>(room.y + room.h));
				(*t)->within(box[0] + MARGIN, box[1] + MARGIN, box[2] - MARGIN, box[3] - MARGIN);
			}
		}
	}
	if (stepped == 0) {
		std::fprintf(stderr, "carry: nothing moves in the marks asked for\n");
		return 1;
	}
	if (stepped > 1400000) {
		std::fprintf(stderr, "carry: the marks' moves cross %lld pixels in all: more than the frames hold here; name the marks to measure (--marks)\n", static_cast<long long>(stepped));
		return 1;
	}
	std::fflush(stdout);
	Played p;
	if (!open(bench, play_file, p)) {
		return 1;
	}
	lab::TearMarks rows, ceiling_rows, fast_rows;
	int64_t truths = 0;
	// (Stage 1747) the guard's study: one truth for every picture, the flat picture's own screen
	TruthMemo memo;
	Played flat_play;
	if (!guard_bands.empty()) {
		for (Window &win : windows) {
			for (lab::Tear *t : { win.tear.get(), win.ceiling.get(), win.fast_tear.get() }) {
				if (t != nullptr) {
					t->truth([&memo](const lab::OpticsScene &of, int x, int y, double rgba[4]) { memo.read(of, x, y, rgba); });
				}
			}
		}
		if (guard_flat) {
			if (!open(bench, play_file, flat_play)) {
				return 1;
			}
			flat_play.ui->set_flat(true);
		}
	}
	const int k0 = guard_bands.empty() ? 0 : guard_bands[0];
	const auto write_worst = [&](Window &win) {
		if (shots.empty() || win.worst_torn < 0.0) {
			return true;
		}
		int sw = 0, sh = 0;
		const std::vector<uint8_t> rgb = lab::tear_strip(win.shot_scene, win.shot, sw, sh);
		std::string name = win.name;
		std::replace(name.begin(), name.end(), ' ', '_');
		if (sw > 0 && !write_png(shots + "/carry_" + id + "_" + name + ".png", sw, sh, rgb)) {
			std::fprintf(stderr, "carry: could not write to %s\n", shots.c_str());
			return false;
		}
		return true;
	};
	const auto began = std::chrono::steady_clock::now();
	for (int i = 0; i < 60000 && p.play.next(*p.ui, FRAME_S); ++i) {
		p.clock_ms += 1000.0 * FRAME_S;
		p.ui->frame(FRAME_S);
		const lab::OpticsScene &scene = p.ui->optics();
		const std::string mark = p.play.mark();
		const lab::DrawList *flat_list = nullptr;
		if (flat_play.ui != nullptr && flat_play.play.next(*flat_play.ui, FRAME_S)) {
			flat_play.clock_ms += 1000.0 * FRAME_S;
			flat_play.ui->frame(FRAME_S);
			flat_list = &flat_play.ui->draw();
		}
		for (Window &win : windows) {
			if (win.frames == nullptr) {
				continue;
			}
			win.frames->frame(scene); // (from the play's first frame: what a move meets is what the pass had settled)
			if (win.name == mark) {
				const auto shown = [&](int x, int y, double rgba[4]) { win.frames->shown(scene, x, y, rgba); };
				const lab::TearFrame t = win.tear->frame(scene, shown);
				rows.add(mark, i, t);
				if (win.ceiling != nullptr) {
					// (Stage 1747) each judged place: the pictures against its truth; the ceiling shows the nearer of fast and
					// the pass's where the pixel is not settled; the fast frame alone, as it is
					std::unordered_map<uint32_t, std::array<double, 4>> fast_seen;
					const auto ceiling = [&](int x, int y, double rgba[4]) {
						win.frames->shown(scene, x, y, rgba);
						const std::array<float, 3> *truth = win.ceiling->truth_now(x, y);
						if (rgba[3] < 0.5 || truth == nullptr) {
							return;
						}
						const uint32_t key = static_cast<uint32_t>(y) * 1920u + static_cast<uint32_t>(x);
						double hist[4], prox[4], aux[4];
						win.frames->state(x, y, hist, prox, aux);
						const double points = hist[3], frames_in = aux[1], noise = aux[0];
						const bool fresh = points < 1.0 || frames_in < 4.0 || win.frames->restarted(x, y);
						const bool settled = !fresh && points >= 128.0 && noise / 4.0 <= points;
						const std::array<float, 3> slow = lab_of_rgba(rgba);
						const double e_slow = eye(slow, *truth);
						win.err["slow"].add(e_slow);
						++win.judged;
						if (e_slow > 8.0) {
							++win.bad;
							++(settled ? win.bad_settled : fresh ? win.bad_fresh : win.bad_confident);
						}
						double fast[4] = { 0.0, 0.0, 0.0, 1.0 };
						for (const int k : guard_bands) {
							double f[4];
							lab::optics_straight(scene, x, y, k, 0, f);
							win.err["fast" + std::to_string(k)].add(eye(lab_of_rgba(f), *truth));
							if (k == k0) {
								std::copy(f, f + 4, fast);
							}
						}
						{
							double f[4];
							lab::optics_straight(scene, x, y, k0, 1, f);
							win.err["fast" + std::to_string(k0) + "_mean_chord"].add(eye(lab_of_rgba(f), *truth));
							lab::optics_straight(scene, x, y, k0, 2, f);
							win.err["fast" + std::to_string(k0) + "_outlined"].add(eye(lab_of_rgba(f), *truth));
						}
						fast_seen[key] = { fast[0], fast[1], fast[2], fast[3] };
						const std::array<float, 3> fast_lab = lab_of_rgba(fast);
						const double e_fast = eye(fast_lab, *truth);
						if (flat_list != nullptr) {
							double f[4];
							if (!flat_at(*flat_list, x, y, f)) {
								++win.flat_missing;
								std::copy(fast, fast + 4, f);
							}
							win.err["flat"].add(eye(lab_of_rgba(f), *truth));
						}
						{
							// (the Judge's curve, 16:42Z) the plain rule: fast where the pass's is unsettled and apart from it by more than T
							static constexpr int PLAIN[] = { 0, 1, 2, 3, 4, 6, 8, 12, 16, 24, 32, 48 };
							const double apart = eye(slow, fast_lab);
							for (const int t : PLAIN) {
								char name[24];
								std::snprintf(name, sizeof(name), "plain_T%02d", t);
								win.err[name].add(!settled && apart > t ? e_fast : e_slow);
							}
						}
						const bool use_fast = !settled && e_fast < e_slow;
						win.unsettled += settled ? 0 : 1;
						win.chose_fast += use_fast ? 1 : 0;
						if (use_fast) {
							std::copy(fast, fast + 3, rgba);
						}
						const std::array<float, 3> seen = use_fast ? fast_lab : slow;
						win.err["ceiling"].add(use_fast ? e_fast : e_slow);
						// a swap back: fast shown at the frame before, the pass's now (and whether it is seen to change)
						const auto was = win.choice.find(key);
						if (was != win.choice.end() && was->second != (use_fast ? 1 : 0)) {
							++win.swaps;
							if (!use_fast) {
								++win.swaps_back;
								const auto last = win.ceiling_last.find(key);
								win.swaps_back_seen += last != win.ceiling_last.end() && eye(last->second, seen) > 8.0 ? 1 : 0;
							}
						}
						win.choice[key] = use_fast ? 1 : 0;
						win.ceiling_last[key] = seen;
					};
					ceiling_rows.add(mark, i, win.ceiling->frame(scene, ceiling));
					const auto fast_only = [&](int x, int y, double rgba[4]) {
						const auto it = fast_seen.find(static_cast<uint32_t>(y) * 1920u + static_cast<uint32_t>(x));
						if (it == fast_seen.end()) {
							win.frames->shown(scene, x, y, rgba);
							if (rgba[3] >= 0.5) {
								lab::optics_straight(scene, x, y, k0, 0, rgba);
							}
							return;
						}
						std::copy(it->second.begin(), it->second.end(), rgba);
					};
					fast_rows.add(mark, i, win.fast_tear->frame(scene, fast_only));
					if (!stills.empty() && std::find(still_frames.begin(), still_frames.end(), i) != still_frames.end()) {
						// flat | fast | fast outlined | slow | guard T16 | guard T48 | truth over the mark's box, every `every`-th pixel (the
						// guard: fast where the pass's pixel is not settled and apart from fast by more than T)
						const int bw = win.box[2] - win.box[0], bh = win.box[3] - win.box[1], every = std::max(1, std::max(bw, bh) / 400);
						const int sw = bw / every, sh = bh / every, panels = 7;
						std::vector<uint8_t> rgb(static_cast<size_t>(sw * panels * sh * 3), 0);
						const auto put = [&](int panel, int sx, int sy, const double c[4]) {
							uint8_t *o = &rgb[static_cast<size_t>((sy * sw * panels + panel * sw + sx) * 3)];
							for (int k = 0; k < 3; ++k) {
								o[k] = static_cast<uint8_t>(std::lround(std::clamp(c[k], 0.0, 1.0) * 255.0));
							}
						};
						std::vector<std::thread> pool;
						const int threads = static_cast<int>(std::max(1u, std::thread::hardware_concurrency()));
						for (int t0 = 0; t0 < threads; ++t0) {
							pool.emplace_back([&, t0] {
								for (int sy = t0; sy < sh; sy += threads) {
									for (int sx = 0; sx < sw; ++sx) {
										const int x = win.box[0] + sx * every, y = win.box[1] + sy * every;
										double slow[4], fast[4], outlined[4], truth[4], flat[4];
										win.frames->shown(scene, x, y, slow);
										lab::optics_straight(scene, x, y, k0, 0, fast);
										lab::optics_straight(scene, x, y, k0, 2, outlined);
										lab::optics_pixel(scene, x, y, truth);
										if (flat_list == nullptr || !flat_at(*flat_list, x, y, flat)) {
											std::copy(fast, fast + 4, flat);
										}
										const double apart = unsettled_apart(*win.frames, x, y, slow, fast);
										put(0, sx, sy, flat);
										put(1, sx, sy, fast);
										put(2, sx, sy, outlined);
										put(3, sx, sy, slow);
										put(4, sx, sy, apart > 16.0 ? fast : slow);
										put(5, sx, sy, apart > 48.0 ? fast : slow);
										put(6, sx, sy, truth);
									}
								}
							});
						}
						for (std::thread &worker : pool) {
							worker.join();
						}
						std::string name = win.name;
						std::replace(name.begin(), name.end(), ' ', '_');
						if (!write_png(stills + "/guard_" + id + "_" + name + "_" + std::to_string(i) + ".png", sw * panels, sh, rgb)) {
							std::fprintf(stderr, "carry: could not write to %s\n", stills.c_str());
							return 1;
						}
					}
				}
				if (!film.empty() && film_box[2] > film_box[0] && film_box[3] > film_box[1]) {
					// (the Judge, 18:20Z) slow | fast | fast outlined | guard T16, every pixel of the window: what flickers
					const int fx = std::max(film_box[0], 0), fy = std::max(film_box[1], 0), fw = std::min(film_box[2], 1920) - fx,
							  fh = std::min(film_box[3], 1080) - fy, panels = 4, k = k0 > 0 ? k0 : 4;
					std::vector<uint8_t> rgb(static_cast<size_t>(fw * panels * fh * 3), 0);
					std::vector<std::thread> pool;
					const int threads = static_cast<int>(std::max(1u, std::thread::hardware_concurrency()));
					for (int t0 = 0; t0 < threads; ++t0) {
						pool.emplace_back([&, t0] {
							for (int sy = t0; sy < fh; sy += threads) {
								for (int sx = 0; sx < fw; ++sx) {
									double slow[4], fast[4], outlined[4];
									win.frames->shown(scene, fx + sx, fy + sy, slow);
									lab::optics_straight(scene, fx + sx, fy + sy, k, 0, fast);
									lab::optics_straight(scene, fx + sx, fy + sy, k, 2, outlined);
									const double apart = unsettled_apart(*win.frames, fx + sx, fy + sy, slow, fast);
									const double *panel[4] = { slow, fast, outlined, apart > 16.0 ? fast : slow };
									for (int q = 0; q < panels; ++q) {
										uint8_t *o = &rgb[static_cast<size_t>((sy * fw * panels + q * fw + sx) * 3)];
										for (int c = 0; c < 3; ++c) {
											o[c] = static_cast<uint8_t>(std::lround(std::clamp(panel[q][c], 0.0, 1.0) * 255.0));
										}
									}
								}
							}
						});
					}
					for (std::thread &worker : pool) {
						worker.join();
					}
					char name[32];
					std::snprintf(name, sizeof(name), "/film_%05d.png", i);
					if (!write_png(film + name, fw * panels, fh, rgb)) {
						std::fprintf(stderr, "carry: could not write to %s\n", film.c_str());
						return 1;
					}
				}
				if (!shots.empty() && t.judged && static_cast<double>(t.torn()) > win.worst_torn) {
					win.worst_torn = static_cast<double>(t.torn());
					win.shot = win.tear->shot(shown);
					win.shot_scene = scene;
				}
			}
			if (i >= win.last) { // the mark is over: its picture written, its frames stepped no more
				if (!write_worst(win)) {
					return 1;
				}
				truths += win.tear->truths();
				if (win.ceiling != nullptr) {
					win.ceiling.reset();
					win.fast_tear.reset();
				}
				win.frames.reset();
				win.tear.reset();
			}
		}
	}
	const double took = std::chrono::duration<double>(std::chrono::steady_clock::now() - began).count();
	std::fputs(rows.lines(id).c_str(), stdout);
	const std::string record = rows.record(id, step);
	if (!guard_bands.empty()) {
		// (Stage 1747) the guard's phase 1: the ceiling's and the fast frame's own O50 rows, then the sums mark by mark
		std::fputs(ceiling_rows.lines(id + "_ceiling").c_str(), stdout);
		std::fputs(fast_rows.lines(id + "_fast").c_str(), stdout);
		std::ostringstream g;
		g << "{\"format\": \"chem-guard/1\", \"play\": \"" << id << "\", \"step\": " << step << ", \"bands\": " << k0 << ", \"marks\": {";
		bool first = true;
		for (Window &win : windows) {
			if (win.judged == 0) {
				continue;
			}
			const auto pc = [](int64_t a, int64_t b) { return b > 0 ? 100.0 * static_cast<double>(a) / static_cast<double>(b) : 0.0; };
			std::printf("guard %s %s: %lld pixels judged, %.1f %% not settled, fast shown on %.1f %%; visibly off (eye > 8) in the pass's: %.2f %%, of them settled %.1f %%, "
						"past fresh not settled %.1f %%, fresh %.1f %%; swaps %lld, back to the pass's %lld (seen %lld)%s\n",
					id.c_str(), win.name.c_str(), static_cast<long long>(win.judged), pc(win.unsettled, win.judged), pc(win.chose_fast, win.judged), pc(win.bad, win.judged),
					pc(win.bad_settled, win.bad), pc(win.bad_confident, win.bad), pc(win.bad_fresh, win.bad),
					static_cast<long long>(win.swaps), static_cast<long long>(win.swaps_back), static_cast<long long>(win.swaps_back_seen),
					guard_flat ? (", flat unpainted " + std::to_string(win.flat_missing)).c_str() : "");
			g << (first ? "" : ", ") << "\"" << win.name << "\": {\"judged\": " << win.judged << ", \"unsettled\": " << win.unsettled << ", \"chose_fast\": " << win.chose_fast
			  << ", \"bad\": " << win.bad << ", \"bad_settled\": " << win.bad_settled << ", \"bad_confident\": " << win.bad_confident << ", \"bad_fresh\": " << win.bad_fresh
			  << ", \"swaps\": " << win.swaps << ", \"swaps_back\": " << win.swaps_back << ", \"swaps_back_seen\": " << win.swaps_back_seen << ", \"flat_missing\": " << win.flat_missing << ", \"error\": {";
			first = false;
			bool f2 = true;
			for (auto &[name, e] : win.err) {
				std::printf("guard %s %s %s: mean %.2f, p50 %.2f, p95 %.2f, within 8 %.1f %%\n", id.c_str(), win.name.c_str(), name.c_str(), e.mean(), e.quantile(0.5), e.quantile(0.95), e.share_within());
				g << (f2 ? "" : ", ") << "\"" << name << "\": {\"mean\": " << e.mean() << ", \"p50\": " << e.quantile(0.5) << ", \"p95\": " << e.quantile(0.95) << ", \"within8\": " << e.share_within() << "}";
				f2 = false;
			}
			g << "}}";
		}
		g << "}, \"ceiling\": " << ceiling_rows.record(id, step) << ", \"fast\": " << fast_rows.record(id, step) << "}\n";
		if (!guard_json.empty()) {
			std::ofstream out(guard_json);
			out << g.str();
		}
	}
	std::printf("carry %s: %.1f s, %lld truths read\n", id.c_str(), took, static_cast<long long>(truths));
	if (!json.empty()) {
		std::ofstream out(json);
		out << record;
		if (!out) {
			std::fprintf(stderr, "carry: could not write %s\n", json.c_str());
			return 1;
		}
	}
	return 0;
}
