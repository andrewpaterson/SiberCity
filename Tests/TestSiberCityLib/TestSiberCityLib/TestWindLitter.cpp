/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2027 Andrew Paterson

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
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "SiberCityLib/AreaMovers.h"
#include "SiberCityLib/CityAir.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CitySimulation.h"
#include "TestCityHelpers.h"


#define LITTER_TOWN		192
#define LITTER_PEOPLE	1000
#define LITTER_TICKS	250
#define LITTER_TICK		50		//Milliseconds.
#define LITTER_NEAR		12		//Game cells each way that there should be much street in.
#define LITTER_KERB		0.95f	//Fine cells that they don't go up in a tick, even as the wind lifts them: a kerb's one.


//What was seen of the scraps in some ticks.
struct SLitterSeen
{
	int32	iMost;					//At once.
	int32	iWrong;					//Off the streets and pavements, in something, under the ground or up a kerb that's too high for them.
	int32	iMoves;					//Times that one was somewhere else a tick later.
	int32	iLifted;				//And that one was in the air.
	float32	fAcross;				//How fast they went towards the east, on average, in fine cells a second.
	float32	afKinds[LIT_Max];		//How far all of a kind went,
	int32	aiKinds[LIT_Max];		//and how many of those there were in all the ticks.
};


//////////////////////////////////////////////////////////////////////////
//
// The game cell with the most street about it.
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec2 FindStreets(CCity* pcCity)
{
	SInt32Vec2	sBest;
	int32		iBest;
	int32		iStreets;
	int32		x;
	int32		y;
	int32		i;

	iBest = -1;
	sBest.Init(LITTER_TOWN / 2, LITTER_TOWN / 2);
	for (y = 2 * LITTER_NEAR; y < LITTER_TOWN - 2 * LITTER_NEAR; y += 4)
	{
		for (x = 2 * LITTER_NEAR; x < LITTER_TOWN - 2 * LITTER_NEAR; x += 4)
		{
			iStreets = 0;
			for (i = 0; i < 4 * LITTER_NEAR * LITTER_NEAR; i++)
			{
				iStreets += (pcCity->GetLayout()->GetGround(x - LITTER_NEAR + i % (2 * LITTER_NEAR), y - LITTER_NEAR + i / (2 * LITTER_NEAR)) <= CG_Pavement) ? 1 : 0;
			}
			if (iStreets > iBest)
			{
				iBest = iStreets;
				sBest.Init(x, y);
			}
		}
	}
	return sBest;
}


