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
#ifndef __CITY_DOORS_H__
#define __CITY_DOORS_H__
#include "BaseLib/ArrayTemplate.h"
#include "ProceduralLib/BehaviourPlace.h"


class CCityBehaviour;


//Why somebody can open a door, whichever's the first that's so.
enum EKnownDoor
{
	KD_Not,
	KD_NoLock,		//As anybody can.
	KD_Lives,
	KD_Works,		//Or goes to school there.
	KD_GoesThrough,	//To get to where they live or work.
	KD_Told,
	KD_Toilet,		//They serve at a stall, and use the one there.
	KD_Sleeps,		//In another room of a building of pods or bunks, which has the one code.
	KD_Caretaker,
	KD_LetIn,		//The police and medics are, by caretakers.
	KD_Partner,		//Who lives there.
	KD_MovesIn,		//They're about to.
	KD_BrokeIn,		//They've got it open without.
};


//Whom a door that's locked opens for, and what those do whom it doesn't: they know its code or have been told it, or they knock, and turn back if nobody comes.
class CCityDoors
{
protected:
	CCityBehaviour*	mpcPeople;	//Who they are.  It has this.

public:
	void		Init(CCityBehaviour* pcPeople);

	uint16		GetUnitAt(SPlace sPlace);
	EKnownDoor	GetKnownDoor(uint16 uiWho, uint16 uiUnit);
	bool		KnowsCode(uint16 uiWho, uint16 uiUnit);
	bool		IsLetInAnywhere(uint16 uiWho);
	void		FindKnownDoors(uint16 uiWho, CArrayTemplate<uint16>* pauiDest);
	bool		IsAnyoneUp(uint16 uiUnit);
	bool		IsLeftOpen(uint16 uiUnit);
	bool		IsLocked(uint16 uiUnit);
	bool		MustKnock(uint16 uiUnit);
	void		ComeTo(uint16 uiWho, SPlace sFrom, SPlace sTo);
	void		Pass(void);
	bool		TurnHome(uint16 uiWho);
	void		TellCode(uint16 uiWho);
	void		TellFriends(void);
	void		ShutOut(uint16 uiWho, uint16 uiHousehold);

protected:
	uint16		GetUnitOfWork(uint16 uiWho);
	EKnownDoor	GetOwnDoor(uint16 uiWho, uint16 uiUnit);
	uint16		GetToiletAtWork(uint16 uiWho);
	uint16		GetUnitOfToilet(uint16 uiWho);
	bool		IsArranged(uint16 uiWho, uint16 uiUnit);
	uint16		GetOtherOfCouple(uint16 uiWho);
	void		AddKnownDoor(uint16 uiUnit, CArrayTemplate<uint16>* pauiDest);
	uint16		FindKnock(uint16 uiWho, SPlace sFrom, SPlace sTo);
	bool		IsAnswered(uint16 uiWho, uint16 uiUnit);
	void		GiveUp(uint16 uiWho);
};


#endif // __CITY_DOORS_H__

