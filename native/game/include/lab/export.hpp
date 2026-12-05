#pragma once

#include "lab/lab.hpp"
#include "lab/notebook.hpp"
#include "lab/spectrometer.hpp"

#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// Exports (GAME_SPEC §13.9, Stage 145), pure: what the lab and the screen hold as text another program reads. The
// core never writes a file: the host writes what these return.
namespace lab::exports {

// A file of an export: its name in the set ("notebook.csv") and its text
struct File {
	std::string name, text;
	bool operator==(const File &) const = default;
};

// ---- CSV (RFC 4180, UTF-8 with a byte-order mark, a dot for the decimal point)
std::string csv_field(std::string_view text); // quoted where it holds a comma, a quote or a line break
std::string number(double value); // the shortest text that reads back as the same double ("" for NaN)
inline constexpr std::string_view BOM = "\xEF\xBB\xBF";

// ---- the notebook (chem-notebook/1): each entry with its moment, its source (an instrument's reading, the truth, or
// written), and what its instrument states of it (§13.9)
std::string notebook_json(const LabView &view);
// a row an entry: index, step, seconds, label, item, quantity, measure, value, shown, unit, source, instrument, a, r, u
std::string notebook_csv(const LabView &view);
// a row a moment (the entries of one step), a column a label (in the order first written); the time in seconds first
std::string notebook_wide_csv(const LabView &view);

// (Stage 205) a notebook entry as the exports read it: its source ("instrument", "truth", "written"), what its
// instrument states of it (none: none), and its value as the screen shows it
struct EntryRead {
	std::string source;
	std::optional<Stated> stated;
	std::string shown;
};
EntryRead entry_read(const LabView &view, const NoteEntry &e);

// ---- a plot: what the notebook's plot shows, its points already transformed (ln, 1/)
struct Plot {
	std::string x_label, y_label; // as the axes are titled ("time (s)", "ln conc (M)")
	std::vector<std::pair<double, double>> points;
	bool fit = false; // the fitted line drawn
	LineFit line;
};
std::string plot_svg(const Plot &plot);

// ---- the report (chem-report/1): each item as the student has it; its truth only once checked
struct ReportRow {
	std::string label, unit;
	std::vector<std::string> choices; // an item of choices: its choices, and which were picked and which hold
	std::vector<bool> picked, held;
	std::string answer; // a number's, as typed
	std::optional<double> prediction; // made before the run (Stage 55)
	bool checked = false, within = false;
	std::optional<double> truth; // once checked
	double tolerance = 0.0;
	bool relative = false;
	std::string why; // the check's reason, where it could not be checked
};
std::string report_json(const std::vector<ReportRow> &rows);
std::string report_csv(const std::vector<ReportRow> &rows);
std::string report_markdown(const std::string &title, const std::vector<ReportRow> &rows);

// ---- a spectral viewer's spectrum: a nanometre a row, what its probe read (GAME_SPEC §12; Stage 42)
std::string spectrum_csv(const std::string &viewer, const Spectrometer &probe);

} // namespace lab::exports
