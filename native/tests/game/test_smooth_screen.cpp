// A screen's play walked for what changes at once (Stage 526, GAME_SPEC §12.8, §18 SM1; lab/smooth_screen.hpp): the
// screen that plays a frame again stands where the first stood, a hand at work and all.
#include "lab/smooth_screen.hpp"

#include "lab/play.hpp"
#include "lab/verify.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <functional>
#include <atomic>
#include <cmath>
#include <fstream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "reach.hpp"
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

// (Stage 644) a thing of the lab's place in the scene's table, by its name (-1: none)
int thing_index(const lab::OpticsScene &scene, const std::string &name) {
	namespace L = lab::optics_layout;
	const float tag = static_cast<float>(1 + (std::hash<std::string>{}(name) % ((1u << 20) - 1)));
	for (int b = 0; !scene.table.empty() && b < static_cast<int>(scene.table[0]); ++b) {
		if (scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::IDS) * 4] == tag) {
			return b;
		}
	}
	return -1;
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
	REQUIRE(reach::locate(*ui, "item:water", at, stands));
	REQUIRE_MESSAGE(lab::drag(*ui, "item:burner_a", "item:water", missed), missed);
	REQUIRE(reach::locate(*ui, "item:water", at, up)); // (pressed where it comes to stand, from the first)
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
	REQUIRE(reach::locate(*ui, "item:burner_a", x, y));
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
	REQUIRE(reach::locate(*ui, "cabinet", x, y)); // back to the cabinet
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
	REQUIRE(ui->locate("booknote:supplies", x, y)); // (Stage 679) Supplies pinned open, to be carried back over
	ui->pointer(x, y, true, 0);
	ui->pointer(x, y, false, 0);
	REQUIRE(reach::locate(*ui, "item:burner_b", x, y));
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

// (Stage 671, GAME_SPEC §13.1; Stage 588's fix-forward) a supply taken from the cabinet is the hand's at its click, before
// the pointer moves (Stage 588 had made it wait for the pointer, as an item standing on the bench waits: its change of
// layer and the hand's ease came in its carry's first frames, torn: main's carry records); one standing on the bench
// still stands until the pointer moves it (Stage 588's test, above)
TEST_CASE("smooth: a supply taken from the cabinet is the hand's at its click, before the pointer moves (Stage 671)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/boiling_point.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const double frame = 1.0 / 60.0;
	namespace L = lab::optics_layout;
	const auto layer = [&](const std::string &name) {
		const float tag = static_cast<float>(1 + (std::hash<std::string>{}(name) % ((1u << 20) - 1)));
		const lab::OpticsScene &scene = ui->optics();
		for (int b = 0; !scene.table.empty() && b < static_cast<int>(scene.table[0]); ++b) {
			const size_t at = static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS) * 4;
			if (scene.table[at + static_cast<size_t>(L::IDS) * 4] == tag) {
				return static_cast<int>(scene.table[at + static_cast<size_t>(L::REFRACT) * 4 + 1]);
			}
		}
		return -1;
	};
	float x = 0, y = 0;
	ui->frame(frame);
	REQUIRE(reach::locate(*ui, "item:burner_b", x, y)); // (Stage 679: Supplies opened by its booknote)
	ui->pointer(x, y, true, 0);
	ui->pointer(x, y, false, 0); // a click: a copy of what the box holds in hand, the pointer still
	const std::string taken = ui->lab().last_taken();
	REQUIRE(!taken.empty());
	for (int k = 0; k < 20; ++k) {
		ui->frame(frame);
		CHECK(layer(taken + "/body") == 1); // (the hand's layer from its first frame)
	}
}

TEST_CASE("smooth: what is let go goes from the hand to its place, and is pressed where it stands (Stage 547)") {
	std::string why, missed;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/boiling_point.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const double frame = 1.0 / 60.0;
	float x = 0, y = 0, rect[4] = {};
	ui->frame(frame);
	REQUIRE_MESSAGE(lab::drag(*ui, "item:burner_a", "item:water", missed), missed);
	REQUIRE(reach::locate(*ui, "item:burner_a", x, y));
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
	REQUIRE(reach::locate(*ui, "item:burner_a", again_x, again_y));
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
	REQUIRE(reach::locate(*ui, "item:water", x, y));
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
	REQUIRE(reach::locate(*ui, "item:water", x, y));
	const float stood = left();
	ui->pointer(x, y, true, 0);
	ui->pointer(x, y, false, 0); // picked up
	CHECK(left() == doctest::Approx(stood).epsilon(1e-5)); // from where it stood
	// (Stage 557) lifted clear of where it stood, straight up: then it is the hand's
	const float up = 200.0f; // (the view zoomed: half its width drawn)
	for (int k = 1; k <= 20; ++k) {
		ui->pointer(x, y - up * static_cast<float>(k) / 20.0f, false, 0);
		ui->frame(frame);
		CHECK(left() == doctest::Approx(stood).epsilon(1e-5));
	}
	for (int k = 0; k < 20; ++k) {
		ui->frame(frame);
	}
	// a tenth of a pixel of the screen at a time: so much at a time it goes
	const float from = left();
	float last = from;
	for (int k = 1; k <= 60; ++k) {
		ui->pointer(x + 0.1f * static_cast<float>(k), y - up, false, 0);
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

// (Stage 557, the user) an instrument stays on its own squares as what it holds changes: what is put on its pan or in its
// well goes to its middle, the smaller to the larger (the lab sets a cuvette by whole squares, half a square from it)
TEST_CASE("smooth: an instrument stays on its squares as a cuvette is put in it and taken out, and the cuvette goes to its middle (Stage 557)") {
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
	const auto held = [&]() {
		const lab::OpticsScene &scene = ui->optics();
		const int b = lab::optics_body(scene, vessel);
		REQUIRE(b >= 0);
		const float *r = &scene.table[static_cast<size_t>(lab::optics_layout::HEADER_VECS + b * lab::optics_layout::BODY_VECS + lab::optics_layout::RECT) * 4];
		return r[0] + 0.5f * r[2];
	};
	for (int k = 0; k < 30; ++k) {
		ui->frame(frame);
	}
	REQUIRE_MESSAGE(lab::drag(*ui, "item:" + meter, "square:12,26", missed), missed); // from the cabinet
	for (int k = 0; k < 30; ++k) {
		ui->frame(frame);
	}
	const float own = middle();
	const auto stays = [&]() { // half a second: it does not move
		float most = 0.0f;
		for (int k = 0; k < 30; ++k) {
			most = std::max(most, std::fabs(middle() - own));
			ui->frame(frame);
		}
		return most;
	};
	REQUIRE_MESSAGE(lab::drag(*ui, "item:" + vessel, "item:" + meter, missed), missed);
	CHECK(stays() < 0.01f);
	MESSAGE("in it, the cuvette's middle is " << held() - own << " px from the instrument's");
	CHECK(std::fabs(held() - own) < 0.5f);
	REQUIRE_MESSAGE(lab::drag(*ui, "item:" + vessel, "square:40,27", missed), missed);
	CHECK(stays() < 0.01f);
}

// (Stage 557, the user) a flame takes for its floor what stands over it on its own layer: not what is held before it
TEST_CASE("smooth: a flame keeps its shape behind a beaker held low before it (Stage 557)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "water", "at": [14, 7], "kind": "vessel", "volume_ml": 50, "wall": "glass", "glassware": "beaker", "wall_g": 40, "contents": {"water": {"g": 20}}},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	for (const char *c : { R"({"do": "place", "item": "burner", "at": [20, 7]})", R"({"do": "valve", "burner": "burner", "to": 1})" }) {
		REQUIRE_MESSAGE(ui->lab().command(c, why), c << ": " << why);
	}
	const double frame = 1.0 / 60.0;
	for (int k = 0; k < 30; ++k) {
		ui->frame(frame);
	}
	float free_flame[4] = {}, flame[4] = {};
	REQUIRE(body_of(ui->optics(), "burner/flame", free_flame));
	const lab::OpticsScene &scene = ui->optics();
	const int b = lab::optics_body(scene, "water");
	REQUIRE(b >= 0);
	const float *r = &scene.table[static_cast<size_t>(lab::optics_layout::HEADER_VECS + b * lab::optics_layout::BODY_VECS + lab::optics_layout::RECT) * 4];
	float x = 0, y = 0;
	REQUIRE(reach::locate(*ui, "item:water", x, y));
	const float below = r[1] + r[3] - y; // (its foot under the pointer)
	const float tx = free_flame[0] + 0.5f * free_flame[2], ty = free_flame[1] + 0.4f * free_flame[3] - below; // its foot in the flame
	ui->pointer(x, y, true, 0);
	ui->frame(frame);
	float most = 0.0f;
	for (int k = 1; k <= 60; ++k) {
		const float u = std::min(1.0f, static_cast<float>(k) / 40.0f);
		ui->pointer(x + (tx - x) * u, y + (ty - y) * u, true, 0);
		ui->frame(frame);
		REQUIRE(body_of(ui->optics(), "burner/flame", flame));
		most = std::max({ most, std::fabs(flame[1] - free_flame[1]), std::fabs(flame[3] - free_flame[3]) });
	}
	MESSAGE("held before it, its foot in the flame: the flame's box moved by " << most << " px at most");
	CHECK(most < 0.01f);
	ui->key(lab::Ui::KeyEscape);
}

// (Stage 557) what stands on a vessel goes with it: in hand, and on its way from the hand to where it is put down
TEST_CASE("smooth: a stopper goes with its flask in the hand and as it is put down, and is nowhere else meanwhile (Stage 557)") {
	std::string why, missed;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/dumas.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const double frame = 1.0 / 60.0;
	REQUIRE_MESSAGE(lab::drag(*ui, "item:stopper", "item:flask", missed), missed);
	for (int k = 0; k < 30; ++k) {
		ui->frame(frame);
	}
	float flask[4] = {}, stopper[4] = {}, x = 0, y = 0;
	const auto apart = [&]() { // the stopper's middle and top from the flask's
		const lab::OpticsScene &scene = ui->optics();
		const int b = lab::optics_body(scene, "flask");
		REQUIRE(b >= 0);
		std::copy_n(&scene.table[static_cast<size_t>(lab::optics_layout::HEADER_VECS + b * lab::optics_layout::BODY_VECS + lab::optics_layout::RECT) * 4], 4, flask);
		REQUIRE(body_of(scene, "stopper/body", stopper));
		return std::pair{ stopper[0] + 0.5f * stopper[2] - flask[0] - 0.5f * flask[2], stopper[1] - flask[1] };
	};
	const auto [across, above] = apart();
	const float stood = flask[0];
	float most = 0.0f;
	const auto with_it = [&]() {
		const auto [dx, dy] = apart();
		most = std::max({ most, std::fabs(dx - across), std::fabs(dy - above) });
	};
	REQUIRE(reach::locate(*ui, "item:flask", x, y));
	ui->pointer(x, y, true, 0);
	ui->frame(frame);
	for (int k = 1; k <= 20; ++k) {
		ui->pointer(x + 12.0f * static_cast<float>(k), y - 4.0f * static_cast<float>(k), true, 0);
		ui->frame(frame);
		with_it();
	}
	MESSAGE("carried, the stopper is at most " << most << " px from its place on the flask");
	CHECK(flask[0] > stood + 150.0f); // (in hand)
	CHECK(most < 1.1f); // (a glass vessel's axis stands on a whole pixel, and leaves it in hand)
	most = 0.0f;
	ui->pointer(x + 240.0f, y - 80.0f, false, 0);
	for (int k = 0; k < 30; ++k) {
		with_it();
		ui->frame(frame);
	}
	CHECK(most < 1.1f); // and as it is put down
}

// (Stage 557) what is let go over an instrument comes to stand on it in front of it all the way, never behind its case at once
TEST_CASE("smooth: a cuvette let go over a spectrophotometer passes in front of it to where it stands (Stage 557)") {
	namespace L = lab::optics_layout;
	std::string why, missed;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/beer.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const double frame = 1.0 / 60.0;
	REQUIRE_MESSAGE(lab::drag(*ui, "item:spec", "square:12,26", missed), missed);
	for (int k = 0; k < 30; ++k) {
		ui->frame(frame);
	}
	float from_x = 0, from_y = 0, to_x = 0, to_y = 0;
	REQUIRE(reach::locate(*ui, "item:c0", from_x, from_y));
	REQUIRE(reach::locate(*ui, "item:spec", to_x, to_y));
	ui->pointer(from_x, from_y, true, 0);
	ui->frame(frame);
	for (int k = 1; k <= 20; ++k) {
		const float u = static_cast<float>(k) / 20.0f;
		ui->pointer(from_x + (to_x - from_x) * u, from_y + (to_y - from_y) * u, true, 0);
		ui->frame(frame);
	}
	ui->pointer(to_x, to_y, false, 0);
	int over = 0, behind = 0;
	float layer = -1.0f;
	for (int k = 0; k < 30; ++k) {
		const lab::OpticsScene &scene = ui->optics();
		const int b = lab::optics_body(scene, "c0");
		REQUIRE(b >= 0);
		const float *body = &scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS) * 4], *at = body + L::RECT * 4;
		layer = body[L::REFRACT * 4 + 1];
		float its[4] = {};
		REQUIRE(body_of(scene, "spec/case", its));
		const bool meets = at[0] < its[0] + its[2] && its[0] < at[0] + at[2] && at[1] + at[3] > its[1] + 1.0f && at[1] < its[1] + its[3];
		over += meets ? 1 : 0;
		behind += meets && layer < 1.0f ? 1 : 0;
		ui->frame(frame);
	}
	CHECK(over > 2); // (it is let go over the case)
	CHECK(behind == 0);
	CHECK(layer == 0.0f); // (it stands on the bench's layer in the end)
}

