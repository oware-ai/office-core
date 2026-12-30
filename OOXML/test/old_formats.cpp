/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// .doc, .ppt and .xls files keep their content when they become .docx, .pptx and .xlsx.
// Fixtures: ExampleFiles/old_formats/old_formats.py and quick_saved.py.

#include "common.h"

#include <gtest/gtest.h>

#include <string>
#include <utility>
#include <vector>

namespace
{
	// Converts a fixture and reads a part of the result
	void ReadConverted(const std::wstring& name, const std::wstring& extension, const std::wstring& part, std::string& xml)
	{
		const std::wstring work = GetWorkDir();
		const std::wstring result = work + FILE_SEPARATOR_STR L"result." + extension;
		const std::wstring dir = work + FILE_SEPARATOR_STR L"result";

		std::string error;
		ASSERT_TRUE(ConvertTo(L"ExampleFiles" FILE_SEPARATOR_STR L"old_formats" FILE_SEPARATOR_STR + name, result, work, error)) << error;
		ASSERT_TRUE(Unpack(result, dir, error)) << error;
		xml = ReadFileBytes(dir + FILE_SEPARATOR_STR + part);
		ASSERT_FALSE(xml.empty());
	}
}

TEST(OldFormats, TableInTheLastCellOfTheText)
{
	std::string xml;
	ASSERT_NO_FATAL_FAILURE(ReadConverted(L"nested_table.doc", L"docx", L"word" FILE_SEPARATOR_STR L"document.xml", xml));

	EXPECT_EQ(Count(xml, "<w:tbl>"), 2u) << xml;
	EXPECT_EQ(Count(xml, "<w:tr>") + Count(xml, "<w:tr "), 3u) << xml;
	for (const char* text : {"Before", "Outer 1", "Inner 1", "Inner 2", "Inner 3", "Inner 4", "Outer 2"})
		EXPECT_EQ(Count(xml, text), 1u) << text << "\n" << xml;
}

TEST(OldFormats, TextBesideAShape)
{
	std::string xml;
	ASSERT_NO_FATAL_FAILURE(ReadConverted(L"wrap_side.doc", L"docx", L"word" FILE_SEPARATOR_STR L"document.xml", xml));
	EXPECT_NE(xml.find("side=\"right\""), std::string::npos) << xml;
	EXPECT_EQ(Count(xml, "In the box"), 1u) << xml;

	// Also for a VML shape in a .docx file
	const std::wstring work = GetWorkDir();
	const std::wstring vml = work + FILE_SEPARATOR_STR L"vml.docx";
	const std::wstring bin = work + FILE_SEPARATOR_STR L"Editor.bin";
	const std::wstring saved = work + FILE_SEPARATOR_STR L"saved.docx";
	std::string error;
	ASSERT_TRUE(ConvertTo(L"ExampleFiles" FILE_SEPARATOR_STR L"old_formats" FILE_SEPARATOR_STR L"wrap_side.doc", vml, work, error)) << error;
	ASSERT_TRUE(ConvertTo(vml, bin, work, error)) << error;
	ASSERT_TRUE(ConvertTo(bin, saved, work, error)) << error;
	ASSERT_TRUE(Unpack(saved, work + FILE_SEPARATOR_STR L"saved", error)) << error;
	xml = ReadFileBytes(work + FILE_SEPARATOR_STR L"saved" FILE_SEPARATOR_STR L"word" FILE_SEPARATOR_STR L"document.xml");
	EXPECT_NE(xml.find("wrapText=\"right\""), std::string::npos) << xml;
}

// The characters between the start and the end of a bookmark, without the XML
static std::string TextOfBookmark(const std::string& xml, const std::string& name)
{
	const size_t nameAt = xml.find("w:name=\"" + name + "\"");
	if (std::string::npos == nameAt)
		return "no start";
	const size_t start = xml.rfind('<', nameAt), startEnd = xml.find('>', nameAt) + 1;
	const std::string id = XmlAttribute(xml, "w:id", start);
	size_t end = startEnd;
	do
		end = xml.find("<w:bookmarkEnd", end + 1);
	while (std::string::npos != end && XmlAttribute(xml, "w:id", end) != id);
	if (std::string::npos == end)
		return "no end";

	std::string text;
	bool tag = false;
	for (size_t i = startEnd; i < end; ++i)
	{
		if ('<' == xml[i])
			tag = true;
		if (!tag)
			text += xml[i];
		if ('>' == xml[i])
			tag = false;
	}
	return text;
}

