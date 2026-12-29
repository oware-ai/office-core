/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once

#include <iosfwd>
#include <string>
#include <vector>

#include "../CompositeObject.h"

namespace XLS
{
	// Since Excel 2007 the formats of a chart are in an .xls twice: in the records of Excel 97, and as DrawingML in
	// ShapePropsStream, TextPropsStream and RichTextStream. A program that knows only the records changes only them, so
	// each stream has a checksum of the records it was written with. The DrawingML counts as long as that still matches.
	//
	// The functions below give the bytes the checksum is made of. The published description of the format differs from
	// what Excel writes; this is what Excel writes.
	namespace ChartStreams
	{
		_UINT32 Checksum(const std::string& sData);

		std::string LineData(const BaseObjectPtr& pLineFormat);
		std::string AreaData(const BaseObjectPtr& pAreaFormat, const BaseObjectPtr& pFill);
		std::string MarkerData(const BaseObjectPtr& pMarkerFormat, const BaseObjectPtr& pAreaFormat, const BaseObjectPtr& pFill);

		// Labels, legends and the default text of a chart
		std::string TextData(const BaseObjectPtr& pText, const BaseObjectPtr& pFont, bool bAligned);
		// The labels of an axis
		std::string TickData(const BaseObjectPtr& pTick, const BaseObjectPtr& pFont, bool bCategories);

		struct Run
		{
			_UINT16			position;
			BaseObjectPtr	font;
		};
		std::string RichTextData(const BaseObjectPtr& pText, const BaseObjectPtr& pFont, const std::wstring& sText,
			const std::vector<Run>& arRuns, bool bChartTitle);

		// These return false when the stream is missing or no longer matches sData, and the records have to be written.
		// An empty stream that matches says that the format is automatic: then nothing is written.
		bool WriteShape(std::wostream& oStream, const std::vector<BaseObjectPtr>& arShapeProps, _UINT16 nContext, const std::string& sData);
		bool WriteText(std::wostream& oStream, const BaseObjectPtr& pTextProps, const std::string& sData);
		// The stream of a title has placeholders for the characters, which are only in the records
		bool WriteRichText(std::wostream& oStream, const BaseObjectPtr& pTextProps, const std::string& sData, const std::wstring& sText);
		bool HasRichText(const BaseObjectPtr& pTextProps);
		// The shadow of frames, series and markers, which has no settings
		void WriteShadow(std::wostream& oStream);
		// A zip file with the DrawingML in it, which no old record describes
		bool WriteShapePackage(std::wostream& oStream, const std::string& sPackage);
	}
}