// (Stage 558, GAME_SPEC §12.8, §13 centrifuge) a lid turns on its hinge over half a second: it was up or down at once
TEST_CASE("smooth: a centrifuge's lid is let down and raised over half a second, and turns back from where it stands (Stage 558)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/spin_a_solution.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const double frame = 1.0 / 60.0;
	float lid[4] = {};
	const auto clicked = [&](const char *what) {
		float x = 0, y = 0;
		REQUIRE_MESSAGE(reach::locate(*ui, what, x, y), what);
		ui->pointer(x, y, false, 0);
		ui->pointer(x, y, true, 0);
		ui->pointer(x, y, false, 0);
	};
	const auto tall = [&] { return body_of(ui->optics(), "ultra/lid", lid) ? lid[3] : 0.0f; };
	ui->frame(frame);
	const float open = tall(); // (a bench opened has it where it stands)
	REQUIRE(open > 0.0f);
	clicked("item:ultra");
	for (int k = 0; k < 20; ++k) {
		ui->frame(frame);
		CHECK(tall() == doctest::Approx(open));
	}
	const auto turns = [&](int frames, bool down) { // how tall it comes to be, never by more than a tenth a frame
		float last = tall();
		for (int k = 0; k < frames; ++k) {
			ui->frame(frame);
			const float now = tall();
			CHECK((down ? last - now : now - last) >= -1e-3f);
			CHECK(std::abs(now - last) < 0.1f * open);
			last = now;
		}
		return last;
	};
	clicked("lid:ultra");
	const float shut = turns(40, true);
	CHECK(shut < 0.5f * open);
	clicked("lid:ultra");
	const float half = turns(15, false);
	CHECK(half > shut + 0.2f * (open - shut));
	CHECK(half < open - 0.2f * (open - shut));
	clicked("lid:ultra"); // turned round half way
	CHECK(turns(40, true) == doctest::Approx(shut));
}

TEST_CASE("smooth: a screw cap is put on and taken off over a third of a second, from nothing about the mouth, and turns back from where it is (Stage 644)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/emulsion.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const double frame = 1.0 / 60.0;
	const auto clicked = [&](const char *what) {
		float x = 0, y = 0;
		REQUIRE_MESSAGE(reach::locate(*ui, what, x, y), what);
		ui->pointer(x, y, false, 0);
		ui->pointer(x, y, true, 0);
		ui->pointer(x, y, false, 0);
	};
	float cap[4] = {};
	const auto wide = [&] { return body_of(ui->optics(), "tube_a/cap", cap) ? cap[2] : 0.0f; };
	ui->frame(frame);
	REQUIRE(wide() == 0.0f); // (uncapped as the bench opens)
	{ // (chosen by the right button: its controls shown, the tube left standing)
		float x = 0, y = 0;
		REQUIRE(reach::locate(*ui, "item:tube_a", x, y));
		ui->pointer(x, y, false, lab::Ui::ModRight);
		ui->pointer(x, y, true, lab::Ui::ModRight);
		ui->pointer(x, y, false, lab::Ui::ModRight);
	}
	for (int k = 0; k < 10; ++k) { // (a while uncapped first: seen so, a cap put on later is put on, not first seen on)
		ui->frame(frame);
	}
	clicked("screw:tube_a");
	std::vector<float> grew{ wide() };
	for (int k = 0; k < 30; ++k) { // on: it grows, by no more than a tenth of itself a frame
		ui->frame(frame);
		grew.push_back(wide());
	}
	const float full = grew.back();
	REQUIRE(full > 0.0f);
	for (size_t k = 1; k < grew.size(); ++k) {
		CHECK(grew[k] >= grew[k - 1] - 1e-3f);
		CHECK(grew[k] - grew[k - 1] < 0.1f * full);
	}
	float last = wide();
	last = wide();
	for (int k = 0; k < 30; ++k) {
		ui->frame(frame);
		CHECK(std::abs(wide() - last) < 1e-3f); // (on, it stands)
	}
	clicked("screw:tube_a"); // off
	const auto steps = [&](int frames, bool off) {
		float was = wide();
		for (int k = 0; k < frames; ++k) {
			ui->frame(frame);
			const float now = wide();
			CHECK((off ? was - now : now - was) >= -1e-3f);
			CHECK(std::abs(now - was) < 0.1f * full);
			was = now;
		}
		return was;
	};
	const float some = steps(8, true);
	CHECK(some > 0.1f * full);
	CHECK(some < 0.9f * full);
	clicked("screw:tube_a"); // on again, half way: from where it is
	CHECK(steps(30, false) == doctest::Approx(full));
	clicked("screw:tube_a");
	CHECK(steps(30, true) == 0.0f);
}

