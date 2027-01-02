// (Stage 1653, docs/TDD_1653_FRAME_LOG.md) the screen's frame-time overlay: the host's frames into lab/frame_log.hpp's ring,
// and a corner of the screen that shows their statistics while it is on (off, it adds nothing to the draw list).
#include "lab/text_metrics.hpp"
#include "lab/ui.hpp"
#include "ui_impl.hpp"

namespace lab {

void Ui::frame_note(const FrameSample &sample) {
	impl_->frame_log.record(sample);
}

void Ui::set_frame_log_dir(const std::string &dir, const std::string &stamp) {
	impl_->frame_log_dir = dir;
	impl_->frame_log_stamp = stamp;
}

bool Ui::frame_log_shown() const {
	return impl_->frame_log_on;
}

const FrameLog &Ui::frame_log() const {
	return impl_->frame_log;
}

// every write is a new file, <stamp>_<n>.json (n the save's number): one the user may have sent is never written over; the
// exit's (only_if_used) only where the overlay was on and frames came since the last
bool Ui::write_frame_log(std::string &path, std::string &why, bool only_if_used) {
	Impl &m = *impl_;
	if (m.frame_log_dir.empty()) {
		why = "no file asked for";
		return false;
	}
	if (only_if_used && (!m.frame_log_used || m.frame_log.total() == m.frame_log_saved_total)) {
		why = "nothing new to write";
		return false;
	}
	const bool ok = m.frame_log.write(m.frame_log_dir, m.frame_log_stamp + "_" + std::to_string(m.frame_log_saves + 1), path, why);
	if (ok) {
		++m.frame_log_saves;
		m.frame_log_saved_total = m.frame_log.total();
	}
	m.frame_log_said = ok ? "saved: " + path : "not saved: " + why;
	m.frame_log_said_s = 3.0;
	return ok;
}

// the last write's words, a long path cut to its tail (its file's name stays whole). (Stage 1870) Cut by its width on the
// screen, the corner's box less its margins: by a count of letters a long folder ran off the screen's edge
auto Ui::Impl::said_line() const -> std::string {
	const std::string &w = frame_log_said;
	const auto fits = [](const std::string &line) {
		return typeset::width(line, 14.0f, typeset::Face::Regular) <= frame_log_card().w - 20.0f;
	};
	if (fits(w)) {
		return w;
	}
	const std::string head = w.substr(0, w.find(": ") + 2) + "...";
	size_t kept = w.size() - std::min(w.size(), head.size());
	while (kept > 1 && !fits(head + typeset::end_of(w, kept))) {
		--kept;
	}
	return head + typeset::end_of(w, kept);
}

auto Ui::Impl::paint_frame_log() -> void {
	const bool said = !frame_log_said.empty() && frame_log_said_s > 0.0;
	if (!frame_log_on && !said) {
		return;
	}
	if (!frame_log_on) { // off: only what the last write said, for 3 s
		const Rect n{ 1490, 1040, 426, 36 };
		rect_fill(n, rgba(0, 0, 0, 200));
		outline(n, GRID, 1);
		text(n.x + 10, n.y + 24, said_line(), INK, 14);
		return;
	}
	const Rect c = frame_log_card();
	rect_fill(c, rgba(0, 0, 0, 200));
	outline(c, GRID, 1);
	float y = c.y + 24;
	for (const std::string &line : frame_log.overlay_lines()) {
		text(c.x + 10, y, line, INK, 16);
		y += 24;
	}
	if (!frame_log_said.empty()) { // where the last file went, or why not
		text(c.x + 10, y, said_line(), INK, 14);
	}
}

} // namespace lab
