// (Stage 1471) Puzzles 22, 24 and 34 as round 3 has them (docs/roadmap/PUZZLE_WALKTHROUGHS.md, approved q1481): 22 starts the
// wrong way round, its burner under the salt cup and unlit; 24 has no burner; 34's four cups are clamped. Each is still solved
// as before (test_puzzles.cpp's 22, test_puzzles_1353's 24, test_puzzles_1324's 34).
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <memory>
#include <string>

namespace {

std::unique_ptr<lab::Lab> bench_of(const std::string &path) {
	std::string why;
	auto l = lab::Lab::open(pupil::read(path), why);
	REQUIRE_MESSAGE(l != nullptr, path << ": " << why);
	return l;
}
const lab::ItemView *find(const lab::LabView &v, const std::string &id) {
	const auto it = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &x) { return x.id == id; });
	return it != v.items.end() ? &*it : nullptr;
}

} // namespace

TEST_CASE("puzzles: 22 starts with its burner under the salt cup, unlit; the cup is not heated (Stage 1471)") {
	auto l = bench_of("data/puzzles/one_burner.json");
	std::string why;
	REQUIRE(l->command(R"({"do": "wait", "seconds": 300})", why));
	const lab::LabView v = l->view();
	const lab::ItemView *burner = find(v, "burner"), *salt = find(v, "salt");
	REQUIRE(burner != nullptr);
	REQUIRE(salt != nullptr);
	REQUIRE(burner->under >= 0);
	CHECK(v.items[static_cast<size_t>(burner->under)].id == "salt");
	CHECK(salt->celsius < 20.5); // (not heated: its salt dissolving takes a little heat, 18.5 C at 300 s)
	CHECK_FALSE(l->command(R"({"do": "heat", "burner": "burner", "vessel": "saltpetre"})", why)); // (moved first: "unheat")
	MESSAGE(why);
}

TEST_CASE("puzzles: 24 has no burner; 34's two chalk cups and two acid cups are clamped where they stand (Stage 1471)") {
	auto cold = bench_of("data/puzzles/cold_back.json");
	for (const lab::ItemView &it : cold->view().items) {
		CHECK(it.kind != "burner");
	}
	auto acid = bench_of("data/puzzles/count_the_acid.json");
	for (const char *cup : { "small", "big", "acid_small", "acid_big" }) {
		CAPTURE(cup);
		std::string why;
		CHECK_FALSE(acid->command(nlohmann::json{ { "do", "move" }, { "item", cup }, { "to", { 30, 22 } } }.dump(), why));
	}
}
