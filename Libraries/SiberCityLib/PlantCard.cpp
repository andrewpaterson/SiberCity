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
#include "CityLayout.h"
#include "PlantCard.h"


//////////////////////////////////////////////////////////////////////////
//
// False if there's nothing on the picture.  pcDepths is the picture's.  sHome is where the prop is in its game cell.
//
//////////////////////////////////////////////////////////////////////////
bool CPlantCard::Begin(SPropPicture* psPicture, CDepthPicture* pcDepths, SInt32Vec2 sHome)
{
	int32	x;
	int32	y;

	mpcPicture = &psPicture->cColours;
	mpcDepths = pcDepths;
	miNearer = (sHome.x + sHome.y) * DEPTH_UNITS;
	miTop = mpcPicture->GetHeight();
	miFoot = 0;
	miLeft = mpcPicture->GetWidth();
	miRight = 0;
	for (y = 0; y < mpcPicture->GetHeight(); y++)
	{
		for (x = 0; x < mpcPicture->GetWidth(); x++)
		{
			if (mpcPicture->Get(x, y) != COLOUR_CLEAR)
			{
				miTop = Lesser(miTop, y);
				miFoot = Greater(miFoot, y + 1);
				miLeft = Lesser(miLeft, x);
				miRight = Greater(miRight, x + 1);
			}
		}
	}
	msCorner = GetFineScreenPlace(SInt32Vec3(sHome.x, sHome.y, 0));
	msCorner += psPicture->sCorner;
	msCorner += SInt32Vec2(miLeft, miTop);
	msMiddle = GetFineScreenPlace(SInt32Vec3(PATTERN_SIZE / 2, PATTERN_SIZE / 2, 0));
	msMiddle -= msCorner;
	return miFoot > 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CPlantCard::GetSize(void) { return SInt32Vec2(miRight - miLeft, miFoot - miTop); }


//////////////////////////////////////////////////////////////////////////
//
// What a part has there, and how near that is from the prop's corner.  It's what's painted, unless the part has some that another hides.
//
//////////////////////////////////////////////////////////////////////////
ARGB32 CPlantCard::GetPart(int32 x, int32 y, int32 iPart, int32* piDepth)
{
	if (!IsIn(x, y, iPart))
	{
		return COLOUR_CLEAR;
	}
	*piDepth = mpcDepths->Get(x, y) - 1 + miNearer;
	return mpcPicture->Get(x, y);
}


//////////////////////////////////////////////////////////////////////////
//
// Its corners aren't set.  NULL if there's nothing in the part.
//
//////////////////////////////////////////////////////////////////////////
SSwayLayer* CPlantCard::AddCard(CSwayView* pcDest, ESwayHold eHold, int32 iPart)
{
	SSwayLayer*	psLayer;
	SInt32Vec2	sCard;		//Its left and top on the picture, and
	SInt32Vec2	sEnd;		//its right and foot.
	int32		iDepth;
	int32		x;
	int32		y;

	sCard.Init(miRight, miFoot);
	sEnd.Init(miLeft, miTop);
	for (y = miTop; y < miFoot; y++)
	{
		for (x = miLeft; x < miRight; x++)
		{
			if (GetPart(x, y, iPart, &iDepth) != COLOUR_CLEAR)
			{
				sCard.Init(Lesser(sCard.x, x), Lesser(sCard.y, y));
				sEnd.Init(Greater(sEnd.x, x + 1), Greater(sEnd.y, y + 1));
			}
		}
	}
	if (sEnd.x == miLeft)
	{
		return NULL;
	}

	psLayer = pcDest->Add(eHold, SInt32Vec2(sCard.x - miLeft, sCard.y - miTop), SInt32Vec2(sEnd.x - sCard.x, sEnd.y - sCard.y), msCorner);
	for (y = sCard.y; y < sEnd.y; y++)
	{
		for (x = sCard.x; x < sEnd.x; x++)
		{
			iDepth = 0;
			*psLayer->masPixels.Get((size)(y - sCard.y) * psLayer->sSize.x + x - sCard.x) = GetPart(x, y, iPart, &iDepth);
			psLayer->maiDepths.Add(&iDepth);
		}
	}
	return psLayer;
}

