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
#ifndef __CITY_APPOINTMENTS_H__
#define __CITY_APPOINTMENTS_H__
#include "ProceduralLib/BehaviourPlace.h"
#include "BaseLib/Int32Vec2.h"


class CCityBehaviour;
struct SStepAt;
struct SWant;


//A friend that somebody's to meet later in the day, and each of the two has the other's.
struct SAppointment
{
	uint16		uiWith;		//BEHAVIOUR_NONE if there's none.
	uint16		uiTask;		//What they go in for, or BEHAVIOUR_NONE if they only talk where they meet.
	uint16		uiShop;		//Where, or BEHAVIOUR_NONE.
	uint16		uiSpare;
	SInt32Vec2	sCell;		//The game cell that they meet in, out of doors.
	uint16		uiAt;		//The minute that they said,
	uint16		uiMet;		//and the one that they met in.
	bool		bMet;
	bool		bIn;		//They've begun what they met for.
	bool		bCounted;	//It's done them good.
	uint8		uiSpareToo;

	void	Init(void);
};


//Minutes to where somebody could meet a friend.
struct SMeetWays
{
	uint16	uiFromHome;
	uint16	uiFromPost;
	uint16	uiToPost;	//From home.
};


//Friends who both work, and so are seldom free at the same time, settle in the morning when and where they'll meet that day.
class CCityAppointments
{
protected:
	CCityBehaviour*	mpcPeople;	//Who they are.  It has this.

public:
	void			Init(CCityBehaviour* pcPeople);

	SAppointment*	Get(uint16 uiWho);
	bool			HasMet(uint16 uiWho, uint16 uiOther);
	void			Pass(void);
	int32			GetMinutesToSetOut(uint16 uiWho);
	bool			IsTimeToGetUp(uint16 uiWho);
	bool			IsKeptFromMeeting(uint16 uiWho, uint32 uiOffer);
	void			Settle(uint16 uiWho);
	void			FindWant(uint16 uiWho, SWant* psWant);
	bool			FindMeeting(uint16 uiWho, SStepAt* psAt);
	void			PassOf(uint16 uiWho);

protected:
	bool			IsWaiting(uint16 uiWho);
	bool			MayMeet(uint16 uiWho);
	void			Arrange(uint16 uiWho);
	uint16			FindNearestToPair(uint16 uiWho);
	bool			SettleToMeet(uint16 uiWho, uint16 uiOther);
	bool			FindMeetingPlace(uint16 uiWho, uint16 uiOther, SAppointment* psDest);
	bool			IsNearToMeet(uint16 uiWho, SInt32Vec2 sCell);
	uint16			FindShopBetween(uint16 uiWho, uint16 uiOther, uint8 uiService);
	uint16			FindNextShopBetween(SInt32Vec2 sOne, SInt32Vec2 sOther, uint8 uiService, int32* piLast);
	bool			FindMeetingTime(uint16 uiWho, uint16 uiOther, SAppointment* psDest);
	void			FindMeetWays(uint16 uiWho, SPlace sPlace, SMeetWays* psDest);
	bool			IsFreeToMeet(uint16 uiWho, const SMeetWays* psWays, uint16 uiMinute);
	bool			IsToBeOpen(uint16 uiShop, uint8 uiService, uint16 uiMinute);
	uint32			FindOffer(uint16 uiWho);
};


#endif // __CITY_APPOINTMENTS_H__

