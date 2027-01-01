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
#ifndef __LOT_WAYS_H__
#define __LOT_WAYS_H__
#include "CityThreads.h"
#include "IndoorWays.h"


#define LOTS_EACH	4		//How many a thread sees to at a time.


//A lot that's divided into rooms, and its doors to the street among those that a thread has found.
struct SLotDoors
{
	size	uiLot;
	int32	iThread;
	size	uiFrom;
	size	uiEnd;
};


//Finds the doors from lots to the street, and by which door and which stair each of their rooms is got to, and each roof that's come out onto.
//Each of the city's threads has its own, and they write only what's of their own lots' rooms, stairs and game cells.
class CLotWays
{
protected:
	CCityGrid*						mpcGrid;
	CCityRooms*						mpcRooms;
	CFootPaths*						mpcPaths;
	CArrayTemplate<SRoomWay>*		mpasRooms;		//The city's.
	CArrayTemplate<uint16>*			mpauiCoreDoors;	//The same.
	CArrayTemplate<uint16>*			mpauiGroundDoors;	//The same, by game cell.
	CArrayTemplate<uint16>*			mpauiRoofCores;	//The same, by game cell.
	CRoomFloor						mcFloor;		//The storey that's being looked at.
	CArrayTemplate<SStreetDoor>		masDoors;		//Of all the lots that this has done.  Until AddTo they're numbered by where they are in it.
	CArrayTemplate<uint16>			mauiRoomsLeft;	//Of that storey, those no door or stair has been found for,
	CArrayTemplate<uint16>			mauiCoresLeft;	//and the lot's stairs.
	CArrayTemplate<SInt32Vec2>		masGroundLeft;	//The same of the lot's game cells that are in no room and aren't a street's.

public:
	void		Init(CCityGrid* pcGrid, CCityRooms* pcRooms, CFootPaths* pcPaths, CArrayTemplate<SRoomWay>* pasRooms, CArrayTemplate<uint16>* pauiCoreDoors, CArrayTemplate<uint16>* pauiGroundDoors, CArrayTemplate<uint16>* pauiRoofCores);
	void		Kill(void);

	static void	ShareLots(void* pvShare, size uiFrom, size uiEnd);
	void		AddTo(const SLotDoors* psDoors, CArrayTemplate<SStreetDoor>* pasDoors);

protected:
	void		Make(size uiLot);
	void		FindPart(size uiFirst, size uiDoor);
	void		FindLeft(SLotRooms* psLot, int32 iStorey);
	void		ReachFromDoors(size uiFirst, bool bOthers);
	void		FindGroundLeft(size uiLot);
	void		ReachGround(uint16 uiDoor);
	uint16*		GetGroundDoor(SInt32Vec2 sCell);
	void		KeepNearest(uint16* puiDoor, uint16 uiDoor, SInt32Vec2 sCell);
	void		AddDoors(size uiLot);
	bool		IsWayOut(SInt32Vec2 sCell, ECitySide eSide);
	bool		IsOpenOn(SInt32Vec2 sCell, ECitySide eSide);
	void		ReachFromCores(SLotRooms* psLot, int32 iStorey, bool bOthers);
	void		ReachRoofs(int32 iStorey, uint16 uiCore);
	int32		GetFarToStair(uint16 uiRoom, uint16 uiCore);
};


//Lots that the threads share out.
struct SLotWaysShare
{
	CLotWays					acWays[CITY_THREADS_MOST];	//By GetCityThread.
	CArrayTemplate<SLotDoors>	asLots;
};


#endif // __LOT_WAYS_H__

