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
#ifndef __SERVICE_PARKING_H__
#define __SERVICE_PARKING_H__
#include "BuildingBuilder.h"
#include "PropPlacer.h"


//Stands the city's own vehicles where they belong: police cars at the police stations, ambulances at the hospitals and
//rubbish trucks at the depots, in what's left open of their lots, side by side with their noses to the front.  It's done
//once the ground has its heights, and before anything but the bus stops is put there.  The kerbs outside are CStreetBuilder's.
class CServiceParking
{
protected:
	CCityLayout*		mpcLayout;
	CBuildingBuilder*	mpcBuildings;
	CCityGrid*			mpcGrid;
	CCityRooms*			mpcRooms;
	CPropPlacer			mcPlacer;

public:
	void	Init(CCityLayout* pcLayout, CBuildingBuilder* pcBuildings, CCityGrid* pcGrid, CCityRooms* pcRooms);
	void	Kill(void);

	size	ParkAll(void);

protected:
	uint8	GetKind(size uiLot);
	bool	HasDepot(size uiLot);
	size	ParkIn(size uiLot, uint8 uiKind);
	bool	IsWayOut(SInt32Vec2 sNose, ECitySide eFront);
	bool	IsPavementClear(SInt32Vec2 sNose, ECitySide eFront);
	void	Park(SInt32Vec2 sNose, uint16 uiNose, ECitySide eSide);
	bool	IsClear(int32 x, int32 y, size uiLot, uint16 uiProp, uint8 uiTurn);
	bool	IsBesideAnother(int32 x, int32 y);
};


uint8	GetServiceVehicle(ELotUse eUse);
bool	IsBeforeServiceVehicle(CCityLayout* pcLayout, CCityGrid* pcGrid, int32 x, int32 y);


#endif // __SERVICE_PARKING_H__

