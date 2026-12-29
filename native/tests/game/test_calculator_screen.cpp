// Stage 1404: the calculator's screen (GAME_SPEC §13.32; docs/TDD_1404_CALCULATOR_SCREEN.md; the user's item 51, "a
// chemistry calculator, which given two molecules tells me their reaction"; the inbox's q1384; Screen's review of the
// mock-up). On a substance's page, beside Stage 1295's three calculators: "with ..." a second substance met, the
// conditions, how each goes in, "work it out" run as Stage 1391's Job off the frame, "working" past 0.3 s, the answer
// eased in (SM1), its names cards, a grey name for one not yet met (a press opens its page and meets it), its numbers'
// sources, and the answer written to the notebook. Played at a person's pace: the pointer goes where a hand goes, a frame
// at a time, and finds a thing only where the screen shows it.
#include "lab/a11y.hpp"
#include "lab/export.hpp"
#include "lab/tables.hpp"
#include "lab/text_spans.hpp"
#include "lab/predict.hpp"
#include "lab/ui.hpp"
#include <doctest/doctest.h>
#include "pupil.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <chrono>
#include <future>
#include <cmath>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <vector>

namespace {

std::optional<std::string> data_file(const std::string &path) {
	return pupil::read("data/" + path);
}

struct Hand {
	std::unique_ptr<lab::Ui> ui;
	float x = 960.0f, y = 300.0f;
	bool held = false;
	std::vector<lab::Ui::NameCardView> cards;
	explicit Hand(const std::string &bench = "data/benches/fizz.json") {
		std::string why;
		ui = lab::Ui::open(pupil::read(bench), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, data_file), why);
		pause(0.5);
	}
	void frame() {
		ui->pointer(x, y, held);
		ui->frame(1.0 / 60.0);
		ui->draw();
		cards = ui->name_cards();
	}
	void glide(float tx, float ty, double seconds) {
		const float ax = x, ay = y;
		const int n = std::max(1, static_cast<int>(std::lround(seconds * 60.0)));
		for (int k = 1; k <= n; ++k) {
			const double t = static_cast<double>(k) / n;
			const float s = static_cast<float>(t * t * t * (10.0 - 15.0 * t + 6.0 * t * t));
			x = ax + (tx - ax) * s;
			y = ay + (ty - ay) * s;
			frame();
		}
	}
	void pause(double seconds) {
		for (int k = 0; k < static_cast<int>(std::lround(seconds * 60.0)); ++k) {
			frame();
		}
	}
	void click() {
		held = true;
		frame();
		held = false;
		frame();
	}
	bool seen(const std::string &what, float &px, float &py) const {
		return ui->locate(what, px, py) && px >= 0.0f && px < 1920.0f && py >= 0.0f && py < 1080.0f;
	}
	bool seen(const std::string &what) const {
		float px = 0.0f, py = 0.0f;
		return seen(what, px, py);
	}
	void press(const std::string &what) {
		float px = 0.0f, py = 0.0f;
		if (!seen(what) && seen("booknote:clock", px, py)) {
			glide(px, py, 0.4); // (Stage 779) the notebook in the clock's menu: the hand rests on its pill, as a person's does
			pause(0.4);
		}
		REQUIRE_MESSAGE(seen(what, px, py), what << " not on the screen");
		glide(px, py, 0.4);
		pause(0.1);
		REQUIRE_MESSAGE(ui->name_at(x, y) == what, "at " << what << ": " << ui->name_at(x, y));
		click();
		pause(0.2);
	}
	void type(const std::string &text) {
		for (const char c : text) {
			ui->key(lab::Ui::KeyText, static_cast<uint32_t>(c));
			pause(0.15);
		}
	}
	bool drawn(const std::string &text) {
		return ui->draw().text.find(text) != std::string::npos;
	}
	void remember(const std::vector<std::string> &met) {
		std::string why;
		REQUIRE_MESSAGE(ui->set_progress(nlohmann::json{ { "format", "chem-progress/1" }, { "done", nlohmann::json::array() }, { "met", met } }.dump(), why), why);
	}
	const lab::Ui::NameCardView *card(const std::string &name) const {
		for (const lab::Ui::NameCardView &c : cards) {
			if (c.name == name) {
				return &c;
			}
		}
		return nullptr;
	}
	// the compendium's list, then a row's "›": its page
	void open_page(const std::string &species) {
		press("notebook");
		press("notebook:tab:reference");
		press("notebook:ref:compendium");
		float px = 0.0f, py = 0.0f;
		for (int notch = 0; notch < 60 && !seen("compendium:open:" + species, px, py); ++notch) {
			ui->zoom(1100.0f, 600.0f, 1.0f / 1.1f);
			pause(0.12);
		}
		pause(0.3);
		press("compendium:open:" + species);
		REQUIRE(ui->compendium_page() == species);
	}
	// down the page by a person's wheel until its calculator's "with" is near the view's top
	void down_to_calculator() {
		float px = 0.0f, py = 0.0f;
		for (int notch = 0; notch < 80 && !(seen("page:predict:with", px, py) && py < 330.0f); ++notch) {
			ui->zoom(1100.0f, 600.0f, 1.0f / 1.1f);
			pause(0.12);
		}
		pause(0.4);
		REQUIRE(seen("page:predict:with"));
	}
	// down the page by a person's wheel until a part is seen whole
	void down_to(const std::string &what) {
		for (int notch = 0; notch < 40 && !seen(what); ++notch) {
			ui->zoom(1100.0f, 600.0f, 1.0f / 1.1f);
			pause(0.12);
		}
		pause(0.3);
		REQUIRE_MESSAGE(seen(what), what);
	}
	// frames at a person's 60 a second, in the screen's time and the wall's, until a name is seen (the job's time is the wall's)
	bool wait_for(const std::string &what, double most_s) {
		const auto t0 = std::chrono::steady_clock::now();
		while (std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() < most_s) {
			if (seen(what)) {
				return true;
			}
			frame();
			std::this_thread::sleep_for(std::chrono::milliseconds(16));
		}
		return seen(what);
	}
	std::string notebook_csv() const {
		for (const lab::exports::File &f : ui->exports()) {
			if (f.name == "notebook.csv") {
				return f.text;
			}
		}
		return {};
	}
	std::optional<lab::a11y::Element> element(const std::string &name) const {
		for (const lab::a11y::Element &e : ui->elements()) {
			if (e.name == name) {
				return e;
			}
		}
		return std::nullopt;
	}
	// choose the second substance: "with" pressed, its search typed into (or not), a choice pressed
	void choose(const std::string &species, const std::string &typed = {}) {
		press("page:predict:with");
		if (!typed.empty()) {
			type(typed);
		}
		pause(0.3);
		press("page:predict:pick:" + species);
	}
};

