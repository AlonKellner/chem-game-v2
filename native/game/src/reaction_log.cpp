// The notebook's reaction log (Stage 1173, GAME_SPEC §13.29; lab/reaction_log.hpp).
#include "lab/reaction_log.hpp"

#include "lab/sign_cards.hpp"
#include "lab/tables.hpp"

#include "chem/species.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>

namespace lab {

namespace {

bool digit(char c) {
	return c >= '0' && c <= '9';
}

// the pieces of `s` between each `by`
std::vector<std::string_view> split(std::string_view s, std::string_view by) {
	std::vector<std::string_view> out;
	for (size_t at = 0;;) {
		const size_t next = s.find(by, at);
		out.push_back(s.substr(at, next == std::string_view::npos ? std::string_view::npos : next - at));
		if (next == std::string_view::npos) {
			return out;
		}
		at = next + by.size();
	}
}

typeset::Run text_run(std::string text, uint32_t color, bool glued = false) {
	typeset::Run r;
	r.text = std::move(text);
	r.color = color;
	r.glued = glued;
	return r;
}

} // namespace

size_t ReactionLog::see(const LabView &view, const std::string &bench) {
	size_t added = 0;
	// (Stage 1488, R-LESSON-2) what this bench keeps from view now
	const Hidden keeps = view.secret ? Hidden::All : view.products_hidden ? Hidden::Products : Hidden::None;
	const chem::SpeciesTable &table = table_of(view.table);
	for (const ItemView &v : view.items) {
		if (v.place == "cabinet" || v.place == "trash" || v.place == "outbox") {
			continue; // (on the bench only: on it, on another's mouth, under one, standing in one)
		}
		for (const ReactionSign &s : v.reactions) {
			if (!s.running || !s.whole || s.equation.empty()) {
				continue;
			}
			if (const auto was = std::find_if(rows.begin(), rows.end(), [&](const LoggedReaction &r) { return r.equation == s.equation; }); was != rows.end()) {
				was->hidden = std::min(was->hidden, keeps); // (seen where less is kept: lowered; first seen where and when it was)
				if (was->main.empty()) { // (Stage 1873: an older file's row, seen again)
					was->main = s.main;
					was->backward = s.backward;
				}
				if (was->ionic.empty()) {
					was->ionic = s.ionic;
				}
				continue;
			}
			const std::optional<double> heat = s.heat_j_mol ? std::optional<double>(std::round(*s.heat_j_mol / 10.0) * 10.0) : std::nullopt; // (to 0.01 kJ/mol)
			std::vector<int32_t> consumed, formed;
			signs::species_of(s, consumed, formed); // (Stage 1488) as its sign's panel names them
			const auto ids = [&](const std::vector<int32_t> &of) {
				std::vector<std::string> out;
				for (const int32_t sp : of) {
					if (const chem::SpeciesId id{ sp }; table.has(id)) {
						out.emplace_back(table.species(id).id);
					}
				}
				return out;
			};
			rows.push_back(LoggedReaction{ s.equation, heat, v.label.empty() ? v.id : v.label, bench, view.ticks, ids(consumed), ids(formed), keeps, s.main, s.backward, s.ionic });
			++added;
		}
	}
	return added;
}

bool ReactionLog::has(std::string_view equation) const {
	return std::any_of(rows.begin(), rows.end(), [&](const LoggedReaction &r) { return r.equation == equation; });
}

nlohmann::json log_json(const ReactionLog &log) {
	nlohmann::json out = nlohmann::json::array();
	for (const LoggedReaction &r : log.rows) {
		nlohmann::json row{ { "equation", r.equation }, { "heat_kj_mol", r.heat_j_mol ? nlohmann::json(*r.heat_j_mol / 1000.0) : nlohmann::json(nullptr) }, { "vessel", r.vessel },
			{ "bench", r.bench }, { "ticks", r.ticks } };
		// (Stage 1488) only where it has them: an older file's row is written back as it was
		if (!r.takes.empty() || !r.makes.empty()) {
			row["takes"] = r.takes;
			row["makes"] = r.makes;
		}
		if (r.hidden != Hidden::None) {
			row["hidden"] = r.hidden == Hidden::All ? "all" : "products";
		}
		if (!r.main.empty()) { // (Stage 1873)
			row["reaction"] = r.main;
			if (r.backward) {
				row["backward"] = true;
			}
		}
		if (!r.ionic.empty()) {
			row["ionic"] = r.ionic;
		}
		out.push_back(std::move(row));
	}
	return out;
}

std::optional<Hidden> reaction_shown_as(const ReactionLog &log, std::string_view reaction, const std::set<std::string> &done) {
	std::optional<Hidden> least;
	for (const LoggedReaction &r : log.rows) {
		if (!reaction.empty() && r.main == reaction) {
			least = std::min(least.value_or(Hidden::All), shown_as(r, done));
		}
	}
	return least;
}

bool log_from_json(const nlohmann::json &rows, ReactionLog &out, std::string &why) {
	why = "progress's \"reactions\" is a list of {\"equation\", \"heat_kj_mol\", \"vessel\", \"bench\", \"ticks\"}";
	if (!rows.is_array()) {
		return false;
	}
	ReactionLog log;
	for (const nlohmann::json &r : rows) {
		if (!r.is_object() || !r.contains("equation") || !r.at("equation").is_string() || r.at("equation").get<std::string>().empty()) {
			return false;
		}
		LoggedReaction row;
		row.equation = respelt_equation(builtin_table(), r.at("equation").get<std::string>()); // (Stage 1633) as the table spells it now: an old row is the same reaction (by the built-in table: a lab of a loaded table set spells its signs by its own, so its rows may differ from a loaded file's; nothing goes wrong today: a model patches only numbers, so every formula stays)
		if (r.contains("heat_kj_mol") && r.at("heat_kj_mol").is_number()) {
			row.heat_j_mol = std::round(r.at("heat_kj_mol").get<double>() * 100.0) * 10.0; // (to 0.01 kJ/mol, as logged: written back the same)
		} else if (r.contains("heat_kj_mol") && !r.at("heat_kj_mol").is_null()) {
			return false;
		}
		const auto text = [&](const char *key, std::string &to) {
			if (!r.contains(key)) {
				return true;
			}
			if (!r.at(key).is_string()) {
				return false;
			}
			to = r.at(key).get<std::string>();
			return true;
		};
		if (!text("vessel", row.vessel) || !text("bench", row.bench) || !text("reaction", row.main) || !text("ionic", row.ionic)) {
			return false;
		}
		row.ionic = row.ionic.empty() ? row.ionic : respelt_equation(builtin_table(), row.ionic);
		if (r.contains("backward")) { // (Stage 1873)
			if (!r.at("backward").is_boolean()) {
				return false;
			}
			row.backward = r.at("backward").get<bool>();
		}
		if (r.contains("ticks")) {
			if (!r.at("ticks").is_number_integer()) {
				return false;
			}
			row.ticks = r.at("ticks").get<int64_t>();
		}
		// (Stage 1488) what it takes and makes, species' ids; what its bench kept from view
		const auto ids = [&](const char *key, std::vector<std::string> &to) {
			if (!r.contains(key)) {
				return true;
			}
			const nlohmann::json &list = r.at(key);
			if (!list.is_array() || !std::all_of(list.begin(), list.end(), [](const nlohmann::json &v) { return v.is_string() && !v.get<std::string>().empty(); })) {
				return false;
			}
			to = list.get<std::vector<std::string>>();
			return true;
		};
		if (!ids("takes", row.takes) || !ids("makes", row.makes)) {
			why = "a row's \"takes\" and \"makes\" are lists of species' ids";
			return false;
		}
		if (r.contains("hidden")) {
			const nlohmann::json &h = r.at("hidden");
			if (h == "all") {
				row.hidden = Hidden::All;
			} else if (h == "products") {
				row.hidden = Hidden::Products;
			} else {
				why = "a row's \"hidden\" is \"products\" or \"all\"";
				return false;
			}
		}
		if (const auto was = std::find_if(log.rows.begin(), log.rows.end(), [&](const LoggedReaction &x) { return x.equation == row.equation; }); was == log.rows.end()) {
			log.rows.push_back(std::move(row));
		} else {
			was->hidden = std::min(was->hidden, row.hidden); // (an old and a new spelling of one reaction: one row, the less kept)
		}
	}
	out = std::move(log);
	why.clear();
	return true;
}

std::string table_formula(std::string_view written, const chem::SpeciesTable &table) {
	if (written.empty() || (written.back() != '+' && written.back() != '-')) {
		return std::string(written);
	}
	// each of the table's ions' written forms, to its table formula (made once a table: a row is laid each frame)
	struct Known {
		const chem::SpeciesTable *table = nullptr;
		uint64_t serial = 0;
		std::map<std::string, std::string, std::less<>> forms;
	};
	thread_local Known cache;
	if (cache.table != &table || cache.serial != table.serial()) {
		cache = Known{ &table, table.serial(), {} };
		for (const chem::SpeciesDef &d : table.all_species()) {
			cache.forms.emplace(chem::written(d.formula), d.formula);
		}
	}
	const auto &known = cache.forms;
	if (const auto found = known.find(written); found != known.end()) {
		return found->second;
	}
	const char sign = written.back();
	std::string_view body = written.substr(0, written.size() - 1);
	// "SO4 2-": its size after a space (the formula ended in a count); else the digits before its sign ("Ca2+"), none 1
	std::string_view size;
	if (const size_t space = body.rfind(' '); space != std::string_view::npos) {
		size = body.substr(space + 1);
		body = body.substr(0, space);
	} else {
		size_t at = body.size();
		while (at > 0 && digit(body[at - 1])) {
			--at;
		}
		size = body.substr(at);
		body = body.substr(0, at);
	}
	return std::string(body) + sign + (size.empty() ? std::string("1") : std::string(size));
}

std::vector<typeset::Run> equation_runs(std::string_view equation, uint32_t color, const chem::SpeciesTable &table) {
	std::vector<typeset::Run> out;
	const std::vector<std::string_view> sides = split(equation, " -> ");
	for (size_t s = 0; s < sides.size(); ++s) {
		if (s > 0) {
			out.push_back(text_run(" ", color));
			typeset::Run arrow;
			arrow.mark = typeset::Mark::Arrow;
			arrow.color = color;
			out.push_back(arrow);
			out.push_back(text_run(" ", color));
		}
		const std::vector<std::string_view> terms = split(sides[s], " + ");
		for (size_t k = 0; k < terms.size(); ++k) {
			if (k > 0) {
				out.push_back(text_run(" + ", color));
			}
			std::string_view term = terms[k];
			// its phase: "(s)", "(l)", "(g)", "(aq)" at its end
			std::string_view phase;
			if (const size_t open = term.rfind('('); open != std::string_view::npos && term.back() == ')') {
				const std::string_view p = term.substr(open);
				if (p == "(s)" || p == "(l)" || p == "(g)" || p == "(aq)") {
					phase = p;
					term = term.substr(0, open);
				}
			}
			// its coefficient: a number and a space before a formula
			std::string_view coefficient;
			if (const size_t space = term.find(' '); space != std::string_view::npos && space > 0 && space + 1 < term.size()) {
				const std::string_view first = term.substr(0, space);
				const char next = term[space + 1];
				if (std::all_of(first.begin(), first.end(), [](char c) { return digit(c) || c == '.'; }) && ((next >= 'A' && next <= 'Z') || next == '(' || next == '[')) {
					coefficient = first;
					term = term.substr(space + 1);
				}
			}
			if (!coefficient.empty()) {
				out.push_back(text_run(std::string(coefficient), color));
			}
			std::vector<typeset::Run> f = typeset::formula_runs(table_formula(term, table), color, 0);
			if (!f.empty() && !coefficient.empty()) {
				f.front().glued = true; // (a coefficient is never parted from its formula)
				f.front().gap_em = 0.25f;
			}
			out.insert(out.end(), f.begin(), f.end());
			if (!phase.empty()) {
				out.push_back(text_run(std::string(phase), color, true));
			}
		}
	}
	return out;
}

std::string heat_said(const LoggedReaction &row) {
	if (!row.heat_j_mol) {
		return "not known";
	}
	char text[48];
	const double kj = *row.heat_j_mol * 1e-3;
	std::snprintf(text, sizeof text, "%.1f kJ/mol", std::fabs(kj));
	return (kj < 0.0 && std::fabs(kj) >= 0.05 ? std::string("\u2212") : std::string()) + text;
}

// (Stage 1514, §13.29) as its bench let it be seen, until that bench is solved (the free lab never is)
Hidden shown_as(const LoggedReaction &row, const std::set<std::string> &done) {
	return row.hidden != Hidden::None && !row.bench.empty() && done.count(row.bench) > 0 ? Hidden::None : row.hidden;
}

} // namespace lab

