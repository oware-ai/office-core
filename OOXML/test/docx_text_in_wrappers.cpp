/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// docx -> Editor.bin -> docx. Text inside w:ruby and w:customXml was lost.

#include "common.h"

#include "../../Common/OfficeFileFormats.h"

#include <gtest/gtest.h>

#include <string>

namespace
{
	const std::wstring SEP = FILE_SEPARATOR_STR;
	const std::wstring DOCUMENT = L"word" + SEP + L"document.xml";

	bool Has(const std::string& xml, const std::string& text)
	{
		return std::string::npos != xml.find(text);
	}
	std::string Save(const std::string& body)
	{
		const std::wstring source = L"ExampleFiles" + SEP + L"docx2bin" + SEP + L"picture_nvpr.docx";
		const std::wstring dir = GetWorkDir();
		std::wstring file;
		std::string error;
		auto addBody = [&body](std::string xml)
		{
			const size_t pos = xml.find("<w:body>");
			EXPECT_NE(pos, std::string::npos);
			return std::string::npos == pos ? xml : xml.insert(pos + 8, body);
		};
		if (!TransformXlsxPart(source, DOCUMENT, addBody, file))
			return "";
		// TransformXlsxPart names its result .xlsx, the formats have to be given
		EXPECT_TRUE(ConvertTo(file, dir + SEP + L"Editor.bin", AVS_OFFICESTUDIO_FILE_DOCUMENT_DOCX, AVS_OFFICESTUDIO_FILE_CANVAS_WORD, dir, error)) << error;
		EXPECT_TRUE(ConvertTo(dir + SEP + L"Editor.bin", dir + SEP + L"result.docx", AVS_OFFICESTUDIO_FILE_CANVAS_WORD, AVS_OFFICESTUDIO_FILE_DOCUMENT_DOCX, dir, error)) << error;
		EXPECT_TRUE(Unpack(dir + SEP + L"result.docx", dir + SEP + L"result", error)) << error;
		return ReadFileBytes(dir + SEP + L"result" + SEP + DOCUMENT);
	}
	std::string Ruby(const std::string& base)
	{
		return "<w:p><w:r><w:t>before</w:t></w:r><w:r><w:rPr><w:b/></w:rPr><w:ruby><w:rubyPr><w:rubyAlign w:val=\"distributeSpace\"/>"
			   "<w:hps w:val=\"10\"/><w:hpsRaise w:val=\"18\"/><w:hpsBaseText w:val=\"21\"/><w:lid w:val=\"ja-JP\"/></w:rubyPr>"
			   "<w:rt><w:r><w:rPr><w:sz w:val=\"10\"/></w:rPr><w:t>above &amp; over</w:t></w:r></w:rt>"
			   "<w:rubyBase>" + base + "</w:rubyBase></w:ruby></w:r><w:r><w:t>after</w:t></w:r></w:p>";
	}
}

TEST(DocxTextInWrappers, KeepsRuby)
{
	const std::string xml = Save(Ruby("<w:r><w:rPr><w:i/></w:rPr><w:t>base &lt;1&gt;</w:t></w:r>"));
	ASSERT_EQ(Count(xml, "<w:ruby>"), 1u) << xml;
	EXPECT_EQ(Count(xml, "base &lt;1&gt;"), 1u) << xml;

	const size_t start = xml.find("<w:ruby>");
	const std::string ruby = xml.substr(start, xml.find("</w:ruby>") - start);
	EXPECT_TRUE(Has(ruby, "<w:rubyPr><w:rubyAlign w:val=\"distributeSpace\"/><w:hps w:val=\"10\"/><w:hpsRaise w:val=\"18\"/>"
						  "<w:hpsBaseText w:val=\"21\"/><w:lid w:val=\"ja-JP\"/></w:rubyPr>")) << ruby;
	EXPECT_LT(ruby.find("above &amp; over"), ruby.find("<w:rubyBase>")) << ruby;
	EXPECT_GT(ruby.find("base &lt;1&gt;"), ruby.find("<w:rubyBase>")) << ruby;
	EXPECT_LT(xml.find("before"), start) << xml;
	EXPECT_GT(xml.find("after"), start) << xml;
}
TEST(DocxTextInWrappers, KeepsRubyWithSeveralRuns)
{
	const std::string xml = Save(Ruby("<w:r><w:t>first</w:t></w:r><w:r><w:rPr><w:u w:val=\"single\"/></w:rPr><w:t>second</w:t></w:r>"));
	EXPECT_EQ(Count(xml, "<w:ruby>"), 1u) << xml;
	EXPECT_EQ(Count(xml, "first"), 1u) << xml;
	EXPECT_EQ(Count(xml, "second"), 1u) << xml;
}
TEST(DocxTextInWrappers, KeepsTheTextOfOtherRubies)
{
	const std::string xml = Save(Ruby("<w:hyperlink w:anchor=\"there\"><w:r><w:t>linked</w:t></w:r></w:hyperlink>"));
	EXPECT_EQ(Count(xml, "linked"), 1u) << xml;
}
TEST(DocxTextInWrappers, KeepsTheTextOfCustomXml)
{
	const std::string start = "<w:customXml w:uri=\"urn:x\" w:element=\"e\"><w:customXmlPr><w:attr w:name=\"n\" w:val=\"v\"/></w:customXmlPr>";
	const std::string end = "</w:customXml>";
	auto cell = [](const std::string& text) { return "<w:tc><w:tcPr><w:tcW w:w=\"2000\" w:type=\"dxa\"/></w:tcPr><w:p><w:r><w:t>" + text + "</w:t></w:r></w:p></w:tc>"; };
	const std::string xml = Save(
		"<w:p>" + start + "<w:r><w:t>inline text</w:t></w:r>" + end + "</w:p>" +
		start + "<w:p><w:r><w:t>block text</w:t></w:r></w:p>" + start + "<w:p><w:r><w:t>nested text</w:t></w:r></w:p>" + end + end +
		"<w:tbl><w:tblPr/><w:tblGrid><w:gridCol w:w=\"2000\"/><w:gridCol w:w=\"2000\"/></w:tblGrid>" +
		start + "<w:tr>" + cell("row text") + cell("second") + "</w:tr>" + end +
		"<w:tr>" + start + cell("cell text") + end + cell("fourth") + "</w:tr></w:tbl>");
	for (const std::string text : {"inline text", "block text", "nested text", "row text", "cell text"})
		EXPECT_EQ(Count(xml, text), 1u) << text << xml;
	EXPECT_EQ(Count(xml, "<w:tr>") + Count(xml, "<w:tr "), 2u) << xml;
}
