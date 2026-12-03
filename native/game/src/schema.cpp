// Formats, declared once: the check and the JSON Schema (Stage 143, GAME_SPEC §13.8; the tables: schema_tables.cpp)
#include "schema_check.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <sstream>

namespace lab::schema {

using json = nlohmann::json;
using ordered = nlohmann::ordered_json;

namespace {

// A value's types: a whole number is an integer, and unsigned at 0 or more (5.0 too, as JSON Schema has it)
uint16_t types_of(const json &v) {
	switch (v.type()) {
	case json::value_t::number_unsigned:
		return NUMBER | INTEGER | UNSIGNED;
	case json::value_t::number_integer:
		return NUMBER | INTEGER | (v.get<int64_t>() >= 0 ? UNSIGNED : 0);
	case json::value_t::number_float: {
		const double d = v.get<double>();
		const bool whole = std::isfinite(d) && std::floor(d) == d;
		return NUMBER | (whole ? INTEGER : 0) | (whole && d >= 0.0 ? UNSIGNED : 0);
	}
	case json::value_t::string:
		return STRING;
	case json::value_t::boolean:
		return BOOL;
	case json::value_t::array:
		return ARRAY;
	case json::value_t::object:
		return OBJECT;
	case json::value_t::null:
		return NUL;
	default:
		return 0;
	}
}

std::string name_of(const json &v) {
	switch (v.type()) {
	case json::value_t::number_unsigned:
	case json::value_t::number_integer:
		return "a whole number";
	case json::value_t::number_float:
		return "a number";
	case json::value_t::string:
		return "a string";
	case json::value_t::boolean:
		return "true or false";
	case json::value_t::array:
		return "a list";
	case json::value_t::object:
		return "an object";
	case json::value_t::null:
		return "null";
	default:
		return "a value";
	}
}

std::string names_of(uint16_t types) {
	std::vector<std::string> said;
	if ((types & NUMBER) != 0) {
		said.emplace_back("a number");
	} else if ((types & INTEGER) != 0) {
		said.emplace_back("a whole number");
	} else if ((types & UNSIGNED) != 0) {
		said.emplace_back("a whole number, 0 or more");
	}
	if ((types & STRING) != 0) {
		said.emplace_back("a string");
	}
	if ((types & BOOL) != 0) {
		said.emplace_back("true or false");
	}
	if ((types & ARRAY) != 0) {
		said.emplace_back("a list");
	}
	if ((types & OBJECT) != 0) {
		said.emplace_back("an object");
	}
	if ((types & NUL) != 0) {
		said.emplace_back("null");
	}
	std::string out;
	for (size_t n = 0; n < said.size(); ++n) {
		out += (n == 0 ? "" : n + 1 == said.size() ? " or " : ", ") + said[n];
	}
	return out;
}

size_t distance(std::string_view a, std::string_view b) {
	std::vector<size_t> row(b.size() + 1);
	for (size_t j = 0; j <= b.size(); ++j) {
		row[j] = j;
	}
	for (size_t i = 1; i <= a.size(); ++i) {
		size_t diagonal = row[0];
		row[0] = i;
		for (size_t j = 1; j <= b.size(); ++j) {
			const size_t up = row[j];
			row[j] = std::min({ row[j] + 1, row[j - 1] + 1, diagonal + (a[i - 1] == b[j - 1] ? 0 : 1) });
			diagonal = up;
		}
	}
	return row[b.size()];
}

// The declared name nearest a refused one, if near enough to be its typo
std::string nearest(std::string_view key, const std::vector<const Key *> &keys) {
	std::string best;
	size_t least = std::max<size_t>(2, key.size() / 3) + 1;
	for (const Key *k : keys) {
		const size_t d = distance(key, k->name);
		if (d < least) {
			least = d;
			best = k->name;
		}
	}
	return best;
}

std::string at(const std::string &where, std::string_view key) {
	return where.empty() ? std::string(key) : where + "." + std::string(key);
}

std::string number_text(double d) {
	std::ostringstream out;
	out << d;
	return out.str();
}

bool value(const json &v, const Key &k, std::string &why, const std::string &where);

bool elements(const json &v, const Key &k, std::string &why, const std::string &where) {
	if (k.length >= 0 && v.size() != static_cast<size_t>(k.length)) {
		why = where + ": a list of " + std::to_string(k.length) + ", not of " + std::to_string(v.size());
		return false;
	}
	Key element;
	element.types = k.items;
	element.of = k.of;
	element.lo = k.lo;
	element.hi = k.hi;
	element.one_of = k.one_of;
	for (size_t n = 0; n < v.size(); ++n) {
		if (!value(v[n], element, why, where + "[" + std::to_string(n) + "]")) {
			return false;
		}
	}
	return true;
}

bool value(const json &v, const Key &k, std::string &why, const std::string &where) {
	const uint16_t has = types_of(v);
	if ((has & k.types) == 0) {
		why = where + ": " + name_of(v) + ", where " + names_of(k.types) + " is asked";
		return false;
	}
	if (v.is_number() && (k.types & (NUMBER | INTEGER | UNSIGNED)) != 0) {
		const double d = v.get<double>();
		if (!(d >= k.lo && d <= k.hi)) {
			why = where + ": " + number_text(d) + " is outside " + number_text(k.lo) + " to " + number_text(k.hi);
			if (*k.unit != '\0') {
				why += std::string(" ") + k.unit;
			}
			return false;
		}
	}
	if (v.is_string() && !k.one_of.empty() && std::find(k.one_of.begin(), k.one_of.end(), v.get<std::string>()) == k.one_of.end()) {
		why = where + ": \"" + v.get<std::string>() + "\" is not one of";
		for (size_t n = 0; n < k.one_of.size(); ++n) {
			why += (n == 0 ? " \"" : ", \"") + k.one_of[n] + "\"";
		}
		return false;
	}
	if (v.is_array() && (k.items != ANY || k.of != nullptr || k.length >= 0)) {
		return elements(v, k, why, where);
	}
	if (v.is_object() && k.of != nullptr) {
		return check(v, *k.of, why, where);
	}
	return true;
}

} // namespace

bool check(const json &j, const Object &object, std::string &why, const std::string &where) {
	const std::string place = where.empty() ? std::string("the document") : where;
	if (!j.is_object()) {
		why = place + ": " + name_of(j) + ", where " + object.name + " (an object) is asked";
		return false;
	}
	std::vector<const Key *> keys;
	for (const Key &k : object.keys) {
		keys.push_back(&k);
	}
	std::string kind = object.name;
	if (object.variant != nullptr) {
		const std::string variant(object.variant);
		if (j.contains(variant) && !j.at(variant).is_string()) {
			why = at(where, variant) + ": " + name_of(j.at(variant)) + ", where a string is asked";
			return false;
		}
		if (!j.contains(variant)) {
			// a key mistyped for it is named first ("go": did you mean "do"?)
			const Key only{ .name = object.variant };
			for (const auto &[name, v] : j.items()) {
				const auto named = [&name](const Key &k) { return name == k.name; };
				bool declared = std::any_of(object.keys.begin(), object.keys.end(), named);
				for (const auto &[kind_name, o] : object.variants) {
					declared = declared || std::any_of(o->keys.begin(), o->keys.end(), named);
				}
				if (!declared && nearest(name, { &only }) == variant) {
					why = at(where, name) + ": not a key of " + object.name + " (did you mean \"" + variant + "\"?)";
					return false;
				}
			}
			why = at(where, variant) + ": required in " + object.name;
			return false;
		}
		const std::string chosen = j.at(variant).get<std::string>();
		const Object *of = nullptr;
		for (const auto &[name, o] : object.variants) {
			if (name == chosen) {
				of = o;
			}
		}
		if (of == nullptr) {
			why = at(where, variant) + ": \"" + chosen + "\" is not one of " + object.name + "'s";
			std::vector<Key> named;
			for (const auto &[name, o] : object.variants) {
				named.push_back(Key{ .name = name.c_str() });
			}
			std::vector<const Key *> pointed;
			for (const Key &k : named) {
				pointed.push_back(&k);
			}
			const std::string near = nearest(chosen, pointed);
			if (!near.empty()) {
				why += " (did you mean \"" + near + "\"?)";
			}
			return false;
		}
		for (const Key &k : of->keys) {
			keys.push_back(&k);
		}
		kind = of->name;
	}
	for (const Key *k : keys) {
		if (k->required && !j.contains(k->name)) {
			why = at(where, k->name) + ": required in " + kind;
			return false;
		}
	}
	for (const auto &[name, v] : j.items()) {
		if (object.variant != nullptr && name == object.variant) {
			continue;
		}
		const auto found = std::find_if(keys.begin(), keys.end(), [&name](const Key *k) { return name == k->name; });
		if (found != keys.end()) {
			if (!value(v, **found, why, at(where, name))) {
				return false;
			}
			continue;
		}
		if (object.free != 0) {
			Key free;
			free.types = object.free;
			free.of = object.free_of;
			if (!value(v, free, why, at(where, name))) {
				return false;
			}
			continue;
		}
		why = at(where, name) + ": not a key of " + kind;
		const std::string near = nearest(name, keys);
		if (!near.empty()) {
			why += " (did you mean \"" + near + "\"?)";
		}
		return false;
	}
	return true;
}

std::vector<std::string> formats() {
	return table_names();
}

const Object *format(std::string_view name) {
	return table(name);
}

bool check(std::string_view json_text, std::string_view format_name, std::string &why) {
	const Object *object = table(format_name);
	if (object == nullptr) {
		why = "no format \"" + std::string(format_name) + "\"";
		return false;
	}
	return check(json_text, *object, why);
}

bool check(std::string_view json_text, const Object &object, std::string &why) {
	json j;
	try {
		j = json::parse(json_text, nullptr, true, true);
	} catch (const std::exception &e) {
		why = std::string("not JSON: ") + e.what();
		return false;
	}
	return check(j, object, why);
}

namespace {

// JSON Schema 2020-12 (Stage 143): each object a definition of its own, by a name made from what it is
struct Printer {
	std::map<const Object *, std::string> names;
	ordered defs = ordered::object();

