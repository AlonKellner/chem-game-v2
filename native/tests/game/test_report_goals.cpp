// The report, the results and the goals authored (Stage 240, GAME_SPEC §13.11; §18 D21; the redesign's T-ED-4): the
// quantity picker's reach (every quantity the game's tutorials name, on their benches) and its reading (every
// quantity it offers evaluates); the report's and the results' panels and the goals written by the outbox's editor.
#include "authoring.hpp"
#include "lab/lab.hpp"
#include "lab/notebook.hpp"
#include "lab/play.hpp"
#include "lab/quantity_pick.hpp"
#include "lab/tables.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <chrono>
#include <map>
#include <regex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

namespace {

using nlohmann::json;

// whether the picker's steps offer the name on the bench: its item, a kind of it with the quantity (a species found
// by its own id, as a person would type it, where the item does not hold it), and a material's measure
bool offered(const lab::LabView &view, const chem::SpeciesTable &table, const std::string &item, const std::string &what, const std::string &measure) {
	const std::vector<std::string> items = lab::pick_items(view);
	if (std::find(items.begin(), items.end(), item) == items.end()) {
		return false;
	}
	std::string typed = what;
	std::replace(typed.begin(), typed.end(), '_', ' ');
	for (const std::string &kind : lab::pick_kinds(view, item)) {
		const std::vector<std::string> whats = lab::pick_whats(view, item, kind, table, typed);
		if (std::find(whats.begin(), whats.end(), what) == whats.end()) {
			continue;
		}
		const std::vector<std::string> measures = lab::pick_measures(view, item, kind, what, table);
		// a material named without its measure is its grams (notebook.hpp)
		if (measure.empty() ? measures.empty() || kind == "material" : std::find(measures.begin(), measures.end(), measure) != measures.end()) {
			return true;
		}
	}
	return false;
}

} // namespace

TEST_CASE("report and goals: every quantity the game's tutorials name in a truth or a results line is one the picker offers on its bench (D21's reach) (Stage 240)") {
	const json catalogue = json::parse(pupil::read("data/experiments.json"));
	const chem::SpeciesTable &table = *lab::builtin_tables().species;
	// (Stage 302: "ideal.flask.celsius", a pair's ideal lab's, its item "ideal.flask")
	const std::regex name(R"(\b([a-z_][a-z0-9_]*)\.([a-z_][a-z0-9_]*)(?:\.([a-z_][a-z0-9_]*))?(?:\.([a-z_][a-z0-9_]*))?\b)");
	std::ostringstream missed;
	int names = 0, misses = 0;
	for (const json &e : catalogue.at("experiments")) {
		if (!e.contains("tutorial") || !e.at("tutorial").is_string() || !e.contains("bench") || !e.at("bench").is_string()) {
			continue;
		}
		const json tutorial = json::parse(pupil::read("data/" + e.at("tutorial").get<std::string>()));
		std::string why;
		const auto lab = lab::Lab::open(pupil::read("data/" + e.at("bench").get<std::string>()), why);
		REQUIRE_MESSAGE(lab != nullptr, e.at("id") << ": " << why);
		// (Stage 581) the bench a second in, as a person first meets it: two liquids parted, a boundary between them
		REQUIRE_MESSAGE(lab->command(R"({"do": "wait", "seconds": 1})", why), e.at("id") << ": " << why);
		const lab::LabView view = lab->view();
		const auto check = [&](const std::string &item, const std::string &what, const std::string &measure, const std::string &where) {
			++names;
			if (!offered(view, table, item, what, measure) && ++misses <= 40) {
				missed << e.at("id").get<std::string>() << " " << where << ": " << lab::pick_name(item, what, measure) << "\n";
			}
		};
		std::vector<std::string> truths;
		for (const json &r : tutorial.value("report", json::array())) {
			if (r.contains("truth")) {
				truths.push_back(r.at("truth").get<std::string>());
			}
			for (const json &c : r.value("choices", json::array())) {
				truths.push_back(c.at("truth").get<std::string>());
			}
		}
		for (const std::string &t : truths) {
			for (std::sregex_iterator m(t.begin(), t.end(), name), end; m != end; ++m) {
				if ((*m)[1] == "ideal") {
					check("ideal." + (*m)[2].str(), (*m)[3], (*m)[4], "truth \"" + t + "\"");
				} else {
					check((*m)[1], (*m)[2], (*m)[3], "truth \"" + t + "\"");
				}
			}
		}
		for (const json &r : tutorial.value("results", json::array())) {
			if (r.contains("quantity")) {
				const json &q = r.at("quantity");
				check(q.at("item"), q.at("what"), q.value("measure", ""), "results \"" + r.value("label", "") + "\"");
			} else if (r.contains("item") && r.contains("species")) {
				check(r.at("item"), r.at("species"), "g", "results \"" + r.value("label", "") + "\"");
			}
		}
	}
	MESSAGE(names << " quantities named");
	CHECK_MESSAGE(misses == 0, misses << " not offered by the picker:\n" << missed.str());
}

