#pragma once

// (Stage 177, GAME_SPEC §13 Save and load, §18 D6; docs/TDD_177_DECLARED_STATE.md) The lab's state declared once. A
// struct's record is a list of fields, each bound to its member: its key in a save, its encoding, its default (it is
// written only where it differs from it, unless it is always written), the stage that added it and whether the
// digest reads it. A save is written and read from the records; the digest keeps its own code and is held to them
// (D6). The lab's own: what it declares is the lab's internal state.
#include "lab/schema.hpp"

#include "chem/world.hpp"

#include <nlohmann/json.hpp>

#include <cstdint>
#include <concepts>
#include <cstring>
#include <deque>
#include <mutex>
#include <functional>
#include <span>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace lab {

inline namespace lab_impl {

// a double as its bits, so that a save holds it exactly
inline std::string bits(double v) {
	static const char digits[] = "0123456789abcdef";
	uint64_t u = 0;
	static_assert(sizeof u == sizeof v);
	std::memcpy(&u, &v, sizeof u);
	std::string out = "f";
	for (int shift = 60; shift >= 0; shift -= 4) {
		out += digits[(u >> shift) & 0xf];
	}
	return out;
}

inline bool from_bits(const nlohmann::json &j, double &v) {
	if (!j.is_string()) {
		return false;
	}
	const std::string text = j.get<std::string>();
	if (text.size() != 17 || text[0] != 'f') {
		return false;
	}
	uint64_t u = 0;
	for (size_t i = 1; i < text.size(); ++i) {
		const char ch = text[i];
		const int digit = ch >= '0' && ch <= '9' ? ch - '0' : ch >= 'a' && ch <= 'f' ? ch - 'a' + 10 : -1;
		if (digit < 0) {
			return false;
		}
		u = u << 4 | static_cast<uint64_t>(digit);
	}
	std::memcpy(&v, &u, sizeof v);
	return true;
}

} // namespace lab_impl

namespace state {

using json = nlohmann::json;

// Whether the digest reads a field (D6): it does; it does not (where an item stands, an id, the notebook); or the
// field is not saved at all and is made again as a lab loads (named in the record, with what makes it)
enum class Digest : uint8_t { Digested, NotDigested, Derived };

struct DigestIds; // (Stage 824) below
struct Staging; // what a save holds that is built after it is read (state_tables.hpp)

// what reading and writing a save needs beyond a field's own value
struct Ctx {
	int format = 1; // chem-save/1 or /2
	bool exact = true; // a number by its bits (a save), or as a number (a report that shows the same state)
	Staging *stage = nullptr; // reading: what is kept to be built from once the world is
	bool digest = false; // (Stage 181) writing what the digest reads: only the fields declared digested
	// (Stage 824) what the digest names a species and a reaction by: none, by its place (the self-test's)
	const DigestIds *ids = nullptr;
};

// (Stage 824, GAME_SPEC §18 D6) the ids the digest names places by: the lab's species, its simulation's rated reactions
// and its equilibria, each in its own order. A place by its id, not its number: a species or a reaction put into the
// tables before others moves no digest
struct DigestIds {
	std::vector<std::string> species, rated, equilibria;
};

// a species' place as the digest names it: its id (with no ids, or a place the tables have not: '#' and the place)
inline std::string species_id(const Ctx &ctx, int64_t k) {
	if (ctx.ids != nullptr && k >= 0 && static_cast<size_t>(k) < ctx.ids->species.size()) {
		return ctx.ids->species[static_cast<size_t>(k)];
	}
	return "#" + std::to_string(k);
}

// a reaction's place as the digest names it, of the rated ones then the equilibria (as a step's extents are)
inline std::string reaction_id(const Ctx &ctx, size_t k) {
	if (ctx.ids != nullptr && k < ctx.ids->rated.size()) {
		return ctx.ids->rated[k];
	}
	if (ctx.ids != nullptr && k - ctx.ids->rated.size() < ctx.ids->equilibria.size()) {
		return ctx.ids->equilibria[k - ctx.ids->rated.size()];
	}
	return "#" + std::to_string(k);
}

template <class S>
class Record;

constexpr const char *NOT_A_NUMBER = "the save holds a number that is not one";

template <class S>
struct Field {
	const char *key = "";
	std::vector<std::string> members; // the struct's members it holds, by name (D6's lint)
	Digest digest = Digest::Digested;
	int stage = 0; // the stage that added it (0: the save's first form)
	bool required = false; // refused where it is absent (else it keeps its default)
	std::function<bool(const S &)> required_where; // required only where this holds of what is read before it (its kind)
	std::function<bool(const S &)> present; // whether it is written (none: always)
	std::function<json(const S &, const Ctx &)> put;
	std::function<bool(const json &, S &, const Ctx &)> get; // false: not a value of its encoding
	std::function<bool(const S &, std::string &)> check; // after the record is read: false, with why
	std::function<void(S &)> otherwise; // where it is absent: what it is then, from what was read before it
	const char *refusal = NOT_A_NUMBER; // why a value that is not one of its encoding is refused
	schema::Key shape; // its key in the declared format
	std::vector<Field> parts; // a group's (an object's keys, or an array's places)
	std::function<const schema::Object *()> of; // a list's: its elements' record, as a format

