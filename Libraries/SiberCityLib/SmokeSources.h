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
#ifndef __SMOKE_SOURCES_H__
#define __SMOKE_SOURCES_H__
#include "CityGrid.h"
#include "CityRooms.h"
#include "SmokeKinds.h"


#define SMOKE_SOURCE_NONE	UINT32_MAX
#define SMOKE_BLOCK			16		//Game cells along each side of a block.


//A way out of a room for its smoke.
enum ERoomExit
{
	RE_None,
	RE_Window,		//While it's open.
	RE_Fan,			//In a wall, while it's on.
};


//How far smoke may be from the middle of an opening as it goes through it, in metres.  Nothing at all for what's no opening.
struct SSmokeSpread
{
	SFloat32Vec3	sAcross;	//From the middle to one side,
	SFloat32Vec3	sUp;		//and to its top.
	bool			bRound;

	void			Init(void);
	void			InitMouth(float32 fRadius);				//Round and level, of so many fine cells from its middle to its side.
	SFloat32Vec3	GetAt(uint32 uiOwn) const;		//Anywhere in it, by a puff's number.
};


//What it comes out of.
struct SSmokeSource
{
	SFloat32Vec3	sPlace;		//Metres from the city's northern corner.
	SSmokeSpread	sSpread;	//If it's an opening, that's its middle.
	uint16			uiX;		//Its prop's game cell,
	uint16			uiY;
	uint8			uiLevel;	//and level there.
	uint8			uiKind;		//ESmokeKind.
	uint16			uiPad;
	uint32			uiOwn;		//A number of its own, so that no two go together.
	uint32			uiFire;		//Its flame's (GetFireNumber), if it has one.
	float32			fSize;		//Of its kind's: how wide its puffs are,
	float32			fRises;		//how fast they rise,
	float32			fThick;		//how thick they are,
	float32			fLasts;		//and how much of their life they're seen for.
	uint16			uiRoom;		//That it's in or comes out of, or CITY_NONE for all that's out of doors.
	uint8			uiExit;		//ERoomExit, if it comes out of one.
	uint32			uiWhich;	//Of its room's heats, or of the city's windows or fans.
	uint32			uiNext;		//The next in the same block of the city, or SMOKE_SOURCE_NONE.  Only for a room's.
};


class CCityBehaviour;
struct SCityFan;
struct SCityWindow;


//Everything in a city that steams or smokes, found once: its vents, its chimneys and its fires, and what burns or is cooked on in its rooms,
//with the windows and fans that comes out by.  Nothing here goes by the time, so that any number of views can share it.
class CSmokeSources
{
protected:
	CCityGrid*						mpcGrid;		//Not held.
	CCityBehaviour*					mpcPeople;		//Who light what's in rooms.  Not held, and NULL if there's no smoke in them.
	CArrayTemplate<SSmokeSource>	masSources;		//The street's, and then the rooms'.
	size							muiStreet;		//How many are the street's.
	CArrayTemplate<uint32>			mauiFirst;		//For each block of the city the first of the rooms' that's in it, which leads to the others, or SMOKE_SOURCE_NONE.
	SInt32Vec2						msBlocks;
	bool							mbBlack;

public:
	void			Init(CCityGrid* pcGrid, bool bBlack = false);		//Whether oil smokes black, or grey as wood does.
	void			Kill(void);
	void			AddRooms(CCityBehaviour* pcPeople);			//What burns and what's cooked on in rooms smokes as well.  Before any view has them.

	CCityGrid*		GetGrid(void);
	CCityRooms*		GetRooms(void);			//Only once theirs are added.
	size			NumSources(void) const;
	size			NumInStreet(void) const;
	SSmokeSource*	GetSource(size uiSource);
	SInt32Vec2		GetBlocks(void);
	uint32			GetFirstIn(int32 iBlockX, int32 iBlockY);
	float32			GetNow(SSmokeSource* psSource);
	ERoomExit		FindExit(uint16 uiRoom, SFloat32Vec3 sFrom, SFloat32Vec3* psExit, SSmokeSpread* psSpread);

protected:
	void			FindSources(int32 x, int32 y);
	ESmokeKind		FindKind(int32 x, int32 y, const SCityProp* psProp, uint32 uiOwn);
	void			SetSourceApart(SSmokeSource* psSource);
	void			AddRoomSource(uint32 uiHeat);
	void			AddRoomExit(ERoomExit eExit, uint32 uiWhich, int32 x, int32 y, int32 iStorey, uint16 uiRoom, uint8 uiSide, SFloat32Vec3 sPlace, const SSmokeSpread* psSpread);
	void			AddRoomVent(uint32 uiFan);
	void			AddExitAt(ERoomExit eExit, uint32 uiWhich, uint16 uiRoom, SInt32Vec2 sCell, int32 iLevel, uint32 uiOwn, SFloat32Vec3 sPlace, const SSmokeSpread* psSpread);
	void			AddInBlock(SSmokeSource* psSource);
	SFloat32Vec3	GetWindowPlace(SCityWindow* psWindow, float32 fOut, SSmokeSpread* psSpread);
	SFloat32Vec3	GetFanPlace(SCityFan* psFan, float32 fOut, SSmokeSpread* psSpread);
	SFloat32Vec3	GetWallPlace(int32 x, int32 y, int32 iStorey, uint8 uiSide, float32 fAlong, float32 fUp, float32 fOut);
};


#endif // __SMOKE_SOURCES_H__
