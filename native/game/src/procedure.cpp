// The procedure (Stage 205, GAME_SPEC §13.9, docs/TDD_205_LAB_REPORT.md §2.3): what the journal kept of each command,
// merged and worded as a lab report tells what was done
#include "lab/procedure.hpp"

#include "lab/lab.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <optional>

namespace lab {

using json = nlohmann::json;

namespace {

json parsed(std::string_view text) {
	json c = json::parse(text, nullptr, false, true);
	return c.is_object() ? c : json::object();
}

std::string str(const json &c, const char *key) {
	const auto it = c.find(key);
	return it != c.end() && it->is_string() ? it->get<std::string>() : std::string();
}

std::optional<double> num(const json &c, const char *key) {
	const auto it = c.find(key);
	return it != c.end() && it->is_number() ? std::optional<double>(it->get<double>()) : std::nullopt;
}

bool flag(const json &c, const char *key, bool otherwise) {
	const auto it = c.find(key);
	return it != c.end() && it->is_boolean() ? it->get<bool>() : otherwise;
}

// (Stage 546) which of the centrifuges a command names
const char *spinner(const json &c) {
	return c.contains("analytical_ultracentrifuge") ? "analytical_ultracentrifuge" : c.contains("ultracentrifuge") ? "ultracentrifuge" : "centrifuge";
}

std::string printed(const char *format, double value) {
	char buffer[64];
	std::snprintf(buffer, sizeof buffer, format, value);
	return buffer;
}

// the keys that name a vessel matter moves out of or into
constexpr const char *VESSEL_KEYS[] = { "from", "to", "item", "vessel", "over", "of" };

// kinds of command moved by hand a frame at a time, or set again and again: like ones in a row, naming the same
// things, are one step (the last's values)
bool continuous(const std::string &verb, const json &c) {
	static const char *const KINDS[] = { "plunger", "set", "tune", "thermal", "frame", "probe", "valve", "collar", "holder", "move", "supply", "divider", "cap" };
	if (verb == "pour") {
		return c.contains("rate");
	}
	return std::any_of(std::begin(KINDS), std::end(KINDS), [&](const char *k) { return verb == k; });
}

// the same things named (every string the command holds)
bool same_names(const json &a, const json &b) {
	for (const json *x : { &a, &b }) {
		const json &y = x == &a ? b : a;
		for (const auto &[key, value] : x->items()) {
			if (value.is_string() && (!y.contains(key) || y.at(key) != value)) {
				return false;
			}
		}
	}
	return true;
}

const ProcedureEntry::Held *held_of(const ProcedureEntry &e, const std::string &item) {
	for (const ProcedureEntry::Held &h : e.held) {
		if (h.item == item) {
			return &h;
		}
	}
	return nullptr;
}

std::string amount_ml(double ml) {
	return printed(ml >= 10.0 ? "%.1f mL" : ml >= 1.0 ? "%.2f mL" : "%.3f mL", ml);
}

std::string amount_g(double g) {
	return printed(g >= 10.0 ? "%.2f g" : "%.3f g", g);
}

std::string duration(double seconds) {
	if (seconds < 60.0) {
		return printed("%.0f s", seconds);
	}
	const long minutes = std::lround(seconds / 60.0);
	if (minutes < 60) {
		return std::to_string(minutes) + " min";
	}
	return std::to_string(minutes / 60) + " h" + (minutes % 60 != 0 ? " " + std::to_string(minutes % 60) + " min" : std::string());
}

using doc::emph;
using doc::name;
using doc::text;

// what moved out of a vessel between two readings of it: "25.0 mL of water", "1.20 g of malachite", or nothing
doc::Runs moved(const ProcedureEntry::Held *before, const ProcedureEntry::Held *after) {
	if (before == nullptr || after == nullptr) {
		return {};
	}
	const double ml = before->before_ml - after->after_ml, g = before->before_g - after->after_g;
	std::string amount = ml >= 0.0005 ? amount_ml(ml) : g >= 0.0005 ? amount_g(g) : std::string();
	if (amount.empty()) {
		return {};
	}
	return { text(amount + (before->what.empty() ? std::string() : " of " + before->what) + " ") };
}

// a command's own words (a step that is not merged with another)
doc::Runs worded(const json &c) {
	const std::string verb = str(c, "do");
	const auto n = [&](const char *key) { return name(str(c, key)); };
	if (verb == "take") {
		return { text("took "), n("supply"), text(c.contains("at") ? " onto the bench" : " into Storage") };
	}
	if (verb == "place") {
		return { text("set "), n("item"), text(" on the bench") };
	}
	if (verb == "move") {
		doc::Runs r{ text("moved ") };
		const json &items = c.value("items", json::array());
		for (size_t i = 0; i < items.size(); ++i) {
			r.push_back(text(i == 0 ? "" : i + 1 == items.size() ? " and " : ", "));
			r.push_back(name(items[i].is_string() ? items[i].get<std::string>() : std::string()));
		}
		return r;
	}
	if (verb == "stow") {
		return { text("put "), n("item"), text(" away in Storage") };
	}
	if (verb == "trash") {
		return { text("threw "), n("item"), text(" away") };
	}
	if (verb == "empty_trash") {
		return { text("emptied the trash") };
	}
	if (verb == "restore") {
		return { text("took "), n("item"), text(" back from the trash") };
	}
	if (verb == "part") {
		return { text("set out a " + str(c, "kind") + " "), n("id") };
	}
	if (verb == "scrap") {
		return { text("put "), n("part"), text(" away") };
	}
	if (verb == "sense") {
		return { text("set "), n("part"), text(" to read "), n("item") };
	}
	if (verb == "unsense") {
		return { text("stopped "), n("part"), text(" reading") };
	}
	if (verb == "wire" || verb == "unwire") {
		return { text(verb == "wire" ? "wired " : "unwired "), n("from"), text(verb == "wire" ? " to " : " from "), n("to") };
	}
	if (verb == "lead" || verb == "unlead") {
		return { text(verb == "lead" ? "joined " : "took the lead from "), n("a"), text(verb == "lead" ? " and " : " to "), n("b"), text(verb == "lead" ? " by a lead" : "") };
	}
	if (verb == "reset") {
		return { text("reset "), n("timer") };
	}
	if (verb == "ack") {
		return { text("silenced "), n("alarm") };
	}
	if (verb == "light") {
		return { text("lit "), n("burner") };
	}
	if (verb == "snuff") {
		return { text("put out "), n("burner") };
	}
	if (verb == "valve") {
		return { text("set the gas of "), n("burner"), text(" to " + (num(c, "to") ? printed("%.0f%%", *num(c, "to") * 100.0) : str(c, "to"))) };
	}
	if (verb == "button") { // (Stage 608)
		const json *held = c.contains("held") ? &c.at("held") : nullptr;
		return { text(held != nullptr && held->is_boolean() && held->get<bool>() ? "pressed and held the button of " : "let go of the button of "), n("burner") };
	}
	if (verb == "collar") { // (Stage 523)
		return { text("set the air of "), n("burner"), text(num(c, "to") ? " to " + printed("%.0f%%", *num(c, "to") * 100.0) : std::string(" to follow its gas")) };
	}
	if (verb == "weigh") {
		return { text("weighed "), n("vessel"), text(" on "), n("balance") };
	}
	if (verb == "unweigh") {
		return { text("took the load off "), n("balance") };
	}
	if (verb == "tare") {
		return { text("tared "), n("balance") };
	}
	if (verb == "insert") {
		return { text("put "), n("cuvette"), text(" in "), n("spectrophotometer") };
	}
	if (verb == "remove") {
		return { text("took the cuvette out of "), n("spectrophotometer") };
	}
	if (verb == "load") { // (Stage 423; Stage 468: or a centrifuge)
		const char *holder = spinner(c); // (Stage 508)
		if (c.contains("black_card")) { // (Stage 945)
			return { text("stood "), n("item"), text(" before "), n("black_card") };
		}
		return c.contains(holder) ? doc::Runs{ text("loaded "), n("item"), text(" into "), n(holder) } : doc::Runs{ text("stood "), n("item"), text(" in "), n("rack") };
	}
	if (verb == "unload") {
		const char *holder = c.contains("rack") ? "rack" : c.contains("black_card") ? "black_card" : spinner(c);
		if (c.contains("item")) {
			return { text("took "), n("item"), text(" out of "), n(holder) };
		}
		return { text("took a tube out of "), n(holder) };
	}
	if (verb == "lid") { // (Stage 468)
		return { text(c.value("open", false) ? "opened the lid of " : "shut the lid of "), n(spinner(c)) };
	}
	if (verb == "spin") {
		const std::optional<double> seconds = num(c, "seconds");
		return { text("spun "), n(spinner(c)), text(" at " + printed("%.0f rpm", num(c, "rpm").value_or(0.0)) + (seconds ? " for " + printed("%.0f s", *seconds) : std::string())) };
	}
	if (verb == "stop") {
		return { text("stopped "), n(spinner(c)) };
	}
	if (verb == "scan") { // (Stage 546)
		const std::optional<double> nm = num(c, "nm"), mm = num(c, "mm");
		return { text("set the scan of "), n("analytical_ultracentrifuge"), text((nm ? printed(" to %.0f nm", *nm) : std::string()) + (mm ? printed(nm ? ", its cursor to %.1f mm" : "'s cursor to %.1f mm", *mm) : std::string())) };
	}
	if (verb == "tune") {
		return { text("set "), n("spectrophotometer"), text(" to " + printed("%.0f nm", num(c, "nm").value_or(0.0))) };
	}
	if (verb == "holder") {
		return { text("set the holder of "), n("spectrophotometer"), text(" to " + printed("%.1f °C", num(c, "celsius").value_or(0.0))) };
	}
	if (verb == "blank") {
		return { text("blanked "), n("spectrophotometer") };
	}
	if (verb == "flame_test") {
		return { text("held a sample of "), n("from"), text(" in the flame of "), n("burner") };
	}
	if (verb == "divider") {
		return { text(flag(c, "on", true) ? "put the divider into " : "took the divider out of "), n("vessel") };
	}
	if (verb == "cap") {
		return { text("set the cap of "), n("item"), text(" to " + printed("%.0f%%", num(c, "to").value_or(0.0) * 100.0) + " open") };
	}
	if (verb == "stand") {
		return { text("stood "), n("item"), text(" in "), n("in") };
	}
	if (verb == "line") {
		return { text("put "), n("item"), text(" into "), n("in") };
	}
	if (verb == "unline") {
		return { text("took the paper out of "), n("item") };
	}
	if (verb == "bridge") {
		return { text("set the bridge "), n("item"), text(" between "), n("from"), text(" and "), n("to") };
	}
	if (verb == "supply") {
		doc::Runs r{ text("set "), n("item"), text(" to") };
		if (num(c, "volts")) {
			r.push_back(text(" " + printed("%.3g V", *num(c, "volts"))));
		}
		if (num(c, "amps")) {
			r.push_back(text(" " + printed("%.3g A", *num(c, "amps"))));
		}
		return r;
	}
	if (verb == "attach") {
		return { text("attached "), n("item"), text(" to "), n("to") };
	}
	if (verb == "detach") {
		return { text("detached "), n("item") };
	}
	if (verb == "plunger") {
		return { text("moved the plunger of "), n("item"), text(num(c, "ml") ? " to " + amount_ml(*num(c, "ml")) : std::string()) };
	}
	if (verb == "tube") {
		return { text("joined "), n("item"), text(" to "), n("to"), text(" by a tube") };
	}
	if (verb == "untube") {
		return { text("took the tube "), n("tubing"), text(" off "), n("item") };
	}
	if (verb == "relabel") { // (Stage 1170)
		return str(c, "text").empty() ? doc::Runs{ text("cleared the label on "), n("item") } : doc::Runs{ text("labelled "), n("item"), text(" "), emph(str(c, "text")) };
	}
	if (verb == "note") {
		doc::Runs r{ text("noted "), emph(str(c, "label")) };
		if (num(c, "value")) {
			r.push_back(text(": "));
			r.push_back(doc::value({ *num(c, "value"), std::nan(""), str(c, "unit"), {} }));
		}
		return r;
	}
	if (verb == "record") {
		return { text("recorded "), emph(str(c, "label").empty() ? str(c, "what") : str(c, "label")), text(" (the " + str(c, "what") + " of "), n("item"), text(")") };
	}
	if (verb == "erase") {
		return { text("erased a notebook entry") };
	}
	if (verb == "wait") {
		return { text("waited " + duration(num(c, "seconds").value_or(0.0))) };
	}
	if (verb == "wait_until") {
		return { text("waited until "), text(str(c, "rings").empty() ? "a condition held" : str(c, "rings") + " rang") };
	}
	if (verb == "fill") {
		const std::optional<double> at = num(c, "at_mm"); // (Stage 474: its tip where it drew)
		return { text("filled "), n("item"), text(" from "), n("from"), text(at ? printed(" at %.0f mm over its floor", *at) : std::string()) };
	}
	if (verb == "sample") { // (Stage 474)
		const std::optional<double> at = num(c, "at_mm");
		const char *meter = c.contains("refractometer") ? "refractometer" : "density_meter";
		return { text(c.contains("refractometer") ? "put drops from " : "drew a sample from "), n("from"), text(at ? printed(" at %.0f mm over its floor", *at) : std::string()),
			text(" into "), n(meter) };
	}
	if (verb == "empty") {
		const char *meter = c.contains("refractometer") ? "refractometer" : "density_meter";
		return c.contains("into") ? doc::Runs{ text("emptied "), n(meter), text(" into "), n("into") } : doc::Runs{ text(c.contains("refractometer") ? "wiped " : "emptied "), n(meter) };
	}
	// every other command: its kind and what it names, so none is lost
	doc::Runs r{ text(verb) };
	bool first = true;
	for (const auto &[key, value] : c.items()) {
		if (key == "do") {
			continue;
		}
		r.push_back(text(std::string(first ? ": " : ", ") + key + " "));
		r.push_back(value.is_string() ? name(value.get<std::string>()) : text(value.dump()));
		first = false;
	}
	return r;
}

} // namespace

doc::Runs procedure_worded(std::string_view command_json) {
	return worded(parsed(command_json));
}

bool procedure_reads(std::string_view command_json) {
	const json c = parsed(command_json);
	const std::string verb = str(c, "do");
	static const char *const READS[] = { "pour", "drop", "tip", "fill", "hold", "invert", "unpour", "under", "undrain", "cap" };
	if (verb == "pour" && c.contains("rate")) {
		return false; // (a hand's pour: read at its hold and its end)
	}
	return std::any_of(std::begin(READS), std::end(READS), [&](const char *k) { return verb == k; });
}

std::vector<ProcedureEntry::Held> procedure_held(std::string_view command_json, const Lab &lab) {
	const json c = parsed(command_json);
	std::vector<ProcedureEntry::Held> out;
	const LabView view = lab.view();
	for (const char *key : VESSEL_KEYS) {
		const std::string id = str(c, key);
		if (id.empty() || std::any_of(out.begin(), out.end(), [&](const ProcedureEntry::Held &h) { return h.item == id; })) {
			continue;
		}
		for (const ItemView &item : view.items) {
			if (item.id != id) {
				continue;
			}
			ProcedureEntry::Held h;
			h.item = id;
			// what it holds, named: its label; a liquid with something dissolved in it, "solution" (its ions name no
			// solute a reader knows); else the species it holds most of
			double most = 0.0;
			bool dissolved = false;
			std::string largest;
			for (const SubstanceView &s : item.contents) {
				if (s.wall) {
					continue;
				}
				h.before_g += s.g;
				if (s.phase != 'g' && s.g > most) {
					most = s.g;
					largest = s.species;
				}
				dissolved = dissolved || s.phase == 'a';
			}
			std::replace(largest.begin(), largest.end(), '_', ' ');
			h.what = !item.label.empty() ? item.label : dissolved && item.liquid_ml > 0.0 ? std::string("solution") : largest;
			h.before_ml = item.liquid_ml;
			h.after_g = h.before_g;
			h.after_ml = h.before_ml;
			out.push_back(std::move(h));
			break;
		}
	}
	return out;
}

void procedure_add(std::vector<ProcedureEntry> &procedure, ProcedureEntry entry) {
	if (!procedure.empty()) {
		ProcedureEntry &last = procedure.back();
		if (last.ok == entry.ok) {
			const json a = parsed(last.command), b = parsed(entry.command);
			const std::string verb = str(b, "do");
			const bool again = last.command == entry.command && last.reason == entry.reason;
			if (again || (entry.ok && str(a, "do") == verb && continuous(verb, b) && same_names(a, b))) {
				last.until = entry.ticks;
				++last.count;
				if (verb != "pour") {
					last.command = entry.command; // (a setting: its last value)
				}
				for (const ProcedureEntry::Held &h : entry.held) {
					for (ProcedureEntry::Held &k : last.held) {
						if (k.item == h.item) {
							k.after_g = h.after_g;
							k.after_ml = h.after_ml;
						}
					}
				}
				return;
			}
		}
	}
	entry.until = entry.ticks;
	procedure.push_back(std::move(entry));
}

std::string procedure_json(const std::vector<ProcedureEntry> &procedure) {
	json out = json::array();
	for (const ProcedureEntry &e : procedure) {
		json o{ { "ticks", e.ticks }, { "command", parsed(e.command) }, { "ok", e.ok } };
		if (e.until != e.ticks) {
			o["until"] = e.until;
		}
		if (e.count != 1) {
			o["count"] = e.count;
		}
		if (!e.reason.empty()) {
			o["reason"] = e.reason;
		}
		if (!e.held.empty()) {
			json held = json::array();
			for (const ProcedureEntry::Held &h : e.held) {
				held.push_back(json{ { "item", h.item }, { "before_g", h.before_g }, { "after_g", h.after_g }, { "before_ml", h.before_ml }, { "after_ml", h.after_ml }, { "what", h.what } });
			}
			o["held"] = held;
		}
		out.push_back(o);
	}
	return out.dump();
}

bool procedure_from_json(std::string_view json_text, std::vector<ProcedureEntry> &out, std::string &why) {
	const json j = json::parse(json_text, nullptr, false);
	if (!j.is_array()) {
		why = "the procedure is not a list";
		return false;
	}
	std::vector<ProcedureEntry> read;
	try {
		for (const json &o : j) {
			ProcedureEntry e;
			e.ticks = o.at("ticks").get<int64_t>();
			e.until = o.value("until", e.ticks);
			e.count = o.value("count", 1);
			e.command = o.at("command").dump();
			e.ok = o.at("ok").get<bool>();
			e.reason = o.value("reason", std::string());
			for (const json &h : o.value("held", json::array())) {
				e.held.push_back({ h.at("item").get<std::string>(), h.at("before_g").get<double>(), h.at("after_g").get<double>(), h.at("before_ml").get<double>(), h.at("after_ml").get<double>(),
						h.value("what", std::string()) });
			}
			read.push_back(std::move(e));
		}
	} catch (const std::exception &e) {
		why = std::string("the procedure's entry: ") + e.what();
		return false;
	}
	out = std::move(read);
	return true;
}

std::string clock_text(int64_t ticks) {
	const long long s = static_cast<long long>(std::floor(static_cast<double>(ticks) / 6.0e7));
	char buffer[32];
	if (s >= 3600) {
		std::snprintf(buffer, sizeof buffer, "%lld:%02lld:%02lld", s / 3600, (s / 60) % 60, s % 60);
	} else {
		std::snprintf(buffer, sizeof buffer, "%lld:%02lld", s / 60, s % 60);
	}
	return buffer;
}

std::vector<ProcedureLine> procedure_lines(const std::vector<ProcedureEntry> &procedure) {
	std::vector<ProcedureLine> lines;
	std::vector<bool> dropped;
	// spans begun and not yet ended: a pour held (by the vessel held), a stir, a heating, a pump, a drain, a log
	struct Span {
		size_t line;
		const ProcedureEntry *begun;
		bool poured = false;
		std::string into;
	};
	std::map<std::string, Span> open;
	std::string last_taken; // (a supply just taken into Storage, and its line)
	size_t last_taken_line = 0;
	const auto begin = [&](const std::string &key, const ProcedureEntry &e, doc::Runs runs, std::string into = {}) {
		lines.push_back({ e.ticks, -1, std::move(runs) });
		dropped.push_back(false);
		open[key] = { lines.size() - 1, &e, false, std::move(into) };
	};
	for (const ProcedureEntry &e : procedure) {
		if (!e.ok) {
			continue; // (refusals: the report's appendix)
		}
		const json c = parsed(e.command);
		const std::string verb = str(c, "do");
		if (verb == "hold" || verb == "invert") {
			begin("pour:" + str(c, "item"), e, {}, str(c, "over"));
			continue;
		}
		if (verb == "pour" && c.contains("rate")) {
			const auto it = open.find("pour:" + str(c, "from"));
			if (it != open.end()) {
				it->second.poured = true;
			}
			continue;
		}
		if (verb == "unpour") {
			const std::string item = str(c, "item");
			const auto it = open.find("pour:" + item);
			if (it != open.end()) {
				ProcedureLine &l = lines[it->second.line];
				const doc::Runs amount = moved(held_of(*it->second.begun, item), held_of(e, item));
				if (!it->second.poured || amount.empty()) {
					dropped[it->second.line] = true; // (held over it, and put back: nothing poured)
				} else {
					l.to = e.until;
					l.runs = { text("poured ") };
					l.runs.insert(l.runs.end(), amount.begin(), amount.end());
					l.runs.insert(l.runs.end(), { text("from "), name(item), text(" into "), name(it->second.into) });
				}
				open.erase(it);
			}
			continue;
		}
		if (verb == "drop") { // (Stage 1631) presses of a dropper's bulb: how many, and what they moved
			const std::string from = str(c, "from");
			doc::Runs r{ text("pressed "), name(from), text(e.count == 1 ? " over " : " " + std::to_string(e.count) + " times over "), name(str(c, "to")) }; // (presses, not drops: an empty press is one too)
			const doc::Runs amount = moved(held_of(e, from), held_of(e, from));
			if (!amount.empty()) {
				r.push_back(text(": "));
				r.insert(r.end(), amount.begin(), amount.end());
			}
			lines.push_back({ e.ticks, e.until, std::move(r) });
			dropped.push_back(false);
			continue;
		}
		if (verb == "pour" || verb == "tip") {
			const std::string from = str(c, "from");
			doc::Runs r{ text(verb == "pour" ? "poured " : "tipped ") };
			const doc::Runs amount = moved(held_of(e, from), held_of(e, from));
			if (amount.empty() && flag(c, "all", false)) {
				r.push_back(text("all of "));
			}
			r.insert(r.end(), amount.begin(), amount.end());
			r.insert(r.end(), { text(amount.empty() ? "" : "from "), name(from), text(" into "), name(str(c, "to")) });
			lines.push_back({ e.ticks, e.until, std::move(r) });
			dropped.push_back(false);
			continue;
		}
		// a span: its start opens it, its end (or the same command's off) closes it
		struct Spanned {
			const char *kind, *key;
			const char *off; // the command that ends it ("" : the same one with on: false)
			const char *verb;
		};
		static constexpr Spanned SPANS[] = { { "stir", "vessel", "", "stirred " }, { "shake", "vessel", "", "shook " }, { "pump", "item", "", "pumped " }, { "heat", "burner", "unheat", "heated " },
			{ "under", "of", "undrain", "drained " }, { "log", "label", "unlog", "logged " } };
		bool spanned = false;
		for (const Spanned &s : SPANS) {
			const bool starts = verb == s.kind && (s.off[0] != '\0' || flag(c, "on", true));
			const bool ends = (s.off[0] != '\0' && verb == s.off) || (s.off[0] == '\0' && verb == s.kind && !flag(c, "on", true));
			if (!starts && !ends) {
				continue;
			}
			spanned = true;
			const std::string key = std::string(s.verb) + ":" + str(c, s.key);
			if (starts) {
				doc::Runs r{ text(s.verb) };
				if (std::string(s.verb) == "heat") {
					r.insert(r.end(), { name(str(c, "vessel")), text(" on "), name(str(c, "burner")) });
				} else if (std::string(s.verb) == "under") {
					r.insert(r.end(), { name(str(c, "of")), text(" into "), name(str(c, "item")) });
				} else if (std::string(s.verb) == "log") {
					r.insert(r.end(), { emph(str(c, "label").empty() ? str(c, "what") : str(c, "label")), text(" (the " + str(c, "what") + " of "), name(str(c, "item")), text(")") });
				} else {
					r.push_back(name(str(c, s.key)));
				}
				begin(key, e, std::move(r));
			} else {
				const auto it = open.find(key);
				if (it != open.end()) {
					ProcedureLine &l = lines[it->second.line];
					l.to = e.until;
					if (std::string(s.verb) == "under") {
						const doc::Runs amount = moved(held_of(*it->second.begun, str(c, "of")), held_of(e, str(c, "of")));
						if (!amount.empty()) {
							l.runs.insert(l.runs.begin() + 1, amount.begin(), amount.end());
							l.runs.insert(l.runs.begin() + 1 + static_cast<long>(amount.size()), text("from "));
						}
					}
					open.erase(it);
				}
			}
			break;
		}
		if (spanned || verb == "goal" || verb == "ungoal" || verb == "submit") {
			continue; // (the report's answers: its own section)
		}
		// a supply taken and set on the bench at once: one step
		if (verb == "place" && !lines.empty() && last_taken_line + 1 == lines.size() && last_taken == str(c, "item")) {
			lines.back().runs = { text("took "), name(last_taken), text(" from the cabinet onto the bench") };
			last_taken.clear();
			continue;
		}
		last_taken = verb == "take" && !c.contains("at") ? str(c, "supply") : std::string();
		last_taken_line = lines.size();
		lines.push_back({ e.ticks, e.until, worded(c) });
		dropped.push_back(false);
		if (verb == "fill") {
			const ProcedureEntry::Held *h = held_of(e, str(c, "item"));
			if (h != nullptr && h->after_ml - h->before_ml >= 0.0005) {
				lines.back().runs.push_back(text(" (" + amount_ml(h->after_ml - h->before_ml) + ")"));
			}
		}
	}
	// what was still held or running at the end: from its start, on
	for (const auto &[key, span] : open) {
		if (key.rfind("pour:", 0) == 0) {
			if (span.poured) {
				lines[span.line].runs = { text("poured from "), name(key.substr(5)), text(" into "), name(span.into), text(" (still pouring)") };
			} else {
				dropped[span.line] = true;
			}
		}
	}
	std::vector<ProcedureLine> out;
	for (size_t i = 0; i < lines.size(); ++i) {
		if (!dropped[i]) {
			out.push_back(std::move(lines[i]));
		}
	}
	return out;
}

// ---- (Stage 222; here since Stage 231) a procedure as steps, and the distance between two

std::vector<std::string> procedure_steps(const std::vector<ProcedureEntry> &procedure) {
	std::vector<std::string> out;
	for (const ProcedureEntry &e : procedure) {
		const json c = json::parse(e.command, nullptr, false);
		if (!e.ok || !c.is_object()) {
			continue;
		}
		std::string word = str(c, "do");
		if (word == "lift" || word == "set_down") { // (Stage 1559) the hand is no step: a journal's own lines read without it
			continue;
		}
		word = word.empty() ? std::string("?") : word;
		for (const auto &[key, value] : c.items()) {
			if (key != "do" && value.is_string()) {
				word += " " + value.get<std::string>();
			}
		}
		if (out.empty() || out.back() != word) {
			out.push_back(std::move(word));
		}
	}
	return out;
}

std::vector<StepRow> procedure_alignment(const std::vector<std::string> &a, const std::vector<std::string> &b) {
	const size_t n = a.size(), m = b.size();
	std::vector<std::vector<int>> d(n + 1, std::vector<int>(m + 1, 0));
	for (size_t i = 0; i <= n; ++i) {
		d[i][0] = static_cast<int>(i);
	}
	for (size_t j = 0; j <= m; ++j) {
		d[0][j] = static_cast<int>(j);
	}
	for (size_t i = 1; i <= n; ++i) {
		for (size_t j = 1; j <= m; ++j) {
			d[i][j] = std::min({ d[i - 1][j] + 1, d[i][j - 1] + 1, d[i - 1][j - 1] + (a[i - 1] == b[j - 1] ? 0 : 1) });
		}
	}
	// walked back from the end: the same step, else one for another, else one of `b`'s alone, else one of `a`'s
	std::vector<StepRow> rows;
	size_t i = n, j = m;
	while (i > 0 || j > 0) {
		if (i > 0 && j > 0 && a[i - 1] == b[j - 1] && d[i][j] == d[i - 1][j - 1]) {
			--i;
			--j;
			rows.push_back(StepRow{ static_cast<int>(i), static_cast<int>(j), true });
		} else if (i > 0 && j > 0 && d[i][j] == d[i - 1][j - 1] + 1) {
			--i;
			--j;
			rows.push_back(StepRow{ static_cast<int>(i), static_cast<int>(j), false });
		} else if (j > 0 && d[i][j] == d[i][j - 1] + 1) {
			--j;
			rows.push_back(StepRow{ -1, static_cast<int>(j), false });
		} else {
			--i;
			rows.push_back(StepRow{ static_cast<int>(i), -1, false });
		}
	}
	return { rows.rbegin(), rows.rend() };
}

size_t procedure_parting(const std::vector<StepRow> &rows) {
	for (size_t k = 0; k < rows.size(); ++k) {
		if (!rows[k].same) {
			return k;
		}
	}
	return rows.size();
}

ProcedureDistance procedure_distance(const std::vector<std::string> &a, const std::vector<std::string> &b) {
	ProcedureDistance out;
	// the alignment's rows not the same: a substitution is a step missed and one added
	for (const StepRow &r : procedure_alignment(a, b)) {
		if (r.same) {
			continue;
		}
		++out.distance;
		if (r.b >= 0) {
			out.missed.push_back(b[static_cast<size_t>(r.b)]);
		}
		if (r.a >= 0) {
			out.added.push_back(a[static_cast<size_t>(r.a)]);
		}
	}
	const size_t longer = std::max(a.size(), b.size());
	out.share = longer > 0 ? static_cast<double>(out.distance) / static_cast<double>(longer) : 0.0;
	return out;
}

} // namespace lab
