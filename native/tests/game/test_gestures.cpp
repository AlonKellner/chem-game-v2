// Every gesture of the screen is listed, and its script does it (Stage 1438, GAME_SPEC §13.21; lab/gestures.hpp)
#include "lab/gestures.hpp"
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <regex>
#include <set>
#include <string>
#include <vector>

namespace {

namespace gestures = lab::gestures;

std::optional<std::string> data(const std::string &path) {
	return pupil::read("data/" + path);
}

gestures::List listed() {
	std::string why;
	std::optional<gestures::List> list = gestures::read(pupil::read("data/gestures.json"), why);
	REQUIRE_MESSAGE(list.has_value(), why);
	return *list;
}

// (Stage 1438, the inbox's condition q1748) wear, take_off and gear are excused as not played only while no bench offers
// gear: the benches (any JSON under data/ but its schemas) with a "gear" list that is not empty
std::vector<std::string> offering_gear() {
	std::vector<std::string> out;
	const std::filesystem::path root = std::filesystem::path(CHEM_REPO_ROOT) / "data";
	for (const auto &f : std::filesystem::recursive_directory_iterator(root)) {
		if (f.path().extension() != ".json" || f.path().string().find("/schema/") != std::string::npos) {
			continue;
		}
		std::ifstream in(f.path());
		const nlohmann::json j = nlohmann::json::parse(in, nullptr, false);
		bool offers = false;
		const auto walk = [&](const auto &self, const nlohmann::json &v) -> void {
			if (v.is_object()) {
				for (auto it = v.begin(); it != v.end() && !offers; ++it) {
					offers = (it.key() == "gear" && it.value().is_array() && !it.value().empty()) || offers;
					self(self, it.value());
				}
			} else if (v.is_array()) {
				for (const nlohmann::json &e : v) {
					self(self, e);
				}
			}
		};
		walk(walk, j);
		if (offers) {
			out.push_back(std::filesystem::relative(f.path(), root.parent_path()).string());
		}
	}
	return out;
}

std::vector<std::string> gear_excuses_expired(const gestures::List &list, const std::vector<std::string> &offering) {
	std::vector<std::string> out;
	if (offering.empty()) {
		return out;
	}
	for (const char *excused : { "do wear", "do take_off", "gear" }) {
		if (list.not_played.count(excused) != 0) {
			out.push_back(std::string("\"") + excused + "\" is excused as not played, but " + offering.front() +
				      " offers gear: Playtest adds its row and script (data/gestures.json), and the excuse goes");
		}
	}
	return out;
}

gestures::Played played(const std::string &at, const std::string &script, const std::vector<std::string> &marks) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = gestures::open(at, data, why);
	REQUIRE_MESSAGE(ui != nullptr, at << ": " << why);
	lab::HandPlayer player(std::move(ui), {}, "test");
	return gestures::play(player, script, marks);
}

bool has(const std::vector<std::string> &lines, const std::string &part) {
	return std::any_of(lines.begin(), lines.end(), [&](const std::string &l) { return l.find(part) != std::string::npos; });
}

} // namespace

// (the scripts are played in test_gestures_1.cpp to _4.cpp, a share each)
TEST_CASE("gestures: every row has its script, and every script its row (Stage 1438)") {
	std::set<std::string> ids;
	for (const gestures::Row &row : listed().rows) {
		ids.insert(row.id);
		CHECK_MESSAGE(std::filesystem::exists(std::string(CHEM_REPO_ROOT) + "/data/gestures/" + row.id + ".txt"), row.id << ": no data/gestures/" << row.id << ".txt");
	}
	for (const auto &f : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + "/data/gestures")) {
		CHECK_MESSAGE(ids.count(f.path().stem().string()) == 1, f.path().filename().string() << " is no row's");
	}
}

TEST_CASE("gestures: every family of names the screen can give a control is listed, on a screen some script reaches or not (Stage 1438)") {
	// (the names' two sources; `unlisted` in the shares holds only what the scripts' screens show)
	std::set<std::string> families;
	const std::regex name("\"([a-z][a-z_-]*):[^\" ]*\"");
	for (const char *file : { "native/game/src/ui_names.cpp", "native/game/src/ui_a11y.cpp" }) {
		const std::string text = pupil::read(file);
		for (std::sregex_iterator m(text.begin(), text.end(), name), end; m != end; ++m) {
			families.insert((*m)[1].str());
		}
	}
	CHECK(families.count("valve") == 1);
	CHECK(families.count("replay") == 1);
	for (const char *part : { "add", "calc", "pick", "plan", "unmet", "write" }) {
		CHECK_MESSAGE(families.erase(part) == 1, part); // (a longer name's part: "notebook:" + "plan:add")
	}
	for (const std::string &line : gestures::unlisted(listed(), lab::command_names(), families)) {
		CHECK_MESSAGE(false, line);
	}
}

