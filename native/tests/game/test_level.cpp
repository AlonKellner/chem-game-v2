// A level as a challenge (Stage 236, GAME_SPEC §13.12, §18 D19; docs/TDD_236_LEVEL_IDENTITY.md): a level's identity is
// its files', recorded with them in the screen's work, and what a replay's level is to whoever watches it.
#include "lab/level.hpp"
#include "lab/limits.hpp"
#include "lab/schema.hpp"
#include "lab/screen_replay.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace {

using json = nlohmann::json;

std::optional<std::string> data_file(const std::string &path) {
	return pupil::read("data/" + path);
}

std::string game_catalogue() {
	return pupil::read("data/experiments.json");
}

// the game's catalogue without one level: a viewer who does not have it
std::string catalogue_without(const std::string &id) {
	json c = json::parse(game_catalogue());
	json kept = json::array();
	for (const json &e : c.at("experiments")) {
		if (e.value("id", "") != id) {
			kept.push_back(e);
		}
	}
	c["experiments"] = kept;
	return c.dump();
}

// a level's identity as chem_tool levels makes it: its files read, the entry's rules joined
std::string identity_of(const std::string &id) {
	const json catalogue = json::parse(game_catalogue()); // (held: a temporary's items are gone before the loop's body)
	for (const json &e : catalogue.at("experiments")) {
		if (e.value("id", "") == id) {
			const std::string bench = pupil::read("data/" + e.at("bench").get<std::string>());
			const std::string tutorial = e.contains("tutorial") && e.at("tutorial").is_string() ? pupil::read("data/" + e.at("tutorial").get<std::string>()) : std::string();
			std::string why;
			const std::string joined = lab::entry_bench(e, bench, tutorial, why);
			REQUIRE_MESSAGE(!joined.empty(), why);
			return lab::level_sha256(joined, tutorial);
		}
	}
	FAIL("no level " << id);
	return {};
}

std::vector<json> lines_of(const std::string &text) {
	std::vector<json> out;
	std::istringstream in(text);
	for (std::string line; std::getline(in, line);) {
		if (!line.empty()) {
			out.push_back(json::parse(line));
		}
	}
	return out;
}

std::string text_of(const std::vector<json> &lines) {
	std::string out;
	for (const json &l : lines) {
		out += l.dump() + "\n";
	}
	return out;
}

// the level a journal's first screen names
json first_level(const std::string &journal) {
	for (const json &l : lines_of(journal)) {
		if (l.value("r", "") == "screen") {
			return l.at("screen").value("level", json());
		}
	}
	return json();
}

// a journal of a screen that plays `id` of the catalogue (and the author's own, where given) for a second
std::string played(const std::string &id, const std::string &authored = {}, const std::function<std::optional<std::string>(const std::string &)> &read_authored = {}) {
	pupil::Pupil p;
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(game_catalogue(), why, data_file), why);
	if (!authored.empty()) {
		REQUIRE_MESSAGE(p.ui->authored(authored, why, read_authored), why);
	}
	REQUIRE_MESSAGE(p.ui->choose(id, why), why);
	p.ui->record("test");
	p.frames(60);
	p.ui->mark_journal();
	return p.ui->take_journal();
}

// the replay's level, its screen given `catalogue` (none: no catalogue at all)
lab::LevelView replayed(const std::string &journal, const std::string &catalogue, const std::string &authored = {}, const std::function<std::optional<std::string>(const std::string &)> &read_authored = {}) {
	std::string why;
	const auto replay = lab::ScreenReplay::open(journal, why, [&](lab::Ui &ui) {
		std::string no;
		if (!catalogue.empty()) {
			REQUIRE_MESSAGE(ui.experiments(catalogue, no, data_file), no);
		}
		if (!authored.empty()) {
			REQUIRE_MESSAGE(ui.authored(authored, no, read_authored), no);
		}
	});
	REQUIRE_MESSAGE(replay != nullptr, why);
	return replay->ui().level();
}

} // namespace

