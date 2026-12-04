// The notebook (GAME_SPEC §13, Stage 54).
#include "lab/reasons.hpp"
#include "lab/notebook.hpp"
#include "lab/conditions.hpp"
#include "lab/glassware.hpp"
#include "lab/instruments.hpp"
#include "lab/spectro.hpp"
#include "lab/tables.hpp"

#include <algorithm>
#include <cctype>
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
	if (q.what == "absorbance") {
		instrument = true; // (Stage 55) a spectrophotometer's reading, truth or not: there is no other
		return measure(view, q);
	}
	if (!view.instruments) {
		return measure(view, q);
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
	if (q.what == "tap" || q.what == "valve" || q.what == "met" || q.what == "mark_off_ml" || q.what == "nm") {
		instrument = false;
		return measure(view, q); // what is set, or seen at a glance: not an instrument's reading
	}
	return std::nullopt; // what no instrument reads
}

double Stated::uncertainty() const {
	return std::sqrt(error * error / 3.0 + resolution * resolution / 12.0); // (GUM type B, JCGM 100:2008 4.3.7, F.2.2.1)
}

std::optional<Stated> stated(const LabView &view, const Quantity &q, double reading) {
	const double x = std::fabs(reading);
	// an error that is a share of the truth, `share` of it, stated from a reading to `r`: wide enough for any truth
	// that reading may be of
	const auto of_truth = [x](double share, double r, double more = 0.0) { return share * (x + more + 0.5 * r) / (1.0 - share); };
	if (q.what == "absorbance") {
		return Stated{ "spectrophotometer", 0.0, spectro::model().resolution };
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
	if ((q.what == "volts" || q.what == "amps") && v->kind == "supply") {
		// (Stage 151) a supply's read-back: within a share of it and an offset, to its step
		const instruments::Supply p = instruments::supply();
		const bool volts = q.what == "volts";
		const double step = volts ? p.step_v : p.step_a, offset = volts ? p.offset_v : p.offset_a;
		return Stated{ "supply", of_truth(volts ? p.accuracy_v : p.accuracy_a, step, offset) + offset, step };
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
	if (q.what == "reads_g") {
		// a balance: its linearity in proportion to the load less the tare, at most its linearity (OIML D 28)
		const double r = v->readability_g;
		const double a = v->capacity_g > 0.0 ? v->linearity_g * std::clamp((x + 0.5 * r + v->linearity_g) / v->capacity_g, 0.0, 1.0) : 0.0;
		return Stated{ v->model.empty() ? std::string("balance") : "balance (" + v->model + ")", a, r };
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
	if (q.what == "liquid_ml" || q.what == "condensed_ml") {
		if (g->tolerance_ml > 0.0 && g->zero <= 0.0 && g->graduation_ml > 0.0) {
			return Stated{ name + "'s scale", along(g->graduation_ml / 10.0), g->graduation_ml / 10.0 };
		}
		if (g->marks_ml > 0.0 && !g->syringe) {
			return Stated{ name + "'s marks", of_truth(g->marks_error, g->marks_ml), g->marks_ml };
		}
	}
	return std::nullopt;
}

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
		return value > 0.0 ? std::optional<double>(std::log(value)) : std::nullopt;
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

namespace {

// a recursive descent over: expression = term {(+|-) term}; term = factor {(*|/) factor}; factor = number | name |
// ( expression ) | - factor | function ( expression ) (Stage 65: log10, ln, sqrt)
struct Parser {
	std::string_view s;
	size_t at = 0;
	const LabView &view;
	std::string why;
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
		if (dot == std::string::npos && at < s.size() && s[at] == '(' && (name == "log10" || name == "ln" || name == "sqrt")) {
			if (!factor(v)) {
				return false;
			}
			if (name == "sqrt" ? !(v >= 0.0) : !(v > 0.0)) {
				why = refuse("not_defined", "{name} of {v}: not defined", { { "name", name }, { "v", std::to_string(v) } });
				return false;
			}
			v = name == "log10" ? std::log10(v) : name == "ln" ? std::log(v) : std::sqrt(v);
			return true;
		}
		if (dot == std::string::npos) {
			why = refuse("not_item_what", "\"{name}\" is not item.what", { { "name", name } });
			return false;
		}
		Quantity q;
		q.item = name.substr(0, dot);
		const std::string rest = name.substr(dot + 1);
		const size_t second = rest.find('.');
		q.what = second == std::string::npos ? rest : rest.substr(0, second);
		q.measure = second == std::string::npos ? "g" : rest.substr(second + 1);
		const std::optional<double> got = measure(view, q);
		if (!got) {
			// (Stage 65) an item on the bench whose quantity has no value yet (a vessel's pH before it holds a liquid)
			// is not one the bench lacks
			std::string invalid;
			why = find_item(view, q.item) != nullptr && valid(table_of(view.table), q, invalid) ? refuse("has_none_now", "\"{name}\" has none now", { { "name", name } }) : refuse("not", "\"{name}\" is not there", { { "name", name } });
			return false;
		}
		v = *got;
		return true;
	}
};

} // namespace

bool evaluate(std::string_view expression, const LabView &view, double &value, std::string &why) {
	Parser p{ expression, 0, view, {} };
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
