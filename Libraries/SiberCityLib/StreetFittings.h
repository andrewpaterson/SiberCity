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
#ifndef __STREET_FITTINGS_H__
#define __STREET_FITTINGS_H__
#include "BuildingBuilder.h"
#include "BusLines.h"
#include "CityTrees.h"
#include "OpenGround.h"
#include "PropPlacer.h"
#include "StreetBuilder.h"


//What the back of something in a street is to.
enum EFittingBack
{
	FB_Kerb,
	FB_Wall,
	FB_Either,		//Whichever lets its front be seen: the city's only looked at from the south east.
};


//What may be put along a pavement or an alley, and how often in each kind of district.
struct SStreetFitting
{
	uint16			uiProp;
	EFittingBack	eBack;
	int32			aiWeights[CD_Max];
};


//Fills a city's streets once its buildings are up: stalls, booths, cabinets and machines along the pavements, skips and
//crates in the alleys, wires on poles, and holes in the roads.  There's always a way past for those who walk.
class CStreetFittings
{
protected:
	CCityLayout*		mpcLayout;
	CStreetBuilder*		mpcStreets;
	CBuildingBuilder*	mpcBuildings;
	CBuildingPlan*		mpcPlan;
	CBusLines*			mpcBuses;
	CCityGrid*			mpcGrid;
	CCityTrees*			mpcTrees;
	CPropPlacer			mcPlacer;
	CArrayTemplate<uint8>	mauiBays;		//By game cell: 1 where a scooter has a place on the pavement.

public:
	void			Init(CCityLayout* pcLayout, CStreetBuilder* pcStreets, CBuildingBuilder* pcBuildings, CBusLines* pcBuses, CCityGrid* pcGrid, CCityTrees* pcTrees);
	void			Kill(void);

	void			PutStops(void);
	void			PutTicketBooths(void);
	void			FitAll(COpenGround* pcOpen, CArrayTemplate<SParkingPlace>* pasBays);

protected:
	bool			PutStopNear(size uiRun, SInt32Vec2 sMiddle, bool bShelter);
	bool			CanStopAt(SInt32Vec2 sCell, ECitySide eSide);
	void			PutByPlatform(SLayoutStation* psStation, int32 iSide, uint16 uiProp);
	bool			IsBoothPlace(int32 x, int32 y, uint16 uiProp);
	bool			IsWayPast(int32 x, int32 y);
	bool			IsByDoor(int32 x, int32 y);
	void			PutStopSign(SInt32Vec2 sCell, ECitySide eSide);
	bool			PutShelter(SInt32Vec2 sCell, ECitySide eSide);
	void			FitPavement(int32 x, int32 y, COpenGround* pcOpen);
	void			FitAlley(int32 x, int32 y);
	void			StringWires(size uiRoad);
	void			StringAt(int32 x, int32 y, ECitySide eKerb);
	void			PutPole(int32 x, int32 y, ECitySide eKerb);
	bool			HasWire(int32 x, int32 y);
	void			DigUp(size uiRoad);
	bool			DigAt(SLayoutRoad* psRoad, int32 iAlong, ECitySide eKerb);
	void			PutScooterBays(CArrayTemplate<SParkingPlace>* pasBays);
	void			PutShopBays(CArrayTemplate<SParkingPlace>* pasBays);
	void			PutBaysTo(ELotUse eUse, int32 iMost, int32 iFar, CArrayTemplate<SParkingPlace>* pasBays);
	bool			PutBayBefore(SLayoutLot* psLot, int32 iRoom, int32 iMostFar, uint8 uiKeptFor, CArrayTemplate<SParkingPlace>* pasBays);
	ECitySide		GetOnlyKerb(int32 x, int32 y);
	bool			IsByBay(int32 x, int32 y, ECitySide eKerb);
	bool			IsScooterWindow(int32 x, int32 y);
	bool			IsRoomForBay(int32 x, int32 y, ECitySide eKerb, int32 iRoom);
	int32			GetBayLong(int32 iRoom, bool bAbreast);
	bool			HasTwoAbreast(int32 x, int32 y, ECitySide eKerb, int32 iRoom);
	void			PutScooterBay(int32 x, int32 y, ECitySide eKerb, int32 iRoom, uint8 uiKeptFor, CArrayTemplate<SParkingPlace>* pasBays);
	bool			IsInBay(int32 x, int32 y);
	bool			PutOnPavement(int32 x, int32 y, ECitySide eBack, uint16 uiProp);
	bool			IsFree(int32 x, int32 y);
	bool			IsBeforeStairs(int32 x, int32 y);
	bool			IsEmpty(int32 x, int32 y);
	bool			IsPlainWall(int32 x, int32 y, ECitySide eSide);
};


const SStreetFitting*	PickStreetFitting(const SStreetFitting* pasFittings, size uiFittings, ECityDistrict eDistrict, int32 iChance);


#endif // __STREET_FITTINGS_H__

