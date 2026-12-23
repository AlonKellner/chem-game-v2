// The inspector's unknowns (Stage 230, GAME_SPEC §13.11; §18 D14; the redesign's T-ED-4): a range and alternatives
// authored, what a seed rolls of them shown as the lab holds it, the bench's own values, and the bench as a player
// opens it (its rules applied, Stage 231).
#include "authoring.hpp"
#include "lab/knobs.hpp"
#include "lab/lab.hpp"
#include "lab/limits.hpp"
#include "lab/play.hpp"
#include "lab/unknowns.hpp"
#include "pupil.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

#include <cstdint>
#include <cstdio>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace {

using nlohmann::json;

json salt_bench(const json &grams, uint64_t seed) {
	return json{ { "format", "chem-bench/2" }, { "grid", { 56, 30 } }, { "room", { { "celsius", 20 }, { "air_mol", 1000 } } }, { "seed", seed },
		{ "items", json::array({ { { "id", "b" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 50 }, { "wall", "glass" }, { "wall_g", 30 }, { "at", { 20, 18 } },
				{ "contents", { { "sodium_chloride", { { "g", grams } } } } } } }) } };
}

double salt_g(const lab::Lab &l) {
	for (const lab::ItemView &v : l.view().items) {
		for (const lab::SubstanceView &s : v.contents) {
			if (v.id == "b" && s.species == "sodium_chloride") {
				return s.g;
			}
		}
	}
	return -1.0;
}

} // namespace

TEST_CASE("unknowns: a range is rolled within its low and high as the lab holds it, a value is itself; alternatives are picked among all; another seed is a fixed sequence (Stage 230)") {
	CHECK(lab::rolled(json(2.5), 7, "b:x") == 2.5);
	std::set<size_t> picked;
	uint64_t seed = 12;
	for (int i = 0; i < 40; ++i) {
		const double r = lab::rolled(json::array({ 1.0, 2.0 }), seed, "b:sodium_chloride");
		CHECK(r >= 1.0);
		CHECK(r <= 2.0);
		std::string why;
		auto l = lab::Lab::open(salt_bench(json::array({ 1.0, 2.0 }), seed).dump(), why);
		REQUIRE_MESSAGE(l != nullptr, why);
		CHECK(salt_g(*l) == doctest::Approx(r).epsilon(1e-9));
		picked.insert(lab::rolled_pick(4, seed, "unknown"));
		const uint64_t next = lab::next_seed(seed);
		CHECK(next != seed);
		CHECK(next > 0);
		CHECK(next < (uint64_t{ 1 } << 31));
		seed = next;
	}
	CHECK(picked.size() == 4);
	CHECK(lab::next_seed(12) == 1243610366); // (the sequence fixed: a play rolls the seeds a test reads)
	CHECK(lab::next_seed(1243610366) == 2141601290);
}

namespace {

using namespace authoring;

std::string six(double x) {
	char out[32];
	std::snprintf(out, sizeof out, "%.6g", x);
	return out;
}

// the author mode opened on a bench of the inspector's catalogue
void author(pupil::Pupil &p, const std::string &bench) {
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(inspector_catalogue(), why), why);
	p.click("menu:experiments");
	p.frames(10);
	p.click("menu:author:" + bench);
	p.frames(3);
	REQUIRE(p.ui->authoring());
}

} // namespace

