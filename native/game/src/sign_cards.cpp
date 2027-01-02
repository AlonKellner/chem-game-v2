// Reaction signs on the screen (Stage 1367, GAME_SPEC §13.24): lab/sign_cards.hpp.
#include "lab/sign_cards.hpp"

#include "lab/reaction_names.hpp"

#include "chem/species.hpp"
#include "lab/atom_tints.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>

namespace lab::signs {

namespace {

typeset::Run run(std::string text, uint32_t color, typeset::Face face = typeset::Face::Regular, bool glued = false, float gap_em = 0.0f) {
	typeset::Run r;
	r.text = std::move(text);
	r.color = color;
	r.face = face;
	r.glued = glued;
	r.gap_em = gap_em;
	return r;
}

bool digit(char c) {
	return c >= '0' && c <= '9';
}

// an equation's two sides, each its terms as written ("2 HCl(aq)")
void sides_of(std::string_view equation, std::vector<std::string_view> &left, std::vector<std::string_view> &right) {
	const size_t arrow = equation.find(" -> ");
	const auto terms = [](std::string_view side, std::vector<std::string_view> &out) {
		while (!side.empty()) {
			const size_t plus = side.find(" + ");
			out.push_back(side.substr(0, plus));
			side = plus == std::string_view::npos ? std::string_view() : side.substr(plus + 3);
		}
	};
	terms(equation.substr(0, arrow), left);
	if (arrow != std::string_view::npos) {
		terms(equation.substr(arrow + 4), right);
	}
}

std::string watts_said(double w) {
	char at[48];
	const double a = std::fabs(w);
	std::snprintf(at, sizeof at, a >= 10.0 ? "%.0f W" : a >= 1.0 ? "%.1f W" : "%.2g W", a);
	return at;
}

} // namespace

Heat heat_of(const ReactionSign &s) {
	if (!s.heat_j_mol) {
		return Heat::Unknown;
	}
	return *s.heat_j_mol < 0.0 ? Heat::Gives : Heat::Takes;
}

std::string key_of(const ReactionSign &s) {
	std::string out;
	for (const std::string &r : s.reactions) {
		out += (out.empty() ? "" : ",") + r;
	}
	return out.empty() ? s.equation : out;
}

float toward(float share, bool up, double dt, double fade_s) {
	const double moved = std::max(0.0, dt) / fade_s;
	return static_cast<float>(std::clamp(static_cast<double>(share) + (up ? moved : -moved), 0.0, 1.0));
}

std::string check_RS2(std::span<const float> shares, double frame_s) {
	const double most = frame_s / HAND_FADE_S + 0.01;
	for (size_t k = 0; k < shares.size(); ++k) {
		char at[160];
		if (!(shares[k] >= 0.0f && shares[k] <= 1.0f)) {
			std::snprintf(at, sizeof at, "RS2: frame %zu: a sign's share %g is not within 0 and 1", k, static_cast<double>(shares[k]));
			return at;
		}
		const double before = k > 0 ? static_cast<double>(shares[k - 1]) : 0.0; // (a sign comes from nothing)
		if (std::fabs(static_cast<double>(shares[k]) - before) > most) {
			std::snprintf(at, sizeof at, "RS2: frame %zu: a sign's share moved %.3f to %.3f in one frame (most %.3f)", k, before, static_cast<double>(shares[k]), most);
			return at;
		}
	}
	return {};
}

void Named::follow(const ReactionSign &s, double now) {
	if (main == s.main && backward == s.backward) {
		return;
	}
	if (main.empty() || now - since >= NAME_HOLD_S) {
		main = s.main;
		backward = s.backward;
		since = now;
	}
}

std::string label_of(const ReactionSign &s, bool products_hidden, bool secret) {
	if (secret) {
		return std::string(SECRET_WORDS); // (R-LESSON-2) nothing it takes or makes named
	}
	const ReactionWay named = name_of(s, products_hidden); // (Stage 1867)
	const std::string first = named.name.empty() ? std::string() : named.name + ": ";
	if (!products_hidden) {
		return first + s.equation;
	}
	const size_t arrow = s.equation.find(" -> ");
	return first + s.equation.substr(0, arrow) + " -> products to find out";
}

std::string value_of(const ReactionSign &s) {
	switch (heat_of(s)) {
	case Heat::Gives:
		return "gives heat" + (s.watts ? ", " + watts_said(*s.watts) + " now" : std::string());
	case Heat::Takes:
		return "takes heat" + (s.watts ? ", " + watts_said(*s.watts) + " now" : std::string());
	case Heat::Unknown:
		break;
	}
	return "not known";
}

std::string heat_said(const ReactionSign &s) {
	if (!s.heat_j_mol) {
		return "not known";
	}
	char at[48];
	const double kj = *s.heat_j_mol / 1000.0;
	std::snprintf(at, sizeof at, "%.1f kJ/mol", std::fabs(kj));
	std::string out = (kj < 0.0 && std::fabs(kj) >= 0.05 ? std::string("\u2212") : std::string()) + at;
	return out + ", " + value_of(s);
}

double used_g_s(const ReactionSign &s, const chem::SpeciesTable &table) {
	double g = 0.0;
	for (const ReactionSign::Change &c : s.changes) {
		if (const chem::SpeciesId id{ c.species }; c.mol_s < 0.0 && table.has(id)) {
			g -= c.mol_s * static_cast<double>(table.molar_mass_ug(id)) * 1e-6;
		}
	}
	return g;
}

std::string rate_said(double g_s) {
	static const struct {
		double g;
		const char *unit;
	} UNITS[] = { { 1e3, "kg/s" }, { 1.0, "g/s" }, { 1e-3, "mg/s" }, { 1e-6, "\u00b5g/s" }, { 1e-9, "ng/s" }, { 1e-12, "pg/s" } };
	if (!(g_s > 0.0)) {
		return "0 g/s";
	}
	for (const auto &u : UNITS) {
		const double x = g_s / u.g;
		if (x >= 0.9995 || u.g == 1e-12) { // (999.5 of a unit is said as 1 of the next)
			char at[48];
			std::snprintf(at, sizeof at, x >= 99.95 ? "%.0f %s" : x >= 9.995 ? "%.1f %s" : "%.2f %s", x, u.unit);
			return at;
		}
	}
	return "0 g/s";
}

std::string table_formula(std::string_view written, const chem::SpeciesTable &table) {
	if (written.empty() || (written.back() != '+' && written.back() != '-')) {
		return std::string(written);
	}
	// each of the table's ions' written forms, to its formula (made once a table: a panel is laid each frame)
	struct Known {
		const chem::SpeciesTable *table = nullptr;
		uint64_t serial = 0;
		std::map<std::string, std::string, std::less<>> forms;
	};
	thread_local Known cache;
	if (cache.table != &table || cache.serial != table.serial()) {
		cache = Known{ &table, table.serial(), {} };
		for (const chem::SpeciesDef &d : table.all_species()) {
			cache.forms.emplace(chem::written(d.formula), std::string(d.formula));
		}
	}
	if (const auto found = cache.forms.find(written); found != cache.forms.end()) {
		return found->second;
	}
	const char sign = written.back();
	std::string_view body = written.substr(0, written.size() - 1), size;
	if (const size_t space = body.rfind(' '); space != std::string_view::npos) { // "SO4 2-": its size after a space
		size = body.substr(space + 1);
		body = body.substr(0, space);
	} else { // "Ca2+": the digits before its sign, none 1
		size_t at = body.size();
		while (at > 0 && digit(body[at - 1])) {
			--at;
		}
		size = body.substr(at);
		body = body.substr(0, at);
	}
	return std::string(body) + sign + (size.empty() ? std::string("1") : std::string(size));
}

std::vector<typeset::Run> equation_runs(std::string_view equation, bool products_hidden, uint32_t color, const chem::SpeciesTable &table) {
	std::vector<std::string_view> left, right;
	sides_of(equation, left, right);
	std::vector<typeset::Run> out;
	const auto side = [&](const std::vector<std::string_view> &terms) {
		for (size_t k = 0; k < terms.size(); ++k) {
			std::string_view term = terms[k];
			if (k > 0) {
				out.push_back(run(" + ", color));
			}
			std::string_view coefficient;
			if (const size_t space = term.find(' '); space != std::string_view::npos && digit(term[0])) { // ("SO4 2-" begins with a letter)
				coefficient = term.substr(0, space);
				term = term.substr(space + 1);
			}
			std::string_view phase;
			if (const size_t open = term.rfind('('); open != std::string_view::npos && term.back() == ')' && open > 0) {
				const std::string_view p = term.substr(open);
				if (p == "(s)" || p == "(l)" || p == "(g)" || p == "(aq)") {
					phase = p;
					term = term.substr(0, open);
				}
			}
			if (!coefficient.empty()) {
				out.push_back(run(std::string(coefficient), color));
			}
			std::vector<typeset::Run> f = typeset::formula_runs(table_formula(term, table), color, 0);
			if (!f.empty() && !coefficient.empty()) {
				f.front().glued = true; // (a coefficient is never parted from its formula)
				f.front().gap_em = 0.25f;
			}
			out.insert(out.end(), f.begin(), f.end());
			if (!phase.empty()) {
				out.push_back(run(std::string(phase), cards::DIM, typeset::Face::Regular, true));
			}
		}
	};
	side(left);
	out.push_back(run(" -> ", color)); // (Stage 1173's drawn arrow replaces it once it is on main)
	if (products_hidden) {
		out.push_back(run("?", cards::ACCENT, typeset::Face::Bold));
	} else {
		side(right);
	}
	return out;
}

void species_of(const ReactionSign &s, std::vector<int32_t> &consumed, std::vector<int32_t> &formed) {
	consumed.clear();
	formed.clear();
	double largest = 0.0;
	for (const ReactionSign::Change &c : s.changes) {
		largest = std::max(largest, std::fabs(c.mol_s));
	}
	std::vector<ReactionSign::Change> shown;
	for (const ReactionSign::Change &c : s.changes) {
		if (c.species >= 0 && largest > 0.0 && std::fabs(c.mol_s) >= ReactionSign::SHOWN_SHARE * largest) {
			shown.push_back(c);
		}
	}
	std::stable_sort(shown.begin(), shown.end(), [](const ReactionSign::Change &a, const ReactionSign::Change &b) { return std::fabs(a.mol_s) > std::fabs(b.mol_s); });
	for (const ReactionSign::Change &c : shown) {
		(c.mol_s < 0.0 ? consumed : formed).push_back(c.species);
	}
}

bool content_of(const ReactionSign &s, std::string_view where, bool running, bool products_hidden, const chem::SpeciesTable &table, cards::Content &out,
	bool secret) {
	out = cards::Content{};
	if (s.equation.empty()) {
		return false;
	}
	out.over.push_back(cards::Line{ { run("reaction in " + std::string(where) + (running ? " \u00b7 running" : " \u00b7 stopped"), cards::DIM) }, 13.0f });
	if (secret) { // (R-LESSON-2) a secret bench not yet solved: that a process runs, and its heat; no equation, no names
		const std::string_view words = SECRET_WORDS;
		const size_t colon = words.find(':');
		out.over.push_back(cards::Line{ { run(std::string(words.substr(0, colon + 1)), cards::INK), run(std::string(words.substr(colon + 2)), cards::ACCENT, typeset::Face::Regular, false, 0.25f) }, 18.0f });
		out.over.push_back(cards::Line{ { run("heat", cards::DIM), run(heat_said(s), cards::INK, typeset::Face::Regular, false, 0.6f) }, 15.0f });
		out.label = label_of(s, products_hidden, true);
		out.said = value_of(s);
		return true;
	}
	if (const ReactionWay named = name_of(s, products_hidden); !named.name.empty()) { // (Stage 1867)
		out.over.push_back(cards::Line{ { run(named.name, cards::INK, typeset::Face::Bold), run(named.term, cards::DIM, typeset::Face::Regular, false, 0.6f) }, 18.0f });
	}
	out.over.push_back(cards::Line{ equation_runs(s.equation, products_hidden, cards::INK, table), 18.0f });
	if (!products_hidden) { // (Stage 1846) where its atoms came from would tell what is hidden
		atoms::tint(out.over.back().runs, s.equation, table);
	}
	std::vector<int32_t> consumed, formed;
	species_of(s, consumed, formed);
	typeset::Inks inks;
	inks.text = cards::INK;
	inks.name = cards::ACCENT;
	inks.formula = cards::FORMULA;
	const auto names = [&](const char *head, const std::vector<int32_t> &of, bool hidden) {
		cards::Line line{ { run(head, cards::DIM) }, 15.0f };
		if (hidden) {
			line.runs.push_back(run("?", cards::ACCENT, typeset::Face::Bold, false, 0.6f));
			line.runs.push_back(run("  to find out", cards::DIM));
		} else {
			std::string marked;
			for (const int32_t sp : of) {
				const chem::SpeciesId id{ sp };
				if (table.has(id)) {
					marked += (marked.empty() ? "" : ", ") + std::string("{name:") + std::string(table.species(id).id) + "}";
				}
			}
			std::vector<typeset::Run> r = typeset::markup(marked.empty() ? std::string_view("none") : std::string_view(marked), table, inks);
			if (!r.empty()) {
				r.front().gap_em = 0.6f;
			}
			line.runs.insert(line.runs.end(), r.begin(), r.end());
		}
		out.over.push_back(std::move(line));
	};
	names("from", consumed, false);
	names("makes", formed, products_hidden);
	out.over.push_back(cards::Line{ { run("heat", cards::DIM), run(heat_said(s), cards::INK, typeset::Face::Regular, false, 0.6f) }, 15.0f });
	out.label = label_of(s, products_hidden);
	out.said = value_of(s);
	return true;
}

} // namespace lab::signs
