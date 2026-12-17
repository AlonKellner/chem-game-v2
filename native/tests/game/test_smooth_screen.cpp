// A screen's play walked for what changes at once (Stage 526, GAME_SPEC §12.8, §18 SM1; lab/smooth_screen.hpp): the
// screen that plays a frame again stands where the first stood, a hand at work and all.
#include "lab/smooth_screen.hpp"

#include "lab/play.hpp"
#include "lab/verify.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

// the experiment's bench and tutorial, strict, as `chem_tool smooth` opens them
std::unique_ptr<lab::Pupil> opened(const std::string &id) {
	const nlohmann::json doc = nlohmann::json::parse(read("data/experiments.json"));
	for (const nlohmann::json &e : doc["experiments"]) {
		if (e["id"] == id) {
			std::string why;
			std::unique_ptr<lab::Pupil> p = lab::Pupil::open(read("data/" + e["bench"].get<std::string>()), read("data/" + e["tutorial"].get<std::string>()), true, why);
			REQUIRE_MESSAGE(p != nullptr, why);
			return p;
		}
	}
	FAIL("no experiment " << id);
	return nullptr;
}

// a thing's rectangle as the pass has it, by its name ("burner/leg left"); false where it is not drawn
bool body_of(const lab::OpticsScene &scene, const std::string &name, float rect[4]) {
	namespace L = lab::optics_layout;
	const float tag = static_cast<float>(1 + (std::hash<std::string>{}(name) % ((1u << 20) - 1)));
	for (int b = 0; !scene.table.empty() && b < static_cast<int>(scene.table[0]); ++b) {
		const size_t at = static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS) * 4;
		if (scene.table[at + static_cast<size_t>(L::IDS) * 4] == tag) {
			std::copy_n(&scene.table[at + static_cast<size_t>(L::RECT) * 4], 4, rect);
			return true;
		}
	}
	return false;
}

} // namespace

TEST_CASE("smooth: a frame under a hand played again, whole or in halves, ends where the first screen's did (Stage 526)") {
	std::unique_ptr<lab::Pupil> pupil = opened("precipitate");
	double clock_ms = 0.0;
	pupil->ui->set_clock([&clock_ms] { return clock_ms; });
	lab::SmoothScreen screen(*pupil->ui, [&clock_ms] {
		std::unique_ptr<lab::Ui> ui = std::move(opened("precipitate")->ui);
		ui->set_clock([&clock_ms] { return clock_ms; });
		return ui;
	});
	std::atomic<bool> stop{ false };
	pupil->stop = &stop;
	int busy = 0, held = 0;
	pupil->on_frame = [&](double seconds) {
		clock_ms += seconds * 1000.0;
		const int mark = screen.keep();
		const bool hand = pupil->ui->hand_busy();
		screen.frame(seconds);
		busy += hand ? 1 : 0;
		// a frame well into a carry: the screen is placed where no hand was at work, and given every frame since
		if (hand && busy % 12 == 0 && held < 3) {
			++held;
			const std::string digest = pupil->ui->lab().digest();
			const int64_t ticks = pupil->ui->lab().ticks();
			const lab::OpticsScene first = pupil->ui->optics();
			const int end = screen.keep();
			// whole: the same lab, bit for bit, and the same scene
			screen.back(mark);
			CHECK(&screen.now() != pupil->ui.get());
			screen.frame(seconds);
			CHECK(screen.now().lab().digest() == digest);
			CHECK(screen.now().hand_busy());
			{
				// every body where the first screen has it (what a screen draws as it was until it has moved visibly, O43,
				// a screen made new draws afresh: the tables' last digits are each screen's own)
				const lab::OpticsScene &again = screen.scene();
				REQUIRE(again.table.size() == first.table.size());
				REQUIRE(again.table[0] == first.table[0]);
				for (int body = 0; body < static_cast<int>(first.table[0]); ++body) {
					const size_t at = static_cast<size_t>(lab::optics_layout::HEADER_VECS + body * lab::optics_layout::BODY_VECS + lab::optics_layout::RECT) * 4;
					CHECK(std::equal(first.table.begin() + static_cast<std::ptrdiff_t>(at), first.table.begin() + static_cast<std::ptrdiff_t>(at) + 4, again.table.begin() + static_cast<std::ptrdiff_t>(at)));
				}
			}
			// in halves, the pointer half way at the first's end: the same time, and the hand where it went
			screen.back(mark);
			screen.frame(seconds * 0.5);
			const int half = screen.keep();
			screen.frame(seconds * 0.5);
			CHECK(screen.now().lab().ticks() == ticks);
			CHECK(screen.now().hand_busy());
			// and from the half's mark, the second half alone
			screen.back(half);
			screen.frame(seconds * 0.5);
			CHECK(screen.now().lab().ticks() == ticks);
			screen.back(end);
			CHECK(&screen.now() == pupil->ui.get());
			screen.drop(half);
			screen.drop(end);
		}
		screen.drop(mark);
		if (held >= 3) {
			stop.store(true);
		}
	};
	std::string why;
	lab::play_as_person(*pupil, 60.0, why);
	CHECK(held == 3);
	CHECK(screen.replayed() > 0);
	CHECK_MESSAGE(screen.failure().empty(), screen.failure());
}

