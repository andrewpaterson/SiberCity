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
#ifndef __CITY_TALKS_H__
#define __CITY_TALKS_H__
#include "BaseLib/ArrayTemplate.h"


class CCityBehaviour;
struct SStepAt;


//Whom somebody's talking to.  It isn't saved.
struct STalk
{
	uint16	uiWith;		//Or BEHAVIOUR_NONE.
	uint32	uiFrom;		//The tick that they began,
	uint32	uiUntil;	//the one that they've said it all by,
	uint32	uiNext;		//and the first that they'd talk to somebody again.
	bool	bStreet;	//They stopped on their way for it.

	void	Init(void);
};


//Who talks to whom: two who meet in the street, those who stand or sit beside each other, and whoever's come to be with somebody.
class CCityTalks
{
protected:
	CCityBehaviour*			mpcPeople;	//Who they are.  It has this.
	CArrayTemplate<uint8>	mauiMay;	//By who they are: whether there may be something for them, which several threads look for at a time.

public:
	void		Init(CCityBehaviour* pcPeople);
	void		Kill(void);
	void		Make(void);

	void		Pass(void);
	STalk*		Get(uint16 uiWho);
	bool		IsTalking(uint16 uiWho);
	int32		GetTalkative(uint16 uiWho);
	bool		IsAtEase(uint16 uiWho);
	void		FindSeatByThem(uint16 uiWho, SStepAt* psAt);
	void		End(uint16 uiWho);

protected:
	static void	ShareMayTalk(void* pvTalks, size uiFrom, size uiEnd);
	bool		MayTalk(uint16 uiWho);
	bool		CanStopToTalk(uint16 uiWho);
	uint32		GetPairHash(uint16 uiWho, uint16 uiOther, uint32 uiSalt);
	bool		MayStopFor(uint16 uiWho, uint16 uiOther);
	void		MeetInStreet(uint16 uiWho);
	bool		IsEitherWith(uint16 uiWho, uint16 uiOther);
	bool		IsBesideToTalk(uint16 uiWho, uint16 uiOther);
	void		TalkBeside(uint16 uiWho);
	bool		IsWithThem(uint16 uiWho);
	uint16		FindNeighbour(uint16 uiWho);
	void		Begin(uint16 uiWho, uint16 uiOther, uint32 uiTicks, bool bStreet);
	void		StayFor(uint16 uiWho, uint16 uiGuest);
	void		PassOf(uint16 uiWho);
};


#endif // __CITY_TALKS_H__

