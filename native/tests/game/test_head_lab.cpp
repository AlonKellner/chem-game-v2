// The head in a column in the lab (GAME_SPEC §6 Its head, Stage 428; T-SEP-6): a layer's head is saved, so a lab loaded
// reads and steps as the one played on; the knob V5 takes a vessel's heads to none, and its hot floor's boiling point to
// its surface's.
#include "lab/bubbles.hpp"
#include "lab/lab.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <bit>
#include <cstdint>
#include <fstream>
#include <functional>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace {

using nlohmann::json;

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

std::unique_ptr<lab::Lab> open(const std::string &text) {
	std::string why;
	auto l = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}

void ok(lab::Lab &l, const std::string &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c, why), c << ": " << why);
}

void wait(lab::Lab &l, double seconds) {
	ok(l, json{ { "do", "wait" }, { "seconds", seconds } }.dump());
}

// the heads a save holds, Pa, in its cells' order
std::vector<double> heads(const std::string &save) {
	std::vector<double> out;
	const json j = json::parse(save);
	const std::function<void(const json &)> walk = [&](const json &x) {
		if (x.is_object()) {
			for (auto it = x.begin(); it != x.end(); ++it) {
				if (it.key() == "head" && it.value().is_number()) {
					out.push_back(it.value().get<double>());
				} else if (it.key() == "head" && it.value().is_string() && it.value().get<std::string>().size() > 1) {
					// (a save's double as its bits: "f" and their hex)
					out.push_back(std::bit_cast<double>(static_cast<uint64_t>(std::stoull(it.value().get<std::string>().substr(1), nullptr, 16))));
				} else {
					walk(it.value());
				}
			}
		} else if (x.is_array()) {
			for (const json &y : x) {
				walk(y);
			}
		}
	};
	walk(j);
	return out;
}

} // namespace

TEST_CASE("head lab: a layered beaker's heads are saved: a lab loaded holds them, digests and steps as the one played on (Stage 428)") {
	auto played = open(read("data/benches/layers.json"));
	wait(*played, 30);
	const std::string saved = played->save();
	const std::vector<double> held = heads(saved);
	MESSAGE(held.size(), " heads saved, the first ", held.empty() ? 0.0 : held.front(), " Pa");
	REQUIRE(!held.empty());
	for (const double h : held) {
		CHECK(h > 0.0);
	}
	std::string why;
	auto loaded = lab::Lab::load(saved, why);
	REQUIRE_MESSAGE(loaded != nullptr, why);
	CHECK(loaded->digest() == played->digest());
	CHECK(heads(loaded->save()) == held);
	wait(*played, 30);
	wait(*loaded, 30);
	CHECK(loaded->digest() == played->digest());
}

TEST_CASE("head lab: with the knob V5 off, a layered beaker holds no head (Stage 428)") {
	auto l = open(read("data/benches/layers.json"));
	ok(*l, json{ { "do", "knob" }, { "id", "pressure.head" }, { "on", false }, { "item", "beaker" } }.dump());
	wait(*l, 30);
	CHECK(heads(l->save()).empty());
}

TEST_CASE("head lab: a hot floor boils at its surface's pressure and its head; with the knob V5 off at its surface's alone (Stage 428)") {
	lab::bubbles::Floor f;
	f.heat_w = 200.0;
	f.floor_m2 = 3.42e-3;
	f.perimeter_m = 0.207;
	f.depth_m = 0.10;
	f.bulk_c = 95.0;
	const lab::bubbles::Bubbles deep = lab::bubbles::boil(f);
	f.level = true;
	const lab::bubbles::Bubbles level = lab::bubbles::boil(f);
	MESSAGE("10 cm of water: the floor boils at ", deep.saturation_floor_c, " C, its surface at ", deep.saturation_top_c, " C; V5 off at ", level.saturation_floor_c, " C");
	CHECK(deep.saturation_floor_c - deep.saturation_top_c == doctest::Approx(0.27).epsilon(0.1));
	CHECK(level.saturation_floor_c == level.saturation_top_c);
	CHECK(level.saturation_top_c == deep.saturation_top_c);
}
