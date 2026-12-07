// The lab report's document and its writers (Stage 205, GAME_SPEC §13.9, docs/TDD_205_LAB_REPORT.md §2.1)
#include "lab/report_doc.hpp"
#include "chem/math.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string_view>

namespace lab::doc {

namespace {

std::string printed(const char *format, double value) {
	char buffer[64];
	std::snprintf(buffer, sizeof buffer, format, value);
	return buffer;
}

std::string printed(const char *format, int digits, double value) {
	char buffer[64];
	std::snprintf(buffer, sizeof buffer, format, digits, value);
	return buffer;
}

// the plot's SVG without its XML declaration: a figure inline in an HTML page
std::string inline_svg(const exports::Plot &plot) {
	std::string svg = exports::plot_svg(plot);
	if (svg.rfind("<?xml", 0) == 0) {
		svg.erase(0, svg.find('\n') + 1);
	}
	return svg;
}


// ---- Markdown (GitHub's)
std::string md_escape(std::string_view s, bool in_table) {
	std::string out;
	for (const char c : s) {
		if (c == '\\' || c == '`' || c == '*' || c == '_' || c == '[' || c == ']' || c == '<' || c == '>' || (in_table && c == '|')) {
			out += '\\';
		}
		out += c == '\n' ? ' ' : c;
	}
	return out;
}

std::string md_runs(const Runs &runs, bool in_table) {
	std::string out;
	for (const Run &r : runs) {
		switch (r.kind) {
		case Run::Text:
			out += md_escape(r.text, in_table);
			break;
		case Run::Emph:
			out += "*" + md_escape(r.text, in_table) + "*";
			break;
		case Run::Name:
			out += r.text.find('`') == std::string::npos && !(in_table && r.text.find('|') != std::string::npos) ? "`" + r.text + "`" : md_escape(r.text, in_table);
			break;
		case Run::Value:
			out += md_escape(quantity_text(r.q), in_table);
			break;
		}
	}
	return out;
}

// ---- HTML
std::string html_escape(std::string_view s) {
	std::string out;
	for (const char c : s) {
		switch (c) {
		case '&': out += "&amp;"; break;
		case '<': out += "&lt;"; break;
		case '>': out += "&gt;"; break;
		case '"': out += "&quot;"; break;
		default: out += c;
		}
	}
	return out;
}

std::string html_runs(const Runs &runs) {
	std::string out;
	for (const Run &r : runs) {
		switch (r.kind) {
		case Run::Text: out += html_escape(r.text); break;
		case Run::Emph: out += "<em>" + html_escape(r.text) + "</em>"; break;
		case Run::Name: out += "<code>" + html_escape(r.text) + "</code>"; break;
		case Run::Value: out += "<span class=\"q\">" + html_escape(quantity_text(r.q)) + "</span>"; break;
		}
	}
	return out;
}

// ---- LaTeX
// what pdfLaTeX's utf8 input does not set by itself: written as LaTeX (others are left as they are, for a Unicode
// engine)
struct Mapped {
	std::string_view utf8, latex;
};
constexpr Mapped LATEX_MAPPED[] = {
	{ "°", "\\textdegree{}" }, { "±", "\\ensuremath{\\pm}" }, { "×", "\\ensuremath{\\times}" }, { "·", "\\ensuremath{\\cdot}" }, { "−", "\\ensuremath{-}" }, { "–", "--" }, { "—", "---" },
	{ "→", "\\ensuremath{\\rightarrow}" }, { "⇌", "\\ensuremath{\\rightleftharpoons}" }, { "≈", "\\ensuremath{\\approx}" }, { "≤", "\\ensuremath{\\leq}" }, { "≥", "\\ensuremath{\\geq}" },
	{ "µ", "\\ensuremath{\\mu}" }, { "μ", "\\ensuremath{\\mu}" }, { "Δ", "\\ensuremath{\\Delta}" }, { "α", "\\ensuremath{\\alpha}" }, { "β", "\\ensuremath{\\beta}" }, { "γ", "\\ensuremath{\\gamma}" },
	{ "λ", "\\ensuremath{\\lambda}" }, { "ν", "\\ensuremath{\\nu}" }, { "π", "\\ensuremath{\\pi}" }, { "ρ", "\\ensuremath{\\rho}" }, { "σ", "\\ensuremath{\\sigma}" }, { "Ω", "\\ensuremath{\\Omega}" },
	{ "²", "\\textsuperscript{2}" }, { "³", "\\textsuperscript{3}" }, { "⁺", "\\textsuperscript{+}" }, { "⁻", "\\textsuperscript{\\ensuremath{-}}" }, { "¹", "\\textsuperscript{1}" },
	{ "₀", "\\textsubscript{0}" }, { "₁", "\\textsubscript{1}" }, { "₂", "\\textsubscript{2}" }, { "₃", "\\textsubscript{3}" }, { "₄", "\\textsubscript{4}" }, { "₅", "\\textsubscript{5}" },
	{ "₆", "\\textsubscript{6}" }, { "₇", "\\textsubscript{7}" }, { "₈", "\\textsubscript{8}" }, { "₉", "\\textsubscript{9}" },
};

std::string tex_escape(std::string_view s) {
	std::string out;
	for (size_t i = 0; i < s.size();) {
		const unsigned char c = static_cast<unsigned char>(s[i]);
		if (c >= 0x80) {
			bool mapped = false;
			for (const Mapped &m : LATEX_MAPPED) {
				if (s.substr(i, m.utf8.size()) == m.utf8) {
					out += m.latex;
					i += m.utf8.size();
					mapped = true;
					break;
				}
			}
			if (!mapped) {
				out += s[i++];
			}
			continue;
		}
		switch (c) {
		case '\\': out += "\\textbackslash{}"; break;
		case '{': out += "\\{"; break;
		case '}': out += "\\}"; break;
		case '$': out += "\\$"; break;
		case '&': out += "\\&"; break;
		case '#': out += "\\#"; break;
		case '%': out += "\\%"; break;
		case '_': out += "\\_"; break;
		case '~': out += "\\textasciitilde{}"; break;
		case '^': out += "\\textasciicircum{}"; break;
		case '\n': out += ' '; break;
		default: out += static_cast<char>(c);
		}
		++i;
	}
	return out;
}

std::string tex_quantity(const Quantity &q) {
	std::string out;
	if (!std::isnan(q.u) && q.u > 0.0 && std::isfinite(q.value)) {
		const auto [v, u] = rounded(q.value, q.u);
		out = "\\num{" + v + " \\pm " + u + "}";
	} else if (!q.shown.empty()) {
		out = tex_escape(q.shown);
	} else if (std::isfinite(q.value)) {
		out = "\\num{" + printed("%.6g", q.value) + "}";
	} else {
		out = "---";
	}
	return q.unit.empty() ? out : out + "~" + tex_escape(q.unit);
}

std::string tex_runs(const Runs &runs) {
	std::string out;
	for (const Run &r : runs) {
		switch (r.kind) {
		case Run::Text: out += tex_escape(r.text); break;
		case Run::Emph: out += "\\emph{" + tex_escape(r.text) + "}"; break;
		case Run::Name: out += "\\texttt{" + tex_escape(r.text) + "}"; break;
		case Run::Value: out += tex_quantity(r.q); break;
		}
	}
	return out;
}

std::string columns(const Table &t) {
	std::string spec;
	for (size_t c = 0; c < t.header.size(); ++c) {
		const char a = c < t.align.size() ? t.align[c] : 'l';
		spec += a == 'r' || a == 'c' ? a : 'l';
	}
	return spec;
}

} // namespace

std::pair<std::string, std::string> rounded(double value, double u) {
	if (!(u > 0.0) || !std::isfinite(u) || !std::isfinite(value)) {
		return { printed("%.6g", value), {} };
	}
	// two significant figures of the uncertainty: its place, and the value to it
	const int place = static_cast<int>(std::floor(chem::portable::log10(u))) - 1;
	if (place < 0) {
		const int decimals = std::min(-place, 15);
		return { printed("%.*f", decimals, value), printed("%.*f", decimals, u) };
	}
	const double unit = chem::portable::pow(10.0, place);
	return { printed("%.0f", std::round(value / unit) * unit), printed("%.0f", std::round(u / unit) * unit) };
}

std::string quantity_text(const Quantity &q) {
	std::string out;
	if (!std::isnan(q.u) && q.u > 0.0 && std::isfinite(q.value)) {
		const auto [v, u] = rounded(q.value, q.u);
		out = v + " ± " + u;
	} else if (!q.shown.empty()) {
		out = q.shown;
	} else if (std::isfinite(q.value)) {
		out = printed("%.6g", q.value);
	} else {
		out = "—";
	}
	return q.unit.empty() ? out : out + " " + q.unit;
}

std::string markdown(const Document &d) {
	std::string s = "# " + md_escape(d.title, false) + "\n";
	for (const Block &b : d.blocks) {
		s += "\n";
		if (const auto *h = std::get_if<Heading>(&b)) {
			s += std::string(static_cast<size_t>(std::clamp(h->level, 1, 3)) + 1, '#') + " " + md_escape(h->text, false) + "\n";
		} else if (const auto *p = std::get_if<Paragraph>(&b)) {
			s += md_runs(p->runs, false) + "\n";
		} else if (const auto *l = std::get_if<List>(&b)) {
			int n = 1;
			for (const Runs &item : l->items) {
				s += (l->ordered ? std::to_string(n++) + ". " : std::string("- ")) + md_runs(item, false) + "\n";
			}
		} else if (const auto *t = std::get_if<Table>(&b)) {
			if (!t->caption.empty()) {
				s += "**" + md_escape(t->caption, false) + "**\n\n";
			}
			s += "|";
			for (const std::string &column : t->header) {
				s += " " + md_escape(column, true) + " |";
			}
			s += "\n|";
			for (size_t c = 0; c < t->header.size(); ++c) {
				const char a = c < t->align.size() ? t->align[c] : 'l';
				s += a == 'r' ? " ---: |" : a == 'c' ? " :---: |" : " --- |";
			}
			s += "\n";
			for (const std::vector<Runs> &row : t->rows) {
				s += "|";
				for (size_t c = 0; c < t->header.size(); ++c) {
					s += " " + (c < row.size() ? md_runs(row[c], true) : std::string()) + " |";
				}
				s += "\n";
			}
		} else if (const auto *f = std::get_if<Figure>(&b)) {
			s += "![" + md_escape(f->caption, false) + "](" + f->file + ")\n\n*" + md_escape(f->caption, false) + "*";
			const std::string eq = fit_equation(f->plot);
			s += eq.empty() ? std::string("\n") : " (" + md_escape(eq, false) + ")\n";
		}
	}
	return s;
}

std::string html(const Document &d) {
	std::string s = "<!DOCTYPE html>\n<html lang=\"en\">\n<head>\n<meta charset=\"utf-8\"/>\n<title>" + html_escape(d.title) + "</title>\n";
	s += "<style>\nbody { font-family: Georgia, 'Times New Roman', serif; max-width: 52em; margin: 2em auto; padding: 0 1em; line-height: 1.45; color: #111; }\n"
		 "h1, h2, h3, h4 { font-family: Helvetica, Arial, sans-serif; }\ntable { border-collapse: collapse; margin: 0.5em 0 1.5em; }\n"
		 "caption { caption-side: top; text-align: left; font-weight: bold; padding-bottom: 0.3em; }\nth { border-bottom: 2px solid #333; text-align: left; padding: 0.25em 0.6em; }\n"
		 "td { border-bottom: 1px solid #ccc; padding: 0.25em 0.6em; }\ntd.r, th.r { text-align: right; }\ntd.c, th.c { text-align: center; }\n"
		 "figure { margin: 1em 0; }\nfigcaption { font-style: italic; }\nsvg { max-width: 100%; height: auto; }\n.q { white-space: nowrap; }\n"
		 "@media print { body { margin: 0; max-width: none; } }\n</style>\n</head>\n<body>\n";
	s += "<h1>" + html_escape(d.title) + "</h1>\n";
	for (const Block &b : d.blocks) {
		if (const auto *h = std::get_if<Heading>(&b)) {
			const std::string tag = "h" + std::to_string(std::clamp(h->level, 1, 3) + 1);
			s += "<" + tag + ">" + html_escape(h->text) + "</" + tag + ">\n";
		} else if (const auto *p = std::get_if<Paragraph>(&b)) {
			s += "<p>" + html_runs(p->runs) + "</p>\n";
		} else if (const auto *l = std::get_if<List>(&b)) {
			const std::string tag = l->ordered ? "ol" : "ul";
			s += "<" + tag + ">\n";
			for (const Runs &item : l->items) {
				s += "<li>" + html_runs(item) + "</li>\n";
			}
			s += "</" + tag + ">\n";
		} else if (const auto *t = std::get_if<Table>(&b)) {
			s += "<table>\n";
			if (!t->caption.empty()) {
				s += "<caption>" + html_escape(t->caption) + "</caption>\n";
			}
			const auto cls = [&](size_t c) {
				const char a = c < t->align.size() ? t->align[c] : 'l';
				return a == 'r' ? std::string(" class=\"r\"") : a == 'c' ? std::string(" class=\"c\"") : std::string();
			};
			s += "<thead><tr>";
			for (size_t c = 0; c < t->header.size(); ++c) {
				s += "<th" + cls(c) + ">" + html_escape(t->header[c]) + "</th>";
			}
			s += "</tr></thead>\n<tbody>\n";
			for (const std::vector<Runs> &row : t->rows) {
				s += "<tr>";
				for (size_t c = 0; c < t->header.size(); ++c) {
					s += "<td" + cls(c) + ">" + (c < row.size() ? html_runs(row[c]) : std::string()) + "</td>";
				}
				s += "</tr>\n";
			}
			s += "</tbody>\n</table>\n";
		} else if (const auto *f = std::get_if<Figure>(&b)) {
			const std::string eq = fit_equation(f->plot);
			s += "<figure>\n" + inline_svg(f->plot) + "<figcaption>" + html_escape(f->caption) + (eq.empty() ? std::string() : " (" + html_escape(eq) + ")") + "</figcaption>\n</figure>\n";
		}
	}
	return s + "</body>\n</html>\n";
}

std::string latex(const Document &d) {
	std::string s = "% A lab report written by the game (chem-game-v2, Stage 205). pdfLaTeX, XeLaTeX or LuaLaTeX.\n"
					"\\documentclass[11pt]{article}\n\\usepackage[utf8]{inputenc}\n\\usepackage[T1]{fontenc}\n\\usepackage{lmodern}\n\\usepackage{textcomp}\n"
					"\\usepackage[margin=2.5cm]{geometry}\n\\usepackage{booktabs}\n\\usepackage{longtable}\n\\usepackage{caption}\n\\usepackage{siunitx}\n\\usepackage{pgfplots}\n"
					"\\pgfplotsset{compat=1.16}\n\\setlength{\\parindent}{0pt}\n\\setlength{\\parskip}{0.5em}\n\n\\begin{document}\n\n";
	s += "{\\LARGE\\bfseries " + tex_escape(d.title) + "\\par}\n";
	for (const Block &b : d.blocks) {
		s += "\n";
		if (const auto *h = std::get_if<Heading>(&b)) {
			static constexpr const char *LEVELS[] = { "\\section*{", "\\subsection*{", "\\subsubsection*{" };
			s += std::string(LEVELS[std::clamp(h->level, 1, 3) - 1]) + tex_escape(h->text) + "}\n";
		} else if (const auto *p = std::get_if<Paragraph>(&b)) {
			s += tex_runs(p->runs) + "\n";
		} else if (const auto *l = std::get_if<List>(&b)) {
			const std::string env = l->ordered ? "enumerate" : "itemize";
			s += "\\begin{" + env + "}\n";
			for (const Runs &item : l->items) {
				s += "\\item " + tex_runs(item) + "\n";
			}
			s += "\\end{" + env + "}\n";
		} else if (const auto *t = std::get_if<Table>(&b)) {
			s += "\\begin{longtable}{" + columns(*t) + "}\n";
			if (!t->caption.empty()) {
				s += "\\caption*{\\textbf{" + tex_escape(t->caption) + "}}\\\\\n";
			}
			s += "\\toprule\n";
			for (size_t c = 0; c < t->header.size(); ++c) {
				s += (c > 0 ? " & " : "") + tex_escape(t->header[c]);
			}
			s += " \\\\\n\\midrule\n\\endhead\n";
			for (const std::vector<Runs> &row : t->rows) {
				for (size_t c = 0; c < t->header.size(); ++c) {
					s += (c > 0 ? " & " : "") + (c < row.size() ? tex_runs(row[c]) : std::string());
				}
				s += " \\\\\n";
			}
			s += "\\bottomrule\n\\end{longtable}\n";
		} else if (const auto *f = std::get_if<Figure>(&b)) {
			const exports::Plot &plot = f->plot;
			s += "\\begin{figure}[htbp]\n\\centering\n\\begin{tikzpicture}\n\\begin{axis}[width=0.85\\linewidth, height=0.55\\linewidth, grid=major, xlabel={" + tex_escape(plot.x_label) +
					"}, ylabel={" + tex_escape(plot.y_label) + "}, scaled ticks=true]\n";
			s += "\\addplot[only marks, mark=*, mark size=1.5pt, blue] coordinates {";
			double lo = 0.0, hi = 0.0;
			for (size_t i = 0; i < plot.points.size(); ++i) {
				const auto &[x, y] = plot.points[i];
				lo = i == 0 ? x : std::min(lo, x);
				hi = i == 0 ? x : std::max(hi, x);
				s += (i % 6 == 0 ? "\n  " : " ") + std::string("(") + exports::number(x) + ", " + exports::number(y) + ")";
			}
			s += "\n};\n";
			if (plot.fit && plot.line.ok && hi > lo) {
				s += "\\addplot[red, thick, domain=" + exports::number(lo) + ":" + exports::number(hi) + ", samples=2] {" + exports::number(plot.line.slope) + " * x + (" +
						exports::number(plot.line.intercept) + ")};\n";
			}
			const std::string eq = fit_equation(plot);
			s += "\\end{axis}\n\\end{tikzpicture}\n\\caption*{" + tex_escape(f->caption) + (eq.empty() ? std::string() : " (" + tex_escape(eq) + ")") + "}\n\\end{figure}\n";
		}
	}
	return s + "\n\\end{document}\n";
}

// (Stage 206: the Word writer's too) the fitted line as a caption gives it
std::string fit_equation(const exports::Plot &p) {
	const auto printed_ = [](const char *format, double value) {
		char buffer[64];
		std::snprintf(buffer, sizeof buffer, format, value);
		return std::string(buffer);
	};
	if (!p.fit || !p.line.ok) {
		return {};
	}
	return "y = " + printed_("%.6g", p.line.slope) + " x " + (p.line.intercept < 0.0 ? "− " : "+ ") + printed_("%.6g", std::fabs(p.line.intercept)) + ", R² = " + printed_("%.5f", p.line.r2) +
			", n = " + std::to_string(p.line.n);
}

} // namespace lab::doc
