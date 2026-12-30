/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// The properties that an author defined and the editing time are the same after a document was converted for the editor
// and back.
// Fixture: ExampleFiles/docx2bin/properties.py.

#include "common.h"

#include <gtest/gtest.h>

#include <string>

TEST(DocumentProperties, SurviveTheEditorFormat)
{
	const std::wstring source = L"ExampleFiles" FILE_SEPARATOR_STR L"docx2bin" FILE_SEPARATOR_STR L"properties.docx";
	const std::wstring work = GetWorkDir();
	const std::wstring bin  = work + FILE_SEPARATOR_STR L"Editor.bin";
	const std::wstring docx = work + FILE_SEPARATOR_STR L"result.docx";
	const std::wstring dir  = work + FILE_SEPARATOR_STR L"result";

	std::string error;
	ASSERT_TRUE(ConvertTo(source, bin, work, error)) << error;
	ASSERT_TRUE(ConvertTo(bin, docx, work, error)) << error;
	ASSERT_TRUE(Unpack(docx, dir, error)) << error;

	const std::string app = ReadFileBytes(dir + FILE_SEPARATOR_STR L"docProps" FILE_SEPARATOR_STR L"app.xml");
	for (const char* text : {"<TotalTime>42</TotalTime>", "<Manager>Kim</Manager>", "<Company>Acme</Company>"})
		EXPECT_NE(app.find(text), std::string::npos) << text << " in " << app;

	const std::string custom = ReadFileBytes(dir + FILE_SEPARATOR_STR L"docProps" FILE_SEPARATOR_STR L"custom.xml");
	for (const char* text : {"name=\"Client &amp; co\"><vt:lpwstr>&lt;1&gt;</vt:lpwstr>", "name=\"Whole\"><vt:i4>-7</vt:i4>",
	                         "name=\"Long\"><vt:r8>0.123456789</vt:r8>", "name=\"Short\"><vt:r8>0.1</vt:r8>",
	                         "name=\"Checked\"><vt:bool>true</vt:bool>", "name=\"Day\"><vt:filetime>2020-01-01T10:11:12Z</vt:filetime>"})
		EXPECT_NE(custom.find(text), std::string::npos) << text << " in " << custom;
}
