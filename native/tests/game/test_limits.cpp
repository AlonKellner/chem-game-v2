// Limits a file declares (Stage 214, GAME_SPEC §13.10; §18 D11; the roadmap's T-ED-3): a bench's, a tutorial's or a
// catalogue entry's `limits`, the strictest of them held by the lab it opens (saved, written back), each applied while
// that file is open and no longer; a seed per student.
#include "lab/lab.hpp"
#include "lab/limits.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

#include <fstream>
#include <memory>
#include <sstream>
#include <string>

namespace {

using nlohmann::json;

json bench_file(const std::string &name) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/benches/" + name + ".json");
	REQUIRE_MESSAGE(static_cast<bool>(in), name);
	return json::parse(in);
}

std::unique_ptr<lab::Lab> opened(const json &bench) {
	std::string why;
	auto made = lab::Lab::open(bench.dump(), why);
	REQUIRE_MESSAGE(made != nullptr, why);
	return made;
}

lab::Limits parsed(const json &j) {
	lab::Limits l;
	std::string why;
	REQUIRE_MESSAGE(lab::limits_from(j, l, why), why);
	return l;
}

} // namespace

TEST_CASE("limits: a file's limits read, written back as they were, and joined by the strictest (Stage 214)") {
	const json all = { { "debug", false }, { "readings", "instruments" }, { "instruments", { { "ph", false } } }, { "card_values", false },
		{ "sensing", "instruments" }, { "report_truth", "never" }, { "speed_most", 10.0 }, { "supplies", { "burner" } }, { "seed", "per_student" },
		{ "course", "CHEM101" }, { "assignment", "hydrate" }, { "student", "s1" } };
	const lab::Limits l = parsed(all);
	CHECK(!l.debug);
	CHECK(l.instruments);
	CHECK(l.withholds("ph"));
	CHECK(!l.withholds("celsius"));
	CHECK(!l.card_values);
	CHECK(l.sensing);
	CHECK(!l.report_truth);
	CHECK(l.speed_most == 10.0);
	CHECK(l.per_student);
	CHECK(lab::limits_json(l) == all);
	CHECK(lab::limits_json(lab::Limits{}) == json::object());
	CHECK(parsed(json::object()).none());
	CHECK(parsed({ { "instruments", { { "ph", true } } } }).none()); // a quantity shown is no limit

	// the strictest: a limit on in either is on; the least speed; the supplies both list
	const lab::Limits a = parsed({ { "debug", false }, { "speed_most", 100.0 }, { "supplies", { "burner", "balloon" } }, { "course", "A" } });
	const lab::Limits b = parsed({ { "card_values", false }, { "speed_most", 10.0 }, { "supplies", { "balloon", "spec" } }, { "course", "B" } });
	const lab::Limits both = lab::strictest(a, b);
	CHECK(!both.debug);
	CHECK(!both.card_values);
	CHECK(both.report_truth);
	CHECK(both.speed_most == 10.0);
	CHECK(both.supplies == std::vector<std::string>{ "balloon" });
	CHECK(both.course == "A"); // a name: the first's where it has one
	CHECK(lab::strictest(lab::Limits{}, b) == b);
	CHECK(lab::strictest(a, lab::Limits{}) == a);

	std::string why;
	lab::Limits refused;
	CHECK(!lab::limits_from({ { "speed_most", 0.0 } }, refused, why));
	CHECK(!lab::limits_from({ { "report_truth", "sometimes" } }, refused, why));
	CHECK(why.find("report_truth") != std::string::npos);
}

