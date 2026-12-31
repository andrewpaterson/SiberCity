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
#ifndef __CITY_PASTIMES_H__
#define __CITY_PASTIMES_H__
#include "BaseLib/PrimitiveTypes.h"


class CCityBehaviour;
struct SWant;


//What people do out of doors for the fun of it that takes more than a bench: chess, at a table with somebody across from them.
class CCityPastimes
{
protected:
	CCityBehaviour*	mpcPeople;	//Who they are.  It has this.

public:
	void	Init(CCityBehaviour* pcPeople);

	bool	PlaysChess(uint16 uiWho);
	bool	Gardens(uint16 uiWho);
	bool	FindChess(uint16 uiWho, bool bWaited, SWant* psWant);
	void	Pass(void);
	uint32	GetAcross(uint16 uiWho);
	uint16	GetOpponent(uint16 uiWho);
	bool	IsChessOver(uint16 uiWho);
	bool	IsOpponentHere(uint16 uiWho);

protected:
	uint32	GetSpotAcross(uint32 uiSpot);
	uint16	GetPlayerAt(uint32 uiSpot);
};


#endif // __CITY_PASTIMES_H__

