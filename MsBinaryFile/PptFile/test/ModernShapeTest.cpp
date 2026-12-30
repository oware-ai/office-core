// SPDX-FileCopyrightText: 2026 Euro-Office contributors
// SPDX-License-Identifier: AGPL-3.0-only

// A shape in an old presentation: records with fixed colors, and the original with the style and the colors of the theme

#include "gtest/gtest.h"

#include "../PPTXWriter/ModernShape.h"
#include "../PPTXWriter/StylesWriter.h"

using namespace PPT;

namespace
{
    const std::wstring c_sTheme = L"<a:theme xmlns:a=\"http://schemas.openxmlformats.org/drawingml/2006/main\"><a:themeElements><a:clrScheme name=\"Office\">"
        L"<a:dk1><a:sysClr val=\"windowText\" lastClr=\"000000\"/></a:dk1><a:lt1><a:sysClr val=\"window\" lastClr=\"FFFFFF\"/></a:lt1>"
        L"<a:dk2><a:srgbClr val=\"1F497D\"/></a:dk2><a:lt2><a:srgbClr val=\"EEECE1\"/></a:lt2><a:accent1><a:srgbClr val=\"4F81BD\"/></a:accent1></a:clrScheme>"
        L"<a:fmtScheme name=\"Office\"><a:fillStyleLst><a:solidFill><a:schemeClr val=\"phClr\"/></a:solidFill><a:solidFill><a:schemeClr val=\"phClr\"/></a:solidFill>"
        L"<a:gradFill rotWithShape=\"1\"><a:gsLst><a:gs pos=\"0\"><a:schemeClr val=\"phClr\"><a:tint val=\"100000\"/><a:shade val=\"100000\"/><a:satMod val=\"130000\"/></a:schemeClr></a:gs>"
        L"<a:gs pos=\"100000\"><a:schemeClr val=\"phClr\"><a:tint val=\"50000\"/><a:shade val=\"100000\"/><a:satMod val=\"350000\"/></a:schemeClr></a:gs></a:gsLst><a:lin ang=\"16200000\" scaled=\"0\"/></a:gradFill></a:fillStyleLst>"
        L"<a:lnStyleLst><a:ln w=\"9525\"><a:solidFill><a:schemeClr val=\"phClr\"><a:shade val=\"95000\"/><a:satMod val=\"105000\"/></a:schemeClr></a:solidFill><a:prstDash val=\"solid\"/></a:ln></a:lnStyleLst>"
        L"<a:effectStyleLst><a:effectStyle><a:effectLst><a:outerShdw blurRad=\"40000\" dist=\"23000\" dir=\"5400000\" rotWithShape=\"0\"><a:srgbClr val=\"000000\"><a:alpha val=\"35000\"/></a:srgbClr></a:outerShdw></a:effectLst></a:effectStyle></a:effectStyleLst>"
        L"</a:fmtScheme></a:themeElements></a:theme>";
    const std::wstring c_sMap = L"<p:clrMap bg1=\"lt1\" tx1=\"dk1\" bg2=\"lt2\" tx2=\"dk2\" accent1=\"accent1\"/>";
    const std::wstring c_sStyle = L"<p:style><a:lnRef idx=\"1\"><a:schemeClr val=\"accent1\"/></a:lnRef><a:fillRef idx=\"3\"><a:schemeClr val=\"accent1\"/></a:fillRef>"
        L"<a:effectRef idx=\"1\"><a:schemeClr val=\"accent1\"/></a:effectRef><a:fontRef idx=\"minor\"><a:schemeClr val=\"lt1\"/></a:fontRef></p:style>";

    std::wstring Shape(const std::wstring& fill, const std::wstring& text = L"")
    {
        return L"<p:sp xmlns:p=\"http://schemas.openxmlformats.org/presentationml/2006/main\" xmlns:a=\"http://schemas.openxmlformats.org/drawingml/2006/main\">"
               L"<p:spPr><a:xfrm><a:off x=\"360000\" y=\"720000\"/><a:ext cx=\"1728000\" cy=\"1440000\"/></a:xfrm><a:prstGeom prst=\"rect\"><a:avLst/></a:prstGeom>" + fill + L"</p:spPr>" +
               c_sStyle + L"<p:txBody><a:bodyPr/><a:p>" + text + L"</a:p></p:txBody></p:sp>";
    }
    // What the old records give for this shape
    std::wstring Old(const std::wstring& first = L"3F80CD", const std::wstring& last = L"9BC1FF", const std::wstring& line = L"4A7EBB", const std::wstring& width = L"9524")
    {
        return L"<a:gradFill><a:gsLst><a:gs pos=\"0\"><a:srgbClr val=\"" + first + L"\"/></a:gs><a:gs pos=\"100000\"><a:srgbClr val=\"" + last + L"\"/></a:gs></a:gsLst></a:gradFill>"
               L"<a:ln w=\"" + width + L"\"><a:solidFill><a:srgbClr val=\"" + line + L"\"/></a:solidFill><a:round/><a:headEnd/><a:tailEnd/></a:ln>"
               L"<a:effectLst><a:outerShdw dist=\"23000\" dir=\"5400000\"><a:srgbClr val=\"000000\"><a:alpha val=\"34901\"/></a:srgbClr></a:outerShdw></a:effectLst>";
    }
}

