// The puzzles' benches wear typed labels (GAME_SPEC §13.10, Stage 1245; the user's q1181, the playtest of 2026-12-24): a
// label says what a vessel holds or only names it, and never what is wanted; what is wanted is the goal's own label.
#include "lab/ui.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

namespace {

constexpr const char *BENCHES[] = { "pour_apart", "one_cup_short", "two_in_one", "nothing_takes", "one_burner", "wait_pour", "cloud", "swap",
	"wrong_kept", "too_much_salt", "two_small_cups", "pink_washed", "pink_saved", "pinch_of_each", "water_three_ways", "too_little_water", "clean_up_the_spill", "white_and_white", "no_cold_bath",
	"cold_without_ice", "salt_from_beach", "ten_times", "ten_thousand_times", "rust_tells", "only_red", "what_a_balloon_weighs", "sooner_or_later", "blue_from_red", "who_goes_first", "other_half", "sharp_and_deep", "up_to_the_mark", "empty_flask", "small_jug", "saltpetre_from_two" };

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

// (Stage 1508) a bench's labels from its text; VESSELS: the vessels that hold anything, liquid or solid (an empty one, or
// one of gas alone, is told by its own name: Puzzle's rule, beside Stage 1247's "an empty cup is not said to hold anything")
std::map<std::string, std::string> labels_from(const std::string &text, const std::string &bench, std::vector<std::string> *vessels = nullptr) {
	std::string why;
	auto ui = lab::Ui::open(text, why);
	REQUIRE_MESSAGE(ui != nullptr, bench << ": " << why);
	ui->whole_view();
	for (int k = 0; k < 30; ++k) {
		ui->frame(1.0 / 60.0);
	}
	ui->draw();
	if (vessels != nullptr) {
		for (const lab::ItemView &v : ui->lab().view().items) {
			if (v.kind == "vessel" && (v.liquid_ml > 0.0 || v.solid_ml > 0.0)) {
				vessels->push_back(v.id);
			}
		}
	}
	std::map<std::string, std::string> out;
	for (const lab::a11y::Element &e : ui->elements()) {
		if (e.name.rfind("label:", 0) == 0) {
			out[e.name] = e.value;
		}
	}
	return out;
}

std::map<std::string, std::string> labels_of(const std::string &bench, std::vector<std::string> *vessels = nullptr) {
	return labels_from(read("data/puzzles/" + bench + ".json"), bench, vessels);
}

} // namespace

TEST_CASE("puzzle labels: puzzle 1's cups wear a marker and their goal, and no label says what is wanted but a goal's (Stage 1247)") {
	const auto l = labels_of("pour_apart");
	CHECK(l.at("label:acid:given") == "given label: \"hydrochloric acid, dyed\""); // (Stage 1687: the dyes named; Stage 1815: in everyday words)
	CHECK(l.at("label:layers:given") == "given label: \"dyed oil on dyed water\"");
	for (const auto &[cup, letter, what] : { std::tuple{ "cup_a", "A", "#1 0.7 g acid, no oil" }, std::tuple{ "cup_b", "B", "#2 45 g water, no oil, no acid" },
		     std::tuple{ "cup_c", "C", "#3 20 g oil, dry" } }) {
		CHECK(l.at(std::string("label:") + cup + ":marker") == std::string("marker: \"") + letter + "\"");
		CHECK(l.at(std::string("label:") + cup + ":goal") == std::string("goal, not met: \"") + what + "\"");
		CHECK(l.count(std::string("label:") + cup + ":given") == 0); // (an empty cup is not said to hold anything)
	}
}

TEST_CASE("puzzle labels: puzzle 2's cups say what they hold, and none says what it wants (Stage 1247)") {
	const auto l = labels_of("one_cup_short");
	CHECK(l.at("label:cup_a:given") == "given label: \"dyed water with baking soda\"");
	CHECK(l.at("label:cup_b:given") == "given label: \"oil with iodine\"");
	CHECK(l.at("label:cup_c:given") == "given label: \"hydrochloric acid, dyed\"");
	for (const auto &[name, value] : l) {
		CHECK_MESSAGE((name.find(":goal") != std::string::npos || value.find("want") == std::string::npos), name << " " << value);
	}
}

// (Stage 1508) the vessels of VESSELS that wear no label of their own in L
std::vector<std::string> unlabelled(const std::map<std::string, std::string> &l, const std::vector<std::string> &vessels) {
	std::vector<std::string> out;
	for (const std::string &v : vessels) {
		const auto own = l.lower_bound("label:" + v + ":");
		if (own == l.end() || own->first.rfind("label:" + v + ":", 0) != 0) {
			out.push_back(v);
		}
	}
	return out;
}

TEST_CASE("puzzle labels: every puzzle bench opens, and each of its vessels that holds anything wears a label (Stage 1247, Stage 1508)") {
	// (Stage 1508) each vessel its own: a goal's label alone had passed the bench. A vessel that holds nothing (an empty
	// cup, a funnel with paper, a flask) is told by its name (Puzzle, ledger Q-23)
	for (const char *bench : BENCHES) {
		std::vector<std::string> vessels;
		const auto l = labels_of(bench, &vessels);
		CHECK_MESSAGE(!l.empty(), std::string(bench));
		CHECK_MESSAGE(!vessels.empty(), std::string(bench));
		for (const std::string &v : unlabelled(l, vessels)) {
			FAIL_CHECK(std::string(bench) << ": " << v << " holds something and wears no label");
		}
	}
	// it fires: cloud's cloudy water, its labels taken off, is named
	nlohmann::json cloud = nlohmann::json::parse(read("data/puzzles/cloud.json"));
	for (nlohmann::json &item : cloud.at("items")) {
		if (item.value("id", "") == "cloudy") {
			item.erase("label");
			item.erase("labels");
		}
	}
	std::vector<std::string> vessels;
	const auto l = labels_from(cloud.dump(), "cloud (corrupted)", &vessels);
	CHECK(std::find(vessels.begin(), vessels.end(), "cloudy") != vessels.end());
	CHECK(unlabelled(l, vessels) == std::vector<std::string>{ "cloudy" });
}

TEST_CASE("puzzle labels: no declared label on any puzzle bench says what is wanted (Stage 1292)") {
	for (const char *bench : BENCHES) {
		const nlohmann::json j = nlohmann::json::parse(read(std::string("data/puzzles/") + bench + ".json"));
		for (const nlohmann::json &item : j.at("items")) {
			for (const nlohmann::json &l : item.value("labels", nlohmann::json::array())) {
				const std::string text = l.at("text").get<std::string>();
				CHECK_MESSAGE(text.find("want") == std::string::npos, bench << ": " << text);
			}
		}
	}
}

TEST_CASE("puzzle labels: the later benches say what their vessels hold, the pink salt why it is pink (Stage 1292)") {
	const auto swap = labels_of("swap");
	CHECK(swap.at("label:salt_in_acid:marker") == "marker: \"A\"");
	CHECK(swap.at("label:salt_in_acid:given") == "given label: \"salt in acid\"");
	CHECK(swap.at("label:flask_b:marker") == "marker: \"B\"");
	const auto pink = labels_of("pink_saved");
	CHECK(pink.at("label:powder:given") == "given label: \"pink rock salt, chalk and saltpetre\"");
	CHECK(pink.at("label:powder:given:2") == "given label: \"pink: salt with a trace of iron oxide\"");
	const auto wait = labels_of("wait_pour");
	CHECK(wait.count("label:empty:given") == 0);
}
