/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// Ink and 3D models are shown as a picture in the editor. They have to be in the saved file, with that picture as the
// alternative. For presentations see pptx_kept_parts.cpp. Fixtures: ExampleFiles/docx2bin/kept_objects.py.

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
	// Twice: what was saved has to be readable too. Returns the folder of the last result
	std::wstring Save(std::wstring file, const std::wstring& extension)
	{
		std::wstring result;
		std::string error;
		for (int i = 0; i < 2; ++i)
		{
			const std::wstring dir = GetWorkDir() + SEP;
			result = dir + L"result";
			if (!ConvertTo(file, dir + L"Editor.bin", dir, error) || !ConvertTo(dir + L"Editor.bin", dir + L"saved" + extension, GetWorkDir(), error) ||
				!Unpack(dir + L"saved" + extension, result, error))
				ADD_FAILURE() << error;
			file = dir + L"saved" + extension;
		}
		return result + SEP;
	}
	std::string Attribute(const std::string& xml, const std::string& element, const std::string& name)
	{
		const size_t start = xml.find(name + "=\"", xml.find(element));
		if (std::string::npos == xml.find(element) || std::string::npos == start)
			return "";
		const size_t value = start + name.size() + 2;
		return xml.substr(value, xml.find('"', value) - value);
	}
	std::string Target(const std::string& rels, const std::string& id)
	{
		const size_t pos = rels.find("Id=\"" + id + "\"");
		if (id.empty() || std::string::npos == pos)
			return "";
		return Attribute(rels.substr(rels.rfind('<', pos)), "<Relationship", "Target");
	}
	std::wstring ToPath(const std::string& name)
	{
		std::wstring path;
		for (char c : name)
			path += '/' == c ? SEP : std::wstring(1, c);
		return path;
	}
}

TEST(KeptObjects, Document)
{
	const std::wstring dir = Save(L"ExampleFiles" + SEP + L"docx2bin" + SEP + L"kept_objects.docx", L".docx");
	const std::string xml   = ReadFileBytes(dir + L"word" + SEP + L"document.xml");
	const std::string rels  = ReadFileBytes(dir + L"word" + SEP + L"_rels" + SEP + L"document.xml.rels");
	const std::string types = ReadFileBytes(dir + L"[Content_Types].xml");

	EXPECT_EQ(Count(xml, "<mc:AlternateContent"), 2u) << xml;
	EXPECT_EQ(Count(xml, "<mc:Fallback>"), 2u) << xml;
	EXPECT_EQ(Count(xml, "<pic:pic"), 2u) << xml;
	EXPECT_EQ(Count(xml, "<w:drawing>"), 4u) << "Each object has its position\n" << xml;
	EXPECT_TRUE(Has(xml, "xmlns:wpi=\"http://schemas.microsoft.com/office/word/2010/wordprocessingInk\"")) << xml;

	const std::string ink = Target(rels, Attribute(xml, "<w14:contentPart ", "r:id"));
	EXPECT_TRUE(Has(ReadFileBytes(dir + L"word" + SEP + ToPath(ink)), "<inkml:trace>1 2, 3 4</inkml:trace>")) << ink;
	EXPECT_EQ(Count(types, "PartName=\"/word/" + ink + "\" ContentType=\"application/inkml+xml\""), 1u) << types;

	const std::string model = Target(rels, Attribute(xml, "<am3d:model3d ", "r:embed"));
	EXPECT_EQ(ReadFileBytes(dir + L"word" + SEP + ToPath(model)), "glTF of the model") << model;
	EXPECT_EQ(Count(types, "PartName=\"/word/" + model + "\" ContentType=\"model/gltf.binary\""), 1u) << types;
}

namespace
{
	// The data of the control with this name. Checks its shape, too
	std::string GetControlData(const std::wstring& dir, const std::string& name)
	{
		const std::wstring word = dir + L"word" + SEP;
		const std::string xml = ReadFileBytes(word + L"document.xml");
		const size_t pos = xml.find("w:name=\"" + name + "\"");
		if (std::string::npos == pos)
			return "No control in " + xml;
		const std::string control = xml.substr(xml.rfind('<', pos));
		EXPECT_TRUE(Has(xml, " id=\"" + Attribute(control, "<w:control ", "w:shapeid") + "\"")) << xml;

		const std::string part = Target(ReadFileBytes(word + L"_rels" + SEP + L"document.xml.rels"), Attribute(control, "<w:control ", "r:id"));
		EXPECT_EQ(part.substr(0, 8), "activeX/") << part;
		EXPECT_TRUE(Has(ReadFileBytes(dir + L"[Content_Types].xml"), "PartName=\"/word/" + part + "\" ContentType=\"application/vnd.ms-office.activeX+xml\""));
		const std::string ocx  = ReadFileBytes(word + ToPath(part));
		const std::string data = Target(ReadFileBytes(word + L"activeX" + SEP + L"_rels" + SEP + ToPath(part.substr(8)) + L".rels"), Attribute(ocx, "<ax:ocx ", "r:id"));
		return ReadFileBytes(word + L"activeX" + SEP + ToPath(data));
	}
}