namespace lab {

// ---- (Stage 1488, GAME_SPEC §13.28) the reactions seen, on a substance's page (docs/TDD_1488_REACTIONS_SEEN.md)

namespace {

// a term of an equation: its formula as written and its phase ("(s)", "(aq)"; "" none)
struct Term {
	std::string_view formula, phase;
	int n = 1; // its coefficient, where it is a whole number (a logged row's is)
};

// an equation's terms, each side's in its order (as equation_runs reads them: a phase at a term's end, a coefficient
// and a space before its formula)
void terms_of(std::string_view equation, std::vector<Term> &left, std::vector<Term> &right) {
	left.clear();
	right.clear();
	const std::vector<std::string_view> sides = split(equation, " -> ");
	for (size_t s = 0; s < sides.size() && s < 2; ++s) {
		for (std::string_view term : split(sides[s], " + ")) {
			Term t;
			if (const size_t open = term.rfind('('); open != std::string_view::npos && !term.empty() && term.back() == ')') {
				const std::string_view p = term.substr(open);
				if (p == "(s)" || p == "(l)" || p == "(g)" || p == "(aq)") {
					t.phase = p;
					term = term.substr(0, open);
				}
			}
			if (const size_t space = term.find(' '); space != std::string_view::npos && space > 0 && space + 1 < term.size()) {
				const std::string_view first = term.substr(0, space);
				if (std::all_of(first.begin(), first.end(), [](char c) { return digit(c) || c == '.'; })) {
					t.n = std::atoi(std::string(first).c_str());
					term = term.substr(space + 1);
				}
			}
			t.formula = term;
			(s == 0 ? left : right).push_back(t);
		}
	}
}

chem::Phase phase_of(std::string_view p) {
	return p == "(l)" ? chem::Phase::Liquid : p == "(g)" ? chem::Phase::Gas : p == "(aq)" ? chem::Phase::Aqueous : chem::Phase::Solid;
}

bool holds(const std::vector<std::string> &ids, std::string_view species) {
	return std::find(ids.begin(), ids.end(), species) != ids.end();
}

} // namespace

void species_in(const LoggedReaction &row, const chem::SpeciesTable &table, std::vector<std::string> &takes, std::vector<std::string> &makes) {
	if (!row.takes.empty() || !row.makes.empty()) {
		takes = row.takes;
		makes = row.makes;
		return;
	}
	// a row of an older file: each term read back to the table's species of its formula and phase (a retired formula unit,
	// "CaCl2(aq)", is its ions: a spectator among them, so it is left out)
	takes.clear();
	makes.clear();
	std::vector<Term> left, right;
	terms_of(row.equation, left, right);
	const auto read = [&](const std::vector<Term> &terms, std::vector<std::string> &to) {
		for (const Term &t : terms) {
			const std::string formula = table_formula(t.formula, table);
			for (const chem::SpeciesDef &d : table.all_species()) {
				if (!d.retired && !d.wall && d.formula == formula && (t.phase.empty() || d.phase == phase_of(t.phase)) && !holds(to, d.id)) {
					to.emplace_back(d.id);
					break;
				}
			}
		}
	};
	read(left, takes);
	read(right, makes);
}

std::vector<std::pair<std::string, int>> terms_in(const LoggedReaction &row, const chem::SpeciesTable &table) {
	std::vector<Term> sides[2];
	terms_of(row.ionic, sides[0], sides[1]);
	std::vector<std::pair<std::string, int>> out;
	for (int side = 0; side < 2; ++side) {
		if (sides[side].empty()) {
			return {};
		}
		for (const Term &t : sides[side]) {
			const std::string formula = table_formula(t.formula, table);
			const auto &all = table.all_species();
			const auto of = std::find_if(all.begin(), all.end(), [&](const chem::SpeciesDef &d) { return !d.retired && !d.wall && d.formula == formula && d.phase == phase_of(t.phase); });
			if (of == all.end() || t.n <= 0 || std::any_of(out.begin(), out.end(), [&](const auto &o) { return o.first == of->id; })) {
				return {};
			}
			out.emplace_back(of->id, side == 0 ? -t.n : t.n);
		}
	}
	return out;
}

std::vector<size_t> seen_with(const ReactionLog &log, std::string_view species, const std::set<std::string> &done, const chem::SpeciesTable &table) {
	std::vector<size_t> out;
	std::vector<std::string> takes, makes;
	for (size_t n = log.rows.size(); n-- > 0;) { // (the newest first)
		const Hidden shown = shown_as(log.rows[n], done);
		if (shown == Hidden::All) {
			continue; // (R-LESSON-2: a secret bench's, on no page)
		}
		species_in(log.rows[n], table, takes, makes);
		if (holds(takes, species) || (shown == Hidden::None && holds(makes, species))) {
			out.push_back(n);
		}
	}
	return out;
}

std::string check_PG2(const ReactionLog &log, std::string_view species, std::span<const size_t> listed, const std::set<std::string> &done, const chem::SpeciesTable &table) {
	const std::string page = "PG2: " + std::string(species) + "'s page ";
	std::vector<std::string> takes, makes;
	std::set<size_t> seen;
	for (size_t i = 0; i < listed.size(); ++i) {
		const size_t n = listed[i];
		if (n >= log.rows.size()) {
			return page + "lists row " + std::to_string(n) + ", which the log (" + std::to_string(log.rows.size()) + " rows) has not";
		}
		if (!seen.insert(n).second) {
			return page + "lists row " + std::to_string(n) + " twice";
		}
		if (i > 0 && listed[i - 1] < n) {
			return page + "lists row " + std::to_string(n) + " after the older row " + std::to_string(listed[i - 1]) + ": the newest first";
		}
		const LoggedReaction &r = log.rows[n];
		species_in(r, table, takes, makes);
		const bool taken = holds(takes, species), made = holds(makes, species);
		if (!taken && !made) {
			return page + "lists \"" + r.equation + "\", which neither takes nor makes it";
		}
		const Hidden shown = shown_as(r, done);
		if (shown == Hidden::All) {
			return page + "lists \"" + r.equation + "\", seen on the secret bench \"" + r.bench + "\" not yet solved";
		}
		if (shown == Hidden::Products && !taken) {
			return page + "lists \"" + r.equation + "\", whose bench \"" + r.bench + "\" hides what it makes, on the page of what it makes";
		}
	}
	for (size_t n = 0; n < log.rows.size(); ++n) {
		if (seen.count(n) > 0) {
			continue;
		}
		const LoggedReaction &r = log.rows[n];
		const Hidden shown = shown_as(r, done);
		species_in(r, table, takes, makes);
		if (shown != Hidden::All && (holds(takes, species) || (shown == Hidden::None && holds(makes, species)))) {
			return page + "leaves out \"" + r.equation + "\" (row " + std::to_string(n) + "), which " + (holds(takes, species) ? "takes" : "makes") + " it";
		}
	}
	return {};
}

std::string check_LG1(std::span<const float> series, double frame_s) {
	const double most = LG1_MOST_PX_S * frame_s + 0.01;
	for (size_t k = 0; k < series.size(); ++k) {
		if (!std::isfinite(series[k])) {
			return "LG1: frame " + std::to_string(k) + ": a row's height or top is not a number";
		}
		if (k > 0 && std::fabs(static_cast<double>(series[k]) - static_cast<double>(series[k - 1])) > most) {
			char at[160];
			std::snprintf(at, sizeof at, "LG1: frame %zu: a row moved %.2f to %.2f px in one frame (most %.2f)", k, static_cast<double>(series[k - 1]), static_cast<double>(series[k]), most);
			return at;
		}
	}
	return {};
}

} // namespace lab
