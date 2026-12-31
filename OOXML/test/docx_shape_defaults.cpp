/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// The settings of a document say how new shapes look, and that can be a picture. The editor doesn't use it, the file of the
// picture waits in the media folder. Fixture: ExampleFiles/docx2bin/shape_defaults.py.

#include "common.h"

#include "../../DesktopEditor/common/Directory.h"
#include "../../DesktopEditor/common/File.h"

#include <gtest/gtest.h>

#include <string>

namespace
{
	const std::wstring SEP = FILE_SEPARATOR_STR;

	// Through the editor. Returns the folder word of the saved file
	std::wstring Save(bool withPicture)
	{
		const std::wstring dir = GetWorkDir() + SEP, work = GetWorkDir();
		std::string error;
		EXPECT_TRUE(ConvertTo(L"ExampleFiles" + SEP + L"docx2bin" + SEP + L"shape_defaults.docx", dir + L"Editor.bin", work, error)) << error;
		const std::vector<std::wstring> files = NSDirectory::GetFiles(dir + L"media");
		EXPECT_EQ(files.size(), 1u);
		if (!withPicture && !files.empty())
			NSFile::CFileBinary::Remove(files[0]);
		EXPECT_TRUE(ConvertTo(dir + L"Editor.bin", dir + L"saved.docx", work, error)) << error;
		EXPECT_TRUE(Unpack(dir + L"saved.docx", dir + L"saved", error)) << error;
		return dir + L"saved" + SEP + L"word" + SEP;
	}
	std::string GetRelationship(const std::wstring& word, const std::string& id)
	{
		const std::string rels = ReadFileBytes(word + L"_rels" + SEP + L"settings.xml.rels");
		const size_t start = rels.rfind('<', rels.find("Id=\"" + id + "\""));
		return std::string::npos == start ? "no " + id + " in " + rels : rels.substr(start, rels.find('>', start) - start);
	}
}

TEST(DocxShapeDefaults, PictureOfNewShapes)
{
	const std::wstring word    = Save(true);
	const std::string settings = ReadFileBytes(word + L"settings.xml");
	EXPECT_EQ(Count(settings, "<w:hdrShapeDefaults>"), 1u) << settings;
	EXPECT_EQ(Count(settings, "<w:shapeDefaults>"), 1u) << settings;
	EXPECT_EQ(Count(settings, "<v:fill r:id=\"rId2\" o:title=\"Paper\" type=\"tile\""), 2u) << settings;

	const std::string picture = GetRelationship(word, "rId2");
	const std::string target  = XmlAttribute(picture, "Target");
	EXPECT_EQ(target.substr(0, 6), "media/") << picture;
	EXPECT_EQ(picture.find("TargetMode"), std::string::npos) << picture;
	EXPECT_EQ(ReadFileBytes(word + L"media" + SEP + std::wstring(target.begin() + 6, target.end())).substr(1, 3), "PNG") << target;
	EXPECT_EQ(Count(ReadFileBytes(word + L".." + SEP + L"[Content_Types].xml"), "Extension=\"png\""), 1u);
	EXPECT_NE(GetRelationship(word, "rId1").find("Letter.dotx\" TargetMode=\"External\""), std::string::npos) << GetRelationship(word, "rId1");
}

TEST(DocxShapeDefaults, PictureThatIsGone)
{
	const std::string picture = GetRelationship(Save(false), "rId2");
	EXPECT_NE(picture.find("Target=\"NULL\" TargetMode=\"External\""), std::string::npos) << "Without the relationship the file is invalid: " << picture;
}
