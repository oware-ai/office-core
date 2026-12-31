/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// docx -> Editor.bin -> docx. The sides of a picture that get text (wrapText) were always saved as "bothSides".

#include "common.h"

#include "../../Common/OfficeFileFormats.h"

#include <gtest/gtest.h>

#include <string>

namespace
{
	const std::wstring SEP = FILE_SEPARATOR_STR;
	const std::wstring DOCUMENT = L"word" + SEP + L"document.xml";

	void Replace(std::string& xml, const std::string& from, const std::string& to)
	{
		const size_t pos = xml.find(from);
		ASSERT_NE(pos, std::string::npos) << from;
		xml.replace(pos, from.size(), to);
	}
	// The inline picture of the fixture as a floating one
	std::string Float(std::string xml, const std::string& wrap)
	{
		Replace(xml, "<wp:inline>", "<wp:anchor distT=\"0\" distB=\"0\" distL=\"114300\" distR=\"114300\" simplePos=\"0\" relativeHeight=\"1\" "
									"behindDoc=\"0\" locked=\"0\" layoutInCell=\"1\" allowOverlap=\"1\"><wp:simplePos x=\"0\" y=\"0\"/>"
									"<wp:positionH relativeFrom=\"column\"><wp:posOffset>0</wp:posOffset></wp:positionH>"
									"<wp:positionV relativeFrom=\"paragraph\"><wp:posOffset>0</wp:posOffset></wp:positionV>");
		Replace(xml, "<wp:docPr", wrap + "<wp:docPr");
		Replace(xml, "</wp:inline>", "</wp:anchor>");
		return xml;
	}
	std::string Save(const std::string& wrap)
	{
		const std::wstring source = L"ExampleFiles" + SEP + L"docx2bin" + SEP + L"picture_nvpr.docx";
		const std::wstring dir = GetWorkDir();
		std::wstring file;
		std::string error;
		if (!TransformXlsxPart(source, DOCUMENT, [&wrap](const std::string& xml) { return Float(xml, wrap); }, file))
			return "";
		// TransformXlsxPart names its result .xlsx, the formats have to be given
		EXPECT_TRUE(ConvertTo(file, dir + SEP + L"Editor.bin", AVS_OFFICESTUDIO_FILE_DOCUMENT_DOCX, AVS_OFFICESTUDIO_FILE_CANVAS_WORD, dir, error)) << error;
		EXPECT_TRUE(ConvertTo(dir + SEP + L"Editor.bin", dir + SEP + L"result.docx", AVS_OFFICESTUDIO_FILE_CANVAS_WORD, AVS_OFFICESTUDIO_FILE_DOCUMENT_DOCX, dir, error)) << error;
		EXPECT_TRUE(Unpack(dir + SEP + L"result.docx", dir + SEP + L"result", error)) << error;
		return ReadFileBytes(dir + SEP + L"result" + SEP + DOCUMENT);
	}
}

TEST(DocxWrapText, KeepsTheSidesWithText)
{
	for (const std::string side : {"bothSides", "left", "right", "largest"})
	{
		const std::string square = Save("<wp:wrapSquare wrapText=\"" + side + "\"/>");
		EXPECT_NE(square.find("<wp:wrapSquare wrapText=\"" + side + "\""), std::string::npos) << square;

		const std::string tight = Save("<wp:wrapTight wrapText=\"" + side + "\"><wp:wrapPolygon edited=\"0\"><wp:start x=\"0\" y=\"0\"/>"
									   "<wp:lineTo x=\"0\" y=\"21600\"/><wp:lineTo x=\"21600\" y=\"21600\"/><wp:lineTo x=\"0\" y=\"0\"/></wp:wrapPolygon></wp:wrapTight>");
		EXPECT_NE(tight.find("<wp:wrapTight wrapText=\"" + side + "\""), std::string::npos) << tight;
	}
}
