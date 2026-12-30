/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// What is kept of a presentation in the old format. In ExampleFiles/old_formats the files kept_*.ppt were saved by PowerPoint,
// show.ppt by LibreOffice from show.pptx of old_formats.py. In shape_handles.ppt a script made the title of kept_theme.ppt a
// parallelogram with a handle at 2160, in callout_handles.ppt a callout with its first handle at -2160.

#include "common.h"

#include <gtest/gtest.h>

#include <initializer_list>
#include <map>
#include <string>

namespace
{
	class Presentation
	{
	public:
		explicit Presentation(const std::wstring& name)
		{
			const std::wstring work = GetWorkDir();
			const std::wstring result = work + FILE_SEPARATOR_STR + name + L".pptx";
			std::string error;
			EXPECT_TRUE(ConvertTo(L"ExampleFiles" FILE_SEPARATOR_STR L"old_formats" FILE_SEPARATOR_STR + name + L".ppt", result, work, error)) << error;
			m_folder = work + FILE_SEPARATOR_STR + name;
			EXPECT_TRUE(Unpack(result, m_folder, error)) << error;
		}
		// a part of the folder ppt
		std::string Part(std::initializer_list<std::wstring> path) const
		{
			std::wstring file = m_folder + FILE_SEPARATOR_STR L"ppt";
			for (const std::wstring& name : path)
				file += FILE_SEPARATOR_STR + name;
			return ReadFileBytes(file);
		}
		std::string Slide(int number) const
		{
			return Part({ L"slides", L"slide" + std::to_wstring(number) + L".xml" });
		}

	private:
		std::wstring m_folder;
	};

	// one conversion of each file for all tests
	const Presentation& Converted(const std::wstring& name)
	{
		static std::map<std::wstring, Presentation> presentations;
		auto found = presentations.find(name);
		if (found == presentations.end())
			found = presentations.emplace(name, Presentation(name)).first;
		return found->second;
	}

	void ExpectParts(const std::string& xml, std::initializer_list<const char*> texts)
	{
		ASSERT_FALSE(xml.empty());
		for (const char* text : texts)
			EXPECT_NE(xml.find(text), std::string::npos) << text << "\n" << xml.substr(0, 6000);
	}

	// from the start tag before this text to the end tag
	std::string Element(const std::string& xml, const std::string& text, const std::string& name)
	{
		const size_t inside = xml.find(text);
		if (inside == std::string::npos)
			return "";
		const size_t start = xml.rfind("<" + name + ">", inside);
		const size_t end = xml.find("</" + name + ">", inside);
		return start == std::string::npos || end == std::string::npos ? "" : xml.substr(start, end - start);
	}

	std::string Id(const std::string& xml, const std::string& name)
	{
		const std::string shape = Element(xml, "name=\"" + name + "\"", "p:sp");
		const size_t start = shape.find("<p:cNvPr id=\"") + 13;
		return shape.empty() ? "" : shape.substr(start, shape.find('"', start) - start);
	}
}

TEST(OldPresentations, connectors_keep_their_ends)
{
	const std::string slide = Converted(L"show").Slide(1);
	const std::string first = "<a:stCxn id=\"" + Id(slide, "Item 2") + "\" idx=\"3\"/>";
	ExpectParts(Element(slide, "name=\"Connector 5\"", "p:cxnSp"), { first.c_str(), "<a:prstGeom prst=\"straightConnector1\">" });
	const std::string last = "<a:endCxn id=\"" + Id(slide, "Item 4") + "\" idx=\"1\"/>";
	ExpectParts(Element(slide, "name=\"Connector 6\"", "p:cxnSp"), { first.c_str(), last.c_str(), "<a:prstGeom prst=\"bentConnector3\">" });
	EXPECT_EQ(Element(slide, "name=\"Connector 7\"", "p:cxnSp").find("Cxn id="), std::string::npos);
}

TEST(OldPresentations, shadows_keep_their_direction)
{
	const std::string slide = Converted(L"show").Slide(2);
	ExpectParts(Element(slide, "name=\"Item 2\"", "p:sp"), { "dir=\"5400000\"" });
	ExpectParts(Element(slide, "name=\"Item 4\"", "p:sp"), { "dir=\"0\"" });
	EXPECT_EQ(slide.find("kx="), std::string::npos);
}