TEST(ModernShape, unchanged_shape_keeps_its_style)
{
    CModernShape shape;
    ASSERT_TRUE(shape.Load(Shape(L""), c_sTheme, c_sMap));
    EXPECT_TRUE(shape.IsSameLook(Old()));
    EXPECT_NE(std::wstring::npos, shape.GetStyle().find(L"<a:fillRef idx=\"3\">"));
    EXPECT_TRUE(shape.GetProperties().empty());
    EXPECT_EQ(-1, shape.Get3D());
}

TEST(ModernShape, change_of_an_old_program_counts)
{
    CModernShape shape;
    ASSERT_TRUE(shape.Load(Shape(L""), c_sTheme, c_sMap));
    EXPECT_FALSE(shape.IsSameLook(Old(L"FF0000")));
    EXPECT_FALSE(shape.IsSameLook(Old(L"3F80CD", L"00FF00")));
    EXPECT_FALSE(shape.IsSameLook(Old(L"3F80CD", L"9BC1FF", L"000000")));
    EXPECT_FALSE(shape.IsSameLook(Old(L"3F80CD", L"9BC1FF", L"4A7EBB", L"25400")));
    EXPECT_FALSE(shape.IsSameLook(L"<a:noFill/>"));
    EXPECT_FALSE(shape.IsSameLook(L""));
}

TEST(ModernShape, own_fill_and_unknown_content)
{
    CModernShape shape;
    ASSERT_TRUE(shape.Load(Shape(L"<a:solidFill><a:schemeClr val=\"tx2\"/></a:solidFill>"), c_sTheme, c_sMap));
    const std::wstring old = Old(), solid = L"<a:solidFill><a:srgbClr val=\"1F497D\"/></a:solidFill>" + old.substr(old.find(L"<a:ln"));
    EXPECT_TRUE(shape.IsSameLook(solid));
    EXPECT_FALSE(shape.IsSameLook(old));
    EXPECT_NE(std::wstring::npos, shape.GetProperties().find(L"<a:schemeClr val=\"tx2\""));

    // nothing to compare a picture with, and its relation is in another package
    EXPECT_FALSE(CModernShape().Load(Shape(L"<a:blipFill><a:blip r:embed=\"rId1\"/></a:blipFill>"), c_sTheme, c_sMap));
    EXPECT_FALSE(CModernShape().Load(L"", c_sTheme, c_sMap));
    EXPECT_FALSE(CModernShape().Load(Shape(L""), L"", c_sMap));
}

TEST(ModernShape, position_without_rounding)
{
    CModernShape shape;
    CModernShape::Rect old, position;
    ASSERT_TRUE(shape.Load(Shape(L""), c_sTheme, c_sMap));
    old.x = 360362; old.y = 720725; old.cx = 1727200; old.cy = 1439862;
    ASSERT_TRUE(shape.GetPosition(old, position));
    EXPECT_EQ(360000, position.x);
    EXPECT_EQ(1440000, position.cy);
    old.x += 10000;
    EXPECT_FALSE(shape.GetPosition(old, position));
}

TEST(ModernShape, text_colors_of_the_theme)
{
    CModernShape shape;
    ASSERT_TRUE(shape.Load(Shape(L"", L"<a:r><a:rPr><a:solidFill><a:schemeClr val=\"tx1\"><a:tint val=\"75000\"/></a:schemeClr></a:solidFill></a:rPr></a:r>"
                                      L"<a:r><a:rPr><a:solidFill><a:srgbClr val=\"FFFFFF\"/></a:solidFill></a:rPr></a:r>"), c_sTheme, c_sMap));
    // white is a fixed color in this text too
    EXPECT_EQ(L"<a:schemeClr val=\"tx1\"><a:tint val=\"75000\"></a:tint></a:schemeClr>|<a:srgbClr val=\"123456\"/>|<a:srgbClr val=\"FFFFFF\"/>",
              shape.RestoreTextColors(L"<a:srgbClr val=\"898989\"/>|<a:srgbClr val=\"123456\"/>|<a:srgbClr val=\"FFFFFF\"/>"));
}

