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
#ifndef __CITY_WEAPONS_H__
#define __CITY_WEAPONS_H__
#include "ProceduralLib/PersonWeapons.h"


class CCityBehaviour;


//The same in a city: who has which weapon and why, how far off a shot's heard, what it hits, and who can't run from it where they are.
class CCityWeapons : public CPersonWeapons
{
protected:
	CCityBehaviour*	mpcPeople;	//The same as mpcWorld.

public:
	void	Init(CPersonWorld* pcWorld) override;

	bool	IsWithChild(uint16 uiVehicle, uint16 uiDriver);
	bool	IsWithChild(uint16 uiWho) override;
	uint8	GetKept(uint16 uiWho);
	uint8	GetWanted(uint16 uiWho);
	bool	IsFor(uint16 uiWho, uint8 uiThing);
	void	StockShops(void);
	uint8	GetBeatenOf(void) override;
	int32	GetShotFar(uint16 uiWho, uint16 uiAt) override;
	bool	IsShotClear(uint16 uiWho, uint16 uiAt) override;
	bool	MayTakeFright(uint16 uiWho) override;
	bool	IsRegistered(uint32 uiItem) override;
	SPlace	GetBackFrom(uint16 uiWho, uint16 uiFrom);
	uint8	GetInHand(uint16 uiWho) override;

protected:
	void	StockShop(uint16 uiShop);
	void	LeaveMarks(uint16 uiWho, uint16 uiAt, uint8 uiShots) override;
	void	Fired(uint16 uiWho, uint16 uiAt, uint8 uiWeapon) override;
	int32	GetHeardFar(uint16 uiWho, uint16 uiOther) override;
};


#endif // __CITY_WEAPONS_H__