TEST_CASE("unknowns: a range toggled on a row, its low and high typed and nudged, refused where low passes high, toggled back to its middle; what the seed rolls shown and held; another seed rolled (Stage 230)") {
	pupil::Pupil p;
	author(p, "vinegar");
	p.click("item:vinegar");
	p.frames(3);
	REQUIRE(on_screen(*p.ui, "inspect:amount:acetic_acid_aq:lo"));
	CHECK(on_screen(*p.ui, "inspect:amount:acetic_acid_aq:hi"));
	CHECK(on_screen(*p.ui, "inspect:nudge:acetic_acid_aq:hi:3"));
	CHECK(!on_screen(*p.ui, "inspect:amount:acetic_acid_aq"));
	CHECK(on_screen(*p.ui, "inspect:amount:water"));
	CHECK(p.drawn("rolled: " + six(lab::rolled(json::array({ 0.17, 0.25 }), 15, "vinegar:acetic_acid_aq")) + " mol")); // (held: D14)

	entered(p, "inspect:amount:acetic_acid_aq:lo", "0.2");
	CHECK(spec_of(*p.ui, "vinegar").at("contents").at("acetic_acid_aq").at("mol") == json::array({ 0.2, 0.25 }));
	screen_is_file(*p.ui, "low typed");
	p.click("inspect:nudge:acetic_acid_aq:hi:3");
	p.frames(3);
	CHECK(spec_of(*p.ui, "vinegar").at("contents").at("acetic_acid_aq").at("mol") == json::array({ 0.2, 0.26 }));
	CHECK(p.drawn("rolled: " + six(lab::rolled(json::array({ 0.2, 0.26 }), 15, "vinegar:acetic_acid_aq")) + " mol"));
	screen_is_file(*p.ui, "high nudged");
	// a low above its high: refused, said, the file as it was
	entered(p, "inspect:amount:acetic_acid_aq:lo", "0.3");
	CHECK(p.ui->message().find("its low is above its high") != std::string::npos);
	CHECK(spec_of(*p.ui, "vinegar").at("contents").at("acetic_acid_aq").at("mol") == json::array({ 0.2, 0.26 }));
	screen_is_file(*p.ui, "refused");
	// toggled back: its middle; toggled on: the value and half again
	p.click("inspect:range:acetic_acid_aq");
	p.frames(3);
	CHECK(spec_of(*p.ui, "vinegar").at("contents").at("acetic_acid_aq").at("mol") == json(0.23));
	CHECK(on_screen(*p.ui, "inspect:amount:acetic_acid_aq"));
	p.click("inspect:range:water");
	p.frames(3);
	CHECK(spec_of(*p.ui, "vinegar").at("contents").at("water").at("g") == json::array({ 237.5, 356.25 }));
	screen_is_file(*p.ui, "a range toggled");

	// another seed: the file's, the next of its sequence; what it rolls shown and held
	p.click("inspect:roll");
	p.frames(3);
	const uint64_t next = lab::next_seed(15);
	CHECK(json::parse(p.ui->authored_bench()).at("seed") == next);
	CHECK(p.ui->lab().view().seed == next);
	CHECK(p.drawn("rolled: " + six(lab::rolled(json::array({ 237.5, 356.25 }), next, "vinegar:water")) + " g"));
	screen_is_file(*p.ui, "rolled");
	CHECK(p.ui->lab().view().ticks == 0);
	// Escape: the item let go of, the bench's own values in its place
	p.ui->key(lab::Ui::KeyEscape);
	p.frames(2);
	CHECK(on_screen(*p.ui, "inspect:bench:seed"));
	CHECK(!on_screen(*p.ui, "inspect:label"));
}

