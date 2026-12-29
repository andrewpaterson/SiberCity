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
#ifndef __CITY_SIGHTS_H__
#define __CITY_SIGHTS_H__
#include "BaseLib/ArrayTemplate.h"
#include "CityBehaviour.h"


#define SIGHT_PEOPLE_LEAST	3		//Doing the same in one place, to be worth going to see.
#define SIGHT_SEEN_MINUTES	60		//How long somewhere that's been seen isn't gone to again for, if there's anything else.


//What there may be to see.  Trouble is about one person, and the rest are some of them together.
enum ECitySight
{
	SG_Fight,
	SG_Arrest,
	SG_Theft,
	SG_Held,
	SG_Hurt,

	SG_Gathering,
	SG_Dancing = SG_Gathering,
	SG_Singing,
	SG_Cards,
	SG_Games,
	SG_Drinking,
	SG_HangingAbout,
	SG_Prayers,
	SG_Farewell,
	SG_EatingOut,
	SG_Shopping,
	SG_Queue,
	SG_BusQueue,
	SG_Platform,
	SG_Ward,
	SG_Working,
	SG_School,

	SG_Max,
};


struct SCitySight
{
	uint32	uiWhere;	//Who it's about, or for a gathering its room, or past those the block of the streets it's in.
	SPlace	sPlace;
	int32	iRaised;	//Levels over the ground that they are, if they're on a platform.
	int32	iWorth;		//The more, the better to see.
	uint16	uiWho;		//One of those there.
	uint16	uiMany;
	uint8	uiKind;		//ECitySight.
	bool	bComing;	//Trouble that they're still on their way to.
};


struct SSightSeen
{
	uint32	uiWhere;
	uint16	uiAt;		//The behaviour's minute.
	uint8	uiKind;
};


//Where in a city there's something going on, for whoever watches it.  Next goes from one to another: trouble that's
//happening before anything else, then trouble that's coming and wherever the most people are together, with something of
//another kind next where it can be.
class CCitySights
{
protected:
	CArrayTemplate<SSightSeen>	masSeen;	//Lately.

public:
	void	Init(void);
	void	Kill(void);

	void	Forget(void);
	bool	Next(CCityBehaviour* pcPeople, SCitySight* psDest);

protected:
	void	ForgetOld(uint16 uiNow);
	bool	IsSeen(const SCitySight* psSight);
	int32	CountSeen(uint8 uiKind);
};


void	FindCitySights(CCityBehaviour* pcPeople, CArrayTemplate<SCitySight>* pasDest);
void	AppendCitySight(CChars* pszDest, const SCitySight* psSight);


#endif // __CITY_SIGHTS_H__

