// (Stage 1464, a probe to be taken out) shaken.2's two labs, run on and saved: the fields where they differ
#include "lab/lab.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <memory>
#include <string>

namespace {
void diff(const nlohmann::json &a, const nlohmann::json &b, const std::string &at, int &told) {
	if (told > 40) {
		return;
	}
	if (a.is_object() && b.is_object()) {
		for (auto it = a.begin(); it != a.end(); ++it) {
			if (!b.contains(it.key())) {
				MESSAGE(at << "/" << it.key() << ": only the first");
				++told;
			} else {
				diff(it.value(), b[it.key()], at + "/" + it.key(), told);
			}
		}
		for (auto it = b.begin(); it != b.end(); ++it) {
			if (!a.contains(it.key())) {
				MESSAGE(at << "/" << it.key() << ": only the loaded");
				++told;
			}
		}
	} else if (a.is_array() && b.is_array() && a.size() == b.size()) {
		for (size_t i = 0; i < a.size(); ++i) {
			diff(a[i], b[i], at + "[" + std::to_string(i) + "]", told);
		}
	} else if (a != b) {
		MESSAGE(at << ": " << a.dump().substr(0, 160) << " | " << b.dump().substr(0, 160));
		++told;
	}
}
} // namespace

TEST_CASE("probe: shaken.2's labs, saved after, differ where (Stage 1464)") {
	const std::string bench = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "readings": "instruments", "items": [{"id": "tube", "kind": "vessel", "glassware": "measuring_cylinder", "volume_ml": 100, "wall": "glass", "wall_g": 120, "at": [8, 3],
		"contents": {"water": {"g": 60}, "cyclohexane": {"g": 19.5}}}, {"id": "stopper", "kind": "stopper", "wall": "latex", "wall_g": 8, "hold_n": 30, "loss": 0.1, "at": [16, 12]}]})";
	std::string why;
	auto l = lab::Lab::open(bench, why);
	REQUIRE(l != nullptr);
	REQUIRE(l->command(R"({"do": "attach", "item": "stopper", "to": "tube"})", why));
	REQUIRE(l->command(R"({"do": "shake", "vessel": "tube"})", why));
	REQUIRE(l->command(R"({"do": "wait", "seconds": 3})", why));
	const std::string first = l->save();
	auto again = lab::Lab::load(first, why);
	REQUIRE_MESSAGE(again != nullptr, why);
	int told = 0;
	MESSAGE("at once after loading:");
	diff(nlohmann::json::parse(first), nlohmann::json::parse(again->save()), "", told);
	for (lab::Lab *x : { l.get(), again.get() }) {
		REQUIRE(x->command(R"({"do": "wait", "seconds": 1})", why));
	}
	told = 0;
	MESSAGE("a second on:");
	diff(nlohmann::json::parse(l->save()), nlohmann::json::parse(again->save()), "", told);
}
