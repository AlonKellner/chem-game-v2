// The secret puzzles' mystery labels (GAME_SPEC §13.10 Label types, §13.7 Puzzles; Stage 1416, q1464): each vessel whose
// answer is the puzzle wears a guess to check, the same guess on each so that none gives itself away; once the bench is
// solved each turns over, a tick where the guess was right, a cross and what it held where it was not. First puzzle 27,
// Hold the salt: six clear cups, each "salt water?". Then (Stage 1483) puzzles 37, 45 and 52.
#include "lab/a11y.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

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
		const int k = cup[4] - '1'; // (Stage 1825: the cup itself, into its rectangle)
		const nlohmann::json c{ { "do", "move" }, { "items", { cup } }, { "by", { (salty(cup) ? 7 : 29) + 4 * (k / 2) - 3 * (k + 1), -11 } } };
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

TEST_CASE("mystery labels: at a person's pace: the hand presses cup 2's tag, \"a guess, to check\"; solved, each tag turns over and tells what its cup held (Stage 1416, Stage 1825)") {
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
		// (Stage 1825) its rectangle has judged each cup: the label tells what it held, and no right or wrong of its own
		CHECK(value.rfind("guess: \"salt water\"; it held ", 0) == 0);
		CHECK(value.find("H2O") != std::string::npos);
		CHECK((value.find("Na") != std::string::npos) == salty(cup));
	}
	glide_press(*ui, "label:cup_2:mystery");
	frames(*ui, 20);
	seen = labels(*ui);
	CHECK(seen["label:cup_2:mystery:answer"].label == "what it held");
	CHECK(seen["label:cup_2:mystery:answer"].value.rfind("it held ", 0) == 0);
}

// (Stage 1483; 50 since Stage 1761) puzzles 37, 45, 50 and 52 the same way: each mystery cup wears the one guess, and solving turns each over
namespace {

struct Mysteries {
	const char *puzzle, *guess;
	std::vector<std::string> cups;
	std::set<std::string> right;
	std::string pressed; // a cup whose guess is wrong, its tag pressed before and after
	std::string held, never; // in what the pressed cup held (its names as the readout tells them), and never in it
	std::vector<nlohmann::json> solve;
	std::string handed; // (52) the cup handed in, its tag gone from the bench with it
};

nlohmann::json pour_all(const char *from, const char *to) {
	return nlohmann::json{ { "do", "pour" }, { "from", from }, { "to", to }, { "all", true } };
}

const std::vector<Mysteries> &more() {
	static const std::vector<Mysteries> all = {
		{ "acid_or_water", "acid", { "c1", "c2", "c3", "c4", "c5", "c6" }, { "c2", "c4", "c5" }, "c1", "H2O", "chlor",
			{ pour_all("c1", "jug_water"), pour_all("c2", "jug_acid"), pour_all("c3", "jug_water"), pour_all("c4", "jug_acid"),
				pour_all("c5", "jug_acid"), pour_all("c6", "jug_water") },
			"" },
		{ "one_dye_a_little_base", "acid", { "cup_1", "cup_2", "cup_3", "cup_4" }, { "cup_2", "cup_4" }, "cup_1", "H2O", "chlor",
			{ pour_all("cup_1", "jug_water"), pour_all("cup_2", "jug_acid"), pour_all("cup_3", "jug_water"), pour_all("cup_4", "jug_acid") }, "" },
		{ "sharp_or_deep", "dissolves all the chalk", { "cup_a", "cup_b" }, { "cup_b" }, "cup_a", "chloride", "acet",
			{ { { "do", "tip" }, { "from", "chalk" }, { "to", "cup_b" }, { "species", "calcium_carbonate" }, { "all", true } },
				{ { "do", "stir" }, { "vessel", "cup_b" }, { "on", true } }, { { "do", "wait" }, { "seconds", 1800 } },
				{ { "do", "submit" }, { "item", "cup_b" }, { "slot", 1 } } },
			"cup_b" },
		{ "rust_tells", "strong acid", { "cup_1", "cup_2", "cup_3", "cup_4" }, { "cup_1", "cup_4" }, "cup_2", "acet", "chlor",
			{ pour_all("cup_1", "jug_strong"), pour_all("cup_2", "jug_vinegar"), pour_all("cup_3", "jug_vinegar"), pour_all("cup_4", "jug_strong") }, "" },
	};
	return all;
}

std::unique_ptr<lab::Ui> bench_of(const std::string &puzzle) {
	std::string why;
	auto ui = lab::Ui::open(pupil::read("data/puzzles/" + puzzle + ".json"), why);
	REQUIRE_MESSAGE(ui != nullptr, puzzle << ": " << why);
	ui->whole_view();
	return ui;
}

} // namespace

