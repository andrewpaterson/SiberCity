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
#ifndef __CITY_INVITES_H__
#define __CITY_INVITES_H__
#include "ProceduralLib/BehaviourPlace.h"


class CCityBehaviour;
struct SWant;


//What somebody's been asked along for.  It isn't saved: whoever's at it already goes on with it.
struct SInvite
{
	uint16	uiBy;
	uint16	uiTask;		//BEHAVIOUR_NONE if they haven't.
	uint16	uiShop;		//The area, or BEHAVIOUR_NONE at home.
	uint16	uiUntil;	//The minute that they don't mean to any more,
	bool	bBegun;		//unless they've begun.

	void	Init(void);
};


//Whom somebody asks along to what they're off to do, who's free to go, and who visits whom.
class CCityInvites
{
protected:
	CCityBehaviour*	mpcPeople;	//Who they are.  It has this.

public:
	void		Init(CCityBehaviour* pcPeople);

	SInvite*	Get(uint16 uiWho);
	void		AskAlong(uint16 uiWho);
	bool		Add(uint16 uiWho, uint16 uiOther, uint16 uiTask, uint16 uiShop);
	void		AskAnyPlayer(uint16 uiWho);
	bool		IsFreeToAsk(uint16 uiWho);
	int32		CountCompany(uint16 uiWho, uint16 uiTask);
	bool		IsOver(uint16 uiWho);
	SPlace		GetSeatSide(uint16 uiWho);
	bool		FindWant(uint16 uiWho, SWant* psWant);
	void		FindVisit(uint16 uiWho, SWant* psWant);

protected:
	bool		Ask(uint16 uiWho, uint16 uiOther, uint16 uiTask, uint16 uiShop);
	bool		WouldCome(uint16 uiWho, uint16 uiOther, uint16 uiTask);
};


#endif // __CITY_INVITES_H__

