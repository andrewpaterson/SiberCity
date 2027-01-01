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
#include "BaseLib/HashOf.h"
#include "CityOutdoors.h"
#include "CityFounding.h"
#include "FoundingServices.h"
#include "CityRoutes.h"
#include "DriveWays.h"
#include "HomeTables.h"
#include "ServiceHours.h"
#include "ShopTables.h"


#define OFFICERS_A_VAN		16		//Two enforcers have one, so there's one of them to every eight officers.
#define PEOPLE_TO_A_TAXI	200
#define MEDICS_APART		64	//Game cells between the telephones that a medic waits by,
#define MEDIC_FROM_HOME		200	//and at most from where they live.
#define CLINIC_FROM_SLUM	240	//From a slum's middle to a clinic that's open at night for those who live there, at most.
#define KEEPERS_APART		20	//Game cells from one park keeper's post to the next.
#define KEEPER_PLANTS		8	//How many that they can see to there have to be round it.
#define KEEPER_FROM_HOME	120	//Game cells, at most.
#define TAXI_KEPT_FAR		40	//Game cells from its driver's home.
#define RANK_FAR			20	//Game cells from a bar.
#define RANK_BESIDE			2		//As far as this from where one stands there's room for the next.
#define RANK_FROM_HOME		110	//Game cells from where whoever waits there lives, at most.
#define RANKS_APART			150	//Game cells from the next that are as good as any more.
#define STATION_SHIFTS		2
#define STATION_SHIFT		(9 * 60 + 30)	//Minutes: longer than half of a day's trains, so that there's some time to change over.
#define STATION_OPENS		(5 * 60)
#define STATION_SHUTS		(23 * 60 + 30)
#define STATION_DAYS_APART	3
#define BOOTH_NEAR			7	//Game cells from the foot of a platform's stairs to the way into its ticket booth, at most.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CFoundingServices::Init(CCityFounding* pcFounding)
{
	mpcFounding = pcFounding;
	mpcPeople = pcFounding->GetPeople();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody's to work at a spot of a workplace, at any hours.
//
//////////////////////////////////////////////////////////////////////////
bool CFoundingServices::IsPostAt(uint16 uiArea, uint32 uiSpot)
{
	uint16	uiPost;

	for (uiPost = 0; uiPost < mpcPeople->GetWork()->Num(); uiPost++)
	{
		if ((mpcPeople->GetWork()->Get(uiPost)->uiWorkplace == uiArea) && (mpcPeople->GetWork()->GetSpotOf(uiPost) == uiSpot))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Where nobody else works or is wanted: one that others only come by, if there is one, and otherwise any.
//
//////////////////////////////////////////////////////////////////////////
uint32 CFoundingServices::FindDriversSpot(uint16 uiArea)
{
	SHomeArea*	psArea;
	uint32		uiSpot;

	for (uiSpot = mpcPeople->GetParts()->pcHomes->FindSpot(uiArea, PAT_Round); uiSpot != HOME_SPOTS_NONE; uiSpot = mpcPeople->GetParts()->pcHomes->FindSpot(uiArea, PAT_Round, uiSpot))
	{
		if ((mpcPeople->GetParts()->pcHomes->GetWorkKindOf(uiSpot) == WORK_KIND_NONE) && !IsPostAt(uiArea, uiSpot))
		{
			return uiSpot;
		}
	}
	psArea = mpcPeople->GetArea(uiArea);
	for (uiSpot = psArea->uiFirstSpot; uiSpot < psArea->uiFirstSpot + psArea->uiSpots; uiSpot++)
	{
		if ((mpcPeople->GetParts()->pcHomes->GetWorkKindOf(uiSpot) == WORK_KIND_NONE) && !IsPostAt(uiArea, uiSpot))
		{
			return uiSpot;
		}
	}
	return HOME_SPOTS_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// The post of whoever drives it on one shift, where they go before each round, or after that of whoever goes along to help empty bins.
// BEHAVIOUR_NONE if there's no room there for one more, or it isn't driven then.
//
//////////////////////////////////////////////////////////////////////////
uint16 CFoundingServices::AddDriver(uint16 uiVehicle, int32 iShift)
{
	const SWorkKind*	psKind;
	SOwnedVehicle*		psVehicle;
	SHomeArea*			psArea;
	STimetableEntry		sHours;
	uint32				uiSpot;
	uint16				uiPost;
	bool				bMate;

	psVehicle = mpcPeople->GetVehicles()->Get(uiVehicle);
	psArea = mpcPeople->GetArea(psVehicle->uiOwner);
	psKind = GetWorkKind(FindDriverKind(psArea->uiKind, psVehicle->uiKind));
	bMate = (psVehicle->uiKind == VK_RubbishTruck) && (iShift == NumWorkShifts(psKind->uiShifts));
	uiSpot = ((iShift < NumWorkShifts(psKind->uiShifts)) || bMate) ? FindDriversSpot(psVehicle->uiOwner) : HOME_SPOTS_NONE;
	if (uiSpot == HOME_SPOTS_NONE)
	{
		return BEHAVIOUR_NONE;
	}
	MakeWorkHours(&sHours, psKind->uiShifts, bMate ? 0 : iShift, HashMix32(mpcPeople->GetSeed() * 167 + uiVehicle));
	uiPost = mpcPeople->GetWork()->AddAt(mpcPeople->GetSpot(uiSpot)->sPlace, &sHours, (uint16)mpcPeople->Random((int16)psKind->uiWageLeast, (int16)psKind->uiWageMost), psKind->uiDress, psKind->uiRank, uiSpot);
	mpcPeople->GetWork()->Get(uiPost)->uiWorkplace = psVehicle->uiOwner;
	mpcPeople->GetWork()->Get(uiPost)->uiTask = (uint8)(bMate ? (uint16)PTA_CollectWith : psKind->uiTask);
	mpcPeople->GetVehicles()->SetPost(uiVehicle, iShift, uiPost);
	return uiPost;
}


//////////////////////////////////////////////////////////////////////////
//
// A van for every so many officers, which two enforcers share by day and by night, at the largest stations first.  Every city that has any
// police has one, if they've a vehicle that nobody drives.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingServices::AddArmoured(void)
{
	CArrayTemplate<uint16>	auiOfficers;		//Of each area.
	SOwnedVehicle*			psVehicle;
	SPost*					psPost;
	uint16*					puiLeft;
	uint16					uiStation;
	uint16					uiNone;
	uint16					ui;
	int32					iOfficers;
	int32					iVans;

	auiOfficers.Init();
	uiNone = 0;
	for (ui = 0; ui < mpcPeople->GetParts()->pcHomes->NumAreas(); ui++)
	{
		auiOfficers.Add(&uiNone);
	}
	iOfficers = 0;
	for (ui = 0; ui < mpcPeople->GetWork()->Num(); ui++)
	{
		psPost = mpcPeople->GetWork()->Get(ui);
		if ((psPost->uiDress == PDR_Police) && (psPost->uiWorkplace != BEHAVIOUR_NONE))
		{
			(*auiOfficers.Get(psPost->uiWorkplace))++;
			iOfficers++;
		}
	}
	for (ui = 0; ui < mpcPeople->GetVehicles()->NumVehicles(); ui++)
	{
		psVehicle = mpcPeople->GetVehicles()->Get(ui);
		iOfficers += ((psVehicle->uiKind == VK_Police) && (psVehicle->uiOwner != BEHAVIOUR_NONE)) ? VEHICLE_SHIFTS : 0;
	}
	iVans = Greater((iOfficers + OFFICERS_A_VAN / 2) / OFFICERS_A_VAN, 1);
	for (uiStation = FindLargestStation(&auiOfficers); (iVans > 0) && (uiStation != BEHAVIOUR_NONE); uiStation = FindLargestStation(&auiOfficers))
	{
		puiLeft = auiOfficers.Get(uiStation);
		if (mpcFounding->GetVehicles()->MakeArmoured(mpcPeople->GetParts()->pcHomes, uiStation))
		{
			iVans--;
			*puiLeft = (uint16)Greater(*puiLeft - OFFICERS_A_VAN, 0);		//Whichever has the most left has the next.
		}
		else
		{
			*puiLeft = 0;
		}
	}
	auiOfficers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The place of work with the most, or BEHAVIOUR_NONE if there's none left.
//
//////////////////////////////////////////////////////////////////////////
uint16 CFoundingServices::FindLargestStation(CArrayTemplate<uint16>* pauiOfficers)
{
	SHomeArea*	psArea;
	uint16		uiBest;
	uint16		uiMost;
	uint16		ui;

	uiBest = BEHAVIOUR_NONE;
	uiMost = 0;
	for (ui = (uint16)mpcPeople->GetParts()->pcHomes->NumDwellings(); ui < mpcPeople->GetParts()->pcHomes->NumAreas(); ui++)
	{
		psArea = mpcPeople->GetArea(ui);
		if ((psArea->uiKind == HK_Police) && (psArea->uiSpots > 0) && (*pauiOfficers->Get(ui) > uiMost) && (FindDriversSpot(ui) != HOME_SPOTS_NONE))
		{
			uiMost = *pauiOfficers->Get(ui);
			uiBest = ui;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody for each vehicle that a shop or a works has, and each of the city's that's looked after by one, from among those who have no
// work yet.  Their ways there are made shorter when the work's shared out.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingServices::AddDrivers(void)
{
	CArrayTemplate<SJobless>	asFree;
	SOwnedVehicle*				psVehicle;
	uint16						ui;

	asFree.Init();
	mpcFounding->GetWork()->FindJobless(&asFree);
	mpcFounding->GetVehicles()->MakeWork(mpcPeople->GetParts()->pcHomes, mpcPeople->GetSeed());
	AddArmoured();
	for (ui = 0; ui < mpcPeople->GetVehicles()->NumVehicles(); ui++)
	{
		if (mpcPeople->GetVehicles()->Get(ui)->uiKind == VK_ArmouredVan)
		{
			AddDriversOf(&asFree, ui);		//Before there's nobody left without work.
		}
	}
	for (ui = 0; ui < mpcPeople->GetVehicles()->NumVehicles(); ui++)
	{
		psVehicle = mpcPeople->GetVehicles()->Get(ui);
		if ((psVehicle->uiKind != VK_ArmouredVan) && (psVehicle->uiOwnerKind != VO_Household) && (psVehicle->uiOwner != BEHAVIOUR_NONE))
		{
			AddDriversOf(&asFree, ui);
		}
	}
	asFree.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's nearest of those who may, for each shift, or one of those who work there already if they're needed.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingServices::AddDriversOf(CArrayTemplate<SJobless>* pasFree, uint16 uiVehicle)
{
	SInt32Vec2	sDoor;
	uint16		uiPost;
	uint16		uiWho;
	size		uiBest;
	int32		iShift;
	int32		iMost;

	sDoor = mpcFounding->GetWork()->GetDoorOf(mpcPeople->GetArea(mpcPeople->GetVehicles()->Get(uiVehicle)->uiOwner)->uiLot);
	for (iShift = 0; iShift < NumWorkShifts(WS_Always); iShift++)
	{
		uiPost = AddDriver(uiVehicle, iShift);
		if (uiPost == BEHAVIOUR_NONE)
		{
			continue;
		}
		iMost = GetRideMost(&mpcPeople->GetWork()->Get(uiPost)->sHours);
		for (uiBest = mpcFounding->GetWork()->FindNearestFree(pasFree, sDoor, iMost); uiBest < pasFree->NumElements(); uiBest = mpcFounding->GetWork()->FindNearestFree(pasFree, sDoor, iMost))
		{
			uiWho = pasFree->Get(uiBest)->uiWho;
			pasFree->RemoveAt(uiBest);
			if (mpcPeople->GetWork()->MayTake(uiWho, uiPost))
			{
				mpcPeople->GetWork()->Give(uiWho, uiPost);
				break;
			}
		}
		if ((mpcPeople->GetWork()->Get(uiPost)->uiWho == BEHAVIOUR_NONE) && (mpcPeople->GetVehicles()->Get(uiVehicle)->uiKind == VK_ArmouredVan))
		{
			mpcPeople->GetWork()->Fill(uiPost);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The city's bus drivers, from among those who still have no work.  Whatever nobody's found for is there for whoever looks for some later.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingServices::AddBusDrivers(void)
{
	CArrayTemplate<SJobless>	asFree;
	CBusShifts					cShifts;
	const SWorkKind*			psKind;
	SBusShift*					psShift;
	uint16						uiPost;
	size						uiBest;
	size						ui;

	if (mpcPeople->GetParts()->pcTraffic == NULL)
	{
		return;
	}
	asFree.Init();
	cShifts.Init();
	FindSteadyJobless(&asFree);
	cShifts.Make(mpcPeople->GetParts(), mpcPeople->NumWhos());
	psKind = GetWorkKind(FindDriverKind(HK_Depot, VK_Bus));
	for (ui = 0; ui < cShifts.NumShifts(); ui++)
	{
		psShift = cShifts.Get(ui);
		uiBest = FindBusDriver(&asFree, &cShifts, ui);
		uiPost = mpcPeople->GetWork()->AddAt(psShift->sChange.sPlace, &psShift->sHours, (uint16)mpcPeople->Random((int16)psKind->uiWageLeast, (int16)psKind->uiWageMost), psKind->uiDress, psKind->uiRank, HOME_SPOTS_NONE);
		mpcPeople->GetWork()->Get(uiPost)->uiWorkplace = POST_NO_WORKPLACE;
		mpcPeople->GetWork()->Get(uiPost)->uiTask = (uint8)psKind->uiTask;
		mpcPeople->GetCrews()->AddDuty(uiPost, psShift->sChange.uiLine, psShift->sChange.uiCall);
		if (uiBest < asFree.NumElements())
		{
			mpcPeople->GetWork()->Give(asFree.Get(uiBest)->uiWho, uiPost);
			asFree.RemoveAt(uiBest);
		}
	}
	cShifts.Kill();
	asFree.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Those who can be out for all of a shift: nobody who has a baby.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingServices::FindSteadyJobless(CArrayTemplate<SJobless>* pasDest)
{
	size	ui;

	mpcFounding->GetWork()->FindJobless(pasDest);
	for (ui = pasDest->NumElements(); ui > 0; ui--)
	{
		if (mpcPeople->HasBaby(pasDest->Get(ui - 1)->uiWho))
		{
			pasDest->RemoveAt(ui - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody to sell tickets, in the booth there, and somebody to mind the platform, at the foot of each platform's stairs and for each shift.  Those of a station's two platforms are off on
// different days, so there's always somebody at a station.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingServices::AddStationStaff(void)
{
	CArrayTemplate<SJobless>	asFree;
	CCityRides*					pcRides;
	SRideStop*					psStop;
	size						ui;
	int32						iShift;
	int32						iDayOff;

	pcRides = (mpcPeople->GetParts()->pcRoutes != NULL) ? mpcPeople->GetParts()->pcRoutes->GetRides() : NULL;
	if (pcRides == NULL)
	{
		return;
	}
	asFree.Init();
	FindSteadyJobless(&asFree);
	for (ui = 0; ui < pcRides->GetStops()->NumStops(); ui++)
	{
		psStop = pcRides->GetStops()->Get(ui);
		for (iShift = 0; (psStop->uiPlatform != 0) && (psStop->uiFeet > 0) && (iShift < STATION_SHIFTS); iShift++)
		{
			iDayOff = psStop->uiStation + (psStop->uiPlatform - 1) * STATION_DAYS_APART;
			AddStationPost(&asFree, PTA_SellTickets, psStop->asFeet[0], iShift, iDayOff);
			AddStationPost(&asFree, PTA_MindPlatform, psStop->asFeet[psStop->uiFeet - 1], iShift, iDayOff);
		}
	}
	asFree.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Of the city's own.  Whoever lives nearest has it, if anybody's near enough.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingServices::AddStationPost(CArrayTemplate<SJobless>* pasFree, uint16 uiTask, SInt32Vec2 sFoot, int32 iShift, int32 iDayOff)
{
	const SWorkKind*	psKind;
	STimetableEntry		sHours;
	uint16				uiPost;
	uint32				uiSpot;
	size				uiBest;

	psKind = GetWorkKind(FindWorkKindOf(uiTask));
	uiSpot = (uiTask == PTA_SellTickets) ? FindBoothBy(sFoot) : HOME_SPOTS_NONE;
	memset(&sHours, 0, sizeof(STimetableEntry));
	sHours.uiFrom = (uint16)((iShift == 0) ? STATION_OPENS : STATION_SHUTS - STATION_SHIFT);
	sHours.uiTo = (uint16)(sHours.uiFrom + STATION_SHIFT);
	sHours.uiDays = (uint8)(DAYS_ALL & ~((1 << (iDayOff % DAYS_IN_WEEK)) | (1 << ((iDayOff + 1) % DAYS_IN_WEEK))));
	sHours.uiChance = TIMETABLE_CERTAIN;
	uiPost = mpcPeople->GetWork()->AddAt((uiSpot != HOME_SPOTS_NONE) ? mpcPeople->GetSpot(uiSpot)->sPlace : GetStreetPlace(sFoot), &sHours, (uint16)mpcPeople->Random((int16)psKind->uiWageLeast, (int16)psKind->uiWageMost), psKind->uiDress, psKind->uiRank, uiSpot);
	mpcPeople->GetWork()->Get(uiPost)->uiWorkplace = POST_NO_WORKPLACE;
	mpcPeople->GetWork()->Get(uiPost)->uiTask = (uint8)uiTask;
	uiBest = FindNearestTo(pasFree, sFoot, WAY_TO_POST_MOST);
	if (uiBest < pasFree->NumElements())
	{
		mpcPeople->GetWork()->Give(pasFree->Get(uiBest)->uiWho, uiPost);
		pasFree->RemoveAt(uiBest);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The place in the ticket booth that's nearest to the foot of a platform's stairs, or HOME_SPOTS_NONE if there's none by it.
//
//////////////////////////////////////////////////////////////////////////
uint32 CFoundingServices::FindBoothBy(SInt32Vec2 sFoot)
{
	uint16	uiOutdoors;
	uint32	uiBest;
	uint32	uiSpot;
	int32	iFar;
	int32	iBest;

	uiBest = HOME_SPOTS_NONE;
	iBest = BOOTH_NEAR + 1;
	uiOutdoors = mpcPeople->GetParts()->pcHomes->GetOutdoors();
	if (uiOutdoors == BEHAVIOUR_NONE)
	{
		return HOME_SPOTS_NONE;
	}
	for (uiSpot = mpcPeople->GetParts()->pcHomes->FindSpot(uiOutdoors, CPA_TicketBooth); uiSpot != HOME_SPOTS_NONE; uiSpot = mpcPeople->GetParts()->pcHomes->FindSpot(uiOutdoors, CPA_TicketBooth, uiSpot))
	{
		iFar = GetCellsApart(GetPlaceCell(mpcPeople->GetSpot(uiSpot)->sPlace), sFoot);
		if (iFar < iBest)
		{
			iBest = iFar;
			uiBest = uiSpot;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever lives nearest to somewhere, fewer than iMost game cells from it, or as many as there are if nobody does.  Those within WAY_TO_POST_MOST can
// walk there at any hour.
//
//////////////////////////////////////////////////////////////////////////
size CFoundingServices::FindNearestTo(CArrayTemplate<SJobless>* pasFree, SInt32Vec2 sCell, int32 iMost)
{
	size	uiBest;
	size	ui;
	int32	iFar;
	int32	iBest;

	uiBest = pasFree->NumElements();
	iBest = iMost;
	for (ui = 0; ui < pasFree->NumElements(); ui++)
	{
		iFar = GetCellsApart(pasFree->Get(ui)->sHome, sCell);
		if (iFar < iBest)
		{
			iBest = iFar;
			uiBest = ui;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever lives nearest to where the shift should begin, or to the next stop along where anybody's near enough to walk there at any hour.  As many as
// there are if there's nobody.
//
//////////////////////////////////////////////////////////////////////////
size CFoundingServices::FindBusDriver(CArrayTemplate<SJobless>* pasFree, CBusShifts* pcShifts, size uiShift)
{
	CArrayTemplate<SBusChange>	asChanges;
	SInt32Vec2					sBegins;
	size						uiChange;
	size						uiBest;

	asChanges.Init();
	pcShifts->FindChanges(uiShift, &asChanges);
	pcShifts->SetChange(uiShift, asChanges.Get(0));
	uiBest = pasFree->NumElements();
	for (uiChange = 0; (uiBest == pasFree->NumElements()) && (uiChange < asChanges.NumElements()); uiChange++)
	{
		sBegins = mpcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(asChanges.Get(uiChange)->sPlace);
		uiBest = FindNearestTo(pasFree, sBegins, WAY_TO_POST_MOST);
		if (uiBest < pasFree->NumElements())
		{
			pcShifts->SetChange(uiShift, asChanges.Get(uiChange));
		}
	}
	asChanges.Kill();
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a taxi waits: by somewhere to park near one of the bars not far from its driver's home, as it's those who go home from
// there that want one, and as far from the others as there is.  False if it can't be driven there from where it's kept.
//
//////////////////////////////////////////////////////////////////////////
bool CFoundingServices::FindTaxiRank(uint16 uiKept, SInt32Vec2 sHome, CArrayTemplate<SInt32Vec2>* pasRanks, SPlace* psDest)
{
	COwnedVehicles*	pcVehicles;
	CDriveWays*		pcWays;
	SHomeArea*		psArea;
	SInt32Vec2		sBar;
	uint16			uiPlace;
	uint16			ui;
	size			uiRank;
	int32			iAway;
	int32			iBest;

	pcVehicles = mpcPeople->GetVehicles();
	pcWays = mpcPeople->GetParts()->pcTraffic->GetTrips()->GetDriveWays();
	iBest = -1;
	for (ui = (uint16)mpcPeople->GetParts()->pcHomes->NumDwellings(); ui < mpcPeople->GetParts()->pcHomes->NumAreas(); ui++)
	{
		psArea = mpcPeople->GetArea(ui);
		if ((psArea->uiArea != HA_Shop) || (psArea->uiSpots == 0) || ((psArea->uiServices & ((1 << SV_Bar) | (1 << SV_Club))) == 0))
		{
			continue;
		}
		sBar = GetPlaceCell(mpcPeople->GetSpot(psArea->uiFirstSpot)->sPlace);
		iAway = RANKS_APART;
		for (uiRank = 0; uiRank < pasRanks->NumElements(); uiRank++)
		{
			iAway = Lesser(iAway, GetCellsApart(*pasRanks->Get(uiRank), sBar));
		}
		uiPlace = ((iAway > iBest) && (GetCellsApart(sHome, sBar) < RANK_FROM_HOME)) ? pcVehicles->FindPlace(sBar, RANK_FAR) : (uint16)BEHAVIOUR_NONE;
		if ((uiPlace != BEHAVIOUR_NONE) && pcWays->IsReached(uiPlace) && (pcWays->GetRoutes()->GetTicks(uiKept, uiPlace) != INT32_MAX) && (pcWays->GetRoutes()->GetTicks(uiPlace, uiKept) != INT32_MAX))
		{
			iBest = iAway;
			*psDest = GetStreetPlace(pcWays->GetFeet()->Get(uiPlace)->sCell);
		}
	}
	return iBest >= 0;
}


//////////////////////////////////////////////////////////////////////////
//
// By the street's telephones, far enough apart that one of them's soon with whoever's hurt.  They're those who live nearest, as whoever lives
// far away would soon lose the post.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingServices::AddMedics(CPeoplePlan* pcPlan)
{
	CArrayTemplate<SJobless>	asFree;
	CArrayTemplate<SInt32Vec2>	asPlaces;
	SInt32Vec2					sCell;
	uint32						uiSpot;
	uint16						uiOutdoors;
	size						ui;
	bool						bNear;

	uiOutdoors = mpcPeople->GetParts()->pcHomes->GetOutdoors();
	if (uiOutdoors == BEHAVIOUR_NONE)
	{
		return;
	}
	asPlaces.Init();
	asFree.Init();
	FindMedics(pcPlan, &asFree);
	for (uiSpot = mpcPeople->GetParts()->pcHomes->FindSpot(uiOutdoors, PAT_Phone); uiSpot != HOME_SPOTS_NONE; uiSpot = mpcPeople->GetParts()->pcHomes->FindSpot(uiOutdoors, PAT_Phone, uiSpot))
	{
		sCell = GetPlaceCell(mpcPeople->GetSpot(uiSpot)->sPlace);
		bNear = false;
		for (ui = 0; ui < asPlaces.NumElements(); ui++)
		{
			bNear = bNear || (GetCellsApart(*asPlaces.Get(ui), sCell) < MEDICS_APART);
		}
		if (!bNear)
		{
			asPlaces.Add(&sCell);
			AddMedicsAt(GetStreetPlace(sCell), &asFree);
		}
	}
	AddNightClinics(&asFree);
	asFree.Kill();
	asPlaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Those who are grown and live here, but not whoever looks after somebody small.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingServices::FindMedics(CPeoplePlan* pcPlan, CArrayTemplate<SJobless>* pasFree)
{
	SPlannedHousehold*	psHousehold;
	SJobless			sFree;
	size				ui;
	uint8				uiMember;
	bool				bYoung;

	for (ui = 0; ui < pcPlan->NumHouseholds(); ui++)
	{
		psHousehold = pcPlan->GetHousehold(ui);
		if (psHousehold->uiDwelling == BEHAVIOUR_NONE)
		{
			break;		//Visitors are the last.
		}
		bYoung = false;
		for (uiMember = 0; uiMember < psHousehold->uiPeople; uiMember++)
		{
			bYoung = bYoung || (mpcPeople->GetCreature((uint16)(psHousehold->uiFirst + uiMember))->uiAge <= CAG_Child);
		}
		for (uiMember = 0; uiMember < psHousehold->uiPeople; uiMember++)
		{
			sFree.uiWho = (uint16)(psHousehold->uiFirst + uiMember);
			sFree.sHome = mpcPeople->GetHomeCell(sFree.uiWho);
			if ((mpcPeople->GetCreature(sFree.uiWho)->uiAge == CAG_Grown) && (mpcPeople->GetGangs()->GetOf(sFree.uiWho) == GANG_NONE) && (!bYoung || (uiMember == 0)))
			{
				pasFree->Add(&sFree);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// By day and by night, with never a gap.  Nobody's there where none lives near enough.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingServices::AddMedicsAt(SPlace sPlace, CArrayTemplate<SJobless>* pasFree)
{
	const SWorkKind*	psKind;
	STimetableEntry		sHours;
	uint16				uiPost;
	int32				iShift;

	psKind = GetWorkKind(FindWorkKind(RK_None, HK_None, PR_MedicBag));
	for (iShift = 0; iShift < NumWorkShifts(psKind->uiShifts); iShift++)
	{
		MakeWorkHours(&sHours, psKind->uiShifts, iShift, HashMix32(mpcPeople->GetSeed() * 269 + (uint32)mpcPeople->GetWork()->Num()));
		uiPost = mpcPeople->GetWork()->AddAt(sPlace, &sHours, (uint16)mpcPeople->Random((int16)psKind->uiWageLeast, (int16)psKind->uiWageMost), psKind->uiDress, psKind->uiRank, HOME_SPOTS_NONE);
		mpcPeople->GetWork()->Get(uiPost)->uiTask = (uint8)psKind->uiTask;
		GiveToNearest(uiPost, pasFree);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// To whoever lives nearest of those, who isn't among them then.  To nobody if they all live too far away.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingServices::GiveToNearest(uint16 uiPost, CArrayTemplate<SJobless>* pasFree)
{
	size	uiBest;

	uiBest = FindNearestTo(pasFree, GetPlaceCell(mpcPeople->GetWork()->Get(uiPost)->sPlace), MEDIC_FROM_HOME);
	if (uiBest < pasFree->NumElements())
	{
		mpcPeople->GetWork()->Give(pasFree->Get(uiBest)->uiWho, uiPost);
		pasFree->RemoveAt(uiBest);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The clinic that's nearest to each slum has somebody there at night too, whom the city pays.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingServices::AddNightClinics(CArrayTemplate<SJobless>* pasFree)
{
	CArrayTemplate<uint16>	auiOpen;
	SLayoutBlock*			psBlock;
	uint16					uiClinic;
	size					ui;

	auiOpen.Init();
	for (ui = 0; ui < mpcPeople->GetParts()->pcCity->GetLayout()->GetBlocks()->NumElements(); ui++)
	{
		psBlock = mpcPeople->GetParts()->pcCity->GetLayout()->GetBlocks()->Get(ui);
		uiClinic = (psBlock->eDistrict == CD_Slum) ? FindClinicNear(SInt32Vec2((psBlock->cRect.GetLeft() + psBlock->cRect.GetRight()) / 2, (psBlock->cRect.GetTop() + psBlock->cRect.GetBottom()) / 2)) : (uint16)BEHAVIOUR_NONE;
		if ((uiClinic != BEHAVIOUR_NONE) && !auiOpen.Contains(&uiClinic))
		{
			auiOpen.Add(&uiClinic);
			AddNightMedics(uiClinic, pasFree);
		}
	}
	auiOpen.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where a clinic's medic works.  HOME_SPOTS_NONE if it's no clinic, or has no room for one.
//
//////////////////////////////////////////////////////////////////////////
uint32 CFoundingServices::FindMedicsChair(uint16 uiClinic)
{
	SHomeArea*	psArea;
	uint32		uiSpot;
	uint8		uiKind;

	psArea = mpcPeople->GetArea(uiClinic);
	for (uiSpot = psArea->uiFirstSpot; (psArea->uiArea == HA_Shop) && (uiSpot < psArea->uiFirstSpot + psArea->uiSpots); uiSpot++)
	{
		uiKind = mpcPeople->GetParts()->pcHomes->GetWorkKindOf(uiSpot);
		if ((uiKind != WORK_KIND_NONE) && (GetWorkKind(uiKind)->uiOpens == SV_Clinic))
		{
			return uiSpot;
		}
	}
	return HOME_SPOTS_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// BEHAVIOUR_NONE if there's none near enough.
//
//////////////////////////////////////////////////////////////////////////
uint16 CFoundingServices::FindClinicNear(SInt32Vec2 sMiddle)
{
	uint32	uiSpot;
	uint16	uiBest;
	uint16	ui;
	int32	iNearest;
	int32	iFar;

	uiBest = BEHAVIOUR_NONE;
	iNearest = CLINIC_FROM_SLUM;
	for (ui = (uint16)mpcPeople->GetParts()->pcHomes->NumDwellings(); ui < mpcPeople->GetParts()->pcHomes->NumAreas(); ui++)
	{
		uiSpot = FindMedicsChair(ui);
		if (uiSpot == HOME_SPOTS_NONE)
		{
			continue;
		}
		iFar = GetCellsApart(GetPlaceCell(mpcPeople->GetSpot(uiSpot)->sPlace), sMiddle);
		if (iFar < iNearest)
		{
			iNearest = iFar;
			uiBest = ui;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// At the same chair as whoever's there by day.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingServices::AddNightMedics(uint16 uiClinic, CArrayTemplate<SJobless>* pasFree)
{
	const SWorkKind*	psKind;
	STimetableEntry		sHours;
	uint32				uiSpot;
	uint16				uiPost;
	int32				iShift;

	uiSpot = FindMedicsChair(uiClinic);
	psKind = GetWorkKind(mpcPeople->GetParts()->pcHomes->GetWorkKindOf(uiSpot));
	for (iShift = 0; iShift < NumWorkShifts(WS_Night); iShift++)
	{
		MakeWorkHours(&sHours, WS_Night, iShift, 0);
		uiPost = mpcPeople->GetWork()->AddAt(mpcPeople->GetSpot(uiSpot)->sPlace, &sHours, (uint16)mpcPeople->Random((int16)psKind->uiWageLeast, (int16)psKind->uiWageMost), psKind->uiDress, psKind->uiRank, uiSpot);
		mpcPeople->GetWork()->Get(uiPost)->uiWorkplace = uiClinic;
		mpcPeople->GetWork()->Get(uiPost)->uiTask = (uint8)psKind->uiTask;
		GiveToNearest(uiPost, pasFree);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where its driver stands by it: not where another's does, if there's room beside them.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CFoundingServices::FindRankSpot(SInt32Vec2 sFoot, CArrayTemplate<SInt32Vec2>* pasRanks)
{
	SInt32Vec2	sCell;
	int32		iFar;
	bool		bTaken;
	size		ui;

	for (iFar = 0; iFar <= RANK_BESIDE; iFar++)
	{
		for (sCell.y = sFoot.y - iFar; sCell.y <= sFoot.y + iFar; sCell.y++)
		{
			for (sCell.x = sFoot.x - iFar; sCell.x <= sFoot.x + iFar; sCell.x++)
			{
				bTaken = !mpcPeople->GetParts()->pcPaths->IsWalkable(sCell.x, sCell.y) || !mpcPeople->GetParts()->pcPaths->GetMeasures()->IsWithin(sFoot, sCell, 2 * RANK_BESIDE);
				for (ui = 0; (ui < pasRanks->NumElements()) && !bTaken; ui++)
				{
					bTaken = (pasRanks->Get(ui)->x == sCell.x) && (pasRanks->Get(ui)->y == sCell.y);
				}
				if (!bTaken)
				{
					return sCell;
				}
			}
		}
	}
	return sFoot;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CFoundingServices::CountPlantsBy(SInt32Vec2 sCell)
{
	CCityHomes*	pcHomes;
	uint32		uiSpot;
	int32		iPlants;

	pcHomes = mpcPeople->GetParts()->pcHomes;
	iPlants = 0;
	for (uiSpot = pcHomes->FindTaskSpot(pcHomes->GetOutdoors(), PTA_Garden); uiSpot != HOME_SPOTS_NONE; uiSpot = pcHomes->FindTaskSpot(pcHomes->GetOutdoors(), PTA_Garden, uiSpot))
	{
		iPlants += ((GetPlaceStorey(mpcPeople->GetSpot(uiSpot)->sPlace) == 0) && (GetCellsApart(GetPlaceCell(mpcPeople->GetSpot(uiSpot)->sPlace), sCell) <= KEEPER_ROUND)) ? 1 : 0;		//A roof's garden is for those who live under it.
	}
	return iPlants;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody without work who lives near enough sees to the flowers of each park, and of anywhere else that has as many.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingServices::AddParkKeepers(void)
{
	CArrayTemplate<SJobless>	asFree;
	CArrayTemplate<SInt32Vec2>	asPlaces;
	CCityHomes*					pcHomes;
	const SWorkKind*			psKind;
	STimetableEntry				sHours;
	SInt32Vec2					sCell;
	uint32						uiSpot;
	uint16						uiPost;
	size						uiBest;
	size						ui;
	bool						bNear;

	pcHomes = mpcPeople->GetParts()->pcHomes;
	if (pcHomes->GetOutdoors() == BEHAVIOUR_NONE)
	{
		return;
	}
	psKind = GetWorkKind(FindWorkKindOf(PTA_KeepPark));
	asPlaces.Init();
	asFree.Init();
	FindSteadyJobless(&asFree);
	for (uiSpot = pcHomes->FindTaskSpot(pcHomes->GetOutdoors(), PTA_Garden); uiSpot != HOME_SPOTS_NONE; uiSpot = pcHomes->FindTaskSpot(pcHomes->GetOutdoors(), PTA_Garden, uiSpot))
	{
		sCell = GetPlaceCell(mpcPeople->GetSpot(uiSpot)->sPlace);
		bNear = GetPlaceStorey(mpcPeople->GetSpot(uiSpot)->sPlace) > 0;		//Nobody keeps a roof's garden but those who live under it.
		for (ui = 0; ui < asPlaces.NumElements(); ui++)
		{
			bNear = bNear || (GetCellsApart(*asPlaces.Get(ui), sCell) < KEEPERS_APART);
		}
		uiBest = bNear ? asFree.NumElements() : FindNearestTo(&asFree, sCell, KEEPER_FROM_HOME);
		if ((uiBest == asFree.NumElements()) || (CountPlantsBy(sCell) < KEEPER_PLANTS))
		{
			continue;
		}
		asPlaces.Add(&sCell);
		MakeWorkHours(&sHours, psKind->uiShifts, 0, HashMix32(mpcPeople->GetSeed() * 277 + uiSpot));
		uiPost = mpcPeople->GetWork()->AddAt(mpcPeople->GetSpot(uiSpot)->sPlace, &sHours, (uint16)mpcPeople->Random((int16)psKind->uiWageLeast, (int16)psKind->uiWageMost), psKind->uiDress, psKind->uiRank, HOME_SPOTS_NONE);
		mpcPeople->GetWork()->Get(uiPost)->uiTask = (uint8)psKind->uiTask;
		mpcPeople->GetWork()->Give(asFree.Get(uiBest)->uiWho, uiPost);
		asFree.RemoveAt(uiBest);
	}
	asFree.Kill();
	asPlaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Some of those who still have no work drive a taxi, which they keep by their home.  They're out from the afternoon until the bars shut.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingServices::AddTaxis(void)
{
	CArrayTemplate<SJobless>	asFree;
	CArrayTemplate<SInt32Vec2>	asRanks;
	const SWorkKind*			psKind;
	STimetableEntry				sHours;
	SPlace						sRank;
	SInt32Vec2					sCell;
	uint16						uiHousehold;
	uint16						uiKept;
	uint16						uiVehicle;
	uint16						uiPost;
	size						uiWanted;
	size						uiAt;

	if ((mpcPeople->GetParts()->pcTraffic == NULL) || (mpcPeople->GetParts()->pcTraffic->GetTrips()->Num() == 0) || (mpcPeople->GetParts()->pcHomes->NumAreas() == mpcPeople->GetParts()->pcHomes->NumDwellings()))
	{
		return;
	}
	psKind = GetWorkKind(FindDriverKind(HK_None, VK_Car));
	asRanks.Init();
	asFree.Init();
	mpcFounding->GetWork()->FindJobless(&asFree);
	for (uiWanted = mpcPeople->NumWhos() / PEOPLE_TO_A_TAXI; (uiWanted > 0) && (asFree.NumElements() > 0); )
	{
		uiAt = HashMix32(mpcPeople->GetSeed() * 233 + (uint32)asFree.NumElements()) % asFree.NumElements();
		uiHousehold = mpcPeople->GetPerson(asFree.Get(uiAt)->uiWho)->uiHousehold;
		uiKept = ((uiHousehold != BEHAVIOUR_NONE) && (mpcPeople->GetVehicles()->GetOf(uiHousehold) == BEHAVIOUR_NONE)) ? mpcPeople->GetVehicles()->FindPlace(asFree.Get(uiAt)->sHome, TAXI_KEPT_FAR) : (uint16)BEHAVIOUR_NONE;
		if ((uiKept != BEHAVIOUR_NONE) && FindTaxiRank(uiKept, asFree.Get(uiAt)->sHome, &asRanks, &sRank))
		{
			uiVehicle = mpcFounding->GetVehicles()->AddTaxi(uiKept, uiHousehold);
			sCell = FindRankSpot(GetPlaceCell(sRank), &asRanks);
			sRank = GetStreetPlace(sCell);
			asRanks.Add(&sCell);
			MakeWorkHours(&sHours, psKind->uiShifts, 0, HashMix32(mpcPeople->GetSeed() * 241 + uiVehicle));
			uiPost = mpcPeople->GetWork()->AddAt(sRank, &sHours, (uint16)mpcPeople->Random((int16)psKind->uiWageLeast, (int16)psKind->uiWageMost), psKind->uiDress, psKind->uiRank, HOME_SPOTS_NONE);
			mpcPeople->GetWork()->Get(uiPost)->uiTask = (uint8)psKind->uiTask;
			mpcPeople->GetVehicles()->SetPost(uiVehicle, 0, uiPost);
			mpcPeople->GetWork()->Give(asFree.Get(uiAt)->uiWho, uiPost);
			uiWanted--;
		}
		asFree.RemoveAt(uiAt);
	}
	asFree.Kill();
	asRanks.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A post at each of the city's nurseries' cots, that no baby has yet.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingServices::AddCots(void)
{
	STimetableEntry	sHours;
	uint32			uiSpot;
	size			ui;

	sHours = gsChildSchool;
	sHours.uiDays = 0;
	for (ui = mpcPeople->GetParts()->pcHomes->NumDwellings(); ui < mpcPeople->GetParts()->pcHomes->NumAreas(); ui++)
	{
		if (mpcPeople->GetArea(ui)->uiKind != HK_School)
		{
			continue;
		}
		uiSpot = mpcPeople->GetParts()->pcHomes->FindSpot((uint16)ui, CPA_NurseryCot);
		for (; uiSpot != HOME_SPOTS_NONE; uiSpot = mpcPeople->GetParts()->pcHomes->FindSpot((uint16)ui, CPA_NurseryCot, uiSpot))
		{
			mpcPeople->GetWork()->AddAt(mpcPeople->GetSpot(uiSpot)->sPlace, &sHours, 0, PDR_Home, 0, uiSpot);
		}
	}
}