TEST(OldFormats, BookmarksKeepTheirText)
{
	std::string xml;
	ASSERT_NO_FATAL_FAILURE(ReadConverted(L"bookmarks.doc", L"docx", L"word" FILE_SEPARATOR_STR L"document.xml", xml));
	EXPECT_EQ(TextOfBookmark(xml, "Outer"), "One two three fourFive six seven");
	EXPECT_EQ(TextOfBookmark(xml, "First"), "two three ");
	EXPECT_EQ(TextOfBookmark(xml, "Second"), "three four");
	EXPECT_EQ(TextOfBookmark(xml, "Short"), "six");
	EXPECT_EQ(TextOfBookmark(xml, "Last"), "Nine");
	EXPECT_EQ(Count(xml, "<w:bookmarkEnd "), Count(xml, "<w:bookmarkStart "));
}

TEST(OldFormats, TrackedChangesAndNotes)
{
	std::string xml;
	ASSERT_NO_FATAL_FAILURE(ReadConverted(L"bookmarks.doc", L"docx", L"word" FILE_SEPARATOR_STR L"document.xml", xml));
	const size_t change = xml.find("<w:ins ");
	ASSERT_NE(change, std::string::npos) << xml;
	EXPECT_EQ(XmlAttribute(xml, "w:date", change), "2026-09-09T09:09:00Z");
	EXPECT_NE(XmlAttribute(xml, "w:id", change), "");

	ASSERT_NO_FATAL_FAILURE(ReadConverted(L"bookmarks.doc", L"docx", L"word" FILE_SEPARATOR_STR L"settings.xml", xml));
	EXPECT_NE(xml.find("<w:footnotePr><w:pos w:val=\"pageBottom\"/><w:numFmt w:val=\"lowerRoman\"/><w:numStart w:val=\"3\"/>"), std::string::npos) << xml;
}

TEST(OldFormats, FreeformsOfOtherPrograms)
{
	std::string xml;
	ASSERT_NO_FATAL_FAILURE(ReadConverted(L"freeform.ppt", L"pptx",
		L"ppt" FILE_SEPARATOR_STR L"slides" FILE_SEPARATOR_STR L"slide1.xml", xml));

	EXPECT_EQ(Count(xml, "<a:custGeom>"), 2u) << xml;
	EXPECT_EQ(Count(xml, "Text in a freeform"), 1u) << xml;
	EXPECT_GE(Count(xml, "<a:lnTo>"), 6u) << xml;
}

// The setting of the whole presentation is off, the one of the slide on
TEST(OldFormats, SlideNumberOfOneSlide)
{
	std::string xml;
	ASSERT_NO_FATAL_FAILURE(ReadConverted(L"freeform.ppt", L"pptx",
		L"ppt" FILE_SEPARATOR_STR L"slides" FILE_SEPARATOR_STR L"slide1.xml", xml));

	EXPECT_EQ(Count(xml, "type=\"sldNum\""), 1u) << xml;
	EXPECT_EQ(Count(xml, "type=\"slidenum\""), 1u) << xml;
}

TEST(OldFormats, RulesAroundAnUnknownRecord)
{
	std::string xml;
	ASSERT_NO_FATAL_FAILURE(ReadConverted(L"rules.xls", L"xlsx",
		L"xl" FILE_SEPARATOR_STR L"worksheets" FILE_SEPARATOR_STR L"sheet1.xml", xml));

	EXPECT_NE(xml.find("sqref=\"A1:A3\""), std::string::npos) << xml;
	EXPECT_NE(xml.find("sqref=\"C1:C3\""), std::string::npos) << xml;
	EXPECT_EQ(Count(xml, "<cfRule "), 2u) << xml;
	EXPECT_EQ(Count(xml, "<conditionalFormatting "), 2u) << "none without rules\n" << xml;
}

