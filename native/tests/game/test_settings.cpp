// The settings (Stage 238, GAME_SPEC §13.13, §18 D22; docs/TDD_238_SETTINGS.md; the roadmap's T-COM-2): the player's
// preferences, chem-settings/1, kept by the host; the player's name in each journal; the rules of a lab that is not a
// published challenge set from the panel, through the lab's `rules` command, so a replay holds them.
#include "lab/journal.hpp"
#include "lab/knobs.hpp"
#include "lab/lab.hpp"
#include "lab/level.hpp"
#include "lab/schema.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace {

// (Stage 270) whether the screen has `what` where it can be pressed
bool located(lab::Ui &ui, const std::string &what) {
	float x = 0.0f, y = 0.0f;
	return ui.locate(what, x, y);
}

} // namespace

namespace {

using json = nlohmann::json;

std::optional<std::string> data_file(const std::string &path) {
	return pupil::read("data/" + path);
}

std::string game_catalogue() {
	return pupil::read("data/experiments.json");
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

void type(pupil::Pupil &p, const std::string &words) {
	for (const char c : words) {
		p.ui->key(lab::Ui::KeyText, static_cast<uint32_t>(c));
		p.frames(2);
	}
}

// the experiments' list opened on its settings, at a person's pace
void open_settings(pupil::Pupil &p) {
	p.click("menu:experiments");
	p.frames(20);
	p.click("menu:settings");
	p.frames(20);
}

void close_menu(pupil::Pupil &p) {
	p.ui->key(lab::Ui::KeyEscape);
	p.frames(3);
}

} // namespace

TEST_CASE("settings: the panel at a person's pace: a name typed, the thread, the governor, the journals and the export's formats; kept as chem-settings/1 and read back (Stage 238)") {
	pupil::Pupil p;
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(game_catalogue(), why, data_file), why);
	const json first = json::parse(p.ui->settings());
	CHECK_MESSAGE(lab::schema::check(first.dump(), "chem-settings/1", why), why);
	CHECK(first.at("threaded") == true);
	CHECK(first.at("governor") == true);
	CHECK(first.at("journals") == "ask");
	CHECK(!first.contains("player"));
	CHECK(first.at("export_formats_off") == json::array());
	CHECK_FALSE(p.ui->take_settings_changed());

	open_settings(p);
	CHECK(p.drawn("Settings: yours, kept between runs"));
	CHECK(p.drawn("anonymous: click to type a name"));
	CHECK(p.drawn("this lab's rules"));
	p.click("settings:name");
	p.frames(3);
	type(p, "Ada L");
	p.ui->key(lab::Ui::KeyBackspace);
	p.frames(2);
	p.ui->key(lab::Ui::KeyEnter);
	p.frames(3);
	CHECK(p.ui->player() == "Ada ");
	CHECK(p.ui->take_settings_changed());
	CHECK_FALSE(p.ui->take_settings_changed()); // (once)
	p.click("settings:threaded");
	p.frames(3);
	p.click("settings:governor");
	p.frames(3);
	p.click("settings:journals");
	p.frames(3);
	CHECK(p.drawn("always kept"));
	p.click("settings:journals");
	p.frames(3);
	CHECK(p.drawn("never kept"));
	p.click("settings:format:docx");
	p.frames(3);
	CHECK(p.ui->take_settings_changed());
	const std::string kept = p.ui->settings();
	CHECK_MESSAGE(lab::schema::check(kept, "chem-settings/1", why), why);
	const json k = json::parse(kept);
	CHECK(k.at("player") == "Ada ");
	CHECK(k.at("threaded") == false);
	CHECK(k.at("governor") == false);
	CHECK(k.at("journals") == "never");
	CHECK(k.at("export_formats_off") == json::array({ "docx" }));

	// "back to the list"; the panel again
	p.click("menu:settings");
	p.frames(3);
	CHECK_FALSE(p.drawn("Settings: yours, kept between runs"));

