// Each reason's share (Stage 332, GAME_SPEC §13.7 Each reason's share, §18 D34; docs/TDD_332_SHARES.md): Shapley's
// values at their closed forms, D34 and its self-test, an experiment measured end to end, the trust page's and the lab
// report's tables
#include "lab/shares.hpp"

#include "lab/play.hpp"
#include "lab/report_doc.hpp"
#include "lab/tables.hpp"
#include "lab/trust.hpp"
#include "lab/ui.hpp"

#include "../support/pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <set>
#include <string>
#include <thread>
#include <vector>

namespace {

using lab::shares::Experiment;
using lab::shares::Item;
using lab::shares::Player;
using pupil::read;

// a measure as a person would check it: three reasons, one untouched; real 1.0, ideal 0.4, the shares 0.5 and 0.1
Experiment made() {
	Experiment e;
	e.against = "textbook";
	e.reasons = { "loss.room", "wall.capacity", "probe.capacity" };
	e.untouched = { "probe.capacity" };
	e.players = { Player{ "loss.room", { "loss.room" } }, Player{ "the rest", { "wall.capacity" } } };
	e.runs = 6;
	e.items = { Item{ "the heat", "J", true, false, 10.0, 0.5, 1.0, 0.4, { 0.5, 0.1 } } };
	return e;
}

std::optional<std::string> data_file(const std::string &path) {
	return read("data/" + path);
}

} // namespace

TEST_CASE("shares: the first reason whose being on lets it play is found, the same on any threads, and none is begun once it is known (Stage 1660)") {
	for (const int jobs : { 1, 2, 4, 8 }) {
		for (const std::vector<size_t> &play : { std::vector<size_t>{ 1, 10, 22 }, { 0 }, { 33 }, { 7, 8 }, {} }) { // (the first: copper_cycle's own round of 34)
			std::atomic<int> asked{ 0 };
			const size_t first = lab::shares::first_that_plays(34, jobs, [&](size_t i) {
				++asked;
				const bool yes = std::find(play.begin(), play.end(), i) != play.end();
				std::this_thread::sleep_for(std::chrono::milliseconds(i % 3 == 1 ? 6 : 2)); // (a later one may end before an earlier)
				return yes;
			});
			CHECK(first == (play.empty() ? 34 : play.front()));
			CHECK(asked.load() >= static_cast<int>(std::min<size_t>(first + 1, 34)));
			if (jobs == 1) {
				CHECK(asked.load() == static_cast<int>(std::min<size_t>(first + 1, 34)));
			}
			if (!play.empty() && play.front() == 1) {
				CHECK(asked.load() < 34);
			}
		}
	}
	CHECK(lab::shares::first_that_plays(0, 4, [](size_t) { return true; }) == 0);
}

TEST_CASE("shares: Shapley's values at their closed forms: additive, an interaction split evenly, a dummy, and efficiency (Stage 332)") {
	// additive: each its own
	std::vector<double> phi = lab::shares::shapley(2, { 0.0, 3.0, 5.0, 8.0 });
	CHECK(phi[0] == doctest::Approx(3.0));
	CHECK(phi[1] == doctest::Approx(5.0));
	// an interaction alone (only both together move it): split evenly
	phi = lab::shares::shapley(2, { 0.0, 0.0, 0.0, 1.0 });
	CHECK(phi[0] == doctest::Approx(0.5));
	CHECK(phi[1] == doctest::Approx(0.5));
	// a dummy (player 2 moves nothing) has none; efficiency over five players of any values
	std::vector<double> f(8);
	for (uint32_t s = 0; s < 8; ++s) {
		f[s] = ((s & 1) != 0 ? 2.0 : 0.0) + ((s & 2) != 0 ? -1.0 : 0.0) + ((s & 3) == 3 ? 0.5 : 0.0);
	}
	phi = lab::shares::shapley(3, f);
	CHECK(phi[2] == 0.0);
	CHECK(phi[0] == doctest::Approx(2.25));
	CHECK(phi[1] == doctest::Approx(-0.75));
	std::vector<double> g(32);
	for (uint32_t s = 0; s < 32; ++s) {
		g[s] = 1.0 / (1.0 + s) + 0.3 * (s % 7) - (s * s) * 0.01;
	}
	phi = lab::shares::shapley(5, g);
	double sum = 0.0;
	for (const double v : phi) {
		sum += v;
	}
	CHECK(sum == doctest::Approx(g[31] - g[0]));
}