TEST_CASE("report and goals: every quantity the picker offers on every bench of the game evaluates there (D21's reading) (Stage 240)") {
	const chem::SpeciesTable &table = *lab::builtin_tables().species;
	const json catalogue = json::parse(pupil::read("data/experiments.json"));
	std::ostringstream failed;
	int names = 0, fails = 0;
	std::vector<std::string> seen;
	for (const json &e : catalogue.at("experiments")) {
		if (!e.contains("bench") || !e.at("bench").is_string() || std::find(seen.begin(), seen.end(), e.at("bench").get<std::string>()) != seen.end()) {
			continue;
		}
		seen.push_back(e.at("bench").get<std::string>());
		std::string why;
		const auto lab = lab::Lab::open(pupil::read("data/" + seen.back()), why);
		REQUIRE_MESSAGE(lab != nullptr, seen.back() << ": " << why);
		// every supply taken out once, into Storage: its first copy has the supply's id, the name a tutorial reads
		for (const lab::ItemView &supply : lab->view().supplies) {
			CHECK_MESSAGE(lab->command(json{ { "do", "take" }, { "supply", supply.id } }.dump(), why), seen.back() << ": " << supply.id << ": " << why);
		}
		const lab::LabView view = lab->view();
		for (const std::string &item : lab::pick_items(view)) {
			for (const std::string &kind : lab::pick_kinds(view, item)) {
				for (const std::string &what : lab::pick_whats(view, item, kind, table, "")) {
					std::vector<std::string> measures = lab::pick_measures(view, item, kind, what, table);
					if (measures.empty()) {
						measures.emplace_back();
					}
					for (const std::string &m : measures) {
						++names;
						double value = 0.0;
						std::string no;
						// a value, or none yet (a vessel's pH before it holds a liquid): a name the bench knows
						if (!lab::evaluate(lab::pick_name(item, what, m), view, value, no) && no.find("has none now") == std::string::npos && ++fails <= 40) {
							failed << seen.back() << ": " << lab::pick_name(item, what, m) << ": " << no << "\n";
						}
					}
				}
			}
		}
	}
	MESSAGE(names << " quantities offered on " << seen.size() << " benches");
	CHECK_MESSAGE(fails == 0, fails << " do not evaluate:\n" << failed.str());
}