TEST_CASE("unknowns: an item's alternatives as tabs: the seed's marked, one chosen and its rows edited, one copied, all but one taken out (then its contents), and contents made alternatives again (Stage 230)") {
	pupil::Pupil p;
	author(p, "qualitative");
	p.click("item:unknown");
	p.frames(3);
	REQUIRE(on_screen(*p.ui, "inspect:alt:0"));
	CHECK(on_screen(*p.ui, "inspect:alt:11"));
	CHECK(on_screen(*p.ui, "inspect:alt:remove:11"));
	CHECK(on_screen(*p.ui, "inspect:alt:add"));
	CHECK(!on_screen(*p.ui, "inspect:alternatives"));
	const size_t pick = lab::rolled_pick(12, 12, "unknown");
	CHECK(p.drawn(std::string("this seed holds ") + static_cast<char>('A' + pick)));
	CHECK(on_screen(*p.ui, "inspect:amount:sodium_chloride_aq")); // (A's rows)
	p.click("inspect:alt:3");
	p.frames(3);
	REQUIRE(on_screen(*p.ui, "inspect:amount:copper_sulfate_aq"));
	CHECK(!on_screen(*p.ui, "inspect:amount:sodium_chloride_aq"));
	p.click("inspect:nudge:copper_sulfate_aq:1");
	p.frames(3);
	CHECK(spec_of(*p.ui, "unknown").at("one_of").at(3).at("copper_sulfate_aq").at("mol") == json(0.0031));
	CHECK(spec_of(*p.ui, "unknown").at("one_of").at(0).at("sodium_chloride_aq").at("mol") == json(0.003));
	screen_is_file(*p.ui, "D nudged");
	// D copied: the thirteenth, shown
	p.click("inspect:alt:add");
	p.frames(3);
	REQUIRE(spec_of(*p.ui, "unknown").at("one_of").size() == 13);
	const json alts = spec_of(*p.ui, "unknown").at("one_of"); // (spec_of's a reference into one file)
	CHECK(alts.at(12) == alts.at(3));
	CHECK(p.drawn("the rows edit M"));
	screen_is_file(*p.ui, "copied");
	// all but the last taken out: its contents
	for (int i = 0; i < 12; ++i) {
		p.click("inspect:alt:remove:0");
		p.frames(3);
	}
	CHECK(!spec_of(*p.ui, "unknown").contains("one_of"));
	CHECK(spec_of(*p.ui, "unknown").at("contents").at("copper_sulfate_aq").at("mol") == json(0.0031));
	CHECK(on_screen(*p.ui, "inspect:alternatives"));
	CHECK(on_screen(*p.ui, "inspect:amount:copper_sulfate_aq"));
	screen_is_file(*p.ui, "one left");
	// alternatives again: the contents A, a copy B
	p.click("inspect:alternatives");
	p.frames(3);
	p.click("inspect:alt:add");
	p.frames(3);
	CHECK(!spec_of(*p.ui, "unknown").contains("contents"));
	CHECK(spec_of(*p.ui, "unknown").at("one_of").size() == 2);
	screen_is_file(*p.ui, "alternatives again");
	CHECK(p.ui->lab().view().ticks == 0);
}

TEST_CASE("unknowns: with nothing chosen the bench's own values: its seed typed and rolled, its readings and rules toggled, a speed typed; defaults left out of the file (Stage 230)") {
	pupil::Pupil p;
	author(p, "vinegar");
	p.ui->key(lab::Ui::KeyEscape);
	p.frames(2);
	REQUIRE(on_screen(*p.ui, "inspect:bench:seed"));
	CHECK(!on_screen(*p.ui, "inspect:label"));
	CHECK(p.drawn("the bench"));
	entered(p, "inspect:bench:seed", "42");
	CHECK(json::parse(p.ui->authored_bench()).at("seed") == 42);
	CHECK(p.ui->lab().view().seed == 42);
	p.click("inspect:bench:roll");
	p.frames(3);
	CHECK(json::parse(p.ui->authored_bench()).at("seed") == lab::next_seed(42));
	entered(p, "inspect:bench:seed", "x"); // (a letter is not taken: nothing typed, refused)
	CHECK(p.ui->message().find("a seed is a whole number") != std::string::npos);
	CHECK(json::parse(p.ui->authored_bench()).at("seed") == lab::next_seed(42));
	// readings: by instruments, then the truth (the default: left out)
	p.click("inspect:bench:readings");
	p.frames(3);
	CHECK(!json::parse(p.ui->authored_bench()).contains("readings"));
	p.click("inspect:bench:readings");
	p.frames(3);
	CHECK(json::parse(p.ui->authored_bench()).at("readings") == "instruments");
	// a limit's choices in turn, back to its default: no limits at all
	p.click("inspect:bench:limit:report_truth");
	p.frames(3);
	CHECK(json::parse(p.ui->authored_bench()).at("limits") == json{ { "report_truth", "never" } });
	p.click("inspect:bench:limit:report_truth");
	p.frames(3);
	CHECK(!json::parse(p.ui->authored_bench()).contains("limits"));
	p.click("inspect:bench:limit:debug");
	p.frames(3);
	CHECK(json::parse(p.ui->authored_bench()).at("limits") == json{ { "debug", false } });
	entered(p, "inspect:bench:limit:speed_most", "100");
	CHECK(json::parse(p.ui->authored_bench()).at("limits") == json{ { "debug", false }, { "speed_most", 100 } });
	screen_is_file(*p.ui, "the bench's values");
}