TEST_CASE("shares: D34 holds where the shares and the method's own add to the real value and each reason is named once, and fires on a share changed, a knob named twice, or one the catalogue does not know (Stage 332: D34)") {
	Experiment e = made();
	CHECK(lab::shares::check_D34(e).empty());
	Experiment changed = e;
	changed.items[0].shares[1] = 0.2;
	CHECK(lab::shares::check_D34(changed).find("add to") != std::string::npos);
	Experiment twice = e;
	twice.subjects = { "loss.room" };
	CHECK(lab::shares::check_D34(twice).find("named 2 times") != std::string::npos);
	Experiment unknown = e;
	unknown.reasons.push_back("no.such.knob");
	CHECK(lab::shares::check_D34(unknown).find("no knob") != std::string::npos);
	Experiment short_of = e;
	short_of.items[0].shares.pop_back();
	CHECK(lab::shares::check_D34(short_of).find("shares for 2 players") != std::string::npos);
	// kept and read back the same
	lab::shares::Shares all{ { "x", e } }, back;
	std::string why;
	REQUIRE_MESSAGE(lab::shares::read(lab::shares::to_json(all), back, why), why);
	CHECK(back == all);
	CHECK_FALSE(lab::shares::read("{\"format\": \"chem-times/1\"}", back, why));
}

TEST_CASE("shares: a kept measure against its golden record's report line: within a tenth of its gap, or beyond; an item gone (Stage 332)") {
	const Experiment e = made();
	const auto line = [](double answer) {
		return nlohmann::json{ { "do", "the report" }, { "readings", { { "report: the heat answer", { 10.0 + answer, 0.5 } }, { "report: the heat truth", { 10.0, 0.5 } } } } }.dump();
	};
	CHECK(lab::shares::drift(e, line(1.0)).empty());
	CHECK(lab::shares::drift(e, line(1.05)).empty()); // (a tenth of the gap, 0.6, is 0.06)
	CHECK(lab::shares::drift(e, line(1.1)).find("kept") != std::string::npos);
	CHECK(lab::shares::drift(e, "{\"readings\": {}}").find("not in its report") != std::string::npos);
	const std::map<std::string, lab::shares::Reported> r = lab::shares::reported(line(1.0));
	REQUIRE(r.count("the heat") == 1);
	CHECK(*r.at("the heat").answer == doctest::Approx(11.0));
}

TEST_CASE("shares: the thermometer's pair measured: its one reason, the probe's capacity, is the whole of the gap; D34 holds (Stage 332)") {
	Experiment e;
	std::string why;
	lab::shares::Options options;
	options.jobs = 2;
	REQUIRE_MESSAGE(lab::shares::measure(read("data/experiments.json"), data_file, "thermometer_ideal", options, e, why), why);
	REQUIRE_MESSAGE(e.unmeasured.empty(), e.unmeasured);
	CHECK(e.against == "pair");
	CHECK(e.reasons == std::vector<std::string>{ "probe.capacity" });
	REQUIRE(e.players.size() == 1);
	CHECK(e.players[0].knobs == std::vector<std::string>{ "probe.capacity" });
	REQUIRE(e.items.size() == 1); // (the ideal thermometer's item reads the ideal lab: no knob of the real lab moves it)
	const Item &i = e.items[0];
	CHECK_FALSE(i.error);
	CHECK(i.real == doctest::Approx(50.4).epsilon(0.01)); // (Stage 924: 49.0 until its round floors; the user, 2026-12-23, inbox request 693)
	CHECK(i.ideal == doctest::Approx(59.8).epsilon(0.01));
	CHECK(i.shares[0] == doctest::Approx(i.real - i.ideal));
	CHECK(lab::shares::check_D34(e).empty());
	const std::vector<lab::shares::Row> rows = lab::shares::rows(e, i);
	REQUIRE(rows.size() == 2);
	CHECK(rows[0].reason == "a thermometer's own heat");
	CHECK(rows[0].of_whole == doctest::Approx(1.0));
	CHECK(rows[1].own);
}

// (Stage 428: V5 made the textbook's reasons 32; a 32-bit mask of them all, 1 << 32, was undefined and off nothing:
// every smoke against the textbook failed D34, "loss.room is named 0 times") Vinegar against the textbook, as the
// smoke measures it (one player, a minute's budget): its reasons past 31, each named once
TEST_CASE("shares: an experiment against the textbook's 32 reasons or more is measured with each named once (Stage 428)") {
	Experiment e;
	std::string why;
	lab::shares::Options options;
	options.jobs = 2;
	options.budget.most_players = 1;
	options.budget.cpu_s = 60.0;
	REQUIRE_MESSAGE(lab::shares::measure(read("data/experiments.json"), data_file, "vinegar", options, e, why), why);
	CHECK(e.reasons.size() >= 32);
	CHECK(e.unmeasured.empty());
	CHECK(lab::shares::check_D34(e) == "");
}

