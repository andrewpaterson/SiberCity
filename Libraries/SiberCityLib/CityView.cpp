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
#include <stdlib.h>
#include "BaseLib/IntegerHelper.h"
#include "AreaMovers.h"
#include "CityPlaces.h"
#include "CityView.h"
#include "CityUnits.h"
#include "Guide.h"


#define CITY_VIEW_NEAR		20		//Game cells from the middle that someone who can't be seen may be.
#define CITY_VIEW_STOREY	5		//Game cells down the screen, as x + y, that a storey's as high as.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityView::Init(SInt32Vec2 sMiddle, int32 iLevels)
{
	msOpened.Init(CITY_AREA_NOT_OPENED, CITY_AREA_NOT_OPENED);
	msMiddle = sMiddle;
	msOffset.Init(0, 0);
	msPast.Init(0, 0);
	miPastLevels = iLevels;
	miLevels = iLevels;
	miGround = CITY_AREA_OWN_GROUND;
	miStorey = CITY_VIEW_NO_STOREY;
	miLevelsOutside = iLevels;
	miMiddleStorey = 0;
	miMovedFor = 0;
	mbMoved = false;
}


//////////////////////////////////////////////////////////////////////////
//
// It's the same view from then on, to be drawn.
//
//////////////////////////////////////////////////////////////////////////
void CCityView::GetSaved(SSavedView* psDest) const
{
	psDest->sMiddle = msMiddle;
	psDest->sOffset = msOffset;
	psDest->sPast = msPast;
	psDest->sOpened = msOpened;
	psDest->iPastLevels = miPastLevels;
	psDest->iLevels = miLevels;
	psDest->iGround = miGround;
	psDest->iStorey = miStorey;
	psDest->iLevelsOutside = miLevelsOutside;
	psDest->iMiddleStorey = miMiddleStorey;
	psDest->iMovedFor = miMovedFor;
}
void CCityView::SetSaved(const SSavedView* psView)
{
	msMiddle = psView->sMiddle;
	msOffset = psView->sOffset;
	msPast = psView->sPast;
	msOpened = psView->sOpened;
	miPastLevels = psView->iPastLevels;
	miLevels = psView->iLevels;
	miGround = psView->iGround;
	miStorey = psView->iStorey;
	miLevelsOutside = psView->iLevelsOutside;
	miMiddleStorey = psView->iMiddleStorey;
	miMovedFor = psView->iMovedFor;
	mbMoved = true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CCityView::GetMiddle(void) const { return msMiddle; }
SInt32Vec2 CCityView::GetOffset(void) const { return SInt32Vec2(msOffset.x + msPast.x, msOffset.y + msPast.y); }
int32 CCityView::GetLevels(void) const { return miLevels; }
SInt32Vec2 CCityView::GetOpened(void) const { return msOpened; }
int32 CCityView::GetGround(void) const { return miGround; }
int32 CCityView::GetStorey(void) const { return miStorey; }
int32 CCityView::GetMiddleStorey(void) const { return miMiddleStorey; }
bool CCityView::IsMoved(void) const { return mbMoved; }
bool CCityView::IsUnderGround(void) const { return miLevels < 1; }


//////////////////////////////////////////////////////////////////////////
//
// The area's about to be drawn, no further out than the city's edge.
//
//////////////////////////////////////////////////////////////////////////
void CCityView::SetDrawn(CCityGrid* pcGrid)
{
	msMiddle.Init(Greater(0, Lesser(msMiddle.x, pcGrid->GetWidth() - 1)), Greater(0, Lesser(msMiddle.y, pcGrid->GetDepth() - 1)));
	miLevels = Greater(CITY_AREA_DEEPEST, Lesser(miLevels, CITY_VIEW_ALL_LEVELS));
	mbMoved = false;
}


//////////////////////////////////////////////////////////////////////////
//
// It's to be drawn again, wherever it is.
//
//////////////////////////////////////////////////////////////////////////
void CCityView::SetMoved(void) { mbMoved = true; }


//////////////////////////////////////////////////////////////////////////
//
// A storey that was gone to comes down by one for each that the view's moved by, so whoever moves down a building to its ground has as much
// of it shown all the way.
//
//////////////////////////////////////////////////////////////////////////
void CCityView::ComeDown(SInt32Vec2 sMiddle)
{
	miMovedFor += abs(sMiddle.x - msMiddle.x) + abs(sMiddle.y - msMiddle.y);
	miMiddleStorey = Greater(0, miMiddleStorey - miMovedFor / CITY_VIEW_STOREY);
	miMovedFor %= CITY_VIEW_STOREY;
}


//////////////////////////////////////////////////////////////////////////
//
// It's to be drawn there, if it isn't already, with its levels over the ground there.
//
//////////////////////////////////////////////////////////////////////////
void CCityView::MoveTo(SInt32Vec2 sMiddle, SInt32Vec2 sOffset)
{
	ComeDown(sMiddle);
	Put(sMiddle, sOffset, SInt32Vec2(0, 0));
	SetGround(CITY_AREA_OWN_GROUND);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityView::Put(SInt32Vec2 sMiddle, SInt32Vec2 sOffset, SInt32Vec2 sPast)
{
	mbMoved = mbMoved || (sMiddle.x != msMiddle.x) || (sMiddle.y != msMiddle.y) || (sOffset.x + sPast.x != GetOffset().x) || (sOffset.y + sPast.y != GetOffset().y);
	msMiddle = sMiddle;
	msOffset = sOffset;
	msPast = sPast;
	miPastLevels = miLevels;
}


//////////////////////////////////////////////////////////////////////////
//
// From past the city's edge, if it's there.
//
//////////////////////////////////////////////////////////////////////////
void CCityView::ComeBack(void) { Put(msMiddle, msOffset, SInt32Vec2(0, 0)); }


//////////////////////////////////////////////////////////////////////////
//
// So many game cells along the ground, which go as far on the screen over the city's far edges.
//
//////////////////////////////////////////////////////////////////////////
void CCityView::MoveBy(Ptr<CCityArea> pArea, int32 x, int32 y) { MoveFrom(pArea, this, GetScreenPlace(x, y, 0)); }


//////////////////////////////////////////////////////////////////////////
//
// So many of the area's pixels from where another was, or this one.  By the far edges it goes up as far as the tops of the buildings that the
// levels show.
//
//////////////////////////////////////////////////////////////////////////
void CCityView::MoveFrom(Ptr<CCityArea> pArea, const CCityView* pcFrom, SInt32Vec2 sBy)
{
	SInt32Vec2	sMiddle;
	SInt32Vec2	sOffset;
	SInt32Vec2	sPast;

	sMiddle = pcFrom->msMiddle;
	sOffset = pcFrom->msOffset;
	sPast = pcFrom->msPast;
	pArea->MoveOver(&sMiddle, &sOffset, &sPast, sBy, miLevels);
	ComeDown(sMiddle);
	Put(sMiddle, sOffset, sPast);
	SetGround(CITY_AREA_OWN_GROUND);
}


//////////////////////////////////////////////////////////////////////////
//
// Once there are fewer levels it comes down with them, or there'd be nothing in it.
//
//////////////////////////////////////////////////////////////////////////
void CCityView::KeepOver(Ptr<CCityArea> pArea)
{
	SInt32Vec2	sMiddle;
	SInt32Vec2	sOffset;
	SInt32Vec2	sPast;

	if ((miLevels >= miPastLevels) || ((msPast.x == 0) && (msPast.y == 0)))
	{
		return;
	}
	sMiddle = msMiddle;
	sOffset = msOffset;
	sPast = msPast;
	pArea->MoveOver(&sMiddle, &sOffset, &sPast, SInt32Vec2(0, 0), miLevels);
	Put(sMiddle, sOffset, sPast);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityView::SetLevels(int32 iLevels)
{
	if (iLevels != miLevels)
	{
		miLevels = iLevels;
		mbMoved = true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityView::SetGround(int32 iGround)
{
	mbMoved = mbMoved || (iGround != miGround);
	miGround = iGround;
}


//////////////////////////////////////////////////////////////////////////
//
// By hand, a storey at a time and always looked down into.  They're then kept, unless someone who's followed (bFollows) goes in,
// up, down or out.  Once there's only the ground floor of what's in the middle, fewer is a storey fewer of what's behind it, until the
// ground that's in the middle has its ground floor too.  After that it's under the ground.
//
//////////////////////////////////////////////////////////////////////////
void CCityView::ChooseLevels(int32 iLevels, bool bFollows)
{
	miStorey = bFollows ? miStorey : CITY_VIEW_NO_STOREY;
	if (!bFollows && (iLevels == 0) && (miLevels == 1) && (miMiddleStorey > 0))
	{
		miMiddleStorey--;
		mbMoved = true;
		return;
	}
	if (iLevels % LEVELS_IN_STOREY == 0)
	{
		iLevels += (iLevels > miLevels) ? 1 : -1;
	}
	SetLevels(Greater(CITY_AREA_DEEPEST, Lesser(iLevels, CITY_VIEW_ALL_LEVELS)));
	miMiddleStorey = (IsUnderGround() && !bFollows) ? 0 : miMiddleStorey;
}


//////////////////////////////////////////////////////////////////////////
//
// To the ground storey, if it's under the ground.  Whatever storey down there was shown for someone isn't any more.
//
//////////////////////////////////////////////////////////////////////////
void CCityView::ComeUp(void)
{
	if (IsUnderGround())
	{
		ShowStorey(CITY_VIEW_NO_STOREY);
		SetLevels(Greater(1, miLevels));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Looked down into, for someone or somewhere on it, or CITY_VIEW_NO_STOREY for as many levels as there were before one was, which are
// over the ground.  Nothing changes while it's the same one, so the levels can be changed by hand meanwhile.  iGround is the height of its
// building's ground.
//
//////////////////////////////////////////////////////////////////////////
void CCityView::ShowStorey(int32 iStorey, int32 iGround, SInt32Vec2 sOpened)
{
	if (iStorey != miStorey)
	{
		miLevelsOutside = (miStorey == CITY_VIEW_NO_STOREY) ? Greater(1, miLevels) : miLevelsOutside;
		SetLevels((iStorey == CITY_VIEW_NO_STOREY) ? miLevelsOutside : iStorey * LEVELS_IN_STOREY + 1);
		miStorey = iStorey;
		miMiddleStorey = 0;
		miMovedFor = 0;
	}
	if ((iStorey != CITY_VIEW_NO_STOREY) && (Greater(0, iStorey) != miMiddleStorey))
	{
		miMiddleStorey = Greater(0, iStorey);
		miMovedFor = 0;
		mbMoved = true;
	}
	SetGround((iStorey == CITY_VIEW_NO_STOREY) ? CITY_AREA_OWN_GROUND : iGround);
	msOpened = sOpened;
}


//////////////////////////////////////////////////////////////////////////
//
// The levels up to the storey that somebody's in, or as many as before if they're in the street.  psDest is where they are, in WALK_UNITS.
//
//////////////////////////////////////////////////////////////////////////
bool CCityView::ShowStoreyOf(CCitySimulation* pcSimulation, uint16 uiWho, bool bCut, SInt32Vec3* psDest)
{
	CCityBehaviour*	pcPeople;
	SPersonShown	sPerson;
	SInt32Vec2		sPlace;
	int32			iGround;
	int32			iLevels;
	int32			iStorey;

	pcPeople = pcSimulation->GetBehaviour();
	if (!pcPeople->GetPeopleShown()->GetShown(uiWho, &sPerson))
	{
		return false;
	}
	sPlace.Init(sPerson.sPlace.x / WALK_UNITS, sPerson.sPlace.y / WALK_UNITS);
	iGround = pcPeople->GetParts()->pcCity->GetGrid()->GetGroundHeight(sPlace.x >> PATTERN_SHIFT, sPlace.y >> PATTERN_SHIFT);
	iLevels = sPerson.bRaised ? (sPerson.sPlace.z / WALK_UNITS - iGround) / PATTERN_SIZE + 1 : 0;
	if (iLevels > 1)
	{
		iStorey = iLevels / LEVELS_IN_STOREY;
	}
	else
	{
		iStorey = ((bCut && !sPerson.bRaised) || (pcSimulation->GetWays()->GetRoomAt(MakeCityPlace(sPlace, sPerson.iStorey)) != CITY_NONE)) ? sPerson.iStorey : CITY_VIEW_NO_STOREY;
	}
	ShowStorey(iStorey, iGround, SInt32Vec2(sPlace.x >> PATTERN_SHIFT, sPlace.y >> PATTERN_SHIFT));
	*psDest = sPerson.sPlace;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// To someone.  While they can't be seen, in a lift or in a building that isn't gone into, it's where they are and shows as
// many levels as it did, and unless bAlways it's only moved if that's far.  It comes up from under the ground for bAlways.  With bCut their storey's looked down into in the
// street too, so that no building's in the way.  Whoever's on a train or a platform is over whatever's under the railway.
//
//////////////////////////////////////////////////////////////////////////
void CCityView::GoToPerson(CCitySimulation* pcSimulation, Ptr<CCityArea> pArea, uint16 uiWho, bool bAlways, bool bCut)
{
	CCityBehaviour*	pcPeople;
	SInt32Vec3		sPlace;
	SInt32Vec2		sMiddle;

	if (bAlways)
	{
		ComeUp();
	}
	if (ShowStoreyOf(pcSimulation, uiWho, bCut, &sPlace))
	{
		GoToPoint(pArea, sPlace);
		return;
	}
	pcPeople = pcSimulation->GetBehaviour();
	sMiddle = GetPlaceCell(pcPeople->GetWalkers()->IsWalking(uiWho) ? pcPeople->GetWalkers()->GetPlace(uiWho) : pcPeople->GetPlace(uiWho));
	if (bAlways || (abs(sMiddle.x - msMiddle.x) > CITY_VIEW_NEAR) || (abs(sMiddle.y - msMiddle.y) > CITY_VIEW_NEAR))
	{
		MoveTo(sMiddle, SInt32Vec2(0, 0));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// To somewhere people go.  A room's storey is shown, and all of a building that isn't gone into.
//
//////////////////////////////////////////////////////////////////////////
void CCityView::GoToPlace(CCitySimulation* pcSimulation, Ptr<CCityArea> pArea, SPlace sPlace)
{
	SInt32Vec2	sFine;
	int32		iStorey;

	sFine = GetPlaceFine(sPlace);
	iStorey = GetPlaceStorey(sPlace);
	if ((iStorey == CITY_PLACE_INSIDE) || (pcSimulation->GetWays()->GetRoomAt(sPlace) == CITY_NONE))
	{
		ShowStorey(CITY_VIEW_NO_STOREY);
		ComeUp();
		MoveTo(GetPlaceCell(sPlace), SInt32Vec2(0, 0));
		return;
	}
	ShowStorey(iStorey, pcSimulation->GetBehaviour()->GetParts()->pcCity->GetGrid()->GetGroundHeight(sFine.x >> PATTERN_SHIFT, sFine.y >> PATTERN_SHIFT), GetPlaceCell(sPlace));
	GoToPoint(pArea, GetFineMiddle(sFine, pcSimulation->GetWays()->GetFloorHeight(sFine, iStorey)));
}


//////////////////////////////////////////////////////////////////////////
//
// A point in WALK_UNITS is brought to the middle of the area, however high it is and however near the city's edge.
//
//////////////////////////////////////////////////////////////////////////
void CCityView::GoToPoint(Ptr<CCityArea> pArea, SInt32Vec3 sPoint)
{
	SInt32Vec2	sPlace;
	SInt32Vec2	sMiddle;
	SInt32Vec2	sOffset;
	SInt32Vec2	sPast;

	sPlace = GetMoverPlace(pArea, sPoint);
	sPlace.Init(sPlace.x - (int32)pArea->GetImage()->GetWidth() / 2, sPlace.y - (int32)pArea->GetImage()->GetHeight() / 2);
	sMiddle = pArea->GetMiddle();  //Where it was drawn, as it may have been moved since.
	sOffset = pArea->GetOffset();
	pArea->Move(&sMiddle, &sOffset, sPlace, &sPast);
	Put(sMiddle, sOffset, sPast);
}
