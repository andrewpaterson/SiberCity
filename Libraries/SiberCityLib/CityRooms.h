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
#ifndef __CITY_ROOMS_H__
#define __CITY_ROOMS_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Chars.h"
#include "CityFormat.h"
#include "CityLayout.h"


struct SRoomKind
{
	const char*		szName;
	char			cLetter;	//In a plan that's written out.
	uint8			uiFinish;	//EInsideFinish.
	uint8			uiFloor;	//EInsideFloor.
	uint8			uiDoorway;	//The lowest is the first that another room of the same home is got to from.
	bool			bWindows;	//Its windows are wanted.
};


#define ROOM_DOOR_SHIFT		4
#define ROOM_WAYS_MASK		((1 << ROOM_DOOR_SHIFT) - 1)
#define ROOM_WALL_NONE		0
#define ROOM_WALL_WHOLE		1
#define ROOM_WALL_WAY		2	//With a way through it, and
#define ROOM_WALL_DOOR		3	//one with a door.


//A game cell of a storey: the room it's in, and what's on its north and west sides.  A wall is always in the game cell to
//the south or the east of it, so what stands in a room is never behind its own cell's inside wall.
struct SRoomCell
{
	uint16		uiRoom;			//CITY_NONE where nothing is built, or it isn't divided.
	uint8		uiWalls;		//Inside ones: a bit for CS_North and for CS_West.
	uint8		uiDoors;		//Those of them that are walked through, and ROOM_DOOR_SHIFT up those with a door.
	uint8		uiRoofDoors;	//A bit for each side with a door out onto a roof.
	uint8		uiPad;
};


//The stairs of a building, or of one of the houses in a row, and the lift if there is one.
struct SRoomCore
{
	SInt32Vec2	sStair;			//The game cell a flight starts in.  It ends in the next, away from eStairSide.
	ECitySide	eStairSide;
	bool		bLift;
	SInt32Vec2	sLift;
	ECitySide	eLiftSide;		//The one it's got into from.
	int32		iStoreys;
	bool		bShared;		//It's only another lift, and its stairs are those of the building's first core.
	bool		bGlass;			//It's a glass lift, which shares them too.
	bool		bGoods;			//It's a goods lift, wide and slow, that whoever's carrying something goes by however near it is.
	uint8		uiLift;			//Which of the building's lifts it is, that aren't glass,
	uint8		uiLifts;		//and how many it has.
	uint16		uiNext;			//The next core of the same building, or of the same house in a row, and its first after its last: its own if it has no other.
};


//What goes from one building to another.
enum ECrossingKind
{
	CX_Walkway,		//Open, a grating with a railing on each side.
	CX_Bridge,		//Closed in, as a storey of the building it goes from.
};


//A walkway or a bridge from one building to the one over the road, with a door at each end.
struct SRoomCrossing
{
	SInt32Vec2	asEnds[2];		//The game cells in the buildings that its doors are in, the north or west one first.
	uint16		uiKind;			//ECrossingKind.
	uint8		uiSide;			//ECitySide: the way from the first to the other.
	uint8		uiStorey;		//Both ends'.
};


//Where a lot's cells start.  Its storeys come one after the other, each its lot's width by its depth.
struct SLotRooms
{
	uint32		uiFirstCell;	//UINT32_MAX if none of it is divided.
	uint16		uiFirstRoom;
	uint16		uiRooms;
	uint16		uiFirstHome;
	uint16		uiHomes;
	uint16		uiFirstCore;
	uint16		uiCores;
};


typedef CArrayTemplate<SCityRoom>	CArrayCityRoom;


//The rooms there are in the city's buildings, whose homes they are, and which room each game cell of each storey is in.
class CCityRooms
{
protected:
	CCityLayout*				mpcLayout;
	CArrayTemplate<SLotRooms>	masLots;
	CArrayTemplate<SRoomCell>	masCells;
	CArrayCityRoom				masRooms;
	CArrayTemplate<SCityHome>	masHomes;
	CArrayTemplate<SRoomCore>	masCores;
	CArrayTemplate<SRoomCrossing>	masCrossings;

public:
	void			Init(CCityLayout* pcLayout);
	void			Kill(void);

	void			AddLot(size uiLot);
	uint16			AddHome(SCityHome* psHome);
	void			RemoveHome(uint16 uiHome);
	uint16			AddRoom(SCityRoom* psRoom);
	void			AddCore(size uiLot, SRoomCore* psCore);
	void			AddCrossing(SRoomCrossing* psCrossing);

	SLotRooms*		GetLot(size uiLot);
	bool			IsDivided(size uiLot);
	CInt32Rect*		GetRect(size uiLot);
	size			NumLots(void) const;
	uint16			GetLotAt(int32 x, int32 y);
	SRoomCell*		GetCell(int32 x, int32 y, int32 iStorey);
	uint16			GetRoomAt(int32 x, int32 y, int32 iStorey);
	uint16			GetRoomBehind(int32 x, int32 y, int32 iStorey);
	uint8			GetKind(int32 x, int32 y, int32 iStorey);
	uint8			GetWall(int32 x, int32 y, int32 iStorey, ECitySide eSide);
	void			PutDoor(int32 x, int32 y, int32 iStorey, ECitySide eSide, bool bDoor);
	bool			CanPass(int32 x, int32 y, int32 iStorey, ECitySide eSide);

	size			NumRooms(void) const;
	size			NumHomes(void) const;
	size			NumCores(void) const;
	SCityRoom*		GetRoom(size uiRoom);
	ELotUse			GetUse(const SCityRoom* psRoom);
	CArrayCityRoom*	GetRooms(void);
	SCityHome*		GetHome(size uiHome);
	SRoomCore*		GetCore(size uiCore);
	uint16			FindGlass(uint16 uiCore);
	size			NumCrossings(void) const;
	SRoomCrossing*	GetCrossing(size uiCrossing);

	int32			CountPeople(size uiLot);
	void			DrawPlan(CChars* pszDest, size uiLot, int32 iStorey);
	void			Report(CChars* pszDest);

protected:
	SRoomCell*		GetWallCell(int32 x, int32 y, int32 iStorey, ECitySide* peSide);
};


extern const SRoomKind		gasRoomKinds[RK_Max];


bool	IsCellKind(uint8 uiRoomKind);
extern const char* const	gaszHomeNames[HK_Max];


bool	IsHomeKind(uint8 uiKind);
int32	GetLivingIn(const SCityHome* psHome);
bool	IsFirmKind(uint8 uiKind);
bool	IsOpenKind(uint8 uiKind);


#endif // __CITY_ROOMS_H__

