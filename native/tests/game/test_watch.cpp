// Stage 404: a wait ends where what it waits for is met (GAME_SPEC §13.2): a run's watches, cut steps, their memory
#include "lab/journal.hpp"
#include "lab/lab.hpp"
#include "lab/tutorial.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <memory>
#include <string>
#include <vector>

using json = nlohmann::json;

namespace {

constexpr int64_t SECOND = 60 * 1'000'000; // the lab's ticks a second (lab/signals.hpp: STEP_TICKS a 60th)

// 60 g of water in a flask over a burner, lit
const char *const HEATED = R"({"format": "chem-bench/1", "grid": [4, 2], "room": {"celsius": 20}, "items": [
	{"id": "flask", "at": [1, 0], "kind": "vessel", "volume_ml": 250, "wall": "glass", "wall_g": 100, "loss": 0.9, "contents": {"water": {"g": 60}}},
	{"id": "flame", "at": [0, 0], "kind": "burner", "celsius": 1927, "conductance": 0.25}]})";

std::unique_ptr<lab::Lab> heated() {
	std::string why;
	std::unique_ptr<lab::Lab> l = lab::Lab::open(HEATED, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	REQUIRE_MESSAGE(l->command(R"({"do": "heat", "burner": "flame", "vessel": "flask"})", why), why);
	REQUIRE_MESSAGE(l->command(R"({"do": "valve", "burner": "flame", "to": 1})", why), why);
	return l;
}

double celsius(lab::Lab &l) {
	return json::parse(l.report()).at("items").at(0).at("celsius").get<double>();
}

lab::Watch above(const char *item, double c) {
	lab::Watch w;
	w.quantity = lab::Quantity{ item, "celsius", "g" };
	w.comparison.op = lab::Comparison::Above;
	w.comparison.a = c;
	return w;
}

// the screen's way: whole steps a second at a time, until the run stops short of its second (its watches met), or
// `most` seconds pass; the ticks it ran
int64_t by_seconds(lab::Lab &l, const std::vector<lab::Watch> &until, int most) {
	lab::Lab::RunOptions o;
	o.whole = true;
	o.longest = SECOND; // (no step longer than a second, as the screen's)
	o.until = until;
	std::string why;
	int64_t all = 0;
	for (int s = 0; s < most; ++s) {
		int64_t ran = 0;
		REQUIRE_MESSAGE(l.run(SECOND, why, o, &ran), why);
		all += ran;
		if (ran < SECOND) {
			break;
		}
	}
	return all;
}

} // namespace

TEST_CASE("watch: a watched run ends at the step its watch is met in, cut to land there, not a second past it (Stage 404)") {
	auto l = heated();
	const double before = celsius(*l);
	REQUIRE(before < 25.0);
	by_seconds(*l, { above("flask", 25.0) }, 600);
	const double at = celsius(*l);
	INFO("from ", before, " C to ", at, " C");
	CHECK(at > 25.0);
	// unwatched, the next second would have taken it on by its rate: the watch stopped within a sliver of it
	std::string why;
	lab::Lab::RunOptions o;
	o.whole = true;
	o.longest = SECOND;
	int64_t ran = 0;
	REQUIRE(l->run(SECOND, why, o, &ran));
	const double rate = (celsius(*l) - at) / (static_cast<double>(ran) / SECOND);
	INFO(rate, " K/s");
	REQUIRE(rate > 0.0);
	CHECK(at - 25.0 < rate / 240.0 + 1e-9); // within a guide's least (1/240 s) of the crossing
}

TEST_CASE("watch: where a watched run ends moves with its threshold smoothly, by its rate (Stage 404)") {
	// the crossing a billionth of a degree on: the run ends a billionth of a degree's time later, not a step or a second
	auto a = heated(), b = heated();
	const int64_t ta = by_seconds(*a, { above("flask", 25.0) }, 600), tb = by_seconds(*b, { above("flask", 25.0 + 1e-6) }, 600);
	INFO(ta, " ticks, ", tb, " ticks");
	CHECK(tb >= ta);
	CHECK(tb - ta < SECOND / 240); // under a guide's least: no whole step's difference
	CHECK(celsius(*b) - celsius(*a) < 1e-3);
}

