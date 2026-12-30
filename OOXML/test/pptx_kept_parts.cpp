/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// Parts of a presentation that the editor doesn't use have to get into Editor.bin and out of it again.
// Fixture: ExampleFiles/pptx2bin/kept_parts.py.

#include "common.h"
#include "../../DesktopEditor/common/Directory.h"
#include "../../DesktopEditor/common/File.h"

#include <gtest/gtest.h>

#include <string>

namespace
{
	class PptxKeptParts : public ::testing::Test
	{
	protected:
		void SetUp() override
		{
			const std::wstring source = L"ExampleFiles" FILE_SEPARATOR_STR L"pptx2bin" FILE_SEPARATOR_STR L"kept_parts.pptx";
			const std::wstring bin    = GetWorkDir() + FILE_SEPARATOR_STR L"Editor.bin";
			const std::wstring pptx   = GetWorkDir() + FILE_SEPARATOR_STR L"result.pptx";
			dir = GetWorkDir() + FILE_SEPARATOR_STR L"result";

			std::string error;
			ASSERT_TRUE(ConvertTo(source, bin, GetWorkDir(), error)) << error;
			ASSERT_TRUE(ConvertTo(bin, pptx, GetWorkDir(), error)) << error;
			ASSERT_TRUE(Unpack(pptx, dir, error)) << error;
		}
		std::string Part(const std::wstring& path) const
		{
			return ReadFileBytes(dir + FILE_SEPARATOR_STR L"ppt" FILE_SEPARATOR_STR + path);
		}
		static bool Has(const std::string& xml, const std::string& text)
		{
			return std::string::npos != xml.find(text);
		}

		std::wstring dir;
	};
}

TEST_F(PptxKeptParts, CustomShowsPointToTheirSlides)
{
	const std::string xml  = Part(L"presentation.xml");
	const std::string rels = Part(L"_rels" FILE_SEPARATOR_STR L"presentation.xml.rels");
	const size_t first  = xml.find("<p:custShow name=\"Short &amp; sweet\" id=\"0\">");
	const size_t second = xml.find("<p:custShow name=\"Two\" id=\"3\">");
	ASSERT_NE(first, std::string::npos) << xml;
	ASSERT_NE(second, std::string::npos) << xml;

	const size_t slide = xml.find("<p:sld ", first);
	EXPECT_EQ(RelTarget(rels, XmlAttribute(xml, "r:id", slide)), "slides/slide2.xml");
	EXPECT_EQ(RelTarget(rels, XmlAttribute(xml, "r:id", xml.find("<p:sld ", slide + 1))), "slides/slide1.xml");
	EXPECT_EQ(RelTarget(rels, XmlAttribute(xml, "r:id", xml.find("<p:sld ", second))), "slides/slide1.xml");
}

TEST_F(PptxKeptParts, SectionsPointToTheirSlides)
{
	const std::string xml = Part(L"presentation.xml");
	const size_t intro = xml.find("name=\"Intro\"");
	const size_t rest  = xml.find("name=\"Rest &amp; end\"");
	ASSERT_NE(std::string::npos, intro);
	ASSERT_NE(std::string::npos, rest);
	EXPECT_LT(intro, xml.find("p14:sldId id=\"256\""));
	EXPECT_LT(rest, xml.find("p14:sldId id=\"257\"")) << "The slide had id 999, slides are numbered again on saving";
}

