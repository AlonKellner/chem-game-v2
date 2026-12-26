// Stage 278 (GAME_SPEC §13.18, its third part; §18 D30): every drag a twin, every control a key, targets of 24 pixels
#include "lab/a11y.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>

#include <filesystem>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <memory>
#include <tuple>
#include <vector>

namespace {

// every bench the game ships
std::vector<std::string> benches() {
	std::vector<std::string> out;
	for (const auto &f : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + "/data/benches")) {
		if (f.path().extension() == ".json") {
			out.push_back("data/benches/" + f.path().filename().string());
		}
	}
	std::sort(out.begin(), out.end());
	return out;
}

// D30's targets: about every target's centre, a press anywhere in the 24-pixel square takes it, or something whose
// centre is nearer the press; each fault named once
std::string target_faults(const lab::Ui &ui, float least) {
	const std::vector<lab::Ui::PressTarget> targets = ui.press_targets();
	std::map<std::string, const lab::Ui::PressTarget *> by_name;
	for (const lab::Ui::PressTarget &t : targets) {
		by_name[t.name] = &t;
	}
	std::string out;
	for (const lab::Ui::PressTarget &t : targets) {
		for (const float dx : { -11.5f, -6.0f, 0.0f, 6.0f, 11.5f }) {
			bool fault = false;
			for (const float dy : { -11.5f, -6.0f, 0.0f, 6.0f, 11.5f }) {
				const float x = t.x + dx, y = t.y + dy;
				const std::string took = ui.press_takes(x, y, least);
				if (took == t.name) {
					continue;
				}
				const auto other = by_name.find(took);
				const float mine = dx * dx + dy * dy;
				if (other != by_name.end()) {
					const float ox = other->second->x - x, oy = other->second->y - y;
					if (ox * ox + oy * oy <= mine) {
						continue; // (a nearer centre's)
					}
				}
				out += t.name + " (" + std::to_string(static_cast<int>(t.x)) + ", " + std::to_string(static_cast<int>(t.y)) + ") at (" + std::to_string(static_cast<int>(dx)) + ", " + std::to_string(static_cast<int>(dy)) + "): " + (took.empty() ? std::string("nothing") : took) + "; ";
				fault = true;
				break;
			}
			if (fault) {
				break;
			}
		}
	}
	return out;
}

} // namespace

TEST_CASE("a11y twins: D30: on every bench, a press anywhere in the 24-pixel square about an item's or a handle's centre takes it, or something whose centre is nearer; its self-test: areas left at 12 pixels are found (Stage 278)") {
	int targets = 0;
	for (const std::string &bench : benches()) {
		std::string why;
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read(bench), why);
		const std::string opened = bench + ": " + why;
		REQUIRE_MESSAGE(ui != nullptr, opened);
		ui->frame(1.0 / 60.0);
		targets += static_cast<int>(ui->press_targets().size());
		const std::string faults = target_faults(*ui, 24.0f);
		const std::string said = bench + ": " + faults;
		CHECK_MESSAGE(faults.empty(), said);
	}
	CHECK(targets > 300);
	// the self-test: a bench of parts and their ports with every area at 12 pixels
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/battery.json"), why);
	REQUIRE(ui != nullptr);
	ui->frame(1.0 / 60.0);
	CHECK(!target_faults(*ui, 12.0f).empty());
}

