// (Stage 1769, fix forward of Stage 1669: the farthest zoom out became the level's grid, so the carry plays zoomed to other scales than their
// records were made at) a play with "whole_room": true takes the room whole as its farthest view, as before the stage, and its marks stand at the
// scales its zooms make from the room whole; a play without it keeps the level's bounds.
#include "lab/play.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <sstream>
#include <string>

namespace {

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative, std::ios::binary);
	REQUIRE_MESSAGE(in.good(), relative);
	std::ostringstream s;
	s << in.rdbuf();
	return s.str();
}

constexpr double FRAME_S = 1.0 / 60.0;

// each mark's scale at its first frame, played; and the scale the play's zooms make from the room whole (a zoom a frame of its step, 1x to 16x)
struct Scales {
	std::map<std::string, float> played, made;
};

Scales scales_of(const std::string &file, bool whole_room) {
	Scales out;
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	nlohmann::json j = nlohmann::json::parse(read(file));
	j["whole_room"] = whole_room;
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(j.dump(), play, why), why);
	float scale = 1.0f;
	std::string last;
	for (const nlohmann::json &s : j["steps"]) {
		const float zoom = s.value("zoom", 0.0f);
		const int frames = s.value("frames", 1);
		if (zoom > 0.0f) {
			for (int f = 0; f < frames; ++f) {
				scale = std::clamp(scale * zoom, 1.0f, 16.0f);
			}
		}
		const std::string mark = s.value("mark", "");
		if (!mark.empty() && !out.made.count(mark)) {
			out.made[mark] = scale;
		}
	}
	for (int i = 0; i < 20000 && play.next(*ui, FRAME_S); ++i) {
		ui->frame(FRAME_S);
		const std::string &m = play.mark();
		if (!m.empty() && !out.played.count(m)) {
			out.played[m] = ui->view().scale;
		}
	}
	return out;
}

} // namespace

TEST_CASE("play whole_room: the carry plays' marks stand at the scales their zooms make from the room whole; without the field they stand elsewhere, at a person's pace (Stage 1769)") {
	for (const char *file : { "data/plays/carried.json", "data/plays/carried_over.json", "data/plays/carried_opaque.json", "data/plays/poured.json" }) {
		const std::string text = read(file);
		CHECK_MESSAGE(nlohmann::json::parse(text).value("whole_room", false), file << " holds the room whole");
		const Scales on = scales_of(file, true);
		for (const auto &[mark, scale] : on.made) {
			CAPTURE(file);
			CAPTURE(mark);
			REQUIRE(on.played.count(mark) == 1);
			CHECK(on.played.at(mark) == doctest::Approx(scale).epsilon(0.01));
		}
	}
	// the field is a play's own: the same carried play without it is seen at another scale at its "close" mark (the level's bounds)
	const Scales on = scales_of("data/plays/carried.json", true), off = scales_of("data/plays/carried.json", false);
	CHECK(off.played.at("close") != doctest::Approx(on.played.at("close")).epsilon(0.01));
}

// LAB_PLAYS_TABLE=1: every play that zooms, played to its end on the lab bench as the carry plays are, its final scale with the level's
// bounds (a play's own default) and with the room whole; the table of the TDD (Stage 1769). Nothing is held: the table is read.
TEST_CASE("play whole_room: the final scale of every zooming play, with and without the room whole (a table, LAB_PLAYS_TABLE=1; Stage 1769)") {
	if (std::getenv("LAB_PLAYS_TABLE") == nullptr) {
		return;
	}
	for (const auto &f : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + "/data/plays")) {
		const std::string text = read("data/plays/" + f.path().filename().string());
		nlohmann::json j = nlohmann::json::parse(text);
		bool zooms = false;
		for (const nlohmann::json &s : j["steps"]) {
			zooms = zooms || s.contains("zoom");
		}
		if (!zooms) {
			continue;
		}
		float scales[2] = { 0, 0 };
		for (int whole = 0; whole < 2; ++whole) {
			std::string why;
			std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
			REQUIRE_MESSAGE(ui != nullptr, why);
			const auto data_file = [](const std::string &path) { return read("data/" + path); };
			if (!ui->experiments(read("data/experiments.json"), why, data_file) || !ui->puzzles(read("data/puzzles.json"), why, data_file)) {
				continue;
			}
			j["whole_room"] = whole == 1;
			lab::Play play;
			if (!lab::Play::read(j.dump(), play, why)) {
				continue;
			}
			for (int i = 0; i < 60000 && play.next(*ui, FRAME_S); ++i) {
				ui->frame(FRAME_S);
			}
			scales[whole] = ui->view().scale;
		}
		MESSAGE("TABLE " << f.path().filename().string() << " bounds " << scales[0] << " whole_room " << scales[1] << (std::fabs(scales[0] - scales[1]) > 0.01f * scales[1] ? "  DIFFERS" : ""));
	}
}
