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
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityNumbers.h"
#include "SiberCityLib/AreaMovers.h"
#include "SiberCityLib/CityAir.h"
#include "SiberCityLib/CityFires.h"
#include "SiberCityLib/LiveFlames.h"
#include "SiberCityLib/StandingPlaces.h"
#include "SiberCityLib/WeldSparks.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_FLAME_CELLS	192
#define TEST_FLAME_WIDTH	480
#define TEST_FLAME_HEIGHT	320
#define TEST_FLAME_DRUMS	6
#define TEST_FLAME_OWN		12345
#define TEST_WELDER			77
#define TEST_FLAME_WINDY	3


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int32 CountUnlike(CColourPicture* pcFirst, CColourPicture* pcSecond)
{
	int32	iUnlike;
	int32	x;
	int32	y;

	iUnlike = 0;
	for (y = 0; y < pcFirst->GetHeight(); y++)
	{
		for (x = 0; x < pcFirst->GetWidth(); x++)
		{
			iUnlike += (pcFirst->Get(x, y) != pcSecond->Get(x, y)) ? 1 : 0;
		}
	}
	return iUnlike;
}


//////////////////////////////////////////////////////////////////////////
//
// It never goes out, nor gets hotter than what burns, however long it burns for, and it's hotter low down.
//
//////////////////////////////////////////////////////////////////////////
void TestFlameFieldBurns(void)
{
	CFlameField*	pcField;
	SFlameSpark*	psSpark;
	float32			fHeat;
	float32			fLow;
	float32			fHigh;
	int32			iBad;
	int32			iOut;
	int32			iSparks;
	int32			i;
	int32			x;
	int32			y;

	pcField = (CFlameField*)malloc(sizeof(CFlameField));
	pcField->Init(TEST_FLAME_OWN, 0.9f);
	fLow = 0.0f;
	fHigh = 0.0f;
	iBad = 0;
	iOut = 0;
	iSparks = 0;
	for (i = 0; i < 4000; i++)
	{
		pcField->Step(SFloat32Vec2(0.5f, 0.1f));
		fHeat = 0.0f;
		for (y = 0; y < FLAME_FIELD_HEIGHT; y++)
		{
			for (x = 0; x < FLAME_FIELD_WIDTH; x++)
			{
				iBad += ((pcField->GetHeat(x, y) >= 0.0f) && (pcField->GetHeat(x, y) < 1.2f)) ? 0 : 1;		//Nor is it no number at all.
				fHeat += pcField->GetHeat(x, y);
				fLow += (y < 10) ? pcField->GetHeat(x, y) : 0.0f;
				fHigh += (y >= FLAME_FIELD_HEIGHT - 10) ? pcField->GetHeat(x, y) : 0.0f;
			}
		}
		iOut += (fHeat < 5.0f) ? 1 : 0;
		for (x = 0; x < FLAME_SPARKS; x++)
		{
			psSpark = pcField->GetSpark(x);
			iSparks += (psSpark->fLeft > 0.0f) ? 1 : 0;
			iBad += ((psSpark->fLeft > 0.0f) && ((fabsf(psSpark->x) >= LIVE_FLAME_WIDTH / 2) || (psSpark->y < 0.0f) || (psSpark->y >= LIVE_FLAME_OVER + FLAME_FIELD_HEIGHT))) ? 1 : 0;
		}
	}
	free(pcField);
	AssertInt(0, iBad);
	AssertInt(0, iOut);
	AssertTrue(iSparks > 100);
	AssertTrue(fLow > 10.0f * fHigh);
}


