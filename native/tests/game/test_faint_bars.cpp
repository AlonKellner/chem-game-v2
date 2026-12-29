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

// every liquid's fill on the faint pair carries its own colour (not one pale blue): the layers' boundary is seen before the press
TEST_CASE("faint pour bars: the words stand where the press leaves them (Stage 1745)") {
	Held h;
	// (the fills' own colours come from the optics pass, which a native test has none of: the play's picture shows them, docs/TDD_1745)
	// the words' places before the press and after it
	auto places = [&]() {
		std::vector<std::pair<std::string, float>> p;
		const lab::DrawList &d = h.ui->draw();
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type == lab::DrawCommand::Text) {
				const std::string s(d.text.c_str() + c.first);
				if (s.find("mL") != std::string::npos || s == "all") {
					p.emplace_back(s, c.x);
				}
			}
		}
		return p;
	};
	const auto before = places();
	h.ui->pointer(h.x, h.y, true);
	h.frames(3);
	const auto after = places();
	for (const auto &[w, x] : before) {
		if (w.find("max") == 0 || w == "all") {
			const bool same = std::any_of(after.begin(), after.end(), [&](const auto &q) { return q.first == w && std::fabs(q.second - x) < 0.6f; });
			CHECK_MESSAGE(same, "\"", w, "\" at x ", x, " is where it stands after the press");
		}
	}
}
