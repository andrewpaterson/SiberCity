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
#include "CityTraffic.h"
#include "MoverOrder.h"
#include "CityUnits.h"


#define BOX_GAP_NONE		(-0x40000000)	//Nothing's between them that way.


//Forward for each of the VEHICLE_HEADINGS, clockwise from north.
static const SInt32Vec2	gasForward[VEHICLE_HEADINGS] =
{
	{0, -256}, {128, -222}, {222, -128}, {256, 0}, {222, 128}, {128, 222}, {0, 256}, {-128, 222}, {-222, 128}, {-256, 0}, {-222, -128}, {-128, -222},
};


//////////////////////////////////////////////////////////////////////////
//
// The way that a vehicle of a heading goes.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 GetMoverForward(uint8 uiHeading) { return gasForward[uiHeading]; }


//The most there is between two boxes on the ways that one of them is the nearer by, and on those that it's the farther by.
struct SBoxGaps
{
	int32	iNearer;
	int32	iFarther;
};


//////////////////////////////////////////////////////////////////////////
//
// Something about as long as it's wide.
//
//////////////////////////////////////////////////////////////////////////
void SMoverBox::Init(SInt32Vec3 sPlace, int32 iHalf, int32 iHigh)
{
	this->sPlace = sPlace;
	sForward = GetMoverForward(0);
	iHalfLong = iHalf;
	iHalfWide = iHalf;
	this->iHigh = iHigh;
}


//////////////////////////////////////////////////////////////////////////
//
// A vehicle on the road, whose size is in fine cells.
//
//////////////////////////////////////////////////////////////////////////
void SMoverBox::Init(SInt32Vec3 sPlace, uint8 uiHeading, int32 iLong, int32 iWide, int32 iHigh)
{
	this->sPlace = sPlace;
	sForward = GetMoverForward(uiHeading);
	iHalfLong = iLong * WALK_UNITS / 2;
	iHalfWide = iWide * WALK_UNITS / 2;
	this->iHigh = iHigh * WALK_UNITS;
}


//////////////////////////////////////////////////////////////////////////
//
// How far a box goes from its middle, a way along the ground.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetBoxReach(const SMoverBox* psBox, SInt32Vec2 sWay)
{
	int32	iLong;
	int32	iWide;

	iLong = abs(psBox->sForward.x * sWay.x + psBox->sForward.y * sWay.y) / MOVER_FORWARD_ONE;
	iWide = abs(psBox->sForward.x * sWay.y - psBox->sForward.y * sWay.x) / MOVER_FORWARD_ONE;
	return (iLong * psBox->iHalfLong + iWide * psBox->iHalfWide) / MOVER_FORWARD_ONE;
}


//////////////////////////////////////////////////////////////////////////
//
// What's between two boxes a way along the ground, less than 0 if they
// overlap that way.  Everything's looked at from the south east, so the one
// that's further that way is the nearer.
//
//////////////////////////////////////////////////////////////////////////
static void FindGap(const SMoverBox* psBox, const SMoverBox* psOther, SInt32Vec2 sWay, SBoxGaps* psGaps)
{
	int32	iBetween;
	int32	iGap;

	iBetween = ((psBox->sPlace.x - psOther->sPlace.x) * sWay.x + (psBox->sPlace.y - psOther->sPlace.y) * sWay.y) / MOVER_FORWARD_ONE;
	iBetween = (sWay.x + sWay.y > 0) ? iBetween : -iBetween;
	iGap = abs(iBetween) - GetBoxReach(psBox, sWay) - GetBoxReach(psOther, sWay);
	if (iBetween > 0)
	{
		psGaps->iNearer = Greater(psGaps->iNearer, iGap);
	}
	else if (iBetween < 0)
	{
		psGaps->iFarther = Greater(psGaps->iFarther, iGap);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// More than 0 if the first is in front of the other, less if it's behind it,
// and 0 if it makes no difference as neither hides any of the other.
//
// Their middles don't say: a bus's may be further down the street than that
// of a car it drives by, and the car still be in front.  What does is a plane
// between them, along a side of one of them or level.  If they overlap a
// little, as those that brush by each other do, it's where they do least.
//
//////////////////////////////////////////////////////////////////////////
int32 CompareMoverBoxes(const SMoverBox* psBox, const SMoverBox* psOther)
{
	SBoxGaps	sGaps;

	sGaps.iNearer = BOX_GAP_NONE;
	sGaps.iFarther = BOX_GAP_NONE;
	FindGap(psBox, psOther, psBox->sForward, &sGaps);
	FindGap(psBox, psOther, SInt32Vec2(-psBox->sForward.y, psBox->sForward.x), &sGaps);
	FindGap(psBox, psOther, psOther->sForward, &sGaps);
	FindGap(psBox, psOther, SInt32Vec2(-psOther->sForward.y, psOther->sForward.x), &sGaps);

	//It's looked down at too, so what's over something is in front of it.
	if (psBox->sPlace.z > psOther->sPlace.z)
	{
		sGaps.iNearer = Greater(sGaps.iNearer, psBox->sPlace.z - psOther->sPlace.z - psOther->iHigh);
	}
	else if (psBox->sPlace.z < psOther->sPlace.z)
	{
		sGaps.iFarther = Greater(sGaps.iFarther, psOther->sPlace.z - psBox->sPlace.z - psBox->iHigh);
	}

	if ((sGaps.iNearer >= 0) && (sGaps.iFarther >= 0))
	{
		return 0;
	}
	return (sGaps.iNearer > sGaps.iFarther) ? 1 : ((sGaps.iNearer < sGaps.iFarther) ? -1 : 0);
}

