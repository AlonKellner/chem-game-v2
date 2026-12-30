// Undo and redo (GAME_SPEC §13.1 "Undo", Stage 1436, docs/TDD_1436_UNDO_REDO.md; the user, 2026-12-25: "ctrl-z jump to
// last action, which goes back in the action sequence, not really time ... it can revert a reset, or revert a reverse
// time setting, or revert placing a beaker. It just reverts the last action"). Ctrl+Z (KeyUndo) places the lab as it was
// before the last action; Ctrl+Shift+Z (KeyRedo) the action again; a new action after an undo drops what could be redone.
// Puzzle's three: a secret holds through an undo (the same Limits), a solve is kept (chem-progress, not the lab), and the
// journal replays an undo exactly (D9). Every gesture is a person's: a hand gliding a frame at a time (lab::hand::reach).
#include "lab/a11y.hpp"
#include "lab/conditions.hpp"
#include "lab/hand.hpp"
#include "lab/journal.hpp"
#include "lab/lab.hpp"
#include "lab/limits.hpp"
#include "lab/schema.hpp"
#include "lab/screen_replay.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <functional>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::optional<std::string> data_file(const std::string &path) {
	return pupil::read("data/" + path);
}

// the game's catalogues, as a host gives them: the experiments and the puzzles (puzzle_list, chem-progress)
void catalogued(lab::Ui &ui) {
	std::string why;
	REQUIRE_MESSAGE(ui.experiments(pupil::read("data/experiments.json"), why, data_file), why);
	REQUIRE_MESSAGE(ui.puzzles(pupil::read("data/puzzles.json"), why, data_file), why);
}

std::string lower(std::string s) {
	std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
	return s;
}

bool has(const std::string &text, const std::string &part) {
	return lower(text).find(lower(part)) != std::string::npos;
}

// A person at the screen: a hand that glides a frame at a time, its button pressed and let go where it is; `each_frame`
// is asked of every frame it is given (a check that must hold throughout)
struct Person {
	std::unique_ptr<lab::Ui> ui;
	lab::hand::Point at{ 960.0f, 1000.0f };
	uint32_t nth = 0;
	bool down = false;
	std::function<void(lab::Ui &)> each_frame;

	explicit Person(std::unique_ptr<lab::Ui> u) : ui(std::move(u)) { frames(10); }

