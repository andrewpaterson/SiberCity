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
// How long people can run for.  Running takes their breath, and walking or standing gives it back.
//
//////////////////////////////////////////////////////////////////////////
#include "BaseLib/IntegerHelper.h"
#include "CityWalkers.h"


#define BREATH_WALK		1	//What a tick of walking gives back,
#define BREATH_STAND	2	//and one of standing, or of anything else.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::SetHaste(uint16 uiWho, uint8 uiHaste) { Get(uiWho)->uiHaste = uiHaste; }
void CCityWalkers::SetJogs(uint16 uiWho, bool bJogs) { Get(uiWho)->bJogs = bJogs; }


//////////////////////////////////////////////////////////////////////////
//
// Their way since Start takes them by there.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::SetVia(uint16 uiWho, SPlace sVia)
{
	Get(uiWho)->sVia = sVia;
	Get(uiWho)->bVia = true;
}


//////////////////////////////////////////////////////////////////////////
//
// They've rested for as long as they weren't on their way.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::SetBreath(uint16 uiWho, uint16 uiMost)
{
	SCityWalker*	psWalker;

	psWalker = Get(uiWho);
	psWalker->uiBreathMost = uiMost;
	AddBreath(psWalker, Lesser(miTick - psWalker->iBreathAt, UINT16_MAX) * BREATH_STAND);
	psWalker->iBreathAt = miTick;
}


//////////////////////////////////////////////////////////////////////////
//
// What they've now, with what they've rested since they were last on their way.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityWalkers::GetBreath(uint16 uiWho, uint16 uiMost)
{
	SCityWalker*	psWalker;

	psWalker = Get(uiWho);
	return (uint16)Lesser((int32)psWalker->uiBreath + Lesser(miTick - psWalker->iBreathAt, UINT16_MAX) * BREATH_STAND, (int32)uiMost);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::AddBreath(SCityWalker* psWalker, int32 iBy)
{
	psWalker->uiBreath = (uint16)Greater(Lesser((int32)psWalker->uiBreath + iBy, (int32)psWalker->uiBreathMost), 0);
	psWalker->bPuffed = psWalker->bPuffed ? (psWalker->uiBreath * 2 < psWalker->uiBreathMost) : (psWalker->uiBreath < BREATH_RUN);
}


//////////////////////////////////////////////////////////////////////////
//
// A tick of what they do on their way.  Whoever's urgent runs on with none left.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::PassBreath(SCityWalker* psWalker)
{
	int32	iBy;

	iBy = ((psWalker->uiStood > 0) || !IsOnFoot(psWalker)) ? BREATH_STAND : (mcRoadside.DoesRun(psWalker) ? -BREATH_RUN : BREATH_WALK);
	AddBreath(psWalker, iBy);
	psWalker->iBreathAt = miTick;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they run though they could walk: along a street, by themselves, with nothing to carry, and not among a crowd.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsHastening(SCityWalker* psWalker)
{
	return (psWalker->uiHaste != HA_None) && !psWalker->bPuffed && (psWalker->uiBreathMost > 0) && (psWalker->uiLeg == WK_Street) && (psWalker->uiPaceMost == 0) && (psWalker->uiBeside == PASS_NONE) &&
		(!psWalker->bGoods || (psWalker->uiHaste == HA_Courier)) && !psWalker->bStill && !psWalker->sPassing.bCrowd;
}


//////////////////////////////////////////////////////////////////////////
//
// On foot by where they've been told to go round by.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::PlanRound(SCityWalker* psWalker)
{
	CArrayTemplate<SRouteLeg>	asRest;

	asRest.Init();
	mpcRoutes->Plan(&psWalker->asRoute, psWalker->sFrom, psWalker->sVia, true);
	mpcRoutes->Plan(&asRest, psWalker->sVia, psWalker->sGoal, true);
	psWalker->asRoute.InsertArrayAfterEnd(&asRest);
	asRest.Kill();
}