	static std::string slug(const std::string &name) {
		std::string out;
		for (const char c : name) {
			if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) {
				out += c;
			} else if (c >= 'A' && c <= 'Z') {
				out += static_cast<char>(c - 'A' + 'a');
			} else if (!out.empty() && out.back() != '_') {
				out += '_';
			}
		}
		while (!out.empty() && out.back() == '_') {
			out.pop_back();
		}
		for (const char *article : { "a_", "an_", "the_" }) {
			const std::string a(article);
			if (out.rfind(a, 0) == 0) {
				out = out.substr(a.size());
			}
		}
		return out.empty() ? std::string("object") : out;
	}

	static ordered types(uint16_t t) {
		std::vector<std::string> out;
		if ((t & NUMBER) != 0) {
			out.emplace_back("number");
		} else if ((t & (INTEGER | UNSIGNED)) != 0) {
			out.emplace_back("integer");
		}
		if ((t & STRING) != 0) {
			out.emplace_back("string");
		}
		if ((t & BOOL) != 0) {
			out.emplace_back("boolean");
		}
		if ((t & ARRAY) != 0) {
			out.emplace_back("array");
		}
		if ((t & OBJECT) != 0) {
			out.emplace_back("object");
		}
		if ((t & NUL) != 0) {
			out.emplace_back("null");
		}
		return out.size() == 1 ? ordered(out.front()) : ordered(out);
	}

