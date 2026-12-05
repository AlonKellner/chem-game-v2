#pragma once

// (Stage 205; Stage 206: the Word writer's too) A document holding every special each format has, in every place a
// document puts text: A1's sample
#include "lab/report_doc.hpp"

#include <cmath>
#include <string>

namespace doc_check {

// every special each format has, in every place a document puts text
inline const std::string NASTY = "A & B % 50_x | y < z > \"q\" #1 ~ ^ \\ {x} $5 * [l] `c`";

inline lab::doc::Document nasty_document() {
	using namespace lab::doc;
	Document d;
	d.title = "Title: " + NASTY;
	d.blocks.push_back(Heading{ 1, "Heading " + NASTY });
	d.blocks.push_back(Paragraph{ { text("Text " + NASTY + " "), emph("emph " + NASTY), text(" "), name("flask_1"), text(" at "), value({ 21.4371, 0.0577, "°C", {} }) } });
	d.blocks.push_back(List{ true, { { text("CO₂ ⇌ H₂CO₃, Δ = 5 µm, 10⁻³ " + NASTY) }, { value({ 0.1, std::nan(""), "M", "0.100" }) } } });
	Table t;
	t.caption = "Data " + NASTY;
	t.header = { "label " + NASTY, "value", "unit" };
	t.align = "lrl";
	t.rows.push_back({ { text("cell " + NASTY) }, { value({ 25.03412, 0.0577, "mL", {} }) }, { text("mL") } });
	t.rows.push_back({ { text("a | b") }, { value({ 1234.0, 123.0, "g", {} }) } }); // (a row short of a cell)
	d.blocks.push_back(t);
	Figure f;
	f.caption = "Figure " + NASTY;
	f.file = "plot.svg";
	f.plot.x_label = "time & (s)";
	f.plot.y_label = "ln conc_x (M)";
	f.plot.points = { { 0.0, 1.0 }, { 10.0, 0.5 }, { 20.0, -0.1 }, { 30.0, -0.6 } };
	f.plot.fit = true;
	f.plot.line = { true, 4, -0.0533, 0.99, 0.998 };
	d.blocks.push_back(f);
	return d;
}


} // namespace doc_check
