/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <vector>

/**
 * The shapes of the old formats (MSOSPT) that have the same shape in DrawingML, and where their handles are there.
 *
 * Old handles count in a square of 21600, new ones in 1/100000 of a side: most of the time of the shorter one. The rules
 * agree with what Excel makes of each shape in several proportions. Types that aren't here have no equal, they need a
 * geometry of their own.
 */
namespace OldShapes
{
	enum class Side { None, Width, Height };

	struct Handle
	{
		const wchar_t*	name;
		size_t			first;		// new = (first * firstFactor + second * secondFactor + offset) * 100000 / 21600
		double			firstFactor;
		size_t			second;
		double			secondFactor;
		double			offset;
		Side			side;		// and, for a side, * side / shorter side
	};
	struct Preset
	{
		const wchar_t*		name;
		std::vector<int>	defaults;
		std::vector<Handle>	handles;
	};

	inline const std::map<int, Preset>& Presets()
	{
		static const std::map<int, Preset> presets =
		{
			{1, {L"rect", {}, {}}},
			{2, {L"roundRect", {3600}, {{L"adj", 0, 1, 0, 0, 0, Side::None}}}},
			{3, {L"ellipse", {}, {}}},
			{4, {L"diamond", {}, {}}},
			{5, {L"triangle", {10800}, {{L"adj", 0, 1, 0, 0, 0, Side::None}}}},
			{6, {L"rtTriangle", {}, {}}},
			{7, {L"parallelogram", {5400}, {{L"adj", 0, 1, 0, 0, 0, Side::Width}}}},
			{9, {L"hexagon", {5400}, {{L"adj", 0, 1, 0, 0, 0, Side::Width}}}},
			{10, {L"octagon", {6326}, {{L"adj", 0, 1, 0, 0, 0, Side::None}}}},
			{11, {L"plus", {5400}, {{L"adj", 0, 1, 0, 0, 0, Side::None}}}},
			{12, {L"star5", {}, {}}},
			{13, {L"rightArrow", {16200, 5400}, {{L"adj1", 1, -2, 0, 0, 21600, Side::None}, {L"adj2", 0, -1, 0, 0, 21600, Side::Width}}}},
			{14, {L"rightArrow", {16200, 5400}, {{L"adj1", 1, -2, 0, 0, 21600, Side::None}, {L"adj2", 0, -1, 0, 0, 21600, Side::Width}}}},
			{15, {L"homePlate", {16200}, {{L"adj", 0, -1, 0, 0, 21600, Side::Width}}}},
			{16, {L"cube", {5400}, {{L"adj", 0, 1, 0, 0, 0, Side::None}}}},
			{18, {L"star16", {2700}, {{L"adj", 0, -1, 0, 0, 10800, Side::None}}}},
			{20, {L"line", {}, {}}},
			{21, {L"plaque", {3600}, {{L"adj", 0, 1, 0, 0, 0, Side::None}}}},
			{22, {L"can", {5400}, {{L"adj", 0, 1, 0, 0, 0, Side::Height}}}},
			{32, {L"straightConnector1", {}, {}}},
			{33, {L"bentConnector2", {}, {}}},
			{34, {L"bentConnector3", {10800}, {{L"adj1", 0, 1, 0, 0, 0, Side::None}}}},
			{35, {L"bentConnector4", {10800, 10800}, {{L"adj1", 0, 1, 0, 0, 0, Side::None}, {L"adj2", 1, 1, 0, 0, 0, Side::None}}}},
			{36, {L"bentConnector5", {10800, 10800, 10800}, {{L"adj1", 0, 1, 0, 0, 0, Side::None}, {L"adj2", 1, 1, 0, 0, 0, Side::None}, {L"adj3", 2, 1, 0, 0, 0, Side::None}}}},
			{37, {L"curvedConnector2", {}, {}}},
			{38, {L"curvedConnector3", {10800}, {{L"adj1", 0, 1, 0, 0, 0, Side::None}}}},
			{39, {L"curvedConnector4", {10800, 10800}, {{L"adj1", 0, 1, 0, 0, 0, Side::None}, {L"adj2", 1, 1, 0, 0, 0, Side::None}}}},
			{40, {L"curvedConnector5", {10800, 10800, 10800}, {{L"adj1", 0, 1, 0, 0, 0, Side::None}, {L"adj2", 1, 1, 0, 0, 0, Side::None}, {L"adj3", 2, 1, 0, 0, 0, Side::None}}}},
			{41, {L"callout1", {-8280, 24300, -1800, 4050}, {{L"adj1", 3, 1, 0, 0, 0, Side::None}, {L"adj2", 2, 1, 0, 0, 0, Side::None}, {L"adj3", 1, 1, 0, 0, 0, Side::None}, {L"adj4", 0, 1, 0, 0, 0, Side::None}}}},
			{42, {L"callout2", {-10080, 24300, -3600, 4050, -1800, 4050}, {{L"adj1", 5, 1, 0, 0, 0, Side::None}, {L"adj2", 4, 1, 0, 0, 0, Side::None}, {L"adj3", 3, 1, 0, 0, 0, Side::None}, {L"adj4", 2, 1, 0, 0, 0, Side::None}, {L"adj5", 1, 1, 0, 0, 0, Side::None}, {L"adj6", 0, 1, 0, 0, 0, Side::None}}}},
			{43, {L"callout3", {23400, 24400, 25200, 21600, 25200, 4050, 23400, 4050}, {{L"adj1", 7, 1, 0, 0, 0, Side::None}, {L"adj2", 6, 1, 0, 0, 0, Side::None}, {L"adj3", 5, 1, 0, 0, 0, Side::None}, {L"adj4", 4, 1, 0, 0, 0, Side::None}, {L"adj5", 3, 1, 0, 0, 0, Side::None}, {L"adj6", 2, 1, 0, 0, 0, Side::None}, {L"adj7", 1, 1, 0, 0, 0, Side::None}, {L"adj8", 0, 1, 0, 0, 0, Side::None}}}},
			{44, {L"accentCallout1", {-8280, 24300, -1800, 4050}, {{L"adj1", 3, 1, 0, 0, 0, Side::None}, {L"adj2", 2, 1, 0, 0, 0, Side::None}, {L"adj3", 1, 1, 0, 0, 0, Side::None}, {L"adj4", 0, 1, 0, 0, 0, Side::None}}}},
			{45, {L"accentCallout2", {-10080, 24300, -3600, 4050, -1800, 4050}, {{L"adj1", 5, 1, 0, 0, 0, Side::None}, {L"adj2", 4, 1, 0, 0, 0, Side::None}, {L"adj3", 3, 1, 0, 0, 0, Side::None}, {L"adj4", 2, 1, 0, 0, 0, Side::None}, {L"adj5", 1, 1, 0, 0, 0, Side::None}, {L"adj6", 0, 1, 0, 0, 0, Side::None}}}},
			{46, {L"accentCallout3", {23400, 24400, 25200, 21600, 25200, 4050, 23400, 4050}, {{L"adj1", 7, 1, 0, 0, 0, Side::None}, {L"adj2", 6, 1, 0, 0, 0, Side::None}, {L"adj3", 5, 1, 0, 0, 0, Side::None}, {L"adj4", 4, 1, 0, 0, 0, Side::None}, {L"adj5", 3, 1, 0, 0, 0, Side::None}, {L"adj6", 2, 1, 0, 0, 0, Side::None}, {L"adj7", 1, 1, 0, 0, 0, Side::None}, {L"adj8", 0, 1, 0, 0, 0, Side::None}}}},
			{47, {L"borderCallout1", {-8280, 24300, -1800, 4050}, {{L"adj1", 3, 1, 0, 0, 0, Side::None}, {L"adj2", 2, 1, 0, 0, 0, Side::None}, {L"adj3", 1, 1, 0, 0, 0, Side::None}, {L"adj4", 0, 1, 0, 0, 0, Side::None}}}},
			{48, {L"borderCallout2", {-10080, 24300, -3600, 4050, -1800, 4050}, {{L"adj1", 5, 1, 0, 0, 0, Side::None}, {L"adj2", 4, 1, 0, 0, 0, Side::None}, {L"adj3", 3, 1, 0, 0, 0, Side::None}, {L"adj4", 2, 1, 0, 0, 0, Side::None}, {L"adj5", 1, 1, 0, 0, 0, Side::None}, {L"adj6", 0, 1, 0, 0, 0, Side::None}}}},
			{49, {L"borderCallout3", {23400, 24400, 25200, 21600, 25200, 4050, 23400, 4050}, {{L"adj1", 7, 1, 0, 0, 0, Side::None}, {L"adj2", 6, 1, 0, 0, 0, Side::None}, {L"adj3", 5, 1, 0, 0, 0, Side::None}, {L"adj4", 4, 1, 0, 0, 0, Side::None}, {L"adj5", 3, 1, 0, 0, 0, Side::None}, {L"adj6", 2, 1, 0, 0, 0, Side::None}, {L"adj7", 1, 1, 0, 0, 0, Side::None}, {L"adj8", 0, 1, 0, 0, 0, Side::None}}}},
			{50, {L"accentBorderCallout1", {-8280, 24300, -1800, 4050}, {{L"adj1", 3, 1, 0, 0, 0, Side::None}, {L"adj2", 2, 1, 0, 0, 0, Side::None}, {L"adj3", 1, 1, 0, 0, 0, Side::None}, {L"adj4", 0, 1, 0, 0, 0, Side::None}}}},
			{51, {L"accentBorderCallout2", {-10080, 24300, -3600, 4050, -1800, 4050}, {{L"adj1", 5, 1, 0, 0, 0, Side::None}, {L"adj2", 4, 1, 0, 0, 0, Side::None}, {L"adj3", 3, 1, 0, 0, 0, Side::None}, {L"adj4", 2, 1, 0, 0, 0, Side::None}, {L"adj5", 1, 1, 0, 0, 0, Side::None}, {L"adj6", 0, 1, 0, 0, 0, Side::None}}}},
			{52, {L"accentBorderCallout3", {23400, 24400, 25200, 21600, 25200, 4050, 23400, 4050}, {{L"adj1", 7, 1, 0, 0, 0, Side::None}, {L"adj2", 6, 1, 0, 0, 0, Side::None}, {L"adj3", 5, 1, 0, 0, 0, Side::None}, {L"adj4", 4, 1, 0, 0, 0, Side::None}, {L"adj5", 3, 1, 0, 0, 0, Side::None}, {L"adj6", 2, 1, 0, 0, 0, Side::None}, {L"adj7", 1, 1, 0, 0, 0, Side::None}, {L"adj8", 0, 1, 0, 0, 0, Side::None}}}},
			{53, {L"ribbon", {5400, 2700}, {{L"adj1", 1, 1, 0, 0, 0, Side::None}, {L"adj2", 0, -2, 0, 0, 21600, Side::None}}}},
			{54, {L"ribbon2", {5400, 18900}, {{L"adj1", 1, -1, 0, 0, 21600, Side::None}, {L"adj2", 0, -2, 0, 0, 21600, Side::None}}}},
			{55, {L"chevron", {16200}, {{L"adj", 0, -1, 0, 0, 21600, Side::Width}}}},
			{56, {L"pentagon", {}, {}}},
			{58, {L"star8", {2538}, {{L"adj", 0, -1, 0, 0, 10800, Side::None}}}},
			{59, {L"star16", {2700}, {{L"adj", 0, -1, 0, 0, 10800, Side::None}}}},
			{60, {L"star32", {2700}, {{L"adj", 0, -1, 0, 0, 10800, Side::None}}}},
			{61, {L"wedgeRectCallout", {1350, 25920}, {{L"adj1", 0, 1, 0, 0, -10800, Side::None}, {L"adj2", 1, 1, 0, 0, -10800, Side::None}}}},
			{62, {L"wedgeRoundRectCallout", {1350, 25920}, {{L"adj1", 0, 1, 0, 0, -10800, Side::None}, {L"adj2", 1, 1, 0, 0, -10800, Side::None}}}},
			{63, {L"wedgeEllipseCallout", {1350, 25920}, {{L"adj1", 0, 1, 0, 0, -10800, Side::None}, {L"adj2", 1, 1, 0, 0, -10800, Side::None}}}},
			{64, {L"wave", {2809, 10800}, {{L"adj1", 0, 1, 0, 0, 0, Side::None}, {L"adj2", 1, 1, 0, 0, -10800, Side::None}}}},
			{65, {L"foldedCorner", {18900}, {{L"adj", 0, -1, 0, 0, 21600, Side::None}}}},
			{66, {L"leftArrow", {5400, 5400}, {{L"adj1", 1, -2, 0, 0, 21600, Side::None}, {L"adj2", 0, 1, 0, 0, 0, Side::Width}}}},
			{67, {L"downArrow", {16200, 5400}, {{L"adj1", 1, -2, 0, 0, 21600, Side::None}, {L"adj2", 0, -1, 0, 0, 21600, Side::Height}}}},
			{68, {L"upArrow", {5400, 5400}, {{L"adj1", 1, -2, 0, 0, 21600, Side::None}, {L"adj2", 0, 1, 0, 0, 0, Side::Height}}}},
			{69, {L"leftRightArrow", {4320, 5400}, {{L"adj1", 1, -2, 0, 0, 21600, Side::None}, {L"adj2", 0, 1, 0, 0, 0, Side::Width}}}},
			{70, {L"upDownArrow", {5400, 4320}, {{L"adj1", 0, -2, 0, 0, 21600, Side::None}, {L"adj2", 1, 1, 0, 0, 0, Side::Height}}}},
			{71, {L"irregularSeal1", {}, {}}},
			{72, {L"irregularSeal2", {}, {}}},
			{73, {L"lightningBolt", {}, {}}},
			{77, {L"leftArrowCallout", {7200, 5400, 3600, 8100}, {{L"adj1", 3, -2, 0, 0, 21600, Side::Height}, {L"adj2", 1, -1, 0, 0, 10800, Side::Height}, {L"adj3", 2, 1, 0, 0, 0, Side::Width}, {L"adj4", 0, -1, 0, 0, 21600, Side::None}}}},
			{78, {L"rightArrowCallout", {14400, 5400, 18000, 8100}, {{L"adj1", 3, -2, 0, 0, 21600, Side::Height}, {L"adj2", 1, -1, 0, 0, 10800, Side::Height}, {L"adj3", 2, -1, 0, 0, 21600, Side::Width}, {L"adj4", 0, 1, 0, 0, 0, Side::None}}}},
			{79, {L"upArrowCallout", {7200, 5400, 3600, 8100}, {{L"adj1", 3, -2, 0, 0, 21600, Side::Width}, {L"adj2", 1, -1, 0, 0, 10800, Side::Width}, {L"adj3", 2, 1, 0, 0, 0, Side::Height}, {L"adj4", 0, -1, 0, 0, 21600, Side::None}}}},
			{80, {L"downArrowCallout", {14400, 5400, 18000, 8100}, {{L"adj1", 3, -2, 0, 0, 21600, Side::Width}, {L"adj2", 1, -1, 0, 0, 10800, Side::Width}, {L"adj3", 2, -1, 0, 0, 21600, Side::Height}, {L"adj4", 0, 1, 0, 0, 0, Side::None}}}},
			{81, {L"leftRightArrowCallout", {5400, 5400, 2700, 8100}, {{L"adj1", 3, -2, 0, 0, 21600, Side::Height}, {L"adj2", 1, -1, 0, 0, 10800, Side::Height}, {L"adj3", 2, 1, 0, 0, 0, Side::Width}, {L"adj4", 0, -2, 0, 0, 21600, Side::None}}}},
			{82, {L"upDownArrowCallout", {5400, 5400, 2700, 8100}, {{L"adj1", 3, -2, 0, 0, 21600, Side::Width}, {L"adj2", 1, -1, 0, 0, 10800, Side::Width}, {L"adj3", 2, 1, 0, 0, 0, Side::Height}, {L"adj4", 0, -2, 0, 0, 21600, Side::None}}}},
			{84, {L"bevel", {2700}, {{L"adj", 0, 1, 0, 0, 0, Side::None}}}},
			{85, {L"leftBracket", {1800}, {{L"adj", 0, 1, 0, 0, 0, Side::Height}}}},
			{86, {L"rightBracket", {1800}, {{L"adj", 0, 1, 0, 0, 0, Side::Height}}}},
			{87, {L"leftBrace", {1800, 10800}, {{L"adj1", 0, 1, 0, 0, 0, Side::Height}, {L"adj2", 1, 1, 0, 0, 0, Side::None}}}},
			{88, {L"rightBrace", {1800, 10800}, {{L"adj1", 0, 1, 0, 0, 0, Side::Height}, {L"adj2", 1, 1, 0, 0, 0, Side::None}}}},
			{92, {L"star24", {2700}, {{L"adj", 0, -1, 0, 0, 10800, Side::None}}}},
			{94, {L"notchedRightArrow", {16200, 5400}, {{L"adj1", 1, -2, 0, 0, 21600, Side::None}, {L"adj2", 0, -1, 0, 0, 21600, Side::Width}}}},
			{96, {L"smileyFace", {17520}, {{L"adj", 0, 1, 0, 0, -16515, Side::None}}}},
			{97, {L"verticalScroll", {2700}, {{L"adj", 0, 1, 0, 0, 0, Side::None}}}},
			{98, {L"horizontalScroll", {2700}, {{L"adj", 0, 1, 0, 0, 0, Side::None}}}},
			{102, {L"curvedRightArrow", {12960, 19440, 14400}, {{L"adj1", 1, 2, 0, -1, -21600, Side::Height}, {L"adj2", 0, -1, 0, 0, 21600, Side::Height}, {L"adj3", 2, -1, 0, 0, 21600, Side::Width}}}},
			{103, {L"curvedLeftArrow", {12960, 19440, 7200}, {{L"adj1", 1, 2, 0, -1, -21600, Side::Height}, {L"adj2", 0, -1, 0, 0, 21600, Side::Height}, {L"adj3", 2, 1, 0, 0, 0, Side::Width}}}},
			{104, {L"curvedUpArrow", {12960, 19440, 7200}, {{L"adj1", 1, 2, 0, -1, -21600, Side::Width}, {L"adj2", 0, -1, 0, 0, 21600, Side::Width}, {L"adj3", 2, 1, 0, 0, 0, Side::Height}}}},
			{105, {L"curvedDownArrow", {12960, 19440, 14400}, {{L"adj1", 1, 2, 0, -1, -21600, Side::Width}, {L"adj2", 0, -1, 0, 0, 21600, Side::Width}, {L"adj3", 2, -1, 0, 0, 21600, Side::Height}}}},
			{106, {L"cloudCallout", {1350, 25920}, {{L"adj1", 0, 1, 0, 0, -10800, Side::None}, {L"adj2", 1, 1, 0, 0, -10800, Side::None}}}},
			{107, {L"ellipseRibbon", {5400, 5400, 18900}, {{L"adj1", 1, 1, 0, 0, 0, Side::None}, {L"adj2", 0, -2, 0, 0, 21600, Side::None}, {L"adj3", 2, -1, 0, 0, 21600, Side::None}}}},
			{108, {L"ellipseRibbon2", {5400, 16200, 2700}, {{L"adj1", 1, -1, 0, 0, 21600, Side::None}, {L"adj2", 0, -2, 0, 0, 21600, Side::None}, {L"adj3", 2, 1, 0, 0, 0, Side::None}}}},
			{109, {L"flowChartProcess", {}, {}}},
			{110, {L"flowChartDecision", {}, {}}},
			{111, {L"flowChartInputOutput", {}, {}}},
			{112, {L"flowChartPredefinedProcess", {}, {}}},
			{113, {L"flowChartInternalStorage", {}, {}}},
			{114, {L"flowChartDocument", {}, {}}},
			{115, {L"flowChartMultidocument", {}, {}}},
			{116, {L"flowChartTerminator", {}, {}}},
			{117, {L"flowChartPreparation", {}, {}}},
			{118, {L"flowChartManualInput", {}, {}}},
			{119, {L"flowChartManualOperation", {}, {}}},
			{120, {L"flowChartConnector", {}, {}}},
			{121, {L"flowChartPunchedCard", {}, {}}},
			{122, {L"flowChartPunchedTape", {}, {}}},
			{123, {L"flowChartSummingJunction", {}, {}}},
			{124, {L"flowChartOr", {}, {}}},
			{125, {L"flowChartCollate", {}, {}}},
			{126, {L"flowChartSort", {}, {}}},
			{127, {L"flowChartExtract", {}, {}}},
			{128, {L"flowChartMerge", {}, {}}},
			{129, {L"flowChartOfflineStorage", {}, {}}},
			{130, {L"flowChartOnlineStorage", {}, {}}},
			{131, {L"flowChartMagneticTape", {}, {}}},
			{132, {L"flowChartMagneticDisk", {}, {}}},
			{133, {L"flowChartMagneticDrum", {}, {}}},
			{134, {L"flowChartDisplay", {}, {}}},
			{135, {L"flowChartDelay", {}, {}}},
			{176, {L"flowChartAlternateProcess", {2700}, {}}},
			{177, {L"flowChartOffpageConnector", {}, {}}},
			{178, {L"callout1", {-1800, 24300, -1800, 4050}, {{L"adj1", 3, 1, 0, 0, 0, Side::None}, {L"adj2", 2, 1, 0, 0, 0, Side::None}, {L"adj3", 1, 1, 0, 0, 0, Side::None}, {L"adj4", 0, 1, 0, 0, 0, Side::None}}}},
			{179, {L"accentCallout1", {-1800, 24300, -1800, 4050}, {{L"adj1", 3, 1, 0, 0, 0, Side::None}, {L"adj2", 2, 1, 0, 0, 0, Side::None}, {L"adj3", 1, 1, 0, 0, 0, Side::None}, {L"adj4", 0, 1, 0, 0, 0, Side::None}}}},
			{180, {L"borderCallout1", {-1800, 24300, -1800, 4050}, {{L"adj1", 3, 1, 0, 0, 0, Side::None}, {L"adj2", 2, 1, 0, 0, 0, Side::None}, {L"adj3", 1, 1, 0, 0, 0, Side::None}, {L"adj4", 0, 1, 0, 0, 0, Side::None}}}},
			{181, {L"accentBorderCallout1", {-1800, 24300, -1800, 4050}, {{L"adj1", 3, 1, 0, 0, 0, Side::None}, {L"adj2", 2, 1, 0, 0, 0, Side::None}, {L"adj3", 1, 1, 0, 0, 0, Side::None}, {L"adj4", 0, 1, 0, 0, 0, Side::None}}}},
			{183, {L"sun", {5400}, {{L"adj", 0, 1, 0, 0, 0, Side::None}}}},
			{184, {L"moon", {10800}, {{L"adj", 0, 1, 0, 0, 0, Side::None}}}},
			{185, {L"bracketPair", {3600}, {{L"adj", 0, 1, 0, 0, 0, Side::None}}}},
			{186, {L"bracePair", {1800}, {{L"adj", 0, 1, 0, 0, 0, Side::None}}}},
			{187, {L"star4", {8100}, {{L"adj", 0, -1, 0, 0, 10800, Side::None}}}},
			{188, {L"doubleWave", {1404, 10800}, {{L"adj1", 0, 1, 0, 0, 0, Side::None}, {L"adj2", 1, 1, 0, 0, -10800, Side::None}}}},
			{189, {L"actionButtonBlank", {1350}, {}}},
			{190, {L"actionButtonHome", {1350}, {}}},
			{191, {L"actionButtonHelp", {1350}, {}}},
			{192, {L"actionButtonInformation", {1350}, {}}},
			{193, {L"actionButtonForwardNext", {1350}, {}}},
			{194, {L"actionButtonBackPrevious", {1350}, {}}},
			{195, {L"actionButtonEnd", {1350}, {}}},
			{196, {L"actionButtonBeginning", {1350}, {}}},
			{197, {L"actionButtonReturn", {1350}, {}}},
			{198, {L"actionButtonDocument", {1350}, {}}},
			{199, {L"actionButtonSound", {1350}, {}}},
			{200, {L"actionButtonMovie", {1350}, {}}},
		};
		return presets;
	}

