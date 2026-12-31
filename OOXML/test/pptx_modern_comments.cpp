/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// Modern comments of PowerPoint have to get into Editor.bin, with replies the editor can show, and out of it again.
// Fixture: ExampleFiles/pptx2bin/modern_comments.py. See also PPTXFormat/test for their authors.

#include "common.h"

#include "../PPTXFormat/ModernComments.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <string>

namespace
{
	class PptxModernComments : public ::testing::Test
	{
	protected:
		void SetUp() override
		{
			const std::wstring source = L"ExampleFiles" FILE_SEPARATOR_STR L"pptx2bin" FILE_SEPARATOR_STR L"modern_comments.pptx";
			bin = GetWorkDir() + FILE_SEPARATOR_STR L"Editor.bin";
			const std::wstring pptx   = GetWorkDir() + FILE_SEPARATOR_STR L"result.pptx";
			const std::wstring dir    = GetWorkDir() + FILE_SEPARATOR_STR L"result";

			std::string error;
			ASSERT_TRUE(ConvertTo(source, bin, GetWorkDir(), error)) << error;
			ASSERT_TRUE(ConvertTo(bin, pptx, GetWorkDir(), error)) << error;
			ASSERT_TRUE(Unpack(pptx, dir, error)) << error;
			const std::wstring ppt = dir + FILE_SEPARATOR_STR L"ppt" FILE_SEPARATOR_STR;
			xml = ReadFileBytes(ppt + L"comments" FILE_SEPARATOR_STR L"modernComment1.xml");
			authors = ReadFileBytes(ppt + L"authors.xml");
			links = ReadFileBytes(ppt + L"comments" FILE_SEPARATOR_STR L"_rels" FILE_SEPARATOR_STR L"modernComment1.xml.rels");
		}
		void Has(const std::string& text) const
		{
			EXPECT_NE(xml.find(text), std::string::npos) << text << "\n" << xml;
		}

		std::wstring bin;
		std::string xml;
		std::string authors;
		std::string links;
	};
}

TEST_F(PptxModernComments, KeepsFormattedTextAndReactions)
{
	Has("<a:rPr b=\"1\" lang=\"da-DK\"></a:rPr><a:t>Bold &lt;1&gt;</a:t>");
	Has("<a:t> </a:t>");
	Has("Line two");
	Has("<p223:reactions");
	Has("xmlns:p223=\"http://schemas.microsoft.com/office/powerpoint/2022/03/main\"");
}

TEST_F(PptxModernComments, KeepsLinksInText)
{
	Has("<a:hlinkClick r:id=\"rId1\" tooltip=\"Read r:id\">");
	Has("<a:t>a r:id link</a:t>");
	Has("<a:hlinkClick r:id=\"rId2\">");
	EXPECT_NE(links.find("Id=\"rId1\""), std::string::npos) << links;
	EXPECT_NE(links.find("Target=\"https://example.com/x?a=1&amp;b=&quot;2&quot;#c\" TargetMode=\"External\""), std::string::npos) << links;
	EXPECT_NE(links.find("Target=\"mailto:anna@example.com?subject=a b\""), std::string::npos) << links;
	EXPECT_LT(links.find("https:"), links.find("mailto:")) << links;
}

TEST_F(PptxModernComments, KeepsRepliesInTheirComment)
{
	const size_t list = xml.find("<p188:replyLst>"), end = xml.find("</p188:replyLst>");
	ASSERT_NE(list, std::string::npos) << xml;
	EXPECT_LT(list, xml.find("First reply"));
	EXPECT_LT(xml.find("First reply"), xml.find("Second reply"));
	EXPECT_LT(xml.find("Second reply"), end);
	EXPECT_LT(end, xml.find("Bold"));
	Has("created=\"2026-10-16T10:02:00.789\"");
	Has("authorId=\"{33333333-0000-4000-8000-000000000003}\"");
}

TEST_F(PptxModernComments, KeepsTaskAndStatus)
{
	Has("status=\"resolved\"");
	Has("complete=\"50%\"");
	Has("title=\"Check this\"");
	Has("dueDate=\"2026-10-20T00:00:00.000\"");
}

TEST_F(PptxModernComments, AnchorsFollowTheNumberOfTheSlide)
{
	Has("<p188:pos x=\"1587500\" y=\"3175001\"/>");
	Has("<ac:spMk ");
	Has("sldId=\"256\"");
	EXPECT_EQ(xml.find("sldId=\"777\""), std::string::npos) << xml;
}

TEST_F(PptxModernComments, KeepsAuthorsWithTheSameName)
{
	EXPECT_NE(authors.find("userId=\"S::bo@example.com::2\""), std::string::npos) << authors;
	EXPECT_NE(authors.find("userId=\"S::bo2@example.com::3\""), std::string::npos) << authors;
	EXPECT_NE(authors.find("name=\"Anna &amp; Co\""), std::string::npos) << authors;
}

