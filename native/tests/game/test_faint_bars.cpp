// (Stage 1745, GAME_SPEC §13.18; the user's "A, recommendation approved", puzzle 2 faint bars) the pour bars before the press:
// a vessel held over another it can pour into shows its own pair of pour bars faintly, where the grey card ("layers into
// cup_c, 79.5 mL of 79.5 mL") stood; the target's pair comes at the press. Read off the draw list at a person's pace.
#include "lab/play.hpp"
#include "lab/ui.hpp"

#include "pupil.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace {

// the layered beaker taken up (a click) and carried over the green bottle on the layers bench, the button NOT pressed
struct Held {
	std::unique_ptr<lab::Ui> ui;
	float x = 880.0f, y = 600.0f;
	explicit Held(int rest_frames = 90) {
		std::string why;
		ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
		lab::Play play;
		REQUIRE_MESSAGE(lab::Play::read(std::string(R"({"format": "chem-play/1", "steps": [{"to": "menu:experiments", "button": "click"}, {"to": "experiment:layers", "button": "click"}, {"to": "view:whole", "frames": 20, "button": "click"}, {"to": "item:beaker", "frames": 20, "button": "click"}, {"to": "item:green", "frames": 60}, {"frames": )") + std::to_string(rest_frames) + "}]}", play, why), why);
		while (play.next(*ui)) {
			ui->frame(1.0 / 60.0);
			ui->draw();
			REQUIRE_MESSAGE(play.missed().empty(), play.missed());
		}
	}
	void frames(int n) {
		for (int k = 0; k < n; ++k) {
			ui->frame(1.0 / 60.0);
			ui->draw();
		}
	}
};

std::vector<std::string> words(lab::Ui &ui) {
	std::vector<std::string> w;
	const lab::DrawList &d = ui.draw();
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text) {
			w.emplace_back(d.text.c_str() + c.first);
		}
	}
	return w;
}

// the 26 px wide fills of a bar's columns: how many, and the strongest alpha among them
struct Fills {
	int n = 0;
	int alpha = 0;
};
Fills fills(lab::Ui &ui) {
	Fills f;
	for (const lab::DrawCommand &c : ui.draw().commands) {
		if (c.type == lab::DrawCommand::Rect && std::fabs(c.w - 26.0f) < 0.01f && c.h > 1.5f) {
			++f.n;
			f.alpha = std::max(f.alpha, static_cast<int>(c.color & 0xffu));
		}
	}
	return f;
}

bool says(lab::Ui &ui, const std::string &start) {
	const std::vector<std::string> w = words(ui);
	return std::any_of(w.begin(), w.end(), [&](const std::string &s) { return s.rfind(start, 0) == 0; });
}

} // namespace

TEST_CASE("faint pour bars: held over a vessel it can pour into, the pouring vessel's pair stands faintly and the grey card is gone (Stage 1745)") {
	Held h;
	CHECK_MESSAGE(!says(*h.ui, "beaker into"), "the card's words are not drawn while the faint bars stand");
	const Fills f = fills(*h.ui);
	CHECK_MESSAGE(f.n > 0, "a pair of bars is drawn before any press");
	CHECK_MESSAGE(f.alpha < 200, "and faintly: the strongest fill's alpha is ", f.alpha);
}
