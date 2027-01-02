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
#ifndef __BUS_CREWS_H__
#define __BUS_CREWS_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/DataOnDisk.h"
#include "ProceduralLib/BehaviourPlace.h"
#include "CityParts.h"


class CCityBehaviour;
class CFileReader;
class CFileWriter;


//The stop where whoever has a post takes over a bus, and is done with it.
struct SBusDuty
{
	uint16	uiPost;
	uint16	uiLine;		//One way along it,
	uint16	uiCall;		//and which of its calls.
};


struct SBusCrew
{
	uint16	uiDriver;	//Who's at its wheel, or BEHAVIOUR_NONE.
	uint16	uiFor;		//Who's waiting for it at their stop, or BEHAVIOUR_NONE.
};

DATA_OF_FIXED_WIDTH(SBusCrew, 4);


//Who drives the city's buses.  Whoever's come for a shift waits at a stop for one whose driver is done, or if none's near for one from the
//depot, that some hand from there brings up to them.  A bus whose driver's done and has nobody to take over sets down whoever's in it, and
//goes in once it's out of sight.  So one that nobody comes to drive stays in.
//
//If the city has no posts for it, all its buses run as the traffic has them.
class CBusCrews
{
protected:
	CCityBehaviour*				mpcPeople;
	SCityParts					msParts;
	CArrayTemplate<SBusDuty>	masDuties;
	CArrayTemplate<SBusCrew>	masCrews;		//By vehicle of the traffic's.  Empty if they don't drive them.

public:
	void		Init(void);
	void		Kill(void);
	bool		WriteNow(CFileWriter* pcFile);
	bool		ReadNow(CFileReader* pcFile);		//Once it's made.
	bool		Write(CFileWriter* pcFile);
	bool		Read(CFileReader* pcFile);

	void		Make(CCityBehaviour* pcPeople, const SCityParts* psParts);
	void		AddDuty(uint16 uiPost, uint16 uiLine, uint16 uiCall);
	void		Start(void);
	void		Tick(void);

	size		NumDuties(void) const;
	SBusDuty*	GetDuty(size uiDuty);
	size		NumCrews(void) const;
	SBusCrew*	GetCrew(size uiVehicle);
	SBusDuty*	FindDutyOf(uint16 uiWho);
	bool		FindStop(uint16 uiWho, SPlace* psDest);
	bool		IsWaiting(uint16 uiWho);

protected:
	SPlace		GetStopPlace(uint16 uiLine, uint16 uiCall);
	bool		IsOnShift(uint16 uiWho, uint16 uiMinutes);
	void		PassBus(uint16 uiBus);
	void		SeeToDriver(SBusDuty* psDuty, uint16 uiWho);
	void		TakeOver(SBusDuty* psDuty, uint16 uiWho, uint16 uiBus);
	void		LeaveWheel(uint16 uiBus);
	bool		StoreUnseen(uint16 uiBus);
	uint16		FindBusFor(uint16 uiWho);
	uint16		FindDoneNear(SBusDuty* psDuty);
	void		SendFor(SBusDuty* psDuty, uint16 uiWho);
	bool		PutAt(uint16 uiBus, uint16 uiLine, int32 iFar, bool bUnseen);
	void		StartUnderWay(SBusDuty* psDuty, uint16 uiWho);
};


#endif // __BUS_CREWS_H__

