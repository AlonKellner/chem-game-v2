// What the element tree does not tell (Stage 1054, GAME_SPEC §13.18; lab/a11y_gaps.hpp)
#include "lab/a11y_gaps.hpp"
#include "lab/tutorial.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace {

using lab::a11y::Element;
using lab::a11y::Gap;

// a gap's family on this screen: its numbers one #, the things' own names one *
std::string family(const std::string &what, const std::vector<Element> &tree) {
	std::vector<std::string> ids;
	for (const Element &e : tree) {
		if (e.name.rfind("item:", 0) == 0) {
			ids.push_back(e.name.substr(5));
		}
	}
	std::sort(ids.begin(), ids.end(), [](const std::string &a, const std::string &b) { return a.size() > b.size(); });
	const auto letter = [&](size_t i) { return i < what.size() && (std::isalnum(static_cast<unsigned char>(what[i])) != 0 || what[i] == '_'); };
	std::string out;
	for (size_t i = 0; i < what.size();) {
		const auto id = std::find_if(ids.begin(), ids.end(), [&](const std::string &x) { return what.compare(i, x.size(), x) == 0 && !letter(i + x.size()) && (i == 0 || !letter(i - 1)); });
		if (id != ids.end()) {
			out += '*';
			i += id->size();
		} else {
			out += what[i++];
		}
	}
	return lab::a11y::family_of(out);
}

// every gap of a tutorial played to its end, by kind and family, looked for after each gesture
std::map<std::string, int> found_in(const std::string &id) {
	pupil::Pupil p("data/benches/" + id + ".json", "data/tutorials/" + id + ".json");
	std::map<std::string, int> found;
	const auto look = [&] {
		const std::vector<Element> tree = p.ui->elements();
		for (const Gap &g : lab::a11y::gaps(tree, p.ui->draw(), p.ui->message())) {
			++found[std::string(lab::a11y::gap_name(g.kind)) + ": " + family(g.what, tree)];
		}
	};
	const auto running = [&] { return p.ui->tutorial()->view().state == lab::TutorialView::Running; };
	p.frames(2);
	look();
	for (int guard = 0; guard < 400 && running(); ++guard) {
		const int step = p.ui->tutorial()->view().step;
		for (const lab::TutorialGesture &g : std::vector<lab::TutorialGesture>(p.ui->tutorial()->gestures())) {
			p.play(g);
			look();
			if (p.ui->tutorial()->view().step != step) {
				break;
			}
		}
		p.frames(1);
		if (p.ui->tutorial()->waiting()) {
			p.resume();
			p.watch([&] { return p.ui->tutorial()->view().step != step || !running(); }, 36000.0, 0.25);
			p.frames(1);
			look();
		}
	}
	CHECK(p.ui->tutorial()->view().state == lab::TutorialView::Complete);
	return found;
}

// what differs from the list held: a gap that is new, and one that is no more (taken out of the list, which only falls)
std::string differs(const std::map<std::string, int> &found, const std::set<std::string> &held) {
	std::string out;
	for (const auto &[what, n] : found) {
		out += held.count(what) != 0 ? "" : "new: " + what + "\n";
	}
	for (const std::string &what : held) {
		out += found.count(what) != 0 ? "" : "no more: " + what + "\n";
	}
	return out;
}

// (the lists: what the tree does not tell today, # a number and * a thing's own name. They only fall: a gap mended is taken
// out, and none is put in but with its reason in the TDD of the stage that makes it)
const std::set<std::string> EVERYWHERE = {
	"no name: speed:#",
	"not told: #:#",
	"not told: #x",
	"not told: notebook #",
	"not told: notices #",
};

// (its `more` beside those of everywhere)
void held(const std::string &id, std::set<std::string> more) {
	more.insert(EVERYWHERE.begin(), EVERYWHERE.end());
	CHECK(differs(found_in(id), more) == "");
}

} // namespace

TEST_CASE("a11y gaps: fizz's, no more than the list and no fewer (D28) (Stage 1054)") {
	held("fizz", {
		"not told: #:#  CO#(aq) appeared in *",
	});
}

TEST_CASE("a11y gaps: titration's, no more than the list and no fewer (D28) (Stage 1054)") {
	held("titration", {
		"no name: cap:*@#",
		"no name: panel:slider@#",
		"no name: record:*:celsius",
		"no name: record:*:kpa",
		"no name: record:*:ph",
		"no name: record:*:scale_ml",
		"no name: record:*:us_cm",
		"no name: report:#",
		"not told: #-# nm",
		"not told: #:#  HSO#-(aq) is used up in *",
		"not told: #:#  Na+(aq) appeared in *",
		"not told: * (vessel, bench)",
		"not told: * (vessel, on)",
		"not told: * into *",
		"not told: A #",
		"not told: Everything was made and handed in. What was",
		"not told: Experiment: a titration",
		"not told: M",
		"not told: Only what the step asks is taken",
		"not told: Reset (at the top) plays it again.",
		"not told: Setting up",
		"not told: Titrating",
		"not told: Your report: type or choose each result, then check it",
		"not told: about # mL, by hand",
		"not told: absorbs most at # nm, absorbance #",
		"not told: cap #% open, set by player at # s",
		"not told: colour: reading",
		"not told: every element, mass and energy: unchanged",
		"not told: liquid to about # mL by its marks (every # mL)",
		"not told: measured:",
		"not told: mmol",
		"not told: reads # mL from its zero line (class A, +-#)",
		"not told: step # of #",
		"not told: stir on, set by player at # s",
		"not told: tap",
		"not told: the * run in",
		"not told: the *'s concentration",
		"not told: world: # g, -# kJ",
	});
}