	// the next launch: the host gives them back as it kept them, with its own folder beside
	pupil::Pupil next;
	json hosted = k;
	hosted["folder"] = "/somewhere";
	REQUIRE_MESSAGE(next.ui->set_settings(hosted.dump(), why), why);
	CHECK(json::parse(next.ui->settings()) == k);
	CHECK_FALSE(next.ui->take_settings_changed()); // (given, not changed on the screen)

	// what is not one is refused, and changes nothing
	for (const std::string bad : { R"({"format":"chem-settings/1","journals":"sometimes"})", R"({"format":"chem-settings/2"})", R"({"format":"chem-settings/1","colour":"red"})", "[" }) {
		CHECK_FALSE(next.ui->set_settings(bad, why));
		CHECK(!why.empty());
	}
	CHECK(json::parse(next.ui->settings()) == k);
}

TEST_CASE("settings: the player's name is written in each journal's header; none, none written (Stage 238)") {
	std::string why;
	for (const char *name : { "Ada", "" }) {
		pupil::Pupil p;
		REQUIRE_MESSAGE(p.ui->set_settings(json{ { "format", "chem-settings/1" }, { "player", name } }.dump(), why), why);
		p.ui->record("test");
		p.frames(10);
		p.ui->mark_journal();
		const std::vector<json> lines = lines_of(p.ui->take_journal());
		REQUIRE(!lines.empty());
		CHECK_MESSAGE(lab::schema::check(lines[0].dump(), "chem-journal/1", why), why);
		CHECK(lines[0].value("player", "") == std::string(name));
		CHECK(lines[0].contains("player") == (*name != 0));
	}
}

TEST_CASE("settings: a rule set in the free lab is the lab's and its journal's: it replays to the same digest, a reset keeps it, and the journal without it replays elsewhere (Stage 238: D22)") {
	pupil::Pupil p;
	std::string why;
	// (a catalogue of a scene alone: the list is there, the bench a level of none of it, the free lab)
	REQUIRE_MESSAGE(p.ui->experiments(R"({"format":"chem-experiments/1","experiments":[{"id":"tubes","title":"Glass tubing","summary":"optics","scene":"tubes"}]})", why, data_file), why);
	REQUIRE(p.ui->level().standing == lab::LevelStanding::Free);
	CHECK_FALSE(p.ui->lab().view().limits.sensing);
	p.ui->record("test");
	p.frames(10);
	open_settings(p);
	CHECK(p.drawn("the free lab: set here, a reset keeps them"));
	CHECK_FALSE(p.drawn("edit a copy"));
	p.click("settings:rule:sensing");
	p.frames(3);
	CHECK(p.ui->lab().view().limits.sensing);
	p.click("settings:rule:readings");
	p.frames(3);
	CHECK(p.ui->lab().view().instruments);
	p.click("settings:rule:speed_most");
	p.frames(3);
	CHECK(p.ui->lab().view().limits.speed_most == doctest::Approx(1000.0));
	CHECK(p.drawn("1000x"));
	close_menu(p);
	p.frames(30);
	p.ui->mark_journal();
	const std::string journal = p.ui->take_journal();
	std::vector<json> lines = lines_of(journal);
	size_t rules = 0;
	for (const json &l : lines) {
		rules += l.value("r", "") == "cmd" && l.at("do").value("do", "") == "rules" ? 1 : 0;
	}
	CHECK(rules == 3);
	std::unique_ptr<lab::Replay> replay = lab::Replay::open(journal, why);
	REQUIRE_MESSAGE(replay != nullptr, why);
	CHECK_MESSAGE(replay->verify(), "record " << replay->differs_at() << ": " << replay->difference());
	CHECK(replay->lab()->view().limits.sensing);

	// D22's self-test: the journal with its `rules` commands taken out by hand replays to another digest
	std::vector<json> bare;
	for (const json &l : lines) {
		if (!(l.value("r", "") == "cmd" && l.at("do").value("do", "") == "rules")) {
			bare.push_back(l);
		}
	}
	std::unique_ptr<lab::Replay> without = lab::Replay::open(text_of(bare), why);
	REQUIRE_MESSAGE(without != nullptr, why);
	CHECK_FALSE(without->verify());
	CHECK_MESSAGE(!without->difference().empty(), "no difference found");

	// the screen's bench holds them: a reset keeps them, and the lab is still free
	p.click("reset");
	p.frames(5);
	CHECK(p.ui->lab().view().limits.sensing);
	CHECK(p.ui->lab().view().instruments);
	CHECK(p.ui->level().standing == lab::LevelStanding::Free);

	// a command that sets the supplies, or none, is refused
	std::unique_ptr<lab::Lab> plain = lab::Lab::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(plain != nullptr, why);
	CHECK_FALSE(plain->command(R"({"do":"rules","limits":{"supplies":{}}})", why));
	CHECK_FALSE(plain->command(R"({"do":"rules"})", why));
	CHECK(plain->command(R"({"do":"rules","limits":{"sensing":"instruments","debug":false}})", why));
	CHECK(plain->view().limits.sensing);
	CHECK_FALSE(plain->view().limits.debug);
}

