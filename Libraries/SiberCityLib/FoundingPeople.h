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
#ifndef __FOUNDING_PEOPLE_H__
#define __FOUNDING_PEOPLE_H__
#include "BaseLib/PrimitiveTypes.h"


class CCityBehaviour;
class CCityFounding;
class CPeoplePlan;
struct SPlannedHousehold;


//Who a city begins with: its homes and those who live in them, whom each of them knows and what they own.
class CFoundingPeople
{
protected:
	CCityFounding*	mpcFounding;	//Whose it is.  It has this.
	CCityBehaviour*	mpcPeople;

public:
	void	Init(CCityFounding* pcFounding);

	void	AddDwellings(void);
	void	AddPeople(CPeoplePlan* pcPlan);
	void	AddTie(uint16 uiWho, uint16 uiOther, uint8 uiKind, int16 iLeast, int16 iMost, uint8 uiReason);
	void	AddTies(CPeoplePlan* pcPlan);
	void	AddBelongings(void);

protected:
	uint16	GetNearInNumber(uint16 uiWho, int16 iFar);
	uint16	FindFriend(uint16 uiWho);
	void	AddTiesToBabies(SPlannedHousehold* psHousehold, uint16 uiWho);
	void	AddVehicles(void);
	void	MakeLoans(void);
	void	AddThings(uint16 uiHousehold);
};


#endif // __FOUNDING_PEOPLE_H__

