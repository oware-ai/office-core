/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// The settings of a printer stay with their section, a frame stays locked, and rows and cells keep the parts of the
// table style. Fixture: ExampleFiles/docx2bin/page_settings.py.

#include "common.h"

#include <gtest/gtest.h>

#include <string>

TEST(DocxPageSettings, PrinterFrameAndTableParts)
{
	const std::wstring source = L"ExampleFiles" FILE_SEPARATOR_STR L"docx2bin" FILE_SEPARATOR_STR L"page_settings.docx";
	const std::wstring work = GetWorkDir();
	const std::wstring bin  = work + FILE_SEPARATOR_STR L"Editor.bin";
	const std::wstring docx = work + FILE_SEPARATOR_STR L"result.docx";
	const std::wstring dir  = work + FILE_SEPARATOR_STR L"result";
	const std::wstring word = dir + FILE_SEPARATOR_STR L"word" FILE_SEPARATOR_STR;

	std::string error;
	ASSERT_TRUE(ConvertTo(source, bin, work, error)) << error;
	ASSERT_TRUE(ConvertTo(bin, docx, work, error)) << error;
	ASSERT_TRUE(Unpack(docx, dir, error)) << error;
	const std::string xml  = ReadFileBytes(word + L"document.xml");
	const std::string rels = ReadFileBytes(word + L"_rels" FILE_SEPARATOR_STR L"document.xml.rels");

	const char* const names[]  = {"first", "second"};
	const char* const widths[] = {"w:w=\"11906\"", "w:w=\"12240\""};
	for (int i = 0; i < 2; ++i)
	{
		const size_t page = xml.find(widths[i]);
		ASSERT_NE(page, std::string::npos) << xml;
		const size_t start = xml.find("<w:printerSettings r:id=\"", page);
		ASSERT_NE(start, std::string::npos) << xml;
		const size_t id = xml.find('"', start) + 1;
		const std::string relation = "Id=\"" + xml.substr(id, xml.find('"', id) - id) + "\"";
		const size_t element = rels.rfind('<', rels.find(relation));
		ASSERT_NE(rels.find(relation), std::string::npos) << relation << "\n" << rels;
		const std::string link = rels.substr(element, rels.find('>', element) - element);
		EXPECT_NE(link.find("/relationships/printerSettings\""), std::string::npos) << link;

		const std::string target = "/word/printerSettings/printerSettings" + std::to_string(i + 1) + ".bin";
		EXPECT_NE(link.find(target), std::string::npos) << link;
		EXPECT_EQ(ReadFileBytes(word + L"printerSettings" FILE_SEPARATOR_STR L"printerSettings" + std::to_wstring(i + 1) + L".bin"),
				  std::string(1, '\0') + names[i] + " printer\xff");
	}
	const std::string types = ReadFileBytes(dir + FILE_SEPARATOR_STR L"[Content_Types].xml");
	EXPECT_EQ(Count(types, "wordprocessingml.printerSettings\""), 2u) << types;

	const size_t frame = xml.find("<w:framePr ");
	ASSERT_NE(frame, std::string::npos) << xml;
	EXPECT_NE(xml.substr(frame, xml.find('>', frame) - frame).find("w:anchorLock=\"true\""), std::string::npos) << xml;
	EXPECT_EQ(Count(xml, "<w:cnfStyle "), 2u) << xml;
	EXPECT_EQ(Count(xml, "<w:tcPr><w:cnfStyle "), 1u) << xml;
	EXPECT_EQ(Count(xml, "w:val=\"001000000000\"/><w:tcW "), 1u) << xml;
}
