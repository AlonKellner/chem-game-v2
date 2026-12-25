// chem_tool play (Stage 686, GAME_SPEC §13.21; docs/TDD_686_PLAYED_BY_TEXT.md): the game played by text, a line in for
// what a hand does, text out for what the screen then shows, by a person, a script or a session at a terminal.
#include "lab/hand_player.hpp"
#include "lab/screen_replay.hpp"
#include "lab/text_player.hpp"
#include "lab/tutorial.hpp"
#include "lab/ui.hpp"

#include <nlohmann/json.hpp>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>

namespace {

std::optional<std::string> read(const std::filesystem::path &path) {
	std::ifstream in(path, std::ios::binary);
	if (!in) {
		return std::nullopt;
	}
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

bool write(const std::filesystem::path &path, const std::string &text) {
	std::ofstream out(path, std::ios::binary);
	out << text;
	return static_cast<bool>(out);
}

// what the play came to, for those who made the game: "chem-play-report/1" (the player is never shown it)
std::string report_of(lab::TextPlayer &player, const std::string &id, const std::string &title, const std::string &journal) {
	nlohmann::ordered_json j;
	j["format"] = "chem-play-report/1";
	j["experiment"] = id;
	j["title"] = title;
	const lab::Tutorial *t = player.ui().tutorial();
	if (t != nullptr) {
		const lab::TutorialView &v = t->view();
		j["tutorial"] = v.state == lab::TutorialView::Complete ? "complete" : v.state == lab::TutorialView::Failed ? "failed" : "not finished";
		j["steps_passed"] = v.step;
		j["steps"] = v.steps;
		if (v.state == lab::TutorialView::Running) {
			j["at_step"] = v.title;
		}
		if (!v.failure.empty()) {
			j["failure"] = v.failure;
		}
	}
	for (const lab::PuzzleView &p : player.ui().puzzle_list()) {
		if (p.id == id) {
			j["solved"] = p.solved; // (Stage 1218) a puzzle: whether the game has it solved
		}
	}
	// (Stage 1482, GAME_SPEC §13.7 "A puzzle's report") each puzzle closed in the play, solved or left, a report apiece
	for (const lab::PuzzleReport &r : player.ui().puzzle_reports()) {
		j["puzzles"].push_back(nlohmann::ordered_json::parse(lab::puzzle_report_json(r)));
	}
	j["actions"] = player.actions();
	j["frames"] = player.frames();
	j["journal"] = journal;
	j["told"] = nlohmann::ordered_json::array();
	for (const lab::TextReport &r : player.reports()) {
		j["told"].push_back({ { "kind", r.kind }, { "text", r.text }, { "step", r.step }, { "action", r.action }, { "frame", r.frame } });
	}
	return j.dump(1, '\t', false, nlohmann::ordered_json::error_handler_t::replace) + "\n";
}

} // namespace

// play EXPERIMENT [--catalogue FILE] [--actions N] [--script FILE] [--journal OUT] [--report OUT] [--framed]
// exit 0: the play ended (however it went); 2: it could not begin, or a file could not be written
int play(int argc, char **argv) {
	std::string id, catalogue_file = std::string(CHEM_REPO_ROOT) + "/data/experiments.json", script, journal_out, report_out;
	lab::TextLimits limits;
	bool framed = false; // (each answer ended by a NUL, for a program that reads it)
	bool by_hand = false; // (Stage 1039) gestures at places, in place of names
	bool good = argc >= 1;
	for (int i = 0; i < argc && good; ++i) {
		const auto value = [&](std::string &into) {
			good = i + 1 < argc;
			if (good) {
				into = argv[++i];
			}
		};
		std::string number;
		if (std::strcmp(argv[i], "--catalogue") == 0) {
			value(catalogue_file);
		} else if (std::strcmp(argv[i], "--script") == 0) {
			value(script);
		} else if (std::strcmp(argv[i], "--journal") == 0) {
			value(journal_out);
		} else if (std::strcmp(argv[i], "--report") == 0) {
			value(report_out);
		} else if (std::strcmp(argv[i], "--actions") == 0) {
			value(number);
			limits.actions = std::atoi(number.c_str());
			good = good && limits.actions > 0;
		} else if (std::strcmp(argv[i], "--framed") == 0) {
			framed = true;
		} else if (std::strcmp(argv[i], "--hand") == 0) {
			by_hand = true;
		} else if (argv[i][0] != '-' && id.empty()) {
			id = argv[i];
		} else {
			good = false;
		}
	}
	if (!good || id.empty()) {
		std::fprintf(stderr, "usage: chem_tool play EXPERIMENT [--catalogue FILE] [--actions N] [--script FILE] [--journal OUT] [--report OUT] [--hand] [--framed]\n%s", lab::TextPlayer::help().c_str());
		return 2;
	}
	const std::filesystem::path dir = std::filesystem::path(catalogue_file).parent_path();
	const std::optional<std::string> catalogue = read(catalogue_file);
	std::string why, title, bench_file;
	if (!catalogue) {
		std::fprintf(stderr, "chem_tool play: %s cannot be read\n", catalogue_file.c_str());
		return 2;
	}
	// (Stage 1218) the puzzles' catalogue beside the experiments', as the Godot host reads it: their list, their solved mark
	const std::optional<std::string> puzzles = read(dir / "puzzles.json");
	for (const std::optional<std::string> &text : { puzzles, catalogue }) {
		const nlohmann::json list = text ? nlohmann::json::parse(*text, nullptr, false) : nlohmann::json();
		for (const auto &e : list.is_object() ? list.value("experiments", nlohmann::json::array()) : nlohmann::json::array()) {
			if (e.value("id", std::string()) == id && e.contains("bench") && e["bench"].is_string()) {
				bench_file = e["bench"].get<std::string>();
				title = e.value("title", id);
			}
		}
	}
	if (bench_file.empty()) {
		std::fprintf(stderr, "chem_tool play: no experiment %s with a bench in %s\n", id.c_str(), catalogue_file.c_str());
		return 2;
	}
	const auto prepare = [&](lab::Ui &ui) {
		std::string refused; // (Stage 1207: kept by the screen)
		const auto beside = [&](const std::string &path) { return read(dir / path); };
		return ui.experiments(*catalogue, refused, beside) && (!puzzles || ui.puzzles(*puzzles, why, beside));
	};
	const std::optional<std::string> bench = read(dir / bench_file);
	std::unique_ptr<lab::Ui> ui = bench ? lab::Ui::open(*bench, why) : nullptr;
	if (!ui || !prepare(*ui) || !ui->choose(id, why)) {
		std::fprintf(stderr, "chem_tool play: %s does not open: %s\n", id.c_str(), why.c_str());
		return 2;
	}
	// (Stage 1039) --hand: gestures at places of the screen, in place of names
	const std::unique_ptr<lab::TextPlayer> made = by_hand ? std::make_unique<lab::HandPlayer>(std::move(ui), limits, "chem_tool play --hand") : std::make_unique<lab::TextPlayer>(std::move(ui), limits, "chem_tool play");
	lab::TextPlayer &player = *made;
	std::ifstream file;
	if (!script.empty()) {
		file.open(script);
		if (!file) {
			std::fprintf(stderr, "chem_tool play: %s cannot be read\n", script.c_str());
			return 2;
		}
	}
	std::istream &in = script.empty() ? std::cin : file;
	const auto say = [&](const std::string &text) {
		std::fwrite(text.data(), 1, text.size(), stdout);
		if (framed) {
			std::fputc('\0', stdout);
		} else {
			std::fputs("\n", stdout);
		}
		std::fflush(stdout);
	};
	say(title + "\n\n" + player.look() + "\n" + (by_hand ? lab::HandPlayer::help() : lab::TextPlayer::help()));
	std::string line;
	while (!player.over() && std::getline(in, line)) {
		if (!script.empty()) {
			if (line.empty() || line[0] == '#') {
				continue; // a script's comments
			}
			std::printf("> %s\n", line.c_str());
		}
		say(player.act(line));
	}
	if (!journal_out.empty() && !write(journal_out, player.journal())) {
		std::fprintf(stderr, "chem_tool play: %s cannot be written\n", journal_out.c_str());
		return 2;
	}
	if (!report_out.empty() && !write(report_out, report_of(player, id, title, journal_out))) {
		std::fprintf(stderr, "chem_tool play: %s cannot be written\n", report_out.c_str());
		return 2;
	}
	return 0;
}
