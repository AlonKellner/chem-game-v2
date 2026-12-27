// The frame log (Stage 1653, docs/TDD_1653_FRAME_LOG.md).
#include "lab/frame_log.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>

namespace lab {

void FrameLog::record(const FrameSample &sample) {
	if (ring_.empty()) {
		ring_.resize(CAPACITY);
	}
	ring_[head_] = sample;
	head_ = (head_ + 1) % CAPACITY;
	count_ = std::min(count_ + 1, CAPACITY);
	++total_;
	total_ms_ += sample.ms;
}

std::vector<FrameSample> FrameLog::frames() const {
	std::vector<FrameSample> out;
	out.reserve(count_);
	const size_t first = (head_ + CAPACITY - count_) % CAPACITY;
	for (size_t k = 0; k < count_; ++k) {
		out.push_back(ring_[(first + k) % CAPACITY]);
	}
	return out;
}

double FrameLog::cpu_rate() const {
	const std::vector<FrameSample> f = frames();
	if (f.size() < 2 || f.back().cpu_s < 0.0) {
		return -1.0;
	}
	double ms = 0.0;
	size_t k = f.size() - 1;
	while (k > 0 && ms < 1000.0) { // back over the last second, as far as the frames reach
		ms += f[k].ms;
		--k;
	}
	if (f[k].cpu_s < 0.0 || ms <= 0.0) {
		return -1.0;
	}
	return (f.back().cpu_s - f[k].cpu_s) / (ms / 1000.0);
}

FrameStats FrameLog::stats() const {
	FrameStats s;
	const std::vector<FrameSample> f = frames();
	s.frames = f.size();
	if (f.empty()) {
		return s;
	}
	std::vector<double> ms;
	double sum = 0.0;
	for (const FrameSample &x : f) {
		ms.push_back(x.ms);
		sum += x.ms;
	}
	std::sort(ms.begin(), ms.end());
	const auto rank = [&](double q) { return ms[static_cast<size_t>(std::max(1.0, std::ceil(q * static_cast<double>(ms.size())))) - 1]; };
	s.mean_ms = sum / static_cast<double>(ms.size());
	s.p50_ms = rank(0.5);
	s.p95_ms = rank(0.95);
	s.max_ms = ms.back();
	s.fps = s.mean_ms > 0.0 ? 1000.0 / s.mean_ms : 0.0;
	return s;
}

namespace {

std::string fixed(const char *format, double a) {
	char b[64];
	std::snprintf(b, sizeof b, format, a);
	return b;
}

} // namespace

std::vector<std::string> FrameLog::overlay_lines() const {
	const FrameStats s = stats();
	std::vector<std::string> out;
	out.push_back("frames: " + fixed("%.1f", s.fps) + " fps over " + std::to_string(s.frames));
	out.push_back("ms: mean " + fixed("%.1f", s.mean_ms) + "  p95 " + fixed("%.1f", s.p95_ms) + "  max " + fixed("%.1f", s.max_ms));
	if (s.frames == 0) {
		return out;
	}
	const FrameSample last = frames().back();
	out.push_back("window: " + std::to_string(last.w) + "x" + std::to_string(last.h) + " px, scale " + fixed("%.2f", last.scale));
	out.push_back(last.load >= 0.0 ? "load: " + fixed("%.2f", last.load) : std::string("load: unknown"));
	if (cpu_rate() >= 0.0) { // this process's own CPU, of the last second: of one core
		out.push_back("this game's cpu: " + fixed("%.2f", cpu_rate()) + " of a core");
	}
	return out;
}

std::string FrameLog::to_json(std::string_view stamp) const {
	const std::vector<FrameSample> f = frames();
	const FrameStats s = stats();
	nlohmann::json j;
	j["format"] = "chem-frame-log/1";
	j["stamp"] = std::string(stamp);
	j["frames"] = f.size();
	j["stats"] = { { "mean_ms", s.mean_ms }, { "p50_ms", s.p50_ms }, { "p95_ms", s.p95_ms }, { "max_ms", s.max_ms }, { "fps", s.fps } };
	j["window"] = f.empty() ? nlohmann::json::array({ 0, 0 }) : nlohmann::json::array({ f.back().w, f.back().h });
	j["scale"] = f.empty() ? 1.0 : f.back().scale;
	nlohmann::json per_second = nlohmann::json::array(), samples = nlohmann::json::array();
	double clock = 0.0, next = 0.0; // frame time summed; the next whole second's mark
	for (const FrameSample &x : f) {
		if (clock >= next) {
			per_second.push_back(x.load);
			next += 1000.0;
		}
		clock += x.ms;
		samples.push_back({ { "ms", x.ms }, { "w", x.w }, { "h", x.h }, { "scale", x.scale }, { "load", x.load }, { "cpu_s", x.cpu_s } });
	}
	j["load_per_second"] = per_second;
	j["launch_s"] = launch_s();
	// a second of frame time each: its frames, their ms, the load at its first frame, the CPU this process used in it
	nlohmann::json seconds = nlohmann::json::array();
	double at = 0.0, ref = -1.0, end = -1.0; // ref: the CPU counter before the second's first frame; end: at its last
	size_t bucket = 0;
	int count = 0;
	double ms_sum = 0.0, load_first = -1.0;
	const auto close = [&] {
		if (count > 0) {
			seconds.push_back({ { "frames", count }, { "ms", ms_sum }, { "load", load_first }, { "cpu_s", ref >= 0.0 && end >= 0.0 ? end - ref : -1.0 } });
		}
	};
	for (size_t i = 0; i < f.size(); ++i) {
		const size_t b = static_cast<size_t>(at / 1000.0);
		if (count == 0 || b != bucket) {
			close();
			bucket = b;
			count = 0;
			ms_sum = 0.0;
			load_first = f[i].load;
			ref = i == 0 ? f[i].cpu_s : f[i - 1].cpu_s;
		}
		++count;
		ms_sum += f[i].ms;
		end = f[i].cpu_s;
		at += f[i].ms;
	}
	close();
	j["seconds"] = seconds;
	j["samples"] = samples;
	return j.dump(1);
}

bool FrameLog::write(const std::string &dir, const std::string &stamp, std::string &path, std::string &why) const {
	namespace fs = std::filesystem;
	std::error_code ec;
	fs::create_directories(dir, ec);
	if (ec) {
		why = "cannot make " + dir + ": " + ec.message();
		return false;
	}
	path = (fs::path(dir) / (stamp + ".json")).string();
	std::ofstream file(path, std::ios::binary | std::ios::trunc);
	file << to_json(stamp) << "\n";
	file.flush();
	if (!file) {
		why = "cannot write " + path;
		return false;
	}
	return true;
}

bool FrameLog::parse(std::string_view text, FrameLog &out, std::string &why) {
	const nlohmann::json j = nlohmann::json::parse(text, nullptr, false);
	if (j.is_discarded() || !j.is_object() || j.value("format", "") != "chem-frame-log/1" || !j.contains("samples") || !j.at("samples").is_array()) {
		why = "not a chem-frame-log/1 file";
		return false;
	}
	FrameLog log;
	for (const nlohmann::json &e : j.at("samples")) {
		log.record(FrameSample{ e.value("ms", 0.0), e.value("w", 0), e.value("h", 0), e.value("scale", 1.0), e.value("load", -1.0), e.value("cpu_s", -1.0) });
	}
	out = std::move(log);
	return true;
}

} // namespace lab
