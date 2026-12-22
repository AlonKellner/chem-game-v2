// chem_tool skips (Stage 689, GAME_SPEC §13.2 "What is in the way"; docs/TDD_689_IN_THE_WAY.md): the steps a player may
// pass with a thing left where a later step needs it gone. Each experiment is played strict; at each gesture that takes
// a thing off another, sets it aside, or opens, shuts or lets go, a second screen plays the step from its start without
// that gesture. Where the step passes all the same, the play goes on: to its end, or to where it is stuck, and there the
// gesture left out is made at last, as a player would who has read why.
#include "lab/verify.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::string text_at(const std::filesystem::path &path) {
	std::ifstream in(path, std::ios::binary);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

bool clears_something(const lab::Pupil &p, const lab::TutorialGesture &g) {
	if (g.drag) {
		if (!g.what.starts_with("item:")) {
			return false;
		}
		const std::optional<lab::ItemView> v = p.item(g.what.substr(5));
		return g.to.starts_with("square:") || (v && (v->place == "on" || v->place == "under" || v->place == "in" || !v->stands_in.empty()));
	}
	for (const std::string_view hand : { "lid:", "unload:", "spin:", "screw:", "valve:", "cap:", "snuff:", "lock:", "free:", "stir:", "divider:", "clip:" }) {
		if (g.what.starts_with(hand)) {
			return true;
		}
	}
	return g.what.starts_with("tubing:") && g.what.ends_with(":off");
}

std::string named(const lab::TutorialGesture &g) {
	return g.drag ? g.what + " to " + g.to : g.what;
}

// the step's gestures from the j-th, but `skip`; false, with why and where (`at`), at the first missed or refused
bool gestures(lab::Pupil &p, size_t j, int skip, size_t &at, std::string &why) {
	const std::vector<lab::TutorialGesture> all = p.ui->tutorial()->gestures();
	for (at = j; at < all.size(); ++at) {
		if (static_cast<int>(at) == skip) {
			continue;
		}
		if (!p.play(all[at], why)) {
			return false;
		}
		if (!p.ui->message().empty() && !p.ui->message().starts_with("Out of the way")) { // (a clearing's own words stay until the next)
			why = p.ui->message();
			return false;
		}
	}
	return true;
}

bool waited(lab::Pupil &p, int step, double seconds, std::string &why) {
	return p.watch([&] { return p.tutorial().step != step || p.tutorial().state != lab::TutorialView::Running; }, seconds, 1.0 / 3.0, why) &&
			(p.tutorial().state != lab::TutorialView::Failed || (why = p.tutorial().failure, false));
}

} // namespace

