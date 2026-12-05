// The lab report as a Word document (Stage 206, GAME_SPEC §13.9, §18 A1; docs/TDD_206_WORD.md)
#include "lab/report_doc.hpp"
#include "lab/zip.hpp"

#include "../support/doc_check.hpp"
#include "../support/nasty_doc.hpp"

#include <doctest/doctest.h>

#include <string>

namespace {

using doc_check::nasty_document;
using doc_check::NASTY;

// A1 for a Word document: the package, then what it says: each heading's, cell's and item's text in its body, and each
// chart's cached numbers (and its workbook's) the plot's
std::string word_holds(const std::string &bytes, const lab::doc::Document &d) {
	if (std::string bad = doc_check::package(bytes); !bad.empty()) {
		return bad;
	}
	const std::string body = doc_check::texts(doc_check::part(bytes, "word/document.xml"), "w:t");
	const auto has = [&](const std::string &t) { return body.find(t) != std::string::npos; };
	if (!has(d.title)) {
		return "the title is not in the body";
	}
	int figures = 0;
	for (const lab::doc::Block &b : d.blocks) {
		if (const auto *h = std::get_if<lab::doc::Heading>(&b); h != nullptr && !has(h->text)) {
			return "a heading is not in the body: " + h->text;
		}
		if (const auto *t = std::get_if<lab::doc::Table>(&b)) {
			for (const std::string &c : t->header) {
				if (!has(c)) {
					return "a table's header is not in the body: " + c;
				}
			}
			for (const auto &row : t->rows) {
				for (const lab::doc::Runs &cell : row) {
					for (const lab::doc::Run &r : cell) {
						if (r.kind != lab::doc::Run::Value && !has(r.text)) {
							return "a cell is not in the body: " + r.text;
						}
					}
				}
			}
		}
		if (const auto *f = std::get_if<lab::doc::Figure>(&b)) {
			const std::string n = std::to_string(++figures);
			const std::string chart = doc_check::part(bytes, "word/charts/chart" + n + ".xml");
			const std::string sheet = doc_check::part(doc_check::part(bytes, "word/embeddings/Microsoft_Excel_Worksheet" + n + ".xlsx"), "xl/worksheets/sheet1.xml");
			const std::string cached = doc_check::texts(chart, "c:v"), held = doc_check::texts(sheet, "v");
			for (const auto &[px, py] : f->plot.points) {
				for (const double v : { px, py }) {
					char buffer[40];
					std::snprintf(buffer, sizeof buffer, "%.17g ", v);
					if (cached.find(std::string(" ") + buffer) == std::string::npos && cached.rfind(buffer, 0) != 0) {
						return "chart " + n + " does not cache " + buffer;
					}
					if (held.find(buffer) == std::string::npos) {
						return "chart " + n + "'s workbook does not hold " + buffer;
					}
				}
			}
		}
	}
	return {};
}

// a package with one entry's text changed (that entry, else a new one added)
std::string altered(const std::string &bytes, const std::string &name, const std::string &from, const std::string &to) {
	std::vector<lab::zip::Entry> entries;
	std::string why;
	REQUIRE(lab::zip::read(bytes, entries, why));
	bool found = false;
	for (lab::zip::Entry &e : entries) {
		if (e.name == name) {
			const size_t at = e.data.find(from);
			REQUIRE_MESSAGE(at != std::string::npos, from);
			e.data.replace(at, from.size(), to);
			found = true;
		}
	}
	if (!found) {
		entries.push_back({ name, to });
	}
	return lab::zip::stored(entries);
}

} // namespace