TEST(OldPresentations, transitions_and_animations)
{
	const Presentation& show = Converted(L"show");
	ExpectParts(show.Slide(2), { "spd=\"slow\"", "<p:push  dir=\"u\"/>", "filter=\"fade\"", "path=\"M 0 0 L 0.25 0.1\"", "by=\"21600000\"" });
	ExpectParts(show.Slide(3), { " show=\"0\"", "<p:split  dir=\"in\" orient=\"vert\"/>" });
}

TEST(OldPresentations, custom_show_and_slide_size)
{
	const Presentation& show = Converted(L"show");
	ExpectParts(show.Part({ L"presentation.xml" }), { "<p:sldSz cx=\"10080625\" cy=\"5670550\"/>", "<p:custShow name=\"Short &amp; sweet\" id=\"0\">" });
	ExpectParts(show.Part({ L"presProps.xml" }), { "<p:showPr loop=\"1\"", "useTimings=\"0\"", "<p:custShow id=\"0\"/>" });
}

// Only the asterisk that stands for the number is replaced
TEST(OldPresentations, slide_number_inside_a_text)
{
	ExpectParts(Converted(L"show").Slide(3), { "<a:t>5 * 3, slide </a:t>", "type=\"slidenum\"", "<a:t> on </a:t>", "<a:t>, the end</a:t>" });
}

TEST(OldPresentations, comments)
{
	const Presentation& comments = Converted(L"kept_comments");
	ExpectParts(comments.Part({ L"commentAuthors.xml" }), { "name=\"Alice Author\"", "name=\"Bob Builder\"", "name=\"Carol Carter\"" });
	ExpectParts(comments.Part({ L"comments", L"comment1.xml" }), { "<p:cm authorId=", " dt=\"", "<p:pos x=\"", "Comment" });
}

// PowerPoint keeps the theme, the styles and the layouts of a newer file next to the old records
TEST(OldPresentations, theme_and_text_styles_of_a_newer_file)
{
	const Presentation& theme = Converted(L"kept_theme");
	const std::string xml = theme.Part({ L"theme", L"theme1.xml" });
	ExpectParts(xml, { "<a:fmtScheme", "<a:accent6>" });
	ExpectParts(theme.Part({ L"slideMasters", L"slideMaster1.xml" }), { "+mj-lt", "+mn-lt", "<p:titleStyle>", "indent=\"-228600\"" });
}

TEST(OldPresentations, layouts_of_a_newer_file)
{
	const Presentation& layouts = Converted(L"kept_layouts");
	ExpectParts(layouts.Part({ L"slideLayouts", L"slideLayout2.xml" }), { "<p:sldLayout ", " type=\"", "<p:cSld name=\"" });
	ExpectParts(layouts.Part({ L"slideMasters", L"slideMaster1.xml" }), { "type=\"datetimeFigureOut\"", "type=\"slidenum\"", "<a:schemeClr val=\"tx1\"><a:tint val=\"75000\">" });
	ExpectParts(layouts.Part({ L"slideLayouts", L"slideLayout1.xml" }), { "type=\"datetimeFigureOut\"", "type=\"slidenum\"" });
	ExpectParts(layouts.Part({ L"presentation.xml" }), { "<a:lvl9pPr marL=\"3657600\"", "kern=\"1200\"" });
}

// The records count the first line from the edge of the text, OOXML from the margin
TEST(OldPresentations, first_line_of_text_styles)
{
	ExpectParts(Converted(L"show").Part({ L"slideMasters", L"slideMaster1.xml" }), { "marL=\"742950\" indent=\"-285750\"", "marL=\"1143000\" indent=\"-228600\"" });
}

TEST(OldPresentations, link_after_a_line_break)
{
	const std::string shape = Element(Converted(L"show").Slide(3), "name=\"Item 3\"", "p:sp");
	ExpectParts(shape, { "<a:t>One</a:t>", "<a:br>", "<a:t>two </a:t>", "<a:hlinkClick ", "<a:t>link</a:t>", "<a:t> and </a:t>" });
	EXPECT_EQ(shape.find("<a:hlinkClick "), shape.rfind("<a:hlinkClick "));
}

