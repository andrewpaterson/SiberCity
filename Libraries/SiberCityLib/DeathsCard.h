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
#ifndef __DEATHS_CARD_H__
#define __DEATHS_CARD_H__
#include "CardText.h"


#define DEATHS_LISTED	100		//The latest, at most.


//Somebody who's died.
struct SDeathOnCard
{
	uint16		uiDead;		//Their number for CPersonEstate::GetDead, which an RL_Dead link has: somebody else has the one that they had.
	uint8		uiYears;	//How old they were.
	int32		iDays;		//Since.
	const char*	szBy;		//Such as "being shot".
	const char*	szPlace;	//Such as "Family flat" or "Street".
};


//Everybody who's died in the city, where and of what, for a pane to lay out.  Make reads it from the city, and changes nothing there.
class CDeathsCard
{
public:
	CArrayTemplate<SDeathOnCard>	asDeaths;	//The latest first.
	int32							iDied;		//With those that aren't listed.
	int32							aiBy[HB_Num];	//The same, by EHurtBy.

	void	Init(void);
	void	Kill(void);

	void	Make(CCityBehaviour* pcPeople);
	void	AppendCauses(CChars* pszDest);

protected:
	const char*	FindPlace(CCityBehaviour* pcPeople, SPlace sPlace);
};


#endif // __DEATHS_CARD_H__