TEST_CASE("settings: a knob set in the free lab is the lab's and its journal's, kept by a reset; in a published challenge it is held (Stage 269, §13.19)") {
	pupil::Pupil p;
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(R"({"format":"chem-experiments/1","experiments":[{"id":"tubes","title":"Glass tubing","summary":"optics","scene":"tubes"}]})", why, data_file), why);
	REQUIRE(p.ui->level().standing == lab::LevelStanding::Free);
	p.ui->record("test");
	p.frames(10);
	open_settings(p);
	CHECK(p.drawn("knobs of")); // (Stage 360: the knobs' scope, the bench's)
	CHECK(p.drawn("the bench"));
	CHECK(p.drawn("heat lost to the room"));
	p.click("settings:knob:loss.room");
	p.frames(3);
	CHECK(p.ui->lab().view().knobs == std::map<std::string, bool>{ { "loss.room", false } });
	CHECK(p.drawn("off: ideal"));
	CHECK(p.drawn("heat (1)"));
	// (Stage 270) a group at a time: the mechanics' tab, its knobs in the heat's place
	CHECK(located(*p.ui, "settings:knob:loss.room"));
	CHECK(!located(*p.ui, "settings:knob:safety.burst"));
	p.click("settings:knobs:mechanics");
	p.frames(3);
	CHECK(!located(*p.ui, "settings:knob:loss.room"));
	p.click("settings:knob:safety.burst");
	p.frames(3);
	CHECK(p.ui->lab().view().knobs.size() == 2);
	CHECK(p.drawn("mechanics (1)"));
	p.click("settings:knob:safety.burst");
	p.frames(3);
	CHECK(p.ui->lab().view().knobs.size() == 1);
	close_menu(p);
	p.frames(30);
	p.ui->mark_journal();
	const std::string journal = p.ui->take_journal();
	size_t knobs = 0;
	for (const json &l : lines_of(journal)) {
		knobs += l.value("r", "") == "cmd" && l.at("do").value("do", "") == "knob" ? 1 : 0;
	}
	CHECK(knobs == 3);
	std::unique_ptr<lab::Replay> replay = lab::Replay::open(journal, why);
	REQUIRE_MESSAGE(replay != nullptr, why);
	CHECK_MESSAGE(replay->verify(), "record " << replay->differs_at() << ": " << replay->difference());
	p.click("reset");
	p.frames(5);
	CHECK(p.ui->lab().view().knobs == std::map<std::string, bool>{ { "loss.room", false } });
	CHECK(p.ui->level().standing == lab::LevelStanding::Free);

	// a published challenge's: held
	pupil::Pupil q;
	REQUIRE_MESSAGE(q.ui->experiments(game_catalogue(), why, data_file), why);
	REQUIRE_MESSAGE(q.ui->choose("dilution", why), why);
	REQUIRE(q.ui->level().standing == lab::LevelStanding::Published);
	open_settings(q);
	CHECK(q.drawn("on (held)"));
	q.click("settings:knob:loss.room");
	q.frames(3);
	CHECK(q.ui->lab().view().knobs.empty());
	CHECK(q.ui->level().standing == lab::LevelStanding::Published);
}

