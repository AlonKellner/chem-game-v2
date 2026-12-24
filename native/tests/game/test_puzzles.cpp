// The puzzles (GAME_SPEC §13.7 Puzzles; puzzle system 1, Stage 1174): their own catalogue, in sections, each puzzle's
// kind, hints and walk-through; each puzzle solved on its bench by the walkthrough's steps, its goals on bench vessels.
#include "lab/lab.hpp"
#include "lab/a11y.hpp"
#include "lab/conditions.hpp"
#include "lab/hand.hpp"
#include "lab/text_player.hpp"
#include "lab/ui.hpp"
#include "lab/verify.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace {

std::unique_ptr<lab::Lab> bench_of(const std::string &path) {
	std::string why;
	auto l = lab::Lab::open(pupil::read(path), why);
	REQUIRE_MESSAGE(l != nullptr, path << ": " << why);
	return l;
}

void must(lab::Lab &l, const nlohmann::json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}

nlohmann::json pour(const char *from, const char *to, double ml = 0.0) {
	nlohmann::json c{ { "do", "pour" }, { "from", from }, { "to", to } };
	if (ml > 0.0) {
		c["ml"] = ml;
	} else {
		c["all"] = true;
	}
	return c;
}

// every goal met; where one is not, each vessel's contents told (what to change in the bench's bounds)
bool all_met(const lab::Lab &l) {
	const auto &g = l.view().goals;
	const bool met = !g.empty() && std::all_of(g.begin(), g.end(), [](const lab::Goal &x) { return x.met; });
	if (!met) {
		for (const lab::ItemView &it : l.view().items) {
			std::string said;
			for (const lab::SubstanceView &c : it.contents) {
				if (!c.wall) {
					said += " " + c.species + " " + std::to_string(c.g) + " g (" + std::to_string(c.mol) + " mol)";
				}
			}
			const std::string line = it.id + ":" + said;
			MESSAGE(line);
		}
		for (const lab::Goal &x : g) {
			const std::string said = x.id + (x.met ? " met" : " not met");
			MESSAGE(said);
		}
	}
	return met;
}

std::optional<std::string> data_file(const std::string &path) {
	return pupil::read("data/" + path);
}

} // namespace

TEST_CASE("puzzles: the game's catalogue opens: every puzzle of a kind in one of its sections, its hints and walk-through read; one without is refused (Stage 1174)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/puzzles/pour_apart.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const std::string text = pupil::read("data/puzzles.json");
	REQUIRE_MESSAGE(ui->puzzles(text, why, data_file), why);
	REQUIRE_FALSE(ui->sections().empty());
	const std::vector<lab::PuzzleView> list = ui->puzzle_list();
	REQUIRE(list.size() >= 2);
	CHECK(list[0].id == "pour_apart");
	CHECK(list[0].kind == "I");
	CHECK(list[1].kind == "R");
	for (const lab::PuzzleView &p : list) {
		CHECK(std::any_of(ui->sections().begin(), ui->sections().end(), [&](const lab::SectionView &s) { return s.id == p.section; }));
		CHECK_FALSE(p.solved);
	}
	REQUIRE(ui->set_progress(R"({"format": "chem-progress/1", "done": ["pour_apart"]})", why));
	CHECK(ui->puzzle_list()[0].solved);
	const std::vector<lab::PuzzleView> solved = ui->puzzle_list();
	// a puzzle with no kind, a section the catalogue lacks, a kind not of the four, or no sections: refused whole
	for (const char *bad : { "no kind", "no section", "a kind", "no sections" }) {
		nlohmann::json doc = nlohmann::json::parse(text);
		const std::string b = bad;
		if (b == "no kind") {
			doc["experiments"][0].erase("kind");
		} else if (b == "no section") {
			doc["experiments"][0]["section"] = "nowhere";
		} else if (b == "a kind") {
			doc["experiments"][0]["kind"] = "X";
		} else {
			doc.erase("sections");
		}
		CHECK_FALSE_MESSAGE(ui->puzzles(doc.dump(), why, data_file), bad);
		CHECK(why.find("puzzles") != std::string::npos);
	}
	CHECK(ui->puzzle_list() == solved); // a refused catalogue changes nothing
}

TEST_CASE("puzzles: 1, three liquids, three cups: the acid all at once, the oil poured off the water to the line, the water after (Stage 1174)") {
	auto l = bench_of("data/puzzles/pour_apart.json");
	CHECK_FALSE(all_met(*l));
	must(*l, pour("acid", "cup_a"));
	must(*l, { { "do", "wait" }, { "seconds", 60 } });
	must(*l, pour("layers", "cup_c", 28.0)); // the oil lies on top: it reaches the lip first
	must(*l, pour("layers", "cup_b"));
	must(*l, { { "do", "wait" }, { "seconds", 5 } });
	CHECK(all_met(*l));
}

