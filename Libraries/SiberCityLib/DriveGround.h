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
#ifndef __DRIVE_GROUND_H__
#define __DRIVE_GROUND_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Int32Vec2.h"
#include "CitySides.h"


class CDriveWays;


#define DRIVE_ENDS			(4 * TRAFFIC_CELL)	//Of a lane: nothing comes onto it or leaves it within that of a junction.
#define DRIVE_KERB_FAR		4					//Game cells from a lane's middle to its pavement, at most.


//What a vehicle can be driven over off the road: where there's room for one, from which game cells it can go on to which, and which way the road is from
//each.
class CDriveGround
{
protected:
	CDriveWays*					mpcWays;	//Whose it is.  It has this.
	CArrayTemplate<uint8>		mauiToRoad;	//By game cell: a bit for each ECitySide that's nearer the road.  None if nothing's driven there.
	CArrayTemplate<uint16>		mauiFar;	//And how many game cells that is, while they're found.
	CArrayTemplate<uint8>		mauiFree;	//By game cell: 0 until it's looked at, 1 if a vehicle fits there and 2 if it doesn't.
	CArrayTemplate<uint8>		mauiOpen;	//By game cell: a bit for each ECitySide that's been looked at, and DRIVE_OPEN_SHIFT up those that are open.
	CArrayTemplate<uint8>		mauiLots;	//By lot: 1 if there's a place in it.
	CArrayTemplate<SInt32Vec2>	masCells;	//Those that are reached, while they're found.

public:
	void	Init(CDriveWays* pcWays);
	void	Kill(void);

	void	Make(void);

	bool	IsDriven(SInt32Vec2 sCell);
	bool	IsPavement(SInt32Vec2 sCell);
	bool	IsRoom(int32 x, int32 y);
	bool	HasThing(int32 iFineX, int32 iFineY);

	uint8	PickSide(SInt32Vec2 sCell, uint8 uiAlong, bool bTurns);
	int32	FindMiddle(SInt32Vec2 sCell, uint8 uiAlong);

protected:
	void	MarkLots(void);
	void	TakePlaces(void);

	void	AddKerbs(uint16 uiLane);
	void	FindFromRoads(void);
	uint8*	GetToRoad(SInt32Vec2 sCell);

	bool	IsOpen(SInt32Vec2 sFrom, ECitySide eSide);
	bool	FindOpen(SInt32Vec2 sFrom, ECitySide eSide);
	bool	IsBeside(SInt32Vec2 sCell, uint8 uiSide);
};


#endif // __DRIVE_GROUND_H__

