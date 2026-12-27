#include "conditions_json.hpp"

#include "chem/species.hpp"
#include "lab/tables.hpp"

namespace lab {

bool CondReader::fail(const std::string &reason) {
	if (why.empty()) {
		why = reason;
	}
	return false;
}

bool CondReader::item(const json &j, const char *key, std::string &out) {
	if (!j.is_string()) {
		return fail(std::string("\"") + key + "\" is not an item's id");
	}
	out = j.get<std::string>();
	bool supply = false; // (Stage 61: a supply, whose first copy has its id)
	for (const ItemView &s : bench.supplies) {
		supply = supply || s.id == out;
	}
	for (const TubingView &t : bench.tubings) { // (Stage 100: a tubing the bench laid, by its name: how its liquid stands)
		supply = supply || t.id == out;
	}
	return item_of(bench, out) != nullptr || supply || fail("the bench has no item \"" + out + "\"");
}

bool CondReader::number(const json &j, const char *key, std::optional<double> &out) {
	if (!j.is_number()) {
		return fail(std::string("\"") + key + "\" is not a number");
	}
	out = j.get<double>();
	return true;
}

bool CondReader::flag(const json &j, const char *key, std::optional<bool> &out) {
	if (!j.is_boolean()) {
		return fail(std::string("\"") + key + "\" is not true or false");
	}
	out = j.get<bool>();
	return true;
}

bool CondReader::species(const std::string &name) {
	const chem::SpeciesTable &table = table_of(bench.table); // (Stage 148: the bench's lab's)
	return table.has(table.find(name)) || fail("no species \"" + name + "\"");
}

bool CondReader::part_pattern(const json &j, PartPattern &p) {
	if (!j.is_object()) {
		return fail("a part's pattern is an object");
	}
	for (const auto &[key, v] : j.items()) {
		bool ok = true;
		if (key == "id" || key == "kind" || key == "what" || key == "measure") {
			ok = v.is_string() || fail("\"" + key + "\" is not a name");
			if (ok) {
				(key == "id" ? p.id : key == "kind" ? p.kind : key == "what" ? p.what : p.measure) = v.get<std::string>();
			}
		} else if (key == "item") {
			ok = item(v, "item", p.item);
		} else if (key == "compare") {
			Comparison::Op op = Comparison::Below;
			ok = (v.is_string() && op_of(v.get<std::string>(), op)) || fail("no comparison " + v.dump());
			p.op = op;
		} else if (key == "value_at_least") {
			ok = number(v, "value_at_least", p.value_at_least);
		} else if (key == "value_at_most") {
			ok = number(v, "value_at_most", p.value_at_most);
		} else if (key == "watching") {
			ok = flag(v, "watching", p.watching);
		} else if (key == "signals") {
			ok = flag(v, "signals", p.signals);
		} else if (key == "ringing") {
			ok = flag(v, "ringing", p.ringing);
		} else if (key == "rang") {
			ok = flag(v, "rang", p.rang);
		} else {
			ok = fail("a part's pattern has no key \"" + key + "\"");
		}
		if (!ok) {
			return false;
		}
	}
	return true;
}

bool CondReader::rig_pattern(const json &j, RigPattern &p) {
	if (!j.is_object()) {
		return fail("a rig's pattern is an object");
	}
	for (const auto &[key, v] : j.items()) {
		bool ok = true;
		if (key == "from" || key == "control") {
			ok = v.is_string() || fail("\"" + key + "\" is not a name");
			if (ok) {
				(key == "from" ? p.from : p.control) = v.get<std::string>();
			}
		} else if (key == "item") {
			ok = v.is_string() || fail("\"item\" is not a name"); // equipment, or a timer made in play
			if (ok) {
				p.item = v.get<std::string>();
			}
		} else if (key == "on_at_least") {
			ok = number(v, "on_at_least", p.on_at_least);
		} else if (key == "on_at_most") {
			ok = number(v, "on_at_most", p.on_at_most);
		} else if (key == "off_at_least") {
			ok = number(v, "off_at_least", p.off_at_least);
		} else if (key == "off_at_most") {
			ok = number(v, "off_at_most", p.off_at_most);
		} else if (key == "on_leaves") {
			ok = flag(v, "on_leaves", p.on_leaves);
		} else if (key == "off_leaves") {
			ok = flag(v, "off_leaves", p.off_leaves);
		} else if (key == "change") {
			ok = flag(v, "change", p.change);
		} else {
			ok = fail("a rig's pattern has no key \"" + key + "\"");
		}
		if (!ok) {
			return false;
		}
	}
	return true;
}

bool CondReader::cond(const json &j, Cond &c) {
	if (!j.is_object() || j.empty()) {
		return fail("a condition is not an object with keys");
	}
	std::optional<std::string> compare;
	std::optional<double> value, value_b;
	for (const auto &[key, value_j] : j.items()) {
		const json &v = value_j;
		bool ok = true;
		if (extra_key && extra_key(key, v, c, *this, ok)) {
			// the reader's own
		} else if (key == "item") {
			ok = item(v, "item", c.item);
		} else if (key == "place") {
			ok = v.is_string() || fail("\"place\" is not a place");
			if (ok) {
				c.place = v.get<std::string>();
				ok = *c.place == "cabinet" || *c.place == "bench" || *c.place == "on" || *c.place == "under" || *c.place == "outbox" || *c.place == "in" || *c.place == "held" || fail("no place \"" + *c.place + "\"");
			}
		} else if (key == "stands_in") { // (Stage 79)
			std::string id;
			ok = item(v, "stands_in", id);
			c.stands_in = id;
		} else if (key == "probe_on") { // (Stage 85) a spectral viewer's probe on an item
			std::string id;
			ok = item(v, "probe_on", id);
			c.probe_on = id;
		} else if (key == "probe_in_flame") { // (Stage 1027) and in its flame, not on its body
			std::string id;
			ok = item(v, "probe_in_flame", id);
			c.probe_in_flame = id;
		} else if (key == "on" || key == "under" || key == "drains_to" || key == "held_by") {
			std::string id;
			ok = item(v, key.c_str(), id);
			(key == "on" ? c.on : key == "under" ? c.under : key == "held_by" ? c.held_by : c.drains_to) = id;
		} else if (key == "logging" || key == "recorded") { // (Stage 54) a quantity's name
			if (!v.is_string()) {
				ok = fail(std::string("\"") + key + "\" names a quantity, \"celsius\", \"kpa\"...");
			} else {
				(key == "logging" ? c.logging : c.recorded) = v.get<std::string>();
			}
		} else if (key == "recorded_of") { // (Stage 1027) the item whose sample was in the instrument
			std::string id;
			ok = item(v, "recorded_of", id);
			c.recorded_of = id;
		} else if (key == "noted") { // (Stage 55) a label written in the notebook
			if (!v.is_string()) {
				ok = fail("\"noted\" names a label written in the notebook");
			} else {
				c.noted = v.get<std::string>();
			}
		} else if (key == "recorded_count") {
			if (!v.is_number_integer() || v.get<int>() < 1) {
				ok = fail("\"recorded_count\" is a whole number, at least 1");
			} else {
				c.recorded_count = v.get<int>();
			}
		} else if (key == "noted_count") {
			if (!v.is_number_integer() || v.get<int>() < 1) {
				ok = fail("\"noted_count\" is a whole number, at least 1");
			} else {
				c.noted_count = v.get<int>();
			}
		} else if (key == "noted_value") {
			if (!v.is_number()) {
				ok = fail("\"noted_value\" is a number");
			} else {
				c.noted_value = v.get<double>();
			}
		} else if (key == "submitted") {
			ok = flag(v, "submitted", c.submitted);
		} else if (key == "stirred") {
			ok = flag(v, "stirred", c.stirred);
		} else if (key == "spinning") { // (Stage 468)
			ok = flag(v, "spinning", c.spinning);
		} else if (key == "turning") { // (Stage 522)
			ok = flag(v, "turning", c.turning);
		} else if (key == "shaken") { // (Stage 560)
			ok = flag(v, "shaken", c.shaken);
		} else if (key == "cloudy") {
			ok = flag(v, "cloudy", c.cloudy);
		} else if (key == "lit") { // (Stage 124)
			ok = flag(v, "lit", c.lit);
		} else if (key == "capped") { // (Stage 101)
			ok = flag(v, "capped", c.capped);
		} else if (key == "drained") { // (Stage 773)
			ok = flag(v, "drained", c.drained);
		} else if (key == "pumping") {
			ok = flag(v, "pumping", c.pumping);
		} else if (key == "in") { // (Stage 1682) a water tap's sink or drain
			ok = (v.is_string() && (v.get<std::string>() == "sink" || v.get<std::string>() == "drain")) || fail("\"in\" is \"sink\" or \"drain\"");
			if (ok) {
				c.in = v.get<std::string>();
			}
		} else if (key == "walls") { // (Stage 441)
			ok = flag(v, "walls", c.walls);
		} else if (key == "caught_up") { // (Stage 111)
			ok = flag(v, "caught_up", c.caught_up);
		} else if (key == "lead") { // (Stage 140) a lead joins two terminals
			ok = (v.is_array() && v.size() == 2 && v[0].is_string() && v[1].is_string()) || fail("\"lead\" is two terminals, [\"led.anode\", \"copper1\"]");
			if (ok) {
				c.lead = std::array<std::string, 2>{ v[0].get<std::string>(), v[1].get<std::string>() };
			}
		} else if (key == "divided") {
			ok = flag(v, "divided", c.divided);
		} else if (key == "burst") {
			ok = flag(v, "burst", c.burst);
		} else if (key == "conserved") {
			ok = flag(v, "conserved", c.conserved);
		} else if (key == "slot") {
			ok = (v.is_number_integer() && v.get<int>() >= 1 && v.get<int>() <= OUTBOX_SLOTS) || fail("\"slot\" is a slot of the outbox, 1 to 6");
			if (ok) {
				c.slot = v.get<int>();
			}
		} else if (key == "goals_met") {
			ok = flag(v, "goals_met", c.goals_met);
		} else if (key == "goal") {
			ok = v.is_string() || fail("\"goal\" names a goal");
			if (ok) {
				c.goal = v.get<std::string>();
				ok = std::any_of(bench.goals.begin(), bench.goals.end(), [&](const Goal &g) { return g.id == *c.goal; }) || fail("the bench has no goal \"" + *c.goal + "\"");
			}
		} else if (key == "broken") {
			ok = flag(v, "broken", c.broken);
		} else if (key == "valve_at_least") {
			ok = number(v, "valve_at_least", c.valve_at_least);
		} else if (key == "valve_at_most") {
			ok = number(v, "valve_at_most", c.valve_at_most);
		} else if (key == "collar_at_least") { // (Stage 523)
			ok = number(v, "collar_at_least", c.collar_at_least);
		} else if (key == "collar_at_most") {
			ok = number(v, "collar_at_most", c.collar_at_most);
		} else if (key == "above_c") {
			ok = number(v, "above_c", c.above_c);
		} else if (key == "below_c") {
			ok = number(v, "below_c", c.below_c);
		} else if (key == "liquid_above_ml") {
			ok = number(v, "liquid_above_ml", c.liquid_above_ml);
		} else if (key == "liquid_below_ml") {
			ok = number(v, "liquid_below_ml", c.liquid_below_ml);
		} else if (key == "above_g") {
			ok = number(v, "above_g", c.above_g);
		} else if (key == "below_g") {
			ok = number(v, "below_g", c.below_g);
		} else if (key == "purity_above") {
			ok = number(v, "purity_above", c.purity_above);
		} else if (key == "speed_at_least") {
			ok = number(v, "speed_at_least", c.speed_at_least);
		} else if (key == "species") {
			ok = v.is_string() || fail("\"species\" is not a species' id");
			if (ok) {
				c.species = v.get<std::string>();
				ok = species(c.species);
			}
		} else if (key == "holds_only") {
			ok = v.is_array() || fail("\"holds_only\" is not a list of species");
			if (ok) {
				c.holds_only.emplace();
				for (const json &s : v) {
					ok = ok && (s.is_string() || fail("\"holds_only\" is not a list of species")) && species(s.get<std::string>());
					if (ok) {
						c.holds_only->push_back(s.get<std::string>());
					}
				}
			}
		} else if (key == "quantity") {
			ok = (v.is_object() && v.contains("what") && v["what"].is_string()) || fail("\"quantity\" is not {\"what\", \"measure\"}");
			if (ok) {
				Quantity q;
				q.what = v["what"].get<std::string>();
				q.measure = v.value("measure", std::string("g"));
				if (v.contains("item")) {
					ok = item(v["item"], "item", q.item);
				}
				for (const auto &[k, unused] : v.items()) {
					(void)unused;
					ok = ok && ((k == "what" || k == "measure" || k == "item") || fail("a quantity has no key \"" + k + "\""));
				}
				std::string why_not;
				ok = ok && (valid(table_of(bench.table), q, why_not) || fail(why_not));
				c.quantity = q;
			}
		} else if (key == "compare") {
			ok = v.is_string() || fail("\"compare\" is not a comparison's name");
			if (ok) {
				compare = v.get<std::string>();
			}
		} else if (key == "value") {
			ok = number(v, "value", value);
		} else if (key == "values") {
			ok = (v.is_array() && v.size() == 2 && v[0].is_number() && v[1].is_number()) || fail("\"values\" is not [low, high]");
			if (ok) {
				value = v[0].get<double>();
				value_b = v[1].get<double>();
			}
		} else if (key == "part") {
			ok = part_pattern(v, c.part.emplace());
		} else if (key == "wire") {
			ok = (v.is_object() && v.size() <= 2) || fail("a wire is {\"from\", \"to\"}: a part's id or kind each");
			if (ok) {
				WirePattern &w = c.wire.emplace();
				w.from = v.value("from", std::string());
				w.to = v.value("to", std::string());
			}
		} else if (key == "rig") {
			ok = rig_pattern(v, c.rig.emplace());
		} else if (key == "all" || key == "any") {
			ok = (v.is_array() && !v.empty()) || fail("\"" + key + "\" is not a list of conditions");
			for (size_t i = 0; ok && i < v.size(); ++i) {
				Cond inner;
				ok = cond(v[i], inner);
				(key == "all" ? c.all : c.any).push_back(std::move(inner));
			}
		} else if (key == "selected") {
			std::string id;
			ok = item(v, "selected", id);
			c.selected = id;
		} else if (key == "not") {
			Cond inner;
			ok = cond(v, inner);
			c.nots.push_back(std::move(inner));
		} else {
			ok = fail("a condition has no key \"" + key + "\"");
		}
		if (!ok) {
			return false;
		}
	}
	if (c.quantity || compare || value) {
		if (!c.quantity || !compare || !value) {
			return fail("a comparison is {\"quantity\", \"compare\", \"value\" or \"values\"}");
		}
		Comparison::Op op = Comparison::Below;
		if (!op_of(*compare, op)) {
			return fail("no comparison \"" + *compare + "\"");
		}
		if (two_values(op) != value_b.has_value()) {
			return fail(two_values(op) ? "\"" + *compare + "\" compares with \"values\": [low, high]" : "\"" + *compare + "\" compares with one \"value\"");
		}
		c.comparison = Comparison{ op, *value, value_b.value_or(0.0) };
		std::string why_not;
		if (!valid(c.comparison, why_not)) {
			return fail(why_not);
		}
		if (c.quantity->item.empty() && c.item.empty()) {
			return fail("a quantity names no \"item\"");
		}
	}
	if (c.recorded_of && !c.recorded) {
		return fail("a condition's \"recorded_of\" names whose sample a \"recorded\" reading was of: it wants \"recorded\""); // (Stage 1027)
	}
	const bool per_item = c.probe_in_flame || c.place || c.on || c.under || c.drains_to || c.held_by || c.stands_in || c.submitted || c.slot || c.stirred || c.spinning || c.turning || c.shaken || c.cloudy || c.lit || c.caught_up || c.burst || c.valve_at_least || c.valve_at_most || c.collar_at_least || c.collar_at_most || c.above_c || c.below_c ||
			c.liquid_above_ml || c.liquid_below_ml || !c.species.empty() || c.holds_only;
	if (per_item && c.item.empty()) {
		return fail("a condition on an item names no \"item\"");
	}
	if (!c.species.empty() && !c.above_g && !c.below_g && !c.purity_above) {
		return fail("a condition names \"" + c.species + "\" but no \"above_g\", \"below_g\" or \"purity_above\"");
	}
	if (!c.in.empty() && (c.species.empty() || (!c.above_g && !c.below_g) || c.purity_above || c.walls)) {
		return fail("a condition's \"in\" reads an amount of a species in the tap's sink or drain: \"species\" with \"above_g\" or \"below_g\", no \"purity_above\" or \"walls\""); // (Stage 1682)
	}
	if (c.walls && !c.above_g && !c.below_g) {
		return fail("a condition's \"walls\" counts an amount: it wants \"above_g\" or \"below_g\""); // (Stage 441)
	}
	if ((c.above_g || c.below_g || c.purity_above) && c.species.empty()) {
		return fail("a condition on an amount names no \"species\"");
	}
	return true;
}

} // namespace lab
