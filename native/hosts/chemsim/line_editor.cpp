// chemsim: a line read from a terminal, edited (Stage 718, T-HEAD-4; the inbox's q207 A: chemsim's own, no dependency).
// Left and right, home and end (^A ^E), backspace and delete, ^K ^U ^W, up and down through the history, Tab completing
// the word at the cursor, ^C a fresh line, ^D on an empty line the end. One line on the screen: a line wider than the
// terminal is drawn from where it wraps. Not a terminal (a pipe, a file), or Windows for now: plain lines.
#include "chemsim.hpp"

#include <algorithm>
#include <cstdio>
#include <iostream>

#ifndef _WIN32
#include <termios.h>
#include <unistd.h>
#endif

namespace chemsim {

namespace {

#ifndef _WIN32
// The terminal raw while a line is read, given back as it was after it (or at a signal's exit: atexit)
struct Raw {
	termios before{};
	bool on = false;
	Raw() {
		if (tcgetattr(0, &before) == 0) {
			termios raw = before;
			raw.c_lflag &= ~static_cast<tcflag_t>(ECHO | ICANON | ISIG | IEXTEN);
			raw.c_iflag &= ~static_cast<tcflag_t>(IXON | ICRNL);
			raw.c_cc[VMIN] = 1;
			raw.c_cc[VTIME] = 0;
			on = tcsetattr(0, TCSANOW, &raw) == 0; // (TCSANOW: what was typed while a command ran kept, no wait on output)
		}
	}
	~Raw() {
		if (on) {
			tcsetattr(0, TCSANOW, &before);
		}
	}
};

int key() {
	unsigned char c = 0;
	return ::read(0, &c, 1) == 1 ? c : -1;
}

void put(const std::string &s) {
	(void)!::write(2, s.data(), s.size());
}

void draw(const std::string &prompt, const std::string &line, size_t cursor) {
	std::string out = "\r" + prompt + line + "\x1b[K";
	if (cursor < line.size()) {
		out += "\x1b[" + std::to_string(line.size() - cursor) + "D";
	}
	put(out);
}

std::string common_prefix(const std::vector<std::string> &words) {
	std::string out = words.empty() ? "" : words[0];
	for (const std::string &w : words) {
		size_t n = 0;
		while (n < out.size() && n < w.size() && out[n] == w[n]) {
			++n;
		}
		out.resize(n);
	}
	return out;
}
#endif

} // namespace

LineEditor::LineEditor(std::vector<std::string> history) : history_(std::move(history)) {}

bool LineEditor::read(const std::string &prompt, std::string &line, const Completer &complete) {
#ifdef _WIN32
	(void)complete; // (Stage 809) no raw keys on Windows' console here: a plain line, no completion
	std::fputs(prompt.c_str(), stderr);
	return static_cast<bool>(std::getline(std::cin, line));
#else
	if (isatty(0) == 0) {
		return static_cast<bool>(std::getline(std::cin, line));
	}
	Raw raw;
	line.clear();
	size_t cursor = 0;
	size_t back = history_.size(); // (history_.size(): the line being written)
	std::string written; // the line being written, while the history is looked through
	bool listed = false; // (a second Tab in a row lists what the word may be)
	draw(prompt, line, cursor);
	for (;;) {
		const int c = key();
		const bool tab = c == '\t';
		if (c < 0) {
			put("\r\n");
			return false;
		}
		if (c == '\r' || c == '\n') {
			put("\r\n");
			if (!line.empty() && (history_.empty() || history_.back() != line)) {
				history_.push_back(line);
			}
			return true;
		}
		if (c == 4) { // ^D: the end on an empty line, else delete
			if (line.empty()) {
				put("\r\n");
				return false;
			}
			if (cursor < line.size()) {
				line.erase(cursor, 1);
			}
		} else if (c == 3) { // ^C: the line dropped, a fresh one
			put("^C\r\n");
			line.clear();
			cursor = 0;
			back = history_.size();
		} else if (c == 127 || c == 8) {
			if (cursor > 0) {
				line.erase(--cursor, 1);
			}
		} else if (c == 1) {
			cursor = 0;
		} else if (c == 5) {
			cursor = line.size();
		} else if (c == 2) {
			cursor -= cursor > 0 ? 1 : 0;
		} else if (c == 6) {
			cursor += cursor < line.size() ? 1 : 0;
		} else if (c == 11) {
			line.erase(cursor);
		} else if (c == 21) {
			line.erase(0, cursor);
			cursor = 0;
		} else if (c == 23) { // ^W: the word before the cursor
			size_t from = cursor;
			while (from > 0 && line[from - 1] == ' ') {
				--from;
			}
			while (from > 0 && line[from - 1] != ' ') {
				--from;
			}
			line.erase(from, cursor - from);
			cursor = from;
		} else if (c == 27) { // ESC [ X: the arrows, home, end, delete
			const int k1 = key();
			const int k2 = key();
			if (k1 != '[' && k1 != 'O') {
				continue;
			}
			int code = k2;
			if (k2 >= '0' && k2 <= '9') {
				code = k2 * 1000 + key(); // ("3~": delete, "1~" "7~" home, "4~" "8~" end)
			}
			if (code == 'D') {
				cursor -= cursor > 0 ? 1 : 0;
			} else if (code == 'C') {
				cursor += cursor < line.size() ? 1 : 0;
			} else if (code == 'H' || code == '1' * 1000 + '~' || code == '7' * 1000 + '~') {
				cursor = 0;
			} else if (code == 'F' || code == '4' * 1000 + '~' || code == '8' * 1000 + '~') {
				cursor = line.size();
			} else if (code == '3' * 1000 + '~') {
				if (cursor < line.size()) {
					line.erase(cursor, 1);
				}
			} else if ((code == 'A' && back > 0) || (code == 'B' && back < history_.size())) {
				if (back == history_.size()) {
					written = line;
				}
				back = code == 'A' ? back - 1 : back + 1;
				line = back == history_.size() ? written : history_[back];
				cursor = line.size();
			}
		} else if (tab && complete) {
			size_t from = cursor;
			while (from > 0 && line[from - 1] != ' ') {
				--from;
			}
			const std::string word = line.substr(from, cursor - from);
			std::vector<std::string> may;
			for (const std::string &w : complete(line.substr(0, from))) {
				if (w.rfind(word, 0) == 0 && std::find(may.begin(), may.end(), w) == may.end()) {
					may.push_back(w);
				}
			}
			std::sort(may.begin(), may.end());
			if (may.size() == 1) {
				const std::string add = may[0].substr(word.size()) + " ";
				line.insert(cursor, add);
				cursor += add.size();
			} else if (!may.empty()) {
				const std::string longer = common_prefix(may);
				if (longer.size() > word.size()) {
					line.insert(cursor, longer.substr(word.size()));
					cursor += longer.size() - word.size();
				} else if (listed) {
					std::string all = "\r\n";
					for (const std::string &w : may) {
						all += w + "  ";
					}
					put(all + "\r\n");
				}
			}
		} else if (c >= 32 && c < 127) {
			line.insert(cursor++, 1, static_cast<char>(c));
		} else if (c >= 128) {
			line.insert(cursor++, 1, static_cast<char>(c)); // (UTF-8 passed through; the cursor counts bytes)
		}
		listed = tab;
		draw(prompt, line, cursor);
	}
#endif
}

} // namespace chemsim
