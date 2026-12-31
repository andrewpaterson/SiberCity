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
#include "LayoutDivider.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLayoutDivider::Init(CCityLayout* pcLayout, CRandom* pcRandom)
{
	mpcLayout = pcLayout;
	mpcRandom = pcRandom;
	muiBlock = CITY_NONE;
	mcBlock.Init(0, 0, 0, 0);
	mbAlongX = true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLayoutDivider::Kill(void)
{
	mpcRandom = NULL;
	mpcLayout = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLayoutDivider::Start(uint16 uiBlock, bool bAlongX)
{
	muiBlock = uiBlock;
	mcBlock = mpcLayout->GetBlocks()->Get(uiBlock)->cRect;
	mbAlongX = bAlongX;
}


//////////////////////////////////////////////////////////////////////////
//
// Along whichever way the block's longer.
//
//////////////////////////////////////////////////////////////////////////
void CLayoutDivider::StartLongways(uint16 uiBlock)
{
	SLayoutBlock*	psBlock;

	psBlock = mpcLayout->GetBlocks()->Get(uiBlock);
	Start(uiBlock, psBlock->cRect.GetWidth() >= psBlock->cRect.GetHeight());
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's a road along each of the block's long sides: there is but where that's the city's edge.
//
//////////////////////////////////////////////////////////////////////////
bool CLayoutDivider::HasLowRoad(void) { return GetStart(&mcBlock, !mbAlongX) > 0; }
bool CLayoutDivider::HasHighRoad(void) { return GetEnd(&mcBlock, !mbAlongX) < (mbAlongX ? mpcLayout->GetDepth() : mpcLayout->GetWidth()); }


//////////////////////////////////////////////////////////////////////////
//
// A place in the block, from along it and across it to the city's cells.
// The two edges across may be either way round.
//
//////////////////////////////////////////////////////////////////////////
void CLayoutDivider::Turn(CInt32Rect* pcDest, int32 iFrom, int32 iTo, int32 iAcross1, int32 iAcross2)
{
	int32	iStart;
	int32	iSide;

	iStart = GetStart(&mcBlock, mbAlongX);
	iSide = GetStart(&mcBlock, !mbAlongX);
	InitAlong(pcDest, mbAlongX, iStart + iFrom, iStart + iTo, iSide + Lesser(iAcross1, iAcross2), iSide + Greater(iAcross1, iAcross2));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLayoutDivider::AddAlley(bool bAlong, int32 iFrom, int32 iTo, int32 iAcross1, int32 iAcross2, bool bArcade)
{
	CInt32Rect	cRect;
	uint16		uiRoad;

	Turn(&cRect, iFrom, iTo, iAcross1, iAcross2);
	uiRoad = mpcLayout->AddRoad(CG_Alley, bAlong == mbAlongX, &cRect);
	mpcLayout->GetRoads()->Get(uiRoad)->bArcade = bArcade;
}


//////////////////////////////////////////////////////////////////////////
//
// A lot that's to be built on is vacant until its use is picked.
//
//////////////////////////////////////////////////////////////////////////
uint16 CLayoutDivider::AddLot(int32 iFrom, int32 iTo, int32 iAcross1, int32 iAcross2, ELotUse eUse)
{
	CInt32Rect	cRect;
	uint16		uiLot;

	Turn(&cRect, iFrom, iTo, iAcross1, iAcross2);
	uiLot = mpcLayout->AddLot(&cRect, muiBlock);
	mpcLayout->GetLots()->Get(uiLot)->eUse = eUse;
	return uiLot;
}