// (Stage 644) the walk found a tube gone at once as it was let go over a centrifuge, and one taken out there at once beside it
TEST_CASE("smooth: a tube goes down into a centrifuge's rotor behind its housing, and comes up out of it to where it is put, never cut off or shown at once (Stage 644)") {
	// (soap's tube C, of clear water: its picture is the one that showed the hand's layer handed to the bench's)
	for (const auto &[bench, name] : { std::pair{ "emulsion", "tube_a" }, std::pair{ "soap", "tube_c" } }) {
		CAPTURE(bench);
		const std::string item = std::string("item:") + name;
		std::string why;
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(read(std::string("data/benches/") + bench + ".json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		const double frame = 1.0 / 60.0;
		const auto clicked = [&](const char *what) {
			float x = 0, y = 0;
			REQUIRE_MESSAGE(reach::locate(*ui, what, x, y), what);
			ui->pointer(x, y, false, 0);
			ui->pointer(x, y, true, 0);
			ui->pointer(x, y, false, 0);
		};
		for (int k = 0; k < 40; ++k) { // (its lid open as the bench opens)
			ui->frame(frame);
		}
		float housing[4] = {};
		REQUIRE(body_of(ui->optics(), "centrifuge/housing", housing));
		const auto tube = [&](float r[4]) {
			const lab::OpticsScene &scene = ui->optics();
			const int b = lab::optics_body(scene, name);
			if (b < 0) {
				return false;
			}
			std::copy_n(&scene.table[static_cast<size_t>(lab::optics_layout::HEADER_VECS + b * lab::optics_layout::BODY_VECS + lab::optics_layout::RECT) * 4], 4, r);
			return true;
		};
		// in: seen all the way until it is wholly behind the housing's front, never by a jump
		{ // carried there as a hand does, over half a second
			float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
			REQUIRE(reach::locate(*ui, item.c_str(), x0, y0));
			REQUIRE(reach::locate(*ui, "item:centrifuge", x1, y1));
			clicked(item.c_str()); // (taken up by a click, put down by another)
			ui->frame(frame);
			for (int k = 1; k <= 30; ++k) {
				const float u = static_cast<float>(k) / 30.0f;
				ui->pointer(x0 + (x1 - x0) * u, y0 + (y1 - y0) * u, false, 0);
				ui->frame(frame);
			}
			ui->pointer(x1, y1, true, 0);
			ui->pointer(x1, y1, false, 0);
		}
		const auto place_of = [&](const char *id) {
			for (const lab::ItemView &v : ui->lab().view().items) {
				if (v.id == id) {
					return v.place;
				}
			}
			return std::string();
		};
		REQUIRE(place_of(name) == "held");
		float last[4] = {}, now[4] = {};
		REQUIRE(tube(last));
		// between the lid standing at the back and the housing's front: on a layer, what is given later is in front
		const auto between = [&] {
			const lab::OpticsScene &scene = ui->optics();
			const int t = lab::optics_body(scene, name), lid = thing_index(scene, "centrifuge/lid"), front = thing_index(scene, "centrifuge/housing");
			return lid >= 0 && lid < t && t < front;
		};
		int seen = 0;
		float lid[4] = {}, highest = 1.0e9f; // (its foot's highest: clear over the lid standing open, where the hand's layer gives it to the bench's)
		REQUIRE(body_of(ui->optics(), "centrifuge/lid", lid));
		for (int k = 0; k < 60; ++k) {
			ui->frame(frame);
			if (!tube(now)) {
				break;
			}
			highest = std::min(highest, now[1] + now[3]);
			if (k >= 10) { // (past the hand's 0.15 s: going down)
				CHECK(between());
			}
			if (k == 12) { // (the centrifuge taken up by a click as the tube goes down, as the walk does: its lid stays behind it)
				clicked("item:centrifuge");
			}
			++seen;
			CHECK(std::hypot(now[0] - last[0], now[1] - last[1]) < 0.5f * now[3]); // (as a landing goes: no jump)
			std::copy_n(now, 4, last);
		}
		MESSAGE("in: seen for " << seen << " frames; at last its top " << last[1] << ", the housing's " << housing[1]);
		CHECK(seen >= 20);
		CHECK(highest < lid[1]); // (the walk found a tube's tip in front of the lid showing the wall, then the lid, at once)
		CHECK(last[1] > housing[1]); // (gone only once it was all behind the housing)
		CHECK_FALSE(tube(now));
		clicked("item:centrifuge"); // (put down again where it stood)
		for (int k = 0; k < 30; ++k) {
			ui->frame(frame);
		}
		// out: from behind the housing, up and to the bench (the centrifuge chosen by the right button, its controls shown)
		{
			float x = 0, y = 0;
			REQUIRE(reach::locate(*ui, "item:centrifuge", x, y));
			ui->pointer(x, y, false, lab::Ui::ModRight);
			ui->pointer(x, y, true, lab::Ui::ModRight);
			ui->pointer(x, y, false, lab::Ui::ModRight);
		}
		ui->frame(frame);
		clicked("unload:centrifuge");
		ui->frame(frame);
		REQUIRE(tube(last));
		CHECK(last[1] > housing[1]); // (where it went in: behind the housing)
		CHECK(between());
		// and once it stands in its place, its picture as it was the frame before: the walk found a tube of clear liquid that
		// came down on the hand's layer, a gap nearer the eye, showing the wall behind it bent otherwise, changed at once as it
		// was handed to the bench's
		double seen_was[6] = {};
		bool have = false; // (a frame before, read)
		for (int k = 0; k < 60; ++k) {
			ui->frame(frame);
			REQUIRE(tube(now));
			if (k < 15) { // (coming up, before the hand takes it: 0.3 s)
				CHECK(between());
			}
			CHECK(std::hypot(now[0] - last[0], now[1] - last[1]) < 0.5f * now[3]); // (as a landing goes: no jump)
			double seen_now[6] = {};
			const int x = static_cast<int>(now[0] + 0.5f * now[2]);
			lab::optics_area_truth(ui->optics(), x, static_cast<int>(now[1] + 0.5f * now[3]), 1, seen_now);
			lab::optics_area_truth(ui->optics(), x, static_cast<int>(now[1] + 0.8f * now[3]), 1, seen_now + 3);
			if (have && now[0] == last[0] && now[1] == last[1]) {
				for (int c = 0; c < 6; ++c) {
					CHECK(seen_now[c] == doctest::Approx(seen_was[c]).epsilon(1e-6));
				}
			}
			have = true;
			std::copy_n(seen_now, 6, seen_was);
			std::copy_n(now, 4, last);
		}
		for (int k = 0; k < 5; ++k) {
			ui->frame(frame);
			REQUIRE(tube(now));
			CHECK(now[0] == doctest::Approx(last[0])); // (and it stands)
		}
	}
}

// (Stage 588, GAME_SPEC §12.5 "A flame comes and goes") its valve shut, a burner's flame is drawn going out over FLAME_S of
// the lab's clock, as it last burned (its temperature the lit flame's), and is gone after
TEST_CASE("smooth: a flame shut off goes out over a quarter of a second, as it last burned, and is gone after (Stage 588)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	for (const char *c : { R"({"do": "place", "item": "burner", "at": [20, 7]})", R"({"do": "valve", "burner": "burner", "to": 1})" }) {
		REQUIRE_MESSAGE(ui->lab().command(c, why), c << ": " << why);
	}
	const double frame = 1.0 / 60.0;
	namespace L = lab::optics_layout;
	const auto kelvin = [&](const lab::OpticsScene &scene, int b) {
		return scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::KELVIN_VEC) * 4 + L::KELVIN_PART];
	};
	const auto flame_body = [&](const lab::OpticsScene &scene) {
		const float tag = static_cast<float>(1 + (std::hash<std::string>{}("burner/flame") % ((1u << 20) - 1)));
		for (int b = 0; !scene.table.empty() && b < static_cast<int>(scene.table[0]); ++b) {
			if (scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::IDS) * 4] == tag) {
				return b;
			}
		}
		return -1;
	};
	for (int k = 0; k < 30; ++k) {
		ui->frame(frame);
	}
	float lit[4] = {};
	REQUIRE(body_of(ui->optics(), "burner/flame", lit));
	const int b0 = flame_body(ui->optics());
	REQUIRE(b0 >= 0);
	const float lit_k = kelvin(ui->optics(), b0);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "valve", "burner": "burner", "to": 0})", why), why);
	int frames_shown = 0;
	float before = lit[3], most_step = 0.0f;
	for (int k = 0; k < 40; ++k) {
		ui->frame(frame);
		float r[4] = {};
		if (!body_of(ui->optics(), "burner/flame", r)) {
			break;
		}
		++frames_shown;
		CHECK(kelvin(ui->optics(), flame_body(ui->optics())) == doctest::Approx(lit_k)); // (as it last burned)
		most_step = std::max(most_step, std::fabs(r[3] - before));
		before = r[3];
	}
	MESSAGE("shut, the flame was drawn " << frames_shown << " frames more, its height by " << most_step << " px a frame at most of " << lit[3]);
	CHECK(frames_shown >= 10); // (0.25 s of the lab's clock at 60 frames a second, give or take a step: a frame's step is
	CHECK(frames_shown <= 20); // the frame's share of it, and halves with it)
}

// (Stage 588, GAME_SPEC §13.1) a click picks a burner up (Stage 27), but it stands where it stood, among the rest in their
// order, until the pointer moves it: clicked for its valve, its flame stayed behind a gauze over it
TEST_CASE("smooth: a burner clicked stands where it stood, its bodies as they were, until the pointer moves it (Stage 588)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "water", "at": [14, 7], "kind": "vessel", "volume_ml": 50, "wall": "glass", "glassware": "beaker", "wall_g": 40, "contents": {"water": {"g": 20}}},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	for (const char *c : { R"({"do": "place", "item": "burner", "at": [20, 7]})", R"({"do": "valve", "burner": "burner", "to": 1})" }) {
		REQUIRE_MESSAGE(ui->lab().command(c, why), c << ": " << why);
	}
	const double frame = 1.0 / 60.0;
	for (int k = 0; k < 30; ++k) {
		ui->frame(frame);
	}
	namespace L = lab::optics_layout;
	const auto row = [&](const lab::OpticsScene &scene, int b) {
		const size_t at = static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS) * 4;
		return std::vector<float>(scene.table.begin() + static_cast<long>(at + L::RECT * 4), scene.table.begin() + static_cast<long>(at + (L::IDS + 1) * 4));
	};
	const auto index_of = [&](const lab::OpticsScene &scene) {
		const float tag = static_cast<float>(1 + (std::hash<std::string>{}("burner/body") % ((1u << 20) - 1)));
		for (int b = 0; !scene.table.empty() && b < static_cast<int>(scene.table[0]); ++b) {
			if (scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::IDS) * 4] == tag) {
				return b;
			}
		}
		return -1;
	};
	const int stood = index_of(ui->optics());
	REQUIRE(stood >= 0);
	const std::vector<float> was = row(ui->optics(), stood);
	float x = 0, y = 0;
	REQUIRE(reach::locate(*ui, "item:burner", x, y));
	ui->pointer(x, y, true, 0);
	ui->frame(frame);
	ui->pointer(x, y, false, 0); // (a click: it is carried, Stage 27)
	for (int k = 0; k < 20; ++k) {
		ui->frame(frame);
		REQUIRE(index_of(ui->optics()) == stood); // (in its place in the order)
		CHECK(row(ui->optics(), stood) == was);
	}
	for (int k = 1; k <= 20; ++k) { // moved, it is the hand's, and goes with the pointer
		ui->pointer(x + 3.0f * static_cast<float>(k), y, false, 0);
		ui->frame(frame);
	}
	const int carried = index_of(ui->optics());
	REQUIRE(carried >= 0);
	CHECK(row(ui->optics(), carried)[0] > was[0] + 10.0f);
	ui->key(lab::Ui::KeyEscape);
}

