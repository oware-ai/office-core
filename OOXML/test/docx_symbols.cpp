/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// Symbols keep their character and their font stays with them. The direction of a text stays as characters.
// Fixture: ExampleFiles/docx2bin/symbols.py.

#include "common.h"

#include <gtest/gtest.h>

#include <string>

namespace
{
	// The run with the text, up to the text
	std::string RunOf(const std::string& xml, const std::string& text)
	{
		const size_t end = xml.find(">" + text + "</w:t>");
		if (std::string::npos == end)
			return "no text " + text;
		const size_t start = xml.rfind("<w:r>", end);
		return xml.substr(start, end - start);
	}
}

TEST(DocxSymbols, SymbolsAndDirection)
{
	const std::wstring source = L"ExampleFiles" FILE_SEPARATOR_STR L"docx2bin" FILE_SEPARATOR_STR L"symbols.docx";
	const std::wstring work = GetWorkDir();
	const std::wstring bin  = work + FILE_SEPARATOR_STR L"Editor.bin";
	const std::wstring docx = work + FILE_SEPARATOR_STR L"result.docx";
	const std::wstring dir  = work + FILE_SEPARATOR_STR L"result";

	std::string error;
	ASSERT_TRUE(ConvertTo(source, bin, work, error)) << error;
	ASSERT_TRUE(ConvertTo(bin, docx, work, error)) << error;
	ASSERT_TRUE(Unpack(docx, dir, error)) << error;
	const std::string xml = ReadFileBytes(dir + FILE_SEPARATOR_STR L"word" FILE_SEPARATOR_STR L"document.xml");

	EXPECT_NE(RunOf(xml, "\u2610").find("MS Gothic"), std::string::npos) << xml;
	EXPECT_NE(RunOf(xml, "\u2612").find("Segoe UI Symbol"), std::string::npos) << xml;
	EXPECT_NE(RunOf(xml, "\u00FC").find("Wingdings"), std::string::npos) << xml;
	EXPECT_NE(RunOf(xml, "\uF09F").find("Wingdings"), std::string::npos) << xml;
	EXPECT_NE(RunOf(xml, "\u00B7").find("Symbol"), std::string::npos) << xml;
	for (const char* text : {" after check", " box 2610", " box 2612", " symbol F0B7"})
		EXPECT_EQ(RunOf(xml, text).find("w:rFonts"), std::string::npos) << RunOf(xml, text);

	EXPECT_EQ(Count(xml, "\u202E"), 2u) << xml;
	EXPECT_EQ(Count(xml, "\u202B"), 2u) << xml;
	EXPECT_EQ(Count(xml, "\u202C"), 4u) << xml;
	EXPECT_NE(std::string::npos, xml.find("\xEF\x82\xA0</w:t>")) << "not a space";
	EXPECT_NE(std::string::npos, xml.find("\xEF\x82\xAD</w:t>")) << "not a soft hyphen";
}