// The editor gives the authors of the file back in a record of their own (2), and knows comments by the name of the author
TEST_F(PptxModernComments, AuthorsComeBackFromTheEditor)
{
	std::string data = ReadFileBytes(bin);

	const std::string marker("\x01\x01\x00\x00\x00\x01\x00", 7); // the modern marker and the type of the list
	const size_t list = data.find(marker);
	ASSERT_NE(list, std::string::npos);
	data[list + marker.length() - 1] = 2;

	const auto Utf16 = [](const std::string& text)
	{
		std::string result;
		for (char c : text)
			result += std::string{c, '\0'};
		return result;
	};
	const size_t name = data.find(Utf16("Anna & Co"), data.find(Utf16("teamlab_data:")));
	ASSERT_NE(name, std::string::npos);
	data[name + 6] = 'e';
	std::ofstream(std::filesystem::path(bin), std::ios::binary).write(data.data(), data.size());

	const std::wstring pptx = GetWorkDir() + FILE_SEPARATOR_STR L"changed.pptx";
	const std::wstring dir  = GetWorkDir() + FILE_SEPARATOR_STR L"changed";
	std::string error;
	ASSERT_TRUE(ConvertTo(bin, pptx, GetWorkDir(), error)) << error;
	ASSERT_TRUE(Unpack(pptx, dir, error)) << error;
	const std::wstring ppt = dir + FILE_SEPARATOR_STR L"ppt" FILE_SEPARATOR_STR;
	const std::string changed = ReadFileBytes(ppt + L"authors.xml");
	xml = ReadFileBytes(ppt + L"comments" FILE_SEPARATOR_STR L"modernComment1.xml");

	EXPECT_NE(changed.find("userId=\"S::anna@example.com::1\""), std::string::npos) << changed;
	EXPECT_NE(changed.find("userId=\"S::bo2@example.com::3\""), std::string::npos) << changed;
	const size_t added = changed.find("name=\"Anne &amp; Co\"");
	ASSERT_NE(added, std::string::npos) << changed;
	const size_t id = changed.rfind("id=\"", added) + 4;
	Has("authorId=\"" + changed.substr(id, 38) + "\"");
}

TEST(PptxModernCommentData, IsReadAsTheEditorWritesIt)
{
	using namespace PPTX::ModernComments;

	const std::wstring data = WriteData({{User, L"a;b"}, {Name, L"\U0001F44D x"}, {Solved, L"1"}});
	EXPECT_EQ(data, L"teamlab_data:0;3;a;b;1;4;\U0001F44D x;2;1;1;");
	auto read = ReadData(data);
	EXPECT_EQ(read[User], L"a;b");
	EXPECT_EQ(read[Name], L"\U0001F44D x");
	EXPECT_EQ(read[Solved], L"1");
	EXPECT_TRUE(ReadData(L"teamlab_data:0;99").empty());
	EXPECT_TRUE(ReadData(L"").empty());
}

TEST(PptxModernCommentData, NewTextAndAnchor)
{
	using namespace PPTX::ModernComments;

	EXPECT_EQ(CreateBody(L"a<b\n\nc"), L"<p188:txBody><a:bodyPr/><a:lstStyle/><a:p><a:r><a:rPr/><a:t>a&lt;b</a:t></a:r></a:p><a:p/>"
		L"<a:p><a:r><a:rPr/><a:t>c</a:t></a:r></a:p></p188:txBody>");
	EXPECT_NE(CreateSlideAnchor(L"5", L"257").find(L"cId=\"5\" sldId=\"257\""), std::wstring::npos);
	EXPECT_EQ(CreateSlideAnchor(L"", L"257").find(L"cId"), std::wstring::npos);
	EXPECT_EQ(ToGuid(L"{abcdef00-0000-4000-8000-000000000001}"), L"{ABCDEF00-0000-4000-8000-000000000001}");
	EXPECT_EQ(ToGuid(L"author1"), L"");
}

// Fixture: ExampleFiles/pptx2bin/comment_authors.py
TEST(PptxComments, AuthorsKeepTheirAccount)
{
	const std::wstring dir = GetWorkDir() + FILE_SEPARATOR_STR;
	const std::wstring source = L"ExampleFiles" FILE_SEPARATOR_STR L"pptx2bin" FILE_SEPARATOR_STR L"comment_authors.pptx";
	std::string error;
	ASSERT_TRUE(ConvertTo(source, dir + L"Editor.bin", GetWorkDir(), error)) << error;
	ASSERT_TRUE(ConvertTo(dir + L"Editor.bin", dir + L"result.pptx", GetWorkDir(), error)) << error;
	ASSERT_TRUE(Unpack(dir + L"result.pptx", dir + L"result", error)) << error;
	const std::string xml = ReadFileBytes(dir + L"result" FILE_SEPARATOR_STR L"ppt" FILE_SEPARATOR_STR L"commentAuthors.xml");

	EXPECT_NE(xml.find("name=\"Anna &amp; Co\" initials=\"XY\" lastIdx=\"7\" clrIdx=\"4\"><p:extLst><p:ext uri=\"{19B8F6BF-5375-455C-9EA6-DF929625EA0E}\">"
					   "<p15:presenceInfo xmlns:p15=\"http://schemas.microsoft.com/office/powerpoint/2012/main\" "
					   "userId=\"S::anna@example.com::1 &amp; 2\" providerId=\"AD\"/></p:ext></p:extLst></p:cmAuthor>"), std::string::npos) << xml;
	EXPECT_EQ(Count(xml, "<p:extLst>"), 1u) << xml;
	EXPECT_EQ(Count(xml, "name=\"Bo Berg\" initials=\"BB\" lastIdx=\"1\" clrIdx=\"1\""), 1u) << xml;
}
