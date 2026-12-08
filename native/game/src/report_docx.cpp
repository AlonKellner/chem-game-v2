// The lab report as a Word document (Stage 206, GAME_SPEC §13.9, docs/TDD_206_WORD.md): Office Open XML, transitional
// (ECMA-376 5th ed., Part 1, what Word writes; Part 2, the package). Each figure is Word's own scatter chart drawn from
// its data, the data a workbook embedded beside it. No time in it: the same document gives the same bytes.
#include "lab/report_doc.hpp"
#include "lab/zip.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string_view>

namespace lab::doc {

namespace {

// ---- the parts' namespaces and types
constexpr const char *W = "http://schemas.openxmlformats.org/wordprocessingml/2006/main";
constexpr const char *R = "http://schemas.openxmlformats.org/officeDocument/2006/relationships";
constexpr const char *PR = "http://schemas.openxmlformats.org/package/2006/relationships";
constexpr const char *CT = "http://schemas.openxmlformats.org/package/2006/content-types";
constexpr const char *REL = "http://schemas.openxmlformats.org/officeDocument/2006/relationships/";
constexpr const char *DECL = "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n";

// XML's text: & < > " escaped, a character XML 1.0 does not allow left out
std::string x(std::string_view s) {
	std::string out;
	out.reserve(s.size());
	for (const char c : s) {
		const unsigned char u = static_cast<unsigned char>(c);
		if (c == '&') {
			out += "&amp;";
		} else if (c == '<') {
			out += "&lt;";
		} else if (c == '>') {
			out += "&gt;";
		} else if (c == '"') {
			out += "&quot;";
		} else if (u >= 0x20 || c == '\t') {
			out += c;
		} else if (c == '\n' || c == '\r') {
			out += ' ';
		}
	}
	return out;
}

std::string number(double v) {
	char buffer[40];
	std::snprintf(buffer, sizeof buffer, "%.17g", v);
	return buffer;
}

// ---- the body's pieces
std::string run(std::string_view text, std::string_view properties = {}) {
	return "<w:r>" + (properties.empty() ? std::string() : "<w:rPr>" + std::string(properties) + "</w:rPr>") + "<w:t xml:space=\"preserve\">" + x(text) + "</w:t></w:r>";
}

// a quantity's spaces no-break: "25.034 ± 0.058 mL" kept on one line
std::string unbroken(std::string s) {
	for (size_t k = s.find(' '); k != std::string::npos; k = s.find(' ', k + 2)) {
		s.replace(k, 1, " ");
	}
	return s;
}

std::string runs(const Runs &rs) {
	std::string out;
	for (const Run &r : rs) {
		switch (r.kind) {
		case Run::Text:
			out += run(r.text);
			break;
		case Run::Emph:
			out += run(r.text, "<w:i/><w:iCs/>");
			break;
		case Run::Name:
			out += run(r.text, "<w:rStyle w:val=\"Code\"/>");
			break;
		case Run::Value:
			out += run(unbroken(quantity_text(r.q)));
			break;
		}
	}
	return out;
}

// a paragraph; its properties in the schema's order (pStyle, keepNext, numPr, spacing, jc)
std::string paragraph(std::string_view style, std::string_view inner, bool keep_next = false, std::string_view numbering = {}, std::string_view jc = {}) {
	std::string p = "<w:p><w:pPr>";
	if (!style.empty()) {
		p += "<w:pStyle w:val=\"" + std::string(style) + "\"/>";
	}
	if (keep_next) {
		p += "<w:keepNext/>";
	}
	p += numbering;
	if (!jc.empty()) {
		p += "<w:jc w:val=\"" + std::string(jc) + "\"/>";
	}
	return p + "</w:pPr>" + std::string(inner) + "</w:p>";
}

constexpr int TEXT_WIDTH = 9070; // A4's 11906 twips less 2.5 cm a side (1418)

std::string table(const Table &t) {
	std::string out;
	if (!t.caption.empty()) {
		out += paragraph("Caption", run(t.caption), true);
	}
	const size_t n = std::max<size_t>(1, t.header.size());
	const int column = TEXT_WIDTH / static_cast<int>(n);
	out += "<w:tbl><w:tblPr><w:tblStyle w:val=\"LabTable\"/><w:tblW w:w=\"5000\" w:type=\"pct\"/><w:tblLook w:val=\"0020\" w:firstRow=\"1\" w:lastRow=\"0\" w:firstColumn=\"0\" "
		   "w:lastColumn=\"0\" w:noHBand=\"1\" w:noVBand=\"1\"/></w:tblPr><w:tblGrid>";
	for (size_t k = 0; k < n; ++k) {
		out += "<w:gridCol w:w=\"" + std::to_string(column) + "\"/>";
	}
	out += "</w:tblGrid>";
	const auto align = [&](size_t k) -> std::string_view {
		const char a = k < t.align.size() ? t.align[k] : 'l';
		return a == 'r' ? "right" : a == 'c' ? "center" : "left";
	};
	const auto cell = [&](size_t k, const std::string &inner) {
		return "<w:tc><w:tcPr><w:tcW w:w=\"" + std::to_string(column) + "\" w:type=\"dxa\"/></w:tcPr>" + paragraph("TableText", inner, false, {}, align(k)) + "</w:tc>";
	};
	out += "<w:tr><w:trPr><w:tblHeader/></w:trPr>";
	for (size_t k = 0; k < t.header.size(); ++k) {
		out += cell(k, run(t.header[k]));
	}
	out += "</w:tr>";
	for (const std::vector<Runs> &row : t.rows) {
		out += "<w:tr><w:trPr><w:cantSplit/></w:trPr>";
		for (size_t k = 0; k < n; ++k) {
			out += cell(k, k < row.size() ? runs(row[k]) : std::string());
		}
		out += "</w:tr>";
	}
	return out + "</w:tbl>" + paragraph({}, {}); // (a table is followed by a paragraph: two tables would join)
}

// ---- a figure: Word's scatter chart, its data cached and in its workbook
constexpr long FIGURE_CX = 5760000, FIGURE_CY = 3600000; // 16 by 10 cm, in EMUs

// the fit's two ends, at the least and the greatest x
std::vector<std::pair<double, double>> fit_ends(const exports::Plot &p) {
	if (!p.fit || !p.line.ok || p.points.empty()) {
		return {};
	}
	double lo = p.points.front().first, hi = lo;
	for (const auto &[px, py] : p.points) {
		lo = std::min(lo, px);
		hi = std::max(hi, px);
	}
	return { { lo, p.line.slope * lo + p.line.intercept }, { hi, p.line.slope * hi + p.line.intercept } };
}

std::string cache(const std::vector<std::pair<double, double>> &points, bool ys, const std::string &ref) {
	std::string out = "<c:numRef><c:f>" + x(ref) + "</c:f><c:numCache><c:formatCode>General</c:formatCode><c:ptCount val=\"" + std::to_string(points.size()) + "\"/>";
	for (size_t k = 0; k < points.size(); ++k) {
		out += "<c:pt idx=\"" + std::to_string(k) + "\"><c:v>" + number(ys ? points[k].second : points[k].first) + "</c:v></c:pt>";
	}
	return out + "</c:numCache></c:numRef>";
}

std::string series(int index, const std::string &name, const std::string &name_cell, const std::vector<std::pair<double, double>> &points, int first_row, bool line) {
	const std::string last = std::to_string(first_row + static_cast<int>(points.size()) - 1), first = std::to_string(first_row);
	const std::string xs = "Sheet1!$" + std::string(line ? "C" : "A") + "$" + first + ":$" + (line ? "C" : "A") + "$" + last;
	const std::string ys = "Sheet1!$" + std::string(line ? "D" : "B") + "$" + first + ":$" + (line ? "D" : "B") + "$" + last;
	std::string s = "<c:ser><c:idx val=\"" + std::to_string(index) + "\"/><c:order val=\"" + std::to_string(index) + "\"/><c:tx><c:strRef><c:f>" + x(name_cell) +
			"</c:f><c:strCache><c:ptCount val=\"1\"/><c:pt idx=\"0\"><c:v>" + x(name) + "</c:v></c:pt></c:strCache></c:strRef></c:tx>";
	if (line) {
		s += "<c:spPr><a:ln w=\"19050\"><a:solidFill><a:srgbClr val=\"C0504D\"/></a:solidFill></a:ln></c:spPr><c:marker><c:symbol val=\"none\"/></c:marker>";
	} else {
		s += "<c:spPr><a:ln w=\"19050\"><a:noFill/></a:ln></c:spPr><c:marker><c:symbol val=\"circle\"/><c:size val=\"6\"/><c:spPr><a:solidFill><a:srgbClr val=\"1F4E79\"/></a:solidFill>"
			 "<a:ln><a:noFill/></a:ln></c:spPr></c:marker>";
	}
	s += "<c:xVal>" + cache(points, false, xs) + "</c:xVal><c:yVal>" + cache(points, true, ys) + "</c:yVal><c:smooth val=\"0\"/></c:ser>";
	return s;
}

std::string axis(int id, int crosses, const char *position, const std::string &title, bool grid) {
	std::string a = "<c:valAx><c:axId val=\"" + std::to_string(id) + "\"/><c:scaling><c:orientation val=\"minMax\"/></c:scaling><c:delete val=\"0\"/><c:axPos val=\"" + position + "\"/>";
	if (grid) {
		a += "<c:majorGridlines><c:spPr><a:ln w=\"6350\"><a:solidFill><a:srgbClr val=\"D9D9D9\"/></a:solidFill></a:ln></c:spPr></c:majorGridlines>";
	}
	a += "<c:title><c:tx><c:rich><a:bodyPr" + std::string(position[0] == 'l' ? " rot=\"-5400000\" vert=\"horz\"" : "") + "/><a:p><a:pPr><a:defRPr sz=\"1000\" b=\"0\"/></a:pPr><a:r><a:rPr lang=\"en-GB\" sz=\"1000\" b=\"0\"/><a:t>" +
		 x(title) + "</a:t></a:r></a:p></c:rich></c:tx><c:overlay val=\"0\"/></c:title>";
	a += "<c:numFmt formatCode=\"General\" sourceLinked=\"1\"/><c:majorTickMark val=\"out\"/><c:minorTickMark val=\"none\"/><c:tickLblPos val=\"low\"/>"
		 "<c:spPr><a:ln w=\"9525\"><a:solidFill><a:srgbClr val=\"808080\"/></a:solidFill></a:ln></c:spPr><c:txPr><a:bodyPr/><a:p><a:pPr><a:defRPr sz=\"900\"/></a:pPr><a:endParaRPr lang=\"en-GB\"/></a:p></c:txPr>"
		 "<c:crossAx val=\"" +
		 std::to_string(crosses) + "\"/><c:crosses val=\"autoZero\"/><c:crossBetween val=\"midCat\"/></c:valAx>";
	return a;
}

std::string chart_xml(const exports::Plot &p, int k) {
	const std::vector<std::pair<double, double>> ends = fit_ends(p);
	std::string c = std::string(DECL) +
			"<c:chartSpace xmlns:c=\"http://schemas.openxmlformats.org/drawingml/2006/chart\" xmlns:a=\"http://schemas.openxmlformats.org/drawingml/2006/main\" xmlns:r=\"" + R +
			"\"><c:date1904 val=\"0\"/><c:lang val=\"en-GB\"/><c:roundedCorners val=\"0\"/><c:chart><c:autoTitleDeleted val=\"1\"/><c:plotArea><c:layout/><c:scatterChart>"
			"<c:scatterStyle val=\"lineMarker\"/><c:varyColors val=\"0\"/>";
	c += series(0, "measured", "Sheet1!$B$1", p.points, 2, false);
	if (!ends.empty()) {
		c += series(1, "fit", "Sheet1!$D$1", ends, 2, true);
	}
	const int ax = 500000 + 2 * k, ay = ax + 1;
	c += "<c:axId val=\"" + std::to_string(ax) + "\"/><c:axId val=\"" + std::to_string(ay) + "\"/></c:scatterChart>";
	c += axis(ax, ay, "b", p.x_label, false) + axis(ay, ax, "l", p.y_label, true);
	c += "<c:spPr><a:noFill/><a:ln><a:noFill/></a:ln></c:spPr></c:plotArea>";
	if (!ends.empty()) {
		c += "<c:legend><c:legendPos val=\"t\"/><c:overlay val=\"0\"/></c:legend>";
	}
	c += "<c:plotVisOnly val=\"1\"/><c:dispBlanksAs val=\"gap\"/></c:chart><c:spPr><a:solidFill><a:srgbClr val=\"FFFFFF\"/></a:solidFill><a:ln><a:noFill/></a:ln></c:spPr>"
		 "<c:externalData r:id=\"rId1\"><c:autoUpdate val=\"0\"/></c:externalData></c:chartSpace>";
	return c;
}

std::string figure(const Figure &f, int k) {
	const std::string id = std::to_string(k);
	const std::string drawing = "<w:r><w:drawing><wp:inline distT=\"0\" distB=\"0\" distL=\"0\" distR=\"0\"><wp:extent cx=\"" + std::to_string(FIGURE_CX) + "\" cy=\"" + std::to_string(FIGURE_CY) +
			"\"/><wp:effectExtent l=\"0\" t=\"0\" r=\"0\" b=\"0\"/><wp:docPr id=\"" + id + "\" name=\"Chart " + id + "\" descr=\"" + x(f.caption) +
			"\"/><wp:cNvGraphicFramePr/><a:graphic xmlns:a=\"http://schemas.openxmlformats.org/drawingml/2006/main\"><a:graphicData uri=\"http://schemas.openxmlformats.org/drawingml/2006/chart\">"
			"<c:chart xmlns:c=\"http://schemas.openxmlformats.org/drawingml/2006/chart\" r:id=\"rIdChart" +
			id + "\"/></a:graphicData></a:graphic></wp:inline></w:drawing></w:r>";
	const std::string eq = fit_equation(f.plot);
	return paragraph("Figure", drawing, true, {}, "center") + paragraph("Caption", run("Figure " + id + ": " + f.caption + (eq.empty() ? std::string() : " (" + eq + ")")), false, {}, "center");
}

// ---- the parts that are the same for every document
std::string styles() {
	const auto heading = [](int level, int size, bool page_colour) {
		const std::string l = std::to_string(level);
		return "<w:style w:type=\"paragraph\" w:styleId=\"Heading" + l + "\"><w:name w:val=\"heading " + l +
			   "\"/><w:basedOn w:val=\"Normal\"/><w:next w:val=\"Normal\"/><w:uiPriority w:val=\"9\"/><w:qFormat/><w:pPr><w:keepNext/><w:keepLines/><w:spacing w:before=\"" +
			   std::string(level == 1 ? "360" : "240") + "\" w:after=\"80\"/><w:outlineLvl w:val=\"" + std::to_string(level - 1) +
			   "\"/></w:pPr><w:rPr><w:rFonts w:asciiTheme=\"majorHAnsi\" w:hAnsiTheme=\"majorHAnsi\"/><w:b/><w:bCs/>" +
			   (page_colour ? "<w:color w:val=\"1F4E79\"/>" : "") + "<w:sz w:val=\"" + std::to_string(size) + "\"/><w:szCs w:val=\"" + std::to_string(size) + "\"/></w:rPr></w:style>";
	};
	return std::string(DECL) + "<w:styles xmlns:w=\"" + W +
		   "\"><w:docDefaults><w:rPrDefault><w:rPr><w:rFonts w:asciiTheme=\"minorHAnsi\" w:hAnsiTheme=\"minorHAnsi\" w:eastAsiaTheme=\"minorHAnsi\" w:cstheme=\"minorBidi\"/>"
		   "<w:sz w:val=\"22\"/><w:szCs w:val=\"22\"/><w:lang w:val=\"en-GB\" w:eastAsia=\"en-US\" w:bidi=\"ar-SA\"/></w:rPr></w:rPrDefault><w:pPrDefault><w:pPr>"
		   "<w:spacing w:after=\"120\" w:line=\"264\" w:lineRule=\"auto\"/></w:pPr></w:pPrDefault></w:docDefaults>"
		   "<w:style w:type=\"paragraph\" w:default=\"1\" w:styleId=\"Normal\"><w:name w:val=\"Normal\"/><w:qFormat/></w:style>"
		   "<w:style w:type=\"character\" w:default=\"1\" w:styleId=\"DefaultParagraphFont\"><w:name w:val=\"Default Paragraph Font\"/><w:uiPriority w:val=\"1\"/><w:semiHidden/>"
		   "<w:unhideWhenUsed/></w:style>"
		   "<w:style w:type=\"table\" w:default=\"1\" w:styleId=\"TableNormal\"><w:name w:val=\"Normal Table\"/><w:uiPriority w:val=\"99\"/><w:semiHidden/><w:unhideWhenUsed/>"
		   "<w:tblPr><w:tblInd w:w=\"0\" w:type=\"dxa\"/><w:tblCellMar><w:top w:w=\"0\" w:type=\"dxa\"/><w:left w:w=\"108\" w:type=\"dxa\"/><w:bottom w:w=\"0\" w:type=\"dxa\"/>"
		   "<w:right w:w=\"108\" w:type=\"dxa\"/></w:tblCellMar></w:tblPr></w:style>"
		   "<w:style w:type=\"numbering\" w:default=\"1\" w:styleId=\"NoList\"><w:name w:val=\"No List\"/><w:uiPriority w:val=\"99\"/><w:semiHidden/><w:unhideWhenUsed/></w:style>"
		   "<w:style w:type=\"paragraph\" w:styleId=\"Title\"><w:name w:val=\"Title\"/><w:basedOn w:val=\"Normal\"/><w:next w:val=\"Normal\"/><w:uiPriority w:val=\"10\"/><w:qFormat/>"
		   "<w:pPr><w:spacing w:after=\"240\"/></w:pPr><w:rPr><w:rFonts w:asciiTheme=\"majorHAnsi\" w:hAnsiTheme=\"majorHAnsi\"/><w:color w:val=\"1F4E79\"/><w:sz w:val=\"48\"/>"
		   "<w:szCs w:val=\"48\"/></w:rPr></w:style>" +
		   heading(1, 30, true) + heading(2, 26, true) + heading(3, 23, false) +
		   "<w:style w:type=\"paragraph\" w:styleId=\"Caption\"><w:name w:val=\"caption\"/><w:basedOn w:val=\"Normal\"/><w:next w:val=\"Normal\"/><w:uiPriority w:val=\"35\"/>"
		   "<w:unhideWhenUsed/><w:qFormat/><w:pPr><w:spacing w:before=\"120\" w:after=\"120\"/></w:pPr><w:rPr><w:i/><w:iCs/><w:color w:val=\"404040\"/><w:sz w:val=\"20\"/><w:szCs w:val=\"20\"/>"
		   "</w:rPr></w:style>"
		   "<w:style w:type=\"paragraph\" w:styleId=\"Figure\"><w:name w:val=\"Figure\"/><w:basedOn w:val=\"Normal\"/><w:next w:val=\"Caption\"/><w:pPr><w:spacing w:before=\"120\" w:after=\"0\"/>"
		   "</w:pPr></w:style>"
		   "<w:style w:type=\"paragraph\" w:styleId=\"ListParagraph\"><w:name w:val=\"List Paragraph\"/><w:basedOn w:val=\"Normal\"/><w:uiPriority w:val=\"34\"/><w:qFormat/>"
		   "<w:pPr><w:spacing w:after=\"60\"/><w:ind w:left=\"720\"/><w:contextualSpacing/></w:pPr></w:style>"
		   "<w:style w:type=\"paragraph\" w:styleId=\"TableText\"><w:name w:val=\"Table Text\"/><w:basedOn w:val=\"Normal\"/><w:pPr><w:spacing w:before=\"40\" w:after=\"40\" w:line=\"240\" "
		   "w:lineRule=\"auto\"/></w:pPr><w:rPr><w:sz w:val=\"20\"/><w:szCs w:val=\"20\"/></w:rPr></w:style>"
		   "<w:style w:type=\"character\" w:styleId=\"Code\"><w:name w:val=\"Code\"/><w:basedOn w:val=\"DefaultParagraphFont\"/><w:rPr><w:rFonts w:ascii=\"Consolas\" w:hAnsi=\"Consolas\" "
		   "w:cs=\"Courier New\"/><w:sz w:val=\"20\"/><w:szCs w:val=\"20\"/></w:rPr></w:style>"
		   // booktabs' look: a heavier rule above and below, a light one under the header, no verticals
		   "<w:style w:type=\"table\" w:styleId=\"LabTable\"><w:name w:val=\"Lab Table\"/><w:basedOn w:val=\"TableNormal\"/><w:uiPriority w:val=\"59\"/><w:tblPr><w:tblBorders>"
		   "<w:top w:val=\"single\" w:sz=\"8\" w:space=\"0\" w:color=\"000000\"/><w:bottom w:val=\"single\" w:sz=\"8\" w:space=\"0\" w:color=\"000000\"/></w:tblBorders></w:tblPr>"
		   "<w:tblStylePr w:type=\"firstRow\"><w:rPr><w:b/><w:bCs/></w:rPr><w:tcPr><w:tcBorders><w:bottom w:val=\"single\" w:sz=\"4\" w:space=\"0\" w:color=\"000000\"/></w:tcBorders>"
		   "</w:tcPr></w:tblStylePr></w:style></w:styles>";
}

// a decimal list and a bulleted one; each ordered list of the document its own instance, from 1
std::string numbering(int ordered_lists) {
	const auto level = [](bool decimal) {
		return std::string("<w:lvl w:ilvl=\"0\"><w:start w:val=\"1\"/><w:numFmt w:val=\"") + (decimal ? "decimal" : "bullet") + "\"/><w:lvlText w:val=\"" + (decimal ? "%1." : "•") +
			   "\"/><w:lvlJc w:val=\"left\"/><w:pPr><w:ind w:left=\"720\" w:hanging=\"360\"/></w:pPr></w:lvl>";
	};
	std::string n = std::string(DECL) + "<w:numbering xmlns:w=\"" + W + "\"><w:abstractNum w:abstractNumId=\"0\"><w:multiLevelType w:val=\"singleLevel\"/>" + level(true) +
			"</w:abstractNum><w:abstractNum w:abstractNumId=\"1\"><w:multiLevelType w:val=\"singleLevel\"/>" + level(false) + "</w:abstractNum>";
	n += "<w:num w:numId=\"1\"><w:abstractNumId w:val=\"1\"/></w:num>"; // the bullets
	for (int k = 0; k < ordered_lists; ++k) {
		n += "<w:num w:numId=\"" + std::to_string(k + 2) + "\"><w:abstractNumId w:val=\"0\"/><w:lvlOverride w:ilvl=\"0\"><w:startOverride w:val=\"1\"/></w:lvlOverride></w:num>";
	}
	return n + "</w:numbering>";
}

std::string relationships(const std::vector<std::pair<std::string, std::string>> &rels) { // (type, target), Ids rId1...
	std::string r = std::string(DECL) + "<Relationships xmlns=\"" + PR + "\">";
	for (size_t k = 0; k < rels.size(); ++k) {
		r += "<Relationship Id=\"" + (rels[k].first.rfind("chart:", 0) == 0 ? "rIdChart" + rels[k].first.substr(6) : "rId" + std::to_string(k + 1)) + "\" Type=\"" + REL +
			 (rels[k].first.rfind("chart:", 0) == 0 ? std::string("chart") : rels[k].first) + "\" Target=\"" + rels[k].second + "\"/>";
	}
	return r + "</Relationships>";
}

std::string package_rels(const char *main_type, const char *main_target) {
	return std::string(DECL) + "<Relationships xmlns=\"" + PR + "\"><Relationship Id=\"rId1\" Type=\"" + REL + main_type + "\" Target=\"" + main_target +
		   "\"/><Relationship Id=\"rId2\" Type=\"http://schemas.openxmlformats.org/package/2006/relationships/metadata/core-properties\" Target=\"docProps/core.xml\"/>"
		   "<Relationship Id=\"rId3\" Type=\"" +
		   REL + "extended-properties\" Target=\"docProps/app.xml\"/></Relationships>";
}

std::string core(const std::string &title) {
	return std::string(DECL) +
		   "<cp:coreProperties xmlns:cp=\"http://schemas.openxmlformats.org/package/2006/metadata/core-properties\" xmlns:dc=\"http://purl.org/dc/elements/1.1/\" "
		   "xmlns:dcterms=\"http://purl.org/dc/terms/\" xmlns:dcmitype=\"http://purl.org/dc/dcmitype/\" xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\"><dc:title>" +
		   x(title) + "</dc:title><dc:description>Written by chem-game-v2 from what was done</dc:description></cp:coreProperties>";
}

std::string app(const char *application) {
	return std::string(DECL) + "<Properties xmlns=\"http://schemas.openxmlformats.org/officeDocument/2006/extended-properties\"><Application>" + application + "</Application></Properties>";
}

} // namespace

// ---- a plot's workbook: one sheet, x and y with the axes' labels as headers, the fit's two ends beside them
std::string xlsx_of(const exports::Plot &p) {
	const std::vector<std::pair<double, double>> ends = fit_ends(p);
	const auto label = [](const std::string &ref, const std::string &text) {
		return "<c r=\"" + ref + "\" t=\"inlineStr\"><is><t>" + x(text) + "</t></is></c>";
	};
	const auto num = [](const std::string &ref, double v) { return "<c r=\"" + ref + "\"><v>" + number(v) + "</v></c>"; };
	std::string sheet = std::string(DECL) + "<worksheet xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/2006/main\"><sheetData>";
	sheet += "<row r=\"1\">" + label("A1", p.x_label) + label("B1", "measured") + (ends.empty() ? std::string() : label("C1", p.x_label) + label("D1", "fit")) + "</row>";
	const size_t rows = std::max(p.points.size(), ends.size());
	for (size_t k = 0; k < rows; ++k) {
		const std::string r = std::to_string(k + 2);
		sheet += "<row r=\"" + r + "\">";
		if (k < p.points.size()) {
			sheet += num("A" + r, p.points[k].first) + num("B" + r, p.points[k].second);
		}
		if (k < ends.size()) {
			sheet += num("C" + r, ends[k].first) + num("D" + r, ends[k].second);
		}
		sheet += "</row>";
	}
	sheet += "</sheetData></worksheet>";
	const std::string sheet_type = "application/vnd.openxmlformats-officedocument.spreadsheetml.worksheet+xml";
	return zip::stored({
			{ "[Content_Types].xml", std::string(DECL) + "<Types xmlns=\"" + CT +
											 "\"><Default Extension=\"rels\" ContentType=\"application/vnd.openxmlformats-package.relationships+xml\"/>"
											 "<Default Extension=\"xml\" ContentType=\"application/xml\"/>"
											 "<Override PartName=\"/xl/workbook.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.spreadsheetml.sheet.main+xml\"/>"
											 "<Override PartName=\"/xl/worksheets/sheet1.xml\" ContentType=\"" +
											 sheet_type +
											 "\"/><Override PartName=\"/docProps/core.xml\" ContentType=\"application/vnd.openxmlformats-package.core-properties+xml\"/>"
											 "<Override PartName=\"/docProps/app.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.extended-properties+xml\"/></Types>" },
			{ "_rels/.rels", package_rels("officeDocument", "xl/workbook.xml") },
			{ "docProps/core.xml", core(p.y_label + " against " + p.x_label) },
			{ "docProps/app.xml", app("chem-game-v2") },
			{ "xl/workbook.xml", std::string(DECL) + "<workbook xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/2006/main\" xmlns:r=\"" + R +
										 "\"><sheets><sheet name=\"Sheet1\" sheetId=\"1\" r:id=\"rId1\"/></sheets></workbook>" },
			{ "xl/_rels/workbook.xml.rels", relationships({ { "worksheet", "worksheets/sheet1.xml" } }) },
			{ "xl/worksheets/sheet1.xml", sheet },
	});
}

std::string written(const Document &d, std::string_view format) {
	return format == "docx" ? docx(d) : format == "html" ? html(d) : format == "md" ? markdown(d) : format == "tex" ? latex(d) : std::string();
}

// ---- the document
std::string docx(const Document &d) {
	int ordered = 0, figures = 0;
	std::string body = paragraph("Title", run(d.title));
	std::vector<std::pair<std::string, std::string>> charts; // (its chart's xml, its workbook)
	for (const Block &b : d.blocks) {
		if (const auto *h = std::get_if<Heading>(&b)) {
			body += paragraph("Heading" + std::to_string(std::clamp(h->level, 1, 3)), run(h->text), true);
		} else if (const auto *p = std::get_if<Paragraph>(&b)) {
			body += paragraph({}, runs(p->runs));
		} else if (const auto *l = std::get_if<List>(&b)) {
			const int id = l->ordered ? 2 + ordered++ : 1;
			const std::string numbered = "<w:numPr><w:ilvl w:val=\"0\"/><w:numId w:val=\"" + std::to_string(id) + "\"/></w:numPr>";
			for (const Runs &item : l->items) {
				body += paragraph("ListParagraph", runs(item), false, numbered);
			}
		} else if (const auto *t = std::get_if<Table>(&b)) {
			body += table(*t);
		} else if (const auto *f = std::get_if<Figure>(&b)) {
			++figures;
			body += figure(*f, figures);
			charts.emplace_back(chart_xml(f->plot, figures), xlsx_of(f->plot));
		}
	}
	const std::string document = std::string(DECL) + "<w:document xmlns:w=\"" + W + "\" xmlns:r=\"" + R +
			"\" xmlns:wp=\"http://schemas.openxmlformats.org/drawingml/2006/wordprocessingDrawing\"><w:body>" + body +
			"<w:sectPr><w:pgSz w:w=\"11906\" w:h=\"16838\"/><w:pgMar w:top=\"1418\" w:right=\"1418\" w:bottom=\"1418\" w:left=\"1418\" w:header=\"709\" w:footer=\"709\" w:gutter=\"0\"/>"
			"</w:sectPr></w:body></w:document>";

	std::vector<std::pair<std::string, std::string>> rels{ { "styles", "styles.xml" }, { "numbering", "numbering.xml" } };
	std::string types = std::string(DECL) + "<Types xmlns=\"" + CT +
			"\"><Default Extension=\"rels\" ContentType=\"application/vnd.openxmlformats-package.relationships+xml\"/><Default Extension=\"xml\" ContentType=\"application/xml\"/>"
			"<Default Extension=\"xlsx\" ContentType=\"application/vnd.openxmlformats-officedocument.spreadsheetml.sheet\"/>"
			"<Override PartName=\"/word/document.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.wordprocessingml.document.main+xml\"/>"
			"<Override PartName=\"/word/styles.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.wordprocessingml.styles+xml\"/>"
			"<Override PartName=\"/word/numbering.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.wordprocessingml.numbering+xml\"/>"
			"<Override PartName=\"/docProps/core.xml\" ContentType=\"application/vnd.openxmlformats-package.core-properties+xml\"/>"
			"<Override PartName=\"/docProps/app.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.extended-properties+xml\"/>";
	std::vector<zip::Entry> chart_entries;
	for (size_t k = 0; k < charts.size(); ++k) {
		const std::string n = std::to_string(k + 1);
		rels.emplace_back("chart:" + n, "charts/chart" + n + ".xml");
		types += "<Override PartName=\"/word/charts/chart" + n + ".xml\" ContentType=\"application/vnd.openxmlformats-officedocument.drawingml.chart+xml\"/>";
		chart_entries.push_back({ "word/charts/chart" + n + ".xml", charts[k].first });
		chart_entries.push_back({ "word/charts/_rels/chart" + n + ".xml.rels",
				std::string(DECL) + "<Relationships xmlns=\"" + PR + "\"><Relationship Id=\"rId1\" Type=\"" + REL + "package\" Target=\"../embeddings/Microsoft_Excel_Worksheet" + n + ".xlsx\"/></Relationships>" });
		chart_entries.push_back({ "word/embeddings/Microsoft_Excel_Worksheet" + n + ".xlsx", charts[k].second });
	}
	types += "</Types>";
	std::vector<zip::Entry> entries{
		{ "[Content_Types].xml", types },
		{ "_rels/.rels", package_rels("officeDocument", "word/document.xml") },
		{ "docProps/core.xml", core(d.title) },
		{ "docProps/app.xml", app("chem-game-v2") },
		{ "word/document.xml", document },
		{ "word/styles.xml", styles() },
		{ "word/numbering.xml", numbering(ordered) },
		{ "word/_rels/document.xml.rels", relationships(rels) },
	};
	entries.insert(entries.end(), chart_entries.begin(), chart_entries.end());
	return zip::stored(entries);
}

} // namespace lab::doc
// (Stage 305's probe: a change to one lab source; removed by the next commit)