	std::string ref(const Object &o) {
		const auto found = names.find(&o);
		if (found != names.end()) {
			return "#/$defs/" + found->second;
		}
		std::string name = slug(o.name);
		for (int n = 2; std::any_of(names.begin(), names.end(), [&name](const auto &p) { return p.second == name; }); ++n) {
			name = slug(o.name) + "_" + std::to_string(n);
		}
		names[&o] = name;
		defs[name] = nullptr; // its place, in order, before what it holds
		defs[name] = object(o);
		return "#/$defs/" + name;
	}

	ordered key(const Key &k) {
		ordered s = ordered::object();
		std::string doc = k.doc;
		if (*k.unit != '\0') {
			doc += std::string(doc.empty() ? "" : " ") + "[" + k.unit + "]";
		}
		if (!doc.empty()) {
			s["description"] = doc;
		}
		const ordered element = value(k.types, k);
		for (const auto &[name, v] : element.items()) {
			s[name] = v;
		}
		return s;
	}

	// What a value of `t` is, with `k`'s range, values, keys and elements
	ordered value(uint16_t t, const Key &k) {
		ordered s = ordered::object();
		const bool numbers = (t & (NUMBER | INTEGER | UNSIGNED)) != 0;
		const bool strings = (t & STRING) != 0;
		if (strings && !k.one_of.empty() && t != STRING) {
			// a number or one of some words (a thermal camera's "room"): either
			ordered words = ordered::object();
			words["type"] = "string";
			words["enum"] = k.one_of;
			Key rest = k;
			rest.one_of.clear();
			s["anyOf"] = ordered::array({ value(static_cast<uint16_t>(t & ~STRING), rest), words });
			return s;
		}
		if ((t & OBJECT) != 0 && k.of != nullptr && t != OBJECT && t != ANY) {
			// an object of its keys or something else (an experiment's bench, its file's name): either, since a $ref
			// beside a type holds every value to the object's keys
			ordered held = ordered::object();
			held["$ref"] = ref(*k.of);
			s["anyOf"] = ordered::array({ held, value(static_cast<uint16_t>(t & ~OBJECT), k) });
			return s;
		}
		if (t != ANY) {
			s["type"] = types(t);
		}
		if (numbers) {
			double lo = k.lo;
			if ((t & (NUMBER | INTEGER)) == 0 && (t & UNSIGNED) != 0) {
				lo = std::max(lo, 0.0);
			}
			if (std::isfinite(lo)) {
				s["minimum"] = lo;
			}
			if (std::isfinite(k.hi)) {
				s["maximum"] = k.hi;
			}
		}
		if (strings && !k.one_of.empty()) {
			s["enum"] = k.one_of;
		}
		if ((t & OBJECT) != 0 && k.of != nullptr) {
			if (t == OBJECT) {
				s.erase("type");
			}
			s["$ref"] = ref(*k.of);
		}
		if ((t & ARRAY) != 0 && (k.items != ANY || k.of != nullptr || k.length >= 0)) {
			Key element;
			element.of = k.of;
			element.lo = k.lo;
			element.hi = k.hi;
			element.one_of = k.one_of;
			if (k.items != ANY || k.of != nullptr) {
				s["items"] = value(k.items, element);
			}
			if (k.length >= 0) {
				s["minItems"] = k.length;
				s["maxItems"] = k.length;
			}
			if ((t & ~ARRAY) == 0) {
				s.erase("minimum");
				s.erase("maximum");
				s.erase("enum");
			}
		}
		return s;
	}

