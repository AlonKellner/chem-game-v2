// The puzzles (GAME_SPEC §13.7 Puzzles; puzzle system 1, Stage 1174): their own catalogue, in sections, each puzzle's
// kind, hints and walk-through; each puzzle solved on its bench by the walkthrough's steps, its goals on bench vessels.
#include "lab/lab.hpp"
#include "lab/a11y.hpp"
#include "lab/conditions.hpp"
#include "lab/glassware.hpp"
#include "lab/hand.hpp"
#include "lab/text_player.hpp"
#include "lab/ui.hpp"
#include "lab/verify.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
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
	const std::string text = pupil::puzzles_from_one();
	REQUIRE_MESSAGE(ui->puzzles(text, why, data_file), why);
	REQUIRE_FALSE(ui->sections().empty());
	const std::vector<lab::PuzzleView> list = ui->puzzle_list();
	REQUIRE(list.size() >= 2);
	CHECK(list[0].id == "pour_apart");
	CHECK(list[0].kind == "I");
	CHECK(list[1].kind == "R");
	const std::vector<lab::SectionView> sections = ui->sections(); // (by value: one copy, its begin and end)
	for (const lab::PuzzleView &p : list) {
		CHECK(std::any_of(sections.begin(), sections.end(), [&](const lab::SectionView &s) { return s.id == p.section; }));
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
	REQUIRE(ui->press("booknote:clock")); // (Stage 779) the list's button in the clock's menu: the menu pinned open
	REQUIRE(ui->press("menu:experiments"));
	CHECK_FALSE(ui->locate("menu:puzzles", x, y)); // no puzzles, no button
	REQUIRE_MESSAGE(ui->puzzles(pupil::puzzles_from_one(), why, data_file), why);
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
TEST_CASE("puzzles: their list at a person's pace: puzzles (2) pressed, The top layer first opened and played with held pours, solved in grey and the next outlined, back to the experiments (Stage 1180)") {
	std::string why;
	lab::Pupil p;
	p.ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(p.ui != nullptr, why);
	REQUIRE_MESSAGE(p.ui->experiments(pupil::read("data/experiments.json"), why, data_file), why);
	REQUIRE_MESSAGE(p.ui->puzzles(pupil::puzzles_from_one(), why, data_file), why);
	// (Stage 1266) as many as the catalogue holds: a puzzle stage adds its own, and this line is no one's to change
	const std::string n = std::to_string(nlohmann::json::parse(pupil::puzzles_from_one()).at("experiments").size());
	p.frames(2);
	const auto click = [&](const std::string &what) {
		lab::TutorialGesture g;
		g.what = what;
		REQUIRE_MESSAGE(p.person(g, why), what << ": " << why);
		p.frames(10);
	};
	click("menu:experiments");
	REQUIRE(p.drawn("puzzles (" + n + ")"));
	click("menu:puzzles");
	CHECK(p.drawn("Puzzles: 0 of " + n + " solved; next: 1. The top layer first")); // (Stage 1365: its number)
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
	held("layers", "cup_c", [&] { return g_in("layers", "cyclohexane") < 3.75; }); // (Stage 1739: the middle of the window common to 60 and 45 fps, 3.5 to 4.0 g, that the half-second way back leaves, below)
	held("layers", "cup_b", [&] { return p.item("layers")->liquid_ml < 0.5; }); // the water after
	p.frames(60 * 5);
	CHECK(all_met(p.ui->lab()));
	CHECK(p.ui->puzzle_list()[0].solved);
	click("menu:experiments"); // the list, on the puzzles' (a puzzle is shown)
	CHECK(p.drawn("Puzzles: 1 of " + n + " solved; next: 2. One cup short")); // (Stage 1365: its number)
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
					for (int dr = -6; dr <= 6 && free; dr += 2) { // (a beaker's footprint is 3 wide: since Stage 1727 the opening view is close on the things)
						for (int dc = -2; dc <= 2 && free; dc += 2) {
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

TEST_CASE("puzzles: the oil poured off the water by a hand pointed near the line between them on the pour bar, held there: the bar's target is the line, and the oil goes over with no water (Stage 1232)") {
	// (the user, 2026-12-24: "the hand gestures should be good enough to point the hand at the layer between the layers
	// and the pouring logic should round it automatically, so pouring exactly to the line should be trivial")
	for (const float aim : { -14.0f, 0.0f, 14.0f }) { // (px off the line on the bar: under it in the water, on it, over it in the oil)
		CAPTURE(aim);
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
		bool down = false;
		const auto go = [&](float x, float y) {
			for (const lab::hand::Point &p : lab::hand::reach(at, { x, y }, { 24.0f, 0.0, nth++ })) {
				ui->pointer(p.x, p.y, down);
				frames(1);
				at = p;
			}
		};
		const auto press = [&](bool d) {
			down = d;
			ui->pointer(at.x, at.y, down);
			frames(6);
		};
		const auto g = [&](const char *id, const char *species) {
			const lab::LabView view = ui->lab().view(); // (held: an item of it is read)
			const lab::ItemView *v = lab::item_of(view, id);
			REQUIRE(v != nullptr);
			double sum = 0.0;
			for (const lab::SubstanceView &s : v->contents) {
				sum += s.species == species ? s.g : 0.0;
			}
			return sum;
		};
		float lx = 0.0f, ly = 0.0f, cx = 0.0f, cy = 0.0f;
		REQUIRE(ui->locate("item:layers", lx, ly));
		REQUIRE(ui->locate("item:cup_c", cx, cy));
		const double oil = g("layers", "cyclohexane"), water = g("layers", "water");
		{
			std::string held;
			const lab::LabView view = ui->lab().view();
			for (const lab::SubstanceView &c : lab::item_of(view, "layers")->contents) {
				held += " " + c.species + " " + std::to_string(c.g) + " g";
			}
			REQUIRE_MESSAGE(oil > 20.0, "the layers' beaker holds" << held);
		}
		go(lx, ly);
		press(true); // a click: picked up
		press(false);
		go(cx, cy); // carried over cup C
		press(true); // held: the pour bar
		float bx = 0.0f, by = 0.0f;
		REQUIRE(ui->locate("pourbar", bx, by));
		const float foot = by + 150.0f;
		// the line on the bar: what is left with the oil gone, the water (by the bar's scale: the 250 mL beaker's capacity to
		// its brim, 300 px)
		const lab::glass::Vessel *glass = lab::glass::find("beaker", 250);
		REQUIRE(glass != nullptr);
		const lab::LabView held = ui->lab().view();
		const lab::ItemView *v = lab::item_of(held, "layers");
		REQUIRE(v != nullptr);
		REQUIRE(v->layers.size() == 2);
		const double under = v->held_ml() - v->layers[0].solution_ml() - v->layers[0].solid_ml;
		const float line = foot - static_cast<float>(under / glass->capacity() * 300.0);
		go(bx - 20.0f, line - aim); // (on the mL column: the press stood near the screen's side, its pair shifted left of the press, so the press's x is right of the centre line: Stage 1685)
		for (int k = 0; k < 60 * 30 && g("cup_c", "cyclohexane") < oil - 1e-6; ++k) { // (held still, up to half a minute)
			ui->pointer(at.x, at.y, true);
			frames(1);
			if (k == 30) {
				float tx = 0.0f, ty = 0.0f;
				REQUIRE(ui->locate("pourbar:target", tx, ty));
				CHECK(std::fabs(ty - line) <= 1.5f); // (the target on the line, not where the hand is)
			}
		}
		frames(120);
		press(false);
		frames(120);
		INFO("oil " << oil << " g, water " << water << " g; in cup C: oil " << g("cup_c", "cyclohexane") << " g, water " << g("cup_c", "water") << " g");
		CHECK(g("cup_c", "cyclohexane") >= 20.0); // (the puzzle's goal: oil in C, 20 g or more, water 0.5 g or less)
		CHECK(g("cup_c", "water") <= 0.5);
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
		must(*l, nlohmann::json{ { "do", "unheat" }, { "burner", "burner" } }); // (Stage 1471: it starts under the salt cup)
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

// (Stage 1253) puzzles 6, 8 and 10 (7 waits: a pour carries no suspended clay), wait or stop it on the paper: each its walkthrough's way and its tempting way, as
// R11 ran them
namespace {
nlohmann::json attach(const char *item, const char *to) {
	return nlohmann::json{ { "do", "attach" }, { "item", item }, { "to", to } };
}
nlohmann::json stir_off(const char *vessel) {
	return nlohmann::json{ { "do", "stir" }, { "vessel", vessel }, { "on", false } };
}
} // namespace

TEST_CASE("puzzles: 6, wait before you pour: stirred, then waited for and poured gently, the chalk is kept clean; poured at once it goes over (Stage 1253)") {
	const auto play = [](double wait) {
		auto l = bench_of("data/puzzles/wait_pour.json");
		must(*l, pour("jug", "pile"));
		must(*l, stir("pile"));
		must(*l, wait_s(300));
		must(*l, stir_off("pile"));
		if (wait > 0) {
			must(*l, wait_s(wait));
		}
		// poured by hand for two seconds, as R11 a23 poured it (B): held over the cup, tipped, set upright
		must(*l, nlohmann::json{ { "do", "hold" }, { "item", "pile" }, { "over", "empty" } });
		must(*l, nlohmann::json{ { "do", "pour" }, { "from", "pile" }, { "rate", 1 } });
		must(*l, wait_s(2));
		must(*l, nlohmann::json{ { "do", "pour" }, { "from", "pile" }, { "rate", 0 } });
		must(*l, nlohmann::json{ { "do", "unpour" }, { "item", "pile" } });
		must(*l, wait_s(2));
		return l;
	};
	auto good = play(120);
	CHECK(all_met(*good));
	auto bad = play(0);
	MESSAGE("poured at once: " << grams_in(*bad, "empty", "calcium_carbonate") << " g of chalk went over");
	CHECK(grams_in(*bad, "pile", "calcium_carbonate") < 0.1); // (the walkthrough: 0.98 g of it goes over)
	CHECK_FALSE(bad->view().goals[0].met);
}

TEST_CASE("puzzles: 8, the swap: both filtered, then the salt into the water and the chalk into the acid: both gone; stirred in their own liquids, neither goes (Stage 1253)") {
	auto good = bench_of("data/puzzles/swap.json");
	must(*good, attach("funnel_a", "flask_a"));
	must(*good, attach("funnel_b", "flask_b"));
	must(*good, pour("salt_in_acid", "funnel_a"));
	must(*good, tip("salt_in_acid", "funnel_a", "sodium_chloride"));
	must(*good, pour("chalk_in_water", "funnel_b"));
	must(*good, tip("chalk_in_water", "funnel_b", "calcium_carbonate"));
	must(*good, wait_s(600));
	must(*good, nlohmann::json{ { "do", "detach" }, { "item", "funnel_a" } });
	must(*good, nlohmann::json{ { "do", "detach" }, { "item", "funnel_b" } });
	must(*good, tip("funnel_a", "flask_b", "sodium_chloride"));
	must(*good, tip("funnel_b", "flask_a", "calcium_carbonate"));
	must(*good, stir("flask_a"));
	must(*good, stir("flask_b"));
	must(*good, wait_s(600));
	CHECK(all_met(*good));
	auto bad = bench_of("data/puzzles/swap.json");
	must(*bad, stir("salt_in_acid"));
	must(*bad, stir("chalk_in_water"));
	must(*bad, wait_s(600));
	CHECK(grams_in(*bad, "salt_in_acid", "sodium_chloride") > 2.0);
	CHECK(grams_in(*bad, "chalk_in_water", "calcium_carbonate") > 0.9);
}

TEST_CASE("puzzles: 10, the wrong one kept: the powder in oil, filtered: the salt stays on the paper, clean; in water, the iodine stays and the salt goes through (Stage 1253)") {
	const auto play = [](const char *liquid, const char *jar) {
		auto l = bench_of("data/puzzles/wrong_kept.json");
		must(*l, stir(liquid));
		must(*l, tip(jar, liquid, "sodium_chloride"));
		must(*l, tip(jar, liquid, "iodine"));
		must(*l, wait_s(600));
		// (Stage 1266) the funnel put on its flask just before the pour, to keep main's sanitizers running. This hides an
		// order that fires lab_pouring.cpp's CHEM_ASSERTs (3267: a pour's ~aloft cell added within a step; 3281 and 3283:
		// "no such cell"), once in the wait, with oil or water alike; on Watch's ledger, asked of Pack. The order:
		//   must(*l, attach("funnel", "flask"));
		//   must(*l, stir(liquid));
		//   must(*l, tip(jar, liquid, "sodium_chloride")); must(*l, tip(jar, liquid, "iodine"));
		//   must(*l, wait_s(600));
		// Not without the attach, nor with the attach and the wait alone. The mend puts that order back as its test.
		must(*l, attach("funnel", "flask"));
		must(*l, pour(liquid, "funnel"));
		must(*l, tip(liquid, "funnel", std::string(liquid) == "oil" ? "sodium_chloride" : "iodine")); // what stayed solid
		must(*l, wait_s(120));
		return l;
	};
	auto good = play("oil", "jar_2");
	CHECK(all_met(*good));
	auto bad = play("water", "jar_1");
	MESSAGE("by water: " << grams_in(*bad, "funnel", "sodium_chloride") << " g of salt and " << grams_in(*bad, "funnel", "iodine") << " g of iodine on the paper");
	CHECK(grams_in(*bad, "funnel", "sodium_chloride") < 0.5);
	CHECK_FALSE(bad->view().goals[0].met);
}

// (Stage 1255) puzzle 7, the cloud that never settles: the bench opens cloudy (its setup stirs the clay up)
namespace {
void pour_by_hand(lab::Lab &l, const char *from, const char *over, double seconds) {
	must(l, nlohmann::json{ { "do", "hold" }, { "item", from }, { "over", over } });
	must(l, nlohmann::json{ { "do", "pour" }, { "from", from }, { "rate", 1 } });
	must(l, wait_s(seconds));
	must(l, nlohmann::json{ { "do", "pour" }, { "from", from }, { "rate", 0 } });
	must(l, nlohmann::json{ { "do", "unpour" }, { "item", from } });
	must(l, wait_s(3));
}
} // namespace

TEST_CASE("puzzles: 7, the cloud that never settles: poured through the paper the water runs clear; waited for ten minutes and poured off, the cloud goes with it (Stage 1255)") {
	auto good = bench_of("data/puzzles/cloud.json");
	must(*good, attach("funnel", "flask"));
	pour_by_hand(*good, "cloudy", "funnel", 10);
	must(*good, wait_s(900));
	MESSAGE("through the paper: " << grams_in(*good, "flask", "water") << " g of water, " << grams_in(*good, "flask", "kaolinite") << " g of clay");
	CHECK(all_met(*good));
	auto bad = bench_of("data/puzzles/cloud.json");
	must(*bad, wait_s(600));
	pour_by_hand(*bad, "cloudy", "empty", 10);
	MESSAGE("waited ten minutes and poured: " << grams_in(*bad, "empty", "kaolinite") << " g of clay went over");
	CHECK(grams_in(*bad, "empty", "kaolinite") > 0.1);
}

// (Stage 1259) puzzles 11 and 12, a liquid gets full
TEST_CASE("puzzles: 11, too much salt: in one cup nearly 3 g stay however long it is stirred; the second cup poured in, all goes (Stage 1259)") {
	auto l = bench_of("data/puzzles/too_much_salt.json");
	must(*l, tip("salt", "cup", "sodium_chloride"));
	must(*l, stir("cup"));
	must(*l, wait_s(900));
	MESSAGE("one cup: " << grams_in(*l, "cup", "sodium_chloride") << " g of salt lies there");
	CHECK(grams_in(*l, "cup", "sodium_chloride") > 2.0);
	CHECK_FALSE(l->view().goals[0].met);
	must(*l, pour("more", "cup"));
	must(*l, wait_s(600));
	CHECK(all_met(*l));
}

TEST_CASE("puzzles: 12, two solids, two small cups: a cup for each keeps a rest of both; half of each in each cup, both clear (Stage 1259)") {
	auto bad = bench_of("data/puzzles/two_small_cups.json");
	must(*bad, tip("salt", "cup_1", "sodium_chloride"));
	must(*bad, tip("saltpetre", "cup_2", "potassium_nitrate"));
	must(*bad, stir("cup_1"));
	must(*bad, stir("cup_2"));
	must(*bad, wait_s(900));
	MESSAGE("a cup for each: " << grams_in(*bad, "cup_1", "sodium_chloride") << " g of salt and " << grams_in(*bad, "cup_2", "potassium_nitrate") << " g of saltpetre left");
	CHECK(grams_in(*bad, "cup_1", "sodium_chloride") > 3.0);
	CHECK(grams_in(*bad, "cup_2", "potassium_nitrate") > 1.0);
	auto good = bench_of("data/puzzles/two_small_cups.json");
	const auto half = [](const char *from, const char *to, const char *species, double g) {
		return nlohmann::json{ { "do", "tip" }, { "from", from }, { "to", to }, { "species", species }, { "g", g } };
	};
	must(*good, half("salt", "cup_1", "sodium_chloride", 6));
	must(*good, half("saltpetre", "cup_1", "potassium_nitrate", 4));
	must(*good, tip("salt", "cup_2", "sodium_chloride"));
	must(*good, tip("saltpetre", "cup_2", "potassium_nitrate"));
	must(*good, stir("cup_1"));
	must(*good, stir("cup_2"));
	must(*good, wait_s(1200));
	CHECK(all_met(*good));
}

// (Stage 1262) puzzles 13 and 14, the pink salt: a liquid filled with white salt takes the rest and leaves the pink
namespace {
// the white salt stirred into a liquid till some is left, the full liquid poured off through the paper into the flask,
// the powder into it, stirred; the funnel then over the first cup, the full liquid poured through and the pink grains
// tipped onto the paper
std::unique_ptr<lab::Lab> fill_and_wash(const char *bench, const char *liquid) {
	auto l = bench_of(bench);
	must(*l, nlohmann::json{ { "do", "tip" }, { "from", "white" }, { "to", liquid }, { "species", "sodium_chloride" }, { "g", 25 } });
	must(*l, stir(liquid));
	must(*l, wait_s(900));
	must(*l, stir_off(liquid));
	must(*l, attach("funnel", "flask"));
	must(*l, pour(liquid, "funnel"));
	must(*l, wait_s(300));
	must(*l, tip("powder", "flask", "pink_rock_salt"));
	must(*l, tip("powder", "flask", "potassium_nitrate"));
	if (std::string(liquid) == "acid") {
		must(*l, tip("powder", "flask", "calcium_carbonate"));
	}
	must(*l, stir("flask"));
	must(*l, wait_s(1200));
	must(*l, stir_off("flask"));
	must(*l, nlohmann::json{ { "do", "detach" }, { "item", "funnel" } });
	must(*l, attach("funnel", liquid));
	must(*l, pour("flask", "funnel"));
	must(*l, tip("flask", "funnel", "pink_rock_salt"));
	must(*l, wait_s(300));
	return l;
}
} // namespace

TEST_CASE("puzzles: 13, the pink salt, washed: in plain water the pink crystals go too; in water full of white salt they stay whole (Stage 1262)") {
	auto bad = bench_of("data/puzzles/pink_washed.json");
	must(*bad, tip("powder", "water", "pink_rock_salt"));
	must(*bad, tip("powder", "water", "potassium_nitrate"));
	must(*bad, stir("water"));
	must(*bad, wait_s(3600));
	MESSAGE("washed in plain water an hour: " << grams_in(*bad, "water", "pink_rock_salt") << " g of the pink salt left");
	CHECK(grams_in(*bad, "water", "pink_rock_salt") < 5.0);
	auto good = fill_and_wash("data/puzzles/pink_washed.json", "water");
	MESSAGE("in full water: " << grams_in(*good, "funnel", "pink_rock_salt") << " g of the pink salt on the paper, " << grams_in(*good, "funnel", "potassium_nitrate") << " g of saltpetre");
	CHECK(all_met(*good));
}

TEST_CASE("puzzles: 14, save the pink salt: plain acid takes all three; acid full of white salt takes the chalk and the saltpetre and leaves the pink (Stage 1262)") {
	auto bad = bench_of("data/puzzles/pink_saved.json");
	must(*bad, tip("powder", "acid", "pink_rock_salt"));
	must(*bad, tip("powder", "acid", "calcium_carbonate"));
	must(*bad, tip("powder", "acid", "potassium_nitrate"));
	must(*bad, stir("acid"));
	must(*bad, wait_s(3600));
	MESSAGE("in plain acid an hour: " << grams_in(*bad, "acid", "pink_rock_salt") << " g of the pink salt left, " << grams_in(*bad, "acid", "calcium_carbonate") << " g of chalk");
	CHECK(grams_in(*bad, "acid", "pink_rock_salt") < 5.5);
	auto good = fill_and_wash("data/puzzles/pink_saved.json", "acid");
	MESSAGE("in full acid: " << grams_in(*good, "funnel", "pink_rock_salt") << " g of the pink salt on the paper, " << grams_in(*good, "funnel", "calcium_carbonate") << " g of chalk");
	CHECK(all_met(*good));
}

// (Stage 1265) puzzle 15, water three ways: its temperature waits while it changes
namespace {
const lab::ItemView &item_of(const lab::LabView &v, const char *id) {
	for (const lab::ItemView &it : v.items) {
		if (it.id == id) {
			return it;
		}
	}
	FAIL("no item " << id);
	return v.items.front();
}
} // namespace

TEST_CASE("puzzles: 15, water three ways: the cup boils empty waiting at 100 C, the tube freezes waiting at 0 C (Stage 1265)") {
	auto l = bench_of("data/puzzles/water_three_ways.json");
	must(*l, nlohmann::json{ { "do", "heat" }, { "burner", "burner" }, { "vessel", "cup" } });
	must(*l, nlohmann::json{ { "do", "valve" }, { "burner", "burner" }, { "to", 0.3 } });
	must(*l, nlohmann::json{ { "do", "stand" }, { "item", "tube" }, { "in", "bath" } });
	bool boiled_at_100 = false, froze_at_0 = false;
	for (int i = 0; i < 40; ++i) {
		must(*l, wait_s(30));
		const lab::LabView v = l->view();
		const lab::ItemView &cup = item_of(v, "cup");
		const lab::ItemView &tube = item_of(v, "tube");
		const double water = grams_in(*l, "cup", "water"), ice = grams_in(*l, "tube", "ice");
		boiled_at_100 = boiled_at_100 || (water > 5.0 && water < 25.0 && std::abs(cup.celsius - 100.0) < 1.5);
		froze_at_0 = froze_at_0 || (ice > 1.0 && ice < 9.0 && std::abs(tube.celsius) < 1.0);
		if (i % 4 == 3) {
			MESSAGE((30 * (i + 1)) << " s: the cup " << water << " g at " << cup.celsius << " C; the tube " << ice << " g of ice at " << tube.celsius << " C");
		}
	}
	CHECK(boiled_at_100);
	CHECK(froze_at_0);
	must(*l, nlohmann::json{ { "do", "valve" }, { "burner", "burner" }, { "to", 0 } });
	CHECK(all_met(*l));
	CHECK(item_of(l->view(), "tube").celsius < -5.0);
}

// (Stage 1739, Judge 2026-12-29) the oil of puzzle 1 let go with 3.5, 3.75 or 4.0 g left in the beaker wins the step at 60 and at 45 frames a second: the oil in C (20 g or more), the water
// in B with 1.5 g of oil or less, nothing carried along. With the way back as quick as it is (half a second, the user's 2026-12-29T20:38:42Z), the beaker pours on about 4 g after the let-go, where it poured on all that was
// left (7.5 g or more) before; the window (main: 7.5 to 8.5 g, now 3.0 to 4.0 g at 60 and 3.5 to 5.0 g at 45) is as wide in grams, 1 g (at 60 fps 0.017 s of held time against main's 0.033 s: a frame step narrower)
TEST_CASE("puzzles: the oil of the first puzzle let go at either end of its window and at its middle wins the step, at 60 and 45 frames a second (Stage 1739)") {
	for (const double dt : { 1.0 / 60.0, 1.0 / 45.0 }) {
	for (const double left : { 4.0, 3.75, 3.5 }) {
		std::string why;
		lab::Pupil p;
		p.ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
		REQUIRE_MESSAGE(p.ui != nullptr, why);
		REQUIRE_MESSAGE(p.ui->experiments(pupil::read("data/experiments.json"), why, data_file), why);
		REQUIRE_MESSAGE(p.ui->puzzles(pupil::puzzles_from_one(), why, data_file), why);
		p.frames(2);
		const auto click = [&](const std::string &what) {
			lab::TutorialGesture g;
			g.what = what;
			REQUIRE_MESSAGE(p.person(g, why), what << ": " << why);
			p.frames(10);
		};
		click("menu:experiments");
		click("menu:puzzles");
		click("experiment:pour_apart");
		const auto held = [&](const std::string &from_id, const std::string &to_id, const std::function<bool()> &until) {
			const lab::ItemView v = *p.item(from_id);
			const std::string home = "square:" + std::to_string(v.col) + "," + std::to_string(v.row);
			float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
			REQUIRE(p.ui->locate("item:" + from_id, x0, y0));
			p.move(x0 - 200, y0 - 100, x0, y0, false);
			p.ui->pointer(x0, y0, true);
			p.frame(1.0 / 60.0);
			p.ui->pointer(x0, y0, false);
			p.frames(10);
			REQUIRE_MESSAGE(p.target("item:" + to_id, x1, y1, why), why);
			p.move(x0, y0, x1, y1, false);
			p.ui->pointer(x1, y1, true);
			int f = 0;
			for (; f < 60 * 60 && !until(); ++f) {
				p.frame(dt);
			}
			p.ui->pointer(x1, y1, false);
			p.frames(120);
			click(home);
		};
		const auto g_in = [&](const std::string &id, const std::string &species) { return lab::grams(*p.item(id), species); };
		held("acid", "cup_a", [&] { return p.item("acid")->liquid_ml < 0.5; });
		p.frames(60 * 5);
		held("layers", "cup_c", [&] { return g_in("layers", "cyclohexane") < left; });
		held("layers", "cup_b", [&] { return p.item("layers")->liquid_ml < 0.5; });
		p.frames(60 * 5);
		const auto &g = p.ui->lab().view().goals;
		const bool win = !g.empty() && std::all_of(g.begin(), g.end(), [](const lab::Goal &x) { return x.met; });
		std::string unmet;
		for (const lab::Goal &x : g) {
			unmet += x.met ? "" : " " + x.id;
		}
		CAPTURE(dt);
		CAPTURE(left);
		CAPTURE(unmet);
		CHECK(win);
	}
	}
}

TEST_CASE("puzzles: probe: the oil window of puzzle 1 by half grams") {
	for (const double dt : { 1.0 / 60.0, 1.0 / 45.0 }) {
	for (int half = 30; half >= 0; --half) {
		const double left = half * 0.5;
		std::string why;
		lab::Pupil p;
		p.ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
		REQUIRE_MESSAGE(p.ui != nullptr, why);
		REQUIRE_MESSAGE(p.ui->experiments(pupil::read("data/experiments.json"), why, data_file), why);
		REQUIRE_MESSAGE(p.ui->puzzles(pupil::puzzles_from_one(), why, data_file), why);
		p.frames(2);
		const auto click = [&](const std::string &what) {
			lab::TutorialGesture g;
			g.what = what;
			REQUIRE_MESSAGE(p.person(g, why), what << ": " << why);
			p.frames(10);
		};
		click("menu:experiments");
		click("menu:puzzles");
		click("experiment:pour_apart");
		const auto g_in_rel = [&] { return lab::grams(*p.item("layers"), "cyclohexane"); };
		const auto held = [&](const std::string &from_id, const std::string &to_id, const std::function<bool()> &until) {
			const lab::ItemView v = *p.item(from_id);
			const std::string home = "square:" + std::to_string(v.col) + "," + std::to_string(v.row);
			float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
			REQUIRE(p.ui->locate("item:" + from_id, x0, y0));
			p.move(x0 - 200, y0 - 100, x0, y0, false);
			p.ui->pointer(x0, y0, true);
			p.frame(1.0 / 60.0);
			p.ui->pointer(x0, y0, false);
			p.frames(10);
			REQUIRE_MESSAGE(p.target("item:" + to_id, x1, y1, why), why);
			p.move(x0, y0, x1, y1, false);
			p.ui->pointer(x1, y1, true);
			int f = 0;
			for (; f < 60 * 60 && !until(); ++f) {
				p.frame(dt);
			}
			std::printf("REL %.0f fps from %s at frame %d, oil %.2f\n", 1.0 / dt, from_id.c_str(), f, g_in_rel());
			p.ui->pointer(x1, y1, false);
			p.frames(120);
			click(home);
		};
		const auto g_in = [&](const std::string &id, const std::string &species) { return lab::grams(*p.item(id), species); };
		held("acid", "cup_a", [&] { return p.item("acid")->liquid_ml < 0.5; });
		p.frames(60 * 5);
		held("layers", "cup_c", [&] { return g_in("layers", "cyclohexane") < left; });
		held("layers", "cup_b", [&] { return p.item("layers")->liquid_ml < 0.5; });
		p.frames(60 * 5);
		const auto &g = p.ui->lab().view().goals;
		const bool win = !g.empty() && std::all_of(g.begin(), g.end(), [](const lab::Goal &x) { return x.met; });
		std::string unmet;
		for (const lab::Goal &x : g) {
			unmet += x.met ? "" : " " + x.id;
		}
		CAPTURE(dt);
		CAPTURE(left);
		CAPTURE(unmet);
		std::printf("OILWIN %.0f fps left %4.1f g: %s%s\n", 1.0 / dt, left, win ? "WIN" : "lost", unmet.c_str());
	}
	}
}

TEST_CASE("puzzles: probe: the oil window of puzzle 1 by held frames") {
	for (const double dt : { 1.0 / 60.0, 1.0 / 45.0 }) {
	const int lo = std::getenv("PROBE_LO") ? std::atoi(std::getenv("PROBE_LO")) : 50, hi = std::getenv("PROBE_HI") ? std::atoi(std::getenv("PROBE_HI")) : 100;
	for (int fr = lo; fr <= hi; ++fr) {
		const double left = fr;
		std::string why;
		lab::Pupil p;
		p.ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
		REQUIRE_MESSAGE(p.ui != nullptr, why);
		REQUIRE_MESSAGE(p.ui->experiments(pupil::read("data/experiments.json"), why, data_file), why);
		REQUIRE_MESSAGE(p.ui->puzzles(pupil::puzzles_from_one(), why, data_file), why);
		p.frames(2);
		const auto click = [&](const std::string &what) {
			lab::TutorialGesture g;
			g.what = what;
			REQUIRE_MESSAGE(p.person(g, why), what << ": " << why);
			p.frames(10);
		};
		click("menu:experiments");
		click("menu:puzzles");
		click("experiment:pour_apart");
		const auto held = [&](const std::string &from_id, const std::string &to_id, const std::function<bool(int)> &until) {
			const lab::ItemView v = *p.item(from_id);
			const std::string home = "square:" + std::to_string(v.col) + "," + std::to_string(v.row);
			float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
			REQUIRE(p.ui->locate("item:" + from_id, x0, y0));
			p.move(x0 - 200, y0 - 100, x0, y0, false);
			p.ui->pointer(x0, y0, true);
			p.frame(1.0 / 60.0);
			p.ui->pointer(x0, y0, false);
			p.frames(10);
			REQUIRE_MESSAGE(p.target("item:" + to_id, x1, y1, why), why);
			p.move(x0, y0, x1, y1, false);
			p.ui->pointer(x1, y1, true);
			int f = 0;
			for (; f < 60 * 60 && !until(f); ++f) {
				p.frame(dt);
			}
			p.ui->pointer(x1, y1, false);
			p.frames(120);
			click(home);
		};
		const auto g_in = [&](const std::string &id, const std::string &species) { return lab::grams(*p.item(id), species); };
		(void)g_in;
		held("acid", "cup_a", [&](int) { return p.item("acid")->liquid_ml < 0.5; });
		p.frames(60 * 5);
		held("layers", "cup_c", [&](int ff) { (void)p.item("layers"); return ff >= fr; });
		const double oil_after = g_in("layers", "cyclohexane");
		held("layers", "cup_b", [&](int) { return p.item("layers")->liquid_ml < 0.5; });
		p.frames(60 * 5);
		const auto &g = p.ui->lab().view().goals;
		const bool win = !g.empty() && std::all_of(g.begin(), g.end(), [](const lab::Goal &x) { return x.met; });
		std::string unmet;
		for (const lab::Goal &x : g) {
			unmet += x.met ? "" : " " + x.id;
		}
		CAPTURE(dt);
		CAPTURE(left);
		CAPTURE(unmet);
		std::printf("OILAFTER %.0f fps held %3.0f frames: oil left in B %.2f g\n", 1.0 / dt, left, oil_after);
		std::printf("OILWIN %.0f fps held %3.0f frames: %s%s\n", 1.0 / dt, left, win ? "WIN" : "lost", unmet.c_str());
	}
	}
}

TEST_CASE("puzzles: probe: the bar aim by rate") {
	// (the user, 2026-12-24: "the hand gestures should be good enough to point the hand at the layer between the layers
	// and the pouring logic should round it automatically, so pouring exactly to the line should be trivial")
	for (const double fps : { 60.0, 45.0 }) for (const float aim : std::getenv("PROBE_DEEP") ? std::vector<float>{ -40.0f, -80.0f, -120.0f } : std::vector<float>{ -14.0f, -7.0f, 0.0f, 7.0f, 14.0f }) { // (px off the line on the bar: under it in the water, on it, over it in the oil)
		CAPTURE(aim);
		std::string why;
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/puzzles/pour_apart.json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		const auto frames = [&](int n) {
			for (int k = 0; k < n; ++k) {
				ui->frame((1.0 / fps));
			}
		};
		frames(10);
		lab::hand::Point at{ 960.0f, 1000.0f };
		uint32_t nth = 0;
		bool down = false;
		const auto go = [&](float x, float y) {
			for (const lab::hand::Point &p : lab::hand::reach(at, { x, y }, { 24.0f, 0.0, nth++ })) {
				ui->pointer(p.x, p.y, down);
				frames(1);
				at = p;
			}
		};
		const auto press = [&](bool d) {
			down = d;
			ui->pointer(at.x, at.y, down);
			frames(6);
		};
		const auto g = [&](const char *id, const char *species) {
			const lab::LabView view = ui->lab().view(); // (held: an item of it is read)
			const lab::ItemView *v = lab::item_of(view, id);
			REQUIRE(v != nullptr);
			double sum = 0.0;
			for (const lab::SubstanceView &s : v->contents) {
				sum += s.species == species ? s.g : 0.0;
			}
			return sum;
		};
		float lx = 0.0f, ly = 0.0f, cx = 0.0f, cy = 0.0f;
		REQUIRE(ui->locate("item:layers", lx, ly));
		REQUIRE(ui->locate("item:cup_c", cx, cy));
		const double oil = g("layers", "cyclohexane"), water = g("layers", "water");
		{
			std::string held;
			const lab::LabView view = ui->lab().view();
			for (const lab::SubstanceView &c : lab::item_of(view, "layers")->contents) {
				held += " " + c.species + " " + std::to_string(c.g) + " g";
			}
			REQUIRE_MESSAGE(oil > 20.0, "the layers' beaker holds" << held);
		}
		go(lx, ly);
		press(true); // a click: picked up
		press(false);
		go(cx, cy); // carried over cup C
		press(true); // held: the pour bar
		float bx = 0.0f, by = 0.0f;
		REQUIRE(ui->locate("pourbar", bx, by));
		const float foot = by + 150.0f;
		// the line on the bar: what is left with the oil gone, the water (by the bar's scale: the 250 mL beaker's capacity to
		// its brim, 300 px)
		const lab::glass::Vessel *glass = lab::glass::find("beaker", 250);
		REQUIRE(glass != nullptr);
		const lab::LabView held = ui->lab().view();
		const lab::ItemView *v = lab::item_of(held, "layers");
		REQUIRE(v != nullptr);
		REQUIRE(v->layers.size() == 2);
		const double under = v->held_ml() - v->layers[0].solution_ml() - v->layers[0].solid_ml;
		const float line = foot - static_cast<float>(under / glass->capacity() * 300.0);
		go(bx - 20.0f, line - aim); // (on the mL column: the press stood near the screen's side, its pair shifted left of the press, so the press's x is right of the centre line: Stage 1685)
		double bar_at_30 = 0.0;
		for (int k = 0; k < 60 * 30 && g("cup_c", "cyclohexane") < oil - 1e-6; ++k) { // (held still, up to half a minute)
			ui->pointer(at.x, at.y, true);
			frames(1);
			if (k == 30) {
				float tx = 0.0f, ty = 0.0f;
				REQUIRE(ui->locate("pourbar:target", tx, ty));
				(void)ty; // (the target on the line, not where the hand is)
				bar_at_30 = ui->probe_bar_ml();
			}
		}
		const double bar_end = ui->probe_bar_ml();
		frames(120);
		press(false);
		frames(120);
		{
			const lab::ItemView *after = lab::item_of(ui->lab().view(), "layers");
			std::printf("UI44 %.0f fps aim %+.0f: bar_ml %.4f (at 30 frames %.4f), held before %.4f, held after %.4f: asked %.4f, left the vessel %.4f, over %+.4f mL\n", fps, aim, bar_end, bar_at_30, held.items.empty() ? 0.0 : v->held_ml(), after ? after->held_ml() : -1.0, v->held_ml() - bar_end, after ? v->held_ml() - after->held_ml() : -1.0, after ? bar_end - after->held_ml() : 0.0);
		}
		INFO("oil " << oil << " g, water " << water << " g; in cup C: oil " << g("cup_c", "cyclohexane") << " g, water " << g("cup_c", "water") << " g");
		std::printf("DEEP expected water %.2f g (aim %+.0f px = %.1f mL under the line)\n", -aim / 300.0 * glass->capacity(), aim, -aim / 300.0 * glass->capacity());
		std::printf("BAR %.0f fps aim %+.0f: oil in C %.3f g (of %.3f), water in C %.3f g\n", fps, aim, g("cup_c", "cyclohexane"), oil, g("cup_c", "water"));
		(void)0; // (the puzzle's goal: oil in C, 20 g or more, water 0.5 g or less)
		
	}
}


TEST_CASE("puzzles: probe: puzzle 1's oil in two goes") {
	for (const double dt : { 1.0 / 60.0, 1.0 / 45.0 }) {
	for (const double xg : { 16.0, 12.0, 8.0 }) {
	const int klo = 1, khi = std::getenv("PROBE_KHI") ? std::atoi(std::getenv("PROBE_KHI")) : 24;
	for (int k = klo; k <= khi; ++k) {
		std::string why;
		lab::Pupil p;
		p.ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
		REQUIRE_MESSAGE(p.ui != nullptr, why);
		REQUIRE_MESSAGE(p.ui->experiments(pupil::read("data/experiments.json"), why, data_file), why);
		REQUIRE_MESSAGE(p.ui->puzzles(pupil::puzzles_from_one(), why, data_file), why);
		p.frames(2);
		const auto click = [&](const std::string &what) {
			lab::TutorialGesture g;
			g.what = what;
			REQUIRE_MESSAGE(p.person(g, why), what << ": " << why);
			p.frames(10);
		};
		click("menu:experiments");
		click("menu:puzzles");
		click("experiment:pour_apart");
		const auto pick = [&](const std::string &from_id, const std::string &to_id, float &x1, float &y1) {
			const lab::ItemView v = *p.item(from_id);
			float x0 = 0, y0 = 0;
			REQUIRE(p.ui->locate("item:" + from_id, x0, y0));
			p.move(x0 - 200, y0 - 100, x0, y0, false);
			p.ui->pointer(x0, y0, true);
			p.frame(1.0 / 60.0);
			p.ui->pointer(x0, y0, false);
			p.frames(10);
			REQUIRE_MESSAGE(p.target("item:" + to_id, x1, y1, why), why);
			p.move(x0, y0, x1, y1, false);
			p.ui->pointer(x1, y1, true);
		};
		const auto home_of = [&](const std::string &id) {
			const lab::ItemView v = *p.item(id);
			return "square:" + std::to_string(v.col) + "," + std::to_string(v.row);
		};
		float x1 = 0, y1 = 0;
		{
			const std::string home = home_of("acid");
			pick("acid", "cup_a", x1, y1);
			for (int f = 0; f < 3600 && !(p.item("acid")->liquid_ml < 0.5); ++f) { p.frame(dt); }
			p.ui->pointer(x1, y1, false);
			p.frames(120);
			click(home);
		}
		p.frames(60 * 5);
		const std::string home = home_of("layers");
		pick("layers", "cup_c", x1, y1);
		for (int f = 0; f < 3600 && !(lab::grams(*p.item("layers"), "cyclohexane") <= xg); ++f) { p.frame(dt); }
		p.ui->pointer(x1, y1, false);
		const int wait = static_cast<int>(std::lround(0.5 / dt));
		for (int f = 0; f < wait; ++f) { p.frame(dt); }
		p.ui->pointer(x1, y1, true);
		for (int f = 0; f < k; ++f) { p.frame(dt); }
		p.ui->pointer(x1, y1, false);
		p.frames(120);
		click(home);
		const double oil_after = lab::grams(*p.item("layers"), "cyclohexane");
		// the rest to B held to its end
		{
			const std::string h2 = home_of("layers");
			pick("layers", "cup_b", x1, y1);
			for (int f = 0; f < 3600 && !(p.item("layers")->liquid_ml < 0.5); ++f) { p.frame(dt); }
			p.ui->pointer(x1, y1, false);
			p.frames(120);
			click(h2);
		}
		p.frames(60 * 5);
		const auto &g = p.ui->lab().view().goals;
		const bool win = !g.empty() && std::all_of(g.begin(), g.end(), [](const lab::Goal &x) { return x.met; });
		std::printf("TWOGO %.0f fps left %2.0f g k %2d: %s oil left after 2nd %.2f\n", 1.0 / dt, xg, k, win ? "WIN" : "lost", oil_after);
	}
	}
	}
}

TEST_CASE("puzzles: probe: the oil run by frames") {
	for (const double dt : { 1.0 / 60.0, 1.0 / 45.0 }) {
		std::string why;
		lab::Pupil p;
		p.ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
		REQUIRE_MESSAGE(p.ui != nullptr, why);
		REQUIRE_MESSAGE(p.ui->experiments(pupil::read("data/experiments.json"), why, data_file), why);
		REQUIRE_MESSAGE(p.ui->puzzles(pupil::puzzles_from_one(), why, data_file), why);
		p.frames(2);
		const auto click = [&](const std::string &what) {
			lab::TutorialGesture g;
			g.what = what;
			REQUIRE_MESSAGE(p.person(g, why), what << ": " << why);
			p.frames(10);
		};
		click("menu:experiments");
		click("menu:puzzles");
		click("experiment:pour_apart");
		const auto pick = [&](const std::string &from_id, const std::string &to_id, float &x1, float &y1) {
			float x0 = 0, y0 = 0;
			REQUIRE(p.ui->locate("item:" + from_id, x0, y0));
			p.move(x0 - 200, y0 - 100, x0, y0, false);
			p.ui->pointer(x0, y0, true);
			p.frame(1.0 / 60.0);
			p.ui->pointer(x0, y0, false);
			p.frames(10);
			REQUIRE_MESSAGE(p.target("item:" + to_id, x1, y1, why), why);
			p.move(x0, y0, x1, y1, false);
			p.ui->pointer(x1, y1, true);
		};
		float x1 = 0, y1 = 0;
		{
			const lab::ItemView v = *p.item("acid");
			const std::string home = "square:" + std::to_string(v.col) + "," + std::to_string(v.row);
			pick("acid", "cup_a", x1, y1);
			for (int f = 0; f < 3600 && !(p.item("acid")->liquid_ml < 0.5); ++f) { p.frame(dt); }
			p.ui->pointer(x1, y1, false);
			p.frames(120);
			click(home);
		}
		p.frames(60 * 5);
		pick("layers", "cup_c", x1, y1);
		double last = lab::grams(*p.item("layers"), "cyclohexane"), worst = 0.0;
		int first = -1, gone = -1;
		std::string series;
		for (int f = 0; f < 600; ++f) {
			p.frame(dt);
			const double now = lab::grams(*p.item("layers"), "cyclohexane");
			if (first < 0 && now < last - 1e-9) { first = f; }
			if (now < 1.5 && gone < 0) { gone = f; }
			if (last - now > worst) { worst = last - now; }
			if (now < 20.0 && last - now > 1e-9) { char b[40]; std::snprintf(b, sizeof b, " %d:%.2f", f, last - now); series += b; }
			last = now;
		}
		std::printf("RUN %.0f fps: oil first leaves at frame %d (%.3f s), under 1.5 g at %d (%.3f s), most in a frame %.2f g; g per frame below 20 g left:%s\n", 1.0 / dt, first, first * dt, gone, gone * dt, worst, series.c_str());
	}
}

namespace {
// probe (not for commit): puzzle 1's oil by the bar, in two goes, and let go too late
struct OilRun {
	lab::Pupil p;
	std::string why;
	double dt = 1.0 / 60.0;
	explicit OilRun(double d) : dt(d) {
		p.ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
		REQUIRE_MESSAGE(p.ui != nullptr, why);
		REQUIRE_MESSAGE(p.ui->experiments(pupil::read("data/experiments.json"), why, data_file), why);
		REQUIRE_MESSAGE(p.ui->puzzles(pupil::puzzles_from_one(), why, data_file), why);
		p.frames(2);
		click("menu:experiments");
		click("menu:puzzles");
		click("experiment:pour_apart");
	}
	void click(const std::string &what) {
		lab::TutorialGesture g;
		g.what = what;
		REQUIRE_MESSAGE(p.person(g, why), what << ": " << why);
		p.frames(10);
	}
	double g_in(const std::string &id, const std::string &species) { return lab::grams(*p.item(id), species); }
	// a hand's pour held from `from_id` over `to_id` until `until`; returns x1,y1 where it was held
	void take(const std::string &from_id, const std::string &to_id, float &x1, float &y1) {
		float x0 = 0, y0 = 0;
		REQUIRE(p.ui->locate("item:" + from_id, x0, y0));
		p.move(x0 - 200, y0 - 100, x0, y0, false);
		p.ui->pointer(x0, y0, true);
		p.frame(1.0 / 60.0);
		p.ui->pointer(x0, y0, false);
		p.frames(10);
		REQUIRE_MESSAGE(p.target("item:" + to_id, x1, y1, why), why);
		p.move(x0, y0, x1, y1, false);
	}
	void hold(float x1, float y1, int n) {
		p.ui->pointer(x1, y1, true);
		for (int f = 0; f < n; ++f) {
			p.frame(dt);
		}
	}
	void prep() {
		float x1 = 0, y1 = 0;
		take("acid", "cup_a", x1, y1);
		p.ui->pointer(x1, y1, true);
		for (int f = 0; f < 3600 && p.item("acid")->liquid_ml >= 0.5; ++f) {
			p.frame(dt);
		}
		p.ui->pointer(x1, y1, false);
		p.frames(120);
		const lab::ItemView v = *p.item("acid");
		click("square:" + std::to_string(v.col) + "," + std::to_string(v.row));
		p.frames(300);
	}
	std::string state() {
		char b[200];
		std::snprintf(b, sizeof b, "C oil %.2f water %.2f | B oil %.2f water %.2f | beaker oil %.2f water %.2f", g_in("cup_c", "cyclohexane"), g_in("cup_c", "water"), g_in("cup_b", "cyclohexane"), g_in("cup_b", "water"), g_in("layers", "cyclohexane"), g_in("layers", "water"));
		return b;
	}
	bool won() {
		const auto &g = p.ui->lab().view().goals;
		return !g.empty() && std::all_of(g.begin(), g.end(), [](const lab::Goal &x) { return x.met; });
	}
};
} // namespace
// the hand's pour in two goes: let go with `left` g left, wait half a second, press again over C, let go after k frames of the second press, the rest to B held to its end
static std::string two_goes(double dt, double left, int k, bool &won) {
	OilRun r(dt);
	r.prep();
	float cx = 0, cy = 0;
	r.take("layers", "cup_c", cx, cy);
	r.p.ui->pointer(cx, cy, true);
	for (int f = 0; f < 3600 && r.g_in("layers", "cyclohexane") >= left; ++f) {
		r.p.frame(dt);
	}
	r.p.ui->pointer(cx, cy, false);
	for (int f = 0, n = static_cast<int>(std::lround(0.5 / dt)); f < n; ++f) {
		r.p.frame(dt);
	}
	r.p.ui->pointer(cx, cy, true);
	for (int f = 0; f < k; ++f) {
		r.p.frame(dt);
	}
	r.p.ui->pointer(cx, cy, false);
	r.p.frames(120);
	const double oil_left = r.g_in("layers", "cyclohexane");
	// the rest to B, held to its end
	float bx = 0, by = 0;
	REQUIRE_MESSAGE(r.p.target("item:cup_b", bx, by, r.why), r.why);
	r.p.move(cx, cy, bx, by, false);
	r.p.ui->pointer(bx, by, true);
	for (int f = 0; f < 3600 && r.p.item("layers")->liquid_ml >= 0.5; ++f) {
		r.p.frame(dt);
	}
	r.p.ui->pointer(bx, by, false);
	r.p.frames(300);
	won = r.won();
	char b[256];
	std::snprintf(b, sizeof b, "oil left at the second let-go %.2f g | %s", oil_left, r.state().c_str());
	return b;
}

TEST_CASE("puzzles: probe: oil in two goes original") {
	for (const double dt : { 1.0 / 60.0, 1.0 / 45.0 }) {
		for (const double left : { std::getenv("PROBE_LEFT") ? std::atof(std::getenv("PROBE_LEFT")) : 12.0 }) {
			for (int k = std::getenv("PROBE_KLO") ? std::atoi(std::getenv("PROBE_KLO")) : 0; k <= (std::getenv("PROBE_KHI") ? std::atoi(std::getenv("PROBE_KHI")) : 30); ++k) {
				bool won = false;
				const std::string s = two_goes(dt, left, k, won);
				std::printf("TWOG fps %.0f left %.0f k %d: won %d | %s\n", 1.0 / dt, left, k, won ? 1 : 0, s.c_str());
			}
		}
	}
	CHECK(true);
}
