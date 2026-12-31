/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// The people and the links in the text of a thread. Fixture: ExampleFiles/xlsx2bin/threaded_comments.py.

#include "common.h"

#include "../../DesktopEditor/common/File.h"

#include <gtest/gtest.h>

#include <string>

TEST(XlsxThreadedComments, MentionsAndLinks)
{
	const std::wstring sep = FILE_SEPARATOR_STR;
	const std::wstring bin = GetWorkDir() + sep + L"Editor.bin", saved = GetWorkDir() + sep + L"threads.xlsx", result = GetWorkDir() + sep + L"threads";
	std::string error;
	ASSERT_TRUE(ConvertTo(L"ExampleFiles" + sep + L"xlsx2bin" + sep + L"threaded_comments.xlsx", bin, GetWorkDir(), error)) << error;
	ASSERT_TRUE(ConvertTo(bin, saved, GetWorkDir(), error)) << error;
	ASSERT_TRUE(Unpack(saved, result, error)) << error;

	const std::string xml = ReadFileBytes(result + sep + L"xl" + sep + L"threadedComments" + sep + L"threadedComment1.xml");
	EXPECT_EQ(Count(xml, "<mention "), 3u) << xml;
	EXPECT_EQ(Count(xml, "mentionpersonId=\"{00000003-0000-4000-8000-000000000003}\" mentionId=\"{00000021-0000-4000-8000-000000000021}\" startIndex=\"13\" length=\"10\""), 1u) << xml;
	EXPECT_EQ(Count(xml, "startIndex=\"0\" length=\"8\""), 1u) << xml;
	EXPECT_EQ(Count(xml, "</mentions><extLst><x:ext "), 1u) << xml;
	EXPECT_EQ(Count(xml, "url=\"https://example.com/plan\""), 1u) << xml;
	EXPECT_EQ(Count(xml, "<extLst>"), 1u) << xml;

	const std::string persons = ReadFileBytes(result + sep + L"xl" + sep + L"persons" + sep + L"person.xml");
	EXPECT_EQ(Count(persons, "<person "), 3u) << persons;
}
