/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// The schema has a tracked change in an equation around the run, not inside of it.
// Fixture: ExampleFiles/docx2bin/equation_changes.py.

#include "common.h"

#include <gtest/gtest.h>

#include <string>
#include <vector>

namespace
{
	// The names of the elements in their order, from the equation with the first property
	std::vector<std::string> Names(const std::string& xml, size_t pos)
	{
		std::vector<std::string> names;
		for (const size_t end = xml.find("<w:sectPr"); (pos = xml.find("<m:", pos)) < end; ++pos)
			names.push_back(xml.substr(pos + 1, xml.find_first_of(" />", pos) - pos - 1));
		return names;
	}
}

TEST(DocxEquationChanges, AroundTheRun)
{
	const std::wstring source = L"ExampleFiles" FILE_SEPARATOR_STR L"docx2bin" FILE_SEPARATOR_STR L"equation_changes.docx";
	const std::wstring work = GetWorkDir();
	const std::wstring bin  = work + FILE_SEPARATOR_STR L"Editor.bin";
	const std::wstring docx = work + FILE_SEPARATOR_STR L"result.docx";
	const std::wstring dir  = work + FILE_SEPARATOR_STR L"result";

	std::string error;
	ASSERT_TRUE(ConvertTo(source, bin, work, error)) << error;
	ASSERT_TRUE(ConvertTo(bin, docx, work, error)) << error;
	ASSERT_TRUE(Unpack(docx, dir, error)) << error;
	const std::string xml = ReadFileBytes(dir + FILE_SEPARATOR_STR L"word" FILE_SEPARATOR_STR L"document.xml");

	EXPECT_EQ(Count(xml, "<m:r><w:del"), 0u) << xml;
	EXPECT_EQ(Count(xml, "<m:r><w:ins"), 0u) << xml;
	EXPECT_EQ(Count(xml, "<w:del "), 3u) << xml;
	EXPECT_EQ(Count(xml, "<w:ins "), 3u) << xml;
	for (const char* text : {"a", "b", "c", "d", "e", "f"})
	{
		const size_t pos = xml.find("<m:t>" + std::string(text) + "</m:t></m:r>");
		ASSERT_NE(pos, std::string::npos) << text << xml;
		EXPECT_EQ(xml.compare(pos + std::string("<m:t>a</m:t></m:r>").size(), 7, "</w:del") == 0, std::string("bdf").find(text) != std::string::npos) << text << xml;
	}
	const size_t count = xml.find("<m:count");
	EXPECT_NE(count, std::string::npos) << xml;
	EXPECT_LT(count, xml.find("<m:mcJc")) << xml;

	ASSERT_TRUE(Unpack(source, work + FILE_SEPARATOR_STR L"source", error)) << error;
	const std::string original = ReadFileBytes(work + FILE_SEPARATOR_STR L"source" FILE_SEPARATOR_STR L"word" FILE_SEPARATOR_STR L"document.xml");
	EXPECT_EQ(Names(xml, xml.find("<m:acc>")), Names(original, original.find("<m:acc>"))) << xml;
}
