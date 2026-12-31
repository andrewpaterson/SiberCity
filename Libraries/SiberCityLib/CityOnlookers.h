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
#ifndef __CITY_ONLOOKERS_H__
#define __CITY_ONLOOKERS_H__
#include "ProceduralLib/BehaviourPlace.h"


class CCityBehaviour;
struct SCityTrouble;


//What somebody on their way does about trouble that they've seen.
enum EOnlook
{
	OL_Nothing,
	OL_Watches,		//From a few steps off, once they're there.
	OL_KeepsOff,
	OL_GoesRound,	//They've turned off already.
};


//The last trouble that somebody saw.  It isn't saved.
struct SOnlooker
{
	SPlace	sGoal;		//Where they were going then.
	uint32	uiFrom;		//The tick,
	uint32	uiUntil;	//and the one that they go on at, or 0 while it's not over.
	uint16	uiNumber;	//The trouble's, or TROUBLE_NONE.
	uint8	uiKind;		//ECityTrouble.
	uint8	uiDoes;		//EOnlook.

	void	Init(void);
};


//Trouble as whoever's near it takes it: who keeps off, who stops to look and for how long, and what becomes known of the place.
class CCityOnlookers
{
protected:
	CCityBehaviour*	mpcPeople;	//Who they are.  It has this.

public:
	void		Init(CCityBehaviour* pcPeople);

	void		Pass(void);
	SOnlooker*	Get(uint16 uiWho);
	bool		HasTimeToStand(uint16 uiWho);
	bool		StandStill(uint16 uiWho, SInt32Vec3 sLookAt);
	bool		IsClearToStand(uint16 uiWho);
	uint8		FindShuns(uint16 uiWho);
	void		TellPaths(void);

protected:
	void		FindTroubles(void);
	void		TellTrouble(uint16 uiWho, uint16 uiOther, uint8 uiKind);
	void		NoticeTrouble(uint16 uiWho);
	uint8		Choose(uint16 uiWho, SCityTrouble* psTrouble);
	void		PassOf(uint16 uiWho);
	void		Watch(uint16 uiWho, SCityTrouble* psTrouble);
	void		KeepOff(uint16 uiWho, SCityTrouble* psTrouble);
	void		End(uint16 uiWho);
};


#endif // __CITY_ONLOOKERS_H__

