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
#include "BaseLib/IntegerHelper.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "SiberCityLib/AreaChanges.h"
#include "SiberCityLib/AreaFans.h"
#include "SiberCityLib/AreaMovers.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/FanDrawer.h"
#include "SiberCityLib/Props.h"
#include "SiberCityLib/WeldSparks.h"
#include "SiberCityLib/WorkMovements.h"
#include "TestCityHelpers.h"


#define STANDING_FAN_BLADES	5
#define FANS_TOWN		192
#define FANS_PEOPLE		1000
#define WELD_TOWN		256		//That has a workshop with welders.
#define FANS_WIDTH		640
#define FANS_HEIGHT		400
#define FANS_TICKS		60


//////////////////////////////////////////////////////////////////////////
//
// A fan faced and turned as it's painted is its painting.  Turned further, only its blades change, and faced aside its pole and its foot are where they were.
//
//////////////////////////////////////////////////////////////////////////
static void CheckDrawnFan(CPictureStore* pcStore, uint16 uiProp, uint8 uiTurn)
{
	SPropPicture*	psProp;
	CDepthPicture	cFrom;
	CDepthPicture	cDepths;
	CColourPicture	cColours;
	SFanDisc		sDisc;
	ARGB32			sPainted;
	int32			iTurned;
	int32			iWrong;
	int32			iSwing;
	int32			iSpin;
	int32			iPixels;
	int32			iLast;
	int32			x;
	int32			y;

	psProp = pcStore->GetPropPictures()->Get(pcStore->GetPropPictures()->Find(uiProp, uiTurn));
	AssertTrue(FindFanDisc(psProp, &sDisc));
	AssertBool(uiProp == PR_StandingFan, sDisc.iNeck != 0);
	cFrom.Init();
	pcStore->GetPropPictures()->DrawDepths(&cFrom, pcStore->GetPropPictures()->Find(uiProp, uiTurn));
	cColours.Init(psProp->cColours.GetWidth() + 2 * FAN_BESIDE, psProp->cColours.GetHeight() + 2 * FAN_BESIDE);
	cDepths.Init(cColours.GetWidth(), cColours.GetHeight());
	iWrong = 0;
	iLast = INT32_MAX;
	for (iSwing = 0; iSwing < FAN_SWINGS; iSwing++)
	{
		for (iSpin = 0; iSpin < FAN_SPINS; iSpin++)
		{
			DrawFan(psProp, &cFrom, &sDisc, iSwing, iSpin, &cColours, &cDepths);
			iTurned = 0;
			iPixels = 0;
			for (y = 0; y < cColours.GetHeight(); y++)
			{
				for (x = 0; x < cColours.GetWidth(); x++)
				{
					sPainted = ((x >= FAN_BESIDE) && (y >= FAN_BESIDE) && (x < cColours.GetWidth() - FAN_BESIDE) && (y < cColours.GetHeight() - FAN_BESIDE)) ? psProp->cColours.Get(x - FAN_BESIDE, y - FAN_BESIDE) : COLOUR_CLEAR;
					iPixels += ((cColours.Get(x, y) != COLOUR_CLEAR) && (y < sDisc.iNeck + FAN_BESIDE)) ? 1 : 0;
					iTurned += (cColours.Get(x, y) != sPainted) ? 1 : 0;
					iWrong += ((cColours.Get(x, y) == COLOUR_CLEAR) != (cDepths.Get(x, y) == 0)) ? 1 : 0;
					iWrong += ((sDisc.iNeck != 0) && (y > sDisc.iNeck + 3 * FAN_BESIDE) && (cColours.Get(x, y) != sPainted)) ? 1 : 0;
				}
			}
			if ((iSwing == FAN_SWINGS / 2) || (sDisc.iNeck == 0))
			{
				iWrong += ((iSpin == 0) != (iTurned == 0)) ? 1 : 0;
			}
		}
		if (sDisc.iNeck != 0)
		{
			iWrong += (iPixels < iLast) ? 0 : 1;		//From nearly face on to nearly edge on.
			iLast = iPixels;
		}
	}
	AssertInt(0, iWrong);
	cColours.Kill();
	cDepths.Kill();
	cFrom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How much its blades change when they've gone round by one of them.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountBladeChange(SPropPicture* psProp, CDepthPicture* pcFrom, SFanDisc* psDisc)
{
	CColourPicture	cColours;
	CDepthPicture	cDepths;
	ARGB32			sWas;
	ARGB32			sIs;
	int32			iChange;
	int32			iPixels;
	int32			x;
	int32			y;

	cColours.Init(psProp->cColours.GetWidth() + 2 * FAN_BESIDE, psProp->cColours.GetHeight() + 2 * FAN_BESIDE);
	cDepths.Init(cColours.GetWidth(), cColours.GetHeight());
	DrawFan(psProp, pcFrom, psDisc, FAN_SWINGS / 2, FAN_SPINS / STANDING_FAN_BLADES, &cColours, &cDepths);
	iChange = 0;
	iPixels = 0;
	for (y = (int32)psDisc->sMiddle.y - 5; y <= (int32)psDisc->sMiddle.y + 5; y++)
	{
		for (x = (int32)psDisc->sMiddle.x - 4; x <= (int32)psDisc->sMiddle.x + 4; x++)
		{
			sWas = psProp->cColours.Get(x, y);
			sIs = cColours.Get(x + FAN_BESIDE, y + FAN_BESIDE);
			if ((sWas != COLOUR_CLEAR) && (sIs != COLOUR_CLEAR))
			{
				iPixels++;
				iChange += GetUnlikeness(sWas, sIs) * 100;
			}
		}
	}
	cDepths.Kill();
	cColours.Kill();
	return iChange / Greater(iPixels, 1);
}


//////////////////////////////////////////////////////////////////////////
//
// A standing one's blades go round where they meet.  Round anywhere two pixels from there, they'd look less like themselves.
//
//////////////////////////////////////////////////////////////////////////
static void TestFanHub(CPictureStore* pcStore)
{
	static const int32	aaiOff[4][2] = { {-2, 0}, {2, 0}, {0, -2}, {0, 2} };
	SPropPicture*		psProp;
	CDepthPicture		cFrom;
	SFanDisc			sDisc;
	SFanDisc			sOff;
	size				uiPicture;
	uint8				uiTurn;
	int32				i;
	int32				iChange;

	for (uiTurn = 0; uiTurn < PATTERN_TURNS; uiTurn++)
	{
		uiPicture = pcStore->GetPropPictures()->Find(PR_StandingFan, uiTurn);
		psProp = pcStore->GetPropPictures()->Get(uiPicture);
		AssertTrue(FindFanDisc(psProp, &sDisc));
		cFrom.Init();
		pcStore->GetPropPictures()->DrawDepths(&cFrom, uiPicture);
		iChange = CountBladeChange(psProp, &cFrom, &sDisc);
		for (i = 0; i < 4; i++)
		{
			sOff = sDisc;
			sOff.sMiddle.Init(sDisc.sMiddle.x + (float32)aaiOff[i][0], sDisc.sMiddle.y + (float32)aaiOff[i][1]);
			AssertTrue(CountBladeChange(psProp, &cFrom, &sOff) > iChange);
		}
		cFrom.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void TestDrawnFans(CPictureStore* pcStore)
{
	SFanDisc	sDisc;
	uint8		uiTurn;

	for (uiTurn = 0; uiTurn < PATTERN_TURNS; uiTurn++)
	{
		CheckDrawnFan(pcStore, PR_StandingFan, uiTurn);
	}
	CheckDrawnFan(pcStore, PR_StreetFan, CS_North);
	CheckDrawnFan(pcStore, PR_StreetFan, CS_West);
	AssertFalse(FindFanDisc(pcStore->GetPropPictures()->Get(pcStore->GetPropPictures()->Find(PR_StreetFan, CS_East)), &sDisc));
	AssertFalse(IsDrawnFan(PR_Chiller));
}


//////////////////////////////////////////////////////////////////////////
//
// It's round in the wall's plane, it isn't drawn where there's nothing, and its two halves are one fan.
//
//////////////////////////////////////////////////////////////////////////
static void TestFanInside(const char* szDirectory)
{
	CColourPicture	cPainted;
	CColourPicture	acHalves[2];
	CColourPicture	cTurned;
	int32			aiDrawn[2];
	int32			iClear;
	int32			iTurned;
	int32			i;
	int32			x;
	int32			y;

	LoadFanInside(&cPainted, szDirectory);
	AssertBool(szDirectory != NULL, cPainted.GetWidth() != 0);
	iClear = 0;
	iTurned = 0;
	for (i = 0; i < 2; i++)
	{
		acHalves[i].Init(PICTURE_WIDTH, PICTURE_HEIGHT);
		acHalves[i].Fill(COLOUR_OPAQUE);
		for (y = 0; y < PICTURE_HEIGHT; y++)
		{
			acHalves[i].Set(PICTURE_WIDTH / 2 + 12, y, COLOUR_CLEAR);
		}
		cTurned.Init();
		cTurned.Copy(&acHalves[i]);
		DrawFanInside(&acHalves[i], &cPainted, CS_North, i == 1, 3.5f, 0);
		DrawFanInside(&cTurned, &cPainted, CS_North, i == 1, 3.5f, 1);
		aiDrawn[i] = 0;
		for (y = 0; y < PICTURE_HEIGHT; y++)
		{
			for (x = 0; x < PICTURE_WIDTH; x++)
			{
				aiDrawn[i] += ((acHalves[i].Get(x, y) != COLOUR_CLEAR) && (acHalves[i].Get(x, y) != (ARGB32)COLOUR_OPAQUE)) ? 1 : 0;
				iTurned += (acHalves[i].Get(x, y) != cTurned.Get(x, y)) ? 1 : 0;
			}
			iClear += (acHalves[i].Get(PICTURE_WIDTH / 2 + 12, y) == COLOUR_CLEAR) ? 1 : 0;
		}
		cTurned.Kill();
	}
	AssertInt(2 * PICTURE_HEIGHT, iClear);
	AssertTrue(iTurned > 40);
	AssertTrue((aiDrawn[0] > 120) && (aiDrawn[0] < 230));
	AssertTrue(abs(aiDrawn[0] - aiDrawn[1]) < 30);
	acHalves[0].Kill();
	acHalves[1].Kill();
	cPainted.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Which of the changes is that of such a fan or such a bench, or NULL.
//
//////////////////////////////////////////////////////////////////////////
static SAreaChange* FindChange(CAreaChanges* pcChanges, EPictureChange eChange, int32 x, int32 y)
{
	SAreaChange*	psChange;
	size			ui;

	for (ui = 0; ui < pcChanges->NumChanges(); ui++)
	{
		psChange = pcChanges->GetChange(ui);
		if ((psChange->uiX == x) && (psChange->uiY == y) && (pcChanges->GetPicture(psChange)->eChange == eChange))
		{
			return psChange;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// How often what's drawn for it changes in a while, and it's of the frames that it's in.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountFrames(CAreaChanges* pcChanges, Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, EPictureChange eChange, SInt32Vec2 sCell)
{
	int32	iWas;
	int32	iFrames;
	int32	i;

	iWas = -1;
	iFrames = 0;
	for (i = 0; i < FANS_TICKS; i++)
	{
		pcSimulation->Tick();
		pcChanges->Choose(pArea, pcSimulation, i);
		iFrames += (FindChange(pcChanges, eChange, sCell.x, sCell.y)->iFrame != iWas) ? 1 : 0;
		iWas = FindChange(pcChanges, eChange, sCell.x, sCell.y)->iFrame;
	}
	return iFrames;
}


//////////////////////////////////////////////////////////////////////////
//
// One in a wall turns while it's on, and stands still while it's off.
//
//////////////////////////////////////////////////////////////////////////
static void TestWallFanTurns(CCity* pcCity, CPictureStore* pcStore, CCitySimulation* pcSimulation, Ptr<CCityArea> pArea)
{
	CAreaChanges	cChanges;
	SCityFan*		psFan;
	SInt32Vec2		sCell;
	int32			iTried;
	uint32			ui;

	cChanges.Init(pcCity->GetGrid(), pcStore, pcCity->GetRooms());
	iTried = 0;
	for (ui = 0; (ui < pcCity->GetFans()->NumFans()) && (iTried < 3); ui++)
	{
		psFan = pcCity->GetFans()->Get(ui);
		if ((psFan->uiKind != FN_Wall) || (psFan->uiSwitch != FS_Hand) || (psFan->uiRoom == CITY_NONE))
		{
			continue;
		}
		sCell.Init(psFan->uiX, psFan->uiY);
		pArea->Choose(sCell, CITY_AREA_ALL_LEVELS, SInt32Vec2(0, 0), CITY_AREA_OWN_GROUND);
		cChanges.Find(pArea);
		if (FindChange(&cChanges, PC_Fan, sCell.x, sCell.y) == NULL)
		{
			continue;		//Its building's isn't painted.
		}
		iTried++;
		pcSimulation->GetBehaviour()->GetRoomAir()->SwitchFan(ui, false);
		TickMinutes(pcSimulation, 6);
		AssertInt(1, CountFrames(&cChanges, pArea, pcSimulation, PC_Fan, sCell));
		pcSimulation->GetBehaviour()->GetRoomAir()->SwitchFan(ui, true);
		TickMinutes(pcSimulation, 4);
		AssertTrue(CountFrames(&cChanges, pArea, pcSimulation, PC_Fan, sCell) > FANS_TICKS / 3);
	}
	AssertInt(3, iTried);
	cChanges.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A standing one's own picture is replaced.
//
//////////////////////////////////////////////////////////////////////////
static void TestStandingFanShown(CCity* pcCity, CPictureStore* pcStore, CCitySimulation* pcSimulation, Ptr<CCityArea> pArea)
{
	CAreaFans		cFans;
	SCityFan*		psFan;
	CRunPicture*	pcWas;
	SAreaLook*		psLook;
	int32			iStorey;
	int32			iPictures;
	uint32			uiFan;
	int32			i;

	for (uiFan = 0; (uiFan < pcCity->GetFans()->NumFans()) && (pcCity->GetFans()->Get(uiFan)->uiKind != FN_Standing); uiFan++)
	{
	}
	AssertTrue(uiFan < pcCity->GetFans()->NumFans());
	psFan = pcCity->GetFans()->Get(uiFan);
	iStorey = pcCity->GetRooms()->GetRoom(psFan->uiRoom)->uiStorey;
	cFans.Init(pcStore);
	pArea->Choose(SInt32Vec2(psFan->uiX, psFan->uiY), (iStorey + 1) * LEVELS_IN_STOREY, SInt32Vec2(0, 0), CITY_AREA_OWN_GROUND);
	cFans.Find(pArea, pcCity->GetFans());
	AssertTrue(cFans.NumFans() > 0);
	pcSimulation->GetBehaviour()->GetRoomAir()->SwitchFan(uiFan, true);
	pcWas = NULL;
	iPictures = 0;
	for (i = 0; i < FANS_TICKS; i++)
	{
		pcSimulation->Tick();
		cFans.Choose(pArea, pcSimulation->GetBehaviour()->GetFans(), pcSimulation->GetBehaviour()->GetTicks());
		psLook = pArea->GetDrawer()->GetLook(cFans.GetFan(uiFan)->uiShown);
		AssertBool(true, (psLook->pcInstead != NULL) && !psLook->pcInstead->IsEmpty());
		iPictures += (psLook->pcInstead != pcWas) ? 1 : 0;
		pcWas = psLook->pcInstead;
	}
	AssertTrue(iPictures > FANS_TICKS / 3);
	pArea->Draw(NULL);
	cFans.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A wok only burns while somebody's there.
//
//////////////////////////////////////////////////////////////////////////
static void TestLitWhileManned(CCity* pcCity, CPictureStore* pcStore, CCitySimulation* pcSimulation, Ptr<CCityArea> pArea)
{
	CAreaMovers		cMovers;
	SHeatSource*	psSource;
	uint32			uiOwn;
	int32			iWoks;
	int32			i;
	size			ui;

	cMovers.Init(pcCity->GetGrid(), pcStore, NULL);
	iWoks = 0;
	for (ui = 0; (ui < pcSimulation->GetBehaviour()->GetHeats()->NumSources()) && (iWoks == 0); ui++)
	{
		psSource = pcSimulation->GetBehaviour()->GetHeats()->Get(ui);
		if (psSource->uiProp != PR_WokRange)
		{
			continue;
		}
		pArea->Choose(SInt32Vec2(psSource->uiX, psSource->uiY), (psSource->uiLevel / LEVELS_IN_STOREY + 1) * LEVELS_IN_STOREY, SInt32Vec2(0, 0), CITY_AREA_OWN_GROUND);
		uiOwn = GetOwnNumber(psSource->uiX, psSource->uiY, psSource->uiLevel);
		for (i = 0; i < 2; i++)
		{
			psSource->bOn = i == 1;
			cMovers.Find(pArea, pcSimulation, 0);
			AssertBool(i == 1, cMovers.GetProps()->GetFlames()->FindSeen(uiOwn) != NULL);
			AssertBool(i == 1, cMovers.GetProps()->GetFlames()->FindSeen(MixNumber(uiOwn + 1)) != NULL);
			iWoks++;
		}
	}
	AssertInt(2, iWoks);
	cMovers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The first bench that has a welder at it, or the first that has none.  One seen from behind has no arc painted, so it's passed over.
//
//////////////////////////////////////////////////////////////////////////
static SHeatSource* FindBench(CCityGrid* pcGrid, CCityBehaviour* pcPeople, bool bManned)
{
	SHeatSource*	psSource;
	SCityProp*		psProp;
	size			uiProps;
	size			ui;

	for (ui = 0; ui < pcPeople->GetHeats()->NumSources(); ui++)
	{
		psSource = pcPeople->GetHeats()->Get(ui);
		if (psSource->uiProp != PR_WeldingBench)
		{
			continue;
		}
		for (uiProps = pcGrid->GetProps(psSource->uiX, psSource->uiY, &psProp); (uiProps > 0) && (psProp->uiProp != PR_WeldingBench); uiProps--)
		{
			psProp++;
		}
		if ((uiProps > 0) && (GetPropTurn(psProp) != CS_South) && (bManned == (pcPeople->GetRoomAir()->GetWelder(psSource->uiX, psSource->uiY, psSource->uiLevel) != STANDING_NOBODY)))
		{
			return psSource;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A bench only sparks while somebody welds at it, as the torch in their hands does, and stops in the same tick that they do.
//
//////////////////////////////////////////////////////////////////////////
static void TestSparksWhileWelding(void)
{
	CCity					cCity;
	CPictureStore			cStore;
	Ptr<CCitySimulation>	pSimulation;
	Ptr<CCityArea>			pArea;
	CAreaChanges			cChanges;
	CCityBehaviour*			pcPeople;
	SHeatSource*			psSource;
	EPersonThing			eTorch;
	uint16					uiWelder;
	int32					iLit;
	int32					iUnlike;
	int32					iTick;
	int32					i;
	bool					bLit;

	cCity.Init();
	MakeCity(&cCity, 16, WELD_TOWN, WELD_TOWN);
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), TEST_PICTURES);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 10 * 60);
	pArea = OTMalloc<CCityArea>(cCity.GetGrid(), &cStore, FANS_WIDTH, FANS_HEIGHT);
	pcPeople = pSimulation->GetBehaviour();
	cChanges.Init(cCity.GetGrid(), &cStore, cCity.GetRooms());
	uiWelder = STANDING_NOBODY;
	psSource = NULL;
	for (i = 0; i < 2; i++)
	{
		psSource = FindBench(cCity.GetGrid(), pcPeople, i == 1);
		AssertNotNull(psSource);
		if (psSource == NULL)
		{
			break;
		}
		pArea->Choose(SInt32Vec2(psSource->uiX, psSource->uiY), (psSource->uiLevel / LEVELS_IN_STOREY + 1) * LEVELS_IN_STOREY, SInt32Vec2(0, 0), CITY_AREA_OWN_GROUND);
		cChanges.Find(pArea);
		iLit = 0;
		iUnlike = 0;
		for (iTick = 0; iTick < 400; iTick++)
		{
			cChanges.Choose(pArea, &pSimulation, iTick);
			bLit = FindChange(&cChanges, PC_Weld, psSource->uiX, psSource->uiY)->iFrame != WA_Out;
			uiWelder = pcPeople->GetRoomAir()->GetWelder(psSource->uiX, psSource->uiY, psSource->uiLevel);
			eTorch = (uiWelder != STANDING_NOBODY) ? GetWorkMoment(WV_Welding, uiWelder, pcPeople->GetTicks()).eThing : TH_None;
			iLit += bLit ? 1 : 0;
			iUnlike += (bLit != ((eTorch == TH_TorchLit) || (eTorch == TH_TorchBright) || (eTorch == TH_TorchDim))) ? 1 : 0;
			pSimulation->Tick();
		}
		AssertInt(0, iUnlike);
		AssertBool(i == 1, iLit > 50);
		AssertBool(i == 1, iLit > 0);
	}

	//Whoever's gone from it has left it out at once.
	if (psSource != NULL)
	{
		uiWelder = pcPeople->GetRoomAir()->GetWelder(psSource->uiX, psSource->uiY, psSource->uiLevel);
		AssertTrue(uiWelder != STANDING_NOBODY);
		pcPeople->GetStanding()->Leave(uiWelder);
		AssertInt(STANDING_NOBODY, pcPeople->GetRoomAir()->GetWelder(psSource->uiX, psSource->uiY, psSource->uiLevel));
	}
	cChanges.Kill();
	pArea = NULL;
	pSimulation = NULL;
	cStore.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestFansDrawn(void)
{
	CCity					cCity;
	CPictureStore			cStore;
	Ptr<CCitySimulation>	pSimulation;
	Ptr<CCityArea>			pArea;

	BeginTests();

	ObjectsInit();
	ImageChannelDescriptorInit();
	gcObjects.DisableValidation();
	TestFanInside(NULL);
	TestFanInside(TEST_PICTURES);
	cCity.Init();
	MakeCity(&cCity, 1, FANS_TOWN, FANS_TOWN);
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), TEST_PICTURES);
	TestDrawnFans(&cStore);
	TestFanHub(&cStore);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 12 * 60, (size)FANS_PEOPLE);
	pArea = OTMalloc<CCityArea>(cCity.GetGrid(), &cStore, FANS_WIDTH, FANS_HEIGHT);
	pArea->SetSteps(cCity.GetRecords(), cCity.GetRooms());
	TestWallFanTurns(&cCity, &cStore, &pSimulation, pArea);
	TestStandingFanShown(&cCity, &cStore, &pSimulation, pArea);
	TestLitWhileManned(&cCity, &cStore, &pSimulation, pArea);
	gcObjects.EnableValidation();
	pArea = NULL;
	pSimulation = NULL;
	cStore.Kill();
	cCity.Kill();
	gcObjects.DisableValidation();
	TestSparksWhileWelding();
	gcObjects.EnableValidation();
	ImageChannelDescriptorKill();
	ObjectsKill(false);

	TestStatistics();
}

