/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once

#include <string>
#include <vector>

#include "../../DesktopEditor/xml/include/xmlutils.h"
#include "../Binary/Presentation/BinaryFileReaderWriter.h"

namespace OOX
{
	class IFileContainer;
}
namespace PPTX
{
	// The extensions of the properties of a shape or of a picture that the editor doesn't use: the fill, line and effects
	// that a shape had before they were turned off, the original of a picture with artistic effects
	class CKeptExtensions
	{
	public:
		// oList: extLst
		void Read(XmlUtils::CXmlNode& oList);
		void Read(XmlUtils::CXmlLiteReader& oList);
		void Add(const std::wstring& sExtension);
		// pContainer: the part that they are in, for the files they point to
		bool IsEmpty() const { return m_arItems.empty(); }

		// As a part of a record
		void Store(NSBinPptxRW::CBinaryFileWriter* pWriter, const OOX::IFileContainer* pContainer) const;
		void Restore(NSBinPptxRW::CBinaryFileReader* pReader);

		// As a record. Reading starts after its type
		void toPPTY(NSBinPptxRW::CBinaryFileWriter* pWriter, const OOX::IFileContainer* pContainer) const;
		void fromPPTY(NSBinPptxRW::CBinaryFileReader* pReader);

		// The form control in Word that a shape or picture shows. oObject: w:object or w:pict. Never a part of the extensions
		// in the saved file
		void AddControl(XmlUtils::CXmlNode& oObject);
		// Around the shape sShape. Empty if there is no control
		std::wstring GetControl(const std::wstring& sShape) const;

		// Attributes of the shape itself, for the same reason in the list
		void AddShapeAttributes(XmlUtils::CXmlNode& oShape);
		void AddShapeAttributes(XmlUtils::CXmlLiteReader& oShape);
		void Append(const CKeptExtensions& oOther);
		std::wstring GetShapeAttribute(const std::wstring& sName) const;

		// Without extLst
		std::wstring GetXml() const;
		std::wstring toXML() const;

	private:
		std::vector<std::wstring> m_arItems; // a:ext
	};
	// What a picture has besides the file that is shown: extensions, the compression and the resolution, and the file
	// it is linked to
	class CKeptPicture
	{
	public:
		CKeptExtensions oExtensions;
		std::wstring sCompression, sResolution, sLink;

		bool IsEmpty() const;
		void toPPTY(NSBinPptxRW::CBinaryFileWriter* pWriter, const OOX::IFileContainer* pContainer) const;
		void fromPPTY(NSBinPptxRW::CBinaryFileReader* pReader);

		// Of a picture that isn't in the package. Empty for others
		static std::wstring GetLink(const std::wstring& sId, const OOX::IFileContainer* pContainer);
		static std::wstring AddLink(const std::wstring& sLink, NSBinPptxRW::CBinaryFileReader* pReader);
	};
} // namespace PPTX