#include "../support/pupil.hpp"
// (Stage 664, GAME_SPEC §12.5 "A flame comes and goes"; rate's SM1 row 10, its monitor lighting its burner again) a
// flame's heat comes and goes with its light: its shimmer grows from none as it is lit, and fades to none as it goes out
TEST_CASE("smooth: a flame's shimmer comes and goes with its light, lit and shut (Stage 664)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "place", "item": "burner", "at": [20, 7]})", why), why);
	const double frame = 1.0 / 60.0;
	for (int k = 0; k < 30; ++k) {
		ui->frame(frame); // (the screen has drawn it out before it is lit)
	}
	// its shimmer: how far the wall is seen moved past the air over and about the burner, summed over a lattice there
	// (pixels), at the phase it is drawn at
	lab::OpticsFrames frames(0, 0, 1, 1);
	const auto shimmer = [&]() {
		float at[4] = {};
		REQUIRE(body_of(ui->optics(), "burner/body", at));
		double sum = 0.0, b[2];
		for (double y = at[1] + at[3]; y > at[1] - 12.0 * at[2]; y -= 4.0) {
			for (double x = at[0] - 2.0 * at[2]; x < at[0] + 3.0 * at[2]; x += 4.0) {
				frames.bend(ui->optics(), x, y, b);
				sum += std::hypot(b[0], b[1]);
			}
		}
		return sum;
	};
	const auto watch = [&](const char *valve, int count, double &first, double &most_step, double &last) {
		REQUIRE_MESSAGE(ui->lab().command(valve, why), why);
		double was = shimmer();
		first = -1.0;
		most_step = 0.0;
		for (int k = 0; k < count; ++k) {
			ui->frame(frame);
			const double now = shimmer();
			first = first < 0.0 ? now : first;
			most_step = std::max(most_step, std::fabs(now - was));
			was = now;
		}
		last = was;
	};
	double first = 0.0, step_lit = 0.0, lit = 0.0, step_out = 0.0, out = 0.0, ignored = 0.0;
	watch(R"({"do": "valve", "burner": "burner", "to": 1})", 60, first, step_lit, lit);
	MESSAGE("lit: its shimmer " << first << " (pixels summed) at its first frame, " << lit << " a second on; a frame's step at most " << step_lit);
	REQUIRE(lit > 0.0);
	CHECK(first < 0.3 * lit); // (none at once: a quarter of a second of the lab's clock to come, give or take a step)
	CHECK(step_lit < 0.3 * lit);
	watch(R"({"do": "valve", "burner": "burner", "to": 0})", 60, ignored, step_out, out);
	MESSAGE("shut: a frame's step at most " << step_out << ", " << out << " px a second on");
	CHECK(step_out < 0.3 * lit);
	CHECK(out == 0.0);
	// lit after the lab has run on undrawn (a step longer than a frame, a burner a monitor lights within it: rate's step 10): none of
	// that time is the flame's, so its first frame has none of it
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "wait", "seconds": 0.2})", why), why);
	watch(R"({"do": "valve", "burner": "burner", "to": 1})", 60, first, step_lit, lit);
	MESSAGE("lit again after 0.2 s of the lab's undrawn: " << first << " at its first frame, a frame's step at most " << step_lit << ", " << lit << " a second on");
	CHECK(first == 0.0);
	CHECK(step_lit < 0.3 * lit);
}

// (Stage 646, dumas's SM1 row 12 "Out of the bath") a flask lifted out of the water bath rises out of it, the bath's level
// falling as it rises, and goes to where it is put down with its stopper: it was back in the bath on the frame it was let go
// (the click that put it down set its rise back), and the bath's level fell at once at the drop
TEST_CASE("smooth: a flask lifted out of a bath rises out of it and goes on from there (Stage 646)") {
	pupil::Pupil p("data/benches/dumas.json", "data/tutorials/dumas.json");
	p.last_step = 10;
	pupil::follow_through(p, 20000);
	for (int k = 0; k < 30; ++k) {
		p.ui->frame(1.0 / 60.0);
	}
	struct Seen {
		float flask[4] = {}, stopper[4] = {};
		float level = 0.0f;
		std::string place;
	};
	std::vector<Seen> seen;
	const auto look = [&]() {
		const lab::OpticsScene &scene = p.ui->optics();
		namespace L = lab::optics_layout;
		Seen s;
		const int fb = lab::optics_body(scene, "flask"), bb = lab::optics_body(scene, "bath");
		REQUIRE(fb >= 0);
		REQUIRE(bb >= 0);
		std::copy_n(&scene.table[static_cast<size_t>(L::HEADER_VECS + fb * L::BODY_VECS + L::RECT) * 4], 4, s.flask);
		REQUIRE(body_of(scene, "stopper/body", s.stopper));
		s.level = scene.shapes[static_cast<size_t>(bb * L::SHAPE_BLOCK * 4 + 15)]; // (its liquid's level, cm along up)
		s.place = p.item("flask").place;
		seen.push_back(s);
	};
	look();
	p.on_frame = [&](double seconds) {
		p.ui->frame(seconds);
		look();
	};
	lab::TutorialGesture g;
	g.drag = true;
	g.what = "item:flask";
	g.to = "square:27,22";
	p.person(g);
	p.on_frame = nullptr;
	for (int k = 0; k < 30; ++k) {
		p.ui->frame(1.0 / 60.0);
		look();
	}
	REQUIRE(seen.back().place == "bench");
	float most_move = 0.0f, most_apart = 0.0f, most_fall = 0.0f, most_rise = 0.0f, lowest = 1.0e9f;
	for (size_t k = 1; k < seen.size(); ++k) {
		const Seen &a = seen[k - 1], &b = seen[k];
		most_move = std::max(most_move, std::hypot(b.flask[0] - a.flask[0], b.flask[1] - a.flask[1]));
		most_apart = std::max({ most_apart, std::fabs((b.stopper[0] - b.flask[0]) - (a.stopper[0] - a.flask[0])), std::fabs((b.stopper[1] - b.flask[1]) - (a.stopper[1] - a.flask[1])) });
		most_fall = std::max(most_fall, a.level - b.level);
		most_rise = std::max(most_rise, b.level - a.level);
		lowest = std::min(lowest, b.flask[1]);
	}
	CHECK(lowest < seen.front().flask[1] - 0.5f * seen.front().flask[3]); // (it rose out of the bath: half its height and more)
	CHECK(most_move < 0.25f * seen.front().flask[3]); // (a 165 px jump back into the bath at the drop, 162 px tall)
	CHECK(most_apart < 0.5f); // (its stopper with it)
	CHECK(seen.back().level < seen.front().level - 1.0f); // (the bath's level fell by what the flask displaced, cm)
	CHECK(most_fall < 0.25f * (seen.front().level - seen.back().level)); // (as it rose: at the drop, all of it in one frame)
	CHECK(most_rise < 1.0e-3f);
}

// (Stage 647, dumas's SM1 step 7 "Stand the flask in the bath") a flask let go over the bath, the panel asking what to do
// with it, is held there by the hand, its foot over the bath's mouth, and stood in it goes down into it, the bath's level
// rising as it goes in: in a view seen closer it was drawn far off on the screen while the panel asked (the pointer is
// then the panel's, in the screen's pixels, and was laid out as the room's), and followed the pointer to the panel's
// button, then glided back
TEST_CASE("smooth: a flask stood in a bath is held over it while the panel asks, and goes down into it (Stage 647)") {
	pupil::Pupil p("data/benches/dumas.json", "data/tutorials/dumas.json");
	p.last_step = 5;
	pupil::follow_through(p, 20000);
	for (int k = 0; k < 30; ++k) {
		p.ui->frame(1.0 / 60.0);
	}
	struct Seen {
		float flask[4] = {}, stopper[4] = {}, bath[4] = {};
		float level = 0.0f;
		std::string place;
	};
	std::vector<Seen> seen;
	const auto look = [&]() {
		const lab::OpticsScene &scene = p.ui->optics();
		namespace L = lab::optics_layout;
		Seen s;
		const int fb = lab::optics_body(scene, "flask"), bb = lab::optics_body(scene, "bath");
		REQUIRE(fb >= 0);
		REQUIRE(bb >= 0);
		std::copy_n(&scene.table[static_cast<size_t>(L::HEADER_VECS + fb * L::BODY_VECS + L::RECT) * 4], 4, s.flask);
		std::copy_n(&scene.table[static_cast<size_t>(L::HEADER_VECS + bb * L::BODY_VECS + L::RECT) * 4], 4, s.bath);
		REQUIRE(body_of(scene, "stopper/body", s.stopper));
		s.level = scene.shapes[static_cast<size_t>(bb * L::SHAPE_BLOCK * 4 + 15)]; // (its liquid's level, cm along up)
		s.place = p.item("flask").place;
		seen.push_back(s);
	};
	look();
	p.on_frame = [&](double seconds) {
		p.ui->frame(seconds);
		look();
	};
	lab::TutorialGesture drag;
	drag.drag = true;
	drag.what = "item:flask";
	drag.to = "item:bath";
	p.person(drag);
	const size_t asked = seen.size(); // (the panel open, the flask over the bath)
	lab::TutorialGesture stand;
	stand.what = "panel:stand";
	p.person(stand);
	p.on_frame = nullptr;
	for (int k = 0; k < 30; ++k) {
		p.ui->frame(1.0 / 60.0);
		look();
	}
	REQUIRE(seen.back().place == "in");
	float most_move = 0.0f, most_apart = 0.0f, most_rise = 0.0f, most_fall = 0.0f;
	for (size_t k = 1; k < seen.size(); ++k) {
		const Seen &a = seen[k - 1], &b = seen[k];
		most_move = std::max(most_move, std::hypot(b.flask[0] - a.flask[0], b.flask[1] - a.flask[1]));
		most_apart = std::max({ most_apart, std::fabs((b.stopper[0] - b.flask[0]) - (a.stopper[0] - a.flask[0])), std::fabs((b.stopper[1] - b.flask[1]) - (a.stopper[1] - a.flask[1])) });
		most_rise = std::max(most_rise, b.level - a.level);
		most_fall = std::max(most_fall, a.level - b.level);
	}
	const Seen &held = seen[asked + 60]; // (the panel asking: a second on)
	CHECK(held.place == "bench");
	CHECK(held.flask[1] + held.flask[3] <= held.bath[1]); // (its foot over the bath's mouth)
	CHECK(std::fabs(held.flask[0] + 0.5f * held.flask[2] - (held.bath[0] + 0.5f * held.bath[2])) < held.bath[2]); // (over it, not off on the screen)
	CHECK(most_move < 0.25f * seen.front().flask[3]); // (450 px to a corner of the screen as the panel opened, 162 px tall)
	CHECK(most_apart < 0.5f); // (its stopper with it)
	CHECK(seen.back().level > seen.front().level + 1.0f); // (the bath's level rose by what the flask displaces, cm)
	CHECK(most_rise < 0.25f * (seen.back().level - seen.front().level)); // (as it went in)
	CHECK(most_fall < 1.0e-3f);
}

