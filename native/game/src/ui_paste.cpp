// (Stage 1861, GAME_SPEC §13.3 Pasting) text from outside into the field being typed in. What a field takes is its own typing's
// rule (Impl::type), so a paste is its characters typed one by one: kept in a journal and a recorded tutorial as typing is.
// Here: which field is being typed in, and the text made fit for one.
#include "lab/text_metrics.hpp"
#include "ui_impl.hpp"

namespace lab {

namespace {

constexpr size_t PASTE_MOST = 800; // characters: the longest field's (a tutorial's text), whatever the clipboard holds

// a character as a keyboard has it, for a field of plain letters: a formula's small figures, a typesetter's quotes and dashes
char32_t keyed(char32_t c) {
	if (c >= U'\u2080' && c <= U'\u2089') {
		return U'0' + (c - U'\u2080');
	}
	if (c >= U'\u2074' && c <= U'\u2079') {
		return U'0' + (c - U'\u2070');
	}
	switch (c) {
		case U'\u2070': return U'0';
		case U'\u00b9': return U'1';
		case U'\u00b2': return U'2';
		case U'\u00b3': return U'3';
		case U'\u2018':
		case U'\u2019': return U'\'';
		case U'\u201c':
		case U'\u201d': return U'"';
		case U'\u2010':
		case U'\u2011':
		case U'\u2012':
		case U'\u2013':
		case U'\u2014':
		case U'\u2212':
		case U'\u207b':
		case U'\u208b': return U'-';
		default: return c;
	}
}

bool digit(char32_t c) {
	return c >= U'0' && c <= U'9';
}

// one line: breaks, tabs and the wide and narrow spaces a single space each run, none at its ends
std::u32string one_line(std::string_view utf8) {
	std::u32string out;
	for (const char32_t c : typeset::decode(utf8.substr(0, 16 * PASTE_MOST))) {
		const bool space = c <= U' ' || c == U'\u0085' || c == U'\u00a0' || (c >= U'\u2000' && c <= U'\u200a') || c == U'\u2028' || c == U'\u2029' || c == U'\u202f' || c == U'\u3000';
		if (!space) {
			out += c;
		} else if (!out.empty() && out.back() != U' ') {
			out += U' ';
		}
	}
	if (!out.empty() && out.back() == U' ') {
		out.pop_back();
	}
	return out;
}

// the number a text begins with, what follows it (a unit) left; "" where it is none the field can take whole: a comma in it may
// part thousands or decimals, and half a number would be another number
std::u32string number_in(const std::u32string &text, bool sign, bool exponent, size_t most) {
	std::u32string n;
	size_t k = 0;
	const auto at = [&](size_t i) { return i < text.size() ? keyed(text[i]) : U'\0'; };
	if (at(k) == U'-' || at(k) == U'+') {
		if (at(k) == U'-') {
			if (!sign) {
				return {};
			}
			n += U'-';
		}
		++k;
	}
	size_t figures = 0;
	bool point = false, power = false;
	for (; digit(at(k)) || (at(k) == U'.' && !point); ++k) {
		point = point || at(k) == U'.';
		figures += digit(at(k)) ? 1 : 0;
		n += at(k);
	}
	const size_t whole = std::min(n.find(U'.'), n.size()); // (its length before the point)
	if (figures == 0 || ((at(k) == U',' || at(k) == U'.') && digit(at(k + 1)))) {
		return {};
	}
	if (at(k) == U'e' || at(k) == U'E') {
		const size_t to = at(k + 1) == U'-' || at(k + 1) == U'+' ? k + 2 : k + 1;
		if (digit(at(to))) {
			if (!exponent) {
				return {};
			}
			power = true;
			n += U'e';
			if (at(k + 1) == U'-') {
				n += U'-';
			}
			for (k = to; digit(at(k)); ++k) {
				n += at(k);
			}
		}
	}
	if (n.size() > most) { // the field holds so many signs: its last decimals go, its size never
		return power || whole > most ? std::u32string() : n.substr(0, most);
	}
	return n;
}

} // namespace

// The field the next character typed goes to, in Impl::type's own order (a field added there is added here: test_paste.cpp).
auto Ui::Impl::field_typed() const -> TypedField {
	constexpr TypedField PLAIN{ TypedField::Plain }, WORDS{ TypedField::Words };
	const auto number = [](size_t most, bool exponent, bool sign) { return TypedField{ TypedField::Number, sign, exponent, most }; };
	if (Rect r; !relabel_of.empty() && relabel_rect(selected, r) && relabel_of == id(selected)) {
		return PLAIN;
	}
	const Author::Inspect &in = author.inspect;
	if (author.on && author.tutoring && in.field.rfind("tutor:", 0) == 0) {
		return WORDS;
	}
	if (const int i = inspected(); !in.field.empty() && (i >= 0 || bench_inspected()) && in.item == (i >= 0 ? id(i) : std::string())) {
		return inspects_number(in.field) ? number(16, true, in.field == "inspect:celsius") : WORDS;
	}
	if (author.on && author.naming) {
		return PLAIN;
	}
	if (menu) {
		if (menu_models) {
			return {};
		}
		if (menu_packs) {
			return pack_naming ? PLAIN : TypedField{};
		}
		if (menu_settings) {
			return laws_typing || settings_naming ? PLAIN : TypedField{};
		}
		return menu_replays && !library_typing ? TypedField{} : PLAIN;
	}
	if (search_focus != 0) {
		return PLAIN;
	}
	if (page_shown() && (pred_picking || !page_focus.empty())) {
		return pred_picking ? PLAIN : number(14, true, true);
	}
	if (comp_focus && compendium_shown()) {
		return PLAIN;
	}
	if (const size_t k = static_cast<size_t>(std::max(guess_focus, 0)); predict_shown() && guess_focus >= 0 && !(k < predictions.size() && predictions[k])) {
		return number(16, true, true);
	}
	if (report_active() && report_focus >= 0 && tutorial->report()[static_cast<size_t>(report_focus)].choices.empty()) {
		return number(16, true, true);
	}
	if (notebook_open && notebook_tab == 3 && !plan_focus.empty()) {
		return plan_focus == "plan:target" ? PLAIN : number(24, false, false);
	}
	if (notebook_open && notebook_tab == 1 && calc_focus >= 0) {
		if (const std::vector<CalcField> fields = calc_fields_of(); calc_focus < static_cast<int>(fields.size())) {
			return fields[static_cast<size_t>(calc_focus)].formula ? PLAIN : number(24, true, true);
		}
	}
	if (notebook_open && note_focus != 0) {
		return note_focus == 1 ? PLAIN : number(16, true, true);
	}
	if (draft.edit != Draft::None) {
		return focus < 0 ? TypedField{} : focus == 6 ? WORDS : focus == 2 ? PLAIN : number(16, false, focus < 2 || focus >= 10); // (2: a timer's m:ss)
	}
	if (panel) {
		return from >= 0 && (view.items[static_cast<size_t>(from)].kind == "burner" || has_chip("drop")) ? TypedField{} : number(9, false, false);
	}
	if (Rect v, a; selected >= 0 && selected < static_cast<int>(view.items.size()) && (supply_rects(selected, v, a) || hold_rects(selected, v, a))) {
		return number(7, false, false);
	}
	return {};
}

// The text typed into the field: false, and why, where there is no field or nothing of it fits.
auto Ui::Impl::paste(std::string_view utf8) -> void {
	const TypedField field = field_typed();
	if (field.kind == TypedField::None) {
		message = "click a text field first, then paste";
		return;
	}
	const std::u32string line = one_line(utf8);
	std::u32string fit;
	if (field.kind == TypedField::Number) {
		fit = number_in(line, field.sign, field.exponent, field.most);
	} else {
		for (const char32_t c : line) {
			const char32_t as = field.kind == TypedField::Plain ? keyed(c) : c;
			if (as >= 32 && (field.kind == TypedField::Plain ? as < 127 : typeset::holds(as, typeset::Face::Regular)) && fit.size() < PASTE_MOST) {
				fit += as;
			}
		}
	}
	if (fit.find_first_not_of(U' ') == std::u32string::npos) {
		message = line.empty() ? "the clipboard holds no text" : field.kind == TypedField::Number ? "what was copied is no number this field takes" : "what was copied has no letters this field takes";
		return;
	}
	for (const char32_t c : fit.substr(fit.find_first_not_of(U' '))) {
		recorded("k", { static_cast<double>(Ui::KeyText), static_cast<double>(c) });
		if (tutor_rec) {
			tutor_rec->typed(utf8_text(static_cast<uint32_t>(c)));
		}
		type(Ui::KeyText, static_cast<uint32_t>(c));
	}
}

void Ui::paste(std::string_view utf8) {
	if (impl_->woken()) {
		return;
	}
	if (impl_->kept_for_later([this, text = std::string(utf8)] { paste(text); })) { // (Stage 527)
		return;
	}
	impl_->collect();
	if (impl_->side_by || impl_->mini_asking || !impl_->keep_question.empty()) {
		return; // (a question stands, or no lab: no key is a field's)
	}
	impl_->paste(utf8);
	if (impl_->tutor_rec) {
		impl_->tutor_rec->held(impl_->carrying);
	}
	impl_->follow();
}

} // namespace lab
