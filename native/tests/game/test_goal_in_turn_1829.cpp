// (Stage 1829, GAME_SPEC §13.5 "A goal in its turn") a goal that says "after" counts only once the kept goal it names has been
// reached; and puzzle 43, "Blue, yellow, blue", asked in its written order.
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <memory>
#include <string>
#include <vector>

namespace {

using nlohmann::json;

const char *const BENCH = "data/puzzles/blue_yellow_blue.json";

std::unique_ptr<lab::Lab> open(const std::string &bench) {
	std::string why;
	auto l = lab::Lab::open(bench, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
// so many mL of the acid or the soda into the cup, and half a minute for the colour
void pour(lab::Lab &l, const std::string &from, double ml) {
	std::string why;
	REQUIRE_MESSAGE(l.command(json{ { "do", "pour" }, { "from", from }, { "to", "cup" }, { "ml", ml } }.dump(), why), why);
	REQUIRE_MESSAGE(l.command(R"({"do": "wait", "seconds": 30})", why), why);
}
// the goals in order: 'x' met, '.' open
std::string met(const lab::Lab &l) {
	std::string out;
	for (const lab::Goal &g : l.view().goals) {
		out += g.met ? 'x' : '.';
		CHECK_FALSE(g.lost);
	}
	return out;
}
double progress(const lab::Lab &l, size_t k) {
	return l.view().goals.at(k).progress;
}

} // namespace

TEST_CASE("goal in its turn: puzzle 43 asks blue, then yellow, then blue again: the cup opens yellow and no goal is met; each is met in its turn and the first two stay so (Stage 1829)") {
	auto l = open(pupil::read(BENCH));
	std::string why;
	REQUIRE(l->command(R"({"do": "wait", "seconds": 5})", why));
	CHECK(met(*l) == "..."); // yellow already: it counts for nothing before the first blue
	CHECK(progress(*l, 1) == 0.0);
	CHECK(progress(*l, 2) == 0.0);
	pour(*l, "soda", 2);
	CHECK(met(*l) == "x..");
	CHECK(progress(*l, 1) < 0.1);
	CHECK(progress(*l, 2) == 0.0); // blue now, but the yellow has not been
	pour(*l, "acid", 4);
	CHECK(met(*l) == "xx.");
	CHECK(progress(*l, 2) < 0.1); // measured from the yellow, where its turn came
	pour(*l, "soda", 4);
	CHECK(met(*l) == "xxx");
}

TEST_CASE("goal in its turn: puzzle 43 forgives: acid first does no harm, nor a drop of acid that does not turn the blue, nor soda twice (Stage 1829)") {
	auto l = open(pupil::read(BENCH));
	pour(*l, "acid", 2);
	CHECK(met(*l) == "...");
	pour(*l, "soda", 2.5);
	pour(*l, "soda", 2.5);
	CHECK(met(*l) == "x..");
	pour(*l, "acid", 0.5);
	CHECK(met(*l) == "x..");
	pour(*l, "acid", 4);
	CHECK(met(*l) == "xx.");
	pour(*l, "soda", 4);
	CHECK(met(*l) == "xxx");
}

TEST_CASE("goal in its turn: saved between the blue and the yellow and loaded, the lab goes on from there, and saves as the same text; the bench opened again begins at the first (Stage 1829)") {
	auto l = open(pupil::read(BENCH));
	pour(*l, "soda", 2);
	REQUIRE(met(*l) == "x..");
	const std::string saved = l->save();
	std::string why;
	auto again = lab::Lab::load(saved, why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(met(*again) == "x..");
	CHECK(progress(*again, 1) == progress(*l, 1));
	CHECK(again->save() == saved);
	pour(*again, "acid", 4);
	pour(*again, "soda", 4);
	CHECK(met(*again) == "xxx");
	CHECK(met(*open(pupil::read(BENCH))) == "...");
}

TEST_CASE("goal in its turn: an \"after\" that names no goal, a later goal, itself, or a goal that is not kept is refused as the bench opens, naming the goal (Stage 1829)") {
	const json bench = json::parse(pupil::read(BENCH));
	const auto refused = [&](const json &b) {
		std::string why;
		const auto l = lab::Lab::open(b.dump(), why);
		CHECK(l == nullptr);
		CHECK_MESSAGE(why.find("\"after\"") != std::string::npos, why);
		CHECK_MESSAGE(why.find("\"yellow\"") != std::string::npos, why);
	};
	for (const json &wrong : { json("green"), json("blue_again"), json("yellow") }) {
		json b = bench;
		b["goals"][1]["after"] = wrong;
		refused(b);
	}
	json b = bench;
	b["goals"][0].erase("kept");
	refused(b);
}

TEST_CASE("goal in its turn at a person's pace: the card of a goal whose turn has not come says what comes first, and no longer once that is met (Stage 1829)") {
	std::string why;
	auto ui = lab::Ui::open(pupil::read(BENCH), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const auto frames = [&](int n) {
		for (int k = 0; k < n; ++k) {
			ui->frame(1.0 / 60.0);
			ui->draw();
		}
	};
	const auto over = [&](const std::string &name) {
		float x = 0.0f, y = 0.0f;
		REQUIRE_MESSAGE(ui->locate(name, x, y), name);
		for (int f = 1; f <= 30; ++f) {
			const float s = static_cast<float>(f) / 30.0f;
			ui->pointer(960.0f + (x - 960.0f) * s, 540.0f + (y - 540.0f) * s, false);
			frames(1);
		}
		frames(60);
	};
	frames(30);
	std::string row;
	for (const lab::a11y::Element &e : ui->elements()) {
		if (e.name.rfind("goals:", 0) == 0 && e.name.find("yellow") != std::string::npos) {
			row = e.name;
		}
	}
	REQUIRE_MESSAGE(!row.empty(), "no row of the goal \"yellow\"");
	over(row);
	CHECK(ui->draw().text.find("after: first blue") != std::string::npos);
	pour(ui->lab(), "soda", 2);
	frames(30);
	CHECK(ui->draw().text.find("after: first blue") == std::string::npos);
}
