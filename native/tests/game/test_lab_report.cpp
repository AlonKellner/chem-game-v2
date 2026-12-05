// The lab report (Stage 205, GAME_SPEC §13.9, §18 A1; docs/TDD_205_LAB_REPORT.md §2.2)
#include "lab/play.hpp"
#include "lab/report_doc.hpp"

#include "../support/doc_check.hpp"
#include "../support/pupil.hpp"

#include <doctest/doctest.h>

#include <string>

namespace {

using pupil::Pupil;
using pupil::read;

void catalogue(lab::Ui &ui) {
	std::string why;
	REQUIRE_MESSAGE(ui.experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read("data/" + path); }), why);
}

// the writers held to their formats (A1), and each written as given
void well_formed(const lab::doc::Document &d) {
	const std::string html = lab::doc::html(d), tex = lab::doc::latex(d), md = lab::doc::markdown(d);
	CHECK_MESSAGE(doc_check::html(html).empty(), doc_check::html(html));
	CHECK_MESSAGE(doc_check::latex(tex).empty(), doc_check::latex(tex));
	CHECK_MESSAGE(doc_check::markdown(md).empty(), doc_check::markdown(md));
	const std::string word = lab::doc::docx(d); // (Stage 206)
	CHECK_MESSAGE(doc_check::package(word).empty(), doc_check::package(word));
}

} // namespace

TEST_CASE("lab report: Beer and Lambert's experiment followed through: its title and aim from the catalogue, the instruments it used, its procedure, the notebook's readings with what each instrument states, the report's items; every writer its format's (Stage 205: A1)") {
	Pupil p("data/benches/beer.json", "data/tutorials/beer.json");
	p.ui->record("test");
	catalogue(*p.ui);
	pupil::follow_through(p, 600);
	// (Stage 206) the notebook's plot: y the first label it holds, against time, as a student would choose it
	std::string missed;
	for (const char *what : { "notebook", "notebook:y" }) {
		REQUIRE_MESSAGE(lab::tap(*p.ui, what, missed), missed);
		p.ui->frame(1.0 / 120.0);
	}
	const lab::doc::Document d = p.ui->lab_report();
	well_formed(d);
	const std::string md = lab::doc::markdown(d);
	CHECK(md.find("](plot.svg)") != std::string::npos);
	MESSAGE(md);
	CHECK(d.title == "Beer and Lambert's line");
	CHECK(md.find("## Aim") != std::string::npos);
	CHECK(md.find("## Equipment and materials") != std::string::npos);
	CHECK(md.find("## Procedure") != std::string::npos);
	CHECK(md.find("blanked `spec`") != std::string::npos);
	CHECK(md.find("## Data") != std::string::npos);
	CHECK(md.find("spectrophotometer") != std::string::npos);
	CHECK(md.find("## Results") != std::string::npos);
	CHECK(md.find("(the aim, in your words)") == std::string::npos);
	// (Stage 206) its plot Word's own chart, the notebook's readings its points
	const std::string word = lab::doc::docx(d);
	CHECK(doc_check::part(word, "word/charts/chart1.xml").find("<c:scatterChart>") != std::string::npos);
	CHECK(!doc_check::part(word, "word/embeddings/Microsoft_Excel_Worksheet1.xlsx").empty());
}

TEST_CASE("lab report: the cost play's, with no catalogue and nothing in the notebook: the blanks a student fills in; the pour by hand as one step (Stage 205: A1)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->record("test");
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cost.json"), play, why), why);
	for (int i = 0; i < 6000 && play.next(*ui); ++i) {
		ui->frame(1.0 / 120.0);
	}
	const lab::doc::Document d = ui->lab_report();
	well_formed(d);
	const std::string html = lab::doc::html(d);
	CHECK(d.title == "A lab report");
	CHECK(html.find("(the aim, in your words)") != std::string::npos);
	CHECK(html.find("the notebook holds no entries") != std::string::npos);
	CHECK(html.find("mL of solution from <code>acid</code> into <code>flask</code>") != std::string::npos);
	CHECK(html.find("conical flask, 250 mL") != std::string::npos);
	CHECK(html.find("malachite 5.000 g") != std::string::npos);
}
