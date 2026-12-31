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
#ifndef __CITY_MEALS_H__
#define __CITY_MEALS_H__
#include "ProceduralLib/BehaviourPlace.h"


class CChooser;
class CCityBehaviour;
struct SWant;


//Where somebody eats: at home, in a shop, or at a vending machine in the street, and what they have before they set off and before bed.
class CCityMeals
{
protected:
	CCityBehaviour*	mpcPeople;	//Who they are.  It has this.

public:
	void	Init(CCityBehaviour* pcPeople);

	void	LookFor(uint16 uiWho, CChooser* pcChooser);
	void	FindSnack(uint16 uiWho, SWant* psWant);
	void	LookByStall(uint16 uiWho, uint16 uiStall, CChooser* pcChooser);
	uint32	FindStreetMachine(uint16 uiWho);
	void	FindSupper(uint16 uiWho, SWant* psWant);
	void	FindBreakfast(uint16 uiWho, SWant* psWant);
	uint16	GetMinutesFirst(uint16 uiWho);
	void	FindToiletFirst(uint16 uiWho, SWant* psWant);

protected:
	void	LookAt(uint16 uiWho, CChooser* pcChooser, uint32 uiOffer, uint32* puiNearest, uint16* puiLeast);
	uint32	FindStall(uint16 uiWho, int32 iFarMost);
	bool	HasFoodAtHome(uint16 uiWho);
	bool	GoesFirst(uint16 uiWho);
	void	EatFirst(uint16 uiWho, SWant* psWant);
	bool	IsAtStall(uint16 uiWho);
	bool	IsHoldingOn(uint16 uiWho);
};


#endif // __CITY_MEALS_H__