// WCAG's relative luminance of an sRGB colour (0xRRGGBBAA), and the contrast of two
double luminance(uint32_t c) {
	const auto lin = [](uint32_t v) {
		const double s = static_cast<double>(v & 0xffu) / 255.0;
		return s <= 0.04045 ? s / 12.92 : std::pow((s + 0.055) / 1.055, 2.4);
	};
	return 0.2126 * lin(c >> 24) + 0.7152 * lin(c >> 16) + 0.0722 * lin(c >> 8);
}
double contrast(uint32_t a, uint32_t b) {
	const double la = luminance(a), lb = luminance(b);
	return (std::max(la, lb) + 0.05) / (std::min(la, lb) + 0.05);
}

// each painted text equal to WORDS: its colour, and the fill of the last rectangle painted under its baseline before it
std::vector<std::pair<uint32_t, uint32_t>> painted(const lab::DrawList &list, const std::string &words) {
	std::vector<std::pair<uint32_t, uint32_t>> out;
	for (size_t i = 0; i < list.commands.size(); ++i) {
		const lab::DrawCommand &c = list.commands[i];
		if (c.type != lab::DrawCommand::Text || std::string(list.text.c_str() + c.first) != words) {
			continue;
		}
		uint32_t under = 0;
		for (size_t j = i; j-- > 0;) {
			const lab::DrawCommand &r = list.commands[j];
			if (r.type == lab::DrawCommand::Rect && c.x >= r.x && c.x <= r.x + r.w && c.y - 3.0f >= r.y && c.y - 3.0f <= r.y + r.h) {
				under = r.color;
				break;
			}
		}
		out.emplace_back(c.color, under);
	}
	return out;
}

} // namespace

