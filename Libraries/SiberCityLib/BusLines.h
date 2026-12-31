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
#ifndef __BUS_LINES_H__
#define __BUS_LINES_H__
#include "RoadGraph.h"


//A length of road from one meeting of roads to the next, one way along it, that buses go down.
struct SBusRun
{
	uint16		uiNode;		//Where it starts.
	uint8		uiSide;		//ECitySide: the way they go.
	int32		iLength;	//In game cells, to the middle of the next road.
	uint16		uiFirst;	//Its stops, in order.
	uint16		uiStops;
};


//A run that a line goes along.  A line's are together, in the order it goes along them.
struct SBusLineRun
{
	size		uiLine;
	size		uiRun;
};


//A way right across the city that a line might go.
struct SBusWay
{
	size		uiFirst;	//Of its nodes.
	uint16		uiNodes;
	int32		iLength;
	bool		bPicked;
};


#define BUS_LINES_MOST		8		//In a square kilometre.
#define STOP_AHEAD			1		//Game cells that are a stop's in front of where people get on.
#define STOP_BUS_LONG		4		//And beside the kerb behind it, where a bus comes in and stands,
#define STOP_BUS_AHEAD		2		//and before it, where that goes out again.


//The city's bus lines: each from one way out of the city to another, there and back, by the larger roads where it can.  Those
//are picked that have most building near them, and not much that another line has.
//
//The lines are planned first, then whoever fits the streets out puts a stop wherever GetStopAlong says there should be
//about one, and Finish has each line call at those along it.
class CBusLines
{
protected:
	CCityLayout*					mpcLayout;
	CRoadGraph*						mpcRoads;
	CArrayTemplate<SCityBusStop>	masStops;
	CArrayTemplate<SCityBusLine>	masLines;		//Every second is the way back of the one before it.
	CArrayTemplate<uint16>			mauiWays;		//Each line's nodes, and then its stops.
	CArrayTemplate<SBusRun>			masRuns;
	CArrayTemplate<SBusLineRun>		masLineRuns;	//In the lines' order.

	//Only while they're planned.
	CArrayTemplate<SBusWay>			masPossible;
	CArrayTemplate<uint16>			mauiNodes;		//Of the ways that are possible.
	CArrayTemplate<int32>			maiCosts;		//By node, and the side that's gone to get there.
	CArrayTemplate<uint16>			mauiBefore;
	CArrayTemplate<uint16>			mauiQueue;

public:
	void			Init(void);
	void			Kill(void);

	void			Plan(CCityLayout* pcLayout, CRoadGraph* pcRoads);
	size			NumRuns(void) const;
	SBusRun*		GetRun(size uiRun);
	int32			NumStopsWanted(size uiRun);
	SInt32Vec2		GetStopAlong(size uiRun, int32 iStop);
	void			AddStop(size uiRun, SInt32Vec2 sCell);
	void			Finish(void);

	bool			IsAtStop(SInt32Vec2 sCell);

	size			NumStops(void) const;
	SCityBusStop*	GetStop(size uiStop);
	size			NumLines(void) const;
	SCityBusLine*	GetLine(size uiLine);
	uint16			GetNodeOf(size uiLine, int32 iNode);
	uint16			GetStopOf(size uiLine, int32 iStop);

	CArrayTemplate<SCityBusStop>*	GetStops(void);
	CArrayTemplate<SCityBusLine>*	GetLines(void);
	CArrayTemplate<uint16>*			GetWays(void);

protected:
	uint16			GetDrivable(uint16 uiNode, int32 iSide);
	uint16			GetOther(uint16 uiEdge, uint16 uiNode);
	bool			IsMeeting(uint16 uiNode);
	int32			GetSideTo(uint16 uiNode, uint16 uiNext);
	void			FindFrom(uint16 uiStart);
	void			AddPossible(uint16 uiStart, uint16 uiEnd, int32 iShortest);
	bool			IsNear(SBusWay* psWay, CInt32Rect* pcRect);
	void			PickLines(void);
	void			AddLine(SBusWay* psWay, bool bBack);
	void			AddRuns(size uiLine);
	size			FindRun(uint16 uiNode, int32 iSide);
};


#endif // __BUS_LINES_H__

