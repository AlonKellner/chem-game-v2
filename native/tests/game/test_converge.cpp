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

TEST_CASE("converge: two sets of readings stand apart by their farthest reading, in its instrument's resolutions: an absent mass nought, an absent pH not read (Stage 173)") {
	lab::ConvergeReadings ref, read;
	ref["flask celsius"] = lab::ConvergeReading{ 20.0, 0.1 };
	ref["flask pH"] = lab::ConvergeReading{ 7.0, 0.01 };
	ref["flask water l g"] = lab::ConvergeReading{ 100.0, 0.01 };
	ref["flask uS/cm"] = lab::ConvergeReading{ 200.0, 0.005, true };
	read = ref;
	std::string where;
	CHECK(lab::converge_apart(ref, read, &where) == 0.0);
	CHECK(where.empty());
	read["flask celsius"].value = 20.25; // 2.5 of a tenth of a degree
	read["flask uS/cm"].value = 203.0; // 3 of a half of a hundredth of 200
	CHECK(lab::converge_apart(ref, read, &where) == doctest::Approx(3.0));
	CHECK(where == "flask uS/cm 203 for 200");
	read["flask uS/cm"].value = 200.0;
	CHECK(lab::converge_apart(ref, read, &where) == doctest::Approx(2.5));
	// a solid only one of them holds is nought grams in the other, each way
	read["flask celsius"].value = 20.0;
	read["flask ice s g"] = lab::ConvergeReading{ 0.05, 0.01 };
	CHECK(lab::converge_apart(ref, read, &where) == doctest::Approx(5.0));
	CHECK(where == "flask ice s g 0.05 for 0");
	CHECK(lab::converge_apart(read, ref, &where) == doctest::Approx(5.0));
	CHECK(where == "flask ice s g 0 for 0.05");
	// a pH one of them does not read (a vessel with no solution) is no difference; nor a conductivity of nothing
	read.erase("flask ice s g");
	read.erase("flask pH");
	CHECK(lab::converge_apart(ref, read) == 0.0);
	CHECK(lab::converge_apart(read, ref) == 0.0);
	ref["dish uS/cm"] = lab::ConvergeReading{ 0.0, 0.005, true };
	read["dish uS/cm"] = lab::ConvergeReading{ 1e-17, 0.005, true };
	CHECK(lab::converge_apart(ref, read) < 1e-6);
}

// (Stage 270, GAME_SPEC §13.19) each knob that changes a rate, off: the lab's guided steps read as short ones
TEST_CASE("converge: with transport to a grain off, copper oxide in stirred and still acid for a minute in guided steps reads as at 1/120 s (Stage 270)") {
	converges("rate.json", R"([{"do": "knob", "id": "kinetics.transport", "on": false}, {"do": "stir", "vessel": "stirred", "on": true}, {"do": "wait", "seconds": 60}])",
			{ 1.0 / 120.0, 0.0 });
}

TEST_CASE("converge: with a first crystal's barrier off, the seed bench's clear solutions give up their excess at once, and a minute on read in guided steps as at 1/120 s (Stage 270)") {
	converges("seed.json", R"([{"do": "knob", "id": "kinetics.nucleation", "on": false}, {"do": "stir", "vessel": "stirred", "on": true}, {"do": "wait", "seconds": 60}])",
			{ 1.0 / 120.0, 0.0 });
}

TEST_CASE("converge: with crystals bred by stirring off, the seed bench's stirred seed grows alone, two minutes in guided steps as at 1/120 s (Stage 270)") {
	converges("seed.json",
			R"([{"do": "knob", "id": "kinetics.secondary", "on": false}, {"do": "tip", "species": "copper_sulfate_pentahydrate", "from": "seed2", "to": "stirred", "all": true}, {"do": "stir", "vessel": "stirred", "on": true}, {"do": "wait", "seconds": 120}])",
			{ 1.0 / 120.0, 0.0 });
}

TEST_CASE("converge: with bubbles stirring off, magnesium in the hydrogen bench's acid for half a minute in guided steps reads as at 1/120 s (Stage 270)") {
	converges("hydrogen_volume.json", R"([{"do": "knob", "id": "kinetics.bubbling", "on": false}, {"do": "tip", "species": "magnesium", "from": "jar", "to": "flask", "all": true}, {"do": "wait", "seconds": 30}])",
			{ 1.0 / 120.0, 0.0 });
}