TEST_CASE("smooth: a pair shown side by side gives each half's own picture (Stage 545)") {
	std::unique_ptr<lab::Pupil> pupil = opened("combustion_ideal");
	lab::SmoothScreen screen(*pupil->ui, [] { return std::move(opened("combustion_ideal")->ui); });
	screen.frame(1.0 / 60.0);
	CHECK(pupil->ui->optics().table.empty()); // (the screen's own is the frame around the two)
	for (const int half : { 0, 1 }) {
		screen.set_half(half);
		REQUIRE(!screen.scene().table.empty());
		CHECK(screen.scene().table[0] > 0.0f);
	}
	CHECK(screen.halved());
}

// (Stage 547, GAME_SPEC §12.8, §13.1 Supports) a tripod comes and goes as its gauze and legs grow and draw back over a
// quarter of a second, and a press alone leaves it standing
TEST_CASE("smooth: a tripod stands while its burner is pressed, and folds away once the burner is carried off (Stage 547)") {
	std::string why, missed;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/boiling_point.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const double frame = 1.0 / 60.0;
	float gauze[4] = {}, leg[4] = {}, x = 0, y = 0;
	const auto shown = [&](const char *role, float rect[4]) { return body_of(ui->optics(), std::string("burner_a/water/") + role, rect); };
	for (int k = 0; k < 30; ++k) {
		ui->frame(frame);
	}
	const auto beaker = [&] { // how high the beaker is drawn
		const lab::OpticsScene &scene = ui->optics();
		const int body = lab::optics_body(scene, "water");
		REQUIRE(body >= 0);
		namespace L = lab::optics_layout;
		return scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::RECT) * 4 + 1];
	};
	float at = 0, stands = 0, up = 0, high = 0;
	const float low = beaker();
	float before = low;
	REQUIRE(ui->locate("item:water", at, stands));
	REQUIRE_MESSAGE(lab::drag(*ui, "item:burner_a", "item:water", missed), missed);
	REQUIRE(ui->locate("item:water", at, up)); // (pressed where it comes to stand, from the first)
	CHECK(up < stands - 100.0f);
	// it grows: the gauze wider by the frame, none of them all its way at once
	std::vector<float> wide;
	for (int k = 0; k < 40; ++k) {
		ui->frame(frame);
		wide.push_back(shown("gauze", gauze) ? gauze[2] : 0.0f);
		high = beaker(); // lifted with it
		CHECK(high <= before + 1e-3f);
		CHECK(before - high < 45.0f);
		before = high;
	}
	const float whole = wide.back();
	CHECK(high < low - 100.0f);
	REQUIRE(whole > 20.0f);
	for (size_t k = 1; k < wide.size(); ++k) {
		CHECK(wide[k] >= wide[k - 1]);
		CHECK(wide[k] - wide[k - 1] < 0.5f * whole);
	}
	REQUIRE(shown("leg left", leg));
	// pressed, not moved: it stands
	REQUIRE(ui->locate("item:burner_a", x, y));
	ui->pointer(x, y, true, 0);
	for (int k = 0; k < 30; ++k) {
		ui->frame(frame);
		CHECK(shown("gauze", gauze));
		CHECK(gauze[2] == doctest::Approx(whole));
		CHECK(shown("leg left", leg));
	}
	ui->pointer(x, y, false, 0); // picked up
	ui->pointer(x + 60, y - 40, false, 0);
	for (int k = 0; k < 30; ++k) { // in hand it is under the beaker still: the tripod holds that until the burner is put down
		ui->frame(frame);
		CHECK(shown("gauze", gauze));
		CHECK(gauze[2] == doctest::Approx(whole));
	}
	REQUIRE(ui->locate("cabinet", x, y)); // back to the cabinet
	ui->pointer(x, y, false, 0);
	ui->frame(frame);
	ui->pointer(x, y, true, 0);
	ui->pointer(x, y, false, 0); // put down
	int standing = 0;
	float last = whole;
	for (int k = 0; k < 40; ++k) {
		ui->frame(frame);
		const float now = shown("gauze", gauze) ? gauze[2] : 0.0f;
		CHECK(now <= last + 1e-3f);
		CHECK(last - now < 0.5f * whole);
		standing += now > 0.0f ? 1 : 0;
		last = now;
	}
	CHECK(last == 0.0f);
	CHECK(standing >= 8);
	CHECK(beaker() == doctest::Approx(low)); // and the beaker stands on the bench again
	CHECK_FALSE(shown("leg left", leg));
}

