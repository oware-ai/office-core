/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once

#include "../Common/Base/XmlTools.h"
#include "../XlsFile/Format/Logic/Biff_structures/ODRAW/OfficeArtFOPTE.h"

#include <map>
#include <optional>
#include <string>
#include <vector>

namespace DocFileFormat
{
	// The properties of a shape or picture as VML: everything that needs no more than the property itself ([MS-ODRAW] 2.3).
	// Default values aren't written.
	class ShapeDetails
	{
	public:
		explicit ShapeDetails(const std::vector<ODRAW::OfficeArtFOPTEPtr>& arOptions, bool bPicture = false);

		std::optional<int> Get(int nId) const;
		// A flag of a set of boolean properties, empty when the shape doesn't say
		std::optional<bool> Flag(int nId, int nBit) const;
		// A text, escaped for XML when it was read
		std::wstring Text(int nId) const;

		// The name of the shape; empty if it has none
		std::wstring GetName() const;
		// The address of a picture which is only linked
		std::wstring GetPictureLink() const;
		// Whether the shape stands in the line of text
		bool IsInline() const;

		// How the shape is printed in black and white
		void WriteBlackWhite(XMLTools::CStringXmlWriter& oWriter) const;
		void WriteAttributes(XMLTools::CStringXmlWriter& oWriter) const;
		void WriteElements(XMLTools::CStringXmlWriter& oWriter) const;
		// The lines around a picture in the text
		void WriteBorderColors(XMLTools::CStringXmlWriter& oWriter) const;
		// Colours of the system and colours made from the colour of the fill have a name in VML
		static std::wstring GetColorName(int nColor);

		std::wstring GetStyle() const;
		std::wstring GetTextboxStyle() const;
		std::wstring GetTextPathStyle() const;

		void CompleteFill(XMLTools::XMLElement& oFill) const;
		void CompleteStroke(XMLTools::XMLElement& oStroke) const;
		void CompleteShadow(XMLTools::XMLElement& oShadow) const;
		void CompleteExtrusion(XMLTools::XMLElement& oExtrusion) const;
		void CompleteTextPath(XMLTools::XMLElement& oTextPath) const;
		void CompleteImage(XMLTools::XMLElement& oImage) const;
		void CompletePath(XMLTools::XMLElement& oPath) const;

	private:
		std::wstring GetMatrix(int nFirst, int nPerspective) const;

		std::map<int, ODRAW::OfficeArtFOPTEPtr> m_mapOptions;
		std::map<int, unsigned int> m_mapFlags;
		bool m_bPicture; // the type of a picture has other defaults
	};
}
