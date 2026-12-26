// The puzzles' benches wear typed labels (GAME_SPEC §13.10, Stage 1245; the user's q1181, the playtest of 2026-12-24): a
// label says what a vessel holds or only names it, and never what is wanted; what is wanted is the goal's own label.
#include "lab/ui.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

namespace {

constexpr const char *BENCHES[] = { "pour_apart", "one_cup_short", "two_in_one", "nothing_takes", "one_burner", "wait_pour", "cloud", "swap",
	"wrong_kept", "too_much_salt", "two_small_cups", "pink_washed", "pink_saved", "water_three_ways", "too_little_water", "no_cold_bath",
	"cold_without_ice" };

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

std::map<std::string, std::string> labels_of(const std::string &bench, std::vector<std::string> *vessels = nullptr) {
	std::string why;
	auto ui = lab::Ui::open(read("data/puzzles/" + bench + ".json"), why);
	REQUIRE_MESSAGE(ui != nullptr, bench << ": " << why);
	ui->whole_view();
	for (int k = 0; k < 30; ++k) {
		ui->frame(1.0 / 60.0);
	}
	ui->draw();
	if (vessels != nullptr) {
		for (const lab::ItemView &v : ui->lab().view().items) {
			if (v.kind == "vessel") {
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

} // namespace

TEST_CASE("puzzle labels: puzzle 1's cups wear a marker and their goal, and no label says what is wanted but a goal's (Stage 1247)") {
	const auto l = labels_of("pour_apart");
	CHECK(l.at("label:acid:given") == "given label: \"hydrochloric acid\"");
	CHECK(l.at("label:layers:given") == "given label: \"oil on water\"");
	for (const auto &[cup, letter, what] : { std::tuple{ "cup_a", "A", "the acid in cup A" }, std::tuple{ "cup_b", "B", "the water in cup B" },
		     std::tuple{ "cup_c", "C", "the oil in cup C" } }) {
		CHECK(l.at(std::string("label:") + cup + ":marker") == std::string("marker: \"") + letter + "\"");
		CHECK(l.at(std::string("label:") + cup + ":goal") == std::string("goal, not met: \"") + what + "\"");
		CHECK(l.count(std::string("label:") + cup + ":given") == 0); // (an empty cup is not said to hold anything)
	}
}

TEST_CASE("puzzle labels: puzzle 2's cups say what they hold, and none says what it wants (Stage 1247)") {
	const auto l = labels_of("one_cup_short");
	CHECK(l.at("label:cup_a:given") == "given label: \"water\"");
	CHECK(l.at("label:cup_b:given") == "given label: \"oil\"");
	CHECK(l.at("label:cup_c:given") == "given label: \"hydrochloric acid\"");
	for (const auto &[name, value] : l) {
		CHECK_MESSAGE((name.find(":goal") != std::string::npos || value.find("want") == std::string::npos), name << " " << value);
	}
}

TEST_CASE("puzzle labels: every puzzle bench opens, and each of its vessels wears a label (Stage 1247)") {
	for (const char *bench : BENCHES) {
		std::vector<std::string> vessels;
		const auto l = labels_of(bench, &vessels);
		CHECK_MESSAGE(!l.empty(), std::string(bench));
		// (Stage 1508) each vessel its own: a goal's label alone passed the bench
		CHECK_MESSAGE(!vessels.empty(), std::string(bench));
		for (const std::string &v : vessels) {
			const auto own = l.lower_bound("label:" + v + ":");
			CHECK_MESSAGE((own != l.end() && own->first.rfind("label:" + v + ":", 0) == 0), std::string(bench) << ": " << v << " wears no label");
		}
	}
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
