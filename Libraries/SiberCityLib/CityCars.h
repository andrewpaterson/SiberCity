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
#ifndef __CITY_CARS_H__
#define __CITY_CARS_H__
#include "ProceduralLib/BehaviourPlace.h"
#include "BaseLib/Int32Vec2.h"


class CCityBehaviour;


//The cars and scooters that households have: what they're worth, who buys and sells which, who's lent one, and those that are towed off the road.
class CCityCars
{
protected:
	CCityBehaviour*	mpcPeople;	//Who they are.  It has this.

public:
	void	Init(CCityBehaviour* pcPeople);

	uint16	GetCost(uint16 uiHousehold);
	bool	IsFarToWork(uint16 uiHousehold);
	uint16	GetToSell(uint16 uiHousehold);
	bool	IsAnyToSell(uint16 uiHousehold);
	int32	GetBudget(uint16 uiHousehold);
	bool	IsTimeToBuy(uint16 uiHousehold);
	uint16	FindAt(uint16 uiDealer, uint16 uiHousehold, int32 iMost);
	bool	IsDealtWith(uint16 uiWho, uint16 uiTask, uint16 uiDealer);
	uint16	GetDealerFor(uint16 uiWho);
	bool	IsToDealer(uint16 uiWho, SInt32Vec2 sTo);
	bool	Sell(uint16 uiWho);
	bool	Buy(uint16 uiWho);
	void	StockShops(void);
	void	Lend(void);
	void	ClearRoads(void);
	void	Tow(uint16 uiVehicle, uint16 uiTo);

protected:
	uint16	GetCostOf(uint16 uiVehicle);
	int32	NumFarToGo(uint16 uiHousehold, uint8 uiYoungest);
	bool	IsToSpare(uint16 uiVehicle);
	uint16	FindToBorrow(uint16 uiHousehold);
	void	PassLent(uint16 uiVehicle);
	bool	IsCrewOut(uint16 uiVehicle);
};


#endif // __CITY_CARS_H__

