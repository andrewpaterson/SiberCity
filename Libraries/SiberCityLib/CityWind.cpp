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
#include <string.h>
#include "CityNumbers.h"
#include "CityWind.h"
#include "CitySides.h"


#define WIND_OVER			35.0f	//How soon a street has its wind back from over the roofs, in metres.
#define WIND_BACK			6.0f	//Seconds.
#define WIND_ROUNDS			20
#define WIND_FIRST_STEPS	100		//That it has blown for when a city begins.
#define WIND_MOST_AT_ONCE	10		//Steps.  If it's further behind than that the rest never blow.

#define WIND_WANDERS		0.35f	//How far to either side of where the weather has it go, in radians.
#define WIND_GUST			0.36f	//How much more or less than the weather's speed it is in a gust, and
#define WIND_LITTLE_GUST	0.24f	//in the shorter ones between them.
#define WIND_ROLLS			6.0f	//How fast gusts go over the city.
#define WIND_LULL			0.3f	//How much less there is in a lull, and how much more between them.

#define WIND_LOW			10.0f	//Metres over the street that its wind goes up to,
#define WIND_HIGH			30.0f	//and that the open wind comes down to.


static const SAirKind	gsWindAir = {CELL_METRES * WIND_SQUARE, WIND_OVER, WIND_BACK, WIND_ROUNDS, true};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static float32 Swing(int64 iMilliseconds, float32 fSeconds, float32 fFrom)
{
	int64	iAround;

	iAround = (int64)(fSeconds * 1000.0f);
	return sinf((float32)(((iMilliseconds % iAround) + iAround) % iAround) / (float32)iAround * ONCE_ROUND + fFrom);
}


//////////////////////////////////////////////////////////////////////////
//
// From all of the first to all of the second.
//
//////////////////////////////////////////////////////////////////////////
static SFloat32Vec2 MixWinds(SFloat32Vec2 sFirst, SFloat32Vec2 sSecond, float32 fPart)
{
	return SFloat32Vec2(sFirst.x + (sSecond.x - sFirst.x) * fPart, sFirst.y + (sSecond.y - sFirst.y) * fPart);
}


//////////////////////////////////////////////////////////////////////////
//
// The open wind's, one metre long.
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec2 GetWindDirection(int64 iMilliseconds, SWindNow sNow)
{
	float32	fAngle;

	fAngle = sNow.fAngle + WIND_WANDERS * (Swing(iMilliseconds, 57.0f, 0.0f) + 0.5f * Swing(iMilliseconds, 23.0f, 2.0f)) / 1.5f;
	return SFloat32Vec2(cosf(fAngle), sinf(fAngle));
}


//////////////////////////////////////////////////////////////////////////
//
// How hard the open wind blows, so many metres downwind of the city's north west corner: what's there now was upwind before.
//
//////////////////////////////////////////////////////////////////////////
float32 GetGust(float32 fDownwind, int64 iMilliseconds, SWindNow sNow)
{
	int64	iThere;

	iThere = iMilliseconds - (int64)(fDownwind * 1000.0f / WIND_ROLLS);
	return sNow.fSpeed * (1.0f + WIND_GUST * Swing(iThere, 12.6f, 0.0f) + WIND_LITTLE_GUST * Swing(iThere, 5.5f, 1.0f)) * (1.0f + WIND_LULL * Swing(iThere, 83.0f, 0.5f));
}