TEST_CASE("settings: a published challenge's rules are held: shown, not set, and \"edit a copy\" opens the author mode on a copy (Stage 238: §13.12)") {
	pupil::Pupil p;
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(game_catalogue(), why, data_file), why);
	REQUIRE_MESSAGE(p.ui->choose("dilution", why), why);
	const lab::LevelView before = p.ui->level();
	REQUIRE(before.standing == lab::LevelStanding::Published);
	const bool debug = p.ui->lab().view().limits.debug;
	open_settings(p);
	CHECK(p.drawn("held while Diluting an acid is played as published"));
	CHECK(p.drawn("edit a copy"));
	p.click("settings:rule:debug");
	p.frames(3);
	CHECK(p.ui->lab().view().limits.debug == debug);
	CHECK(p.ui->level().standing == lab::LevelStanding::Published);
	CHECK(p.ui->level().sha256 == before.sha256);
	p.click("settings:edit_copy");
	p.frames(10);
	REQUIRE(p.ui->authoring());
	CHECK(p.drawn("authoring a copy of Diluting an acid"));
}

TEST_CASE("settings: an open bench's rules (a published level with no tutorial) and the player's own level's are set: each then an edited copy of it (Stage 238: §13.12)") {
	pupil::Pupil p;
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(game_catalogue(), why, data_file), why);
	REQUIRE_MESSAGE(p.ui->choose("free_lab", why), why);
	REQUIRE(p.ui->level().standing == lab::LevelStanding::Published);
	open_settings(p);
	CHECK(p.drawn("set here, a reset keeps them: then an edited copy of The lab, free"));
	CHECK_FALSE(p.drawn("edit a copy"));
	p.click("settings:rule:debug");
	p.frames(3);
	CHECK_FALSE(p.ui->lab().view().limits.debug);
	const lab::LevelView open = p.ui->level();
	CHECK(open.standing == lab::LevelStanding::Copy);
	CHECK(open.said() == "an edited copy of The lab, free");
	const json work = json::parse(p.ui->screen_work());
	CHECK(work.at("level").at("from").at("id") == "free_lab");
	CHECK(work.at("level").at("sha256") == open.sha256);
	p.click("settings:rule:card_values"); // (a second rule: still the same copy's)
	p.frames(3);
	CHECK(p.ui->level().standing == lab::LevelStanding::Copy);
	CHECK(json::parse(p.ui->screen_work()).at("level").at("from").at("id") == "free_lab");

	// the player's own level
	const std::string tutorial = pupil::read("data/tutorials/demo.json");
	json own = json::parse(pupil::read("data/benches/lab.json"));
	own["seed"] = 4242; // (the same files as the published demo's would be that challenge, by its identity)
	const std::string bench = own.dump();
	const std::string mine = R"({"format":"chem-experiments/1","experiments":[{"id":"my_lab","title":"My lab","summary":"mine","bench":"my_lab/bench.json","tutorial":"my_lab/tutorial.json"}]})";
	const auto read_mine = [&](const std::string &path) -> std::optional<std::string> {
		return path == "my_lab/bench.json" ? std::optional<std::string>(bench) : path == "my_lab/tutorial.json" ? std::optional<std::string>(tutorial) : std::nullopt;
	};
	REQUIRE_MESSAGE(p.ui->authored(mine, why, read_mine), why);
	REQUIRE_MESSAGE(p.ui->choose("my_lab", why), why);
	REQUIRE(p.ui->level().standing == lab::LevelStanding::Yours);
	open_settings(p);
	CHECK(p.drawn("set here, a reset keeps them: then an edited copy of My lab"));
	p.click("settings:rule:report_truth");
	p.frames(3);
	CHECK_FALSE(p.ui->lab().view().limits.report_truth);
	CHECK(p.ui->level().standing == lab::LevelStanding::Copy);
	CHECK(p.ui->level().said() == "an edited copy of My lab");
}