TEST(OldPresentations, language_of_a_word)
{
	const std::string shape = Element(Converted(L"show").Slide(3), "name=\"Item 3\"", "p:sp");
	const size_t danish = shape.find("<a:rPr lang=\"da-DK\"");
	ASSERT_NE(danish, std::string::npos);
	EXPECT_EQ(shape.find("<a:t>", danish), shape.find("<a:t>dansk</a:t>"));
	EXPECT_EQ(danish, shape.rfind("lang=\"da-DK\"") - std::string("<a:rPr ").length());
}

// An empty last paragraph stays, with the size of the text that would be typed there
TEST(OldPresentations, empty_last_paragraph)
{
	const std::string shape = Element(Converted(L"show").Slide(3), "name=\"Item 3\"", "p:sp");
	const size_t last = shape.rfind("<a:p>");
	EXPECT_NE(last, shape.find("<a:p>"));
	EXPECT_EQ(shape.find("<a:r>", last), std::string::npos);
	EXPECT_NE(shape.find("<a:endParaRPr lang=\"en-US\" sz=\"4000\"", last), std::string::npos);
}

// New footers take their formatting from the master, not from the text on it
TEST(OldPresentations, formatting_of_footers_on_the_master)
{
	const std::string master = Converted(L"kept_comments").Part({ L"slideMasters", L"slideMaster1.xml" });
	const std::string footer = Element(master, "<p:ph type=\"ftr\"", "p:sp");
	const std::string level = footer.substr(0, footer.find("</a:lvl1pPr>"));
	ExpectParts(level, { "<a:lvl1pPr ", " algn=\"ctr\"", "<a:defRPr sz=\"1200\"" });
}

// The handle counts in the shorter side: 10% of a width that is five times the height
TEST(OldPresentations, handles_of_shapes)
{
	ExpectParts(Converted(L"shape_handles").Slide(1), { "<a:prstGeom prst=\"parallelogram\"><a:avLst><a:gd name=\"adj\" fmla=\"val 50000\"/></a:avLst></a:prstGeom>" });
}

// a position may be negative; a handle the file has no position for has the default of the shape
TEST(OldPresentations, handles_of_callouts)
{
	ExpectParts(Converted(L"callout_handles").Slide(1), { "<a:prstGeom prst=\"accentCallout2\"><a:avLst><a:gd name=\"adj1\" fmla=\"val 18750\"/>"
		"<a:gd name=\"adj2\" fmla=\"val -8333\"/><a:gd name=\"adj3\" fmla=\"val 18750\"/><a:gd name=\"adj4\" fmla=\"val -16667\"/>"
		"<a:gd name=\"adj5\" fmla=\"val 112500\"/><a:gd name=\"adj6\" fmla=\"val -10000\"/></a:avLst></a:prstGeom>" });
}

// Text boxes with a field stay text boxes, and a title with a field stays a title
void ExpectFields(const std::string& slide)
{
	const std::string number = Element(slide, "name=\"Number box\"", "p:sp"), page = Element(slide, "name=\"Page box\"", "p:sp");
	const std::string date = Element(slide, "name=\"Date box\"", "p:sp"), title = Element(slide, "name=\"Title 1\"", "p:sp");
	ExpectParts(number, { "type=\"slidenum\"" });
	ExpectParts(page, { "<a:t>Page </a:t>", "type=\"slidenum\"", "<a:t> here</a:t>" });
	ExpectParts(date, { "type=\"datetime4\"" });
	for (const std::string& box : { number, page, date })
		EXPECT_EQ(box.find("<p:ph"), std::string::npos) << box;
	ExpectParts(title, { "<p:ph type=\"ctrTitle\"/>", "type=\"slidenum\"", "<a:t> of * parts</a:t>" });
}

TEST(OldPresentations, text_boxes_with_fields)
{
	ExpectFields(Converted(L"kept_fields").Slide(1));
}

// The same slide with the text of these shapes in the outline, where older versions of PowerPoint keep it
TEST(OldPresentations, fields_of_text_in_the_outline)
{
	ExpectFields(Converted(L"outline_fields").Slide(1));
}

