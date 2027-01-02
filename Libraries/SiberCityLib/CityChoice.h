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
#ifndef __CITY_CHOICE_H__
#define __CITY_CHOICE_H__
#include "BaseLib/Chars.h"
#include "ChosenThing.h"


class CAreaMovers;
class CSubjectCard;
struct SCitySight;


//What's chosen in a city that's looked at, to be read about: someone, a vehicle, an outsider who drives one, or a thing or a room.  And who's followed, which can
//be somebody else.  Both are outlined where the area draws them (CAreaMovers).
class CCityChoice
{
protected:
	CAreaMovers*	mpcMovers;		//Not held.
	uint16			muiWho;			//Who's chosen, or BEHAVIOUR_NONE,
	uint16			muiVehicle;		//or which vehicle, or BEHAVIOUR_NONE,
	uint16			muiDriver;		//or the outsider who drives which, or BEHAVIOUR_NONE.
	SChosenThing	msThing;		//Or what else.
	uint16			muiFollowed;	//Whoever the area stays with, or BEHAVIOUR_NONE.
	CChars			mszSight;		//What was gone to because it's worth seeing, until something else is, or empty.

public:
	void		Init(CAreaMovers* pcMovers);
	void		Kill(void);

	void		Choose(uint16 uiWho);
	void		ChooseVehicle(uint16 uiVehicle);
	void		ChooseAt(Ptr<CCityArea> pArea, CCityBehaviour* pcPeople, SInt32Vec2 sPoint);	//Whoever's there in the area, or else what is, or nothing.
	void		Follow(uint16 uiWho);
	void		SetSight(const SCitySight* psSight);

	bool		IsAny(void) const;
	uint16		GetWho(void) const;
	uint16		GetVehicle(void) const;
	uint16		GetDriver(void) const;
	void		MakeCard(CSubjectCard* pcDest, CCityBehaviour* pcPeople) const;		//Of what's chosen, if it isn't somebody who lives here.
	bool		IsFollowing(void) const;
	uint16		GetFollowed(void) const;
	bool		IsAtSight(void);
	const char*	GetSight(void);

protected:
	void		ChooseDriver(uint16 uiVehicle);
};


#endif // __CITY_CHOICE_H__
