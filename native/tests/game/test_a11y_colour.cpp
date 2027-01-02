// Accessibility's second part (Stage 273, GAME_SPEC §13.18; §18 D29; the roadmap's T-COM-A11Y): colour named as it is
// drawn, every slider stepped by the arrows, a reading said once it settles.
#include "lab/a11y.hpp"
#include "lab/colour_names.hpp"
#include "lab/play.hpp"
#include "lab/spectrometer.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cstdio>
#include <set>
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
		stop = 1.0; // (Stage 288: a nanometre, as a click sets it; 5 until then)
		return v.nm;
	}
	if (slider.rfind("cap:", 0) == 0) {
		stop = 0.01; // (Stage 288: a tap a hundredth)
	}
	return slider.rfind("valve:", 0) == 0 ? v.valve : slider.rfind("collar:", 0) == 0 ? v.air : v.cap; // (Stage 523: a Bunsen's air)
}

// (Stage 679) the pointer over the details' booknote: their panel open
void over_details(lab::Ui &ui) {
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(ui, "booknote:details", x, y));
	ui.pointer(x, y, false);
}

// D29's slider half: `steps` presses of an arrow on a slider (its item chosen) against clicks, one a step, at the value a
// stop on each time; "" when they leave the same lab. `off`: the clicks a stop further each time (the self-test's)
std::string stepped_alike(const std::string &bench, const std::string &tutorial, const std::string &item, int steps, bool up, std::string &said, bool off = false, const std::string &of = "") {
	pupil::Pupil a(bench, tutorial, false), b(bench, tutorial, false);
	for (pupil::Pupil *p : { &a, &b }) {
		p->frames(2);
		p->click("item:" + item); // (the right button: it is chosen, its controls in the readout)
		p->frames(2);
	}
	std::string slider;
	over_details(*a.ui);
	for (const Element &e : a.ui->elements()) {
		if (e.role == Role::Slider && e.name.rfind("speed:", 0) != 0 && e.name.find(":" + item + "@") != std::string::npos && (!of.empty() || e.name.rfind("collar:", 0) != 0) && e.name.rfind(of, 0) == 0) {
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
		over_details(*b.ui);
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

// The disc's truth (O19's: the uniform integral at each wavelength, by the truth's tracer) at every fifth nanometre,
// between them straight, through the observer under the room's light: its L*a*b*
lab::CieLab truth_at(const lab::OpticsScene &scene, double x, double y) {
	std::array<double, lab::SPECTRUM_NM> at{};
	for (int k = 0; k < lab::SPECTRUM_NM; k += 5) {
		at[static_cast<size_t>(k)] = lab::probe_truth(scene, x, y, lab::PROBE_RADIUS_PX, k, 8);
	}
	chem::optics::Spectrum factor{};
	for (int k = 0; k < lab::SPECTRUM_NM; ++k) {
		const int a = k / 5 * 5, b = std::min(a + 5, lab::SPECTRUM_NM - 1);
		const double t = b == a ? 0.0 : static_cast<double>(k - a) / static_cast<double>(b - a);
		factor[static_cast<size_t>(k)] = at[static_cast<size_t>(a)] + t * (at[static_cast<size_t>(b)] - at[static_cast<size_t>(a)]);
	}
	return lab::to_lab(chem::optics::colour(factor));
}

// the least CIEDE2000 from a colour to a block of a name (`swap`: two names' blocks exchanged, the self-test's)
double nearest_named(const lab::CieLab &c, const std::string &name, const std::pair<std::string, std::string> &swap = {}) {
	double best = 1e9;
	for (const lab::ColourBlock &b : lab::colour_blocks()) {
		std::string own = b.level2 == "gray" ? std::string("grey") : b.level2;
		own = own == swap.first ? swap.second : own == swap.second ? swap.first : own;
		if (own == name) {
			best = std::min(best, lab::difference(c, b.lab));
		}
	}
	return best;
}

// D29's colour half: what is wrong with a settled reading against the disc's truth ("" nothing): its colour beyond the
// eye's visible difference, or its name not the truth's where the truth is not that near another name's border
std::string colour_faults(const lab::Ui::ColourRead &read, const lab::CieLab &truth, const std::pair<std::string, std::string> &swap = {}) {
	const double off = lab::eye_difference(read.lab, truth);
	if (off > lab::EYE_VISIBLE) {
		return read.item + ": read " + std::to_string(off) + " from the truth on the eye metric";
	}
	double best = 1e9;
	for (const std::string &n : lab::colour_names()) {
		best = std::min(best, nearest_named(truth, n == "gray" ? std::string("grey") : n, swap));
	}
	const double to_named = nearest_named(truth, read.named.name, swap);
	if (to_named > best + lab::difference(read.lab, truth) + 1e-9) {
		return read.item + ": named " + read.named.name + ", " + std::to_string(to_named - best) + " past the truth's nearest";
	}
	return std::string();
}

// each vessel of a bench pointed at until its colour is named: what is wrong ("" nothing), and how many were read
std::string colours_of(const std::string &bench, const std::string &tutorial, int &read, std::string &names, bool aside = false, const std::pair<std::string, std::string> &swap = {}) {
	pupil::Pupil p(bench, tutorial, false);
	p.frames(2);
	std::string out;
	for (const lab::ItemView &v : p.ui->lab().view().items) {
		float x = 0, y = 0;
		if (v.kind != "vessel" || v.place != "bench" || !p.ui->locate("item:" + v.id, x, y)) {
			continue;
		}
		p.ui->pointer(x, y, false);
		lab::Ui::ColourRead got;
		for (int f = 0; f < 400; ++f) {
			p.frames(1);
			(void)p.ui->optics(); // (as a host does each frame: the scene composed, the reader read)
			if ((got = p.ui->colour_read()).settled && got.item == v.id) {
				break;
			}
		}
		if (!got.settled || got.item != v.id) {
			out += v.id + ": not named (" + got.item + " " + std::to_string(got.settled) + " " + got.named.name + "); ";
			continue;
		}
		++read;
		names += v.id + " " + lab::colour_words(got.named) + "; ";
		bool told = false; // (the tree's value says it: what a screen reader reads)
		for (const lab::a11y::Element &e : p.ui->elements()) {
			told = told || (e.name == "item:" + v.id && e.value.find("colour: " + lab::colour_words(got.named)) != std::string::npos);
		}
		out += told ? std::string() : v.id + ": its colour not in the tree; ";
		const lab::CieLab truth = truth_at(*got.scene, got.x + (aside ? 40.0 : 0.0), got.y);
		const std::string wrong = colour_faults(got, truth, swap);
		out += wrong.empty() ? std::string() : wrong + "; ";
	}
	return out;
}

} // namespace

TEST_CASE("a11y colour: D29: a vessel's colour named as drawn: once read, within the eye's visible difference of its disc's truth and named as the truth is, on benches of coloured solutions and a green powder (Stage 273)") {
	int read = 0;
	std::string names;
	for (const auto &[bench, tutorial] : { std::pair{ "data/benches/fizz.json", "data/tutorials/fizz.json" }, std::pair{ "data/benches/beer.json", "data/tutorials/beer.json" },
		     std::pair{ "data/benches/redox_titration.json", "data/tutorials/redox_titration.json" } }) {
		const std::string wrong = colours_of(bench, tutorial, read, names);
		const std::string said = std::string(bench) + ": " + wrong;
		CHECK_MESSAGE(wrong.empty(), said);
	}
	MESSAGE(names);
	CHECK(read >= 6);
}

TEST_CASE("a11y colour: D29's self-test: the truth taken beside the thing (a reader aimed elsewhere) and two names swapped are both caught (Stage 273)") {
	int none = 0;
	std::string ignored;
	// (Stage 891, inbox question 569) the reader aimed aside on redox_titration's purple: fizz's flask is pale once its
	// floor beside the malachite's cone is drawn bare, as pale as what is beside it
	CHECK(!colours_of("data/benches/redox_titration.json", "data/tutorials/redox_titration.json", none, ignored, true).empty());
	CHECK(!colours_of("data/benches/beer.json", "data/tutorials/beer.json", none, ignored, false, { "blue", "green" }).empty());
}

TEST_CASE("a11y colour: every slider stepped by the arrows does what a click at the value a stop on does: a burner's valve, a burette's tap, a spectrophotometer's wavelength; its value said; D29's self-test: a step sent to the wrong value is found (Stage 273)") {
	std::string said;
	CHECK(stepped_alike("data/benches/flames.json", "data/tutorials/flames.json", "burner", 3, true, said).empty());
	CHECK(said == "15% open");
	CHECK(stepped_alike("data/benches/flames.json", "data/tutorials/flames.json", "burner", 2, true, said, false, "collar:").empty()); // (Stage 523: its air, with its gas until then)
	CHECK(said == "10% open");
	CHECK(stepped_alike("data/benches/rates.json", "data/tutorials/rates.json", "spec", 2, true, said).empty());
	CHECK(said.find(" nm") != std::string::npos);
	CHECK(stepped_alike("data/benches/rates.json", "data/tutorials/rates.json", "spec", 2, false, said).empty());
	CHECK(stepped_alike("data/benches/antacid.json", "data/tutorials/antacid.json", "burette", 2, true, said).empty());
	// the self-test
	CHECK(!stepped_alike("data/benches/flames.json", "data/tutorials/flames.json", "burner", 3, true, said, true).empty());
}

TEST_CASE("a11y colour: a focused reading is said once it has held a second, not while it moves, and not again within two seconds; an item's value is its readout's headline (Stage 273)") {
	pupil::Pupil p("data/benches/fizz.json", "data/tutorials/fizz.json", false);
	p.frames(2);
	p.ui->focus("speed:1");
	CHECK(p.ui->take_spoken().find("1x") != std::string::npos); // (the move: said at once, with its value)
	// (Stage 1421: the clock's keys step 1, 2, 5 a decade, the user's yes to q1415)
	p.ui->key(lab::Ui::KeyText, static_cast<uint32_t>('=')); // (the clock's own key: 2x, not by the focus)
	p.frames(30);
	CHECK(p.ui->take_spoken().empty()); // (half a second: not yet)
	p.ui->key(lab::Ui::KeyText, static_cast<uint32_t>('=')); // (moved again: 5x)
	// a speed said as a whole word ("5x", not the 5x of "0.5x" or "25x")
	const auto says = [](const std::string &text, const std::string &word) {
		for (size_t at = text.find(word); at != std::string::npos; at = text.find(word, at + 1)) {
			const bool starts = at == 0 || text[at - 1] == ' ' || text[at - 1] == ',';
			const size_t end = at + word.size();
			if (starts && (end == text.size() || text[end] == ' ' || text[end] == ',' || text[end] == ';')) {
				return true;
			}
		}
		return false;
	};
	std::string said;
	int at = 0;
	for (int f = 0; f < 240 && said.empty(); ++f) {
		p.frames(1);
		said = p.ui->take_spoken();
		at = f;
	}
	CAPTURE(said);
	CHECK(says(said, "5x")); // (what it settled on, never the 2x it passed)
	CHECK_FALSE(says(said, "2x"));
	CHECK(at >= 59); // (a second after it last moved, two after the focus's own words)
	p.frames(300);
	CHECK(p.ui->take_spoken().empty()); // (said once)
	// an item's value: the readout's line under its title, as the screen shows it
	float x = 0, y = 0;
	REQUIRE(reach::locate(*p.ui, "item:flask", x, y));
	p.ui->pointer(x, y, false);
	p.frames(2);
	bool found = false;
	for (const lab::a11y::Element &e : p.ui->elements()) {
		if (e.name == "item:flask") {
			found = true;
			CHECK(e.value.find(" C, ") != std::string::npos);
			CHECK(e.value.find("kPa") != std::string::npos);
		}
	}
	CHECK(found);
}

TEST_CASE("measured: every ISCC-NBS block's centroid (Kelly 1958, through the 1943 renotation) is named by its own Level 2 name, its lightness its L*; the 29 names of SP 440 each held by a block (Stage 273)") {
	const std::vector<lab::ColourBlock> &blocks = lab::colour_blocks();
	REQUIRE(blocks.size() == 267);
	REQUIRE(lab::colour_names().size() == 29);
	std::set<std::string> held;
	for (const lab::ColourBlock &b : blocks) {
		const lab::ColourName named = lab::colour_name(b.lab);
		CHECK_MESSAGE(named.block == b.n, b.name);
		CHECK(named.name == (b.level2 == "gray" ? std::string("grey") : b.level2));
		CHECK(named.lightness == static_cast<int>(b.lab.l + 0.5));
		held.insert(b.level2);
	}
	CHECK(held == std::set<std::string>(lab::colour_names().begin(), lab::colour_names().end()));
	// the system's ends: white and black (Kelly's 263 and 267), the renotation's lightness
	CHECK(blocks[262].name == "white");
	CHECK(blocks[262].lab.l == doctest::Approx(92.6).epsilon(0.005));
	CHECK(blocks[266].name == "black");
	CHECK(lab::colour_words(lab::colour_name(blocks[266].lab)) == "black, lightness 13");
}

TEST_CASE("a11y colour: the fizz experiment by the keyboard alone at a person's pace (data/plays/keyboard_colour.json): the flask's colour as drawn said with the move to it, or once it settles, as the readout and the tree name it (D29) (Stage 273)") {
	pupil::Pupil p("data/benches/fizz.json", "data/tutorials/fizz.json");
	lab::Play play;
	std::string why;
	REQUIRE_MESSAGE(lab::Play::read(pupil::read("data/plays/keyboard_colour.json"), play, why), why);
	std::string heard;
	for (int i = 0; i < 4000 && play.next(*p.ui); ++i) {
		p.ui->frame(1.0 / 60.0);
		(void)p.ui->optics(); // (as a host does each frame)
		const std::string said = p.ui->take_spoken();
		const bool back = play.mark() == "back to the bench" || play.mark() == "to the flask" || play.mark() == "listened"; // (the bench keeps its place: the flask's square)
		if (back && said.find("colour: ") != std::string::npos) {
			heard = said;
		}
	}
	CHECK(play.over());
	CHECK_MESSAGE(play.missed().empty(), "not reached: " << play.missed());
	CHECK_MESSAGE(play.refused().empty(), play.refused());
	// (Stage 891) its clock runs once the balloon is on, the copper dissolving: listened on, at most a part's telling while
	// it moves and its settling again (Stage 922's MOVING_EVERY_S 10 s, SETTLED_S 1 s, and a second), until the reader
	// has settled and said what it reads
	const auto told_now = [&]() { const lab::Ui::ColourRead r = p.ui->colour_read(); return r.settled && heard.find("colour: " + lab::colour_words(r.named)) != std::string::npos; };
	for (int i = 0; i < 12 * 60 && !told_now(); ++i) {
		p.ui->frame(1.0 / 60.0);
		(void)p.ui->optics();
		const std::string said = p.ui->take_spoken();
		if (said.find("colour: ") != std::string::npos) {
			heard = said;
		}
	}
	const lab::Ui::ColourRead got = p.ui->colour_read();
	REQUIRE(got.settled);
	CHECK(got.item == "flask");
	MESSAGE(heard);
	CHECK(heard.find("colour: " + lab::colour_words(got.named)) != std::string::npos); // (said as it is now)
	CHECK(got.named.name != "white"); // (the copper's colour, no longer the water's)
}

TEST_CASE("a11y colour: the fizz experiment by the keyboard with its clock running: what is said of the flask's colour is what its reader reads, and its colour is told as it settles while its temperature and pH still move (D29) (Stage 922)") {
	// (Watch, 2026-12-23: with the tutorial strict the clock stood at nought, and the test above heard a flask that never
	// changed; running, the Storage panel open over the flask was read and said as its colour, "white, lightness 87", and
	// nothing more was said in 24 s while the copper dissolved: its temperature's digits moved in the same value)
	// (Stage 1955, docs/TDD_1955_TWO_HELD_CLOCKS.md) the reader traces for a millisecond of the machine's clock a frame, so what it
	// has settled at a frame went by how busy the machine was. Played at both ends of that: a clock that stands still, every
	// frame's rays all read, and one a second on at each look, a frame's least read
	bool slow = false;
	SUBCASE("a machine that reads all a frame may") { slow = false; }
	SUBCASE("a machine that reads a frame's least") { slow = true; }
	CAPTURE(slow);
	pupil::Pupil p("data/benches/fizz.json", "data/tutorials/fizz.json", false);
	double ms = 0.0;
	p.ui->set_clock([&ms, slow] { return slow ? ms += 1000.0 : 0.0; });
	lab::Play play;
	std::string why;
	REQUIRE_MESSAGE(lab::Play::read(pupil::read("data/plays/keyboard_colour.json"), play, why), why);
	int coloured = 0, told_after = 0;
	std::string last; // (the last colour said of it)
	bool listened = false;
	for (int i = 0; i < 4000 && play.next(*p.ui); ++i) {
		p.ui->frame(1.0 / 60.0);
		(void)p.ui->optics(); // (as a host does each frame)
		const std::string said = p.ui->take_spoken();
		const size_t at = said.find("colour: ");
		if (at != std::string::npos && said.find("flask") != std::string::npos) {
			const lab::Ui::ColourRead now = p.ui->colour_read();
			INFO("frame " << i << ": " << said);
			CHECK(now.item == "flask");
			CHECK(said.compare(at + 8, lab::colour_words(now.told).size(), lab::colour_words(now.told)) == 0); // (said as it last read settled)
			CHECK(now.told.name != "white"); // (the copper's, never a panel's over it)
			++coloured;
			last = said;
			told_after += listened ? 1 : 0;
			MESSAGE("frame " << i << ": " << said);
		}
		listened = listened || play.mark() == "listened";
	}
	CHECK(play.over());
	CHECK_MESSAGE(play.refused().empty(), play.refused());
	MESSAGE(coloured << " colours said of the flask, " << told_after << " of them after the move to it");
	// (its colour, darkening as the copper dissolves, told again as it settles: the clock runs. Read fast, the step between
	// its first colour and its last may be over before it has held long enough to be told)
	CHECK(told_after >= (slow ? 2 : 1));
	const lab::Ui::ColourRead end = p.ui->colour_read();
	CHECK_MESSAGE(last.find("colour: " + lab::colour_words(end.told)) != std::string::npos, last << " | " << lab::colour_words(end.told));
}
