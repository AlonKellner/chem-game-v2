// A lump goes into the jar it is meant for (Stage 1540, GAME_SPEC §18 LW1, the inbox's q1626): on every bench a puzzle opens, every
// lump (a solid of one piece) is narrower than the inside of each measuring cylinder standing on it, so that what the picture shows
// (a lump in the jar, the water risen by its room) is what the physics reads. A sphere of V mL is (6V/pi)^(1/3) wide; a 100 mL cylinder
// is 29 mm outside (ISO 4788, glassware.json) of glass about 2 mm thick.
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <cmath>
#include <map>
#include <string>
#include <vector>

namespace {

// the inside width (mm) of a measuring cylinder of `ml` mL: its outside less two walls of 2 mm
double inside_mm(const nlohmann::json &glassware, double ml) {
	for (const nlohmann::json &g : glassware.at("kinds")) {
		if (g.at("name") == "measuring_cylinder") {
			for (const nlohmann::json &s : g.at("sizes")) {
				if (s.at("ml").get<double>() == ml) {
					return s.at("diameter_mm").get<double>() - 2.0 * 2.0;
				}
			}
		}
	}
	return 0.0;
}

// LW1: every lump on the bench narrower than the inside of each measuring cylinder on it: the failures, one line each
std::vector<std::string> check_LW1(const nlohmann::json &bench, const nlohmann::json &glassware, const std::map<std::string, double> &density) {
	std::vector<std::string> bad;
	std::vector<double> jars; // the cylinders' insides (mm)
	for (const nlohmann::json &it : bench.at("items")) {
		if (it.value("glassware", "") == "measuring_cylinder") {
			jars.push_back(inside_mm(glassware, it.value("volume_ml", 0.0)));
		}
	}
	for (const nlohmann::json &it : bench.at("items")) {
		if (!it.contains("contents")) {
			continue;
		}
		for (const auto &[species, amount] : it.at("contents").items()) {
			const auto d = density.find(species);
			if (amount.value("particles", 0) != 1 || d == density.end() || d->second <= 0.0) {
				continue; // (not a lump: a liquid, a powder or a solution)
			}
			const double mm = std::cbrt(6.0 * (amount.at("g").get<double>() / d->second) / 3.14159265358979) * 10.0;
			for (const double jar : jars) {
				if (mm >= jar) {
					bad.push_back(it.at("id").get<std::string>() + " (" + species + ", " + std::to_string(mm) + " mm) into a jar " + std::to_string(jar) + " mm inside");
				}
			}
		}
	}
	return bad;
}

std::map<std::string, double> densities() {
	std::map<std::string, double> d;
	const nlohmann::json table = nlohmann::json::parse(pupil::read("data/species.json")); // (named: a range-for over a temporary's member dangles)
	for (const nlohmann::json &s : table.at("species")) {
		d[s.at("id").get<std::string>()] = s.value("density", 0.0);
	}
	return d;
}

} // namespace

TEST_CASE("puzzles: LW1: on every bench a puzzle opens, every lump is narrower than the inside of each measuring cylinder on it (Stage 1540)") {
	const nlohmann::json glassware = nlohmann::json::parse(pupil::read("data/glassware.json"));
	const std::map<std::string, double> density = densities();
	int benches = 0, lumps = 0;
	const nlohmann::json catalogue = nlohmann::json::parse(pupil::read("data/puzzles.json"));
	for (const nlohmann::json &e : catalogue.at("experiments")) {
		const std::string path = "data/" + e.at("bench").get<std::string>();
		const nlohmann::json bench = nlohmann::json::parse(pupil::read(path));
		const std::vector<std::string> bad = check_LW1(bench, glassware, density);
		for (const std::string &b : bad) {
			CHECK_MESSAGE(false, e.at("id").get<std::string>() << ": " << b);
		}
		for (const nlohmann::json &it : bench.at("items")) {
			if (!it.contains("contents")) {
				continue;
			}
			const nlohmann::json &held = it.at("contents"); // (named: a range-for over a temporary's member dangles)
			for (const auto &[sp, a] : held.items()) {
				lumps += a.value("particles", 0) == 1 ? 1 : 0;
			}
		}
		++benches;
	}
	MESSAGE(benches << " puzzle benches, " << lumps << " lumps");
	CHECK(benches >= 40);
	CHECK(lumps >= 11); // (17a, 17b and 18's, and the others'; the check is not run on nothing)
}

TEST_CASE("puzzles: LW1 fires: a 10 mL lead lump and an 18.5 mL aluminium lump do not go into a 100 mL cylinder 29 mm outside (Stage 1540)") {
	const nlohmann::json glassware = nlohmann::json::parse(pupil::read("data/glassware.json"));
	const std::map<std::string, double> density = densities();
	const nlohmann::json bench = nlohmann::json::parse(R"j({"items": [
		{"id": "jar", "glassware": "measuring_cylinder", "volume_ml": 100},
		{"id": "lump_a", "contents": {"lead": {"g": 113.4, "particles": 1}}},
		{"id": "lump_b", "contents": {"aluminium": {"g": 50.015, "particles": 1}}},
		{"id": "lump_c", "contents": {"lead": {"g": 56.7, "particles": 1}}},
		{"id": "dust", "contents": {"lead": {"g": 113.4, "particles": 5000}}}
	]})j");
	const std::vector<std::string> bad = check_LW1(bench, glassware, density);
	REQUIRE(bad.size() == 2); // (the 10 mL lead, 26.7 mm, and the 18.5 mL aluminium, 32.8 mm; the 5 mL lump fits, a powder is no lump)
	CHECK(bad[0].find("lump_a") == 0);
	CHECK(bad[1].find("lump_b") == 0);
}
