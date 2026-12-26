#pragma once
// (Stage 1464; Stage 1572: shared) a hand on the screen at a person's pace: each move a glide of frames of 1/60 s, a
// rest before each click, a press held some frames; `frame` plays one frame (a walk's, or the screen's)
#include "lab/ui.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>

#include <array>
#include <functional>
#include <string>
#include <utility>
#include <vector>

struct PacedHand {
	static constexpr int GLIDE = 45, REST = 60, PRESS = 6;
	lab::Ui &ui;
	std::function<void()> frame;
	float x = 960.0f, y = 20.0f;
	bool down = false;
	int mods = 0;

	PacedHand(lab::Ui &screen, std::function<void()> play) :
			ui(screen), frame(std::move(play)) {}

	void frames(int n) {
		for (int k = 0; k < n; ++k) {
			ui.pointer(x, y, down, mods);
			frame();
			REQUIRE_MESSAGE(!ui.lab().failed(), ui.message());
		}
	}
	void rest() { frames(REST); }
	void glide_to(float to_x, float to_y) {
		const float from_x = x, from_y = y;
		for (int k = 1; k <= GLIDE; ++k) {
			const float t = static_cast<float>(k) / static_cast<float>(GLIDE);
			x = from_x + (to_x - from_x) * t;
			y = from_y + (to_y - from_y) * t;
			frames(1);
		}
	}
	void glide(const std::string &what) {
		std::vector<std::array<float, 2>> way;
		REQUIRE_MESSAGE(reach::way_to(ui, what, x, y, down, way), "not on the screen: " << what);
		for (const auto &point : way) {
			glide_to(point[0], point[1]);
		}
	}
	void press(bool held, int with = 0) {
		down = held;
		mods = with;
		frames(1);
	}
	void click_here(int with = 0) {
		press(true, with);
		frames(PRESS);
		press(false, with);
		mods = 0;
	}
	// a drag at a person's pace: pressed on `what`, glided to `to`, let go
	void drag(const std::string &what, const std::string &to) {
		rest();
		glide(what);
		frames(PRESS);
		press(true);
		frames(PRESS);
		glide(to);
		frames(PRESS);
		press(false);
	}
	// typed a key at a time, a few frames apart
	void type(const std::string &text) {
		for (const char c : text) {
			ui.key(lab::Ui::KeyText, static_cast<uint32_t>(c));
			frames(PRESS);
		}
	}
	void click(const std::string &what, int with = 0) {
		rest();
		glide(what);
		frames(PRESS);
		click_here(with);
	}
};
