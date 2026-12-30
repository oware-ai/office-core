/*
 * Copyright (C) Ascensio System SIA, 2009-2026
 *
 * This program is a free software product. You can redistribute it and/or
 * modify it under the terms of the GNU Affero General Public License (AGPL)
 * version 3 as published by the Free Software Foundation, together with the
 * additional terms provided in the LICENSE file.
 *
 * This program is distributed WITHOUT ANY WARRANTY; without even the implied
 * warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. For
 * details, see the GNU AGPL at: https://www.gnu.org/licenses/agpl-3.0.html
 *
 * You can contact Ascensio System SIA by email at info@onlyoffice.com
 * or by postal mail at 20A-6 Ernesta Birznieka-Upisha Street, Riga,
 * LV-1050, Latvia, European Union.
 *
 * The interactive user interfaces in modified versions of the Program
 * are required to display Appropriate Legal Notices in accordance with
 * Section 5 of the GNU AGPL version 3.
 *
 * No trademark rights are granted under this License.
 *
 * All non-code elements of the Product, including illustrations,
 * icon sets, and technical writing content, are licensed under the
 * Creative Commons Attribution-ShareAlike 4.0 International License:
 * https://creativecommons.org/licenses/by-sa/4.0/legalcode
 *
 * This license applies only to such non-code elements and does not
 * modify or replace the licensing terms applicable to the Program's
 * source code, which remains licensed under the GNU Affero General
 * Public License v3.
 *
 * SPDX-License-Identifier: AGPL-3.0-only
 */

/*
 * SPDX-FileCopyrightText: Euro-Office contributors
 * Modified by Euro-Office contributors, see MODIFICATIONS.txt
 */

#include "PieceTable.h"

#include <algorithm>
#include <cstdlib>
#include <set>

namespace DocFileFormat
{
	PieceTable::PieceTable (FileInformationBlock *fib, POLE::Stream *tableStream, POLE::Stream* wordStream)
	{
		m_bExtCharWord95 = (fib->m_nWordVersion > 0) && fib->m_FibBase.fExtChar;
		m_iterCharSize = Pieces.end();
		m_nWordVersion = fib->m_nWordVersion;

		if (fib->m_FibWord97.lcbClx < 1/* || !fib->m_FibBase.fComplex*/) return;

		int streamSize = wordStream->size();

		// Read the bytes of complex file information
		unsigned char* clx = new unsigned char[fib->m_FibWord97.lcbClx];

		if (tableStream)
		{
			tableStream->seek(fib->m_FibWord97.fcClx);
			tableStream->read(clx, (int)fib->m_FibWord97.lcbClx);
		}
		else
		{
			delete [] clx;
			return;
		}

		Pieces = std::list<PieceDescriptor>();
		m_iterCharSize = Pieces.end();

		FileCharacterPositions	= new std::map<int, int>();
		CharacterPositions		= new std::map<int, int>();

		int pos = 0;
		bool goon = true;
		while (goon)
		{
			try
			{
				unsigned char type = clx[pos];

				// check if the type of the entry is a piece table

				if (2 == type)
				{					
					// piecetable was found
					goon = false;

					int lcb = FormatUtils::BytesToInt32( clx, pos + 1, fib->m_FibWord97.lcbClx );

					//read the piece table
					unsigned char* piecetable = new unsigned char[lcb];
					memcpy(piecetable, (clx + pos + 5), lcb);

					//count of PCD _entries
					int n = (lcb - 4) / 12;

					//and n piece descriptors
					for (int i = 0; i < n; ++i)
					{
						//read the CP 
						int indexCp = i * 4;
						int cp = FormatUtils::BytesToInt32(piecetable, indexCp, lcb);

						//read the next CP
						int indexCpNext = (i+1) * 4;
						int cpNext = FormatUtils::BytesToInt32(piecetable, indexCpNext, lcb);

						if (cpNext > streamSize)
						{
							cpNext = streamSize;
						}

						//read the PCD
						int indexPcd = ((n + 1) * 4) + (i * 8);
						unsigned char *pcdBytes = new unsigned char[8];

						memcpy(pcdBytes, (piecetable + indexPcd), 8);

						PieceDescriptor pcd(pcdBytes, 8, fib->m_CodePage);

						pcd.cpStart	=	cp;
						pcd.cpEnd	=	cpNext;

						//add pcd
						Pieces.push_back(pcd);
						m_mapModifiers[cp] = pcd.prm;

						//add positions
						int f = (int)pcd.fc;
						int multi = 1;

						if ( pcd.code_page == ENCODING_UTF16 )
						{
							multi = 2;
						}

						for (int c = pcd.cpStart; c < pcd.cpEnd; ++c)
						{
							if (FileCharacterPositions->find(c) == FileCharacterPositions->end())
								FileCharacterPositions->insert(Int_Pair(c, f));

							if (CharacterPositions->find(f) == CharacterPositions->end())
								CharacterPositions->insert(Int_Pair(f, c));

							f += multi;
						}

						RELEASEARRAYOBJECTS( pcdBytes );
					}

					int maxCp = (int)FileCharacterPositions->size();

					FileCharacterPositions->insert( Int_Pair( maxCp, fib->m_FibBase.fcMac ) );
					CharacterPositions->insert( Int_Pair( fib->m_FibBase.fcMac, maxCp ) );

					RELEASEARRAYOBJECTS(piecetable);
				}				
				else if (type == 1)	// changes a piece can refer to
				{
					const int cb = pos + 3 <= (int)fib->m_FibWord97.lcbClx ? FormatUtils::BytesToUInt16( clx, pos + 1, fib->m_FibWord97.lcbClx ) : 0;
					const int start = pos + 1 + 2;
					pos = start + cb;

					if (pos >= (int)fib->m_FibWord97.lcbClx) goon = false; // there is no piece table after it
					else m_arModifiers.emplace_back(clx + start, clx + pos);
				}
				else
				{
					goon = false;
				}
			}
			catch (...)
			{
				goon = false;
			}
		}

		RELEASEARRAYOBJECTS(clx);
		m_carriageIter = Pieces.begin();
	}