TEST_F(PptxKeptParts, SettingsKeepTheirXmlAndNamespaces)
{
	const std::string presentation = Part(L"presentation.xml");
	EXPECT_TRUE(Has(presentation, "<p:photoAlbum bw=\"1\"")) << presentation;
	EXPECT_TRUE(Has(presentation, "<p:kinsoku lang=\"ja-JP\"")) << presentation;
	EXPECT_TRUE(Has(presentation, "<p:modifyVerifier ")) << presentation;
	EXPECT_TRUE(Has(presentation, "<p15:sldGuideLst")) << presentation;
	// Declared at the root of the source
	EXPECT_TRUE(Has(presentation, "xmlns:p15=\"http://schemas.microsoft.com/office/powerpoint/2012/main\"")) << presentation;

	const std::string properties = Part(L"presProps.xml");
	EXPECT_TRUE(Has(properties, "<p:prnPr prnWhat=\"handouts3\"")) << properties;
	EXPECT_TRUE(Has(properties, "<p14:laserClr>")) << properties;
	EXPECT_TRUE(Has(properties, "<p:clrMru><a:srgbClr val=\"CCFFCC\"/>")) << properties;
	EXPECT_TRUE(Has(properties, "<p14:defaultImageDpi val=\"32767\"/>")) << properties;
	EXPECT_LT(properties.find("<p:prnPr"), properties.find("<p:showPr"));
	EXPECT_LT(properties.find("</p:showPr>"), properties.find("<p:clrMru>"));
}

TEST_F(PptxKeptParts, MastersAreWritten)
{
	const std::string master = Part(L"slideMasters" FILE_SEPARATOR_STR L"slideMaster1.xml");
	EXPECT_TRUE(Has(master, "<p:fade")) << "transition of the master";
	EXPECT_TRUE(Has(master, "presetClass=\"entr\"")) << "animation of the master";
	EXPECT_LT(master.find("</p:sldLayoutIdLst>"), master.find("<p:transition"));
	EXPECT_TRUE(Has(master, "pos=\"777\"")) << "guide of the master";

	const std::string layout = Part(L"slideLayouts" FILE_SEPARATOR_STR L"slideLayout2.xml");
	EXPECT_TRUE(Has(layout, "presetClass=\"entr\"")) << "animation of the layout";
	EXPECT_TRUE(Has(layout, "pos=\"888\"")) << "guide of the layout";

	EXPECT_TRUE(Has(Part(L"handoutMasters" FILE_SEPARATOR_STR L"handoutMaster1.xml"), "HANDOUT HEADER"));
	// Only the relationship says that there is a notes master
	EXPECT_FALSE(Part(L"notesMasters" FILE_SEPARATOR_STR L"notesMaster1.xml").empty());
	EXPECT_TRUE(Has(Part(L"presentation.xml"), "<p:notesMasterIdLst>"));
}

TEST_F(PptxKeptParts, ThemesKeepTheirFamilyAndOwnColours)
{
	const std::string theme = Part(L"theme" FILE_SEPARATOR_STR L"theme1.xml");
	EXPECT_TRUE(Has(theme, "<a:custClr name=\"Brand\"><a:srgbClr val=\"13579B\"/></a:custClr>")) << theme;
	EXPECT_TRUE(Has(theme, "<thm15:themeFamily ")) << theme;
	// The empty name lets Office choose a font for the language
	EXPECT_TRUE(Has(theme, "<a:ea typeface=\"\"")) << theme;
	EXPECT_TRUE(Has(theme, "<a:cs typeface=\"\"")) << theme;
	EXPECT_LT(theme.find("</a:objectDefaults>"), theme.find("<a:custClrLst>"));
	EXPECT_LT(theme.find("</a:custClrLst>"), theme.find("<a:extLst><a:ext uri=\"{05A4C25C"));
}

TEST_F(PptxKeptParts, ShapesKeepWhatTheEditorDoesNotDraw)
{
	const std::string slide = Part(L"slides" FILE_SEPARATOR_STR L"slide2.xml");
	const size_t shape = slide.find("name=\"Cube\"");
	ASSERT_NE(shape, std::string::npos) << slide;
	EXPECT_NE(slide.find("<adec:decorative ", shape), std::string::npos) << slide;
	EXPECT_NE(slide.find("<a:camera prst=\"isometricTopUp\"", shape), std::string::npos) << slide;
	EXPECT_NE(slide.find("extrusionH=\"762000\"", shape), std::string::npos) << slide;
}

