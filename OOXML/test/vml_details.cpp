/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// docx -> Editor.bin -> docx. Shapes of old documents (w:pict) become modern ones when they are read. What they have
// in common has to stay the same: names and texts, place, lines, fills, shadows, 3D settings and linked text boxes.

#include "common.h"

#include "../../Common/OfficeFileFormats.h"
#include "../../DesktopEditor/common/Directory.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

namespace
{
	std::string ReadText(const std::wstring& path)
	{
		std::ifstream file(std::filesystem::path(path), std::ios::binary);
		return std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
	}

	class VmlDetails : public ::testing::Test
	{
	public:
		static void SetUpTestSuite()
		{
			const std::wstring workDir = GetWorkDir();
			const std::wstring source = L"ExampleFiles" FILE_SEPARATOR_STR L"docx" FILE_SEPARATOR_STR L"vml_details.docx";
			const std::wstring bin = workDir + FILE_SEPARATOR_STR + L"Editor.bin";
			const std::wstring result = workDir + FILE_SEPARATOR_STR + L"result.docx";
			const std::wstring openDir = workDir + FILE_SEPARATOR_STR + L"open";
			const std::wstring saveDir = workDir + FILE_SEPARATOR_STR + L"save";
			NSDirectory::CreateDirectory(openDir);
			NSDirectory::CreateDirectory(saveDir);

			if (ConvertFile(CreateParamsFile(source, bin, openDir, 0, AVS_OFFICESTUDIO_FILE_CANVAS_WORD)) != 0 ||
				ConvertFile(CreateParamsFile(bin, result, saveDir, AVS_OFFICESTUDIO_FILE_CANVAS_WORD, AVS_OFFICESTUDIO_FILE_DOCUMENT_DOCX)) != 0)
			{
				error = "conversion failed";
				return;
			}
			const std::wstring resultDir = workDir + FILE_SEPARATOR_STR + L"result";
			if (!Unpack(result, resultDir, error))
				return;
			const std::wstring wordDir = resultDir + FILE_SEPARATOR_STR + L"word" + FILE_SEPARATOR_STR;
			document = ReadText(wordDir + L"document.xml");
			relations = ReadText(wordDir + L"_rels" + FILE_SEPARATOR_STR + L"document.xml.rels");
		}
		void SetUp() override
		{
			ASSERT_TRUE(error.empty()) << error;
		}

		// The modern drawing with this name
		static std::string Drawing(const std::string& name)
		{
			const size_t pos = document.find(" name=\"" + name + "\"");
			if (pos == std::string::npos)
				return "";
			const size_t start = document.rfind("<w:drawing", pos);
			return document.substr(start, document.find("</w:drawing>", pos) - start);
		}
		static void ExpectAll(const std::string& name, std::initializer_list<const char*> parts)
		{
			const std::string drawing = Drawing(name);
			ASSERT_FALSE(drawing.empty()) << name << " is missing";
			for (const char* part : parts)
				EXPECT_NE(drawing.find(part), std::string::npos) << name << " has no " << part << "\n" << drawing;
		}

		static std::string document;
		static std::string relations;
		static std::string error;
	};
	std::string VmlDetails::document;
	std::string VmlDetails::relations;
	std::string VmlDetails::error;
}

TEST_F(VmlDetails, NamesTextsAndLinks)
{
	ExpectAll("Names", {"descr=\"Fish &amp; chips\"", "tooltip=\"Tip\"", "tgtFrame=\"_blank\""});
	EXPECT_NE(relations.find("http://example.com/x"), std::string::npos) << relations;
	ExpectAll("Titled", {"title=\"A &quot;title&quot;\""});
	ExpectAll("Inline", {"<wp:inline", "descr=\"In line\""});
	ExpectAll("Group", {"descr=\"All\"", "name=\"Part\"", "descr=\"One\"", "hidden=\"1\"", "<a:chOff x=\"0\" y=\"500\"", "<a:chExt cx=\"2000\" cy=\"1000\""});
}

