// (Stage 1880, GAME_SPEC §13.1; the review after landing, F39-F43) the parts card keeps open while it is read, its list counts as its title does,
// and a share is "100 %" only of what is exactly pure.
#include "lab/ui.hpp"
#include "pupil.hpp"
#include "reach.hpp"
#include <memory>
#include <string>

#include <doctest/doctest.h>

namespace {
void frames(lab::Ui &ui, int n) {
	for (int k = 0; k < n; ++k) {
		ui.frame(1.0 / 60.0);
		ui.draw();
	}
}
int says_part(lab::Ui &ui, const std::string &part) { // how many texts hold `part`
	const lab::DrawList &d = ui.draw();
	int n = 0;
	for (const lab::DrawCommand &c : d.commands) {
		n += c.type == lab::DrawCommand::Text && std::string(d.text.c_str() + c.first).find(part) != std::string::npos ? 1 : 0;
	}
	return n;
}
} // namespace

TEST_CASE("parts card, person-paced: read with the pointer on it, it stays open; no row says 100 % beside others (Stage 1880)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/fizz.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->pointer(5.0f, 5.0f, false);
	frames(*ui, 30);
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(*ui, "vessel-title:jar", x, y));
	ui->pointer(x, y, false);
	frames(*ui, 90);
	float cx = 0.0f, cy = 0.0f;
	REQUIRE(reach::locate(*ui, "parts-card:0", cx, cy));
	for (int k = 1; k <= 30; ++k) { // (half a second's travel, a step a frame, as a hand moves)
		ui->pointer(x + (cx - x) * static_cast<float>(k) / 30.0f, y + (cy - y) * static_cast<float>(k) / 30.0f, false);
		frames(*ui, 1);
	}
	x = cx;
	y = cy;
	frames(*ui, 120); // (two seconds of reading it)
	CHECK_MESSAGE(reach::locate(*ui, "parts-card:0", x, y), "the card shut while the pointer read it (F41)");
	const bool sole_or_none = says_part(*ui, "100 %  ") == 0 || says_part(*ui, " %  ") == 1;
	CHECK_MESSAGE(sole_or_none, "a row of the list says 100 % beside others (F39)");
}