	Field &always() {
		present = nullptr;
		return *this;
	}
	Field &when(std::function<bool(const S &)> p) {
		present = std::move(p);
		return *this;
	}
	Field &req() {
		required = true;
		return *this;
	}
	// required where `w` holds of the struct as read so far (the fields before it: its kind)
	Field &req(std::function<bool(const S &)> w) {
		required = true;
		required_where = std::move(w);
		return *this;
	}
	Field &since(int s) {
		stage = s;
		return *this;
	}
	Field &not_digested() {
		digest = Digest::NotDigested;
		for (Field &p : parts) {
			p.not_digested();
		}
		return *this;
	}
	Field &absent(std::function<void(S &)> o) {
		otherwise = std::move(o);
		return *this;
	}
	Field &refused_as(const char *why) {
		refusal = why;
		return *this;
	}
	Field &checked(std::function<bool(const S &, std::string &)> c) {
		check = std::move(c);
		return *this;
	}
	Field &doc(const char *d) {
		shape.doc = d;
		return *this;
	}
	// (Stage 824) what the digest reads of it, written in place of its save's form (a place named by its id)
	Field &digest_as(std::function<json(const S &, const Ctx &)> d) {
		put = [saved = put, d = std::move(d)](const S &s, const Ctx &ctx) { return ctx.digest ? d(s, ctx) : saved(s, ctx); };
		return *this;
	}
};

namespace detail {

template <class S>
const S &defaults() {
	static const S d{};
	return d;
}

// whether a value can be told equal: a list, by its elements (a vector declares == for any)
template <class T>
constexpr bool comparable() {
	if constexpr (requires { typename T::value_type; }) {
		return std::equality_comparable<typename T::value_type>;
	} else {
		return std::equality_comparable<T>;
	}
}

template <class T>
bool same(const T &a, const T &b) {
	if constexpr (std::is_floating_point_v<T>) {
		return std::memcmp(&a, &b, sizeof a) == 0; // bit for bit: a NaN default is its own
	} else if constexpr (requires { a.index; }) {
		return a.index == b.index;
	} else if constexpr (comparable<T>()) {
		return a == b;
	} else {
		return a.empty() && b.empty(); // a list of what has no equality: the same only as none
	}
}

// what `at` reaches in `s` (a member pointer, or a callable taking the struct and giving a reference)
template <class S, class At>
decltype(auto) at_of(At &at, S &s) {
	return std::invoke(at, s);
}

template <class S, class At>
std::function<bool(const S &)> differs(At at) {
	return [at](const S &s) { return !same(std::invoke(at, s), std::invoke(at, defaults<S>())); };
}

template <class S, class At>
Field<S> base(const char *key, At at, const char *member, uint16_t types) {
	Field<S> f;
	f.key = key;
	f.members = { member };
	f.present = differs<S>(at);
	f.shape.name = key;
	f.shape.types = types;
	return f;
}

} // namespace detail

// A number, by its bits
template <class S, class At>
Field<S> num(const char *key, At at, const char *member) {
	Field<S> f = detail::base<S>(key, at, member, schema::STRING);
	f.put = [at](const S &s, const Ctx &ctx) { return ctx.exact ? json(bits(std::invoke(at, s))) : json(std::invoke(at, s)); };
	f.get = [at](const json &j, S &s, const Ctx &) { return from_bits(j, std::invoke(at, s)); };
	return f;
}

// Numbers, each by its bits
template <class S, class At>
Field<S> nums(const char *key, At at, const char *member) {
	Field<S> f = detail::base<S>(key, at, member, schema::ARRAY);
	f.shape.items = schema::STRING;
	f.put = [at](const S &s, const Ctx &ctx) {
		json out = json::array();
		const auto &values = std::invoke(at, s);
		for (size_t k = 0; k < values.size(); ++k) {
			const double v = values[k];
			uint64_t u = 0;
			std::memcpy(&u, &v, sizeof u);
			if (ctx.digest) { // (Stage 181) to the digest, its places whose bits are not all nought, each with its place
				if (u != 0) {
					out.push_back({ k, u });
				}
				continue;
			}
			out.push_back(ctx.exact ? json(bits(v)) : json(v));
		}
		if (ctx.digest) {
			out.push_back(values.size()); // (and how many there are)
		}
		return out;
	};
	f.get = [at](const json &j, S &s, const Ctx &) {
		if (!j.is_array()) {
			return false;
		}
		auto &out = std::invoke(at, s);
		out.clear();
		for (const json &e : j) {
			double v = 0.0;
			if (!from_bits(e, v)) {
				return false;
			}
			out.push_back(v);
		}
		return true;
	};
	return f;
}

// A value as JSON holds it (whole numbers in quanta, a mask, a list of them)
template <class S, class At>
Field<S> plain(const char *key, At at, const char *member, uint16_t types) {
	Field<S> f = detail::base<S>(key, at, member, types);
	f.put = [at](const S &s, const Ctx &ctx) {
		using T = std::remove_cvref_t<decltype(std::invoke(at, s))>;
		if constexpr (requires(const T &v) { requires std::is_integral_v<typename T::value_type>; v.size(); }) {
			if (ctx.digest) { // (Stage 181) to the digest, a list of whole numbers by its places not nought
				const T &values = std::invoke(at, s);
				json out = json::array();
				for (size_t k = 0; k < values.size(); ++k) {
					if (values[k] != 0) {
						out.push_back({ k, values[k] });
					}
				}
				out.push_back(values.size());
				return out;
			}
		}
		if constexpr (std::is_same_v<T, chem::SparseCounts>) { // (Stage 525) one a species, noughts and all
			return json(std::invoke(at, s).all());
		} else {
			return json(std::invoke(at, s));
		}
	};
	f.get = [at](const json &j, S &s, const Ctx &) {
		using T = std::remove_cvref_t<decltype(std::invoke(at, s))>;
		try {
			if constexpr (std::is_same_v<T, chem::SparseCounts>) {
				std::invoke(at, s) = chem::SparseCounts(j.get<std::vector<int64_t>>());
			} else {
				std::invoke(at, s) = j.get<T>();
			}
		} catch (const std::exception &) {
			return false;
		}
		return true;
	};
	return f;
}

// A number that may be none: its bits, or null
template <class S, class At>
Field<S> maybe(const char *key, At at, const char *member) {
	Field<S> f = detail::base<S>(key, at, member, schema::STRING | schema::NUL);
	f.put = [at](const S &s, const Ctx &ctx) {
		const auto &v = std::invoke(at, s);
		return !v ? json(nullptr) : ctx.exact ? json(bits(*v)) : json(*v);
	};
	f.get = [at](const json &j, S &s, const Ctx &) {
		auto &v = std::invoke(at, s);
		if (j.is_null()) {
			v.reset();
			return true;
		}
		double d = 0.0;
		if (!from_bits(j, d)) {
			return false;
		}
		v = d;
		return true;
	};
	return f;
}

// A length of time in ticks (Stage 115): whole sixtieths of a second where it is one, else {"ticks": n}
template <class S, class At>
Field<S> time(const char *key, At at, const char *member) {
	Field<S> f = detail::base<S>(key, at, member, schema::INTEGER | schema::OBJECT);
	f.put = [at](const S &s, const Ctx &) {
		const int64_t t = std::invoke(at, s);
		return t % chem::STEP_TICKS == 0 ? json(t / chem::STEP_TICKS) : json{ { "ticks", t } };
	};
	f.get = [at](const json &j, S &s, const Ctx &) {
		if (j.is_object() && j.contains("ticks") && j.at("ticks").is_number_integer()) {
			std::invoke(at, s) = j.at("ticks").get<int64_t>();
			return true;
		}
		if (!j.is_number_integer()) {
			return false;
		}
		std::invoke(at, s) = j.get<int64_t>() * chem::STEP_TICKS;
		return true;
	};
	return f;
}

// A whole number (an index of an item, a count, a time in ticks)
template <class S, class At>
Field<S> whole(const char *key, At at, const char *member) {
	Field<S> f = detail::base<S>(key, at, member, schema::INTEGER);
	f.put = [at](const S &s, const Ctx &) { return json(std::invoke(at, s)); };
	f.get = [at](const json &j, S &s, const Ctx &) {
		using T = std::remove_reference_t<decltype(std::invoke(at, s))>;
		if (!j.is_number_integer()) {
			return false;
		}
		std::invoke(at, s) = j.get<T>();
		return true;
	};
	return f;
}

template <class S, class At>
Field<S> truth(const char *key, At at, const char *member) {
	Field<S> f = detail::base<S>(key, at, member, schema::BOOL);
	f.put = [at](const S &s, const Ctx &) { return json(static_cast<bool>(std::invoke(at, s))); };
	f.get = [at](const json &j, S &s, const Ctx &) {
		if (!j.is_boolean()) {
			return false;
		}
		std::invoke(at, s) = j.get<bool>();
		return true;
	};
	return f;
}

template <class S, class At>
Field<S> text(const char *key, At at, const char *member) {
	Field<S> f = detail::base<S>(key, at, member, schema::STRING);
	f.put = [at](const S &s, const Ctx &) { return json(std::invoke(at, s)); };
	f.get = [at](const json &j, S &s, const Ctx &) {
		if (!j.is_string()) {
			return false;
		}
		std::invoke(at, s) = j.get<std::string>();
		return true;
	};
	return f;
}

// A cell or an edge of the world, by its index (-1: none)
template <class S, class At>
Field<S> ref(const char *key, At at, const char *member) {
	Field<S> f = detail::base<S>(key, at, member, schema::INTEGER);
	f.shape.lo = -1;
	f.put = [at](const S &s, const Ctx &) { return json(std::invoke(at, s).index); };
	f.get = [at](const json &j, S &s, const Ctx &) {
		if (!j.is_number_integer()) {
			return false;
		}
		std::invoke(at, s).index = j.get<int32_t>();
		return true;
	};
	return f;
}

// An enum: in chem-save/1 its number, in /2 its name (`names` in the enum's order)
template <class S, class At>
Field<S> named(const char *key, At at, const char *member, std::span<const char *const> names) {
	Field<S> f = detail::base<S>(key, at, member, schema::STRING);
	for (const char *n : names) {
		f.shape.one_of.emplace_back(n);
	}
	f.put = [at, names](const S &s, const Ctx &ctx) {
		const int v = static_cast<int>(std::invoke(at, s));
		return ctx.format == 1 ? json(v) : json(names[static_cast<size_t>(v)]);
	};
	f.get = [at, names](const json &j, S &s, const Ctx &) {
		using E = std::remove_reference_t<decltype(std::invoke(at, s))>;
		int v = -1;
		if (j.is_number_integer()) {
			v = j.get<int>();
		} else if (j.is_string()) {
			for (size_t k = 0; k < names.size(); ++k) {
				v = j.get<std::string>() == names[k] ? static_cast<int>(k) : v;
			}
		}
		if (v < 0 || v >= static_cast<int>(names.size())) {
			return false;
		}
		std::invoke(at, s) = static_cast<E>(v);
		return true;
	};
	return f;
}

// An enum by its name in every format, through its own two functions (a part's kind, a notice's level)
template <class S, class At, class E = std::remove_cvref_t<std::invoke_result_t<At, S &>>>
Field<S> word(const char *key, At at, const char *member, const char *(*name)(E), bool (*of)(std::string_view, E &)) {
	Field<S> f = detail::base<S>(key, at, member, schema::STRING);
	f.put = [at, name](const S &s, const Ctx &) { return json(name(std::invoke(at, s))); };
	f.get = [at, of](const json &j, S &s, const Ctx &) { return j.is_string() && of(j.get<std::string>(), std::invoke(at, s)); };
	return f;
}

// A list of records (a lab's items, a part's wires): each an object its record writes and reads
template <class S, class At, class T>
Field<S> list(const char *key, At at, const char *member, const class Record<T> &(*record)()) {
	Field<S> f = detail::base<S>(key, at, member, schema::ARRAY);
	f.shape.items = schema::OBJECT;
	f.of = [record] { return &record().schema(); };
	f.put = [at, record](const S &s, const Ctx &ctx) {
		json out = json::array();
		for (const T &x : std::invoke(at, s)) {
			json o = json::object();
			record().write(x, o, ctx);
			out.push_back(std::move(o));
		}
		return out;
	};
	f.get = [at, record](const json &j, S &s, const Ctx &ctx) {
		if (!j.is_array()) {
			return false;
		}
		auto &v = std::invoke(at, s);
		v.clear();
		for (const json &o : j) {
			T x;
			std::string why;
			if (!o.is_object() || !record().read(o, x, ctx, why)) {
				return false;
			}
			v.push_back(std::move(x));
		}
		return true;
	};
	return f;
}

// Members not saved: made again as a lab loads, or worked out at each step (`why`: what makes them). They are
// declared so that every member of a struct of the lab's state is (D6); a save neither writes nor reads them.
template <class S>
Field<S> derived(std::vector<std::string> members, const char *why) {
	Field<S> f;
	f.members = std::move(members);
	f.digest = Digest::Derived;
	f.shape.doc = why;
	return f;
}

// A field written and read by its own two functions (an encoding only it has)
template <class S>
Field<S> custom(const char *key, std::vector<std::string> members, uint16_t types, std::function<bool(const S &)> present,
	std::function<json(const S &, const Ctx &)> put, std::function<bool(const json &, S &, const Ctx &)> get) {
	Field<S> f;
	f.key = key;
	f.members = std::move(members);
	f.present = std::move(present);
	f.put = std::move(put);
	f.get = std::move(get);
	f.shape.name = key;
	f.shape.types = types;
	return f;
}

namespace detail {

// a group's parts are written whenever it is, and read as required; it is written where any differs (or `when`)
template <class S>
Field<S> group(const char *key, std::vector<Field<S>> parts, uint16_t type) {
	Field<S> f;
	f.key = key;
	f.shape.name = key;
	f.shape.types = type;
	for (Field<S> &p : parts) {
		p.present = nullptr;
		p.required = true;
		f.members.insert(f.members.end(), p.members.begin(), p.members.end());
	}
	f.present = [parts](const S &s) {
		for (const Field<S> &p : parts) {
			if (!p.put) {
				continue;
			}
			const auto &d = defaults<S>();
			if (p.put(s, Ctx{}) != p.put(d, Ctx{})) {
				return true;
			}
		}
		return false;
	};
	f.parts = std::move(parts);
	return f;
}

} // namespace detail

// Several fields as one object under a key
template <class S>
Field<S> object(const char *key, std::vector<Field<S>> parts) {
	Field<S> f = detail::group<S>(key, std::move(parts), schema::OBJECT);
	f.put = [ps = f.parts](const S &s, const Ctx &ctx) {
		json o = json::object();
		for (const Field<S> &p : ps) {
			if (!ctx.digest || p.digest == Digest::Digested) { // (Stage 824: a part the digest does not read, as `some`'s)
				o[p.key] = p.put(s, ctx);
			}
		}
		return o;
	};
	f.get = [ps = f.parts](const json &j, S &s, const Ctx &ctx) {
		if (!j.is_object()) {
			return false;
		}
		for (const Field<S> &p : ps) {
			if (!j.contains(p.key) || !p.get(j.at(p.key), s, ctx)) {
				return false;
			}
		}
		return true;
	};
	return f;
}

// Several fields as one object, each written where its own condition holds (and read where it is there)
template <class S>
Field<S> some(const char *key, std::vector<Field<S>> parts) {
	Field<S> f;
	f.key = key;
	f.shape.name = key;
	f.shape.types = schema::OBJECT;
	for (const Field<S> &p : parts) {
		f.members.insert(f.members.end(), p.members.begin(), p.members.end());
	}
	f.parts = parts;
	f.put = [ps = parts](const S &s, const Ctx &ctx) {
		json o = json::object();
		for (const Field<S> &p : ps) {
			if ((!ctx.digest || p.digest == Digest::Digested) && (!p.present || p.present(s))) {
				o[p.key] = p.put(s, ctx);
			}
		}
		return o;
	};
	f.get = [ps = parts](const json &j, S &s, const Ctx &ctx) {
		if (!j.is_object()) {
			return false;
		}
		for (const Field<S> &p : ps) {
			if (!j.contains(p.key)) {
				if (p.required) {
					return false;
				}
				continue;
			}
			if (!p.get(j.at(p.key), s, ctx)) {
				return false;
			}
		}
		return true;
	};
	return f;
}

// Several fields as one array, by their places
template <class S>
Field<S> tuple(const char *key, std::vector<Field<S>> parts) {
	Field<S> f = detail::group<S>(key, std::move(parts), schema::ARRAY);
	f.shape.length = static_cast<int>(f.parts.size());
	f.put = [ps = f.parts](const S &s, const Ctx &ctx) {
		json a = json::array();
		for (const Field<S> &p : ps) {
			a.push_back(p.put(s, ctx));
		}
		return a;
	};
	f.get = [ps = f.parts](const json &j, S &s, const Ctx &ctx) {
		if (!j.is_array() || j.size() != ps.size()) {
			return false;
		}
		for (size_t k = 0; k < ps.size(); ++k) {
			if (!ps[k].get(j.at(k), s, ctx)) {
				return false;
			}
		}
		return true;
	};
	return f;
}

// A struct's fields, in one list: what a save writes of it and reads back
template <class S>
class Record {
public:
	Record(const char *name, std::vector<Field<S>> fields)
		: name_(name)
		, fields_(std::move(fields)) {}

