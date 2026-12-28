// (Stage 1687, the user's play of 2026-12-27, note 6: "the oil and the acid look the same as water in 'The top layer first'") The first
// puzzles' liquids wear real dyes, named on their labels: bromothymol blue in the water (made basic by its dissolved bicarbonate, so it
// is blue: plain water is pH 5.6 and the dye there is yellow, near the acid's orange) and in the acid, iodine in the oil. Held by the
// goals' own colour quantity (the 29 ISCC-NBS names of the liquid's daylight colour, Stage 1223): at the start of puzzle 2 and at the
// end of both puzzles' solutions, every two cups are named differently. An item's colour is read only through a goal (Stage 288), so each
// cup's name is found by asking the 29 names six goals at a time, the bench played again for each six.
#include "lab/colour_names.hpp"
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <memory>
#include <string>
#include <vector>

namespace {

// the name of the cup's liquid, after the puzzle's walk-through (solution "" : none played) and a wait; "" where none of the 29 is met
std::string named(const char *file, const char *solution, const std::string &cup) {
	const nlohmann::json bench = nlohmann::json::parse(pupil::read(file));
	const nlohmann::json solutions = nlohmann::json::parse(pupil::read("native/tests/data/puzzle_solutions.json"));
	const std::vector<std::string> &names = lab::colour_names();
	std::string found;
	for (size_t from = 0; from < names.size(); from += 6) {
		nlohmann::json b = bench;
		b["goals"] = nlohmann::json::array();
		b.erase("spoils");
		for (size_t k = from; k < from + 6 && k < names.size(); ++k) {
			b["goals"].push_back({ { "id", "c" + std::to_string(k) }, { "name", names[k] }, { "slot", int(k - from) + 1 }, { "item", cup },
				{ "terms", nlohmann::json::array({ { { "quantity", { { "what", "colour" }, { "measure", names[k] } } }, { "compare", "at_least" }, { "value", 1 } } }) } });
		}
		std::string why;
		auto l = lab::Lab::open(b.dump(), why);
		REQUIRE_MESSAGE(l != nullptr, why);
		if (*solution != '\0') {
			for (const auto &step : solutions.at("solutions").at(solution)) {
				REQUIRE_MESSAGE(l->command(step.dump(), why), step.dump() << ": " << why);
			}
		}
		REQUIRE(l->command(R"({"do":"wait","seconds":5})", why));
		for (const auto &g : l->view().goals) {
			if (g.met) {
				found = g.name;
			}
		}
	}
	return found;
}
// every two of the cups named, and named differently
void told_apart(const char *file, const char *solution, const std::vector<std::string> &cups, const std::string &when) {
	std::vector<std::string> names;
	for (const std::string &c : cups) {
		names.push_back(named(file, solution, c));
		CHECK_MESSAGE(!names.back().empty(), when << ": " << c << " has no colour name");
	}
	for (size_t a = 0; a < cups.size(); ++a) {
		for (size_t b = a + 1; b < cups.size(); ++b) {
			CHECK_MESSAGE(names[a] != names[b], when << ": " << cups[a] << " and " << cups[b] << " are both " << names[a]);
		}
	}
	MESSAGE(when << ": " << names[0] << ", " << names[1] << ", " << names[2]);
}
// the water is of the dye's blue side (so not the yellow of the acid beside it), the acid of its yellow-orange, the oil of iodine's red
bool of(const std::string &name, std::initializer_list<const char *> words) {
	for (const char *w : words) {
		if (name.find(w) != std::string::npos) {
			return true;
		}
	}
	return false;
}
void families(const char *file, const char *solution, const std::string &water, const std::string &acid, const std::string &oil, const std::string &when) {
	const std::string w = named(file, solution, water), a = named(file, solution, acid), o = named(file, solution, oil);
	CHECK_MESSAGE(of(w, { "blue" }), when << ": the water is " << w); // (the dye's blue: a purple or red name is the oil's side)
	CHECK_MESSAGE(of(a, { "orange", "yellow" }), when << ": the acid is " << a);
	const bool magenta = of(o, { "purple", "red" }) && !of(o, { "blue" }); // (iodine's magenta, not the dye's blue)
	CHECK_MESSAGE(magenta, when << ": the oil is " << o);
}

} // namespace

TEST_CASE("the first puzzles' liquids are told apart by their dyes' colours (Stage 1687)") {
	told_apart("data/puzzles/one_cup_short.json", "", { "cup_a", "cup_b", "cup_c" }, "puzzle 2 at the start");
	told_apart("data/puzzles/one_cup_short.json", "one_cup_short", { "cup_a", "cup_b", "cup_c" }, "puzzle 2 solved");
	told_apart("data/puzzles/pour_apart.json", "pour_apart", { "cup_a", "cup_b", "cup_c" }, "puzzle 1 solved");
	families("data/puzzles/one_cup_short.json", "", "cup_a", "cup_c", "cup_b", "puzzle 2 at the start");
	families("data/puzzles/one_cup_short.json", "one_cup_short", "cup_b", "cup_a", "cup_c", "puzzle 2 solved");
	families("data/puzzles/pour_apart.json", "pour_apart", "cup_b", "cup_a", "cup_c", "puzzle 1 solved");
	// puzzle 1's start: the acid and the oil on the water are named, and differently
	const std::string acid = named("data/puzzles/pour_apart.json", "", "acid"), layers = named("data/puzzles/pour_apart.json", "", "layers");
	CHECK_FALSE(acid.empty());
	CHECK_FALSE(layers.empty());
	CHECK(acid != layers);
}

TEST_CASE("the first puzzles' dyed liquids are named on their labels (Stage 1687)") {
	for (const char *file : { "data/puzzles/pour_apart.json", "data/puzzles/one_cup_short.json" }) {
		const nlohmann::json b = nlohmann::json::parse(pupil::read(file));
		int named = 0;
		for (const auto &i : b.at("items")) {
			if (!i.contains("contents")) {
				continue;
			}
			std::string label; // (the given label's text: a cup's told label is its letter)
			for (const auto &l : i.value("labels", nlohmann::json::array())) {
				if (l.value("type", "") == "given") {
					label = l.value("text", "");
				}
			}
			const auto &c = i.at("contents");
			if (c.contains("sodium_bromothymol_blue_aq")) {
				CHECK_MESSAGE(label.find("bromothymol blue") != std::string::npos, file << ": " << i.at("id") << " is dyed and its label is " << label);
				++named;
			}
			if (c.contains("iodine_l")) {
				CHECK_MESSAGE(label.find("iodine") != std::string::npos, file << ": " << i.at("id") << " holds iodine and its label is " << label);
				++named;
			}
		}
		CHECK_MESSAGE(named >= 3, file);
	}
}
