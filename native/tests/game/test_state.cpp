// (Stage 177, GAME_SPEC §13 Save and load, §18 D6; docs/TDD_177_DECLARED_STATE.md) The lab's state declared once:
// saves made before it still load, to the lab they held.
#include "lab/lab.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>


#include <algorithm>
#include <cstdint>
#include <fstream>
#include <sstream>
#include <string>

namespace {

using json = nlohmann::json;

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

// a chem-save/1 save, as the game wrote it before Stage 177, and the digest of the lab it held (Stage 181: the digest
// made from the records; before it, d8be22ca..., 58c279d5..., 84eabd85...)
struct Old {
	const char *file;
	const char *digest;
};
const Old OLD[] = {
	{ "native/tests/data/saves/chem-save-1/demo_1.json", "053ad509ce9d25cfc4de04ddd1b584d6acffeec43b3370d61947979d4a44b690" }, // the demo saved after its first command
	{ "native/tests/data/saves/chem-save-1/demo_25.json", "df1b9a12f9cbe00d0650a8ef3d9529354fa02fd4841a68873f6f30a9d2c54c63" }, // the demo near its end (Stage 256: 8e1e06b7... before; the room's water)
	{ "bench/states/t1_expulsion_rounding.json", "b598631629c9a8eef679100c858f6a84ad588567f0285d2a8bc5a6e62661d023" }, // (Stage 12) a save of fifteen species
};

} // namespace

TEST_CASE("state: a save from before Stage 177 loads to the lab it held, and saved again loads to the same (Stage 177)") {
	for (const Old &old : OLD) {
		CAPTURE(old.file);
		std::string why;
		const std::string text = read(old.file);
		auto lab = lab::Lab::load(text, why);
		REQUIRE_MESSAGE(lab != nullptr, why);
		CHECK(lab->digest() == old.digest);
		auto again = lab::Lab::load(lab->save(), why); // as it saves now
		REQUIRE_MESSAGE(again != nullptr, why);
		CHECK(again->digest() == lab->digest());
		CHECK(again->save() == lab->save());
	}
}

TEST_CASE("state: a save names its species by id: one made on the tables in another order loads to the same lab, and one holding a species the tables have not is refused by name (Stage 177)") {
	std::string why;
	auto lab = lab::Lab::load(read("native/tests/data/saves/chem-save-1/demo_25.json"), why);
	REQUIRE_MESSAGE(lab != nullptr, why);
	const json saved = json::parse(lab->save());
	REQUIRE(saved.at("format") == "chem-save/2");
	const size_t n = saved.at("species").size();
	REQUIRE(n > 10);
	// the same save, on its species reversed: its head's ids, each cell's amounts and grains, what is carried (a
	// key's low 24 bits), what the notices saw each item hold
	json other = saved;
	std::reverse(other["species"].begin(), other["species"].end());
	for (json &cell : other["cells"]) {
		for (const char *key : { "amount", "particles" }) {
			json &list = cell[key];
			list.get_ref<json::array_t &>().resize(n, 0);
			std::reverse(list.begin(), list.end());
		}
	}
	if (other["remainders"].contains("carried")) {
		for (json &c : other["remainders"]["carried"]) {
			const uint64_t key = c[0].get<uint64_t>();
			c[0] = (key & ~uint64_t{ 0xffffff }) | (n - 1 - (key & 0xffffff));
		}
	}
	json &present = other["bench"]["notices"]["present"];
	for (size_t i = 0; i + n <= present.size(); i += n) {
		std::reverse(present.begin() + static_cast<std::ptrdiff_t>(i), present.begin() + static_cast<std::ptrdiff_t>(i + n));
	}
	auto reordered = lab::Lab::load(other.dump(), why);
	REQUIRE_MESSAGE(reordered != nullptr, why);
	CHECK(reordered->digest() == lab->digest());
	CHECK(reordered->save() == lab->save()); // saved again, on the lab's own tables
	// a species the tables have not: refused by its name where a cell holds it, read where none does
	json unknown = saved;
	unknown["species"].push_back("unobtainium");
	auto unheld = lab::Lab::load(unknown.dump(), why);
	REQUIRE_MESSAGE(unheld != nullptr, why);
	CHECK(unheld->digest() == lab->digest());
	unknown["cells"][1]["amount"].get_ref<json::array_t &>().resize(n + 1, 0);
	unknown["cells"][1]["particles"].get_ref<json::array_t &>().resize(n + 1, 0);
	unknown["cells"][1]["amount"][n] = 7;
	CHECK(lab::Lab::load(unknown.dump(), why) == nullptr);
	CHECK(why.find("unobtainium") != std::string::npos);
	// other reactions: refused, the first that differs named
	json reactions = saved;
	reactions["reactions"]["rated"][0] = "no_such_reaction";
	CHECK(lab::Lab::load(reactions.dump(), why) == nullptr);
	CHECK(why.find("no_such_reaction") != std::string::npos);
}