TEST_CASE("gestures: a command of the lab's or a control in no row, an excuse no longer true and a mark of no command are each told (Stage 1438)") {
	gestures::List list;
	list.rows.push_back({ "stir_it", "stir", "fizz", 1, { "click stir", "do stir" } });
	list.no_gesture["do wait"] = "the clock's";
	CHECK(has(gestures::unlisted(list, { "stir", "wait" }, { "stir" }), "\"key undo\" is in no row"));
	CHECK(has(gestures::unlisted(list, { "stir", "wait" }, { "stir" }), "\"wheel\" is in no row"));
	list.rows.push_back({ "keys", "the keys", "fizz", 1, { "key text", "key enter", "key escape", "key backspace", "key tab", "key back-tab", "key up", "key down", "key left", "key right", "key menu", "key view", "key undo", "key report", "wheel", "pan" } });
	CHECK(gestures::unlisted(list, { "stir", "wait" }, { "stir" }).empty());
	CHECK(has(gestures::unlisted(list, { "stir", "wait", "pour" }, { "stir" }), "\"do pour\" is in no row"));
	CHECK(has(gestures::unlisted(list, { "stir", "wait" }, { "stir", "valve" }), "\"valve\" is in no row"));
	CHECK(has(gestures::unlisted(list, { "wait" }, { "stir" }), "\"do stir\" is no command"));
	list.no_script["shake_it"] = "shake: no script yet";
	CHECK(gestures::unlisted(list, { "stir", "wait" }, { "stir" }).empty());
	list.no_script["stir_it"] = "stir: no script yet";
	CHECK(has(gestures::unlisted(list, { "stir", "wait" }, { "stir" }), "stir_it is said to have no script"));
	list.not_played["do stir"] = "later";
	CHECK(has(gestures::unlisted(list, { "stir", "wait" }, { "stir" }), "\"do stir\" is excused, and a row has it"));
}

TEST_CASE("gestures: a script whose gesture does nothing, does another thing, or is told another thing does not pass (Stage 1438)") {
	const std::string stirs = "move <item:flask>\nclick\nsays in your hand\n";
	CHECK(played("fizz", stirs, { "click item" }).ok);
	const gestures::Played shows_nothing = played("fizz", "move <item:flask>\nclick\n", { "click item" });
	CHECK(!shows_nothing.ok);
	CHECK_MESSAGE(shows_nothing.why.find("nothing shows") != std::string::npos, shows_nothing.why);
	const gestures::Played other = played("fizz", stirs, { "drag item" });
	CHECK(!other.ok);
	CHECK_MESSAGE(other.why.find("never did \"drag item\"") != std::string::npos, other.why);
	const gestures::Played told = played("fizz", stirs + "says a thing it does not say\n", { "click item" });
	CHECK(!told.ok);
	CHECK_MESSAGE(told.why.find("line 4") != std::string::npos, told.why);
	const gestures::Played gone = played("fizz", "move <item:nothing_here>\nclick\n", { "click nothing" });
	CHECK(!gone.ok);
	CHECK_MESSAGE(gone.why.find("is not on the screen") != std::string::npos, gone.why);
	CHECK(!played("fizz", "release\n", {}).ok);
	CHECK(!played("fizz", "move 700,300\ngiven {\"do\": \"wait\", \"seconds\": 1}\n", {}).ok);
}

TEST_CASE("gestures: wearing gear is excused as not played only while no bench offers gear (Stage 1438, inbox q1748)") {
	for (const std::string &line : gear_excuses_expired(listed(), offering_gear())) {
		CHECK_MESSAGE(false, line);
	}
	// it fires: a bench that offers gloves while the three are still excused
	gestures::List list;
	list.not_played["do wear"] = "no bench offers gear";
	list.not_played["gear"] = "a piece of gear's";
	const std::vector<std::string> told = gear_excuses_expired(list, { "data/benches/carry_it_safely.json" });
	REQUIRE(told.size() == 2);
	CHECK(told[0].find("Playtest") != std::string::npos);
	CHECK(gear_excuses_expired(list, {}).empty());
}
