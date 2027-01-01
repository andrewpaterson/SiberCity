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
#ifndef __BELONGINGS_CARD_H__
#define __BELONGINGS_CARD_H__
#include "CardText.h"


#define CARD_CLOSE		60		//What's felt for a friend who's a close one,
#define CARD_DISLIKED	-10		//and for somebody who isn't liked.
#define CARD_AT_HOME	-1		//For days: they live together.


//Somebody that a person has a tie to.  It's what they feel, and the other may not feel the same.
struct SKnownPerson
{
	uint16		uiWho;
	int8		iFeeling;
	const char*	szTie;		//Such as "Close friend",
	const char*	szFeeling;	//"Likes them"
	const char*	szWhy;		//and "Spent time together".  Any of them may be "".
	int32		iDays;		//Since anything last passed between them, by as many as are kept of it: 256 are none again.  Or CARD_AT_HOME.
};


//A door whose code somebody knows.
struct SKnownDoor
{
	uint16		uiUnit;
	uint16		uiWhose;	//One who lives there, or BEHAVIOUR_NONE where nobody does, or it's their own home.
	uint16		uiCode;
	EKnownDoor	eKnown;
	const char*	szPlace;	//What it's the door of, such as "Shared flat".
	const char*	szHow;		//Such as "Was told".
};


//Whom and which doors somebody knows, and what they own, each fact by itself for a pane to lay out.  Make reads it from the
//city, and changes nothing there.  Some of what's owned is theirs alone, and the rest is a household's, so everyone who lives there has
//the same.
class CBelongingsCard
{
public:
	uint16							uiWho;
	CArrayTemplate<SKnownPerson>	asPeople;	//Whoever they feel most for first.
	const char*						szEveryDoor;	//For those who can open more than the doors that they know, or NULL.
	CArrayTemplate<SKnownDoor>		asDoors;	//Their own first.
	CCardText						cTold;		//Whom they've told the code of their own door, and whether it's been left open.
	CCardText						cPlaces;	//The corporation, the shop and the home that are theirs.
	CCardText						cShared;	//With whom they own the rest.
	CArrayTemplate<uint8>			auiOwn;		//EValuable, dearest first: what's theirs alone.
	CArrayTemplate<uint8>			auiThings;	//The same, of the whole home's.
	CArrayTemplate<uint8>			auiPledged;	//The same, at a pawn shop.
	CCardText						cLost;		//What they've lost, and what they found or took that's somebody else's.
	CArrayTemplate<uint16>			auiVehicles;	//By their numbers: a car, a scooter or both.

	void	Init(void);
	void	Kill(void);

	void	Make(CCityBehaviour* pcPeople, uint16 uiWho);

protected:
	void	FindPeople(CCityBehaviour* pcPeople);
	void	FindDoors(CCityBehaviour* pcPeople);
	void	FindTold(CCityBehaviour* pcPeople);
	void	FindThings(CCityBehaviour* pcPeople);
	void	FindVehicles(CCityBehaviour* pcPeople);
	void	FindLost(CCityBehaviour* pcPeople);
	void	FindPlaces(CCityBehaviour* pcPeople);
	void	AddPrice(CCityBehaviour* pcPeople, uint16 uiDwelling);
	uint16	FindWhose(CCityBehaviour* pcPeople, uint16 uiUnit, EKnownDoor eKnown);
	void	AddThings(CArrayTemplate<uint8>* pauiDest, uint64 uiThings);
};


void		AppendCode(CChars* pszDest, uint16 uiCode);
void		AppendDaysAgo(CChars* pszDest, int32 iDays);
const char*	GetUnitPhrase(uint8 uiHomeKind);


#endif // __BELONGINGS_CARD_H__

