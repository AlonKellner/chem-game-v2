// What the element tree does not tell (Stage 1054, GAME_SPEC §13.18; lab/a11y_gaps.hpp)
#include "lab/a11y_gaps.hpp"

#include "chem/math.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <utility>

namespace lab::a11y {

namespace {

// a text as it is compared: its words without capitals, and its numbers with the decimals they are given to
struct Said {
	std::vector<std::string> words;
	std::vector<std::pair<double, int>> numbers;
};
Said said_of(std::string_view s) {
	Said out;
	const auto is = [&](size_t i, int (*of)(int)) { return i < s.size() && of(static_cast<unsigned char>(s[i])) != 0; };
	for (size_t i = 0; i < s.size();) {
		const size_t from = i;
		if (is(i, std::isdigit)) {
			int decimals = 0;
			while (is(i, std::isdigit)) {
				++i;
			}
			if (i < s.size() && s[i] == '.' && is(i + 1, std::isdigit)) {
				for (++i; is(i, std::isdigit); ++i) {
					++decimals;
				}
			}
			out.numbers.emplace_back(std::strtod(std::string(s.substr(from, i - from)).c_str(), nullptr), decimals);
		} else if (is(i, std::isalpha)) {
			std::string w;
			for (; is(i, std::isalpha); ++i) {
				w += static_cast<char>(std::tolower(static_cast<unsigned char>(s[i])));
			}
			out.words.push_back(std::move(w));
		} else {
			++i;
		}
	}
	return out;
}

// whether `all` tells what `part` does: every word of it, and every number of it, as `part` rounds it
bool tells(const Said &all, const Said &part) {
	return std::all_of(part.words.begin(), part.words.end(), [&](const std::string &w) { return std::find(all.words.begin(), all.words.end(), w) != all.words.end(); }) &&
			std::all_of(part.numbers.begin(), part.numbers.end(), [&](const auto &n) {
				return std::any_of(all.numbers.begin(), all.numbers.end(), [&](const auto &m) { return std::fabs(m.first - n.first) <= 0.5001 * chem::portable::pow(10.0, -n.second); });
			});
}

} // namespace

std::vector<Painted> painted_words(const DrawList &d) {
	std::vector<Painted> words;
	for (size_t k = 0; k < d.commands.size(); ++k) {
		const DrawCommand &c = d.commands[k];
		if (c.type != DrawCommand::Text) {
			continue;
		}
		const std::string t(d.text.data() + c.first, static_cast<size_t>(c.count));
		if (t.empty() || (c.color & 0xffu) < 0x20u) {
			continue;
		}
		const float px = c.x + 1.0f, py = c.y - 0.3f * c.h;
		bool hidden = false; // (under a panel painted after it)
		for (size_t j = k + 1; j < d.commands.size() && !hidden; ++j) {
			const DrawCommand &r = d.commands[j];
			hidden = r.type == DrawCommand::Rect && (r.color & 0xffu) >= 0xe0u && px >= r.x && px <= r.x + r.w && py >= r.y && py <= r.y + r.h;
		}
		if (!hidden) {
			words.push_back({ c.x, c.y, c.h, t });
		}
	}
	return words;
}

// (a name of one word, "pause", is the word drawn on it)
bool named(const Element &e) {
	return !e.label.empty() && (e.role == Role::Grid || e.label == e.name || e.label != words_of(e.name));
}

std::string_view gap_name(Gap::Kind k) {
	return k == Gap::NoName ? "no name" : k == Gap::NoValue ? "no value" : "not told";
}

std::vector<Gap> gaps(const std::vector<Element> &tree, const DrawList &d, std::string_view also) {
	std::vector<Gap> out;
	std::vector<Said> told{ said_of(also) }; // (each element's apart: words of two are no sentence)
	for (const Element &e : tree) {
		if (!named(e)) {
			out.push_back({ Gap::NoName, e.name, e.x + e.w / 2.0f, e.y + e.h / 2.0f });
		}
		if (e.role == Role::Slider && e.value.empty()) {
			out.push_back({ Gap::NoValue, e.name, e.x + e.w / 2.0f, e.y + e.h / 2.0f });
		}
		told.push_back(said_of(e.label + " " + e.value));
	}
	for (const Painted &w : painted_words(d)) {
		const Said p = said_of(w.text);
		const bool on_screen = w.x >= 0.0f && w.x < 1920.0f && w.y > 0.0f && w.y < 1080.0f;
		if (on_screen && !(p.words.empty() && p.numbers.empty()) && std::none_of(told.begin(), told.end(), [&](const Said &t) { return tells(t, p); })) {
			out.push_back({ Gap::Unsaid, w.text, w.x, w.y });
		}
	}
	return out;
}

std::string family_of(std::string_view what) {
	std::string out;
	for (size_t i = 0; i < what.size(); ++i) {
		const bool digit = std::isdigit(static_cast<unsigned char>(what[i])) != 0;
		const bool point = what[i] == '.' && !out.empty() && out.back() == '#' && i + 1 < what.size() && std::isdigit(static_cast<unsigned char>(what[i + 1])) != 0;
		if (!digit && !point) {
			out += what[i];
		} else if (out.empty() || out.back() != '#') {
			out += '#';
		}
	}
	return out;
}

} // namespace lab::a11y