//////////////////////////////////////////////////////////////////////////
//
// A wind from the west that blows so hard, for so many ticks.  There's no traffic.
//
//////////////////////////////////////////////////////////////////////////
static void BlowLitter(CCity* pcCity, Ptr<CCityArea> pArea, CAreaMovers* pcMovers, CCitySimulation* pcSimulation, float32 fSpeed, SLitterSeen* psSeen)
{
	CCityAir					cAir;
	CWindLitter*				pcLitter;
	CArrayTemplate<SLitterScrap>	masWas;
	SLitterScrap*				psScrap;
	SLitterScrap*				psWas;
	SWindNow					sNow;
	CFootRoom*					pcRoom;
	float32						fFloor;
	int64						iMilliseconds;
	int32						iSeen;
	int32						iTick;
	size						ui;

	memset(psSeen, 0, sizeof(SLitterSeen));
	sNow.fAngle = 0.0f;
	sNow.fSpeed = fSpeed;
	cAir.Init(pcCity->GetGrid(), false);
	cAir.SetWeather(sNow);
	pcLitter = pcMovers->GetProps()->GetLitter();
	pcRoom = pcSimulation->GetBehaviour()->GetParts()->pcPaths->GetRoom();
	masWas.Init();
	iSeen = 0;
	for (iTick = 0; iTick < 2 * LITTER_TICKS; iTick++)
	{
		iMilliseconds = iTick * LITTER_TICK;
		cAir.MoveTo(iMilliseconds, pArea->GetMiddle(), NULL);
		masWas.ReInit();
		for (ui = 0; ui < pcLitter->NumScraps(); ui++)
		{
			masWas.Add(pcLitter->Get(ui));
		}
		pcMovers->Find(pArea, pcSimulation, iTick, &cAir, iMilliseconds);
		if (iTick < LITTER_TICKS)
		{
			continue;		//The wind gets up, and what was blown before it lies down.
		}
		psSeen->iMost = Greater(psSeen->iMost, (int32)pcLitter->NumScraps());
		for (ui = 0; ui < pcLitter->NumScraps(); ui++)
		{
			psScrap = pcLitter->Get(ui);
			fFloor = (float32)pcRoom->GetSurface((int32)floorf(psScrap->fX), (int32)floorf(psScrap->fY)) / WALK_UNITS;
			psSeen->iWrong += pcLitter->CanBeAt(pcSimulation, psScrap->fX, psScrap->fY, psScrap->fZ) ? 0 : 1;
			psSeen->iWrong += (psScrap->fZ >= fFloor - 0.01f) ? 0 : 1;
			psSeen->iLifted += (psScrap->fZ > fFloor + 0.1f) ? 1 : 0;
			psSeen->fAcross += psScrap->fAcross;
			iSeen++;
			psWas = (ui < masWas.NumElements()) ? masWas.Get(ui) : NULL;
			if ((psWas == NULL) || (psWas->uiKind != psScrap->uiKind) || (fabsf(psWas->fX - psScrap->fX) + fabsf(psWas->fY - psScrap->fY) > 8.0f))
			{
				continue;		//Another has its place.
			}
			psSeen->iMoves += ((psWas->fX != psScrap->fX) || (psWas->fY != psScrap->fY)) ? 1 : 0;
			psSeen->afKinds[psScrap->uiKind] += fabsf(psWas->fX - psScrap->fX) + fabsf(psWas->fY - psScrap->fY);
			psSeen->aiKinds[psScrap->uiKind]++;
			psSeen->iWrong += (fFloor <= psWas->fZ + LITTER_KERB) ? 0 : 1;
		}
	}
	psSeen->fAcross /= (float32)Greater(iSeen, 1);
	masWas.Kill();
	cAir.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Without any wind it only lies there.  A strong one takes it along, lifts some, and takes a thin bag farther than a full one.  It stays in
// the streets and on the pavements.
//
//////////////////////////////////////////////////////////////////////////
static void TestBlown(CCity* pcCity, Ptr<CCityArea> pArea, CAreaMovers* pcMovers, CCitySimulation* pcSimulation)
{
	SLitterSeen	sCalm;
	SLitterSeen	sBreeze;
	SLitterSeen	sStrong;

	BlowLitter(pcCity, pArea, pcMovers, pcSimulation, 0.0f, &sCalm);
	BlowLitter(pcCity, pArea, pcMovers, pcSimulation, 4.0f, &sBreeze);
	BlowLitter(pcCity, pArea, pcMovers, pcSimulation, 12.0f, &sStrong);
	gcLogger.Info2(IntToString(sCalm.iMost), ", ", IntToString(sBreeze.iMost), " and ", IntToString(sStrong.iMost), " scraps, that go east ", IntToString((int32)(sBreeze.fAcross * 100.0f)), " and ", IntToString((int32)(sStrong.fAcross * 100.0f)), " hundredths of a fine cell a second; they move ", IntToString(sCalm.iMoves), ", ", IntToString(sBreeze.iMoves), " and ", IntToString(sStrong.iMoves), " times and are in the air ", IntToString(sCalm.iLifted), ", ", IntToString(sBreeze.iLifted), " and ", IntToString(sStrong.iLifted), " times", NULL);
	AssertTrue(sCalm.iMost > 10);
	AssertInt(0, sCalm.iWrong);
	AssertInt(0, sCalm.iMoves);
	AssertInt(0, sCalm.iLifted);
	AssertInt(0, sBreeze.iWrong);
	AssertInt(0, sStrong.iWrong);
	AssertTrue(sBreeze.iMoves > 0);
	AssertTrue(sStrong.iMoves > sBreeze.iMoves);
	AssertTrue(sStrong.iLifted > 0);
	AssertTrue(sBreeze.fAcross > 0.5f);		//A strong one has soon blown most of it against something.
	AssertTrue(sStrong.aiKinds[LIT_Shopper] > 0);
	AssertTrue(sStrong.aiKinds[LIT_Garbage] > 0);
	AssertTrue(sStrong.afKinds[LIT_Shopper] * (float32)sStrong.aiKinds[LIT_Garbage] > 1.5f * sStrong.afKinds[LIT_Garbage] * (float32)sStrong.aiKinds[LIT_Shopper]);
}


//////////////////////////////////////////////////////////////////////////
//
// By a bin it's as untidy as the bin's full, and far from any it's between.
//
//////////////////////////////////////////////////////////////////////////
static void TestUntidy(CAreaMovers* pcMovers, CCitySimulation* pcSimulation)
{
	CCityBins*	pcBins;
	SInt32Vec2	sCell;
	size		ui;
	int32		iWrong;
	int32		iEmptiest;
	int32		iFullest;
	int32		iUntidy;

	pcBins = pcSimulation->GetBehaviour()->GetBins();
	iEmptiest = 100;
	iFullest = 0;
	iWrong = 0;
	for (ui = 0; ui < pcBins->NumBins(); ui++)
	{
		sCell = GetPlaceCell(pcSimulation->GetBehaviour()->GetSpot(pcBins->Get(ui)->uiSpot)->sPlace);
		iUntidy = pcMovers->GetProps()->GetLitter()->GetUntidiness(pcSimulation, sCell);
		iWrong += ((iUntidy >= 25) && (iUntidy <= 100)) ? 0 : 1;
		iEmptiest = (pcBins->GetPercent(ui) < 20) ? Lesser(iEmptiest, iUntidy) : iEmptiest;
		iFullest = (pcBins->GetPercent(ui) > 60) ? Greater(iFullest, iUntidy) : iFullest;
	}
	AssertTrue(pcBins->NumBins() > 5);
	AssertInt(0, iWrong);
	AssertTrue(iEmptiest + 20 < iFullest);
	iUntidy = pcMovers->GetProps()->GetLitter()->GetUntidiness(pcSimulation, SInt32Vec2(-1000, -1000));
	AssertTrue((iUntidy > iEmptiest) && (iUntidy < iFullest));
}


//////////////////////////////////////////////////////////////////////////
//
// Each of its pictures has something in it, and where somebody else is looked at it's found there.
//
//////////////////////////////////////////////////////////////////////////
static void TestMovedAway(CCity* pcCity, Ptr<CCityArea> pArea, CAreaMovers* pcMovers, CCitySimulation* pcSimulation, SInt32Vec2 sAt)
{
	CCityAir		cAir;
	CWindLitter*	pcLitter;
	SInt32Vec2		sTo;
	size			ui;
	int32			iFar;

	cAir.Init(pcCity->GetGrid(), false);
	pcLitter = pcMovers->GetProps()->GetLitter();
	sTo.Init((sAt.x < LITTER_TOWN / 2) ? LITTER_TOWN - 30 : 30, (sAt.y < LITTER_TOWN / 2) ? LITTER_TOWN - 30 : 30);
	pArea->Show(sTo, 8);
	cAir.MoveTo(0, sTo, NULL);
	pcLitter->Find(pArea, pcSimulation, &cAir, 0);
	iFar = 0;
	for (ui = 0; ui < pcLitter->NumScraps(); ui++)
	{
		iFar += (abs((int32)pcLitter->Get(ui)->fX / PATTERN_SIZE - sTo.x) + abs((int32)pcLitter->Get(ui)->fY / PATTERN_SIZE - sTo.y) > 2 * pArea->GetReach() + 2) ? 1 : 0;
	}
	AssertTrue(pcLitter->NumScraps() > 0);
	AssertInt(0, iFar);
	cAir.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestWindLitter(void)
{
	CCity					cCity;
	CPictureStore			cStore;
	CAreaMovers				cMovers;
	Ptr<CCitySimulation>	pSimulation;
	Ptr<CCityArea>			pArea;
	SInt32Vec2				sAt;

	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();
	cCity.Init();
	MakeCity(&cCity, 3, LITTER_TOWN, LITTER_TOWN);
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), NULL);
	cMovers.Init(cCity.GetGrid(), &cStore, NULL);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, (uint16)(12 * 60), (size)LITTER_PEOPLE);
	pArea = OTMalloc<CCityArea>(cCity.GetGrid(), &cStore, 1260, 820);
	sAt = FindStreets(&cCity);
	pArea->Show(sAt, 8);

	TestBlown(&cCity, pArea, &cMovers, &pSimulation);
	TestUntidy(&cMovers, &pSimulation);
	TestMovedAway(&cCity, pArea, &cMovers, &pSimulation, sAt);

	pArea = NULL;
	pSimulation = NULL;
	cMovers.Kill();
	cStore.Kill();
	cCity.Kill();
	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}