TEST_CASE("level: its identity is SHA-256 over its files as played, canonical, the same on every machine; a rule, the seed or the tutorial changed another (Stage 236: D19)") {
	const std::string bench = R"({"format":"chem-bench/2","items":[],"seed":7})";
	const std::string spaced = "{ \"seed\": 7,\n\t\"items\": [ ],\n\t\"format\": \"chem-bench/2\" }";
	const std::string one = lab::level_sha256(bench, "");
	// pinned: hashlib.sha256(b"chem-level/1\n" + json.dumps({"bench": ..., "tutorial": None}, sort_keys=True,
	// separators=(",", ":")).encode()), so a change here is every level's identity changed
	CHECK(one == "77d600538fbb0d4945a3aeed6aeb5df59f628cfd508e5ebd83a2dd312a36cdde");
	CHECK(lab::level_sha256(spaced, "") == one); // (its keys' order and its spaces are not the level)
	CHECK(lab::level_sha256(R"({"format":"chem-bench/2","items":[],"seed":8})", "") != one);
	CHECK(lab::level_sha256(R"({"format":"chem-bench/2","items":[],"seed":7,"limits":{"debug":false}})", "") != one);
	CHECK(lab::level_sha256(bench, "{}") != one);
	CHECK(lab::level_sha256("not json", "").empty());
	CHECK(lab::level_sha256(bench, "[").empty());
}

TEST_CASE("level: a published level chosen is the published challenge, its identity chem_tool's, named in the screen's work beside its files; the free lab none (Stage 236: D19)") {
	pupil::Pupil p;
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(game_catalogue(), why, data_file), why);
	for (const std::string id : { "dilution", "beer", "demo" }) {
		REQUIRE_MESSAGE(p.ui->choose(id, why), why);
		const lab::LevelView v = p.ui->level();
		CHECK(v.id == id);
		CHECK(v.standing == lab::LevelStanding::Published);
		CHECK(v.said() == "the published challenge");
		CHECK(v.sha256 == identity_of(id));
		const json work = json::parse(p.ui->screen_work());
		CHECK_MESSAGE(lab::schema::check(work.dump(), "chem-screen/1", why), why);
		REQUIRE(work.contains("level"));
		CHECK(work.at("level").at("id") == id);
		CHECK(work.at("level").at("sha256") == v.sha256);
		CHECK(lab::level_sha256(work.at("bench").get<std::string>(), work.value("tutorial", "")) == v.sha256); // (its files beside it)
		p.click("reset");
		CHECK(p.ui->level().sha256 == v.sha256); // (reset: the same level)
	}
	REQUIRE_MESSAGE(p.ui->author("", why), why); // the author mode: the free lab
	CHECK(p.ui->level().standing == lab::LevelStanding::Free);
	CHECK(p.ui->level().said() == "the free lab");
	CHECK(!json::parse(p.ui->screen_work()).contains("level"));
}

TEST_CASE("level: a replay says what its level is to the viewer: the published challenge, a level you do not have (it still plays), another version where its files were changed; one edited by hand is said (Stage 236: D19)") {
	const std::string journal = played("dilution");
	CHECK(first_level(journal).at("sha256") == identity_of("dilution"));
	const lab::LevelView published = replayed(journal, game_catalogue());
	CHECK(published.standing == lab::LevelStanding::Published);
	CHECK(published.title == "Diluting an acid");
	const lab::LevelView missing = replayed(journal, catalogue_without("dilution"));
	CHECK(missing.standing == lab::LevelStanding::Unknown);
	CHECK(missing.id == "dilution");
	CHECK(missing.sha256 == identity_of("dilution"));
	CHECK(missing.said() == "a level you do not have");
	CHECK(replayed(journal, "").standing == lab::LevelStanding::Unknown); // (a screen with no catalogue at all)

	// D19's self-test: the bench of the journal's first screen given another seed by hand, its recorded identity left
	std::vector<json> lines = lines_of(journal);
	for (json &l : lines) {
		if (l.value("r", "") == "screen") {
			json bench = json::parse(l.at("screen").at("bench").get<std::string>());
			bench["seed"] = bench.value("seed", 0) + 1;
			l["screen"]["bench"] = bench.dump();
			break;
		}
	}
	const lab::LevelView edited = replayed(text_of(lines), game_catalogue());
	CHECK(edited.standing != lab::LevelStanding::Published);
	CHECK(edited.standing == lab::LevelStanding::Version); // (the viewer has a level of its id)
	CHECK(edited.recorded == identity_of("dilution"));
	CHECK(edited.sha256 != edited.recorded);
	CHECK(edited.said().find("another version of Diluting an acid") == 0);
	CHECK(edited.said().find("changed after it was recorded") != std::string::npos);
}

