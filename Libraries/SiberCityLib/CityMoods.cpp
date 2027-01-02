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
// What comes of two who are in each other's way, of a jam and of waiting in a queue: who gives way, pushes past, gives up or gets angry.
//
//////////////////////////////////////////////////////////////////////////
#include <stdlib.h>
#include "BaseLib/HashOf.h"
#include "BaseLib/IntegerHelper.h"
#include "CityBehaviour.h"
#include "CityMoods.h"
#include "CityUnits.h"
#include "SavedItems.h"


#define ANGER_EVEN				50		//Of 100: how likely somebody who's nothing in particular is to get angry,
#define ANGER_TEMPER			45		//and what being hot-tempered or calm,
#define ANGER_BOLD				30		//bold or timid,
#define ANGER_HURRIED			15		//late,
#define ANGER_TIRED				15		//tired,
#define ANGER_DISLIKED			25		//and what they think of each other have to do with it.
#define ANGER_TIRED_AT			90		//As little left as this.
#define STARE_TICKS				24		//That two stand there before one lets the other by,
#define ARGUE_LEAST				60		//and that they argue for if they're both angry.
#define ARGUE_MOST				160
#define FIGHT_BLOCKED_ONE_IN	250		//Of the arguments of someone who's hot-tempered.
#define FIGHT_HELD				100		//Ticks that whoever's gone for stays there.
#define BLOCKED_RESENTED		-6
#define PUSHED_RESENTED			-2
#define PUSHED_ONE_IN			4		//Of the hot-tempered who are pushed don't put up with it,
#define PUSHED_TICKS			60		//if they get to say so within this.
#define MOOD_LASTS				80		//Ticks after it's over that clicking on them still tells of it.
#define FEAR_LASTS				600


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void SCityMood::Init(void)
{
	uiMood = CMO_None;
	uiAnger = 0;
	uiAbout = BEHAVIOUR_NONE;
	uiUntil = 0;
	uiFearUntil = 0;
	uiWaited = 0;
	uiSpare = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityMoods::Init(CCityBehaviour* pcPeople)
{
	mpcPeople = pcPeople;
	masQuarrels.Init();
	masPushed.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityMoods::Kill(void)
{
	masPushed.Kill();
	masQuarrels.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityMoods::Write(CFileWriter* pcFile)
{
	ReturnOnFalse(WriteItems(pcFile, &masQuarrels));
	return WriteItems(pcFile, &masPushed);
}
bool CCityMoods::Read(CFileReader* pcFile)
{
	ReturnOnFalse(ReadItems(pcFile, &masQuarrels, UINT16_MAX));
	return ReadItems(pcFile, &masPushed, UINT16_MAX);
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody's cross with anybody yet.
//
//////////////////////////////////////////////////////////////////////////
void CCityMoods::Make(void)
{
	masQuarrels.ReInit();
	masPushed.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// How angry someone gets with whoever's in their way, of 100.  A child always gives way to somebody who's grown.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityMoods::FindAnger(uint16 uiWho, uint16 uiOther)
{
	SCreature*	psCreature;
	EScaleSide	eCalm;
	EScaleSide	eBold;
	int32		iAnger;
	int32		iFeeling;

	psCreature = mpcPeople->GetCreature(uiWho);
	if ((psCreature->uiAge <= CAG_Child) && (mpcPeople->GetCreature(uiOther)->uiAge > CAG_Child))
	{
		return 0;
	}
	eCalm = GetScaleSide(psCreature->uiScales, CSC_Calm);
	eBold = GetScaleSide(psCreature->uiScales, CSC_Bold);
	iFeeling = mpcPeople->GetTies()->GetFeeling(uiWho, uiOther);
	iAnger = ANGER_EVEN;
	iAnger += (eCalm == SS_Second) ? ANGER_TEMPER : ((eCalm == SS_First) ? -ANGER_TEMPER : 0);
	iAnger += (eBold == SS_First) ? ANGER_BOLD : ((eBold == SS_Second) ? -ANGER_BOLD : 0);
	iAnger += mpcPeople->GetGaits()->IsHurried(uiWho) ? ANGER_HURRIED : 0;
	iAnger += (psCreature->auiLevels[CN_Tiredness] < ANGER_TIRED_AT) ? ANGER_TIRED : 0;
	iAnger -= iFeeling * ANGER_DISLIKED / TIE_MOST;
	return (uint8)Lesser(Greater(iAnger, 0), 100);
}


//////////////////////////////////////////////////////////////////////////
//
// For so many ticks, and so that it can be told of for a while after.
//
//////////////////////////////////////////////////////////////////////////
void CCityMoods::Set(uint16 uiWho, uint8 uiMood, uint16 uiAbout, uint32 uiTicks)
{
	SCityMood*	psMood;

	psMood = Get(uiWho);
	psMood->uiMood = uiMood;
	psMood->uiAbout = uiAbout;
	psMood->uiUntil = mpcPeople->GetTicks() + uiTicks + MOOD_LASTS;
}


//////////////////////////////////////////////////////////////////////////
//
// Two who can't get by: each of them gets angry or is intimidated.  Whoever's intimidated gives way, or of two who are the one
// who has less far to go back.  Two who are both angry argue until one of them backs down, or goes for the other.  Whoever's
// after somebody, or away from them, isn't stopped for.
//
//////////////////////////////////////////////////////////////////////////
void CCityMoods::Meet(uint16 uiWho, uint16 uiOther)
{
	SCityQuarrel	sQuarrel;
	uint16			auiWhos[2];
	uint16			uiRunner;
	uint16			uiGives;
	int32			iTicks;
	int32			iMine;
	int32			iTheirs;
	int32			i;
	bool			abAngry[2];
	bool			bHot;

	sQuarrel.uiSpare = 0;
	if (mpcPeople->GetWalkers()->Get(uiWho)->bRunning != mpcPeople->GetWalkers()->Get(uiOther)->bRunning)
	{
		uiRunner = mpcPeople->GetWalkers()->Get(uiWho)->bRunning ? uiWho : uiOther;
		uiGives = (uiRunner == uiWho) ? uiOther : uiWho;
		Set(uiGives, CMO_Cowed, uiRunner, 0);
		mpcPeople->GetWalkers()->GetMeetings()->GiveWay(uiGives, uiRunner);
		return;
	}
	auiWhos[0] = uiWho;
	auiWhos[1] = uiOther;
	for (i = 0; i < 2; i++)
	{
		Get(auiWhos[i])->uiAnger = FindAnger(auiWhos[i], auiWhos[1 - i]);
		abAngry[i] = mpcPeople->Random(1, 100) <= Get(auiWhos[i])->uiAnger;
	}
	sQuarrel.bFight = false;
	iTicks = STARE_TICKS;
	if (abAngry[0] && abAngry[1])
	{
		iTicks = mpcPeople->Random(ARGUE_LEAST, ARGUE_MOST);
		iMine = Get(uiWho)->uiAnger + mpcPeople->Random(0, 60);			//One at a time, as which of a line's calls is made first isn't settled.
		iTheirs = Get(uiOther)->uiAnger + mpcPeople->Random(0, 60);
		i = (iMine < iTheirs) ? 0 : 1;
		bHot = GetScaleSide(mpcPeople->GetCreature(auiWhos[1 - i])->uiScales, CSC_Calm) == SS_Second;
		sQuarrel.bFight = bHot && (mpcPeople->Random(1, FIGHT_BLOCKED_ONE_IN) == 1);
	}
	else if (!abAngry[0] && !abAngry[1])
	{
		i = (mpcPeople->GetWalkers()->GetMeetings()->GetFarBack(uiWho, uiOther) <= mpcPeople->GetWalkers()->GetMeetings()->GetFarBack(uiOther, uiWho)) ? 0 : 1;
	}
	else
	{
		i = abAngry[0] ? 1 : 0;
	}
	sQuarrel.uiWho = auiWhos[i];
	sQuarrel.uiOther = auiWhos[1 - i];
	sQuarrel.uiTicks = (uint16)iTicks;
	masQuarrels.Add(&sQuarrel);
	mpcPeople->GetWalkers()->GetMeetings()->SetBlockedFor(uiWho, uiOther, iTicks + STARE_TICKS);
	for (i = 0; i < 2; i++)
	{
		Set(auiWhos[i], (uint8)(abAngry[i] ? (uint8)CMO_Angry : (uint8)CMO_Cowed), auiWhos[1 - i], (uint32)iTicks);
		Get(auiWhos[i])->uiFearUntil = abAngry[i] ? Get(auiWhos[i])->uiFearUntil : mpcPeople->GetTicks() + FEAR_LASTS;
		mpcPeople->Resent(auiWhos[i], auiWhos[1 - i], BLOCKED_RESENTED, CTR_Quarrel);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those that are over: one gives way, or gets hit.  Either may have thought of something else in the meantime.
//
//////////////////////////////////////////////////////////////////////////
void CCityMoods::PassQuarrels(void)
{
	SCityQuarrel	sQuarrel;
	size			ui;

	sQuarrel.uiSpare = 0;
	for (ui = masQuarrels.NumElements(); ui > 0; ui--)
	{
		if (--masQuarrels.Get(ui - 1)->uiTicks > 0)
		{
			continue;
		}
		sQuarrel = *masQuarrels.Get(ui - 1);
		masQuarrels.RemoveAt(ui - 1, false);
		if ((mpcPeople->GetWalkers()->Get(sQuarrel.uiWho)->sPassing.uiState != PS_Blocked) || (mpcPeople->GetWalkers()->Get(sQuarrel.uiWho)->sPassing.uiFor != sQuarrel.uiOther))
		{
			continue;
		}
		if (sQuarrel.bFight && mpcPeople->GetWalkers()->IsWalking(sQuarrel.uiOther) && mpcPeople->GetFights()->Start(sQuarrel.uiOther, sQuarrel.uiWho))
		{
			mpcPeople->Follow(sQuarrel.uiOther);
			mpcPeople->GetWalkers()->GetMeetings()->SetBlockedFor(sQuarrel.uiWho, sQuarrel.uiOther, FIGHT_HELD);
			continue;
		}
		mpcPeople->GetWalkers()->GetMeetings()->GiveWay(sQuarrel.uiWho, sQuarrel.uiOther);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's pushed aside by somebody who gets up out of the road likes them a little less.  The hot-tempered may have it out with
// them, once they're both on the pavement.
//
//////////////////////////////////////////////////////////////////////////
void CCityMoods::PassPushes(void)
{
	SCityQuarrel	sPushed;
	SBlocked		sShove;
	size			ui;

	sPushed.uiSpare = 0;
	for (ui = 0; ui < mpcPeople->GetWalkers()->GetRoadside()->NumShoves(); ui++)
	{
		sShove = *mpcPeople->GetWalkers()->GetRoadside()->GetShove(ui);
		mpcPeople->Resent(sShove.uiOther, sShove.uiWho, PUSHED_RESENTED, CTR_Quarrel);
		Set(sShove.uiOther, CMO_Pushed, sShove.uiWho, 0);
		if ((GetScaleSide(mpcPeople->GetCreature(sShove.uiOther)->uiScales, CSC_Calm) == SS_Second) && (mpcPeople->Random(1, PUSHED_ONE_IN) == 1))
		{
			sPushed.uiWho = sShove.uiOther;
			sPushed.uiOther = sShove.uiWho;
			sPushed.uiTicks = PUSHED_TICKS;
			sPushed.bFight = false;
			masPushed.Add(&sPushed);
		}
	}
	for (ui = masPushed.NumElements(); ui > 0; ui--)
	{
		sPushed = *masPushed.Get(ui - 1);
		if (mpcPeople->GetWalkers()->GetRoadside()->Confront(sPushed.uiWho, sPushed.uiOther) || (--masPushed.Get(ui - 1)->uiTicks == 0))
		{
			masPushed.RemoveAt(ui - 1, false);
		}
	}
}
SCityMood* CCityMoods::Get(uint16 uiWho) { return &mpcPeople->GetPersonNow(uiWho)->sMood; }


//////////////////////////////////////////////////////////////////////////
//
// Those who are having it out now.
//
//////////////////////////////////////////////////////////////////////////
size CCityMoods::NumQuarrels(void) { return masQuarrels.NumElements(); }
SCityQuarrel* CCityMoods::GetQuarrel(size uiQuarrel) { return masQuarrels.Get(uiQuarrel); }

