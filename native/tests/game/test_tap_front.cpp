// (Stage 1386, GAME_SPEC §13 water tap, seen from the front; docs/TDD_1386_TAP_FACING.md) the user's: "the tap drawn facing
// the player, spout from the back toward the viewer"; the inbox's q1399: what hangs over the sink is the tap's footprint,
// its nozzle at its middle; a bench or a save from before is placed so its spout stays where it was, nothing the user built
// moved, the file not edited
#include <doctest/doctest.h>

#include "lab/lab.hpp"

#include <nlohmann/json.hpp>

#include <functional>
#include <memory>
#include <string>

namespace {

// the user's own tap bench (authored/tap/bench.json, from before: its tap's "at" its foot's)
const char *const USERS = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"air_mol": 1000, "celsius": 20}, "items": [
	{"at": [16, 12], "id": "water_tap", "kind": "water_tap"},
	{"at": [21, 16], "glassware": "beaker", "id": "beaker_250ml", "kind": "vessel", "volume_ml": 250, "wall": "glass", "wall_g": 100},
	{"at": [11, 16], "glassware": "beaker", "id": "beaker_1000ml", "kind": "vessel", "volume_ml": 1000, "wall": "glass", "wall_g": 350}],
	"note": "a new bench to author (Stage 220): the game's grid and room, nothing on it"})";

std::unique_ptr<lab::Lab> open(const std::string &bench) {
	std::string why;
	auto l = lab::Lab::open(bench, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}

lab::ItemView item(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no item " << id);
	return lab::ItemView{};
}

void must(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), command << ": " << why);
}

} // namespace

TEST_CASE("tap facing: the user's bench from before opens with its tap over its 250 mL beaker, as it stood, and is written back as it was (Stage 1386)") {
	auto l = open(USERS);
	const lab::ItemView tap = item(*l, "water_tap");
	CHECK(tap.runs_into == "beaker_250ml"); // its spout where it was: 16 + 3 + 3 = 22, over the beaker at 21
	CHECK(tap.col == 20); // what hangs over the sink, 4 squares, its nozzle at 22
	CHECK(tap.row == 12);
	CHECK(item(*l, "beaker_250ml").col == 21); // nothing the user built moved
	CHECK(item(*l, "beaker_1000ml").col == 11);
	std::string why;
	const nlohmann::json back = nlohmann::json::parse(l->bench(why, lab::Lab::BenchForm::items));
	REQUIRE_MESSAGE(!back.is_null(), why);
	for (const nlohmann::json &x : back.at("items")) {
		if (x.at("id") == "water_tap") {
			CHECK(x.at("at") == nlohmann::json::array({ 16, 12 })); // the file as the user left it
			CHECK_FALSE(x.contains("hangs"));
		}
	}
	CHECK(item(*open(back.dump()), "water_tap").runs_into == "beaker_250ml");
}

TEST_CASE("tap facing: a tap placed now is written with its footprint's square, and opens there (Stage 1386)") {
	auto l = open(USERS);
	must(*l, R"({"do": "place", "item": "water_tap", "at": [30, 10]})");
	std::string why;
	const nlohmann::json back = nlohmann::json::parse(l->bench(why, lab::Lab::BenchForm::items));
	for (const nlohmann::json &x : back.at("items")) {
		if (x.at("id") == "water_tap") {
			CHECK(x.at("at") == nlohmann::json::array({ 30, 10 }));
			CHECK(x.value("hangs", false));
		}
	}
	auto again = open(back.dump());
	CHECK(item(*again, "water_tap").col == 30);
	CHECK(item(*again, "water_tap").runs_into.empty());
}

TEST_CASE("tap facing: a save from before (its tap at its foot, no hangs) loads with its spout where it was (Stage 1386)") {
	auto l = open(USERS);
	must(*l, R"({"do": "cap", "item": "water_tap", "to": 0.5})");
	must(*l, R"({"do": "wait", "seconds": 1})");
	nlohmann::json saved = nlohmann::json::parse(l->save());
	int found = 0;
	const std::function<void(nlohmann::json &)> before = [&](nlohmann::json &j) {
		if (j.is_object() && j.value("id", "") == "water_tap" && j.contains("col") && j.contains("hangs")) {
			j.erase("hangs");
			j["col"] = j.at("col").get<int>() - 4;
			++found;
			return;
		}
		if (j.is_structured()) {
			for (nlohmann::json &k : j) {
				before(k);
			}
		}
	};
	before(saved);
	REQUIRE(found == 1);
	std::string why;
	auto again = lab::Lab::load(saved.dump(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(item(*again, "water_tap").col == 20);
	CHECK(item(*again, "water_tap").runs_into == "beaker_250ml");
	must(*l, R"({"do": "wait", "seconds": 2})");
	must(*again, R"({"do": "wait", "seconds": 2})");
	CHECK(item(*again, "beaker_250ml").liquid_ml == doctest::Approx(item(*l, "beaker_250ml").liquid_ml));
}