namespace {

json tutorial_of(pupil::Pupil &p) {
	const std::string t = p.ui->authored_tutorial();
	return t.empty() ? json() : json::parse(t);
}

void clicked(pupil::Pupil &p, const std::string &what) {
	REQUIRE_MESSAGE(authoring::on_screen(*p.ui, what), what << " is not on the screen");
	p.click(what);
	p.frames(2);
}

void typed_in(pupil::Pupil &p, const std::string &field, const std::string &text) {
	clicked(p, field);
	authoring::typed(p, text);
	p.ui->key(lab::Ui::KeyEnter);
	p.frames(2);
}

// the demo's bench authored, a tutorial of two steps recorded on it and played back (Stage 237's): the burner under
// the flask; the burner lit
void recorded(pupil::Pupil &p) {
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(authoring::inspector_catalogue(), why), why);
	REQUIRE_MESSAGE(p.ui->author("demo", why), why);
	p.frames(2);
	p.click("author:record");
	p.frames(3);
	p.drag("item:burner", "item:flask");
	p.frames(3);
	p.click("recorder:end");
	p.frames(2);
	p.click("recorder:next");
	p.frames(2);
	p.click("item:burner");
	p.frames(2);
	p.click("valve:burner@1");
	p.frames(2);
	p.click("recorder:stop");
	for (int i = 0; i < 1200 && p.ui->message().find("plays to its end") == std::string::npos && p.ui->message().find("not kept") == std::string::npos; ++i) {
		p.frames(1);
		std::this_thread::sleep_for(std::chrono::milliseconds(50));
	}
	REQUIRE_MESSAGE(p.ui->message().find("plays to its end") != std::string::npos, p.ui->message());
}

// frames, the test's thread given time between them, until its verdict (at most three minutes)
std::string tested(pupil::Pupil &p) {
	for (int i = 0; i < 3600; ++i) {
		p.frames(1);
		const std::string said = p.ui->message();
		if (said.rfind("test:", 0) == 0) {
			return said;
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(50));
	}
	return "(no verdict in three minutes)";
}

} // namespace

