// A solid's sizes in the lab (GAME_SPEC §9, Sizes; Stage 509, docs/TDD_509_SIZE_CLASSES.md): tipped together, reported,
// saved, and the knob K7.
#include "lab/lab.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <memory>
#include <string>

namespace {

using nlohmann::json;

// a beaker of water, 2 g of malachite in a thousand grains and 2 g in a hundred million beside it
std::unique_ptr<lab::Lab> jars() {
	std::string why;
	const auto vessel = [](const char *id, int col, const char *contents) {
		return std::string(R"({"id": ")") + id + R"(", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [)" + std::to_string(col) + R"(, 7], "contents": )" + contents + "}";
	};
	auto l = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [)" + vessel("coarse", 4, R"({"malachite": {"g": 2, "particles": 1000}})") + "," +
					vessel("fine", 12, R"({"malachite": {"g": 2, "particles": 100000000}})") + "," + vessel("both", 20, R"({"water": {"g": 100}})") + "]}",
			why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
void ok(lab::Lab &l, const std::string &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c, why), c << ": " << why);
}
// how many sizes the save holds of the beaker's solids (0: one size)
size_t sizes(const lab::Lab &l) {
	size_t out = 0;
	const std::string saved = l.save();
	for (size_t at = saved.find("\"grades\""); at != std::string::npos; at = saved.find("\"grades\"", at + 1)) {
		++out;
	}
	return out;
}

} // namespace

TEST_CASE("sizes in the lab: fines tipped on coarse grains stay fine, saved and loaded the same lab; one size with K7 off, and its sizes not given back when it is on again (Stage 509)") {
	for (const bool off : { false, true }) {
		auto l = jars();
		CHECK(sizes(*l) == 0); // (a solid of one size: its count alone)
		if (off) {
			ok(*l, R"({"do": "knob", "id": "kinetics.sizes", "on": false, "item": "both"})");
		}
		ok(*l, R"({"do": "tip", "species": "malachite", "from": "coarse", "to": "both", "all": true})");
		ok(*l, R"({"do": "tip", "species": "malachite", "from": "fine", "to": "both", "all": true})");
		ok(*l, R"({"do": "wait", "seconds": 5})");
		CHECK(sizes(*l) == (off ? 0 : 1));
		std::string why;
		auto again = lab::Lab::load(l->save(), why);
		REQUIRE_MESSAGE(again != nullptr, why);
		CHECK(again->digest() == l->digest());
		ok(*l, R"({"do": "wait", "seconds": 5})");
		ok(*again, R"({"do": "wait", "seconds": 5})");
		CHECK(again->digest() == l->digest());
		// K7 turned: its sizes one from then on; on again, none come back
		ok(*l, R"({"do": "knob", "id": "kinetics.sizes", "on": false, "item": "both"})");
		ok(*l, R"({"do": "wait", "seconds": 1})");
		CHECK(sizes(*l) == 0);
		ok(*l, R"({"do": "knob", "id": "kinetics.sizes", "on": true, "item": "both"})");
		ok(*l, R"({"do": "wait", "seconds": 1})");
		CHECK(sizes(*l) == 0);
	}
}