	inline const Preset* FindPreset(int type)
	{
		const auto found = Presets().find(type);
		return found == Presets().end() ? nullptr : &found->second;
	}

	/**
	 * @param values positions of the handles in the file, <c>has(i)</c> tells if there is one and <c>value(i)</c> what it is.
	 * @return a:prstGeom, empty if DrawingML doesn't have the shape.
	 */
	template<typename Has, typename Value>
	std::wstring PresetGeometry(int type, double width, double height, size_t count, Has has, Value value)
	{
		const Preset* preset = FindPreset(type);
		if (!preset) return L"";

		std::vector<double> old(preset->defaults.begin(), preset->defaults.end());
		for (size_t i = 0; i < old.size() && i < count; ++i)
		{
			if (has(i)) old[i] = value(i);
		}
		const double shorter = std::min(width, height);

		std::wstring result = std::wstring(L"<a:prstGeom prst=\"") + preset->name + L"\"><a:avLst>";
		for (const Handle& handle : preset->handles)
		{
			double position = old[handle.first] * handle.firstFactor + old[handle.second] * handle.secondFactor + handle.offset;
			if (shorter > 0 && handle.side != Side::None)
			{
				position *= (handle.side == Side::Width ? width : height) / shorter;
			}
			result += std::wstring(L"<a:gd name=\"") + handle.name + L"\" fmla=\"val " + std::to_wstring(std::lround(position * 100000. / 21600.)) + L"\"/>";
		}
		return result + L"</a:avLst></a:prstGeom>";
	}
}
