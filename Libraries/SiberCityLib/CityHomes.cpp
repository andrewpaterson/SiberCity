/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdlib.h>
#include "BaseLib/IntegerHelper.h"
#include "ProceduralLib/CreatureNeeds.h"
#include "ProceduralLib/PersonTasks.h"
#include "CityHomes.h"


#define SHOP_SEATS		12		//How many can eat at once in a lot's shops,
#define SHOP_TOILETS	3		//and how many can go there to relieve themselves.
#define TERMINAL_FAR	14		//Fine cells between the middle of a terminal and that of the chair it's used from, the two ways together.
#define LARDER_WORTH	160
#define QUEUE_AT_SHOPS		3	//How many wait their turn at each place,
#define QUEUE_AT_CANTEEN	10
#define QUEUE_FOR_WORK		40	//and to be found a post.
#define PLAY_WORTH		80
#define BED_SEAT_HIGH	(WALK_UNITS * 3 / 4)	//How far over the floor someone's drawn who sits on a bed.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityHomes::Init(void)
{
	mpcCity = NULL;
	mpcWays = NULL;
	mpcPaths = NULL;
	masAreas.Init();
	masSpots.Init();
	masFound.Init();
	mauiFound.Init();
	mauiOfferSpots.Init();
	muiDwellings = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityHomes::Kill(void)
{
	mauiOfferSpots.Kill();
	mauiFound.Kill();
	masFound.Kill();
	masSpots.Kill();
	masAreas.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The three outlive it.
//
//////////////////////////////////////////////////////////////////////////
void CCityHomes::Make(CCityMaker* pcCity, CIndoorWays* pcWays, CFootPaths* pcPaths)
{
	CArrayTemplate<uint16>	auiShared;
	CRoomSpots				cSpots;
	SHomeArea*				psArea;
	uint32					uiFound;
	size					ui;

	Kill();
	Init();
	mpcCity = pcCity;
	mpcWays = pcWays;
	mpcPaths = pcPaths;
	cSpots.Init(&pcCity->mcGrid, &pcCity->mcRooms, pcWays);
	for (ui = 0; ui < pcCity->mcRooms.NumRooms(); ui++)
	{
		uiFound = (uint32)masFound.NumElements();
		mauiFound.Add(&uiFound);
		if (pcWays->GetRoomWay(ui)->uiDoor != CITY_NONE)
		{
			cSpots.Find(&masFound, (uint16)ui);
		}
	}
	uiFound = (uint32)masFound.NumElements();
	mauiFound.Add(&uiFound);
	cSpots.Kill();

	auiShared.Init();
	for (ui = 0; ui < pcCity->mcRooms.NumLots(); ui++)
	{
		MakeLot(ui, &auiShared);
	}
	muiDwellings = masAreas.NumElements();
	for (ui = 0; ui < muiDwellings; ui++)
	{
		psArea = masAreas.Get(ui);
		psArea->uiShared = (psArea->uiShared != BEHAVIOUR_NONE) ? (uint16)(psArea->uiShared + muiDwellings) : psArea->uiShared;
	}
	for (ui = 0; ui < auiShared.NumElements(); ui++)
	{
		MakeShared(*auiShared.Get(ui));
	}
	for (ui = 0; ui < auiShared.NumElements(); ui++)
	{
		if (IsWorkLot(*auiShared.Get(ui)))
		{
			MakeWork(*auiShared.Get(ui), (uint16)(muiDwellings + ui));
		}
	}
	auiShared.Kill();
	AddShops();
	FindShops();
	masFound.Kill();
	masFound.Init();
	mauiFound.Kill();
	mauiFound.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CCityHomes::NumDwellings(void) const { return muiDwellings; }
size CCityHomes::NumAreas(void) const { return masAreas.NumElements(); }
size CCityHomes::NumSpots(void) const { return masSpots.NumElements(); }
SHomeArea* CCityHomes::GetArea(size uiArea) { return masAreas.Get(uiArea); }
SRoomSpot* CCityHomes::GetSpot(uint32 uiSpot) { return masSpots.Get((size)uiSpot); }


//////////////////////////////////////////////////////////////////////////
//
// Where each place to sleep is a home of its own.
//
//////////////////////////////////////////////////////////////////////////
bool IsSleepersKind(uint8 uiKind)
{
	return (uiKind == HK_Pods) || (uiKind == HK_Dormitory) || (uiKind == HK_Squat);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether all of its rooms can be walked to from the street.
//
//////////////////////////////////////////////////////////////////////////
bool CCityHomes::IsReached(SCityHome* psHome)
{
	size	ui;

	for (ui = psHome->uiFirstRoom; ui < (size)psHome->uiFirstRoom + psHome->uiRooms; ui++)
	{
		if ((mpcWays->GetRoomWay(ui)->uiDoor == CITY_NONE) && (mpcCity->mcRooms.GetRoom(ui)->uiKind != RK_Core))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The dwellings in a lot.  If it has rooms that they share it's added to pauiShared.
//
//////////////////////////////////////////////////////////////////////////
void CCityHomes::MakeLot(size uiLot, CArrayTemplate<uint16>* pauiShared)
{
	SLotRooms*	psLot;
	SCityRoom*	psRoom;
	uint32		uiFridge;
	uint32		uiSpot;
	uint16		uiShared;
	size		uiFirst;
	size		ui;
	bool		bShared;

	psLot = mpcCity->mcRooms.GetLot(uiLot);
	if (psLot->uiFirstCell == UINT32_MAX)
	{
		return;
	}
	bShared = false;
	uiFridge = HOME_SPOTS_NONE;
	for (ui = psLot->uiFirstRoom; ui < (size)psLot->uiFirstRoom + psLot->uiRooms; ui++)
	{
		psRoom = mpcCity->mcRooms.GetRoom(ui);
		if ((psRoom->uiHome != CITY_NONE) && !IsSleepersKind(mpcCity->mcRooms.GetHome(psRoom->uiHome)->uiKind))
		{
			continue;
		}
		for (uiSpot = *mauiFound.Get(ui); uiSpot < *mauiFound.Get(ui + 1); uiSpot++)
		{
			bShared = true;
			uiFridge = ((masFound.Get((size)uiSpot)->uiAt == PAT_Larder) && (uiFridge == HOME_SPOTS_NONE)) ? uiSpot : uiFridge;
		}
	}

	uiFirst = masAreas.NumElements();
	for (ui = psLot->uiFirstHome; ui < (size)psLot->uiFirstHome + psLot->uiHomes; ui++)
	{
		if (!IsHomeKind(mpcCity->mcRooms.GetHome(ui)->uiKind) || !IsReached(mpcCity->mcRooms.GetHome(ui)))
		{
			continue;
		}
		if (IsSleepersKind(mpcCity->mcRooms.GetHome(ui)->uiKind))
		{
			MakeSleepers((uint16)ui, uiFridge);
		}
		else
		{
			MakeHome((uint16)ui);
		}
	}
	if (bShared && ((masAreas.NumElements() > uiFirst) || IsWorkLot(uiLot)))
	{
		for (ui = uiFirst; ui < masAreas.NumElements(); ui++)
		{
			masAreas.Get(ui)->uiShared = (uint16)pauiShared->NumElements();
		}
		uiShared = (uint16)uiLot;
		pauiShared->Add(&uiShared);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's added after it is the last area's.
//
//////////////////////////////////////////////////////////////////////////
void CCityHomes::AddArea(EHomeArea eArea, size uiLot, uint16 uiHome)
{
	SHomeArea*	psArea;

	psArea = masAreas.Add();
	psArea->uiFirstSpot = (uint32)masSpots.NumElements();
	psArea->uiSpots = 0;
	psArea->uiLot = (uint16)uiLot;
	psArea->uiHome = uiHome;
	psArea->uiShared = BEHAVIOUR_NONE;
	psArea->uiStaff = BEHAVIOUR_NONE;
	psArea->uiShops = BEHAVIOUR_NONE;
	psArea->uiArea = (uint8)eArea;
	psArea->uiKind = (uint8)((uiHome != CITY_NONE) ? mpcCity->mcRooms.GetHome(uiHome)->uiKind : HK_None);
	psArea->uiBeds = 0;
	psArea->uiCots = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityHomes::AddSpot(const SRoomSpot* psSpot)
{
	SRoomSpot	sSpot;

	sSpot = *psSpot;
	masSpots.Add(&sSpot);
	masAreas.Tail()->uiSpots++;
}


//////////////////////////////////////////////////////////////////////////
//
// Those of a room's that uiWhich says (SPOTS_...).  A seat that someone works at is no other seat, but what else they
// work at is anyone's too.
//
//////////////////////////////////////////////////////////////////////////
void CCityHomes::AddRoom(uint16 uiRoom, uint8 uiWhich)
{
	SRoomSpot	sSpot;
	uint32		ui;
	uint8		uiKind;
	bool		bPost;
	bool		bRound;

	uiKind = mpcCity->mcRooms.GetRoom(uiRoom)->uiKind;
	bRound = (uiWhich & SPOTS_ROUND) != 0;
	for (ui = *mauiFound.Get(uiRoom); ui < *mauiFound.Get((size)uiRoom + 1); ui++)
	{
		sSpot = *masFound.Get((size)ui);
		if (sSpot.uiUse == SU_Floor)
		{
			if (bRound)
			{
				sSpot.uiAt = PAT_Round;
				AddSpot(&sSpot);
				bRound = false;
			}
			continue;
		}
		if (sSpot.uiUse == SU_Lie)
		{
			if ((uiWhich & SPOTS_BEDS) != 0)
			{
				AddSpot(&sSpot);
			}
			continue;
		}
		bPost = (FindWorkKind(uiKind, sSpot.uiProp) != WORK_KIND_NONE) && ((sSpot.uiUse != SU_Stand) || (sSpot.uiTask != PTA_EatOut));
		if (((uiWhich & SPOTS_OTHERS) != 0) && (!bPost || ((sSpot.uiUse == SU_Stand) && (sSpot.uiAt != PAT_Post))))
		{
			AddSpot(&sSpot);
		}
		if (((uiWhich & SPOTS_POSTS) != 0) && bPost)
		{
			sSpot.uiAt = PAT_Post;
			sSpot.uiTask = BEHAVIOUR_NONE;
			AddSpot(&sSpot);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One household's.
//
//////////////////////////////////////////////////////////////////////////
void CCityHomes::MakeHome(uint16 uiHome)
{
	SCityHome*	psHome;
	SHomeArea*	psArea;
	SRoomSpot*	psSpot;
	uint32		uiSpot;
	size		ui;
	int32		iBeds;

	psHome = mpcCity->mcRooms.GetHome(uiHome);
	AddArea(HA_Dwelling, psHome->uiLot, uiHome);
	for (ui = psHome->uiFirstRoom; ui < (size)psHome->uiFirstRoom + psHome->uiRooms; ui++)
	{
		AddRoom((uint16)ui, SPOTS_BEDS | SPOTS_OTHERS);
	}
	psArea = masAreas.Tail();
	iBeds = 0;
	for (uiSpot = psArea->uiFirstSpot; uiSpot < psArea->uiFirstSpot + psArea->uiSpots; uiSpot++)
	{
		psSpot = masSpots.Get((size)uiSpot);
		psArea->uiCots = (uint8)(psArea->uiCots + ((psSpot->uiProp == PR_Cot) ? 1 : 0));
		iBeds += (psSpot->uiTask == PTA_GoToBed) ? 1 : 0;
	}
	if (iBeds == 0)
	{
		//Nobody can sleep there.
		masSpots.RemoveRange((size)psArea->uiFirstSpot, masSpots.NumElements());
		masAreas.RemoveTail();
		return;
	}
	psArea->uiBeds = (uint8)Lesser(iBeds, Greater(psHome->uiBeds - psArea->uiCots, 1));
	AddLarder(HOME_SPOTS_NONE);
	AddBedSeat();
	SetSeats();
	AddMainFloor();
}


//////////////////////////////////////////////////////////////////////////
//
// One for each place there is to sleep in a room of pods or of bunks.
//
//////////////////////////////////////////////////////////////////////////
void CCityHomes::MakeSleepers(uint16 uiHome, uint32 uiFridge)
{
	SCityHome*	psHome;
	SRoomSpot	sBed;
	SRoomSpot	sSpot;
	uint32		uiSpot;
	size		ui;

	psHome = mpcCity->mcRooms.GetHome(uiHome);
	for (ui = psHome->uiFirstRoom; ui < (size)psHome->uiFirstRoom + psHome->uiRooms; ui++)
	{
		for (uiSpot = *mauiFound.Get(ui); uiSpot < *mauiFound.Get(ui + 1); uiSpot++)
		{
			sBed = *masFound.Get((size)uiSpot);
			if (sBed.uiTask != PTA_GoToBed)
			{
				continue;
			}
			AddArea(HA_Dwelling, psHome->uiLot, uiHome);
			masAreas.Tail()->uiBeds = 1;
			AddSpot(&sBed);
			sSpot = sBed;
			sSpot.uiTask = BEHAVIOUR_NONE;
			sSpot.uiUse = SU_Stand;
			sSpot.uiAt = PAT_Wardrobe;		//What they have is kept under it.
			AddSpot(&sSpot);
			if (uiFridge != HOME_SPOTS_NONE)
			{
				AddLarder(uiFridge);
			}
			AddMainFloor();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The rooms of a lot that are everybody's, and those that pods and bunks go with.
//
//////////////////////////////////////////////////////////////////////////
void CCityHomes::MakeShared(uint16 uiLot)
{
	SLotRooms*	psLot;
	SCityRoom*	psRoom;
	size		ui;

	psLot = mpcCity->mcRooms.GetLot(uiLot);
	AddArea(HA_Shared, uiLot, CITY_NONE);
	for (ui = psLot->uiFirstRoom; ui < (size)psLot->uiFirstRoom + psLot->uiRooms; ui++)
	{
		psRoom = mpcCity->mcRooms.GetRoom(ui);
		if ((psRoom->uiHome == CITY_NONE) ? !IsStaffRoom(psRoom->uiKind) : IsSleepersKind(mpcCity->mcRooms.GetHome(psRoom->uiHome)->uiKind))
		{
			AddRoom((uint16)ui, SPOTS_OTHERS);
		}
	}
	SetSeats();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether some of its rooms are let to firms.
//
//////////////////////////////////////////////////////////////////////////
bool CCityHomes::IsWorkLot(size uiLot)
{
	SLotRooms*	psLot;
	uint8		uiUse;
	size		ui;

	psLot = mpcCity->mcRooms.GetLot(uiLot);
	if (psLot->uiFirstCell == UINT32_MAX)
	{
		return false;
	}
	for (ui = psLot->uiFirstHome; ui < (size)psLot->uiFirstHome + psLot->uiHomes; ui++)
	{
		if (IsFirmKind(mpcCity->mcRooms.GetHome(ui)->uiKind))
		{
			return true;
		}
	}
	uiUse = mpcCity->mcRecords.GetLot(uiLot)->uiUse;
	return (uiUse == LU_Offices) || (uiUse == LU_DataHall);
}


//////////////////////////////////////////////////////////////////////////
//
// What's for all of those who work in a building, and then each firm that's in it.
//
//////////////////////////////////////////////////////////////////////////
void CCityHomes::MakeWork(uint16 uiLot, uint16 uiShared)
{
	SLotRooms*	psLot;
	SCityRoom*	psRoom;
	SCityHome*	psFirm;
	uint16		uiStaff;
	size		uiFirm;
	size		ui;

	psLot = mpcCity->mcRooms.GetLot(uiLot);
	uiStaff = (uint16)masAreas.NumElements();
	AddArea(HA_Staff, uiLot, CITY_NONE);
	masAreas.Tail()->uiShared = uiShared;
	masAreas.Tail()->uiStaff = uiStaff;
	for (ui = psLot->uiFirstRoom; ui < (size)psLot->uiFirstRoom + psLot->uiRooms; ui++)
	{
		psRoom = mpcCity->mcRooms.GetRoom(ui);
		if (psRoom->uiHome == CITY_NONE)
		{
			AddRoom((uint16)ui, IsStaffRoom(psRoom->uiKind) ? SPOTS_POSTS | SPOTS_OTHERS | SPOTS_ROUND : SPOTS_POSTS | SPOTS_ROUND);
		}
	}
	KeepMost();
	for (uiFirm = psLot->uiFirstHome; uiFirm < (size)psLot->uiFirstHome + psLot->uiHomes; uiFirm++)
	{
		psFirm = mpcCity->mcRooms.GetHome(uiFirm);
		if (!IsFirmKind(psFirm->uiKind))
		{
			continue;
		}
		AddArea(HA_Firm, uiLot, (uint16)uiFirm);
		masAreas.Tail()->uiShared = uiShared;
		masAreas.Tail()->uiStaff = uiStaff;
		for (ui = psFirm->uiFirstRoom; ui < (size)psFirm->uiFirstRoom + psFirm->uiRooms; ui++)
		{
			if (mpcCity->mcRooms.GetRoom(ui)->uiHome == (uint16)uiFirm)
			{
				AddRoom((uint16)ui, SPOTS_POSTS | SPOTS_OTHERS);
			}
		}
		KeepMost();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Of the last area's places to work, no more of a kind than it's to have.  What's over isn't one.
//
//////////////////////////////////////////////////////////////////////////
void CCityHomes::KeepMost(void)
{
	CArrayTemplate<uint16>	auiHas;
	SHomeArea*				psArea;
	uint32					uiSpot;
	uint16					uiNone;
	uint8					uiKind;

	auiHas.Init();
	uiNone = 0;
	for (uiKind = 0; uiKind < NumWorkKinds(); uiKind++)
	{
		auiHas.Add(&uiNone);
	}
	psArea = masAreas.Tail();
	for (uiSpot = psArea->uiFirstSpot; uiSpot < psArea->uiFirstSpot + psArea->uiSpots; uiSpot++)
	{
		uiKind = GetWorkKindOf(uiSpot);
		if (uiKind == WORK_KIND_NONE)
		{
			continue;
		}
		(*auiHas.Get(uiKind))++;
		if ((GetWorkKind(uiKind)->uiMost != 0) && (*auiHas.Get(uiKind) > GetWorkKind(uiKind)->uiMost))
		{
			masSpots.Get((size)uiSpot)->uiAt = PAT_Round;
		}
	}
	auiHas.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What someone works as at a spot, WORK_KIND_NONE for one that's not for that.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityHomes::GetWorkKindOf(uint32 uiSpot)
{
	SRoomSpot*	psSpot;

	psSpot = masSpots.Get((size)uiSpot);
	return (psSpot->uiAt == PAT_Post) ? FindWorkKind(mpcCity->mcRooms.GetRoom(psSpot->uiRoom)->uiKind, psSpot->uiProp) : (uint8)WORK_KIND_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the home's own food is taken from: its fridge, or that of the building at uiFridge, or where it cooks.
//
//////////////////////////////////////////////////////////////////////////
void CCityHomes::AddLarder(uint32 uiFridge)
{
	SHomeArea*	psArea;
	SRoomSpot	sSpot;
	uint32		uiFrom;
	uint32		ui;

	psArea = masAreas.Tail();
	uiFrom = FindSpot((uint16)(masAreas.NumElements() - 1), PAT_Larder);
	for (ui = psArea->uiFirstSpot; (uiFrom == HOME_SPOTS_NONE) && (ui < psArea->uiFirstSpot + psArea->uiSpots); ui++)
	{
		uiFrom = IsLarder(masSpots.Get((size)ui)->uiProp) ? ui : uiFrom;
	}
	if ((uiFrom == HOME_SPOTS_NONE) && (uiFridge == HOME_SPOTS_NONE))
	{
		return;
	}
	sSpot = (uiFrom != HOME_SPOTS_NONE) ? *masSpots.Get((size)uiFrom) : *masFound.Get((size)uiFridge);
	sSpot.uiAt = PAT_Larder;
	sSpot.uiTask = PTA_EatAtHome;
	sSpot.uiNeed = CN_Hunger;
	sSpot.uiAmount = LARDER_WORTH;
	AddSpot(&sSpot);
}


//////////////////////////////////////////////////////////////////////////
//
// Where there's nothing to sit on in a home, a bed is sat on.
//
//////////////////////////////////////////////////////////////////////////
void CCityHomes::AddBedSeat(void)
{
	SRoomSpot	sSpot;
	uint16		uiArea;

	uiArea = (uint16)(masAreas.NumElements() - 1);
	if (FindSpot(uiArea, PAT_Seat) != HOME_SPOTS_NONE)
	{
		return;
	}
	sSpot = *masSpots.Get((size)FindTaskSpot(uiArea, PTA_GoToBed));
	sSpot.sBody.z = mpcWays->GetFloorHeight(GetPlaceFine(sSpot.sPlace), GetPlaceStorey(sSpot.sPlace)) + BED_SEAT_HIGH;
	sSpot.uiUse = SU_Sit;
	sSpot.uiAt = PAT_Seat;
	sSpot.uiTask = PTA_SitAbout;
	sSpot.uiNeed = NEED_NONE;
	sSpot.uiAmount = 0;
	AddSpot(&sSpot);
}


//////////////////////////////////////////////////////////////////////////
//
// What each seat is for besides sitting: the terminal it's at, or the television in its room.
//
//////////////////////////////////////////////////////////////////////////
void CCityHomes::SetSeats(void)
{
	SHomeArea*	psArea;
	SRoomSpot*	psSeat;
	SRoomSpot*	psOther;
	uint32		ui;
	uint32		uiOther;
	bool		bSoft;

	psArea = masAreas.Tail();
	for (ui = psArea->uiFirstSpot; ui < psArea->uiFirstSpot + psArea->uiSpots; ui++)
	{
		psSeat = masSpots.Get((size)ui);
		if (psSeat->uiAt != PAT_Seat)
		{
			continue;
		}
		bSoft = (psSeat->uiProp == PR_Sofa) || (psSeat->uiProp == PR_SunkenSofa) || (psSeat->uiProp == PR_Armchair);
		for (uiOther = psArea->uiFirstSpot; (uiOther < psArea->uiFirstSpot + psArea->uiSpots) && (psSeat->uiTask != PTA_Terminal); uiOther++)
		{
			psOther = masSpots.Get((size)uiOther);
			if (psOther->uiRoom != psSeat->uiRoom)
			{
				continue;
			}
			if ((psOther->uiProp == PR_HomeTerminal) && !bSoft && (abs(psOther->sBody.x - psSeat->sBody.x) + abs(psOther->sBody.y - psSeat->sBody.y) <= TERMINAL_FAR * WALK_UNITS))
			{
				psSeat->uiTask = PTA_Terminal;
				psSeat->uiNeed = CN_Fun;
				psSeat->uiAmount = 85;
			}
			else if (IsTelevision(psOther->uiProp))
			{
				psSeat->uiTask = PTA_Television;
				psSeat->uiNeed = CN_Fun;
				psSeat->uiAmount = (uint8)(bSoft ? 95 : 75);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Places on the floor of the room that most is done in, and one of them to play on.
//
//////////////////////////////////////////////////////////////////////////
void CCityHomes::AddMainFloor(void)
{
	SCityHome*	psHome;
	SCityRoom*	psRoom;
	SRoomSpot	sSpot;
	uint32		uiSpot;
	size		uiMain;
	size		ui;
	int32		iWorth;
	int32		iBest;

	psHome = mpcCity->mcRooms.GetHome(masAreas.Tail()->uiHome);
	uiMain = CITY_NONE;
	iBest = -1;
	for (ui = psHome->uiFirstRoom; ui < (size)psHome->uiFirstRoom + psHome->uiRooms; ui++)
	{
		psRoom = mpcCity->mcRooms.GetRoom(ui);
		iWorth = psRoom->uiCells;
		switch (psRoom->uiKind)
		{
		case RK_Living:
		case RK_OpenPlan:
		case RK_Studio:
		case RK_Shack:
		case RK_Squat:
			iWorth += 2000;
			break;
		case RK_SharedKitchen:
			iWorth += 1000;
			break;
		case RK_Bathroom:
			continue;
		default:
			break;
		}
		if ((iWorth > iBest) && (*mauiFound.Get(ui + 1) > *mauiFound.Get(ui)))
		{
			iBest = iWorth;
			uiMain = ui;
		}
	}
	if (uiMain == CITY_NONE)
	{
		return;
	}
	for (uiSpot = *mauiFound.Get(uiMain); uiSpot < *mauiFound.Get(uiMain + 1); uiSpot++)
	{
		sSpot = *masFound.Get((size)uiSpot);
		if (sSpot.uiUse == SU_Floor)
		{
			AddSpot(&sSpot);
		}
	}
	if (!IsSleepersKind(psHome->uiKind) && (masSpots.Tail()->uiUse == SU_Floor))
	{
		sSpot = *masSpots.Tail();
		sSpot.uiTask = PTA_PlayOnFloor;
		sSpot.uiNeed = CN_Fun;
		sSpot.uiAmount = PLAY_WORTH;
		AddSpot(&sSpot);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityHomes::AddShops(void)
{
	SCityLot*	psLot;
	SRoomSpot	sSpot;
	size		ui;
	int32		i;

	for (ui = 0; ui < mpcCity->mcRecords.NumLots(); ui++)
	{
		psLot = mpcCity->mcRecords.GetLot(ui);
		if ((psLot->uiUse != LU_Shops) || !mpcPaths->IsWalkable(psLot->uiDoorX, psLot->uiDoorY))
		{
			continue;
		}
		AddArea(HA_Shops, ui, CITY_NONE);
		sSpot.sPlace = GetInsideOf(psLot);
		sSpot.sBody.Init(0, 0, 0);
		sSpot.uiOffer = ITEM_NONE;
		sSpot.uiRoom = CITY_NONE;
		sSpot.uiProp = 0;
		sSpot.uiAt = AT_Here;
		sSpot.uiUse = SU_Stand;
		sSpot.uiFacing = CS_South;
		sSpot.uiBodyFacing = CS_South;
		sSpot.uiPlace = 0;
		sSpot.uiRole = 0;
		for (i = 0; i < SHOP_SEATS + SHOP_TOILETS; i++)
		{
			sSpot.uiTask = (uint16)((i < SHOP_SEATS) ? PTA_EatOut : PTA_Toilet);
			sSpot.uiNeed = (uint8)((i < SHOP_SEATS) ? CN_Hunger : CN_Toilet);
			sSpot.uiAmount = (uint8)((i < SHOP_SEATS) ? 180 : 255);
			AddSpot(&sSpot);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest to each dwelling and to everywhere that's worked in.
//
//////////////////////////////////////////////////////////////////////////
void CCityHomes::FindShops(void)
{
	SCityLot*	psHome;
	SCityLot*	psShops;
	uint16		uiBest;
	uint16		uiLot;
	size		uiFirst;
	size		uiShops;
	size		ui;
	int32		iFar;
	int32		iBest;

	uiFirst = masAreas.NumElements();
	while ((uiFirst > 0) && (masAreas.Get(uiFirst - 1)->uiArea == HA_Shops))
	{
		uiFirst--;
	}
	uiLot = CITY_NONE;
	uiBest = BEHAVIOUR_NONE;
	for (ui = 0; ui < uiFirst; ui++)
	{
		if (masAreas.Get(ui)->uiLot != uiLot)
		{
			uiLot = masAreas.Get(ui)->uiLot;
			psHome = mpcCity->mcRecords.GetLot(uiLot);
			iBest = INT32_MAX;
			for (uiShops = uiFirst; uiShops < masAreas.NumElements(); uiShops++)
			{
				psShops = mpcCity->mcRecords.GetLot(masAreas.Get(uiShops)->uiLot);
				iFar = abs((int32)psShops->uiDoorX - psHome->uiX) + abs((int32)psShops->uiDoorY - psHome->uiY);
				if (iFar < iBest)
				{
					iBest = iFar;
					uiBest = (uint16)uiShops;
				}
			}
		}
		masAreas.Get(ui)->uiShops = uiBest;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An offer of each spot that's to make one, in its area's list.
//
//////////////////////////////////////////////////////////////////////////
void CCityHomes::AddOffers(COfferTable* pcOffers)
{
	SRoomSpot*	psSpot;
	SOffer		sOffer;
	uint32		uiNone;
	uint32		uiSpot;
	uint32		uiEnd;
	size		ui;

	uiNone = HOME_SPOTS_NONE;
	for (ui = 0; ui < masAreas.NumElements(); ui++)
	{
		uiEnd = masAreas.Get(ui)->uiFirstSpot + masAreas.Get(ui)->uiSpots;
		for (uiSpot = masAreas.Get(ui)->uiFirstSpot; uiSpot < uiEnd; uiSpot++)
		{
			psSpot = masSpots.Get((size)uiSpot);
			if (psSpot->uiTask == BEHAVIOUR_NONE)
			{
				continue;
			}
			sOffer.Init(psSpot->uiTask, (uint16)ui, psSpot->sPlace, psSpot->uiNeed, psSpot->uiAmount);
			sOffer.uiRole = psSpot->uiRole;
			sOffer.uiQueueMost = (uint8)((psSpot->uiTask == PTA_FindWork) ? QUEUE_FOR_WORK : ((psSpot->uiTask != PTA_EatOut) ? 0 : ((masAreas.Get(ui)->uiArea == HA_Shops) ? QUEUE_AT_SHOPS : QUEUE_AT_CANTEEN)));
			psSpot->uiOffer = pcOffers->Add(&sOffer);
			while (mauiOfferSpots.NumElements() <= (size)psSpot->uiOffer)
			{
				mauiOfferSpots.Add(&uiNone);
			}
			*mauiOfferSpots.Get((size)psSpot->uiOffer) = uiSpot;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// HOME_SPOTS_NONE for no offer.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityHomes::GetSpotOfOffer(uint32 uiOffer)
{
	return ((uiOffer != ITEM_NONE) && ((size)uiOffer < mauiOfferSpots.NumElements())) ? *mauiOfferSpots.Get((size)uiOffer) : HOME_SPOTS_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// The first of an area's spots that's a place some step asks for, or the next after uiAfter.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityHomes::FindSpot(uint16 uiArea, uint8 uiAt, uint32 uiAfter)
{
	SHomeArea*	psArea;
	uint32		ui;

	psArea = masAreas.Get(uiArea);
	for (ui = (uiAfter == HOME_SPOTS_NONE) ? psArea->uiFirstSpot : uiAfter + 1; ui < psArea->uiFirstSpot + psArea->uiSpots; ui++)
	{
		if (masSpots.Get((size)ui)->uiAt == uiAt)
		{
			return ui;
		}
	}
	return HOME_SPOTS_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// The first of an area's spots where something's done.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityHomes::FindTaskSpot(uint16 uiArea, uint16 uiTask)
{
	SHomeArea*	psArea;
	uint32		ui;

	psArea = masAreas.Get(uiArea);
	for (ui = psArea->uiFirstSpot; ui < psArea->uiFirstSpot + psArea->uiSpots; ui++)
	{
		if (masSpots.Get((size)ui)->uiTask == uiTask)
		{
			return ui;
		}
	}
	return HOME_SPOTS_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// One of an area's that's where someone stands, one that they only stand at if there is one.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityHomes::FindSpotAt(uint16 uiArea, SPlace sPlace)
{
	SHomeArea*	psArea;
	uint32		uiFound;
	uint32		ui;

	psArea = masAreas.Get(uiArea);
	uiFound = HOME_SPOTS_NONE;
	for (ui = psArea->uiFirstSpot; ui < psArea->uiFirstSpot + psArea->uiSpots; ui++)
	{
		if (masSpots.Get((size)ui)->sPlace.Is(sPlace))
		{
			uiFound = ui;
			if (masSpots.Get((size)ui)->uiUse == SU_Stand)
			{
				return ui;
			}
		}
	}
	return uiFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Somewhere to stand about in a dwelling, each iWhich somewhere else for as long as there's room.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityHomes::FindFloorSpot(uint16 uiArea, int32 iWhich)
{
	SHomeArea*	psArea;
	uint32		auiFound[ROOM_FLOOR_SPOTS];
	uint32		ui;
	int32		iFound;

	psArea = masAreas.Get(uiArea);
	iFound = 0;
	for (ui = psArea->uiFirstSpot; ui < psArea->uiFirstSpot + psArea->uiSpots; ui++)
	{
		if ((masSpots.Get((size)ui)->uiUse == SU_Floor) && (masSpots.Get((size)ui)->uiTask == BEHAVIOUR_NONE) && (iFound < ROOM_FLOOR_SPOTS))
		{
			auiFound[iFound] = ui;
			iFound++;
		}
	}
	return (iFound > 0) ? auiFound[iWhich % iFound] : HOME_SPOTS_NONE;
}
