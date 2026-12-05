// The lab report's document and its writers (Stage 205, GAME_SPEC §13.9, §18 A1; docs/TDD_205_LAB_REPORT.md)
#include "lab/report_doc.hpp"

#include "../support/doc_check.hpp"

#include <doctest/doctest.h>

#include <string>

namespace {

// every special each format has, in every place a document puts text
const std::string NASTY = "A & B % 50_x | y < z > \"q\" #1 ~ ^ \\ {x} $5 * [l] `c`";

lab::doc::Document nasty_document() {
	using namespace lab::doc;
	Document d;
	d.title = "Title: " + NASTY;
	d.blocks.push_back(Heading{ 1, "Heading " + NASTY });
	d.blocks.push_back(Paragraph{ { text("Text " + NASTY + " "), emph("emph " + NASTY), text(" "), name("flask_1"), text(" at "), value({ 21.4371, 0.0577, "°C", {} }) } });
	d.blocks.push_back(List{ true, { { text("CO₂ ⇌ H₂CO₃, Δ = 5 µm, 10⁻³ " + NASTY) }, { value({ 0.1, std::nan(""), "M", "0.100" }) } } });
	Table t;
	t.caption = "Data " + NASTY;
	t.header = { "label " + NASTY, "value", "unit" };
	t.align = "lrl";
	t.rows.push_back({ { text("cell " + NASTY) }, { value({ 25.03412, 0.0577, "mL", {} }) }, { text("mL") } });
	t.rows.push_back({ { text("a | b") }, { value({ 1234.0, 123.0, "g", {} }) } }); // (a row short of a cell)
	d.blocks.push_back(t);
	Figure f;
	f.caption = "Figure " + NASTY;
	f.file = "plot.svg";
	f.plot.x_label = "time & (s)";
	f.plot.y_label = "ln conc_x (M)";
	f.plot.points = { { 0.0, 1.0 }, { 10.0, 0.5 }, { 20.0, -0.1 }, { 30.0, -0.6 } };
	f.plot.fit = true;
	f.plot.line = { true, 4, -0.0533, 0.99, 0.998 };
	d.blocks.push_back(f);
	return d;
}

} // namespace

TEST_CASE("report doc: a quantity is written by its uncertainty's two significant figures, the value to the same place (Stage 205)") {
	using lab::doc::rounded;
	CHECK(rounded(25.03412, 0.0577) == std::pair<std::string, std::string>{ "25.034", "0.058" });
	CHECK(rounded(21.4371, 0.25) == std::pair<std::string, std::string>{ "21.44", "0.25" });
	CHECK(rounded(1234.0, 123.0) == std::pair<std::string, std::string>{ "1230", "120" });
	CHECK(rounded(0.000123456, 0.0000021) == std::pair<std::string, std::string>{ "0.0001235", "0.0000021" });
	CHECK(rounded(5.0, std::nan("")).second.empty());
	CHECK(lab::doc::quantity_text({ 25.03412, 0.0577, "mL", {} }) == "25.034 ± 0.058 mL");
	CHECK(lab::doc::quantity_text({ 0.1, std::nan(""), "M", "0.100" }) == "0.100 M"); // (as shown, where nothing is stated)
	CHECK(lab::doc::quantity_text({ 3.0, std::nan(""), "", {} }) == "3");
}

TEST_CASE("report doc: A1: each writer's text is its format's, every special of each in every place a document puts text (Stage 205)") {
	const lab::doc::Document d = nasty_document();
	const std::string html = lab::doc::html(d), tex = lab::doc::latex(d), md = lab::doc::markdown(d);
	CHECK_MESSAGE(doc_check::html(html).empty(), doc_check::html(html));
	CHECK_MESSAGE(doc_check::latex(tex).empty(), doc_check::latex(tex));
	CHECK_MESSAGE(doc_check::markdown(md).empty(), doc_check::markdown(md));
	// what each says: the quantity rounded, the figure inline (HTML), drawn from its data (LaTeX), beside (Markdown)
	CHECK(html.find("25.034 ± 0.058 mL") != std::string::npos);
	CHECK(html.find("<svg") != std::string::npos);
	CHECK(html.find("<?xml") == std::string::npos);
	CHECK(tex.find("\\num{25.034 \\pm 0.058}~mL") != std::string::npos);
	CHECK(tex.find("\\addplot[only marks") != std::string::npos);
	CHECK(tex.find("CO\\textsubscript{2} \\ensuremath{\\rightleftharpoons}") != std::string::npos);
	CHECK(tex.find("\\textdegree{}C") != std::string::npos);
	CHECK(md.find("![Figure") != std::string::npos);
	CHECK(md.find("](plot.svg)") != std::string::npos);
	CHECK(md.find("| a \\| b |") != std::string::npos);
}

TEST_CASE("report doc: A1's self-test: an unescaped special in each format is found (Stage 205)") {
	const lab::doc::Document d = nasty_document();
	const auto broken = [](std::string s, const std::string &from, const std::string &to) {
		const size_t at = s.find(from);
		REQUIRE(at != std::string::npos);
		return s.replace(at, from.size(), to);
	};
	CHECK_FALSE(doc_check::html(broken(lab::doc::html(d), "A &amp; B", "A & B")).empty());
	CHECK_FALSE(doc_check::html(broken(lab::doc::html(d), "y &lt; z", "y < z")).empty());
	CHECK_FALSE(doc_check::html(broken(lab::doc::html(d), "</em>", "")).empty());
	CHECK_FALSE(doc_check::latex(broken(lab::doc::latex(d), "50\\_x", "50_x")).empty());
	CHECK_FALSE(doc_check::latex(broken(lab::doc::latex(d), "A \\& B", "A & B")).empty());
	CHECK_FALSE(doc_check::latex(broken(lab::doc::latex(d), "B \\% 50", "B % 50")).empty());
	CHECK_FALSE(doc_check::latex(broken(lab::doc::latex(d), "\\{x\\}", "{x")).empty());
	CHECK_FALSE(doc_check::markdown(broken(lab::doc::markdown(d), "a \\| b", "a | b")).empty());
}
