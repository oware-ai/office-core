/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once

#include <string>
#include <vector>

namespace OOX
{
namespace Spreadsheet
{
	class CStyles;
	class CWorkbook;

	// A part of the original package, copied byte for byte.
	struct CPreservedPart
	{
		std::wstring sName;        // package path without a leading '/', e.g. L"xl/drawings/drawing1.xml"
		std::wstring sContentType; // empty for relationship parts
		std::string  sData;
	};

	struct CPreservedDefinedName
	{
		std::wstring sXml;   // the <definedName> element as read
		bool bLocal = false; // scoped to the preserved sheet; localSheetId is reapplied on write
		std::wstring sScopeSheet; // otherwise, the editor sheet it is scoped to (by name: the editor renumbers sheets)
	};

	// A sheet the editor cannot represent (Excel 4.0 macro sheet, Excel 5.0 dialog sheet). It is kept out of
	// the editor's sheet list and carried through Editor.bin unchanged, so it can be
	// written back on save.
	struct CPreservedSheet
	{
		std::wstring sName;
		std::wstring sState;
		std::wstring sRelType;
		unsigned int nSheetId = 0;
		int nIndex = 0; // position in the original <sheets> list

		std::vector<CPreservedPart> arParts; // arParts[0] is the sheet part itself
		std::vector<CPreservedDefinedName> arDefinedNames;
		std::wstring sStyles; // a style sheet with the formats that the sheet uses, see CStylesCopy
	};

	// A picture that is shown in a cell. The cell points to it by the position among those with the same bWeb
	struct CCellPicture
	{
		std::wstring sFile; // empty if there is no such picture
		bool bWeb = false;  // of the function IMAGE
	};

	bool IsPreservedSheetRelType(const std::wstring& sRelType);
	// Parts of the workbook that belong to rich values and that the editor doesn't know, like the pictures in cells. They
	// travel with the preserved sheets, as a CPreservedSheet that has no sheet.
	bool IsPreservedPartRelType(const std::wstring& sRelType);
	// The pictures among them are listed in workbook.m_arCellPictures for the editor.
	void CollectPreservedParts(CWorkbook& workbook, const std::wstring& sPackageDir);

	// xlsx -> Editor.bin: moves sheets the editor cannot represent out of the workbook
	// model into workbook.m_arPreservedSheets and adjusts sheet indices accordingly.
	void CollectPreservedSheets(CWorkbook& workbook, const std::wstring& sPackageDir, const CStyles* pStyles);

	// Editor.bin -> xlsx: puts the sheets from workbook.m_arPreservedSheets back at their
	// original positions once the editor's sheets are in place, and adds the preserved parts. A file without macros can
	// have dialog sheets, but no macro sheets.
	void RestorePreservedSheets(CWorkbook& workbook, bool bMacroSheets, CStyles* pStyles);
}
}
