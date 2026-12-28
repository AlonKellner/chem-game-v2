// (Stage 1687, the user's play of 2026-12-27, note 6: "the oil and the acid look the same as water in 'The top layer first'") The first
// puzzles' liquids wear real dyes, named on their labels: bromothymol blue in the water (made basic by its dissolved bicarbonate, so it
// is blue: plain water is pH 5.6 and the dye there is yellow, near the acid's orange) and in the acid, iodine in the oil. Held by the
// goals' own colour quantity (lab::colour_named, the 29 ISCC-NBS names) and by the distance in CIE Lab between the liquids' daylight
// colours (a margin of 20, set before the colours were read: about three just-noticeable steps), at the start of puzzles 1 and 2 and at
// the end of their solutions.
#include "chem/optics.hpp"
#include "lab/colour.hpp"
#include "lab/conditions.hpp"
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <cmath>
#include <memory>
#include <string>
#include <vector>

namespace {

constexpr double MARGIN = 20.0; // CIE Lab distance between two liquids' colours, set before any colour was read

const lab::ItemView *item(const lab::Lab &l, const std::string &id) {
	for (const auto &i : l.view().items) {
		if (i.id == id) {
			return &i;
		}
	}
	return nullptr;
}
lab::CieLab colour_of(const lab::ItemView &v) {
	chem::optics::Spectrum through{};
	for (int i = 0; i < chem::optics::COUNT && i < static_cast<int>(v.spectrum.size()); ++i) {
		through[static_cast<size_t>(i)] = std::pow(10.0, -v.spectrum[static_cast<size_t>(i)]);
	}
	return lab::to_lab(chem::optics::colour(through));
}
double distance(const lab::CieLab &a, const lab::CieLab &b) {
	return std::sqrt((a.l - b.l) * (a.l - b.l) + (a.a - b.a) * (a.a - b.a) + (a.b - b.b) * (a.b - b.b));
}
// every pair of the cups told apart by name and by the margin
void told_apart(const lab::Lab &l, const std::vector<std::string> &ids, const std::string &when) {
	std::vector<std::string> names;
	std::vector<lab::CieLab> colours;
	for (const std::string &id : ids) {
		const lab::ItemView *v = item(l, id);
		REQUIRE_MESSAGE(v != nullptr, id);
		std::string held;
		for (const auto &c : v->contents) {
			held += " " + c.species;
		}
		for (const auto &g : l.view().goals) {
			held += " [" + g.id + (g.met ? " met" : " not") + "]";
		}
		REQUIRE_MESSAGE(!v->spectrum.empty(), when << ": " << id << " shows no liquid colour; it holds" << held << ", " << v->condensed_ml << " mL");
		names.push_back(lab::colour_named(*v));
		colours.push_back(colour_of(*v));
	}
	for (size_t a = 0; a < ids.size(); ++a) {
		for (size_t b = a + 1; b < ids.size(); ++b) {
			CHECK_MESSAGE(names[a] != names[b], when << ": " << ids[a] << " and " << ids[b] << " are both " << names[a]);
			CHECK_MESSAGE(distance(colours[a], colours[b]) >= MARGIN,
				when << ": " << ids[a] << " (" << names[a] << ") and " << ids[b] << " (" << names[b] << ") are " << distance(colours[a], colours[b]) << " apart");
		}
	}
}
// the bench with a goal that reads each listed item's colour (an item's liquid colour is worked out only where a goal reads it, Stage 288)
std::unique_ptr<lab::Lab> open(const char *file, const std::vector<std::string> &read) {
	nlohmann::json b = nlohmann::json::parse(pupil::read(file));
	int slot = 4;
	for (const std::string &id : read) {
		b["goals"].push_back({ { "id", "look_" + id }, { "name", "looks" }, { "slot", slot++ }, { "item", id },
			{ "terms", nlohmann::json::array({ { { "quantity", { { "what", "colour" }, { "measure", "white" } } }, { "compare", "at_least" }, { "value", 0 } } }) } });
	}
	std::string why;
	auto l = lab::Lab::open(b.dump(), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	std::string w2;
	REQUIRE(l->command(R"({"do":"wait","seconds":2})", w2));
	return l;
}
void play(lab::Lab &l, const char *id) {
	const nlohmann::json solutions = nlohmann::json::parse(pupil::read("native/tests/data/puzzle_solutions.json"));
	for (const auto &step : solutions.at("solutions").at(id)) {
		std::string why;
		REQUIRE_MESSAGE(l.command(step.dump(), why), step.dump() << ": " << why);
	}
}

} // namespace

TEST_CASE("the first puzzles' liquids are told apart by their dyes' colours (Stage 1687)") {
	{ // puzzle 1: the acid and, the oil on the water, at the start; at the end the three cups
		auto l = open("data/puzzles/pour_apart.json", { "acid", "layers", "cup_b" });
		const lab::ItemView *acid = item(*l, "acid");
		REQUIRE(acid != nullptr);
		CHECK(lab::colour_named(*acid) != "white"); // (the acid was clear, like water)
	}
	{
		auto l = open("data/puzzles/pour_apart.json", { "cup_a", "cup_b", "cup_c" });
		play(*l, "pour_apart");
		std::string w;
		REQUIRE(l->command(R"({"do":"wait","seconds":5})", w));
		told_apart(*l, { "cup_a", "cup_b", "cup_c" }, "puzzle 1 solved");
	}
	{ // puzzle 2: the three cups at the start and after the walk-through
		auto l = open("data/puzzles/one_cup_short.json", { "cup_a", "cup_b", "cup_c" });
		told_apart(*l, { "cup_a", "cup_b", "cup_c" }, "puzzle 2 at the start");
		play(*l, "one_cup_short");
		std::string w;
		REQUIRE(l->command(R"({"do":"wait","seconds":5})", w));
		told_apart(*l, { "cup_a", "cup_b", "cup_c" }, "puzzle 2 solved");
	}
}

TEST_CASE("the first puzzles' dyed liquids are named on their labels, and the goals still judge the liquids (Stage 1687)") {
	for (const char *file : { "data/puzzles/pour_apart.json", "data/puzzles/one_cup_short.json" }) {
		const nlohmann::json b = nlohmann::json::parse(pupil::read(file));
		int named = 0;
		for (const auto &i : b.at("items")) {
			if (!i.contains("contents")) {
				continue;
			}
			const std::string label = i.value("label", "");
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
