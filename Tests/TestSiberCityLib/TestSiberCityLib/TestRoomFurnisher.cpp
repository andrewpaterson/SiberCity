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
#include <string.h>
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/PropBoxes.h"
#include "SiberCityLib/RoomFurnisher.h"
#include "SiberCityLib/RoomSpots.h"
#include "SiberCityLib/TableRows.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define LINES_SEED		4
#define LINES_TOWNS		4


//////////////////////////////////////////////////////////////////////////
//
// How many of a prop a room has, of any design, or places to sleep if it's PR_Max.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountInRoom(CCity* pcCity, size uiRoom, uint16 uiProp)
{
	SCityRoom*	psRoom;
	SCityProp*	psProp;
	size		uiProps;
	int32		iCount;
	int32		x;
	int32		y;

	iCount = 0;
	psRoom = pcCity->GetRooms()->GetRoom(uiRoom);
	for (y = psRoom->uiY; y < psRoom->uiY + psRoom->uiDepth; y++)
	{
		for (x = psRoom->uiX; x < psRoom->uiX + psRoom->uiWidth; x++)
		{
			if (pcCity->GetRooms()->GetCell(x, y, psRoom->uiStorey)->uiRoom != uiRoom)
			{
				continue;
			}
			for (uiProps = pcCity->GetGrid()->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
			{
				if (psProp->uiLevel == pcCity->GetGrid()->GetGroundLevel(x, y) + psRoom->uiStorey * LEVELS_IN_STOREY)
				{
					iCount += (uiProp == PR_Max) ? GetBedPlaces(psProp->uiProp) : ((GetPlainProp(psProp->uiProp) == uiProp) ? 1 : 0);
				}
			}
		}
	}
	return iCount;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int32 CountBeds(CCity* pcCity, SCityHome* psHome)
{
	size	uiRoom;
	int32	iBeds;

	iBeds = 0;
	for (uiRoom = psHome->uiFirstRoom; uiRoom < (size)psHome->uiFirstRoom + psHome->uiRooms; uiRoom++)
	{
		iBeds += CountInRoom(pcCity, uiRoom, PR_Max);
	}
	return iBeds;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's another like it within a game cell along the way it's turned from, facing the same way.
//
//////////////////////////////////////////////////////////////////////////
static bool IsInLine(CCityGrid* pcGrid, int32 x, int32 y, SCityProp* psProp)
{
	SCityProp*	psOther;
	size		uiProps;
	int32		iTurn;
	int32		iAlong;
	int32		iBack;
	int32		i;
	bool		bUpright;	//The line goes north and south.

	iTurn = psProp->uiPlace >> PROP_TURN_SHIFT;
	bUpright = (iTurn & 1) != 0;
	for (i = -1; i <= 1; i++)
	{
		for (uiProps = pcGrid->GetProps(x + (bUpright ? 0 : i), y + (bUpright ? i : 0), &psOther); uiProps > 0; uiProps--)
		{
			iAlong = i * PATTERN_SIZE + ((psOther->uiPlace >> (bUpright ? PROP_PLACE_Y_SHIFT : 0)) & PROP_PLACE_MASK) - ((psProp->uiPlace >> (bUpright ? PROP_PLACE_Y_SHIFT : 0)) & PROP_PLACE_MASK);
			iBack = ((psOther->uiPlace >> (bUpright ? 0 : PROP_PLACE_Y_SHIFT)) & PROP_PLACE_MASK) - ((psProp->uiPlace >> (bUpright ? 0 : PROP_PLACE_Y_SHIFT)) & PROP_PLACE_MASK);
			if ((psOther->uiProp == psProp->uiProp) && (psOther->uiLevel == psProp->uiLevel) && (psOther->uiPlace >> PROP_TURN_SHIFT == iTurn) && (iAlong != 0) && (abs(iAlong) <= PATTERN_SIZE + 1) && (abs(iBack) <= 1))
			{
				return true;
			}
			psOther++;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void CountInLines(CCity* pcCity, uint16 uiProp, int32* piAll, int32* piInLine)
{
	SCityProp*	psProp;
	size		uiProps;
	int32		x;
	int32		y;

	for (y = 1; y < pcCity->GetGrid()->GetDepth() - 1; y++)
	{
		for (x = 1; x < pcCity->GetGrid()->GetWidth() - 1; x++)
		{
			for (uiProps = pcCity->GetGrid()->GetProps(x, y, &psProp); uiProps > 0; uiProps--)
			{
				if (psProp->uiProp == uiProp)
				{
					(*piAll)++;
					*piInLine += IsInLine(pcCity->GetGrid(), x, y, psProp) ? 1 : 0;
				}
				psProp++;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Most of what there are many of is next to another like it, but not all.  No town has some of everything, so it's of a few.
//
//////////////////////////////////////////////////////////////////////////
static void TestRoomFurnisherLines(void)
{
	static const uint16	auiProps[] = {PR_GameCabinet, PR_Conveyor, PR_AssemblyBench};
	static const int32	aiPercents[] = {85, 80, 80};
	CCity				cCity;
	int32				aiAll[NUM_ROWS(auiProps)];
	int32				aiInLine[NUM_ROWS(auiProps)];
	uint32				uiSeed;
	size				ui;

	memset(aiAll, 0, sizeof(aiAll));
	memset(aiInLine, 0, sizeof(aiInLine));
	for (uiSeed = LINES_SEED; uiSeed < LINES_SEED + LINES_TOWNS; uiSeed++)
	{
		cCity.Init();
		MakeCity(&cCity, uiSeed, 192, 160);
		for (ui = 0; ui < NUM_ROWS(auiProps); ui++)
		{
			CountInLines(&cCity, auiProps[ui], &aiAll[ui], &aiInLine[ui]);
		}
		cCity.Kill();
	}
	for (ui = 0; ui < NUM_ROWS(auiProps); ui++)
	{
		gcLogger.Info2("Of ", IntToString(aiAll[ui]), " of prop ", IntToString(auiProps[ui]), ", ", IntToString(aiInLine[ui]), " are in a line", NULL);
		AssertTrue(aiAll[ui] >= 8);
		AssertTrue(aiInLine[ui] * 100 > aiAll[ui] * aiPercents[ui]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Another design of something is put and used as the plain one is, so it takes up the same.  What's flat is no higher than
// can be walked over.
//
//////////////////////////////////////////////////////////////////////////
static void TestRoomFurnisherDesigns(void)
{
	static const uint16	auiPlain[] = {PR_Sofa, PR_Armchair, PR_SingleBed, PR_KitchenTable, PR_KitchenChair, PR_Wardrobe, PR_StudyDesk, PR_Fridge, PR_Television};
	CPropTable			cProps;
	uint16				uiProp;
	size				ui;
	int32				iPick;
	int32				iDesigns;

	cProps.Init();
	iDesigns = 0;
	for (ui = 0; ui < sizeof(auiPlain) / sizeof(uint16); ui++)
	{
		AssertShort(auiPlain[ui], GetPropDesign(auiPlain[ui], 0));
		AssertShort(auiPlain[ui], GetPlainProp(auiPlain[ui]));
		AssertTrue(GetPropDesign(auiPlain[ui], 1) != auiPlain[ui]);
		for (iPick = 0; iPick < 12; iPick++)
		{
			uiProp = GetPropDesign(auiPlain[ui], iPick);
			AssertShort(auiPlain[ui], GetPlainProp(uiProp));
			AssertInt(0, memcmp(cProps.Get(uiProp)->asCells, cProps.Get(auiPlain[ui])->asCells, sizeof(cProps.Get(uiProp)->asCells)));
			iDesigns += ((iPick > 0) && (uiProp != auiPlain[ui]) && (GetPropDesign(auiPlain[ui], iPick - 1) == uiProp - 1)) ? 1 : 0;
		}
	}
	AssertTrue(iDesigns > 0);
	AssertInt(PR_Toilet, GetPropDesign(PR_Toilet, 5));
	AssertInt(PR_Toilet, GetPlainProp(PR_Toilet));
	AssertInt(1, GetBedPlaces(PR_SingleBed3));
	AssertInt(0, GetBedPlaces(PR_Sofa2));

	for (uiProp = PR_RugStripes; uiProp <= PR_FoodTray; uiProp++)
	{
		AssertTrue(IsFlat(uiProp));
		AssertInt(1, cProps.Get(uiProp)->iHeight);
	}
	AssertFalse(IsFlat(PR_RugStripes - 1));
	AssertFalse(IsFlat(PR_FoodTray + 1));
	cProps.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every home has somewhere to sleep for all who live there.
//
//////////////////////////////////////////////////////////////////////////
static void TestRoomFurnisherBeds(void)
{
	CCity		cCity;
	SCityHome*	psHome;
	size		ui;
	int32		iShort;
	int32		iNone;

	cCity.Init();
	MakeCity(&cCity, 4, 192, 160);
	AssertTrue(cCity.GetRooms()->NumHomes() > 50);
	AssertTrue(cCity.GetMade()->uiFurnishings > cCity.GetRooms()->NumRooms() * 2);
	iShort = 0;
	iNone = 0;
	for (ui = 0; ui < cCity.GetRooms()->NumHomes(); ui++)
	{
		psHome = cCity.GetRooms()->GetHome(ui);
		iShort += (CountBeds(&cCity, psHome) < psHome->uiBeds) ? 1 : 0;
		iNone += (IsHomeKind(psHome->uiKind) && (psHome->uiBeds == 0)) ? 1 : 0;
	}
	AssertInt(0, iShort);
	AssertInt(0, iNone);
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What a room's to have one of it has no more of, and whoever lives in one big room can cook in it, over a shop as well.
//
//////////////////////////////////////////////////////////////////////////
static void TestRoomFurnisherOnce(void)
{
	CCity		cCity;
	SCityRoom*	psRoom;
	size		ui;
	int32		iTwice;
	int32		iLobbies;
	int32		iOpenPlan;
	int32		iNoCooker;

	cCity.Init();
	MakeCity(&cCity, 1, 384, 384);
	iTwice = 0;
	iLobbies = 0;
	iOpenPlan = 0;
	iNoCooker = 0;
	for (ui = 0; ui < cCity.GetRooms()->NumRooms(); ui++)
	{
		psRoom = cCity.GetRooms()->GetRoom(ui);
		if (psRoom->uiKind == RK_Lobby)
		{
			iLobbies++;
			iTwice += (CountInRoom(&cCity, ui, PR_Letterboxes) > 1) ? 1 : 0;
		}
		if (psRoom->uiKind == RK_OpenPlan)
		{
			iOpenPlan++;
			iNoCooker += (CountInRoom(&cCity, ui, PR_Cooker) == 0) ? 1 : 0;
		}
	}
	AssertInt(0, iTwice);
	AssertTrue(iNoCooker * 10 < iOpenPlan);		//One may have no room for it by the sink.
	AssertTrue(iLobbies > 40);
	AssertTrue(iOpenPlan > 10);
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Once it's all there, every door of a room can still be walked to from the
// others, past everything in it.
//
//////////////////////////////////////////////////////////////////////////
static void TestRoomFurnisherWays(void)
{
	CCity		cCity;
	CRoomFloor	cFloor;
	SCityRoom*	psRoom;
	size		uiRoom;
	size		ui;
	int32		iShut;
	int32		iDoorless;

	cCity.Init();
	MakeCity(&cCity, 2, 192, 160);
	cFloor.Init(cCity.GetGrid(), cCity.GetRooms());
	iShut = 0;
	iDoorless = 0;
	for (uiRoom = 0; uiRoom < cCity.GetRooms()->NumRooms(); uiRoom++)
	{
		psRoom = cCity.GetRooms()->GetRoom(uiRoom);
		if ((psRoom->uiKind == RK_Core) || (psRoom->uiKind == RK_None) || (psRoom->uiCells == 0))
		{
			continue;
		}
		cFloor.Load(uiRoom);
		if (cFloor.NumDoors() == 0)
		{
			iDoorless += (psRoom->uiKind == RK_Store) ? 0 : 1;	//One may be shut up.
			continue;
		}
		cFloor.Reach(cFloor.GetDoor(0));
		for (ui = 0; ui < cFloor.NumDoors(); ui++)
		{
			iShut += cFloor.IsReached(cFloor.GetDoor(ui)) ? 0 : 1;
		}
	}
	AssertInt(0, iShut);
	AssertInt(0, iDoorless);
	cFloor.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Places in a room that are reached on one of two floors and not on the other.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountDifferent(CRoomFloor* pcFirst, CRoomFloor* pcSecond, SCityRoom* psRoom)
{
	SInt32Vec2	sPlace;
	int32		iDifferent;
	int32		x;
	int32		y;

	iDifferent = 0;
	for (y = psRoom->uiY * PATTERN_SIZE; y < (psRoom->uiY + psRoom->uiDepth) * PATTERN_SIZE; y++)
	{
		for (x = psRoom->uiX * PATTERN_SIZE; x < (psRoom->uiX + psRoom->uiWidth) * PATTERN_SIZE; x++)
		{
			sPlace.Init(x, y);
			iDifferent += (pcFirst->IsReached(sPlace) != pcSecond->IsReached(sPlace)) ? 1 : 0;
		}
	}
	return iDifferent;
}


//////////////////////////////////////////////////////////////////////////
//
// What's put on a room's floor is in the way there and nowhere else, until
// it's taken away.
//
//////////////////////////////////////////////////////////////////////////
static void TestRoomFloorPut(void)
{
	CCity		cCity;
	CRoomFloor	cFloor;
	SInt32Vec2	sPlace;
	SInt32Vec2	sNext;
	size		uiRoom;
	bool		bFound;

	cCity.Init();
	MakeCity(&cCity, 2, 128, 96);
	cFloor.Init(cCity.GetGrid(), cCity.GetRooms());
	bFound = false;
	for (uiRoom = 0; !bFound && (uiRoom < cCity.GetRooms()->NumRooms()); uiRoom++)
	{
		if (cCity.GetRooms()->GetRoom(uiRoom)->uiKind == RK_Corridor)
		{
			cFloor.Load(uiRoom);
			bFound = cFloor.NumDoors() > 1;
		}
	}
	AssertTrue(bFound);

	sPlace = cFloor.GetDoor(0);
	AssertTrue(cFloor.CanStand(sPlace));
	AssertTrue(cFloor.CanPut(PR_KitchenStool, 0, sPlace));
	cFloor.Put(PR_KitchenStool, 0, sPlace);
	AssertBool(false, cFloor.CanStand(sPlace));
	AssertBool(false, cFloor.IsFree(sPlace));
	AssertBool(false, cFloor.CanPut(PR_KitchenStool, 0, sPlace));
	AssertTrue(cFloor.FindStand(sPlace, &sNext));
	AssertTrue(cFloor.CanStand(sNext));
	AssertTrue((abs(sNext.x - sPlace.x) >= 2) || (abs(sNext.y - sPlace.y) >= 2));
	cFloor.Reach(sPlace);
	AssertBool(false, cFloor.IsReached(cFloor.GetDoor(1)));	//Nobody's there to start from.
	cFloor.Put(PR_KitchenStool, 0, sPlace, false);
	cFloor.Reach(sPlace);
	AssertTrue(cFloor.IsReached(cFloor.GetDoor(1)));
	sPlace.Init(-1, -1);
	AssertBool(false, cFloor.IsFree(sPlace));
	AssertBool(false, cFloor.IsReached(sPlace));
	cFloor.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many places on what's loaded aren't reached from one, or are and
// shouldn't be, looked for here a place and a side at a time.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountWronglyReached(CRoomFloor* pcFloor, SInt32Vec2 sCorner, SInt32Vec2 sSize, SInt32Vec2 sFrom, bool bSqueeze)
{
	CArrayTemplate<SInt32Vec2>	asFound;
	CArrayTemplate<uint8>		auiFound;
	SInt32Vec2					sPlace;
	size						ui;
	uint8*						puiFound;
	int32						iSide;
	int32						iWrong;
	int32						x;
	int32						y;

	pcFloor->Reach(sFrom, bSqueeze);
	asFound.Init();
	InitFilled(&auiFound, (size)sSize.x * sSize.y, (uint8)0);
	if (bSqueeze ? pcFloor->IsFree(sFrom) : pcFloor->CanStand(sFrom))
	{
		*auiFound.Get((size)(sFrom.y - sCorner.y) * sSize.x + sFrom.x - sCorner.x) = 1;
		asFound.Add(&sFrom);
	}
	for (ui = 0; ui < asFound.NumElements(); ui++)
	{
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			sPlace = GetSideStep((ECitySide)iSide);
			sPlace.Init(asFound.Get(ui)->x + sPlace.x, asFound.Get(ui)->y + sPlace.y);
			if (bSqueeze ? pcFloor->IsFree(sPlace) : pcFloor->CanStand(sPlace))
			{
				puiFound = auiFound.Get((size)(sPlace.y - sCorner.y) * sSize.x + sPlace.x - sCorner.x);
				if (*puiFound == 0)
				{
					*puiFound = 1;
					asFound.Add(&sPlace);
				}
			}
		}
	}
	iWrong = 0;
	for (y = 0; y < sSize.y; y++)
	{
		for (x = 0; x < sSize.x; x++)
		{
			sPlace.Init(sCorner.x + x, sCorner.y + y);
			iWrong += (pcFloor->IsReached(sPlace) == (*auiFound.Get((size)y * sSize.x + x) != 0)) ? 0 : 1;
		}
	}
	auiFound.Kill();
	asFound.Kill();
	return iWrong;
}


//////////////////////////////////////////////////////////////////////////
//
// Someone can stand where all nine places they take up are free, and what's
// reached is what can be walked or squeezed to, in rooms and whole storeys.
//
//////////////////////////////////////////////////////////////////////////
static void TestRoomFloorReach(void)
{
	CCity		cCity;
	CRoomFloor	cFloor;
	SCityRoom*	psRoom;
	CInt32Rect*	pcRect;
	SInt32Vec2	sCorner;
	SInt32Vec2	sSize;
	SInt32Vec2	sPlace;
	size		uiRoom;
	size		uiLot;
	int32		iRooms;
	int32		iStoreys;
	int32		iWrong;
	int32		iUnlike;
	int32		iFree;
	int32		x;
	int32		y;
	int32		i;

	cCity.Init();
	MakeCity(&cCity, 2, 128, 96);
	cFloor.Init(cCity.GetGrid(), cCity.GetRooms());
	iRooms = 0;
	iWrong = 0;
	iUnlike = 0;
	for (uiRoom = 0; uiRoom < cCity.GetRooms()->NumRooms(); uiRoom += 5)
	{
		cFloor.Load(uiRoom);
		if (cFloor.NumDoors() == 0)
		{
			continue;
		}
		psRoom = cCity.GetRooms()->GetRoom(uiRoom);
		sCorner.Init(psRoom->uiX * PATTERN_SIZE, psRoom->uiY * PATTERN_SIZE);
		sSize.Init(psRoom->uiWidth * PATTERN_SIZE, psRoom->uiDepth * PATTERN_SIZE);
		for (y = -1; y <= sSize.y; y++)
		{
			for (x = -1; x <= sSize.x; x++)
			{
				iFree = 0;
				for (i = 0; i < 9; i++)
				{
					sPlace.Init(sCorner.x + x + i % 3 - 1, sCorner.y + y + i / 3 - 1);
					iFree += cFloor.IsFree(sPlace) ? 1 : 0;
				}
				sPlace.Init(sCorner.x + x, sCorner.y + y);
				iUnlike += (cFloor.CanStand(sPlace) == (iFree == 9)) ? 0 : 1;
			}
		}
		iWrong += CountWronglyReached(&cFloor, sCorner, sSize, cFloor.GetDoor(0), false);
		iWrong += CountWronglyReached(&cFloor, sCorner, sSize, cFloor.GetDoor(0), true);
		iRooms++;
	}
	AssertTrue(iRooms > 50);
	AssertInt(0, iUnlike);
	AssertInt(0, iWrong);

	iStoreys = 0;
	for (uiLot = 0; uiLot < cCity.GetLayout()->GetLots()->NumElements(); uiLot += 3)
	{
		pcRect = cCity.GetRooms()->GetRect(uiLot);
		sCorner.Init(pcRect->GetLeft() * PATTERN_SIZE, pcRect->GetTop() * PATTERN_SIZE);
		sSize.Init(pcRect->GetWidth() * PATTERN_SIZE, pcRect->GetHeight() * PATTERN_SIZE);
		for (i = 0; i < 2; i++)
		{
			cFloor.LoadStorey(uiLot, i);
			sPlace.Init(sCorner.x + sSize.x / 2, sCorner.y + sSize.y / 2);
			if (cFloor.FindStand(sPlace, &sPlace))
			{
				iWrong += CountWronglyReached(&cFloor, sCorner, sSize, sPlace, false);
				iWrong += CountWronglyReached(&cFloor, sCorner, sSize, sPlace, true);
				iStoreys++;
			}
		}
	}
	AssertTrue(iStoreys > 5);
	AssertInt(0, iWrong);
	cFloor.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Someone can stand where all nine fine cells round them are free, what's nearest
// is what's found by trying everywhere, and what's reached goes on until there's no
// more beside it, on a room's floor and on a whole storey's.
//
//////////////////////////////////////////////////////////////////////////
static void TestRoomFloorEverywhere(void)
{
	CCity		cCity;
	CRoomFloor	cFloor;
	CInt32Rect*	pcRect;
	SCityRoom*	psRoom;
	SInt32Vec2	sNear;
	SInt32Vec2	sPlace;
	SInt32Vec2	sNext;
	SInt32Vec2	sFound;
	SInt32Vec2	sStep;
	bool		bAll;
	bool		bOn;
	size		uiRoom;
	int32		iRooms;
	int32		iWrongStand;
	int32		iWrongNearest;
	int32		iWrongReached;
	int32		iReached;
	int32		iLeast;
	int32		iSide;
	int32		iTry;
	int32		x;
	int32		y;
	int32		i;

	cCity.Init();
	MakeCity(&cCity, 2, 128, 96);
	cFloor.Init(cCity.GetGrid(), cCity.GetRooms());
	iRooms = 0;
	iWrongStand = 0;
	iWrongNearest = 0;
	iWrongReached = 0;
	iReached = 0;
	for (uiRoom = 0; (uiRoom < cCity.GetRooms()->NumRooms()) && (iRooms < 200); uiRoom += 3)
	{
		psRoom = cCity.GetRooms()->GetRoom(uiRoom);
		if (psRoom->uiCells == 0)
		{
			continue;
		}
		iRooms++;
		pcRect = cCity.GetRooms()->GetRect(psRoom->uiLot);
		sNear.Init(psRoom->uiX * PATTERN_SIZE + 3, psRoom->uiY * PATTERN_SIZE + 5);
		for (iTry = 0; iTry < 3; iTry++)
		{
			if (iTry == 0)
			{
				cFloor.Load(uiRoom);
			}
			else
			{
				cFloor.LoadStorey(psRoom->uiLot, psRoom->uiStorey);
			}
			if (!cFloor.FindStand(sNear, &sFound))
			{
				continue;
			}
			cFloor.Reach(sFound, iTry == 2);
			iWrongReached += cFloor.IsReached(sFound) ? 0 : 1;
			iLeast = INT32_MAX;
			for (y = pcRect->GetTop() * PATTERN_SIZE - 1; y <= (pcRect->GetTop() + pcRect->GetHeight()) * PATTERN_SIZE; y++)
			{
				for (x = pcRect->GetLeft() * PATTERN_SIZE - 1; x <= (pcRect->GetLeft() + pcRect->GetWidth()) * PATTERN_SIZE; x++)
				{
					sPlace.Init(x, y);
					bAll = true;
					for (i = 0; i < 9; i++)
					{
						sNext.Init(x + i % 3 - 1, y + i / 3 - 1);
						bAll = bAll && cFloor.IsFree(sNext);
					}
					iWrongStand += (bAll != cFloor.CanStand(sPlace)) ? 1 : 0;
					iLeast = bAll ? Lesser(iLeast, abs(x - sNear.x) + abs(y - sNear.y)) : iLeast;
					if (!cFloor.IsReached(sPlace))
					{
						continue;
					}
					iReached++;
					iWrongReached += ((iTry == 2) ? cFloor.IsFree(sPlace) : bAll) ? 0 : 1;
					for (iSide = 0; iSide < CS_Max; iSide++)
					{
						sStep = GetSideStep((ECitySide)iSide);
						sNext.Init(x + sStep.x, y + sStep.y);
						bOn = (iTry == 2) ? cFloor.IsFree(sNext) : cFloor.CanStand(sNext);
						iWrongReached += (bOn != cFloor.IsReached(sNext)) ? 1 : 0;
					}
				}
			}
			iWrongNearest += (abs(sFound.x - sNear.x) + abs(sFound.y - sNear.y) != iLeast) ? 1 : 0;
		}
	}
	AssertTrue(iRooms > 100);
	AssertInt(0, iWrongStand);
	AssertInt(0, iWrongNearest);
	AssertInt(0, iWrongReached);
	AssertTrue(iReached > 100000);
	cFloor.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What's reached past something that's just been put is what's found by walking
// the whole room again, whether or not that's cut some of it off.
//
//////////////////////////////////////////////////////////////////////////
static void TestRoomFloorReachPast(void)
{
	static const uint16	auiProps[] = {PR_KitchenStool, PR_Sofa, PR_Mattress, PR_BunkBed, PR_SchoolDesk};
	CCity		cCity;
	CRoomFloor	cPast;
	CRoomFloor	cWhole;
	CRandom		cRandom;
	SCityRoom*	psRoom;
	SInt32Vec2	sPlace;
	SInt32Vec2	sSize;
	SInt32Vec2	sCheck;
	size		uiRoom;
	uint16		uiProp;
	uint8		uiTurn;
	bool		bKeep;
	bool		bBefore;
	bool		bCut;
	int32		iPut;
	int32		iCutOff;
	int32		iTakenAway;
	int32		iWrong;
	int32		iTry;
	int32		x;
	int32		y;

	cCity.Init();
	MakeCity(&cCity, 2, 128, 96);
	cPast.Init(cCity.GetGrid(), cCity.GetRooms());
	cWhole.Init(cCity.GetGrid(), cCity.GetRooms());
	cRandom.Init(11);
	iPut = 0;
	iCutOff = 0;
	iTakenAway = 0;
	iWrong = 0;
	for (uiRoom = 0; (uiRoom < cCity.GetRooms()->NumRooms()) && (iPut < 3000); uiRoom++)
	{
		psRoom = cCity.GetRooms()->GetRoom(uiRoom);
		if ((psRoom->uiKind == RK_Core) || (psRoom->uiKind == RK_None) || (psRoom->uiCells < 6))
		{
			continue;
		}
		cPast.Load(uiRoom);
		cWhole.Load(uiRoom);
		if (cPast.NumDoors() == 0)
		{
			continue;
		}
		cPast.Reach(cPast.GetDoor(0));
		cWhole.Reach(cWhole.GetDoor(0));
		for (iTry = 0; iTry < 60; iTry++)
		{
			uiProp = auiProps[cRandom.Next(0, sizeof(auiProps) / sizeof(uint16) - 1)];
			uiTurn = (uint8)cRandom.Next(0, 3);
			sPlace.Init(cRandom.Next(psRoom->uiX * PATTERN_SIZE, (psRoom->uiX + psRoom->uiWidth) * PATTERN_SIZE - 1), cRandom.Next(psRoom->uiY * PATTERN_SIZE, (psRoom->uiY + psRoom->uiDepth) * PATTERN_SIZE - 1));
			if (!cPast.CanPut(uiProp, uiTurn, sPlace))
			{
				continue;
			}
			bKeep = cRandom.Next(0, 99) < 40;
			sSize = cCity.GetGrid()->GetPropTable()->Get(uiProp)->asSizes[uiTurn];
			cPast.KeepReached();
			cPast.Put(uiProp, uiTurn, sPlace);
			cPast.ReachPast(cPast.GetDoor(0), sPlace, sSize);
			cWhole.Put(uiProp, uiTurn, sPlace);
			bCut = false;
			for (y = psRoom->uiY * PATTERN_SIZE; y < (psRoom->uiY + psRoom->uiDepth) * PATTERN_SIZE; y++)
			{
				for (x = psRoom->uiX * PATTERN_SIZE; x < (psRoom->uiX + psRoom->uiWidth) * PATTERN_SIZE; x++)
				{
					sCheck.Init(x, y);
					bBefore = cWhole.IsReached(sCheck);
					bCut = bCut || (bBefore && cWhole.CanStand(sCheck) && !cPast.IsReached(sCheck));
				}
			}
			cWhole.Reach(cWhole.GetDoor(0));
			if (!bKeep)
			{
				//Compared as it was with it there, and then as it is without.
				iWrong += CountDifferent(&cPast, &cWhole, psRoom);
				cPast.Put(uiProp, uiTurn, sPlace, false);
				cPast.PutBackReached();
				cWhole.Put(uiProp, uiTurn, sPlace, false);
				cWhole.Reach(cWhole.GetDoor(0));
				iTakenAway++;
			}
			iWrong += CountDifferent(&cPast, &cWhole, psRoom);
			iCutOff += bCut ? 1 : 0;
			iPut++;
		}
	}
	AssertInt(0, iWrong);
	AssertTrue(iPut > 1000);
	AssertTrue(iCutOff > 20);
	AssertTrue(iTakenAway > 100);
	cRandom.Kill();
	cWhole.Kill();
	cPast.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestBedPlaces(void)
{
	AssertInt(1, GetBedPlaces(PR_Mattress));
	AssertInt(2, GetBedPlaces(PR_BunkBed));
	AssertInt(0, GetBedPlaces(PR_Sofa));
}


//////////////////////////////////////////////////////////////////////////
//
// How many of one city's regions haven't the same props in the same order as another's, and how many of its homes haven't as many beds.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountUnlike(CCity* pcCity, CCity* pcOther)
{
	CArrayTemplate<SCityProp>*	pasProps;
	CArrayTemplate<SCityProp>*	pasOthers;
	size						ui;
	int32						iUnlike;

	iUnlike = 0;
	for (ui = 0; ui < pcCity->GetGrid()->NumRegions(); ui++)
	{
		pasProps = &pcCity->GetGrid()->GetRegion(ui)->asProps;
		pasOthers = &pcOther->GetGrid()->GetRegion(ui)->asProps;
		iUnlike += ((pasProps->NumElements() == pasOthers->NumElements()) && (memcmp(pasProps->GetData(), pasOthers->GetData(), pasProps->NumElements() * sizeof(SCityProp)) == 0)) ? 0 : 1;
	}
	for (ui = 0; ui < pcCity->GetRooms()->NumHomes(); ui++)
	{
		iUnlike += (pcCity->GetRooms()->GetHome(ui)->uiBeds == pcOther->GetRooms()->GetHome(ui)->uiBeds) ? 0 : 1;
	}
	return iUnlike;
}


//////////////////////////////////////////////////////////////////////////
//
// However many threads furnish a city's rooms, the same things are in the same places.
//
//////////////////////////////////////////////////////////////////////////
static void TestRoomFurnisherThreads(void)
{
	static const int32	aiThreads[] = {2, 8};
	CCity				cAlone;
	CCity				cShared;
	size				ui;

	cAlone.Init();
	MakeCity(&cAlone, 3, 192, 160);
	cShared.Init();
	for (ui = 0; ui < NUM_ROWS(aiThreads); ui++)
	{
		MakeCity(&cShared, 3, 192, 160, CITY_RELIEF, aiThreads[ui]);
		AssertInt((int32)cAlone.GetMade()->uiFurnishings, (int32)cShared.GetMade()->uiFurnishings);
		AssertInt((int32)cAlone.GetRooms()->NumHomes(), (int32)cShared.GetRooms()->NumHomes());
		AssertInt(0, CountUnlike(&cAlone, &cShared));
	}
	cShared.Kill();
	cAlone.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How far the back of a seat, its highest cells, is on a side of its middle, in halves of a fine cell and for all of those cells.
// None if it hasn't one.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetBackFar(CPropTable* pcProps, uint16 uiProp, uint8 uiTurn, uint8 uiSide)
{
	const SPropShape*	psShape;
	SInt32Vec2			sSize;
	SInt32Vec2			sStep;
	int32				iFar;
	int32				x;
	int32				y;

	psShape = pcProps->Get(uiProp);
	sSize = psShape->asSizes[uiTurn];
	sStep = GetSideStep((ECitySide)uiSide);
	iFar = 0;
	for (y = 0; y < sSize.y; y++)
	{
		for (x = 0; x < sSize.x; x++)
		{
			if (pcProps->GetKind(uiProp, uiTurn, x, y, psShape->iHeight - 1) != FK_Air)
			{
				iFar += (x * 2 + 1 - sSize.x) * sStep.x + (y * 2 + 1 - sSize.y) * sStep.y;
			}
		}
	}
	return iFar;
}


//////////////////////////////////////////////////////////////////////////
//
// A seat's back is on the side that it's turned to, whichever that is, so that whoever sits on it has it behind them.
//
//////////////////////////////////////////////////////////////////////////
static void TestSeatBacks(void)
{
	static const uint16	auiSeats[] = {PR_KitchenChair, PR_KitchenChair2, PR_KitchenChair3, PR_SteelChair, PR_SwivelChair, PR_HighBackedChair, PR_Armchair, PR_Armchair2, PR_Armchair3, PR_Sofa, PR_BoothBench, PR_WaitingBench, PR_BarberChair, PR_Toilet};
	CPropTable			cProps;
	uint8				uiTurn;
	size				ui;

	cProps.Init();
	for (ui = 0; ui < NUM_ROWS(auiSeats); ui++)
	{
		for (uiTurn = 0; uiTurn < PATTERN_TURNS; uiTurn++)
		{
			AssertTrue(GetBackFar(&cProps, auiSeats[ui], uiTurn, uiTurn) > 0);
		}
	}
	cProps.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody sits with the back of their seat before them, between them and whatever they're sitting at.
//
//////////////////////////////////////////////////////////////////////////
static void TestSatTheRightWay(void)
{
	STestCity					sCity;
	CRoomSpots					cSpots;
	CCityGrid*					pcGrid;
	CArrayTemplate<SRoomSpot>	asSpots;
	SRoomSpot*					psSpot;
	SCityProp*					psProp;
	SInt32Vec2					sCell;
	uint16						uiRoom;
	size						uiProps;
	size						ui;
	int32						iTried;
	int32						iWrong;

	InitTestCity(&sCity, 3, 192, 160);
	pcGrid = sCity.cCity.GetGrid();
	cSpots.Init(pcGrid, sCity.cCity.GetRooms(), &sCity.cWays);
	asSpots.Init();
	for (uiRoom = 0; uiRoom < (uint16)sCity.cCity.GetRooms()->NumRooms(); uiRoom++)
	{
		cSpots.Find(&asSpots, uiRoom);
	}
	iTried = 0;
	iWrong = 0;
	for (ui = 0; ui < asSpots.NumElements(); ui++)
	{
		psSpot = asSpots.Get(ui);
		if ((psSpot->uiUse != SU_Sit) || (psSpot->uiProp != PR_SwivelChair))
		{
			continue;
		}
		sCell.Init(psSpot->sBody.x / (PATTERN_SIZE * WALK_UNITS), psSpot->sBody.y / (PATTERN_SIZE * WALK_UNITS));
		for (uiProps = pcGrid->GetProps(sCell.x, sCell.y, &psProp); uiProps > 0; uiProps--, psProp++)
		{
			if ((psProp->uiProp == PR_SwivelChair) && (psProp->uiLevel == pcGrid->GetStoreyLevel(sCell.x, sCell.y, GetPlaceStorey(psSpot->sPlace))))
			{
				iTried++;
				iWrong += (GetBackFar(pcGrid->GetPropTable(), PR_SwivelChair, (uint8)(psProp->uiPlace >> PROP_TURN_SHIFT), psSpot->uiBodyFacing) < 0) ? 0 : 1;
			}
		}
	}
	AssertTrue(iTried > 100);
	AssertInt(0, iWrong);
	asSpots.Kill();
	cSpots.Kill();
	KillTestCity(&sCity);
}


//////////////////////////////////////////////////////////////////////////
//
// Something in a room.
//
//////////////////////////////////////////////////////////////////////////
struct SRoomThing
{
	SInt32Vec2	sPlace;		//Its north west in fine cells.
	uint16		uiProp;		//Of any design.
	uint8		uiTurn;
};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void FindRoomThings(CCity* pcCity, size uiRoom, CArrayTemplate<SRoomThing>* pasDest)
{
	SCityRoom*	psRoom;
	SCityProp*	psProp;
	SRoomThing	sThing;
	size		uiProps;
	int32		x;
	int32		y;

	pasDest->ReInit();
	psRoom = pcCity->GetRooms()->GetRoom(uiRoom);
	for (y = psRoom->uiY; y < psRoom->uiY + psRoom->uiDepth; y++)
	{
		for (x = psRoom->uiX; x < psRoom->uiX + psRoom->uiWidth; x++)
		{
			if (pcCity->GetRooms()->GetCell(x, y, psRoom->uiStorey)->uiRoom != uiRoom)
			{
				continue;
			}
			for (uiProps = pcCity->GetGrid()->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
			{
				if (psProp->uiLevel == pcCity->GetGrid()->GetGroundLevel(x, y) + psRoom->uiStorey * LEVELS_IN_STOREY)
				{
					sThing.uiProp = GetPlainProp(psProp->uiProp);
					sThing.uiTurn = (uint8)(psProp->uiPlace >> PROP_TURN_SHIFT);
					sThing.sPlace.Init(x * PATTERN_SIZE + (psProp->uiPlace & PROP_PLACE_MASK), y * PATTERN_SIZE + ((psProp->uiPlace >> PROP_PLACE_Y_SHIFT) & PROP_PLACE_MASK));
					pasDest->Add(&sThing);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Fine cells from it to the nearest of another kind, the longer way of the two, or a big number if there's none.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetFarFrom(CArrayTemplate<SRoomThing>* pasThings, SRoomThing* psThing, uint16 uiProp)
{
	SRoomThing*	psOther;
	size		ui;
	int32		iFar;

	iFar = 1000000;
	for (ui = 0; ui < pasThings->NumElements(); ui++)
	{
		psOther = pasThings->Get(ui);
		if (psOther->uiProp == uiProp)
		{
			iFar = Lesser(iFar, Greater(abs(psOther->sPlace.x - psThing->sPlace.x), abs(psOther->sPlace.y - psThing->sPlace.y)));
		}
	}
	return iFar;
}


//////////////////////////////////////////////////////////////////////////
//
// The lifts of a garage: in one row, turned the same way, with a gap between each and the next, and something's on one of them.
// Returns how many there are.
//
//////////////////////////////////////////////////////////////////////////
static int32 CheckBays(CArrayTemplate<SRoomThing>* pasThings, int32* piWrong)
{
	SRoomThing*	psFirst;
	SRoomThing*	psThing;
	size		ui;
	int32		iBays;
	int32		iFull;
	int32		iAlong;
	bool		bAcross;	//They're one beside the other from north to south.

	psFirst = NULL;
	iBays = 0;
	iFull = 0;
	for (ui = 0; ui < pasThings->NumElements(); ui++)
	{
		psThing = pasThings->Get(ui);
		if ((psThing->uiProp != PR_VehicleLift) && (psThing->uiProp != PR_VehicleLiftVan) && (psThing->uiProp != PR_VehicleLiftEmpty))
		{
			continue;
		}
		iBays++;
		iFull += (psThing->uiProp != PR_VehicleLiftEmpty) ? 1 : 0;
		if (psFirst == NULL)
		{
			psFirst = psThing;
			continue;
		}
		bAcross = (psThing->uiTurn & 1) == 0;
		iAlong = abs(bAcross ? (psThing->sPlace.y - psFirst->sPlace.y) : (psThing->sPlace.x - psFirst->sPlace.x)) >> PATTERN_SHIFT;
		*piWrong += (psThing->uiTurn != psFirst->uiTurn) ? 1 : 0;
		*piWrong += (((bAcross ? psThing->sPlace.x : psThing->sPlace.y) >> PATTERN_SHIFT) != ((bAcross ? psFirst->sPlace.x : psFirst->sPlace.y) >> PATTERN_SHIFT)) ? 1 : 0;
		*piWrong += ((iAlong < 2) || ((iAlong & 1) != 0)) ? 1 : 0;
	}
	*piWrong += ((iBays > 0) && (iFull == 0)) ? 1 : 0;
	return iBays;
}


//////////////////////////////////////////////////////////////////////////
//
// What's used with something else stands by it: a queue's rail before a counter, a screen at a bed and an arm at a conveyor.  A garage's
// lifts are bays, and all but the smallest garages have one.
//
//////////////////////////////////////////////////////////////////////////
static void TestRoomFurnisherPlaces(void)
{
	const uint16				aauiWith[][2] = {{PR_QueueRail, PR_EmploymentCounter}, {PR_RopePosts, PR_BankCounter}, {PR_WardScreen, PR_HospitalBed}, {PR_RobotArm, PR_Conveyor}};
	const int32					aiFar[] = {24, 24, 12, 12};
	CArrayTemplate<SRoomThing>	asThings;
	CCity						cCity;
	SCityRoom*					psRoom;
	SRoomThing*					psThing;
	size						uiRoom;
	size						ui;
	int32						aiFound[4];
	int32						aiApart[4];
	int32						iWrong;
	int32						iBays;
	int32						iGarages;
	int32						iWithout;
	int32						iSeed;
	int32						iManagers;
	int32						iVisited;		//With a chair over the desk from the manager's own.
	int32						i;

	memset(aiFound, 0, sizeof(aiFound));
	memset(aiApart, 0, sizeof(aiApart));
	iWrong = 0;
	iGarages = 0;
	iWithout = 0;
	iManagers = 0;
	iVisited = 0;
	asThings.Init();
	for (iSeed = 1; iSeed <= 2; iSeed++)
	{
		cCity.Init();
		MakeCity(&cCity, iSeed, 384, 320);
		for (uiRoom = 0; uiRoom < cCity.GetRooms()->NumRooms(); uiRoom++)
		{
			psRoom = cCity.GetRooms()->GetRoom(uiRoom);
			if ((psRoom->uiKind == RK_None) || (psRoom->uiCells == 0))
			{
				continue;
			}
			FindRoomThings(&cCity, uiRoom, &asThings);
			if (psRoom->uiKind == RK_Garage)
			{
				iBays = CheckBays(&asThings, &iWrong);
				iGarages++;
				iWithout += ((iBays == 0) && (psRoom->uiWidth >= 4) && (psRoom->uiDepth >= 4)) ? 1 : 0;
			}
			for (ui = 0; ui < asThings.NumElements(); ui++)
			{
				psThing = asThings.Get(ui);
				if ((psRoom->uiKind == RK_Manager) && (psThing->uiProp == PR_ManagerDesk))
				{
					iManagers++;
					iVisited += (GetFarFrom(&asThings, psThing, PR_SteelChair) <= PATTERN_SIZE) ? 1 : 0;
				}
				for (i = 0; i < 4; i++)
				{
					if (psThing->uiProp == aauiWith[i][0])
					{
						aiFound[i]++;
						aiApart[i] += (GetFarFrom(&asThings, psThing, aauiWith[i][1]) > aiFar[i]) ? 1 : 0;
					}
				}
			}
		}
		cCity.Kill();
	}
	asThings.Kill();
	AssertTrue(iGarages > 0);
	AssertInt(0, iWrong);
	AssertInt(0, iWithout);
	gcLogger.Info2("Of ", IntToString(iManagers), " managers, ", IntToString(iVisited), " have a chair for a visitor", NULL);
	AssertTrue(iVisited * 10 > iManagers * 6);		//The smallest offices have no room for one.
	for (i = 0; i < 4; i++)
	{
		gcLogger.Info2("Of ", IntToString(aiFound[i]), " of prop ", IntToString(aauiWith[i][0]), ", ", IntToString(aiApart[i]), " are apart from what they're used with", NULL);
		AssertTrue(aiFound[i] > 0);
		AssertInt(0, aiApart[i]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestRoomFurnisher(void)
{
	BeginTests();

	TestBedPlaces();
	TestSeatBacks();
	TestSatTheRightWay();
	TestRoomFloorPut();
	TestRoomFloorReach();
	TestRoomFloorEverywhere();
	TestRoomFloorReachPast();
	TestRoomFurnisherDesigns();
	TestRoomFurnisherBeds();
	TestRoomFurnisherLines();
	TestRoomFurnisherOnce();
	TestRoomFurnisherWays();
	TestRoomFurnisherPlaces();
	TestRoomFurnisherThreads();

	TestStatistics();
}

