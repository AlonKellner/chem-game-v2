// The secret puzzles' mystery labels (GAME_SPEC §13.10 Label types, §13.7 Puzzles; Stage 1416, q1464): each vessel whose
// answer is the puzzle wears a guess to check, the same guess on each so that none gives itself away; once the bench is
// solved each turns over, a tick where the guess was right, a cross and what it held where it was not. First puzzle 27,
// Hold the salt: six clear cups, each "salt water?".
#include "lab/a11y.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <map>
#include <memory>
#include <string>

namespace {

const char *const CUPS[] = { "cup_1", "cup_2", "cup_3", "cup_4", "cup_5", "cup_6" };
bool salty(const std::string &cup) {
	return cup == "cup_1" || cup == "cup_3" || cup == "cup_5";
}

std::unique_ptr<lab::Ui> bench() {
	std::string why;
	auto ui = lab::Ui::open(pupil::read("data/puzzles/hold_salt.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	return ui;
}

void frames(lab::Ui &ui, int n) {
	for (int k = 0; k < n; ++k) {
		ui.frame(1.0 / 60.0);
		ui.draw();
	}
}

std::map<std::string, lab::a11y::Element> labels(lab::Ui &ui) {
	std::map<std::string, lab::a11y::Element> out;
	for (const lab::a11y::Element &e : ui.elements()) {
		if (e.name.rfind("label:", 0) == 0) {
			out[e.name] = e;
		}
	}
	return out;
}

// the hand: from the middle of the screen to `what` over half a second, then a press
void glide_press(lab::Ui &ui, const std::string &what) {
	float x = 0.0f, y = 0.0f;
	REQUIRE_MESSAGE(ui.locate(what, x, y), what);
	for (int f = 1; f <= 30; ++f) {
		const float s = static_cast<float>(f) / 30.0f;
		ui.pointer(960.0f + (x - 960.0f) * s, 540.0f + (y - 540.0f) * s, false);
		frames(ui, 1);
	}
	ui.pointer(x, y, true);
	frames(ui, 1);
	ui.pointer(x, y, false);
}

void solve(lab::Ui &ui) {
	for (const char *cup : CUPS) {
		std::string why;
		const nlohmann::json c{ { "do", "pour" }, { "from", cup }, { "to", salty(cup) ? "jug_salt" : "jug_water" }, { "all", true } };
		REQUIRE_MESSAGE(ui.lab().command(c.dump(), why), c.dump() << ": " << why);
	}
	std::string why;
	REQUIRE(ui.lab().command(R"({"do": "wait", "seconds": 5})", why));
	frames(ui, 10);
}

} // namespace

TEST_CASE("mystery labels: puzzle 27's six cups each wear the guess \"salt water\", which tells nothing until the bench is solved (Stage 1416)") {
	auto ui = bench();
	frames(*ui, 30);
	const auto seen = labels(*ui);
	for (const char *cup : CUPS) {
		CAPTURE(cup);
		const std::string name = std::string("label:") + cup + ":mystery";
		REQUIRE(seen.count(name) == 1);
		CHECK(seen.at(name).value.find("salt water") != std::string::npos); // the same words on each: none gives itself away
		CHECK(seen.at(name).value.find("right") == std::string::npos);
		CHECK(seen.at(name).value.find("wrong") == std::string::npos);
	}
	CHECK(ui->draw().text.find("it held") == std::string::npos);
}

TEST_CASE("mystery labels: at a person's pace: the hand presses cup 2's tag, \"a guess, to check\"; solved, each tag turns over, right on the salt cups, wrong and \"it held\" water on the others (Stage 1416)") {
	auto ui = bench();
	frames(*ui, 30);
	glide_press(*ui, "label:cup_2:mystery");
	frames(*ui, 20); // (the ring's fade, 0.15 s)
	auto seen = labels(*ui);
	REQUIRE(seen.count("label:cup_2:mystery:answer") == 1);
	CHECK(seen["label:cup_2:mystery:answer"].label == "a guess, to check");
	CHECK(seen["label:cup_2:mystery:answer"].value.empty());
	ui->key(lab::Ui::KeyEscape);
	frames(*ui, 20);
	REQUIRE_FALSE(ui->lab().view().solved);

	solve(*ui);
	REQUIRE(ui->lab().view().solved);
	frames(*ui, 20);
	seen = labels(*ui);
	for (const char *cup : CUPS) {
		CAPTURE(cup);
		const std::string value = seen[std::string("label:") + cup + ":mystery"].value;
		if (salty(cup)) {
			CHECK(value == "guess, right: \"salt water\"");
		} else {
			CHECK(value.rfind("guess, wrong: \"salt water\"; it held ", 0) == 0);
			CHECK(value.find("H2O") != std::string::npos);
			CHECK(value.find("Na") == std::string::npos);
		}
	}
	glide_press(*ui, "label:cup_2:mystery");
	frames(*ui, 20);
	seen = labels(*ui);
	CHECK(seen["label:cup_2:mystery:answer"].value.rfind("wrong: it held ", 0) == 0);
}
