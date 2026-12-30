/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once

#include <algorithm>
#include <iterator>
#include <map>
#include <string>
#include <vector>

namespace OOX
{
	// The schema fixes the order of the children of these elements. Office refuses a file, or ignores a property, when they
	// come in another order.
	namespace SchemaOrder
	{
		typedef std::vector<std::wstring> Names;

		inline const Names* Find(const std::wstring& sParent)
		{
			static const Names oSides = { L"top", L"start", L"left", L"bottom", L"end", L"right", L"insideH", L"insideV", L"tl2br", L"tr2bl" };
			static const Names oNotes = { L"pos", L"numFmt", L"numStart", L"numRestart", L"footnote", L"endnote" };
			static const Names oLabel = { L"idx", L"dLbl", L"delete", L"layout", L"tx", L"numFmt", L"spPr", L"txPr", L"dLblPos", L"showLegendKey",
				L"showVal", L"showCatName", L"showSerName", L"showPercent", L"showBubbleSize", L"separator", L"showLeaderLines", L"leaderLines",
				L"extLst" };
			static const Names oChart = { L"barDir", L"ofPieType", L"scatterStyle", L"radarStyle", L"wireframe", L"grouping", L"varyColors", L"ser",
				L"dLbls", L"firstSliceAng", L"holeSize", L"dropLines", L"hiLowLines", L"upDownBars", L"marker", L"smooth",
				L"bubble3D", L"bubbleScale", L"showNegBubbles", L"sizeRepresents", L"gapWidth", L"gapDepth", L"overlap",
				L"shape", L"splitType", L"splitPos", L"custSplit", L"secondPieSize", L"serLines", L"bandFmts", L"axId",
				L"extLst" };
			static const Names oSeries = { L"idx", L"order", L"tx", L"spPr", L"invertIfNegative", L"pictureOptions", L"marker", L"explosion", L"dPt",
				L"dLbls", L"trendline", L"errBars", L"cat", L"val", L"xVal", L"yVal", L"smooth", L"shape", L"bubbleSize",
				L"bubble3D", L"extLst" };
			static const Names oAxis = { L"axId", L"scaling", L"delete", L"axPos", L"majorGridlines", L"minorGridlines", L"title", L"numFmt",
				L"majorTickMark", L"minorTickMark", L"tickLblPos", L"spPr", L"txPr", L"crossAx", L"crosses", L"crossesAt",
				L"crossBetween", L"auto", L"lblAlgn", L"lblOffset", L"baseTimeUnit", L"majorUnit", L"majorTimeUnit",
				L"minorUnit", L"minorTimeUnit", L"dispUnits", L"tickLblSkip", L"tickMarkSkip", L"noMultiLvlLbl", L"extLst" };
			static const std::map<std::wstring, Names> oOrder =
			{
				{ L"w:tcPr", { L"cnfStyle", L"tcW", L"gridSpan", L"hMerge", L"vMerge", L"tcBorders", L"shd", L"noWrap", L"tcMar", L"textDirection",
					L"tcFitText", L"vAlign", L"hideMark", L"headers", L"cellIns", L"cellDel", L"cellMerge", L"tcPrChange" } },
				{ L"w:tblPr", { L"tblStyle", L"tblpPr", L"tblOverlap", L"bidiVisual", L"tblStyleRowBandSize", L"tblStyleColBandSize", L"tblW", L"jc",
					L"tblCellSpacing", L"tblInd", L"tblBorders", L"shd", L"tblLayout", L"tblCellMar", L"tblLook", L"tblCaption", L"tblDescription",
					L"tblPrChange" } },
				{ L"w:tblPrEx", { L"tblW", L"jc", L"tblCellSpacing", L"tblInd", L"tblBorders", L"shd", L"tblLayout", L"tblCellMar", L"tblLook",
					L"tblPrExChange" } },
				{ L"w:tcBorders", oSides },
				{ L"w:tblBorders", oSides },
				{ L"w:tblCellMar", oSides },
				{ L"w:tcMar", oSides },
				{ L"w:pBdr", { L"top", L"left", L"bottom", L"right", L"between", L"bar" } },
				{ L"w:pPr", { L"pStyle", L"keepNext", L"keepLines", L"pageBreakBefore", L"framePr", L"widowControl", L"numPr", L"suppressLineNumbers",
					L"pBdr", L"shd", L"tabs", L"suppressAutoHyphens", L"kinsoku", L"wordWrap", L"overflowPunct", L"topLinePunct", L"autoSpaceDE",
					L"autoSpaceDN", L"bidi", L"adjustRightInd", L"snapToGrid", L"spacing", L"ind", L"contextualSpacing", L"mirrorIndents",
					L"suppressOverlap", L"jc", L"textDirection", L"textAlignment", L"textboxTightWrap", L"outlineLvl", L"divId", L"cnfStyle", L"rPr",
					L"sectPr", L"pPrChange" } },
				{ L"w:sectPr", { L"headerReference", L"footerReference", L"footnotePr", L"endnotePr", L"type", L"pgSz", L"pgMar", L"paperSrc",
					L"pgBorders", L"lnNumType", L"pgNumType", L"cols", L"formProt", L"vAlign", L"noEndnote", L"titlePg", L"textDirection", L"bidi",
					L"rtlGutter", L"docGrid", L"printerSettings", L"sectPrChange" } },
				{ L"w:footnotePr", oNotes },
				{ L"w:endnotePr", oNotes },
				{ L"w:settings", {
					L"writeProtection", L"view", L"zoom", L"removePersonalInformation", L"removeDateAndTime", L"doNotDisplayPageBoundaries",
					L"displayBackgroundShape", L"printPostScriptOverText", L"printFractionalCharacterWidth", L"printFormsData", L"embedTrueTypeFonts",
					L"embedSystemFonts", L"saveSubsetFonts", L"saveFormsData", L"mirrorMargins", L"alignBordersAndEdges", L"bordersDoNotSurroundHeader",
					L"bordersDoNotSurroundFooter", L"gutterAtTop", L"hideSpellingErrors", L"hideGrammaticalErrors", L"activeWritingStyle", L"proofState",
					L"formsDesign", L"attachedTemplate", L"linkStyles", L"stylePaneFormatFilter", L"stylePaneSortMethod", L"documentType", L"mailMerge",
					L"revisionView", L"trackRevisions", L"doNotTrackMoves", L"doNotTrackFormatting", L"documentProtection", L"autoFormatOverride",
					L"styleLockTheme", L"styleLockQFSet", L"defaultTabStop", L"autoHyphenation", L"consecutiveHyphenLimit", L"hyphenationZone",
					L"doNotHyphenateCaps", L"showEnvelope", L"summaryLength", L"clickAndTypeStyle", L"defaultTableStyle", L"evenAndOddHeaders",
					L"bookFoldRevPrinting", L"bookFoldPrinting", L"bookFoldPrintingSheets", L"drawingGridHorizontalSpacing", L"drawingGridVerticalSpacing",
					L"displayHorizontalDrawingGridEvery", L"displayVerticalDrawingGridEvery", L"doNotUseMarginsForDrawingGridOrigin",
					L"drawingGridHorizontalOrigin", L"drawingGridVerticalOrigin", L"doNotShadeFormData", L"noPunctuationKerning", L"characterSpacingControl",
					L"printTwoOnOne", L"strictFirstAndLastChars", L"noLineBreaksAfter", L"noLineBreaksBefore", L"savePreviewPicture", L"doNotValidateAgainstSchema",
					L"saveInvalidXml", L"ignoreMixedContent", L"alwaysShowPlaceholderText", L"doNotDemarcateInvalidXml", L"saveXmlDataOnly", L"useXSLTWhenSaving",
					L"saveThroughXslt", L"showXMLTags", L"alwaysMergeEmptyNamespace", L"updateFields", L"hdrShapeDefaults", L"footnotePr", L"endnotePr", L"compat",
					L"docVars", L"rsids", L"mathPr", L"attachedSchema", L"themeFontLang", L"clrSchemeMapping", L"doNotIncludeSubdocsInStats",
					L"doNotAutoCompressPictures", L"forceUpgrade", L"captions", L"readModeInkLockDown", L"smartTagType", L"schemaLibrary", L"shapeDefaults",
					L"doNotEmbedSmartTags", L"decimalSymbol", L"listSeparator", L"docId", L"discardImageEditingData", L"defaultImageDpi" } },
				{ L"w:compat", { L"useSingleBorderforContiguousCells", L"wpJustification", L"noTabHangInd", L"noLeading", L"spaceForUL", L"noColumnBalance",
				    L"balanceSingleByteDoubleByteWidth", L"noExtraLineSpacing", L"doNotLeaveBackslashAlone", L"ulTrailSpace", L"doNotExpandShiftReturn",
				    L"spacingInWholePoints", L"lineWrapLikeWord6", L"printBodyTextBeforeHeader", L"printColBlack", L"wpSpaceWidth", L"showBreaksInFrames",
				    L"subFontBySize", L"suppressBottomSpacing", L"suppressTopSpacing", L"suppressSpacingAtTopOfPage", L"suppressTopSpacingWP",
				    L"suppressSpBfAfterPgBrk", L"swapBordersFacingPages", L"convMailMergeEsc", L"truncateFontHeightsLikeWP6", L"mwSmallCaps",
				    L"usePrinterMetrics", L"doNotSuppressParagraphBorders", L"wrapTrailSpaces", L"footnoteLayoutLikeWW8", L"shapeLayoutLikeWW8",
				    L"alignTablesRowByRow", L"forgetLastTabAlignment", L"adjustLineHeightInTable", L"autoSpaceLikeWord95", L"noSpaceRaiseLower",
				    L"doNotUseHTMLParagraphAutoSpacing", L"layoutRawTableWidth", L"layoutTableRowsApart", L"useWord97LineBreakRules", L"doNotBreakWrappedTables",
				    L"doNotSnapToGridInCell", L"selectFldWithFirstOrLastChar", L"applyBreakingRules", L"doNotWrapTextWithPunct", L"doNotUseEastAsianBreakRules",
				    L"useWord2002TableStyleRules", L"growAutofit", L"useFELayout", L"useNormalStyleForList", L"doNotUseIndentAsNumberingTabStop",
				    L"useAltKinsokuLineBreakRules", L"allowSpaceOfSameStyleInTable", L"doNotSuppressIndentation", L"doNotAutofitConstrainedTables",
				    L"autofitToFirstFixedWidthCell", L"underlineTabInNumList", L"displayHangulFixedWidth", L"splitPgBreakAndParaMark",
				    L"doNotVertAlignCellWithSp", L"doNotBreakConstrainedForcedTable", L"doNotVertAlignInTxbx", L"useAnsiKerningPairs", L"cachedColBalance",
				    L"compatSetting" } },
				{ L"w:tblStylePr", { L"pPr", L"rPr", L"tblPr", L"trPr", L"tcPr" } },
				{ L"m:mPr", { L"baseJc", L"plcHide", L"rSpRule", L"cGpRule", L"rSp", L"cSp", L"cGp", L"mcs", L"ctrlPr" } },
				{ L"m:rPr", { L"lit", L"nor", L"scr", L"sty", L"brk", L"aln" } },
				{ L"m:acc", { L"accPr", L"e" } },
				{ L"m:accPr", { L"chr", L"ctrlPr" } },
				{ L"m:bar", { L"barPr", L"e" } },
				{ L"m:barPr", { L"pos", L"ctrlPr" } },
				{ L"m:box", { L"boxPr", L"e" } },
				{ L"m:boxPr", { L"opEmu", L"noBreak", L"diff", L"brk", L"aln", L"ctrlPr" } },
				{ L"m:borderBox", { L"borderBoxPr", L"e" } },
				{ L"m:borderBoxPr", { L"hideTop", L"hideBot", L"hideLeft", L"hideRight", L"strikeH", L"strikeV", L"strikeBLTR", L"strikeTLBR", L"ctrlPr" } },
				{ L"m:d", { L"dPr", L"e" } },
				{ L"m:dPr", { L"begChr", L"sepChr", L"endChr", L"grow", L"shp", L"ctrlPr" } },
				{ L"m:eqArr", { L"eqArrPr", L"e" } },
				{ L"m:eqArrPr", { L"baseJc", L"maxDist", L"objDist", L"rSpRule", L"rSp", L"ctrlPr" } },
				{ L"m:f", { L"fPr", L"num", L"den" } },
				{ L"m:fPr", { L"type", L"ctrlPr" } },
				{ L"m:func", { L"funcPr", L"fName", L"e" } },
				{ L"m:groupChr", { L"groupChrPr", L"e" } },
				{ L"m:groupChrPr", { L"chr", L"pos", L"vertJc", L"ctrlPr" } },
				{ L"m:limLow", { L"limLowPr", L"e", L"lim" } },
				{ L"m:limUpp", { L"limUppPr", L"e", L"lim" } },
				{ L"m:m", { L"mPr", L"mr" } },
				{ L"m:mcPr", { L"count", L"mcJc" } },
				{ L"m:nary", { L"naryPr", L"sub", L"sup", L"e" } },
				{ L"m:naryPr", { L"chr", L"limLoc", L"grow", L"subHide", L"supHide", L"ctrlPr" } },
				{ L"m:phant", { L"phantPr", L"e" } },
				{ L"m:phantPr", { L"show", L"zeroWid", L"zeroAsc", L"zeroDesc", L"transp", L"ctrlPr" } },
				{ L"m:rad", { L"radPr", L"deg", L"e" } },
				{ L"m:radPr", { L"degHide", L"ctrlPr" } },
				{ L"m:sPre", { L"sPrePr", L"sub", L"sup", L"e" } },
				{ L"m:sSub", { L"sSubPr", L"e", L"sub" } },
				{ L"m:sSubSup", { L"sSubSupPr", L"e", L"sub", L"sup" } },
				{ L"m:sSubSupPr", { L"alnScr", L"ctrlPr" } },
				{ L"m:sSup", { L"sSupPr", L"e", L"sup" } },
				{ L"c:scaling", { L"logBase", L"orientation", L"max", L"min", L"extLst" } },
				{ L"c:dLbl", oLabel },
				{ L"c:dLbls", oLabel },
				{ L"c:lineChart", oChart },
				{ L"c:line3DChart", oChart },
				{ L"c:stockChart", oChart },
				{ L"c:scatterChart", oChart },
				{ L"c:radarChart", oChart },
				{ L"c:barChart", oChart },
				{ L"c:bar3DChart", oChart },
				{ L"c:areaChart", oChart },
				{ L"c:area3DChart", oChart },
				{ L"c:pieChart", oChart },
				{ L"c:pie3DChart", oChart },
				{ L"c:doughnutChart", oChart },
				{ L"c:ofPieChart", oChart },
				{ L"c:bubbleChart", oChart },
				{ L"c:surfaceChart", oChart },
				{ L"c:surface3DChart", oChart },
				{ L"c:ser", oSeries },
				{ L"c:dPt", { L"idx", L"invertIfNegative", L"marker", L"bubble3D", L"explosion", L"spPr", L"pictureOptions",
					L"extLst" } },
				{ L"c:catAx", oAxis },
				{ L"c:dateAx", oAxis },
				{ L"c:serAx", oAxis },
				{ L"c:valAx", oAxis }
			};
			std::map<std::wstring, Names>::const_iterator pFind = oOrder.find(sParent);
			return pFind == oOrder.end() ? nullptr : &pFind->second;
		}

