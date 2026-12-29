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
#include <math.h>
#include "SiberCityLib/AirSheet.h"
#include "TestLib/Assert.h"


#define TEST_AIR_WIDTH	40
#define TEST_AIR_DEPTH	24
#define TEST_AIR_WALL	16		//The west side of what's in the way.


static const SAirKind	gsTestAir = {1.0f, 1000.0f, 1000.0f, 100, false};		//Hardly any gets away upwards, or goes back.


//////////////////////////////////////////////////////////////////////////
//
// With the same wind all round it.
//
//////////////////////////////////////////////////////////////////////////
static void InitTestAir(CAirSheet* pcAir, const SAirKind* psKind, SFloat32Vec2 sAround)
{
	int32	x;
	int32	y;

	pcAir->Init(TEST_AIR_WIDTH, TEST_AIR_DEPTH, psKind);
	for (y = 0; y <= TEST_AIR_DEPTH; y++)
	{
		for (x = 0; x <= TEST_AIR_WIDTH; x++)
		{
			pcAir->SetAroundX(x, y, sAround.x);
			pcAir->SetAroundY(x, y, sAround.y);
		}
	}
	pcAir->Begin();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void StepTestAir(CAirSheet* pcAir, int32 iSteps)
{
	int32	i;

	for (i = 0; i < iSteps; i++)
	{
		pcAir->Carry(0.1f);
		pcAir->Balance();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How much more goes out of a square than comes into it, through its sides.
//
//////////////////////////////////////////////////////////////////////////
static float32 GetOut(CAirSheet* pcAir, int32 x, int32 y)
{
	size	uiSide;
	size	uiRow;

	uiRow = (size)TEST_AIR_WIDTH + 1;
	uiSide = y * uiRow + x;
	return pcAir->GetSidesX()[uiSide + 1] * pcAir->GetOpenX(x + 1, y) - pcAir->GetSidesX()[uiSide] * pcAir->GetOpenX(x, y) +
		pcAir->GetSidesY()[uiSide + uiRow] * pcAir->GetOpenY(x, y + 1) - pcAir->GetSidesY()[uiSide] * pcAir->GetOpenY(x, y);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static float32 GetSpeed(CAirSheet* pcAir, float32 x, float32 y)
{
	SFloat32Vec2	sAir;

	sAir = pcAir->GetAir(x, y);
	return sqrtf(sAir.x * sAir.x + sAir.y * sAir.y);
}


//////////////////////////////////////////////////////////////////////////
//
// With nothing in its way it goes on as it does.
//
//////////////////////////////////////////////////////////////////////////
void TestAirSheetOpen(void)
{
	CAirSheet		cAir;
	SFloat32Vec2	sAir;
	int32			x;

	InitTestAir(&cAir, &gsTestAir, SFloat32Vec2(3.0f, -1.0f));
	StepTestAir(&cAir, 20);
	for (x = 0; x <= TEST_AIR_WIDTH; x += 5)
	{
		sAir = cAir.GetAir((float32)x, 7.25f);
		AssertFloat(3.0f, sAir.x, 3);
		AssertFloat(-1.0f, sAir.y, 3);
	}
	cAir.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Round a block of 4 by 8 squares: none goes through it, it's faster beside it and slower behind it, and as much comes out of
// each square as goes in.
//
//////////////////////////////////////////////////////////////////////////
void TestAirSheetBlock(void)
{
	CAirSheet	cAir;
	float32		fMost;
	int32		x;
	int32		y;

	InitTestAir(&cAir, &gsTestAir, SFloat32Vec2(3.0f, 0.0f));
	for (y = 8; y < 16; y++)
	{
		for (x = TEST_AIR_WALL; x <= TEST_AIR_WALL + 4; x++)
		{
			cAir.SetOpenX(x, y, 0.0f);
		}
	}
	for (y = 8; y <= 16; y++)
	{
		for (x = TEST_AIR_WALL; x < TEST_AIR_WALL + 4; x++)
		{
			cAir.SetOpenY(x, y, 0.0f);
		}
	}
	cAir.FindShares();
	StepTestAir(&cAir, 100);

	AssertFloat(0.0f, GetSpeed(&cAir, TEST_AIR_WALL + 2.0f, 12.0f), 6);
	AssertTrue(GetSpeed(&cAir, TEST_AIR_WALL + 2.0f, 6.5f) > 3.3f);
	AssertTrue(GetSpeed(&cAir, TEST_AIR_WALL + 2.0f, 17.5f) > 3.3f);
	AssertTrue(GetSpeed(&cAir, TEST_AIR_WALL + 6.0f, 12.0f) < 1.5f);
	fMost = 0.0f;
	for (y = 0; y < TEST_AIR_DEPTH; y++)
	{
		for (x = 0; x < TEST_AIR_WIDTH; x++)
		{
			fMost = fmaxf(fMost, fabsf(GetOut(&cAir, x, y)));
		}
	}
	AssertTrue(fMost < 0.02f);
	cAir.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A wall right across lets none by.  A side of it that's a quarter open lets some, and faster than it came.
//
//////////////////////////////////////////////////////////////////////////
void TestAirSheetGap(void)
{
	CAirSheet	cAir;
	int32		y;

	InitTestAir(&cAir, &gsTestAir, SFloat32Vec2(3.0f, 0.0f));
	for (y = 0; y < TEST_AIR_DEPTH; y++)
	{
		cAir.SetOpenX(TEST_AIR_WALL, y, 0.0f);
	}
	cAir.FindShares();
	StepTestAir(&cAir, 50);
	AssertFloat(0.0f, cAir.GetAir(TEST_AIR_WALL, 12.5f).x, 6);

	cAir.SetOpenX(TEST_AIR_WALL, 12, 0.25f);
	cAir.FindShares();
	StepTestAir(&cAir, 50);
	AssertTrue(cAir.GetAir(TEST_AIR_WALL, 12.5f).x > 3.0f);
	AssertFloat(0.0f, cAir.GetAir(TEST_AIR_WALL, 4.5f).x, 6);
	cAir.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Something that goes by takes still air along.  It's pushed on ahead, less farther on, and follows behind, and is the same to
// both sides.  In the end it's still again.
//
//////////////////////////////////////////////////////////////////////////
void TestAirSheetPush(void)
{
	static const SAirKind	sStreet = {1.0f, 8.0f, 1.0f, 40, false};
	CAirSheet				cAir;
	float32					fNear;
	float32					fFar;
	int32					i;

	InitTestAir(&cAir, &sStreet, SFloat32Vec2(0.0f, 0.0f));
	StepTestAir(&cAir, 5);
	AssertFloat(0.0f, GetSpeed(&cAir, 20.0f, 12.0f), 6);
	for (i = 0; i < 20; i++)
	{
		cAir.Carry(0.1f);
		cAir.Push(SFloat32Vec2(5.0f + i, 12.0f), SFloat32Vec2(1.0f, 0.0f), SFloat32Vec2(3.0f, 1.0f), SFloat32Vec2(10.0f, 0.0f));
		cAir.Balance();
	}
	AssertTrue(cAir.GetAir(24.0f, 12.0f).x > 5.0f);
	AssertTrue(cAir.GetAir(19.0f, 12.0f).x > 1.0f);
	fNear = cAir.GetAir(28.0f, 12.0f).x;
	fFar = cAir.GetAir(32.0f, 12.0f).x;
	AssertTrue(fNear > fFar);
	AssertTrue(fFar > 0.0f);
	for (i = 2; i < 10; i += 2)
	{
		AssertFloat(GetSpeed(&cAir, 22.0f, 12.0f + i), GetSpeed(&cAir, 22.0f, 12.0f - i), 2);
	}
	StepTestAir(&cAir, 100);
	AssertTrue(GetSpeed(&cAir, 24.0f, 12.0f) < 0.01f);
	cAir.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// When the sheet's moved the air stays where it was over the ground, and what's new goes as what's around it.
//
//////////////////////////////////////////////////////////////////////////
void TestAirSheetShift(void)
{
	CAirSheet		cAir;
	SFloat32Vec2	sBefore;
	SFloat32Vec2	sAfter;

	InitTestAir(&cAir, &gsTestAir, SFloat32Vec2(2.0f, 1.0f));
	cAir.Carry(0.1f);
	cAir.Push(SFloat32Vec2(20.0f, 12.0f), SFloat32Vec2(0.0f, 1.0f), SFloat32Vec2(3.0f, 2.0f), SFloat32Vec2(0.0f, 8.0f));
	cAir.Balance();
	sBefore = cAir.GetAir(21.25f, 13.5f);
	cAir.Shift(6, -3);
	sAfter = cAir.GetAir(15.25f, 16.5f);
	AssertFloat(sBefore.x, sAfter.x, 5);
	AssertFloat(sBefore.y, sAfter.y, 5);
	AssertFloat(2.0f, cAir.GetAir(TEST_AIR_WIDTH - 2.0f, 12.5f).x, 5);
	AssertFloat(1.0f, cAir.GetAir(TEST_AIR_WIDTH - 2.0f, 12.0f).y, 5);
	AssertFloat(2.0f, cAir.GetAir(12.0f, 0.5f).x, 5);
	cAir.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestAirSheet(void)
{
	BeginTests();

	TestAirSheetOpen();
	TestAirSheetBlock();
	TestAirSheetGap();
	TestAirSheetPush();
	TestAirSheetShift();

	TestStatistics();
}

