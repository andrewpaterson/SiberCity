/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2027 Andrew Paterson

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
#ifndef __WORK_CARD_H__
#define __WORK_CARD_H__
#include "CardText.h"
#include "PersonCard.h"


#define CARD_COLLEAGUES	12	//The most of them that are named.


//Somebody who works at the same place, or is in the same gang.
struct SCardColleague
{
	uint16		uiWho;
	const char*	szJob;	//Such as "a clerk", "the boss", or "" for what they do themselves.
};


//One of the facts that make a table.
struct SCardFact
{
	const char*	szWhat;		//Such as "Hours".
	CChars		szValue;
};


//What somebody does all day, for a pane to lay out: their work, school, gang or sentence, or that they've none.  Make reads it from the city and
//changes nothing there.
class CWorkCard
{
public:
	uint16							uiWho;
	CCardText						cWork;			//Such as "Clerk at the offices", "Leads the Copper Dogs" or "Retired".
	CCardText						cWhere;			//Which building and how high up in it, or "" in the street.
	CCardText						cMore;			//Who pays them and whom they're under, a sentence that's being served, and whoever pays them besides.
	CArrayTemplate<SCardFact>		asFacts;		//Hours, pay, how long they take to get there, and how often they've been late.
	const char*						szColleagues;	//What those are that they work or are with.
	CArrayTemplate<SCardColleague>	asColleagues;
	int32							iColleagues;	//How many there are, named or not.

	void	Init(void);
	void	Kill(void);

	void	Make(CCityBehaviour* pcPeople, CPersonCard* pcCard);

protected:
	CChars*	AddFact(const char* szWhat);
	void	MakePost(CCityBehaviour* pcPeople, CPersonCard* pcCard);
	void	AddColleagues(CCityBehaviour* pcPeople, SPost* psPost);
	void	AddColleague(uint16 uiOther, const char* szJob);
	void	MakeGang(CCityBehaviour* pcPeople, uint8 uiGang);
	void	MakeNone(CCityBehaviour* pcPeople, CPersonCard* pcCard);
};


#endif // __WORK_CARD_H__