TEST_CASE("settings: the knobs a group at a time: each group's tab shows its knobs and no other's, every row inside the panel; a knob of each group is in one (Stage 270, §13.19)") {
	pupil::Pupil p;
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(R"({"format":"chem-experiments/1","experiments":[{"id":"tubes","title":"Glass tubing","summary":"optics","scene":"tubes"}]})", why, data_file), why);
	p.frames(10);
	open_settings(p);
	size_t seen = 0;
	// (Stage 405) seven tabs, each inside the panel (its right edge 460 + 1000), left to right, right of the scope's buttons
	float last = 0.0f, tx = 0.0f, ty = 0.0f;
	REQUIRE(reach::locate(*p.ui, "settings:scope:new", tx, ty));
	last = tx;
	for (size_t g = 0; g <= lab::knobs::KNOB_GROUPS; ++g) {
		REQUIRE(reach::locate(*p.ui, std::string("settings:knobs:") + (g < lab::knobs::KNOB_GROUPS ? lab::knobs::GROUP_IDS[g] : lab::knobs::PRESETS_TAB), tx, ty));
		CHECK(tx > last + 80.0f);
		CHECK(tx + 41.0f <= 1460.0f);
		last = tx;
	}
	for (const char *g : lab::knobs::GROUP_IDS) {
		p.click(std::string("settings:knobs:") + g);
		p.frames(2);
		for (const lab::knobs::Def &d : lab::knobs::catalogue()) {
			float x = 0.0f, y = 0.0f;
			const bool shown = p.ui->locate("settings:knob:" + d.id, x, y);
			CHECK_MESSAGE(shown == (lab::knobs::group_of(d) == g), d.id << " in " << g);
			if (shown) {
				++seen;
				CHECK_MESSAGE(y + 15.0f < 64.0f + 968.0f, d.id << " at " << y); // (the panel's bottom)
				CHECK(p.drawn(d.label));
			}
		}
	}
	CHECK(seen == lab::knobs::catalogue().size());
}

TEST_CASE("settings: the presets' tab: each preset a row inside the panel; one pressed sets its knobs off, pressed again on, each a command in the journal; held in a published challenge (Stage 271, §13.19)") {
	pupil::Pupil p;
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(R"({"format":"chem-experiments/1","experiments":[{"id":"tubes","title":"Glass tubing","summary":"optics","scene":"tubes"}]})", why, data_file), why);
	p.ui->record("test");
	p.frames(10);
	open_settings(p);
	CHECK(!located(*p.ui, "settings:preset:no_losses"));
	p.click(std::string("settings:knobs:") + lab::knobs::PRESETS_TAB);
	p.frames(2);
	for (const lab::knobs::Preset &pr : lab::knobs::presets()) {
		float x = 0.0f, y = 0.0f;
		REQUIRE_MESSAGE(reach::locate(*p.ui, "settings:preset:" + pr.id, x, y), pr.id);
		CHECK_MESSAGE(y + 15.0f < 64.0f + 968.0f, pr.id << " at " << y);
		CHECK(p.drawn(pr.label));
	}
	for (const lab::knobs::Def &d : lab::knobs::catalogue()) {
		CHECK(!located(*p.ui, "settings:knob:" + d.id));
	}
	p.click("settings:preset:no_losses");
	p.frames(3);
	CHECK(p.ui->lab().view().knobs.size() == lab::knobs::find_preset("no_losses")->off.size());
	CHECK(p.drawn("set: all off"));
	p.click("settings:knobs:heat");
	p.frames(2);
	CHECK(p.drawn("heat (6)")); // (Stage 302: H10 joins no_losses)
	p.click(std::string("settings:knobs:") + lab::knobs::PRESETS_TAB);
	p.frames(2);
	p.click("settings:preset:no_losses");
	p.frames(3);
	CHECK(p.ui->lab().view().knobs.empty());
	close_menu(p);
	p.frames(30);
	p.ui->mark_journal();
	const std::string journal = p.ui->take_journal();
	size_t presets = 0;
	for (const json &l : lines_of(journal)) {
		presets += l.value("r", "") == "cmd" && l.at("do").value("do", "") == "preset" ? 1 : 0;
	}
	CHECK(presets == 2);
	std::unique_ptr<lab::Replay> replay = lab::Replay::open(journal, why);
	REQUIRE_MESSAGE(replay != nullptr, why);
	CHECK_MESSAGE(replay->verify(), "record " << replay->differs_at() << ": " << replay->difference());
	// a published challenge's: held
	pupil::Pupil q;
	REQUIRE_MESSAGE(q.ui->experiments(game_catalogue(), why, data_file), why);
	REQUIRE_MESSAGE(q.ui->choose("dilution", why), why);
	open_settings(q);
	q.click(std::string("settings:knobs:") + lab::knobs::PRESETS_TAB);
	q.frames(2);
	q.click("settings:preset:closed");
	q.frames(3);
	CHECK(q.ui->lab().view().knobs.empty());
	CHECK(q.drawn("set (held)"));
}