TEST_CASE("calculator screen: at a person's pace, the hand opens a page, picks the second substance, sets a condition, works it out, opens a grey product's page, comes back to the answer as it was and writes it to the notebook (Stage 1404)") {
	Hand hand;
	hand.remember({ "silver_nitrate_aq", "sodium_chloride_aq" });
	hand.open_page("silver_nitrate_aq");
	hand.down_to_calculator();
	// the 1391 defaults shown, and how each goes in, before anything is chosen
	CHECK(hand.element("page:calc:celsius")->value == "25");
	CHECK(hand.element("page:calc:minutes")->value == "10");
	CHECK(hand.element("page:calc:water")->value == "1");
	CHECK(hand.drawn("how it goes in:"));
	// every control an element of the page's group, in Screen's Tab order: with, each condition, the added, work it out
	{
		std::vector<std::string> order;
		for (const lab::a11y::Element &e : hand.ui->elements()) {
			if (e.group == "page" && (e.name.rfind("page:predict:", 0) == 0 || e.name.rfind("page:calc:", 0) == 0)) {
				order.push_back(e.name);
			}
		}
		const std::vector<std::string> want{ "page:predict:with", "page:calc:celsius", "page:calc:minutes", "page:calc:water", "page:calc:mol_a", "page:calc:mol_b",
			"page:predict:add:none", "page:predict:add:acid", "page:predict:add:base", "page:calc:add_mol", "page:predict:run" };
		size_t at = 0;
		for (const std::string &n : order) {
			at += at < want.size() && n == want[at] ? 1 : 0;
		}
		CHECK_MESSAGE(at == want.size(), "the order reached " << at << " of " << want.size());
		CHECK((hand.element("page:predict:add:none")->state & lab::a11y::On) != 0u);
		CHECK(hand.element("page:calc:celsius")->role == lab::a11y::Role::TextField);
	}
	// "with ...": its search, typed into as the compendium's is (by the formula)
	hand.choose("sodium_chloride_aq", "nacl");
	CHECK(hand.element("page:predict:with")->value != "");
	CHECK(hand.drawn("poured in, dissolved in 0.1 kg of water")); // (said plainly: how the second goes in)
	// a condition set: five minutes for ten
	hand.press("page:calc:minutes");
	hand.type("5");
	hand.ui->key(lab::Ui::KeyEnter);
	hand.pause(0.1);
	CHECK(hand.element("page:calc:minutes")->value == "5");
	hand.ui->take_spoken();
	hand.press("page:predict:run");
	REQUIRE(hand.wait_for("page:predict:result", 20.0));
	hand.pause(0.5); // (its height eased, faded in)
	const std::optional<lab::a11y::Element> said = hand.element("page:predict:result");
	REQUIRE(said);
	CHECK(said->role == lab::a11y::Role::Region);
	CHECK(said->value.find("They react") != std::string::npos);
	CHECK(said->value.find("silver chloride") != std::string::npos);
	CHECK(hand.drawn("They react"));
	CHECK(hand.drawn("how far"));
	// the answer's last lines may stand under the view's foot: a person reads on with the wheel until the line is in view
	// (not by a count of notches: Stage 1488 moved the page's end, and the count that was enough no longer was)
	for (int notch = 0; notch < 20 && !hand.drawn("falls "); ++notch) {
		hand.ui->zoom(1100.0f, 600.0f, 1.0f / 1.1f);
		hand.pause(0.12);
	}
	hand.pause(0.3);
	CHECK(hand.drawn("falls "));
	// its numbers' sources: each a marker, read unopened by the tree (whether in view or not)
	REQUIRE(hand.element("page:source:predict:share:0"));
	CHECK_FALSE(hand.element("page:source:predict:share:0")->value.empty());
	REQUIRE(hand.element("page:source:predict:heat:0"));
	CHECK(hand.element("page:source:predict:heat:0")->value.find("enthalpies of formation") != std::string::npos);
	// silver chloride not yet met: a grey name; a press opens its page (Stage 1699, the user: "a click on a compound name should open the compendium page, always"),
	// and it is met; BACK returns to the calculator as it was left (the answer, the second substance, the conditions typed), the product now a met name where it stood
	// (Stage 1699) a press on the page's OWN substance, as the answer's equation names it, leaves the page and its calculator as they are
	float ox = 0.0f, oy = 0.0f;
	for (int notch = 0; notch < 40 && !hand.seen("name:silver_nitrate_aq", ox, oy); ++notch) {
		hand.ui->zoom(1100.0f, 600.0f, 1.0f / 1.1f);
		hand.pause(0.12);
	}
	REQUIRE_MESSAGE(hand.seen("name:silver_nitrate_aq", ox, oy), "the answer's equation names no silver nitrate");
	REQUIRE_MESSAGE(hand.element("page:predict:result"), "the answer is not in the tree before the press");
	const std::string result_before = hand.element("page:predict:result")->value, with_first = hand.element("page:predict:with")->value;
	hand.press("name:silver_nitrate_aq");
	hand.pause(0.5);
	hand.frame();
	CHECK(hand.ui->compendium_page() == "silver_nitrate_aq");
	REQUIRE(hand.element("page:predict:result"));
	CHECK(hand.element("page:predict:result")->value == result_before);
	CHECK(hand.element("page:predict:with")->value == with_first);
	CHECK(hand.element("page:calc:minutes")->value == "5");
	hand.down_to("page:predict:unmet:silver_chloride");
	for (int notch = 0; notch < 20 && !hand.drawn("grey: not yet met"); ++notch) { // (the caption is under the names: read on with the wheel)
		hand.ui->zoom(1100.0f, 600.0f, 1.0f / 1.1f);
		hand.pause(0.12);
	}
	CHECK(hand.drawn("open its page")); // (the caption under the answer says what the press does: it said "card")
	CHECK_FALSE(hand.drawn("open its card"));
	const std::vector<std::string> before = hand.ui->met_substances();
	CHECK(std::find(before.begin(), before.end(), "silver_chloride") == before.end());
	const std::string with_before = hand.element("page:predict:with")->value;
	const std::string minutes_before = hand.element("page:calc:minutes")->value;
	hand.press("page:predict:unmet:silver_chloride");
	hand.pause(0.4);
	CHECK(hand.ui->compendium_page() == "silver_chloride");
	const std::vector<std::string> after = hand.ui->met_substances();
	CHECK(std::find(after.begin(), after.end(), "silver_chloride") != after.end());
	hand.press("page:back");
	hand.pause(0.6);
	CHECK(hand.ui->compendium_page() == "silver_nitrate_aq");
	hand.down_to("page:predict:note"); // (the page from its top again: the answer is read on with the wheel)
	REQUIRE(hand.element("page:predict:result"));
	CHECK(hand.element("page:predict:result")->value.find("They react") != std::string::npos);
	CHECK(hand.element("page:predict:with")->value == with_before);
	CHECK(hand.element("page:calc:minutes")->value == minutes_before);
	CHECK(minutes_before == "5");
	float ux = 0.0f, uy = 0.0f;
	CHECK_FALSE(hand.seen("page:predict:unmet:silver_chloride", ux, uy)); // (met: drawn as a name of §13.26 where it stood)
	hand.down_to("page:predict:note");
	// then to the notebook, told once to the tree's reader
	hand.ui->take_spoken();
	hand.press("page:predict:note");
	CHECK(hand.notebook_csv().find("AgNO3 + NaCl") != std::string::npos);
	const std::string told = hand.ui->take_spoken();
	CHECK(told.rfind("written to the notebook: AgNO3 + NaCl", 0) == 0);
	hand.pause(0.3);
	CHECK(hand.ui->take_spoken().empty());
}

