/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// Extensions and 3D settings of a drawing have to get into Editor.bin and out of it again.
// Fixture: ExampleFiles/docx2bin/drawing_ext.py.

#include "common.h"

#include <gtest/gtest.h>

#include <string>

TEST(DocxDrawingExt, StaysInTheFile)
{
	const std::wstring source = L"ExampleFiles" FILE_SEPARATOR_STR L"docx2bin" FILE_SEPARATOR_STR L"drawing_ext.docx";
	const std::wstring bin    = GetWorkDir() + FILE_SEPARATOR_STR L"Editor.bin";
	const std::wstring docx   = GetWorkDir() + FILE_SEPARATOR_STR L"result.docx";
	const std::wstring dir    = GetWorkDir() + FILE_SEPARATOR_STR L"result";

	std::string error;
	ASSERT_TRUE(ConvertTo(source, bin, GetWorkDir(), error)) << error;
	ASSERT_TRUE(ConvertTo(bin, docx, GetWorkDir(), error)) << error;
	ASSERT_TRUE(Unpack(docx, dir, error)) << error;

	const std::string xml = ReadFileBytes(dir + FILE_SEPARATOR_STR L"word" FILE_SEPARATOR_STR L"document.xml");
	const size_t start = xml.find("<wp:docPr ");
	const size_t end   = xml.find("</wp:docPr>");
	ASSERT_NE(start, std::string::npos) << xml;
	ASSERT_NE(end, std::string::npos) << xml;
	const std::string docPr = xml.substr(start, end - start);
	EXPECT_EQ(Count(docPr, "id=\"{44444444-4444-4444-4444-444444444444}\""), 1u) << docPr;
	EXPECT_EQ(Count(docPr, "<adec:decorative "), 1u) << docPr;
	EXPECT_EQ(Count(xml, "<a:camera prst=\"isometricTopUp\""), 1u) << xml;
	EXPECT_EQ(Count(xml, "extrusionH=\"762000\""), 1u) << xml;
}