TEST_CASE("report docx: A1: a Word document of every block, every special in every place: its package whole, its body saying what the document says, its chart Word's own from the plot's points, its data a workbook; the same bytes again (Stage 206)") {
	const lab::doc::Document d = nasty_document();
	const std::string bytes = lab::doc::docx(d);
	CHECK_MESSAGE(word_holds(bytes, d).empty(), word_holds(bytes, d));
	CHECK(bytes == lab::doc::docx(d)); // (no time in it: a submission's replays byte for byte)
	const std::string document = doc_check::part(bytes, "word/document.xml");
	const std::string body = doc_check::texts(document, "w:t");
	CHECK(body.find("25.034 ± 0.058 mL") != std::string::npos); // (a quantity kept on one line)
	CHECK(body.find("Text " + NASTY) != std::string::npos);
	CHECK(body.find("CO₂ ⇌ H₂CO₃") != std::string::npos);
	CHECK(document.find("<w:pStyle w:val=\"Heading1\"/>") != std::string::npos);
	CHECK(document.find("<w:rStyle w:val=\"Code\"/>") != std::string::npos); // (a name in its own font)
	CHECK(document.find("<w:numId w:val=\"2\"/>") != std::string::npos); // (the ordered list Word's own)
	CHECK(document.find("<w:tblHeader/>") != std::string::npos); // (the header repeated on each page)
	CHECK(document.find("<w:jc w:val=\"right\"/>") != std::string::npos); // (the value's column to the right)
	CHECK(document.find("<c:chart ") != std::string::npos);
	CHECK(body.find("Figure 1: Figure ") != std::string::npos);
	CHECK(body.find("R² = 0.99800") != std::string::npos); // (the caption's fit)
	const std::string chart = doc_check::part(bytes, "word/charts/chart1.xml");
	CHECK(chart.find("<c:scatterChart>") != std::string::npos);
	CHECK(doc_check::texts(chart, "a:t").find("time & (s)") != std::string::npos); // (its axes titled)
	CHECK(doc_check::texts(chart, "c:v").find("fit") != std::string::npos); // (the fitted line a series)
	CHECK(chart.find("Sheet1!$A$2:$A$5") != std::string::npos);
}

TEST_CASE("report docx: A1's self-test: a part with a bare &, a relationship to a part not there, a part of no content type, a chart's cached point changed: each found (Stage 206)") {
	const lab::doc::Document d = nasty_document();
	const std::string bytes = lab::doc::docx(d);
	std::string bad = word_holds(altered(bytes, "word/document.xml", "Text A &amp; B", "Text A & B"), d);
	CHECK_MESSAGE(bad.find("word/document.xml: a bare &") == 0, bad);
	bad = word_holds(altered(bytes, "word/_rels/document.xml.rels", "Target=\"styles.xml\"", "Target=\"style.xml\""), d);
	CHECK_MESSAGE(bad.find("a relationship to /word/style.xml, which is not in the package") != std::string::npos, bad);
	bad = word_holds(altered(bytes, "word/media/stray.bin", "", "bytes"), d);
	CHECK_MESSAGE(bad == "/word/media/stray.bin: no content type", bad);
	bad = word_holds(altered(bytes, "word/charts/chart1.xml", "<c:v>20</c:v>", "<c:v>21</c:v>"), d);
	CHECK_MESSAGE(bad.find("chart 1 does not cache 20") == 0, bad);
	bad = word_holds(altered(bytes, "word/embeddings/Microsoft_Excel_Worksheet1.xlsx", "PK", "QK"), d);
	CHECK_MESSAGE(bad.find("Microsoft_Excel_Worksheet1.xlsx: not a zip") != std::string::npos, bad);
}

TEST_CASE("report docx: a document with no figure has no chart, and the workbook of a plot without a fit holds its points alone (Stage 206)") {
	lab::doc::Document d;
	d.title = "Plain";
	d.blocks.push_back(lab::doc::Paragraph{ { lab::doc::text("only text") } });
	const std::string bytes = lab::doc::docx(d);
	CHECK_MESSAGE(word_holds(bytes, d).empty(), word_holds(bytes, d));
	CHECK(doc_check::part(bytes, "word/charts/chart1.xml").empty());
	lab::exports::Plot p;
	p.x_label = "t (s)";
	p.y_label = "T (°C)";
	p.points = { { 0.0, 20.0 }, { 1.0, 20.5 } };
	const std::string book = lab::doc::xlsx_of(p);
	CHECK_MESSAGE(doc_check::package(book).empty(), doc_check::package(book));
	const std::string sheet = doc_check::part(book, "xl/worksheets/sheet1.xml");
	CHECK(sheet.find("<c r=\"B3\"><v>20.5</v></c>") != std::string::npos);
	CHECK(sheet.find("\"C1\"") == std::string::npos); // (no fit: no columns for it)
}