	const char *name() const {
		return name_;
	}
	const std::vector<Field<S>> &fields() const {
		return fields_;
	}

	// every field that is to be written, into `o` (an object; what is there of other keys stays)
	void write(const S &s, json &o, const Ctx &ctx) const {
		for (const Field<S> &f : fields_) {
			if (f.put && (!ctx.digest || f.digest == Digest::Digested) && (!f.present || f.present(s))) {
				o[f.key] = f.put(s, ctx);
			}
		}
	}

	// every field `o` holds, into `s` (a field it does not hold keeps what `s` had); false, with why: a field
	// required and absent, a value not of its encoding, or a field's check refused
	bool read(const json &o, S &s, const Ctx &ctx, std::string &why) const {
		for (const Field<S> &f : fields_) {
			if (!f.get) {
				continue; // (derived)
			}
			if (!o.contains(f.key)) {
				if (f.required && (!f.required_where || f.required_where(s))) {
					why = std::string("the save's ") + name_ + " has no \"" + f.key + "\"";
					return false;
				}
				if (f.otherwise) {
					f.otherwise(s);
				}
				continue;
			}
			if (!f.get(o.at(f.key), s, ctx)) {
				why = f.refusal;
				return false;
			}
		}
		for (const Field<S> &f : fields_) {
			if (f.check && !f.check(s, why)) {
				return false;
			}
		}
		return true;
	}

