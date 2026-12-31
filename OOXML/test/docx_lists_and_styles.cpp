/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// What Word notes about lists and about the styles that a document doesn't contain has to get into Editor.bin and out of
// it again. Fixture: ExampleFiles/docx2bin/lists_and_styles.py.

#include "common.h"

#include <gtest/gtest.h>

#include <string>

TEST(DocxListsAndStyles, StayInTheFile)
{
	const std::wstring source = L"ExampleFiles" FILE_SEPARATOR_STR L"docx2bin" FILE_SEPARATOR_STR L"lists_and_styles.docx";
	const std::wstring bin    = GetWorkDir() + FILE_SEPARATOR_STR L"Editor.bin";
	const std::wstring docx   = GetWorkDir() + FILE_SEPARATOR_STR L"result.docx";
	const std::wstring dir    = GetWorkDir() + FILE_SEPARATOR_STR L"result";

	std::string error;
	ASSERT_TRUE(ConvertTo(source, bin, GetWorkDir(), error)) << error;
	ASSERT_TRUE(ConvertTo(bin, docx, GetWorkDir(), error)) << error;
	ASSERT_TRUE(Unpack(docx, dir, error)) << error;

	const std::string styles = ReadFileBytes(dir + FILE_SEPARATOR_STR L"word" FILE_SEPARATOR_STR L"styles.xml");
	EXPECT_EQ(Count(styles, "<w:latentStyles "), 1u) << styles;
	EXPECT_EQ(Count(styles, "w:count=\"376\""), 1u) << styles;
	EXPECT_EQ(Count(styles, "<w:lsdException "), 2u) << styles;
	EXPECT_EQ(Count(styles, "w:name=\"Smart Link\""), 1u) << styles;
	EXPECT_EQ(Count(styles, "w:after=\"160\""), 1u) << styles;

	const std::string lists = ReadFileBytes(dir + FILE_SEPARATOR_STR L"word" FILE_SEPARATOR_STR L"numbering.xml");
	EXPECT_EQ(Count(lists, "w15:restartNumberingAfterBreak=\"true\""), 1u) << lists;
	EXPECT_EQ(Count(lists, "w:tplc=\"0409000F\""), 1u) << lists;
	EXPECT_EQ(Count(lists, "w:tplc=\"040C0019\""), 1u) << lists;
	EXPECT_EQ(Count(lists, "w:tentative=\"true\""), 1u) << lists;
	size_t last = 0;
	for (const char* element : {"<w:nsid ", "<w:multiLevelType ", "<w:tmpl ", "<w:name w:val=\"Tasks\"", "<w:lvl "})
	{
		const size_t pos = lists.find(element, last);
		ASSERT_NE(pos, std::string::npos) << element << " is missing or in the wrong place\n" << lists;
		last = pos;
	}
}