TEST_CASE("puzzles: 2, one cup short: the oil waits on the acid and then on the water; water and acid never touch (Stage 1174)") {
	auto l = bench_of("data/puzzles/one_cup_short.json");
	must(*l, pour("cup_b", "cup_c")); // the oil onto the acid: it floats
	must(*l, pour("cup_a", "cup_b")); // the water into B
	must(*l, { { "do", "wait" }, { "seconds", 60 } });
	must(*l, pour("cup_c", "cup_b", 38.0)); // the oil off the acid, onto the water
	must(*l, { { "do", "wait" }, { "seconds", 60 } });
	must(*l, pour("cup_c", "cup_a")); // the acid into A
	must(*l, pour("cup_b", "cup_c", 37.0)); // the oil off the water, into C
	must(*l, { { "do", "wait" }, { "seconds", 5 } });
	CHECK(all_met(*l));
	// the tempting wrong idea: the acid straight into A, onto the water: never parted again
	auto wrong = bench_of("data/puzzles/one_cup_short.json");
	must(*wrong, pour("cup_c", "cup_a"));
	must(*wrong, { { "do", "wait" }, { "seconds", 5 } });
	CHECK_FALSE(wrong->view().goals[0].met);
}

TEST_CASE("puzzles: their own list on the screen: the button where the list's title was, the journey's order, the next marked; one solved a quiet mark, kept as progress (Stage 1180)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, data_file), why);
	float x = 0.0f, y = 0.0f;
	ui->press("menu:experiments");
	CHECK_FALSE(ui->locate("menu:puzzles", x, y)); // no puzzles, no button
	REQUIRE_MESSAGE(ui->puzzles(pupil::read("data/puzzles.json"), why, data_file), why);
	ui->frame(1.0 / 60.0);
	if (!ui->locate("menu:puzzles", x, y)) {
		ui->press("menu:experiments");
	}
	REQUIRE(ui->locate("menu:puzzles", x, y));
	CHECK_FALSE(ui->locate("experiment:pour_apart", x, y)); // not among the experiments
	// an experiment's row in sight (the list opens about the one shown)
	std::vector<std::string> experiment_ids;
	const nlohmann::json experiments = nlohmann::json::parse(pupil::read("data/experiments.json")); // (kept: a loop over a temporary's member reads freed memory)
	for (const nlohmann::json &e : experiments["experiments"]) {
		experiment_ids.push_back(e["id"].get<std::string>());
	}
	const auto in_sight = [&] {
		return std::any_of(experiment_ids.begin(), experiment_ids.end(), [&](const std::string &id) { return ui->locate("experiment:" + id, x, y); });
	};
	CHECK(in_sight());
	REQUIRE(ui->press("menu:puzzles"));
	CHECK(ui->locate("experiment:pour_apart", x, y));
	CHECK(ui->locate("experiment:one_cup_short", x, y));
	CHECK_FALSE(in_sight()); // the experiments not among the puzzles
	REQUIRE(ui->press("experiment:pour_apart")); // opened as an experiment is
	ui->frame(1.0 / 60.0);
	CHECK_FALSE(ui->puzzle_list()[0].solved);
	for (const nlohmann::json &c : { pour("acid", "cup_a"), nlohmann::json{ { "do", "wait" }, { "seconds", 60 } }, pour("layers", "cup_c", 28.0), pour("layers", "cup_b"),
			 nlohmann::json{ { "do", "wait" }, { "seconds", 5 } } }) {
		REQUIRE_MESSAGE(ui->lab().command(c.dump(), why), c.dump() << ": " << why);
		ui->frame(1.0 / 60.0);
	}
	CHECK(ui->puzzle_list()[0].solved);
	CHECK(nlohmann::json::parse(ui->progress())["done"] == nlohmann::json::array({ "pour_apart" })); // kept as progress
	ui->press("menu:experiments"); // the list opens on the puzzles', the one shown being a puzzle
	CHECK(ui->locate("experiment:one_cup_short", x, y));
}

