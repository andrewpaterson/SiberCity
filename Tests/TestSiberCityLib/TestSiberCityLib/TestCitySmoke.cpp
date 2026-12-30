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
#include "SiberCityLib/AreaMovers.h"
#include "SiberCityLib/CityFires.h"
#include "SiberCityLib/CitySmoke.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_SMOKE_CELLS	192
#define TEST_SMOKE_WIDTH	640
#define TEST_SMOKE_HEIGHT	400
#define TEST_SMOKE_TICK		50		//Milliseconds.
#define TEST_SMOKE_TICKS	240
#define TEST_SMOKE_LAST		((TEST_SMOKE_TICKS - 1) * TEST_SMOKE_TICK)


//////////////////////////////////////////////////////////////////////////
//
// The source of that kind that has the most of them round it.
//
//////////////////////////////////////////////////////////////////////////
static SSmokeSource* FindSmoky(CCitySmoke* pcSmoke, uint8 uiKind)
{
	SSmokeSource*	psSource;
	SSmokeSource*	psOther;
	SSmokeSource*	psMost;
	size			ui;
	size			uj;
	int32			iNear;
	int32			iMost;

	iMost = 0;
	psMost = NULL;
	for (ui = 0; ui < pcSmoke->NumSources(); ui++)
	{
		psSource = pcSmoke->GetSource(ui);
		iNear = 0;
		for (uj = 0; (psSource->uiKind == uiKind) && (uj < pcSmoke->NumSources()); uj++)
		{
			psOther = pcSmoke->GetSource(uj);
			iNear += ((psOther->uiKind == uiKind) && (abs(psOther->uiX - psSource->uiX) + abs(psOther->uiY - psSource->uiY) < 10)) ? 1 : 0;
		}
		if (iNear > iMost)
		{
			iMost = iNear;
			psMost = psSource;
		}
	}
	AssertTrue(iMost > 0);
	return psMost;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static float32 GetSmokeFar(SFloat32Vec3 sFrom, SFloat32Vec3 sTo)
{
	return sqrtf((sTo.x - sFrom.x) * (sTo.x - sFrom.x) + (sTo.y - sFrom.y) * (sTo.y - sFrom.y) + (sTo.z - sFrom.z) * (sTo.z - sFrom.z));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a place is lower than the top of a building that it's in.  Its top is in whole levels, though its roof may be lower.
//
//////////////////////////////////////////////////////////////////////////
static bool IsInBuilding(CCityAir* pcAir, CCityGrid* pcGrid, SFloat32Vec3 sPlace)
{
	int32	x;
	int32	y;
	int32	iLevel;

	x = (int32)(sPlace.x / CELL_METRES);
	y = (int32)(sPlace.y / CELL_METRES);
	if (!pcGrid->IsInside(x, y) || (sPlace.z >= (pcGrid->GetBase(x, y) + pcGrid->GetLevels(x, y) * PATTERN_SIZE) * FINE_CELL_METRES - 0.01f))
	{
		return false;
	}
	for (iLevel = pcGrid->GetGroundLevel(x, y) + 1; (iLevel < pcGrid->GetLevels(x, y)) && pcAir->GetCityWind()->IsStreet(x, y); iLevel++)
	{
		if (pcGrid->GetPattern(x, y, iLevel).uiPattern != PATTERN_AIR)
		{
			return sPlace.z > (pcGrid->GetBase(x, y) + iLevel * PATTERN_SIZE) * FINE_CELL_METRES + 0.01f;		//It's over a street.
		}
	}
	return !pcAir->GetCityWind()->IsStreet(x, y);
}


//////////////////////////////////////////////////////////////////////////
//
// Puffs only go up, mostly go the way that the wind does, never jump, and never go into a building.
//
//////////////////////////////////////////////////////////////////////////
static void CheckSmokeMoves(CCitySmoke* pcSmoke, CCityAir* pcAir, CCityArea* pcArea, CCitySimulation* pcSimulation, CCityGrid* pcGrid)
{
	CArrayTemplate<SSmokePlume>	asWere;
	SSmokePlume*				psPlume;
	SSmokePlume*				psWas;
	SSmokePuff*					psPuff;
	SSmokePuff*					psBefore;
	SSmokeSource*				psSource;
	SFloat32Vec2				sWind;
	size						ui;
	float32						fMost;
	int32						iPuffs;
	int32						iDown;
	int32						iOld;
	int32						iAlong;
	int32						iInside;
	int32						iLater;
	int32						iOlder;
	int32						i;

	fMost = 0.0f;
	iPuffs = 0;
	iDown = 0;
	iOld = 0;
	iAlong = 0;
	iInside = 0;
	asWere.Init();
	for (i = 0; i < TEST_SMOKE_TICKS; i++)
	{
		asWere.ReInit();
		for (ui = 0; ui < pcSmoke->NumPlumes(); ui++)
		{
			asWere.Add(pcSmoke->GetPlume(ui));
		}
		pcSimulation->Tick();
		pcAir->MoveTo(i * TEST_SMOKE_TICK, pcArea->GetMiddle(), pcSimulation->GetTraffic());
		pcSmoke->Find(pcArea, pcAir, i * TEST_SMOKE_TICK, NULL);
		sWind = GetOpenWind(0.0f, 0.0f, i * TEST_SMOKE_TICK);
		AssertTrue((i == 0) || (asWere.NumElements() == pcSmoke->NumPlumes()));
		for (ui = 0; ui < pcSmoke->NumPlumes(); ui++)
		{
			psPlume = pcSmoke->GetPlume(ui);
			psSource = pcSmoke->GetSource(psPlume->uiSource);
			for (iOlder = 0; (psPuff = pcSmoke->GetPuff(psPlume, iOlder)) != NULL; iOlder++)
			{
				iPuffs++;
				iDown += (psPuff->sPlace.z < psSource->sPlace.z) ? 1 : 0;
				if (psPuff->iAge > 2000)
				{
					iOld++;
					iAlong += ((psPuff->sPlace.x - psSource->sPlace.x) * sWind.x + (psPuff->sPlace.y - psSource->sPlace.y) * sWind.y > 0.0f) ? 1 : 0;
				}
				iInside += (!IsInBuilding(pcAir, pcGrid, psSource->sPlace) && IsInBuilding(pcAir, pcGrid, psPuff->sPlace)) ? 1 : 0;
				if (i > 0)
				{
					psWas = asWere.Get(ui);
					iLater = (int32)(psPlume->iNewest - psWas->iNewest);
					psBefore = (iOlder >= iLater) ? pcSmoke->GetPuff(psWas, iOlder - iLater) : NULL;
					fMost = (psBefore != NULL) ? fmaxf(fMost, GetSmokeFar(psBefore->sPlace, psPuff->sPlace)) : fMost;
				}
			}
		}
	}
	asWere.Kill();
	gcLogger.Info2(IntToString((int32)pcSmoke->NumPlumes()), " plumes: of ", IntToString(iPuffs), " puffs ", IntToString(iInside), " were in buildings, and of ", IntToString(iOld), " old ones ", IntToString(iAlong), " went with the wind; the furthest in a tick was ", IntToString((int32)(fMost * 1000.0f)), " mm", NULL);
	AssertTrue(iPuffs > TEST_SMOKE_TICKS * 50);
	AssertInt(0, iDown);
	AssertTrue(iInside * 1000 < iPuffs);		//One may clip a corner.
	AssertTrue(iAlong * 10 > iOld * 7);		//Streets and yards have air that goes other ways.
	AssertTrue(fMost > 0.05f);
	AssertTrue(fMost < 1.0f);				//At 20 metres a second.
}


//////////////////////////////////////////////////////////////////////////
//
// Smoke that has just come to be seen is about where it would be if it had been seen all along.
//
//////////////////////////////////////////////////////////////////////////
static void CheckSmokeFromNothing(CCitySmoke* pcSmoke, CCityAir* pcAir, CCityArea* pcArea, CCityGrid* pcGrid)
{
	CCitySmoke		cNew;
	SSmokePuff*		psKept;
	SSmokePuff*		psNew;
	size			ui;
	float32			fFar;
	int32			iPuffs;
	int32			iUnlike;
	int32			iOlder;

	cNew.Init(pcGrid, true);
	cNew.Find(pcArea, pcAir, TEST_SMOKE_LAST, NULL);
	AssertInt((int32)pcSmoke->NumPlumes(), (int32)cNew.NumPlumes());
	fFar = 0.0f;
	iPuffs = 0;
	iUnlike = 0;
	for (ui = 0; ui < cNew.NumPlumes(); ui++)
	{
		iUnlike += (pcSmoke->GetPlume(ui)->uiSource != cNew.GetPlume(ui)->uiSource) ? 1 : 0;
		for (iOlder = 0; (psNew = cNew.GetPuff(cNew.GetPlume(ui), iOlder)) != NULL; iOlder++)
		{
			psKept = pcSmoke->GetPuff(pcSmoke->GetPlume(ui), iOlder);
			iUnlike += ((psKept->uiOwn != psNew->uiOwn) || (psKept->iAge != psNew->iAge)) ? 1 : 0;
			fFar += GetSmokeFar(psKept->sPlace, psNew->sPlace);
			iPuffs++;
		}
	}
	cNew.Kill();
	gcLogger.Info2("Worked out from nothing, ", IntToString(iPuffs), " puffs are ", IntToString((int32)(fFar * 1000.0f / iPuffs)), " mm away in the mean", NULL);
	AssertInt(0, iUnlike);
	AssertTrue(iPuffs > 50);
	AssertTrue(fFar / iPuffs < 2.1f);		//Most of it is that only the last moment of the street's air is known, and a flame leans by it as well.
}


//////////////////////////////////////////////////////////////////////////
//
// It's the same drawn by many threads as by one, stays where it is while no time goes by, is behind what's nearer, and leaves
// nothing behind it.
//
//////////////////////////////////////////////////////////////////////////
static void CheckSmokeDrawn(CCitySmoke* pcSmoke, CCityAir* pcAir, CCityArea* pcOne, CCityArea* pcMany)
{
	CArrayTemplate<uint32>	auiPlain;
	CArrayTemplate<uint32>	auiSmoke;
	SAreaRows				sRows;
	int32*					piDepths;
	size					uiPixels;
	size					ui;

	pcOne->Draw();
	KeepColours(pcOne->GetImage(), &auiPlain);
	pcOne->Draw(pcSmoke);
	pcMany->Draw(pcSmoke);
	KeepColours(pcOne->GetImage(), &auiSmoke);
	AssertInt(0, CountChangedColours(pcMany->GetImage(), &auiSmoke));
	AssertTrue(CountChangedColours(pcOne->GetImage(), &auiPlain) > 1000);

	pcSmoke->Find(pcOne, pcAir, TEST_SMOKE_LAST, NULL);
	pcOne->Draw(pcSmoke);
	AssertInt(0, CountChangedColours(pcOne->GetImage(), &auiSmoke));
	auiSmoke.Kill();

	pcOne->Draw();
	AssertInt(0, CountChangedColours(pcOne->GetImage(), &auiPlain));

	uiPixels = (size)pcOne->GetWidth() * pcOne->GetHeight();
	piDepths = pcOne->GetDepths()->GetRow(0);
	for (ui = 0; ui < uiPixels; ui++)
	{
		piDepths[ui] = 2 * TEST_SMOKE_CELLS * PATTERN_SIZE * DEPTH_UNITS;
	}
	sRows.puiColours = (uint32*)pcOne->GetImage()->GetData();
	sRows.piDepths = piDepths;
	sRows.piMoved = NULL;
	sRows.iWidth = pcOne->GetWidth();
	sRows.iTop = 0;
	sRows.iEnd = pcOne->GetHeight();
	sRows.bBlueFirst = false;
	pcSmoke->DrawRows(&sRows, pcOne->GetGlow());
	AssertInt(0, CountChangedColours(pcOne->GetImage(), &auiPlain));
	auiPlain.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A chimney that's cut off has none.
//
//////////////////////////////////////////////////////////////////////////
static void CheckSmokeCut(CCitySmoke* pcSmoke, CCityAir* pcAir, CCityArea* pcArea, SInt32Vec2 sMiddle)
{
	SSmokeSource*	psSource;
	size			ui;
	int32			iShown;
	int32			iAll;

	for (iAll = 0; iAll < 2; iAll++)
	{
		pcArea->Show(sMiddle, (iAll == 1) ? CITY_AREA_ALL_LEVELS : 1);
		pcSmoke->Find(pcArea, pcAir, TEST_SMOKE_LAST, NULL);
		iShown = 0;
		for (ui = 0; ui < pcSmoke->NumPlumes(); ui++)
		{
			psSource = pcSmoke->GetSource(pcSmoke->GetPlume(ui)->uiSource);
			iShown += ((psSource->uiKind == SO_White) && (psSource->uiX == sMiddle.x) && (psSource->uiY == sMiddle.y)) ? 1 : 0;
		}
		AssertInt(iAll, iShown);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCitySmokeOverArea(void)
{
	CCityMaker				cMaker;
	CPictureStore			cStore;
	CCityThreads			cThreads;
	Ptr<CCitySimulation>	pSimulation;
	Ptr<CCityArea>			pOne;
	Ptr<CCityArea>			pMany;
	CCityAir				cAir;
	CCitySmoke				cSmoke;
	SSmokeSource*			psSource;
	SInt32Vec2				sMiddle;
	SInt32Vec2				sOffset;		//It's in the middle of the picture, however high it is.
	int32					iKind;

	cMaker.Init();
	cMaker.Make(1, TEST_SMOKE_CELLS, TEST_SMOKE_CELLS, 40);
	cStore.Init(&cMaker.mcGrid, &cMaker.mcPictures, NULL);
	cThreads.Init(4);
	gcObjects.DisableValidation();
	pSimulation = OPMalloc<CCitySimulation>(&cMaker, 8 * 60, 600);
	pOne = OTMalloc<CCityArea>(&cMaker.mcGrid, &cStore, TEST_SMOKE_WIDTH, TEST_SMOKE_HEIGHT);
	pMany = OTMalloc<CCityArea>(&cMaker.mcGrid, &cStore, TEST_SMOKE_WIDTH, TEST_SMOKE_HEIGHT, &cThreads);
	for (iKind = 0; iKind < SO_Wisp; iKind++)		//All that are out of doors.
	{
		cAir.Init(&cMaker.mcGrid);
		cSmoke.Init(&cMaker.mcGrid, true);
		psSource = FindSmoky(&cSmoke, (uint8)iKind);
		sMiddle.Init(psSource->uiX, psSource->uiY);
		sOffset.Init(0, -((int32)(psSource->sPlace.z / FINE_CELL_METRES) - cMaker.mcGrid.GetGroundHeight(sMiddle.x, sMiddle.y)) * FINE_HEIGHT);
		pOne->Show(sMiddle, CITY_AREA_ALL_LEVELS, sOffset);
		pMany->Show(sMiddle, CITY_AREA_ALL_LEVELS, sOffset);
		CheckSmokeMoves(&cSmoke, &cAir, &pOne, &pSimulation, &cMaker.mcGrid);
		CheckSmokeFromNothing(&cSmoke, &cAir, &pOne, &cMaker.mcGrid);
		CheckSmokeDrawn(&cSmoke, &cAir, &pOne, &pMany);
		if (iKind == SO_White)
		{
			CheckSmokeCut(&cSmoke, &cAir, &pOne, sMiddle);
		}
		cSmoke.Kill();
		cAir.Kill();
	}
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	pMany = NULL;
	pOne = NULL;
	pSimulation = NULL;
	cThreads.Kill();
	cStore.Kill();
	cMaker.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Most vents steam a little and a few a lot, and each comes and goes.  Chimneys are all of a size.
//
//////////////////////////////////////////////////////////////////////////
void TestCitySmokeVaries(void)
{
	CCityMaker		cMaker;
	CCitySmoke		cSmoke;
	SSmokeSource*	psSource;
	size			ui;
	float32			fSmallest;
	float32			fLargest;
	int32			iSteam;
	int32			iSmall;
	int32			iUnlike;

	cMaker.Init();
	cMaker.Make(1, TEST_SMOKE_CELLS, TEST_SMOKE_CELLS, 40);
	cSmoke.Init(&cMaker.mcGrid);
	fSmallest = 10.0f;
	fLargest = 0.0f;
	iSteam = 0;
	iSmall = 0;
	iUnlike = 0;
	for (ui = 0; ui < cSmoke.NumSources(); ui++)
	{
		psSource = cSmoke.GetSource(ui);
		if (psSource->uiKind == SO_Steam)
		{
			iSteam++;
			iSmall += (psSource->fSize < 0.7f) ? 1 : 0;
			fSmallest = fminf(fSmallest, psSource->fSize);
			fLargest = fmaxf(fLargest, psSource->fSize);
		}
		else if (psSource->uiKind == SO_White)
		{
			iUnlike += ((psSource->fSize != 1.0f) || (psSource->fRises != 1.0f) || (psSource->fThick != 1.0f) || (psSource->fLasts != 1.0f)) ? 1 : 0;
		}
	}
	AssertTrue(iSteam > 30);
	AssertTrue(iSmall * 10 > iSteam * 5);
	AssertTrue(iSmall < iSteam);
	AssertTrue(fLargest > 3.0f * fSmallest);
	AssertInt(0, iUnlike);
	cSmoke.Kill();
	cMaker.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every drum that burns smokes, from over its own mouth, and no other does.  Those by shacks burn wood.
//
//////////////////////////////////////////////////////////////////////////
void TestCitySmokeOfFires(void)
{
	CCityMaker		cMaker;
	CCitySmoke		cSmoke;
	CCitySmoke		cGrey;
	SCityProp*		psProps;
	SCityProp*		psNear;
	SSmokeSource*	psSource;
	SInt32Vec3		sPlace;
	ECityFire		eFire;
	size			uiProps;
	size			uiNear;
	size			ui;
	size			uj;
	int32			aiFires[SO_Max] = {};
	int32			aiSources[SO_Max] = {};
	int32			iByShack;
	int32			iFound;
	int32			x;
	int32			y;

	cMaker.Init();
	cMaker.Make(1, 2 * TEST_SMOKE_CELLS, 2 * TEST_SMOKE_CELLS, 40);
	cSmoke.Init(&cMaker.mcGrid, true);
	cGrey.Init(&cMaker.mcGrid);
	iByShack = 0;
	for (y = 0; y < 2 * TEST_SMOKE_CELLS; y++)
	{
		for (x = 0; x < 2 * TEST_SMOKE_CELLS; x++)
		{
			uiProps = cMaker.mcGrid.GetProps(x, y, &psProps);
			for (ui = 0; ui < uiProps; ui++)
			{
				eFire = GetFire(&cMaker.mcGrid, x, y, &psProps[ui]);
				if (eFire == CF_None)
				{
					continue;
				}
				AssertTrue(psProps[ui].uiProp == PR_OilDrum);
				aiFires[(eFire == CF_Wood) ? SO_Wood : SO_Oil]++;
				sPlace = cMaker.mcGrid.GetPropPlace(x, y, &psProps[ui]);
				iFound = 0;
				for (uj = 0; uj < cSmoke.NumSources(); uj++)
				{
					psSource = cSmoke.GetSource(uj);
					iFound += ((psSource->uiX == x) && (psSource->uiY == y) && (psSource->uiLevel == psProps[ui].uiLevel) && (psSource->uiKind == ((eFire == CF_Wood) ? SO_Wood : SO_Oil)) &&
						(psSource->sPlace.z > sPlace.z * FINE_CELL_METRES + 0.3f) && (psSource->sPlace.z < sPlace.z * FINE_CELL_METRES + 2.5f)) ? 1 : 0;
				}
				AssertInt(1, iFound);
				psNear = NULL;
				uiNear = cMaker.mcGrid.IsInside(x - 1, y - 1) ? cMaker.mcGrid.GetProps(x - 1, y - 1, &psNear) : 0;
				for (; uiNear > 0; uiNear--, psNear++)
				{
					if ((psNear->uiProp == PR_TarpShelter) && (psNear->uiLevel == psProps[ui].uiLevel))
					{
						AssertTrue(eFire == CF_Wood);
						iByShack++;
					}
				}
			}
		}
	}
	for (ui = 0; ui < cSmoke.NumSources(); ui++)
	{
		aiSources[cSmoke.GetSource(ui)->uiKind]++;
		for (uj = 0; (cSmoke.GetSource(ui)->uiKind == SO_Wood) && (uj < ui); uj++)
		{
			AssertFalse((cSmoke.GetSource(uj)->uiKind == SO_Wood) && (cSmoke.GetSource(uj)->uiFire == cSmoke.GetSource(ui)->uiFire));		//Each finds its own flame.
		}
	}
	gcLogger.Info2(IntToString(aiFires[SO_Wood]), " fires of wood, ", IntToString(iByShack), " of them seen by a shelter, and ", IntToString(aiFires[SO_Oil]), " of oil", NULL);
	AssertInt(aiFires[SO_Wood], aiSources[SO_Wood]);
	AssertInt(aiFires[SO_Oil], aiSources[SO_Oil]);
	AssertTrue(aiFires[SO_Wood] > aiFires[SO_Oil]);
	AssertTrue(aiFires[SO_Oil] > 5);
	AssertTrue(iByShack > 0);
	AssertInt((int32)cSmoke.NumSources(), (int32)cGrey.NumSources());
	iFound = 0;
	for (ui = 0; ui < cGrey.NumSources(); ui++)
	{
		iFound += (cGrey.GetSource(ui)->uiKind == SO_Wood) ? 1 : 0;
		AssertTrue(cGrey.GetSource(ui)->uiKind != SO_Oil);
	}
	AssertInt(aiFires[SO_Wood] + aiFires[SO_Oil], iFound);
	cGrey.Kill();
	cSmoke.Kill();
	cMaker.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the pixels in a flame's own air aren't as they were: those that are flame, and those that aren't.
//
//////////////////////////////////////////////////////////////////////////
static void CountInFlame(CCityArea* pcArea, CArrayTemplate<uint32>* pauiWithout, CArrayTemplate<uint32>* pauiWith, CLiveFlames* pcFlames, SSmokeSource* psSource, int32* piOver, int32* piRound)
{
	SFlameSeen*	psSeen;
	size		uiPixel;
	int32		x;
	int32		y;

	*piOver = 0;
	*piRound = 0;
	psSeen = pcFlames->FindSeen(psSource->uiFire);
	AssertNotNull(psSeen);
	for (y = Greater(0, psSeen->sCorner.y); y < Lesser(pcArea->GetHeight(), psSeen->sCorner.y + FLAME_FIELD_HEIGHT); y++)
	{
		for (x = Greater(0, psSeen->sCorner.x); x < Lesser(pcArea->GetWidth(), psSeen->sCorner.x + FLAME_FIELD_WIDTH); x++)
		{
			uiPixel = (size)y * pcArea->GetWidth() + x;
			if (*pauiWith->Get(uiPixel) != *pauiWithout->Get(uiPixel))
			{
				((psSeen->psFlame->cPicture.Get(x - psSeen->sPicture.x, y - psSeen->sPicture.y) == COLOUR_CLEAR) ? *piRound : *piOver)++;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Smoke that begins in its flame's air is round the flame and hardly over it, and is the same drawn by many threads.
//
//////////////////////////////////////////////////////////////////////////
void TestCitySmokeFromFlame(void)
{
	CCityMaker				cMaker;
	CPictureStore			cStore;
	CCityThreads			cThreads;
	Ptr<CCitySimulation>	pSimulation;
	Ptr<CCityArea>			pOne;
	Ptr<CCityArea>			pMany;
	CAreaMovers				cMovers;
	CCityAir				cAir;
	CCitySmoke				cSmoke;
	CCitySmoke				cPuffs;
	SSmokeSource*			psSource;
	CArrayTemplate<uint32>	auiWithout;
	CArrayTemplate<uint32>	auiSmoke;
	int32					iOver;
	int32					iRound;
	int32					iAllOver;
	int32					iAllRound;
	int32					iPuffsOver;
	int32					iPuffsRound;
	int32					iKind;
	int32					i;

	cMaker.Init();
	cMaker.Make(1, TEST_SMOKE_CELLS, TEST_SMOKE_CELLS, 40);
	cStore.Init(&cMaker.mcGrid, &cMaker.mcPictures, NULL);
	cThreads.Init(4);
	gcObjects.DisableValidation();
	pSimulation = OPMalloc<CCitySimulation>(&cMaker, 8 * 60, 0);
	pOne = OTMalloc<CCityArea>(&cMaker.mcGrid, &cStore, TEST_SMOKE_WIDTH, TEST_SMOKE_HEIGHT);
	pMany = OTMalloc<CCityArea>(&cMaker.mcGrid, &cStore, TEST_SMOKE_WIDTH, TEST_SMOKE_HEIGHT, &cThreads);
	cMovers.Init(&cMaker.mcGrid, &cStore, NULL);
	for (iKind = SO_Wood; iKind <= SO_Oil; iKind++)
	{
		cAir.Init(&cMaker.mcGrid);
		cSmoke.Init(&cMaker.mcGrid, true);
		cPuffs.Init(&cMaker.mcGrid, true);
		psSource = FindSmoky(&cSmoke, (uint8)iKind);
		pOne->Show(SInt32Vec2(psSource->uiX, psSource->uiY), psSource->uiLevel + 1);
		pMany->Show(SInt32Vec2(psSource->uiX, psSource->uiY), psSource->uiLevel + 1);
		iAllOver = 0;
		iAllRound = 0;
		iPuffsOver = 0;
		iPuffsRound = 0;
		for (i = 0; i < TEST_SMOKE_TICKS; i++)
		{
			cAir.MoveTo(i * TEST_SMOKE_TICK, pOne->GetMiddle(), pSimulation->GetTraffic());
			cMovers.Find(pOne, &pSimulation, i, &cAir, i * TEST_SMOKE_TICK);
			cSmoke.Find(&pOne, &cAir, i * TEST_SMOKE_TICK, &cMovers, cMovers.GetFlames());
			cPuffs.Find(&pOne, &cAir, i * TEST_SMOKE_TICK, &cMovers);
			if (i % 20 != 19)
			{
				continue;
			}
			pOne->Draw(&cMovers);
			KeepColours(pOne->GetImage(), &auiWithout);
			pOne->Draw(&cSmoke);
			KeepColours(pOne->GetImage(), &auiSmoke);
			CountInFlame(&pOne, &auiWithout, &auiSmoke, cMovers.GetFlames(), psSource, &iOver, &iRound);
			iAllOver += iOver;
			iAllRound += iRound;
			pMany->Draw(&cSmoke);
			AssertInt(0, CountChangedColours(pMany->GetImage(), &auiSmoke));
			cMovers.Find(pOne, &pSimulation, i, &cAir, i * TEST_SMOKE_TICK);		//No time has gone by.
			cSmoke.Find(&pOne, &cAir, i * TEST_SMOKE_TICK, &cMovers, cMovers.GetFlames());
			pOne->Draw(&cSmoke);
			AssertInt(0, CountChangedColours(pOne->GetImage(), &auiSmoke));
			auiSmoke.Kill();
			pOne->Draw(&cPuffs);
			KeepColours(pOne->GetImage(), &auiSmoke);
			CountInFlame(&pOne, &auiWithout, &auiSmoke, cMovers.GetFlames(), psSource, &iOver, &iRound);
			iPuffsOver += iOver;
			iPuffsRound += iRound;
			auiSmoke.Kill();
			auiWithout.Kill();
		}
		gcLogger.Info2("Smoke is over ", IntToString(iAllOver), " pixels of a flame and ", IntToString(iAllRound), " round it, and puffs by themselves over ", IntToString(iPuffsOver), " and ", IntToString(iPuffsRound), NULL);
		AssertTrue(iAllRound > 12 * 300);
		AssertTrue(iAllOver * 3 < iPuffsOver);
		cPuffs.Kill();
		cSmoke.Kill();
		cAir.Kill();
	}
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	cMovers.Kill();
	pMany = NULL;
	pOne = NULL;
	pSimulation = NULL;
	cThreads.Kill();
	cStore.Kill();
	cMaker.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCitySmokeKinds(void)
{
	const SSmokeKind*	psKind;
	int32				i;

	for (i = 0; i < SO_Max; i++)
	{
		psKind = GetSmokeKind((uint8)i);
		AssertTrue(psKind->iLife / psKind->iEvery <= SMOKE_PUFFS);
		AssertTrue(psKind->iLife < (WIND_KEPT - 1) * WIND_STEP);		//The wind still knows what it was when the oldest left.
		AssertTrue((psKind->iTone >= 0) && (psKind->iTone + psKind->iTonesApart < SMOKE_TONES));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCitySmoke(void)
{
	BeginTests();

	ObjectsInit();
	TestCitySmokeKinds();
	TestCitySmokeVaries();
	TestCitySmokeOfFires();
	TestCitySmokeOverArea();
	TestCitySmokeFromFlame();
	ObjectsKill(false);

	TestStatistics();
}

