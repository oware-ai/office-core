/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#ifndef _METAFILE_COMMON_SYMBOLFONTS_H
#define _METAFILE_COMMON_SYMBOLFONTS_H

#include <cmath>
#include <string>
#include <vector>

// Equations of older programs are pictures with text in the fonts Symbol and MT Extra. These have codes of their own: 0xF2 in
// Symbol is an integral. Without the font, another one shows the wrong characters, unless the codes are changed to Unicode.
// Equations are also built of characters that have to meet, such as the pieces of a bracket or an arrow above a letter. So
// each character of the other font gets the size and the place of the original.
namespace MetaFile
{
	// The font with the most of these characters
	static const wchar_t* const c_wsSymbolReplacement = L"FreeSerif";

	// A character of the font: its Unicode character, how far the next one is, and the box around it, in 1/1000 of the font size
	struct TSymbolFontChar
	{
		unsigned char uchCode;
		unsigned short ushUnicode;
		short shAdvance;
		short shLeft;
		short shBottom;
		short shRight;
		short shTop;
	};

	inline std::wstring LowerFontName(const std::wstring& wsName)
	{
		std::wstring wsRes = wsName;
		for (wchar_t& wChar : wsRes)
		{
			if (wChar >= L'A' && wChar <= L'Z')
				wChar += L'a' - L'A';
		}
		return wsRes;
	}

