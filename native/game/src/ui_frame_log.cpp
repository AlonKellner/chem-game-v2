// (Stage 1653, docs/TDD_1653_FRAME_LOG.md) the screen's frame-time overlay: the host's frames into lab/frame_log.hpp's ring,
// and a corner of the screen that shows their statistics while it is on (off, it adds nothing to the draw list).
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

bool Ui::write_frame_log(std::string &path, std::string &why, bool only_if_used) {
	if (impl_->frame_log_dir.empty() || (only_if_used && !impl_->frame_log_used)) {
		why = "no file asked for";
		return false;
	}
	return impl_->frame_log.write(impl_->frame_log_dir, impl_->frame_log_stamp, path, why);
}

auto Ui::Impl::paint_frame_log() -> void {
	if (!frame_log_on) {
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
	if (!frame_log_said.empty()) { // where the last file went (F4), or why not
		text(c.x + 10, y, frame_log_said.size() > 52 ? frame_log_said.substr(0, frame_log_said.find(": ") + 2) + "..." + frame_log_said.substr(frame_log_said.size() - 42) : frame_log_said, INK, 14);
	}
}

} // namespace lab