TEST_CASE("report and goals: a number question made in the readout, its truth picked and typed around, its tolerance relative; a choice question of two, picked and typed; a results line picked with three figures, another a crystal's count found by the search; the values at the last test's end; all kept with the bench (Stage 240)") {
	pupil::Pupil p;
	recorded(p);
	clicked(p, "author:tutorial");
	clicked(p, "tutor:tab:report");
	CHECK(p.drawn("no questions"));

	// a number: its label and unit typed, its truth picked (flask > vessel > celsius) and typed onto, its tolerance
	clicked(p, "tutor:q_new:number");
	REQUIRE(tutorial_of(p).at("report").size() == 1);
	typed_in(p, "tutor:q_label", "How much warmer the flask is");
	typed_in(p, "tutor:q_unit", "C");
	CHECK(p.drawn("test to see its value"));
	clicked(p, "tutor:q_pick");
	clicked(p, "tutor:pick:item:flask");
	CHECK(authoring::on_screen(*p.ui, "tutor:pick:kind:material"));
	clicked(p, "tutor:pick:kind:vessel");
	clicked(p, "tutor:pick:what:celsius");
	CHECK_FALSE(authoring::on_screen(*p.ui, "tutor:pick:close")); // (the picker closed: its name is in)
	CHECK(tutorial_of(p).at("report").at(0).at("truth") == "flask.celsius");
	typed_in(p, "tutor:q_truth", " - 20");
	CHECK(tutorial_of(p).at("report").at(0).at("truth") == "flask.celsius - 20");
	typed_in(p, "tutor:q_tolerance", "0.5");
	CHECK(tutorial_of(p).at("report").at(0).at("tolerance") == 0.5);
	clicked(p, "tutor:q_relative");
	CHECK(tutorial_of(p).at("report").at(0).at("relative") == true);
	typed_in(p, "tutor:q_tolerance", "none");
	CHECK(tutorial_of(p).at("report").at(0).at("tolerance") == 0.5); // (refused: as it was)
	CHECK(p.ui->message().find("a tolerance is a number above 0") != std::string::npos);
	typed_in(p, "tutor:q_truth", " * (");
	CHECK(tutorial_of(p).at("report").at(0).at("truth") == "flask.celsius - 20"); // (refused by the tutorial's own check)

	// a choice: "yes" picked, "no" typed over
	clicked(p, "tutor:q_new:choice");
	REQUIRE(tutorial_of(p).at("report").size() == 2);
	typed_in(p, "tutor:q_label", "Did the flask warm?");
	clicked(p, "tutor:c_pick:0");
	clicked(p, "tutor:pick:item:flask");
	clicked(p, "tutor:pick:kind:vessel");
	clicked(p, "tutor:pick:what:celsius");
	typed_in(p, "tutor:c_truth:0", " - 20.5");
	CHECK(tutorial_of(p).at("report").at(1).at("choices").at(0).at("truth") == "flask.celsius - 20.5");
	clicked(p, "tutor:c_truth:1");
	p.ui->key(lab::Ui::KeyBackspace);
	authoring::typed(p, "20.5 - flask.celsius");
	p.ui->key(lab::Ui::KeyEnter);
	p.frames(2);
	CHECK(tutorial_of(p).at("report").at(1).at("choices").at(1).at("truth") == "20.5 - flask.celsius");
	clicked(p, "tutor:c_new");
	CHECK(tutorial_of(p).at("report").at(1).at("choices").size() == 3);
	clicked(p, "tutor:c_out:2");
	clicked(p, "tutor:c_out:1");
	CHECK(tutorial_of(p).at("report").at(1).at("choices").size() == 2); // (one choice alone: refused)
	clicked(p, "tutor:q_up:1");
	CHECK(tutorial_of(p).at("report").at(0).at("label") == "Did the flask warm?");
	clicked(p, "tutor:q_down:0");

	// the results: a line picked, its figures; another a species the bench does not hold, found by the search
	clicked(p, "tutor:tab:results");
	clicked(p, "tutor:l_new");
	clicked(p, "tutor:pick:item:flask");
	clicked(p, "tutor:pick:kind:vessel");
	clicked(p, "tutor:pick:what:celsius");
	REQUIRE(tutorial_of(p).at("results").size() == 1);
	typed_in(p, "tutor:l_label", "the flask's temperature");
	clicked(p, "tutor:l_show:start");
	clicked(p, "tutor:l_show:most");
	json line = tutorial_of(p).at("results").at(0);
	CHECK(line.at("label") == "the flask's temperature");
	CHECK(line.at("quantity") == json{ { "item", "flask" }, { "what", "celsius" } });
	CHECK(line.at("show") == json::array({ "now", "start", "most" }));
	clicked(p, "tutor:l_new");
	clicked(p, "tutor:pick:item:flask");
	clicked(p, "tutor:pick:kind:material");
	clicked(p, "tutor:pick_search");
	authoring::typed(p, "copper sulfate penta");
	p.frames(2);
	clicked(p, "tutor:pick:what:copper_sulfate_pentahydrate");
	clicked(p, "tutor:pick:measure:count");
	REQUIRE(tutorial_of(p).at("results").size() == 2);
	CHECK(tutorial_of(p).at("results").at(1).at("quantity") == json{ { "item", "flask" }, { "what", "copper_sulfate_pentahydrate" }, { "measure", "count" } });
	clicked(p, "tutor:l_out:1");
	CHECK(tutorial_of(p).at("results").size() == 1);

	// tested: the values where its strict run ended
	clicked(p, "author:test");
	const std::string said = tested(p);
	CHECK_MESSAGE(said == "test: passed", said);
	clicked(p, "author:tutorial");
	clicked(p, "tutor:tab:report");
	clicked(p, "tutor:q:0");
	std::string shown = p.ui->draw().text;
	std::replace(shown.begin(), shown.end(), '\0', '|');
	CHECK_MESSAGE(p.drawn("at the last test's end: "), shown);
	CHECK_FALSE(p.drawn("test to see its value"));
	clicked(p, "tutor:q:1");
	CHECK(p.drawn("hold at the last test's end"));

	// kept: the tutorial's report and results with the bench
	const json made = tutorial_of(p);
	p.click("author:keep");
	p.frames(3);
	authoring::typed(p, "reported");
	p.ui->key(lab::Ui::KeyEnter);
	p.frames(3);
	json kept;
	for (const lab::exports::File &f : p.ui->take_authored()) {
		kept = f.name.size() > 14 && f.name.substr(f.name.size() - 14) == "/tutorial.json" ? json::parse(f.text) : kept;
	}
	REQUIRE(kept.is_object());
	CHECK(kept.at("report") == made.at("report"));
	CHECK(kept.at("results") == made.at("results"));
}

