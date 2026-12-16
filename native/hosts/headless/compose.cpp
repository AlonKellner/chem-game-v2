// chem_tool study compose (Stage 312; GAME_SPEC §19, T-GPU-5): what composing the optical scene costs the CPU, a play's
// frames at a time, mark by mark. The play is played as the host plays it (the experiments' catalogue, a frame of a
// 120 Hz display, its person's pupil on the play's own frames), and each frame's scene is composed as the host asks
// for it (`Ui::optics`): the census's "the scene composed" (Stage 311) on this machine's CPU, no GPU.
#include "chemdata/padded.hpp"
#include "lab/play.hpp"
#include "lab/tables.hpp"
#include "lab/ui.hpp"
#include "lab/work.hpp"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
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

std::string read_path(const std::string &path) {
	std::ifstream in(path);
	if (!in) {
		return read_repo(path); // (a path within the repository)
	}
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

struct Mark {
	std::string name;
	std::vector<double> ms;
	std::vector<double> whole; // (Stage 525) the same of the whole frame: the game's, its lab's steps and view, then this
	std::vector<double> work; // (millions of instructions: the same under any load, lab/work.hpp)
};

double quantile(std::vector<double> v, double q) {
	if (v.empty()) {
		return 0.0;
	}
	std::sort(v.begin(), v.end());
	return v[std::min(v.size() - 1, static_cast<size_t>(q * static_cast<double>(v.size())))];
}

void row(const Mark &m) {
	double sum = 0.0;
	for (const double ms : m.ms) {
		sum += ms;
	}
	double work = 0.0;
	for (const double w : m.work) {
		work += w;
	}
	double whole = 0.0;
	for (const double w : m.whole) {
		whole += w;
	}
	const double n = static_cast<double>(std::max<size_t>(m.ms.size(), 1));
	std::printf("compose %-24s frames %6zu mean %7.3f median %7.3f p95 %7.3f worst %7.3f ms; work %8.2f M instructions a frame, the whole frame %8.2f\n", m.name.c_str(), m.ms.size(), sum / n, quantile(m.ms, 0.5),
			quantile(m.ms, 0.95), m.ms.empty() ? 0.0 : *std::max_element(m.ms.begin(), m.ms.end()), work / n, whole / n);
}

} // namespace

