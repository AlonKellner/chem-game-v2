// chem_tool study carry (Stage 578; GAME_SPEC §12.3 "What moves is shown where it is", §18 O50): how torn a play's
// moves are shown. The play is played as a host plays it, and the optical pass's own frames step every pixel of the
// part of the screen its moves cross, in single precision and as the GPU steps them (the lean pass first, idle steps
// not taken, tiles at rest, changed and moved pixels in turns). Each frame of a move is held to the truth of its scene
// (lab/tear.hpp): the pixels visibly off it that show an earlier frame instead, by kind, mark by mark. No GPU, and the
// same on every machine.
#include "lab/optics_scene.hpp"
#include "lab/play.hpp"
#include "lab/tear.hpp"
#include "lab/ui.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <fstream>
#include <iterator>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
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

} // namespace

int carry_study(int argc, char **argv) {
	std::string play_file, bench = "data/benches/lab.json", shots, json;
	std::vector<std::string> marks;
	int step = 2, at = -1; // (Stage 1578) --at N: the shot is frame N's, not the worst
	bool turns = true, carry = true;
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
		} else if (a == "--at" && i + 1 < argc) {
			at = std::atoi(argv[++i]);
		} else if (a == "--json" && i + 1 < argc) {
			json = argv[++i];
		} else {
			play_file.clear();
			break;
		}
	}
	if (play_file.empty()) {
		std::fprintf(stderr, "chem_tool study carry --play data/plays/FILE.json [--bench data/benches/FILE.json] [--marks a,b] [--step N] [--turns 0] [--carry 0] [--shots DIR [--at N]] [--json FILE]\n"
							 "  how torn the play's moves are shown, mark by mark: each frame of a move held to the truth of its scene (every N-th pixel, 2)\n"
							 "  --marks: the marks measured (all); --turns 0: moved pixels traced at once, as before Stage 464; --carry 0: a moved body's picture not carried, as before Stage 578\n"
							 "  --shots DIR: each mark's worst frame as a picture (shown, the truth, the kinds); --at N: frame N's instead (Stage 1578); --json FILE: the rows as a record\n");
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
		win.frames = std::make_unique<lab::OpticsFrames>(box[0], box[1], w, h, 16.0, 1, true);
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
	lab::TearMarks rows;
	int64_t truths = 0;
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
	std::map<std::string, std::array<int64_t, 5>> urgent_of; // PROBE1578: frames, urgent, moved
	const auto began = std::chrono::steady_clock::now();
	for (int i = 0; i < 60000 && p.play.next(*p.ui, FRAME_S); ++i) {
		p.clock_ms += 1000.0 * FRAME_S;
		p.ui->frame(FRAME_S);
		const lab::OpticsScene &scene = p.ui->optics();
		const std::string mark = p.play.mark();
		for (Window &win : windows) {
			if (win.frames == nullptr) {
				continue;
			}
			win.frames->frame(scene); // (from the play's first frame: what a move meets is what the pass had settled)
			if (win.name == mark) {
				const auto shown = [&](int x, int y, double rgba[4]) { win.frames->shown(scene, x, y, rgba); };
				const lab::TearFrame t = win.tear->frame(scene, shown);
				rows.add(mark, i, t);
				if (std::getenv("PROBE1578") != nullptr && i >= 296 && i <= 312 && scene.carry_count > 0) { // PROBE1578
					namespace Lo = lab::optics_layout;
					const float *c = &scene.table[static_cast<size_t>(Lo::CARRY_BASE + 1) * 4];
					const int b = static_cast<int>(c[0]);
					const float *r = &scene.table[static_cast<size_t>(Lo::HEADER_VECS + b * Lo::BODY_VECS) * 4];
					std::printf("C1578 i%d body %d dx %.0f dy %.0f rect %.3f %.3f %.3f %.3f lies", i, b, c[1], c[2], r[0], r[1], r[2], r[3]);
					static std::vector<double> lies_was;
					const size_t nn = static_cast<size_t>(Lo::SHAPE_BLOCK) * 4, lat = static_cast<size_t>(b) * nn;
					for (size_t k = 0; k < nn && lat + k < scene.lies.size(); ++k) {
						if (lies_was.size() == nn && lies_was[k] != scene.lies[lat + k]) {
							std::printf(" [%zu] %.4f>%.4f", k, lies_was[k], scene.lies[lat + k]);
						}
					}
					lies_was.assign(scene.lies.begin() + static_cast<long>(lat), scene.lies.begin() + static_cast<long>(std::min(lat + nn, scene.lies.size())));
					std::printf("\n");
				}
				urgent_of[mark][0] += 1;
				urgent_of[mark][1] += win.frames->urgent();
				urgent_of[mark][2] += win.frames->moved();
				urgent_of[mark][3] += win.frames->carried();
				urgent_of[mark][4] += win.frames->left();
				if (std::getenv("PROBE1578") != nullptr && i >= 290 && i <= 316) { // PROBE1578
					std::printf("Q1578 i%d panel0 %.1f %.1f %.1f %.1f panel1 %.1f %.1f %.1f %.1f carries %d box %.0f %.0f %.0f %.0f rev %llu share %.3f judged %d changed %lld ghost %lld hole %lld lag %lld off %lld over %lld\n", i,
						scene.table[(6 + 0) * 4 + 0], scene.table[(6 + 0) * 4 + 1], scene.table[(6 + 0) * 4 + 2], scene.table[(6 + 0) * 4 + 3], scene.table[(6 + 1) * 4 + 0], scene.table[(6 + 1) * 4 + 1], scene.table[(6 + 1) * 4 + 2], scene.table[(6 + 1) * 4 + 3],
						scene.carry_count, scene.carry_box[0], scene.carry_box[1], scene.carry_box[2], scene.carry_box[3], static_cast<unsigned long long>(scene.revision), p.ui->booknotes_state().drawn[0],
						t.judged ? 1 : 0, static_cast<long long>(t.changed), static_cast<long long>(t.ghost), static_cast<long long>(t.hole), static_cast<long long>(t.lagging), static_cast<long long>(t.off), static_cast<long long>(t.over));
				}
				if (!shots.empty() && t.judged && (at >= 0 ? i == at : static_cast<double>(t.torn()) > win.worst_torn)) {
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
				win.frames.reset();
				win.tear.reset();
			}
		}
	}
	const double took = std::chrono::duration<double>(std::chrono::steady_clock::now() - began).count();
	std::fputs(rows.lines(id).c_str(), stdout);
	const std::string record = rows.record(id, step);
	for (const auto &[m, u] : urgent_of) { // PROBE1578
		std::printf("U1578 %s frames %lld urgent %lld moved %lld carried %lld left %lld\n", m.c_str(), static_cast<long long>(u[0]), static_cast<long long>(u[1]), static_cast<long long>(u[2]), static_cast<long long>(u[3]), static_cast<long long>(u[4]));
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