	namespace
	{
		// Properties that Word also stores in a form for older versions
		const std::vector<std::vector<int>> arSameProperty =
		{
			{ sprmCIco, sprmCCv }, { 0x4866, 0xCA71 }, { 0x6865, 0xCA72 }, { 0x2403, 0x2461 },
			{ 0x840E, 0x845D }, { 0x840F, 0x845E }, { 0x8411, 0x8460 }, { 0x442D, 0xC64D },
			{ 0x6424, 0xC64E }, { 0x6425, 0xC64F }, { 0x6426, 0xC650 }, { 0x6427, 0xC651 }, { 0x6428, 0xC652 }
		};
		bool IsSameProperty(int code1, int code2)
		{
			if (code1 == code2) return true;
			for (const std::vector<int>& codes : arSameProperty)
			{
				if (codes.end() != std::find(codes.begin(), codes.end(), code1)) return codes.end() != std::find(codes.begin(), codes.end(), code2);
			}
			return false;
		}
		void Remove(std::vector<SinglePropertyModifier>& properties, int code)
		{
			properties.erase(std::remove_if(properties.begin(), properties.end(), [code](const SinglePropertyModifier& property) { return property.OpCode == code; }), properties.end());
		}
		int GetNumber(const SinglePropertyModifier& property)
		{
			if (property.argumentsSize == 1) return (signed char)property.Arguments[0];
			if (property.argumentsSize == 2) return FormatUtils::BytesToInt16(property.Arguments, 0, 2);
			return property.argumentsSize >= 4 ? FormatUtils::BytesToInt32(property.Arguments, 0, property.argumentsSize) : 0;
		}

		struct Tabs
		{
			std::map<short, unsigned char> added;
			std::set<short> removed;