// (Stage 652, a fix forward of 646 and 647) what is stood in a vessel from the panel goes down into it traced inside it
// from the first, all of it: its glass is (it stands in the other: on its layer, Stage 83), and its parts were on the
// hand's layer while it landed, HAND_S, then inside at once (SM1: charles 3 and 6 at 0.15 s, ammine 9)
TEST_CASE("smooth: a syringe stood in a beaker from the panel goes down into it with its plunger on its glass's layer (Stage 652)") {
	pupil::Pupil p("data/benches/charles.json", "data/tutorials/charles.json");
	p.last_step = 0;
	pupil::follow_through(p, 20000);
	for (int k = 0; k < 30; ++k) {
		p.ui->frame(1.0 / 60.0);
	}
	struct Seen {
		float glass[4] = {}, beaker[4] = {}, glass_layer = 0.0f, plunger_layer = 0.0f;
		std::string in;
	};
	const auto stand_in = [&](const std::string &beaker) {
		std::vector<Seen> seen;
		const auto look = [&]() {
			const lab::OpticsScene &scene = p.ui->optics();
			namespace L = lab::optics_layout;
			const float plunger_tag = static_cast<float>(1 + (std::hash<std::string>{}("s/plunger") % ((1u << 20) - 1)));
			Seen s;
			for (int b = 0; !scene.table.empty() && b < static_cast<int>(scene.table[0]); ++b) {
				const size_t at = static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS) * 4;
				if (b == lab::optics_body(scene, beaker)) {
					std::copy_n(&scene.table[at + static_cast<size_t>(L::RECT) * 4], 4, s.beaker);
				}
				if (b == lab::optics_body(scene, "s")) {
					std::copy_n(&scene.table[at + static_cast<size_t>(L::RECT) * 4], 4, s.glass);
					s.glass_layer = scene.table[at + static_cast<size_t>(L::REFRACT) * 4 + 1];
				} else if (scene.table[at + static_cast<size_t>(L::IDS) * 4] == plunger_tag) {
					s.plunger_layer = scene.table[at + static_cast<size_t>(L::REFRACT) * 4 + 1];
				}
			}
			s.in = p.item("s").place == "in" ? p.item("s").stands_in : std::string();
			seen.push_back(s);
		};
		p.on_frame = [&](double seconds) {
			p.ui->frame(seconds);
			look();
		};
		lab::TutorialGesture drag;
		drag.drag = true;
		drag.what = "item:s";
		drag.to = "item:" + beaker;
		p.person(drag);
		lab::TutorialGesture stand;
		stand.what = "panel:stand";
		p.person(stand);
		p.on_frame = nullptr;
		for (int k = 0; k < 40; ++k) {
			p.ui->frame(1.0 / 60.0);
			look();
		}
		REQUIRE(seen.back().in == beaker);
		size_t first_in = seen.size();
		for (size_t k = 0; k < seen.size() && first_in == seen.size(); ++k) {
			first_in = seen[k].in == beaker ? k : first_in;
		}
		int apart = 0, over_in = 0, under_out = 0, over = 0;
		float went = 0.0f, most_move = 0.0f;
		for (size_t k = first_in; k < seen.size(); ++k) {
			apart += seen[k].plunger_layer != seen[k].glass_layer ? 1 : 0;
			const bool over_mouth = seen[k].glass[1] + seen[k].glass[3] <= seen[k].beaker[1];
			over += over_mouth ? 1 : 0;
			over_in += over_mouth && seen[k].glass_layer == 0.0f ? 1 : 0; // (on the beaker's layer, the bench's: traced inside it)
			under_out += !over_mouth && seen[k].glass_layer != 0.0f ? 1 : 0;
			if (k > first_in) {
				most_move = std::max(most_move, std::hypot(seen[k].glass[0] - seen[k - 1].glass[0], seen[k].glass[1] - seen[k - 1].glass[1]));
				went += std::hypot(seen[k].glass[0] - seen[k - 1].glass[0], seen[k].glass[1] - seen[k - 1].glass[1]);
			}
		}
		INFO(beaker);
		CHECK(apart == 0); // (its plunger on its glass's layer: 9 frames on the hand's while its glass was in the beaker, before)
		CHECK(over > 0); // (let go over the mouth, 647's)
		CHECK(over_in == 0); // (not in it while all of it is over it: drawn otherwise at once, lechatelier 8)
		CHECK(under_out == 0); // (in it once its foot is under the mouth)
		CHECK(seen.back().glass_layer == 0.0f);
		CHECK(went > 0.5f * seen.back().glass[3]); // (it goes down into it, Stage 647's way, not there at once)
		CHECK(most_move < 0.25f * seen.back().glass[3]);
	};
	stand_in("cold");
	p.last_step = 3;
	pupil::follow_through(p, 20000);
	stand_in("hot");
}

// (Stage 652) a thermometer stood in a beaker from the panel goes down into it with its stem over its bulb: its stem, cut at
// the beaker's mouth once its bulb was under it, was laid at once where the thermometer would stand while its bulb went down
// on its way there (SM1: thermometer 3 and 5, "the screen's own")
TEST_CASE("smooth: a thermometer stood in a beaker from the panel goes down into it with its stem over its bulb (Stage 652)") {
	pupil::Pupil p("data/benches/thermometer.json", "data/tutorials/thermometer.json");
	p.last_step = 0;
	pupil::follow_through(p, 20000);
	for (int k = 0; k < 30; ++k) {
		p.ui->frame(1.0 / 60.0);
	}
	namespace L = lab::optics_layout;
	const auto rect_of = [](const lab::OpticsScene &scene, int b) { return &scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::RECT) * 4]; };
	const auto ids_of = [](const lab::OpticsScene &scene, int b) { return scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::IDS) * 4]; };
	lab::TutorialGesture drag;
	drag.drag = true;
	drag.what = "item:thermo";
	drag.to = "item:cold";
	p.person(drag);
	// its stem: the tallest body over its bulb, held (into its bulb's top)
	float stem = -1.0f;
	{
		const lab::OpticsScene &scene = p.ui->optics();
		const int bulb = lab::optics_body(scene, "thermo");
		REQUIRE(bulb >= 0);
		const float *b = rect_of(scene, bulb);
		float tallest = 0.0f;
		for (int o = 0; o < static_cast<int>(scene.table[0]); ++o) {
			const float *r = rect_of(scene, o);
			if (o != bulb && r[0] < b[0] + b[2] && r[0] + r[2] > b[0] && r[3] > tallest && r[3] < 1000.0f && r[1] < b[1] && r[1] + r[3] <= b[1] + b[3]) {
				tallest = r[3];
				stem = ids_of(scene, o);
			}
		}
	}
	REQUIRE(stem > 0.0f);
	int frames = 0, apart = 0, pieces = 0;
	float worst = 0.0f;
	const auto look = [&]() {
		const lab::OpticsScene &scene = p.ui->optics();
		const int bulb = lab::optics_body(scene, "thermo");
		const float *b = rect_of(scene, bulb);
		++frames;
		for (int o = 0; o < static_cast<int>(scene.table[0]); ++o) {
			if (ids_of(scene, o) != stem) {
				continue;
			}
			const float *r = rect_of(scene, o);
			const float off = std::fabs((r[0] + 0.5f * r[2]) - (b[0] + 0.5f * b[2]));
			worst = std::max(worst, off);
			apart += off > 0.5f * b[2] ? 1 : 0;
			++pieces;
		}
	};
	p.on_frame = [&](double seconds) {
		p.ui->frame(seconds);
		look();
	};
	lab::TutorialGesture stand;
	stand.what = "panel:stand";
	p.person(stand);
	p.on_frame = nullptr;
	for (int k = 0; k < 40; ++k) {
		p.ui->frame(1.0 / 60.0);
		look();
	}
	REQUIRE(p.item("thermo").stands_in == "cold");
	MESSAGE(frames << " frames, " << pieces << " pieces of its stem, the furthest from its bulb's axis " << worst << " px");
	CHECK(pieces >= frames);
	CHECK(apart == 0); // (its stem over its bulb: 16 px aside, where it would stand, as its bulb went down)
}

// (Stage 647, the inbox's condition on its sign-off) what is in hand is drawn at the pointer in the room's frame wherever the
// room's view is, also where something over the view takes the pointer (its buttons): there the pointer was the screen's
// pixels, laid out as if they were the room's, and in a view seen closer what was in hand jumped across the screen
TEST_CASE("smooth: a flask in hand carried over the view's buttons stays at the pointer (Stage 647)") {
	pupil::Pupil p("data/benches/dumas.json", "data/tutorials/dumas.json");
	p.last_step = 5;
	pupil::follow_through(p, 20000);
	for (int k = 0; k < 30; ++k) {
		p.ui->frame(1.0 / 60.0);
	}
	float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
	p.at("item:flask", x0, y0);
	p.at("view:whole", x1, y1);
	const auto flask = [&](float out[4]) {
		const lab::OpticsScene &scene = p.ui->optics();
		namespace L = lab::optics_layout;
		const int fb = lab::optics_body(scene, "flask");
		REQUIRE(fb >= 0);
		std::copy_n(&scene.table[static_cast<size_t>(L::HEADER_VECS + fb * L::BODY_VECS + L::RECT) * 4], 4, out);
	};
	p.ui->pointer(x0, y0, true);
	p.ui->frame(1.0 / 60.0);
	p.ui->pointer(x0, y0, false); // (a click: in hand)
	for (int k = 0; k < 30; ++k) {
		p.ui->frame(1.0 / 60.0);
	}
	float was[4] = {}, now[4] = {};
	flask(was);
	const float off_x = was[0] - x0, off_y = was[1] - y0; // (held where it was taken: the pointer's place on it)
	float most_move = 0.0f, most_off = 0.0f;
	for (int i = 1; i <= 60; ++i) {
		const float f = static_cast<float>(i) / 60.0f, x = x0 + (x1 - x0) * f, y = y0 + (y1 - y0) * f;
		p.ui->pointer(x, y, false);
		p.ui->frame(1.0 / 60.0);
		flask(now);
		most_move = std::max(most_move, std::hypot(now[0] - was[0], now[1] - was[1]));
		if (i > 50) { // (settled at the pointer: the last frames, over the button)
			most_off = std::max(most_off, std::hypot(now[0] - off_x - x, now[1] - off_y - y));
		}
		std::copy_n(now, 4, was);
	}
	CHECK(most_move < 0.25f * now[3]);
	CHECK(most_off < 0.25f * now[3]);
}

