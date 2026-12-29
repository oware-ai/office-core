/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// What Word keeps of the shapes in a file of the old format. ExampleFiles/old_formats/kept_shapes.doc was saved by Word.

#include "common.h"

#include <gtest/gtest.h>

#include <initializer_list>
#include <string>

namespace
{
	const std::string& Document()
	{
		// one conversion for all tests
		static const std::string xml = []
		{
			const std::wstring work = GetWorkDir();
			const std::wstring result = work + FILE_SEPARATOR_STR L"result.docx";
			std::string error;
			EXPECT_TRUE(ConvertTo(L"ExampleFiles" FILE_SEPARATOR_STR L"old_formats" FILE_SEPARATOR_STR L"kept_shapes.doc", result, work, error)) << error;
			EXPECT_TRUE(Unpack(result, work + FILE_SEPARATOR_STR L"result", error)) << error;
			return ReadFileBytes(work + FILE_SEPARATOR_STR L"result" FILE_SEPARATOR_STR L"word" FILE_SEPARATOR_STR L"document.xml");
		}();
		return xml;
	}

	// The content of the paragraph which starts with this text
	std::string Paragraph(int number)
	{
		const std::string& xml = Document();
		const size_t start = xml.find("kept_shapes" + std::to_string(number) + "<");
		if (std::string::npos == start)
			return "";
		return xml.substr(start, xml.find("kept_shapes" + std::to_string(number + 1) + "<", start) - start);
	}

	void ExpectKept(int number, std::initializer_list<const char*> texts)
	{
		const std::string xml = Paragraph(number);
		ASSERT_FALSE(xml.empty()) << number;
		for (const char* text : texts)
			EXPECT_NE(xml.find(text), std::string::npos) << number << ": " << text << "\n" << xml;
	}
}

TEST(OldWordShapes, NameTextAndLink)
{
	ExpectKept(0, { "id=\"N1\" o:spid=\"_x0000_s", "alt=\"Alternative &amp; text\"", "title=\"Tip\"", "href=\"http://example.com/x\"", "target=\"_blank\"" });
}

TEST(OldWordShapes, RelativeSize)
{
	ExpectKept(1, { "mso-width-percent:500;", "mso-height-percent:300;", "mso-width-relative:margin;" });
}

TEST(OldWordShapes, FillAndLine)
{
	ExpectKept(2, { "method=\"linear\"", "color2=\"#445566\"" });
	ExpectKept(3, { "linestyle=\"thickThin\"", "endcap=\"round\"", "joinstyle=\"bevel\"", "opacity=\"32768f\"" });
}

TEST(OldWordShapes, Effects)
{
	ExpectKept(4, { "type=\"double\"", "color2=\"#0000FF\"", "offset2=\"6pt,6pt\"" });
	ExpectKept(5, { "color=\"#334455\"", "on=\"t\"", "render=\"wireFrame\"", "metal=\"t\"", "rotationangle=\"10,20\"", "orientation=\"1,2,3\"",
		"viewpointorigin=\"6554f,13107f\"", "skewamt=\"40%\"", "lightposition2=\"3,2,1\"", "lightlevel2=\"39322f\"", "lockrotationcenter=\"f\"" });
	ExpectKept(6, { "<o:callout ", "accentbar=\"t\"", "gap=\"5pt\"", "lengthspecified=\"t\"", "minusx=\"t\"" });
}

TEST(OldWordShapes, TextTurnedToTheLeft)
{
	ExpectKept(8, { "layout-flow:vertical;mso-layout-flow-alt:bottom-to-top" });
}

TEST(OldWordShapes, ShapeInTheLineOfText)
{
	const std::string xml = Paragraph(9);
	ExpectKept(9, { "alt=\"In line\"", "mso-position-horizontal-relative:char" });
	// neither the field around it nor the empty picture for older versions
	EXPECT_EQ(xml.find("SHAPE"), std::string::npos) << xml;
	EXPECT_EQ(xml.find("w:fldChar"), std::string::npos) << xml;
	EXPECT_EQ(xml.find("<v:imagedata"), std::string::npos) << xml;
	EXPECT_EQ(xml.find("position:absolute"), std::string::npos) << xml;
}

TEST(OldWordShapes, HorizontalLine)
{
	ExpectKept(10, { "o:hr=\"t\"", "o:hrstd=\"t\"", "o:hralign=\"center\"" });
}

TEST(OldWordShapes, Canvas)
{
	ExpectKept(11, { "editas=\"canvas\"" });
}

TEST(OldWordShapes, SignatureLine)
{
	ExpectKept(12, { "<o:signatureline ", "issignatureline=\"t\"", "o:suggestedsigner=\"Signer\"", "o:suggestedsigner2=\"Chief\"",
		"id=\"{11111111-2222-3333-4444-555555555555}\"", "allowcomments=\"t\"" });
}

TEST(OldWordShapes, ConnectorsAndButtonsHaveTheirForm)
{
	const std::wstring work = GetWorkDir();
	const std::wstring result = work + FILE_SEPARATOR_STR L"types.docx";
	std::string error;
	ASSERT_TRUE(ConvertTo(L"ExampleFiles" FILE_SEPARATOR_STR L"old_formats" FILE_SEPARATOR_STR L"shape_types.doc", result, work, error)) << error;
	ASSERT_TRUE(Unpack(result, work + FILE_SEPARATOR_STR L"types", error)) << error;
	const std::string xml = ReadFileBytes(work + FILE_SEPARATOR_STR L"types" FILE_SEPARATOR_STR L"word" FILE_SEPARATOR_STR L"document.xml");
	for (int type = 4; type <= 202; ++type)
	{
		if (20 == type || 75 == type || 100 == type)
			continue; // a line, a picture, and a number which isn't used
		const std::string id = "_x0000_t" + std::to_string(type) + "\"";
		const size_t definition = xml.find("<v:shapetype id=\"" + id);
		ASSERT_NE(definition, std::string::npos) << type;
		EXPECT_NE(xml.substr(definition, xml.find('>', definition) - definition).find(" path=\""), std::string::npos) << type;
		EXPECT_GT(xml.find(" type=\"#" + id), definition) << type;
		EXPECT_NE(xml.find(" type=\"#" + id), std::string::npos) << type;
	}
}

TEST(OldWordShapes, TypeStandsBeforeItsShape)
{
	const std::string& xml = Document();
	size_t position = 0;
	while (std::string::npos != (position = xml.find(" type=\"#", position)))
	{
		const size_t start = position + 8;
		const std::string type = xml.substr(start, xml.find('"', start) - start);
		const size_t definition = xml.find("<v:shapetype id=\"" + type + "\"");
		EXPECT_LT(definition, position) << type;
		position = start;
	}
}