// (Stage 1180; the inbox's 1113: new controls are played at a person's pace, frame by frame through Ui::locate) the
// list's button, a puzzle opened from its row, its pours held by hand over each cup until what it asks is there, the
// quiet mark and the next marked, and back to the experiments
TEST_CASE("puzzles: their list at a person's pace: puzzles (2) pressed, Three liquids, three cups opened and played with held pours, solved in grey and the next outlined, back to the experiments (Stage 1180)") {
	std::string why;
	lab::Pupil p;
	p.ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(p.ui != nullptr, why);
	REQUIRE_MESSAGE(p.ui->experiments(pupil::read("data/experiments.json"), why, data_file), why);
	REQUIRE_MESSAGE(p.ui->puzzles(pupil::read("data/puzzles.json"), why, data_file), why);
	p.frames(2);
	const auto click = [&](const std::string &what) {
		lab::TutorialGesture g;
		g.what = what;
		REQUIRE_MESSAGE(p.person(g, why), what << ": " << why);
		p.frames(10);
	};
	click("menu:experiments");
	REQUIRE(p.drawn("puzzles (5)"));
	click("menu:puzzles");
	CHECK(p.drawn("Puzzles: 0 of 5 solved; next: Three liquids, three cups"));
	CHECK(p.drawn("introduction"));
	CHECK(p.drawn("Pour it all, or a little at a time")); // its section's title
	click("experiment:pour_apart");
	// a held pour: the vessel picked up, carried over the cup, the button held there until UNTIL, let go, and put back
	// where it stood
	const auto held = [&](const std::string &from, const std::string &to, const std::function<bool()> &until) {
		const lab::ItemView v = *p.item(from);
		const std::string home = "square:" + std::to_string(v.col) + "," + std::to_string(v.row);
		float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
		REQUIRE(p.ui->locate("item:" + from, x0, y0));
		p.move(x0 - 200, y0 - 100, x0, y0, false); // the hand to it
		p.ui->pointer(x0, y0, true); // a click: picked up
		p.frame(1.0 / 60.0);
		p.ui->pointer(x0, y0, false);
		p.frames(10);
		REQUIRE_MESSAGE(p.target("item:" + to, x1, y1, why), why);
		p.move(x0, y0, x1, y1, false);
		p.ui->pointer(x1, y1, true); // held: pouring by hand
		int f = 0;
		for (; f < 60 * 60 && !until(); ++f) {
			p.frame(1.0 / 60.0);
		}
		p.ui->pointer(x1, y1, false);
		CHECK_MESSAGE(f < 60 * 60, from << " into " << to << ": never what it asks");
		p.frames(120); // upright again, in the hand
		click(home); // put back
	};
	const auto g_in = [&](const std::string &id, const std::string &species) { return lab::grams(*p.item(id), species); };
	held("acid", "cup_a", [&] { return p.item("acid")->liquid_ml < 0.5; }); // all of it
	p.frames(60 * 5);
	// the oil, to the line: let go while a little is left, since the beaker pours on as it turns back upright
	held("layers", "cup_c", [&] { return g_in("layers", "cyclohexane") < 7.5; });
	held("layers", "cup_b", [&] { return p.item("layers")->liquid_ml < 0.5; }); // the water after
	p.frames(60 * 5);
	CHECK(all_met(p.ui->lab()));
	CHECK(p.ui->puzzle_list()[0].solved);
	click("menu:experiments"); // the list, on the puzzles' (a puzzle is shown)
	CHECK(p.drawn("Puzzles: 1 of 5 solved; next: One cup short"));
	CHECK(p.drawn("solved"));
	CHECK(p.drawn("next"));
	float x = 0, y = 0;
	CHECK(p.ui->locate("experiment:one_cup_short", x, y));
	click("menu:puzzles"); // "experiments": back to theirs
	CHECK_FALSE(p.ui->locate("experiment:pour_apart", x, y));
	CHECK(p.drawn("with steps done"));
}