TEST_CASE("calculator screen: at a person's pace, a prediction running when another page is opened from its page is never waited for: the compendium strip pressed returns while the job is still running (Stage 1699)") {
	Hand hand;
	hand.remember({ "copper_sulfate_pentahydrate", "sodium_hydroxide_aq" });
	hand.ui->show_text(lab::typeset::markup("Some {name:sodium_hydroxide_aq|lye} dissolves.", lab::builtin_table()), 100.0f, 300.0f, 18.0f, 400.0f);
	hand.open_page("copper_sulfate_pentahydrate");
	hand.down_to_calculator();
	hand.choose("sodium_hydroxide_aq");
	hand.ui->hold_predictions(true); // (the job is asked and does not begin: it runs until released)
	hand.press("page:predict:run");
	hand.pause(0.5);
	REQUIRE(hand.ui->compendium_page() == "copper_sulfate_pentahydrate");
	// another page opened from this one (a name's press): the job goes with the page left, on the trail
	hand.press("name:sodium_hydroxide_aq");
	hand.pause(0.4);
	REQUIRE(hand.ui->compendium_page() == "sodium_hydroxide_aq");
	// the compendium's strip pressed: the trail is let go. It must not wait for the job (which would wait for the hold: a hang)
	std::promise<void> pressed;
	std::future<void> returned = pressed.get_future();
	std::thread presser([&] {
		hand.press("notebook:ref:compendium");
		pressed.set_value();
	});
	const bool in_time = returned.wait_for(std::chrono::seconds(10)) == std::future_status::ready;
	hand.ui->hold_predictions(false); // (released at last: a joined job could end, the test not hang)
	presser.join();
	CHECK_MESSAGE(in_time, "the press waited for the running job (the trail's clear joined its thread)");
	CHECK(hand.ui->compendium_page().empty());
}

