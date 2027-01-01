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
#ifndef __CITY_OUTDOORS_H__
#define __CITY_OUTDOORS_H__
#include "ProceduralLib/BehaviourPlace.h"
#include "BaseLib/Int32Vec2.h"


#define KEEPER_ROUND	7		//Game cells from their post that whoever keeps a park sees to what grows.


class CCityBehaviour;
struct SRoomSpot;
struct SStepAt;
struct SWant;


//What people do out of doors with time on their hands: a walk, a bench in the park, their own yard, and children who play out.
class CCityOutdoors
{
protected:
	CCityBehaviour*	mpcPeople;	//Who they are.  It has this.

public:
	void		Init(CCityBehaviour* pcPeople);

	void		FindWant(uint16 uiWho, SWant* psWant);
	bool		IsMindedToGoOut(uint16 uiWho, uint32 uiOneIn);
	bool		FindBench(uint16 uiWho, SWant* psWant);
	uint32		FindSpot(uint16 uiWho, uint16 uiTask, SInt32Vec2 sFrom, int32 iPast, int32 iMost, bool bTable = false);
	SInt32Vec2	GetAnyNear(SInt32Vec2 sCell, int32 iFar);
	bool		FindStroll(uint16 uiWho, SStepAt* psAt);
	bool		FindPlayOn(uint16 uiWho, SWant* psWant);
	void		FindNextPlaything(uint16 uiWho, SStepAt* psAt);
	void		FindNextPlant(uint16 uiWho, SStepAt* psAt);
	bool		FindYard(uint16 uiWho, SStepAt* psAt);
	bool		FindPlace(uint16 uiWho, SInt32Vec2 sCell, SStepAt* psAt);

protected:
	bool		FindNear(uint16 uiWho, uint16 uiTask, SWant* psWant);
	void		FindNextSpot(uint16 uiWho, uint16 uiTask, SInt32Vec2 sMiddle, int32 iFar, SStepAt* psAt);
	bool		MayUse(uint16 uiWho, SRoomSpot* psSpot);
	bool		MayGoUpTo(uint16 uiWho, SRoomSpot* psSpot);
	uint16		FindPlayingOut(uint16 uiWho);
};


#endif // __CITY_OUTDOORS_H__