namespace {

// a bench played to where a line is drawn: the lab's bench, its clock held; a monitor and an alarm out of the drawer,
// the flask set out; or the demo's bench, its condenser's outlet
struct Bench {
	lab::Pupil p;
	explicit Bench(const std::string &bench) {
		std::string why;
		p.ui = lab::Ui::open(pupil::read(bench), why);
		REQUIRE_MESSAGE(p.ui != nullptr, why);
		p.frames(2);
	}
	void click(const std::string &what) {
		std::string why;
		REQUIRE_MESSAGE(p.click(what, why), why);
		p.frames(2);
	}
	void drag(const std::string &what, const std::string &to) {
		std::string why;
		REQUIRE_MESSAGE(p.drag(what, to, why), why);
		p.frames(2);
	}
	// two clicks where a drag would press and let go; `off`: the second three squares to the right of where it should be
	void clicks(const std::string &what, const std::string &to, bool off = false) {
		click(what);
		float x = 0, y = 0;
		REQUIRE(reach::locate(*p.ui, to, x, y));
		float x0 = 0, y0 = 0, x1 = 0, y1 = 0; // (Stage 679: a square on the screen as the view shows it)
		bool square = false;
		for (int k = 0; k < 50 && !square; ++k) {
			square = p.ui->locate("square:" + std::to_string(k) + ",20", x0, y0) && p.ui->locate("square:" + std::to_string(k + 1) + ",20", x1, y1);
		}
		REQUIRE(square);
		x += off ? 3.0f * (x1 - x0) : 0.0f; // (three squares: past a flask's side)
		p.ui->pointer(x, y, false);
		p.ui->pointer(x, y, true);
		p.ui->pointer(x, y, false);
		p.frames(2);
	}
};

Bench parts() {
	Bench b("data/benches/lab.json");
	b.click("pause");
	b.drag("item:flask", "square:25,27");
	b.drag("drawer:monitor", "square:15,16");
	b.drag("drawer:alarm", "square:19,16");
	return b;
}

// D30's lines: each drawn by a drag and by two clicks; the digests after, compared; "" alike
std::string lines_faults(bool off) {
	std::string out;
	const auto compare = [&](const std::string &what, Bench a, Bench b, const std::string &from, const std::string &to) {
		a.drag(from, to);
		b.clicks(from, to, off);
		if (a.p.ui->lab().digest() != b.p.ui->lab().digest()) {
			out += what + ": not as its drag; ";
		}
	};
	compare("a sensing line", parts(), parts(), "sense:monitor1", "item:flask");
	compare("a wire", parts(), parts(), "port:monitor1", "item:alarm1");
	const auto demo = [] {
		Bench b("data/benches/demo.json");
		b.click("pause");
		return b;
	};
	compare("a condenser's line", demo(), demo(), "outlet:condenser", "item:beaker");
	return out;
}

} // namespace

TEST_CASE("a11y twins: D30: a sensing line, a wire and a condenser's line drawn by two clicks leave the lab as the drag does, digest for digest; Escape lets a line in hand go; a recorder names it the drag it is; its self-test: the second click three squares off is found (Stage 278)") {
	CHECK(lines_faults(false).empty());
	const std::string off = lines_faults(true);
	CHECK(off.find("a sensing line") != std::string::npos);
	CHECK(off.find("a wire") != std::string::npos);
	CHECK(off.find("a condenser's line") != std::string::npos);
	// Escape: the line in hand let go, none drawn
	Bench b = parts();
	b.click("sense:monitor1");
	b.p.ui->key(lab::Ui::KeyEscape);
	b.click("item:flask");
	bool sensed = false;
	for (const lab::ItemView &v : b.p.ui->lab().view().items) {
		sensed = sensed || (v.id == "monitor1" && !v.part.quantity.item.empty());
	}
	CHECK_FALSE(sensed);
	// recorded as the drag it is: a tutorial recorder names a click's line by where it begins and ends
	Bench r = parts();
	r.p.ui->record_tutorial(true);
	r.clicks("sense:monitor1", "item:flask");
	const std::vector<lab::TutorialGesture> got = r.p.ui->tutorial_recorded();
	REQUIRE(got.size() == 1);
	CHECK(got[0].drag);
	CHECK(got[0].what == "sense:monitor1");
	CHECK(got[0].to == "item:flask");
}

