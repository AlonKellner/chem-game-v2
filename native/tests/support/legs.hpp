#pragma once
// (Stage 299) An experiment's strict play as legs: the whole, or split at its golden record's points that fall between
// steps (bench/verify/parts.json, bench/verify/ID.points.jsonl; a point in a step's wait splits no leg: a leg plays
// whole steps), each from the point the step before it passed at (lab::Pupil::from_point) to the step its own point
// was taken after. And items shared among a case's parts by their weights, the heaviest first
// (`// ctest: parts N`), where a hash would put several dear ones together. A step with points in its wait: a leg that
// asks may go on from its last (`wait_from`) once the step's gestures are made, where only the step's ends are read.

#include <nlohmann/json.hpp>

#include <algorithm>
#include <fstream>
#include <map>
#include <numeric>
#include <sstream>
#include <string>
#include <vector>

namespace legs {

struct Leg {
	std::string id;
	int part = 0, parts = 1;
	std::string from; // the point it begins at ("": the start)
	int last_step = -1; // the step it ends after (-1: the end)
	double weight = 1.0; // the lab's steps it plays, by the golden record
	std::map<int, std::string> wait_from; // a step's last point in its wait (the point), by the step
};

inline std::string file(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

inline std::vector<std::string> lines(const std::string &text) {
	std::vector<std::string> out;
	std::stringstream in(text);
	for (std::string line; std::getline(in, line);) {
		if (!line.empty()) {
			out.push_back(line);
		}
	}
	return out;
}

// the experiment's legs, each weighed by the lab's steps its record's lines say it plays
inline std::vector<Leg> of(const std::string &id) {
	std::vector<double> at; // the lab's step after each tutorial step, by the record
	for (const std::string &l : lines(file("bench/verify/" + id + ".jsonl"))) {
		at.push_back(nlohmann::json::parse(l).value("step", 0.0));
	}
	const auto lab_steps = [&](int after) { return after < 0 || at.empty() ? 0.0 : at[std::min(static_cast<size_t>(after), at.size() - 1)]; };
	int parts = 1;
	const std::string parted = file("bench/verify/parts.json");
	if (!parted.empty()) {
		const nlohmann::json p = nlohmann::json::parse(parted);
		parts = p.value(id, 1);
	}
	std::vector<std::string> points;
	std::map<int, std::string> wait_from;
	for (const std::string &l : parts > 1 ? lines(file("bench/verify/" + id + ".points.jsonl")) : std::vector<std::string>()) {
		const nlohmann::json j = nlohmann::json::parse(l);
		if (!j.value("mid", false)) {
			points.push_back(l);
		} else {
			wait_from[j.value("step", -1)] = j.at("point").dump(); // (the last in its step)
		}
	}
	parts = static_cast<int>(points.size()) + 1;
	if (parts < 2) {
		return { Leg{ id, 0, 1, "", -1, std::max(1.0, at.empty() ? 1.0 : at.back()), wait_from } };
	}
	std::vector<Leg> out;
	int first = -1; // the step the leg begins after
	for (int k = 0; k < parts; ++k) {
		Leg leg{ id, k, parts, "", -1, 0.0, wait_from };
		if (k > 0) {
			const nlohmann::json from = nlohmann::json::parse(points[static_cast<size_t>(k - 1)]);
			leg.from = from.at("point").dump();
			first = from.value("step", -1);
		}
		leg.last_step = k + 1 < parts ? nlohmann::json::parse(points[static_cast<size_t>(k)]).value("step", -1) : -1;
		leg.weight = std::max(1.0, (leg.last_step < 0 ? (at.empty() ? 1.0 : at.back()) : lab_steps(leg.last_step)) - lab_steps(first));
		out.push_back(std::move(leg));
	}
	return out;
}

// each item's part of `count`, the heaviest first onto the lightest part (longest processing time first)
inline std::vector<int> balanced(const std::vector<double> &weights, int count) {
	std::vector<size_t> order(weights.size());
	std::iota(order.begin(), order.end(), size_t{ 0 });
	std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t b) { return weights[a] > weights[b]; });
	std::vector<double> load(static_cast<size_t>(std::max(count, 1)), 0.0);
	std::vector<int> out(weights.size(), 0);
	for (const size_t i : order) {
		const size_t least = static_cast<size_t>(std::min_element(load.begin(), load.end()) - load.begin());
		out[i] = static_cast<int>(least);
		load[least] += weights[i];
	}
	return out;
}

} // namespace legs
