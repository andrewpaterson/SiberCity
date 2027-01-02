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
#include "Carriers.h"
#include "CityBehaviour.h"
#include "CityDrives.h"
#include "VehicleColours.h"
#include "CityTraffic.h"
#include "DriveWays.h"
#include "Loads.h"
#include "OwnedVehicles.h"
#include "ParkingPlaces.h"
#include "SavedItems.h"


#define DRIVE_NEAR			40			//Game cells.  Nobody drives less far, but to take it home.
#define DRIVE_THERE			20			//From where it stands, that it's there already.
#define DRIVE_JOIN_FAR		80			//From whoever would come along to where it stands.
#define DRIVE_PARK_FAR		40			//From where they're going, that it's parked,
#define DRIVE_PARK_WORK		70			//by whoever drives for a living or drives others to work,
#define DRIVE_HALT_FAR		40			//or that it stops in the road for a moment,
#define DRIVE_HALT_WALK		60			//and on foot from there,
#define DRIVE_HALT_SOONER	8			//if it's so much less to walk, for a van or a truck, than from anywhere it could be parked,
#define DRIVE_HALT_BY		12			//but sooner where it's no further than this on foot, which is on the same side of the street,
#define DRIVE_PARK_HELD		160			//and by an officer who brings somebody in, as they'd walk all the way otherwise.
#define DRIVE_LOOK_FAR		60			//From where they're going, that whoever drives a car looks for a better place than the one that's kept for it,
#define DRIVE_LOOK_TICKS	60			//every so often,
#define DRIVE_LOOK_SAVES	6			//if it's at least so much less to walk,
#define DRIVE_LOOK_WALK		120			//or than this, if the other's farther than that.
#define DRIVE_WALKS			15			//How far that is, usually.
#define DRIVE_TICKS_ANY		1300		//As a trip usually takes, however far it is,
#define DRIVE_TICKS_CELL	6			//and for each game cell.
#define DRIVE_HOME_SPARE	1500		//Ticks later that they'll be home, to have it by them there.
#define DRIVE_HOME_NEARER	40			//Game cells, for that.
#define DRIVE_BASE			15			//From where it belongs, that they're going there.
#define DRIVE_OWN_PLACE		30			//And whoever has brought somebody there leaves it in its own place, if that's no farther than this.
#define DRIVE_HELP_FAR		36			//From whoever's ill, that an ambulance is parked at most.
#define DRIVE_HELP_WALKS	4			//Times that an ambulance's walk counts, against the drive: there and back, and slower with the stretcher.
#define DRIVE_HELP_PARKS	4			//Game cells farther on foot that it's parked at a kerb sooner than it stops in the road.
#define DRIVE_HELD_LONGER	150			//Out of 100 of how long whoever's held would walk, that they're still driven in.
#define DRIVE_WITH_CHILD	200			//Out of 100 of how long it takes any other way, that it counts as with a small child.
#define DRIVE_WITH_OTHERS	200			//And with those they drive to work or home.
#define DRIVE_FOR_WORK		(1 << 24)	//Ticks: longer than any drive.
#define DRIVE_WAIT_MOST		400			//Ticks for those who are coming along,
#define DRIVE_WAIT_CHILD	900			//for a small child, who may have to get dressed first,
#define DRIVE_WAIT_OTHERS	1800		//for whoever they drive to work, who may live some way off, or the second one on a rubbish truck,
#define DRIVE_STAND_TICKS	16			//That something may be in the road without the traffic knowing of it.
#define DRIVE_GIVE_UP		1200		//and for there to be room on the roads.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityDrives::Init(void)
{
	mpcPeople = NULL;
	mpcVehicles = NULL;
	mpcTraffic = NULL;
	mpcWays = NULL;
	masDrives.Init();
	mauiTaken.Init();
	mcDoors.Init();
	mbAllowed = true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityDrives::Kill(void)
{
	mcDoors.Kill();
	mauiTaken.Kill();
	masDrives.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityDrives::Write(CFileWriter* pcFile)
{
	ReturnOnFalse(pcFile->WriteBool(mbAllowed));
	ReturnOnFalse(WriteItems(pcFile, &masDrives));
	ReturnOnFalse(WriteItems(pcFile, &mauiTaken));
	return mcDoors.Write(pcFile);
}
bool CCityDrives::Read(CFileReader* pcFile)
{
	ReturnOnFalse(pcFile->ReadBool(&mbAllowed));
	ReturnOnFalse(ReadItems(pcFile, &masDrives, mpcVehicles->NumVehicles()));
	ReturnOnFalse(ReadItems(pcFile, &mauiTaken, masDrives.NumElements()));
	return mcDoors.Read(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody has taken anything yet.  All of them outlive it, and pcTraffic may be NULL.
//
//////////////////////////////////////////////////////////////////////////
void CCityDrives::Make(CCityBehaviour* pcPeople, COwnedVehicles* pcVehicles, CCityTraffic* pcTraffic)
{
	Kill();
	Init();
	mpcPeople = pcPeople;
	mpcVehicles = pcVehicles;
	mpcTraffic = ((pcTraffic != NULL) && (pcTraffic->GetTrips()->Num() > 0)) ? pcTraffic : NULL;
	mpcWays = (mpcTraffic != NULL) ? mpcTraffic->GetTrips()->GetDriveWays() : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
CDriveWays* CCityDrives::GetWays(void) { return mpcWays; }
CVehicleDoors* CCityDrives::GetDoors(void) { return &mcDoors; }
int32 CCityDrives::GetSeats(uint16 uiVehicle) { return GetVehicleSeats(mpcVehicles->Get(uiVehicle)->uiKind); }
bool CCityDrives::HasRoom(uint16 uiVehicle) { return GetDrive(uiVehicle)->uiRiders + CountBeside(uiVehicle) < GetSeats(uiVehicle); }
bool CCityDrives::HasDoors(uint16 uiVehicle) { return !GetCarrier(mpcVehicles->Get(uiVehicle)->uiKind)->bOpen; }		//They only get on a scooter.
void CCityDrives::SetAllowed(bool bAllowed) { mbAllowed = bAllowed; }		//Those that are taken already go on.
size CCityDrives::NumTaken(void) const { return mauiTaken.NumElements(); }
SCityDrive* CCityDrives::GetTaken(size ui) { return masDrives.Get(*mauiTaken.Get(ui)); }
uint16 CCityDrives::GetTakenVehicle(size ui) { return *mauiTaken.Get(ui); }
SCityDrive* CCityDrives::GetDrive(uint16 uiVehicle) { return masDrives.Get(uiVehicle); }
uint8 CCityDrives::GetState(uint16 uiVehicle) { return (uiVehicle < masDrives.NumElements()) ? GetDrive(uiVehicle)->uiState : (uint8)DR_None; }
bool CCityDrives::IsThere(uint16 uiVehicle) { return GetState(uiVehicle) == DR_There; }
bool CCityDrives::IsUnderWay(uint16 uiVehicle) { return GetState(uiVehicle) >= DR_Driving; }


//////////////////////////////////////////////////////////////////////////
//
// How many come along at the side of one of its riders without being one: they get in when that one does.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityDrives::CountBeside(uint16 uiVehicle)
{
	CWalkerCompany*	pcCompany;
	uint16			uiWho;
	int32			iBeside;
	size			ui;

	iBeside = 0;
	pcCompany = mpcPeople->GetWalkers()->GetCompany();
	for (ui = 0; ui < pcCompany->NumAtSides(); ui++)
	{
		uiWho = pcCompany->GetAtSide(ui);
		iBeside += (pcCompany->IsBeside(uiWho) && IsRider(uiVehicle, mpcPeople->GetWalkers()->Get(uiWho)->uiBeside) && !IsRider(uiVehicle, uiWho)) ? 1 : 0;
	}
	return iBeside;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether whoever's at the side of somebody who's getting into something would be one too many in it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityDrives::IsLeftOut(uint16 uiWho)
{
	SCityWalker*	psWith;
	uint16			uiVehicle;

	psWith = mpcPeople->GetWalkers()->Get(mpcPeople->GetWalkers()->Get(uiWho)->uiBeside);
	if ((psWith->uiLeg != WK_ToVehicle) && (psWith->uiLeg != WK_GettingIn))
	{
		return false;
	}
	uiVehicle = psWith->GetLeg()->uiLine;
	return !IsRider(uiVehicle, uiWho) && (GetState(uiVehicle) != DR_None) && (GetDrive(uiVehicle)->uiRiders + CountBeside(uiVehicle) > GetSeats(uiVehicle));
}


//////////////////////////////////////////////////////////////////////////
//
// What they've stolen, what they're to be driven in, what their work has for them to drive, the car of whoever drives them to work, or one of their
// household's.  Whoever's held only goes in what they're put in, and officers after somebody only in a car of theirs.  BEHAVIOUR_NONE if there's none, and iOne is under HOUSEHOLD_VEHICLES.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityDrives::GetTheirs(uint16 uiWho, int32 iOne, SInt32Vec2 sTo)
{
	uint16	uiVehicle;

	uiVehicle = mpcPeople->GetStolenCars()->GetCarTakenBy(uiWho);
	uiVehicle = (uiVehicle != BEHAVIOUR_NONE) ? uiVehicle : mpcPeople->GetGivenLifts()->GetLiftVehicle(uiWho);
	uiVehicle = (uiVehicle != BEHAVIOUR_NONE) ? uiVehicle : mpcPeople->GetRounds()->GetVehicle(uiWho);
	if ((uiVehicle != BEHAVIOUR_NONE) || (mpcPeople->GetTaskOf(uiWho) == PTA_BeHeld) || mpcPeople->GetCases()->IsSent(uiWho))
	{
		return (iOne == 0) ? uiVehicle : (uint16)BEHAVIOUR_NONE;
	}
	uiVehicle = (iOne == 0) ? mpcPeople->GetPools()->GetCarFor(uiWho) : (uint16)BEHAVIOUR_NONE;
	return (uiVehicle != BEHAVIOUR_NONE) ? uiVehicle : GetHouseholds(uiWho, iOne, sTo);
}


//////////////////////////////////////////////////////////////////////////
//
// Their household's car or its scooter, unless it's stolen.  Whoever's selling one only goes in that, and only to where they'll sell it.  Whoever's buying one or
// fetching theirs goes there without, or there'd be two to bring home.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityDrives::GetHouseholds(uint16 uiWho, int32 iOne, SInt32Vec2 sTo)
{
	uint16	uiHousehold;
	uint16	uiVehicle;
	uint16	uiTask;

	uiHousehold = mpcPeople->GetPerson(uiWho)->uiHousehold;
	uiVehicle = mpcVehicles->GetOneOf(uiHousehold, iOne);
	uiTask = mpcPeople->GetTaskOf(uiWho);
	if (uiVehicle == BEHAVIOUR_NONE)
	{
		return BEHAVIOUR_NONE;
	}
	if (((uiTask == PTA_SellCar) && ((uiVehicle != mpcPeople->GetCars()->GetToSell(uiHousehold)) || !mpcPeople->GetCars()->IsToDealer(uiWho, sTo))) || ((uiTask == PTA_BuyCar) && (mpcVehicles->GetSales()->GetDealerAt(mpcVehicles->Get(uiVehicle)->uiPlace) == BEHAVIOUR_NONE)) || ((uiTask == PTA_FetchCar) && mpcPeople->IsCarToFetch(uiHousehold)))
	{
		return BEHAVIOUR_NONE;
	}
	return ((uiVehicle != BEHAVIOUR_NONE) && !mpcPeople->GetGivenLifts()->IsTaxiInUse(uiVehicle, uiWho) && (mpcPeople->GetStolenCars()->FindCar(uiVehicle) == NULL)) ? uiVehicle : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's their work's or they're selling or have just bought it, and they don't leave it behind and go any other way.  And where it belongs: the
// street door of where its driver works, or of their home, as for whoever has stolen it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityDrives::IsForWork(uint16 uiVehicle, uint16 uiWho) { return (mpcPeople->GetRounds()->GetVehicle(uiWho) == uiVehicle) || IsCarTask(mpcPeople->GetTaskOf(uiWho)) || (mpcPeople->GetTaskOf(uiWho) == PTA_FetchCar) || (mpcPeople->GetStolenCars()->GetCarTakenBy(uiWho) == uiVehicle); }
SInt32Vec2 CCityDrives::GetBase(uint16 uiVehicle, uint16 uiWho)
{
	uint16	uiPost;

	uiPost = mpcPeople->GetPerson(uiWho)->uiPost;
	if ((mpcVehicles->Get(uiVehicle)->uiOwnerKind == VO_Household) || (uiPost == BEHAVIOUR_NONE) || (mpcPeople->GetStolenCars()->GetCarTakenBy(uiWho) == uiVehicle))
	{
		return mpcPeople->GetHomeCell(uiWho);
	}
	return mpcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(mpcPeople->GetWork()->Get(uiPost)->sPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they're out driving for a living or are the police on their way to somebody, and drive however much of a hurry they're in.
//
//////////////////////////////////////////////////////////////////////////
bool CCityDrives::IsAtWheel(uint16 uiWho) { return IsDriverTask(mpcPeople->GetTaskOf(uiWho)) || mpcPeople->GetCases()->IsSent(uiWho); }


//////////////////////////////////////////////////////////////////////////
//
// Grown-ups who are well, and aren't after somebody or walking the beat, if their work has nothing for them to drive on it.  Teenagers
// only drive scooters.
//
//////////////////////////////////////////////////////////////////////////
bool CCityDrives::MayDrive(uint16 uiWho, uint16 uiVehicle)
{
	SCreature*	psCreature;

	psCreature = mpcPeople->GetCreature(uiWho);
	return mbAllowed && ((mpcVehicles->Get(uiVehicle)->uiKind != VK_RubbishTruck) || !mpcPeople->GetRounds()->IsMate(uiWho)) && (psCreature->uiAge >= ((mpcVehicles->Get(uiVehicle)->uiKind == VK_Scooter) ? CAG_Teen : CAG_Grown)) && (psCreature->uiUnwell == 0) && ((!mpcPeople->IsOnBeat(uiWho) && !mpcPeople->GetCases()->IsSent(uiWho)) || (mpcPeople->GetRounds()->GetVehicle(uiWho) != BEHAVIOUR_NONE));
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody goes by scooter with a baby in their arms.
//
//////////////////////////////////////////////////////////////////////////
bool CCityDrives::MayRide(uint16 uiWho, uint16 uiVehicle) { return (mpcVehicles->Get(uiVehicle)->uiKind != VK_Scooter) || (mpcPeople->GetTended(uiWho) == BEHAVIOUR_NONE); }


//////////////////////////////////////////////////////////////////////////
//
// Whether they're of a crew that has a car to get away in.
//
//////////////////////////////////////////////////////////////////////////
bool CCityDrives::HasGetaway(uint16 uiWho) { return (mpcPeople->GetStolenCars()->GetCarTakenBy(uiWho) != BEHAVIOUR_NONE) || ((mpcPeople->GetTaskOf(uiWho) == PTA_Job) && (mpcPeople->GetGivenLifts()->GetLiftVehicle(uiWho) != BEHAVIOUR_NONE)); }


//////////////////////////////////////////////////////////////////////////
//
// Officers after somebody only drive if they're there sooner, or it doesn't take much longer with whoever they've caught.  An enforcer comes in the
// van however long it takes.
//
//////////////////////////////////////////////////////////////////////////
bool CCityDrives::IsLeftIfSlower(uint16 uiWho) { return mpcPeople->GetCases()->IsSent(uiWho) && (mpcPeople->GetTaskOf(uiWho) != PTA_Enforce); }


//////////////////////////////////////////////////////////////////////////
//
// How many ticks going any other way counts as, to whoever has a car of their own: having paid for it they'd sooner sit in it than walk or stand
// in a bus, even if it takes longer.  A taxi is for work, and a scooter is no such comfort.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityDrives::GetLiked(uint16 uiVehicle, int32 iOtherwise)
{
	SOwnedVehicle*	psVehicle;

	psVehicle = mpcVehicles->Get(uiVehicle);
	return ((psVehicle->uiOwnerKind == VO_Household) && (psVehicle->uiKind != VK_Scooter) && !mpcVehicles->IsTaxi(psVehicle)) ? DRIVE_LIKED(iOtherwise) : iOtherwise;
}


//////////////////////////////////////////////////////////////////////////
//
// The same with all that there is to it besides, for somebody who has something to drive.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityDrives::GetWorth(uint16 uiWho, uint16 uiVehicle, int32 iOtherwise, int32 iSpare)
{
	if (IsLeftIfSlower(uiWho))
	{
		return iOtherwise * (mpcPeople->IsHurryingTo(uiWho) ? URGENT_PACE / RUN_FASTER : DRIVE_HELD_LONGER) / 100;
	}
	iOtherwise = GetLiked(uiVehicle, iOtherwise);
	iOtherwise = mpcPeople->GetChildren()->HasToBring(uiWho) ? iOtherwise * DRIVE_WITH_CHILD / 100 : iOtherwise;
	iOtherwise = mpcPeople->GetPools()->IsForOthers(uiWho, uiVehicle) ? iOtherwise * DRIVE_WITH_OTHERS / 100 : iOtherwise;
	return iOtherwise + (IsForWork(uiVehicle, uiWho) ? DRIVE_FOR_WORK : iSpare);
}


//////////////////////////////////////////////////////////////////////////
//
// About how many ticks it takes them from one game cell of the streets to another, that it takes iOtherwise of any other way: in what's
// theirs to drive with the walks to it and from it, if they can have it and would sooner.  It only reads, and any of the city's threads
// may ask.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityDrives::Reckon(uint16 uiWho, SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iOtherwise)
{
	uint16	uiVehicle;
	int32	iLiked;
	int32	iTicks;
	int32	i;

	iTicks = iOtherwise;
	for (i = 0; (i < HOUSEHOLD_VEHICLES) && (mpcTraffic != NULL) && (iTicks == iOtherwise); i++)
	{
		uiVehicle = GetTheirs(uiWho, i, sTo);
		iLiked = (uiVehicle != BEHAVIOUR_NONE) ? GetLiked(uiVehicle, iOtherwise) : iOtherwise;
		iTicks = ReckonIn(uiWho, uiVehicle, sFrom, sTo, iLiked);
		iTicks = (iTicks != iLiked) ? iTicks : iOtherwise;
	}
	return iTicks;
}


//////////////////////////////////////////////////////////////////////////
//
// The same in one of them, that may be BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityDrives::ReckonIn(uint16 uiWho, uint16 uiVehicle, SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iOtherwise)
{
	SDriveFoot*	psFoot;
	uint16		uiPlace;
	int32		iWalk;
	int32		iSit;

	if ((uiVehicle == BEHAVIOUR_NONE) || (GetState(uiVehicle) != DR_None))
	{
		return iOtherwise;
	}
	uiPlace = mpcVehicles->Get(uiVehicle)->uiPlace;
	if (!mpcWays->IsReached(uiPlace) || !MayDrive(uiWho, uiVehicle))
	{
		return iOtherwise;
	}
	psFoot = mpcWays->GetFeet()->Get(uiPlace);
	if ((!IsForWork(uiVehicle, uiWho) || IsLeftIfSlower(uiWho)) && !mpcWays->GetFeet()->IsWalkShort(uiPlace, sFrom))
	{
		return iOtherwise;
	}
	if ((GetCellsApart(psFoot->sCell, sTo) < DRIVE_THERE) && !IsCarTask(mpcPeople->GetTaskOf(uiWho)))
	{
		return iOtherwise;
	}
	iWalk = (GetCellsApart(sFrom, psFoot->sCell) + psFoot->iTurns + DRIVE_WALKS) * WALK_CELL_TICKS;
	iSit = DRIVE_TICKS_ANY + GetCellsApart(psFoot->sCell, sTo) * DRIVE_TICKS_CELL;
	return ((iWalk + DRIVE_AS_WALKED(iSit) < iOtherwise) || (IsForWork(uiVehicle, uiWho) && !IsLeftIfSlower(uiWho))) ? iWalk + iSit : iOtherwise;
}


//////////////////////////////////////////////////////////////////////////
//
// The same in a vehicle that has its lights on, for a driver who runs to it.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityDrives::ReckonCall(uint16 uiVehicle, SInt32Vec2 sFrom, SInt32Vec2 sTo)
{
	SDriveFoot*	psFoot;
	uint16		uiPlace;

	uiPlace = mpcVehicles->Get(uiVehicle)->uiPlace;
	if ((mpcTraffic == NULL) || (GetState(uiVehicle) != DR_None) || !mpcWays->IsReached(uiPlace) || !mpcWays->GetFeet()->IsWalkShort(uiPlace, sFrom))
	{
		return INT32_MAX;
	}
	psFoot = mpcWays->GetFeet()->Get(uiPlace);
	return (GetCellsApart(sFrom, psFoot->sCell) + psFoot->iTurns + DRIVE_WALKS) * WALK_CELL_TICKS / RUN_FASTER + (DRIVE_TICKS_ANY + GetCellsApart(psFoot->sCell, sTo) * DRIVE_TICKS_CELL) * 100 / URGENT_PACE;
}


//////////////////////////////////////////////////////////////////////////
//
// How many ticks longer than any other way they'd take for its sake: it isn't left standing far from where it belongs.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityDrives::GetSpare(uint16 uiWho, uint16 uiVehicle, SInt32Vec2 sTo)
{
	SParkingPlace*	psPlace;
	SInt32Vec2		sBase;

	sBase = GetBase(uiVehicle, uiWho);
	psPlace = mpcVehicles->GetPlace(mpcVehicles->Get(uiVehicle)->uiPlace);
	return ((GetCellsApart(sBase, sTo) <= DRIVE_BASE) && (GetCellsApart(sBase, SInt32Vec2(psPlace->uiX, psPlace->uiY)) > DRIVE_PARK_FAR + DRIVE_HOME_NEARER)) ? DRIVE_HOME_SPARE : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// One more who's going the same way as whoever has taken it already, or whom they're to drive, if there's a seat and it hasn't gone.
//
//////////////////////////////////////////////////////////////////////////
bool CCityDrives::Join(uint16 uiVehicle, uint16 uiWho, SInt32Vec2 sFrom, SInt32Vec2 sTo)
{
	SCityDrive*	psDrive;
	bool		bSame;

	psDrive = GetDrive(uiVehicle);
	bSame = (mpcPeople->GetGivenLifts()->GetLiftVehicle(uiWho) == uiVehicle) ? (GetCellsApart(mpcWays->GetFeet()->Get(psDrive->uiTo)->sCell, sTo) <= DRIVE_JOIN_FAR) : (mpcPeople->GetTogether()->IsSameWay(uiWho, psDrive->auiRiders[0]) || mpcPeople->GetPools()->IsSameWay(uiWho, psDrive->auiRiders[0]) || mpcPeople->GetRounds()->IsWithMate(uiVehicle, uiWho, psDrive->uiDriver));
	if (!HasRoom(uiVehicle) || !bSame || (GetCellsApart(sFrom, mpcWays->GetFeet()->Get(mpcVehicles->Get(uiVehicle)->uiPlace)->sCell) > DRIVE_JOIN_FAR))
	{
		return false;
	}
	if ((mpcPeople->GetCreature(uiWho)->uiAge == CAG_Child) && (mpcPeople->GetCreature(psDrive->auiRiders[0])->uiAge < CAG_Grown))
	{
		return false;	//Not behind a brother or a sister.
	}
	psDrive->auiRiders[psDrive->uiRiders] = uiWho;
	psDrive->abAboard[psDrive->uiRiders] = false;
	psDrive->uiRiders++;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// It's theirs until they're there, and so is where it'll be parked.
//
//////////////////////////////////////////////////////////////////////////
void CCityDrives::Take(uint16 uiWho, SDriveChosen* psChosen)
{
	SCityDrive	sDrive;

	memset(&sDrive, 0, sizeof(SCityDrive));
	while (masDrives.NumElements() <= psChosen->uiVehicle)
	{
		masDrives.Add(&sDrive);
	}
	sDrive.uiState = DR_Taken;
	sDrive.uiRiders = 1;
	sDrive.uiDriver = uiWho;
	sDrive.auiRiders[0] = uiWho;
	sDrive.uiTo = psChosen->uiTo;
	sDrive.uiTraffic = CITY_NONE;
	*GetDrive(psChosen->uiVehicle) = sDrive;
	mpcVehicles->Keep(psChosen->uiTo, psChosen->uiVehicle);
	mauiTaken.Add(&psChosen->uiVehicle);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they go from one game cell of the streets to another by car, and which.  It has to be less trouble than iOtherwise ticks on foot,
// which it takes any other way.  They go by scooter if they can't have the car, as that has room for whoever comes along.
//
//////////////////////////////////////////////////////////////////////////
bool CCityDrives::Choose(uint16 uiWho, SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iOtherwise, SDriveChosen* psDest)
{
	uint16	uiSecond;
	int32	iFirst;
	int32	i;

	uiSecond = GetTheirs(uiWho, HOUSEHOLD_VEHICLES - 1, sTo);
	iFirst = ((uiSecond != BEHAVIOUR_NONE) && (mpcVehicles->Get(uiSecond)->uiKind == VK_Scooter) && mpcPeople->GetChildren()->IsTakingOut(uiWho)) ? HOUSEHOLD_VEHICLES - 1 : 0;	//Out with a child they'd sooner go on the scooter.
	for (i = 0; (i < HOUSEHOLD_VEHICLES) && (mpcTraffic != NULL); i++)
	{
		psDest->uiVehicle = GetTheirs(uiWho, (iFirst + i) % HOUSEHOLD_VEHICLES, sTo);
		if (ChooseIn(uiWho, sFrom, sTo, iOtherwise, psDest))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The same for the one that psDest has already, which may be BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
bool CCityDrives::ChooseIn(uint16 uiWho, SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iOtherwise, SDriveChosen* psDest)
{
	int32	iSpare;

	if ((psDest->uiVehicle == BEHAVIOUR_NONE) || !MayRide(uiWho, psDest->uiVehicle))
	{
		return false;
	}
	psDest->uiFrom = mpcVehicles->Get(psDest->uiVehicle)->uiPlace;
	if (GetState(psDest->uiVehicle) == DR_Taken)
	{
		psDest->uiTo = GetDrive(psDest->uiVehicle)->uiTo;
		return Join(psDest->uiVehicle, uiWho, sFrom, sTo);
	}
	if (mpcPeople->GetGivenLifts()->GetLiftVehicle(uiWho) != BEHAVIOUR_NONE)
	{
		return false;
	}

	iSpare = GetSpare(uiWho, psDest->uiVehicle, sTo);
	iOtherwise = GetWorth(uiWho, psDest->uiVehicle, iOtherwise, iSpare);
	if (((iSpare == 0) && (GetCellsApart(sFrom, sTo) < DRIVE_NEAR) && !IsCarTask(mpcPeople->GetTaskOf(uiWho))) || (ReckonIn(uiWho, psDest->uiVehicle, sFrom, sTo, iOtherwise) == iOtherwise))
	{
		return false;
	}
	psDest->uiTo = FindPlaceTo(uiWho, psDest->uiVehicle, sTo);
	if ((psDest->uiTo == BEHAVIOUR_NONE) || (mpcWays->GetFeet()->GetTrouble(psDest->uiFrom, psDest->uiTo, sFrom, sTo) >= iOtherwise))
	{
		return false;
	}
	Take(uiWho, psDest);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they'd take one that's theirs, with others beside them, if they set out now.  Nothing's kept for them.
//
//////////////////////////////////////////////////////////////////////////
bool CCityDrives::WouldDrive(uint16 uiWho, uint16 uiVehicle, SInt32Vec2 sFrom, SInt32Vec2 sTo)
{
	uint16	uiTo;
	int32	iOtherwise;

	iOtherwise = GetLiked(uiVehicle, Lesser(GetCellsApart(sFrom, sTo) * WALK_CELL_TICKS, mpcPeople->GetWayTimes()->GetRideTicks(sFrom, sTo))) * DRIVE_WITH_OTHERS / 100;
	if ((mpcTraffic == NULL) || (GetCellsApart(sFrom, sTo) < DRIVE_NEAR) || (ReckonIn(uiWho, uiVehicle, sFrom, sTo, iOtherwise) == iOtherwise))
	{
		return false;
	}
	uiTo = mpcVehicles->FindPlaceFor(uiVehicle, sTo, DRIVE_PARK_WORK, false);
	return (uiTo != BEHAVIOUR_NONE) && (mpcWays->GetFeet()->GetTrouble(mpcVehicles->Get(uiVehicle)->uiPlace, uiTo, sFrom, sTo) < iOtherwise);
}


//////////////////////////////////////////////////////////////////////////
//
// Where they'd leave it, near a game cell of the streets, or BEHAVIOUR_NONE.  A dealer has places for what they sell there, and it stays in one if
// it's there already.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityDrives::FindPlaceTo(uint16 uiWho, uint16 uiVehicle, SInt32Vec2 sTo)
{
	uint16	uiDealer;
	uint16	uiSoonest;
	uint16	uiStolenTo;
	uint16	uiHalt;
	int32	iFar;
	bool	bToSomebody;

	if (mpcPeople->GetStolenCars()->GetCarTakenBy(uiWho) == uiVehicle)
	{
		uiStolenTo = mpcPeople->GetStolenCars()->FindCar(uiVehicle)->uiTo;
		return mpcVehicles->IsFree(uiStolenTo) ? uiStolenTo : mpcVehicles->FindPlaceFor(uiVehicle, sTo, DRIVE_PARK_WORK, false);
	}
	if (mpcPeople->GetTaskOf(uiWho) == PTA_SellCar)
	{
		uiDealer = mpcPeople->GetCars()->GetDealerFor(uiWho);
		return (mpcVehicles->GetSales()->GetDealerAt(mpcVehicles->Get(uiVehicle)->uiPlace) != uiDealer) ? mpcVehicles->GetSales()->FindPlace(uiDealer, mpcVehicles->Get(uiVehicle)->uiKind) : (uint16)BEHAVIOUR_NONE;
	}
	if (mpcPeople->GetGivenLifts()->IsCalledOut(uiVehicle, uiWho))
	{
		bToSomebody = (mpcVehicles->Get(uiVehicle)->uiKind == VK_Ambulance) && !IsByOwnPlace(uiVehicle, uiWho, sTo);		//And not back to the hospital.
		uiSoonest = FindSoonestPlace(uiVehicle, sTo, DRIVE_HELP_FAR, WALK_CELL_TICKS * (bToSomebody ? DRIVE_HELP_WALKS : 1), URGENT_PACE, bToSomebody);
		if (uiSoonest != BEHAVIOUR_NONE)
		{
			return uiSoonest;
		}
	}
	if (mpcPeople->GetHurt()->IsForHurt(uiVehicle) && !IsByOwnPlace(uiVehicle, uiWho, sTo))
	{
		return FindPlaceForHurt(uiVehicle, sTo, DRIVE_FETCHED_WALK);
	}
	if (IsHalting(uiVehicle, uiWho) && !IsByOwnPlace(uiVehicle, uiWho, sTo))
	{
		uiHalt = FindHalt(uiVehicle, sTo);
		if (uiHalt != BEHAVIOUR_NONE)
		{
			return uiHalt;
		}
	}
	if ((mpcPeople->GetRounds()->GetVehicle(uiWho) == uiVehicle) && !mpcPeople->GetCases()->IsSent(uiWho) && !IsByOwnPlace(uiVehicle, uiWho, sTo))
	{
		return FindPlaceForWork(uiVehicle, sTo, DRIVE_PARK_WORK, mpcPeople->GetTaskOf(uiWho) == PTA_Deliver);
	}
	iFar = (IsForWork(uiVehicle, uiWho) || mpcPeople->GetPools()->IsForOthers(uiWho, uiVehicle)) ? DRIVE_PARK_WORK : DRIVE_PARK_FAR;
	iFar = (mpcPeople->GetCases()->IsSent(uiWho) && !mpcPeople->IsHurryingTo(uiWho)) ? DRIVE_PARK_HELD : iFar;
	return mpcVehicles->FindPlaceFor(uiVehicle, sTo, iFar, IsByOwnPlace(uiVehicle, uiWho, sTo));
}


//////////////////////////////////////////////////////////////////////////
//
// Where an ambulance stops for somebody who's badly hurt or has died: where there's the least to walk from, in a place to park or in the road, and sooner
// in the first if they're about as near.  Or else anywhere that a stretcher can be pushed to.  BEHAVIOUR_NONE if there's nowhere that it gets to and back from.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityDrives::FindPlaceForHurt(uint16 uiVehicle, SInt32Vec2 sTo, int32 iWalk)
{
	uint16	auiTo[3];
	int32	iParked;
	int32	iInRoad;
	int32	i;

	iInRoad = iWalk + 1;
	auiTo[0] = mpcVehicles->FindPlaceFor(uiVehicle, sTo, DRIVE_PARK_FETCHED, false);
	auiTo[1] = mpcVehicles->FindLeastWalk(sTo, DRIVE_PARK_FETCHED, PARKING_IN_ROAD, &iInRoad);
	iParked = ((auiTo[0] != BEHAVIOUR_NONE) && mpcWays->IsReached(auiTo[0])) ? mpcWays->GetFeet()->GetWalk(auiTo[0], sTo, iWalk) : INT32_MAX;
	auiTo[2] = (iParked != INT32_MAX) ? auiTo[0] : (uint16)BEHAVIOUR_NONE;
	auiTo[0] = ((iParked != INT32_MAX) && (iParked <= iInRoad + DRIVE_HELP_PARKS)) ? auiTo[0] : (uint16)BEHAVIOUR_NONE;
	for (i = 0; i < 3; i++)
	{
		if ((auiTo[i] != BEHAVIOUR_NONE) && IsWayThereAndBack(uiVehicle, auiTo[i]))
		{
			return auiTo[i];
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// A rubbish truck stops in the road by the bins that are to be emptied, as others can go round it: the nearest such place on their side of the street,
// or else across it, or BEHAVIOUR_NONE if it can't get to it and back.
//
//////////////////////////////////////////////////////////////////////////
bool CCityDrives::IsHalting(uint16 uiVehicle, uint16 uiWho) { return (mpcVehicles->Get(uiVehicle)->uiKind == VK_RubbishTruck) && (mpcPeople->GetTaskOf(uiWho) == PTA_Collect); }
uint16 CCityDrives::FindHaltBy(SInt32Vec2 sTo)
{
	uint16	uiBest;
	uint16	ui;
	int32	iFar;
	int32	iAway;

	uiBest = BEHAVIOUR_NONE;
	iFar = DRIVE_HALT_BY + 1;
	for (ui = 0; ui < mpcVehicles->NumPlaces(); ui++)
	{
		iAway = mpcVehicles->GetAway(ui, sTo);
		if ((iAway < iFar) && mpcVehicles->IsFree(ui, PARKING_IN_ROAD) && mpcWays->IsReached(ui) && mpcPeople->GetParts()->pcPaths->GetMeasures()->IsWithin(mpcWays->GetFeet()->Get(ui)->sCell, sTo, DRIVE_HALT_BY))
		{
			iFar = iAway;
			uiBest = ui;
		}
	}
	return uiBest;
}
uint16 CCityDrives::FindHalt(uint16 uiVehicle, SInt32Vec2 sTo)
{
	uint16	uiTo;

	uiTo = FindHaltBy(sTo);
	if ((uiTo != BEHAVIOUR_NONE) && IsWayThereAndBack(uiVehicle, uiTo))
	{
		return uiTo;
	}
	uiTo = mpcVehicles->FindPlace(sTo, DRIVE_HALT_FAR, PARKING_IN_ROAD);
	return ((uiTo != BEHAVIOUR_NONE) && mpcPeople->GetParts()->pcPaths->GetMeasures()->IsWithin(mpcWays->GetFeet()->Get(uiTo)->sCell, sTo, DRIVE_HALT_WALK) && IsWayThereAndBack(uiVehicle, uiTo)) ? uiTo : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// A van, a truck or a bakkie stops in the road by where something's brought to or fetched from, if that's a good deal less to walk than from
// anywhere that it could be parked, nothing else stands in the road near by, and the road goes on from there.  BEHAVIOUR_NONE if it doesn't.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityDrives::FindHaltToUnload(uint16 uiVehicle, SInt32Vec2 sTo)
{
	uint16	uiHalt;
	int32	iInRoad;
	int32	iParked;

	if (!IsForGoods(mpcVehicles->Get(uiVehicle)->uiKind))
	{
		return BEHAVIOUR_NONE;
	}
	iInRoad = DRIVE_HALT_WALK + 1;
	uiHalt = mpcVehicles->FindLeastWalk(sTo, DRIVE_HALT_FAR, PARKING_IN_ROAD, &iInRoad);
	if ((uiHalt == BEHAVIOUR_NONE) || mpcVehicles->IsAnyInRoadBy(uiHalt))
	{
		return BEHAVIOUR_NONE;
	}
	iParked = iInRoad + DRIVE_HALT_SOONER;
	return ((mpcVehicles->FindLeastWalk(sTo, DRIVE_PARK_WORK, PARKING_FOR_ANY, &iParked) == BEHAVIOUR_NONE) && IsWayThereAndBack(uiVehicle, uiHalt)) ? uiHalt : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Where somebody who drives on their rounds stops: where they're soonest there from and back, or else the nearest.  It may be in the road if bHalts.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityDrives::FindPlaceForWork(uint16 uiVehicle, SInt32Vec2 sTo, int32 iFar, bool bHalts)
{
	uint16	uiSoonest;

	uiSoonest = bHalts ? FindHaltToUnload(uiVehicle, sTo) : (uint16)BEHAVIOUR_NONE;
	if (uiSoonest != BEHAVIOUR_NONE)
	{
		return uiSoonest;
	}
	uiSoonest = FindSoonestPlace(uiVehicle, sTo, DRIVE_PARK_FAR, WALK_CELL_TICKS * 2, 100, false);
	return ((uiSoonest != BEHAVIOUR_NONE) && (uiSoonest != mpcVehicles->Get(uiVehicle)->uiPlace)) ? uiSoonest : mpcVehicles->FindPlaceFor(uiVehicle, sTo, iFar, false);
}


//////////////////////////////////////////////////////////////////////////
//
// Whichever place whoever drives would be with somebody from the soonest, and back at it: the nearest is often on the side of a street that's only come
// to by going round all the blocks there.  No farther than iFar, with iWalk ticks for each game cell on foot, there and back, at iPace out of 100 of how
// fast others drive.  It may stop in the road if bInRoad.  BEHAVIOUR_NONE if there's none.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityDrives::FindSoonestPlace(uint16 uiVehicle, SInt32Vec2 sTo, int32 iFar, int32 iWalk, int32 iPace, bool bInRoad)
{
	uint16	uiFrom;
	uint16	uiBest;
	uint16	ui;
	int32	iOnFoot;
	int32	iTicks;
	int32	iBest;
	bool	bOwn;

	uiFrom = mpcVehicles->Get(uiVehicle)->uiPlace;
	mpcWays->GetRoutes()->ReachFrom(uiFrom);
	uiBest = BEHAVIOUR_NONE;
	iBest = INT32_MAX;
	for (ui = 0; ui < mpcVehicles->NumPlaces(); ui++)
	{
		bOwn = ui == mpcVehicles->Get(uiVehicle)->uiOwnPlace;
		if ((mpcVehicles->GetAway(ui, sTo) > iFar) || !mpcWays->IsReached(ui) || (bOwn ? ((ui != uiFrom) && (mpcVehicles->GetParked(ui) != BEHAVIOUR_NONE)) : !(mpcVehicles->IsFreeForKind(ui, mpcVehicles->Get(uiVehicle)->uiKind) || (bInRoad && mpcVehicles->IsFree(ui, PARKING_IN_ROAD)))))
		{
			continue;
		}
		iOnFoot = (GetCellsApart(mpcWays->GetFeet()->Get(ui)->sCell, sTo) + mpcWays->GetFeet()->Get(ui)->iTurns) * iWalk;
		iTicks = (iOnFoot < iBest) ? mpcWays->GetRoutes()->GetTicksReached(ui) : INT32_MAX;
		if ((iTicks != INT32_MAX) && (iOnFoot + iTicks * 100 / iPace < iBest) && mpcWays->GetFeet()->IsWalkShort(ui, sTo))
		{
			iBest = iOnFoot + iTicks * 100 / iPace;
			uiBest = ui;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they're going near enough to where it belongs to leave it there.
//
//////////////////////////////////////////////////////////////////////////
bool CCityDrives::IsByOwnPlace(uint16 uiVehicle, uint16 uiWho, SInt32Vec2 sTo)
{
	SParkingPlace*	psOwn;
	SInt32Vec2		sOwn;

	if (GetCellsApart(GetBase(uiVehicle, uiWho), sTo) <= DRIVE_BASE)
	{
		return true;
	}
	if (!IsFareTask(mpcPeople->GetTaskOf(uiWho)) || (mpcVehicles->Get(uiVehicle)->uiOwnPlace == BEHAVIOUR_NONE))
	{
		return false;
	}
	psOwn = mpcVehicles->GetPlace(mpcVehicles->Get(uiVehicle)->uiOwnPlace);
	sOwn.Init(psOwn->uiX, psOwn->uiY);
	return GetCellsApart(sOwn, sTo) <= DRIVE_OWN_PLACE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the roads go from where it stands to a place, and from there back to its own.
//
//////////////////////////////////////////////////////////////////////////
bool CCityDrives::IsWayThereAndBack(uint16 uiVehicle, uint16 uiTo)
{
	SOwnedVehicle*	psVehicle;

	psVehicle = mpcVehicles->Get(uiVehicle);
	return ((psVehicle->uiPlace == uiTo) || (mpcWays->GetRoutes()->GetTicks(psVehicle->uiPlace, uiTo) != INT32_MAX)) && IsWayBack(psVehicle->uiOwnPlace, uiTo);
}
bool CCityDrives::IsWayBack(uint16 uiOwnPlace, uint16 uiFrom) { return (uiOwnPlace == BEHAVIOUR_NONE) || (uiOwnPlace == uiFrom) || (mpcWays->GetRoutes()->GetTicks(uiFrom, uiOwnPlace) != INT32_MAX); }


//////////////////////////////////////////////////////////////////////////
//
// Whether the roads go from where it stands to a place that it could be left in, near enough to a game cell of the streets to walk, and
// from there back to its own.
//
//////////////////////////////////////////////////////////////////////////
bool CCityDrives::CanBeDrivenTo(uint16 uiVehicle, SInt32Vec2 sTo, int32 iWalk) { return GetMinutesTo(uiVehicle, sTo, iWalk) != INT32_MAX; }


//////////////////////////////////////////////////////////////////////////
//
// Whether it can be parked within iWalk of there on foot, without looking for the way it'd be driven.  It only reads, and any of the city's threads
// may ask.
//
//////////////////////////////////////////////////////////////////////////
bool CCityDrives::HasPlaceNear(uint16 uiVehicle, SInt32Vec2 sTo, int32 iWalk)
{
	uint16	uiTo;

	uiTo = mpcVehicles->FindPlaceFor(uiVehicle, sTo, DRIVE_PARK_FAR, false);
	return (uiTo != BEHAVIOUR_NONE) && mpcWays->IsReached(uiTo) && mpcPeople->GetParts()->pcPaths->GetMeasures()->IsWithin(mpcWays->GetFeet()->Get(uiTo)->sCell, sTo, iWalk);
}


//////////////////////////////////////////////////////////////////////////
//
// From where it stands, on a clear road, with the run from where it's parked.  INT32_MAX if it can't be parked within iWalk of there or doesn't
// get there and back.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityDrives::GetMinutesTo(uint16 uiVehicle, SInt32Vec2 sTo, int32 iWalk)
{
	uint16	uiTo;
	uint16	uiFrom;

	uiTo = FindPlaceForWork(uiVehicle, sTo, DRIVE_PARK_FAR, true);
	if ((uiTo == BEHAVIOUR_NONE) || !mpcPeople->GetParts()->pcPaths->GetMeasures()->IsWithin(mpcWays->GetFeet()->Get(uiTo)->sCell, sTo, iWalk) || !IsWayThereAndBack(uiVehicle, uiTo))
	{
		return INT32_MAX;
	}
	uiFrom = mpcVehicles->Get(uiVehicle)->uiPlace;
	return (((uiFrom != uiTo) ? mpcWays->GetRoutes()->GetTicks(uiFrom, uiTo) : 0) + GetCellsApart(mpcWays->GetFeet()->Get(uiTo)->sCell, sTo) * WALK_CELL_TICKS / RUN_FASTER) / TICKS_IN_MINUTE;
}


//////////////////////////////////////////////////////////////////////////
//
// Which of its riders they are, or DRIVE_RIDERS.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityDrives::FindRider(SCityDrive* psDrive, uint16 uiWho)
{
	uint8	ui;

	for (ui = 0; ui < psDrive->uiRiders; ui++)
	{
		if (psDrive->auiRiders[ui] == uiWho)
		{
			return ui;
		}
	}
	return DRIVE_RIDERS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityDrives::IsRider(uint16 uiVehicle, uint16 uiWho) { return (GetState(uiVehicle) != DR_None) && (FindRider(GetDrive(uiVehicle), uiWho) != DRIVE_RIDERS); }
uint16 CCityDrives::GetDriver(uint16 uiVehicle) { return HasRiders(uiVehicle) ? GetDrive(uiVehicle)->uiDriver : (uint16)BEHAVIOUR_NONE; }
bool CCityDrives::HasRiders(uint16 uiVehicle) { return (GetState(uiVehicle) != DR_None) && (GetDrive(uiVehicle)->uiRiders > 0); }
void CCityDrives::GetIn(uint16 uiVehicle, uint16 uiWho) { GetDrive(uiVehicle)->abAboard[FindRider(GetDrive(uiVehicle), uiWho)] = true; }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityDrives::RemoveRider(SCityDrive* psDrive, uint8 uiRider)
{
	psDrive->uiDriver = (psDrive->auiRiders[uiRider] == psDrive->uiDriver) ? (uint16)BEHAVIOUR_NONE : psDrive->uiDriver;
	psDrive->uiRiders--;
	for (; uiRider < psDrive->uiRiders; uiRider++)
	{
		psDrive->auiRiders[uiRider] = psDrive->auiRiders[uiRider + 1];
		psDrive->abAboard[uiRider] = psDrive->abAboard[uiRider + 1];
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever delivers has something to put in the back of a van or a truck, or to take out of it where they've come to, and whoever drives an ambulance the stretcher in that.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityDrives::GetBackUse(uint16 uiVehicle, uint16 uiWho)
{
	uint8	uiKind;

	uiKind = mpcVehicles->Get(uiVehicle)->uiKind;
	if (!HasBackDoors(uiKind))
	{
		return BU_None;
	}
	if (uiKind == VK_Ambulance)
	{
		return (uint8)((GetDriver(uiVehicle) != uiWho) ? BU_Patient : (mpcPeople->GetGivenLifts()->HasStretcher(uiWho) ? BU_Goods : BU_None));
	}
	return (uint8)(((mpcPeople->GetTaskOf(uiWho) == PTA_Deliver) && ((mpcPeople->GetItems()->GetFirstCarried(uiWho) != ITEM_NONE) || (IsThere(uiVehicle) && mpcPeople->GetRounds()->HasMoreFor(uiWho, uiVehicle)))) ? BU_Goods : BU_None);
}
void CCityDrives::TakeFromBack(uint16 uiVehicle, uint16 uiWho)
{
	if (HasBackDoors(mpcVehicles->Get(uiVehicle)->uiKind))
	{
		mpcPeople->GetRounds()->TakeFromBack(uiWho, uiVehicle);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody who has got out, or isn't coming after all.  Without its driver nobody goes, but once it's on its way it goes on and is parked.
//
//////////////////////////////////////////////////////////////////////////
void CCityDrives::Leave(uint16 uiVehicle, uint16 uiWho)
{
	SCityDrive*	psDrive;

	if (!IsRider(uiVehicle, uiWho))
	{
		return;
	}
	psDrive = GetDrive(uiVehicle);
	if ((psDrive->uiState == DR_Taken) && (psDrive->uiDriver == uiWho))
	{
		mpcVehicles->Release(psDrive->uiTo);
		End(uiVehicle);
		return;
	}
	RemoveRider(psDrive, FindRider(psDrive, uiWho));
	if ((psDrive->uiState == DR_There) && (psDrive->uiRiders == 0))
	{
		End(uiVehicle);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Anybody may take it again.
//
//////////////////////////////////////////////////////////////////////////
void CCityDrives::End(uint16 uiVehicle)
{
	size	ui;

	GetDrive(uiVehicle)->uiState = DR_None;
	GetDrive(uiVehicle)->uiRiders = 0;
	for (ui = 0; ui < mauiTaken.NumElements(); ui++)
	{
		if (*mauiTaken.Get(ui) == uiVehicle)
		{
			mauiTaken.RemoveAt(ui);
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// For whoever has been on their way for some time already: it's there.  Returns how long that takes.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityDrives::Skip(uint16 uiVehicle)
{
	int32	iTicks;

	iTicks = mpcWays->GetRoutes()->GetTicks(mpcVehicles->Get(uiVehicle)->uiPlace, GetDrive(uiVehicle)->uiTo);
	mpcTraffic->GetTrips()->TakeAway(mpcVehicles->Get(uiVehicle)->uiPlace);
	mpcVehicles->MoveTo(uiVehicle, GetDrive(uiVehicle)->uiTo);
	End(uiVehicle);
	return (iTicks != INT32_MAX) ? DRIVE_LONGER(iTicks) : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody who's coming along isn't in it yet.
//
//////////////////////////////////////////////////////////////////////////
bool CCityDrives::IsWaiting(uint16 uiVehicle)
{
	SCityDrive*	psDrive;
	uint8		ui;

	psDrive = GetDrive(uiVehicle);
	if (mpcPeople->GetJobs()->IsCrewComing(psDrive->uiDriver) || mpcPeople->GetChildren()->IsComing(uiVehicle, psDrive->uiDriver) || mpcPeople->GetPools()->IsComing(uiVehicle, psDrive->uiDriver) ||
		mpcPeople->GetRounds()->IsMateComing(uiVehicle, psDrive->uiDriver))
	{
		return true;
	}
	for (ui = 0; (ui < psDrive->uiRiders) && psDrive->abAboard[ui]; ui++)
	{
	}
	return ui < psDrive->uiRiders;
}
int32 CCityDrives::GetWaitMost(uint16 uiVehicle)
{
	uint16	uiDriver;

	uiDriver = GetDriver(uiVehicle);
	if (mpcPeople->GetPools()->IsForOthers(uiDriver, uiVehicle) || (mpcVehicles->Get(uiVehicle)->uiKind == VK_RubbishTruck))
	{
		return DRIVE_WAIT_OTHERS;
	}
	return mpcPeople->GetWeapons()->IsWithChild(uiVehicle, uiDriver) ? DRIVE_WAIT_CHILD : DRIVE_WAIT_MOST;
}


//////////////////////////////////////////////////////////////////////////
//
// Its driver's in it.  They wait for whoever's coming along, and go without those who are too slow, once its doors are shut.
//
//////////////////////////////////////////////////////////////////////////
void CCityDrives::SetOff(uint16 uiVehicle)
{
	SCityDrive*		psDrive;
	SOwnedVehicle*	psVehicle;
	uint8			ui;

	psDrive = GetDrive(uiVehicle);
	psVehicle = mpcVehicles->Get(uiVehicle);
	psDrive->uiWaited++;
	if ((IsWaiting(uiVehicle) && (psDrive->uiWaited < GetWaitMost(uiVehicle))) || !mcDoors.IsShut(uiVehicle))
	{
		return;
	}
	psDrive->uiTraffic = mpcTraffic->GetTrips()->SetOff(psVehicle->uiKind, mpcPeople->GetGivenLifts()->IsCalledOut(uiVehicle, psDrive->uiDriver) ? (uint8)BEACON_RED : psVehicle->uiColour, psVehicle->uiPlace, psDrive->uiTo, psDrive->uiDriver);
	if (psDrive->uiTraffic != CITY_NONE)
	{
		psDrive->uiState = DR_Driving;
		for (ui = psDrive->uiRiders; ui > 0; ui--)
		{
			if (!psDrive->abAboard[ui - 1])
			{
				RemoveRider(psDrive, (uint8)(ui - 1));
			}
		}
		mpcVehicles->MoveTo(uiVehicle, psDrive->uiTo);
		mpcVehicles->SetDriven(uiVehicle, true);
	}
	else if (psDrive->uiWaited > DRIVE_GIVE_UP)
	{
		mpcVehicles->Release(psDrive->uiTo);
		End(uiVehicle);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's in the road and hasn't come there by driving, as the city was loaded or has just begun, stands in the others' way too.
//
//////////////////////////////////////////////////////////////////////////
void CCityDrives::StandInRoads(void)
{
	SOwnedVehicle*	psVehicle;
	size			ui;
	uint16			uiVehicle;

	for (ui = mpcVehicles->NumOffRoads(); ui < mpcVehicles->NumPlaces(); ui++)
	{
		uiVehicle = mpcVehicles->GetParked(ui);
		if ((uiVehicle == BEHAVIOUR_NONE) || (mpcVehicles->Get(uiVehicle)->uiPlace != ui) || mpcVehicles->IsDriven(uiVehicle) || mpcTraffic->GetTrips()->IsStandingIn((uint16)ui))
		{
			continue;
		}
		psVehicle = mpcVehicles->Get(uiVehicle);
		mpcTraffic->GetTrips()->StandInRoad(psVehicle->uiKind, psVehicle->uiColour, (uint16)ui);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's a household's car or a taxi that comes to where it's to be parked, and not at a dealer's or in its own place, and isn't stolen.
//
//////////////////////////////////////////////////////////////////////////
bool CCityDrives::IsLookingToPark(uint16 uiVehicle)
{
	SCityDrive*		psDrive;
	SOwnedVehicle*	psVehicle;

	psDrive = GetDrive(uiVehicle);
	psVehicle = mpcVehicles->Get(uiVehicle);
	if ((psDrive->uiState != DR_Driving) || (psDrive->uiDriver == BEHAVIOUR_NONE) || ((psVehicle->uiKind != VK_Car) && (psVehicle->uiKind != VK_Saloon) && ((psVehicle->uiKind != VK_Bakkie) || (psVehicle->uiOwnerKind != VO_Household))) || (psDrive->uiTo == psVehicle->uiOwnPlace))
	{
		return false;
	}
	return (mpcVehicles->GetPlace(psDrive->uiTo)->uiKeptFor == PARKING_FOR_ANY) && (mpcPeople->GetStolenCars()->FindCar(uiVehicle) == NULL) && mpcTraffic->GetTrips()->MayGoElsewhere(psDrive->uiTraffic);
}


//////////////////////////////////////////////////////////////////////////
//
// A place that's free by now and saves more on foot, there and back, than the drive to it takes longer.  BEHAVIOUR_NONE if the one that's kept for it is the best.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityDrives::FindNearerPlace(uint16 uiVehicle, SInt32Vec2 sTo)
{
	CDriveRoutes*	pcRoutes;
	uint16			uiTo;
	uint16			uiBest;
	uint16			ui;
	int32			iWalk;
	int32			iMost;
	int32			iLeast;
	int32			iTicks;
	int32			iBest;

	uiTo = GetDrive(uiVehicle)->uiTo;
	iWalk = Lesser(mpcWays->GetFeet()->GetWalk(uiTo, sTo, DRIVE_LOOK_WALK), DRIVE_LOOK_WALK) - DRIVE_LOOK_SAVES;
	iMost = iWalk;
	iLeast = iWalk + 1;
	if ((iWalk <= 0) || (mpcVehicles->FindLeastWalk(sTo, DRIVE_PARK_FAR, PARKING_FOR_ANY, &iLeast) == BEHAVIOUR_NONE))
	{
		return BEHAVIOUR_NONE;
	}
	pcRoutes = mpcWays->GetRoutes();
	mpcTraffic->GetTrips()->ReachFrom(GetDrive(uiVehicle)->uiTraffic);
	iTicks = pcRoutes->GetTicksReached(uiTo);
	if (iTicks == INT32_MAX)
	{
		return BEHAVIOUR_NONE;
	}
	uiBest = BEHAVIOUR_NONE;
	iBest = iWalk * WALK_CELL_TICKS * 2 + iTicks;
	for (ui = 0; ui < mpcVehicles->NumOffRoads(); ui++)
	{
		if (!mpcVehicles->IsFree(ui) || (mpcVehicles->GetAway(ui, sTo) > DRIVE_PARK_FAR))
		{
			continue;
		}
		iTicks = pcRoutes->GetTicksReached(ui);
		iWalk = (iTicks < iBest) ? mpcWays->GetFeet()->GetWalk(ui, sTo, Lesser(iMost, (iBest - iTicks) / (WALK_CELL_TICKS * 2))) : INT32_MAX;
		if ((iWalk != INT32_MAX) && (iWalk * WALK_CELL_TICKS * 2 + iTicks < iBest))
		{
			iBest = iWalk * WALK_CELL_TICKS * 2 + iTicks;
			uiBest = ui;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Coming near to where they're going, they look for somewhere better to park than what was free as they set out.  That's kept for it then, and the other's
// free.
//
//////////////////////////////////////////////////////////////////////////
void CCityDrives::ParkNearer(uint16 uiVehicle)
{
	SCityDrive*		psDrive;
	SCityVehicle*	psDriven;
	SInt32Vec2		sTo;
	uint16			uiTo;
	uint8			ui;

	psDrive = GetDrive(uiVehicle);
	if (((mpcPeople->GetTicks() + uiVehicle) % DRIVE_LOOK_TICKS != 0) || !IsLookingToPark(uiVehicle) || !mpcPeople->GetWalkers()->GetDriving()->GetGoal(psDrive->uiDriver, &sTo))
	{
		return;
	}
	psDriven = mpcTraffic->GetVehicle(psDrive->uiTraffic);
	if (GetCellsApart(SInt32Vec2(psDriven->sPlace.x / TRAFFIC_CELL, psDriven->sPlace.y / TRAFFIC_CELL), sTo) > DRIVE_LOOK_FAR)
	{
		return;
	}
	uiTo = FindNearerPlace(uiVehicle, sTo);
	if ((uiTo == BEHAVIOUR_NONE) || !IsWayBack(mpcVehicles->Get(uiVehicle)->uiOwnPlace, uiTo) || !mpcTraffic->GetTrips()->GoElsewhere(psDrive->uiTraffic, uiTo))
	{
		return;
	}
	mpcVehicles->MoveTo(uiVehicle, uiTo);
	psDrive->uiTo = uiTo;
	for (ui = 0; ui < psDrive->uiRiders; ui++)
	{
		mpcPeople->GetWalkers()->GetDriving()->GoElsewhere(psDrive->auiRiders[ui], uiTo);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Before those who walk have theirs.
//
//////////////////////////////////////////////////////////////////////////
void CCityDrives::Tick(void)
{
	SCityDrive*	psDrive;
	uint16		uiVehicle;
	size		ui;

	mcDoors.Tick();
	if ((mpcTraffic != NULL) && (mpcPeople->GetTicks() % DRIVE_STAND_TICKS == 0))
	{
		StandInRoads();
	}
	for (ui = mauiTaken.NumElements(); ui > 0; ui--)
	{
		uiVehicle = *mauiTaken.Get(ui - 1);
		psDrive = GetDrive(uiVehicle);
		if ((psDrive->uiState == DR_Taken) && psDrive->abAboard[0])
		{
			SetOff(uiVehicle);
		}
		if ((psDrive->uiState == DR_Driving) && (psDrive->uiDriver != BEHAVIOUR_NONE) && mpcPeople->GetStolenCars()->IsDrivingAway(psDrive->uiDriver))
		{
			mpcTraffic->GetTrips()->DriveAway(psDrive->uiTraffic);
		}
		ParkNearer(uiVehicle);
		if ((psDrive->uiState == DR_Driving) && mpcTraffic->GetTrips()->IsThere(psDrive->uiTraffic))
		{
			if (!mpcTraffic->GetTrips()->IsStanding(mpcTraffic->GetVehicle(psDrive->uiTraffic)))
			{
				mpcTraffic->GetTrips()->End(psDrive->uiTraffic);
			}
			mpcVehicles->SetDriven(uiVehicle, false);
			psDrive->uiState = DR_There;
			if (psDrive->uiRiders == 0)
			{
				End(uiVehicle);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Which of the traffic's vehicles it is, or CITY_NONE if it isn't on the road.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityDrives::GetTraffic(uint16 uiVehicle) { return (GetState(uiVehicle) == DR_Driving) ? GetDrive(uiVehicle)->uiTraffic : (uint16)CITY_NONE; }


//////////////////////////////////////////////////////////////////////////
//
// Which one of the traffic's vehicles is, whether it's driven or stands in the road, or BEHAVIOUR_NONE if it's nobody's.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityDrives::FindDriven(uint16 uiTraffic)
{
	size	ui;

	if (mpcTraffic->GetTrips()->Get(uiTraffic)->uiState == TS_Standing)
	{
		return mpcVehicles->GetParked(mpcTraffic->GetTrips()->Get(uiTraffic)->uiTo);
	}
	for (ui = 0; ui < mauiTaken.NumElements(); ui++)
	{
		if ((GetTaken(ui)->uiState == DR_Driving) && (GetTaken(ui)->uiTraffic == uiTraffic))
		{
			return GetTakenVehicle(ui);
		}
	}
	return BEHAVIOUR_NONE;
}