			void Read(const SinglePropertyModifier& property)
			{
				const bool hasTolerance = property.OpCode == sprmPChgTabs;
				const unsigned char* data = property.Arguments;
				const size_t size = property.argumentsSize;
				if (size < 1) return;

				const size_t countRemoved = data[0], posAdded = 1 + countRemoved * (hasTolerance ? 4 : 2);
				for (size_t i = 0; i < countRemoved && posAdded <= size; ++i)
				{
					const short pos = FormatUtils::BytesToInt16(const_cast<unsigned char*>(data), 1 + (int)i * 2, (int)size);
					const int tolerance = hasTolerance ? FormatUtils::BytesToInt16(const_cast<unsigned char*>(data), 1 + (int)(countRemoved + i) * 2, (int)size) : 0;

					for (std::map<short, unsigned char>::iterator it = added.begin(); it != added.end();)
					{
						if (std::abs(it->first - pos) <= tolerance) it = added.erase(it);
						else ++it;
					}
					removed.insert(pos);
				}
				const size_t countAdded = posAdded < size ? data[posAdded] : 0;
				if (posAdded + 1 + countAdded * 3 > size) return;
				for (size_t i = 0; i < countAdded; ++i)
				{
					const short pos = FormatUtils::BytesToInt16(const_cast<unsigned char*>(data), (int)(posAdded + 1 + i * 2), (int)size);
					added[pos] = data[posAdded + 1 + countAdded * 2 + i];
					removed.erase(pos);
				}
			}
			SinglePropertyModifier Write() const
			{
				std::vector<unsigned char> data;
				const auto add = [&data](short pos) { data.push_back((unsigned char)(pos & 0xFF)); data.push_back((unsigned char)((pos >> 8) & 0xFF)); };

				data.push_back((unsigned char)removed.size());
				for (short pos : removed) add(pos);
				data.push_back((unsigned char)added.size());
				for (const std::pair<const short, unsigned char>& tab : added) add(tab.first);
				for (const std::pair<const short, unsigned char>& tab : added) data.push_back(tab.second);

				return SinglePropertyModifier(sprmPChgTabsPapx, (int)data.size(), data.data());
			}
		};

		void ChangeParagraph(ParagraphPropertyExceptions& papx, const std::vector<SinglePropertyModifier>& changes)
		{
			std::vector<SinglePropertyModifier>& properties = *papx.grpprl;
			std::set<int> changed;

			for (const SinglePropertyModifier& change : changes)
			{
				if (change.Type == TAP) properties.push_back(change);
				if (change.Type != PAP) continue;

				switch ((int)change.OpCode)
				{
				case sprmPIstd:
					papx.istd = (unsigned short)GetNumber(change);
					break;
				case sprmPIncLvl:
					if (papx.istd >= 1 && papx.istd <= 9) papx.istd = (unsigned short)(std::max)(1, (std::min)(9, papx.istd + GetNumber(change)));
					break;
				case sprmPIstdPermute:
				{
					if (change.argumentsSize < 5) break;
					const int first = FormatUtils::BytesToUInt16(change.Arguments, 1, change.argumentsSize), last = FormatUtils::BytesToUInt16(change.Arguments, 3, change.argumentsSize);
					const int pos = 5 + (papx.istd - first) * 2;
					if (papx.istd >= first && papx.istd <= last && pos + 2 <= (int)change.argumentsSize) papx.istd = FormatUtils::BytesToUInt16(change.Arguments, pos, change.argumentsSize);
				}break;
				case sprmPDtap:
				{
					// The depth in tables is relative here
					int depth = 0;
					for (const SinglePropertyModifier& property : properties)
					{
						if (property.OpCode == sprmPFInTable && property.argumentsSize > 0 && property.Arguments[0] == 1 && depth < 1) depth = 1;
						if (property.OpCode == sprmPItap) depth = GetNumber(property);
					}
					depth = (std::max)(0, depth + GetNumber(change));

					for (int code : { (int)sprmPFInTable, (int)sprmPItap }) Remove(properties, code);
					if (depth < 1)
					{
						for (int code : { (int)sprmPFTtp, (int)sprmPFInnerTableCell, (int)sprmPFInnerTtp }) Remove(properties, code);
						break;
					}
					unsigned char inTable = 1, value[4] = { (unsigned char)(depth & 0xFF), (unsigned char)((depth >> 8) & 0xFF), 0, 0 };
					properties.push_back(SinglePropertyModifier(sprmPFInTable, 1, &inTable));
					properties.push_back(SinglePropertyModifier(sprmPItap, 4, value));
				}break;
				case sprmPChgTabs:
				case sprmPChgTabsPapx:
				{
					Tabs tabs;
					for (const SinglePropertyModifier& property : properties)
					{
						if (property.OpCode == sprmPChgTabs || property.OpCode == sprmPChgTabsPapx) tabs.Read(property);
					}
					tabs.Read(change);
					Remove(properties, sprmPChgTabs);
					Remove(properties, sprmPChgTabsPapx);
					properties.push_back(tabs.Write());
				}break;
				default:
					properties.erase(std::remove_if(properties.begin(), properties.end(), [&](const SinglePropertyModifier& property)
					{
						return property.OpCode == change.OpCode || (IsSameProperty(property.OpCode, change.OpCode) && changed.end() == changed.find(property.OpCode));
					}), properties.end());
					properties.push_back(change);
					changed.insert(change.OpCode);
					break;
				}
			}
		}
		void ChangeCharacters(CharacterPropertyExceptions& chpx, const std::vector<SinglePropertyModifier>& changes)
		{
			std::vector<SinglePropertyModifier>& properties = *chpx.grpprl;
			std::set<int> changed;

			for (const SinglePropertyModifier& change : changes)
			{
				if (change.Type != CHP) continue;

				if (change.OpCode == sprmCPlain)
				{
					// The text gets the look of its style, what makes it special stays
					properties.erase(std::remove_if(properties.begin(), properties.end(), [](const SinglePropertyModifier& property)
					{
						return !property.fSpec && property.OpCode != sprmCIstd;
					}), properties.end());
					changed.clear();
					continue;
				}
				properties.erase(std::remove_if(properties.begin(), properties.end(), [&](const SinglePropertyModifier& property)
				{
					return property.OpCode == change.OpCode || (IsSameProperty(property.OpCode, change.OpCode) && changed.end() == changed.find(property.OpCode));
				}), properties.end());
				properties.push_back(change);
				changed.insert(change.OpCode);
			}
		}
	}

