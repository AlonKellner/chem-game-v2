// The notebook (GAME_SPEC §13, Stage 54).
#include "lab/reasons.hpp"
#include "chem/math.hpp"
#include "kinds.hpp"
#include "lab/notebook.hpp"
#include "lab/conditions.hpp"
#include "lab/glassware.hpp"
#include "lab/instruments.hpp"
#include "lab/scan.hpp"
#include "lab/signals.hpp"
#include "lab/spectro.hpp"
#include "lab/tables.hpp"

#include <algorithm>
#include <cctype>
#include <limits>
#include <cmath>

namespace lab {

namespace {

const ItemView *find_item(const LabView &view, const std::string &id) {
	for (const ItemView &v : view.items) {
		if (v.id == id) {
			return &v;
		}
	}
	return nullptr;
}

} // namespace

std::optional<double> reading(const LabView &view, const Quantity &q, bool &instrument) {
	instrument = false;
	if (view.limits.withholds(q.what)) {
		return std::nullopt; // (Stage 214, GAME_SPEC §13.10) a quantity the open file withholds: no instrument reads it
	}
	if (q.what == "absorbance") {
		instrument = true; // (Stage 55) a spectrophotometer's reading, truth or not: there is no other
		return measure(view, q);
	}
	if (!view.instruments) {
		return measure(view, q);
	}
	if (coloured(q)) { // (Stage 288, GAME_SPEC §13.18) as a colorimeter reads it: lightness to a whole, absorbance to its resolution
		const std::optional<double> m = measure(view, q);
		const double r = q.what == "lightness" ? 1.0 : spectro::model().resolution;
		instrument = m.has_value();
		return m ? std::optional<double>(std::round(*m / r) * r) : std::nullopt;
	}
	const ItemView *v = find_item(view, q.item);
	if (v == nullptr) {
		return std::nullopt;
	}
	instrument = true;
	if (q.what == "celsius" && v->kind == "vessel") {
		return v->read_c;
	}
	if (q.what == "ph") {
		return v->read_ph;
	}
	if (q.what == "us_cm") { // (Stage 65)
		return v->read_us_cm;
	}
	if (q.what == "liquid_ml" || q.what == "condensed_ml") {
		return v->scale_ml || v->syringe ? std::nullopt : v->read_ml; // (a burette reads its scale, not its liquid; a syringe its plunger)
	}
	if (q.what == "reading_c") { // (Stage 100) a mercury thermometer, read to a tenth of a division
		return v->thermometer ? std::optional<double>(std::round(10.0 * v->reads_c) / 10.0) : std::nullopt;
	}
	if (q.what == "plunger_ml") {
		return v->read_ml; // (Stage 79) a syringe's scale at its plunger
	}
	if (q.what == "scale_ml") {
		return v->read_ml;
	}
	if (q.what == "reads_g" || q.what == "volts" || q.what == "amps") {
		return measure(view, q); // a balance's display is an instrument's already (Stage 110: a multimeter's)
	}
	if (q.what == "kpa" && v->kind == "vessel") {
		return v->read_kpa;
	}
	if (q.what == "boundary_ml") { // (Stage 560)
		return v->read_boundary_ml;
	}
	if (q.what == "cloud_ml") { // (Stage 522) where its cloud's top stands, as its scale or marks read it
		return v->read_cloud_ml;
	}
	if (q.measure == "rests_ml") { // (Stage 485) where a solid rests, as its vessel's scale or marks read it
		for (const SubstanceView &s : v->contents) {
			if (s.species == q.what && s.read_rests_ml) {
				return s.read_rests_ml;
			}
		}
		return std::nullopt;
	}
	if (q.what == "front_mm" || q.what == "spread_mm") {
		return measure(view, q); // (Stage 546) read of an analytical ultracentrifuge's scan
	}
	if (const KindDef *k = kind_def(v->kind); k != nullptr && k->stated != nullptr) { // (Stage 558) what a device states of its display: a refractometer's index, a density meter's density
		if (const std::optional<double> shown = measure(view, q); shown && k->stated(*v, q.what, *shown)) {
			return shown;
		}
	}
	if (q.what == "tap" || q.what == "valve" || q.what == "collar" || q.what == "met" || q.what == "mark_off_ml" || q.what == "nm" || q.what == "scan_mm" || q.what == "rpm" || q.what == "rcf") {
		instrument = false;
		return measure(view, q); // what is set, or seen at a glance: not an instrument's reading
	}
	return std::nullopt; // what no instrument reads
}

double Stated::uncertainty() const {
	return std::sqrt(error * error / 3.0 + resolution * resolution / 12.0); // (GUM type B, JCGM 100:2008 4.3.7, F.2.2.1)
}

namespace {
std::optional<Stated> stated_made(const LabView &view, const Quantity &q, double reading);
}

// (Stage 405, GAME_SPEC §13.19 "The readings' knobs") what an instrument states, its parts nought where its item's
// knobs make them so: its error where its offsets are (I1a; a glass's where its tolerance is, I1d), its resolution
// where its every digit is (I1b)
std::optional<Stated> stated(const LabView &view, const Quantity &q, double reading) {
	std::optional<Stated> s = stated_made(view, q, reading);
	// (a colorimeter's and a mercury thermometer's are an eye's, not an instrument's: as they are)
	const ItemView *v = s && s->instrument != "colorimeter" && s->instrument != "mercury thermometer" ? find_item(view, q.item) : nullptr;
	if (v != nullptr) {
		const bool glass = s->instrument.find("'s scale") != std::string::npos || s->instrument.find("'s marks") != std::string::npos;
		s->error = (glass ? v->glass_true : v->read_true) ? 0.0 : s->error;
		s->resolution = v->read_exact ? 0.0 : s->resolution;
	}
	return s;
}

namespace {
std::optional<Stated> stated_made(const LabView &view, const Quantity &q, double reading) {
	const double x = std::fabs(reading);
	// an error that is a share of the truth, `share` of it, stated from a reading to `r`: wide enough for any truth
	// that reading may be of
	const auto of_truth = [x](double share, double r, double more = 0.0) { return share * (x + more + 0.5 * r) / (1.0 - share); };
	if (const ItemView *scans = q.what == "absorbance" ? find_item(view, q.item) : nullptr; scans != nullptr && scans->kind == "analytical_ultracentrifuge") { // (Stage 546)
		return Stated{ "analytical ultracentrifuge", 0.0, scan::model().resolution };
	}
	if (q.what == "absorbance") {
		return Stated{ "spectrophotometer", 0.0, spectro::model().resolution };
	}
	if (coloured(q)) { // (Stage 288)
		return Stated{ "colorimeter", 0.0, q.what == "lightness" ? 1.0 : spectro::model().resolution };
	}
	const ItemView *v = find_item(view, q.item);
	if (v == nullptr) {
		return std::nullopt;
	}
	if (q.what == "celsius" && v->kind == "vessel") {
		const instruments::Meter t = instruments::thermometer();
		return Stated{ "thermometer", t.accuracy, t.resolution };
	}
	if (q.what == "ph") {
		const instruments::Meter m = instruments::ph_meter();
		return Stated{ "pH meter", m.accuracy, m.resolution };
	}
	if (q.what == "us_cm") {
		const instruments::ConductivityMeter m = instruments::conductivity_meter();
		double r = 0.0;
		instruments::conductivity_reading(m, reading, 0.0, &r);
		return Stated{ "conductivity meter", of_truth(m.accuracy, r), r };
	}
	if (q.what == "kpa" && v->kind == "vessel") {
		const instruments::Meter m = instruments::gauge();
		return Stated{ "pressure gauge", m.accuracy, m.resolution };
	}
	if (const KindDef *k = kind_def(v->kind); k != nullptr && k->stated != nullptr) { // (Stage 182) its own instrument's (Stage 184: a balance's)
		if (const std::optional<Stated> stated = k->stated(*v, q.what, reading)) {
			return stated;
		}
	}
	if (q.what == "volts") {
		const instruments::Multimeter m = instruments::multimeter();
		const double counts = static_cast<double>(m.counts) * m.resolution_v;
		return Stated{ "multimeter", of_truth(m.accuracy, m.resolution_v, counts) + counts, m.resolution_v };
	}
	if (q.what == "amps") { // (Stage 151) its mA input, on its 400 mA range
		const instruments::Multimeter m = instruments::multimeter();
		const double counts = static_cast<double>(m.counts_a) * m.resolution2_a;
		return Stated{ "multimeter", of_truth(m.accuracy_a, m.resolution2_a, counts) + counts, m.resolution2_a };
	}
	if (q.what == "reading_c") {
		return Stated{ "mercury thermometer", 0.0, 0.1 }; // read to a tenth of a degree by eye
	}
	const glass::Vessel *g = v->glassware.empty() ? nullptr : glass::find(v->glassware, v->nominal_ml);
	if (g == nullptr) {
		return std::nullopt;
	}
	const std::string name = v->glassware;
	// a scale's error in proportion to how far along it the reading is (Stage 52)
	const auto along = [&](double r) { return g->tolerance_ml * std::clamp((x + g->tolerance_ml + 0.5 * r) / g->nominal_ml, 0.0, 1.0); };
	if (q.what == "scale_ml" && g->tolerance_ml > 0.0 && g->zero > 0.0) {
		return Stated{ name + "'s scale", along(g->graduation_ml / 10.0), g->graduation_ml / 10.0 };
	}
	if (q.what == "plunger_ml" || q.what == "scale_ml") {
		return g->syringe ? std::optional<Stated>(Stated{ name + "'s scale", 0.0, 0.5 * g->graduation_ml }) : std::nullopt;
	}
	if (q.what == "liquid_ml" || q.what == "condensed_ml" || q.what == "cloud_ml" || q.what == "boundary_ml" || q.measure == "rests_ml") { // (Stage 485: where a solid rests, on the same scale)
		if (g->tolerance_ml > 0.0 && g->zero <= 0.0 && g->graduation_ml > 0.0) {
			return Stated{ name + "'s scale", along(g->graduation_ml / 10.0), g->graduation_ml / 10.0 };
		}
		if (g->marks_ml > 0.0 && !g->syringe) {
			return Stated{ name + "'s marks", of_truth(g->marks_error, g->marks_ml), g->marks_ml };
		}
	}
	return std::nullopt;
}
} // namespace

LineFit fit_line(const std::vector<double> &x, const std::vector<double> &y) {
	LineFit f;
	const size_t n = std::min(x.size(), y.size());
	f.n = static_cast<int>(n);
	if (n < 2) {
		return f;
	}
	double sx = 0.0, sy = 0.0;
	for (size_t i = 0; i < n; ++i) {
		sx += x[i];
		sy += y[i];
	}
	const double mx = sx / static_cast<double>(n), my = sy / static_cast<double>(n);
	double sxx = 0.0, sxy = 0.0, syy = 0.0;
	for (size_t i = 0; i < n; ++i) {
		sxx += (x[i] - mx) * (x[i] - mx);
		sxy += (x[i] - mx) * (y[i] - my);
		syy += (y[i] - my) * (y[i] - my);
	}
	if (!(sxx > 0.0)) {
		return f;
	}
	f.ok = true;
	f.slope = sxy / sxx;
	f.intercept = my - f.slope * mx;
	f.r2 = syy > 0.0 ? sxy * sxy / (sxx * syy) : 1.0;
	return f;
}

std::optional<double> transformed(double value, AxisTransform t, bool celsius) {
	switch (t) {
	case AxisTransform::Plain:
		return value;
	case AxisTransform::Log:
		return value > 0.0 ? std::optional<double>(chem::portable::log(value)) : std::nullopt;
	case AxisTransform::Inverse: {
		const double v = celsius ? value + 273.15 : value;
		return v != 0.0 ? std::optional<double>(1.0 / v) : std::nullopt;
	}
	}
	return std::nullopt;
}

const char *transform_name(AxisTransform t, bool celsius) {
	return t == AxisTransform::Log ? "ln " : t == AxisTransform::Inverse ? (celsius ? "1/K of " : "1/") : "";
}

bool note_celsius(const std::vector<NoteEntry> &notebook, const std::string &label) {
	for (const NoteEntry &e : notebook) {
		if (e.label == label) {
			return e.quantity.what == "celsius";
		}
	}
	return false;
}

std::vector<std::pair<double, double>> plot_pairs(const std::vector<NoteEntry> &notebook, const std::string &x, const std::string &y, AxisTransform tx, AxisTransform ty) {
	// (Stage 55) a y pairs with the x written at the same moment, or else the last x written before it: a logged pair,
	// or a number written and then a reading recorded (a standard's concentration, then its absorbance). Entries are
	// written in the order of their moments: one pass, a moment at a time.
	std::vector<std::pair<double, double>> out;
	const bool x_celsius = !x.empty() && note_celsius(notebook, x), y_celsius = note_celsius(notebook, y);
	std::optional<double> last; // the last x of the moments before
	for (size_t g = 0; g < notebook.size();) {
		size_t end = g;
		std::optional<double> here; // the x written at this moment
		while (end < notebook.size() && notebook[end].step == notebook[g].step) {
			if (!x.empty() && notebook[end].label == x) {
				here = notebook[end].value;
			}
			++end;
		}
		for (size_t i = g; i < end; ++i) {
			const NoteEntry &e = notebook[i];
			if (e.label != y) {
				continue;
			}
			const std::optional<double> at = x.empty() ? std::optional<double>(seconds_of_ticks(e.ticks)) : here ? here : last;
			if (!at) {
				continue;
			}
			const std::optional<double> px = transformed(*at, tx, x_celsius), py = transformed(e.value, ty, y_celsius);
			if (px && py) {
				out.emplace_back(*px, *py);
			}
		}
		last = here ? here : last;
		g = end;
	}
	return out;
}

namespace {

// a recursive descent over: expression = term {(+|-) term}; term = factor {(*|/) factor}; factor = number | name |
// ( expression ) | - factor | function ( expression ) (Stage 65: log10, ln, sqrt)
struct Parser {
	std::string_view s;
	size_t at = 0;
	const LabView &view;
	std::string why;
	std::vector<size_t> *used = nullptr; // (Stage 203) the notebook's entries it read, by index
	// (Stage 302, GAME_SPEC §13.20) the notebook a function reads: its first quantity's lab's (a pair's ideal lab's, by
	// "ideal."), every quantity of it of that lab; null: none read yet in this call
	const LabView *book = nullptr;
	const std::vector<NoteEntry> &notes() const { return (book != nullptr ? *book : view).notebook; }
	void space() {
		while (at < s.size() && std::isspace(static_cast<unsigned char>(s[at]))) {
			++at;
		}
	}
	bool expression(double &v) {
		if (!term(v)) {
			return false;
		}
		for (;;) {
			space();
			if (at < s.size() && (s[at] == '+' || s[at] == '-')) {
				const char op = s[at++];
				double r = 0.0;
				if (!term(r)) {
					return false;
				}
				v = op == '+' ? v + r : v - r;
			} else {
				return true;
			}
		}
	}
	bool term(double &v) {
		if (!factor(v)) {
			return false;
		}
		for (;;) {
			space();
			if (at < s.size() && (s[at] == '*' || s[at] == '/')) {
				const char op = s[at++];
				double r = 0.0;
				if (!factor(r)) {
					return false;
				}
				if (op == '/' && r == 0.0) {
					why = refuse("division_zero", "a division by zero");
					return false;
				}
				v = op == '*' ? v * r : v / r;
			} else {
				return true;
			}
		}
	}
	// (Stage 203, GAME_SPEC §13.7, A report's answer) what a student works out from the notebook: a function of the
	// entries of a quantity, oldest first
	static bool noted(const std::string &name) {
		static const char *const names[] = { "first", "last", "entry", "least", "most", "count", "endpoint", "at", "x_at_least", "x_at_most",
			"slope", "intercept", "x_above", "x_below", "x_start", "rebound", "held" }; // (Stage 344: the last seven)
		return std::any_of(std::begin(names), std::end(names), [&](const char *n) { return name == n; });
	}
	// a quantity named item.what[.measure], its entries' indices
	bool noted_quantity(std::string &name, std::vector<size_t> &entries) {
		space();
		size_t end = at;
		while (end < s.size() && (std::isalnum(static_cast<unsigned char>(s[end])) || s[end] == '_' || s[end] == '.')) {
			++end;
		}
		name = std::string(s.substr(at, end - at));
		at = end;
		const size_t dot = name.find('.');
		if (dot == std::string::npos || dot == 0 || dot + 1 >= name.size()) {
			why = refuse("not_item_what", "\"{name}\" is not item.what", { { "name", name } });
			return false;
		}
		// (Stage 302) "ideal.water.celsius": a pair's ideal lab's notebook
		const bool of_ideal = name.compare(0, 6, "ideal.") == 0 && find_item(view, "ideal") == nullptr;
		if (of_ideal && view.ideal == nullptr) {
			why = refuse("has_none_now", "\"{name}\" has none now", { { "name", name } });
			return false;
		}
		const LabView &lab_of = of_ideal ? *view.ideal : view;
		if (book != nullptr && book != &lab_of) {
			why = refuse("one_notebook", "\"{name}\": one function reads one lab's notebook", { { "name", name } });
			return false;
		}
		book = &lab_of;
		const std::string named = of_ideal ? name.substr(6) : name;
		const size_t at_dot = named.find('.');
		if (at_dot == std::string::npos || at_dot == 0 || at_dot + 1 >= named.size()) {
			why = refuse("not_item_what", "\"{name}\" is not item.what", { { "name", name } });
			return false;
		}
		Quantity q;
		q.item = named.substr(0, at_dot);
		const std::string rest = named.substr(at_dot + 1);
		const size_t second = rest.find('.');
		q.what = second == std::string::npos ? rest : rest.substr(0, second);
		q.measure = second == std::string::npos ? "g" : rest.substr(second + 1);
		entries.clear();
		for (size_t i = 0; i < lab_of.notebook.size(); ++i) {
			const Quantity &e = lab_of.notebook[i].quantity;
			if (e.item == q.item && e.what == q.what && e.measure == q.measure) {
				entries.push_back(i);
			}
		}
		// (an item on the bench, or a supply to be taken out: the notebook may hold it by the end)
		const bool supplied = std::any_of(lab_of.supplies.begin(), lab_of.supplies.end(), [&](const ItemView &v) { return v.id == q.item; });
		if (std::string invalid; entries.empty() && ((find_item(lab_of, q.item) == nullptr && !supplied) || !valid(table_of(lab_of.table), q, invalid))) {
			why = refuse("not", "\"{name}\" is not there", { { "name", name } });
			return false;
		}
		if (entries.empty()) {
			why = refuse("none_recorded", "nothing of \"{name}\" is in the notebook", { { "name", name } });
			return false;
		}
		return true;
	}
	bool comma() {
		space();
		if (at < s.size() && s[at] == ',') {
			++at;
			return true;
		}
		why = refuse("comma_expected", "a comma is expected");
		return false;
	}
	bool closed() {
		space();
		if (at < s.size() && s[at] == ')') {
			++at;
			return true;
		}
		why = refuse("parenthesis_not_closed", "a parenthesis is not closed");
		return false;
	}
	double noted_value(size_t i) {
		if (used != nullptr) {
			used->push_back(i);
		}
		return notes()[i].value;
	}
	// a curve as the notebook's plot pairs it (Stage 55): each y entry with the x recorded at the same moment (its step),
	// or else the last x recorded before it; in x's order
	struct Point {
		double x = 0.0, y = 0.0;
	};
	// (Stage 344) a curve's axis: a quantity, `time` (each y entry's moment, in seconds), or either as ln(...) or inv(...)
	// (the plot's own: ln, and 1/K of a temperature)
	struct Axis {
		std::string name;
		std::vector<size_t> entries;
		bool time = false;
		AxisTransform t = AxisTransform::Plain;
	};
	bool axis(Axis &a) {
		space();
		for (const auto &[word, t] : { std::pair<std::string_view, AxisTransform>{ "ln", AxisTransform::Log }, { "inv", AxisTransform::Inverse } }) {
			if (s.compare(at, word.size(), word) == 0 && at + word.size() < s.size() && s[at + word.size()] == '(') {
				at += word.size() + 1;
				if (!axis(a) || !closed()) {
					return false;
				}
				if (a.t != AxisTransform::Plain) {
					why = refuse("one_transform", "\"{name}\": an axis takes one of ln and inv", { { "name", a.name } });
					return false;
				}
				a.t = t;
				a.name = std::string(word) + "(" + a.name + ")";
				return true;
			}
		}
		const auto ends = [&](size_t i) { return i >= s.size() || !(std::isalnum(static_cast<unsigned char>(s[i])) || s[i] == '_' || s[i] == '.'); };
		if (s.compare(at, 4, "time") == 0 && ends(at + 4)) {
			at += 4;
			a.name = "time";
			a.time = true;
			return true;
		}
		return noted_quantity(a.name, a.entries);
	}
	std::optional<double> on_axis(const Axis &a, double value, size_t entry) {
		return transformed(value, a.t, !a.time && notes()[entry].quantity.what == "celsius");
	}
	// a curve as the notebook's plot pairs it (Stage 55): each y entry with the x recorded at the same moment (its step),
	// or else the last x recorded before it (Stage 344: or its own moment, x being time); each on its axis; in x's order
	std::vector<Point> curve(const Axis &x, const Axis &y) {
		std::vector<Point> out;
		for (const size_t iy : y.entries) {
			const int64_t step = notes()[iy].step;
			std::optional<size_t> paired;
			for (const size_t ix : x.entries) {
				if (ix > iy && notes()[ix].step != step) {
					break;
				}
				paired = ix;
			}
			if (!x.time && !paired) {
				continue;
			}
			const std::optional<double> px = x.time ? on_axis(x, seconds_of_ticks(notes()[iy].ticks), iy) : on_axis(x, noted_value(*paired), *paired);
			const std::optional<double> py = on_axis(y, noted_value(iy), iy);
			if (px && py) {
				out.push_back(Point{ *px, *py });
			}
		}
		std::stable_sort(out.begin(), out.end(), [](const Point &a, const Point &b) { return a.x < b.x; });
		return out;
	}
	bool notebook_call(const std::string &f, double &v) {
		// (Stage 302) each call its own lab's notebook; a call inside another's argument gives the outer one its own back
		struct Kept {
			const LabView *&at, *was;
			~Kept() { at = was; }
		} kept{ book, book };
		book = nullptr;
		std::string qname, xname;
		std::vector<size_t> q;
		if (f == "endpoint" || f == "at" || f == "x_at_least" || f == "x_at_most" || f == "slope" || f == "intercept" || f == "x_above" || f == "x_below" || f == "x_start") {
			// (x, y...) for a curve's; at(y, x, x0) as a curve read: y of x
			Axis first_axis, second_axis;
			if (!axis(first_axis) || !comma() || !axis(second_axis)) {
				return false;
			}
			const Axis &xa = f == "at" ? second_axis : first_axis, &ya = f == "at" ? first_axis : second_axis;
			if (ya.time) {
				why = refuse("time_is_x", "time is a curve's x, not its y");
				return false;
			}
			xname = xa.name;
			qname = ya.name;
			const std::vector<Point> points = curve(xa, ya);
			if (points.size() < 2) {
				why = refuse("curve_too_short", "\"{name}\" has fewer than two points against \"{x}\"", { { "name", f == "at" ? xname : qname }, { "x", f == "at" ? qname : xname } });
				return false;
			}
			if (f == "at") {
				double x0 = 0.0;
				if (!comma() || !expression(x0) || !closed()) {
					return false;
				}
				for (size_t k = 0; k + 1 < points.size(); ++k) {
					if (points[k].x <= x0 && x0 <= points[k + 1].x) {
						const double span = points[k + 1].x - points[k].x;
						v = span > 0.0 ? points[k].y + (x0 - points[k].x) / span * (points[k + 1].y - points[k].y) : points[k].y;
						return true;
					}
				}
				why = refuse("outside_curve", "{x0} is outside the curve's {lo} to {hi}", { { "x0", std::to_string(x0) }, { "lo", std::to_string(points.front().x) }, { "hi", std::to_string(points.back().x) } });
				return false;
			}
			// (Stage 344) a window [lo, hi] of x, where given: what reads a curve's part (a second run logged after a first)
			const auto window = [&](double &lo, double &hi) {
				lo = -std::numeric_limits<double>::infinity();
				hi = std::numeric_limits<double>::infinity();
				space();
				if (at < s.size() && s[at] == ',') {
					++at;
					if (!expression(lo) || !comma() || !expression(hi)) {
						return false;
					}
				}
				return closed();
			};
			if (f == "x_start") { // (Stage 344) the curve's first x (in the window)
				double lo = 0.0, hi = 0.0;
				if (!window(lo, hi)) {
					return false;
				}
				for (const Point &p : points) {
					if (p.x >= lo && p.x <= hi) {
						v = p.x;
						return true;
					}
				}
				why = refuse("none_between", "\"{name}\" has no point between {lo} and {hi}", { { "name", qname }, { "lo", std::to_string(lo) }, { "hi", std::to_string(hi) } });
				return false;
			}
			if (f == "x_above" || f == "x_below") { // (Stage 344) the first x (in x's order, in the window) where y is above (below) the level
				double level = 0.0, lo = 0.0, hi = 0.0;
				if (!comma() || !expression(level) || !window(lo, hi)) {
					return false;
				}
				for (const Point &p : points) {
					if (p.x >= lo && p.x <= hi && (f == "x_above" ? p.y > level : p.y < level)) {
						v = p.x;
						return true;
					}
				}
				why = f == "x_above" ? refuse("never_above", "\"{name}\" is never above {level}", { { "name", qname }, { "level", std::to_string(level) } })
									 : refuse("never_below", "\"{name}\" is never below {level}", { { "name", qname }, { "level", std::to_string(level) } });
				return false;
			}
			if (f == "x_at_least" || f == "x_at_most") {
				if (!closed()) {
					return false;
				}
				const auto it = std::min_element(points.begin(), points.end(), [&](const Point &a, const Point &b) { return f == "x_at_least" ? a.y < b.y : a.y > b.y; });
				v = it->x;
				return true;
			}
			// endpoint(x, y[, lo, hi]): the middle of the neighbouring points with the steepest change of y over x
			double lo = 0.0, hi = 0.0;
			if (!window(lo, hi)) {
				return false;
			}
			if (f == "slope" || f == "intercept") { // (Stage 344) the least-squares line through its points in [lo, hi]
				std::vector<double> xs, ys;
				for (const Point &p : points) {
					if (p.x >= lo && p.x <= hi) {
						xs.push_back(p.x);
						ys.push_back(p.y);
					}
				}
				const LineFit fit = fit_line(xs, ys);
				if (!fit.ok) {
					why = refuse("no_line", "\"{name}\" has no line against \"{x}\" there", { { "name", qname }, { "x", xname } });
					return false;
				}
				v = f == "slope" ? fit.slope : fit.intercept;
				return true;
			}
			// (Stage 405) neighbours closer than a millionth of the curve's span in x are one point, as equal ones are: a
			// reading to every digit (I1b off) drifts by less (a burette's liquid evaporating, 2e-9 mL), and a step over it
			// would be the steepest; a rounded reading's neighbours differ by a whole resolution, far more
			double x_lo = std::numeric_limits<double>::infinity(), x_hi = -x_lo;
			for (const Point &p : points) {
				if (p.x >= lo && p.x <= hi) {
					x_lo = std::min(x_lo, p.x);
					x_hi = std::max(x_hi, p.x);
				}
			}
			const double apart = x_hi > x_lo ? 1e-6 * (x_hi - x_lo) : 0.0;
			double steepest = -1.0;
			const Point *before = nullptr;
			for (const Point &p : points) {
				if (p.x < lo || p.x > hi) {
					continue;
				}
				if (before != nullptr && p.x > before->x + apart) {
					const double slope = std::fabs((p.y - before->y) / (p.x - before->x));
					if (slope > steepest) {
						steepest = slope;
						v = 0.5 * (p.x + before->x);
					}
				}
				before = &p;
			}
			if (steepest < 0.0) {
				why = refuse("curve_too_short", "\"{name}\" has fewer than two points against \"{x}\"", { { "name", qname }, { "x", xname } });
				return false;
			}
			return true;
		}
		if (!noted_quantity(qname, q)) {
			return false;
		}
		if (f == "held") { // (Stage 344) held(q, d): where it first holds still, after moving: the first entry the next moves less than d from, past one that moved d or more
			double d = 0.0;
			if (!comma() || !expression(d) || !closed()) {
				return false;
			}
			bool moved = false;
			for (size_t k = 0; k + 1 < q.size(); ++k) {
				const double step = notes()[q[k + 1]].value - notes()[q[k]].value;
				const double size = step < 0.0 ? -step : step;
				if (moved && size < d) {
					v = noted_value(q[k]);
					noted_value(q[k + 1]);
					return true;
				}
				moved = moved || size >= d;
			}
			why = refuse("never_held", "\"{name}\" never holds still within {d}", { { "name", qname }, { "d", std::to_string(d) } });
			return false;
		}
		if (f == "entry") {
			double k = 0.0;
			if (!comma() || !expression(k) || !closed()) {
				return false;
			}
			const double n = std::round(k);
			if (n < 1.0 || n > static_cast<double>(q.size())) {
				why = refuse("no_such_entry", "\"{name}\" has {count} entries, not a {k}th", { { "name", qname }, { "count", std::to_string(q.size()) }, { "k", std::to_string(static_cast<long long>(n)) } });
				return false;
			}
			v = noted_value(q[static_cast<size_t>(n) - 1]);
			return true;
		}
		if (!closed()) {
			return false;
		}
		if (f == "count") {
			v = static_cast<double>(q.size());
			return true;
		}
		if (f == "first" || f == "last") {
			v = noted_value(f == "first" ? q.front() : q.back());
			return true;
		}
		if (f == "rebound") { // (Stage 344) the highest entry after the lowest: where a supercooled liquid's temperature jumps back to
			size_t low = 0;
			for (size_t k = 0; k < q.size(); ++k) {
				low = notes()[q[k]].value < notes()[q[low]].value ? k : low;
			}
			if (low + 1 >= q.size()) {
				why = refuse("no_rebound", "\"{name}\" has nothing after its lowest", { { "name", qname } });
				return false;
			}
			size_t high = low + 1;
			for (size_t k = low + 1; k < q.size(); ++k) {
				high = notes()[q[k]].value > notes()[q[high]].value ? k : high;
			}
			noted_value(q[low]);
			v = noted_value(q[high]);
			return true;
		}
		size_t best = q.front();
		for (const size_t i : q) {
			const double a = notes()[i].value, b = notes()[best].value;
			best = (f == "least" ? a < b : a > b) ? i : best;
		}
		v = noted_value(best);
		return true;
	}
	bool factor(double &v) {
		space();
		if (at >= s.size()) {
			why = refuse("expression_ends_too_soon", "the expression ends too soon");
			return false;
		}
		if (s[at] == '-') {
			++at;
			if (!factor(v)) {
				return false;
			}
			v = -v;
			return true;
		}
		if (s[at] == '(') {
			++at;
			if (!expression(v)) {
				return false;
			}
			space();
			if (at >= s.size() || s[at] != ')') {
				why = refuse("parenthesis_not_closed", "a parenthesis is not closed");
				return false;
			}
			++at;
			return true;
		}
		if (std::isdigit(static_cast<unsigned char>(s[at])) || s[at] == '.') {
			size_t end = at;
			while (end < s.size() && (std::isdigit(static_cast<unsigned char>(s[end])) || s[end] == '.' || s[end] == 'e' ||
										(end > at && (s[end] == '-' || s[end] == '+') && (s[end - 1] == 'e')))) {
				++end;
			}
			v = std::strtod(std::string(s.substr(at, end - at)).c_str(), nullptr);
			at = end;
			return true;
		}
		size_t end = at;
		while (end < s.size() && (std::isalnum(static_cast<unsigned char>(s[end])) || s[end] == '_' || s[end] == '.')) {
			++end;
		}
		if (end == at) {
			why = refuse("unexpected", "unexpected '{value}'", { { "value", std::string(1, s[at]) } });
			return false;
		}
		const std::string name(s.substr(at, end - at));
		at = end;
		const size_t dot = name.find('.');
		// (Stage 65) a function of a parenthesised expression: log10, ln, sqrt
		space();
		if (dot == std::string::npos && at < s.size() && s[at] == '(' && noted(name)) {
			++at;
			return notebook_call(name, v);
		}
		// (Stage 1207, GAME_SPEC §13.7, A report's truth reads the model) a species' constant from its lab's own tables,
		// by the species' id: cp(id), its heat capacity (J/mol K); molar_mass(id) (g/mol)
		if (dot == std::string::npos && at < s.size() && s[at] == '(' && (name == "cp" || name == "molar_mass")) {
			++at;
			space();
			size_t id_end = at;
			while (id_end < s.size() && (std::isalnum(static_cast<unsigned char>(s[id_end])) || s[id_end] == '_')) {
				++id_end;
			}
			const std::string id(s.substr(at, id_end - at));
			at = id_end;
			if (!closed()) {
				return false;
			}
			const chem::SpeciesTable &table = table_of(view.table);
			const chem::SpeciesId species = table.find(id);
			if (!table.has(species)) {
				why = refuse("not", "\"{name}\" is not there", { { "name", name + "(" + id + ")" } });
				return false;
			}
			if (name == "cp" && !table.species(species).has_thermo) {
				why = refuse("not_defined", "{name} of {v}: not defined", { { "name", name }, { "v", id } });
				return false;
			}
			v = name == "cp" ? table.species(species).cp : static_cast<double>(table.molar_mass_ug(species)) / 1e6;
			return true;
		}
		if (dot == std::string::npos && at < s.size() && s[at] == '(' && (name == "log10" || name == "ln" || name == "sqrt")) {
			if (!factor(v)) {
				return false;
			}
			if (name == "sqrt" ? !(v >= 0.0) : !(v > 0.0)) {
				why = refuse("not_defined", "{name} of {v}: not defined", { { "name", name }, { "v", std::to_string(v) } });
				return false;
			}
			v = name == "log10" ? chem::portable::log10(v) : name == "ln" ? chem::portable::log(v) : std::sqrt(v);
			return true;
		}
		if (dot == std::string::npos) {
			why = refuse("not_item_what", "\"{name}\" is not item.what", { { "name", name } });
			return false;
		}
		// (Stage 302, GAME_SPEC §13.20) "ideal.flask.celsius": a pair's ideal lab's quantity, as the real lab's is read
		const bool of_ideal = name.compare(0, 6, "ideal.") == 0 && find_item(view, "ideal") == nullptr;
		if (of_ideal && view.ideal == nullptr) {
			why = refuse("has_none_now", "\"{name}\" has none now", { { "name", name } }); // (no ideal lab now: as a quantity not there yet)
			return false;
		}
		const LabView &read = of_ideal ? *view.ideal : view;
		const std::string named = of_ideal ? name.substr(6) : name;
		const size_t at_dot = named.find('.');
		if (at_dot == std::string::npos) {
			why = refuse("not_item_what", "\"{name}\" is not item.what", { { "name", name } });
			return false;
		}
		Quantity q;
		q.item = named.substr(0, at_dot);
		const std::string rest = named.substr(at_dot + 1);
		const size_t second = rest.find('.');
		q.what = second == std::string::npos ? rest : rest.substr(0, second);
		q.measure = second == std::string::npos ? "g" : rest.substr(second + 1);
		const std::optional<double> got = measure(read, q);
		if (!got) {
			// (Stage 65) an item on the bench whose quantity has no value yet (a vessel's pH before it holds a liquid)
			// is not one the bench lacks
			// (Stage 240) and a tubing's, by its name, before its liquid stands in it
			std::string invalid;
			const bool tubing = std::any_of(read.tubings.begin(), read.tubings.end(), [&](const TubingView &t) { return t.id == q.item; }) && (q.what == "rise_mm" || q.what == "column_mm" || q.what == "head_mm");
			why = tubing || (find_item(read, q.item) != nullptr && valid(table_of(read.table), q, invalid)) ? refuse("has_none_now", "\"{name}\" has none now", { { "name", name } }) : refuse("not", "\"{name}\" is not there", { { "name", name } });
			return false;
		}
		v = *got;
		return true;
	}
};

} // namespace

bool evaluate(std::string_view expression, const LabView &view, double &value, std::string &why, std::vector<size_t> *entries_read) {
	Parser p{ expression, 0, view, {}, entries_read };
	if (!p.expression(value)) {
		why = p.why;
		return false;
	}
	p.space();
	if (p.at != expression.size()) {
		why = refuse("expression_has_more_after_end", "the expression has more after its end");
		return false;
	}
	return std::isfinite(value) || (why = "it is not a number", false);
}

} // namespace lab