TEST(ModernShape, shrunk_text_gets_its_own_sizes)
{
    // 28 and 14 pt with 110 % line spacing, shown at 77.5 % and 20 % less spacing
    std::wstring source = Shape(L"", L"<a:pPr><a:lnSpc><a:spcPct val=\"110000\"/></a:lnSpc></a:pPr><a:r><a:rPr sz=\"2800\"/><a:t>____</a:t></a:r><a:r><a:rPr sz=\"1400\"/><a:t>___ __</a:t></a:r>");
    source.replace(source.find(L"<a:bodyPr/>"), 11, L"<a:bodyPr><a:normAutofit fontScale=\"77500\" lnSpcReduction=\"20000\"/></a:bodyPr>");
    CModernShape shape;
    ASSERT_TRUE(shape.Load(source, c_sTheme, c_sMap));

    const auto text = [](const std::wstring& spacing, const std::wstring& first, const std::wstring& last, const std::wstring& words, const std::wstring& fit = L"")
    {
        return L"<p:txBody><a:bodyPr lIns=\"0\">" + fit + L"</a:bodyPr><a:lstStyle/><a:p><a:pPr lvl=\"0\"><a:lnSpc><a:spcPct val=\"" + spacing + L"\"></a:spcPct></a:lnSpc></a:pPr><a:r><a:rPr lang=\"en-US\" sz=\"" + first +
               L"\"></a:rPr><a:t>Big </a:t></a:r><a:r><a:rPr sz=\"" + last + L"\"></a:rPr><a:t>" + words + L"</a:t></a:r><a:endParaRPr sz=\"" + last + L"\"/></a:p></p:txBody>";
    };
    const std::wstring small = text(L"90000", L"2200", L"1100", L"and so");
    EXPECT_EQ(text(L"110000", L"2800", L"1400", L"and so", L"<a:normAutofit fontScale=\"77500\" lnSpcReduction=\"20000\"/>"), shape.RestoreAutofit(small));

    // changed since by a program that only knows the small sizes
    for (const std::wstring& changed : {text(L"90000", L"3600", L"1100", L"and so"), text(L"100000", L"2200", L"1100", L"and so"), text(L"90000", L"2200", L"1100", L"and more"),
                                        text(L"90000", L"2200", L"1100", L"and so", L"<a:spAutoFit/>")})
        EXPECT_EQ(changed, shape.RestoreAutofit(changed));

    CModernShape other;
    ASSERT_TRUE(other.Load(Shape(L""), c_sTheme, c_sMap));
    EXPECT_EQ(small, other.RestoreAutofit(small));
}

TEST(DefaultStyles, all_levels_and_colors_of_the_master)
{
    const std::wstring styles = CStylesWriter::CompleteDefaultStyles(
        L"<a:lvl1pPr algn=\"l\"><a:defRPr sz=\"1800\"><a:solidFill><a:schemeClr val=\"dk1\"/></a:solidFill><a:latin typeface=\"Arial\"/></a:defRPr></a:lvl1pPr>"
        L"<a:lvl6pPr><a:defRPr lang=\"da-DK\" sz=\"1800\"></a:defRPr></a:lvl6pPr>", L"da-DK");
    EXPECT_EQ(0u, styles.find(L"<a:defPPr><a:defRPr lang=\"da-DK\"/></a:defPPr><a:lvl1pPr algn=\"l\"><a:defRPr kern=\"1200\" sz=\"1800\"><a:solidFill><a:schemeClr val=\"tx1\"/></a:solidFill>"
                               L"<a:latin typeface=\"Arial\"/><a:ea typeface=\"+mn-ea\"/><a:cs typeface=\"+mn-cs\"/></a:defRPr></a:lvl1pPr>")) << std::string(styles.begin(), styles.end());
    EXPECT_EQ(std::wstring::npos, styles.find(L"<a:lvl6pPr>"));
    EXPECT_NE(std::wstring::npos, styles.find(L"<a:lvl6pPr marL=\"2286000\""));
    EXPECT_NE(std::wstring::npos, styles.find(L"<a:lvl9pPr marL=\"3657600\""));
}