	void frames(int n) {
		for (int k = 0; k < n; ++k) {
			ui->frame(lab::hand::FRAME_S);
			if (each_frame) {
				each_frame(*ui);
			}
		}
	}
	void go(float x, float y) {
		for (const lab::hand::Point &p : lab::hand::reach(at, { x, y }, { 24.0f, 0.0, nth++ })) {
			ui->pointer(p.x, p.y, down);
			frames(1);
			at = p;
		}
	}
	void to(const std::string &what) {
		float x = 0.0f, y = 0.0f;
		REQUIRE_MESSAGE(reach::locate(*ui, what, x, y), "not on the screen: " << what << " (" << ui->message() << ")");
		go(x, y);
	}
	void press(bool d, int mods = 0) {
		down = d;
		ui->pointer(at.x, at.y, down, mods);
		frames(6);
	}
	void click(const std::string &what, int mods = 0) {
		to(what);
		press(true, mods);
		press(false, mods);
	}
	// a key as a person types it: a frame or two after it, as a hand lifts from the keyboard
	void key(lab::Ui::Key k, uint32_t codepoint = 0) {
		ui->key(k, codepoint);
		frames(2);
	}
	void type(const std::string &text) {
		for (const char c : text) {
			key(lab::Ui::KeyText, static_cast<uint32_t>(c));
		}
	}
	// `from` pressed, carried with the button held, and let go over `to` (a drop: a square, or a vessel's pour panel)
	void carry(const std::string &from, float tx, float ty) {
		to(from);
		press(true);
		go(tx, ty);
		frames(8);
		press(false);
		frames(24);
	}
	void carry(const std::string &from, const std::string &onto) {
		float x = 0.0f, y = 0.0f;
		REQUIRE_MESSAGE(reach::locate(*ui, onto, x, y), "not on the screen: " << onto);
		carry(from, x, y);
	}
	// a pour by the pour panel: `from` carried onto `to`, then the amount typed and Enter (mL; "" the panel's own amount,
	// its "pour" pressed)
	void pour(const std::string &from, const std::string &onto, const std::string &ml = {}) {
		carry("item:" + from, "item:" + onto);
		float px = 0.0f, py = 0.0f;
		REQUIRE_MESSAGE(ui->locate("panel:pour", px, py), "no pour panel over " << onto << ": " << ui->message());
		if (ml.empty()) {
			click("panel:pour");
		} else {
			type(ml);
			key(lab::Ui::KeyEnter);
		}
		frames(60 * 10); // (what it poured settled, the drops off its lip)
	}
	lab::ItemView item(const std::string &id) {
		const lab::LabView view = ui->lab().view(); // (held: an item of it is read)
		const lab::ItemView *v = lab::item_of(view, id);
		REQUIRE_MESSAGE(v != nullptr, id);
		return *v;
	}
	double g_of(const std::string &id, const std::string &species) {
		double sum = 0.0;
		for (const lab::SubstanceView &s : item(id).contents) {
			sum += s.species == species && !s.wall ? s.g : 0.0;
		}
		return sum;
	}
	bool goals_met() {
		const auto &g = ui->lab().view().goals;
		return !g.empty() && std::all_of(g.begin(), g.end(), [](const lab::Goal &x) { return x.met; });
	}
	// a free square of the bench, well away from (ax, ay) and from every item: the on-screen bare square farthest from them
	void free_square(float ax, float ay, float &tx, float &ty) {
		std::vector<std::pair<float, float>> others;
		for (const lab::ItemView &it : ui->lab().view().items) {
			float ix = 0.0f, iy = 0.0f;
			if (ui->locate("item:" + it.id, ix, iy)) {
				others.emplace_back(ix, iy);
			}
		}
		float best = 0.0f;
		for (int r = 40; r >= 2; r -= 2) {
			for (int c = 2; c <= 60; c += 2) {
				const std::string name = "square:" + std::to_string(c) + "," + std::to_string(r);
				float x = 0.0f, y = 0.0f;
				if (!ui->locate(name, x, y) || ui->name_at(x, y) != name || x < 150.0f || x > 1770.0f || y < 150.0f || y > 930.0f || std::hypot(x - ax, y - ay) < 200.0f) {
					continue;
				}
				float near = 1e9f;
				for (const std::pair<float, float> &o : others) {
					near = std::min(near, static_cast<float>(std::hypot(x - o.first, y - o.second)));
				}
				if (near > best) {
					best = near;
					tx = x;
					ty = y;
				}
			}
		}
		REQUIRE_MESSAGE(best > 150.0f, "no free square on the bench");
	}
	// `id` carried to a free square away from where it stands; where it was put
	std::pair<int, int> place_elsewhere(const std::string &id) {
		float ax = 0.0f, ay = 0.0f, tx = 0.0f, ty = 0.0f;
		REQUIRE(ui->locate("item:" + id, ax, ay));
		free_square(ax, ay, tx, ty);
		carry("item:" + id, tx, ty);
		const lab::ItemView v = item(id);
		CHECK(v.place == "bench");
		return { v.col, v.row };
	}
};

std::pair<int, int> square_of(const lab::ItemView &v) {
	return { v.col, v.row };
}

bool solved_pour_apart(const lab::Ui &ui) { // (the journey's first is not puzzle 1 any more)
	for (const lab::PuzzleView &v : ui.puzzle_list()) {
		if (v.id == "pour_apart") {
			return v.solved;
		}
	}
	FAIL("no pour_apart in the list");
	return false;
}

std::unique_ptr<lab::Ui> bench(const std::string &file) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read(file), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	return ui;
}