TEST_F(PptxKeptParts, ShapesKeepWhatWasTurnedOff)
{
	const std::string slide = Part(L"slides" FILE_SEPARATOR_STR L"slide2.xml");
	const size_t shape = slide.find("name=\"Cube\"");
	ASSERT_NE(shape, std::string::npos) << slide;
	const std::string properties = slide.substr(shape, slide.find("</p:spPr>", shape) - shape);
	EXPECT_LT(properties.find("</a:sp3d>"), properties.find("<a14:hiddenLine ")) << properties;
	EXPECT_TRUE(Has(properties, "w=\"9525\"")) << properties;
	EXPECT_TRUE(Has(properties, "<a14:hiddenEffects ")) << properties;
	EXPECT_TRUE(Has(properties, "dist=\"35921\"")) << properties;
	const std::string rels = Part(L"slides" FILE_SEPARATOR_STR L"_rels" FILE_SEPARATOR_STR L"slide2.xml.rels");
	EXPECT_EQ(RelTarget(rels, XmlAttribute(slide, "r:embed", slide.find("<a14:hiddenFill "))), "../media/keptimage1.png") << properties << rels;
	EXPECT_TRUE(Has(Part(L"handoutMasters" FILE_SEPARATOR_STR L"handoutMaster1.xml"), "<a:fillRect"));
}

TEST_F(PptxKeptParts, PicturesKeepTheirOriginalAndLink)
{
	const std::string slide = Part(L"slides" FILE_SEPARATOR_STR L"slide2.xml");
	const std::string rels  = Part(L"slides" FILE_SEPARATOR_STR L"_rels" FILE_SEPARATOR_STR L"slide2.xml.rels");
	const size_t start = slide.find("name=\"Original\"");
	ASSERT_NE(start, std::string::npos) << slide;
	const std::string picture = slide.substr(start, slide.find("</p:pic>", start) - start);

	for (const char* text : {"preferRelativeResize=\"0\"", "noChangeArrowheads=\"1\"", "dpi=\"150\"", "cstate=\"print\"", "<a14:artisticBlur", "<a14:useLocalDpi "})
		EXPECT_TRUE(Has(picture, text)) << text << " in " << picture;
	EXPECT_LT(picture.find("<a:grayscl"), picture.find("<a:extLst")) << picture;
	EXPECT_EQ(RelTarget(rels, XmlAttribute(picture, "r:link", 0)), "file:///C:\\Pictures\\a%20&amp;%20b.png") << rels;
	EXPECT_EQ(RelTarget(rels, XmlAttribute(picture, "r:embed", picture.find("<a14:imgLayer "))), "../media/keptphoto1.wdp") << rels;
	EXPECT_EQ(Part(L"media" FILE_SEPARATOR_STR L"keptphoto1.wdp"), "the original");
	EXPECT_TRUE(Has(ReadFileBytes(dir + FILE_SEPARATOR_STR L"[Content_Types].xml"), "\"image/vnd.ms-photo\""));
}

TEST_F(PptxKeptParts, ViewKeepsItsPanes)
{
	const std::string view = Part(L"viewProps.xml");
	const size_t normal = view.find("<p:normalViewPr");
	ASSERT_NE(normal, std::string::npos) << view;
	const std::string element = view.substr(normal, view.find('>', normal) - normal);
	for (const char* attribute : {"showOutlineIcons=\"0\"", "snapVertSplitter=\"1\"", "vertBarState=\"minimized\"", "horzBarState=\"maximized\"", "preferSingleView=\"1\""})
		EXPECT_TRUE(Has(element, attribute)) << attribute << " in " << element;
}

