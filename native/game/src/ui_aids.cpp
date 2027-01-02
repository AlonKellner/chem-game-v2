// search, notes, the calculator, the reference, the planner, the notebook's paint (Stage 121: ui.cpp split by area, docs/TDD_121_UI_SPLIT.md; GAME_SPEC §13)
#include "ui_impl.hpp"

#include "lab/look_b.hpp"
#include "lab/reaction_names.hpp"
#include "lab/text_metrics.hpp"
#include "chem/builtin_ids.hpp"

namespace lab {

auto Ui::Impl::search_press(float x, float y) -> bool {
	for (const int which : { 1, 2 }) {
		if (search_rect(which).has(x, y)) {
			search_focus = which;
			return true;
		}
	}
	search_focus = 0;
	return false;
}

auto Ui::Impl::type_search(Ui::Key key, uint32_t codepoint) -> bool {
	if (search_focus == 0) {
		return false;
	}
	std::string &q = search_focus == 1 ? supplies_query : storage_query;
	if (key == Ui::KeyText && codepoint >= 32 && codepoint < 127) {
		if (q.size() < 40) {
			q += static_cast<char>(codepoint);
		}
	} else if (key == Ui::KeyBackspace) {
		if (!q.empty()) {
			q.pop_back();
		}
	} else if (key == Ui::KeyEscape) {
		q.clear();
		search_focus = 0;
	} else if (key == Ui::KeyEnter) {
		search_focus = 0;
	}
	cabinet_from = 0;
	storage_from = 0;
	refresh();
	return true;
}

auto Ui::Impl::paint_search(int which) -> void {
	const Rect r = search_rect(which);
	const std::string &q = which == 1 ? supplies_query : storage_query;
	card(r, look_b::CARD, look_b::corner_of(r.h)); // (Stage 1878: a field on the white panel by its edge, blue while typed in)
	outline(r, search_focus == which ? look_b::HEADING : look_b::INK_QUIET, search_focus == which ? 2.0f : 1.0f);
	text(r.x + 8, r.y + 18, q.empty() && search_focus != which ? "search" : q + (search_focus == which ? "_" : ""), q.empty() ? DIM : INK, 14);
}

auto Ui::Impl::type_note(Ui::Key key, uint32_t codepoint) -> bool {
	if (!notebook_open || note_focus == 0) {
		return false;
	}
	std::string &f = note_focus == 1 ? note_label : note_value;
	const bool letter = (codepoint >= 'a' && codepoint <= 'z') || (codepoint >= 'A' && codepoint <= 'Z') || codepoint == ' ' || codepoint == '_';
	const bool digit = (codepoint >= '0' && codepoint <= '9') || codepoint == '.' || codepoint == '-' || codepoint == 'e';
	const bool replacing = note_fresh;
	note_fresh = false;
	if (key == Ui::KeyText && (digit || (note_focus == 1 && letter))) {
		if (replacing) {
			f.clear(); // a field just clicked: what is typed replaces it (Stage 56)
		}
		if (f.size() < 16) {
			f += static_cast<char>(codepoint);
		}
	} else if (key == Ui::KeyBackspace && !f.empty()) {
		f.pop_back();
	} else if (key == Ui::KeyEnter) {
		write_note();
	} else if (key == Ui::KeyEscape) {
		note_focus = 0;
	}
	return true;
}

auto Ui::Impl::calc_fields_of() const -> std::vector<CalcField> {
	switch (calc_kind) {
	case 0:
		return { { "formula", true } };
	case 1:
		return { { "formula", true }, { "mass (g)", false } };
	case 2:
		return { { "the solid's formula", true }, { "concentration (mol/L)", false }, { "volume (mL)", false } };
	case 3:
		return { { "the stock (mol/L)", false }, { "wanted (mol/L)", false }, { "made up to (mL)", false } };
	default: {
		std::vector<CalcField> out;
		const chem::Reaction &r = calc_reaction_def();
		const chem::SpeciesTable &table = lab_table();
		std::string product;
		for (const chem::Term &t : calc::written_terms(r)) {
			out.push_back({ chem::written(table.species(t.species).formula) + (t.nu < 0 ? " in (g)" : " made (g)"), false });
			product = product.empty() && t.nu > 0 ? chem::written(table.species(t.species).formula) : product;
		}
		out.push_back({ "got of " + product + " (g)", false });
		return out;
	}
	}
}

auto Ui::Impl::calc_number(int k) const -> std::optional<double> {
	const std::string &f = calc_fields[static_cast<size_t>(k)];
	char *end = nullptr;
	const double v = std::strtod(f.c_str(), &end);
	return !f.empty() && end != nullptr && *end == '\0' && std::isfinite(v) ? std::optional<double>(v) : std::nullopt;
}

auto Ui::Impl::calc_result() const -> CalcResult {
	CalcResult out;
	const chem::SpeciesTable &table = lab_table();
	const auto formula = [&](int k, calc::MolarMass &mm) {
		mm = calc::molar_mass(table, calc_fields[static_cast<size_t>(k)]);
		if (!mm.ok) {
			out.lines.push_back(calc_fields[static_cast<size_t>(k)].empty() ? "type a formula, such as CuSO4.5H2O" : mm.why);
			return false;
		}
		out.lines.push_back(text_of("M = %.3f g/mol", mm.g_per_mol));
		return true;
	};
	calc::MolarMass mm;
	switch (calc_kind) {
	case 0:
		if (formula(0, mm)) {
			for (size_t i = 0; i < mm.shares.size(); ++i) {
				out.lines.push_back(mm.shares[i].first + text_of(": %.2f %% by mass", mm.shares[i].second) + text_of(" (%.0f atoms)", static_cast<double>(mm.atoms[i].second)));
			}
			out = CalcResult{ true, out.lines, mm.g_per_mol, "M", "g/mol" };
		}
		break;
	case 1:
		if (formula(0, mm)) {
			if (const std::optional<double> m = calc_number(1)) {
				const double n = calc::moles(*m, mm.g_per_mol);
				out.lines.push_back(text_of("n = m / M = %.6g", *m) + text_of(" / %.3f", mm.g_per_mol) + text_of(" = %.5g mol", n));
				out = CalcResult{ true, out.lines, n, "n", "mol" };
			} else {
				out.lines.push_back("type its mass in grams");
			}
		}
		break;
	case 2:
		if (formula(0, mm)) {
			const std::optional<double> c = calc_number(1), v = calc_number(2);
			if (c && v) {
				const double m = calc::solution_grams(*c, *v, mm.g_per_mol);
				out.lines.push_back(text_of("m = c V M = %.5g mol/L", *c) + text_of(" x %.5g L", *v / 1000.0) + text_of(" x %.3f g/mol", mm.g_per_mol));
				out.lines.push_back(text_of("  = %.4f g, made up to the volume", m));
				out = CalcResult{ true, out.lines, m, "m", "g" };
			} else {
				out.lines.push_back("type the concentration and the volume");
			}
		}
		break;
	case 3: {
		const std::optional<double> c1 = calc_number(0), c2 = calc_number(1), v2 = calc_number(2);
		if (c1 && c2 && v2 && *c1 > 0.0) {
			const double v1 = calc::dilution_ml(*c1, *c2, *v2);
			out.lines.push_back(text_of("V1 = c2 V2 / c1 = %.5g", *c2) + text_of(" x %.5g", *v2) + text_of(" / %.5g", *c1) + text_of(" = %.3f mL of the stock", v1));
			out.lines.push_back(text_of("made up to %.5g mL", *v2));
			out = CalcResult{ true, out.lines, v1, "V1", "mL" };
		} else {
			out.lines.push_back("type the three: c1 V1 = c2 V2");
		}
		break;
	}
	default: {
		const chem::Reaction &r = calc_reaction_def();
		const auto terms = calc::written_terms(r);
		std::vector<std::optional<double>> given;
		for (size_t k = 0; k < terms.size(); ++k) {
			given.push_back(calc_number(static_cast<int>(k)));
		}
		const calc::Stoichiometry st = calc::stoichiometry(table, r, given);
		if (!st.ok) {
			out.lines.push_back(st.why);
			break;
		}
		for (const calc::Stoichiometry::Term &t : st.terms) {
			if (t.allows) {
				out.lines.push_back(t.formula + text_of(": %.5g g", *t.given_g) + text_of(" = %.5g mol, enough for %.5g mol of the reaction", *t.given_g / t.g_per_mol, *t.allows));
			}
		}
		out.lines.push_back("limiting: " + st.terms[static_cast<size_t>(st.limiting)].formula + text_of(", %.5g mol of the reaction", st.extent));
		int first = -1;
		for (size_t k = 0; k < st.terms.size(); ++k) {
			const calc::Stoichiometry::Term &t = st.terms[k];
			out.lines.push_back(text_of("  %.4g g of ", t.g) + t.formula + (t.nu < 0 ? " used" : " made"));
			first = first < 0 && t.nu > 0 ? static_cast<int>(k) : first;
		}
		out = CalcResult{ true, out.lines, first >= 0 ? st.terms[static_cast<size_t>(first)].g : st.extent, "theoretical", "g" };
		if (const std::optional<double> got = calc_number(static_cast<int>(terms.size())); got && first >= 0) {
			const double y = calc::percent_yield(*got, st.terms[static_cast<size_t>(first)].g);
			out.lines.push_back(text_of("yield = %.5g g", *got) + text_of(" / %.4g g", st.terms[static_cast<size_t>(first)].g) + text_of(" = %.1f %%", y));
			out.main = y;
			out.label = "yield";
			out.unit = "%";
		}
		break;
	}
	}
	return out;
}

auto Ui::Impl::calc_press(float x, float y) -> void {
	for (int k = 0; k < 5; ++k) {
		if (notebook_rect(std::string("calc:") + KINDS[k]).has(x, y)) {
			if (calc_kind != k) {
				calc_kind = k;
				calc_fields = {};
			}
			calc_focus = -1;
			return;
		}
	}
	const int reactions = static_cast<int>(lab_reactions().size());
	if (calc_kind == 4 && reactions > 0 && (notebook_rect("calc:prev").has(x, y) || notebook_rect("calc:next").has(x, y))) {
		calc_reaction = (calc_reaction + (notebook_rect("calc:next").has(x, y) ? 1 : reactions - 1)) % reactions;
		calc_fields = {};
		calc_focus = -1;
		return;
	}
	if (notebook_rect("calc:note").has(x, y)) {
		const CalcResult r = calc_result();
		if (r.ok) {
			act({ { "do", "note" }, { "label", r.label }, { "value", r.main }, { "unit", r.unit } });
		}
		return;
	}
	calc_focus = -1;
	for (int k = 0; k < static_cast<int>(calc_fields_of().size()) && k < 8; ++k) {
		if (notebook_rect("calc:field:" + std::to_string(k)).has(x, y)) {
			calc_focus = k;
			calc_fresh = true;
		}
	}
}

auto Ui::Impl::type_calc(Ui::Key key, uint32_t codepoint) -> bool {
	if (!notebook_open || notebook_tab != 1 || calc_focus < 0) {
		return false;
	}
	const std::vector<CalcField> fields = calc_fields_of();
	if (calc_focus >= static_cast<int>(fields.size())) {
		return false;
	}
	std::string &f = calc_fields[static_cast<size_t>(calc_focus)];
	const bool formula = fields[static_cast<size_t>(calc_focus)].formula;
	const bool ok = formula ? (std::isalnum(static_cast<int>(codepoint)) != 0 || codepoint == '(' || codepoint == ')' || codepoint == '.')
							: ((codepoint >= '0' && codepoint <= '9') || codepoint == '.' || codepoint == '-' || codepoint == 'e');
	const bool replacing = calc_fresh;
	calc_fresh = false;
	if (key == Ui::KeyText && ok && codepoint < 128) {
		if (replacing) {
			f.clear();
		}
		if (f.size() < 24) {
			f += static_cast<char>(codepoint);
		}
	} else if (key == Ui::KeyBackspace && !f.empty()) {
		f.pop_back();
	} else if (key == Ui::KeyEnter || key == Ui::KeyEscape) {
		calc_focus = -1;
	}
	return true;
}

auto Ui::Impl::paint_calculator() -> void {
	static const char *const NAMES[] = { "molar mass", "moles", "solution", "dilution", "reaction" };
	for (int k = 0; k < 5; ++k) {
		button(notebook_rect(std::string("calc:") + KINDS[k]), NAMES[k], calc_kind == k, 13);
	}
	const chem::SpeciesTable &table = lab_table();
	if (calc_kind == 4) {
		button(notebook_rect("calc:prev"), "<", false, 15);
		button(notebook_rect("calc:next"), ">", false, 15);
		text(NOTEBOOK.x + 126, NOTEBOOK.y + 125, calc::equation(table, calc_reaction_def()), INK, 13);
	}
	const std::vector<CalcField> fields = calc_fields_of();
	for (size_t k = 0; k < fields.size() && k < 8; ++k) {
		const Rect f = notebook_rect("calc:field:" + std::to_string(k));
		text(NOTEBOOK.x + 20, f.y + 21, fields[k].label, INK, 14);
		rect_fill(f, rgba(24, 24, 24));
		const bool typing = calc_focus == static_cast<int>(k);
		outline(f, typing ? GUIDE : GRID, typing ? 2.0f : 1.0f);
		text(f.x + 8, f.y + 21, calc_fields[k] + (typing ? "_" : ""), INK, 15);
	}
	const CalcResult r = calc_result();
	float y = NOTEBOOK.y + 150 + static_cast<float>(std::min<size_t>(fields.size(), 8)) * 40 + 30;
	for (const std::string &line : r.lines) {
		for (const std::string &l : wrapped(line, 58)) {
			text(NOTEBOOK.x + 20, y, l, r.ok ? INK : DIM, 15);
			y += 21;
		}
	}
	button(notebook_rect("calc:note"), r.ok ? "write " + r.label + " in the notebook" : std::string("nothing to write yet"), false, 13);
	// (Stage 1404, §13.32; Screen: no eighth tab, so it is found) what two substances do: on a substance's page
	const Rect link = notebook_rect("calc:compendium");
	text_in(NOTEBOOK.x + 20, link.y + 17.0f, CALC_TO_PAGE, DIM, 13.0f, typeset::Face::Regular);
	text_in(link.x, link.y + 17.0f, "compounds", cards::ACCENT, 13.0f, typeset::Face::Bold);
	line(link.x, link.y + 20.0f, link.x + link.w - 4.0f, link.y + 20.0f, cards::ACCENT, 1);
	text_in(link.x + link.w - 2.0f, link.y + 17.0f, ")", DIM, 13.0f, typeset::Face::Regular);
}

// ---- (Stage 1873, §13.28) the reactions met, atop the "reactions" page

namespace {
constexpr float MET_HEAD = 30.0f, MET_ROW = 44.0f; // (a heading's height; a row's pitch)
}

auto Ui::Impl::reactions_met() const -> std::vector<size_t> {
	std::vector<size_t> out;
	for (size_t n = reaction_log.rows.size(); n-- > 0;) {
		const LoggedReaction &r = reaction_log.rows[n];
		if (reaction_name_of(r.main) != nullptr && lab::shown_as(r, done) != Hidden::All) {
			out.push_back(n);
		}
	}
	return out;
}

auto Ui::Impl::reactions_top() const -> float {
	const size_t met = reactions_met().size();
	return met == 0 ? 0.0f : 2.0f * MET_HEAD + static_cast<float>(met) * MET_ROW;
}

auto Ui::Impl::reactions_scroll() const -> float {
	return ref_cur == nullptr || ref_cur->notebook ? 0.0f : reference_page == 2 && ref_target == 2 ? ref_scroll() : ref_gone_scroll; // (the notebook's runs on, unscrolled)
}

auto Ui::Impl::reactions_shown() const -> bool {
	return reference_page == 2 && ref_target == 2 && ((notebook_open && notebook_tab == 2) || (tables_hosting && tab_live()));
}

auto Ui::Impl::met_rect(size_t n, Rect &r) const -> bool {
	const std::vector<size_t> met = reactions_met();
	const auto at = std::find(met.begin(), met.end(), n);
	if (at == met.end()) {
		return false;
	}
	const float top = NOTEBOOK.y + 110.0f, foot = NOTEBOOK.y + ref_dh() - 54.0f;
	r = Rect{ NOTEBOOK.x + 20.0f, top + MET_HEAD + static_cast<float>(at - met.begin()) * MET_ROW - reactions_scroll(), NOTEBOOK.w - 40.0f, MET_ROW - 4.0f };
	return r.y >= top - 0.5f && r.y + r.h <= foot + 0.5f;
}

auto Ui::Impl::reactions_press(float x, float y) -> bool {
	if (!reactions_shown()) {
		return false;
	}
	for (const size_t n : reactions_met()) {
		if (Rect r; met_rect(n, r) && r.has(x, y)) {
			open_row(n);
			return true;
		}
	}
	return false;
}

auto Ui::Impl::paint_reactions() -> void {
	const chem::SpeciesTable &table = lab_table();
	const float x0 = NOTEBOOK.x + 20, y0 = NOTEBOOK.y + 110;
	float y = y0 + reactions_top();
	// (Stage 1712) in the panel host the list is a window of the host's height, scrolled by its wheel (the notebook's runs on as it did)
	const bool hosted = ref_cur != nullptr && !ref_cur->notebook;
	const float scroll = reactions_scroll(), top = NOTEBOOK.y + 110.0f, foot = NOTEBOOK.y + ref_dh() - 54.0f;
	// (a line at the window's edge fades: never cut)
	const auto edge = [&](float above, float below) { return hosted ? std::clamp(1.0f - std::max({ 0.0f, top - above, below - foot }) / 14.0f, 0.0f, 1.0f) : 1.0f; };
	const std::vector<size_t> met = reactions_met();
	const auto heading = [&](const std::string &words, float at) {
		if (const float a = edge(at, at + MET_HEAD - 6.0f); a > 0.0f) {
			text_in(x0, at + 17.0f, words, (INK & 0xffffff00u) | static_cast<uint32_t>(std::lround(255.0f * a)), 15.0f, typeset::Face::Bold);
		}
	};
	if (!met.empty()) {
		heading(text_of("reactions you have met (%.0f)", static_cast<double>(met.size())), y0 - scroll);
	}
	for (size_t k = 0; k < met.size(); ++k) {
		const float at = y0 + MET_HEAD + static_cast<float>(k) * MET_ROW - scroll, a = edge(at, at + MET_ROW - 4.0f);
		if (a <= 0.0f) {
			continue;
		}
		const LoggedReaction &row = reaction_log.rows[met[k]];
		const auto of = [&](uint32_t c) { return (c & 0xffffff00u) | static_cast<uint32_t>(std::lround(static_cast<float>(c & 0xffu) * a)); };
		const float w = NOTEBOOK.w - 40.0f;
		if (kb_shown && kb_focus == "met:" + std::to_string(met[k])) {
			rect_fill(Rect{ x0, at, w, MET_ROW - 4.0f }, of(0x2c4a55ffu));
		}
		text_in(x0 + 8.0f, at + 16.0f, log_row_name(row), of(cards::ACCENT), 14.0f, typeset::Face::Bold);
		const std::vector<std::vector<typeset::Run>> lines = typeset::wrap(log_row_runs(row), 12.0f, w - 40.0f); // (one line here: the page has it whole)
		if (!lines.empty()) {
			std::vector<typeset::Run> first = lines.front();
			if (lines.size() > 1) {
				typeset::Run more;
				more.text = " \xE2\x80\xA6";
				more.color = DIM;
				more.glued = true;
				first.push_back(more);
			}
			for (typeset::Run &run : first) {
				run.hover.clear(); // (no name of it a name to open: the row is)
				run.color = of(run.color);
			}
			const float base = at + 33.0f;
			for (const typeset::Placed &q : typeset::lay(first, x0 + 8.0f, base, 12.0f)) {
				const typeset::Run &run = first[q.run];
				if (run.mark == typeset::Mark::Arrow) { // (the equation's arrow: a drawn mark, as on a page)
					const typeset::ArrowShape m = typeset::arrow_of(q);
					line(m.x0, m.y, m.hx, m.y, run.color, m.stroke);
					polygon({ m.x1, m.y, m.hx, m.y - m.hh, m.hx, m.y + m.hh }, run.color);
				} else if (!run.text.empty()) {
					text_in(q.x, q.y, run.text, run.color, q.size, run.face);
				}
			}
		}
		text_in(x0 + w - 18.0f, at + 24.0f, "\xE2\x80\xBA", of(cards::ACCENT), 18.0f, typeset::Face::Bold);
		line(x0, at + MET_ROW - 3.0f, x0 + w, at + MET_ROW - 3.0f, of(GRID), 1);
	}
	if (reactions_back) {
		return; // (a puzzle gives no list of them all)
	}
	if (!met.empty()) {
		heading("every reaction the lab knows", y - MET_HEAD - scroll);
	}
	for (const chem::Reaction &r : lab_reactions()) {
		y += 22;
		float alpha = 1.0f;
		if (hosted) { // (a line at the window's edge fades: never cut)
			const float out = std::max({ 0.0f, top - (y - scroll - 14.0f), (y - scroll + 24.0f) - foot });
			alpha = std::clamp(1.0f - out / 14.0f, 0.0f, 1.0f);
		}
		const auto tint = [&](uint32_t c) { return (c & 0xffffff00u) | static_cast<uint32_t>(std::lround(static_cast<float>(c & 0xffu) * alpha)); };
		if (alpha > 0.0f) {
			text(x0, y - scroll, calc::equation(table, r), tint(INK), 13);
		}
		y += 18;
		const chem::Kinetics &kin = r.kinetics();
		const std::string law = kin.law == chem::Kinetics::Law::FirstOrder ? text_of(kin.share_order > 0.0 ? "slowing as it thins, Ea %.1f kJ/mol" : "first order, Ea %.1f kJ/mol", kin.activation / 1000.0) + (kin.catalyst_full > 0.0 ? ", with " + chem::written(table.species(kin.driver).formula) : std::string()) // (Stage 911)
				: kin.law == chem::Kinetics::Law::Surface											   ? text_of("at a surface, Ea %.1f kJ/mol", kin.activation / 1000.0) + (table.has(kin.driver) ? text_of(", order %.2g in ", kin.driver_order) + chem::written(table.species(kin.driver).formula) : std::string())
				: kin.law == chem::Kinetics::Law::Solution ? text_of("in solution, Ea %.1f kJ/mol", kin.activation / 1000.0) + orders_of(table, r) // (Stage 87)
				: kin.law == chem::Kinetics::Law::Gas ? text_of("among gases, Ea %.1f kJ/mol", kin.activation / 1000.0) + orders_of(table, r) // (Stage 108)
				: kin.law == chem::Kinetics::Law::Autocatalytic ? text_of("speeding up as it goes, Ea %.1f kJ/mol", kin.activation / 1000.0) // (Stage 914)
				: kin.law == chem::Kinetics::Law::Scale ? text_of("through its own coat, the slower the thicker, Ea %.1f kJ/mol", kin.activation / 1000.0) // (Stage 1168)
				: kin.law == chem::Kinetics::Law::Equilibrium										   ? std::string("fast: always at its equilibrium")
																								   : std::string("runs when it is brought about");
		if (alpha > 0.0f) {
			text(x0 + 16, y - scroll, law, tint(DIM), 12);
		}
	}
}

auto Ui::Impl::paint_reference() -> void {
	// (Stage 1486) the strip: the pages the bench gives, in two rows (what has been met, the tables)
	for (int k = 0; k < PAGE_COUNT; ++k) {
		if (Rect strip; ref_button(k, strip)) {
			button(strip, page_word(k), ref_chosen(k), 13); // (Stage 1487: "elements" the compendium's table)
		}
	}
	if (!ref_had(reference_page)) {
		reference_page = 1; // (a page this bench does not give: the compendium, always given)
	}
	ref_settle();
	// each page painted while any of it shows, faded as a whole by its share (SM1: a page change is a fade); the names
	// of a page not wholly shown are no names of the screen
	for (int k = 1; k < PAGE_COUNT; ++k) {
		const float share = ref_share(k);
		if (share <= 0.0f) {
			continue;
		}
		const size_t c0 = list.commands.size(), s0 = name_spots.size();
		if (k == 1) { // (Stage 1487: the "elements" entry is the compendium's periodic table, Stage 58's page gone)
			const RefMap nb = ref_map_of(REF_DESIGN, true); // (Stage 1649) the notebook is the body's identity host: its own design
			const RefScope scope(*this, &nb);
			paint_page_one = true; // (going out too, it is the one hosted: the page there fades, no list in its place)
			paint_ref_body(); // the compendium's body: a page, else the list or the table
			paint_page_one = false;
		} else if (k == 2) {
			paint_reactions();
		} else if (k == MIXTURES_PAGE) { // (Stage 1730: chosen in the panel, the notebook opened on it)
			const RefMap nb = ref_map_of(REF_DESIGN, true);
			const RefScope scope(*this, &nb);
			paint_mixtures();
		} else {
			paint_ref_page(k); // (Stage 1486, §13.35) a table: the densities, the solubility, the dyes' colours, the metals' willingness
		}
		fade_commands(c0, share);
		if (share < 1.0f) {
			name_spots.resize(std::min(name_spots.size(), s0));
		}
	}
}

auto Ui::Impl::plan_found() const -> const plan::Target & { // (asked several times a frame: kept while neither the words nor the table change)
	const chem::SpeciesTable &table = lab_table();
	if (plan_kept_for != plan_target || plan_kept_of != table.serial()) {
		plan_kept = plan::find_target(table, plan_target);
		plan_kept_for = plan_target;
		plan_kept_of = table.serial();
	}
	return plan_kept;
}

auto Ui::Impl::plan_species() const -> chem::SpeciesId { return plan_found().species; }

auto Ui::Impl::plan_asked(size_t k) const -> chem::SpeciesId {
	if (k == 0) {
		return plan_species();
	}
	const auto all = lab_reactions();
	const chem::SpeciesTable &table = lab_table();
	if (k > plan_reactions.size() || plan_reactions[k - 1] < 0) {
		return {};
	}
	for (const chem::Term &t : calc::written_terms(all[static_cast<size_t>(plan_reactions[k - 1])])) {
		const chem::SpeciesDef &d = table.species(t.species);
		if (t.nu < 0 && std::string(d.formula) != "H2O" && !plan::makers(lab_reactions(), t.species).empty()) {
			return t.species;
		}
	}
	return {};
}

auto Ui::Impl::plan_route() const -> std::vector<plan::Step> {
	std::vector<plan::Step> route;
	for (size_t k = 0; k < plan_reactions.size(); ++k) {
		char *end = nullptr;
		const double pct = std::strtod(plan_yields[k].c_str(), &end);
		route.push_back({ plan_reactions[k], end != nullptr && *end == '\0' && !plan_yields[k].empty() ? pct / 100.0 : -1.0 });
	}
	return route;
}

auto Ui::Impl::plan_now() const -> plan::Plan {
	const chem::SpeciesId target = plan_species();
	if (target.index < 0) {
		plan::Plan p;
		const std::vector<std::string> &several = plan_found().several;
		p.why = plan_target.empty() ? "type a target's formula or its name, such as CuO or copper oxide" : several.empty() ? "the tables hold no " + plan_target : "which one: ";
		for (size_t k = 0; k < several.size() && k < 3; ++k) {
			p.why += (k == 0 ? "" : " or ") + several[k];
		}
		return p;
	}
	char *end = nullptr;
	const double g = std::strtod(plan_grams.c_str(), &end);
	if (plan_grams.empty() || end == nullptr || *end != '\0') {
		plan::Plan p;
		p.why = "type how many grams of it";
		return p;
	}
	return plan::work_back(lab_table(), lab_reactions(), target, g, plan_route());
}

auto Ui::Impl::plan_press(float x, float y) -> void {
	plan_focus.clear();
	for (const char *f : { "plan:target", "plan:grams", "plan:purity" }) {
		if (notebook_rect(f).has(x, y)) {
			plan_focus = f;
			plan_fresh = true;
			return;
		}
	}
	for (size_t k = 0; k < plan_reactions.size(); ++k) {
		const std::string n = std::to_string(k);
		if (notebook_rect("plan:yield:" + n).has(x, y)) {
			plan_focus = "plan:yield:" + n;
			plan_fresh = true;
			return;
		}
		const bool prev = notebook_rect("plan:prev:" + n).has(x, y), next = notebook_rect("plan:next:" + n).has(x, y);
		if (prev || next) {
			// another reaction making what this step is asked for; the steps after it follow from it, so they go
			const std::vector<int> choices = plan::makers(lab_reactions(), plan_asked(k));
			if (!choices.empty()) {
				const auto at = std::find(choices.begin(), choices.end(), plan_reactions[k]);
				const int i = at == choices.end() ? 0 : static_cast<int>(at - choices.begin());
				const int count = static_cast<int>(choices.size());
				plan_reactions[k] = choices[static_cast<size_t>((i + (next ? 1 : count - 1)) % count)];
				plan_reactions.resize(k + 1);
				plan_yields.resize(k + 1);
			}
			return;
		}
	}
	if (notebook_rect("plan:add").has(x, y) && plan_reactions.size() < 4) {
		const std::vector<int> choices = plan::makers(lab_reactions(), plan_asked(plan_reactions.size()));
		if (!choices.empty()) {
			plan_reactions.push_back(choices.front());
			plan_yields.emplace_back("100");
		}
		return;
	}
	if (notebook_rect("plan:remove").has(x, y) && !plan_reactions.empty()) {
		plan_reactions.pop_back();
		plan_yields.pop_back();
		return;
	}
	if (notebook_rect("plan:goal").has(x, y)) {
		const plan::Plan p = plan_now();
		char *end = nullptr;
		const double purity = std::strtod(plan_purity.c_str(), &end);
		if (!p.ok) {
			message = p.why;
			return;
		}
		int slot = 0;
		for (int k = 1; k <= 6 && slot == 0; ++k) {
			slot = std::none_of(view.goals.begin(), view.goals.end(), [k](const Goal &g) { return g.slot == k; }) ? k : 0;
		}
		if (slot == 0) {
			message = "every slot of the outbox has a goal: take one off first";
			return;
		}
		const std::string id(lab_table().species(plan_species()).id);
		json terms = json::array({ { { "quantity", { { "what", id }, { "measure", "g" } } }, { "compare", "at_least" }, { "value", std::strtod(plan_grams.c_str(), nullptr) } } });
		if (end != nullptr && *end == '\0' && purity > 0.0) {
			terms.push_back({ { "quantity", { { "what", id }, { "measure", "purity" } } }, { "compare", "at_least" }, { "value", purity } });
		}
		act({ { "do", "goal" }, { "slot", slot }, { "name", plan_grams + " g of " + (plan_found().as_typed ? plan_target : std::string(lab_table().species(plan_species()).formula)) }, { "terms", terms } });
	}
}

auto Ui::Impl::type_plan(Ui::Key key, uint32_t codepoint) -> bool {
	if (!notebook_open || notebook_tab != 3 || plan_focus.empty()) {
		return false;
	}
	std::string *f = plan_focus == "plan:target" ? &plan_target : plan_focus == "plan:grams" ? &plan_grams : plan_focus == "plan:purity" ? &plan_purity : nullptr;
	if (f == nullptr) {
		const size_t k = static_cast<size_t>(std::atoi(plan_focus.c_str() + 11));
		if (k >= plan_yields.size()) {
			return false;
		}
		f = &plan_yields[k];
	}
	const bool formula = plan_focus == "plan:target";
	const bool ok = formula ? (std::isalnum(static_cast<int>(codepoint)) != 0 || codepoint == '(' || codepoint == ')' || codepoint == '.' || codepoint == '-' || (codepoint == ' ' && !plan_target.empty())) : ((codepoint >= '0' && codepoint <= '9') || codepoint == '.');
	const bool replacing = plan_fresh;
	plan_fresh = false;
	if (key == Ui::KeyText && ok && codepoint < 128) {
		if (replacing) {
			f->clear();
		}
		if (f->size() < (formula ? 48u : 24u)) { // (Stage 1898: a name is longer than a formula)
			*f += static_cast<char>(codepoint);
		}
		if (formula && plan_reactions.empty()) {
			const std::vector<int> choices = plan::makers(lab_reactions(), plan_species());
			if (!choices.empty()) { // its first step offered at once
				plan_reactions.push_back(choices.front());
				plan_yields.emplace_back("100");
			}
		} else if (formula) {
			plan_reactions.clear(); // another target: its route anew
			plan_yields.clear();
			const std::vector<int> choices = plan::makers(lab_reactions(), plan_species());
			if (!choices.empty()) {
				plan_reactions.push_back(choices.front());
				plan_yields.emplace_back("100");
			}
		}
	} else if (key == Ui::KeyBackspace && !f->empty()) {
		f->pop_back();
	} else if (key == Ui::KeyEnter || key == Ui::KeyEscape) {
		plan_focus.clear();
	}
	return true;
}

auto Ui::Impl::paint_planner() -> void {
	const chem::SpeciesTable &table = lab_table();
	const auto field = [&](const std::string &name, const std::string &value) {
		const Rect f = notebook_rect(name);
		rect_fill(f, rgba(24, 24, 24));
		outline(f, plan_focus == name ? GUIDE : GRID, plan_focus == name ? 2.0f : 1.0f);
		// (Stage 1898) longer than its field: its end, where it is being typed
		std::string shown = value + (plan_focus == name ? "_" : "");
		while (shown.size() > 1 && typeset::width(shown, 15.0f, typeset::Face::Regular) > f.w - 12.0f) {
			shown.erase(0, 1);
		}
		text(f.x + 6, f.y + 21, shown, INK, 15);
	};
	text(NOTEBOOK.x + 20, NOTEBOOK.y + 80, "a target, and the route to it, from the target back", DIM, 13);
	text(NOTEBOOK.x + 20, NOTEBOOK.y + 121, "target", INK, 15);
	field("plan:target", plan_target);
	field("plan:grams", plan_grams);
	text(NOTEBOOK.x + 384, NOTEBOOK.y + 121, "g", DIM, 14);
	field("plan:purity", plan_purity);
	text(NOTEBOOK.x + 494, NOTEBOOK.y + 121, "%", DIM, 14);
	const auto all = lab_reactions();
	for (size_t k = 0; k < plan_reactions.size(); ++k) {
		const std::string n = std::to_string(k);
		const float row = NOTEBOOK.y + 150 + static_cast<float>(k) * 66;
		const chem::SpeciesId asked = plan_asked(k);
		text(NOTEBOOK.x + 20, row + 14, text_of("step %.0f makes ", static_cast<double>(k + 1)) + (asked.index >= 0 ? std::string(table.species(asked).formula) : std::string("?")), INK, 14);
		button(notebook_rect("plan:prev:" + n), "<", false, 14);
		button(notebook_rect("plan:next:" + n), ">", false, 14);
		text(NOTEBOOK.x + 96, row + 42, calc::equation(table, all[static_cast<size_t>(plan_reactions[k])]), INK, 12);
		text(NOTEBOOK.x + 380, row + 14, "yield %", DIM, 13);
		field("plan:yield:" + n, plan_yields[k]);
	}
	button(notebook_rect("plan:add"), "+ step", false, 14);
	button(notebook_rect("plan:remove"), "- step", false, 14);
	const plan::Plan p = plan_now();
	float y = NOTEBOOK.y + 480;
	if (!p.ok) {
		text(NOTEBOOK.x + 20, y, p.why, DIM, 15);
	} else {
		for (size_t k = 0; k < p.extents.size(); ++k) {
			text(NOTEBOOK.x + 20, y, text_of("step %.0f: ", static_cast<double>(k + 1)) + text_of("%.5g mol of its reaction, making ", p.extents[k]) + std::string(table.species(p.made[k]).formula), INK, 14);
			y += 21;
			for (const plan::Need &need : p.needs) {
				if (need.step == static_cast<int>(k)) {
					text(NOTEBOOK.x + 40, y, text_of("%.4g g", need.g) + text_of(" (%.5g mol) of ", need.mol) + need.formula + (need.carried ? "  <- made by the next step" : ""), need.carried ? GOOD : DIM, 14);
					y += 20;
				}
			}
			y += 6;
		}
	}
	button(notebook_rect("plan:goal"), p.ok ? "set it as a goal in the outbox" : "nothing to set yet", false, 13);
}

auto Ui::Impl::paint_notebook() -> void {
	button(notebook_button(), text_of("notebook %.0f", static_cast<double>(view.notebook.size())), notebook_open, 15);
	if (!notebook_open) {
		return;
	}
	rect_fill(NOTEBOOK, PANEL_FILL);
	outline(NOTEBOOK, GLASS, 1);
	static const char *const TAB_NAMES[] = { "notebook", "calculator", "reference", "planner", "log", "metal", "pH" }; // (Stage 1368, Screen: the new three short; the tree says them whole)
	for (int k = 0; k < TAB_COUNT; ++k) {
		button(notebook_rect(TABS[k]), TAB_NAMES[k], notebook_tab == k, list_tab(k) ? 16.0f : 14.0f); // (Stage 58; Stage 1173: the log, the chart; Stage 1368: the acids, the three at 16 px)
	}
	{ // (Stage 1173) "×" in the middle of its 40 by 30, which a press takes whole; read aloud "close" (ui_a11y.cpp)
		const Rect r = notebook_rect("close");
		const float size = 22.0f, w = static_cast<float>(typeset::width("\u00d7", size, typeset::Face::Regular));
		rect_fill(r, BUTTON);
		text(r.x + (r.w - w) / 2.0f, r.y + r.h / 2.0f + size / 3.0f, "\u00d7", INK, size);
	}
	if (list_tab(notebook_tab)) {
		paint_lists();
		return;
	}
	if (notebook_tab == 1) {
		paint_calculator();
		return;
	}
	if (notebook_tab == 2) {
		paint_reference();
		return;
	}
	if (notebook_tab == 3) {
		paint_planner();
		return;
	}
	button(notebook_rect("erase"), "erase");
	button(notebook_rect("export"), "export"); // (Stage 145)
	if (view.instruments) {
		text(NOTEBOOK.x + 20, NOTEBOOK.y + 64, "by instruments: what they read", DIM, 13);
	}
	// the table: the newest at the foot, as written; (Stage 1403, Playtest: its first row's value was drawn over "export", told
	// "export 0.05 (written)") under the erase and export buttons (their foot at NOTEBOOK.y + 82), its ten rows over the plot's
	// axes (NOTEBOOK.y + 316)
	float y = NOTEBOOK.y + 100;
	const size_t shown_rows = 10, first = view.notebook.size() > shown_rows ? view.notebook.size() - shown_rows : 0;
	for (size_t i = first; i < view.notebook.size(); ++i) {
		const NoteEntry &e = view.notebook[i];
		text(NOTEBOOK.x + 20, y, when(e.ticks), DIM, 14);
		text(NOTEBOOK.x + 110, y, e.label, INK, 14);
		text(NOTEBOOK.x + 360, y, e.quantity.item.empty() ? text_of("%.6g", e.value) + (e.unit.empty() ? "" : " " + e.unit) + " (written)" : shown(e.quantity, e.value), INK, 14);
		y += 21;
	}
	if (view.notebook.empty()) {
		text(NOTEBOOK.x + 20, y, "nothing yet: choose an item, then a \"+\" under its readings", DIM, 15);
	}
	// the plot
	const std::string xs = plot_x.empty() ? "time (s)" : plot_x, ys = plot_y.empty() ? "(choose y)" : plot_y;
	button(notebook_rect("x"), "x: " + xs, false, 13);
	button(notebook_rect("tx"), std::string(transform_name(plot_tx, note_celsius(plot_x))).empty() ? "as is" : transform_name(plot_tx, note_celsius(plot_x)), plot_tx != AxisTransform::Plain, 13);
	button(notebook_rect("y"), "y: " + ys, false, 13);
	button(notebook_rect("ty"), std::string(transform_name(plot_ty, note_celsius(plot_y))).empty() ? "as is" : transform_name(plot_ty, note_celsius(plot_y)), plot_ty != AxisTransform::Plain, 13);
	button(notebook_rect("fit"), "fit", plot_fit, 13);
	// the write row (Stage 55): a number the student writes, under a label
	{
		text(NOTEBOOK.x + 20, NOTEBOOK.y + 811, "write", DIM, 15);
		const Rect fl = notebook_rect("write:label"), fv = notebook_rect("write:value");
		for (int k = 1; k <= 2; ++k) {
			const Rect &f = k == 1 ? fl : fv;
			rect_fill(f, rgba(24, 24, 24));
			outline(f, note_focus == k ? GUIDE : GRID, note_focus == k ? 2.0f : 1.0f);
			const std::string &t = k == 1 ? note_label : note_value;
			text(f.x + 8, f.y + 21, t.empty() && note_focus != k ? (k == 1 ? "label" : "number") : t + (note_focus == k ? "_" : ""), t.empty() ? DIM : INK, 15);
		}
		text(fl.x + fl.w + 10, fl.y + 21, "=", DIM, 16);
		button(notebook_rect("write"), "write", false, 14);
	}
	const Rect area = plot_area();
	rect_fill(area, rgba(24, 24, 24));
	outline(area, GRID, 1);
	const std::vector<std::pair<double, double>> pts = plot_points();
	// (Stage 301, GAME_SPEC §13.20) a pair's: the other lab's points of the same columns beside them, each lab's in its
	// colour (every command to the notebook is given to both labs)
	const std::vector<std::pair<double, double>> others = faced ? plot_pairs(other_face.view.notebook, plot_x, plot_y, plot_tx, plot_ty) : std::vector<std::pair<double, double>>{};
	const uint32_t mine = !faced ? GUIDE : ideal_shown ? RUN_B : RUN_A, theirs = ideal_shown ? RUN_A : RUN_B;
	if (!pts.empty() || !others.empty()) {
		const std::pair<double, double> at = !pts.empty() ? pts[0] : others[0];
		double x0 = at.first, x1 = x0, y0 = at.second, y1 = y0;
		for (const std::vector<std::pair<double, double>> *set : { &pts, &others }) {
			for (const auto &[qx, qy] : *set) {
				x0 = std::min(x0, qx);
				x1 = std::max(x1, qx);
				y0 = std::min(y0, qy);
				y1 = std::max(y1, qy);
			}
		}
		if (x1 - x0 < 1e-12) {
			x1 = x0 + 1.0;
		}
		if (y1 - y0 < 1e-12) {
			y1 = y0 + 1.0;
		}
		const auto sx = [&](double v) { return area.x + 10 + static_cast<float>((v - x0) / (x1 - x0)) * (area.w - 20); };
		const auto sy = [&](double v) { return area.y + area.h - 10 - static_cast<float>((v - y0) / (y1 - y0)) * (area.h - 20); };
		for (const auto &[qx, qy] : others) {
			rect_fill(Rect{ sx(qx) - 3, sy(qy) - 3, 6, 6 }, theirs);
		}
		for (const auto &[qx, qy] : pts) {
			rect_fill(Rect{ sx(qx) - 3, sy(qy) - 3, 6, 6 }, mine);
		}
		if (faced) {
			rect_fill(Rect{ area.x + area.w - 150, area.y + 10, 10, 10 }, RUN_A);
			text(area.x + area.w - 134, area.y + 20, "real", INK, 13);
			rect_fill(Rect{ area.x + area.w - 90, area.y + 10, 10, 10 }, RUN_B);
			text(area.x + area.w - 74, area.y + 20, "ideal", INK, 13);
		}
		text(area.x, area.y + area.h + 22, text_of("%.4g", x0), DIM, 13);
		text(area.x + area.w - 80, area.y + area.h + 22, text_of("%.4g", x1), DIM, 13);
		text(area.x - 56, area.y + area.h - 6, text_of("%.4g", y0), DIM, 13);
		text(area.x - 56, area.y + 14, text_of("%.4g", y1), DIM, 13);
		if (plot_fit) {
			std::vector<double> xv, yv;
			for (const auto &[qx, qy] : pts) {
				xv.push_back(qx);
				yv.push_back(qy);
			}
			const LineFit f = fit_line(xv, yv);
			if (f.ok) {
				line(sx(x0), sy(f.slope * x0 + f.intercept), sx(x1), sy(f.slope * x1 + f.intercept), WARN, 2);
				text(NOTEBOOK.x + 20, area.y + area.h + 54, text_of("slope %.6g", f.slope) + text_of(", intercept %.6g", f.intercept) + text_of(", R2 %.5f", f.r2) + text_of(" (%.0f points)", f.n), INK, 15);
			}
		}
	}
	if (const auto read = std::find_if(view.notebook.rbegin(), view.notebook.rend(), [](const NoteEntry &e) { return !e.quantity.item.empty(); });
			read != view.notebook.rend()) {
		// the last quantity recorded (Stage 55: not a number written), short of the buttons
		const std::string named = read->label.size() > 14 ? typeset::start_of(read->label, 13) + "." : read->label;
		text(NOTEBOOK.x + 20, NOTEBOOK.y + 1000, "log " + named + ":", DIM, 14);
		button(notebook_rect("log:1"), "1 s", false, 13);
		button(notebook_rect("log:5"), "5 s", false, 13);
		button(notebook_rect("log:30"), "30 s", false, 13);
		button(notebook_rect("unlog"), "stop", false, 13);
	}
	float ly = NOTEBOOK.y + 940;
	for (const NoteLogger &l : view.loggers) {
		text(NOTEBOOK.x + 20, ly, "logging " + l.label + text_of(" every %.0f s", l.every_s), WARN, 14);
		ly -= 20;
	}
	paint_export_panel(); // (Stage 205) over the rest
}

// (Stage 205, GAME_SPEC §13.9) the export panel: a box a format, then "save to..." (the host asks where)
auto Ui::Impl::paint_export_panel() -> void {
	if (!export_open) {
		return;
	}
	const Rect box = notebook_rect("export:panel");
	rect_fill(box, PANEL_FILL);
	outline(box, GLASS, 1);
	text(box.x + 12, box.y + 22, "save which formats", DIM, 14);
	static const char *const LABELS[] = { "lab report: Word", "lab report: HTML (a browser)", "lab report: Markdown", "lab report: LaTeX", "data: CSV (a spreadsheet)", "data: JSON",
		"the plot: SVG" };
	for (int k = 0; k < EXPORT_FORMAT_COUNT; ++k) {
		button(notebook_rect(std::string("format:") + EXPORT_FORMATS[k]), std::string(export_on[static_cast<size_t>(k)] ? "[x] " : "[ ] ") + LABELS[k], export_on[static_cast<size_t>(k)], 13);
	}
	const bool any = std::find(export_on.begin(), export_on.end(), true) != export_on.end();
	button(notebook_rect("save"), any ? "save to..." : "choose a format", false, 14);
}

} // namespace lab
