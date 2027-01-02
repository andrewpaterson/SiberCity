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
#include <ctype.h>
#include <string.h>
#include "CardText.h"
#include "PersonDescription.h"
#include "CityUnits.h"


#define SENTENCE_BETWEEN	". "


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCardText::Init(void)
{
	szText.Init();
	asLinks.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCardText::Kill(void)
{
	asLinks.Kill();
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// In place of whatever there was.
//
//////////////////////////////////////////////////////////////////////////
void CCardText::Set(const char* szSet)
{
	szText.Set(szSet);
	asLinks.ReInit();
}


bool CCardText::Empty(void) const { return szText.Empty(); }
void CCardText::Add(const char* szMore) { szText.Append(szMore); }


//////////////////////////////////////////////////////////////////////////
//
// All of another's after what there is, with its links.
//
//////////////////////////////////////////////////////////////////////////
void CCardText::AddText(CCardText* pcMore)
{
	SReportLink	sLink;
	size		ui;

	for (ui = 0; ui < pcMore->asLinks.NumElements(); ui++)
	{
		sLink = *pcMore->asLinks.Get(ui);
		sLink.uiStart += (uint32)szText.Length();
		asLinks.Add(&sLink);
	}
	szText.Append(pcMore->szText);
}


//////////////////////////////////////////////////////////////////////////
//
// The same on a line of its own, or nothing if it's empty.
//
//////////////////////////////////////////////////////////////////////////
void CCardText::AddLine(CCardText* pcLine)
{
	if (!pcLine->Empty())
	{
		Add(Empty() ? "" : "\n");
		AddText(pcLine);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCardText::AddLink(const char* szName, EReportLink eLink, uint16 uiWho)
{
	size	uiStart;

	uiStart = szText.Length();
	szText.Append(szName);
	AddReportLink(&asLinks, &szText, uiStart, eLink, uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCardText::AddName(CCityBehaviour* pcPeople, uint16 uiWho) { AppendPersonName(&szText, pcPeople, uiWho, &asLinks); }


//////////////////////////////////////////////////////////////////////////
//
// The phrase has a ~ wherever the name goes, if it has any, and for BEHAVIOUR_NONE it's "someone".
//
//////////////////////////////////////////////////////////////////////////
void CCardText::AddPhrase(const char* szPhrase, CCityBehaviour* pcPeople, uint16 uiWho)
{
	const char*	szName;

	szName = strchr(szPhrase, '~');
	if (szName == NULL)
	{
		szText.Append(szPhrase);
		return;
	}
	szText.AppendSubString(szPhrase, szName);
	if (uiWho != BEHAVIOUR_NONE)
	{
		AddName(pcPeople, uiWho);
	}
	else
	{
		szText.Append("someone");
	}
	szText.Append(szName + 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Such as "Halcyon Biologics, which is Noor Yilmaz's", for after "Belongs to".
//
//////////////////////////////////////////////////////////////////////////
void CCardText::AddOwner(CCityBehaviour* pcPeople, SOwner sOwner)
{
	SHousehold*	psHousehold;

	switch (sOwner.uiKind)
	{
	case OW_Person:
		AddName(pcPeople, sOwner.uiWhich);
		break;
	case OW_Household:
		psHousehold = pcPeople->GetHouseholds()->Get(sOwner.uiWhich);
		AddPhrase((psHousehold->uiPeople > 1) ? "~ and those they live with" : "~", pcPeople, psHousehold->uiFirst);
		break;
	case OW_Corporation:
		pcPeople->GetOwners()->AppendName(&szText, pcPeople, sOwner.uiWhich);
		AddPhrase(", which is ~'s", pcPeople, pcPeople->GetOwners()->GetCorporation(sOwner.uiWhich)->uiOwner);
		break;
	case OW_City:
		szText.Append("the city");
		break;
	default:
		szText.Append("nobody");
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's appended to the text until EndSentence is a sentence after those that there are.  Gives where it starts.
//
//////////////////////////////////////////////////////////////////////////
size CCardText::StartSentence(void)
{
	if (!szText.Empty())
	{
		szText.Append(SENTENCE_BETWEEN);
	}
	return szText.Length();
}


//////////////////////////////////////////////////////////////////////////
//
// It gets its capital, and loses the comma that it began with if it was written to come after something.  If nothing was
// appended the text's as it was.
//
//////////////////////////////////////////////////////////////////////////
void CCardText::EndSentence(size uiStart)
{
	SReportLink*	psLink;
	size			ui;

	if (szText.Length() == uiStart)
	{
		if (uiStart > 0)
		{
			szText.RemoveFromEnd(strlen(SENTENCE_BETWEEN));
		}
		return;
	}
	if (strncmp(szText.Text() + uiStart, ", ", 2) == 0)
	{
		szText.Remove(uiStart, uiStart + 2);
		for (ui = 0; ui < asLinks.NumElements(); ui++)
		{
			psLink = asLinks.Get(ui);
			psLink->uiStart -= (psLink->uiStart >= uiStart) ? 2 : 0;
		}
	}
	szText.Text()[uiStart] = (char)toupper(szText.Text()[uiStart]);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCardText::AddSentence(const char* szSentence)
{
	size	uiStart;

	uiStart = StartSentence();
	szText.Append(szSentence);
	EndSentence(uiStart);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void AppendCapital(CChars* pszDest, const char* szText)
{
	if (szText[0] != 0)
	{
		pszDest->Append((char)toupper(szText[0]));
		pszDest->Append(szText + 1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Such as "Detective" for "a detective".
//
//////////////////////////////////////////////////////////////////////////
void AppendWithoutArticle(CChars* pszDest, const char* szText)
{
	szText += (strncmp(szText, "a ", 2) == 0) ? 2 : ((strncmp(szText, "an ", 3) == 0) ? 3 : 0);
	AppendCapital(pszDest, szText);
}


void AppendRands(CChars* pszDest, int32 iRands) { pszDest->Append((iRands < 0) ? "-R" : "R")->Append((iRands < 0) ? -iRands : iRands); }


//////////////////////////////////////////////////////////////////////////
//
// How many of an area's levels are shown, or the storey that is under the ground.
//
//////////////////////////////////////////////////////////////////////////
void AppendLevelsShown(CChars* pszDest, int32 iLevels)
{
	if (iLevels < 1)
	{
		pszDest->Append("storey ")->Append((iLevels - 1) / LEVELS_IN_STOREY);
		return;
	}
	pszDest->Append(iLevels)->Append((iLevels == 1) ? " level" : " levels");
}


//////////////////////////////////////////////////////////////////////////
//
// "made R200 last week", or lost it.
//
//////////////////////////////////////////////////////////////////////////
void AppendMade(CChars* pszDest, int32 iRands)
{
	pszDest->Append((iRands < 0) ? "lost " : "made ");
	AppendRands(pszDest, (iRands < 0) ? -iRands : iRands);
	pszDest->Append(" last week");
}


//////////////////////////////////////////////////////////////////////////
//
// An hour of the day, as 08:30.
//
//////////////////////////////////////////////////////////////////////////
void AppendMinuteOfDay(CChars* pszDest, int32 iMinute)
{
	pszDest->Append((iMinute < 10 * 60) ? "0" : "")->Append(iMinute / 60)->Append((iMinute % 60 < 10) ? ":0" : ":")->Append(iMinute % 60);
}
