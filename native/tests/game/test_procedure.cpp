// The procedure (Stage 205, GAME_SPEC §13.9; docs/TDD_205_LAB_REPORT.md §2.3)
#include "lab/play.hpp"
#include "lab/procedure.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

std::string plain(const lab::doc::Runs &runs) {
	std::string out;
	for (const lab::doc::Run &r : runs) {
		out += r.kind == lab::doc::Run::Value ? lab::doc::quantity_text(r.q) : r.text;
	}
	return out;
}

// a play through a screen that records; the screen as it ends
std::unique_ptr<lab::Ui> played(const std::string &play_file, int most = 6000) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->record("test");
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read(play_file), play, why), why);
	for (int i = 0; i < most && play.next(*ui); ++i) {
		ui->frame(1.0 / 120.0);
	}
	return ui;
}

std::vector<std::string> written(const lab::Ui &ui) {
	std::vector<std::string> out;
	for (const lab::ProcedureLine &l : lab::procedure_lines(ui.procedure())) {
		out.push_back(lab::clock_text(l.from) + (l.to > l.from ? "–" + lab::clock_text(l.to) : l.to < 0 ? "–" : "") + " " + plain(l.runs));
	}
	return out;
}

bool has(const std::vector<std::string> &lines, const std::string &part) {
	for (const std::string &l : lines) {
		if (l.find(part) != std::string::npos) {
			return true;
		}
	}
	return false;
}

} // namespace

TEST_CASE("procedure: the cost play's procedure: the flask set out, the malachite tipped in, the acid poured by hand as one step with what it poured, the stirring from its start (Stage 205)") {
	const std::unique_ptr<lab::Ui> ui = played("data/plays/cost.json");
	const std::vector<std::string> lines = written(*ui);
	std::string all;
	for (const std::string &l : lines) {
		all += l + "\n";
	}
	MESSAGE(all);
	CHECK(has(lines, "took flask from the cabinet onto the bench")); // (taken and set down: one step)
	CHECK(has(lines, "tipped "));
	CHECK(has(lines, " g of malachite from jar into flask"));
	CHECK(has(lines, "poured "));
	CHECK(has(lines, " mL of solution from acid into flask"));
	CHECK(has(lines, "from acid into flask"));
	CHECK(has(lines, "stirred flask"));
	// a hand's pour is one step, not a step a frame
	int pours = 0;
	for (const std::string &l : lines) {
		pours += l.find("poured ") != std::string::npos ? 1 : 0;
	}
	CHECK(pours == 1);
	CHECK(lines.size() < 20);
}

TEST_CASE("procedure: kept with the screen's work, a resumed screen goes on with it; a lab chosen or reset begins it again (Stage 205)") {
	const std::unique_ptr<lab::Ui> ui = played("data/plays/cost.json", 900);
	const std::vector<lab::ProcedureEntry> before = ui->procedure();
	REQUIRE_FALSE(before.empty());
	std::string why;
	const std::unique_ptr<lab::Ui> again = lab::Ui::open(ui->resume_point(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->procedure() == before);
	again->record("test"); // (a journal begun after: the procedure goes on from the resume's)
	CHECK(again->procedure() == before);
	std::vector<lab::ProcedureEntry> read_back;
	REQUIRE(lab::procedure_from_json(lab::procedure_json(before), read_back, why));
	CHECK(read_back == before);
	std::string missed;
	REQUIRE_MESSAGE(lab::tap(*ui, "reset", missed), missed);
	ui->frame(1.0 / 120.0);
	CHECK(ui->procedure().empty());
}

TEST_CASE("procedure: like commands in a row are one entry; a refusal repeated is one; the clock as m:ss and h:mm:ss (Stage 205)") {
	std::vector<lab::ProcedureEntry> p;
	for (int i = 0; i < 50; ++i) {
		lab::ProcedureEntry e;
		e.ticks = 60'000'000LL * i;
		e.command = R"({"do":"pour","from":"acid","rate":0.01})";
		lab::procedure_add(p, e);
	}
	lab::ProcedureEntry tune;
	tune.ticks = 4'000'000'000LL;
	tune.command = R"({"do":"tune","spectrophotometer":"spec","nm":500})";
	lab::procedure_add(p, tune);
	tune.command = R"({"do":"tune","spectrophotometer":"spec","nm":520})";
	tune.ticks += 60'000'000LL;
	lab::procedure_add(p, tune);
	lab::ProcedureEntry no;
	no.ok = false;
	no.reason = "it is not on the bench";
	no.command = R"({"do":"heat","burner":"b","vessel":"v"})";
	lab::procedure_add(p, no);
	lab::procedure_add(p, no);
	REQUIRE(p.size() == 3);
	CHECK(p[0].count == 50);
	CHECK(p[0].until == 49 * 60'000'000LL);
	CHECK(p[1].command.find("520") != std::string::npos); // (a setting: its last value)
	CHECK(p[2].count == 2);
	CHECK(lab::clock_text(0) == "0:00");
	CHECK(lab::clock_text(6'000'000'000LL * 2 + 60'000'000LL * 5) == "3:25");
	CHECK(lab::clock_text(60'000'000LL * 3725) == "1:02:05");
}
