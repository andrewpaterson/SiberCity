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
#include "SiberCityLib/BuildingBuilder.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/RoomDivider.h"
#include "SiberCityLib/RoomFurnisher.h"
#include "SiberCityLib/StreetBuilder.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define WALK_STOREYS	48
#define TEST_STUDIO_MOST	24


//Where someone has got to in one building, starting at its doors: in it, or on its roofs and what's open of its lot.
struct SRoomWalk
{
	CCityLayout*				pcLayout;
	CBuildingPlan*				pcPlan;
	CCityRooms*					pcRooms;
	size						uiLot;
	CInt32Rect*					pcRect;
	CArrayTemplate<uint8>		auiBeen;	//By storey, then the lot's rows.
	CArrayTemplate<SInt32Vec3>	asNext;
};


//////////////////////////////////////////////////////////////////////////
//
// Goes there if it's in the lot and there's anything to stand on.
//
//////////////////////////////////////////////////////////////////////////
static void WalkTo(SRoomWalk* psWalk, int32 x, int32 y, int32 iStorey)
{
	SInt32Vec3	sPlace;
	uint8*		puiBeen;

	if ((x < psWalk->pcRect->GetLeft()) || (x >= psWalk->pcRect->GetRight()) || (y < psWalk->pcRect->GetTop()) || (y >= psWalk->pcRect->GetBottom()) || (iStorey > WALK_STOREYS - 1))
	{
		return;
	}
	puiBeen = psWalk->auiBeen.Get(((size)iStorey * psWalk->pcRect->GetHeight() + y - psWalk->pcRect->GetTop()) * psWalk->pcRect->GetWidth() + x - psWalk->pcRect->GetLeft());
	if (*puiBeen == 0)
	{
		*puiBeen = 1;
		sPlace.Init(x, y, iStorey);
		psWalk->asNext.Add(&sPlace);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// To every place beside this one that a wall isn't between, through roof
// doors either way, and up and down the stair.
//
//////////////////////////////////////////////////////////////////////////
static void WalkOn(SRoomWalk* psWalk, SInt32Vec3 sPlace)
{
	SBuildingUnit*	psUnit;
	SRoomCell*		psHere;
	SRoomCell*		psThere;
	SInt32Vec2		sStep;
	SInt32Vec2		sUp;
	SInt32Vec2		sFoot;
	int32			iSide;
	int32			i;
	int32			x;
	int32			y;
	bool			bHere;
	bool			bThere;
	bool			bRoof;

	bHere = psWalk->pcPlan->IsBuilt(sPlace.x, sPlace.y, sPlace.z);
	psHere = psWalk->pcRooms->GetCell(sPlace.x, sPlace.y, sPlace.z);
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sStep = GetSideStep((ECitySide)iSide);
		x = sPlace.x + sStep.x;
		y = sPlace.y + sStep.y;
		if (!psWalk->pcLayout->IsInside(x, y) || (psWalk->pcLayout->GetCell(x, y)->uiLot != psWalk->uiLot))
		{
			continue;
		}
		bThere = psWalk->pcPlan->IsBuilt(x, y, sPlace.z);
		bRoof = !bThere && ((sPlace.z == 0) || (psWalk->pcPlan->GetStoreys(x, y) == sPlace.z));
		psThere = psWalk->pcRooms->GetCell(x, y, sPlace.z);
		if ((bHere && bThere && (psWalk->pcPlan->GetUnit(sPlace.x, sPlace.y) == psWalk->pcPlan->GetUnit(x, y)) && psWalk->pcRooms->CanPass(sPlace.x, sPlace.y, sPlace.z, (ECitySide)iSide)) ||
			(bHere && bRoof && ((psHere->uiRoofDoors & (1 << iSide)) != 0)) ||
			(!bHere && bThere && ((psThere->uiRoofDoors & (1 << GetOppositeSide((ECitySide)iSide))) != 0)) ||
			(!bHere && bRoof))
		{
			WalkTo(psWalk, x, y, sPlace.z);
		}
	}

	psUnit = psWalk->pcPlan->GetUnit(sPlace.x, sPlace.y);
	if (bHere && psUnit->bCore)
	{
		sUp = GetSideStep(GetOppositeSide(psUnit->eStairSide));
		for (i = 0; i < psUnit->iStairs; i++)
		{
			sFoot = GetStairFootOf(psUnit, i);
			if ((sPlace.x == sFoot.x - sUp.x) && (sPlace.y == sFoot.y - sUp.y) && (sPlace.z + 1 < psUnit->iStoreys))
			{
				WalkTo(psWalk, sFoot.x + sUp.x * 2, sFoot.y + sUp.y * 2, sPlace.z + 1);
			}
			if ((sPlace.x == sFoot.x + sUp.x * 2) && (sPlace.y == sFoot.y + sUp.y * 2) && (sPlace.z > 0))
			{
				WalkTo(psWalk, sFoot.x - sUp.x, sFoot.y - sUp.y, sPlace.z - 1);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many rooms of the lot can't be walked to from its front doors, or
// from the street if it's only shacks.  Stores that are shut up aren't
// counted.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountUnreached(CCityLayout* pcLayout, CBuildingPlan* pcPlan, CCityRooms* pcRooms, size uiLot)
{
	SRoomWalk	sWalk;
	SLayoutLot*	psLot;
	SInt32Vec2	sStep;
	SInt32Vec2	sDoor;
	SRoomCell*	psCell;
	size		uiNext;
	size		uiRoom;
	int32		iUnit;
	int32		iUnreached;
	int32		x;
	int32		y;
	int32		z;
	bool		bBeen;

	psLot = pcLayout->GetLots()->Get(uiLot);
	sWalk.pcLayout = pcLayout;
	sWalk.pcPlan = pcPlan;
	sWalk.pcRooms = pcRooms;
	sWalk.uiLot = uiLot;
	sWalk.pcRect = &psLot->cRect;
	sWalk.auiBeen.Init();
	sWalk.auiBeen.AddNum((size)WALK_STOREYS * psLot->cRect.GetWidth() * psLot->cRect.GetHeight());
	memset(sWalk.auiBeen.GetData(), 0, sWalk.auiBeen.NumElements());
	sWalk.asNext.Init();

	sStep = GetSideStep(GetOppositeSide(psLot->eFront));
	for (iUnit = 0; iUnit < pcPlan->GetBuilding(uiLot)->iUnits; iUnit++)
	{
		sDoor.x = (sStep.x == 0) ? psLot->cRect.GetLeft() + pcPlan->GetBuilding(uiLot)->asUnits[iUnit].iDoorAlong : ((sStep.x > 0) ? psLot->cRect.GetLeft() : psLot->cRect.GetRight() - 1);
		sDoor.y = (sStep.y == 0) ? psLot->cRect.GetTop() + pcPlan->GetBuilding(uiLot)->asUnits[iUnit].iDoorAlong : ((sStep.y > 0) ? psLot->cRect.GetTop() : psLot->cRect.GetBottom() - 1);
		while ((pcPlan->GetBuilding(uiLot)->eKind != BK_Shanty) && (sDoor.x >= psLot->cRect.GetLeft()) && (sDoor.x < psLot->cRect.GetRight()) && (sDoor.y >= psLot->cRect.GetTop()) && (sDoor.y < psLot->cRect.GetBottom()) && !pcPlan->IsBuilt(sDoor.x, sDoor.y, 0))
		{
			sDoor.Init(sDoor.x + sStep.x, sDoor.y + sStep.y);
		}
		WalkTo(&sWalk, sDoor.x, sDoor.y, 0);
	}
	for (y = psLot->cRect.GetTop(); (y < psLot->cRect.GetBottom()) && (pcPlan->GetBuilding(uiLot)->eKind == BK_Shanty); y++)
	{
		for (x = psLot->cRect.GetLeft(); x < psLot->cRect.GetRight(); x++)
		{
			if (!pcPlan->IsBuilt(x, y, 0) && !pcPlan->IsBuilt(x - sStep.x, y - sStep.y, 0) && (pcLayout->GetCell(x - sStep.x, y - sStep.y)->uiLot != uiLot))
			{
				WalkTo(&sWalk, x, y, 0);
			}
		}
	}
	for (uiNext = 0; uiNext < sWalk.asNext.NumElements(); uiNext++)
	{
		WalkOn(&sWalk, *sWalk.asNext.Get(uiNext));
	}

	iUnreached = 0;
	for (uiRoom = pcRooms->GetLot(uiLot)->uiFirstRoom; uiRoom < (size)pcRooms->GetLot(uiLot)->uiFirstRoom + pcRooms->GetLot(uiLot)->uiRooms; uiRoom++)
	{
		if ((pcRooms->GetRoom(uiRoom)->uiKind == RK_Store) || (pcRooms->GetRoom(uiRoom)->uiKind == RK_Core))
		{
			continue;
		}
		bBeen = false;
		z = pcRooms->GetRoom(uiRoom)->uiStorey;
		for (y = psLot->cRect.GetTop(); y < psLot->cRect.GetBottom(); y++)
		{
			for (x = psLot->cRect.GetLeft(); x < psLot->cRect.GetRight(); x++)
			{
				psCell = pcRooms->GetCell(x, y, z);
				bBeen = bBeen || ((psCell->uiRoom == uiRoom) && (*sWalk.auiBeen.Get(((size)z * psLot->cRect.GetHeight() + y - psLot->cRect.GetTop()) * psLot->cRect.GetWidth() + x - psLot->cRect.GetLeft()) != 0));
			}
		}
		iUnreached += bBeen ? 0 : 1;
	}
	sWalk.asNext.Kill();
	sWalk.auiBeen.Kill();
	return iUnreached;
}


//////////////////////////////////////////////////////////////////////////
//
// How many rooms of a kind a lot has.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountRooms(CCityRooms* pcRooms, size uiLot, ERoomKind eKind)
{
	size	ui;
	int32	iCount;

	iCount = 0;
	for (ui = pcRooms->GetLot(uiLot)->uiFirstRoom; ui < (size)pcRooms->GetLot(uiLot)->uiFirstRoom + pcRooms->GetLot(uiLot)->uiRooms; ui++)
	{
		iCount += (pcRooms->GetRoom(ui)->uiKind == eKind) ? 1 : 0;
	}
	return iCount;
}


//////////////////////////////////////////////////////////////////////////
//
// Every room of every home can be walked to, and a home has what it needs.
//
//////////////////////////////////////////////////////////////////////////
static void TestCityRoomsOfCity(uint32 uiSeed, int32* piSwitchrooms)
{
	STestGround			sGround;
	CBuildingPlan		cPlan;
	CCityRooms			cRooms;
	SCityHome*			psHome;
	int32				aiHomes[HK_Max];
	int32				aiKinds[RK_Max];
	size				ui;
	size				uiRoom;
	int32				iUnreached;
	int32				iTwice;
	int32				iUnits;
	int32				iFirmBeds;
	int32				iNoBeds;
	int32				iNoSleep;
	int32				iNoBath;
	int32				iNoKitchen;
	int32				iTwoBedrooms;
	int32				iTiny;
	int32				iSmall;
	int32				i;

	PlanTestCity(&sGround.cLayout, uiSeed);
	InitTestGround(&sGround);
	sGround.cStreets.Build();
	cRooms.Init(&sGround.cLayout);
	cPlan.Init(&sGround.cLayout, &sGround.cGrid, NULL, &cRooms);
	cPlan.Plan();
	AssertSize(0, cPlan.NumRoomsCutOff());

	iUnreached = 0;
	iTwice = 0;
	for (ui = 0; ui < sGround.cLayout.GetLots()->NumElements(); ui++)
	{
		if (cRooms.GetLot(ui)->uiFirstCell != UINT32_MAX)
		{
			iUnreached += CountUnreached(&sGround.cLayout, &cPlan, &cRooms, ui);
			iUnits = cPlan.GetBuilding(ui)->iUnits;
			iTwice += ((CountRooms(&cRooms, ui, RK_Bins) > iUnits) || (CountRooms(&cRooms, ui, RK_Boiler) > iUnits)) ? 1 : 0;	//One of each to a stair.
		}
	}
	AssertInt(0, iUnreached);
	AssertInt(0, iTwice);

	iFirmBeds = 0;
	iNoBeds = 0;
	iNoSleep = 0;
	iNoBath = 0;
	iNoKitchen = 0;
	iTwoBedrooms = 0;
	memset(aiHomes, 0, sizeof(aiHomes));
	for (ui = 0; ui < cRooms.NumHomes(); ui++)
	{
		psHome = cRooms.GetHome(ui);
		aiHomes[psHome->uiKind]++;
		if (!IsHomeKind(psHome->uiKind))
		{
			iFirmBeds += psHome->uiBeds;
			continue;
		}
		memset(aiKinds, 0, sizeof(aiKinds));
		for (uiRoom = psHome->uiFirstRoom; uiRoom < (size)psHome->uiFirstRoom + psHome->uiRooms; uiRoom++)
		{
			aiKinds[(cRooms.GetRoom(uiRoom)->uiHome == ui) ? cRooms.GetRoom(uiRoom)->uiKind : (uint8)RK_None]++;
		}
		iNoBeds += (psHome->uiBeds == 0) ? 1 : 0;
		iTwoBedrooms += ((psHome->uiKind == HK_FamilyFlat) && (aiKinds[RK_Bedroom] >= 2)) ? 1 : 0;
		iNoSleep += (aiKinds[RK_Bedroom] + aiKinds[RK_Studio] + aiKinds[RK_OpenPlan] + aiKinds[RK_Shack] + aiKinds[RK_Pods] + aiKinds[RK_Bunks] + aiKinds[RK_Squat] == 0) ? 1 : 0;
		if ((psHome->uiKind != HK_Squat) && (psHome->uiKind != HK_Shack) && (psHome->uiKind != HK_Pods) && (psHome->uiKind != HK_Dormitory))
		{
			iNoBath += (aiKinds[RK_Bathroom] == 0) ? 1 : 0;
			iNoKitchen += (aiKinds[RK_Kitchen] + aiKinds[RK_SharedKitchen] + aiKinds[RK_Studio] + aiKinds[RK_OpenPlan] == 0) ? 1 : 0;
		}
	}
	AssertInt(0, iFirmBeds);
	AssertInt(0, iNoBeds);
	AssertInt(0, iNoSleep);
	AssertInt(0, iNoBath);
	AssertInt(0, iNoKitchen);
	for (i = HK_Shack; i < HK_Firm; i++)
	{
		AssertTrue(aiHomes[i] >= 5);
	}
	AssertTrue(iTwoBedrooms * 100 >= aiHomes[HK_FamilyFlat] * 40);		//Flats are wide enough for it.
	AssertTrue(aiHomes[HK_Firm] >= 5);
	AssertTrue(aiHomes[HK_Agency] >= 1);
	AssertTrue(aiHomes[HK_Shop] >= 200);

	//There's some of every kind of shop.  Those that sell scooters are only chosen once the ground is made, and TestCityDealers looks at them.
	memset(aiKinds, 0, sizeof(aiKinds));
	for (ui = 0; ui < cRooms.NumRooms(); ui++)
	{
		aiKinds[cRooms.GetRoom(ui)->uiKind]++;
	}
	for (i = RK_Passage; i <= RK_Market; i++)
	{
		AssertTrue((aiKinds[i] >= 2) || (i == RK_ScooterShop));
	}

	//And of everything in works, and in what the city runs itself.
	for (i = RK_FactoryFloor; i <= RK_PlantRoom; i++)
	{
		AssertTrue((aiKinds[i] >= 1) || (i == RK_Pumps) || (i == RK_Switchroom));	//A small city has one station, for power, and there's only a switch room in a high one.
	}
	*piSwitchrooms += aiKinds[RK_Switchroom];
	for (i = HK_Factory; i <= HK_Shrine; i++)
	{
		AssertTrue(aiHomes[i] >= ((i == HK_Station) ? 1 : 2));
	}

	iTiny = 0;
	for (ui = 0; ui < cRooms.NumRooms(); ui++)
	{
		iTiny += ((cRooms.GetRoom(ui)->uiKind == RK_Bedroom) || (cRooms.GetRoom(ui)->uiKind == RK_Living)) && (cRooms.GetRoom(ui)->uiCells < 3) ? 1 : 0;
	}
	AssertInt(0, iTiny);

	//Nearly all the bedrooms have room for a bed and a way round it.
	iSmall = 0;
	for (ui = 0; ui < cRooms.NumRooms(); ui++)
	{
		iSmall += ((cRooms.GetRoom(ui)->uiKind == RK_Bedroom) && (cRooms.GetRoom(ui)->uiCells < 6)) ? 1 : 0;
	}
	AssertTrue(iSmall * 10 < aiKinds[RK_Bedroom]);

	cPlan.Kill();
	cRooms.Kill();
	KillTestGround(&sGround);
}


//////////////////////////////////////////////////////////////////////////
//
// A wall is the south or east cell's whichever side it's asked about from,
// and a door in it lets someone through.
//
//////////////////////////////////////////////////////////////////////////
static void TestCityRoomsWalls(void)
{
	CCityLayout		cLayout;
	CCityRooms		cRooms;
	CInt32Rect		cRect;
	CChars			szPlan;
	SLayoutBlock	sBlock;
	SCityRoom		sRoom;
	size			uiLot;

	cLayout.Init(8, 8);
	memset(&sBlock, 0, sizeof(SLayoutBlock));
	sBlock.cRect.Init(0, 0, 8, 8);
	cLayout.GetBlocks()->Add(&sBlock);
	cRect.Init(2, 2, 4, 3);
	uiLot = cLayout.AddLot(&cRect, 0);
	cLayout.GetLots()->Get(uiLot)->iStoreys = 2;
	cRooms.Init(&cLayout);
	AssertPointer(NULL, cRooms.GetCell(2, 2, 0));
	cRooms.AddLot(uiLot);
	AssertPointer(NULL, cRooms.GetCell(1, 2, 0));
	AssertPointer(NULL, cRooms.GetCell(2, 2, 2));
	AssertInt(RK_None, cRooms.GetKind(2, 2, 1));

	memset(&sRoom, 0, sizeof(SCityRoom));
	sRoom.uiLot = (uint16)uiLot;
	sRoom.uiKind = RK_Studio;
	cRooms.GetCell(2, 2, 1)->uiRoom = cRooms.AddRoom(&sRoom);
	sRoom.uiKind = RK_Bathroom;
	cRooms.GetCell(3, 2, 1)->uiRoom = cRooms.AddRoom(&sRoom);
	AssertInt(RK_Studio, cRooms.GetKind(2, 2, 1));
	AssertInt(RK_Bathroom, cRooms.GetKind(3, 2, 1));
	AssertInt(ROOM_WALL_NONE, cRooms.GetWall(2, 2, 1, CS_East));

	cRooms.GetCell(3, 2, 1)->uiWalls = 1 << CS_West;
	AssertInt(ROOM_WALL_WHOLE, cRooms.GetWall(2, 2, 1, CS_East));
	AssertInt(ROOM_WALL_WHOLE, cRooms.GetWall(3, 2, 1, CS_West));
	AssertBool(false, cRooms.CanPass(2, 2, 1, CS_East));
	cRooms.GetCell(3, 2, 1)->uiDoors = 1 << CS_West;
	AssertInt(ROOM_WALL_WAY, cRooms.GetWall(2, 2, 1, CS_East));
	cRooms.GetCell(3, 2, 1)->uiDoors |= 1 << (CS_West + ROOM_DOOR_SHIFT);
	AssertInt(ROOM_WALL_DOOR, cRooms.GetWall(2, 2, 1, CS_East));
	AssertBool(true, cRooms.CanPass(2, 2, 1, CS_East));

	szPlan.Init();
	cRooms.DrawPlan(&szPlan, uiLot, 1);
	AssertString("+  +  \n S :w \n", szPlan.Text());
	szPlan.Kill();
	cRooms.Kill();
	cLayout.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A room that's some firm's or home's is no bigger than its kind may be, but for the odd one that's too small or too crooked to cut.  What was one big
// room is several of the same home, side by side among its rooms, and a squat sleeps no more for being in several.
//
//////////////////////////////////////////////////////////////////////////
static void TestCityRoomsDivided(void)
{
	CCity		cCity;
	SCityRoom*	psRoom;
	SCityHome*	psHome;
	size		uiRoom;
	size		uiHome;
	int32		iSeed;
	int32		iMost;
	int32		iRooms;			//Of kinds that have a most.
	int32		iOver;
	int32		iFarOver;		//By more than half.
	int32		iOutside;		//A home's that aren't among its rooms.
	int32		iSquats;
	int32		iDivided;		//Squats of more rooms than one.
	int32		iSquatRooms;
	int32		iBedsOver;

	iRooms = 0;
	iOver = 0;
	iFarOver = 0;
	iOutside = 0;
	iSquats = 0;
	iDivided = 0;
	iBedsOver = 0;
	for (iSeed = 1; iSeed <= 3; iSeed++)
	{
		cCity.Init();
		MakeCity(&cCity, iSeed, 384, 320);
		for (uiRoom = 0; uiRoom < cCity.GetRooms()->NumRooms(); uiRoom++)
		{
			psRoom = cCity.GetRooms()->GetRoom(uiRoom);
			if (psRoom->uiHome == CITY_NONE)
			{
				continue;
			}
			psHome = cCity.GetRooms()->GetHome(psRoom->uiHome);
			iOutside += ((uiRoom < psHome->uiFirstRoom) || (uiRoom >= (size)psHome->uiFirstRoom + psHome->uiRooms)) ? 1 : 0;
			iMost = GetRoomMost(psRoom->uiKind);
			if (iMost != 0)
			{
				iRooms++;
				iOver += (psRoom->uiCells > iMost) ? 1 : 0;
				iFarOver += (psRoom->uiCells * 2 > iMost * 3) ? 1 : 0;
			}
		}
		for (uiHome = 0; uiHome < cCity.GetRooms()->NumHomes(); uiHome++)
		{
			psHome = cCity.GetRooms()->GetHome(uiHome);
			if (psHome->uiKind != HK_Squat)
			{
				continue;
			}
			iSquatRooms = 0;
			for (uiRoom = psHome->uiFirstRoom; uiRoom < (size)psHome->uiFirstRoom + psHome->uiRooms; uiRoom++)
			{
				psRoom = cCity.GetRooms()->GetRoom(uiRoom);
				iSquatRooms += ((psRoom->uiHome == uiHome) && (psRoom->uiKind == RK_Squat)) ? 1 : 0;
			}
			iSquats++;
			iDivided += (iSquatRooms > 1) ? 1 : 0;
			iBedsOver += (psHome->uiBeds > 10) ? 1 : 0;
		}
		cCity.Kill();
	}
	gcLogger.Info2("Of ", IntToString(iRooms), " rooms of the kinds that have a most, ", IntToString(iOver), " are over it; ", IntToString(iDivided), " of ", IntToString(iSquats), " squats are of more rooms than one", NULL);
	AssertTrue(iRooms > 2000);
	AssertTrue(iOver * 100 <= iRooms);
	AssertInt(0, iFarOver);
	AssertInt(0, iOutside);
	AssertTrue(iSquats > 0);
	AssertTrue(iDivided * 2 > iSquats);
	AssertInt(0, iBedsOver);
}


//////////////////////////////////////////////////////////////////////////
//
// Places to sleep in a room.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountSleepers(CCity* pcCity, size uiRoom)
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
				iCount += (psProp->uiLevel == pcCity->GetGrid()->GetGroundLevel(x, y) + psRoom->uiStorey * LEVELS_IN_STOREY) ? GetBedPlaces(psProp->uiProp) : 0;
			}
		}
	}
	return iCount;
}


//////////////////////////////////////////////////////////////////////////
//
// A studio that's far bigger than its furniture has a bedroom, which is where it's slept in, and its other room isn't.  One that's small
// is all one room.
//
//////////////////////////////////////////////////////////////////////////
static void TestBigStudios(void)
{
	CCity		cCity;
	SCityHome*	psHome;
	SCityRoom*	psRoom;
	size		uiHome;
	size		uiRoom;
	int32		iDivided;
	int32		iBig;			//Still one room.
	int32		iSmall;
	int32		iWrong;
	int32		iSleepers;
	int32		iDays;
	int32		iBedrooms;
	int32		iSeed;

	iDivided = 0;
	iBig = 0;
	iSmall = 0;
	iWrong = 0;
	for (iSeed = 1; iSeed <= 2; iSeed++)
	{
		cCity.Init();
		MakeCity(&cCity, iSeed, 384, 320);
		for (uiHome = 0; uiHome < cCity.GetRooms()->NumHomes(); uiHome++)
		{
			psHome = cCity.GetRooms()->GetHome(uiHome);
			if (psHome->uiKind != HK_Studio)
			{
				continue;
			}
			iDays = 0;
			iBedrooms = 0;
			for (uiRoom = psHome->uiFirstRoom; uiRoom < (size)psHome->uiFirstRoom + psHome->uiRooms; uiRoom++)
			{
				psRoom = cCity.GetRooms()->GetRoom(uiRoom);
				if (psRoom->uiHome != uiHome)
				{
					continue;
				}
				iSleepers = CountSleepers(&cCity, uiRoom);
				iDays += (psRoom->uiKind == RK_OpenPlan) ? 1 : 0;
				iBedrooms += (psRoom->uiKind == RK_Bedroom) ? 1 : 0;
				iWrong += ((psRoom->uiKind == RK_OpenPlan) && (iSleepers != 0)) ? 1 : 0;
				iWrong += (((psRoom->uiKind == RK_Bedroom) || (psRoom->uiKind == RK_Studio)) && (iSleepers < psHome->uiBeds)) ? 1 : 0;
				iBig += ((psRoom->uiKind == RK_Studio) && (psRoom->uiCells > TEST_STUDIO_MOST)) ? 1 : 0;
				iSmall += ((psRoom->uiKind == RK_Studio) && (psRoom->uiCells <= TEST_STUDIO_MOST)) ? 1 : 0;
			}
			iWrong += ((iDays != iBedrooms) || (iDays > 1)) ? 1 : 0;
			iDivided += iDays;
		}
		cCity.Kill();
	}
	gcLogger.Info2(IntToString(iDivided), " studios have a bedroom, ", IntToString(iBig), " big ones don't and ", IntToString(iSmall), " are small", NULL);
	AssertInt(0, iWrong);
	AssertTrue(iSmall > 500);
	AssertTrue(iDivided > 40);
	AssertTrue(iBig * 8 < iDivided);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityRooms(void)
{
	int32	iSwitchrooms;

	BeginTests();

	TestCityRoomsWalls();
	iSwitchrooms = 0;
	TestCityRoomsOfCity(1, &iSwitchrooms);
	TestCityRoomsOfCity(2, &iSwitchrooms);
	TestCityRoomsOfCity(3, &iSwitchrooms);
	TestCityRoomsOfCity(7, &iSwitchrooms);
	AssertTrue(iSwitchrooms > 0);
	TestCityRoomsDivided();
	TestBigStudios();

	TestStatistics();
}
