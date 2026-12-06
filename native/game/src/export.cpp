// Exports (GAME_SPEC §13.9, Stage 145)
#include "lab/export.hpp"
#include "lab/conditions.hpp"
#include "lab/signals.hpp"
#include "lab/tables.hpp"

#include "chem/species.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>

namespace lab::exports {

namespace {

using ordered = nlohmann::ordered_json;

const char *source_of(const NoteEntry &e) {
	return e.quantity.item.empty() ? "written" : e.instrument ? "instrument" : "truth";
}

// what its instrument states of an entry (an instrument's reading of an item still on the bench), else none
std::optional<Stated> stated_of(const LabView &view, const NoteEntry &e) {
	return e.instrument && !e.quantity.item.empty() ? stated(view, e.quantity, e.value) : std::optional<Stated>{};
}

// a species' quantity has a measure (g, mol, count...); another's ("celsius") none (Stage 148: a species of the view's table)
std::string measure_of(const LabView &view, const Quantity &q) {
	const chem::SpeciesTable &table = table_of(view.table);
	return table.has(table.find(q.what)) ? q.measure : std::string();
}

std::string line(const std::vector<std::string> &fields) {
	std::string out;
	for (size_t i = 0; i < fields.size(); ++i) {
		out += (i == 0 ? "" : ",") + csv_field(fields[i]);
	}
	return out + "\r\n";
}

std::string xml(std::string_view text) {
	std::string out;
	for (const char c : text) {
		out += c == '&' ? "&amp;" : c == '<' ? "&lt;" : c == '>' ? "&gt;" : c == '"' ? "&quot;" : std::string(1, c);
	}
	return out;
}

std::string text_of(const char *format, double value) {
	char buffer[64];
	std::snprintf(buffer, sizeof buffer, format, value);
	return buffer;
}

// a tick every 1, 2 or 5 of a power of ten, about five across
double tick_step(double span) {
	const double raw = span / 5.0;
	const double power = std::pow(10.0, std::floor(std::log10(raw)));
	for (const double m : { 1.0, 2.0, 5.0 }) {
		if (m * power >= raw) {
			return m * power;
		}
	}
	return 10.0 * power;
}

std::string joined(const std::vector<std::string> &choices, const std::vector<bool> &which) {
	std::string out;
	for (size_t i = 0; i < choices.size() && i < which.size(); ++i) {
		if (which[i]) {
			out += (out.empty() ? "" : "; ") + choices[i];
		}
	}
	return out;
}

} // namespace

std::string csv_field(std::string_view text) {
	if (text.find_first_of(",\"\r\n") == std::string_view::npos) {
		return std::string(text);
	}
	std::string out = "\"";
	for (const char c : text) {
		out += c == '"' ? std::string("\"\"") : std::string(1, c);
	}
	return out + "\"";
}

std::string number(double value) {
	if (std::isnan(value)) {
		return "";
	}
	if (std::isinf(value)) {
		return value > 0.0 ? "inf" : "-inf";
	}
	char buffer[40];
	int precision = 1;
	for (; precision <= 17; ++precision) {
		std::snprintf(buffer, sizeof buffer, "%.*g", precision, value);
		if (std::strtod(buffer, nullptr) == value) {
			break;
		}
	}
	// a number a person writes without an exponent (10, not 1e+01) is printed so: as many digits as its whole part
	const double size = std::fabs(value);
	if (std::strchr(buffer, 'e') != nullptr && size >= 1e-4 && size < 1e15) {
		const int whole = static_cast<int>(std::floor(std::log10(size))) + 1;
		std::snprintf(buffer, sizeof buffer, "%.*g", std::max(precision, whole), value);
	}
	return buffer;
}

std::string notebook_json(const LabView &view) {
	ordered j = ordered::object();
	j["format"] = "chem-notebook/1";
	j["kept_most"] = NOTEBOOK_MOST; // the notebook keeps its last this many: as many entries as this, older ones were dropped
	if (!view.limits.student.empty()) { // (Stage 229) whose notebook: a member's merging it marks its entries with them
		j["student"] = view.limits.student;
	}
	if (!view.limits.group.empty()) {
		j["group"] = view.limits.group;
	}
	ordered entries = ordered::array();
	for (size_t i = 0; i < view.notebook.size(); ++i) {
		const NoteEntry &e = view.notebook[i];
		ordered o = ordered::object();
		o["index"] = i;
		o["step"] = e.step;
		o["seconds"] = seconds_of_ticks(e.ticks);
		o["label"] = e.label;
		if (!e.quantity.item.empty()) {
			o["item"] = e.quantity.item;
			o["quantity"] = e.quantity.what;
			if (const std::string m = measure_of(view, e.quantity); !m.empty()) {
				o["measure"] = m;
			}
		}
		o["value"] = e.value;
		o["shown"] = e.quantity.item.empty() ? number(e.value) : shown(e.quantity, e.value);
		o["unit"] = e.unit;
		o["source"] = source_of(e);
		if (!e.member.empty()) {
			o["member"] = e.member; // (Stage 229) merged from their notebook
		}
		if (const std::optional<Stated> s = stated_of(view, e)) {
			o["instrument"] = s->instrument;
			o["a"] = s->error;
			o["r"] = s->resolution;
			o["u"] = s->uncertainty();
		} else if (!e.quantity.item.empty() && !e.instrument) {
			o["instrument"] = "exact (the model)";
		}
		entries.push_back(std::move(o));
	}
	j["entries"] = std::move(entries);
	ordered loggers = ordered::array();
	for (const NoteLogger &l : view.loggers) {
		ordered o{ { "label", l.label }, { "item", l.quantity.item }, { "quantity", l.quantity.what } };
		if (const std::string m = measure_of(view, l.quantity); !m.empty()) {
			o["measure"] = m;
		}
		o["every_s"] = l.every_s;
		loggers.push_back(std::move(o));
	}
	j["loggers"] = std::move(loggers);
	return j.dump(1, '\t') + "\n";
}

EntryRead entry_read(const LabView &view, const NoteEntry &e) {
	return { source_of(e), stated_of(view, e), e.quantity.item.empty() ? number(e.value) : shown(e.quantity, e.value) };
}

std::string notebook_csv(const LabView &view) {
	std::string out(BOM);
	out += line({ "index", "step", "seconds", "label", "item", "quantity", "measure", "value", "shown", "unit", "source", "instrument", "a", "r", "u", "member" });
	for (size_t i = 0; i < view.notebook.size(); ++i) {
		const NoteEntry &e = view.notebook[i];
		const std::optional<Stated> s = stated_of(view, e);
		const bool truth = !e.quantity.item.empty() && !e.instrument;
		out += line({ std::to_string(i), std::to_string(e.step), number(seconds_of_ticks(e.ticks)), e.label, e.quantity.item, e.quantity.item.empty() ? "" : e.quantity.what,
				e.quantity.item.empty() ? "" : measure_of(view, e.quantity), number(e.value), e.quantity.item.empty() ? number(e.value) : shown(e.quantity, e.value), e.unit, source_of(e),
				s ? s->instrument : truth ? "exact (the model)" : "", s ? number(s->error) : "", s ? number(s->resolution) : "", s ? number(s->uncertainty()) : "", e.member });
	}
	return out;
}

std::string notebook_wide_csv(const LabView &view) {
	std::vector<std::string> labels;
	for (const NoteEntry &e : view.notebook) {
		if (std::find(labels.begin(), labels.end(), e.label) == labels.end()) {
			labels.push_back(e.label);
		}
	}
	// (Stage 229) where members' entries were merged in, whose each moment is: a column after the seconds
	const bool merged = std::any_of(view.notebook.begin(), view.notebook.end(), [](const NoteEntry &e) { return !e.member.empty(); });
	const size_t first = merged ? 3 : 2;
	std::string out(BOM);
	std::vector<std::string> head{ "step", "seconds" };
	if (merged) {
		head.push_back("member");
	}
	head.insert(head.end(), labels.begin(), labels.end());
	out += line(head);
	for (size_t g = 0; g < view.notebook.size();) {
		// a moment: the entries of one step (one member's), each label's last there
		std::vector<std::string> row(labels.size() + first);
		row[0] = std::to_string(view.notebook[g].step);
		row[1] = number(seconds_of_ticks(view.notebook[g].ticks));
		if (merged) {
			row[2] = view.notebook[g].member;
		}
		size_t end = g;
		for (; end < view.notebook.size() && view.notebook[end].step == view.notebook[g].step && view.notebook[end].member == view.notebook[g].member; ++end) {
			const size_t column = static_cast<size_t>(std::find(labels.begin(), labels.end(), view.notebook[end].label) - labels.begin());
			row[column + first] = number(view.notebook[end].value);
		}
		out += line(row);
		g = end;
	}
	return out;
}

std::string plot_svg(const Plot &plot) {
	// 640 x 420: the axes' box, ticks about five each way, the points, the fitted line and its equation
	constexpr double W = 640.0, H = 420.0, L = 80.0, R = 20.0, T = 40.0, B = 60.0;
	double x0 = 0.0, x1 = 1.0, y0 = 0.0, y1 = 1.0;
	if (!plot.points.empty()) {
		x0 = x1 = plot.points.front().first;
		y0 = y1 = plot.points.front().second;
		for (const auto &[x, y] : plot.points) {
			x0 = std::min(x0, x);
			x1 = std::max(x1, x);
			y0 = std::min(y0, y);
			y1 = std::max(y1, y);
		}
	}
	const auto pad = [](double &lo, double &hi) {
		const double span = hi - lo;
		const double margin = span > 0.0 ? 0.05 * span : std::max(1.0, std::fabs(lo) * 0.1);
		lo -= margin;
		hi += margin;
	};
	pad(x0, x1);
	pad(y0, y1);
	const auto px = [&](double x) { return L + (x - x0) / (x1 - x0) * (W - L - R); };
	const auto py = [&](double y) { return H - B - (y - y0) / (y1 - y0) * (H - T - B); };
	std::string s = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
	s += "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"420\" viewBox=\"0 0 640 420\" font-family=\"sans-serif\" font-size=\"12\">\n";
	s += "<rect width=\"640\" height=\"420\" fill=\"white\"/>\n";
	s += "<rect x=\"" + number(L) + "\" y=\"" + number(T) + "\" width=\"" + number(W - L - R) + "\" height=\"" + number(H - T - B) + "\" fill=\"none\" stroke=\"black\"/>\n";
	const double xs = tick_step(x1 - x0), ys = tick_step(y1 - y0);
	for (double x = std::ceil(x0 / xs) * xs; x <= x1; x += xs) {
		const std::string at = text_of("%.2f", px(x));
		s += "<line x1=\"" + at + "\" y1=\"" + number(H - B) + "\" x2=\"" + at + "\" y2=\"" + number(H - B + 5.0) + "\" stroke=\"black\"/>";
		s += "<text x=\"" + at + "\" y=\"" + number(H - B + 18.0) + "\" text-anchor=\"middle\">" + xml(text_of("%.4g", std::fabs(x) < 1e-12 * xs ? 0.0 : x)) + "</text>\n";
	}
	for (double y = std::ceil(y0 / ys) * ys; y <= y1; y += ys) {
		const std::string at = text_of("%.2f", py(y));
		s += "<line x1=\"" + number(L - 5.0) + "\" y1=\"" + at + "\" x2=\"" + number(L) + "\" y2=\"" + at + "\" stroke=\"black\"/>";
		s += "<text x=\"" + number(L - 8.0) + "\" y=\"" + at + "\" text-anchor=\"end\" dominant-baseline=\"middle\">" + xml(text_of("%.4g", std::fabs(y) < 1e-12 * ys ? 0.0 : y)) + "</text>\n";
	}
	s += "<text x=\"" + number((L + W - R) / 2.0) + "\" y=\"" + number(H - 15.0) + "\" text-anchor=\"middle\">" + xml(plot.x_label) + "</text>\n";
	s += "<text transform=\"translate(18 " + number((T + H - B) / 2.0) + ") rotate(-90)\" text-anchor=\"middle\">" + xml(plot.y_label) + "</text>\n";
	for (const auto &[x, y] : plot.points) {
		s += "<circle cx=\"" + text_of("%.2f", px(x)) + "\" cy=\"" + text_of("%.2f", py(y)) + "\" r=\"3\" fill=\"#1f5fa8\"/>\n";
	}
	if (plot.fit && plot.line.ok) {
		const double a = x0, b = x1;
		s += "<line x1=\"" + text_of("%.2f", px(a)) + "\" y1=\"" + text_of("%.2f", py(plot.line.slope * a + plot.line.intercept)) + "\" x2=\"" + text_of("%.2f", px(b)) + "\" y2=\"" +
				text_of("%.2f", py(plot.line.slope * b + plot.line.intercept)) + "\" stroke=\"#c0392b\" stroke-width=\"1.5\"/>\n";
		s += "<text x=\"" + number(L) + "\" y=\"" + number(T - 12.0) + "\">" +
				xml("y = " + text_of("%.6g", plot.line.slope) + " x " + (plot.line.intercept < 0.0 ? "- " : "+ ") + text_of("%.6g", std::fabs(plot.line.intercept)) + ", R² = " + text_of("%.5f", plot.line.r2) +
						", n = " + std::to_string(plot.line.n)) +
				"</text>\n";
	}
	return s + "</svg>\n";
}

std::string report_json(const std::vector<ReportRow> &rows) {
	ordered j = ordered::object();
	j["format"] = "chem-report/1";
	ordered items = ordered::array();
	for (const ReportRow &r : rows) {
		ordered o = ordered::object();
		o["label"] = r.label;
		o["unit"] = r.unit;
		if (!r.choices.empty()) {
			ordered choices = ordered::array();
			for (size_t i = 0; i < r.choices.size(); ++i) {
				ordered c{ { "label", r.choices[i] }, { "picked", i < r.picked.size() && r.picked[i] } };
				if (r.checked && i < r.held.size()) {
					c["holds"] = static_cast<bool>(r.held[i]);
				}
				choices.push_back(std::move(c));
			}
			o["choices"] = std::move(choices);
		} else {
			o["answer"] = r.answer;
		}
		o["prediction"] = r.prediction ? ordered(*r.prediction) : ordered(nullptr);
		o["checked"] = r.checked;
		if (r.checked) {
			o["within"] = r.within;
			if (r.choices.empty() && r.why.empty()) {
				o["truth"] = r.truth ? ordered(*r.truth) : ordered(nullptr);
				o["tolerance"] = r.tolerance;
				o["relative"] = r.relative;
			}
			if (!r.why.empty()) {
				o["why"] = r.why;
			}
		}
		items.push_back(std::move(o));
	}
	j["items"] = std::move(items);
	return j.dump(1, '\t') + "\n";
}

std::string report_csv(const std::vector<ReportRow> &rows) {
	std::string out(BOM);
	out += line({ "item", "unit", "prediction", "answer", "checked", "within", "truth", "tolerance", "relative", "why" });
	for (const ReportRow &r : rows) {
		const bool numeric = r.choices.empty();
		const bool truth = r.checked && r.why.empty();
		out += line({ r.label, r.unit, r.prediction ? number(*r.prediction) : "", numeric ? r.answer : joined(r.choices, r.picked), r.checked ? "yes" : "no", r.checked ? (r.within ? "yes" : "no") : "",
				!truth ? "" : numeric ? (r.truth ? number(*r.truth) : "") : joined(r.choices, r.held), truth && numeric ? number(r.tolerance) : "", truth && numeric ? (r.relative ? "yes" : "no") : "",
				r.checked ? r.why : "" });
	}
	return out;
}

std::string report_markdown(const std::string &title, const std::vector<ReportRow> &rows) {
	const auto cell = [](std::string text) {
		std::string out;
		for (const char c : text) {
			out += c == '|' ? std::string("\\|") : c == '\n' ? std::string(" ") : std::string(1, c);
		}
		return out;
	};
	std::string out = "# " + cell(title) + "\n\n| Item | Prediction | Answer | Checked | Truth |\n|---|---|---|---|---|\n";
	for (const ReportRow &r : rows) {
		const bool numeric = r.choices.empty();
		const std::string unit = r.unit.empty() ? "" : " " + r.unit;
		std::string answer = numeric ? (r.answer.empty() ? "" : r.answer + unit) : joined(r.choices, r.picked);
		std::string truth;
		if (r.checked && !r.why.empty()) {
			truth = r.why;
		} else if (r.checked) {
			truth = numeric ? (r.truth ? number(*r.truth) + unit + " (within " + (r.relative ? number(100.0 * r.tolerance) + " %" : number(r.tolerance) + unit) + ")" : "") : joined(r.choices, r.held);
		}
		out += "| " + cell(r.label) + " | " + (r.prediction ? number(*r.prediction) + unit : "") + " | " + cell(answer) + " | " +
				(r.checked ? (r.within ? "right" : "not quite") : "not yet") + " | " + cell(truth) + " |\n";
	}
	return out;
}

std::string spectrum_csv(const std::string &viewer, const Spectrometer &probe) {
	std::string out(BOM);
	out += line({ "viewer", "nm", "mean", "rays", "sd", "sem", "shown", "settled", "x_px", "y_px", "radius_px" });
	const std::array<double, SPECTRUM_NM> curve = probe.curve();
	const std::string settled = probe.settled() ? "yes" : "no";
	for (int k = 0; k < SPECTRUM_NM; ++k) {
		const int n = probe.counts()[static_cast<size_t>(k)];
		const double sd = probe.spread(k);
		out += line({ viewer, std::to_string(SPECTRUM_FIRST_NM + k), n > 0 ? number(probe.mean()[static_cast<size_t>(k)]) : "", std::to_string(n), n > 1 ? number(sd) : "",
				n > 1 ? number(sd / std::sqrt(static_cast<double>(n))) : "", number(curve[static_cast<size_t>(k)]), settled, number(probe.x()), number(probe.y()), number(probe.radius()) });
	}
	return out;
}

} // namespace lab::exports