	unsigned short PieceTable::GetModifier(int cp) const
	{
		if (m_nWordVersion > 0) return 0; // these have other codes

		std::map<int, unsigned short>::const_iterator it = m_mapModifiers.upper_bound(cp);
		return it == m_mapModifiers.begin() ? 0 : (--it)->second;
	}

	int PieceTable::GetCharacterPosition(int fc) const
	{
		if (!CharacterPositions) return -1;

		std::map<int, int>::const_iterator it = CharacterPositions->find(fc);
		return it == CharacterPositions->end() ? -1 : it->second;
	}

	std::vector<SinglePropertyModifier> PieceTable::GetModifiers(unsigned short prm) const
	{
		std::vector<SinglePropertyModifier> result;
		if (prm & 1)
		{
			const size_t index = prm >> 1;
			if (index < m_arModifiers.size())
			{
				std::vector<unsigned char> data = m_arModifiers[index];
				result = *PropertyExceptions(data.data(), (int)data.size(), m_nWordVersion).grpprl;
			}
			return result;
		}

		// A single property with an operand of one byte
		static const std::map<int, int> codes =
		{
			{ 0x00, 0x2879 }, { 0x04, 0x2602 }, { 0x05, 0x2403 }, { 0x07, 0x2405 }, { 0x08, 0x2406 }, { 0x09, 0x2407 }, { 0x0C, 0x260A }, { 0x0D, 0x2470 },
			{ 0x0E, 0x240C }, { 0x18, 0x2416 }, { 0x19, 0x2417 }, { 0x1D, 0x261B }, { 0x25, 0x2423 }, { 0x2C, 0x242A }, { 0x32, 0x2430 }, { 0x33, 0x2431 },
			{ 0x35, 0x2433 }, { 0x36, 0x2434 }, { 0x37, 0x2435 }, { 0x38, 0x2436 }, { 0x39, 0x2437 }, { 0x3A, 0x2438 }, { 0x41, 0x0800 }, { 0x42, 0x0801 },
			{ 0x43, 0x0802 }, { 0x47, 0x0806 }, { 0x4B, 0x080A }, { 0x4D, 0x2A0C }, { 0x4E, 0x0858 }, { 0x4F, 0x2859 }, { 0x50, 0x0811 }, { 0x51, 0x0818 },
			{ 0x53, 0x2A33 }, { 0x55, 0x0835 }, { 0x56, 0x0836 }, { 0x57, 0x0837 }, { 0x58, 0x0838 }, { 0x59, 0x0839 }, { 0x5A, 0x083A }, { 0x5B, 0x083B },
			{ 0x5C, 0x083C }, { 0x5E, 0x2A3E }, { 0x62, 0x2A42 }, { 0x68, 0x2A48 }, { 0x73, 0x2A53 }, { 0x74, 0x0854 }, { 0x75, 0x0855 }, { 0x76, 0x0856 },
			{ 0x78, 0x2640 }
		};
		const std::map<int, int>::const_iterator code = codes.find((prm >> 1) & 0x7F);
		if (prm == 0 || code == codes.end()) return result;

		unsigned char data[3] = { (unsigned char)(code->second & 0xFF), (unsigned char)(code->second >> 8), (unsigned char)(prm >> 8) };
		result.push_back(SinglePropertyModifier(data, 3, m_nWordVersion));
		return result;
	}