TEST_CASE("a11y gaps: galvanic_cell's, no more than the list and no fewer (D28) (Stage 1054)") {
	held("galvanic_cell", {
		"no name: clip:*",
		"no name: jack:*.a",
		"no name: jack:*.com",
		"no name: jack:*.v",
		"no name: panel:slider@#",
		"no name: record:*:amps",
		"no name: record:*:volts",
		"no name: report:#",
		"no name: tubing:bridge",
		"not told: *  # C",
		"not told: Everything was made and handed in. What was",
		"not told: Experiment: a galvanic cell",
		"not told: Only what the step asks is taken",
		"not told: Reset (at the top) plays it again.",
		"not told: Your report: type or choose each result, then check it",
		"not told: before the bridge was laid, the * read",
		"not told: measured:",
		"not told: step # of #",
		"not told: the cell's voltage, *'s lead on v, *'s on com",
		"not told: the electrode electrons leave the cell from (its negative terminal)",
	});
}

TEST_CASE("a11y gaps: calorimeter's, no more than the list and no fewer (D28) (Stage 1054)") {
	held("calorimeter", {
		"no name: divider:*",
		"no name: panel:slider@#",
		"no name: record:*:celsius",
		"no name: record:*:kpa",
		"no name: record:*:ph",
		"no name: record:*:us_cm",
		"no name: report:#",
		"no name: stir:*",
		"not told: #-# nm",
		"not told: #:#  * is empty: nothing more..",
		"not told: *  # C",
		"not told: * (vessel, bench)",
		"not told: * into *",
		"not told: A #",
		"not told: Everything was made and handed in. What was",
		"not told: Experiment: the heat of neutralisation",
		"not told: Mixing",
		"not told: Only what the step asks is taken",
		"not told: Reset (at the top) plays it again.",
		"not told: Your report: type or choose each result, then check it",
		"not told: about # mL, by hand",
		"not told: absorbs most at # nm, absorbance #",
		"not told: colour: reading",
		"not told: every element, mass and energy: unchanged",
		"not told: kJ/mol",
		"not told: measured:",
		"not told: reads # mL (divisions of # mL)",
		"not told: step # of #",
		"not told: stir on, set by player at # s",
		"not told: the heat of neutralisation, for each mole of water",
		"not told: world: # g, -# kJ",
	});
}

TEST_CASE("a11y gaps: a label, a value and a word taken out are each found, and a number told finer than it is painted is told (Stage 1054)") {
	pupil::Pupil p("data/benches/fizz.json", "data/tutorials/fizz.json");
	p.frames(2);
	const std::vector<Element> tree = p.ui->elements();
	const lab::DrawList &d = p.ui->draw();
	const auto has = [&](const std::vector<Element> &t, Gap::Kind kind, const std::string &what) {
		const std::vector<Gap> g = lab::a11y::gaps(t, d);
		return std::any_of(g.begin(), g.end(), [&](const Gap &x) { return x.kind == kind && x.what == what; });
	};
	std::vector<Element> less = tree;
	const auto pause = std::find_if(less.begin(), less.end(), [](const Element &e) { return e.name == "pause"; });
	REQUIRE(pause != less.end());
	CHECK(!has(tree, Gap::NoName, "pause"));
	CHECK(!has(tree, Gap::Unsaid, "pause"));
	pause->label.clear();
	CHECK(has(less, Gap::NoName, "pause"));
	CHECK(has(less, Gap::Unsaid, "pause"));
	const auto speed = std::find_if(less.begin(), less.end(), [](const Element &e) { return e.role == lab::a11y::Role::Slider; });
	REQUIRE(speed != less.end());
	CHECK(!has(tree, Gap::NoValue, speed->name));
	speed->value.clear();
	CHECK(has(less, Gap::NoValue, speed->name));

	// painted "flask 20.1 C": told by "flask, conical flask" at 20.13 C, not at 21.13 C, nor by two elements between them
	lab::DrawList one;
	const std::string text = "flask 20.1 C";
	lab::DrawCommand c;
	c.type = lab::DrawCommand::Text;
	c.x = 100.0f, c.y = 100.0f, c.h = 16.0f, c.color = 0xffffffffu, c.first = 0, c.count = static_cast<int>(text.size());
	one.text.assign(text.begin(), text.end());
	one.commands.push_back(c);
	Element flask, other;
	flask.name = "item:flask", flask.label = "flask, conical flask", flask.value = "20.13 C";
	CHECK(lab::a11y::gaps({ flask }, one).empty());
	flask.value = "21.13 C";
	CHECK(lab::a11y::gaps({ flask }, one).size() == 1);
	other.name = "item:jar", other.label = "jar, beaker", other.value = "20.13 C";
	CHECK(lab::a11y::gaps({ flask, other }, one).size() == 1);
	CHECK(differs({ { "no name: a", 1 } }, { "no name: b" }) == "new: no name: a\nno more: no name: b\n"); // (each way)
	CHECK(lab::a11y::family_of("reads 12.30 mL at 5, 7.") == "reads # mL at #, #.");
}
