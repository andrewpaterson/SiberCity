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
#ifndef __SUBJECT_CARD_H__
#define __SUBJECT_CARD_H__
#include "CardText.h"
#include "ChosenThing.h"


//What something that isn't one of the city's people is, for a pane to lay out: a vehicle, an outsider at the wheel of one, a thing that
//stands somewhere, or a room.  Each of the makers reads it from the city and changes nothing there, and the card's of that from then on,
//whatever it was of.
class CSubjectCard
{
public:
	CChars		szName;		//Such as "Taxi" or "Office desk".
	CCardText	cDoing;		//Such as "Parked" or who drives it, for a thing where it is, or for a room how warm it is there.
	CCardText	cOwner;		//With which building it's in, what else there is to say of whose it is, and who may use it.

	void	Init(void);
	void	Kill(void);

	void	MakeVehicle(CCityBehaviour* pcPeople, uint16 uiVehicle);
	void	MakeOutsider(CCityBehaviour* pcPeople, uint16 uiVehicle);
	void	MakeThing(CCityBehaviour* pcPeople, const SChosenThing* psThing);

protected:
	void	MakeRoom(CCityBehaviour* pcPeople, SPlace sPlace);
	void	MakeProp(CCityBehaviour* pcPeople, SInt32Vec2 sCell, const SCityProp* psProp);
	void	AddWhere(CCityBehaviour* pcPeople, SPlace sPlace);
	void	AddMade(CCityBehaviour* pcPeople, uint16 uiArea);
	void	AddProtection(CCityBehaviour* pcPeople, uint16 uiArea);
	void	AddBroken(CCityBehaviour* pcPeople, SBrokenThing* psBroken);
	void	AddStock(CCityBehaviour* pcPeople, SInt32Vec2 sCell, const SCityProp* psProp);
	void	AddUse(CCityBehaviour* pcPeople, uint16 uiArea, bool bWorkedAt);
};


void		AppendBuilding(CChars* pszDest, CCityBehaviour* pcPeople, SPlace sPlace);
void		AppendVehicleName(CChars* pszDest, CCityBehaviour* pcPeople, uint16 uiVehicle);
const char*	GetUsePhrase(EWhoMayUse eWho);
void		AppendPropName(CChars* pszDest, const char* szName);


#endif // __SUBJECT_CARD_H__