// (Stage 1228, Playtest A: "dragging a beaker onto a cup does nothing and says nothing ... two believed it had poured";
// Stage 1248, the user's answer, 2026-12-24, q1182: "a drag carries too")
TEST_CASE("puzzles: a beaker pressed and carried at a person's pace, held down, onto a cup and let go there asks what to pour, and poured by it; onto a free square, it stands there (Stages 1228, 1248)") {
	for (const bool onto_cup : { true, false }) {
		CAPTURE(onto_cup);
		std::string why;
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/puzzles/pour_apart.json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		const auto frames = [&](int n) {
			for (int k = 0; k < n; ++k) {
				ui->frame(lab::hand::FRAME_S);
			}
		};
		frames(10);
		lab::hand::Point at{ 960.0f, 1000.0f };
		uint32_t nth = 0;
		const auto go = [&](float x, float y, bool down) {
			for (const lab::hand::Point &p : lab::hand::reach(at, { x, y }, { 24.0f, 0.0, nth++ })) {
				ui->pointer(p.x, p.y, down);
				frames(1);
				at = p;
			}
		};
		const auto ml = [&](const char *id) {
			const lab::LabView view = ui->lab().view(); // (held: an item of it is read)
			const lab::ItemView *v = lab::item_of(view, id);
			REQUIRE(v != nullptr);
			return v->liquid_ml;
		};
		const lab::ItemView before = *lab::item_of(ui->lab().view(), "acid");
		float ax = 0.0f, ay = 0.0f, tx = 0.0f, ty = 0.0f;
		REQUIRE(ui->locate("item:acid", ax, ay));
		// onto cup A, or onto a free square of the bench well away from the beaker (one where nothing stands: the pointer
		// there names the square)
		int sc = -1, sr = -1;
		if (onto_cup) {
			REQUIRE(ui->locate("item:cup_a", tx, ty));
		} else {
			std::string seen;
			for (int r = 40; r >= 2 && sc < 0; r -= 2) { // (from the front of the bench back)
				for (int c = 2; c <= 60 && sc < 0; c += 2) {
					const std::string sq = "square:" + std::to_string(c) + "," + std::to_string(r);
					float x = 0.0f, y = 0.0f;
					const auto bare = [&](int cc, int rr) { // (where a beaker's footprint would lie: nothing there)
						const std::string near = "square:" + std::to_string(cc) + "," + std::to_string(rr);
						float nx = 0.0f, ny = 0.0f;
						return ui->locate(near, nx, ny) && ui->name_at(nx, ny) == near;
					};
					bool free = true;
					for (int dr = -6; dr <= 6 && free; dr += 2) {
						for (int dc = -6; dc <= 6 && free; dc += 2) {
							free = bare(c + dc, r + dr);
						}
					}
					if (free && ui->locate(sq, x, y) && std::abs(x - ax) > 200.0f) {
						sc = c;
						sr = r;
						tx = x;
						ty = y;
					}
				}
			}
			{
				float x = 0.0f, y = 0.0f;
				seen = std::string("square:20,20 ") + (ui->locate("square:20,20", x, y) ? "at " + std::to_string(x) + "," + std::to_string(y) + " named " + ui->name_at(x, y) : "not located");
			}
			REQUIRE_MESSAGE(sc >= 0, seen);
		}
		const double acid_ml = ml("acid"), cup_ml = ml("cup_a");
		go(ax, ay, false);
		frames(8);
		ui->pointer(at.x, at.y, true); // pressed on the beaker
		frames(6);
		go(tx, ty, true); // carried there, held down
		frames(8);
		ui->pointer(at.x, at.y, false); // let go there
		frames(30);
		if (onto_cup) {
			float px = 0.0f, py = 0.0f;
			REQUIRE_MESSAGE(ui->locate("panel:pour", px, py), "nothing asked: " << ui->message());
			go(px, py, false);
			frames(8);
			ui->pointer(at.x, at.y, true);
			frames(4);
			ui->pointer(at.x, at.y, false);
			frames(60 * 15);
			INFO("acid " << acid_ml << " -> " << ml("acid") << " mL, cup A " << cup_ml << " -> " << ml("cup_a") << " mL");
			CHECK(acid_ml - ml("acid") > 1.0); // (a pour, not a liquid's evaporation)
			CHECK(ml("cup_a") - cup_ml > 1.0);
		} else {
			const lab::LabView view = ui->lab().view();
			const lab::ItemView *now = lab::item_of(view, "acid");
			REQUIRE(now != nullptr);
			INFO("at " << before.col << "," << before.row << " -> " << now->col << "," << now->row << " (" << now->place << ")");
			CHECK(now->place == "bench");
			CHECK((now->col != before.col || now->row != before.row));
			INFO("onto square " << sc << "," << sr << "; said: " << ui->message());
			CHECK(std::abs(now->col - sc) <= now->w); // (the square under the hand: the beaker's footprint over it, as it was held)
			CHECK(std::abs(now->row - sr) <= now->h);
		}
	}
}