int compose_study(int argc, char **argv) {
	std::string play_path;
	int frames_most = 60000;
	bool still = false;
	int table_times = 0; // (Stage 525) the table many times over (chemdata::padded): what its size costs a frame
	for (int i = 0; i < argc; ++i) {
		const std::string a = argv[i];
		if (a == "--play" && i + 1 < argc) {
			play_path = argv[++i];
		} else if (a == "--frames" && i + 1 < argc) {
			frames_most = std::max(1, std::atoi(argv[++i]));
		} else if (a == "--table" && i + 1 < argc) {
			table_times = std::max(0, std::atoi(argv[++i]));
		} else if (a == "--still") {
			still = true;
		} else {
			play_path.clear();
			break;
		}
	}
	if (play_path.empty()) {
		std::fprintf(stderr, "chem_tool study compose --play FILE.json [--frames N] [--still] [--table N]\n  each frame's scene composed as the host asks for it, its milliseconds and work mark by mark (--still: the clock stands within a frame: work that compares; --table: the species table N times over)\n");
		return 2;
	}
	std::string why;
	std::shared_ptr<const chemdata::Padded> table;
	lab::Tables tables = lab::builtin_tables();
	if (table_times > 0) {
		table = chemdata::padded(*tables.species, tables.reactions, table_times, why);
		if (!table) {
			std::fprintf(stderr, "compose: the table %d times over: %s\n", table_times, why.c_str());
			return 1;
		}
		tables = lab::Tables{ &table->table(), table->reactions };
	}
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read_repo("data/benches/lab.json"), why, tables);
	if (ui == nullptr) {
		std::fprintf(stderr, "compose: the bench: %s\n", why.c_str());
		return 1;
	}
	// (the experiments' catalogue, as a host opens it: a play that chooses its bench from it)
	if (!ui->experiments(read_repo("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read_repo("data/" + path); })) {
		std::fprintf(stderr, "compose: the experiments: %s\n", why.c_str());
		return 1;
	}
	// the screen's clock as a host's: the play's frames, and within a frame this machine's time, so what the screen reads
	// for a share of a frame's milliseconds (the probes', the colour's, Stage 273) reads what it would in a host
	double clock_ms = 0.0;
	auto frame_began = std::chrono::steady_clock::now();
	// (--still: the clock stands within a frame, as the pass's study has it: what reads for a share of a frame reads its
	// most, the same work on any machine and under any load, so two versions' work compares; not a host's milliseconds)
	ui->set_clock([&clock_ms, &frame_began, still] { return clock_ms + (still ? 0.0 : std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - frame_began).count()); });
	lab::Play play;
	if (!lab::Play::read(read_path(play_path), play, why)) {
		std::fprintf(stderr, "compose: %s: %s\n", play_path.c_str(), why.c_str());
		return 1;
	}
	constexpr double FRAME_S = 1.0 / 120.0; // (a play's frame in a host, Stage 280)
	std::vector<Mark> marks;
	Mark all{ "all", {}, {}, {} };
	const bool counted = lab::work_is_instructions(); // (elsewhere a thread's time, which is a core's speed too: not printed)
	for (int i = 0; i < frames_most && play.next(*ui, FRAME_S); ++i) {
		clock_ms += 1000.0 * FRAME_S;
		frame_began = std::chrono::steady_clock::now();
		const double frame_before = counted ? lab::work_done() : 0.0;
		ui->frame(FRAME_S);
		(void)ui->probe(""); // (the frame's steps, if a thread runs them, ended first: what is counted is the composing alone)
		const double work_before = counted ? lab::work_done() : 0.0;
		const auto began = std::chrono::steady_clock::now();
		// (Stage 502) while two screens are shown side by side (a pair's halves, two replays) the scenes are theirs, each
		// composed as the host asks for it (ChemLab::show_sides, side_optics_frame); the screen's own is none then
		lab::Ui *const sides[2] = { ui->side_screen(0), ui->side_screen(1) };
		if (sides[0] != nullptr && sides[1] != nullptr) {
			for (lab::Ui *side : sides) {
				side->set_flat(false);
				side->set_passes_ready(true, true);
				(void)side->optics();
			}
		}
		const lab::OpticsScene &scene = ui->optics();
		const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - began).count();
		const double work = counted ? (lab::work_done() - work_before) / 1e6 : 0.0;
		const double whole = counted ? (lab::work_done() - frame_before) / 1e6 : 0.0;
		(void)scene;
		if (marks.empty() || marks.back().name != play.mark()) {
			marks.push_back(Mark{ play.mark(), {}, {}, {} });
		}
		marks.back().ms.push_back(ms);
		marks.back().work.push_back(work);
		marks.back().whole.push_back(whole);
		all.whole.push_back(whole);
		all.ms.push_back(ms);
		all.work.push_back(work);
	}
	// each mark once, its frames gathered where the play came back to it (a person's acting and waiting by turns)
	std::vector<Mark> merged;
	for (const Mark &m : marks) {
		auto at = std::find_if(merged.begin(), merged.end(), [&](const Mark &o) { return o.name == m.name; });
		if (at == merged.end()) {
			merged.push_back(m);
		} else {
			at->ms.insert(at->ms.end(), m.ms.begin(), m.ms.end());
			at->work.insert(at->work.end(), m.work.begin(), m.work.end());
			at->whole.insert(at->whole.end(), m.whole.begin(), m.whole.end());
		}
	}
	for (const Mark &m : merged) {
		row(m);
	}
	row(all);
	if (!play.person_ended().empty()) {
		std::printf("compose: the person: %s\n", play.person_ended().c_str());
	}
	return 0;
}