	// The character for a code of the font, NULL if the font has none or is not one of the two
	inline const TSymbolFontChar* FindSymbolFontChar(const std::wstring& wsFont, wchar_t wChar)
	{
		// https://www.unicode.org/Public/MAPPINGS/VENDORS/ADOBE/symbol.txt, with the characters that Unicode got later for the
		// pieces of brackets. 0xBE is a piece of an arrow: a dash as wide as its place. The sizes are from Adobe's Symbol.afm.
		static const TSymbolFontChar c_arSymbol[] = {
			{ 0x20, 0x0020, 250, 0, 0, 0, 0 }, { 0x21, 0x0021, 333, 128, -17, 240, 672 }, { 0x22, 0x2200, 713, 31, 0, 681, 705 },
			{ 0x23, 0x0023, 500, 20, -16, 481, 673 }, { 0x24, 0x2203, 549, 25, 0, 478, 707 }, { 0x25, 0x0025, 833, 63, -36, 771, 655 },
			{ 0x26, 0x0026, 778, 41, -18, 750, 661 }, { 0x27, 0x220B, 439, 48, -17, 414, 500 }, { 0x28, 0x0028, 333, 53, -191, 300, 673 },
			{ 0x29, 0x0029, 333, 30, -191, 277, 673 }, { 0x2A, 0x2217, 500, 65, 134, 427, 551 }, { 0x2B, 0x002B, 549, 10, 0, 539, 533 },
			{ 0x2C, 0x002C, 250, 56, -152, 194, 104 }, { 0x2D, 0x2212, 549, 11, 233, 535, 288 }, { 0x2E, 0x002E, 250, 69, -17, 181, 95 },
			{ 0x2F, 0x002F, 278, 0, -18, 254, 646 }, { 0x30, 0x0030, 500, 24, -14, 476, 685 }, { 0x31, 0x0031, 500, 117, 0, 390, 673 },
			{ 0x32, 0x0032, 500, 25, 0, 475, 685 }, { 0x33, 0x0033, 500, 43, -14, 435, 685 }, { 0x34, 0x0034, 500, 15, 0, 469, 685 },
			{ 0x35, 0x0035, 500, 32, -14, 445, 690 }, { 0x36, 0x0036, 500, 34, -14, 468, 685 }, { 0x37, 0x0037, 500, 24, -16, 448, 673 },
			{ 0x38, 0x0038, 500, 56, -14, 445, 685 }, { 0x39, 0x0039, 500, 30, -18, 459, 685 }, { 0x3A, 0x003A, 278, 81, -17, 193, 460 },
			{ 0x3B, 0x003B, 278, 83, -152, 221, 460 }, { 0x3C, 0x003C, 549, 26, 0, 523, 522 }, { 0x3D, 0x003D, 549, 11, 141, 537, 390 },
			{ 0x3E, 0x003E, 549, 26, 0, 523, 522 }, { 0x3F, 0x003F, 444, 70, -17, 412, 686 }, { 0x40, 0x2245, 549, 11, 0, 537, 475 },
			{ 0x41, 0x0391, 722, 4, 0, 684, 673 }, { 0x42, 0x0392, 667, 29, 0, 592, 673 }, { 0x43, 0x03A7, 722, -9, 0, 704, 673 },
			{ 0x44, 0x0394, 612, 6, 0, 608, 688 }, { 0x45, 0x0395, 611, 32, 0, 617, 673 }, { 0x46, 0x03A6, 763, 26, 0, 741, 673 },
			{ 0x47, 0x0393, 603, 24, 0, 609, 673 }, { 0x48, 0x0397, 722, 39, 0, 729, 673 }, { 0x49, 0x0399, 333, 32, 0, 316, 673 },
			{ 0x4A, 0x03D1, 631, 18, -18, 623, 689 }, { 0x4B, 0x039A, 722, 35, 0, 722, 673 }, { 0x4C, 0x039B, 686, 6, 0, 680, 688 },
			{ 0x4D, 0x039C, 889, 28, 0, 887, 673 }, { 0x4E, 0x039D, 722, 29, -8, 720, 673 }, { 0x4F, 0x039F, 722, 41, -17, 715, 685 },
			{ 0x50, 0x03A0, 768, 25, 0, 745, 673 }, { 0x51, 0x0398, 741, 41, -17, 715, 685 }, { 0x52, 0x03A1, 556, 28, 0, 563, 673 },
			{ 0x53, 0x03A3, 592, 5, 0, 589, 673 }, { 0x54, 0x03A4, 611, 33, 0, 607, 673 }, { 0x55, 0x03A5, 690, -8, 0, 694, 673 },
			{ 0x56, 0x03C2, 439, 40, -233, 436, 500 }, { 0x57, 0x03A9, 768, 34, 0, 736, 688 }, { 0x58, 0x039E, 645, 40, 0, 599, 673 },
			{ 0x59, 0x03A8, 795, 15, 0, 781, 684 }, { 0x5A, 0x0396, 611, 44, 0, 636, 673 }, { 0x5B, 0x005B, 333, 86, -155, 299, 674 },
			{ 0x5C, 0x2234, 863, 163, 0, 701, 487 }, { 0x5D, 0x005D, 333, 33, -155, 246, 674 }, { 0x5E, 0x22A5, 658, 15, 0, 652, 674 },
			{ 0x5F, 0x005F, 500, -2, -125, 502, -75 }, { 0x60, 0x203E, 500, 480, 881, 1090, 917 }, { 0x61, 0x03B1, 631, 41, -18, 622, 500 },
			{ 0x62, 0x03B2, 549, 61, -223, 515, 741 }, { 0x63, 0x03C7, 549, 12, -231, 522, 499 }, { 0x64, 0x03B4, 494, 40, -19, 481, 740 },
			{ 0x65, 0x03B5, 439, 22, -19, 427, 502 }, { 0x66, 0x03C6, 521, 28, -224, 492, 673 }, { 0x67, 0x03B3, 411, 5, -225, 484, 499 },
			{ 0x68, 0x03B7, 603, 0, -202, 527, 514 }, { 0x69, 0x03B9, 329, 0, -17, 301, 503 }, { 0x6A, 0x03D5, 603, 36, -224, 587, 499 },
			{ 0x6B, 0x03BA, 549, 33, 0, 558, 501 }, { 0x6C, 0x03BB, 549, 24, -17, 548, 739 }, { 0x6D, 0x03BC, 576, 33, -223, 567, 500 },
			{ 0x6E, 0x03BD, 521, -9, -16, 475, 507 }, { 0x6F, 0x03BF, 549, 35, -19, 501, 499 }, { 0x70, 0x03C0, 549, 10, -19, 530, 487 },
			{ 0x71, 0x03B8, 521, 43, -17, 485, 690 }, { 0x72, 0x03C1, 549, 50, -230, 490, 499 }, { 0x73, 0x03C3, 603, 30, -21, 588, 500 },
			{ 0x74, 0x03C4, 439, 10, -19, 418, 500 }, { 0x75, 0x03C5, 576, 7, -18, 535, 507 }, { 0x76, 0x03D6, 713, 12, -18, 671, 583 },
			{ 0x77, 0x03C9, 686, 42, -17, 684, 500 }, { 0x78, 0x03BE, 493, 27, -224, 469, 766 }, { 0x79, 0x03C8, 686, 12, -228, 701, 500 },
			{ 0x7A, 0x03B6, 494, 60, -225, 467, 756 }, { 0x7B, 0x007B, 480, 58, -183, 397, 673 }, { 0x7C, 0x007C, 200, 65, -293, 135, 707 },
			{ 0x7D, 0x007D, 480, 79, -183, 418, 673 }, { 0x7E, 0x223C, 549, 17, 203, 529, 307 }, { 0xA0, 0x20AC, 750, 20, -12, 714, 685 },
			{ 0xA1, 0x03D2, 620, -2, 0, 610, 685 }, { 0xA2, 0x2032, 247, 27, 459, 228, 735 }, { 0xA3, 0x2264, 549, 29, 0, 526, 639 },
			{ 0xA4, 0x2044, 167, -180, -12, 340, 677 }, { 0xA5, 0x221E, 713, 26, 124, 688, 404 }, { 0xA6, 0x0192, 500, 2, -193, 494, 686 },
			{ 0xA7, 0x2663, 753, 86, -26, 660, 533 }, { 0xA8, 0x2666, 753, 142, -36, 600, 550 }, { 0xA9, 0x2665, 753, 117, -33, 631, 532 },
			{ 0xAA, 0x2660, 753, 113, -36, 629, 548 }, { 0xAB, 0x2194, 1042, 24, -15, 1024, 511 }, { 0xAC, 0x2190, 987, 32, -15, 942, 511 },
			{ 0xAD, 0x2191, 603, 45, 0, 571, 910 }, { 0xAE, 0x2192, 987, 49, -15, 959, 511 }, { 0xAF, 0x2193, 603, 45, -22, 571, 888 },
			{ 0xB0, 0x00B0, 400, 50, 385, 350, 685 }, { 0xB1, 0x00B1, 549, 10, 0, 539, 645 }, { 0xB2, 0x2033, 411, 20, 459, 413, 737 },
			{ 0xB3, 0x2265, 549, 29, 0, 526, 639 }, { 0xB4, 0x00D7, 549, 17, 8, 533, 524 }, { 0xB5, 0x221D, 713, 27, 123, 639, 404 },
			{ 0xB6, 0x2202, 494, 26, -20, 462, 746 }, { 0xB7, 0x2022, 460, 50, 113, 410, 473 }, { 0xB8, 0x00F7, 549, 10, 71, 536, 456 },
			{ 0xB9, 0x2260, 549, 15, -25, 540, 549 }, { 0xBA, 0x2261, 549, 14, 82, 538, 443 }, { 0xBB, 0x2248, 549, 14, 135, 527, 394 },
			{ 0xBC, 0x2026, 1000, 111, -17, 889, 95 }, { 0xBD, 0x23D0, 603, 280, -120, 336, 1010 }, { 0xBE, 0x2014, 1000, -60, 220, 1050, 276 },
			{ 0xBF, 0x21B5, 658, 15, -16, 602, 629 }, { 0xC0, 0x2135, 823, 175, -18, 661, 658 }, { 0xC1, 0x2111, 686, 10, -53, 578, 740 },
			{ 0xC2, 0x211C, 795, 26, -15, 759, 734 }, { 0xC3, 0x2118, 987, 159, -211, 870, 573 }, { 0xC4, 0x2297, 768, 43, -17, 733, 673 },
			{ 0xC5, 0x2295, 768, 43, -15, 733, 675 }, { 0xC6, 0x2205, 823, 39, -24, 781, 719 }, { 0xC7, 0x2229, 768, 40, 0, 732, 509 },
			{ 0xC8, 0x222A, 768, 40, -17, 732, 492 }, { 0xC9, 0x2283, 713, 20, 0, 673, 470 }, { 0xCA, 0x2287, 713, 20, -125, 673, 470 },
			{ 0xCB, 0x2284, 713, 36, -70, 690, 540 }, { 0xCC, 0x2282, 713, 37, 0, 690, 470 }, { 0xCD, 0x2286, 713, 37, -125, 690, 470 },
			{ 0xCE, 0x2208, 713, 45, 0, 505, 468 }, { 0xCF, 0x2209, 713, 45, -58, 505, 555 }, { 0xD0, 0x2220, 768, 26, 0, 738, 673 },
			{ 0xD1, 0x2207, 713, 36, -19, 681, 718 }, { 0xD2, 0x00AE, 790, 50, -17, 740, 673 }, { 0xD3, 0x00A9, 790, 51, -15, 741, 675 },
			{ 0xD4, 0x2122, 890, 18, 293, 855, 673 }, { 0xD5, 0x220F, 823, 25, -101, 803, 751 }, { 0xD6, 0x221A, 549, 10, -38, 515, 917 },
			{ 0xD7, 0x22C5, 250, 69, 210, 169, 310 }, { 0xD8, 0x00AC, 713, 15, 0, 680, 288 }, { 0xD9, 0x2227, 603, 23, 0, 583, 454 },
			{ 0xDA, 0x2228, 603, 30, 0, 578, 477 }, { 0xDB, 0x21D4, 1042, 27, -20, 1023, 510 }, { 0xDC, 0x21D0, 987, 30, -15, 939, 513 },
			{ 0xDD, 0x21D1, 603, 39, 2, 567, 911 }, { 0xDE, 0x21D2, 987, 45, -20, 954, 508 }, { 0xDF, 0x21D3, 603, 44, -19, 572, 890 },
			{ 0xE0, 0x25CA, 494, 18, 0, 466, 745 }, { 0xE1, 0x27E8, 329, 25, -198, 306, 746 }, { 0xE2, 0x00AE, 790, 50, -20, 740, 670 },
			{ 0xE3, 0x00A9, 790, 49, -15, 739, 675 }, { 0xE4, 0x2122, 786, 5, 293, 725, 673 }, { 0xE5, 0x2211, 713, 14, -108, 695, 752 },
			{ 0xE6, 0x239B, 384, 24, -293, 436, 926 }, { 0xE7, 0x239C, 384, 24, -85, 108, 925 }, { 0xE8, 0x239D, 384, 24, -293, 436, 926 },
			{ 0xE9, 0x23A1, 384, 0, -80, 349, 926 }, { 0xEA, 0x23A2, 384, 0, -79, 77, 925 }, { 0xEB, 0x23A3, 384, 0, -80, 349, 926 },
			{ 0xEC, 0x23A7, 494, 209, -85, 445, 925 }, { 0xED, 0x23A8, 494, 20, -85, 284, 935 }, { 0xEE, 0x23A9, 494, 209, -75, 445, 935 },
			{ 0xEF, 0x23AA, 494, 209, -85, 284, 935 }, { 0xF1, 0x27E9, 329, 21, -198, 302, 746 }, { 0xF2, 0x222B, 274, 2, -107, 291, 916 },
			{ 0xF3, 0x2320, 686, 308, -88, 675, 920 }, { 0xF4, 0x23AE, 686, 308, -88, 378, 975 }, { 0xF5, 0x2321, 686, 11, -87, 378, 921 },
			{ 0xF6, 0x239E, 384, 54, -293, 466, 926 }, { 0xF7, 0x239F, 384, 382, -85, 466, 925 }, { 0xF8, 0x23A0, 384, 54, -293, 466, 926 },
			{ 0xF9, 0x23A4, 384, 22, -80, 371, 926 }, { 0xFA, 0x23A5, 384, 294, -79, 371, 925 }, { 0xFB, 0x23A6, 384, 22, -80, 371, 926 },
			{ 0xFC, 0x23AB, 494, 48, -85, 284, 925 }, { 0xFD, 0x23AC, 494, 209, -85, 473, 935 }, { 0xFE, 0x23AD, 494, 48, -75, 284, 935 },
		};
		static const TSymbolFontChar c_arMTExtra[] = {
			{ 0x20, 0x0020, 310, 0, 0, 0, 0 }, { 0x23, 0x02CB, 333, 16, 507, 243, 678 }, { 0x24, 0x02C6, 333, 11, 507, 323, 674 },
			{ 0x25, 0x02DC, 333, 1, 532, 332, 638 }, { 0x26, 0x02D9, 333, 116, 523, 216, 623 }, { 0x28, 0x2323, 410, 1, 0, 411, 117 },
			{ 0x29, 0x2322, 410, -1, 0, 410, 117 }, { 0x31, 0x2570, 1001, 0, -27, 1001, 211 }, { 0x32, 0x23DF, 1020, 0, -214, 1020, 27 },
			{ 0x33, 0x256F, 996, 0, -27, 996, 211 }, { 0x34, 0x2500, 1001, 0, -27, 1015, 27 }, { 0x35, 0x2500, 596, 0, -27, 596, 27 },
			{ 0x36, 0x256D, 1001, 0, -211, 1001, 27 }, { 0x37, 0x23DE, 1020, 0, -27, 1020, 214 }, { 0x38, 0x256E, 996, 0, -211, 996, 27 },
			{ 0x3A, 0x223C, 549, 17, 207, 529, 313 }, { 0x3B, 0x2243, 549, 11, 126, 537, 398 }, { 0x3C, 0x22B2, 640, 60, 1, 579, 521 },
			{ 0x3D, 0x226A, 860, 26, 0, 823, 522 }, { 0x3E, 0x22B3, 640, 61, 1, 580, 521 }, { 0x3F, 0x226B, 862, 26, 0, 826, 522 },
			{ 0x40, 0x225C, 549, 11, 136, 537, 862 }, { 0x41, 0x2259, 549, 11, 136, 537, 862 }, { 0x42, 0x2250, 549, 11, 136, 537, 637 },
			{ 0x43, 0x2210, 823, 25, -101, 803, 751 }, { 0x44, 0x019B, 549, 24, -18, 548, 740 }, { 0x45, 0x231E, 650, 0, -27, 650, 313 },
			{ 0x46, 0x231F, 650, 0, -27, 650, 313 }, { 0x47, 0x231C, 650, 1, -313, 651, 27 }, { 0x48, 0x231D, 650, 1, -313, 651, 27 },
			{ 0x49, 0x22C2, 660, 30, -107, 628, 752 }, { 0x4A, 0x2127, 768, 34, 0, 736, 688 }, { 0x4B, 0x2026, 1000, 129, -17, 906, 95 },
			{ 0x4C, 0x22EF, 1000, 129, 204, 906, 316 }, { 0x4D, 0x22EE, 333, 129, -17, 240, 761 }, { 0x4E, 0x22F0, 1000, 129, -17, 906, 761 },
			{ 0x4F, 0x22F1, 1000, 129, -17, 906, 761 }, { 0x50, 0x2225, 400, 65, -177, 335, 673 }, { 0x51, 0x2235, 863, 163, 0, 701, 478 },
			{ 0x52, 0x2221, 768, 26, -64, 738, 673 }, { 0x53, 0x2222, 768, 24, -16, 714, 540 }, { 0x55, 0x22C3, 660, 30, -107, 628, 752 },
			{ 0x56, 0x25B5, 570, 57, 0, 513, 395 }, { 0x57, 0x25A1, 569, 57, 0, 513, 456 }, { 0x58, 0x25AD, 660, 57, 0, 603, 326 },
			{ 0x59, 0x25B1, 660, 57, 0, 603, 356 }, { 0x5A, 0x2197, 1019, 56, -53, 961, 852 }, { 0x5B, 0x2199, 1019, 56, -53, 961, 852 },
			{ 0x5C, 0x2922, 1032, 57, -65, 974, 854 }, { 0x5D, 0x2198, 1019, 56, -53, 961, 852 }, { 0x5E, 0x2196, 1019, 56, -53, 961, 852 },
			{ 0x5F, 0x2921, 1032, 57, -65, 974, 854 }, { 0x60, 0x2035, 247, 33, 458, 238, 735 }, { 0x61, 0x21A6, 987, 25, -15, 959, 511 },
			{ 0x62, 0x2195, 685, 81, -202, 607, 798 }, { 0x63, 0x21D5, 675, 75, -198, 605, 798 }, { 0x64, 0x25CB, 768, 43, -84, 733, 606 },
			{ 0x65, 0x2299, 768, 43, -84, 733, 606 }, { 0x66, 0x227B, 600, 34, 2, 575, 521 }, { 0x67, 0x2022, 304, 34, 143, 270, 379 },
			{ 0x68, 0x210F, 500, 23, -12, 473, 684 }, { 0x69, 0x21BB, 400, 19, 209, 485, 620 }, { 0x6A, 0x21BA, 400, -61, 209, 404, 620 },
			{ 0x6C, 0x2113, 434, 26, -13, 404, 676 }, { 0x6D, 0x2213, 549, 10, -127, 539, 518 }, { 0x6F, 0x2218, 400, 50, 112, 350, 411 },
			{ 0x70, 0x227A, 600, 34, 2, 575, 521 }, { 0x71, 0x21BD, 410, 0, -70, 410, 18 }, { 0x72, 0x2192, 410, 0, -70, 410, 70 },
			{ 0x73, 0x2190, 410, 0, -70, 410, 70 }, { 0x74, 0x2194, 410, 0, -70, 410, 70 }, { 0x75, 0x2500, 410, 0, -18, 410, 18 },
			{ 0x76, 0x21C0, 410, 0, -18, 410, 70 }, { 0x77, 0x21BC, 410, 0, -18, 410, 70 }, { 0x78, 0x21C1, 410, 0, -70, 410, 18 },
			{ 0x7B, 0x23DF, 856, 0, -170, 856, 169 }, { 0x7C, 0x23B5, 830, 0, -27, 830, 313 }, { 0x7D, 0x23DE, 856, 0, -169, 856, 170 },
			{ 0x7E, 0x23B4, 830, 0, -313, 830, 27 }, { 0x80, 0x21C4, 1181, 32, -181, 1159, 678 }, { 0x81, 0x21C4, 1181, 49, -181, 1159, 678 },
			{ 0x82, 0x21C4, 1181, 22, -181, 1132, 678 }, { 0x83, 0x21CC, 1181, 22, -123, 1161, 619 }, { 0x84, 0x21CC, 1181, 22, -123, 1160, 619 },
			{ 0x85, 0x21CC, 1181, 22, -123, 1160, 619 }, { 0x86, 0x21C0, 987, 49, 220, 959, 511 }, { 0x87, 0x21BC, 987, 32, -15, 942, 276 },
			{ 0x88, 0x2500, 766, 0, 220, 766, 276 },
		};

		unsigned int unCode = (unsigned int)wChar;
		if (unCode >= 0xF000 && unCode <= 0xF0FF)
			unCode -= 0xF000;

		const std::wstring wsName = LowerFontName(wsFont);
		if (L"symbol" == wsName)
		{
			for (const TSymbolFontChar& oChar : c_arSymbol)
			{
				if (oChar.uchCode == unCode)
					return &oChar;
			}
		}
		else if (L"mt extra" == wsName)
		{
			for (const TSymbolFontChar& oChar : c_arMTExtra)
			{
				if (oChar.uchCode == unCode)
					return &oChar;
			}
		}
		return NULL;
	}

