// (Stage 1460) The density jar (docs/roadmap/PUZZLE_WALKTHROUGHS.md iteration 4, "Tools"; puzzle 18): a vessel standing on a
// tared balance; the balance remembers its level by its marks at the tare and reads, beside its grams, how far it rose:
// what went in, its weight and its room together. Not where the bench keeps the vessel's volume.
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <memory>
#include <sstream>
#include <string>

namespace {

const char *JAR = "data/puzzles/heavier_for_size.json";

lab::ItemView item(const lab::Lab &l, const std::string &id) {
	const lab::LabView v = l.view();
	const auto it = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &x) { return x.id == id; });
	REQUIRE(it != v.items.end());
	return *it;
}
void must(lab::Lab &l, const nlohmann::json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
// a lump's metal, tipped into the jar
void drop(lab::Lab &l, const std::string &lump) {
	for (const char *m : { "aluminium", "iron", "lead" }) {
		if (lab::grams(item(l, lump), m) > 0.0) {
			must(l, { { "do", "tip" }, { "from", lump }, { "to", "cylinder" }, { "species", m }, { "all", true } });
		}
	}
	must(l, { { "do", "wait" }, { "seconds", 5 } });
}
std::unique_ptr<lab::Ui> open_ui(const std::string &bench) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(bench, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->frame(1.0 / 60.0);
	ui->whole_view();
	ui->frame(1.0 / 60.0);
	return ui;
}
// the scale chosen as a person does (pointed at, the right button), and the line its readout says it reads
std::string reads(lab::Ui &ui) {
	float x = 0, y = 0;
	REQUIRE(ui.locate("item:scale", x, y));
	for (int k = 0; k < 20; ++k) {
		ui.pointer(x, y, false, 0);
		ui.frame(1.0 / 60.0);
	}
	ui.pointer(x, y, true, lab::Ui::ModRight);
	ui.frame(1.0 / 60.0);
	ui.pointer(x, y, false, lab::Ui::ModRight);
	for (int k = 0; k < 20; ++k) {
		ui.frame(1.0 / 60.0);
	}
	std::istringstream painted(ui.draw().text);
	for (std::string line; std::getline(painted, line);) {
		if (line.rfind("reads ", 0) == 0 || line.find(" reads ") != std::string::npos) {
			return line;
		}
	}
	std::string all;
	for (const lab::a11y::Element &e : ui.elements()) {
		const std::string line = e.name + " | " + e.label + " | " + e.value;
		if (line.find("reads ") != std::string::npos && line.find(" g") != std::string::npos) {
			return line;
		}
		all += line + "\n";
	}
	MESSAGE("no reads line in:\n" << all.substr(0, 4000));
	return "";
}

} // namespace

TEST_CASE("density jar: tared with the jar on it, the balance keeps the jar's level; a lump in reads its grams and its rise (Stage 1460)") {
	std::string why;
	auto l = lab::Lab::open(pupil::read(JAR), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	const lab::ItemView scale = item(*l, "scale");
	REQUIRE(scale.tare_ml.has_value());
	CHECK(scale.display_g.value_or(-1.0) == doctest::Approx(0.0));
	CHECK(item(*l, "cylinder").label == "density jar");
	drop(*l, "lump_3"); // (1 mL of aluminium, 2.7 g: Stage 1540 made 18's lumps whole millilitres, each different, to go into the jar)
	const double rise = *item(*l, "cylinder").read_ml - *item(*l, "scale").tare_ml;
	MESSAGE("aluminium: " << *item(*l, "scale").display_g << " g, risen " << rise << " mL");
	CHECK(*item(*l, "scale").display_g == doctest::Approx(2.7).epsilon(0.002));
	CHECK(rise == doctest::Approx(1.0).epsilon(0.1));
	// kept in a save, and lost when the jar is lifted off
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(item(*again, "scale").tare_ml == item(*l, "scale").tare_ml);
	must(*l, { { "do", "unweigh" }, { "balance", "scale" } });
	CHECK_FALSE(item(*l, "scale").tare_ml.has_value());
}

TEST_CASE("density jar: at a person's pace, the balance chosen on the screen reads its grams and the rise together (Stage 1460)") {
	std::unique_ptr<lab::Ui> ui = open_ui(pupil::read(JAR));
	CHECK(reads(*ui).find("+0 mL") != std::string::npos);
	std::string why;
	REQUIRE(ui->lab().command(nlohmann::json{ { "do", "tip" }, { "from", "lump_2" }, { "to", "cylinder" }, { "species", "lead" }, { "all", true } }.dump(), why));
	for (int k = 0; k < 300; ++k) {
		ui->frame(1.0 / 60.0);
	}
	const std::string line = reads(*ui);
	MESSAGE(line);
	CHECK(line.find("45.") != std::string::npos);
	CHECK(line.find("+4 mL") != std::string::npos);
}

TEST_CASE("density jar: at a person's pace, where the bench keeps the jar's volume, the balance tells no rise (Stage 1460)") {
	nlohmann::json bench = nlohmann::json::parse(pupil::read(JAR));
	bench["limits"]["secret"].push_back({ { "items", { "cylinder" } }, { "hides", { "volume" } } });
	std::unique_ptr<lab::Ui> ui = open_ui(bench.dump());
	std::string why;
	REQUIRE(ui->lab().command(nlohmann::json{ { "do", "tip" }, { "from", "lump_3" }, { "to", "cylinder" }, { "species", "aluminium" }, { "all", true } }.dump(), why));
	for (int k = 0; k < 300; ++k) {
		ui->frame(1.0 / 60.0);
	}
	const std::string line = reads(*ui);
	MESSAGE(line);
	CHECK(line.find("reads 2.7") != std::string::npos);
	CHECK(line.find(" mL") == std::string::npos);
}