TEST_F(PptxKeptParts, TagsStayWithTheirShapeAndSlide)
{
	const std::string slide = Part(L"slides" FILE_SEPARATOR_STR L"slide2.xml");
	const std::string rels  = Part(L"slides" FILE_SEPARATOR_STR L"_rels" FILE_SEPARATOR_STR L"slide2.xml.rels");
	ASSERT_EQ(Count(slide, "<p:tags "), 2u) << slide;

	const size_t ofShape = slide.find("<p:tags ");
	const size_t ofSlide = slide.find("<p:tags ", ofShape + 1);
	EXPECT_LT(ofShape, slide.find("</p:spTree>"));
	EXPECT_GT(ofSlide, slide.find("</p:spTree>"));

	const auto getTags = [&](const std::string& xml, const std::string& rels, size_t pos)
	{
		const std::string target = RelTarget(rels, XmlAttribute(xml, "r:id", pos)); // ../tags/tag1.xml
		const size_t slash = target.rfind('/');
		if (std::string::npos == slash)
			return std::string();
		const std::string name = target.substr(slash + 1);
		EXPECT_EQ(Count(ReadFileBytes(dir + FILE_SEPARATOR_STR L"[Content_Types].xml"), "PartName=\"/ppt/tags/" + name + "\""), 1u);
		return Part(L"tags" FILE_SEPARATOR_STR + std::wstring(name.begin(), name.end()));
	};
	EXPECT_TRUE(Has(getTags(slide, rels, ofShape), "val=\"of the shape &amp; more\"")) << rels;
	EXPECT_TRUE(Has(getTags(slide, rels, ofSlide), "val=\"of the slide\"")) << rels;

	const std::string presentation = Part(L"presentation.xml");
	const size_t ofAll = presentation.find("<p:tags ");
	ASSERT_NE(ofAll, std::string::npos) << presentation;
	EXPECT_TRUE(Has(presentation, "<p:custDataLst><p:tags ")) << presentation;
	EXPECT_LT(ofAll, presentation.find("<p:kinsoku"));
	EXPECT_TRUE(Has(getTags(presentation, Part(L"_rels" FILE_SEPARATOR_STR L"presentation.xml.rels"), ofAll), "val=\"of the presentation\""));
}

TEST_F(PptxKeptParts, TransitionsKeepTheirEffectAndSound)
{
	const std::string xml  = Part(L"slides" FILE_SEPARATOR_STR L"slide2.xml");
	const std::string rels = Part(L"slides" FILE_SEPARATOR_STR L"_rels" FILE_SEPARATOR_STR L"slide2.xml.rels");
	EXPECT_EQ(Count(xml, "<p15:prstTrans prst=\"curtains\""), 1u) << xml;
	EXPECT_TRUE(Has(xml, "p14:dur=\"6000\"")) << xml;
	EXPECT_TRUE(Has(xml, "xmlns:p15=\"http://schemas.microsoft.com/office/powerpoint/2012/main\"")) << xml;
	EXPECT_EQ(Count(xml, "<p:snd "), 2u) << xml;

	const std::string target = RelTarget(rels, XmlAttribute(xml, "r:embed", xml.find("<p:snd ")));
	ASSERT_EQ(target.compare(0, 9, "../media/"), 0) << target;
	EXPECT_EQ(Part(L"media" FILE_SEPARATOR_STR + std::wstring(target.begin() + 9, target.end())), "RIFF of the bell");
	EXPECT_TRUE(Has(ReadFileBytes(dir + FILE_SEPARATOR_STR L"[Content_Types].xml"), "Extension=\"wav\""));
}

