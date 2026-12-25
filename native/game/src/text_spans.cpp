// A line of text in runs (Stage 1240, GAME_SPEC §13.25 Text in runs; lab/text_spans.hpp).
#include "lab/text_spans.hpp"

#include "lab/name_cards.hpp"

#include "chem/species.hpp"

#include <algorithm>
#include <cmath>

namespace lab::typeset {

namespace {

float scale_of(int level) {
	float s = 1.0f;
	for (int k = 0; k < level; ++k) {
		s *= SUB_SCALE;
	}
	return s;
}

bool digit(char c) {
	return c >= '0' && c <= '9';
}

// a run's text without its spaces at either end (what a line's break leaves of it)
struct Frag {
	size_t run = 0;
	std::string text;
	bool first = false; // the run's own start (its gap is drawn before it)
};

// the words of a line, each the fragments that must stay together, and the spaces before it
struct Unit {
	std::vector<Frag> before; // the spaces between it and the unit before (dropped at a break)
	std::vector<Frag> frags;
};

double frags_width(std::span<const Run> runs, const std::vector<Frag> &frags, float size) {
	double w = 0.0;
	for (const Frag &f : frags) {
		const Run &r = runs[f.run];
		w += (f.first ? static_cast<double>(r.gap_em) * size : 0.0) + (r.mark != Mark::None ? (f.first ? width_of(r, size) : 0.0) : width(f.text, size_of(r, size), r.face));
	}
	return w;
}

// a line's fragments joined into runs again: neighbours of one run one run, its gap and glue only where it begins
std::vector<Run> emit(std::span<const Run> runs, const std::vector<Frag> &frags) {
	std::vector<Run> line;
	size_t last = runs.size();
	for (const Frag &f : frags) {
		if (f.text.empty() && !f.first) {
			continue;
		}
		if (last == f.run && !f.first) {
			line.back().text += f.text;
			continue;
		}
		Run r = runs[f.run];
		r.text = f.text;
		if (!f.first) {
			r.gap_em = 0.0f;
			r.glued = false;
		}
		line.push_back(std::move(r));
		last = f.run;
	}
	return line;
}

} // namespace

float size_of(const Run &r, float size) {
	return size * scale_of(r.level);
}

float drop_of(const Run &r, float size) {
	float drop = 0.0f;
	for (int k = 0; k < r.level; ++k) {
		drop += (r.raised && k == r.level - 1 ? -SUPER_RISE : SUB_DROP) * size * scale_of(k); // (raised from the level above it)
	}
	return drop;
}

double width_of(const Run &r, float size) {
	if (r.mark != Mark::None) { // (Stage 1173) a mark's fixed ems, on the advances' 64th of a pixel
		return std::round(static_cast<double>(ARROW_EM) * static_cast<double>(size_of(r, size)) / ADVANCE_STEP) * ADVANCE_STEP;
	}
	return width(r.text, size_of(r, size), r.face);
}

double width_of(std::span<const Run> line, float size) {
	double w = 0.0;
	for (const Run &r : line) {
		w += static_cast<double>(r.gap_em) * size + width_of(r, size);
	}
	return w;
}

std::vector<Placed> lay(std::span<const Run> line, float x, float y, float size) {
	std::vector<Placed> out;
	double at = x;
	for (size_t k = 0; k < line.size(); ++k) {
		const Run &r = line[k];
		at += static_cast<double>(r.gap_em) * size;
		const double w = width_of(r, size);
		out.push_back(Placed{ k, static_cast<float>(at), y + drop_of(r, size), size_of(r, size), static_cast<float>(w) });
		at += w;
	}
	return out;
}

std::string check_TX1(std::span<const Run> line, std::span<const Placed> laid, float x, float size) {
	if (laid.size() != line.size()) {
		return "TX1: " + std::to_string(laid.size()) + " runs laid of " + std::to_string(line.size());
	}
	double at = x;
	for (size_t k = 0; k < line.size(); ++k) {
		const Run &r = line[k];
		const Placed &p = laid[k];
		at += static_cast<double>(r.gap_em) * size;
		const double w = width_of(r, size); // (its text's advances; a mark's ems)
		// (a float's rounding of a place on the screen, well under the 64th of a pixel the advances are on)
		const double within = 1e-6 * (1.0 + std::fabs(at) + w);
		if (p.run != k || p.size != size_of(r, size)) {
			return "TX1: run " + std::to_string(k) + " (\"" + r.text + "\") is not laid at its level's size";
		}
		if (std::fabs(static_cast<double>(p.w) - w) > within) {
			return "TX1: run " + std::to_string(k) + " (\"" + r.text + "\") is " + std::to_string(p.w) + " px wide, its advances " + std::to_string(w);
		}
		if (std::fabs(static_cast<double>(p.x) - at) > within) {
			return "TX1: run " + std::to_string(k) + " (\"" + r.text + "\") starts at " + std::to_string(p.x) + ", not where the one before ends (" + std::to_string(at) + ")";
		}
		at += w;
	}
	return {};
}

Box box_of(const Run &r, const Placed &p) {
	const auto up = static_cast<float>(ascender_em(r.face)) * p.size, down = static_cast<float>(descender_em(r.face)) * p.size;
	return Box{ p.x, p.y - up, p.w, up + down };
}

ArrowShape arrow_of(const Placed &p) {
	ArrowShape a;
	const float em = p.size;
	a.x0 = p.x + ARROW_PAD_EM * em;
	a.x1 = p.x + p.w - ARROW_PAD_EM * em;
	a.y = p.y - ARROW_AXIS_EM * em;
	a.hx = a.x1 - ARROW_HEAD_EM * em;
	a.hh = 0.5f * ARROW_HEAD_EM * em;
	a.stroke = std::max(1.0f, 0.08f * em);
	return a;
}

std::vector<std::vector<Run>> wrap(std::span<const Run> runs, float size, float width) {
	// the units: a hover run whole; any other broken at its spaces; a run's first word that follows no space, or a glued
	// run's, joins the unit before (the spaces between kept within it)
	std::vector<Unit> units;
	std::vector<Frag> spaces; // those since the last unit's last fragment
	for (size_t k = 0; k < runs.size(); ++k) {
		const Run &r = runs[k];
		bool glue = r.glued, first = true;
		const auto word = [&](std::string piece) {
			if (units.empty() || (!spaces.empty() && !glue)) {
				units.push_back(Unit{ std::move(spaces), {} });
			} else {
				units.back().frags.insert(units.back().frags.end(), spaces.begin(), spaces.end());
			}
			spaces.clear();
			units.back().frags.push_back(Frag{ k, std::move(piece), first });
			glue = false;
			first = false;
		};
		if (!r.hover.empty() || r.text.empty() || r.mark != Mark::None) {
			word(r.text); // (an empty run keeps its place: its gap; a mark is one word)
			continue;
		}
		for (size_t at = 0; at < r.text.size();) {
			const bool space = r.text[at] == ' ';
			const size_t end = std::min(space ? r.text.find_first_not_of(' ', at) : r.text.find(' ', at), r.text.size());
			if (space) {
				spaces.push_back(Frag{ k, r.text.substr(at, end - at), first });
				first = false;
			} else {
				word(r.text.substr(at, end - at));
			}
			at = end;
		}
	}
	// (the spaces after the last unit, and a line's leading ones, are dropped)
	std::vector<std::vector<Run>> lines;
	std::vector<Frag> line;
	double w = 0.0;
	for (const Unit &u : units) {
		const double uw = frags_width(runs, u.frags, size), sw = frags_width(runs, u.before, size);
		if (!line.empty() && w + sw + uw > static_cast<double>(width)) {
			lines.push_back(emit(runs, line));
			line.clear();
			w = 0.0;
		}
		if (!line.empty()) {
			line.insert(line.end(), u.before.begin(), u.before.end());
			w += sw;
		}
		line.insert(line.end(), u.frags.begin(), u.frags.end());
		w += uw;
	}
	if (!line.empty()) {
		lines.push_back(emit(runs, line));
	}
	return lines;
}

std::vector<Laid> lay_block(std::span<const Run> runs, float x, float y, float size, float width) {
	std::vector<Laid> out;
	float baseline = y;
	for (const std::vector<Run> &line : wrap(runs, size, width)) {
		for (const Placed &p : lay(line, x, baseline, size)) {
			out.push_back(Laid{ line[p.run], p });
		}
		baseline += LINE_EM * size;
	}
	return out;
}

std::vector<Run> formula_runs(std::string_view formula, uint32_t color, int level) {
	std::vector<Run> out;
	const auto put = [&](std::string_view piece, int at, bool raised) {
		if (out.empty() || out.back().level != at || out.back().raised != raised) {
			Run r;
			r.color = color;
			r.level = at;
			r.raised = raised;
			r.glued = !out.empty();
			out.push_back(r);
		}
		out.back().text += piece;
	};
	// an ion's charge: its sign and its size at the end ("Cu+2", "SO4-2", "H+"), written size first ("²⁺")
	size_t end = formula.size();
	while (end > 0 && digit(formula[end - 1])) {
		--end;
	}
	std::string_view body = formula, charge_size;
	char sign = 0;
	if (end >= 2 && (formula[end - 1] == '+' || formula[end - 1] == '-')) {
		body = formula.substr(0, end - 1);
		sign = formula[end - 1];
		charge_size = formula.substr(end);
	}
	bool counting = false; // the digit before was a count
	for (size_t k = 0; k < body.size(); ++k) {
		const char c = body[k], before = k > 0 ? body[k - 1] : ' ';
		const bool letter = (before >= 'A' && before <= 'Z') || (before >= 'a' && before <= 'z');
		counting = digit(c) && (letter || before == ')' || before == ']' || (digit(before) && counting));
		put(c == '.' ? std::string_view("·") : std::string_view(&body[k], 1), counting ? level + 1 : level, false); // (a hydrate's dot: a middle dot)
	}
	if (sign != 0) {
		put(charge_size == "1" ? std::string_view() : charge_size, level + 1, true);
		put(sign == '-' ? std::string_view("−") : std::string_view("+"), level + 1, true); // (a minus sign, not a hyphen)
	}
	return out;
}

std::vector<Run> markup(std::string_view text, const chem::SpeciesTable &table, const Inks &inks) {
	std::vector<Run> out;
	const auto words = [&](std::string_view s) {
		if (s.empty()) {
			return;
		}
		if (out.empty() || !out.back().hover.empty() || out.back().level != 0 || out.back().face != Face::Regular || out.back().color != inks.text) {
			Run r;
			r.color = inks.text;
			out.push_back(r);
		}
		out.back().text += s;
	};
	static constexpr std::string_view OPEN = "{name:", ELEMENT = "{element:";
	size_t at = 0;
	while (at < text.size()) {
		const size_t open = std::min(text.find(OPEN, at), text.find(ELEMENT, at));
		const size_t close = open == std::string_view::npos ? std::string_view::npos : text.find('}', open);
		if (close == std::string_view::npos) {
			words(text.substr(at));
			break;
		}
		words(text.substr(at, open - at));
		if (text.compare(open, ELEMENT.size(), ELEMENT) == 0) { // (Stage 1254, §13.26) an element: its name, bold in the accent
			const std::string_view inside = text.substr(open + ELEMENT.size(), close - open - ELEMENT.size());
			const size_t bar = inside.find('|');
			const std::string symbol(inside.substr(0, bar));
			const ElementFacts *e = element_of(symbol);
			const std::string shown = bar != std::string_view::npos ? std::string(inside.substr(bar + 1)) : e != nullptr ? e->name : symbol;
			if (e == nullptr) {
				words(shown);
			} else {
				Run name;
				name.text = shown;
				name.face = Face::Bold;
				name.color = inks.name;
				name.hover = "element:" + symbol;
				out.push_back(name);
			}
			at = close + 1;
			continue;
		}
		const std::string_view inside = text.substr(open + OPEN.size(), close - open - OPEN.size());
		const size_t bar = inside.find('|');
		const std::string id(inside.substr(0, bar));
		std::string shown(bar == std::string_view::npos ? std::string_view(id) : inside.substr(bar + 1));
		if (bar == std::string_view::npos) {
			std::replace(shown.begin(), shown.end(), '_', ' ');
		}
		const chem::SpeciesId s = table.find(id);
		if (!table.has(s)) {
			words(shown);
		} else {
			Run name;
			name.text = shown;
			name.face = Face::Bold;
			name.color = inks.name;
			name.hover = "name:" + id;
			out.push_back(name);
			std::vector<Run> f = formula_runs(table.species(s).formula, inks.formula, 1);
			if (!f.empty()) {
				f.front().glued = true;
				f.front().gap_em = FORMULA_GAP_EM;
			}
			out.insert(out.end(), f.begin(), f.end());
		}
		at = close + 1;
	}
	return out;
}

} // namespace lab::typeset
