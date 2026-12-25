// A puzzle's guided steps that hold to its goals (GAME_SPEC §13.2 Tutorials, kept checks; §13.7 Puzzles; Stage 1339,
// Playtest's faults 2 and 3 in puzzle 1): a step whose kept check is lost after it passed is gone back to, and says so;
// the guide never ends on a puzzle that is not solved; step 1 says how a cup is carried before it is poured.
#include "lab/lab.hpp"
#include "lab/tutorial.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"
#include <doctest/doctest.h>
#include <nlohmann/json.hpp>
#include <memory>
#include <optional>
#include <string>

namespace {

std::optional<std::string> data_file(const std::string &path) {
	return pupil::read("data/" + path);
}

std::unique_ptr<lab::Ui> screen() {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, data_file), why);
	REQUIRE_MESSAGE(ui->puzzles(pupil::read("data/puzzles.json"), why, data_file), why);
	ui->frame(1.0 / 60.0);
	return ui;
}

void open_puzzle(lab::Ui &ui, const std::string &id) {
	ui.press("menu:experiments");
	ui.frame(1.0 / 60.0);
	if (!ui.press("experiment:" + id)) {
		REQUIRE(ui.press("menu:puzzles"));
		ui.frame(1.0 / 60.0);
		REQUIRE(ui.press("experiment:" + id));
	}
	ui.frame(1.0 / 60.0);
}

void pour(lab::Ui &ui, const char *from, const char *to, double ml) {
	nlohmann::json c{ { "do", "pour" }, { "from", from }, { "to", to } };
	c[ml > 0.0 ? "ml" : "all"] = ml > 0.0 ? nlohmann::json(ml) : nlohmann::json(true);
	std::string why;
	REQUIRE_MESSAGE(ui.lab().command(c.dump(), why), c.dump() << ": " << why);
	for (int i = 0; i < 30; ++i) {
		ui.frame(1.0 / 60.0);
	}
}

const lab::TutorialView &guide(lab::Ui &ui) {
	REQUIRE(ui.tutorial() != nullptr);
	return ui.tutorial()->view();
}

} // namespace

TEST_CASE("puzzle guide: puzzle 1's oil step, passed and then spoilt by a pour that ran on, is gone back to and says so; the guide does not end (Stage 1339)") {
	std::unique_ptr<lab::Ui> ui = screen();
	open_puzzle(*ui, "pour_apart");
	pour(*ui, "acid", "cup_a", 0);
	CHECK(guide(*ui).step == 1);
	pour(*ui, "layers", "cup_c", 28); // the oil off, the line at the lip: the step passes
	CHECK(guide(*ui).step == 2);
	pour(*ui, "layers", "cup_c", 5); // the pour ran on: water into C, the oil's goal lost
	const lab::TutorialView &v = guide(*ui);
	CHECK(v.state == lab::TutorialView::Running);
	CHECK(v.step == 1);
	CHECK(v.text.find("No longer so: the oil in cup C") == 0);
	pour(*ui, "layers", "cup_b", 0); // the rest into B
	CHECK(guide(*ui).state == lab::TutorialView::Running);
	CHECK(guide(*ui).step == 1);
	CHECK_FALSE(ui->puzzle_list()[0].solved);
}

TEST_CASE("puzzle guide: step 1 says to pick the cup up and carry it before the held press pours (Stage 1339)") {
	std::unique_ptr<lab::Ui> ui = screen();
	open_puzzle(*ui, "pour_apart");
	const std::string &t = guide(*ui).text;
	CHECK(t.find("Click the cup of hydrochloric acid") != std::string::npos);
	CHECK(t.find("carry it") != std::string::npos);
	CHECK(t.find("press and hold") != std::string::npos);
}

TEST_CASE("tutorial: a kept check must be true or false (Stage 1339)") {
	std::unique_ptr<lab::Ui> ui = screen();
	open_puzzle(*ui, "pour_apart");
	nlohmann::json t = nlohmann::json::parse(pupil::read("data/tutorials/pour_apart.json"));
	std::string why;
	CHECK(lab::Tutorial::open(t.dump(), ui->lab().view(), why) != nullptr);
	t["steps"][0]["checks"][0]["kept"] = 1;
	CHECK(lab::Tutorial::open(t.dump(), ui->lab().view(), why) == nullptr);
	CHECK(why.find("\"kept\" is not true or false") != std::string::npos);
}
