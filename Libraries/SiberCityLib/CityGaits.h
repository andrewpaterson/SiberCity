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
#ifndef __CITY_GAITS_H__
#define __CITY_GAITS_H__
#include "BaseLib/PrimitiveTypes.h"


class CCityBehaviour;


//How somebody goes about the streets: how fast and for how long, on which side of the pavement, and whether they'd sooner be in the road.
class CCityGaits
{
protected:
	CCityBehaviour*	mpcPeople;	//Who they are.  It has this.

public:
	void	Init(CCityBehaviour* pcPeople);

	uint16	GetBreathRested(uint16 uiWho);
	uint16	GetBreathMost(uint16 uiWho);
	bool	IsMindedToJog(uint16 uiWho);
	bool	FindJogHome(uint16 uiWho, SPlace* psVia);
	uint8	FindHaste(uint16 uiWho);
	void	PassHaste(void);
	bool	IsHurried(uint16 uiWho);
	int32	FindKeep(uint16 uiWho);
	bool	IsKeptOffRoad(uint16 uiWho);
	uint8	FindCutsFrom(uint16 uiWho);
	uint8	FindRoadFrom(uint16 uiWho);

protected:
	bool	IsJogger(uint16 uiWho);
	bool	IsLateForPost(uint16 uiWho, uint16 uiLeft);
};


#endif // __CITY_GAITS_H__

