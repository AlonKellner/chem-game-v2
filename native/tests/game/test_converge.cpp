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
