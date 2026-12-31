/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// How texts are read (furigana). The editor doesn't show it, but it has to be in the saved file, in the same font.
// Fixture: ExampleFiles/xlsx2bin/phonetic.py.

#include "common.h"

#include "../../Common/OfficeFileFormats.h"
#include <gtest/gtest.h>

#include <string>
#include <vector>

namespace
{
	const std::wstring SEP = FILE_SEPARATOR_STR;

	// The elements with this name, with everything in them
	std::vector<std::string> GetElements(const std::string& xml, const std::string& name)
	{
		std::vector<std::string> elements;
		const std::string end = "</" + name + ">";
		for (size_t pos = xml.find("<" + name + ">"); std::string::npos != pos; pos = xml.find("<" + name + ">", pos + 1))
			elements.push_back(xml.substr(pos, xml.find(end, pos) + end.size() - pos));
		return elements;
	}
	// The font that the phonetic settings in this XML name
	std::string GetFont(const std::string& xml, const std::string& styles)
	{
		const std::string attribute = "<phoneticPr fontId=\"";
		const size_t pos = xml.find(attribute);
		if (std::string::npos == pos)
			return "no settings in " + xml;
		const std::vector<std::string> fonts = GetElements(styles.substr(styles.find("<fonts")), "font");
		const size_t font = std::stoul(xml.substr(pos + attribute.size()));
		return font < fonts.size() ? fonts[font] : "no font " + std::to_string(font);
	}
	bool Has(const std::string& xml, const std::string& text)
	{
		return std::string::npos != xml.find(text);
	}

	// Through the format of the editor, and through another file format before if there is an extension
	void Check(const std::wstring& extension)
	{
		const std::wstring dir = GetWorkDir() + SEP;
		std::wstring file = L"ExampleFiles" + SEP + L"xlsx2bin" + SEP + L"phonetic.xlsx";
		std::string error;
		if (!extension.empty())
		{
			ASSERT_TRUE(ConvertTo(file, dir + L"other" + extension, GetWorkDir(), error)) << error;
			file = dir + L"other" + extension;
		}
		ASSERT_TRUE(ConvertTo(file, dir + L"Editor.bin", 0, AVS_OFFICESTUDIO_FILE_CANVAS_SPREADSHEET, GetWorkDir(), error)) << error;
		ASSERT_TRUE(ConvertTo(dir + L"Editor.bin", dir + L"saved.xlsx", GetWorkDir(), error)) << error;
		ASSERT_TRUE(Unpack(dir + L"saved.xlsx", dir + L"result", error)) << error;

		const std::wstring xl = dir + L"result" + SEP + L"xl" + SEP;
		const std::string styles = ReadFileBytes(xl + L"styles.xml");
		const std::string sheet  = ReadFileBytes(xl + L"worksheets" + SEP + L"sheet1.xml");
		const std::vector<std::string> texts = GetElements(ReadFileBytes(xl + L"sharedStrings.xml"), "si");
		ASSERT_EQ(texts.size(), 4u);

		EXPECT_TRUE(Has(texts[0], "<rPh sb=\"0\" eb=\"2\"><t>\u30c8\u30a6\u30ad\u30e7\u30a6</t></rPh><rPh sb=\"2\" eb=\"3\"><t>\u30c8</t></rPh><phoneticPr ")) << texts[0];
		EXPECT_TRUE(Has(texts[0], " type=\"Hiragana\" alignment=\"center\"/></si>")) << texts[0];
		EXPECT_TRUE(Has(GetFont(texts[0], styles), "\"Verdana\"")) << GetFont(texts[0], styles);
		EXPECT_EQ(Count(texts[1], "<r>"), 2u) << texts[1];
		EXPECT_TRUE(Has(texts[1], "<rPh sb=\"0\" eb=\"2\"><t>\u30aa\u30aa\u30b5\u30ab</t></rPh><phoneticPr ")) << texts[1];
		EXPECT_TRUE(Has(GetFont(texts[1], styles), "\"Tahoma\"")) << GetFont(texts[1], styles);
		EXPECT_FALSE(Has(texts[3], "<rPh")) << texts[3];

		// The other formats don't get the settings of the sheet and its cells
		if (extension.empty())
		{
			EXPECT_EQ(Count(sheet, " ph=\"1\""), 2u) << sheet;
			EXPECT_TRUE(Has(GetFont(texts[2], styles), "\"Verdana\"")) << GetFont(texts[2], styles);
			EXPECT_TRUE(Has(GetFont(sheet, styles), "\"Tahoma\"")) << GetFont(sheet, styles);
			const std::string comments = ReadFileBytes(xl + L"comments1.xml");
			EXPECT_TRUE(Has(comments, "<rPh sb=\"0\" eb=\"2\"><t>\u30b3\u30a6\u30d9</t></rPh>")) << comments;
			EXPECT_TRUE(Has(GetFont(comments, styles), "\"Tahoma\"")) << GetFont(comments, styles);
		}
	}
}

TEST(XlsxPhonetic, OfTexts)
{
	Check(L"");
}

TEST(XlsxPhonetic, OfTextsInTheBinaryFormat)
{
	Check(L".xlsb");
}

TEST(XlsxPhonetic, OfTextsInTheOldFormat)
{
	Check(L".xls");
}
