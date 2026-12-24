#pragma once

#include "lab/hand.hpp"
#include "lab/text_player.hpp"

#include <string>
#include <string_view>

// The game played by hand, by text (Stage 1039, GAME_SPEC §13.21, docs/TDD_1039_PLAYED_BY_HAND.md): a line in for a
// gesture at a place of the screen, text out for what a screen reader would tell, each thing with its place. No internal
// name is taken and none is told: what has nothing to call it is "(no name)". Its gestures are the calls a host makes
// (Ui::pointer, key, zoom, pan), a frame a sixtieth, so its journal replays as any play's (D9).
namespace lab {

class HandPlayer : public TextPlayer {
public:
	explicit HandPlayer(std::unique_ptr<Ui> ui, TextLimits limits = {}, std::string_view host = "hand") : TextPlayer(std::move(ui), limits, host) {}
	std::string act(std::string_view line) override;
	static std::string help();
	// every element on the screen, a line each, by the screen's regions
	std::string look() override;
	// what a screen reader says under the pointer
	std::string here();

protected:
	std::string told(const a11y::Element &e) const override;
	std::string called(const a11y::Element &e) const override;
	std::string changed() override;

private:
	bool down_ = false, right_ = false; // the button held, and which
	uint32_t reaches_ = 0;

	std::string screen(float x, float y, float w, float h);
	const a11y::Element *under(const std::vector<a11y::Element> &tree, float x, float y, std::string &square) const;
	void go(hand::Point to, double seconds);
};

} // namespace lab
