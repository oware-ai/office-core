/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// The formatting of text, paragraphs, tables and sections in a file of the old format, and its tracked changes.
// ExampleFiles/old_formats/kept_formatting.doc was saved by Word, the text of its first list level got a & afterwards.

#include "common.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <initializer_list>
#include <string>
#include <vector>

namespace
{

	std::string KeptPart(const std::string& part)
	{
		// one conversion for all tests
		static const std::wstring dir = []
		{
			const std::wstring work = GetWorkDir();
			const std::wstring result = work + FILE_SEPARATOR_STR L"result.docx";
			std::string error;
			EXPECT_TRUE(ConvertTo(L"ExampleFiles" FILE_SEPARATOR_STR L"old_formats" FILE_SEPARATOR_STR L"kept_formatting.doc", result, work, error)) << error;
			EXPECT_TRUE(Unpack(result, work + FILE_SEPARATOR_STR L"result", error)) << error;
			return work + FILE_SEPARATOR_STR L"result" FILE_SEPARATOR_STR;
		}();
		return ReadFileBytes(dir + std::wstring(part.begin(), part.end()));
	}

	// The last element of this name before the text, up to the text
	std::string Before(const std::string& text, const std::string& element)
	{
		static const std::string xml = KeptPart("word/document.xml");
		const size_t end = xml.find(">" + text + "<");
		if (std::string::npos == end)
			return "";
		const size_t start = std::max(xml.rfind("<" + element + ">", end) + 1, xml.rfind("<" + element + " ", end) + 1);
		return 0 == start ? "" : xml.substr(start - 1, end - start + 1);
	}

	// Whether there is an element with these attributes, in any order
	bool Has(const std::string& xml, const std::string& name, std::initializer_list<const char*> attributes = {})
	{
		for (size_t at = xml.find("<" + name); std::string::npos != at; at = xml.find("<" + name, at + 1))
		{
			const std::string tag = xml.substr(at, xml.find('>', at) - at + 1);
			const char next = tag[name.size() + 1];
			if ((' ' == next || '/' == next || '>' == next) && std::all_of(attributes.begin(), attributes.end(), [&tag](const char* attribute) { return std::string::npos != tag.find(std::string(" w:") + attribute); }))
				return true;
		}
		return false;
	}

	// The element with everything in it
	std::string Whole(const std::string& xml, const std::string& name)
	{
		const size_t start = xml.find("<" + name), end = xml.find("</" + name + ">");
		return std::string::npos == start || std::string::npos == end ? "" : xml.substr(start, end - start);
	}

	const char* const Author = "author=\"Test Author\"";
	const char* const Date = "date=\"2026-03-04T05:06:00Z\"";
}

TEST(OldWordFormatting, Text)
{
	EXPECT_TRUE(Has(Before("Run 2 text", "w:r"), "w:u", { "val=\"single\"", "color=\"FF0000\"" }));
	EXPECT_TRUE(Has(Before("Run 3 text", "w:r"), "w:u", { "val=\"wave\"", "color=\"00B050\"" }));
	EXPECT_TRUE(Has(KeptPart("word/document.xml"), "w:fitText", { "val=\"1500\"" })); // Word splits this text
	EXPECT_TRUE(Has(Before("Run 5 text", "w:r"), "w:eastAsianLayout", { "combine=\"1\"", "combineBrackets=\"round\"" }));
	EXPECT_TRUE(Has(Before("Run 6 text", "w:r"), "w:eastAsianLayout", { "vert=\"1\"", "vertCompress=\"1\"" }));
	const char* const marks[] = { "val=\"dot\"", "val=\"comma\"", "val=\"circle\"", "val=\"underDot\"" };
	for (int i = 0; i < 4; ++i)
		EXPECT_TRUE(Has(Before("Run " + std::to_string(7 + i) + " text", "w:r"), "w:em", { marks[i] })) << i;
}

TEST(OldWordFormatting, LineBreaks)
{
	const std::string xml = KeptPart("word/document.xml");
	for (const char* side : { "left", "right", "all" })
	{
		const size_t start = xml.find(std::string(">Break ") + side + "<");
		ASSERT_NE(start, std::string::npos) << side;
		EXPECT_TRUE(Has(xml.substr(start, xml.find("</w:p>", start) - start), "w:br", { (std::string("clear=\"") + side + "\"").c_str() })) << side;
	}
}

TEST(OldWordFormatting, Paragraphs)
{
	EXPECT_TRUE(Has(Before("Par 0 text", "w:p"), "w:framePr", { "anchorLock=\"1\"" }));
	EXPECT_FALSE(Has(Before("Par 1 text", "w:p"), "w:framePr", { "anchorLock=\"1\"" }));
	EXPECT_TRUE(Has(Before("Par 1 text", "w:p"), "w:textDirection", { "val=\"tbRl\"" }));
	EXPECT_TRUE(Has(Before("Par 2 text", "w:p"), "w:mirrorIndents"));
	EXPECT_TRUE(Has(Before("Par 7 text", "w:p"), "w:snapToGrid"));
	EXPECT_TRUE(Has(Before("Par 11 text", "w:p"), "w:spacing", { "beforeLines=\"50\"", "afterLines=\"100\"" }));
	EXPECT_TRUE(Has(Before("Par 14 text", "w:p"), "w:textboxTightWrap", { "val=\"allLines\"" }));
}

