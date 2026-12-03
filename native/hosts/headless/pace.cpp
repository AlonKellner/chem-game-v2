// chem_tool pace EXPERIMENT [-v]: (Stage 132, docs/TDD_132_SPEED.md) how fast an experiment's lab can run, through its
// own tutorial. The tutorial is followed with its own gestures (lab::perform, as the tests' pupil does), the lab waited
// on a third of a second's frame at a time; at each step's start, and every minute of the lab's time while it is waited
// on, a sample: the lab copied (saved and loaded: it goes on exactly as it would) and ten of its seconds run at the 10x
// step's cap (1/6 s), timed. A sample's capacity is the lab's seconds a second of the CPU; 10x is possible where it is
// 27.8 or more (a host's 3 ms of steps in a 120 Hz display's 8.3: 0.36 s of the CPU a second). The last line is the
// experiment's worst sample, as JSON, for tools/pace_survey.py.
#include "chem/sim.hpp"
#include "lab/lab.hpp"
#include "lab/play.hpp"
#include "lab/tables.hpp"
#include "lab/tutorial.hpp"
#include "lab/ui.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include <time.h>

#ifndef CHEM_REPO_ROOT
#define CHEM_REPO_ROOT "."
#endif

namespace {

constexpr double SAMPLE_S = 10.0; // the lab's seconds a sample runs
constexpr double SPEED = 10.0; // the speed whose step's cap a sample runs at
constexpr double BUDGET_SHARE = 3.0 / (1000.0 / 120.0); // a host's steps' share of the CPU (GAME_SPEC §13.1)
constexpr double EVERY_S = 60.0; // a sample a minute of the lab's time while a step is waited on
constexpr double WAIT_MOST_S = 7200.0; // the longest a step is waited on

std::string read_file(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

// the CPU's time this thread has taken (not the wall's: the survey runs experiments side by side)
double thread_cpu_s() {
	timespec t{};
	clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t);
	return static_cast<double>(t.tv_sec) + 1e-9 * static_cast<double>(t.tv_nsec);
}

struct Sample {
	std::string at; // the tutorial's step, and how far into its wait
	double capacity = 0.0; // the lab's seconds a second of the CPU
	int64_t steps = 0;
	double cpu_s = 0.0;
	std::map<std::string, int64_t> reasons; // what limited the steps shorter than the cap (the guide's measure), by count
};

// ten of the lab's seconds from where it stands, on a copy, at the 10x step's cap
Sample sample(const lab::Lab &from, const std::string &at, std::string &why) {
	Sample s;
	s.at = at;
	std::unique_ptr<lab::Lab> copy = lab::Lab::load(from.save(), why, from.tables()); // (Stage 148: a copy on the lab's own tables)
	if (copy == nullptr) {
		s.at += " (its save did not load: " + why + ")";
		return s;
	}
	if (const char *joules = std::getenv("CHEM_GUIDE_HIDDEN_J")) { // (for calibration, as chem_tool converge takes it)
		copy->set_guide_limits(chem::GUIDE_KELVIN, chem::GUIDE_HIDDEN_KELVIN, chem::GUIDE_SHARE, chem::GUIDE_HIDDEN_SHARE, std::atof(joules));
	}
	const int64_t want = static_cast<int64_t>(SAMPLE_S * lab::TICKS_PER_SECOND), cap = static_cast<int64_t>(SPEED * static_cast<double>(lab::STEP_TICKS));
	lab::Lab::RunOptions o;
	o.longest = cap;
	o.whole = true;
	o.most_steps = 1;
	int64_t done = 0, frame = 0;
	while (done < want) {
		int64_t ran = 0;
		// (Stage 154) checked as the screen checks: the first step of each frame against every invariant, the rest not
		// (ui.cpp's frame; a frame at 10x spans the cap). The steps are the same either way: a check changes nothing.
		const bool first = done >= frame;
		while (frame <= done) {
			frame += cap;
		}
		copy->set_checking(first);
		const double t0 = thread_cpu_s();
		if (!copy->run(want - done, why, o, &ran)) {
			s.at += " (its run stopped: " + why + ")";
			return s;
		}
		s.cpu_s += thread_cpu_s() - t0;
		done += ran;
		++s.steps;
		if (ran < cap) {
			const std::string reason = copy->guide_reason();
			++s.reasons[reason.empty() ? "an event or the span" : reason];
		} else {
			++s.reasons["the cap"];
		}
	}
	s.capacity = SAMPLE_S / std::max(s.cpu_s, 1e-9);
	return s;
}

std::string top_reasons(const Sample &s, int most) {
	std::vector<std::pair<int64_t, std::string>> all;
	for (const auto &[reason, n] : s.reasons) {
		all.emplace_back(n, reason);
	}
	std::sort(all.rbegin(), all.rend());
	std::string out;
	for (int i = 0; i < static_cast<int>(all.size()) && i < most; ++i) {
		out += (i > 0 ? "; " : "") + all[static_cast<size_t>(i)].second + " " + std::to_string(all[static_cast<size_t>(i)].first);
	}
	return out;
}

} // namespace