// (Stage 666, SM1; docs/TDD_666_ARRIVING_LAYER.md) the lab lays a step's liquid whole: a cylinder's first liquid, and a
// gentle pour's layer laid over it, came into the picture in a frame (density_column's "10 % on that", 48.1). Each is drawn
// growing from nothing over ARRIVE_S: no frame takes more than a share of the picture's change
TEST_CASE("smooth: a vessel's first liquid, and a layer laid on it, grow into the picture over a third of a second (Stage 666)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/density_column.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	const double frame = 1.0 / 60.0;
	for (int k = 0; k < 30; ++k) {
		ui->frame(frame);
	}
	float r[4] = {};
	const auto seen = [&] { // (down the cylinder's middle, its lower two thirds)
		const lab::OpticsScene &scene = ui->optics();
		const int b = lab::optics_body(scene, "cylinder");
		REQUIRE(b >= 0);
		std::copy_n(&scene.table[static_cast<size_t>(lab::optics_layout::HEADER_VECS + b * lab::optics_layout::BODY_VECS + lab::optics_layout::RECT) * 4], 4, r);
		std::vector<double> out;
		for (int k = 0; k < 24; ++k) {
			double c[3] = {};
			lab::optics_area_truth(scene, static_cast<int>(r[0] + 0.5f * r[2]), static_cast<int>(r[1] + r[3] * (0.35f + 0.6f * static_cast<float>(k) / 23.0f)), 1, c);
			out.insert(out.end(), c, c + 3);
		}
		return out;
	};
	const auto poured = [&](const char *command) {
		std::vector<double> was = seen();
		REQUIRE_MESSAGE(ui->lab().command(command, why), command << ": " << why);
		std::vector<std::vector<double>> frames{ was };
		for (int k = 0; k < 40; ++k) {
			ui->frame(frame);
			frames.push_back(seen());
		}
		const auto apart = [](const std::vector<double> &a, const std::vector<double> &b) {
			double d = 0.0;
			for (size_t i = 0; i < a.size(); ++i) {
				d += std::fabs(a[i] - b[i]);
			}
			return d;
		};
		const double whole = apart(frames.front(), frames.back());
		double most = 0.0;
		for (size_t k = 1; k < frames.size(); ++k) {
			most = std::max(most, apart(frames[k - 1], frames[k]));
		}
		MESSAGE(std::string(command) << ": the picture's change " << whole << ", a frame's at most " << most);
		CHECK(whole > 0.5); // (it is seen)
		CHECK(most < 0.35 * whole); // (and not at once)
	};
	poured(R"({"do": "pour", "from": "salt_26", "to": "cylinder", "all": true})");
	poured(R"({"do": "pour", "from": "salt_20", "to": "cylinder", "all": true, "gentle": true})");
}

// (Stage 666) a gentle pour's edge parts what lies under it into layers of their own: liquid that was there already, not
// arriving. Drawn as arriving it went, and the surface fell by it, and came back (extraction's and emulsion's walks)
TEST_CASE("smooth: a layer that parts from what is there already stays seen: the surface under a gentle pour never falls (Stage 666)") {
	namespace L = lab::optics_layout;
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/density_column.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const double frame = 1.0 / 60.0;
	const auto top = [&] { // the cylinder's surface as drawn, cm
		const lab::OpticsScene &scene = ui->optics();
		const int b = lab::optics_body(scene, "cylinder");
		REQUIRE(b >= 0);
		return static_cast<double>(scene.lies[static_cast<size_t>(b) * L::SHAPE_BLOCK * 4 + 15]);
	};
	const auto runs = [&](int frames) {
		for (int k = 0; k < frames; ++k) {
			ui->frame(frame);
		}
	};
	runs(30);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "pour", "from": "salt_26", "to": "cylinder", "all": true})", why), why);
	runs(40);
	const double stood = top();
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "pour", "from": "salt_20", "to": "cylinder", "all": true, "gentle": true})", why), why);
	double was = stood, most_fall = 0.0;
	for (int k = 0; k < 40; ++k) {
		ui->frame(frame);
		const double now = top();
		most_fall = std::max(most_fall, was - now);
		was = now;
	}
	MESSAGE("the surface stood at " << stood << " cm, ends at " << was << ", fell in a frame by at most " << most_fall);
	CHECK(was > stood + 1.0);
	CHECK(most_fall < 0.005);
}

// (Stage 666) more of what a vessel has already is no layer of its own: its level went up in a frame (specific_heat's "Mixed
// in the cup"). What it gains at once, whatever it lands in, comes in as a layer does
TEST_CASE("smooth: more of the same liquid poured in at once raises the surface over a third of a second, and what it is poured from falls as long (Stage 666)") {
	namespace L = lab::optics_layout;
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/density_column.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const double frame = 1.0 / 60.0;
	const auto top = [&](const char *id) { // a vessel's surface as drawn, cm
		const lab::OpticsScene &scene = ui->optics();
		const int b = lab::optics_body(scene, id);
		REQUIRE(b >= 0);
		return static_cast<double>(scene.lies[static_cast<size_t>(b) * L::SHAPE_BLOCK * 4 + 15]);
	};
	const auto runs = [&](int frames) {
		for (int k = 0; k < frames; ++k) {
			ui->frame(frame);
		}
	};
	runs(30);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "pour", "from": "salt_26", "to": "cylinder", "ml": 8})", why), why);
	runs(40);
	const double stood[2] = { top("cylinder"), top("salt_26") };
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "pour", "from": "salt_26", "to": "cylinder", "ml": 8})", why), why);
	double was[2] = { stood[0], stood[1] }, most[2] = { 0.0, 0.0 };
	for (int k = 0; k < 40; ++k) {
		ui->frame(frame);
		const double now[2] = { top("cylinder"), top("salt_26") };
		for (int i = 0; i < 2; ++i) {
			most[i] = std::max(most[i], std::fabs(now[i] - was[i]));
			was[i] = now[i];
		}
	}
	MESSAGE("poured into: from " << stood[0] << " to " << was[0] << " cm, in a frame by at most " << most[0] << "; poured from: from " << stood[1] << " to " << was[1] << ", at most " << most[1]);
	CHECK(was[0] > stood[0] + 1.0);
	CHECK(most[0] < 0.2 * (was[0] - stood[0]));
	CHECK(was[1] < stood[1] - 0.1);
	CHECK(most[1] < 0.2 * (stood[1] - was[1]));
}

TEST_CASE("smooth: a heap tipped out whole leaves its jar and lands in the flask over the 0.4 s of a tip, not in a frame, its grains seen falling (Stage 720)") {
	namespace L = lab::optics_layout;
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/fizz.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const double frame = 1.0 / 60.0;
	const auto heap = [&](const char *id) { // a vessel's heap as drawn: its pile's height, cm (lie 23)
		const lab::OpticsScene &scene = ui->optics();
		const int b = lab::optics_body(scene, id);
		REQUIRE(b >= 0);
		return static_cast<double>(scene.lies[static_cast<size_t>(b) * L::SHAPE_BLOCK * 4 + 23]);
	};
	for (int k = 0; k < 30; ++k) {
		ui->frame(frame);
	}
	const double stood[2] = { heap("jar"), heap("flask") };
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "tip", "from": "jar", "to": "flask", "all": true, "begin": true})", why), why);
	double was[2] = { stood[0], stood[1] }, most[2] = { 0.0, 0.0 };
	int moving[2] = { 0, 0 }, falling = 0, fell_last = -1;
	for (int k = 0; k < 40; ++k) {
		ui->frame(frame);
		if (lab::optics_body(ui->optics(), "jar~grains") >= 0) { // its grains (Stage 1522: a stream of their own), falling from over the flask's mouth
			++falling;
			fell_last = k;
		}
		const double now[2] = { heap("jar"), heap("flask") };
		for (int i = 0; i < 2; ++i) {
			most[i] = std::max(most[i], std::fabs(now[i] - was[i]));
			moving[i] += std::fabs(now[i] - was[i]) > 1e-6 ? 1 : 0;
			was[i] = now[i];
		}
	}
	MESSAGE("the jar's heap: from " << stood[0] << " to " << was[0] << " cm, in a frame by at most " << most[0] << " (" << moving[0] << " frames); the flask's: from " << stood[1] << " to " << was[1] << ", at most " << most[1] << " (" << moving[1] << " frames)");
	CHECK(was[0] < 0.01); // the jar emptied
	CHECK(stood[0] > 0.5);
	CHECK(was[1] > stood[1] + 0.5); // the flask has it
	CHECK(most[0] < 0.2 * (stood[0] - was[0]));
	CHECK(most[1] < 0.2 * (was[1] - stood[1]));
	MESSAGE("its grains seen falling in " << falling << " frames, the last " << fell_last);
	CHECK(falling >= 10);
	CHECK(fell_last < 26); // (none once the tip is done)
	CHECK(moving[0] >= 12); // (0.4 s: some 24 frames)
	CHECK(moving[1] >= 12);
}

// (Stage 1522, SM1; Screen's) the same by a hand: fizz's first step as a person plays it, every frame of it walked as a
// lesson's walk is, the picture's every tile: the jar picked up, held over the flask, its powder tipped, the jar set back
TEST_CASE("smooth: a jar of powder tipped into a flask of acid by a hand at a person's pace, no tile of the picture changes at once (Stage 1522)") {
	std::vector<lab::SmoothExcluded> declared;
	std::vector<std::string> excluded;
	std::string refused, why;
	REQUIRE_MESSAGE(lab::smooth_excluded(read("data/smooth.json"), declared, refused), refused);
	for (const lab::SmoothExcluded &e : declared) {
		excluded.push_back(e.id);
	}
	double clock_ms = 0.0;
	const auto open = [&] {
		std::unique_ptr<lab::Ui> ui = std::move(opened("fizz")->ui);
		ui->set_clock([&clock_ms] { return clock_ms += 0.25; });
		return ui;
	};
	std::unique_ptr<lab::Pupil> p = opened("fizz");
	p->ui->set_clock([&clock_ms] { return clock_ms += 0.25; });
	lab::SmoothScreen screen(*p->ui, open);
	lab::SmoothWalk walk(screen, lab::SmoothMeasure{}, excluded);
	walk.keep_scenes(true);
	int frames = 0, tipping = 0;
	p->on_frame = [&](double seconds) {
		walk.frame(seconds);
		++frames;
		tipping += p->ui->lab().view().tipping ? 1 : 0;
	};
	for (const lab::TutorialGesture &g : std::vector<lab::TutorialGesture>(p->ui->tutorial()->gestures())) {
		REQUIRE_MESSAGE(p->person(g, why), why);
	}
	p->frames(120); // (the tip, and the jar back on its place)
	walk.finish();
	p->on_frame = nullptr;
	const lab::SmoothReport &report = walk.report();
	for (const lab::SmoothFound &f : report.found) {
		MESSAGE("changed at once at " << f.screen_s << " s, a frame of " << f.frame_s << " s: the tile at " << f.move.x << "," << f.move.y << ", " << f.move.samples << " samples, " << f.move.eye << " on the eye, body "
				<< f.move.body << "; excluded: " << f.excluded);
		namespace L = lab::optics_layout;
		for (const char *name : { "jar", "flask", "jar~grains" }) { // (where each stands before it and after)
			for (const auto &scene : { f.before, f.after }) {
				const int b = lab::optics_body(*scene, name);
				std::string at;
				for (int i = 0; b >= 0 && i < 4; ++i) {
					at += " " + std::to_string(scene->table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::RECT) * 4 + static_cast<size_t>(i)]);
				}
				MESSAGE(std::string(name) << ", body " << b << " of " << scene->table[0] << ":" << at);
			}
		}
	}
	MESSAGE(frames << " frames, a tip under way after " << tipping << "; " << report.violations() << " violations, " << report.unresolved << " unresolved");
	CHECK(p->tutorial().step == 1);
	CHECK(tipping >= 20); // (its 24 frames were walked)
	CHECK(screen.failure() == "");
	CHECK(report.shown > 0);
	CHECK(lab::check_SM1(report) == "");
}