// the screen as a host opens it, the catalogues given, and a puzzle chosen from the list
std::unique_ptr<lab::Ui> puzzle_screen(const std::string &id, bool record = false) {
	std::unique_ptr<lab::Ui> ui = bench("data/benches/lab.json");
	catalogued(*ui);
	if (record) {
		ui->record("test"); // (before the puzzle is chosen: its lab's opening is in the journal)
	}
	float x = 0.0f, y = 0.0f; // (as test_puzzle_help's: the list opened, the puzzles' tab where the row is not in it)
	REQUIRE(ui->press("menu:experiments"));
	ui->frame(lab::hand::FRAME_S);
	if (!ui->locate("experiment:" + id, x, y)) {
		REQUIRE(ui->press("menu:puzzles"));
		ui->frame(lab::hand::FRAME_S);
	}
	REQUIRE(ui->press("experiment:" + id));
	ui->frame(lab::hand::FRAME_S);
	return ui;
}

// What a secret vessel keeps (GAME_SPEC §13.10, Stage 1402: puzzle 18's rules) is kept by every word the screen tells of
// it now: its own element, and the readout's rows while it is the one chosen. "" where it holds; else what was told.
std::string secrets_told(lab::Ui &ui) {
	const lab::LabView view = ui.lab().view();
	if (!view.secret) {
		return {};
	}
	const std::vector<lab::a11y::Element> tree = ui.elements();
	const std::string chosen = ui.selected();
	for (const lab::ItemView &v : view.items) {
		if (v.kind != "vessel") {
			continue;
		}
		std::vector<std::string> words; // what is told of it
		for (const lab::a11y::Element &e : tree) {
			if (e.name == "item:" + v.id || (e.name == "readout:rows" && chosen == v.id)) {
				words.push_back(e.label + " " + e.value);
			}
		}
		for (const std::string &w : words) {
			if (view.limits.hides(v.id, "contents")) {
				for (const lab::SubstanceView &s : v.contents) {
					if (!s.wall && s.phase == 's' && has(w, s.species)) {
						return v.id + " told what it holds (" + s.species + "): " + w;
					}
				}
			}
			if (view.limits.hides(v.id, "volume") && has(w, "mL solids and liquids")) {
				return v.id + " told its room: " + w;
			}
			if (view.limits.hides(v.id, "mass") && has(w, "g in it")) {
				return v.id + " told its weight: " + w;
			}
		}
	}
	return {};
}

// the journal's lines that are records, read
std::vector<nlohmann::json> records_of(const std::string &journal) {
	std::vector<nlohmann::json> out;
	std::istringstream in(journal);
	for (std::string line; std::getline(in, line);) {
		if (!line.empty()) {
			const nlohmann::json j = nlohmann::json::parse(line, nullptr, false);
			if (!j.is_discarded() && j.contains("r")) {
				out.push_back(j);
			}
		}
	}
	return out;
}

} // namespace

