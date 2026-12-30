/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */

#include <gtest/gtest.h>

#include "../Common/SimpleTypes_Base.h"
#include "../Common/SimpleTypes_Drawing.h"

// The editor gets positions and sizes in millimeters. Without rounding, an object moves a little with every save.
TEST(CMeasuresTest, positions_stay_the_same_in_millimeters)
{
	for (long long emu : {1LL, 38101LL, 495300LL, 504826LL, 545606LL, 638176LL, 9303058LL, -38101LL, -495300LL})
	{
		SimpleTypes::CEmu source;
		source.FromEmu((double)emu);
		SimpleTypes::CEmu saved;
		saved.FromMm(source.ToMm());
		EXPECT_EQ(saved.ToEmu(), emu);

		SimpleTypes::CCoordinate coordinate;
		coordinate.SetValue(source.GetValue());
		EXPECT_EQ(coordinate.ToEmu(), emu);
	}
	for (long px = -200; px <= 200; ++px)
	{
		SimpleTypes::CEmu source;
		source.FromPx(px);
		SimpleTypes::CEmu saved;
		saved.FromMm(source.ToMm());
		EXPECT_EQ(saved.ToPx(), px);
	}
}
