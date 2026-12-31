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
//////////////////////////////////////////////////////////////////////////
//
// Trouble as whoever's near it takes it: who keeps off, who stops to look and for how long, and what becomes known of the place.
//
//////////////////////////////////////////////////////////////////////////
#include "BaseLib/IntegerHelper.h"
#include "CityBehaviour.h"
#include "CityOnlookers.h"
#include "CityUnits.h"


#define WATCH_NEAR			(TRAFFIC_CELL * 5 / 4)	//Nobody stops to look nearer than this,
#define WATCH_FAR			(TRAFFIC_CELL * 5 / 2)	//or further off, and each has their own distance.
#define WATCH_PEOPLE		12						//At most, for one trouble.
#define WATCH_MOST			500						//Ticks that anybody does.
#define WATCH_SPARE			20						//Minutes until they're due somewhere, or they've no time for it.
#define WATCH_BOLD			85						//Of 100 who have, how many of the bold stop for it,
#define WATCH_EVEN			55						//and of those who are nothing in particular.
#define WATCH_ARGUMENT		25						//So many fewer for an argument,
#define WATCH_ON_DUTY		25						//and of those on their way to work, who only do for a fight.
#define LINGER_LEAST		10						//Ticks that they're still there for once it's over,
#define LINGER_MORE			50						//and how much longer some are.
#define SHY_FAR				(TRAFFIC_CELL * 2)		//Those who keep off don't go nearer than this,
#define SHY_MOST			300						//for so many ticks.
#define FRIGHT_LASTS		600						//Ticks.
#define TROUBLE_STEPS		4						//Of an arrest: after that they're taken away.
#define SHUNS_TIMID_DARK	40						//What a street's known for that the timid keep off by night,
#define SHUNS_DARK			100						//that anybody does who isn't bold,
#define SHUNS_TIMID			120						//and that the timid and children do by day.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void SOnlooker::Init(void)
{
	sGoal.Init(0, 0);
	uiFrom = 0;
	uiUntil = 0;
	uiNumber = TROUBLE_NONE;
	uiKind = CTR_Argument;
	uiDoes = OL_Nothing;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityOnlookers::Init(CCityBehaviour* pcPeople)
{
	mpcPeople = pcPeople;
}


//////////////////////////////////////////////////////////////////////////
//
// Who's arguing, chasing or fighting whom, and what those near by do about it.
//
//////////////////////////////////////////////////////////////////////////
void CCityOnlookers::Pass(void)
{
	uint16	uiWho;
	size	ui;

	FindTroubles();
	for (ui = 0; ui < mpcPeople->GetWalkers()->NumWalking(); ui++)
	{
		uiWho = mpcPeople->GetWalkers()->GetWalking(ui);
		if (Get(uiWho)->uiDoes != OL_Nothing)
		{
			PassOf(uiWho);
		}
		else if ((mpcPeople->GetTroubles()->Num() > 0) && !mpcPeople->GetTalks()->IsTalking(uiWho))
		{
			NoticeTrouble(uiWho);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SOnlooker* CCityOnlookers::Get(uint16 uiWho) { return &mpcPeople->GetPersonNow(uiWho)->sOnlooker; }


//////////////////////////////////////////////////////////////////////////
//
// Two who only stare at each other aren't anything to stop for.
//
//////////////////////////////////////////////////////////////////////////
void CCityOnlookers::FindTroubles(void)
{
	SCityQuarrel*	psQuarrel;
	SDoing*			psDoing;
	uint16			uiWho;
	uint16			uiThem;
	uint8			uiKind;
	bool			bNear;
	size			ui;

	for (ui = 0; ui < mpcPeople->GetMoods()->NumQuarrels(); ui++)
	{
		psQuarrel = mpcPeople->GetMoods()->GetQuarrel(ui);
		if (mpcPeople->GetWalkers()->IsSeen(psQuarrel->uiWho) && mpcPeople->GetWalkers()->IsSeen(psQuarrel->uiOther) && (mpcPeople->GetMoods()->Get(psQuarrel->uiWho)->uiMood == CMO_Angry) && (mpcPeople->GetMoods()->Get(psQuarrel->uiOther)->uiMood == CMO_Angry))
		{
			TellTrouble(psQuarrel->uiWho, psQuarrel->uiOther, CTR_Argument);
		}
	}
	for (uiWho = 0; uiWho < mpcPeople->NumWhos(); uiWho++)
	{
		psDoing = mpcPeople->GetSteps()->IsFree(uiWho) ? NULL : mpcPeople->GetSteps()->Get(uiWho);
		uiThem = ((psDoing != NULL) && ((psDoing->sWant.uiTask == PTA_Fight) || (psDoing->sWant.uiTask == PTA_RunAfter) || IsArrestTask(psDoing->sWant.uiTask))) ? mpcPeople->GetThem(uiWho) : (uint16)BEHAVIOUR_NONE;
		if ((psDoing != NULL) && (psDoing->sWant.uiTask == PTA_HandOver) && (psDoing->uiStep == 0))
		{
			TellTrouble(mpcPeople->GetThem(uiWho), uiWho, CTR_Robbery);
		}
		if (uiThem == BEHAVIOUR_NONE)
		{
			continue;
		}
		bNear = mpcPeople->IsWithin(uiWho, uiThem, 1);
		uiKind = (psDoing->sWant.uiTask == PTA_Fight) ? (uint8)CTR_Brawl : (uint8)CTR_Arrest;
		if (bNear ? ((uiKind == CTR_Brawl) ? mpcPeople->GetFights()->IsFighting(uiWho) : (psDoing->uiStep < TROUBLE_STEPS)) : (psDoing->uiStep == 0))
		{
			TellTrouble(uiWho, uiThem, bNear ? uiKind : (uint8)CTR_Chase);
		}
	}
	mpcPeople->GetTroubles()->DropOld(mpcPeople->GetTicks());
}


//////////////////////////////////////////////////////////////////////////
//
// Between the two of them, or where whoever's run after is.
//
//////////////////////////////////////////////////////////////////////////
void CCityOnlookers::TellTrouble(uint16 uiWho, uint16 uiOther, uint8 uiKind)
{
	SInt32Vec3	sOne;
	SInt32Vec3	sOther;
	SPlace		sPlace;

	sPlace = mpcPeople->GetWalkers()->IsWalking(uiOther) ? mpcPeople->GetWalkers()->GetPlace(uiOther) : mpcPeople->GetPlace(uiOther);
	if ((GetPlaceStorey(sPlace) == CITY_PLACE_INSIDE) || !mpcPeople->GetWalkers()->IsShown(sPlace))
	{
		return;
	}
	sOne = mpcPeople->GetFeet(uiWho);
	sOther = mpcPeople->GetFeet(uiOther);
	if (uiKind != CTR_Chase)
	{
		sOther.Init((sOne.x + sOther.x) / 2, (sOne.y + sOther.y) / 2, sOther.z);
	}
	mpcPeople->GetTroubles()->Tell(uiWho, uiOther, uiKind, sPlace, sOther, mpcPeople->GetTicks());
}


//////////////////////////////////////////////////////////////////////////
//
// Each makes up their mind once about each trouble that they see on their way.
//
//////////////////////////////////////////////////////////////////////////
void CCityOnlookers::NoticeTrouble(uint16 uiWho)
{
	SCityTrouble*	psTrouble;
	SOnlooker*		psLook;

	if (!mpcPeople->GetWalkers()->IsOnFoot(mpcPeople->GetWalkers()->Get(uiWho)) || (mpcPeople->GetWalkers()->Get(uiWho)->uiLeg == WK_Over) || mpcPeople->GetWalkers()->GetMeetings()->IsOnStair(uiWho))
	{
		return;
	}
	psLook = Get(uiWho);
	psTrouble = mpcPeople->GetTroubles()->FindInSight(uiWho, mpcPeople->GetWalkers()->GetPlace(uiWho), mpcPeople->GetWalkers()->Get(uiWho)->sPlace);
	if ((psTrouble == NULL) || (psTrouble->uiNumber == psLook->uiNumber))
	{
		return;
	}
	psLook->uiNumber = psTrouble->uiNumber;
	psLook->uiKind = psTrouble->uiKind;
	psLook->uiDoes = Choose(uiWho, psTrouble);
	psLook->uiFrom = mpcPeople->GetTicks();
	psLook->uiUntil = 0;
	psLook->sGoal = mpcPeople->GetWalkers()->Get(uiWho)->sGoal;
	if ((psLook->uiDoes == OL_KeepsOff) && ((psTrouble->uiKind == CTR_Brawl) || (psTrouble->uiKind == CTR_Robbery)))
	{
		mpcPeople->GetMoods()->Get(uiWho)->uiFearUntil = mpcPeople->GetTicks() + FRIGHT_LASTS;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Parents and children keep off, and so do the timid, and from a robbery everybody does who isn't bold.  Of the others who've time for it the bold are the likeliest to stop.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityOnlookers::Choose(uint16 uiWho, SCityTrouble* psTrouble)
{
	EScaleSide	eBold;
	uint8		uiLevel;
	int32		iChance;
	bool		bOnDuty;

	uiLevel = mpcPeople->GetSteps()->IsFree(uiWho) ? (uint8)BL_Reaction : mpcPeople->GetSteps()->Get(uiWho)->sWant.sReason.uiLevel;
	if ((uiLevel == BL_Reaction) || mpcPeople->GetWalkers()->GetCompany()->IsBeside(uiWho) || mpcPeople->GetWalkers()->Get(uiWho)->bRunning || mpcPeople->IsOnBeat(uiWho))
	{
		return OL_Nothing;
	}
	eBold = GetScaleSide(mpcPeople->GetCreature(uiWho)->uiScales, CSC_Bold);
	if (mpcPeople->GetChildren()->HasAlong(uiWho) || (eBold == SS_Second) || ((psTrouble->uiKind == CTR_Robbery) && (eBold != SS_First)))
	{
		return OL_KeepsOff;
	}
	bOnDuty = (uiLevel == BL_Duty) && (psTrouble->uiKind == CTR_Brawl) && !mpcPeople->GetGaits()->IsHurried(uiWho) && !mpcPeople->GetWork()->IsWorking(uiWho);
	if (!bOnDuty && !HasTimeToStand(uiWho))
	{
		return OL_Nothing;
	}
	iChance = (eBold == SS_First) ? WATCH_BOLD : WATCH_EVEN;
	iChance -= (psTrouble->uiKind == CTR_Argument) ? WATCH_ARGUMENT : (bOnDuty ? WATCH_ON_DUTY : 0);
	return (uint8)(((int32)(HashMix32(mpcPeople->GetSeed() * 77 + uiWho * 5u + psTrouble->uiNumber * 65537u) % 100) < iChance) ? OL_Watches : OL_Nothing);
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody has who's on duty or due somewhere, or needs the toilet.
//
//////////////////////////////////////////////////////////////////////////
bool CCityOnlookers::HasTimeToStand(uint16 uiWho)
{
	SWant*	psWant;

	psWant = &mpcPeople->GetSteps()->Get(uiWho)->sWant;
	return (psWant->sReason.uiLevel != BL_Duty) && (psWant->uiTask != PTA_Toilet) && !mpcPeople->GetGaits()->IsHurried(uiWho) && !mpcPeople->GetWork()->IsDue(uiWho, WATCH_SPARE);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever stands there and is in somebody's way moves on, and so does whoever's found something else to do.
//
//////////////////////////////////////////////////////////////////////////
void CCityOnlookers::PassOf(uint16 uiWho)
{
	SCityTrouble*	psTrouble;
	SOnlooker*		psLook;
	bool			bStill;

	psLook = Get(uiWho);
	psTrouble = mpcPeople->GetTroubles()->GetByNumber(psLook->uiNumber);
	bStill = mpcPeople->GetWalkers()->IsStill(uiWho);
	if ((!bStill && (psTrouble == NULL)) || !psLook->sGoal.Is(mpcPeople->GetWalkers()->Get(uiWho)->sGoal) || (bStill && (mpcPeople->GetGaits()->IsHurried(uiWho) || mpcPeople->GetWaiting()->IsInTheWay(uiWho))))
	{
		End(uiWho);
		return;
	}
	if (psTrouble == NULL)
	{
		psLook->uiUntil = (psLook->uiUntil != 0) ? psLook->uiUntil : mpcPeople->GetTicks() + LINGER_LEAST + HashMix32(uiWho * 3u + psLook->uiNumber) % LINGER_MORE;
		if (psLook->uiUntil <= mpcPeople->GetTicks())
		{
			End(uiWho);
		}
		return;
	}
	if (psLook->uiDoes == OL_Watches)
	{
		Watch(uiWho, psTrouble);
	}
	else if (psLook->uiDoes == OL_KeepsOff)
	{
		KeepOff(uiWho, psTrouble);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They go on walking until they're a few steps from it, and then stand and look.  A chase goes by them.
//
//////////////////////////////////////////////////////////////////////////
void CCityOnlookers::Watch(uint16 uiWho, SCityTrouble* psTrouble)
{
	SOnlooker*	psLook;
	SInt32Vec3	sFeet;
	int32		iFar;
	int32		iMost;

	psLook = Get(uiWho);
	sFeet = mpcPeople->GetWalkers()->Get(uiWho)->sPlace;
	iFar = GetPassFar(sFeet, psTrouble->sMiddle);
	if (mpcPeople->GetWalkers()->IsStill(uiWho))
	{
		if ((mpcPeople->GetTicks() - psLook->uiFrom > WATCH_MOST) || (iFar > TROUBLE_SEEN_FAR))
		{
			End(uiWho);
			return;
		}
		mpcPeople->GetWalkers()->FaceWhat(uiWho, psTrouble->sMiddle);
		return;
	}
	if (!mpcPeople->GetTroubles()->IsInSight(psTrouble, mpcPeople->GetWalkers()->GetPlace(uiWho), sFeet) || (psTrouble->uiWatching >= WATCH_PEOPLE))
	{
		End(uiWho);
		return;
	}
	iMost = (psTrouble->uiKind == CTR_Chase) ? TROUBLE_SEEN_FAR : (WATCH_NEAR + (int32)(HashMix32(uiWho * 11u + psTrouble->uiNumber) % (WATCH_FAR - WATCH_NEAR)));
	if ((iFar >= WATCH_NEAR) && (iFar <= iMost) && StandStill(uiWho, psTrouble->sMiddle))
	{
		psTrouble->uiWatching++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Another way if there's one, or else no nearer until it's over.  Whoever's too near already, or doesn't go by it, goes on.
//
//////////////////////////////////////////////////////////////////////////
void CCityOnlookers::KeepOff(uint16 uiWho, SCityTrouble* psTrouble)
{
	SOnlooker*	psLook;
	int32		iFar;

	psLook = Get(uiWho);
	iFar = GetPassFar(mpcPeople->GetWalkers()->Get(uiWho)->sPlace, psTrouble->sMiddle);
	if (mpcPeople->GetWalkers()->IsStill(uiWho))
	{
		if (mpcPeople->GetTicks() - psLook->uiFrom > SHY_MOST)
		{
			End(uiWho);
			return;
		}
		mpcPeople->GetWalkers()->FaceWhat(uiWho, psTrouble->sMiddle);
		return;
	}
	if ((iFar <= SHY_FAR) || (psTrouble->uiKind == CTR_Chase) || !mpcPeople->GetWalkers()->IsWayNear(uiWho, psTrouble->sMiddle, SHY_FAR))
	{
		End(uiWho);
		return;
	}
	if (mpcPeople->GetWalkers()->GoAnotherWay(uiWho) || mpcPeople->GetWalkers()->GetMeetings()->GoRound(uiWho, psTrouble->uiWho))
	{
		psLook->uiDoes = OL_GoesRound;
		return;
	}
	if (!HasTimeToStand(uiWho))
	{
		End(uiWho);		//They hurry by.
		return;
	}
	StandStill(uiWho, psTrouble->sMiddle);
}


//////////////////////////////////////////////////////////////////////////
//
// If they're in nobody's way there.
//
//////////////////////////////////////////////////////////////////////////
bool CCityOnlookers::StandStill(uint16 uiWho, SInt32Vec3 sLookAt)
{
	if (!IsClearToStand(uiWho))
	{
		return false;
	}
	mpcPeople->GetWalkers()->SetStill(uiWho, true);
	mpcPeople->GetWalkers()->FaceWhat(uiWho, sLookAt);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Out of doors or in a room, out of everybody's way.
//
//////////////////////////////////////////////////////////////////////////
bool CCityOnlookers::IsClearToStand(uint16 uiWho)
{
	SPlace	sPlace;

	sPlace = mpcPeople->GetWalkers()->GetPlace(uiWho);
	return (mpcPeople->GetWalkers()->Get(uiWho)->sPassing.uiState == PS_None) && !mpcPeople->GetWalkers()->GetMeetings()->IsOnStair(uiWho) && !mpcPeople->GetWalkers()->GetRoadside()->IsInRoad(uiWho) && mpcPeople->GetStanding()->IsOutOfTheWay(sPlace, mpcPeople->GetRoomAt(sPlace)) && mpcPeople->GetWaiting()->IsLastInLine(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// They go on.  They don't stop for the same trouble again.
//
//////////////////////////////////////////////////////////////////////////
void CCityOnlookers::End(uint16 uiWho)
{
	mpcPeople->GetWalkers()->SetStill(uiWho, false);
	Get(uiWho)->uiDoes = OL_Nothing;
}


//////////////////////////////////////////////////////////////////////////
//
// What a street has to be known for before they go round it on their way, of 255, or 0 if they never do.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityOnlookers::FindShuns(uint16 uiWho)
{
	bool	bDark;
	bool	bTimid;

	if (mpcPeople->GetWalkers()->Get(uiWho)->bRunning || mpcPeople->IsOnBeat(uiWho) || ((GetScaleSide(mpcPeople->GetCreature(uiWho)->uiScales, CSC_Bold) == SS_First) && !mpcPeople->GetCrimes()->FeelsUnsafe(uiWho)))
	{
		return 0;
	}
	bDark = mpcPeople->IsDark();
	bTimid = (GetScaleSide(mpcPeople->GetCreature(uiWho)->uiScales, CSC_Bold) == SS_Second) || (mpcPeople->GetCreature(uiWho)->uiAge == CAG_Child) || mpcPeople->GetCrimes()->FeelsUnsafe(uiWho);
	if (bDark)
	{
		return (uint8)(bTimid ? SHUNS_TIMID_DARK : SHUNS_DARK);
	}
	return (uint8)(bTimid ? SHUNS_TIMID : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// What each street's known for, as the layers have it.
//
//////////////////////////////////////////////////////////////////////////
void CCityOnlookers::TellPaths(void)
{
	SInt32Vec2	sCell;

	for (sCell.y = 0; sCell.y < mpcPeople->GetParts()->pcCity->GetLayout()->GetDepth(); sCell.y++)
	{
		for (sCell.x = 0; sCell.x < mpcPeople->GetParts()->pcCity->GetLayout()->GetWidth(); sCell.x++)
		{
			mpcPeople->GetParts()->pcPaths->SetTrouble(sCell.x, sCell.y, mpcPeople->GetLayers()->Get(CITY_LAYER_CRIME, sCell));
		}
	}
}

