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
#ifndef __CITY_WAITING_H__
#define __CITY_WAITING_H__
#include "ProceduralLib/BehaviourPlace.h"


class CCityBehaviour;
struct SWant;


//Where somebody gave up waiting behind others.
struct SCityJam
{
	SPlace	sTurned;		//Where they were themselves,
	SPlace	sBlocked;		//who was in the way,
	SPlace	sGoal;			//and where they were going.
	bool	bOnStair;		//One of the two was on a stair.
	uint8	uiSpare;
	uint16	uiUntil;		//They don't go back that way before this minute,
	bool	bAvoided;		//if this is so.
	bool	bDoor;			//Nobody let them in: only what's inside is put off.

	void	Init(void);
};


//Those who are held up by others, or stand in a queue: how long each has patience for, what they do when they've none left, and which way they keep off after that.
class CCityWaiting
{
protected:
	CCityBehaviour*	mpcPeople;	//Who they are.  It has this.

public:
	void		Init(CCityBehaviour* pcPeople);

	bool		IsNearlyFedUp(uint16 uiWho);
	void		PassSmokes(void);
	SCityJam*	GetJam(uint16 uiWho);
	void		Pass(void);
	bool		IsLastInLine(uint16 uiWho);
	bool		IsInTheWay(uint16 uiWho);
	void		PassJam(uint16 uiWho);
	bool		IsPastJam(uint16 uiWho, SPlace sPlace);
	bool		IsPutOff(uint16 uiWho, const SWant* psWant);
	void		PutOff(uint16 uiWho, SWant* psWant);

protected:
	uint16		GetPatience(uint16 uiWho);
	void		GiveUp(uint16 uiWho);
	SPlace		GetTaskPlace(uint16 uiWho, uint16 uiTask);
};


#endif // __CITY_WAITING_H__

