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
#ifndef __CITY_BURGLARIES_H__
#define __CITY_BURGLARIES_H__
#include "ProceduralLib/PersonBurglaries.h"


struct SWindowClimb;
class CCityBehaviour;


//The same in a city: whose home is worth it, how somebody gets in, by its door or a window, and what's done about that afterwards.
class CCityBurglaries : public CPersonBurglaries
{
protected:
	CCityBehaviour*	mpcPeople;	//The same as mpcWorld.

public:
	void	Init(CPersonWorld* pcWorld) override;

	uint32	FindWindowInto(uint16 uiUnit, SWindowClimb* psDest);
	uint8	FindWayIn(SCrime* psCrime) override;
	uint16	FindWhoHears(SCrime* psCrime) override;
	void	MakeSafe(uint16 uiWhat, uint16 uiHow) override;
	bool	Find(SCrime* psDest);
	SPlace	GetOutsideOf(uint16 uiArea);
	bool	FindClimbOf(uint16 uiWho, SPlace sFrom, SPlace sTo, SWindowClimb* psDest);
	SPlace	GetOutsideFor(SCrime* psCrime);
	SPlace	FindWhereKept(uint16 uiArea);
	bool	HasBrokenIn(uint16 uiWho, uint16 uiUnit);

protected:
	int32	GetWorthBurgling(uint16 uiArea);
	bool	HasOwnDoor(uint16 uiUnit);
	bool	IsHomeToBurgle(uint16 uiDwelling);
	bool	IsShopToBurgle(uint16 uiShop);
	void	MakeWindowsSafe(uint16 uiWhat);
	void	BarWindows(uint16 uiUnit);
	uint16	FindPartner(SCrime* psCrime, CArrayTemplate<uint16>* pauiProne);
};


#endif // __CITY_BURGLARIES_H__