// (Stage 1147, SM1) a residue too thin to raise the floor's level by a step's seen height, gone whole at once: seen by its
// colour over the floor, it went in one frame (separate 7: 0.15 mL of the mix's residue, 81 um deep, by 85.8)
TEST_CASE("smooth: a residue too thin to see by its height, tipped out whole while the clock stands, goes over a tip, not in a frame (Stage 1147)") {
	namespace L = lab::optics_layout;
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/fizz.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const double frame = 1.0 / 60.0;
	const auto heap = [&] { // the jar's heap as drawn: its pile's height, cm (lie 23)
		const lab::OpticsScene &scene = ui->optics();
		const int b = lab::optics_body(scene, "jar");
		REQUIRE(b >= 0);
		return static_cast<double>(scene.lies[static_cast<size_t>(b) * L::SHAPE_BLOCK * 4 + 23]);
	};
	for (int k = 0; k < 30; ++k) {
		ui->frame(frame);
	}
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "tip", "from": "jar", "to": "flask", "g": 1.8})", why), why);
	for (int k = 0; k < 60; ++k) { // (its own ease run out)
		ui->frame(frame);
	}
	REQUIRE(ui->press("pause"));
	REQUIRE(ui->paused());
	ui->frame(frame);
	const int64_t ticks = ui->lab().ticks();
	const double stood = heap();
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "tip", "from": "jar", "to": "flask", "all": true, "begin": true})", why), why);
	double was = stood, most = 0.0;
	int moving = 0;
	for (int k = 0; k < 40; ++k) {
		ui->frame(frame);
		const double now = heap();
		most = std::max(most, std::fabs(now - was));
		moving += std::fabs(now - was) > 1e-9 ? 1 : 0;
		was = now;
	}
	MESSAGE("the jar's residue: from " << stood << " to " << was << " cm, in a frame by at most " << most << " (" << moving << " frames)");
	// (Stage 1522) the tip ran its own time, and the clock stands again once it has ended: within the frame it ended in
	CHECK(ui->lab().ticks() - ticks >= std::llround(0.4 * lab::TICKS_PER_SECOND));
	CHECK(ui->lab().ticks() - ticks <= std::llround(0.4 * lab::TICKS_PER_SECOND) + lab::STEP_TICKS);
	CHECK(stood > 0.0);
	CHECK(was < 0.1 * stood); // (gone)
	CHECK(moving >= 12); // (0.4 s: some 24 frames)
	CHECK(most < 0.2 * stood);
}

// (Stage 666) a command run with no step (the clock standing: paused, or a tutorial's step asking for a gesture) changes a
// vessel at once too: noted only at a step, the pipette drawn up in vinegar's first step was drawn coming in two seconds on,
// in the flask's neck, as it ran out (vinegar 3, hardness 2)
TEST_CASE("smooth: what a command draws up while the clock stands comes in over a third of a second as well, not at the next step (Stage 666)") {
	namespace L = lab::optics_layout;
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/vinegar.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const double frame = 1.0 / 60.0;
	const auto top = [&] {
		const lab::OpticsScene &scene = ui->optics();
		const int b = lab::optics_body(scene, "pipette");
		REQUIRE(b >= 0);
		return static_cast<double>(scene.lies[static_cast<size_t>(b) * L::SHAPE_BLOCK * 4 + 15]);
	};
	for (int k = 0; k < 30; ++k) {
		ui->frame(frame);
	}
	REQUIRE(ui->press("pause"));
	REQUIRE(ui->paused());
	ui->frame(frame);
	const int64_t ticks = ui->lab().ticks();
	const double stood = top();
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "fill", "item": "pipette", "from": "vinegar"})", why), why);
	double was = stood, most = 0.0;
	for (int k = 0; k < 40; ++k) {
		ui->frame(frame);
		const double now = top();
		most = std::max(most, std::fabs(now - was));
		was = now;
	}
	MESSAGE("paused: from " << stood << " to " << was << " cm, in a frame by at most " << most);
	CHECK(ui->lab().ticks() == ticks); // (no step ran)
	CHECK(was > stood + 1.0);
	CHECK(most < 0.2 * (was - stood));
}

TEST_CASE("smooth: a tray of wet ice tipped out goes as the wet bed it lay as, seen through, not white at once (Stage 720)") {
	// (heating_curve 4: the drawn tray's ice came back with no grains and dry, an opaque heap at the tip's first frame)
	namespace L = lab::optics_layout;
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/heating_curve.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const double frame = 1.0 / 60.0;
	const auto lie = [&](int i) {
		const lab::OpticsScene &scene = ui->optics();
		const int b = lab::optics_body(scene, "cubes");
		REQUIRE(b >= 0);
		return scene.lies[static_cast<size_t>(b) * L::SHAPE_BLOCK * 4 + static_cast<size_t>(i)];
	};
	for (int k = 0; k < 30; ++k) {
		ui->frame(frame);
	}
	REQUIRE(lie(19) == 0.0); // (its bed seen through, not an opaque sediment)
	REQUIRE(lie(14) > 0.5); // (its surface wet)
	const double stood = lie(22);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "tip", "from": "cubes", "to": "cup", "species": "ice", "all": true, "begin": true})", why), why);
	double was = stood, most = 0.0;
	int seen_through = 0, wet = 0;
	const auto tip = [&] { // (seconds of it run, and left)
		const lab::LabView v = ui->lab().view();
		const auto cubes = std::find_if(v.items.begin(), v.items.end(), [](const lab::ItemView &i) { return i.id == "cubes"; });
		REQUIRE(cubes != v.items.end());
		return std::pair(cubes->tip_gone_s, cubes->tip_left_s);
	};
	int half = 0;
	for (; half < 1200; ++half) { // (its first half: Stage 1522, a trayful takes its lip longer than 0.4 s)
		ui->frame(frame);
		if (const auto [gone, left] = tip(); gone >= left) {
			break;
		}
		seen_through += lie(19) == 0.0 ? 1 : 0;
		wet += lie(14) > 0.5 ? 1 : 0;
		most = std::max(most, std::fabs(lie(22) - was));
		was = lie(22);
	}
	MESSAGE("the ice's level from " << stood << " to " << was << " cm in " << half << " frames, in a frame by at most " << most);
	CHECK(half >= 11);
	CHECK(seen_through == half);
	CHECK(wet == half);
	CHECK(was < stood); // (it goes)
	CHECK(most < 0.25 * (stood - was)); // (by a little a frame)
}

// (Stage 764, the user, 2026-12-22: "never by mistake") what a vessel gains or loses at once, its solids too, and all of it
// emptied: drawn coming or going over a third of a second, no frame showing much of it (a heap tipped in appeared in one
// frame: metal_unknown's lump, Stage 752; a receiver emptied went in one, glassware 15, Stage 719)
namespace {
// over `frames` frames after `act`: of the picture about `id` (its tiles within 160 px of its centre), how much moved in
// each frame (its moved samples), the most of it in one frame and all of it
std::pair<int, int> frames_move(lab::Ui &ui, const char *id, const std::function<void()> &act, int frames) {
	const lab::SmoothMeasure measure;
	for (int k = 0; k < 30; ++k) {
		ui.frame(1.0 / 60.0);
	}
	float cx = 0.0f, cy = 0.0f;
	REQUIRE(ui.locate(std::string("item:") + id, cx, cy));
	act();
	int most = 0, all = 0;
	lab::SmoothPicture was(ui.optics());
	for (int k = 0; k < frames; ++k) {
		ui.frame(1.0 / 60.0);
		lab::SmoothPicture now(ui.optics());
		const lab::SmoothMove m = lab::smooth_move(was, now, measure, nullptr, lab::SmoothAbout::All);
		int moved = 0;
		for (const lab::SmoothMove::Tile &t : m.moved_tiles) {
			moved += std::fabs(static_cast<float>(t.x) + 16.0f - cx) < 160.0f && std::fabs(static_cast<float>(t.y) + 16.0f - cy) < 160.0f ? t.samples : 0;
		}
		most = std::max(most, moved);
		all += moved;
		was = std::move(now);
	}
	return { most, all };
}
} // namespace

