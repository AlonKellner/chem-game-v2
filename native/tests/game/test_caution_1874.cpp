// (Stage 1874, GAME_SPEC §13.24, docs/TDD_1874_THE_CAUTION_BAR.md; the user, 2026-12-31) the caution bar: no injury. It
// falls while what the hand holds asks a piece of gear that is not worn, whole in 30 s for the worst (a declared choice),
// and fills as the person's other bars do. Limits set before a number was read.
#include "lab/breath.hpp"
#include "lab/burn.hpp"
#include "lab/conditions.hpp"
#include "lab/lab.hpp"
#include "lab/quantity.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <memory>
#include <string>
#include <vector>

namespace {

std::unique_ptr<lab::Lab> opened() {
	std::string why;
	std::unique_ptr<lab::Lab> l = lab::Lab::open(pupil::read("data/puzzles/carry_safely.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
void ok(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), why);
}
void run(lab::Lab &l, double seconds) {
	std::string why;
	REQUIRE_MESSAGE(l.advance(static_cast<int64_t>(60 * seconds), why), why);
}
double bar(const lab::Lab &l, const char *what) { return lab::measure(l.view(), lab::Quantity{ "", what, "" }).value_or(-1.0); }
void wear(lab::Lab &l, const std::vector<std::string> &pieces) {
	for (const std::string &p : pieces) {
		ok(l, R"({"do": "wear", "gear": ")" + p + R"("})");
	}
}

// the thing taken as a person takes it: the pointer walked to it in 0.4 s, pressed, and carried some way up and held there
void carried_off(lab::Ui &ui, const std::string &name) {
	float x = 0, y = 0;
	REQUIRE_MESSAGE(ui.locate(name, x, y), name);
	for (int f = 1; f <= 24; ++f) {
		ui.pointer(960.0f + (x - 960.0f) * static_cast<float>(f) / 24.0f, 540.0f + (y - 540.0f) * static_cast<float>(f) / 24.0f, false, 0);
		ui.frame(1.0 / 60.0);
	}
	ui.pointer(x, y, true, 0);
	ui.frame(1.0 / 60.0);
	for (int f = 1; f <= 30; ++f) {
		ui.pointer(x + 3.0f * static_cast<float>(f), y - 4.0f * static_cast<float>(f), true, 0);
		ui.frame(1.0 / 60.0);
	}
}

} // namespace

TEST_CASE("caution: acid held bare-handed takes a tenth of it in three seconds and nobody is hurt; put down it fills again, as the other bars do (Stage 1874)") {
	auto l = opened();
	CHECK(bar(*l, "caution") == 1.0);
	ok(*l, R"({"do": "lift", "item": "acid"})");
	run(*l, 3.0);
	CHECK(bar(*l, "caution") == doctest::Approx(0.9).epsilon(0.005)); // 3 s of 30
	for (const char *other : { "hands", "eyes", "body", "lungs" }) {
		CHECK(bar(*l, other) == 1.0);
	}
	ok(*l, R"({"do": "set_down", "item": "acid"})");
	const double down = bar(*l, "caution");
	run(*l, 30.0);
	CHECK(bar(*l, "caution") == doctest::Approx(down + 30.0 / lab::breath::law().recover_s).epsilon(0.005));
	run(*l, 60.0);
	CHECK(bar(*l, "caution") == 1.0);
}

TEST_CASE("caution: every piece the acid asks worn, it stands; one of them missing, whichever, it falls as with none (Stage 1874)") {
	const auto after = [](const std::vector<std::string> &pieces) {
		auto l = opened();
		wear(*l, pieces);
		ok(*l, R"({"do": "lift", "item": "acid"})");
		run(*l, 3.0);
		return bar(*l, "caution");
	};
	CHECK(after({ "gloves", "lab_coat", "goggles" }) == 1.0);
	for (const std::vector<std::string> &two : std::vector<std::vector<std::string>>{ { "gloves", "lab_coat" }, { "gloves", "goggles" }, { "lab_coat", "goggles" } }) {
		CHECK(after(two) == doctest::Approx(0.9).epsilon(0.005));
	}
}

TEST_CASE("caution: a hot beaker in a bare hand costs hands and caution, never faster than the worst; gloves keep both, and what asks nothing costs nothing (Stage 1874)") {
	auto l = opened();
	ok(*l, R"({"do": "lift", "item": "hot"})");
	run(*l, 2.0);
	MESSAGE("2 s of the hot beaker bare-handed: hands " << bar(*l, "hands") << ", caution " << bar(*l, "caution"));
	CHECK(bar(*l, "hands") < 1.0);
	CHECK(bar(*l, "caution") < 1.0);
	CHECK(bar(*l, "caution") >= 1.0 - 2.0 / 30.0 - 1e-9);
	auto gloved = opened();
	wear(*gloved, { "gloves" });
	ok(*gloved, R"({"do": "lift", "item": "hot"})");
	run(*gloved, 10.0);
	CHECK(bar(*gloved, "caution") == 1.0);
	auto empty = opened();
	ok(*empty, R"({"do": "lift", "item": "empty"})");
	run(*empty, 10.0);
	CHECK(bar(*empty, "caution") == 1.0);
}

TEST_CASE("caution: the rate is the burn's own where that is slower, and the worst's at most (Stage 1874)") {
	CHECK(lab::burn::caution_rate(0.0, false) == 0.0);
	CHECK(lab::burn::caution_rate(0.01, false) == 0.01);
	CHECK(lab::burn::caution_rate(5.0, false) == doctest::Approx(1.0 / 30.0));
	CHECK(lab::burn::caution_rate(0.0, true) == doctest::Approx(1.0 / 30.0));
}

TEST_CASE("caution: half fallen it lives through a save, and the two go on alike (Stage 1874)") {
	auto l = opened();
	ok(*l, R"({"do": "lift", "item": "acid"})");
	run(*l, 6.0);
	std::string why;
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(bar(*again, "caution") == bar(*l, "caution"));
	run(*l, 4.0);
	run(*again, 4.0);
	CHECK(bar(*again, "caution") == bar(*l, "caution"));
	CHECK(again->digest() == l->digest());
}

TEST_CASE("caution: on screen it is a bar under the air's, of its size, told in words, and at a person's pace its length never jumps (Stage 1874)") {
	std::string why;
	auto ui = lab::Ui::open(pupil::read("data/puzzles/carry_safely.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->frame(1.0 / 60.0);
	float ax = 0, ay = 0, cx = 0, cy = 0;
	REQUIRE(ui->locate("safety:room", ax, ay));
	REQUIRE(ui->locate("safety:caution", cx, cy));
	CHECK(ax == cx);
	CHECK(cy - ay == doctest::Approx(24.0)); // (the person's two rows are 24 px apart)
	const auto said = [&]() -> std::string {
		for (const lab::a11y::Element &e : ui->elements()) {
			if (e.name == "safety:caution") {
				return e.label + ": " + e.value;
			}
		}
		return "";
	};
	CHECK(said() == "your caution: 100 % of itself");
	carried_off(*ui, "item:acid");
	double was = ui->lab().view().caution, most = 0.0;
	for (int f = 0; f < 360; ++f) {
		ui->frame(1.0 / 60.0);
		const double now = ui->lab().view().caution;
		most = std::max(most, std::abs(now - was));
		was = now;
	}
	MESSAGE("6 s: " << said() << ", the most in a frame " << most * 108.0 << " px");
	CHECK(was < 0.9);
	CHECK(most * 108.0 < 1.0); // (108 px long: under a pixel a frame at 1x)
}
