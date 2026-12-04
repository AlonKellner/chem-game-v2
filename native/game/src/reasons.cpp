// (Stage 180, GAME_SPEC §13) A refusal as a reason: its text made from its English template and its values
#include "lab/reasons.hpp"

namespace lab {

namespace {

thread_local Reason last;

} // namespace

std::string say(std::string_view words, const std::vector<std::pair<std::string, std::string>> &values) {
	std::string out;
	for (size_t k = 0; k < words.size(); ++k) {
		const char c = words[k];
		if ((c == '{' || c == '}') && k + 1 < words.size() && words[k + 1] == c) {
			out += c; // a brace of the words themselves
			++k;
		} else if (c == '{') {
			const size_t end = words.find('}', k);
			const std::string_view name = words.substr(k + 1, end - k - 1);
			for (const auto &[n, v] : values) {
				if (n == name) {
					out += v;
					break;
				}
			}
			k = end;
		} else {
			out += c;
		}
	}
	return out;
}

std::string refuse(std::string_view id, std::string_view words, std::initializer_list<std::pair<std::string_view, std::string>> values) {
	last.id = std::string(id);
	last.words = std::string(words);
	last.values.clear();
	for (const auto &[n, v] : values) {
		last.values.emplace_back(std::string(n), v);
	}
	return say(words, last.values);
}

std::string say_of(const Reason &r) {
	return say(r.words, r.values);
}

const Reason &last_reason() {
	return last;
}

void forget_reason() {
	last = Reason{};
}

} // namespace lab
