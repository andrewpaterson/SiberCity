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


//A thing that's used out of doors: a bench, or a vending machine.
struct SOutdoorKind
{
	uint16	uiProp;
	bool	bFacesTurn;		//Its front's the way that it's turned, or else its back is.
	uint8	uiUse;			//ESpotUse.
	uint16	uiTask;			//These are as SSpotKind has them.
	uint8	uiNeed;
	uint8	uiAmount;
	uint8	uiPlaces;
	uint8	uiApart;
	uint8	uiOut;
};


//The benches and the vending machines in a city's yards, parks and streets, as places to sit and to eat.
class COutdoorSpots
{
protected:
	CCityGrid*		mpcGrid;
	CFootPaths*		mpcPaths;

public:
	void	Init(CCityGrid* pcGrid, CFootPaths* pcPaths);
	void	Kill(void);

	void	Find(CArrayTemplate<SRoomSpot>* pasDest);

protected:
	void	AddThing(CArrayTemplate<SRoomSpot>* pasDest, const SOutdoorKind* psKind, uint8 uiTurn, SInt32Vec3 sCorner);
	bool	FindStand(SInt32Vec2 sNear, ECitySide eSide, SInt32Vec2* psDest);
};


#endif // __OUTDOOR_SPOTS_H__

