#pragma once

#include "lab/export.hpp"

#include <cmath>
#include <limits>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

// The lab report's document (Stage 205, GAME_SPEC §13.9, docs/TDD_205_LAB_REPORT.md; R-EXP-4): a small document with
// no format of its own, and a writer a format. Pure: text from the document; the host writes the files.
namespace lab::doc {

// A measured quantity: its value, its standard uncertainty (NaN: none stated), its unit; `shown` as the screen shows a
// value without one (empty: written from the value)
struct Quantity {
	double value = 0.0;
	double u = std::numeric_limits<double>::quiet_NaN();
	std::string unit;
	std::string shown;
};

// A run of a paragraph or a cell: text, emphasised text, a quantity, or a name (an item's id, set as code)
struct Run {
	enum Kind { Text, Emph, Value, Name };
	Kind kind = Text;
	std::string text;
	Quantity q;
};
using Runs = std::vector<Run>;
inline Run text(std::string s) { return { Run::Text, std::move(s), {} }; }
inline Run emph(std::string s) { return { Run::Emph, std::move(s), {} }; }
inline Run name(std::string s) { return { Run::Name, std::move(s), {} }; }
inline Run value(Quantity q) { return { Run::Value, {}, std::move(q) }; }

struct Heading {
	int level = 1; // 1 to 3, under the title
	std::string text;
};
struct Paragraph {
	Runs runs;
};
struct List {
	bool ordered = false;
	std::vector<Runs> items;
};
struct Table {
	std::string caption;
	std::vector<std::string> header;
	std::string align; // a column a character: 'l', 'r' or 'c'
	std::vector<std::vector<Runs>> rows;
};
struct Figure {
	exports::Plot plot;
	std::string caption;
	std::string file; // its SVG's name beside a Markdown report ("plot.svg")
};
using Block = std::variant<Heading, Paragraph, List, Table, Figure>;

struct Document {
	std::string title;
	std::vector<Block> blocks;
};

// a quantity as text: by its uncertainty's two significant figures ("25.034 ± 0.058 mL"), or as shown
std::string quantity_text(const Quantity &q);
// its value and uncertainty, rounded alike (GUM: the uncertainty to two significant figures, the value to its place)
std::pair<std::string, std::string> rounded(double value, double u);

// the fitted line as a caption gives it ("y = 2.5 x + 0.1, R² = 0.99987, n = 6"); "" without a fit
std::string fit_equation(const exports::Plot &p);

std::string markdown(const Document &d); // GitHub's: tables with pipes, figures as their SVG files beside it
std::string html(const Document &d); // one file: its style inline, each figure an inline SVG
std::string latex(const Document &d); // article: booktabs, siunitx's \num, pgfplots drawn from the figures' data
// (Stage 206) Word (Office Open XML, transitional): the package's bytes, each figure Word's own chart from its data with
// the data as a workbook beside it; the same bytes from the same document
std::string docx(const Document &d);
// (Stage 206) the lab report's formats, as their files' extensions, and a document written in one (bytes; "" another)
inline constexpr const char *REPORT_FORMATS[] = { "docx", "html", "md", "tex" };
std::string written(const Document &d, std::string_view format);
// a plot's points (and its fit's two ends) as a workbook of one sheet, the bytes of an .xlsx: a chart's data in Word
std::string xlsx_of(const exports::Plot &plot);

} // namespace lab::doc
