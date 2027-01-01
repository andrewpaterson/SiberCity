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
#ifndef __FIRE_ESCAPES_H__
#define __FIRE_ESCAPES_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Int32Vec3.h"
#include "CityPlaces.h"
#include "CitySides.h"
#include "CityUnits.h"


class CCityGrid;
class CFootPaths;
class CIndoorWays;


//Stairs down the outside of a building, from a door on each storey, or on most of them, to the ground.
struct SFireEscape
{
	SInt32Vec2	sCell;		//The game cell inside that its doors are in,
	ECitySide	eSide;		//and which side of that it's on.
	SInt32Vec2	sStreet;	//The game cell that whoever has come down it goes on from.
	uint32		uiFirst;	//Where the way there from its foot is in CFireEscapes' masOut,
	uint32		uiPlaces;	//and how many places that's by.
	uint16		uiLot;
	uint32		uiDoors;	//A bit for each storey that it has a door on.  One may have none, if there are only windows by it.
};


//Those that end in a flight to the ground, where there's a way from that to a pavement, an alley or a yard: most end on ground of the building's
//own, that nobody goes to otherwise.  One that ends in a drop ladder isn't among them: it's for burglars (WindowClimbs.h).
//They're gone down by whoever that's a good deal nearer for, or who can't get by on the stairs inside.  Nobody comes in by one, as its doors have no handle outside.
class CFireEscapes
{
protected:
	CCityGrid*					mpcGrid;
	CIndoorWays*				mpcWays;
	CFootPaths*					mpcPaths;
	CArrayTemplate<SFireEscape>	masEscapes;
	CArrayTemplate<SInt32Vec2>	masOut;			//The fine cells that are gone by from their feet.

	//The way out that's being looked for, over whatever ground is round its foot.
	SInt32Vec2					msCorner;
	CArrayTemplate<int32>		maiFrom;		//The fine cell that each was come to from, as FindIndex numbers them, or -1.
	CArrayTemplate<SInt32Vec2>	masQueue;

public:
	void			Init(void);
	void			Kill(void);

	void			Make(CCityGrid* pcGrid, CIndoorWays* pcWays, CFootPaths* pcPaths);

	size			NumEscapes(void) const;
	SFireEscape*	Get(size uiEscape);
	uint16			Find(SInt32Vec2 sCell, ECitySide eSide);
	SPlace			GetInside(size uiEscape, int32 iStorey);
	bool			CanUse(size uiEscape, SPlace sFrom);
	int32			GetFar(size uiEscape, SPlace sFrom);
	uint16			FindNearest(SPlace sFrom);
	void			AddWayIn(CArrayTemplate<SInt32Vec3>* pasDest, size uiEscape);
	void			GetWayDown(CArrayTemplate<SInt32Vec3>* pasDest, size uiEscape, int32 iStorey);

protected:
	void			Add(int32 x, int32 y, ECitySide eWall);
	bool			FindWayOut(SFireEscape* psEscape, SInt32Vec2 sFoot);
	void			AddWayOut(SFireEscape* psEscape, SInt32Vec2 sEnd);
	int32			FindIndex(SInt32Vec2 sFine);
	bool			CanStepTo(SInt32Vec2 sFrom, SInt32Vec2 sTo);
	bool			IsOnSteps(SInt32Vec2 sFine);
	int32			GetHigh(SInt32Vec2 sFine);
	bool			IsClearOnSteps(SInt32Vec2 sFine);
	bool			IsStraight(SInt32Vec2 sFrom, SInt32Vec2 sTo);
};


SInt32Vec3	GetPlaceByWall(SInt32Vec2 sCell, ECitySide eSide, float32 fAlong, float32 fOut, int32 iHigh);
SInt32Vec2	GetFlightFoot(SInt32Vec2 sCell, ECitySide eSide);
void		AddWayUpEscape(CArrayTemplate<SInt32Vec3>* pasDest, SInt32Vec2 sCell, ECitySide eSide, int32 iFoot, int32 iFirst, int32 iStoreys, bool bLadder);


#endif // __FIRE_ESCAPES_H__

