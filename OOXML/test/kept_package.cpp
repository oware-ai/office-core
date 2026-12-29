/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// Parts that nothing in the content points to are kept in the media folder and are in the saved document again.
// Fixtures: ExampleFiles/docx2bin/kept_package.py.

#include "common.h"

#include "../../DesktopEditor/common/File.h"

#include <gtest/gtest.h>

#include <string>

namespace
{
	const std::wstring SEP = FILE_SEPARATOR_STR;

	bool Has(const std::string& xml, const std::string& text)
	{
		return std::string::npos != xml.find(text);
	}
	// Saves the file twice and returns the folder of the last result. Each conversion has its own temporary folder:
	// what one of them unpacks would be in the file of the next one
	std::wstring Save(std::wstring file, const std::wstring& extension)
	{
		std::wstring result;
		std::string error;
		for (int i = 0; i < 2; ++i)
		{
			const std::wstring dir = GetWorkDir() + SEP;
			result = dir + L"result";
			if (!ConvertTo(file, dir + L"Editor.bin", dir, error) || !ConvertTo(dir + L"Editor.bin", dir + L"saved" + extension, GetWorkDir(), error) ||
				!Unpack(dir + L"saved" + extension, result, error))
				ADD_FAILURE() << error;
			file = dir + L"saved" + extension;
		}
		return result + SEP;
	}
}

TEST(KeptPackage, LabelsPanesAndKeys)
{
	const std::wstring dir = Save(L"ExampleFiles" + SEP + L"docx2bin" + SEP + L"kept_package.docx", L".docx");
	const std::wstring word = dir + L"word" + SEP;
	const std::string types = ReadFileBytes(dir + L"[Content_Types].xml");
	const std::string package = ReadFileBytes(dir + L"_rels" + SEP + L".rels");

	EXPECT_TRUE(Has(ReadFileBytes(dir + L"docMetadata" + SEP + L"LabelInfo.xml"), "{11111111-1111-1111-1111-111111111111}"));
	EXPECT_EQ(Count(types, "PartName=\"/docMetadata/LabelInfo.xml\" ContentType=\"application/vnd.ms-office.classificationlabels+xml\""), 1u) << types;
	EXPECT_EQ(Count(package, "Target=\"/docMetadata/LabelInfo.xml\""), 1u) << package;

	EXPECT_EQ(Count(package, "Target=\"/word/webextensions/taskpanes.xml\""), 1u) << package;
	EXPECT_TRUE(Has(ReadFileBytes(word + L"webextensions" + SEP + L"taskpanes.xml"), "r:id=\"rId1\""));
	const std::string pane = ReadFileBytes(word + L"webextensions" + SEP + L"_rels" + SEP + L"taskpanes.xml.rels");
	EXPECT_TRUE(Has(pane, "Id=\"rId1\"") && Has(pane, "Target=\"/word/webextensions/webextension1.xml\"")) << pane;
	EXPECT_EQ(ReadFileBytes(word + L"media" + SEP + L"pane.png"), "picture of the pane");

	const std::string document = ReadFileBytes(word + L"_rels" + SEP + L"document.xml.rels");
	EXPECT_EQ(Count(document, "Target=\"/word/customizations.xml\""), 1u) << document;
	EXPECT_TRUE(Has(ReadFileBytes(word + L"customizations.xml"), "wne:fciName=\"Bold\""));

	// The converter has a part of its own for these
	EXPECT_EQ(Count(document, "/relationships/webSettings\""), 1u) << document;
	EXPECT_EQ(Count(types, "wordprocessingml.webSettings+xml"), 1u) << types;
	EXPECT_TRUE(Has(ReadFileBytes(word + L"webSettings.xml"), "<w:div w:id=\"15079\">"));

	// Calls macros, so it isn't on the list
	EXPECT_FALSE(Has(package, "customUI")) << package;
	EXPECT_FALSE(NSFile::CFileBinary::Exists(dir + L"customUI" + SEP + L"customUI.xml"));
}

TEST(KeptPackage, DataModel)
{
	const std::wstring dir = Save(L"ExampleFiles" + SEP + L"xlsx2bin" + SEP + L"kept_package.xlsx", L".xlsx");
	EXPECT_EQ(ReadFileBytes(dir + L"xl" + SEP + L"model" + SEP + L"item.data"), "the data model");

	const std::string workbook = ReadFileBytes(dir + L"xl" + SEP + L"workbook.xml");
	EXPECT_EQ(Count(workbook, " uri=\"{FCE2AD5D-F65C-4FA6-A056-5C36A1767C68}\""), 1u) << workbook;
	EXPECT_EQ(Count(workbook, "<x15:modelTable id=\"Sales_1\" name=\"Sales\""), 1u) << workbook;

	const std::string rels = ReadFileBytes(dir + L"xl" + SEP + L"_rels" + SEP + L"workbook.xml.rels");
	EXPECT_EQ(Count(rels, "Target=\"/xl/model/item.data\""), 1u) << rels;
}