namespace {

// the square an item stands on as a person sees it: the nearest to where it is found
std::string square_of(lab::Ui &ui, const std::string &item) {
	float x = 0, y = 0;
	REQUIRE_MESSAGE(reach::locate(ui, "item:" + item, x, y), item);
	std::string best;
	float best_d = 0;
	for (int c = 0; c < ui.lab().view().cols; ++c) {
		for (int r = 0; r < ui.lab().view().rows; ++r) {
			float sx = 0, sy = 0;
			const std::string n = "square:" + std::to_string(c) + "," + std::to_string(r);
			if (ui.locate(n, sx, sy) && (best.empty() || (sx - x) * (sx - x) + (sy - y) * (sy - y) < best_d)) {
				best = n;
				best_d = (sx - x) * (sx - x) + (sy - y) * (sy - y);
			}
		}
	}
	return best;
}

// D30's keys: on a bench, from each item's square, Tab reaches every bench control the tree names for it (`also`: a
// further name expected of the first item that has controls, D30's self-test); what was missed, named
std::string unreached(lab::Ui &ui, const std::string &also = {}) {
	std::string out;
	bool first = true;
	for (const lab::ItemView &v : ui.lab().view().items) {
		if (v.place != "bench" || v.col < 0) {
			continue;
		}
		std::set<std::string> wanted;
		for (const lab::a11y::Element &e : ui.elements()) {
			const size_t colon = e.name.find(':');
			if (e.group != "bench" || colon == std::string::npos || e.name.rfind("item:", 0) == 0 || e.name.rfind("square:", 0) == 0) {
				continue;
			}
			const std::string rest = e.name.substr(colon + 1);
			for (const std::string &end : { rest.substr(0, rest.find('~')), rest.find('~') == std::string::npos ? std::string() : rest.substr(rest.find('~') + 1) }) {
				if (end.substr(0, end.find_first_of("@.")) == v.id) {
					wanted.insert(e.name);
				}
			}
		}
		if (wanted.empty()) {
			continue;
		}
		if (first && !also.empty()) {
			wanted.insert(also);
		}
		first = false;
		const std::string square = square_of(ui, v.id);
		ui.focus(square);
		std::set<std::string> reached;
		for (int k = 0; k < 40; ++k) {
			ui.key(lab::Ui::KeyTab);
			if (ui.focused().rfind("square:", 0) == 0 || !wanted.count(ui.focused())) {
				break;
			}
			reached.insert(ui.focused());
		}
		for (const std::string &w : wanted) {
			out += reached.count(w) ? std::string() : v.id + ": " + w + "; ";
		}
		ui.key(lab::Ui::KeyEscape);
		ui.focus(square); // (Stage 679: Tab past the bench's last control may have opened a panel over the next item; a square's focus shuts it)
	}
	return out;
}

} // namespace

TEST_CASE("a11y twins: D30: on every bench, Tab from an item's square goes through every control of that item on the bench, then on; Shift+Tab back to the square, Escape too; its self-test: a control left out is found (Stage 278)") {
	int squares = 0;
	for (const std::string &bench : benches()) {
		std::string why;
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read(bench), why);
		REQUIRE(ui != nullptr);
		ui->frame(1.0 / 60.0);
		INFO(bench);
		const std::string missed = unreached(*ui);
		const std::string said = bench + ": " + missed;
		CHECK_MESSAGE(missed.empty(), said);
		squares += missed.empty() ? 1 : 0;
	}
	CHECK(squares > 70);
	// back: Shift+Tab from the first control, and Escape from any, to the square
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/syringes.json"), why);
	REQUIRE(ui != nullptr);
	ui->frame(1.0 / 60.0);
	const lab::LabView view = ui->lab().view(); // held: a pointer into a temporary view's items outlives it (Stage 289)
	const lab::ItemView *air = nullptr;
	for (const lab::ItemView &v : view.items) {
		air = v.id == "air" ? &v : air;
	}
	REQUIRE(air != nullptr);
	const std::string square = square_of(*ui, air->id);
	ui->focus(square);
	ui->key(lab::Ui::KeyTab);
	CHECK(ui->focused() == "plunger:air");
	ui->key(lab::Ui::KeyBackTab);
	CHECK(ui->focused() == square);
	ui->key(lab::Ui::KeyTab);
	ui->key(lab::Ui::KeyEscape);
	CHECK(ui->focused() == square);
	// the self-test: a control expected that no Tab reaches
	CHECK(!unreached(*ui, "lock:nowhere").empty());
}