TEST_CASE("limits: a student's seed is the course's, the assignment's and the student's, the same on every machine (Stage 214)") {
	const uint64_t one = lab::student_seed("CHEM101", "hydrate", "s1");
	CHECK(one == lab::student_seed("CHEM101", "hydrate", "s1"));
	CHECK(one != lab::student_seed("CHEM101", "hydrate", "s2"));
	CHECK(one != lab::student_seed("CHEM101", "alum", "s1"));
	CHECK(one != lab::student_seed("CHEM102", "hydrate", "s1"));
	CHECK(lab::student_seed("ab", "c", "d") != lab::student_seed("a", "bc", "d")); // each name ended, so none runs into the next
	// pinned: SHA-256 is the same everywhere, so a change here is a change of every student's bench
	CHECK(one == 18083896924826256397ULL); // hashlib.sha256(b"chem-student-seed/1\0CHEM101\0hydrate\0s1\0"), its first eight bytes little-endian
}

TEST_CASE("limits: a bench's limits are the lab's: saved, loaded, written back; the screen's not digested, sensing digested (Stage 214)") {
	json bench = bench_file("hydrate");
	auto plain = opened(bench);
	CHECK(plain->view().limits.none());

	bench["limits"] = { { "debug", false }, { "card_values", false }, { "report_truth", "never" }, { "speed_most", 10.0 }, { "instruments", { { "ph", false } } } };
	auto shown = opened(bench);
	CHECK(!shown->view().limits.debug);
	CHECK(shown->view().limits.withholds("ph"));
	CHECK(shown->digest() == plain->digest()); // the screen's limits change what is shown, not the lab

	std::string why;
	auto loaded = lab::Lab::load(shown->save(), why);
	REQUIRE_MESSAGE(loaded != nullptr, why);
	CHECK(loaded->view().limits == shown->view().limits);
	CHECK(loaded->save() == shown->save());
	const std::string back = shown->bench(why);
	REQUIRE_MESSAGE(!back.empty(), why);
	CHECK(opened(json::parse(back))->view().limits == shown->view().limits);

	bench["limits"]["sensing"] = "instruments";
	auto sensed = opened(bench);
	CHECK(sensed->view().limits.sensing);
	CHECK(sensed->digest() != plain->digest()); // what parts read is the lab's
	auto sensed_again = lab::Lab::load(sensed->save(), why);
	REQUIRE_MESSAGE(sensed_again != nullptr, why);
	CHECK(sensed_again->view().limits == sensed->view().limits);
	CHECK(sensed_again->digest() == sensed->digest());
}

TEST_CASE("limits: a file's readings by instruments, and its supplies, from the limits (Stage 214)") {
	json bench = bench_file("fizz");
	REQUIRE(!opened(bench)->view().instruments);
	REQUIRE(opened(bench)->view().supplies.size() == 1);
	bench["limits"] = { { "readings", "instruments" }, { "supplies", json::array() } };
	auto l = opened(bench);
	CHECK(l->view().instruments);
	CHECK(l->view().supplies.empty());
	bench["limits"]["supplies"] = { "balloon" };
	CHECK(opened(bench)->view().supplies.size() == 1);
}

TEST_CASE("limits: a per-student bench draws its seed from the student the screen names, and opens at its own seed with none (Stage 214)") {
	json bench = bench_file("hydrate");
	const uint64_t own = bench.at("seed").get<uint64_t>();
	bench["limits"] = { { "seed", "per_student" }, { "course", "CHEM101" }, { "assignment", "hydrate" } };
	CHECK(opened(bench)->view().seed == own);
	bench["limits"]["student"] = "s1";
	auto s1 = opened(bench);
	CHECK(s1->view().seed == lab::student_seed("CHEM101", "hydrate", "s1"));
	CHECK(opened(bench)->digest() == s1->digest()); // the same student, the same lab
	bench["limits"]["student"] = "s2";
	auto s2 = opened(bench);
	CHECK(s2->view().seed == lab::student_seed("CHEM101", "hydrate", "s2"));
	CHECK(s2->digest() != s1->digest());
	std::string why;
	auto loaded = lab::Lab::load(s1->save(), why); // the save holds the student and the seed: it needs nothing else
	REQUIRE_MESSAGE(loaded != nullptr, why);
	CHECK(loaded->view().seed == s1->view().seed);
	CHECK(loaded->view().limits.student == "s1");
}
