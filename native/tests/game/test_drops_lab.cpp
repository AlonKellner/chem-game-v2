// Drops in the lab (GAME_SPEC §11 Drops; Stage 174): a tip under its stream's rate delivers by the drop, each a
// finite volume that leaves at once and lands at once; over it, a stream; what is saved carries on.
#include "chem/world.hpp"
#include "lab/drops.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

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
		falling_seen += burette.falling.empty() ? 0 : 1;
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
	// in all, what the law passed, to a drop: gone from the burette, less the drop that hangs and the one that falls
	const double delivered = static_cast<double>(gains.size()) * burette.drop_ml;
	double in_air = 0.0;
	for (const lab::ItemView::Falling &f : burette.falling) {
		in_air += f.ml;
	}
	CHECK(delivered + burette.hangs_ml + in_air == doctest::Approx(law * 20.0).epsilon(0.02));
	CHECK(burette_at_first - burette.condensed_ml == doctest::Approx(delivered).epsilon(0.03)); // (what hangs and what falls is the burette's still)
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
		CHECK(burette.falling.empty());
		CHECK(burette.drains_ml_s > 0.44); // over its tip's 0.44 mL/s
		gained += flask.condensed_ml > was ? 1 : 0;
		was = flask.condensed_ml;
	}
	CHECK(gained == 120); // at every frame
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
		found = !burette.falling.empty() && burette.hangs_ml > 0.0;
	}
	REQUIRE(found);
	const std::string saved = ui->lab().save();
	std::string why;
	std::unique_ptr<lab::Lab> again = lab::Lab::load(saved, why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->digest() == ui->lab().digest());
	const lab::ItemView before = item(ui->lab(), "burette"), after = item(*again, "burette");
	CHECK(after.hangs_ml == before.hangs_ml);
	REQUIRE(after.falling.size() == before.falling.size());
	CHECK(after.falling[0].ml == before.falling[0].ml);
	CHECK(after.falling[0].falls_s == before.falling[0].falls_s);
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

TEST_CASE("drops: a stream is kept as it left its tip: from when it began there and, the tap shut, until its last has had its fall to the flask; what it passes is the flask's at once; saved with it in the air, a lab carries on with it (Stage 174)") {
	auto ui = titration();
	must(*ui, R"({"do": "cap", "item": "burette", "to": 1})");
	ui->frame(1.0 / 60.0);
	lab::ItemView burette = item(ui->lab(), "burette");
	REQUIRE(burette.streamed.size() == 1);
	CHECK(burette.streamed[0].ended_s < 0.0); // it runs
	CHECK(burette.streamed[0].began_s == doctest::Approx(1.0 / 60.0).epsilon(0.05));
	CHECK(burette.streamed[0].ml_s == doctest::Approx(burette.drains_ml_s).epsilon(1.0e-9));
	double was = item(ui->lab(), "flask").condensed_ml;
	for (int f = 0; f < 29; ++f) {
		ui->frame(1.0 / 60.0);
		const double now = item(ui->lab(), "flask").condensed_ml;
		CHECK(now > was); // (the flask's at once, at every frame)
		was = now;
	}
	burette = item(ui->lab(), "burette");
	REQUIRE(burette.streamed.size() == 1);
	CHECK(burette.streamed[0].began_s == doctest::Approx(0.5).epsilon(0.05));
	// shut: it has ended at the tip, and is in the air still
	must(*ui, R"({"do": "cap", "item": "burette", "to": 0})");
	ui->frame(1.0 / 60.0);
	burette = item(ui->lab(), "burette");
	REQUIRE(burette.streamed.size() == 1);
	CHECK(burette.streamed[0].ended_s == doctest::Approx(1.0 / 60.0).epsilon(0.05));
	CHECK(burette.streamed[0].ml_s > 0.44);
	CHECK(burette.drains_ml_s == 0.0);
	const double shut = item(ui->lab(), "flask").condensed_ml;
	const std::string saved = ui->lab().save();
	std::string why;
	std::unique_ptr<lab::Lab> again = lab::Lab::load(saved, why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->digest() == ui->lab().digest());
	const lab::ItemView after = item(*again, "burette");
	REQUIRE(after.streamed.size() == 1);
	CHECK(after.streamed[0].ml_s == burette.streamed[0].ml_s);
	CHECK(after.streamed[0].began_s == burette.streamed[0].began_s);
	CHECK(after.streamed[0].ended_s == burette.streamed[0].ended_s);
	// its last has its fall: kept some steps, gone within a third of a second, and never back (each lab by its own
	// steps, the same)
	int kept = 0;
	bool gone = false;
	for (int f = 0; f < 30; ++f) {
		REQUIRE_MESSAGE(ui->lab().run(chem::STEP_TICKS, why), why);
		REQUIRE_MESSAGE(again->run(chem::STEP_TICKS, why), why);
		const bool in_air = !item(ui->lab(), "burette").streamed.empty();
		CHECK_FALSE((gone && in_air));
		kept += in_air ? 1 : 0;
		gone = gone || !in_air;
	}
	CHECK(kept >= 2);
	CHECK(kept < 20);
	CHECK(std::fabs(item(ui->lab(), "flask").condensed_ml - shut) < 1.0e-4); // nothing more lands: it had landed as it left
	CHECK(item(*again, "burette").streamed.empty());
	CHECK(again->digest() == ui->lab().digest());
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
		found = acid.falling.empty() && acid.hangs_ml > 0.4 * acid.drop_ml;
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
