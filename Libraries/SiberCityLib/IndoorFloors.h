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
#ifndef __INDOOR_FLOORS_H__
#define __INDOOR_FLOORS_H__
#include "BaseLib/ArrayTemplate.h"
#include "CityPlaces.h"
#include "RoomFloor.h"


class CIndoorWays;


#define INDOOR_ROWS			256		//A storey that's walked on is kept in one of these rows, by which it is,
#define INDOOR_BESIDE		4		//with the others of that row that were walked on last.


//A storey that's kept.
struct SIndoorFloor
{
	CRoomFloor	cFloor;
	uint32		uiUsed;		//When it last was, 0 if there's none.
};


//The storeys that were walked on last, each as a floor that ways are found over.  Any other's made when it's asked for, in the place of the one of its row that
//was longest ago.
class CIndoorFloors
{
protected:
	CIndoorWays*					mpcWays;	//Whose it is.  It has this.
	CFloorPatterns					mcPatterns;	//All the storeys'.
	CArrayTemplate<SIndoorFloor>	masFloors;	//INDOOR_BESIDE for each of INDOOR_ROWS.
	uint32							muiUses;

public:
	void		Init(CIndoorWays* pcWays);
	void		Kill(void);

	void		Make(void);

	CRoomFloor*	Get(size uiLot, int32 iStorey);
	bool		CanStand(SPlace sPlace);
	SPlace		GetStandNear(size uiLot, SPlace sPlace);
};


#endif // __INDOOR_FLOORS_H__

