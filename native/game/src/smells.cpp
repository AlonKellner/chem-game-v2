// The table of smells (docs/roadmap/SMELL.md step 4; Stage 684): lab/smells.hpp.
#include "lab/smells.hpp"

#include "chem/species.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <stdexcept>

namespace lab {

namespace {

using nlohmann::json;

constexpr const char *FORMAT = "chem-smells-1";

[[noreturn]] void refuse(const std::string &what) {
	throw std::runtime_error(what);
}

const size_t *found(const std::vector<std::pair<std::string, size_t>> &names, std::string_view name) {
	const auto it = std::lower_bound(names.begin(), names.end(), name, [](const std::pair<std::string, size_t> &a, std::string_view b) { return a.first < b; });
	return it != names.end() && it->first == name ? &it->second : nullptr;
}

std::vector<std::string> list_of(const json &row, const char *key) {
	return row.contains(key) ? row.at(key).get<std::vector<std::string>>() : std::vector<std::string>{};
}

std::vector<std::string> words_of(const std::string &text) {
	std::vector<std::string> out;
	for (size_t at = 0; at < text.size();) {
		const size_t end = std::min(text.find(", ", at), text.size());
		if (end > at) {
			out.push_back(text.substr(at, end - at));
		}
		at = end + 2;
	}
	return out;
}

// a column of numbers under the source each is of: {"hsdb": {"iodine": 0.136}}; every row once
template <typename Take>
void column(const json &file, const char *name, double least, double most, const std::vector<std::pair<std::string, size_t>> &by_id, size_t rows, Take take) {
	std::vector<char> given(rows, 0);
	for (const auto &[source, values] : file.at(name).items()) {
		for (const auto &[id, value] : values.items()) {
			const size_t *at = found(by_id, id);
			if (at == nullptr) {
				refuse(std::string(name) + ": " + id + " is no row");
			}
			if (given[*at] != 0) {
				refuse(std::string(name) + ": " + id + " given twice");
			}
			const double v = value.get<double>();
			if (!(v >= least && v <= most)) {
				refuse(std::string(name) + ": " + id + " is out of its range");
			}
			given[*at] = 1;
			take(*at, source, v);
		}
	}
	if (const auto none = std::find(given.begin(), given.end(), 0); none != given.end()) {
		refuse(std::string(name) + ": a row without one (row " + std::to_string(none - given.begin()) + ")");
	}
}

} // namespace

std::string Smell::said() const {
	const std::vector<std::string> &parts = words.empty() ? like : words;
	if (parts.empty()) {
		return "no words for it";
	}
	std::string out = words.empty() ? "like " : "";
	for (size_t k = 0; k < parts.size(); ++k) {
		out += (k == 0 ? "" : ", ") + parts[k];
	}
	return out;
}

std::shared_ptr<const Smells> Smells::read(std::string_view text, std::string &why) {
	auto out = std::make_shared<Smells>();
	try {
		const json file = json::parse(text);
		if (file.at("format").get<std::string>() != FORMAT) {
			refuse(std::string("not ") + FORMAT);
		}
		out->licence_ = file.at("licence").get<std::string>();
		if (file.at("numbers").size() != SMELL_NUMBERS) {
			refuse("a look of " + std::to_string(file.at("numbers").size()) + " numbers, not " + std::to_string(SMELL_NUMBERS));
		}
		for (const json &r : file.at("rows")) {
			Smell s;
			s.id = r.at("id").get<std::string>();
			s.smiles = r.at("smiles").get<std::string>();
			s.species = list_of(r, "species");
			s.words = words_of(r.value("words", std::string()));
			s.like = list_of(r, "like");
			s.of = list_of(r, "of");
			const std::string by = r.value("by", std::string("rule"));
			s.settled = by != "rule";
			if (by == "rule" && s.of.empty()) {
				s.of.emplace_back("pubchem"); // (what a row that names none is of: the file's note)
			}
			out->by_id_.emplace_back(s.id, out->rows_.size());
			for (const std::string &species : s.species) {
				out->by_species_.emplace_back(species, out->rows_.size());
			}
			out->rows_.push_back(std::move(s));
		}
		for (const json &r : file.at("odourless")) {
			++out->odourless_ids_;
			for (const std::string &species : list_of(r, "species")) {
				out->odourless_.push_back(species);
			}
		}
		std::sort(out->odourless_.begin(), out->odourless_.end());
		for (auto *names : { &out->by_id_, &out->by_species_ }) {
			std::sort(names->begin(), names->end());
			const auto twice = std::adjacent_find(names->begin(), names->end(), [](const auto &a, const auto &b) { return a.first == b.first; });
			if (twice != names->end()) {
				refuse(twice->first + ": two rows");
			}
		}
		for (const std::string &species : out->odourless_) {
			if (found(out->by_species_, species) != nullptr) {
				refuse(species + ": a row, and among the odourless");
			}
		}
		for (const Smell &s : out->rows_) {
			for (const std::string &other : s.like) {
				if (found(out->by_id_, other) == nullptr) {
					refuse(s.id + ": like " + other + ", which is no row");
				}
			}
		}
		const json &looks = file.at("looks"), &look_of = file.at("look_of");
		for (Smell &s : out->rows_) {
			const size_t at = look_of.at(s.id).get<size_t>();
			const json &look = looks.at(at);
			if (look.size() != SMELL_NUMBERS) {
				refuse(s.id + ": its look has " + std::to_string(look.size()) + " numbers");
			}
			for (size_t k = 0; k < SMELL_NUMBERS; ++k) {
				s.look[k] = look.at(k).get<double>();
				if (!(s.look[k] >= 0.0 && s.look[k] <= 1.0)) {
					refuse(s.id + ": a number of its look is out of 0 to 1");
				}
			}
		}
		std::vector<Smell> &rows = out->rows_;
		column(file, "thresholds", 0.0, 1e6, out->by_id_, rows.size(), [&](size_t at, const std::string &source, double ppm) {
			if (ppm <= 0.0) {
				refuse("thresholds: " + rows[at].id + " is nothing");
			}
			rows[at].threshold = ppm * 1e-6;
			rows[at].threshold_source = source;
		});
		column(file, "pleasantness", -1.0, 1.0, out->by_id_, rows.size(), [&](size_t at, const std::string &, double v) { rows[at].pleasantness = v; });
		for (const json &id : file.at("irritants")) {
			const size_t *at = found(out->by_id_, id.get<std::string>());
			if (at == nullptr) {
				refuse("irritants: " + id.get<std::string>() + " is no row");
			}
			rows[*at].irritant = true;
		}
	} catch (const std::exception &e) {
		why = std::string("smell/table.json: ") + e.what();
		return nullptr;
	}
	why.clear();
	return out;
}

const Smell *Smells::of_species(std::string_view species) const {
	const size_t *at = found(by_species_, species);
	return at == nullptr ? nullptr : &rows_[*at];
}

const Smell *Smells::named(std::string_view id) const {
	const size_t *at = found(by_id_, id);
	return at == nullptr ? nullptr : &rows_[*at];
}

bool Smells::odourless(std::string_view species) const {
	return std::binary_search(odourless_.begin(), odourless_.end(), species, std::less<>());
}

std::vector<std::string> Smells::without(const chem::SpeciesTable &species) const {
	std::vector<std::string> out;
	for (const chem::SpeciesDef &def : species.all_species()) {
		if (def.phase == chem::Phase::Gas && of_species(def.id) == nullptr && !odourless(def.id)) {
			out.emplace_back(def.id);
		}
	}
	return out;
}

} // namespace lab