		// sName with or without a prefix. Elements that aren't in the list stay behind the one before them.
		inline size_t GetRank(const Names& oNames, const std::wstring& sName, size_t nPrevious)
		{
			size_t nColon = sName.find(L':');
			Names::const_iterator pFind = std::find(oNames.begin(), oNames.end(), nColon == std::wstring::npos ? sName : sName.substr(nColon + 1));
			return pFind == oNames.end() ? nPrevious : (size_t)(pFind - oNames.begin());
		}

		struct Child
		{
			size_t nRank;
			std::wstring sXml;

			bool operator<(const Child& oOther) const { return nRank < oOther.nRank; }
		};

		// Position behind the element that starts at nStart, npos if the XML isn't what we expect
		inline size_t FindEnd(const std::wstring& sXml, size_t nStart)
		{
			int nDepth = 0;
			size_t nPos = nStart;
			while (nPos < sXml.length() && L'<' == sXml[nPos])
			{
				wchar_t cQuote = 0;
				size_t nEnd = nPos + 1;
				for (; nEnd < sXml.length() && (cQuote || L'>' != sXml[nEnd]); ++nEnd)
				{
					if (cQuote)
						cQuote = cQuote == sXml[nEnd] ? 0 : cQuote;
					else if (L'"' == sXml[nEnd] || L'\'' == sXml[nEnd])
						cQuote = sXml[nEnd];
				}
				if (nEnd >= sXml.length() || L'!' == sXml[nPos + 1] || L'?' == sXml[nPos + 1])
					return std::wstring::npos;
				if (L'/' == sXml[nPos + 1])
					--nDepth;
				else if (L'/' != sXml[nEnd - 1])
					++nDepth;
				if (nDepth <= 0)
					return 0 == nDepth ? nEnd + 1 : std::wstring::npos;
				nPos = sXml.find(L'<', nEnd);
			}
			return std::wstring::npos;
		}

