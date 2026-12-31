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
#ifndef __CITY_OWNING_H__
#define __CITY_OWNING_H__
#include "ProceduralLib/BehaviourPlace.h"
#include "CityOwners.h"


class CCityBehaviour;
struct SCityProp;
struct SOwner;


//Whose everything in the city is, from who has its lots, its shops and its homes now, and who may use it.
class CCityOwning
{
protected:
	CCityBehaviour*	mpcPeople;	//Who they are.  It has this.

public:
	void		Init(CCityBehaviour* pcPeople);

	SOwner		GetOfLot(uint16 uiLot);
	SOwner		GetSellerOfHome(uint16 uiHome);
	SOwner		GetOfArea(uint16 uiArea);
	SOwner		GetAt(SPlace sPlace);
	SOwner		GetOfVehicle(uint16 uiVehicle);
	uint16		FindLotOfProp(SInt32Vec2 sCell, uint16 uiProp);
	SOwner		GetOfProp(SInt32Vec2 sCell, const SCityProp* psProp);
	SPlace		GetPlaceOfProp(SInt32Vec2 sCell, const SCityProp* psProp);
	EWhoMayUse	GetWhoMayUse(uint16 uiArea, bool bWork);

protected:
	SOwner		FindResident(SOwner sOwner, uint16 uiHome);
	SOwner		GetOfRoom(uint16 uiRoom);
	SOwner		FindOfSign(SInt32Vec2 sCell, uint16 uiLot);
	SOwner		FindOfStall(SInt32Vec2 sCell);
};


#endif // __CITY_OWNING_H__

