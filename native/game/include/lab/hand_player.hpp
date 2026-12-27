#pragma once

#include "lab/hand.hpp"
#include "lab/text_player.hpp"

#include <set>
#include <string>
#include <string_view>

// The game played by hand, by text (Stage 1039, GAME_SPEC §13.21, docs/TDD_1039_PLAYED_BY_HAND.md): a line in for a
// gesture at a place of the screen, text out for what a screen reader would tell, each thing with its place. No internal
// name is taken and none is told: what has nothing to call it is "(no name)". Its gestures are the calls a host makes
// (Ui::pointer, key, zoom, pan), a frame a sixtieth, so its journal replays as any play's (D9).
namespace lab {

// the family of an element's name: "valve:burner@0.5" is a "valve" (Stage 1438)
std::string family_of(std::string_view name);

class HandPlayer : public TextPlayer {
public:
	explicit HandPlayer(std::unique_ptr<Ui> ui, TextLimits limits = {}, std::string_view host = "hand") : TextPlayer(std::move(ui), limits, host) {}
	std::string act(std::string_view line) override;
	static std::string help();
	// every element on the screen, a line each, by the screen's regions
	std::string look() override;
	// what a screen reader says under the pointer
	std::string here();
	// (Stage 1438) what the hand has done so far, each once: a press by its way and what it was on, an element's family
	// ("click item", "right item", "drag valve", "hold button", "click square", "click nothing"), the keys ("key escape",
	// "key text"), "wheel", "pan", and the lab's commands that came of them ("do pour"): lab/gestures.hpp holds them to rows
	const std::set<std::string> &marks();

protected:
	std::string told(const a11y::Element &e) const override;
	std::string called(const a11y::Element &e) const override;
	std::string changed() override;

private:
	bool down_ = false, right_ = false; // the button held, and which
	uint32_t reaches_ = 0;
	std::set<std::string> marks_; // (Stage 1438)
	std::string pressed_; // the family of what the button went down on
	float press_x_ = 0.0f, press_y_ = 0.0f;
	int64_t press_frame_ = 0;
	bool dragged_ = false;

	std::string screen(float x, float y, float w, float h);
	const a11y::Element *under(const std::vector<a11y::Element> &tree, float x, float y, std::string &square) const;
	void go(hand::Point to, double seconds);
};

} // namespace lab
