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
#ifndef __CITY_FEUDS_H__
#define __CITY_FEUDS_H__
#include "ProceduralLib/PersonFeuds.h"


class CCityBehaviour;


//The same in a city, where they win and lose streets, and gangs go under and come up.
class CCityFeuds : public CPersonFeuds
{
protected:
	CCityBehaviour*	mpcPeople;	//The same as mpcWorld.

public:
	void	Init(CPersonWorld* pcWorld) override;

	void	Won(uint8 uiWon, uint8 uiLost) override;
	bool	FindRevenge(SOwed* psOwed, SCrime* psDest) override;
	bool	IsGangLeft(uint8 uiGang);
	int32	CountGangsOf(uint8 uiKind, uint16 uiFrom);
	int32	GetStreetsApart(uint8 uiGang, uint8 uiOther, SInt32Vec2* psNearest);
	void	DriveOut(uint8 uiGang, uint8 uiBy);
	void	RaiseGang(uint16 uiSlum);
	uint16	FindSlumForGang(void);
	bool	FindProwl(uint8 uiGang, uint32 uiChance, SInt32Vec2* psDest);
	void	PassFates(void);

protected:
	bool	IsFaceToFace(uint16 uiWho, uint16 uiOther) override;
	void	Glare(uint16 uiWho, uint16 uiAt) override;
	uint16	FindAvenger(uint8 uiGang, uint16 uiOn, uint16 uiNot);
	void	PassFate(uint8 uiGang);
	void	PoachFor(uint8 uiGang);
	bool	IsColourUsed(uint8 uiColour);
};


#endif // __CITY_FEUDS_H__

