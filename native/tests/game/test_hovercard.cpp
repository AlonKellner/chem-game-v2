// The hover outline at once, the hover card after a rest (GAME_SPEC §13.1 "In focus"; Stage 1764; the user, 2026-12-30, user_words.md
// 16:21:09Z: "When the cursor is over an object, the outline should appear immediately, and the hover card should appear after hovering
// for a few moments ... scanning the screen with the cursor should make outlines come and go quickly, but hover cards requires some
// stability"). At a person's pace: the pointer comes by frames, 60 a second.
#include "lab/ui.hpp"
#include "pupil.hpp"
#include "reach.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>

#include <doctest/doctest.h>

namespace {

int ring_alpha(lab::Ui &ui, float cx, float cy, float reach) { // the strongest white thin piece near (cx, cy)
	int out = 0;
	const lab::DrawList &d = ui.draw();
	for (const lab::DrawCommand &c : d.commands) {
		if ((c.color >> 8) == 0xffffffu && c.type == lab::DrawCommand::Rect && c.w <= 1900.0f && std::min(c.w, c.h) <= 6.0f &&
				std::fabs(c.x + c.w / 2.0f - cx) < reach && std::fabs(c.y + c.h / 2.0f - cy) < reach) {
			out = std::max(out, static_cast<int>(c.color & 0xffu));
		}
	}
	return out;
}

bool card_of(lab::Ui &ui, const std::string &name) { // its card's name line, then a reading in degrees
	const lab::DrawList &d = ui.draw();
	std::vector<std::string> t;
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text) {
			t.emplace_back(&d.text[static_cast<size_t>(c.first)]);
		}
	}
	for (size_t k = 0; k + 1 < t.size(); ++k) {
		if (t[k] == name && t[k + 1].find(" C") != std::string::npos) {
			return true;
		}
	}
	return false;
}

void frames(lab::Ui &ui, int n) {
	for (int k = 0; k < n; ++k) {
		ui.frame(1.0 / 60.0);
	}
}

std::unique_ptr<lab::Ui> demo() {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/demo.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->set_card_facts(true); // (Stage 1773: the older card's rows, which this reads; the player's default is the bar alone)
	ui->whole_view();
	frames(*ui, 5);
	return ui;
}

} // namespace

TEST_CASE("hover card: the outline stands within 0.1 s of the pointer coming onto a vessel, its card not before 0.5 s of rest (Stage 1764)") {
	std::unique_ptr<lab::Ui> ui = demo();
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(*ui, "item:beaker", x, y));
	ui->pointer(960.0f, 120.0f, false);
	frames(*ui, 40);
	CHECK(ring_alpha(*ui, x, y, 90.0f) == 0);
	ui->pointer(x, y, false); // (the pointer comes onto it in one frame)
	int ring_at = -1, card_at = -1;
	for (int f = 1; f <= 60; ++f) {
		ui->frame(1.0 / 60.0);
		if (ring_at < 0 && ring_alpha(*ui, x, y, 90.0f) > 60) {
			ring_at = f;
		}
		if (card_at < 0 && card_of(*ui, "beaker")) {
			card_at = f;
		}
	}
	CHECK_MESSAGE((ring_at > 0 && ring_at <= 7), "the outline stood at frame " << ring_at << " (0.1 s is 6)");
	CHECK_MESSAGE((card_at >= 30 && card_at <= 33), "the card came at frame " << card_at << " (0.5 s is 30)");
}

TEST_CASE("hover card: a straight sweep along the shelf outlines each vessel as it passes and shows no card (Stage 1764)") {
	std::unique_ptr<lab::Ui> ui = demo();
	const std::array<const char *, 4> names = { "item:jar", "item:flask", "item:beaker", "item:waste" };
	std::array<float, 4> xs{}, ys{};
	for (size_t k = 0; k < names.size(); ++k) {
		REQUIRE(reach::locate(*ui, names[k], xs[k], ys[k]));
	}
	ui->pointer(960.0f, 120.0f, false);
	frames(*ui, 40);
	std::array<int, 4> best{};
	bool any_card = false;
	float px = xs[0], py = ys[0];
	for (size_t to = 0; to < names.size(); ++to) {
		for (int f = 1; f <= 12; ++f) { // (12 frames between two vessels: a quick hand)
			const float s = static_cast<float>(f) / 12.0f;
			ui->pointer(px + (xs[to] - px) * s, py + (ys[to] - py) * s, false);
			ui->frame(1.0 / 60.0);
			for (size_t v = 0; v < names.size(); ++v) {
				best[v] = std::max(best[v], ring_alpha(*ui, xs[v], ys[v], 25.0f));
				any_card = any_card || card_of(*ui, std::string(names[v]).substr(5));
			}
		}
		px = xs[to];
		py = ys[to];
	}
	for (size_t v = 0; v < names.size(); ++v) {
		CHECK_MESSAGE(best[v] > 60, names[v] << " was never outlined in the sweep (" << best[v] << ")");
	}
	CHECK_FALSE(any_card);
}

