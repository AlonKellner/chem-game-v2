// The trust page (Stage 223, GAME_SPEC §13.7, §18 D16; docs/TDD_223_TRUST_PAGE.md)
#include "lab/trust.hpp"
#include "lab/times.hpp"
#include "lab/shares.hpp"

#include "lab/calculator.hpp"
#include "lab/glassware.hpp"
#include "lab/schema.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>

namespace lab::trust {

using nlohmann::json;
using namespace doc;

const char *const SECTIONS[6] = {
	"What it models",
	"Where it differs from the textbook, as reality does",
	"Where it differs from reality",
	"The data behind it",
	"What the pictures are not",
	"The instruments' errors",
};

namespace {

// '*' any run of characters, the rest itself
bool glob(std::string_view pattern, std::string_view text) {
	if (pattern.empty()) {
		return text.empty();
	}
	if (pattern[0] == '*') {
		for (size_t k = 0; k <= text.size(); ++k) {
			if (glob(pattern.substr(1), text.substr(k))) {
				return true;
			}
		}
		return false;
	}
	return !text.empty() && pattern[0] == text[0] && glob(pattern.substr(1), text.substr(1));
}

bool any_glob(std::string_view pattern, const std::set<std::string> &names) {
	for (const std::string &n : names) {
		if (glob(pattern, n)) {
			return true;
		}
	}
	return false;
}

const char *phase_name(chem::Phase p) {
	switch (p) {
	case chem::Phase::Solid: return "solid";
	case chem::Phase::Liquid: return "liquid";
	case chem::Phase::Gas: return "gas";
	case chem::Phase::Aqueous: return "aqueous";
	}
	return "solid";
}

// what a bench's contents object names (species ids), into `out`
void contents_of(const json &c, std::set<std::string> &out) {
	if (!c.is_object()) {
		return;
	}
	for (const auto &[id, amount] : c.items()) {
		out.insert(id);
	}
}

// the item kinds a bench may hold (chem-bench/2's items, by kind)
std::set<std::string> item_kinds() {
	std::set<std::string> out;
	if (const schema::Object *bench = schema::format("chem-bench/2")) {
		for (const schema::Key &k : bench->keys) {
			if (std::string_view(k.name) == "items" && k.of != nullptr) {
				for (const auto &[name, shape] : k.of->variants) {
					out.insert(name);
				}
			}
		}
	}
	return out;
}

std::set<std::string> scene_names() {
	std::set<std::string> out;
	if (const schema::Object *c = schema::format("chem-experiments/1")) {
		for (const schema::Key &k : c->keys) {
			if (std::string_view(k.name) == "experiments" && k.of != nullptr) {
				for (const schema::Key &e : k.of->keys) {
					if (std::string_view(e.name) == "scene") {
						out.insert(e.one_of.begin(), e.one_of.end());
					}
				}
			}
		}
	}
	return out;
}

std::string words_of(std::string id) {
	std::replace(id.begin(), id.end(), '_', ' ');
	return id;
}

} // namespace

bool read_simplifications(std::string_view json_text, std::vector<Simplification> &out, std::string &why) {
	if (!schema::check(json_text, "chem-simplifications/1", why)) {
		why = "data/simplifications.json: " + why;
		return false;
	}
	const json j = json::parse(json_text);
	out.clear();
	for (const json &r : j.at("simplifications")) {
		Simplification s;
		s.id = r.at("id").get<std::string>();
		s.about = r.at("about").get<std::string>();
		s.text = r.at("text").get<std::string>();
		s.error = r.at("error").get<std::string>();
		for (const json &t : r.at("touches")) {
			std::vector<std::string> all;
			if (t.is_string()) {
				all.push_back(t.get<std::string>());
			} else {
				for (const json &f : t) {
					if (!f.is_string()) {
						why = "data/simplifications.json: " + s.id + ": a touch is a fact or a list of facts";
						return false;
					}
					all.push_back(f.get<std::string>());
				}
			}
			s.touches.push_back(std::move(all));
		}
		out.push_back(std::move(s));
	}
	return true;
}

bool facts_of(std::string_view bench, std::string_view tutorial, const Tables &tables, Facts &out, std::string &why) {
	out = Facts{};
	const json b = json::parse(bench, nullptr, false);
	if (!b.is_object()) {
		why = "the bench is not JSON";
		return false;
	}
	const chem::SpeciesTable &table = *tables.species;
	std::set<std::string> named = { "nitrogen", "oxygen" }; // the room's air
	// (Stage 256) and its water, unless its room is dry (the lab's ROOM_HUMIDITY_PCT, 45, where it names none)
	if (const json room = b.value("room", json::object()); !(room.is_object() && room.contains("humidity_pct") && room.at("humidity_pct").is_number() && !(room.at("humidity_pct").get<double>() > 0.0))) {
		named.insert("steam");
	}
	if (b.contains("items")) {
		for (const json &it : b.at("items")) {
			const std::string kind = it.value("kind", std::string());
			out.kinds.insert(kind);
			if (it.contains("glassware") && it.at("glassware").is_string()) {
				out.glassware.insert(it.at("glassware").get<std::string>());
			}
			if (it.contains("material") && it.at("material").is_string()) {
				named.insert(it.at("material").get<std::string>());
			}
			if (kind == "spirit_burner") {
				named.insert("ethanol"); // (its fuel)
			}
			out.tube = out.tube || it.contains("bore_mm");
			contents_of(it.value("contents", json::object()), named);
			for (const char *list : { "layers", "one_of" }) {
				if (it.contains(list) && it.at(list).is_array()) {
					for (const json &c : it.at(list)) {
						contents_of(c, named);
					}
				}
			}
			if (it.contains("sides") && it.at("sides").is_object()) {
				out.sides = true;
				for (const char *side : { "left", "right" }) {
					for (const json &c : it.at("sides").value(side, json::array())) {
						contents_of(c, named);
					}
				}
			}
		}
	}
	out.tube = out.tube || tutorial.find("tubing:new") != std::string_view::npos;
	// the species named, an aqueous one's masters, water's ions
	std::vector<bool> present(static_cast<size_t>(table.species_count()), false);
	std::map<int32_t, int32_t> ion_species; // a solution ion, the species that is it alone (copper_ion: Cu+2)
	for (int s = 0; s < table.species_count(); ++s) {
		const chem::SpeciesDef &d = table.species(chem::SpeciesId{ s });
		if (d.phase == chem::Phase::Aqueous && !d.retired && d.ions[0].count == 1 && (chem::MAX_IONS < 2 || d.ions[1].count == 0)) {
			ion_species.emplace(d.ions[0].ion, s);
		}
	}
	const auto add = [&](chem::SpeciesId id) {
		if (id.index < 0 || present[static_cast<size_t>(id.index)]) {
			return false;
		}
		present[static_cast<size_t>(id.index)] = true;
		const chem::SpeciesDef &d = table.species(id);
		for (const chem::BasisCount &m : d.basis) {
			if (m.count == 0) {
				break;
			}
			present[static_cast<size_t>(m.species)] = true;
		}
		for (const chem::IonCount &i : d.ions) { // (a retired formula unit is its ions)
			if (i.count == 0) {
				break;
			}
			if (const auto it = ion_species.find(i.ion); it != ion_species.end()) {
				present[static_cast<size_t>(it->second)] = true;
			}
		}
		return true;
	};
	for (const std::string &n : named) {
		add(table.find(n));
	}
	if (const chem::SpeciesId water = table.find("water"); water.index >= 0 && present[static_cast<size_t>(water.index)]) {
		add(table.find("hydrogen_ion"));
		add(table.find("hydroxide_ion"));
	}
	// what the reactions make of it, until nothing more
	std::vector<bool> fired(tables.reactions.size(), false);
	for (bool more = true; more;) {
		more = false;
		for (size_t r = 0; r < tables.reactions.size(); ++r) {
			const chem::Reaction &reaction = tables.reactions[r];
			const auto side = [&](int sign) {
				for (const chem::Term &t : reaction.terms()) {
					if (t.nu * sign > 0 && !present[static_cast<size_t>(t.species.index)]) {
						return false;
					}
				}
				return true;
			};
			const bool both = reaction.kinetics().law == chem::Kinetics::Law::Equilibrium;
			for (int sign : { -1, 1 }) {
				if ((sign == 1 && !both) || !side(sign)) {
					continue;
				}
				fired[r] = true;
				for (const chem::Term &t : reaction.terms()) {
					if (t.nu * sign < 0) {
						more = add(t.species) || more;
					}
				}
			}
		}
	}
	for (int s = 0; s < table.species_count(); ++s) {
		if (present[static_cast<size_t>(s)]) {
			const chem::SpeciesDef &d = table.species(chem::SpeciesId{ s });
			out.species.insert(std::string(d.id));
			out.phases.insert(phase_name(d.phase));
		}
	}
	for (size_t r = 0; r < tables.reactions.size(); ++r) {
		if (fired[r]) {
			out.reactions.insert(std::string(tables.reactions[r].id()));
		}
	}
	return true;
}

bool holds(std::string_view fact, const Facts &f) {
	const auto after = [&](std::string_view prefix) { return fact.substr(prefix.size()); };
	if (fact == "all") {
		return true;
	}
	if (fact == "tube") {
		return f.tube;
	}
	if (fact == "sides") {
		return f.sides;
	}
	if (fact.starts_with("species:")) {
		return any_glob(after("species:"), f.species);
	}
	if (fact.starts_with("reaction:")) {
		return any_glob(after("reaction:"), f.reactions);
	}
	if (fact.starts_with("kind:")) {
		return f.kinds.count(std::string(after("kind:"))) > 0;
	}
	if (fact.starts_with("glassware:")) {
		return f.glassware.count(std::string(after("glassware:"))) > 0;
	}
	if (fact.starts_with("phase:")) {
		return f.phases.count(std::string(after("phase:"))) > 0;
	}
	if (fact.starts_with("scene:")) {
		return !f.scene.empty() && f.scene == after("scene:");
	}
	return false;
}

bool touches(const Simplification &s, const Facts &facts) {
	for (const std::vector<std::string> &all : s.touches) {
		if (std::all_of(all.begin(), all.end(), [&](const std::string &f) { return holds(f, facts); })) {
			return true;
		}
	}
	return false;
}

std::vector<std::string> unknown_facts(const std::vector<Simplification> &all, const Tables &tables) {
	std::set<std::string> species, reactions, glassware;
	for (int s = 0; s < tables.species->species_count(); ++s) {
		species.insert(std::string(tables.species->species(chem::SpeciesId{ s }).id));
	}
	for (const chem::Reaction &r : tables.reactions) {
		reactions.insert(std::string(r.id()));
	}
	for (const glass::Offer &o : glass::offered()) {
		glassware.insert(o.kind);
	}
	const std::set<std::string> kinds = item_kinds(), scenes = scene_names(), phases = { "gas", "liquid", "solid", "aqueous" };
	std::vector<std::string> out;
	for (const Simplification &s : all) {
		if (s.touches.empty()) {
			out.push_back(s.id + ": touches nothing");
		}
		for (const std::vector<std::string> &facts : s.touches) {
			for (const std::string &f : facts) {
				const std::string_view v(f);
				const auto rest = [&](std::string_view p) { return v.substr(p.size()); };
				const bool known = f == "all" || f == "tube" || f == "sides" || (v.starts_with("species:") && any_glob(rest("species:"), species)) ||
						(v.starts_with("reaction:") && any_glob(rest("reaction:"), reactions)) || (v.starts_with("kind:") && kinds.count(std::string(rest("kind:"))) > 0) ||
						(v.starts_with("glassware:") && glassware.count(std::string(rest("glassware:"))) > 0) ||
						(v.starts_with("phase:") && phases.count(std::string(rest("phase:"))) > 0) || (v.starts_with("scene:") && scenes.count(std::string(rest("scene:"))) > 0);
				if (!known) {
					out.push_back(s.id + ": " + f);
				}
			}
		}
	}
	return out;
}

namespace {

// ---- the data behind it: data/sources.json's entries, each one's patterns' segments ({a,b} spread)

struct Source {
	std::vector<std::string> data;
	std::string kind, said; // measured, calibrated, design; what the entry says of it
	std::vector<std::string> doc, tests;
	std::vector<std::vector<std::string>> segments; // each pattern's, spread
};

std::vector<std::string> spread(const std::string &segment) {
	if (segment.size() < 2 || segment.front() != '{' || segment.back() != '}') {
		return { segment };
	}
	std::vector<std::string> out;
	std::string one;
	for (const char c : segment.substr(1, segment.size() - 2)) {
		if (c == ',') {
			out.push_back(one);
			one.clear();
		} else {
			one += c;
		}
	}
	out.push_back(one);
	return out;
}

bool read_sources(std::string_view text, std::vector<Source> &out, std::string &why) {
	const json j = json::parse(text, nullptr, false);
	if (!j.is_object() || !j.contains("entries") || !j.at("entries").is_array()) {
		why = "data/sources.json is not chem-sources/1";
		return false;
	}
	for (const json &e : j.at("entries")) {
		Source s;
		for (const char *kind : { "measured", "calibrated", "design" }) {
			if (e.contains(kind) && e.at(kind).is_string()) {
				s.kind = kind;
				s.said = e.at(kind).get<std::string>();
			}
		}
		for (const char *list : { "data", "doc", "tests" }) {
			if (e.contains(list) && e.at(list).is_array()) {
				for (const json &v : e.at(list)) {
					if (v.is_string()) {
						(std::string_view(list) == "data" ? s.data : std::string_view(list) == "doc" ? s.doc : s.tests).push_back(v.get<std::string>());
					}
				}
			}
		}
		for (const std::string &p : s.data) {
			std::vector<std::string> segs;
			size_t from = 0;
			while (from <= p.size()) {
				const size_t slash = std::min(p.find('/', from), p.size());
				for (std::string &one : spread(p.substr(from, slash - from))) {
					segs.push_back(std::move(one));
				}
				from = slash + 1;
			}
			s.segments.push_back(std::move(segs));
		}
		out.push_back(std::move(s));
	}
	return true;
}

// the files of the tests' own (not an experiment's): never on a page
bool tests_own(const Source &s) {
	for (const std::vector<std::string> &segs : s.segments) {
		const std::string &first = segs.front();
		if (first == "plays" || first == "sessions" || first == "converge" || first == "schema" || first == "pace.json") {
			return true;
		}
	}
	return false;
}

std::string first_file(const Source &s) {
	const std::string &p = s.data.front();
	const size_t slash = p.find('/');
	const std::string top = p.substr(0, slash);
	return top.ends_with(".json") || top.ends_with(".csv") || slash == std::string::npos ? top : p.substr(0, p.find('/', slash + 1));
}

std::string joined(const std::vector<std::string> &parts, std::string_view between) {
	std::string out;
	for (const std::string &p : parts) {
		out += (out.empty() ? "" : std::string(between)) + p;
	}
	return out;
}

std::string number_text(double v) {
	char b[32];
	std::snprintf(b, sizeof b, "%.6g", v);
	return b;
}

// an instrument's stated figures, as its entry in data/instruments.json has them ("resolution c 0.1, accuracy c 0.2")
std::string figures(const json &v) {
	std::vector<std::string> parts;
	if (v.is_object()) {
		for (const auto &[k, x] : v.items()) {
			if (x.is_number()) {
				parts.push_back(words_of(k) + " " + number_text(x.get<double>()));
			}
		}
	}
	return joined(parts, ", ");
}

Paragraph para(std::string s) {
	return Paragraph{ { text(std::move(s)) } };
}

} // namespace

bool page(const Experiment &e, const Data &data, const Tables &tables, Document &out, std::string &why) {
	out = Document{};
	out.title = "How far to trust it: " + (e.title.empty() ? e.id : e.title);
	std::vector<Simplification> simplifications;
	if (!read_simplifications(data.simplifications, simplifications, why)) {
		return false;
	}
	std::vector<Source> sources;
	if (!data.sources.empty() && !read_sources(data.sources, sources, why)) {
		return false;
	}
	const json instruments = data.instruments.empty() ? json::object() : json::parse(data.instruments, nullptr, false);
	const json tutorial = e.tutorial.empty() ? json() : json::parse(e.tutorial, nullptr, false);
	const json bench = e.bench.empty() ? json() : json::parse(e.bench, nullptr, false);
	Facts facts;
	if (!e.bench.empty()) {
		if (!facts_of(e.bench, e.tutorial, tables, facts, why)) {
			return false;
		}
	}
	facts.scene = e.scene;
	facts.bench_path = e.bench_path;
	facts.tutorial_path = e.tutorial_path;
	out.blocks.push_back(Paragraph{ { emph("Written by the game from its own data, for this build: GAME_SPEC §20's simplifications (data/simplifications.json), each value's source "
										   "(data/sources.json, docs/DATA_SOURCES.md) and the instruments' stated errors (data/instruments.json). What it says changes "
										   "as they do.") } });
	if (!e.summary.empty()) {
		out.blocks.push_back(para(e.summary));
	}
	{ // (Stage 229, GAME_SPEC §13.7) its time at a person's pace, where it is known
		std::map<std::string, ExperimentTime> times;
		std::string no;
		if (!data.times.empty() && read_times(data.times, times, no) && times.count(e.id) != 0) {
			const ExperimentTime &t = times.at(e.id);
			out.blocks.push_back(para("About " + std::to_string(t.minutes()) + " minutes at a person's pace: its tutorial played at a person's pace takes " +
					std::to_string(static_cast<int>(std::lround(t.screen_s / 60.0))) + " of them on the screen, and its cards about " +
					std::to_string(static_cast<int>(std::lround(t.reading_s / 60.0))) + " to read at 120 words a minute (data/times.json). A student who does not yet "
					"know what to do takes longer."));
		}
	}
	const auto listed = [&](const std::string &about) {
		std::vector<const Simplification *> on;
		for (const Simplification &s : simplifications) {
			if (s.about == about && touches(s, facts)) {
				on.push_back(&s);
			}
		}
		return on;
	};
	const auto simplification_table = [&](const std::vector<const Simplification *> &on, const std::string &none) {
		if (on.empty()) {
			out.blocks.push_back(para(none));
			return;
		}
		Table t;
		t.header = { "Simplification", "Size of the error" };
		t.align = "ll";
		for (const Simplification *s : on) {
			t.rows.push_back({ { text(s->text) }, { text(s->error) } });
		}
		out.blocks.push_back(std::move(t));
	};

	// 1. what it models
	out.blocks.push_back(Heading{ 1, SECTIONS[0] });
	if (e.bench.empty()) {
		out.blocks.push_back(para("An optics scene alone (" + (e.scene.empty() ? std::string("none") : e.scene) +
								  "), with no lab: light through glass, drawn by the same spectral pass as every bench. Nothing in it reacts or moves."));
	} else {
		const chem::SpeciesTable &table = *tables.species;
		Table sp;
		sp.caption = "The species it holds, and what its reactions can make of them";
		sp.header = { "Species", "Formula", "Phase" };
		sp.align = "lll";
		for (const std::string &id : facts.species) {
			const chem::SpeciesDef &d = table.species(table.find(id));
			sp.rows.push_back({ { name(id) }, { text(std::string(d.formula)) }, { text(phase_name(d.phase)) } });
		}
		out.blocks.push_back(std::move(sp));
		if (facts.reactions.empty()) {
			out.blocks.push_back(para("No reaction of the tables can run on what it holds."));
		} else {
			Table rx;
			rx.caption = "The reactions that can run on it, as a student writes them";
			rx.header = { "Reaction", "Equation", "How it runs" };
			rx.align = "lll";
			for (const chem::Reaction &r : tables.reactions) {
				if (facts.reactions.count(std::string(r.id())) == 0) {
					continue;
				}
				const chem::Kinetics::Law law = r.kinetics().law;
				rx.rows.push_back({ { name(std::string(r.id())) }, { text(calc::equation(table, r)) },
						{ text(law == chem::Kinetics::Law::Equilibrium ? "a fast equilibrium, each step" : "at its rate law") } });
			}
			out.blocks.push_back(std::move(rx));
		}
		std::vector<Runs> items;
		for (const std::string &k : facts.kinds) {
			items.push_back({ text(words_of(k)) });
		}
		for (const std::string &g : facts.glassware) {
			items.push_back({ text(words_of(g) + " (glassware made to its standard)") });
		}
		if (facts.tube) {
			items.push_back({ text("glass tubing") });
		}
		out.blocks.push_back(Paragraph{ { text("Its equipment:") } });
		out.blocks.push_back(List{ false, std::move(items) });
	}

	// 2. the textbook against reality: the report's whys
	out.blocks.push_back(Heading{ 1, SECTIONS[1] });
	std::vector<Runs> whys;
	if (tutorial.is_object() && tutorial.contains("report")) {
		for (const json &item : tutorial.at("report")) {
			if (item.contains("why") && item.at("why").is_string()) {
				whys.push_back({ emph(item.value("label", std::string("an item"))), text(": " + item.at("why").get<std::string>()) });
			}
		}
	}
	if (whys.empty()) {
		out.blocks.push_back(para(tutorial.is_object() ? "Its tutorial's report sets nothing it measures against a textbook's value." : "It has no tutorial, and so no report: nothing it measures is set against a textbook's value."));
	} else {
		out.blocks.push_back(para("What its report's items say of the textbook's value and what a real measurement gives:"));
		out.blocks.push_back(List{ false, std::move(whys) });
	}
	if (!data.shares.empty()) { // (Stage 332, GAME_SPEC §13.7 Each reason's share) measured, where it was
		shares::Shares all;
		std::string no;
		if (!shares::read(data.shares, all, no)) {
			why = "data/shares.json: " + no;
			return false;
		}
		const auto it = all.find(e.id);
		shares::blocks(it != all.end() ? &it->second : nullptr, out.blocks);
	}

	// 3. where it differs from reality
	out.blocks.push_back(Heading{ 1, SECTIONS[2] });
	simplification_table(listed("model"), "None of the declared simplifications of the model touches it.");

	// 4. the data behind it
	out.blocks.push_back(Heading{ 1, SECTIONS[3] });
	std::set<std::string> names;
	for (const std::set<std::string> *s : { &facts.species, &facts.reactions, &facts.kinds, &facts.glassware }) {
		names.insert(s->begin(), s->end());
	}
	std::set<std::string> universe; // every name a source entry may be tied to
	for (int s = 0; s < tables.species->species_count(); ++s) {
		universe.insert(std::string(tables.species->species(chem::SpeciesId{ s }).id));
	}
	for (const chem::Reaction &r : tables.reactions) {
		universe.insert(std::string(r.id()));
	}
	for (const glass::Offer &o : glass::offered()) {
		universe.insert(o.kind);
	}
	for (const std::string &k : item_kinds()) {
		universe.insert(k);
	}
	Table tied;
	tied.caption = "The values it reads, each with its source";
	tied.header = { "Data", "Kind", "Source", "Held to its source by a test" };
	tied.align = "llll";
	std::map<std::string, std::map<std::string, int>> general; // by file, by kind
	for (const Source &s : sources) {
		if (s.data.empty() || tests_own(s)) {
			continue;
		}
		bool mine = false, other = false;
		for (const std::vector<std::string> &segs : s.segments) {
			const std::string file = segs.size() > 1 ? segs[0] + "/" + segs[1] : segs[0];
			if ((segs[0] == "benches" || segs[0] == "tutorials") && segs.size() > 1) {
				(file == e.bench_path || file == e.tutorial_path ? mine : other) = true;
				continue;
			}
			for (size_t k = 1; k < segs.size(); ++k) {
				if (names.count(segs[k]) > 0) {
					mine = true;
				} else if (universe.count(segs[k]) > 0) {
					other = true;
				}
			}
		}
		if (mine) {
			tied.rows.push_back({ { name(joined(s.data, ", ")) }, { text(s.kind) }, { text(s.said) },
					{ text(s.tests.empty() ? (s.kind == "measured" ? "no" : "(not measured)") : "yes (" + std::to_string(s.tests.size()) + ")") } });
		} else if (!other) {
			++general[first_file(s)][s.kind];
		}
	}
	if (tied.rows.empty()) {
		out.blocks.push_back(para("None of the data's sourced values is its own: it reads only what every experiment reads, below."));
	} else {
		out.blocks.push_back(para(std::to_string(tied.rows.size()) +
								  " entries of the sources name what it holds or uses. Measured values are held to their source by a test at the source's own "
								  "conditions; calibrated ones are fitted, with why; a design is the game's choice."));
		out.blocks.push_back(std::move(tied));
	}
	std::vector<Runs> every;
	for (const auto &[file, kinds] : general) {
		std::vector<std::string> parts;
		for (const auto &[kind, n] : kinds) {
			parts.push_back(std::to_string(n) + " " + kind);
		}
		every.push_back({ name(file), text(": " + joined(parts, ", ")) });
	}
	if (!every.empty()) {
		out.blocks.push_back(para("And what every experiment reads (the room, the optics, the solutions' model), by file:"));
		out.blocks.push_back(List{ false, std::move(every) });
	}

	// 5. what the pictures are not
	out.blocks.push_back(Heading{ 1, SECTIONS[4] });
	out.blocks.push_back(para("What takes space on the bench is drawn by tracing light through it, wavelength by wavelength, from the substances' measured or "
							  "calibrated spectra: its colours are the physics', not a palette's. Labels, the notebook, the hand, the cards and the panels are "
							  "drawn flat over it, and are illustrations."));
	simplification_table(listed("picture"), "None of the declared simplifications of the picture touches it.");

	// 6. the instruments' errors
	out.blocks.push_back(Heading{ 1, SECTIONS[5] });
	if (e.bench.empty()) {
		out.blocks.push_back(para("A scene reads nothing."));
	} else {
		const bool by_instruments = bench.is_object() && bench.value("readings", std::string("truth")) == "instruments";
		out.blocks.push_back(para(by_instruments ? "Its readings are its instruments': each the truth plus an offset drawn once from the bench's seed within its stated "
												   "error, rounded to its resolution."
												 : "Its readings are the truth, to the digits shown: no instrument's error is added (a bench reads by instruments where its "
												   "file says so)."));
		Table t;
		t.header = { "Instrument", "Stated" };
		t.align = "ll";
		std::vector<std::string> named;
		if (by_instruments) {
			named = { "thermometer", "ph_meter", "conductivity_meter" };
		}
		for (const std::string &k : facts.kinds) {
			if (instruments.is_object() && instruments.contains(k)) {
				named.push_back(k);
			}
			if (k == "balance") {
				named.push_back("balances");
			}
		}
		named.push_back("hand");
		for (const std::string &k : named) {
			if (!instruments.is_object() || !instruments.contains(k)) {
				continue;
			}
			const json &v = instruments.at(k);
			if (v.is_array()) {
				for (const json &one : v) {
					t.rows.push_back({ { text(words_of(k) + ": " + one.value("name", std::string())) }, { text(figures(one)) } });
				}
			} else {
				t.rows.push_back({ { text(words_of(k)) }, { text(figures(v)) } });
			}
		}
		if (!t.rows.empty()) {
			out.blocks.push_back(std::move(t));
		}
	}
	simplification_table(listed("instrument"), "None of the declared simplifications of the instruments touches it.");
	return true;
}

} // namespace lab::trust