TEST_CASE("watch: a watched run in pieces, from its save, or replayed from its journal, steps as the run straight through (Stage 404)") {
	const std::vector<lab::Watch> until{ above("flask", 60.0) };
	auto whole = heated();
	lab::Lab::RunOptions o;
	o.whole = true;
	o.longest = SECOND;
	o.until = until;
	std::string why;
	int64_t straight = 0;
	REQUIRE(whole->run(600 * SECOND, why, o, &straight));
	REQUIRE(straight < 600 * SECOND); // its watch stopped it

	// in seconds, journaled, and saved and loaded on the way: the run remembers its last step in its save
	auto pieces = heated();
	lab::Journal journal("test", *pieces);
	journal.opened(*pieces, "open");
	pieces->set_journal(&journal);
	int64_t done = by_seconds(*pieces, until, 7);
	REQUIRE(done >= 7 * SECOND); // (seven seconds' whole steps, short of the crossing)
	REQUIRE(celsius(*pieces) < 60.0);
	const std::string save = pieces->save();
	CHECK(save.find("\"watched\"") != std::string::npos);
	std::unique_ptr<lab::Lab> loaded = lab::Lab::load(save, why);
	REQUIRE_MESSAGE(loaded != nullptr, why);
	CHECK(loaded->digest() == pieces->digest());
	const int64_t rest = by_seconds(*pieces, until, 600);
	CHECK(by_seconds(*loaded, until, 600) == rest);
	CHECK(done + rest == straight);
	CHECK(pieces->digest() == whole->digest());
	CHECK(loaded->digest() == whole->digest());
	journal.mark(*pieces);
	pieces->set_journal(nullptr);

	std::unique_ptr<lab::Replay> replay = lab::Replay::open(journal.text(), why);
	REQUIRE_MESSAGE(replay != nullptr, why);
	CHECK_MESSAGE(replay->verify(), "record " << replay->differs_at() << ": " << replay->difference());
	REQUIRE(replay->lab() != nullptr);
	CHECK(replay->lab()->digest() == whole->digest());
	CHECK(journal.text().find("\"until\"") != std::string::npos);
}

TEST_CASE("watch: a tutorial's step watches what it waits on, where each such check is a quantity compared (Stage 404)") {
	auto l = heated();
	std::string why;
	const auto watches = [&](const std::string &checks, bool play) {
		const std::string steps = R"({"format": "chem-tutorial/1", "steps": [{"title": "t", "text": "t", "checks": )" + checks +
			(play ? R"(, "play": [{"click": "item:flask"}])" : "") + "}]}";
		std::unique_ptr<lab::Tutorial> t = lab::Tutorial::open(steps, l->view(), why);
		REQUIRE_MESSAGE(t != nullptr, why);
		return t->watches();
	};
	// a temperature, a species' mass, a quantity compared, and all of them
	std::vector<lab::Watch> w = watches(R"([{"text": "hot", "when": {"item": "flask", "above_c": 30}}])", false);
	REQUIRE(w.size() == 1);
	CHECK(w[0] == above("flask", 30.0));
	w = watches(R"([{"text": "dry", "wait": true, "when": {"all": [{"item": "flask", "species": "water", "below_g": 5}, {"item": "flask", "below_c": 120}]}}])", false);
	REQUIRE(w.size() == 2);
	CHECK(w[0].quantity.what == "water");
	CHECK(w[0].comparison.op == lab::Comparison::Below);
	CHECK(w[1].quantity.what == "celsius");
	w = watches(R"([{"text": "less", "wait": true, "when": {"item": "flask", "quantity": {"what": "condensed_ml"}, "compare": "below", "value": 10}}])", false);
	REQUIRE(w.size() == 1);
	CHECK(w[0].quantity.item == "flask");
	CHECK(w[0].comparison.a == 10.0);
	// a gesture's check beside the wait: held while the lab runs, the wait alone watched
	w = watches(R"([{"text": "here", "when": {"item": "flask", "place": "bench"}}, {"text": "hot", "wait": true, "when": {"item": "flask", "above_c": 30}}])", true);
	REQUIRE(w.size() == 1);
	CHECK(w[0] == above("flask", 30.0));
	// a wait of another kind: none (a second at a time, as before); and a step that waits on nothing watches nothing
	CHECK(watches(R"([{"text": "off", "wait": true, "when": {"not": {"item": "flask", "place": "bench"}}}, {"text": "hot", "wait": true, "when": {"item": "flask", "above_c": 30}}])", true).empty());
	CHECK(watches(R"([{"text": "here", "when": {"item": "flask", "place": "bench"}}])", true).empty());
	CHECK(watches(R"([{"text": "met", "wait": true, "when": {"item": "flask", "quantity": {"what": "celsius"}, "compare": "between", "values": [30, 40]}}])", false).empty());
}
