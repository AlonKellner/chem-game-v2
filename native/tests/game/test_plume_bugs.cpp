// The plume bench's two bugs the user found (Stage 1162; GAME_SPEC §13.4 What it brings, where it lands, §18 SM1):
// vessels still drawn pink after a reset; iron(III) chloride's hydroxide in at once, its plume lost in it, and the
// cloud brighter for a moment at the next drop. Frames of 1/60 s, what is drawn read by the truth's own pixel.
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include "pupil.hpp"
#include "reach.hpp"

#include <array>
#include <algorithm>
#include <cmath>
#include <optional>
#include <string>

namespace {

void open(pupil::Pupil &p) {
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(pupil::read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
	REQUIRE_MESSAGE(p.ui->choose("drop_plumes", why), why);
}

// a pixel of a vessel: `dy` of its rectangle's height down, at its middle
std::array<int, 2> point(pupil::Pupil &p, const std::string &id, double dy) {
	const lab::OpticsScene &s = p.ui->optics();
	const int body = lab::optics_body(s, id);
	REQUIRE(body >= 0);
	const float *r = &s.table[static_cast<size_t>(lab::optics_layout::HEADER_VECS + body * lab::optics_layout::BODY_VECS + lab::optics_layout::RECT) * 4];
	return { static_cast<int>(r[0] + 0.5f * r[2]), static_cast<int>(r[1] + static_cast<float>(dy) * r[3]) };
}

} // namespace

TEST_CASE("plume bench, person-paced: iron(III) chloride's first drops into water draw their plume, and the hydroxide they make comes in without a jump, never brighter for a moment (Stage 1162)") {
	const double frame = 1.0 / 60.0;
	pupil::Pupil p;
	open(p);
	p.click("item:burette_iron");
	for (int k = 0; k < 60; ++k) {
		p.ui->frame(frame);
		p.ui->optics();
	}
	p.click("cap:burette_iron@0.05");
	int waited = 0;
	while (waited < 60 * 60 && !(p.item("for_iron").landed_ml > 0.0)) {
		p.ui->frame(frame);
		p.ui->optics();
		++waited;
	}
	REQUIRE(p.item("for_iron").landed_ml > 0.0);
	// the liquid's blue (what the iron takes first), at a fifth of its width, clear of the plume's fall, and on its axis
	const auto blue = [&](double across, double down) {
		const lab::OpticsScene &s = p.ui->optics();
		const int body = lab::optics_body(s, "for_iron");
		const float *r = &s.table[static_cast<size_t>(lab::optics_layout::HEADER_VECS + body * lab::optics_layout::BODY_VECS + lab::optics_layout::RECT) * 4];
		double c[4];
		lab::optics_pixel(s, static_cast<int>(r[0] + static_cast<float>(across) * r[2]), static_cast<int>(r[1] + static_cast<float>(down) * r[3]), c);
		return c[2];
	};
	const double clear = blue(0.2, 0.65);
	double was = clear, most_up = 0.0, most_step = 0.0, early = 0.0, seen = 0.0;
	for (int f = 0; f <= 240; ++f) { // (four drops)
		const double side = blue(0.2, 0.65);
		most_up = std::max(most_up, side - was);
		most_step = std::max(most_step, std::fabs(side - was));
		was = side;
		if (f == 30) {
			early = clear - side;
		}
		if (f < 90) {
			for (double down : { 0.45, 0.55, 0.65, 0.75, 0.85 }) {
				seen = std::max(seen, blue(0.2, down) - blue(0.5, down));
			}
		}
		p.ui->frame(frame);
	}
	MESSAGE("brightest step " << most_up << ", largest step " << most_step << ", darkened half a second on " << early << ", over four seconds " << clear - was << ", the plume under its side " << seen);
	CHECK(most_up < 0.006); // (no blink)
	CHECK(most_step < 0.012);
	CHECK(early < 0.07); // (not the whole beaker turned before the plume has sunk)
	CHECK(clear - was > 0.05); // (and it does turn: the kernel's hydroxide)
	CHECK(seen > 0.03); // (the plume, seen against it)
}

TEST_CASE("plume bench, person-paced: reset after every tap was opened, each vessel is drawn as the bench opened, not the pink it had turned (Stage 1162)") {
	const double frame = 1.0 / 60.0;
	const char *vessels[] = { "stirred", "still", "tall", "big", "for_iron", "indicator", "for_ethanol", "for_cyclohexane" };
	const char *taps[] = { "burette_cu_strong", "burette_cu_weak", "burette_permanganate", "burette_permanganate_weak", "burette_iron", "burette_base", "burette_ethanol", "burette_cyclohexane" };
	pupil::Pupil p;
	open(p);
	const auto run = [&](int n) {
		for (int k = 0; k < n; ++k) {
			p.ui->frame(frame);
			p.ui->optics();
		}
	};
	using Seen = std::array<std::array<double, 4>, 2>;
	const auto seen = [&](const char *id) {
		const lab::OpticsScene &s = p.ui->optics();
		Seen c{};
		for (size_t k = 0; k < c.size(); ++k) {
			const auto at = point(p, id, k == 0 ? 0.55 : 0.85);
			lab::optics_pixel(s, at[0], at[1], c[k].data());
		}
		return c;
	};
	const auto apart = [](const Seen &a, const Seen &b) {
		double most = 0.0;
		for (size_t k = 0; k < a.size(); ++k) {
			for (size_t c = 0; c < 3; ++c) {
				most = std::max(most, std::fabs(a[k][c] - b[k][c]));
			}
		}
		return most;
	};
	run(60);
	std::array<Seen, 8> fresh;
	for (size_t i = 0; i < 8; ++i) {
		fresh[i] = seen(vessels[i]);
	}
	for (const char *t : taps) {
		p.click(std::string("item:") + t);
		run(30);
		p.click(std::string("cap:") + t + "@0.05");
		run(10);
	}
	run(60 * 20);
	CHECK(apart(seen("indicator"), fresh[5]) > 0.05); // (turned pink: something to leave behind)
	p.click("reset");
	for (int k = 1; k <= 120; ++k) {
		run(1);
		if (k != 1 && k != 30 && k != 120) {
			continue;
		}
		for (size_t i = 0; i < 8; ++i) {
			CAPTURE(k);
			CAPTURE(vessels[i]);
			CHECK(apart(seen(vessels[i]), fresh[i]) < 0.02);
		}
	}
}

// PROBE (Stage 1560, not to land): the reset's first frame by three roads
TEST_CASE("PROBE plume reset roads (Stage 1560)") {
	const double frame = 1.0 / 60.0;
	const char *vessels[] = { "stirred", "still", "tall", "big", "for_iron", "indicator", "for_ethanol", "for_cyclohexane" };
	const char *taps[] = { "burette_cu_strong", "burette_cu_weak", "burette_permanganate", "burette_permanganate_weak", "burette_iron", "burette_base", "burette_ethanol", "burette_cyclohexane" };
	for (int mode = 0; mode < 5; ++mode) {
		pupil::Pupil p;
		open(p);
		const auto run = [&](int n) {
			for (int k = 0; k < n; ++k) {
				p.ui->frame(frame);
				p.ui->optics();
			}
		};
		using Seen = std::array<std::array<double, 4>, 2>;
		const auto seen = [&](const char *id) {
			const lab::OpticsScene &s = p.ui->optics();
			Seen c{};
			for (size_t k = 0; k < c.size(); ++k) {
				const auto at = point(p, id, k == 0 ? 0.55 : 0.85);
				lab::optics_pixel(s, at[0], at[1], c[k].data());
			}
			return c;
		};
		const auto apart = [](const Seen &a, const Seen &b) {
			double most = 0.0;
			for (size_t k = 0; k < a.size(); ++k) {
				for (size_t c = 0; c < 3; ++c) {
					most = std::max(most, std::fabs(a[k][c] - b[k][c]));
				}
			}
			return most;
		};
		run(60);
		std::array<Seen, 8> fresh;
		for (size_t i = 0; i < 8; ++i) {
			fresh[i] = seen(vessels[i]);
		}
		for (const char *t : taps) {
			p.click(std::string("item:") + t);
			run(30);
			p.click(std::string("cap:") + t + "@0.05");
			run(10);
		}
		run(60 * 20);
		if (mode == 0) {
			p.click("reset");
		} else if (mode == 1) {
			REQUIRE(p.ui->press("reset"));
		} else if (mode == 2) {
			p.click("reset");
			p.ui->pointer(1450.0f, 600.0f, false);
		} else if (mode == 3) {
			p.click("reset");
			p.ui->key(lab::Ui::KeyEscape);
		} else {
			p.ui->frame(frame); // the reset with the frame's own scene made first, then
			const auto sp = point(p, "stirred", 0.85);
			MESSAGE("stirred's point " << sp[0] << "," << sp[1] << " is " << p.ui->name_at(static_cast<float>(sp[0]), static_cast<float>(sp[1])));
			p.click("reset");
		}
		{
			const auto sp = point(p, "stirred", 0.85), sq = point(p, "stirred", 0.55);
			MESSAGE("mode " << mode << " after the press: " << sp[0] << "," << sp[1] << " is " << p.ui->name_at(static_cast<float>(sp[0]), static_cast<float>(sp[1])) << "; " << sq[0] << "," << sq[1] << " is " << p.ui->name_at(static_cast<float>(sq[0]), static_cast<float>(sq[1])));
		}
		for (int k = 1; k <= 6; ++k) {
			run(1);
			std::string line;
			for (size_t i = 0; i < 8; ++i) {
				line += std::string(" ") + vessels[i] + "=" + std::to_string(apart(seen(vessels[i]), fresh[i]));
			}
			{
				const Seen st = seen("stirred");
				line += " | stirred now " + std::to_string(st[0][0]) + "," + std::to_string(st[0][1]) + "," + std::to_string(st[0][2]) + " / " + std::to_string(st[1][0]) + "," + std::to_string(st[1][1]) + "," + std::to_string(st[1][2]) + " fresh " + std::to_string(fresh[0][0][0]) + "," + std::to_string(fresh[0][0][1]) + "," + std::to_string(fresh[0][0][2]) + " / " + std::to_string(fresh[0][1][0]) + "," + std::to_string(fresh[0][1][1]) + "," + std::to_string(fresh[0][1][2]);
			}
			MESSAGE("mode " << mode << " k " << k << " paused " << p.ui->paused() << ":" << line);
		}
	}
}