namespace {

// a plunger's handle held and moved to `steps` graduations in (each a frame apart), held `hold` frames, let go: by the
// keys (`keys`) or by the pointer's own events where the keys' would be (`extra`: the pointer's a graduation further);
// the lab's digest after, and its plunger's volume while held
std::string plunged(bool keys, int steps, int hold, double &held_ml, bool extra = false) {
	Bench b("data/benches/boyle.json");
	lab::Ui &ui = *b.p.ui;
	float x0 = 0, y0 = 0;
	REQUIRE(reach::locate(ui, "plunger:s", x0, y0));
	if (keys) {
		ui.focus("plunger:s");
		for (int k = 0; k < steps; ++k) {
			ui.key(lab::Ui::KeyLeft);
			b.p.frames(1);
		}
	} else {
		ui.pointer(x0, y0, false);
		ui.pointer(x0, y0, true);
		for (int k = 1; k <= steps; ++k) {
			float x = 0, y = 0;
			REQUIRE(reach::locate(ui, "plunger:s@" + std::to_string(100 - k - (extra && k == steps ? 1 : 0)), x, y));
			ui.pointer(x0, y, true);
			b.p.frames(1);
		}
	}
	b.p.frames(hold);
	held_ml = b.p.item("s")->plunger_ml;
	if (keys) {
		ui.focus("pause");
	} else {
		float x = 0, y = 0;
		REQUIRE(reach::locate(ui, "plunger:s@" + std::to_string(100 - steps - (extra ? 1 : 0)), x, y));
		ui.pointer(x0, y, false);
		float px = 0, py = 0;
		REQUIRE(reach::locate(ui, "pause", px, py));
		ui.pointer(px, py, false);
	}
	b.p.frames(2);
	return ui.lab().digest();
}

} // namespace

TEST_CASE("a11y twins: D30: a syringe's plunger by the arrows: each a graduation in, the hand holding its handle there at the hand's pace, let go when the focus leaves, as the pointer's hold does, digest for digest; held at a typed volume and let go from its readout; its self-test: a hold a graduation further is found (Stage 278)") {
	double by_keys = 0, by_hand = 0, further = 0;
	const std::string keys = plunged(true, 10, 240, by_keys), hand = plunged(false, 10, 240, by_hand), off = plunged(false, 10, 240, further, true);
	CHECK(keys == hand);
	CHECK(by_keys == doctest::Approx(90.0).epsilon(0.02)); // (ten graduations in: held at 90 mL)
	CHECK(off != keys); // (the self-test)
	// said, and its value in the tree
	Bench b("data/benches/boyle.json");
	lab::Ui &ui = *b.p.ui;
	ui.focus("plunger:s");
	(void)ui.take_spoken();
	ui.key(lab::Ui::KeyLeft);
	CHECK(ui.take_spoken() == "99 mL");
	b.p.frames(120);
	CHECK(b.p.item("s")->plunger_held);
	ui.focus("pause");
	b.p.frames(2);
	CHECK_FALSE(b.p.item("s")->plunger_held); // (let go as the focus left)
	// typed: the syringe chosen, a volume typed, held there; let go
	b.click("item:s");
	for (const char c : std::string("80")) {
		ui.key(lab::Ui::KeyText, static_cast<uint32_t>(c));
	}
	b.click("hold:s");
	b.p.frames(600);
	CHECK(b.p.item("s")->plunger_held);
	CHECK(b.p.item("s")->plunger_ml == doctest::Approx(80.0).epsilon(0.02));
	b.click("free:s");
	CHECK_FALSE(b.p.item("s")->plunger_held);
}

namespace {

// a play by keys alone on a bench with no tutorial, each frame looked at by `at_mark` with its mark; its misses and refusals
void play_keys(const std::string &bench, const std::string &file, const std::function<void(lab::Pupil &, const std::string &)> &at_mark) {
	std::string why;
	lab::Pupil p;
	p.ui = lab::Ui::open(pupil::read(bench), why);
	REQUIRE_MESSAGE(p.ui != nullptr, why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(pupil::read(file), play, why), why);
	for (int i = 0; i < 12000 && play.next(*p.ui); ++i) {
		p.ui->frame(1.0 / 60.0);
		at_mark(p, play.mark()); // (each frame: what a mark ends with is its last, before the next step's key)
	}
	CHECK(play.over());
	CHECK_MESSAGE(play.missed().empty(), "not reached: " << play.missed());
	CHECK_MESSAGE(play.refused().empty(), play.refused());
}

} // namespace

