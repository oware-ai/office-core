/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// .doc, .ppt and .xls files keep their content when they become .docx, .pptx and .xlsx.
// Fixtures: ExampleFiles/old_formats/old_formats.py.

#include "common.h"

#include <gtest/gtest.h>

#include <string>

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
