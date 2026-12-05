// The lab report's document and its writers (Stage 205, GAME_SPEC §13.9, §18 A1; docs/TDD_205_LAB_REPORT.md)
#include "lab/report_doc.hpp"

#include "../support/doc_check.hpp"
#include "../support/nasty_doc.hpp"

#include <doctest/doctest.h>

#include <string>

namespace {

using doc_check::nasty_document;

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
