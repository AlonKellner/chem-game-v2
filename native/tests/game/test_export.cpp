// Exports (Stage 145, GAME_SPEC §13.9): what each instrument states of a reading, held to the readings the lab makes;
// the notebook, the plot, the report and a spectrum as files another program reads
#include "lab/export.hpp"
#include "lab/lab.hpp"
#include "lab/notebook.hpp"
#include "lab/ui.hpp"

#include "part.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::string text_of(const std::filesystem::path &file) {
	std::ifstream in(file);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

// A reading, what its instrument follows, and the quantity it is of
struct Followed {
	std::string what;
	double reading = 0.0, follows = 0.0;
};

// Every instrument's reading an item shows, with what it follows: its thermometer the temperature it lags to, its
// meters their truths, its marks or scale their volume, a balance its load's conventional mass less its tare
std::vector<Followed> readings_of(const lab::ItemView &v) {
	std::vector<Followed> out;
	if (v.kind == "vessel") {
		if (v.read_c) {
			out.push_back({ "celsius", *v.read_c, v.celsius + v.read_lag_k });
		}
		if (v.read_ph && v.ph) {
			out.push_back({ "ph", *v.read_ph, *v.ph });
		}
		if (v.read_us_cm && v.us_cm) {
			out.push_back({ "us_cm", *v.read_us_cm, *v.us_cm });
		}
		if (v.read_kpa) {
			out.push_back({ "kpa", *v.read_kpa, v.pressure_kpa });
		}
		if (v.read_ml) {
			if (v.scale_ml) {
				out.push_back({ "scale_ml", *v.read_ml, *v.scale_ml });
			} else if (v.syringe) {
				out.push_back({ "plunger_ml", *v.read_ml, v.plunger_ml });
			} else if (v.tolerance_ml > 0.0 && v.graduation_ml > 0.0) {
				out.push_back({ "liquid_ml", *v.read_ml, v.condensed_ml }); // a graduated cylinder reads what it holds
			} else {
				out.push_back({ "liquid_ml", *v.read_ml, v.liquid_ml });
			}
		}
	}
	if (v.kind == "balance" && v.display_g) {
		out.push_back({ "reads_g", *v.display_g, v.gross_g - v.tare_g });
	}
	return out;
}

} // namespace

// ctest: parts 4
TEST_CASE("exports: what an instrument states holds every reading it makes, on every shipped bench (Stage 145)") {
	// GAME_SPEC §13.9: a reading within its instrument's stated error and half its resolution of what it follows, so
	// the uncertainty an export gives is the one the readings keep to (as I1, §18)
	std::vector<std::filesystem::path> benches;
	for (const auto &entry : std::filesystem::directory_iterator(std::filesystem::path(CHEM_REPO_ROOT) / "data" / "benches")) {
		if (entry.path().extension() == ".json") {
			benches.push_back(entry.path());
		}
	}
	std::sort(benches.begin(), benches.end());
	REQUIRE(benches.size() > 50);
	int held = 0;
	double closest = 0.0; // the largest share of its statement a reading came to
	std::vector<std::string> kinds;
	for (size_t b = 0; b < benches.size(); ++b) {
		if (!part().mine(b)) {
			continue;
		}
		std::string why;
		std::unique_ptr<lab::Lab> l = lab::Lab::open(text_of(benches[b]), why);
		INFO(benches[b].filename().string() << ": " << why);
		REQUIRE(l != nullptr);
		for (int moment = 0; moment < 2; ++moment) {
			if (moment == 1) {
				REQUIRE(l->advance(120, why)); // and once its things have warmed, mixed and settled a little
			}
			const lab::LabView view = l->view();
			for (const lab::ItemView &v : view.items) {
				for (const Followed &f : readings_of(v)) {
					const std::optional<lab::Stated> s = lab::stated(view, lab::Quantity{ v.id, f.what, "g" }, f.reading);
					INFO(v.id << "." << f.what << ": " << f.reading << " of " << f.follows);
					REQUIRE(s.has_value());
					CHECK(std::fabs(f.reading - f.follows) <= s->error + 0.5 * s->resolution + 1e-9 * std::max(1.0, std::fabs(f.follows)));
					CHECK(s->resolution > 0.0);
					closest = std::max(closest, std::fabs(f.reading - f.follows) / (s->error + 0.5 * s->resolution));
					if (std::find(kinds.begin(), kinds.end(), s->instrument) == kinds.end()) {
						kinds.push_back(s->instrument);
					}
					++held;
				}
			}
		}
	}
	MESSAGE(held << " readings held, by " << kinds.size() << " instruments; the closest " << closest << " of its statement");
	CHECK(held > 20 / part().count);
	CHECK(closest > 0.5); // and no statement loose: the offsets drawn come near their bounds
}

