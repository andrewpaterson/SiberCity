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
#include <string.h>
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityTraffic.h"
#include "SiberCityLib/Headlights.h"
#include "SiberCityLib/PersonPreview.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_LIGHTS_WIDTH	600
#define TEST_LIGHTS_HEIGHT	480
#define TEST_LIGHTS_LAMPS	2.5f	//Fine cells over the road.


//What's lit of flat ground round a vehicle, where it is counted from its front.
struct STestBeam
{
	int32	iLit;
	int32	iBehind;		//The front of it.
	int32	iFar;			//The furthest that any is lit, and
	int32	iWide;			//the furthest to a side, in fine cells.
	int32	iLeft;			//How brightly each side is lit, over all of it.
	int32	iRight;
	int32	iMost;
	int32	iPast;			//Lit further on than fPast.
};


//////////////////////////////////////////////////////////////////////////
//
// Whether there's nothing solid from a place on, for further than a beam goes.
//
//////////////////////////////////////////////////////////////////////////
static bool IsOpenAhead(CCityGrid* pcGrid, SInt32Vec3 sFine, SFloat32Vec2 sAhead)
{
	int32	iFar;
	int32	iAside;

	for (iFar = 0; iFar <= 52; iFar++)
	{
		for (iAside = -18; iAside <= 18; iAside++)
		{
			if (pcGrid->HasSolid((int32)floorf(sFine.x + sAhead.x * iFar - sAhead.y * iAside), (int32)floorf(sFine.y + sAhead.y * iFar + sAhead.x * iAside), sFine.z + 2, 1))
			{
				return false;
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Lights flat ground iUp fine cells over the road, with the vehicle's lamps in the middle of the picture.
//
//////////////////////////////////////////////////////////////////////////
static void LightGround(STestBeam* psTest, CHeadlights* pcLights, SInt32Vec3 sLamps, SFloat32Vec2 sAhead, float32 fUp, float32 fPast)
{
	uint8	auiLight[TEST_LIGHTS_WIDTH * 3];
	int32	aiDepths[TEST_LIGHTS_WIDTH];
	float32	fNear;
	float32	fAlong;
	float32	fFar;
	float32	fAside;
	int32	x;
	int32	y;

	memset(psTest, 0, sizeof(STestBeam));
	for (y = 0; y < TEST_LIGHTS_HEIGHT; y++)
	{
		memset(auiLight, 0, sizeof(auiLight));
		fNear = ((fUp - TEST_LIGHTS_LAMPS) * FINE_HEIGHT + (float32)(y - TEST_LIGHTS_HEIGHT / 2)) / 2.5f;
		for (x = 0; x < TEST_LIGHTS_WIDTH; x++)
		{
			aiDepths[x] = sLamps.x + sLamps.y + (int32)(fNear * DEPTH_UNITS);
		}
		pcLights->LightRow(auiLight, aiDepths, 0, y, TEST_LIGHTS_WIDTH);
		for (x = 0; x < TEST_LIGHTS_WIDTH; x++)
		{
			if (auiLight[x * 3] == 0)
			{
				continue;
			}
			fAlong = (float32)(x - TEST_LIGHTS_WIDTH / 2) / 5.0f;
			fFar = ((fNear + fAlong) * sAhead.x + (fNear - fAlong) * sAhead.y) / 2.0f;
			fAside = ((fNear - fAlong) * sAhead.x - (fNear + fAlong) * sAhead.y) / 2.0f;
			psTest->iLit++;
			psTest->iBehind += (fFar < -0.5f) ? 1 : 0;
			psTest->iPast += (fFar > fPast) ? 1 : 0;
			psTest->iFar = Greater(psTest->iFar, (int32)fFar);
			psTest->iWide = Greater(psTest->iWide, (int32)fabsf(fAside));
			psTest->iLeft += (fAside < 0.0f) ? auiLight[x * 3] : 0;
			psTest->iRight += (fAside > 0.0f) ? auiLight[x * 3] : 0;
			psTest->iMost = Greater(psTest->iMost, auiLight[x * 3]);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A bus, or another kind of vehicle, at a place, with a car iApart fine cells in front of it if that isn't 0.  Where its lamps are is in the middle.
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec3 PutVehicles(CHeadlights* pcLights, CCityGrid* pcGrid, SInt32Vec3 sFront, uint8 uiHeading, SFloat32Vec2 sAhead, int32 iApart, bool bLamps, uint8 uiKind = VK_Bus)
{
	SInt32Vec3	sLamps;
	SInt32Vec3	sPlace;
	SInt32Vec2	sNorth;
	float32		fBack;

	sLamps.Init(sFront.x * WALK_UNITS, sFront.y * WALK_UNITS, (int32)((sFront.z + TEST_LIGHTS_LAMPS) * WALK_UNITS));
	fBack = gasVehicleKinds[uiKind].iLong * 0.5f * WALK_UNITS;
	pcLights->Clear();
	sPlace.Init((int32)(sLamps.x - sAhead.x * fBack), (int32)(sLamps.y - sAhead.y * fBack), sFront.z * WALK_UNITS);
	pcLights->Add(sPlace, uiHeading, uiKind, bLamps);
	if (iApart != 0)
	{
		fBack = (gasVehicleKinds[VK_Car].iLong * 0.5f + iApart) * WALK_UNITS;
		sPlace.Init((int32)(sLamps.x + sAhead.x * fBack), (int32)(sLamps.y + sAhead.y * fBack), sFront.z * WALK_UNITS);
		pcLights->Add(sPlace, uiHeading, VK_Car, false);
	}
	sNorth = GetWalkScreenPlace(sLamps);
	pcLights->Find(pcGrid, SInt32Vec2(TEST_LIGHTS_WIDTH / 2 - sNorth.x, TEST_LIGHTS_HEIGHT / 2 - sNorth.y));
	return sLamps;
}


//////////////////////////////////////////////////////////////////////////
//
// On open ground the light's in front of a vehicle, whichever way it goes, and as much to its left as to its right.  It ends at
// what's in front of it, there's none over the lamps, and one that's parked has none.  A scooter has one lamp, whose light is narrower.
//
//////////////////////////////////////////////////////////////////////////
static void TestHeadlightsOpen(CCity* pcCity)
{
	CHeadlights		cLights;
	STestBeam		sTest;
	STestBeam		sHigh;
	STestBeam		sBehindCar;
	STestBeam		sScooter;
	SFloat32Vec2	sAhead;
	SInt32Vec3		sFront;
	SInt32Vec3		sLamps;
	int32			iHeading;
	int32			iFound;
	int32			x;
	int32			y;

	cLights.Init(TEST_LIGHTS_WIDTH, TEST_LIGHTS_HEIGHT);
	for (iHeading = 0; iHeading < VEHICLE_HEADINGS; iHeading++)
	{
		sAhead.Init(sinf(iHeading * 3.14159265f / 6.0f), -cosf(iHeading * 3.14159265f / 6.0f));
		iFound = 0;
		for (y = 10; (y < 118) && (iFound < 3); y += 3)
		{
			for (x = 10; (x < 118) && (iFound < 3); x += 3)
			{
				sFront.Init(x * PATTERN_SIZE + 4, y * PATTERN_SIZE + 4, pcCity->GetGrid()->GetGroundHeight(x, y) + PROP_FOOT);
				if (!IsOpenAhead(pcCity->GetGrid(), sFront, sAhead))
				{
					continue;
				}
				iFound++;
				sLamps = PutVehicles(&cLights, pcCity->GetGrid(), sFront, (uint8)iHeading, sAhead, 0, true);
				AssertSize(1, cLights.NumBeams());
				LightGround(&sTest, &cLights, sLamps, sAhead, 0.0f, 12.0f + 3.0f);
				AssertTrue(sTest.iLit > 3000);
				AssertInt(0, sTest.iBehind);
				AssertTrue((sTest.iFar > 30) && (sTest.iFar <= (int32)HEADLIGHT_REACH));
				AssertTrue((sTest.iWide > 8) && (sTest.iWide < 18));
				AssertTrue(abs(sTest.iLeft - sTest.iRight) < (sTest.iLeft + sTest.iRight) / 20);
				AssertTrue((sTest.iMost > 60) && (sTest.iMost <= 120));
				AssertTrue(sTest.iPast > 500);

				LightGround(&sHigh, &cLights, sLamps, sAhead, 6.0f, 0.0f);
				AssertInt(0, sHigh.iLit);

				PutVehicles(&cLights, pcCity->GetGrid(), sFront, (uint8)iHeading, sAhead, 12, true);
				AssertSize(1, cLights.NumBeams());
				LightGround(&sBehindCar, &cLights, sLamps, sAhead, 0.0f, 12.0f + 3.0f);
				AssertTrue(sBehindCar.iLit > 500);
				AssertTrue(sBehindCar.iPast * 2 < sTest.iPast);		//Some goes by on each side of it.
				AssertTrue(cLights.GetBeam(0)->afReach[HEADLIGHT_RAYS / 2] < 15.0f);

				PutVehicles(&cLights, pcCity->GetGrid(), sFront, (uint8)iHeading, sAhead, 0, true, VK_Scooter);
				AssertSize(1, cLights.NumBeams());
				LightGround(&sScooter, &cLights, sLamps, sAhead, 0.0f, 12.0f + 3.0f);
				AssertTrue((sScooter.iLit > 1500) && (sScooter.iLit < sTest.iLit));
				AssertInt(0, sScooter.iBehind);
				AssertTrue((sScooter.iWide < sTest.iWide) && (sScooter.iWide >= sTest.iWide - 3));
				AssertTrue(abs(sScooter.iLeft - sScooter.iRight) < (sScooter.iLeft + sScooter.iRight) / 20);
				AssertTrue((sScooter.iMost > 60) && (sScooter.iMost <= 120));

				PutVehicles(&cLights, pcCity->GetGrid(), sFront, (uint8)iHeading, sAhead, 0, false);
				AssertSize(0, cLights.NumBeams());
			}
		}
		AssertInt(3, iFound);
	}
	cLights.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// No ray goes on past a wall.
//
//////////////////////////////////////////////////////////////////////////
static void TestHeadlightsStop(CCity* pcCity)
{
	CHeadlights		cLights;
	SHeadlightBeam*	psBeam;
	SFloat32Vec2	sAhead;
	SInt32Vec3		sFront;
	int32			iStopped;
	int32			iPast;
	int32			iFar;
	int32			iSolid;
	int32			x;
	int32			y;

	cLights.Init(TEST_LIGHTS_WIDTH, TEST_LIGHTS_HEIGHT);
	sAhead.Init(0.0f, -1.0f);
	iStopped = 0;
	iPast = 0;
	for (y = 10; y < 118; y += 2)
	{
		for (x = 10; x < 118; x += 2)
		{
			sFront.Init(x * PATTERN_SIZE + 4, y * PATTERN_SIZE + 4, pcCity->GetGrid()->GetGroundHeight(x, y) + PROP_FOOT);
			PutVehicles(&cLights, pcCity->GetGrid(), sFront, 0, sAhead, 0, true);
			if (cLights.NumBeams() == 0)
			{
				continue;
			}
			psBeam = cLights.GetBeam(0);
			iSolid = 0;
			for (iFar = 1; (iFar < 38) && (iSolid < 2); iFar++)
			{
				iSolid = pcCity->GetGrid()->HasSolid(sFront.x, sFront.y - iFar, sFront.z + 2, 1) ? iSolid + 1 : 0;	//One that's two thick can't fall between where it looks.
			}
			if (iSolid == 2)
			{
				iStopped++;
				iPast += (psBeam->afReach[HEADLIGHT_RAYS / 2] > iFar + 4) ? 1 : 0;
			}
		}
	}
	AssertTrue(iStopped > 100);
	AssertInt(0, iPast);
	cLights.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestHeadlights(void)
{
	CCity		cCity;

	BeginTests();
	cCity.Init();
	MakeCity(&cCity, 7, 128, 128);
	TestHeadlightsOpen(&cCity);
	TestHeadlightsStop(&cCity);
	cCity.Kill();
	TestStatistics();
}