TEST_CASE("level: a published level authored is a copy: kept under the player's name it records the level it came from; played, it is yours, and to another an edited copy of it (Stage 236: D19)") {
	pupil::Pupil p;
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(game_catalogue(), why, data_file), why);
	// the list's row: "edit a copy", pressed at a person's pace
	p.click("menu:experiments");
	p.frames(20);
	CHECK(p.drawn("edit a copy"));
	p.click("menu:author:dilution");
	p.frames(20);
	REQUIRE(p.ui->authoring());
	CHECK(p.drawn("authoring a copy of Diluting an acid"));
	CHECK(p.drawn("this copy is another challenge"));
	p.ui->key(lab::Ui::KeyEscape);
	p.frames(2);
	p.click("inspect:bench:limit:debug"); // (a rule the copy changes: the debug panel hidden)
	p.frames(3);
	p.click("author:keep");
	p.frames(6);
	for (const char c : std::string("my_dilution")) {
		p.ui->key(lab::Ui::KeyText, static_cast<uint32_t>(c));
		p.frames(2);
	}
	p.ui->key(lab::Ui::KeyEnter);
	p.frames(3);
	std::map<std::string, std::string> kept;
	for (const lab::exports::File &f : p.ui->take_authored()) {
		kept[f.name] = f.text;
	}
	REQUIRE(kept.count("experiments.json") == 1);
	const json entry = json::parse(kept["experiments.json"]).at("experiments").at(0);
	CHECK(entry.at("id") == "my_dilution");
	CHECK(entry.at("from") == json{ { "id", "dilution" }, { "sha256", identity_of("dilution") } });
	CHECK(entry.at("tutorial") == "my_dilution/tutorial.json"); // (Stage 234's: a copy carries its level's tutorial)
	REQUIRE(kept.count("my_dilution/tutorial.json") == 1);
	CHECK_MESSAGE(lab::schema::check(kept["experiments.json"], "chem-experiments/1", why), why);
	const auto read_kept = [&](const std::string &path) -> std::optional<std::string> {
		return kept.count(path) ? std::optional<std::string>(kept[path]) : std::nullopt;
	};

	// played: yours, its source named
	p.click("author:leave");
	p.frames(3);
	REQUIRE(!p.ui->authoring());
	REQUIRE_MESSAGE(p.ui->choose("my_dilution", why), why);
	const lab::LevelView mine = p.ui->level();
	CHECK(mine.standing == lab::LevelStanding::Yours);
	CHECK(mine.from_id == "dilution");
	CHECK(mine.sha256 != identity_of("dilution"));

	// its replay: to its author theirs, to another an edited copy of the published level, to one without it unknown
	const std::string journal = played("my_dilution", kept["experiments.json"], read_kept);
	CHECK(first_level(journal).at("from").at("id") == "dilution");
	CHECK(replayed(journal, game_catalogue(), kept["experiments.json"], read_kept).standing == lab::LevelStanding::Yours);
	const lab::LevelView theirs = replayed(journal, game_catalogue());
	CHECK(theirs.standing == lab::LevelStanding::Copy);
	CHECK(theirs.said() == "an edited copy of Diluting an acid");
	CHECK(replayed(journal, catalogue_without("dilution")).standing == lab::LevelStanding::Unknown);

	// a copy of the copy keeps the first's source
	REQUIRE_MESSAGE(p.ui->author("my_dilution", why), why);
	p.ui->key(lab::Ui::KeyEscape);
	p.frames(2);
	p.click("inspect:bench:limit:report_truth");
	p.frames(3);
	p.click("author:keep");
	p.frames(6);
	p.ui->key(lab::Ui::KeyEnter);
	p.frames(3);
	for (const lab::exports::File &f : p.ui->take_authored()) {
		if (f.name == "experiments.json") {
			CHECK(json::parse(f.text).at("experiments").at(0).at("from").at("id") == "dilution");
		}
	}
}
