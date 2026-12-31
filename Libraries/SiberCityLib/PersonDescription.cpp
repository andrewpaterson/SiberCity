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
#include "BaseLib/IntegerHelper.h"
#include "CityTraffic.h"
#include "PeopleNames.h"
#include "StandingHabits.h"
#include "PersonDescription.h"


//////////////////////////////////////////////////////////////////////////
//
// The family name of whoever has that number to be named by.
//
//////////////////////////////////////////////////////////////////////////
const char* GetPersonFamily(CCityBehaviour* pcPeople, uint16 uiNamed) { return GetFamilyName(HashMix32(pcPeople->GetSeed() * 137 + uiNamed)); }


//////////////////////////////////////////////////////////////////////////
//
// From the numbers that the town gave them.
//
//////////////////////////////////////////////////////////////////////////
static void AppendNamed(CChars* pszDest, CCityBehaviour* pcPeople, uint32 uiGiven, uint16 uiNamed)
{
	pszDest->Append(GetGivenName(HashMix32(pcPeople->GetSeed() * 131 + uiGiven)))->Append(" ")->Append(GetPersonFamily(pcPeople, uiNamed));
}


//////////////////////////////////////////////////////////////////////////
//
// What they were called, whoever has their number now.
//
//////////////////////////////////////////////////////////////////////////
void AppendDeadName(CChars* pszDest, CCityBehaviour* pcPeople, const SDead* psDead) { AppendNamed(pszDest, pcPeople, psDead->uiGiven, psDead->uiFamily); }


