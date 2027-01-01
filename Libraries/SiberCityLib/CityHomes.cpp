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
#include "BaseLib/HashOf.h"
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Logger.h"
#include "ProceduralLib/CreatureNeeds.h"
#include "ProceduralLib/PersonTasks.h"
#include "CityHomes.h"
#include "OutdoorSpots.h"
#include "ShopTables.h"
#include "CityUnits.h"


#define TERMINAL_FAR	14		//Fine cells between the middle of a terminal and that of the chair it's used from, the two ways together.
#define LARDER_WORTH	160
#define QUEUE_AT_CANTEEN	10	//How many wait their turn at each place,
#define QUEUE_FOR_WORK		40	//and to be found a post.
#define PLAY_WORTH		80
#define SINGING_WORTH	140
#define CARDS_WORTH		110
#define HANGING_WORTH	100
#define CORNER_APART	3		//Fine cells between those who hang about by a shop's door.
#define BAR_NEAR		12		//Game cells from its door, the two ways together.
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
	mauiNextAlike.Init();
	mauiTasks.Init();
	mauiOffices.Init();
	mauiServices.Init();
	mauiWorkKinds.Init();
	masFound.Init();
	mauiFound.Init();
	mauiOfferSpots.Init();
	mauiHomeAreas.Init();
	mauiSharedAreas.Init();
	mauiNear.Init();
	muiDwellings = 0;
	muiOutdoors = BEHAVIOUR_NONE;
	muiStalls = BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityHomes::Kill(void)
{
	mauiNear.Kill();
	mauiSharedAreas.Kill();
	mauiHomeAreas.Kill();
	mauiOfferSpots.Kill();
	mauiFound.Kill();
	masFound.Kill();
	mauiWorkKinds.Kill();
	mauiServices.Kill();
	mauiOffices.Kill();
	mauiTasks.Kill();
	mauiNextAlike.Kill();
	masSpots.Kill();
	masAreas.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The three outlive it.
//
//////////////////////////////////////////////////////////////////////////
void CCityHomes::Make(CCity* pcCity, CIndoorWays* pcWays, CFootPaths* pcPaths)
{
	CArrayTemplate<uint16>	auiShared;	//The lots that have rooms which are shared.
	CRoomSpots				cSpots;
	SHomeArea*				psArea;
	uint64					uiTasks;
	uint32					uiSpot;
	uint32					uiFound;
	uint16					uiNone;
	uint8					uiKind;
	size					ui;

	Kill();
	Init();
	mpcCity = pcCity;
	mpcWays = pcWays;
	mpcPaths = pcPaths;
	cSpots.Init(pcCity->GetGrid(), pcCity->GetRooms(), pcWays);
	for (ui = 0; ui < pcCity->GetRooms()->NumRooms(); ui++)
	{
		uiFound = (uint32)masFound.NumElements();
		mauiFound.Add(&uiFound);
		if (pcWays->GetDoors()->GetRoomWay(ui)->uiDoor != CITY_NONE)
		{
			cSpots.Find(&masFound, (uint16)ui);
		}
	}
	uiFound = (uint32)masFound.NumElements();
	mauiFound.Add(&uiFound);
	cSpots.Kill();

	uiNone = BEHAVIOUR_NONE;
	for (ui = 0; ui < pcCity->GetRooms()->NumHomes(); ui++)
	{
		mauiHomeAreas.Add(&uiNone);
	}
	auiShared.Init();
	for (ui = 0; ui < pcCity->GetRooms()->NumLots(); ui++)
	{
		mauiSharedAreas.Add(&uiNone);
		MakeLot(ui, &auiShared);
	}
	muiDwellings = masAreas.NumElements();
	for (ui = 0; ui < auiShared.NumElements(); ui++)
	{
		MakeShared(*auiShared.Get(ui));
	}
	auiShared.Kill();
	for (ui = 0; ui < muiDwellings; ui++)
	{
		psArea = masAreas.Get(ui);
		psArea->uiShared = *mauiSharedAreas.Get(psArea->uiLot);
	}
	for (ui = 0; ui < pcCity->GetRooms()->NumLots(); ui++)
	{
		if (IsWorkLot(ui))
		{
			MakeWork((uint16)ui, *mauiSharedAreas.Get(ui));
		}
	}
	AddStalls();
	FindShops();
	AddOutdoors();
	if (masAreas.NumElements() >= BEHAVIOUR_NONE)
	{
		gcLogger.Error("CCityHomes: there are more areas than their numbers hold");
	}
	masFound.ReInit();
	mauiFound.ReInit();

	FindNextAlike();
	mauiServices.AddNum(masSpots.NumElements());
	for (ui = 0; ui < masSpots.NumElements(); ui++)
	{
		*mauiServices.Get(ui) = GetServiceOf(masSpots.Get(ui)->uiTask);
		uiKind = FindWorkKindOf((uint32)ui);
		mauiWorkKinds.Add(&uiKind);
	}
	for (ui = 0; ui < masAreas.NumElements(); ui++)
	{
		psArea = masAreas.Get(ui);
		uiTasks = 0;
		for (uiSpot = psArea->uiFirstSpot; uiSpot < psArea->uiFirstSpot + psArea->uiSpots; uiSpot++)
		{
			uiTasks |= (uint64)1 << (masSpots.Get((size)uiSpot)->uiTask & 63);
		}
		mauiTasks.Add(&uiTasks);
		uiSpot = ((ui >= muiDwellings) && (psArea->uiArea == HA_Staff)) ? FindTaskSpot((uint16)ui, PTA_FindWork) : HOME_SPOTS_NONE;
		if (uiSpot != HOME_SPOTS_NONE)
		{
			mauiOffices.Add(&uiSpot);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CCityHomes::NumDwellings(void) const { return muiDwellings; }
size CCityHomes::NumAreas(void) const { return masAreas.NumElements(); }
uint16 CCityHomes::GetOutdoors(void) const { return muiOutdoors; }
uint16 CCityHomes::GetFirstStall(void) const { return muiStalls; }
size CCityHomes::NumSpots(void) const { return masSpots.NumElements(); }
size CCityHomes::NumOffices(void) const { return mauiOffices.NumElements(); }
uint32 CCityHomes::GetOffice(size uiOffice) { return *mauiOffices.Get(uiOffice); }
uint8 CCityHomes::GetService(uint32 uiSpot) { return *mauiServices.Get((size)uiSpot); }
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
		if ((mpcWays->GetDoors()->GetRoomWay(ui)->uiDoor == CITY_NONE) && (mpcCity->GetRooms()->GetRoom(ui)->uiKind != RK_Core))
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

	psLot = mpcCity->GetRooms()->GetLot(uiLot);
	if (!mpcCity->GetRooms()->IsDivided(uiLot))
	{
		return;
	}
	bShared = false;
	uiFridge = HOME_SPOTS_NONE;
	for (ui = psLot->uiFirstRoom; ui < (size)psLot->uiFirstRoom + psLot->uiRooms; ui++)
	{
		psRoom = mpcCity->GetRooms()->GetRoom(ui);
		if ((psRoom->uiHome != CITY_NONE) && !IsSleepersKind(mpcCity->GetRooms()->GetHome(psRoom->uiHome)->uiKind))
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
		if (!IsHomeKind(mpcCity->GetRooms()->GetHome(ui)->uiKind) || !IsReached(mpcCity->GetRooms()->GetHome(ui)))
		{
			continue;
		}
		if (IsSleepersKind(mpcCity->GetRooms()->GetHome(ui)->uiKind))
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
	psArea->uiToilet = BEHAVIOUR_NONE;
	psArea->uiServices = 0;
	psArea->uiArea = (uint8)eArea;
	psArea->uiKind = (uint8)((uiHome != CITY_NONE) ? mpcCity->GetRooms()->GetHome(uiHome)->uiKind : (uint8)HK_None);
	psArea->uiBeds = 0;
	psArea->uiCots = 0;
	psArea->bLate = false;
	if ((uiHome != CITY_NONE) && !IsSleepersKind(psArea->uiKind))
	{
		*mauiHomeAreas.Get(uiHome) = (uint16)(masAreas.NumElements() - 1);
	}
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
	if (masAreas.Tail()->uiSpots == UINT16_MAX)
	{
		gcLogger.Error("CCityHomes: an area has more spots than its count holds");
		return;
	}
	masSpots.Add(&sSpot);
	masAreas.Tail()->uiSpots++;
}


//////////////////////////////////////////////////////////////////////////
//
// The kind of home or firm that a room's in, HK_None for one that's everybody's.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityHomes::GetHomeKindOf(uint16 uiRoom)
{
	uint16	uiHome;

	uiHome = mpcCity->GetRooms()->GetRoom(uiRoom)->uiHome;
	return (uiHome != CITY_NONE) ? mpcCity->GetRooms()->GetHome(uiHome)->uiKind : (uint8)HK_None;
}


//////////////////////////////////////////////////////////////////////////
//
// What a thing's for in one kind of room and not in another.  iChairs is how many of a card room's chairs there have been:
// one is the moneylender's, and one is for whoever's come to borrow.  False if it's nothing there.
//
//////////////////////////////////////////////////////////////////////////
bool CCityHomes::SetForRoom(SRoomSpot* psSpot, uint8 uiRoom, int32 iChairs)
{
	if ((uiRoom == RK_CardRoom) && (psSpot->uiProp == PR_SteelChair) && (iChairs > 0))
	{
		psSpot->uiAt = AT_Here;
		psSpot->uiTask = (uint16)((iChairs == 1) ? PTA_BorrowMoney : PTA_PlayCards);
		psSpot->uiNeed = (uint8)((iChairs == 1) ? NEED_NONE : CN_Fun);
		psSpot->uiAmount = (uint8)((iChairs == 1) ? 0 : CARDS_WORTH);
	}
	else if (((uiRoom == RK_Bar) || (uiRoom == RK_CardRoom)) && (psSpot->uiProp == PR_Pinball))
	{
		psSpot->uiTask = PTA_PlayPinball;
	}
	else if ((uiRoom == RK_Bank) && (psSpot->uiProp == PR_Armchair))
	{
		psSpot->uiAt = AT_Here;
		psSpot->uiTask = PTA_SeeAboutLoan;
		psSpot->uiNeed = NEED_NONE;
		psSpot->uiAmount = 0;
	}
	else if ((uiRoom == RK_Booth) && (psSpot->uiProp == PR_BoothBench))
	{
		psSpot->uiAt = AT_Here;
		psSpot->uiTask = PTA_Sing;
		psSpot->uiNeed = CN_Fun;
		psSpot->uiAmount = SINGING_WORTH;
	}
	else if ((uiRoom == RK_Changing) && (psSpot->uiProp == PR_Lockers))
	{
		psSpot->uiAt = PAT_Locker;
	}
	else if ((uiRoom == RK_Games) && (psSpot->uiUse == SU_Floor))
	{
		psSpot->uiTask = PTA_HangAbout;
		psSpot->uiNeed = CN_Company;
		psSpot->uiAmount = HANGING_WORTH;
	}
	else if ((uiRoom == RK_Classroom) && (psSpot->uiProp == PR_SteelChair))
	{
		psSpot->uiAt = CPA_SchoolDesk;
		psSpot->uiTask = BEHAVIOUR_NONE;
	}
	else if ((uiRoom == RK_Nursery) && (psSpot->uiProp == PR_Cot))
	{
		psSpot->uiAt = CPA_NurseryCot;
	}
	return (psSpot->uiAt != PAT_Goods) || (uiRoom == RK_CornerShop) || (uiRoom == RK_Supermarket) || (uiRoom == RK_Market);
}


//////////////////////////////////////////////////////////////////////////
//
// Those of a room's that uiWhich says (SPOTS_...).  A seat that someone works at is no other seat, but what else they
// work at is anyone's too, unless it's worked at from behind.
//
//////////////////////////////////////////////////////////////////////////
void CCityHomes::AddRoom(uint16 uiRoom, uint8 uiWhich)
{
	SRoomSpot	sSpot;
	SRoomSpot	sRound;
	uint32		ui;
	uint8		uiKind;
	uint8		uiHome;
	int32		iChairs;
	bool		bPost;
	bool		bRound;

	uiKind = mpcCity->GetRooms()->GetRoom(uiRoom)->uiKind;
	uiHome = GetHomeKindOf(uiRoom);
	bRound = (uiWhich & SPOTS_ROUND) != 0;
	iChairs = 0;
	for (ui = *mauiFound.Get(uiRoom); ui < *mauiFound.Get((size)uiRoom + 1); ui++)
	{
		sSpot = *masFound.Get((size)ui);
		if ((sSpot.uiUse == SU_Floor) && (sSpot.uiTask == BEHAVIOUR_NONE) && bRound)
		{
			sRound = sSpot;
			sRound.uiAt = PAT_Round;
			AddSpot(&sRound);
			bRound = false;
		}
		if (!SetForRoom(&sSpot, uiKind, iChairs))
		{
			continue;
		}
		iChairs += (sSpot.uiProp == PR_SteelChair) ? 1 : 0;
		if (sSpot.uiUse == SU_Floor)
		{
			if ((sSpot.uiTask != BEHAVIOUR_NONE) && ((uiWhich & SPOTS_OTHERS) != 0))
			{
				AddSpot(&sSpot);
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
		bPost = (FindWorkKind(uiKind, uiHome, sSpot.uiProp) != WORK_KIND_NONE) && (IsWorkedFromBehind(sSpot.uiProp) ? (sSpot.uiUse == SU_Behind) : (sSpot.uiAt != AT_Here) || (sSpot.uiUse == SU_Stand));
		if (((uiWhich & SPOTS_OTHERS) != 0) && (sSpot.uiAt != PAT_Post) && (!bPost || (sSpot.uiUse == SU_Stand)))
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

	psHome = mpcCity->GetRooms()->GetHome(uiHome);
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
		*mauiHomeAreas.Get(uiHome) = BEHAVIOUR_NONE;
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

	psHome = mpcCity->GetRooms()->GetHome(uiHome);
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
// The rooms of a lot that are everybody's, and those that pods and bunks go with.  Those are locked, so not if somebody there has a home of their own.
//
//////////////////////////////////////////////////////////////////////////
void CCityHomes::MakeShared(uint16 uiLot)
{
	SLotRooms*	psLot;
	SCityRoom*	psRoom;
	size		ui;
	bool		bSleepers;

	psLot = mpcCity->GetRooms()->GetLot(uiLot);
	bSleepers = IsAllSleepers(uiLot);
	AddArea(HA_Shared, uiLot, CITY_NONE);
	*mauiSharedAreas.Get(uiLot) = (uint16)(masAreas.NumElements() - 1);
	for (ui = psLot->uiFirstRoom; ui < (size)psLot->uiFirstRoom + psLot->uiRooms; ui++)
	{
		psRoom = mpcCity->GetRooms()->GetRoom(ui);
		if ((psRoom->uiHome == CITY_NONE) ? !IsStaffRoom(psRoom->uiKind) : bSleepers && IsSleepersKind(mpcCity->GetRooms()->GetHome(psRoom->uiHome)->uiKind))
		{
			AddRoom((uint16)ui, SPOTS_OTHERS);
		}
	}
	SetSeats();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether everybody who lives in a building only has a place to sleep, and so shares all else in the rooms they sleep in.
//
//////////////////////////////////////////////////////////////////////////
bool CCityHomes::IsAllSleepers(uint16 uiLot)
{
	SLotRooms*	psLot;
	uint8		uiKind;
	size		ui;

	psLot = mpcCity->GetRooms()->GetLot(uiLot);
	for (ui = psLot->uiFirstHome; ui < (size)psLot->uiFirstHome + psLot->uiHomes; ui++)
	{
		uiKind = mpcCity->GetRooms()->GetHome(ui)->uiKind;
		if ((uiKind < HK_Firm) && !IsSleepersKind(uiKind))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether some of its rooms are let to firms, or are shops.
//
//////////////////////////////////////////////////////////////////////////
bool CCityHomes::IsWorkLot(size uiLot)
{
	SLotRooms*	psLot;
	uint8		uiUse;
	size		ui;

	psLot = mpcCity->GetRooms()->GetLot(uiLot);
	if (!mpcCity->GetRooms()->IsDivided(uiLot))
	{
		return false;
	}
	for (ui = psLot->uiFirstHome; ui < (size)psLot->uiFirstHome + psLot->uiHomes; ui++)
	{
		if (IsFirmKind(mpcCity->GetRooms()->GetHome(ui)->uiKind) || IsOpenKind(mpcCity->GetRooms()->GetHome(ui)->uiKind))
		{
			return true;
		}
	}
	uiUse = mpcCity->GetRecords()->GetLot(uiLot)->uiUse;
	return (uiUse == LU_Offices) || (uiUse == LU_DataHall);
}


//////////////////////////////////////////////////////////////////////////
//
// What's for all of those who work in a building, with whoever sees to the rooms that are everybody's.  A building that
// has no such rooms has none of it: BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityHomes::MakeStaff(uint16 uiLot, uint16 uiShared)
{
	SLotRooms*	psLot;
	SCityRoom*	psRoom;
	uint16		uiStaff;
	size		ui;

	if (uiShared == BEHAVIOUR_NONE)
	{
		return BEHAVIOUR_NONE;
	}
	psLot = mpcCity->GetRooms()->GetLot(uiLot);
	uiStaff = (uint16)masAreas.NumElements();
	AddArea(HA_Staff, uiLot, CITY_NONE);
	masAreas.Tail()->uiShared = uiShared;
	masAreas.Tail()->uiStaff = uiStaff;
	for (ui = psLot->uiFirstRoom; ui < (size)psLot->uiFirstRoom + psLot->uiRooms; ui++)
	{
		psRoom = mpcCity->GetRooms()->GetRoom(ui);
		if (psRoom->uiHome == CITY_NONE)
		{
			AddRoom((uint16)ui, IsStaffRoom(psRoom->uiKind) ? SPOTS_POSTS | SPOTS_OTHERS | SPOTS_ROUND : SPOTS_POSTS | SPOTS_ROUND);
		}
	}
	KeepMost();
	return uiStaff;
}


//////////////////////////////////////////////////////////////////////////
//
// Its staff's, and then each firm and each shop that's in it.  The beds are a hospital's, a nursery's and those of cells.
//
//////////////////////////////////////////////////////////////////////////
void CCityHomes::MakeWork(uint16 uiLot, uint16 uiShared)
{
	SLotRooms*	psLot;
	SCityHome*	psFirm;
	uint16		uiStaff;
	size		uiFirm;
	size		ui;
	uint8		uiWhich;
	bool		bShop;

	psLot = mpcCity->GetRooms()->GetLot(uiLot);
	uiStaff = MakeStaff(uiLot, uiShared);
	for (uiFirm = psLot->uiFirstHome; uiFirm < (size)psLot->uiFirstHome + psLot->uiHomes; uiFirm++)
	{
		psFirm = mpcCity->GetRooms()->GetHome(uiFirm);
		bShop = IsOpenKind(psFirm->uiKind);
		if (!IsFirmKind(psFirm->uiKind) && (!bShop || (mpcWays->GetDoors()->GetRoomWay(psFirm->uiFirstRoom)->uiDoor == CITY_NONE)))
		{
			continue;
		}
		AddArea(bShop ? HA_Shop : HA_Firm, uiLot, (uint16)uiFirm);
		masAreas.Tail()->uiShared = uiShared;
		masAreas.Tail()->uiStaff = uiStaff;
		uiWhich = SPOTS_POSTS | SPOTS_OTHERS | SPOTS_BEDS | ((bShop || (psFirm->uiKind == HK_Prison)) ? SPOTS_ROUND : 0);
		for (ui = psFirm->uiFirstRoom; ui < (size)psFirm->uiFirstRoom + psFirm->uiRooms; ui++)
		{
			if (mpcCity->GetRooms()->GetRoom(ui)->uiHome == (uint16)uiFirm)
			{
				AddRoom((uint16)ui, uiWhich);
			}
		}
		KeepMost();
		if (bShop)
		{
			AddCorner((uint16)uiFirm);
			SetServices();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Two can hang about in the street by the door of a noodle bar or a corner shop, if it has one of its own.
//
//////////////////////////////////////////////////////////////////////////
void CCityHomes::AddCorner(uint16 uiHome)
{
	SCityHome*		psHome;
	SCityRoom*		psRoom;
	SStreetDoor*	psDoor;
	SRoomSpot		sSpot;
	SInt32Vec2		sFine;
	int32			i;

	psHome = mpcCity->GetRooms()->GetHome(uiHome);
	psRoom = mpcCity->GetRooms()->GetRoom(psHome->uiFirstRoom);
	psDoor = mpcWays->GetDoors()->Get(mpcWays->GetDoors()->GetRoomWay(psHome->uiFirstRoom)->uiDoor);
	if (((psRoom->uiKind != RK_CornerShop) && (psRoom->uiKind != RK_NoodleBar)) || (mpcWays->GetRoomAt(MakeCityPlace(psDoor->sInside, 0)) != psHome->uiFirstRoom))
	{
		return;
	}
	for (i = 0; i < 2; i++)
	{
		sFine.Init(psDoor->sOutside.x * PATTERN_SIZE + PATTERN_SIZE / 2 - CORNER_APART / 2 + i * CORNER_APART, psDoor->sOutside.y * PATTERN_SIZE + PATTERN_SIZE / 2 + i);
		InitSpot(&sSpot, CITY_NONE, 0, SU_Floor);
		SetSpotNeed(&sSpot, PTA_HangAbout, CN_Company, HANGING_WORTH);
		sSpot.sPlace = MakeCityPlace(sFine, 0);
		sSpot.sBody = GetFineMiddle(sFine, mpcWays->GetFloorHeight(sFine, 0));
		sSpot.uiFacing = (uint8)(i * 2 + 1);
		sSpot.uiBodyFacing = sSpot.uiFacing;
		sSpot.uiPlace = (uint8)i;
		AddSpot(&sSpot);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The last area: every bench and vending machine out of doors, and the gardens on the roofs.
//
//////////////////////////////////////////////////////////////////////////
void CCityHomes::AddOutdoors(void)
{
	CArrayTemplate<SRoomSpot>	asThings;
	COutdoorSpots				cSpots;
	size						ui;

	muiOutdoors = (uint16)masAreas.NumElements();
	AddArea(HA_Outdoors, CITY_NONE, CITY_NONE);
	asThings.Init();
	cSpots.Init(mpcCity->GetGrid(), mpcPaths);
	cSpots.Find(&asThings);
	cSpots.FindOnRoofs(&asThings, mpcWays);
	cSpots.Kill();
	for (ui = 0; ui < asThings.NumElements(); ui++)
	{
		AddSpot(asThings.Get(ui));
	}
	asThings.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every food stall in the street that somebody can serve at, each with where they do it first.
//
//////////////////////////////////////////////////////////////////////////
void CCityHomes::AddStalls(void)
{
	CArrayTemplate<SRoomSpot>	asPlaces;
	CArrayTemplate<SInt32Vec2>	asPosts;	//Where those who serve stand.
	COutdoorSpots				cSpots;
	SInt32Vec2					sCell;
	uint16						uiLot;
	size						uiPost;
	size						ui;

	asPlaces.Init();
	cSpots.Init(mpcCity->GetGrid(), mpcPaths);
	cSpots.FindStalls(&asPlaces);
	asPosts.Init();
	for (ui = 0; ui < asPlaces.NumElements(); ui++)
	{
		if (asPlaces.Get(ui)->uiAt == PAT_Post)
		{
			sCell = GetPlaceCell(asPlaces.Get(ui)->sPlace);
			asPosts.Add(&sCell);
		}
	}
	uiPost = 0;
	muiStalls = (uint16)masAreas.NumElements();
	uiLot = CITY_NONE;
	for (ui = 0; ui < asPlaces.NumElements(); ui++)
	{
		if (asPlaces.Get(ui)->uiAt == PAT_Post)
		{
			sCell = *asPosts.Get(uiPost);
			mpcPaths->GetMeasures()->Measure(&asPosts, uiPost);
			uiPost++;
			uiLot = FindLotBy(sCell);
			if (uiLot != CITY_NONE)
			{
				AddArea(HA_Shop, uiLot, CITY_NONE);
				masAreas.Tail()->uiServices = (uint32)1 << SV_Stall;
				masAreas.Tail()->uiToilet = FindToilet(sCell);
				masAreas.Tail()->bLate = IsNearBar(sCell);
			}
		}
		if (uiLot != CITY_NONE)
		{
			AddSpot(asPlaces.Get(ui));
		}
	}
	asPosts.Kill();
	cSpots.Kill();
	asPlaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The one whose door's the nearest.  CITY_NONE if the city has none that can be walked to.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityHomes::FindLotBy(SInt32Vec2 sCell)
{
	SCityLot*	psLot;
	size		ui;
	uint16		uiNearest;
	int32		iNearest;
	int32		iFar;

	uiNearest = CITY_NONE;
	iNearest = INT32_MAX;
	for (ui = 0; ui < mpcCity->GetRooms()->NumLots(); ui++)
	{
		psLot = mpcCity->GetRecords()->GetLot(ui);
		iFar = abs(sCell.x - psLot->uiDoorX) + abs(sCell.y - psLot->uiDoorY);
		if ((iFar < iNearest) && mpcPaths->IsWalkable(psLot->uiDoorX, psLot->uiDoorY))
		{
			iNearest = iFar;
			uiNearest = (uint16)ui;
		}
	}
	return uiNearest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityHomes::IsNearBar(SInt32Vec2 sCell)
{
	SInt32Vec2	sDoor;
	size		ui;

	for (ui = muiDwellings; ui < masAreas.NumElements(); ui++)
	{
		if ((masAreas.Get(ui)->uiServices & ((uint32)1 << SV_Bar)) != 0)
		{
			sDoor = GetShopDoor((uint16)ui);
			if (abs(sCell.x - sDoor.x) + abs(sCell.y - sDoor.y) <= BAR_NEAR)
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The area with the nearest toilet on foot, by the street door of its building: somebody's home as well, as few buildings have one
// for everybody.  Whoever serves at a stall has an arrangement with those who live there.  BEHAVIOUR_NONE if there's none.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityHomes::FindToilet(SInt32Vec2 sCell)
{
	SCityLot*	psLot;
	uint32		uiSpot;
	uint16		uiNearest;
	size		ui;
	int32		iNearest;
	int32		iFar;
	bool		bToilet;

	mpcPaths->GetMeasures()->Measure(sCell);
	uiNearest = BEHAVIOUR_NONE;
	iNearest = FOOT_FAR_NONE;
	for (ui = 0; ui < masAreas.NumElements(); ui++)
	{
		psLot = mpcCity->GetRecords()->GetLot(masAreas.Get(ui)->uiLot);
		iFar = mpcPaths->GetMeasures()->GetMeasured(SInt32Vec2(psLot->uiDoorX, psLot->uiDoorY));
		bToilet = false;
		for (uiSpot = masAreas.Get(ui)->uiFirstSpot; (iFar < iNearest) && !bToilet && (uiSpot < masAreas.Get(ui)->uiFirstSpot + masAreas.Get(ui)->uiSpots); uiSpot++)
		{
			bToilet = masSpots.Get((size)uiSpot)->uiTask == PTA_Toilet;
		}
		if (bToilet)
		{
			iNearest = iFar;
			uiNearest = (uint16)ui;
		}
	}
	return uiNearest;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an area's a food stall in the street.
//
//////////////////////////////////////////////////////////////////////////
bool CCityHomes::IsStall(uint16 uiArea) { return (masAreas.Get(uiArea)->uiArea == HA_Shop) && (masAreas.Get(uiArea)->uiHome == CITY_NONE); }


//////////////////////////////////////////////////////////////////////////
//
// The game cell in the street that a shop's gone into from, or where a stall is.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CCityHomes::GetShopDoor(uint16 uiShop)
{
	SHomeArea*	psShop;

	psShop = masAreas.Get(uiShop);
	if (psShop->uiHome == CITY_NONE)
	{
		return GetPlaceCell(masSpots.Get((size)psShop->uiFirstSpot)->sPlace);
	}
	return mpcWays->GetDoors()->Get(mpcWays->GetDoors()->GetRoomWay(mpcCity->GetRooms()->GetHome(psShop->uiHome)->uiFirstRoom)->uiDoor)->sOutside;
}


//////////////////////////////////////////////////////////////////////////
//
// What the last area, a shop's, is for.
//
//////////////////////////////////////////////////////////////////////////
void CCityHomes::SetServices(void)
{
	SHomeArea*	psArea;
	SRoomSpot*	psSpot;
	uint32		uiSpot;
	uint8		uiService;

	psArea = masAreas.Tail();
	for (uiSpot = psArea->uiFirstSpot; uiSpot < psArea->uiFirstSpot + psArea->uiSpots; uiSpot++)
	{
		psSpot = masSpots.Get((size)uiSpot);
		uiService = (uint8)((psSpot->uiAt == PAT_Goods) ? (uint8)SV_Food : ((psSpot->uiAt == PAT_Washer) ? (uint8)SV_Laundry : GetServiceOf(psSpot->uiTask)));
		psArea->uiServices |= (uiService != SV_None) ? (uint32)1 << uiService : 0;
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
		uiKind = FindWorkKindOf(uiSpot);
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
// What someone works as at a spot, WORK_KIND_NONE for one that's not for that.  It's looked for while they're made, and
// known after.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityHomes::GetWorkKindOf(uint32 uiSpot) { return *mauiWorkKinds.Get((size)uiSpot); }
uint8 CCityHomes::FindWorkKindOf(uint32 uiSpot)
{
	SRoomSpot*	psSpot;

	psSpot = masSpots.Get((size)uiSpot);
	if (psSpot->uiAt != PAT_Post)
	{
		return WORK_KIND_NONE;
	}
	if (psSpot->uiRoom == CITY_NONE)
	{
		return FindWorkKind(RK_None, HK_None, psSpot->uiProp);
	}
	return FindWorkKind(mpcCity->GetRooms()->GetRoom(psSpot->uiRoom)->uiKind, GetHomeKindOf(psSpot->uiRoom), psSpot->uiProp);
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

	psHome = mpcCity->GetRooms()->GetHome(masAreas.Tail()->uiHome);
	uiMain = CITY_NONE;
	iBest = -1;
	for (ui = psHome->uiFirstRoom; ui < (size)psHome->uiFirstRoom + psHome->uiRooms; ui++)
	{
		psRoom = mpcCity->GetRooms()->GetRoom(ui);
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
// Those nearest to each lot that somebody lives or works in, for each thing that shops are for.
//
//////////////////////////////////////////////////////////////////////////
void CCityHomes::FindShops(void)
{
	CArrayTemplate<uint8>		abUsed;
	CArrayTemplate<SInt32Vec2>	asDoors;	//Of the lots that are used, in order.
	SInt32Vec2				sDoor;
	SCityLot*				psLot;
	SHomeArea*				psShop;
	uint16*					puiNear;
	int32					aaiFar[SV_Num][SHOPS_NEAR];
	uint16					uiNone;
	uint8					uiService;
	uint8					uiUsed;
	size					uiLot;
	size					uiShop;
	size					uiDoor;
	size					ui;
	int32					iFar;
	int32					i;

	uiNone = BEHAVIOUR_NONE;
	uiUsed = 0;
	abUsed.Init();
	for (uiLot = 0; uiLot < mpcCity->GetRooms()->NumLots(); uiLot++)
	{
		abUsed.Add(&uiUsed);
	}
	for (ui = 0; ui < masAreas.NumElements(); ui++)
	{
		*abUsed.Get(masAreas.Get(ui)->uiLot) = 1;
	}
	asDoors.Init();
	for (uiLot = 0; uiLot < abUsed.NumElements(); uiLot++)
	{
		if (*abUsed.Get(uiLot) != 0)
		{
			psLot = mpcCity->GetRecords()->GetLot(uiLot);
			sDoor.Init(psLot->uiDoorX, psLot->uiDoorY);
			asDoors.Add(&sDoor);
		}
	}
	uiDoor = 0;
	for (uiLot = 0; uiLot < mpcCity->GetRooms()->NumLots(); uiLot++)
	{
		for (i = 0; i < SV_Num * SHOPS_NEAR; i++)
		{
			mauiNear.Add(&uiNone);
			aaiFar[i / SHOPS_NEAR][i % SHOPS_NEAR] = INT32_MAX;
		}
		if (*abUsed.Get(uiLot) == 0)
		{
			continue;
		}
		mpcPaths->GetMeasures()->Measure(&asDoors, uiDoor);
		uiDoor++;
		for (uiShop = muiDwellings; uiShop < masAreas.NumElements(); uiShop++)
		{
			psShop = masAreas.Get(uiShop);
			if (psShop->uiArea != HA_Shop)
			{
				continue;
			}
			iFar = mpcPaths->GetMeasures()->GetMeasured(GetShopDoor((uint16)uiShop));
			for (uiService = 0; uiService < SV_Num; uiService++)
			{
				if (((psShop->uiServices & ((uint32)1 << uiService)) == 0) || (iFar >= aaiFar[uiService][SHOPS_NEAR - 1]))
				{
					continue;
				}
				puiNear = mauiNear.Get((uiLot * SV_Num + uiService) * SHOPS_NEAR);
				for (i = SHOPS_NEAR - 1; (i > 0) && (aaiFar[uiService][i - 1] > iFar); i--)
				{
					aaiFar[uiService][i] = aaiFar[uiService][i - 1];
					puiNear[i] = puiNear[i - 1];
				}
				aaiFar[uiService][i] = iFar;
				puiNear[i] = (uint16)uiShop;
			}
		}
	}
	asDoors.Kill();
	abUsed.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// BEHAVIOUR_NONE if there are fewer than that.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityHomes::GetNearShop(uint16 uiLot, uint8 uiService, int32 iWhich)
{
	return *mauiNear.Get(((size)uiLot * SV_Num + uiService) * SHOPS_NEAR + iWhich);
}


//////////////////////////////////////////////////////////////////////////
//
// A home's, a firm's or a shop's, or BEHAVIOUR_NONE for one that isn't lived in.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityHomes::GetAreaOf(uint16 uiHome) { return *mauiHomeAreas.Get(uiHome); }


//////////////////////////////////////////////////////////////////////////
//
// That of the room a place is in: what's shared if the room's nobody's, or is one of beds.  BEHAVIOUR_NONE in the street.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityHomes::GetAreaAt(SPlace sPlace)
{
	SCityRoom*	psRoom;
	uint16		uiRoom;

	if (GetPlaceStorey(sPlace) == CITY_PLACE_INSIDE)
	{
		return BEHAVIOUR_NONE;
	}
	uiRoom = mpcWays->GetRoomAt(sPlace);
	if (uiRoom == CITY_NONE)
	{
		return BEHAVIOUR_NONE;
	}
	psRoom = mpcCity->GetRooms()->GetRoom(uiRoom);
	if ((psRoom->uiHome != CITY_NONE) && !IsSleepersKind(mpcCity->GetRooms()->GetHome(psRoom->uiHome)->uiKind))
	{
		return GetAreaOf(psRoom->uiHome);
	}
	return *mauiSharedAreas.Get(psRoom->uiLot);
}


//////////////////////////////////////////////////////////////////////////
//
// One of an area's spots of a kind, always the same by uiChance.  HOME_SPOTS_NONE if it has none.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityHomes::PickSpot(uint16 uiArea, uint8 uiAt, uint32 uiChance)
{
	uint32	uiSpot;
	uint32	uiFound;
	uint32	uiSeen;

	uiFound = HOME_SPOTS_NONE;
	uiSeen = 0;
	for (uiSpot = FindSpot(uiArea, uiAt); uiSpot != HOME_SPOTS_NONE; uiSpot = FindSpot(uiArea, uiAt, uiSpot))
	{
		uiSeen++;
		uiFound = (HashMix32(uiChance + uiSpot) % uiSeen == 0) ? uiSpot : uiFound;
	}
	return uiFound;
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
			sOffer.uiQueueMost = (psSpot->uiTask == PTA_FindWork) ? (uint8)QUEUE_FOR_WORK : (((psSpot->uiTask == PTA_EatOut) && (masAreas.Get(ui)->uiArea != HA_Shop)) ? (uint8)QUEUE_AT_CANTEEN : GetServiceQueue(psSpot->uiTask));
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
// There are thousands of spots out of doors, and hungry people go through the few with a machine again and again.
//
//////////////////////////////////////////////////////////////////////////
void CCityHomes::FindNextAlike(void)
{
	CArrayTemplate<uint32>	auiLast;	//By task, the spot of the area that was found last.
	SHomeArea*				psArea;
	uint32*					puiLast;
	uint32					uiNone;
	uint32					uiSpot;
	size					uiTask;
	size					ui;

	uiNone = HOME_SPOTS_NONE;
	auiLast.Init();
	mauiNextAlike.AddNum(masSpots.NumElements());
	for (ui = 0; ui < masAreas.NumElements(); ui++)
	{
		psArea = masAreas.Get(ui);
		auiLast.ReInit();
		for (uiSpot = psArea->uiFirstSpot + psArea->uiSpots; uiSpot > psArea->uiFirstSpot; uiSpot--)
		{
			uiTask = masSpots.Get((size)uiSpot - 1)->uiTask;
			uiTask = (uiTask == BEHAVIOUR_NONE) ? 0 : uiTask + 1;
			while (auiLast.NumElements() <= uiTask)
			{
				auiLast.Add(&uiNone);
			}
			puiLast = auiLast.Get(uiTask);
			*mauiNextAlike.Get((size)uiSpot - 1) = *puiLast;
			*puiLast = uiSpot - 1;
		}
	}
	auiLast.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The first of an area's spots where something's done, or the next after uiAfter, which is one of them.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityHomes::FindTaskSpot(uint16 uiArea, uint16 uiTask, uint32 uiAfter)
{
	SHomeArea*	psArea;
	uint32		ui;

	if ((uiArea < mauiTasks.NumElements()) && (((*mauiTasks.Get(uiArea) >> (uiTask & 63)) & 1) == 0))
	{
		return HOME_SPOTS_NONE;
	}
	if ((uiAfter != HOME_SPOTS_NONE) && (uiAfter < mauiNextAlike.NumElements()))
	{
		return *mauiNextAlike.Get((size)uiAfter);
	}
	psArea = masAreas.Get(uiArea);
	for (ui = (uiAfter == HOME_SPOTS_NONE) ? psArea->uiFirstSpot : uiAfter + 1; ui < psArea->uiFirstSpot + psArea->uiSpots; ui++)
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