	// the record as a declared format (Stage 143's): each field a key, a group an object of its own, a list's
	// elements their record's object. Made once.
	const schema::Object &schema() const {
		std::call_once(made_, [this] { object_ = &object_of(fields_, name_); });
		return *object_;
	}

	// the members the record holds, by name (D6: every member is one of them, or named derived)
	std::vector<std::string> members() const {
		std::vector<std::string> out;
		for (const Field<S> &f : fields_) {
			out.insert(out.end(), f.members.begin(), f.members.end());
		}
		return out;
	}

private:
	const schema::Object &object_of(const std::vector<Field<S>> &fields, const std::string &name) const {
		schema::Object &o = owned_.emplace_back();
		o.name = name;
		for (const Field<S> &f : fields) {
			if (!f.put) {
				continue; // (derived)
			}
			schema::Key k = f.shape;
			k.required = f.required && !f.required_where;
			if (f.of) {
				k.of = f.of();
			} else if (!f.parts.empty() && (f.shape.types & schema::OBJECT) != 0) {
				k.of = &object_of(f.parts, name + "'s " + f.key);
			} else if (!f.parts.empty() && f.shape.types == schema::ARRAY) {
				uint16_t items = 0;
				for (const Field<S> &p : f.parts) {
					items = static_cast<uint16_t>(items | p.shape.types);
				}
				k.items = items;
			}
			o.keys.push_back(std::move(k));
		}
		return o;
	}

	const char *name_;
	std::vector<Field<S>> fields_;
	mutable std::once_flag made_;
	mutable const schema::Object *object_ = nullptr;
	mutable std::deque<schema::Object> owned_; // (a deque: what is made keeps its place)
};

} // namespace state

} // namespace lab
