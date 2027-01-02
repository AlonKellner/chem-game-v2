// A screen's play walked for what changes at once (Stage 526, GAME_SPEC §12.8): lab/smooth_screen.hpp
#include "lab/smooth_screen.hpp"

#include "chem/world.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <sstream>

namespace lab {

using nlohmann::json;

SmoothScreen::SmoothScreen(Ui &playing, std::function<std::unique_ptr<Ui>()> fresh) : playing_(playing), fresh_(std::move(fresh)), now_(&playing) {
	playing_.record("smooth");
	playing_.take_journal(); // (what it was given before: not the walk's)
}

// The journal's inputs since the last told: the frame to come was given them
void SmoothScreen::told() {
	const std::string text = playing_.take_journal();
	if (!base_) {
		base_ = std::make_shared<Base>();
	}
	if (!open_) {
		base_->steps.emplace_back();
		open_ = true;
	}
	if (text.find("\"in\"") == std::string::npos) {
		return;
	}
	std::istringstream lines(text);
	std::string line;
	while (std::getline(lines, line)) {
		if (line.find("\"r\":\"in\"") == std::string::npos) {
			continue;
		}
		const json r = json::parse(line, nullptr, false);
		if (!r.is_object() || r.value("r", "") != "in") {
			continue;
		}
		for (const char kind : { 'p', 'k', 'z', 'v', 'o', 'w' }) {
			const std::string key(1, kind);
			if (!r.contains(key)) {
				continue;
			}
			Input in;
			in.kind = kind;
			if (r.at(key).is_array()) {
				in.values = r.at(key).get<std::vector<double>>();
			}
			if (kind != 'p' || in.values.size() < 4 || (in.values[2] != 0.0) != down_ || static_cast<int>(in.values[3]) != mods_) {
				base_->steps.back().acts = true;
			}
			if (kind == 'p' && in.values.size() >= 4) {
				x_ = static_cast<float>(in.values[0]);
				y_ = static_cast<float>(in.values[1]);
				down_ = in.values[2] != 0.0;
				mods_ = static_cast<int>(in.values[3]);
				pointed_ = true;
			}
			base_->steps.back().inputs.push_back(std::move(in));
			break;
		}
	}
}

void SmoothScreen::give(Ui &ui, const Input &in) {
	const std::vector<double> &v = in.values;
	if (in.kind == 'p' && v.size() >= 4) {
		ax_ = static_cast<float>(v[0]);
		ay_ = static_cast<float>(v[1]);
		adown_ = v[2] != 0.0;
		amods_ = static_cast<int>(v[3]);
		ui.pointer(ax_, ay_, adown_, amods_);
	} else if (in.kind == 'k' && v.size() >= 2) {
		ui.key(static_cast<Ui::Key>(static_cast<int>(v[0])), static_cast<uint32_t>(v[1]));
	} else if (in.kind == 'z' && v.size() >= 3) {
		ui.zoom(static_cast<float>(v[0]), static_cast<float>(v[1]), static_cast<float>(v[2]));
	} else if (in.kind == 'v' && v.size() >= 2) {
		ui.pan(static_cast<float>(v[0]), static_cast<float>(v[1]));
	} else if (in.kind == 'o') {
		ui.reset_view();
	} else if (in.kind == 'w') {
		ui.whole_view();
	}
}

int SmoothScreen::keep() {
	Mark mark;
	if (now_ == &playing_) {
		told();
		if (!playing_.hand_busy()) {
			// no hand at work: a place a screen can be put at
			auto base = std::make_shared<Base>();
			base->lab = playing_.lab().copy();
			base->screen = playing_.screen_work();
			base->debt = playing_.frame_debt();
			base->booknotes = playing_.booknotes_state();
			base->x = x_;
			base->y = y_;
			base->mods = mods_;
			base->pointed = pointed_ && !down_;
			base->steps.push_back(std::move(base_->steps.back()));
			base->given = base->steps.back().inputs.size();
			base_ = std::move(base);
		}
		mark.place.base = base_;
		mark.place.step = base_->steps.size() - 1;
		base_->steps.back().ticks = playing_.lab().ticks();
		mark.frames = frames_;
	} else {
		mark.place = at_;
		mark.frames = -1;
	}
	marks_.emplace(next_, std::move(mark));
	return next_++;
}

// The other screen's frame on to a share of it: its inputs first, where it begins (but a last one that only moves the
// pointer: the pointer goes there through the frame), then the pointer as far along its way as the piece ends
void SmoothScreen::piece(double to) {
	const Step &step = at_.base->steps[at_.step];
	const double from = at_.pieces.empty() ? 0.0 : at_.pieces.back();
	if (at_.pieces.empty()) {
		const size_t first = at_.step == 0 ? std::min(at_.base->given, step.inputs.size()) : 0;
		size_t end = step.inputs.size();
		moving_ = false;
		if (end > first) {
			const Input &last = step.inputs[end - 1];
			// the pointer as it was before the last input
			bool down = adown_;
			int mods = amods_;
			for (size_t i = first; i + 1 < end; ++i) {
				if (step.inputs[i].kind == 'p' && step.inputs[i].values.size() >= 4) {
					down = step.inputs[i].values[2] != 0.0;
					mods = static_cast<int>(step.inputs[i].values[3]);
				}
			}
			moving_ = last.kind == 'p' && last.values.size() >= 4 && (last.values[2] != 0.0) == down && static_cast<int>(last.values[3]) == mods;
			end -= moving_ ? 1 : 0;
		}
		for (size_t i = first; i < end; ++i) {
			give(*again_, step.inputs[i]);
		}
		fx_ = ax_;
		fy_ = ay_;
	}
	if (moving_) {
		const Input &last = step.inputs.back();
		const double tx = last.values[0], ty = last.values[1];
		if (to >= 1.0) {
			give(*again_, last);
		} else {
			ax_ = static_cast<float>(fx_ + (tx - fx_) * to);
			ay_ = static_cast<float>(fy_ + (ty - fy_) * to);
			again_->pointer(ax_, ay_, adown_, amods_);
		}
	}
	again_->frame((to - from) * step.seconds);
	at_.pieces.push_back(to);
	if (to >= 1.0) {
		++at_.step;
		at_.pieces.clear();
	}
}

bool SmoothScreen::place(const Place &to) {
	// on from where it stands, where that is on the way
	const bool on_the_way = at_.base == to.base && at_.base &&
			(at_.step < to.step ? at_.pieces.empty() : at_.step == to.step && at_.pieces.size() <= to.pieces.size() && std::equal(at_.pieces.begin(), at_.pieces.end(), to.pieces.begin()));
	if (!on_the_way) {
		// a screen of its own, new: one that was used keeps what a resume point does not hold (its hand, an open menu)
		const Base &base = *to.base;
		std::string why;
		again_ = fresh_ ? fresh_() : nullptr;
		// (Stage 1155) its lab unchecked: each step it plays again was checked as the playing screen first played it, and a
		// lab's state is the same checked or not (D1); the checks were a quarter of a replayed step (extraction's walk)
		std::unique_ptr<Lab> lab = base.lab ? base.lab->copy() : nullptr;
		if (lab) {
			lab->set_unchecked(true);
		}
		if (!again_ || !lab || !again_->resume(std::move(lab), base.screen, why) || !again_->set_frame_debt(base.debt, why)) {
			why_ = why_.empty() ? (why.empty() ? "no place to stand at" : why) : why_;
			at_ = Place{};
			return false;
		}
		again_->set_booknotes_state(base.booknotes); // (Stage 783: before its pointer, which keeps a panel open only if it is)
		adown_ = false;
		amods_ = base.mods;
		ax_ = base.x;
		ay_ = base.y;
		if (base.pointed) {
			again_->pointer(base.x, base.y, false, base.mods);
		}
		at_ = Place{ to.base, 0, {} };
	}
	while (at_.step < to.step) {
		const int64_t ticks = to.base->steps[at_.step].ticks;
		// (Stage 837) a step whose own input acts (a click that pours) had its time told after it, and here it is not given yet:
		// the step after it says whether it did the same
		if (at_.pieces.empty() && at_.step > 0 && !to.base->steps[at_.step].acts && ticks >= 0 && again_->lab().ticks() != ticks && why_.empty()) {
			for (size_t k = at_.step > 6 ? at_.step - 6 : 0; k < std::min(to.base->steps.size(), at_.step + 3); ++k) { // DBG1933
				const Step &q = to.base->steps[k];
				std::string t;
				for (const Input &in : q.inputs) {
					t += std::string(" ") + in.kind;
					for (const double v : in.values) {
						t += "," + std::to_string(v);
					}
				}
				fprintf(stderr, "DBG1933 step %zu%s ticks %lld s %.6f acts %d given %zu%s\n", k, k == at_.step ? "*" : "", static_cast<long long>(q.ticks), q.seconds, q.acts ? 1 : 0, to.base->given, t.c_str());
			} // DBG1933
			why_ = "played again, the screen stood at another time than the first had (" + std::to_string(again_->lab().ticks()) + " ticks for " + std::to_string(ticks) + ")";
		}
		piece(1.0);
		++replayed_;
	}
	for (size_t k = at_.pieces.size(); k < to.pieces.size(); ++k) {
		piece(to.pieces[k]);
	}
	return true;
}

bool SmoothScreen::back(int id) {
	const Mark &mark = marks_.at(id);
	lost_ = false;
	if (mark.frames == frames_) {
		now_ = &playing_; // (where the playing screen stands: nothing is placed)
		return true;
	}
	if (place(mark.place)) {
		now_ = again_.get();
		return true;
	}
	// nowhere to stand: the playing screen is shown, and is not played on until the walk comes back to it
	now_ = &playing_;
	lost_ = true;
	return false;
}

void SmoothScreen::drop(int mark) {
	marks_.erase(mark);
}

void SmoothScreen::frame(double seconds) {
	if (lost_) {
		return;
	}
	if (now_ == &playing_) {
		told();
		base_->steps.back().seconds = seconds;
		open_ = false;
		playing_.frame(seconds);
		++frames_;
		return;
	}
	if (!again_ || !at_.base || at_.step >= at_.base->steps.size()) {
		why_ = why_.empty() ? "a frame asked of a screen that stands nowhere" : why_;
		return;
	}
	// a piece of the frame it stands in: as long a share of it
	const double whole = at_.base->steps[at_.step].seconds, from = at_.pieces.empty() ? 0.0 : at_.pieces.back();
	const double to = whole > 0.0 ? from + seconds / whole : 1.0;
	piece(to > 1.0 - 1.0e-9 ? 1.0 : to);
}

double SmoothScreen::least_s() const {
	// a tick of the lab's clock at the screen's speed; of the screen's own, where the lab's runs no faster
	return 1.0 / (chem::TICKS_PER_SECOND * std::max(1.0, now_->speed()));
}

// (of the playing screen's frame to come: what it was given before it, but a pointer that only moved)
bool SmoothScreen::hand_acts() {
	if (now_ != &playing_) {
		return false;
	}
	told();
	return base_->steps.back().acts;
}

const OpticsScene &SmoothScreen::scene() {
	if (Ui *half = now_->side_screen(half_); half != nullptr) {
		halved_ = true;
		return half->optics();
	}
	return now_->optics();
}

std::vector<std::string> SmoothScreen::things() {
	// (Stage 1684) two replays side by side have a lab each; a pair's halves are faces of this screen and have none: the
	// ideal lab is made from this one's items and given its every command, so this lab's items and the ideal's are both read
	Ui *half = now_->side_by_side() != nullptr ? now_->side_screen(half_) : nullptr;
	const LabView shown = (half != nullptr ? *half : *now_).lab().view();
	std::vector<std::string> ids;
	for (const ItemView &v : shown.items) {
		ids.push_back(v.id);
	}
	if (shown.ideal) {
		for (const ItemView &v : shown.ideal->items) {
			if (std::find(ids.begin(), ids.end(), v.id) == ids.end()) {
				ids.push_back(v.id);
			}
		}
	}
	return ids;
}

double SmoothScreen::lab_s() const {
	return static_cast<double>(now_->lab().ticks()) / chem::TICKS_PER_SECOND;
}

} // namespace lab
