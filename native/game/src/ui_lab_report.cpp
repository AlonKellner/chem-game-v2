// The lab report (Stage 205, GAME_SPEC §13.9, docs/TDD_205_LAB_REPORT.md §2.2): the screen's lab, notebook, plot,
// report and procedure as one document a student hands in
#include "ui_impl.hpp"

#include "lab/shares.hpp"
#include "lab/report_doc.hpp"

#include <algorithm>
#include <set>

namespace lab {

namespace {

using namespace doc;

std::string spaced(std::string s) {
	std::replace(s.begin(), s.end(), '_', ' ');
	return s;
}

std::string grams(double g) {
	char buffer[32];
	std::snprintf(buffer, sizeof buffer, g >= 10.0 ? "%.2f g" : g >= 0.01 ? "%.3f g" : "%.3g g", g);
	return buffer;
}

// a vessel as the equipment lists it: its glassware and size, or its kind
std::string what_it_is(const ItemView &item) {
	std::string out = !item.glassware.empty() ? spaced(item.glassware) : spaced(item.kind);
	const double ml = item.nominal_ml > 0.0 ? item.nominal_ml : item.volume_ml;
	if (ml > 0.0) {
		char buffer[32];
		std::snprintf(buffer, sizeof buffer, ", %g mL", ml);
		out += buffer;
	}
	return out;
}

// what it holds, as materials are listed (its wall and its gas not counted)
std::string held(const ItemView &item, bool secret) {
	if (secret) {
		return "(not told)"; // (Stage 1170, R-LESSON-2)
	}
	std::string out;
	for (const SubstanceView &s : item.contents) {
		if (s.wall || s.phase == 'g' || s.g < 0.0005) {
			continue;
		}
		out += (out.empty() ? "" : ", ") + spaced(s.species) + " " + grams(s.g);
	}
	return out.empty() ? "(empty)" : out;
}

Document report_of(const Ui::Impl &m) {
	const LabView &view = m.view;
	const Ui::Impl::Experiment *experiment = m.shown_k >= 0 && m.shown_k < static_cast<int>(m.catalogue.size()) ? &m.catalogue[static_cast<size_t>(m.shown_k)] : nullptr;
	const std::vector<ProcedureEntry> procedure = m.procedure();
	Document d;
	d.title = experiment != nullptr ? experiment->title : std::string("A lab report");
	Table who; // (for the student to fill in: the journal holds no names and no dates)
	who.header = { "Name", "Date" };
	who.align = "ll";
	who.rows.push_back({ { text(" ") }, { text(" ") } });
	d.blocks.push_back(who);
	d.blocks.push_back(Paragraph{ { emph("Written by the game from what was done (its journal), at " + clock_text(view.ticks) + " of the lab's clock.") } });

	// ---- the aim
	d.blocks.push_back(Heading{ 1, "Aim" });
	d.blocks.push_back(Paragraph{ { text(experiment != nullptr && !experiment->summary.empty() ? experiment->summary : "(the aim, in your words)") } });

	// ---- the equipment and materials: the items the procedure named, each supply taken by what it held
	std::vector<std::string> used, taken;
	for (const ProcedureEntry &e : procedure) {
		if (!e.ok) {
			continue;
		}
		const json c = json::parse(e.command, nullptr, false);
		if (!c.is_object()) {
			continue;
		}
		for (const auto &[key, value] : c.items()) {
			if (value.is_string() && key != "do" && std::find(used.begin(), used.end(), value.get<std::string>()) == used.end()) {
				used.push_back(value.get<std::string>());
			}
		}
		if (c.value("do", "") == "take" && c.contains("supply")) {
			taken.push_back(c.at("supply").get<std::string>());
		}
	}
	Table equipment;
	equipment.caption = "Equipment";
	equipment.header = { "item", "what it is", "it held" };
	equipment.align = "lll";
	for (const std::string &id : used) {
		const auto it = std::find_if(view.items.begin(), view.items.end(), [&](const ItemView &i) { return i.id == id && i.place != "cabinet"; });
		if (it == view.items.end()) {
			continue;
		}
		// what it held as it was taken: the supply's own, else as it is now
		const auto supply = std::find_if(view.items.begin(), view.items.end(), [&](const ItemView &i) { return i.id == id && i.place == "cabinet"; });
		const bool was_taken = std::find(taken.begin(), taken.end(), id) != taken.end();
		equipment.rows.push_back({ { name(id) }, { text(what_it_is(*it)) }, { text(held(was_taken && supply != view.items.end() ? *supply : *it, m.lab_view.secret)) } });
	}
	d.blocks.push_back(Heading{ 1, "Equipment and materials" });
	if (equipment.rows.empty()) {
		d.blocks.push_back(Paragraph{ { text("(none named in the procedure)") } });
	} else {
		d.blocks.push_back(equipment);
	}
	// the instruments, as each states its readings (GAME_SPEC §13.9: a, r, u = sqrt(a^2/3 + r^2/12))
	Table instruments;
	instruments.caption = "Instruments, as each states its readings";
	instruments.header = { "instrument", "error a", "resolution r", "standard uncertainty u" };
	instruments.align = "lrrr";
	std::set<std::string> listed;
	for (const NoteEntry &e : view.notebook) {
		const exports::EntryRead r = exports::entry_read(view, e);
		if (r.stated && listed.insert(r.stated->instrument + "|" + e.unit).second) {
			const auto three = [&](double v) {
				char buffer[32];
				std::snprintf(buffer, sizeof buffer, "%.3g", v);
				return value({ v, std::nan(""), e.unit, buffer });
			};
			instruments.rows.push_back({ { text(r.stated->instrument) }, { three(r.stated->error) }, { three(r.stated->resolution) }, { three(r.stated->uncertainty()) } });
		}
	}
	if (!instruments.rows.empty()) {
		d.blocks.push_back(instruments);
	}

	// ---- the procedure
	d.blocks.push_back(Heading{ 1, "Procedure" });
	const std::vector<ProcedureLine> lines = procedure_lines(procedure);
	if (lines.empty()) {
		d.blocks.push_back(Paragraph{ { text("(nothing was done to the lab while its journal was kept)") } });
	} else {
		List steps;
		steps.ordered = true;
		for (const ProcedureLine &l : lines) {
			Runs r{ emph(clock_text(l.from) + (l.to > l.from ? "–" + clock_text(l.to) : l.to < 0 ? " on" : "")), text(" ") };
			r.insert(r.end(), l.runs.begin(), l.runs.end());
			steps.items.push_back(std::move(r));
		}
		d.blocks.push_back(steps);
	}

	// ---- the data: the notebook's entries (the newest 200)
	d.blocks.push_back(Heading{ 1, "Data" });
	if (view.notebook.empty()) {
		d.blocks.push_back(Paragraph{ { text("(the notebook holds no entries)") } });
	} else {
		constexpr size_t MOST = 200;
		Table data;
		data.caption = "The notebook";
		data.header = { "time", "label", "value", "read by" };
		data.align = "rlrl";
		const size_t from = view.notebook.size() > MOST ? view.notebook.size() - MOST : 0;
		for (size_t i = from; i < view.notebook.size(); ++i) {
			const NoteEntry &e = view.notebook[i];
			const exports::EntryRead r = exports::entry_read(view, e);
			doc::Quantity q{ e.value, r.stated ? r.stated->uncertainty() : std::nan(""), e.unit, r.shown };
			data.rows.push_back({ { text(clock_text(e.ticks)) }, { text(e.label) }, { value(q) },
				{ text(r.stated ? r.stated->instrument : r.source == "truth" ? "exact (the model)" : r.source) } });
		}
		if (from > 0) {
			d.blocks.push_back(Paragraph{ { text("The newest " + std::to_string(MOST) + " of " + std::to_string(view.notebook.size()) + " entries; every one is in notebook.csv.") } });
		}
		d.blocks.push_back(data);
	}
	if (!m.plot_y.empty()) {
		const exports::Plot p = m.plot_export();
		if (!p.points.empty()) {
			d.blocks.push_back(Figure{ p, p.y_label + " against " + p.x_label, "plot.svg" });
		}
	}

	// ---- the results: the report's items (the truth only once checked, as Stage 145's export)
	const std::vector<exports::ReportRow> rows = m.report_rows();
	if (!rows.empty()) {
		d.blocks.push_back(Heading{ 1, "Results" });
		Table results;
		results.header = { "item", "answer", "prediction", "checked" };
		results.align = "lrrl";
		for (const exports::ReportRow &r : rows) {
			std::string answer = r.answer;
			if (!r.choices.empty()) {
				answer.clear();
				for (size_t i = 0; i < r.choices.size() && i < r.picked.size(); ++i) {
					answer += r.picked[i] ? (answer.empty() ? "" : "; ") + r.choices[i] : std::string();
				}
			}
			std::string checked = !r.checked ? (r.why.empty() ? "not yet" : r.why) : r.within ? "within" : "not within";
			if (r.checked && r.truth) {
				char buffer[64];
				std::snprintf(buffer, sizeof buffer, " (the model: %.6g %s)", *r.truth, r.unit.c_str());
				checked += buffer;
			}
			results.rows.push_back({ { text(r.label) }, { text(answer.empty() ? "—" : answer + (r.unit.empty() || !r.choices.empty() ? "" : " " + r.unit)) },
				{ r.prediction ? value({ *r.prediction, std::nan(""), r.unit, {} }) : text("—") }, { text(checked) } });
		}
		d.blocks.push_back(results);
	}
	d.blocks.push_back(Heading{ 1, "Discussion" });
	if (experiment != nullptr && !m.trust_data.shares.empty()) { // (Stage 332, GAME_SPEC §13.7 Each reason's share) where it was measured
		shares::Shares all;
		std::string no;
		const auto it = shares::read(m.trust_data.shares, all, no) ? all.find(experiment->id) : all.end();
		if (it != all.end() && it->second.unmeasured.empty()) {
			d.blocks.push_back(Paragraph{ { text("What makes this method miss, measured in its strict run (the experiment as its tutorial plays it, not this session):") } });
			shares::blocks(&it->second, d.blocks);
		}
	}
	d.blocks.push_back(Paragraph{ { text("(what the results mean, their uncertainty, and what could be done better)") } });

	// ---- the appendix: what the lab refused, and its warnings
	Table refused;
	refused.caption = "Refused";
	refused.header = { "time", "what was asked", "why" };
	refused.align = "rll";
	for (const ProcedureEntry &e : procedure) {
		if (!e.ok) {
			refused.rows.push_back({ { text(clock_text(e.ticks)) }, procedure_worded(e.command), { text(e.reason + (e.count > 1 ? " (" + std::to_string(e.count) + " times)" : "")) } });
		}
	}
	Table warned;
	warned.caption = "Warnings";
	warned.header = { "time", "about", "the lab said" };
	warned.align = "rll";
	for (const Notice &n : view.notices) {
		if (n.level >= Notice::Warning) {
			warned.rows.push_back({ { text(clock_text(n.ticks)) }, { n.item.empty() ? text("the lab") : name(n.item) }, { text(std::string(level_name(n.level)) + ": " + n.says) } });
		}
	}
	if (!refused.rows.empty() || !warned.rows.empty()) {
		d.blocks.push_back(Heading{ 1, "Appendix" });
		if (!refused.rows.empty()) {
			d.blocks.push_back(refused);
		}
		if (!warned.rows.empty()) {
			d.blocks.push_back(warned);
		}
	}
	return d;
}

} // namespace

doc::Document Ui::lab_report() const {
	impl_->collect();
	return impl_->lab_report();
}

doc::Document Ui::Impl::lab_report() const {
	return report_of(*this);
}

} // namespace lab