TEST_CASE("knobs: the inspector's knobs: the bench's set off and on, an item's own over the bench's, the other way, each left out of the file at its default (Stage 269)") {
	pupil::Pupil p;
	author(p, "vinegar");
	p.ui->key(lab::Ui::KeyEscape);
	p.frames(2);
	REQUIRE(on_screen(*p.ui, "inspect:bench:knob:loss.room"));
	CHECK(p.drawn("heat lost to the room"));
	p.click("inspect:bench:knob:loss.room");
	p.frames(3);
	CHECK(json::parse(p.ui->authored_bench()).at("knobs") == json{ { "loss.room", false } });
	CHECK(p.ui->lab().view().knobs.count("loss.room") == 1);
	// an item's: shown in its contents' place, as the bench's until set, then its own the other way
	p.click("item:flask");
	p.frames(3);
	REQUIRE(on_screen(*p.ui, "inspect:knobs"));
	CHECK(!on_screen(*p.ui, "inspect:knob:loss.room"));
	p.click("inspect:knobs");
	p.frames(3);
	REQUIRE(on_screen(*p.ui, "inspect:knob:loss.room"));
	CHECK(p.drawn("as the bench: off"));
	p.click("inspect:knob:loss.room");
	p.frames(3);
	const auto flask = [&] {
		const json file = json::parse(p.ui->authored_bench()); // (kept: a range over a temporary's member dangles)
		for (const json &i : file.at("items")) {
			if (i.value("id", "") == "flask") {
				return i;
			}
		}
		return json();
	};
	CHECK(flask().at("knobs") == json{ { "loss.room", true } });
	CHECK(p.drawn("on (its own)"));
	CHECK(!on_screen(*p.ui, "inspect:knob:safety.burst")); // (Stage 270: a group at a time)
	p.click("inspect:knobs:mechanics");
	p.frames(3);
	CHECK(!on_screen(*p.ui, "inspect:knob:loss.room"));
	p.click("inspect:knob:safety.burst");
	p.frames(3);
	CHECK(flask().at("knobs") == json{ { "loss.room", true }, { "safety.burst", false } });
	p.click("inspect:knob:safety.burst");
	p.click("inspect:knobs:heat");
	p.frames(2);
	p.click("inspect:knob:loss.room");
	p.frames(3);
	CHECK(!flask().contains("knobs"));
	// the bench's on again: none left in the file
	p.ui->key(lab::Ui::KeyEscape);
	p.frames(2);
	p.click("inspect:bench:knob:loss.room");
	p.frames(3);
	CHECK(!json::parse(p.ui->authored_bench()).contains("knobs"));
	CHECK(p.ui->lab().view().knobs.empty());
	screen_is_file(*p.ui, "the knobs");
}