TEST_CASE("smooth: what is carried from the cabinet onto a bench seen closer comes to the view's size about the pointer, and back (Stage 547)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/boiling_point.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const double frame = 1.0 / 60.0;
	float x = 0, y = 0, rect[4] = {};
	ui->frame(frame);
	REQUIRE(ui->locate("item:burner_b", x, y));
	ui->pointer(x, y, true, 0);
	ui->pointer(x, y, false, 0); // in hand: a copy of what the box holds, by its own name
	const std::string taken = ui->lab().last_taken();
	REQUIRE(!taken.empty());
	ui->frame(frame);
	REQUIRE(body_of(ui->optics(), taken + "/body", rect));
	const float small = rect[2];
	const auto carry = [&](float to, float end) { // the pointer along a line in half a second, and held there
		const float from = x;
		float last = rect[2];
		for (int k = 1; k <= 60; ++k) {
			x = from + (to - from) * std::min(1.0f, static_cast<float>(k) / 30.0f);
			ui->pointer(x, y, false, 0);
			ui->frame(frame);
			REQUIRE(body_of(ui->optics(), taken + "/body", rect));
			CHECK(std::fabs(rect[2] - last) < 0.25f * std::fabs(end - small) + 0.25f * small);
			CHECK(rect[0] + 0.5f * rect[2] == doctest::Approx(x).epsilon(0.005)); // pressed at its middle, and held by it
			last = rect[2];
		}
	};
	const float box = x;
	carry(700.0f, 4.0f * small);
	const float large = rect[2];
	CHECK(large > 2.0f * small); // (this bench is seen closer than the cabinet)
	carry(box, large);
	CHECK(rect[2] == doctest::Approx(small));
}

TEST_CASE("smooth: what is let go goes from the hand to its place, and is pressed where it stands (Stage 547)") {
	std::string why, missed;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/boiling_point.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const double frame = 1.0 / 60.0;
	float x = 0, y = 0, rect[4] = {};
	ui->frame(frame);
	REQUIRE_MESSAGE(lab::drag(*ui, "item:burner_a", "item:water", missed), missed);
	REQUIRE(ui->locate("item:burner_a", x, y));
	std::vector<float> down;
	for (int k = 0; k < 20; ++k) {
		REQUIRE(body_of(ui->optics(), "burner_a/body", rect));
		down.push_back(rect[1] + 0.5f * rect[3]);
		ui->frame(frame);
	}
	CHECK(down.front() < y - 30.0f); // (let go over the beaker)
	CHECK(down.back() == doctest::Approx(y).epsilon(0.005));
	for (size_t k = 1; k < down.size(); ++k) {
		CHECK(down[k] >= down[k - 1] - 1e-3f);
		CHECK(down[k] - down[k - 1] < 0.25f * (down.back() - down.front()));
	}
	float again_x = 0, again_y = 0;
	REQUIRE(ui->locate("item:burner_a", again_x, again_y));
	CHECK(again_x == doctest::Approx(x));
	CHECK(again_y == doctest::Approx(y));
}