		// sXml: only the children, without their parent. XML that can't be split stays as it is.
		inline std::wstring Sort(const std::wstring& sParent, const std::wstring& sXml)
		{
			const Names* pNames = Find(sParent);
			std::vector<Child> arChildren;
			size_t nRank = 0;
			for (size_t nPos = 0; pNames && nPos < sXml.length();)
			{
				size_t nEnd = FindEnd(sXml, nPos);
				if (std::wstring::npos == nEnd)
					return sXml;
				size_t nName = sXml.find_first_of(L" \t\r\n/>", nPos + 1);
				nRank = GetRank(*pNames, sXml.substr(nPos + 1, nName - nPos - 1), nRank);
				arChildren.push_back({ nRank, sXml.substr(nPos, nEnd - nPos) });
				nPos = nEnd;
			}
			if (std::is_sorted(arChildren.begin(), arChildren.end()))
				return sXml;

			std::stable_sort(arChildren.begin(), arChildren.end());
			std::wstring sResult;
			for (const Child& oChild : arChildren)
				sResult += oChild.sXml;
			return sResult;
		}

		// All elements in sXml with everything in them
		inline std::wstring SortAll(const std::wstring& sXml)
		{
			std::wstring sResult;
			for (size_t nPos = 0; nPos < sXml.length();)
			{
				size_t nEnd = FindEnd(sXml, nPos);
				if (std::wstring::npos == nEnd)
					return sResult + sXml.substr(nPos);

				std::wstring sElement = sXml.substr(nPos, nEnd - nPos);
				size_t nFirst = sElement.find(L'<', 1), nLast = sElement.rfind(L'<');
				nPos = nEnd;
				if (nFirst < nLast && L'>' == sElement[nFirst - 1]) // it has elements, and no text before them
				{
					std::wstring sName = sElement.substr(1, sElement.find_first_of(L" \t\r\n/>", 1) - 1);
					sElement = sElement.substr(0, nFirst) + Sort(sName, SortAll(sElement.substr(nFirst, nLast - nFirst))) + sElement.substr(nLast);
				}
				sResult += sElement;
			}
			return sResult;
		}

		// For what a writer wrote since nStart. The length stays the same.
		template<typename Writer>
		void SortWritten(const std::wstring& sParent, Writer& oWriter, size_t nStart)
		{
			if (oWriter.GetCurSize() <= nStart)
				return;
			std::wstring sSorted = Sort(sParent, oWriter.GetSubData(nStart, oWriter.GetCurSize() - nStart));
			std::copy(sSorted.begin(), sSorted.end(), oWriter.GetBuffer() + nStart);
		}
	}
}