	void PieceTable::Change(ParagraphPropertyExceptions& papx, const std::vector<SinglePropertyModifier>& changes)
	{
		ChangeParagraph(papx, changes);
	}

	void PieceTable::Change(CharacterPropertyExceptions& chpx, const std::vector<SinglePropertyModifier>& changes)
	{
		ChangeCharacters(chpx, changes);
	}

	ParagraphPropertyExceptions* PieceTable::ApplyModifier(ParagraphPropertyExceptions* papx, unsigned short prm)
	{
		if (!papx || !papx->grpprl || prm == 0) return papx;

		std::unique_ptr<ParagraphPropertyExceptions>& result = m_mapChangedPapx[std::make_pair(papx, prm)];
		if (!result)
		{
			result.reset(new ParagraphPropertyExceptions(*papx->grpprl));
			result->istd = papx->istd;
			ChangeParagraph(*result, GetModifiers(prm));
		}
		return result.get();
	}

	CharacterPropertyExceptions* PieceTable::ApplyModifier(CharacterPropertyExceptions* chpx, unsigned short prm)
	{
		if (!chpx || !chpx->grpprl || prm == 0) return chpx;

		std::unique_ptr<CharacterPropertyExceptions>& result = m_mapChangedChpx[std::make_pair(chpx, prm)];
		if (!result)
		{
			result.reset(new CharacterPropertyExceptions());
			*result->grpprl = *chpx->grpprl;
			ChangeCharacters(*result, GetModifiers(prm));
		}
		return result.get();
	}

	PieceTable::~PieceTable ()
	{
		RELEASEOBJECT(FileCharacterPositions);
		RELEASEOBJECT(CharacterPositions);
	}
}

namespace DocFileFormat
{
	std::vector<wchar_t>* PieceTable::GetAllEncodingText(POLE::Stream* stream)
	{
		std::vector<wchar_t> *piecePairs = new std::vector<wchar_t>();

		for ( std::list<PieceDescriptor>::iterator iter = this->Pieces.begin(); iter != this->Pieces.end(); ++iter)
		{
			//get the FC end of this piece
			PieceDescriptor pcd = *iter;

			int pcdFcEnd = pcd.cpEnd - pcd.cpStart;

			if (pcd.code_page == ENCODING_UTF16)
			{
				pcdFcEnd *= 2;
			}

			pcdFcEnd += (int)pcd.fc;

			int cb = pcdFcEnd - (int)pcd.fc;
			if (cb < 0)
				break;

			unsigned char *bytes = new unsigned char[cb];

			//read all bytes 

			stream->seek(pcd.fc);
			stream->read(bytes, cb);

			GetCharsFromBytes(piecePairs, bytes, cb, pcd.code_page);

			RELEASEARRAYOBJECTS(bytes);
		}

		return piecePairs;
	}