// The current formatting and the one before the change
TEST(OldWordFormatting, TrackedFormatting)
{
	const std::string text = Before("Run 25 text", "w:r"), oldText = Whole(text, "w:rPrChange");
	EXPECT_TRUE(Has(text, "w:rPrChange", { Author, Date })) << text;
	EXPECT_TRUE(Has(oldText, "w:sz", { "val=\"40\"" })) << text;
	EXPECT_TRUE(Has(oldText, "w:i")) << text;
	EXPECT_FALSE(Has(oldText, "w:b")) << text;
	EXPECT_TRUE(Has(text.substr(0, text.find("<w:rPrChange")), "w:b")) << text;
	EXPECT_FALSE(Has(text.substr(0, text.find("<w:rPrChange")), "w:sz", { "val=\"40\"" })) << text;

	const std::string paragraph = Before("Par 16 text", "w:p"), oldParagraph = Whole(paragraph, "w:pPrChange");
	EXPECT_TRUE(Has(paragraph, "w:pPrChange", { Author, Date })) << paragraph;
	EXPECT_TRUE(Has(oldParagraph, "w:ind", { "left=\"720\"" })) << paragraph;
	EXPECT_FALSE(Has(oldParagraph, "w:keepNext")) << paragraph;
	const std::string current = paragraph.substr(0, paragraph.find("<w:pPrChange"));
	EXPECT_TRUE(Has(current, "w:keepNext")) << paragraph;
	EXPECT_TRUE(Has(current, "w:jc", { "val=\"center\"" })) << paragraph;
	EXPECT_FALSE(Has(current, "w:ind", { "left=\"720\"" })) << paragraph;

	const std::string section = Before("Section two end", "w:p"), oldSection = Whole(section, "w:sectPrChange");
	EXPECT_TRUE(Has(section, "w:sectPrChange", { Author, Date })) << section;
	EXPECT_TRUE(Has(oldSection, "w:pgSz", { "w=\"11906\"", "h=\"16838\"" })) << section;
	EXPECT_TRUE(Has(oldSection, "w:pgMar", { "top=\"1000\"" })) << section;
	EXPECT_TRUE(Has(section.substr(0, section.find("<w:sectPrChange")), "w:pgSz", { "w=\"16838\"", "h=\"11906\"" })) << section;
}

TEST(OldWordFormatting, TrackedParagraphsAndRows)
{
	EXPECT_TRUE(Has(Whole(Before("Par 17 text", "w:p"), "w:numPr"), "w:ins", { Author, Date }));

	const std::string inserted = Before("Par 18 text", "w:p"), deleted = Before("Par 19 text", "w:p");
	EXPECT_TRUE(Has(Whole(inserted, "w:rPr"), "w:ins", { Author, Date })) << inserted;
	EXPECT_TRUE(Has(Whole(deleted, "w:rPr"), "w:del", { Author, Date })) << deleted;

	EXPECT_TRUE(Has(Whole(Before("a", "w:tr"), "w:trPr"), "w:ins", { Author, Date }));
	EXPECT_TRUE(Has(Whole(Before("d", "w:tr"), "w:trPr"), "w:del", { Author, Date }));
}

TEST(OldWordFormatting, Tables)
{
	const std::string table = Before("NoWrap", "w:tbl"), margins = Whole(table, "w:tblCellMar");
	EXPECT_TRUE(Has(margins, "w:left", { "w=\"150\"" })) << table;
	EXPECT_TRUE(Has(margins, "w:right", { "w=\"50\"" })) << table;

	EXPECT_TRUE(Has(Before("Hide", "w:tc"), "w:hideMark"));
	EXPECT_FALSE(Has(Before("Fit", "w:tc"), "w:hideMark"));
	const std::string diagonal = Before("Diagonal", "w:tc");
	EXPECT_TRUE(Has(diagonal, "w:tl2br", { "val=\"single\"", "sz=\"8\"" })) << diagonal;
	EXPECT_TRUE(Has(diagonal, "w:tr2bl", { "val=\"double\"", "sz=\"4\"" })) << diagonal;
	EXPECT_TRUE(Has(Whole(Before("M1", "w:tr"), "w:trPr"), "w:jc", { "val=\"center\"" }));

	// The paragraphs don't repeat the position of the table, the rows not its borders and margins
	EXPECT_TRUE(Has(table, "w:tblpPr", { "tblpX=\"300\"" })) << table;
	const std::string last = Before("y2", "w:tbl");
	EXPECT_FALSE(Has(last, "w:framePr")) << last;
	EXPECT_FALSE(Has(last, "w:tblPrEx")) << last;
}

TEST(OldWordFormatting, Sections)
{
	const std::string xml = Before("Section one end", "w:p");
	EXPECT_TRUE(Has(xml, "w:noEndnote")) << xml;
	EXPECT_TRUE(Has(xml, "w:pgBorders", { "zOrder=\"back\"", "display=\"firstPage\"", "offsetFrom=\"page\"" })) << xml;
	EXPECT_TRUE(Has(xml, "w:lnNumType", { "distance=\"400\"" })) << xml;
	EXPECT_TRUE(Has(xml, "w:pgNumType", { "start=\"4\"", "chapSep=\"colon\"", "chapStyle=\"1\"" })) << xml;
	EXPECT_TRUE(Has(xml, "w:pgSz", { "code=\"9\"" })) << xml;
	EXPECT_TRUE(Has(xml, "w:col", { "w=\"3000\"", "space=\"300\"" })) << xml;
	EXPECT_TRUE(Has(xml, "w:col", { "w=\"5000\"" })) << xml;
	EXPECT_FALSE(Has(xml, "w:col", { "w=\"5000\"", "space=" })) << xml;
	EXPECT_TRUE(Has(Before("Section two end", "w:p"), "w:textDirection", { "val=\"tbRl\"" }));
}

TEST(OldWordFormatting, SpecialCharactersInLists)
{
	EXPECT_TRUE(Has(KeptPart("word/numbering.xml"), "w:lvlText", { "val=\"%1&amp;\"" }));
}