// Two lists of one slide in the outline: the first has bullets, the second is numbered
TEST(OldPresentations, lists_and_links_in_the_outline)
{
	const std::string slide = Converted(L"outline_lists").Slide(4);
	const auto paragraph = [&slide](const std::string& text)
	{
		const size_t pos = slide.find("<a:t>" + text), begin = slide.rfind("<a:p>", pos), end = slide.find("</a:p>", pos);
		return pos == std::string::npos || begin == std::string::npos ? std::string() : slide.substr(begin, end - begin);
	};
	const std::string link = paragraph("Plain bullet"), danish = paragraph("Dansk tekst");
	EXPECT_EQ(link.find("buAutoNum"), std::string::npos) << link;
	EXPECT_EQ(danish.find("buAutoNum"), std::string::npos) << danish;
	ExpectParts(link, { "<a:t>Plain bullet with a </a:t>", "<a:hlinkClick", "<a:t>link</a:t>" });
	ExpectParts(danish, { "lang=\"da-DK\"" });
	ExpectParts(paragraph("Third step"), { "<a:buAutoNum type=\"arabicPeriod\" startAt=\"3\"", "lang=\"en-US\"" });
	ExpectParts(paragraph("Vierter Schritt"), { "<a:buAutoNum type=\"arabicPeriod\" startAt=\"3\"", "lang=\"de-DE\"" });
}

// A slide that wasn't changed is only in the first save, its text is in the outline of every save. The
// link only has a name here. The first save of this deck also points to the second one: this must end.
TEST(OldPresentations, deck_that_was_saved_twice)
{
	const Presentation& presentation = Converted(L"saved_twice");
	const std::string slide = presentation.Slide(4);
	EXPECT_EQ(slide.find("Dansk tekst"), std::string::npos);
	ExpectParts(slide, { "<a:t>Nyere tekst</a:t>", "<a:hlinkClick", "<a:t>link</a:t>" });
	ExpectParts(presentation.Part({ L"slides", L"_rels", L"slide4.xml.rels" }), { "Target=\"http://www.example.com/outline/new\"", "TargetMode=\"External\"" });
	// The transition says that it has a sound, but the file has none
	EXPECT_EQ(slide.find("<p:sndAc>"), std::string::npos);
	EXPECT_EQ(presentation.Part({ L"slides", L"_rels", L"slide4.xml.rels" }).find("Target=\"\""), std::string::npos);
}

// Each layout has a copy of the background of the master in the file. Only a different one is its own.
TEST(OldPresentations, background_of_layouts)
{
	const Presentation& presentation = Converted(L"kept_fields");
	int own = 0;
	for (int i = 1; i <= 11; ++i)
	{
		const std::string layout = presentation.Part({ L"slideLayouts", L"slideLayout" + std::to_wstring(i) + L".xml" });
		ASSERT_FALSE(layout.empty()) << i;
		if (layout.find("<p:bg>") == std::string::npos) continue;
		++own;
		ExpectParts(layout, { "<p:cSld name=\"Title and Content\">", "<a:srgbClr val=\"FFF2CC\"/>", "<a:srgbClr val=\"9DC3E6\"/>" });
	}
	EXPECT_EQ(own, 1);
}

TEST(OldPresentations, shows_shadows_and_handouts)
{
	const Presentation& presentation = Converted(L"kept_fields");
	ExpectParts(presentation.Part({ L"presProps.xml" }), { "loop=\"1\" showNarration=\"0\" useTimings=\"0\"", "<p:custShow id=\"0\"/>", "<a:srgbClr val=\"00B050\"/>" });
	ExpectParts(Element(presentation.Slide(1), "name=\"Perspective\"", "p:sp"), { "kx=\"800400\"", "sy=\"-23000\"", "algn=\"br\"" });
	ExpectParts(presentation.Part({ L"handoutMasters", L"handoutMaster1.xml" }), { "<a:t>Handout head</a:t>", "<a:t>Company internal</a:t>" });
}

// The shadow comes before the fonts, and a name can hold any character
TEST(OldPresentations, text_with_a_shadow_and_a_font)
{
	ExpectParts(Converted(L"shadowed_text").Slide(1), { "</a:outerShdw></a:effectLst><a:latin typeface=\"This &amp; That\"" });
}