TEST_CASE("calculator screen: a prediction running when the tables' panel's compounds or elements button is pressed is never waited for: the press returns while the job is still held (Stage 1712)") {
	for (const char *button : { "tables:compounds", "tables:elements" }) {
		Hand hand;
		hand.remember({ "copper_sulfate_pentahydrate", "sodium_hydroxide_aq" });
		hand.ui->show_text(lab::typeset::markup("Some {name:sodium_hydroxide_aq|lye} dissolves.", lab::builtin_table()), 100.0f, 300.0f, 18.0f, 400.0f);
		hand.press("booknote:tables"); // (the panel, pinned, where the page opens)
		hand.pause(0.6);
		hand.press("tables:compounds");
		float px = 0.0f, py = 0.0f;
		for (int notch = 0; notch < 60 && !hand.seen("compendium:open:copper_sulfate_pentahydrate", px, py); ++notch) {
			hand.ui->zoom(1650.0f, 600.0f, 1.0f / 1.1f);
			hand.pause(0.12);
		}
		hand.pause(0.3);
		hand.press("compendium:open:copper_sulfate_pentahydrate");
		REQUIRE(hand.ui->compendium_page() == "copper_sulfate_pentahydrate");
		for (int notch = 0; notch < 80 && !(hand.seen("page:predict:with", px, py) && py < 700.0f); ++notch) {
			hand.ui->zoom(1650.0f, 600.0f, 1.0f / 1.1f);
			hand.pause(0.12);
		}
		hand.pause(0.4);
		REQUIRE(hand.seen("page:predict:with"));
		hand.choose("sodium_hydroxide_aq");
		hand.ui->hold_predictions(true);
		hand.press("page:predict:run");
		hand.pause(0.5);
		hand.press("name:sodium_hydroxide_aq"); // (the job goes with the page left, on the trail)
		hand.pause(0.4);
		REQUIRE(hand.ui->compendium_page() == "sodium_hydroxide_aq");
		std::promise<void> pressed;
		std::future<void> returned = pressed.get_future();
		std::thread presser([&] {
			hand.press(button);
			pressed.set_value();
		});
		const bool in_time = returned.wait_for(std::chrono::seconds(10)) == std::future_status::ready;
		hand.ui->hold_predictions(false);
		presser.join();
		CHECK_MESSAGE(in_time, button << ": the press waited for the running job (the trail's clear joined its thread)");
	}
}

TEST_CASE("calculator screen: closing the screen with a prediction held on the page trail ends it before any member goes, and does not wait for a job that cannot end (Stage 1712, the teardown mend left by Stage 1699's review)") {
	Hand hand;
	hand.remember({ "copper_sulfate_pentahydrate", "sodium_hydroxide_aq" });
	hand.ui->show_text(lab::typeset::markup("Some {name:sodium_hydroxide_aq|lye} dissolves.", lab::builtin_table()), 100.0f, 300.0f, 18.0f, 400.0f);
	hand.open_page("copper_sulfate_pentahydrate");
	hand.down_to_calculator();
	hand.choose("sodium_hydroxide_aq");
	hand.ui->hold_predictions(true); // (the job is asked and does not begin: a latch)
	hand.press("page:predict:run");
	hand.pause(0.5);
	hand.press("name:sodium_hydroxide_aq"); // (the job goes with the page left, on the trail)
	hand.pause(0.4);
	REQUIRE(hand.ui->compendium_page() == "sodium_hydroxide_aq");
	// the screen destroyed with the job still held: the destructor releases the hold (the job can end by itself), ends the trail's job
	// while the sources and tables it reads are alive, and returns
	std::promise<void> closed;
	std::future<void> done = closed.get_future();
	std::thread closer([&] {
		hand.ui.reset();
		closed.set_value();
	});
	const bool in_time = done.wait_for(std::chrono::seconds(60)) == std::future_status::ready;
	closer.join();
	CHECK_MESSAGE(in_time, "closing the screen did not return");
}