	ordered properties(const std::vector<const Key *> &keys, ordered &required) {
		ordered p = ordered::object();
		for (const Key *k : keys) {
			p[k->name] = key(*k);
			if (k->required) {
				required.push_back(k->name);
			}
		}
		return p;
	}

	ordered object(const Object &o) {
		ordered s = ordered::object();
		s["type"] = "object";
		if (*o.doc != '\0') {
			s["description"] = o.doc;
		} else {
			s["description"] = o.name;
		}
		std::vector<const Key *> keys;
		for (const Key &k : o.keys) {
			keys.push_back(&k);
		}
		if (o.variant != nullptr) {
			ordered options = ordered::array();
			for (const auto &[name, v] : o.variants) {
				ordered option = ordered::object();
				option["type"] = "object";
				option["description"] = v->name;
				std::vector<const Key *> all = keys;
				for (const Key &k : v->keys) {
					all.push_back(&k);
				}
				ordered required = ordered::array({ o.variant });
				ordered p = ordered::object();
				p[o.variant] = ordered{ { "const", name } };
				const ordered listed = properties(all, required);
				for (const auto &[n, schema] : listed.items()) {
					p[n] = schema;
				}
				option["properties"] = p;
				option["required"] = required;
				option["additionalProperties"] = false;
				options.push_back(option);
			}
			s["oneOf"] = options;
			return s;
		}
		ordered required = ordered::array();
		s["properties"] = properties(keys, required);
		if (!required.empty()) {
			s["required"] = required;
		}
		if (o.free != 0) {
			Key free;
			free.types = o.free;
			free.of = o.free_of;
			s["additionalProperties"] = value(o.free, free);
		} else {
			s["additionalProperties"] = false;
		}
		return s;
	}
};

} // namespace

std::string json_schema(std::string_view format_name) {
	const Object *object = table(format_name);
	if (object == nullptr) {
		return {};
	}
	Printer printer;
	ordered s = ordered::object();
	s["$schema"] = "https://json-schema.org/draft/2020-12/schema";
	s["title"] = std::string(format_name);
	s["$ref"] = printer.ref(*object);
	s["$defs"] = printer.defs;
	return s.dump(2) + "\n";
}

} // namespace lab::schema
