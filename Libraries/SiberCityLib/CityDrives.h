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
#ifndef __CITY_DRIVES_H__
#define __CITY_DRIVES_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/DataOnDisk.h"
#include "BaseLib/Int32Vec2.h"
#include "VehicleDoors.h"


class CFileReader;
class CFileWriter;
class CCityBehaviour;
class CCityTraffic;
class CDriveWays;
class COwnedVehicles;


#define DRIVE_RIDERS		4		//In one vehicle, with whoever drives.
#define DRIVE_PARK_FETCHED	160		//Game cells from somebody who's badly hurt or has died that an ambulance is parked at most.
#define DRIVE_FETCHED_WALK	240		//And as far as a stretcher is pushed for them.


//What somebody who comes along does at the back of a vehicle.
enum EBackUse
{
	BU_None,
	BU_Goods,		//They put what they're carrying in, and take it out again where they're going.
	BU_Patient,		//They get in there, and out.
};


//What a vehicle that somebody's taken is doing.
enum EDriveState
{
	DR_None,		//Nobody has taken it.
	DR_Taken,		//They're on their way to it, or in it and waiting for the others.
	DR_Driving,
	DR_There,		//They're getting out.
};


struct SCityDrive
{
	uint8		uiState;					//EDriveState.
	uint8		uiRiders;
	uint16		uiDriver;					//One of the riders, until they get out.
	uint16		auiRiders[DRIVE_RIDERS];
	bool		abAboard[DRIVE_RIDERS];		//Which of them are in it.
	uint16		uiTo;						//The place that's kept for it.
	uint16		uiTraffic;					//Which of the traffic's vehicles it is while it's driven.
	uint16		uiWaited;					//Ticks since its driver got in.
};

DATA_OF_FIXED_WIDTH(SCityDrive, 22);


//What somebody would drive, and from which place to which.
struct SDriveChosen
{
	uint16		uiVehicle;
	uint16		uiFrom;
	uint16		uiTo;
};


//Who's taken which of the city's owned vehicles, where they're driving it to and who's coming along.  They take their household's, or their
//work's on a round for that.  A place to park near there is kept
//for it from when they decide to drive until it stands in that, and a car or a taxi takes a better one that's free as it comes near.  If a
//driver thinks better of it on the way, it's parked all the same.
class CCityDrives
{
protected:
	CCityBehaviour*				mpcPeople;
	COwnedVehicles*				mpcVehicles;
	CCityTraffic*				mpcTraffic;		//NULL if nobody drives.
	CDriveWays*					mpcWays;
	CArrayTemplate<SCityDrive>	masDrives;		//By vehicle, as far as any has been taken.
	CArrayTemplate<uint16>		mauiTaken;		//Those that are.
	CVehicleDoors				mcDoors;
	bool						mbAllowed;		//Anybody may take one.

public:
	void		Init(void);
	void		Kill(void);
	bool		Write(CFileWriter* pcFile);
	bool		Read(CFileReader* pcFile);		//Once it's made.

	void		Make(CCityBehaviour* pcPeople, COwnedVehicles* pcVehicles, CCityTraffic* pcTraffic);
	void		SetAllowed(bool bAllowed);
	void		Tick(void);

	bool		WouldDrive(uint16 uiWho, uint16 uiVehicle, SInt32Vec2 sFrom, SInt32Vec2 sTo);
	int32		Reckon(uint16 uiWho, SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iOtherwise);
	bool		Choose(uint16 uiWho, SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iOtherwise, SDriveChosen* psDest);
	void		Take(uint16 uiWho, SDriveChosen* psChosen);
	int32		ReckonCall(uint16 uiVehicle, SInt32Vec2 sFrom, SInt32Vec2 sTo);
	int32		Skip(uint16 uiVehicle);

