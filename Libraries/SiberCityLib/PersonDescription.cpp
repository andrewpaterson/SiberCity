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
#include "BaseLib/IntegerHelper.h"
#include "CityTraffic.h"
#include "PeopleNames.h"
#include "StandingHabits.h"
#include "PersonDescription.h"


//////////////////////////////////////////////////////////////////////////
//
// The number that the family name of whoever's named by that one comes from.
//
//////////////////////////////////////////////////////////////////////////
static uint32 GetFamilyNumber(CCityBehaviour* pcPeople, uint16 uiNamed) { return HashMix32(pcPeople->GetSeed() * 137 + uiNamed); }


//////////////////////////////////////////////////////////////////////////
//
// The family name of whoever has that number to be named by, without their given name.  It has a capital then, as in "the Van Wyk family".
//
//////////////////////////////////////////////////////////////////////////
void AppendPersonFamily(CChars* pszDest, CCityBehaviour* pcPeople, uint16 uiNamed)
{
	size	uiStart;

	uiStart = pszDest->Length();
	AppendFamilyName(pszDest, GetFamilyNumber(pcPeople, uiNamed));
	pszDest->SetChar(uiStart, (char)toupper(pszDest->GetChar(uiStart)));
}


//////////////////////////////////////////////////////////////////////////
//
// From the numbers that the town gave them.
//
//////////////////////////////////////////////////////////////////////////
static void AppendNamed(CChars* pszDest, CCityBehaviour* pcPeople, uint32 uiGiven, uint8 uiBuild, uint16 uiNamed)
{
	pszDest->Append(GetGivenName(HashMix32(pcPeople->GetSeed() * 131 + uiGiven), uiBuild))->Append(" ");
	AppendFamilyName(pszDest, GetFamilyNumber(pcPeople, uiNamed));
}


//////////////////////////////////////////////////////////////////////////
//
// What they were called, whoever has their number now.
//
//////////////////////////////////////////////////////////////////////////
void AppendDeadName(CChars* pszDest, CCityBehaviour* pcPeople, const SDead* psDead) { AppendNamed(pszDest, pcPeople, GetGivenOfDead(psDead), GetBuildOfDead(psDead), psDead->uiFamily); }