	std::vector<wchar_t>* PieceTable::GetEncodingChars (int fcStart, int fcEnd, POLE::Stream* wordStream)
	{
		std::vector<wchar_t> *encodingChars = new std::vector<wchar_t>();

		for (std::list<PieceDescriptor>::iterator iter = Pieces.begin(); iter != Pieces.end(); ++iter)
		{
			PieceDescriptor pcd = *iter;

			//get the FC end of this piece
			int pcdFcEnd = pcd.cpEnd - pcd.cpStart;

			if ( pcd.code_page == ENCODING_UTF16 )
			{
				pcdFcEnd *= 2;
			}

			pcdFcEnd += (int)pcd.fc;

			if ( pcdFcEnd < fcStart )
			{
				//this piece is before the requested range
				continue;
			}
			else if ( ( fcStart >= (int)pcd.fc ) && ( fcEnd > pcdFcEnd ) )
			{
				//requested char range starts at this piece
				//read from fcStart to pcdFcEnd

				//get count of bytes
				int cb = pcdFcEnd - fcStart;
				unsigned char *bytes = new unsigned char[cb];

				//read all bytes

				wordStream->seek( fcStart);
				wordStream->read( bytes, cb);

				//get the chars
				GetCharsFromBytes(encodingChars, bytes, cb, pcd.code_page);

				RELEASEARRAYOBJECTS( bytes );
			}
			else if ( ( fcStart <= (int)pcd.fc ) && ( fcEnd >= pcdFcEnd ) )
			{
				//the full piece is part of the requested range
				//read from pc.fc to pcdFcEnd
				//get count of bytes

				int cb = pcdFcEnd - (int)pcd.fc;
				unsigned char *bytes = new unsigned char[cb];

				//read all bytes

				wordStream->seek( pcd.fc);
				wordStream->read( bytes, cb);

				//get the chars
				GetCharsFromBytes(encodingChars, bytes, cb, pcd.code_page);

				RELEASEARRAYOBJECTS( bytes );
			}
			else if ( ( fcStart < (int)pcd.fc ) && ( fcEnd >= (int)pcd.fc ) && ( fcEnd <= pcdFcEnd ) )
			{
				//requested char range ends at this piece
				//read from pcd.fc to fcEnd

				//get count of bytes
				int cb = fcEnd - (int)pcd.fc;
				unsigned char *bytes = new unsigned char[cb];

				//read all bytes

				wordStream->seek( pcd.fc);
				wordStream->read( bytes, cb);

				//get the chars
				GetCharsFromBytes(encodingChars, bytes, cb, pcd.code_page);

				RELEASEARRAYOBJECTS(bytes);

				break;
			}
			else if ((fcStart >= (int)pcd.fc) && (fcEnd <= pcdFcEnd))
			{
				//requested chars are completely in this piece
				//read from fcStart to fcEnd

				//get count of bytes
				int cb = fcEnd - fcStart;
				if (cb < 0) break;

				unsigned char *bytes = new unsigned char[cb];

				//read all bytes

				wordStream->seek( fcStart);
				wordStream->read( bytes, cb );

				//get the chars
				GetCharsFromBytes(encodingChars, bytes, cb, pcd.code_page);

				RELEASEARRAYOBJECTS( bytes );

				//set the list
				//chars = new List<char>(plainChars); !!!TODO!!!

				break;
			}
			else if ( fcEnd < (int)pcd.fc )
			{
				if ((int)pcd.fc > fcEnd)
				{
					continue;
				}

				//this piece is beyond the requested range
				break;
			}
		}
		return encodingChars;
	}
	std::vector<wchar_t>* PieceTable::GetChars(int fcStart, int fcEnd, int cp, POLE::Stream* word)
	{
		std::vector<wchar_t>* encodingChars = new std::vector<wchar_t>();

		bool read = true;
		int fcRead = 0;

		for (std::list<PieceDescriptor>::iterator iter = Pieces.begin(); iter != Pieces.end(); ++iter)
		{
			PieceDescriptor pcd = (*iter);

			if (cp >= pcd.cpEnd)
				continue;

			// a later piece only goes on with the range if its text follows, the same text can be in several pieces
			if (!read && (int)pcd.fc != fcRead)
				break;

			int pcdFcEnd = pcd.cpEnd - pcd.cpStart;

			if (pcd.code_page == ENCODING_UTF16)
			{
				pcdFcEnd *= 2;
			}

			pcdFcEnd += (int)pcd.fc;
			fcRead = pcdFcEnd;

			if (pcdFcEnd < fcStart)
			{
				//this piece is before the requested range
				continue;
			}
			else if ((fcStart >= (int)pcd.fc) && (fcEnd > pcdFcEnd))
			{
				//requested char range starts at this piece
				//read from fcStart to pcdFcEnd

				int cb = pcdFcEnd - fcStart;
				if (cb < 0)	
					break;

				if (!ReadSymbolsBuffer(fcStart, cb, pcd.code_page, word, encodingChars))
					break;

				if (read)
				{
					m_carriageIter	=	iter;	
					read			=	false;
				}
			}
			else if ((fcStart <= (int)pcd.fc) && (fcEnd >= pcdFcEnd))
			{
				//the full piece is part of the requested range
				//read from pc.fc to pcdFcEnd

				int cb = pcdFcEnd - (int)pcd.fc;
				if (cb < 0)
					break;

				if (!ReadSymbolsBuffer((int)pcd.fc, cb, pcd.code_page, word, encodingChars))
					break;

				if (read)
				{
					m_carriageIter	=	iter;	
					read			=	false;
				}
			}
			else if ((fcStart < (int)pcd.fc) && (fcEnd >= (int)pcd.fc) && (fcEnd <= pcdFcEnd))
			{
				//requested char range ends at this piece
				//read from pcd.fc to fcEnd

				int cb = fcEnd - (int)pcd.fc;
				if (cb <= 0)
					break;

				if (!ReadSymbolsBuffer((int)pcd.fc, cb, pcd.code_page, word, encodingChars))
					break;

				if (read)
				{
					m_carriageIter	=	iter;	

				}

				break;
			}
			else if ((fcStart >= (int)pcd.fc) && (fcEnd <= pcdFcEnd))
			{
				//requested chars are completely in this piece
				//read from fcStart to fcEnd

				//get count of bytes
				int cb = fcEnd - fcStart;
				if (cb <= 0) 
					break;

				if (!ReadSymbolsBuffer(fcStart, cb, pcd.code_page, word, encodingChars))
					break;

				if (read)
				{
					m_carriageIter	=	iter;	

				}

				break;
			}
			else if (fcEnd < (int)pcd.fc)		//	this piece is beyond the requested range
			{	
				// there may be a jump in the stream, so we adjust the starting position

				//size_t count = encodingChars->size();
				//if (count && fcSize > 0)
				//{
				//	if (1 == count)
				//	{
				//		if (13 == encodingChars->operator[](0))
				//			break;
				//	}

				//	if (read)
				//	{
				//		m_carriageIter	=	iter;	
				//		read			=	false;
				//	}

				//	int length = pcdFcEnd - pcd.fc;
				//	if (length > fcSize)
				//	{
				//		ReadSymbolsBuffer((int)pcd.fc, fcSize, pcd.code_page, word, encodingChars);
				//		break;
				//	}

				//	ReadSymbolsBuffer((int)pcd.fc, length, pcd.code_page, word, encodingChars);
				//	fcSize	-=	length;

				//	continue;
				//}

				break;
			}
		}

		return encodingChars;
	}

