// A tip takes lab time (Stage 1522, GAME_SPEC §13 `tip`; docs/TDD_1522_A_TIP_TAKES_ITS_TIME.md): begun by a command, run by the lab's steps.
#include "lab/lab.hpp"
#include "lab/journal.hpp"
#include "lab/optics_scene.hpp"
#include "lab/signals.hpp"
#include "lab/ui.hpp"
#include "lab/verify.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace {

using json = nlohmann::json;

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}
// a 50 mL beaker of solids by an empty (or filled) 250 mL one
std::string bench(const json &solids, const json &into) {
	const auto vessel = [](const char *id, int ml, int col, int row, const json &contents) {
		return json{ { "id", id }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", ml }, { "wall", "glass" }, { "wall_g", 80 }, { "at", { col, row } }, { "contents", contents } };
	};
	return json{ { "format", "chem-bench/2" }, { "grid", { 40, 15 } }, { "room", { { "celsius", 20 }, { "air_mol", 1000 } } },
		{ "items", { vessel("jar", 50, 3, 7, solids), vessel("into", 250, 20, 7, into) } } }.dump();
}
std::unique_ptr<lab::Lab> open(const json &solids, const json &into = json::object()) {
	std::string why;
	auto l = lab::Lab::open(bench(solids, into), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
void ok(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
// the limit of a step's share: s = 6u^5 - 15u^4 + 10u^3 is fastest half way, 1.875 of its mean, and the shortest tip is
// 24 steps: 1.875 / 24 = 0.0781
constexpr double MOST_A_STEP = 0.08;
const json BEGIN{ { "do", "tip" }, { "from", "jar" }, { "to", "into" }, { "all", true }, { "begin", true } };
const lab::ItemView &item(const lab::LabView &v, const std::string &id) {
	return *std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &i) { return i.id == id; });
}
// quanta (1e-12 mol) of a species: the view's mol is the integer times 1e-12, exact in a double at these amounts
int64_t quanta(const lab::Lab &l, const std::string &id, const std::string &species) {
	const lab::LabView v = l.view();
	int64_t n = 0;
	for (const lab::SubstanceView &s : item(v, id).contents) {
		n += s.species == species && s.phase == 's' ? std::llround(s.mol * 1e12) : 0;
	}
	return n;
}
} // namespace

TEST_CASE("timed tip: a heap leaves over its time and not a quantum is lost at any step (Stage 1522)") {
	for (const double g : { 10.0, 50.0 }) { // (a hand's 0.4 s; a heap its lip passes in longer)
		auto l = open({ { "quartz", { { "g", g } } } });
		const int64_t all = quanta(*l, "jar", "quartz");
		const double bulk_ml = item(l->view(), "jar").solid_ml / 0.5; // (PACKING)
		const int64_t steps = std::llround(std::ceil(std::max(0.4, bulk_ml / 25.0) * 60.0 - 1e-6)); // (a beaker's 25 mL/s)
		ok(*l, BEGIN);
		CHECK(quanta(*l, "jar", "quartz") == all); // (begun: nothing has moved, no time has passed)
		CHECK(l->ticks() == 0);
		int64_t was = all, taken = 0;
		std::string why;
		for (; taken < 200 && was > 0; ++taken) {
			REQUIRE_MESSAGE(l->advance(1, why), why);
			const int64_t now = quanta(*l, "jar", "quartz");
			CHECK(now + quanta(*l, "into", "quartz") == all); // limit 0: amounts are integers (GAME_SPEC §4)
			CHECK(now <= was);
			CHECK(static_cast<double>(was - now) <= MOST_A_STEP * static_cast<double>(all));
			was = now;
		}
		MESSAGE(g << " g gone in " << taken << " steps, by the design " << steps);
		CHECK(std::llabs(taken - steps) <= 1); // limit: one step, the end falling within one
	}
}

TEST_CASE("timed tip: a script's tip is waited out and moves what it asked, to the quantum (Stage 1522)") {
	auto l = open({ { "quartz", { { "g", 10 } } } });
	const int64_t all = quanta(*l, "jar", "quartz");
	ok(*l, { { "do", "tip" }, { "from", "jar" }, { "to", "into" }, { "species", "quartz" }, { "g", 4 } });
	// limit 1 quantum: 4 g of 10 g, each of the two amounts rounded to a whole quantum
	CHECK(std::fabs(static_cast<double>(quanta(*l, "into", "quartz")) - 0.4 * static_cast<double>(all)) <= 1.0);
	CHECK(quanta(*l, "jar", "quartz") + quanta(*l, "into", "quartz") == all);
	CHECK(l->ticks() == std::llround(0.4 * lab::TICKS_PER_SECOND)); // limit 0: its end is an event a step ends at
}

TEST_CASE("timed tip: at 1x, 10x and 100x it ends the same (Stage 1522)") {
	const auto end = [](int64_t speed) {
		auto l = open({ { "quartz", { { "g", 5 } } }, { "sodium_chloride", { { "g", 5 } } } }, { { "water", { { "g", 100 } } } });
		ok(*l, BEGIN);
		std::string why;
		while (l->ticks() < 5 * 60 * lab::STEP_TICKS) { // (5 s: a whole number of frames at each speed)
			REQUIRE_MESSAGE(l->run(speed * lab::STEP_TICKS, why), why); // (a frame's span)
		}
		return l;
	};
	const auto one = end(1);
	const auto grams = [](const lab::Lab &l, const char *species) {
		double g = 0.0;
		for (const lab::SubstanceView &s : item(l.view(), "into").contents) {
			g += s.species == species ? s.g : 0.0;
		}
		return g;
	};
	for (const int64_t speed : { 10, 100 }) {
		const auto l = end(speed);
		CHECK(l->ticks() == one->ticks());
		CHECK(quanta(*l, "jar", "quartz") == 0);
		CHECK(quanta(*l, "into", "quartz") == quanta(*one, "into", "quartz")); // limit 0: sand reacts with nothing
		// limits: the readings' own resolutions (converge.cpp: 0.01 g, 0.1 C)
		CHECK(std::fabs(grams(*l, "sodium_chloride") - grams(*one, "sodium_chloride")) <= 0.01);
		CHECK(std::fabs(item(l->view(), "into").celsius - item(one->view(), "into").celsius) <= 0.1);
	}
}

TEST_CASE("timed tip: saved in mid-tip it goes on the same, digest for digest; with none under way a save says nothing of it (Stage 1522)") {
	auto l = open({ { "quartz", { { "g", 10 } } } }, { { "water", { { "g", 50 } } } });
	CHECK(l->save().find("\"tips\"") == std::string::npos); // (so an older save opens as it was)
	ok(*l, BEGIN);
	std::string why;
	REQUIRE(l->advance(10, why));
	const std::string saved = l->save();
	CHECK(saved.find("\"tips\"") != std::string::npos);
	auto loaded = lab::Lab::load(saved, why, l->tables());
	REQUIRE_MESSAGE(loaded != nullptr, why);
	auto copy = l->copy();
	for (int k = 0; k < 30; ++k) { // (past its end at the 24th)
		for (lab::Lab *x : { l.get(), loaded.get(), copy.get() }) {
			REQUIRE_MESSAGE(x->advance(1, why), why);
		}
		CHECK(loaded->digest() == l->digest()); // limit 0: D2
		CHECK(copy->digest() == l->digest());
	}
	CHECK(quanta(*l, "jar", "quartz") == 0);
	CHECK(l->save().find("\"tips\"") == std::string::npos);
}

TEST_CASE("timed tip: the source taken away in mid-tip stops it: what is gone is gone, the rest stays (Stage 1522)") {
	auto l = open({ { "quartz", { { "g", 10 } } } });
	const int64_t all = quanta(*l, "jar", "quartz");
	ok(*l, BEGIN);
	std::string why;
	REQUIRE(l->advance(12, why));
	ok(*l, BEGIN); // (a second from the same jar: it waits, and is dropped with the first)
	const int64_t left = quanta(*l, "jar", "quartz");
	// limit 0.02 of it: half way in time is half of it (s is even about its middle), whole quanta apart
	CHECK(std::fabs(static_cast<double>(left) / static_cast<double>(all) - 0.5) <= 0.02);
	ok(*l, { { "do", "place" }, { "item", "jar" }, { "at", { 10, 7 } } });
	const int64_t stopped = quanta(*l, "jar", "quartz"); // (the command may end the step in hand: one share more)
	CHECK(stopped > 0);
	CHECK(static_cast<double>(left - stopped) <= MOST_A_STEP * static_cast<double>(all));
	REQUIRE(l->advance(60, why));
	CHECK(quanta(*l, "jar", "quartz") == stopped); // limit 0: nothing leaves a jar set down
	CHECK(stopped + quanta(*l, "into", "quartz") == all);
	CHECK(l->save().find("\"tips\"") == std::string::npos); // (neither is under way)
}

TEST_CASE("timed tip: a second tip from the same jar waits for the first, and takes what is there as it begins; a script's waits both out (Stage 1522)") {
	const json some{ { "do", "tip" }, { "from", "jar" }, { "to", "into" }, { "species", "quartz" }, { "g", 4 }, { "begin", true } };
	const int64_t shortest = std::llround(0.4 * lab::TICKS_PER_SECOND);
	auto l = open({ { "quartz", { { "g", 10 } } } });
	const int64_t all = quanta(*l, "jar", "quartz");
	ok(*l, some);
	ok(*l, BEGIN);
	CHECK(l->ticks() == 0);
	std::string why;
	REQUIRE_MESSAGE(l->run(shortest, why), why);
	// limit: the first's 4 g of 10 and one step of the second's 6 g (its start falling within the first's last step)
	const double first = static_cast<double>(quanta(*l, "into", "quartz")) / static_cast<double>(all);
	CHECK(first >= 0.4 - 1e-9);
	CHECK(first <= 0.4 + 0.6 * MOST_A_STEP);
	REQUIRE_MESSAGE(l->run(shortest + lab::STEP_TICKS, why), why); // limit: one step, for that start
	CHECK(quanta(*l, "jar", "quartz") == 0);
	CHECK(quanta(*l, "into", "quartz") == all);

	auto script = open({ { "quartz", { { "g", 10 } } } });
	ok(*script, some);
	ok(*script, { { "do", "tip" }, { "from", "jar" }, { "to", "into" }, { "all", true } });
	CHECK(quanta(*script, "jar", "quartz") == 0);
	CHECK(quanta(*script, "into", "quartz") == all);
	CHECK(std::llabs(script->ticks() - 2 * shortest) <= lab::STEP_TICKS);
}

TEST_CASE("timed tip: heard as one rattle of its own length, its energy today's (Stage 1522)") {
	std::string why;
	auto ui = lab::Ui::open(bench({ { "malachite", { { "g", 2 }, { "particles", 6600 } } } }, json::object()), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	std::vector<float> out(2 * 800);
	const auto frame = [&] { // a frame's energy
		ui->frame(1.0 / 60.0);
		ui->sound(out.data(), 800, 48000);
		double e = 0.0;
		for (const float x : out) {
			e += static_cast<double>(x) * x;
		}
		return e;
	};
	for (int k = 0; k < 30; ++k) {
		frame();
	}
	ok(ui->lab(), BEGIN); // (TODAY_DB: the same without "begin", on main)
	std::vector<double> e;
	for (int k = 0; k < 120; ++k) {
		e.push_back(frame());
	}
	double sum = 0.0;
	for (const double x : e) {
		sum += x;
	}
	const double db = 10.0 * std::log10(std::max(sum, 1e-30));
	// TODAY_DB: this case on main at 3efd7b0f8e, before the kernel commit, the tip without "begin" (a runner, 2026-12-26)
	const double TODAY_DB = -8.64;
	MESSAGE("the tip's whole energy " << db << " dB");
	CHECK(std::fabs(db - TODAY_DB) <= 3.0); // limit: the design's "a few dB": 3 is a doubling, what a part played twice would give
	double most = 0.0, late = 0.0;
	for (size_t k = 0; k < e.size(); ++k) {
		most = std::max(most, e[k]);
		late += k >= 45 ? e[k] : 0.0; // (0.4 s, a fall of some 0.15 s, the mixer's glide: over by 0.75 s)
	}
	CHECK(late <= 0.01 * sum); // limit: 20 dB under the whole, where shares of 0.4 s each would leave much more
	for (size_t k = 14; k < 24; ++k) { // (its middle)
		CHECK(e[k] >= 0.05 * most); // limit 13 dB: no silence between two steps' shares, so no strike a step
	}
}

TEST_CASE("timed tip: a tutorial's clock, standing for a gesture, runs for the tip it asked for, and its step passes once all is in (Stage 1522)") {
	std::string why;
	auto p = lab::Pupil::open(read("data/benches/fizz.json"), read("data/tutorials/fizz.json"), true, why);
	REQUIRE_MESSAGE(p != nullptr, why);
	for (const lab::TutorialGesture &g : std::vector<lab::TutorialGesture>(p->ui->tutorial()->gestures())) {
		REQUIRE_MESSAGE(p->play(g, why), why);
	}
	int frames = 0;
	for (; frames < 60 && p->tutorial().step == 0; ++frames) { // limit 60 frames: a second for a tip of 0.4 s
		p->frame(1.0 / 60.0);
	}
	CHECK(p->tutorial().step == 1);
	CHECK(quanta(p->ui->lab(), "jar", "malachite") == 0);
}

TEST_CASE("timed tip: a mass recorded by a quick player right after the tip is the whole tablet's (Stage 1522)") {
	std::string why;
	auto p = lab::Pupil::open(read("data/benches/antacid.json"), read("data/tutorials/antacid.json"), true, why);
	REQUIRE_MESSAGE(p != nullptr, why);
	const auto gestures = [&] {
		for (const lab::TutorialGesture &g : std::vector<lab::TutorialGesture>(p->ui->tutorial()->gestures())) {
			REQUIRE_MESSAGE(p->play(g, why), why); // (no frame of the player's own between two gestures)
		}
	};
	gestures(); // the flask on the balance, tared
	for (int k = 0; k < 600 && p->tutorial().step == 0; ++k) { // (10 s: a balance settles)
		p->frame(1.0 / 60.0);
	}
	REQUIRE(p->tutorial().step == 1);
	double tablet = 0.0;
	const lab::LabView before = p->ui->lab().view();
	for (const lab::SubstanceView &s : item(before, "tablet").contents) {
		tablet += s.phase == 's' && !s.wall ? s.g : 0.0;
	}
	REQUIRE(tablet > 0.2);
	gestures(); // the tablet tipped in, its mass recorded
	const lab::LabView v = p->ui->lab().view();
	REQUIRE(!v.notebook.empty());
	MESSAGE("recorded " << v.notebook.back().value << " g of a tablet of " << tablet << " g");
	CHECK(std::fabs(v.notebook.back().value - tablet) <= 0.01); // limit: the design's, 0.01 g
}

TEST_CASE("timed tip: a tip begun among frames replays to every record, bit for bit (Stage 1522)") {
	std::string why;
	auto l = open({ { "quartz", { { "g", 10 } } } }, { { "water", { { "g", 50 } } } });
	lab::Journal journal("test", *l);
	journal.set_digest_every(lab::STEP_TICKS);
	journal.opened(*l, "open");
	l->set_journal(&journal);
	REQUIRE_MESSAGE(l->run(10 * lab::STEP_TICKS, why), why);
	ok(*l, BEGIN);
	for (int k = 0; k < 40; ++k) { // (past its end at the 24th)
		REQUIRE_MESSAGE(l->run(lab::STEP_TICKS, why), why);
	}
	CHECK(quanta(*l, "jar", "quartz") == 0);
	journal.mark(*l);
	const std::string text = journal.text(), digest = l->digest();
	l->set_journal(nullptr);
	auto replay = lab::Replay::open(text, why);
	REQUIRE_MESSAGE(replay != nullptr, why);
	CHECK_MESSAGE(replay->verify(), "record " << replay->differs_at() << ": " << replay->difference());
	CHECK(replay->lab()->digest() == digest); // limit 0: D5
}

TEST_CASE("timed tip: tipped while its liquid still pours, the solid has a stream of its own, begun at the tip and grown from nought (Stage 1522)") {
	namespace L = lab::optics_layout;
	std::string why;
	auto ui = lab::Ui::open(bench({ { "water", { { "g", 60 } } }, { "quartz", { { "g", 10 } } } }, json::object()), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const auto height = [&](const char *id) { // a body's, as drawn, px (0: not drawn)
		const lab::OpticsScene &scene = ui->optics();
		const int b = lab::optics_body(scene, id);
		return b < 0 ? 0.0 : static_cast<double>(scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::RECT) * 4 + 3]);
	};
	const double frame = 1.0 / 60.0;
	ok(ui->lab(), { { "do", "hold" }, { "item", "jar" }, { "over", "into" } });
	ok(ui->lab(), { { "do", "pour" }, { "from", "jar" }, { "rate", 1 } });
	int waited = 0;
	for (; waited < 600 && !(height("jar~stream") > 0.0); ++waited) {
		ui->frame(frame);
	}
	REQUIRE(height("jar~stream") > 0.0); // (its liquid falls)
	REQUIRE(height("jar~grains") == 0.0);
	ok(ui->lab(), BEGIN);
	std::vector<double> grains;
	int both = 0;
	for (int k = 0; k < 24; ++k) { // (the shortest tip)
		ui->frame(frame);
		grains.push_back(height("jar~grains"));
		both += grains.back() > 0.0 && height("jar~stream") > 0.0 ? 1 : 0;
	}
	const double most = *std::max_element(grains.begin(), grains.end());
	const auto first = std::find_if(grains.begin(), grains.end(), [](double h) { return h > 0.0; });
	MESSAGE("the solid's stream first drawn in frame " << first - grains.begin() << ", " << (first != grains.end() ? *first : 0.0) << " px of " << most << "; both in " << both << " frames");
	REQUIRE(most > 0.0);
	CHECK(first - grains.begin() <= 2); // limit: with the tip, not when the liquid's tail has landed
	CHECK(*first <= 0.2 * most); // limit: Stage 720's for a frame's change
	CHECK(both > 0); // (two bodies, each with its own name)
}

TEST_CASE("timed tip: with the clock at 60x the pill's figure goes to the 1x a tip runs at, and back once it has ended, never in one frame (Stage 1522)") {
	std::string why;
	auto ui = lab::Ui::open(bench({ { "quartz", { { "g", 10 } } } }, json::object()), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(lab::tap(*ui, "speed:60", why), why);
	const auto shown = [&] { // the pill's speed: the text under the clock's time, at the top right
		const lab::DrawList &d = ui->draw();
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type == lab::DrawCommand::Text && c.y < 56.0f && c.x > 1820.0f) {
				const std::string t(d.text.c_str() + c.first);
				if (!t.empty() && t.back() == 'x') {
					return t.rfind("1/", 0) == 0 ? 1.0 / std::stod(t.substr(2)) : std::stod(t);
				}
			}
		}
		return 0.0;
	};
	const double frame = 1.0 / 60.0;
	for (int k = 0; k < 30; ++k) {
		ui->frame(frame);
	}
	const double chosen = ui->speed();
	REQUIRE(chosen > 50.0);
	CHECK(std::fabs(shown() - chosen) <= 0.5); // limit: the figure's own rounding
	ok(ui->lab(), BEGIN);
	const int64_t began = ui->lab().ticks();
	double was = shown(), least = was, most_step = 0.0;
	int tip_frames = 0;
	std::string figures;
	for (int k = 0; k < 90; ++k) {
		ui->frame(frame);
		const bool tipping = ui->lab().view().tipping;
		tip_frames += tipping ? 1 : 0;
		const double now = shown();
		REQUIRE(now > 0.0);
		least = std::min(least, now);
		most_step = std::max(most_step, std::fabs(std::log(now / was)));
		figures += " " + std::to_string(std::llround(now));
		was = now;
	}
	MESSAGE("the pill, frame by frame:" << figures);
	CHECK(tip_frames >= 22); // (the 0.4 s of the tip were seen, not run through in a frame)
	CHECK(ui->lab().ticks() > began);
	CHECK(least == 1.0);
	CHECK(most_step <= 0.5 * std::log(chosen)); // limit: no frame shows half of the way
	CHECK(std::fabs(was - chosen) <= 0.5); // (back at the player's own)
	CHECK(ui->speed() == chosen); // (which was never changed)
}

TEST_CASE("timed tip: the procedure says what a begun tip left, once it has ended (Stage 1522)") {
	std::string why;
	auto l = open({ { "quartz", { { "g", 10 } } } });
	lab::Journal journal("test", *l);
	journal.opened(*l, "open");
	l->set_journal(&journal);
	ok(*l, BEGIN);
	for (int k = 0; k < 40; ++k) { // (past its end at the 24th)
		REQUIRE_MESSAGE(l->run(lab::STEP_TICKS, why), why);
	}
	const std::vector<lab::ProcedureEntry> said = journal.procedure();
	l->set_journal(nullptr);
	REQUIRE(said.size() == 1);
	REQUIRE(said[0].held.size() == 2);
	for (const lab::ProcedureEntry::Held &h : said[0].held) { // (what each holds, its air with it: 10 g changed places)
		CHECK(std::fabs(h.after_g - h.before_g - (h.item == "jar" ? -10.0 : 10.0)) <= 0.01); // limit: the balance's 0.01 g
		CHECK(std::min(h.before_g, h.after_g) < 1.0); // (its air alone)
	}
}