//////////////////////////////////////////////////////////////////////////
//
// A family has one name, and flatmates each have their own.  They keep it wherever they live.
//
//////////////////////////////////////////////////////////////////////////
void AppendPersonName(CChars* pszDest, CCityBehaviour* pcPeople, uint16 uiWho, CArrayTemplate<SReportLink>* pasLinks)
{
	size	uiStart;

	uiStart = pszDest->Length();
	AppendNamed(pszDest, pcPeople, pcPeople->GetEstate()->GetGiven(uiWho), pcPeople->GetLook(uiWho)->uiBuild, pcPeople->GetNamed(uiWho));
	AddReportLink(pasLinks, pszDest, uiStart, RL_Person, uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// What the police want or hold them for.
//
//////////////////////////////////////////////////////////////////////////
void AppendWhatFor(CChars* pszDest, CCityBehaviour* pcPeople, uint16 uiWho, CArrayTemplate<SReportLink>* pasLinks)
{
	static const char* const	aszFor[CK_Num] = { ", for picking the pocket of ", ", for hitting ", ", for robbing ", ", for stealing from the shop of ", ", for breaking into the home of ", ", for stealing the car of ", ", for badly hurting ", ", for killing ", ", for having a gun out at ", ", for shooting a robber, ", ", for making a shop pay, and what they did to ", ", for letting people go for money, and ", ", for robbing the home of ", ", for robbing a bank, and " };
	SCase*						psCase;
	uint8						ui;

	for (ui = 0; ui < pcPeople->GetCases()->Num(); ui++)
	{
		psCase = pcPeople->GetCases()->Get(ui);
		if ((psCase->uiWho == uiWho) && (psCase->uiState >= CS_Sent) && (psCase->uiAgainst != BEHAVIOUR_NONE))
		{
			pszDest->Append(aszFor[psCase->uiKind]);
			AppendPersonName(pszDest, pcPeople, psCase->uiAgainst, pasLinks);
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Such as ", driving", for whoever goes by car.
//
//////////////////////////////////////////////////////////////////////////
static void AppendDriving(CChars* pszDest, CCityBehaviour* pcPeople, uint16 uiWho)
{
	CCityDrives*	pcDrives;
	uint16			uiVehicle;

	if (pcPeople->GetWalkers()->GetDriving()->IsAtBack(uiWho))
	{
		pszDest->Append(", at the back of what they came in");
		return;
	}
	if (pcPeople->GetWalkers()->GetDriving()->IsGettingIn(uiWho))
	{
		pszDest->Append(", tapping in the car's code");
		return;
	}
	if (!pcPeople->GetWalkers()->GetDriving()->IsInVehicle(uiWho))
	{
		return;
	}
	pcDrives = pcPeople->GetDrives();
	uiVehicle = pcPeople->GetWalkers()->Get(uiWho)->GetLeg()->uiLine;
	if (!pcDrives->IsUnderWay(uiVehicle))
	{
		pszDest->Append(", sitting in the car");
		return;
	}
	pszDest->Append((pcDrives->GetDriver(uiVehicle) == uiWho) ? ", driving" : ", being driven there");
}


//////////////////////////////////////////////////////////////////////////
//
// Such as ", waiting for the lift, and running out of patience", or ", in the lift".
//
//////////////////////////////////////////////////////////////////////////
static void AppendWaiting(CChars* pszDest, CCityBehaviour* pcPeople, uint16 uiWho)
{
	const char*	szFor;

	szFor = NULL;
	if (pcPeople->GetWalkers()->IsWalking(uiWho) && pcPeople->GetWalkers()->IsSeen(uiWho) && !pcPeople->GetWalkers()->IsStill(uiWho) && (pcPeople->GetWalkers()->Get(uiWho)->uiStood >= HABIT_AFTER))
	{
		if (pcPeople->GetWalkers()->GetRiding()->IsAtStop(uiWho))
		{
			szFor = pcPeople->GetWalkers()->GetRiding()->IsAtPlatform(uiWho) ? ", waiting for a train" : ", waiting for a bus";
		}
		else
		{
			szFor = pcPeople->GetWalkers()->GetLifts()->IsBy(uiWho) ? ", waiting for the lift" : (pcPeople->GetWalkers()->GetMeetings()->IsHeldUp(uiWho) ? ", waiting behind others" : NULL);
		}
	}
	else if (pcPeople->GetWalkers()->GetLifts()->IsInCar(uiWho))
	{
		pszDest->Append(", in the lift");
	}
	else if (!pcPeople->GetWalkers()->IsWalking(uiWho) && pcPeople->GetSpots()->IsQueuing(uiWho))
	{
		szFor = ", waiting their turn";
	}
	if (szFor != NULL)
	{
		pszDest->Append(szFor);
		pszDest->Append(pcPeople->GetWaiting()->IsNearlyFedUp(uiWho) ? ", and running out of patience" : "");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Such as ", stopped to watch an argument".
//
//////////////////////////////////////////////////////////////////////////
static void AppendOnlook(CChars* pszDest, CCityBehaviour* pcPeople, uint16 uiWho)
{
	static const char*	aszTroubles[CTR_Num] = { "an argument", "a chase", "an arrest", "a fight", "a robbery" };
	SOnlooker*			psLook;

	psLook = pcPeople->GetOnlookers()->Get(uiWho);
	if (!pcPeople->GetWalkers()->IsWalking(uiWho) || (psLook->uiDoes == OL_Nothing) || ((psLook->uiDoes != OL_GoesRound) && !pcPeople->GetWalkers()->IsStill(uiWho)))
	{
		return;
	}
	pszDest->Append((psLook->uiDoes == OL_GoesRound) ? ", going round " : ((psLook->uiDoes == OL_Watches) ? ", stopped to watch " : ", keeping away from "));
	pszDest->Append(aszTroubles[psLook->uiKind]);
}


//////////////////////////////////////////////////////////////////////////
//
// On a bus or a train.
//
//////////////////////////////////////////////////////////////////////////
static void AppendRiding(CChars* pszDest, CCityBehaviour* pcPeople, uint16 uiWho)
{
	SCityWalker*	psWalker;

	if (!pcPeople->GetWalkers()->GetRiding()->IsRiding(uiWho))
	{
		return;
	}
	psWalker = pcPeople->GetWalkers()->Get(uiWho);
	if (psWalker->bDozes)
	{
		pszDest->Append(", asleep in their seat");
	}
	if (psWalker->uiTicket != TKT_Paid)
	{
		pszDest->Append((psWalker->uiTicket == TKT_Caught) ? ", fined for having no ticket" : ", without a ticket");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What they're in the road for.
//
//////////////////////////////////////////////////////////////////////////
static void AppendRoadside(CChars* pszDest, CCityBehaviour* pcPeople, uint16 uiWho)
{
	const char*	szKind;
	uint8		uiBy;

	if (!pcPeople->GetWalkers()->GetRoadside()->IsInRoad(uiWho))
	{
		if (pcPeople->GetWalkers()->IsWalking(uiWho) && pcPeople->GetWalkers()->GetRoadside()->IsOnRed(pcPeople->GetWalkers()->Get(uiWho)))
		{
			pszDest->Append(", running across against the lights");
		}
		return;
	}
	if (pcPeople->GetWalkers()->GetRoadside()->GetRoadside(uiWho) == RO_None)
	{
		pszDest->Append(pcPeople->GetWalkers()->Get(uiWho)->bRunning ? ", running across the road" : (pcPeople->GetGaits()->IsHurried(uiWho) ? ", dashing across, as they're late" : ", dashing across the road"));
		return;
	}
	uiBy = pcPeople->GetWalkers()->Get(uiWho)->sPassing.uiRoadBy;
	if (pcPeople->GetWalkers()->GetRoadside()->GetRoadside(uiWho) == RO_Out)
	{
		pszDest->Append(", walking in the road, as the pavement's full");
	}
	else if (uiBy < VK_Max)
	{
		szKind = gasVehicleKinds[uiBy].szName;
		pszDest->Append((szKind[0] == 'a') ? ", getting out of an " : ", getting out of a ")->Append(szKind)->Append("'s way");
	}
	else
	{
		pszDest->Append(", getting back up on the pavement");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What there is to say of how they're at what they do, each part with a comma before it: what they wait for, how they go,
// what they've stopped for and whom they talk to.
//
//////////////////////////////////////////////////////////////////////////
void AppendMeanwhile(CChars* pszDest, CCityBehaviour* pcPeople, uint16 uiWho, CArrayTemplate<SReportLink>* pasLinks)
{
	AppendWaiting(pszDest, pcPeople, uiWho);
	AppendDriving(pszDest, pcPeople, uiWho);
	AppendRiding(pszDest, pcPeople, uiWho);
	AppendOnlook(pszDest, pcPeople, uiWho);
	AppendRoadside(pszDest, pcPeople, uiWho);
	if (pcPeople->GetWork()->IsAtPost(uiWho) && (pcPeople->GetTaskOf(uiWho) == PTA_Work) && pcPeople->GetBrokenThings()->IsWorkBroken(uiWho))
	{
		pszDest->Append(", waiting for the machine to be mended");
	}
	if (pcPeople->GetTalks()->IsTalking(uiWho) && !pcPeople->IsWith(uiWho, pcPeople->GetTalks()->Get(uiWho)->uiWith))
	{
		pszDest->Append(", talking to ");
		AppendPersonName(pszDest, pcPeople, pcPeople->GetTalks()->Get(uiWho)->uiWith, pasLinks);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether whoever's been caught goes to the prison and not to a cell for some hours.
//
//////////////////////////////////////////////////////////////////////////
bool IsBoundForPrison(CCityBehaviour* pcPeople, uint16 uiWho)
{
	uint8	ui;

	for (ui = 0; ui < pcPeople->GetCases()->Num(); ui++)
	{
		if ((pcPeople->GetCases()->Get(ui)->uiWho == uiWho) && (pcPeople->GetCases()->Get(ui)->uiState == CS_Caught))
		{
			return pcPeople->GetCases()->Get(ui)->uiDays != 0;
		}
	}
	return false;
}
