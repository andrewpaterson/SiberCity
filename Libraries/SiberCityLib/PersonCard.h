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
#ifndef __PERSON_CARD_H__
#define __PERSON_CARD_H__
#include "CardText.h"


#define CARD_NEEDS			6	//All of ECreatureNeed that somebody sees to.  Safety's only a reason.
#define CARD_HABITS			4	//Those that aren't of a day.
#define CARD_TRAITS			(CSC_Num + PSC_Num + 1 + CARD_HABITS + PHB_Num)
#define CARD_NAMED			2	//Of those that something's shared with.
#define CARD_NO_HOURS		-1


//What there's a bar of besides what somebody needs, and as full: NEED_MET down to 0.
enum ECardMeter
{
	CMT_Stamina,	//The breath that they've now, of what they'd have if they'd slept and eaten.  A baby doesn't run, and lacks none.
	CMT_Safety,		//Of how safe they feel.
	CMT_Health,

	CMT_Num,
};


//How strongly someone feels what their mood is.
enum ECardMood
{
	CMD_None,
	CMD_Bothered,
	CMD_Angry,
};


//One of those that somebody lives with.
struct SCardMember
{
	uint16		uiWho;
	const char*	szTie;		//What they are to them, or "" for nothing in particular.
};


//In Rands, and all of it the household's.
struct SCardMoney
{
	int32	iCareOwed;	//To the hospitals.
	int32	iTotal;			//Which the next four make up.
	int32	iOnThem;
	int32	iOnOthers;		//Those that they live with.
	int32	iAtHome;
	int32	iInBank;
	int32	iRentOwed;
	int32	iDebt;			//To a moneylender.
};


//Who somebody is and what they're doing, each fact by itself, for a pane to lay out.  Make reads it from the city, and changes
//nothing there.  What there's no fact for is empty.
class CPersonCard
{
public:
	uint16						uiWho;
	CCardText					cDoing;		//Such as "On the way to work",
	CCardText					cReason;	//and why, with how they go and whom they're with.
	CCardText					cMood;
	ECardMood					eMood;
	uint8						auiNeeds[CARD_NEEDS];	//By ECreatureNeed: NEED_MET for one that's met, down to 0.
	uint8						auiMeters[CMT_Num];
	int32						iAge;
	const char*					apszTraits[CARD_TRAITS];
	int32						iTraits;
	CCardText					cPool;		//Such as "Goes with Farah Okafor".
	CCardText					cJob;		//Such as "Detective at the police station", or "Goes to the school".
	int32						iFrom;		//Minutes of the day, or CARD_NO_HOURS.
	int32						iTo;
	int32						iWage;		//A day, 0 for none.
	bool						bHome;		//False once they've died or are leaving, and then there's nothing about their home or their money.
	CCardText					cHome;
	CArrayTemplate<SCardMember>	asMembers;	//Whom they live with.
	CCardText					cPartner;	//One who lives somewhere else, or a move that's coming.
	CCardText					cShared;	//Whom the money's shared with.
	SCardMoney					sMoney;

	void	Init(void);
	void	Kill(void);

	void	Make(CCityBehaviour* pcPeople, uint16 uiWho);
	void	FindTraits(SCreature* psCreature, SPerson* psPerson);	//Which is all that there is of somebody who isn't in a city.
	void	AddPost(CCardText* pcDest);		//Their job, with its hours and its wage on lines under it.

protected:
	void	FindDoing(CCityBehaviour* pcPeople);
	void	FindReason(CCityBehaviour* pcPeople, SWant* psWant, bool bNamed);
	void	FindHurt(CCityBehaviour* pcPeople);
	void	FindMood(CCityBehaviour* pcPeople);
	void	FindMeters(CCityBehaviour* pcPeople);
	uint8	GetHealth(CCityBehaviour* pcPeople);
	void	AddSentenceServed(CCityBehaviour* pcPeople);
	void	FindSorrow(CCityBehaviour* pcPeople);
	void	AddTrait(const char* const* paszSides, EScaleSide eSide);
	void	FindJob(CCityBehaviour* pcPeople);
	void	FindHobbies(CCityBehaviour* pcPeople);
	void	FindPaidBy(CCityBehaviour* pcPeople);
	void	FindHome(CCityBehaviour* pcPeople);
	void	FindPartner(CCityBehaviour* pcPeople);
	void	FindMoney(CCityBehaviour* pcPeople);
};


const char*	GetTaskPhrase(uint16 uiTask, bool bGoing);
const char*	GetHomePhrase(uint8 uiHomeKind);
const char*	GetTiePhrase(uint8 uiTie);
void		AppendSentence(CChars* pszDest, CCityBehaviour* pcPeople, uint16 uiWho);
void		AddPool(CCardText* pcDest, CCityBehaviour* pcPeople, uint16 uiWho);
void		AddSharedWith(CCardText* pcDest, CCityBehaviour* pcPeople, uint16 uiWho);


#endif // __PERSON_CARD_H__
