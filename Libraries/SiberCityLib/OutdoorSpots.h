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
#ifndef __OUTDOOR_SPOTS_H__
#define __OUTDOOR_SPOTS_H__
#include "CityGrid.h"
#include "FootPaths.h"
#include "RoomSpots.h"


struct SPlaything;


//A thing that's used out of doors: a bench, or a vending machine.
struct SOutdoorKind
{
	SSpotKind	sKind;
	uint8		uiBack;			//How many quarters round from the way that it's turned its back is.
	bool		bTable;			//It's sat at with that over it, and got on to from behind.
	uint8		uiNear;			//Quarters of a fine cell nearer than its middle to the thing's own back, for what's at the side of it.
};


#define STALL_EATERS	3


//Somewhere at a stall, in quarters of a fine cell: along it from its left as whoever serves sees it, out from its back and up.
struct SStallPlace
{
	uint8	uiAlong;
	uint8	uiOut;
	uint8	uiHigh;
	uint8	uiUse;		//ESpotUse.
};


//A thing in the street that food's sold from.
struct SStallKind
{
	uint16		uiProp;			//The first of its two parts, if it has two.
	uint8		uiLong;			//Quarters of a fine cell.
	uint8		uiAmount;		//Of the hunger of whoever eats there.
	SStallPlace	sServes;		//Where whoever serves does it.
	SStallPlace	asEats[STALL_EATERS];	//SU_Floor for none.
};


//The benches, the vending machines and what children play on in a city's yards, parks and streets, as places to sit and to eat, its food stalls, and its stations' ticket booths.
//The gardens and the seats on its roofs too, which are out of doors but got to through their buildings.
class COutdoorSpots
{
protected:
	CCityGrid*		mpcGrid;
	CFootPaths*		mpcPaths;

public:
	void	Init(CCityGrid* pcGrid, CFootPaths* pcPaths);
	void	Kill(void);

	void	Find(CArrayTemplate<SRoomSpot>* pasDest);
	void	FindAt(CArrayTemplate<SRoomSpot>* pasDest, int32 x, int32 y);
	void	FindOnRoofs(CArrayTemplate<SRoomSpot>* pasDest, CIndoorWays* pcWays);
	void	FindStalls(CArrayTemplate<SRoomSpot>* pasDest);

protected:
	void	AddThing(CArrayTemplate<SRoomSpot>* pasDest, const SOutdoorKind* psOutdoor, uint8 uiTurn, SInt32Vec3 sCorner);
	void	AddPlant(CArrayTemplate<SRoomSpot>* pasDest, uint16 uiProp, uint8 uiTurn, SInt32Vec3 sCorner);
	void	AddOnRoof(CArrayTemplate<SRoomSpot>* pasDest, CIndoorWays* pcWays, const SSpotKind* psKind, uint8 uiTurn, SInt32Vec3 sCorner, int32 iStorey);
	bool	FindStandOnRoof(CIndoorWays* pcWays, SInt32Vec2 sNear, ECitySide eSide, int32 iStorey, SPlace* psDest);
	void	AddPlaything(CArrayTemplate<SRoomSpot>* pasDest, const SPlaything* psPlaything, uint8 uiTurn, SInt32Vec3 sHome);
	void	AddBooth(CArrayTemplate<SRoomSpot>* pasDest, uint8 uiTurn, SInt32Vec3 sHome);
	void	AddStall(CArrayTemplate<SRoomSpot>* pasDest, const SStallKind* psKind, uint8 uiTurn, SInt32Vec3 sHome);
	bool	FindStallEnd(const SStallKind* psKind, uint8 uiTurn, SInt32Vec3 sHome, SInt32Vec2* psStand, SInt32Vec3* psBody);
	bool	FindStand(SInt32Vec2 sNear, ECitySide eSide, SInt32Vec2* psDest, bool bPrison = false);
};


bool		IsUsedOutdoors(uint16 uiProp);
bool		IsTended(uint16 uiProp);
SInt32Vec3	GetAtStall(SInt32Vec3 sHome, uint8 uiTurn, int32 iAlong, int32 iOut, int32 iHigh);	//In WALK_UNITS, from quarters of a fine cell on a thing at sHome.


#endif // __OUTDOOR_SPOTS_H__