TEST_CASE("undo: a beaker put elsewhere is undone and redone by the keys, back and forth; a reset is undone; a new action after an undo leaves nothing to redo (Stage 1436)") {
	Person p(bench("data/puzzles/pour_apart.json"));
	const std::pair<int, int> first = square_of(p.item("acid"));
	const std::pair<int, int> cup_b = square_of(p.item("cup_b"));

	p.key(lab::Ui::KeyUndo); // nothing done yet: nothing to undo, nothing moves
	CHECK(square_of(p.item("acid")) == first);
	CHECK_MESSAGE(has(p.ui->message(), "nothing to undo"), p.ui->message());

	const std::pair<int, int> moved = p.place_elsewhere("acid");
	REQUIRE(moved != first);

	p.key(lab::Ui::KeyUndo);
	p.frames(30);
	CHECK(square_of(p.item("acid")) == first);
	CHECK_MESSAGE(has(p.ui->message(), "undone"), p.ui->message());
	p.key(lab::Ui::KeyRedo);
	p.frames(30);
	CHECK(square_of(p.item("acid")) == moved);
	CHECK_MESSAGE(has(p.ui->message(), "redone"), p.ui->message());
	p.key(lab::Ui::KeyUndo);
	p.frames(30);
	CHECK(square_of(p.item("acid")) == first);
	p.key(lab::Ui::KeyRedo);
	p.frames(30);
	CHECK(square_of(p.item("acid")) == moved);

	p.to("clock"); // (Stage 779: the reset is in the clock's menu, opened by the hand over its pill)
	p.frames(40);
	p.click("reset"); // the bench fresh: the beaker where it began
	p.frames(30);
	REQUIRE(square_of(p.item("acid")) == first);
	p.key(lab::Ui::KeyUndo); // the reset undone: the beaker where it was put
	p.frames(30);
	CHECK(square_of(p.item("acid")) == moved);

	const std::pair<int, int> again = p.place_elsewhere("cup_b");
	REQUIRE_MESSAGE(again != cup_b, p.ui->message());
	p.key(lab::Ui::KeyRedo);
	p.frames(30);
	CHECK(square_of(p.item("cup_b")) == again);
	CHECK(square_of(p.item("acid")) == moved);
	CHECK_MESSAGE(has(p.ui->message(), "nothing to redo"), p.ui->message());
	p.key(lab::Ui::KeyUndo); // what is undone now is the new action
	p.frames(30);
	CHECK(square_of(p.item("cup_b")) == cup_b);
	CHECK(square_of(p.item("acid")) == moved);
}

TEST_CASE("undo: puzzle 18's lump tipped into the glass and undone: at every frame no secret vessel tells what its rules keep, and the bench's limits are its own (Stage 1436, Puzzle's first)") {
	Person p(bench("data/puzzles/heavier_for_size.json"));
	const lab::Limits limits = p.ui->lab().view().limits;
	REQUIRE(p.ui->lab().view().secret);
	std::string told;
	p.each_frame = [&](lab::Ui &ui) {
		if (told.empty()) {
			told = secrets_told(ui);
		}
	};
	const double al = p.g_of("lump_3", "aluminium");
	REQUIRE(al > 1.0);

	// the lump taken up, and the glass's menu by the right button over it: its tip
	p.click("item:lump_3");
	p.click("item:cylinder", lab::Ui::ModRight);
	std::string tip;
	for (const lab::a11y::Element &e : p.ui->elements()) {
		if (tip.empty() && e.name.rfind("panel:tip:", 0) == 0) {
			tip = e.name;
		}
	}
	REQUIRE_MESSAGE(!tip.empty(), "no tip in the glass's menu: " << p.ui->message());
	p.click(tip);
	p.frames(60 * 5);
	REQUIRE(p.g_of("cylinder", "aluminium") > 0.9 * al);
	CHECK_MESSAGE(told.empty(), told);

	p.key(lab::Ui::KeyUndo);
	p.frames(120);
	CHECK(p.g_of("cylinder", "aluminium") == doctest::Approx(0.0));
	CHECK(p.g_of("lump_3", "aluminium") == doctest::Approx(al));
	CHECK(p.ui->lab().view().secret);
	CHECK(p.ui->lab().view().limits == limits);
	CHECK_MESSAGE(told.empty(), told);
	p.click("item:lump_3", lab::Ui::ModRight); // its details, read after the undo: its weight, never its room
	p.frames(20);
	CHECK_MESSAGE(told.empty(), told);
}

TEST_CASE("undo: puzzle 1 solved by its pours, the last pour undone: the goals unmet again, the puzzle still solved (Stage 1436, Puzzle's second)") {
	Person p(puzzle_screen("pour_apart"));
	REQUIRE_FALSE(solved_pour_apart(*p.ui));
	p.pour("acid", "cup_a");
	p.pour("layers", "cup_c", "28");
	p.pour("layers", "cup_b", "50");
	p.frames(60 * 30);
	REQUIRE_MESSAGE(p.goals_met(), "cup B " << p.g_of("cup_b", "water") << " g of water; cup C " << p.g_of("cup_c", "cyclohexane") << " g of oil");
	REQUIRE(solved_pour_apart(*p.ui));

	p.key(lab::Ui::KeyUndo);
	p.frames(60);
	CHECK_MESSAGE(has(p.ui->message(), "undone"), p.ui->message());
	CHECK(p.g_of("cup_b", "water") < 1.0); // the water back in its beaker
	CHECK_FALSE(p.goals_met());
	CHECK(solved_pour_apart(*p.ui)); // the solve is the player's: chem-progress, not the lab
}

