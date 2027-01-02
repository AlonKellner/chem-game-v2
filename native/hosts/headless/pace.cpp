// chem_tool pace EXPERIMENT [-v] [--to N] [--corpus FILE] [--no-samples] [--converge SCALES]: (Stage 132, docs/TDD_132_SPEED.md) how fast an experiment's lab can run, through its
// own tutorial. The tutorial is followed with its own gestures (lab::perform, as the tests' pupil does), the lab waited
// on a third of a second's frame at a time; at each step's start, and every minute of the lab's time while it is waited
// on, a sample: the lab copied (saved and loaded: it goes on exactly as it would) and ten of its seconds run at the 10x
// step's cap (1/6 s), timed. A sample's capacity is the lab's seconds a second of the CPU; 10x is possible where it is
// 27.8 or more (a host's 3 ms of steps in a 120 Hz display's 8.3: 0.36 s of the CPU a second). The last line is the
// experiment's worst sample, as JSON, for tools/pace_survey.py.
// (Stage 157, docs/TDD_157_PACE_100X.md) At each point a second sample at the 100x step's cap (1.67 s; R-CORE-1's
// target): the JSON's "x100", of the same form.
// (Stage 149, docs/TDD_149_CORPUS.md) A sample tells where its steps' cost went, by the step's parts (Lab::costs: each
// part's share of the sample's CPU, "cost"; over every sample, "cost_all"). And --corpus FILE keeps the settlings the
// play itself makes (never a sample's copy), a JSON line each with all that makes the cell again alone: by key (the
// cell's standing and the species it held), the key's first, its 10th, 100th and 1000th, and the one of the most
// rounds. --no-samples: the play alone (for a corpus), no pace. `pace session:NAME --corpus FILE`: the settlings of
// data/sessions/NAME.json, its commands one after another through the lab (no tutorial, no pace); `pace scene:NAME
// --corpus FILE`: of a scene made for the corpus, native/tests/data/corpus/NAME.json (a session's format: a sealed
// vessel's layers, the standing no experiment's and no session's play has).
// (Stage 173, docs/TDD_173_CONVERGED_AT_100X.md) --converge SCALES: at each point, what the lab's instruments read
// after ten seconds at the 100x step's cap against short steps, with the guide's limits times each scale (`converged`
// below; the JSON's "converge", for tools/converge_survey.py).
#include "chem/sim.hpp"
#include "chemdata/padded.hpp"
#include "lab/converge.hpp"
#include "lab/lab.hpp"
#include "lab/play.hpp"
#include "lab/schema.hpp"
#include "lab/tables.hpp"
#include "lab/tutorial.hpp"
#include "lab/ui.hpp"
#include "lab/work.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <bit>
#include <cinttypes>
#include <cmath>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include <time.h>

#ifndef CHEM_REPO_ROOT
#define CHEM_REPO_ROOT "."
#endif

