// (Stage 1815, the inbox's rule of 2027-01-01 for the user's 12-31 words: "puzzle labels should point the attention to the critical constituents
// of each vessel") Over all puzzle benches: a vessel's label fits uncut (40 characters), says no figure the tags show by themselves (mL, pH,
// degrees: the given ones of ten_times, ten_thousand_times, the density jars and the dyes' hints stay), and no formula in brackets;
// and the words a 1815 edit took out of a label are said nowhere in the puzzles' hints (the same word for the same vessel).
#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <utility>

namespace {
nlohmann::json load(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	return nlohmann::json::parse(in);
}
size_t characters(const std::string &s) {
	size_t n = 0;
	for (unsigned char c : s) {
		n += (c & 0xc0) != 0x80;
	}
	return n;
}
} // namespace

TEST_CASE("puzzle labels: every vessel's label fits uncut, says no figure the tags show, no formula in brackets (Stage 1815)") {
	const std::set<std::string> figures_given{ "ten_times", "ten_thousand_times", "heavier_for_size", "heavier_water", "same_room", "same_weight", "carry_safely", "count_the_acid" };
	size_t seen = 0;
	for (const auto &f : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + "/data/puzzles")) {
		const std::string id = f.path().stem().string();
		const nlohmann::json bench_json = load("data/puzzles/" + id + ".json");
		for (const auto &i : bench_json.at("items")) {
			if (!i.contains("label") || !i.at("label").is_string()) {
				continue;
			}
			const std::string l = i.at("label").get<std::string>();
			++seen;
			CHECK_MESSAGE(characters(l) <= 40, id << ": " << l);
			if (figures_given.count(id) == 0) {
				CHECK_MESSAGE((l.find(" mL") == std::string::npos && l.find("pH ") == std::string::npos && l.find("°C") == std::string::npos), id << ": " << l);
			}
			CHECK_MESSAGE((l.find("(sodium") == std::string::npos && l.find("(potassium") == std::string::npos), id << ": " << l);
		}
	}
	CHECK(seen > 300);
}

TEST_CASE("puzzle hints call a vessel by the label's words, not the ones taken out (Stage 1815)") {
	const char *gone[] = { "by the drop", "(sodium acetate)", "(sodium nitrate)", "(potassium chloride)", "(potassium nitrate)", "full salt water", "caustic soda, 5 mL" };
	const nlohmann::json all = load("data/puzzles.json");
	size_t bench = 0;
	for (const auto &e : all.at("experiments")) {
		const std::string text = e.dump();
		for (const char *g : gone) {
			if (std::string(g) == "full salt water" && e.at("id") == "full_or_not") {
				continue; // (its mystery answer: the bench's own word)
			}
			CHECK_MESSAGE(text.find(g) == std::string::npos, e.at("id").get<std::string>() << ": " << g);
		}
		++bench;
	}
	CHECK(bench == 80);
	// and the bench's own labels are the new words (on base they are the old ones)
	const std::pair<const char *, const char *> now[] = { { "chalk_with_acid", "caustic soda" }, { "bead_hangs", "salt water" }, { "spend_the_acid", "salt and chalk" }, { "water_three_ways", "ice and salt" } };
	for (const auto &[id, label] : now) {
		const nlohmann::json b = load(std::string("data/puzzles/") + id + ".json");
		bool found = false;
		for (const auto &i : b.at("items")) {
			found = found || (i.contains("label") && i.at("label") == label);
		}
		CHECK_MESSAGE(found, id << ": " << label);
	}
}