	bool		MayDrive(uint16 uiWho, uint16 uiVehicle);
	bool		MayRide(uint16 uiWho, uint16 uiVehicle);
	bool		IsRider(uint16 uiVehicle, uint16 uiWho);
	uint8		GetState(uint16 uiVehicle);
	bool		IsThere(uint16 uiVehicle);
	bool		IsUnderWay(uint16 uiVehicle);
	void		GetIn(uint16 uiVehicle, uint16 uiWho);
	void		Leave(uint16 uiVehicle, uint16 uiWho);
	uint16		FindDriven(uint16 uiTraffic);
	uint16		GetTraffic(uint16 uiVehicle);
	uint16		GetDriver(uint16 uiVehicle);			//BEHAVIOUR_NONE once they've got out, whoever's still in it.
	bool		HasRiders(uint16 uiVehicle);
	bool		IsAtWheel(uint16 uiWho);
	bool		HasGetaway(uint16 uiWho);
	uint16		FindHalt(uint16 uiVehicle, SInt32Vec2 sTo);
	uint16		FindHaltBy(SInt32Vec2 sTo);
	bool		CanBeDrivenTo(uint16 uiVehicle, SInt32Vec2 sTo, int32 iWalk);
	bool		HasPlaceNear(uint16 uiVehicle, SInt32Vec2 sTo, int32 iWalk);
	int32		GetMinutesTo(uint16 uiVehicle, SInt32Vec2 sTo, int32 iWalk);
	uint16		FindPlaceForHurt(uint16 uiVehicle, SInt32Vec2 sTo, int32 iWalk);
	size		NumTaken(void) const;
	SCityDrive*	GetTaken(size ui);
	uint16		GetTakenVehicle(size ui);
	CDriveWays*	GetWays(void);
	CVehicleDoors*	GetDoors(void);
	bool			HasDoors(uint16 uiVehicle);
	int32			GetSeats(uint16 uiVehicle);				//With whoever drives (GetVehicleSeats).
	bool			HasRoom(uint16 uiVehicle);
	bool			IsLeftOut(uint16 uiWho);
	uint8		GetBackUse(uint16 uiVehicle, uint16 uiWho);
	void		TakeFromBack(uint16 uiVehicle, uint16 uiWho);

protected:
	SCityDrive*	GetDrive(uint16 uiVehicle);
	int32		CountBeside(uint16 uiVehicle);
	uint16		GetTheirs(uint16 uiWho, int32 iOne, SInt32Vec2 sTo);
	uint16		GetHouseholds(uint16 uiWho, int32 iOne, SInt32Vec2 sTo);
	int32		ReckonIn(uint16 uiWho, uint16 uiVehicle, SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iOtherwise);
	bool		ChooseIn(uint16 uiWho, SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iOtherwise, SDriveChosen* psDest);
	bool		IsForWork(uint16 uiVehicle, uint16 uiWho);
	bool		IsHalting(uint16 uiVehicle, uint16 uiWho);
	bool		IsLeftIfSlower(uint16 uiWho);
	int32		GetLiked(uint16 uiVehicle, int32 iOtherwise);
	int32		GetWorth(uint16 uiWho, uint16 uiVehicle, int32 iOtherwise, int32 iSpare);
	uint16		FindPlaceTo(uint16 uiWho, uint16 uiVehicle, SInt32Vec2 sTo);
	uint16		FindHaltToUnload(uint16 uiVehicle, SInt32Vec2 sTo);
	uint16		FindPlaceForWork(uint16 uiVehicle, SInt32Vec2 sTo, int32 iFar, bool bHalts);
	uint16		FindSoonestPlace(uint16 uiVehicle, SInt32Vec2 sTo, int32 iFar, int32 iWalk, int32 iPace, bool bInRoad);
	SInt32Vec2	GetBase(uint16 uiVehicle, uint16 uiWho);
	bool		IsByOwnPlace(uint16 uiVehicle, uint16 uiWho, SInt32Vec2 sTo);
	bool		Join(uint16 uiVehicle, uint16 uiWho, SInt32Vec2 sFrom, SInt32Vec2 sTo);
	bool		IsWayThereAndBack(uint16 uiVehicle, uint16 uiTo);
	bool		IsWayBack(uint16 uiOwnPlace, uint16 uiFrom);
	int32		GetSpare(uint16 uiWho, uint16 uiVehicle, SInt32Vec2 sTo);
	uint8		FindRider(SCityDrive* psDrive, uint16 uiWho);
	void		RemoveRider(SCityDrive* psDrive, uint8 uiRider);
	bool		IsWaiting(uint16 uiVehicle);
	int32		GetWaitMost(uint16 uiVehicle);
	void		SetOff(uint16 uiVehicle);
	void		StandInRoads(void);
	bool		IsLookingToPark(uint16 uiVehicle);
	uint16		FindNearerPlace(uint16 uiVehicle, SInt32Vec2 sTo);
	void		ParkNearer(uint16 uiVehicle);
	void		End(uint16 uiVehicle);
};


#endif // __CITY_DRIVES_H__

