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
#ifndef __BUS_ROUNDS_H__
#define __BUS_ROUNDS_H__
#include "BusLines.h"


//Game cells of a line, there or back, for each bus that there is, and for each that's driven in the morning.
#define BUSES_APART		66


class CFileReader;
class CFileWriter;
class CCity;
class CCityTraffic;


//Where a bus stands so that its front door is at a stop.
struct SBusCall
{
	uint16		uiStop;		//Of the city's.
	uint16		uiLane;		//The traffic's.
	int32		iAlong;		//Where its middle is then.
	uint16		uiBus;		//The vehicle that's standing there, CITY_NONE if there isn't one.
	uint16		uiPad;
	int32		iLeft;		//When the last one left.
};

DATA_OF_FIXED_WIDTH(SBusCall, 16);


struct SBusRound
{
	size		uiFirstLane;
	size		uiLanes;
	size		uiFirstCall;
	uint16		uiCalls;		//As many as the line has stops, or none if its lanes couldn't be found.
};


//Which lanes the traffic's buses take, one way along each line, and where on them they stop.  They keep to the lane by the
//kerb all the way, and turn right from it too, when nothing's in the way.
class CBusRounds
{
protected:
	CBusLines*					mpcLines;
	CArrayTemplate<SBusRound>	masRounds;		//By line.
	CArrayTemplate<uint16>		mauiLanes;
	CArrayTemplate<SBusCall>	masCalls;

public:
	void		Init(void);
	void		Kill(void);
	bool		Write(CFileWriter* pcFile);
	bool		Read(CFileReader* pcFile);		//Once it's made.

	void		Make(CCity* pcCity, CCityTraffic* pcTraffic);

	size		NumLines(void) const;
	size		NumLanes(uint16 uiLine);
	uint16		GetLane(uint16 uiLine, size uiLane);
	uint16		GetLaneAfter(uint16 uiLine, uint16 uiLane);
	uint16		NumCalls(uint16 uiLine);
	SBusCall*	GetCall(uint16 uiLine, uint16 uiCall);
	uint16		FindCallAfter(uint16 uiLine, uint16 uiLane, int32 iAlong);

protected:
	void		AddLanes(CCity* pcCity, CCityTraffic* pcTraffic, uint16 uiLine);
	void		AddCalls(CCityTraffic* pcTraffic, uint16 uiLine);
	size		FindLane(uint16 uiLine, uint16 uiLane);
};


#endif // __BUS_ROUNDS_H__