namespace {

constexpr double SAMPLE_S = 10.0; // the lab's seconds a sample runs
constexpr double SPEED = 10.0; // the speed whose step's cap a sample runs at
constexpr double TARGET = 100.0; // (Stage 157) and the target's (R-CORE-1: 100x while no hand is at work), a second sample at each point
constexpr double BUDGET_SHARE = 3.0 / (1000.0 / 120.0); // a host's steps' share of the CPU (GAME_SPEC §13.1)
constexpr double EVERY_S = 60.0; // a sample a minute of the lab's time while a step is waited on
// the longest a step is waited on: as long as the tests' pupil waits on the longest (alum's crucible, drying to what
// its acid holds: 2 h 5 min on main, longer at steps nearer the converged ones: Stage 161; it was two hours)
constexpr double WAIT_MOST_S = 20000.0;

std::string read_file(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

// the CPU's time this thread has taken (not the wall's: the survey runs experiments side by side)
double thread_cpu_s() {
	return lab::thread_cpu_ns() * 1e-9;
}

struct Sample {
	std::string at; // the tutorial's step, and how far into its wait
	double capacity = 0.0; // the lab's seconds a second of the CPU
	int64_t steps = 0;
	int step = -1; // (Stage 299) the tutorial's step it was taken in
	double cpu_s = 0.0;
	double work = 0.0; // (Stage 676) the instructions the sample's steps retired, where the machine counts them (lab/work.hpp)
	std::map<std::string, int64_t> reasons; // what limited the steps shorter than the cap (the guide's measure), by count
	std::vector<std::pair<std::string, double>> cost; // (Stage 149) the CPU's seconds by the step's parts, in their order
};

// (Stage 149) each part's share of `cpu_s`, the parts under half a hundredth left out; what no part took (the run's
// own loop, the guide's choice of the next step) as "other"
nlohmann::json cost_shares(const std::vector<std::pair<std::string, double>> &cost, double cpu_s) {
	nlohmann::json out = nlohmann::json::object();
	double told = 0.0;
	for (const auto &[part, seconds] : cost) {
		told += seconds;
		if (cpu_s > 0.0 && seconds / cpu_s >= 0.005) {
			out[part] = seconds / cpu_s;
		}
	}
	if (cpu_s > 0.0 && (cpu_s - told) / cpu_s >= 0.005) {
		out["other"] = (cpu_s - told) / cpu_s;
	}
	return out;
}

// the largest `most` of them, as "equilibria 41%, closure 20%"
std::string top_costs(const nlohmann::json &shares, int most) {
	std::vector<std::pair<double, std::string>> all;
	for (const auto &[part, share] : shares.items()) {
		all.emplace_back(share.get<double>(), part);
	}
	std::sort(all.begin(), all.end(), [](const auto &a, const auto &b) { return a.first != b.first ? a.first > b.first : a.second < b.second; });
	std::string out;
	char text[64];
	for (int i = 0; i < static_cast<int>(all.size()) && i < most; ++i) {
		std::snprintf(text, sizeof text, "%s%s %.0f%%", i > 0 ? ", " : "", all[static_cast<size_t>(i)].second.c_str(), 100.0 * all[static_cast<size_t>(i)].first);
		out += text;
	}
	return out;
}

// (Stage 149) The corpus: the settlings a play makes, a JSON line each, with all that makes the cell again alone
// (native/tests/test_corpus.cpp makes each again and holds it to what was left). Species by their ids; amounts and the
// energy as decimal strings (they pass 2^53); the meta's fields that a cell's thermal state and its equilibria read
// (thermo.cpp: is_sealed, is_pressed, thermal_state, AffinityProbe; Stage 428: a layer's head, where it has one).
struct Corpus {
	std::ofstream out;
	std::string experiment, at;
	struct Key {
		int64_t seen = 0;
		int most_rounds = 0;
		std::string hardest; // the settling of the most rounds, where it was not kept as it came
	};
	std::map<std::string, Key> keys;
	int64_t seen = 0, kept = 0;

	static const char *standing(const chem::CellMeta &m) {
		const bool sealed = m.sealed && m.rigid && !m.reservoir;
		const bool pressed = m.pressed && m.layer && !m.reservoir && (m.over != 0.0 || m.cushion > 0.0);
		return sealed ? "sealed" : pressed ? "pressed" : "open";
	}

	std::string line(const chem::Settled &s) const {
		const chem::SpeciesTable &table = chem::builtin_species();
		const chem::CellMeta &m = *s.meta;
		nlohmann::json j;
		j["experiment"] = experiment;
		j["at"] = at;
		j["standing"] = standing(m);
		j["meta"] = { { "rigid", m.rigid }, { "sealed", m.sealed }, { "layer", m.layer }, { "pressed", m.pressed }, { "tube", m.tube >= 0 },
			{ "volume", m.volume }, { "room", m.room }, { "over", m.over }, { "cushion", m.cushion } };
		if (m.head != 0.0) {
			j["meta"]["head"] = m.head; // (Stage 428) a layer's head, Pa: its chemistry reads it
		}
		j["energy"] = std::to_string(s.before->energy);
		if (s.after->energy != s.before->energy) {
			j["energy_after"] = std::to_string(s.after->energy); // (none is expected: a settling moves no energy)
		}
		const auto held = [&](const chem::CellState &state, const char *amounts, const char *particles) {
			j[amounts] = nlohmann::json::object();
			j[particles] = nlohmann::json::object();
			for (size_t k = 0; k < state.amount.size(); ++k) {
				const std::string id(table.species(chem::SpeciesId{ static_cast<int32_t>(k) }).id);
				if (state.amount[k] != 0) {
					j[amounts][id] = std::to_string(state.amount[k]);
				}
				if (k < state.particles.size() && state.particles[k] != 0) {
					j[particles][id] = state.particles[k];
				}
			}
		};
		held(*s.before, "before", "particles_before");
		held(*s.after, "after", "particles_after");
		j["rounds"] = s.rounds;
		j["joint"] = s.joint;
		return j.dump();
	}

	void take(const chem::Settled &s) {
		const chem::SpeciesTable &table = chem::builtin_species();
		// the key: the standing, and the species there before, by id, sorted
		std::vector<std::string_view> there;
		for (size_t k = 0; k < s.before->amount.size(); ++k) {
			if (s.before->amount[k] > 0) {
				there.push_back(table.species(chem::SpeciesId{ static_cast<int32_t>(k) }).id);
			}
		}
		std::sort(there.begin(), there.end());
		std::string key = standing(*s.meta);
		for (const std::string_view id : there) {
			key += ' ';
			key += id;
		}
		Key &k = keys[key];
		++seen;
		++k.seen;
		const bool keep = k.seen == 1 || k.seen == 10 || k.seen == 100 || k.seen == 1000;
		if (keep) {
			out << line(s) << '\n';
			++kept;
		}
		if (s.rounds > k.most_rounds) {
			k.most_rounds = s.rounds;
			k.hardest = keep ? std::string() : line(s);
		}
	}

	// as the play ends: each key's settling of the most rounds, where it is not already a line (in the keys' order)
	void close() {
		for (auto &[key, k] : keys) {
			if (!k.hardest.empty()) {
				out << k.hardest << '\n';
				++kept;
			}
		}
		out.flush();
	}
};

// ten of the lab's seconds from where it stands, on a copy, at a speed's step's cap (10x, and (Stage 157) 100x)
Sample sample(const lab::Lab &from, const std::string &at, std::string &why, double speed = SPEED) {
	Sample s;
	s.at = at;
	std::unique_ptr<lab::Lab> copy = from.copy(); // (Stage 148: a copy on the lab's own tables; Stage 188: no save's text)
	if (copy == nullptr) {
		s.at += " (its save did not load: " + why + ")";
		return s;
	}
	if (const char *joules = std::getenv("CHEM_GUIDE_HIDDEN_J")) { // (for calibration, as chem_tool converge takes it)
		copy->set_guide_limits(chem::GUIDE_KELVIN, chem::GUIDE_HIDDEN_KELVIN, chem::GUIDE_SHARE, chem::GUIDE_HIDDEN_SHARE, std::atof(joules));
	}
	copy->set_cost_clock(thread_cpu_s); // (Stage 149: where its steps' cost goes)
	const int64_t want = static_cast<int64_t>(SAMPLE_S * lab::TICKS_PER_SECOND), cap = static_cast<int64_t>(speed * static_cast<double>(lab::STEP_TICKS));
	lab::Lab::RunOptions o;
	o.longest = cap;
	o.whole = true;
	o.most_steps = 1;
	int64_t done = 0, frame = 0;
	const double work0 = lab::work_done();
	while (done < want) {
		int64_t ran = 0;
		// (Stage 154) checked as the screen checks: the first step of each frame against every invariant, the rest not
		// (ui.cpp's frame; a frame spans the speed's cap). The steps are the same either way: a check changes nothing.
		const bool first = done >= frame;
		while (frame <= done) {
			frame += cap;
		}
		copy->set_checking(first);
		const double t0 = thread_cpu_s();
		if (!copy->run(want - done, why, o, &ran)) {
			s.at += " (its run stopped: " + why + ")";
			return s;
		}
		s.cpu_s += thread_cpu_s() - t0;
		done += ran;
		++s.steps;
		if (ran < cap) {
			const std::string reason = copy->guide_reason();
			++s.reasons[reason.empty() ? "an event or the span" : reason];
		} else {
			++s.reasons["the cap"];
		}
	}
	s.work = lab::work_done() - work0;
	s.capacity = SAMPLE_S / std::max(s.cpu_s, 1e-9);
	s.cost = copy->costs();
	return s;
}

std::string top_reasons(const Sample &s, int most);

// (Stage 173, `--converge`) The same ten seconds from the same point, played near where short steps put them (the
// guide's limits a tenth, no step over 1/120 s), again at half of both (the model's own spread at short steps: M4's
// words), and at the target's cap with the limits times each of `scales`: each scale's steps, what held them, and how
// far the instruments' readings then stand from the short steps' (lab::converge_apart: in their resolutions, and
// which reading stands farthest). What M4 holds of the converge sessions, at every point of an experiment: where the
// guide's limits are what keeps a reading, and where they hold steps nothing reads.
nlohmann::json converged(const lab::Lab &from, const std::string &at, const std::vector<std::string> &scales) {
	// a scale: a factor for every limit ("3"), or for one kind alone ("k3" the temperature's, "h3" the hidden heat's
	// three, "s3" an amount's share and the share of one no rate read); "1@0.5": no step over half a second, in place
	// of the target's cap
	std::map<std::string, int64_t> reasons; // what held the last play's steps under the cap, as a sample tells it
	const auto play = [&](const std::string &token, int64_t cap, lab::ConvergeReadings &read, int64_t &steps) {
		reasons.clear();
		// (Stage 178: "p0": no hidden share taken by the heat solve, as until then; "p2": a held cell's step twice as far)
		// (Stage 213) kinds in a row multiply: "h10s0.5" the hidden heat's ten, the shares' half
		double k = 1.0, hid = 1.0, sh = 1.0, rate = 1.0, pinned = -1.0, gas = -1.0;
		for (size_t i = 0; i < token.size();) {
			const char kind = token[i] == 'k' || token[i] == 'h' || token[i] == 's' || token[i] == 'r' || token[i] == 'p' || token[i] == 'g' ? token[i] : 'a';
			char *end = nullptr;
			const double scale = std::strtod(token.c_str() + i + (kind == 'a' ? 0 : 1), &end);
			i = end != nullptr && end > token.c_str() + i ? static_cast<size_t>(end - token.c_str()) : token.size();
			k *= kind == 'a' || kind == 'k' ? scale : 1.0;
			hid *= kind == 'a' || kind == 'h' ? scale : 1.0;
			sh *= kind == 'a' || kind == 's' ? scale : 1.0;
			rate *= kind == 'a' || kind == 'r' ? scale : 1.0; // (Stage 175: "r3" a rate's driver's; "r0" none measured, as until then)
			pinned = kind == 'p' ? chem::GUIDE_PINNED * scale : pinned;
			gas = kind == 'g' ? chem::GUIDE_SHARE * scale : gas; // (Stage 195: "g3" a gas's share alone, in fiftieths: g1 as until 195)
		} // (at "@", its cap: no number read there ends the row)
		std::string why;
		std::unique_ptr<lab::Lab> copy = from.copy(); // (Stage 188)
		copy->set_checking(false);
		copy->set_guide_limits(chem::GUIDE_KELVIN * k, chem::GUIDE_HIDDEN_KELVIN * hid, chem::GUIDE_SHARE * sh, chem::GUIDE_HIDDEN_SHARE * hid, chem::GUIDE_HIDDEN_JOULES * hid, chem::GUIDE_APART * sh, -1,
				chem::GUIDE_RATE * rate, chem::GUIDE_MEASURED * sh, pinned, gas);
		const int64_t want = static_cast<int64_t>(SAMPLE_S * lab::TICKS_PER_SECOND);
		lab::Lab::RunOptions o;
		o.longest = cap;
		o.whole = false; // (to the ten seconds exactly: a whole last step would end each play at its own moment)
		o.most_steps = 1;
		int64_t done = 0;
		steps = 0;
		while (done < want) {
			int64_t ran = 0;
			if (!copy->run(want - done, why, o, &ran)) {
				return false;
			}
			done += ran;
			++steps;
			if (const char *series = std::getenv("CHEM_PACE_SERIES")) { // (debug) a reading after each step
				const lab::LabView seen = copy->view();
				const lab::ConvergeReadings now = lab::converge_readings(seen);
				const auto it = now.find(series);
				double item_c = 0.0; // (debug, Stage 213) CHEM_PACE_SERIES_ITEM: an item's own celsius beside it
				if (const char *item = std::getenv("CHEM_PACE_SERIES_ITEM")) {
					for (const lab::ItemView &v : seen.items) {
						item_c = v.id == item ? v.celsius : item_c;
					}
				}
				std::fprintf(stderr, "series %s %s %.5f %.3f %.6f %.3f %s\n", at.c_str(), token.c_str(), lab::seconds_of_ticks(done), lab::seconds_of_ticks(ran), it != now.end() ? it->second.value : 0.0,
						item_c, copy->guide_reason().c_str());
			}
			if (ran < cap) {
				const std::string reason = copy->guide_reason();
				++reasons[reason.empty() ? "an event or the span" : reason];
			} else {
				++reasons["the cap"];
			}
		}
		const lab::LabView seen = copy->view();
		read = lab::converge_readings(seen);
		// (Stage 175) no meter reads a film: a pH or a conductivity of a vessel with under a millilitre of liquid is not
		// compared (a cake drying on a filter: its last film's conductivity goes through thousands of uS/cm as it leaves)
		for (const lab::ItemView &v : seen.items) {
			if (v.liquid_ml < 1.0) {
				read.erase(v.id + " pH");
				read.erase(v.id + " uS/cm");
			}
		}
		return true;
	};
	nlohmann::json out = { { "at", at } };
	lab::ConvergeReadings short_steps, shorter;
	int64_t steps = 0;
	if (!play("0.1", lab::STEP_TICKS / 2, short_steps, steps)) {
		return out;
	}
	out["short"] = steps;
	// the model's own spread at short steps (M4's words): the same at half those limits and half that cap
	if (play("0.05", lab::STEP_TICKS / 4, shorter, steps)) {
		std::string where;
		const double spread = lab::converge_apart(shorter, short_steps, &where);
		out["spread"] = { { "steps", steps }, { "worst", spread }, { "where", where } };
	}
	for (const std::string &scale : scales) {
		lab::ConvergeReadings read;
		const size_t cut = scale.find('@');
		const int64_t cap = cut == std::string::npos ? static_cast<int64_t>(TARGET * static_cast<double>(lab::STEP_TICKS))
													 : std::max<int64_t>(1, static_cast<int64_t>(std::atof(scale.c_str() + cut + 1) * static_cast<double>(lab::TICKS_PER_SECOND)));
		if (!play(scale.substr(0, cut), cap, read, steps)) {
			continue;
		}
		std::string where;
		const double worst = lab::converge_apart(short_steps, read, &where);
		Sample told;
		told.reasons = reasons;
		out["scales"][scale] = { { "steps", steps }, { "worst", worst }, { "where", where }, { "reasons", top_reasons(told, 3) } };
	}
	return out;
}

std::string top_reasons(const Sample &s, int most) {
	std::vector<std::pair<int64_t, std::string>> all;
	for (const auto &[reason, n] : s.reasons) {
		all.emplace_back(n, reason);
	}
	std::sort(all.rbegin(), all.rend());
	std::string out;
	for (int i = 0; i < static_cast<int>(all.size()) && i < most; ++i) {
		out += (i > 0 ? "; " : "") + all[static_cast<size_t>(i)].second + " " + std::to_string(all[static_cast<size_t>(i)].first);
	}
	return out;
}

// (Stage 149) a session's own settlings into a corpus: its commands through a lab of its bench, unchecked (the same
// states, D1)
int session_corpus(const std::string &id, const std::string &dir, const std::string &name, const std::string &corpus_file) {
	const std::string text = read_file(dir + name + ".json");
	const nlohmann::json session = nlohmann::json::parse(text, nullptr, false, true);
	std::string why;
	if (!session.is_object() || !session.contains("script") || !session.contains("bench") || corpus_file.empty() || !lab::schema::check(text, "chem-session/1", why)) {
		std::fprintf(stderr, "pace: no session %s%s.json with a bench and a script (%s), or no --corpus FILE\n", dir.c_str(), name.c_str(), why.c_str());
		return 2;
	}
	std::unique_ptr<lab::Lab> lab = lab::Lab::open(read_file(dir + session.at("bench").get<std::string>()), why);
	if (lab == nullptr) {
		std::fprintf(stderr, "pace: %s: %s\n", id.c_str(), why.c_str());
		return 1;
	}
	lab->set_checking(false);
	Corpus corpus;
	corpus.experiment = id;
	corpus.out.open(corpus_file, std::ios::binary | std::ios::trunc);
	if (!corpus.out) {
		std::fprintf(stderr, "pace: cannot write %s\n", corpus_file.c_str());
		return 2;
	}
	lab->set_settle_observer([&corpus](const chem::Settled &s) { corpus.take(s); });
	std::string ended = "complete";
	int index = 0;
	for (nlohmann::json command : session.at("script")) {
		command.erase("note");
		corpus.at = "command " + std::to_string(index) + " (" + command.value("do", "") + ")";
		if (!lab->command(command.dump(), why)) {
			ended = corpus.at + ": " + why;
			break;
		}
		++index;
	}
	corpus.close();
	std::fprintf(stderr, "pace: %s: %" PRId64 " settlings in %zu keys, %" PRId64 " lines kept in %s\n", id.c_str(), corpus.seen, corpus.keys.size(), corpus.kept, corpus_file.c_str());
	std::printf("{\"id\": \"%s\", \"samples\": 0, \"ended\": %s}\n", id.c_str(), nlohmann::json(ended).dump().c_str());
	return ended == "complete" ? 0 : 1;
}

// a run's samples summed: its worst, its steps (the run's own, the same on any machine: what the gate holds), its cost
nlohmann::json summary(const std::vector<Sample> &of) {
	const auto worst = std::min_element(of.begin(), of.end(), [](const Sample &a, const Sample &b) { return a.capacity < b.capacity; });
	double cpu = 0.0;
	int64_t most_steps = 0, all_steps = 0;
	std::vector<std::pair<std::string, double>> cost_all; // (Stage 149) every sample's cost, part by part
	for (const Sample &s : of) {
		cpu += s.cpu_s;
		most_steps = std::max<int64_t>(most_steps, s.steps);
		all_steps += s.steps;
		cost_all.resize(std::max(cost_all.size(), s.cost.size()));
		for (size_t k = 0; k < s.cost.size(); ++k) {
			cost_all[k].first = s.cost[k].first;
			cost_all[k].second += s.cost[k].second;
		}
	}
	nlohmann::json out;
	out["samples"] = of.size();
	out["worst"] = worst->capacity;
	out["worst_speed"] = worst->capacity * BUDGET_SHARE;
	out["at"] = worst->at;
	out["steps"] = worst->steps;
	out["most_steps"] = most_steps;
	out["all_steps"] = all_steps;
	out["reasons"] = top_reasons(*worst, 3);
	out["mean"] = SAMPLE_S * static_cast<double>(of.size()) / std::max(cpu, 1e-9);
	out["cost"] = cost_shares(worst->cost, worst->cpu_s); // (Stage 149) the worst sample's CPU by the step's parts
	out["cost_all"] = cost_shares(cost_all, cpu); // (and every sample's)
	if (lab::work_is_instructions()) { // (Stage 676) the instructions: every sample's, and the most one took
		const auto most = std::max_element(of.begin(), of.end(), [](const Sample &a, const Sample &b) { return a.work < b.work; });
		double work = 0.0;
		for (const Sample &s : of) {
			work += s.work;
		}
		out["work_all"] = std::llround(work);
		out["work_most"] = std::llround(most->work);
		out["work_at"] = most->at;
	}
	return out;
}

// (Stage 525) what a lab's vessels hold and stand at, to the last bit, as one number: each item's substances by their
// ids and amounts, its temperature; the bench's energy. The same on a table padded by copies, none of which is held, as
// on the table itself
std::string held_hash(const lab::Lab &lab) {
	uint64_t h = 1469598103934665603ull;
	const auto take = [&](uint64_t v) { h = (h ^ v) * 1099511628211ull; };
	const lab::LabView view = lab.view();
	for (const lab::ItemView &item : view.items) {
		take(std::bit_cast<uint64_t>(item.celsius));
		for (const lab::SubstanceView &s : item.contents) {
			for (const char c : s.species) {
				take(static_cast<unsigned char>(c));
			}
			take(std::bit_cast<uint64_t>(s.mol));
			take(std::bit_cast<uint64_t>(s.g));
		}
	}
	take(std::bit_cast<uint64_t>(view.energy_j));
	char text[24];
	std::snprintf(text, sizeof text, "%016" PRIx64, h);
	return text;
}

// (Stage 399) pace's samples where a step's gestures are made and each minute of its wait after, as pace() takes them
struct PaceTaken {
	std::vector<Sample> samples, target;
	int64_t start = 0, next = 0;
};

void pace_take(PaceTaken &t, const lab::Lab &lab, int step, const std::string &title, bool start_of_wait) {
	const std::string at = "step " + std::to_string(step + 1) + " (" + title + ")";
	std::string why;
	const auto take = [&](const std::string &where) {
		Sample s = sample(lab, where, why);
		Sample u = sample(lab, where, why, TARGET);
		s.step = u.step = step;
		t.samples.push_back(std::move(s));
		t.target.push_back(std::move(u));
	};
	if (start_of_wait) {
		take(at);
	}
	t.start = lab.ticks();
	t.next = t.start + static_cast<int64_t>(EVERY_S * lab::TICKS_PER_SECOND);
	(void)why;
}

} // namespace

// (Stage 399, docs/TDD_399_PLAYED_ONCE.md) pace's samples taken in chem_tool verify's strict run, the same play digest
// for digest as pace's own (CHEM_PACE_DIGESTS against the golden record): a sample right after each step's gestures
// (none where a part begins in its wait), and each minute of the lab's time while it is waited on; then its JSON, as
// pace's last line, for tools/check_pace.py --from
struct PaceSamples {
	PaceTaken taken;
};

std::shared_ptr<PaceSamples> pace_samples() {
	return std::make_shared<PaceSamples>();
}

void pace_on_wait(PaceSamples &p, const lab::Lab &lab, int step, const std::string &title, int what) {
	if (what != 2) { // Start (0) or Resumed (1): the wait begins
		pace_take(p.taken, lab, step, title, what == 0);
		return;
	}
	if (lab.ticks() >= p.taken.next) { // a minute into the wait
		const std::string at = "step " + std::to_string(step + 1) + " (" + title + ") +" + std::to_string(static_cast<int>(lab::seconds_of_ticks(lab.ticks() - p.taken.start))) + " s";
		std::string why;
		Sample s = sample(lab, at, why);
		Sample u = sample(lab, at, why, TARGET);
		s.step = u.step = step;
		p.taken.samples.push_back(std::move(s));
		p.taken.target.push_back(std::move(u));
		p.taken.next = lab.ticks() + static_cast<int64_t>(EVERY_S * lab::TICKS_PER_SECOND);
	}
}

std::string pace_json(const PaceSamples &p, const std::string &id, const std::string &ended) {
	if (p.taken.samples.empty()) {
		return nlohmann::json{ { "id", id }, { "samples", 0 }, { "ended", ended } }.dump();
	}
	nlohmann::json out = summary(p.taken.samples);
	out["id"] = id;
	out["x100"] = summary(p.taken.target);
	out["ended"] = ended;
	return out.dump();
}

int pace(int argc, char **argv) {
	if (argc < 1) {
		std::fprintf(stderr, "usage: chem_tool pace EXPERIMENT [-v] [--to N] [--corpus FILE] [--no-samples] [--converge SCALES]\n       chem_tool pace session:NAME | scene:NAME --corpus FILE\n");
		return 2;
	}
	const std::string id = argv[0];
	bool verbose = false, sampled = true;
	int last = 1 << 30; // (--to N: no further than the tutorial's step N, to measure a scene up to where it is slow)
	int part = -1; // (Stage 299) --part K: the play from the golden record's point K - 1 to its point K's step
	bool split = false; // (Stage 975) --split: the whole play, its samples split at the points' cut: a line a part
	std::string corpus_file; // (Stage 149: --corpus FILE)
	std::string points_file; // (Stage 1300: --points FILE)
	int table_times = 0; // (Stage 525: --table N: the lab on a table N times the build's size, chemdata/padded.hpp)
	std::vector<std::string> converge_scales; // (Stage 173: --converge SCALES)
	nlohmann::json converge_rows = nlohmann::json::array();
	for (int i = 1; i < argc; ++i) {
		verbose = verbose || std::strcmp(argv[i], "-v") == 0;
		sampled = sampled && std::strcmp(argv[i], "--no-samples") != 0;
		if (std::strcmp(argv[i], "--to") == 0 && i + 1 < argc) {
			last = std::atoi(argv[++i]);
		}
		if (std::strcmp(argv[i], "--table") == 0 && i + 1 < argc) {
			table_times = std::atoi(argv[++i]);
		}
		if (std::strcmp(argv[i], "--part") == 0 && i + 1 < argc) {
			part = std::atoi(argv[++i]);
		}
		if (std::strcmp(argv[i], "--points") == 0 && i + 1 < argc) { // (Stage 1300) the parts' points from this file, not the record's
			points_file = argv[++i];
		}
		split = split || std::strcmp(argv[i], "--split") == 0;
		if (std::strcmp(argv[i], "--corpus") == 0 && i + 1 < argc) {
			corpus_file = argv[++i];
		}
		if (std::strcmp(argv[i], "--converge") == 0 && i + 1 < argc) { // (Stage 173: --converge 1,3,10)
			std::string token;
			for (const char *at = argv[++i];; ++at) {
				if (*at == ',' || *at == 0) {
					if (!token.empty()) {
						converge_scales.push_back(token);
					}
					token.clear();
					if (*at == 0) {
						break;
					}
				} else {
					token += *at;
				}
			}
		}
	}
	if (id.rfind("session:", 0) == 0) { // (Stage 149)
		return session_corpus(id, "data/sessions/", id.substr(8), corpus_file);
	}
	if (id.rfind("scene:", 0) == 0) {
		return session_corpus(id, "native/tests/data/corpus/", id.substr(6), corpus_file);
	}
	const nlohmann::json experiments = nlohmann::json::parse(read_file("data/experiments.json"));
	std::string bench, tutorial;
	for (const nlohmann::json &e : experiments.at("experiments")) {
		if (e.value("id", "") == id) {
			bench = e.value("bench", "");
			tutorial = e.value("tutorial", "");
		}
	}
	if (bench.empty() || tutorial.empty()) {
		std::fprintf(stderr, "pace: no experiment \"%s\" with a bench and a tutorial\n", id.c_str());
		return 2;
	}
	std::string why;
	std::shared_ptr<const chemdata::Padded> table; // (Stage 525)
	lab::Tables tables = lab::builtin_tables();
	if (table_times > 0) {
		table = chemdata::padded(*tables.species, tables.reactions, table_times, why);
		if (!table) {
			std::fprintf(stderr, "pace: the table %d times over: %s\n", table_times, why.c_str());
			return 1;
		}
		tables = lab::Tables{ &table->table(), table->reactions };
	}
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read_file("data/" + bench), why, tables);
	if (ui == nullptr || !ui->tutor(read_file("data/" + tutorial), why)) {
		std::fprintf(stderr, "pace: %s: %s\n", id.c_str(), why.c_str());
		return 1;
	}
	ui->set_strict(std::getenv("CHEM_PACE_FREE") == nullptr); // (CHEM_PACE_FREE: a free play, as the tests' follow_through plays it)
	// (Stage 299) the golden record's parts (bench/verify/parts.json, ID.points.jsonl: the strict play's points, which
	// this play is too, digest for digest): each part's steps reported (the record's "parts"), and --part K played alone
	std::vector<int> bounds; // the step each part ends after, but the last's
	std::string points_digest; // (the points' digests, each's first 12 hex digits)
	bool mid_first = false; // (a part from a point in a step's wait: that step's gestures made, its first sample taken)
	int end_step = -1; // (a part that ends in a step's wait: where, by the lab's ticks)
	int64_t end_ticks = -1;
	bool missed_end = false; // (Stage 1300) the part never stood on its end: it stops at the first moment past it, and says so
	std::vector<std::pair<int, int64_t>> mids; // (Stage 975) each point's mid step and ticks ({-1, -1}: at a step's end)
	{
		const std::string parts_text = read_file("bench/verify/parts.json");
		int n = 1;
		if (!parts_text.empty()) {
			const nlohmann::json parts = nlohmann::json::parse(parts_text);
			n = parts.value(id, 1);
		}
		std::vector<nlohmann::json> points;
		std::string points_text = n > 1 ? read_file("bench/verify/" + id + ".points.jsonl") : std::string();
		if (n > 1 && !points_file.empty()) {
			std::ifstream given(points_file, std::ios::binary);
			points_text.assign(std::istreambuf_iterator<char>(given), std::istreambuf_iterator<char>());
		}
		std::istringstream points_in(points_text);
		for (std::string line; n > 1 && std::getline(points_in, line);) {
			if (!line.empty()) {
				points.push_back(nlohmann::json::parse(line));
			}
		}
		if (n > 1 && static_cast<int>(points.size()) == n - 1) {
			for (const nlohmann::json &p : points) {
				bounds.push_back(p.value("step", -1));
				points_digest += p.at("point").value("digest", "").substr(0, 12); // (Stage 299: which points)
				mids.emplace_back(p.value("mid", false) ? p.value("step", -1) : -1, p.value("mid", false) ? p.value("ticks", static_cast<int64_t>(-1)) : -1);
			}
		}
		if (split && (part >= 0 || bounds.empty())) {
			std::fprintf(stderr, "pace: %s --split: no parts to split at, or with --part (bench/verify/parts.json, %s.points.jsonl)\n", id.c_str(), id.c_str());
			return 2;
		}
		if (part >= 0) {
			if (bounds.empty() || part > static_cast<int>(bounds.size())) {
				std::fprintf(stderr, "pace: %s has no part %d (bench/verify/parts.json, %s.points.jsonl: make verify-record)\n", id.c_str(), part, id.c_str());
				return 2;
			}
			if (part > 0) {
				const nlohmann::json &at = points[static_cast<size_t>(part - 1)].at("point");
				if (!ui->resume(at.at("resume").get<std::string>(), why) || !ui->set_frame_debt(at.at("frame").get<std::string>(), why)) {
					std::fprintf(stderr, "pace: %s part %d: %s\n", id.c_str(), part, why.c_str());
					return 1;
				}
				mid_first = at.value("mid", false);
			}
			if (part < static_cast<int>(bounds.size())) {
				const nlohmann::json &end = points[static_cast<size_t>(part)];
				if (end.value("mid", false)) {
					end_step = end.value("step", -1);
					end_ticks = end.value("ticks", static_cast<int64_t>(-1));
				} else {
					last = std::min(last, bounds[static_cast<size_t>(part)] + 1);
				}
			}
		}
	}
	// (Stage 149) the play's own settlings into the corpus: watched again after every gesture and frame, since the
	// screen may put another lab in its lab's place (a take refused is the lab as it was before, loaded)
	Corpus corpus;
	if (!corpus_file.empty()) {
		corpus.experiment = id;
		corpus.out.open(corpus_file, std::ios::binary | std::ios::trunc);
		if (!corpus.out) {
			std::fprintf(stderr, "pace: cannot write %s\n", corpus_file.c_str());
			return 2;
		}
	}
	const auto watch = [&] {
		if (!corpus_file.empty()) {
			ui->lab().set_settle_observer([&corpus](const chem::Settled &s) { corpus.take(s); });
		}
	};
	watch();
	std::vector<Sample> samples, target; // (Stage 157) at the 10x cap, and at the target's
	// (Stage 975; the user's re-cut rule, inbox q663) --split: a build that cannot resume a cut's points (a stage that adds
	// a saved field) plays the whole experiment, each sample given to the part it falls in: a part ends after its
	// point's step, or (a point in a step's wait) at its ticks, where the next part's samples count from, as --part's do
	size_t cut = 0;
	std::vector<size_t> part_of; // each sample's part
	const auto take = [&](const std::string &at) {
		if (const char *reading = std::getenv("CHEM_PACE_AT")) { // (debug) a reading at each point of the play
			const lab::ConvergeReadings now = lab::converge_readings(ui->lab().view());
			const auto it = now.find(reading);
			std::fprintf(stderr, "at %s | %.1f s | step %lld | %.6g\n", at.c_str(), lab::seconds_of_ticks(ui->lab().ticks()), static_cast<long long>(ui->lab().step()), it != now.end() ? it->second.value : 0.0);
		}
		if (!converge_scales.empty()) {
			converge_rows.push_back(converged(ui->lab(), at, converge_scales));
		}
		if (!sampled) {
			return;
		}
		Sample s = sample(ui->lab(), at, why);
		Sample t = sample(ui->lab(), at, why, TARGET);
		s.step = t.step = ui->tutorial()->view().step;
		if (verbose) {
			std::printf("  %-60s %8.1f lab s / CPU s (%5.1fx), %5lld steps, %s; cost: %s\n", s.at.c_str(), s.capacity, s.capacity * BUDGET_SHARE, static_cast<long long>(s.steps), top_reasons(s, 3).c_str(),
					top_costs(cost_shares(s.cost, s.cpu_s), 4).c_str());
			std::printf("  %-60s %8.1f lab s / CPU s (%5.1fx), %5lld steps at 100x's cap, %s; cost: %s\n", "", t.capacity, t.capacity * BUDGET_SHARE, static_cast<long long>(t.steps), top_reasons(t, 3).c_str(),
					top_costs(cost_shares(t.cost, t.cpu_s), 4).c_str());
			std::fflush(stdout);
		}
		samples.push_back(std::move(s));
		target.push_back(std::move(t));
		part_of.push_back(cut);
	};
	const int steps = ui->tutorial()->view().steps;
#ifdef SIGSTOP
	if (std::getenv("CHEM_PACE_STOP") != nullptr) { // (Stage 525: stopped where the play begins, for a sampler to attach to: kill -CONT)
		std::raise(SIGSTOP);
	}
#endif
	const double work_began = lab::work_done(); // (Stage 525: the play's own, its opening apart)
	// (Stage 1910) the lab's clock and steps where each part begins, and where the play ends: how long a part was played
	std::vector<std::pair<int64_t, int64_t>> marks;
	const auto mark = [&] { marks.emplace_back(ui->lab().ticks(), static_cast<int64_t>(ui->lab().step())); };
	const auto played = [&](nlohmann::json &row, size_t k) {
		if (k + 1 < marks.size()) {
			row["lab_s"] = lab::seconds_of_ticks(marks[k + 1].first - marks[k].first);
			row["lab_steps"] = marks[k + 1].second - marks[k].second;
		}
	};
	mark();
	std::string ended = "complete";
	bool stopped = false; // (Stage 299) a part ended in a step's wait
	int passed = -1; // (Stage 299) CHEM_PACE_DIGESTS: each step's digest as it passes, on stderr (against verify's record)
	while (ui->tutorial()->view().state == lab::TutorialView::Running && ui->tutorial()->view().step < steps) {
		const int step = ui->tutorial()->view().step;
		while (split && cut < bounds.size() && (mids[cut].first < 0 ? step > bounds[cut] : step > mids[cut].first)) {
			++cut; // (Stage 975) past a point's step
			mark();
		}
		if (std::getenv("CHEM_PACE_DIGESTS") != nullptr && step != passed && step > 0) {
			std::fprintf(stderr, "{\"i\": %d, \"step\": %lld, \"digest\": \"%s\"}\n", step - 1, static_cast<long long>(ui->lab().step()), ui->lab().digest().c_str());
			passed = step;
		}
		if (end_step >= 0 && step > end_step) {
			stopped = missed_end = true; // (Stage 1300) the step its end lies in is over, its end not reached
			break;
		}
		if (step >= last) {
			ended = "complete"; // (as far as asked)
			break;
		}
		const std::string title = ui->tutorial()->view().title;
		const std::string at = "step " + std::to_string(step + 1) + " (" + title + ")";
		corpus.at = at;
		const bool made_already = mid_first; // (Stage 299) from a point in this step's wait
		mid_first = false;
		for (const lab::TutorialGesture &g : made_already ? std::vector<lab::TutorialGesture>() : std::vector<lab::TutorialGesture>(ui->tutorial()->gestures())) {
			std::string missed;
			const bool made = lab::perform(*ui, g, missed);
			watch();
			if (!made) {
				ended = "step " + std::to_string(step + 1) + ": not on the screen: " + missed;
				break;
			}
		}
		if (ended != "complete") {
			break;
		}
		if (!made_already) {
			take(at);
		}
		const int64_t start = ui->lab().ticks(), most = start + static_cast<int64_t>(WAIT_MOST_S * lab::TICKS_PER_SECOND);
		int64_t next = start + static_cast<int64_t>(EVERY_S * lab::TICKS_PER_SECOND);
		bool part_ended = false;
		while (ui->tutorial()->view().step == step && ui->tutorial()->view().state == lab::TutorialView::Running) {
			if (step == end_step && ui->lab().ticks() >= end_ticks) { // (Stage 783) at or past it: a build whose steps differ (753's gas layers) ends there too, as --split counts
				part_ended = true; // (Stage 299) a part's end, in this step's wait (the run first stands there)
				missed_end = ui->lab().ticks() != end_ticks; // (Stage 1300) or past it: the points are another build's
				break;
			}
			if (split && cut < bounds.size() && mids[cut].first == step && ui->lab().ticks() >= mids[cut].second) {
				++cut; // (Stage 975) a point in this wait: the next part's samples from here, as --part K + 1 counts them
				mark();
				next = ui->lab().ticks() + static_cast<int64_t>(EVERY_S * lab::TICKS_PER_SECOND);
			}
			if (ui->paused()) {
				std::string missed;
				lab::tap(*ui, "pause", missed); // (a timer paused the clock: played on, as the card says)
				watch();
			}
			if (ui->lab().ticks() >= most) {
				ended = at + ": waited " + std::to_string(static_cast<int>(WAIT_MOST_S)) + " s";
				break;
			}
			const int64_t before = ui->lab().ticks();
			ui->frame(1.0 / 3.0);
			watch();
			if (ui->lab().failed()) {
				ended = at + ": " + ui->message();
				break;
			}
			if (ui->lab().ticks() == before && ui->tutorial()->view().step == step && !ui->tutorial()->waiting()) {
				ended = at + ": the clock waits for a gesture its gestures did not make";
				break;
			}
			if (ui->lab().ticks() >= next) {
				take(at + " +" + std::to_string(static_cast<int>(lab::seconds_of_ticks(ui->lab().ticks() - start))) + " s");
				next = ui->lab().ticks() + static_cast<int64_t>(EVERY_S * lab::TICKS_PER_SECOND);
			}
		}
		if (ended != "complete") {
			break;
		}
		if (part_ended) {
			stopped = true;
			break;
		}
	}
	if (ended == "complete" && !stopped && ui->tutorial()->view().state != lab::TutorialView::Complete && ui->tutorial()->view().step < last) {
		ended = "the tutorial " + std::string(ui->tutorial()->view().state == lab::TutorialView::Failed ? "failed: " + ui->tutorial()->view().failure : "did not end");
	}
	const double work = lab::work_done() - work_began;
	mark();
	if (!corpus_file.empty()) { // (Stage 149)
		corpus.close();
		std::fprintf(stderr, "pace: %s: %" PRId64 " settlings in %zu keys, %" PRId64 " lines kept in %s\n", id.c_str(), corpus.seen, corpus.keys.size(), corpus.kept, corpus_file.c_str());
	}
	if (samples.empty()) {
		if (!converge_rows.empty()) { // (Stage 173)
			std::printf("%s\n", nlohmann::json({ { "id", id }, { "samples", 0 }, { "ended", ended }, { "converge", converge_rows } }).dump().c_str());
			return ended == "complete" ? 0 : 1;
		}
		// (Stage 525) what the play came to and what it cost: the steps, the clock, what every cell holds as it ends
		std::printf("%s\n", nlohmann::json({ { "id", id }, { "samples", 0 }, { "ended", ended }, { "steps", ui->lab().step() }, { "ticks", ui->lab().ticks() }, { "state", held_hash(ui->lab()) }, { "work", work }, { "instructions", lab::work_is_instructions() }, { "species", tables.species->species_count() } }).dump().c_str());
		return !sampled && ended == "complete" ? 0 : 1;
	}
	if (split) { // (Stage 975) a line a part, as --part K's
		int code = ended == "complete" ? 0 : 1;
		for (size_t k = 0; k <= bounds.size(); ++k) {
			std::vector<Sample> mine, theirs;
			for (size_t i = 0; i < samples.size(); ++i) {
				if (part_of[i] == k) {
					mine.push_back(samples[i]);
					theirs.push_back(target[i]);
				}
			}
			if (mine.empty()) {
				std::printf("%s\n", nlohmann::json({ { "id", id }, { "part", k }, { "parts_of", bounds.size() + 1 }, { "samples", 0 }, { "ended", "no sample in this part of the whole play" } }).dump().c_str());
				code = 1;
				continue;
			}
			nlohmann::json row = summary(mine);
			row["id"] = id;
			row["x100"] = summary(theirs);
			row["ended"] = ended;
			row["part"] = k;
			row["parts_of"] = bounds.size() + 1;
			row["points"] = points_digest;
			row["split"] = true;
			played(row, k);
			std::printf("%s\n", row.dump().c_str());
		}
		return code;
	}
	nlohmann::json out = summary(samples);
	out["id"] = id;
	out["x100"] = summary(target); // (Stage 157) the same points at the target's cap
	out["ended"] = ended;
	if (part >= 0) {
		out["part"] = part; // (Stage 299)
		out["parts_of"] = bounds.size() + 1;
		if (missed_end) {
			out["missed_end"] = ui->lab().ticks(); // (Stage 1300) the moment it stopped at
		}
		out["points"] = points_digest; // (the points it was played from: the record's parts are held to the same)
		played(out, 0);
	}
	if (!converge_rows.empty()) {
		out["converge"] = converge_rows; // (Stage 173)
	}
	std::printf("%s\n", out.dump().c_str());
	return ended == "complete" ? 0 : 1;
}