//////////////////////////////////////////////////////////////////////////
//
// It's the same however often it's asked for in a tick, and another in the next.  No two are alike, but one that begins again is as
// it was.
//
//////////////////////////////////////////////////////////////////////////
void TestLiveFlamesGoOn(void)
{
	CLiveFlames		cFlames;
	CLiveFlames		cAgain;
	CColourPicture	cBefore;
	CColourPicture*	pcPicture;
	int32			iThin;
	int32			iTick;
	int32			x;
	int32			y;

	cFlames.Init();
	cAgain.Init();
	cBefore.Init();
	iThin = 0;
	for (iTick = 0; iTick < 100; iTick++)
	{
		pcPicture = &cFlames.Get(TEST_FLAME_OWN, iTick)->cPicture;
		if (iTick > 0)
		{
			AssertTrue(CountUnlike(pcPicture, &cBefore) > 10);
			cBefore.Kill();
			cBefore.Init();
		}
		cBefore.Copy(pcPicture);
		AssertTrue(&cFlames.Get(TEST_FLAME_OWN, iTick)->cPicture == pcPicture);
		AssertInt(0, CountUnlike(pcPicture, &cBefore));
		AssertInt(0, CountUnlike(pcPicture, &cAgain.Get(TEST_FLAME_OWN, iTick)->cPicture));
		AssertTrue(CountUnlike(pcPicture, &cFlames.Get(TEST_FLAME_OWN + 1, iTick)->cPicture) > 20);
		AssertTrue(pcPicture->NumDrawn() > 100);
		for (y = 0; y < pcPicture->GetHeight(); y++)
		{
			for (x = 0; x < pcPicture->GetWidth(); x++)
			{
				iThin += ((pcPicture->Get(x, y) != COLOUR_CLEAR) && (Get8BitAlphaColour(pcPicture->Get(x, y)) != 255)) ? 1 : 0;
			}
		}
	}
	AssertInt(0, iThin);
	AssertInt(2, cFlames.NumFlames());

	//After a long time it's only gone on by a few ticks.
	cAgain.Get(TEST_FLAME_OWN, 100);
	cAgain.Get(TEST_FLAME_OWN, 101);
	AssertInt(0, CountUnlike(&cAgain.Get(TEST_FLAME_OWN, 102)->cPicture, &cFlames.Get(TEST_FLAME_OWN, 5000)->cPicture));

	cBefore.Kill();
	cAgain.Kill();
	cFlames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Those that aren't seen any more give their room to others, and there are never more than there can be.
//
//////////////////////////////////////////////////////////////////////////
void TestLiveFlamesRoom(void)
{
	CLiveFlames		cFlames;
	CColourPicture*	pcKept;
	uint32			ui;

	cFlames.Init();
	for (ui = 0; ui < LIVE_FLAMES_MOST; ui++)
	{
		cFlames.Get(ui, 0);
	}
	AssertInt(LIVE_FLAMES_MOST, cFlames.NumFlames());
	pcKept = &cFlames.Get(7, 1)->cPicture;
	for (ui = 0; ui < LIVE_FLAMES_MOST - 1; ui++)
	{
		AssertTrue(&cFlames.Get(1000 + ui, 1)->cPicture != pcKept);
	}
	AssertTrue(&cFlames.Get(7, 1)->cPicture == pcKept);
	AssertTrue(cFlames.Get(2000, 1)->cPicture.NumDrawn() > 100);		//It looks like one of the others.
	AssertInt(LIVE_FLAMES_MOST, cFlames.NumFlames());
	cFlames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many pixels flames change in a box of the area.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountFlamePixels(Ptr<CCityArea> pArea, CAreaMovers* pcMovers, CCitySimulation* pcSimulation, int32 iLeft, int32 iTop, int32 iRight, int32 iBottom)
{
	CArrayTemplate<uint32>	auiWithout;
	CArrayTemplate<uint32>	auiWith;
	size					uiPixel;
	int32					iPixels;
	int32					x;
	int32					y;

	pcMovers->GetProps()->SetFlames(false);
	DrawMovers(pArea, pcMovers, pcSimulation);
	KeepColours(pArea->GetImage(), &auiWithout);
	pcMovers->GetProps()->SetFlames(true);
	DrawMovers(pArea, pcMovers, pcSimulation);
	KeepColours(pArea->GetImage(), &auiWith);
	iPixels = 0;
	for (y = Greater(0, iTop); y < Lesser(iBottom, pArea->GetHeight()); y++)
	{
		for (x = Greater(0, iLeft); x < Lesser(iRight, pArea->GetWidth()); x++)
		{
			uiPixel = (size)y * pArea->GetWidth() + x;
			iPixels += (*auiWith.Get(uiPixel) != *auiWithout.Get(uiPixel)) ? 1 : 0;
		}
	}
	auiWith.Kill();
	auiWithout.Kill();
	return iPixels;
}


//////////////////////////////////////////////////////////////////////////
//
// Drums in the city burn, and a drum that's just gone off the bottom or the side of the picture still shows the flame that's over it.
//
//////////////////////////////////////////////////////////////////////////
void TestLiveFlamesInArea(void)
{
	CCity					cCity;
	CPictureStore			cStore;
	CAreaMovers				cMovers;
	Ptr<CCitySimulation>	pSimulation;
	Ptr<CCityArea>			pArea;
	SCityProp*				psProps;
	SInt32Vec2				sPlace;
	SInt32Vec2				sSize;
	SInt32Vec2				sDrum;
	size					uiPicture;
	size					uiProps;
	size					ui;
	int32					iDrums;
	int32					x;
	int32					y;

	cCity.Init();
	MakeCity(&cCity, 1, TEST_FLAME_CELLS, TEST_FLAME_CELLS, 40);
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), NULL);
	cMovers.Init(cCity.GetGrid(), &cStore, NULL);
	gcObjects.DisableValidation();
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 8 * 60, 0);
	pArea = OTMalloc<CCityArea>(cCity.GetGrid(), &cStore, TEST_FLAME_WIDTH, TEST_FLAME_HEIGHT);
	iDrums = 0;
	for (y = 0; y < TEST_FLAME_CELLS; y++)
	{
		for (x = 0; (x < TEST_FLAME_CELLS) && (iDrums < TEST_FLAME_DRUMS); x++)
		{
			uiProps = cCity.GetGrid()->GetProps(x, y, &psProps);
			for (ui = 0; ui < uiProps; ui++)
			{
				if ((psProps[ui].uiProp != PR_OilDrum) || (psProps[ui].uiLevel != cCity.GetGrid()->GetGroundLevel(x, y)))
				{
					continue;
				}
				cStore.FindProp(x, y, &psProps[ui], &uiPicture, &sPlace);
				sSize = cStore.GetSize(uiPicture);
				pArea->Show(SInt32Vec2(x, y), 1);
				sDrum = pArea->GetPlace(0, 0, 0);		//What its place is from.
				sDrum.Init(sDrum.x + sPlace.x, sDrum.y + sPlace.y);
				if (CountFlamePixels(pArea, &cMovers, &pSimulation, sDrum.x, sDrum.y - 20, sDrum.x + sSize.x, sDrum.y) < 100)
				{
					continue;		//It isn't lit, or something's in front of it.
				}
				iDrums++;
				pArea->Show(SInt32Vec2(x, y), 1, SInt32Vec2(0, sDrum.y - TEST_FLAME_HEIGHT - 2));
				AssertTrue(CountFlamePixels(pArea, &cMovers, &pSimulation, sDrum.x, TEST_FLAME_HEIGHT - 20, sDrum.x + sSize.x, TEST_FLAME_HEIGHT) > 50);
			}
		}
	}
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	AssertTrue(iDrums > 2);
	pArea = NULL;
	pSimulation = NULL;
	cMovers.Kill();
	cStore.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What a lit drum's flame looks like after a while, with wind or without.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountMovedByWind(CCity* pcCity, CPictureStore* pcStore, Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, CCityAir* pcAir, uint32 uiOwn)
{
	CAreaMovers		cStill;
	CAreaMovers		cBlown;
	SFlameSeen*		psStill;
	SFlameSeen*		psBlown;
	int32			iUnlike;
	int32			i;

	cStill.Init(pcCity->GetGrid(), pcStore, NULL);
	cBlown.Init(pcCity->GetGrid(), pcStore, NULL);
	iUnlike = 0;
	for (i = 0; i < 10; i++)
	{
		cStill.Find(pArea, pcSimulation, i);
		cBlown.Find(pArea, pcSimulation, i, pcAir, 0);
		psStill = cStill.GetProps()->GetFlames()->FindSeen(uiOwn);
		psBlown = cBlown.GetProps()->GetFlames()->FindSeen(uiOwn);
		if ((psStill == NULL) || (psBlown == NULL))
		{
			iUnlike = -1;
			break;
		}
		iUnlike += CountUnlike(&psStill->psFlame->cPicture, &psBlown->psFlame->cPicture);
	}
	cBlown.Kill();
	cStill.Kill();
	return iUnlike;
}