TEST_CASE("unknowns: as played, the file opened as a player would open it (its rules applied), nothing done in it the file's, and back (Stage 230; as played since Stage 231)") {
	pupil::Pupil p;
	author(p, "vinegar");
	p.ui->key(lab::Ui::KeyEscape);
	p.frames(2);
	p.click("inspect:bench:limit:debug"); // (a rule: the debug panel hidden)
	p.frames(3);
	const std::string file = p.ui->authored_bench();
	std::string why;
	const auto theirs = lab::Lab::open(file, why); // (the level as played: its rules, no palette)
	REQUIRE_MESSAGE(theirs != nullptr, why);
	CHECK(on_screen(*p.ui, "debug"));
	p.click("author:student");
	p.frames(3);
	CHECK(p.drawn("as played: on"));
	CHECK(!on_screen(*p.ui, "debug"));
	CHECK(p.ui->lab().view().seed == theirs->view().seed);
	CHECK(p.ui->lab().digest() == theirs->digest());
	CHECK(!on_screen(*p.ui, "inspect:bench:seed"));
	p.click("item:vinegar");
	p.frames(3);
	CHECK(!on_screen(*p.ui, "inspect:label"));
	CHECK(p.ui->authored_bench() == file);
	p.click("author:student");
	p.frames(3);
	CHECK(p.ui->authored_bench() == file);
	CHECK(p.ui->lab().view().seed == 15);
	screen_is_file(*p.ui, "back");
	CHECK(on_screen(*p.ui, "inspect:label")); // (the vinegar still chosen)
}

TEST_CASE("unknowns: played at a person's pace (data/plays/unknowns.json): a range typed and nudged, another made, a seed rolled, alternatives made and one copied and set back, a rule set, the bench as played and back (Stage 230; Stage 231)") {
	pupil::Pupil p;
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(inspector_catalogue(), why), why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(pupil::read("data/plays/unknowns.json"), play, why), why);
	std::map<std::string, json> at; // the file at each mark's last frame
	std::map<std::string, uint64_t> seed; // and the screen's lab's seed
	for (int i = 0; i < 6000 && play.next(*p.ui); ++i) {
		p.ui->frame(1.0 / 60.0);
		if (!play.mark().empty() && p.ui->authoring()) {
			at[play.mark()] = json::parse(p.ui->authored_bench());
			seed[play.mark()] = p.ui->lab().view().seed;
			CHECK_MESSAGE(p.ui->lab().view().ticks == 0, play.mark() << ": time passed while authoring");
		}
	}
	CHECK(play.over());
	CHECK_MESSAGE(play.missed().empty(), "not on the screen when its step came: " << play.missed());
	CHECK_MESSAGE(play.refused().empty(), play.refused());
	REQUIRE(at.count("back") == 1);
	const auto vinegar = [&](const std::string &mark) -> const json & {
		for (const json &j : at[mark].at("items")) {
			if (j.value("id", "") == "vinegar") {
				return j;
			}
		}
		FAIL("no vinegar at " << mark);
		return at[mark];
	};
	CHECK(vinegar("chosen").at("contents").at("acetic_acid_aq").at("mol") == json::array({ 0.17, 0.25 }));
	CHECK(vinegar("lo").at("contents").at("acetic_acid_aq").at("mol") == json::array({ 0.2, 0.25 }));
	CHECK(vinegar("hi").at("contents").at("acetic_acid_aq").at("mol") == json::array({ 0.2, 0.26 }));
	CHECK(vinegar("water").at("contents").at("water").at("g") == json::array({ 237.5, 356.25 }));
	CHECK(at["rolled"].at("seed") == lab::next_seed(15));
	CHECK(seed["rolled"] == lab::next_seed(15));
	CHECK(vinegar("alternatives").at("one_of").size() == 1);
	CHECK(!vinegar("alternatives").contains("contents"));
	REQUIRE(vinegar("copied").at("one_of").size() == 2);
	CHECK(vinegar("middle").at("one_of").at(1).at("acetic_acid_aq").at("mol") == json(0.23));
	CHECK(vinegar("middle").at("one_of").at(0).at("acetic_acid_aq").at("mol") == json::array({ 0.2, 0.26 }));
	CHECK(at["a"] == at["middle"]);
	CHECK(at["bench"] == at["middle"]);
	CHECK(at["ruled"].at("limits") == json{ { "debug", false } });
	CHECK(at["as_played"] == at["ruled"]);
	const auto theirs = lab::Lab::open(at["ruled"].dump(), why);
	REQUIRE_MESSAGE(theirs != nullptr, why);
	CHECK(seed["as_played"] == theirs->view().seed);
	CHECK(at["back"] == at["ruled"]);
	CHECK(seed["back"] == lab::next_seed(15));
	screen_is_file(*p.ui, "played");
}

