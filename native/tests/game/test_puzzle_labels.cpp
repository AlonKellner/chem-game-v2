// The puzzles' benches wear typed labels (GAME_SPEC §13.10, Stage 1245; the user's q1181, the playtest of 2026-12-24): a
// label says what a vessel holds or only names it, and never what is wanted; what is wanted is the goal's own label.
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <tuple>

namespace {

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

std::map<std::string, std::string> labels_of(const std::string &bench) {
	std::string why;
	auto ui = lab::Ui::open(read("data/puzzles/" + bench + ".json"), why);
	REQUIRE_MESSAGE(ui != nullptr, bench << ": " << why);
	ui->whole_view();
	for (int k = 0; k < 30; ++k) {
		ui->frame(1.0 / 60.0);
	}
	ui->draw();
	std::map<std::string, std::string> out;
	for (const lab::a11y::Element &e : ui->elements()) {
		if (e.name.rfind("label:", 0) == 0) {
			out[e.name] = e.value;
		}
	}
	return out;
}

} // namespace

TEST_CASE("puzzle labels: puzzle 1's cups wear a marker and their goal, and no label says what is wanted but a goal's (Stage 1247)") {
	const auto l = labels_of("pour_apart");
	CHECK(l.at("label:acid:given") == "given label: \"hydrochloric acid\"");
	CHECK(l.at("label:layers:given") == "given label: \"oil on water\"");
	for (const auto &[cup, letter, what] : { std::tuple{ "cup_a", "A", "the acid in cup A" }, std::tuple{ "cup_b", "B", "the water in cup B" },
		     std::tuple{ "cup_c", "C", "the oil in cup C" } }) {
		CHECK(l.at(std::string("label:") + cup + ":marker") == std::string("marker: \"") + letter + "\"");
		CHECK(l.at(std::string("label:") + cup + ":goal") == std::string("goal, not met: \"") + what + "\"");
		CHECK(l.count(std::string("label:") + cup + ":given") == 0); // (an empty cup is not said to hold anything)
	}
}

TEST_CASE("puzzle labels: puzzle 2's cups say what they hold, and none says what it wants (Stage 1247)") {
	const auto l = labels_of("one_cup_short");
	CHECK(l.at("label:cup_a:given") == "given label: \"water\"");
	CHECK(l.at("label:cup_b:given") == "given label: \"oil\"");
	CHECK(l.at("label:cup_c:given") == "given label: \"hydrochloric acid\"");
	for (const auto &[name, value] : l) {
		CHECK_MESSAGE((name.find(":goal") != std::string::npos || value.find("want") == std::string::npos), name << " " << value);
	}
}

TEST_CASE("puzzle labels: every puzzle bench opens, and each of its vessels wears a label (Stage 1247)") {
	for (const char *bench : { "pour_apart", "one_cup_short", "two_in_one", "nothing_takes", "one_burner" }) {
		const auto l = labels_of(bench);
		CHECK_MESSAGE(!l.empty(), bench);
	}
}
