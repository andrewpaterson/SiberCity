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
#include <math.h>
#include "CityNumbers.h"
#include "CityTraffic.h"
#include "Headlights.h"
#include "PersonPreview.h"
#include "CityUnits.h"


#define HEADLIGHT_HIGH		2.5f	//Fine cells over the road that lamps are,
#define HEADLIGHT_APART		2.5f	//and from the middle of the vehicle's front, if it has two.
#define HEADLIGHT_WIDE		0.9f	//How far to each side of a lamp its light goes there, and
#define HEADLIGHT_SPREAD	0.3f	//how much further with each cell on.
#define HEADLIGHT_UP		1.0f	//It's dipped: nothing's lit further over the lamps than this,
#define HEADLIGHT_NEAR		5.0f	//and it's this far off before it's all on the road.
#define HEADLIGHT_MOST		120.0f	//Of 255.
#define HEADLIGHT_STEP		2.0f	//How far apart a ray looks for something in its way,
#define HEADLIGHT_PAST		2.0f	//and how far on that it's still lit, so that what stopped it is.
#define HEADLIGHT_RED		1.0f
#define HEADLIGHT_GREEN		0.9f
#define HEADLIGHT_BLUE		0.68f
#define HEADLIGHT_ASIDE		(CELL_HALF_WIDTH / PATTERN_SIZE)	//Pixels across to a fine cell.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CHeadlights::Init(int32 iWidth, int32 iHeight)
{
	miWidth = iWidth;
	miHeight = iHeight;
	masVehicles.Init();
	masBeams.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CHeadlights::Kill(void)
{
	masBeams.Kill();
	masVehicles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CHeadlights::Clear(void)
{
	masBeams.ReInit();
	masVehicles.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CHeadlights::NumBeams(void) const { return masBeams.NumElements(); }
SHeadlightBeam* CHeadlights::GetBeam(size uiBeam) { return masBeams.Get(uiBeam); }


//////////////////////////////////////////////////////////////////////////
//
// A vehicle with its middle there on the road, in WALK_UNITS.  One whose lamps are out still stops others' light.
//
//////////////////////////////////////////////////////////////////////////
void CHeadlights::Add(SInt32Vec3 sPlace, uint8 uiHeading, uint8 uiKind, bool bLamps)
{
	SHeadlightVehicle	sVehicle;
	float32				fHeading;

	fHeading = (float32)uiHeading * (2.0f * 3.14159265f / VEHICLE_HEADINGS);
	sVehicle.sMiddle.Init((float32)sPlace.x / WALK_UNITS, (float32)sPlace.y / WALK_UNITS);
	sVehicle.sAhead.Init(sinf(fHeading), -cosf(fHeading));
	sVehicle.fHalfLong = (float32)gasVehicleKinds[uiKind].iLong * 0.5f;
	sVehicle.fHalfWide = (float32)gasVehicleKinds[uiKind].iWide * 0.5f;
	sVehicle.fRoad = (float32)sPlace.z / WALK_UNITS;
	sVehicle.fLampFar = (uiKind == VK_Scooter) ? 0.0f : HEADLIGHT_APART;
	sVehicle.bLamps = bLamps;
	masVehicles.Add(&sVehicle);
}


//////////////////////////////////////////////////////////////////////////
//
// How far a ray goes: the first and the last are the beam's sides, as far on as the others.
//
//////////////////////////////////////////////////////////////////////////
void CHeadlights::FindReach(SHeadlightBeam* psBeam, SHeadlightVehicle* psVehicle, CCityGrid* pcGrid, int32 iRay)
{
	SFloat32Vec2	sLamps;
	float32			fAcross;	//Of how wide the beam is, from -1 to 1.
	float32			fAside;
	float32			fFar;
	int32			x;
	int32			y;

	sLamps.Init(psVehicle->sMiddle.x + psVehicle->sAhead.x * psVehicle->fHalfLong, psVehicle->sMiddle.y + psVehicle->sAhead.y * psVehicle->fHalfLong);
	fAcross = (float32)(iRay * 2 - (HEADLIGHT_RAYS - 1)) / (HEADLIGHT_RAYS - 1);
	for (fFar = HEADLIGHT_STEP; fFar < HEADLIGHT_REACH; fFar += HEADLIGHT_STEP)
	{
		fAside = fAcross * (psVehicle->fLampFar + HEADLIGHT_WIDE + HEADLIGHT_SPREAD * fFar);
		x = (int32)floorf(sLamps.x + psVehicle->sAhead.x * fFar - psVehicle->sAhead.y * fAside);
		y = (int32)floorf(sLamps.y + psVehicle->sAhead.y * fFar + psVehicle->sAhead.x * fAside);
		if (pcGrid->HasSolid(x, y, (int32)floorf(psVehicle->fRoad + HEADLIGHT_HIGH), 1))
		{
			psBeam->afReach[iRay] = fFar + HEADLIGHT_PAST;
			return;
		}
	}
	psBeam->afReach[iRay] = HEADLIGHT_REACH;
}


//////////////////////////////////////////////////////////////////////////
//
// The rays that come to another vehicle end at its near side.
//
//////////////////////////////////////////////////////////////////////////
void CHeadlights::StopAtVehicles(SHeadlightBeam* psBeam, SHeadlightVehicle* psVehicle)
{
	SHeadlightVehicle*	psOther;
	SFloat32Vec2		sFrom;
	float32				fAlike;		//How far the other's going the same way or the opposite, and
	float32				fAcross;	//across it.
	float32				fHalfLong;	//Of the other, along the beam, and
	float32				fHalfWide;	//across it.
	float32				fFar;
	float32				fAside;
	float32				fRay;
	size				ui;
	int32				i;

	for (ui = 0; ui < masVehicles.NumElements(); ui++)
	{
		psOther = masVehicles.Get(ui);
		sFrom.Init(psOther->sMiddle.x - psVehicle->sMiddle.x, psOther->sMiddle.y - psVehicle->sMiddle.y);
		fFar = sFrom.x * psVehicle->sAhead.x + sFrom.y * psVehicle->sAhead.y - psVehicle->fHalfLong;
		if ((psOther == psVehicle) || (fFar < 0.0f) || (fFar > HEADLIGHT_REACH + psOther->fHalfLong) || (fabsf(psOther->fRoad - psVehicle->fRoad) > HEADLIGHT_HIGH * 2.0f))
		{
			continue;
		}
		fAside = sFrom.y * psVehicle->sAhead.x - sFrom.x * psVehicle->sAhead.y;
		fAlike = fabsf(psOther->sAhead.x * psVehicle->sAhead.x + psOther->sAhead.y * psVehicle->sAhead.y);
		fAcross = fabsf(psOther->sAhead.x * psVehicle->sAhead.y - psOther->sAhead.y * psVehicle->sAhead.x);
		fHalfLong = fAlike * psOther->fHalfLong + fAcross * psOther->fHalfWide;
		fHalfWide = fAcross * psOther->fHalfLong + fAlike * psOther->fHalfWide;
		fFar = fmaxf(0.0f, fFar - fHalfLong);
		for (i = 0; i < HEADLIGHT_RAYS; i++)
		{
			fRay = (float32)(i * 2 - (HEADLIGHT_RAYS - 1)) / (HEADLIGHT_RAYS - 1) * (psVehicle->fLampFar + HEADLIGHT_WIDE + HEADLIGHT_SPREAD * fFar);
			if (fabsf(fRay - fAside) < fHalfWide)
			{
				psBeam->afReach[i] = fminf(psBeam->afReach[i], fFar + HEADLIGHT_PAST);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The rows and columns that it's in, from the road up to the lamps.  Whether any of them are on the area.
//
//////////////////////////////////////////////////////////////////////////
bool CHeadlights::FindBox(SHeadlightBeam* psBeam)
{
	SFloat32Vec2	sCorner;
	float32			fFar;
	float32			fAside;
	int32			iX;
	int32			iY;
	int32			i;

	psBeam->cBox.Init(psBeam->sPlace.x, psBeam->sPlace.y, psBeam->sPlace.x, psBeam->sPlace.y);
	for (i = 0; i < 4; i++)
	{
		fFar = (i < 2) ? 0.0f : psBeam->fReach;
		fAside = (psBeam->fLampFar + HEADLIGHT_WIDE + HEADLIGHT_SPREAD * fFar) * ((i & 1) ? 1.0f : -1.0f);
		sCorner.Init(psBeam->sAhead.x * fFar - psBeam->sAhead.y * fAside, psBeam->sAhead.y * fFar + psBeam->sAhead.x * fAside);
		iX = psBeam->sPlace.x + (int32)((sCorner.x - sCorner.y) * HEADLIGHT_ASIDE);
		iY = psBeam->sPlace.y + (int32)((sCorner.x + sCorner.y) * HEADLIGHT_ASIDE * 0.5f);
		psBeam->cBox.GrowToContain(iX, iY - (int32)(HEADLIGHT_UP * FINE_HEIGHT));
		psBeam->cBox.GrowToContain(iX, iY + (int32)((HEADLIGHT_HIGH + 1.0f) * FINE_HEIGHT));
	}
	psBeam->cBox.Init(Greater(0, psBeam->cBox.GetLeft()), Greater(0, psBeam->cBox.GetTop()), Lesser(miWidth, psBeam->cBox.GetRight() + 1), Lesser(miHeight, psBeam->cBox.GetBottom() + 1));
	return (psBeam->cBox.GetLeft() < psBeam->cBox.GetRight()) && (psBeam->cBox.GetTop() < psBeam->cBox.GetBottom());
}


//////////////////////////////////////////////////////////////////////////
//
// The beams of all that were added, once they all have been.  sNorth is where the city's northern corner is on the area.
//
//////////////////////////////////////////////////////////////////////////
void CHeadlights::Find(CCityGrid* pcGrid, SInt32Vec2 sNorth)
{
	SHeadlightVehicle*	psVehicle;
	SHeadlightBeam		sBeam;
	SInt32Vec3			sLamps;
	size				ui;
	int32				i;

	masBeams.ReInit();
	for (ui = 0; ui < masVehicles.NumElements(); ui++)
	{
		psVehicle = masVehicles.Get(ui);
		if (!psVehicle->bLamps)
		{
			continue;
		}
		sLamps.Init((int32)((psVehicle->sMiddle.x + psVehicle->sAhead.x * psVehicle->fHalfLong) * WALK_UNITS), (int32)((psVehicle->sMiddle.y + psVehicle->sAhead.y * psVehicle->fHalfLong) * WALK_UNITS), (int32)((psVehicle->fRoad + HEADLIGHT_HIGH) * WALK_UNITS));
		sBeam.sPlace = GetWalkScreenPlace(sLamps);
		sBeam.sPlace.x += sNorth.x;
		sBeam.sPlace.y += sNorth.y;
		sBeam.iDepth = sLamps.x + sLamps.y;
		sBeam.sAhead = psVehicle->sAhead;
		sBeam.fReach = HEADLIGHT_REACH;
		sBeam.fLampFar = psVehicle->fLampFar;
		if (!FindBox(&sBeam))
		{
			continue;
		}
		sBeam.fReach = 0.0f;
		for (i = 0; i < HEADLIGHT_RAYS; i++)
		{
			FindReach(&sBeam, psVehicle, pcGrid, i);
		}
		StopAtVehicles(&sBeam, psVehicle);
		for (i = 0; i < HEADLIGHT_RAYS; i++)
		{
			sBeam.fReach = fmaxf(sBeam.fReach, sBeam.afReach[i]);
		}
		if (FindBox(&sBeam))
		{
			masBeams.Add(&sBeam);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How brightly one lamp lights what's that far from the middle of its light, of 1.
//
//////////////////////////////////////////////////////////////////////////
static float32 GetLampLight(float32 fAside, float32 fWide)
{
	float32	fAcross;

	fAcross = fAside / fWide;
	return fmaxf(0.0f, 1.0f - fAcross * fAcross);
}


//////////////////////////////////////////////////////////////////////////
//
// Those pixels of a row, by what each shows: where that is from the lamps is known from where the pixel is and how near it is.
//
//////////////////////////////////////////////////////////////////////////
void CHeadlights::LightAcross(uint8* puiLight, const int32* piDepths, SHeadlightBeam* psBeam, int32 x, int32 y, int32 iPixels)
{
	float32	fNear;		//Along x + y from the lamps, in fine cells,
	float32	fAlong;		//along x - y, and
	float32	fHigh;		//up.
	float32	fFar;
	float32	fAside;
	float32	fWide;
	float32	fLight;
	int32	iRay;
	int32	i;

	for (i = 0; i < iPixels; i++, puiLight += 3)
	{
		if (piDepths[i] < 0)
		{
			continue;
		}
		fNear = (float32)(piDepths[i] - psBeam->iDepth) * (1.0f / DEPTH_UNITS);
		fHigh = (fNear * (HEADLIGHT_ASIDE * 0.5f) - (float32)(y - psBeam->sPlace.y)) * (1.0f / FINE_HEIGHT);
		if ((fHigh > HEADLIGHT_UP) || (fHigh < -HEADLIGHT_HIGH - 1.5f))
		{
			continue;
		}
		fAlong = (float32)(x + i - psBeam->sPlace.x) * (1.0f / HEADLIGHT_ASIDE);
		fFar = ((fNear + fAlong) * psBeam->sAhead.x + (fNear - fAlong) * psBeam->sAhead.y) * 0.5f;
		if ((fFar <= 0.0f) || (fFar >= psBeam->fReach))
		{
			continue;
		}
		fAside = ((fNear - fAlong) * psBeam->sAhead.x - (fNear + fAlong) * psBeam->sAhead.y) * 0.5f;
		fWide = HEADLIGHT_WIDE + HEADLIGHT_SPREAD * fFar;
		if (fabsf(fAside) >= psBeam->fLampFar + fWide)
		{
			continue;
		}
		iRay = (int32)((fAside / (psBeam->fLampFar + fWide) + 1.0f) * 0.5f * (HEADLIGHT_RAYS - 1) + 0.5f);
		if (fFar >= psBeam->afReach[iRay])
		{
			continue;
		}
		fLight = 1.0f - fFar / HEADLIGHT_REACH;
		fLight = HEADLIGHT_MOST * fLight * fminf(1.0f, fFar / HEADLIGHT_NEAR) * fminf(1.0f, GetLampLight(fAside - psBeam->fLampFar, fWide) + ((psBeam->fLampFar > 0.0f) ? GetLampLight(fAside + psBeam->fLampFar, fWide) : 0.0f));
		puiLight[0] = (uint8)Lesser(255, puiLight[0] + (int32)(fLight * HEADLIGHT_RED));
		puiLight[1] = (uint8)Lesser(255, puiLight[1] + (int32)(fLight * HEADLIGHT_GREEN));
		puiLight[2] = (uint8)Lesser(255, puiLight[2] + (int32)(fLight * HEADLIGHT_BLUE));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Adds their light on so many pixels from x on of a row of the area: red, green and blue for each, by how near what they show is.
// Where that's less than 0 there's nothing.
//
//////////////////////////////////////////////////////////////////////////
void CHeadlights::LightRow(uint8* puiLight, const int32* piDepths, int32 x, int32 y, int32 iPixels)
{
	SHeadlightBeam*	psBeam;
	size			ui;
	int32			iFrom;
	int32			iTo;

	for (ui = 0; ui < masBeams.NumElements(); ui++)
	{
		psBeam = masBeams.Get(ui);
		iFrom = Greater(x, psBeam->cBox.GetLeft());
		iTo = Lesser(x + iPixels, psBeam->cBox.GetRight());
		if ((y >= psBeam->cBox.GetTop()) && (y < psBeam->cBox.GetBottom()) && (iFrom < iTo))
		{
			LightAcross(puiLight + (size)(iFrom - x) * 3, piDepths + (iFrom - x), psBeam, iFrom, y, iTo - iFrom);
		}
	}
}
