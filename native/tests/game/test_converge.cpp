// Convergence at any step's length (Stage 116; GAME_SPEC §3, the user's contract: what an instrument reads at long
// steps is what it reads at short ones, within its resolution): short sessions played at steps of several lengths,
// held to the shortest's (lab/converge.hpp; `chem_tool converge` plays the long ones of data/converge/).
#include "lab/converge.hpp"

#include <doctest/doctest.h>

#include <fstream>
#include <sstream>
#include <string>

namespace {

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

int64_t ticks(double seconds) {
	return static_cast<int64_t>(seconds * lab::TICKS_PER_SECOND + 0.5);
}

// each length's run against the first's, within `most` of the instruments' resolutions
void converges(const char *bench, const char *script, std::initializer_list<double> lengths, double most = 1.0) {
	const std::string b = read(std::string("data/benches/") + bench);
	lab::ConvergeRun first;
	bool have = false;
	for (const double s : lengths) {
		const lab::ConvergeRun run = lab::converge_play(b, script, ticks(s));
		REQUIRE_MESSAGE(run.failed.empty(), run.failed);
		if (!have) {
			first = run;
			have = true;
			continue;
		}
		const lab::ConvergeDifference d = lab::converge_compare(first, run, script);
		MESSAGE(std::string(bench) << " at steps of " << s << " s: " << d.worst << " resolutions at most (" << d.where << ")");
		CHECK(d.worst < most);
	}
}

} // namespace

TEST_CASE("converge: the room's carbon dioxide enters the iodine clock's pure water at its rate at steps of 1/120, 1/60 and 0.1 s alike, what is under a quantum of a flow carried (Stage 116)") {
	converges("iodine_clock.json", R"([{"do": "wait", "seconds": 60}])", { 1.0 / 120.0, 1.0 / 60.0, 0.1 });
}

TEST_CASE("converge: a flask over the burner a minute, its heat a network solved over the step: 1/60, 0.1 and 0.5 s alike (at 1 s, warming 2.3 K a second, 0.14 K off: Stage 117 shortens such steps) (Stage 116)") {
	converges("demo.json", R"([{"do": "heat", "burner": "burner", "vessel": "flask"}, {"do": "valve", "burner": "burner", "to": 1}, {"do": "wait", "seconds": 60}])",
			{ 1.0 / 60.0, 0.1, 0.5 });
}

TEST_CASE("converge: copper oxide dissolving in stirred acid for two minutes at steps of 1/60 s to 10 s alike (Stage 116)") {
	converges("rate.json", R"([{"do": "stir", "vessel": "stirred", "on": true}, {"do": "wait", "seconds": 120}])", { 1.0 / 60.0, 1.0, 10.0 });
}

// (Stage 117, GAME_SPEC §3, The step's length; invariant M4) the lab's guided steps (a length of 0) against short ones
TEST_CASE("converge: a flask over the burner a minute in guided steps reads as at 1/120 s (Stage 117)") {
	converges("demo.json", R"([{"do": "heat", "burner": "burner", "vessel": "flask"}, {"do": "valve", "burner": "burner", "to": 1}, {"do": "wait", "seconds": 60}])",
			{ 1.0 / 120.0, 0.0 });
}

TEST_CASE("converge: salt on the ice bath, stirred two minutes in guided steps, melts the ice as at 1/120 s: the heat its melting hid holds the steps short (Stage 117)") {
	converges("freezing_point.json", R"([{"do": "tip", "species": "sodium_chloride", "from": "salt", "to": "bath", "all": true}, {"do": "stir", "vessel": "bath", "on": true}, {"do": "wait", "seconds": 120}])",
			{ 1.0 / 120.0, 0.0 });
}

TEST_CASE("converge: the iodine clock's water takes the room's carbon dioxide for ten minutes in guided steps as at 1/120 s (Stage 117)") {
	converges("iodine_clock.json", R"([{"do": "wait", "seconds": 600}])", { 1.0 / 120.0, 0.0 });
}

TEST_CASE("converge: M4 fires on a guide whose limits are a hundredfold: the flask over the burner reads off (Stage 117)") {
	const std::string b = read("data/benches/demo.json");
	const char *script = R"([{"do": "heat", "burner": "burner", "vessel": "flask"}, {"do": "valve", "burner": "burner", "to": 1}, {"do": "wait", "seconds": 60}])";
	const lab::ConvergeRun reference = lab::converge_play(b, script, ticks(1.0 / 120.0));
	const lab::ConvergeRun loose = lab::converge_play(b, script, 0, [](lab::Lab &l) { l.set_guide_limits(50.0, 3.0, 2.0); });
	REQUIRE(reference.failed.empty());
	REQUIRE(loose.failed.empty());
	const lab::ConvergeDifference d = lab::converge_compare(reference, loose, script);
	MESSAGE("a hundredfold guide: " << d.worst << " resolutions (" << d.where << ")");
	CHECK(d.worst > 1.0);
}