TEST_CASE("knobs: the inspector's knobs a group at a time, the bench's and an item's: each group's tab shows its knobs and no other's, every row on the screen (Stage 270)") {
	pupil::Pupil p;
	author(p, "vinegar");
	p.ui->key(lab::Ui::KeyEscape);
	p.frames(2);
	// (Stage 362) an item's shows no model knob: the model's are the bench's alone
	const auto groups = [&](const std::string &tab, const std::string &row, bool item) {
		size_t seen = 0, models = 0;
		for (const char *g : lab::knobs::GROUP_IDS) {
			p.click(tab + g);
			p.frames(2);
			for (const lab::knobs::Def &d : lab::knobs::catalogue()) {
				float x = 0.0f, y = 0.0f;
				const bool shown = p.ui->locate(row + d.id, x, y);
				CHECK_MESSAGE(shown == (lab::knobs::group_of(d) == g && !(item && lab::knobs::is_model(d))), row << d.id << " in " << g);
				models += lab::knobs::is_model(d) && g == lab::knobs::group_of(d) ? 1 : 0;
				seen += shown ? 1 : 0;
				CHECK_MESSAGE((!shown || y + 16.0f < 1080.0f), row << d.id << " at " << y);
			}
		}
		CHECK(seen == lab::knobs::catalogue().size() - (item ? models : 0));
	};
	groups("inspect:bench:knobs:", "inspect:bench:knob:", false);
	p.click("item:flask");
	p.frames(3);
	p.click("inspect:knobs");
	p.frames(3);
	groups("inspect:knobs:", "inspect:knob:", true);
}

TEST_CASE("knobs: the inspector's presets, the bench's and an item's: a row each under their tab; one pressed sets its knobs off in the file, pressed again leaves them out (Stage 271)") {
	pupil::Pupil p;
	author(p, "vinegar");
	p.ui->key(lab::Ui::KeyEscape);
	p.frames(2);
	CHECK(!on_screen(*p.ui, "inspect:bench:preset:closed"));
	p.click(std::string("inspect:bench:knobs:") + lab::knobs::PRESETS_TAB);
	p.frames(2);
	for (const lab::knobs::Preset &pr : lab::knobs::presets()) {
		float x = 0.0f, y = 0.0f;
		REQUIRE_MESSAGE(reach::locate(*p.ui, "inspect:bench:preset:" + pr.id, x, y), pr.id);
		CHECK_MESSAGE(y + 16.0f < 1080.0f, pr.id << " at " << y);
	}
	p.click("inspect:bench:preset:closed");
	p.frames(3);
	CHECK(json::parse(p.ui->authored_bench()).at("knobs") == json{ { "exchange.buoyancy", false }, { "exchange.diffusion", false } });
	CHECK(p.drawn("set: all off"));
	p.click("inspect:bench:preset:closed");
	p.frames(3);
	CHECK(!json::parse(p.ui->authored_bench()).contains("knobs"));
	// an item's own
	p.click("item:flask");
	p.frames(3);
	p.click("inspect:knobs");
	p.frames(3);
	REQUIRE(on_screen(*p.ui, "inspect:preset:isothermal"));
	p.click("inspect:preset:isothermal");
	p.frames(3);
	const auto flask = [&] {
		const json file = json::parse(p.ui->authored_bench());
		for (const json &i : file.at("items")) {
			if (i.value("id", "") == "flask") {
				return i;
			}
		}
		return json();
	};
	CHECK(flask().at("knobs") == json{ { "reaction.heat", false } });
	p.click("inspect:preset:isothermal");
	p.frames(3);
	CHECK(!flask().contains("knobs"));
	screen_is_file(*p.ui, "the presets");
}
