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
#ifndef __CITY_CHILDREN_H__
#define __CITY_CHILDREN_H__
#include "ProceduralLib/BehaviourPlace.h"


class CCityBehaviour;
struct SStepAt;
struct SWant;


//Children who are out with a parent, or who are played with and put to bed: who's brought along, where a family goes, and when they all go on or home.
class CCityChildren
{
protected:
	CCityBehaviour*	mpcPeople;	//Who they are.  It has this.

public:
	void		Init(CCityBehaviour* pcPeople);

	void		Pass(void);
	bool		IsChildrensDriver(uint16 uiVehicle, uint16 uiDriver);
	static bool	IsTaskWithChild(uint16 uiTask);
	static bool	IsAlongTask(uint16 uiTask);
	bool		IsDoneOut(uint16 uiWho);
	bool		IsComing(uint16 uiVehicle, uint16 uiDriver);
	bool		HasToBring(uint16 uiWho);
	void		SatAlong(uint16 uiWho);
	bool		IsTakingOut(uint16 uiWho);
	void		FindOuting(uint16 uiWho, SWant* psWant);
	bool		FindFarPark(uint16 uiWho, SStepAt* psAt);
	bool		TurnTo(uint16 uiVehicle, uint16 uiWho);
	void		FindFamily(uint16 uiWho, SWant* psWant);
	bool		HasAlong(uint16 uiWho);
	bool		IsChildIn(uint16 uiHousehold);
	uint8		FindToy(uint16 uiWho);

protected:
	void		PassOf(uint16 uiVehicle, uint16 uiDriver, uint16 uiChild);
	bool		MayBring(uint16 uiVehicle, uint16 uiChild);
	static bool	IsTaskOut(uint16 uiTask);
	static bool	IsMealOut(uint16 uiTask);
	bool		IsSettingOut(uint16 uiWho);
	bool		IsChildSettingOut(uint16 uiDriver, uint16 uiChild);
	bool		IsFetched(uint16 uiWho, uint16 uiChild);
	bool		IsBroughtBy(uint16 uiWho, uint16 uiChild);
	bool		IsAnyBroughtBy(uint16 uiWho);
	bool		MayComeAlong(uint16 uiChild);
	bool		Bring(uint16 uiWho, uint16 uiChild);
	uint16		FindOutingVehicle(uint16 uiWho);
	static bool	IsPastime(uint16 uiTask);
	bool		IsOutingTo(uint16 uiWho, uint16 uiVehicle, SInt32Vec2 sTo);
	bool		FindFarMeal(uint16 uiWho, uint16 uiVehicle, SWant* psWant);
	bool		FindFarFriend(uint16 uiWho, uint16 uiVehicle, SWant* psWant);
	void		FindPlay(uint16 uiWho, SWant* psWant);
	bool		IsSeenTo(uint16 uiWho, uint16 uiChild);
};


#endif // __CITY_CHILDREN_H__

