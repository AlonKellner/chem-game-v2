// chem_tool calc (Stage 1432, GAME_SPEC §13.34): a calculator in the one JSON form (a file's, or one the game gives),
// evaluated over values set by name, each result in its stated unit and held by CA1; or a formula alone
#include "lab/calculators.hpp"
#include "lab/tables.hpp"

#include <nlohmann/json.hpp>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace {

int usage() {
	std::fprintf(stderr, "usage: chem_tool calc --file FILE [--calc NAME] [--set 'NAME=VALUE UNIT']...\n"
						 "       chem_tool calc --given [NAME] [--set 'NAME=VALUE UNIT']...\n"
						 "       chem_tool calc --formula TEXT [--set 'NAME=VALUE UNIT']... [--unit UNIT]\n"
						 "  a calculator (a file's: one calculator, or {\"calculators\": [...]}; or one the game gives, all listed where none is named)\n"
						 "  evaluated over the inputs set (a value in its unit, converted to the input's), each result in its unit and held by CA1;\n"
						 "  exit 1 where a result is refused; or a formula alone over the values set, in UNIT (SI where none)\n");
	return 2;
}

struct Set {
	std::string name;
	double value = 0.0;
	std::string unit;
};

bool parse_set(const char *text, Set &out, std::string &why) {
	const std::string s = text;
	const size_t eq = s.find('=');
	if (eq == std::string::npos) {
		why = "--set " + s + ": NAME=VALUE UNIT";
		return false;
	}
	const auto trim = [](std::string t) {
		while (!t.empty() && t.back() == ' ') {
			t.pop_back();
		}
		while (!t.empty() && t.front() == ' ') {
			t.erase(t.begin());
		}
		return t;
	};
	out.name = trim(s.substr(0, eq));
	const std::string rest = trim(s.substr(eq + 1));
	char *end = nullptr;
	out.value = std::strtod(rest.c_str(), &end);
	if (end == rest.c_str()) {
		why = "--set " + s + ": no number after the '='";
		return false;
	}
	out.unit = trim(std::string(end));
	return true;
}

bool read_file(const char *path, std::string &text) {
	std::ifstream in(path, std::ios::binary);
	if (!in) {
		return false;
	}
	std::ostringstream o;
	o << in.rdbuf();
	text = o.str();
	return true;
}

} // namespace

