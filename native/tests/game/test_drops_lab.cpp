// Drops in the lab (GAME_SPEC §11 Drops; Stage 174): a tip under its stream's rate delivers by the drop, each a
// finite volume that leaves at once and lands at once; over it, a stream; what is saved carries on.
#include "chem/world.hpp"
#include "lab/drops.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::unique_ptr<lab::Ui> open(const char *bench) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + bench);
	std::ostringstream text;
	text << in.rdbuf();
	std::string why;
	auto ui = lab::Ui::open(text.str(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	return ui;
}

void must(lab::Ui &ui, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(ui.lab().command(command, why), command << ": " << why);
}

lab::ItemView item(const lab::Lab &lab, const std::string &id) {
	for (const lab::ItemView &v : lab.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no item " << id);
	return lab::ItemView{};
}

// what of an item's is in the air: how many drops, and how much in all (mL)
int drops_aloft(const lab::ItemView &v) {
	int n = 0;
	for (const lab::ItemView::Aloft &a : v.aloft) {
		n += a.drop ? 1 : 0;
	}
	return n;
}
double ml_aloft(const lab::ItemView &v) {
	double ml = 0.0;
	for (const lab::ItemView::Aloft &a : v.aloft) {
		ml += a.ml;
	}
	return ml;
}

// a burette of base over a flask of acid, its tap shut
std::unique_ptr<lab::Ui> titration() {
	auto ui = open("data/benches/titration.json");
	must(*ui, R"({"do": "pour", "from": "acid", "to": "flask", "ml": 50})");
	must(*ui, R"({"do": "pour", "from": "base", "to": "burette", "ml": 40})");
	must(*ui, R"({"do": "attach", "item": "burette", "to": "flask"})");
	ui->frame(1.0 / 60.0);
	return ui;
}

} // namespace

TEST_CASE("drops: a burette's tap barely open delivers by the drop: the flask gains a twentieth of a millilitre at a time and nothing between, as fast in all as the tap's law passes (Stage 174)") {
	auto ui = titration();
	must(*ui, R"({"do": "cap", "item": "burette", "to": 0.02})");
	const double flask_at_first = item(ui->lab(), "flask").condensed_ml, burette_at_first = item(ui->lab(), "burette").condensed_ml;
	std::vector<double> gains;
	double was = flask_at_first, law = 0.0, most_hanging = 0.0;
	int quiet = 0, falling_seen = 0;
	for (int f = 0; f < 1200; ++f) {
		ui->frame(1.0 / 60.0);
		const lab::ItemView burette = item(ui->lab(), "burette"), flask = item(ui->lab(), "flask");
		law = std::max(law, burette.drips_ml_s);
		most_hanging = std::max(most_hanging, burette.hangs_ml);
		falling_seen += drops_aloft(burette) > 0 ? 1 : 0;
		CHECK(burette.drains_ml_s == 0.0); // no stream
		if (flask.condensed_ml > was + 1e-9) {
			gains.push_back(flask.condensed_ml - was);
		} else {
			++quiet;
		}
		was = flask.condensed_ml;
	}
	const lab::ItemView burette = item(ui->lab(), "burette");
	REQUIRE(gains.size() >= 5);
	REQUIRE(burette.drop_ml > 0.0);
	MESSAGE(gains.size() << " drops of " << burette.drop_ml << " mL in 20 s, the tap's law " << law << " mL/s; the drop that hangs " << burette.hangs_ml << " mL");
	// each gain a whole drop (the acid and base make water of it: to a percent), a twentieth of a millilitre or so
	for (const double gain : gains) {
		CHECK(gain == doctest::Approx(burette.drop_ml).epsilon(0.02));
	}
	CHECK(burette.drop_ml > 0.03);
	CHECK(burette.drop_ml < 0.08);
	// most frames nothing lands; a drop is seen falling on its way; what hangs is never a drop's whole
	CHECK(quiet > 1000);
	CHECK(falling_seen > 0);
	CHECK(most_hanging < burette.drop_ml);
	CHECK(most_hanging > 0.5 * burette.drop_ml);
	// in all, what the law passed, to a drop: gone from the burette what has landed and what is in the air (a drop
	// that has left is the burette's no more; the one that hangs is, still)
	const double delivered = static_cast<double>(gains.size()) * burette.drop_ml, in_air = ml_aloft(burette);
	CHECK(delivered + burette.hangs_ml + in_air == doctest::Approx(law * 20.0).epsilon(0.02));
	CHECK(burette_at_first - burette.condensed_ml == doctest::Approx(delivered + in_air).epsilon(0.03));
	CHECK_FALSE(ui->lab().failed());
	// shut: the drop that hangs stays; no more lands (but one still falling)
	must(*ui, R"({"do": "cap", "item": "burette", "to": 0})");
	for (int f = 0; f < 30; ++f) {
		ui->frame(1.0 / 60.0);
	}
	const double shut = item(ui->lab(), "flask").condensed_ml, hangs = item(ui->lab(), "burette").hangs_ml;
	for (int f = 0; f < 120; ++f) {
		ui->frame(1.0 / 60.0);
	}
	CHECK(item(ui->lab(), "flask").condensed_ml == doctest::Approx(shut).epsilon(1e-5)); // (but what leaves its surface)
	CHECK(item(ui->lab(), "burette").hangs_ml == hangs);
}

TEST_CASE("drops: opened wide a burette streams: over the rate its tip lets go of its liquid as one, nothing hangs and nothing is counted in drops (Stage 174)") {
	auto ui = titration();
	must(*ui, R"({"do": "cap", "item": "burette", "to": 1})");
	double was = item(ui->lab(), "flask").condensed_ml;
	int gained = 0;
	for (int f = 0; f < 120; ++f) {
		ui->frame(1.0 / 60.0);
		const lab::ItemView burette = item(ui->lab(), "burette"), flask = item(ui->lab(), "flask");
		CHECK(burette.drips_ml_s == 0.0);
		CHECK(burette.hangs_ml == 0.0);
		CHECK(drops_aloft(burette) == 0);
		CHECK(burette.drains_ml_s > 0.44); // over its tip's 0.44 mL/s
		gained += flask.condensed_ml > was ? 1 : 0;
		was = flask.condensed_ml;
	}
	CHECK(gained > 100); // at every frame, once its first has had its fall
	CHECK(gained < 120);
	// between: as the tap is turned down the stream becomes drops at that rate, with no gap in what is delivered
	double least_stream = 1.0e9, most_drip = 0.0;
	for (double to = 1.0; to > 0.01; to *= 0.9) {
		must(*ui, R"({"do": "cap", "item": "burette", "to": )" + std::to_string(to) + "}");
		ui->frame(1.0 / 60.0);
		ui->frame(1.0 / 60.0);
		const lab::ItemView burette = item(ui->lab(), "burette");
		CHECK((burette.drips_ml_s > 0.0) != (burette.drains_ml_s > 0.0)); // one or the other
		if (burette.drains_ml_s > 0.0) {
			least_stream = std::min(least_stream, burette.drains_ml_s);
		}
		most_drip = std::max(most_drip, burette.drips_ml_s);
	}
	CHECK(most_drip > 0.0);
	CHECK(most_drip < least_stream);
	CHECK(least_stream < 1.2 * most_drip / 0.9); // (the tap's steps a tenth apart: no rate between them skipped)
	CHECK_FALSE(ui->lab().failed());
}

TEST_CASE("drops: a lab saved with a drop hanging and a drop falling carries on as the one it was saved from (Stage 174)") {
	auto ui = titration();
	must(*ui, R"({"do": "cap", "item": "burette", "to": 0.03})");
	// on to a frame with a drop in the air and some of the next hanging
	bool found = false;
	for (int f = 0; f < 2000 && !found; ++f) {
		ui->frame(1.0 / 60.0);
		const lab::ItemView burette = item(ui->lab(), "burette");
		found = drops_aloft(burette) > 0 && burette.hangs_ml > 0.0;
	}
	REQUIRE(found);
	const std::string saved = ui->lab().save();
	std::string why;
	std::unique_ptr<lab::Lab> again = lab::Lab::load(saved, why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->digest() == ui->lab().digest());
	const lab::ItemView before = item(ui->lab(), "burette"), after = item(*again, "burette");
	CHECK(after.hangs_ml == before.hangs_ml);
	REQUIRE(after.aloft.size() == before.aloft.size());
	CHECK(after.aloft[0].ml == before.aloft[0].ml);
	CHECK(after.aloft[0].falls_s == before.aloft[0].falls_s);
	CHECK(after.aloft[0].began_s == before.aloft[0].began_s);
	// (ten seconds on, each by its own steps)
	REQUIRE_MESSAGE(ui->lab().run(600 * chem::STEP_TICKS, why), why);
	REQUIRE_MESSAGE(again->run(600 * chem::STEP_TICKS, why), why);
	CHECK(again->digest() == ui->lab().digest());
	CHECK(item(*again, "flask").condensed_ml == item(ui->lab(), "flask").condensed_ml);
}

TEST_CASE("drops: a vessel held barely past where its lip lets go drips: drops of under a tenth of a millilitre from its lip (its liquid's own length their neck), and no stream; turned further, a stream and no drops (Stage 174)") {
	auto ui = open("data/benches/demo.json");
	must(*ui, R"({"do": "hold", "item": "acid", "over": "beaker"})");
	// turned until its lip lets go, a thousandth of its tilt at a time
	double rate = 0.6;
	for (; rate < 1.0; rate += 0.001) {
		must(*ui, R"({"do": "pour", "from": "acid", "rate": )" + std::to_string(rate) + "}");
		ui->frame(1.0 / 60.0);
		const lab::ItemView acid = item(ui->lab(), "acid");
		if (acid.drips_ml_s > 0.0 || acid.pours_ml_s > 0.0) {
			break;
		}
	}
	REQUIRE(rate < 1.0);
	std::vector<double> gains;
	double was = item(ui->lab(), "beaker").condensed_ml;
	for (int f = 0; f < 600; ++f) {
		ui->frame(1.0 / 60.0);
		const lab::ItemView acid = item(ui->lab(), "acid"), beaker = item(ui->lab(), "beaker");
		if (beaker.condensed_ml > was + 1e-9) {
			gains.push_back(beaker.condensed_ml - was);
		}
		was = beaker.condensed_ml;
		if (acid.drips_ml_s > 0.0) {
			CHECK(acid.pours_ml_s == 0.0);
		}
	}
	const lab::ItemView acid = item(ui->lab(), "acid");
	MESSAGE(gains.size() << " drops of " << acid.drop_ml << " mL in 10 s from the lip, dripping at " << acid.drips_ml_s << " mL/s");
	REQUIRE(gains.size() >= 2);
	CHECK(acid.drop_ml > 0.05);
	CHECK(acid.drop_ml < 0.1);
	CHECK(acid.drop_rim_cm == doctest::Approx(acid.capillary_cm).epsilon(1.0e-6)); // (a wet edge with no rim of its own)
	double least_off = 1.0e9, most_off = -1.0e9;
	for (const double gain : gains) {
		// (whole drops: one, or a few that left in a step together)
		const double drops = gain / acid.drop_ml;
		least_off = std::min(least_off, drops - std::round(drops));
		most_off = std::max(most_off, drops - std::round(drops));
		CHECK(std::fabs(drops - std::round(drops)) < 0.06); // (the beaker's volume: less than the drop's by what acid and water lose mixing)
		CHECK(drops > 0.9);
	}
	MESSAGE("a landing's gain off a whole drop's by " << least_off << " to " << most_off << " of a drop");
	// turned well past: a stream
	must(*ui, R"({"do": "pour", "from": "acid", "rate": )" + std::to_string(std::min(rate + 0.08, 1.0)) + "}");
	for (int f = 0; f < 30; ++f) {
		ui->frame(1.0 / 60.0);
	}
	CHECK(item(ui->lab(), "acid").pours_ml_s > 2.0);
	CHECK(item(ui->lab(), "acid").drips_ml_s == 0.0);
	CHECK(item(ui->lab(), "acid").hangs_ml == 0.0);
	CHECK_FALSE(ui->lab().failed());
}

TEST_CASE("drops: a stream's liquid is in the air for its fall: opened, the burette loses it at once and the flask gains nothing until its first has landed; shut, the flask gains on until its last has; none is made or lost on the way, and a lab saved with it in the air carries on with it (Stage 174)") {
	auto ui = titration();
	const double burette_at_first = item(ui->lab(), "burette").condensed_ml, flask_at_first = item(ui->lab(), "flask").condensed_ml;
	must(*ui, R"({"do": "cap", "item": "burette", "to": 1})");
	int before_first = 0;
	bool landed = false;
	double falls_s = 0.0;
	for (int f = 0; f < 30; ++f) {
		ui->frame(1.0 / 60.0);
		const lab::ItemView burette = item(ui->lab(), "burette"), flask = item(ui->lab(), "flask");
		REQUIRE_FALSE(burette.aloft.empty());
		falls_s = burette.aloft.front().falls_s;
		CHECK(burette.condensed_ml < burette_at_first); // it has left the burette
		const bool gained = flask.condensed_ml > flask_at_first + 1.0e-9;
		CHECK_FALSE((landed && !gained));
		landed = landed || gained;
		before_first += landed ? 0 : 1;
		// nothing made or lost: what the burette lost is in the air or in the flask (acid and base make water of it: to
		// a hundredth of a millilitre)
		CHECK(std::fabs((burette_at_first - burette.condensed_ml) - (flask.condensed_ml - flask_at_first) - ml_aloft(burette)) < 0.03);
		// in the order it left, one after another with no time between: one stream
		for (size_t k = 1; k < burette.aloft.size(); ++k) {
			CHECK(burette.aloft[k].began_s == doctest::Approx(burette.aloft[k - 1].ended_s).epsilon(1.0e-9));
		}
		CHECK(burette.aloft.back().open);
	}
	MESSAGE("its fall " << falls_s << " s; the flask gained nothing for " << before_first << " frames");
	REQUIRE(landed);
	CHECK(falls_s > 0.03);
	CHECK(falls_s < 0.4);
	CHECK(before_first >= static_cast<int>(falls_s * 60.0) - 1); // a fall's time, to a frame
	CHECK(before_first <= static_cast<int>(falls_s * 60.0) + 2);
	// shut: nothing more leaves; what is in the air lands, for a fall's time
	must(*ui, R"({"do": "cap", "item": "burette", "to": 0})");
	ui->frame(1.0 / 60.0);
	const double burette_shut = item(ui->lab(), "burette").condensed_ml;
	REQUIRE_FALSE(item(ui->lab(), "burette").aloft.empty());
	CHECK_FALSE(item(ui->lab(), "burette").aloft.back().open);
	const std::string saved = ui->lab().save();
	std::string why;
	std::unique_ptr<lab::Lab> again = lab::Lab::load(saved, why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->digest() == ui->lab().digest());
	REQUIRE(item(*again, "burette").aloft.size() == item(ui->lab(), "burette").aloft.size());
	int landing = 0;
	double was = item(ui->lab(), "flask").condensed_ml;
	for (int f = 0; f < 60; ++f) {
		REQUIRE_MESSAGE(ui->lab().run(chem::STEP_TICKS, why), why);
		REQUIRE_MESSAGE(again->run(chem::STEP_TICKS, why), why);
		const double now = item(ui->lab(), "flask").condensed_ml;
		landing += now > was + 1.0e-9 ? 1 : 0;
		was = now;
	}
	CHECK(landing >= static_cast<int>(falls_s * 60.0) - 1);
	CHECK(landing <= static_cast<int>(falls_s * 60.0) + 3);
	CHECK(item(ui->lab(), "burette").aloft.empty());
	CHECK(std::fabs(item(ui->lab(), "burette").condensed_ml - burette_shut) < 1.0e-4); // (the burette lost nothing more)
	CHECK(std::fabs((burette_at_first - burette_shut) - (item(ui->lab(), "flask").condensed_ml - flask_at_first)) < 0.01);
	CHECK(again->digest() == ui->lab().digest());
	CHECK_FALSE(ui->lab().failed());
}

TEST_CASE("drops: a pour ended with its stream in the air: the vessel is its own again at once, and what was in the air lands all the same; a lab that lets nothing go through the air has no cell for it (Stage 174)") {
	auto ui = open("data/benches/demo.json");
	const size_t cells_at_first = ui->lab().save().size(); // (a save's length: no cell more, no word more)
	must(*ui, R"({"do": "pour", "from": "acid", "to": "beaker", "ml": 20})"); // a script's pour: an amount, within its command
	CHECK(item(ui->lab(), "beaker").condensed_ml > 19.0);
	CHECK(item(ui->lab(), "acid").aloft.empty());
	CHECK(ui->lab().save().find("~aloft") == std::string::npos);
	(void)cells_at_first;
	// held and turned well past its lip: a stream; ended while its liquid is in the air
	must(*ui, R"({"do": "hold", "item": "acid", "over": "beaker"})");
	double rate = 0.6;
	for (; rate < 1.0; rate += 0.002) {
		must(*ui, R"({"do": "pour", "from": "acid", "rate": )" + std::to_string(rate) + "}");
		ui->frame(1.0 / 60.0);
		if (item(ui->lab(), "acid").pours_ml_s > 5.0) {
			break;
		}
	}
	REQUIRE(rate < 1.0);
	const lab::ItemView pouring = item(ui->lab(), "acid");
	REQUIRE(ml_aloft(pouring) > 0.0);
	const double in_all = pouring.condensed_ml + item(ui->lab(), "beaker").condensed_ml + ml_aloft(pouring);
	must(*ui, R"({"do": "pour", "from": "acid", "rate": 0})");
	must(*ui, R"({"do": "unpour", "item": "acid"})");
	CHECK(item(ui->lab(), "acid").pours_into < 0);
	CHECK(ml_aloft(item(ui->lab(), "acid")) > 0.0); // in the air still
	for (int f = 0; f < 40; ++f) {
		ui->frame(1.0 / 60.0);
	}
	CHECK(item(ui->lab(), "acid").aloft.empty());
	CHECK(item(ui->lab(), "acid").condensed_ml + item(ui->lab(), "beaker").condensed_ml == doctest::Approx(in_all).epsilon(1.0e-4));
	CHECK(ui->lab().save().find("~aloft") != std::string::npos);
	CHECK_FALSE(ui->lab().failed());
}

TEST_CASE("drops: what stood out over a lip toward its next drop is drawn back behind it once its liquid no longer passes: within a fifth of a second and a little, none of it landing (Stage 174)") {
	auto ui = open("data/benches/demo.json");
	must(*ui, R"({"do": "hold", "item": "acid", "over": "beaker"})");
	double rate = 0.6;
	for (; rate < 1.0; rate += 0.001) {
		must(*ui, R"({"do": "pour", "from": "acid", "rate": )" + std::to_string(rate) + "}");
		ui->frame(1.0 / 60.0);
		if (item(ui->lab(), "acid").drips_ml_s > 0.0) {
			break;
		}
	}
	REQUIRE(rate < 1.0);
	// on to a frame with a good part of a drop owed and none in the air
	bool found = false;
	for (int f = 0; f < 600 && !found; ++f) {
		ui->frame(1.0 / 60.0);
		const lab::ItemView acid = item(ui->lab(), "acid");
		found = drops_aloft(acid) == 0 && acid.hangs_ml > 0.4 * acid.drop_ml;
	}
	REQUIRE(found);
	const double in_beaker = item(ui->lab(), "beaker").condensed_ml, in_acid = item(ui->lab(), "acid").condensed_ml;
	must(*ui, R"({"do": "pour", "from": "acid", "rate": )" + std::to_string(rate - 0.03) + "}");
	double was = item(ui->lab(), "acid").hangs_ml;
	int frames = 0;
	for (int f = 0; f < 30; ++f) {
		ui->frame(1.0 / 60.0);
		const lab::ItemView acid = item(ui->lab(), "acid");
		CHECK(acid.drips_ml_s == 0.0);
		CHECK(acid.hangs_ml <= was);
		was = acid.hangs_ml;
		frames += acid.hangs_ml > 0.0 ? 1 : 0;
	}
	CHECK(frames >= 3); // not at once
	CHECK(frames <= 13);
	CHECK(item(ui->lab(), "acid").hangs_ml == 0.0);
	CHECK(std::fabs(item(ui->lab(), "beaker").condensed_ml - in_beaker) < 1.0e-4);
	CHECK(std::fabs(item(ui->lab(), "acid").condensed_ml - in_acid) < 1.0e-4);
	CHECK_FALSE(ui->lab().failed());
}

namespace {
// what leaves a tip still: a stream or drops it says it gives, or a length aloft that is leaving
bool leaves_still(const lab::ItemView &v) {
	bool open = v.drains_ml_s > 0.0 || v.drips_ml_s > 0.0;
	for (const lab::ItemView::Aloft &a : v.aloft) {
		open = open || a.open;
	}
	return open;
}
} // namespace

TEST_CASE("drops: a tip run empty has no stream: nothing leaves a drained pipette or burette, nothing hangs aloft of it, and nothing is heard (Stage 1794)") {
	struct Row {
		const char *bench, *tip;
		std::vector<std::string> steps;
		double seconds;
	};
	const Row rows[] = {
		{ "data/puzzles/hold_salt.json", "pipette", { R"({"do": "fill", "item": "pipette", "from": "cup_1"})", R"({"do": "attach", "item": "pipette", "to": "cup_2"})" }, 10.0 },
		{ "data/benches/titration.json", "burette", { R"({"do": "pour", "from": "acid", "to": "flask", "ml": 50})", R"({"do": "pour", "from": "base", "to": "burette", "ml": 5})", R"({"do": "attach", "item": "burette", "to": "flask"})", R"({"do": "cap", "item": "burette", "to": 1})" }, 60.0 },
	};
	for (const Row &r : rows) {
		CAPTURE(r.tip);
		auto ui = open(r.bench);
		for (const std::string &s : r.steps) {
			must(*ui, s);
		}
		bool ran = false;
		float loudest = 0.0f, last = 0.0f; // (of what the game plays, all along and in its last second)
		std::vector<float> out(1600);
		for (int i = 0; i < static_cast<int>(r.seconds * 60.0); ++i) {
			ui->frame(1.0 / 60.0);
			ui->sound(out.data(), 800, 48000);
			for (const float f : out) {
				loudest = std::max(loudest, std::fabs(f));
				last = i >= static_cast<int>((r.seconds - 1.0) * 60.0) ? std::max(last, std::fabs(f)) : 0.0f;
			}
			ran = ran || leaves_still(item(ui->lab(), r.tip));
		}
		const lab::ItemView v = item(ui->lab(), r.tip);
		CHECK(ran); // (it ran, while it had something in it)
		MESSAGE(r.tip << ": " << v.condensed_ml << " mL left, drains " << v.drains_ml_s << " mL/s, drips " << v.drips_ml_s << " mL/s, " << v.aloft.size() << " aloft");
		CHECK_FALSE(leaves_still(v));
		CHECK(v.aloft.empty());
		CHECK(loudest > 0.0f);
		CHECK(last == 0.0f);
	}
}

TEST_CASE("drops: at a person's pace each drop is heard once, as it is seen to land, and nothing is heard between: a pipette over a beaker, a burette, a lip (the user, 2026-12-31; Stage 1796)") {
	struct Row {
		const char *what, *bench, *from;
		std::vector<std::string> steps;
		double seconds;
	};
	const Row rows[] = {
		{ "a pipette", "data/puzzles/hold_salt.json", "pipette", { R"({"do": "fill", "item": "pipette", "from": "cup_1"})", R"({"do": "attach", "item": "pipette", "to": "cup_2"})" }, 12.0 },
		{ "a burette", "data/benches/titration.json", "burette", { R"({"do": "pour", "from": "acid", "to": "flask", "ml": 50})", R"({"do": "pour", "from": "base", "to": "burette", "ml": 40})", R"({"do": "attach", "item": "burette", "to": "flask"})", R"({"do": "cap", "item": "burette", "to": 0.02})" }, 15.0 },
		{ "a lip", "data/benches/demo.json", "acid", { R"({"do": "pour", "from": "acid", "to": "beaker", "ml": 30})", R"({"do": "hold", "item": "acid", "over": "beaker"})" }, 12.0 },
	};
	for (const Row &r : rows) {
		CAPTURE(r.what);
		auto ui = open(r.bench);
		for (const std::string &s : r.steps) {
			must(*ui, s);
		}
		if (std::string(r.from) == "acid") { // (turned until its lip lets go, as Stage 174's case)
			for (double rate = 0.6; rate < 1.0; rate += 0.001) {
				must(*ui, R"({"do": "pour", "from": "acid", "rate": )" + std::to_string(rate) + "}");
				ui->frame(1.0 / 60.0);
				const lab::ItemView v = item(ui->lab(), "acid");
				if (v.drips_ml_s > 0.0 || v.pours_ml_s > 0.0) {
					break;
				}
			}
		}
		// each frame: what is heard in it, and the drops the lab has in the air, each with when it lands on the clock
		std::vector<float> out(1600);
		std::vector<double> loud;
		std::vector<int64_t> lands; // (each drop once)
		std::vector<int> seen; // the frame each is down in
		int streamed = -1; // the last frame with a stream in the air
		const int frames = static_cast<int>(r.seconds * 60.0);
		for (int k = 0; k < frames; ++k) {
			ui->frame(1.0 / 60.0);
			ui->sound(out.data(), 800, 48000);
			double sum = 0.0;
			for (const float f : out) {
				sum += static_cast<double>(f) * f;
			}
			loud.push_back(std::sqrt(sum / static_cast<double>(out.size())));
			const int64_t now = ui->lab().view().ticks;
			for (const lab::ItemView::Aloft &a : item(ui->lab(), r.from).aloft) {
				streamed = a.drop ? streamed : k;
				const int64_t at = now + std::llround((a.falls_s - a.began_s) * 6.0e7);
				if (a.drop && std::none_of(lands.begin(), lands.end(), [&](int64_t l) { return std::llabs(l - at) < 1000; })) {
					lands.push_back(at);
				}
			}
			while (seen.size() < lands.size() && lands[seen.size()] <= now) {
				seen.push_back(k);
			}
		}
		// what is heard anew: louder by half than the frame before, and a tenth of the loudest (the room's echo of a drop is some
		// 2 % of it; one that lands late in a frame grows into the next)
		const double least = 0.1 * *std::max_element(loud.begin(), loud.end());
		std::vector<int> heard;
		for (int k = 1; k < frames; ++k) {
			if (loud[static_cast<size_t>(k)] > 1.5 * loud[static_cast<size_t>(k) - 1] && loud[static_cast<size_t>(k)] > least && (heard.empty() || k - heard.back() > 2)) {
				heard.push_back(k);
			}
		}
		// (after a stream its splash and the room must die first)
		const int from = streamed < 0 ? 1 : streamed + 60;
		std::erase_if(heard, [&](int k) { return k < from; });
		std::erase_if(seen, [&](int k) { return k < from; });
		if (!heard.empty() && !seen.empty() && heard.back() < seen.back() && seen.back() >= frames - 2) {
			seen.pop_back(); // (the last lands as the test ends)
		}
		MESSAGE(std::string(r.what) << ": " << seen.size() << " drops seen to land, " << heard.size() << " heard, from frame " << from);
		int late = 0, early = 0;
		for (size_t i = 0; i < std::min(heard.size(), seen.size()); ++i) {
			late = std::max(late, heard[i] - seen[i]);
			early = std::max(early, seen[i] - heard[i]);
		}
		MESSAGE(std::string(r.what) << ": out of the speakers at most " << late << " frames late, " << early << " early");
		CHECK(seen.size() >= 2);
		CHECK(heard.size() == seen.size());
		for (size_t i = 0; i < std::min(heard.size(), seen.size()); ++i) {
			CAPTURE(i);
			CHECK(std::abs(heard[i] - seen[i]) <= 1);
		}
		CHECK_FALSE(ui->lab().failed());
	}
}
