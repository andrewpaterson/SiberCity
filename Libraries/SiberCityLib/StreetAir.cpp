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
#include <string.h>
#include "CityNumbers.h"
#include "StreetAir.h"


#define STREET_AIR_OVER		4.0f	//Metres that air gets away upwards within, as over a car.
#define STREET_AIR_BACK		3.0f	//Seconds until it's as the city's wind is again.
#define STREET_AIR_ROUNDS	20
#define STREET_AIR_SLACK	3		//Game cells that what's looked at may be from its middle before it's moved.


static const SAirKind	gsStreetAir = {CELL_METRES / STREET_AIR_PARTS, STREET_AIR_OVER, STREET_AIR_BACK, STREET_AIR_ROUNDS, true};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStreetAir::Init(CCityGrid* pcGrid, CCityWind* pcWind)
{
	mpcGrid = pcGrid;
	mpcWind = pcWind;
	mcSheet.Init(STREET_AIR_SQUARES, STREET_AIR_SQUARES, &gsStreetAir);
	msCorner.Init(0, 0);
	mbBegun = false;
	miBlown = 0;
	mafKept.Init();
	mafKept.Resize(mcSheet.NumSides() * 2);
	msKeptCorner.Init(0, 0);
	mbKept = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStreetAir::Kill(void)
{
	mafKept.Kill();
	mcSheet.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The next step, to that moment, round the game cell that's looked at.
//
//////////////////////////////////////////////////////////////////////////
void CStreetAir::Step(SInt32Vec2 sMiddle, CArrayTemplate<SAirPusher>* pasPushers, int64 iMilliseconds)
{
	SAirPusher*		psPusher;
	SFloat32Vec2	sPlace;
	SFloat32Vec2	sHalf;
	size			ui;

	MoveTo(sMiddle, iMilliseconds);
	mcSheet.Carry(STREET_AIR_STEP / 1000.0f);
	for (ui = 0; (pasPushers != NULL) && (ui < pasPushers->NumElements()); ui++)
	{
		psPusher = pasPushers->Get(ui);
		sPlace.Init((psPusher->sPlace.x - (float32)msCorner.x) * STREET_AIR_PARTS, (psPusher->sPlace.y - (float32)msCorner.y) * STREET_AIR_PARTS);
		sHalf.Init(psPusher->sHalf.x * STREET_AIR_PARTS, psPusher->sHalf.y * STREET_AIR_PARTS);
		mcSheet.Push(sPlace, psPusher->sAhead, sHalf, psPusher->sSpeed);
	}
	mcSheet.Balance();
}


//////////////////////////////////////////////////////////////////////////
//
// It stays where it is until what's looked at is some way from its middle, and then goes there by whole game cells.  What it has
// already stirred stays where it was in the street.
//
//////////////////////////////////////////////////////////////////////////
void CStreetAir::MoveTo(SInt32Vec2 sMiddle, int64 iMilliseconds)
{
	SInt32Vec2	sMoved;
	bool		bMoved;

	sMoved.Init(sMiddle.x - STREET_AIR_CELLS / 2 - msCorner.x, sMiddle.y - STREET_AIR_CELLS / 2 - msCorner.y);
	bMoved = !mbBegun || (abs(sMoved.x) > STREET_AIR_SLACK) || (abs(sMoved.y) > STREET_AIR_SLACK);
	if (!bMoved)
	{
		if (iMilliseconds / WIND_STEP != miBlown)
		{
			BlowAround(iMilliseconds);
		}
		return;
	}

	msCorner += sMoved;
	BlowAround(iMilliseconds);
	if (mbBegun && (abs(sMoved.x) < STREET_AIR_CELLS) && (abs(sMoved.y) < STREET_AIR_CELLS))
	{
		mcSheet.Shift(sMoved.x * STREET_AIR_PARTS, sMoved.y * STREET_AIR_PARTS);
		OpenSides();
	}
	else
	{
		OpenSides();
		mcSheet.Begin();
	}
	mbBegun = true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStreetAir::BlowAround(int64 iMilliseconds)
{
	float32	fX;
	float32	fY;
	int32	x;
	int32	y;

	miBlown = iMilliseconds / WIND_STEP;
	for (y = 0; y <= STREET_AIR_SQUARES; y++)
	{
		for (x = 0; x <= STREET_AIR_SQUARES; x++)
		{
			fX = (float32)msCorner.x + (float32)x / STREET_AIR_PARTS;
			fY = (float32)msCorner.y + (float32)y / STREET_AIR_PARTS;
			mcSheet.SetAroundX(x, y, mpcWind->GetStreetWind(fX, fY + 0.5f / STREET_AIR_PARTS, iMilliseconds).x);
			mcSheet.SetAroundY(x, y, mpcWind->GetStreetWind(fX + 0.5f / STREET_AIR_PARTS, fY, iMilliseconds).y);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A side is shut if either of its squares is in something.
//
//////////////////////////////////////////////////////////////////////////
void CStreetAir::OpenSides(void)
{
	CArrayTemplate<bool>	abShut;
	bool*					pbShut;
	SInt32Vec2				sFine;		//Its middle.
	int32					iSquare;	//Fine cells.
	int32					x;
	int32					y;

	iSquare = PATTERN_SIZE / STREET_AIR_PARTS;
	abShut.Init();
	abShut.Resize((size)STREET_AIR_SQUARES * STREET_AIR_SQUARES);
	for (y = 0; y < STREET_AIR_SQUARES; y++)
	{
		for (x = 0; x < STREET_AIR_SQUARES; x++)
		{
			sFine.Init(msCorner.x * PATTERN_SIZE + x * iSquare + iSquare / 2, msCorner.y * PATTERN_SIZE + y * iSquare + iSquare / 2);
			*abShut.Get((size)y * STREET_AIR_SQUARES + x) = IsInTheWay(sFine.x, sFine.y);
		}
	}
	for (y = 0; y < STREET_AIR_SQUARES; y++)
	{
		for (x = 0; x < STREET_AIR_SQUARES; x++)
		{
			pbShut = abShut.Get((size)y * STREET_AIR_SQUARES + x);
			mcSheet.SetOpenX(x, y, (pbShut[0] || ((x > 0) && pbShut[-1])) ? 0.0f : 1.0f);
			mcSheet.SetOpenY(x, y, (pbShut[0] || ((y > 0) && pbShut[-STREET_AIR_SQUARES])) ? 0.0f : 1.0f);
			if (x == STREET_AIR_SQUARES - 1)
			{
				mcSheet.SetOpenX(x + 1, y, pbShut[0] ? 0.0f : 1.0f);
			}
			if (y == STREET_AIR_SQUARES - 1)
			{
				mcSheet.SetOpenY(x, y + 1, pbShut[0] ? 0.0f : 1.0f);
			}
		}
	}
	mcSheet.FindShares();
	abShut.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A building, or something that's there at most heights between the knee and the shoulder.
//
//////////////////////////////////////////////////////////////////////////
bool CStreetAir::IsInTheWay(int32 iFineX, int32 iFineY)
{
	int32	x;
	int32	y;
	int32	iFineZ;
	int32	iThere;
	int32	i;

	x = (iFineX >= 0) ? iFineX / PATTERN_SIZE : -1;
	y = (iFineY >= 0) ? iFineY / PATTERN_SIZE : -1;
	if (!mpcGrid->IsInside(x, y))
	{
		return false;
	}
	if (!mpcWind->IsStreet(x, y))
	{
		return true;
	}
	iFineZ = mpcGrid->GetGroundHeight(x, y);
	iThere = 0;
	for (i = 3; i <= 7; i += 2)
	{
		iThere += (mpcGrid->GetKind(iFineX, iFineY, iFineZ + i) != FK_Air) ? 1 : 0;
	}
	return iThere >= 2;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStreetAir::Keep(void)
{
	memcpy(mafKept.GetData(), mcSheet.GetSidesX(), mcSheet.NumSides() * sizeof(float32));
	memcpy(mafKept.GetData() + mcSheet.NumSides(), mcSheet.GetSidesY(), mcSheet.NumSides() * sizeof(float32));
	msKeptCorner = msCorner;
	mbKept = mbBegun;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CStreetAir::GetCorner(void) { return msKeptCorner; }
bool CStreetAir::IsIn(float32 x, float32 y)
{
	x -= (float32)msKeptCorner.x;
	y -= (float32)msKeptCorner.y;
	return mbKept && (x >= 0.0f) && (y >= 0.0f) && (x <= STREET_AIR_CELLS) && (y <= STREET_AIR_CELLS);
}


//////////////////////////////////////////////////////////////////////////
//
// In metres a second, along x and y.
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec2 CStreetAir::GetAir(float32 x, float32 y)
{
	return GetAirBetween(mafKept.GetData(), mafKept.GetData() + mcSheet.NumSides(), STREET_AIR_SQUARES, STREET_AIR_SQUARES,
		(x - (float32)msKeptCorner.x) * STREET_AIR_PARTS, (y - (float32)msKeptCorner.y) * STREET_AIR_PARTS);
}

