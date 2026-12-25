#pragma once

#include "lab/lab.hpp"
#include "lab/quantity.hpp"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

// The notebook (GAME_SPEC §13, Stage 54), pure: what a student reads of a quantity, a straight line through what was
// written down, an axis's transform, and a report's expression over the lab's quantities.
namespace lab {

// What is read of a quantity now: by instruments (`view.instruments`) what an instrument reads of it (a vessel's
// thermometer, its pH meter, its marks, a burette's scale, a balance's display, a sealed vessel's gauge), and none for
// what no instrument reads (a species' mass, a particle count); otherwise the truth. `instrument` says which.
std::optional<double> reading(const LabView &view, const Quantity &q, bool &instrument);

// What the instrument that reads a quantity states of a reading of it (GAME_SPEC §13.9, Stage 145): its name, its
// error `a` (half the band its offset is drawn from, as it states it: from the reading, so a share of the truth is
// widened to hold the truth that reading may be of) and its resolution `r`; its standard uncertainty GUM's type B,
// both rectangular, u = sqrt(a^2 / 3 + r^2 / 12). None for what no instrument reads. A reading lies within a + r / 2
// of what its instrument follows.
struct Stated {
	std::string instrument; // "thermometer", "balance (analytical)", "beaker's marks"...
	double error = 0.0, resolution = 0.0;
	double uncertainty() const;
};
std::optional<Stated> stated(const LabView &view, const Quantity &q, double reading);

// A least-squares straight line, y = slope x + intercept, and its R^2; `ok` with two or more points of which the x
// are not all one.
struct LineFit {
	bool ok = false;
	int n = 0;
	double slope = 0.0, intercept = 0.0, r2 = 0.0;
};
LineFit fit_line(const std::vector<double> &x, const std::vector<double> &y);

// An axis as it is, its natural logarithm, or its reciprocal (a Celsius temperature's in 1/K)
enum class AxisTransform { Plain = 0, Log = 1, Inverse = 2 };
std::optional<double> transformed(double value, AxisTransform t, bool celsius);
const char *transform_name(AxisTransform t, bool celsius); // "", "ln ", "1/"

// The notebook's plot (Stage 55; here since Stage 249, the comparisons' too): each entry of `y` paired with the `x`
// written at its moment, or else the last `x` written before it ("" x: the clock, in seconds), each axis transformed
// (a temperature's reciprocal in 1/K)
std::vector<std::pair<double, double>> plot_pairs(const std::vector<NoteEntry> &notebook, const std::string &x, const std::string &y, AxisTransform tx = AxisTransform::Plain, AxisTransform ty = AxisTransform::Plain);
// whether a label's entries are of a temperature (in Celsius)
bool note_celsius(const std::vector<NoteEntry> &notebook, const std::string &label);

// A report's expression (Stage 54): numbers, + - * /, parentheses, unary minus, (Stage 65) log10, ln and sqrt of a
// parenthesised expression, and quantities named `item.what` or
// `item.what.measure` (a species' g, mol, ml...; a vessel's celsius, ph, liquid_ml...), each its truth now. (Stage 203,
// a report's answer) A function of the notebook's entries of a quantity, oldest first: first(q), last(q), entry(q, k)
// (from 1), least(q), most(q), count(q); a curve's, as the notebook's plot pairs it (each y entry with the x recorded at
// its moment, or else the last before it), in x's order: endpoint(x, y[, lo, hi]) (the middle of the neighbouring points with the steepest
// change of y over x, those with x in [lo, hi] only), x_at_least(x, y), x_at_most(x, y), at(y, x, x0) (y straight
// between its neighbours at x0). (Stage 1207) A species' constant from the lab's own tables, so a truth reads the model the
// lab runs on: cp(id), its heat capacity (J/mol K), and molar_mass(id) (g/mol). False, with the reason, when it does
// not parse, a quantity is not there, or nothing of a quantity is in the notebook ("none_recorded"). `entries_read`: the
// notebook's entries it read, by index.
bool evaluate(std::string_view expression, const LabView &view, double &value, std::string &why, std::vector<size_t> *entries_read = nullptr);

} // namespace lab
