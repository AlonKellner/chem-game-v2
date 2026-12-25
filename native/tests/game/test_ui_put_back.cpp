// (Stage 1409, Playtest on a01ebe8a8, GAME_SPEC §13.1) a put-down the lab refuses sends the thing back where it was, and the
// screen says so: before, only the refusal ('"m1" stands there') was said, and the cuvette went back into the
// spectrophotometer's well unsaid (three times in a play; the cabinet's the same in the 09:53 report)
#include "lab/hand_player.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"
#include "reach.hpp"
#include <doctest/doctest.h>
#include <memory>
#include <string>

namespace {

std::string middle(lab::Ui &ui, const std::string &name) {
	float x = 0.0f, y = 0.0f;
	REQUIRE_MESSAGE(reach::locate(ui, name, x, y), "not on the screen: " << name);
	return std::to_string(static_cast<int>(x)) + "," + std::to_string(static_cast<int>(y));
}

} // namespace

TEST_CASE("put back: at a person's pace, a cuvette taken from the spectrophotometer and refused where it is let go is said to be back in its well (Stage 1409)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/kc.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "insert", "spectrophotometer": "spec", "cuvette": "m2"})", why), why);
	for (int i = 0; i < 30; ++i) {
		ui->frame(1.0 / 60.0);
	}
	lab::HandPlayer p(std::move(ui), lab::TextLimits{}, "test");
	const auto let_go_on = [&](const std::string &item, const std::string &square) {
		p.act("move " + middle(p.ui(), item) + " in 0.5");
		p.act("press");
		p.act("move " + middle(p.ui(), square) + " in 0.8");
		p.act("release");
		p.act("wait 1");
		return p.ui().message();
	};
	const std::string cuvette = let_go_on("item:m2", "square:26,22"); // (m1's square: where the playtest let it go)
	INFO("the cuvette let go on m1's square: " << cuvette);
	CHECK(cuvette.find("\"m1\" stands there") != std::string::npos); // the refusal, as before
	CHECK(cuvette.find("\"m2\" is back where it was, at \"spec\"") != std::string::npos);
	const std::string bench = let_go_on("item:c0", "square:26,22"); // (c0, away from the spectrophotometer, onto m1's square)
	INFO("c0 let go on m1's square: " << bench);
	CHECK(bench.find("\"m1\" stands there") != std::string::npos);
	CHECK(bench.find("\"c0\" is back where it was, on its square") != std::string::npos);
}