TEST_CASE("undo: puzzle 1 with a wrong pour undone, then its right pours: the journal records the undo, and replays to the same lab, digest for digest (Stage 1436, Puzzle's third: D9)") {
	Person p(puzzle_screen("pour_apart", true));
	const double acid_water = p.g_of("acid", "water");
	p.pour("acid", "cup_b"); // the wrong cup
	REQUIRE(p.g_of("cup_b", "water") > 0.5 * acid_water);
	p.key(lab::Ui::KeyUndo);
	p.frames(60);
	CHECK(p.g_of("cup_b", "water") < 0.01); // the acid back in its beaker
	CHECK(p.g_of("acid", "water") == doctest::Approx(acid_water));
	p.pour("acid", "cup_a");
	p.pour("layers", "cup_c", "28");
	p.pour("layers", "cup_b", "50");
	p.frames(60 * 30);
	CHECK(p.goals_met());
	p.ui->mark_journal();
	const std::string journal = p.ui->take_journal();
	const std::string digest = p.ui->lab().digest();

	// the undo is in the journal as the lab placed where the last was (its save), and every record is one of its formats
	std::string why;
	bool undone = false;
	for (const nlohmann::json &r : records_of(journal)) {
		CHECK_MESSAGE(lab::schema::check(r.dump(), "chem-journal-record", why), why);
		undone = undone || (r.at("r") == "open" && r.value("why", "") == "undo");
	}
	CHECK(undone);

	// the screen's replay, from its inputs and frames (the Ctrl+Z among them), to every lab record and the same digest
	std::unique_ptr<lab::ScreenReplay> screen = lab::ScreenReplay::open(journal, why, catalogued);
	REQUIRE_MESSAGE(screen != nullptr, why);
	CHECK_MESSAGE(screen->verify(), "record " << screen->differs_at() << ": " << screen->difference());
	CHECK(screen->ui().lab().digest() == digest);
	// and the lab's replay, from its records alone (the undo's save loaded where it was placed)
	std::unique_ptr<lab::Replay> labs = lab::Replay::open(journal, why);
	REQUIRE_MESSAGE(labs != nullptr, why);
	CHECK_MESSAGE(labs->verify(), "record " << labs->differs_at() << ": " << labs->difference());
	REQUIRE(labs->lab() != nullptr);
	CHECK(labs->lab()->digest() == digest);
}

TEST_CASE("undo: U1, an undo followed by its redo gives the lab as it stood before the undo, digest and save; its self-test: the redo's lab corrupted (the undone lab given back) fires it (Stage 1436, GAME_SPEC §18 U1)") {
	Person p(bench("data/puzzles/pour_apart.json"));
	// (the keys straight, no frame between: the lab the redo gives back is the lab before the undo, whatever the clock does after)
	p.place_elsewhere("acid");
	const std::unique_ptr<lab::Lab> before = p.ui->lab().copy();
	p.ui->key(lab::Ui::KeyUndo);
	const std::unique_ptr<lab::Lab> undone = p.ui->lab().copy();
	p.ui->key(lab::Ui::KeyRedo);
	CHECK_MESSAGE(lab::check_u1(*before, p.ui->lab()).empty(), lab::check_u1(*before, p.ui->lab()));
	// the self-test: a redo that gave the undone lab back (its entry corrupted) is found
	const std::string fired = lab::check_u1(*before, *undone);
	CHECK(fired.rfind("UD1", 0) == 0);
}
