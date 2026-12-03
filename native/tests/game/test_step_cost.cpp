// Where a step's cost goes, and the settlings a lab's steps make (Stage 149, GAME_SPEC §3, Speed across the board;
// docs/TDD_149_CORPUS.md): a host's clock on the parts of a lab's steps (Lab::costs) and an observer of its settlings
// (Lab::set_settle_observer), neither of them state.
#include "chem/sim.hpp"
#include "lab/lab.hpp"

#include <doctest/doctest.h>

#include <cstdlib>
#include <fstream>
#include <map>
#include <memory>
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

int readings = 0; // a clock that counts its readings: a part's cost is then how often it was timed

} // namespace

TEST_CASE("step cost: a lab with a clock on its steps' parts and an observer of its settlings is the lab without them, digest for digest; its costs name the core's parts, its checks and its own passes (Stage 149)") {
	std::string why;
	std::unique_ptr<lab::Lab> plain = lab::Lab::open(read("data/benches/demo.json"), why);
	REQUIRE_MESSAGE(plain != nullptr, why);
	std::unique_ptr<lab::Lab> watched = lab::Lab::open(read("data/benches/demo.json"), why);
	REQUIRE_MESSAGE(watched != nullptr, why);
	for (const auto &[part, cost] : watched->costs()) {
		CHECK_MESSAGE(cost == 0.0, part); // (no clock: nothing measured)
	}
	int settlings = 0, moved = 0;
	watched->set_settle_observer([&](const chem::Settled &s) {
		++settlings;
		moved += *s.before == *s.after ? 0 : 1;
		CHECK(s.meta != nullptr);
		CHECK(s.rounds >= 1);
		CHECK(s.before->energy == s.after->energy); // (a settling moves no energy)
	});
	readings = 0;
	watched->set_cost_clock([] { return static_cast<double>(++readings); });
	// malachite heated in the flask, a minute of it: its gas, its water boiling off, the flask's air settling with them
	for (const char *command : { R"({"do": "heat", "burner": "burner", "vessel": "flask"})", R"({"do": "tip", "species": "malachite", "from": "jar", "to": "flask", "all": true})",
				 R"({"do": "valve", "burner": "burner", "to": 1})" }) {
		REQUIRE_MESSAGE(plain->command(command, why), why);
		REQUIRE_MESSAGE(watched->command(command, why), why);
	}
	for (int k = 0; k < 6; ++k) {
		REQUIRE_MESSAGE(plain->run(static_cast<int64_t>(10 * lab::TICKS_PER_SECOND), why), why);
		REQUIRE_MESSAGE(watched->run(static_cast<int64_t>(10 * lab::TICKS_PER_SECOND), why), why);
		REQUIRE(plain->digest() == watched->digest());
		REQUIRE(plain->step() == watched->step());
	}
	CHECK(settlings > 0);
	CHECK(moved == settlings); // (told only of a cell it moved)
	std::map<std::string, double> cost;
	double sum = 0.0;
	for (const auto &[part, seconds] : watched->costs()) {
		CHECK(cost.count(part) == 0);
		cost[part] = seconds;
		sum += seconds;
	}
	CHECK(cost.size() == chem::COSTS + 2);
	for (size_t k = 0; k < chem::COSTS; ++k) {
		CHECK(cost.count(chem::cost_name(static_cast<chem::Cost>(k))) == 1);
	}
	CHECK(cost["equilibria"] > 0.0);
	CHECK(cost["closure"] > 0.0);
	CHECK(cost["heat"] > 0.0);
	CHECK(cost["guide"] > 0.0);
	CHECK(cost["lab"] > 0.0);
	const char *checks = std::getenv("LAB_CHECK");
	if (checks == nullptr || std::string(checks) != "0") { // (LAB_CHECK=0, the sanitizer build: no lab checks, Stage 68)
		CHECK(cost["check"] > 0.0);
	}
	CHECK(sum > 0.0);
	CHECK(sum < static_cast<double>(readings)); // (each reading closes at most one part's span)
	for (const auto &[part, seconds] : plain->costs()) {
		CHECK_MESSAGE(seconds == 0.0, part);
	}
	watched->clear_costs();
	for (const auto &[part, seconds] : watched->costs()) {
		CHECK_MESSAGE(seconds == 0.0, part);
	}
	// a save holds neither: a lab loaded from it measures nothing and tells no one
	std::unique_ptr<lab::Lab> loaded = lab::Lab::load(watched->save(), why);
	REQUIRE_MESSAGE(loaded != nullptr, why);
	const int before = settlings;
	REQUIRE_MESSAGE(loaded->run(static_cast<int64_t>(5 * lab::TICKS_PER_SECOND), why), why);
	CHECK(settlings == before);
	for (const auto &[part, seconds] : loaded->costs()) {
		CHECK_MESSAGE(seconds == 0.0, part);
	}
}