// ctest: threads 4
TEST_CASE("shares: freezing point measured: with nucleation off its tutorial does not play, nor (Stage 362) with an ideal electrolyte, nor (Stage 386) with water frozen at once, so those are its subjects; its worked answers' errors are measured (Stage 344)") {
	Experiment e;
	std::string why;
	lab::shares::Options options;
	options.jobs = 4;
	REQUIRE_MESSAGE(lab::shares::measure(read("data/experiments.json"), data_file, "freezing_point", options, e, why), why);
	CHECK(e.subjects == std::vector<std::string>{ "kinetics.nucleation", "activity.electrolyte", "kinetics.instant" }); // (Stage 362: gamma 1 moves its depression past its check; Stage 386: water frozen at once, no supercooling)
	CHECK(e.unmeasured.empty());
	REQUIRE(e.items.size() == 2); // (Stage 344) the freezing point and the constant, each the answer less its truth
	for (const lab::shares::Item &i : e.items) {
		CHECK(i.error);
		CHECK(std::abs(i.real) > 0.1); // the rebound reads low: the jump from deep supercooling freezes a tenth of the water
	}
	CHECK(lab::shares::check_D34(e).empty());
}

TEST_CASE("shares: the trust page shows each item's table under its second section, and why where none was measured; the lab report's Discussion the same for the experiment it plays (Stage 332)") {
	Experiment heat = made();
	Experiment none;
	none.against = "textbook";
	none.unmeasured = "no item of its report is a number of the real lab";
	const std::string kept = lab::shares::to_json({ { "beer", heat }, { "calorimeter", none } });
	// the trust page
	lab::trust::Data data{ read("data/simplifications.json"), read("data/sources.json"), read("data/instruments.json"), {}, kept };
	const nlohmann::json c = nlohmann::json::parse(read("data/experiments.json"));
	std::string why;
	int pages = 0; // (Stage 1508) both read: one renamed would take its checks away without a word
	for (const nlohmann::json &x : c.at("experiments")) {
		const std::string id = x.at("id").get<std::string>();
		if (id != "beer" && id != "calorimeter") {
			continue;
		}
		++pages;
		lab::trust::Experiment e{ id, x.value("title", std::string()), x.value("summary", std::string()), read("data/" + x.at("bench").get<std::string>()),
			read("data/" + x.at("tutorial").get<std::string>()), "", x.at("bench").get<std::string>(), x.at("tutorial").get<std::string>() };
		lab::doc::Document d;
		REQUIRE_MESSAGE(lab::trust::page(e, data, lab::builtin_tables(), d, why), why);
		const std::string md = lab::doc::markdown(d);
		const size_t second = md.find("## Where it differs from the textbook"), third = md.find("## Where it differs from reality");
		REQUIRE(second != std::string::npos);
		const std::string section = md.substr(second, third - second);
		if (id == "beer") {
			CHECK(section.find("the heat: the answer is off by +1 J (+10 % of the truth)") != std::string::npos);
			CHECK(section.find("| heat lost to the room | +0.5 | 50 % |") != std::string::npos);
			CHECK(section.find("| the rest: the glass's heat capacity | +0.1 | 10 % |") != std::string::npos);
			CHECK(section.find("| *the method's own* | 0.4 | 40 % |") != std::string::npos);
		} else {
			CHECK(section.find("not measured: no item of its report is a number of the real lab") != std::string::npos);
		}
	}
	CHECK(pages == 2);
	// the lab report of a session of Beer's experiment
	pupil::Pupil p("data/benches/beer.json", "data/tutorials/beer.json");
	p.ui->record("test");
	REQUIRE_MESSAGE(p.ui->experiments(read("data/experiments.json"), why,
							[&](const std::string &path) -> std::optional<std::string> { return path == "shares.json" ? std::optional<std::string>(kept) : read("data/" + path); }),
			why);
	pupil::follow_through(p, 600);
	const std::string md = lab::doc::markdown(p.ui->lab_report());
	const size_t discussion = md.find("## Discussion");
	REQUIRE(discussion != std::string::npos);
	CHECK(md.find("What makes this method miss", discussion) != std::string::npos);
	CHECK(md.find("| heat lost to the room | +0.5 | 50 % |", discussion) != std::string::npos);
}

TEST_CASE("shares: the pending list names an experiment a line, its first word, a note after '#' (Stage 416)") {
	const std::set<std::string> ids = lab::shares::pending_ids(
			"# experiments whose golden record moved\n\nbeer  # moved on stage-416\n  alum\t# x\r\n# gone  # y\ncell");
	CHECK(ids == std::set<std::string>{ "alum", "beer", "cell" });
	CHECK(lab::shares::pending_ids("").empty());
	CHECK(lab::shares::pending_ids("# a\n   \n#b c\n").empty());
}
