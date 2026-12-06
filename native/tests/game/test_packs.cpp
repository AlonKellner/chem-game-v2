// Level packs (Stage 245, GAME_SPEC §13.15; §18 D24; the roadmap's T-ED-5): a pack made of levels reads back as those
// levels, the same bytes made again; a pack that is not one is refused whole, saying why; on the screen a pack's
// levels are a group of the list, named by it, each with its identity.
#include "authoring.hpp"
#include "lab/lab.hpp"
#include "lab/level.hpp"
#include "lab/library.hpp"
#include "lab/pack.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"
#include "lab/zip.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

#include <functional>
#include <map>
#include <string>
#include <vector>

namespace {

using nlohmann::json;

// a level of the game's catalogue as it would go into a pack: its entry, its files' texts
lab::PackLevel level_of(const json &e) {
	lab::PackLevel l;
	l.entry = e;
	const auto text = [](const json &v) { return v.is_string() ? pupil::read("data/" + v.get<std::string>()) : v.is_object() ? v.dump() : std::string(); };
	l.bench = text(e.value("bench", json()));
	l.tutorial = text(e.value("tutorial", json()));
	return l;
}

std::vector<lab::PackLevel> game_levels() {
	std::vector<lab::PackLevel> out;
	const json catalogue = json::parse(pupil::read("data/experiments.json"));
	for (const json &e : catalogue.at("experiments")) {
		if (e.contains("bench")) {
			out.push_back(level_of(e));
		}
	}
	return out;
}

// a pack's bytes with an entry's method changed: a compressed entry, as a zip tool makes one
std::string compressed(std::string bytes) {
	for (size_t at = 0; at + 4 <= bytes.size(); ++at) {
		if (bytes.compare(at, 4, std::string("PK\x01\x02", 4)) == 0) {
			bytes[at + 10] = 8; // (the central directory's: deflate)
		} else if (bytes.compare(at, 4, std::string("PK\x03\x04", 4)) == 0) {
			bytes[at + 8] = 8;
		}
	}
	return bytes;
}

} // namespace

TEST_CASE("packs: every level of the game made into one pack reads back as those levels, each entry and file as it was; made again, the same bytes (D24) (Stage 245)") {
	const std::vector<lab::PackLevel> levels = game_levels();
	REQUIRE(levels.size() > 50);
	std::string bytes, why;
	REQUIRE_MESSAGE(lab::make_pack(levels, bytes, why), why);
	lab::Pack p;
	REQUIRE_MESSAGE(lab::read_pack("all", bytes, p, why), why);
	CHECK(p.name == "all");
	const json &entries = p.catalogue.at("experiments");
	REQUIRE(entries.size() == levels.size());
	for (size_t k = 0; k < levels.size(); ++k) {
		const json &e = entries.at(k);
		const std::string id = levels[k].entry.at("id");
		CHECK(e.at("id") == id);
		CHECK(e.at("title") == levels[k].entry.at("title"));
		CHECK(e.at("bench") == id + "/bench.json");
		CHECK(p.files.at(id + "/bench.json") == levels[k].bench);
		if (levels[k].tutorial.empty()) {
			CHECK_FALSE(e.contains("tutorial"));
		} else {
			CHECK(p.files.at(e.at("tutorial").get<std::string>()) == levels[k].tutorial);
		}
		for (const char *key : { "summary", "keywords", "limits", "from" }) {
			CHECK_MESSAGE(e.value(key, json()) == levels[k].entry.value(key, json()), id << ": " << key);
		}
	}
	std::string again;
	REQUIRE(lab::make_pack(levels, again, why));
	CHECK(again == bytes);
	CHECK(lab::pack_id("all", "demo") == "all/demo");
}