TEST(KeptObjects, Controls)
{
	const std::wstring dir = Save(L"ExampleFiles" + SEP + L"docx2bin" + SEP + L"kept_objects.docx", L".docx");
	const std::string xml  = ReadFileBytes(dir + L"word" + SEP + L"document.xml");
	EXPECT_EQ(GetControlData(dir, "CheckBox1"), "settings of the control");
	EXPECT_TRUE(Has(xml, "<w:object w:dxaOrig=\"1440\" w:dyaOrig=\"480\">")) << xml;
	EXPECT_FALSE(Has(xml, "w:kept")) << xml;

	// Without a picture
	const std::wstring source = L"ExampleFiles" + SEP + L"activex_groupname" + SEP + L"groupname.docx";
	const std::wstring original = GetWorkDir() + SEP + L"source";
	std::string error;
	ASSERT_TRUE(Unpack(source, original, error)) << error;
	const std::wstring options = Save(source, L".docx");
	EXPECT_EQ(GetControlData(options, "OptionButton1"), ReadFileBytes(original + SEP + L"word" + SEP + L"activeX" + SEP + L"activeX1.bin"));
	EXPECT_EQ(GetControlData(options, "OptionButton2"), ReadFileBytes(original + SEP + L"word" + SEP + L"activeX" + SEP + L"activeX2.bin"));
}

TEST(KeptObjects, EmbeddedObjectBehindTheText)
{
	const std::wstring dir = Save(L"ExampleFiles" + SEP + L"docx2bin" + SEP + L"kept_objects.docx", L".docx");
	const std::string xml  = ReadFileBytes(dir + L"word" + SEP + L"document.xml");
	const size_t pos = xml.find("<o:OLEObject ");
	ASSERT_NE(pos, std::string::npos) << xml;
	const std::string shape = xml.substr(xml.rfind("<v:shape ", pos), pos - xml.rfind("<v:shape ", pos));
	EXPECT_EQ(Count(shape, "z-index:"), 1u) << shape;
	EXPECT_TRUE(Has(shape, "z-index:-251657216")) << shape;
	EXPECT_TRUE(Has(shape, "o:ole=\"\"")) << shape;

	const std::string part = Target(ReadFileBytes(dir + L"word" + SEP + L"_rels" + SEP + L"document.xml.rels"), Attribute(xml, "<o:OLEObject ", "r:id"));
	EXPECT_EQ(ReadFileBytes(dir + L"word" + SEP + ToPath(part)), "the object") << part;
}

TEST(KeptObjects, Sheet)
{
	const std::wstring dir = Save(L"ExampleFiles" + SEP + L"xlsx2bin" + SEP + L"kept_objects.xlsx", L".xlsx");
	const std::wstring drawings = dir + L"xl" + SEP + L"drawings" + SEP;
	const std::string xml   = ReadFileBytes(drawings + L"drawing1.xml");
	const std::string rels  = ReadFileBytes(drawings + L"_rels" + SEP + L"drawing1.xml.rels");
	const std::string types = ReadFileBytes(dir + L"[Content_Types].xml");

	EXPECT_EQ(Count(xml, "<mc:Fallback><xdr:pic>"), 1u) << xml;
	const std::string ink = Target(rels, Attribute(xml, "<xdr:contentPart ", "r:id"));
	ASSERT_EQ(ink.substr(0, 3), "../") << xml << rels;
	EXPECT_TRUE(Has(ReadFileBytes(dir + L"xl" + SEP + ToPath(ink.substr(3))), "<inkml:trace>1 2, 3 4</inkml:trace>")) << ink;
	EXPECT_EQ(Count(types, "PartName=\"/xl/" + ink.substr(3) + "\" ContentType=\"application/inkml+xml\""), 1u) << types;
}
