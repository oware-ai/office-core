/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// The editor changes only the text of a comment. The rest of its content has to stay as it is in the file.
// Fixture: ExampleFiles/docx2bin/comments.py.

#include "common.h"

#include "../../OOXML/Base/Base.h"
#include "../Binary/Document/BinReader/CommentText.h"

#include <gtest/gtest.h>

#include <string>

namespace
{
	const std::wstring P     = L"<w:p w14:paraId=\"00000001\"><w:pPr><w:pStyle w:val=\"CommentText\"/><w:tabs><w:tab w:val=\"left\" w:pos=\"1\"/></w:tabs></w:pPr>";
	const std::wstring REF   = L"<w:r><w:annotationRef/></w:r>";
	const std::wstring BOLD  = L"<w:r><w:rPr><w:b/></w:rPr>";
	const std::wstring SPACE = L"<w:t xml:space=\"preserve\">";
	const std::wstring END   = L"</w:t></w:r>";

	std::wstring Change(const std::wstring& xml, const std::wstring& from, const std::wstring& to)
	{
		return Writers::CCommentText::Change(xml, from, to);
	}
}

TEST(DocxCommentText, ChangesOneWord)
{
	const std::wstring start = P + REF + L"<w:r><w:t>Please </w:t></w:r>", end = L"<w:r><w:t> &amp; soon</w:t></w:r></w:p>";
	EXPECT_EQ(Change(start + BOLD + L"<w:t>check" + END + end, L"Please check & soon", L"Please correct & soon"),
			  start + BOLD + SPACE + L"correct" + END + end);
}

TEST(DocxCommentText, AddsAtTheEnd)
{
	const std::wstring link = L"<w:hyperlink r:id=\"rId1\"><w:r><w:t>here</w:t></w:r></w:hyperlink>";
	EXPECT_EQ(Change(P + link + L"</w:p>", L"here", L"here <now>\nor"),
			  P + link + L"<w:r>" + SPACE + L" &lt;now&gt;</w:t><w:br/>" + SPACE + L"or" + END + L"</w:p>") << "Not a part of the link";
	EXPECT_EQ(Change(P + BOLD + L"<w:t>a" + END + L"</w:p>", L"a", L"a\r\nb"),
			  P + BOLD + SPACE + L"a</w:t><w:br/>" + SPACE + L"b" + END + L"</w:p>");
	EXPECT_EQ(Change(P + REF + L"</w:p>", L"", L"new"), P + REF + L"<w:r>" + SPACE + L"new" + END + L"</w:p>");
}

TEST(DocxCommentText, TabsAndBreaks)
{
	const std::wstring link = L"<w:hyperlink r:id=\"rId1\"><w:r><w:t>here</w:t></w:r></w:hyperlink>";
	EXPECT_EQ(Change(P + link + BOLD + L"<w:tab/><w:t>b" + END + L"</w:p>", L"here b", L"here! b"),
			  P + link + BOLD + SPACE + L"!</w:t><w:tab/><w:t>b" + END + L"</w:p>");
	EXPECT_EQ(Change(P + BOLD + L"<w:t>a</w:t><w:br/><w:t>b" + END + L"</w:p>", L"a\nb", L"ab"),
			  P + BOLD + L"<w:t>a</w:t><w:t>b" + END + L"</w:p>");
}

TEST(DocxCommentText, SeveralParagraphs)
{
	const std::wstring second = L"<w:p w14:paraId=\"00000002\"><w:r><w:t>two</w:t></w:r></w:p>";
	const std::wstring first  = P + BOLD + L"<w:t>one" + END;
	EXPECT_EQ(Change(first + L"</w:p>" + second, L"one\ntwo", L"one 1\ntwo"), P + BOLD + SPACE + L"one 1" + END + L"</w:p>" + second);
	EXPECT_EQ(Change(first + L"</w:p>" + second, L"one\ntwo", L"onetwo"), first + L"<w:r><w:t>two</w:t></w:r></w:p>");
	EXPECT_EQ(Change(first + L"</w:p>" + second, L"one\ntwo", L"on2"), P + BOLD + SPACE + L"on2" + END + L"<w:r>" + SPACE + END + L"</w:p>");

	const std::wstring table = L"<w:tbl><w:tr><w:tc><w:tcPr/>" + second + L"</w:tc></w:tr></w:tbl>";
	EXPECT_EQ(Change(first + L"</w:p>" + table, L"one\ntwo", L"one\n2"), first + L"</w:p>" + L"<w:tbl><w:tr><w:tc><w:tcPr/><w:p w14:paraId=\"00000002\"><w:r>" + SPACE + L"2" + END + L"</w:p></w:tc></w:tr></w:tbl>");
	EXPECT_EQ(Change(first + L"</w:p>" + table, L"one\ntwo", L"onetwo"), L"") << "A paragraph can't be joined with one in a table";
}

TEST(DocxCommentText, ContentIsSavedAgain)
{
	const std::wstring SEP = FILE_SEPARATOR_STR;
	const std::wstring work = GetWorkDir();
	const std::wstring bin = work + SEP + L"Editor.bin", saved = work + SEP + L"saved.docx", result = work + SEP + L"saved";
	std::string error;
	ASSERT_TRUE(ConvertTo(L"ExampleFiles" + SEP + L"docx2bin" + SEP + L"comments.docx", bin, work, error)) << error;
	ASSERT_TRUE(ConvertTo(bin, saved, work, error)) << error;
	ASSERT_TRUE(Unpack(saved, result, error)) << error;

	std::string xml = ReadFileBytes(result + SEP + L"word" + SEP + L"comments.xml");
	const std::string fallbackEnd = "</mc:Fallback>";
	for (size_t start; (start = xml.find("<mc:Fallback>")) != std::string::npos;) // the copy for older versions
	{
		const size_t end = xml.find(fallbackEnd, start);
		ASSERT_NE(end, std::string::npos) << xml;
		xml.erase(start, end + fallbackEnd.length() - start);
	}
	for (const char* part : {"<w:b/>", "<w:i/>", "<w:strike/>", "<w:hyperlink ", "<w:tbl>", "<w:alias w:val=\"Choice\"",
		"prst=\"wedgeRectCallout\"", "<w:caps/>", "point</w:t>", "<w:numId w:val=\"7\"", "<o:OLEObject ", "prst=\"ellipse\""})
		EXPECT_EQ(Count(xml, part), 1u) << part << " in " << xml;
	EXPECT_EQ(Count(xml, "<w:bookmarkStart w:id=\"1000000\" w:name=\"_GoBack\""), 1u) << "Not the id of a bookmark in the document\n" << xml;
	EXPECT_EQ(Count(xml, "<w:bookmarkEnd w:id=\"1000000\""), 1u) << xml;
}

TEST(DocxCommentText, TextThatIsNotTheOne)
{
	EXPECT_EQ(Change(P + BOLD + L"<w:t>a" + END + L"</w:p>", L"b", L"c"), L"");
	EXPECT_EQ(Change(L"<w:p", L"", L"c"), L"");
}
