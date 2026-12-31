/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// Pictures placed in cells have to get into Editor.bin and out of it again.
// Fixture: ExampleFiles/xlsx2bin/picture_in_cell.py.

#include "common.h"

#include "../../DesktopEditor/common/Directory.h"

#include <gtest/gtest.h>

#include <string>

namespace
{
	const std::wstring SEP = FILE_SEPARATOR_STR;

	std::string Part(const std::wstring& dir, const std::wstring& path)
	{
		return ReadFileBytes(dir + SEP + L"xl" + SEP + path);
	}
	bool Has(const std::string& xml, const std::string& text)
	{
		return std::string::npos != xml.find(text);
	}
	void CheckPictures(const std::wstring& dir, const std::wstring& source)
	{
		const std::string sheet = Part(dir, L"worksheets" + SEP + L"sheet1.xml");
		EXPECT_TRUE(Has(sheet, "<c r=\"A1\" t=\"e\" vm=\"1\">")) << sheet;
		EXPECT_TRUE(Has(sheet, "<c r=\"A2\" t=\"e\" vm=\"2\">")) << sheet;
		EXPECT_TRUE(Has(sheet, "<c r=\"B2\" t=\"e\">")) << sheet;

		const std::string workbook = Part(dir, L"_rels" + SEP + L"workbook.xml.rels");
		EXPECT_TRUE(Has(workbook, "http://schemas.microsoft.com/office/2022/10/relationships/richValueRel")) << workbook;
		EXPECT_EQ(Part(dir, L"richData" + SEP + L"richValueRel.xml"), Part(source, L"richData" + SEP + L"richValueRel.xml"));
		const std::string types = ReadFileBytes(dir + SEP + L"[Content_Types].xml");
		EXPECT_TRUE(Has(types, "application/vnd.ms-excel.richvaluerel+xml")) << types;
		EXPECT_TRUE(Has(types, "image/png")) << types;

		const std::string rels = Part(dir, L"richData" + SEP + L"_rels" + SEP + L"richValueRel.xml.rels");
		for (const std::string id : {"1", "2"})
		{
			const std::string target = RelTarget(rels, "rId" + id);
			ASSERT_EQ(target.compare(0, 9, "../media/"), 0) << rels;
			const std::string picture = Part(dir, L"media" + SEP + std::wstring(target.begin() + 9, target.end()));
			EXPECT_FALSE(picture.empty());
			EXPECT_EQ(picture, Part(source, L"media" + SEP + L"image" + std::wstring(id.begin(), id.end()) + L".png"));
		}
	}
}

// The editor finds the pictures by their names in the media folder next to Editor.bin
TEST(XlsxPictureInCell, IsListedForTheEditor)
{
	std::string error;
	const std::wstring source = L"ExampleFiles" + SEP + L"xlsx2bin" + SEP + L"picture_in_cell.xlsx";
	const std::wstring dir = GetWorkDir() + SEP + L"listed";
	const std::wstring bin = GetWorkDir() + SEP + L"listed_bin";
	ASSERT_TRUE(Unpack(source, dir, error)) << error;
	NSDirectory::CreateDirectory(bin);
	ASSERT_TRUE(ConvertTo(source, bin + SEP + L"Editor.bin", GetWorkDir(), error)) << error;

	const std::string data = ReadFileBytes(bin + SEP + L"Editor.bin");
	for (const std::string name : {"image1.png", "image2.png"})
	{
		const std::wstring file(name.begin(), name.end());
		EXPECT_EQ(ReadFileBytes(bin + SEP + L"media" + SEP + file), Part(dir, L"media" + SEP + file));
		std::string utf16;
		for (char c : name)
		{
			utf16 += c;
			utf16 += '\0';
		}
		EXPECT_TRUE(Has(data, utf16)) << name;
	}
}

TEST(XlsxPictureInCell, StaysInItsCell)
{
	std::string error;
	const std::wstring source = L"ExampleFiles" + SEP + L"xlsx2bin" + SEP + L"picture_in_cell.xlsx";
	const std::wstring dir = GetWorkDir() + SEP + L"source";
	ASSERT_TRUE(Unpack(source, dir, error)) << error;

	// Twice: the names of the parts don't grow and don't clash with the ones of the first save
	std::wstring file = source;
	for (int i = 0; i < 2; ++i)
	{
		const std::wstring bin    = GetWorkDir() + SEP + L"Editor.bin";
		const std::wstring saved  = GetWorkDir() + SEP + L"result" + std::to_wstring(i) + L".xlsx";
		const std::wstring result = GetWorkDir() + SEP + L"result" + std::to_wstring(i);
		ASSERT_TRUE(ConvertTo(file, bin, GetWorkDir(), error)) << error;
		ASSERT_TRUE(ConvertTo(bin, saved, GetWorkDir(), error)) << error;
		ASSERT_TRUE(Unpack(saved, result, error)) << error;
		CheckPictures(result, dir);
		file = saved;
	}
}
