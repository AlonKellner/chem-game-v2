// A session's record of what was measured (Stage 147, GAME_SPEC §13, A record's readings; §18 D4; lab/record.hpp): what instruments
// read after each command, and a record compared with a run reading by reading, in resolutions
#include "lab/lab.hpp"
#include "lab/record.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace {

using json = nlohmann::json;

std::string text_of(const std::string &path) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + path);
	REQUIRE_MESSAGE(static_cast<bool>(in), path);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

// the pressure session's first commands played, a record's line after each
std::vector<json> played(size_t commands) {
	const json session = json::parse(text_of("data/sessions/pressure.json"), nullptr, true, true);
	std::string why;
	const std::unique_ptr<lab::Lab> l = lab::Lab::open(text_of("data/benches/pressure.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	l->set_checking(false);
	std::vector<json> lines;
	for (const json &command : session.at("script")) {
		if (lines.size() == commands) {
			break;
		}
		json plain = command;
		plain.erase("note");
		REQUIRE_MESSAGE(l->command(plain.dump(), why), why);
		lines.push_back(json::parse(lab::record_line(static_cast<int>(lines.size()), plain.at("do").get<std::string>(),
				lab::record_readings_json(lab::record_readings(l->view())))));
	}
	return lines;
}

std::string text(const std::vector<json> &lines) {
	std::string out;
	for (const json &line : lines) {
		out += line.dump() + "\n";
	}
	return out;
}

} // namespace

TEST_CASE("record: what a session's record holds is what instruments read of each vessel and when the lab warned; the session's own record is its readings (Stage 147)") {
	const std::vector<json> lines = played(18);
	REQUIRE(lines.size() == 18);
	// each vessel's temperature to 0.1 C, its pressure to 0.1 kPa, a substance's mass to 0.01 g, a conductivity to a share
	const json &first = lines.front().at("readings");
	CHECK(first.at("flask celsius").at(1).get<double>() == doctest::Approx(0.1));
	CHECK(first.at("flask kPa").at(1).get<double>() == doctest::Approx(0.1));
	CHECK(first.at("bottle water l g").at(0).get<double>() == doctest::Approx(200.0).epsilon(0.001));
	CHECK(first.at("bottle water l g").at(1).get<double>() == doctest::Approx(0.01));
	CHECK(first.at("bottle uS/cm").size() == 3);
	CHECK(first.at("bottle uS/cm").at(2).get<bool>());
	// no warning yet at the start; by the end its stopper has popped and its bottle burst, each at its time
	CHECK(!first.contains("warning 1 s"));
	const json &last = lines.back().at("readings");
	REQUIRE(last.contains("warning 1 s"));
	REQUIRE(last.contains("danger 1 s"));
	CHECK(last.at("danger 1 s").at(0).get<double>() > last.at("warning 1 s").at(0).get<double>());
	CHECK(last.at("danger 1 s").at(1).get<double>() == doctest::Approx(lab::RECORD_NOTICE_SECONDS));
	// the record kept beside the session's digests is this run's, reading for reading
	const lab::RecordDifference kept = lab::record_compare(text_of("bench/sessions/pressure.readings.jsonl"), text(lines));
	REQUIRE_MESSAGE(kept.comparable, kept.why);
	CHECK_MESSAGE(kept.moved.empty(), lab::record_table(kept));
}

TEST_CASE("record: a reading moved within its resolution is told as within, one beyond it as beyond, each named; a record of other commands is not compared (Stage 147)") {
	const std::vector<json> lines = played(6);
	const std::string recorded = text(lines);
	// itself: nothing moved
	lab::RecordDifference d = lab::record_compare(recorded, recorded);
	REQUIRE_MESSAGE(d.comparable, d.why);
	CHECK(d.moved.empty());
	CHECK(d.worst == 0.0);
	CHECK(d.beyond == 0);
	// four hundredths of a degree: under a thermometer's tenth
	std::vector<json> run = lines;
	run[3]["readings"]["flask celsius"][0] = lines[3].at("readings").at("flask celsius").at(0).get<double>() + 0.04;
	d = lab::record_compare(recorded, text(run));
	REQUIRE(d.moved.size() == 1);
	CHECK(d.beyond == 0);
	CHECK(d.worst == doctest::Approx(0.4));
	CHECK(d.moved[0].command == 3);
	CHECK(d.moved[0].name == "flask celsius");
	CHECK(lab::record_table(d).find("flask celsius") != std::string::npos);
	// three tenths: beyond it; and a conductivity a hundredth off, where its meter reads to half of one
	run[3]["readings"]["flask celsius"][0] = lines[3].at("readings").at("flask celsius").at(0).get<double>() + 0.3;
	run[5]["readings"]["bottle uS/cm"][0] = lines[5].at("readings").at("bottle uS/cm").at(0).get<double>() * 1.01;
	d = lab::record_compare(recorded, text(run));
	CHECK(d.moved.size() == 2);
	CHECK(d.beyond == 2);
	CHECK(d.worst == doctest::Approx(3.0));
	CHECK(d.moved[0].name == "flask celsius"); // the largest first
	CHECK(d.moved[1].resolutions == doctest::Approx(2.0).epsilon(0.02));
	// a reading the run lacks is nought there: a substance gone from a vessel, by all its mass
	run = lines;
	run[2]["readings"].erase("bottle water l g");
	d = lab::record_compare(recorded, text(run));
	REQUIRE(d.moved.size() == 1);
	CHECK(d.moved[0].now == 0.0);
	CHECK(d.beyond == 1);
	// and one only the run has, nought in the record: a warning the record did not have
	run = lines;
	run[4]["readings"]["warning 1 s"] = json::array({ 12.0, lab::RECORD_NOTICE_SECONDS });
	d = lab::record_compare(recorded, text(run));
	REQUIRE(d.moved.size() == 1);
	CHECK(d.moved[0].recorded == 0.0);
	CHECK(d.beyond == 1);
	// other commands, or fewer: no comparison is made
	run = lines;
	run.pop_back();
	d = lab::record_compare(recorded, text(run));
	CHECK(!d.comparable);
	run = lines;
	run[1]["do"] = "tip";
	d = lab::record_compare(recorded, text(run));
	CHECK(!d.comparable);
	CHECK(lab::record_table(d).find("not to be compared") != std::string::npos);
	d = lab::record_compare("{\"i\":0}\n", recorded);
	CHECK(!d.comparable);
}