	// Is wsFont one of the two, and wsLoadedFont, the font that is used, another one?
	inline bool IsReplacedSymbolFont(const std::wstring& wsFont, const std::wstring& wsLoadedFont)
	{
		const std::wstring wsName = LowerFontName(wsFont);
		return (L"symbol" == wsName || L"mt extra" == wsName) && wsName != LowerFontName(wsLoadedFont);
	}

	// The average width of a character of the two fonts, for a font size of 1: a width in the picture counts from there
	inline double SymbolFontAverageWidth(const std::wstring& wsFont)
	{
		return L"symbol" == LowerFontName(wsFont) ? 0.6 : 0.675;
	}

	// How much wider than usual a text is. dWidth is the average width of its characters (0: the usual one), dUsualWidth the
	// one that belongs to a font size of 1, dPictureStretch how much wider the picture is made than its height asks for.
	inline double TextStretch(double dHeight, double dWidth, double dUsualWidth, double dPictureStretch)
	{
		double dStretch = dPictureStretch;
		// A positive height is one with the space above the letters, which has another size
		if (dHeight < 0 && 0 != dWidth && dUsualWidth > 0)
			dStretch *= std::fabs(dWidth) / (-dHeight * dUsualWidth);
		// Rounded sizes, and nothing that cannot be meant
		return std::fabs(dStretch - 1) < 0.02 || !(dStretch > 0.1 && dStretch < 10) ? 1 : dStretch;
	}