TEST_F(PptxKeptParts, TransitionsWithASoundThatIsNotInTheFile)
{
	const std::string slide = Part(L"slides" FILE_SEPARATOR_STR L"slide1.xml");
	const std::string rels  = Part(L"slides" FILE_SEPARATOR_STR L"_rels" FILE_SEPARATOR_STR L"slide1.xml.rels");
	EXPECT_EQ(Count(slide, "<p15:prstTrans prst=\"airplane\""), 1u) << slide;
	EXPECT_EQ(Count(slide, "<p:snd "), 2u) << slide;
	EXPECT_EQ(RelTarget(rels, XmlAttribute(slide, "r:embed", slide.find("<p:snd "))), "file:///C:/Sounds/a%20&amp;%20b.wav") << rels;
	EXPECT_EQ(Count(rels, "TargetMode=\"External\""), Count(rels, "relationships/audio\"")) << rels;

	// Its relationship is missing, the effect stays
	const std::string layout = Part(L"slideLayouts" FILE_SEPARATOR_STR L"slideLayout1.xml");
	EXPECT_EQ(Count(layout, "<p15:prstTrans prst=\"origami\""), 1u) << layout;
	EXPECT_FALSE(Has(layout, "<p:snd ")) << layout;
}

TEST_F(PptxKeptParts, ObjectsStayNextToTheirPicture)
{
	const std::string slide = Part(L"slides" FILE_SEPARATOR_STR L"slide2.xml");
	const std::string rels  = Part(L"slides" FILE_SEPARATOR_STR L"_rels" FILE_SEPARATOR_STR L"slide2.xml.rels");
	const std::string types = ReadFileBytes(dir + FILE_SEPARATOR_STR L"[Content_Types].xml");
	ASSERT_EQ(Count(slide, "<mc:Fallback><p:pic>"), 3u) << slide;
	EXPECT_EQ(Count(slide, "<p:pic>"), 4u) << "Each picture is there once, and one is just a picture";
	// It was declared at the root of the slide
	EXPECT_TRUE(Has(slide, "xmlns:p14=\"http://schemas.microsoft.com/office/powerpoint/2010/main\"")) << slide;

	const auto getFile = [&](const std::string& element, const std::string& attribute, const std::string& type)
	{
		const std::string target = RelTarget(rels, XmlAttribute(slide, attribute, slide.find(element)));
		EXPECT_EQ(target.substr(0, 3), "../") << element << rels;
		const std::string name = target.size() > 3 ? target.substr(3) : "";
		EXPECT_TRUE(Has(types, "PartName=\"/ppt/" + name + "\" ContentType=\"" + type + "\"")) << types;
		std::wstring path;
		for (char c : name)
			path += '/' == c ? std::wstring(FILE_SEPARATOR_STR) : std::wstring(1, c);
		return Part(path);
	};
	EXPECT_EQ(getFile("<am3d:model3d ", "r:embed", "model/gltf.binary"), "glTF of the model");
	EXPECT_TRUE(Has(getFile("<p:contentPart ", "r:id", "application/inkml+xml"), "<inkml:trace>1 2, 3 4</inkml:trace>"));
	const std::string addIn = getFile("<we:webextensionref ", "r:id", "application/vnd.ms-office.webextension+xml");
	EXPECT_TRUE(Has(addIn, "id=\"wa000000000\"")) << addIn;
	EXPECT_FALSE(Has(addIn, "we:snapshot")) << "It points to a part that isn't there";
	EXPECT_TRUE(Has(slide, "<p14:cNvPr id=\"82\" name=\"Ink\"")) << slide;
	EXPECT_TRUE(Has(slide, "<p14:xfrm><a:off x=\"2000000\" y=\"200000\">")) << slide;
}