TEST_CASE("smooth: what is let go with its top over the panels stays over them until the whole of it is within the view (Stage 547)") {
	namespace L = lab::optics_layout;
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/boiling_point.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const double frame = 1.0 / 60.0;
	float x = 0, y = 0;
	const auto top_and_layer = [&]() {
		const lab::OpticsScene &scene = ui->optics();
		const int b = lab::optics_body(scene, "water");
		REQUIRE(b >= 0);
		const size_t at = static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS);
		return std::pair{ scene.table[(at + L::RECT) * 4 + 1], scene.table[(at + L::REFRACT) * 4 + 1] };
	};
	ui->frame(frame);
	REQUIRE(ui->locate("item:water", x, y));
	ui->pointer(x, y, true, 0);
	ui->pointer(x, y, false, 0); // picked up
	const auto [stood, bench] = top_and_layer();
	for (int k = 1; k <= 30; ++k) { // and lifted until its top is past the top of the view
		ui->pointer(x, y - (stood + 30.0f) * static_cast<float>(k) / 30.0f, false, 0);
		ui->frame(frame);
	}
	const auto [lifted, hand] = top_and_layer();
	CHECK(lifted == doctest::Approx(-30.0f).epsilon(0.1)); // (and the pointer within it)
	CHECK(hand == 1.0f);
	ui->key(lab::Ui::KeyEscape); // put back
	int past = 0, within = 0;
	float last = lifted;
	for (int k = 0; k < 20; ++k) {
		ui->frame(frame);
		const auto [top, layer] = top_and_layer();
		CHECK(top >= last - 1e-3f);
		if (top < 0.0f) { // (the view begins below the screen's top)
			CHECK(layer == 1.0f);
			++past;
		}
		within += layer == 0.0f ? 1 : 0;
		last = top;
	}
	CHECK(past >= 1);
	CHECK(within >= 8);
	CHECK(last == doctest::Approx(stood));
}

TEST_CASE("smooth: a glass vessel in hand is where the hand has it, not on the layout's nearest pixel, and stands on one once it is let go (Stage 547)") {
	namespace L = lab::optics_layout;
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/boiling_point.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const double frame = 1.0 / 60.0;
	float x = 0, y = 0;
	const auto left = [&]() {
		const lab::OpticsScene &scene = ui->optics();
		const int b = lab::optics_body(scene, "water");
		REQUIRE(b >= 0);
		return scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::RECT) * 4];
	};
	ui->frame(frame);
	REQUIRE(ui->locate("item:water", x, y));
	const float stood = left();
	ui->pointer(x, y, true, 0);
	ui->pointer(x, y, false, 0); // picked up
	CHECK(left() == doctest::Approx(stood).epsilon(1e-5)); // from where it stood
	for (int k = 0; k < 20; ++k) {
		ui->frame(frame);
	}
	// a tenth of a pixel of the screen at a time: so much at a time it goes
	const float from = left();
	float last = from;
	for (int k = 1; k <= 60; ++k) {
		ui->pointer(x + 0.1f * static_cast<float>(k), y, false, 0);
		ui->frame(frame);
		const float now = left();
		CHECK(now - last == doctest::Approx(0.1f).epsilon(0.05));
		last = now;
	}
	ui->key(lab::Ui::KeyEscape);
	for (int k = 0; k < 20; ++k) {
		ui->frame(frame);
		CHECK(std::fabs(left() - last) < 2.0f);
		last = left();
	}
	CHECK(last == doctest::Approx(stood).epsilon(1e-6)); // and there again
}

// (Stage 557) a balance stands with its middle under what is on its pan: it goes there from its own place, and to where the lab puts it down
TEST_CASE("smooth: an instrument goes to its place under what is stood on it, and from under it, not there at once (Stage 557)") {
	std::string why, missed;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/beer.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const double frame = 1.0 / 60.0;
	float rect[4] = {};
	const std::string meter = "spec", vessel = "c0";
	const auto middle = [&]() {
		REQUIRE(body_of(ui->optics(), meter + "/case", rect));
		return rect[0] + 0.5f * rect[2];
	};
	for (int k = 0; k < 30; ++k) {
		ui->frame(frame);
	}
	const auto goes = [&](float was) { // the largest step of a frame's in half a second, and the way gone
		float last = was, most = 0.0f;
		for (int k = 0; k < 30; ++k) {
			const float now = middle();
			most = std::max(most, std::fabs(now - last));
			last = now;
			ui->frame(frame);
		}
		return std::pair{ most, std::fabs(last - was) };
	};
	REQUIRE_MESSAGE(lab::drag(*ui, "item:" + meter, "square:12,26", missed), missed); // from the cabinet
	for (int k = 0; k < 30; ++k) {
		ui->frame(frame);
	}
	const float own = middle();
	REQUIRE_MESSAGE(lab::drag(*ui, "item:" + vessel, "item:" + meter, missed), missed);
	const auto [on_step, on_way] = goes(own);
	MESSAGE("under a cuvette it stands " << on_way << " px from its own place, its largest step " << on_step);
	REQUIRE(on_way > 2.0f);
	CHECK(on_step < 0.3f * on_way);
	const float under = middle();
	REQUIRE_MESSAGE(lab::drag(*ui, "item:" + vessel, "square:40,27", missed), missed);
	const auto [off_step, off_way] = goes(under);
	CHECK(off_way > 2.0f); // (where the lab puts it down, a square over)
	CHECK(off_step < 0.3f * off_way);
}
