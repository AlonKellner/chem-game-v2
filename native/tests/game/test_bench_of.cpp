// A bench written back (Stage 198, GAME_SPEC §13, A bench written back; §18 D8; the redesign's T-ED-2): Lab::bench is
// the bench the lab was opened from with every command it took since in its setup; opened, it is the same lab (its
// digest and its save) and goes on as the lab does. Only before any time has passed, and not for a lab loaded from a
// save: refused, named.
#include "lab/lab.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::string read(const std::string &path) {
	std::ifstream in(path);
	REQUIRE_MESSAGE(static_cast<bool>(in), path);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

std::unique_ptr<lab::Lab> opened(const std::string &text, const std::string &what) {
	std::string why;
	auto made = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(made != nullptr, what << ": " << why);
	return made;
}

void must(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), command << ": " << why);
}

// a save but for what is news (the notices' detector, not digested): a bench's start is no news (Lab::open), where the
// commands that arranged the lab were news as they came
std::string but_news(const std::string &save) {
	nlohmann::json j = nlohmann::json::parse(save);
	j.at("bench").erase("notices");
	return j.dump();
}

// D8: the lab's bench, opened, is the lab (its digest; its save but for what is news), and writes the same bench
// again; returns it
std::unique_ptr<lab::Lab> written_back(const lab::Lab &l, const std::string &what) {
	std::string why;
	const std::string bench = l.bench(why);
	REQUIRE_MESSAGE(!bench.empty(), what << ": " << why);
	auto again = opened(bench, what);
	CHECK_MESSAGE(again->digest() == l.digest(), what);
	CHECK_MESSAGE(but_news(again->save()) == but_news(l.save()), what);
	CHECK_MESSAGE(again->bench(why) == bench, what);
	return again;
}

} // namespace


TEST_CASE("bench_of: every bench of the game, opened, written back and opened again, is the same lab (Stage 198)") {
	std::vector<std::string> paths;
	for (const auto &entry : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + "/data/benches")) {
		if (entry.path().extension() == ".json") {
			paths.push_back(entry.path().string());
		}
	}
	std::sort(paths.begin(), paths.end());
	REQUIRE(paths.size() > 50);
	for (const std::string &path : paths) {
		auto l = opened(read(path), path);
		written_back(*l, path);
	}
}

TEST_CASE("bench_of: the demo's bench arranged by commands before it runs is written back as that arrangement, and goes on as it does (Stage 198)") {
	auto l = opened(read(std::string(CHEM_REPO_ROOT) + "/data/benches/demo.json"), "demo");
	for (const char *c : { R"({"do": "attach", "item": "balloon", "to": "flask"})", R"({"do": "heat", "burner": "burner", "vessel": "flask"})",
				 R"({"do": "valve", "burner": "burner", "to": 1})", R"({"do": "tip", "species": "malachite", "from": "jar", "to": "flask", "all": true, "begin": true})" }) {
		must(*l, c);
	}
	std::string why;
	const nlohmann::json bench = nlohmann::json::parse(l->bench(why));
	REQUIRE_MESSAGE(bench.contains("setup"), why);
	CHECK(bench.at("setup").size() == 4);
	auto again = written_back(*l, "demo arranged");
	for (lab::Lab *x : { l.get(), again.get() }) {
		REQUIRE_MESSAGE(x->advance(240, why), why);
	}
	CHECK(again->digest() == l->digest());
	// D8's self-test: the bench without its last command is another lab
	nlohmann::json less = bench;
	less.at("setup").erase(less.at("setup").size() - 1);
	auto short_of = opened(less.dump(), "demo less one");
	CHECK(short_of->digest() != opened(bench.dump(), "demo")->digest());
}

TEST_CASE("bench_of: the free lab with supplies taken out and arranged before it runs is written back, the refused commands left out (Stage 198)") {
	auto l = opened(read(std::string(CHEM_REPO_ROOT) + "/data/benches/lab.json"), "lab");
	must(*l, R"({"do": "take", "supply": "beaker", "at": [24, 19]})");
	std::string why;
	// refused (no such vessel) after taking out a supply: the lab as it was, and nothing of it in the bench
	CHECK_FALSE(l->command(R"({"do": "pour", "from": "vinegar", "to": "no_such_vessel", "ml": 5})", why));
	CHECK_FALSE(l->command(R"({"do": "place", "item": "no_such_item", "at": [1, 1]})", why));
	must(*l, R"({"do": "take", "supply": "soda", "at": [32, 19]})");
	must(*l, R"({"do": "tip", "species": "sodium_carbonate", "from": "soda", "to": "beaker", "g": 0.5, "begin": true})");
	const nlohmann::json bench = nlohmann::json::parse(l->bench(why));
	CHECK(bench.at("setup").size() == 3);
	auto again = written_back(*l, "lab arranged");
	// a copy is arranged as the lab is
	CHECK(l->copy()->bench(why) == l->bench(why));
	for (lab::Lab *x : { l.get(), again.get() }) {
		REQUIRE_MESSAGE(x->advance(120, why), why);
	}
	CHECK(again->digest() == l->digest());
}

TEST_CASE("bench_of: after a step, or loaded from a save, a lab is not a bench: refused, its save named (Stage 198)") {
	auto l = opened(read(std::string(CHEM_REPO_ROOT) + "/data/benches/demo.json"), "demo");
	std::string why;
	auto loaded = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(loaded != nullptr, why);
	CHECK(loaded->bench(why).empty());
	CHECK(why.find("loaded from a save") != std::string::npos);
	REQUIRE(l->advance(1, why));
	why.clear();
	CHECK(l->bench(why).empty());
	CHECK(why.find("time has passed") != std::string::npos);
}