// The picture is a link to a file that is gone. The relation of rId86 says so, whether its picture names it as r:embed or r:link
TEST(PptxLinkedPicture, NoRelationToAPictureThatIsNotThere)
{
	std::wstring source;
	ASSERT_TRUE(EditXlsxPart(L"ExampleFiles" FILE_SEPARATOR_STR L"pptx2bin" FILE_SEPARATOR_STR L"kept_parts.pptx",
		L"ppt" FILE_SEPARATOR_STR L"slides" FILE_SEPARATOR_STR L"_rels" FILE_SEPARATOR_STR L"slide2.xml.rels",
		"(Id=\"rId86\"[^>]*) Target=\"[^\"]*\"", "$1 Target=\"gone.png\" TargetMode=\"External\"", source));
	const std::wstring dir = GetWorkDir() + FILE_SEPARATOR_STR, pptx = dir + L"linked.pptx", result = dir + L"result";
	ASSERT_TRUE(NSFile::CFileBinary::Copy(source, pptx));

	std::string error;
	ASSERT_TRUE(ConvertTo(pptx, dir + L"Editor.bin", dir, error)) << error;
	ASSERT_TRUE(ConvertTo(dir + L"Editor.bin", dir + L"saved.pptx", GetWorkDir(), error)) << error;
	ASSERT_TRUE(Unpack(dir + L"saved.pptx", result, error)) << error;

	const std::wstring slides = result + FILE_SEPARATOR_STR L"ppt" FILE_SEPARATOR_STR L"slides" FILE_SEPARATOR_STR;
	const std::string rels = ReadFileBytes(slides + L"_rels" FILE_SEPARATOR_STR L"slide2.xml.rels");
	EXPECT_NE(rels.find("Target=\"gone.png\" TargetMode=\"External\""), std::string::npos) << rels;
	const std::string start = "Target=\"../media/";
	for (size_t pos = rels.find(start); std::string::npos != pos; pos = rels.find(start, pos + 1))
	{
		const std::string name = rels.substr(pos + start.length(), rels.find('"', pos + start.length()) - pos - start.length());
		EXPECT_TRUE(NSFile::CFileBinary::Exists(result + FILE_SEPARATOR_STR L"ppt" FILE_SEPARATOR_STR L"media" FILE_SEPARATOR_STR + std::wstring(name.begin(), name.end()))) << name;
	}
}

// Fixture: ExampleFiles/pptx2bin/kept_media.py
TEST(PptxKeptMedia, SettingsOfVideosAndSounds)
{
	const std::wstring SEP = FILE_SEPARATOR_STR;
	const auto has = [](const std::string& xml, const std::string& text) { return std::string::npos != xml.find(text); };
	std::wstring file = L"ExampleFiles" + SEP + L"pptx2bin" + SEP + L"kept_media.pptx", dir;
	std::string error;
	for (int i = 0; i < 2; ++i)
	{
		const std::wstring work = GetWorkDir() + SEP;
		dir = work + L"result" + SEP + L"ppt" + SEP;
		ASSERT_TRUE(ConvertTo(file, work + L"Editor.bin", work, error)) << error;
		ASSERT_TRUE(ConvertTo(work + L"Editor.bin", work + L"saved.pptx", GetWorkDir(), error)) << error;
		ASSERT_TRUE(Unpack(work + L"saved.pptx", work + L"result", error)) << error;
		file = work + L"saved.pptx";
	}
	const std::string slide = ReadFileBytes(dir + L"slides" + SEP + L"slide1.xml");
	const std::string rels  = ReadFileBytes(dir + L"slides" + SEP + L"_rels" + SEP + L"slide1.xml.rels");

	const size_t video = slide.find("<p:pic>");
	const size_t sound = slide.find("<p:pic>", video + 1);
	const size_t film  = slide.find("<p:pic>", sound + 1);
	const size_t group = slide.find("<p:pic>", film + 1);
	ASSERT_NE(std::string::npos, group) << slide;

	const std::string first = slide.substr(video, sound - video);
	EXPECT_TRUE(has(first, "<p14:trim end=\"1000.5\" st=\"500\">")) << first;
	EXPECT_TRUE(has(first, "<p14:fade in=\"250\" out=\"750\">")) << first;
	EXPECT_TRUE(has(first, "<p14:bmk name=\"Bookmark 1\" time=\"800\">")) << first;
	const std::string media = RelTarget(rels, XmlAttribute(first, "r:embed", first.find("<p14:media")));
	EXPECT_EQ(ReadFileBytes(dir + L"media" + SEP + std::wstring(media.begin() + media.rfind('/') + 1, media.end())), "the video") << rels;
	ASSERT_TRUE(has(first, "<p173:track ")) << first;
	const std::string captions = RelTarget(rels, XmlAttribute(first, "r:embed", first.find("<p173:track ")));
	EXPECT_TRUE(has(ReadFileBytes(dir + L"media" + SEP + std::wstring(captions.begin() + captions.rfind('/') + 1, captions.end())), "Hej")) << rels;

	const std::string second = slide.substr(sound, film - sound);
	EXPECT_TRUE(has(second, "<a:audioFile ") && has(second, "<p14:trim st=\"1500\">")) << second;

	const std::string third = slide.substr(film, group - film);
	EXPECT_TRUE(has(third, "<p14:trim end=\"2500\">")) << third;
	EXPECT_EQ(RelTarget(rels, XmlAttribute(third, "r:link", third.find("<p14:media"))), "file:///C:/My%20videos/film.mp4") << rels;

	const std::string fourth = slide.substr(group);
	EXPECT_TRUE(has(fourth, "<p14:fade out=\"3500\">")) << fourth;
	const std::string other = RelTarget(rels, XmlAttribute(fourth, "r:embed", fourth.find("<p14:media")));
	EXPECT_EQ(ReadFileBytes(dir + L"media" + SEP + std::wstring(other.begin() + other.rfind('/') + 1, other.end())), "another video") << rels;

	const std::string fifth = slide.substr(slide.find("<p:pic>", group + 1));
	EXPECT_EQ(RelTarget(rels, XmlAttribute(fifth, "r:link", fifth.find("<a:videoFile"))), "https://www.youtube.com/embed/abc?feature=oembed&amp;start=5") << rels;
	EXPECT_FALSE(has(fifth, "<p14:media")) << fifth;
}

