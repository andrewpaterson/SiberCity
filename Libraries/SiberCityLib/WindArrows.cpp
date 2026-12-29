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
#include <math.h>
#include <stdlib.h>
#include "AreaMovers.h"
#include "CityLayout.h"
#include "WindArrows.h"


#define ARROW_SEED			1
#define ARROW_CELLS			2			//Game cells for each of them.
#define ARROW_HIGH			4			//Fine cells over the ground.
#define ARROW_LEAST_LIFE	500			//Milliseconds.
#define ARROW_MOST_LIFE		2000
#define ARROW_MOST_STEP		200			//Milliseconds that they go on by at once, however long it's been.
#define ARROW_TRIES			8			//Places that are tried for a street, each time that one's asked for.
#define ARROW_SECONDS		0.23f		//One's as long as the way the air goes in this.
#define ARROW_SLOW			1.0f		//Metres a second, less than which is slow,
#define ARROW_STIRRED		0.8f		//and that the traffic has made a difference of, if it's stirred.
#define ARROW_HEAD			4.0f		//Pixels, or half of it if it's short.
#define ARROW_PLACES		1000		//In a game cell, that they're put at.

#define ARROW_WIND_COLOUR		GetColour(0xd0f0f0)
#define ARROW_SLOW_COLOUR		GetColour(0x6888a0)
#define ARROW_STIRRED_COLOUR	GetColour(0xffa030)
#define ARROW_EDGE_COLOUR		GetColour(0x181010)


