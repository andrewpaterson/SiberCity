/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/ArrayTemplate.h"
#include "SiberCityLib/AreaEnlarger.h"
#include "SiberCityLib/CityThreads.h"
#include "TestLib/Assert.h"


#define ENLARGED_WIDTH	61		//What it's drawn on.
#define ENLARGED_HEIGHT	83
#define ENLARGED_CLEAR	0x5a5a5a5a


//////////////////////////////////////////////////////////////////////////
//
// Every pixel of the area is another colour, so one from the wrong place shows.
//
//////////////////////////////////////////////////////////////////////////
static uint32 GetAreaColour(int32 x, int32 y) { return 0xff000000 | (uint32)(y * 1000 + x); }


//////////////////////////////////////////////////////////////////////////
//
// How many pixels aren't the area's where it's drawn, or aren't as they were anywhere else.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountEnlargedWrong(CArrayTemplate<uint32>* pauiDest, SInt32Vec2 sArea, SInt32Vec2 sCorner, int32 iTimes, CInt32Rect* pcClip)
{
	uint32	uiExpected;
	int32	iWrong;
	int32	x;
	int32	y;

	iWrong = 0;
	for (y = 0; y < ENLARGED_HEIGHT; y++)
	{
		for (x = 0; x < ENLARGED_WIDTH; x++)
		{
			uiExpected = ENLARGED_CLEAR;
			if (pcClip->ContainsPoint(x, y) && (x >= sCorner.x) && (y >= sCorner.y) && (x < sCorner.x + sArea.x * iTimes) && (y < sCorner.y + sArea.y * iTimes))
			{
				uiExpected = GetAreaColour((x - sCorner.x) / iTimes, (y - sCorner.y) / iTimes);
			}
			iWrong += (*pauiDest->Get((size)(y * ENLARGED_WIDTH + x)) == uiExpected) ? 0 : 1;
		}
	}
	return iWrong;
}


//////////////////////////////////////////////////////////////////////////
//
// An area drawn sCorner from the top left, cut to a clip.
//
//////////////////////////////////////////////////////////////////////////
static void AssertEnlarged(SInt32Vec2 sArea, SInt32Vec2 sCorner, int32 iTimes, int32 iLeft, int32 iTop, int32 iRight, int32 iBottom, CCityThreads* pcThreads)
{
	CArrayTemplate<uint32>	auiArea;
	CArrayTemplate<uint32>	auiDest;
	CAreaEnlarger			cEnlarger;
	CInt32Rect				cClip;
	size					ui;

	auiArea.Init();
	auiArea.Resize((size)(sArea.x * sArea.y));
	for (ui = 0; ui < auiArea.NumElements(); ui++)
	{
		*auiArea.Get(ui) = GetAreaColour((int32)ui % sArea.x, (int32)ui / sArea.x);
	}
	auiDest.Init();
	auiDest.Resize(ENLARGED_WIDTH * ENLARGED_HEIGHT);
	for (ui = 0; ui < auiDest.NumElements(); ui++)
	{
		*auiDest.Get(ui) = ENLARGED_CLEAR;
	}

	cClip.Init(iLeft, iTop, iRight, iBottom);
	cEnlarger.Init(auiArea.GetData(), sArea, auiDest.GetData(), SInt32Vec2(ENLARGED_WIDTH, ENLARGED_HEIGHT));
	cEnlarger.Draw(sCorner, iTimes, &cClip, pcThreads);
	AssertInt(0, CountEnlargedWrong(&auiDest, sArea, sCorner, iTimes, &cClip));

	auiDest.Kill();
	auiArea.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Exactly over what it's drawn on, past its edges, smaller than it, and cut to clips that begin and end inside a pixel of
// the area's.
//
//////////////////////////////////////////////////////////////////////////
static void TestEnlarged(CCityThreads* pcThreads)
{
	int32	iTimes;
	int32	i;

	for (iTimes = 1; iTimes <= 5; iTimes++)
	{
		AssertEnlarged(SInt32Vec2(20, 30), SInt32Vec2(0, 0), iTimes, 0, 0, ENLARGED_WIDTH, ENLARGED_HEIGHT, pcThreads);
		AssertEnlarged(SInt32Vec2(70, 90), SInt32Vec2(-4, -7), iTimes, 0, 0, ENLARGED_WIDTH, ENLARGED_HEIGHT, pcThreads);
		AssertEnlarged(SInt32Vec2(5, 3), SInt32Vec2(9, 11), iTimes, 0, 0, ENLARGED_WIDTH, ENLARGED_HEIGHT, pcThreads);
		for (i = 0; i < iTimes; i++)
		{
			AssertEnlarged(SInt32Vec2(70, 90), SInt32Vec2(-1, -2), iTimes, 10 + i, 20 + i, 31, 47, pcThreads);
			AssertEnlarged(SInt32Vec2(70, 90), SInt32Vec2(-1, -2), iTimes, 10, 20, 11 + i, 21 + i, pcThreads);
		}
	}

	//Clips past what it's drawn on, and that have none of it.
	AssertEnlarged(SInt32Vec2(20, 30), SInt32Vec2(0, 0), 3, -10, -10, ENLARGED_WIDTH + 10, ENLARGED_HEIGHT + 10, pcThreads);
	AssertEnlarged(SInt32Vec2(5, 3), SInt32Vec2(0, 0), 3, 40, 40, 50, 50, pcThreads);
	AssertEnlarged(SInt32Vec2(5, 3), SInt32Vec2(200, 200), 3, 0, 0, ENLARGED_WIDTH, ENLARGED_HEIGHT, pcThreads);
}


//////////////////////////////////////////////////////////////////////////
//
// The same however many threads there are to share it out among.
//
//////////////////////////////////////////////////////////////////////////
void TestAreaEnlarger(void)
{
	CCityThreads	cThreads;

	BeginTests();

	TestEnlarged(NULL);
	cThreads.Init(6);
	TestEnlarged(&cThreads);
	cThreads.Kill();

	TestStatistics();
}

