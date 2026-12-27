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
#include "CityBehaviour.h"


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
#define ALONE_YOUNGER		9						//Years: a child who's younger keeps off by themselves.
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
// Who's arguing, chasing or fighting whom, and what those near by do about it.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PassOnlookers(void)
{
	uint16	uiWho;
	size	ui;

	FindTroubles();
	for (ui = 0; ui < mcWalkers.NumWalking(); ui++)
	{
		uiWho = mcWalkers.GetWalking(ui);
		if (GetOnlooker(uiWho)->uiDoes != OL_Nothing)
		{
			PassOnlooker(uiWho);
		}
		else if ((mcTroubles.Num() > 0) && !IsTalking(uiWho))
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
SOnlooker* CCityBehaviour::GetOnlooker(uint16 uiWho) { return masOnlookers.Get(uiWho); }
CCityTroubles* CCityBehaviour::GetTroubles(void) { return &mcTroubles; }
CCityFights* CCityBehaviour::GetFightsSeen(void) { return &mcFights; }


//////////////////////////////////////////////////////////////////////////
//
// Two who only stare at each other aren't anything to stop for.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindTroubles(void)
{
	SCityQuarrel*	psQuarrel;
	SDoing*			psDoing;
	uint16			uiWho;
	uint16			uiThem;
	uint8			uiKind;
	bool			bNear;
	size			ui;

	for (ui = 0; ui < masQuarrels.NumElements(); ui++)
	{
		psQuarrel = masQuarrels.Get(ui);
		if (mcWalkers.IsSeen(psQuarrel->uiWho) && mcWalkers.IsSeen(psQuarrel->uiOther) && (GetMood(psQuarrel->uiWho)->uiMood == CMO_Angry) && (GetMood(psQuarrel->uiOther)->uiMood == CMO_Angry))
		{
			TellTrouble(psQuarrel->uiWho, psQuarrel->uiOther, CTR_Argument);
		}
	}
	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		psDoing = mpSteps->IsFree(uiWho) ? NULL : mpSteps->Get(uiWho);
		uiThem = ((psDoing != NULL) && ((psDoing->sWant.uiTask == PTA_Fight) || IsArrestTask(psDoing->sWant.uiTask))) ? GetThem(uiWho) : (uint16)BEHAVIOUR_NONE;
		if (uiThem == BEHAVIOUR_NONE)
		{
			continue;
		}
		bNear = IsWithin(uiWho, uiThem, 1);
		uiKind = (psDoing->sWant.uiTask == PTA_Fight) ? (uint8)CTR_Brawl : (uint8)CTR_Arrest;
		if (bNear ? ((uiKind == CTR_Brawl) ? IsFighting(uiWho) : (psDoing->uiStep < TROUBLE_STEPS)) : (psDoing->uiStep == 0))
		{
			TellTrouble(uiWho, uiThem, bNear ? uiKind : (uint8)CTR_Chase);
		}
	}
	mcTroubles.DropOld(muiTicks);
}


//////////////////////////////////////////////////////////////////////////
//
// Between the two of them, or where whoever's run after is.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::TellTrouble(uint16 uiWho, uint16 uiOther, uint8 uiKind)
{
	SInt32Vec3	sOne;
	SInt32Vec3	sOther;
	SPlace		sPlace;

	sPlace = mcWalkers.IsWalking(uiOther) ? mcWalkers.GetPlace(uiOther) : GetPlace(uiOther);
	if ((GetPlaceStorey(sPlace) == CITY_PLACE_INSIDE) || !mcWalkers.IsShown(sPlace))
	{
		return;
	}
	sOne = GetFeet(uiWho);
	sOther = GetFeet(uiOther);
	if (uiKind != CTR_Chase)
	{
		sOther.Init((sOne.x + sOther.x) / 2, (sOne.y + sOther.y) / 2, sOther.z);
	}
	mcTroubles.Tell(uiWho, uiOther, uiKind, sPlace, sOther, muiTicks);
}


//////////////////////////////////////////////////////////////////////////
//
// Where they are in WALK_UNITS, on the way or not.  How high up that is isn't known for whoever's not on their way.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec3 CCityBehaviour::GetFeet(uint16 uiWho)
{
	SCityFighter*	psFighter;
	SInt32Vec2		sFine;

	psFighter = mcFights.FindFighter(uiWho);
	if (psFighter != NULL)
	{
		sFine.Init(psFighter->sFeet.x / WALK_UNITS, psFighter->sFeet.y / WALK_UNITS);
		return SInt32Vec3(psFighter->sFeet.x, psFighter->sFeet.y, msParts.pcWays->GetFloorHeight(sFine, mcFights.FindOf(uiWho)->iStorey));
	}
	if (mcWalkers.IsSeen(uiWho))
	{
		return mcWalkers.Get(uiWho)->sPlace;
	}
	sFine = GetPlaceFine(GetPlace(uiWho));
	return SInt32Vec3(sFine.x * WALK_UNITS + WALK_UNITS / 2, sFine.y * WALK_UNITS + WALK_UNITS / 2, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Each makes up their mind once about each trouble that they see on their way.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::NoticeTrouble(uint16 uiWho)
{
	SCityTrouble*	psTrouble;
	SOnlooker*		psLook;

	if (!mcWalkers.IsOnFoot(mcWalkers.Get(uiWho)) || (mcWalkers.Get(uiWho)->uiLeg == WK_Over) || mcWalkers.IsOnStair(uiWho))
	{
		return;
	}
	psLook = GetOnlooker(uiWho);
	psTrouble = mcTroubles.FindInSight(uiWho, mcWalkers.GetPlace(uiWho), mcWalkers.Get(uiWho)->sPlace);
	if ((psTrouble == NULL) || (psTrouble->uiNumber == psLook->uiNumber))
	{
		return;
	}
	psLook->uiNumber = psTrouble->uiNumber;
	psLook->uiKind = psTrouble->uiKind;
	psLook->uiDoes = ChooseOnlook(uiWho, psTrouble);
	psLook->uiFrom = muiTicks;
	psLook->uiUntil = 0;
	psLook->sGoal = mcWalkers.Get(uiWho)->sGoal;
	if ((psLook->uiDoes == OL_KeepsOff) && (psTrouble->uiKind == CTR_Brawl))
	{
		GetMood(uiWho)->uiFearUntil = muiTicks + FRIGHT_LASTS;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Parents and children keep off, and so do the timid.  Of the others who've time for it the bold are the likeliest to stop.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityBehaviour::ChooseOnlook(uint16 uiWho, SCityTrouble* psTrouble)
{
	uint8	uiLevel;
	int32	iChance;
	bool	bOnDuty;

	uiLevel = mpSteps->IsFree(uiWho) ? (uint8)BL_Reaction : mpSteps->Get(uiWho)->sWant.sReason.uiLevel;
	if ((uiLevel == BL_Reaction) || mcWalkers.IsBeside(uiWho) || mcWalkers.Get(uiWho)->bRunning || IsOnBeat(uiWho))
	{
		return OL_Nothing;
	}
	if (HasChildAlong(uiWho) || (GetScaleSide(GetCreature(uiWho)->uiScales, CSC_Bold) == SS_Second))
	{
		return OL_KeepsOff;
	}
	bOnDuty = (uiLevel == BL_Duty) && (psTrouble->uiKind == CTR_Brawl) && !IsHurried(uiWho) && !IsWorking(uiWho);
	if (!bOnDuty && !HasTimeToStand(uiWho))
	{
		return OL_Nothing;
	}
	iChance = (GetScaleSide(GetCreature(uiWho)->uiScales, CSC_Bold) == SS_First) ? WATCH_BOLD : WATCH_EVEN;
	iChance -= (psTrouble->uiKind == CTR_Argument) ? WATCH_ARGUMENT : (bOnDuty ? WATCH_ON_DUTY : 0);
	return (uint8)(((int32)(HashMix32(muiSeed * 77 + uiWho * 5u + psTrouble->uiNumber * 65537u) % 100) < iChance) ? OL_Watches : OL_Nothing);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they're a young child, carry a baby or have a child beside them.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::HasChildAlong(uint16 uiWho)
{
	uint16	uiOther;
	size	ui;

	if ((GetTended(uiWho) != BEHAVIOUR_NONE) || (GetCreature(uiWho)->uiBorn < ALONE_YOUNGER * 365))
	{
		return true;
	}
	for (ui = 0; ui < mcWalkers.NumWalking(); ui++)
	{
		uiOther = mcWalkers.GetWalking(ui);
		if (mcWalkers.IsBeside(uiOther) && (mcWalkers.Get(uiOther)->uiBeside == uiWho) && (GetCreature(uiOther)->uiAge == CAG_Child))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody has who's on duty or due somewhere, or needs the toilet.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::HasTimeToStand(uint16 uiWho)
{
	SWant*	psWant;

	psWant = &mpSteps->Get(uiWho)->sWant;
	return (psWant->sReason.uiLevel != BL_Duty) && (psWant->uiTask != PTA_Toilet) && !IsHurried(uiWho) && !IsDue(uiWho, WATCH_SPARE);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever stands there and is in somebody's way moves on, and so does whoever's found something else to do.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PassOnlooker(uint16 uiWho)
{
	SCityTrouble*	psTrouble;
	SOnlooker*		psLook;
	bool			bStill;

	psLook = GetOnlooker(uiWho);
	psTrouble = mcTroubles.GetByNumber(psLook->uiNumber);
	bStill = mcWalkers.IsStill(uiWho);
	if ((!bStill && (psTrouble == NULL)) || !psLook->sGoal.Is(mcWalkers.Get(uiWho)->sGoal) || (bStill && (IsHurried(uiWho) || IsInTheWay(uiWho))))
	{
		EndOnlook(uiWho);
		return;
	}
	if (psTrouble == NULL)
	{
		psLook->uiUntil = (psLook->uiUntil != 0) ? psLook->uiUntil : muiTicks + LINGER_LEAST + HashMix32(uiWho * 3u + psLook->uiNumber) % LINGER_MORE;
		if (psLook->uiUntil <= muiTicks)
		{
			EndOnlook(uiWho);
		}
		return;
	}
	if (psLook->uiDoes == OL_Watches)
	{
		WatchTrouble(uiWho, psTrouble);
	}
	else if (psLook->uiDoes == OL_KeepsOff)
	{
		KeepOffTrouble(uiWho, psTrouble);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They go on walking until they're a few steps from it, and then stand and look.  A chase goes by them.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::WatchTrouble(uint16 uiWho, SCityTrouble* psTrouble)
{
	SOnlooker*	psLook;
	SInt32Vec3	sFeet;
	int32		iFar;
	int32		iMost;

	psLook = GetOnlooker(uiWho);
	sFeet = mcWalkers.Get(uiWho)->sPlace;
	iFar = GetPassFar(sFeet, psTrouble->sMiddle);
	if (mcWalkers.IsStill(uiWho))
	{
		if ((muiTicks - psLook->uiFrom > WATCH_MOST) || (iFar > TROUBLE_SEEN_FAR))
		{
			EndOnlook(uiWho);
			return;
		}
		mcWalkers.FaceWhat(uiWho, psTrouble->sMiddle);
		return;
	}
	if (!mcTroubles.IsInSight(psTrouble, mcWalkers.GetPlace(uiWho), sFeet) || (psTrouble->uiWatching >= WATCH_PEOPLE))
	{
		EndOnlook(uiWho);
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
void CCityBehaviour::KeepOffTrouble(uint16 uiWho, SCityTrouble* psTrouble)
{
	SOnlooker*	psLook;
	int32		iFar;

	psLook = GetOnlooker(uiWho);
	iFar = GetPassFar(mcWalkers.Get(uiWho)->sPlace, psTrouble->sMiddle);
	if (mcWalkers.IsStill(uiWho))
	{
		if (muiTicks - psLook->uiFrom > SHY_MOST)
		{
			EndOnlook(uiWho);
			return;
		}
		mcWalkers.FaceWhat(uiWho, psTrouble->sMiddle);
		return;
	}
	if ((iFar <= SHY_FAR) || (psTrouble->uiKind == CTR_Chase) || !mcWalkers.IsWayNear(uiWho, psTrouble->sMiddle, SHY_FAR))
	{
		EndOnlook(uiWho);
		return;
	}
	if (mcWalkers.GoAnotherWay(uiWho) || mcWalkers.GoRound(uiWho, psTrouble->uiWho))
	{
		psLook->uiDoes = OL_GoesRound;
		return;
	}
	if (!HasTimeToStand(uiWho))
	{
		EndOnlook(uiWho);		//They hurry by.
		return;
	}
	StandStill(uiWho, psTrouble->sMiddle);
}


//////////////////////////////////////////////////////////////////////////
//
// If they're in nobody's way there.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::StandStill(uint16 uiWho, SInt32Vec3 sLookAt)
{
	if (!IsClearToStand(uiWho))
	{
		return false;
	}
	mcWalkers.SetStill(uiWho, true);
	mcWalkers.FaceWhat(uiWho, sLookAt);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Out of doors or in a room, out of everybody's way.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsClearToStand(uint16 uiWho)
{
	SPlace	sPlace;

	sPlace = mcWalkers.GetPlace(uiWho);
	return (mcWalkers.Get(uiWho)->sPassing.uiState == PS_None) && !mcWalkers.IsOnStair(uiWho) && !mcWalkers.IsInRoad(uiWho) && mcStanding.IsOutOfTheWay(sPlace, msParts.pcWays->GetRoomAt(sPlace)) && IsLastInLine(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// They go on.  They don't stop for the same trouble again.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::EndOnlook(uint16 uiWho)
{
	mcWalkers.SetStill(uiWho, false);
	GetOnlooker(uiWho)->uiDoes = OL_Nothing;
}


//////////////////////////////////////////////////////////////////////////
//
// Those who are only standing or waiting there look too.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindTroubleSide(uint16 uiWho, uint8* puiFacing)
{
	SCityTrouble*	psTrouble;
	SInt32Vec3		sFeet;

	if (mcTroubles.Num() == 0)
	{
		return false;
	}
	sFeet = GetFeet(uiWho);
	psTrouble = mcTroubles.FindInSight(uiWho, mcWalkers.IsWalking(uiWho) ? mcWalkers.GetPlace(uiWho) : GetPlace(uiWho), sFeet);
	if (psTrouble == NULL)
	{
		return false;
	}
	FaceSide(sFeet, psTrouble->sMiddle, puiFacing);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What a street has to be known for before they go round it on their way, of 255, or 0 if they never do.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityBehaviour::FindShuns(uint16 uiWho)
{
	bool	bDark;
	bool	bTimid;

	if (mcWalkers.Get(uiWho)->bRunning || IsOnBeat(uiWho) || (GetScaleSide(GetCreature(uiWho)->uiScales, CSC_Bold) == SS_First))
	{
		return 0;
	}
	bDark = IsDark();
	bTimid = (GetScaleSide(GetCreature(uiWho)->uiScales, CSC_Bold) == SS_Second) || (GetCreature(uiWho)->uiAge == CAG_Child);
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
void CCityBehaviour::TellPaths(void)
{
	SInt32Vec2	sCell;

	for (sCell.y = 0; sCell.y < msParts.pcCity->mcLayout.GetDepth(); sCell.y++)
	{
		for (sCell.x = 0; sCell.x < msParts.pcCity->mcLayout.GetWidth(); sCell.x++)
		{
			msParts.pcPaths->SetTrouble(sCell.x, sCell.y, mcLayers.Get(CITY_LAYER_CRIME, sCell));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Such as ", stopped to watch an argument".
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::AppendOnlook(CChars* pszDest, uint16 uiWho)
{
	static const char*	aszTroubles[CTR_Num] = { "an argument", "a chase", "an arrest", "a fight" };
	SOnlooker*			psLook;

	psLook = GetOnlooker(uiWho);
	if (!mcWalkers.IsWalking(uiWho) || (psLook->uiDoes == OL_Nothing) || ((psLook->uiDoes != OL_GoesRound) && !mcWalkers.IsStill(uiWho)))
	{
		return;
	}
	pszDest->Append((psLook->uiDoes == OL_GoesRound) ? ", going round " : ((psLook->uiDoes == OL_Watches) ? ", stopped to watch " : ", keeping away from "));
	pszDest->Append(aszTroubles[psLook->uiKind]);
}

