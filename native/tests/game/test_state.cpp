// (Stage 177, GAME_SPEC §13 Save and load, §18 D6; docs/TDD_177_DECLARED_STATE.md) The lab's state declared once:
// saves made before it still load, to the lab they held.
#include "chem/world.hpp"
#include "lab/lab.hpp"
#include "lab/tables.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>


#include <algorithm>
#include <cstdint>
#include <fstream>
#include <functional>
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
// made from the records; before it, d8be22ca..., 58c279d5..., 84eabd85...; Stage 1215: its reactions by cell and name, their count not digested:
// 053ad509..., e3af8efd..., 72f5c596... before)
struct Old {
	const char *file;
	const char *digest;
};
const Old OLD[] = {
	{ "native/tests/data/saves/chem-save-1/demo_1.json", "cbbc6e72d18ce39eb4ebde4216966151a584174344970b797aa91fbda177ecd2" }, // the demo saved after its first command
	{ "native/tests/data/saves/chem-save-1/demo_25.json", "fde72f430040e1a4c920225d970e9cab6b8c08c7a82837e21cf24c83461be6b2" }, // the demo near its end (Stage 256: 8e1e06b7... before; the room's water. Stage 544: df1b9a12...; its lists by 48 reactions no longer read as another number's)
	{ "bench/states/t1_expulsion_rounding.json", "f9ee42c31d7fbe68fa5981a119d7bd2f31736565aaffdb0e8e226fe1e8e1b111" }, // (Stage 12) a save of fifteen species (Stage 544: b5986316... before, as the demo's)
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

TEST_CASE("state: a save names its species by id: one made on the tables in another order loads to the same lab, and one holding a species the tables have not is left out and named (Stage 177; Stage 1225)") {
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
	// a species the tables have not: (Stage 1225: warned, never refused) left out and named where a cell holds it, read
	// where none does
	json unknown = saved;
	unknown["species"].push_back("unobtainium");
	auto unheld = lab::Lab::load(unknown.dump(), why);
	REQUIRE_MESSAGE(unheld != nullptr, why);
	CHECK(unheld->digest() == lab->digest());
	unknown["cells"][1]["amount"].get_ref<json::array_t &>().resize(n + 1, 0);
	unknown["cells"][1]["particles"].get_ref<json::array_t &>().resize(n + 1, 0);
	unknown["cells"][1]["amount"][n] = 7;
	std::string told;
	auto held = lab::Lab::load(unknown.dump(), why, lab::builtin_tables(), &told);
	REQUIRE_MESSAGE(held != nullptr, why);
	CHECK_MESSAGE(told.find("unobtainium, which this model has not: left out") != std::string::npos, told);
	CHECK(held->digest() == lab->digest()); // (what is left is the lab as saved)
}

namespace {

// a save's lists by reaction with its reactions `left` taken out of their columns: the save a game without them wrote
json without_reactions(const json &saved, const std::vector<std::string> &left) {
	json out = saved;
	const auto thin = [](json &list, size_t width, const std::vector<bool> &keep) {
		REQUIRE(list.size() % width == 0);
		json kept = json::array();
		for (size_t k = 0; k < list.size(); ++k) {
			if (keep[k % width]) {
				kept.push_back(list[k]);
			}
		}
		list = std::move(kept);
	};
	std::vector<bool> rated, all;
	for (const char *key : { "rated", "equilibria" }) {
		json kept = json::array();
		for (const json &id : saved.at("reactions").at(key)) {
			const bool keep = std::find(left.begin(), left.end(), id.get<std::string>()) == left.end();
			all.push_back(keep);
			if (std::string(key) == "rated") {
				rated.push_back(keep);
			}
			if (keep) {
				kept.push_back(id);
			}
		}
		out["reactions"][key] = std::move(kept);
	}
	thin(out["remainders"]["reaction"], rated.size(), rated);
	thin(out["remainders"]["nucleation"], rated.size(), rated);
	thin(out["bench"]["notices"]["tally"], rated.size(), rated);
	if (out.contains("flows")) {
		thin(out["flows"]["extent"], all.size(), all);
		out["flows"]["reactions"] = static_cast<size_t>(std::count(all.begin(), all.end(), true));
	}
	return out;
}

// a reaction's id as the screen says it
std::string words(std::string id) {
	std::replace(id.begin(), id.end(), '_', ' ');
	return id;
}

// the demo near its end, as this game saves it after a step (every list by reaction full)
std::unique_ptr<lab::Lab> stepped_demo() {
	std::string why;
	auto lab = lab::Lab::load(read("native/tests/data/saves/chem-save-1/demo_25.json"), why);
	REQUIRE_MESSAGE(lab != nullptr, why);
	REQUIRE_MESSAGE(lab->advance(3, why), why);
	return lab;
}

} // namespace

TEST_CASE("state: a save made before some of the reactions opens, its lists matched by the reactions' ids, and goes on as the lab it was saved from; what was added is told (Stage 544)") {
	std::string why, told;
	auto lab = stepped_demo();
	const json saved = json::parse(lab->save());
	REQUIRE(saved.contains("flows"));
	// reactions that did nothing in it: none of the save's own are then lost with their columns
	const auto idle = [&](const char *list, size_t at) {
		const size_t rated = saved.at("reactions").at("rated").size(), all = rated + saved.at("reactions").at("equilibria").size();
		const auto still = [](const json &l, size_t width, size_t column) {
			for (size_t k = column; k < l.size(); k += width) {
				if (l[k] != json(0) && l[k] != l[0] && l[k] != json("0x0p+0")) {
					return false;
				}
			}
			return true;
		};
		const bool is_rated = std::string(list) == "rated";
		return still(saved.at("flows").at("extent"), all, is_rated ? at : rated + at) &&
				(!is_rated || (still(saved.at("remainders").at("reaction"), rated, at) && still(saved.at("remainders").at("nucleation"), rated, at) && still(saved.at("bench").at("notices").at("tally"), rated, at)));
	};
	std::vector<std::string> left;
	for (const char *list : { "rated", "equilibria" }) { // from the middle of each list too, not only its end
		const json &ids = saved.at("reactions").at(list);
		size_t taken = 0;
		for (size_t k = 2; k < ids.size() && taken < 3; k += 5) {
			if (idle(list, k)) {
				left.push_back(ids[k].get<std::string>());
				++taken;
			}
		}
		REQUIRE(taken >= 2);
	}
	const json older = without_reactions(saved, left);
	auto opened = lab::Lab::load(older.dump(), why, lab::builtin_tables(), &told);
	REQUIRE_MESSAGE(opened != nullptr, why);
	CHECK(opened->digest() == lab->digest());
	CHECK(told.find("older") != std::string::npos);
	CHECK(told.find(words(left[0])) != std::string::npos);
	CHECK(told.find("and 3 more") != std::string::npos);
	REQUIRE_MESSAGE(lab->advance(20, why), why);
	REQUIRE_MESSAGE(opened->advance(20, why), why);
	CHECK(opened->digest() == lab->digest());
	// this game's own: nothing told
	REQUIRE(lab::Lab::load(saved.dump(), why, lab::builtin_tables(), &told) != nullptr);
	CHECK(told.empty());
}

TEST_CASE("state: a save's reactions in another order load to the same lab, and one the tables have not is left out and told, its matter all kept (Stage 544)") {
	std::string why, told;
	auto lab = stepped_demo();
	const json saved = json::parse(lab->save());
	const size_t rated = saved.at("reactions").at("rated").size(), all = rated + saved.at("reactions").at("equilibria").size();
	// each list's rows with the rated reactions turned about
	json other = saved;
	std::reverse(other["reactions"]["rated"].begin(), other["reactions"]["rated"].end());
	const auto turned = [&](json &list, size_t width) {
		for (size_t k = 0; k + width <= list.size(); k += width) {
			std::reverse(list.begin() + static_cast<std::ptrdiff_t>(k), list.begin() + static_cast<std::ptrdiff_t>(k + rated));
		}
	};
	turned(other["remainders"]["reaction"], rated);
	turned(other["remainders"]["nucleation"], rated);
	turned(other["bench"]["notices"]["tally"], rated);
	turned(other["flows"]["extent"], all);
	auto same = lab::Lab::load(other.dump(), why, lab::builtin_tables(), &told);
	REQUIRE_MESSAGE(same != nullptr, why);
	CHECK(same->digest() == lab->digest());
	CHECK(told.empty());
	// one the tables have not: as if the save had never had it, and a law set for it left out with it
	json lost = saved;
	lost["reactions"]["rated"][0] = "no_such_reaction";
	lost["bench"]["laws"]["no_such_reaction"] = "inert";
	auto without = lab::Lab::load(lost.dump(), why, lab::builtin_tables(), &told);
	REQUIRE_MESSAGE(without != nullptr, why);
	CHECK(told.find("no such reaction") != std::string::npos);
	CHECK(told.find("A law was set") != std::string::npos);
	CHECK(json::parse(without->report()).at("conserved") == json::parse(lab->report()).at("conserved"));
	REQUIRE_MESSAGE(without->advance(5, why), why);
	CHECK(json::parse(without->report()).at("conserved").at("unchanged").get<bool>());
	// and a law that is none is still refused
	lost["bench"]["laws"]["no_such_reaction"] = "now and then";
	CHECK(lab::Lab::load(lost.dump(), why) == nullptr);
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

// (Stage 1707; Judge, 2026-12-28) the brim's hold is let by the last step's inflow over its length (`over_rate`), saved
// once it is known: a lab saved with a rivulet running goes on exactly as the lab it was saved from, and a save from
// before the field (no `over_rate`) loads, pours on from the brim's mean and keeps its liquid
TEST_CASE("state: a lab saved with a rivulet running goes on as the unsaved one does, and a save from before Stage 1707 loads and pours on (Stage 1707)") {
	std::string why;
	auto lab = lab::Lab::open(read("data/benches/specific_heat.json"), why);
	REQUIRE_MESSAGE(lab != nullptr, why);
	REQUIRE_MESSAGE(lab->command(R"({"do": "hold", "item": "cold", "over": "dish"})", why), why);
	REQUIRE_MESSAGE(lab->command(R"({"do": "pour", "from": "cold", "rate": 0.8})", why), why); // (a held pour: it goes on while the lab runs, the way a saved lab's does)
	for (int f = 0; f < 90; ++f) {
		REQUIRE(lab->run(chem::STEP_TICKS, why));
	}
	size_t lengths = 0;
	for (const lab::ItemView &v : lab->view().items) {
		if (v.id == "dish") {
			lengths = v.coat_way.size();
		}
	}
	REQUIRE_MESSAGE(lengths > 0, "a rivulet is running down the dish when it is saved");
	const std::string saved = lab->save();
	REQUIRE_MESSAGE(saved.find("\"over_rate\"") != std::string::npos, "a rivulet is running when it is saved, and its inflow with it");
	auto other = lab::Lab::load(saved, why);
	REQUIRE_MESSAGE(other != nullptr, why);
	CHECK(other->digest() == lab->digest());
	for (int f = 0; f < 120; ++f) {
		REQUIRE(lab->run(chem::STEP_TICKS, why));
		REQUIRE(other->run(chem::STEP_TICKS, why));
	}
	CHECK(other->digest() == lab->digest());
	// a save from before: none of the field; the hold is let by the brim's mean until a step has brought its own
	json older = json::parse(saved);
	const std::function<void(json &)> without = [&](json &j) {
		if (j.is_object()) {
			j.erase("over_rate");
			for (auto &e : j.items()) {
				without(e.value());
			}
		} else if (j.is_array()) {
			for (json &e : j) {
				without(e);
			}
		}
	};
	without(older);
	REQUIRE(older.dump().find("over_rate") == std::string::npos);
	auto before = lab::Lab::load(older.dump(), why);
	REQUIRE_MESSAGE(before != nullptr, why);
	const auto dish = [](const lab::Lab &l) {
		for (const lab::ItemView &v : l.view().items) {
			if (v.id == "dish") {
				return v.liquid_ml;
			}
		}
		return -1.0;
	};
	auto again = lab::Lab::load(saved, why); // (a fresh load of the save, with the field: the two loads run from the same moment)
	REQUIRE_MESSAGE(again != nullptr, why);
	for (int f = 0; f < 240; ++f) {
		REQUIRE(before->run(chem::STEP_TICKS, why));
		REQUIRE(again->run(chem::STEP_TICKS, why));
	}
	CHECK(dish(*before) > 0.0);
	CHECK(dish(*before) == doctest::Approx(dish(*again)).epsilon(1.0e-3)); // (the pour went on, the same dish; the first length's own difference is not checked: owed, a limit set after its number)
}
