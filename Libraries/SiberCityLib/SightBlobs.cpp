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
#include "CityNumbers.h"
#include "CityUnits.h"
#include "SightBlobs.h"


//////////////////////////////////////////////////////////////////////////
//
// For a city of so many game cells.  What's within three blocks each way is together.
//
//////////////////////////////////////////////////////////////////////////
void CSightBlobs::Init(SInt32Vec2 sCells, int32 iBlock)
{
	miBlock = iBlock;
	msBlocks.Init(sCells.x / iBlock + 1, sCells.y / iBlock + 1);
	masPoints.Init();
	maiBlocks.Init();
	maiBlocks.Resize((size)(msBlocks.x * msBlocks.y));
	maiBlocks.Zero();
	maiRound.Init();
	maiRound.Resize((size)(msBlocks.x * msBlocks.y));
	maiRound.Zero();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CSightBlobs::Kill(void)
{
	maiRound.Kill();
	maiBlocks.Kill();
	masPoints.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SSightPoint* CSightBlobs::GetPoint(size uiPoint) { return masPoints.Get(uiPoint); }


//////////////////////////////////////////////////////////////////////////
//
// What's past the city's edge, as vehicles come in, is in the last block there.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CSightBlobs::GetBlock(const SSightPoint* psPoint)
{
	return SInt32Vec2(Greater(0, Lesser(psPoint->sPlace.x / (TRAFFIC_CELL * miBlock), msBlocks.x - 1)), Greater(0, Lesser(psPoint->sPlace.y / (TRAFFIC_CELL * miBlock), msBlocks.y - 1)));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CSightBlobs::AddToBlock(SInt32Vec2 sBlock, int32 iBy)
{
	int32	x;
	int32	y;

	*maiBlocks.Get((size)(sBlock.y * msBlocks.x + sBlock.x)) += iBy;
	for (y = Greater(0, sBlock.y - 1); y <= Lesser(sBlock.y + 1, msBlocks.y - 1); y++)
	{
		for (x = Greater(0, sBlock.x - 1); x <= Lesser(sBlock.x + 1, msBlocks.x - 1); x++)
		{
			*maiRound.Get((size)(y * msBlocks.x + x)) += iBy;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CSightBlobs::Add(SInt32Vec3 sPlace, uint16 uiWho)
{
	SSightPoint*	psPoint;

	psPoint = masPoints.Add();
	psPoint->sPlace = sPlace;
	psPoint->uiWho = uiWho;
	psPoint->bTaken = false;
	AddToBlock(GetBlock(psPoint), 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The most that are together of those that haven't been taken yet, which then have been.  False if there aren't so many anywhere.
//
//////////////////////////////////////////////////////////////////////////
bool CSightBlobs::TakeMost(int32 iLeast, SSightBlob* psDest)
{
	SSightPoint*	psPoint;
	SInt32Vec2		sMost;
	SInt32Vec2		sBlock;
	size			uiMost;
	size			ui;

	uiMost = 0;
	for (ui = 1; ui < maiRound.NumElements(); ui++)
	{
		uiMost = (*maiRound.Get(ui) > *maiRound.Get(uiMost)) ? ui : uiMost;
	}
	psDest->iMany = *maiRound.Get(uiMost);
	if (psDest->iMany < Greater(1, iLeast))
	{
		return false;
	}
	sMost.Init((int32)uiMost % msBlocks.x, (int32)uiMost / msBlocks.x);
	psDest->uiPoint = FindMiddle(sMost);
	for (ui = 0; ui < masPoints.NumElements(); ui++)
	{
		psPoint = masPoints.Get(ui);
		sBlock = GetBlock(psPoint);
		if (!psPoint->bTaken && (abs(sBlock.x - sMost.x) <= 1) && (abs(sBlock.y - sMost.y) <= 1))
		{
			psPoint->bTaken = true;
			AddToBlock(sBlock, -1);
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Of those in a block and the eight round it, the one that's nearest the middle of them all.
//
//////////////////////////////////////////////////////////////////////////
size CSightBlobs::FindMiddle(SInt32Vec2 sBlock)
{
	SSightPoint*	psPoint;
	SInt32Vec2		sAt;
	int64			iX;
	int64			iY;
	int32			iMany;
	int32			iFar;
	int32			iNearest;
	int32			iTry;
	size			uiNearest;
	size			ui;

	iX = 0;
	iY = 0;
	iMany = 0;
	iNearest = INT32_MAX;
	uiNearest = 0;
	for (iTry = 0; iTry < 2; iTry++)
	{
		for (ui = 0; ui < masPoints.NumElements(); ui++)
		{
			psPoint = masPoints.Get(ui);
			sAt = GetBlock(psPoint);
			if (psPoint->bTaken || (abs(sAt.x - sBlock.x) > 1) || (abs(sAt.y - sBlock.y) > 1))
			{
				continue;
			}
			if (iTry == 0)
			{
				iX += psPoint->sPlace.x;
				iY += psPoint->sPlace.y;
				iMany++;
				continue;
			}
			iFar = abs(psPoint->sPlace.x - (int32)(iX / iMany)) + abs(psPoint->sPlace.y - (int32)(iY / iMany));
			if (iFar < iNearest)
			{
				iNearest = iFar;
				uiNearest = ui;
			}
		}
	}
	return uiNearest;
}

