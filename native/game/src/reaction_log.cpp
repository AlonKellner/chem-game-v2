// The notebook's reaction log (Stage 1173, GAME_SPEC §13.29; lab/reaction_log.hpp).
#include "lab/reaction_log.hpp"

#include "chem/species.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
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
	// (Stage 1514, R-LESSON-2) what this bench keeps from view now
	const Hidden keeps = view.secret ? Hidden::All : view.products_hidden ? Hidden::Products : Hidden::None;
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
				continue;
			}
			const std::optional<double> heat = s.heat_j_mol ? std::optional<double>(std::round(*s.heat_j_mol / 10.0) * 10.0) : std::nullopt; // (to 0.01 kJ/mol)
			rows.push_back(LoggedReaction{ s.equation, heat, v.label.empty() ? v.id : v.label, bench, view.ticks, keeps });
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
		if (r.hidden != Hidden::None) { // (Stage 1514) only where it applies: an older file's row is written back as it was
			row["hidden"] = r.hidden == Hidden::All ? "all" : "products";
		}
		out.push_back(std::move(row));
	}
	return out;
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
		row.equation = r.at("equation").get<std::string>();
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
		if (!text("vessel", row.vessel) || !text("bench", row.bench)) {
			return false;
		}
		if (r.contains("ticks")) {
			if (!r.at("ticks").is_number_integer()) {
				return false;
			}
			row.ticks = r.at("ticks").get<int64_t>();
		}
		if (r.contains("hidden")) { // (Stage 1514) what its bench kept from view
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
		if (!log.has(row.equation)) {
			log.rows.push_back(std::move(row));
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