TEST_CASE("calculator screen: at a person's pace, a long prediction shows \"working\" past 0.3 s, the bench goes on, and the answer comes in with no frame's jump (SM1) (Stage 1404)") {
	Hand hand;
	hand.remember({ "copper_sulfate_pentahydrate", "sodium_hydroxide_aq" });
	hand.open_page("copper_sulfate_pentahydrate");
	hand.down_to_calculator();
	hand.choose("sodium_hydroxide_aq");
	// a part under the calculator, watched each frame: the reactions' hook
	float rx = 0.0f, ry = 0.0f;
	REQUIRE(hand.seen("page:reactions", rx, ry));
	// (Stage 1456) the job held at its start, so what the screen shows while one runs hangs on no pair's cost (this one,
	// a solid dissolving into a base, took 6.6 s as one lump and takes 0.2 s in Storage's grains): under 0.3 s of the
	// screen's clock nothing is shown; past it, "working", faded in, and the bench goes on
	hand.ui->hold_predictions(true);
	hand.press("page:predict:run");
	std::vector<float> ys;
	bool working = false, answered = false;
	double slowest_ms = 0.0;
	const auto watch = [&] {
		float qx = 0.0f, qy = 0.0f;
		if (hand.ui->locate("page:reactions", qx, qy)) {
			ys.push_back(qy);
		}
	};
	for (int k = 0; k < 10; ++k) {
		hand.frame();
		watch();
	}
	CHECK_FALSE(hand.seen("page:predict:working")); // (under 0.3 s: nothing shown)
	for (int k = 0; k < 90; ++k) { // (a second and a half of the screen's clock, the job still held)
		const auto f0 = std::chrono::steady_clock::now();
		hand.frame();
		slowest_ms = std::max(slowest_ms, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - f0).count());
		watch();
		working = working || hand.seen("page:predict:working");
		CHECK_FALSE(hand.seen("page:predict:result"));
	}
	hand.ui->hold_predictions(false);
	const auto t0 = std::chrono::steady_clock::now();
	while (std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() < 60.0 && !answered) {
		const auto f0 = std::chrono::steady_clock::now();
		hand.frame();
		slowest_ms = std::max(slowest_ms, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - f0).count());
		watch();
		working = working || hand.seen("page:predict:working");
		answered = hand.seen("page:predict:result");
		std::this_thread::sleep_for(std::chrono::milliseconds(10));
	}
	REQUIRE(answered);
	CHECK(working);
	for (int k = 0; k < 90; ++k) { // (the answer's ease, to its end)
		hand.frame();
		watch();
	}
	CHECK_MESSAGE(slowest_ms < 250.0, "a frame took " << slowest_ms << " ms while the job ran: the bench stalled");
	// the part under it moved down, a little a frame, never back
	REQUIRE(ys.size() > 30);
	CHECK(ys.back() - ys.front() > 60.0f);
	for (size_t k = 1; k < ys.size(); ++k) {
		CHECK_MESSAGE(std::fabs(ys[k] - ys[k - 1]) <= 10.0f, "a frame's jump of " << std::fabs(ys[k] - ys[k - 1]) << " px at frame " << k);
		CHECK(ys[k] >= ys[k - 1] - 0.01f);
	}
	CHECK(hand.drawn("They react"));
}