//////////////////////////////////////////////////////////////////////////
//
// A fire drum always burns, and no wind moves it, where an oil drum in the same place would be.  Its picture has no hole where a painted
// flame was, from any side: it glows there.
//
//////////////////////////////////////////////////////////////////////////
void TestFireDrums(void)
{
	CCity					cCity;
	CPictureStore			cStore;
	CCityAir				cAir;
	Ptr<CCitySimulation>	pSimulation;
	Ptr<CCityArea>			pArea;
	SPropPicture*			psPicture;
	SCityProp*				psProps;
	SInt32Vec2				sPlace;
	size					uiProps;
	size					ui;
	uint32					uiOwn;
	int32					iDrums;
	int32					iHoles;
	int32					i;
	int32					x;
	int32					y;

	for (i = 0; i < 100; i++)
	{
		AssertTrue(IsFlameLit(PR_FireDrum, i));
		AssertBool(IsFireLit(i), IsFlameLit(PR_OilDrum, i));
	}
	AssertTrue(HasTallFlame(PR_FireDrum) && HasTallFlame(PR_OilDrum) && !HasTallFlame(PR_Furnace));
	AssertTrue(IsFlameIndoors(PR_FireDrum) && IsFlameIndoors(PR_Furnace) && IsFlameIndoors(PR_WokRange) && !IsFlameIndoors(PR_OilDrum));

	cCity.Init();
	MakeCity(&cCity, 1, TEST_FLAME_CELLS, TEST_FLAME_CELLS, 40);
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), TEST_PICTURES);
	for (i = 0; i < 4; i++)
	{
		psPicture = cStore.GetProp(cStore.NumPatternPictures() + cStore.GetPropPictures()->Find(PR_FireDrum, (uint8)i));
		AssertTrue(psPicture->bFinished);
		sPlace = GetPlaceOn(psPicture, GetTop(cCity.GetGrid()->GetPropTable()->Get(PR_FireDrum), (uint8)i));
		iHoles = 0;
		for (y = sPlace.y - 2; y <= sPlace.y + 2; y++)
		{
			for (x = sPlace.x - 5; x <= sPlace.x + 5; x++)
			{
				iHoles += IsLitColour(psPicture->cColours.Get(x, y), 120, 60) ? 0 : 1;
			}
		}
		AssertInt(0, iHoles);
	}

	gcObjects.DisableValidation();
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 8 * 60, 0);
	pArea = OTMalloc<CCityArea>(cCity.GetGrid(), &cStore, TEST_FLAME_WIDTH, TEST_FLAME_HEIGHT);
	cAir.Init(cCity.GetGrid(), false);
	iDrums = 0;
	for (y = 0; y < TEST_FLAME_CELLS; y++)
	{
		for (x = 0; (x < TEST_FLAME_CELLS) && (iDrums < TEST_FLAME_WINDY); x++)
		{
			uiProps = cCity.GetGrid()->GetProps(x, y, &psProps);
			for (ui = 0; ui < uiProps; ui++)
			{
				uiOwn = GetFireNumber(cCity.GetGrid(), x, y, &psProps[ui]);
				if ((psProps[ui].uiProp != PR_OilDrum) || !IsFireLit(uiOwn) || (psProps[ui].uiLevel != cCity.GetGrid()->GetGroundLevel(x, y)))
				{
					continue;
				}
				cAir.MoveTo(0, SInt32Vec2(x, y), NULL);
				pArea->Show(SInt32Vec2(x, y), 1);
				if (CountMovedByWind(&cCity, &cStore, pArea, &pSimulation, &cAir, uiOwn) <= 0)
				{
					continue;		//There's no wind where it is.
				}
				iDrums++;
				psProps[ui].uiProp = PR_FireDrum;
				pArea->Show(SInt32Vec2(x, y), 1);
				AssertInt(0, CountMovedByWind(&cCity, &cStore, pArea, &pSimulation, &cAir, uiOwn));
				psProps[ui].uiProp = PR_OilDrum;
			}
		}
	}
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	AssertInt(TEST_FLAME_WINDY, iDrums);
	pArea = NULL;
	pSimulation = NULL;
	cAir.Kill();
	cStore.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where a fire is on a picture, from both sides that a furnace's is seen from.  All of its mouth is drawn over, whatever burns in it, and
