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
#ifndef __CITY_ON_CALL_H__
#define __CITY_ON_CALL_H__
#include "BaseLib/PrimitiveTypes.h"


class CCityBehaviour;
struct SStepAt;


//How those pass the time who wait at work to be sent for, as medics, enforcers and drivers do: near where they're telephoned or have a
//radio, they stroll a little, look about and sit down.
class CCityOnCall
{
protected:
	CCityBehaviour*	mpcPeople;	//Who they are.  It has this.

public:
	void	Init(CCityBehaviour* pcPeople);

	bool	IsWaiting(uint16 uiWho);
	void	FindNear(uint16 uiWho, SStepAt* psAt);
	void	FindSeatNear(uint16 uiWho, SStepAt* psAt);

protected:
	bool	IsSentFor(uint16 uiWho);
	void	FindNearInRoom(uint16 uiWho, uint16 uiRoom, SStepAt* psAt);
};


#endif // __CITY_ON_CALL_H__

