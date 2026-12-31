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
#include "HedgePieces.h"


#define HEDGE_DEAD_STILL	0.65f	//How much less a dead one goes in its middle than at its ends.
#define HEDGE_DEAD_SHAKES	0.35f	//How much of a live one's a dead one's twigs shake.


//////////////////////////////////////////////////////////////////////////
//
// The corners of its game cell that are on the side that it's along.
//
//////////////////////////////////////////////////////////////////////////
void GetHedgeEnds(const SPropShape* psShape, uint8 uiTurn, SInt32Vec2* psFirst, SInt32Vec2* psSecond)
{
	SInt32Vec2	sHome;
	SInt32Vec2	sSize;

	sHome = psShape->asHomes[uiTurn];
	sSize = psShape->asSizes[uiTurn];
	if (sSize.x == PATTERN_SIZE)
	{
		psFirst->Init(0, (sHome.y == 0) ? 0 : PATTERN_SIZE);
		psSecond->Init(PATTERN_SIZE, psFirst->y);
	}
	else
	{
		psFirst->Init((sHome.x == 0) ? 0 : PATTERN_SIZE, 0);
		psSecond->Init(psFirst->x, PATTERN_SIZE);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pcDepths is the picture's.
//
//////////////////////////////////////////////////////////////////////////
void CHedgeCutter::Cut(CSwayView* pcDest, const SPropShape* psShape, uint8 uiTurn, bool bDead, SPropPicture* psPicture, CDepthPicture* pcDepths)
{
	SSwayLayer*	psLayer;

	if (!Begin(psPicture, pcDepths, psShape->asHomes[uiTurn]))
	{
		pcDest->Init(SInt32Vec2(0, 0), SFloat32Vec2(0.0f, 0.0f), HEDGE_HIGH);
		return;
	}
	mbDead = bDead;
	mbAlongX = psShape->asSizes[uiTurn].x == PATTERN_SIZE;
	mfNear = (float32)(mbAlongX ? psShape->asHomes[uiTurn].y + psShape->asSizes[uiTurn].y : psShape->asHomes[uiTurn].x + psShape->asSizes[uiTurn].x);
	mfTop = (float32)(psShape->iHeight - 1);		//The cell over it has nothing in it.

	pcDest->Init(GetSize(), SFloat32Vec2((float32)msMiddle.x, (float32)msMiddle.y), HEDGE_HIGH);
	psLayer = AddCard(pcDest, SWH_Hedge, 0);
	SetCorners(psLayer);
	pcDest->Add(SWH_PlantPart, SInt32Vec2(0, 0), SInt32Vec2(0, 0), msCorner);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CHedgeCutter::IsIn(int32 x, int32 y, int32 iPart) { return mpcPicture->Get(x, y) != COLOUR_CLEAR; }


//////////////////////////////////////////////////////////////////////////
//
// What of it is seen at a place on the screen, from its game cell's corner: how far along it that is and how high up, in fine cells.  Its near side's under its
// top, and past its end its end's seen.
//
//////////////////////////////////////////////////////////////////////////
void CHedgeCutter::FindPlace(float32 x, float32 y, float32* pfAlong, float32* pfHigh)
{
	float32	fAside;		//How far along it less how far across it.
	float32	fAlong;
	float32	fAcross;
	float32	fHigh;

	fAside = x * PATTERN_SIZE / CELL_HALF_WIDTH * (mbAlongX ? 1.0f : -1.0f);
	fAlong = fminf(fAside + mfNear, (float32)PATTERN_SIZE);
	fAcross = fAlong - fAside;
	fHigh = ((fAlong + fAcross) * CELL_HALF_HEIGHT / PATTERN_SIZE - y) / FINE_HEIGHT;
	if (fHigh > mfTop)
	{
		fHigh = mfTop;
		fAlong = ((y + mfTop * FINE_HEIGHT) * PATTERN_SIZE / CELL_HALF_HEIGHT + fAside) / 2.0f;
	}
	*pfAlong = fminf(fmaxf(fAlong, 0.0f), (float32)PATTERN_SIZE);
	*pfHigh = fmaxf(fHigh, 0.0f);
}


//////////////////////////////////////////////////////////////////////////
//
// fWeight is how much of the first end's movement is seen at a corner, and fPartWeight the second's.  A dead one goes less far between its ends.
//
//////////////////////////////////////////////////////////////////////////
void CHedgeCutter::SetCorners(SSwayLayer* psLayer)
{
	SSwayCorner*	psCorner;
	float32			fAlong;		//Of the piece's 1.  Near an end it hardly changes, so that corners which aren't quite there also go with that end.
	float32			fHigh;
	float32			fBetween;	//1 in its middle and 0 at its ends.
	int32			x;
	int32			y;

	for (y = 0; y <= psLayer->sQuads.y; y++)
	{
		for (x = 0; x <= psLayer->sQuads.x; x++)
		{
			psCorner = psLayer->masCorners.Get((size)y * (psLayer->sQuads.x + 1) + x);
			FindPlace((float32)(msCorner.x + psLayer->sCard.x + x * SWAY_QUAD), (float32)(msCorner.y + psLayer->sCard.y + y * SWAY_QUAD), &fAlong, &fHigh);
			psCorner->fAcross = fAlong;
			psCorner->fHigh = fHigh;
			psCorner->sFromJoint.Init(0.0f, 0.0f, fHigh);
			fAlong /= PATTERN_SIZE;
			fAlong *= fAlong * (3.0f - 2.0f * fAlong);
			fHigh /= mfTop;
			fBetween = sinf(fAlong * ONCE_ROUND / 2.0f);
			fBetween *= fBetween;
			psCorner->fShake = fBetween * fHigh * (mbDead ? HEDGE_DEAD_SHAKES : 1.0f);
			fHigh *= mbDead ? 1.0f - HEDGE_DEAD_STILL * fBetween : 1.0f;
			psCorner->fWeight = (1.0f - fAlong) * fHigh;
			psCorner->fPartWeight = fAlong * fHigh;
		}
	}
}

