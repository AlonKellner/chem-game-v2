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


TEST_CASE("play whole_room: the room held whole is the play's own: when the play is over a person is held to the level's bounds again (Stage 1769)") {
	auto farthest = [](bool play_first) {
		std::string why;
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		ui->whole_view();
		if (play_first) {
			lab::Play play;
			REQUIRE_MESSAGE(lab::Play::read(read("data/plays/carried.json"), play, why), why);
			REQUIRE(play.whole_room());
			for (int i = 0; i < 20000 && play.next(*ui, FRAME_S); ++i) {
				ui->frame(FRAME_S);
			}
			CHECK_FALSE(play.next(*ui, FRAME_S)); // (over: the flag is cleared at its end)
		}
		ui->zoom(600.0f, 400.0f, 4.0f); // (in first: from the room whole a zoom out has nowhere to go, so the bound it stops at is only seen from a closer view)
		for (int i = 0; i < 90; ++i) {
			ui->zoom(600.0f, 400.0f, 0.9f);
			ui->frame(FRAME_S);
		}
		return ui->view().scale;
	};
	const float fresh = farthest(false);
	CHECK_MESSAGE(fresh > 1.001f, "the level's bounds stop a zoom out short of the room whole: ", fresh); // (else the case could not tell)
	CHECK(farthest(true) == doctest::Approx(fresh).epsilon(0.001));
}