TEST_CASE("exports: a stated uncertainty is GUM's type B, and a reading past its statement is seen (Stage 145)") {
	// u = sqrt(a^2 / 3 + r^2 / 12): a thermometer's 0.2 and 0.1 C, 0.1190
	const lab::Stated t{ "thermometer", 0.2, 0.1 };
	CHECK(t.uncertainty() == doctest::Approx(std::sqrt(0.04 / 3.0 + 0.01 / 12.0)));
	CHECK(lab::Stated{ "written", 0.0, 0.0 }.uncertainty() == 0.0);
	// the check above fires on a reading drawn past its error (the self-test of what it holds)
	const double reading = 25.0 + t.error + t.resolution;
	CHECK_FALSE(std::fabs(reading - 25.0) <= t.error + 0.5 * t.resolution);
}

namespace {

using lab::TutorialView;
using lab::exports::File;
using pupil::Pupil;

const char *const SMALL_BENCH = R"({"format": "chem-bench/2", "readings": "instruments", "room": {"celsius": 20}, "items": [
	{"id": "beaker", "kind": "vessel", "volume_ml": 250, "glassware": "beaker", "wall": "glass", "wall_g": 100, "contents": {"water": {"g": 100}}, "at": [10, 10]}]})";

void run(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), command << ": " << why);
}

size_t count(const std::string &text, const std::string &what) {
	size_t n = 0;
	for (size_t at = text.find(what); at != std::string::npos; at = text.find(what, at + what.size())) {
		++n;
	}
	return n;
}

const File *named(const std::vector<File> &files, const std::string &name) {
	for (const File &f : files) {
		if (f.name == name) {
			return &f;
		}
	}
	return nullptr;
}
// (Stage 153) a pointer into a set that dies with the statement: refused when it is compiled
const File *named(std::vector<File> &&files, const std::string &name) = delete;

} // namespace

TEST_CASE("exports: CSV fields are quoted as RFC 4180 asks, numbers read back as the same double (Stage 145)") {
	using lab::exports::csv_field;
	using lab::exports::number;
	CHECK(csv_field("plain") == "plain");
	CHECK(csv_field("T, inside") == "\"T, inside\"");
	CHECK(csv_field("say \"hot\"") == "\"say \"\"hot\"\"\"");
	CHECK(csv_field("two\nlines") == "\"two\nlines\"");
	CHECK(number(0.1) == "0.1");
	CHECK(number(25.0) == "25");
	CHECK(number(-1.5e-12) == "-1.5e-12");
	CHECK(number(10.0) == "10"); // as a person writes it, not 1e+01
	CHECK(number(1234500.0) == "1234500");
	CHECK(number(0.00012) == "0.00012");
	CHECK(number(1e20) == "1e+20");
	for (const double v : { 1.0 / 3.0, 2.0 / 7.0, 1e300, 6.02214076e23, -0.0001234567890123 }) {
		CHECK(std::strtod(number(v).c_str(), nullptr) == v);
	}
	CHECK(number(std::nan("")).empty());
}

