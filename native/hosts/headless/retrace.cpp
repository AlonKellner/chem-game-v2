// chem_tool study retrace (Stage 347; GAME_SPEC §19, §12.3; T-GPU-5): why a play's pixels are traced again. An
// experiment's census play (data/plays/census.json with its id, as tools/census.py plays it) is played as the host
// plays it, and the optical pass's own frames step every eighth pixel across and down (`--step`) in single precision,
// as the GPU steps them (the lean pass first). Each mark says how many pixels were read, how many the full pass stepped,
// how many beams were traced again and why (Stage 248's reasons: OpticsPixelWork::keep), the corrections taken, and
// which of the bodies' drawn values moved and in how many frames (what a pixel's record is held to). No GPU, and
// the same on every machine and under any load: what the GPU's census cannot tell apart from its own spread.
#include "lab/optics_scene.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#ifndef CHEM_REPO_ROOT
#define CHEM_REPO_ROOT "."
#endif

namespace {

std::string read_repo(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

// the reasons a kept record was or was not held (the per-pixel source's OPTICS_KEEP_HOOK, -1 to 7)
const char *const REASONS[9] = { "none-asked", "held", "shape", "lies-there", "rows", "branch-colour", "none-for-it", "none-fit", "held-at-change" };

struct Mark {
	std::string name;
	int64_t frames = 0, read = 0, lean = 0, full = 0, traced = 0, corrections = 0;
	int64_t reasons[9] = {};
	std::map<std::string, int64_t> moved; // "b<body>[<field>]": the frames it moved in
};

void row(const std::string &id, const Mark &m) {
	const double n = static_cast<double>(std::max<int64_t>(m.frames, 1));
	std::printf("retrace %s %s frames %lld read %.1f full %.1f traced %.1f corrections %.1f a frame;", id.c_str(), m.name.c_str(), static_cast<long long>(m.frames),
			static_cast<double>(m.read) / n, static_cast<double>(m.full) / n, static_cast<double>(m.traced) / n, static_cast<double>(m.corrections) / n);
	for (int k = 2; k < 9; ++k) {
		if (m.reasons[k] > 0) {
			std::printf(" %s %.1f", REASONS[k], static_cast<double>(m.reasons[k]) / n);
		}
	}
	// the drawn values that moved in the most frames
	std::vector<std::pair<int64_t, std::string>> most;
	for (const auto &[what, frames] : m.moved) {
		most.emplace_back(frames, what);
	}
	std::sort(most.begin(), most.end(), [](const auto &a, const auto &b) { return a.first > b.first || (a.first == b.first && a.second < b.second); });
	std::printf("; moved:");
	for (size_t k = 0; k < most.size() && k < 8; ++k) {
		std::printf(" %s %lld", most[k].second.c_str(), static_cast<long long>(most[k].first));
	}
	std::printf("\n");
}

} // namespace

int retrace_study(int argc, char **argv) {
	std::string id;
	int step = 8, seconds = 120;
	for (int i = 0; i < argc; ++i) {
		const std::string a = argv[i];
		if (a == "--experiment" && i + 1 < argc) {
			id = argv[++i];
		} else if (a == "--step" && i + 1 < argc) {
			step = std::max(1, std::atoi(argv[++i]));
		} else if (a == "--seconds" && i + 1 < argc) {
			seconds = std::max(1, std::atoi(argv[++i]));
		} else {
			id.clear();
			break;
		}
	}
	if (id.empty()) {
		std::fprintf(stderr, "chem_tool study retrace --experiment ID [--step N] [--seconds S]\n  why the census play's pixels are traced again, mark by mark (every N-th pixel; the person's S seconds)\n");
		return 2;
	}
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read_repo("data/benches/lab.json"), why);
	if (ui == nullptr || !ui->experiments(read_repo("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read_repo("data/" + path); })) {
		std::fprintf(stderr, "retrace: %s\n", why.c_str());
		return 1;
	}
	// the census's play with this experiment's row and the person's seconds (tools/census.py's)
	std::string text = read_repo("data/plays/census.json");
	const std::string row_was = "experiment:capillary", person_was = "\"person\": 120";
	const size_t at = text.find(row_was), person = text.find(person_was);
	if (at == std::string::npos || person == std::string::npos) {
		std::fprintf(stderr, "retrace: data/plays/census.json has no capillary row or person's 120 s\n");
		return 1;
	}
	text.replace(person, person_was.size(), "\"person\": " + std::to_string(seconds));
	text.replace(text.find(row_was), row_was.size(), "experiment:" + id);
	lab::Play play;
	if (!lab::Play::read(text, play, why)) {
		std::fprintf(stderr, "retrace: the play: %s\n", why.c_str());
		return 1;
	}
	// the screen's clock as the pass's study has it: the play's frames, standing within a frame
	double clock_ms = 0.0;
	ui->set_clock([&clock_ms] { return clock_ms; });
	constexpr double FRAME_S = 1.0 / 120.0;
	const int w = 1920 / step, h = 1080 / step;
	lab::OpticsFrames frames(step / 2, step / 2, w, h, 16.0, step, true);
	frames.split(true); // (the lean pass's step first, as the GPU's: O36)
	std::vector<lab::OpticsPixelWork> work;
	frames.study(&work);
	const size_t block = static_cast<size_t>(lab::optics_layout::SHAPE_BLOCK) * 4;
	std::vector<double> lies_was;
	std::vector<Mark> marks;
	Mark all;
	all.name = "all";
	for (int i = 0; i < 60000 && play.next(*ui, FRAME_S); ++i) {
		clock_ms += 1000.0 * FRAME_S;
		ui->frame(FRAME_S);
		const lab::OpticsScene &scene = ui->optics();
		frames.frame(scene);
		if (marks.empty() || marks.back().name != play.mark()) {
			auto found = std::find_if(marks.begin(), marks.end(), [&](const Mark &m) { return m.name == play.mark(); });
			if (found == marks.end()) {
				marks.push_back(Mark{});
				marks.back().name = play.mark();
			} else {
				std::rotate(found, found + 1, marks.end()); // (a mark come back to: its rows go on)
			}
		}
		for (Mark *m : { &marks.back(), &all }) {
			++m->frames;
			m->read += frames.read();
			m->lean += frames.lean();
			m->full += static_cast<int64_t>(work.size());
			for (const lab::OpticsPixelWork &p : work) {
				m->traced += p.traced ? 1 : 0;
				m->corrections += p.corrections;
				++m->reasons[std::clamp(p.keep + 1, 0, 8)];
			}
			if (lies_was.size() == scene.lies.size()) {
				for (size_t k = 0; k < scene.lies.size(); ++k) {
					const size_t field = k % block;
					if (scene.lies[k] != lies_was[k] && (field < 28 || field >= 38)) { // (not the tags and zones they make)
						++m->moved["b" + std::to_string(k / block) + "[" + std::to_string(field) + "]"];
					}
				}
			}
		}
		lies_was = scene.lies;
	}
	for (Mark &m : marks) {
		std::replace(m.name.begin(), m.name.end(), ' ', '_');
		row(id, m);
	}
	row(id, all);
	return 0;
}
