// Models on the screen (Stage 1207, GAME_SPEC §13.7 "A model"; docs/TDD_1207_MODEL_SWITCH.md; docs/roadmap/MODELS.md §7,
// §8): the list's "models" panel, in its place as the packs' is. The installed models, the official first (the build's
// own tables) and then each the catalogue names (its chem-model/1 manifest beside it, data/models/<id>/model.json), the
// one the bench runs on marked; one chosen opens the bench again, fresh, on it (its tables read through the catalogue's
// reader, chemdata::load_model, and kept), and says so; while it is not the official, the top bar names it.
// (Stage 1225, MODELS.md §3.2: the check at load) A model this engine does not read (chemdata::engine_reads), or whose
// data chem_tables refuses when it is first chosen, is listed with the reason and cannot be chosen; one whose files'
// hash is not the one its manifest records is listed and said "modified since it was made", and opens.
#include "ui_impl.hpp"

#include "lab/sha256.hpp"

#include <cstdio>

namespace lab {

namespace {

using json = nlohmann::json;
using Widget = Ui::Impl::InspectWidget;

std::string number(double v) {
	char out[32];
	std::snprintf(out, sizeof out, "%.6g", v);
	return out;
}

std::string named(const chemdata::Model &m) {
	return m.title + " " + m.version;
}

} // namespace

auto Ui::Impl::read_models(const json &doc, const std::function<std::optional<std::string>(const std::string &path)> &read) -> void {
	const std::string current = models[static_cast<size_t>(model_k)].model.id;
	std::vector<InstalledModel> listed{ models.front() };
	for (const json &p : doc.value("models", json::array())) {
		InstalledModel m;
		m.path = p.get<std::string>();
		m.model.id = m.path;
		m.model.title = m.path;
		const std::optional<std::string> text = read ? read(m.path) : std::nullopt;
		if (!text) {
			m.refused = "its manifest cannot be read";
		} else if (chemdata::Model read_in; !chemdata::read_model(*text, read_in, m.refused)) {
			// (refused: listed with the reason, never chosen)
		} else {
			m.model = std::move(read_in);
			m.model.identity = manifest_sha256(*text); // (Stage 1225) its identity: its files' bytes
			if (std::string why; !chemdata::engine_reads(m.model.engine, why)) {
				m.refused = why; // ("needs engine 2.x; this is 1.0")
			}
			if (!m.model.hash.empty() && m.model.hash != m.model.identity) {
				m.modified = "modified since it was made";
			}
		}
		// one read before of the same manifest keeps its tables (the labs on them stand on them)
		for (const InstalledModel &was : models) {
			if (was.path == m.path && was.set && was.model.id == m.model.id && was.model.identity == m.model.identity) {
				m.set = was.set;
			}
		}
		listed.push_back(std::move(m));
	}
	models = std::move(listed);
	model_k = 0;
	for (size_t k = 0; k < models.size(); ++k) {
		if (models[k].model.id == current && models[k].refused.empty()) {
			model_k = static_cast<int>(k);
		}
	}
	models_read = read;
}

auto Ui::Impl::models_layout() const -> std::vector<InspectWidget> {
	std::vector<Widget> out;
	const Rect m = menu_rect();
	const float x = m.x + 24, w = m.w - 48;
	const auto label = [&](float y, const std::string &s, uint32_t color = DIM, float size = 15) { out.push_back(Widget{ "", Rect{ x, y, w, 0 }, Widget::Text, s, "", false, color, size }); };
	float y = m.y + 92;
	label(y, "Models: the data the lab runs on", INK, 18);
	y += 24;
	label(y, "The official model is the game's own data; another is the official with the changes it declares, each with why.");
	y += 34;
	for (size_t k = 0; k < models.size(); ++k) {
		const InstalledModel &e = models[k];
		const bool current = static_cast<int>(k) == model_k;
		out.push_back(Widget{ "models:" + e.model.id, Rect{ x, y, w * 0.75f, 34 }, Widget::Button, (current ? "[current] " : "") + named(e.model), "", current });
		y += 52;
		label(y - 6, !e.refused.empty() ? "cannot be chosen: " + e.refused : e.model.summary + (e.modified.empty() ? std::string() : " (" + e.modified + ")"), !e.refused.empty() ? BAD : e.modified.empty() ? DIM : WARN);
		y += 18;
		for (const chemdata::Patch &p : e.model.patches) {
			label(y, "  " + p.at + ": " + number(p.from) + " to " + number(p.to) + " (" + p.why + ")", DIM, 13);
			y += 18;
		}
		y += 16;
	}
	y += 8;
	label(y, "Choosing one opens the bench again, fresh, on it: the run so far is left, and its steps begin again.");
	return out;
}

auto Ui::Impl::models_rect(std::string_view what, Rect &r) const -> bool {
	if (what == "menu:models") {
		r = models_button();
		return menu;
	}
	if (!menu || !menu_models || what.substr(0, 7) != "models:") {
		return false;
	}
	for (const Widget &w : models_layout()) {
		if (!w.name.empty() && w.name == what) {
			r = w.r;
			return true;
		}
	}
	return false;
}

auto Ui::Impl::models_press(float x, float y) -> bool {
	if (models_button().has(x, y)) {
		menu_models = !menu_models;
		menu_packs = false;
		menu_settings = false;
		menu_replays = false;
		return true;
	}
	if (!menu_models) {
		return false;
	}
	if (packs_button().has(x, y) || settings_button().has(x, y) || replays_button().has(x, y)) {
		return false; // (the list's other panels: each closes this one)
	}
	for (const Widget &w : models_layout()) {
		if (w.name.empty() || !w.r.has(x, y)) {
			continue;
		}
		for (size_t k = 0; k < models.size(); ++k) {
			if (w.name == "models:" + models[k].model.id) {
				std::string why;
				if (!choose_model(static_cast<int>(k), why)) {
					message = why;
				}
			}
		}
		return true;
	}
	return true; // (the panel's own: a press elsewhere in the list is nothing)
}

// MODELS.md §7: a fresh open of the same bench on the model chosen, said on the screen; its tables read once and kept
auto Ui::Impl::choose_model(int k, std::string &why) -> bool {
	InstalledModel &e = models[static_cast<size_t>(k)];
	if (!e.refused.empty()) {
		why = "the model " + e.model.title + " cannot be chosen: " + e.refused;
		return false;
	}
	if (k == model_k) {
		message = "the bench runs on the " + e.model.title + " model already";
		set_menu(false);
		return true;
	}
	std::vector<std::string> warnings;
	if (k > 0 && !e.set) {
		if (!models_read) {
			why = "the model " + e.model.title + ": its files cannot be read (no catalogue's reader)";
			return false;
		}
		chemdata::Files files;
		files.where = "data/";
		files.read = [read = models_read](std::string_view name, std::string &text) {
			const std::optional<std::string> got = read(std::string(name));
			if (got) {
				text = *got;
			}
			return got.has_value();
		};
		e.set = chemdata::load_model(files, e.model, why, &warnings);
		if (!e.set) {
			e.refused = why; // (Stage 1225, MODELS.md §3.2: the reader's words, listed from now on)
			why = "the model " + e.model.title + " cannot be chosen: " + why;
			return false;
		}
		tables_kept.push_back(e.set);
	}
	if (!open_again(k == 0 ? builtin_tables() : tables_of(*e.set), "choose", why)) {
		why = "the bench does not open on the " + e.model.title + " model: " + why;
		return false;
	}
	model_k = k;
	set_menu(false);
	model_said = "The bench opened again, fresh, on the " + e.model.title + " model (" + e.model.summary + ")." + (e.modified.empty() ? std::string() : " It is " + e.modified + ".") +
			(warnings.empty() ? std::string() : " " + warnings.front());
	model_said_at = a11y_clock;
	return true;
}

auto Ui::Impl::paint_models() -> void {
	for (const Widget &w : models_layout()) {
		if (w.kind == Widget::Button) {
			button(w.r, w.label, w.on, 15);
		} else {
			text(w.r.x, w.r.y, w.label, w.color, w.size);
		}
	}
}

// while the bench runs on a model not the official, the top bar names it, under the experiments' button; a choice
// just made is said beside it, under the bar's next buttons, for MODEL_SAID_S
auto Ui::Impl::paint_model_named() -> void {
	const float y = menu_button().y + menu_button().h + 12;
	if (model_k != 0) {
		text(menu_button().x + 4, y, "model: " + named(models[static_cast<size_t>(model_k)].model), WARN, 12);
	}
	if (!model_said.empty() && a11y_clock - model_said_at < MODEL_SAID_S) {
		text(pause_rect().x, y, model_said, GUIDE, 12);
	}
}

} // namespace lab