TEST(OldFormats, CalculatedCells)
{
	std::string xml;
	ASSERT_NO_FATAL_FAILURE(ReadConverted(L"rules.xls", L"xlsx",
		L"xl" FILE_SEPARATOR_STR L"worksheets" FILE_SEPARATOR_STR L"sheet1.xml", xml));

	auto cell = [&](const std::string& name)
	{
		const size_t start = xml.find("<c r=\"" + name + "\"");
		return std::string::npos == start ? std::string() : xml.substr(start, xml.find("</c>", start) - start);
	};
	EXPECT_NE(cell("A5").find("t=\"b\""), std::string::npos) << cell("A5");
	EXPECT_NE(cell("A5").find("<v>1</v>"), std::string::npos) << cell("A5");

	EXPECT_NE(cell("B5").find("ref=\"B5:C5\""), std::string::npos) << cell("B5");
	EXPECT_NE(cell("B5").find("A1:B1*2</f>"), std::string::npos) << cell("B5");
	EXPECT_EQ(cell("C5").find("<f"), std::string::npos) << cell("C5");
	EXPECT_NE(cell("C5").find("<v>2</v>"), std::string::npos) << cell("C5");

	EXPECT_NE(cell("B8").find("t=\"dataTable\""), std::string::npos) << cell("B8");
	EXPECT_NE(cell("B8").find("ref=\"B8:C8\""), std::string::npos) << cell("B8");
	EXPECT_NE(cell("B8").find("r1=\"A1\""), std::string::npos) << cell("B8");
	EXPECT_EQ(cell("C8").find("<f"), std::string::npos) << cell("C8");
}

TEST(OldFormats, HowTextsAreRead)
{
	const std::wstring xl = L"xl" FILE_SEPARATOR_STR;
	std::string texts, styles, sheet;
	ASSERT_NO_FATAL_FAILURE(ReadConverted(L"phonetic.xls", L"xlsx", xl + L"sharedStrings.xml", texts));
	ASSERT_NO_FATAL_FAILURE(ReadConverted(L"phonetic.xls", L"xlsx", xl + L"styles.xml", styles));
	ASSERT_NO_FATAL_FAILURE(ReadConverted(L"phonetic.xls", L"xlsx", xl + L"worksheets" FILE_SEPARATOR_STR L"sheet1.xml", sheet));

	// The font with the number in the first settings from here on
	auto font = [&](const std::string& xml, size_t from)
	{
		const std::string attribute = "<phoneticPr fontId=\"";
		const size_t settings = xml.find(attribute, from);
		if (std::string::npos == settings)
			return std::string("no settings");
		size_t start = styles.find("<fonts");
		for (unsigned long n = std::stoul(xml.substr(settings + attribute.size())) + 1; n > 0 && std::string::npos != start; --n)
			start = styles.find("<font>", start + 1);
		return std::string::npos == start ? std::string("no font") : styles.substr(start, styles.find("</font>", start) - start);
	};
	const size_t second = texts.find("</si>");
	EXPECT_NE(texts.find("<rPh sb=\"0\" eb=\"2\"><t>\u30c8\u30a6\u30ad\u30e7\u30a6</t></rPh><rPh sb=\"2\" eb=\"3\"><t>\u30c8</t></rPh><phoneticPr "), std::string::npos) << texts;
	EXPECT_NE(texts.find(" type=\"Hiragana\" alignment=\"center\"/></si>"), std::string::npos) << texts;
	EXPECT_NE(font(texts, 0).find("\"Verdana\""), std::string::npos) << font(texts, 0);
	EXPECT_NE(texts.find("<rPh sb=\"0\" eb=\"2\"><t>\u30aa\u30aa\u30b5\u30ab</t></rPh><phoneticPr "), std::string::npos) << texts;
	EXPECT_NE(font(texts, second).find("\"Georgia\""), std::string::npos) << font(texts, second);
	EXPECT_EQ(Count(texts, "<phoneticPr "), 2u) << texts;

	// The second character is in the font with the number 1
	const size_t run = texts.find("<r>", texts.find("<r>") + 1);
	ASSERT_NE(run, std::string::npos) << texts;
	EXPECT_NE(texts.substr(run, texts.find("</r>", run) - run).find("\"Georgia\""), std::string::npos) << texts;

	EXPECT_EQ(Count(sheet, " ph=\""), 2u) << sheet;
	EXPECT_NE(font(sheet, 0).find("\"Verdana\""), std::string::npos) << sheet;
	EXPECT_NE(sheet.find(" type=\"noConversion\""), std::string::npos) << sheet;
}

