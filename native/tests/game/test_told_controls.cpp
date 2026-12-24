// The report, the leads and the monitors told to who reads the screen (Stage 1120, GAME_SPEC §13.18; Playtest q991,
// q1013: what a text player could not do without seeing it)
#include "lab/a11y.hpp"
#include "lab/tutorial.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>

#include <functional>
#include <string>
#include <vector>

namespace {

using lab::a11y::Element;

const Element *find(const std::vector<Element> &tree, const std::string &name) {
	for (const Element &e : tree) {
		if (e.name == name) {
			return &e;
		}
	}
	return nullptr;
}

std::string label(lab::Ui &ui, const std::string &name) {
	const std::vector<Element> tree = ui.elements();
	const Element *e = find(tree, name);
	return e ? e->label : "(none)";
}

std::string value(lab::Ui &ui, const std::string &name) {
	const std::vector<Element> tree = ui.elements();
	const Element *e = find(tree, name);
	return e ? e->value : "(none)";
}

bool has(const std::string &text, const std::string &part) {
	return text.find(part) != std::string::npos;
}

// a tutorial played as its gestures say, `after` told of each gesture played (its step, the gesture) until it says stop
void played(pupil::Pupil &p, const std::function<bool(int, const lab::TutorialGesture &)> &after) {
	const auto running = [&] { return p.ui->tutorial()->view().state == lab::TutorialView::Running; };
	p.frames(2);
	for (int guard = 0; guard < 400 && running(); ++guard) {
		const int step = p.ui->tutorial()->view().step;
		for (const lab::TutorialGesture &g : std::vector<lab::TutorialGesture>(p.ui->tutorial()->gestures())) {
			p.play(g);
			if (!after(step, g)) {
				return;
			}
			if (p.ui->tutorial()->view().step != step) {
				break;
			}
		}
		p.frames(1);
		if (p.ui->tutorial()->waiting()) {
			p.resume();
			p.watch([&] { return p.ui->tutorial()->view().step != step || !running(); }, 36000.0, 0.25);
			p.frames(1);
		}
	}
}

bool drawn(lab::Ui &ui, const std::string &part) {
	const lab::DrawList &d = ui.draw();
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text && has(std::string(d.text.data() + c.first, static_cast<size_t>(c.count)), part)) {
			return true;
		}
	}
	return false;
}

} // namespace

TEST_CASE("told controls: the galvanic cell's leads: each jack and clip by its name, the lead in the hand and those laid told as they change (Stage 1120)") {
	pupil::Pupil p("data/benches/galvanic_cell.json", "data/tutorials/galvanic_cell.json");
	bool begun = false, laid = false;
	played(p, [&](int, const lab::TutorialGesture &g) {
		if (g.what == "jack:meter.com" && !begun) {
			begun = true;
			CHECK(label(*p.ui, "jack:meter.com") == "meter's com jack");
			CHECK(label(*p.ui, "jack:meter.a") == "meter's mA jack");
			CHECK(label(*p.ui, "jack:meter.v") == "meter's v jack");
			CHECK(label(*p.ui, "clip:zinc") == "the zinc's clip");
			CHECK(has(value(*p.ui, "jack:meter.com"), "a lead begun here, in the hand"));
			CHECK(has(value(*p.ui, "clip:zinc"), "a lead in the hand from meter's com jack"));
		}
		if (g.what == "clip:zinc" && begun && !laid) {
			laid = true;
			CHECK(value(*p.ui, "clip:zinc") == "led to meter's com jack");
			CHECK(value(*p.ui, "jack:meter.com") == "led to the zinc's clip");
		}
		return true;
	});
	CHECK(begun);
	CHECK(laid);
	// the report: each field by its question and unit, a choice by its question, the check by what the report asks
	CHECK(label(*p.ui, "report:0") == "the cell's voltage, copper's lead on v, zinc's on com, in V");
	CHECK(label(*p.ui, "report:2:0") == "the electrode electrons leave the cell from (its negative terminal): the zinc");
	CHECK(value(*p.ui, "report:check") == "Your report: type or choose each result, then check it");
	const std::vector<Element> tree = p.ui->elements();
	REQUIRE(find(tree, "report:0") != nullptr);
	CHECK(find(tree, "report:0")->role == lab::a11y::Role::TextField);
}

TEST_CASE("told controls: the notebook and the notices are buttons, pressed as they are (Stage 1120)") {
	pupil::Pupil p("data/benches/galvanic_cell.json", "data/tutorials/galvanic_cell.json");
	p.frames(2);
	const std::vector<Element> tree = p.ui->elements();
	for (const char *n : { "notebook", "notices" }) {
		if (const Element *e = find(tree, n)) {
			CHECK_MESSAGE(e->role == lab::a11y::Role::Button, n);
		}
	}
}

TEST_CASE("told controls: no record button while a hand carries the thing, whose press there would put it down (Stage 1120)") {
	pupil::Pupil p("data/benches/galvanic_cell.json", "data/tutorials/galvanic_cell.json");
	played(p, [&](int, const lab::TutorialGesture &g) { return g.drag || g.what != "item:meter"; }); // (chosen, its readings shown)
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(*p.ui, "record:meter:volts", x, y)); // (chosen: its record button in the details)
	REQUIRE(reach::locate(*p.ui, "item:meter", x, y));
	p.ui->pointer(x, y, false);
	p.ui->pointer(x, y, true); // a click on it picks it up (§13.1)
	p.ui->pointer(x, y, false);
	p.frames(1);
	float rx = 0.0f, ry = 0.0f;
	CHECK_FALSE(reach::locate(*p.ui, "record:meter:volts", rx, ry));
}

TEST_CASE("told controls: a multimeter read on its mA input says that alone, no lead off above it (Stage 1120)") {
	pupil::Pupil p("data/benches/electroplating.json", "data/tutorials/electroplating.json");
	bool both = false, amps = false;
	played(p, [&](int, const lab::TutorialGesture &) {
		if (drawn(*p.ui, "on its mA input")) {
			amps = true;
			both = both || drawn(*p.ui, "a lead off");
		}
		return true;
	});
	CHECK(amps);
	CHECK_FALSE(both);
}

TEST_CASE("told controls: a record button by its own word, not a row drawn over it; a monitor's port and sensor by name (Stage 1120)") {
	pupil::Pupil henry("data/benches/henry.json", "data/tutorials/henry.json");
	bool seen = false;
	played(henry, [&](int, const lab::TutorialGesture &) {
		if (const std::string l = label(*henry.ui, "record:co2:celsius"); l != "(none)") {
			seen = true;
			CHECK(l == "+ T");
			return false;
		}
		return true;
	});
	CHECK(seen);
	pupil::Pupil dilution("data/benches/dilution.json", "data/tutorials/dilution.json");
	bool ports = false;
	played(dilution, [&](int, const lab::TutorialGesture &) {
		if (label(*dilution.ui, "port:monitor1") != "(none)") {
			ports = true;
			CHECK(has(label(*dilution.ui, "port:monitor1"), "monitor1's signal port"));
			CHECK(has(label(*dilution.ui, "sense:monitor1"), "monitor1's sensor"));
			return false;
		}
		return true;
	});
	CHECK(ports);
}