TEST_F(VmlDetails, SizeAndPlace)
{
	ExpectAll("Sized", {"<wp14:sizeRelH relativeFrom=\"margin\"><wp14:pctWidth>50000<", "<wp14:sizeRelV relativeFrom=\"topMargin\"><wp14:pctHeight>30000<"});
	ExpectAll("Placed", {"locked=\"1\"", "allowOverlap=\"0\"", "layoutInCell=\"0\"", "bwMode=\"gray\"", "noRot=\"1\"", "noChangeAspect=\"1\"", "noTextEdit=\"1\""});
	ExpectAll("Names", {"locked=\"0\"", "allowOverlap=\"1\"", "relativeHeight=\"101\""});
	// this one isn't an old shape
	ExpectAll("Modern", {"locked=\"1\"", "allowOverlap=\"0\""});
}

TEST_F(VmlDetails, ColoursAndLines)
{
	ExpectAll("Colours", {"<a:srgbClr val=\"F0F0F0\"", "<a:srgbClr val=\"000000\""});
	ExpectAll("Line", {"cmpd=\"thickThin\"", "<a:srgbClr val=\"123456\"", "<a:alpha val=\"50000\"", "<a:prstDash val=\"lgDashDot\""});
	ExpectAll("Pattern", {"<a:pattFill prst=\"wave\">", "<a:srgbClr val=\"0000FF\""});
	ExpectAll("Inset", {"algn=\"in\"", "<a:prstDash val=\"sysDot\""});
}

TEST_F(VmlDetails, FillsShadowsAnd3D)
{
	ExpectAll("Radial", {"<a:gradFill rotWithShape=\"1\"", "<a:fillToRect l=\"30%\" t=\"60%\" r=\"60%\" b=\"20%\""});
	ExpectAll("Down", {"dist=\"50800\" dir=\"5400000\""});
	ExpectAll("Skewed", {"sy=\"50000\"", "kx=\"-2453608\"", "algn=\"b\""});
	ExpectAll("Solid", {"<a:camera prst=\"legacyObliqueBottomLeft\"", "extrusionH=\"254000\"", "prstMaterial=\"legacyMetal\"", "<a:srgbClr val=\"334455\""});
}

TEST_F(VmlDetails, TextBoxes)
{
	ExpectAll("Vertical", {"vert=\"eaVert\""});
	ExpectAll("First", {"<wps:txbx id=\"10000\">", "linked"});
	ExpectAll("Second", {"<wps:linkedTxbx id=\"10000\" seq=\"1\""});
	ExpectAll("Third", {"<wps:linkedTxbx id=\"10000\" seq=\"2\""});
}

TEST_F(VmlDetails, CurvesAndLines)
{
	ExpectAll("Poly", {"<wp:posOffset>127000<", "<wp:posOffset>254000<", "<wp:extent cx=\"762000\" cy=\"381000\"/>"});
	ExpectAll("Curve", {"<wp:posOffset>127000<", "<wp:extent cx=\"1016000\" cy=\"762000\"/>", "<a:cubicBezTo>"});
	// a horizontal line is as wide as the text
	EXPECT_NE(document.find("<wp:extent cx=\"5731509\" cy=\"19050\"/>"), std::string::npos);
	// this one takes 40% of the width and stands on the right
	const size_t line = document.find("cx=\"2292603\" cy=\"19050\"");
	ASSERT_NE(line, std::string::npos);
	const size_t paragraph = document.rfind("</w:p>", line);
	EXPECT_NE(document.substr(paragraph, line - paragraph).find("<w:jc w:val=\"right\""), std::string::npos) << document.substr(paragraph, line - paragraph);
	ExpectAll("Miter", {"<a:miter lim=\"400000\">"});
}

TEST_F(VmlDetails, Pictures)
{
	ExpectAll("Grey", {"<a:grayscl"});
	ExpectAll("Mono", {"<a:biLevel thresh=\"50000\""});
	ExpectAll("Key", {"<a:clrFrom>", "<a:srgbClr val=\"FF0000\"", "<a:alpha val=\"0\""});
	ExpectAll("Linked", {"r:link=\""});
	EXPECT_NE(relations.find("file:///C:/Pictures/a.png"), std::string::npos) << relations;
}
