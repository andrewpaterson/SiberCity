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
#ifndef __CITY_FANS_H__
#define __CITY_FANS_H__
#include "BaseLib/ArrayTemplate.h"
#include "CityFormat.h"


class CObjectReader;
class CObjectWriter;


#define CITY_FAN_NONE		UINT32_MAX
#define DUCT_FAR			4			//Game cells each way that a galley's vent may be from its extractor.
#define FAN_ROUND			4096		//Of its blades' way round once.
#define FAN_SWEEP			32			//Times that a standing one's blades go round while its head goes from side to side and back.
#define FAN_UP				50			//Ticks until one that's switched on goes as fast as it does,
#define FAN_DOWN			90			//and until one that's switched off stands still.


enum EFanKind
{
	FN_Wall,		//In a wall in place of a window: it blows out.
	FN_Standing,	//On a room's floor.
	FN_Cooler,		//An air conditioner on a roof,
	FN_Chiller,		//and a machine room's own.
	FN_Street,		//A shop's, outside it.
	FN_Duct,		//An extractor on the floor of a galley without one in its wall.  It blows out by a vent on the roof.
};


//What puts one on and off.
enum EFanSwitch
{
	FS_Hand,		//Whoever's in the room.
	FS_Light,		//The room's light.
	FS_Hot,			//It does itself when it's hot,
	FS_InUse,		//or when it's hot where somebody is.
	FS_Shop,		//While its shop's open.
	FS_Work,		//While anybody works in the room.
};


struct SCityFan
{
	uint16	uiX;
	uint16	uiY;
	uint16	uiLevel;		//Over the ground: its prop's, or for one in a wall that of the bottom of its storey.
	uint16	uiRoom;			//That it's in, or the highest that it cools, or CITY_NONE.
	uint8	uiKind;			//EFanKind.
	uint8	uiSwitch;		//EFanSwitch.
	uint8	uiSide;			//ECitySide of the wall that it's in.
	uint8	uiPad;
	uint16	uiVentX;		//Where the vent of a duct is.
	uint16	uiVentY;
};


class CBuildingBuilder;
class CCityGrid;
class CCityRooms;


//Every fan that there is.  They're row by row, as the city's game cells are.
class CCityFans
{
protected:
	CArrayTemplate<SCityFan>	masFans;
	CArrayTemplate<uint32>		mauiByRoom;		//Those in a room, by that,
	CArrayTemplate<uint32>		mauiFirst;		//and where each room's start in it, and one more.

public:
	void		Init(void);
	void		Kill(void);

	void		Make(CCityGrid* pcGrid, CCityRooms* pcRooms, CBuildingBuilder* pcBuildings);

	size		NumFans(void) const;
	SCityFan*	Get(size uiFan);
	uint32		Find(uint16 uiX, uint16 uiY, uint8 uiKind, uint16 uiLevel);
	uint32		NumIn(uint16 uiRoom);
	uint32		GetIn(uint16 uiRoom, uint32 uiWhich);

protected:
	void		AddInWalls(CCityRooms* pcRooms, CBuildingBuilder* pcBuildings, int32 x, int32 y);
	void		AddProps(CCityGrid* pcGrid, CCityRooms* pcRooms, int32 x, int32 y);
	void		Add(SCityRoom* psRoom, EFanKind eKind, int32 x, int32 y, int32 iLevel, uint16 uiRoom, int32 iSide);
	void		RemoveDucts(size uiRooms);
	void		Finish(size uiRooms);
};


struct SFanNow
{
	uint32	uiMoved;		//The tick that it was last switched.
	uint32	uiAt;			//How far round its blades were then, of FAN_ROUND for each time in FAN_SWEEP,
	uint16	uiSpeed;		//and how much of that it did in a tick.
	bool	bOn;
	uint8	uiPad;
};

DATA_OF_FIXED_WIDTH(SFanNow, 12);


//Which of them are on, and how far round they are.
class CFansNow
{
protected:
	CCityFans*				mpcFans;		//Not held.
	CArrayTemplate<SFanNow>	masNow;
	CArrayTemplate<SFanNow>	masSaved;		//Only between Read and Make.

public:
	void		Init(void);
	void		Kill(void);

	void		Make(CCityFans* pcFans, uint32 uiTick);		//All off, or as they were read, uiTick being the same clock's.
	bool		Write(CObjectWriter* pcFile);
	bool		Read(CObjectReader* pcFile);

	CCityFans*	GetFans(void);
	void		Switch(uint32 uiFan, bool bOn, uint32 uiTick);
	bool		IsOn(uint32 uiFan);
	uint32		GetMoved(uint32 uiFan);		//The tick that it was last switched.
	int32		GetSpeed(uint32 uiFan, uint32 uiTick);
	int32		GetTurned(uint32 uiFan, uint32 uiTick);		//Of FAN_ROUND.
	int32		GetSwing(uint32 uiFan, uint32 uiTick, int32 iSwings);		//Which of so many ways its head faces, from one side to the other.
	size		NumOn(void);

protected:
	uint32		GetGone(uint32 uiFan, uint32 uiTick);
};


uint8	GetFanSwitch(uint8 uiKind, uint8 uiRoomKind);
bool	FindDuct(CCityGrid* pcGrid, CCityRooms* pcRooms, uint16 uiRoom, SInt32Vec2* psDest);
bool	FindVent(CCityGrid* pcGrid, CCityRooms* pcRooms, uint16 uiRoom, SInt32Vec2 sDuct, SInt32Vec2* psDest);
int32	GetFanFastest(uint32 uiFan, uint8 uiKind);


#endif // __CITY_FANS_H__