TEST_CASE("calculator screen: at a person's pace, why not, in words: none the lab knows (its reach), slow (an hour at 25 and 80 C), and back (K against Q), each number with its source (Stage 1404)") {
	struct Case {
		std::string page, with, title, words;
		std::vector<std::string> markers;
	};
	for (const Case &c : { Case{ "pet", "pmma", "Nothing the lab knows joins them", "not a claim about nature", { "page:source:predict:reach" } },
		     // (Stage 1456; Year1's word: it was zinc in iron(II) sulfate, slow only as one lump; iron in the acid is slow in grains too)
		     Case{ "hydrochloric_acid_aq", "iron", "It would go, but slowly", "too little to see", { "page:source:predict:cold", "page:source:predict:hot" } },
		     Case{ "sodium_chloride", "potassium_nitrate_aq", "It would go back", "Q is under K", { "page:source:predict:k", "page:source:predict:q" } } }) {
		CAPTURE(c.page);
		Hand hand;
		hand.remember({ c.page, c.with });
		hand.open_page(c.page);
		hand.down_to_calculator();
		hand.choose(c.with);
		hand.press("page:predict:run");
		REQUIRE(hand.wait_for("page:predict:result", 20.0));
		hand.pause(0.5);
		CHECK(hand.drawn(c.title));
		const std::string said = hand.element("page:predict:result")->value;
		CHECK(said.find(c.title) != std::string::npos);
		CHECK_MESSAGE(said.find(c.words) != std::string::npos, said);
		MESSAGE(c.page << " with " << c.with << ": " << said);
		hand.down_to("page:predict:note");
		for (const std::string &m : c.markers) {
			REQUIRE_MESSAGE(hand.seen(m), m);
			const std::string source = hand.element(m)->value;
			CHECK_MESSAGE(!source.empty(), m);
			if (m != "page:source:predict:q" && m != "page:source:predict:reach") { // (Q is the tube's own; the reach, the data's whole)
				const bool classed = source.find("measured: ") != std::string::npos || source.find("estimated: ") != std::string::npos || source.find("calibrated: ") != std::string::npos ||
						source.find("design: ") != std::string::npos; // (an entry's class, then its works by name)
				CHECK_MESSAGE(classed, m << ": " << source);
			}
		}
		// a marker pressed opens its box, faded in, as the page's own do
		hand.press(c.markers.front());
		hand.pause(0.3);
		CHECK(hand.seen("page:cite:" + c.markers.front().substr(12)));
	}
}

TEST_CASE("calculator screen: at a person's pace, a product not yet met is a plain grey name, 4.5 to 1 against its box: no card on a rest, the tree saying how to open it (Stage 1404)") {
	Hand hand;
	hand.remember({ "silver_nitrate_aq", "sodium_chloride_aq" });
	hand.open_page("silver_nitrate_aq");
	hand.down_to_calculator();
	hand.choose("sodium_chloride_aq");
	hand.press("page:predict:run");
	REQUIRE(hand.wait_for("page:predict:result", 20.0));
	hand.pause(0.5);
	hand.down_to("page:predict:note");
	float gx = 0.0f, gy = 0.0f;
	REQUIRE(hand.seen("page:predict:unmet:silver_chloride", gx, gy));
	// a rest on it opens nothing: no card link before it is met
	hand.glide(gx, gy, 0.4);
	hand.pause(0.8);
	CHECK(hand.card("name:silver_chloride") == nullptr);
	CHECK(hand.ui->name_at(hand.x, hand.y) == "page:predict:unmet:silver_chloride");
	const std::optional<lab::a11y::Element> e = hand.element("page:predict:unmet:silver_chloride");
	REQUIRE(e);
	CHECK(e->value == "not yet met: press to open its page");
	// grey, not the accent, at least 4.5 to 1 against what it is painted on, the name and its formula's subscript both
	const lab::DrawList &list = hand.ui->draw();
	for (const std::string &words : { std::string("silver chloride"), std::string("AgCl") }) {
		const std::vector<std::pair<uint32_t, uint32_t>> found = painted(list, words);
		REQUIRE_MESSAGE(!found.empty(), words);
		bool grey = false;
		for (const auto &[ink, under] : found) {
			if (ink == 0x38bcd8ffu || under == 0) {
				continue; // (the accent: a met name's, elsewhere on the page)
			}
			grey = true;
			CHECK_MESSAGE(contrast(ink, under) >= 4.5, words << ": " << contrast(ink, under));
			const uint32_t r = ink >> 24, g = (ink >> 16) & 0xffu, b = (ink >> 8) & 0xffu;
			CHECK(std::max({ r, g, b }) - std::min({ r, g, b }) < 20u); // (a grey)
		}
		CHECK_MESSAGE(grey, words);
	}
	// the names met are names of §13.26 (the first substance, in the equation): a rest opens its card
	float nx = 0.0f, ny = 0.0f;
	REQUIRE(hand.seen("name:silver_nitrate_aq", nx, ny));
}

