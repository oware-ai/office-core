/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// Data validation and data bars have to be saved where every program reads them. Only what the sheet can't have
// belongs into its extensions. Fixture: ExampleFiles/xlsx2bin/rules_for_all.py.

#include "common.h"

#include <gtest/gtest.h>

#include <string>

namespace
{
	const std::wstring SEP = FILE_SEPARATOR_STR;

	bool Has(const std::string& xml, const std::string& text)
	{
		return std::string::npos != xml.find(text);
	}
}

TEST(XlsxRulesForAll, AreInTheSheet)
{
	// Twice: the second time the parts of the data bar have to be matched again
	std::string error;
	std::wstring file = L"ExampleFiles" + SEP + L"xlsx2bin" + SEP + L"rules_for_all.xlsx";
	for (int i = 0; i < 2; ++i)
	{
		const std::wstring bin    = GetWorkDir() + SEP + L"Editor.bin";
		const std::wstring saved  = GetWorkDir() + SEP + L"rules" + std::to_wstring(i) + L".xlsx";
		const std::wstring result = GetWorkDir() + SEP + L"rules" + std::to_wstring(i);
		ASSERT_TRUE(ConvertTo(file, bin, GetWorkDir(), error)) << error;
		ASSERT_TRUE(ConvertTo(bin, saved, GetWorkDir(), error)) << error;
		ASSERT_TRUE(Unpack(saved, result, error)) << error;
		file = saved;

		const std::string xml = ReadFileBytes(result + SEP + L"xl" + SEP + L"worksheets" + SEP + L"sheet1.xml");
		const size_t extensions = xml.rfind("<extLst>");
		ASSERT_NE(extensions, std::string::npos) << xml;
		const std::string sheet = xml.substr(0, extensions);
		const std::string ext   = xml.substr(extensions);

		EXPECT_EQ(Count(sheet, "<dataValidation "), 3u) << xml;
		EXPECT_EQ(Count(ext, "<x14:dataValidation "), 1u) << xml;
		EXPECT_TRUE(Has(ext, "Lists!$A$1:$A$3")) << xml;

		EXPECT_EQ(Count(sheet, "<cfRule "), 1u) << xml;
		EXPECT_TRUE(Has(sheet, "<cfvo type=\"min\"")) << xml;
		EXPECT_TRUE(Has(sheet, "<color rgb=\"FF638EC6\"")) << xml;
		EXPECT_EQ(Count(ext, "<x14:cfRule "), 1u) << xml;
		EXPECT_FALSE(Has(ext, "priority=")) << xml;
		EXPECT_TRUE(Has(ext, "<x14:cfvo type=\"autoMin\"")) << xml;
		EXPECT_TRUE(Has(ext, "<x14:negativeFillColor rgb=\"FFFF0000\"")) << xml;

		const std::string tag = "<x14:id>";
		const size_t id = sheet.find(tag);
		ASSERT_NE(id, std::string::npos) << xml;
		EXPECT_TRUE(Has(ext, "id=\"" + sheet.substr(id + tag.size(), 38) + "\"")) << xml;
	}
}
