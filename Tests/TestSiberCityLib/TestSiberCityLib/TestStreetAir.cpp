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
#include "SiberCityLib/CityNumbers.h"
#include "SiberCityLib/StreetAir.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_STREET_CELLS	96
#define TEST_STREET_KIOSK	50		//The game cell it's in, both ways.
#define TEST_STREET_NEAR	0.6f	//As near as this to the city's wind is much the same, in metres a second.


struct STestStreet
{
	CPatternTable				cTable;
	CCityGrid					cGrid;
	CCityWind					cWind;
	CStreetAir					cAir;
	CArrayTemplate<SAirPusher>	asPushers;
};


//////////////////////////////////////////////////////////////////////////
//
// Bare ground with a kiosk, that's half a game cell wide each way and as high as somebody.
//
//////////////////////////////////////////////////////////////////////////
static void InitStreet(STestStreet* psStreet)
{
	SFinePattern	sPattern;
	STurnedPattern	sKiosk;

	psStreet->cTable.Init();
	psStreet->cGrid.Init(TEST_STREET_CELLS, TEST_STREET_CELLS, &psStreet->cTable);
	FillTestGround(&psStreet->cGrid);
	ClearPattern(&sPattern);
	FillPattern(&sPattern, 0, 0, 0, 8, 8, 2, FK_Concrete);
	FillPattern(&sPattern, 2, 2, 2, 6, 6, 8, FK_Concrete);
	sKiosk = psStreet->cTable.Add(&sPattern);
	psStreet->cGrid.SetColumn(TEST_STREET_KIOSK, TEST_STREET_KIOSK, &sKiosk, 1);
	psStreet->cGrid.SetGround(TEST_STREET_KIOSK, TEST_STREET_KIOSK, 10, SLOPE_FLAT);
	psStreet->cWind.Init(&psStreet->cGrid);
	psStreet->cAir.Init(&psStreet->cGrid, &psStreet->cWind);
	psStreet->asPushers.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void KillStreet(STestStreet* psStreet)
{
	psStreet->asPushers.Kill();
	psStreet->cAir.Kill();
	psStreet->cWind.Kill();
	psStreet->cGrid.Kill();
	psStreet->cTable.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How much faster or slower it goes there than the city's wind.
//
//////////////////////////////////////////////////////////////////////////
static float32 GetStirred(STestStreet* psStreet, float32 x, float32 y, int64 iMilliseconds)
{
	SFloat32Vec2	sAir;
	SFloat32Vec2	sWind;

	sAir = psStreet->cAir.GetAir(x, y);
	sWind = psStreet->cWind.GetStreetWind(x, y, iMilliseconds);
	return sqrtf((sAir.x - sWind.x) * (sAir.x - sWind.x) + (sAir.y - sWind.y) * (sAir.y - sWind.y));
}


//////////////////////////////////////////////////////////////////////////
//
// It's the city's wind in the open, and there's none in the kiosk and less behind it, whichever way that is.
//
//////////////////////////////////////////////////////////////////////////
void TestStreetAirKiosk(void)
{
	STestStreet		sStreet;
	SFloat32Vec2	sWind;
	SFloat32Vec2	sAir;
	float32			fSpeed;
	float32			fMiddle;
	int64			iTime;

	InitStreet(&sStreet);
	AssertFalse(sStreet.cAir.IsIn(48.0f, 48.0f));
	for (iTime = 0; iTime <= 4000; iTime += STREET_AIR_STEP)
	{
		sStreet.cWind.MoveTo(iTime);
		sStreet.cAir.Step(SInt32Vec2(48, 48), &sStreet.asPushers, iTime);
	}
	sStreet.cAir.Keep();
	AssertInt(32, sStreet.cAir.GetCorner().x);
	AssertTrue(sStreet.cAir.IsIn(48.0f, 48.0f));
	AssertFalse(sStreet.cAir.IsIn(65.0f, 48.0f));
	AssertTrue(GetStirred(&sStreet, 38.0f, 42.0f, 4000) < TEST_STREET_NEAR);

	fMiddle = TEST_STREET_KIOSK + 0.5f;
	AssertFloat(0.0f, sStreet.cAir.GetAir(fMiddle, fMiddle).x, 6);
	sWind = sStreet.cWind.GetStreetWind(fMiddle, fMiddle, 4000);
	fSpeed = sqrtf(sWind.x * sWind.x + sWind.y * sWind.y);
	AssertTrue(fSpeed > 1.0f);
	sAir = sStreet.cAir.GetAir(fMiddle + sWind.x / fSpeed * 0.6f, fMiddle + sWind.y / fSpeed * 0.6f);
	AssertTrue(sqrtf(sAir.x * sAir.x + sAir.y * sAir.y) < fSpeed * 0.6f);
	KillStreet(&sStreet);
}


//////////////////////////////////////////////////////////////////////////
//
// Something that goes by stirs it.  That stays where it was as whoever looks moves on, and is gone after a while.
//
//////////////////////////////////////////////////////////////////////////
void TestStreetAirPushed(void)
{
	STestStreet		sStreet;
	SAirPusher		sPusher;
	SFloat32Vec2	sBefore;
	SFloat32Vec2	sAfter;
	float32			fStirred;
	int64			iTime;

	InitStreet(&sStreet);
	sPusher.sPlace.Init(36.0f, 42.0f);
	sPusher.sAhead.Init(1.0f, 0.0f);
	sPusher.sHalf.Init(1.2f, 0.5f);
	sPusher.sSpeed.Init(10.0f, 0.0f);
	sStreet.asPushers.Add(&sPusher);
	for (iTime = 0; iTime < 1000; iTime += STREET_AIR_STEP)
	{
		sStreet.cWind.MoveTo(iTime);
		sStreet.cAir.Step(SInt32Vec2(48, 48), &sStreet.asPushers, iTime);
		sStreet.asPushers.Get(0)->sPlace.x += 10.0f * STREET_AIR_STEP / 1000.0f / CELL_METRES;
	}
	sStreet.cAir.Keep();
	fStirred = GetStirred(&sStreet, 41.0f, 42.0f, iTime);
	AssertTrue(fStirred > 1.5f);
	sBefore = sStreet.cAir.GetAir(41.0f, 42.0f);

	sStreet.asPushers.ReInit();
	sStreet.cAir.Step(SInt32Vec2(51, 48), &sStreet.asPushers, iTime);
	sStreet.cAir.Keep();
	AssertInt(32, sStreet.cAir.GetCorner().x);
	sStreet.cAir.Step(SInt32Vec2(52, 46), &sStreet.asPushers, iTime);
	sStreet.cAir.Keep();
	AssertInt(36, sStreet.cAir.GetCorner().x);
	AssertInt(30, sStreet.cAir.GetCorner().y);
	sAfter = sStreet.cAir.GetAir(41.0f, 42.0f);
	AssertTrue(fabsf(sAfter.x - sBefore.x) < fStirred * 0.5f);
	AssertTrue(GetStirred(&sStreet, 41.0f, 42.0f, iTime) > fStirred * 0.3f);

	for (; iTime < 13000; iTime += STREET_AIR_STEP)
	{
		sStreet.cWind.MoveTo(iTime);
		sStreet.cAir.Step(SInt32Vec2(52, 46), &sStreet.asPushers, iTime);
	}
	sStreet.cAir.Keep();
	AssertTrue(GetStirred(&sStreet, 41.0f, 42.0f, iTime) < TEST_STREET_NEAR);

	sStreet.cAir.Step(SInt32Vec2(4, 90), &sStreet.asPushers, iTime);
	sStreet.cAir.Keep();
	AssertInt(-12, sStreet.cAir.GetCorner().x);
	AssertTrue(GetStirred(&sStreet, 2.0f, 80.0f, iTime) < TEST_STREET_NEAR);
	KillStreet(&sStreet);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestStreetAir(void)
{
	BeginTests();

	ObjectsInit();
	TestStreetAirKiosk();
	TestStreetAirPushed();
	ObjectsKill(false);

	TestStatistics();
}

