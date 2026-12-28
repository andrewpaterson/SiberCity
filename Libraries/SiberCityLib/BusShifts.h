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
#ifndef __BUS_SHIFTS_H__
#define __BUS_SHIFTS_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Int32Vec2.h"
#include "ProceduralLib/BehaviourPlace.h"
#include "ProceduralLib/BehaviourTimetable.h"
#include "CityParts.h"


//Where whoever drives a bus signs on, and the stop near there where they take it over.
struct SBusChange
{
	SPlace	sPlace;		//In a depot, or by the stop itself if there's none near that they could get to.
	uint16	uiLine;		//One way along it,
	uint16	uiCall;		//and which of its calls.
	int32	iFar;		//Game cells from the one to the other.
};


//The work of one driver: the same hours on five days of the week.
struct SBusShift
{
	uint16				uiLine;		//Whichever way along it: the first of the two.
	int32				iMiddle;	//How far along it, there and back, their bus should be when they begin.
	uint16				uiDrives;	//The minute that they begin to,
	SBusChange			sChange;
	STimetableEntry		sHours;		//and those from when they sign on.
};


struct SBusDepot
{
	SPlace		sPlace;
	SInt32Vec2	sCell;	//Of the street.
};


//How many buses a city's lines have on the road, and the shifts that takes.  All of them are out in the morning, when most people ride.
//Half of them are taken over by others at one, and go on until nine.  The rest go in, and are out again from before the evening's rush until
//nearly midnight.  Those of a line begin as far apart along it as they can.
class CBusShifts
{
protected:
	SCityParts					msParts;
	CArrayTemplate<SBusShift>	masShifts;
	CArrayTemplate<SBusDepot>	masDepots;

public:
	void		Init(void);
	void		Kill(void);

	void		Make(const SCityParts* psParts, size uiPeople);

	size		NumShifts(void) const;
	SBusShift*	Get(size uiShift);
	void		FindChanges(size uiShift, CArrayTemplate<SBusChange>* pasDest);
	void		SetChange(size uiShift, const SBusChange* psChange);

protected:
	void		FindDepots(void);
	void		AddLine(uint16 uiLine, int32 iBuses);
	void		AddDriver(uint16 uiLine, int32 iMiddle, int32 iShift, int32 iDriver);
	SBusDepot*	FindDepotNear(SInt32Vec2 sStop);
	int32		GetLoop(uint16 uiLine);
	int32		GetAway(SBusShift* psShift, const SBusChange* psChange);
};


#endif // __BUS_SHIFTS_H__

