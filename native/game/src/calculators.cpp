// The calculators a puzzle gives and a player makes (GAME_SPEC §13.34, Stage 1432): lab/calculators.hpp.
#include "lab/calculators.hpp"
#include "lab/calculator.hpp"
#include "lab/calculators_data.hpp"

#include "chem/math.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace lab::calcs {

namespace {

// ---- text: UTF-8 symbols the formulas and units take

constexpr std::string_view TIMES = "\xC3\x97", DIVIDE = "\xC3\xB7", MINUS = "\xE2\x88\x92", DOT = "\xC2\xB7";
constexpr std::string_view SQUARED = "\xC2\xB2", CUBED = "\xC2\xB3", SUP_MINUS = "\xE2\x81\xBB", SUP_ONE = "\xC2\xB9";

bool at(std::string_view s, size_t i, std::string_view what) {
	return s.substr(i, what.size()) == what;
}

// the length of an operator or a superscript at i (0: none): never part of a word
size_t symbol_len(std::string_view s, size_t i) {
	for (std::string_view sym : { TIMES, DIVIDE, MINUS, DOT, SQUARED, CUBED, SUP_MINUS, SUP_ONE }) {
		if (at(s, i, sym)) {
			return sym.size();
		}
	}
	return 0;
}

bool ascii_alnum(char c) {
	return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
}

bool ascii_letter(char c) {
	return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

bool ascii_digit(char c) {
	return c >= '0' && c <= '9';
}

bool space(char c) {
	return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

// each byte: whether it is part of a word (ASCII letters and digits, '_', and any other UTF-8 character but the symbols)
std::vector<bool> word_bytes(std::string_view s) {
	std::vector<bool> out(s.size(), false);
	for (size_t i = 0; i < s.size();) {
		const unsigned char c = static_cast<unsigned char>(s[i]);
		if (c < 0x80) {
			out[i] = ascii_alnum(s[i]) || s[i] == '_';
			++i;
			continue;
		}
		const size_t sym = symbol_len(s, i);
		size_t n = sym > 0 ? sym : (c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : c >= 0xC0 ? 2 : 1);
		n = std::min(n, s.size() - i);
		for (size_t k = 0; k < n; ++k) {
			out[i + k] = sym == 0;
		}
		i += n;
	}
	return out;
}

// the 1-based character (code point) at byte i
size_t column(std::string_view s, size_t i) {
	size_t col = 1;
	for (size_t k = 0; k < i && k < s.size(); ++k) {
		col += (static_cast<unsigned char>(s[k]) & 0xC0) != 0x80 ? 1 : 0;
	}
	return col;
}

std::string trim(std::string_view s) {
	size_t a = 0, b = s.size();
	while (a < b && space(s[a])) {
		++a;
	}
	while (b > a && space(s[b - 1])) {
		--b;
	}
	return std::string(s.substr(a, b - a));
}

std::string number_text(double v) {
	char buf[64];
	std::snprintf(buf, sizeof buf, "%.6g", v);
	return buf;
}

// ---- units

Dim dim_of(int kg, int m, int s, int mol, int k, int a) {
	Dim d;
	d.e = { static_cast<int8_t>(kg), static_cast<int8_t>(m), static_cast<int8_t>(s), static_cast<int8_t>(mol), static_cast<int8_t>(k), static_cast<int8_t>(a) };
	return d;
}

Dim plus(const Dim &a, const Dim &b, int sign = 1) {
	Dim d;
	for (size_t k = 0; k < d.e.size(); ++k) {
		d.e[k] = static_cast<int8_t>(a.e[k] + sign * b.e[k]);
	}
	return d;
}

Dim times(const Dim &a, int n) {
	Dim d;
	for (size_t k = 0; k < d.e.size(); ++k) {
		d.e[k] = static_cast<int8_t>(a.e[k] * n);
	}
	return d;
}

double power_of(double x, int n) {
	double out = 1.0;
	for (int k = 0; k < (n < 0 ? -n : n); ++k) {
		out *= x;
	}
	return n < 0 ? 1.0 / out : out;
}

const Dim THETA = dim_of(0, 0, 0, 0, 1, 0);

struct Known {
	std::string_view name;
	Dim dim;
	double scale;
};

// The lab's units: each an exact definition (the calorie the thermochemical one, the atmosphere the standard one)
const std::vector<Known> &known_units() {
	static const std::vector<Known> units = [] {
		const Dim mass = dim_of(1, 0, 0, 0, 0, 0), length = dim_of(0, 1, 0, 0, 0, 0), volume = dim_of(0, 3, 0, 0, 0, 0);
		const Dim time = dim_of(0, 0, 1, 0, 0, 0), amount = dim_of(0, 0, 0, 1, 0, 0), molar = dim_of(0, -3, 0, 1, 0, 0);
		const Dim energy = dim_of(1, 2, -2, 0, 0, 0), pressure = dim_of(1, -1, -2, 0, 0, 0), none;
		return std::vector<Known>{
			{ "kg", mass, 1.0 }, { "g", mass, 1e-3 }, { "mg", mass, 1e-6 }, { "\xC2\xB5g", mass, 1e-9 }, { "\xCE\xBCg", mass, 1e-9 }, { "ug", mass, 1e-9 },
			{ "km", length, 1e3 }, { "m", length, 1.0 }, { "dm", length, 0.1 }, { "cm", length, 1e-2 }, { "mm", length, 1e-3 },
			{ "\xC2\xB5m", length, 1e-6 }, { "\xCE\xBCm", length, 1e-6 }, { "um", length, 1e-6 }, { "nm", length, 1e-9 },
			{ "L", volume, 1e-3 }, { "l", volume, 1e-3 }, { "dL", volume, 1e-4 }, { "mL", volume, 1e-6 }, { "ml", volume, 1e-6 },
			{ "\xC2\xB5L", volume, 1e-9 }, { "\xCE\xBCL", volume, 1e-9 }, { "uL", volume, 1e-9 },
			{ "s", time, 1.0 }, { "ms", time, 1e-3 }, { "min", time, 60.0 }, { "h", time, 3600.0 },
			{ "mol", amount, 1.0 }, { "mmol", amount, 1e-3 }, { "\xC2\xB5mol", amount, 1e-6 }, { "\xCE\xBCmol", amount, 1e-6 }, { "umol", amount, 1e-6 },
			{ "M", molar, 1e3 }, { "mM", molar, 1.0 },
			{ "K", THETA, 1.0 }, { "\xC2\xB0" "C", THETA, 1.0 }, { "\xCE\x94\xC2\xB0" "C", THETA, 1.0 }, { "\xCE\x94K", THETA, 1.0 },
			{ "J", energy, 1.0 }, { "kJ", energy, 1e3 }, { "cal", energy, 4.184 }, { "kcal", energy, 4184.0 },
			{ "W", dim_of(1, 2, -3, 0, 0, 0), 1.0 }, { "N", dim_of(1, 1, -2, 0, 0, 0), 1.0 },
			{ "Pa", pressure, 1.0 }, { "kPa", pressure, 1e3 }, { "bar", pressure, 1e5 }, { "atm", pressure, 101325.0 }, { "Torr", pressure, 101325.0 / 760.0 },
			{ "A", dim_of(0, 0, 0, 0, 0, 1), 1.0 }, { "mA", dim_of(0, 0, 0, 0, 0, 1), 1e-3 }, { "C", dim_of(0, 0, 1, 0, 0, 1), 1.0 },
			{ "V", dim_of(1, 2, -3, 0, 0, -1), 1.0 }, { "mV", dim_of(1, 2, -3, 0, 0, -1), 1e-3 }, { "Hz", dim_of(0, 0, -1, 0, 0, 0), 1.0 },
			{ "%", none, 0.01 }, { "ppm", none, 1e-6 },
		};
	}();
	return units;
}

// A unit's text read: products of atoms (each with an integer power: ^n, n, ², ³, ⁻¹), "/" putting all after it (to the
// end or its bracket) under the line, brackets, "1"
struct UnitReader {
	std::string_view s;
	size_t i = 0;
	std::string why;

	bool unit_char(size_t k) const {
		if (k >= s.size()) {
			return false;
		}
		const unsigned char c = static_cast<unsigned char>(s[k]);
		return ascii_letter(s[k]) || s[k] == '%' || (c >= 0x80 && symbol_len(s, k) == 0);
	}

	bool exponent(int &n) {
		n = 1;
		if (i < s.size() && s[i] == '^') {
			++i;
		}
		bool negative = false;
		if (at(s, i, SUP_MINUS)) {
			negative = true;
			i += SUP_MINUS.size();
		} else if (i < s.size() && (s[i] == '-' || at(s, i, MINUS)) && (i > 0 && s[i - 1] != ' ')) {
			negative = true;
			i += s[i] == '-' ? 1 : MINUS.size();
		}
		if (at(s, i, SQUARED) || at(s, i, CUBED) || at(s, i, SUP_ONE)) {
			n = at(s, i, SQUARED) ? 2 : at(s, i, CUBED) ? 3 : 1;
			i += 2;
		} else if (i < s.size() && ascii_digit(s[i])) {
			n = 0;
			while (i < s.size() && ascii_digit(s[i])) {
				n = n * 10 + (s[i] - '0');
				++i;
				if (n > 12) {
					why = "a unit's power is at most 12";
					return false;
				}
			}
		} else if (negative) {
			why = "a power's sign with no number after it";
			return false;
		}
		n = negative ? -n : n;
		return true;
	}

	bool factor(Dim &d, double &scale) {
		if (s[i] == '(') {
			++i;
			if (!product(d, scale, true)) {
				return false;
			}
			if (i >= s.size() || s[i] != ')') {
				why = "a '(' not closed";
				return false;
			}
			++i;
		} else if (s[i] == '1' && !(i + 1 < s.size() && ascii_digit(s[i + 1]))) {
			++i;
			d = Dim{};
			scale = 1.0;
			return true;
		} else {
			const size_t from = i;
			while (unit_char(i)) {
				++i;
			}
			const std::string_view name = s.substr(from, i - from);
			if (name.empty()) {
				why = "'" + std::string(s.substr(from, 1)) + "' where a unit is wanted";
				return false;
			}
			const auto &units = known_units();
			const auto k = std::find_if(units.begin(), units.end(), [&](const Known &u) { return u.name == name; });
			if (k == units.end()) {
				why = "'" + std::string(name) + "' is no unit the lab knows (g, mL, mol, M, °C, J, Pa, ...)";
				return false;
			}
			d = k->dim;
			scale = k->scale;
		}
		int n = 1;
		if (!exponent(n)) {
			return false;
		}
		d = times(d, n);
		scale = power_of(scale, n);
		return true;
	}

	bool product(Dim &d, double &scale, bool inside) {
		d = Dim{};
		scale = 1.0;
		bool under = false, wanting = false; // a "/" waits for a factor
		while (i < s.size()) {
			if (space(s[i]) || s[i] == '*' || s[i] == '.') {
				++i;
				continue;
			}
			if (at(s, i, DOT) || at(s, i, TIMES)) {
				i += 2;
				continue;
			}
			if (s[i] == ')') {
				if (!inside) {
					why = "a ')' with no '(' before it";
					return false;
				}
				break;
			}
			if (s[i] == '/' || at(s, i, DIVIDE)) {
				i += s[i] == '/' ? 1 : 2;
				under = true;
				wanting = true;
				continue;
			}
			Dim fd;
			double fs = 1.0;
			if (!factor(fd, fs)) {
				return false;
			}
			d = plus(d, fd, under ? -1 : 1);
			scale = under ? scale / fs : scale * fs;
			wanting = false;
		}
		if (wanting) {
			why = "nothing under the line";
			return false;
		}
		return true;
	}
};

struct NamedDim {
	Dim dim;
	std::string_view words;
};

const std::vector<NamedDim> &named_dims() {
	static const std::vector<NamedDim> named = {
		{ Dim{}, "a plain number" }, { dim_of(1, 0, 0, 0, 0, 0), "a mass" }, { dim_of(0, 1, 0, 0, 0, 0), "a length" },
		{ dim_of(0, 2, 0, 0, 0, 0), "an area" }, { dim_of(0, 3, 0, 0, 0, 0), "a volume" }, { dim_of(0, 0, 1, 0, 0, 0), "a time" },
		{ dim_of(0, 0, 0, 1, 0, 0), "an amount" }, { THETA, "a temperature" }, { dim_of(0, -3, 0, 1, 0, 0), "a concentration" },
		{ dim_of(1, -3, 0, 0, 0, 0), "a density" }, { dim_of(1, 0, 0, -1, 0, 0), "a molar mass" }, { dim_of(-1, 0, 0, 1, 0, 0), "a molality" },
		{ dim_of(0, 3, 0, -1, 0, 0), "a molar volume" }, { dim_of(1, 2, -2, 0, 0, 0), "an energy" }, { dim_of(1, -1, -2, 0, 0, 0), "a pressure" },
		{ dim_of(1, 2, -3, 0, 0, 0), "a power" }, { dim_of(1, 1, -2, 0, 0, 0), "a force" }, { dim_of(1, 2, -2, -1, 0, 0), "an energy per mole" },
		{ dim_of(1, 2, -2, 0, -1, 0), "a heat capacity" }, { dim_of(0, 2, -2, 0, -1, 0), "a specific heat capacity" },
		{ dim_of(1, 2, -2, -1, -1, 0), "a molar heat capacity" }, { dim_of(0, 0, 1, 0, 0, 1), "a charge" }, { dim_of(0, 0, 0, 0, 0, 1), "a current" },
		{ dim_of(0, 0, 1, -1, 0, 1), "a charge per mole" }, { dim_of(1, 2, -3, 0, 0, -1), "a voltage" }, { dim_of(0, 0, 0, -1, 0, 0), "a number per mole" },
		{ dim_of(0, 0, -1, 0, 0, 0), "a rate (per time)" }, { dim_of(1, 0, -1, 0, 0, 0), "a mass per time" }, { dim_of(0, 3, -1, 0, 0, 0), "a flow" },
		{ dim_of(0, -3, -1, 1, 0, 0), "a concentration per time" }, { dim_of(0, 0, -1, 1, 0, 0), "an amount per time" },
	};
	return named;
}

// ---- formulas

enum class Op { Num, Var, Neg, Add, Sub, Mul, Div, Pow, Log10, Ln, Exp, Sqrt };

struct Node {
	Op op = Op::Num;
	double num = 0.0;
	Dim dim; // a number's own (a constant's, a molar mass's)
	int slot = -1;
	int a = -1, b = -1;
	size_t from = 0, to = 0; // its text, bytes
	size_t at = 0; // its operator's (a binary's, a sign's, a function's), else its own start
};

enum class Tok { Num, Var, Const, Fn, Plus, Minus, Mul, Div, Pow, LP, RP, End };

struct Token {
	Tok kind = Tok::End;
	size_t from = 0, to = 0;
	double num = 0.0;
	Dim dim;
	int slot = -1;
	Op fn = Op::Num;
};

// What a formula may name: the slots (inputs, then the results above), and the results below (for a better refusal)
struct Scope {
	std::vector<std::string> names;
	std::vector<Unit> units;
	std::vector<std::string> below;
	const chem::SpeciesTable *table = nullptr;
};

constexpr std::string_view FUNCTIONS[] = { "log10", "ln", "exp", "sqrt", "M" };

// the end of `name` matched at i (a space in it matching any run of spaces), at a word's end; npos where it does not
size_t match(std::string_view text, const std::vector<bool> &word, size_t i, std::string_view name) {
	size_t j = i;
	for (size_t k = 0; k < name.size(); ++k) {
		if (name[k] == ' ') {
			if (j >= text.size() || !space(text[j])) {
				return std::string_view::npos;
			}
			while (j < text.size() && space(text[j])) {
				++j;
			}
			continue;
		}
		if (j >= text.size() || text[j] != name[k]) {
			return std::string_view::npos;
		}
		++j;
	}
	if (j < text.size() && j > 0 && word[j] && word[j - 1]) {
		return std::string_view::npos;
	}
	return j;
}

struct Compiled {
	bool ok = false;
	std::string why;
	std::vector<Node> nodes;
	int root = -1;
	Dim dim;
	double weight = 0.0; // the temperature points summed in it (a temperature 1, a difference 0; NaN: not known)
	std::vector<int> slots; // the slots it reads, in the order it names them
};

struct Compiler {
	std::string_view text;
	const Scope &scope;
	std::vector<bool> word;
	std::vector<Token> toks;
	size_t t = 0;
	std::string why;
	std::vector<Node> nodes;

	Compiler(std::string_view text_, const Scope &scope_) : text(text_), scope(scope_), word(word_bytes(text_)) {}

	bool fail(size_t at_byte, const std::string &reason) {
		if (why.empty()) {
			why = "col " + std::to_string(column(text, at_byte)) + ": " + reason;
		}
		return false;
	}

	// the end of a bracket opened at i (its ')'), npos where it is not closed
	size_t closing(size_t i) const {
		int depth = 0;
		for (size_t k = i; k < text.size(); ++k) {
			depth += text[k] == '(' ? 1 : text[k] == ')' ? -1 : 0;
			if (depth == 0) {
				return k;
			}
		}
		return std::string_view::npos;
	}

	bool lex() {
		size_t i = 0;
		while (true) {
			while (i < text.size() && space(text[i])) {
				++i;
			}
			Token tk;
			tk.from = i;
			if (i >= text.size()) {
				tk.kind = Tok::End;
				tk.to = i;
				toks.push_back(tk);
				return true;
			}
			const char c = text[i];
			size_t n = 1;
			if (c == '+') {
				tk.kind = Tok::Plus;
			} else if (c == '-' || at(text, i, MINUS)) {
				tk.kind = Tok::Minus;
				n = c == '-' ? 1 : MINUS.size();
			} else if (c == '*' || at(text, i, TIMES) || at(text, i, DOT)) {
				tk.kind = Tok::Mul;
				n = c == '*' ? 1 : 2;
			} else if (c == '/' || at(text, i, DIVIDE)) {
				tk.kind = Tok::Div;
				n = c == '/' ? 1 : 2;
			} else if (c == '^') {
				tk.kind = Tok::Pow;
			} else if (c == '(') {
				tk.kind = Tok::LP;
			} else if (c == ')') {
				tk.kind = Tok::RP;
			} else if (ascii_digit(c) || (c == '.' && i + 1 < text.size() && ascii_digit(text[i + 1]))) {
				size_t j = i;
				while (j < text.size() && ascii_digit(text[j])) {
					++j;
				}
				if (j < text.size() && text[j] == '.') {
					++j;
					while (j < text.size() && ascii_digit(text[j])) {
						++j;
					}
				}
				if (j < text.size() && (text[j] == 'e' || text[j] == 'E')) {
					size_t k = j + 1;
					if (k < text.size() && (text[k] == '+' || text[k] == '-')) {
						++k;
					}
					if (k < text.size() && ascii_digit(text[k])) {
						while (k < text.size() && ascii_digit(text[k])) {
							++k;
						}
						j = k;
					}
				}
				tk.kind = Tok::Num;
				tk.num = std::strtod(std::string(text.substr(i, j - i)).c_str(), nullptr);
				n = j - i;
			} else if (!name_token(i, tk, n)) {
				return false;
			}
			tk.to = i + n;
			toks.push_back(tk);
			i += n;
		}
	}

	// a name (an input, a result above, a constant, a function, M(formula)) or the operator x, at i
	bool name_token(size_t i, Token &tk, size_t &n) {
		size_t best = std::string_view::npos;
		int best_slot = -1, best_const = -1, best_fn = -1;
		const auto consider = [&](std::string_view name, int slot, int konst, int fn) {
			const size_t end = match(text, word, i, name);
			if (end != std::string_view::npos && (best == std::string_view::npos || end > best)) {
				best = end;
				best_slot = slot;
				best_const = konst;
				best_fn = fn;
			}
		};
		for (size_t k = 0; k < scope.names.size(); ++k) {
			consider(scope.names[k], static_cast<int>(k), -1, -1);
		}
		const auto &cs = constants();
		for (size_t k = 0; k < cs.size(); ++k) {
			consider(cs[k].symbol, -1, static_cast<int>(k), -1);
		}
		for (size_t k = 0; k < std::size(FUNCTIONS); ++k) {
			consider(FUNCTIONS[k], -1, -1, static_cast<int>(k));
		}
		if (best == std::string_view::npos) {
			if (text[i] == 'x' && !(i + 1 < text.size() && word[i + 1])) {
				tk.kind = Tok::Mul;
				n = 1;
				return true;
			}
			size_t j = i;
			while (j < text.size() && (word[j] || text[j] == ' ')) {
				++j;
			}
			const std::string said = trim(text.substr(i, j - i));
			for (const std::string &b : scope.below) {
				if (said.rfind(b, 0) == 0) {
					return fail(i, "'" + b + "' is a result below this one: a formula reads only the inputs and the results above it");
				}
			}
			std::string near;
			for (const std::string &name : scope.names) {
				std::string a = name, b2 = said.substr(0, name.size());
				for (char &ch : a) {
					ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
				}
				for (char &ch : b2) {
					ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
				}
				if (a == b2) {
					near = " (did you mean '" + name + "'?)";
				}
			}
			if (said.empty()) {
				return fail(i, "'" + std::string(text.substr(i, 1)) + "' is not a part of a formula");
			}
			return fail(i, "'" + said + "' is no name here: the inputs, the results above, R, F, N_A, log10, ln, exp, sqrt, M(formula)" + near);
		}
		n = best - i;
		if (best_fn >= 0) {
			size_t j = best;
			while (j < text.size() && space(text[j])) {
				++j;
			}
			const std::string_view fn = FUNCTIONS[best_fn];
			if (j >= text.size() || text[j] != '(') {
				return fail(i, std::string(fn) + " needs its argument in brackets: " + std::string(fn) + "(...)");
			}
			if (fn == "M") {
				const size_t end = closing(j);
				if (end == std::string_view::npos) {
					return fail(j, "a '(' not closed");
				}
				const std::string formula = trim(text.substr(j + 1, end - j - 1));
				const calc::MolarMass m = calc::molar_mass(*scope.table, formula);
				if (!m.ok) {
					return fail(i, "M(" + formula + "): " + m.why);
				}
				tk.kind = Tok::Const;
				tk.num = m.g_per_mol * 1e-3; // kg/mol
				tk.dim = dim_of(1, 0, 0, -1, 0, 0);
				n = end + 1 - i;
				return true;
			}
			tk.kind = Tok::Fn;
			tk.fn = fn == "log10" ? Op::Log10 : fn == "ln" ? Op::Ln : fn == "exp" ? Op::Exp : Op::Sqrt;
			return true;
		}
		std::string unit_text;
		if (best_const >= 0) {
			const Constant &k = constants()[static_cast<size_t>(best_const)];
			Unit u;
			std::string w;
			parse_unit(k.unit, u, w);
			tk.kind = Tok::Const;
			tk.num = k.value * u.scale;
			tk.dim = u.dim;
			unit_text = k.unit;
		} else {
			tk.kind = Tok::Var;
			tk.slot = best_slot;
			unit_text = scope.units[static_cast<size_t>(best_slot)].text;
		}
		// its own unit in brackets after it, read past
		size_t j = best;
		while (j < text.size() && space(text[j])) {
			++j;
		}
		if (j < text.size() && text[j] == '(') {
			const size_t end = closing(j);
			if (end != std::string_view::npos) {
				const std::string said = trim(text.substr(j + 1, end - j - 1));
				Unit u;
				std::string w;
				if (said == trim(unit_text)) {
					n = end + 1 - i;
				} else if (!said.empty() && parse_unit(said, u, w)) {
					return fail(j, std::string(text.substr(i, best - i)) + " is in " + (unit_text.empty() ? "no unit" : unit_text) + ", not " + said);
				}
			}
		}
		return true;
	}

	const Token &peek() const { return toks[t]; }

	int add(Node node) {
		nodes.push_back(node);
		return static_cast<int>(nodes.size()) - 1;
	}

	static bool starts_value(Tok k) {
		return k == Tok::Num || k == Tok::Var || k == Tok::Const || k == Tok::Fn || k == Tok::LP;
	}

	int expr() {
		int left = term();
		while (left >= 0 && (peek().kind == Tok::Plus || peek().kind == Tok::Minus)) {
			const Token op = toks[t++];
			const int right = term();
			if (right < 0) {
				return -1;
			}
			left = add({ .op = op.kind == Tok::Plus ? Op::Add : Op::Sub, .a = left, .b = right, .from = nodes[static_cast<size_t>(left)].from, .to = nodes[static_cast<size_t>(right)].to, .at = op.from });
		}
		return left;
	}

	int term() {
		int left = unary();
		while (left >= 0) {
			if (starts_value(peek().kind)) {
				fail(peek().from, "two values side by side: put × or ÷ between them");
				return -1;
			}
			if (peek().kind != Tok::Mul && peek().kind != Tok::Div) {
				break;
			}
			const Token op = toks[t++];
			const int right = unary();
			if (right < 0) {
				return -1;
			}
			left = add({ .op = op.kind == Tok::Mul ? Op::Mul : Op::Div, .a = left, .b = right, .from = nodes[static_cast<size_t>(left)].from, .to = nodes[static_cast<size_t>(right)].to, .at = op.from });
		}
		return left;
	}

	int unary() {
		if (peek().kind == Tok::Minus || peek().kind == Tok::Plus) {
			const Token op = toks[t++];
			const int a = unary();
			if (a < 0) {
				return -1;
			}
			return op.kind == Tok::Plus ? a : add({ .op = Op::Neg, .a = a, .from = op.from, .to = nodes[static_cast<size_t>(a)].to, .at = op.from });
		}
		return power();
	}

	int power() {
		const int base = primary();
		if (base < 0 || peek().kind != Tok::Pow) {
			return base;
		}
		const size_t op_at = toks[t].from;
		++t;
		const int exponent = unary();
		if (exponent < 0) {
			return -1;
		}
		return add({ .op = Op::Pow, .a = base, .b = exponent, .from = nodes[static_cast<size_t>(base)].from, .to = nodes[static_cast<size_t>(exponent)].to, .at = op_at });
	}

	int primary() {
		const Token tk = peek();
		switch (tk.kind) {
		case Tok::Num:
			++t;
			return add({ .op = Op::Num, .num = tk.num, .from = tk.from, .to = tk.to, .at = tk.from });
		case Tok::Const:
			++t;
			return add({ .op = Op::Num, .num = tk.num, .dim = tk.dim, .from = tk.from, .to = tk.to, .at = tk.from });
		case Tok::Var:
			++t;
			return add({ .op = Op::Var, .slot = tk.slot, .from = tk.from, .to = tk.to, .at = tk.from });
		case Tok::Fn: {
			++t; // its '(' is next (the lexer saw it)
			const int inner = primary();
			if (inner < 0) {
				return -1;
			}
			return add({ .op = tk.fn, .a = inner, .from = tk.from, .to = nodes[static_cast<size_t>(inner)].to, .at = tk.from });
		}
		case Tok::LP: {
			++t;
			const int inner = expr();
			if (inner < 0) {
				return -1;
			}
			if (peek().kind != Tok::RP) {
				fail(tk.from, "a '(' not closed");
				return -1;
			}
			nodes[static_cast<size_t>(inner)].from = tk.from;
			nodes[static_cast<size_t>(inner)].to = toks[t].to;
			++t;
			return inner;
		}
		case Tok::RP:
			fail(tk.from, "a ')' where a value is wanted");
			return -1;
		case Tok::End:
			fail(tk.from, t == 0 ? "no formula" : "the formula ends where a value is wanted");
			return -1;
		default:
			fail(tk.from, "'" + std::string(text.substr(tk.from, tk.to - tk.from)) + "' where a value is wanted");
			return -1;
		}
	}

	// ---- its dimensions, checked
	struct Type {
		Dim dim;
		double weight = 0.0;
		std::optional<double> konst; // its value where it names nothing
	};

	std::string described(int k, const Type &ty) const {
		const Node &node = nodes[static_cast<size_t>(k)];
		const std::string said = trim(text.substr(node.from, node.to - node.from));
		if (node.op == Op::Var) { // its name and its unit, however it was written
			const std::string &name = scope.names[static_cast<size_t>(node.slot)], &u = scope.units[static_cast<size_t>(node.slot)].text;
			return u.empty() ? name : name + " (" + u + ")";
		}
		return ty.dim.none() ? said : said + " (" + si(ty.dim) + ")";
	}

	bool type(int k, Type &out) {
		const Node &node = nodes[static_cast<size_t>(k)];
		Type a, b;
		switch (node.op) {
		case Op::Num:
			out = { node.dim, 0.0, node.num };
			return true;
		case Op::Var: {
			const Unit &u = scope.units[static_cast<size_t>(node.slot)];
			out = { u.dim, u.point ? 1.0 : 0.0, std::nullopt };
			return true;
		}
		case Op::Neg:
			if (!type(node.a, a)) {
				return false;
			}
			out = { a.dim, -a.weight, a.konst ? std::optional<double>(-*a.konst) : std::nullopt };
			return true;
		case Op::Add:
		case Op::Sub: {
			if (!type(node.a, a) || !type(node.b, b)) {
				return false;
			}
			if (!(a.dim == b.dim)) {
				return fail(node.at, described(node.a, a) + (node.op == Op::Add ? " + " : " − ") + described(node.b, b) + ": " + words(a.dim) + " and " + words(b.dim) +
										   (node.op == Op::Add ? " cannot be added" : " cannot be subtracted"));
			}
			const double sign = node.op == Op::Add ? 1.0 : -1.0;
			out = { a.dim, a.weight + sign * b.weight, a.konst && b.konst ? std::optional<double>(*a.konst + sign * *b.konst) : std::nullopt };
			return true;
		}
		case Op::Mul:
		case Op::Div: {
			if (!type(node.a, a) || !type(node.b, b)) {
				return false;
			}
			const bool mul = node.op == Op::Mul;
			out.dim = plus(a.dim, b.dim, mul ? 1 : -1);
			out.konst = a.konst && b.konst && (mul || *b.konst != 0.0) ? std::optional<double>(mul ? *a.konst * *b.konst : *a.konst / *b.konst) : std::nullopt;
			// the temperatures it counts: one side's, carried through a product (a temperature scaled by a ratio is one,
			// as Charles's law takes it, R × T ÷ R is T); scaled by a plain number that names nothing (a mean); a product
			// of two sides that count some is no point nor difference (NaN)
			const bool a_has = a.weight != 0.0, b_has = b.weight != 0.0; // (NaN counts)
			out.weight = 0.0;
			if (a_has && b_has) {
				out.weight = std::nan("");
			} else if (a_has) {
				const bool scaled = b.dim.none() && b.konst && *b.konst != 0.0;
				out.weight = scaled ? (mul ? a.weight * *b.konst : a.weight / *b.konst) : a.weight;
			} else if (b_has) {
				out.weight = mul ? (a.dim.none() && a.konst && *a.konst != 0.0 ? b.weight * *a.konst : b.weight) : std::nan("");
			}
			return true;
		}
		case Op::Pow: {
			if (!type(node.a, a) || !type(node.b, b)) {
				return false;
			}
			if (!b.dim.none()) {
				return fail(nodes[static_cast<size_t>(node.b)].from, "a power is a plain number, not " + words(b.dim) + ": " + described(node.b, b));
			}
			out = { a.dim, 0.0, std::nullopt };
			if (a.konst && b.konst) {
				out.konst = chem::portable::pow(*a.konst, *b.konst);
			}
			if (!a.dim.none()) {
				if (!b.konst) {
					return fail(nodes[static_cast<size_t>(node.b)].from, described(node.a, a) + " to a power that names a value: a quantity with a unit takes a number as its power");
				}
				const double p = *b.konst;
				for (size_t e = 0; e < out.dim.e.size(); ++e) {
					const double x = a.dim.e[e] * p;
					if (std::fabs(x - std::round(x)) > 1e-9) {
						return fail(nodes[static_cast<size_t>(node.b)].from, described(node.a, a) + " to the power " + number_text(p) + " has no unit");
					}
					out.dim.e[e] = static_cast<int8_t>(std::lround(x));
				}
			}
			out.weight = a.weight == 0.0 ? 0.0 : b.konst && *b.konst == 1.0 ? a.weight : std::nan("");
			return true;
		}
		case Op::Log10:
		case Op::Ln:
		case Op::Exp:
			if (!type(node.a, a)) {
				return false;
			}
			if (!a.dim.none()) {
				const char *fn = node.op == Op::Log10 ? "log10" : node.op == Op::Ln ? "ln" : "exp";
				return fail(node.from, std::string(fn) + " of " + words(a.dim) + ", " + described(node.a, a) + ": it takes a plain number (a ratio of like quantities)");
			}
			out = { Dim{}, 0.0, std::nullopt };
			return true;
		case Op::Sqrt:
			if (!type(node.a, a)) {
				return false;
			}
			for (size_t e = 0; e < a.dim.e.size(); ++e) {
				if (a.dim.e[e] % 2 != 0) {
					return fail(node.from, "sqrt of " + words(a.dim) + ", " + described(node.a, a) + ": its unit has no square root");
				}
				out.dim.e[e] = static_cast<int8_t>(a.dim.e[e] / 2);
			}
			out.weight = a.weight == 0.0 ? 0.0 : std::nan("");
			out.konst = std::nullopt;
			return true;
		}
		return false;
	}

	void slots_of(int k, std::vector<int> &out) const {
		const Node &node = nodes[static_cast<size_t>(k)];
		if (node.op == Op::Var) {
			if (std::find(out.begin(), out.end(), node.slot) == out.end()) {
				out.push_back(node.slot);
			}
			return;
		}
		if (node.a >= 0) {
			slots_of(node.a, out);
		}
		if (node.b >= 0) {
			slots_of(node.b, out);
		}
	}

	Compiled run() {
		Compiled out;
		if (!lex()) {
			out.why = why;
			return out;
		}
		const int root = expr();
		if (root >= 0 && peek().kind != Tok::End) {
			fail(peek().from, peek().kind == Tok::RP ? "a ')' with no '(' before it" : "two values side by side: put × or ÷ between them");
		}
		Type ty;
		if (root < 0 || !why.empty() || !type(root, ty)) {
			out.why = why;
			return out;
		}
		out.ok = true;
		out.nodes = nodes;
		out.root = root;
		out.dim = ty.dim;
		out.weight = ty.weight;
		slots_of(root, out.slots);
		return out;
	}
};

// its value in SI over the slots' values in SI; false with why
bool value_of(std::string_view text, const Compiled &c, int k, const std::vector<std::optional<double>> &slots, double &out, std::string &why) {
	const Node &node = c.nodes[static_cast<size_t>(k)];
	const auto refuse = [&](const std::string &reason) {
		why = "col " + std::to_string(column(text, node.at)) + ": " + reason;
		return false;
	};
	double a = 0.0, b = 0.0;
	if (node.a >= 0 && !value_of(text, c, node.a, slots, a, why)) {
		return false;
	}
	if (node.b >= 0 && !value_of(text, c, node.b, slots, b, why)) {
		return false;
	}
	switch (node.op) {
	case Op::Num:
		out = node.num;
		break;
	case Op::Var:
		out = *slots[static_cast<size_t>(node.slot)];
		break;
	case Op::Neg:
		out = -a;
		break;
	case Op::Add:
		out = a + b;
		break;
	case Op::Sub:
		out = a - b;
		break;
	case Op::Mul:
		out = a * b;
		break;
	case Op::Div:
		if (b == 0.0) {
			return refuse("divided by nought");
		}
		out = a / b;
		break;
	case Op::Pow:
		if (std::fabs(b - std::round(b)) < 1e-12 && std::fabs(b) <= 64.0) {
			out = power_of(a, static_cast<int>(std::lround(b)));
		} else if (a < 0.0) {
			return refuse("a negative number to a power that is not whole");
		} else {
			out = chem::portable::pow(a, b);
		}
		break;
	case Op::Log10:
	case Op::Ln:
		if (!(a > 0.0)) {
			return refuse(std::string(node.op == Op::Log10 ? "log10" : "ln") + " of a number that is not above nought");
		}
		out = node.op == Op::Log10 ? chem::portable::log10(a) : chem::portable::log(a);
		break;
	case Op::Exp:
		out = chem::portable::exp(a);
		break;
	case Op::Sqrt:
		if (a < 0.0) {
			return refuse("sqrt of a number below nought");
		}
		out = std::sqrt(a);
		break;
	}
	if (!std::isfinite(out)) {
		return refuse("a number too large");
	}
	return true;
}

// whether a formula's dimension and its temperature points fit the stated unit; why not
bool fits(const Compiled &c, const Unit &u, std::string &why) {
	if (!(c.dim == u.dim)) {
		const std::string said = words(c.dim);
		why = "the formula gives " + said + (c.dim.none() || said.rfind("a quantity in ", 0) == 0 ? "" : " (" + si(c.dim) + ")") + ", not " + words(u.dim) + " (" + (u.text.empty() ? "no unit" : u.text) + ")";
		return false;
	}
	if (!(u.dim == THETA)) {
		return true;
	}
	const double w = c.weight;
	const bool known = !std::isnan(w), one = known && std::fabs(w - 1.0) < 1e-9, nought = known && std::fabs(w) < 1e-9;
	const std::string sums = "the formula adds temperatures: a temperature and a difference add, or a mean, (a + b) ÷ 2";
	if (u.difference && !nought) {
		why = one ? "the formula gives a temperature, not a difference: state it in °C or K" : !known ? "the formula multiplies temperatures: state it in K" : sums;
		return false;
	}
	if (u.point && u.offset != 0.0 && !one) { // °C: a temperature alone
		why = nought ? "the formula gives a difference of temperatures (or a kelvin temperature by a law): state it in Δ°C or K" : !known ? "the formula multiplies temperatures: state it in K" : sums;
		return false;
	}
	if (u.point && u.offset == 0.0 && known && !one && !nought) { // K: either, but no sum of temperatures
		why = sums;
		return false;
	}
	return true;
}

Scope scope_of(const chem::SpeciesTable &table, const Calculator &calc, size_t result) {
	Scope s;
	s.table = &table;
	for (const Input &in : calc.inputs) {
		Unit u;
		std::string w;
		parse_unit(in.unit, u, w);
		s.names.push_back(in.name);
		s.units.push_back(u);
	}
	for (size_t k = 0; k < calc.results.size(); ++k) {
		Unit u;
		std::string w;
		parse_unit(calc.results[k].unit, u, w);
		if (k < result) {
			s.names.push_back(calc.results[k].name);
			s.units.push_back(u);
		} else {
			s.below.push_back(calc.results[k].name);
		}
	}
	return s;
}

Compiled compile(const Scope &scope, std::string_view formula) {
	return Compiler(formula, scope).run();
}

// a result's formula over the slots' SI values: its value in its stated unit, or why not
Shown shown_of(const chem::SpeciesTable &table, const Calculator &calc, size_t r, const std::vector<std::optional<double>> &slots, const std::vector<std::string> &problems_) {
	Shown out;
	if (!problems_.empty()) {
		out.why = problems_.front();
		return out;
	}
	const Result &res = calc.results[r];
	const Scope scope = scope_of(table, calc, r);
	const Compiled c = compile(scope, res.formula);
	if (!c.ok) {
		out.why = c.why;
		return out;
	}
	Unit u;
	std::string w;
	parse_unit(res.unit, u, w);
	if (!fits(c, u, out.why)) {
		return out;
	}
	for (int s : c.slots) {
		if (!slots[static_cast<size_t>(s)]) {
			out.why = static_cast<size_t>(s) < calc.inputs.size() ? "needs a value for " + scope.names[static_cast<size_t>(s)] : "needs " + scope.names[static_cast<size_t>(s)] + ", which has no value";
			return out;
		}
	}
	double si_value = 0.0;
	if (!value_of(res.formula, c, c.root, slots, si_value, out.why)) {
		return out;
	}
	out.ok = true;
	out.value = (si_value - (u.point ? u.offset : 0.0)) / u.scale;
	return out;
}

std::optional<double> to_si(std::optional<double> v, std::string_view unit) {
	Unit u;
	std::string w;
	if (!v || !parse_unit(unit, u, w)) {
		return std::nullopt;
	}
	return *v * u.scale + (u.point ? u.offset : 0.0);
}

const char *source_word(Source s) {
	return s == Source::Reading ? "reading" : s == Source::Shown ? "shown" : "typed";
}

bool read_json(const nlohmann::json &j, Calculator &out, std::string &why, const std::string &where) {
	const auto keys = [&](const nlohmann::json &o, std::initializer_list<std::string_view> allowed, std::initializer_list<std::string_view> required, const std::string &at_) {
		if (!o.is_object()) {
			why = at_ + ": an object";
			return false;
		}
		for (const auto &[key, value] : o.items()) {
			if (std::find(allowed.begin(), allowed.end(), key) == allowed.end()) {
				why = at_ + "." + key + ": not a key of a calculator's " + (at_.ends_with("]") ? (at_.find("inputs") != std::string::npos ? "input" : "result") : "own");
				return false;
			}
			if (!value.is_string() && key != "inputs" && key != "results") {
				why = at_ + "." + key + ": a string";
				return false;
			}
		}
		for (std::string_view key : required) {
			if (!o.contains(key)) {
				why = at_ + "." + std::string(key) + ": missing";
				return false;
			}
		}
		return true;
	};
	out = Calculator{};
	if (!keys(j, { "name", "inputs", "results" }, { "name", "inputs", "results" }, where)) {
		return false;
	}
	out.name = j.at("name").get<std::string>();
	for (const char *list : { "inputs", "results" }) {
		if (!j.at(list).is_array()) {
			why = where + "." + list + ": an array";
			return false;
		}
	}
	for (size_t k = 0; k < j.at("inputs").size(); ++k) {
		const nlohmann::json &e = j.at("inputs")[k];
		const std::string at_ = where + ".inputs[" + std::to_string(k) + "]";
		if (!keys(e, { "name", "unit", "source" }, { "name", "unit" }, at_)) {
			return false;
		}
		Input in;
		in.name = e.at("name").get<std::string>();
		in.unit = e.at("unit").get<std::string>();
		const std::string source = e.value("source", std::string("typed"));
		if (source != "typed" && source != "reading" && source != "shown") {
			why = at_ + ".source: typed, reading or shown, not " + source;
			return false;
		}
		in.source = source == "reading" ? Source::Reading : source == "shown" ? Source::Shown : Source::Typed;
		out.inputs.push_back(in);
	}
	for (size_t k = 0; k < j.at("results").size(); ++k) {
		const nlohmann::json &e = j.at("results")[k];
		const std::string at_ = where + ".results[" + std::to_string(k) + "]";
		if (!keys(e, { "name", "unit", "formula" }, { "name", "unit", "formula" }, at_)) {
			return false;
		}
		out.results.push_back({ e.at("name").get<std::string>(), e.at("unit").get<std::string>(), e.at("formula").get<std::string>() });
	}
	return true;
}

struct Data {
	std::vector<Constant> constants;
	std::vector<Calculator> given;
};

const Data &data() {
	static const Data made = [] {
		Data out;
		const nlohmann::json file = nlohmann::json::parse(calculators_data::CALCULATORS_JSON); // (kept: a range over a temporary's member dangles)
		for (const nlohmann::json &e : file.at("constants")) {
			out.constants.push_back({ e.at("symbol").get<std::string>(), e.at("name").get<std::string>(), e.at("unit").get<std::string>(), e.at("value").get<double>() });
		}
		const nlohmann::json &list = file.at("calculators");
		for (size_t k = 0; k < list.size(); ++k) {
			Calculator c;
			std::string why;
			if (read_json(list[k], c, why, "calculators[" + std::to_string(k) + "]")) { // (one not read is missed by the tests' count)
				out.given.push_back(c);
			}
		}
		return out;
	}();
	return made;
}

} // namespace

// ---- units

bool parse_unit(std::string_view text, Unit &out, std::string &why) {
	out = Unit{};
	const std::string t = trim(text);
	out.text = t;
	if (t.empty()) {
		return true;
	}
	UnitReader r{ t, 0, {} };
	if (!r.product(out.dim, out.scale, false)) {
		why = "unit '" + t + "': " + r.why;
		return false;
	}
	if (t == "\xC2\xB0" "C" || t == "K") {
		out.point = true;
		out.offset = t == "K" ? 0.0 : 273.15;
	}
	out.difference = t == "\xCE\x94\xC2\xB0" "C" || t == "\xCE\x94K";
	return true;
}

std::string si(const Dim &d) {
	static constexpr const char *base[] = { "kg", "m", "s", "mol", "K", "A" };
	std::string out;
	for (size_t k = 0; k < d.e.size(); ++k) {
		if (d.e[k] == 0) {
			continue;
		}
		out += (out.empty() ? "" : " ") + std::string(base[k]) + (d.e[k] == 1 ? "" : "^" + std::to_string(d.e[k]));
	}
	return out;
}

std::string words(const Dim &d) {
	for (const NamedDim &n : named_dims()) {
		if (n.dim == d) {
			return std::string(n.words);
		}
	}
	return "a quantity in " + si(d);
}

bool convert(double v, std::string_view from, std::string_view to, double &out, std::string &why) {
	Unit a, b;
	if (!parse_unit(from, a, why) || !parse_unit(to, b, why)) {
		return false;
	}
	if (!(a.dim == b.dim)) {
		why = (a.text.empty() ? "a plain number" : a.text) + " to " + (b.text.empty() ? "a plain number" : b.text) + ": " + words(a.dim) + " is not " + words(b.dim);
		return false;
	}
	const double s = v * a.scale + (a.point ? a.offset : 0.0);
	out = (s - (b.point ? b.offset : 0.0)) / b.scale;
	return true;
}

// ---- the form

bool read(std::string_view json, Calculator &out, std::string &why) {
	const nlohmann::json j = nlohmann::json::parse(json, nullptr, false);
	if (j.is_discarded()) {
		why = "not JSON";
		return false;
	}
	return read_json(j, out, why, "calculator");
}

std::string write(const Calculator &calc) {
	nlohmann::json j = nlohmann::json::object();
	j["name"] = calc.name;
	j["inputs"] = nlohmann::json::array();
	for (const Input &in : calc.inputs) {
		nlohmann::json e = { { "name", in.name }, { "unit", in.unit } };
		if (in.source != Source::Typed) {
			e["source"] = source_word(in.source);
		}
		j["inputs"].push_back(e);
	}
	j["results"] = nlohmann::json::array();
	for (const Result &r : calc.results) {
		j["results"].push_back({ { "name", r.name }, { "unit", r.unit }, { "formula", r.formula } });
	}
	return j.dump();
}

const std::vector<Constant> &constants() {
	return data().constants;
}

const std::vector<Calculator> &given() {
	return data().given;
}

// ---- names

bool valid_name(std::string_view name, std::string &why) {
	if (name.empty()) {
		why = "a name is wanted";
		return false;
	}
	const std::string said = "'" + std::string(name) + "'";
	const unsigned char first = static_cast<unsigned char>(name[0]);
	if (!(ascii_letter(name[0]) || (first >= 0x80 && symbol_len(name, 0) == 0))) {
		why = said + ": a name starts with a letter";
		return false;
	}
	if (space(name.back())) {
		why = said + ": a name ends with a letter or a digit, not a space";
		return false;
	}
	for (size_t i = 0; i < name.size(); ++i) {
		const char c = name[i];
		if (std::string_view("+-*/^()=").find(c) != std::string_view::npos || symbol_len(name, i) > 0) {
			why = said + ": a name holds no + - × ÷ ^ = or brackets (a unit is apart from its name)";
			return false;
		}
		if (c == '\t' || c == '\n' || c == '\r' || (c == ' ' && i + 1 < name.size() && name[i + 1] == ' ')) {
			why = said + ": words apart by one space";
			return false;
		}
	}
	for (const Constant &k : constants()) {
		if (name == k.symbol) {
			why = said + ": the constant " + k.symbol + "'s";
			return false;
		}
	}
	for (std::string_view fn : FUNCTIONS) {
		if (name == fn) {
			why = said + ": a function's name";
			return false;
		}
	}
	if (name == "x") {
		why = said + ": x is ×";
		return false;
	}
	return true;
}

Completion complete(const Calculator &calc, int result, std::string_view typed) {
	std::vector<std::string> pool;
	for (const Input &in : calc.inputs) {
		pool.push_back(in.name);
	}
	for (int k = 0; k < result && k < static_cast<int>(calc.results.size()); ++k) {
		pool.push_back(calc.results[static_cast<size_t>(k)].name);
	}
	for (const Constant &k : constants()) {
		pool.push_back(k.symbol);
	}
	for (std::string_view fn : FUNCTIONS) {
		pool.emplace_back(fn);
	}
	const auto lower = [](std::string_view s) {
		std::string out(s);
		for (char &c : out) {
			c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
		}
		return out;
	};
	const std::vector<bool> word = word_bytes(typed);
	Completion out;
	for (size_t p = 0; p <= typed.size(); ++p) {
		const bool start = p == typed.size() ? (p == 0 || !word[p - 1]) : !space(typed[p]) && (p == 0 || !word[p - 1]) && (static_cast<unsigned char>(typed[p]) & 0xC0) != 0x80;
		if (!start) {
			continue;
		}
		const std::string part = lower(typed.substr(p));
		for (const std::string &name : pool) {
			if (lower(name).rfind(part, 0) == 0) {
				out.names.push_back(name);
			}
		}
		if (!out.names.empty()) {
			out.from = p;
			return out;
		}
	}
	out.from = typed.size();
	return out;
}

// ---- evaluation

std::vector<std::string> problems(const Calculator &calc) {
	std::vector<std::string> out;
	if (calc.name.empty()) {
		out.push_back("the calculator has no name");
	}
	std::vector<std::string> seen;
	const auto name_ok = [&](const std::string &name, const std::string &unit, const std::string &what) {
		std::string why;
		if (!valid_name(name, why)) {
			out.push_back(what + " " + why);
		} else if (std::find(seen.begin(), seen.end(), name) != seen.end()) {
			out.push_back(what + " '" + name + "': a name the calculator has already");
		}
		seen.push_back(name);
		Unit u;
		if (!parse_unit(unit, u, why)) {
			out.push_back(what + " '" + name + "': " + why);
		}
	};
	for (const Input &in : calc.inputs) {
		name_ok(in.name, in.unit, "an input");
	}
	for (const Result &r : calc.results) {
		name_ok(r.name, r.unit, "a result");
	}
	return out;
}

std::vector<Shown> evaluate(const chem::SpeciesTable &table, const Calculator &calc, const std::vector<std::optional<double>> &inputs) {
	const std::vector<std::string> wrong = problems(calc);
	std::vector<std::optional<double>> slots;
	for (size_t k = 0; k < calc.inputs.size(); ++k) {
		slots.push_back(to_si(k < inputs.size() ? inputs[k] : std::nullopt, calc.inputs[k].unit));
	}
	std::vector<Shown> out;
	for (size_t r = 0; r < calc.results.size(); ++r) {
		const Shown s = shown_of(table, calc, r, slots, wrong);
		out.push_back(s);
		slots.push_back(s.ok ? to_si(s.value, calc.results[r].unit) : std::nullopt);
	}
	return out;
}

Formula evaluate_formula(const chem::SpeciesTable &table, std::string_view formula, const std::vector<Named> &values) {
	Formula out;
	Scope scope;
	scope.table = &table;
	std::vector<std::optional<double>> slots;
	for (const Named &v : values) {
		Unit u;
		if (!valid_name(v.name, out.why) || !parse_unit(v.unit, u, out.why)) {
			return out;
		}
		scope.names.push_back(v.name);
		scope.units.push_back(u);
		slots.push_back(v.value * u.scale + (u.point ? u.offset : 0.0));
	}
	const Compiled c = compile(scope, formula);
	if (!c.ok) {
		out.why = c.why;
		return out;
	}
	out.dim = c.dim;
	out.ok = value_of(formula, c, c.root, slots, out.si, out.why);
	return out;
}

std::string check_CL1(const chem::SpeciesTable &table, const Calculator &calc, const std::vector<std::optional<double>> &inputs, const std::vector<Shown> &shown) {
	if (shown.size() != calc.results.size()) {
		return "CL1: " + std::to_string(shown.size()) + " results shown of " + std::to_string(calc.results.size());
	}
	const std::vector<std::string> wrong = problems(calc);
	std::vector<std::optional<double>> slots;
	for (size_t k = 0; k < calc.inputs.size(); ++k) {
		slots.push_back(to_si(k < inputs.size() ? inputs[k] : std::nullopt, calc.inputs[k].unit));
	}
	for (size_t r = 0; r < calc.results.size(); ++r) {
		const Result &res = calc.results[r];
		const Shown again = shown_of(table, calc, r, slots, wrong); // over the inputs and the results shown above it
		const std::string head = "CL1: " + calc.name + ": " + res.name + " (" + res.unit + ")";
		if (shown[r].ok && !again.ok) {
			return head + " shows " + number_text(shown[r].value) + " but its formula gives none: " + again.why;
		}
		if (!shown[r].ok && again.ok) {
			return head + " is refused (" + shown[r].why + ") but its formula gives " + number_text(again.value);
		}
		if (shown[r].ok) {
			const double a = shown[r].value, b = again.value;
			if (!(std::fabs(a - b) <= 1e-12 * std::max(std::fabs(a), std::fabs(b)))) {
				return head + " shows " + number_text(a) + ", its formula gives " + number_text(b);
			}
		}
		slots.push_back(shown[r].ok ? to_si(shown[r].value, res.unit) : std::nullopt);
	}
	return "";
}

} // namespace lab::calcs
