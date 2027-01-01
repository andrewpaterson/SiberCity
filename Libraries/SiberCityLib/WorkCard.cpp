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
#include <string.h>
#include "SubjectCard.h"
#include "WorkCard.h"
#include "WorkTables.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CWorkCard::Init(void)
{
	uiWho = BEHAVIOUR_NONE;
	cWork.Init();
	cWhere.Init();
	cMore.Init();
	asFacts.Init();
	szColleagues = "Works with";
	asColleagues.Init();
	iColleagues = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CWorkCard::Kill(void)
{
	size	ui;

	for (ui = 0; ui < asFacts.NumElements(); ui++)
	{
		asFacts.Get(ui)->szValue.Kill();
	}
	asColleagues.Kill();
	asFacts.Kill();
	cMore.Kill();
	cWhere.Kill();
	cWork.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The card's of whoever pcCard is of from now on, whomever it was of.
//
//////////////////////////////////////////////////////////////////////////
void CWorkCard::Make(CCityBehaviour* pcPeople, CPersonCard* pcCard)
{
	uint8	uiGang;

	Kill();
	Init();
	uiWho = pcCard->uiWho;
	if (pcPeople->GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE)
	{
		return;
	}
	if (pcPeople->GetPrison()->IsIn(uiWho))
	{
		cMore.Add("In prison ");
		AppendSentence(&cMore.szText, pcPeople, uiWho);
	}
	uiGang = pcPeople->GetGangs()->GetOf(uiWho);
	if (uiGang != GANG_NONE)
	{
		cWork.AddText(&pcCard->cJob);
		MakeGang(pcPeople, uiGang);
	}
	else if (pcPeople->GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE)
	{
		cWork.AddText(&pcCard->cJob);
		MakePost(pcPeople, pcCard);
	}
	else
	{
		MakeNone(pcPeople, pcCard);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What it is, to be appended to.
//
//////////////////////////////////////////////////////////////////////////
CChars* CWorkCard::AddFact(const char* szWhat)
{
	SCardFact*	psFact;

	psFact = asFacts.Add();
	psFact->szWhat = szWhat;
	psFact->szValue.Init();
	return &psFact->szValue;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's old has a pension, and whoever's an outsider has only come for the day.
//
//////////////////////////////////////////////////////////////////////////
void CWorkCard::MakeNone(CCityBehaviour* pcPeople, CPersonCard* pcCard)
{
	if (!pcPeople->HasHome(uiWho))
	{
		cWork.AddText(&pcCard->cJob);
		return;
	}
	switch (pcPeople->GetCreature(uiWho)->uiAge)
	{
	case CAG_Old:
		cWork.Add("Retired");
		AppendRands(AddFact("Pension"), PENSION);
		asFacts.Get(0)->szValue.Append(" a week");
		break;
	case CAG_Grown:
		cWork.Add("No work");
		break;
	case CAG_Baby:
		cWork.Add("Too young for school");
		break;
	default:
		cWork.Add("Doesn't go to school");
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Who employs them, and what there is to know of their days there.  A school has no pay, and is the city's.
//
//////////////////////////////////////////////////////////////////////////
void CWorkCard::MakePost(CCityBehaviour* pcPeople, CPersonCard* pcCard)
{
	SPost*	psPost;
	CChars*	pszFact;
	uint16	uiPost;
	uint16	uiWay;

	uiPost = pcPeople->GetPerson(uiWho)->uiPost;
	psPost = pcPeople->GetWork()->Get(uiPost);
	if (pcPeople->GetLotOfPost(uiPost) != CITY_NONE)
	{
		AppendBuilding(&cWhere.szText, pcPeople, psPost->sPlace);
	}
	pszFact = AddFact("Hours");
	AppendMinuteOfDay(pszFact, psPost->sHours.uiFrom);
	pszFact->Append(" to ");
	AppendMinuteOfDay(pszFact, psPost->sHours.uiTo);
	if (psPost->uiWage > 0)
	{
		pszFact = AddFact("Pay");
		AppendRands(pszFact, psPost->uiWage);
		pszFact->Append(" a day");
	}
	uiWay = pcPeople->GetWork()->GetWayToWork(uiWho, uiPost);
	AddFact("Way there")->Append((int32)uiWay)->Append((uiWay == 1) ? " minute" : " minutes");
	if (psPost->uiMarks == 0)
	{
		AddFact("Late")->Append("not lately");
	}
	else if (psPost->uiMarks != POST_MARKS_NEW)
	{
		AddFact("Late")->Append((int32)psPost->uiMarks)->Append((psPost->uiMarks == 1) ? " time lately" : " times lately");
	}
	if (psPost->uiWage == 0)
	{
		szColleagues = "At school with";
	}
	else if (psPost->uiWorkplace < pcPeople->GetParts()->pcHomes->NumAreas())
	{
		cMore.Add(cMore.Empty() ? "Works for " : "\nWorks for ");
		cMore.AddOwner(pcPeople, pcPeople->GetOwning()->GetOfArea(psPost->uiWorkplace));
	}
	cMore.AddText(&pcCard->cPool);
	if (psPost->uiWorkplace != POST_NO_WORKPLACE)
	{
		AddColleagues(pcPeople, psPost);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those of the same workplace, the highest first: whoever's the highest of those above them is whom they're under.
//
//////////////////////////////////////////////////////////////////////////
void CWorkCard::AddColleagues(CCityBehaviour* pcPeople, SPost* psPost)
{
	const SWorkKind*	psKind;
	const SWorkKind*	psOwn;
	SPost*				psOther;
	uint16				uiPost;
	int32				iRank;
	int32				iHighest;

	iHighest = 0;
	for (uiPost = 0; uiPost < pcPeople->GetWork()->Num(); uiPost++)
	{
		psOther = pcPeople->GetWork()->Get(uiPost);
		iHighest = ((psOther->uiWorkplace == psPost->uiWorkplace) && (psOther->uiWho != BEHAVIOUR_NONE) && (psOther->uiRank > iHighest)) ? psOther->uiRank : iHighest;
	}
	psOwn = pcPeople->GetWorkOf(pcPeople->GetPerson(uiWho)->uiPost);
	for (iRank = iHighest; iRank >= 0; iRank--)
	{
		for (uiPost = 0; uiPost < pcPeople->GetWork()->Num(); uiPost++)
		{
			psOther = pcPeople->GetWork()->Get(uiPost);
			if ((psOther->uiWorkplace != psPost->uiWorkplace) || (psOther->uiWho == BEHAVIOUR_NONE) || (psOther->uiWho == uiWho) || (psOther->uiRank != iRank))
			{
				continue;
			}
			if ((iRank == iHighest) && (iRank > psPost->uiRank) && (iColleagues == 0))
			{
				cMore.AddPhrase(cMore.Empty() ? "Under ~" : "\nUnder ~", pcPeople, psOther->uiWho);
			}
			psKind = pcPeople->GetWorkOf(uiPost);
			AddColleague(psOther->uiWho, ((psKind != NULL) && (psKind != psOwn)) ? psKind->szName : "");
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CWorkCard::AddColleague(uint16 uiOther, const char* szJob)
{
	SCardColleague	sColleague;

	iColleagues++;
	if (asColleagues.NumElements() < CARD_COLLEAGUES)
	{
		sColleague.uiWho = uiOther;
		sColleague.szJob = szJob;
		asColleagues.Add(&sColleague);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a gang pays is all that it can.  Whoever leads it is the first of the others.
//
//////////////////////////////////////////////////////////////////////////
void CWorkCard::MakeGang(CCityBehaviour* pcPeople, uint8 uiGang)
{
	CCityGangs*	pcGangs;
	CChars*		pszFact;
	uint16		uiLeader;
	uint16		uiOther;

	pcGangs = pcPeople->GetGangs();
	uiLeader = pcGangs->Get(uiGang)->uiLeader;
	pszFact = AddFact("Pay");
	pszFact->Append("up to ");
	AppendRands(pszFact, pcGangs->GetWage(uiGang));
	pszFact->Append(" a day");
	AddFact("Of them")->Append(pcGangs->Count(uiGang));
	AppendRands(AddFact("Between them"), pcGangs->Get(uiGang)->iMoney);
	szColleagues = "With";
	if ((uiLeader != uiWho) && (uiLeader != BEHAVIOUR_NONE))
	{
		cMore.AddPhrase(cMore.Empty() ? "Under ~" : "\nUnder ~", pcPeople, uiLeader);
		AddColleague(uiLeader, "who leads them");
	}
	for (uiOther = 0; uiOther < pcPeople->NumWhos(); uiOther++)
	{
		if ((pcGangs->GetOf(uiOther) == uiGang) && (uiOther != uiWho) && (uiOther != uiLeader))
		{
			AddColleague(uiOther, pcPeople->GetPrison()->IsIn(uiOther) ? "in prison" : "");
		}
	}
}

