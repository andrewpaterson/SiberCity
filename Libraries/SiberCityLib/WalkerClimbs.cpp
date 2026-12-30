/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "CityWalkers.h"
#include "WindowClimbs.h"


#define CLIMB_PACE		9		//WALK_UNITS a tick, up a ladder or over a sill.


//////////////////////////////////////////////////////////////////////////
//
// Their way since Start goes in by a window.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::SetClimb(uint16 uiWho, SWindowClimb* psClimb)
{
	SCityWalker*	psWalker;

	psWalker = Get(uiWho);
	psWalker->sVia = GetStreetPlace(psClimb->sStreet);
	psWalker->sClimbsTo = psClimb->sInside;
	psWalker->asClimb.Copy(&psClimb->asLine);
	psWalker->bClimbs = true;
}


//////////////////////////////////////////////////////////////////////////
//
// On foot to under it, up, and from there through the rooms.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::PlanClimb(SCityWalker* psWalker)
{
	CArrayTemplate<SRouteLeg>	asRest;

	asRest.Init();
	mpcRoutes->Plan(&psWalker->asRoute, psWalker->sFrom, psWalker->sVia, true);
	mpcRoutes->AddClimb(&psWalker->asRoute, psWalker->sVia, psWalker->sClimbsTo);
	mpcRoutes->Plan(&asRest, psWalker->sClimbsTo, psWalker->sGoal, true);
	psWalker->asRoute.InsertArrayAfterEnd(&asRest);
	asRest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static int32 GetClimbFar(SInt32Vec3 sFrom, SInt32Vec3 sTo) { return Greater(Greater(abs(sTo.x - sFrom.x), abs(sTo.y - sFrom.y)), abs(sTo.z - sFrom.z)); }


//////////////////////////////////////////////////////////////////////////
//
// From where they've walked to, or from its foot if they weren't seen until now.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::StartClimb(SCityWalker* psWalker)
{
	size	ui;
	int32	iFar;

	if (!IsShown(psWalker->sVia))
	{
		iFar = 0;
		for (ui = 1; ui < psWalker->asClimb.NumElements(); ui++)
		{
			iFar += GetClimbFar(*psWalker->asClimb.Get(ui - 1), *psWalker->asClimb.Get(ui));
		}
		Hide(psWalker, iFar / CLIMB_PACE);
		return;
	}
	Put(psWalker, IsGoingOn(psWalker) ? psWalker->sPlace : *psWalker->asClimb.Get(0));
	psWalker->uiLeg = WK_Climbing;
	psWalker->iStorey = 0;
	psWalker->iHidden = 0;
	psWalker->sNext = *psWalker->asClimb.Get(0);
	Face(psWalker);
}


//////////////////////////////////////////////////////////////////////////
//
// A tick of it.  Nobody's in anybody's way there.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Climb(SCityWalker* psWalker)
{
	SInt32Vec3	sTo;
	int32		iPace;
	int32		iFar;

	iPace = CLIMB_PACE;
	while (iPace > 0)
	{
		sTo = psWalker->sNext;
		iFar = GetClimbFar(psWalker->sPlace, sTo);
		if (iFar > iPace)
		{
			psWalker->sPlace.Init(psWalker->sPlace.x + (sTo.x - psWalker->sPlace.x) * iPace / iFar, psWalker->sPlace.y + (sTo.y - psWalker->sPlace.y) * iPace / iFar, psWalker->sPlace.z + (sTo.z - psWalker->sPlace.z) * iPace / iFar);
			psWalker->uiWalked += (uint32)iPace;
			return;
		}
		psWalker->sPlace = sTo;
		psWalker->uiWalked += (uint32)iFar;
		iPace -= iFar;
		psWalker->uiStep++;
		if (psWalker->uiStep >= psWalker->asClimb.NumElements())
		{
			NextLeg(psWalker);
			return;
		}
		psWalker->sNext = *psWalker->asClimb.Get(psWalker->uiStep);
		if ((psWalker->sNext.x != psWalker->sPlace.x) || (psWalker->sNext.y != psWalker->sPlace.y))
		{
			Face(psWalker);
		}
		else
		{
			FaceSquare(psWalker, *psWalker->asClimb.Tail());		//Up a ladder.
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsClimbing(uint16 uiWho) { return Get(uiWho)->uiLeg == WK_Climbing; }