TEST_CASE("a11y twins: by the keyboard alone at a person's pace: a monitor out of the cabinet sensing the fizz flask and wired to an alarm, by Tab into its square and a handle's line by Enter, Enter (data/plays/keyboard_twins.json); Boyle's plunger drawn in by the arrows and held at a typed volume (data/plays/keyboard_plunger.json) (D30) (Stage 278)") {
	std::string sensed_at;
	play_keys("data/benches/fizz.json", "data/plays/keyboard_twins.json", [&](lab::Pupil &p, const std::string &mark) {
		if (mark == "the flask sensed") {
			sensed_at = p.item("monitor1") ? p.item("monitor1")->part.quantity.item : std::string("(no monitor)");
		}
		if (mark == "done") {
			CHECK(p.ui->lab().view().wires == std::vector<lab::Wire>{ { "monitor1", "alarm1" } });
			CHECK(p.ui->message().find("alarm1 rang") != std::string::npos); // (the flask below 30 C: the alarm rings)
		}
	});
	CHECK(sensed_at == "flask");
	std::map<std::string, std::pair<double, bool>> plunger; // each mark's end: its volume, held
	play_keys("data/benches/boyle.json", "data/plays/keyboard_plunger.json", [&](lab::Pupil &p, const std::string &mark) {
		plunger[mark] = { p.item("s")->plunger_ml, p.item("s")->plunger_held };
	});
	CHECK(plunger["held"].first == doctest::Approx(95.0).epsilon(0.01));
	CHECK(plunger["held"].second);
	CHECK_FALSE(plunger["the syringe chosen"].second); // (let go as the focus went back to its square)
	CHECK(plunger["drawn in"].first == doctest::Approx(60.0).epsilon(0.01));
	CHECK(plunger["drawn in"].second);
}

// (Stage 900, D30) what stands in a vessel and covers its middle (a thistle funnel's bell) leaves the vessel the press
// about its centre, where the vessel's centre is the nearer; a press at what stands in it still takes that, and a small
// thing stood in a big vessel (a dish in a bell jar) keeps both
TEST_CASE("a11y twins: a press about a vessel's centre takes it over what stands in it; a press at that takes that (Stage 900)") {
	const auto open = [](const std::string &bench) {
		std::string why;
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read(bench), why);
		REQUIRE_MESSAGE(ui != nullptr, bench << ": " << why);
		ui->frame(1.0 / 60.0);
		return ui;
	};
	const auto target = [](const lab::Ui &ui, const std::string &name) {
		for (const lab::Ui::PressTarget &t : ui.press_targets()) {
			if (t.name == name) {
				return t;
			}
		}
		FAIL("no target " << name);
		return lab::Ui::PressTarget{};
	};
	for (const auto &[bench, outer, inner] : { std::tuple<std::string, std::string, std::string>{ "data/benches/osmosis.json", "item:beaker", "item:funnel" },
				 { "data/benches/torricelli.json", "item:jar", "item:dish" } }) {
		std::unique_ptr<lab::Ui> ui = open(bench);
		const lab::Ui::PressTarget o = target(*ui, outer), i = target(*ui, inner);
		CHECK_MESSAGE(ui->press_takes(o.x, o.y) == outer, bench);
		CHECK_MESSAGE(ui->press_takes(i.x, i.y) == inner, bench);
		// (about the outer's centre, where its centre is the nearer: the outer)
		for (const float dx : { -11.5f, 11.5f }) {
			const float x = o.x + dx, y = o.y;
			const float to_o = dx * dx, to_i = (i.x - x) * (i.x - x) + (i.y - y) * (i.y - y);
			if (to_o < to_i) {
				CHECK_MESSAGE(ui->press_takes(x, y) == outer, bench << " at " << dx);
			}
		}
	}
}
