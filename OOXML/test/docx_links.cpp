/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// Links keep the window and the place that they open, a master document its subdocuments, bookmarks and moved text the
// columns that they cover, and the background of the pages what the editor doesn't show.
// Fixture: ExampleFiles/docx2bin/links.py.

#include "common.h"

#include <gtest/gtest.h>

#include <string>

namespace
{
	std::string GetTag(const std::string& xml, const std::string& start)
	{
		const size_t pos = xml.find(start);
		return std::string::npos == pos ? "" : xml.substr(pos, xml.find('>', pos) - pos);
	}
	void Convert(const std::wstring& name, std::string& xml, std::string& rels)
	{
		const std::wstring source = L"ExampleFiles" FILE_SEPARATOR_STR L"docx2bin" FILE_SEPARATOR_STR + name;
		const std::wstring work = GetWorkDir();
		const std::wstring bin  = work + FILE_SEPARATOR_STR L"Editor.bin";
		const std::wstring docx = work + FILE_SEPARATOR_STR L"result.docx";
		const std::wstring dir  = work + FILE_SEPARATOR_STR L"result";
		const std::wstring word = dir + FILE_SEPARATOR_STR L"word" FILE_SEPARATOR_STR;

		std::string error;
		ASSERT_TRUE(ConvertTo(source, bin, work, error)) << error;
		ASSERT_TRUE(ConvertTo(bin, docx, work, error)) << error;
		ASSERT_TRUE(Unpack(docx, dir, error)) << error;
		xml  = ReadFileBytes(word + L"document.xml");
		rels = ReadFileBytes(word + L"_rels" FILE_SEPARATOR_STR L"document.xml.rels");
	}
}

TEST(DocxLinks, ColumnsOfBookmarksAndMovedText)
{
	std::string xml, rels;
	ASSERT_NO_FATAL_FAILURE(Convert(L"links.docx", xml, rels));

	const std::string start = GetTag(xml, "<w:bookmarkStart "), move = GetTag(xml, "<w:moveToRangeStart ");
	for (const char* attribute : {"w:displacedByCustomXml=\"next\"", "w:colFirst=\"1\"", "w:colLast=\"2\""})
		EXPECT_NE(start.find(attribute), std::string::npos) << attribute << " in " << start;
	for (const char* attribute : {"w:colFirst=\"0\"", "w:colLast=\"1\""})
		EXPECT_NE(move.find(attribute), std::string::npos) << attribute << " in " << move;
	EXPECT_NE(GetTag(xml, "<w:bookmarkEnd ").find("w:displacedByCustomXml=\"prev\""), std::string::npos) << xml;
	EXPECT_NE(GetTag(xml, "<w:moveToRangeEnd ").find("w:displacedByCustomXml=\"prev\""), std::string::npos) << xml;
}

TEST(DocxLinks, BackgroundOfThePages)
{
	std::string xml, rels;
	ASSERT_NO_FATAL_FAILURE(Convert(L"page_background_picture.docx", xml, rels));

	const std::string background = GetTag(xml, "<v:background "), fill = GetTag(xml, "<v:fill ");
	EXPECT_NE(background.find("o:bwmode=\"white\""), std::string::npos) << background;
	EXPECT_NE(background.find("o:targetscreensize=\"1024,768\""), std::string::npos) << background;
	EXPECT_NE(fill.find("o:title=\"background\""), std::string::npos) << fill;
	EXPECT_NE(fill.find("recolor=\"t"), std::string::npos) << fill;
	EXPECT_EQ(Count(fill, "o:title="), 1u) << fill;
}

TEST(DocxLinks, WindowPlaceAndSubdocuments)
{
	std::string xml, rels;
	ASSERT_NO_FATAL_FAILURE(Convert(L"links.docx", xml, rels));

	EXPECT_EQ(Count(xml, "<w:hyperlink "), 2u) << xml;
	const size_t link = xml.find("<w:hyperlink ");
	ASSERT_NE(link, std::string::npos) << xml;
	const std::string element = xml.substr(link, xml.find('>', link) - link);
	for (const char* attribute : {"w:tgtFrame=\"_blank\"", "w:docLocation=\"part 2\"", "w:history=\"1\""})
		EXPECT_NE(element.find(attribute), std::string::npos) << attribute << " in " << element;
	EXPECT_EQ(Count(xml, "w:history=\"1\""), 1u) << xml;

	EXPECT_EQ(Count(xml, "<w:subDoc r:id=\""), 2u) << xml;
	const size_t before = xml.find("Before"), place = xml.find("<w:subDoc "), after = xml.find("After");
	EXPECT_LT(before, place) << xml;
	EXPECT_LT(place, after) << xml;
	EXPECT_EQ(xml.find(">Chapter"), std::string::npos) << "The text that the editor shows is not a part of the file";
	EXPECT_EQ(RelTarget(rels, XmlAttribute(xml, "r:id", place)), "Chapter%20one.docx") << rels;
	EXPECT_NE(rels.find("/relationships/subDocument\""), std::string::npos) << rels;
}