int pace(int argc, char **argv) {
	if (argc < 1) {
		std::fprintf(stderr, "usage: chem_tool pace EXPERIMENT [-v]\n");
		return 2;
	}
	const std::string id = argv[0];
	bool verbose = false;
	int last = 1 << 30; // (--to N: no further than the tutorial's step N, to measure a scene up to where it is slow)
	for (int i = 1; i < argc; ++i) {
		verbose = verbose || std::strcmp(argv[i], "-v") == 0;
		if (std::strcmp(argv[i], "--to") == 0 && i + 1 < argc) {
			last = std::atoi(argv[++i]);
		}
	}
	const nlohmann::json experiments = nlohmann::json::parse(read_file("data/experiments.json"));
	std::string bench, tutorial;
	for (const nlohmann::json &e : experiments.at("experiments")) {
		if (e.value("id", "") == id) {
			bench = e.value("bench", "");
			tutorial = e.value("tutorial", "");
		}
	}
	if (bench.empty() || tutorial.empty()) {
		std::fprintf(stderr, "pace: no experiment \"%s\" with a bench and a tutorial\n", id.c_str());
		return 2;
	}
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read_file("data/" + bench), why);
	if (ui == nullptr || !ui->tutor(read_file("data/" + tutorial), why)) {
		std::fprintf(stderr, "pace: %s: %s\n", id.c_str(), why.c_str());
		return 1;
	}
	ui->set_strict(true);
	std::vector<Sample> samples;
	const auto take = [&](const std::string &at) {
		Sample s = sample(ui->lab(), at, why);
		if (verbose) {
			std::printf("  %-60s %8.1f lab s / CPU s (%5.1fx), %5lld steps, %s\n", s.at.c_str(), s.capacity, s.capacity * BUDGET_SHARE, static_cast<long long>(s.steps), top_reasons(s, 3).c_str());
			std::fflush(stdout);
		}
		samples.push_back(std::move(s));
	};
	const int steps = ui->tutorial()->view().steps;
	std::string ended = "complete";
	while (ui->tutorial()->view().state == lab::TutorialView::Running && ui->tutorial()->view().step < steps) {
		const int step = ui->tutorial()->view().step;
		if (step >= last) {
			ended = "complete"; // (as far as asked)
			break;
		}
		const std::string title = ui->tutorial()->view().title;
		for (const lab::TutorialGesture &g : std::vector<lab::TutorialGesture>(ui->tutorial()->gestures())) {
			std::string missed;
			if (!lab::perform(*ui, g, missed)) {
				ended = "step " + std::to_string(step + 1) + ": not on the screen: " + missed;
				break;
			}
		}
		if (ended != "complete") {
			break;
		}
		const std::string at = "step " + std::to_string(step + 1) + " (" + title + ")";
		take(at);
		const int64_t start = ui->lab().ticks(), most = start + static_cast<int64_t>(WAIT_MOST_S * lab::TICKS_PER_SECOND);
		int64_t next = start + static_cast<int64_t>(EVERY_S * lab::TICKS_PER_SECOND);
		while (ui->tutorial()->view().step == step && ui->tutorial()->view().state == lab::TutorialView::Running) {
			if (ui->paused()) {
				std::string missed;
				lab::tap(*ui, "pause", missed); // (a timer paused the clock: played on, as the card says)
			}
			if (ui->lab().ticks() >= most) {
				ended = at + ": waited " + std::to_string(static_cast<int>(WAIT_MOST_S)) + " s";
				break;
			}
			const int64_t before = ui->lab().ticks();
			ui->frame(1.0 / 3.0);
			if (ui->lab().failed()) {
				ended = at + ": " + ui->message();
				break;
			}
			if (ui->lab().ticks() == before && ui->tutorial()->view().step == step && !ui->tutorial()->waiting()) {
				ended = at + ": the clock waits for a gesture its gestures did not make";
				break;
			}
			if (ui->lab().ticks() >= next) {
				take(at + " +" + std::to_string(static_cast<int>(lab::seconds_of_ticks(ui->lab().ticks() - start))) + " s");
				next = ui->lab().ticks() + static_cast<int64_t>(EVERY_S * lab::TICKS_PER_SECOND);
			}
		}
		if (ended != "complete") {
			break;
		}
	}
	if (ended == "complete" && ui->tutorial()->view().state != lab::TutorialView::Complete && ui->tutorial()->view().step < last) {
		ended = "the tutorial " + std::string(ui->tutorial()->view().state == lab::TutorialView::Failed ? "failed: " + ui->tutorial()->view().failure : "did not end");
	}
	if (samples.empty()) {
		std::printf("{\"id\": \"%s\", \"samples\": 0, \"ended\": %s}\n", id.c_str(), nlohmann::json(ended).dump().c_str());
		return 1;
	}
	const auto worst = std::min_element(samples.begin(), samples.end(), [](const Sample &a, const Sample &b) { return a.capacity < b.capacity; });
	double cpu = 0.0;
	int64_t most_steps = 0, all_steps = 0; // (the steps are the run's own, the same on any machine: what the gate holds)
	for (const Sample &s : samples) {
		cpu += s.cpu_s;
		most_steps = std::max<int64_t>(most_steps, s.steps);
		all_steps += s.steps;
	}
	const double mean = SAMPLE_S * static_cast<double>(samples.size()) / std::max(cpu, 1e-9);
	nlohmann::json out;
	out["id"] = id;
	out["samples"] = samples.size();
	out["worst"] = worst->capacity;
	out["worst_speed"] = worst->capacity * BUDGET_SHARE;
	out["at"] = worst->at;
	out["steps"] = worst->steps;
	out["most_steps"] = most_steps;
	out["all_steps"] = all_steps;
	out["reasons"] = top_reasons(*worst, 3);
	out["mean"] = mean;
	out["ended"] = ended;
	std::printf("%s\n", out.dump().c_str());
	return ended == "complete" ? 0 : 1;
}