TEST(OldFormats, AxesOfCharts)
{
	std::string xml;
	ASSERT_NO_FATAL_FAILURE(ReadConverted(L"charts.xls", L"xlsx",
		L"xl" FILE_SEPARATOR_STR L"charts" FILE_SEPARATOR_STR L"chart1.xml", xml));

	auto axis = [&](const std::string& name, size_t from)
	{
		const size_t start = xml.find("<c:" + name + ">", from);
		return std::string::npos == start ? std::string() : xml.substr(start, xml.find("</c:" + name + ">", start) - start);
	};
	const std::string first = axis("valAx", 0), last = axis("valAx", xml.rfind("<c:valAx>"));
	ASSERT_NE(first, last) << xml;
	EXPECT_EQ(Count(xml, "<c:crossesAt val=\"5\"/>"), 1u) << xml;
	EXPECT_EQ(Count(first + last, "crossesAt"), 0u) << "The categories cross the values at 5, not the other way around";
	EXPECT_EQ(Count(first, "<c:crosses val=\"autoZero\"/>"), 1u) << first;
	EXPECT_EQ(Count(last, "<c:crosses val=\"max\"/>"), 1u) << "The second axis is on the right\n" << last;
	EXPECT_EQ(Count(xml, "<c:crosses"), 4u) << xml;
	EXPECT_EQ(Count(first, "<c:crossBetween val=\"between\"/>"), 1u) << first;
	EXPECT_EQ(Count(last, "<c:crossBetween val=\"midCat\"/>"), 1u) << "LibreOffice doesn't set fBetween for the second axis\n" << last;
	EXPECT_EQ(Count(first + last, "<c:auto "), 0u) << "Only for categories";
	EXPECT_EQ(Count(xml, "<c:grouping val=\"clustered\"/>"), 1u) << xml;
}

TEST(OldFormats, DeepBarsOnTopOfEachOther)
{
	std::string xml;
	ASSERT_NO_FATAL_FAILURE(ReadConverted(L"charts.xls", L"xlsx",
		L"xl" FILE_SEPARATOR_STR L"charts" FILE_SEPARATOR_STR L"chart2.xml", xml));
	EXPECT_EQ(Count(xml, "<c:bar3DChart>"), 1u) << xml;
	EXPECT_EQ(Count(xml, "<c:grouping val=\"stacked\"/>"), 1u) << xml;
	EXPECT_EQ(Count(xml, "<c:overlap "), 0u) << "Not for 3-D bars\n" << xml;
}

// Word doesn't store margins that have the usual size
TEST(OldFormats, MarginsAndBorders)
{
	std::string xml;
	ASSERT_NO_FATAL_FAILURE(ReadConverted(L"nested_table.doc", L"docx", L"word" FILE_SEPARATOR_STR L"document.xml", xml));

	const std::string margins = xml.substr(xml.find("<w:pgMar "), xml.find("/>", xml.find("<w:pgMar ")) - xml.find("<w:pgMar "));
	for (const char* name : {"w:top", "w:right", "w:bottom", "w:left", "w:header", "w:footer", "w:gutter"})
		EXPECT_NE(XmlAttribute(margins, name), "") << name << "\n" << margins;
	EXPECT_GE(Count(xml, "w:color=\"4f81bd\""), 8u) << xml;
	EXPECT_EQ(Count(xml, "=\"#"), 0u) << "Colors of borders have no #\n" << xml;
	EXPECT_LE(Count(xml, "<w:bidi"), Count(xml, "<w:pPr>") + 1u);
}