TEST_CASE("calculator screen: offered in the free lab, off in a puzzle unless its bench's tools say; the notebook's calculator tab says where it is (Stage 1404)") {
	const nlohmann::json catalogue = nlohmann::json::parse(pupil::read("data/puzzles.json"));
	for (const bool tools : { false, true }) {
		CAPTURE(tools);
		std::string why;
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		const auto read = [&](const std::string &path) -> std::optional<std::string> {
			std::optional<std::string> text = data_file(path);
			if (tools && text && path.rfind("puzzles/", 0) == 0) { // (the puzzle's bench given "tools": ["calculator"])
				nlohmann::json b = nlohmann::json::parse(*text, nullptr, false);
				if (b.is_object() && b.contains("items")) {
					b["tools"] = { "calculator" };
					return b.dump();
				}
			}
			return text;
		};
		REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, data_file), why);
		REQUIRE_MESSAGE(ui->puzzles(catalogue.dump(), why, read), why);
		ui->frame(1.0 / 60.0);
		ui->press("menu:experiments");
		ui->frame(1.0 / 60.0);
		float px = 0.0f, py = 0.0f;
		if (!ui->locate("experiment:pour_apart", px, py)) {
			REQUIRE(ui->press("menu:puzzles"));
			ui->frame(1.0 / 60.0);
		}
		REQUIRE(ui->press("experiment:pour_apart"));
		for (int k = 0; k < 30; ++k) {
			ui->frame(1.0 / 60.0);
		}
		REQUIRE_MESSAGE(ui->set_progress(nlohmann::json{ { "format", "chem-progress/1" }, { "done", nlohmann::json::array() }, { "met", { "silver_nitrate_aq", "sodium_chloride_aq" } } }.dump(), why), why);
		ui->press("notebook");
		ui->frame(1.0 / 60.0);
		ui->press("notebook:tab:reference");
		ui->frame(1.0 / 60.0);
		ui->press("notebook:ref:compendium");
		ui->frame(1.0 / 60.0);
		for (int notch = 0; notch < 60 && !ui->locate("compendium:open:silver_nitrate_aq", px, py); ++notch) {
			ui->zoom(1100.0f, 600.0f, 1.0f / 1.1f);
			for (int k = 0; k < 8; ++k) {
				ui->frame(1.0 / 60.0);
			}
		}
		REQUIRE(ui->press("compendium:open:silver_nitrate_aq"));
		ui->frame(1.0 / 60.0);
		REQUIRE(ui->compendium_page() == "silver_nitrate_aq");
		bool with = false, grams = false;
		for (int notch = 0; notch < 80; ++notch) {
			with = with || ui->locate("page:predict:with", px, py);
			grams = grams || ui->locate("page:calc:grams", px, py);
			ui->zoom(1100.0f, 600.0f, 1.0f / 1.1f);
			for (int k = 0; k < 8; ++k) {
				ui->frame(1.0 / 60.0);
			}
		}
		CHECK(grams); // (Stage 1295's calculators, in a puzzle too)
		CHECK(with == tools);
	}
	// the free lab: offered (the cases above); and the notebook's calculator tab says where it is, its link the compendium
	Hand hand;
	hand.press("notebook");
	hand.press("notebook:tab:calculator");
	CHECK(hand.drawn("what one substance does with another: on its page (the "));
	{ // (Stage 1613: the strip's own word for the entry it names, drawn as a text of its own; no tab of that name)
		const lab::DrawList &list = hand.ui->draw();
		int compounds = 0, compendium = 0;
		for (const lab::DrawCommand &c : list.commands) {
			if (c.type == lab::DrawCommand::Text) {
				const std::string t = list.text.c_str() + c.first;
				compounds += t == "compounds" ? 1 : 0;
				compendium += t == "compendium" ? 1 : 0;
			}
		}
		CHECK(compounds == 1);
		CHECK(compendium == 0);
	}
	hand.press("notebook:calc:compendium");
	CHECK(hand.seen("compendium:search"));
}