//////////////////////////////////////////////////////////////////////////
//
// A family has one name, and flatmates each have their own.  They keep it wherever they live.
//
//////////////////////////////////////////////////////////////////////////
void AppendPersonName(CChars* pszDest, CCityBehaviour* pcPeople, uint16 uiWho, CArrayTemplate<SReportLink>* pasLinks)
{
	size	uiStart;

	uiStart = pszDest->Length();
	AppendNamed(pszDest, pcPeople, pcPeople->GetGiven(uiWho), pcPeople->GetNamed(uiWho));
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

	for (ui = 0; ui < pcPeople->NumCases(); ui++)
	{
		psCase = pcPeople->GetCase(ui);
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
// Such as "angry with Mira Okafor, who's in the way".  False if nobody's bothered them.
//
//////////////////////////////////////////////////////////////////////////
static bool AppendMood(CChars* pszDest, CCityBehaviour* pcPeople, uint16 uiWho, CArrayTemplate<SReportLink>* pasLinks)
{
	SCityMood*	psMood;

	psMood = pcPeople->GetMood(uiWho);
	if ((psMood->uiMood == CMO_None) || (psMood->uiUntil <= pcPeople->GetTicks()))
	{
		return false;
	}
	if (psMood->uiMood == CMO_FedUp)
	{
		pszDest->Append(pcPeople->GetJam(uiWho)->bOnStair ? "fed up waiting on the stairs" : "fed up waiting behind others");
		pszDest->Append(pcPeople->GetJam(uiWho)->bAvoided ? "" : ", and going round");
		if (!pcPeople->GetSteps()->IsFree(uiWho))
		{
			pszDest->Append(": now ")->Append(pcPeople->GetTask(pcPeople->GetTaskOf(uiWho))->szName);
			pszDest->Append((pcPeople->IsGoing(uiWho) && (pcPeople->GetTaskOf(uiWho) != CTA_GoHome)) ? " (on the way there)" : "");
		}
		return true;
	}
	pszDest->Append((psMood->uiMood == CMO_Pushed) ? "annoyed with " : ((psMood->uiMood == CMO_Angry) ? "angry with " : "intimidated by "));
	AppendPersonName(pszDest, pcPeople, psMood->uiAbout, pasLinks);
	pszDest->Append((psMood->uiMood == CMO_Pushed) ? ", who pushed past them" : ", who's in the way");
	return true;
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

	if (pcPeople->GetWalkers()->IsAtBack(uiWho))
	{
		pszDest->Append(", at the back of what they came in");
		return;
	}
	if (pcPeople->GetWalkers()->IsGettingIn(uiWho))
	{
		pszDest->Append(", tapping in the car's code");
		return;
	}
	if (!pcPeople->GetWalkers()->IsInVehicle(uiWho))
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
		if (pcPeople->GetWalkers()->IsAtStop(uiWho))
		{
			szFor = pcPeople->GetWalkers()->IsAtPlatform(uiWho) ? ", waiting for a train" : ", waiting for a bus";
		}
		else
		{
			szFor = pcPeople->GetWalkers()->IsByLift(uiWho) ? ", waiting for the lift" : (pcPeople->GetWalkers()->IsHeldUp(uiWho) ? ", waiting behind others" : NULL);
		}
	}
	else if (pcPeople->GetWalkers()->IsInCar(uiWho))
	{
		pszDest->Append(", in the lift");
	}
	else if (!pcPeople->GetWalkers()->IsWalking(uiWho) && pcPeople->IsQueuing(uiWho))
	{
		szFor = ", waiting their turn";
	}
	if (szFor != NULL)
	{
		pszDest->Append(szFor);
		pszDest->Append(pcPeople->IsNearlyFedUp(uiWho) ? ", and running out of patience" : "");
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

	psLook = pcPeople->GetOnlooker(uiWho);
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

	if (!pcPeople->GetWalkers()->IsRiding(uiWho))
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

	if (!pcPeople->GetWalkers()->IsInRoad(uiWho))
	{
		return;
	}
	if (pcPeople->GetWalkers()->GetRoadside(uiWho) == RO_None)
	{
		pszDest->Append(pcPeople->GetWalkers()->Get(uiWho)->bRunning ? ", running across the road" : (pcPeople->IsHurried(uiWho) ? ", dashing across, as they're late" : ", dashing across the road"));
		return;
	}
	uiBy = pcPeople->GetWalkers()->Get(uiWho)->sPassing.uiRoadBy;
	if (pcPeople->GetWalkers()->GetRoadside(uiWho) == RO_Out)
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
	if (pcPeople->IsAtPost(uiWho) && (pcPeople->GetTaskOf(uiWho) == PTA_Work) && pcPeople->GetBrokenThings()->IsWorkBroken(uiWho))
	{
		pszDest->Append(", waiting for the machine to be mended");
	}
	if (pcPeople->IsTalking(uiWho) && !pcPeople->IsWith(uiWho, pcPeople->GetTalk(uiWho)->uiWith))
	{
		pszDest->Append(", talking to ");
		AppendPersonName(pszDest, pcPeople, pcPeople->GetTalk(uiWho)->uiWith, pasLinks);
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

	for (ui = 0; ui < pcPeople->NumCases(); ui++)
	{
		if ((pcPeople->GetCase(ui)->uiWho == uiWho) && (pcPeople->GetCase(ui)->uiState == CS_Caught))
		{
			return pcPeople->GetCase(ui)->uiDays != 0;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Such as "Mira Okafor, 34: watching television, bored".
//
//////////////////////////////////////////////////////////////////////////
void DescribePerson(CChars* pszDest, CCityBehaviour* pcPeople, uint16 uiWho, CArrayTemplate<SReportLink>* pasLinks)
{
	static const char*	aszNeeds[CN_Num] = { "hungry", "tired", "needing the toilet", "wanting a wash", "lonely", "bored", "frightened" };
	SWant*				psWant;
	SDoing*				psDoing;

	AppendPersonName(pszDest, pcPeople, uiWho, pasLinks);
	pszDest->Append(", ")->Append((int)(pcPeople->GetCreature(uiWho)->uiBorn / 365))->Append(": ");
	if (AppendMood(pszDest, pcPeople, uiWho, pasLinks))
	{
		return;
	}
	if (pcPeople->GetSteps()->IsFree(uiWho))
	{
		pszDest->Append((pcPeople->GetCreature(uiWho)->uiAge != CAG_Baby) ? "doing nothing" : (pcPeople->IsAsleep(uiWho) ? "asleep" : "awake"));
		return;
	}
	psDoing = pcPeople->GetSteps()->Get(uiWho);
	psWant = &psDoing->sWant;
	if (IsArrestTask(psWant->uiTask) && (psDoing->uiStep > 0) && (psWant->sReason.uiWho != BEHAVIOUR_NONE))
	{
		pszDest->Append("taking ");
		AppendPersonName(pszDest, pcPeople, psWant->sReason.uiWho, pasLinks);
		pszDest->Append(IsBoundForPrison(pcPeople, psWant->sReason.uiWho) ? " to prison" : " to the cells");
		AppendWhatFor(pszDest, pcPeople, psWant->sReason.uiWho, pasLinks);
		return;
	}
	pszDest->Append(pcPeople->GetTask(psWant->uiTask)->szName);
	pszDest->Append((pcPeople->IsGoing(uiWho) && pcPeople->GetWalkers()->IsWalking(uiWho) && (psWant->uiTask != CTA_GoHome)) ? " (on the way there)" : "");
	AppendMeanwhile(pszDest, pcPeople, uiWho, pasLinks);
	switch (psWant->sReason.uiLevel)
	{
	case BL_Reaction:
		pszDest->Append((psWant->uiTask == CTA_Leave) ? ", avoiding " : ((psWant->uiTask == PTA_BeHeld) ? ", taken in by " : ((psWant->sReason.uiWho != BEHAVIOUR_NONE) ? ": " : "")));
		break;
	case BL_Need:
		if (psWant->sReason.uiWhat < CN_Num)
		{
			pszDest->Append(", ")->Append(aszNeeds[psWant->sReason.uiWhat]);
		}
		return;
	case BL_Duty:
		if (psWant->sReason.uiWhat < PDU_Chore + PCH_Num)
		{
			pszDest->Append(", because ")->Append(gaszPersonDuties[psWant->sReason.uiWhat]);
			if (((psWant->uiTask == PTA_PickPocket) || (psWant->uiTask == PTA_Mug) || (psWant->uiTask == PTA_VisitPrison)) && (psWant->sReason.uiWho != BEHAVIOUR_NONE))
			{
				pszDest->Append(": ");
				AppendPersonName(pszDest, pcPeople, psWant->sReason.uiWho, pasLinks);
			}
		}
		return;
	case BL_Tie:
		pszDest->Append(((psWant->uiTask == PTA_SeeToBed) || pcPeople->IsVisitTask(psWant->uiTask)) ? ": " : (((pcPeople->GetInvite(uiWho)->uiTask == psWant->uiTask) || (pcPeople->GetAppointment(uiWho)->uiWith == psWant->sReason.uiWho) || (psWant->uiTask == PTA_PlayWith)) ? ", with " : ", for "));
		break;
	default:
		return;
	}
	if (psWant->sReason.uiWho != BEHAVIOUR_NONE)
	{
		AppendPersonName(pszDest, pcPeople, psWant->sReason.uiWho, pasLinks);
	}
	if ((psWant->uiTask == PTA_BeHeld) || IsArrestTask(psWant->uiTask))
	{
		AppendWhatFor(pszDest, pcPeople, (psWant->uiTask == PTA_BeHeld) ? uiWho : psWant->sReason.uiWho, pasLinks);
	}
}
