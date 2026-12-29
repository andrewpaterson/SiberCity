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
#ifndef __THING_CARD_H__
#define __THING_CARD_H__
#include "CityArea.h"
#include "CardText.h"


//What was pressed that isn't a person or a vehicle that drives: a thing that stands in the city, or the room that's there.
struct SChosenThing
{
	bool		bAny;		//Or nothing was.
	bool		bRoom;
	SInt32Vec2	sCell;		//Of the thing,
	SCityProp	sProp;		//which is as it was then.
	SPlace		sPlace;		//Of the room.

	void	Init(void);
};


//What a thing or a room is, where it is, whose it is and who may use it, each fact by itself for a pane to lay out.  Make reads it from
//the city, and changes nothing there.
class CThingCard
{
public:
	CChars		szName;		//Such as "Office desk".
	CCardText	cWhere;		//Such as "In the living room", or empty for a room.
	CCardText	cOwner;
	const char*	szUse;		//Such as "For those who work there", or "" for what isn't used.

	void	Init(void);
	void	Kill(void);

	void	Make(CCityBehaviour* pcPeople, const SChosenThing* psThing);

protected:
	void	MakeRoom(CCityBehaviour* pcPeople, SPlace sPlace);
	void	AddMade(CCityBehaviour* pcPeople, uint16 uiArea);
	void	MakeProp(CCityBehaviour* pcPeople, SInt32Vec2 sCell, const SCityProp* psProp);
	void	AddBroken(CCityBehaviour* pcPeople, SBrokenThing* psBroken);
	void	AddProtection(CCityBehaviour* pcPeople, uint16 uiArea);
};


bool		FindThingAt(CCityArea* pcArea, CCityBehaviour* pcPeople, SInt32Vec2 sPoint, SChosenThing* psDest);
const char*	GetUsePhrase(EWhoMayUse eWho);
void		AppendPropName(CChars* pszDest, const char* szName);


#endif // __THING_CARD_H__