// skips [ID...] [--catalogue FILE] [--steps A-B] [--all]: a line each gesture left out whose step passes without it (--all: each tried);
// 0: none leaves a play stuck later (freed there or not); 1: one does, or an experiment did not play; 2: the arguments refused
int skips(int argc, char **argv) {
	std::string catalogue = "data/experiments.json";
	std::vector<std::string> ids;
	bool all = false;
	int first = 1, last = 1 << 20; // --steps A-B: the steps tried (a long experiment's, in parts)
	for (int i = 0; i < argc; ++i) {
		if (std::strcmp(argv[i], "--catalogue") == 0 && i + 1 < argc) {
			catalogue = argv[++i];
		} else if (std::strcmp(argv[i], "--steps") == 0 && i + 1 < argc) {
			std::sscanf(argv[++i], "%d-%d", &first, &last);
		} else if (std::strcmp(argv[i], "--all") == 0) {
			all = true;
		} else if (argv[i][0] == '-') {
			std::fprintf(stderr, "chem_tool skips: no option %s\n", argv[i]);
			return 2;
		} else {
			ids.emplace_back(argv[i]);
		}
	}
	const nlohmann::json entries = nlohmann::json::parse(text_at(catalogue), nullptr, false);
	if (entries.is_discarded()) {
		std::fprintf(stderr, "chem_tool skips: no catalogue at %s\n", catalogue.c_str());
		return 2;
	}
	const std::filesystem::path beside = std::filesystem::path(catalogue).parent_path();
	int tried = 0, passes = 0, stuck_n = 0, freed_n = 0, failed = 0;
	for (const nlohmann::json &e : entries.at("experiments")) {
		const std::string id = e.value("id", "");
		if ((!ids.empty() && std::find(ids.begin(), ids.end(), id) == ids.end()) || !e.contains("tutorial") || !e.at("tutorial").is_string()) {
			continue;
		}
		const std::string bench = text_at(beside / e.at("bench").get<std::string>()), tutorial = text_at(beside / e.at("tutorial").get<std::string>());
		std::string why;
		const std::unique_ptr<lab::Pupil> p = lab::Pupil::open(bench, tutorial, true, why);
		if (p == nullptr) {
			std::printf("%s: %s\n", id.c_str(), why.c_str());
			++failed;
			continue;
		}
		while (p->tutorial().state == lab::TutorialView::Running && p->tutorial().step < std::min(p->tutorial().steps, last)) {
			const int step = p->tutorial().step;
			const std::string start = p->point();
			const int64_t began = p->ui->lab().ticks();
			const std::vector<lab::TutorialGesture> made = p->ui->tutorial()->gestures();
			std::vector<size_t> out;
			bool ok = true;
			for (size_t j = 0; j < made.size() && ok; ++j) {
				if (step + 1 >= first && clears_something(*p, made[j])) {
					out.push_back(j);
				}
				ok = p->play(made[j], why) && (p->ui->message().empty() || (why = p->ui->message(), false));
			}
			if (!ok || !waited(*p, step, 21600.0, why)) {
				std::printf("%s: step %d: %s\n", id.c_str(), step + 1, why.c_str());
				++failed;
				break;
			}
			const double took = static_cast<double>(p->ui->lab().ticks() - began) / lab::TICKS_PER_SECOND;
			for (const size_t j : out) {
				++tried;
				std::string at_step = id + " step " + std::to_string(step + 1) + ", without " + named(made[j]) + ": ";
				std::unique_ptr<lab::Pupil> q = lab::Pupil::open(bench, tutorial, true, why);
				if (q == nullptr || !q->from_point(start, why)) {
					std::printf("%s%s\n", at_step.c_str(), why.c_str());
					++failed;
					continue;
				}
				size_t at = 0;
				why.clear();
				if (!gestures(*q, 0, static_cast<int>(j), at, why) || !waited(*q, step, 2.0 * took + 60.0, why)) {
					if (all) {
						std::printf("%sheld (%s)\n", at_step.c_str(), why.substr(0, 160).c_str());
					}
					continue;
				}
				++passes;
				// on, to the end or to where it is stuck
				bool goes = true, freed = false;
				std::string stuck;
				while (goes && q->tutorial().state == lab::TutorialView::Running && q->tutorial().step < q->tutorial().steps) {
					const int now = q->tutorial().step;
					goes = gestures(*q, 0, -1, at, why) && waited(*q, now, 21600.0, why);
					if (!goes && stuck.empty()) {
						stuck = "step " + std::to_string(now + 1) + ": " + why.substr(0, 200);
						// what was left out, made at last; then the step's gestures again, from the last thing taken in hand
						for (int k = 0; k < 2; ++k) {
							q->ui->key(lab::Ui::KeyEscape, 0);
							q->frame(1.0 / 60.0);
						}
						std::string no;
						if (q->play(made[j], no) && q->ui->message().find("Not now") == std::string::npos) {
							const std::vector<lab::TutorialGesture> again = q->ui->tutorial()->gestures();
							size_t from = std::min(at, again.empty() ? size_t{ 0 } : again.size() - 1);
							while (from > 0 && !again[from].drag) {
								--from;
							}
							q->frame(1.0 / 60.0);
							freed = goes = gestures(*q, from, -1, at, why) && waited(*q, now, 21600.0, why);
						} else {
							why = no.empty() ? q->ui->message() : no;
						}
						if (!freed) {
							stuck += "; then: " + why.substr(0, 200);
						}
					}
				}
				stuck_n += stuck.empty() ? 0 : 1;
				freed_n += freed ? 1 : 0;
				std::printf("%s%s%s\n", at_step.c_str(), stuck.empty() ? "passes, and the play ends" : ("passes, STUCK at " + stuck).c_str(),
						stuck.empty() ? "" : freed ? (goes ? " -- freed, and the play ends" : (" -- freed, then: " + why.substr(0, 200)).c_str()) : " -- NOT FREED");
				std::fflush(stdout);
			}
		}
	}
	std::printf("%d gestures left out, %d steps pass without; %d leave the play stuck later, %d of them freed\n", tried, passes, stuck_n, freed_n);
	return failed > 0 || stuck_n > 0 ? 1 : 0;
}
