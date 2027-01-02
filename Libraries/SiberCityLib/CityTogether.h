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
#ifndef __CITY_TOGETHER_H__
#define __CITY_TOGETHER_H__
#include "BaseLib/ArrayTemplate.h"
#include "ProceduralLib/BehaviourPlace.h"


class CCityBehaviour;


//Who walks with whom.
struct SCompany
{
	SPlace	sGoal;		//Of the trip that uiWaited is of.
	uint32	uiLed;		//The tick that somebody was last found to be at their side, or they at somebody's,
	uint32	uiWaits;	//and that they last waited, or were waited for.  0 if they don't.
	uint16	uiWaited;	//Ticks.
	uint16	uiSpare;

	void	Init(void);
};


//Those who are on their way to the same place and go there together.
class CCityTogether
{
protected:
	CCityBehaviour*			mpcPeople;	//Who they are.  It has this.
	CArrayTemplate<uint8>	mauiMay;	//By who they are: whether there may be something for them, which several threads look for at a time.

public:
	void		Init(CCityBehaviour* pcPeople);
	void		Kill(void);
	void		Make(void);

	bool		IsSameWay(uint16 uiWho, uint16 uiOther);
	void		Pass(void);

protected:
	bool		IsFreeToJoin(uint16 uiWho);
	bool		IsFreeToFollow(uint16 uiWho, uint16 uiOther);
	void		Consider(uint16 uiWho, uint16 uiOther, uint16* puiNearest, int32* piNearest);
	uint16		FindOfCrew(uint16 uiWho);
	uint16		Find(uint16 uiWho);
	bool		IsLeader(uint16 uiWho, uint16 uiOther);
	void		WaitFor(uint16 uiWho, uint16 uiOther);
	bool		MayJoin(uint16 uiWho);
	static void	ShareMayJoin(void* pvWalking, size uiFrom, size uiEnd);
	SCompany*	Get(uint16 uiWho);
};


#endif // __CITY_TOGETHER_H__