TEST_CASE("settings: each reaction's law from the kinetics' tab at a person's pace: a search typed, a row pressed in turn instant, inert and its table's again; under K1 a crystallization instant by the knob; the journal replays it, a reset keeps it (Stage 386, §7)") {
	pupil::Pupil p;
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(R"({"format":"chem-experiments/1","experiments":[{"id":"tubes","title":"Glass tubing","summary":"optics","scene":"tubes"}]})", why, data_file), why);
	p.ui->record("test");
	p.frames(10);
	open_settings(p);
	p.click("settings:knobs:kinetics");
	p.frames(3);
	CHECK(p.drawn("each reaction's law"));
	CHECK(p.drawn("as its table"));
	p.click("settings:laws");
	p.frames(3);
	CHECK(p.drawn("search the reactions"));
	CHECK(located(*p.ui, "settings:laws:page"));
	p.click("settings:laws:search");
	p.frames(2);
	type(p, "potassium chloride cryst");
	p.ui->key(lab::Ui::KeyEnter);
	p.frames(3);
	const char *const KCL = "settings:law:potassium_chloride_crystallization";
	REQUIRE(located(*p.ui, KCL));
	CHECK_FALSE(located(*p.ui, "settings:law:water_vaporization"));
	const auto law = [&] {
		const std::map<std::string, std::string> &laws = p.ui->lab().view().laws;
		const auto at = laws.find("potassium_chloride_crystallization");
		return at == laws.end() ? std::string("table") : at->second;
	};
	CHECK(law() == "table");
	p.click(KCL);
	p.frames(3);
	CHECK(law() == "instant");
	CHECK(p.drawn("kinetics (1)"));
	p.click(KCL);
	p.frames(3);
	CHECK(law() == "inert");
	p.click(KCL);
	p.frames(3);
	CHECK(law() == "table"); // (rated: its table's again)
	// K1: the crystallization instant by the knob, "rated" its own over it
	p.click("settings:knobs:kinetics");
	p.frames(3);
	p.click("settings:knob:kinetics.instant");
	p.frames(3);
	p.click("settings:laws");
	p.frames(3);
	REQUIRE(located(*p.ui, KCL)); // (the search kept)
	p.click(KCL);
	p.frames(3);
	CHECK(law() == "inert");
	p.click(KCL);
	p.frames(3);
	CHECK(law() == "rated");
	close_menu(p);
	p.frames(30);
	p.ui->mark_journal();
	const std::string journal = p.ui->take_journal();
	size_t laws = 0;
	for (const json &l : lines_of(journal)) {
		laws += l.value("r", "") == "cmd" && l.at("do").value("do", "") == "law" ? 1 : 0;
	}
	CHECK(laws == 5);
	std::unique_ptr<lab::Replay> replay = lab::Replay::open(journal, why);
	REQUIRE_MESSAGE(replay != nullptr, why);
	CHECK_MESSAGE(replay->verify(), "record " << replay->differs_at() << ": " << replay->difference());
	p.click("reset");
	p.frames(5);
	CHECK(law() == "rated");
	CHECK(p.ui->lab().view().knobs.count("kinetics.instant") == 1);
}