// nothing else is.
//
//////////////////////////////////////////////////////////////////////////
static void TestFurnaceMouth(CCity* pcCity, CPictureStore* pcStore, uint8 uiTurn)
{
	const SPropFire*	psFire;
	CLiveFlames			cFlames;
	CColourPicture		cBefore;
	CColourPicture*		pcFlame;
	SPropPicture*		psPicture;
	SFlameMouth			sMouth;
	SFloat32Vec3		sFine;
	SInt32Vec2			sFoot;
	int32				iOut;
	int32				iEdge;
	int32				iDrawn;
	int32				iHot;
	int32				iMoved;
	int32				i;
	int32				x;
	int32				y;

	AssertInt(1, GetFires(PR_Furnace, &psFire));
	AssertInt(FL_Mouth, psFire->eKind);
	psPicture = pcStore->GetProp(pcStore->NumPatternPictures() + pcStore->GetPropPictures()->Find(PR_Furnace, uiTurn));
	sFine = GetFirePlace(psFire, pcCity->GetGrid()->GetPropTable()->Get(PR_Furnace), uiTurn);
	sMouth.pcProp = &psPicture->cColours;
	sMouth.sFoot.Init((int32)((sFine.x - sFine.y) * 5.0f) - psPicture->sCorner.x, (int32)((sFine.x + sFine.y) * 2.5f - sFine.z * 6.0f) - psPicture->sCorner.y);
	sMouth.iSlant = (uiTurn == CS_North) ? 1 : -1;
	sFoot = GetFlameFoot(FL_Mouth);

	cFlames.Init();
	cBefore.Init();
	iOut = 0;
	iEdge = 0;
	iHot = 0;
	iMoved = 0;
	for (i = 0; i < 100; i++)
	{
		pcFlame = &cFlames.Get(TEST_FLAME_OWN, i, SFloat32Vec2(0.0f, 0.0f), FL_Mouth, &sMouth)->cPicture;
		iDrawn = 0;
		for (y = 0; y < MOUTH_HEIGHT; y++)
		{
			for (x = 0; x < MOUTH_WIDTH; x++)
			{
				if (pcFlame->Get(x, y) != COLOUR_CLEAR)
				{
					iDrawn++;
					iOut += IsFireColour(psPicture->cColours.Get(sMouth.sFoot.x + x - sFoot.x, sMouth.sFoot.y + y - sFoot.y)) ? 0 : 1;
					iEdge += ((x == 0) || (x == MOUTH_WIDTH - 1) || (y == 0) || (y == MOUTH_HEIGHT - 1)) ? 1 : 0;
					iHot += IsLitColour(pcFlame->Get(x, y), 230, 100) ? 1 : 0;
				}
			}
		}
		AssertTrue((iDrawn > 200) && (iDrawn < 300));		//16 by 16 or so.
		iMoved += ((i > 0) && (CountUnlike(&cBefore, pcFlame) > 10)) ? 1 : 0;
		cBefore.Kill();
		cBefore.Init();
		cBefore.Copy(pcFlame);
	}
	AssertInt(0, iOut);
	AssertInt(0, iEdge);
	AssertTrue(iMoved > 90);
	AssertTrue((iHot > 100 * 40) && (iHot < 100 * 200));		//It's neither out nor all one glare.
	cBefore.Kill();
	cFlames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A wok's is blue and low, with none of it over the wok, until it flares up now and then, and it's low again after that.
//
//////////////////////////////////////////////////////////////////////////
static void TestWokFlame(void)
{
	CLiveFlames		cFlames;
	SLiveFlame*		psFlame;
	SInt32Vec2		sFoot;
	ARGB32			sColour;
	int32			iHigh;
	int32			iHighest;
	int32			iFlares;
	int32			iLow;
	int32			iSince;
	int32			iOver;
	int32			iWarm;
	int32			iOut;
	int32			iSeen;
	int32			i;
	int32			x;
	int32			y;
	bool			bBefore;
	bool			bFlaring;

	sFoot = GetFlameFoot(FL_Wok);
	cFlames.Init();
	iHighest = 0;
	iFlares = 0;
	iLow = 0;
	iSince = 1000;
	iOver = 0;
	iWarm = 0;
	iOut = 0;
	bBefore = false;
	for (i = 0; i < 12000; i++)
	{
		psFlame = cFlames.Get(TEST_FLAME_OWN, i, SFloat32Vec2(0.0f, 0.0f), FL_Wok);
		bFlaring = GetFlameStrength(FL_Wok, TEST_FLAME_OWN, i) > 0.5f;
		iFlares += (bFlaring && !bBefore) ? 1 : 0;
		bBefore = bFlaring;
		iSince = bFlaring ? 0 : iSince + 1;
		iHigh = 0;
		iSeen = 0;
		for (y = 0; y < WOK_HEIGHT; y++)
		{
			for (x = 0; x < WOK_WIDTH; x++)
			{
				sColour = psFlame->cPicture.Get(x, y);
				if (sColour != COLOUR_CLEAR)
				{
					iSeen++;
					iHigh = Greater(iHigh, sFoot.y - y);
					iOver += ((abs(x - sFoot.x) < 7) && (abs(y - (sFoot.y - 5)) < 2)) ? 1 : 0;
					iWarm += ((iSince > 10) && (Get8BitRedColour(sColour) > Get8BitBlueColour(sColour))) ? 1 : 0;
				}
			}
		}
		iHighest = Greater(iHighest, iHigh);
		iLow += (iSince > 10) ? 1 : 0;
		iOut += (iSeen < 10) ? 1 : 0;
		if (iSince > 10)
		{
			AssertTrue(iHigh <= 8);
		}
	}
	AssertTrue((iFlares >= 8) && (iFlares <= 11));		//In 10 times as long as there is between them.
	AssertTrue((iHighest > 11) && (iHighest <= 14));	//A pan's height, and not a fire's.
	AssertTrue(iLow > 11000);
	AssertInt(0, iOver);
	AssertInt(0, iWarm);
	AssertTrue(iOut < 120);
	AssertFloat(1.0f, GetFlameStrength(FL_Drum, TEST_FLAME_OWN, 77), 3);
	AssertFloat(1.0f, GetFlameStrength(FL_Mouth, TEST_FLAME_OWN, 77), 3);
	cFlames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An arc is on the bench's painted one from each side that it's seen from.  It welds for some of the time and is out for some.  Its sparks
// only ever fall, from where it is to the floor, and there are none a while after it's gone out.
//
//////////////////////////////////////////////////////////////////////////
static void TestWeldSparks(CCity* pcCity, CPictureStore* pcStore)
{
	const uint8			auiTurns[] = {CS_North, CS_East, CS_West};
	const SPropFire*	psFire;
	SPropPicture*		psPicture;
	SFloat32Vec3		sFine;
	SInt32Vec2			sPlace;
	CColourPicture		cSparks;
	CColourPicture		cAgain;
	int32				aiArcs[WA_Max];
	int32				iSparks;
	int32				iLate;
	int32				iHigh;
	int32				iOut;		//Ticks since it was lit.
	int32				iFloor;
	int32				iArc;
	int32				i;
	int32				x;
	int32				y;

	AssertInt(1, GetFires(PR_WeldingBench, &psFire));
	AssertInt(FL_Weld, psFire->eKind);
	for (i = 0; i < 3; i++)
	{
		psPicture = pcStore->GetProp(pcStore->NumPatternPictures() + pcStore->GetPropPictures()->Find(PR_WeldingBench, auiTurns[i]));
		sFine = GetFirePlace(psFire, pcCity->GetGrid()->GetPropTable()->Get(PR_WeldingBench), auiTurns[i]);
		sPlace.Init((int32)((sFine.x - sFine.y) * 5.0f) - psPicture->sCorner.x, (int32)((sFine.x + sFine.y) * 2.5f - sFine.z * 6.0f) - psPicture->sCorner.y);
		iArc = 0;
		for (y = sPlace.y - 2; y <= sPlace.y + 2; y++)
		{
			for (x = sPlace.x - 2; x <= sPlace.x + 2; x++)
			{
				iArc += (Get8BitBlueColour(psPicture->cColours.Get(x, y)) >= 225) ? 1 : 0;
			}
		}
		AssertTrue(iArc >= 14);		//Of 25.
	}

	cSparks.Init(WELD_WIDTH, WELD_HEIGHT);
	cAgain.Init(WELD_WIDTH, WELD_HEIGHT);
	memset(aiArcs, 0, sizeof(aiArcs));
	iSparks = 0;
	iLate = 0;
	iHigh = 0;
	iFloor = 0;
	iOut = 0;
	for (i = 100; i < 2100; i++)
	{
		DrawWeldSparks(&cSparks, TEST_WELDER, (uint32)i);
		aiArcs[GetWeldArc(TEST_WELDER, (uint32)i)]++;
		iOut = (GetWeldArc(TEST_WELDER, (uint32)i) == WA_Out) ? iOut + 1 : 0;
		iSparks += (int32)cSparks.NumDrawn();
		iLate += (iOut > 20) ? (int32)cSparks.NumDrawn() : 0;
		for (x = 0; x < WELD_WIDTH; x++)
		{
			for (y = 0; y < WELD_OVER - 1; y++)
			{
				iHigh += ((cSparks.Get(x, y) != COLOUR_CLEAR) && (x != WELD_WIDTH / 2)) ? 1 : 0;		//But for what's round the arc.
			}
			for (y = WELD_HEIGHT - 12; y < WELD_HEIGHT; y++)
			{
				iFloor += (cSparks.Get(x, y) != COLOUR_CLEAR) ? 1 : 0;
			}
		}
	}
	AssertTrue((aiArcs[WA_Out] > 600) && (aiArcs[WA_Out] < 1500));
	AssertTrue((aiArcs[WA_Bright] > 200) && (aiArcs[WA_Lit] > 100));
	AssertTrue(iSparks > 5000);
	AssertInt(0, iLate);
	AssertInt(0, iHigh);
	AssertTrue(iFloor > 500);
	for (i = 0; i < 200; i++)
	{
		AssertInt(WA_Out, GetWeldArc(STANDING_NOBODY, (uint32)i));
	}

	DrawWeldSparks(&cAgain, TEST_WELDER, 2099);
	AssertInt(0, CountUnlike(&cSparks, &cAgain));
	cAgain.Kill();
	cSparks.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many of a prop's fires are seen, if it's put where a drum is.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountFiresOf(CCity* pcCity, Ptr<CCityArea> pArea, CAreaMovers* pcMovers, CCitySimulation* pcSimulation, SCityProp* psProp, SInt32Vec2 sCell, uint16 uiProp, uint8 uiTurn)
{
	SCityProp	sWas;
	uint32		uiOwn;
	int32		iFires;
	int32		i;

	sWas = *psProp;
	psProp->uiProp = uiProp;
	psProp->uiPlace = (uint8)(uiTurn << PROP_TURN_SHIFT);
	uiOwn = GetFireNumber(pcCity->GetGrid(), sCell.x, sCell.y, psProp);
	pArea->Show(sCell, 1);
	pcMovers->Find(pArea, pcSimulation, 0);
	iFires = 0;
	for (i = 0; i < 4; i++)
	{
		iFires += (pcMovers->GetProps()->GetFlames()->FindSeen((i == 0) ? uiOwn : MixNumber(uiOwn + (uint32)i)) != NULL) ? 1 : 0;
	}
	*psProp = sWas;
	return iFires;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSmallFires(void)
{
	const SPropFire*		psFires;
	CCity					cCity;
	CPictureStore			cStore;
	CAreaMovers				cMovers;
	Ptr<CCitySimulation>	pSimulation;
	Ptr<CCityArea>			pArea;
	SCityProp*				psProps;
	size					uiProps;
	bool					bFound;
	size					ui;
	int32					x;
	int32					y;
	uint8					uiTurn;

	AssertInt(0, GetFires(PR_Bin, &psFires));
	AssertInt(2, GetFires(PR_WokRange, &psFires));
	AssertTrue((psFires[0].uiProp == PR_WokRange) && (psFires[1].uiProp == PR_WokRange));

	cCity.Init();
	MakeCity(&cCity, 1, TEST_FLAME_CELLS, TEST_FLAME_CELLS, 40);
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), TEST_PICTURES);
	TestFurnaceMouth(&cCity, &cStore, CS_North);
	TestFurnaceMouth(&cCity, &cStore, CS_West);
	TestWokFlame();
	TestWeldSparks(&cCity, &cStore);

	cMovers.Init(cCity.GetGrid(), &cStore, NULL);
	gcObjects.DisableValidation();
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 8 * 60, 0);
	pArea = OTMalloc<CCityArea>(cCity.GetGrid(), &cStore, TEST_FLAME_WIDTH, TEST_FLAME_HEIGHT);
	bFound = false;
	for (y = 0; y < TEST_FLAME_CELLS; y++)
	{
		for (x = 0; (x < TEST_FLAME_CELLS) && !bFound; x++)
		{
			uiProps = cCity.GetGrid()->GetProps(x, y, &psProps);
			for (ui = 0; (ui < uiProps) && !bFound; ui++)
			{
				if ((psProps[ui].uiProp != PR_OilDrum) || (psProps[ui].uiLevel != cCity.GetGrid()->GetGroundLevel(x, y)))
				{
					continue;
				}
				bFound = true;
				for (uiTurn = 0; uiTurn < PATTERN_TURNS; uiTurn++)
				{
					AssertInt(0, CountFiresOf(&cCity, pArea, &cMovers, &pSimulation, &psProps[ui], SInt32Vec2(x, y), PR_WokRange, uiTurn));		//Nobody's at it.
					AssertInt(((uiTurn == CS_North) || (uiTurn == CS_West)) ? 1 : 0, CountFiresOf(&cCity, pArea, &cMovers, &pSimulation, &psProps[ui], SInt32Vec2(x, y), PR_Furnace, uiTurn));
				}
			}
		}
	}
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	AssertTrue(bFound);
	pArea = NULL;
	pSimulation = NULL;
	cMovers.Kill();
	cStore.Kill();
	cCity.Kill();
}


//How a flame looked over many ticks.
struct STestFlameLook
{
	float32	fHigh;			//Its top in the mean, in pixels over what it burns in,
	float32	fAside;			//how far to the right the middle of what's high in it is, and
	float32	fSmokeAside;	//that of its smoke.
	float32	fPixels;
	float32	fSmoke;
	int32	iOut;			//Ticks in which hardly any of it was seen,
	int32	iCut;			//in which it reached a side of its field, and
	int32	iBad;			//places in which heat or smoke was no number that it can be.
	int32	iSparks;		//Seen outside its field.
};


//////////////////////////////////////////////////////////////////////////
//
// In a wind of so many pixels a second aside, for a few flames.
//
//////////////////////////////////////////////////////////////////////////
static void LookAtFlame(STestFlameLook* psLook, float32 fWind)
{
	CLiveFlames		cFlames;
	SLiveFlame*		psFlame;
	CFlameField*	pcField;
	int32			iFoot;
	int32			iPixels;
	int32			iHigh;
	int32			iHighPixels;
	int32			iAside;
	int32			iEdge;
	int32			iTicks;
	int32			i;
	int32			iTick;
	int32			x;
	int32			y;

	memset(psLook, 0, sizeof(STestFlameLook));
	cFlames.Init();
	iHighPixels = 0;
	iAside = 0;
	iTicks = 0;
	for (i = 0; i < 6; i++)
	{
		for (iTick = 0; iTick < 300; iTick++)
		{
			psFlame = cFlames.Get(TEST_FLAME_OWN + i, iTick, SFloat32Vec2(fWind, -0.3f * fabsf(fWind)));
			pcField = &psFlame->cField;
			iFoot = pcField->GetFoot();
			iPixels = 0;
			iHigh = 0;
			iEdge = 0;
			for (y = 0; y < FLAME_FIELD_HEIGHT; y++)
			{
				for (x = 0; x < FLAME_FIELD_WIDTH; x++)
				{
					psLook->iBad += ((pcField->GetSmoke(x, y) >= 0.0f) && (pcField->GetSmoke(x, y) < 20000.0f) && (pcField->GetHeat(x, y) >= 0.0f) && (pcField->GetHeat(x, y) < 1.2f)) ? 0 : 1;
					psLook->fSmoke += pcField->GetSmoke(x, y);
					psLook->fSmokeAside += pcField->GetSmoke(x, y) * (x + 0.5f - iFoot);
					if (pcField->GetHeat(x, y) > 0.1f)
					{
						iPixels++;
						iHigh = y;
						iEdge += ((x == 0) || (x == FLAME_FIELD_WIDTH - 1)) ? 1 : 0;
						iHighPixels += (y >= 12) ? 1 : 0;
						iAside += (y >= 12) ? x - iFoot : 0;
					}
				}
			}
			for (x = 0; x < FLAME_SPARKS; x++)
			{
				psLook->iSparks += ((pcField->GetSpark(x)->fLeft > 0.0f) && ((pcField->GetSpark(x)->x + iFoot < 0.0f) || (pcField->GetSpark(x)->x + iFoot >= FLAME_FIELD_WIDTH))) ? 1 : 0;
			}
			psLook->fHigh += iHigh;
			psLook->fPixels += iPixels;
			psLook->iOut += (iPixels < 40) ? 1 : 0;
			psLook->iCut += (iEdge > 1) ? 1 : 0;
			iTicks++;
		}
	}
	psLook->fHigh /= iTicks;
	psLook->fPixels /= iTicks;
	psLook->fAside = (float32)iAside / Greater(1, iHighPixels);
	psLook->fSmokeAside /= psLook->fSmoke;
	cFlames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// It leans the way that the wind goes, and its smoke with it: more the stronger that is.  It stays lit, and is never cut off.
//
//////////////////////////////////////////////////////////////////////////
void TestFlameLeans(void)
{
	STestFlameLook	sStill;
	STestFlameLook	sBreeze;
	STestFlameLook	sGust;
	STestFlameLook	sBack;

	LookAtFlame(&sStill, 0.0f);
	LookAtFlame(&sBreeze, 23.0f);
	LookAtFlame(&sGust, 160.0f);
	LookAtFlame(&sBack, -23.0f);

	AssertInt(0, sStill.iBad + sBreeze.iBad + sGust.iBad + sBack.iBad);
	AssertInt(0, sStill.iOut + sBreeze.iOut + sGust.iOut + sBack.iOut);
	AssertTrue(sStill.iCut + sBreeze.iCut + sGust.iCut + sBack.iCut < 24);		//Of 7200.

	AssertTrue(fabsf(sStill.fAside) < 2.5f);
	AssertTrue(sBreeze.fAside > 4.0f);
	AssertTrue(sBack.fAside < -4.0f);
	AssertTrue(sGust.fAside > sBreeze.fAside + 2.0f);
	AssertTrue(sBreeze.fSmokeAside > sStill.fSmokeAside + 4.0f);
	AssertTrue(sBack.fSmokeAside < sStill.fSmokeAside - 4.0f);

	//As it was before there was wind.
	AssertTrue((sStill.fHigh > 22.0f) && (sStill.fHigh < 31.0f));
	AssertTrue((sStill.fPixels > 200.0f) && (sStill.fPixels < 300.0f));
	AssertTrue(sGust.fHigh > 12.0f);		//It isn't blown flat.
	AssertTrue(sGust.fPixels * 2.0f > sStill.fPixels);
	AssertTrue(sStill.iSparks * 5 < sGust.iSparks);
	AssertTrue(sGust.iSparks > 20);
}


//////////////////////////////////////////////////////////////////////////
//
// When the wind turns round the field moves the other way, and what burns stays in the middle of the picture.
//
//////////////////////////////////////////////////////////////////////////
void TestFlameWindTurns(void)
{
	CLiveFlames		cFlames;
	SLiveFlame*		psFlame;
	int32			iFoot;
	int32			iMost;
	int32			iLow;
	int32			iTick;
	int32			x;

	cFlames.Init();
	psFlame = cFlames.Get(TEST_FLAME_OWN, 0, SFloat32Vec2(120.0f, 0.0f));
	AssertTrue(psFlame->cField.GetFoot() < FLAME_FIELD_WIDTH / 2 - 8);
	iFoot = psFlame->cField.GetFoot();
	iMost = 0;
	iLow = 0;
	for (iTick = 1; iTick < 100; iTick++)
	{
		psFlame = cFlames.Get(TEST_FLAME_OWN, iTick, SFloat32Vec2(-120.0f, 0.0f));
		iMost = Greater(iMost, abs(psFlame->cField.GetFoot() - iFoot));
		iFoot = psFlame->cField.GetFoot();
		for (x = -5; x < 5; x++)
		{
			iLow += (psFlame->cPicture.Get(LIVE_FLAME_WIDTH / 2 + x, LIVE_FLAME_OVER + FLAME_FIELD_HEIGHT - 1) != COLOUR_CLEAR) ? 1 : 0;
		}
	}
	AssertTrue(iFoot > FLAME_FIELD_WIDTH / 2 + 8);
	AssertTrue(iMost <= 2);
	AssertTrue(iLow > 99 * 9);
	cFlames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestLiveFlames(void)
{
	BeginTests();

	ObjectsInit();
	TestFlameFieldBurns();
	TestFlameLeans();
	TestFlameWindTurns();
	TestLiveFlamesGoOn();
	TestLiveFlamesRoom();
	TestLiveFlamesInArea();
	TestFireDrums();
	TestSmallFires();
	ObjectsKill(false);

	TestStatistics();
}

