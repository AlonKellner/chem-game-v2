// Accessibility's second part (Stage 273, GAME_SPEC §13.18; §18 D29; the roadmap's T-COM-A11Y): colour named as it is
// drawn, every slider stepped by the arrows, a reading said once it settles.
#include "lab/a11y.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <cstdio>
#include <string>
#include <vector>

namespace {

using lab::a11y::Element;
using lab::a11y::Role;

std::string share_of(double u) {
	char s[32];
	std::snprintf(s, sizeof s, "%g", u);
	return s;
}

// a slider's setting in the view, as a share of its track, and its stop (as GAME_SPEC §13.18 gives them)
double setting(pupil::Pupil &p, const std::string &slider, double &stop) {
	const std::string id = slider.substr(slider.find(':') + 1, slider.find('@') - slider.find(':') - 1);
	const lab::ItemView v = p.item(id);
	stop = 0.05;
	if (slider.rfind("nm:", 0) == 0) {
		stop = 5.0;
		return v.nm;
	}
	return slider.rfind("valve:", 0) == 0 ? v.valve : v.cap;
}

// D29's slider half: `steps` presses of an arrow on a slider (its item chosen) against clicks, one a step, at the value a
// stop on each time; "" when they leave the same lab. `off`: the clicks a stop further each time (the self-test's)
std::string stepped_alike(const std::string &bench, const std::string &tutorial, const std::string &item, int steps, bool up, std::string &said, bool off = false) {
	pupil::Pupil a(bench, tutorial, false), b(bench, tutorial, false);
	for (pupil::Pupil *p : { &a, &b }) {
		p->frames(2);
		p->click("item:" + item); // (the right button: it is chosen, its controls in the readout)
		p->frames(2);
	}
	std::string slider;
	for (const Element &e : a.ui->elements()) {
		if (e.role == Role::Slider && e.name.rfind("speed:", 0) != 0 && e.name.find(":" + item + "@") != std::string::npos) {
			slider = e.name;
		}
	}
	if (slider.empty()) {
		return item + ": no slider in the tree";
	}
	a.ui->focus(slider);
	const std::string family = slider.substr(0, slider.find('@') + 1);
	for (int k = 0; k < steps; ++k) {
		double stop = 0.0;
		const double now = setting(b, slider, stop);
		a.ui->key(up ? lab::Ui::KeyRight : lab::Ui::KeyLeft);
		said = a.ui->take_spoken();
		const double to = now + (up ? 1 : -1) * stop * (off ? 2 : 1);
		float x = 0, y = 0;
		if (!b.ui->locate(family + share_of(to), x, y)) {
			return family + share_of(to) + ": not located";
		}
		b.ui->pointer(x, y, false);
		b.ui->pointer(x, y, true);
		b.ui->pointer(x, y, false);
		a.frames(1);
		b.frames(1);
	}
	return a.ui->lab().digest() == b.ui->lab().digest() ? std::string() : slider + ": another lab";
}

} // namespace

TEST_CASE("a11y colour: every slider stepped by the arrows does what a click at the value a stop on does: a burner's valve, a burette's tap, a spectrophotometer's wavelength; its value said; D29's self-test: a step sent to the wrong value is found (Stage 273)") {
	std::string said;
	CHECK(stepped_alike("data/benches/flames.json", "data/tutorials/flames.json", "burner", 3, true, said).empty());
	CHECK(said == "15% open");
	CHECK(stepped_alike("data/benches/rates.json", "data/tutorials/rates.json", "spec", 2, true, said).empty());
	CHECK(said.find(" nm") != std::string::npos);
	CHECK(stepped_alike("data/benches/rates.json", "data/tutorials/rates.json", "spec", 2, false, said).empty());
	CHECK(stepped_alike("data/benches/antacid.json", "data/tutorials/antacid.json", "burette", 2, true, said).empty());
	// the self-test
	CHECK(!stepped_alike("data/benches/flames.json", "data/tutorials/flames.json", "burner", 3, true, said, true).empty());
}
