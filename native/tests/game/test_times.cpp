// Each experiment's time at a person's pace (Stage 229, GAME_SPEC §13.7; docs/TDD_229_GROUPS.md): a tutorial's cards
// read at a slow reader's pace, the time kept in data/times.json for every experiment that has a tutorial, shown in the
// experiments' list and on the trust page. (verify_golden holds each experiment's person run to it, in the long tier.)
#include "lab/times.hpp"

#include "lab/play.hpp"
#include "lab/report_doc.hpp"
#include "lab/schema.hpp"
#include "lab/trust.hpp"
#include "lab/ui.hpp"

#include "../support/pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <map>
#include <string>

namespace {

using nlohmann::json;
using pupil::read;

std::map<std::string, lab::ExperimentTime> kept() {
	std::map<std::string, lab::ExperimentTime> times;
	std::string why;
	REQUIRE_MESSAGE(lab::read_times(read("data/times.json"), times, why), why);
	return times;
}

} // namespace

TEST_CASE("times: a tutorial's cards read at 120 words a minute; a time in whole minutes, at least one; a time against the one kept, the same, within a tenth or beyond (Stage 229)") {
	// eight words: four seconds
	CHECK(lab::reading_seconds(R"({"steps": [{"title": "one two", "text": "three  four\nfive", "why": "six"}, {"hint": "not read"}],
		"report": [{"label": "seven eight"}]})") == doctest::Approx(4.0));
	CHECK(lab::reading_seconds("not json") == 0.0);
	CHECK(lab::ExperimentTime{ 10.0, 5.0 }.minutes() == 1); // (at least one)
	CHECK(lab::ExperimentTime{ 114.0, 270.0 }.minutes() == 6);
	// (Stage 936) each of the seconds, to the file's tenth: the same, within a tenth of the kept, beyond
	CHECK(lab::time_compare({ 114.0, 270.0 }, { 114.04, 270.0 }) == 0);
	CHECK(lab::time_compare({ 114.0, 270.0 }, { 125.0, 270.0 }) == 3);
	CHECK(lab::time_compare({ 114.0, 270.0 }, { 114.0, 290.0 }) == 3);
	CHECK(lab::time_compare({ 114.0, 270.0 }, { 126.0, 270.0 }) == 1);
	CHECK(lab::time_compare({ 114.0, 270.0 }, { 125.0, 300.0 }) == 1); // (the reading's moved beyond)
	CHECK(lab::time_compare({ 1200.0, 0.0 }, { 1320.0, 0.0 }) == 3);
	CHECK(lab::time_compare({ 1200.0, 0.0 }, { 1321.0, 0.0 }) == 1);
	// what Stage 679 did unasked: the same minute (about one), 38 % longer on the screen
	CHECK(lab::ExperimentTime{ 12.3, 58.0 }.minutes() == lab::ExperimentTime{ 17.0, 58.0 }.minutes());
	CHECK(lab::time_compare({ 12.3, 58.0 }, { 17.0, 58.0 }) == 1);

	// written and read again, to the tenth of a second
	const std::map<std::string, lab::ExperimentTime> times{ { "a", { 114.04, 270.0 } }, { "b", { 3.0, 1.26 } } };
	std::map<std::string, lab::ExperimentTime> back;
	std::string why;
	REQUIRE_MESSAGE(lab::read_times(lab::times_json(times), back, why), why);
	REQUIRE(back.size() == 2);
	CHECK(back.at("a").screen_s == doctest::Approx(114.0));
	CHECK(back.at("b").reading_s == doctest::Approx(1.3));
	CHECK(json::parse(lab::times_json(times)).at("experiments").at("a").at("minutes") == 6);
	CHECK_MESSAGE(lab::schema::check(lab::times_json(times), "chem-times/1", why), why);
	CHECK_FALSE(lab::read_times(R"({"format": "chem-times/1", "experiments": {"a": {"screen_s": 1}}})", back, why));
	CHECK_FALSE(lab::read_times(R"({"format": "chem-sources/1"})", back, why));
}

TEST_CASE("times: every experiment with a tutorial has its time kept in data/times.json, of its format, and no other's; each its cards' reading at least (Stage 229)") {
	std::string why;
	CHECK_MESSAGE(lab::schema::check(read("data/times.json"), "chem-times/1", why), why);
	const std::map<std::string, lab::ExperimentTime> times = kept();
	const json catalogue = json::parse(read("data/experiments.json"));
	size_t tutorials = 0;
	for (const json &e : catalogue.at("experiments")) {
		const std::string id = e.at("id").get<std::string>();
		INFO(id);
		if (!e.contains("tutorial") || !e.at("tutorial").is_string()) {
			CHECK(times.count(id) == 0);
			continue;
		}
		++tutorials;
		REQUIRE(times.count(id) == 1);
		const lab::ExperimentTime &t = times.at(id);
		CHECK(t.screen_s > 0.0);
		CHECK(t.reading_s == doctest::Approx(lab::reading_seconds(read("data/" + e.at("tutorial").get<std::string>()))).epsilon(0.01));
	}
	CHECK(times.size() == tutorials);
}

TEST_CASE("times: the experiments' list shows each experiment's \"about N min\" and its trust page says it; without data/times.json neither does (Stage 229)") {
	const std::map<std::string, lab::ExperimentTime> times = kept();
	REQUIRE(times.count("demo") == 1);
	const int minutes = times.at("demo").minutes();
	std::string why, missed;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read("data/" + path); }), why);
	REQUIRE_MESSAGE(lab::tap(*ui, "menu:experiments", missed), missed);
	ui->frame(1.0 / 60.0);
	// each row in sight with its time beside its title (a row's title, then its time, as it is painted)
	const std::string drawn = ui->draw().text;
	const json catalogue = json::parse(read("data/experiments.json"));
	int rows = 0;
	for (const json &e : catalogue.at("experiments")) {
		const std::string id = e.at("id").get<std::string>(), title = e.value("title", std::string());
		if (times.count(id) == 0 || drawn.find(std::string(1, '\0') + title + std::string(1, '\0')) == std::string::npos) {
			continue;
		}
		INFO(id);
		CHECK(drawn.find(std::string(1, '\0') + title + std::string(1, '\0') + "about " + std::to_string(times.at(id).minutes()) + " min at a person's pace") != std::string::npos);
		++rows;
	}
	CHECK(rows >= 2);
	std::optional<lab::doc::Document> page = ui->trust_page("demo", why);
	REQUIRE_MESSAGE(page.has_value(), why);
	CHECK(lab::doc::written(*page, "md").find("About " + std::to_string(minutes) + " minutes at a person's pace") != std::string::npos);

	std::unique_ptr<lab::Ui> bare = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE(bare->experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> {
		return path == "times.json" ? std::nullopt : std::optional<std::string>(read("data/" + path));
	}));
	REQUIRE(lab::tap(*bare, "menu:experiments", missed));
	bare->frame(1.0 / 60.0);
	CHECK(bare->draw().text.find("at a person's pace") == std::string::npos);
	page = bare->trust_page("demo", why);
	REQUIRE(page.has_value());
	CHECK(lab::doc::written(*page, "md").find("at a person's pace") == std::string::npos);
}