	bool PieceTable::ReadSymbolsBuffer(int pos, int size, int coding, POLE::Stream* word, std::vector<wchar_t>* encodingChars)
	{
		unsigned char* bytes = new unsigned char[size];
		if (nullptr == bytes)
			return false;

		word->seek(pos);
		word->read(bytes, size);


		GetCharsFromBytes(encodingChars, bytes, size, coding);

        RELEASEARRAYOBJECTS(bytes);

		return true;
	}
	int PieceTable::GetCharSize(int cp)
	{
		if ((m_iterCharSize != Pieces.end()) && (cp >= m_iterCharSize->cpStart) && (cp < m_iterCharSize->cpEnd))
		{
			return (m_iterCharSize->code_page == ENCODING_UTF16) ? 2 : 1;
		}

		for (std::list<PieceDescriptor>::iterator iter = Pieces.begin(); iter != Pieces.end(); ++iter)
		{
			if ((cp >= iter->cpStart) && (cp < iter->cpEnd))
			{
				m_iterCharSize = iter;
				return (iter->code_page == ENCODING_UTF16) ? 2 : 1;
			}
		}
		return 1;
	}
	void PieceTable::GetCharsFromBytes(std::vector<wchar_t>* encodingChars, unsigned char* bytes, int size, int coding)
	{
		if (!m_bExtCharWord95 || coding != ENCODING_UTF16)
		{
			FormatUtils::GetSTLCollectionFromBytes(encodingChars, bytes, size, coding);
			return;
		}
		//Word 95 symbol = (charset << 8 | code) - not Unicode !!
		for (int i = 0; i < size; i += 2)
		{
			unsigned short symbol = FormatUtils::BytesToUInt16(bytes, i, size);

			if ((symbol & 0xFF00) && (symbol & 0xFF00) < 0x8100)
			{
				encodingChars->push_back(FormatUtils::MapByteToWChar((unsigned char)(symbol & 0x00FF)));
			}
			else
			{
				encodingChars->push_back((wchar_t)symbol);
			}
		}
	}
}