TEST_CASE("report and goals: in the author mode the outbox's editor writes the bench's goals: one made on a free slot, the game's own edited, one taken out; no goal command reaches the lab; kept, the bench's goals locked for the player (Stage 240)") {
	pupil::Pupil p;
	std::string why;
	const json catalogue = json::parse(pupil::read("data/experiments.json"));
	REQUIRE_MESSAGE(p.ui->authored(catalogue.dump(), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
	REQUIRE_MESSAGE(p.ui->author("demo", why), why);
	p.frames(2);
	const auto file = [&]() { return json::parse(p.ui->authored_bench()); };
	const json was = file();
	REQUIRE(was.contains("goals"));
	const size_t game = was.at("goals").size();
	REQUIRE(game >= 1);
	const int free_slot = static_cast<int>(game) + 1;
	// a goal made on a free slot: the file's, by the slot's name
	clicked(p, "goal:" + std::to_string(free_slot));
	clicked(p, "edit:name");
	authoring::typed(p, "salty");
	clicked(p, "edit:term:0:what");
	clicked(p, "edit:pick:copper_sulfate_aq");
	clicked(p, "edit:term:0:value");
	authoring::typed(p, "50");
	clicked(p, "edit:set");
	json goals = file().at("goals");
	REQUIRE(goals.size() == game + 1);
	CHECK(goals.back().at("id") == "goal" + std::to_string(free_slot));
	CHECK(goals.back().at("name") == "salty");
	CHECK(goals.back().at("slot") == free_slot);
	CHECK(goals.back().at("terms").at(0).at("quantity").at("what") == "copper_sulfate_aq");
	CHECK(goals.back().at("terms").at(0).at("value") == 50.0);
	CHECK_FALSE(file().contains("setup")); // (no command: the file's own goals)
	// the game's own goal, in slot 1, edited: its id kept
	const std::string first = was.at("goals").at(0).at("id").get<std::string>();
	clicked(p, "goal:1");
	clicked(p, "edit:name");
	for (int i = 0; i < 80; ++i) {
		p.ui->key(lab::Ui::KeyBackspace);
	}
	authoring::typed(p, "renamed");
	clicked(p, "edit:set");
	goals = file().at("goals");
	CHECK(goals.at(0).at("id") == first);
	CHECK(goals.at(0).at("name") == "renamed");
	CHECK(goals.at(0).at("terms") == was.at("goals").at(0).at("terms"));
	// taken out
	clicked(p, "goal:" + std::to_string(free_slot));
	clicked(p, "edit:remove");
	CHECK(file().at("goals").size() == game);
	// the lab is the file opened: the goal there, the game's
	const lab::LabView v = p.ui->lab().view();
	REQUIRE(!v.goals.empty());
	CHECK(v.goals.front().name == "renamed");
	CHECK(v.goals.front().game);
	// kept and played: locked
	p.click("author:keep");
	p.frames(3);
	for (int i = 0; i < 40; ++i) {
		p.ui->key(lab::Ui::KeyBackspace); // (its name as it was: "demo")
	}
	authoring::typed(p, "goals");
	p.ui->key(lab::Ui::KeyEnter);
	p.frames(3);
	const std::vector<lab::exports::File> files = p.ui->take_authored();
	std::string listed;
	for (const lab::exports::File &f : files) {
		listed = f.name == "experiments.json" ? f.text : listed;
	}
	REQUIRE(!listed.empty());
	pupil::Pupil next;
	REQUIRE_MESSAGE(next.ui->authored(listed, why, [&](const std::string &path) -> std::optional<std::string> {
		for (const lab::exports::File &f : files) {
			if (f.name == path) {
				return f.text;
			}
		}
		return pupil::read("data/" + path); // (the game's own, listed with it)
	}),
			why);
	REQUIRE_MESSAGE(next.ui->choose("goals", why), why);
	next.frames(2);
	CHECK(next.drawn("renamed"));
	CHECK_FALSE(authoring::on_screen(*next.ui, "goal:1")); // (the bench's goal: locked in play)
}

TEST_CASE("report and goals: played at a person's pace (data/plays/report_goals.json): a tutorial recorded; a number question made, its truth picked and typed onto; a results line picked; tested, its value shown; a goal made on the outbox's first slot; kept (Stage 240)") {
	pupil::Pupil p;
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(authoring::inspector_catalogue(), why), why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(pupil::read("data/plays/report_goals.json"), play, why), why);
	std::map<std::string, json> at; // the tutorial at each mark's last frame
	std::map<std::string, std::string> said;
	std::map<std::string, bool> valued;
	json bench;
	std::vector<lab::exports::File> files;
	for (int i = 0; i < 9000 && play.next(*p.ui); ++i) {
		p.ui->frame(1.0 / 60.0);
		if (play.mark() == "recorded" || play.mark() == "testing") {
			std::this_thread::sleep_for(std::chrono::milliseconds(20)); // (a thread's run given its time, as a person waits)
		}
		for (int k = 0; k < 600 && play.mark() == "tested" && p.ui->message().rfind("test:", 0) != 0; ++k) {
			p.ui->frame(1.0 / 60.0); // (a slow machine: the verdict waited for, a minute at most)
			std::this_thread::sleep_for(std::chrono::milliseconds(100));
		}
		if (!play.mark().empty()) {
			at[play.mark()] = tutorial_of(p);
			said[play.mark()] = p.ui->message();
			valued[play.mark()] = p.drawn("at the last test's end: ");
			if (play.mark() == "goal") {
				bench = json::parse(p.ui->authored_bench());
			}
		}
		for (lab::exports::File &f : p.ui->take_authored()) {
			files.push_back(std::move(f));
		}
	}
	CHECK(play.over());
	CHECK_MESSAGE(play.missed().empty(), "not on the screen when its step came: " << play.missed());
	CHECK_MESSAGE(play.refused().empty(), play.refused());
	REQUIRE(at["question"].is_object());
	REQUIRE(at["question"].contains("report"));
	CHECK(at["question"].at("report").at(0).at("label") == "Warmer by");
	CHECK(at["question"].at("report").at(0).at("truth") == "flask.celsius - 20");
	REQUIRE(at["line"].contains("results"));
	CHECK(at["line"].at("results").at(0).at("quantity") == json{ { "item", "flask" }, { "what", "celsius" } });
	CHECK(at["line"].at("results").at(0).at("show") == json::array({ "now", "most" }));
	CHECK_MESSAGE(said["tested"] == "test: passed", said["tested"]);
	CHECK(valued["valued"]);
	REQUIRE(bench.contains("goals"));
	CHECK(bench.at("goals").at(0).at("name") == "warm");
	CHECK(bench.at("goals").at(0).at("slot") == 1);
	json kept;
	for (const lab::exports::File &f : files) {
		kept = f.name.size() > 14 && f.name.substr(f.name.size() - 14) == "/tutorial.json" ? json::parse(f.text) : kept;
	}
	REQUIRE(kept.is_object());
	CHECK(kept.at("report") == at["line"].at("report"));
	CHECK(kept.at("results") == at["line"].at("results"));
}
