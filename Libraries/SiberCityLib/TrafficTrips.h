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
#ifndef __TRAFFIC_TRIPS_H__
#define __TRAFFIC_TRIPS_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Int32Vec2.h"
#include "DriveWays.h"


class CFileReader;
class CFileWriter;
class CCityTraffic;
class CTrafficNetwork;
struct SCityVehicle;
struct SDriveEnd;
struct SDriveWay;


#define TRAFFIC_TRIPS_MOST			320		//Vehicles that can be on their way from one place to park to another at once.


//How far something that's driven from one place to park to another has got.
enum ETripState
{
	TS_None,			//Nothing's driven.
	TS_ComingOut,
	TS_OnRoad,			//Or beyond the end of one, before it comes in.
	TS_GoingIn,
	TS_There,			//It's stopped, until whoever sent it says that it's done.
	TS_Standing,		//The same, but in the road, and the others go round it until it's sent somewhere else.
	TS_SettingOff,		//It's to go on from there.
};


struct SCityTrip
{
	uint16		uiFrom;			//Places to park, of the grid's.
	uint16		uiTo;
	uint8		uiState;		//ETripState.
	bool		bMarked;		//All of the way off the road is kept for it.
	bool		bOver;			//It has leave to go over the pavement.
	uint8		uiPad;
	uint16		uiAt;			//Which of its lanes it's on.
	uint16		auiLanes[DRIVE_LANES_MOST];	//CITY_NONE after the last.
	uint16		uiPadWay;
	SDriveWay	sWay;			//Off the road, out or in.
	int32		iGone;			//How far it is along that,
	int32		iCleared;		//and how much of it isn't kept for it any more.
	int32		iWaited;		//Ticks that it has stood for others to be out of its way, in or out.
};

DATA_OF_FIXED_WIDTH(SCityTrip, 528);


//The vehicles that go from one place to park to another when they're told to (SetOff), along the lanes by the shortest way.  Off the road
//what's ahead of one is kept for it alone, and nobody steps out before it on the pavement once it has leave to go over that.
class CTrafficTrips
{
protected:
	CCityTraffic*				mpcTraffic;	//Whose it is.  It has this.
	CTrafficNetwork*			mpcNetwork;
	CDriveWays					mcDriveWays;
	CArrayTemplate<SCityTrip>	masTrips;	//Those of the vehicles from muiFirstTrip on.
	size						muiFirstTrip;
	CArrayTemplate<uint8>		mauiDriven;	//By game cell off the road: whether it's kept for a vehicle, and if anybody may step into it.

public:
	void			Init(CCityTraffic* pcTraffic);
	void			Kill(void);
	bool			Write(CFileWriter* pcFile);
	bool			Read(CFileReader* pcFile);		//Once it's made.

	void			Make(void);
	CDriveWays*		GetDriveWays(void);
	size			Num(void) const;
	SCityTrip*		GetOf(const SCityVehicle* psVehicle);
	SCityVehicle*	GetDriven(size uiTrip);
	SCityTrip*		Get(uint16 uiVehicle);
	bool			IsThere(uint16 uiVehicle);
	bool			IsStanding(const SCityVehicle* psVehicle);
	bool			IsComingOut(const SCityVehicle* psVehicle);
	bool			IsStandingIn(uint16 uiPlace);
	void			End(uint16 uiVehicle);
	bool			IsOnLastLane(SCityVehicle* psVehicle);
	bool			IsDriven(SInt32Vec2 sCell);
	bool			IsHeld(SInt32Vec2 sCell);
	uint16			SetOff(uint8 uiKind, uint8 uiColour, uint16 uiFrom, uint16 uiTo, uint16 uiDriver = CITY_NONE);
	bool			StandInRoad(uint8 uiKind, uint8 uiColour, uint16 uiPlace);
	bool			MayGoElsewhere(uint16 uiVehicle);
	void			ReachFrom(uint16 uiVehicle);
	bool			GoElsewhere(uint16 uiVehicle, uint16 uiTo);
	void			TakeAway(uint16 uiPlace);
	void			DriveAway(uint16 uiVehicle);
	void			Drive(SCityVehicle* psVehicle);
	int32			GetStop(SCityVehicle* psVehicle, SCityTrip* psTrip);
	bool			IsGoingToKerb(SCityVehicle* psVehicle);
	int32			GetTail(SCityVehicle* psVehicle);

protected:
	uint16			SetOffInRoad(uint8 uiColour, uint16 uiFrom, uint16 uiTo, uint16 uiDriver);
	SCityVehicle*	FindStanding(uint16 uiPlace);
	bool			IsGoingOut(SCityTrip* psTrip);
	size			FindUnused(void);
	void			StandAside(SCityVehicle* psVehicle, SDriveEnd* psEnd);
	void			MakeReady(SCityVehicle* psVehicle, uint8 uiKind, uint8 uiColour, uint16 uiDriver);
	void			SetPace(SCityVehicle* psVehicle, uint8 uiColour, uint16 uiDriver);
	void			ComeBackIn(SCityVehicle* psVehicle, SCityTrip* psTrip);
	void			MarkWay(SDriveWay* psWay, int32 iFrom, int32 iTo, bool bKept);
	bool			IsWayFree(SDriveWay* psWay);
	void			HoldPeople(SDriveWay* psWay, bool bHeld);
	bool			IsAnybodyOn(SDriveWay* psWay);
	void			Roll(SCityVehicle* psVehicle, SCityTrip* psTrip, int32 iStop);
	void			WaitToComeOut(SCityTrip* psTrip);
	bool			HasWaitedLonger(SCityTrip* psTrip, uint16 uiPlace, int32 iMore);
	void			LeaveKerb(SCityVehicle* psVehicle, SCityTrip* psTrip);
	void			ComeOut(SCityVehicle* psVehicle, SCityTrip* psTrip);
	int32			GetEnd(SCityTrip* psTrip);
	bool			HasRoomToTurnIn(SCityVehicle* psVehicle, SDriveEnd* psEnd);
	bool			IsStoodInWay(SCityVehicle* psVehicle, SDriveEnd* psEnd);
	bool			IsHeldAside(SCityVehicle* psVehicle);
	void			AskToGoIn(SCityVehicle* psVehicle, SCityTrip* psTrip);
	void			DriveRound(SCityVehicle* psVehicle, SCityTrip* psTrip);
	void			GoIn(SCityVehicle* psVehicle, SCityTrip* psTrip);
	void			StopThere(SCityVehicle* psVehicle, SCityTrip* psTrip);
};


#endif // __TRAFFIC_TRIPS_H__