// (Stage 1242) puzzle 22, one burner and a little water: the walkthrough's two ways, as R11 ran them (q1.py d). Its cups
// are clamped (Stage 1199): the water goes to the salt and the fire to the saltpetre, not the other way round
TEST_CASE("puzzles: 22, one burner and a little water: the water to the salt and the fire to the saltpetre solves it; the other way round leaves both rests (Stage 1242)") {
	const auto play = [](bool right) {
		auto l = bench_of("data/puzzles/one_burner.json");
		must(*l, nlohmann::json{ { "do", "stir" }, { "vessel", "salt" }, { "on", true } });
		must(*l, nlohmann::json{ { "do", "stir" }, { "vessel", "saltpetre" }, { "on", true } });
		must(*l, pour("water", right ? "salt" : "saltpetre"));
		must(*l, nlohmann::json{ { "do", "wait" }, { "seconds", 900 } });
		const char *hot = right ? "saltpetre" : "salt";
		must(*l, nlohmann::json{ { "do", "heat" }, { "burner", "burner" }, { "vessel", hot } });
		must(*l, nlohmann::json{ { "do", "valve" }, { "burner", "burner" }, { "to", 0.2 } });
		must(*l, nlohmann::json{ { "do", "wait_until" }, { "item", hot }, { "above_c", right ? 60 : 80 }, { "timeout", 2000 } });
		return l;
	};
	auto good = play(true);
	CHECK(all_met(*good));
	auto bad = play(false);
	const auto solid = [&](const lab::Lab &l, const std::string &id, const std::string &species) {
		for (const lab::ItemView &it : l.view().items) {
			if (it.id == id) {
				return lab::grams(it, species);
			}
		}
		return -1.0;
	};
	CHECK(solid(*bad, "salt", "sodium_chloride") > 1.0); // R11: 1.6 g kept, hot
	CHECK(solid(*bad, "saltpetre", "potassium_nitrate") > 5.0); // and 7 g
	CHECK_FALSE(bad->view().goals[0].met);
	CHECK_FALSE(bad->view().goals[1].met);
	// clamped: the cups stay where they stand
	std::string why;
	CHECK_FALSE(good->command(R"({"do": "move", "item": "salt", "to": [10, 22]})", why));
}

// (Stage 1250) puzzles 3 and 5 (4 waits for the kernel: a pour that runs over fails X3), what water takes and what it leaves: each played its walkthrough's way, and the riddle's
// tempting way too
namespace {
nlohmann::json tip(const char *from, const char *to, const char *species) {
	nlohmann::json c{ { "do", "tip" }, { "to", to }, { "species", species }, { "all", true } };
	c["from"] = from;
	return c;
}
nlohmann::json stir(const char *vessel) {
	return nlohmann::json{ { "do", "stir" }, { "vessel", vessel }, { "on", true } };
}
nlohmann::json wait_s(double s) {
	return nlohmann::json{ { "do", "wait" }, { "seconds", s } };
}
double grams_in(const lab::Lab &l, const std::string &id, const std::string &species) {
	for (const lab::ItemView &it : l.view().items) {
		if (it.id == id) {
			return lab::grams(it, species);
		}
	}
	return -1.0;
}
} // namespace

TEST_CASE("puzzles: 3, two in one cup: both solids into the one cup of water, stirred: both gone, and the cup cooled (Stage 1250)") {
	auto l = bench_of("data/puzzles/two_in_one.json");
	must(*l, tip("salt", "cup", "sodium_chloride"));
	must(*l, tip("saltpetre", "cup", "potassium_nitrate"));
	must(*l, stir("cup"));
	must(*l, wait_s(300));
	CHECK(all_met(*l));
	double c = 99;
	for (const lab::ItemView &it : l->view().items) {
		c = it.id == "cup" ? it.celsius : c;
	}
	MESSAGE("the cup at " << c << " C");
	CHECK(c < 19.0); // the saltpetre took heat as it dissolved
}

TEST_CASE("puzzles: 5, what nothing takes: the salt into the water, the chalk into the acid, the sand handed in; the sand in acid stays whole (Stage 1250)") {
	auto l = bench_of("data/puzzles/nothing_takes.json");
	must(*l, tip("salt", "water", "sodium_chloride"));
	must(*l, tip("chalk", "acid", "calcium_carbonate"));
	must(*l, stir("water"));
	must(*l, stir("acid"));
	must(*l, wait_s(300));
	must(*l, nlohmann::json{ { "do", "submit" }, { "item", "sand" }, { "slot", 3 } });
	must(*l, wait_s(1));
	CHECK(all_met(*l));
	auto sand = bench_of("data/puzzles/nothing_takes.json");
	must(*sand, tip("sand", "acid", "quartz"));
	must(*sand, stir("acid"));
	must(*sand, wait_s(600));
	CHECK(grams_in(*sand, "acid", "quartz") > 0.99); // into nothing
}