int calc(int argc, char **argv) {
	using namespace lab::calcs;
	const char *file = nullptr, *name = nullptr, *formula = nullptr, *unit = nullptr;
	bool given_ = false;
	std::vector<Set> sets;
	for (int i = 0; i < argc; ++i) {
		const bool has = i + 1 < argc;
		std::string why;
		if (std::strcmp(argv[i], "--file") == 0 && has) {
			file = argv[++i];
		} else if (std::strcmp(argv[i], "--calc") == 0 && has) {
			name = argv[++i];
		} else if (std::strcmp(argv[i], "--given") == 0) {
			given_ = true;
			if (has && argv[i + 1][0] != '-') {
				name = argv[++i];
			}
		} else if (std::strcmp(argv[i], "--formula") == 0 && has) {
			formula = argv[++i];
		} else if (std::strcmp(argv[i], "--unit") == 0 && has) {
			unit = argv[++i];
		} else if (std::strcmp(argv[i], "--set") == 0 && has) {
			Set s;
			if (!parse_set(argv[++i], s, why)) {
				std::fprintf(stderr, "chem_tool calc: %s\n", why.c_str());
				return 2;
			}
			sets.push_back(s);
		} else {
			return usage();
		}
	}
	const chem::SpeciesTable &table = *lab::builtin_tables().species;
	if (formula != nullptr) {
		std::vector<Named> values;
		for (const Set &s : sets) {
			values.push_back({ s.name, s.value, s.unit });
		}
		const Formula f = evaluate_formula(table, formula, values);
		nlohmann::json out = { { "formula", formula } };
		if (!f.ok) {
			out["why"] = f.why;
			std::printf("%s\n", out.dump(1, '\t').c_str());
			return 1;
		}
		out["dimension"] = words(f.dim);
		double v = f.si;
		std::string why;
		if (unit != nullptr && !convert(f.si, si(f.dim), unit, v, why)) {
			out["why"] = why;
			std::printf("%s\n", out.dump(1, '\t').c_str());
			return 1;
		}
		out["value"] = v;
		out["unit"] = unit != nullptr ? std::string(unit) : si(f.dim);
		std::printf("%s\n", out.dump(1, '\t').c_str());
		return 0;
	}
	std::vector<Calculator> pool;
	if (file != nullptr) {
		std::string text, why;
		if (!read_file(file, text)) {
			std::fprintf(stderr, "chem_tool calc: cannot read %s\n", file);
			return 2;
		}
		const nlohmann::json j = nlohmann::json::parse(text, nullptr, false);
		if (j.is_object() && j.contains("calculators")) {
			for (const nlohmann::json &e : j.at("calculators")) {
				Calculator c;
				if (!read(e.dump(), c, why)) {
					std::fprintf(stderr, "chem_tool calc: %s: %s\n", file, why.c_str());
					return 2;
				}
				pool.push_back(c);
			}
		} else {
			Calculator c;
			if (!read(text, c, why)) {
				std::fprintf(stderr, "chem_tool calc: %s: %s\n", file, why.c_str());
				return 2;
			}
			pool.push_back(c);
		}
	} else if (given_) {
		pool = given();
		if (name == nullptr) {
			for (const Calculator &c : pool) {
				std::printf("%s\n", write(c).c_str());
			}
			return 0;
		}
	} else {
		return usage();
	}
	const Calculator *chosen = pool.empty() ? nullptr : &pool.front();
	if (name != nullptr) {
		chosen = nullptr;
		for (const Calculator &c : pool) {
			chosen = c.name == name ? &c : chosen;
		}
	}
	if (chosen == nullptr) {
		std::fprintf(stderr, "chem_tool calc: no calculator %s\n", name != nullptr ? name : "");
		return 2;
	}
	const Calculator &c = *chosen;
	std::vector<std::optional<double>> inputs(c.inputs.size());
	for (const Set &s : sets) {
		size_t k = 0;
		while (k < c.inputs.size() && c.inputs[k].name != s.name) {
			++k;
		}
		if (k == c.inputs.size()) {
			std::fprintf(stderr, "chem_tool calc: %s has no input %s\n", c.name.c_str(), s.name.c_str());
			return 2;
		}
		double v = s.value;
		std::string why;
		if (!s.unit.empty() && !convert(s.value, s.unit, c.inputs[k].unit, v, why)) {
			std::fprintf(stderr, "chem_tool calc: %s: %s\n", s.name.c_str(), why.c_str());
			return 2;
		}
		inputs[k] = v;
	}
	for (const std::string &p : problems(c)) {
		std::fprintf(stderr, "chem_tool calc: %s\n", p.c_str());
	}
	const std::vector<Shown> shown = evaluate(table, c, inputs);
	nlohmann::json out = { { "name", c.name }, { "results", nlohmann::json::array() } };
	bool all = true;
	for (size_t r = 0; r < shown.size(); ++r) {
		nlohmann::json e = { { "name", c.results[r].name }, { "unit", c.results[r].unit } };
		if (shown[r].ok) {
			e["value"] = shown[r].value;
		} else {
			e["why"] = shown[r].why;
			all = false;
		}
		out["results"].push_back(e);
	}
	const std::string ca1 = check_CA1(table, c, inputs, shown);
	out["CA1"] = ca1.empty() ? "holds" : ca1;
	std::printf("%s\n", out.dump(1, '\t').c_str());
	return !ca1.empty() ? 3 : all ? 0 : 1;
}