TEST_CASE("packs: a pack that is not one is refused whole, saying why: compressed, a path outside it or twice, no catalogue, a file it names missing, a bad name; replays found under replays/ (D24) (Stage 245)") {
	std::vector<lab::PackLevel> levels = game_levels();
	levels.resize(2);
	levels[0].replays = { "{\"format\":\"chem-journal/1\"}\n" };
	std::string bytes, why;
	REQUIRE(lab::make_pack(levels, bytes, why));
	lab::Pack p;
	REQUIRE_MESSAGE(lab::read_pack("two", bytes, p, why), why);
	CHECK(p.replays == std::vector<std::string>{ "replays/" + levels[0].entry.at("id").get<std::string>() + "-1.jsonl" });

	const auto refused = [&](const std::string &name, const std::string &b, const std::string &said) {
		lab::Pack q;
		std::string no;
		CHECK_FALSE(lab::read_pack(name, b, q, no));
		CHECK_MESSAGE(no.find(said) != std::string::npos, no);
	};
	refused("two", compressed(bytes), "zipped stored (zip -0)");
	refused("two packs", bytes, "not a pack's name");
	refused("two", "not a zip", "two.zip");
	std::vector<lab::zip::Entry> entries;
	REQUIRE(lab::zip::read(bytes, entries, why));
	const auto with = [&](const std::function<void(std::vector<lab::zip::Entry> &)> &change) {
		std::vector<lab::zip::Entry> e = entries;
		change(e);
		return lab::zip::stored(e);
	};
	refused("two", with([](auto &e) { e.push_back(lab::zip::Entry{ "../outside.json", "{}" }); }), "not a path inside it");
	refused("two", with([](auto &e) { e.push_back(lab::zip::Entry{ "/etc/x", "{}" }); }), "not a path inside it");
	refused("two", with([](auto &e) { e.push_back(e.back()); }), "in it twice");
	refused("two", with([](auto &e) { e.erase(e.begin()); }), "no experiments.json");
	refused("two", with([](auto &e) { e.front().data = "{\"format\": \"chem-experiments/1\"}"; }), "experiments.json");
	const std::string tutorial = levels[0].entry.at("id").get<std::string>() + "/tutorial.json";
	refused("two", with([&](auto &e) { std::erase_if(e, [&](const lab::zip::Entry &x) { return x.name == tutorial; }); }), "is not in it");
	CHECK_FALSE(lab::make_pack({}, bytes, why));
	levels[1].entry["id"] = levels[0].entry.at("id");
	CHECK_FALSE(lab::make_pack(levels, bytes, why));
	CHECK(why.find("two levels") != std::string::npos);
}