TEST_CASE("state: a lab loaded keeps its ledger of what crossed the world's boundary (C9; Stage 177: it began again before)") {
	std::string why;
	auto lab = lab::Lab::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(lab != nullptr, why);
	REQUIRE_MESSAGE(lab->command(R"({"do": "take", "supply": "beaker", "at": [24, 19]})", why), why);
	const json before = json::parse(lab->report()).at("conserved");
	REQUIRE(before.at("supplied_g").get<double>() > 0.0);
	auto loaded = lab::Lab::load(lab->save(), why);
	REQUIRE_MESSAGE(loaded != nullptr, why);
	const json after = json::parse(loaded->report()).at("conserved");
	CHECK(after.at("supplied_g") == before.at("supplied_g"));
	CHECK(after.at("expected") == before.at("expected"));
	CHECK(after.at("unchanged").get<bool>());
	CHECK(loaded->digest() == lab->digest());
	// a lab that took nothing in and let nothing out saves as before: no ledger
	auto plain = lab::Lab::open(read("data/benches/lab.json"), why);
	REQUIRE(plain != nullptr);
	CHECK_FALSE(json::parse(plain->save()).at("bench").contains("ledger"));
	CHECK(json::parse(lab->save()).at("bench").contains("ledger"));
}

// (Stage 266, GAME_SPEC §4.7) the step's parts held off in a cell or along an edge are the world's state: saved and
// digested where some are, and a save with none saves and digests as before
TEST_CASE("state: a cell's and an edge's parts held off are saved and loaded, and a lab with none saves as before (Stage 266)") {
	std::string why;
	auto lab = lab::Lab::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(lab != nullptr, why);
	REQUIRE_MESSAGE(lab->command(R"({"do": "take", "supply": "beaker", "at": [24, 19]})", why), why);
	json save = json::parse(lab->save());
	for (const json &c : save.at("cells")) {
		REQUIRE_FALSE(c.contains("off"));
	}
	for (const json &e : save.at("edges")) {
		REQUIRE_FALSE(e.contains("off"));
	}
	REQUIRE(save.at("cells").size() > 1);
	REQUIRE(save.at("edges").size() > 0);
	save.at("cells").at(1)["off"] = 3; // the reactions and the heat held off in it
	save.at("edges").at(0)["off"] = 128; // the exchange along it
	auto held = lab::Lab::load(save.dump(), why);
	REQUIRE_MESSAGE(held != nullptr, why);
	const json again = json::parse(held->save());
	CHECK(again.at("cells").at(1).at("off") == 3);
	CHECK(again.at("edges").at(0).at("off") == 128);
	CHECK(held->digest() != lab->digest());
	// held off as none is as before
	save.at("cells").at(1)["off"] = 0;
	save.at("edges").at(0)["off"] = 0;
	auto none = lab::Lab::load(save.dump(), why);
	REQUIRE_MESSAGE(none != nullptr, why);
	CHECK(none->digest() == lab->digest());
	CHECK_FALSE(json::parse(none->save()).at("cells").at(1).contains("off"));
	// a part that is none is refused
	save.at("cells").at(1)["off"] = 1 << 12;
	CHECK(lab::Lab::load(save.dump(), why) == nullptr);
}
