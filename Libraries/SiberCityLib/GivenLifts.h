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
#ifndef __GIVEN_LIFTS_H__
#define __GIVEN_LIFTS_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/DataOnDisk.h"
#include "ProceduralLib/CreatureWorld.h"


class CFileReader;
class CFileWriter;


struct SStepAt;
class CCityBehaviour;


//Somebody who's to be driven by whoever does that for their work, until they've set off.
struct SLift
{
	SWant		sWant;		//What they're going for.
	uint32		uiSince;	//Minutes of the city.
	uint16		uiWho;
	uint16		uiDriver;
	uint16		uiVehicle;
	uint16		uiCaller;	//Who's on their way to a telephone for them, or BEHAVIOUR_NONE once whoever drives knows.
	SInt32Vec2	sMeet;		//Where in the streets they meet.
	bool		bFetched;	//It comes to near where they are.
	bool		bWard;		//Whoever drives an ambulance brings them to a bed on a stretcher.
	bool		bDriven;	//It has been on its way to them.
	bool		bMet;		//They're with whoever drives,
	bool		bGoing;		//and on their way to get in.
	uint8		auiSpare[3];
};

DATA_OF_FIXED_WIDTH(SLift, 40);


//The lifts that taxis and ambulances give: who's called for one, who comes for them, and where they meet and get in.
class CGivenLifts
{
protected:
	CCityBehaviour*			mpcPeople;	//Who are driven, and who drive.  It has this.
	CArrayTemplate<SLift>	masLifts;	//Of those who are waiting for one, or on their way to where they get in.

public:
	void	Init(CCityBehaviour* pcPeople);
	void	Kill(void);
	bool	Write(CFileWriter* pcFile);
	bool	Read(CFileReader* pcFile);		//Once it's made.
	void	Make(void);
	void	NextMinute(void);

	size	NumLifts(void);
	SLift*	GetLift(size ui);
	void	Add(SLift* psLift);
	void	Remove(SLift* psLift);
	SLift*	FindLiftOf(uint16 uiWho);
	SLift*	FindLiftIn(uint16 uiVehicle);
	bool	IsCalledOut(uint16 uiVehicle, uint16 uiDriver);
	bool	IsCalledFor(uint16 uiDriver);
	bool	HasStretcher(uint16 uiWho);
	uint16	GetCarrierOf(uint16 uiWho);
	uint16	GetLiftVehicle(uint16 uiWho);
	bool	IsTaxiInUse(uint16 uiVehicle, uint16 uiWho);

	void	CallLift(uint16 uiWho, SWant* psWant);
	void	HasCalled(uint16 uiWho);
	uint16	FindLiftBy(SInt32Vec2 sFrom, uint16 uiTask, int32 iFar);
	bool	FindLiftStop(uint16 uiVehicle, SInt32Vec2 sNear, SInt32Vec2* psDest, bool bFetched = false);

	bool	FindLiftPlace(uint16 uiWho, SStepAt* psAt);
	bool	FindFare(uint16 uiWho, SStepAt* psAt);
	bool	FindFareTo(uint16 uiWho, SStepAt* psAt);
	bool	IsFareHere(uint16 uiDriver);
	bool	TakeFare(uint16 uiWho);
	void	PutDownFare(uint16 uiWho);

protected:
	SLift*	FindLiftFor(uint16 uiDriver);
	bool	IsAwaitingLift(uint16 uiWho);
	bool	FindWantedCell(uint16 uiWho, const SWant* psWant, SInt32Vec2* psDest);
	bool	IsForTaxi(uint16 uiWho, const SWant* psWant, SInt32Vec2 sFrom, SInt32Vec2 sTo);
	bool	IsFreeForFare(uint16 uiDriver, uint16 uiVehicle, uint16 uiTask);
	uint16	FindCaller(uint16 uiWho);
	bool	LiftUp(SLift* psLift);
	void	LayDown(SLift* psLift, SPlace sPlace);
	bool	PassStretcher(SLift* psLift);
	bool	GoWithoutLift(SLift* psLift);
	bool	PassLift(SLift* psLift);
};


#endif // __GIVEN_LIFTS_H__