TEST_CASE("mystery labels: puzzles 37 and 45's cups each wear the guess \"acid\", puzzle 50's \"strong acid\", puzzle 52's two cups \"dissolves all the chalk\", which tell nothing until the bench is solved (Stage 1483)") {
	for (const Mysteries &m : more()) {
		CAPTURE(m.puzzle);
		auto ui = bench_of(m.puzzle);
		frames(*ui, 30);
		const auto seen = labels(*ui);
		for (const std::string &cup : m.cups) {
			CAPTURE(cup);
			const std::string name = "label:" + cup + ":mystery";
			REQUIRE(seen.count(name) == 1);
			CHECK(seen.at(name).value.find(m.guess) != std::string::npos); // the same words on each (unquoted until answered, as 27's)
			CHECK(seen.at(name).value.find("right") == std::string::npos);
			CHECK(seen.at(name).value.find("wrong") == std::string::npos);
		}
		CHECK(ui->draw().text.find("it held") == std::string::npos);
	}
}

TEST_CASE("mystery labels: puzzles 37, 45, 50 and 52 at a person's pace: the hand presses a cup's tag, \"a guess, to check\"; solved, each tag on the bench turns over, right where it was, wrong and what it held where not (Stage 1483)") {
	for (const Mysteries &m : more()) {
		CAPTURE(m.puzzle);
		auto ui = bench_of(m.puzzle);
		frames(*ui, 30);
		const std::string pressed = "label:" + m.pressed + ":mystery";
		glide_press(*ui, pressed);
		frames(*ui, 20); // (the ring's fade, 0.15 s)
		auto seen = labels(*ui);
		REQUIRE(seen.count(pressed + ":answer") == 1);
		CHECK(seen[pressed + ":answer"].label == "a guess, to check");
		CHECK(seen[pressed + ":answer"].value.empty());
		ui->key(lab::Ui::KeyEscape);
		frames(*ui, 20);
		REQUIRE_FALSE(ui->lab().view().solved);

		for (const nlohmann::json &c : m.solve) {
			std::string why;
			REQUIRE_MESSAGE(ui->lab().command(c.dump(), why), c.dump() << ": " << why);
		}
		std::string why;
		REQUIRE(ui->lab().command(R"({"do": "wait", "seconds": 5})", why));
		frames(*ui, 10);
		REQUIRE(ui->lab().view().solved);
		frames(*ui, 20);
		seen = labels(*ui);
		for (const std::string &cup : m.cups) {
			CAPTURE(cup);
			const std::string name = "label:" + cup + ":mystery";
			if (cup == m.handed) { // handed in, off the bench: its tag goes with it, its guess still right
				CHECK(seen.count(name) == 0);
				for (const lab::ItemView &v : ui->lab().view().items) {
					if (v.id == cup) {
						REQUIRE(v.labels.size() == 1);
						CHECK(v.labels[0].right == (m.right.count(cup) == 1));
					}
				}
				continue;
			}
			REQUIRE(seen.count(name) == 1);
			const std::string value = seen[name].value;
			if (m.right.count(cup) == 1) {
				CHECK(value == std::string("guess, right: \"") + m.guess + "\"");
			} else {
				CHECK(value.rfind(std::string("guess, wrong: \"") + m.guess + "\"; it held ", 0) == 0);
			}
		}
		const std::string turned = seen[pressed].value;
		CHECK(turned.find(m.held) != std::string::npos);
		CHECK(turned.find(m.never) == std::string::npos);
		glide_press(*ui, pressed);
		frames(*ui, 20);
		seen = labels(*ui);
		CHECK(seen[pressed + ":answer"].value.rfind("wrong: it held ", 0) == 0);
	}
}