TEST(PptxKeptMedia, VideoWithoutItsFile)
{
	const std::wstring SEP = FILE_SEPARATOR_STR;
	const std::wstring work = GetWorkDir() + SEP;
	std::string error;
	ASSERT_TRUE(ConvertTo(L"ExampleFiles" + SEP + L"pptx2bin" + SEP + L"kept_media.pptx", work + L"Editor.bin", work, error)) << error;
	for (const std::wstring& media : NSDirectory::GetFiles(work + L"media"))
	{
		if (L"mp4" == NSFile::GetFileExtention(media))
			NSFile::CFileBinary::Remove(media);
	}
	ASSERT_TRUE(ConvertTo(work + L"Editor.bin", work + L"saved.pptx", GetWorkDir(), error)) << error;
	ASSERT_TRUE(Unpack(work + L"saved.pptx", work + L"result", error)) << error;
	const std::wstring dir   = work + L"result" + SEP + L"ppt" + SEP + L"slides" + SEP;
	const std::string  slide = ReadFileBytes(dir + L"slide1.xml");
	const std::string  rels  = ReadFileBytes(dir + L"_rels" + SEP + L"slide1.xml.rels");
	EXPECT_EQ(std::string::npos, rels.find("maskFile")) << rels;

	const size_t video = slide.find("<p:pic>");
	const size_t sound = slide.find("<p:pic>", video + 1);
	ASSERT_NE(std::string::npos, sound) << slide;
	const std::string first = slide.substr(video, sound - video);
	EXPECT_NE(std::string::npos, first.find("<a:blip ")) << first;
	EXPECT_EQ(std::string::npos, first.find("videoFile")) << first;
	EXPECT_EQ(std::string::npos, first.find("p14:media")) << first;
	EXPECT_EQ(std::string::npos, first.find("ppaction://media")) << first;
	EXPECT_NE(std::string::npos, slide.find("audioFile", sound)) << "The sound still has its file";
	EXPECT_NE(std::string::npos, rels.find("film.mp4")) << "A linked video has no file here: " << rels;
}