TEST_CASE("smooth: a solid tipped in at once rises from the vessel's floor over a third of a second, and a vessel emptied at once is drawn emptying (Stage 764)") {
	std::string why;
	// (lab.json's beaker, soda, vinegar and waste, set out on the bench from the start: in the view)
	nlohmann::json bench = nlohmann::json::parse(read("data/benches/lab.json"));
	nlohmann::json items = nlohmann::json::array();
	const std::map<std::string, std::vector<int>> at = { { "beaker", { 20, 22 } }, { "soda", { 26, 22 } }, { "vinegar", { 14, 22 } }, { "waste", { 32, 22 } }, { "hydroxide", { 8, 22 } },
		{ "phenolphthalein", { 38, 22 } } };
	for (nlohmann::json &it : bench["items"]) {
		if (at.contains(it["id"].get<std::string>())) {
			it["at"] = at.at(it["id"].get<std::string>());
			items.push_back(it);
		}
	}
	for (nlohmann::json &it : items) {
		if (it["id"] == "soda") {
			it["contents"]["sodium_carbonate"]["g"] = 40;
		}
	}
	bench["items"] = items;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(bench.dump(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const auto must = [&](const char *c) { REQUIRE_MESSAGE(ui->lab().command(c, why), why); };
	SUBCASE("tipped in by a script, all of it there at once") {
		// (Stage 1522: this case as it was, but 40 g for 20: the ease it is drawn by now is ARRIVE_S's, not a tip's)
		const auto [most, all] = frames_move(*ui, "beaker", [&] { must(R"({"do": "tip", "species": "sodium_carbonate", "from": "soda", "to": "beaker", "all": true})"); }, 40);
		MESSAGE("a heap there at once: " << all << " samples about the beaker moved in all, at most " << most << " in a frame");
		REQUIRE(all >= 8);
		CHECK(most <= 0.6 * all);
	}
	SUBCASE("tipped in") {
		const auto [most, all] = frames_move(*ui, "beaker", [&] { must(R"({"do": "tip", "species": "sodium_carbonate", "from": "soda", "to": "beaker", "g": 20, "begin": true})"); }, 120);
		MESSAGE("a heap tipped in: " << all << " samples about the beaker moved in all, at most " << most << " in a frame");
		REQUIRE(all >= 8); // (a thin bed on a 250 mL beaker's floor; at once, all of it was in one frame)
		// (Stage 1449) held again: printed and not held since inbox q547 (heap_first_grain: the first grain drew the floor's whole
		// sheet in one frame, 22 of 23 samples) until the heap eased by its size; it holds on main at 2d4ae6d7e
		CHECK(most <= 0.6 * all);
	}
	SUBCASE("emptied") {
		must(R"({"do": "pour", "from": "vinegar", "to": "beaker", "ml": 150})");
		const auto [most, all] = frames_move(*ui, "beaker", [&] { must(R"({"do": "pour", "from": "beaker", "to": "waste", "all": true})"); }, 40);
		MESSAGE("a beaker emptied at once: " << all << " samples about it moved in all, at most " << most << " in a frame");
		CHECK(all > 20);
		CHECK(most < 0.3 * all);
	}
	SUBCASE("turned at once") { // (Stage 764, part 3: triiodide 29's starch, copper_cycle 7's magnesium; here an indicator)
		must(R"({"do": "pour", "from": "hydroxide", "to": "beaker", "ml": 150})");
		const auto [most, all] = frames_move(*ui, "beaker", [&] { must(R"({"do": "pour", "from": "phenolphthalein", "to": "beaker", "ml": 5})"); }, 40);
		MESSAGE("a base turned pink at once: " << all << " samples about the beaker moved in all, at most " << most << " in a frame");
		CHECK(all > 20);
		CHECK(most < 0.3 * all);
	}
}

// (Stage 837) a precipitate a pour makes is too little to raise the level and clouds the whole tube: it comes in with the
// pour (alkaline_earths: each tube clouded at once, its liquid still rising). As the walk asks it: in a frame of some
// nanoseconds after the pour no tile of the picture is seen to change (the walk's own measure), and by the end the tube is
// cloudy. On the experiment's 56 by 30 bench: drawn larger, the solid raises the level by what is seen (Stage 764's rule)
TEST_CASE("smooth: a precipitate made by a pour does not cloud its tube at once, but as the pour comes in (Stage 837)") {
	const auto poured = [](const char *metal, const char *reagent) {
		std::string why;
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(std::string(R"({"format": "chem-bench/2", "grid": [56, 30], "seed": 1, "room": {"celsius": 20, "air_mol": 1000}, "items": [
			{"id": "tube", "kind": "vessel", "glassware": "test_tube", "volume_ml": 18, "wall": "glass", "wall_g": 25, "at": [22, 9], "contents": {"water": {"g": 2}, ")") + metal + R"(": {"mol": 0.0002}}},
			{"id": "reagent", "kind": "vessel", "glassware": "test_tube", "volume_ml": 18, "wall": "glass", "wall_g": 25, "at": [30, 9], "contents": {"water": {"g": 2}, ")" + reagent + R"(": {"mol": 0.0002}}}]})", why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		for (int k = 0; k < 30; ++k) {
			ui->frame(1.0 / 60.0);
		}
		float cx = 0.0f, cy = 0.0f;
		REQUIRE(ui->locate("item:tube", cx, cy));
		const auto about = [&](lab::SmoothPicture &a, lab::SmoothPicture b) { // (the most moved samples of a tile about the tube, not the emptied one; and all of them)
			const lab::SmoothMove m = lab::smooth_move(a, b, lab::SmoothMeasure{}, nullptr, lab::SmoothAbout::All);
			int most = 0, moved = 0;
			for (const lab::SmoothMove::Tile &tile : m.moved_tiles) {
				if (std::fabs(static_cast<float>(tile.x) + 16.0f - cx) < 80.0f && std::fabs(static_cast<float>(tile.y) + 16.0f - cy) < 120.0f) {
					most = std::max(most, tile.samples);
					moved += tile.samples;
				}
			}
			return std::pair{ most, moved };
		};
		lab::SmoothPicture before(ui->optics());
		REQUIRE_MESSAGE(ui->lab().command(R"({"do": "pour", "from": "reagent", "to": "tube", "all": true})", why), why);
		ui->frame(1e-8);
		const int at_once = about(before, lab::SmoothPicture(ui->optics())).first;
		for (int k = 0; k < 40; ++k) {
			ui->frame(1.0 / 60.0);
		}
		return std::pair{ at_once, about(before, lab::SmoothPicture(ui->optics())).second };
	};
	for (const auto &[metal, reagent] : { std::pair{ "strontium_chloride_aq", "sodium_sulfate_aq" }, { "calcium_chloride_aq", "sodium_carbonate_aq" } }) {
		CAPTURE(metal);
		const auto [at_once, in_all] = poured(metal, reagent);
		MESSAGE(std::string(metal) << ": " << at_once << " samples of a tile about the tube moved at once, " << in_all << " by the end");
		CHECK(at_once <= lab::SmoothMeasure{}.most);
		CHECK(in_all > lab::SmoothMeasure{}.most);
	}
}

// (Stage 793, SM1: charles 4 and 5) a syringe standing in a bath, right-clicked: pressed, it stays in its place in the scene's
// order, its plunger in its glass's complex; it went after all as it was pressed, and its complex, cut in fours, put the
// plunger in another four than its glass at once (the walk's rows as it was clicked and let go)
TEST_CASE("smooth: a syringe standing in a bath, right-clicked and recorded, keeps its plunger where it was in the scene's order (Stage 793)") {
	pupil::Pupil p("data/benches/charles.json", "data/tutorials/charles.json");
	p.last_step = 2;
	pupil::follow_through(p, 20000);
	namespace L = lab::optics_layout;
	const float plunger_tag = static_cast<float>(1 + (std::hash<std::string>{}("s/plunger") % ((1u << 20) - 1)));
	const auto plunger = [&]() {
		const lab::OpticsScene &scene = p.ui->optics();
		const int n = scene.table.empty() ? 0 : static_cast<int>(scene.table[0]);
		for (int b = 0; b < n; ++b) {
			if (scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS) * 4 + static_cast<size_t>(L::IDS) * 4] == plunger_tag) {
				return b;
			}
		}
		return -1;
	};
	const int was = plunger();
	REQUIRE(was >= 0);
	int frames = 0, moved = 0;
	p.on_frame = [&](double seconds) {
		p.ui->frame(seconds);
		++frames;
		moved += plunger() != was ? 1 : 0;
	};
	for (const char *g : { "item:s", "record:s:celsius", "record:s:plunger_ml" }) {
		lab::TutorialGesture c;
		c.what = g;
		p.person(c);
	}
	p.on_frame = nullptr;
	MESSAGE("the plunger body " << was << ": elsewhere in " << moved << " of " << frames << " frames of the right-click and the records");
	CHECK(frames > 100);
	CHECK(moved == 0);
}

// (Stage 1130, SM1: carbonate_curve 4, vinegar 9, titration 5 and 6) a tall thing's top over the top bar: hidden there while
// the view is closer whether or not it is in hand (a burette let go over a flask showed its top over the bar while the hand
// had it, and lost it at once when it landed), and drawn there at 1x whether a panel is open or not (Stage 679 cut it while
// one was)
TEST_CASE("smooth: a burette carried at a person's pace and let go over a flask keeps its top over the top bar as it was (Stage 1130)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/titration.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const lab::SmoothMeasure measure;
	const auto frames = [&](int n) {
		for (int k = 0; k < n; ++k) {
			ui->frame(1.0 / 60.0);
		}
	};
	frames(10);
	float x = 0, y = 0, fx = 0, fy = 0;
	REQUIRE(ui->locate("item:burette", x, y)); // (titration 5: the burette over the flask)
	REQUIRE(ui->locate("item:flask", fx, fy));
	ui->pointer(x, y, true, 0); // (a click picks it up, a click puts it down: Stage 27)
	ui->pointer(x, y, false, 0);
	for (int k = 1; k <= 30; ++k) {
		ui->pointer(x + (fx - x) * static_cast<float>(k) / 30.0f, y + (fy - y) * static_cast<float>(k) / 30.0f, false, 0);
		frames(1);
	}
	ui->pointer(fx, fy, true, 0);
	ui->pointer(fx, fy, false, 0);
	// over the second after it is let go: no frame changes the top bar's tiles at once
	int most = 0;
	lab::SmoothPicture was(ui->optics());
	for (int k = 0; k < 60; ++k) {
		ui->frame(1.0 / 60.0);
		lab::SmoothPicture now(ui->optics());
		const lab::SmoothMove m = lab::smooth_move(was, now, measure, nullptr, lab::SmoothAbout::All);
		int over = 0;
		for (const lab::SmoothMove::Tile &t : m.moved_tiles) {
			over += t.y < 64 ? t.samples : 0;
		}
		most = std::max(most, over);
		was = std::move(now);
	}
	float bx = 0, by = 0;
	REQUIRE(ui->locate("item:burette", bx, by));
	MESSAGE("the burette from " << x << "," << y << " to " << bx << "," << by << "; of the top bar's tiles, moved at once in a frame at most: " << most << " samples");
	CHECK(std::fabs(bx - fx) < 200.0f); // (it went over the flask)
	CHECK(most == 0);
}