	// The Unicode characters for the codes of the font. The text itself, if the font has no codes of its own or is wsLoadedFont,
	// the font that is used. The length never changes: positions belong to the characters.
	inline std::wstring SymbolFontToUnicode(const std::wstring& wsText, const std::wstring& wsFont, const std::wstring& wsLoadedFont)
	{
		if (!IsReplacedSymbolFont(wsFont, wsLoadedFont))
			return wsText;

		std::wstring wsRes = wsText;
		for (wchar_t& wChar : wsRes)
		{
			if (const TSymbolFontChar* pChar = FindSymbolFontChar(wsFont, wChar))
				wChar = (wchar_t)pChar->ushUnicode;
		}
		return wsRes;
	}

	// How to draw a character of another font at the place of the original: scale it, then move it, both for a font size of 1.
	// The vertical axis goes down, as on a page.
	struct TSymbolFit
	{
		double dScaleX = 1;
		double dScaleY = 1;
		double dShiftX = 0;
		double dShiftY = 0;
	};

	// The box of the other font's character is in 1/1000 of the font size, dTop above the line is positive
	inline TSymbolFit FitSymbol(const TSymbolFontChar& oChar, double dLeft, double dBottom, double dRight, double dTop)
	{
		TSymbolFit oFit;
		if (dRight - dLeft < 1 || dTop - dBottom < 1 || oChar.shRight <= oChar.shLeft || oChar.shTop <= oChar.shBottom)
			return oFit;
		oFit.dScaleX = (oChar.shRight - oChar.shLeft) / (dRight - dLeft);
		oFit.dScaleY = (oChar.shTop - oChar.shBottom) / (dTop - dBottom);
		// The lines of small marks, such as an arrow above a letter, get too thin otherwise
		if (oFit.dScaleX < 1 && oFit.dScaleY < oFit.dScaleX)
			oFit.dScaleY = oFit.dScaleX;
		// The middle of the character goes to the middle of the original
		oFit.dShiftX = (oChar.shLeft + oChar.shRight - (dLeft + dRight) * oFit.dScaleX) / 2000;
		oFit.dShiftY = -(oChar.shTop + oChar.shBottom - (dTop + dBottom) * oFit.dScaleY) / 2000;

		// The corners of square brackets: a wider corner would have a thicker line than the rest of the bracket
		const bool bLeftCorner = 0x23A1 == oChar.ushUnicode || 0x23A3 == oChar.ushUnicode;
		const bool bRightCorner = 0x23A4 == oChar.ushUnicode || 0x23A6 == oChar.ushUnicode;
		if (bLeftCorner || bRightCorner)
		{
			oFit.dScaleX = 1;
			oFit.dShiftX = (bLeftCorner ? oChar.shLeft - dLeft : oChar.shRight - dRight) / 1000;
		}
		return oFit;
	}
}

#endif // _METAFILE_COMMON_SYMBOLFONTS_H