namespace {

// the screen with the game's catalogue
void listed(pupil::Pupil &p) {
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(pupil::read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
}

// each level's identity on the screen, by its id: the level shown once it is chosen
std::map<std::string, std::string> identities(pupil::Pupil &p, const std::vector<std::string> &ids) {
	std::map<std::string, std::string> out;
	for (const std::string &id : ids) {
		std::string why;
		REQUIRE_MESSAGE(p.ui->choose(id, why), id << ": " << why);
		const lab::LevelView v = p.ui->level();
		CHECK(v.id == id);
		out[id] = v.sha256;
		CHECK_MESSAGE((v.standing == lab::LevelStanding::Published || v.standing == lab::LevelStanding::Yours), id << ": " << v.said());
	}
	return out;
}

} // namespace

TEST_CASE("packs: every level of the game as a pack on the screen: listed after the game's, each named by the pack and the same challenge as the game's, by its identity; a second pack of the same levels listed beside it (D24) (Stage 245)") {
	pupil::Pupil p;
	listed(p);
	const std::vector<lab::PackLevel> levels = game_levels();
	std::string bytes, why;
	REQUIRE(lab::make_pack(levels, bytes, why));
	REQUIRE_MESSAGE(p.ui->pack("all", bytes, why), why);
	REQUIRE_MESSAGE(p.ui->pack("again", bytes, why), why);
	CHECK(p.ui->packs() == std::vector<std::string>{ "again", "all" });
	std::vector<std::string> game, packed;
	for (const lab::PackLevel &l : levels) {
		game.push_back(l.entry.at("id"));
		packed.push_back(lab::pack_id("all", l.entry.at("id").get<std::string>()));
	}
	const std::map<std::string, std::string> theirs = identities(p, game), ours = identities(p, packed);
	for (size_t k = 0; k < game.size(); ++k) {
		CHECK_MESSAGE(ours.at(packed[k]) == theirs.at(game[k]), game[k]);
	}
	CHECK(identities(p, { "again/demo" }).at("again/demo") == theirs.at("demo"));
	CHECK(p.ui->level().standing == lab::LevelStanding::Published); // (a pack's level: the published challenge)
	// listed, each marked with its pack (the list opens with the level shown in sight)
	REQUIRE(p.ui->choose("all/demo", why));
	p.click("menu:experiments");
	p.frames(2);
	CHECK(p.drawn("pack: all"));
	// replaced by a pack of the same name: one of three levels
	std::vector<lab::PackLevel> three(levels.begin(), levels.begin() + 3);
	REQUIRE(lab::make_pack(three, bytes, why));
	REQUIRE_MESSAGE(p.ui->pack("all", bytes, why), why);
	CHECK_FALSE(p.ui->choose(packed[5], why));
	CHECK(p.ui->choose(packed[2], why));
}

TEST_CASE("packs: a pack's level plays as the game's and is copied as a published one; a pack with a level that does not open is refused whole; a bench changed after the pack was made is another challenge (D24's self-test) (Stage 245)") {
	pupil::Pupil p;
	listed(p);
	std::vector<lab::PackLevel> levels = game_levels();
	levels.resize(3);
	REQUIRE(levels[0].entry.at("id") == "demo");
	std::string bytes, why;
	REQUIRE(lab::make_pack(levels, bytes, why));
	REQUIRE_MESSAGE(p.ui->pack("mine", bytes, why), why);
	REQUIRE(p.ui->choose("demo", why));
	const std::string game_digest = p.ui->lab().digest();
	REQUIRE(p.ui->choose("mine/demo", why));
	CHECK(p.ui->lab().digest() == game_digest);
	CHECK(p.ui->level().title == levels[0].entry.at("title").get<std::string>());
	// "edit a copy": the author mode on a copy of it
	REQUIRE_MESSAGE(p.ui->author("mine/demo", why), why);
	CHECK(p.ui->authoring());
	CHECK(json::parse(p.ui->authored_bench()).at("items") == json::parse(levels[0].bench).at("items"));

	// a level that does not open: the pack refused, the one listed before kept
	pupil::Pupil q;
	listed(q);
	std::vector<lab::PackLevel> broken = levels;
	broken[1].bench = "{\"format\": \"chem-bench/2\", \"items\": [{\"id\": \"x\", \"kind\": \"no such kind\"}]}";
	REQUIRE(lab::make_pack(broken, bytes, why));
	CHECK_FALSE(q.ui->pack("broken", bytes, why));
	CHECK_MESSAGE(why.find("broken.zip: ") == 0, why);
	CHECK(q.ui->packs().empty());

	// changed after it was made: another identity, not the game's challenge
	std::vector<lab::PackLevel> changed = levels;
	json bench = json::parse(changed[0].bench);
	bench["note"] = "changed after the pack was made";
	changed[0].bench = bench.dump();
	REQUIRE(lab::make_pack(changed, bytes, why));
	REQUIRE_MESSAGE(q.ui->pack("changed", bytes, why), why);
	REQUIRE(q.ui->choose("demo", why));
	const std::string published = q.ui->level().sha256;
	REQUIRE(q.ui->choose("changed/demo", why));
	CHECK(q.ui->level().sha256 != published);
}

namespace {

// the player's own levels: two of the game's benches kept under their own names (with the demo's tutorial on one)
void own_levels(pupil::Pupil &p) {
	const json catalogue = json::parse(pupil::read("data/experiments.json"));
	json mine{ { "format", "chem-experiments/1" }, { "experiments", json::array() } };
	for (const json &e : catalogue.at("experiments")) {
		if (e.value("id", "") == "demo" || e.value("id", "") == "solution_heat") {
			json entry = e;
			entry["id"] = "my_" + e.at("id").get<std::string>();
			entry["title"] = "My " + e.at("title").get<std::string>();
			mine["experiments"].push_back(entry);
		}
	}
	REQUIRE(mine.at("experiments").size() == 2);
	std::string why;
	REQUIRE_MESSAGE(p.ui->authored(mine.dump(), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
}

void clicked(pupil::Pupil &p, const std::string &what) {
	REQUIRE_MESSAGE(authoring::on_screen(*p.ui, what), what << " is not on the screen");
	p.click(what);
	p.frames(2);
}

} // namespace

TEST_CASE("packs: made on the screen from the player's own levels, ticked and named: listed at once and given to the host, reading back as those levels with their identities; a bad name and none ticked refused; \"import a pack\" asks the host once (Stage 245)") {
	pupil::Pupil p;
	listed(p);
	own_levels(p);
	const std::map<std::string, std::string> own = identities(p, { "my_demo", "my_solution_heat" });
	// (their identities: "yours", so not judged published)
	clicked(p, "menu:experiments");
	clicked(p, "menu:packs");
	CHECK(p.drawn("No packs yet"));
	clicked(p, "packs:import");
	CHECK(p.ui->take_import_asked());
	CHECK_FALSE(p.ui->take_import_asked());
	clicked(p, "packs:make");
	CHECK(p.ui->message().find("a pack's name") != std::string::npos);
	clicked(p, "packs:name");
	authoring::typed(p, "two levels"); // (the space is not a name's: left out)
	CHECK(p.drawn("twolevels_"));
	p.ui->key(lab::Ui::KeyEnter);
	p.frames(2);
	CHECK(p.ui->message() == "tick a level or more to make a pack");
	clicked(p, "packs:level:my_demo");
	clicked(p, "packs:level:my_solution_heat");
	clicked(p, "packs:make");
	CHECK_MESSAGE(p.ui->message().find("pack twolevels: 2 levels") == 0, p.ui->message());
	CHECK(p.drawn("twolevels: 2 levels"));
	const std::vector<lab::exports::File> made = p.ui->take_packs();
	REQUIRE(made.size() == 1);
	CHECK(made[0].name == "twolevels.zip");
	CHECK(p.ui->take_packs().empty());
	lab::Pack read;
	std::string why;
	REQUIRE_MESSAGE(lab::read_pack("twolevels", made[0].text, read, why), why);
	CHECK(read.catalogue.at("experiments").size() == 2);
	// on another screen, the pack's levels are the same challenges as the player's own
	pupil::Pupil q;
	listed(q);
	REQUIRE_MESSAGE(q.ui->pack("twolevels", made[0].text, why), why);
	for (const char *id : { "my_demo", "my_solution_heat" }) {
		const std::string named = lab::pack_id("twolevels", id);
		REQUIRE(q.ui->choose(named, why));
		CHECK(q.ui->level().sha256 == own.at(id));
	}
}

TEST_CASE("packs: played at a person's pace (data/plays/packs.json): the panel opened, one of the player's own levels ticked, the pack named and made; the list searched for it and its level chosen, the same challenge as the player's own (Stage 245)") {
	pupil::Pupil p;
	listed(p);
	own_levels(p);
	const std::map<std::string, std::string> own = identities(p, { "my_demo" });
	std::string why;
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(pupil::read("data/plays/packs.json"), play, why), why);
	std::map<std::string, std::string> said;
	std::map<std::string, bool> listing; // at each mark: the pack's level a row of the list in sight
	std::vector<lab::exports::File> made;
	for (int i = 0; i < 4000 && play.next(*p.ui); ++i) {
		p.ui->frame(1.0 / 60.0);
		if (!play.mark().empty()) {
			said[play.mark()] = p.ui->message();
			listing[play.mark()] = authoring::on_screen(*p.ui, "experiment:mine/my_demo");
		}
		for (lab::exports::File &f : p.ui->take_packs()) {
			made.push_back(std::move(f));
		}
	}
	CHECK(play.over());
	CHECK_MESSAGE(play.missed().empty(), "not on the screen when its step came: " << play.missed());
	CHECK_MESSAGE(play.refused().empty(), play.refused());
	CHECK_MESSAGE(said["made"].find("pack mine: 1 level") == 0, said["made"]);
	REQUIRE(made.size() == 1);
	CHECK(made[0].name == "mine.zip");
	CHECK_FALSE(listing["named"]);
	CHECK(listing["searched"]);
	const lab::LevelView v = p.ui->level();
	CHECK(v.id == "mine/my_demo");
	CHECK(v.sha256 == own.at("my_demo"));
}

namespace {

// a level of the player's own whose files are not the game's: the dilution with its tutorial's title changed
const std::function<std::optional<std::string>(const std::string &)> own_files = [](const std::string &path) -> std::optional<std::string> {
	if (path == "mine/dilution.json") {
		json t = json::parse(pupil::read("data/tutorials/dilution.json"));
		t["title"] = "My dilution";
		return t.dump();
	}
	return pupil::read("data/" + path);
};

void own_dilution(pupil::Pupil &p) {
	const json mine{ { "format", "chem-experiments/1" },
		{ "experiments", json::array({ json{ { "id", "my_dilution" }, { "title", "My dilution" }, { "summary", "the dilution, mine" }, { "bench", "benches/dilution.json" }, { "tutorial", "mine/dilution.json" } } }) } };
	std::string why;
	REQUIRE_MESSAGE(p.ui->authored(mine.dump(), why, own_files), why);
}

// a journal of a level played a little (chosen, a few seconds on the screen)
std::string journal_of(const std::string &id, bool own) {
	pupil::Pupil p;
	listed(p);
	if (own) {
		own_dilution(p);
	}
	std::string why;
	p.ui->record("test");
	REQUIRE_MESSAGE(p.ui->choose(id, why), why);
	p.frames(60);
	p.ui->mark_journal();
	return p.ui->take_journal();
}

// a pack's levels made into a pack again, without its replays
std::string make_pack_without_replays(const lab::Pack &p) {
	std::vector<lab::PackLevel> levels;
	for (const json &e : p.catalogue.at("experiments")) {
		lab::PackLevel l;
		l.entry = e;
		l.bench = p.files.at(e.at("bench").get<std::string>());
		l.tutorial = p.files.at(e.at("tutorial").get<std::string>());
		levels.push_back(std::move(l));
	}
	std::string bytes, why;
	REQUIRE_MESSAGE(lab::make_pack(levels, bytes, why), why);
	return bytes;
}

} // namespace

TEST_CASE("packs: made \"with my replays\": each ticked level's journals by its identity go in, each once, a journal of the game's level not; the pack's replays listed by the replay library with the pack as their source, the published challenge to its viewer, opened by their text (D24) (Stage 245)") {
	const std::string mine = journal_of("my_dilution", true), games = journal_of("dilution", false);
	pupil::Pupil p;
	listed(p);
	own_dilution(p);
	std::string why;
	REQUIRE_MESSAGE(p.ui->set_journals(R"([["2026-12-06_11-00-00.jsonl","2026-12-06 11:00:00"],["2026-12-06_10-00-00.jsonl","2026-12-06 10:00:00"],["/friends/x.jsonl","x","friends"]])", why), why);
	REQUIRE_MESSAGE(p.ui->read_journal("2026-12-06_11-00-00.jsonl", mine, why), why);
	REQUIRE_MESSAGE(p.ui->read_journal("2026-12-06_10-00-00.jsonl", games, why), why);
	REQUIRE_MESSAGE(p.ui->read_journal("/friends/x.jsonl", mine, why), why); // (another's, though of the same level: not the player's)
	clicked(p, "menu:experiments");
	clicked(p, "menu:packs");
	clicked(p, "packs:level:my_dilution");
	clicked(p, "packs:replays");
	clicked(p, "packs:name");
	authoring::typed(p, "withreplays");
	p.ui->key(lab::Ui::KeyEnter);
	p.frames(2);
	CHECK_MESSAGE(p.ui->message().find("pack withreplays: 1 level, 1 replay,") == 0, p.ui->message());
	CHECK(p.drawn("withreplays: 1 level, 1 replay"));
	const std::vector<lab::exports::File> made = p.ui->take_packs();
	REQUIRE(made.size() == 1);
	lab::Pack read;
	REQUIRE_MESSAGE(lab::read_pack("withreplays", made[0].text, read, why), why);
	REQUIRE(read.replays.size() == 1);
	CHECK(read.files.at(read.replays[0]) == mine);

	// on another screen: the pack's replay a row of the library, from the pack, its level the published challenge there
	pupil::Pupil q;
	listed(q);
	REQUIRE_MESSAGE(q.ui->pack("withreplays", made[0].text, why), why);
	REQUIRE_MESSAGE(q.ui->set_journals("[]", why), why);
	clicked(q, "menu:experiments");
	float x = 0, y = 0;
	if (!q.ui->locate("library:filter", x, y)) {
		clicked(q, "menu:replays");
	}
	CHECK(q.drawn("My dilution"));
	CHECK(q.drawn("the published challenge - from pack: withreplays"));
	clicked(q, "library:row:0");
	const std::string asked = q.ui->take_replay_asked();
	CHECK(asked == "pack:withreplays/" + read.replays[0]);
	CHECK(q.ui->pack_journal(asked) == mine);
	CHECK(q.ui->pack_journal("pack:withreplays/experiments.json").empty()); // (a replay's only)
	CHECK(q.ui->pack_journal("pack:other/" + read.replays[0]).empty());
	// a pack of the same name again, without replays: its replay is no longer listed
	REQUIRE_MESSAGE(q.ui->pack("withreplays", make_pack_without_replays(read), why), why);
	q.frames(2);
	CHECK_FALSE(q.drawn("from pack: withreplays"));
}