// The pieces of the text are in another order than in the file, and have changes of their own
TEST(OldFormats, QuickSavedText)
{
	std::string xml;
	ASSERT_NO_FATAL_FAILURE(ReadConverted(L"quick_saved.doc", L"docx", L"word" FILE_SEPARATOR_STR L"document.xml", xml));

	std::vector<std::string> paragraphs;
	std::string content;
	for (size_t at = xml.find("<w:body>"); at < xml.size(); ++at)
	{
		if ('<' == xml[at])
		{
			if (0 == xml.compare(at, 6, "</w:p>"))
			{
				paragraphs.push_back(content);
				content.clear();
			}
			at = xml.find('>', at);
		}
		else
			content += xml[at];
	}
	const std::vector<std::string> expected = {"Begin moved end of it", "moved end of it", "Changed look", "cell words", "Second cell", "Text at the end"};
	EXPECT_EQ(paragraphs, expected) << xml;
	EXPECT_EQ(Count(xml, "<w:tbl>"), 0u) << xml;

	// The first paragraph has a bold end, the same text in the second one is not bold
	const size_t second = xml.find("</w:p>"), third = xml.find("</w:p>", second + 1), look = xml.find("Changed look");
	ASSERT_NE(look, std::string::npos);
	EXPECT_EQ(Count(xml.substr(0, second), "<w:b/>") + Count(xml.substr(0, second), "<w:b "), 1u) << xml;
	EXPECT_EQ(Count(xml.substr(second, third - second), "<w:b/>") + Count(xml.substr(second, third - second), "<w:b "), 0u) << xml;
	const std::string changed = xml.substr(third, look - third);
	EXPECT_NE(changed.find("<w:jc w:val=\"center\""), std::string::npos) << changed;
	const size_t tab = changed.find("<w:tab ");
	ASSERT_NE(tab, std::string::npos) << changed;
	EXPECT_EQ(XmlAttribute(changed, "w:val", tab), "center");
	EXPECT_EQ(XmlAttribute(changed, "w:pos", tab), "2880");
}

// Merged cells are listed between the cells
TEST(OldFormats, CellsAfterOtherRecords)
{
	std::string xml;
	ASSERT_NO_FATAL_FAILURE(ReadConverted(L"split_cells.xls", L"xlsx", L"xl" FILE_SEPARATOR_STR L"worksheets" FILE_SEPARATOR_STR L"sheet1.xml", xml));
	const std::pair<const char*, const char*> cells[] = {{"F1", "7"}, {"G1", "8"}, {"H1", "9"}, {"I1", "10.5"}, {"J1", "1"}, {"K1", "12"}};
	for (const std::pair<const char*, const char*>& cell : cells)
	{
		const size_t at = xml.find("<c r=\"" + std::string(cell.first) + "\"");
		ASSERT_NE(at, std::string::npos) << cell.first << "\n" << xml;
		EXPECT_EQ(xml.substr(at, xml.find("</c>", at) - at).find("<v>" + std::string(cell.second) + "</v>") != std::string::npos, true) << cell.first << "\n" << xml;
	}
	EXPECT_EQ(Count(xml, "<mergeCell "), 5u) << xml;
}

// Values that other programs write, and the password for changing the file
TEST(OldFormats, OddValues)
{
	const std::wstring xl = L"xl" FILE_SEPARATOR_STR;
	std::string workbook, styles, sheet, link;
	ASSERT_NO_FATAL_FAILURE(ReadConverted(L"odd_values.xls", L"xlsx", xl + L"workbook.xml", workbook));
	ASSERT_NO_FATAL_FAILURE(ReadConverted(L"odd_values.xls", L"xlsx", xl + L"styles.xml", styles));
	ASSERT_NO_FATAL_FAILURE(ReadConverted(L"odd_values.xls", L"xlsx", xl + L"worksheets" FILE_SEPARATOR_STR L"sheet1.xml", sheet));
	ASSERT_NO_FATAL_FAILURE(ReadConverted(L"odd_values.xls", L"xlsx", xl + L"externalLinks" FILE_SEPARATOR_STR L"externalLink1.xml", link));

	EXPECT_NE(workbook.find("<fileSharing readOnlyRecommended=\"1\" userName=\"Test\" reservationPassword=\"CBEB\"/>"), std::string::npos) << workbook;
	EXPECT_NE(sheet.find("firstPageNumber=\"4294967295\" useFirstPageNumber=\"1\""), std::string::npos) << sheet;
	EXPECT_NE(link.find("<sheetName val=\"Odd_x0013_name\"/>"), std::string::npos) << link;
	// 0x22 and 0x12 are the family with the pitch, as Windows has them
	EXPECT_EQ(Count(styles, "<family val=\"2\"/>"), 1u) << styles;
	EXPECT_EQ(Count(styles, "<family val=\"1\"/>"), 1u) << styles;
	EXPECT_EQ(Count(styles, "<family val=\"3\"/>"), 1u) << styles;
	EXPECT_EQ(Count(styles, "<family "), 3u) << styles;
}