//////////////////////////////////////////////////////////////////////////
//
// Over the roofs, at a place in metres.  Gusts roll along where the wind mostly goes, so that they don't swing about with it.
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec2 GetOpenWind(float32 x, float32 y, int64 iMilliseconds, SWindNow sNow)
{
	SFloat32Vec2	sWind;

	sWind = GetWindDirection(iMilliseconds, sNow);
	sWind *= GetGust(x * cosf(sNow.fAngle) + y * sinf(sNow.fAngle), iMilliseconds, sNow);
	return sWind;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWind::Init(CCityGrid* pcGrid)
{
	int32	i;

	mpcGrid = pcGrid;
	msNow = GetUsualWind();
	mcSheet.Init((pcGrid->GetWidth() + WIND_SQUARE - 1) / WIND_SQUARE, (pcGrid->GetDepth() + WIND_SQUARE - 1) / WIND_SQUARE, &gsWindAir);
	mafKept.Init();
	mafKept.Resize(mcSheet.NumSides() * 2 * WIND_KEPT);
	mafGusts.Init();
	mafGusts.Resize((size)(mcSheet.GetWidth() + mcSheet.GetDepth()) * 2 + 3);
	miLate = 0;
	FindStreets();
	OpenSides();

	miStep = -WIND_FIRST_STEPS;
	BlowAround(miStep * WIND_STEP);
	mcSheet.Begin();
	Keep();
	for (i = 0; i < WIND_FIRST_STEPS; i++)
	{
		Step();
		Keep();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWind::Kill(void)
{
	mabStreets.Kill();
	mafGusts.Kill();
	mafKept.Kill();
	mcSheet.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// From where there's nothing over the ground to wherever one can go from there at the height of a head: under what's raised, and
// through passages, but not through a wall.  So rooms aren't found.
//
//////////////////////////////////////////////////////////////////////////
void CCityWind::FindStreets(void)
{
	CArrayTemplate<SInt32Vec2>	asFound;
	SInt32Vec2					sCell;
	SInt32Vec2					sNext;
	int32						iWidth;
	int32						i;

	iWidth = mpcGrid->GetWidth();
	mabStreets.Init();
	mabStreets.Resize((size)iWidth * mpcGrid->GetDepth());
	asFound.Init();
	for (sCell.y = 0; sCell.y < mpcGrid->GetDepth(); sCell.y++)
	{
		for (sCell.x = 0; sCell.x < iWidth; sCell.x++)
		{
			*mabStreets.Get((size)sCell.y * iWidth + sCell.x) = mpcGrid->GetLevels(sCell.x, sCell.y) <= mpcGrid->GetGroundLevel(sCell.x, sCell.y) + 1;
			if (IsStreet(sCell.x, sCell.y))
			{
				asFound.Add(&sCell);
			}
		}
	}
	while (asFound.Pop(&sCell))
	{
		for (i = 0; i < CS_Max; i++)
		{
			sNext = sCell + GetSideStep((ECitySide)i);
			if (!mpcGrid->IsInside(sNext.x, sNext.y) || IsStreet(sNext.x, sNext.y))
			{
				continue;
			}
			if (IsRimClear(sNext.x, sNext.y))
			{
				*mabStreets.Get((size)sNext.y * iWidth + sNext.x) = true;
				asFound.Add(&sNext);
			}
		}
	}
	asFound.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether nothing's at the edges of a game cell, just over a head.  Something in its middle, as a pillar is, is gone round.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWind::IsRimClear(int32 x, int32 y)
{
	STurnedPattern	sPattern;
	int32			iFineZ;
	int32			i;

	sPattern = mpcGrid->GetPattern(x, y, mpcGrid->GetGroundLevel(x, y) + 1);
	if (sPattern.uiPattern == PATTERN_AIR)
	{
		return true;
	}
	iFineZ = mpcGrid->GetGroundHeight(x, y) + PATTERN_SIZE + PATTERN_SIZE / 2;
	x *= PATTERN_SIZE;
	y *= PATTERN_SIZE;
	for (i = 0; i < PATTERN_SIZE; i++)
	{
		if ((mpcGrid->GetPatternKind(x + i, y, iFineZ) != FK_Air) || (mpcGrid->GetPatternKind(x + i, y + PATTERN_SIZE - 1, iFineZ) != FK_Air) ||
			(mpcGrid->GetPatternKind(x, y + i, iFineZ) != FK_Air) || (mpcGrid->GetPatternKind(x + PATTERN_SIZE - 1, y + i, iFineZ) != FK_Air))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// There's street all round the city.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWind::IsStreet(int32 x, int32 y) { return !mpcGrid->IsInside(x, y) || *mabStreets.Get((size)y * mpcGrid->GetWidth() + x); }
CAirSheet* CCityWind::GetSheet(void) { return &mcSheet; }
void CCityWind::SetWeather(SWindNow sNow) { msNow = sNow; }
SWindNow CCityWind::GetWeather(void) { return msNow; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWind::OpenSides(void)
{
	int32	x;
	int32	y;

	for (y = 0; y <= mcSheet.GetDepth(); y++)
	{
		for (x = 0; x <= mcSheet.GetWidth(); x++)
		{
			if (y < mcSheet.GetDepth())
			{
				mcSheet.SetOpenX(x, y, GetOpen(x, y, true));
			}
			if (x < mcSheet.GetWidth())
			{
				mcSheet.SetOpenY(x, y, GetOpen(x, y, false));
			}
		}
	}
	mcSheet.FindShares();
}


//////////////////////////////////////////////////////////////////////////
//
// How much of a square's west or north side there's a way through, from the middle of one square to the middle of the next.
//
//////////////////////////////////////////////////////////////////////////
float32 CCityWind::GetOpen(int32 x, int32 y, bool bAlongX)
{
	int32	iOpen;
	int32	iAlong;
	int32	iWay;
	bool	bOpen;

	iOpen = 0;
	for (iAlong = 0; iAlong < WIND_SQUARE; iAlong++)
	{
		bOpen = true;
		for (iWay = -WIND_SQUARE / 2; iWay < WIND_SQUARE / 2; iWay++)
		{
			bOpen = bOpen && (bAlongX ? IsStreet(x * WIND_SQUARE + iWay, y * WIND_SQUARE + iAlong) : IsStreet(x * WIND_SQUARE + iAlong, y * WIND_SQUARE + iWay));
		}
		iOpen += bOpen ? 1 : 0;
	}
	return (float32)iOpen / WIND_SQUARE;
}


//////////////////////////////////////////////////////////////////////////
//
// The open wind at each side of the squares.  How hard it blows only goes by how far downwind that is, so it's found once for
// each distance.
//
//////////////////////////////////////////////////////////////////////////
void CCityWind::BlowAround(int64 iMilliseconds)
{
	SFloat32Vec2	sDirection;
	SFloat32Vec2	sAlong;
	float32			fHalves;	//Of a square.
	int32			iMiddle;
	int32			x;
	int32			y;
	int32			i;

	sDirection = GetWindDirection(iMilliseconds, msNow);
	sAlong.Init(cosf(msNow.fAngle), sinf(msNow.fAngle));
	iMiddle = (int32)mafGusts.NumElements() / 2;
	for (i = 0; i < (int32)mafGusts.NumElements(); i++)
	{
		*mafGusts.Get(i) = GetGust((float32)(i - iMiddle) * gsWindAir.fSquare, iMilliseconds, msNow);
	}
	for (y = 0; y <= mcSheet.GetDepth(); y++)
	{
		for (x = 0; x <= mcSheet.GetWidth(); x++)
		{
			fHalves = 0.5f * (sAlong.x + sAlong.y);
			i = iMiddle + (int32)floorf((float32)x * sAlong.x + (float32)y * sAlong.y + fHalves);
			mcSheet.SetAroundX(x, y, sDirection.x * *mafGusts.Get(i));
			mcSheet.SetAroundY(x, y, sDirection.y * *mafGusts.Get(i));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWind::Step(void)
{
	BlowAround((miStep + 1) * WIND_STEP);
	mcSheet.Carry(WIND_STEP / 1000.0f);
	mcSheet.Balance();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWind::Keep(void)
{
	float32*	pfKept;

	miStep++;
	pfKept = GetKept(miStep);
	memcpy(pfKept, mcSheet.GetSidesX(), mcSheet.NumSides() * sizeof(float32));
	memcpy(pfKept + mcSheet.NumSides(), mcSheet.GetSidesY(), mcSheet.NumSides() * sizeof(float32));
}


//////////////////////////////////////////////////////////////////////////
//
// How many steps there are to do until it can be asked about that moment.  After a long time without being asked it goes on from
// where it was.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityWind::GetDue(int64 iMilliseconds)
{
	int64	iDue;

	iDue = (iMilliseconds - miLate) / WIND_STEP + 1 - miStep;
	if (iDue > WIND_MOST_AT_ONCE)
	{
		miLate += (iDue - WIND_MOST_AT_ONCE) * WIND_STEP;
		iDue = WIND_MOST_AT_ONCE;
	}
	return (iDue > 0) ? (int32)iDue : 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWind::MoveTo(int64 iMilliseconds)
{
	int32	i;

	for (i = GetDue(iMilliseconds); i > 0; i--)
	{
		Step();
		Keep();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest to it that's still kept.
//
//////////////////////////////////////////////////////////////////////////
float32* CCityWind::GetKept(int64 iStep)
{
	iStep = (iStep > miStep) ? miStep : ((iStep <= miStep - WIND_KEPT) ? miStep - WIND_KEPT + 1 : iStep);
	return mafKept.GetData() + (size)(((iStep % WIND_KEPT) + WIND_KEPT) % WIND_KEPT) * mcSheet.NumSides() * 2;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec2 CCityWind::GetKeptAir(int64 iStep, float32 x, float32 y)
{
	float32*	pfKept;

	pfKept = GetKept(iStep);
	return GetAirBetween(pfKept, pfKept + mcSheet.NumSides(), mcSheet.GetWidth(), mcSheet.GetDepth(), x, y);
}


//////////////////////////////////////////////////////////////////////////
//
// At a place in game cells.  Each moment is between two steps, or one if it's longer ago than what's kept.
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec2 CCityWind::GetStreetWind(float32 x, float32 y, int64 iMilliseconds)
{
	SFloat32Vec2	sBefore;
	SFloat32Vec2	sAfter;
	int64			iStep;
	float32			fPart;

	iMilliseconds -= miLate;
	iStep = (iMilliseconds >= 0) ? iMilliseconds / WIND_STEP : -((WIND_STEP - 1 - iMilliseconds) / WIND_STEP);
	fPart = (float32)(iMilliseconds - iStep * WIND_STEP) / WIND_STEP;
	sBefore = GetKeptAir(iStep, x / WIND_SQUARE, y / WIND_SQUARE);
	sAfter = GetKeptAir(iStep + 1, x / WIND_SQUARE, y / WIND_SQUARE);
	return MixWinds(sBefore, sAfter, fPart);
}


//////////////////////////////////////////////////////////////////////////
//
// Along x and y, in metres a second, at a place in fine cells: the street's, the open wind over the roofs, and some of both in between.
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec2 CCityWind::GetWind(SInt32Vec3 sPlace, int64 iMilliseconds)
{
	SFloat32Vec2	sOpen;
	float32			fHigh;
	float32			fPart;
	int32			x;
	int32			y;

	x = sPlace.x / PATTERN_SIZE;
	y = sPlace.y / PATTERN_SIZE;
	sOpen = GetOpenWind((float32)sPlace.x * FINE_CELL_METRES, (float32)sPlace.y * FINE_CELL_METRES, iMilliseconds - miLate, msNow);
	if (!mpcGrid->IsInside(x, y))
	{
		return sOpen;
	}
	if (!IsStreet(x, y))
	{
		return (sPlace.z >= mpcGrid->GetBase(x, y) + mpcGrid->GetLevels(x, y) * PATTERN_SIZE) ? sOpen : SFloat32Vec2(0.0f, 0.0f);
	}
	fHigh = (float32)(sPlace.z - mpcGrid->GetGroundHeight(x, y)) * FINE_CELL_METRES;
	fPart = fminf(fmaxf((fHigh - WIND_LOW) / (WIND_HIGH - WIND_LOW), 0.0f), 1.0f);
	return MixWinds(GetStreetWind((float32)sPlace.x / PATTERN_SIZE, (float32)sPlace.y / PATTERN_SIZE, iMilliseconds), sOpen, fPart);
}