//////////////////////////////////////////////////////////////////////////
//
// About a third of a second: the city's wind is blown for a while first.
//
//////////////////////////////////////////////////////////////////////////
void CWindArrows::Init(CCityGrid* pcGrid)
{
	mpcGrid = pcGrid;
	mpcUnder = NULL;
	mcAir.Init(pcGrid);
	mcCalm.Init(pcGrid);
	mcRandom.Init(ARROW_SEED);
	masArrows.Init();
	muiEdge = 0;
	miShown = -1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWindArrows::Kill(void)
{
	masArrows.Kill();
	mcRandom.Kill();
	mcCalm.Kill();
	mcAir.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The air at that moment, and where the arrows have gone with it since the last.  They're over the area as it is now, wherever
// it was then.
//
//////////////////////////////////////////////////////////////////////////
void CWindArrows::Find(CCityArea* pcArea, CCityTraffic* pcTraffic, int64 iMilliseconds, CAreaOver* pcUnder)
{
	SWindArrow*		psArrow;
	SFloat32Vec2	sAir;
	SFloat32Vec2	sCalm;
	SInt32Vec3		sFine;
	SInt32Vec2		sMiddle;
	size			uiArrows;
	size			ui;
	int32			iReach;
	int32			iPast;

	mpcUnder = pcUnder;
	sMiddle = pcArea->GetMiddle();
	iReach = (pcArea->GetWidth() / CELL_HALF_WIDTH + pcArea->GetHeight() / CELL_HALF_HEIGHT) / 4 + 1;
	mcAir.MoveTo(iMilliseconds, sMiddle, pcTraffic);
	mcCalm.MoveTo(iMilliseconds, sMiddle, NULL);
	iPast = ((miShown < 0) || (iMilliseconds < miShown)) ? 0 : (int32)((iMilliseconds - miShown > ARROW_MOST_STEP) ? ARROW_MOST_STEP : iMilliseconds - miShown);
	miShown = iMilliseconds;
	muiEdge = GetOrderedColour(ARROW_EDGE_COLOUR, pcArea->GetDrawer()->IsBlueFirst());

	uiArrows = (size)(iReach * 2) * (iReach * 2) / ARROW_CELLS;
	ui = masArrows.NumElements();
	masArrows.Resize(uiArrows);
	for (; ui < uiArrows; ui++)
	{
		PlaceArrow(masArrows.Get(ui), sMiddle, iReach);
		masArrows.Get(ui)->iLeft = mcRandom.Next(0, ARROW_MOST_LIFE);	//They don't all go at once.
	}

	for (ui = 0; ui < uiArrows; ui++)
	{
		psArrow = masArrows.Get(ui);
		KeepNear(&psArrow->sPlace.x, sMiddle.x, iReach);
		KeepNear(&psArrow->sPlace.y, sMiddle.y, iReach);
		psArrow->iLeft -= iPast;
		if ((psArrow->iLeft <= 0) || !IsInStreet(psArrow->sPlace))
		{
			PlaceArrow(psArrow, sMiddle, iReach);
		}
		psArrow->bShown = IsInStreet(psArrow->sPlace);
		if (!psArrow->bShown)
		{
			continue;
		}
		sFine.Init((int32)(psArrow->sPlace.x * PATTERN_SIZE), (int32)(psArrow->sPlace.y * PATTERN_SIZE), mpcGrid->GetGroundHeight((int32)psArrow->sPlace.x, (int32)psArrow->sPlace.y) + ARROW_HIGH);
		sAir = mcAir.GetAir(sFine, iMilliseconds);
		sCalm = mcCalm.GetAir(sFine, iMilliseconds);
		AimArrow(psArrow, pcArea, sAir, hypotf(sAir.x - sCalm.x, sAir.y - sCalm.y));
		psArrow->sPlace.x += sAir.x * iPast / (1000 * CELL_METRES);
		psArrow->sPlace.y += sAir.y * iPast / (1000 * CELL_METRES);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What has gone past one edge of what's looked at comes in at the other, so that there are as many everywhere as it's moved about.
//
//////////////////////////////////////////////////////////////////////////
void CWindArrows::KeepNear(float32* pfPlace, int32 iMiddle, int32 iReach)
{
	float32		fFrom;
	float32		fPast;

	fFrom = (float32)(iMiddle - iReach);
	fPast = fmodf(*pfPlace - fFrom, (float32)(iReach * 2));
	*pfPlace = fFrom + ((fPast < 0.0f) ? fPast + iReach * 2 : fPast);
}


//////////////////////////////////////////////////////////////////////////
//
// Somewhere near the middle, in a street if one's found.
//
//////////////////////////////////////////////////////////////////////////
void CWindArrows::PlaceArrow(SWindArrow* psArrow, SInt32Vec2 sMiddle, int32 iReach)
{
	int32	iTry;
	int32	iMost;

	iMost = iReach * 2 * ARROW_PLACES - 1;
	for (iTry = 0; iTry < ARROW_TRIES; iTry++)
	{
		psArrow->sPlace.x = sMiddle.x - iReach + (float32)mcRandom.Next(0, iMost) / ARROW_PLACES;
		psArrow->sPlace.y = sMiddle.y - iReach + (float32)mcRandom.Next(0, iMost) / ARROW_PLACES;
		if (IsInStreet(psArrow->sPlace))
		{
			break;
		}
	}
	psArrow->iLeft = mcRandom.Next(ARROW_LEAST_LIFE, ARROW_MOST_LIFE);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWindArrows::IsInStreet(SFloat32Vec2 sPlace)
{
	return (sPlace.x >= 0.0f) && (sPlace.y >= 0.0f) && mpcGrid->IsInside((int32)sPlace.x, (int32)sPlace.y) && mcAir.GetCityWind()->IsStreet((int32)sPlace.x, (int32)sPlace.y);
}


//////////////////////////////////////////////////////////////////////////
//
// Where its ends are on the area, how near they are, and its colour.
//
//////////////////////////////////////////////////////////////////////////
void CWindArrows::AimArrow(SWindArrow* psArrow, CCityArea* pcArea, SFloat32Vec2 sAir, float32 fStirred)
{
	SInt32Vec3	sFrom;
	SInt32Vec3	sTo;
	ARGB32		sColour;
	float32		fUnits;

	fUnits = (float32)(PATTERN_SIZE * WALK_UNITS);
	sFrom.Init((int32)(psArrow->sPlace.x * fUnits), (int32)(psArrow->sPlace.y * fUnits), (mpcGrid->GetGroundHeight((int32)psArrow->sPlace.x, (int32)psArrow->sPlace.y) + ARROW_HIGH) * WALK_UNITS);
	sTo.Init(sFrom.x + (int32)(sAir.x * ARROW_SECONDS / CELL_METRES * fUnits), sFrom.y + (int32)(sAir.y * ARROW_SECONDS / CELL_METRES * fUnits), sFrom.z);
	psArrow->sFrom = GetMoverPlace(pcArea, sFrom);
	psArrow->sTo = GetMoverPlace(pcArea, sTo);
	psArrow->iDepthFrom = sFrom.x + sFrom.y;
	psArrow->iDepthTo = sTo.x + sTo.y;
	sColour = (fStirred > ARROW_STIRRED) ? ARROW_STIRRED_COLOUR : ((hypotf(sAir.x, sAir.y) > ARROW_SLOW) ? ARROW_WIND_COLOUR : ARROW_SLOW_COLOUR);
	psArrow->uiColour = GetOrderedColour(sColour, pcArea->GetDrawer()->IsBlueFirst());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWindArrows::DrawRows(const SAreaRows* psRows, CAreaGlow* pcGlow)
{
	SWindArrow*		psArrow;
	size			ui;

	if (mpcUnder != NULL)
	{
		mpcUnder->DrawRows(psRows, pcGlow);
	}
	for (ui = 0; ui < masArrows.NumElements(); ui++)
	{
		psArrow = masArrows.Get(ui);
		if (psArrow->bShown)
		{
			DrawArrow(psRows, psArrow, muiEdge, 1);
			DrawArrow(psRows, psArrow, psArrow->uiColour, 0);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Its line and the two of its head, that many pixels lower.
//
//////////////////////////////////////////////////////////////////////////
void CWindArrows::DrawArrow(const SAreaRows* psRows, SWindArrow* psArrow, uint32 uiColour, int32 iDown)
{
	SInt32Vec2		sFrom;
	SInt32Vec2		sTo;
	SInt32Vec2		sBack;
	SFloat32Vec2	sAlong;
	float32			fLength;
	float32			fHead;
	int32			iSide;

	sFrom.Init(psArrow->sFrom.x, psArrow->sFrom.y + iDown);
	sTo.Init(psArrow->sTo.x, psArrow->sTo.y + iDown);
	DrawLine(psRows, sFrom, sTo, psArrow->iDepthFrom, psArrow->iDepthTo, uiColour);
	fLength = hypotf((float32)(sTo.x - sFrom.x), (float32)(sTo.y - sFrom.y));
	if (fLength < 2.0f)
	{
		return;
	}
	sAlong.Init((sTo.x - sFrom.x) / fLength, (sTo.y - sFrom.y) / fLength);
	fHead = fminf(ARROW_HEAD, fLength / 2);
	for (iSide = -1; iSide <= 1; iSide += 2)
	{
		sBack.Init(sTo.x - (int32)lroundf((sAlong.x + sAlong.y * 0.7f * iSide) * fHead), sTo.y - (int32)lroundf((sAlong.y - sAlong.x * 0.7f * iSide) * fHead));
		DrawLine(psRows, sTo, sBack, psArrow->iDepthTo, psArrow->iDepthTo, uiColour);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those of its pixels that are in the rows, and that nothing nearer is at.
//
//////////////////////////////////////////////////////////////////////////
void CWindArrows::DrawLine(const SAreaRows* psRows, SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iDepthFrom, int32 iDepthTo, uint32 uiColour)
{
	size	uiPixel;
	int32	iSteps;
	int32	i;
	int32	x;
	int32	y;

	if ((Greater(sFrom.y, sTo.y) < psRows->iTop) || (Lesser(sFrom.y, sTo.y) >= psRows->iEnd))
	{
		return;
	}
	iSteps = Greater(1, Greater(abs(sTo.x - sFrom.x), abs(sTo.y - sFrom.y)));
	for (i = 0; i <= iSteps; i++)
	{
		x = sFrom.x + (sTo.x - sFrom.x) * i / iSteps;
		y = sFrom.y + (sTo.y - sFrom.y) * i / iSteps;
		if ((x < 0) || (x >= psRows->iWidth) || (y < psRows->iTop) || (y >= psRows->iEnd))
		{
			continue;
		}
		uiPixel = (size)y * psRows->iWidth + x;
		if (iDepthFrom + (iDepthTo - iDepthFrom) * i / iSteps >= psRows->piDepths[uiPixel])
		{
			psRows->puiColours[uiPixel] = uiColour;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CWindArrows::NumArrows(void) const { return masArrows.NumElements(); }
SWindArrow* CWindArrows::GetArrow(size uiArrow) { return masArrows.Get(uiArrow); }

