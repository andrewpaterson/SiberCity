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
#ifndef __CITY_ESTATE_H__
#define __CITY_ESTATE_H__
#include "ProceduralLib/PersonEstate.h"


class CCityBehaviour;


//The same in a city: who has their shop, their firm and their car, what newcomers are called, and which station they come and go by.
class CCityEstate : public CPersonEstate
{
protected:
	CCityBehaviour*	mpcPeople;	//The same as mpcWorld.

public:
	bool	FindOutside(uint16 uiDwelling, SPlace* psDest) override;
	void	Init(CPersonWorld* pcWorld) override;

	void	HouseholdEmptied(uint16 uiHousehold, uint16 uiInto) override;
	void	HasGone(uint16 uiWho) override;
	uint32	GetGiven(uint16 uiWho);
	bool	FindStation(uint16 uiWho, SPlace* psDest) override;

protected:
	void	HasLeft(uint16 uiWho, uint16 uiHeir) override;
	void	NameDead(uint16 uiWho, SDead* psDead) override;
	void	HasCome(uint16 uiWho, uint16 uiFirst) override;
	uint16	FindCarless(uint16 uiHousehold);
	void	SellCarLeft(uint16 uiVehicle, uint16 uiHousehold);
	void	ForgetPlans(uint16 uiWho);
	void	LeavePlace(uint16 uiArea, uint16 uiHeir);
	bool	LeaveCorporation(uint16 uiCorporation, uint16 uiWho, uint16 uiHeir);
	void	EmptyHolder(uint32 uiHolder);
};


uint32	GetGivenOfDead(const SDead* psDead);
uint8	GetBuildOfDead(const SDead* psDead);	//EPersonBuild, or PB_Max if it isn't known.


#endif // __CITY_ESTATE_H__

