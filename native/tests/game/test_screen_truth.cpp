// The screen tells the truth (Stage 1047, Playtest's rounds 3 and 4): a refusal says why, the element tree names each
// control as it is, and a flame's colour is told in words
#include "lab/a11y.hpp"
#include "lab/tutorial.hpp"
#include "lab/ui.hpp"
#include <doctest/doctest.h>
#include "pupil.hpp"
#include <set>
#include <string>

namespace {

// each step's own gestures played, the lab waited on, until the tutorial is at step `n` (from 0)
void to_step(pupil::Pupil &p, int n) {
	while (p.ui->tutorial()->view().step < n) {
		const int at = p.ui->tutorial()->view().step;
		const std::vector<lab::TutorialGesture> gs = p.ui->tutorial()->gestures();
		for (const lab::TutorialGesture &g : gs) {
			p.play(g);
		}
		p.watch([&]() { return p.ui->tutorial()->view().step > at; }, 3600.0);
	}
}

std::vector<lab::a11y::Element> tree(pupil::Pupil &p) {
	p.ui->frame(1.0 / 60.0);
	p.ui->draw();
	return p.ui->elements();
}

} // namespace

// (Playtest dem8: the monitor's quantity, a volume's button named "purity", purity's own beside it)
TEST_CASE("screen truth: an alarm's quantity editor names each measure's button its own, a volume's \"volume\" (Stage 1047)") {
	pupil::Pupil p("data/benches/lab.json", "data/tutorials/demo.json");
	to_step(p, 23); // ("Watch the flask's water": a material, then water, then its measure)
	p.play({ .what = "edit:kind:material" });
	p.play({ .what = "edit:material:water" });
	std::set<std::string> labels;
	std::string volume;
	int measures = 0;
	for (const lab::a11y::Element &e : tree(p)) {
		if (e.name.rfind("edit:measure:", 0) == 0) {
			++measures;
			CHECK_MESSAGE(labels.insert(e.label).second, e.name << " named \"" << e.label << "\" as another is");
			volume = e.name == "edit:measure:ml" ? e.label : volume;
		}
	}
	CHECK(measures >= 4);
	CHECK(volume == "volume");
}

// (Playtest dem6, r-demo: "Not now" eight times at a square the monitor stood on)
TEST_CASE("screen truth: a step that asks a part set on a free square, given a taken one, says what stands there (Stage 1047)") {
	pupil::Pupil p("data/benches/lab.json", "data/tutorials/demo.json");
	to_step(p, 27); // ("An alarm": from the parts' tab onto a free square)
	std::string why, on;
	for (const lab::ItemView &v : p.ui->lab().view().items) {
		on = on.empty() && v.place == "bench" && v.col >= 0 ? v.id : on;
	}
	REQUIRE(!on.empty());
	(void)p.lab::Pupil::drag("drawer:alarm", "item:" + on, why); // (played; the screen refuses it)
	p.ui->frame(1.0 / 60.0);
	CHECK_MESSAGE(p.ui->message().find("\"" + on + "\" stands there") != std::string::npos, p.ui->message());
	CHECK(p.ui->message().find("free square") != std::string::npos);
}

// (Playtest p-metals, p-earths: a report's text read as the record buttons' names, "B is", "grow less soluble")
TEST_CASE("screen truth: under a report, no record button is in the element tree (Stage 1047)") {
	pupil::Pupil p("data/benches/oil_and_water.json", "data/tutorials/oil_and_water.json");
	pupil::follow_through(p, 600);
	std::string why;
	(void)p.lab::Pupil::click("item:blue", why);
	float rx = 0.0f, ry = 0.0f;
	p.at("report:0:0", rx, ry); // (the details open on it, as a person opens them)
	int records = 0, reports = 0;
	for (const lab::a11y::Element &e : tree(p)) {
		records += e.name.rfind("record:", 0) == 0 ? 1 : 0;
		reports += e.name.rfind("report:", 0) == 0 ? 1 : 0;
	}
	REQUIRE(reports > 0);
	CHECK(records == 0);
}

// (Playtest: a flame test can't be done by who reads the screen) sodium's flame named yellow or orange in words
TEST_CASE("screen truth: a burner's flame coloured by sodium is told in the element tree, yellow or orange (Stage 1047)") {
	pupil::Pupil p("data/benches/flames.json", "data/tutorials/flames.json");
	to_step(p, 4); // (sodium in the flame)
	std::string said;
	for (const lab::a11y::Element &e : tree(p)) {
		said = e.name == "item:burner" ? e.value : said;
	}
	MESSAGE(said);
	const size_t at = said.find("its flame coloured ");
	REQUIRE(at != std::string::npos);
	const std::string colour = said.substr(at + 19);
	CHECK_MESSAGE((colour.find("yellow") != std::string::npos || colour.find("orange") != std::string::npos), colour);
}
