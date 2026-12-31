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
#include "BaseLib/Float32Vec2.h"
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "StandardLib/Objects.h"
#include "SiberCityLib/CityFans.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/Props.h"
#include "SiberCityLib/RoomAir.h"
#include "SiberCityLib/RoomHeats.h"
#include "TestCityHelpers.h"


#define AIR_TOWN		192
#define AIR_PEOPLE		1500


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void PassMinutes(CRoomAir* pcAir, int32 iMinutes)
{
	int32	i;

	for (i = 0; i < iMinutes * AIR_PARTS; i++)
	{
		AssertBool((i % AIR_PARTS) == AIR_PARTS - 1, pcAir->Tick());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every game cell of a room is in one of the room's own, that's no bigger than the wind's are, and each way has its other half.
//
//////////////////////////////////////////////////////////////////////////
static void TestAirCells(CCity* pcCity, CRoomAir* pcAir)
{
	SAirCell*	psCell;
	SAirWay*	psWay;
	SAirWay*	psBack;
	SRoomCell*	psRoom;
	int32		iGameCells;
	int32		iInRooms;
	int32		iMany;
	int32		iAlone;
	int32		iStorey;
	int32		x;
	int32		y;
	uint16		uiRoom;
	uint32		uiWay;
	uint32		uiBack;
	size		ui;

	iInRooms = 0;
	for (iStorey = 0; iStorey < 40; iStorey++)
	{
		for (y = 0; y < AIR_TOWN; y++)
		{
			for (x = 0; x < AIR_TOWN; x++)
			{
				psRoom = pcCity->GetRooms()->GetCell(x, y, iStorey);
				if ((psRoom != NULL) && (psRoom->uiRoom != CITY_NONE))
				{
					iInRooms++;
				}
			}
		}
	}
	iGameCells = 0;
	iMany = 0;
	iAlone = 0;
	for (ui = 0; ui < pcAir->NumCells(); ui++)
	{
		psCell = pcAir->GetCell(ui);
		iGameCells += psCell->uiCells;
		AssertBool(true, (psCell->uiCells > 0) && (psCell->uiCells <= AIR_SQUARE * AIR_SQUARE));
		iAlone += (psCell->uiWays == 0) ? 1 : 0;
		for (uiWay = psCell->uiFirstWay; uiWay < psCell->uiFirstWay + psCell->uiWays; uiWay++)
		{
			psWay = pcAir->GetWay(uiWay);
			psBack = NULL;
			for (uiBack = pcAir->GetCell(psWay->uiTo)->uiFirstWay; uiBack < pcAir->GetCell(psWay->uiTo)->uiFirstWay + pcAir->GetCell(psWay->uiTo)->uiWays; uiBack++)
			{
				psBack = (pcAir->GetWay(uiBack)->uiTo == ui) ? pcAir->GetWay(uiBack) : psBack;
			}
			AssertBool(true, psBack != NULL);
			AssertBool(true, fabsf(psBack->fIn - psWay->fOut) < 0.001f);
			AssertBool(true, fabsf(psBack->fLeaks - psWay->fLeaks) < 0.001f);
		}
	}
	for (uiRoom = 0; uiRoom < pcCity->GetRooms()->NumRooms(); uiRoom++)
	{
		iMany += (pcAir->NumIn(uiRoom) > 1) ? 1 : 0;
	}
	AssertInt(iInRooms, iGameCells);
	AssertTrue(iMany > 50);
	AssertTrue(iAlone < (int32)pcAir->NumCells() / 20);
}


//////////////////////////////////////////////////////////////////////////
//
// Two cells that air goes between, and neither has a way out.  AIR_NONE if there's none.
//
//////////////////////////////////////////////////////////////////////////
static uint32 FindShutIn(CRoomAir* pcAir)
{
	SAirCell*	psCell;
	uint32		uiWay;
	uint32		ui;
	bool		bAir;

	for (ui = 0; ui < pcAir->NumCells(); ui++)
	{
		psCell = pcAir->GetCell(ui);
		bAir = false;
		for (uiWay = psCell->uiFirstWay; uiWay < psCell->uiFirstWay + psCell->uiWays; uiWay++)
		{
			bAir |= pcAir->GetWay(uiWay)->fOut > 0.0f;
		}
		if (bAir && (psCell->uiCells >= 4) && (psCell->uiWays >= 3))
		{
			return ui;
		}
	}
	return AIR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// What's heated warms what's next to it and is always the hottest, smoke only goes where air does, and all of it's gone in time.
//
//////////////////////////////////////////////////////////////////////////
static void TestHeatPasses(CRoomAir* pcAir)
{
	SAirCell*	psCell;
	SAirWay*	psWay;
	float32		fHot;
	uint32		uiCell;
	uint32		uiWay;
	int32		iWarm;
	int32		iWrong;
	int32		i;
	size		ui;

	uiCell = FindShutIn(pcAir);
	AssertTrue(uiCell != AIR_NONE);
	AssertFloat(AIR_OUTSIDE_DEGREES, pcAir->GetDegrees(uiCell), 5);
	for (i = 0; i < 60; i++)
	{
		pcAir->AddHeat(uiCell, 5.0f);
		pcAir->AddSmoke(uiCell, 0.2f);
		PassMinutes(pcAir, 1);
	}
	fHot = pcAir->GetDegrees(uiCell);
	AssertTrue(fHot > AIR_OUTSIDE_DEGREES + 1.0f);
	AssertTrue(pcAir->GetSmoke(uiCell) > 0.02f);
	psCell = pcAir->GetCell(uiCell);
	iWarm = 0;
	iWrong = 0;
	for (uiWay = psCell->uiFirstWay; uiWay < psCell->uiFirstWay + psCell->uiWays; uiWay++)
	{
		psWay = pcAir->GetWay(uiWay);
		iWarm += (pcAir->GetDegrees(psWay->uiTo) > AIR_OUTSIDE_DEGREES) ? 1 : 0;
		iWrong += ((psWay->fOut > 0.0f) && (pcAir->GetSmoke(psWay->uiTo) <= 0.0f)) ? 1 : 0;
	}
	AssertInt((int32)psCell->uiWays, iWarm);
	for (ui = 0; ui < pcAir->NumCells(); ui++)
	{
		iWrong += ((pcAir->GetDegrees((uint32)ui) > fHot) || (pcAir->GetDegrees((uint32)ui) < AIR_OUTSIDE_DEGREES) || (pcAir->GetSmoke((uint32)ui) < 0.0f)) ? 1 : 0;
	}
	AssertInt(0, iWrong);

	PassMinutes(pcAir, 1000);
	iWarm = 0;
	for (ui = 0; ui < pcAir->NumCells(); ui++)
	{
		iWarm += ((pcAir->GetDegrees((uint32)ui) > AIR_OUTSIDE_DEGREES + 0.1f) || (pcAir->GetSmoke((uint32)ui) > 0.01f)) ? 1 : 0;
	}
	AssertInt(0, iWarm);
}


//////////////////////////////////////////////////////////////////////////
//
// How hot and smoky a cell gets with so much more open, so much stirred and so much cooled.
//
//////////////////////////////////////////////////////////////////////////
static SFloat32Vec2 HeatFor(CRoomAir* pcAir, uint32 uiCell, float32 fOpen, float32 fBlown, float32 fCool)
{
	SFloat32Vec2	sGot;
	size	ui;
	int32	i;

	for (ui = 0; ui < pcAir->NumCells(); ui++)
	{
		pcAir->SetDegrees((uint32)ui, AIR_OUTSIDE_DEGREES);
		pcAir->SetSmoke((uint32)ui, 0.0f);
	}
	pcAir->Open(uiCell, fOpen);
	pcAir->Blow(uiCell, fBlown);
	pcAir->AddCool(uiCell, fCool);
	for (i = 0; i < 60; i++)
	{
		pcAir->AddHeat(uiCell, 3.0f);
		pcAir->AddSmoke(uiCell, 0.2f);
		PassMinutes(pcAir, 1);
	}
	sGot.Init(pcAir->GetDegrees(uiCell), pcAir->GetSmoke(uiCell));
	pcAir->Open(uiCell, -fOpen);
	pcAir->Blow(uiCell, -fBlown);
	pcAir->AddCool(uiCell, -fCool);
	return sGot;
}


//////////////////////////////////////////////////////////////////////////
//
// A window helps, a fan in the wall helps more, and one on the floor sends it next door.  Only a cooler gets a room under what it is outside.
//
//////////////////////////////////////////////////////////////////////////
static void TestWhatCools(CRoomAir* pcAir)
{
	SFloat32Vec2	sShut;
	SFloat32Vec2	sWindow;
	SFloat32Vec2	sFan;
	SFloat32Vec2	sStirred;
	SFloat32Vec2	sCooled;
	uint32	uiCell;
	int32	i;

	uiCell = FindShutIn(pcAir);
	sShut = HeatFor(pcAir, uiCell, 0.0f, 0.0f, 0.0f);
	sWindow = HeatFor(pcAir, uiCell, 0.6f, 0.0f, 0.0f);
	sFan = HeatFor(pcAir, uiCell, 1.7f, 0.0f, 0.0f);
	sStirred = HeatFor(pcAir, uiCell, 0.0f, 1.5f, 0.0f);
	sCooled = HeatFor(pcAir, uiCell, 0.0f, 0.0f, 2.0f);
	AssertTrue(sWindow.x < sShut.x);
	AssertTrue(sFan.x < sWindow.x);
	AssertTrue(sStirred.x < sShut.x);
	AssertTrue(sCooled.x < sShut.x);
	AssertTrue(sWindow.y < sShut.y);
	AssertTrue(sFan.y < sWindow.y);
	AssertTrue(sStirred.y < sShut.y);
	AssertFloat(sShut.y, sCooled.y, 4);		//It has no way out for smoke.

	pcAir->AddCool(uiCell, 5.0f);
	PassMinutes(pcAir, 200);
	AssertTrue(pcAir->GetDegrees(uiCell) < AIR_OUTSIDE_DEGREES - 0.5f);
	pcAir->AddCool(uiCell, -5.0f);
	pcAir->Open(uiCell, 3.0f);
	for (i = 0; i < 20; i++)
	{
		PassMinutes(pcAir, 10);
	}
	AssertTrue(pcAir->GetDegrees(uiCell) > AIR_OUTSIDE_DEGREES - 0.2f);
	AssertTrue(pcAir->GetDegrees(uiCell) <= AIR_OUTSIDE_DEGREES);
	pcAir->Open(uiCell, -3.0f);
}


//////////////////////////////////////////////////////////////////////////
//
// As it gets warmer outside the rooms are as they were, and then come after it, none of them past it.  What a cooler gets a room to is the same.
//
//////////////////////////////////////////////////////////////////////////
static void TestOutsideWarms(CRoomAir* pcAir)
{
	uint32	uiCell;
	size	ui;
	int32	iWrong;
	float32	afCooled[2];
	int32	i;

	pcAir->SetAllDegrees(AIR_OUTSIDE_DEGREES);
	pcAir->SetOutside(AIR_OUTSIDE_DEGREES + 8.0f);
	AssertFloat(AIR_OUTSIDE_DEGREES + 8.0f, pcAir->GetOutside(), 4);
	uiCell = FindShutIn(pcAir);
	AssertFloat(AIR_OUTSIDE_DEGREES, pcAir->GetDegrees(uiCell), 4);
	PassMinutes(pcAir, 60);
	iWrong = 0;
	for (ui = 0; ui < pcAir->NumCells(); ui++)
	{
		iWrong += ((pcAir->GetDegrees((uint32)ui) < AIR_OUTSIDE_DEGREES - 0.01f) || (pcAir->GetDegrees((uint32)ui) > pcAir->GetOutside() + 0.01f)) ? 1 : 0;
	}
	AssertInt(0, iWrong);
	AssertTrue(pcAir->GetDegrees(uiCell) > AIR_OUTSIDE_DEGREES + 0.5f);
	AssertTrue(pcAir->GetDegrees(uiCell) < pcAir->GetOutside() - 0.5f);
	PassMinutes(pcAir, 1000);
	AssertTrue(pcAir->GetDegrees(uiCell) > pcAir->GetOutside() - 0.1f);

	pcAir->AddCool(uiCell, 1000.0f);
	for (i = 0; i < 2; i++)
	{
		pcAir->SetOutside(AIR_OUTSIDE_DEGREES + 8.0f * i);
		PassMinutes(pcAir, 60);
		afCooled[i] = pcAir->GetDegrees(uiCell);
	}
	AssertTrue(fabsf(afCooled[1] - afCooled[0]) < 0.2f);
	pcAir->AddCool(uiCell, -1000.0f);
	pcAir->SetOutside(AIR_OUTSIDE_DEGREES);
	pcAir->SetAllDegrees(AIR_OUTSIDE_DEGREES);
}


//////////////////////////////////////////////////////////////////////////
//
// More goes up a stair than comes down it.
//
//////////////////////////////////////////////////////////////////////////
static void TestStairs(CCity* pcCity, CRoomAir* pcAir)
{
	SAirCell*	psCell;
	SAirWay*	psWay;
	int32		iUp;
	int32		iWrong;
	uint32		uiWay;
	size		ui;

	iUp = 0;
	iWrong = 0;
	for (ui = 0; ui < pcAir->NumCells(); ui++)
	{
		psCell = pcAir->GetCell(ui);
		for (uiWay = psCell->uiFirstWay; uiWay < psCell->uiFirstWay + psCell->uiWays; uiWay++)
		{
			psWay = pcAir->GetWay(uiWay);
			if ((pcCity->GetRooms()->GetRoom(pcAir->GetCell(psWay->uiTo)->uiRoom)->uiStorey > pcCity->GetRooms()->GetRoom(psCell->uiRoom)->uiStorey) && (psWay->fOut > 0.0f))
			{
				iUp++;
				iWrong += (psWay->fOut > psWay->fIn) ? 0 : 1;
			}
		}
	}
	AssertTrue(iUp > 50);
	AssertInt(0, iWrong);
}


//////////////////////////////////////////////////////////////////////////
//
// Every fan's in the room that it's for, found by its place, and switched by what that room is.  Every galley with a wall for one has one, and any other has
// an extractor with a vent over it: how many that is.
//
//////////////////////////////////////////////////////////////////////////
static int32 TestFansFound(CCity* pcCity)
{
	CCityFans*	pcFans;
	SCityFan*	psFan;
	SCityFan*	psBefore;
	SCityRoom*	psRoom;
	int32		aiKinds[FN_Duct + 1];
	int32		aiSwitches[FS_Work + 1];
	int32		iWrong;
	int32		iGalleys;
	int32		iWith;
	int32		iDucts;
	SInt32Vec2	sVent;
	uint32		ui;
	uint32		uiWhich;
	uint16		uiRoom;
	bool		bWith;

	pcFans = pcCity->GetFans();
	memset(aiKinds, 0, sizeof(aiKinds));
	memset(aiSwitches, 0, sizeof(aiSwitches));
	iWrong = 0;
	psBefore = NULL;
	for (ui = 0; ui < pcFans->NumFans(); ui++)
	{
		psFan = pcFans->Get(ui);
		aiKinds[psFan->uiKind]++;
		aiSwitches[psFan->uiSwitch]++;
		iWrong += ((psBefore != NULL) && ((psFan->uiY < psBefore->uiY) || ((psFan->uiY == psBefore->uiY) && (psFan->uiX < psBefore->uiX)))) ? 1 : 0;
		uiWhich = pcFans->Find(psFan->uiX, psFan->uiY, psFan->uiKind, psFan->uiLevel);
		iWrong += ((uiWhich <= ui) && (ui - uiWhich < 2)) ? 0 : 1;		//Two can stand together.
		psBefore = psFan;
		if (psFan->uiRoom == CITY_NONE)
		{
			continue;
		}
		psRoom = pcCity->GetRooms()->GetRoom(psFan->uiRoom);
		iWrong += ((psFan->uiKind == FN_Wall) && ((psRoom->uiKind == RK_Toilets) != (psFan->uiSwitch == FS_Light)) && (psRoom->uiKind != RK_Bathroom) && (psRoom->uiKind != RK_Washroom)) ? 1 : 0;
		iWrong += ((psFan->uiKind == FN_Wall) && (psRoom->uiKind == RK_Boiler) && (psFan->uiSwitch != FS_Hot)) ? 1 : 0;
		iWrong += ((psRoom->uiKind == RK_Warehouse) && ((psFan->uiKind == FN_Wall) != (psFan->uiSwitch == FS_Work))) ? 1 : 0;
		if (psFan->uiKind == FN_Duct)
		{
			iWrong += (psRoom->uiKind == RK_Galley) ? 0 : 1;
			iWrong += FindVent(pcCity->GetGrid(), pcCity->GetRooms(), psFan->uiRoom, SInt32Vec2(psFan->uiX, psFan->uiY), &sVent) ? 0 : 1;
			iWrong += ((sVent.x == psFan->uiVentX) && (sVent.y == psFan->uiVentY)) ? 0 : 1;
		}
		bWith = false;
		for (uiWhich = 0; uiWhich < pcFans->NumIn(psFan->uiRoom); uiWhich++)
		{
			bWith |= pcFans->GetIn(psFan->uiRoom, uiWhich) == ui;
		}
		iWrong += bWith ? 0 : 1;
	}
	AssertInt(0, iWrong);
	AssertTrue(aiKinds[FN_Wall] > 100);
	AssertTrue(aiKinds[FN_Standing] > 10);
	AssertTrue(aiKinds[FN_Cooler] > 50);
	AssertTrue(aiSwitches[FS_Hand] > 50);
	AssertTrue(aiSwitches[FS_Light] > 0);
	AssertTrue(aiSwitches[FS_Hot] > 0);
	AssertTrue(aiSwitches[FS_Work] > 0);
	AssertInt((int32)CITY_FAN_NONE, (int32)pcFans->Find(0, 0, FN_Wall, 0));

	iGalleys = 0;
	iWith = 0;
	iDucts = 0;
	for (uiRoom = 0; uiRoom < pcCity->GetRooms()->NumRooms(); uiRoom++)
	{
		if (pcCity->GetRooms()->GetRoom(uiRoom)->uiKind != RK_Galley)
		{
			continue;
		}
		iGalleys++;
		for (uiWhich = 0; uiWhich < pcFans->NumIn(uiRoom); uiWhich++)
		{
			if (pcFans->Get(pcFans->GetIn(uiRoom, uiWhich))->uiKind == FN_Wall)
			{
				iWith++;
				break;
			}
			iDucts += (pcFans->Get(pcFans->GetIn(uiRoom, uiWhich))->uiKind == FN_Duct) ? 1 : 0;
		}
	}
	gcLogger.Info2(IntToString(iWith), " of ", IntToString(iGalleys), " galleys have a fan in a wall and ", IntToString(iDucts), " an extractor", NULL);
	AssertTrue(iWith > 0);
	AssertInt(iGalleys, iWith + iDucts);
	AssertInt(iDucts, aiKinds[FN_Duct]);
	return iDucts;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a wall's fan can be seen from one side of it or the other.
//
//////////////////////////////////////////////////////////////////////////
static bool IsFanInWall(CCity* pcCity, SCityFan* psFan)
{
	CCityGrid*			pcGrid;
	const SFinePattern*	psPattern;
	int32				i;

	pcGrid = pcCity->GetGrid();
	psPattern = pcGrid->GetPatterns()->Get(pcGrid->GetPattern(psFan->uiX, psFan->uiY, pcGrid->GetStoreyLevel(psFan->uiX, psFan->uiY, psFan->uiLevel / LEVELS_IN_STOREY)).uiPattern);
	for (i = 0; i < PATTERN_SIZE * PATTERN_SIZE * PATTERN_SIZE; i++)
	{
		if (psPattern->auiKinds[i] == FK_MachineRoomAirConditioner)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Every one in a wall is there to be seen.  A factory's floor, an assembly hall and a workshop have some wherever they have windows, that go while
// somebody works there, and more of them the longer their walls are.
//
//////////////////////////////////////////////////////////////////////////
static void TestFansInWorks(CCity* pcCity)
{
	CCityFans*	pcFans;
	SCityFan*	psFan;
	uint32		ui;
	uint32		uiWindows;
	uint16		uiRoom;
	uint8		uiKind;
	int32		iUnseen;
	int32		iWrong;
	int32		iRooms;
	int32		iFans;
	int32		iIn;

	pcFans = pcCity->GetFans();
	iUnseen = 0;
	for (ui = 0; ui < pcFans->NumFans(); ui++)
	{
		iUnseen += ((pcFans->Get(ui)->uiKind == FN_Wall) && !IsFanInWall(pcCity, pcFans->Get(ui))) ? 1 : 0;
	}
	AssertInt(0, iUnseen);

	iWrong = 0;
	iRooms = 0;
	iFans = 0;
	for (uiRoom = 0; uiRoom < pcCity->GetRooms()->NumRooms(); uiRoom++)
	{
		uiKind = pcCity->GetRooms()->GetRoom(uiRoom)->uiKind;
		uiWindows = pcCity->GetWindows()->NumIn(uiRoom);
		if (((uiKind != RK_FactoryFloor) && (uiKind != RK_Assembly) && (uiKind != RK_Workshop)) || (uiWindows == 0))
		{
			continue;
		}
		iIn = 0;
		for (ui = 0; ui < pcFans->NumIn(uiRoom); ui++)
		{
			psFan = pcFans->Get(pcFans->GetIn(uiRoom, ui));
			iIn += (psFan->uiKind == FN_Wall) ? 1 : 0;
			iWrong += ((psFan->uiKind == FN_Wall) && (psFan->uiSwitch != FS_Work)) ? 1 : 0;
		}
		iWrong += ((iIn == 0) || (iIn > 2 + (int32)uiWindows / 2) || ((uiWindows > 40) && (iIn < 3))) ? 1 : 0;
		iRooms++;
		iFans += iIn;
	}
	gcLogger.Info2(IntToString(iFans), " fans in the walls of ", IntToString(iRooms), " rooms where things are made", NULL);
	AssertTrue(iRooms > 0);
	AssertInt(0, iWrong);
}


//////////////////////////////////////////////////////////////////////////
//
// It speeds up, goes evenly, slows down and stands still, and its blades never jump.
//
//////////////////////////////////////////////////////////////////////////
static void TestFanTurns(CCity* pcCity)
{
	CFansNow	cNow;
	int32		iFastest;
	int32		iSpeed;
	int32		iWas;
	int32		iAt;
	int32		iMoved;
	int32		iWrong;
	uint32		uiTick;

	cNow.Init();
	cNow.Make(pcCity->GetFans(), 1000);
	AssertSize(0, cNow.NumOn());
	iFastest = GetFanFastest(3, pcCity->GetFans()->Get(3)->uiKind);
	AssertInt(0, cNow.GetSpeed(3, 1000));
	AssertInt(cNow.GetTurned(3, 1000), cNow.GetTurned(3, 5000));
	cNow.Switch(3, true, 1000);
	AssertTrue(cNow.IsOn(3));
	AssertSize(1, cNow.NumOn());
	AssertInt(0, cNow.GetSpeed(3, 1000));
	AssertInt(iFastest / 2, cNow.GetSpeed(3, 1000 + FAN_UP / 2));
	AssertInt(iFastest, cNow.GetSpeed(3, 1000 + FAN_UP));
	AssertInt(iFastest, cNow.GetSpeed(3, 90000));
	cNow.Switch(3, true, 1200);		//As it is.
	iAt = cNow.GetTurned(3, 1000);
	iSpeed = 0;
	iWrong = 0;
	for (uiTick = 1001; uiTick < 1500; uiTick++)
	{
		if (uiTick == 1200)
		{
			cNow.Switch(3, false, uiTick);
		}
		if (uiTick == 1230)
		{
			cNow.Switch(3, true, uiTick);		//Before it's still.
		}
		if (uiTick == 1300)
		{
			cNow.Switch(3, false, uiTick);
		}
		iWas = iAt;
		iAt = cNow.GetTurned(3, uiTick);
		iMoved = (iAt - iWas + FAN_ROUND) % FAN_ROUND;
		iWrong += ((iMoved < iSpeed - iFastest / FAN_UP - 3) || (iMoved > iSpeed + iFastest / FAN_UP + 3)) ? 1 : 0;
		iSpeed = iMoved;
	}
	AssertInt(0, iWrong);
	AssertInt(0, iSpeed);
	AssertInt(0, cNow.GetSpeed(3, 1500));
	AssertFalse(cNow.IsOn(3));
	cNow.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsWorkedIn(CCityBehaviour* pcPeople, uint16 uiRoom)
{
	uint16	uiWho;

	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		if (pcPeople->GetWork()->IsWorking(uiWho) && (pcPeople->GetRoomAt(pcPeople->GetPlace(uiWho)) == uiRoom))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Those of works run while somebody works in their room, and stop once nobody does.
//
//////////////////////////////////////////////////////////////////////////
static void TestWorksFans(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	uint32					ui;
	int32					iMinute;
	int32					iWorks;
	int32					iOn;
	int32					iManned;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 13 * 60, (size)AIR_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	iWorks = 0;
	iOn = 0;
	iManned = 0;
	for (iMinute = 0; iMinute < 60; iMinute++)
	{
		TickMinutes(&pSimulation, 1);
		for (ui = 0; ui < pcCity->GetFans()->NumFans(); ui++)
		{
			if (pcCity->GetFans()->Get(ui)->uiSwitch == FS_Work)
			{
				iWorks++;
				if (pcPeople->GetFans()->IsOn(ui))
				{
					iOn++;
					iManned += IsWorkedIn(pcPeople, pcCity->GetFans()->Get(ui)->uiRoom) ? 1 : 0;
				}
			}
		}
	}
	AssertTrue(iOn > 0);
	AssertTrue(iOn < iWorks);
	AssertTrue(iManned * 10 > iOn * 8);		//Each is switched once a minute.
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// What's hot all the time heats its room, what somebody has to be at does only then, and the fans that see to themselves do.
//
//////////////////////////////////////////////////////////////////////////
static void TestInCity(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CCityFans*				pcFans;
	SHeatSource*			psSource;
	SCityFan*				psFan;
	int32					iManned;
	int32					iLit;
	int32					iSpots;
	int32					iWrong;
	int32					iByLight;
	int32					iMinute;
	uint16					uiRoom;
	uint32					uiWindow;
	uint32					ui;
	float32					fBefore;
	int32					i;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 18 * 60, (size)AIR_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	pcFans = pcPeople->GetFans()->GetFans();
	fBefore = 0.0f;

	iManned = 0;
	iSpots = 0;
	iWrong = 0;
	for (ui = 0; ui < pcPeople->GetHeats()->NumSources(); ui++)
	{
		psSource = pcPeople->GetHeats()->Get(ui);
		iWrong += (pcPeople->GetHeats()->Find(psSource->uiX, psSource->uiY, psSource->uiProp, psSource->uiLevel) != HEAT_SOURCE_NONE) ? 0 : 1;
		if (psSource->psKind->bManned)
		{
			iManned++;
			iSpots += (psSource->uiSpot != HOME_SPOTS_NONE) ? 1 : 0;
			continue;
		}
		iWrong += psSource->bOn ? 0 : 1;
		uiRoom = pcPeople->GetAir()->GetCell(psSource->uiCell)->uiRoom;
		iWrong += ((psSource->uiProp == PR_Boiler) && (pcPeople->GetAir()->GetRoomDegrees(uiRoom) < pcPeople->GetAir()->GetOutside() + 1.0f)) ? 1 : 0;
	}
	AssertInt(0, iWrong);
	AssertTrue(iManned > 20);
	AssertTrue(iSpots * 10 > iManned * 8);
	AssertFalse(pcPeople->GetRoomAir()->IsHeatOn(0, 0, PR_WokRange, 0));		//There's none, so nobody's at it.
	AssertTrue(pcPeople->GetRoomAir()->IsHeatOn(0, 0, PR_OilDrum, 0));

	iLit = 0;
	iByLight = 0;
	for (iMinute = 0; iMinute < 120; iMinute++)
	{
		TickMinutes(&pSimulation, 1);
		for (ui = 0; ui < pcPeople->GetHeats()->NumSources(); ui++)
		{
			psSource = pcPeople->GetHeats()->Get(ui);
			iLit += (psSource->psKind->bManned && psSource->bOn) ? 1 : 0;
		}
		for (ui = 0; ui < pcFans->NumFans(); ui++)
		{
			psFan = pcFans->Get(ui);
			iByLight += ((psFan->uiSwitch == FS_Light) && pcPeople->GetFans()->IsOn(ui)) ? 1 : 0;
		}
	}
	AssertTrue(iLit > 20);
	AssertTrue(iLit < iManned * 120 / 2);
	AssertTrue(iByLight > 0);

	//A window that's opened lets the heat out, and one that's shut again keeps it in.
	for (uiWindow = 0; uiWindow < pcCity->GetWindows()->NumWindows(); uiWindow++)
	{
		if ((pcCity->GetWindows()->Get(uiWindow)->uiOpens != 0) && (pcPeople->GetAir()->NumIn(pcCity->GetWindows()->Get(uiWindow)->uiRoom) == 1))
		{
			break;
		}
	}
	AssertTrue(uiWindow < pcCity->GetWindows()->NumWindows());
	ui = pcPeople->GetAir()->GetFirst(pcCity->GetWindows()->Get(uiWindow)->uiRoom);
	for (i = 0; i < 2; i++)
	{
		pcPeople->GetRoomAir()->OpenWindow(uiWindow, i == 1);
		AssertBool(i == 1, pcPeople->GetWindows()->IsOpen(uiWindow));
		pcPeople->GetAir()->SetDegrees(ui, 60.0f);
		TickMinutes(&pSimulation, 10);
		fBefore = (i == 0) ? pcPeople->GetAir()->GetDegrees(ui) : fBefore;
	}
	AssertTrue(pcPeople->GetAir()->GetDegrees(ui) < fBefore);
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestRoomAir(void)
{
	CCity		cCity;
	CRoomAir	cAir;

	BeginTests();

	ObjectsInit();
	cCity.Init();
	MakeCity(&cCity, 1, AIR_TOWN, AIR_TOWN);
	cAir.Init();
	cAir.Make(cCity.GetRooms());
	TestAirCells(&cCity, &cAir);
	TestStairs(&cCity, &cAir);
	TestHeatPasses(&cAir);
	TestWhatCools(&cAir);
	TestOutsideWarms(&cAir);
	cAir.Kill();
	AssertInt(0, TestFansFound(&cCity));
	TestFansInWorks(&cCity);
	TestFanTurns(&cCity);
	TestInCity(&cCity);
	TestWorksFans(&cCity);
	cCity.Kill();
	cCity.Init();
	MakeCity(&cCity, TOWN_OF_EXTRACTORS, AIR_TOWN, AIR_TOWN);
	AssertTrue(TestFansFound(&cCity) > 1);
	cCity.Kill();
	ObjectsKill(false);

	TestStatistics();
}

