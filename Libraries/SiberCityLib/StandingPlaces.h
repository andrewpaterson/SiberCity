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
#ifndef __STANDING_PLACES_H__
#define __STANDING_PLACES_H__
#include "BaseLib/DataOnDisk.h"
#include "BaseLib/HashMapTemplate.h"
#include "CityHomes.h"
#include "CityTraffic.h"
#include "FootPaths.h"
#include "IndoorWays.h"


class CFileReader;
class CFileWriter;


#define STANDING_NOBODY		0xffff
#define STAND_WIDE			4		//Fine cells between one who stands and the next if there's room for it,
#define STAND_APART			3		//which two bodies need so as not to touch,
#define STAND_PACKED		2		//and where there's no room for that.


//What's around the place that somebody was last asked about.
struct SStandingBy
{
	SPlace	sPlace;
	uint8	uiWall;		//ECitySide that the nearest wall's to, CS_Max if there's none near.
	uint8	uiFar;		//How many fine cells it is to the one before it.
	uint8	uiFloor;	//A bit for each side that there's floor to stand on at.
	bool	bKnown;
};


//Where one of the people stands.
struct SStandingPlace
{
	SPlace		sPlace;
	bool		bMine;		//Whether it's theirs.  If not they've none.
	uint8		uiSettled;	//How far from others they've looked for one: they stay there, however near those come.
	uint16		uiSpare;
	uint32		uiSince;	//The tick that they took it.
	SStandingBy	sBy;		//It isn't worked out again until they stand elsewhere.
};

DATA_OF_FIXED_WIDTH(SStandingPlace, 20);


//Who stands where, so that each has a place of their own: three fine cells from anybody else's, or two where it's crowded, clear of doorways and of the floor
//in front of whatever's used.  A place is somebody's from when they've come to it, or mean to, until they go somewhere else.
class CStandingPlaces
{
protected:
	CIndoorWays*						mpcWays;
	CFootPaths*							mpcPaths;
	CCityTraffic*						mpcTraffic;		//NULL if there's none.
	CHashMapTemplate<SPlace, uint16>	mcWhos;			//By place.
	CHashMapTemplate<SPlace, uint32>	mcFronts;		//A spot that somebody stands at to use it, by place.
	CArrayTemplate<SStandingPlace>		masStanders;	//By person.
	uint32								muiTick;		//Now.

public:
	void		Init(void);
	void		Kill(void);
	bool		Write(CFileWriter* pcFile);
	bool		Read(CFileReader* pcFile);		//Once it's made.

	void		Make(CCityHomes* pcHomes, CIndoorWays* pcWays, CFootPaths* pcPaths, CCityTraffic* pcTraffic, size uiPeople);

	bool		Take(uint16 uiWho, SPlace sPlace);
	void		SetTick(uint32 uiTick);
	uint32		GetStood(uint16 uiWho);
	void		Leave(uint16 uiWho);
	bool		GetMine(uint16 uiWho, SPlace* psDest);
	uint16		GetWho(SPlace sPlace);
	bool		IsFront(SPlace sPlace);
	bool		CanStand(SPlace sPlace);
	bool		IsOnCrossing(SPlace sPlace);
	bool		IsFreeOfOthers(uint16 uiWho, SPlace sPlace, int32 iApart = STAND_PACKED);
	void		Settle(uint16 uiWho, int32 iApart);
	bool		IsSettled(uint16 uiWho, int32 iApart);
	bool		FindFree(uint16 uiWho, SPlace sNear, SPlace* psDest, int32 iBeside = 0);
	bool		FindWall(uint16 uiWho, SPlace sPlace, uint8* puiSide, int32* piFar);
	bool		CanStep(uint16 uiWho, SPlace sPlace, uint8 uiSide);
	bool		IsOutOfTheWay(SPlace sPlace, uint16 uiRoom);

protected:
	bool		IsClear(uint16 uiWho, SPlace sPlace, uint16 uiRoom, int32 iApart);
	bool		FindApart(uint16 uiWho, SPlace sNear, SPlace* psDest, int32 iFirst, int32 iLast, int32 iApart, bool bWall);
	bool		IsByWall(SPlace sPlace);
	SStandingBy*	GetBy(uint16 uiWho, SPlace sPlace);
	SPlace		GetBeforeWall(SStandingBy* psBy);
	void		LookToSide(SPlace sPlace, uint8 uiSide, SStandingBy* psDest);
};


#endif // __STANDING_PLACES_H__