TEST_CASE("hover card: a shake of 6 px at rest does not restart the wait, a stray past it does (Stage 1764)") {
	std::unique_ptr<lab::Ui> ui = demo();
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(*ui, "item:beaker", x, y));
	ui->pointer(x, y, false);
	int card_at = -1;
	for (int f = 1; f <= 60; ++f) { // (a hand's tremor, 3 px about where it rested)
		ui->pointer(x + (f % 2 == 0 ? 3.0f : -3.0f), y, false);
		ui->frame(1.0 / 60.0);
		if (card_at < 0 && card_of(*ui, "beaker")) {
			card_at = f;
		}
	}
	CHECK_MESSAGE((card_at >= 30 && card_at <= 33), "a tremor within 6 px: the card came at frame " << card_at);
	{ // a stray past 6 px before the rest is out restarts it: the card comes 0.5 s after the stray, not after the first rest
		std::unique_ptr<lab::Ui> w = demo();
		w->pointer(x, y, false);
		frames(*w, 20);
		w->pointer(x + 12.0f, y + 12.0f, false);
		int at = -1;
		for (int f = 1; f <= 60 && at < 0; ++f) {
			w->frame(1.0 / 60.0);
			at = card_of(*w, "beaker") ? f : at;
		}
		CHECK_MESSAGE((at >= 30 && at <= 33), "a stray of 17 px at 20 frames: the card came " << at << " frames after it");
	}
	// the card up, the pointer wanders 20 px inside the vessel: the card is kept (it is the same vessel)
	ui->pointer(x + 12.0f, y + 12.0f, false);
	frames(*ui, 10);
	CHECK(card_of(*ui, "beaker"));
	// another vessel: the old card goes that frame, the new one waits its rest
	float jx = 0.0f, jy = 0.0f;
	REQUIRE(reach::locate(*ui, "item:flask", jx, jy));
	ui->pointer(jx, jy, false);
	ui->frame(1.0 / 60.0);
	CHECK_FALSE(card_of(*ui, "beaker"));
	frames(*ui, 5);
	CHECK_FALSE(card_of(*ui, "flask"));
	CHECK(ring_alpha(*ui, jx, jy, 90.0f) > 60);
	frames(*ui, 30);
	CHECK(card_of(*ui, "flask"));
}

TEST_CASE("hover card: from a card's body onto a neighbour it covers: the neighbour is outlined within 7 frames, the first card gone, the neighbour's own after its rest (Stage 1764)") {
	// (rule 4: where a card covers a neighbour, the neighbour wins the pointer; found on the demo bench: a vessel whose card lies over another's centre)
	const std::array<const char *, 2> names = { "beaker", "flask" }; // (vessels whose card tells a temperature)
	bool tried = false;
	for (const char *a : names) {
		for (const char *b : names) {
			if (std::string(a) == b) {
				continue;
			}
			std::unique_ptr<lab::Ui> ui = demo();
			float ax = 0.0f, ay = 0.0f, bx = 0.0f, by = 0.0f;
			if (!reach::locate(*ui, std::string("item:") + a, ax, ay) || !reach::locate(*ui, std::string("item:") + b, bx, by)) {
				continue;
			}
			ui->pointer(ax, ay, false);
			frames(*ui, 40);
			if (!card_of(*ui, a)) {
				continue;
			}
			bool covered = false; // b's centre lies under a drawn card's body
			for (const lab::DrawCommand &c : ui->draw().commands) {
				covered = covered || (c.type == lab::DrawCommand::Rect && c.w >= 300.0f && c.w <= 900.0f && c.h >= 60.0f && bx > c.x && bx < c.x + c.w && by > c.y && by < c.y + c.h);
			}
			if (!covered) {
				continue;
			}
			tried = true;
			ui->pointer(bx, by, false);
			int ring_at = -1, back = 0;
			for (int f = 1; f <= 7; ++f) {
				ui->frame(1.0 / 60.0);
				ring_at = ring_at < 0 && ring_alpha(*ui, bx, by, 25.0f) > 60 ? f : ring_at;
			}
			CHECK_MESSAGE((ring_at > 0), a << " over " << b << ": the neighbour was not outlined within 7 frames");
			CHECK_MESSAGE(!card_of(*ui, a), a << "'s card stayed over " << b);
			int own_at = -1;
			for (int f = 8; f <= 60; ++f) {
				ui->frame(1.0 / 60.0);
				back += card_of(*ui, a) ? 1 : 0;
				own_at = own_at < 0 && card_of(*ui, b) ? f : own_at;
			}
			CHECK_MESSAGE(back == 0, a << "'s card came back " << back << " frames");
			CHECK_MESSAGE((own_at >= 30 && own_at <= 36), b << "'s own card came at frame " << own_at);
			break;
		}
		if (tried) {
			break;
		}
	}
	REQUIRE_MESSAGE(tried, "no vessel on the demo bench has a card over a neighbour's centre");
}

TEST_CASE("hover card: a card is left with the pointer still moving over the empty bench: it goes within 0.2 s of leaving, not while the hand moves (Stage 1764)") {
	std::unique_ptr<lab::Ui> ui = demo();
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(*ui, "item:beaker", x, y));
	ui->pointer(x, y, false);
	frames(*ui, 40);
	REQUIRE(card_of(*ui, "beaker"));
	int gone_at = -1;
	for (int f = 1; f <= 40 && gone_at < 0; ++f) { // (off the vessel, up into the empty air, 10 px a frame)
		ui->pointer(x + 10.0f * static_cast<float>(f % 2), 60.0f + 10.0f * static_cast<float>(f), false);
		ui->frame(1.0 / 60.0);
		gone_at = card_of(*ui, "beaker") ? gone_at : f;
	}
	CHECK_MESSAGE((gone_at > 0 && gone_at <= 14), "the card went at frame " << gone_at << " of a hand moving off");
}
