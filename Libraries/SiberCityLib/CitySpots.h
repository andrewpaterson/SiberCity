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
#ifndef __CITY_SPOTS_H__
#define __CITY_SPOTS_H__
#include "ProceduralLib/BehaviourPlace.h"


class CCityBehaviour;
struct SStepAt;
struct STaskStep;


//Where somebody does what they're at, just there: a seat, a place in the queue, where they stand, their rounds, or beside somebody.
class CCitySpots
{
protected:
	CCityBehaviour*	mpcPeople;	//Who they are.  It has this.

public:
	void	Init(CCityBehaviour* pcPeople);

	bool	IsQueuing(uint16 uiWho);
	bool	IsWaitingSeated(uint16 uiWho);
	SPlace	FindInQueue(uint16 uiWho);
	SPlace	FindStanding(uint16 uiWho);
	SPlace	GetOutside(uint16 uiWho);
	bool	IsAnothers(uint16 uiWho, SPlace sPlace);
	uint32	FindBalcony(uint16 uiWho, SPlace sPlace);
	uint32	FindFree(uint16 uiWho, uint16 uiArea, uint8 uiAt, uint32 uiSpot);
	bool	UseMachine(uint16 uiWho, uint16 uiArea, uint8 uiAt, SStepAt* psAt);
	void	FindSeatIn(uint16 uiWho, uint16 uiArea, int32 iNoTable, int32* piNearest, SStepAt* psAt);
	void	FindBeat(uint16 uiWho, SStepAt* psAt);
	bool	FindAt(uint16 uiWho, uint8 uiAt, const STaskStep* psStep, SStepAt* psAt);
	uint32	FindBedToRest(uint16 uiWho);
	uint32	FindOf(uint16 uiWho);
	SPlace	FindBeside(uint16 uiWho, SPlace sThem, int32 iBeside);
	bool	FindNextTo(uint16 uiWho, SPlace sThem, int32 iBeside, SPlace* psDest);

protected:
	uint32	FindWaitingSeat(uint16 uiWho);
	uint32	GetWaitingSeat(uint16 uiWho);
	void	LeaveWaitingSeat(uint16 uiWho);
	int32	GetWaitInQueue(uint16 uiWho);
	void	UseSpot(uint16 uiWho, uint16 uiArea, uint8 uiAt, SStepAt* psAt);
	void	FindRound(uint16 uiWho, SStepAt* psAt);
	void	FindCash(uint16 uiWho, uint8 uiAt, SStepAt* psAt);
	bool	FindStorage(uint16 uiWho, uint16 uiArea, SStepAt* psAt);
	void	FindSeat(uint16 uiWho, SStepAt* psAt);
	void	FindTable(uint16 uiWho, SStepAt* psAt);
	bool	FindTableOutside(uint16 uiWho, SStepAt* psAt);
	bool	FindBesideThem(uint16 uiWho, SStepAt* psAt);
};


#endif // __CITY_SPOTS_H__

