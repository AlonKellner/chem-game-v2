// (Stage 822, docs/TDD_822_FAILURE_NAMED.md) An invariant's failure named where the lab stopped, and enough kept to
// replay it: the user, 2026-12-22: "Why doesn't the debug export include the invariant that failed with info about
// it?" A save from a stopped lab held only "an invariant failed (the readout names it)", and a replay went blind.
#include "lab/journal.hpp"
#include "lab/lab.hpp"
#include "lab/schema.hpp"
#include "lab/ui.hpp"
#include <doctest/doctest.h>
#include <nlohmann/json.hpp>
#include <fstream>
#include <sstream>
#include <string>

namespace {
using json = nlohmann::json;

std::string read(const std::string &path) {
	std::ifstream f(std::string(CHEM_REPO_ROOT) + "/" + path);
	std::stringstream s;
	s << f.rdbuf();
	return s.str();
}

// the demo's lab, a step in, its save corrupted HOW
std::string corrupted(const std::string &how, std::string &why) {
	auto l = lab::Lab::open(read("data/benches/demo.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	REQUIRE(l->advance(1, why));
	json s = json::parse(l->save());
	for (json &cell : s["cells"]) {
		if (cell["name"] != "flask") {
			continue;
		}
		if (how == "energy") {
			cell["energy"] = -cell["energy"].get<int64_t>() - 1000000000000LL;
		} else if (how == "volume") {
			cell["volume"] = 1;
		} else {
			for (json &v : cell["amount"]) {
				if (v.get<int64_t>() > 0) {
					v = -v.get<int64_t>();
					break;
				}
			}
		}
	}
	return s.dump();
}
} // namespace

// (Stage 962) it needs the lab's checks: under the sanitizers (LAB_CHECK=0 for every other case) the corrupted lab ran on
// unchecked and the case failed at its REQUIRE (main's ASan run 51267091807)
// ctest: checks
TEST_CASE("failure named: a lab stopped on an invariant names it, and the screen's export holds it with its journal's last records and the lab as the failing step began, which loads and fails on its next step; the journal replays to the same failure (Stage 822)") {
	std::string why;
	// a corrupted state: the flask's energy taken below absolute zero (T3), placed on a screen that records
	std::unique_ptr<lab::Ui> first = lab::Ui::open(read("data/benches/demo.json"), why);
	REQUIRE_MESSAGE(first != nullptr, why);
	json point = json::parse(first->resume_point());
	point["save"] = corrupted("energy", why);
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(point.dump(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->record("test_failure_named");
	CHECK(ui->lab().failure().empty()); // (a lab that runs names none)
	for (int k = 0; k < 300 && !ui->lab().failed(); ++k) {
		ui->frame(1.0 / 30.0);
	}
	REQUIRE(ui->lab().failed());

	// the lab names it: its id and GAME_SPEC §18's name, the readout's message, the step and clock, the cell and vessel
	const json f = json::parse(ui->lab().failure());
	CHECK(f.at("invariant") == "T3");
	CHECK(f.at("name").get<std::string>().find("T > 0") != std::string::npos);
	CHECK(f.at("message").get<std::string>().rfind("an invariant failed: T3: step ", 0) == 0);
	CHECK(f.at("vessel") == "flask");
	CHECK(f.at("cell_name") == "flask");
	CHECK(f.at("step").get<int64_t>() >= 0);
	CHECK(f.at("from_ticks").get<int64_t>() < f.at("ticks").get<int64_t>());

	// the export holds it, and its schema knows it
	const std::string exported = ui->resume_point();
	CHECK_MESSAGE(lab::schema::check(exported, "chem-resume/1", why), why);
	const json e = json::parse(exported).at("failure");
	CHECK(e.at("invariant") == "T3");
	CHECK(e.at("journal").get<std::string>().find(R"("r":"open")") != std::string::npos);
	REQUIRE_MESSAGE(e.contains("before"), e.value("before_why", std::string()));

	// the lab as the failing step began: it loads, at that clock, and fails on its next step as the screen's did
	std::unique_ptr<lab::Lab> before = lab::Lab::load(e.at("before").get<std::string>(), why);
	REQUIRE_MESSAGE(before != nullptr, why);
	CHECK(before->ticks() == f.at("from_ticks").get<int64_t>());
	CHECK_FALSE(before->failed());
	before->advance(1, why);
	REQUIRE(before->failed());
	const json again = json::parse(before->failure());
	CHECK(again.at("invariant") == "T3");
	CHECK(again.at("violation") == f.at("violation"));

	// the journal replays to the same failure: its records (the run up to the failing step, then `fail`) bring a lab
	// of its own to where that step began, and that step fails there as the screen's did
	std::unique_ptr<lab::Replay> replay = lab::Replay::open(e.at("journal").get<std::string>(), why);
	REQUIRE_MESSAGE(replay != nullptr, why);
	replay->set_checking(true);
	while (replay->step()) {
	}
	CHECK_MESSAGE(replay->difference().empty(), replay->difference());
	REQUIRE(replay->lab() != nullptr);
	CHECK(replay->lab()->ticks() == f.at("from_ticks").get<int64_t>());
	replay->lab()->advance(1, why);
	REQUIRE(replay->lab()->failed());
	CHECK(json::parse(replay->lab()->failure()).at("violation") == f.at("violation"));

	// (a lab placed again names nothing)
	std::unique_ptr<lab::Lab> copy = before->copy();
	CHECK(copy->failure().empty());
}