TEST_CASE("exports: the notebook as JSON, long CSV and wide CSV, each reading with what its instrument states (Stage 145)") {
	std::string why;
	std::unique_ptr<lab::Lab> l = lab::Lab::open(SMALL_BENCH, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	run(*l, R"({"do": "record", "item": "beaker", "what": "celsius", "label": "T, start"})");
	run(*l, R"({"do": "note", "label": "conc", "value": 0.1, "unit": "M"})");
	run(*l, R"({"do": "log", "item": "beaker", "what": "celsius", "label": "T", "every": 1})");
	REQUIRE(l->advance(200, why));
	run(*l, R"({"do": "record", "item": "beaker", "what": "liquid_ml", "label": "V"})");
	const lab::LabView view = l->view();
	REQUIRE(view.notebook.size() > 4);

	const std::string csv = lab::exports::notebook_csv(view);
	CHECK(csv.rfind(std::string(lab::exports::BOM), 0) == 0); // °C and the rest survive a spreadsheet
	CHECK(csv.find("index,step,seconds,label,item,quantity,measure,value,shown,unit,source,instrument,a,r,u,member\r\n") == 3); // (Stage 229: member)
	CHECK(count(csv, "\r\n") == view.notebook.size() + 1); // a header and a row an entry
	CHECK(csv.find("\"T, start\",beaker,celsius,,") != std::string::npos); // a temperature has no measure: a species' quantity has
	// a thermometer: 0.2 C and 0.1 C, u = sqrt(0.2^2 / 3 + 0.1^2 / 12)
	CHECK(csv.find(",instrument,thermometer,0.2,0.1," + lab::exports::number(lab::Stated{ "", 0.2, 0.1 }.uncertainty()) + ",\r\n") != std::string::npos); // (Stage 229: an empty member)
	CHECK(csv.find("conc,,,,0.1,0.1,M,written,,,,,\r\n") != std::string::npos); // a number written: no instrument
	CHECK(csv.find("beaker's marks") != std::string::npos);

	const std::string wide = lab::exports::notebook_wide_csv(view);
	CHECK(wide.find("step,seconds,\"T, start\",conc,T,V\r\n") == 3); // the labels in the order first written
	const size_t moments = count(wide, "\r\n") - 1;
	CHECK(moments >= 3);
	CHECK(moments < view.notebook.size()); // the first two written at one moment share a row

	const std::string json = lab::exports::notebook_json(view);
	CHECK(json.find("\"format\": \"chem-notebook/1\"") != std::string::npos);
	CHECK(json.find("\"kept_most\": 2000") != std::string::npos);
	CHECK(count(json, "\"source\": \"instrument\"") + count(json, "\"source\": \"written\"") == view.notebook.size());
	CHECK(json.find("\"every_s\": 1") != std::string::npos); // its logger

	// by the truth: each reading the model's, exact
	std::string truth_bench = SMALL_BENCH;
	truth_bench.replace(truth_bench.find("\"instruments\""), 13, "\"truth\"");
	std::unique_ptr<lab::Lab> t = lab::Lab::open(truth_bench, why);
	REQUIRE(t != nullptr);
	run(*t, R"({"do": "record", "item": "beaker", "what": "celsius"})");
	CHECK(lab::exports::notebook_csv(t->view()).find(",truth,exact (the model),,,,\r\n") != std::string::npos);
}

TEST_CASE("exports: a plot as SVG, from its points, axes and fitted line (Stage 145)") {
	lab::exports::Plot p;
	p.x_label = "1/T (1/K)";
	p.y_label = "ln k <rate>";
	p.points = { { 0.0030, -5.0 }, { 0.0032, -6.1 }, { 0.0034, -7.3 } };
	p.fit = true;
	p.line = lab::fit_line({ 0.0030, 0.0032, 0.0034 }, { -5.0, -6.1, -7.3 });
	const std::string svg = lab::exports::plot_svg(p);
	CHECK(svg.rfind("<?xml", 0) == 0);
	CHECK(count(svg, "<circle ") == 3);
	CHECK(svg.find("ln k &lt;rate&gt;") != std::string::npos); // escaped
	CHECK(svg.find("R² = 0.99") != std::string::npos);
	CHECK(svg.find("n = 3") != std::string::npos);
	CHECK(count(svg, "<text ") > 6); // the axes' ticks and titles
	p.fit = false;
	CHECK(lab::exports::plot_svg(p).find("R²") == std::string::npos);
}

TEST_CASE("exports: a report's truth is exported only once it is checked (Stage 145)") {
	lab::exports::ReportRow a;
	a.label = "the volume at 0 C";
	a.unit = "mL";
	a.answer = "28";
	a.prediction = 27.5;
	a.truth = 28.04; // (never set by the screen before checking: held here to see it is not written)
	a.tolerance = 0.6;
	lab::exports::ReportRow b;
	b.label = "which hold";
	b.choices = { "gas, a phase", "solid" };
	b.picked = { true, false };
	b.held = { true, false };
	const std::vector<lab::exports::ReportRow> unchecked{ a, b };
	for (const std::string &text : { lab::exports::report_json(unchecked), lab::exports::report_csv(unchecked), lab::exports::report_markdown("Charles", unchecked) }) {
		CHECK(text.find("28.04") == std::string::npos);
		CHECK(text.find("holds") == std::string::npos);
	}
	CHECK(lab::exports::report_json(unchecked).find("\"prediction\": 27.5") != std::string::npos);
	a.checked = b.checked = true;
	a.within = b.within = true;
	const std::vector<lab::exports::ReportRow> checked{ a, b };
	CHECK(lab::exports::report_json(checked).find("\"truth\": 28.04") != std::string::npos);
	CHECK(lab::exports::report_json(checked).find("\"holds\": true") != std::string::npos);
	CHECK(lab::exports::report_csv(checked).find("which hold,,,gas,yes,yes,\"gas, a phase\"") == std::string::npos); // (its picks as their labels)
	CHECK(lab::exports::report_csv(checked).find("which hold,,,\"gas, a phase\",yes,yes,\"gas, a phase\",,,\r\n") != std::string::npos);
	const std::string md = lab::exports::report_markdown("Charles", checked);
	CHECK(md.rfind("# Charles\n", 0) == 0);
	CHECK(md.find("| the volume at 0 C | 27.5 mL | 28 mL | right | 28.04 mL (within 0.6 mL) |") != std::string::npos);
}

TEST_CASE("exports: a spectrum as CSV, a nanometre a row (Stage 145)") {
	const lab::Spectrometer unread;
	const std::string csv = lab::exports::spectrum_csv("viewer", unread);
	CHECK(count(csv, "\r\n") == lab::SPECTRUM_NM + 1);
	CHECK(csv.find("viewer,nm,mean,rays,sd,sem,shown,settled,x_px,y_px,radius_px\r\n") == 3);
	CHECK(csv.find("viewer,380,,0,,,") != std::string::npos); // nothing read yet: no mean
	CHECK(csv.find("viewer,780,") != std::string::npos);
}

TEST_CASE("exports: played as a person, the notebook's export gives the notebook, its plot and the report, and touches nothing (Stage 145)") {
	// Charles's law to its end at a person's pace, then the notebook opened and its plot set; the report checked; the
	// export pressed: every file of the set, the lab as it was, the set taken once
	Pupil p("data/benches/charles.json", "data/tutorials/charles.json");
	pupil::play_as_person(p, 3600);
	REQUIRE(p.tutorial().state == TutorialView::Complete);
	REQUIRE_FALSE(p.ui->lab().view().notebook.empty());
	const auto gesture = [&](const std::string &what) {
		lab::TutorialGesture g;
		g.what = what;
		p.person(g);
	};
	const std::vector<File> unchecked = p.ui->exports(); // (kept: `named` points into it; Stage 153)
	const File *before = named(unchecked, "report.json");
	REQUIRE(before != nullptr);
	CHECK(before->text.find("\"truth\"") == std::string::npos); // not yet checked
	gesture("report:0");
	p.type("28");
	gesture("report:check");
	gesture("notebook");
	gesture("notebook:y");
	if (!p.ui->paused()) {
		gesture("pause"); // the clock stopped, so what the export touches is all that could move the lab
	}
	const std::string digest = p.ui->lab().digest();
	CHECK(p.ui->take_exports().empty()); // nothing asked for yet
	gesture("notebook:export");
	CHECK(p.ui->take_exports().empty()); // (Stage 205) the panel opened: the formats chosen first
	gesture("notebook:save");
	const std::vector<File> files = p.ui->take_exports();
	CHECK(p.ui->lab().digest() == digest);
	for (const char *name : { "notebook.json", "notebook.csv", "notebook-wide.csv", "plot.svg", "report.json", "report.csv", "report.md" }) {
		INFO(name);
		CHECK(named(files, name) != nullptr);
	}
	const File *report = named(files, "report.json");
	REQUIRE(report != nullptr);
	CHECK(report->text.find("\"checked\": true") != std::string::npos);
	CHECK(report->text.find("\"truth\"") != std::string::npos);
	CHECK(p.ui->take_exports().empty()); // taken once
	CHECK(p.ui->message().find("exported") == 0);
}
