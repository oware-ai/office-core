/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// Parts that nothing in the content points to are kept in the media folder and are in the saved document again.
// Fixtures: ExampleFiles/docx2bin/kept_package.py.

#include "common.h"

#include "../../Common/OfficeFileFormats.h"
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
	std::wstring Save(std::wstring file, const std::wstring& extension, int format = 0)
	{
		std::wstring result;
		std::string error;
		for (int i = 0; i < 2; ++i)
		{
			const std::wstring dir = GetWorkDir() + SEP;
			result = dir + L"result";
			if (!ConvertTo(file, dir + L"Editor.bin", dir, error) || !ConvertTo(dir + L"Editor.bin", dir + L"saved" + extension, 0, format, GetWorkDir(), error) ||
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
	const std::string picture = RelTarget(ReadFileBytes(word + L"webextensions" + SEP + L"_rels" + SEP + L"webextension1.xml.rels"), "rId1");
	EXPECT_TRUE(Has(picture, "/word/media/keptpicture")) << picture;
	EXPECT_EQ(ReadFileBytes(dir + std::wstring(picture.begin() + 1, picture.end())), "picture of the pane");
	EXPECT_TRUE(Has(ReadFileBytes(word + L"documenttasks" + SEP + L"documenttasks1.xml"), "<t:Comment id=\"123456\"/>"));
	EXPECT_EQ(Count(ReadFileBytes(word + L"_rels" + SEP + L"document.xml.rels"), "relationships/documenttasks\""), 1u);

	const std::string document = ReadFileBytes(word + L"_rels" + SEP + L"document.xml.rels");
	EXPECT_EQ(Count(document, "Target=\"/word/customizations.xml\""), 1u) << document;
	EXPECT_TRUE(Has(ReadFileBytes(word + L"customizations.xml"), "wne:fciName=\"Bold\""));

	// The converter has a part of its own for these
	EXPECT_EQ(Count(document, "/relationships/webSettings\""), 1u) << document;
	EXPECT_EQ(Count(types, "wordprocessingml.webSettings+xml"), 1u) << types;
	EXPECT_TRUE(Has(ReadFileBytes(word + L"webSettings.xml"), "<w:div w:id=\"15079\">"));

	const std::string settings = ReadFileBytes(word + L"_rels" + SEP + L"customizations.xml.rels");
	EXPECT_EQ(Count(settings, "Target=\"/word/attachedToolbars.bin\""), 1u) << settings;
	EXPECT_EQ(ReadFileBytes(word + L"attachedToolbars.bin"), "the toolbars");
}

TEST(KeptPackage, Ribbon)
{
	const std::wstring dir = Save(L"ExampleFiles" + SEP + L"docx2bin" + SEP + L"kept_package.docx", L".docx");
	const std::wstring ribbon = dir + L"customUI" + SEP;
	const std::string package = ReadFileBytes(dir + L"_rels" + SEP + L".rels");

	EXPECT_EQ(Count(package, "office/2006/relationships/ui/extensibility\" Target=\"/customUI/customUI.xml\""), 1u) << package;
	EXPECT_EQ(Count(package, "office/2007/relationships/ui/extensibility\" Target=\"/customUI/customUI14.xml\""), 1u) << package;
	EXPECT_EQ(Count(package, "relationships/ui/userCustomization\" Target=\"/userCustomization/customUI.xml\""), 1u) << package;

	EXPECT_TRUE(Has(ReadFileBytes(ribbon + L"customUI.xml"), "onLoad=\"Macro\""));
	EXPECT_TRUE(Has(ReadFileBytes(ribbon + L"customUI14.xml"), "label=\"New letter\" image=\"logo\""));
	const std::string pictures = ReadFileBytes(ribbon + L"_rels" + SEP + L"customUI14.xml.rels");
	EXPECT_TRUE(Has(pictures, "Id=\"logo\"") && Has(pictures, "Target=\"/customUI/images/logo.png\"")) << pictures;
	EXPECT_EQ(ReadFileBytes(ribbon + L"images" + SEP + L"logo.png"), "picture of the button");
	EXPECT_TRUE(Has(ReadFileBytes(dir + L"userCustomization" + SEP + L"customUI.xml"), "mso:FilePrintQuick"));
}

TEST(KeptPackage, SignaturesOfMacros)
{
	const std::wstring source = L"ExampleFiles" + SEP + L"docx2bin" + SEP + L"kept_macros.docm";
	const std::wstring word = Save(source, L".docm", AVS_OFFICESTUDIO_FILE_DOCUMENT_DOCM) + L"word" + SEP;
	EXPECT_EQ(ReadFileBytes(word + L"vbaProject.bin"), "the macros");
	EXPECT_EQ(ReadFileBytes(word + L"vbaProjectSignature.bin"), "signature 1");
	EXPECT_EQ(ReadFileBytes(word + L"vbaProjectSignatureAgile.bin"), "signature 2");
	EXPECT_EQ(ReadFileBytes(word + L"vbaProjectSignatureV3.bin"), "signature 3");
	const std::string macros = ReadFileBytes(word + L"_rels" + SEP + L"vbaProject.bin.rels");
	EXPECT_EQ(Count(macros, "/relationships/vbaProjectSignature\" Target=\"/word/vbaProjectSignature.bin\""), 1u) << macros;
	EXPECT_EQ(Count(macros, "/relationships/vbaProjectSignatureAgile\" Target=\"/word/vbaProjectSignatureAgile.bin\""), 1u) << macros;
	EXPECT_EQ(Count(macros, "/relationships/vbaProjectSignatureV3\" Target=\"/word/vbaProjectSignatureV3.bin\""), 1u) << macros;

	// Without the macros there is nothing to sign
	const std::wstring plain = Save(source, L".docx");
	EXPECT_FALSE(NSFile::CFileBinary::Exists(plain + L"word" + SEP + L"vbaProject.bin"));
	EXPECT_FALSE(NSFile::CFileBinary::Exists(plain + L"word" + SEP + L"vbaProjectSignature.bin"));
	EXPECT_FALSE(Has(ReadFileBytes(plain + L"[Content_Types].xml"), "vbaProjectSignature"));
}

TEST(KeptPackage, DataModel)
{
	const std::wstring dir = Save(L"ExampleFiles" + SEP + L"xlsx2bin" + SEP + L"kept_package.xlsx", L".xlsx");
	EXPECT_EQ(ReadFileBytes(dir + L"xl" + SEP + L"model" + SEP + L"item.data"), "the data model");

	const std::wstring book = dir + L"xl" + SEP;
	EXPECT_TRUE(Has(ReadFileBytes(book + L"python.xml"), "<pythonScript><code>xl(\"%P2%\") * 2</code>"));
	EXPECT_TRUE(Has(ReadFileBytes(book + L"worksheets" + SEP + L"sheet1.xml"), "_xlfn._xlws.PY(0,1,A1)"));
	EXPECT_EQ(ReadFileBytes(book + L"customData" + SEP + L"item1.data"), "data of an add-in");
	const std::string images = ReadFileBytes(book + L"richData" + SEP + L"_rels" + SEP + L"rdRichValueWebImage.xml.rels");
	EXPECT_TRUE(Has(images, "Target=\"https://example.com/a.png?b=1&amp;c=2\" TargetMode=\"External\"")) << images;
	EXPECT_TRUE(Has(images, "_image1.png\"")) << images;

	const std::string workbook = ReadFileBytes(dir + L"xl" + SEP + L"workbook.xml");
	EXPECT_EQ(Count(workbook, " uri=\"{FCE2AD5D-F65C-4FA6-A056-5C36A1767C68}\""), 1u) << workbook;
	EXPECT_EQ(Count(workbook, "<x15:modelTable id=\"Sales_1\" name=\"Sales\""), 1u) << workbook;

	const std::string rels = ReadFileBytes(dir + L"xl" + SEP + L"_rels" + SEP + L"workbook.xml.rels");
	EXPECT_EQ(Count(rels, "Target=\"/xl/model/item.data\""), 1u) << rels;
}
