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
#ifndef __FOUNDING_GANGS_H__
#define __FOUNDING_GANGS_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Int32Vec2.h"


class CCityBehaviour;
struct SFamily;


//The gangs that a city begins with: who's in them, whose streets are whose, their grudges, and the crime families with their fronts.
class CFoundingGangs
{
protected:
	CCityBehaviour*	mpcPeople;

public:
	void	Init(CCityBehaviour* pcPeople);

	void	AddGangs(void);
	void	FillGangs(void);
	void	AddStreets(void);
	void	AddGrudges(void);
	void	AddFamilies(void);

protected:
	void	AddGang(uint8 uiKind, uint16 uiFrom);
	void	AddSlumStreets(uint8 uiGang);
	bool	FindShopStreets(CArrayTemplate<SInt32Vec2>* pasMiddles, SInt32Vec2* psDest);
	void	AddStreetsAround(uint8 uiGang, SInt32Vec2 sMiddle, int32 iSquares);
	bool	FindFront(SFamily* psFamily, uint16* puiBoss);
	uint16	FindWorkshop(void);
};


#endif // __FOUNDING_GANGS_H__

