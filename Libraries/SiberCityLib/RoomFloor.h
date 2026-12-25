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
#ifndef __ROOM_FLOOR_H__
#define __ROOM_FLOOR_H__
#include "CityGrid.h"
#include "CityRooms.h"


//Where on a room's floor someone can stand and what they can walk to, a fine cell at a time: past its walls and what stands
//in it.  Someone takes up a square of three fine cells, and is where the middle of it is.  Places are in the city's fine cells.
//
//One room is loaded at a time.  A thing can be tried in it before the city has it.
class CRoomFloor
{
protected:
	CCityGrid*					mpcGrid;
	CCityRooms*					mpcRooms;
	SCityRoom*					mpsRoom;
	SInt32Vec2					msCorner;		//Its north west, and
	SInt32Vec2					msSize;			//how many fine cells it's across and deep, some of them other rooms'.
	CArrayTemplate<uint8>		mauiFilled;		//Whether there's something on each, or it isn't the room's.
	CArrayTemplate<uint8>		mauiReached;
	CArrayTemplate<SInt32Vec2>	masDoors;
	CArrayTemplate<SInt32Vec2>	masQueue;

public:
	void			Init(CCityGrid* pcGrid, CCityRooms* pcRooms);
	void			Kill(void);

	void			Load(size uiRoom);
	SCityRoom*		GetRoom(void) const;
	bool			IsInRoom(int32 x, int32 y);

	bool			IsFree(SInt32Vec2 sPlace);
	bool			CanStand(SInt32Vec2 sPlace);
	size			NumDoors(void) const;
	SInt32Vec2		GetDoor(size uiDoor);
	bool			FindStand(SInt32Vec2 sNear, SInt32Vec2* psDest);

	bool			CanPut(uint16 uiProp, uint8 uiTurn, SInt32Vec2 sCorner);
	void			Put(uint16 uiProp, uint8 uiTurn, SInt32Vec2 sCorner, bool bThere = true);

	void			Reach(SInt32Vec2 sFrom);
	bool			IsReached(SInt32Vec2 sPlace);

protected:
	void			LoadCell(int32 x, int32 y);
	void			AddDoor(int32 x, int32 y, ECitySide eSide);
	size			GetIndex(SInt32Vec2 sPlace) const;
	bool			IsInside(SInt32Vec2 sPlace) const;
};


#endif // __ROOM_FLOOR_H__

